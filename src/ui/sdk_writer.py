"""Studio's worker adapter for the public, product-independent OSTF Python SDK."""
import json
from dataclasses import dataclass, field
from pathlib import Path
import re
import sys
import uuid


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


def bound_fallback_waves(project, inventory):
    """Pair the SDK's retained renders with the WAV binding in their Production document."""
    if project.stored_renderers is None:
        return
    production = [doc["path"] for doc in inventory["documents"] if doc["role"] == "productionSession"]
    if len(production) != 1:
        return
    bindings = {row["resourceId"] for row in inventory["bindings"]
                if row["documentPath"] == production[0] and row["resourceKind"] == "productionAsset"
                and row["mediaType"] == "audio/wav"}
    for alternative in project.stored_renderers.alternatives:
        if not alternative.issues and alternative.asset_status == "bound" and alternative.asset_id in bindings:
            yield alternative, production[0]


def read_fallback_wave(project, identifier):
    from ostf_sdk import inspect_ostfp_host_inventory

    for row, path in bound_fallback_waves(project, inspect_ostfp_host_inventory(project)):
        if row.id == identifier:
            return row, project.resolve_resource(path, "productionAsset", row.asset_id)
    raise ValueError("SDK.UNRESOLVED_RESOURCE: no verified WAV binding for this render alternative.")


def prepared_session_parts(project):
    from ostf_sdk import inspect_ostfp_host_inventory

    prepared = project.inspect_prepared_session_route()
    if prepared is None:
        raise ValueError("The project has no verified prepared session route.")
    documents = inspect_ostfp_host_inventory(project)["documents"]
    member = next(doc for doc in documents if doc["role"] == "distributedSession"
                  and doc["family"] == "OSTF-Prepared-Distributed-Session")
    snapshot = json.loads(project.read_member(member["path"]).copy_bytes())
    route = prepared["route"]
    visits = [{"id": step["visitId"], "segments": step["segments"], "parts": parts}
              for step, parts in zip(route["visitSegments"], route["visitParts"], strict=True)]
    return {"session": snapshot["sessionId"], "participants": snapshot.get("participants", []),
            "plan": prepared["planId"], "startVisit": prepared["anchorIndex"],
            "defaultRealization": route["defaultRealization"], "visits": visits}


def performance_catalog(project, equality_only=False):
    from ostf_sdk import inspect_ostfp_host_inventory

    inventory = inspect_ostfp_host_inventory(project)
    catalog = {"claims": []} if equality_only else {"expression": [], "dsp": [], "velocity": []}
    if equality_only:
        assets = inventory["externalAssets"]
        if len(assets) > 4096:
            raise ValueError("SDK.RESOURCE_LIMIT: too many external assets for the selector.")
        catalog["external"] = [{"id": asset["id"], "label": asset["id"] + "  /  " + asset["purpose"]} for asset in assets]
    else:
        catalog["fallback"] = [{"id": row.id, "label": f"{row.id}  /  {row.graph_id}  /  {row.asset_id}"}
                               for row, _ in bound_fallback_waves(project, inventory)]
        if len(catalog["fallback"]) > 4096:
            raise ValueError("SDK.RESOURCE_LIMIT: too many render alternatives for the selector.")
    fields = ({"reproducibility": [("claims", "claims")]} if equality_only else
              {"expression": [("expression", "lanes"), ("velocity", "interpretations")], "dsp": [("dsp", "graphs")]})
    for member in inventory["documents"]:
        role = member["role"]
        if role not in fields:
            continue
        if equality_only and (inventory["packageVersion"] != "1.4.0" or member["version"] != "1.0.0"):
            continue
        doc = json.loads(project.read_member(member["path"]).copy_bytes())
        if equality_only and pcm_observations(doc):
            catalog["hasPcm"] = True
        for key, field in fields[role]:
            rows = doc.get(field, [])
            if len(rows) > 4096:
                raise ValueError("SDK.RESOURCE_LIMIT: too many entries for the selector.")
            for row in rows:
                identifier = row["id"]
                if not isinstance(identifier, str) or not identifier or "\0" in identifier:
                    raise ValueError("SDK.INVALID_STRUCTURE: invalid selector ID.")
                label = identifier
                if key == "velocity":
                    mappings = row.get("mappings", [])
                    if len(mappings) != 1 or mappings[0].get("destination", {}).get("parameter") != "note-velocity":
                        continue
                if key == "dsp":
                    label = f'{identifier}  /  {row["sampleRateHz"]} Hz  /  {row["channels"]} ch'
                if key == "claims":
                    criterion = row["criterion"]["kind"]
                    if criterion not in ("bytes-equal", "json-value-equal"):
                        continue
                    label = f"{identifier}  /  {criterion}"
                entry = {"id": identifier, "label": label}
                if key == "dsp" and isinstance(row.get("inputs"), list):
                    detectors = [port for port in row["inputs"]
                                 if isinstance(port, dict) and port.get("binding") == "sidechain"]
                    if len(detectors) == 1:
                        port = detectors[0]
                        if (isinstance(port.get("id"), str) and port["id"] and "\0" not in port["id"]
                                and type(port.get("required")) is bool):
                            entry["sidechain"] = {"id": port["id"], "required": port["required"]}
                catalog[key].append(entry)
    return catalog


PCM_CRITERIA = ("pcm-max-absolute-error", "pcm-root-mean-square-error")


def pcm_observations(report):
    criteria = {row["id"]: row["criterion"]["kind"] for row in report["claims"]}
    return {row["id"]: criteria[row["claimId"]] for row in report.get("observations", [])
            if row.get("status") in ("met", "unmet") and criteria.get(row["claimId"]) in PCM_CRITERIA}


def pcm_evidence(folder, project, request):
    from ostf_sdk import (ByteSequence, PcmComparisonUnavailableError, inspect_implementation_profile,
                          inspect_ostfp_host_inventory, inspect_packaged_observation_availability,
                          recompute_packaged_observation, verify_packaged_pcm_audit, verify_packaged_pcm_audit_origins)

    def attachment(index):
        return (folder / f"message-{index}").read_bytes()

    profile_limit, report_limit, resource_limit = 2 << 20, 16 << 20, 16 << 20
    profile = attachment(0)
    identity = ByteSequence.capture(profile, profile_limit).identify().sha256
    phase = request["phase"]
    if phase == "catalog":
        # Join the profile references to exact native report bytes before offering a selection.
        reports = {}
        for member in inspect_ostfp_host_inventory(project)["documents"]:
            if member["role"] == "reproducibility" and member["version"] == "1.0.0":
                content = project.read_member(member["path"])
                if content.byte_length > report_limit:
                    raise ValueError("SDK.RESOURCE_LIMIT: Reproducibility report exceeds 16 MiB.")
                reports.setdefault(content.identify().sha256, []).append(
                    (member["path"], content.byte_length, pcm_observations(json.loads(content.copy_bytes()))))
        rows = []
        for claim in inspect_implementation_profile(profile, profile_limit)["claims"]:
            for index, ref in enumerate(claim["evidence"]):
                if ref["recordType"] != "observation":
                    continue
                for member, length, observations in reports.get(ref["document"]["sha256"], []):
                    record = ref["recordId"]
                    if ref["document"]["byteLength"] == length and record in observations:
                        rows.append(dict(claim=claim["id"], index=index, member=member, profileSha=identity,
                                         label=f'{claim["id"]} [{index}] / {record} / {observations[record]}'))
                        if len(rows) > 1024:
                            raise ValueError("SDK.RESOURCE_LIMIT: too many PCM observations.")
        return {"choices": rows}

    selection = request["selection"]
    if selection["profileSha"] != identity:
        raise ValueError("SDK.STALE_ARTIFACT: reselect the Implementation Profile.")
    args = (profile, profile_limit, selection["claim"], selection["index"], project, selection["member"], report_limit)
    audit = None
    offset = 1
    if request["audit"]:
        raw = attachment(1)
        audit_identity = ByteSequence.capture(raw, profile_limit).identify().sha256
        audit = json.loads(raw)
        origins = verify_packaged_pcm_audit_origins(audit, project, selection["member"], report_limit)
        selected = inspect_packaged_observation_availability(*args)
        if (origins["observationId"] != selected["reference"]["recordId"]
                or origins["claimId"] != selected["linkedClaimId"]):
            raise ValueError("SDK.STALE_ARTIFACT: audit names a different observation.")
        resources = origins["resources"]
        offset += 1
        if phase == "run" and audit_identity != request["auditSha"]:
            raise ValueError("SDK.STALE_ARTIFACT: reselect the audit.")
    else:
        availability = inspect_packaged_observation_availability(*args)
        if availability["criterionKind"] not in PCM_CRITERIA:
            raise ValueError("SDK.UNSUPPORTED_FORMAT: expected a PCM observation.")
        resources = availability["resources"]
    external_ids = [row["resourceId"] for row in resources if row["status"] == "unbound"]
    if len(external_ids) > 254:
        raise ValueError("SDK.RESOURCE_LIMIT: too many external evidence files.")
    if phase == "prepare":
        return dict(external=external_ids, auditSha=audit_identity if request["audit"] else "")
    if phase != "run" or request["external"] != external_ids:
        raise ValueError("SDK.STALE_ARTIFACT: the external resource selection changed.")
    external = {key: attachment(i + offset) for i, key in enumerate(external_ids)}
    if request["audit"]:
        verified = verify_packaged_pcm_audit(audit, *args, resource_limit, 64 << 20, external_resources=external)
        return dict(outcome="verified", scope=verified["evidenceScope"], resources=len(verified["verifiedResources"]),
                    archivePinned="packageIdentity" in verified["origins"])
    try:
        result = recompute_packaged_observation(*args, resource_limit, 64 << 20, 4194304, external_resources=external)
    except PcmComparisonUnavailableError as error:
        return dict(outcome="unavailable", detail=str(error), audit=error.to_audit_record())
    return dict(outcome="measured", **{key: result[key] for key in (
        "criterion", "computedValue", "computedStatus", "observedStatus", "comparedChannels", "comparedFrames",
        "sampleRateHz", "measurementConsistency")})


