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
DATASETS = ("TPL", "EXTENDED", "INTERVALS", "SCALE_CATEGORIES", "SCALE_CATALOG",
            "SCALE_ALIASES", "SCALE_EXTRA_NAMES", "SCALE_DISPLAY_NAMES", "SCALE_NAMING_NOTE",
            "JAZZ_IDS", "JAZZ_USES", "CHART_SRC", "CHART_LIBRARY")


def declaration(html, name):
    return re.search(rf"^const {name}=(.*?)(?=^const |^let |^function )", html, re.M | re.S)[1].strip()


def array_literal(html, name):
    return json.loads(declaration(html, name).split(".map(", 1)[0].rstrip(";").strip())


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

    if reference:
        source = read_reference(reference)
        for name in DATASETS:
            assert declaration(source, name) == declaration(guide, name), name
        control_ids = lambda html: set(re.findall(r'\bid="([a-zA-Z0-9_-]+)"', html))
        assert control_ids(source) <= control_ids(guide)
    print(f"CAGED Guitar Chord Scale Guide: verified {len(scales)} scales and {len(charts)} reference grips.")


if __name__ == "__main__":
    main()
