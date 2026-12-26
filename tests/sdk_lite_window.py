"""Exercise the SDK 0.2.0 vectors and the range inspector used when opening a Lite song in Studio."""
import json
from pathlib import Path
import subprocess
import sys
from tempfile import TemporaryDirectory

root = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(root / "third_party/ostf-sdk/writer-sdk.zip"))
from ostf_sdk import SdkError, expand_lite_bytes, read_lite_note_window

fixture = json.loads((root / "tests/fixtures/sdk/lite-note-window.json").read_bytes())
example = root / "examples/score-interchange/across-the-bar.ostfl.json"
original = example.read_bytes()
fields = ("id", "clipId", "startTick", "endTick", "pitch", "velocity")


def query(path, start, end, error=None):
    run = subprocess.run([sys.argv[1], "--sdk-lite-notes", str(path), sys.executable, str(start), str(end)],
                         capture_output=True, timeout=130)
    if error:
        assert run.returncode and error.encode() in run.stderr, (run.returncode, run.stderr)
    else:
        assert run.returncode == 0, run.stderr
        return json.loads(run.stdout)


with TemporaryDirectory() as directory:
    song = Path(directory) / "input.ostfl.json"
    for case in fixture["cases"]:
        source = json.dumps(case["input"]).encode() if "input" in case else original
        start, end = case["range"]
        try:
            rows = read_lite_note_window(source, start, end, case.get("bytes", len(source)), case.get("events", 7))
        except SdkError as exc:
            assert exc.diagnostic.code == case.get("error"), (case, exc)
        else:
            assert [[n.id, n.clip_id, n.start_tick, n.end_tick, n.pitch, n.velocity] for n in rows] == [
                fixture["rows"][i] for i in case["rows"]]
        if "bytes" in case or "events" in case:
            continue  # The Studio inspector supplies its own fixed resource budgets.
        song.write_bytes(source)
        report = query(song, start, end, case.get("error"))
        if report is not None:
            expected = [fixture["rows"][i] for i in case["rows"]]
            assert report["count"] == len(expected)
            assert [[n[key] for key in fields] for n in report["notes"]] == expected
        assert song.read_bytes() == source

    song.write_bytes(original)
    for start, end in [("", 1), ("1x", 3), (0, 2**53)]:
        query(song, start, end, "SDK.INVALID_ARGUMENT")
    core = Path(directory) / "expanded.ostf"
    core.write_text(json.dumps(expand_lite_bytes(original, len(original), 7).core), encoding="utf-8")
    query(core, 0, 3840, "SDK.UNSUPPORTED_FORMAT")
    dense = json.loads(original)
    dense["sections"] = [dense["sections"][0]]
    dense["sections"][0]["notes"] = [{"at": 0, "duration": 1, "pitch": 60} for _ in range(260)]
    song.write_text(json.dumps(dense), encoding="utf-8")
    report = query(song, 0, 1)
    assert report["count"] == 260 and len(report["notes"]) == 256
    assert report["notes"][-1]["id"] == "lite.note.1.256"
print("Verified all 13 upstream Lite note-window cases and the Studio inspector, range errors and display limit.")
