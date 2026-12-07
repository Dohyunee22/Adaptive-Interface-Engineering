# Accessible Dial

[한국어](README_KO.md)

Accessible Dial is an embedded rotary interface for controlling lighting, audio and other device functions. The ESP32-S3 sender and ESP32 receiver communicate over BLE. The sender provides a round LCD interface; the receiver handles external peripherals.

## Features

- Rotary input and round LCD menus (16 pages, 89 menu labels)
- BLE communication, state synchronization and acknowledgements
- RGB lighting, LED matrix, ambient light sensing and audio feedback
- Timer, stopwatch, games and presets
- Browser-based software-in-the-loop (SIL) simulation

## Source layout

| Directory | Description |
| --- | --- |
| [`firmware/`](firmware/) | ESP32-S3 sender |
| [`receiver/ble_central/`](receiver/ble_central/) | ESP32 BLE receiver |
| [`original_web/`](original_web/) | Browser simulation |
| [`host/`](host/) | Host-side integration |
| [`tests/`](tests/) | Software tests |
| [`docs/release/2026-12-07/`](docs/release/2026-12-07/) | Release and validation records |

## Validation

The integrated hardware prototype was tested by the developer on December 7, 2026. The sender and receiver operated normally during the demonstration. Earlier build logs record successful compilation for both targets, and the BLE host test suite records 9/9 passing tests.

The browser simulation is separate from the physical prototype. Active motor output is disabled in this BLE release.

- [BLE test results](DEMO_BLE_TEST_RESULTS.txt)
- [UI test results](DEMO_UI_TEST_RESULTS.txt)
- [Hardware validation](docs/release/2026-12-07/HARDWARE_VALIDATION.md)
- [Release notes](docs/release/2026-12-07/RELEASE_NOTES.md)
- [Team handover](docs/release/2026-12-07/HANDOVER.md)
