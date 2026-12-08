# Accessible Dial

English | [한국어](README_KR.md)

<img src="docs/portfolio/media/white-studio-banner.svg" alt="Accessible Dial — White Studio" width="360" />

ESP32-S3 / ESP32 · Embedded C++ · WebAssembly · MQTT

Rotary-first interaction · Shared firmware logic · Reproducible verification

[![SIL build](https://github.com/Dohyunee22/Adaptive-Interface-Engineering/actions/workflows/portfolio-web-regression.yml/badge.svg?branch=main)](https://github.com/Dohyunee22/Adaptive-Interface-Engineering/actions/workflows/portfolio-web-regression.yml) [![Angle input tests](https://github.com/Dohyunee22/Adaptive-Interface-Engineering/actions/workflows/angle-input-porting.yml/badge.svg?branch=main)](https://github.com/Dohyunee22/Adaptive-Interface-Engineering/actions/workflows/angle-input-porting.yml)


<!-- PORTFOLIO-OVERVIEW-START -->

<!-- ACCESSIBLE_DIAL_README_OVERVIEW_START -->
## 01. Project Overview

Accessible Dial is a rotary embedded interface built with ESP32-S3 and ESP32. Rotation and dwell input control menu navigation, lighting, audio, and local services.

The UI uses a C++ state machine. The Sender and Receiver communicate over BLE. The same UI logic is compiled to WebAssembly for browser simulation and offline CSV replay.

The December 7, 2026 integration included fixes for LCD refresh, BLE communication, RGB output, matrix alignment, and audio playback.

| Implementation | UI coverage | Virtual regression | BLE integration |
| --- | --- | --- | --- |
| **Hardware Implementation: SUCCESS** | 16 pages / 89 menus | 20,000 events PASS | 9/9 host tests PASS |

Based on the team's successful physical integration report on December 7, 2026. Instrumented per-feature measurements and active physical haptics are separate verification scopes.

![Original White Edition UI design](releases/independent-v2/docs/assets/original-ui-board.png)

## 02. Design objectives

- Menu navigation and setting changes through rotation and dwell input.
- Separate modules for input, UI state, rendering, communication, and output.
- Distinction between requested brightness and receiver-reported application, including link-failure handling.
- CSV replay and offline SIL tests for UI transitions and fault handling.

## 03. Features and controls

| Feature | Implementation |
| --- | --- |
| Rotary UI | Turn to navigate and adjust settings; dwell-based selection and confirmation according to UI state |
| Light | Logical brightness from 0–100%, 1/10/25% adjustment profiles, requested/applied state display |
| LCD | White Edition boot screen, 16 pages/89 menus, themes and status guidance |
| Context | CdS ambient input, recommendations, preferences, sensitivity, presets, scenes/capsules |
| Services | Timer, Stopwatch, Focus, Blocks and persistent service state across screens |
| Feedback | RGB, Matrix visualization, audio, Quiet, Secret Melody and Sound Sculpture |
| Communication | Two-board BLE integration, validated ACK, session management and USB diagnostics |
| Virtual Lab | C++/WASM virtual UI, CSV replay, virtual ACK and fault reproduction |
| Haptic semantics | Distinct logical boundary, selection, confirmation and fault events; separate from active motor verification |

## 04. System Architecture

```mermaid
flowchart LR
    A[Rotary input] --> B[Sender ESP32-S3]
    B --> C[C++ UI state machine]
    C --> D[LCD rendering]
    C <-->|BLE request / ACK| E[Receiver ESP32]
    E --> F[RGB / Matrix / Audio]
    G[CdS ambient input] --> E
    H[CSV Replay / WASM] --> I[Offline SIL]
    I -. Regression .-> C
```

The final BLE route and earlier MQTT/Node-RED development route are maintained separately. The virtual lab operates independently of physical devices and does not directly reproduce physical outputs from the latest BLE firmware.

## 05. Technology Stack & Environment

| Layer | Technologies |
| --- | --- |
| Embedded | ESP32-S3 Sender, ESP32 Receiver, Arduino/C++, PlatformIO |
| UI | Round GC9A01A LCD, RGB565, snapshot-based rendering, Bauhaus White Edition |
| Communication | BLE GATT, USB serial; earlier MQTT/Node-RED route |
| Web / SIL | C++17, WebAssembly, HTML/CSS, JavaScript, Node.js, CSV |
| Validation | Native C++ regression tests, Python unittest, pixel comparison, SHA-256 |

<!-- ACCESSIBLE_DIAL_CODE_REFERENCE_START -->
### V2 software modules

| Function / module | Role |
| --- | --- |
| `AngleInput::update()` | Validate angle samples and sample continuity |
| `AnglePort::Adapter::sample()` | Convert recorded angle samples to logical input events |
| `DialLogic` | Handle rotary increments and setting values |
| `CalmInput::Gate::filter()` | Filter menu navigation input |
| `RotaryUI` | Handle menu and editing states |
| `white_ui_core.h` | White Edition UI state |
| `white_ui_view.h` | UI view representation |
| `replayInit()` | Initialize offline replay |
| `replayAngle()` | Replay recorded angle input |
| `replayStatus()` / `replayMoved()` | Return tracking and motion state |
| `replay.cjs` | Read CSV and run WASM replay |

### Final integration dependencies

Versions from the December 7 integration package `platformio.ini` files. These are separate from public SIL dependencies.

| Platform / Library | Version |
| --- | --- |
| Espressif32 | 6.9.0 |
| Adafruit GFX | 1.11.11 |
| Adafruit GC9A01A | 1.1.1 |
| Adafruit BusIO | 1.16.2 |
| NimBLE-Arduino | 1.4.3 |
| Adafruit IS31FL3731 | 2.0.2 |

<!-- ACCESSIBLE_DIAL_CODE_REFERENCE_END -->

## 06. Integration & Debugging — December 7, 2026

I developed and delivered V2 on December 5. On December 7, I integrated the shared software with the original UI and receiver code and made the following fixes.

| Issue | Change | Test result |
| --- | --- | --- |
| LCD flicker and redundant refreshes | Previous/current RGB565 strip comparison, grouped dirty-tile transfers, duplicate-frame suppression | 260 pixel-matched frames; zero tiles for unchanged frames |
| Boot and display recovery | Retained latest snapshot, deferred refresh requests, recovery and game entry/exit handling | LCD worker host regression PASS |
| Original UI compatibility | Preserved turn/dwell UX, original menu ordering, themes, games and guidance | 16 pages/89 menus; 193 renderer comparisons PASS |
| Rotary input boundaries | Angle wrap, reverse direction, invalid input, sample gaps and profile changes | 1,000 bidirectional input trials PASS |
| BLE connection and state mismatch | Session ownership, applied-response validation, rejection of ACK on readback mismatch, link-loss handling | 9/9 BLE host integration tests PASS |
| NOT_READY and state recovery | Logical readiness, link loss/resynchronization and exception-event classification | Virtual state/fault regression PASS; physical occurrence rate not measured |
| RGB output variation | Separation of logical brightness and output polarity; PWM readback/ACK consistency checks | Polarity and mismatch host tests PASS |
| Matrix column displacement | Nine-column cyclic alignment preserving all 72 pixels, output diagnostics | Alignment host test PASS; physical board root cause not established |
| CdS status visibility | Ambient input support, alternative configuration without sensor, state and ADC diagnostics | Optional ADC and missing-matrix tests PASS |
| Audio service conflicts | Restored MUSIC1, Quiet/link/sensor/service gating, stop and session-expiry handling | Event order, gating and expiry tests PASS |
| Arduino compilation conflict | Resolved 13 parser identifier collisions | Both target builds succeeded in supplied Mac logs |

**LCD transfer efficiency:** Full boot-frame transfer calls decreased from 225 to 15 in the host test (93.3% fewer calls). This is not a measured improvement in physical FPS, latency or optical quality.

## 07. Verification Results

| Verification | Result | Scope |
| --- | --- | --- |
| Original header preservation | 19/19 matched | Independent V2 source comparison |
| Rotary input | 1,000 PASS | Offline bidirectional trials |
| Virtual regression | 20,000 PASS | Deterministic synthetic events |
| Menu/service coverage | 16 pages/89 menus; 88 non-Light routes reached | State machine, including guarded/rejected actions |
| Rendering | 193 frames PASS | Original renderer comparisons |
| LCD buffering | 260 frames PASS | RGB565 pixel comparisons |
| WASM reference | 103 rows matched (97+6) | Original CSV comparisons |
| BLE | 9/9 PASS | Host Sender/Receiver software |
| Target compilation | 2/2 succeeded | Final user-supplied Mac records |
| PWM reported values | 101/101 | December 5 Receiver UART diagnostics |
| Repeated commands | 50/50 | Same diagnostic sample |
| Applied responses | 158/158 | Same diagnostic sequence and Matrix status reports |
| Physical integration | **SUCCESS** | Team-reported operation on December 7 |

Separate diagnostic firmware and final integration builds have distinct test scopes. UART reports are not optical, electrical waveform or sound-pressure measurements; overlapping test groups are not summed into a reliability metric. Instrumented RGB, CdS, Matrix and audio measurements, and active physical haptic testing require separate evidence.

## 08. Installation & Quick Start — Public Independent SIL

Use Git, Bash and Node.js on macOS/Linux. Native input tests require a C++ compiler; the supplied WASM can be replayed without rebuilding it.

```bash
git clone https://github.com/Dohyunee22/Adaptive-Interface-Engineering.git
cd Adaptive-Interface-Engineering/releases/independent-v2/sil
bash test.sh
node replay.cjs samples/synthetic_wrap_degrees.csv degrees normal
```

CSV input contract: `ms,angle,valid`. Output describes logical increments, UI pages, requested/virtually applied state and service state. These commands verify software without operating physical devices. The [online Virtual Lab](https://accessible-dial-white.netlify.app/) is the existing deployment address; its current deployment revision requires separate confirmation.

## 09. Development History & Individual Contributions

| Stage | Contribution and deliverables |
| --- | --- |
| Initial design | Project architecture, rotary UI/UX, C++ state machine, round display design and web SIL |
| Mid-review, December 5 | Independently designed, implemented, tested, documented and delivered Angle Input Porting Kit V2 |
| Subsequent team development | Technical coordination and interface integration support based on V2 |
| Integration, December 7 | Original UI restoration/preservation, shared software integration, LCD stabilization, BLE/output-path debugging and build-error resolution |
| Final verification | Offline regression and evidence organization; team physical integration confirmation and demonstration |

The public SIL contains independent development code and test records. The final team integration package is archived separately.

## 10. Implementation status

The team reported successful hardware integration on December 7. Optical, electrical, acoustic, and active haptic measurements remain separate test items.

## 11. Test records and license

See the [V2 validation documentation](releases/independent-v2/docs/VALIDATION.md). Integration evidence is recorded in the December 7 archived package: `DEMO_KR.md`, `DEMO_UI_TEST_RESULTS.txt`, `DEMO_BLE_TEST_RESULTS.txt` and user-supplied build records. Existing licenses and third-party notices remain unchanged.

## 12. Repository Structure & Documentation

```text
firmware/                    # Embedded source
hardware-handover/           # Historical handover materials
web/                         # Web UI and simulation
docs/                        # Design, architecture and verification
tools/                       # Development and test tools
validation/                  # Validation records
releases/independent-v2/     # Independent V2
```

[Architecture](docs/ARCHITECTURE.md) · [Algorithms](docs/ALGORITHMS.md) · [Design gallery](docs/portfolio/DESIGN_GALLERY.md) · [Web engineering](docs/portfolio/WEB_ENGINEERING.md) · [Hardware diagnostics](docs/portfolio/RECEIVER_HARDWARE_VALIDATION.md) · [V2 guide](releases/independent-v2/README.md) · [Contributions](CONTRIBUTIONS.md) · [Changelog](CHANGELOG.md)
<!-- ACCESSIBLE_DIAL_README_OVERVIEW_END -->

## Engineering Overview

Accessible Dial is a rotary human-machine interface
project combining embedded software, accessible
interaction design, display rendering, context-aware
services, and software-in-the-loop validation.

The portfolio focuses on software architecture,
interaction engineering, integration, and
reproducible verification.

## Engineering Contributions

| Domain | Scope |
|---|---|
| HMI Engineering | Rotary and dwell-based interaction |
| Software Architecture | State machines and modular services |
| Embedded Software | ESP32 application integration |
| Display Engineering | Buffered RGB565 rendering |
| Communication | BLE, USB and Receiver integration |
| Context Awareness | Ambient sensing and recommendations |
| Verification | Deterministic SIL and regression tests |
| Documentation | Technical evidence and handover records |

## Implemented Application Features

- Continuous brightness control
- Rotary and dwell-based navigation
- 16 UI pages and 89 menu options
- Context-aware ambient recommendations
- Persistent timer and stopwatch
- Presets and session management
- LED matrix and audio feedback
- Blocks game
- Input validation and fault recovery
- Browser-based virtual laboratory

## Validation Highlights

| Verification | Recorded Result |
|---|---:|
| Original renderer comparisons | 193/193 PASS |
| Buffered RGB565 comparisons | 260/260 PASS |
| WASM reference comparisons | 103/103 PASS |
| Bidirectional input trials | 1,000 PASS |
| Boundary sequences | 100 PASS |
| Virtual UI events | 20,000 PASS |
| Offline event mappings | 39 PASS |
| Virtual profile cases | 606 PASS |
| Synthetic state transitions | 10,000 PASS |

## Display Optimization

| Metric | Before | After |
|---|---:|---:|
| Full-frame transfer calls | 225 | 15 |

**93.3% fewer transfer calls.**

This represents a rendering transfer-count
reduction, not a measured latency improvement.

## Embedded Resource Utilization

| Resource | Used | Available | Utilization |
|---|---:|---:|---:|
| RAM | 80,340 B | 327,680 B | 24.5% |
| Program flash | 1,059,569 B | 1,966,080 B | 53.9% |

Target: ESP32-S3 / Arduino / PlatformIO.

## Validation Scope

The selected LCD and UI baseline was reported
to operate successfully on physical hardware.

Host-side and SIL results are distinguished
from physical hardware measurements.
Physical motor performance and complete
end-to-end acceptance are not established
by these software tests.

[Integration validation report](docs/INTEGRATION_VALIDATION_20261207.md)

## Collaboration and Attribution

Accessible Dial includes collaborative development.

This repository documents individual software
contributions and shared integration results
without claiming sole authorship of the system.

Collaborator-owned motor-control implementations,
private firmware archives, calibration data,
and flash backups are excluded from this update.

Existing licenses and attribution requirements
remain applicable.

<!-- PORTFOLIO-OVERVIEW-END -->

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


[Independent V2 source and validation](releases/independent-v2/README.md)
