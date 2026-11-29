# Packaging and releases

## Actions and Releases

- Development pushes and pull requests run lightweight checks. The product workflow runs only on manual dispatch. It compiles the standalone and VST3s in the same Release tree on standard Windows x64 and Apple silicon runners. Temporary product artifacts are retained for three days.
- Check published releases and drafts, advance the numbered public alpha once in CMake, and update the affected manuals, translations, gallery entries and CHANGELOG. Review the source delta against the last published tag and integrate the verified release change into main.
- Dispatch **OSTF Studio cross-platform build** on main with **prerelease** and the matching tag. The workflow verifies eligibility first, then runs both native builds, full regression suites and install checks. The release job uses the successful artifacts from that run to verify size and SHA-256 in a draft, then publishes with Latest disabled.
- Re-run failed jobs on the original run to reuse successful artifacts. A different source revision needs both builds from that new SHA. Record the candidate version, commit and Actions run ID for resumption. Verify all three public downloads against their published digests. Preserve prior tags and assets, including older Intel and Portable products.
- Use pinned vendor and compiler caches. Keep normal development and documentation checks separate from product packaging. Reuse valid screenshots and refresh the pages for changed controls. For transient failures retry at most twice without a change, then diagnose the cause.

### Web ChatGPT guide at every release

1. On the release candidate, open `evening-walk.ostf` as a whole song and import `evening-walk.mid` as a new song. Compare the two parts, tempo and note positions. Use `motif-study-solo.mid` for all three multitrack MIDI routes: drop the file and choose one part, place result rows on both an existing and a new track, then open all three parts as a new song. Check the menu and confirmation labels against both language editions.
2. Open `motif-study.ostf`. Follow the existing-song instructions in the guide to place just the guitar part from `motif-study-solo.ostf`. Check the source chooser, destination track, insertion origin, any chord review, the first guitar onset halfway through beat one of bar 9 and the existing Melody and Bass. If placement changes, document the route that works in the candidate.
3. Bring both editions of the illustrated guide and the affected prompt examples into line with the result. Replace any diagram or screenshot that shows a changed action. Confirm the one-note prompt matches an editable OSTF version and that the completed OSTF is the source of the MIDI. Bump the **target release tag** on both track-application chapters after reviewing them.
4. Record the candidate revision, platform, actions actually tried and remaining verification in HANDOFF. Run `python tests/illustrated_guides.py`. Both the lightweight and product workflows verify the two guides reference the candidate tag. [Japanese instructions](manual/chatgpt-files.ja.md#apply-to-tracks) · [English instructions](manual/chatgpt-files.en.md#apply-to-tracks)

The CMake project version is the numeric product version. The Git tag identifies the exact released version, including a suffix for pre-releases. Use the GitHub Actions run number (`GITHUB_RUN_NUMBER`) and run attempt (`GITHUB_RUN_ATTEMPT`) to identify CI builds and reruns. Use the GitHub Release publication date as the release date and retain the generated release notes with the assets.

| Package | File |
|---|---|
| Windows x64 installer | `OSTF_Studio_<version>_Windows_x64_Setup.exe` |
| macOS arm64 disk image | `OSTF_Studio_<version>_macOS_arm64.dmg` |
| Matching source and build inputs | `OSTF_Studio_<version>_Corresponding_Source.tar.gz` |

The release guide checks run with `python tests/illustrated_guides.py` and `bash tests/release-version.sh`. The latter checks the alpha sequence against published release metadata and ignores drafts when calculating the next number.

## Windows install and upgrade

Setup updates the current user's application in its previous directory using the existing Inno Setup `AppId`. Select the desired categories or individual VST3s on the components page. An administrator-approved helper installs the selection in `%CommonProgramFiles%\VST3\OSTF Studio`. Its uninstall entry is **OSTF Studio VST3 Plug-ins**. To add plug-ins later, rerun Setup. Previously installed plug-ins are retained when unchecked. Save and close a DAW before updating a changed binary it has loaded. Interactive Setup offers to continue with the application alone if elevation or shared installation fails.

For unattended Setup, use `/TYPE=full`, `/TYPE=apponly`, or `/TYPE=custom /COMPONENTS="studio,composition\Ose1"` for Studio with Scale Editor. Existing scripts can continue using `/TASKS=sharedvst3` or `/MERGETASKS=!sharedvst3`. Both installers write logs to the installing account's temporary directory.

After a successful shared install, Setup checks the class IDs of previous per-user bundles and moves recognized copies to `%LOCALAPPDATA%\OSTF Studio\Previous VST3`. User settings, score files and third-party plug-ins remain outside the installers' inventories. Windows may need the Microsoft Visual C++ x64 Redistributable for binaries built with MSVC.

To package the Windows Release build, use Python 3 and Inno Setup 6. Run the command below from the repository root. Use `-Python` and `-InnoCompiler` to select alternate executables.

```powershell
./packaging/windows/Package.ps1 -AppVersion 0.1.0-preview -BinaryVersion 0.1.0
```

Review [Inno Setup licensing](https://jrsoftware.org/inno-setup/downloads) before commercial use of the packaging workflow.

To build the Windows installer for trying the workstation VST3, pass `-ForDAW` to `Package.ps1`. The output is `OSTF_Studio_VST3_Windows_x64_Setup.exe`. Both Windows installers start with the application and every plug-in selected, including on a repeat interactive run. Users may choose the `daw` preset or pass `/TYPE=daw` for just the workstation plug-in and the demo devices. The plug-in list comes from the production session in the embedded Paper Lantern Replies project. The shared installer retains the same component IDs and VST3 locations for upgrades.

The Windows alpha enables ASIO under the GPLv3 SDK option and also supports WASAPI. Drivers are supplied separately by the hardware manufacturer. The macOS build uses Core Audio. Keep the license texts, upstream notices and the corresponding source available alongside every release. [Distribution licenses](../licenses/NOTICE.md)

Windows packages currently have no Authenticode signing configured or verified. Validate the installed standalone and VST3s on Windows independently of compilation and archive verification.

The Windows development Setup also caches the elevated plug-in pack under its machine installation directory. **Programs and Features → OSTF Studio VST3 Plug-ins → Change** reopens this copy. In this window, clearing a checked device removes its recorded files. Normal Setup and unattended /COMPONENTS installations remain additive. The manager retains previous selections as individual component receipts. Test both an upgrade from the previous installer and a remove/reinstall cycle with a locked plug-in and a foreign preset using tests/plugin_maintenance.py.

## macOS signing and notarization

Run **Install OSTF Studio and VST3.pkg** in the DMG. The customization page lets the user choose which VST3s to install in `/Library/Audio/Plug-Ins/VST3`. The application goes in `/Applications`. To build a native DMG, use `python3 packaging/macos_package.py <numeric-version> --arch arm64` on the matching Mac runner. The packaging workflow checks the selection of Scale Editor with its required Studio application and then installs all plug-ins and verifies the installed native binaries with lipo.

Both installers read the effect and instrument catalogues under `src/plugins`. Set a plug-in's optional `installerGroup` to `effects`, `instruments`, `composition`, `learning`, `utilities`, or `games` when its user-facing category differs from its catalogue. Categories appear when they contain at least one plug-in. Set `requiresStudio` to `true` for plug-ins that require a Studio project host. Scale Editor uses this flag. Select the workstation VST3 as well for a nested DAW installation. Host integration, a shared code library or an optional drag target does not require installing the application.

The current DMG contains a preview `.app` with no Developer ID signature or Apple notarization. For signed distribution:

1. Obtain a Developer ID Application certificate and import it into a protected build keychain. Store the signing identity and notarization credentials outside the source tree.
2. Sign the app and any nested code from the inside out with Developer ID, a secure timestamp and the hardened runtime. Apply only the entitlements the app needs, then verify the signed bundle with `codesign`.
3. Build the DMG from the signed app and sign the DMG. Submit it using `xcrun notarytool submit <dmg> --keychain-profile <profile> --wait`. Review the notarization log if the submission fails.
4. After acceptance, run `xcrun stapler staple <dmg>` and `xcrun stapler validate <dmg>`. Check the downloaded image with Gatekeeper on a Mac and launch the app from Applications before publishing.

[Apple notarization documentation](https://developer.apple.com/documentation/security/notarizing-macos-software-before-distribution)
