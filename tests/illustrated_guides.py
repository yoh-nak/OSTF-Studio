"""Match the bilingual illustrated catalogue to the devices in this build."""
import re
import struct
import sys
from pathlib import Path
from urllib.parse import unquote, urlsplit

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "packaging"))
from plugin_choices import catalog, display_name

GALLERY = ROOT / "docs/plugins"
GROUPS = ("workstations", "eq-dynamics", "space-and-tone", "analysis")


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
    screenshot_slugs = dict(renamed.values())
    # Both guides identify the devices introduced in this public alpha.
    inventories = []
    for suffix, index in ((".en.md", "en.md"), (".md", "README.md")):
        overview = (GALLERY / index).read_text(encoding="utf-8")
        seen = set()
        preview = set()
        preview_label = "**New in Public Alpha 3**" if index == "en.md" else "**公開アルファ3で追加**"
        for group in GROUPS:
            page = GALLERY / (group + suffix)
            sections = re.split(r"^## ([^\n]+)\n", page.read_text(encoding="utf-8"), flags=re.MULTILINE)
            count = re.search(rf"^## \[.*?\((\d+)\)\]\({re.escape(page.name)}\)$", overview, re.MULTILINE)
            assert count and int(count[1]) == len(sections[1::2]), (index, group, "device count")
            for name, body in zip(sections[1::2], sections[2::2]):
                slug = name.lower().replace(" ", "-")
                assert name not in seen, f"Duplicate device in {page}: {name}"
                seen.add(name)
                if body.lstrip().startswith(preview_label):
                    preview.add(name)
                assert f"({page.name}#{slug})" in overview, (page, name)
                image_slug = screenshot_slugs.get(name, slug)
                assert f"](../images/plugins/{image_slug}.png)" in body, (page, name)
        assert seen == devices, (index, seen ^ devices)
        inventories.append((seen, preview))
    assert inventories[0] == inventories[1], "The two guides disagree on devices or preview status"

    homepages = [ROOT / "README.md", ROOT / "README.ja.md", *sorted((ROOT / "docs/languages").glob("*.md"))]
    funding = (ROOT / ".github/FUNDING.yml").read_text(encoding="utf-8")
    account = re.search(r"^buy_me_a_coffee: ([\w-]+)$", funding, re.MULTILINE)
    assert account, "Missing Buy Me a Coffee account"
    assets = None
    for home in homepages:
        body = home.read_text(encoding="utf-8")
        assert f"](https://buymeacoffee.com/{account[1]})" in body, home
        links = {link for link in re.findall(r"\]\(([^)]+)\)", body) if "/releases/download/" in link}
        if assets is None:
            assets = links
            alpha = re.search(r"^set\(OSTF_STUDIO_ALPHA_NUMBER (\d+)\)", (ROOT / "CMakeLists.txt").read_text(), re.M)[1]
            version = f"1.0.0-public-alpha.{alpha}"
            base = f"https://github.com/yoh-nak/OSTF-Studio/releases/download/v{version}/OSTF_Studio_{version}_"
            assert assets == {base + "Windows_x64_Setup.exe", base + "macOS_arm64.dmg"}, assets
        assert links == assets, (home, "download links")
        if home.parent.name == "languages":
            entries, previews = inventories[0]
            release_count = str(len(release))
            preview_count = str(len(previews) + any(p["code"] == "Skp1" for p in release))
            inventory_line = next((line for line in body.splitlines()
                                   if "VST3" in line and release_count in re.findall(r"\d+", line)), "")
            assert preview_count in re.findall(r"\d+", inventory_line), (home, "development additions")
            gallery_link = re.search(r"\[([^\]]+)\]\(\.\./plugins/en\.md\)", body)
            assert gallery_link, (home, "translated gallery link")
            assert str(len(entries)) in re.findall(r"\d+", gallery_link[1]), (home, "translated gallery count")
        nav = next(line for line in body.splitlines() if line.startswith("🌐 "))
        flags = re.findall(r'<img src="([^"]+)" width="28" alt="([^"]+)"', nav)
        assert len({name for _, name in flags}) == len(homepages) == len(flags), (home, "language flags")
        targets = {(home.parent / link).resolve() for link in re.findall(r"\]\(([^)]+)\)", nav)}
        assert targets == set(homepages) - {home}, (home, "language navigation")

    # Placing generated music on existing tracks is release-specific. Both
    # editions must declare the candidate they describe before packaging.
    release = f"https://github.com/yoh-nak/OSTF-Studio/releases/tag/v{version}"
    for lang in ("ja", "en"):
        guide = (ROOT / "docs/manual" / f"chatgpt-files.{lang}.md").read_text(encoding="utf-8")
        placement = re.search(r'<a id="apply-to-tracks"></a>\s*## [^\n]+\n(.*?)(?:\n## |\Z)',
                              guide, re.DOTALL)
        assert placement and f"]({release})" in placement[1], (
            lang, "Review the ChatGPT track-placement guide for this release", version)

    pages = [*homepages, *GALLERY.glob("*.md"),
             *(ROOT / "docs/manual").glob("*.md")]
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
    print(f"Verified {len(seen)} device entries per language ({len(devices)} in this build) "
          f"and relative links in {len(pages)} guides.")


if __name__ == "__main__":
    verify()
