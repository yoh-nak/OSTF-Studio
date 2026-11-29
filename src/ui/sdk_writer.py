"""Studio's worker adapter for the public, product-independent OSTF Python SDK."""
import json
from pathlib import Path
import sys


def main():
    folder = Path(__file__).resolve().parent
    if sys.version_info < (3, 11):
        raise ValueError("Python 3.11+ required")
    sys.path.insert(0, str(folder / "sdk.zip"))
    from ostf_sdk import (ByteSequence, DraftClipVelocityEdit, DraftVelocityChange, OstfpLimits,
                          replace_candidate_core_title, replace_candidate_score_title, replace_core_title,
                          replace_ostfp_score_title, write_draft_core_velocity_batch, write_ostfp_velocity_batch)
    request = json.loads((folder / "request.json").read_bytes())
    limits = OstfpLimits(max_archive_bytes=64 << 20, max_members=1024, max_expanded_bytes=128 << 20)
    packaged = request["package"]
    budget = limits.max_archive_bytes if packaged else 4 << 20
    original = ByteSequence.capture((folder / "input").read_bytes(), budget)
    candidate = request["version"] == "6.0.0"
    if request["version"] not in ("5.4.0", "6.0.0"):
        raise ValueError("Unsupported score version")
    output = original
    if request["title"] is not None:
        title = request["title"]
        if packaged and candidate:
            output = replace_candidate_score_title(original.copy_bytes(), limits, title)["output"]
        elif packaged:
            output = replace_ostfp_score_title(original.copy_bytes(), original.identify(), title, limits)
        else:
            replace = replace_candidate_core_title if candidate else replace_core_title
            output = replace(original.copy_bytes(), original.identify(), title, budget)
    groups = {}
    for note in request["velocities"]:
        changes = groups.setdefault((note["track"], note["clip"]), [])
        changes.append(DraftVelocityChange(note["note"], note["before"], note["after"]))
    if groups:
        edits = [DraftClipVelocityEdit(track, clip, [c.note_id for c in changes], changes)
                 for (track, clip), changes in groups.items()]
        if packaged:
            output = write_ostfp_velocity_batch(output.copy_bytes(), output.identify(), limits, edits, candidate=candidate)
        else:
            output = write_draft_core_velocity_batch(output.copy_bytes(), output.identify(), budget, edits).output
    (folder / "output").write_bytes(output.copy_bytes())


if __name__ == "__main__":
    try:
        main()
    except Exception as exc:
        diagnostic = getattr(exc, "diagnostic", None)
        print((diagnostic.code + " / " if diagnostic else "") + str(exc)[:500], file=sys.stderr)
        sys.exit(1)