def expression_velocity_review(project, identifier, limits, candidate, clip_output=None):
    from ostf_sdk import (interpret_expression_velocity, inspect_ostfp_velocity_edit_scope,
                          write_draft_core_note_velocities, DraftVelocityChange, SdkError)

    target = {}
    review_reason = ""
    edited_core = None

    def permits(proposal):
        nonlocal review_reason, edited_core
        scope = inspect_ostfp_velocity_edit_scope(project.original.copy_bytes(), limits, candidate=candidate)
        if scope.archive_identity.sha256 != proposal["archiveSha256"]:
            raise ValueError("SDK.STALE_ARTIFACT")
        # The interpreter reviews the bound Expression. Other unresolved companion or manifest rules still apply.
        if scope.package_review_required or any(r.role != "expression" or r.reasons != ("expression-state",)
                                                for r in scope.reviews):
            review_reason = "package-review"
            return False
        core = project.score.original.copy_bytes()
        score = json.loads(core)
        track = next(t for t in score["tracks"] if t["id"] == proposal["trackId"])
        clip = next(c for c in track["clips"] if c["id"] == proposal["clipId"])
        note = next(n for n in clip["notes"] if n["id"] == proposal["noteId"])
        tick = proposal["atTick"]
        target.update(trackId=track["id"], clipId=clip["id"], noteId=note["id"], atTick=tick, before=note.get("velocity"))
        if any(note["id"] in process["protectedNoteIds"] for process in score.get("generation", {}).get("processes", [])):
            review_reason = "protected-note"
            return False
        for direction in track.get("directions", []):
            if "at" in direction:
                active = tick == direction["at"]
            else:
                active = direction["start"] <= tick < direction["start"] + direction["duration"]
            params = direction["parameters"]
            if active and (direction["type"] == "vendor" or params.get("adherence") == "strict"
                           or params.get("constraint") == "strict"):
                review_reason = "track-direction"
                return False
        if any(rule["adherence"] == "strict" and track["id"] in (rule["actorTrackId"], rule["partnerTrackId"])
               and ("start" not in rule or rule["start"] <= tick < rule["start"] + rule["duration"])
               for rule in score.get("ensembleInteractions", [])):
            review_reason = "ensemble-interaction"
            return False
        try:
            # The public writer checks the exact Note, extension dependencies and retained velocity-deviation endpoint.
            edit = write_draft_core_note_velocities(core, limits.max_expanded_bytes, track_id=track["id"], clip_id=clip["id"],
                selected_note_ids=[note["id"]], changes=[DraftVelocityChange(note["id"], note.get("velocity"), proposal["velocity"])])
            if clip_output is not None:
                edited_core = edit.output
        except SdkError as exc:
            review_reason = exc.diagnostic.code
            return False
        return True

    result = interpret_expression_velocity(project, identifier, "studio." + uuid.uuid4().hex, 100000, permits)
    review = {**result, "target": target, "reviewReason": review_reason}
    if clip_output is not None and result["report"]["evaluations"][0]["status"] == "proposed":
        if edited_core is None:
            raise ValueError("SDK.INVALID_STRUCTURE")
        clip_output.write_bytes(edited_core.copy_bytes())
        review["clipScoreSha256"] = edited_core.identify().sha256
    return review


def write_equality_report(folder, project, identifier):
    import platform
    from ostf_sdk import ByteSequence, record_packaged_equality_observation

    run = uuid.uuid4().hex
    actor = dict(observationId="observation." + run, environmentId="environment." + run, observer="OSTF Studio",
                 operatingSystem=platform.system(), architecture=platform.machine())
    measured = record_packaged_equality_observation(project, identifier, actor, 64 << 20)
    doc = json.loads(project.read_member(measured["path"]).copy_bytes())
    doc["environments"].append(measured["environment"])
    doc["observations"].append(measured["observation"])
    data = (json.dumps(doc, ensure_ascii=False, indent=2, allow_nan=False) + "\n").encode("utf-8")
    identity = ByteSequence.capture(data, 64 << 20).identify().as_dict()
    (folder / "output").write_bytes(data)
    return {**identity, "observation": measured["observation"]}


def performance_operation(folder, project, request, limits, candidate):
    from ostf_sdk import (ByteSequence, preflight_portable_dsp_serial, render_portable_dsp_serial,
                         sample_expression_source_lane)

    operation = request["operation"]
    if operation in ("performance-catalog", "equality-catalog"):
        report = performance_catalog(project, operation == "equality-catalog")
    elif operation == "prepared-session-parts":
        report = prepared_session_parts(project)
    elif operation == "extract-dsp-fallback":
        _, wave = read_fallback_wave(project, request["id"])
        (folder / "output").write_bytes(wave.copy_bytes())
        report = wave.identify().as_dict()
    elif operation == "compare-dsp-fallback":
        from ostf_sdk import OstfpInspection, open_project
        other = open_project((folder / "message-0").read_bytes(), limits)
        if not isinstance(other, OstfpInspection) or other.score.version not in ("5.4.0", "6.0.0"):
            raise ValueError("SDK.UNSUPPORTED_FORMAT: select a released OSTFP 1.4 or 2.0 project.")
        before, original = read_fallback_wave(project, request["id"])
        after, proposed = read_fallback_wave(other, request["id"])
        if (before.device_id, before.graph_id) != (after.device_id, after.graph_id):
            raise ValueError("The render alternative belongs to a different device or graph.")
        left, right = original.identify(), proposed.identify()
        report = {"id": before.id, "graph": before.graph_id, "device": before.device_id, "identical": left == right,
                  "original": {"asset": before.asset_id, **left.as_dict()},
                  "compared": {"asset": after.asset_id, **right.as_dict()}}
    elif operation == "check-external-asset":
        from ostf_sdk import inspect_supplied_ostfp_external_asset
        checked = inspect_supplied_ostfp_external_asset(project, request["id"], (folder / "message-0").read_bytes(), 64 << 20)
        report = {key: checked[key] for key in ("assetId", "archiveIdentity", "identity", "declaredSha256")}
    elif operation == "pcm-evidence":
        report = pcm_evidence(folder, project, request)
    elif operation == "interpret-velocity":
        report = expression_velocity_review(project, request["id"], limits, candidate,
                                           folder / "output" if request.get("prepareClip") else None)
    elif operation == "verify-equality":
        report = write_equality_report(folder, project, request["id"])
    elif operation == "sample-expression":
        tick = request["tick"]
        if not isinstance(tick, str) or not re.fullmatch(r"[0-9]{1,16}", tick):
            raise ValueError("Enter a nonnegative whole Source Tick.")
        report = sample_expression_source_lane(project, request["id"], int(tick), 100000)
    else:
        from array import array
        import struct

        rate, channels = request["rate"], request["channels"]
        options = dict(sampleRateHz=rate, channels=channels, includeTail=request["tail"], maxFrames=4194304,
                       maxNodeSamples=32000000, maxDelaySamples=4194304)
        main_input = folder / "render-input"
        frames, trailing = divmod(main_input.stat().st_size, channels * 8)
        if trailing:
            raise ValueError("SDK.INVALID_ARGUMENT: Expected complete interleaved Float64 frames.")
        invocation = dict(options, inputFrames=frames)
        detector = folder / "render-detector"
        if "sidechainPort" in request:
            detector_size = detector.stat().st_size
            detector_channels = 1 if detector_size == frames * 8 else channels
            if detector_size != frames * detector_channels * 8:
                raise ValueError("SDK.INVALID_ARGUMENT: Detector frame count differs from the main input.")
            invocation["sidechain"] = dict(portId=request["sidechainPort"], channels=detector_channels)
        preflight_portable_dsp_serial(project, request["id"], invocation)
        if "sidechain" in invocation:
            options["sidechain"] = dict(portId=request["sidechainPort"], inputF64le=detector.read_bytes())
        result = render_portable_dsp_serial(project, request["id"], main_input.read_bytes(), options)
        if result["status"] != "complete":
            failure = result["failure"]
            raise ValueError(f'DSP stopped at frame {failure["frame"]}, channel {failure["channel"] + 1}.')
        doubles = array("d")
        doubles.frombytes(result["output"].copy_bytes())
        if sys.byteorder != "little":
            doubles.byteswap()
        if any(abs(value) > 3.4028234663852886e38 for value in doubles):
            raise ValueError("Output exceeds the 32-bit float WAV range.")
        samples = array("f", doubles)
        if sys.byteorder != "little":
            samples.byteswap()
        # IEEE float WAV, including a fact chunk for the frame count. Keep unity and raw delay alignment.
        size = len(samples) * 4
        header = struct.pack("<4sI4s4sIHHIIHHH4sII4sI", b"RIFF", 50 + size, b"WAVE", b"fmt ", 18,
                             3, channels, rate, rate * channels * 4, channels * 4, 32, 0,
                             b"fact", 4, result["completedFrames"], b"data", size)
        wave = header + samples.tobytes()
        (folder / "output").write_bytes(wave)
        report = ByteSequence.capture(wave, 64 << 20).identify().as_dict()
    (folder / "report.json").write_text(json.dumps(report), encoding="utf-8")


def edit_score_subtitle(original, subtitle, packaged, candidate, limits, budget):
    from ostf_sdk import (add_core_subtitle, add_ostfp_score_subtitle, remove_core_subtitle, remove_ostfp_score_subtitle,
                          replace_core_subtitle, replace_ostfp_score_subtitle, set_candidate_core_subtitle,
                          set_candidate_score_subtitle)

    data = original.copy_bytes()
    if candidate:
        if packaged:
            return set_candidate_score_subtitle(data, limits, subtitle)["output"]
        return set_candidate_core_subtitle(data, original.identify(), subtitle, budget)
    limit = limits if packaged else budget
    if subtitle is None:
        remove = remove_ostfp_score_subtitle if packaged else remove_core_subtitle
        return remove(data, original.identify(), limit)
    core = open_review_source(data, limits, True, False).score.original.copy_bytes() if packaged else data
    if "subtitle" in json.loads(core)["song"]:
        write = replace_ostfp_score_subtitle if packaged else replace_core_subtitle
    else:
        write = add_ostfp_score_subtitle if packaged else add_core_subtitle
    return write(data, original.identify(), subtitle, limit)


def declared_documents(project):
    from ostf_sdk import SdkError, inspect_ostfp_host_inventory

    try:
        return inspect_ostfp_host_inventory(project)["documents"]
    except SdkError as error:
        if error.diagnostic.code != "SDK.NUMBER_RANGE":
            raise
        # Package inspection accepts higher-precision extension numbers. Reading just
        # the declarations does not require round-tripping those numbers.
        return json.loads(project.read_member("manifest.json").copy_bytes())["documents"]


