"""Check both native installers against the stock VST3 catalogue."""
import plistlib
import platform
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path
from unittest.mock import patch

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "packaging"))
from macos_package import distribution, verify_image
from plugin_choices import GROUPS, catalog, daw_demo_plugins, windows_files


class InstallerChoices(unittest.TestCase):
    def test_macos_single_choice_overrides_all_defaults(self):
        plugins = wizard_fixture()
        for selected in ("Fx01", "Tx01", "newprojectgenerator"):
            changes = macos_selection(plugins, selected)
            self.assertEqual({c["choiceIdentifier"] for c in changes},
                             {"Fx01", "Tx01", "Tx02", "newprojectgenerator", "application"})
            self.assertEqual([c["choiceIdentifier"] for c in changes if c["attributeSetting"]], [selected])

    def test_windows_generator_can_be_omitted(self):
        setup = (Path(__file__).resolve().parents[1] / "packaging/windows/OSTFStudio.iss").read_text(encoding="utf-8")
        component = next(line for line in setup.splitlines() if line.startswith(r'Name: "studio\newprojectgenerator"'))
        self.assertIn("Types: full", component)
        self.assertNotIn("apponly", component)
        self.assertIn(r"Components: studio\newprojectgenerator", setup)
        self.assertIn(r"Components: studio and not studio\newprojectgenerator", setup)

    def test_dmg_verification_retries_only_busy_images(self):
        busy = subprocess.CompletedProcess([], 1, stderr="Resource temporarily unavailable")
        corrupt = subprocess.CompletedProcess([], 1, stderr="checksum mismatch")
        ok = subprocess.CompletedProcess([], 0, stderr="")
        for results, expected_calls in (([busy, ok], 2), ([corrupt], 1), ([busy] * 3, 3)):
            with self.subTest(results=results), patch("macos_package.time.sleep"), patch("sys.stderr"), \
                    patch("macos_package.subprocess.run", side_effect=results) as run:
                if results[-1].returncode:
                    with self.assertRaises(subprocess.CalledProcessError):
                        verify_image("test.dmg")
                else:
                    verify_image("test.dmg")
                self.assertEqual(run.call_count, expected_calls)

    def test_macos_native_architectures(self):
        for arch in ("arm64", "x86_64"):
            xml = distribution(catalog(), "1.0.0", arch=arch)
            self.assertEqual(xml.getroot().find("options").get("hostArchitectures"), arch)

    def check_choices(self, plugins):
        version = "1.0.0"
        display_version = "1.0.0-public-alpha.1-dev"
        mac = distribution(plugins, version, display_version).getroot()
        self.assertEqual(mac.findtext("title"), "OSTF Studio " + display_version)
        self.assertEqual(mac.find("options").get("customize"), "always")
        app = mac.find("choice[@id='application']")
        self.assertEqual(app.get("start_selected"), "true")
        required = [p for p in plugins if p.get("requiresStudio")]
        codes = ["newprojectgenerator"] + [p["code"] for p in required]
        expression = " || ".join(f"choices['{code}'].selected" for code in codes)
        self.assertEqual(app.get("enabled"), f"!({expression})")
        self.assertEqual(app.get("selected"), f"my.choice.selected || {expression}")
        tool = mac.find("choice[@id='newprojectgenerator']")
        self.assertEqual({ref.get("id") for ref in tool.findall("pkg-ref")},
                         {"org.ostf.studio.application", "org.ostf.studio.newprojectgenerator"})
        self.assertEqual(mac.findtext("pkg-ref[@id='org.ostf.studio.newprojectgenerator']"), "newprojectgenerator.pkg")
        groups = {p["group"] for p in plugins}
        self.assertEqual({line.get("choice") for line in mac.findall("choices-outline/line")},
                         {"application", "newprojectgenerator"} | groups)
        with tempfile.TemporaryDirectory() as folder:
            directory = Path(folder)
            windows_files(directory, plugins)
            def lines(name):
                return (directory / (name + ".iss")).read_text(encoding="utf-8-sig").strip().splitlines()
            components = lines("components")
            dep = " or ".join(p["group"] + "\\" + p["code"] for p in required)
            self.assertEqual(lines("studio-dependency"),
                             [f"Result := WizardIsComponentSelected('{dep}');" if dep else "Result := False;"])
            self.assertEqual(len(components), len(plugins) + len(groups))
            selections, payloads, helper = lines("selection"), lines("files"), lines("helper")
            self.assertEqual(len(selections), len(plugins))
            self.assertEqual(len(payloads), len(plugins))
            self.assertEqual(len(helper), len(plugins))
            for p in plugins:
                code, group, name = p["code"], p["group"], p["name"]
                component = group + "\\" + code
                label = name if name in {"OSTF Formant Singer", "OSTF Scale Editor", "OSTF Velocity Shaper", "OSTF Guitar Voicer", "OSTF Note Split", "OSTF Motif Expander", "OSTF Chord Trigger", "OSTF Rhythm Generator", "OSTF Quantize", "OSTF Arpeggiator", "OSTF Legato", "OSTF Velocity Range", "OSTF Practice Drummer", "OSTF Transpose"} else name.removeprefix("OSTF ")
                if p.get("displayName"):
                    label = p["displayName"]
                if code == "Osd1":
                    label = "OSTF Studio (VST3)"
                with self.subTest(code=code):
                    self.assertIn(f'Name: "{component}"; Description: "{label}"; Types: full', components)
                    self.assertIn(f'Name: "{code}"; Description: "{label}"; Types: full', helper)
                    self.assertTrue(any(f"Selected('{component}')" in line and f"',{code}'" in line
                                        for line in selections))
                    self.assertTrue(any(f'{name}.vst3"; Components: {code};' in line for line in payloads))
                    self.assertIsNotNone(mac.find(f"choices-outline/line[@choice='{group}']/line[@choice='{code}']"))
                    choice = mac.find(f"choice[@id='{code}']")
                    self.assertEqual(choice.get("title"), label)
                    self.assertEqual(choice.get("start_selected"), "true")
                    self.assertIsNone(choice.get("selected"))
                    receipt = choice.find("pkg-ref").get("id")
                    package = mac.find(f"pkg-ref[@id='{receipt}']")
                    self.assertEqual(package.text, code + ".pkg")
                    self.assertEqual(package.get("version"), version)
                    extra = [ref.get("id") for ref in choice.findall("pkg-ref")[1:]]
                    self.assertEqual(extra, ["org.ostf.studio.application"] if p.get("requiresStudio") else [])

    def test_stock_choices(self):
        plugins = catalog()
        groups = {p["name"]: p["group"] for p in plugins}
        self.assertEqual(groups["OSTF GM Sound Module"], "instruments")
        self.assertEqual(groups["OSTF Reverb"], "effects")
        self.assertEqual(groups["OSTF Scale Editor"], "composition")
        self.assertEqual(groups["OSTF Studio"], "composition")
        self.assertEqual(groups["OSTF Wave Analyzer"], "utilities")
        self.assertEqual(groups["Universal Tuner"], "utilities")
        self.assertEqual(groups["OSTF Stem Separator"], "utilities")
        for p in plugins:
            if p["code"] in {"Osd1", "Osg1", "Ogm1"}:
                self.assertFalse(p.get("requiresStudio", False))
        self.assertEqual(groups["OSTF Velocity Shaper"], "composition")
        self.assertEqual(groups["OSTF Guitar Voicer"], "composition")
        self.assertEqual({p["code"] for p in plugins if p.get("requiresStudio")}, {"Ose1", "Ovs1", "Ogv1", "Ons1", "Ome1", "Ocg1", "Org1", "Oqz1", "Oap1", "Olg1", "Ovr1", "Opd1", "Otp1"})
        self.check_choices(plugins)

    def test_mixed_dependencies(self):
        self.check_choices(wizard_fixture())

    def test_daw_demo_preset(self):
        plugins = catalog()
        selected = daw_demo_plugins(plugins)
        self.assertTrue({"Osd1", "Ogm1", "Osg1", "Ofm1", "Owt1", "Of01"} <= selected)
        self.assertNotIn("Ose1", selected)
        with tempfile.TemporaryDirectory() as folder:
            stage = Path(folder)
            windows_files(stage, plugins, selected)
            lines = (stage / "components.iss").read_text(encoding="utf-8-sig").splitlines()
            components = {line.split('"')[1] for line in lines if line.endswith("Types: full daw")}
            self.assertEqual(components, {path for p in plugins if p["code"] in selected
                                          for path in (p["group"], p["group"] + "\\" + p["code"])})

    def test_empty_and_populated_categories(self):
        self.check_choices([])
        self.check_choices([{"code": f"T{i:03}", "name": group, "group": group}
                            for i, group in enumerate(GROUPS)])


