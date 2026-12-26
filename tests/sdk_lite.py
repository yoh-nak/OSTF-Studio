"""Check strict and explicitly lossy exports through the Studio SDK bridge."""
from base64 import urlsafe_b64encode
import hashlib
import json
import os
from pathlib import Path
import subprocess
import sys
from tempfile import TemporaryDirectory
from zipfile import ZipFile

root = Path(__file__).resolve().parents[1]
vectors = json.loads((root / "tests/fixtures/sdk/lite-collapse-cases.json").read_bytes())
sys.path.insert(0, str(root / "third_party/ostf-sdk/writer-sdk.zip"))
from ostf_sdk import expand_lite_bytes


def package(path, score, title):
    data = json.dumps(score, ensure_ascii=False).encode()
    wrapper = vectors["wrapper"]
    manifest = {"packageFormat": "OSTFP", "packageVersion": "1.4.0", "projectId": wrapper["projectId"],
                "title": title, "score": {"path": wrapper["scorePath"], "format": "OSTF", "version": "5.4.0",
                                         "sha256": hashlib.sha256(data).hexdigest()},
                "documents": [], "assets": [], "bindings": []}
    with ZipFile(path, "w") as archive:
        archive.writestr("mimetype", "application/vnd.ostf-project+zip")
        archive.writestr("manifest.json", json.dumps(manifest))
        archive.writestr(wrapper["scorePath"], data)


def run(source, destination, expected, *findings, omit_id=False, expected_core=None, omit_fields=()):
    original = source.read_bytes()
    previous = destination.read_bytes()
    command = [sys.argv[1], "--sdk-lite", source, sys.executable, destination]
    if omit_id:
        command.append("--omit-project-id")
    command.extend("--omit-song=" + key for key in omit_fields)
    result = subprocess.run(command, capture_output=True, timeout=130)
    assert result.returncode == expected, (result.returncode, result.stdout, result.stderr)
    for finding in findings:
        assert finding.encode() in result.stdout, (finding, result.stdout)
    assert source.read_bytes() == original
    if expected == 0:
        if omit_fields:
            with ZipFile(destination) as archive:
                assert sorted(archive.namelist()) == ["conversion-report.json", "score.ostfl.json"]
                data = archive.read("score.ostfl.json")
                report = json.loads(archive.read("conversion-report.json"))
            assert report["format"] == "OSTF-Lite-Conversion-Report" and report["version"] == "1.0.0"
            assert report["status"] == "completed" and report["policy"] == "allow-loss"
            assert report["direction"] == "collapse" and report["basis"] == "implementation-report"
            source_uri = "ni:///sha-256;" + urlsafe_b64encode(hashlib.sha256(original).digest()).decode().rstrip("=")
            for entry, artifact, uri in [(report["source"], original, source_uri), (report["output"], data, "score.ostfl.json")]:
                assert (entry["uri"], entry["byteLength"], entry["sha256"]) == (uri, len(artifact), hashlib.sha256(artifact).hexdigest())
            assert [loss["pointer"] for loss in report["losses"]] == ["/song/" + key for key in omit_fields]
            assert all(loss["severity"] == "information-loss" and loss["documentPath"] == source_uri for loss in report["losses"])
            assert "Private session notes" not in json.dumps(report) and str(source.parent) not in str(report)
            expected_core = json.loads(original)
            for key in omit_fields:
                del expected_core["song"][key]
        else:
            data = destination.read_bytes()
        if expected_core is None:
            assert json.loads(data) == vectors["canonicalLite"]
            expected_core = vectors["core"]
        assert expand_lite_bytes(data, len(data), 100000).core == expected_core
    else:
        assert destination.read_bytes() == previous


