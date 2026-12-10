# Accessible Dial R3.1 | Research review edition

2026-12-10 · Host-only research snapshot. [한국어 기술 해설](ENGINEERING_GUIDE_KR.md)

This directory publishes selected research sources and independent tests from the archived research revisions. It is not a replacement for the December 7 embedded release. EndpointSync contains before/after reference headers and the original host test source; it is not wired into the public release or independently buildable here. The C++ replay and acceptance analyzer require the original host fixtures/traces, which are not included in this snapshot. The independent Python models can be reproduced using:

```bash
bash RUN_MODEL_TESTS.command
```

Recorded full-package Mac host results: 17 endpoint scenarios, 16 R3.1 unit tests, 18 replay scenarios, 90 observer fault detections/recoveries, 193 renderer comparisons, 260 RGB565 frames, 20,000 reference SIL events and 9 receiver stub tests. These are historical host results, not physical hardware measurements. 48 of 90 research contexts were quarantined; quantum-score gating produced no additional virtual target differences. No quantum hardware, quantum speedup, human-intent accuracy or patent novelty is claimed. Existing project attribution and ownership remain unchanged. Development was AI-assisted; publication does not establish sole authorship or licensing rights.