def read_production_document(package, source, limits):
    from ostf_sdk import inspect_ostfp_host_inventory, read_ostfp_document_bytes

    member = next((doc for doc in declared_documents(package) if doc["role"] == "productionSession"), None)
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
def open_review_source(source, limits, packaged, candidate):
    from ostf_sdk import OstfpInspection, open_project

    opened = open_project(source, limits)
    if isinstance(opened, OstfpInspection) != packaged:
        raise ValueError("The reviewed file type has changed.")
    score = opened.score if packaged else opened
    if score.version != ("6.0.0" if candidate else "5.4.0"):
        raise ValueError("The reviewed score edition has changed.")
    return opened


def package_checks(source, limits, edition_6):
    from ostf_sdk import SdkError, validate_edition_ostfp, validate_ostfp

    try:
        report = (validate_edition_ostfp if edition_6 else validate_ostfp)(source, limits)
    except SdkError as exc:
        return {"error": str(exc)}
    rows = [{"code": row.code, "path": row.document_path, "pointer": row.pointer} for row in report.diagnostics]
    if report.error is not None:
        rows.insert(0, {"code": report.error.code,
                        "path": report.error_member_path if edition_6 else report.stage,
                        "pointer": report.error_pointer if edition_6 else None})
    return {"count": len(rows), "rows": rows[:64]}


def score_checks(source, candidate, package_limits=None):
    from ostf_sdk import (SdkError,
                          inspect_core_migration_source, inspect_ostfp_migration_source, plan_native_ostfp_migration)

    checks = {}
    try:
        core = source
        if package_limits is not None:
            core = open_review_source(source, package_limits, True, candidate).score.original.copy_bytes()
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


def offline_phrase_copy(folder, source, packaged, limits):
    from ostf_sdk import (BassGenerationRequest, MelodyGenerationRequest, PhraseGenerationRequest,
                          RhythmGenerationRequest, generate_phrase, materialize_ostfp_phrase_candidate,
                          materialize_phrase_candidate)

    opened = open_review_source(source, limits, packaged, True)
    core = opened.score.original.copy_bytes() if packaged else source
    if not packaged and json.loads(core)["resources"]:
        raise ValueError("SDK.UNSUPPORTED_FORMAT: the standalone score declares resources.")
    def unique_fields(pairs):
        fields = dict(pairs)
        if len(fields) != len(pairs):
            raise ValueError("Offline phrase requests cannot contain duplicate fields.")
        return fields

    incoming = json.loads((folder / "message-0").read_bytes(), object_pairs_hook=unique_fields)
    if not isinstance(incoming, dict) or set(incoming) != {"id", "melody", "bass", "rhythm"}:
        raise ValueError("Specify the Phrase ID and the melody, bass and rhythm requests.")
    common = {"id": "id", "trackId": "track_id", "clipId": "clip_id", "startTick": "start_tick"}

    def part(role, fields, constructor):
        row = incoming[role]
        if not isinstance(row, dict) or not fields.keys() <= row.keys() or row.keys() - fields.keys() - {"velocity", "protectedRanges"}:
            raise ValueError(f"Invalid {role} request fields.")
        kwargs = {field: row[name] for name, field in fields.items()}
        if "velocity" in row:
            kwargs["velocity"] = row["velocity"]
        if "protectedRanges" in row:
            kwargs["protected_ranges"] = row["protectedRanges"]
        return constructor(**kwargs)

    request = PhraseGenerationRequest(incoming["id"],
        part("melody", common | {"rootPitch": "root_pitch"}, MelodyGenerationRequest),
        part("bass", common | {"rootPitch": "root_pitch"}, BassGenerationRequest),
        part("rhythm", common | {"kitId": "kit_id", "kickSlotId": "kick_slot_id",
                               "snareSlotId": "snare_slot_id", "hatSlotId": "hat_slot_id"}, RhythmGenerationRequest))
    candidate = generate_phrase(core, request, 4 << 20)
    if packaged:
        output = materialize_ostfp_phrase_candidate(source, opened.original.identify(), limits, request, candidate)
    else:
        output = materialize_phrase_candidate(core, request, candidate, 4 << 20).output
    (folder / "output").write_bytes(output.copy_bytes())
    (folder / "report.json").write_text(json.dumps({"output": output.identify().as_dict(),
        "startTick": request.melody.start_tick,
        "parts": [{"track": part.track_id, "clip": part.clip_id, "notes": len(output.notes)} for part, output in
                  ((request.melody, candidate.melody), (request.bass, candidate.bass), (request.rhythm, candidate.rhythm))]}),
        encoding="utf-8")


def audio_note_copy(folder, source, request):
    from ostf_audio_note_alignment import preview_audio_note_alignment, stage_audio_note_alignment
    from ostf_sdk import ByteSequence

    if json.loads(source).get("resources") != []:
        raise ValueError("SDK.UNSUPPORTED_FORMAT: the standalone score declares resources.")
    origin, grid = request["origin"], request["grid"]
    if not all(isinstance(value, str) and re.fullmatch(r"[0-9]{1,16}", value) for value in (origin, grid)):
        raise ValueError("SDK.INVALID_ARGUMENT: enter a whole source tick and grid spacing.")
    analysis = (folder / "message-0").read_bytes()
    alignment = preview_audio_note_alignment(source, analysis, wav_origin_tick=int(origin), snap_ticks=int(grid))
    raw = stage_audio_note_alignment(source, analysis, json.dumps(alignment).encode(), track_id=request["track"], clip_id=request["clip"])
    output = ByteSequence.capture(raw, 4 << 20)
    (folder / "output").write_bytes(output.copy_bytes())
    (folder / "report.json").write_text(json.dumps({"output": output.identify().as_dict(), "alignment": alignment}), encoding="utf-8")


def musicxml_playback_copy(folder, source, packaged, limits, repeat):
    from hashlib import sha256
    from uuid import uuid4
    from ostf_sdk import (preview_musicxml_initial_tempo, preview_musicxml_ostfp_repeat,
                          preview_musicxml_repeat, stage_musicxml_initial_tempo,
                          stage_musicxml_ostfp_repeat, stage_musicxml_repeat)
    from ostf_sdk.conversion import MusicXmlTempoError

    opened = open_review_source(source, limits, packaged, True)
    if not packaged and json.loads(source)["resources"]:
        raise ValueError("SDK.UNSUPPORTED_FORMAT: the standalone score declares resources.")
    xml = (folder / "message-0").read_bytes()
    if repeat:
        mapping = (folder / "message-1").read_bytes()
        plan_id = "musicxml-repeat-" + sha256(xml).hexdigest()[:12] + "-" + sha256(mapping).hexdigest()[:12]
        preview = preview_musicxml_ostfp_repeat if packaged else preview_musicxml_repeat
        stage = stage_musicxml_ostfp_repeat if packaged else stage_musicxml_repeat
        options = {"plan_id": plan_id}
        try:
            plan = preview(xml, source, mapping, **options)
        except MusicXmlTempoError as error:
            if not packaged or error.code != "companion-review":
                raise
            manifest = json.loads(opened.read_member("manifest.json").copy_bytes())
            if not any(json.loads(opened.read_member(doc["path"]).copy_bytes()).get("audioRegions")
                       for doc in manifest["documents"] if doc["role"] == "productionSession"):
                raise
            options["review_recordings"] = True
            plan = preview(xml, source, mapping, **options)
        outcome = stage(xml, source, mapping, accepted=plan, **options)
        visits = plan["plan"]["visits"]
        summary = {"action": plan["action"], "visits": len(visits), "ticks": plan["performanceDurationTicks"],
                   "firstVisits": [v["sourceRange"]["start"] for v in visits[:16]],
                   "members": plan.get("changedMembers", [])[:16]}
        if "recordingReview" in plan:
            summary["recordingReview"] = plan["recordingReview"]
    else:
        if packaged:
            raise ValueError("SDK.UNSUPPORTED_FORMAT: opening tempo requires a standalone score.")
        notation = json.loads(opened.original.copy_bytes()).get("notation", {})
        opening = [m["id"] for m in notation.get("measures", []) if m["order"] == 0]
        placement = {"measure_id": opening[0] if len(opening) == 1 else None, "mark_id": "tempo-" + uuid4().hex}
        plan = preview_musicxml_initial_tempo(xml, source, **placement)
        outcome = stage_musicxml_initial_tempo(xml, source, expected_source_sha256=plan["sourceSha256"],
                                               expected_base_sha256=plan["baseSha256"], **placement)
        summary = {"bpm": plan["playback"]["bpmDecimal"], "action": plan["playback"]["action"],
                   "notation": plan["notation"]["action"]}
    if outcome.status != "complete" or outcome.candidate is None:
        losses = ", ".join(str(loss.get("code", loss)) for loss in outcome.report.get("losses", [])[:8])
        raise ValueError("SDK.UNSUPPORTED_FORMAT: MusicXML omissions require review. " + losses)
    (folder / "output").write_bytes(outcome.candidate.copy_bytes())
    (folder / "report.json").write_text(json.dumps({**summary, "output": outcome.report["output"]}), encoding="utf-8")


def capture_migration_resources(data, directory, destination_name):
    from pathlib import Path
    try:
        from ntpath import isreserved
    except ImportError:  # Python 3.11 and 3.12
        from pathlib import PureWindowsPath

        def isreserved(name):
            return PureWindowsPath(name).is_reserved()

    from ostf_sdk import SdkError

    resources = json.loads(data)["resources"]
    if not resources:
        return {}
    if not directory:
        raise SdkError("SDK.UNRESOLVED_RESOURCE", "Resource-bearing copies must stay beside the original score.")
    if len(resources) > 256:
        raise SdkError("SDK.RESOURCE_LIMIT", "Too many local score resources for this copy.")
    root = Path(directory).resolve(strict=True)
    destination = root / destination_name if destination_name else None
    supplied = {}
    remaining = 64 << 20
    for row in resources:
        uri = row.get("uri", "")
        parts = uri.split("/") if isinstance(uri, str) else []
        if (not row.get("sha256") or not parts or any(c in uri for c in ':\\%?#')
                or any(p in ("", ".", "..") or p.endswith((".", " ")) or isreserved(p) for p in parts)):
            raise SdkError("SDK.UNRESOLVED_RESOURCE", "Use pinned local relative resource URIs for this copy.")
        try:
            resolved = root.joinpath(*parts).resolve(strict=True)
            if not resolved.is_relative_to(root) or not resolved.is_file():
                raise OSError("Resource is outside the score directory or is not a file.")
            if destination and destination.exists() and destination.samefile(resolved):
                raise SdkError("SDK.INVALID_ARGUMENT", "Choose a different file from the score resources.")
            with resolved.open("rb") as stream:
                bound = stream.read(min(remaining, 16 << 20) + 1)
        except SdkError:
            raise
        except (OSError, ValueError, RuntimeError) as error:
            raise SdkError("SDK.UNRESOLVED_RESOURCE", f"Cannot read Core resource {row['id']}.") from error
        if len(bound) > min(remaining, 16 << 20):
            raise SdkError("SDK.RESOURCE_LIMIT", "The local score resources exceed the copy limit.")
        supplied[row["id"]] = bound
        remaining -= len(bound)
    return supplied


