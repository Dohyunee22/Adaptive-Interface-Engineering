# Accessible Dial

English | [한국어](README_KR.md)

<img src="docs/portfolio/media/white-studio-banner.svg" alt="Accessible Dial — White Studio" width="360" />

ESP32-S3 / ESP32 · Embedded C++ · WebAssembly · MQTT

Rotary-first interaction · Shared firmware logic · Reproducible verification

[![SIL build](https://github.com/Dohyunee22/Adaptive-Interface-Engineering/actions/workflows/portfolio-web-regression.yml/badge.svg?branch=main)](https://github.com/Dohyunee22/Adaptive-Interface-Engineering/actions/workflows/portfolio-web-regression.yml) [![Angle input tests](https://github.com/Dohyunee22/Adaptive-Interface-Engineering/actions/workflows/angle-input-porting.yml/badge.svg?branch=main)](https://github.com/Dohyunee22/Adaptive-Interface-Engineering/actions/workflows/angle-input-porting.yml)

## Overview

Accessible Dial is a rotary interface developed for an embedded systems course in 2026. A single dial navigates menus, adjusts connected-device settings and operates local applications. Input handling and output state are separated so the interaction logic can be tested before integrating physical peripherals.

The browser lab uses selected firmware C++ modules compiled to WebAssembly for software-in-the-loop (SIL) testing.

**Current milestone:** SIL v1.1.0 verified; both ESP32 targets built; partial USB-only Receiver bench validation recorded on December 5, 2026. Physical Sender integration and full system acceptance remain open.

| Target builds | Receiver setting sweep | Repeated commands | Audio audition |
| :---: | :---: | :---: | :---: |
| **2 / 2** | **101 / 101** | **50 / 50** | **29 patterns × 3 completed cycles** |

[Hardware evidence](docs/portfolio/RECEIVER_HARDWARE_VALIDATION.md) · [Diagnostic tools](tools/hardware-validation/README.md)

## Demo

<a href="https://accessible-dial-white.netlify.app/">
  <img src="docs/portfolio/media/sil-light-preview.png" alt="SIL demo: rotary controls, LCD and virtual brightness" width="680" />
</a>

[Open virtual lab](https://accessible-dial-white.netlify.app/) · [Download SIL v1.1.0](https://github.com/Dohyunee22/Adaptive-Interface-Engineering/releases/tag/sil-v1.1.0) · [Design gallery](docs/portfolio/DESIGN_GALLERY.md)

*Source-built SIL screenshot. Rotate the dial to navigate, change brightness or use Timer, Stopwatch and Blocks.*

## Architecture

```mermaid
flowchart LR
    I[Rotary input] --> A[Input adapter]
    A --> C[C++ controller]
    C --> L[LCD / local services]
    C -->|MQTT request| R[ESP32 Receiver]
    R -->|State report| C
    C -. Shared modules .-> W[WASM / SIL lab]
```

The diagram shows the intended firmware structure and its shared SIL model. The ESP32-S3 Sender owns interaction and display state; the ESP32 Receiver owns connected outputs and state reports. The browser supplies virtual input, time and receiver reports. Physical MQTT integration is not yet verified.

## Implementation

- **Input ownership.** The active mode determines whether rotation browses pages, changes a value or controls a local application. Running timers and games consume their own input.
- **Request and report.** Requested brightness and confirmed brightness are separate states. A matching report updates the confirmed value; stale reports and link failures are handled by the state logic.
- **Shared controller.** The SIL build uses 15 common headers from the maintained firmware tree. An offline angle replay tool exercises the same UI model using timestamped CSV samples.

[Controller notes](docs/portfolio/ENGINEERING_CASE_STUDY.md) · [Firmware and source layout](docs/portfolio/SOURCE_OWNERSHIP.md) · [Angle replay](tools/angle-input-porting/README.md)

## Verification

### Software-in-the-loop — v1.1.0

| Check | Coverage |
|---|---|
| Core regression | 5 suites; 20,000 fixed-seed virtual events |
| Menu navigation | 88 non-Light routes, including guarded actions |
| ACK boundary | 100 timer, stopwatch and game exit sequences |
| Chromium | Desktop and mobile interaction, app locks and virtual ACK |

[Release CI run](https://github.com/Dohyunee22/Adaptive-Interface-Engineering/actions/runs/47157536520) · [Test records](docs/portfolio/VERIFICATION.md)

### Target build and Receiver bench — 2026-12-05

| Check | Result | Evidence scope |
|---|---:|---|
| ESP32-S3 Sender target build | PASS | Cross-compilation; RAM 7.4%, program flash 14.3% |
| ESP32 Receiver target build | PASS | Cross-compilation; RAM 8.7%, program flash 30.7% |
| Kepler-ESP-A deployment | PASS | Upload, flash-write verification and earlier startup logs |
| PWM setting sweep | 101/101 | UART-reported setting and 8-bit duty value |
| Repeated setting commands | 50/50 | Observed command-level success in this trial |
| Applied records | 158/158 | Sequence continuity and Matrix status reported as `ok` |
| Audio audition | 87 completed executions | 29 patterns across 3 complete cycles in a temporary test build |

The Receiver transcript contains 188 passing records from a partial diagnostic run. These overlapping counts are not independent reliability trials. PWM duty reports do not establish measured waveforms or optical output; audio completion does not establish acoustic accuracy. The temporary audition build was replaced by the standard diagnostic firmware; the last restore log ends at reset.

[Detailed bench report](docs/portfolio/RECEIVER_HARDWARE_VALIDATION.md) · [Receiver result records](docs/portfolio/evidence/2026-12-05/receiver_partial_results.csv) · [Reproducible USB diagnostics](tools/hardware-validation/README.md)

### Acceptance status

- **Verified within recorded scope:** SIL regression, both target builds, Receiver upload/startup and the recorded UART command tests.
- **Pending:** physical RGB/Matrix and acoustic measurements, touch response, CdS ambient sensing, Sender rotary/LCD integration, live MQTT/Node-RED communication, long-duration stability and active haptics.
- **Excluded:** REAL CUBE environmental sensing. CdS remains the planned ambient-light input.

SIL release evidence, bench evidence and final system acceptance are maintained separately.

## Build & run — SIL

Requirements: clang++ with wasm32 support, wasm-ld, Node.js 22 and Python 3.

```bash
cd hardware-handover/web/white-studio-minimal
bash build.sh
bash test.sh
python3 -m http.server 8000 --bind 127.0.0.1 --directory site
```

Open http://127.0.0.1:8000. Generated HTML and WASM are kept out of Git; tagged SIL releases package the tested site with a SHA-256 checksum.

[Browser test setup](hardware-handover/web/white-studio-minimal/README.md) · [Hardware scope](docs/portfolio/HARDWARE_AND_ADAPTIVE_IOT.md) · [Source layout](docs/portfolio/SOURCE_OWNERSHIP.md)

## Project scope

Software and interface integration: interaction requirements, controller and browser integration, test coordination and release preparation. [Project responsibilities](CONTRIBUTIONS.md) · [Development history](docs/portfolio/DEVELOPMENT_MILESTONES.md)

## Hardware demonstration — 2026-12-05

The Receiver completed a full USB bench demonstration.

| Validation | Result |
|---|---|
| Matrix detection recovery | PASS |
| Applied command responses | 70/70 |
| Matrix mode selection | 15/15 |
| Audio audition | 29 patterns x 2 cycles |
| Invalid input rejection | 3/3 |
| State preservation | PASS |
| Full demonstration | EXIT 0 |

The second demonstration was interrupted by USB
disconnection after audio playback. Touch remained disabled.
Physical optical and acoustic acceptance remains pending.

[Detailed validation](docs/portfolio/RECEIVER_HARDWARE_VALIDATION.md)

<!-- INTEGRATION-VALIDATION-START -->

## Integration Validation — December 2026

| Metric | Result |
|---|---:|
| UI pages | 16 |
| Menu options | 89 |
| Renderer comparisons | 193/193 |
| RGB565 frame comparisons | 260/260 |
| Boot transfer calls | 225 to 15 |
| Virtual UI events | 20,000 |
| RAM utilization | 24.5% |
| Program flash utilization | 53.9% |

The selected UI baseline was reported to operate
successfully on physical hardware.

See [Integration Validation](docs/INTEGRATION_VALIDATION_20261207.md)
for test scope, limitations, and collaboration details.

<!-- INTEGRATION-VALIDATION-END -->
