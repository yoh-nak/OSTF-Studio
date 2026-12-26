"""Exercise the native score-copy boundary for SDK offline phrase materialization."""
from hashlib import sha256
import json
from pathlib import Path
import subprocess
import sys
from tempfile import TemporaryDirectory
from zipfile import ZipFile

fixtures = Path(__file__).resolve().parent / "fixtures/sdk"
host = Path(sys.argv[1]).resolve()
source = fixtures / "phrase-clips.ostf"
sample = json.loads((fixtures / "phrase-generation.json").read_bytes())


def invoke(score, request, destination, error=None):
    original_score = score.read_bytes()
    original_request = request.read_bytes()
    original_destination = destination.read_bytes() if destination.exists() else None
    run = subprocess.run([host, "--sdk-phrase-copy", score, sys.executable, destination, request],
                         capture_output=True, timeout=130)
    assert score.read_bytes() == original_score and request.read_bytes() == original_request
    if error is None:
        assert run.returncode == 0, run.stderr
        assert b"lead / lead-clip" in run.stdout and b"drums / drum-clip" in run.stdout, run.stdout
    else:
        assert run.returncode != 0 and error.encode() in run.stderr, run.stderr
        assert (destination.read_bytes() if destination.exists() else None) == original_destination


with TemporaryDirectory() as temp:
    folder = Path(temp)
    request = folder / "request.json"
    copy = folder / "phrase.ostf"
    request.write_text(json.dumps(sample["request"]), encoding="utf-8")
    invoke(source, request, copy)
    assert sha256(copy.read_bytes()).hexdigest() == sample["materializedCore"]["sha256"]
    data = json.loads(copy.read_bytes())
    assert [len(track["clips"][0]["notes"]) for track in data["tracks"]] == sample["counts"]
    assert [track["clips"][0]["notes"][0]["start"] for track in data["tracks"]] == sample["clipStarts"]
    before = json.loads(source.read_bytes())
    for track in data["tracks"]:
        track["clips"][0]["notes"] = []
    assert data == before
    invoke(source, request, source, "different file")
    archive = fixtures / "phrase-routing.ostfp"
    packaged = folder / "phrase.ostfp"
    invoke(archive, request, packaged)
    assert sha256(packaged.read_bytes()).hexdigest() == sample["materializedProject"]["sha256"]
    with ZipFile(archive) as old, ZipFile(packaged) as new:
        assert set(old.namelist()) == set(new.namelist())
        manifest = json.loads(old.read("manifest.json"))
        for doc in manifest["documents"]:
            original = json.loads(old.read(doc["path"]))
            rebound = json.loads(new.read(doc["path"]))
            assert original["score"]["sha256"] != rebound["score"]["sha256"]
            rebound["score"] = original["score"]
            assert rebound == original
    invoke(archive, request, archive, "different file")
    invoke(fixtures / "phrase-companion-review.ostfp", request, packaged, "separate companion review")
    occupied = folder / "occupied.ostf"
    occupied.write_bytes(copy.read_bytes())
    invoke(occupied, request, copy, "SDK.")
    duplicated = json.dumps(sample["request"]).replace('"trackId": "lead"', '"trackId": "bass", "trackId": "lead"', 1)
    request.write_text(duplicated, encoding="utf-8")
    invoke(source, request, copy, "duplicate fields")
    sample["request"]["bass"]["trackId"] = sample["request"]["melody"]["trackId"]
    request.write_text(json.dumps(sample["request"]), encoding="utf-8")
    invoke(source, request, copy, "distinct Tracks")

print("The offline phrase populated only the three approved clips in the separate score.")
