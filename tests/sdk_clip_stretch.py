"""Check Studio's optional private SDK backend in a fresh conversion process."""
import base64
import hashlib
from io import BytesIO
import json
import math
from pathlib import Path
import shutil
import struct
import subprocess
import sys
import tempfile
import time
import wave
from zipfile import ZipFile

BASE = Path(__file__).resolve().parents[1]


def exercise(root, module, shift, preserve, archived=False):
    shutil.copyfile(BASE/"third_party/ostf-sdk/writer-sdk.zip", root/"sdk.zip")
    shutil.copyfile(BASE/"src/ui/sdk_conversion.py", root/"convert.py")
    if module:
        (root/"native").mkdir()
        shutil.copy(module, root/"native")
    # Same arrangement shape as SDK test_conversion_worker.wave_model.
    model = json.loads((BASE/"tests/fixtures/sdk/conversion-arrangement.json").read_bytes())
    buf = BytesIO()
    with wave.open(buf, "wb") as out:
        out.setparams((1, 2, 24000, 0, "NONE", ""))
        out.writeframes(b"".join(struct.pack("<h", round(8192*math.sin(2*math.pi*440*i/24000)))
                                 for i in range(12000)))
    model["assets"]["audio/test.wav"] = base64.b64encode(buf.getvalue()).decode()
    clip = model["project"][2][-1][2][0][2][0][2][0][2][0]
    clip[1] = dict(time="0", duration="1.5", contentTimeUnit="seconds", playStart="0")
    clip[2] = [["Audio", dict(channels="1", sampleRate="24000", duration="0.5"),
                [["File", dict(path="audio/test.wav"), []]]]]
    model["project"][2][2][2][0][1]["contentType"] = "audio"
    edit = dict(clip=0, sourceSha256=hashlib.sha256(buf.getvalue()).hexdigest(),
                warp=dict(cycleBeats=1.5, preservePitch=preserve))
    if shift:
        edit["pitchRanges"] = [dict(start=0, end=1, semitones=shift)]
    src = root/"arrangement.json"
    if archived:
        src = src.with_suffix(".zip")
        with ZipFile(src, "w") as archive:
            for name, encoded in model["assets"].items():
                data = base64.b64decode(encoded)
                model["assets"][name] = hashlib.sha256(data).hexdigest()
                archive.writestr(name, data)
            archive.writestr("arrangement.json", json.dumps(model).encode())
    else:
        src.write_bytes(json.dumps(model).encode())
    original = src.read_bytes()
    dest = root/"converted.dawproject"

    def send(name, obj):
        tmp = root/"message.tmp"
        tmp.write_bytes(json.dumps(obj).encode())
        tmp.replace(root/name)

    def read(name):
        limit = time.monotonic()+45
        while not (root/name).exists():
            if (root/"error").exists():
                raise AssertionError((root/"error").read_text(encoding="utf8"))
            assert time.monotonic() < limit and worker.poll() is None, name
            time.sleep(.05)
        return json.loads((root/name).read_bytes())

    with subprocess.Popen([sys.executable, "-I", "-B", "-X", "utf8", root/"convert.py", src]) as worker:
        try:
            routes = read("routes")
            index = next(i for i,r in enumerate(routes) if r["target"] == "dawproject@1.0")
            assert routes[index]["preservePitch"] == routes[index]["pitchRanges"] == bool(module)
            send("selection", dict(index=index, options=dict(renderClips=[edit])))
            if not module and preserve:
                assert "STRETCH_REQUIRED" in read("error")
                assert worker.wait(10) != 0 and not dest.exists()
                return
            report = read("review")["report"]["renderedClips"][0]
            assert report["frames"] == 18000 and report["pitchRanges"] == int(bool(shift))
            assert report["nativeStretch"] == report["pitchPreserved"] == preserve
            send("decision", dict(destination=str(dest)))
            assert worker.wait(15) == 0 and src.read_bytes() == original
        finally:
            if worker.poll() is None:
                worker.kill()

    with ZipFile(dest) as package:
        audio, = [package.read(n) for n in package.namelist() if n.endswith(".wav")]
    assert hashlib.sha256(audio).hexdigest() == report["sha256"]
    with wave.open(BytesIO(audio)) as sound:
        assert sound.getparams()[:4] == (1,3,24000,18000)
        sound.setpos(3000)
        data = sound.readframes(12000)
    samples = [int.from_bytes(data[i:i+3],"little",signed=True) for i in range(0,len(data),3)]
    expected = 440 * (2**(shift/12) if preserve else 2/3)
    hz = 2 * sum(a <= 0 < b for a,b in zip(samples,samples[1:]))
    assert abs(hz-expected) < 8, (expected,hz)
    print("Measured", hz, "Hz", "expected", expected)


if __name__ == "__main__":
    library = Path(sys.argv[1]).resolve(strict=True)
    for args in [(None,0,False), (None,0,True), (library,0,True), (library,12,True), (library,12,True,True)]:
        with tempfile.TemporaryDirectory() as folder:
            exercise(Path(folder), *args)
