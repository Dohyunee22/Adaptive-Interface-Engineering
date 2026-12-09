# Accessible Dial

English | [한국어](README_KR.md)

<img src="docs/portfolio/media/white-studio-banner.svg" alt="Accessible Dial — White Studio" width="360" />

ESP32-S3 / ESP32 · Embedded C++ · WebAssembly · MQTT

Rotary-first interaction · Shared firmware logic · Reproducible verification

[![SIL build](https://github.com/Dohyunee22/Adaptive-Interface-Engineering/actions/workflows/portfolio-web-regression.yml/badge.svg?branch=portfolio-clean-20261207-220617)](https://github.com/Dohyunee22/Adaptive-Interface-Engineering/actions/workflows/portfolio-web-regression.yml) [![Angle input tests](https://github.com/Dohyunee22/Adaptive-Interface-Engineering/actions/workflows/angle-input-porting.yml/badge.svg?branch=portfolio-clean-20261207-220617)](https://github.com/Dohyunee22/Adaptive-Interface-Engineering/actions/workflows/angle-input-porting.yml)


<!-- PORTFOLIO-OVERVIEW-START -->

<!-- ACCESSIBLE_DIAL_README_OVERVIEW_START -->
## Overview

Accessible Dial is a rotary embedded interface for lighting, audio and local services. Rotation changes menus and settings; dwell input selects or confirms an action. The project uses an ESP32-S3 Sender, an ESP32 Receiver and a round LCD. The C++ UI also runs in a browser through WebAssembly.

| Period | Work | Status |
| --- | --- | --- |
| 2026-11 to 2026-12-07 | Rotary UI, input processing, firmware, SIL, integration and debugging | Hardware Implementation: SUCCESS (developer report, December 7) |

My work included the original UI and C++ state machine, Angle Input Porting Kit V2, browser SIL, and Sender/Receiver integration and debugging. The public V2 code and final integration records have different release scopes.

[Virtual Lab](https://accessible-dial-white.netlify.app/) · [V2 guide](releases/independent-v2/README.md)

![White Edition UI design](releases/independent-v2/docs/assets/original-ui-board.png)

<!-- AD-INDIVIDUAL-CONTRIBUTIONS-START -->
## Project Contributors

**Department of Electrical and Computer Engineering, Ajou University**

### Dohyeon Kim (김도현)

Design & System Engineering

- Product concept development and functional planning
- System architecture and software module design
- Bauhaus White Edition UI/UX and interaction design
- Application-level C++ firmware and UI state machine
- UI event mapping and software integration of received angle data
- BLE, MQTT and Node-RED integration
- Web interface, WebAssembly and SIL development
- Sender/Receiver software integration
- LCD rendering optimization
- Regression testing and validation
- GitHub, CI, web deployment and technical documentation

### Taegeon Yoon (윤태건)

Original Concept & Haptic Hardware

- Initial project idea
- Motor-based haptic feedback implementation
- Angle sensing and angle control implementation

### Shared Contribution

- Debugging and troubleshooting

### Contribution Scope

Physical angle sensing and motor-based haptic implementation
are distinguished from software input processing, interface
design, state management and system integration.

These roles describe the reported individual contributions.
Existing source credits, licenses and third-party notices
remain applicable.
<!-- AD-INDIVIDUAL-CONTRIBUTIONS-END -->

## Debugging and design decisions

### 1. LCD refresh

The original full boot frame required 225 transfer calls. Repeated refreshes also caused unnecessary display traffic. I retained the original renderer and compared the previous and current RGB565 strips in 16×16 tiles. Adjacent changed tiles are grouped into transfers; unchanged frames are skipped. The display worker retains the latest snapshot for recovery after a deferred update. Keeping the existing renderer avoids changing the UI while reducing display transfers.

| Host test | Result |
| --- | --- |
| Full boot frame transfer calls | 225 → 15 (93.3% fewer) |
| Unchanged frame | 0 tiles transmitted |
| Buffered frames compared with reference | 260/260 matched |
| Original renderer comparisons | 193/193 passed |

The transfer count measures calls in the host test, not physical FPS or latency. Pixel comparison was used to check that the optimization preserved the original display.

### 2. BLE state synchronization

A brightness request and an applied output are different states. I separated the requested value from the Receiver-reported value and retained session checks. A PWM readback mismatch must not generate a successful ACK. This prevents the UI from treating a request as applied when the Receiver reports a different value. Connection loss and session expiry are handled separately from normal responses.

| Test | Result |
| --- | --- |
| Sender/Receiver host integration | 9/9 passed |
| PWM reported values (December 5 diagnostics) | 101/101 |
| Repeated commands (same diagnostic sample) | 50/50 |
| Applied-state responses (same diagnostic sequence) | 158/158 |

The host tests use GATT and hardware substitutes. The UART values are diagnostic reports, not optical or electrical measurements.

### 3. Rotary input and menu transitions

Angle wraparound, reverse rotation and missing samples can cause unintended menu transitions. V2 separates input validation from UI state changes, resets input tracking on relevant mode changes and replays recorded samples through the existing C++ logic.

| Test | Result |
| --- | --- |
| Bidirectional input trials | 1,000 passed |
| Deterministic virtual events | 20,000 passed |
| Service / ACK boundary sequences | 100 passed |
| Original UI | 16 pages, 89 menu labels |
| WASM reference CSV | 103 rows matched (97 + 6) |

The same C++ state logic is used for WASM replay so that input traces can be checked without maintaining a second UI state machine. CSV replay also makes failing input sequences repeatable without a physical device.

### Other integration fixes (2026-12-07)

| Area | Change / test |
| --- | --- |
| LCD worker | Boot-fault recovery, deferred updates and latest-frame redraw |
| Matrix | Nine-column cyclic alignment preserving 72 pixels; physical offset cause unconfirmed |
| RGB / CdS | Separate logical brightness from PWM reporting; test optional sensor and polarity paths |
| Audio | Restore MUSIC1; handle playback conditions, connection loss and session expiry |
| Build | Resolve parser identifier conflicts; supplied ESP32-S3 build completed |

## Features and architecture

| Feature | Implementation |
| --- | --- |
| Rotary UI | Turn and dwell input; navigation and editing states |
| Light | 0–100% logical brightness; 1/10/25% adjustment profiles |
| Context | CdS input, preferences, presets, scenes and capsules |
| Services | Timer, Stopwatch, Focus and Blocks |
| Feedback | LCD, RGB, Matrix, Quiet, Secret Melody and Sound Sculpture |
| Communication | BLE GATT, ACK and USB diagnostics |
| Simulation | C++/WASM UI, CSV replay and virtual ACK |
| Haptic semantics | Logical boundary, selection, confirmation and fault events; not active motor verification |

```mermaid
flowchart LR
    A[Rotary input] --> B[Sender ESP32-S3]
    B --> C[C++ UI state machine]
    C --> D[LCD renderer]
    C <-->|BLE request / ACK| E[Receiver ESP32]
    E --> F[RGB / Matrix / Audio]
    G[CdS input] --> E
    H[CSV / WASM] --> I[Offline SIL]
    I -. Regression .-> C
```

The earlier MQTT/Node-RED route and the final BLE route are separate. The virtual lab tests logical state and does not reproduce the final physical output.

## Software and dependencies

| Function / module | Role |
| --- | --- |
| `AngleInput::update()` | Validate samples and track angle continuity |
| `AnglePort::Adapter::sample()` | Convert angle input to logical events |
| `DialLogic` | Rotary increments and setting values |
| `CalmInput::Gate::filter()` | Filter navigation input |
| `RotaryUI` | Menu and editing states |
| `white_ui_core.h` / `white_ui_view.h` | UI state and view |
| `replayInit()` / `replayAngle()` | Initialize and replay input |
| `replayStatus()` / `replayMoved()` | Tracking and motion state |
| `replay.cjs` | Read CSV and run WASM |

C++17, WebAssembly, HTML/CSS, JavaScript, Node.js and Python unittest are used for software simulation and tests. The final integration uses Arduino/C++ with PlatformIO. Versions below are from the December 7 integration configuration, not the public SIL install requirements.

| Platform / library | Version |
| --- | --- |
| Espressif32 | 6.9.0 |
| Adafruit GFX | 1.11.11 |
| Adafruit GC9A01A | 1.1.1 |
| Adafruit BusIO | 1.16.2 |
| NimBLE-Arduino | 1.4.3 |
| Adafruit IS31FL3731 | 2.0.2 |

## Run the public SIL

Requirements: Git, Bash, Node.js, a host C++ compiler, and Clang/LLD with WebAssembly support.

The WASM binary is generated locally using `bash build.sh` before running the tests.

```bash
git clone https://github.com/Dohyunee22/Adaptive-Interface-Engineering.git
cd Adaptive-Interface-Engineering/releases/independent-v2/sil
bash build.sh
bash test.sh
node replay.cjs samples/synthetic_wrap_degrees.csv degrees normal
```

CSV columns: `ms,angle,valid`. The output records input increments, UI page, requested/virtually applied values and service state. These commands run software tests only.

## Development and verification records

| Date | Work |
| --- | --- |
| Initial development | Rotary UI, C++ state machine, White Edition design and web SIL |
| 2026-12-05 | V2 input porting kit; independent implementation, tests and documentation |
| 2026-12-07 | Original UI restoration, Sender/Receiver integration, LCD and BLE debugging, output fixes |

The supplied ESP32-S3 build log records RAM 80,340/327,680 B (24.5%) and flash 1,059,569/1,966,080 B (53.9%). Hardware integration was reported successful by the developer on December 7. Host/SIL tests, diagnostic UART records and physical operation reports are separate. Active motor/FOC testing is outside the final demo package; optical, electrical and acoustic measurements are not established by these records.

The December 7 supplied integration package contains `DEMO_KR.md`, `DEMO_UI_TEST_RESULTS.txt`, `DEMO_BLE_TEST_RESULTS.txt` and `MAC_UI_BUILD_EVIDENCE.txt`. An earlier integration ZIP is stored in the private archive. Public V2 tests and source are provided separately. Test counts from overlapping scopes are not added together. The matrix displacement cause and instrumented device performance remain open verification items.

## Repository and documentation

```text
firmware/                 Embedded source
hardware-handover/        Historical handover records
web/                      Web UI and simulation
docs/                     Design and test documentation
tools/                    Development and test tools
validation/               Validation records
releases/independent-v2/  Independent V2
```

[Architecture](docs/ARCHITECTURE.md) · [Algorithms](docs/ALGORITHMS.md) · [Design gallery](docs/portfolio/DESIGN_GALLERY.md) · [Web engineering](docs/portfolio/WEB_ENGINEERING.md) · [Hardware diagnostics](docs/portfolio/RECEIVER_HARDWARE_VALIDATION.md) · [V2 validation](releases/independent-v2/docs/VALIDATION.md) · [Contributions](CONTRIBUTIONS.md) · [Changelog](CHANGELOG.md)

Existing licenses, source credits and third-party notices apply unchanged.
<!-- INDUSTRIAL_APPLICATIONS_START -->

## Engineering competencies and industrial applications

The project is an embedded HMI prototype. The comparisons below relate its implemented software and verification methods to industrial engineering tasks, rather than claiming experience with production equipment or vehicles.

### Semiconductor IT — equipment control and validation

Samsung Electronics DS's TSP software development and Foundry equipment engineering descriptions cover equipment sequencing, embedded control, diagnostic software and automation. ASML's equipment software roles cover machine control, sensor-related software, integration and target/unit testing. The corresponding project problem was maintaining valid control state when sensor input or device communication became unreliable.

- **Implementation:** [`AngleInput::update()`](releases/independent-v2/sil/include/angle_input.h) and [`AnglePort::Adapter::sample()`](releases/independent-v2/sil/include/angle_port.h) validate 12-bit input (0–4095), reject invalid samples, and reset tracking after gaps exceeding 100 ms or changes in mode, profile or direction. [`DialLogic`](releases/independent-v2/sil/include/dial_logic.h) handles circular wraparound, rejects ambiguous 180-degree steps and accumulates fractional increments.
- **Verification:** [`test_adapter.cpp`](releases/independent-v2/sil/tests/test_adapter.cpp) covers positive and negative wraparound, invalid samples, 101 ms gaps, half-turn ambiguity, profile transitions and unsigned clock rollover. The recorded suite passed 1,000 bidirectional trials.
- **Application — Samsung DS / ASML:** For Samsung DS TSP software development, the input/state separation and requested/applied-state checks are transferable to equipment command sequencing, operator panels and automated regression. For Foundry equipment engineering, sample-gap recovery and diagnostic logs illustrate a method for isolating control and communication faults. For ASML, the modular C++ adapter and native tests illustrate sensor-interface development and software verification. These are transferable methods, not semiconductor process expertise, yield improvement, precision stage control or production equipment qualification.

### Mobile IT — embedded firmware and connected-device validation

Apple's firmware validation and Bluetooth firmware roles cover low-level hardware interfaces, wireless connectivity and integration troubleshooting. Samsung Electronics DX's system and middleware software job description includes firmware, graphics, UI and networking. The project addresses related problems through peripheral integration, display updates and communication-state validation in a two-MCU prototype.

- **Communication:** The December 7 integration separates requested brightness from receiver-reported application. The archived nine-case BLE host suite tests PWM polarity and readback mismatch, optional sensor/Matrix paths, session expiry and audio gating. A mismatched PWM readback must not produce a successful ACK.
- **Display:** Grouping adjacent changed 16×16 RGB565 tiles reduced full boot-frame host transfer calls from 225 to 15 (93.3% fewer). All 260 buffered frames matched a fresh reference; unchanged frames transmitted zero tiles. A separate original-renderer comparison recorded 193 passes.
- **Application — Apple / Samsung DX:** For Apple firmware validation, the nine BLE host cases and rejection of mismatched readback illustrate peripheral integration and wireless fault-reproduction methods. For Samsung DX system and middleware software, dirty-tile rendering and reference-frame comparison illustrate resource-aware display updates and correctness-preserving optimization. Both methods can support connected devices and wearable interfaces. These results are not Bluetooth stack development, RF characterization, measured display latency or mobile OS application development.

### Automotive IT — HMI and software-in-the-loop validation

Hyundai Motor's job families include infotainment and embedded vehicle software. Kia's historical vehicle-network quality role covers controller/network validation and test-case development. Hyundai Mobis's IVI MCU software and validation roles cover embedded controller development and specification-based evaluation; Hyundai WIA's May 2026 recruitment announcement includes mobility component control, system development and testing. Bosch's automotive SiL/HiL role covers C++, embedded integration and simulation tooling. The prototype provides a software-only test environment for related HMI state transitions and interface faults.

- **Implementation:** [`white_ui_core.h`](releases/independent-v2/sil/simulation/include/white_ui_core.h) separates UI state from angle input; [`white_ui_view.h`](releases/independent-v2/sil/simulation/include/white_ui_view.h) represents the view. [`replay_bridge.cpp`](releases/independent-v2/sil/simulation/replay_bridge.cpp) and [`replay.cjs`](releases/independent-v2/sil/replay.cjs) expose logical input and UI state through WASM and CSV replay.
- **Verification:** [`test_replay.cjs`](releases/independent-v2/sil/tests/test_replay.cjs) checks CSV validation, menu transitions, dwell, sample-loss recovery and virtual ACK. The V2 suite records 100 boundary sequences, 20,000 seeded virtual events, 16 pages/89 labels, and 88 non-Light routes including guarded or rejected actions. Two sample CSV outputs match expected files (97 + 6 rows in the integration comparison).
- **Application — Hyundai Motor / Kia / Hyundai Mobis / Hyundai WIA / Bosch:** Hyundai Motor: rotary HMI state/view separation and virtual replay can support cockpit interface prototyping. Kia: request/ACK consistency and connection-loss scenarios illustrate repeatable network-quality test design, not vehicle-network implementation. Hyundai Mobis: the two-MCU integration and 100 boundary sequences illustrate functional testing of embedded interfaces. Hyundai WIA: sensor-input validation and explicit state transitions illustrate component-control software verification methods, not drivetrain or robot-motion control. Bosch: shared C++ logic, WASM replay and deterministic regression illustrate software-in-the-loop methods. The project does not implement CAN, AUTOSAR, production ECU validation, formal HIL or ISO 26262 compliance.

### Company-specific engineering relevance

The following mapping uses published role descriptions as reference points for transferring the project's engineering methods. It does not imply employment, partnership, certification or eligibility.

| Company / field | Published role or activity | Project evidence and potential application |
| --- | --- | --- |
| [Samsung Electronics DS — TSP software development](https://www.samsung-dsrecruit.com/recruits/job_intro/testPackage_center/softwareDev.php) | Equipment sequencing, embedded control, UI, software quality and automation | Angle validation and C++ state transitions, requested/applied state separation, 1,000 bidirectional trials and CI; transferable to equipment operator interfaces and diagnostic regression |
| [Samsung Electronics DS — Foundry equipment engineering](https://www.samsung-dsrecruit.com/recruits/job_intro/foundry/constructionTech.php) | Equipment improvement and diagnostic/control/analysis software | Fault isolation, sample-gap recovery, repeatable tests and UART diagnostic records; transferable to equipment troubleshooting methods, not process or yield improvement evidence |
| ASML — equipment software | Machine control, integration and testing | Native input tests and modular C++ implementation; equipment interface and control-software verification methods |
| [Apple — firmware validation](https://jobs.apple.com/en-us/details/200644917-3401/firmware-validation-engineer) / [Bluetooth firmware](https://jobs.apple.com/en-us/details/200667156-3543/bluetooth-firmware-engineer-wireless-technologies-ecosystems) | Wireless integration, embedded interfaces and firmware debugging | Nine archived BLE host cases, readback-mismatch rejection and session recovery; connected-device integration and validation rather than Bluetooth stack implementation |
| [Samsung Electronics DX — system and middleware software](https://www.samsung.com/sec/about-us/careers/job-fields/kr/) | Firmware, graphics, UI and networking | RGB565 dirty-tile update, 225 to 15 host transfer calls and 260/260 matching frames; embedded display and device-integration methods |
| [Hyundai Motor — job families](https://talent.hyundai.com/team/introduction.hc) | Infotainment and embedded vehicle software | Rotary HMI, state/view separation, CSV/WASM replay and virtual faults; cockpit interface prototyping and regression |
| [Kia — vehicle network quality validation (historical recruitment listing, Saramin)](https://www.saramin.co.kr/zf_user/jobs/view?rec_idx=53635048) | Controller/network quality and test-case development | BLE request/ACK consistency, connection-loss scenarios and repeatable virtual input; analogous validation methods, not OTA or vehicle-network implementation |
| [Hyundai Mobis — IVI MCU software](https://careers.mobis.com/jobs-view?seq=2461) / [IVI software validation](https://careers.mobis.com/jobs-view?seq=4106) | Embedded controller development and specification-based functional evaluation | Two-MCU prototype, 100 boundary sequences, 20,000 deterministic virtual events and 16 UI pages; interface and functional regression methods |
| [Hyundai WIA — May 2026 recruitment announcement](https://www.hyundai-wia.com/pr/press_view.asp?flag=CAST&gubun=KO&keyCate=&keyField=&keyIdx=6229&keyWord=&page=1) | Mobility component control, system development and testing | Validated sensor input, explicit logical states, CSV replay and automated regression; transferable software validation methods, not drivetrain or robot-motion control experience |
| Bosch — automotive embedded C++ / SIL | Embedded integration and simulation tooling | Shared C++ state logic and WASM replay; software-only HMI regression and fault reproduction |

The role-specific comparison uses the public V2 code and archived integration records described below. Additional industrial requirements, including equipment-specific protocols, target timing, automotive networks and safety lifecycle processes, remain outside the demonstrated scope. The Kia listing is a third-party reproduction of a historical recruitment posting; check Kia's official recruitment site for current requirements. The Hyundai WIA reference is a recruitment announcement, not a detailed individual job specification.

### Evidence and reproducibility

| Engineering activity | Evidence / reproducibility | Scope |
| --- | --- | --- |
| Input and state logic | [Native test](releases/independent-v2/sil/tests/test_adapter.cpp), [replay test](releases/independent-v2/sil/tests/test_replay.cjs), [test runner](releases/independent-v2/sil/test.sh) | Public V2 software tests |
| Source-built simulation | [Build script](releases/independent-v2/sil/build.sh), [V2 validation](releases/independent-v2/docs/VALIDATION.md) | Public source and reference output comparison |
| Automated verification | [Angle CI](https://github.com/Dohyunee22/Adaptive-Interface-Engineering/actions/runs/47955630609), [SIL and browser CI](https://github.com/Dohyunee22/Adaptive-Interface-Engineering/actions/runs/47955630639) | Both passed at `b8d8eec` on 2026-12-08 |
| LCD optimization and BLE integration | `DEMO_UI_TEST_RESULTS.txt`, `DEMO_BLE_TEST_RESULTS.txt` | Archived December 7 host evidence; not all integration source is public |
| Embedded target resources | `MAC_UI_BUILD_EVIDENCE.txt`: ESP32-S3 RAM 80,340/327,680 B (24.5%); flash 1,059,569/1,966,080 B (53.9%) | Supplied build record; not runtime worst-case resource measurement |

Reproduce the public V2 tests using the build and test commands in [Run the public SIL](#run-the-public-sil). See [architecture](docs/ARCHITECTURE.md), [algorithms](docs/ALGORITHMS.md) and the [validation record](validation/VALIDATION.md). The integration log results are separate from public V2 CI; overlapping test counts are not added. Hardware operation was reported successful on December 7; instrumented reliability and active motor/FOC remain outside the verified scope.

The same development methods also apply to system firmware, communication-interface testing, sensor data processing and R&D test automation. Further study could focus on industrial protocols, timing measurements, target fault injection and HIL; these are proposed extensions, not completed work.

### Industry references

Career-field taxonomy and role references (2026-12-08). Additional company-specific sources are linked in the table above; historical postings are not current openings. The roles are examples of engineering requirements, not claims of eligibility, affiliation or endorsement.

- [Ajou University — ECE career fields](https://www.ajou.ac.kr/ece/introduction/career.do)
- [ASML — Computer science and software engineering](https://www.asml.com/en/careers/technical-fields/computer-science-jobs-software-engineering) · [Embedded Software Engineer](https://www.asml.com/en/careers/find-your-job/embedded-software-engineer-j00352651)
- [Apple — Firmware Validation Engineer](https://jobs.apple.com/en-us/details/200644917-3401/firmware-validation-engineer)
- [Bosch — Automotive SiL/HiL Embedded C++ Engineer](https://jobs.smartrecruiters.com/BoschGroup/744000154641689--epm-sil-hil-embedded-engineer-c-joining-bonus-)

<!-- INDUSTRIAL_APPLICATIONS_END -->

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

## SIL v1.1.0 — December 5 development record

Accessible Dial is a rotary interface developed for an embedded systems course in 2026. A single dial navigates menus, adjusts connected-device settings and operates local applications. Input handling and output state are separated so the interaction logic can be tested before integrating physical peripherals.

The browser lab uses selected firmware C++ modules compiled to WebAssembly for software-in-the-loop (SIL) testing.

**Milestone as of December 5, 2026:** SIL v1.1.0 verified; both ESP32 targets built; partial USB-only Receiver bench validation recorded on December 5, 2026. Physical Sender integration and full system acceptance were pending at this stage.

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