with TemporaryDirectory() as directory:
    folder = Path(directory)
    score, project = folder / "song.ostf", folder / "song.ostfp"
    lite, dest = folder / "input.ostfl.json", folder / "copy.ostfl.json"
    dest.write_bytes(b"previous output")
    core = vectors["core"]
    lite.write_text(json.dumps(vectors["canonicalLite"], ensure_ascii=False), encoding="utf-8")
    score.write_text(json.dumps(core), encoding="utf-8")
    package(project, core, core["song"]["title"])
    run(lite, dest, 0)
    run(score, dest, 0, "org.ostf.sdk.python", "lite.collapse")
    run(project, dest, 3, "identity-change", "manifest.json   /projectId")
    run(project, dest, 0, vectors["wrapper"]["projectId"], omit_id=True)
    run(root / "tests/fixtures/sdk/audio-comps.ostfp", dest, 3, "unsupported-companion   production.json", omit_id=True)
    metadata = vectors["metadataProjection"]
    bundle = folder / "share.zip"
    bundle.write_bytes(b"keep")
    with_metadata = {**core, "song": {**core["song"], **{k: metadata[k] for k in metadata["omit"]}}}
    score.write_text(json.dumps(with_metadata, ensure_ascii=False), encoding="utf-8")
    run(score, dest, 3, *metadata["expectedPointers"])
    run(score, bundle, 3, "/song/languages", omit_fields=["subtitle"])
    run(score, bundle, 0, *metadata["expectedPointers"], omit_fields=metadata["omit"])
    run(score, dest, 1, omit_fields=metadata["omit"])
    run(score, bundle, 1, omit_fields=["description"])
    run(score, bundle, 1, omit_fields=["subtitle", "subtitle"])
    run(score, bundle, 1, omit_fields=["title"])
    package(project, with_metadata, core["song"]["title"])
    run(project, bundle, 1, omit_id=True, omit_fields=metadata["omit"])
    with_metadata["song"]["description"] = "Private session notes"
    score.write_text(json.dumps({**core, "song": {**core["song"], "description": "Private session notes"}}), encoding="utf-8")
    run(score, bundle, 0, "/song/description", omit_fields=["description"])
    score.write_text(json.dumps(with_metadata), encoding="utf-8")
    fields = ["languages", "description", "subtitle"]
    run(score, bundle, 0, omit_fields=fields)
    alias_zip = folder / "source.zip"
    os.link(score, alias_zip)
    run(score, alias_zip, 1, omit_fields=fields)
    score.write_text(json.dumps({**with_metadata, "tracks": core["tracks"] + [vectors["additionalTrack"]]}), encoding="utf-8")
    run(score, bundle, 3, "/tracks", omit_fields=fields)
    edited_note = json.loads(json.dumps(with_metadata))
    edited_note["tracks"][0]["clips"][0]["notes"][0]["id"] = "keep.this.identity"
    score.write_text(json.dumps(edited_note), encoding="utf-8")
    run(score, bundle, 3, "/tracks/0/clips/0/notes/0/id", omit_fields=fields)
    score.write_text(json.dumps(core), encoding="utf-8")
    run(lite, lite, 1)
    alias = folder / "linked.ostfl.json"
    os.link(lite, alias)
    run(lite, alias, 1)
    wrong = folder / "copy.json"
    wrong.write_bytes(b"keep")
    run(score, wrong, 1)
    written = json.loads(json.dumps(core))
    written["notation"] = vectors["writtenPerformance"]["notation"]
    written["tracks"][0]["clips"][0]["midiEvents"] = vectors["writtenPerformance"]["midiEvents"]
    score.write_text(json.dumps(written), encoding="utf-8")
    run(score, dest, 3, "notation-data", "/notation", "midi-expression", "/tracks/0/clips/0/midiEvents")
    package(project, written, "Package title")
    run(project, dest, 3, "manifest.json   /title", vectors["wrapper"]["scorePath"] + "   /notation", "midi-expression")
    score.write_text(json.dumps({**core, "tracks": core["tracks"] + [vectors["additionalTrack"]]}), encoding="utf-8")
    run(score, dest, 3, "multiple-tracks", "/tracks", "org.ostf.sdk.python", "lite.collapse")
    score.write_text(json.dumps({**core, "song": {**core["song"], "primaryLyricDocumentId": "lite.lyrics"},
                                 "lyrics": vectors["parallelLyrics"]}), encoding="utf-8")
    run(score, dest, 3, "lyrics-structure")
    score.write_text(json.dumps({**core, "version": "6.0.0"}), encoding="utf-8")
    run(score, dest, 1)
    lite.write_bytes(b'{"format":"OSTF-Lite","format":"OSTF-Lite","version":"1.0.0","title":"Invalid"}')
    run(lite, dest, 1)
    for pattern in vectors["barPatterns"]:
        bars = pattern["bars"]
        song = {"format": "OSTF-Lite", "version": "1.0.0", "title": "Cadence",
                "sections": [{"name": "A", "bars": len(bars), "chords": bars}]}
        raw = json.dumps(song).encode()
        lite.write_bytes(raw)
        run(lite, dest, 0, expected_core=expand_lite_bytes(raw, len(raw), 100000).core)
        section = json.loads(dest.read_bytes())["sections"][0]
        assert section.get("chords") == pattern["canonical"]
print("Verified Lite import, strict export, explicit metadata projection, paired report identities and refusal paths.")