def compatible_score_copy(data, candidate, target, relocating, resource_directory=None, destination_name=None):
    from urllib.parse import urlsplit
    from ostf_sdk import inspect_core, migrate_core_with_supplied_resources, project_candidate_core_to_baseline

    if target == "6.0.0":
        if candidate:
            raise ValueError("Expected a standalone Core 5.4 score for migration.")
        supplied = capture_migration_resources(data, None if relocating else resource_directory, destination_name)
        result = migrate_core_with_supplied_resources(data, supplied, 4 << 20, 16 << 20, 64 << 20)
        return result["migration"].output.copy_bytes()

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


def compare_offer_duration(source, offer, request, limits):
    from ostf_sdk import (SdkError, compare_candidate_frame_duration_limit, compare_candidate_source_duration_limit,
                          compare_draft_visit_duration_limit)

    start, end = request["start"], request["end"]
    if not all(isinstance(v, str) and re.fullmatch(r"[0-9]{1,16}", v) for v in (start, end)):
        raise SdkError("SDK.INVALID_ARGUMENT", "Enter whole nonnegative endpoints.")
    start, end = int(start), int(end)
    if end <= start:
        raise SdkError("SDK.INVALID_ARGUMENT", "The exclusive end must be after the start.")
    length = end - start
    budget = 4 << 20
    if request["clock"] == "source-ticks":
        return compare_candidate_source_duration_limit(source, offer, budget, start_tick=start, duration_ticks=length)
    if request["clock"] == "visit-ticks":
        return compare_draft_visit_duration_limit(source, offer, budget, performance_plan_id=request["plan"],
                                                  visit_id=request["item"], start_tick=start, duration_ticks=length)
    if request["clock"] == "source-frames":
        return compare_candidate_frame_duration_limit(source, limits, offer, budget, asset_id=request["item"],
                                                      start_frame=start, frame_count=length)
    raise SdkError("SDK.INVALID_ARGUMENT", "Unknown interval clock.")


def score_note_window(source, request, byte_limit):
    from ostf_sdk import SdkError, check_implementation_offer, describe_capabilities, read_lite_note_window

    start, end = request["start"], request["end"]
    if any(not isinstance(tick, str) or not re.fullmatch(r"[0-9]{1,16}", tick) for tick in (start, end)):
        raise SdkError("SDK.INVALID_ARGUMENT", "Enter nonnegative whole ticks.")
    declaration = describe_capabilities()
    offer = request["operation"]
    visit = offer == "core-visit-part-note-window"
    core = visit or offer == "core-note-window"
    requirement = {"module": "midi" if core else "lite", "family": "OSTF" if core else "OSTF-Lite",
                   "version": "6.0.0" if core else "1.0.0", "action": "read", "featureIds": ["org.ostf.sdk." + offer + ".v1"]}
    assessment = check_implementation_offer(declaration, len(declaration), offer, {"requirements": [requirement]})
    if assessment["status"] == "unsupported" or any(
        finding["code"] not in ("bounded-claim-scope", "feature-semantics-unchecked") for finding in assessment["findings"]
    ):
        raise SdkError("SDK.UNSUPPORTED_FORMAT", "The SDK did not declare the requested note reader.")
    if visit:
        from ostf_sdk import read_core_visit_note_window
        notes = read_core_visit_note_window(source, request["plan"], int(start), int(end), byte_limit, 100000)
    elif core:
        from ostf_sdk import read_core_note_window
        notes = read_core_note_window(source, int(start), int(end), byte_limit, 100000,
                                      request.get("track") or None, request.get("clip") or None)
    else:
        notes = read_lite_note_window(source, int(start), int(end), byte_limit, 100000)
    rows = []
    for entry in notes[:256]:
        note = entry.note if visit else entry
        row = {"id": note.id, "clipId": note.clip_id, "startTick": note.start_tick, "endTick": note.end_tick,
               "pitch": note.pitch, "velocity": note.velocity}
        if core:
            row.update(trackId=note.track_id, soundSlotId=note.sound_slot_id, probability=note.probability)
        if visit:
            row.update(visitId=entry.visit_id, performanceStartTick=entry.performance_start_tick,
                       performanceEndTick=entry.performance_end_tick)
        rows.append(row)
    return {"count": len(notes), "notes": rows}


def review_lite_copy(folder, original, packaged, limits, omit_wrapper_id, omit_song_fields):
    from base64 import urlsafe_b64encode
    from ostf_sdk import (LiteCollapseError, LiteConversionLocations, convert_core_to_lite_result,
                          convert_ostfp_to_lite_result, describe_capabilities, inspect_implementation_profile,
                          inspect_ostfp, select_offer)

    source = original.copy_bytes()
    locations = LiteConversionLocations("source.ostfp" if packaged else "source.ostf", "copy.ostfl.json")
    wrapper_id = None
    try:
        if omit_song_fields:
            if packaged:
                raise ValueError("Song metadata omissions require a standalone Core 5.4 score.")
            digest = urlsafe_b64encode(bytes.fromhex(original.identify().sha256)).rstrip(b"=").decode("ascii")
            locations = LiteConversionLocations("ni:///sha-256;" + digest, "score.ostfl.json")
            conversion = convert_core_to_lite_result(source, len(source), 4 << 20, 100000, locations,
                                                     omit_song_fields=omit_song_fields)
        elif packaged:
            if omit_wrapper_id:
                manifest = inspect_ostfp(source, limits).read_member("manifest.json").copy_bytes()
                wrapper_id = json.loads(manifest)["projectId"]
            conversion = convert_ostfp_to_lite_result(source, limits, wrapper_id, 4 << 20, 100000, locations)
        else:
            conversion = convert_core_to_lite_result(source, len(source), 4 << 20, 100000, locations)
        report = conversion.report
        if conversion.candidate is not None:
            (folder / "output").write_bytes(conversion.candidate.copy_bytes())
    except LiteCollapseError as error:
        if error.report is None:
            # The projection stops at the strict boundary; these are diagnostics, not a conversion report.
            findings = {"blocked": [{"pointer": issue.pointer, "reason": issue.reason} for issue in error.issues],
                        "truncated": error.truncated}
            (folder / "report.json").write_text(json.dumps(findings), encoding="utf-8")
            return
        report = error.report
    result = {"conversion": report, "wrapperId": wrapper_id}
    if not packaged and not omit_song_fields:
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
    from ostf_sdk import (ArtifactIdentity, SdkError, append_candidate_history_snapshot, append_candidate_history_snapshot_and_reissue_evidence,
                          inspect_draft_history_project, inspect_native_ostfp_candidate, inspect_native_ostfp_draft,
                          inspect_candidate_generation_input, matches_migration_history_member,
                          restore_candidate_history_snapshot, restore_candidate_migration_source)

    project = inspect_native_ostfp_candidate(source, limits)
    history = project.history
    entries = history.entries if history else ()
    documents = declared_documents(project)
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
        identity = ArtifactIdentity(entry.sha256, entry.byte_length)
        if not matches_migration_history_member(output, identity):
            raise ValueError("SDK.IDENTITY_MISMATCH")
    (folder / "output").write_bytes(output.copy_bytes())
    (folder / "report.json").write_text(json.dumps(identity.as_dict()), encoding="utf-8")


def local_proposal_review(path, action, proposal, evidence):
    from ostf_sdk import EfficientTransactionStore, SqliteEfficientCheckpointStorage

    # All decisions by this OS user share one host-assigned namespace. The
    # envelope cannot select the database, namespace, or retention budget.
    namespace, max_records, max_bytes = "ostf-studio/local-proposal-review/v1", 8192, 8 << 20
    deciding = action in ("approve-proposal", "discard-proposal")
    if not path or (not deciding and not Path(path).exists()):
        if deciding:
            raise ValueError("Local proposal storage is unavailable.")
        return None
    if deciding:
        Path(path).parent.mkdir(parents=True, exist_ok=True)
    storage = SqliteEfficientCheckpointStorage(path, max_bytes)
    try:
        for _ in range(3):
            previous = storage.read(namespace)
            store = (EfficientTransactionStore.restore(previous.bytes.copy_bytes(), max_bytes, max_records, namespace)
                     if previous else EfficientTransactionStore(max_records, namespace))
            if not deciding and not any(row.transaction_id == proposal.transaction_id for row in store.snapshots()):
                return None
            row = store.retain(proposal, evidence)
            if not deciding or row.phase == "discarded":
                return row
            if action == "approve-proposal":
                store.refresh(row.transaction_id, evidence)
                row = store.accept(row.transaction_id, proposal.proposal_identity)
            else:
                row = store.end(row.transaction_id, proposal.proposal_identity, "discarded", "Discarded by local reviewer.")
            checkpoint = store.checkpoint(max_bytes)
            # The adapter stores opaque bytes. This namespace holds only an SDK
            # transaction checkpoint; it never represents an applied commit.
            written = storage.replace(namespace, previous.revision if previous else None, checkpoint)
            if written.state == "saved":
                return row
            if written.state != "conflict":
                break
        raise ValueError("The local review changed. Reopen the proposal to read its latest decision.")
    finally:
        storage.close()


