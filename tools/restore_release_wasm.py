from pathlib import Path
import hashlib
import subprocess
import sys

ROOT = Path(__file__).resolve().parent.parent

COMMIT = "ef0af361372efbd8aceaa6537d217fae9eca7af2"

RELEASES = [
    "releases/2026-12-07-ble",
    "releases/2026-12-07-hardware-verified",
]

ARTIFACTS = [
    "REFERENCE_UI_KIT_V2/simulation/angle_replay.wasm",
    "original_web/site/core.wasm",
    "porting_kit/simulation/angle_replay.wasm",
]

for release in RELEASES:
    directory = ROOT / release
    manifest = directory / "RELEASE_SHA256.txt"

    hashes = {}

    for line in manifest.read_text().splitlines():
        digest, name = line.split(maxsplit=1)
        hashes[name.lstrip("*")] = digest

    for name in ARTIFACTS:
        relative = f"{release}/{name}"
        target = ROOT / relative

        content = subprocess.check_output(
            ["git", "show", f"{COMMIT}:{relative}"],
            cwd=ROOT,
        )

        digest = hashlib.sha256(content).hexdigest()

        if digest != hashes[name]:
            sys.exit(f"Checksum mismatch: {relative}")

        if target.exists() and target.read_bytes() != content:
            sys.exit(f"Modified local artifact: {relative}")

        target.parent.mkdir(parents=True, exist_ok=True)
        target.write_bytes(content)

        print(f"PASS {relative}")

print("Artifact restoration complete: 6/6 PASS")
