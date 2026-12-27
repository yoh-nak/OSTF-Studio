"""One Studio file-copy transaction. The SDK owns parsing and conversion."""
from hashlib import sha256
from io import BytesIO
import json
import os
import tempfile
from pathlib import Path
import struct
import subprocess
import sys
import time
import uuid
from zipfile import ZipFile

ROOT = Path(__file__).resolve().parent
sys.path.insert(0, str(ROOT / "sdk.zip"))

EXT = {"ostf": "ostf", "ostfp": "ostfp", "smf": "mid", "chordpro": "cho",
       "musicxml": "musicxml", "mxl": "mxl", "score-pdf": "pdf", "svp": "svp",
       "vsqx": "vsqx", "ustx": "ustx", "dawproject": "dawproject", "arrangement": "json",
       "arrangement-zip": "zip", "midi-events": "json", "wav": "wav", "aiff": "aiff", "flac": "flac"}


def publish(name, data):
    tmp = ROOT / (name + ".tmp")
    tmp.write_text(json.dumps(data, ensure_ascii=False, indent=2), encoding="utf-8")
    tmp.replace(ROOT / name)


def wait(name):
    until = time.monotonic() + 600
    while time.monotonic() < until:
        if (ROOT / "cancel").exists():
            return None
        if (ROOT / name).exists():
            return json.loads((ROOT / name).read_bytes())
        time.sleep(.1)
    raise ValueError("SDK.TIMEOUT")


def snapshot(path, maximum):
    with path.open("rb") as f:
        data = f.read(maximum + 1)
    if not data or len(data) > maximum:
        raise ValueError("SDK.INPUT_SIZE")
    return data


def source_id(path, data):
    suffix = path.suffix.lower()
    if suffix == ".ostf":
        return "ostf@" + json.loads(data)["version"]
    if suffix == ".ostfp":
        with ZipFile(BytesIO(data)) as z:
            info = z.getinfo("manifest.json")
            if info.file_size > 1 << 20:
                raise ValueError("SDK.MANIFEST_SIZE")
            return "ostfp@" + json.loads(z.read(info))["packageVersion"]
    if suffix in (".mid", ".midi") and data[:4] == b"MThd":
        return "smf@" + str(int.from_bytes(data[8:10], "big"))
    if suffix == ".json":
        model = json.loads(data)
        return "midi-events@1" if "format" in model and "ppq" in model else "arrangement@1"
    return {".dawproject": "dawproject@1.0", ".musicxml": "musicxml@4.0", ".xml": "musicxml@4.0",
            ".mxl": "mxl@4.0", ".svp": "svp@113", ".ustx": "ustx@0.6", ".vsqx": "vsqx@4",
            ".zip": "arrangement-zip@1", ".wav": "wav@1", ".flac": "flac@1",
            ".aif": "aiff@1", ".aiff": "aiff@1"}.get(suffix)


def frame(request, source=b""):
    head = json.dumps(request).encode()
    return struct.pack(">II", len(head), len(source)) + head + source


def unpack(stream):
    stream.seek(0)
    status, n, size = struct.unpack(">III", stream.read(12))
    meta = json.loads(stream.read(n))
    data = stream.read(size)
    if meta.get("v") != 1 or len(data) != size or stream.read(1):
        raise ValueError("SDK.RESPONSE")
    if status not in (0, 1, 6):
        raise ValueError(json.dumps(meta, ensure_ascii=False))
    return meta, data


def audio_routes(src, data):
    """Only decoded stereo at native rate. Do not silently remix or resample."""
    from ostf_sdk import render_worker
    try:
        import soundfile as sf
    except (ImportError, OSError):
        return []
    if sf.__version__ != "0.13.1" or not render_worker.backend():
        return []
    with sf.SoundFile(BytesIO(data)) as audio:
        if audio.format != src.split("@")[0].upper() or audio.channels != 2 or audio.subtype not in (
                "PCM_16", "PCM_24", "PCM_32", "FLOAT") or not 0 < audio.frames <= 4_000_000:
            return []
        rate, count = audio.samplerate, audio.frames
    extensions = {**EXT, "vorbis":"ogg", "opus":"opus", "mp3":"mp3", "aac-m4a":"m4a"}
    routes = []
    for r in render_worker.capabilities()["routes"]:
        if rate not in r["rates"] or not r["values"]:
            continue
        kind = r["target"].split("@")[0]
        quality = 24 if r["unit"] == "bits" else 192
        routes.append(dict(source=src, target="render / " + r["target"], profile="rendered-audio-v1",
                           encoder=r["target"], extension=extensions[kind], rate=rate, frames=count,
                           options=["quality"], unit=r["unit"], values=r["values"],
                           defaultQuality=quality if quality in r["values"] else r["values"][-1]))
    return routes


