"""Studio's worker adapter for the public, product-independent OSTF Python SDK."""
import json
from pathlib import Path
import re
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


def read_production_document(package, source, limits):
    from ostf_sdk import inspect_ostfp_host_inventory, read_ostfp_document_bytes

    documents = inspect_ostfp_host_inventory(package)["documents"]
    member = next((doc for doc in documents if doc["role"] == "productionSession"), None)
    return json.loads(read_ostfp_document_bytes(source, limits, member["path"]).member.copy_bytes()) if member else {}


def audio_comp_catalog(production):
    rows = []
    for group in production.get("audioTakeGroups", []):
        choices = [comp["id"] for comp in group["comps"]]
        if any("\0" in identifier for identifier in [group["id"], *choices]):
            raise ValueError("This comp identifier cannot be represented in the selection menu.")
        rows.append({"group": group["id"], "active": group["activeCompId"], "choices": choices})
    return rows


def production_device_chain_report(package, production):
    rows = []
    count = 0
    for channel in production.get("channels", []):
        count += len(channel["deviceIds"])
        if not channel["deviceIds"] or len(rows) == 64:
            continue
        slots = package.inspect_production_device_chain(channel["id"])
        for index, slot in enumerate(slots[:64 - len(rows)], start=1):
            rows.append({"channel": channel["id"], "slot": index, "device": slot.device_id, "role": slot.role,
                         "enabled": slot.enabled, "bypass": slot.bypass})
    return {"count": count, "rows": rows}


def stage_audio_edit(original, limits, group, choice):
    from ostf_sdk import stage_ostfp_native_audio_region_crop, stage_ostfp_native_audio_region_move
    from ostf_sdk import clear_ostfp_audio_visit_comp_selection, stage_ostfp_audio_visit_comp_selection

    args = (original.copy_bytes(), original.identify(), limits, group)
    if choice["mode"] == "move":
        return stage_ostfp_native_audio_region_move(*args, choice["tick"], 100000)
    if choice["mode"] == "crop":
        return stage_ostfp_native_audio_region_crop(*args, choice["start"], choice["count"], 100000)
    args += (choice["plan"], choice["visit"])
    if choice["mode"] == "inherit":
        return clear_ostfp_audio_visit_comp_selection(*args, 100000)
    if choice["mode"] == "override":
        return stage_ostfp_audio_visit_comp_selection(*args, choice["value"], 100000)
    raise ValueError("Unknown Visit selection")


def audio_comp_review(source, limits, group, comp, candidate):
    from ostf_sdk import inspect_candidate_audio_comp_selection, inspect_ostfp_audio_comp_selection

    if isinstance(comp, dict):
        from ostf_sdk import inspect_edition_ostfp

        project = inspect_edition_ostfp(source, limits)
        if comp["mode"] in ("move", "crop"):
            region = project.inspect_native_audio_region_placement(group, 100000)
            previous = region.start.source_tick if comp["mode"] == "move" else [region.source_start_frame, region.source_frame_count]
        else:
            visit = project.inspect_audio_visit(comp["plan"], comp["visit"], 100000)
            current = next((row for row in visit.groups if row.group_id == group), None)
            if current is None:
                raise ValueError("This group is outside the selected Visit.")
            previous = current.comp_id
        staged = stage_audio_edit(project.original, limits, group, comp)
        return {"group": group, "comp": comp, "previous": previous,
                "digest": project.original.identify().sha256, "resultDigest": staged.identify().sha256,
                "requiresReview": False, "canRetire": False, "references": []}

    inspect = inspect_candidate_audio_comp_selection if candidate else inspect_ostfp_audio_comp_selection
    review = inspect(source, limits, group, comp)
    return {"group": group, "comp": comp, "previous": review.existing_comp_id,
            "digest": review.archive_identity.sha256, "document": review.document_path,
            "requiresReview": review.requires_review, "canRetire": candidate,
            "references": [{"render": ref.render_id, "region": ref.region_id, "pointer": ref.pointer}
                           for ref in review.render_references]}


def companion_review_lines(reviews):
    return [f"{row.document_path}  ({row.role})  {', '.join(row.reasons)}" for row in reviews]


def midi_take_diagnostics(core, candidate):
    from ostf_sdk import validate_candidate_core_take_groups, validate_core_take_groups

    validate = validate_candidate_core_take_groups if candidate else validate_core_take_groups
    return validate(core, len(core), 100000).diagnostics