def read_proposal_reply(folder, original, action):
    from ostf_sdk import (advance_efficient_proposal_status, inspect_efficient_proposal,
                          inspect_efficient_proposal_status)

    limit = 2 << 20
    reply = inspect_efficient_proposal_status(original.copy_bytes(), limit)
    if action == "match-reply":
        proposal = inspect_efficient_proposal((folder / "message-0").read_bytes(), limit, 1 << 20, 1 << 20)
        if (reply.transaction_id, reply.proposal_sha256) != (proposal.transaction_id, proposal.proposal_identity.sha256):
            raise ValueError("The status belongs to a different transaction or proposal.")
    elif action == "advance-reply":
        incoming = inspect_efficient_proposal_status((folder / "message-0").read_bytes(), limit)
        reply = advance_efficient_proposal_status(reply, incoming)
    report = {"state": reply.state, "sequence": reply.sequence, "transaction": reply.transaction_id,
              "proposalSha256": reply.proposal_sha256, "missing": len(reply.missing_blobs),
              "diagnostics": [item.code for item in reply.diagnostics[:16]], "output": reply.original.identify().as_dict()}
    (folder / "output").write_bytes(reply.original.copy_bytes())
    (folder / "report.json").write_text(json.dumps(report), encoding="utf-8")


def project_proposal(folder, original, limits, options):
    import sqlite3
    from uuid import uuid4
    from ostf_sdk import (SdkError, check_efficient_proposal_resources, inspect_efficient_proposal,
                          make_efficient_proposal, make_efficient_proposal_status, make_musical_snapshot_inventory,
                          project_ostfp_musical_snapshot)

    action = options["action"]
    def archive(raw):
        return project_ostfp_musical_snapshot(raw, limits).snapshot

    def attachment(index):
        return (folder / f"message-{index}").read_bytes()

    proposal_limit, inventory_limit, message_limit = 1 << 20, 1 << 20, 2 << 20
    titles = review = review_error = reply = None
    if action in ("propose-title", "propose-intent"):
        base, edited = archive(original.copy_bytes()), archive(attachment(0))
        if action == "propose-title":
            titles = [base.score.title, edited.score.title]
            if titles[0] == titles[1]:
                raise ValueError("The edited project has the same song title.")
            token = uuid4().hex
            intent = json.dumps({"messageId": "msg-" + token, "transactionId": "tx-" + token,
                                 "idempotencyKey": token, "id": "edit-" + token, "origin": "user-authored",
                                 "documents": [{"path": base.score_path, "operation": "replace",
                                                "allowedPointers": ["/song/title", "/document/revisionId"],
                                                "protectedPointers": []}], "assets": []}).encode()
        else:
            intent = attachment(1)
        proposal = make_efficient_proposal(base.original.copy_bytes(), edited.original.copy_bytes(), intent, limits,
                                          max_proposal_bytes=proposal_limit, max_inventory_bytes=inventory_limit,
                                          max_record_bytes=4 << 20, max_message_bytes=message_limit)
        output = proposal.original
    else:
        message = original.copy_bytes()
        proposal = inspect_efficient_proposal(message, message_limit, proposal_limit, inventory_limit)
        output = proposal.original
        if action in ("verify-proposal", "approve-proposal"):
            payload = json.loads(proposal.proposal_bytes.copy_bytes())
            inventories, blobs, titles = [], {}, []
            for index, key in enumerate(("baseInventory", "resultInventory")):
                snapshot = archive(attachment(index))
                closed = make_musical_snapshot_inventory(snapshot.original.copy_bytes(), limits, inventory_limit, 4 << 20)
                if closed.inventory.inventory_identity.as_dict() != payload[key]:
                    raise ValueError("The selected project does not match the proposal's " + key + ".")
                inventories.append(closed.inventory)
                for row in closed.inventory.members:
                    if row.sha256 not in blobs:
                        blobs[row.sha256] = snapshot.read_member(row.path)
                titles.append(snapshot.score.title)
            evidence = check_efficient_proposal_resources(message, message_limit, proposal_limit, inventory_limit,
                                                         inventories, blobs, limits)
            if evidence.state != "local-checks-passed" or any(state != "checked" for _, state in evidence.document_scopes):
                raise ValueError("The proposal's resources or document scopes could not be verified.")
            output = snapshot.original
        else:
            evidence = check_efficient_proposal_resources(message, message_limit, proposal_limit, inventory_limit,
                                                         [], {}, limits)
        try:
            row = local_proposal_review(options.get("reviewDatabase"), action, proposal, evidence)
            review = row.phase if row else "unreviewed"
            if review in ("ready", "discarded"):
                reply = make_efficient_proposal_status(row, "reply-" + uuid4().hex, message_limit,
                                                      in_reply_to=proposal.message_id).copy_bytes().decode("utf-8")
        except (OSError, sqlite3.Error, SdkError) as exc:
            if action in ("approve-proposal", "discard-proposal"):
                raise
            review, review_error = "unavailable", str(exc)[:350]
    payload = json.loads(proposal.proposal_bytes.copy_bytes())
    report = {"id": proposal.proposal_id, "description": payload.get("description", ""),
              "documents": payload["documents"], "assets": payload["assets"], "titles": titles,
              "review": review, "reviewError": review_error, "statusReply": reply, "output": output.identify().as_dict()}
    (folder / "output").write_bytes(output.copy_bytes())
    (folder / "report.json").write_text(json.dumps(report), encoding="utf-8")


def project_exchange(folder, original, packaged, limits, options):
    from uuid import uuid4
    from ostf_sdk import (ArtifactIdentity, ByteSequence, assemble_efficient_blob, inspect_bound_inventory,
                          inspect_efficient_blob_chunk, inspect_efficient_blob_request, make_full_project_inventory,
                          make_musical_snapshot_inventory, project_ostfp_musical_snapshot, read_blob_range)

    record_limit, chunk_limit, message_limit = 4 << 20, 1 << 20, 2 << 20
    project = None
    omitted = ()
    if packaged:
        if options.get("musicalSnapshot"):
            projection = project_ostfp_musical_snapshot(original.copy_bytes(), limits)
            omitted = projection.omitted_member_paths
            closed = make_musical_snapshot_inventory(projection.snapshot.original.copy_bytes(), limits, 1 << 20, record_limit)
        else:
            closed = make_full_project_inventory(original.copy_bytes(), limits, 1 << 20, record_limit)
        project, inventory = closed.project, closed.inventory
    else:
        inventory = inspect_bound_inventory(original.copy_bytes(), record_limit, 1 << 20)
    action = options["action"]
    report = {"project": inventory.project_id, "kind": inventory.kind}
    if action == "inventory":
        report["omitted"] = list(omitted)
        report["members"] = [{"path": row.path, **ArtifactIdentity(row.sha256, row.byte_length).as_dict()}
                             for row in inventory.members]
        output = inventory.original
    elif action == "snapshot":
        if project is None or inventory.kind != "musical-snapshot":
            raise ValueError("Open the source project and choose Musical snapshot before saving the archive.")
        output = project.original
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


def post_generation_message(endpoint, message, limit):
    """Post one caller-selected envelope. Resource URIs are independent of this transport."""
    import http.client
    import ipaddress
    from urllib.parse import urlsplit

    url = urlsplit(endpoint)
    if not url.hostname or url.username is not None or url.password is not None or url.fragment:
        raise ValueError("Enter a provider endpoint without credentials or a fragment.")
    if url.scheme == "http":
        try:
            local = ipaddress.ip_address(url.hostname).is_loopback
        except ValueError:
            local = url.hostname == "localhost"
        if not local:
            raise ValueError("Remote generation providers require HTTPS.")
        connection_type = http.client.HTTPConnection
    elif url.scheme == "https":
        connection_type = http.client.HTTPSConnection
    else:
        raise ValueError("A provider endpoint must use HTTPS or local HTTP.")
    connection = connection_type(url.hostname, url.port, timeout=12)
    try:
        path = (url.path or "/") + ("?" + url.query if url.query else "")
        connection.request("POST", path, body=message, headers={"Content-Type": "application/json",
                                                              "Accept": "application/json"})
        response = connection.getresponse()
        if not 200 <= response.status < 300:
            raise ValueError(f"Generation provider returned HTTP {response.status}.")
        reply = response.read(limit + 1)
        if len(reply) > limit:
            raise ValueError("SDK.RESOURCE_LIMIT: response exceeds the message limit.")
        return reply
    finally:
        connection.close()


def generation_query(operation, payload):
    return json.dumps({"protocol": "OSTF-Generation-Exchange", "protocolVersion": "1.1.0",
                       "messageId": operation + "-" + uuid.uuid4().hex, "operation": operation,
                       "payload": payload}).encode("utf-8")


def inspect_provider(folder, request, limits):
    from ostf_sdk import inspect_generation_capabilities, inspect_generation_submit_binding, correlate_generation_offer

    limit = 2 << 20
    if request["operation"] == "compare-provider-offer":
        pair = (folder / "input").read_bytes()
        split = request["querySize"]
        discovery = inspect_generation_capabilities(pair[:split], pair[split:], limit)
        binding = inspect_generation_submit_binding((folder / "message-1").read_bytes(), limit, limit,
                                                   (folder / "message-0").read_bytes(), limits, request["member"])
        result = correlate_generation_offer(discovery, binding)
        report = {"status": result.status, "capability": result.capability_id, "offer": result.offer_id,
                  "findings": [{"pointer": f.pointer, "required": f.required, "status": f.status} for f in result.findings]}
    else:
        if request["endpoint"]:
            query = generation_query("capabilitiesRequest", {})
            reply = post_generation_message(request["endpoint"], query, limit)
        else:
            query, reply = ((folder / name).read_bytes() for name in ("message-0", "message-1"))
        discovery = inspect_generation_capabilities(query, reply, limit)
        (folder / "query").write_bytes(discovery.original_request.copy_bytes())
        (folder / "reply").write_bytes(discovery.original_reply.copy_bytes())
        capabilities = json.loads(discovery.original_reply.copy_bytes())["payload"]["capabilities"]
        report = {"coverage": discovery.coverage, "capabilities": []}
        for capability in capabilities:
            report["capabilities"].append({"id": capability["id"], "offers": [
                {"id": offer["id"], "operations": offer.get("operations", []), "modes": offer.get("outputModes", [])}
                for offer in capability["offers"]]})
    (folder / "report.json").write_text(json.dumps(report, ensure_ascii=False), encoding="utf-8")


