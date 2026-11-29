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
from ostf_sdk import OstfpLimits, inspect_native_ostfp_candidate, inspect_ostfp
from sdk_writer import visit_entry_midi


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
