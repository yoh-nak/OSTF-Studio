"""Exercise both package readers, Studio's embedded worker and the emitted MIDI bytes."""
import hashlib
import json
from pathlib import Path
import subprocess
import sys
from tempfile import TemporaryDirectory
from zipfile import ZipFile

root = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(root / "third_party/ostf-sdk/writer-sdk.zip"))
sys.path.insert(0, str(root / "src/ui"))
from ostf_sdk import OstfpLimits, SdkError, inspect_native_ostfp_candidate, inspect_ostfp
from sdk_writer import apply_audio_comps, audio_comp_review, inspect_frame, inspect_score_range, score_checks, visit_entry_midi


def check_score_ranges():
    score = json.loads((root / "tests/fixtures/sdk/midi-take-selection.candidate.ostf").read_bytes())
    del score["takeGroups"]
    track = score["tracks"][0]
    clip = {"id": "c", "start": 120, "duration": 360,
            "notes": [{"id": "n", "start": 0, "duration": 240, "pitch": 60}],
            "midiEvents": [{"id": "cc", "type": "controlChange", "controller": 11, "value": 0, "start": 0}],
            "vocalPerformances": [{"id": "sing", "voiceId": "v", "phonemeEvents": [
                {"id": "onset", "unitId": "u", "alphabet": "ipa", "symbol": "s", "start": -20, "duration": 30}]}]}
    track["clips"] = [clip]
    score["lyrics"] = {
        "documents": [{"id": "doc"}], "voices": [{"id": "v", "trackId": track["id"], "documentId": "doc"}],
        "phrases": [{"id": "p", "documentId": "doc", "text": "Sa"}],
        "units": [{"id": "u", "phraseId": "p", "text": "Sa"}],
        "alignments": [{"id": "a", "noteIds": ["n"], "unitIds": ["u"], "voiceId": "v"}]}
    score["performancePlans"] = [{"id": "plan", "mode": "orderedFinite", "defaultRealization": "fixed",
                                  "visits": [{"id": name, "ordinal": i, "sourceRange": {"start": 0, "duration": 480},
                                              "parts": []} for i, name in enumerate(("first", "second"))]}]

    def query(kind, start, end):
        return inspect_score_range(json.dumps(score).encode(), dict(kind=kind, start=start, end=end,
                                   track=track["id"], clip="c", voice="v", plan="plan", rate=44100))

    assert query("notes", 119, 120)["count"] == query("notes", 360, 400)["count"] == 0
    assert "[120, 360)" in query("notes", 155, 156)["rows"][0]
    assert "Sa" in query("lyrics", 155, 156)["rows"][0]
    assert "-20" in query("phonemes", 100, 120)["rows"][0]
    assert query("phonemes", 130, 140)["count"] == 0
    assert query("midi", 100, 120)["count"] == 0
    assert "value=0" in query("midi", 120, 121)["rows"][0]
    row, = query("performance", 600, 601)["rows"]
    assert "second" in row and "[600, 840)" in row and "[120, 360)" in row
    assert "735/32" in query("frames", 0, 1)["rows"][1]
    for version in ("5.4.0", "6.0.0"):
        score["version"] = version
        assert inspect_frame(json.dumps(score).encode(), dict(kind="sourceFrame", frame=1, rate=44100))["rows"] == ["32/735"]
        first, second = query("route", 479, 481)["rows"]
        assert "first" in first and "[479, 480)" in first
        assert "second" in second and "[480, 481)" in second and "[0, 1)" in second
    for bounds in ((-1, 5), (5, 5), (5, 4), (0, 2**53), (True, 3)):
        try:
            query("notes", *bounds)
        except ValueError:
            continue
        raise AssertionError("Invalid tick range accepted")


