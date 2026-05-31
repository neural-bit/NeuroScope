#pragma once

/*
 * NeuroScopeIPC.h
 * Shared memory layout between the Simulink S-Function writer
 * and the NeuroScope Qt reader.
 *
 * Memory map:
 *   [SHMHeader]  (fixed size)
 *   [double ring buffer]  channelCount * RING_SAMPLES doubles
 *
 *   ring index: data[writeIndex * channelCount + ch]
 *   writeIndex advances forward (mod ringSize), newest sample is at
 *   (writeIndex - 1 + ringSize) % ringSize
 */

#ifdef _WIN32
#include <windows.h>
#endif

#define NEURSCOPE_SHM_NAME    "Local\\NeuroScopeSharedMem"
#define NEURSCOPE_MUTEX_NAME  "Local\\NeuroScopeMutex"

 /* Ring depth: number of time-samples stored per channel.
  * 256 ch * 10000 samples * 8 bytes = ~20 MB  — well within limits.
  * Increase if you need longer history. */
#define NEURSCOPE_RING_SAMPLES  10000

  /* Maximum channels the shared memory is dimensioned for.
   * The actual active channel count is stored in the header. */
#define NEURSCOPE_MAX_CHANNELS  256

#pragma pack(push, 1)
typedef struct
{
    /* Written once at S-Function mdlStart, read by Qt app at connect */
    int     channelCount;   /* number of active channels               */
    int     sampleRate;     /* samples per second (integer Hz)         */
    int     ringSize;       /* == NEURSCOPE_RING_SAMPLES                */

    /* Updated every mdlOutputs call */
    volatile int writeIndex; /* next slot to write (0 .. ringSize-1)   */

    /* Padding to align data[] to 8-byte boundary */
    int     _pad;

    /* Flat ring buffer: data[writeIndex * channelCount + ch]
     * Total size: ringSize * NEURSCOPE_MAX_CHANNELS * sizeof(double)
     * Only the first channelCount columns are valid. */
    double  data[NEURSCOPE_RING_SAMPLES * NEURSCOPE_MAX_CHANNELS];

} NeuroScopeSHM;
#pragma pack(pop)

/* Total byte size of the shared memory region */
#define NEURSCOPE_SHM_SIZE  sizeof(NeuroScopeSHM)
