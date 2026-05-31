#pragma once

#include <QObject>
#include <QVector>
#include <atomic>
#include <thread>
#include <mutex>

class IPCReader : public QObject
{
    Q_OBJECT

public:
    explicit IPCReader(QObject* parent = nullptr);
    ~IPCReader();

    void start();
    void stop();

    bool isConnected() const { return _connected.load(); }

signals:
    void newSamples(QVector<double> samples, int channels, int newFrames);
    void connectionChanged(bool connected);

private:
    void pollLoop();

    std::thread       _thread;
    std::atomic<bool> _running{ false };
    std::atomic<bool> _connected{ false };

    // Windows handles 
    void* _hMap = nullptr;   // HANDLE 
    void* _hMutex = nullptr;   // HANDLE
    void* _pView = nullptr;   // NeuroScopeSHM

    int _lastWriteIndex = 0;
    int _channelCount = 0;
};