def check_audio_edits(limits):
    def open_fixture(name):
        return inspect_native_ostfp_candidate((root / "tests/fixtures/sdk" / name).read_bytes(), limits)

    def edit(package, target, **choice):
        review = audio_comp_review(package.original.copy_bytes(), limits, target, choice, True)
        result = apply_audio_comps(package.original, limits, [review], True)
        after = inspect_native_ostfp_candidate(result.copy_bytes(), limits)
        for path in package.member_paths:
            if path not in ("manifest.json", "mix/production.json"):
                assert package.read_member(path).copy_bytes() == after.read_member(path).copy_bytes()
        try:
            apply_audio_comps(result, limits, [review], True)
        except ValueError:
            pass
        else:
            raise AssertionError("Accepted a stale review")
        return after

    original = open_fixture("visit-selection.ostfp")
    source = original.original.copy_bytes()
    checks = score_checks(source, True, limits)["preflight"]
    assert checks["count"] == 0 and checks["operations"]["edit"]["status"] == "requires-check"
    assert checks["operations"]["preview"]["status"] == "blocked"
    broken = score_checks(b"invalid", True, limits)["preflight"]
    assert broken["rows"][0]["code"] == "SDK.INVALID_PACKAGE_HEADER"
    assert broken["operations"]["read"]["status"] == "blocked"
    assert broken["operations"]["preserve"]["status"] == "ready"

    def frame(index):
        return inspect_frame(source, dict(kind="planFrame", plan="fade-plan", rate=49152, frame=index), limits, True)["rows"]

    assert frame(24) == ["fade-cut   2/1"]
    assert frame(56) == ["fade-repeat   0/1"]
    for candidate in (False, True):
        name = "audio-comps.candidate.ostfp" if candidate else "audio-comps.ostfp"
        data = (root / "tests/fixtures/sdk" / name).read_bytes()
        point = dict(kind="sourceFrame", frame=23000, rate=48000, region="region")
        report = inspect_frame(data, point, limits, candidate)
        assert report["rows"] == ["920/1"] and report["assetFrame"] == "1/2" and report["regionMode"] == "fit"
        for invalid in (dict(point, region="missing"), dict(point, frame=0)):
            try:
                inspect_frame(data, invalid, limits, candidate)
            except (ValueError, SdkError):
                continue
            raise AssertionError("Invalid region lookup accepted")
    for index in (-1, True, 112, 2**53):
        try:
            frame(index)
        except (ValueError, SdkError):
            continue
        raise AssertionError("Invalid plan frame accepted")
    target = dict(plan="fade-plan", visit="fade-repeat")
    alt = edit(original, "room-group", **target, mode="override", value="alternate-comp")
    silent = edit(alt, "room-group", **target, mode="override", value=None)
    restored = edit(silent, "room-group", **target, mode="inherit")
    for package, expected, source in ((alt, "alternate-comp", "visit"), (silent, None, "visit"),
                                      (restored, "room-comp", "saved")):
        row, = package.inspect_audio_visit("fade-plan", "fade-repeat", 512).groups
        assert (row.comp_id, row.source) == (expected, source)
        assert package.inspect_audio_visit("fade-plan", "fade-cut", 512) == original.inspect_audio_visit("fade-plan", "fade-cut", 512)
    core = json.loads(original.score.original.copy_bytes())
    core["timeline"]["tempoChanges"][0]["bpm"] = 90.125
    core["timeline"]["meterChanges"][0].update(numerator=5, denominator=8, beatGroups=[2, 3])
    clock = score_checks(json.dumps(core).encode(), True)["tempoMeter"]
    assert clock["bpm"][0] == "0   721/8 BPM" and clock["signatures"][0] == "0   5/8   2+3"
    regions = open_fixture("native-regions.ostfp")
    cropped = edit(regions, "room-region", mode="crop", start=3, count=3)
    moved = edit(cropped, "room-region", mode="move", tick=240)
    placement = moved.inspect_native_audio_region_placement("room-region", 512)
    assert (placement.start.source_tick, placement.source_start_frame, placement.source_frame_count) == (240, 3, 3)
    try:
        edit(regions, "room-region", mode="crop", start=7, count=2)
    except SdkError:
        pass
    else:
        raise AssertionError("Accepted an out-of-bounds WAV crop")


