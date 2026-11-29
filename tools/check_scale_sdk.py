"""Exercise the built Scale Editor VST3 with the official Windows probe and Python host."""

import argparse
from io import BytesIO
import json
from pathlib import Path
import subprocess
import sys
from tempfile import TemporaryDirectory
from zipfile import ZIP_STORED, ZipFile


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--upstream", required=True, type=Path)
    parser.add_argument("--probe", required=True, type=Path, help="Official probe supporting --scale-context")
    parser.add_argument("--module", required=True, type=Path, help="VST3 module binary")
    args = parser.parse_args()
    sys.path.insert(0, str(args.upstream.resolve() / "sdk/python/src"))
    from ostf_sdk import DraftOstfpScaleHost, OstfpLimits, encode_draft_scale_context, identify_bytes

    fixtures = Path(__file__).resolve().parents[1] / "tests/fixtures/sdk"
    score = (fixtures / "02-expanded-song.ostf").read_bytes()
    limits = OstfpLimits(max_archive_bytes=64 << 20, max_members=1024, max_expanded_bytes=128 << 20)
    manifest = {
        "packageFormat": "OSTFP", "packageVersion": "1.4.0", "projectId": "scale-check",
        "title": "Scale proposal check", "documents": [], "bindings": [], "assets": [],
        "score": {"path": "score.ostf", "format": "OSTF", "version": "5.4.0",
                  "sha256": identify_bytes(score, limits.max_expanded_bytes).sha256},
    }
    buffer = BytesIO()
    with ZipFile(buffer, "w", ZIP_STORED) as package:
        package.writestr("mimetype", "application/vnd.ostf-project+zip")
        package.writestr("manifest.json", json.dumps(manifest))
        package.writestr("score.ostf", score)
    original = buffer.getvalue()
    host = DraftOstfpScaleHost(original, limits)
    selected = host.select(960, 4800)
    with TemporaryDirectory() as directory:
        context = Path(directory) / "context.json"
        context.write_bytes(encode_draft_scale_context(selected.context))
        probe = subprocess.run([str(args.probe.resolve()), str(args.module.resolve()), "--scale-context", str(context)],
                               check=True, stdout=subprocess.PIPE)
    prefix = b"OSTF Tools scale proposal: "
    replies = [line[len(prefix):] for line in probe.stdout.splitlines() if line.startswith(prefix)]
    if len(replies) != 1:
        raise RuntimeError(f"Expected one proposal from the VST3. Probe output: {probe.stdout!r}")
    rows = json.loads(replies[0])
    if [(row["start"], row["duration"]) for row in rows] != [(960, 2880), (3840, 960)]:
        raise RuntimeError(f"Unexpected chord coverage: {rows!r}")
    saved = host.commit(host.stage(selected, replies[0])).archive.copy_bytes()
    reopened = DraftOstfpScaleHost(saved, limits).select(960, 4800)
    if list(reopened.context.scales) != rows or host.undo().archive.copy_bytes() != original:
        raise RuntimeError("SDK package reopen or byte-exact Undo failed.")
    print("Scale Editor VST3 passed official SDK discovery, proposal, package commit, reopen and Undo.")


if __name__ == "__main__":
    main()
