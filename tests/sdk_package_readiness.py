"""Verify readiness through Studio's native reader and pinned SDK worker."""
import hashlib
import json
from pathlib import Path
import subprocess
import sys
import tempfile
from zipfile import ZipFile


def with_external_assets(source, target, policies):
    with ZipFile(source) as original, ZipFile(target, "w") as result:
        for member in original.infolist():
            data = original.read(member)
            if member.filename == "manifest.json":
                manifest = json.loads(data)
                manifest["externalAssets"] = [
                    {"id": f"asset-{index}", "purpose": "pluginPreset",
                     "uri": f"https://example.invalid/{index}.preset",
                     "authorizationRequired": True, "onMissing": policy, "sha256": f"{index + 1:064x}"}
                    for index, policy in enumerate(policies)
                ]
                data = json.dumps(manifest, ensure_ascii=False).encode("utf-8")
            result.writestr(member, data)


def check(executable, source, expected):
    before = source.read_bytes()
    response = subprocess.run([executable, "--sdk-performance", str(source), sys.executable, "package-readiness"],
                              check=True, capture_output=True, encoding="utf-8")
    report = json.loads(response.stdout)
    assert {key: item["status"] for key, item in report["operations"].items()} == expected, report
    assert report["originalIdentity"] == {"byteLength": len(before), "sha256": hashlib.sha256(before).hexdigest()}
    assert source.read_bytes() == before
    assert report["findingCount"] == len(report["findings"])
    assert "Preserve original bytes  /  Ready" in report["summary"]
    return report


def main():
    executable = sys.argv[1]
    fixtures = Path(__file__).resolve().parent / "fixtures" / "sdk"
    source = fixtures / "prepared-route.candidate.ostfp"
    ready = {"read": "ready", "preserve": "ready", "edit": "requires-check", "preview": "blocked",
             "offlineRender": "requires-check", "realTime": "requires-check"}
    report = check(executable, source, ready)
    assert report["operations"]["preview"]["reason"] == "no-bound-retained-audio-candidate"
    with tempfile.TemporaryDirectory() as folder:
        candidate = Path(folder) / "external.ostfp"
        blocked = {key: "blocked" for key in ready}
        blocked["preserve"] = "ready"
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
        with_external_assets(audio_source, candidate, ["warn"])
        report = check(executable, candidate, ready)
        assert any(item["code"] == "unresolved-external-asset" and item["targetId"] == "asset-0"
                   for item in report["findings"]), report

    baseline = subprocess.run([executable, "--sdk-performance", str(fixtures / "03-musical-expression.ostfp"),
                               sys.executable, "package-readiness"], capture_output=True, encoding="utf-8")
    assert baseline.returncode != 0 and "SDK.UNSUPPORTED_FORMAT" in baseline.stderr, baseline


if __name__ == "__main__":
    main()