def render(path, data, route, options):
    from ostf_sdk import render_worker as sdk
    import soundfile as sf
    if set(options) - {"quality"}:
        raise ValueError("SDK.OPTIONS")
    req = dict(v=1, op="preview", rate=route["rate"], frames=route["frames"], target=route["encoder"],
               quality=options.get("quality", route["defaultQuality"]), revision=sha256(data).hexdigest())
    sdk.validate(req)
    output = BytesIO()
    candidate = bytearray()
    decision = None

    def response():
        meta, chunk = unpack(output)
        output.seek(0)
        output.truncate()
        return meta, chunk

    def blocks(source):
        with sf.SoundFile(BytesIO(source)) as audio:
            for at in range(0, req["frames"], sdk.MAX_BLOCK):
                if response()[0]["nextFrame"] != at:
                    raise ValueError("SDK.SEQUENCE")
                block = audio.read(sdk.MAX_BLOCK, dtype="float32", always_2d=True)
                yield frame(dict(v=1, op="block", at=at), block.astype("<f4", copy=False).tobytes())

    def requests():
        nonlocal decision
        yield frame(req)
        yield from blocks(data)
        preview, _ = response()
        if preview["status"] != "lossy" or not 0 < preview["outputBytes"] <= 64 << 20:
            raise ValueError("SDK.RENDER_LIMIT")
        while True:
            yield frame(dict(v=1, op="read", offset=len(candidate)))
            part, chunk = response()
            if part["offset"] != len(candidate):
                raise ValueError("SDK.OFFSET")
            if part.get("complete"):
                break
            if not chunk or len(candidate) + len(chunk) > preview["outputBytes"]:
                raise ValueError("SDK.OUTPUT")
            candidate.extend(chunk)
        if sha256(candidate).hexdigest() != preview["outputSha256"]:
            raise ValueError("SDK.OUTPUT")
        publish("review", preview)
        decision = wait("decision")
        if decision is None:
            yield frame(dict(v=1, op="cancel"))
            return
        current = snapshot(path, 16 << 20)
        if current != data:
            raise ValueError("SDK.PREVIEW_CHANGED")
        yield frame(dict(req, op="acceptLoss"))
        yield from blocks(current)

    class Stream:
        sequence = requests()
        pending = BytesIO()
        problem = None

        def read(self, size):
            if size and self.pending.tell() == len(self.pending.getbuffer()):
                try:
                    self.pending = BytesIO(next(self.sequence))
                except Exception as exc:
                    self.problem = exc
                    raise
            return self.pending.read(size)

    stream = Stream()
    sdk.serve(stream, output)
    if stream.problem:
        raise stream.problem
    status, _ = response()
    if status["status"] == "cancelled":
        return
    if not decision or status["status"] != "ok" or sha256(candidate).hexdigest() != status["outputSha256"]:
        raise ValueError("SDK.UNCONFIRMED")
    save(Path(decision["destination"]), route["extension"], candidate)


# Only this fixed program is evaluated. All score bytes and options are data.
PLAN = r"""
const fs = require("node:fs");
require("./scale-plan.cjs");
const {score, options} = JSON.parse(fs.readFileSync(0, "utf8"));
const {catalog, ...policy} = options;
const api = globalThis.ostfTheory;
const rows = api.planScales(score, policy);
if (!rows.length) throw Error("No chords");
const selections = catalog === undefined ? undefined : api.selectAssignments(score, catalog, policy);
const chords = rows.map(({id, startTick, endTick, choice, reference, saved, action, issues, ranked, proposal}) => {
    const selected = choice && reference && ranked.some(c => c.scale.id === choice.id);
    return {id, startTick, endTick, saved, action, issues, proposal,
            scale: choice && {id:choice.id, root:choice.root, pcs:choice.pcs},
            alternatives:ranked.slice(0,3).map(r => r.scale.id),
            comparison:selected ? api.inspectSelection(rows, id, choice.id) : null};
});
const output = JSON.stringify({chords, selections});
if (Buffer.byteLength(output) > 16*1024*1024) throw Error("Report too large");
process.stdout.write(output);
"""