def inspect_frame(source, request, limits=None, candidate=False):
    from ostf_sdk import inspect_native_ostfp_candidate, inspect_ostfp, read_core_source_tick_positions

    frame, rate = request["frame"], request["rate"]
    if type(frame) is not int or not 0 <= frame <= 2**53 - 1:
        raise ValueError("Expected a non-negative audio frame.")
    region = request.get("region", "")
    if limits is not None:
        package = (inspect_native_ostfp_candidate if candidate else inspect_ostfp)(source, limits)
    if request["kind"] == "planFrame" and limits is not None:
        point, = package.inspect_plan_source_ticks(request["plan"], [frame], rate, 100000)
        visit = point.visit_id[:120].replace("\0", "␀").replace("\n", " ").replace("\r", " ")
        tick = point.source_tick
        row = f"{visit}   {tick.numerator}/{tick.denominator}"
    elif request["kind"] == "sourceFrame" and (limits is None or region):
        core = source if limits is None else package.score.original.copy_bytes()
        tick, = read_core_source_tick_positions(core, [frame], rate, 0, len(core), 100000)
        row = f"{tick.numerator}/{tick.denominator}"
    else:
        raise ValueError("Frame query does not match the supplied document.")
    report = {"count": 1, "rows": [row]}
    if region:
        if limits is None or not isinstance(region, str):
            raise ValueError("Region lookup requires a package and region ID.")
        production = read_production_document(package, source, limits)
        matches = [item for item in production.get("audioRegions", []) if item["id"] == region]
        if len(matches) != 1:
            raise ValueError("Expected one matching audio region.")
        mode = matches[0]["playbackMode"]
        if mode == "native":
            lookup = package.inspect_native_audio_region_frames
        elif mode == "fit":
            lookup = package.inspect_fit_audio_region_frames
        else:
            raise ValueError("Unsupported audio region playback mode.")
        position, = lookup(region, [(int(tick.numerator), int(tick.denominator))], 100000)
        report["regionMode"] = mode
        report["assetFrame"] = None if position is None else f"{position.numerator}/{position.denominator}"
    return report


def inspect_score_range(core, request):
    """Inspect one half-open window on the clock selected by the user."""
    from ostf_sdk import (inspect_score_performance_plan_route, read_core_lyric_window, read_core_midi_event_window, read_core_note_window,
                          read_core_phoneme_window, read_core_source_frame_positions, read_core_visit_note_window)

    start, end = request["start"], request["end"]
    if type(start) is not int or type(end) is not int or not 0 <= start < end <= 2**53 - 1:
        raise ValueError("Expected an increasing tick range.")
    kind = request["kind"]
    bounds = (start, end, len(core), 100000)

    def label(value):
        return str(value)[:120].replace("\0", "␀").replace("\n", " ").replace("\r", " ")

    def note_text(note):
        pitch = note.pitch if note.pitch is not None else label(note.sound_slot_id)
        return f"{label(note.id)}   [{note.start_tick}, {note.end_tick})   {pitch}"

    def report(items, describe):
        return {"count": len(items), "rows": [describe(item)[:900] for item in items[:64]]}

    if kind == "route":
        route = inspect_score_performance_plan_route(core, len(core), request["plan"])
        rows = []
        count = 0
        for visit in route["visitSegments"]:
            for segment in visit["segments"]:
                at = segment["performanceStartTick"]
                left, right = max(start, at), min(end, at + segment["durationTicks"])
                if left >= right:
                    continue
                count += 1
                if len(rows) < 64:
                    offset = segment["sourceStartTick"] - at
                    rows.append(f"{label(visit['visitId'])}   [{left}, {right})   →   [{left + offset}, {right + offset})")
        return {"count": count, "rows": rows}
    if kind == "performance":
        gates = read_core_visit_note_window(core, request["plan"], *bounds)
        return report(gates, lambda g: f"{label(g.visit_id)}   [{g.performance_start_tick}, {g.performance_end_tick})"
                      f"   {label(g.note.track_id)} / {label(g.note.clip_id)}   {note_text(g.note)}")
    if kind == "frames":
        points = read_core_source_frame_positions(core, [start, end], request["rate"], len(core), 100000)
        return report(points, lambda p: f"{p.source_tick}   {p.numerator}/{p.denominator}   ≈ {p.sample_frame}")
    if kind == "lyrics":
        window = read_core_lyric_window(core, request["track"], *bounds)

        def alignment(group):
            units = " ".join(label(window.unit_text[key]) for key in group.unit_ids[:16])
            notes = ", ".join(label(key) for key in group.note_ids[:16])
            return (f"{label(group.id)}   {units[:300]}" + ("…" if len(group.unit_ids) > 16 or len(units) > 300 else "")
                    + f"   →   {notes[:300]}" + ("…" if len(group.note_ids) > 16 or len(notes) > 300 else ""))
        return report(window.alignments, alignment)
    if kind == "notes":
        notes = read_core_note_window(core, *bounds, request["track"], request["clip"])
        return report(notes, note_text)
    if kind == "phonemes":
        events = read_core_phoneme_window(core, request["voice"], request["clip"], *bounds)
        return report(events, lambda e: f"[{e.start_tick}, {e.end_tick})   {e.clip_offset_tick:+d}   "
                      f"{label(e.alphabet)} / {label(e.symbol)}   {label(e.unit_id)}")
    if kind == "midi":
        events = read_core_midi_event_window(core, request["track"], request["clip"], *bounds)

        def message(event):
            fields = ("order", "channel", "controller", "pitch", "program", "value", "value14", "target_note_id")
            values = "  ".join(f"{key}={label(getattr(event, key))}" for key in fields if getattr(event, key) is not None)
            return f"{event.start_tick}   {label(event.id)}   {event.type}   {values}"
        return report(events, message)
    raise ValueError("Unknown range query")


