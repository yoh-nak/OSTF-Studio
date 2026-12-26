"""Check the SDK's Core 6 selection vectors and the reader used by the Studio dialog."""
import json
from pathlib import Path
import subprocess
import sys
from tempfile import TemporaryDirectory

root = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(root / "third_party/ostf-sdk/writer-sdk.zip"))
from ostf_sdk import OstfpLimits, SdkError, package_score, read_core_note_window, read_core_visit_note_window

visits = "--visits" in sys.argv
fixture_id = "core-visit-note-window" if visits else "core-note-window"
fixture = json.loads((root / f"tests/fixtures/sdk/{fixture_id}.json").read_bytes())
example = (root / "examples/score-interchange" / ("repeated-chorus.ostf" if visits else "two-takes-one-chorus.ostf")).read_bytes()
native_cases = {"both tracks", "pickup before clip", "active comp", "inactive output", "switch comp", "null selection",
                "missing track", "wrong owner", "5.4 input", "clip choices"}
report_fields = ("trackId", "clipId", "id", "startTick", "endTick", "pitch", "soundSlotId", "velocity", "probability")
if visits:
    report_fields = ("visitId", "performanceStartTick", "performanceEndTick", *report_fields)
    native_cases = {case["name"] for case in fixture["cases"] if "error" not in case} | {
        "unknown plan", "nonempty Part", "reversed range", "open outside the query has no partial result",
        "unspecified default missing track even outside window"}


def native_query(path, window, scope, expected, error=None):
    before = path.read_bytes()
    command = "--sdk-visit-notes" if visits else "--sdk-core-notes"
    result = subprocess.run([sys.argv[1], command, path, sys.executable, *map(str, window), *scope],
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
        data = json.loads((root / "examples/score-interchange" / Path(case["source"]).name).read_bytes()
                          if "source" in case else example)
        for path, value in case.get("patch", {}).items():
            *steps, key = path.split("/")
            owner = data
            for step in steps:
                owner = owner[int(step) if isinstance(owner, list) else step]
            owner[key] = value
        source = json.dumps(data).encode()
        window, scope = case["window"], case.get("scope", [])
        if visits:
            scope = [case.get("plan", "repeat")]
        expected = [fixture["rows"][i] for i in case.get("rows", [])]
        try:
            budgets = (case.get("bytes", len(source)), case.get("checks", 2000))
            if visits:
                entries = read_core_visit_note_window(source, scope[0], *window, *budgets)
                notes = [entry.note for entry in entries]
            else:
                notes = read_core_note_window(source, *window, *budgets, *scope)
        except SdkError as exc:
            assert exc.diagnostic.code == case.get("error"), (case["name"], exc)
        else:
            rows = [[n.track_id, n.clip_id, n.id, n.start_tick, n.end_tick, n.pitch, n.sound_slot_id,
                     n.velocity, n.probability] for n in notes]
            if visits:
                rows = [[e.visit_id, e.performance_start_tick, e.performance_end_tick, *row] for e, row in zip(entries, rows)]
            assert "error" not in case and rows == expected, case["name"]
        if case["name"] in native_cases:
            score.write_bytes(source)
            native_query(score, window, scope, expected, case.get("error"))

    package = Path(folder) / "song.ostfp"
    package.write_bytes(package_score(example, OstfpLimits(64 << 20, 1024, 128 << 20),
                                      "window-test", "Two takes").original.copy_bytes())
    if visits:
        first = fixture["cases"][0]
        native_query(package, first["window"], ["repeat"], [fixture["rows"][i] for i in first["rows"]])
        per_track = next(case for case in fixture["cases"] if "source" in case)
        per_track_bytes = (root / "examples/score-interchange" / Path(per_track["source"]).name).read_bytes()
        package.write_bytes(package_score(per_track_bytes, OstfpLimits(64 << 20, 1024, 128 << 20),
                                          "rest-test", "Rest on repeat").original.copy_bytes())
        native_query(package, per_track["window"], ["repeat"], [fixture["rows"][i] for i in per_track["rows"]])
    else:
        native_query(package, [360, 600], ["rhythm", "fill"], fixture["rows"][1:3])
print(f"Verified {len(fixture['cases'])} {fixture_id} cases and Studio score/project selection.")
