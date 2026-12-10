# Accessible Dial | R3.1 research update

**2026-12-10 · Offline research prototype** · [한국어](OVERVIEW_KR.md)

Accessible Dial is an embedded interface that interprets rotary input to control interface functions and outputs. R3.1 extends the project with an independent research layer for analyzing uncertain rotary paths and temporal motion patterns while retaining the existing controller as the baseline.

## Motivation and architecture

Discrete sensor samples do not uniquely identify the path between observations. Furthermore, identical rotational speeds can produce different per-sample displacements when sampling intervals vary. This research investigates both issues.

```mermaid
flowchart TD
    A[Host replay of rotary inputs] --> B[Existing C++ controller]
    B --> C[Baseline virtual output]
    B --> D[Recorded observations]
    D --> E[Path uncertainty analysis]
    D --> F[Time-normalized quantum-inspired observer]
    E --> G[Offline policy comparison]
    F --> G
    G --> H[Research evaluation only]
```

The research layer consumes host replay records; it sends no commands to the baseline. The new models have not been ported to the deployed firmware or built into the existing web simulator.

| Component | Role |
| --- | --- |
| EndpointSync | Baseline rotary boundary and state synchronization correction |
| PathConsensus | Analysis of uncertain rotary paths |
| Q-Intent | Density-matrix-based motion classification research |
| TimedObserver | Compensation for sampling-interval-dependent classification |
| VirtualPolicy | Hypothetical target comparison and abstention |

## Quantum-inspired representation

Q-Intent represents four motion categories (stationary, fine rotation, fast rotation, reversal) with a complex density matrix. Diagonal entries represent model measurement probabilities; off-diagonal entries represent coherence. Quantum-information mathematical operations are simulated on a conventional CPU. No quantum hardware is used, and superiority over classical probabilistic models remains an open experimental question.

## Recorded validation

The following summarizes the private research prototype's Linux host results from 2026-12-10. Selected Python research models are now publicly reproducible; the full C++ replay and physical hardware validation are outside this snapshot.

| Test | Result |
| --- | ---: |
| New unit tests | 16/16 passed |
| Malformed test data rejected | 4/4 |
| Reduced-model independent path comparisons | 2,592 |
| Constant-speed cadence comparisons | 126 |
| Integrated host replay scenarios | 18/18 passed |
| Injected quantum observer failures detected and recovered | 90/90 |
| Baseline replay equality before/after analysis | 18/18 |
| Existing endpoint regression | 17/17 passed |
| Existing renderer comparisons | 193/193 passed |
| Existing RGB565 frame comparisons | 260/260 passed |
| Existing receiver stub tests | 9/9 passed |

## Limitations and future work

The path model quarantined 48 of 90 research contexts due to uncertainty or computational capacity limits. In the normal R3.1 replay, the coherent and dephased observers produced no classification disagreements, and the quantum-score-gated and path-only policies produced no virtual target differences. Additional control utility from the quantum-inspired representation has therefore not been demonstrated.

Human-intent classification, measured sensor uncertainty, target MCU latency and memory use, and real-time hardware integration remain unverified for the new research layer. Independent comparisons against classical models such as HMMs are also needed. No claim of patent novelty or quantum speedup is made.

Selected research source and unit tests are available for review. Internal development records and the complete jointly developed package are not included. It does not alter the project's existing contribution or ownership records.

[Research source / 연구 소스](../../../research/accessible-dial-r31-20261210/README.md)
