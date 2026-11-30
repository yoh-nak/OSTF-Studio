"""Recover explicitly retained import sources through the Studio package overview."""
import hashlib
import json
from pathlib import Path
import subprocess
import sys
from tempfile import TemporaryDirectory
from zipfile import ZipFile


def digest(data):
    return hashlib.sha256(data).hexdigest()


assets = {"notation": (b'<?xml version="1.0"?>\r\n<score-partwise/>\r\n', "application/xml"),
          "sequence": (b"MThd\x00\x00\x00\x06\x00\x00\x00\x01\x01\xe0MTrk\x00\x00\x00\x04\x00\xff\x2f\x00", "audio/midi"),
          "empty": (b"", "application/octet-stream")}


def pack(path, *, unbound=False, stale=False):
    template = Path(__file__).parent / "fixtures/sdk/direct-clips.ostfp"
    with ZipFile(template) as source:
        mime = source.read("mimetype")
        manifest = json.loads(source.read("manifest.json"))
        score = json.loads(source.read("score.ostf"))
    profile = {"profileVersion": "1.0.0", "id": "imports", "sources": [], "bindings": [], "fragments": [], "conversions": []}
    score.update(resources=[], interchange=profile)
    for key, (data, media) in assets.items():
        member = "sources/" + key
        identity = digest(data)
        score["resources"].append({"id": key, "kind": "other", "uri": member, "sha256": identity})
        profile["sources"].append({"id": key, "resourceId": key, "format": {"notation": "musicxml", "sequence": "midi"}.get(key, "other"),
                                   "sha256": identity, "mediaType": media, "importMethod": "attached", "originalPreserved": True})
        manifest["assets"].append({"id": key, "path": member, "purpose": "scoreAttachment", "mediaType": media,
                                   "sizeBytes": len(data), "sha256": identity})
        if not unbound or key != "notation":
            manifest["bindings"].append({"documentPath": "score.ostf", "resourceKind": "coreResource",
                                         "resourceId": key, "assetId": key})
    profile["sources"].append({**profile["sources"][0], "id": "reference-only", "originalPreserved": False})
    if stale:
        profile["sources"][0]["sha256"] = "0" * 64
    score_bytes = json.dumps(score).encode()
    manifest["score"]["sha256"] = digest(score_bytes)
    with ZipFile(path, "w") as target:
        target.writestr("mimetype", mime)
        target.writestr("manifest.json", json.dumps(manifest))
        target.writestr("score.ostf", score_bytes)
        for key, (data, _) in assets.items():
            target.writestr("sources/" + key, data)


with TemporaryDirectory() as temp:
    root = Path(temp)
    package = root / "song.ostfp"
    output = root / "recovered"

    def extract(key, destination=output, error=None):
        original = package.read_bytes()
        previous = destination.read_bytes() if destination.exists() else None
        result = subprocess.run([sys.argv[1], "--sdk-original", package, sys.executable, destination, key],
                                capture_output=True, timeout=130)
        assert package.read_bytes() == original
        if error is None:
            assert result.returncode == 0, result.stderr
            assert destination.read_bytes() == assets[key][0]
        else:
            assert result.returncode != 0 and error in result.stderr, result.stderr
            assert destination.read_bytes() == previous

    pack(package)
    for key in assets:
        extract(key)
    extract("missing", error=b"SDK.UNRESOLVED_RESOURCE")
    extract("reference-only", error=b"SDK.UNRESOLVED_RESOURCE")
    extract("notation", package, error=b"")
    pack(package, unbound=True)
    extract("notation", error=b"SDK.UNRESOLVED_RESOURCE")
    pack(package, stale=True)
    extract("notation", error=b"SDK.STALE_ARTIFACT")
