"""Edit the original-language subtitle through Studio's normal score and project copy writer."""
import json
from pathlib import Path
import subprocess
import sys
from tempfile import TemporaryDirectory
from zipfile import ZipFile

fixtures = Path(__file__).resolve().parent / "fixtures/sdk"


def contents(path):
    if path.suffix == ".ostf":
        return json.loads(path.read_bytes()), {}
    with ZipFile(path) as z:
        manifest = json.loads(z.read("manifest.json"))
        return json.loads(z.read(manifest["score"]["path"])), {a["path"]: z.read(a["path"]) for a in manifest.get("assets", [])}


def edit(source, target, title, subtitle, fails=False):
    command = [sys.argv[1], "--sdk-subtitle", source, sys.executable, target, title, subtitle]
    result = subprocess.run(command, capture_output=True, timeout=150)
    assert (result.returncode != 0) == fails, (command, result.stderr)


with TemporaryDirectory() as directory:
    folder = Path(directory)
    for name in ("02-expanded-song.ostf", "portable-dsp.candidate.ostf", "direct-clips.ostfp", "portable-dsp.candidate.ostfp"):
        original = fixtures / name
        before = original.read_bytes()
        score, assets = contents(original)
        source = original
        for index, subtitle in enumerate(("First pass", "Revised", "")):
            destination = folder / (str(index) + name)
            title = score["song"]["title"] if index == 0 else "Revision"
            edit(source, destination, title, subtitle)
            updated, saved_assets = contents(destination)
            assert saved_assets == assets and updated["song"]["title"] == title
            if subtitle:
                assert updated["song"]["subtitle"] == subtitle
            else:
                assert "subtitle" not in updated["song"]
            source = destination
        assert original.read_bytes() == before
    guarded = fixtures / "prepared-route.candidate.ostfp"
    target = folder / "guarded.ostfp"
    target.write_bytes(b"existing")
    edit(guarded, target, contents(guarded)[0]["song"]["title"], "Changed", fails=True)
    assert target.read_bytes() == b"existing"
