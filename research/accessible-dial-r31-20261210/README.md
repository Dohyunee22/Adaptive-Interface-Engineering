# Accessible Dial R3.1 research

2026-12-10 · [한국어 기술 해설](ENGINEERING_GUIDE_KR.md)

This directory contains the input-processing research developed alongside the existing embedded controller. It is an offline snapshot, not a firmware release.

| Source | Purpose |
|---|---|
| [endpoint_sync/](endpoint_sync/) | Before/after headers and the original host regression test |
| [research/rotary_consensus/](research/rotary_consensus/) | Set-based estimation of rotary input |
| [research/qintent/](research/qintent/) | Density-matrix motion classifier |
| [research/r31/](research/r31/) | Path uncertainty, fixed-window updates and virtual policies |
| [research/integrated/](research/integrated/) | Earlier combined replay and analysis |

Run the independent Python tests from this directory:

```bash
bash RUN_MODEL_TESTS.command
```

The EndpointSync C++ test, integrated replay and acceptance analyzer depend on fixtures or traces from the full host package, which are not distributed here. Recorded full-package host results are summarized in the [research overview](../../docs/research/accessible-dial-r31/OVERVIEW_EN.md).

The path model was quarantined in 48 of 90 contexts. Quantum-score gating did not change the virtual targets in the R3.1 replay. The density-matrix operations run on a conventional CPU; hardware deployment and an advantage over classical models remain unverified.

Development was AI-assisted. Existing project attribution and source ownership are unchanged.
