# NeuroScope

A real-time, multi-channel neural signal viewer for MATLAB/Simulink. NeuroScope connects to a running Simulink model via shared memory (IPC) and displays live waveforms with zero configuration.

![NeuroScope GUI](docs/scope.png)
*NeuroScope displaying 8 channels of live neural data*

![Simulink Model](docs/simulink.png)
*Simulink model generating 8-channel dummy data via the `sfun_neuroscope` S-function*

---

## Overview

NeuroScope consists of two parts:

1. **NeuroScope.exe** — a Qt-based desktop oscilloscope that reads live sample data from shared memory and renders it as a scrolling, multi-channel waveform viewer.
2. **Simulink S-functions** — two MEX S-functions that integrate into your Simulink model to write signal data into the shared memory segment that NeuroScope reads.

Communication between Simulink and NeuroScope uses a lock-protected ring buffer in shared memory (`NeuroScopeIPC`), allowing the viewer to run at ~60 Hz independently of the simulation step size.

---

## Features

- Up to 64 channels of simultaneous live waveform display
- Adjustable time window (1–60 seconds), amplitude scale (10–1000 µV), and visible channel count
- Scrolling ring-buffer display with a moving write-head ruler
- Per-channel color coding and labels
- Automatic connect/disconnect detection — just start the Simulink model and NeuroScope finds it
- Runs independently of Simulink's execution rate

---

## File Structure

All files should be placed in the **same folder**:

```
NeuroScope/
├── NeuroScope.exe          # Main GUI application
├── sfun_neuroscope.mexw64  # S-function: writes signal data to shared memory
├── sfun_time.mexw64        # S-function: real-time pacing for Simulink
└── NeuroScope.slx          # Simulink model (8-channel dummy data example)
```

> **Note:** The `.mexw64` files must be on MATLAB's path (or in the same directory as your Simulink model) to be found at simulation start.

---

## Building the S-Functions

Two S-functions need to be compiled from source before use.

### Prerequisites

- MATLAB with Simulink (R2020a or later recommended)
- A supported C compiler configured via `mex -setup` (e.g. MSVC or MinGW-w64)

### 1. `sfun_neuroscope` — IPC writer

This S-function opens (or creates) the shared memory segment and writes signal samples each simulation step.

```matlab
cd path/to/sfun_neuroscope
mex sfun_neuroscope.cpp
```

The output file `sfun_neuroscope.mexw64` should be placed in your working folder alongside the Simulink model.

### 2. `sfun_time` — Real-time pacer

This S-function throttles Simulink's execution to wall-clock time, ensuring the signal viewer displays data at the correct rate.

```matlab
cd path/to/sfun_time
mex sfun_time.c
```

The output file `sfun_time.mexw64` should be placed in the same working folder.

---

## Running

1. Launch **NeuroScope.exe** — it will show a disconnected state and wait.
2. Open the **Simulink model** (`NeuroScope.slx`) in MATLAB.
3. Press **Run** in Simulink.
4. NeuroScope will automatically detect the shared memory segment and begin displaying live waveforms.
5. Stop the simulation to disconnect; NeuroScope returns to its waiting state.

---

## Simulink Model

The included Simulink model generates **8 channels of synthetic neural-like data** (sine waves at different frequencies with added noise) routed into the `sfun_neuroscope` S-function block. It uses `sfun_time` to run at real-time speed.

You can replace the signal sources with any real data (e.g. from hardware I/O blocks) while keeping the `sfun_neuroscope` output block in place.

---

## Controls

| Control | Description |
|---|---|
| **Scale (µV)** | Vertical amplitude range per channel |
| **Window (sec)** | Horizontal time window displayed |
| **Channels** | Number of channels rendered |

---

## Dependencies

- **Runtime:** Qt 6 (bundled with the release build of `NeuroScope.exe`)
- **Build (S-functions):** MATLAB, Simulink, and a C/C++ MEX-compatible compiler

---

## License

MIT License — see `LICENSE` for details.