def scale_plan(node, data, options):
    from ostf_sdk import open_project, OstfpLimits
    project = open_project(data, OstfpLimits(64 << 20, 4096, 128 << 20))
    core = getattr(project, "score", project)
    raw = core.original.copy_bytes()
    if core.version != "6.0.0" or len(raw) > 16 << 20:
        raise ValueError("Expected Core 6.0.0 up to 16 MiB")
    score = json.loads(raw)
    if "clipChoices" in score:
        raise ValueError("Scale planning does not support Clip Choices")
    env = {k: v for k, v in os.environ.items() if not k.upper().startswith("NODE_")}
    result = subprocess.run([node, "--input-type=commonjs", "-e", PLAN], cwd=ROOT, env=env,
                            input=json.dumps(dict(score=score, options=options), allow_nan=False).encode(),
                            capture_output=True, timeout=45, creationflags=getattr(subprocess, "CREATE_NO_WINDOW", 0))
    if result.returncode:
        reason = next((line for line in result.stderr.decode(errors="replace").splitlines()
                       if line.startswith(("RangeError:", "TypeError:", "Error:"))), "SDK.SCALE_PLAN")
        raise ValueError(reason[:512])
    report = json.loads(result.stdout)
    report.update(scoreSha256=sha256(raw).hexdigest(), options=options)
    return report


def describe_vocal_inputs(sdk, src, data, routes):
    """Offer selection hints only. The SDK validates the user's actual request."""
    vocal = [r for r in routes if r["extension"] in ("svp", "vsqx", "ustx")]
    if not vocal:
        return
    if src.startswith("ostfp@"):
        extract = next((r for r in routes if r.get("profile") == "extract-score-v1"), None)
        if not extract:
            return
        # Use the same digest-checked active score as the conversion worker.
        # Bound this extra work independently of the large media routes.
        try:
            _, data = sdk.prepare(dict(source=src, target=extract["target"]), data)
        except Exception:
            # Optional inspection must not prevent other routes or their diagnostics.
            return
    score = json.loads(data)
    tracks = score.get("tracks")
    if not isinstance(tracks, list):
        return
    def valid_id(row):
        return (isinstance(row, dict) and isinstance(row.get("id"), str)
                and 0 < len(row["id"]) <= 512 and row["id"].isprintable())

    ids = [t["id"] for t in tracks if valid_id(t) and t.get("trackType") == "melodic"]
    lyrics = score.get("lyrics")
    voices = lyrics.get("voices") if isinstance(lyrics, dict) else None
    voice_ids = [v["id"] for v in voices if valid_id(v)] if isinstance(voices, list) else []
    for route in vocal:
        route["melodicTrackIds"] = ids[:128]
        route["melodicTrackCount"] = len(ids)
        if route.get("profile") == "voices-v1":
            route["selection"] = ["trackIds", "voiceIds"]
            route["availableVoiceIds"] = voice_ids[:128]
            route["voiceCount"] = len(voice_ids)


