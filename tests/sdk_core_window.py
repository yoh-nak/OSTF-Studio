"""Check the SDK's Core 6 selection vectors and the reader used by the Studio dialog."""
import json
from pathlib import Path
import subprocess
import sys
from tempfile import TemporaryDirectory

root = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(root / "third_party/ostf-sdk/writer-sdk.zip"))
from ostf_sdk import OstfpLimits, SdkError, package_score, read_core_note_window

fixture = json.loads((root / "tests/fixtures/sdk/core-note-window.json").read_bytes())
example = (root / "examples/score-interchange/two-takes-one-chorus.ostf").read_bytes()
native_cases = {"both tracks", "pickup before clip", "active comp", "inactive output", "switch comp", "null selection",
                "missing track", "wrong owner", "5.4 input", "clip choices"}
report_fields = ("trackId", "clipId", "id", "startTick", "endTick", "pitch", "soundSlotId", "velocity", "probability")


def native_query(path, window, scope, expected, error=None):
    before = path.read_bytes()
    result = subprocess.run([sys.argv[1], "--sdk-core-notes", path, sys.executable, *map(str, window), *scope],
                            capture_output=True, timeout=130)
    assert path.read_bytes() == before
    if error:
        assert result.returncode != 0 and error.encode() in result.stderr, result.stderr
    else:
        assert result.returncode == 0, result.stderr
        report = json.loads(result.stdout)
        assert report["count"] == len(expected)
        assert [[row[k] for k in report_fields] for row in report["notes"]] == expected


with TemporaryDirectory() as folder:
    score = Path(folder) / "song.ostf"
    for case in fixture["cases"]:
        data = json.loads(example)
        for path, value in case.get("patch", {}).items():
            *steps, key = path.split("/")
            owner = data
            for step in steps:
                owner = owner[int(step) if isinstance(owner, list) else step]
            owner[key] = value
        source = json.dumps(data).encode()
        window, scope = case["window"], case.get("scope", [])
        expected = [fixture["rows"][i] for i in case.get("rows", [])]
        try:
            notes = read_core_note_window(source, *window, case.get("bytes", len(source)), case.get("checks", 2000), *scope)
        except SdkError as exc:
            assert exc.diagnostic.code == case.get("error"), (case["name"], exc)
        else:
            assert "error" not in case and [[n.track_id, n.clip_id, n.id, n.start_tick, n.end_tick, n.pitch,
                                             n.sound_slot_id, n.velocity, n.probability] for n in notes] == expected
        if case["name"] in native_cases:
            score.write_bytes(source)
            native_query(score, window, scope, expected, case.get("error"))

    package = Path(folder) / "song.ostfp"
    package.write_bytes(package_score(example, OstfpLimits(64 << 20, 1024, 128 << 20),
                                      "window-test", "Two takes").original.copy_bytes())
    native_query(package, [360, 600], ["rhythm", "fill"], fixture["rows"][1:3])
print(f"Verified {len(fixture['cases'])} Core note-window cases and Studio score/project selection.")
