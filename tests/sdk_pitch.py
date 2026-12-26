"""Exercise the same WAV adapter used by the pitch piano roll."""
import math
import struct
import subprocess
import sys
import tempfile
import wave
from pathlib import Path


def check(rate, cents, *, channels=1, width=2, count=None, first=137, mute=False, expected=0):
    count = count or rate // 2
    pcm = [round(10000 * math.sin(2 * math.pi * 220 * i / rate)) for i in range(count)]
    if mute:
        pcm[count//3:2*count//3] = [0] * (2*count//3 - count//3)
    with tempfile.TemporaryDirectory() as d:
        src, dst = Path(d)/"in.wav", Path(d)/"out.wav"
        with wave.open(str(src), "wb") as w:
            w.setparams((channels, width, rate, 0, "NONE", ""))
            w.writeframes(b"".join(x.to_bytes(width, "little", signed=True) * channels
                                   for x in [0]*137 + pcm + [0]*9))
        original = src.read_bytes()
        args = [sys.argv[1], "--sdk-note", src, str(first), str(count), str(cents), dst]
        proc = subprocess.run(args, capture_output=True)
        assert src.read_bytes() == original
        assert proc.returncode == expected, (args, proc.stderr, proc.returncode)
        if expected:
            assert not dst.exists()
            return
        hz, windows = map(float, proc.stdout.split())
        assert abs(hz-220) < 0.5 and windows >= 1
        with wave.open(str(dst), "rb") as w:
            assert w.getparams()[:4] == (1, 2, rate, count)
            shifted = struct.unpack(f"<{count}h", w.readframes(count))
        assert shifted[0] == pcm[0] and shifted[-1] == pcm[-1]
        if cents == 0:
            assert list(shifted) == pcm
        else:
            middle = shifted[count//4:3*count//4]
            crossings = [i for i in range(1, len(middle)) if middle[i-1] < 0 <= middle[i]]
            actual = rate * (len(crossings)-1) / (crossings[-1]-crossings[0])
            assert abs(actual / (220 * 2**(cents/1200)) - 1) < .03, actual
        dst.write_bytes(b"existing")
        assert subprocess.run(args).returncode == 3 and dst.read_bytes() == b"existing"


for rate, cents in [(16000, 300), (44100, -300), (48000, 0), (16000, 600), (16000, -600)]:
    check(rate, cents)
for kwargs in [dict(channels=2), dict(width=3), dict(count=32001), dict(count=799),
               dict(first=-1), dict(first=147), dict(mute=True)]:
    check(16000, 100, expected=2, **kwargs)
for rate, cents in [(8000, 100), (96000, 100), (16000, 601), (16000, -601)]:
    check(rate, cents, expected=2)
