"""Stage a Windows x64 Studio preview with its development-built stock plug-ins."""
import argparse
import json
import re
import shutil
import sys
from tempfile import TemporaryDirectory
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "packaging"))
from plugin_choices import catalog, display_name


def stock_bundles(build, config):
    gm = build / "OSTFGMSoundModule_artefacts" / config / "VST3"
    effects = build / "StudioEffects" / config
    bundles = []
    problems = []
    for plugin in catalog():
        if plugin["code"] == "Osd1" or plugin.get("requiresStudio", False):
            continue  # The standalone uses the native OSTF Tools and does not host itself.
        filename = plugin["name"] + ".vst3"
        bundle = (gm if plugin["code"] == "Ogm1" else effects) / filename
        binary = bundle / "Contents" / "x86_64-win" / filename
        manifest = bundle / "Contents" / "Resources" / "moduleinfo.json"
        expected = display_name(plugin)
        try:
            if not binary.is_file():
                raise ValueError("Windows x64 binary missing")
            # The Steinberg helper permits trailing commas in its module metadata.
            content = re.sub(r",(?=\s*[}\]])", "", manifest.read_text(encoding="utf-8-sig"))
            names = {item["Name"] for item in json.loads(content)["Classes"]
                     if item["Category"] == "Audio Module Class"}
            if expected not in names:
                raise ValueError(f"expected {expected}, found {', '.join(sorted(names))}")
        except (OSError, ValueError, KeyError) as error:
            problems.append(f"{filename}: {error}")
        bundles.append(bundle)
    if problems:
        raise ValueError("Stock bundle verification failed:\n" + "\n".join(problems))
    return bundles


def stage(build, config, destination):
    app = build / "OSTFStudio_artefacts" / config
    executable = app / "OSTF Studio.exe"
    if not executable.is_file():
        raise ValueError(f"Build the Windows Studio executable first: {executable}")
    bundles = stock_bundles(build, config)
    destination = destination.resolve()
    if destination.exists():
        raise ValueError(f"Choose a new preview directory: {destination}")
    destination.parent.mkdir(parents=True, exist_ok=True)
    # Publish the folder only after all files were copied successfully.
    with TemporaryDirectory(prefix=".ostf-portable-", dir=destination.parent) as temporary:
        staged = Path(temporary) / "preview"
        staged.mkdir()
        shutil.copy2(executable, staged)
        for name in ("Tools", "Licenses", "Demo Songs"):
            source = app / name
            if source.is_dir():
                shutil.copytree(source, staged / name)
        plugins = staged / "OSTF Studio Effects"
        plugins.mkdir()
        for bundle in bundles:
            shutil.copytree(bundle, plugins / bundle.name)
        staged.rename(destination)
    print(f"Staged {len(bundles)} verified stock VST3 bundles in {destination}")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("build", type=Path)
    parser.add_argument("destination", type=Path)
    parser.add_argument("--config", default="Release")
    args = parser.parse_args()
    try:
        stage(args.build, args.config, args.destination)
    except (OSError, ValueError) as error:
        parser.exit(1, f"{error}\n")
