"""Studio's worker adapter for the public, product-independent OSTF Python SDK."""
import json
from pathlib import Path
import sys


def verify_velocity_ranges(core, score, selections):
    from ostf_sdk import resolve_draft_velocity_scope, resolve_draft_velocity_target_range

    clips = {(track["id"], clip["id"]): clip for track in score["tracks"] for clip in track.get("clips", [])}
    for (kind, identifier), by_clip in selections.items():
        span = resolve_draft_velocity_target_range(core, len(core), kind, identifier)
        for owner, edits in by_clip.items():
            clip = clips[owner]
            onsets = [{"id": n["id"], "startTick": clip["start"] + n["start"], "velocity": n.get("velocity")}
                      for n in clip.get("notes", [])]
            verified = resolve_draft_velocity_scope(onsets, span["startTick"], span["endTick"], 64, list(edits))
            if {n["noteId"]: n["before"] for n in verified} != edits:
                raise ValueError("The notes no longer match the selected section or chord")


def main():
    folder = Path(__file__).resolve().parent
    if sys.version_info < (3, 11):
        raise ValueError("Python 3.11+ required")
    sys.path.insert(0, str(folder / "sdk.zip"))
    from ostf_sdk import (ByteSequence, DraftClipVelocityEdit, DraftVelocityChange, OstfpLimits,
                          inspect_native_ostfp_candidate, inspect_ostfp, resolve_draft_core_comp_output_notes,
                          validate_core_vocal_references,
                          replace_candidate_core_title, replace_candidate_score_title, replace_core_title,
                          replace_ostfp_score_title, write_draft_core_velocity_batch, write_ostfp_velocity_batch,
                          write_draft_core_comp_output_velocities, write_ostfp_comp_output_velocities,
                          write_draft_core_note_splits, write_ostfp_note_splits,
                          write_draft_core_scale_additions, write_ostfp_scale_additions)
    request = json.loads((folder / "request.json").read_bytes())
    limits = OstfpLimits(max_archive_bytes=64 << 20, max_members=1024, max_expanded_bytes=128 << 20)
    packaged = request["package"]
    budget = limits.max_archive_bytes if packaged else 4 << 20
    original = ByteSequence.capture((folder / "input").read_bytes(), budget)
    candidate = request["version"] == "6.0.0"
    if request["version"] not in ("5.4.0", "6.0.0"):
        raise ValueError("Unsupported score version")
    if request.get("operation") == "inspect-audio-model":
        from ostf_sdk import (validate_candidate_audio_model, validate_ostfp_audio_model,
                              validate_candidate_audio_take_groups, validate_ostfp_audio_take_groups)

        validate = validate_candidate_audio_model if candidate else validate_ostfp_audio_model
        validate_groups = validate_candidate_audio_take_groups if candidate else validate_ostfp_audio_take_groups
        source = original.copy_bytes()
        report = validate(source, limits)
        groups = validate_groups(source, limits)
        messages = []
        for issue in report.diagnostics[:64]:
            messages.append(f"{issue.code}  {issue.document_path}{issue.pointer}  {issue.message}"[:800])
        for render in report.deferred_renders[:64 - len(messages)]:
            messages.append(f"{render.render_id}  {render.document_path}{render.pointer}  {render.blocked_by.code}"[:800])
        for issue in groups.diagnostics[:64 - len(messages)]:
            messages.append(f"{issue.code}  {issue.document_path}{issue.pointer}  {issue.subject_id}"[:800])
        (folder / "report.json").write_text(json.dumps({
            "scope": report.scope, "diagnostics": len(report.diagnostics),
            "deferred": len(report.deferred_renders), "messages": messages,
            "production": groups.production_present, "takeIssues": len(groups.diagnostics),
        }, ensure_ascii=False), encoding="utf-8")
        return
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
    comps = {}
    edited_notes = set()
    owners = {}
    ranges = {}
    if request["velocities"]:
        if packaged:
            inspect = inspect_native_ostfp_candidate if candidate else inspect_ostfp
            core = inspect(original.copy_bytes(), limits).score.original.copy_bytes()
        else:
            core = original.copy_bytes()
        score = json.loads(core)
        for group in score.get("takeGroups", []):
            for field, clips in (("takes", "clipIds"), ("comps", "outputClipIds")):
                for owner in group.get(field, []):
                    for clip in owner.get(clips, []):
                        key = (group["trackId"], clip)
                        owners.setdefault(key, []).append((group["id"], field, owner["id"]))
    for note in request["velocities"]:
        key = (note["track"], note["clip"])
        target = (*key, note["note"])
        if target in edited_notes:
            raise ValueError("Duplicate velocity edit for the same note")
        edited_notes.add(target)
        if "rangeKind" in note:
            by_clip = ranges.setdefault((note["rangeKind"], note["rangeId"]), {})
            by_clip.setdefault(key, {})[note["note"]] = note["before"]
        take, comp = note.get("take"), note.get("comp")
        if key in owners or take or comp or note.get("group"):
            owner = (note.get("group"), "comps" if comp else "takes", comp or take)
            candidates = owners.get(key, [])
            if bool(take) == bool(comp) or candidates.count(owner) != 1:
                raise ValueError("Select the take or comp that owns this clip")
            if take and len(candidates) != 1:
                raise ValueError("The source clip belongs to more than one take or comp")
        change = DraftVelocityChange(note["note"], note["before"], note["after"])
        if comp:
            comps.setdefault((note["group"], comp), []).append((key, change))
        else:
            groups.setdefault(key, []).append(change)
    if ranges:
        verify_velocity_ranges(core, score, ranges)
    if groups:
        edits = [DraftClipVelocityEdit(track, clip, [c.note_id for c in changes], changes)
                 for (track, clip), changes in groups.items()]
        if packaged:
            output = write_ostfp_velocity_batch(output.copy_bytes(), output.identify(), limits, edits, candidate=candidate)
        else:
            output = write_draft_core_velocity_batch(output.copy_bytes(), output.identify(), budget, edits).output
    for (group, comp), rows in comps.items():
        changes = [change for _, change in rows]
        ids = [change.note_id for change in changes]
        located = resolve_draft_core_comp_output_notes(core, len(core), 100000, group, comp, ids)
        if [(row["trackId"], row["clipId"]) for row in located] != [owner for owner, _ in rows]:
            raise ValueError("Comp output no longer matches the selected clips")
        args = (100000, group, comp, ids, changes)
        if packaged:
            output = write_ostfp_comp_output_velocities(output.copy_bytes(), output.identify(), limits, *args, candidate=candidate)
        else:
            output = write_draft_core_comp_output_velocities(output.copy_bytes(), output.identify(), budget, *args).output
    for proposal in request.get("proposals", []):
        wire = proposal["wire"].encode("utf-8")
        if proposal["operation"] == "split-notes":
            target = (proposal["track"], proposal["clip"], proposal["note"])
            if target in edited_notes:
                raise ValueError("A note cannot have both a pending split and another edit")
            edited_notes.add(target)
            args = (*target[:2], [target[2]], wire, proposal["newIds"])
            pack_writer, core_writer = write_ostfp_note_splits, write_draft_core_note_splits
        elif proposal["operation"] == "edit-scale":
            args = (proposal["start"], proposal["end"], wire)
            pack_writer, core_writer = write_ostfp_scale_additions, write_draft_core_scale_additions
        else:
            raise ValueError("Unknown tool proposal")
        if packaged:
            output = pack_writer(output.copy_bytes(), output.identify(), limits, *args, candidate=candidate)
        else:
            output = core_writer(output.copy_bytes(), output.identify(), budget, *args).output
    data = output.copy_bytes()
    if packaged:
        inspect = inspect_native_ostfp_candidate if candidate else inspect_ostfp
        core = inspect(data, limits).score.original.copy_bytes()
    else:
        core = data
    validate_core_vocal_references(core, len(core))
    (folder / "output").write_bytes(data)


if __name__ == "__main__":
    try:
        main()
    except Exception as exc:
        diagnostic = getattr(exc, "diagnostic", None)
        print((diagnostic.code + " / " if diagnostic else "") + str(exc)[:500], file=sys.stderr)
        sys.exit(1)
