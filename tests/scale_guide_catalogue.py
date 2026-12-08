"""Check Scale Guide's interval data and optionally compare the original Max for Live device."""

import argparse
import gzip
import io
import json
from pathlib import Path
import re


ROOT = Path(__file__).resolve().parents[1]
GUIDE = ROOT / "src/plugins/tools/scale-guide/ScaleGuide.html"
MAJOR = (0, 2, 4, 5, 7, 9, 11)
ACCIDENTALS = {"": 0, "♮": 0, "♭": -1, "♯": 1, "𝄫": -2, "𝄪": 2}
JSON_STRING = rb'"(?:[^"\\]|\\.)*"'


def read_reference(path):
    if path.suffix.lower() != ".amxd":
        return path.read_text(encoding="utf-8")
    if path.stat().st_size > 8 * 1024 * 1024:
        raise ValueError("Reference device exceeds 8 MiB")
    device = path.read_bytes()
    url = re.search(rb'"url"\s*:\s*("(?:data:text/html)[^"\\]*(?:\\.[^"\\]*)*")', device)
    if url is None:
        raise ValueError("Reference has no embedded HTML URL")
    script = json.loads(url[1]).split(",", 1)[1].encode()
    wrapper = re.search(rb"\blet x=(" + JSON_STRING + rb"),a=(" + JSON_STRING + rb")", script)
    if wrapper is None:
        raise ValueError("Reference does not contain Scale Cheat Sheet's basE91 wrapper")
    payload, alphabet = (json.loads(value) for value in wrapper.groups())
    if len(set(alphabet)) != 91:
        raise ValueError("Invalid basE91 alphabet")
    symbols = {char: index for index, char in enumerate(alphabet)}
    output = bytearray()
    queue = bits = 0
    first = None
    for char in payload:
        try:
            symbol = symbols[char]
        except KeyError as exc:
            raise ValueError("Invalid basE91 payload") from exc
        if first is None:
            first = symbol
            continue
        value = first + 91 * symbol
        queue |= value << bits
        bits += 13 if (value & 8191) > 88 else 14
        while bits >= 8:
            output.append(queue & 255)
            queue >>= 8
            bits -= 8
        first = None
    if first is not None:
        output.append((queue | first << bits) & 255)
    with gzip.GzipFile(fileobj=io.BytesIO(output)) as stream:
        html = stream.read(1024 * 1024 + 1)
    if len(html) > 1024 * 1024:
        raise ValueError("Decoded reference exceeds 1 MiB")
    return html.decode("utf-8")


def catalogue(html):
    data = json.loads(re.search(r'<script id="data" type="application/json">(.*?)</script>', html, re.S)[1])
    scales = {scale["id"]: scale for scale in data["scales"]}
    assert len(scales) == len(data["scales"]), "Duplicate catalogue ID"
    return scales, data["genres"]


def verify_theory(scales, genres):
    for scale in scales.values():
        intervals, degrees = scale["intervals"], scale["degrees"]
        assert intervals[0] == 0 and intervals == sorted(set(intervals)), scale["name"]
        assert intervals[-1] < 12 and len(intervals) == len(degrees), scale["name"]
        assert set(scale["genres"]) <= set(genres), scale["name"]
        for semitones, degree in zip(intervals, degrees):
            match = re.fullmatch(r"([♮♭♯𝄫𝄪]?)([1-7])", degree)
            assert match, (scale["name"], degree)
            accidental, number = match.groups()
            assert (MAJOR[int(number) - 1] + ACCIDENTALS[accidental]) % 12 == semitones, (scale["name"], degree)

    expected = {
        0: MAJOR,
        1: (0, 2, 3, 5, 7, 8, 10),
        2: (0, 2, 3, 5, 7, 8, 11),
        3: (0, 2, 3, 5, 7, 9, 11),
        49: (0, 2, 4, 7, 9),
        50: (0, 3, 5, 7, 10),
        58: (0, 3, 5, 6, 7, 10),
        61: (0, 2, 4, 5, 7, 8, 9, 11),
        65: (0, 2, 4, 6, 8, 10),
        66: (0, 2, 3, 5, 6, 8, 9, 11),
        67: (0, 1, 3, 4, 6, 7, 9, 10),
        105: (0, 1, 4, 6, 9, 11),
        118: (0, 2, 3, 5, 7, 9, 11),
        119: (0, 1, 4, 6, 7, 9, 11),
    }
    for scale_id, intervals in expected.items():
        assert tuple(scales[scale_id]["intervals"]) == intervals, scales[scale_id]["name"]
    assert scales[118]["descending"] == 1 and "descending" not in scales[3]
    assert scales[61]["degrees"][5] == "♯5"

    # Compare mode claims in the catalogue against rotations of their named parent.
    parents = {"Melodic Minor": 3, "Harmonic Minor": 2, "Harmonic Major": 4,
               "Double Harmonic": 5, "Neapolitan Minor": 6, "Neapolitan Major": 7}
    for scale in scales.values():
        for alias in scale["aliases"]:
            match = re.fullmatch(r"Mode ([2-7]) of (.+)", alias)
            if match:
                degree, parent = match.groups()
                intervals = scales[parents[parent]]["intervals"]
                tonic = intervals[int(degree) - 1]
                assert scale["intervals"] == sorted((note - tonic) % 12 for note in intervals), alias


def verify_reference(current, reference, scales, genres):
    original, original_genres = catalogue(reference)
    assert len(original) == 112 and original.keys() <= scales.keys()
    assert original_genres == genres
    revised = {3, 61, 66, 67, 88, 105}
    assert {scale_id for scale_id in original if original[scale_id] != scales[scale_id]} == revised
    assert set(scales) - original.keys() == {118, 119}
    assert [i for i in original if original[i]["intervals"] != scales[i]["intervals"]] == [105]
    control_ids = lambda html: set(re.findall(r'\bid="([a-zA-Z0-9_-]+)"', html))
    state_keys = lambda html: set(re.findall(r"'([^']+)'", re.search(r"const STATE_KEYS=\[([^\]]+)\]", html)[1]))
    functions = lambda html: set(re.findall(r"\bfunction\s+([A-Za-z0-9_]+)\(", html))
    assert control_ids(reference) <= control_ids(current)
    assert state_keys(reference) <= state_keys(current)
    assert functions(reference) - functions(current) == {"beginBridge", "sendToMax"}


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--reference", type=Path, help="Original .amxd or its decoded HTML")
    reference = parser.parse_args().reference
    current = GUIDE.read_text(encoding="utf-8")
    scales, genres = catalogue(current)
    verify_theory(scales, genres)
    if reference:
        verify_reference(current, read_reference(reference), scales, genres)
    print(f"Scale Guide: verified {len(scales)} entries across {len(genres)} genre filters.")


if __name__ == "__main__":
    main()
