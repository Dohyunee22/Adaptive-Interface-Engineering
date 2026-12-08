# Verification record / 검증 기록

<!-- CURRENT_BUILD_SCOPE -->
## Current public V2 build

The original prebuilt WASM hash is historical package
evidence, not a checksum for every future rebuild.

Generated WASM binaries are excluded from Git.
From the repository root:

```bash
cd releases/independent-v2/sil
bash build.sh
bash test.sh
node replay.cjs samples/synthetic_wrap_degrees.csv degrees normal
```

The source-based V2 regression passed GitHub Actions
at commit `b8d8eec` on December 8, 2026.

Host and replay tests do not establish physical
hardware reliability.

## Independent V2 — historical evidence (2026-12-05)

Source: the pre-integration Angle Input Porting Kit V2, `TEST_RESULTS.txt` and `SOURCE_PROVENANCE.tsv`.

| Item | Recorded result |
|---|---|
| Archived source snapshot | 19 files matched |
| WASM | Recorded SHA-256 matched |
| Bidirectional logical input | 1,000 trials PASS |
| Virtual event regression | 20,000 deterministic events PASS |
| Original UI | 16 pages / 89 menu labels |
| Synthetic replay CSV | 2 expected output files matched |

## Earlier receiver-only diagnostics (2026-12-05)

Source: V2's `docs/portfolio/RECEIVER_HARDWARE_VALIDATION.md`; historical operator logs, not newly performed tests.

| Item | Scope and result |
|---|---|
| PWM | 101/101 UART-reported values; no waveform measurement |
| Repeated commands | 50/50 sample commands |
| Applied records | 158/158 records, reported matrix status; not optical validation |
| MCU builds | 2 target builds reported successful; not full hardware integration |

Counts overlap and must not be summed. Physical full-system integration, optical/acoustic output acceptance and active haptics are not established. Raw hardware evidence and hardware diagnostic tools are excluded from this independent offline package.

## Package validation

The 19 provenance hashes and the prebuilt WASM hash were checked against the included V2 files. See `OFFLINE_TEST_LOG.txt` for the newly executed offline suite, if available.
