"""Round-trip complete standalone scores through the Studio copy workflow."""
import hashlib
import json
import os
from pathlib import Path
import subprocess
import sys
from tempfile import TemporaryDirectory
from zipfile import ZipFile


fixtures = Path(__file__).resolve().parent / "fixtures/sdk"
test_host = Path(sys.argv[1]).resolve()


def copy(source, destination, version="5.2.0", *, title=None, refusal=None):
    original = source.read_bytes()
    previous = destination.read_bytes() if destination.exists() else None
    command = [test_host, "--sdk-score-copy", source, sys.executable, destination, version]
    if title is not None:
        command.append(title)
    result = subprocess.run(command, capture_output=True, timeout=130)
    assert source.read_bytes() == original
    if refusal is not None:
        assert result.returncode != 0 and refusal.encode() in result.stderr, (result.returncode, result.stderr)
        assert (destination.read_bytes() if destination.exists() else None) == previous
        return
    assert result.returncode == 0, result.stderr
    data = destination.read_bytes()
    assert json.loads(data)["version"] == version
    return data


with TemporaryDirectory() as directory:
    folder = Path(directory)
    source, out = folder / "input.ostf", folder / "editable.ostf"
    duet = json.loads((fixtures / "02-expanded-song.ostf").read_bytes())
    # Put text that looks like a version field before the actual root member.
    duet["song"]["title"] = 'Duo "version": "5.4.0"'
    duet = {"song": duet.pop("song"), **duet}
    duet["tracks"].append({"id": "bass", "name": "Bass", "trackType": "melodic", "clips": [
        {"id": "bass-a", "start": 0, "duration": 960, "notes": [
            {"id": "bass-1", "start": 0, "duration": 480, "pitch": 45, "velocity": 79}],
         "midiEvents": [{"id": "expression", "type": "controlChange", "channel": 3,
                         "start": 120, "controller": 11, "value": 88}]}]})
    raw = json.dumps(duet, ensure_ascii=False, indent=2).encode()
    root_version = b'"version": "5.4.0"'
    encoded_version = b'"ver\\u0073ion": "5.4.0"'
    raw = raw.replace(root_version, encoded_version, 1)
    source.write_bytes(raw)
    assert copy(source, out) == raw.replace(encoded_version, b'"ver\\u0073ion": "5.2.0"', 1)
    edited = json.loads(copy(source, out, title="Rehearsal"))
    assert edited == {**duet, "version": "5.2.0", "song": {**duet["song"], "title": "Rehearsal"}}
    revised = folder / "rehearsal.ostf"
    subprocess.run([test_host, "--edit-first-note", out, revised], check=True, timeout=30)
    arranged = json.loads(revised.read_bytes())
    assert arranged["tracks"][0]["clips"][0]["notes"][0]["pitch"] == edited["tracks"][0]["clips"][0]["notes"][0]["pitch"] + 1
    assert arranged["tracks"][1] == duet["tracks"][1] and arranged["lyrics"] == duet["lyrics"]
    assert json.loads(out.read_bytes()) == edited and source.read_bytes() == raw
    migrated = folder / "exchange.ostf"
    assert copy(source, migrated, "6.0.0") == raw.replace(encoded_version, b'"ver\\u0073ion": "6.0.0"', 1)
    edited_migration = json.loads(copy(source, migrated, "6.0.0", title="Exchange"))
    assert edited_migration == {**duet, "version": "6.0.0", "song": {**duet["song"], "title": "Exchange"}}
    copy(source, source, refusal="different file")
    link = folder / "alias.ostf"
    os.link(source, link)
    copy(source, link, refusal="different file")
    candidate = fixtures / "midi-take-selection.candidate.ostf"
    for version in ("5.2.0", "5.4.0"):
        result = copy(candidate, out, version)
        assert result == candidate.read_bytes().replace(b'"6.0.0"', json.dumps(version).encode(), 1)
    broken = json.loads(candidate.read_bytes())
    broken["takeGroups"][0]["activeCompId"] = "missing"
    source.write_text(json.dumps(broken), encoding="utf-8")
    copy(source, out, refusal="SDK.")
    bad_schema = {**duet, "song": {**duet["song"], "unknownProperty": 1}}
    source.write_text(json.dumps(bad_schema), encoding="utf-8")
    copy(source, out, refusal="5.2.0")
    fractional = json.loads(json.dumps(duet))
    fractional["tracks"][1]["clips"][0]["notes"][0]["velocity"] = 79.5
    source.write_text(json.dumps(fractional), encoding="utf-8")
    copy(source, out, refusal="")
    relative = {**duet, "resources": [{"id": "guide", "kind": "text", "uri": "notes/guide.txt"}]}
    source.write_text(json.dumps(relative), encoding="utf-8")
    copy(source, out)
    other = folder / "other"
    other.mkdir()
    copy(source, other / "arrangement.ostf", refusal="relative resource URI")
    copy(source, migrated, "6.0.0", refusal="SDK.UNRESOLVED_RESOURCE")
    notes = folder / "notes"
    notes.mkdir()
    resource = notes / "guide.txt"
    resource.write_bytes(b"Verified local guide")
    relative["resources"][0]["sha256"] = hashlib.sha256(resource.read_bytes()).hexdigest()
    source.write_text(json.dumps(relative), encoding="utf-8")
    assert json.loads(copy(source, migrated, "6.0.0"))["resources"] == relative["resources"]
    copy(source, other / "exchange.ostf", "6.0.0", refusal="SDK.UNRESOLVED_RESOURCE")
    reserved = json.loads(json.dumps(relative))
    reserved["resources"][0]["uri"] = "notes/CON.txt"
    source.write_text(json.dumps(reserved), encoding="utf-8")
    copy(source, migrated, "6.0.0", refusal="SDK.UNRESOLVED_RESOURCE")
    source.write_text(json.dumps(relative), encoding="utf-8")
    alias = folder / "asset-alias.ostf"
    os.link(resource, alias)
    copy(source, alias, "6.0.0", refusal="different file")
    assert resource.read_bytes() == b"Verified local guide"
    resource.write_bytes(b"Changed local guide")
    copy(source, migrated, "6.0.0", refusal="SDK.STALE_ARTIFACT")
    relative["resources"][0]["uri"] = "../guide.txt"
    source.write_text(json.dumps(relative), encoding="utf-8")
    copy(source, migrated, "6.0.0", refusal="SDK.UNRESOLVED_RESOURCE")
    copy(candidate, migrated, "6.0.0", refusal="SDK.UNSUPPORTED_FORMAT")
    archive = fixtures / "audio-comps.ostfp"
    with ZipFile(archive) as package:
        score = json.loads(package.read("score.ostf"))
    assert json.loads(copy(archive, out)) == {**score, "version": "5.2.0"}
    copy(archive, migrated, "6.0.0", refusal="SDK.UNSUPPORTED_FORMAT")

    # Bind a score resource to an actual embedded asset, retaining the production document's own binding.
    bound = folder / "bound.ostfp"
    with ZipFile(fixtures / "04-portable-dsp.ostfp") as package, ZipFile(bound, "w") as updated:
        manifest = json.loads(package.read("manifest.json"))
        score_path = manifest["score"]["path"]
        score = json.loads(package.read(score_path))
        score["resources"].append({"id": "score-audio", "kind": "audio"})
        score_bytes = json.dumps(score, ensure_ascii=False).encode()
        manifest["score"]["sha256"] = hashlib.sha256(score_bytes).hexdigest()
        manifest["bindings"].append({"documentPath": score_path, "resourceId": "score-audio",
                                     "resourceKind": "coreResource", "assetId": manifest["assets"][0]["id"]})
        replacements = {score_path: score_bytes, "manifest.json": json.dumps(manifest).encode()}
        for entry in package.infolist():
            updated.writestr(entry, replacements.get(entry.filename, package.read(entry)))
    copy(bound, out, refusal="assets bound inside the project")

print("Verified full arrangement copies, candidate projection, staged title, paths, failures and source preservation.")
