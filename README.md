# Accessible Dial

English | [한국어](README_KR.md)

Accessible Dial is a rotary interface developed for an embedded systems course. The ESP32-S3 Sender handles rotary input, application state and LCD rendering. The ESP32 Receiver controls connected peripherals and reports their state over BLE.

## Features

- Rotary and dwell-based navigation (16 screens, 89 menu entries)
- Continuous RGB brightness control, LED matrix and buzzer
- Ambient light sensing using a CdS sensor connected to the IO Cube
- Timer, stopwatch, presets and Blocks game
- BLE communication, state reports and ACK handling
- Browser-based WebAssembly simulation

MQTT, Node-RED, touch input and active haptics were also tested separately, as reported by the developer. The BLE snapshot below is not an active motor-control release.

## Source and documentation

- [December 7 hardware-confirmed source](releases/2026-12-07-hardware-verified/)
- [Sender firmware](releases/2026-12-07-hardware-verified/firmware/)
- [BLE Receiver](releases/2026-12-07-hardware-verified/receiver/ble_central/)
- [Web simulation source](releases/2026-12-07-hardware-verified/original_web/)
- [Hardware validation](docs/HARDWARE_VALIDATION_20261207.md)
- [Release notes](docs/RELEASE_NOTES_20261207.md)
- [Recorded BLE tests](releases/2026-12-07-hardware-verified/DEMO_BLE_TEST_RESULTS.txt)
- [Development contributions](CONTRIBUTIONS.md)

Earlier repository directories and releases are retained as development history. The December 7 source is the reference for the current BLE integration.

## Validation

The developer reports successful physical integration on December 7, 2026. Host regression tests were also rerun on the archived source.

| Test | Result |
|---|---:|
| Original renderer comparisons | 193/193 |
| Buffered RGB565 comparisons | 260/260 |
| Rotary trials | 1,000 |
| Virtual input events | 20,000 |
| BLE host tests | 9/9 |
| WebAssembly build and four web regression scripts | PASS |

The archive contains inactive motor output (`driveOn=false`). Active haptic results are separate. Accessibility evaluation is not formal certification.

## Demo

[Browser simulation](https://accessible-dial-white.netlify.app/)

The web simulation runs independently of the physical device. The hosted site is not automatically updated by this source change.

## Development

The project developer authored and integrated the software described here. Existing contributor attribution and third-party licenses are retained.