def generation_context_changes(before, after):
    old_paths, new_paths = set(before.member_paths), set(after.member_paths)
    changes = []
    for path in sorted(old_paths | new_paths):
        old = before.read_member(path) if path in old_paths else None
        new = after.read_member(path) if path in new_paths else None
        if old is not None and new is not None and old.identify() == new.identify():
            continue
        change = {"path": path, "kind": "added" if old is None else "removed" if new is None else "changed"}
        changes.append(change)
        # File-level changes are exhaustive. Short scalar previews make small parameter edits legible.
        if (old is None or new is None or not path.endswith((".json", ".ostf"))
                or max(old.byte_length, new.byte_length) > 128 * 1024):
            continue
        try:
            left, right = (json.loads(doc.copy_bytes()) for doc in (old, new))
        except (ValueError, RecursionError):
            continue
        preview = []
        def visit(a, b, pointer, depth):
            if len(preview) >= 8 or depth > 32:
                return
            if isinstance(a, dict) and isinstance(b, dict):
                for key in a:
                    if key in b:
                        visit(a[key], b[key], pointer + "/" + key.replace("~", "~0").replace("/", "~1"), depth + 1)
            elif isinstance(a, list) and isinstance(b, list):
                for i, (x, y) in enumerate(zip(a, b)):
                    visit(x, y, pointer + "/" + str(i), depth + 1)
            elif not isinstance(a, (list, dict)) and not isinstance(b, (list, dict)) and (type(a) != type(b) or a != b):
                preview.append({"pointer": pointer[:256], "before": json.dumps(a, ensure_ascii=False)[:120],
                                "after": json.dumps(b, ensure_ascii=False)[:120]})
        visit(left, right, "", 0)
        if preview:
            change["values"] = preview
    return changes


@dataclass(frozen=True, slots=True)
class GenerationNumber:
    text: str
    start: int = field(compare=False)
    end: int = field(compare=False)


def generation_parameter_view(raw, role):
    """Separate editable numbers from a verified companion, retaining their original byte offsets."""
    # Match whole JSON strings so digits in IDs, escaped keys or instructions are never replaced.
    tokens = re.finditer(rb'"(?:[^"\\]|\\.)*"|(-?[0-9]+(?:\.[0-9]+)?(?:[eE][+-]?[0-9]+)?)', raw)
    numbers = (m for m in tokens if m[1] is not None)

    def number(spelling):
        token = next(numbers)
        return GenerationNumber(spelling, token.start(), token.end())

    def check_extensions(obj):
        if obj.get("extensions"):
            raise ValueError("Extension dependencies require review")
        return obj

    shape = json.loads(raw, parse_int=number, parse_float=number, object_hook=check_extensions)
    fields = {}
    def take(row, key, pointer, label):
        value = row.get(key)
        if isinstance(value, GenerationNumber):
            fields[pointer] = (label, value)
            row[key] = None

    if role == "dsp":
        for g, graph in enumerate(shape["graphs"]):
            for n, node in enumerate(graph["nodes"]):
                if node["kind"] == "gain":
                    take(node, "gain", f"/graphs/{g}/nodes/{n}/gain", graph["id"] + " / " + node["id"])
    elif role == "expression":
        for i, lane in enumerate(shape["lanes"]):
            for j, point in enumerate(lane.get("points", [])):
                if isinstance(point.get("atTick"), GenerationNumber):
                    take(point, "value", f"/lanes/{i}/points/{j}/value", lane["id"] + " @ " + point["atTick"].text)
    return shape, fields


def merge_generation_parameters(documents, role, path, choices, conflicts):
    from ostf_sdk import ByteSequence
    from decimal import Decimal

    limit = 1 << 20
    if max(doc.byte_length for doc in documents) > limit:
        return None
    raw = [doc.copy_bytes() for doc in documents]
    try:
        views = [generation_parameter_view(data, role) for data in raw]
    except (KeyError, TypeError, AttributeError, ValueError, RecursionError):
        return None
    base, local, offered = (fields for _, fields in views)
    # The remaining trees include ordered graph/node IDs, point times, all bindings and resources.
    if (not (views[0][0] == views[1][0] == views[2][0])
            or not (base.keys() == local.keys() == offered.keys())):
        return None
    replacements = []
    for pointer in base:
        label, saved = local[pointer]
        original, proposed = base[pointer][1], offered[pointer][1]
        old, mine, theirs = (Decimal(v.text) for v in (original, saved, proposed))
        if mine == theirs or theirs == old:
            continue
        if mine != old:
            index = len(conflicts)
            conflicts.append({"path": path, "pointer": pointer, "label": label,
                              "base": original.text, "saved": saved.text, "candidate": proposed.text})
            if index >= len(choices):
                continue
            conflicts[-1]["selected"] = conflicts[-1][choices[index]]
            if choices[index] == "saved":
                continue
        replacements.append((saved.start, saved.end, proposed.text.encode("ascii")))
    # Splice only the selected tokens. Preserve whitespace, member order and all other numeric spellings.
    chunks = []
    pos = 0
    for start, end, value in sorted(replacements):
        chunks.extend((raw[1][pos:start], value))
        pos = end
    chunks.append(raw[1][pos:])
    return ByteSequence.capture(b"".join(chunks), limit * 2)


def compare_generation_edits(base, candidate, edited_bytes, limits, resolution=None):
    """Compare three closed musical snapshots and verify a separately saved result."""
    from io import BytesIO
    from zipfile import ZipFile, ZipInfo
    from ostf_sdk import SdkError, inspect_ostfp_host_inventory, project_ostfp_musical_snapshot

    projection = project_ostfp_musical_snapshot(edited_bytes, limits)
    edited = projection.snapshot
    projects = (base, edited, candidate)
    # Preserve number spelling in open-ended manifest data when comparing identities.
    def number(token):
        return ("number", token)

    manifests = [json.loads(p.read_member("manifest.json").copy_bytes(), parse_int=number, parse_float=number)
                 for p in projects]
    identities = [{name: manifest if name == "manifest.json" else project.read_member(name).identify()
                   for name in project.member_paths} for project, manifest in zip(projects, manifests)]
    original, local, offered = identities
    paths = sorted(original.keys() | local.keys() | offered.keys())
    report = {"localChanges": [p for p in paths if local.get(p) != original.get(p)],
              "editedSource": projection.original.identify().as_dict(),
              "omittedHistory": list(projection.omitted_member_paths)}
    def result(status, output=None):
        report["status"] = status
        return report, output

    choices = []
    if resolution is not None:
        basis = [base.original.identify().sha256, report["editedSource"]["sha256"], candidate.original.identify().sha256]
        choices = resolution.get("choices")
        if (resolution.get("basis") != basis or not isinstance(choices, list) or not choices
                or any(c not in ("saved", "candidate") for c in choices)):
            raise SdkError("SDK.STALE_ARTIFACT", "Compare the projects again before choosing parameter values.")

    if not (manifests[0]["projectId"] == manifests[1]["projectId"] == manifests[2]["projectId"]):
        return result("different-project")
    if local == offered:
        return result("already-applied", edited.original)
    if local == original:
        return result("use-candidate", candidate.original)
    if offered == original:
        return result("keep-edits", edited.original)

    titles = [m["title"] for m in manifests]
    if titles[1] != titles[0] and titles[2] != titles[0] and titles[1] != titles[2]:
        report["conflicts"] = ["manifest.json /title"]

    # Combining files requires the same owners, resource bindings and assets. A different
    # topology needs a decision about its dependencies before a new project can be written.
    if (original.keys() != local.keys() or local.keys() != offered.keys()
            or any(m.get("extensions") or m.get("metadata") for m in manifests)):
        return result("review-layout")
    def layout(manifest):
        def descriptor(row):
            return {key: value for key, value in row.items() if key != "sha256"}
        return dict(manifest, title=None, score=descriptor(manifest["score"]),
                    documents=[descriptor(row) for row in manifest["documents"]])
    if not (layout(manifests[0]) == layout(manifests[1]) == layout(manifests[2])):
        return result("review-layout")

    overlap = [p for p in paths if p != "manifest.json" and local[p] != offered[p]
               and local[p] != original[p] and offered[p] != original[p]]
    combined_members = {}
    parameter_conflicts = []
    if overlap:
        inventory = inspect_ostfp_host_inventory(base)
        roles = {doc["path"]: doc["role"] for doc in inventory["documents"]
                 if doc["version"] == "1.0.0" and doc["role"] in ("dsp", "expression")}
        for path in overlap:
            combined = None
            if path in roles:
                documents = [p.read_member(path) for p in projects]
                combined = merge_generation_parameters(documents, roles[path], path, choices, parameter_conflicts)
            if combined is None:
                report.setdefault("conflicts", []).append(path)
            else:
                combined_members[path] = combined
    if parameter_conflicts:
        report["parameterConflicts"] = parameter_conflicts
    if choices and len(choices) != len(parameter_conflicts):
        raise SdkError("SDK.STALE_ARTIFACT", "The parameter choices no longer match this comparison.")
    if report.get("conflicts") or (parameter_conflicts and not choices):
        if parameter_conflicts and not report.get("conflicts"):
            report["choiceBasis"] = [base.original.identify().sha256, report["editedSource"]["sha256"],
                                     candidate.original.identify().sha256]
        return result("conflict")

    template = candidate if titles[2] != titles[0] and titles[1] == titles[0] else edited
    manifest = template.read_member("manifest.json").copy_bytes()
    members = {}
    substitutions = {}
    for path in edited.member_paths:
        if path == "manifest.json":
            continue
        owner = candidate if local[path] == original[path] else edited
        members[path] = combined_members[path] if path in combined_members else owner.read_member(path)
        previous = template.read_member(path).identify()
        chosen = members[path].identify() if path in combined_members else identities[2 if owner is candidate else 1][path]
        if previous != chosen:
            old = ('"' + previous.sha256 + '"').encode("ascii")
            if old in substitutions or manifest.count(old) != 1:
                return result("review-layout")
            substitutions[old] = ('"' + chosen.sha256 + '"').encode("ascii")
    manifest = re.sub(rb'"[0-9a-f]{64}"', lambda m: substitutions.get(m[0], m[0]), manifest)

    # Stored ZIP32 with the original member order, mtime-independent bytes and no extraction.
    size = 22 + sum(76 + 2 * len(path.encode("utf-8")) for path in edited.member_paths)
    size += len(manifest) + sum(member.byte_length for member in members.values())
    if size > limits.max_archive_bytes:
        return result("SDK.RESOURCE_LIMIT")
    buffer = BytesIO()
    with ZipFile(buffer, "w", allowZip64=False) as archive:
        for path in edited.member_paths:
            data = manifest if path == "manifest.json" else members[path].copy_bytes()
            archive.writestr(ZipInfo(path), data)
    try:
        combined = project_ostfp_musical_snapshot(buffer.getvalue(), limits).snapshot
    except SdkError as exc:
        report["diagnostic"] = exc.diagnostic.code + " / " + str(exc)
        return result("review-dependencies")
    return result("combined", combined.original)