def wizard_fixture():
    return [{"code": "Fx01", "name": "Independent FX", "group": "effects"},
            {"code": "Tx01", "name": "Dependent FX", "group": "effects", "requiresStudio": True},
            {"code": "Tx02", "name": "Dependent tool", "group": "utilities", "requiresStudio": True}]


def windows_wizard(iscc):
    tests = Path(__file__).resolve().parent
    windows = tests.parent / "packaging/windows"
    setup = (windows / "OSTFStudio.iss").read_text(encoding="utf-8-sig")
    with tempfile.TemporaryDirectory() as folder:
        stage = Path(folder)
        declarations = setup[setup.index("[Languages]"):setup.index("[Tasks]")]
        (stage / "product-choices.iss").write_text(declarations, encoding="utf-8-sig")
        plugins = catalog()
        windows_files(stage, plugins + wizard_fixture(), daw_demo_plugins(plugins) | {"Fx01"})
        result = stage / "result.txt"
        for defines in ([], ["/DDawFilename"]):
            subprocess.run([iscc, "/Q", f"/O{stage}", f"/DStage={stage}", *defines,
                            f"/DChoiceScript={windows / 'StudioChoice.iss'}",
                            str(tests / "installer_wizard_smoke.iss")], check=True)
            for selection in (["/DEFAULTS=1"], ["/TYPE=custom", r"/COMPONENTS=effects\Tx01"]):
                result.unlink(missing_ok=True)
                subprocess.run([str(stage / "wizard-test.exe"), "/VERYSILENT", "/SP-", "/SUPPRESSMSGBOXES",
                                *selection, f"/RESULT={result}"], check=True, timeout=60)
                if result.read_text() != "ok":
                    raise RuntimeError(result.read_text())


