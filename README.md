<p align="center">
  <img src="docs/portfolio/media/accessible-dial-logo.svg" alt="Accessible Dial — White Edition" width="390" />
</p>

# Accessible Dial

English | [한국어](README_KR.md)

C++ · FreeRTOS · ESP32-S3 / ESP32 · BLE · WebAssembly

Accessible Dial is an embedded systems course project that uses rotary and dwell input to control lighting and navigate menus. An ESP32-S3 processes angle input and drives the LCD; an ESP32 controls peripherals in response to BLE requests. The December 7 integration is the device baseline. Subsequent R3.1 work investigates input boundary handling and uncertainty between sensor samples in a separate host research environment.

[Web SIL demo](https://accessible-dial-white.netlify.app/) · Hardware validation · [Contributions](CONTRIBUTIONS.md) · [R3.1 source](research/accessible-dial-r31-20261210/README.md)

## 1. Architecture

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

The Sender converts angle samples into rotary movement and updates menu state, LCD snapshots and output requests. The Receiver manages RGB PWM, the LED matrix, buzzer and CdS sensor. The earlier MQTT/Node-RED implementation is a separate reference path, not a required stage of the BLE connection.

| Component | Source |
|---|---|
| Angle input and residual | angle_input.h, dial_logic.h |
| Menu and state transitions | white_ui_core.h, AccessibleRuntime.hpp |
| BLE and session | BleWire.h, session.h |
| LCD | BufferedLCDPanel.h |
| Receiver outputs | board.h |

## 2. Interaction and display

![White Edition UI design](releases/independent-v2/docs/assets/original-ui-board.png)

The White Edition LCD and web interface use geometric icons and colors inspired by Bauhaus design. Menus, value changes and selection share the rotary/dwell interaction. The display and audio cues report selection and output state; Quiet mode limits audio feedback.

| Feature | Implementation |
|---|---|
| Rotary UI | 16 pages, 89 menu labels, sensitivity settings |
| Lighting | 0–100% logical brightness, RGB PWM and acknowledgment |
| Ambient light | CdS sensor, recommendation preview and user approval |
| Peripherals | 72-pixel LED matrix, buzzer, Sound Sculpture, Secret Melody |
| Local services | Focus/countdown timer, stopwatch, presets, capsules, Blocks |
| SIL | Virtual sensors, CSV replay and browser interface |

[Design gallery](docs/portfolio/DESIGN_GALLERY.md) · Web UI source · Stylesheet · Audio UI · Studio Groove landscape · Portrait

<img src="docs/portfolio/media/white-studio-banner.svg" alt="Accessible Dial — White Studio" width="360" />

[![SIL build](https://github.com/Dohyunee22/Adaptive-Interface-Engineering/actions/workflows/portfolio-web-regression.yml/badge.svg?branch=portfolio-clean-20261207-220617)](https://github.com/Dohyunee22/Adaptive-Interface-Engineering/actions/workflows/portfolio-web-regression.yml)

[![Angle input tests](https://github.com/Dohyunee22/Adaptive-Interface-Engineering/actions/workflows/angle-input-porting.yml/badge.svg?branch=portfolio-clean-20261207-220617)](https://github.com/Dohyunee22/Adaptive-Interface-Engineering/actions/workflows/angle-input-porting.yml)

<a href="https://accessible-dial-white.netlify.app/">
  <img src="docs/portfolio/media/sil-light-preview.png" alt="SIL demo: rotary controls, LCD and virtual brightness" width="680" />
</a>

```mermaid
flowchart LR
    I[Rotary input] --> A[Input adapter]
    A --> C[C++ controller]
    C --> L[LCD / local services]
    C -->|MQTT request| R[ESP32 Receiver]
    R -->|State report| C
    C -. Shared modules .-> W[WASM / SIL lab]
```

## 3. Firmware

### Input and tasks

Input handling covers angle wrap, direction reversal, invalid samples and half-turn ambiguity. The existing input handler resets its reference after a sample gap greater than 100 ms. The application uses a fixed 32-entry event queue and a statically allocated FreeRTOS task. State processing and display output are separated through snapshots; the queue and snapshots are protected by locks.

### BLE requests and acknowledgments

```mermaid
sequenceDiagram
  participant S as Sender
  participant R as Receiver
  participant O as 출력 제어기
  R->>S: 장치 식별, 역할, 세션 개설
  R->>S: 애플리케이션 상태 조회
  S-->>R: 세션, 요청 ID, 목표값
  R->>O: 밝기 적용
  O-->>R: PWM Readback
  alt 목표값 일치
    R->>S: 세션 및 요청 ID와 ACK
    S-->>R: ACK 승인 또는 거절
  else 목표값 불일치
    Note over R,O: 성공 ACK 미전송
  end
  R->>S: Heartbeat 및 센서·지원 기능 보고
```

Requested output and confirmed output are stored separately. ACK processing checks the session token, connection epoch and request ID. The receiver ownership lease is 2,200 ms; expiry clears the matrix and stops audio. PWM readback checks the output setting, not measured light intensity.

### LCD output

The renderer compares 240×16 RGB565 strips and sends only changed 16×16 tiles. Recorded strip-buffer memory use is 15,872 bytes. In the host tests, duplicate frames generated no transfers, and boot transfers dropped from 225 to 15. Matrix column correction, display power transitions and audio state were also tested.

## 4. Rotary input research (R3.1)

December 10, 2026. At maximum brightness, continued outward rotation could leave a residual that delayed the next inward input. EndpointSync addresses this boundary case. The subsequent models examine feasible motion paths between observations and classify motion patterns.

| Model | Implementation |
|---|---|
| EndpointSync | Boundary residuals and target synchronization |
| R1 / PathConsensus | Feasible states and paths under assumed error and travel bounds |
| Q-Intent | 4×4 complex density matrix for stationary, fine, fast and repeated-reversal motion |
| TimedObserver | Normalization to 25 ms windows |
| VirtualPolicy | Commit a virtual target only on agreement; hold or refer to baseline records on ambiguity or computation limits |

R3.1 analyzes host replay records that include the EndpointSync correction. The research models have not been deployed to the device firmware or the web demo. Q-Intent uses mathematical tools from quantum information theory on a conventional CPU, not quantum hardware.

[Research overview](docs/research/accessible-dial-r31/OVERVIEW_EN.md) · [Engineering notes (Korean)](research/accessible-dial-r31-20261210/ENGINEERING_GUIDE_KR.md) · [Source and tests](research/accessible-dial-r31-20261210/README.md)

## 5. Validation records

### December 7 integration

| Host/SIL test | Recorded result |
|---|---:|
| Reference renderer / RGB565 frames | 193/193 · 260/260 |
| WASM sample replay | 103 matching rows |
| Bidirectional input / transition and ACK boundaries | 1,000 · 100 |
| Non-light menu routes | 88 reached (including guards) |
| Deterministic virtual events | 20,000 PASS |
| BLE host integration | 9/9 |
| Sender / Receiver target compilation | macOS record 2/2 |

Developer-reported hardware validation covers rotary input and LCD, RGB/PWM, matrix, buzzer, CdS, touch, BLE and MQTT/Node-RED, extended operation and accessibility evaluation. The published records establish the available evidence; raw measurements are not independently verified here. Active haptics were reported as tested separately. Motor output is disabled in the archived BLE firmware, so this is not evidence of integrated active motor control or motor safety.

UI test log · BLE test log · Mac build · Hardware record

### December 10 research

| Host test | Result |
|---|---:|
| EndpointSync / R1 / R3.1 unit tests | 17/17 · 12/12 · 16/16 |
| R2 density matrix updates | 2,000 |
| Reduced path / cadence comparisons | 2,592 · 126 |
| Integrated replay and baseline equality | 18/18 |
| Malformed input rejection / observer fault recovery | 4/4 · 90/90 |

These are records from the full host research package. Regression tests overlapping the December 7 suite are not added to its totals. The path model stopped making decisions in 48 of 90 contexts. Keeping or removing coherence changed neither the maximum-score class across 2,340 classifications nor the virtual policy targets. An additional control benefit or human-intent accuracy has not been established.

## 6. Reproduction

For the existing integration, see the baseline source and web build notes.

The complete December 7 reproduction package is not present in the current tree. Archived source links may point to earlier commits.

Run the independent public R3.1 Python model tests from the repository root:

```bash
cd research/accessible-dial-r31-20261210
bash RUN_MODEL_TESTS.command
```

Full C++ replay requires the fixtures and traces of the separate host package. README changes do not redeploy the web demo. Release notes

## 7. Development and attribution

| Stage | Contribution and scope |
|---|---|
| Dec 5 · Porting kit V2 | Portfolio author: angle adapter, CSV replay, WASM/SIL tests and handover |
| Teammate's `haptic25.zip` | Teammate: angle input, LCD, USB/BLE and reference haptic interface; no original motor-control source in the shared archive |
| LCD Stability V2 | Portfolio author: restoration of 16 pages and 89 labels, LCD buffering and screen recovery |
| Dec 7 · BLE integration | Portfolio author: Sender/Receiver integration, matrix position correction, audio/ambient handling, correction of 13 `word()` identifier conflicts and handover |
| Dec 10 · R3.1 | AI-assisted follow-up host research and validation based on the existing integration |

See [CONTRIBUTIONS.md](CONTRIBUTIONS.md) for software architecture, UI/UX, logo, audio and promotional work, and shared contributions. Existing licenses and teammate source rights remain unchanged. `HapticEngine.h` and `MotorController.hpp` in the archived BLE integration are unchanged from the shared source.

<!-- ACCESSIBLE_DIAL_SOURCE_INDEX_START -->
## Source and validation references

Links refer to the actual tracked path or an earlier public commit. The BLE snapshot and the R3.1 host models are separate.

| Area | Files |
|---|---|
| Sender · input | [angle_input.h (archive)](https://github.com/Dohyunee22/Adaptive-Interface-Engineering/blob/c15c62e625afd09840a93e35e6aee27edafa7dcd/releases/2026-12-07-hardware-verified/firmware/HapticKnobAutoTune/src/accessible_kit/angle_input.h) · [dial_logic.h (archive)](https://github.com/Dohyunee22/Adaptive-Interface-Engineering/blob/c15c62e625afd09840a93e35e6aee27edafa7dcd/releases/2026-12-07-hardware-verified/firmware/HapticKnobAutoTune/src/accessible_kit/dial_logic.h) · [AngleReplay.hpp (archive)](https://github.com/Dohyunee22/Adaptive-Interface-Engineering/blob/c15c62e625afd09840a93e35e6aee27edafa7dcd/releases/2026-12-07-hardware-verified/firmware/HapticKnobAutoTune/src/accessible_kit/AngleReplay.hpp) |
| Sender · application | [AccessibleApp.cpp (archive)](https://github.com/Dohyunee22/Adaptive-Interface-Engineering/blob/c15c62e625afd09840a93e35e6aee27edafa7dcd/releases/2026-12-07-hardware-verified/firmware/HapticKnobAutoTune/AccessibleApp.cpp) · [AccessibleRuntime.hpp (archive)](https://github.com/Dohyunee22/Adaptive-Interface-Engineering/blob/c15c62e625afd09840a93e35e6aee27edafa7dcd/releases/2026-12-07-hardware-verified/firmware/HapticKnobAutoTune/AccessibleRuntime.hpp) · [white_ui_core.h (archive)](https://github.com/Dohyunee22/Adaptive-Interface-Engineering/blob/c15c62e625afd09840a93e35e6aee27edafa7dcd/releases/2026-12-07-hardware-verified/firmware/HapticKnobAutoTune/src/accessible_kit/white_ui_core.h) |
| BLE | [BleWire.h (archive)](https://github.com/Dohyunee22/Adaptive-Interface-Engineering/blob/c15c62e625afd09840a93e35e6aee27edafa7dcd/releases/2026-12-07-hardware-verified/firmware/HapticKnobAutoTune/BleWire.h) · [BufferedLCDPanel.h (archive)](https://github.com/Dohyunee22/Adaptive-Interface-Engineering/blob/c15c62e625afd09840a93e35e6aee27edafa7dcd/releases/2026-12-07-hardware-verified/firmware/HapticKnobAutoTune/BufferedLCDPanel.h) · [session.h (archive)](https://github.com/Dohyunee22/Adaptive-Interface-Engineering/blob/c15c62e625afd09840a93e35e6aee27edafa7dcd/releases/2026-12-07-hardware-verified/receiver/ble_central/src/session.h) · [board.h (archive)](https://github.com/Dohyunee22/Adaptive-Interface-Engineering/blob/c15c62e625afd09840a93e35e6aee27edafa7dcd/releases/2026-12-07-hardware-verified/receiver/ble_central/src/board.h) |
| UI | [index.template.html (archive)](https://github.com/Dohyunee22/Adaptive-Interface-Engineering/blob/c15c62e625afd09840a93e35e6aee27edafa7dcd/releases/2026-12-07-hardware-verified/original_web/source/index.template.html) · [bauhaus.css (archive)](https://github.com/Dohyunee22/Adaptive-Interface-Engineering/blob/c15c62e625afd09840a93e35e6aee27edafa7dcd/releases/2026-12-07-hardware-verified/accessible/bauhaus.css) · [music.js (archive)](https://github.com/Dohyunee22/Adaptive-Interface-Engineering/blob/c15c62e625afd09840a93e35e6aee27edafa7dcd/releases/2026-12-07-hardware-verified/lab/music.js) · [studio-groove-16x9.mp4 (archive)](https://github.com/Dohyunee22/Adaptive-Interface-Engineering/blob/c15c62e625afd09840a93e35e6aee27edafa7dcd/releases/2026-12-07-hardware-verified/original_web/site/assets/media/studio-groove-16x9.mp4) · [studio-groove-9x16.mp4 (archive)](https://github.com/Dohyunee22/Adaptive-Interface-Engineering/blob/c15c62e625afd09840a93e35e6aee27edafa7dcd/releases/2026-12-07-hardware-verified/original_web/site/assets/media/studio-groove-9x16.mp4) · [DESIGN_GALLERY.md](docs/portfolio/DESIGN_GALLERY.md) |
| Validation | [DEMO_UI_TEST_RESULTS.txt (archive)](https://github.com/Dohyunee22/Adaptive-Interface-Engineering/blob/c15c62e625afd09840a93e35e6aee27edafa7dcd/releases/2026-12-07-hardware-verified/DEMO_UI_TEST_RESULTS.txt) · [DEMO_BLE_TEST_RESULTS.txt (archive)](https://github.com/Dohyunee22/Adaptive-Interface-Engineering/blob/c15c62e625afd09840a93e35e6aee27edafa7dcd/releases/2026-12-07-hardware-verified/DEMO_BLE_TEST_RESULTS.txt) · [MAC_UI_BUILD_EVIDENCE.txt (archive)](https://github.com/Dohyunee22/Adaptive-Interface-Engineering/blob/c15c62e625afd09840a93e35e6aee27edafa7dcd/releases/2026-12-07-hardware-verified/MAC_UI_BUILD_EVIDENCE.txt) · [HARDWARE_VALIDATION_20261207.md (archive)](https://github.com/Dohyunee22/Adaptive-Interface-Engineering/blob/c15c62e625afd09840a93e35e6aee27edafa7dcd/docs/HARDWARE_VALIDATION_20261207.md) · [INTEGRATION_VALIDATION_20261207.md](docs/INTEGRATION_VALIDATION_20261207.md) · [RECEIVER_HARDWARE_VALIDATION.md](docs/portfolio/RECEIVER_HARDWARE_VALIDATION.md) · [RELEASE_NOTES_20261207.md (archive)](https://github.com/Dohyunee22/Adaptive-Interface-Engineering/blob/c15c62e625afd09840a93e35e6aee27edafa7dcd/docs/RELEASE_NOTES_20261207.md) |
| R3.1 | [ENGINEERING_GUIDE_KR.md](research/accessible-dial-r31-20261210/ENGINEERING_GUIDE_KR.md) · [consensus.py](research/accessible-dial-r31-20261210/research/rotary_consensus/src/consensus.py) · [qintent.py](research/accessible-dial-r31-20261210/research/qintent/src/qintent.py) · [models.py](research/accessible-dial-r31-20261210/research/r31/models.py) · [RUN_MODEL_TESTS.command](research/accessible-dial-r31-20261210/RUN_MODEL_TESTS.command) |

[Earlier detailed README](https://github.com/Dohyunee22/Adaptive-Interface-Engineering/blob/8efcaca4f6aaa23603cd127ed52b5ffe35f2af67/README.md)

<!-- ACCESSIBLE_DIAL_SOURCE_INDEX_END -->
