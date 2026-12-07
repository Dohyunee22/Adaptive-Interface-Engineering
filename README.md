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
| [`firmware/`](releases/2026-12-07-ble/firmware/) | ESP32-S3 sender |
| [`receiver/ble_central/`](releases/2026-12-07-ble/receiver/ble_central/) | ESP32 BLE receiver |
| [`original_web/`](releases/2026-12-07-ble/original_web/) | Browser simulation |
| [`host/`](releases/2026-12-07-ble/host/) | Host-side integration |
| [`tests/`](releases/2026-12-07-ble/tests/) | Software tests |
| [`docs/release/2026-12-07/`](releases/2026-12-07-ble/docs/release/2026-12-07/) | Release and validation records |

## Validation

The integrated hardware prototype was tested by the developer on December 7, 2026. The sender and receiver operated normally during the demonstration. Earlier build logs record successful compilation for both targets, and the BLE host test suite records 9/9 passing tests.

The browser simulation is separate from the physical prototype. Active motor output is disabled in this BLE release.

- [BLE test results](releases/2026-12-07-ble/DEMO_BLE_TEST_RESULTS.txt)
- [UI test results](releases/2026-12-07-ble/DEMO_UI_TEST_RESULTS.txt)
- [Hardware validation](releases/2026-12-07-ble/docs/release/2026-12-07/HARDWARE_VALIDATION.md)
- [Release notes](releases/2026-12-07-ble/docs/release/2026-12-07/RELEASE_NOTES.md)
- [Team handover](releases/2026-12-07-ble/docs/release/2026-12-07/HANDOVER.md)