def baseline_checks(source, limits):
    """Keep validation findings independent of editing and migration eligibility."""
    from ostf_sdk import (SdkError, validate_core_interchange, validate_core_resource_structure,
                          validate_core_song_references, validate_core_special_track_references,
                          validate_core_vocal_references, validate_ostfp)

    if limits is not None:
        check = validate_ostfp(source, limits)
        rows = [{"code": d.keyword, "path": d.member_path[:256], "pointer": d.pointer[:256]}
                for d in check.diagnostics[:64]]
        result = {"stage": check.stage, "rows": rows, "count": len(check.diagnostics)}
        if check.error:
            result["error"] = f"{check.error.code}  {check.error.message[:512]}"
        result["unbound"] = [f"{r.document_path[:256]}  {r.resource_id[:128]}" for r in check.unbound_evidence]
        result["truncated"] = check.unbound_evidence_truncated
        return result

    rows = []
    count = 0
    for stage, validate in (("resources", validate_core_resource_structure),
                            ("song", validate_core_song_references),
                            ("special-tracks", validate_core_special_track_references),
                            ("vocals", validate_core_vocal_references),
                            ("interchange", validate_core_interchange)):
        try:
            check = validate(source, len(source))
        except SdkError as exc:
            count += 1
            if len(rows) < 64:
                rows.append({"code": exc.diagnostic.code, "path": stage, "pointer": (exc.pointer or str(exc))[:256]})
            continue
        if stage == "resources":
            count += len(check.diagnostics)
            rows.extend({"code": d.keyword, "pointer": d.pointer[:256]} for d in check.diagnostics[:64])
        elif stage == "interchange":
            count += len(check.deferred_targets)
            rows.extend({"code": "interchange", "pointer": target[:256]}
                        for target in check.deferred_targets[:64 - len(rows)])
    return {"rows": rows, "count": count}


def score_checks(source, candidate, package_limits=None):
    from ostf_sdk import (SdkError, inspect_ostfp, inspect_native_ostfp_candidate,
                          inspect_core_migration_source, inspect_ostfp_migration_source, plan_native_ostfp_migration)

    checks = {}
    try:
        core = source
        if package_limits is not None:
            inspect = inspect_native_ostfp_candidate if candidate else inspect_ostfp
            core = inspect(source, package_limits).score.original.copy_bytes()
        from ostf_sdk import read_core_tempo_meter_map
        try:
            timeline = read_core_tempo_meter_map(core, len(core), 100000)
            checks["tempoMeter"] = {
                "ppq": timeline.ppq, "tempos": len(timeline.tempos), "meters": len(timeline.meters),
                "bpm": [f"{p.source_tick}   {p.bpm_numerator}/{p.bpm_denominator} BPM" for p in timeline.tempos[:32]],
                "signatures": [f"{p.source_tick}   {p.numerator}/{p.denominator}"
                               + ("   " + "+".join(map(str, p.beat_groups)) if p.beat_groups else "")
                               for p in timeline.meters[:32]]}
        except SdkError as exc:
            checks["tempoMeter"] = {"error": str(exc)}
        issues = midi_take_diagnostics(core, candidate)
        checks["midiTakes"] = {"count": len(issues), "rows": [{"code": row.code, "pointer": row.pointer} for row in issues[:64]]}
    except SdkError as exc:
        checks["midiTakes"] = {"error": str(exc)}
    if candidate and package_limits is not None:
        from ostf_sdk import preflight_edition_ostfp
        try:
            result = preflight_edition_ostfp(source, package_limits)
            findings = result["findings"]
            checks["preflight"] = {
                "operations": result["operations"], "count": len(findings),
                "rows": [{"code": item["code"][:120], "path": item.get("memberPath", "")[:240],
                          "pointer": item.get("pointer", "")[:240]} for item in findings[:64]]}
        except SdkError as exc:
            checks["preflight"] = {"error": str(exc)[:500]}
    if not candidate:
        try:
            checks["baseline"] = baseline_checks(source, package_limits)
        except SdkError as exc:
            checks["baseline"] = {"error": str(exc)}
        try:
            if package_limits is None:
                inventory = inspect_core_migration_source(source, len(source))
            else:
                inventory = plan_native_ostfp_migration(inspect_ostfp_migration_source(source, package_limits))
            issues = inventory.blockers
            checks["migration"] = {"count": len(issues), "rows": [
                {"code": row.code, "path": getattr(row, "path", None), "pointer": row.pointer} for row in issues[:64]]}
        except SdkError as exc:
            checks["migration"] = {"error": str(exc)}
    return checks


