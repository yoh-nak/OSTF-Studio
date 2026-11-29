"""Verify the SDK bundled by Studio, optionally comparing with its source checkout."""

import argparse
import hashlib
import json
import subprocess
from pathlib import Path


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--upstream", type=Path, help="checkout containing the pinned official commit")
    args = parser.parse_args()
    root = Path(__file__).resolve().parents[1]
    pin = json.loads((root / "third_party/ostf-sdk/upstream.json").read_bytes())
    revision = pin["revision"]
    for entry in pin["files"]:
        path = root / entry["path"]
        if hashlib.sha256(path.read_bytes()).hexdigest() != entry["sha256"]:
            raise SystemExit(f"SDK content differs from the pin: {path}")
        if args.upstream:
            blob = subprocess.check_output(["git", "-C", args.upstream, "show", revision + ":" + entry["upstream"]])
            if hashlib.sha256(blob).hexdigest() != entry["sha256"]:
                raise SystemExit(f"Upstream content differs: {entry['upstream']} at {revision}")
    print(f"Verified {len(pin['files'])} SDK files at {revision}.")
    if args.upstream:
        head = subprocess.check_output(["git", "-C", args.upstream, "rev-parse", "HEAD"], text=True).strip()
        print(f"Local upstream checkout HEAD: {head}")
        if head != revision:
            watched = sorted({entry["upstream"] for entry in pin["files"]} |
                             {"sdk/cpp/include", "sdk/cpp/src", "sdk/SCOPE.json", "sdk/API_REFERENCE.md",
                              "docs/STUDIO_INTEGRATION.ja.md", "STATUS.json", "registry"})
            changed = subprocess.check_output(
                ["git", "-C", args.upstream, "diff", "--name-only", revision, head, "--", *watched], text=True
            ).strip()
            print("Upstream changes to review:\n" + changed if changed else "Adopted sources and SDK guidance match.")


if __name__ == "__main__":
    main()
