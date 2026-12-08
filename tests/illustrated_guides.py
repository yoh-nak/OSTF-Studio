"""Check the illustrated catalogue, language navigation and relative links."""
import re
import struct
import sys
from pathlib import Path
from urllib.parse import unquote, urlsplit
from xml.etree import ElementTree

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "packaging"))
from plugin_choices import catalog, display_name

GALLERY = ROOT / "docs/plugins"
GROUPS = ("instruments", "ostf-tools", "eq-dynamics", "space-and-tone", "analysis")


def anchors(text):
    named = set(re.findall(r'<a (?:id|name)="([^"]+)"', text))
    for title in re.findall(r"^#{1,6} (.+)$", text, re.MULTILINE):
        named.add(re.sub(r"[^\w -]", "", title.lower()).replace(" ", "-"))
    return named


def verify():
    release = catalog()
    # The development guides use current names and stable screenshot filenames.
    # The published alpha still uses the original class and bundle names.
    renamed = {
        "Skl1": ("Asterism", "super-knobber-lead"),
        "Skn1": ("PM Synth Piano", "super-knobber-piano"),
        "Sko1": ("PM Synth Organ", "super-knobber-organ"),
        "Skg1": ("PM Synth Guitar", "super-knobber-guitar"),
        "Skr1": ("Visual Reverb", "super-knobber-reverb"),
        "Oan1": ("AN Synth", "analog-synth"),
        "Owt1": ("WT Synth", "wavetable-synth"),
        "Of01": ("Core Reverb", "reverb"),
        "Of18": ("Core Delay", "delay"),
    }
    devices = {
        renamed[p["code"]][0] if p["code"] in renamed else
        p["name"] if p["code"] == "Osd1" else display_name(p)
        for p in release if p["code"] != "Skp1"
    }
    # The public catalogue includes these development devices alongside the Alpha 3 inventory.
    prototypes = {"Visual Mic": "Ovm1", "Visual Pickup": "Ovp1", "Visual Noise Gate": "Ovg1",
                  "Visual Noise Cancel": "Ovn1", "Visual Rider": "Ovr2"}
    devices.update(prototypes)
    generator = "New Project Generator"
    learning_tools = {
        "Scale Guide": "scale-guide",
        "CAGED Guitar Chord Scale Guide": "caged-guide",
        "Chord Voicing Guide": "chord-voicing-guide",
    }
    devices.update({generator, *learning_tools})
    released_codes = {p["code"] for p in release}
    workstation_categories = {
        "instruments": {renamed.get(p["code"], (display_name(p),))[0] for p in release
                                  if p["group"] == "instruments" and p["code"] != "Skp1"} | {"OSTF Studio"},
        "ostf-tools": {p["name"] for p in release if p.get("requiresStudio")} | {generator, *learning_tools},
    }
    screenshot_slugs = dict(renamed.values())
    screenshot_slugs.update(learning_tools)
    screenshot_slugs["GM Sound Module"] = "gm-sound-module-mixer"
    screenshot_slugs["OSTF Formant Singer"] = "ostf-formant-singer-monitor"
    # Language buttons always lead to the corresponding page, including pages with device details.
    plugin_languages = (
        ("en", ".en.md", "en.md", "**New in Public Alpha 3**", "**Development prototype."),
        ("ja", ".md", "README.md", "**公開アルファ3で追加**", "**開発版の試作です。"),
        ("es", ".es.md", "es.md", "**Novedad en Alpha 3 pública**", "**Prototipo de desarrollo."),
        ("zh", ".zh-CN.md", "zh-CN.md", "**公开 Alpha 3 新增**", "**开发版原型。"),
    )
    plugin_pages = set()
    for topic in ("", *GROUPS, "workstations", "ostf-studio", "super-knobber-lead", "super-knobber-reverb"):
        expected = {lang: topic + suffix if topic else index
                    for lang, suffix, index, _, _ in plugin_languages}
        for filename in expected.values():
            page = GALLERY / filename
            plugin_pages.add(page)
            body = page.read_text(encoding="utf-8")
            nav = re.findall(r"\[!\[[^\]]+\]\(\.\./images/navigation/lang-(\w+)\.svg\)\]\(([^)]+)\)", body)
            assert nav == list(expected.items()), (page, "plug-in language navigation")
    assert plugin_pages == set(GALLERY.glob("*.md")), "A plug-in page lacks a language mapping"

    inventories = []
    for _, suffix, index, preview_label, prototype in plugin_languages:
        overview = (GALLERY / index).read_text(encoding="utf-8")
        assert next(line for line in overview.splitlines() if line.startswith("## ")).endswith(
            f"](ostf-tools{suffix})"), index
        seen = set()
        preview = set()
        for group in GROUPS:
            page = GALLERY / (group + suffix)
            detail = page.read_text(encoding="utf-8")
            headings = r"^## ([^\n]+)\n"
            if group == "ostf-tools":
                # Learning Tools groups three devices under a navigation heading.
                names = "|".join(map(re.escape, learning_tools))
                headings = rf"^(?:## (?!Learning Tools$)|### (?=(?:{names})$))([^\n]+)\n"
            sections = re.split(headings, detail, flags=re.MULTILINE)
            count = re.search(rf"^## \[.*?\((\d+)\)\]\({re.escape(page.name)}\)$", overview, re.MULTILINE)
            assert count and int(count[1]) == len(sections[1::2]), (index, group, "device count")
            if group == "ostf-tools":
                assert sections[1] == generator, page
            if group in workstation_categories:
                assert set(sections[1::2]) == workstation_categories[group], (page, "classification")
                legacy = (GALLERY / ("workstations" + suffix)).read_text(encoding="utf-8")
                assert f'<a name="catalogue-{group}"></a>' in legacy and f"]({page.name})" in legacy, page
                for name in sections[1::2]:
                    slug = name.lower().replace(" ", "-")
                    assert f'<a name="{slug}"></a>[{name}]({page.name}#{slug})' in legacy, (page, name)
            for name, body in zip(sections[1::2], sections[2::2]):
                slug = name.lower().replace(" ", "-")
                assert name not in seen, f"Duplicate device in {page}: {name}"
                seen.add(name)
                if name in prototypes and prototypes[name] not in released_codes:
                    assert body.lstrip().startswith(prototype), (page, name, "development prototype availability")
                if body.lstrip().startswith(preview_label):
                    preview.add(name)
                assert f"({page.name}#{slug})" in overview, (page, name)
                image_slug = screenshot_slugs.get(name, slug)
                image_path = "../images/new-project-generator.png" if name == generator else f"../images/plugins/{image_slug}.png"
                assert f"]({image_path})" in body, (page, name)
        assert seen == devices, (index, seen ^ devices)
        inventories.append((seen, preview))
    assert all(inventory == inventories[0] for inventory in inventories), "Plug-in guides disagree on devices or preview status"

    homepages = [ROOT / "README.md", ROOT / "README.ja.md", ROOT / "docs/languages/es.md", ROOT / "docs/languages/zh-CN.md"]
    funding = (ROOT / ".github/FUNDING.yml").read_text(encoding="utf-8")
    account = re.search(r"^buy_me_a_coffee: ([\w-]+)$", funding, re.MULTILINE)
    assert account, "Missing Buy Me a Coffee account"
    alpha = re.search(r"^set\(OSTF_STUDIO_ALPHA_NUMBER (\d+)\)", (ROOT / "CMakeLists.txt").read_text(), re.M)[1]
    version = f"1.0.0-public-alpha.{alpha}"
    releases = "https://github.com/yoh-nak/OSTF-Studio/releases"
    release = f"{releases}/tag/v{version}"
    base = f"{releases}/download/v{version}/OSTF_Studio_{version}_"
    assets = {base + "Windows_x64_Setup.exe", base + "macOS_arm64.dmg"}
    languages = ("en", "ja", "es", "zh")
    expected_languages = dict(zip(languages, homepages))
    for lang, home in expected_languages.items():
        body = home.read_text(encoding="utf-8")
        links = {link for link in re.findall(r"\]\(([^)]+)\)", body) if "/releases/download/" in link}
        assert links == assets, (home, "download links")
        assert "Open-Song-Timeline-Format/tree/develop" in body, (home, "official OSTF specification")
        top = body.split("<a id=\"downloads\"></a>", 1)[0]
        for asset, destination in (
            (f"/navigation/download-{lang}.svg", release),
            (f"/navigation/releases-{lang}.svg", releases),
            ("/images/support-development.svg", f"https://buymeacoffee.com/{account[1]}"),
        ):
            assert f"{asset})]({destination})" in top, (home, asset, destination)
        nav = next(line for line in top.splitlines() if "/navigation/lang-en.svg" in line)
        buttons = re.findall(r"\[!\[[^\]]+\]\([^)]*/navigation/lang-(\w+)\.svg\)\]\(([^)]+)\)", nav)
        destinations = {key: (home.parent / link).resolve() for key, link in buttons}
        assert len(buttons) == len(expected_languages) and destinations == expected_languages, (home, "language navigation")
        assert not any(line.startswith("[") and not line.startswith("[![") for line in body.splitlines()), (
            home, "overview links should be buttons")
        for key in ("chatgpt-guide", "manual", "plugins", "studio-preview", "dev-notes", "changelog", "feedback"):
            asset = f"/navigation/{key}-{lang}.svg"
            assert f"{asset})](" in body, (home, asset)


    for lang in languages:
        svg = ElementTree.parse(ROOT / "docs/images/navigation" / f"chatgpt-guide-{lang}.svg").getroot()
        assert svg.get("height") == "44" and svg.get("viewBox") == f'0 0 {svg.get("width")} 44', lang

    manual = ROOT / "docs/manual"
    documentation_topics = (
        (manual, dict(zip(languages, ("en.md", "README.md", "es.md", "zh-CN.md")))),
        (manual, dict(zip(languages, ("chatgpt-files.en.md", "chatgpt-files.ja.md",
                                      "chatgpt-files.es.md", "chatgpt-files.zh-CN.md")))),
        (manual, {lang: f"chatgpt-prompts.{lang}.md" for lang in ("en", "ja")}),
        (manual, {lang: f"development-preview.{lang}.md" for lang in ("en", "ja")}),
        (ROOT / "docs", {lang: f"development-notes.{lang}.md" for lang in ("en", "ja")}),
    )
    for folder, expected in documentation_topics:
        prefix = "../images/navigation/" if folder == manual else "images/navigation/"
        for name in expected.values():
            page = folder / name
            line = page.read_text(encoding="utf-8").splitlines()[2]
            nav = re.findall(r"\[!\[[^\]]+\]\(" + re.escape(prefix) +
                             r"lang-(\w+)\.svg\)\]\(([^)]+)\)", line)
            assert nav == list(expected.items()), (page, "documentation language navigation")

    # Placing generated music on existing tracks is release-specific. Both
    # editions must declare the candidate they describe before packaging.
    for lang in ("ja", "en"):
        guide = (ROOT / "docs/manual" / f"chatgpt-files.{lang}.md").read_text(encoding="utf-8")
        placement = re.search(r'<a id="apply-to-tracks"></a>\s*## [^\n]+\n(.*?)(?:\n## |\Z)',
                              guide, re.DOTALL)
        assert placement and f"]({release})" in placement[1], (
            lang, "Review the ChatGPT track-placement guide for this release", version)

    pages = [*homepages, *GALLERY.glob("*.md"),
             *(ROOT / "docs/manual").glob("*.md"), *(ROOT / "docs").glob("development-notes.*.md")]
    for page in pages:
        text = page.read_text(encoding="utf-8")
        for link, img in re.findall(r'\]\(([^)\s]+)\)|<img\s+src="([^"]+)"', text):
            url = urlsplit(link or img)
            if url.scheme or url.netloc:
                continue
            target = (page.parent / unquote(url.path)) if url.path else page
            assert target.exists(), (page, target)
            if url.fragment:
                assert unquote(url.fragment) in anchors(target.read_text(encoding="utf-8")), (page, url)
    for image in (ROOT / "docs/images").rglob("*.png"):
        with image.open("rb") as stream:
            header = stream.read(24)
        assert header[:8] == bytes.fromhex("89504e470d0a1a0a") and header[12:16] == b"IHDR", image
        assert all(struct.unpack(">II", header[16:24])), image
    print(f"Verified {len(seen)} device entries per language "
          f"and relative links in {len(pages)} guides.")


if __name__ == "__main__":
    verify()
