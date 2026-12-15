"""Exercise the Studio worker and WAV adapter against the public SDK examples."""
from hashlib import sha256
import json
from pathlib import Path
import struct
import subprocess
import sys
from tempfile import TemporaryDirectory
import wave
from zipfile import ZipFile

root = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(root / "third_party/ostf-sdk/writer-sdk.zip"))
from ostf_sdk import OstfpLimits, migrate_draft_ostfp_to_candidate, migrate_ostfp_to_native_draft, package_score

host = Path(sys.argv[1]).resolve()
fixtures = root / "tests/fixtures/sdk"


def invoke(project, *args, error=None):
    run = subprocess.run([host, "--sdk-performance", project, sys.executable, *args], capture_output=True, timeout=150)
    if error:
        assert run.returncode != 0 and error in run.stderr, (args, run.stderr)
    else:
        assert run.returncode == 0, (args, run.stderr)
        if run.stdout:
            return json.loads(run.stdout)


def pcm(path, rate):
    with wave.open(str(path), "wb") as file:
        file.setparams((2, 2, rate, 0, "NONE", ""))
        file.writeframes(struct.pack("<4h", -32768, 16384, 8192, -16384))


def float_samples(path):
    data = path.read_bytes()
    assert data[:4] == b"RIFF" and struct.unpack_from("<I", data, 4)[0] == len(data) - 8 and data[8:12] == b"WAVE"
    pos, chunks = 12, {}
    while pos < len(data):
        name, size = struct.unpack_from("<4sI", data, pos)
        chunks[name] = data[pos+8:pos+8+size]
        pos += 8 + size + size % 2
    assert pos == len(data)
    assert struct.unpack_from("<HHIIHH", chunks[b"fmt "]) == (3, 2, 48000, 384000, 8, 32)
    frames, = struct.unpack("<I", chunks[b"fact"])
    return struct.unpack(f"<{frames * 2}f", chunks[b"data"])


def constrained_expression(destination, change):
    with ZipFile(fixtures / "03-musical-expression.ostfp") as original:
        members = {name: original.read(name) for name in original.namelist()}
    score, expression, manifest = (json.loads(members[key]) for key in ("score.ostf", "expression.json", "manifest.json"))
    change(score)
    members["score.ostf"] = json.dumps(score).encode()
    digest = sha256(members["score.ostf"]).hexdigest()
    expression["score"]["sha256"] = manifest["score"]["sha256"] = digest
    members["expression.json"] = json.dumps(expression).encode()
    manifest["documents"][0]["sha256"] = sha256(members["expression.json"]).hexdigest()
    members["manifest.json"] = json.dumps(manifest).encode()
    with ZipFile(destination, "w") as out:
        for key, value in members.items():
            out.writestr(key, value)


