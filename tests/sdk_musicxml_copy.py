"""Verify Studio MusicXML playback copies through the production native and SDK worker boundaries."""
import json
from pathlib import Path
import subprocess
import sys
from tempfile import TemporaryDirectory

root = Path(__file__).resolve().parents[1]
fixtures = root / "tests/fixtures/sdk/musicxml"
sys.path.insert(0, str(root / "third_party/ostf-sdk/writer-sdk.zip"))
from ostf_sdk import OstfpLimits, open_project, package_score

host = Path(sys.argv[1]).resolve()
limits = OstfpLimits(max_archive_bytes=64 << 20, max_members=1024, max_expanded_bytes=128 << 20)


def copy(source, dest, xml, mapping=None, *, refusal=None):
    inputs = [source, xml] + ([mapping] if mapping else [])
    original = {item: item.read_bytes() for item in inputs}
    previous = dest.read_bytes() if dest.exists() else None
    call = [host, "--sdk-musicxml-copy", source, sys.executable, dest, xml] + ([mapping] if mapping else [])
    result = subprocess.run(call, capture_output=True, timeout=130)
    assert all(item.read_bytes() == data for item, data in original.items())
    if refusal is not None:
        assert result.returncode and refusal.encode() in result.stderr, result.stderr
        assert (dest.read_bytes() if dest.exists() else None) == previous
    else:
        assert result.returncode == 0, result.stderr
        assert result.stdout


with TemporaryDirectory() as temp:
    folder = Path(temp)
    score = folder / "tempo.ostf"
    xml = folder / "opening.musicxml"
    out = folder / "copy.ostf"
    original = json.loads((fixtures / "tempo-placement.ostf").read_bytes())
    original["timeline"]["tempoChanges"] = [{"at": 480, "bpm": 108.125}]
    original["notation"]["marks"] = []
    score.write_text(json.dumps(original), encoding="utf-8")
    template = (fixtures / "two-endings.musicxml").read_bytes()
    xml.write_bytes(template)
    copy(score, out, xml)
    migrated = json.loads(out.read_bytes())
    assert migrated["timeline"]["tempoChanges"] == [{"at": 0, "bpm": 135}, {"at": 480, "bpm": 108.125}]
    assert migrated["notation"]["marks"][0]["anchor"]["measureId"] == "opening-measure"
    assert migrated["tracks"] == original["tracks"]
    copy(score, score, xml, refusal="different file")
    xml.write_bytes(template.replace(b"</metronome>", b"</metronome><words>Allegro</words>", 1))
    copy(score, out, xml, refusal="omissions")
    copy(fixtures / "tempo-placement.ostf", out, fixtures / "two-endings.musicxml", refusal="tempo")

    score = fixtures / "repeat-target.ostf"
    xml = fixtures / "repeat-order.musicxml"
    mapping = fixtures / "repeat-measure-map.json"
    copy(score, out, xml, mapping)
    plan = json.loads(out.read_bytes())["performancePlans"][-1]
    assert len(plan["visits"]) == 8
    assert len({visit["sourceRange"]["start"] for visit in plan["visits"]}) == 7
    archive, packaged_copy = folder / "repeat.ostfp", folder / "copy.ostfp"
    archive.write_bytes(package_score(score.read_bytes(), limits, "musicxml-test", "Repeat").original.copy_bytes())
    copy(archive, packaged_copy, xml, mapping)
    reopened = open_project(packaged_copy.read_bytes(), limits)
    assert json.loads(reopened.score.original.copy_bytes())["performancePlans"][-1] == plan
    copy(archive, packaged_copy, xml, refusal="SDK.UNSUPPORTED_FORMAT")

    bad_map = folder / "bad.json"
    wrong = json.loads(mapping.read_bytes())
    wrong["measures"][0]["coreSectionId"] = "missing"
    bad_map.write_text(json.dumps(wrong), encoding="utf-8")
    copy(score, out, xml, bad_map, refusal="measure")

print("MusicXML opening tempo and repeat copies reopened. Original and rejected destinations were preserved.")
