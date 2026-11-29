"""Transfer actual OSTFP members via the native Studio SDK bridge and its embedded worker."""
import base64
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
project = fixtures / "04-portable-dsp.ostfp"
member = "assets/source.wav"


def exchange(source, action, target, name=member, offset=0, length=0, files=(), error=None):
    before = target.read_bytes() if target.exists() else None
    result = subprocess.run([host, "--sdk-exchange", source, sys.executable, action, target, name,
                             str(offset), str(length), *files], capture_output=True, timeout=135)
    if error is not None:
        assert result.returncode != 0 and error in result.stderr, result.stderr
        assert (target.read_bytes() if target.exists() else None) == before
    else:
        assert result.returncode == 0, result.stderr
        return target.read_bytes()


with TemporaryDirectory() as directory:
    folder = Path(directory)
    catalog = folder / "inventory.json"
    request1, request2 = folder / "request1.json", folder / "request2.json"
    reply1, reply2 = folder / "reply1.json", folder / "reply2.json"
    restored = folder / "recovered.wav"
    project_bytes = project.read_bytes()
    with ZipFile(project) as archive:
        expected = archive.read(member)
        expected_paths = set(archive.namelist())
    original = exchange(project, "inventory", catalog)
    record = json.loads(original)
    raw = base64.b64decode(record["dataBase64"], validate=True)
    assert json.loads(raw) == record["value"]
    assert hashlib.sha256(raw).hexdigest() == record["sha256"] and len(raw) == record["byteLength"]
    assert {m["path"] for m in record["value"]["members"]} == expected_paths
    assert exchange(catalog, "inventory", folder / "copy.json") == original
    split = 15373
    req = json.loads(exchange(catalog, "request", request1, length=split))
    assert req["payload"]["blob"] == {"byteLength": len(expected), "sha256": hashlib.sha256(expected).hexdigest()}
    exchange(catalog, "request", request2, offset=split, length=len(expected)-split)
    reply = json.loads(exchange(project, "reply", reply1, files=[request1]))
    assert reply["inReplyTo"] == req["messageId"] and base64.b64decode(reply["payload"]["dataBase64"]) == expected[:split]
    exchange(project, "reply", reply2, files=[request2])
    assert exchange(catalog, "recover", restored, files=[reply2, request1, reply1, request2]) == expected
    exchange(catalog, "recover", restored, files=[reply2, request2], error=b"incomplete")
    exchange(catalog, "recover", restored, files=[request2, reply1], error=b"matching reply")
    exchange(catalog, "recover", restored, files=[request1, reply1, request1, reply1], error=b"uplicate")
    exchange(project, "reply", restored, name="score.ostf", files=[request1], error=b"SDK.UNRESOLVED_RESOURCE")
    exchange(catalog, "request", restored, offset=len(expected), length=1, error=b"SDK.")
    exchange(catalog, "request", catalog, length=1, error=b"different file")
    alias = folder / "original-request.json"
    os.link(request1, alias)
    exchange(project, "reply", alias, files=[request1], error=b"different file")
    reply["payload"]["chunkSha256"] = "0" * 64
    reply1.write_text(json.dumps(reply))
    exchange(catalog, "recover", restored, files=[request1, reply1, request2, reply2], error=b"SDK.")
    record["value"]["projectId"] += "-changed"
    damaged = folder / "damaged.json"
    damaged.write_text(json.dumps(record))
    exchange(damaged, "inventory", restored, error=b"SDK.")
    exchange(fixtures / "portable-dsp.candidate.ostfp", "inventory", restored, error=b"SDK.UNSUPPORTED_VERSION")
    assert project.read_bytes() == project_bytes and catalog.read_bytes() == original
    # A declared, empty local asset has one legal zero-byte range.
    empty_project, empty_catalog = folder / "empty.ostfp", folder / "empty.json"
    empty_path = "resources/empty.bin"
    with ZipFile(project) as archive, ZipFile(empty_project, "w") as updated:
        for info in archive.infolist():
            data = archive.read(info)
            if info.filename == "manifest.json":
                manifest = json.loads(data)
                manifest["assets"].append(dict(manifest["assets"][-1], id="empty-member", path=empty_path,
                                               sizeBytes=0, sha256=hashlib.sha256(b"").hexdigest()))
                data = json.dumps(manifest).encode()
            updated.writestr(info, data)
        updated.writestr(empty_path, b"")
    exchange(empty_project, "inventory", empty_catalog)
    exchange(empty_catalog, "request", request1, name=empty_path)
    exchange(empty_project, "reply", reply1, name=empty_path, files=[request1])
    assert exchange(empty_catalog, "recover", restored, name=empty_path, files=[reply1, request1]) == b""
    if len(sys.argv) > 2:
        studio = Path(sys.argv[2]).resolve()
        env = dict(os.environ, OSTF_SDK_PYTHON=sys.executable)
        for file, expected_exit in ((catalog, 0), (damaged, 1)):
            result = subprocess.run([studio, "--startup-smoke", file], env=env, timeout=150)
            assert result.returncode == expected_exit, (file, result.returncode)
print("SDK project exchange passed: inventory, exact WAV, range authorization, file integrity and refusal paths.")
