"""Prepare level-matched, counterbalanced dry listening copies and anonymous score sheets."""
import argparse
from array import array
import csv
import json
import math
from pathlib import Path
import random
import sys
import wave


def pcm(path):
    with wave.open(str(path), "rb") as wav:
        if (wav.getnchannels(), wav.getsampwidth(), wav.getframerate()) != (1, 2, 48000):
            raise ValueError(f"{path}: supply dry 48 kHz mono signed 16-bit PCM")
        samples = array("h", wav.readframes(wav.getnframes()))
    if sys.byteorder != "little":
        samples.byteswap()
    return samples


def active_rms(samples):
    # 50 ms blocks within 35 dB of the loudest block. Silence at phrase ends
    # should not set the listening level. This is RMS matching, not a LUFS meter.
    energies = [sum(v*v for v in samples[i:i+2400]) / len(samples[i:i+2400])
                for i in range(0, len(samples), 2400)]
    peak = max(energies, default=0)
    if not peak:
        raise ValueError("silent excerpt")
    active = [value for value in energies if value >= peak * 10**(-3.5)]
    return math.sqrt(sum(active) / len(active))


def wav_bytes(samples, gain):
    values = array("h", (round(v * gain) for v in samples))
    if sys.byteorder != "little":
        values.byteswap()
    return values.tobytes()


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("first", type=Path)
    parser.add_argument("second", type=Path)
    parser.add_argument("output", type=Path)
    parser.add_argument("songs", nargs="+", help="Matching WAV stems in both source folders")
    parser.add_argument("--listeners", type=int, default=6)
    args = parser.parse_args()
    if args.listeners < 2 or args.output.exists() or len(set(args.songs)) != len(args.songs):
        parser.error("Choose at least two listeners, distinct songs, and a new output folder")
    rng = random.SystemRandom()
    pairs, settings, orders = {}, {}, {}
    for song in args.songs:
        tracks = [pcm(folder / (song + ".wav")) for folder in (args.first, args.second)]
        if len(tracks[0]) != len(tracks[1]):
            parser.error(f"{song}: align both renders to score time zero and the same end")
        gains = [32768 * 10**(-22/20) / active_rms(track) for track in tracks]
        peak = max(max(map(abs, track)) * gain for track, gain in zip(tracks, gains))
        trim = min(1, 32768 * 10**(-1/20) / peak)
        pairs[song] = [wav_bytes(track, gain * trim) for track, gain in zip(tracks, gains)]
        settings[song] = [20 * math.log10(g * trim) for g in gains]
        first = rng.randrange(2)
        order = [(first + i) % 2 for i in range(args.listeners)]
        rng.shuffle(order)
        orders[song] = order
    args.output.mkdir(parents=True)
    key = {}
    for i in range(args.listeners):
        listener = f"listener-{i+1:02}"
        folder = args.output / listener
        folder.mkdir()
        songs = list(args.songs)
        rng.shuffle(songs)
        with (folder / "ratings.csv").open("w", encoding="utf-8-sig", newline="") as sheet:
            writer = csv.writer(sheet)
            writer.writerow(["clip", "自然さ 1-5", "歌詞の明瞭さ 1-5", "フレーズのつながり 1-5", "重大な違和感の時刻・内容"])
            for j, song in enumerate(songs, 1):
                for k, label in enumerate("AB"):
                    take = (orders[song][i] + k) % 2
                    name = f"{j:02}-{label}"
                    with wave.open(str(folder / (name + ".wav")), "wb") as wav:
                        wav.setparams((1, 2, 48000, 0, "NONE", "not compressed"))
                        wav.writeframes(pairs[song][take])
                    key[f"{listener}/{name}"] = [song, ["first", "second"][take]]
                    writer.writerow([name, "", "", "", ""])
    with (args.output / "organizer-only.json").open("w", encoding="utf-8") as f:
        json.dump(dict(sources=[str(args.first), str(args.second)], gain_db=settings, key=key),
                  f, indent=2, ensure_ascii=False)


if __name__ == "__main__":
    main()
