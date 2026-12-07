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
GROUPS = ("ostf-tools", "instruments", "eq-dynamics", "space-and-tone", "analysis")


def anchors(text):
    named = set(re.findall(r'<a (?:id|name)="([^"]+)"', text))
    for title in re.findall(r"^#{1,6} (.+)$", text, re.MULTILINE):
        named.add(re.sub(r"[^\w -]", "", title.lower()).replace(" ", "-"))
    return named


def verify():
    release = catalog()
    generator = "New Project Generator"
    devices = {p["name"] if p["code"] == "Osd1" else display_name(p) for p in release}
    workstation_categories = {
        "instruments": {display_name(p) for p in release if p["group"] == "instruments"} | {"OSTF Studio"},
        "ostf-tools": {p["name"] for p in release if p.get("requiresStudio")} | {generator},
    }
    screenshot_slugs = {display_name(p): p["name"].removeprefix("OSTF ").lower().replace(" ", "-")
                        for p in release if p.get("displayName")}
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
    for _, suffix, index, preview_label, _ in plugin_languages:
        overview = (GALLERY / index).read_text(encoding="utf-8")
        assert re.findall(r"^## .*?\((\d+)\)\]\(([^)]+)\)$", overview, re.M)[0][1] == "ostf-tools" + suffix, index
        seen = set()
        preview = set()
        for group in GROUPS:
            page = GALLERY / (group + suffix)
            detail = page.read_text(encoding="utf-8")
            sections = re.split(r"^## ([^\n]+)\n", detail, flags=re.MULTILINE)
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
                if body.lstrip().startswith(preview_label):
                    preview.add(name)
                assert f"({page.name}#{slug})" in overview, (page, name)
                image_slug = screenshot_slugs.get(name, slug)
                image_path = "../images/new-project-generator.png" if name == generator else f"../images/plugins/{image_slug}.png"
                assert f"]({image_path})" in body, (page, name)
        assert seen == devices | {generator}, (index, seen ^ (devices | {generator}))
        inventories.append((seen, preview))
    assert all(inventory == inventories[0] for inventory in inventories), "Plug-in guides disagree on devices or preview status"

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
            release_count = "58"
            preview_count = "17"
            inventory_line = next((line for line in body.splitlines()
                                   if "VST3" in line and release_count in re.findall(r"\d+", line)), "")
            assert preview_count in re.findall(r"\d+", inventory_line), (home, "development additions")
            gallery_link = re.search(r"\[([^\]]+)\]\(\.\./plugins/en\.md\)", body)
            assert gallery_link, (home, "translated gallery link")
            assert str(len(devices)) in re.findall(r"\d+", gallery_link[1]), (home, "translated gallery count")
        nav = next(line for line in body.splitlines() if line.startswith("🌐 "))
        flags = re.findall(r'<img src="([^"]+)" width="28" alt="([^"]+)"', nav)
        assert len({name for _, name in flags}) == len(homepages) == len(flags), (home, "language flags")
        targets = {(home.parent / link).resolve() for link in re.findall(r"\]\(([^)]+)\)", nav)}
        assert targets == set(homepages) - {home}, (home, "language navigation")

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
