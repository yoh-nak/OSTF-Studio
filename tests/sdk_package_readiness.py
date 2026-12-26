"""Verify readiness through Studio's native reader and pinned SDK worker."""
import hashlib
import json
from pathlib import Path
import subprocess
import sys
import tempfile
from zipfile import ZipFile


def rewrite_manifest(source, target, update):
    with ZipFile(source) as original, ZipFile(target, "w") as result:
        for member in original.infolist():
            data = original.read(member)
            if member.filename == "manifest.json":
                manifest = json.loads(data)
                update(manifest)
                data = json.dumps(manifest, ensure_ascii=False).encode("utf-8")
            result.writestr(member, data)


def with_external_assets(source, target, policies):
    assets = [
        {"id": f"asset-{index}", "purpose": "pluginPreset", "uri": f"https://example.invalid/{index}.preset",
         "authorizationRequired": True, "onMissing": policy,
         "sha256": hashlib.sha256(f"preset-{index}".encode()).hexdigest()}
        for index, policy in enumerate(policies)
    ]
    rewrite_manifest(source, target, lambda manifest: manifest.update(externalAssets=assets))


def check(executable, source, expected, *supplied):
    before = source.read_bytes()
    response = subprocess.run([executable, "--sdk-performance", str(source), sys.executable, "package-readiness", *supplied],
                              check=True, capture_output=True, encoding="utf-8")
    report = json.loads(response.stdout)
    assert {key: item["status"] for key, item in report["operations"].items()} == expected, report
    assert report["originalIdentity"] == {"byteLength": len(before), "sha256": hashlib.sha256(before).hexdigest()}
    assert source.read_bytes() == before
    assert report["findingCount"] == len(report["findings"])
    assert "Preserve original bytes  /  Ready" in report["summary"]
    if expected["readScore"] == "ready":
        with ZipFile(source) as archive:
            overview = report["scoreOverview"]
            score_bytes = archive.read(overview["memberPath"])
        assert overview["identity"] == {
            "byteLength": len(score_bytes), "sha256": hashlib.sha256(score_bytes).hexdigest()
        }
        assert "Read score overview  /  Ready" in report["summary"]
    return report


