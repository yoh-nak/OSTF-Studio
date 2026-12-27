"""Studio host handoff against the shipped 1.1.29 SDK ZIP, without a checkout."""
import importlib.util
import json
import os
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile
import time

BASE = Path(__file__).resolve().parents[1]
SDK = BASE / "third_party/ostf-sdk/writer-sdk.zip"
FIX = BASE / "tests/fixtures/sdk"
SCRIPT = BASE / "src/ui/sdk_conversion.py"


def load(root):
    shutil.copyfile(SDK, root/"sdk.zip")
    shutil.copyfile(SCRIPT, root/"convert.py")
    shutil.copyfile(BASE/"third_party/ostf-sdk/theory/scale-plan.js", root/"scale-plan.cjs")
    spec = importlib.util.spec_from_file_location("studio_host", root/"convert.py")
    host = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(host)
    sys.path[0] = str(SDK)
    return host


def check_route_menu(host, root):
    """Exercise discovery only. SDK parsing and conversion are tested separately."""
    from ostf_sdk import conversion_worker, render_worker
    from zipfile import ZipFile
    caps = conversion_worker.capabilities(large=True)
    routes = caps["routes"]
    audio = {"wav", "aiff", "flac"}
    def stop(step):
        assert step == "selection"
        return None
    host.wait = stop
    count = 0
    for source in sorted({r["source"] for r in routes}):
        kind, version = source.split("@")
        path = root/("discover."+host.EXT[kind])
        if kind == "ostfp":
            with ZipFile(path, "w") as package:
                package.writestr("manifest.json", json.dumps({"packageVersion":version}))
        elif kind == "ostf":
            path.write_text(json.dumps({"version":version}), encoding="utf8")
        elif kind == "smf":
            path.write_bytes(b"MThd"+(6).to_bytes(4,"big")+int(version).to_bytes(2,"big"))
        elif kind == "midi-events":
            path.write_bytes(b'{"format":1,"ppq":480}')
        elif kind in audio and render_worker.backend() and any(
                r.get("codecInstalled") for r in routes if r["source"] == source):
            import soundfile
            soundfile.write(path,[0.0,0.0],48000,subtype="PCM_16")
        else:
            path.write_bytes(b"{}")
        assert host.source_id(path,path.read_bytes()) == source
        host.main(path)
        menu = json.loads((root/"routes").read_bytes())
        labels = [r.get("displayName",r["target"]) for r in menu]
        assert len(labels) == len(set(labels)), (source,labels)
        for r in routes:
            if r["source"] != source or not r.get("codecInstalled",True):
                continue
            assert any(all(entry.get(key) == value for key,value in r.items()) for entry in menu), r
            count += 1
    print("Available SDK routes in Studio:", count, "of", len(routes))


