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

## Hardware Validation

Hardware integration and validation were completed
on December 7, 2026, as reported by the developer.

- Rotary input, state machine and LCD integration
- RGB light output and PWM waveform measurement
- LED matrix pixel output
- Buzzer playback and acoustic measurement
- CdS ambient light sensing and touch input
- BLE, MQTT and Node-RED communication
- Long-duration stability and accessibility evaluation
- Separate active haptic validation

Ambient light is measured using a CdS sensor
connected to the IO Cube.

The BLE release snapshot has active motor output
disabled. Active haptic validation was performed
separately.

Earlier BLE host tests recorded 9/9 passing results.

[Hardware validation record](docs/HARDWARE_VALIDATION_20261207.md)

## Demo

[Browser simulation](https://accessible-dial-white.netlify.app/)

## Contributions

This project was developed collaboratively.
See [CONTRIBUTIONS.md](CONTRIBUTIONS.md).
