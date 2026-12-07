# Accessible Dial

English | [한국어](README_KO.md)

ESP32-S3 / ESP32 · C++ · BLE · MQTT · WebAssembly

## Overview

Accessible Dial is a rotary interface developed for
an embedded systems course in 2026.

The Sender handles rotary input, menu navigation
and LCD rendering. The Receiver controls connected
peripherals and reports their status.

## Features

- Rotary input and circular LCD interface
- 16 UI pages and 89 menu entries
- Continuous RGB brightness control
- LED matrix and audio feedback
- CdS ambient light sensing through the IO Cube
- Touch input
- BLE communication and state synchronization
- MQTT and Node-RED integration
- Timer, stopwatch, presets and Blocks game
- Haptic feedback
- Browser-based simulation

## Architecture

```mermaid
flowchart LR
    A[Rotary Input] --> B[ESP32-S3 Sender]
    B --> C[LCD]
    B <-->|BLE| D[ESP32 Receiver]
    D --> E[RGB / Matrix]
    D --> F[Buzzer]
    G[IO Cube / CdS] --> D
    D <-->|MQTT| H[Node-RED]
```

## Hardware Validation

Hardware integration and validation were reported
complete on December 7, 2026.

- Rotary input, state machine and LCD integration
- RGB light output and PWM waveform measurement
- LED matrix pixel output
- Buzzer playback and acoustic measurement
- CdS sensing and touch input
- BLE, MQTT and Node-RED integration
- Long-duration stability
- User accessibility evaluation
- Separate active haptic validation

Accessibility evaluation does not imply formal certification.

The archived BLE firmware has active motor output
disabled. Active haptic validation was performed separately.

## Software Tests

| Test | Recorded result |
|---|---:|
| Original renderer comparison | 193/193 |
| RGB565 buffer comparison | 260/260 |
| WASM reference comparison | 103/103 |
| Rotary input trials | 1,000 |
| Virtual input events | 20,000 |
| BLE host tests | 9/9 |

## Source

- [Integrated source](releases/2026-12-07-ble/)
- [Sender firmware](releases/2026-12-07-ble/firmware/)
- [BLE Receiver](releases/2026-12-07-ble/receiver/ble_central/)
- [Tests](releases/2026-12-07-ble/tests/)
- [Hardware validation](docs/HARDWARE_VALIDATION_20261207.md)
- [Documentation](docs/)

## Demo

[Browser simulation](https://accessible-dial-white.netlify.app/)

## Contributions

This project was developed collaboratively.

[Development responsibilities](CONTRIBUTIONS.md)