def check(root):
    host = load(root)
    check_route_menu(host, root)
    original = FIX/"voices.ostf"
    saved_routes = set()

    def run(src, target, name, *, parts="", options=None, decision="save"):
        dest = root/name
        before = src.read_bytes()
        def reply(step):
            if step == "selection":
                routes = json.loads((root/"routes").read_bytes())
                labels = [r.get("displayName", r["target"]) for r in routes]
                assert len(labels) == len(set(labels))
                index = labels.index(target)
                if target.startswith("LibreSVIP / "):
                    assert routes[index]["melodicTrackIds"] == ["lead", "upper", "lower"]
                return dict(index=index, options=options or {}, parts=parts)
            assert step == "decision"
            meta = json.loads((root/"review").read_bytes())
            assert meta["target"] == target.removeprefix("render / ").removeprefix("LibreSVIP / ")
            assert target in ("ostf.theory/1", "SDK scale plan") or meta["status"] == "lossy"
            assert "warnings" in meta
            if decision == "cancel":
                return None
            if decision == "stale":
                src.write_bytes(before + b" ")
            return dict(destination=str(dest))
        host.wait = reply
        host.main(src)
        assert src.read_bytes() == before
        if decision == "cancel":
            assert not dest.exists()
        else:
            assert dest.stat().st_size and json.loads((root/"saved").read_bytes()) == str(dest)
            saved_routes.add((host.source_id(src,before), target))
        return dest

    for kind, version in (("svp","113"),("vsqx","4"),("ustx","0.6")):
        voice = run(original,kind+"@"+version,"out."+kind)
        score = run(voice,"ostf@6.0.0",kind+".ostf")
        assert json.loads(score.read_bytes())["tracks"]
    # Pinned SDK examples/sdk/conversion-host/cases.json selections.
    run(original,"svp@113","default.svp",decision="cancel")
    routes = json.loads((root/"routes").read_bytes())
    for kind, ids, pitches in (("svp@100", ["lead"], [62]),
                               ("vsqx@4", ["upper", "lower"], [65,50]),
                               ("ustx@0.6", ["lead", "upper", "lower"], [62,65,50])):
        label = "LibreSVIP / " + kind
        codec = next((r for r in routes if r.get("displayName") == label), None)
        if not codec or not codec.get("codecInstalled"):
            assert kind == "svp@100" or codec is None
            continue
        ext = kind.split("@")[0]
        print("Checking", label)
        exported = run(original,label,"tracks."+ext,options={"trackIds":ids})
        review = json.loads((root/"review").read_bytes())
        assert review["report"]["tracks"] == len(ids) and review["report"]["notes"] == 8*len(ids)
        assert any(w["code"] == "PRONUNCIATION_LOSS" for w in review["warnings"])
        from libresvip.extension.manager import get_svs_plugin_by_value
        reopened = get_svs_plugin_by_value(ext).load(exported, {})
        assert [t.note_list[0].key_number for t in reopened.track_list] == pitches
        try:
            run(original,label,"missing."+ext,options={"trackIds":["absent"]})
            raise AssertionError("accepted unknown track")
        except ValueError as exc:
            assert "TRACK_ID" in str(exc), exc
        assert not (root/("missing."+ext)).exists()
    lead = run(original,"svp@113","lead.svp",parts="lead",options={"primaryTrackId":"lead"})
    backing = run(original,"svp@113","back.svp",parts="chorus",options={"primaryTrackId":"lead"})
    assert lead.read_bytes()!=backing.read_bytes()
    package = run(original,"ostfp@2.0.0","out.ostfp")
    assert run(package,"ostf@6.0.0","extract.ostf").read_bytes()==original.read_bytes()
    analysis = run(package,"ostf.theory/1","report.json",options={"evidence":"notes"})
    assert len(json.loads(analysis.read_bytes())["windows"])==8
    run(original,"ostf.theory/1","chart.json",options={"evidence":"chart"})
    node = os.environ.pop("OSTF_SDK_NODE", None) or shutil.which("node")
    run(original, "ostf.theory/1", "without-node.json")
    assert all(r["target"] != "SDK scale plan" for r in json.loads((root/"routes").read_bytes()))
    if node:
        os.environ["OSTF_SDK_NODE"] = str(Path(node).resolve(strict=True))
        policy = {"strategy":"smooth", "catalog":[[0,2,3,5,7,9,10], [0,2,3,5,7,8,10]]}
        direct = run(original,"SDK scale plan","plan.json",options=policy)
        packaged = run(package,"SDK scale plan","package-plan.json",options=policy)
        assert direct.read_bytes() == packaged.read_bytes()
        plan = json.loads(direct.read_bytes())
        assert len(plan["chords"]) == len(plan["selections"]) == 2
        assert plan["chords"][0]["comparison"]["adjacent"]
        assert plan["chords"][1]["id"] == "lite.chord.2.1"
        run(original,"SDK scale plan","cancel.json",decision="cancel")
        changed = root/"changed.ostf"
        shutil.copyfile(original,changed)
        try:
            run(changed,"SDK scale plan","stale.json",decision="stale")
            raise AssertionError("accepted stale plan")
        except ValueError as exc:
            assert "PREVIEW_CHANGED" in str(exc), exc
        assert not (root/"stale.json").exists()
        try:
            run(original,"SDK scale plan","invalid.json",options={"strategy":"invalid"})
            raise AssertionError("accepted invalid strategy")
        except ValueError as exc:
            assert "Invalid scale plan options" in str(exc), exc
        assert not (root/"invalid.json").exists()
    run(package,"chordpro@1","song.cho")
    run(package,"ustx@0.6","pkg.ustx")
    menu = json.loads((root/"routes").read_bytes())
    vocal = next(r for r in menu if r["target"] == "ustx@0.6")
    assert vocal["melodicTrackIds"] == ["lead", "upper", "lower"]
    assert "v.lead" in vocal["availableVoiceIds"] and "trackIds" in vocal["selection"]
    # A damaged package must not provide unverified track or voice IDs.
    from zipfile import ZipFile
    damaged = root/"changed.ostfp"
    with ZipFile(package) as source, ZipFile(damaged, "w") as out:
        active = json.loads(source.read("manifest.json"))["score"]["path"]
        for member in source.namelist():
            out.writestr(member, source.read(member) + (b" " if member == active else b""))
    try:
        run(damaged,"svp@113","invalid-package.svp")
        raise AssertionError("accepted a damaged package")
    except ValueError as exc:
        assert "DIGEST" in str(exc), exc
    assert not (root/"invalid-package.svp").exists()
    assert all("melodicTrackIds" not in r for r in json.loads((root/"routes").read_bytes()))
    run(package,"svp@113","pkg-lead.svp",options={"voiceIds":["v.lead"]})
    assert json.loads((root/"review").read_bytes())["report"]["notes"] == 8
    daw = run(original,"dawproject@1.0","song.dawproject",options={"missingVelocity":92})
    run(daw,"ostf@6.0.0","daw.ostf")
    edit = run(FIX/"conversion-arrangement.json","dawproject@1.0","edit.dawproject")
    run(edit,"arrangement@1","model.json")
    bundle = run(edit,"arrangement-zip@1","model.zip")
    run(bundle,"dawproject@1.0","bundle.dawproject")
    midi = run(FIX/"conversion-events.json","smf@1","events.mid")
    run(midi,"midi-events@1","events.json")
    score_midi = run(original,"smf@1","notes.mid")
    run(score_midi,"ostf@6.0.0","notes.ostf")
    run(original,"smf@0","cancel.mid",decision="cancel")
    copy = root/"copied.ostf"
    shutil.copyfile(original,copy)
    try:
        run(copy,"smf@1","stale.mid",decision="stale")
        raise AssertionError("accepted changed input")
    except ValueError as exc:
        assert "PREVIEW_CHANGED" in str(exc), exc
    assert not (root/"stale.mid").exists()
    existing = midi.read_bytes()
    try:
        run(original,"smf@1","events.mid")
        raise AssertionError("overwrote existing file")
    except FileExistsError:
        assert midi.read_bytes()==existing
    try:
        run(FIX/"musicxml/repeat-order.musicxml","ostf@6.0.0","missing-tempo.ostf")
        raise AssertionError("accepted missing tempo")
    except ValueError as exc:
        assert "UNSUPPORTED_FORMAT" in str(exc), exc
    assert not (root/"missing-tempo.ostf").exists()
    score = run(FIX/"musicxml/melody-export.musicxml","ostf@6.0.0","notation.ostf")
    run(score,"musicxml@4.0","copy.musicxml")
    mxl = run(score,"mxl@4.0","copy.mxl")
    run(mxl,"ostf@6.0.0","mxl.ostf")
    from ostf_sdk import conversion_worker, render_worker
    caps = conversion_worker.capabilities(large=True)["routes"]
    if any(r["target"] == "score-pdf@1" and r.get("codecInstalled") for r in caps):
        assert run(FIX/"meadow.ostf","score-pdf@1","copy.pdf").read_bytes().startswith(b"%PDF-")
    if any(r.get("profile") == "pcm-v1" and r["codecInstalled"] for r in caps) and render_worker.backend():
        import wave
        wav = root/"stereo.wav"
        with wave.open(str(wav),"wb") as audio:
            audio.setparams((2,2,48000,0,"NONE",""))
            audio.writeframes(bytes(8192)+bytes([36,13,22,19])+bytes(280000))
        flac = run(wav,"flac@1","out.flac")
        run(flac,"aiff@1","out.aiff")
        offered = host.audio_routes("wav@1",wav.read_bytes())
        assert offered
        for entry in offered:
            print("Checking",entry["target"])
            run(wav,entry["target"],"stereo-copy."+entry["extension"])
        run(wav,"render / wav@1","cancel.wav",decision="cancel")
    if "--all-routes" in sys.argv:
        # Exercise actual preview, acceptance and publication for each worker route.
        # Use the original edition of each fixture. No score version substitution.
        for edition, project, track in (
            ("5.1.0", BASE/"examples/demo-songs/copper-mile.ostfp", None),
            ("5.2.0", FIX.parent/"ostf52/06-plugin-applied-transaction.ostfp", "guitar"),
            ("5.4.0", FIX/"03-musical-expression.ostfp", "lite.melody"),
            ("6.0.0", package, None),
        ):
            score_copy = run(project,"ostf@"+edition,edition+".ostf")
            if edition == "5.4.0":
                repacked = run(score_copy,"ostfp@1.4.0","repacked.ostfp")
                assert run(repacked,"ostf@5.4.0","reopened.ostf").read_bytes() == score_copy.read_bytes()
            for source in (project, score_copy):
                stem = edition+source.suffix
                for target in ("svp@113","vsqx@4","ustx@0.6","smf@0","smf@1","chordpro@1"):
                    kind = target.split("@")[0]
                    options = {"trackIds":[track]} if track and kind in ("svp","vsqx","ustx") else {}
                    run(source,target,stem+"-"+target+"."+host.EXT[kind],options=options)
        run(original,"chordpro@1","direct.cho")
        run(package,"dawproject@1.0","package.dawproject",options={"missingVelocity":92})
        notes0 = run(original,"smf@0","format0.mid")
        run(notes0,"ostf@6.0.0","format0.ostf")
        events0 = run(notes0,"midi-events@1","format0.json")
        run(events0,"smf@0","format0-copy.mid")
        notation = run(score,"ostfp@2.0.0","notation.ostfp")
        run(notation,"musicxml@4.0","notation.musicxml")
        run(notation,"mxl@4.0","notation.mxl")
        if any(r["target"] == "score-pdf@1" and r.get("codecInstalled") for r in caps):
            printable = run(FIX/"meadow.ostf","ostfp@2.0.0","printable.ostfp")
            run(printable,"score-pdf@1","printable.pdf")
        if any(r.get("profile") == "pcm-v1" and r["codecInstalled"] for r in caps):
            import soundfile
            for fmt in ("flac","wav","aiff"):
                pcm = root/("input."+fmt)
                soundfile.write(pcm,[0.0,0.25,-0.5],48000,subtype="PCM_16")
                for other in ("flac","wav","aiff"):
                    if other != fmt:
                        converted = run(pcm,other+"@1",fmt+"-copy."+other)
                        samples, rate = soundfile.read(converted)
                        assert rate == 48000 and samples.tolist() == [0.0,0.25,-0.5]
        expected = {(r["source"], ("LibreSVIP / " if r["source"]=="ostf@6.0.0" and
                     r["target"] in ("svp@100","vsqx@4","ustx@0.6") and "profile" not in r else "") + r["target"])
                    for r in caps if r.get("codecInstalled",True)}
        assert len(expected) == sum(bool(r.get("codecInstalled",True)) for r in caps)
        assert not expected - saved_routes, expected - saved_routes
        print("Converted and saved:",len(expected),"of",len(caps))
    # Also exercise the real process and the two file-based handoffs.
    for name in ("routes","review","saved"):
        (root/name).unlink()
    with subprocess.Popen([sys.executable,"-I","-B","-X","utf8",root/"convert.py",original]) as child:
        try:
            def read(name):
                deadline = time.monotonic()+25
                while not (root/name).exists():
                    assert time.monotonic()<deadline and child.poll() is None, name
                    time.sleep(.05)
                return json.loads((root/name).read_bytes())
            i = next(i for i,r in enumerate(read("routes")) if r["target"]=="smf@1")
            host.publish("selection",dict(index=i,options={}))
            assert read("review")["status"]=="lossy"
            host.publish("decision",dict(destination=str(root/"accepted.mid")))
            assert child.wait(25)==0
            assert (root/"accepted.mid").read_bytes()==score_midi.read_bytes()
        finally:
            if child.poll() is None:
                child.kill()


if __name__ == "__main__":
    with tempfile.TemporaryDirectory() as tmp:
        check(Path(tmp))
