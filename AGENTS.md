# Codex project instructions — OSTF Studio

## Mission
Build a cross-platform, AI-native OSTF-based DAW. OSTF is the canonical musical score; OSTFP is the standard project container. This repository is **a UI bootstrap only**, not a completed DAW.

## Development and GitHub workflow
- Drive development through natural-language Codex requests. Automate source changes, tests, Git operations and GitHub Actions builds where practical.
- Work on feature branches and record changes in commits. Review the diff and verify tests before integrating into `main`. Follow the applicable permissions and approvals for pushes and integration. Release publication is a separate operation.
- Preserve source files and commit history. Check existing design and behavior before changing them, and limit changes to the requested scope.
- Maintain the feature inventory, roadmap and implementation status in `README.md` and `docs/ARCHITECTURE.md`. Distinguish implemented, in progress, and unimplemented features. Record CI compilation, tests, packaging and real-device app verification independently. Report unresolved failures and unverified behavior by platform.
- Read `HANDOFF.md` when resuming development. Update it in the same change as significant implementations, fixes or validation results. Keep branch context, platform verification and unresolved work reproducible from a fresh clone.

## Do not fabricate OSTF standard details
- Start each development task by reviewing the official SDK scope and developer guide. Compare existing Studio code with applicable examples, APIs and fixtures before implementing or revising behaviour. Record the upstream revision, reusable interface or concrete gap, and regression check for changes involving OSTF. For UI-only work, identify whether the feature touches an SDK boundary. See [SDK integration and update procedure](third_party/ostf-sdk/README.md).
- Adopt SDK APIs with a documented host-independent data contract. Keep Studio-only algorithms, presets, editor attachment and audition in Studio adapters. When reviewing an SDK operation, distinguish independent host support from a Studio-specific integration example.
- For host and plug-in integration, check the official SDK and API examples for reusable interfaces and fixtures before defining a Studio extension. Pin the upstream revision and include its license when adopting code. Identify the host features needed to execute a tool separately from its VST3 discovery contract.
- For every format change, consult the current default branch, STATUS.json, registry and releases in the [official OSTF repository](https://github.com/yoh-nak/Open-Song-Timeline-Format). Check the released specification, schemas and examples for the particular file version. Record the reviewed revision and test fixtures when adding support. Keep historical readers and their pinned schemas reproducible. A draft or SDK milestone alone does not enable a new writer.
- The official spec governs exact key names, normative package structure, hash links, vocal, production and distributed profiles. No guessed fields.
- .ostf score must remain portable and DAW-independent. Hardware IDs/credentials stay in local settings, not the score.
- OSTFP should preserve supported session metadata and assets without embedding third-party plugins or proprietary binaries.
- Support standalone `.ostf` save/import/export alongside `.ostfp` projects. Prioritize OSTF TEXT copy, paste and partial import. Keep DAW production settings separate from the canonical score, and preserve OSTF portability and compatibility.

## Build + tooling
- After each development task, include the verified absolute path to the latest local OSTF Studio executable in the final reply. Say if the executable does not include the changes or if no local build was found. List any required launcher separately.
- C++20, JUCE 9.0.5, CMake 3.22+. Use shared source for Windows x64 and macOS arm64. Keep platform-specific code at its integration boundary.
- Keep core/model code independent of OS and JUCE wherever practical.
- Use the persistent Ninja tree by default. Run `python tools/build.py`, or pass `--target OSTFStudio` or a device target. Run `python tools/build.py --core --test` for the JUCE-free core. Use the same generator and toolchain in each tree.
- Follow [Incremental builds](docs/BUILDING.md) for parallel job budgets, compiler caches, release validation and isolated clean builds. Keep existing build directories during normal development. Keep version strings, device wrappers, DSP, validation and future SDK code in their own dependency scopes. Benchmark PCH changes before enabling them.
- Investigate and fix reproducible Windows or macOS build failures where possible. CI compilation, test results, and package generation are separate from real-device app behavior.

## Builds, distribution and updates
- Run lightweight development checks on pushes and pull requests. Build product installers only on explicit dispatch, in Release, using standard Windows x64 and Apple silicon runners. Reuse pinned dependencies, compiler caches and valid artifacts for the same commit, configuration and version. Keep temporary packages for three days.
- Publish only explicitly authorized releases, using a unique Git tag for each version. Preserve all previous tags, Releases, assets and release history. Reject duplicate releases. Support stable releases and explicit pre-releases.
- Publish the current 1.0.0 public alpha series as numbered GitHub pre-releases, starting with `v1.0.0-public-alpha.1`. The experimental tags `v1.0.0-alpha.1` through `v1.0.0-alpha.3` identify earlier builds. Increment the public alpha number for the next authorized publication. Switch to a stable release only on explicit instruction.
- Advance the public alpha number only for an authorized publication. Keep the same number and revision when retrying an upload. Preserve prior downloads. Build and test Apple silicon and Windows x64 from the same revision, verify versioned assets in a draft, and publish the alpha as a pre-release with Latest disabled.
- Compare against the previous published alpha. Update affected illustrated guide sections, catalogue entries, translations, CHANGELOG and limitations against the release candidate. Reuse current screenshots when the UI matches. Verify the public asset downloads after publication. Follow the Web ChatGPT guide checklist in `docs/RELEASING.md` for whole-score opening and track placement at every release.
- When import or track-placement behavior changes, update both Web ChatGPT guide editions, relevant images, and examples in the same change. Verify whole-song, individual-part, and multitrack MIDI placement again against each release candidate.
- License original Studio application and bundled VST3 code under GPL-3.0-only. Distribute JUCE under AGPLv3 and the Windows ASIO SDK under GPLv3, retaining third-party notices. Include the matching corresponding-source archive in each Release.
- Publish only after both platform builds and required tests succeed. Include one combined Windows Setup.exe, one native arm64 DMG containing the combined installer, the corresponding source and release notes in the same Release. Track the product version, CI build number and publication date as described in `docs/RELEASING.md`.
- Detect existing installs and update safely. Preserve OSTF, OSTFP, audio assets and local settings. Uninstall only installer-owned files and shortcuts. Preserve external plugins and user data.
- Preserve old Intel and Portable downloads. New Intel, Universal, Portable, additional architectures and plug-in formats require a separate explicit request. Keep normal alpha numbers unchanged across retries. Re-run failed jobs for the same SHA and record the run ID, SHA and outstanding work when interrupted. Keep existing fast regressions and use targeted tests for changes; run broader coverage when shared systems change.
- Document signing and validation for each platform. Track Windows Authenticode, macOS Developer ID and macOS notarization separately.

## Architecture expectations
1. Global Musical Timeline: sections/chords/key/meter/tempo/phrasing etc. over aligned track lanes.
2. Separated source musical time, finite performance plan time, session/audio clock.
3. OSTF TEXT import/export, clipboard, range export and merge, with explicit approval for destructive edits.
4. MIDI editing, SMF Type 1 export, Synthesizer V SVP conversion with versioned mapping, VST3/AU hosting and future ARA. Verify any automatic SVP integration against documented vendor APIs.
5. Multi-device audio engine: ASIO/WASAPI/CoreAudio separated; plan for independent clocks, buffering/resampling/latency compensation.
6. AI composition, arrangement and performance assistance use validated proposals and diffs applied at safe musical boundaries outside the audio callback.
7. Remote collaboration and playback sync exchange edit, intent and transport events and account for network latency.
8. Support audio import and playback. Audio files remain optional in OSTFP and independent of the portable score.

## Development discipline
- Label mock controls/data as demo; avoid fake functionality.
- Keep API keys, credentials and personal settings out of Git. Users explicitly configure OAuth/API credentials.
- Respect JUCE, Tracktion Engine, Steinberg, ARA and plugin vendor licensing. Distribute paid plugins, audio libraries and third-party content only with permission. The long-term distribution goal is free access with optional donations, subject to dependency licensing.
- Add automated coverage for new features where practical and a regression test for each new implemented domain rule.
- Do not modify canonical OSTF spec from inside the DAW without explicit authorization.