def generation_job(folder, options, limits):
    import hashlib
    import sqlite3
    from contextlib import closing
    from ostf_sdk import (SdkError, inspect_generation_submit_binding, inspect_generation_submission,
                          inspect_generation_status_reply, inspect_generation_cancellation_reply,
                          inspect_generation_job_state, inspect_generation_job_history,
                          inspect_generation_candidate_binding, correlate_generation_candidate,
                          validate_generation_candidate, inspect_generation_diagnostic)

    limit = 2 << 20
    action, endpoint = options["action"], options["endpoint"]
    files = [folder / f"message-{i}" for i in range(options["messageCount"])]
    candidate_archive = files[1] if action in ("candidate", "compare-edits") else None
    raw_submit = files[-2 if action in ("receipt", "state", "candidate", "compare-edits") else -1].read_bytes()
    submit = inspect_generation_submit_binding(raw_submit, limit, limit, files[0].read_bytes(), limits, options["member"])
    def post(message, job_id=None):
        response = post_generation_message(endpoint, message, limit)
        wire = json.loads(response)
        if isinstance(wire, dict) and wire.get("operation") == "diagnostic":
            notice = inspect_generation_diagnostic(response, limit, submit, job_id, json.loads(message)["messageId"])
            raise ValueError("\n".join(d.code + (" / " + d.message if d.message else "") for d in notice.diagnostics))
        return response

    key = json.loads(raw_submit)["payload"].get("idempotencyKey")
    if not isinstance(key, str) or not key:
        raise SdkError("SDK.INVALID_STRUCTURE", "A frozen Submit needs an idempotency key.")
    digest = submit.original.identify().sha256
    namespace = hashlib.sha256(json.dumps([endpoint, key], ensure_ascii=True).encode()).hexdigest()
    directory = Path(options["jobDirectory"])
    path = directory / (namespace + ".sqlite3")
    if action not in ("send", "receipt") and not path.is_file():
        raise ValueError("No saved receipt for this request and endpoint.")
    directory.mkdir(mode=0o700, parents=True, exist_ok=True)
    with closing(sqlite3.connect(path, timeout=20)) as db:
        db.execute("CREATE TABLE IF NOT EXISTS job (id INTEGER PRIMARY KEY CHECK(id=1), digest TEXT NOT NULL, "
                   "receipt BLOB, state BLOB, cancel_query BLOB)")
        db.execute("CREATE TABLE IF NOT EXISTS publications (candidate_id TEXT PRIMARY KEY, envelope BLOB NOT NULL, sha256 TEXT NOT NULL)")
        # Reserve the wire identity before sending: a lost reply may still mean the provider accepted it.
        if action == "send":
            with db:
                db.execute("INSERT OR IGNORE INTO job(id, digest) VALUES(1, ?)", (digest,))
        # Only this endpoint/key is locked, including while a request is in flight.
        with db:
            db.execute("BEGIN IMMEDIATE")
            saved = db.execute("SELECT digest, receipt, state, cancel_query FROM job WHERE id=1").fetchone()
            if saved and saved[0] != digest:
                raise SdkError("SDK.STALE_ARTIFACT", "This idempotency key already belongs to a different saved Submit.")
            receipt, last, cancel_query = saved[1:] if saved else (None, None, None)
            if not receipt and action not in ("send", "receipt"):
                raise ValueError("No verified receipt. Retry with the same Submit and endpoint or import its reply.")
            if action == "receipt":
                incoming = files[-1].read_bytes()
            elif action == "send" and not receipt:
                incoming = post(raw_submit)
            else:
                incoming = None
            acceptance = inspect_generation_submission(receipt or incoming, limit, submit)
            if not receipt:
                receipt = acceptance.original.copy_bytes()
                db.execute("INSERT INTO job(id,digest,receipt) VALUES(1,?,?) ON CONFLICT(id) DO UPDATE SET receipt=excluded.receipt",
                           (digest, receipt))
            initial = acceptance.job
            current = initial
            if last:
                if json.loads(last)["operation"] == "submission":
                    current = inspect_generation_submission(last, limit, submit).job
                elif cancel_query:
                    current = inspect_generation_cancellation_reply(cancel_query, last, limit, submit, initial).current
                else:
                    current = inspect_generation_job_state(last, limit, submit, initial).current
                current = inspect_generation_job_history(submit, (initial, current)).current
            report = {"disposition": acceptance.disposition}
            if incoming and incoming != receipt:
                replay = inspect_generation_submission(incoming, limit, submit)
                if not current or not replay.job:
                    raise SdkError("SDK.STALE_ARTIFACT", "A different receipt is already saved for this submission.")
                current = inspect_generation_job_history(submit, (initial, current, replay.job)).current
            if action in ("poll", "state", "candidate", "compare-edits", "cancel") and not current:
                raise ValueError("The provider rejected the submission. It has no job to track.")
            if action == "poll":
                query = generation_query("statusRequest", {"jobId": current.job_id, "requestSha256": current.request_sha256,
                                                           "afterSequence": current.sequence})
                reply = post(query, current.job_id)
                update = inspect_generation_status_reply(query, reply, limit, submit, current)
                current = update.current
                report["update"] = update.status
            if action == "state":
                update = inspect_generation_job_state(files[-1].read_bytes(), limit, submit, current)
                current = update.current
                report["update"] = update.status
            if action == "cancel":
                query = generation_query("cancel", {"jobId": current.job_id, "requestSha256": current.request_sha256})
                reply = post(query, current.job_id)
                update = inspect_generation_cancellation_reply(query, reply, limit, submit, current)
                current = update.current
                cancel_query = query
                report["cancellation"] = update.disposition
                report["diagnostics"] = json.loads(reply)["payload"].get("diagnostics", [])
            if current:
                history = inspect_generation_job_history(submit, (initial, current))
                current = history.current
                if current.original.copy_bytes() not in (receipt, last):
                    db.execute("UPDATE job SET state=?, cancel_query=? WHERE id=1",
                               (current.original.copy_bytes(), cancel_query if action == "cancel" else None))
                report.update(job=current.job_id, sequence=current.sequence, state=current.state,
                              cancellationRequested=current.cancellation_requested, candidates=current.candidate_ids)
                if current.progress:
                    p = current.progress
                    report["progress"] = {"phase": p.phase_id, "completed": p.completed_units, "total": p.total_units, "unit": p.unit}
            else:
                report["diagnostics"] = json.loads(receipt)["payload"]["diagnostics"]
            if candidate_archive:
                archive_bytes = candidate_archive.read_bytes()
                publication = inspect_generation_candidate_binding(files[-1].read_bytes(), limit, submit, current.job_id,
                                                                   archive_bytes, limits)
                history = inspect_generation_job_history(submit, (initial, current), (publication,))
                prior = db.execute("SELECT envelope FROM publications WHERE candidate_id=?", (publication.candidate_id,)).fetchone()
                if prior and prior[0] != publication.original.copy_bytes():
                    # Rebind the retained notice to the supplied archive, then compare immutable publication data.
                    previous = inspect_generation_candidate_binding(prior[0], limit, submit, current.job_id, archive_bytes, limits)
                    correlate_generation_candidate(publication, current, previous)
                report["candidate"] = {"id": publication.candidate_id, "status": history.candidates[0].status,
                                       "sequence": publication.published_at_sequence, "sha256": publication.artifact.archive_identity.sha256,
                                       "findings": [{"code": d.code, "severity": d.severity, "status": d.status}
                                                    for d in validate_generation_candidate(publication)]}
                detail = report["candidate"]
                detail["changes"] = generation_context_changes(submit.base_context, publication.output_context)
                detail["outputSha256"] = publication.output_context_bytes.identify().sha256
                detail["canSaveOutput"] = (detail["status"] == "listed" and submit.active_context_status == "match"
                                           and publication.active_context_status == publication.base_context_status == "match"
                                           and not any(d["severity"] == "error" for d in detail["findings"]))
                output = publication.output_context_bytes
                if action == "compare-edits":
                    comparison, output = compare_generation_edits(submit.base_context, publication.output_context,
                                                                  files[2].read_bytes(), limits, options.get("resolution"))
                    if not detail["canSaveOutput"]:
                        comparison.pop("choiceBasis", None)
                    detail["comparison"] = comparison
                    detail["canSaveOutput"] = detail["canSaveOutput"] and output is not None
                if detail["canSaveOutput"]:
                    detail["saveSha256"] = output.identify().sha256
                    if options.get("prepareOutput"):
                        (folder / "output").write_bytes(output.copy_bytes())
                db.execute("INSERT OR IGNORE INTO publications VALUES(?,?,?)",
                           (publication.candidate_id, publication.original.copy_bytes(), publication.artifact.archive_identity.sha256))
            report["checkedArchives"] = [{"id": item, "sha256": sha} for item, sha in
                                         db.execute("SELECT candidate_id,sha256 FROM publications ORDER BY candidate_id")]
    (folder / "report.json").write_text(json.dumps(report), encoding="utf-8")


