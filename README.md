<p align="center">
  <img src="docs/portfolio/media/accessible-dial-logo.svg" alt="Accessible Dial — White Edition" width="390" />
</p>

# Accessible Dial

English | [한국어](README_KR.md)

Embedded systems · Distributed control · C++ · FreeRTOS · ESP32-S3 / ESP32 · BLE · WebAssembly

A rotary human–machine interface (HMI) that separates user interaction from peripheral control. The project addresses reliable input interpretation, state synchronization across two microcontrollers, display consistency, bounded resource use and repeatable software verification. Developed for an embedded systems course; the software implementation and integration were carried out by the project developer, with team contributions documented separately. The project also integrates a Bauhaus-inspired HMI design system, visual identity, sonic feedback and promotional media.

[Browser SIL demo](https://accessible-dial-white.netlify.app/) · [Hardware validation](docs/HARDWARE_VALIDATION_20261207.md) · [Release notes](docs/RELEASE_NOTES_20261207.md) · [Contributions](CONTRIBUTIONS.md)

<p align="center">
  <a href="https://accessible-dial-white.netlify.app/">
    <img src="releases/2026-12-07-hardware-verified/preview/Accessible_Dial_LCD.png" alt="Circular LCD software preview: boot, brightness, ambient trend, timer, Blocks and audio guide" width="820" />
  </a>
</p>
<p align="center"><sub>LCD software preview — click to open the browser SIL demo.</sub></p>

<!-- hardware-photo-start -->
<!-- hardware-photo-end -->

## 1. System architecture

```mermaid
flowchart LR
  E[Rotary angle input] --> A[ESP32-S3 Sender]
  subgraph S[Sender firmware]
    A --> Q[Event queue]
    Q --> F[Application state machine]
    F --> D[Display snapshot]
    D --> L[Buffered circular LCD]
    F <--> P[BLE protocol and session]
  end
  P <-->|GATT requests and reports| R[ESP32 Receiver]
  subgraph B[Receiver firmware]
    R --> O[Output controller]
    O --> RGB[RGB PWM]
    O --> M[LED matrix]
    O --> Z[Buzzer]
    C[IO Cube CdS] --> R
    O --> V[Output readback]
    V --> R
  end
```

The Sender owns the application state, interprets rotation and dwell, generates UI snapshots, and issues output requests. The Receiver manages peripheral output and reports sensor/capability information and acknowledgements. A separate virtual platform uses selected C++ modules compiled to WebAssembly; it does not control the physical device. Receiver_v5 (including MQTT/Node-RED) and exact_output are retained reference paths, not additional mandatory stages of the current BLE connection.

| Layer | Responsibility | Source |
|---|---|---|
| Input | Sensor health, angle wrap, residual movement and dwell | [angle_input.h](releases/2026-12-07-hardware-verified/firmware/HapticKnobAutoTune/src/accessible_kit/angle_input.h), [dial_logic.h](releases/2026-12-07-hardware-verified/firmware/HapticKnobAutoTune/src/accessible_kit/dial_logic.h) |
| Application | Menu state, transitions, timers, preferences, virtual services | [white_ui_core.h](releases/2026-12-07-hardware-verified/firmware/HapticKnobAutoTune/src/accessible_kit/white_ui_core.h), [AccessibleRuntime.hpp](releases/2026-12-07-hardware-verified/firmware/HapticKnobAutoTune/AccessibleRuntime.hpp) |
| Transport | Framing, connection epoch, request/response and session ownership | [BleWire.h](releases/2026-12-07-hardware-verified/firmware/HapticKnobAutoTune/BleWire.h), [session.h](releases/2026-12-07-hardware-verified/receiver/ble_central/src/session.h) |
| Presentation | Snapshot-based LCD rendering and incremental RGB565 transfers | [BufferedLCDPanel.h](releases/2026-12-07-hardware-verified/firmware/HapticKnobAutoTune/BufferedLCDPanel.h) |
| Hardware abstraction | PWM output/readback, matrix, audio, ambient sensing | [board.h](releases/2026-12-07-hardware-verified/receiver/ble_central/src/board.h) |
| Verification | Host stubs, protocol integration tests, WASM and browser regression | [tests](releases/2026-12-07-hardware-verified/tests/), [BLE tests](releases/2026-12-07-hardware-verified/receiver/ble_central/tests/), [SIL source](releases/2026-12-07-hardware-verified/original_web/) |

## 2. Implemented functionality

| Subsystem | Function |
|---|---|
| Rotary HMI | 16 pages, 89 menu labels; rotation/dwell navigation, sensitivity and settings |
| Lighting | Continuous 0–100% logical brightness, RGB PWM output and acknowledgement |
| Context | CdS ambient input through the IO Cube; preference preview, explicit approval and deadband |
| Visual feedback | Circular LCD, semantic LED matrix, 72-pixel frame handling |
| Audio | Buzzer, Secret Melody, Sound Sculpture, Quiet mode, capability-dependent playback |
| Services | Countdown/focus timer, stopwatch, presets, capsules and Blocks game |
| Communication | BLE Sender/Receiver integration, status reporting, session ownership and recovery |
| Virtual platform | Browser-based SIL, synthetic sensor input, deterministic input replay |

Touch and MQTT/Node-RED hardware integration checks are complete. Active haptic validation was completed separately. The archived BLE firmware has motor output disabled; it is not the active motor-control implementation.

### 2.1 HMI, UI/UX and product identity

<p align="center">
  <img src="releases/2026-12-07-hardware-verified/original_web/site/assets/original-ui-board.png" alt="White Edition UI design concept board" width="820" />
</p>
<p align="center"><sub>Original White Edition design concept — visual identity and interface states.</sub></p>

I designed and implemented the interface, interaction model, logo and audiovisual direction alongside the embedded control software. The White Edition uses a Bauhaus-inspired visual language: geometric forms, a restrained background, primary-color accents and a consistent hierarchy. The same identity connects the circular LCD, browser interface, feedback sounds and promotional media.

| Design layer | Implementation and intent |
|---|---|
| HMI and interaction | A shared rotary interaction grammar for menu navigation, value adjustment and local applications; state-dependent input handling and visible confirmation of commands. |
| UI system | Circular LCD layouts, typography, geometric icons, boot and screen transitions, color hierarchy and state-dependent rendering. |
| UX and multimodal feedback | Visual, audio and touch interactions communicate selection, boundaries, confirmation and device status; Quiet mode provides an alternative to continuous audible feedback. |
| Visual identity | Accessible Dial logo, White Edition palette, geometric composition and a consistent presentation across physical and web interfaces. |
| Sonic identity | Interaction sounds, musical scales, melodies and Sound Sculpture; audio is treated as part of the interface rather than an unrelated peripheral effect. |
| Promotional direction | Music direction and advertising music, together with the Studio Groove promotional edits, extend the same visual and sonic identity beyond the operational UI. |
| Implementation consistency | C++ UI logic and rendering references are reused in the SIL environment; reference-frame and browser regression tests check software behavior independently of the visual concept. |

The design process connected interaction requirements to software states, output rendering and feedback behavior. Visual identity and audiovisual content were designed as a coordinated system rather than added as independent decoration. My contribution covered software architecture, firmware/web integration, UI/UX, logo design, music and promotional content direction, and verification; team and third-party contributions remain documented separately.

**Design evidence:** [White Edition concept board](releases/2026-12-07-hardware-verified/original_web/site/assets/original-ui-board.png) · [LCD preview](releases/2026-12-07-hardware-verified/preview/Accessible_Dial_LCD.png) · [Design gallery](docs/portfolio/DESIGN_GALLERY.md) · [Logo and browser UI source](releases/2026-12-07-hardware-verified/original_web/source/index.template.html) · [Bauhaus stylesheet](releases/2026-12-07-hardware-verified/accessible/bauhaus.css) · [Audio UI](releases/2026-12-07-hardware-verified/lab/music.js) · [Studio Groove — landscape](releases/2026-12-07-hardware-verified/original_web/site/assets/media/studio-groove-16x9.mp4) · [Studio Groove — portrait](releases/2026-12-07-hardware-verified/original_web/site/assets/media/studio-groove-9x16.mp4).

## 3. Reliability engineering

### 3.1 Input integrity and state-machine design

Angle input is converted to logical movement rather than directly interpreting every sensor value as a command. Wrap-around, reversal, invalid samples, half-turn ambiguity and counter rollover are exercised in the input tests. A sampling gap exceeding 100 ms resets the input baseline, preventing inferred movement across unavailable data. Mode/profile transitions and sensor-loss cases are covered by regression tests.

The application represents interaction as state transitions, with explicit guards for unavailable features and conflicting activities. Timer, stopwatch, game and lighting transitions are tested at boundaries. Ambient recommendations remain previews until confirmed; a pending lighting request is distinguished from acknowledged output.

### 3.2 Task and memory architecture

The application runtime uses a bounded 32-entry event queue, protected by synchronization, and a statically allocated FreeRTOS application task. Non-sample events use a lower queue admission limit. Busy/unavailable conditions return an error instead of silently accepting a command. Display snapshots are shared under a lock, separating state processing from presentation. These are implementation-level resource controls, not measured worst-case scheduling guarantees.

### 3.3 BLE protocol and output consistency

```mermaid
sequenceDiagram
  participant S as Sender
  participant R as Receiver
  participant O as Output controller
  R->>S: Identify, role and session open
  R->>S: Poll application state
  S-->>R: Session, request ID, target
  R->>O: Apply requested brightness
  O-->>R: PWM readback
  alt Readback matches target
    R->>S: ACK with session and request ID
    S-->>R: ACK accepted or rejected
  else Readback mismatch
    Note over R,O: No successful ACK
  end
  R->>S: Heartbeat and sensor/capability report
```

- Bounded GATT chunks, line lengths and reply buffers; malformed input and protocol sequencing are checked.
- Connection epochs and session tokens separate old and current owners. Acknowledgements are tied to requests and validated against logical output readback.
- Receiver heartbeat and ownership lease: the implementation uses a 2,200 ms lease. Expiry invalidates ownership, blanks the matrix and stops stale audio; generation identifiers prevent old audio plans from becoming current.
- Optional sensor, matrix and audio capabilities are reported to the Sender. Playback is guarded by connectivity, sensor validity, Quiet state and activity conflicts.

PWM readback verifies the software/peripheral setting; it is not a measurement of emitted light. Lease duration is a configured threshold, not a measured end-to-end recovery bound.

### 3.4 LCD and peripheral consistency

The renderer compares previous and current 240×16 RGB565 strips, updates only changed 16×16 tiles, and skips duplicate frames. The documented strip-buffer footprint is 15,872 bytes. This avoids unnecessary erase/redraw operations and reduces SPI transactions without requiring a full 240×240 framebuffer. Host tests compare incremental output against fresh reference renders and exercise LCD worker recovery, delayed snapshots, power transitions and game entry/exit.

The matrix path checks frame decoding and maintains all 72 logical pixels. A bounded column-shift correction is available for display alignment. Audio plans are revision/generation checked; missing peripherals and connection loss are exercised in tests. Logical range, pixel and buffer tests are distinct from physical waveform, optical and acoustic measurements.

### 3.5 Software-in-the-loop and reproducible builds

Selected C++ logic is compiled to WASM and exercised through a virtual adapter. The same input scenarios can be replayed from CSV; reference renderer comparisons and deterministic random events check state transitions and output consistency. Host stubs allow testing of actual Sender/Receiver software without energizing hardware. GitHub Actions builds the SIL site from source, runs core and Chromium interaction regressions, and creates a checksummed static-site artifact. Snapshot CI separately verifies the archived source and runs its Host/SIL suite.

Generated WASM files are excluded from current Git tracking. The archive restoration utility verifies the six historical artifacts against their original SHA-256 manifests; normal source-based builds remain available.

## 4. Verification evidence

| Test | Recorded result |
|---|---:|
| Original renderer comparisons | 193/193 PASS |
| Buffered RGB565 frames | 260/260 PASS |
| Duplicate LCD frames | 0 tile transfers |
| Full boot transfer count (host) | 15 vs. 225 baseline tile transfers |
| WASM sample replay | 103 reference rows PASS |
| Bidirectional rotary trials | 1,000 PASS |
| State/ACK boundary sequences | 100 PASS |
| Non-Light menu routes | 88 exercised (including guards) |
| Deterministic virtual events | 20,000 PASS |
| BLE host integration | 9/9 PASS |
| GitHub PR checks, commit `0a51080` | 4 successful, 0 failed, 1 tag-only job skipped |

These counts describe test coverage and observed results, not field reliability rates. The original [UI results](releases/2026-12-07-hardware-verified/DEMO_UI_TEST_RESULTS.txt), [BLE results](releases/2026-12-07-hardware-verified/DEMO_BLE_TEST_RESULTS.txt), [Mac build evidence](releases/2026-12-07-hardware-verified/MAC_UI_BUILD_EVIDENCE.txt) and [CI run](https://github.com/Dohyunee22/Adaptive-Interface-Engineering/actions/runs/47813239788) are retained as evidence.

### Physical hardware validation — completed (2026-12-07)

| Hardware check | Result |
|---|---|
| Measured rotary input, Sender state machine and LCD integration | Completed |
| RGB optical output and PWM waveform, LED matrix pixel output | Completed |
| Buzzer listening and acoustic measurement | Completed |
| CdS ambient light sensing through the IO Cube and touch input | Completed |
| BLE, MQTT and Node-RED hardware integration | Completed |
| Long-duration stability and user accessibility evaluation | Completed |
| Active haptic validation | Completed separately |

Physical validation results are based on the developer's completed hardware tests. The archived BLE snapshot and the separately tested active-haptic implementation are distinguished in the [hardware validation record](docs/HARDWARE_VALIDATION_20261207.md).

## 5. Engineering relevance

| Area | Transferable experience demonstrated by this project |
|---|---|
| Automotive embedded/HMI | State-machine design, distributed node synchronization, output confirmation, timeout and degraded-state handling |
| Semiconductor and equipment software | Peripheral interfaces, register/sensor data interpretation, bounded buffers, diagnostic paths and reproducible regression |
| System architecture and firmware | Layered responsibility, hardware abstraction, RTOS task structure, protocol contracts and resource trade-offs |
| Verification and validation | Host/SIL separation, fault injection through stubs, boundary tests, reference-output comparison, CI and artifact traceability |

This is a microcontroller-based engineering prototype, not an automotive ECU production implementation, ASIC/RTL design, or an ISO 26262-certified system. The relevance is in the design and verification methods, not an assertion of industry qualification.

## 6. Repository and reproduction

The [December 7 hardware-confirmed snapshot](releases/2026-12-07-hardware-verified/) is the source reference for the current BLE integration. Earlier releases are retained as development history. For host-only verification, clone with full history (not a shallow clone), then run from the repository root:

```bash
python3 tools/restore_release_wasm.py
cd releases/2026-12-07-hardware-verified
shasum -a 256 -c RELEASE_SHA256.txt
bash RUN_RELEASE_CHECKS.command
```

For web-only verification, see [SIL build instructions](releases/2026-12-07-hardware-verified/original_web/README.md). The hosted demo is independent of physical hardware and is not automatically redeployed by README changes. See [hardware validation](docs/HARDWARE_VALIDATION_20261207.md), [release notes](docs/RELEASE_NOTES_20261207.md), and [contributions](CONTRIBUTIONS.md) for scope and attribution.

<!-- ACCESSIBLE_DIAL_INTEGRATION_HISTORY_START -->
## Development History & Contributions

As of December 7, 2026, the existing Accessible Dial rotary-first UI and C++ state machine were integrated with a teammate's haptic share package, followed by LCD and BLE demonstration debugging.

| Stage | Deliverable | Contribution and scope |
| --- | --- | --- |
| Mid-review | `AccessibleDial_Angle_Input_Porting_Kit_V2` (2026-12-05) | My contribution: input adapter preserving existing angle sensing, CSV replay, WASM/SIL verification, and handover documentation |
| Teammate handover | `haptic25.zip` (HAPTIC ONE — TEAM SHARE) | Teammate: shared angle input, LCD, USB/BLE and reference haptic model. Original active motor-control implementation not included |
| Software merge | Accessible Dial / LCD Stability V2 | My contribution: restoration and preservation of the original 16 pages and 89 menus, LCD buffering and display recovery, regression verification |
| Integration and debugging | `AccessibleDial_Team_Handover_BLE_20261207` | My contribution: Sender/Receiver BLE integration, matrix coordinate correction feature, audio and ambient-state handling, correction of 13 Arduino `word()` identifier conflicts, and team handover |

### Verification Evidence by Version

| Verification | Recorded result |
| --- | --- |
| Mid-review V2 | 19 archived source files matched; WASM hash matched; 1,000 bidirectional input trials and 20,000 virtual events passed |
| December 7 BLE integration | 193 original renderer frame comparisons; 260 buffered RGB565 frames; 16 pages and 89 menus; 9/9 host BLE tests passed |
| Target builds | Sender ESP32-S3 and Receiver ESP32 compiled successfully (2/2), according to the user's Mac logs |
| Physical integration | Per-feature physical integration and long-duration hardware verification are not established by the supplied packages |

The angle-input Porting Kit V2 and LCD Stability V2 are distinct deliverables. Individual test counts may overlap and are not summed. Evidence: package `README_KR.md`, `HANDOVER_KR.md`, `TEST_RESULTS.txt`, and integrated `DEMO_KR.md`, `DEMO_UI_TEST_RESULTS.txt`, `DEMO_BLE_TEST_RESULTS.txt`, `TEAM_DEMO_START_KR.md`.

### Haptic Integration Scope and Source Ownership

The teammate's `haptic25` reference haptic interface was used for software integration. The shared package does not include active motor control, FOC, or calibration. `HapticEngine.h` and `MotorController.hpp` remain byte-identical to the shared package in the latest BLE integration. Physical active haptic integration and safety remain unverified. Publication or redistribution of teammate-provided source requires the rights holder's consent; existing contributions and licenses are preserved.
<!-- ACCESSIBLE_DIAL_INTEGRATION_HISTORY_END -->
