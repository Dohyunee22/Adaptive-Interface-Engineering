# USB-only receiver validation tools

These tools are separate from production firmware and do not add REAL CUBE support. Use only the Kepler-ESP-A on USB with external modules, motor, driver and external power disconnected. Use the actual detected serial port (examples below are for the tested Mac). Close other serial monitors first. Keep the buzzer away from ears and stop if uncomfortable.

From the repository root, with PlatformIO installed:

```bash
PY="$HOME/.platformio/penv/bin/python"
"$PY" tools/hardware-validation/AccessibleDial_Receiver_Full_V2.py --self-test
"$PY" tools/hardware-validation/AccessibleDial_Receiver_Full_V2.py --port /dev/cu.usbserial-A903YN03 --visual-modes --soak-seconds 60
```

The V2 harness expects the installed `esp32dev` diagnostic firmware, not `esp32dev_rotary_handover`. It writes local results and does not upload. The self-test uses synthetic responses only. Manual observations must be recorded honestly; a skipped check is not a pass.

Audio audition (separate temporary tree built from committed HEAD; build only by default):

```bash
"$PY" tools/hardware-validation/AccessibleDial_Sound_Audition.py --repo "$PWD" --port /dev/cu.usbserial-A903YN03
```

The optional `--upload` requires explicit confirmation after a successful build and replaces the installed firmware with the temporary diagnostic build. In a serial monitor at 115200 baud, `sound list`, `sound all`, `sound stop` are supported. Software completion is not proof of audible output. After audition, restore the known diagnostic firmware using the `esp32dev` environment as documented in the project handover; do not flash an ESP32-S3 image to this ESP32. Do not publish flash backups, raw device identifiers or credentials.

[Evidence and limitations](../../docs/portfolio/RECEIVER_HARDWARE_VALIDATION.md).
