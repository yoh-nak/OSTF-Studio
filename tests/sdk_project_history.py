"""Exercise checkpoint creation, evidence reissue and exact project recovery through Studio's native bridge."""
import hashlib
import json
import os
from pathlib import Path
import subprocess
import sys
from tempfile import TemporaryDirectory
from zipfile import ZipFile

host = Path(sys.argv[1]).resolve()
fixtures = Path(__file__).resolve().parent / "fixtures/sdk"
sys.path[:0] = [str(fixtures.parents[2] / "src/ui"), str(fixtures.parents[2] / "third_party/ostf-sdk/writer-sdk.zip")]
from ostf_sdk import OstfpLimits
from sdk_writer import score_checks


def check_originals(folder):
    """Use the SDK test_bytes.py retained Interchange source with Studio's native reader."""
    package = folder / "retained.ostfp"
    output = folder / "original.xml"
    limits = OstfpLimits(4 << 20, 64, 8 << 20)

    def make(data, *, retained=True, bound=True, stale=False):
        with ZipFile(fixtures / "direct-clips.ostfp") as template, ZipFile(package, "w") as archive:
            manifest = json.loads(template.read("manifest.json"))
            score = json.loads(template.read("score.ostf"))
            digest = hashlib.sha256(data).hexdigest()
            declared = "0" * 64 if stale else digest
            score["resources"] = [{"id": "source", "kind": "other", "uri": "source.xml", "sha256": declared}]
            score["interchange"] = {"profileVersion": "1.0.0", "id": "interchange", "sources": [{
                "id": "import", "resourceId": "source", "format": "musicxml", "sha256": declared,
                "mediaType": "application/xml", "importMethod": "attached", "originalPreserved": retained,
            }], "bindings": [], "fragments": [], "conversions": []}
            core = json.dumps(score).encode()
            manifest["score"]["sha256"] = hashlib.sha256(core).hexdigest()
            if bound:
                manifest["assets"].append({"id": "original", "path": "source.xml", "purpose": "scoreAttachment",
                                           "sha256": digest, "sizeBytes": len(data), "mediaType": "application/xml"})
                manifest["bindings"].append({"documentPath": "score.ostf", "resourceId": "source",
                                             "resourceKind": "coreResource", "assetId": "original"})
            archive.writestr("mimetype", template.read("mimetype"))
            archive.writestr("manifest.json", json.dumps(manifest).encode())
            archive.writestr("score.ostf", core)
            if bound:
                archive.writestr("source.xml", data)
            return score

    def extract(expected=None, identifier="import", destination=output):
        before = package.read_bytes()
        prior = destination.read_bytes() if destination.exists() else None
        result = subprocess.run([host, "--sdk-original", package, sys.executable, destination, identifier],
                                capture_output=True, timeout=130)
        assert package.read_bytes() == before
        if expected is None:
            assert result.returncode != 0, result.stdout
            assert (destination.read_bytes() if destination.exists() else None) == prior
        else:
            assert result.returncode == 0, result.stderr
            assert destination.read_bytes() == expected

    data = b"\xef\xbb\xbf<fixture>\r\n  retained bytes\r\n</fixture>\r\n"
    score = make(data)
    assert score_checks(package.read_bytes(), False, limits)["baseline"]["count"] == 0
    score["song"]["primaryMelodyTrackId"] = "missing"
    checks = score_checks(json.dumps(score).encode(), False)
    assert any(row.get("path") == "song" for row in checks["baseline"]["rows"])
    assert "midiTakes" in checks and "migration" in checks
    extract(data)
    extract(identifier="missing")
    extract(destination=folder / "wrong.exe")
    alias = folder / "alias.xml"
    os.link(package, alias)
    extract(destination=alias)
    make(data, retained=False)
    extract()
    make(data, bound=False)
    validation = score_checks(package.read_bytes(), False, limits)["baseline"]
    assert validation["stage"] == "interchange" and "SDK.UNRESOLVED_RESOURCE" in validation["error"]
    extract()
    make(data, stale=True)
    extract()
    make(b"")
    extract(b"")


def history(source, dest=None, action=None, *, refusal=None):
    original = source.read_bytes()
    previous = dest.read_bytes() if dest and dest.exists() else None
    args = [host, "--sdk-history", source, sys.executable]
    if dest is not None:
        args.extend([dest, str(action)])
    result = subprocess.run(args, capture_output=True, timeout=130)
    assert source.read_bytes() == original
    if refusal is not None:
        assert result.returncode != 0 and refusal in result.stderr, result.stderr
        assert (dest.read_bytes() if dest.exists() else None) == previous
    else:
        assert result.returncode == 0, result.stderr
        if dest is None:
            return json.loads(result.stdout)