def macos_selection(plugins, selected):
    # Disable the default generator before clearing the application checkbox.
    codes = [p["code"] for p in plugins] + ["newprojectgenerator", "application"]
    return [{"choiceIdentifier": code, "choiceAttribute": "selected", "attributeSetting": int(code == selected)}
            for code in codes]


def macos_dependency_install():
    # Exercise Apple's selection engine with tiny payloads before the native build.
    plugins = wizard_fixture()[:2]
    for selected in ("Fx01", "Tx01", "newprojectgenerator"):
        install_single_choice(plugins, selected)


def install_single_choice(plugins, selected):
    with tempfile.TemporaryDirectory() as folder:
        work = Path(folder)
        target = work / "installed"
        target.mkdir()
        xml = distribution(plugins, "1.0.0", arch=platform.machine())
        for ref in xml.getroot().iter("pkg-ref"):
            ref.set("id", ref.get("id").replace("org.ostf.studio.", "org.ostf.test." + work.name + "."))
        for ref in xml.getroot().findall("pkg-ref"):
            payload = work / Path(ref.text).stem
            payload.mkdir()
            (payload / payload.name).write_text("test", encoding="utf-8")
            subprocess.run(["pkgbuild", "--root", payload, "--ownership", "preserve",
                            "--identifier", ref.get("id"), "--version", "1",
                            "--install-location", target, work / ref.text], check=True)
        definition = work / "Distribution.xml"
        xml.write(definition, encoding="utf-8", xml_declaration=True)
        package = work / "choices.pkg"
        subprocess.run(["productbuild", "--distribution", definition, "--package-path", work, package], check=True)
        changes = macos_selection(plugins, selected)
        selection = work / "changes.plist"
        selection.write_bytes(plistlib.dumps(changes))
        subprocess.run(["sudo", "installer", "-pkg", package, "-target", "/", "-applyChoiceChangesXML", selection], check=True)
        expected = {selected} if selected == "Fx01" else {selected, "application"}
        present = {p.name for p in target.iterdir()}
        if present != expected:
            raise RuntimeError(f"{selected}: expected {expected}, installed {present}")


if __name__ == "__main__":
    if len(sys.argv) == 3 and sys.argv[1] == "--mac-selection":
        plugins = catalog()
        changes = macos_selection(plugins, next(p["code"] for p in plugins if p["name"] == "OSTF Scale Editor"))
        Path(sys.argv[2]).write_bytes(plistlib.dumps(changes))
    elif len(sys.argv) == 3 and sys.argv[1] == "--windows-wizard":
        windows_wizard(sys.argv[2])
    elif sys.argv[1:] == ["--mac-dependency-install"]:
        macos_dependency_install()
    else:
        unittest.main()