def apply_audio_comps(original, limits, selections, candidate):
    from uuid import uuid4
    from ostf_sdk import write_candidate_audio_comp_selection, write_ostfp_audio_comp_selection

    output = original
    seen = set()
    for selection in selections:
        group, comp = selection["group"], selection["comp"]
        if isinstance(comp, dict):
            if selection["digest"] != original.identify().sha256:
                raise ValueError("The audio edit needs a new review.")
            key = (group, comp.get("plan"), comp.get("visit"))
            if key in seen or group in seen:
                raise ValueError("Conflicting Visit and saved selections.")
            reviewed = stage_audio_edit(original, limits, group, comp)
            if reviewed.identify().sha256 != selection["resultDigest"]:
                raise ValueError("The reviewed audio edit changed.")
            seen.add(key)
            output = reviewed if output is original else stage_audio_edit(output, limits, group, comp)
            continue
        if any(isinstance(key, tuple) and key[0] == group for key in seen):
            raise ValueError("Conflicting Visit and saved selections.")
        reviewed = audio_comp_review(original.copy_bytes(), limits, group, comp, candidate)
        current = reviewed if output is original else audio_comp_review(output.copy_bytes(), limits, group, comp, candidate)
        if group in seen or reviewed["requiresReview"] or any(k not in selection or selection[k] != v for k, v in reviewed.items()):
            raise ValueError("The saved comp selection needs a new review.")
        seen.add(group)
        if any(current[k] != v for k, v in reviewed.items() if k != "digest"):
            raise ValueError("Another comp edit changed the reviewed dependencies. Save and reopen the copy first.")
        renders = sorted({ref["render"] for ref in current["references"]})
        if renders and not candidate:
            raise ValueError("OSTFP 1.4 retains referenced renders and cannot save this change.")
        if renders and selection.get("retire") is not True:
            raise ValueError("Review and confirm retirement of the affected renders first.")
        options = {"retire_render_ids": renders, "retirement_history_id": "comp-" + uuid4().hex} if renders else {}
        write = write_candidate_audio_comp_selection if candidate else write_ostfp_audio_comp_selection
        output = write(output.copy_bytes(), output.identify(), limits, group, comp, **options)
    return output


def visit_entry_midi(events, source_tick, visit_tick):
    """Project only the SDK's authored setup at the start of this continuous run."""
    rows = events.midi_entry_order
    warnings = events.midi_entry_warnings
    first = rows[0].event if rows else next(iter(warnings), None)
    entry = first.source_entry_tick if first else None
    buses = {}
    programs = {row.program: row for row in events.midi_entry_programs}
    states = {}
    for state in events.midi_entry_state:
        states.setdefault(state.bus_id, []).append({"channel": state.channel, "kind": state.event_type,
                                                    "controller": state.controller, "value": state.value})
    for row in rows:
        event = row.event
        buses.setdefault(event.bus_id, []).append(row)
    result = []
    for bus, members in buses.items():
        ordered = sorted(members, key=lambda row: (row.event.effective_channel or 0, row.order))
        blocked = any(row.order_status != "unique-key" or row.value is None for row in ordered)
        ambiguous = any(programs[row].status == "ambiguous-order" for row in ordered if row in programs)
        messages = []
        for row in ordered:
            event = row.event
            program = programs.get(row)
            messages.append({"channel": event.effective_channel, "kind": event.event_type,
                             "controller": row.controller, "value": row.value, "order": row.order,
                             "route": event.bus_status, "ordering": row.order_status,
                             "bank": program.status if program else None,
                             "msb": program.bank_msb if program else None, "lsb": program.bank_lsb if program else None})
        result.append({"bus": bus, "ready": bool(bus and "\0" not in bus and source_tick == entry
                                                  and not blocked and not ambiguous), "messages": messages,
                       "state": states.get(bus, [])})
    return {"sourceEntryTick": entry, "visitEntryTick": visit_tick - (source_tick - entry) if entry is not None else None,
            "priorEvents": len(warnings),
            "earlier": [{"track": row.track_id, "clip": row.clip_id, "event": row.event_id, "kind": row.event_type,
                         "tick": row.source_event_tick, "channel": row.effective_channel,
                         "bus": row.bus_id, "route": row.bus_status} for row in warnings[:64]],
            "unsupportedTracks": len(events.unsupported_track_ids), "buses": result}


def compatible_score_copy(data, candidate, target, relocating):
    from urllib.parse import urlsplit
    from ostf_sdk import inspect_core, project_candidate_core_to_baseline

    if candidate:
        # The SDK also bounds its intermediate 6.0.0-draft.1 migration and replay.
        data = project_candidate_core_to_baseline(data, 4 << 20).output.copy_bytes()
    else:
        inspect_core(data, len(data))
    if relocating:
        for resource in json.loads(data)["resources"]:
            uri = resource.get("uri")
            if uri and not urlsplit(uri).scheme and not uri.startswith("/"):
                raise ValueError("The standalone copy would change the base of this relative resource URI: " + uri)
    if target == "5.4.0":
        return data
    if target != "5.2.0":
        raise ValueError("Unsupported score copy version")
    issues = midi_take_diagnostics(data, False)
    if issues:
        raise ValueError(issues[0].code + " / " + issues[0].pointer)

    # The SDK has validated the root and rejected duplicate keys. Locate its version value
    # without reserializing any other token (including numbers, IDs and extension payloads).
    text = data.decode("utf-8")
    decoder = json.JSONDecoder()
    whitespace = re.compile(r"[ \t\r\n]*").match
    pos = whitespace(text, 0).end() + 1
    while True:
        key, end = decoder.raw_decode(text, whitespace(text, pos).end())
        colon = whitespace(text, end).end()
        start = whitespace(text, colon + 1).end()
        value, end = decoder.raw_decode(text, start)
        if key == "version" and value == "5.4.0":
            return (text[:start] + '"5.2.0"' + text[end:]).encode("utf-8")
        comma = whitespace(text, end).end()
        if text[comma] != ",":
            raise ValueError("Missing Core 5.4 version")
        pos = comma + 1


