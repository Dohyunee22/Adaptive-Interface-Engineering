# 2026-12-07 — BLE integration

## Reference source

`AccessibleDial_Team_Handover_BLE_20261207(2).zip`

SHA-256: `fe0ca9849f24d846f9007b79635a376151939b11474df5e8cd12776694e71ee8`

- 407 files; 406 entries in the internal SHA-256 manifest, all verified.
- Source snapshot preserved under `releases/2026-12-07-hardware-verified/`; generated WASM files are restored from Git history and checked against the original manifest.
- English and Korean project README updated outside the archived snapshot.
- Original test records and development history retained.

## Regression rerun

The archive was extracted in a Linux environment. `RUN_RELEASE_CHECKS.command` exited successfully, including the original UI host/SIL suite, nine BLE host tests, and offline event review. `original_web/build.sh` and the four web regression scripts also passed. These are PC-only checks; no device upload, hardware retest or motor actuation was performed during this review.

## CI

A dedicated source-snapshot workflow runs the same host and web checks on GitHub. Existing workflows remain in place. The original SIL source audit conflict was resolved by excluding six generated WASM files from tracking and restoring them for snapshot verification. Commit `0a51080` recorded four successful checks, zero failures and one tag-only release job skipped. See the [CI run](https://github.com/Dohyunee22/Adaptive-Interface-Engineering/actions/runs/47813239788).
