"""Run the Studio copy editor with real VST3 proposals and reopen baseline and candidate files."""
import copy
from io import BytesIO
import json
from pathlib import Path
import subprocess
import sys
from tempfile import TemporaryDirectory
from zipfile import ZipFile

root = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(root / "third_party/ostf-sdk/writer-sdk.zip"))
from ostf_sdk import (OstfpLimits, identify_bytes, inspect_core, inspect_native_core_candidate,
                      inspect_native_ostfp_candidate, inspect_ostfp, migrate_draft_ostfp_to_candidate,
                      migrate_ostfp_to_native_draft)


def project(score, template=None):
    fixtures = root / "tests/fixtures/sdk"
    with ZipFile(BytesIO(template) if template is not None else fixtures / "direct-clips.ostfp") as source:
        manifest = json.loads(source.read("manifest.json"))
        manifest["score"]["sha256"] = identify_bytes(score, len(score)).sha256
        out = BytesIO()
        with ZipFile(out, "w") as archive:
            replaced = {"manifest.json": json.dumps(manifest).encode(), "score.ostf": score}
            for entry in source.infolist():
                data = replaced[entry.filename] if entry.filename in replaced else source.read(entry)
                archive.writestr(entry, data)
    return out.getvalue()


def verify_score(before, after, comp):
    expected = copy.deepcopy(before)
    clips = expected["tracks"][0]["clips"]
    if comp:
        for clip, note_id, velocity in (("source1", "n1", 72), ("outB", "n6", 103)):
            owner = next(c for c in clips if c["id"] == clip)
            next(n for n in owner["notes"] if n["id"] == note_id)["velocity"] = velocity
    else:
        original = clips[0]["notes"][0]
        strokes = after["tracks"][0]["clips"][0]["notes"][:4]
        assert strokes[0]["id"] == original["id"] and len({s["id"] for s in strokes}) == 4
        assert all(s["pitch"] == original["pitch"] and 1 <= s["velocity"] <= 127 for s in strokes)
        assert all(s["duration"] > 0 for s in strokes)
        assert all(a["start"] + a["duration"] <= b["start"] for a, b in zip(strokes, strokes[1:]))
        assert original["start"] <= strokes[0]["start"]
        assert strokes[-1]["start"] + strokes[-1]["duration"] <= original["start"] + original["duration"]
        clips[0]["notes"][:1] = strokes
        scales = after["harmony"]["scales"]
        assert scales and all(clips[0]["start"] <= s["start"] and s["duration"] > 0
                              and s["start"] + s["duration"] <= clips[0]["start"] + clips[0]["duration"] for s in scales)
        expected["harmony"]["scales"] = scales
    assert after == expected


def verify_range(before, after, comp):
    expected = copy.deepcopy(before)
    values = {"n6": 103, "n7": 83} if comp else {
        "lite.note.1.1": 85, "lite.note.1.2": 89, "lite.note.1.3": 69,
        "lite.note.2.1": 1, "lite.note.2.2": 1, "range-pickup": 58,
    }
    for clip in expected["tracks"][0]["clips"]:
        for note in clip["notes"]:
            if note["id"] in values:
                note["velocity"] = values.pop(note["id"])
    assert not values and after == expected


