"""Verify the SDK bundled by Studio, optionally comparing with its source checkout."""

import argparse
import hashlib
import json
import subprocess
from pathlib import Path


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--upstream", type=Path, help="checkout containing the pinned official commit")
    parser.add_argument("--pitch-upstream", type=Path, help="SDK checkout containing the separate pitch example commit")
    args = parser.parse_args()
    root = Path(__file__).resolve().parents[1]
    pin = json.loads((root / "third_party/ostf-sdk/upstream.json").read_bytes())
    revision = pin["revision"]
    for generated in pin.get("generated", []):
        path = root / generated["path"]
        if hashlib.sha256(path.read_bytes()).hexdigest() != generated["sha256"]:
            raise SystemExit(f"Generated SDK code differs from the pin: {path}")
    for entry in [*pin["files"], pin["pitchExample"]]:
        path = root / entry["path"]
        if hashlib.sha256(path.read_bytes()).hexdigest() != entry["sha256"]:
            raise SystemExit(f"SDK content differs from the pin: {path}")
        checkout = args.pitch_upstream if entry is pin["pitchExample"] else args.upstream
        if checkout:
            source = entry.get("revision", revision)
            blob = subprocess.check_output(["git", "-C", checkout, "show", source + ":" + entry["upstream"]])
            if hashlib.sha256(blob).hexdigest() != entry["sha256"]:
                raise SystemExit(f"Upstream content differs: {entry['upstream']} at {source}")
    print("Verified pitch example at", pin["pitchExample"]["revision"])
    print(f"Verified {len(pin['files'])} upstream files and {len(pin.get('generated', []))} generated SDK files at {revision}.")
    if args.upstream:
        head = subprocess.check_output(["git", "-C", args.upstream, "rev-parse", "HEAD"], text=True).strip()
        print(f"Local upstream checkout HEAD: {head}")
        if head != revision:
            watched = sorted({entry["upstream"] for entry in pin["files"]} |
                             {source for entry in pin.get("generated", []) for source in entry["sources"]} |
                             {"sdk/cpp/include", "sdk/cpp/src", "sdk/SCOPE.json", "sdk/API_REFERENCE.md",
                              "sdk/cpp/tests/tools_vst3_fixture.cpp", "sdk/cpp/tests/tools_vst3_loader_win.cpp",
                              "spec/6.0/OSTF_TOOLS_DRAFT.ja.md", "sdk/DEVELOPER_GUIDE.ja.md",
                              "docs/DEVELOPMENT_PLAN.ja.md",
                              "STATUS.json", "registry"})
            changed = subprocess.check_output(
                ["git", "-C", args.upstream, "diff", "--name-only", revision, head, "--", *watched], text=True
            ).strip()
            print("Upstream changes to review:\n" + changed if changed else "Adopted sources and SDK guidance match.")


if __name__ == "__main__":
    main()
