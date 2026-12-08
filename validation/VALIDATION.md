# Software Validation

<!-- CURRENT_BUILD_SCOPE -->
## Current CI verification

The public portfolio commit `b8d8eec` passed both
GitHub Actions workflows on December 8, 2026.

- [Angle input regression](https://github.com/Dohyunee22/Adaptive-Interface-Engineering/actions/runs/47955630609)
- [SIL build and regression](https://github.com/Dohyunee22/Adaptive-Interface-Engineering/actions/runs/47955630639)

The recorded development results below are historical.
Current SIL tests rebuild the WebAssembly engine
from source. Physical reliability remains a separate
verification scope.

## Recorded Development Results

| Verification | Result |
|---|---:|
| Hardened Master archive manifest | 947 / 947 |
| Firmware build configurations | 5 / 5 |
| Host validation programs | 9 / 9 |
| Original regression suite | Passed |
| Additional hardening scenarios | 10 |
| Original WebAssembly self-test | 1656 |
| View metadata cases | 42 |

The Master firmware and host results refer to the
previously validated Hardened archive.

The browser test can be rerun against the prebuilt
engine included in this repository.

## Firmware Build Configurations

- Receiver_v5: esp32dev
- Sender_v3: esp32dev
- Sender_v3: esp32s3
- Sender_v3: esp32s3_sensor
- Sender_v3: esp32s3_sensor_lcd

These are recorded compilation results,
not physical deployment verification.

## Evidence Categories

File integrity:
Archive SHA256 and manifest verification.

Compilation:
Recorded PlatformIO and WebAssembly builds.

Software behavior:
Host tests, browser engine checks and
view metadata tests.

Physical reliability:
Not yet established.

## Rerun

From the repository root:

```bash
node tests/test_engine.cjs "$PWD/web/engine.js"
```

## Interpretation

Test groups contain overlapping parameter combinations.
Their totals must not be presented as independent
physical reliability trials.

The full original host test suite and hardware
build environments are not bundled in this
selected portfolio repository.
