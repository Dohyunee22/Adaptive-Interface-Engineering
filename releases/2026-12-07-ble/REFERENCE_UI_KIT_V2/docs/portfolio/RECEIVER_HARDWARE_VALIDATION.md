# Receiver hardware validation — 2026-12-05

## Scope and provenance

Kepler-ESP-A / ESP32-D0WDQ6 rev 1.0, 4 MiB flash; PlatformIO 6.2.0, Espressif32 6.9.0, Arduino-ESP32 2.0.17. Local target build baseline: `b8a3576` (as reported by operator). Evidence: operator-supplied terminal transcripts, not a new hardware test performed by this documentation update. REAL CUBE is excluded; CdS ambient sensing is planned, not verified. Motor, external power and driver are outside this USB-only test scope.

| Test | Observed result | Interpretation |
|---|---|---|
| Sender `esp32s3_rotary_blocks` | Build PASS; RAM 24,400/327,680 B; app 477,185/3,342,336 B | Compile only |
| Receiver `esp32dev_rotary_handover` | Build PASS; RAM 28,568/327,680 B; app 402,813/1,310,720 B | Target build; earlier upload and startup reported |
| Receiver `esp32dev` | Upload PASS, 11.151 s; four flash-region hashes verified; app binary 411,456 B | Diagnostic firmware restored after audio audition; this last transcript ends at reset, not a fresh runtime test |
| PWM setting sweep | 101/101 | UART-reported duty, not measured waveform or light output |
| Repeat setting commands | 50/50 | Observed success for this sample, not a reliability guarantee |
| Applied command records | 158/158; sequence 1–158; matrix=ok | Independently checked arithmetic/sequence in supplied log; matrix status is not pixel verification |
| Input limits, malformed frames, state preservation | PASS in supplied log | Tested cases only |
| Matrix mode names | 15 listed, bar accepted | Other mode commands and optical checks not completed in supplied log |
| Audio audition | 29 patterns, 3 completed all-pattern cycles (87 completed pattern executions); stop and unknown-command rejection observed | Temporary audition firmware; software completion, not acoustic measurement |
| Original flash backup | 4,194,304 bytes; SHA-256 matched recorded backup | Backup retained privately; restore not tested |

The receiver transcript contains 188 PASS lines before the first manual matrix observation. It is a **partial** run, not a full PASS. Groups overlap; counts must not be summed into independent reliability trials. See [normalized receiver transcript](evidence/2026-12-05/receiver_partial_results.csv). Audio and upload results above are summarized from operator-provided logs, not reconstructed raw logs.

## Reproduction

See [USB-only diagnostic tools](../../tools/hardware-validation/README.md). The V2 harness is supplied with a synthetic parser self-test; no complete V2 physical result has been supplied. The audio audition tool was exercised on the target according to the supplied serial transcript. Temporary builds are separate from production sources.

## Open acceptance items

Optical matrix and RGB output, acoustic frequency/level and listening confirmation, touch response, CdS connection, actual Sender/rotary/LCD integration, MQTT/Node-RED runtime, long-duration reliability and active haptics remain unverified in the supplied evidence. Final product firmware and diagnostic firmware are distinct. Historical SIL release/tag and its acceptance records are unchanged.
