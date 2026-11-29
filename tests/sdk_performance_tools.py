"""Exercise the Studio worker and WAV adapter against the public SDK examples."""
import json
from pathlib import Path
import struct
import subprocess
import sys
from tempfile import TemporaryDirectory
import wave

root = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(root / "third_party/ostf-sdk/writer-sdk.zip"))
from ostf_sdk import OstfpLimits, migrate_draft_ostfp_to_candidate, migrate_ostfp_to_native_draft

host = Path(sys.argv[1]).resolve()
fixtures = root / "tests/fixtures/sdk"


def invoke(project, *args, error=None):
    run = subprocess.run([host, "--sdk-performance", project, sys.executable, *args], capture_output=True, timeout=150)
    if error:
        assert run.returncode != 0 and error in run.stderr, (args, run.stderr)
    else:
        assert run.returncode == 0, (args, run.stderr)
        if run.stdout:
            return json.loads(run.stdout)


def pcm(path, rate):
    with wave.open(str(path), "wb") as file:
        file.setparams((2, 2, rate, 0, "NONE", ""))
        file.writeframes(struct.pack("<4h", -32768, 16384, 8192, -16384))


def float_samples(path):
    data = path.read_bytes()
    assert data[:4] == b"RIFF" and struct.unpack_from("<I", data, 4)[0] == len(data) - 8 and data[8:12] == b"WAVE"
    pos, chunks = 12, {}
    while pos < len(data):
        name, size = struct.unpack_from("<4sI", data, pos)
        chunks[name] = data[pos+8:pos+8+size]
        pos += 8 + size + size % 2
    assert pos == len(data)
    assert struct.unpack_from("<HHIIHH", chunks[b"fmt "]) == (3, 2, 48000, 384000, 8, 32)
    frames, = struct.unpack("<I", chunks[b"fact"])
    return struct.unpack(f"<{frames * 2}f", chunks[b"data"])


with TemporaryDirectory() as temp:
    folder = Path(temp)
    limits = OstfpLimits(max_archive_bytes=64 << 20, max_expanded_bytes=128 << 20, max_members=1024)

    def editions(name):
        fixed = fixtures / name
        draft = migrate_ostfp_to_native_draft(fixed.read_bytes(), limits)
        native = folder / name
        native.write_bytes(migrate_draft_ostfp_to_candidate(draft.output.copy_bytes(), limits).output.copy_bytes())
        return fixed, native

    for project in editions("03-musical-expression.ostfp"):
        original = project.read_bytes()
        lanes = [row["id"] for row in invoke(project, "catalog")["expression"]]
        assert "energy.main" in lanes and "energy.alternate" in lanes
        for tick, expected in [(0, 0.25), (15360, 0.5), (30720, 0.75), (61440, None)]:
            sample = invoke(project, "sample", "energy.main", str(tick))
            assert (sample["value"], sample["atTick"], sample["unit"]) == (expected, tick, "normalized")
        assert invoke(project, "sample", "energy.alternate", "61439")["value"] == 0.5
        invoke(project, "sample", "missing", "0", error=b"SDK.UNRESOLVED_RESOURCE")
        invoke(project, "sample", "energy.main", "-1", error=b"Source Tick")
        assert project.read_bytes() == original

    audio, output = folder / "input.wav", folder / "result.wav"
    pcm(audio, 48000)
    source = audio.read_bytes()
    for project in editions("serial-delay.ostfp"):
        original = project.read_bytes()
        catalog = invoke(project, "catalog")
        assert [row["id"] for row in catalog["dsp"]] == ["delayed-inversion"]
        invoke(project, "render", "delayed-inversion", audio, output, "tail")
        assert float_samples(output) == (0, 0, 0, 0, 2, -1, -0.5, 1)
        # The rendered float file can be used as input again, including peaks above unity.
        next_wave = folder / "second.wav"
        invoke(project, "render", "delayed-inversion", output, next_wave, "tail")
        assert float_samples(next_wave)[-4:] == (-4, 2, 1, -2)
        invoke(project, "render", "delayed-inversion", audio, output, "trim")
        assert float_samples(output) == (0, 0, 0, 0)
        assert project.read_bytes() == original
    saved = output.read_bytes()
    invoke(project, "render", "delayed-inversion", audio, audio, "tail", error=b"different file")
    assert audio.read_bytes() == source
    invoke(fixtures / "04-portable-dsp.ostfp", "render", "portable-chain", audio, output, "tail", error=b"SDK.")
    assert output.read_bytes() == saved
    pcm(audio, 44100)
    invoke(project, "render", "delayed-inversion", audio, output, "tail", error=b"SDK.INVALID_ARGUMENT")
    assert output.read_bytes() == saved
    # Inject a nonfinite sample into a genuine float WAV; a partial render must never replace the destination.
    bad = bytearray(next_wave.read_bytes())
    struct.pack_into("<f", bad, bad.index(b"data") + 8, float("inf"))
    audio.write_bytes(bad)
    invoke(project, "render", "delayed-inversion", audio, output, "tail", error=b"DSP stopped at frame")
    assert output.read_bytes() == saved
print("Verified Source Tick sampling and offline WAV rendering in both OSTFP editions.")
