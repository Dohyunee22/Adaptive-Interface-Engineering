# Accessible Dial

**Rotary HMI and distributed embedded-control experiment** · ESP32-S3 / ESP32 · C++ · FreeRTOS · BLE · WebAssembly

[한국어](README_KR.md) · [Web SIL demo](https://accessible-dial-white.netlify.app/)

A two-person course project separating rotary input processing and peripheral control across two microcontrollers. The main problems are preventing invalid input from becoming a command, distinguishing requested and acknowledged outputs across nodes, and updating a display with limited memory. This description refers to the December 7, 2026 integration archive and recorded development tests. It is not a product with established field reliability or demonstrated accessibility improvement.

![Accessible Dial — White Edition](docs/portfolio/media/accessible-dial-logo.svg)

## 1. Problems and choices

| Problem | Implementation choice | Scope |
| --- | --- | --- |
| Angle wrap, missing samples, sensor errors | Convert to logical rotary input; reset baseline on invalid/long-gap samples | Input interpretation, not validated user-intent classification |
| Output inconsistency between MCUs | Session, request ID, ACK and connection state | Logical output consistency, not measured optical or tactile output |
| Repeated LCD transfers | Compare RGB565 strips and batch adjacent dirty tiles | Host pixel equality and transfer calls, not measured SPI time |
| Regression without hardware | Compile selected C++ modules to WASM and use hardware doubles | SIL is not physical hardware or a complete firmware emulator |

## 2. System structure

The first diagram shows logical input/output flow; the second shows BLE request and response directions. The integrated BLE path is distinct from earlier MQTT/Node-RED experiments.

```mermaid
flowchart LR
    A[Rotary input] --> B[Sender / input decoder]
    B --> C[Event queue / state machine]
    C --> D[LCD snapshot]
    D --> E[Incremental renderer]
    C --> F[BLE request]
    F --> G[Receiver / output controller]
    G --> H[RGB / Matrix / Buzzer]
    J[CdS sensor] --> G
```

```mermaid
sequenceDiagram
    participant S as Sender
    participant R as Receiver
    participant O as Logical output
    R->>S: Query state
    S-->>R: Session, request ID, target
    R->>O: Apply setting
    O-->>R: Logical readback
    R->>S: ACK if matching
    S-->>R: Acceptance result
```

The web SIL uses selected C++ modules with virtual input/output adapters. Active motor output is disabled in the archived BLE baseline; it is distinct from the teammate's separate haptic implementation.

## 3. Implementation entry points

| Implementation | Observed behavior | Source |
| --- | --- | --- |
| `AngleInput::update` | Reset baseline on invalid sample/link or gap over 100 ms; do not infer missing movement | `angle_input.h` (archived path absent on this branch) |
| `Panel::compose` | Compare two RGB565 strips and prior snapshot; merge adjacent dirty tiles; return early for unchanged snapshot | `BufferedLCDPanel.h` (archived path absent on this branch) |
| `Session` / `parseState` | Validate field count and ranges; separate session, request and output state | `session.h` (archived path absent on this branch) |
| App state and input | State machine and event processing | `AccessibleRuntime.hpp` (archived path absent on this branch) |
| BLE framing | Communication data handling | `BleWire.h` (archived path absent on this branch) |

The December 7 shared ZIP was inspected for `AngleInput`, `BufferedLCDPanel`, `session.h` and the representative tests below. This is not an independent audit of all current remote code. An unlinked entry means the corresponding archived path was not found on the current branch. Ownership and publication rights follow the contribution records.

### LCD example

Two 240×16 RGB565 strips require `2 × 240 × 16 × 2 = 15,360 bytes` for the pixel arrays, excluding other object and stack storage. `memcmp` compares tiles and adjacent dirty tiles share a transfer call. The host boot test recorded 15 transfer calls versus a 225-call unbatched 16×16-tile baseline (93.3% fewer calls). This is not a measured reduction in boot time, SPI latency, CPU load or energy. An unchanged frame is also checked for zero transfer calls.

## 4. Test source and recorded results

| Recorded check | Result | Scope |
| --- | ---: | --- |
| Original renderer comparison | 193/193 | Host output matches existing renderer |
| RGB565 mock frames | 260/260 | Pixel equality; zero transfers for duplicate frame |
| Bidirectional rotation | 1,000 cases | Synthetic inputs and boundaries |
| V2 virtual events | 20,000 cases | Deterministic regression, not a field failure rate |
| BLE host integration | 9/9 | C++ with simulated GATT/board |
| Target builds | 2/2 | Recorded ESP32-S3 / ESP32 compilation |
| UI | 16 screens / 89 labels | Implementation scope, not a usability result |

| Test source | Observed test method |
| --- | --- |
| `test_buffered_lcd.cpp` (archived path absent on this branch) | Compare 260 states against existing renderer via `memcmp`; check transfer counts and duplicate suppression. The renderer is shared, so this is not independent visual validation. |
| `test_ble_session.cpp` (archived path absent on this branch) | Reject wrong ACK, accept matching ACK, check state after simulated link loss |
| `test_central.py` (archived path absent on this branch) | Connect C++ sender and receiver programs through simulated GATT and hardware doubles |
| `test_adapter.cpp` (archived path absent on this branch) | Expected-value checks on synthetic wrap, bidirectional, missing sample and rollover cases |

[BLE architecture / latency analysis](docs/portfolio/BLE_STANDALONE_ARCHITECTURE.md) · `DEMO_UI_TEST_RESULTS.txt` (archived path absent on this branch) · `DEMO_BLE_TEST_RESULTS.txt` (archived path absent on this branch)

The recorded tests cover different versions and may overlap. Do not add counts or interpret them as hardware reliability. Final integration on December 7 is a team observation; the separate Receiver's 50/50 commands are not the original 49/50 acceptance target. Independent quantitative evidence for physical optical/audio/tactile output, latency distribution, long-duration reliability and accessibility improvement is insufficient. A full independent current-code review, branch coverage and mutation testing have not been completed.

## 5. UI and development

Rotary menus, LCD/light/audio state feedback and White Edition visual design are included. The web demo uses virtual inputs and is not physical device control. Design images are not functional test evidence.

[Design gallery](docs/portfolio/DESIGN_GALLERY.md)

## 6. Reproduction and contribution

Archived reproduction paths are absent on this branch.

Two-person project: hardware setup and active haptic implementation are recorded as teammate responsibilities; architecture, UI, intermediate V2 porting, software integration/debugging, verification and documentation as the author's responsibilities. Final integration and demonstration were shared work. AI-assisted coding and documentation were used; no exclusive authorship of all source or completed independent expert audit is claimed. Redistribution of teammate-provided source requires the rights holder's permission.

[Contribution record](CONTRIBUTIONS.md) · [V2 and integration history](docs/portfolio/BLE_STANDALONE_ARCHITECTURE.md)

**Open review items:** module coupling and function responsibilities, oracle independence, mutation testing and coverage, physical latency/power/memory measurements, and quantitative user evaluation. Educational/research prototype, not a certified product or demonstrated accessibility improvement.


Exact archived source/test/log path and SHA-256 comparison: 0/11 matched. This checks content identity, not a new execution or independent quality audit.


[Previous complete README (pre-edit commit)](https://github.com/Dohyunee22/Adaptive-Interface-Engineering/blob/5eeb880cbf8037f905f620c34f01049986e93788/README.md)
