"""Check Studio's save-copy path against the released SDK alignment example."""
import hashlib
import json
from pathlib import Path
import subprocess
import sys
from tempfile import TemporaryDirectory

root = Path(__file__).resolve().parents[1]
host = Path(sys.argv[1]).resolve()
fixtures = root / "tests/fixtures/sdk"
source_bytes = (fixtures / "note-alignment-core.ostf").read_bytes()
analysis_bytes = (fixtures / "note-alignment-analysis.json").read_bytes()


def stage(source, destination, analysis, track="lead", clip="lead-1", origin="1440", grid="24"):
    return subprocess.run([host, "--sdk-audio-note-copy", source, sys.executable, destination, analysis,
                           track, clip, origin, grid], capture_output=True, timeout=120)


with TemporaryDirectory() as directory:
    folder = Path(directory)
    source, analysis, output = (folder / name for name in ("source.ostf", "analysis.json", "copy.ostf"))
    source.write_bytes(source_bytes)
    analysis.write_bytes(analysis_bytes)
    copied = stage(source, output, analysis)
    assert copied.returncode == 0, copied.stderr
    saved = output.read_bytes()
    assert b"1464, 1488" in copied.stdout and b"MIDI pitch 69" in copied.stdout, copied.stdout
    actual, original = json.loads(saved), json.loads(source_bytes)
    placed = actual["tracks"][0]["clips"][1]["notes"]
    assert placed == [{
        "id": f"audio-note.{hashlib.sha256(analysis_bytes).hexdigest()[:16]}.1",
        "start": 24, "duration": 24, "pitch": 69,
    }]
    actual["tracks"][0]["clips"][1]["notes"] = []
    assert actual == original
    for options in (dict(clip="intro-lead"), dict(track="drums", clip="drums-1"),
                    dict(clip="lead-2"), dict(grid="0"), dict(grid="240"), dict(origin="0")):
        failed = stage(source, output, analysis, **options)
        assert failed.returncode and output.read_bytes() == saved, (options, failed.stderr)
    assert stage(fixtures / "phrase-routing.ostfp", output, analysis).returncode
    assert stage(source, source, analysis).returncode
    assert source.read_bytes() == source_bytes and analysis.read_bytes() == analysis_bytes and output.read_bytes() == saved

    # The SDK's published tempo-boundary witness uses 960 ticks per quarter.
    original["ppq"] = 960
    original["timeline"]["tempoChanges"] = [{"at": 0, "bpm": 120}, {"at": 960, "bpm": 60}]
    original["tracks"][0]["clips"][0]["notes"] = []
    source.write_bytes(json.dumps(original).encode())
    changed_tempo = stage(source, output, analysis, clip="intro-lead", origin="880", grid="48")
    assert changed_tempo.returncode == 0, changed_tempo.stderr
    assert b"23024/25, 4856/5" in changed_tempo.stdout and b"912, 960" in changed_tempo.stdout
print("Verified exact source ticks, reviewed note staging and refusal safety.")
