"""Generate the 5.2 A/B demo from the pinned replacement-render example and a measured DSP render."""
import array
import hashlib
import io
import json
import math
import subprocess
import sys
import tempfile
import wave
from pathlib import Path
from zipfile import ZIP_DEFLATED, ZipFile, ZipInfo

ROOT = Path(__file__).resolve().parents[2]
RATE = 24000
BEAT = RATE // 2
NOTES = (60, 62, 63, 67)


def encode(doc):
    return (json.dumps(doc, ensure_ascii=False, indent=2) + "\n").encode("utf8")


def frequency(key):
    return 440 * 2 ** ((key - 69) / 12)


def source_wave():
    pcm = array.array("h")
    for note in NOTES:
        for i in range(BEAT):
            t = i / RATE
            phase = 2 * math.pi * frequency(note) * t
            envelope = min(1, i / 160, (BEAT - i - 1) / 750) * math.exp(-1.6 * t)
            pcm.append(round(9000 * envelope * (math.sin(phase) + 0.27 * math.sin(2*phase) + 0.1 * math.sin(3*phase))))
    if sys.byteorder != "little":
        pcm.byteswap()
    out = io.BytesIO()
    with wave.open(out, "wb") as wav:
        wav.setparams((1, 2, RATE, 0, "NONE", ""))
        wav.writeframes(pcm.tobytes())
    return out.getvalue()


def generate(probe):
    with ZipFile(ROOT / "tests/fixtures/ostf52/11-audio-single-edit-render.ostfp") as fixture:
        score, prod, manifest = (json.loads(fixture.read(p)) for p in ("score.ostf","production.json","manifest.json"))
    raw = source_wave()
    with tempfile.TemporaryDirectory() as tmp:
        source = Path(tmp) / "source.wav"
        rendered = Path(tmp) / "corrected.wav"
        source.write_bytes(raw)
        subprocess.run([str(probe), str(source), "1", "1.5", "64", str(rendered)], check=True)
        wet = rendered.read_bytes()
    title = "Four Notes (Audio Pitch A/B)"
    score["song"]["title"] = manifest["title"] = title
    manifest["projectId"] = "four-notes-pitch-study"
    score["timeline"]["sections"] = [dict(id="A", name="Original", start=0, duration=1920),
                                      dict(id="B", name="Pitch edit", start=1920, duration=1920)]
    tonic = dict(step="C", alter=0)
    score["harmony"]["chords"] = [dict(id="chord-c", label="C", start=0, duration=3840,
                                      root=tonic, intervals=[0, 4, 7])]
    score["harmony"]["scales"] = [dict(id="ionian", label="C Ionian", start=0, duration=3840,
                                      tonic=tonic, intervals=[0, 2, 4, 5, 7, 9, 11])]
    model = prod["audioModel"]
    model["id"] = "phrase-pitch-study"
    model["objects"] = []
    model["representations"] = []
    prod["notes"] = "Listen to bars 1 and 2. The third note moves from E flat 4 to E4."
    payload = {"score.ostf": encode(score)}
    for idx, (tag, data) in enumerate((("original",raw),("corrected",wet))):
        asset, packed, src = prod["assets"][idx], manifest["assets"][idx], model["sources"][idx]
        path = f"assets/{tag}.wav"
        digest = hashlib.sha256(data).hexdigest()
        asset.update(uri=path, sampleRateHz=RATE, frameCount=BEAT*4, byteLength=len(data), sha256=digest)
        packed.update(path=path, sha256=digest, sizeBytes=len(data))
        packed.pop("license", None)
        src["assetSha256"] = digest
        payload[path] = data
        for j, note in enumerate(NOTES):
            model["objects"].append(dict(id=f"{tag}-{j+1}", kind="note",
                sourceRange=dict(sourceId=src["id"], startFrame=j*BEAT, frameCount=BEAT),
                provenance="generated" if idx else "authored", isolation="generated",
                pitch=dict(centerHz=frequency(note + int(idx == 1 and j == 2)))))
    model["editPlans"][0]["operations"][0].update(targetObjectId="original-3", cents=100)
    model["editPlans"][0]["id"] = "raise-third-note"
    render = model["renders"][0]
    render.update(id="corrected-phrase", editPlanId="raise-third-note", engine=dict(id="org.ostf.studio.pitch-probe",version="1.0.0"),
                  notes="Signalsmith Stretch pitch render. Only the third note is shifted.")
    render["inputs"][0]["assetSha256"] = model["sources"][0]["assetSha256"]
    render["output"]["frameCount"] = BEAT*4
    original, corrected = prod["audioRegions"]
    original.update(startTick=1920,durationTicks=1920,sourceFrameCount=BEAT*4)
    corrected.update(startTick=1920,durationTicks=1920,sourceFrameCount=BEAT*4,channelId="corrected-ch")
    prod["audioRegions"].insert(0, dict(original, id="reference",startTick=0,mute=False))
    prod["channels"][1]["name"] = "Original phrase"
    prod["channels"].append(dict(prod["channels"][1],id="corrected-ch",name="Corrected phrase"))
    score_hash = hashlib.sha256(payload["score.ostf"]).hexdigest()
    prod["score"]["sha256"] = manifest["score"]["sha256"] = render["scoreSha256"] = score_hash
    payload["production.json"] = encode(prod)
    manifest["documents"][0]["sha256"] = hashlib.sha256(payload["production.json"]).hexdigest()
    dest = Path(__file__).parent / "four-notes-pitch-study.ostfp"
    with ZipFile(dest,"w") as out:
        for path, data in [("mimetype", b"application/vnd.ostf-project+zip"),("manifest.json",encode(manifest)),*payload.items()]:
            out.writestr(ZipInfo(path), data, compress_type=ZIP_DEFLATED if path.endswith(".wav") else 0)


if __name__ == "__main__":
    generate(Path(sys.argv[1]).resolve())
