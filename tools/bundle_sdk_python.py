"""Reproduce Studio's importable SDK sources directly from the pinned Git objects."""
import argparse
from io import BytesIO
import json
from pathlib import Path
import subprocess
from zipfile import ZipFile, ZipInfo


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("upstream", type=Path)
    parser.add_argument("--check", action="store_true")
    args = parser.parse_args()
    directory = Path(__file__).resolve().parents[1] / "third_party/ostf-sdk"
    pin = json.loads((directory / "upstream.json").read_bytes())["revision"]
    git = ["git", "-C", str(args.upstream)]
    prefix = "sdk/python/src/"
    members = subprocess.check_output([*git, "ls-tree", "-r", "--name-only", pin, prefix + "ostf_sdk"]).decode().splitlines()
    files = {name[len(prefix):]: name for name in members if name.endswith(".py")}
    files.update({"LICENSE": "LICENSE-CODE", "UNICODE-LICENSE": "sdk/cpp/UNICODE-LICENSE"})
    files["ostf_audio_note_alignment.py"] = "examples/sdk/preview-audio-note-alignment.py"
    files["ostf_theory.py"] = "sdk/theory/ostf_theory.py"
    files["THEORY-LICENSE"] = "sdk/theory/LICENSE"
    output = BytesIO()
    with ZipFile(output, "w") as archive:
        for name, origin in sorted(files.items()):
            info = ZipInfo(name)
            info.create_system = 3
            archive.writestr(info, subprocess.check_output([*git, "show", pin + ":" + origin]))
    destination = directory / "writer-sdk.zip"
    if args.check:
        if output.getvalue() != destination.read_bytes():
            raise SystemExit("Bundled Python SDK differs from the pin")
    else:
        destination.write_bytes(output.getvalue())


if __name__ == "__main__":
    main()
