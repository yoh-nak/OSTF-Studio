"""Round-trip the shipped Note Split VST3 through the official probe and Core/OSTFP writers."""
import argparse
from io import BytesIO
import json
from pathlib import Path
import subprocess
import sys
from tempfile import TemporaryDirectory
from zipfile import ZipFile


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    for flag in ("upstream", "probe", "module"):
        parser.add_argument("--" + flag, type=Path, required=True)
    args = parser.parse_args()
    sys.path.insert(0, str(args.upstream.resolve() / "sdk/python/src"))
    from ostf_sdk import (OstfpLimits, identify_bytes, inspect_core, inspect_native_core_candidate,
                          inspect_native_ostfp_candidate, inspect_ostfp, migrate_draft_ostfp_to_candidate,
                          migrate_ostfp_to_native_draft, parse_draft_note_splits,
                          write_draft_core_note_splits, write_ostfp_note_splits)

    fixtures = args.upstream / "sdk/fixtures"
    core = json.loads((fixtures / "tool-velocity-core-cases.json").read_bytes())
    score = core["source"].encode()
    selection = json.loads((fixtures / "tool-note-split-cases.json").read_bytes())["selection"]
    limits = OstfpLimits(max_archive_bytes=2_000_000, max_members=32, max_expanded_bytes=2_000_000)
    identity = identify_bytes(score, limits.max_expanded_bytes)
    manifest = {"packageFormat": "OSTFP", "packageVersion": "1.4.0", "projectId": "split-check",
                "title": "Split check", "documents": [], "assets": [], "bindings": [],
                "score": {"path": "score.ostf", "format": "OSTF", "version": "5.4.0", "sha256": identity.sha256}}
    archive = BytesIO()
    with ZipFile(archive, "w") as package:
        package.writestr("mimetype", "application/vnd.ostf-project+zip")
        package.writestr("manifest.json", json.dumps(manifest))
        package.writestr("score.ostf", score)
    original = archive.getvalue()
    with TemporaryDirectory() as directory:
        selected = Path(directory) / "selection.json"
        selected.write_text(json.dumps(selection), encoding="utf-8")
        run = subprocess.run([str(args.probe.resolve()), str(args.module.resolve()), "--note-split-selection", str(selected)],
                             check=True, stdout=subprocess.PIPE)
        prefix = b"OSTF Tools note split proposal: "
        replies = [line[len(prefix):] for line in run.stdout.splitlines() if line.startswith(prefix)]
        if len(replies) != 1:
            raise ValueError(f"Expected one split proposal from this module: {run.stdout!r}")
        wire = replies[0]
        groups = parse_draft_note_splits(wire, selection)
        if [len(group["strokes"]) for group in groups] != [4, 4]:
            raise ValueError("Expected the factory four-way split on both notes.")
        new_ids = [f"{row['noteId']}.split{i}" for row in groups for i in range(1, len(row["strokes"]))]
        edit = (core["target"]["trackId"], core["target"]["clipId"], [row["noteId"] for row in selection], wire, new_ids)
        draft = migrate_ostfp_to_native_draft(original, limits)
        candidate = migrate_draft_ostfp_to_candidate(draft.output.copy_bytes(), limits).output.copy_bytes()
        for version, source, read_package, read_score, is_candidate in (
                ("5.4", original, inspect_ostfp, inspect_core, False),
                ("6.0", candidate, inspect_native_ostfp_candidate, inspect_native_core_candidate, True)):
            score = read_package(source, limits).score.original.copy_bytes()
            direct = write_draft_core_note_splits(score, identify_bytes(score, limits.max_expanded_bytes),
                                                  limits.max_expanded_bytes, *edit).output.copy_bytes()
            packed = write_ostfp_note_splits(source, identify_bytes(source, limits.max_archive_bytes),
                                             limits, *edit, candidate=is_candidate)
            score_path = Path(directory) / f"split-{version}.ostf"
            package_path = score_path.with_suffix(".ostfp")
            score_path.write_bytes(direct)
            package_path.write_bytes(packed.copy_bytes())
            stored = read_package(package_path.read_bytes(), limits).score.original.copy_bytes()
            standalone = read_score(score_path.read_bytes(), limits.max_expanded_bytes).original.copy_bytes()
            if stored != standalone:
                raise ValueError(f"{version} standalone and reopened package scores differ.")
            notes = {note["id"]: note for note in json.loads(stored)["tracks"][0]["clips"][0]["notes"]}
            for group in groups:
                for i, stroke in enumerate(group["strokes"]):
                    note = notes[group["noteId"] if i == 0 else f"{group['noteId']}.split{i}"]
                    if (note["start"], note["start"] + note["duration"], note["velocity"]) != (
                            stroke["startTick"], stroke["endTick"], stroke["velocity"]):
                        raise ValueError(f"{version} saved notes differ from the VST3 proposal.")
    print("Note Split VST3 passed the official probe and disk round trips for Core 5.4 / OSTFP 1.4 and candidate 6.0 / 2.0.")


if __name__ == "__main__":
    main()