with TemporaryDirectory() as temp:
    folder = Path(temp)
    limits = OstfpLimits(max_archive_bytes=64 << 20, max_expanded_bytes=128 << 20, max_members=1024)

    examples = root / "examples/score-interchange"
    prepared = fixtures / "prepared-route.candidate.ostfp"
    original = prepared.read_bytes()
    parts = invoke(prepared, "session-parts")
    assert parts["participants"] == [{"participantId": "host", "kind": "human", "assignedTrackIds": ["lite.melody"]}]
    assert (parts["plan"], parts["startVisit"], parts["defaultRealization"]) == ("plan", 1, "fixed")
    intro, entry = parts["visits"]
    assert [s["sourceStartTick"] for s in intro["segments"]] == [480, 240]
    assert [s["performanceStartTick"] for s in intro["segments"]] == [0, 240]
    assert entry["id"] == "visit" and entry["parts"][0]["realization"] == "open" and entry["parts"][0]["role"] == "support"
    assert prepared.read_bytes() == original
    band = examples / "band-rehearsal.ostfp"
    band_report = invoke(band, "session-parts")
    assert [v["id"] for v in band_report["visits"]] == ["first", "second"]
    assert [p["assignedTrackIds"] for p in band_report["participants"]] == [["melody"], ["rhythm"], []]
    with ZipFile(band) as archive:
        manifest = json.loads(archive.read("manifest.json"))
        score = json.loads(archive.read(manifest["score"]["path"]))
        assert score.pop("document") == {"id": "band-rehearsal", "revisionId": "r1"}
        assert score == json.loads((examples / "rest-on-repeat.ostf").read_bytes())
        members = {name: archive.read(name) for name in archive.namelist()}
    session = json.loads(members["session.json"])

    def with_roster(name, roster):
        current = dict(session)
        if roster is None:
            del current["participants"]
        else:
            current["participants"] = roster
        snapshot = json.dumps(current).encode()
        updated_manifest = json.loads(members["manifest.json"])
        descriptor = next(doc for doc in updated_manifest["documents"] if doc["role"] == "distributedSession")
        descriptor["sha256"] = sha256(snapshot).hexdigest()
        updated_members = {**members, "session.json": snapshot, "manifest.json": json.dumps(updated_manifest)}
        destination = folder / name
        with ZipFile(destination, "w") as out:
            for path, data in updated_members.items():
                out.writestr(path, data)
        return destination

    assert invoke(with_roster("no-roster.ostfp", None), "session-parts")["participants"] == []
    invalid = [dict(session["participants"][0], assignedTrackIds=["missing-track"])]
    invoke(with_roster("unknown-track.ostfp", invalid), "session-parts", error=b"verify the session route")
    invoke(fixtures / "05-dsp-fallback.ostfp", "session-parts", error=b"verify the session route")
    reference = fixtures / "pcm/reference.wav"
    original_wav = reference.read_bytes()
    digest = sha256(original_wav).hexdigest()
    fixed = examples / "external-reference.ostfp"
    with ZipFile(fixed) as archive:
        declaration, = json.loads(archive.read("manifest.json"))["externalAssets"]
    candidate = package_score((examples / "two-takes-one-chorus.ostf").read_bytes(), limits, "test.external", "Reference")
    native = folder / "external-2.ostfp"
    with ZipFile(native, "w") as out:
        for path in candidate.member_paths:
            data = candidate.read_member(path).copy_bytes()
            if path == "manifest.json":
                manifest = json.loads(data)
                unsigned = {key: value for key, value in declaration.items() if key != "sha256"}
                manifest["externalAssets"] = [declaration, dict(unsigned, id="unchecked")]
                data = json.dumps(manifest).encode()
            out.writestr(path, data)
    changed = folder / "changed.wav"
    changed.write_bytes(original_wav[:-1] + bytes([original_wav[-1] ^ 1]))
    for project in (fixed, native):
        original = project.read_bytes()
        catalog = invoke(project, "claims")
        assert catalog["external"][0]["id"] == "reference.wav" and not catalog["claims"]
        checked = invoke(project, "external", "reference.wav", reference)
        assert checked["assetId"] == "reference.wav" and checked["declaredSha256"] == digest
        assert checked["identity"] == {"byteLength": len(original_wav), "sha256": digest}
        assert checked["archiveIdentity"]["sha256"] == sha256(original).hexdigest()
        invoke(project, "external", "reference.wav", changed, error=b"SDK.STALE_ARTIFACT")
        invoke(project, "external", "absent", reference, error=b"SDK.UNRESOLVED_RESOURCE")
        assert project.read_bytes() == original
    empty = folder / "empty"
    empty.touch()
    unchecked = invoke(native, "external", "unchecked", empty)
    assert unchecked["declaredSha256"] is None and unchecked["identity"] == {"byteLength": 0, "sha256": sha256(b"").hexdigest()}
    with empty.open("wb") as file:
        file.truncate((64 << 20) + 1)
    invoke(native, "external", "unchecked", empty, error=b"SDK.RESOURCE_LIMIT")
    assert reference.read_bytes() == original_wav

    def editions(name):
        fixed = fixtures / name
        draft = migrate_ostfp_to_native_draft(fixed.read_bytes(), limits)
        native = folder / name
        native.write_bytes(migrate_draft_ostfp_to_candidate(draft.output.copy_bytes(), limits).output.copy_bytes())
        return fixed, native

    fixed_fallback, native_fallback = editions("05-dsp-fallback.ostfp")
    with ZipFile(fixed_fallback) as archive:
        fallback_members = {name: archive.read(name) for name in archive.namelist()}
    stored_wav = fallback_members["assets/retained.wav"]
    alternative = "retained-alternative"
    saved_wav = folder / "extracted.wav"
    for project in (fixed_fallback, native_fallback):
        before = project.read_bytes()
        assert [row["id"] for row in invoke(project, "catalog")["fallback"]] == [alternative]
        assert "portable-alternative -> retained-audio" in invoke(project, "audio-model")["summary"]
        invoke(project, "save-fallback", alternative, saved_wav)
        assert saved_wav.read_bytes() == stored_wav
        checked = invoke(project, "compare-fallback", alternative, native_fallback)
        assert checked["identical"] and checked["original"] == checked["compared"]
        assert checked["original"] == {"asset": "retained-audio", "sha256": sha256(stored_wav).hexdigest(), "byteLength": len(stored_wav)}
        invoke(project, "save-fallback", "absent", saved_wav, error=b"SDK.UNRESOLVED_RESOURCE")
        assert saved_wav.read_bytes() == stored_wav
        invoke(project, "save-fallback", alternative, project, error=b"different file")
        invoke(project, "compare-fallback", alternative, fixed, error=b"SDK.UNRESOLVED_RESOURCE")
        assert project.read_bytes() == before

    # Change one sample in a real archived WAV and repin its Production, DSP and package descriptors.
    def fallback_revision(name, rename_graph=False, corrupt=False):
        members = fallback_members.copy()
        manifest, production, dsp = (json.loads(members[path]) for path in ("manifest.json", "production.json", "dsp.json"))
        members["assets/retained.wav"] = stored_wav[:-1] + bytes([stored_wav[-1] ^ 1])
        digest = sha256(members["assets/retained.wav"]).hexdigest()
        for asset in manifest["assets"] + production["assets"]:
            if asset["id"] in ("package-retained-audio", "retained-audio") and not corrupt:
                asset["sha256"] = digest
        if rename_graph:
            dsp["graphs"][0]["id"] = dsp["renderAlternatives"][0]["graphId"] = "another-graph"
            for device in production["devices"]:
                if device.get("portableDspGraphId") == "portable-alternative":
                    device["portableDspGraphId"] = "another-graph"
        members["production.json"] = json.dumps(production).encode()
        dsp["productionSha256"] = sha256(members["production.json"]).hexdigest()
        members["dsp.json"] = json.dumps(dsp).encode()
        for member in manifest["documents"]:
            member["sha256"] = sha256(members[member["path"]]).hexdigest()
        members["manifest.json"] = json.dumps(manifest).encode()
        destination = folder / name
        with ZipFile(destination, "w") as output:
            for path, content in members.items():
                output.writestr(path, content)
        return destination

    revised = fallback_revision("revision.ostfp")
    before = revised.read_bytes()
    checked = invoke(native_fallback, "compare-fallback", alternative, revised)
    assert not checked["identical"] and checked["original"]["sha256"] != checked["compared"]["sha256"]
    assert revised.read_bytes() == before
    invoke(fixed_fallback, "compare-fallback", alternative, fallback_revision("other-graph.ostfp", rename_graph=True),
           error=b"different device or graph")
    invoke(fixed_fallback, "compare-fallback", alternative, fallback_revision("broken.ostfp", corrupt=True), error=b"SDK.")
    unbound = folder / "unbound.ostfp"
    manifest = json.loads(fallback_members["manifest.json"])
    manifest["bindings"] = [binding for binding in manifest["bindings"] if binding["resourceId"] != "retained-audio"]
    with ZipFile(unbound, "w") as output:
        for path, data in fallback_members.items():
            output.writestr(path, json.dumps(manifest) if path == "manifest.json" else data)
    assert invoke(unbound, "catalog")["fallback"] == []
    invoke(fixed_fallback, "compare-fallback", alternative, unbound, error=b"SDK.UNRESOLVED_RESOURCE")
    invoke(fixed_fallback, "compare-fallback", alternative, examples / "two-takes-one-chorus.ostf", error=b"SDK.UNSUPPORTED_FORMAT")

    for project in editions("03-musical-expression.ostfp"):
        original = project.read_bytes()
        catalog = invoke(project, "catalog")
        lanes = [row["id"] for row in catalog["expression"]]
        assert "energy.main" in lanes and "energy.alternate" in lanes
        assert [row["id"] for row in catalog["velocity"]] == ["velocity.main", "velocity.conflict"]
        review = invoke(project, "interpret", "velocity.main")
        assert review["target"] == dict(trackId="lite.melody", clipId="lite.clip.1", noteId="lite.note.1.1", atTick=0, before=80)
        result = review["report"]["evaluations"][0]
        assert (result["status"], result.get("value"), review["archiveIdentity"]["sha256"]) == ("proposed", 60, sha256(original).hexdigest()), review
        arrangement = root / "tests/fixtures/ostf52/03-midi-take-comp.ostf"
        saved = folder / "placed.ostf"
        source_song = json.loads(arrangement.read_bytes())
        placed_review = invoke(project, "place-interpretation", "velocity.main", arrangement, saved)
        assert placed_review["target"] == review["target"] and "clipScoreSha256" in placed_review
        placed_song = json.loads(saved.read_bytes())
        authored_clips = source_song["tracks"][0]["clips"]
        clips = placed_song["tracks"][0]["clips"]
        assert clips[:-1] == authored_clips and placed_song["tracks"][1:] == source_song["tracks"][1:]
        with ZipFile(project) as archive:
            score = json.loads(archive.read(json.loads(archive.read("manifest.json"))["score"]["path"]))
        source_notes = score["tracks"][0]["clips"][0]["notes"]
        placed_notes = clips[-1]["notes"]
        assert len(placed_notes) == len(source_notes)
        for index, (placed, authored) in enumerate(zip(placed_notes, source_notes)):
            assert placed["id"] != authored["id"] and placed["pitch"] == authored["pitch"]
            assert placed.get("velocity") == (60 if index == 0 else authored.get("velocity"))
            assert ("velocity" in placed) == (index == 0 or "velocity" in authored)
            for key in ("start", "duration"):
                assert placed[key] * score["ppq"] == authored[key] * placed_song["ppq"]
        saved_bytes = saved.read_bytes()
        unresolved = invoke(project, "place-interpretation", "velocity.conflict", arrangement, saved)
        assert "clipScoreSha256" not in unresolved and saved.read_bytes() == saved_bytes
        conflict = invoke(project, "interpret", "velocity.conflict")["report"]["evaluations"][0]
        assert conflict["reasonCodes"] == ["priority-tie"] and "value" not in conflict
        for tick, expected in [(0, 0.25), (15360, 0.5), (30720, 0.75), (61440, None)]:
            sample = invoke(project, "sample", "energy.main", str(tick))
            assert (sample["value"], sample["atTick"], sample["unit"]) == (expected, tick, "normalized")
        assert invoke(project, "sample", "energy.alternate", "61439")["value"] == 0.5
        invoke(project, "sample", "missing", "0", error=b"SDK.UNRESOLVED_RESOURCE")
        invoke(project, "sample", "energy.main", "-1", error=b"Source Tick")
        assert project.read_bytes() == original

    def protect(score):
        score["generation"] = dict(status="current", dependencies={"scope": "none"}, processes=[
            dict(id="gen.test", generator=dict(id="test", version="1"), inputs=[], outputs=[{"type": "clip", "id": "lite.clip.1"}],
                 protectedNoteIds=["lite.note.1.1"])])

    def strict(score):
        score["tracks"][0]["directions"][0]["parameters"]["adherence"] = "strict"

    def deviation(score):
        score["tracks"][0]["clips"][0]["notes"][0]["velocityDeviation"] = -70

    guarded = folder / "constrained.ostfp"
    for change, reason in [(protect, "protected-note"), (strict, "track-direction"), (deviation, "SDK.INVALID_STRUCTURE")]:
        constrained_expression(guarded, change)
        guarded_review = invoke(guarded, "interpret", "velocity.main")
        result = guarded_review["report"]["evaluations"][0]
        assert result["reasonCodes"] == ["protected-or-strict-constraint"] and "value" not in result, result
        assert guarded_review["reviewReason"] == reason
        blocked = invoke(guarded, "place-interpretation", "velocity.main", arrangement, saved)
        assert blocked["reviewReason"] == reason and "clipScoreSha256" not in blocked and saved.read_bytes() == saved_bytes

    def later_direction(score):
        strict(score)
        score["tracks"][0]["directions"][0].update(start=960, duration=960)

    constrained_expression(guarded, later_direction)
    assert invoke(guarded, "interpret", "velocity.main")["report"]["evaluations"][0]["value"] == 60

    constrained_expression(guarded, lambda score: score["tracks"][0]["clips"][0]["notes"][0].pop("velocity"))
    missing_velocity = invoke(guarded, "interpret", "velocity.main")
    assert missing_velocity["target"]["before"] is None and missing_velocity["report"]["evaluations"][0]["value"] == 60

    def visit_interaction(score):
        score["tracks"].append(dict(id="partner", name="Partner", trackType="melodic", clips=[]))
        score["ensembleInteractions"] = [dict(id="follow", actorTrackId="lite.melody", partnerTrackId="partner",
            relation="reinforce", adherence="strict", scope=dict(performancePlanId="plan", visitId="section.1"))]
        score["performancePlans"] = [dict(id="plan", mode="orderedFinite", defaultRealization="fixed", visits=[
            dict(id="section.1", ordinal=0, sourceSectionIds=["lite.section.1"], parts=[])])]

    constrained_expression(guarded, visit_interaction)
    visit_review = invoke(guarded, "interpret", "velocity.main")
    assert visit_review["reviewReason"] == "ensemble-interaction" and "value" not in visit_review["report"]["evaluations"][0]

    equality = fixtures / "09-reproducibility.ostfp"
    source_digest = sha256(equality.read_bytes()).digest()
    report_path = folder / "verification.json"
    with ZipFile(equality) as package:
        authored = json.loads(package.read("reproducibility.json"))
    outcomes = {"retain-a": "met", "different-stored-bytes": "unmet", "same-json-values": "met"}
    assert {row["id"] for row in invoke(equality, "claims")["claims"]} == set(outcomes)
    for claim, status in outcomes.items():
        receipt = invoke(equality, "verify", claim, report_path)
        native = json.loads(report_path.read_bytes())
        obs = receipt["observation"]
        assert obs["status"] == status and obs["claimId"] == claim and obs["basis"] == "independent-evaluation"
        assert obs["environmentId"] == native["environments"][-1]["id"] and obs["evidenceResourceIds"]
        assert native["observations"].pop() == obs and native["environments"].pop()["platform"]["architecture"]
        assert native == authored and sha256(report_path.read_bytes()).hexdigest() == receipt["sha256"]
    saved = report_path.read_bytes()
    invoke(equality, "verify", "unknown", report_path, error=b"SDK.UNRESOLVED_RESOURCE")
    assert report_path.read_bytes() == saved and sha256(equality.read_bytes()).digest() == source_digest
    assert invoke(project, "claims")["claims"] == []
    invoke(project, "verify", "retain-a", report_path, error=b"SDK.UNRESOLVED_RESOURCE")
    assert report_path.read_bytes() == saved

    audio, output = folder / "input.wav", folder / "result.wav"
    pcm(audio, 48000)
    source = audio.read_bytes()
    for project in editions("serial-delay.ostfp"):
        original = project.read_bytes()
        catalog = invoke(project, "catalog")
        assert [row["id"] for row in catalog["dsp"]] == ["delayed-inversion"]
        invoke(project, "render", "delayed-inversion", audio, output, "tail")
        assert float_samples(output) == (0, 0, 0, 0, 2, -1, -0.5, 1)
        # The rendered float file can be used as input again, including peaks above unity.
        next_wave = folder / "second.wav"
        invoke(project, "render", "delayed-inversion", output, next_wave, "tail")
        assert float_samples(next_wave)[-4:] == (-4, 2, 1, -2)
        invoke(project, "render", "delayed-inversion", audio, output, "trim")
        assert float_samples(output) == (0, 0, 0, 0)
        assert project.read_bytes() == original
    saved = output.read_bytes()
    invoke(project, "render", "delayed-inversion", audio, audio, "tail", error=b"different file")
    assert audio.read_bytes() == source
    invoke(fixtures / "04-portable-dsp.ostfp", "render", "portable-chain", audio, output, "tail", error=b"SDK.")
    assert output.read_bytes() == saved
    pcm(audio, 44100)
    invoke(project, "render", "delayed-inversion", audio, output, "tail", error=b"SDK.INVALID_ARGUMENT")
    assert output.read_bytes() == saved
    # Inject a nonfinite sample into a genuine float WAV; a partial render must never replace the destination.
    bad = bytearray(next_wave.read_bytes())
    struct.pack_into("<f", bad, bad.index(b"data") + 8, float("inf"))
    audio.write_bytes(bad)
    invoke(project, "render", "delayed-inversion", audio, output, "tail", error=b"DSP stopped at frame")
    assert output.read_bytes() == saved

    def detector_project(source_project, destination):
        # The SDK 1.1 serial subset accepts an explicit mono-to-stereo unity
        # matrix on the detector branch of the pinned compressor example.
        with ZipFile(source_project) as package:
            members = {name: package.read(name) for name in package.namelist()}
        manifest = json.loads(members["manifest.json"])
        descriptor = next(row for row in manifest["documents"] if row["role"] == "dsp")
        path = descriptor["path"]
        document = json.loads(members[path])
        graph = document["graphs"][0]
        graph["inputs"].append(dict(id="key", binding="sidechain", channels=1, required=True))
        graph["nodes"].append(dict(id="duplicate", kind="matrix", channels=2, inputChannels=1, coefficients=[[1], [1]]))
        graph["connections"].extend((
            {"from": dict(kind="input", id="key"), "to": dict(kind="node", id="duplicate", port="in")},
            {"from": dict(kind="node", id="duplicate"), "to": dict(kind="node", id="shape", port="detector")},
        ))
        members[path] = json.dumps(document).encode()
        descriptor["sha256"] = sha256(members[path]).hexdigest()
        members["manifest.json"] = json.dumps(manifest).encode()
        with ZipFile(destination, "w") as package:
            for name, data in members.items():
                package.writestr(name, data)

    main_wav, detector_wav = folder / "main.wav", folder / "detector.wav"
    wrong_clock_wav = folder / "wrong-clock.wav"
    pcm(main_wav, 48000)
    pcm(wrong_clock_wav, 44100)
    detector_pcm = struct.pack("<2f", 4, 0)
    detector_wav.write_bytes(struct.pack("<4sI4s4sIHHIIHHH4sII4sI", b"RIFF", 50 + len(detector_pcm), b"WAVE",
        b"fmt ", 18, 3, 1, 48000, 48000 * 4, 4, 32, 0, b"fact", 4, 2, b"data", len(detector_pcm)) + detector_pcm)
    for index, project in enumerate(editions("serial-compressor.ostfp")):
        keyed = folder / f"keyed-{index}.ostfp"
        detector_project(project, keyed)
        original = keyed.read_bytes()
        assert invoke(keyed, "catalog")["dsp"][0]["sidechain"] == {"id": "key", "required": True}
        invoke(keyed, "render", "compress", main_wav, output, "trim", "key", detector_wav)
        assert float_samples(output) == (-0.5, 0.25, 0.25, -0.5)
        saved = output.read_bytes()
        invoke(keyed, "render", "compress", main_wav, output, "trim", error=b"SDK.UNRESOLVED_RESOURCE")
        invoke(keyed, "render", "compress", main_wav, output, "trim", "wrong", detector_wav, error=b"SDK.INVALID_ARGUMENT")
        invoke(keyed, "render", "compress", main_wav, output, "trim", "key", main_wav, error=b"SDK.INVALID_ARGUMENT")
        invoke(keyed, "render", "compress", wrong_clock_wav, output, "trim", "key", detector_wav, error=b"sample rate and frame count")
        detector_bytes = detector_wav.read_bytes()
        invoke(keyed, "render", "compress", main_wav, detector_wav, "trim", "key", detector_wav, error=b"different file")
        assert output.read_bytes() == saved and detector_wav.read_bytes() == detector_bytes and keyed.read_bytes() == original
print("Verified Expression sampling and interpretation, Reproducibility observations and serial DSP output.")
