"""Exercise the native singer with two tuning songs. Keep final listening songs sealed."""
from array import array
import copy
import json
import math
from pathlib import Path
import subprocess
import sys
import tempfile
import unicodedata
import wave


def render(score, tag, from_tick=None):
    source = scratch / (tag + ".ostf")
    dest = scratch / (tag + ".wav")
    source.write_text(json.dumps(score, ensure_ascii=False), encoding="utf-8")
    args = [exe, "--render-score", source, dest]
    if from_tick is not None:
        args.append(str(from_tick))
    subprocess.run(args, check=True)
    with wave.open(str(dest), "rb") as wav:
        assert (wav.getframerate(), wav.getsampwidth(), wav.getnchannels()) == (48000, 2, 1)
        samples = array("h", wav.readframes(wav.getnframes()))
    if sys.byteorder != "little":
        samples.byteswap()
    assert 2000 < max(map(abs, samples)) < 32767, tag
    return samples


def rms(values):
    return math.sqrt(sum(v*v for v in values) / len(values))


def pickup_score(name):
    score = json.loads((fixtures / (name + ".ostf")).read_text(encoding="utf-8"))
    units = score["lyrics"]["units"]
    if name == "glass":
        units[-1]["text"] = "そー"
    else:
        units[-3]["text"], units[-2]["text"] = "し", "ろ"
    score["lyrics"]["phrases"][0]["text"] = "".join(u["text"] for u in units)
    return score, -1 if name == "glass" else -3


def check_pickup(name):
    score, index = pickup_score(name)
    note = score["tracks"][0]["clips"][0]["notes"][index]
    tempo = score["timeline"]["tempoChanges"][0]["bpm"]
    beat = round(48000 * note["start"] * 60 / (tempo * score["ppq"]))
    samples = render(score, name + "-pickup")
    hiss = samples[beat-1920:beat-240]
    assert rms(hiss) > 70 and sum((a < 0) != (b < 0) for a,b in zip(hiss,hiss[1:])) > len(hiss)*.12
    target = 440 * 2**((note["pitch"]-69)/12)
    assert abs(1200 * math.log2(measured_pitch(samples[beat+480:beat+1920], target) / target)) < 100
    clip = score["tracks"][0]["clips"][0]
    unit = score["lyrics"]["units"][index]["id"]
    symbols = ("s", "o") if name == "glass" else ("ɕ", "i")
    start, duration = note["start"], note["duration"]
    clip["vocalPerformances"] = [{"id": "perf", "voiceId": "voice", "noteIds": [note["id"]],
        "phonemeEvents": [{"id": f"ph{i+1}", "unitId": unit, "noteId": note["id"],
            "alphabet": "ipa", "symbol": symbol} for i, symbol in enumerate(symbols)]}]
    consonant, vowel = clip["vocalPerformances"][0]["phonemeEvents"]
    for split in (120, 240):
        consonant.update(start=start, duration=split)
        vowel.update(start=start+split, duration=duration-split)
        authored = render(score, f"{name}-phonemes-{split}")
        assert not any(authored[beat-1920:beat]), name
        boundary = beat + round(split * 60 * 48000 / (tempo * score["ppq"]))
        before = authored[boundary-1200:boundary-240]
        assert rms(before) > 45 and sum((a<0) != (b<0) for a,b in zip(before,before[1:])) > len(before)*.12
        assert abs(1200*math.log2(measured_pitch(authored[boundary+480:boundary+1920],target)/target)) < 100
    # Accent the written hiss without carrying the change into the vowel.
    perf = clip["vocalPerformances"][0]
    perf["techniques"] = [{"id":"consonant-accent", "kind":"accent", "targetNoteId":note["id"],
                           "start":start, "duration":consonant["duration"], "intensity":1}]
    accented = render(score,name+"-consonant-accent")
    attack = slice(beat+240,beat+1440)
    assert rms(accented[attack]) > 1.20*rms(authored[attack])
    assert accented[:beat-1] == authored[:beat-1] and accented[boundary+700:] == authored[boundary+700:]
    del perf["techniques"]
    # Unit-only references resolve within the same voice and clip. Unsupported
    # alphabets use the usual on-beat CV, reserving the rest for the performer.
    for ph in (consonant, vowel):
        del ph["noteId"]
    assert render(score, name+"-unit-refs") == authored
    consonant["alphabet"] = "other"
    fallback = render(score, name+"-unknown-alphabet")
    assert not any(fallback[beat-1920:beat]) and fallback != authored
    consonant["alphabet"] = "ipa"
    for lead in (64, 96):
        consonant.update(start=start-lead, duration=lead)
        vowel.update(start=start, duration=duration)
        pickup = render(score, f"{name}-written-pickup-{lead}")
        first = beat - round(lead * 60 * 48000 / (tempo * score["ppq"]))
        assert not any(pickup[first-480:first-1])
        assert rms(pickup[first+96:beat-96]) > 70
        assert abs(1200*math.log2(measured_pitch(pickup[beat+480:beat+1920],target)/target)) < 100
    # An authored pickup longer than the rest must not displace the previous note.
    consonant.update(start=start-480, duration=480)
    assert render(score, name+"-occupied-pickup") == fallback