def review_lite_copy(folder, original, packaged, limits, omit_wrapper_id):
    from ostf_sdk import (LiteConversionLocations, convert_core_to_lite_result,
                          convert_ostfp_to_lite_result, describe_capabilities, inspect_implementation_profile, inspect_ostfp,
                          select_offer)

    source = original.copy_bytes()
    locations = LiteConversionLocations("source.ostfp" if packaged else "source.ostf", "copy.ostfl.json")
    wrapper_id = None
    if packaged:
        if omit_wrapper_id:
            manifest = inspect_ostfp(source, limits).read_member("manifest.json").copy_bytes()
            wrapper_id = json.loads(manifest)["projectId"]
        conversion = convert_ostfp_to_lite_result(source, limits, wrapper_id, 4 << 20, 100000, locations)
    else:
        conversion = convert_core_to_lite_result(source, len(source), 4 << 20, 100000, locations)
    if conversion.candidate is not None:
        (folder / "output").write_bytes(conversion.candidate.copy_bytes())
    result = {"conversion": conversion.report, "wrapperId": wrapper_id}
    if not packaged:
        declaration = describe_capabilities()
        requirement = {"module": "lite", "family": "OSTF", "version": "5.4.0", "action": "convert",
                       "featureIds": ["lite.collapse"]}
        selection = select_offer(declaration, 1 << 20, {"requirements": [requirement]})
        profile = inspect_implementation_profile(declaration, 1 << 20)
        offer_id = selection["selectedOfferId"]
        if offer_id is None:
            # A bounded claim describes the converter, but cannot guarantee this score is convertible.
            offer_id = next((row["offerId"] for row in selection["assessments"] if row["status"] == "unknown"
                             and {f["code"] for f in row["findings"]} == {"bounded-claim-scope"}), None)
        offer = next((row for row in profile["offers"] if row["id"] == offer_id), None)
        if offer:
            features = [feature for claim in profile["claims"] if claim["id"] in offer["claimIds"]
                        and claim["module"] == "lite" and "convert" in claim["actions"]
                        for feature in claim["featureIds"]]
            if features:
                result["provider"] = f'{profile["implementationId"]} {profile["implementationVersion"]} ({", ".join(features)})'
    (folder / "report.json").write_text(json.dumps(result), encoding="utf-8")


def project_history(folder, source, limits, request):
    from uuid import uuid4
    from ostf_sdk import (SdkError, append_candidate_history_snapshot, append_candidate_history_snapshot_and_reissue_evidence,
                          inspect_draft_history_project, inspect_native_ostfp_candidate, inspect_native_ostfp_draft,
                          inspect_candidate_generation_input, restore_candidate_history_snapshot, restore_candidate_migration_source)

    project = inspect_native_ostfp_candidate(source, limits)
    history = project.history
    entries = history.entries if history else ()
    from ostf_sdk import inspect_ostfp_host_inventory
    documents = inspect_ostfp_host_inventory(project)["documents"]
    roles = [doc["role"] for doc in documents if doc["family"] == "OSTF-Package-Evidence"]
    action = request["operation"]
    if action == "list-history":
        report = {"entries": [{"id": entry.id, "version": entry.format_version, "bytes": entry.byte_length,
                               "migration": entry.id == history.source_history_id,
                               "restorable": entry.kind == "project" and entry.format_version in ("1.4.0", "2.0.0-draft.1", "2.0.0")}
                              for entry in entries], "evidenceRoles": roles}
        generation = next((doc for doc in documents if doc["role"] == "generation"), None)
        if generation:
            try:
                verified = inspect_candidate_generation_input(source, limits, generation["id"], project.original.identify())
                report["generation"] = {"id": verified.context_id, "path": verified.context_path,
                                        "sha256": verified.context_identity.sha256}
            except SdkError as exc:
                report["generation"] = {"id": generation["id"], "error": str(exc)}
        (folder / "report.json").write_text(json.dumps(report), encoding="utf-8")
        return
    if action == "append-checkpoint":
        occupied = {entry.id for entry in entries}
        number = 1
        while f"checkpoint-{number}" in occupied:
            number += 1
        identifier = f"checkpoint-{number}"
        path = f"history/{uuid4().hex}.ostfp"
        if roles:
            if request.get("reissue") is not True:
                raise ValueError("The checkpoint requires embedded evidence to be reissued.")
            ids = {role: f"{role}-{uuid4().hex}" for role in roles}
            output = append_candidate_history_snapshot_and_reissue_evidence(
                source, limits, identifier, path, ids, 4 << 20)["output"]
        else:
            output = append_candidate_history_snapshot(source, limits, identifier, path).output
        identity = output.identify()
    else:
        index = request["index"]
        if type(index) is not int or not 0 <= index < len(entries):
            raise ValueError("The selected history entry does not exist.")
        entry = entries[index]
        if entry.kind != "project":
            raise ValueError("This history entry is not a project.")
        if entry.id == history.source_history_id:
            output = restore_candidate_migration_source(source, limits, limits).output
        elif entry.format_version == "2.0.0":
            output = restore_candidate_history_snapshot(source, limits, entry.id, limits).output
        elif entry.format_version == "1.4.0":
            output = inspect_draft_history_project(project, entry.id, limits).project.original
        elif entry.format_version == "2.0.0-draft.1":
            # The candidate snapshot helper handles nested candidate ZIPs. Historical draft
            # ZIPs have their own public inspector. Verify the outer history identity below.
            output = inspect_native_ostfp_draft(project.read_member(entry.path).copy_bytes(), limits).original
        else:
            raise ValueError("Unsupported historical project version: " + entry.format_version)
        identity = output.identify()
        if (identity.sha256, identity.byte_length) != (entry.sha256, entry.byte_length):
            raise ValueError("SDK.IDENTITY_MISMATCH")
    (folder / "output").write_bytes(output.copy_bytes())
    (folder / "report.json").write_text(json.dumps(identity.as_dict()), encoding="utf-8")