with TemporaryDirectory() as directory:
    folder = Path(directory)
    check_originals(folder)
    checkpoint, restored = folder / "checkpoint.ostfp", folder / "restored.ostfp"
    # Listing history only needs document roles. A fractional value in unrelated
    # metadata can pass package inspection but exceed the inventory reader's precision.
    source = fixtures / "audio-comps.candidate.ostfp"
    precise = folder / "precise.ostfp"
    with ZipFile(source) as archive, ZipFile(precise, "w") as copy:
        for item in archive.infolist():
            data = archive.read(item)
            if item.filename == "manifest.json":
                manifest = json.loads(data)
                manifest["metadata"] = {"measurement": "decimal-placeholder"}
                data = json.dumps(manifest).replace('"decimal-placeholder"', '0.12345678901234567891').encode()
            copy.writestr(item, data)
    assert history(precise) == history(source)

    for name, roles in (("audio-comps.candidate.ostfp", []),
                        ("prepared-route.candidate.ostfp", ["generation", "reproducibility"])):
        source = fixtures / name
        catalog = history(source)
        assert sorted(catalog["evidenceRoles"]) == roles
        first, = catalog["entries"]
        assert first["restorable"] and first["migration"] == (not roles)
        with ZipFile(source) as archive:
            manifest = json.loads(archive.read("manifest.json"))
            stored = archive.read(manifest["history"][0]["path"])
            if roles:
                declaration = next(row for row in manifest["documents"] if row["role"] == "generation")
                assert catalog["generation"] == {key: declaration[key] for key in ("id", "path", "sha256")}
                history(source, checkpoint, "checkpoint", refusal=b"requires embedded evidence")
            else:
                assert "generation" not in catalog
        history(source, restored, 0)
        assert restored.read_bytes() == stored
        history(source, checkpoint, "reissue" if roles else "checkpoint")
        rows = history(checkpoint)["entries"]
        assert rows[0] == first and rows[1] == {"id": "checkpoint-1", "version": "2.0.0",
            "bytes": source.stat().st_size, "migration": False, "restorable": True}
        if roles:
            with ZipFile(checkpoint) as archive:
                updated = json.loads(archive.read("manifest.json"))
                for role in roles:
                    before = next(row for row in manifest["documents"] if row["role"] == role)
                    after = next(row for row in updated["documents"] if row["role"] == role)
                    assert after["id"] != before["id"] and after["sha256"] != before["sha256"]
        history(checkpoint, restored, 1)
        assert restored.read_bytes() == source.read_bytes()
        history(checkpoint, restored, 999, refusal=b"does not exist")

    second = folder / "second.ostfp"
    history(checkpoint, second, "reissue")
    assert history(second)["entries"][2]["id"] == "checkpoint-2"
    history(second, restored, 2)
    assert restored.read_bytes() == checkpoint.read_bytes()
    alias = folder / "linked.ostfp"
    os.link(second, alias)
    history(second, alias, 0, refusal=b"different file")
    history(second, folder / "bad.ext", "reissue", refusal=b"filename")
    history(fixtures / "audio-comps.ostfp", restored, 0, refusal=b"SDK.UNSUPPORTED_FORMAT")

    # The outer manifest can name and hash a member that is not itself a valid project.
    broken = folder / "corrupt.ostfp"
    source = fixtures / "audio-comps.candidate.ostfp"
    with ZipFile(source) as archive, ZipFile(broken, "w") as wrapped:
        manifest = json.loads(archive.read("manifest.json"))
        entry = manifest["history"][0]
        data = b"unreadable nested project"
        entry.update(sha256=hashlib.sha256(data).hexdigest(), byteLength=len(data))
        replacements = {"manifest.json": json.dumps(manifest).encode(), entry["path"]: data}
        for item in archive.infolist():
            wrapped.writestr(item, replacements.get(item.filename, archive.read(item)))
    history(broken, restored, 0, refusal=b"SDK.")

    extracted = folder / "companion.json"
    for name in ("04-portable-dsp.ostfp", "portable-dsp.candidate.ostfp"):
        source = fixtures / name
        original = source.read_bytes()
        with ZipFile(source) as archive:
            manifest = json.loads(archive.read("manifest.json"))
            for declaration in manifest["documents"]:
                path = declaration["path"]
                command = [host, "--sdk-document", source, sys.executable, extracted, path]
                subprocess.run(command, check=True, timeout=130)
                assert extracted.read_bytes() == archive.read(path)
            previous = extracted.read_bytes()
            for path in ("manifest.json", "unlisted.json"):
                rejected = subprocess.run([*command[:-1], path], capture_output=True, timeout=130)
                assert rejected.returncode and b"SDK.UNRESOLVED_RESOURCE" in rejected.stderr
                assert extracted.read_bytes() == previous
            with ZipFile(broken, "w") as wrapped:
                for item in archive.infolist():
                    data = archive.read(item)
                    wrapped.writestr(item, data + b" " if item.filename == "example.json" else data)
        rejected = subprocess.run([host, "--sdk-document", broken, sys.executable, extracted, "example.json"],
                                  capture_output=True, timeout=130)
        assert rejected.returncode and extracted.read_bytes() == previous
        with ZipFile(source) as archive, ZipFile(broken, "w") as wrapped:
            dsp = json.loads(archive.read("dsp.json"))
            dsp["graphs"][0]["extensions"] = {"org.example.music": {"version": "1", "data": {"gain": 0}}}
            opaque = (json.dumps(dsp, indent=3) + "\r\n").encode()
            doc = next(row for row in manifest["documents"] if row["role"] == "dsp")
            doc["sha256"] = hashlib.sha256(opaque).hexdigest()
            if "byteLength" in doc:
                doc["byteLength"] = len(opaque)
            replacements = {"manifest.json": json.dumps(manifest).encode(), "dsp.json": opaque}
            for item in archive.infolist():
                wrapped.writestr(item, replacements.get(item.filename, archive.read(item)))
        subprocess.run([host, "--sdk-document", broken, sys.executable, extracted, "dsp.json"], check=True, timeout=130)
        assert extracted.read_bytes() == opaque
        assert source.read_bytes() == original

print("Verified byte-exact project history and companion extraction, chained checkpoints, evidence reissue and refusal paths.")
