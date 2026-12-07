# Accessible Dial — Independent Software Portfolio

**Adaptive Interface Engineering · Bauhaus White Edition**
Design, rotary interaction, embedded software architecture and offline verification.

[한국어](README_KR.md) · [Verification](docs/VALIDATION.md) · [Contributions](docs/CONTRIBUTIONS.md)

## Original design concept

![Original Accessible Dial UI concept](docs/assets/original-ui-board.png)

The original UI board documents the visual and interaction design intent. It is a concept reference, not proof of physical hardware completion.

## Development history and original authorship

| Stage | Contribution |
| --- | --- |
| Initial concept | Repository author: original design board, rotary-first UI and system architecture |
| Mid-review V2 — 2026-12-05 | Repository author: independently designed, implemented, tested and documented the complete V2 deliverable, according to the author's account |
| Subsequent team development | V2 served as a reference for later team work; team contributions are not claimed as individual work |
| Later integration — 2026-12-07 | Repository author: software integration and debugging; shared implementation and detailed team evidence are not distributed here |

The original 49-file V2 archive is preserved separately and is not part of this repository. Device-specific diagnostics and raw evidence are retained privately. The offline source snapshot is reproduced here without importing later shared code. Original authorship does not supersede applicable third-party licenses.

## Independent contribution

- Rotary-first UI with 16 pages and 89 menu labels.
- C++ state machine, angle-input adapter, virtual receiver, virtual acknowledgement and context-aware interaction.
- White-edition LCD design, brightness control, timer/stopwatch, matrix and audio UI, and virtual service states.
- Offline CSV replay and WebAssembly/SIL regression testing.
- Mid-review deliverable: Angle Input Porting Kit V2, December 5, 2026.
- Subsequent team integration and debugging experience: documented here only at the contribution level; team-provided material and mixed implementations are not distributed.

## Architecture (offline scope)

```mermaid
flowchart LR
    A[Synthetic angle CSV] --> B[Angle input adapter]
    B --> C[C++ rotary UI state machine]
    C --> D[Virtual display state]
    C --> E[Virtual receiver and ACK]
    E --> C
```

The production design used separate sender and receiver roles. This portfolio contains only the independent offline core, not production firmware or a physical device controller.

## Run the offline tests

Requirements: Node.js; a C++ compiler for the optional native adapter test. No hardware is required.

```bash
cd sil
bash test.sh
node replay.cjs samples/synthetic_wrap_degrees.csv degrees normal
```

## Verification

See [historical V2 test record](docs/V2_HISTORICAL_TEST_RESULTS.txt), [verification record](docs/VALIDATION.md) and [source provenance](sil/SOURCE_PROVENANCE.tsv). Historical hardware diagnostic observations are reported separately from SIL results.

## Publication scope

This is a clean, separately assembled portfolio based on the pre-integration V2 package and the original design image. No team handover archive, mixed firmware, raw team logs or active motor control is included. Provenance records identify the archived baseline but do not independently certify legal ownership or publication permission. Review all remaining rights and applicable licenses before publication. The historical mixed repository is not sanitized by this package.
