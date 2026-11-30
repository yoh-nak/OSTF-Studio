"""Exercise Studio's native file/worker boundary for PCM observations and detached audits."""
from hashlib import sha256
import json
import math
from pathlib import Path
import struct
import subprocess
import sys
from tempfile import TemporaryDirectory
from zipfile import ZipFile

host = Path(sys.argv[1]).resolve()
fixtures = Path(__file__).resolve().parent / "fixtures/sdk/pcm"
example = fixtures / "two-frames.ostfp"
profile = fixtures / "profile.json"
wave = fixtures / "reference.wav"


def invoke(project, *args, error=None):
    run = subprocess.run([host, "--sdk-performance", project, sys.executable, *args], capture_output=True, timeout=150)
    if error is not None:
        assert run.returncode and error in run.stderr.decode(), (args, run.stderr)
    else:
        assert run.returncode == 0, (args, run.stderr)
        return json.loads(run.stdout) if run.stdout else None


def encoded(data):
    return json.dumps(data, ensure_ascii=False).encode()


with TemporaryDirectory() as directory:
    folder = Path(directory)
    request = folder / "request.json"

    def pcm(project, phase, inputs, error=None, **fields):
        request.write_bytes(encoded(dict(phase=phase, **fields)))
        return invoke(project, "pcm", request, *inputs, error=error)

    original = {p: p.read_bytes() for p in (example, profile, wave)}
    assert invoke(example, "claims")["hasPcm"]
    choices = pcm(example, "catalog", [profile])["choices"]
    assert len(choices) == 2
    for choice, metric, expected, status in zip(choices, ("pcm-max-absolute-error", "pcm-root-mean-square-error"),
                                                (.5, math.sqrt(.125)), ("met", "unmet")):
        args = dict(selection=choice, audit=False)
        prep = pcm(example, "prepare", [profile], **args)
        assert prep["external"] == ["reference-b"]
        report = pcm(example, "run", [profile, wave], **args, **prep)
        assert report["outcome"] == "measured" and report["criterion"] == metric
        assert math.isclose(report["computedValue"], expected) and report["computedStatus"] == report["observedStatus"] == status
        assert (report["sampleRateHz"], report["comparedChannels"], report["comparedFrames"]) == (48000, 2, 2)
        assert report["measurementConsistency"]["status"] == "match"
    other_profile = folder / "substituted.json"
    other_profile.write_bytes(original[profile] + b" ")
    pcm(example, "prepare", [other_profile], error="SDK.STALE_ARTIFACT", **args)
    wrong = folder / "other.wav"
    wrong.write_bytes(original[wave][:-1] + bytes([original[wave][-1] ^ 1]))
    pcm(example, "run", [profile, wrong], error="SDK.STALE_ARTIFACT", **args, **prep)
    pcm(example, "run", [profile, wave], error="SDK.STALE_ARTIFACT", **args, external=["some-other-id"])

    # The local subject remains 48 kHz. Publish the new external identity throughout a copy,
    # as a recipient would see it. Both WAV files are individually valid.
    changed = bytearray(original[wave])
    struct.pack_into("<II", changed, 24, 44100, 44100 * 4)
    wrong.write_bytes(changed)
    with ZipFile(example) as archive:
        members = {n: archive.read(n) for n in archive.namelist()}
    report = json.loads(members["reproducibility.json"])
    external = next(row for row in report["resources"] if row["id"] == "reference-b")
    external.update(sha256=sha256(changed).hexdigest())
    external["decodedAudio"]["sampleRateHz"] = 44100
    doc = members["reproducibility.json"] = encoded(report)
    manifest = json.loads(members["manifest.json"])
    manifest["documents"][0]["sha256"] = sha256(doc).hexdigest()
    members["manifest.json"] = encoded(manifest)
    project = folder / "rate-mismatch.ostfp"
    with ZipFile(project, "w") as archive:
        for name, data in members.items():
            archive.writestr(name, data)
    declaration = json.loads(original[profile])
    for ref in declaration["claims"][0]["evidence"]:
        ref["document"].update(sha256=sha256(doc).hexdigest(), byteLength=len(doc))
    other_profile.write_bytes(encoded(declaration))
    assert pcm(project, "catalog", [profile])["choices"] == []
    first, second = pcm(project, "catalog", [other_profile])["choices"]
    args = dict(selection=first, audit=False)
    prep = pcm(project, "prepare", [other_profile], **args)
    failure = pcm(project, "run", [other_profile, wrong], **args, **prep)
    assert failure["outcome"] == "unavailable" and "computedValue" not in failure
    audit = failure["audit"]
    assert audit["packageIdentity"]["sha256"] == sha256(project.read_bytes()).hexdigest()
    assert audit["mismatch"] == dict(field="sampleRateHz", subject=48000, reference=44100)
    candidate, saved = folder / "record.json", folder / "received.json"
    candidate.write_bytes(encoded(audit))
    invoke(project, "save-audit", candidate, saved, other_profile, wrong)
    assert json.loads(saved.read_bytes()) == audit
    invoke(project, "save-audit", candidate, other_profile, other_profile, wrong, error="different file")
    assert other_profile.read_bytes() == encoded(declaration)
    inputs = [other_profile, saved]
    selected = dict(selection=first, audit=True)
    pcm(project, "prepare", inputs, error="SDK.STALE_ARTIFACT", selection=second, audit=True)
    prep = pcm(project, "prepare", inputs, **selected)
    verified = pcm(project, "run", [*inputs, wrong], **selected, **prep)
    assert verified["outcome"] == "verified" and verified["resources"] == 2 and verified["archivePinned"]
    assert verified["scope"] == audit["evidenceScope"]
    pcm(project, "run", [*inputs, wave], error="SDK.STALE_ARTIFACT", **selected, **prep)
    pcm(project, "run", [*inputs, wrong], error="SDK.STALE_ARTIFACT", selection=second, audit=True, **prep)
    saved.write_bytes(saved.read_bytes() + b" ")
    pcm(project, "run", [*inputs, wrong], error="SDK.STALE_ARTIFACT", **selected, **prep)
    unpinned = {key: value for key, value in audit.items() if key != "packageIdentity"}
    saved.write_bytes(encoded(unpinned))
    prep = pcm(project, "prepare", inputs, **selected)
    verified = pcm(project, "run", [*inputs, wrong], **selected, **prep)
    assert verified["outcome"] == "verified" and not verified["archivePinned"]
    audit["packageIdentity"]["sha256"] = "0" * 64
    saved.write_bytes(encoded(audit))
    pcm(project, "prepare", inputs, error="SDK.STALE_ARTIFACT", **selected)
    assert all(p.read_bytes() == data for p, data in original.items())
