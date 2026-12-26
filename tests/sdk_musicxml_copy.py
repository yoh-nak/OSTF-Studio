"""Verify Studio MusicXML playback copies through the production native and SDK worker boundaries."""
from hashlib import sha256
from io import BytesIO
import json
from pathlib import Path
import subprocess
import sys
from tempfile import TemporaryDirectory
from wave import open as wave_open
from zipfile import ZipFile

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
        return result.stdout


def recording_package(base, result, mode):
    # The SDK example uses these native frame bounds to exercise repeated and exhausted source windows.
    pcm = BytesIO()
    with wave_open(pcm, "wb") as audio:
        audio.setparams((1, 2, 8000, 12000, "NONE", "not compressed"))
        audio.writeframes(b"\x01\x00" * 12000)
    wave = pcm.getvalue()
    digest = sha256(wave).hexdigest()
    with ZipFile(base) as package:
        members = {name: package.read(name) for name in package.namelist()}
    manifest = json.loads(members["manifest.json"])
    production_path, wave_path = "production.json", "audio/source.wav"
    defaults = dict(audioChannels=1, gainDb=0, pan=0, mute=False, solo=False, soloSafe=False, deviceIds=[])
    production = {"profile": "OSTF-Production-Session", "profileVersion": "0.8.0",
                  "score": {"formatVersion": "6.0.0", "sha256": manifest["score"]["sha256"]},
                  "channels": [{**defaults, "id": "recording", "kind": "audioTrack", "outputChannelId": "master"},
                               {**defaults, "id": "master", "kind": "master"}],
                  "assets": [{"id": "recorded-audio", "purpose": "audioSource", "uri": wave_path,
                              "sha256": digest, "mediaType": "audio/wav", "sampleRateHz": 8000,
                              "frameCount": 12000, "audioChannels": 1}],
                  "audioRegions": [{"id": "recorded-phrase", "channelId": "recording", "sourceAssetId": "recorded-audio",
                                    "startTick": 720, "durationTicks": 960, "playbackMode": mode,
                                    "sourceStartFrame": 2000, "sourceFrameCount": 7000, "gainDb": 0, "mute": False}]}
    document = json.dumps(production).encode()
    manifest["documents"] = [{"id": "routing", "role": "productionSession", "path": production_path,
                              "family": "OSTF-Production-Session", "version": "0.8.0",
                              "sha256": sha256(document).hexdigest(), "required": True}]
    manifest["assets"] = [{"id": "wave", "path": wave_path, "purpose": "audioSource", "sha256": digest,
                           "sizeBytes": len(wave), "mediaType": "audio/wav"}]
    manifest["bindings"] = [{"assetId": "wave", "documentPath": production_path,
                             "resourceKind": "productionAsset", "resourceId": "recorded-audio"}]
    members.update({"manifest.json": json.dumps(manifest).encode(), production_path: document, wave_path: wave})
    with ZipFile(result, "w") as package:
        for name, content in members.items():
            package.writestr(name, content)
    return wave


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

    recorded = folder / "recorded.ostfp"
    wave = recording_package(archive, recorded, "native")
    review = copy(recorded, packaged_copy, xml, mapping)
    assert b"recorded-phrase" in review and sha256(wave).hexdigest().encode() in review
    assert b"2000 - 9000" in review and b"720 - 1680" in review
    with ZipFile(packaged_copy) as saved:
        assert saved.read("audio/source.wav") == wave
        revised = json.loads(saved.read("production.json"))
        with ZipFile(recorded) as before:
            original = json.loads(before.read("production.json"))
        assert revised["score"]["sha256"] != original["score"]["sha256"]
        revised["score"] = original["score"]
        assert revised == original
    recording_package(archive, recorded, "fit")
    copy(recorded, packaged_copy, xml, mapping, refusal="unmuted native audio")
    reuse, reused = folder / "fit-reuse.ostfp", folder / "fit-copy.ostfp"
    recording_package(packaged_copy, reuse, "fit")
    no_op = copy(reuse, reused, xml, mapping)
    assert b"recorded-phrase" not in no_op and reused.read_bytes() == reuse.read_bytes()

    bad_map = folder / "bad.json"
    wrong = json.loads(mapping.read_bytes())
    wrong["measures"][0]["coreSectionId"] = "missing"
    bad_map.write_text(json.dumps(wrong), encoding="utf-8")
    copy(score, out, xml, bad_map, refusal="measure")

print("MusicXML opening tempo and repeat copies reopened. Original and rejected destinations were preserved.")