def main():
    executable = sys.argv[1]
    fixtures = Path(__file__).resolve().parent / "fixtures" / "sdk"
    source = fixtures / "prepared-route.candidate.ostfp"
    ready = {"read": "ready", "readScore": "ready", "preserve": "ready", "edit": "requires-check", "preview": "blocked",
             "offlineRender": "requires-check", "realTime": "requires-check"}
    report = check(executable, source, ready)
    assert report["operations"]["preview"]["reason"] == "no-bound-retained-audio-candidate"
    assert report["retainedAudioCount"] == 0
    with tempfile.TemporaryDirectory() as folder:
        candidate = Path(folder) / "external.ostfp"
        blocked = {key: "blocked" for key in ready}
        blocked["preserve"] = "ready"
        blocked["readScore"] = "ready"
        with_external_assets(source, candidate, ["warn"])
        report = check(executable, candidate, blocked)
        assert any(item["code"] == "SDK.STALE_ARTIFACT" for item in report["findings"]), report
        audio_source = fixtures / "audio-comps.candidate.ostfp"
        with_external_assets(audio_source, candidate, ["fail", "fail"])
        report = check(executable, candidate, blocked)
        unresolved = [item for item in report["findings"] if item["code"] == "SDK.UNRESOLVED_RESOURCE"]
        assert [(item["targetId"], item["memberPath"], item["pointer"]) for item in unresolved] == [
            ("asset-0", "manifest.json", "/externalAssets/0"), ("asset-1", "manifest.json", "/externalAssets/1")
        ], report
        assert "Read with SDK  /  Blocked" in report["summary"]
        first, second = Path(folder) / "first.preset", Path(folder) / "second.preset"
        first.write_bytes(b"preset-0")
        second.write_bytes(b"preset-1")
        report = check(executable, candidate, blocked, "asset-0", str(first))
        assert [row["targetId"] for row in report["findings"] if row["code"] == "SDK.UNRESOLVED_RESOURCE"] == ["asset-1"]
        report = check(executable, candidate, ready, "asset-1", str(second), "asset-0", str(first))
        assert {row["id"] for row in report["verifiedExternalAssets"]} == {"asset-0", "asset-1"}, report
        assert "Verified external assets" in report["summary"]
        report = check(executable, candidate, blocked, "asset-0", str(second), "asset-1", str(first))
        assert {(row["code"], row["targetId"]) for row in report["findings"]} >= {
            ("SDK.STALE_ARTIFACT", "asset-0"), ("SDK.STALE_ARTIFACT", "asset-1")
        }, report
        assert first.read_bytes() == b"preset-0" and second.read_bytes() == b"preset-1"
        with_external_assets(audio_source, candidate, ["warn"])
        report = check(executable, candidate, ready)
        assert any(item["code"] == "unresolved-external-asset" and item["targetId"] == "asset-0"
                   for item in report["findings"]), report
        dsp_source = fixtures / "portable-dsp.candidate.ostfp"
        rewrite_manifest(dsp_source, candidate, lambda manifest: manifest["bindings"][1].update(resourceKind="coreResource"))
        report = check(executable, candidate, blocked)
        assert any(item["code"] == "SDK.INVALID_MANIFEST" and item["targetId"] == "two-tap-coefficients"
                   and item.get("manifestPointer", item.get("pointer")) == "/bindings/1"
                   for item in report["findings"]), report
        assert "manifest.json/bindings/1" in report["summary"]
        rewrite_manifest(dsp_source, candidate, lambda manifest: manifest["bindings"][1].update(assetId="absent-asset"))
        invalid = subprocess.run([executable, "--sdk-performance", str(candidate), sys.executable, "package-readiness"],
                                 capture_output=True, encoding="utf-8")
        assert invalid.returncode != 0 and "SDK.INVALID_MANIFEST" in invalid.stderr, invalid
        original = candidate.read_bytes()
        diagnosis = subprocess.run([executable, "--sdk-performance", str(candidate), sys.executable, "diagnose-rejected"],
                                   check=True, capture_output=True, encoding="utf-8")
        report = json.loads(diagnosis.stdout)
        assert report["operations"]["read"]["status"] == "blocked"
        assert report["operations"]["readScore"]["status"] == "ready"
        assert any(item["code"] == "SDK.INVALID_MANIFEST" and item["targetId"] == "two-tap-coefficients"
                   and item["pointer"] == "/bindings/1" for item in report["findings"]), report
        assert "manifest.json/bindings/1" in report["summary"]
        assert report["originalIdentity"]["sha256"] == hashlib.sha256(original).hexdigest()
        assert candidate.read_bytes() == original

    baseline = subprocess.run([executable, "--sdk-performance", str(fixtures / "03-musical-expression.ostfp"),
                               sys.executable, "package-readiness"], capture_output=True, encoding="utf-8")
    assert baseline.returncode != 0 and "SDK.UNSUPPORTED_FORMAT" in baseline.stderr, baseline

    retained = fixtures / "retained-preset-recovery.candidate.ostfp"
    preset = fixtures / "retained-preset-recovery.preset"
    before = preset.read_bytes()
    report = check(executable, retained, blocked)
    assert report["retainedAudioCount"] == 0
    assert report["retainedWaves"] == []
    assert report["tempoMeter"] is None
    report = check(executable, retained, dict(ready, preview="requires-check"), "required-preset", str(preset))
    assert report["tempoMeter"] == {
        "ppq": 480, "tempoCount": 2, "meterCount": 1,
        "tempos": [{"source_tick": 0, "bpm_numerator": "120", "bpm_denominator": "1"},
                   {"source_tick": 480, "bpm_numerator": "240", "bpm_denominator": "1"}],
        "meters": [{"source_tick": 0, "numerator": 2, "denominator": 4, "beat_groups": None}],
    }, report
    assert "Authored tempo and meter  /  PPQ 480" in report["summary"]
    assert "Source tick 480  /  240 BPM" in report["summary"]
    assert report["operations"]["preview"]["reason"] == "retained-audio-subjects-and-decoder-required"
    assert report["retainedAudioCount"] == 1
    assert report["retainedAudioCandidates"] == [{
        "id": "retained-alternative", "deviceId": "fx", "graphId": "portable-alternative",
        "assetId": "retained-audio", "assetStatus": "bound", "savedRegionIds": ["retained-region"],
        "relationship": "unassessed", "issues": [],
    }], report
    assert "Retained audio candidates   1" in report["summary"]
    assert "Saved playback regions  retained-region" in report["summary"]
    assert report["retainedWaves"] == ["retained-alternative"]
    assert len(report["nativeDevices"]) == 1
    device = report["nativeDevices"][0]
    assert (device["channelId"], device["deviceId"]) == ("source", "fx")
    original = retained.read_bytes()
    with tempfile.TemporaryDirectory() as folder:
        output = Path(folder) / "stored.wav"
        output.write_bytes(b"previous output")
        args = [executable, "--sdk-performance", str(retained), sys.executable,
                "save-reviewed-fallback", "retained-alternative"]
        rejected = subprocess.run([*args, str(output)], capture_output=True, encoding="utf-8")
        assert rejected.returncode != 0 and "SDK.UNRESOLVED_RESOURCE" in rejected.stderr, rejected
        incorrect = Path(folder) / "incorrect.preset"
        incorrect.write_bytes(b"wrong preset")
        rejected = subprocess.run([*args, str(output), "required-preset", str(incorrect)],
                                  capture_output=True, encoding="utf-8")
        assert rejected.returncode != 0 and "SDK.STALE_ARTIFACT" in rejected.stderr, rejected
        assert output.read_bytes() == b"previous output"
        alias = Path(folder) / "input.wav"
        alias.write_bytes(before)
        rejected = subprocess.run([*args, str(alias), "required-preset", str(alias)],
                                  capture_output=True, encoding="utf-8")
        assert rejected.returncode != 0 and alias.read_bytes() == before, rejected
        subprocess.run([*args, str(output), "required-preset", str(preset)], check=True, capture_output=True)
        with ZipFile(retained) as archive:
            assert output.read_bytes() == archive.read("assets/retained.wav")
        assessment = Path(folder) / "restore.json"
        command = [executable, "--sdk-performance", str(retained), sys.executable,
                   "assess-native-restore", str(assessment), "required-preset", str(preset)]
        renderer = device["savedRenderer"]
        for observation, status, reason in (
            (renderer, "requires-check", "apply-and-verify-native-state"),
            (None, "blocked", "renderer-unavailable"),
            (dict(renderer, pluginId="different"), "blocked", "renderer-mismatch"),
        ):
            assessment.write_text(json.dumps({"channelId": "source", "deviceId": "fx", "renderer": observation}),
                                  encoding="utf-8")
            result = subprocess.run(command, check=True, capture_output=True, encoding="utf-8")
            verdict = json.loads(result.stdout)
            assert (verdict["status"], verdict["reason"]) == (status, reason), verdict
            assert verdict["archiveIdentity"]["sha256"] == hashlib.sha256(original).hexdigest()
            assert verdict["savedState"]["assetId"], verdict
    assert retained.read_bytes() == original
    assert preset.read_bytes() == before


if __name__ == "__main__":
    main()
