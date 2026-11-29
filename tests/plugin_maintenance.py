"""Exercise the shipping Inno maintenance code with two private, tiny bundles."""
import ctypes
import os
import subprocess
import sys
import tempfile
import uuid
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "packaging"))
from plugin_choices import maintenance_files, windows_files


def run(iscc, stage):
    windows = ROOT / "packaging/windows"
    install = stage / "installed"
    payload = stage / "payload"
    common = stage / "common"
    plugins = [dict(code="Test", name="Example One", group="effects"),
               dict(code="Two2", name="Example Two", group="effects")]
    def module(root, p):
        name = p["name"] + ".vst3"
        return root / name / "Contents/x86_64-win" / name
    for p in plugins:
        binary = module(payload, p)
        binary.parent.mkdir(parents=True)
        binary.write_bytes(b"fixture")
    windows_files(stage, plugins)
    maintenance_files(stage, plugins, payload, payload)
    appid = str(uuid.uuid4()).upper()
    def isolated(text):
        return (text.replace("{commoncf64}", str(common)).replace("{commonprograms}", str(stage / "shortcuts"))
                .replace("{commonpf64}\\OSTF Studio VST3", str(install))
                .replace("24B8E27B-6719-48E3-8F10-122734FA07F7", appid)
                .replace("PrivilegesRequired=admin", "PrivilegesRequired=lowest")
                .replace("HKLM64, PluginUninstallKey", "HKCU, PluginUninstallKey"))
    def write(name, data):
        (stage / name).write_text(data, encoding="utf-8-sig")
    for name in ["PluginMaintenance.iss", "StudioVST3.iss"]:
        script = isolated((windows / name).read_text(encoding="utf-8-sig"))
        write(name, script.replace("..\\..\\assets\\AppIcon.ico", str(ROOT / "assets/AppIcon.ico")))
    write("files.iss", isolated((stage / "files.iss").read_text(encoding="utf-8-sig")))
    subprocess.run([iscc, "/Q", "/DAppVersion=1", "/DBinaryVersion=1.0.0.0", f"/DOutputDir={stage}",
                    f"/DEffectsDir={payload}", f"/DReceiptDir={stage}", f"/DHelperComponents={stage}/helper.iss",
                    f"/DPluginFiles={stage}/files.iss", str(stage / "StudioVST3.iss")], check=True)
    # Older installers use the same pack ID and Inno component list without receipts.
    old = (stage / "StudioVST3.iss").read_text(encoding="utf-8-sig").split("#include PluginFiles")[0]
    old = old.replace("OutputBaseFilename=OSTF-Studio-VST3-Setup", "OutputBaseFilename=legacy-pack")
    write("legacy.iss", old + "#include PluginFiles\n[Code]\nfunction InstallPayload(const Code: String): Boolean;\nbegin Result := True; end;\n")
    subprocess.run([iscc, "/Q", "/DAppVersion=1", "/DBinaryVersion=1.0.0.0", f"/DOutputDir={stage}",
                    f"/DEffectsDir={payload}", f"/DHelperComponents={stage}/helper.iss",
                    f"/DPluginFiles={stage}/files.iss", str(stage / "legacy.iss")], check=True)
    setup = stage / "OSTF-Studio-VST3-Setup.exe"
    manager = install / "Manage OSTF Plug-ins.exe"
    root = common / "VST3/OSTF Studio"
    def apply(exe, *args):
        # Windows can launch the installed manager through an 8.3 directory alias.
        if exe == manager:
            alias = ctypes.create_unicode_buffer(32768)
            length = ctypes.windll.kernel32.GetShortPathNameW(str(install), alias, len(alias))
            if 0 < length < len(alias):
                exe = Path(alias.value) / manager.name
        log = stage / "maintenance-test.log"
        try:
            subprocess.run([exe, "/VERYSILENT", "/SP-", "/SUPPRESSMSGBOXES", "/NORESTART",
                            f"/LOG={log}", *args], check=True, timeout=90)
        except subprocess.CalledProcessError:
            if log.exists():
                print(log.read_text(encoding="utf-8-sig", errors="replace")[-5500:], flush=True)
            raise
    try:
        apply(stage / "legacy-pack.exe", "/TYPE=custom", "/COMPONENTS=Test")
        assert not (install / "Components/Test.receipt").exists()
        apply(setup, "/TYPE=custom", "/COMPONENTS=Two2")  # ordinary update stays additive
        assert all(module(root, p).is_file() for p in plugins)
        extra = root / "Example One.vst3/Contents/My preset.txt"
        extra.write_bytes(b"keep")
        other = root / "Unrelated.vst3"
        other.write_bytes(b"keep")
        module(root, plugins[1]).write_bytes(b"already updated")
        apply(manager, "/MAINTAIN=1")  # restore both receipts, independent of the last setup selection
        assert module(root, plugins[1]).read_bytes() == b"already updated"
        # A mapped/locked module must remain manageable when it can be closed.
        from ctypes import wintypes
        kernel = ctypes.WinDLL("kernel32", use_last_error=True)
        kernel.CreateFileW.argtypes = [wintypes.LPCWSTR, wintypes.DWORD, wintypes.DWORD, ctypes.c_void_p,
                                       wintypes.DWORD, wintypes.DWORD, wintypes.HANDLE]
        kernel.CreateFileW.restype = wintypes.HANDLE
        kernel.CloseHandle.argtypes = [wintypes.HANDLE]
        handle = kernel.CreateFileW(str(module(root, plugins[0])), 0x80000000, 1, None, 3, 0, None)
        assert handle != ctypes.c_void_p(-1).value
        try:
            locked = subprocess.run([manager, "/VERYSILENT", "/SP-", "/SUPPRESSMSGBOXES", "/NORESTART",
                                     "/MAINTAIN=1", "/TYPE=custom", "/COMPONENTS=Two2"], timeout=90)
            assert locked.returncode != 0 and (install / "Components/Test.receipt").exists()
        finally:
            kernel.CloseHandle(handle)
        apply(manager, "/MAINTAIN=1", "/TYPE=custom", "/COMPONENTS=Two2")
        assert not module(root, plugins[0]).exists() and module(root, plugins[1]).exists()
        assert extra.read_bytes() == other.read_bytes() == b"keep"
        apply(manager, "/MAINTAIN=1", "/TYPE=custom", "/COMPONENTS=Test")
        assert module(root, plugins[0]).exists() and not module(root, plugins[1]).exists()
        apply(manager, "/MAINTAIN=1", "/TYPE=custom", "/COMPONENTS=")
        assert not any(module(root, p).exists() for p in plugins) and extra.exists() and other.exists()
    finally:
        uninstall = install / "unins000.exe"
        if uninstall.exists():
            subprocess.run([uninstall, "/VERYSILENT", "/SUPPRESSMSGBOXES", "/NORESTART"], check=True, timeout=90)
    print("Windows plug-in maintenance: add, restore, remove, reinstall, remove all and preserve foreign files passed")


if __name__ == "__main__" and os.name == "nt":
    with tempfile.TemporaryDirectory(prefix="ostf-maintenance-test-") as folder:
        run(str(Path(sys.argv[1]).resolve()), Path(folder))