def project_exchange(folder, original, packaged, limits, options):
    from uuid import uuid4
    from ostf_sdk import (ArtifactIdentity, ByteSequence, assemble_efficient_blob, inspect_bound_inventory,
                          inspect_efficient_blob_request, make_full_project_inventory, read_blob_range,
                          inspect_efficient_blob_chunk)

    record_limit, chunk_limit, message_limit = 4 << 20, 1 << 20, 2 << 20
    project = None
    if packaged:
        closed = make_full_project_inventory(original.copy_bytes(), limits, 1 << 20, record_limit)
        project, inventory = closed.project, closed.inventory
    else:
        inventory = inspect_bound_inventory(original.copy_bytes(), record_limit, 1 << 20)
    action = options["action"]
    report = {"project": inventory.project_id, "kind": inventory.kind}
    if action == "inventory":
        report["members"] = [{"path": row.path, **ArtifactIdentity(row.sha256, row.byte_length).as_dict()}
                             for row in inventory.members]
        output = inventory.original
    else:
        member = next((row for row in inventory.members if row.path == options["member"]), None)
        if member is None or member.byte_length > limits.max_archive_bytes:
            raise ValueError("Choose a listed member within the transfer limit.")
        identity = ArtifactIdentity(member.sha256, member.byte_length)
        def message(index):
            path = folder / f"message-{index}"
            if path.stat().st_size > message_limit:
                raise ValueError("Exchange message exceeds the byte limit.")
            return path.read_bytes()

        if action == "request":
            wire = {"protocol": "OSTF-Efficient-Exchange", "protocolVersion": "1.0.0",
                    "messageId": "req-" + uuid4().hex, "operation": "blobRequest",
                    "payload": {"blob": identity.as_dict(), "offset": options["offset"], "byteLength": options["length"]}}
            raw = json.dumps(wire, separators=(",", ":")).encode()
            inspected = inspect_efficient_blob_request(raw, message_limit, chunk_limit)
            report.update(offset=inspected.offset, length=inspected.byte_length)
            output = inspected.original
        elif action == "reply" and project is not None and options["messageCount"] == 1:
            raw = message(0)
            def resolve(request):
                if request.blob == identity:
                    report.update(offset=request.offset, length=request.byte_length)
                    return project.read_member(member.path)
                return None
            output = read_blob_range(raw, "reply-" + uuid4().hex, resolve, max_blob_bytes=limits.max_archive_bytes,
                                     max_chunk_bytes=chunk_limit, max_message_bytes=message_limit)
        elif action == "recover":
            count = options["messageCount"]
            if not 2 <= count <= 256 or count % 2:
                raise ValueError("Select the original requests and their matching replies.")
            requests, replies = {}, {}
            for i in range(count):
                raw = message(i)
                envelope = json.loads(raw)
                if envelope["operation"] == "blobRequest":
                    request = inspect_efficient_blob_request(raw, message_limit, chunk_limit)
                    if request.blob != identity or request.message_id in requests:
                        raise ValueError("Mismatched member or duplicate request.")
                    requests[request.message_id] = request
                elif envelope["operation"] == "blobChunk" and isinstance(envelope.get("inReplyTo"), str):
                    key = envelope["inReplyTo"]
                    if key in replies:
                        raise ValueError("Duplicate reply.")
                    replies[key] = raw
                else:
                    raise ValueError("Expected a request or a correlated blob reply.")
            if requests.keys() != replies.keys():
                raise ValueError("Each request requires its matching reply.")
            chunks = [inspect_efficient_blob_chunk(replies[key], message_limit, request)
                      for key, request in requests.items()]
            output = assemble_efficient_blob(identity, chunks, limits.max_archive_bytes, 128)
        else:
            raise ValueError("This operation requires the source project or matching messages.")
    report["output"] = output.identify().as_dict()
    (folder / "output").write_bytes(output.copy_bytes())
    (folder / "report.json").write_text(json.dumps(report), encoding="utf-8")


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
    if request.get("operation") == "project-exchange":
        project_exchange(folder, original, packaged, limits, request)
        return
    if request.get("operation") == "expand-lite" and not packaged:
        from ostf_sdk import convert_lite_to_core
        core = convert_lite_to_core(original.copy_bytes(), budget, 4 << 20, 100000)
        (folder / "output").write_bytes(core.output.copy_bytes())
        return
    candidate = request["version"] == "6.0.0"
    if request["version"] not in ("5.4.0", "6.0.0"):
        raise ValueError("Unsupported score version")
    if request.get("operation") == "extract-original":
        from ostf_sdk import extract_ostfp_interchange_original
        if not packaged or candidate:
            raise ValueError("SDK.UNSUPPORTED_FORMAT")
        retained = extract_ostfp_interchange_original(original.copy_bytes(), limits, request["sourceId"])
        (folder / "output").write_bytes(retained.output.copy_bytes())
        (folder / "report.json").write_text(json.dumps(retained.identity.as_dict()), encoding="utf-8")
        return
    if request.get("operation") == "extract-document":
        from ostf_sdk import read_ostfp_document_bytes
        if not packaged:
            raise ValueError("SDK.UNSUPPORTED_FORMAT")
        document = read_ostfp_document_bytes(original.copy_bytes(), limits, request["path"])
        (folder / "output").write_bytes(document.member.copy_bytes())
        (folder / "report.json").write_text(json.dumps(document.member.identify().as_dict()), encoding="utf-8")
        return
    if request.get("operation") in ("list-history", "append-checkpoint", "restore-history"):
        if not packaged or not candidate:
            raise ValueError("Project history requires a candidate OSTFP 2.0 project.")
        project_history(folder, original.copy_bytes(), limits, request)
        return
    if request.get("operation") == "review-lite-copy":
        if candidate:
            raise ValueError("Strict Lite conversion requires a Core 5.4 score.")
        review_lite_copy(folder, original, packaged, limits, request["omitWrapperId"])
        return
    if request.get("operation") == "inspect-range":
        if request["kind"] in ("sourceFrame", "planFrame"):
            report = inspect_frame(original.copy_bytes(), request, limits if packaged else None, candidate)
        elif packaged:
            raise ValueError("Range queries require the inspected score bytes.")
        else:
            report = inspect_score_range(original.copy_bytes(), request)
        (folder / "report.json").write_text(json.dumps(report), encoding="utf-8")
        return
    if request.get("operation") == "inspect-midi-takes":
        (folder / "report.json").write_text(json.dumps(score_checks(original.copy_bytes(), candidate)), encoding="utf-8")
        return
    if request.get("operation") == "inspect-audio-comp":
        if not packaged:
            raise ValueError("Saved Audio Comp selection requires a project.")
        review = audio_comp_review(original.copy_bytes(), limits, request["group"], request["comp"], candidate)
        (folder / "report.json").write_text(json.dumps(review), encoding="utf-8")
        return
    if request.get("operation") == "inspect-audio-visit":
        if not packaged:
            raise ValueError("Visit inspection requires a project.")
        inspect = inspect_native_ostfp_candidate if candidate else inspect_ostfp
        package = inspect(original.copy_bytes(), limits)
        position = request.get("tick", "")
        info = {}
        if position:
            if not position.isascii() or not position.isdecimal() or len(position) > 16 or int(position) > 2**53 - 1:
                raise ValueError("Enter a non-negative visit tick within the SDK integer range.")
            point = package.inspect_visit_playback(request["plan"], request["visit"], int(position), 100000)
            visit = point.visit
            events = point.fixed_events
            automation = package.inspect_production_automation(point.playback.source_tick)
            routes = point.playback.routing.edges
            info.update({"sourceTick": point.playback.source_tick, "visitTick": point.visit_tick,
                         "midiEntry": visit_entry_midi(events, point.playback.source_tick, point.visit_tick),
                         "automationCount": len(automation),
                         "automation": [{"lane": row.lane_id, "target": row.target_id, "kind": row.target_kind,
                                         "parameter": row.parameter, "value": row.value, "source": row.source}
                                        for row in automation[:64]],
                         "routeCount": len(routes),
                         "routes": [{"kind": row.kind, "id": row.id, "from": row.source_channel_id,
                                     "to": row.target_channel_id, "gate": row.gate, "tap": row.tap_point} for row in routes[:64]],
                         "gateCount": len(events.gates), "midiCount": len(events.midi_events),
                         "midiEvents": [{"id": row.event_id, "track": row.track_id, "clip": row.clip_id,
                                         "target": row.target_note_id, "status": row.status}
                                        for row in events.midi_events[:64]],
                         "trackCount": len(point.score_tracks),
                         "tracks": [{"id": row.track_id, "status": row.status, "role": row.playing_role}
                                    for row in point.score_tracks[:64]],
                         "gates": [{"id": row.note_id, "track": row.track_id, "clip": row.clip_id,
                                    "on": row.source_attack_tick, "off": row.source_release_tick, "conditional": row.conditional}
                                   for row in events.gates[:64]]})
        else:
            visit = package.inspect_audio_visit(request["plan"], request["visit"], 100000)
        if candidate:
            from ostf_sdk import SdkError
            try:
                intervals, end = package.validate_visit_audio_model(request["plan"], request["visit"], 100000, 10000)
                info.update(checkedIntervals=intervals, visitEnd=end)
            except SdkError as exc:
                if exc.diagnostic.code != "SDK.UNSUPPORTED_FORMAT":
                    info["visitError"] = str(exc)
        info.update({"groups": [{"group": row.group_id, "comp": row.comp_id, "source": row.source} for row in visit.groups],
                     "segments": len(visit.segments), "slices": len(visit.slices)})
        (folder / "report.json").write_text(json.dumps(info), encoding="utf-8")
        return
    if request.get("operation") == "inspect-audio-model":
        from ostf_sdk import (SdkError, inspect_ostfp_velocity_edit_scope, validate_candidate_audio_model, validate_ostfp_audio_model,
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
        choices = []
        regions = []
        alternatives = {}
        chains = {}
        want_groups = request.get("includeGroups") and not groups.diagnostics
        if groups.production_present:
            try:
                package = (inspect_native_ostfp_candidate if candidate else inspect_ostfp)(source, limits)
                if not candidate and package.stored_renderers is not None:
                    rows = package.stored_renderers.alternatives
                    alternatives = {"count": len(rows), "rows": [
                        {"id": row.id, "graph": row.graph_id, "asset": row.asset_id, "relationship": row.relationship,
                         "basis": row.basis, "savedRegions": len(row.saved_region_ids)} for row in rows[:64]]}
                production = read_production_document(package, source, limits)
                if want_groups:
                    choices = audio_comp_catalog(production)
                    for choice in choices:
                        choice["visitEdits"] = candidate and "audioModel" not in production
                chains = production_device_chain_report(package, production)
                if candidate:
                    issues = package.inspect_audio_visit_override_diagnostics(100000)
                    messages.extend(f"{row.code}  {row.document_path}{row.pointer}"[:800] for row in issues[:32])
                    for connection in production.get("sidechainConnections", [])[:32]:
                        row = package.inspect_production_sidechain(connection["id"])
                        messages.append(f"{row.id}  {row.source_channel_id} -> {row.target_device_id} / "
                                        f"{row.target_port_id}  {row.tap_point}  {row.gain_db} dB"[:800])
                    ids = [r["id"] for r in production.get("audioRegions", []) if r.get("playbackMode") == "native"
                           and "\0" not in r["id"]][:64]
                    if ids and not production.get("devices") and not any(
                        key in production for key in ("audioTakeGroups", "audioModel", "automation", "sidechainConnections")
                    ):
                        placements = package.inspect_native_audio_region_placements(ids, 100000)
                        regions = [{"id": r.region_id, "tick": r.start.source_tick, "start": r.source_start_frame,
                                    "count": r.source_frame_count, "rate": r.sample_rate_hz} for r in placements]
            except (SdkError, ValueError, KeyError, TypeError) as exc:
                messages.append(str(exc))
        # An unreadable companion can block velocity edits while audio diagnostics are still usable.
        try:
            scope = inspect_ostfp_velocity_edit_scope(source, limits, candidate=candidate)
            velocity = {"packageReview": scope.package_review_required,
                        "reviews": companion_review_lines(scope.reviews)}
        except SdkError as exc:
            velocity = {"error": str(exc)}
        (folder / "report.json").write_text(json.dumps({
            "scope": report.scope, "diagnostics": len(report.diagnostics),
            "deferred": len(report.deferred_renders), "messages": messages,
            "production": groups.production_present, "takeIssues": len(groups.diagnostics),
            "groups": choices, "regions": regions, "velocityScope": velocity, "renderAlternatives": alternatives, "deviceChains": chains,
            **score_checks(source, candidate, limits),
        }, ensure_ascii=False), encoding="utf-8")
        return
    output = original
    if selections := request.get("audioComps"):
        if not packaged:
            raise ValueError("Saved Audio Comp selection requires a project.")
        output = apply_audio_comps(original, limits, selections, candidate)
    if request["title"] is not None:
        title = request["title"]
        if packaged and candidate:
            output = replace_candidate_score_title(output.copy_bytes(), limits, title)["output"]
        elif packaged:
            output = replace_ostfp_score_title(output.copy_bytes(), output.identify(), title, limits)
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
    if target := request.get("copyVersion"):
        if packaged:
            raise ValueError("Choose a standalone score destination for a compatible copy.")
        data = compatible_score_copy(data, candidate, target, request["relocating"])
    (folder / "output").write_bytes(data)


if __name__ == "__main__":
    try:
        main()
    except Exception as exc:
        diagnostic = getattr(exc, "diagnostic", None)
        pointer = getattr(diagnostic, "pointer", None)
        details = companion_review_lines(getattr(exc, "reviews", ()))
        print((diagnostic.code + " / " if diagnostic else "") + str(exc)[:500] + (" / " + pointer[:200] if pointer else "")
              + "".join("\n" + row for row in details)[:2000], file=sys.stderr)
        sys.exit(1)