def measured_pitch(samples, expected):
    # Search for a periodic peak near the written pitch on a sustained vowel.
    # A weak match (including a missing fundamental / silent section) fails too.
    block = samples[::4]
    lags = range(round(12000 / expected / 1.18), round(12000 / expected * 1.18) + 1)
    def correlation(lag):
        a, b = block[:-lag], block[lag:]
        return sum(x*y for x, y in zip(a, b)) / max(1, math.sqrt(sum(x*x for x in a)*sum(y*y for y in b)))
    lag = max(lags, key=correlation)
    assert correlation(lag) > .65
    return 12000 / lag


def exercise(name, index, alternate_reading):
    score = json.loads((fixtures / (name + ".ostf")).read_text(encoding="utf-8"))
    original = render(score, name)
    # The exact same saved bytes and canonically equivalent lyrics must both sing identically.
    assert original == render(score, name+"-again")
    normalized = json.loads(unicodedata.normalize("NFC", json.dumps(score, ensure_ascii=False)))
    assert original == render(normalized, name+"-nfc")
    clip = score["tracks"][0]["clips"][0]
    notes = clip["notes"]
    bpm = score["timeline"]["tempoChanges"][0]["bpm"]
    sample_at = lambda tick: round(tick * 60 * 48000 / bpm / score["ppq"])
    note = notes[index]
    centre = sample_at(note["start"] + note["duration"] * .52)
    window = slice(centre, centre+1800)
    assert len(original) == math.ceil((sum((notes[-1]["start"], notes[-1]["duration"])) /
                                        score["ppq"] * 60/bpm + .25) * 48000)
    # Both test words have four morae; the っ between the first vowel and s/sh
    # has 0.48 of a mora. Exclude the splice and the following CV attack.
    geminate = next((n for n, u in zip(notes, score["lyrics"]["units"]) if "っ" in u["text"]))
    edge = lambda weight: sample_at(geminate["start"] + geminate["duration"]*weight/3.48)
    hiss = original[edge(1)+576:edge(1.48)-576]
    assert rms(hiss) > 40 and sum((a<0) != (b<0) for a,b in zip(hiss,hiss[1:])) > len(hiss)*.12
    edited = copy.deepcopy(score)
    edited["lyrics"]["units"][index]["pronunciation"] = alternate_reading
    assert original[window] != render(edited, name+"-lyric")[window]
    target = 440 * 2**((note["pitch"]-69)/12)
    before = measured_pitch(original[window], target)
    edited = copy.deepcopy(score)
    edited["tracks"][0]["clips"][0]["notes"][index]["pitch"] += 2
    after = measured_pitch(render(edited, name+"-pitch")[window], target * 2**(2/12))
    assert abs(1200*math.log2(after/before)-200) < 85, (name, before, after)
    edited = copy.deepcopy(score)
    last = edited["tracks"][0]["clips"][0]["notes"][-1]
    last["duration"] -= 240
    edited["lyrics"]["units"][-1]["duration"] -= 240
    shortened = render(edited, name+"-short")
    assert abs(len(original) - len(shortened) - sample_at(240)) <= 1
    assert not any(shortened[-4800:])
    edited = copy.deepcopy(score)
    edited["tracks"][0]["clips"][0]["vocalPerformances"] = [{
        "id":"perf", "voiceId":"voice", "noteIds":[note["id"]], "techniques":[{
            "id":"vib", "kind":"vibrato", "targetNoteId":note["id"], "intensity":1.0,
            "start":note["start"], "duration":note["duration"]}]}]
    expressed = render(edited, name+"-delivery")
    assert original[window] != expressed[window]
    gesture = edited["tracks"][0]["clips"][0]["vocalPerformances"][0]["techniques"][0]
    split = note["duration"] // 2
    gesture.update(start=note["start"] + split, duration=note["duration"] - split)
    late = render(edited, name+"-late-vibrato")
    boundary = sample_at(gesture["start"])
    assert late[:boundary-48] == original[:boundary-48]
    assert expressed[:boundary-48] != original[:boundary-48]
    assert late[boundary+960:boundary+3000] != original[boundary+960:boundary+3000]
    gestures = edited["tracks"][0]["clips"][0]["vocalPerformances"][0]["techniques"]
    extras = [dict(gesture, id=kind, kind=kind, start=note["start"], duration=note["duration"], intensity=.85)
              for kind in ("accent", "scoop", "fall")]
    gestures.extend(extras)
    combined = render(edited, name+"-combined")
    gestures.reverse()
    assert combined == render(edited, name+"-reordered")
    for tech in gestures:
        depth = tech["intensity"]
        tech["intensity"] = 0
        assert combined != render(edited, name+"-without-"+tech["kind"])
        tech["intensity"] = depth
    gestures[:] = [gesture]
    gesture.update(start=note["start"]+note["duration"], duration=split)
    assert original == render(edited, name+"-outside-vibrato")
    for kind in ("accent", "scoop", "fall"):
        gesture.update(kind=kind, start=note["start"]+note["duration"], duration=split)
        assert original == render(edited, name+"-outside-"+kind)
        gesture.update(start=note["start"]+split, duration=split//2)
        partial = render(edited, name+"-partial-"+kind)
        assert partial[:boundary-48] == original[:boundary-48]
        finish = sample_at(gesture["start"]+gesture["duration"])
        if kind == "accent":
            onset = slice(boundary+960,boundary+2400)
            assert rms(partial[onset]) > 1.12*rms(original[onset])
            assert partial[finish+48:] == original[finish+48:]
        else:
            start = boundary+480 if kind == "scoop" else finish-2160
            sounding = slice(start,start+1440)
            cents = 1200*math.log2(measured_pitch(partial[sounding],target)/measured_pitch(original[sounding],target))
            assert cents < -20, (name,kind,cents)
            restored = slice(finish+1440,finish+2880)
            assert abs(1200*math.log2(measured_pitch(partial[restored],target)/measured_pitch(original[restored],target))) < 45
    # Keep the audible note length constant by rewriting only the ticks after
    # a tempo change. The downward inflection must still arrive before note-off.
    note_end = sample_at(note["start"] + note["duration"])
    release = slice(note_end-2160,note_end-720)
    def tail_cents(falling,straight):
        return 1200*math.log2(measured_pitch(falling[release],target)/measured_pitch(straight[release],target))
    gesture.update(kind="fall",start=note["start"],duration=note["duration"],intensity=.85)
    reference = tail_cents(render(edited,name+"-fixed-fall"),original)
    assert reference < -50
    for scale in (2.,.5):
        varied = copy.deepcopy(edited)
        varied_clip = varied["tracks"][0]["clips"][0]
        delta = round((scale-1)*(note["duration"]-split))
        varied["timeline"]["tempoChanges"].append({"at":note["start"]+split,"bpm":bpm*scale})
        technique = varied_clip["vocalPerformances"][0]["techniques"][0]
        for entry in (varied_clip["notes"][index],varied["lyrics"]["units"][index],varied["lyrics"]["phrases"][0],technique):
            entry["duration"] += delta
        falling = render(varied,f"{name}-tempo-{scale}-fall")
        technique["intensity"] = 0
        straight = render(varied,f"{name}-tempo-{scale}-straight")
        assert abs(len(straight)-len(original)) <= 1
        # The held vowel should carry through the tempo boundary without a new attack.
        level_before = rms(straight[boundary-480:boundary])
        assert .5 < rms(straight[boundary:boundary+480])/level_before < 2.
        prior_step = max(abs(straight[i]-straight[i-1]) for i in range(boundary-960,boundary))
        assert abs(straight[boundary]-straight[boundary-1]) < 2*prior_step
        delta_cents = tail_cents(falling,straight)
        assert abs(delta_cents-reference) < 45, (name,scale,reference,delta_cents)
        change = varied["timeline"]["tempoChanges"][1]["at"]
        start = change+48
        seek = change+96
        technique.update(kind="accent",start=start,duration=min(384,varied_clip["notes"][index]["duration"]-split-48),intensity=1)
        continuous = render(varied,f"{name}-tempo-{scale}-accent")
        accent = render(varied,f"{name}-tempo-{scale}-accent-seek",seek)
        technique["intensity"] = 0
        plain = render(varied,f"{name}-tempo-{scale}-plain-seek",seek)
        resume = boundary+round(sample_at(96)/scale)
        expected = rms(continuous[resume+480:resume+1440])/rms(straight[resume+480:resume+1440])
        heard = rms(accent[480:1440])/rms(plain[480:1440])
        assert expected > 1.07 and abs(20*math.log10(heard/expected)) < .20, (name,scale,heard,expected)
    edited = copy.deepcopy(score)
    gap = next(a["start"]+a["duration"] for a,b in zip(notes, notes[1:]) if b["start"]-a["start"]-a["duration"] >= 240)
    marker = {"id":"breath", "kind":"inhale", "start":gap+100, "duration":110, "intensity":.65}
    perf = {"id":"breathing", "voiceId":"voice", "breathEvents":[marker]}
    edited["tracks"][0]["clips"][0]["vocalPerformances"] = [perf]
    inhaled = render(edited, name+"-inhale")
    lo, hi = sample_at(marker["start"]), sample_at(marker["start"]+marker["duration"])
    assert inhaled[:lo-1] == original[:lo-1] and inhaled[hi+1:] == original[hi+1:]
    assert rms(inhaled[lo:hi]) > 80 and not any(original[lo:hi])
    marker["kind"] = "exhale"
    exhaled = render(edited, name+"-exhale")
    mid = (lo+hi)//2
    assert rms(exhaled[lo:mid]) > rms(inhaled[lo:mid]) and rms(exhaled[mid:hi]) < rms(inhaled[mid:hi])
    marker["intensity"] = 0
    assert original == render(edited, name+"-no-breath")
    print(f"{name}: geminate {20*math.log10(rms(hiss)/32768):.1f} dBFS, pitch {before:.1f} -> {after:.1f} Hz")


if __name__ == "__main__":
    exe, fixtures = map(Path, sys.argv[1:])
    with tempfile.TemporaryDirectory() as temp:
        scratch = Path(temp)
        exercise("glass", -1, "あー")
        exercise("wind", -1, "あー")
        for name in ("glass", "wind"):
            check_pickup(name)
