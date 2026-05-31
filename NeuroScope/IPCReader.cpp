#include "IPCReader.h"
#include "../sfun_neuroscope/NeuroScopeIPC.h"

#include <QMetaObject>
#include <chrono>
#include <cstring>

#define WIN32_LEAN_AND_MEAN
#include <windows.h>

IPCReader::IPCReader(QObject* parent) : QObject(parent)
{}

IPCReader::~IPCReader()
{
    stop();
}

void IPCReader::start()
{
    if (_running.load()) return;
    _running.store(true);
    _thread = std::thread(&IPCReader::pollLoop, this);
}

void IPCReader::stop()
{
    _running.store(false);
    if (_thread.joinable())
        _thread.join();
}

void IPCReader::pollLoop()
{
    using namespace std::chrono;
    constexpr auto POLL_INTERVAL = milliseconds(16);   /* ~60 Hz */
    constexpr auto RETRY_INTERVAL = milliseconds(500); /* reconnect */

    while (_running.load())
    {
        // Try to connect if not yet connected
        if (!_pView)
        {
            HANDLE hMutex = OpenMutexA(SYNCHRONIZE, FALSE, NEURSCOPE_MUTEX_NAME);
            HANDLE hMap = OpenFileMappingA(FILE_MAP_READ, FALSE, NEURSCOPE_SHM_NAME);

            if (hMap && hMutex)
            {
                void* pv = MapViewOfFile(hMap, FILE_MAP_READ, 0, 0, NEURSCOPE_SHM_SIZE);
                if (pv)
                {
                    _hMap = hMap;
                    _hMutex = hMutex;
                    _pView = pv;
                    _lastWriteIndex = 0;

                    const NeuroScopeSHM* shm = static_cast<const NeuroScopeSHM*>(_pView);
                    _channelCount = shm->channelCount;
                    _lastWriteIndex = shm->writeIndex;

                    _connected.store(true);
                    QMetaObject::invokeMethod(this, [this]() {
                        emit connectionChanged(true);
                        }, Qt::QueuedConnection);
                }
                else
                {
                    CloseHandle(hMap);
                    CloseHandle(hMutex);
                }
            }
            else
            {
                if (hMap)   CloseHandle(hMap);
                if (hMutex) CloseHandle(hMutex);

                std::this_thread::sleep_for(RETRY_INTERVAL);
                continue;
            }
        }

        //Poll, copy new samples
        {
            const NeuroScopeSHM* shm = static_cast<const NeuroScopeSHM*>(_pView);

            // Detect disconnect, mapping gone or channel count changed 
            if (!shm || shm->channelCount <= 0 || shm->channelCount > NEURSCOPE_MAX_CHANNELS)
            {
                UnmapViewOfFile(_pView);
                CloseHandle((HANDLE)_hMap);
                CloseHandle((HANDLE)_hMutex);
                _pView = nullptr; _hMap = nullptr; _hMutex = nullptr;
                _connected.store(false);
                QMetaObject::invokeMethod(this, [this]() {
                    emit connectionChanged(false);
                    }, Qt::QueuedConnection);
                std::this_thread::sleep_for(RETRY_INTERVAL);
                continue;
            }

            // Acquire mutex with short timeout to avoid blocking Simulink
            DWORD wait = WaitForSingleObject((HANDLE)_hMutex, 20);
            if (wait != WAIT_OBJECT_0)
            {
                std::this_thread::sleep_for(POLL_INTERVAL);
                continue;
            }

            int currentWrite = shm->writeIndex;
            int channels = shm->channelCount;
            int ringSize = shm->ringSize;

            // Compute how many new frames arrived
            int newFrames = (currentWrite - _lastWriteIndex + ringSize) % ringSize;

            QVector<double> batch;

            if (newFrames > 0)
            {
                batch.reserve(newFrames * channels);

                for (int f = 0; f < newFrames; ++f)
                {
                    int ri = (_lastWriteIndex + f) % ringSize;
                    const double* row = &shm->data[ri * NEURSCOPE_MAX_CHANNELS];
                    for (int ch = 0; ch < channels; ++ch)
                        batch.append(row[ch]);
                }
                _lastWriteIndex = currentWrite;
                _channelCount = channels;
            }

            ReleaseMutex((HANDLE)_hMutex);

            if (!batch.isEmpty())
            {
                // Capture by value for the lambda
                int ch = channels;
                int nf = newFrames;
                QMetaObject::invokeMethod(this, [this, batch, ch, nf]() mutable {
                    emit newSamples(batch, ch, nf);
                    }, Qt::QueuedConnection);
            }
        }

        std::this_thread::sleep_for(POLL_INTERVAL);
    }

    // Cleanup on thread exit 
    if (_pView)  UnmapViewOfFile(_pView);
    if (_hMap)   CloseHandle((HANDLE)_hMap);
    if (_hMutex) CloseHandle((HANDLE)_hMutex);
    _pView = nullptr; _hMap = nullptr; _hMutex = nullptr;
}