def main(path):
    if sys.version_info < (3, 11):
        raise ValueError("Python 3.11+ required")
    # The SDK resolves its private native backend beside _clip_warp.py.
    # Stage only this module from the trusted bundle, never from the input ZIP.
    native = ROOT / "native"
    if path.suffix.lower() in (".json", ".zip") and native.is_dir():
        import ostf_sdk
        try:
            with ZipFile(ROOT / "sdk.zip") as bundle:
                (native / "_clip_warp.py").write_bytes(bundle.read("ostf_sdk/_clip_warp.py"))
            ostf_sdk.__path__.insert(0, str(native))
        except OSError:
            pass  # SDK capabilities still offer the original rate-only route.
    from ostf_sdk import conversion_worker as sdk
    stream = BytesIO()
    sdk.serve(BytesIO(frame(dict(v=1, op="capabilities"))), stream, large=True)
    caps, _ = unpack(stream)
    data = snapshot(path, caps["maxBytes"])
    src = source_id(path, data)
    routes = []
    track_exports = []
    for item in caps["routes"]:
        target = item["target"].split("@")[0]
        if item["source"] != src or target not in EXT or item["maxInputBytes"] < len(data):
            continue
        route = dict(item, extension=EXT[target])
        # Core 6 offers both voices-v1 and a separate track-based codec for
        # VSQX and USTX. Keep SDK target IDs intact for preview and acceptance.
        if src == "ostf@6.0.0" and item["target"] in ("svp@100", "vsqx@4", "ustx@0.6") and "profile" not in item:
            if not item.get("codecInstalled") and target != "svp":
                continue
            route.update(displayName=f"LibreSVIP / {item['target']}", codec=caps["codec"],
                         maxTracks=caps["maxTracks"], meter=caps["meter"], constantTempo=caps["constantTempo"])
            track_exports.append(route)
        else:
            routes.append(route)
    routes.extend(track_exports)
    describe_vocal_inputs(sdk, src, data, routes)
    if src in ("wav@1", "aiff@1", "flac@1") and len(data) <= 16 << 20:
        routes.extend(audio_routes(src, data))
    if src in ("ostf@6.0.0", "ostfp@2.0.0") and len(data) <= 64 << 20:
        routes.append(dict(source=src, target="ostf.theory/1", extension="json", report=True,
                           options=["startTick", "endTick", "windowTicks", "trackId", "evidence", "limit"],
                           evidence=["notes", "chart"], maxWindows=4096))
        node = Path(os.environ.get("OSTF_SDK_NODE", ""))
        if node.is_absolute() and node.is_file() and (ROOT / "scale-plan.cjs").is_file():
            routes.append(dict(source=src, target="SDK scale plan", extension="json", report=True,
                               options=["target", "strategy", "approach", "mode", "adherence", "lockExisting",
                                        "allowExpressive", "styleWeights", "catalog"],
                               strategy=["balanced", "smooth", "tension"], approach=["chord", "key", "performance"],
                               maxChords=4096, maxScoreMiB=16, clipChoices=False))
    if not routes:
        raise ValueError("SDK.UNSUPPORTED_FORMAT_OR_SIZE / " + str(src))
    publish("routes", routes)
    selection = wait("selection")
    if selection is None:
        return
    route = routes[selection["index"]]
    options = selection["options"]
    if not isinstance(options, dict):
        raise ValueError("SDK.OPTIONS")
    if route.get("profile") == "rendered-audio-v1":
        return render(path, data, route, options)
    if route.get("report"):
        if route["target"] == "SDK scale plan":
            report = scale_plan(node, data, options)
            rows = report["chords"]
            summary = dict(chords=len(rows), firstChord=rows[0], scoreSha256=report["scoreSha256"],
                           withIssues=sum(bool(r["issues"]) for r in rows))
        else:
            from ostf_theory import analyze
            report = analyze(dict(options, version="ostf.theory/1", op="project"), project=data)
            summary = dict(windows=len(report["windows"]), scales=report["scales"],
                           firstWindow=report["windows"][:1], sha256=report["sha256"])
        publish("review", dict(source=src, target=route["target"], warnings=[], **summary))
        choice = wait("decision")
        if choice is None:
            return
        if snapshot(path, 64 << 20) != data:
            raise ValueError("SDK.PREVIEW_CHANGED")
        save(Path(choice["destination"]), "json", json.dumps(report, ensure_ascii=False).encode())
        return
    req = dict(v=1, op="preview", source=src, target=route["target"], options=options)
    if "trackIds" in options:
        req["trackIds"] = options.pop("trackIds")
    if route.get("profile") == "voices-v1":
        options["profile"] = "voices-v1"
        if selection.get("parts"):
            options["parts"] = selection["parts"]
    if route.get("profile") == "package-score-v1":
        options.setdefault("projectId", "project-" + uuid.uuid4().hex)

    # The SDK reads the decision only after emitting its complete preview.
    # Hold the candidate in this same worker until the user explicitly accepts.
    response = BytesIO()

    class Input:
        incoming = BytesIO(frame(req, data))
        destination = None
        candidate = None

        def read(self, n):
            if n and self.incoming.tell() == len(self.incoming.getbuffer()):
                meta, self.candidate = unpack(response)
                if meta["status"] != "lossy":
                    raise ValueError("SDK.PREVIEW")
                response.seek(0)
                response.truncate()
                publish("review", meta)
                choice = wait("decision")
                if choice:
                    self.destination = Path(choice["destination"])
                    if self.destination.suffix.lower() != "." + route["extension"]:
                        raise ValueError("SDK.EXTENSION")
                    current = snapshot(path, route["maxInputBytes"])
                    self.incoming = BytesIO(frame(dict(req, op="acceptLoss"), current))
                else:
                    self.incoming = BytesIO(frame(dict(v=1, op="cancel")))
            return self.incoming.read(n)

    reader = Input()
    sdk.serve(reader, response, large=True)
    meta, final = unpack(response)
    if meta["status"] == "cancelled":
        return
    if meta["status"] != "ok" or not final or final != reader.candidate or (ROOT / "cancel").exists():
        raise ValueError("SDK.UNCONFIRMED")
    save(reader.destination, route["extension"], final)


def save(destination, extension, data):
    if destination.suffix.lower() != "." + extension:
        raise ValueError("SDK.EXTENSION")
    if (ROOT / "cancel").exists():
        return
    # Only publish a fully written file. Never replace an existing destination.
    with tempfile.NamedTemporaryFile(dir=destination.parent, delete=False) as out:
        tmp = Path(out.name)
        try:
            out.write(data)
            out.close()
            if (ROOT / "cancel").exists():
                return
            if os.name == "nt":
                os.rename(tmp, destination)
            else:
                os.link(tmp, destination)
        finally:
            out.close()
            tmp.unlink(missing_ok=True)
    publish("saved", str(destination))


if __name__ == "__main__":
    try:
        main(Path(sys.argv[1]))
    except Exception as exc:
        publish("error", str(exc)[:4096] or type(exc).__name__)
        sys.exit(1)