def main():
    folder = Path(__file__).resolve().parent
    if sys.version_info < (3, 11):
        raise ValueError("Python 3.11+ required")
    sys.path.insert(0, str(folder / "sdk.zip"))
    from ostf_sdk import (ByteSequence, DraftClipVelocityEdit, DraftVelocityChange, OstfpLimits,
                          resolve_draft_core_comp_output_notes,
                          validate_core_vocal_references,
                          replace_candidate_core_title, replace_candidate_score_title, replace_core_title,
                          replace_ostfp_score_title, write_draft_core_velocity_batch, write_ostfp_velocity_batch,
                          write_draft_core_comp_output_velocities, write_ostfp_comp_output_velocities,
                          write_draft_core_note_splits, write_ostfp_note_splits,
                          write_draft_core_scale_additions, write_ostfp_scale_additions)
    request = json.loads((folder / "request.json").read_bytes())
    limits = OstfpLimits(max_archive_bytes=64 << 20, max_members=1024, max_expanded_bytes=128 << 20)
    if request.get("operation") in ("discover-provider", "compare-provider-offer"):
        inspect_provider(folder, request, limits)
        return
    if request.get("operation") == "generation-job":
        generation_job(folder, request, limits)
        return
    packaged = request["package"]
    budget = limits.max_archive_bytes if packaged else 4 << 20
    original = ByteSequence.capture((folder / "input").read_bytes(), budget)
    if request.get("operation") == "compare-offer-duration":
        verdict = compare_offer_duration(original.copy_bytes(), (folder / "message-0").read_bytes(), request, limits)
        (folder / "duration-result").write_text(verdict, encoding="ascii")
        return
    if request.get("operation") == "project-exchange":
        if request["action"] in ("inspect-reply", "match-reply", "advance-reply"):
            read_proposal_reply(folder, original, request["action"])
            return
        if request["action"] in ("propose-title", "propose-intent", "inspect-proposal", "verify-proposal",
                                "approve-proposal", "discard-proposal"):
            project_proposal(folder, original, limits, request)
            return
        project_exchange(folder, original, packaged, limits, request)
        return
    if request.get("operation") in ("lite-note-window", "core-note-window", "core-visit-part-note-window") and not packaged:
        report = score_note_window(original.copy_bytes(), request, budget)
        (folder / "report.json").write_text(json.dumps(report), encoding="utf-8")
        return
    if request.get("operation") == "expand-lite" and not packaged:
        from ostf_sdk import convert_lite_to_core
        core = convert_lite_to_core(original.copy_bytes(), budget, 4 << 20, 100000)
        (folder / "output").write_bytes(core.output.copy_bytes())
        return
    candidate = request["version"] == "6.0.0"
    if request["version"] not in ("5.4.0", "6.0.0"):
        raise ValueError("Unsupported score version")
    if request.get("operation") in ("package-readiness", "extract-reviewed-fallback", "assess-native-restore"):
        from ostf_sdk import SdkError, inspect_ostfp_host_inventory, preflight_edition_ostfp, validate_edition_ostfp
        from ostf_sdk.core import read_core_tempo_meter_map

        if not packaged or not candidate:
            raise ValueError("SDK.UNSUPPORTED_FORMAT: open an OSTFP 2.0 package.")
        supplied = {asset_id: (folder / f"message-{index}").read_bytes()
                    for index, asset_id in enumerate(request["externalAssetIds"])}
        archive = original.copy_bytes()
        if request["operation"] == "assess-native-restore":
            from ostf_sdk.plugin import assess_ostfp_native_restore

            validation = validate_edition_ostfp(archive, limits, external_assets=supplied)
            if validation.error or validation.project is None:
                code = validation.error.code if validation.error else "SDK.INVALID_STRUCTURE"
                raise ValueError(f"{code}: the OSTFP could not be verified for native restore assessment.")
            assessment = dict(request["assessment"], expectedArchiveSha256=request["archiveSha256"])
            report = assess_ostfp_native_restore(validation.project, assessment)
            (folder / "report.json").write_text(json.dumps(report, ensure_ascii=False), encoding="utf-8")
            return
        if request["operation"] == "extract-reviewed-fallback":
            if original.identify().sha256 != request["archiveSha256"]:
                raise ValueError("SDK.STALE_ARTIFACT: the reviewed archive changed.")
            validation = validate_edition_ostfp(archive, limits, external_assets=supplied)
            if validation.error or validation.project is None:
                code = validation.error.code if validation.error else "SDK.INVALID_STRUCTURE"
                raise ValueError(f"{code}: the OSTFP could not be verified for WAV extraction.")
            _, wave = read_fallback_wave(validation.project, request["id"])
            (folder / "output").write_bytes(wave.copy_bytes())
            (folder / "report.json").write_text(json.dumps(wave.identify().as_dict()), encoding="utf-8")
            return
        preflight = preflight_edition_ostfp(archive, limits, external_assets=supplied,
                                           include_score_overview=True,
                                           expected_archive_sha256=request["archiveSha256"])
        findings = preflight["findings"]
        retained = preflight["retainedAudioCandidates"]
        retained_waves = []
        native_devices = []
        tempo_meter = None
        if preflight["operations"]["read"]["status"] == "ready" and (
                retained or any(doc["family"] == "OSTF-Production-Session"
                                for doc in preflight["documentVersions"]["documents"])):
            validation = validate_edition_ostfp(archive, limits, external_assets=supplied)
            if not validation.error and validation.project is not None:
                from dataclasses import asdict

                try:
                    timeline = read_core_tempo_meter_map(validation.project.score.original.copy_bytes(),
                                                        4 << 20, 4096)
                    tempo_meter = {"ppq": timeline.ppq, "tempoCount": len(timeline.tempos),
                                   "meterCount": len(timeline.meters),
                                   "tempos": [asdict(point) for point in timeline.tempos[:32]],
                                   "meters": [asdict(point) for point in timeline.meters[:32]]}
                except SdkError:
                    # This supplementary inspection must not hide the package readiness result.
                    pass
                inventory = inspect_ostfp_host_inventory(validation.project)
                retained_waves = [row.id for row, _ in bound_fallback_waves(validation.project, inventory)]
                production = next((doc["path"] for doc in inventory["documents"]
                                   if doc["role"] == "productionSession"), None)
                if production:
                    document = json.loads(validation.project.read_member(production).copy_bytes())
                    for channel in document.get("channels", []):
                        if len(native_devices) >= 64:
                            break
                        try:
                            slots = validation.project.inspect_production_device_chain(channel["id"])
                        except SdkError:
                            continue
                        for slot in slots:
                            if slot.plugin:
                                native_devices.append({"channelId": channel["id"], "deviceId": slot.device_id,
                                                       "savedRenderer": dict(slot.plugin)})
                                if len(native_devices) == 64:
                                    break
        report = {"originalIdentity": preflight["originalIdentity"], "operations": preflight["operations"],
                  "scoreOverview": preflight["scoreOverview"],
                  "tempoMeter": tempo_meter,
                  "verifiedExternalAssets": preflight.get("verifiedExternalAssets", []),
                  "retainedAudioCount": len(retained), "retainedAudioCandidates": retained[:64],
                  "retainedWaves": retained_waves[:64],
                  "nativeDevices": native_devices,
                  "findingCount": len(findings), "findings": findings[:64]}
        (folder / "report.json").write_text(json.dumps(report, ensure_ascii=False), encoding="utf-8")
        return
    if request.get("operation") == "offline-phrase-copy" and candidate:
        offline_phrase_copy(folder, original.copy_bytes(), packaged, limits)
        return
    if request.get("operation") == "audio-note-copy":
        if packaged or not candidate:
            raise ValueError("SDK.UNSUPPORTED_FORMAT: open a standalone Core 6.0 score.")
        audio_note_copy(folder, original.copy_bytes(), request)
        return
    if request.get("operation") == "musicxml-playback-copy":
        musicxml_playback_copy(folder, original.copy_bytes(), packaged, limits, request["repeat"])
        return
    if request.get("operation") in ("performance-catalog", "sample-expression", "render-serial-dsp",
                                     "equality-catalog", "interpret-velocity", "verify-equality", "pcm-evidence", "check-external-asset",
                                     "extract-dsp-fallback", "compare-dsp-fallback", "prepared-session-parts"):
        if not packaged:
            raise ValueError("Open an OSTFP project.")
        performance_operation(folder, open_review_source(original.copy_bytes(), limits, True, candidate), request, limits, candidate)
        return
    if request.get("operation") == "extract-interchange-original":
        from ostf_sdk import extract_ostfp_interchange_original
        if not packaged or candidate:
            raise ValueError("SDK.UNSUPPORTED_FORMAT")
        member = extract_ostfp_interchange_original(original.copy_bytes(), limits, request["sourceId"])
        (folder / "output").write_bytes(member.output.copy_bytes())
        (folder / "report.json").write_text(json.dumps(member.identity.as_dict()), encoding="utf-8")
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
            raise ValueError("Lite conversion requires a Core 5.4 score.")
        review_lite_copy(folder, original, packaged, limits, request["omitWrapperId"], request.get("omitSongFields", []))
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
        package = open_review_source(original.copy_bytes(), limits, True, candidate)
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
        from ostf_sdk import (SdkError, inspect_ostfp_tools_edit_scope, validate_candidate_audio_model, validate_ostfp_audio_model,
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
                package = open_review_source(source, limits, True, candidate)
                if package.stored_renderers is not None:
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
        # An unreadable companion can block Tools edits while audio diagnostics are still usable.
        try:
            scope = inspect_ostfp_tools_edit_scope(source, limits, candidate=candidate)
            tool_edits = {"packageReview": scope.package_review_required,
                          "reviews": companion_review_lines(scope.reviews)}
        except SdkError as exc:
            tool_edits = {"error": str(exc)}
        (folder / "report.json").write_text(json.dumps({
            "scope": report.scope, "diagnostics": len(report.diagnostics),
            "deferred": len(report.deferred_renders), "messages": messages,
            "production": groups.production_present, "takeIssues": len(groups.diagnostics),
            "groups": choices, "regions": regions, "toolEditScope": tool_edits, "renderAlternatives": alternatives, "deviceChains": chains,
            "packageChecks": package_checks(source, limits, candidate),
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
    if "subtitle" in request:
        output = edit_score_subtitle(output, request["subtitle"], packaged, candidate, limits, budget)
    groups = {}
    comps = {}
    edited_notes = set()
    owners = {}
    ranges = {}
    if request["velocities"]:
        opened = open_review_source(original.copy_bytes(), limits, packaged, candidate)
        core = (opened.score if packaged else opened).original.copy_bytes()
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
    opened = open_review_source(data, limits, packaged, candidate)
    core = (opened.score if packaged else opened).original.copy_bytes()
    validate_core_vocal_references(core, len(core))
    if target := request.get("copyVersion"):
        if packaged:
            raise ValueError("Choose a standalone score destination for a compatible copy.")
        data = compatible_score_copy(data, candidate, target, request["relocating"],
                                     request.get("resourceDirectory"), request.get("destinationName"))
    if "newProjectTitle" in request:
        from uuid import uuid4
        from ostf_sdk import package_score
        if packaged or target:
            raise ValueError("Expected a standalone score in its original edition for a new project.")
        data = package_score(data, limits, "project-" + uuid4().hex, request["newProjectTitle"]).original.copy_bytes()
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
