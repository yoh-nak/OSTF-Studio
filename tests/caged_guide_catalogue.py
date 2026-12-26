"""Validate the bundled CAGED study catalogue and compare an optional reference device."""

import argparse
import json
from pathlib import Path
import re
import runpy

ROOT = Path(__file__).resolve().parents[1]
read_reference = runpy.run_path(str(Path(__file__).with_name("scale_guide_catalogue.py")))["read_reference"]

GUIDE = ROOT / "src/plugins/tools/caged-guide/CagedGuide.html"
TUNING = (40, 45, 50, 55, 59, 64)
FORM_ROOTS = {"C": 0, "A": 9, "G": 7, "E": 4, "D": 2}
FORM_INTERVALS = {
    "Major": {0, 4, 7}, "Minor": {0, 3, 7}, "7": {0, 4, 7, 10},
    "maj7": {0, 4, 7, 11}, "m7": {0, 3, 7, 10}, "dim": {0, 3, 6},
    "m7♭5": {0, 3, 6, 10}, "sus2": {0, 2, 7}, "sus4": {0, 5, 7},
}
SCALE_FAMILIES = (
    ("major", "dorian", "phrygian", "lydian", "mixolydian", "natural-minor", "locrian"),
    ("harmonic-minor", "s1", "s2", "s3", "s4", "s5", "s6"),
    ("melodic-minor", "s7", "s8", "s9", "sa", "sb", "sc"),
    ("sd", "se", "sf", "s10", "s11", "s12", "s13"),
    ("s14", "s15", "s16", "s17", "s18", "s19", "s1a"),
)
DATASETS = ("TPL", "EXTENDED", "INTERVALS", "SCALE_CATEGORIES",
            "SCALE_ALIASES", "SCALE_EXTRA_NAMES", "SCALE_DISPLAY_NAMES", "SCALE_NAMING_NOTE",
            "JAZZ_IDS", "JAZZ_USES", "CHART_SRC", "CHART_LIBRARY")


def declaration(html, name):
    return re.search(rf"^const {name}=(.*?)(?=^const |^let |^function )", html, re.M | re.S)[1].strip()


def array_literal(html, name):
    return json.loads(declaration(html, name).split(".map(", 1)[0].rstrip(";").strip())


def verify_forms(guide):
    families = dict(re.findall(r"'([^']+)':\{([^}]+)\}", declaration(guide, "TPL")))
    assert families.keys() == FORM_INTERVALS.keys()
    for quality, form_list in families.items():
        forms = dict(re.findall(r"([CAGED]):(\[[^\]]+\])", form_list))
        assert forms.keys() == FORM_ROOTS.keys(), quality
        for shape, encoded in forms.items():
            frets = json.loads(encoded)
            assert len(frets) == len(TUNING)
            for tonic in range(12):
                shift = (tonic - FORM_ROOTS[shape]) % 12
                pitches = {(string + fret + shift - tonic) % 12
                           for string, fret in zip(TUNING, frets) if fret is not None}
                assert pitches == FORM_INTERVALS[quality], (quality, shape, tonic)


def verify_scale_modes(scales):
    formulas = {row[0]: [int(note, 16) for note in row[3]] for row in scales}
    for family in SCALE_FAMILIES:
        parent = formulas[family[0]]
        for degree, scale in enumerate(family):
            assert formulas[scale] == sorted((note - parent[degree]) % 12 for note in parent), scale


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--reference", type=Path, help="Original .amxd or its decoded HTML")
    reference = parser.parse_args().reference
    guide = GUIDE.read_text(encoding="utf-8")
    scales = array_literal(guide, "SCALE_CATALOG")
    charts = array_literal(guide, "CHART_LIBRARY")
    categories = array_literal(guide, "SCALE_CATEGORIES")
    assert len(scales) == 77 and len({row[0] for row in scales}) == len(scales)
    assert len(charts) == 16
    for _, label, category, formula, _ in scales:
        steps = [int(value, 16) for value in formula]
        assert 0 <= category < len(categories) and steps[0] == 0, label
        assert steps == sorted(set(steps)) and steps[-1] < 12, label
    for _, root, shape, frets, _ in charts:
        assert 0 <= root < 12 and shape in "CAGED" and len(frets) == len(TUNING)
        assert all(fret == "x" or int(fret, 26) <= 24 for fret in frets)
    assert tuple(json.loads(re.search(r"const STRING_MIDI=(\[[^\]]+\])", guide)[1])) == TUNING
    verify_forms(guide)
    verify_scale_modes(scales)

    if reference:
        source = read_reference(reference)
        assert array_literal(source, "SCALE_CATALOG") == scales
        for name in DATASETS:
            assert declaration(source, name) == declaration(guide, name), name
        control_ids = lambda html: set(re.findall(r'\bid="([a-zA-Z0-9_-]+)"', html))
        assert control_ids(source) <= control_ids(guide)
    print(f"CAGED Guitar Chord Scale Guide: verified {len(scales)} scales and {len(charts)} reference grips.")


if __name__ == "__main__":
    main()