def make_package(source, destination, mode):
    with ZipFile(source) as archive, ZipFile(destination, "w") as rebuilt:
        manifest = json.loads(archive.read("manifest.json"))
        score = json.loads(archive.read("score.ostf"))
        production = json.loads(archive.read("production.json"))
        score["midi"] = {"buses": [{"id": "keys", "name": "Keys"}]}
        track = score["tracks"][0]
        track["midi"] = {"busId": "missing" if mode == "missing" else "keys", "mode": "singleChannel", "channel": 3}
        events = [
            {"type": "controlChange", "controller": 0, "value": 2},
            {"type": "controlChange", "controller": 32, "value": 7},
            {"type": "programChange", "program": 19},
            {"type": "controlChange", "controller": 0, "value": 5},
            {"type": "pitchBend", "value14": 12345},
        ]
        for index, event in enumerate(events):
            event.update(id="entry-" + str(index), start=800, order=index)
        if mode == "tied":
            events[2]["order"] = events[1]["order"]
        if mode == "no-bank":
            events = events[2:]
        events.append({"id": "earlier", "type": "controlChange", "start": 799, "controller": 11, "value": 100})
        events.append({"id": "expression-later", "type": "controlChange", "start": 920, "controller": 11, "value": 77})
        track["clips"][0]["midiEvents"] = list(reversed(events))
        if mode == "two-buses":
            score["midi"]["buses"].append({"id": "pads", "name": "Pads"})
            score["tracks"].append({"id": "pad", "name": "Pad", "trackType": "melodic",
                                    "midi": {"busId": "pads", "mode": "singleChannel", "channel": 3},
                                    "clips": [{"id": "pad-clip", "start": 800, "duration": 240, "notes": [],
                                               "midiEvents": [{"id": "pad-volume", "type": "controlChange", "start": 0,
                                                               "controller": 7, "value": 90}]}]})
            production["channels"].append(dict(production["channels"][0], id="pad-channel", trackId="pad", sends=[]))
        core = json.dumps(score).encode()
        manifest["score"]["sha256"] = production["score"]["sha256"] = hashlib.sha256(core).hexdigest()
        session = json.dumps(production).encode()
        manifest["documents"][0]["sha256"] = hashlib.sha256(session).hexdigest()
        updates = {"score.ostf": core, "production.json": session, "manifest.json": json.dumps(manifest).encode()}
        for item in archive.infolist():
            rebuilt.writestr(item, updates.get(item.filename, archive.read(item)))


def main():
    limits = OstfpLimits(max_archive_bytes=4 << 20, max_members=64, max_expanded_bytes=8 << 20)
    check_audio_edits(limits)
    check_score_ranges()
    with TemporaryDirectory() as directory:
        for suffix, inspect in (("", inspect_ostfp), (".candidate", inspect_native_ostfp_candidate)):
            source = root / f"tests/fixtures/sdk/audio-comps{suffix}.ostfp"
            for mode in ("ordered", "tied", "missing", "no-bank", "two-buses"):
                path = Path(directory) / f"{mode}{suffix}.ostfp"
                make_package(source, path, mode)
                package = inspect(path.read_bytes(), limits)
                point = package.inspect_visit_playback("linear", "second", 0, 100000)
                entry = visit_entry_midi(point.fixed_events, point.playback.source_tick, point.visit_tick)
                assert entry["sourceEntryTick"] == 800 and entry["priorEvents"] == 1
                if mode == "two-buses":
                    buses = {bus["bus"]: bus for bus in entry["buses"]}
                    assert set(buses) == {"keys", "pads"} and all(bus["ready"] for bus in buses.values())
                    assert [row["value"] for row in buses["pads"]["messages"]] == [90]
                    assert len(buses["keys"]["messages"]) == 5
                    continue
                bus, = entry["buses"]
                assert bus["ready"] == (mode in ("ordered", "no-bank"))
                if mode == "ordered":
                    assert [row["value"] for row in bus["messages"]] == [2, 7, 19, 5, 12345]
                    program = bus["messages"][2]
                    assert (program["bank"], program["msb"], program["lsb"]) == ("explicit", 2, 7)
                    assert next(row["value"] for row in bus["state"] if row["controller"] == 0) == 5
                    subprocess.run([sys.argv[1], "--sdk-entry-midi", str(path), sys.executable], check=True)
                if mode == "no-bank":
                    assert bus["messages"][0]["bank"] == "missing-bank"
                later = package.inspect_visit_playback("linear", "second", 120, 100000)
                later_entry = visit_entry_midi(later.fixed_events, later.playback.source_tick, later.visit_tick)
                assert later_entry["visitEntryTick"] == 0 and not later_entry["buses"][0]["ready"]
    print("Verified fixed and candidate visit entry setup, routing, order, bank selection and MIDI export.")


if __name__ == "__main__":
    main()