def main():
    studio, bundles = map(Path, sys.argv[1:])
    limits = OstfpLimits(max_archive_bytes=2000000, max_members=32, max_expanded_bytes=2000000)
    with TemporaryDirectory() as temp:
        work = Path(temp)
        for comp in (False, True):
            sample = "ostf52/03-midi-take-comp.ostf" if comp else "sdk/02-expanded-song.ostf"
            score = json.loads((root / "tests/fixtures" / sample).read_bytes())
            score["version"] = "5.4.0"
            if comp:
                lyric_score = json.loads((root / "tests/fixtures/sdk/02-expanded-song.ostf").read_bytes())
                score["lyrics"] = lyric_score["lyrics"]
                score["song"]["primaryLyricDocumentId"] = lyric_score["song"]["primaryLyricDocumentId"]
            else:
                score["lyrics"] = {k: [] for k in score["lyrics"]}
                del score["song"]["primaryLyricDocumentId"]
                # The second clip's pickup belongs to the preceding section.
                score["tracks"][0]["clips"][1]["notes"].insert(0, {
                    "id": "range-pickup", "start": -240, "duration": 240, "pitch": 65, "velocity": 50,
                })
            baseline = project(json.dumps(score, ensure_ascii=False).encode())
            draft = migrate_ostfp_to_native_draft(baseline, limits)
            candidate = migrate_draft_ostfp_to_candidate(draft.output.copy_bytes(), limits).output.copy_bytes()
            for packed, read_project, read_score in ((baseline, inspect_ostfp, inspect_core),
                                                     (candidate, inspect_native_ostfp_candidate, inspect_native_core_candidate)):
                before = read_project(packed, limits).score.original.copy_bytes()
                for ext in ("ostf", "ostfp"):
                    source, output = work / ("source." + ext), work / ("edited." + ext)
                    data = before if ext == "ostf" else packed
                    source.write_bytes(data)
                    if comp and ext == "ostf":
                        subprocess.run([studio, "--sdk-timeline-smoke", source], check=True, timeout=90)
                    for command, check in (("--sdk-copy-tools-smoke", verify_score), ("--sdk-range-copy-smoke", verify_range)):
                        subprocess.run([studio, command, source, bundles, sys.executable, output],
                                       check=True, timeout=90)
                        saved = output.read_bytes()
                        if ext == "ostfp":
                            with ZipFile(BytesIO(packed)) as a, ZipFile(BytesIO(saved)) as b:
                                for name in a.namelist():
                                    if name not in ("manifest.json", "score.ostf"):
                                        assert a.read(name) == b.read(name)
                            saved = read_project(saved, limits).score.original.copy_bytes()
                        check(json.loads(before), json.loads(read_score(saved, len(saved)).original.copy_bytes()), comp)
                        assert source.read_bytes() == data
                        print(f"{command} / {score['song']['title']} / {json.loads(before)['version']} / {ext}: passed", flush=True)
                    if comp:
                        broken = json.loads(before)
                        broken["lyrics"]["phrases"].append({"id": "bad-lyric", "documentId": "missing-document", "text": "ah"})
                        broken = json.dumps(broken).encode()
                        source.write_bytes(broken if ext == "ostf" else project(broken, packed))
                        untouched = output.read_bytes()
                        refused = subprocess.run([studio, "--sdk-copy-tools-smoke", source, bundles, sys.executable, output],
                                                 capture_output=True, timeout=90)
                        # The native inspector now rejects the unresolved lyric before an edit is staged.
                        assert refused.returncode == 6 and b"SDK.UNRESOLVED_RESOURCE" in refused.stderr, refused.stderr
                        assert output.read_bytes() == untouched
        # Either refusal must leave a pre-existing destination intact.
        output = work / "protected.ostf"
        output.write_bytes(b"existing destination")
        rich_score = root / "tests/fixtures/sdk/02-expanded-song.ostf"
        shared = json.loads((root / "tests/fixtures/ostf52/03-midi-take-comp.ostf").read_bytes())
        shared["version"] = "5.4.0"
        shared["takeGroups"][0]["takes"][1]["clipIds"].append("source1")
        shared_score = work / "shared-source.ostf"
        shared_score.write_text(json.dumps(shared), encoding="utf-8")
        for source, diagnostic in ((rich_score, b"SDK.UNSUPPORTED_FORMAT"), (shared_score, b"more than one take")):
            refused = subprocess.run([studio, "--sdk-copy-tools-smoke", source, bundles, sys.executable, output],
                                     capture_output=True, timeout=90)
            assert refused.returncode == 4 and diagnostic in refused.stderr, refused.stderr
            assert output.read_bytes() == b"existing destination"


if __name__ == "__main__":
    main()
