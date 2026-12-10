# R3.1 rotary input research

2026-12-10 · [한국어](OVERVIEW_KR.md)

R3.1 investigates two issues in the existing Accessible Dial controller: residual rotation at brightness limits and uncertainty about the motion between sensor samples. The December 7 controller remains the baseline.

```mermaid
flowchart LR
    A[Rotary input replay] --> B[Existing C++ controller]
    B --> C[Baseline virtual output]
    B --> D[Recorded observations]
    D --> E[Path estimation]
    D --> F[Time normalization and Q-Intent]
    E --> G[Virtual policy comparison]
    F --> G
```

EndpointSync corrects boundary handling and output synchronization. PathConsensus checks feasible paths under assumed observation error and travel limits. Q-Intent classifies motion using a complex density matrix; TimedObserver normalizes displacement to 25 ms windows. The research models read recorded data and do not control the device.

## Host tests

| Test | Result |
|---|---:|
| EndpointSync / R3.1 unit tests | 17/17 · 16/16 |
| Reduced-model path / cadence comparisons | 2,592 · 126 |
| Integrated replay / baseline replay equality | 18/18 · 18/18 |
| Malformed data rejection / fault recovery | 4/4 · 90/90 |
| Existing renderer / RGB565 / receiver stubs | 193 · 260 · 9/9 |
| Existing reference SIL | 20,000 events |

These results come from recorded Linux and macOS host runs of the full package. The path model abstained in 48 of 90 contexts. Coherence did not change the virtual policy targets in this replay. Neither human-intent accuracy nor an advantage over classical methods has been established. The models have not been ported to the ESP32 or the existing web simulator.

[Research source and independent tests](../../../research/accessible-dial-r31-20261210/README.md) · [Engineering notes (Korean)](../../../research/accessible-dial-r31-20261210/ENGINEERING_GUIDE_KR.md)
