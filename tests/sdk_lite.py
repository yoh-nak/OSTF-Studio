"""Check the Studio SDK bridge against the public strict Lite conversion vectors."""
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


def run(source, destination, expected, *findings, omit_id=False, expected_core=None):
    original = source.read_bytes()
    previous = destination.read_bytes()
    command = [sys.argv[1], "--sdk-lite", source, sys.executable, destination]
    if omit_id:
        command.append("--omit-project-id")
    result = subprocess.run(command, capture_output=True, timeout=130)
    assert result.returncode == expected, (result.returncode, result.stdout, result.stderr)
    for finding in findings:
        assert finding.encode() in result.stdout, (finding, result.stdout)
    assert source.read_bytes() == original
    if expected == 0:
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
print("Verified strict Lite import and export, package wrapper consent data, refusal paths and source preservation.")
