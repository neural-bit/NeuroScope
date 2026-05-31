#define S_FUNCTION_NAME  sfun_neuroscope
#define S_FUNCTION_LEVEL 2

#include "simstruc.h"
#include "NeuroScopeIPC.h"

#include <windows.h>
#include <stdio.h>
#include <string.h>


#define WI_HMAP    0   // HANDLE — file mapping
#define WI_PVIEW   1   // NeuroScopeSHM* — mapped view pointer
#define WI_HMUTEX  2   // HANDLE — named mutex

/* ---------------------------------------------------------------
 // mdlInitializeSizes
 * --------------------------------------------------------------- */
static void mdlInitializeSizes(SimStruct* S)
{
    ssSetNumSFcnParams(S, 1);   // P1 = sample rate
    if (ssGetNumSFcnParams(S) != ssGetSFcnParamsCount(S)) return;

    // One dynamically-sized input port 
    if (!ssSetNumInputPorts(S, 1)) return;
    ssSetInputPortWidth(S, 0, DYNAMICALLY_SIZED);
    ssSetInputPortDataType(S, 0, SS_DOUBLE);
    ssSetInputPortDirectFeedThrough(S, 0, 1);

    if (!ssSetNumOutputPorts(S, 0)) return;

    ssSetNumSampleTimes(S, 1);
    ssSetNumPWork(S, 3);       // hMap, pView, hMutex

    ssSetOptions(S,
        SS_OPTION_WORKS_WITH_CODE_REUSE |
        SS_OPTION_EXCEPTION_FREE_CODE);
}

/* ---------------------------------------------------------------
 * mdlInitializeSampleTimes
 * --------------------------------------------------------------- */
static void mdlInitializeSampleTimes(SimStruct* S)
{
    ssSetSampleTime(S, 0, INHERITED_SAMPLE_TIME);
    ssSetOffsetTime(S, 0, 0.0);
}

/* ---------------------------------------------------------------
 * mdlStart  — create shared memory and mutex
 * --------------------------------------------------------------- */
#define MDL_START
static void mdlStart(SimStruct* S)
{
    const int channels = ssGetInputPortWidth(S, 0);
    const int sampleRate = (int)mxGetScalar(ssGetSFcnParam(S, 0));

    // Create named mutex 
    HANDLE hMutex = CreateMutexA(NULL, FALSE, NEURSCOPE_MUTEX_NAME);
    if (!hMutex)
    {
        ssSetErrorStatus(S, "NeuroScope: failed to create named mutex.");
        return;
    }

    // Create shared memory 
    HANDLE hMap = CreateFileMappingA(
        INVALID_HANDLE_VALUE,
        NULL,
        PAGE_READWRITE,
        0,
        (DWORD)NEURSCOPE_SHM_SIZE,
        NEURSCOPE_SHM_NAME);

    if (!hMap)
    {
        CloseHandle(hMutex);
        ssSetErrorStatus(S, "NeuroScope: failed to create file mapping.");
        return;
    }

    NeuroScopeSHM* shm = (NeuroScopeSHM*)MapViewOfFile(
        hMap, FILE_MAP_ALL_ACCESS, 0, 0, NEURSCOPE_SHM_SIZE);

    if (!shm)
    {
        CloseHandle(hMap);
        CloseHandle(hMutex);
        ssSetErrorStatus(S, "NeuroScope: failed to map shared memory view.");
        return;
    }

    // Zero and initialise header
    memset(shm, 0, sizeof(NeuroScopeSHM));
    shm->channelCount = channels;
    shm->sampleRate = sampleRate;
    shm->ringSize = NEURSCOPE_RING_SAMPLES;
    shm->writeIndex = 0;

    // Store handles in PWork
    ssGetPWork(S)[WI_HMAP] = (void*)hMap;
    ssGetPWork(S)[WI_PVIEW] = (void*)shm;
    ssGetPWork(S)[WI_HMUTEX] = (void*)hMutex;
}

/* ---------------------------------------------------------------
 * mdlOutputs  — copy one sample frame into the ring
 * --------------------------------------------------------------- */
static void mdlOutputs(SimStruct* S, int_T tid)
{
    UNUSED_ARG(tid);

    NeuroScopeSHM* shm = (NeuroScopeSHM*)ssGetPWork(S)[WI_PVIEW];
    HANDLE         hMutex = (HANDLE)ssGetPWork(S)[WI_HMUTEX];
    if (!shm || !hMutex) return;

    const int channels = shm->channelCount;
    InputRealPtrsType uPtrs = ssGetInputPortRealSignalPtrs(S, 0);

    // Acquire mutex (50 ms timeout — skip frame on contention) 
    if (WaitForSingleObject(hMutex, 50) == WAIT_OBJECT_0)
    {
        int wi = shm->writeIndex;
        double* row = &shm->data[wi * NEURSCOPE_MAX_CHANNELS];

        for (int ch = 0; ch < channels; ++ch)
            row[ch] = *uPtrs[ch];

        shm->writeIndex = (wi + 1) % NEURSCOPE_RING_SAMPLES;

        ReleaseMutex(hMutex);
    }
}

/* ---------------------------------------------------------------
 * mdlTerminate  — unmap and close handles
 * --------------------------------------------------------------- */
static void mdlTerminate(SimStruct* S)
{
    void** pw = ssGetPWork(S);

    NeuroScopeSHM* shm = (NeuroScopeSHM*)pw[WI_PVIEW];
    if (shm)  UnmapViewOfFile(shm);

    HANDLE hMap = (HANDLE)pw[WI_HMAP];
    if (hMap)  CloseHandle(hMap);

    HANDLE hMutex = (HANDLE)pw[WI_HMUTEX];
    if (hMutex) CloseHandle(hMutex);

    pw[WI_PVIEW] = NULL;
    pw[WI_HMAP] = NULL;
    pw[WI_HMUTEX] = NULL;
}

#ifdef  MATLAB_MEX_FILE
#include "simulink.c"
#else
#include "cg_sfun.h"
#endif
