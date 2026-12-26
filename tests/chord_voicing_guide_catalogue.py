"""Audit the Studio catalogue and optionally compare the attached Max device."""
import argparse
import json
from pathlib import Path
import re
import struct

ROOT = Path(__file__).resolve().parents[1]
SOURCE = ROOT / "src/plugins/tools/chord-voicing-guide"
MENUS = {
    "roots": "ui-7", "instruments": "ui-8", "genres": "ui-9", "chords": "ui-10",
    "instrumentCategories": "cv_category_menu", "chordCategories": "cv_chord_category_menu",
    "players": "players_menu", "voices": "cv_voices_menu",
}
GROUPS = {"instrumentGroups": "cv_category_manager", "chordGroups": "cv_chord_manager"}


def read_patcher(path):
    if path.stat().st_size > 8 * 1024 * 1024:
        raise ValueError("Reference exceeds 8 MiB")
    data = path.read_bytes()
    if data[:4] != b"ampf" or data[24:28] != b"ptch":
        raise ValueError("Reference is not the expected Max patcher")
    size, = struct.unpack_from("<I", data, 28)
    return json.JSONDecoder().raw_decode(data[32:32 + size].decode("utf-8").lstrip())[0]["patcher"]


def js_array(source, name):
    return json.loads(re.search(rf"^var {name}=(\[.*?\]);", source, re.M)[1])


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--reference", type=Path, help="Original Chord Voicing Cheat Sheet AMXD")
    reference = parser.parse_args().reference
    engine = (SOURCE / "VoicingEngine.js").read_text(encoding="utf-8")
    ui = (SOURCE / "ChordVoicingGuide.html").read_text(encoding="utf-8")
    catalogue = json.JSONDecoder().raw_decode(engine.split("const catalogue = ", 1)[1])[0]
    instruments, chords, genres = (catalogue[name] for name in ("instruments", "chords", "genres"))
    assert tuple(map(len, (instruments, chords, genres))) == (58, 79, 38)
    assert len(catalogue["roots"]) == 12 and len(catalogue["players"]) == 4
    assert sorted(sum(catalogue["instrumentGroups"], [])) == list(range(len(instruments)))
    assert sorted(sum(catalogue["chordGroups"], [])) == list(range(len(chords)))
    assert len(js_array(engine, "voicingLabels")) == 24
    formulas = js_array(engine, "quality")
    assert len(formulas) == len(chords)
    for chord, notes in zip(chords, formulas):
        assert notes[0] == 0 and all(isinstance(note, int) and 0 <= note <= 36 for note in notes), chord
        assert len({note % 12 for note in notes}) == len(notes), chord
    for control in ("root", "instrumentCategory", "instrument", "genre", "chordCategory", "chord",
                    "players", "role", "voices", "technique", "candidate", "previous", "next", "zoom", "keyboard"):
        assert f'id="{control}"' in ui, control
    if reference:
        patcher = read_patcher(reference)
        browser = next(item["box"]["patcher"] for item in patcher["boxes"]
                       if item["box"].get("text") == "p voicing_browser")
        boxes = {item["box"]["id"]: item["box"] for item in browser["boxes"]}
        for name, box in MENUS.items():
            assert [item for item in boxes[box]["items"] if item != ","] == catalogue[name], name
        for name, box in GROUPS.items():
            assert js_array(boxes[box]["code"], "groups") == catalogue[name], name
        renderer = boxes["cv_renderer"]["code"]
        assert formulas == js_array(renderer, "quality")
        for name in ("expandedGenreFamilies", "expandedInstrumentProfiles", "voicingLabels", "roleNames"):
            # Role names use ordinary JS single-quoted strings in the source.
            literal = re.search(rf"^var {name}=(\[.*?\]);", renderer, re.M)[1]
            assert f"var {name}={literal};" in engine, name
        for name in ("techniqueChoices", "instrumentRanges", "instrumentWrittenSemitones", "pluckedProfiles"):
            declaration = re.search(rf"^var {name}=\{{.*?\}};", renderer, re.M | re.S)[0]
            assert declaration.replace("\r\n", "\n") in engine, name
        bounds = js_array(renderer, "bounds")
        assert js_array(engine, "bounds") == [[21, 108], *bounds[1:]]
    print(f"Chord Voicing Guide: {len(chords)} chords, {len(instruments)} instruments, {len(genres)} genres.")


if __name__ == "__main__":
    main()
