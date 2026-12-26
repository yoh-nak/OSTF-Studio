# OSTF Studio development handoff

## 2026-12-26 — Output inspector and individual take velocity

- Branch `codex/track-inspector`. Select output rows for mute, volume and docked FX. Outputs and derived degree/function lanes show an explanation in the lower editor. Each MIDI take reads the peak enabled note onset in its own clips per playhead interval. Memo controls are detached, retaining LaneMemoEditor and stored notes for redesign.
- Reviewed SDK 1.1.28 scope and developer guide at `79bc4952583accfb0d1d65a9db8c9f11f8637ecc`. Studio UI uses existing compOutputNotes, routing and session data. No SDK boundary or format changes.
- Local Windows x64 Release `build-win-plugins/OSTFStudio_artefacts/Release/OSTFStudio-OutputInspector.exe` passed 17 targeted CTests. Track view smoke covers output selection and volume sync, derived lane visibility, take velocities and memo retention. Reviewed output, degree and take snapshots. Physical audio, macOS, CI and packaging unverified.

## 2026-12-26 — Output strips, key distance and section-specific takes

- Branch `codex/track-inspector`. Output rows default to 100 px with mute, volume, FX and the shared analyzer. Global headers open tools without wrench buttons. The inspector no longer shows the prompt guide.
- Take strips follow the selected clip group, otherwise the playhead. The target includes track, group, comp and tick range. Only the sounding row displays its parent signal during playback or headphone audition. Take notes now live in the clip inspector. Major and natural minor changes show shared pitch classes using existing Camelot codes.
- Reviewed the pinned SDK 1.1.28 scope and developer guide at `79bc4952583accfb0d1d65a9db8c9f11f8637ecc`. This uses existing Studio comp selection, playback analysis and note storage. No SDK boundary or format change.
- Windows x64 Release `OSTFStudio-MixLanes.exe` built in build-win-plugins. All 17 targeted CTests passed after increasing the GM drag test viewport and checking both endpoints (previous check 205). Reviewed output and take snapshots. Regression coverage in `track_view_smoke.cpp` includes adjacent groups, note round-trip, output analyzer layout and key distances. macOS, CI, packaging and physical audio devices unverified.

## 2026-12-26 — Clip inspectors, individual lane heights and audio input peaks

On `codex/track-inspector` after 785ac05, select a global, lyric or take
clip to inspect its range and available actions. The tools panel is the
same docked rack used by musical tracks. Child clips share their parent
track's tools. Drag the bottom edge of a lane to override its height for
the view. Double-click to fold or restore. Degree clips show the recognized
progression and a highlighted segment within that progression. Audio track
headers show the routed stereo input peaks in the WAV chooser's hit area.
The meter shares the existing input-gain path and leaves output analysis intact.

Reviewed SDK 1.1.28 scope and developer guide at 79bc4952583accfb0d1d65a9db8c9f11f8637ecc.
The changes use the existing Studio theory, tool owner, clip and monitor
interfaces. No SDK, portable score or project format changes. Per-lane
heights are transient. Build OSTFStudio on a fresh checkout. The local
Windows Release build uses MSBuild TargetName=OSTFStudio-ClipLanes.
Rebuilt OSTFStudioAssets and verified Japanese clip navigation text in
the executable. All 17 Windows x64 Release CTests listed in the next
entry passed on this build. Set OSTF_EXPANDED_PNG for cc_demo and
OSTF_INPUT_HEADER_PNG for pitch_demo to reproduce the inspected images.
The latter uses synthetic left and right levels and checks WAV hit testing.
Manual audio hardware and external tool verification, macOS, CI and
installer validation are outstanding.

## 2026-12-26 — Global timeline lanes and inspector rename

On `codex/track-inspector` after c328f0f, double-click a source name in the
inspector. Return or focus loss commits the existing rename transaction.
Escape cancels. The global timeline uses the arrangement heading style and
shows playhead values. Open the Theory Guide for per-chord degrees and a
second strip spanning recognized progressions. Global header clicks open
the lane rack, while clip clicks keep the existing global editing commands.
The prompt guide moved below the rack. Song notes are preserved in session
data without the old editor. Take notes remain editable.

Reviewed SDK 1.1.28 scope and developer guide at 79bc4952583accfb0d1d65a9db8c9f11f8637ecc
and Studio's Scale Editor and TrackTool interfaces. Placement uses an optional
Studio lane key per globalTools entry. Legacy slots load on Scale. Discovery
and runtime support remain OstfGlobal and globalScope. Per-lane placement
does not expand the plug-in's operations or change portable OSTF.
Use OSTFStudio on a fresh build. Local Windows MSBuild used
TargetName=OSTFStudio-Timeline with the existing Release dependencies.
All 17 Windows x64 Release checks passed against OSTFStudio-Timeline.exe
using a copy of CTestTestfile.cmake pointed at that executable. Run the
ostf_studio_ tests cc_demo, track_view, theory_guide, track_tools, core_tests,
ostfp_tests, languages, transport, pitch_demo, guitar_takes, live_session,
vocal_piano, piano_edits, gm_plugin, instruments, stock_effects and plugin_focus.
Set OSTF_TIMELINE_PNG during cc_demo to reproduce the inspected screenshot.
The send test now scrolls the bounded viewport to verify each of eight sends.
Manual device, third-party tool, macOS, CI and installer checks are pending.

## 2026-12-26 — Inspector editing and bundled VST3 recovery

Branch `codex/track-inspector` extends 98ae4b1. The name button reuses the
inline track rename transaction. Ø shares the inspector polarity state.
The send viewport shows three or four rows and scrolls up to return eight.
Tests cover button readiness when loading, confirmation, external MIDI,
polarity mirroring, the last send and the actual development catalog.

Ported the audio device and host compatibility changes from 3bbd3a8 through
4969bed. Retain the existing SDK Singer and tool integrations. SDK scope
and developer guide reviewed at 79bc49525. No OSTF schema or SDK change.
Build the changed VST3 targets as well as Studio. StudioEffects/Release
takes precedence in the local Release tree. Historical Pad is a test fixture.

Windows x64 Release passed 11 Studio checks including track_view, cc_demo,
stock_effects and instruments, 19 DSP, host and SDK checks and six installer
choice tests. The running default executable stayed open. MSBuild used
TargetName=OSTFStudio-InspectorPlus with built dependencies, and the local
CTest file in build/inspectorplus-tests targets that executable. A fresh
build uses the ordinary OSTFStudio target. Checked the CC demo and the
eight-return snapshot. No macOS, CI, installer build or hardware listening
verification in this change.

## 2026-12-26 — Inspector switches, clip overlays and instrument browsing

On `codex/track-inspector`, select a MIDI track and use Plug-in Browser
in the instrument section. Double-click an instrument to assign it to the
currently selected track. The clip buttons select one overlay mode, including
All and Off. M/S/arm/cue mirror the track strip. Pan and sends use horizontal
sliders only in the inspector. Ø reverses both channels after inserts and
before cue, sends and output. External MIDI has no local polarity control.

Reviewed SDK 1.1.28 at 79bc4952583accfb0d1d65a9db8c9f11f8637ecc.
The existing Studio mixer host data stores optional invertPolarity (absent
means false). No portable score, SDK or plugin discovery contract changes.
The default executable was running during the final link. MSBuild used
TargetName=OSTFStudio-Controls with previously built dependencies. A local
copy of CTestTestfile.cmake pointed to the resulting Windows x64 Release
`build-win-plugins/OSTFStudio_artefacts/Release/OSTFStudio-Controls.exe`.
Use the normal OSTFStudio target on a fresh build. Keep piano_edits in
the regression set. Undoing CC edits exposed stale curve indices when
the inspector updated before the automation lanes were rebuilt.
All 17 Windows Release CTests passed with the ostf_studio_ prefix
(core_tests, ostfp_tests, languages, transport, cc_demo, pitch_demo,
guitar_takes, live_session, track_view, vocal_piano, piano_edits,
theory_guide, gm_plugin, instruments, stock_effects, plugin_focus,
track_tools). Inspected the CC demo screenshot.
Physical devices, third-party instrument interaction, macOS, CI and packaging
remain unverified for this change.

## 2026-12-26 — Instrument inspector and MIDI velocity

On `codex/track-inspector`, select a MIDI part and use Edit in the inspector
to open its local or shared instrument. External MIDI output uses the full
meter lane for note velocity. SDK 1.1.28 scope and guide at
79bc4952583accfb0d1d65a9db8c9f11f8637ecc reviewed. Studio measures MIDI
buffers at the existing JUCE and MIDI destination boundaries. No SDK or
file format changes.

Windows x64 Release linked as OSTFStudio-Instrument.exe while earlier
builds were running. A CTest definition copy pointed to that executable.
All 12 tests from the selected track entry plus ostf_studio_gm_plugin
and ostf_studio_instruments passed. Reproduce with the regular OSTFStudio
target, Release CTest and the same fixtures. Transport covers channel peaks,
external playback, monitored input and silent audio with a simulated port.
Set OSTF_HARDWARE_MIDI_PNG to a PNG path for the cc_demo routing snapshot.
Reviewed the software and simulated external layouts. Physical MIDI ports,
audio hardware, macOS, CI and packaging are unverified.

## 2026-12-26 — Stacked inspector and plug-in selection

Branch `codex/track-inspector` supersedes the tab layout below. The mixer, FX
and tools share one viewport. Use the left rack handles to reorder slots.
The insert dialog filters compatible descriptions at click time by maker,
category and all search words. The instrument menu offers the same chooser.
Reviewed SDK 1.1.28 scope and developer guide at 79bc4952583accfb0d1d65a9db8c9f11f8637ecc.
Studio reuses advertisesTrackTool and the existing host checks. Discovery,
tool execution and file formats are unchanged.

The previous Inspector build was running, so the local Windows x64 Release
target used MSBuild TargetName=OSTFStudio-Rack. Use the normal OSTFStudio
target on a clean checkout. All 12 Windows CTests listed below passed with
the rack executable, and both snapshots were reviewed. Set OSTF_OPENING_TAKES_PNG
and OSTF_PICKER_PNG to absolute PNG paths and run the live_session and cc_demo
tests. The picker fixture uses 300 synthetic descriptors. The cc_demo test
also checks drag reordering of two saved FX references. The guitar_takes
test covers dragging and bypassing tools. No macOS, CI, packaging, manual
audio or third-party catalog verification for this change.

## 2026-12-26 — Selected track inspector

Branch `codex/track-inspector` builds on `codex/sdk-1-1-28`. Studio UI only.
Reviewed SDK 1.1.28 scope and guide at 79bc4952583accfb0d1d65a9db8c9f11f8637ecc.
Tool discovery, host transactions, metering DSP and file contracts are unchanged.
Select a track in Paper Lantern Replies and switch Mixer, FX and Tools on the left.
View → Track inspector overrides the automatic 920 px visibility threshold.
Global tools and output FX still use callouts. Clear the drum grid binding before
replacing the project because inspector changes can resize it before editor refresh.

Windows x64 Release built locally in build-win-plugins. The running app locked
the default binary, so MSBuild linked OSTFStudio-Inspector.exe in the same Release
directory. A local CTest definition copy targeted that binary. For a fresh build
use the normal OSTFStudio target and run Release CTest with the ostf_studio_ prefix
for languages, transport, cc_demo, pitch_demo, guitar_takes, live_session, track_view,
vocal_piano, track_tools, piano_edits, stock_effects and plugin_focus. All 12 passed
after the narrow layout and drum binding fixes. Reviewed two demo snapshots.
Manual listening, hardware I/O, macOS, CI and packaging remain unverified.

## 2026-12-26 — Single-note SDK pitch export

Studio `codex/sdk-1-1-28` uses SDK 1.1.28 (79bc49525) and `codex/studio-singer-128` (7c2a65a90). Right-click a single pitch note for offline source WAV export. The SDK needs a measured voiced contour and limited mono PCM16 input. Keep general analysis and AudioPitchWarp unchanged. Windows x64 Release built locally. CTest passed sdk_pin, audio_pitch_render, sdk_pitch_copy, studio_languages, studio_transport, studio_pitch_demo and studio_vocal_piano (ostf_ prefix). Build SDK examples/pitch_pcm.cpp as C++17 with sdk/portable-dsp/include, then run `python sdk/portable-dsp/examples/check_studio_pitch.py --probe <ostf_pitch_probe> --reference <pitch_pcm>` from the SDK checkout. Median pitch matched within 1e-8 Hz and PCM matched exactly at 16, 44.1 and 48 kHz. GUI interaction, listening, macOS, CI and packaging remain unverified.

## 2026-12-26 — Region positions and strict Lite results

Branch `codex/sdk-1-1-28` uses SDK `79bc4952583accfb0d1d65a9db8c9f11f8637ecc`.
Package frame queries accept an optional region ID. The SDK maps the exact
source tick through native or fit playback. A position alone does not imply
that a region is active. Strict Lite copies use SDK conversion results while
preserving the wrapper consent and refusal paths.

Windows x64 Release and 11 focused CTests passed locally. The SDK writer run
covered native lookup and a position outside the crop. With the final Release
test executable as the argument, `tests/sdk_midi_entry.py` covered fit lookup
in both editions and `tests/sdk_lite.py` verified copy and refusal cases.
SDK comparison passed for 27 files and 3 generated files. No CI, macOS,
packaging or physical audio device verification for this change.

## 2026-12-26 — Frame lookup and edition preflight

On `codex/sdk-1-1-28`, SDK commit `79bc4952583accfb0d1d65a9db8c9f11f8637ecc`
maps a frame from score or packaged plan start to an exact source tick. The
visit-selection fixture tests a section gap, a tempo change, a repeated visit
and end exclusion. OSTFP 2.0 operation diagnostics remain advisory. Exchange
recovery uses the already checked request for each correlated response.
See `third_party/ostf-sdk/README.md` for the remaining host requirements.

Windows x64 Release built locally in `build-win-plugins`. Eleven focused CTests
passed including SDK timeline and candidate opening. Run the Release
`ostf_studio_ostfp_tests.exe --sdk-writer <repo> <python>` and pass that executable
to `tests/sdk_exchange.py` and `tests/sdk_midi_entry.py` with Python. All three
passed locally. SDK comparison passed for 27 upstream files and 3 generated
files. CI, macOS, packaging and device playback remain unverified for this change.

## 2026-12-26 — Retained Interchange originals and baseline diagnostics

Follow-up to `b26b2a6` on `codex/sdk-1-1-28`. The SDK stays at `79bc4952583accfb0d1d65a9db8c9f11f8637ecc`. See the binding example in upstream `sdk/python/tests/test_bytes.py` and the Studio test in `tests/sdk_project_history.py`. In OSTFP 1.4 choose **Document to extract → Retained original**. Extraction requires an explicitly preserved source, a verified resource binding and matching bytes. No URI is opened. Core 5.4 reference checks and OSTFP 1.4 validation are advisory. The 2.0 candidate and historical readers remain unchanged.

Rebuild the Windows Release targets below. Run `python tests/sdk_project_history.py <absolute-test-executable>` for original bytes, empty content, missing or stale resources, output aliases and prior destination preservation. Windows x64 Release compiled locally and all 11 targeted CTests, the SDK writer and the expanded project history regression passed. The local tree includes unrelated UI and singer changes. CI, macOS, packaging and interactive device checks remain unverified.

## 2026-12-26 — Saved range inspection and local resource checks

Follow-up to `64e050b` on `codex/sdk-1-1-28` uses the same official SDK 1.1.28 pin. Open the clip timeline and choose **Inspect range…**. Source and performance clocks are separate. The 5.4 and 6.0 readers share exact frame positions and Visit segment mapping. The 6.0-only event queries leave the existing editor and 5.4 reader intact. Use **Check local file…** on a standalone resource declaration to compare explicitly selected bytes. No format change.

The synthetic range in `tests/sdk_midi_entry.py` checks negative phoneme offsets, complete gates, zero-valued MIDI, lyrics, fractional frames, interval endpoints and repeat boundaries. The native overview test checks matching, missing and mismatched hashes. The writer regression exercises isolated range requests. The timeline smoke opens the form and rejects an empty interval. Windows x64 Release compiled. All 11 targeted CTests, the SDK writer and MIDI entry regressions passed. Five additional range queries returned the expected events from the pinned SDK examples. Reuse the Windows commands below. Local builds include unrelated working-tree edits. Clean CI, macOS, packaging and real-device behavior remain unverified.

## 2026-12-26 — OSTF SDK 1.1.28

Branch `codex/sdk-1-1-28` started at `dfbdc10`. The tag `sdk-v1.1.28` resolves to `79bc4952583accfb0d1d65a9db8c9f11f8637ecc`. See `third_party/ostf-sdk/README.md` for the scope, generator commands and pinned sources. Studio keeps the existing readers and copy workflow. No format or installer version change.

Use `tests/fixtures/sdk/visit-selection.ostfp` to select fade-plan / fade-repeat in Audio model and comps, then select the room-group Visit override, silence or saved selection. Use `native-regions.ostfp` to move room-region to tick 240 or crop from frame 3 for 3 frames. Confirm and save a separate project copy. Reopen to check the result. Unsupported media, active evidence and device dependencies can prevent staging. Existing live playback, recording, Undo and Core 5.2 editing remain host responsibilities.

Windows x64 used the existing Visual Studio 2022 Release tree `build-win-plugins`. Build `OSTFStudio` and `ostf_studio_ostfp_tests`, then run CTest for core, 5.2, OSTFP, languages, SDK overview, timeline, candidate opening and split contract. This tree lacks automatic Python discovery. Run the test executable with `--sdk-writer <absolute-repo> <absolute-python>`, then run tests/sdk_{lite,arrangement_copy,exchange,project_history,midi_entry}.py with the executable and sdk_copy_tools.py with Studio and the StudioEffects/Release directory. The Windows checks passed locally, including existing VST3 copy proposals and comparison of 27 upstream files and three generated artifacts. The local tree also contained unrelated uncommitted UI and singer work. CI, a clean clone, macOS, packaging, interactive testing of the new dialogs and hardware playback remain unverified.

## 2026-11-30 — File-based project member exchange

Branch `codex/sdk-musical-context` pins official SDK `develop` at `e8bdac6a23dacd24a3d69f3239cb1fd234d1f3d7`. The new Python binding supplies `make_full_project_inventory` and `read_blob_range`. The reader, tools header, licenses and reproducible Python bundle are tracked by the pin manifest. The reviewed package profile is fixed OSTFP 1.4 / Core 5.4, with the Efficient Exchange 1.0 wire example in `reference/ostf-5.4.0/examples/08-efficient-exchange.json`. This change adds no score or container fields.

In **File → Open**, open `tests/fixtures/sdk/04-portable-dsp.ostfp` and choose **Project exchange… → Save inventory…**. Open the saved JSON to request one member. To answer, select the same member in the original project's exchange window and open its request. To recover, select the request and reply JSON files together in the recipient window. The recipient needs only the inventory and messages. SHA-256 and size are checked independently before save. Python 3.11+ is required.

Run `tests/sdk_exchange.py <ostf_studio_ostfp_tests>` with Python 3.11+. The native bridge regression checks every inventory path, exact recovery of the sample's 96,044-byte WAV in two ranges, wrong-member refusals, gaps, mismatched IDs, repeated requests, changed bytes and destination aliases. An optional second argument, the standalone Studio executable, checks opening valid and damaged inventories in the application. Run `tools/check_ostf_sdk.py --upstream <official-checkout>` for fixture and source pins.

Windows x64 standalone and VST3 builds succeeded. The native exchange regression passed, including empty assets, and the standalone application's File → Open accepted valid inventories and rejected altered ones. The SDK writer, project history and visit MIDI regressions passed, along with nine targeted CTests covering the core, language, timeline, transport, SDK contract and external VST3 host. The reproducibility check matched all 24 pinned files and three generated outputs.

Authenticated peer delivery, candidate 2.0 transfer inventory authoring, automatic MIDI state recovery at an arbitrary transport tick and full native editing/undo for 5.4/6.0 remain separate work. macOS builds, distribution packages and physical-device checks were not run for this change.

## 2026-11-30 — SDK project history and mixer inspection during a visit

At the reviewed upstream revision, **Document to extract** uses `read_ostfp_document_bytes` to recover original companions of fixed and candidate packages, including unknown namespaced DSP data. The fixed Production report reads `stored_renderers.alternatives` for the declared graph/asset relationship, its basis and the actual count of saved region references. The CC0 `05-dsp-fallback.ostfp` example exercises that distinction in the SDK writer regression.

**Audio model and comps…** shows the authored slot order, enabled flag and bypass flag through `inspect_production_device_chain` in both package versions. The candidate history view runs `inspect_candidate_generation_input` locally when active generation evidence is declared. It shows the verified context identity or the SDK diagnostic while retaining access to available history.

On `codex/sdk-musical-context`, Studio uses the public SDK at `8b4afbce049993d2edd6f20f9d72c4ae8885499c`. Open a candidate OSTFP 2.0 package and choose **Project history…** in the score overview. A checkpoint copy captures the package as last saved. A project with evidence offers a separate reissue action that lists the affected roles. Restoring an entry writes the original project bytes to a separate file. Studio verifies the SDK output against the record's length and SHA-256 before replacing the chosen destination.

In fixed OSTFP 1.4 or candidate 2.0, open the audio model, choose a visit and tick, then open its mixer and MIDI details. The worker maps the visit tick to a source tick before inspecting production automation. The view shows effective values, routing edges and the original event IDs for earlier MIDI events the SDK could not recover. Full same-version arrangement editing and undo for Core 5.4 and candidate 6, and automatic MIDI state recovery at an arbitrary transport position, remain open.

With Python 3.11+ run `tests/sdk_project_history.py <ostf_studio_ostfp_tests>` and `tests/sdk_midi_entry.py <ostf_studio_ostfp_tests>`. The history regression restores fixed 1.4, native draft and candidate packages byte for byte, chains two checkpoints, checks both evidence roles, and verifies existing destinations survive invalid requests. The visit regression distinguishes source tick 920 from visit tick 120 and checks the interpolated gain, held boolean, disabled route and earlier event in both package versions.

Upstream revision `cc4441d` adds an Efficient Exchange blob-range responder. Its resolver needs a host-provided resource list authorized for the requesting peer. Studio has no such distributed transfer endpoint today. The local document extractor selects a declared member from the user's open package.

Windows x64 Release built the standalone and Studio VST3. Nine focused CTests passed, including external VST3 hosting, the package overview, the SDK timeline and transport. With Python 3.13.9, the history/companion, MIDI entry, arrangement copy and Lite integrations and the full native `--sdk-writer` regression passed. The standalone opened a newly created checkpoint and its byte-identical restored project. All 24 vendored files matched their upstream Git objects and the three generated SDK artifacts reproduced. macOS, packaging and physical MIDI output were not verified for this change.

## 2026-11-30 — Complete arrangement copies and SDK Lite capabilities

`codex/sdk-musical-context` pins the public SDK at `0abc364434ce01494e4e1491cfe33f219493fe2e`. In the score overview, **Score copy format → Editable arrangement (Core 5.2)** saves a compatible full score for the existing arrangement editor. Candidate 6 also offers a fixed Core 5.4 exchange copy. The SDK requires exact migration replay before projecting a candidate. The 5.2 path keeps all score fields, validates MIDI takes, and reopens the result with Studio's historical schema and reader before writing. The package's production documents and audio remain in the source project. A score bound to package assets cannot be detached through the new copy modes. The reader also accepts JSON integers written as integral decimals, as in the released MIDI examples.

**File → Open** and command-line opening recognize standalone Lite 1.0 by its JSON identity, including renamed files. Strict standalone Lite review selects or inspects the installed SDK's declared offer using `describe_capabilities`, `select_offer` and `inspect_implementation_profile`. The per-score conversion result determines whether the user can save. Package-to-Lite review has its own scope.

Reproduce with Python 3.11+ and the built `ostf_studio_ostfp_tests`. Run `tests/sdk_arrangement_copy.py <test-executable>`, `tests/sdk_lite.py <test-executable>`, `tests/sdk_midi_entry.py <test-executable>`, and `<test-executable> --sdk-writer <repo> <python>`. The arrangement regression exercises lyrics, a second track with CC11, alternate takes, staged edits, relative resource paths, embedded resource bindings, and source and destination integrity. To exercise file recognition in the standalone build, copy the upstream 5.4 reference example `01-song.ostfl.json` to `session.json`, set `OSTF_SDK_PYTHON`, and run `--sdk-timeline-smoke <path-to-session.json>`.

Native same-version arrangement editing and undo in Core 5.4 and candidate 6 are still open, as is MIDI state recovery when starting playback inside a visit. Keep the package and score versions separate when assessing future SDK operations.

Windows x64 Release built the standalone application and Studio VST3. Nine focused CTests passed, including external VST3 hosting, SDK timeline, editable 5.2, transport and the tool contract. The arrangement regression reopened a two-track song, changed and saved a melody note with Studio's normal note editor, and checked the second track's CC11 and the lyrics. The SDK writer and visit MIDI regressions passed. Standalone startup checks passed for renamed Lite, generic JSON, refusal of an unsupported Lite version, and the converted 5.2 score. The 24 upstream files and three generated SDK artifacts matched the pin. macOS, physical MIDI output and installer packaging have not been verified for this revision.

## 2026-11-30 — Strict Lite interchange and MIDI events at a visit tick

`codex/sdk-musical-context` uses the public SDK from upstream `develop` at `10af7a619d1c245e5ffbb2816e622e0059d0cc60`. The published Lite 1.0 baseline expands to Core 5.4. The fixed 5.4 reference lock records archive SHA-256 `49e3e9dcc372a83603fc52383598c9429e90b94d8cd3d88e2c84fc2718f7d1cd`. Studio opens named Lite documents in the score overview. Reverse conversion reads saved Core 5.4 or OSTFP 1.4 bytes through the strict SDK converter. Package ID preservation is the default. The optional wrapper-only conversion requires an explicit choice, and the review shows any remaining loss by member and pointer.

In a package's **Audio model and comps…**, inspect a visit at a tick to see MIDI event IDs, tracks, clips and target-note status. The report limits the list to 64 MIDI events and gives an omitted-row count. Full newer-version arrangement editing and MIDI state recovery when starting playback at an arbitrary tick remain open.

Windows x64 Release built the standalone app and Studio VST3. Nine focused CTests passed, including external hosting and transport. With Python 3.13.9, run `tests/sdk_lite.py <ostf_studio_ostfp_tests.exe>` and `tests/sdk_midi_entry.py <ostf_studio_ostfp_tests.exe>` to check the native integration. Both passed, including five chord patterns with repeated or empty bars, project-ID choices, companion loss locations, and MIDI events inside a visit. The standalone `--sdk-timeline-smoke` opened the released `reference/ostf-5.4.0/examples/01-song.ostfl.json` with `OSTF_SDK_PYTHON` set. Verified 24 pinned upstream files and reproduced the three generated SDK artifacts. macOS and hardware MIDI output have not been tested for this revision.

## 2026-11-30 — MIDI take diagnostics and editable clip extraction

`codex/sdk-musical-context` pins the public SDK at `dc02dd26d7d5756e813d964a1fd6eb96a7db0973`. The score worker calls `validate_core_take_groups` for 5.4 and `validate_candidate_core_take_groups` for candidate 6. A standalone score exposes **Check MIDI takes**. The package audio model report includes the same diagnostics for its verified score. The report lists the issue count and the first 64 codes and JSON pointers.

In **Clip and note timeline**, choose an individual pitched MIDI clip and **Save editable clip**. Opening the new Core 5.2 score in Studio enables ordinary arrangement and piano-roll editing. The copy uses the saved clip's notes, MIDI events, source timing and applicable harmony. A muted alternate becomes playable in the copy. The original take selection and package stay intact. Whole-arrangement editing for these newer versions and MIDI state recovery for arbitrary transport seeks remain open.

For a fixed score, `inspect_core_migration_source` supplies the migration blockers. For a fixed package, Studio inspects the source and calls `plan_native_ostfp_migration` to include the affected package member and field. These operations are read-only. Subsequent upstream changes at `d4ec448` and `ade0410` refine the loss report for strict Lite conversion. Studio has no Lite conversion workflow yet.

Reproduce with the SDK writer tests (`ostf_studio_ostfp_tests --sdk-writer <repo> <python>`, Python 3.11+). The candidate silent-comp fixture exercises both source versions, unresolved comp pointers, scale targets and the normal editable reader. Windows x64 Release built the standalone application and Studio VST3. The SDK writer suite and the visit MIDI export regression passed with Python 3.13.9. Verified 23 upstream files and reproduced all three generated SDK artifacts. macOS and physical MIDI hardware remain unverified for this change.

Nine CTests passed, including transport, external VST3 hosting, candidate opening and the SDK timeline. `tests/sdk_copy_tools.py <studio-exe> <StudioEffects/Release>` passed all 16 standalone and package combinations plus its rejection cases with the installed Note Split and Scale Editor. The range tests drive the clip selector and verify that the editable-copy button selects the expected track and clip.

## 2026-11-30 — Visit MIDI setup and velocity edit review

On `codex/sdk-musical-context`, Studio pins the official SDK’s `develop` at `070c08caecffe9043751b816cd015c2c87711c7e`. The upstream changes since `ed3e261` cover CLI diagnostics and verification. Studio calls the public package APIs directly. In **Audio model and comps…**, enter a visit tick to review ordered setup messages and resulting state per logical bus. At the run entry, export SMF or choose a standalone MIDI output. The package report also identifies companion documents requiring review for velocity edits.

Run `tests/sdk_midi_entry.py <absolute-path-to-ostf_studio_ostfp_tests>` with Python 3.11+. It generates fixed and candidate packages from the saved comp fixtures and checks the native worker and SMF round trip. The remaining playback integration concerns ordinary editable 5.4 / candidate 6 arrangements and recovering intervening events on arbitrary seeks. The public MIDI entry inspection describes the start of a continuous run. The existing 5.2 transport handles its own seeks.

Windows x64 Release built the standalone and Studio VST3. The MIDI entry regression and SDK writer suite passed with Python 3.13.9. Eight CTests passed for core, score overview, localization, split contract, SDK timeline, opening the candidate, transport and external VST3 hosting. Verified the 22 pinned upstream files, the three generated artifacts and their reproduction. Physical MIDI output and macOS operation remain unverified for this change.

## Previous SDK integration at ed3e261 — saved Audio Comps and playback inspection

On `codex/sdk-musical-context`, Studio embeds official SDK revision `ed3e261c676e91e56c97c3b4536dacf0d94613cd`. The public Python readers and writers cover OSTFP 1.4 / Core 5.4 and candidate OSTFP 2.0 / Core 6. The released Production 0.7 schema defines the group selection and visit overrides. The 5.4 baseline archive SHA-256 is `49e3e9dcc372a83603fc52383598c9429e90b94d8cd3d88e2c84fc2718f7d1cd`.

Open `tests/fixtures/sdk/audio-comps.candidate.ostfp` and choose **Audio model and comps…**. Stage `alternate-comp` for group `group`, save a project copy and reopen it. In plan `linear`, the first visit explicitly chooses silence, the second follows the new default and the third explicitly chooses `comp`. At tick 120 of the second visit, the source tick is 920 and `n2.split` is active. Tick 240 is outside that visit. The two render fixtures exercise the version-specific refusal and explicit retirement paths. [Fixture provenance](tests/fixtures/sdk/README.md)

For local verification, configure Python 3.11+ in Settings, or run `ostf_studio_ostfp_tests --sdk-writer <repo> <absolute-python>` against the Release build. Check `ostf_studio_sdk_timeline`, `ostf_studio_open_sdk_candidate` and `ostf_studio_external_host` for Studio and hosted integration. The new inspection runs on the song worker. MIDI entry-state restoration during transport and hosting newer-format projects in the editable arrangement remain separate work.

Windows x64 Release standalone, workstation VST3 and reader-test builds passed. All nine targeted CTests passed, including hosted VST3, newer-score overview, timeline, languages, legacy 5.2 and candidate package opening. The Python-backed native writer suite passed for both package versions, including stale and blocked writes, byte-exact retirement history, visit overrides and the exclusive visit-end boundary. The real VST3 copy-tools harness passed 16 save/reopen cases and its negative checks. All 22 upstream files and three generated artifacts matched the pin. macOS, packaging and hands-on playback on audio hardware were not verified in this change.

## Previous SDK integration at ad6215c — musical context and package audio inspection

Branch `codex/sdk-musical-context` updates the product-independent SDK pin to `ad6215c37573ac8a39aeb5a779c2f5d8e740e21e`. In **File → Open**, select a 5.4 or candidate 6 score and open **Musical context**. For the prepared-route fixture, compare the first visit's source tick 480 with performance tick 0 and the session anchor on the second visit. On a package, **Check audio model…** shows model issues, deferred renders and Audio Take Group diagnostics. Configure Python under Settings if needed. The entire operation uses the immutable opened snapshot.

Regression coverage includes the released song, changes of key at a note boundary, a verified candidate route, a stale starting visit, a missing saved Audio Comp, and a score-only package without Production. Run `ostf_studio_sdk_overview`, `ostf_studio_sdk_timeline` and `ostf_studio_sdk_writer` in a GUI-enabled build. When CMake did not discover Python, run `ostf_studio_ostfp_tests --sdk-writer <repo> <absolute-python>` directly. The legacy editor, authoring new Performance Plans and live distributed playback are separate. [SDK connections and remaining work](third_party/ostf-sdk/README.md)

Windows x64 Release standalone and workstation VST3 builds passed. Ten targeted CTests passed, including the JUCE context page, SDK overview, 5.2 reader, external VST3 host, Scale Editor and Note Split. The Python-backed writer suite passed, including the missing-comp pointer and absent Production document. The copy-tools harness passed all 16 edit/save/reopen combinations plus its refusal checks. Verified all 22 upstream files and all three generated artifacts against the pin. macOS and package generation were not tested in this change.

## 2026-11-29 — Public Alpha 3

Published [Public Alpha 3](https://github.com/yoh-nak/OSTF-Studio/releases/tag/v1.0.0-public-alpha.3) on November 29 at 08:20 UTC. The tag identifies `d4fa21076647648e30f24e1f53dd28d013028a9c`. In the [release run](https://github.com/yoh-nak/OSTF-Studio/actions/runs/46240948279), Windows x64 passed all 82 CTests and Apple silicon passed all 81. Compilation took 3m52s and 4m04s respectively. Both compiler caches reported 99% hits. Both packages passed selective and full installation checks. The publication job reused those artifacts on its second attempt after the newly created draft took time to appear in the API list.

All three public downloads were read back and matched their published SHA-256 and byte counts. The release is a pre-release with Latest disabled. Alpha 1 and Alpha 2 remain available. Windows Authenticode, Apple Developer ID signing and notarization are unconfigured. Physical audio interfaces, third-party DAWs and authenticated AI services still need hands-on testing.

The release branch integrated the SDK work through `a854f85` with the earlier public main `6195934`. The installers include the same 58 VST3s as the illustrated guides. The homepage links 14 languages. The bilingual manual shows score-based collaboration and external AI workflows, and explains the future networked playback design. [Release notes](docs/releases/v1.0.0-public-alpha.3.md)

Both native builds compiled at `48f888f`. The first release run stopped at UI tests before packaging. The browser test now checks the SDK proposal hint along with the device name. The track-tools test keeps a consistent workspace size and scrolls the arrangement to the Scale lane before testing the drop. [First release run](https://github.com/yoh-nak/OSTF-Studio/actions/runs/46237840411)

At `9073f70`, all 82 Windows and 81 Apple silicon CTests passed. Windows packaging exposed an installed manager trying to replace itself when launched through a short directory name. The fix was checked with a private two-device install, including locked modules, previously installed plug-ins and user files. The Mac package built, then image verification hit a transient device-busy error. The packaging script now retries that specific error twice on the same DMG and fails immediately for checksum errors. [Second release run](https://github.com/yoh-nak/OSTF-Studio/actions/runs/46239888869)

## 2026-11-29 — SDK section and chord velocity ranges

On `codex/ostf-tools-design`, **File → Open → Clip and note timeline** can offset a section or chord in a 5.4 score, a 6.0 candidate or their matching packages. The range menu filters notes by absolute onset, including pickups in other clips. Repeated offsets build on pending values and clamp to 1–127. Restoring a range restores its original values and inheritance. Track, clip and explicit take/comp ownership continue to limit the edit.

The writer uses `resolve_draft_velocity_target_range` and `resolve_draft_velocity_scope` to verify the selected IDs and onsets against the immutable source. Studio now pins the public SDK at `a577b5ae`, including its candidate readers' vocal-reference checks. The Python writer and the embedded TypeScript standalone title editor both validate lyric and vocal references before installing an edited copy in either format family. The previously listed copy-editor migration points are covered. The full arrangement editor still edits and undoes sessions through Core 5.2. [Scope and reproduction](third_party/ostf-sdk/README.md)

The later upstream Converter changes through `8010f94` check vocal references during version migration. Studio saves these copies at the source version.

Windows x64 Release built the standalone app and the Studio VST3. All 18 targeted CTests and the separate native SDK writer regression passed. The copy-editor regression exercised 16 combinations of edit, note ownership, score version and file type, including a pickup, valid Japanese lyrics and an inactive comp. Broken lyric references left existing destinations intact in both standalone and packaged files. The direct title editor also preserved unchanged source bytes. The pin check verified 22 upstream files and three reproducible generated artifacts. The illustrated guides show the rebuilt range editor. macOS, CI and distribution packaging were unverified for this revision.

## 2026-11-29 — Take and comp velocities, Note Split and Scale Editor in saved copies

On `codex/ostf-tools-design`, the 5.4 and candidate 6.0 copy editor now offers the three operations identified in the previous handoff. Select a take group’s source take or materialized comp output before setting note velocities. The output path calls the public comp resolver and writer with the group and comp IDs. Choosing an inactive comp leaves its adoption and links intact. A source clip with conflicting ownership is ineligible for a take-only velocity write.

For direct notes, the copy editor requests a reviewed Note Split from the installed VST3. Scale Editor receives the selected clip’s absolute tick range and its harmony context. The worker writes accepted proposals using the pinned public standalone or OSTFP APIs. Split-generated notes retain the IDs reserved at preview across save retries. Unsupported companions and references can make an individual file ineligible. Complete the workflow through File → Open → Clip and note timeline, then save a separate score or project.

The official default branch and its status, registry, 5.4 release materials and SDK source were reviewed. The existing SDK pin is sufficient for these operations. The full arrangement editor still works through Core 5.2. Broader editing and undo for 5.4/6.0 in that editor are outstanding. [SDK coverage and test commands](third_party/ostf-sdk/README.md)

Windows x64 Release built the standalone app and the Studio VST3. The actual Note Split and Scale Editor VST3s and the source-take/comp edits passed all eight combinations of operation, score version and file type. The tests reopened the copies and checked the remaining score fields and package members. A rejected split on a lyric-bearing score, ambiguous source ownership and a wrong comp selection preserved the existing destination. All 15 targeted CTests and the separate writer regression passed. The SDK pin matched 22 upstream files and three generated artifacts. The illustrated manual shows the rebuilt timeline. macOS, CI, commercial DAW playback and distribution packaging were unverified for this change.

## 2026-11-29 — SDK project copies and clip velocities

On `codex/ostf-tools-design`, File → Open keeps the verified original archive for OSTFP 1.4 and candidate 2.0. **Save project copy…** can retain the archive exactly or save a changed song title and direct-note velocities. **Clip and note timeline** stages notes from multiple clips using the original track, clip and note IDs. Restoring a pending velocity also restores an inherited value. Save, cancellation and a declined write leave the overview open, so the same edits can be saved as a standalone score. A title change or edited notes do not rename the manifest's project title.

The Python SDK source is embedded from official revision `090659e4fb05beaba04ac0470528125c990bcffb`. Its product-independent public writers enforce the supported companion and dependency rules, including refusal of the 5.4 Expression example. Python 3.11+ is needed for changed project copies and velocity edits. The SDK is bundled. A missing interpreter can be selected during save or under Settings. The existing native reader reopens the completed result before the destination is replaced. The 5.4 release material, candidate registry and official fixtures were checked. Explicit take/comp selection, applying Note Split and Scale proposals to newer files, and general in-place editing beyond 5.2 remain open. [SDK operations and reproducible checks](third_party/ostf-sdk/README.md)

Windows x64 Release built the standalone app and Studio VST3. All 15 targeted CTests passed, including the hosted VST3 and the overview timeline. The separate native writer regression ran against Python 3.13.9. A standalone score, a released-format score-only project, a candidate project with assets and history, and a two-clip candidate velocity edit matched the official TypeScript SDK byte for byte. The SDK pin check verified 22 upstream files and the embedded artifacts reproduced from the pin. macOS, CI, distribution packaging and commercial DAW playback were not verified for this revision.

## 2026-11-29 — Host-independent SDK proposals and score copies

On `codex/ostf-tools-design`, the SDK is pinned at `d787e460d96eb221e92efcdcdca60c78b92498a7`. This revision removes the upstream Studio integration guide and its product acceptance path. Studio owns these adapters and tests. Scale Editor, Velocity Shaper, Velocity Range and Note Split expose the shared draft `IToolProposal`. The browser negotiates each operation and target and uses the SDK request encoder. An older component can serve the existing per-operation interface if it lacks the shared IID. Studio keeps rack attachment, audition, take edits and pattern generation local. Motif Expander requires the actual section-edit interface without requiring its Studio-specific discovery entry.

File → Open accepts **Save score copy…** for standalone Core 5.4 and candidate 6.0 scores and verified scores inside matching packages. Editing the title preserves all other source tokens. A candidate with a current document-dependent extension requires review before changing its title. The general editor still writes through Core 5.2. Saving newer complete production packages and applying general clip/take edits to those files remain open. [SDK boundaries and reproduction commands](third_party/ostf-sdk/README.md)

Windows x64 Release built the standalone app, Studio VST3 and all four tool VST3s. All 24 targeted CTests passed. The independent Windows SDK host compared non-empty proposals from the common and legacy interfaces for every tool, including restored velocity settings. The four official score-copy fixtures matched the public Python SDK output byte for byte. The pin check verified 22 upstream files and both embedded JavaScript modules matched regeneration from the pinned TypeScript. macOS, commercial DAWs, CI and packaging remain unverified for this change.

## 2026-11-29 — Public Note Split proposals and SDK staging

On `codex/ostf-tools-design`, both the Note Split VST3 and the Studio browser use the SDK's revision-1 `INoteSplitProposal`. Select notes in an editable take, then right-click the scanned tool and choose **Suggest splits for selected notes…**. Studio displays the proposed timing and velocity and preserves that proposal until Apply. The default public operation splits each source into four. The assigned track editor also supports patterns that require meter and PPQ.

On Apply, Studio verifies the project, take and selected notes. The SDK checks the edit revision and the host's reserved IDs with `stageDraftNoteSplits`. Studio inserts the new notes in the source take and checks all stored tracks for ID collisions. One Undo restores the original score. For global Scale Editor proposals, Studio now calls `stageDraftScaleAdditions` when preparing the review and again at Apply to check existing placements and the current edit revision.

The official SDK pin is `f498d071a10b6e1ea2ec63e6940b1079061c6ec2`. Reviewed official develop through `f1da73fa06e4c06fe2461918ae0e55c22b456084`, including its later interoperability and persistence tests. The pin check matched 22 upstream files and the generated JavaScript matched regeneration from the pinned TypeScript. The external Windows SDK probe obtained the shipping VST3's proposal for two notes. The official Python SDK wrote and reopened standalone and packaged versions of the eight strokes for Core 5.4 / OSTFP 1.4 and candidate Core 6.0 / OSTFP 2.0. Each reopened package contained the exact standalone score. Studio's interactive editor still writes through its supported Core 5.2 path. [Reproduction and remaining writer integration](third_party/ostf-sdk/README.md)

Windows x64 Release built the standalone, Studio VST3 and Note Split VST3. All 18 targeted CTests passed, including VST3 hosting, rejection of stale and conflicting proposals, take ownership, package reopen, Undo, the demo gallery and opening a 6.0 candidate. macOS, distribution packages and commercial DAW hosts remain unverified for this change.

## 2026-11-29 — SDK proposal validation in the desktop editor

OSTF Note Split sends its previewed strokes through the assigned tool's existing Studio connection. On Apply, Studio rechecks the selection revision and validates the bounded proposal against the original intervals with the official SDK. The first stroke keeps the source ID, additional strokes inherit the source take, and one Undo restores the score. Omitted notes and empty stroke lists stay in the selection. A malformed or stale proposal leaves the project untouched. Older tool versions and previews over 65,536 UTF-8 bytes use the existing settings transaction.

Studio also runs the SDK's VST3 description negotiation, velocity proposal reader and scale proposal reader in the embedded JUCE JavaScript engine. A rejected operation, a changed before-value or a scale conflict prevents an edit. The SDK's version-specific standalone and package writers remain separate from Studio's 5.2 editor. [Integration and reproducible pin check](third_party/ostf-sdk/README.md)

Reviewed official develop at `6a2a6ab433fd6bdce2c9680786113c8264127a3d`. The pin check matched 22 upstream files and the generated JavaScript module. Regeneration from the pinned TypeScript sources matched the embedded code. Windows x64 Release built the standalone, Studio VST3 and Note Split VST3. All 13 targeted CTests passed, including the external test host, desktop tool edits and Undo, SDK proposal fixtures, and older or oversized Note Split requests. macOS, distribution packages and playback in a commercial DAW remain unverified for this change.

## 2026-11-29 — Read-only SDK clip and note timeline

The 5.4 and candidate 6.0 standalone and package readers retain the immutable native score overview. From File → Open, choose **Clip and note timeline** to select tracks, focus a clip and inspect pitched or sound-slot notes. The SDK integrates tempo changes to report exact source-frame boundaries at the chosen rate. Returning to the overview retains its extraction actions. The audio device, transport and editable song use their existing paths.

Official develop was reviewed at 6a70aa83c953dd85b5a0f7405d660fae1d8d170b. All 21 vendored files matched the Studio pin. Changes to upstream scope and installed Node/Python compatibility evidence are recorded separately from the native reader. [SDK coverage and remaining integration points](third_party/ostf-sdk/README.md)

Windows x64 Release built the standalone and Studio VST3. All 13 targeted CTests passed, including `ostf_studio_sdk_timeline`, which opens the official standalone fixture, selects the second clip and checks the same note at 48 kHz and 44.1 kHz. The SDK overview tests also cover tempo changes, fractional positions and missing tempo. To repeat the packaged UI check and capture, run the built standalone with `--sdk-timeline-smoke tests/fixtures/sdk/03-musical-expression.ostfp docs/images/sdk-timeline.png` from the repository root. The capture is in both manuals. macOS, external VST3 hosts and distribution packages were not verified for this change.

## 2026-11-29 — SDK audio resource extraction and musical overview

File → Open now lists WAV sources from the SDK manifest projection. Each bound entry is verified against its specific document and resource when selected. An unbound entry uses the manifest asset ID. The chooser writes the exact verified bytes from the inspection snapshot. The overview also reads the song form and key changes from the native Score projection. [SDK coverage and remaining integration points](third_party/ostf-sdk/README.md)

The official develop HEAD and the SDK checkout both resolved to 07fa1f02f57e9d8cfd59c7a84dc422766d3949ca during review. All 21 files matched the Studio pin at 58ce1897cc3bfd777deee193c1d5b3129e27eaf0. The changed upstream guidance and inventory did not change the adopted native APIs.

Windows x64 Release built the standalone and Studio VST3. All 12 targeted CTests in the command below passed, and the standalone opened the released 1.4 sample in an additional startup check. The SDK overview test exports the 96,044-byte WAV from released and candidate packages after the input stream has closed. It checks the original bytes, the known SHA-256, unbound lookup, rejection of a missing Production resource and preservation of an existing destination. It also checks the section names and a key change with an accidental at a known tick. The native Save dialog was not exercised manually. macOS and packaging were not tested in this change.

## 2026-11-29 — Extract the SDK-verified score from a package

The read-only overview for OSTFP 1.4.0 with Score 5.4.0 and the 2.0.0 / 6.0.0 candidate offers **Extract score…**. Studio opens the bounded archive with the pinned native ZIP, Unicode and Deflate adapters. It obtains the verified score member via prepareOstfpReadOnlyScore and derives both the displayed overview and the saved bytes from that snapshot. The file chooser suggests an unused .ostf name beside the source package. The song worker checks the temporary write before replacing the chosen destination. Extracting preserves the editable project, its save destination and its Undo history. A declared source duration also shows seconds when the SDK can resolve its tempo map.

The official develop branch was reviewed at 1dae0dba7146f75ce1e11179b3336a4cb36acb2d. The SDK pin check against checkout 924a95c0a0b5328bfd715a23f4f1314c9bde6df8 verified all 21 files. Changes to upstream guidance and inventory were reviewed separately from the pinned C++ implementation. [Host integration and test commands](third_party/ostf-sdk/README.md)

Windows x64 Release built the standalone and Studio VST3. All 12 targeted CTests passed. The extraction test compares the exported bytes and SHA-256 with the declared score in both official fixtures, reopens each score and checks the existing project. It also changes a score or expression document while preserving its length and ZIP integrity and checks that the SDK rejects the package. The macOS build and native Save dialog interaction remain unverified.

~~~sh
ctest --test-dir build-win-plugins -C Release -R "^(ostf_scale_host_resize|ostf_studio_(ostfp_tests|52|sdk_overview|demo_gallery|languages|startup|open_sdk_candidate|piano_edits|open_project|open_score|track_tools))$" --output-on-failure
~~~

## 2026-11-29 — SDK proposals from the plug-in browser

Right-click a scanned VST3 in an editable project to request a scale for the selected or cursor bar, or velocity changes for the selected notes. Both use the official revision-1 interface. The existing global scale command and the Velocity Shaper/Velocity Range editors share the same host validation. The browser stages the actual changes before showing the confirmation. Changes to the note selection, active take or project invalidate a velocity preview. A single Undo restores the previous score.

The upstream develop checkout reviewed at 3b43af22a8e6b10d25db5239e010ad1249bdf1c1 had no changes to the adopted C++ sources or interfaces relative to the Studio pin. All 21 pinned file hashes matched. The Windows external SDK probe and Python host also passed the Scale Editor proposal, package commit, reopen and byte-exact Undo check. The browser requires a VST3 class that JUCE can instantiate. Persistent tool editors, audition and take-specific operations continue to use Studio’s host interfaces. [SDK integration and checks](third_party/ostf-sdk/README.md)

Windows x64 Release built the standalone and Studio VST3. All 16 targeted CTests passed after the build, including the project-open check that timed out during an earlier concurrent build. The track-tool test caught an assigned-instance mismatch. Using the rack’s existing class key now preserves its configured instance. A test provider exposing only the public SDK interfaces exercises both proposals, malformed payloads, selection changes and one-step Undo. Independent vendors’ modules, macOS and physical hardware were not tested. To repeat the host checks, run:

~~~sh
ctest --test-dir build-win-plugins -C Release -R "^(ostf_scale_.*|ostf_studio_(sdk_overview|52|track_tools|languages|piano_edits|plugin_focus|open_project|open_score))$" --output-on-failure
~~~

## 2026-11-29 — Scale Editor through the official VST3 SDK

On `codex/ostf-tools-design`, the global scale lane’s **Suggest scales for this bar…** command calls the packaged Scale Editor through the official revision-1 `edit-scale` proposal. The VST3 uses its existing chord-scale adviser. Studio checks the entire reply, asks the user to review the placements and commits them as a single timeline edit. Replacements, deletion, audition and track-specific scale directions still use the Studio bridge. The supported reader and writer versions are unchanged. [SDK integration and reproduction commands](third_party/ostf-sdk/README.md)

The external Windows SDK probe loaded the actual Studio module. The official Python reference host committed its two chord placements to a score-only OSTFP 1.4 / Core 5.4 archive, reopened it and restored the exact original bytes with Undo. The official musical-expression package with companion documents triggered the SDK’s separate-review requirement. This external host check is distinct from Studio’s editable 5.2 round trip. All 21 pin hashes matched; at upstream `cab2ce203e044b18ddd4ce7d47bc09d0e4f451d0` only the tracked status and conformance inventory differed from the pin comparison.

Windows x64 Release built the standalone workstation, Studio VST3 and Scale Editor VST3. Fourteen targeted CTests passed in `build-win-plugins`, including the native host edit, save/reopen and Undo/Redo regression, scale workspace recall, SDK overview and existing track tools. The two OSTFP reader fixtures are now tracked for fresh clones; the release sample matched the upstream baseline lock and the candidate matched the documented generator digest. macOS builds, installers and hardware audition were not exercised in this pass.

## 2026-11-29 — SDK-backed score inspection

On `codex/ostf-tools-design`, File → Open routes 5.4.0 and 6.0.0 candidate scores and matching packages to the pinned native reader. The overview completes on the existing song worker and displays in a separate window. Editable imports, drag-to-insert, plug-in state restore and save continue to use their version-specific project model. The 6.0 candidate is for inspection. [SDK pin, compatibility table and update steps](third_party/ostf-sdk/README.md)

The upstream C++ sources, tool header, JUCE example and notices match all 21 pinned SHA-256 values. The sibling SDK checkout advanced during integration. At `9590c92`, the adopted native sources still matched the pin. Run `python tools/check_ostf_sdk.py --upstream ../Open-Song-Timeline-Format` to check subsequent work. The next tool integration to evaluate is bounded scale additions through `IScaleProposal`. Studio's existing range replacements also need a verified mapping and undo coverage.

Windows x64 Release built the standalone, Studio VST3, Velocity Shaper and Velocity Range. Eighteen targeted CTests passed in `build-win-plugins`, covering the native overview with standalone and packaged 5.4 and 6.0 fixtures, altered content, legacy round trips, demo gallery, languages, startup with the candidate, external VST3 hosting and the velocity tool. The SDK and Unicode notices were present beside the application. macOS compilation, hardware playback, installer builds and GitHub Actions were not exercised for this change.

## 2026-11-29 — Illustrated guides for the 58-device Windows development build

The English and Japanese manuals and catalogue describe development revision `17dc460`. Public Alpha 2 still contains 41 VST3s. The catalogue identifies all 17 development additions. All six translated landing pages use the same inventory. The homepage links four demo songs to the relevant walkthroughs.

Reproduce the documentation check with `python tests/illustrated_guides.py`. On the Windows development build, `Copper Mile` demonstrates independent take audition and take notes, `Paper Lantern Replies` demonstrates pronunciation and vocal overlays, `Blue Hour Waltz (Shared GM)` demonstrates CC11, and `Four Notes (Audio Pitch A/B)` demonstrates audio note editing. The images come from the native JUCE editors, the hosted Scale Editor WebView and the Studio demos. The guide check covered 26 pages in eight languages. All 83 PNGs and 15 SVGs decoded. Five Windows Release CTests passed (external host, audio pitch render, CC demo, vocal piano and shared GM). Windows verification also covered the 58-device catalogue and gallery capture, demo takes, MIDI expression, vocal and audio pitch editors, mixer/master views and FX rack. The portable GM smoke test previously compared a display name with its bundle filename (for example, `Analog Synth` with `OSTF Analog Synth.vst3`). The check now verifies the bundle path and unique VST3 class. It passed after rebuilding Studio against the same portable set. Studio’s internal browser lists 57 devices and excludes the workstation itself. An external host opens the 58th device, the Studio VST3. This documentation pass used Windows x64. It did not exercise macOS or physical recording inputs.

## 2026-11-29 — Take-lane notes, visibility and track inputs

Branch `codex/ostf-tools-design`. Open **Copper Mile** or **Paper Lantern Replies**. Type a listening note beside an opening take, choose **View → Show take lanes** twice, adopt the other take, and save and reopen the OSTFP. The note follows the performance. Use the dark notepad at the top of the arrangement for a song-wide note. **Prompt guide** opens the existing examples. Source track inputs and MIDI activity are visible in both display modes. On an expanded audio track in mixing view the small input meter sits beside the recording trim. The channel popup includes input and output routing and offers audio input trim and level on audio tracks.

Production Session 0.3, 0.4 and 0.5 define the song-wide `notes` string. Reviewed upstream schema revisions are 5.0 `d8ce48c`, 5.1 `957bd07` and 5.2 `2be1c2d`. Take notes live in the existing Studio Production host extension under track/group/comp IDs. Opening a protected imported package without a writable Production companion makes both note editors read-only. Lane visibility is a user preference.

Windows x64 Release verification passed nine focused CTests (OSTFP, official 5.2 packages, demo gallery, CC, pitch, guitar takes, live session, track view and theory guide). The final Copper Mile screenshot is in the illustrated guides. The guide checker verified 58 entries per language and relative links in 26 guides. Both opening-take demos passed with the standalone executable from `dist/lane-memos-windows/Portable`, and the bundled Studio VST3 passed the external-host smoke test. SHA-256 executable `b38ffa98c343dbb2a983835785c91d7a40111218049cfa5e0e1caed160dc0e39`, Studio VST3 binary `c6ee247d559d01089c3382854d2b50269432a074a8ebcc263b9b05ed4da59a86`. macOS builds and physical MIDI/audio inputs remain unverified for this change.

## 2026-11-29 — Shared GM metering, master analysis and eight sends

Branch `codex/ostf-tools-design`. Open `Demo Songs/blue-hour-waltz-shared-gm.ostfp` and play from bar 9. Ride and Brushes sends channel 10 note-ons to the GM instance on Acoustic Piano Comp. The sender indicates MIDI activity and names the audio return. The owner meters the combined stereo output. The Room return meters its own send mix.

The arrangement and mixer remember their channel views independently and default to Spectrum. Master Overview, Spectrum, Loudness and Stereo image are separate from both. The master reference and page use local preferences. The spectral peak trace can be cleared, and Freeze pauses visible measurements. Audio capture and project serialization use the existing interfaces. With eight returns the compact mixer has two rows of four send controls. The regular channel strip has four rows of two.

The geometry, independent analyzer pages and freeze checks are in `ostf_studio_theory_guide`. The shared-instrument delivery mask is exercised by `ostf_studio_transport`. The shared GM fixture is covered by `ostf_studio_cc_demo`; `ostf_studio_pitch_demo` also compares audio samples while toggling the analyzer tap. See the English and Japanese user manuals for screenshots. The written-notation UI regression locates the editable pitch row through the cursor before dragging it up one semitone, so it follows the editor’s current row height.

Windows x64 Release verification: all 75 registered CTests passed across the run and targeted retries. Recompiling the UI dependencies resolved a mixed-object crash in the track-view test. The Scale Editor regression uses the genuine 5.0.0 Lantern Walk and 5.1.0 Paper Lantern Replies fixtures. Both illustrated guides and links across 26 guides passed the repository checker. The Windows portable at `dist/master-analysis-windows/Portable` contains 58 VST3s and nine demos. Its executable opened the packaged shared-GM demo and its Studio VST3 passed the external-host test. SHA-256 executable `8c1812990aaa5231bead8de9afb4c37c3f01620947be602aed7446cdd001188d`, Studio VST3 binary `f98257f1ac0b8c2b03a7297c53856bbf7af7ce59216cf17942bbfc48cb74475a`. macOS builds and physical audio-device listening were not exercised in this run.

## 2026-11-29 — Independent meters and editable audio notes

Branch `codex/ostf-tools-design`. The arrangement footer and the mixer each have direct VU / Spectrum buttons. The track View setting chooses the tap for recording or mixing. In expanded mix headers the overlay and mixer buttons share the control row, leaving the full lower row for metering. The popup is the full mixer's channel strip configured for routing, sends, pan and fader.

Open Four Notes (Audio Pitch A/B), select the corrected phrase and drag a pitch bar edge. The adjacent source material stretches with it. Choose **Separate into note regions** to move a note without retiming its neighbours or to layer a copy on a new pitch. The C major chord and C Ionian scale in both bars make comparison with the MIDI harmony display reproducible. The original asset and source observations retain their identity. Independent placements use the released Production region fields. Polyphonic source separation is outside this implementation.

Windows x64 Release passed 20 distinct related CTests, including the real external VST3 host, pitch render, track view, note editing, theory, package readers and transport. The pitch demo checks D4 in the extended portion after saving and reopening, then extends one separated note without moving its neighbour and layers another voice a minor third above it. The resulting eight-region file passed the pinned 5.2.0 score, 1.2 manifest and 0.5 Production schemas, SHA-256 references and byte comparisons of both original WAVs. The bypass comparison measured and unmeasured playback across 16,448 frames. All nine demo packages passed the repository verifier. The new local package is `dist/audio-note-editing-windows/Portable` with 58 VST3 bundles and nine demos. The packaged executable passed the same pitch edit test. macOS compilation, physical audio inputs and listening tests on recorded vocals or instruments remain unverified.

## 2026-11-29 — Recording and mixing meter modes

Branch `codex/ostf-tools-design`. On the arrangement footer choose **View: recording** or **View: mixing**. Audio input metering uses the selected physical channels and input trim, before the channel effects. Mixing shows the post-fader stereo signal. In the mixer, choose **Meters: VU** or **Meters: spectrum** independently. Both choices live in local view preferences. The track mixer button opens a compact fader, pan, destination and sends.

The scissors' neighboring tool and the global-lane context menu ask which side of a boundary to keep. Clicking inside a global interval first selects its following shared boundary. MIDI and audio clips retain their existing join behavior. Clipboard paste preserves the destination interval's edges.

`ostf_studio_pitch_demo` renders the same pitched audio twice in 257-sample blocks at 48 kHz. The measured path reads track, bus, return and Cue spectra while capture is switched on and off. It checks for nonzero measurements and compares each stereo output block byte for byte. Master and channel captures share the existing windowed FFT on the message thread. Track viewing and analysis do not add score fields or changes to the OSTF Tool discovery API.

Windows Release passed 17 related CTests, including the hosted Studio VST3, reverb export, global timeline, 5.2 and historical readers, mixer and pitched audio. The stereo null comparison covered 16,448 frames. Updated four native screenshots and checked both languages and links in 26 guides. The local package is `dist/record-mix-meters-windows/Portable` (58 VST3s, nine demos). The executable and both rebuilt plug-in bundles match their build artifacts by SHA-256. macOS and physical-interface input levels have not been verified.


## 2026-11-29 — Audition takes and compare track parameters

Branch `codex/ostf-tools-design`. Open Copper Mile and click the headphones on either guitar take. The transport loops that interval with the current mix. Switching takes inside the interval retains the musical position. Clicking the lit button or Stop ends the audition. The comp projection is temporary. Use Adopt take to commit. Take rows follow track height and use each output clip's notes, controller events and harmony fit. The project-wide fit uses the adopted score.

Open Overlay beside the track mixer button for velocity, recorded controllers, aftertouch, pitch bend, mixer volume or pan. The volume line is the current fader setting. Pan follows the authored envelope where present. Expanded headers show stereo peaks and calibrated VU. The channel pop-up has a vertical fader, VU, peak meters, routing, numbered sends, mute and solo. The wrench opens the tool rack, including for the global timeline. It retains existing discovery, state and slot ordering.

In Four Notes, select pitch bars individually, with a marquee or with Ctrl/Cmd+A. Arrows transpose and navigate, Shift+Up/Down transpose by octaves, and the keyboard transposes relative to the focused note. Batch pitch edits use the existing clip timing undo operation. Independent voices within polyphonic recordings remain outside this editor's scope.

All 24 selected Windows Release CTests passed, including the external VST3 host, take audition, controller overlays, mixer, track tools and pitch rendering. The illustrated guide checker verified 58 devices per language and 26 guides. Native captures updated the Copper Mile, CC expression, Four Notes and channel mixer illustrations. The portable build is `dist/take-mixer-windows/Portable` with 58 VST3s and nine demos. SHA-256 checks matched the packaged executable and plug-in binaries to the build outputs. macOS and listening through a physical audio interface remain unverified.

## 2026-11-29 — Edit vocal parts together

On `codex/ostf-tools-design`, open Paper Lantern Replies, select Lead Vocal and enable Overlay vocal parts. Use Enter pronunciation to advance by note. The track mixer button opens volume, pan and sends. Fall and accent use existing OSTF vocal technique values and are rendered by the bundled Singer. The score writer and the OSTFP container version are unchanged. The Paper Lantern Replies fixture uses the released 5.1 schema at `957bd071cecc58a12f417ad212c40723ba9812ca`. The 5.2 schema at `2be1c2ddd62708fdd4f9ffd86403c86336cc7a9f` also defines these techniques.

Windows Release passed the vocal piano, Singer audio render, piano edits, OSTFP, demo gallery, transport, track view and external VST3 host checks. The legacy vocal-track smoke also passed when run against the portable Paper Lantern Replies project. The track-view test puts its Studio instance on the heap to leave space for graphics-driver calls. It exceeded its timeout during concurrent compilation and passed in isolation. The illustrated guide checker verified 58 devices per language and links in 26 guides. The screenshot is `docs/images/vocal-piano-edit.png`. The local portable build is `dist/vocal-editing-windows/Portable` with 58 VST3s and nine demos. The rebuilt executable, Studio VST3 and Formant Singer were verified against the build by SHA-256. macOS, Japanese IME composition on hardware and listening through a physical audio interface remain unverified.

## 2026-11-29 — Arrangement takes, recorded expression and pitched audio

Branch `codex/ostf-tools-design`. Copper Mile has a Japanese lead vocal on the Formant Singer and two guitar arrangements in the intro. The adopted guitar take is first. The other take keeps its full note preview. Right-click an alternative to move it to the front of the alternatives. Take display order and the selected expression overlay are local viewing preferences. Adoption remains a score edit.

In Blue Hour Waltz, use the MIDI track's input button to choose the velocity, CC, pressure or pitch-bend overlay and recording mode. The capture mode and overlay are independent. Controller-only passes in a whole-take comp write to its adopted output and its independent source with distinct event IDs. They preserve the guitar notes and the other take. Complex maps without an unambiguous source remain protected. Recording uses existing clip MIDI events. The 3.5 reader retains note-only recording.

Four Notes opens on the rendered second clip with its authored pitches. On a raw single-voice recording, enable the pitch piano roll to analyse the audio. Drag either the waveform segment or its note block vertically. Live source-pitch audition keeps timing edits. The editor can identify chord and scale membership under the pointer when the project supplies that context. For drums, use waveform timing. To change an individual part in a mixed recording, use its stem. Sampler-style harmonisation and automatic source separation on import remain future work. This change introduces no new OSTF or OSTFP fields.

The demo generator, nine-package validation and the bilingual guide checker (58 devices per language) passed. Twelve Windows Release CTests passed, covering the native comp, external Studio VST3 host, score 5.2, gallery, recorded input, CC, pitch demo, pitch render, guitar takes, live session, track view and piano edits. Build targets were OSTFStudio, OSTFStudioPlugin_VST3 and ostf_studio_ostfp_tests in build-win-plugins. The executable, Studio VST3 and all nine demos in dist/takes-expression-pitch-windows/Portable were hash-checked against the build and source. The folder includes 58 VST3 bundles. The captures in `docs/images/copper-mile-takes.png`, `cc-expression.png` and `audio-pitch-study.png` come from Studio on Windows. MIDI hardware input, listening on a physical audio interface and macOS remain unverified.

## 2026-11-29 — Practice Drummer, Transpose and the Four Notes audio demo

Branch **codex/ostf-tools-design**. PracticeDrummer_v1.0.amxd SHA-256 is `22e30a186edae58066445859d90df34d3a8fe5a7a702abec0e7b9a0125bdf7f8`. The port reuses the source groove, fill and practice routines and 96-preset bank. Assign a track instrument, then open the wrench. Tempo and time signatures come from the host. Transpose adds fifth and octave presets plus semitone adjustment. The piano roll also supports direct fifth transposition. The MIDI pattern tools can audition their proposals before writing.

Four Notes (Audio Pitch A/B) is a separate OSTF 5.2.0 package. See examples/demo-songs/pitch_study.py and the released 5.2 reference validator. The package embeds the source, note objects, edit plan and Signalsmith render. The independent pitch check measures beat 3 at about 311 Hz before and 330 Hz after. The public development branch reviewed for this work was 55507b02649bb595b345e01592b554150cb27d6c. The two new tools reuse the vendored draft discovery SDK. Windows Release passed ten CTests including external VST3 hosting, drum-track insert/retry/undo, both tool editors, the pitch render and the demo opening screen. A separate sweep covered 20,160 groove settings across meter changes. The nine demo packages passed the project verifier, the five installer-choice tests passed and the bilingual catalogue covers 58 devices. The executable and nine demos are in dist/practice-drummer-windows/Portable. Hardware listening and macOS verification remain pending.

## 2026-11-29 — Shared VST3 maintenance and MIDI expression

Branch **codex/ostf-tools-design**. In the Windows development installer, the machine-wide **OSTF Studio VST3 Plug-ins** entry offers **Change**. The installed manager also has a Start shortcut. Its checked list uses per-device receipts. Normal Setup remains additive. To test the upgrade, run tests/plugin_maintenance.py with the path to ISCC.exe. The fixture uses two tiny devices, its own AppId and a temporary VST3 root. It covers old-style Inno registration, separately added components, retaining an updated binary, a locked module, retry, removal of the last component, reinstallation and preservation of an unrelated plug-in and a user preset. The manager caches the plug-in payload so additions work offline. On older installations with several separate Setup runs, reselect any devices absent from the recorded selection once in the full installer.

Open **File → Demo songs → Blue Hour Waltz (Shared GM / CC Expression)**. Acoustic Piano Comp opens on channel 2, CC11 with 24 events over its eight-bar 3/4 intro. Arrangement lanes link to the piano-roll controller editor and show the step-held values of enabled clips. An inserted CC goes into an enabled clip when takes overlap. Shift-clicking an Arrangement take adopts it in one undo step. Ctrl/Cmd+D duplicates a selected group of notes after its combined span. Ctrl/Cmd-clicked arrangement clips can be dragged as a group on their own tracks, with the grabbed clip under the pointer. The track-header Shift range follows display order.

The example uses released OSTF 5.1.0 clip MIDI events and the existing shared-GM routing. No new extension or writer version was introduced. The eight packages passed the published 5.1 validator and the score, manifest and production schemas in the reference checkout listed in examples/demo-songs/README.md. Reviewed the upstream development status and registry, the local SDK checkout at d7d0be8eb990acef4f967044e1c2b79257152836 and the existing Studio MIDI control reader/editor.

Windows Release passed all eight targeted CTests covering demo gallery loading, the CC demo, track view, native comps, guitar takes, Live Session, piano edits and loading Studio VST3 in the test host. The CC demo test accepts `OSTF_CC_DEMO_PNG` for a capture. The isolated Inno maintenance test, five installer-choice tests and the bilingual illustrated guide check also passed. Local build tree is `build-win-plugins`, with Windows packages in `dist/cc-maintenance-windows`. The maintenance wizard applies to the Windows shared VST3 installation. Audio-device listening and macOS verification are pending for this revision.

## 2026-11-29 — Opening take lanes and SUPER KNOBBER GUITAR

Branch **codex/ostf-tools-design**. Open **File → Demo songs → Copper Mile**. In bars 1–4, Overdrive Lead has Original riff and Octave accents. Paper Lantern Replies has Warm chords and Short octave lifts on Warm Electric Piano in its intro. Opening either demo in Arrangement selects the part and reveals its two lanes. A Live Session cell with two saved performances reads T1/2 or T2/2 and shows the name on hover. The menus support audition and adoption. Audio take editing remains in development.

Both examples use the published 5.1.0 MIDI take group and independently identified materialized outputs. All eight packages passed the official package checker, score, manifest and production JSON schemas, and Studio’s gallery test. The opening candidates and outputs preserve equivalent program changes and linked note data. Use the pinned 5.1 reference described in examples/demo-songs/README.md. The upstream format status was reviewed at 45d8c997cfe29cf8831be56cf1204967957d7b71. These changes introduce no new format fields or SDK interface.

SUPER KNOBBER GUITAR uses the source device SUPER_KNOBBER_GUITAR_v1_0.amxd, SHA-256 a6b1648106049dacc45106781a2c67c1b25fefd7f92be471d7fc214269cde198. All 296 labels and the 108,632 factory values were compared against the source bank. The native Windows test checks program selection, local master-switch persistence, state restore, the CC11 manual wah and the editor. The VST3 host renders three programs and exercises both voice rates.

Windows Release: the existing build-win-plugins tree produced the standalone, Studio VST3 and guitar VST3. Both opening-demo UI tests, track view, gallery, native comps and the five KNOBBER instruments’ host tests passed. The staged Studio VST3 passed the external-host test. The illustrated guide and five installer-choice tests passed. See dist/guitar-takes-windows/Portable (56 VST3s, eight demos) and dist/guitar-takes-windows/Listening (three 48 kHz stereo examples). The take demo tests accept OSTF_OPENING_TAKES_PNG and OSTF_TAKE_DEMO_SESSION_PNG for captures. The native guitar test accepts a screenshot path. macOS builds, a hardware-output listening test and a level-matched M4L comparison are still unverified.

## Illustrated guide and international homepage · 2026-11-29

The public guides document Windows development build `78d6764` and identify the 41 plug-ins shipped in Public Alpha 2. The gallery has 55 illustrated entries in both English and Japanese. The other six language pages provide downloads, a hosted demo walkthrough and the optional donation link. Windows captures include the current Live Session, track and mixer controls, effect rack, drum pads and MIDI tools. Run `python tests/illustrated_guides.py` to check the indexes and language navigation. Validation matched all 55 entries against the development catalogue, decoded the published PNGs, parsed the SVG buttons, and checked links in 26 pages. The Live Session and two MIDI editor capture fixtures passed on Windows. The four download buttons point to assets on the existing Public Alpha 2 release.

## 2026-11-29 — Rack controls, drum pads and velocity proposals

Branch `codex/ostf-tools-design`. Open FX on a track, bus or return to move a rack unit by its left grip. The button and lamp indicate slot bypass. Nine basic effects show measured post-processing peak levels, including mono operation. The three-band EQ response uses the audio path’s own coefficients. The mixing EQ and dynamics panels use faders for gain and level controls. Drum Machine has twelve GM-numbered voice triggers with incoming MIDI activity indication. Studio’s step sequencer still owns the pattern timeline.

OSTF Velocity Range clips explicit velocities to the chosen floor/ceiling on the current piano-roll selection. Undo restores the original events. The piano-roll Fixed command uses its start-velocity field. Chord Trigger adds Sus2, diminished and augmented triads. Rhythm Generator rotates all hits and the first accent in step units and accepts previous unrotated device state.

Studio reads the velocity proposal through the shipped upstream C++ SDK and checks operation, target, host features, note IDs, previous velocities, range and preview freshness before applying. The score writer uses the existing velocity field. The interactive slot still requires Studio’s attachment interface. The SDK header remains pinned to `a409e2a39b89ce77e62f228debb55311ef8cfcfd`. Reviewed the official SDK reference and `_tool_velocity.py` change-row contract in the adjacent SDK checkout at `3a924f22dd5ab7165053047cb842230aa6594fd6`. The official 6.0 status remains draft.

Windows Release validation uses the existing `build-win-plugins` tree. The portable folder is `dist/rack-rhythm-windows/Portable` with 55 VST3 bundles and eight demos. The native editor fixture plays every pad, checks parameter binding and the measured EQ output display. The VST3 host fixture checks stale-selection refusal, clamping and undo. `ostf_velocity_range_tests` checks the draft proposal, inherited values, state and interface lifetime. Capture the rack with `OSTF_EFFECT_RACK_PNG` during `ostf_studio_plugin_focus`. Capture the device panels with `ostf_console_editor_tests --hardware-images <directory>` and the tool with `ostf_velocity_range_tests <file.png>`. For the full stock-effect suite the build-tree bundle directory must also contain Effect Rack, SUPER KNOBBER REVERB and Universal Tuner. Both the track tools and stock effects smoke tests passed when launched from the staged portable executable. All 14 targeted Windows CTests passed, including the complete stock-effect suite after building its missing fixture bundles. The five installer-choice tests and the bilingual catalogue check passed. The bilingual guide covers all 55 devices. Physical outputs, hardware controllers and macOS have not been verified for this revision.

## 2026-11-28 — Mixer routing and phrase editing

Branch `codex/ostf-tools-design`. In the Windows development build, each track mixer strip gives the input and output selector a full-width 28 px control. MIDI capture and audio input gain have their own rows. Arrangement send knobs show the configured return numbers. The mixer retains destination names and percentages. Buses and returns are numbered by routing slot, including after a custom name is restored. Mix settings and score serialization are unchanged.

Select notes in one pitched track’s editing take to use OSTF Arpeggiator or OSTF Legato. Arpeggiator repeats complete chords up to the shortest source release. It preserves the original event IDs on the first cycle and skips chords linked to lyrics. Legato adjusts releases toward the next selected onset in the same clip, bounds the gap in quarters, and respects earlier retriggers. The inspector’s Legato action uses the same 100% gate and four-quarter limit. All five pattern editors give target-specific feedback when there are no edits to apply. The devices reuse Studio’s private section-tool operations and the existing discovery interface.

The current Windows package is `dist/mixer-midi-windows/Portable` (54 VST3s, eight demos). The executable and updated VST3 binaries were checked against the Release build. Windows validation passed both Ninja core tests, five installer checks, the bilingual catalogue, and ten Release CTests covering the two host modes, track view, theory guide, piano edits, track tools and five editor fixtures. The staged executable passed both the track tools and vocal-track smoke checks, including the 400/487/760 px header layouts. The manual screenshot was captured with `OSTF_MIXER_ROUTE_PNG` in the track-view smoke test. Use the existing Visual Studio build tree `build-win-plugins` with its original generator for this checkout. macOS compilation and physical MIDI/audio hardware have not been verified for this change.

## 2026-11-28 — MIDI editing tools and SUPER KNOBBER ORGAN

Branch `codex/ostf-tools-design`. Open the wrench on a pitched track for Chord Trigger, Rhythm Generator and Quantize. Drum tracks accept Rhythm Generator and Quantize. The generator addresses kit slots by ID and can fill an empty cursor bar. The other two tools act on the piano-roll selection. The preview and apply paths share the same plan, selection/take stamp and score undo history. These tools edit the score on Apply. They use Studio’s existing private section-tool extension.

ORGAN ports the three-voice Gen instrument and the 242 presets in 40 categories from SUPER_KNOBBER_ORGAN_v1_0.amxd (SHA-256 `88f846408d43cc029845e67ebdb16ebe03e4aeb7f2cc7faabd1612cbd72cc8f4`). It has an ordered pull-down drawbar bank, rotary controls, reed and pipe models, LEAD effects and the shared quality and CC controls. The source patch routes values above the range of its hidden portamento toggle. The native bank clamps these to its on position, matching the source control's range.

Use the existing Windows `build-win-plugins` tree and CTest with `-C Release`. The core, track tool and three native editor tests cover chord inversions, meter-relative rhythm, swing and strength, unchanged previews, stale targets, no duplicate insertions, undo and kit slot ownership. The ORGAN fixture renders sustained chords and checks the drawbar and rotary response at 44.1 and 48 kHz. The hosted VST3 test scans and renders the organ. The four editor fixtures accept an image path as their last argument. The bilingual catalogue includes the four Windows previews. macOS, physical controllers and a level-matched listening comparison with the original Max device remain unverified.

The Windows development package is staged at `dist/organ-midi-windows/Portable`. It contains the Studio executable, 52 VST3s and eight demo projects. The staged Studio executable passed its track-tool smoke test and the staged ORGAN bundle passed the hosted render. The final Windows run passed all 17 selected CTests, all five installer-choice checks and the bilingual gallery check (52 entries per language).

## 2026-11-28 — Section dynamics and SUPER KNOBBER PIANO

On branch `codex/ostf-tools-design`, the Velocity Shaper Dynamics tab stores section level, entrance, ending and metric accent separately from bar or chord adjustments. Applying a section again preserves the local contribution. The ruler follows the score's meter. The prompt guide provides editable arrangement, harmonic and rhythmic examples. Studio passes section levels, performance statistics, take, meter and chords to its existing provider. The three-value request remains supported for older plug-in clients. The official revision-1 C++ SDK exposes the selected-note offset to other hosts. A loader rebuilt from the upstream SDK successfully discovered the Windows VST3. The richer arrangement controls use Studio's host extension.

SUPER KNOBBER PIANO is a three-voice instrument ported from the supplied v1.5 Max device. The source AMXD SHA-256 is `c698c75d886f6c988f4ac743b063c4234f6a0fd603497d25c8f66299b3eb8e11`. All 100 mapped control values per program fall inside the native parameter ranges. The processor includes 119 original programs in 38 categories, physical string delays, hammer, damper and pedal response, and the shared LEAD effects and quality selector. The piano and velocity editor snapshots in the bilingual catalogue come from the native editors.

Windows x64 checks cover the hosted VST3, piano rendering at 44.1/48 kHz, release velocity, sustain pedal, state recall, overlapping dynamics and the SDK selection proposal. Use the existing build-win-plugins tree with CTest and the knobber, velocity_tool, section_tool, studio_track_tools and studio_external_host tests. The local portable path is dist/piano-dynamics-windows/Portable. A live AI account, macOS runtime and a listening comparison against the original Max device remain unverified.

## 2026-11-28 — Phrase dynamics, take lanes and SUPER KNOBBER PAD

Branch `codex/ostf-tools-design`. Velocity Shaper has a bar/beat ruler, per-bar selection and a phrase editor for entry, ending and beat accent. The prompt guide supplies editable examples. Studio sends the instruction through the selected provider and validates the three returned offsets before showing a preview. The track-tools fixture exercises a valid reply, an invalid reply and an unchanged score before Apply. Motif Expander can capture and audition lyric-linked selections. It can place the resulting MIDI in a gap. Forking a performance with lyric alignment requires additional score support. The arrangement shows native comp choices below the source track and labels the adopted take. Compatible tools dropped on a global lane go into the project's shared tool chain; its ownership and portability are documented in [OSTF Tools](docs/OSTF_TOOLS.ja.md).

SUPER KNOBBER PAD uses the shared LEAD engine and editor with the PAD v1.0 string signal path, controls and 188 factory programs. On Windows x64, `ostf_knobber_pad_tests` checks program selection, state recall and stereo chords at 44.1 and 48 kHz. `ostf_knobber_pad_host` loads and renders the built VST3. The tool editor fixtures, `ostf_studio_track_tools`, installer choices and bilingual catalogue cover the other changes. The Windows development portable is staged at `dist/pad-phrase-windows/Portable`. A live provider, macOS runtime and a listening comparison against the Max device remain unverified.

The final Windows run passed 13 CTests covering core editing, the Studio external host, arrangement and piano edits, project and take context in Scale Editor, the bundled tools, and both KNOBBER instruments. The staged executable passed its own `--plugin-focus-smoke`; the hosted instrument test also rendered the staged PAD. The installer-choice suite passed all five tests, and the guide checker verified 47 entries per language and links in 20 guides.

## 2026-11-28 — Homepage and illustrated guides

The bilingual manuals and plug-in guides show the Windows development interface at Studio revision `7c12476`. Public Alpha 2 packages contain 41 devices. The additional five entries carry a visible Windows development label. The manuals cover the global and track wrenches, host transport and source-take audition and placement. The homepage download table points to the four platform assets of Public Alpha 2.

Run `python tests/illustrated_guides.py` from this checkout. It checks the installer catalogue, both language inventories, image references and internal anchors. The screenshots came from the Windows x64 workstation, editor renderers and their fixtures, including stereo input for the analyzer and a running WebView2 for Scale Editor. The captured version and publication status apply to the documentation; see the release page for platform packages.

## 2026-11-28 — Motif Expander and SDK discovery

Branch `codex/ostf-tools-design`. Motif Expander captures one MIDI selection and take, offers local and AI variations, and previews them before writing. The default destination is a new native comp at the original location. Empty-space placement uses the current destination track and cursor and checks the chosen comp output when inside a native group. Tool windows share Studio's AI account. A pitch-bearing voicing projection now accepts compatible Tools under its stable mixer owner. The global wrench lives beside prompt navigation.

Use the incremental Windows build. Build `OSTFStudio`, `OSTFStudioPlugin_VST3`, `OSTFToolMotifExpander_VST3`, `ostf_motif_editor_tests`, `ostf_scale_instrument_tests` and the other bundled OSTF Tools before running `ostf_studio_track_tools`. The fixture exercises the SDK discovery call and the host smoke exercises selection, AI proposals, fork, gap placement, undo and voicing-slot persistence. The upstream header is pinned under `third_party/ostf-tools-sdk`; consult its README when updating. A live provider account and external DAW remain separate device checks.

Windows x64 Release built the standalone workstation, the hosted workstation and the bundled tools. The core, external-host, track-view, track-tools, Scale instrument and project connection, section-tool, velocity, note-split and motif-editor tests passed. Five installer-choice tests passed. The staged `dist/motif-tools-windows/Portable` contains 46 VST3 bundles; running its own workstation with `--plugin-focus-smoke` and its sibling Velocity Shaper returned zero. The host check rendered non-silent original and candidate audio, validated accepted and malformed fixture-provider replies, verified the adopted comp and gap insertion, and rejected a captured proposal after undo. macOS, live account generation and a listening comparison in a commercial DAW were not exercised in this change.

## 2026-11-28 — Global and audio tools, section tabs and Note Split

On `codex/ostf-tools-design`, global and audio slots discover compatible VST3s by scope and check their runtime capabilities. Scale Editor can occupy either scope. Velocity Shaper and Guitar Voicer use named section and take tabs. The piano roll identifies selected notes with a contrasting outline and check mark when space permits. OSTF Note Split operates on the owning track's piano-roll selection, previews even, bar-gradient and continuous subdivision, and commits a revision-checked batch with one Undo. The generated notes preserve the source pitch or drum slot. See the [illustrated tools guide](docs/plugins/workstations.en.md#ostf-note-split).

Windows Release passed nine targeted CTests covering the Studio VST3 in the external test host, track view, piano edits, Scale Editor resize and instrument hosting, global/audio/MIDI tool slots, and the three editing tools. The 45-device `dist/note-tools-windows/Portable` passed its own `--plugin-focus-smoke` using the bundled Velocity Shaper. The installer selection suite and both illustrated catalogues passed. The global/audio flags and split request are Studio-private interfaces. macOS runtime and M4L/VST listening comparisons remain unverified.

## 2026-11-28 — Velocity Shaper scopes and preview

On `codex/ostf-tools-design`, Velocity Shaper reads the owning MIDI track’s piano selection, one chord occurrence, a section, a comp range or the entire track. The take selector can target an alternate without adopting it. Beat controls and offset share their proposed changes with the graph, A/B audition and Apply. A graph selection restricts writes to those note IDs. Use **Use selection** to pick up a new Studio selection. See the [illustrated guide](docs/plugins/workstations.en.md#ostf-velocity-shaper).

Windows x64 Release passed six CTests covering the plug-in editor, section plans, track tools, the track view, piano edits and the external VST3 host. The staged `dist/velocity-scope-windows/Portable` also passed `--plugin-focus-smoke` against its own Velocity Shaper bundle. The illustrated guide checker verified 44 devices per language. macOS runtime and physical MIDI equipment require separate verification.

## 2026-11-28 — OSTF Tools in the plug-in browser

On `codex/ostf-tools-design`, use the browser's All, Inst, FX and OSTF Tools buttons together with search and manufacturer. The narrow layout labels the last button Tools. Tool rows have a blue wrench and expose the device name and kind in their tooltip and accessibility name. The class subcategory `OstfTool` remains the scan hint. Insertion still checks the Studio interface on the live component.

For Windows x64 Release, run `ostf_studio_track_view` (vendor-neutral VST3 fixtures, exclusive roles, vendor plus search) and `ostf_studio_track_tools` (bundled VST3 loading and edits). The manual checker covers both languages. Use `dist/browser-tools-windows/Portable` for the staged Windows build. macOS runtime and third-party DAW interoperation remain unverified. The [tool developer notes](docs/OSTF_TOOLS.ja.md#第三者のdawと同じvst3を使うための識別) distinguish Studio's current interface from the optional discovery prototype reviewed at SDK commit `c6493ac`.

## 2026-11-28 — Section and take editing for Guitar Voicer and Velocity Shaper

On `codex/ostf-tools-design`, open either tool from its owning track's Tools menu. Select a section and take, or the current piano-roll selection. Preview the difference, audition A/B on the track instrument, and apply in place or to a new unadopted section take. Guitar Voicer targets pitched tracks and searches the original M4L six-string tuning within the selected frets. Optional continuity ranks successive chord shapes by string movement. Velocity Shaper stores section profiles in the tool's OSTFP state, with optional 1-, 2- or 4-beat transitions. Configured adopted sections can be reblended in one undoable edit after changing an earlier profile.

The independent section preview now initializes master and bus gains and follows Studio's selected hardware output. The scoped query and validated edit paths can also accept a future proposal generator. The optional VST3 interface is private to Studio; the implementation adds no canonical OSTF fields. AI suggestion generation and physical-device and macOS verification remain open. The Windows regression targets are `ostf_section_tool_tests`, `ostf_velocity_tool_tests` and `ostf_studio_track_tools`. See [tool design](docs/OSTF_TOOLS.ja.md) and the [illustrated controls](docs/plugins/workstations.en.md#ostf-guitar-voicer).

Windows x64 Release passed all 11 related CTests covering OSTFP, the external host, track instruments, piano edits, Scale Editor, and both section tools. All five installer-choice checks passed; the guide checker validated 44 devices in each language. The portable probe in `dist/section-tools-windows/Portable` passed using its packaged Studio executable, FM Synth and tool bundles. The probe renders both alternatives to stereo buffers, checks their difference, then edits an unadopted take and undoes the changes. The portable's three changed VST3 binaries and executable matched their build outputs by SHA-256.

## 2026-11-28 — Track tools and Velocity Shaper

On `codex/ostf-tools-design`, MIDI track strips expose a **Tools** menu alongside the instrument and audio effects. Search or drag a bundled tool from the VST3 browser. Multiple instances can be opened, bypassed, removed and saved in OSTFP. Scale Editor sends auditions through the owning track, with a reference tone available on an empty instrument track. Existing instrument-slot projects retain the nested audition instrument. [Tool controls and screenshot](docs/plugins/workstations.en.md#ostf-velocity-shaper)

The Velocity Shaper VST3 ports the supplied Beat Velocity Shaper v1.2 metric classification and offset calculation. Select piano-roll notes on the owning track. Applying a result checks the active take, selection and score history and creates one undo step. Offset is applied explicitly so an adjustment of its slider creates one edit. Both tools use a private Studio VST3 interface until the OSTF SDK publishes its native binding. Third-party host interoperability, macOS runtime and physical MIDI output require separate verification.

Windows x64 Release verification uses `ostf_velocity_tool_tests`, `ostf_studio_track_tools` and `ostf_scale_project_connection` in the GUI build. The Studio probe loads FM Synth and both VST3 tools, checks selection, Undo and OSTFP recall. The Scale Editor probe checks emitted note-on/off, the receiving FM synth's audio and fallback audio. Installer-choice checks cover both tools' dependency on Studio. To regenerate the pictured editor, run `ostf_velocity_tool_tests --image <absolute PNG path>`.


The 14 related Windows CTests passed together, including external-host playback, piano edits, both Scale Editor workspace tests and the tool chain test. The staged Windows portable executable found both tool classes in its own browser catalogue and reopened Velocity Shaper with downbeat velocity 51 after an OSTFP round trip. All five installer-choice tests passed and the illustrated guide checker found 43 devices in each language.

## 2026-11-28 — OSTF Tools host design

Branch `codex/ostf-tools-design` starts at `9c42b36`. The [design proposal in Japanese](docs/OSTF_TOOLS.ja.md) covers multiple tools per track, the Scale Editor compatibility path, separate project edits and live note processing, and future audio clip edits. The supplied Beat Velocity Shaper v1.2 passes incoming MIDI through. Apply rebuilds selected velocities by metric position and Global offsets the existing selection. Six sets of inputs were evaluated with the original classification and value functions, including compound meter, 5/4, 7/8, triplets and a position just before a bar boundary. The proposal records the resulting reference values. This is design work. The new host slots, VST3 and host compatibility tests are pending.

## 2026-11-28 — Universal Tuner

Branch `codex/universal-tuner` starts at `7949b3b`. Universal Tuner is a standalone VST3 insert in the Utilities installer group. It embeds the twelve instrument illustrations and segmented note/octave graphics from the author's Universal Tuner v1.0 Max for Live device. The chromatic detector runs locally. String profiles highlight matching open strings. The reference range is 430.0–450.0 Hz in 0.1 Hz steps. Mute output leaves pitch measurement active. [Illustrated guide](docs/plugins/analysis.en.md#universal-tuner)

Windows x64 Release passed `ostf_tuner_tests` and `ostf_studio_stock_effects`. The pitch test checks ten harmonic-rich signals between 20 and 4,995 Hz at 44.1, 48, 96 and 192 kHz, with a two-cent tolerance. It also covers right-only and opposite-polarity stereo, silence, noise, calibration, state recall, output transparency and mute. The portable Studio FX-chain probe opened, played and reopened the built VST3. The bilingual catalogue covers 42 devices and installer-choice tests passed. Physical instrument input, third-party DAW use and macOS runtime remain unverified.

Build targets `OSTFFxUniversalTuner_VST3` and `ostf_tuner_tests`. To recreate the guide image, give `ostf_tuner_tests` the absolute destination PNG path. The original Max device is not required for building or testing.

## 2026-11-28 — DAWproject arrangement exchange

Branch `codex/dawproject-exchange` starts at `aa90428`. Use File → Import DAWproject or File → Export DAWproject in standalone or hosted Studio. Import creates an unsaved Studio project. WAV stays embedded, and AIFF/FLAC is decoded to WAV. Native save uses the existing validated OSTF 5.2 score and OSTFP session writer. The [user manual](docs/manual/en.md#dawproject-exchange) lists the supported data and size limits.

Windows x64 Release passed the DAWproject round trip and ten OSTFP, OSTF 5.2, legacy score, gallery, take and SVP regression tests. Paper Lantern Replies exported and reopened with nine tracks, 1,914 notes and one audio region. The test saves a native OSTFP and reopens it as a second check. The independent reference test used the project XML in Bitwig's README with a generated stereo WAV matching its audio descriptor. Both this conversion and the native fixtures passed the upstream project and metadata XSDs. The reference WAV rendered with a nonzero signal. No commercial DAW or macOS run has been verified here.

The staged Windows portable opened the exported Paper Lantern Replies through Studio's normal startup path. Its workstation VST3 passed the local host harness. Reproduce with `ctest -C Release -R ostf_dawproject_exchange --output-on-failure`. To check a file from another workstation, run `ostf_studio_ostfp_tests --dawproject-file <absolute-input.dawproject> <new-output.dawproject>`. Validate the two XML members against [Bitwig's reviewed DAWproject revision](https://github.com/bitwig/dawproject/tree/ee4dcdde75940f30e14e55401a26955a58b8322b). Use a new filename for the test output.

## 2026-11-28 — Guitar, bass and synthesizer front panels

Branch `codex/hardware-rigs-and-synths` builds on main `93cc28e`. Electric Guitar Rig and Bass Rig put compression on the pedal and drive, cabinet, mix and output on the amp. Acoustic Guitar Rig places the resonance controls on the EQ pedal and air and room on the cabinet. FM, Analog and Wavetable Synth display their patch and Tone settings using phase modulation, the low-pass response and an interpolated wavetable respectively.

The six Windows x64 Release VST3s built successfully. The console-editor, hosted-instrument and stock-effect CTests passed. The staged Windows Portable build also passed the instrument and effect playback checks using First Light Vector and Blue Hour Waltz. The editor test checks minimum and maximum layouts, host-to-control and control-to-host parameter changes, preset selection and the synth display response. Run `ostf_console_editor_tests --hardware-images <existing-directory>` to capture the default views used in the bilingual plug-in guides. The guide checker verified 41 entries per language. macOS and third-party DAWs have not been tested on this branch.

## 2026-11-28 — Incremental builds and global boundaries

Branch `codex/incremental-build-timeline`. See [build modes and measurements](docs/BUILDING.md). Test a split with scissors still active, drag the triangle, then remove it with either value and undo. Variable-length measures are indexed by source tick and musical bar. The ruler, transport, metronome, notation and bar insertion use that map. The track-view smoke test checks both meter choices against the saved score. The same Windows configuration rebuilt 74 translation units in 466.88 seconds before the display-version change was isolated, and one in 30.50 seconds afterward. Local Windows Release passed all 48 CTests, including the focused transport, notation, project, track-view and provider tests. The Ninja core passed the unchanged-build log check. Windows Setup and Portable ZIP generation passed locally. The ZIP integrity check covered all 885 entries and found exactly one full GM soundfont. Subsequent CI and packaging evidence is attached to [PR #12](https://github.com/yoh-nak/OSTF-Studio/pull/12). The homepage links directly to the current OSTF registry and the development support page. Release history is in [RELEASING.md](docs/RELEASING.md).

## 2026-11-28 — Public Alpha 2

Release branch `codex/public-alpha-2` integrates the Windows-tested development snapshot `d433b0b` and the illustrated guide from public main `19e600a`. The release candidate uses version `1.0.0-public-alpha.2`. Build, install and test the same revision on Windows x64, Apple silicon and Intel macOS. The draft publisher validates names, lengths and digests before exposing downloads. Track runner results independently of physical hardware and external DAW verification. [Release notes](docs/releases/v1.0.0-public-alpha.2.md) · [Release procedure](docs/RELEASING.md)

Local Windows Release passed 48/48 CTests. The first Apple silicon build passed 46/47 GUI-build tests. The external-host recall check returned before its 18-second playback window. The macOS command-line test host now creates the AppKit application before starting the same event loop a DAW provides and reports processed audio blocks on failure.

The corrected Apple silicon host passed all 47 tests. Verifying a customized install then exposed an issue with the Studio application dependency. Each dependent Mac choice now references the application package directly. A pre-build test installs tiny independent and dependent fixtures with Apple's actual Installer before testing the shipping DMG.

## 2026-11-27 — Windows development UI and bilingual illustrated guides

Documentation branch `codex/illustrated-guide-refresh` started at public main `eacc148`. The screen captures use the local Windows x64 Release build of `codex/timeline-snap-audition-controls` at `d433b0b`. The public download links still identify Public Alpha 1. Its 38 plug-ins predate the workstation VST3 and both SUPER KNOBBER devices shown in the development guide.

The [Japanese manual](docs/manual/README.md) and [English manual](docs/manual/en.md) use Paper Lantern Replies for arrangement, Live Session and the part score with its matching piano editor. The chord and scale examples open the lower editor by clicking their respective global lanes. The scale example shows a Dorian preset ready to apply. The drum ruler and unassigned scale lane were captured from the GUI smoke tests. The [device guide](docs/plugins/en.md) pairs the 41 installer catalogue entries with their editor screenshots. The Scale Editor capture uses its embedded WebView and Neon Platforms. Wave Analyzer and SUPER KNOBBER REVERB were captured with stereo input.

To verify a guide update, compare each catalogue name from the documented build with the four category pages in each language, follow the corresponding index anchors, and decode the PNGs in `docs/images`. Check every relative image and page link in the manuals, inventories and home pages. Windows verification on this revision covered all 48 CTest cases. The initial run passed 45. Both Scale Editor WebView tests and Stem Separator passed on retry with normal Windows file access and a dedicated WebView2 profile. The screenshots document Windows. macOS and external DAW operation were not retested for this documentation update.

## 2026-11-27 — Musical clip boundaries, drum loops and audition feedback

Branch `codex/timeline-snap-audition-controls` starts at `d2ebb7c`. Drag a shared edge on the section, chord, key, scale or meter lane. Right-click the global lane to insert bars. In the arrangement, Ctrl/Cmd+A selects clips across source tracks. The clip context menu can move the selection together to the cursor in one undo step. The drum ruler follows the piano-roll viewport. Drag a new range or either end of the existing loop. Chord input offers root, quality and optional bass. Scale rows show the actual shared intervals and unassigned gaps.

Scale Editor section/song auditions report the sounding scale on the audio sample clock. Bundled devices with exposed parameters share MIDI CC learn, channel-specific recall and unlearn controls. SUPER KNOBBER REVERB isolates preset selection from meter refresh, preserves low-level wet dynamics and meters wet RMS and stereo correlation. The tests cover preset selection, impulse responses, MIDI binding persistence, audition cues, neighbouring global spans, bar insertion, clip moves and drum ruler gestures.

Moving a selected take group shifts its source takes, all comp outputs and their source ranges as a unit. The active comp and clip IDs survive the move. Blue Hour Waltz covers this case and rollback on an invalid selection.

Windows x64 Release passed all 48 CTest cases, including the seven-song demo gallery and hosted Studio VST3 test. Windows Setup and Portable ZIP were built with the repository packaging script. ZIP CRC and SHA-256 against the freshly built executable and all 41 VST3 binaries passed. Local packages are under `E:/OSTF-Studio-build-cache/timeline-snap-audition`. The final track-view smoke additionally splits a chord, drags its boundary onto a half beat and checks exact undo. Bar insertion currently rejects authored notation/musical time maps and insertion inside a repeating MIDI clip. Split a repeated clip at the insertion boundary first. Imported Production automation and cross-boundary imported audio require companion editing support. macOS, physical MIDI controllers and listening comparisons in external DAWs remain unverified for this change.

## 2026-11-27 — Reverb metering, arrangement bounce and score editing

Branch `codex/reverb-bounce-score-workspace` starts at `803c0f0`. Ctrl/Cmd-click track names, or Shift-click a range, and use the track context menu to render one summed audio track. Single-source bounce retains the earlier pre-fader behaviour. Ctrl/Cmd-click arrangement clips, then right-click a selected clip to render only those IDs between their original outer tick boundaries. The piano roll keeps its editing focus while building a bounce selection. Verify embedded WAV frame lengths, output level and start ticks in the track-view smoke test.

In the part score, Piano Roll opens a lower MIDI editor for the displayed part. Part selection drives the editor, manual score page steps move the piano time window, and piano edits and undo refresh the staff. The audio editor shows the selected pitch and semitone and reset buttons below the warp controls. A WAV without pinned pitch observations is analysed on a cancellable worker, including recordings longer than eight million frames. Polyphonic overlaps with model observations remain protected. The standalone and nested Studio VST3 share the score and clip editors.

The original SUPER KNOBBER REVERB matrix and state IDs are preserved. The native editor pins Dry/Wet, Decay, Pre Delay and Output. The wet meter and wet waveform follow the amount actually sent to the output. Input filter and post-EQ comparisons have dedicated signal taps. The five RT60 display values are decay targets. A 20 ms dual-tap transition smooths pre-delay automation. The source device importer regenerates `Controls.h`, `Engine.h` and `Engine.cpp`; the crossfade and waveform live in separate native headers. Source reproduction was checked against the supplied v1.0 AMXD. The updated screenshot is in the illustrated plug-in guide.

Windows x64 Release built all targets and passed 48/48 CTests, including an actual note edit and undo in split score view, audio bounce sample comparisons and reverb meter tests. The GUI smoke also passed from the extracted portable executable. The final Setup.exe and Portable ZIP are in `E:/OSTF-Studio-build-cache/reverb-bounce-score`. ZIP CRC and SHA-256 comparison passed for the extracted executable and all 41 VST3 binaries. The standalone menu test checks the seven current menus, and the voicing heading shares the row traversal used for painting and hit testing. Manual installation, macOS, third-party DAW testing and a listening comparison with the M4L original remain unverified for this build.

## 2026-11-27 — Arrangement lane editing and Scale Editor audition

Branch `codex/global-lane-editors` starts from `55c6dcd`. Select a section, chord, key, scale or meter clip in the arrangement to open the lower editor. The selectors and chord list share the arrangement selection. A new scale follows the clicked chord, bounded by adjoining scales. For an existing scale spanning several chords, **This chord only** preserves the other pieces and their harmony-scale references. Project changes use Studio's score validation, undo history and Scale Editor connection. The voicing track has its own group heading.

Scale Editor exposes the audition section next to Play and Stop. The factory Paper Lantern Replies project has chords and no saved scales. An entirely unassigned range plays labelled suggestions; partially assigned ranges retain their rests. The assigned-scale commands always address the audition instrument, including the internal reference tone. With the transport stopped, an unarmed editor's preview reaches the master on a muted track.

Splice and Melodyne use the normal VST3 browser. The dedicated external connections menu, standalone WAV exchange and network Link transport were retired. In another DAW, Studio VST3 follows host seconds through the score tempo map. A matching first downbeat, tempo map and meter map are required for identical bar numbers.

Build the standalone, Studio VST3 and Scale Editor VST3 with the normal Release configuration. The track-view smoke test opens the lower editor from each lane and writes and undoes a scale. The gallery test checks track direction references after splitting a scale, transport smoke covers muted monitoring, and the Scale Editor WebView test clicks the audition controls and measures audio.

Windows x64 Release passed all 48 CTests. With the bundled Paper Lantern Replies score, the audition planner produced 32 notes for Intro and 448 for the whole song, both beginning at zero. Local Setup and Portable ZIP were built in `E:/OSTF-Studio-build-cache/global-lane-editors`. ZIP CRC verification passed, and the extracted standalone and all 41 VST3 binaries matched their build outputs by SHA-256. The installer was not run. macOS, physical listening and commercial DAW/third-party plug-in interaction were not rechecked for this change.

## 2026-11-27 — SUPER KNOBBER REVERB, mix export and track bounce

Branch `codex/knobber-reverb-audio-export` adds the independent stereo VST3 effect `Skr1`. The source is the supplied SUPER KNOBBER REVERB v1.0 device, SHA-256 `95a376328808e8911e45ddd30ced3ad4396cf131e8befe1a0c5e61d9eca758de`. Run `python tools/import_knobber_reverb.py <device.amxd>` to regenerate the delay network and preset tables, then clang-format the three generated C++ files. The 49 algorithms, 13 source profiles and 10 styles use the original control mappings. The two shimmer harmonies use Signalsmith Stretch.

In Studio, use **File → Export mix as audio** to render the arrangement. Each encoder supplies the available rate and quality choices. The optional tail can extend the master by up to 30 seconds. Right-click a source track and select **Bounce to new audio track** to print its instrument and inserts before the fader. The original remains available. The new track starts muted and contains stereo 48 kHz/24-bit WAV audio embedded in the project. Chunk boundaries follow score ticks so longer bounces fit the existing per-asset limit. The total package audio budget still applies.

Build the usual Release targets plus `ostf_reverb_export_tests`. Its optional second argument after the VST3 path is an output directory for the Hall editor screenshot and Ambience, Hall and Shimmer impulse responses. The codec tests encode and decode stereo fixtures, check lossless resolution and confirm cancellation preserves the destination. The Studio track-view test exercises rendering through the actual workstation and saving the result to OSTFP. The development builds are local. macOS compilation and physical DAW testing remain outstanding for this change.

Windows x64 Release compilation passed for the standalone, workstation VST3 and Reverb. All 49 CTests passed, including the rerun of the track-view test after fixing its temporary input buffer. All four installer-choice tests passed. Setup and the Portable ZIP were generated. The extracted application and all 41 VST3 binaries matched their build outputs by SHA-256. The installer itself was not run.

For the original Max audio path, run `python tools/knobber_reverb_reference.py <device.amxd> <folder>` and open the generated patch in a separate Max instance. Channel three of `Max-Hall-trace.wav` marks the input impulse. At 48 kHz with Hall fully wet, the first second of stereo VST3 output measured 0.44 dB lower RMS than the Max reference. The sample correlation was 0.915. These measurements cover one preset and one input. The other presets, including both shimmer pitches, still need comparative listening on musical material.

## 2026-11-27 — assigned scale audition and FX chain controls

Branch `codex/assigned-scale-audition`. Open Scale Editor inside Studio, select Harmony or a pitched track, then select a chord in the desired section. **Play section** and **Play song** audition saved pitch collections using the selected instrument and the score tempo map. Unassigned spans remain silent unless a song scale supplies the harmony default. Conflicting collections leave rests. **Stop** releases the preview independently of the Studio transport. The standard workspace opens directly. The basic JUCE editor remains available automatically if the system web view is unavailable.

In the FX chain, an active bypass has an amber background and the label **Bypassed**. Drag the handle to reorder slots, or focus it and use the arrow keys.

Windows x64 Release builds of standalone Studio, the workstation VST3 and Scale Editor compiled locally. All 48 CTests passed. After extending authored scale-source handling, all eight Scale Editor checks passed again. The WebView test plays a saved section through the nested instrument and measures its audio. The Japanese recall test measures the drag-range label against the button bounds. Run `ctest -C Release -R ostf_scale_ --output-on-failure` with the GUI build. macOS validation and physical listening for these changes remain pending.

The public homepage feedback update is [PR #10](https://github.com/yoh-nak/OSTF-Studio/pull/10). The English and Japanese READMEs link to bilingual issue forms. The development binaries are local.

Windows Setup and the Portable ZIP were generated. The ZIP extracted successfully with 40 VST3 bundles. SHA-256 hashes for the extracted standalone application, Scale Editor and SUPER KNOBBER LEAD matched their tested build outputs. All four installer-choice tests passed. Interactive installation was not exercised.

## 2026-11-27 — SUPER KNOBBER LEAD v1.2

Branch `codex/super-knobber-lead` adds the independent Skl1 VST3, its preset bank, illustrated guide and host test. Source device SHA-256 is `9db41af6660b1ac8c8ba2a052fefa3f6c92dc22519f2fa4aef7c04a0f46811d5`. The editor groups 132 original sound controls into 19 sections across five resizable pages. It exposes direct automation, mono/three-voice playing, sustain, bend and MPE. The Max for Live Blue Hand proxies and assignment switches were retired for this port.

Build `ostf_knobber_tests` with the GUI enabled. Run `ctest -C Release -R ostf_knobber_tests --output-on-failure` in the build tree. To write the MIDI and WAV fixtures, invoke the test executable with the built VST3 bundle path and a second argument containing the absolute output directory. For an independent reference, run `python tools/knobber_reference.py <original.amxd> <folder>`, then open the generated patch in a separate Max instance and allow its RAM recording to finish. Repeat with `--bright-saw` for the A7 fixture. The comparison uses the original Gen~ synthesis and effects code. The harness supplies the note timing in samples and bypasses Live's MIDI input path.

Local Windows x64 Release compilation, standalone/hosted Studio builds, VST3 host recall, both sample rates, factory names, automation, screenshot capture and all 47 CTests passed. The four Python installer-choice tests also passed. Max rendered both reference fixtures at 48 kHz. For GM 082 the whole-phrase RMS level differed from Max by 0.002 dB or less at 1x. For the sustained A7 saw the non-harmonic energy ratio was −20.48 dB in Max, −20.48 dB in the native 1x engine and −29.07 dB at 2x. These measurements cover those two fixtures. Commercial DAW interaction, controller hardware and macOS compilation/runtime remain unverified for Skl1. Windows packaging and public release are separate from these audio checks.

The local Windows Setup and Portable ZIP were generated without installing them. The portable archive passed a full ZIP integrity check and included 40 VST3 bundles. Its Skl1 binary matched the one used for the listening tests. The local comparison pack includes six WAVs (GM 082 and A7 in each engine), the MIDI phrase and Japanese listening notes.

## 2026-11-27 — project-synced Scale Editor

Branch `codex/project-synced-scales`. Insert Scale Editor on an instrument track inside standalone Studio or the hosted Studio VST3. The project supplies chords and scale assignments. Choosing a candidate previews it. Setting it writes to the selected harmony or pitched-track target and updates the chord list. Save the song in Studio or the parent DAW. The current VST3 state holds view and audition settings. A legacy preset retains its old private score and draft on resave for recovery with the earlier plug-in.

The in-process VST3 project interface binds writes to a Studio instance, project generation and source digest. Studio validates and merges scale changes, records undo and updates its connected editors. Track and output changes renew the connection. Direct instantiation in another host displays the Studio routing instructions. The installer catalogue marks Ose1 as Studio-dependent. When using the DAW preset, select Scale Editor in addition to the workstation VST3.

Windows x64 Release builds cover Studio, the hosted workstation and Scale Editor. CTest passed all 46 tests, including project connection, WebView editing, recall, the left pane after an external chord/scale edit, stale revision rejection and Studio undo. The installer catalogue tests and file-free Inno Setup wizard tests also passed. The plug-in guide image shows the Japanese workspace from the Windows build. Commercial DAW interaction and macOS runtime verification are outstanding for this change.

## 2026-11-27 — illustrated manual and plug-in guide

Branch `codex/illustrated-manual` contains documentation and screenshots. The Japanese and English READMEs link to `docs/manual/` and `docs/plugins/`. The guides distinguish Public Alpha 1 (38 VST3s) from the subsequent development build (39, including the hosted workstation). Update both languages when the installer catalogue changes.

Windows editor images came from Release builds. The workstation image uses the Paper Lantern Replies project, the analyzer uses a test signal, and the Scale Editor image shows its Japanese visual workspace. Check each catalogue entry against its gallery heading, image and index link in both languages. The external-host section documents the Windows playback, transport and recall checks from the hosted development build. Commercial-host and macOS playback were not tested for this documentation change.

## 2026-11-27 — all components selected on opening Setup

Branch `codex/all-components-default`. Both Windows installer filenames now use the full preset on every ordinary launch, including upgrades. The DAW preset remains available by choice or via `/TYPE=daw`. Selecting a plug-in marked `requiresStudio` checks and locks the application until the last such plug-in is deselected. Independent VST3s and the standalone application can be deselected separately.

The four installer catalogue tests passed. File-free native Inno Setup runs used the production choice declarations for both Windows variants, checked every row on launch, then exercised dependency locks, category clicks and explicit custom selections. The corrected VST3-named installer uses the same local path as the preview below. No installation on the user's machine was performed.

## 2026-11-27 — Windows installer for trying Studio in another DAW

Branch `codex/studio-vst3-setup`. Pass `-ForDAW` to `packaging/windows/Package.ps1` with the usual Windows Release paths. The local output is `E:/OSTF-Studio-build-cache/studio-vst3-daw-installer/OSTF_Studio_VST3_Windows_x64_Setup.exe`. It starts with **OSTF Studio (VST3)** and the 15 bundled instruments and effects referenced by the embedded Paper Lantern Replies production session. The standalone application is optional. In an instrument track, open **OSTF Studio → File → Demo songs → Paper Lantern Replies** and start the host transport.

The four installer-choice tests and native Windows wizard test passed. A file-free native wizard compiled with the production component and type definitions independently returned the exact 16 expected plug-in codes with the application unchecked. The external-host audio test passed using just these 16 copied bundles, including editor creation, project state recall, stereo playback and host stop. Verification used local Windows x64 and did not install into the user's DAW or run Ableton Live.

## 2026-11-27 — optional application in the component installers

Branch `codex/optional-studio-installer`. The Windows and macOS installers use the catalogue's optional boolean `requiresStudio`. Selecting any marked plug-in selects and locks the standalone app. Deselecting the last one unlocks it. The 39 current VST3s can be installed independently, including the hosted workstation, Scale Editor and Formant Singer. Windows plugin-only selection omits the app payload, shortcuts, associations and app uninstaller. The shared VST3 installer retains its own uninstall entry.

Run `python tests/installer_choices.py` for both catalogue generators. On Windows run `python tests/installer_choices.py --windows-wizard "<path to ISCC.exe>"` to exercise the real Inno component list without installing software. Both checks passed, including two simultaneous dependencies, category selection, presets, and a command-line selection. The Windows Setup for the SVP-enabled build was generated locally under `E:/OSTF-Studio-build-cache/optional-studio-installer-windows`. Clean-machine installation and macOS Installer interaction have CI checks but were not run locally.

## 2026-11-27 — Synthesizer V vocal export

Branch `feat/synthesizer-v-vocal-export` adds **File → Export Synthesizer V (.svp)** to the standalone and hosted workstation. Choose the lead, chorus, or both. The writer uses separate monophonic SVP tracks for distinct voices and simultaneous harmony notes. It preserves aligned lyric text, enabled arrangement notes, tempo and meter. Select voice databases in Synthesizer V. Formant Singer also assigns a group of equally many lyric units and notes one to one, preventing repeated syllables on short notes.

Build the Windows Release targets `OSTFStudio`, `ostf_hosted_studio_tests`, `OSTFSynthSinger_VST3`, `ostf_singing_tests` and `ostf_studio_ostfp_tests`. Run `ctest -C Release -R ostf_studio_synthv_export --output-on-failure` in the build directory to produce the three Paper Lantern Replies projects under `svp-test-output`. LibreSVIP 2.9.2 independently loaded all three and reproduced the original 194 lead and 10 backing notes, including their pitches, times and lyrics. Vocal synthesis in the commercial Synthesizer V editor, subjective listening and macOS execution remain unverified.

Windows x64 Release passed all 46 CTest cases. Additional SVP assertions checked the selected comp and an instrumental countermelody. The local portable build and three sample files are in `E:/OSTF-Studio-build-cache/synthv-export-windows`. The staged application opened the demo in its startup smoke test and the staged workstation VST3 passed its external-host playback and recall test.

## 2026-11-27 — plug-in switches and transport key display

Branch `feat/device-bypass-camelot` builds on the hosted workstation. Both installer component trees use each VST3's display name. Bundle paths and component IDs stay stable for upgrades. The transport retains the last effective key at the end of a score. Clicking its Camelot code opens a 24-key wheel with the current key highlighted.

Track instruments, track and output inserts, and individual rack devices can be bypassed while keeping their assignment and preset. Shared instruments have one switch for all routed parts. Production Session devices use the published `enabled` and `bypass` properties. Studio-only inserts use the existing host extension, and racks keep their nested switches in plug-in state. The 5.2 round-trip test changes an imported device with an external ID and reopens its original project. Formant Singer also handles Japanese punctuation around English display lyrics with katakana readings. Scale Editor's instrument list shows the VST3 path on hover.

The Windows x64 Release build passed all 45 CTest cases, including audio rendering, rack state recall, Scale Editor audition and the hosted workstation. Both installer-choice tests passed and all 39 display names matched the audio classes in the built Windows VST3 metadata. macOS execution, installation on a clean PC and subjective listening to the revised singing remain unverified.

The local Windows Setup executable and portable ZIP were generated with `packaging/windows/Package.ps1`. The application and all 39 VST3 binaries extracted from the ZIP matched the tested binaries by SHA-256. The extracted application opened Paper Lantern Replies with `--startup-smoke`. Running `ostf_hosted_studio_tests` against the extracted `OSTF Studio.vst3` also passed.

## 2026-11-27 — host the workstation as a VST3

Branch `feat/hosted-studio` adds a stereo VST3 instrument with the standalone arrangement, live session, mixers and editors. Open a score or project inside the editor. The editor may close while the DAW continues playing. The host saves an OSTFP snapshot with instrument and effect state. Host MIDI is routed to the active Studio input. DAW transport follow is enabled by default and can be switched off. The workstation keeps the OSTF tempo map.

On Windows x64, build `ostf_hosted_studio_tests` in Release and run `ctest -C Release -R ostf_studio_external_host --output-on-failure` in the build tree. This independent host loads the actual VST3 bundle, recalls Paper Lantern Replies in a second instance with the editor closed, detects audio on the stereo bus, stops the host and checks for silence. The installer-choice tests cover the new composition-tool entry for both installer definitions.

Scale Editor now finds adjacent portable instruments from the Windows module inside a VST3 bundle. Studio, Scale Editor and the racks exclude the workstation from their own instrument choices. Formant Singer retains English dictionary timing with punctuated display lyrics and katakana readings. Tests cover both matched and ambiguous readings.

Windows x64 Release passed all 45 CTest cases and both installer-choice checks. The local portable preview contains 39 catalogued VST3 bundles with module metadata and license files. The staged standalone passed its startup smoke test and the staged workstation bundle passed the external-host test from its portable location.

This iteration targets local Windows development. Commercial DAW interoperability, audible singing quality and macOS remain unverified for this build. The current transport follower uses the message thread. Sample-accurate loop starts, host tempo automation and offline rendering need separate work.

## 2026-11-27 — Public Alpha 1

The owner withdrew the three experimental GitHub Releases and their 12 attached files. The experimental tags remain available for source history. The candidate previously called alpha 4 is now **OSTF Studio Public Alpha 1**, with a fresh tag name reserved for publication, `v1.0.0-public-alpha.1`. PR builds show `1.0.0-public-alpha.1-dev` in Studio and in both installers. The package receipt version remains numeric for upgrades. Review the Windows and macOS checks in [draft PR 7](https://github.com/yoh-nak/OSTF-Studio/pull/7). Publishing still requires explicit authorization.

## 2026-11-27 — compact Scale Editor controls and alpha 4 preparation

The public README introduces Studio with a 1536 × 970 PNG from the Windows Portable running Paper Lantern Replies. To reproduce it, set `OSTF_LIVE_MATRIX_PNG` to an absolute output path and run Studio with `--live-session-smoke examples/demo-songs/paper-lantern-replies.ostf` using an absolute fixture path. Keep `docs/images/ostf-studio-live-session.png` with the README in the source tree so branches and release tags resolve the same illustration.

Toolbar and text-view buttons use compact English and Japanese labels with vector icons. Pointer hover and keyboard focus open the action description; Escape dismisses it. The Studio exchange group, selected audition instrument, disabled host-read state and drag grip remain visible. Headless Edge exercised the Japanese toolbar, a disabled control’s hint, keyboard focus, Escape, drag and text import at widths of 1440 and 760 pixels.

The Singer's English syllable matcher handles the final /ndz/ written as n-zu in “hands” and still honours a separately transcribed stop. The regression uses the reading from Paper Lantern Replies. The next candidate is `v1.0.0-alpha.4`; publication requires a separate authorization.

The image is on public main through [PR 6](https://github.com/yoh-nak/OSTF-Studio/pull/6). [Draft PR 7](https://github.com/yoh-nak/OSTF-Studio/pull/7) builds the candidate for Windows x64 and macOS arm64. Its first macOS run caught the demo verifier applying the 5.1 version constraint to the empty 5.2 score. The verifier now checks the startup document against the pinned 5.2 schema bundled with Studio, resolves companion schemas offline, and still uses the official 5.1 validator for all eight existing demo packages. All eight passed locally. Build, test and installer results for the candidate are recorded in the PR checks.

The offline English/Japanese A/B from the Pre-Chorus first differs at 9.811 s, on the “hands” onset at 9.808 s. Both renders have the same duration. Real-device listening remains open. The local Windows Release build passed all 44 tests on the full rerun, after a transient waveform timeout and three successful focused repeats. The extracted Portable passed the Live Session smoke and all 39 executable and VST3 hashes matched the build outputs.

Windows CI on a clean checkout exposed missing OSTF 5.2 package fixtures. The 16 files under `tests/fixtures/ostf52` match the official release byte-for-byte; the package test now checks their presence before exercising imports and round trips. Studio smoke test failures include the check number in the CI log.

The manufacturer filter smoke test seeds a temporary in-memory catalogue, so it also runs on machines with no installed instruments. The GM editor smoke waits for its asynchronous editor instead of assuming a fixed startup delay (12 consecutive Windows passes). macOS CI reproduced an invalid free in both the FM and Harmonizer VST3 editors while JUCE was constructing a slider. The macOS build now applies hidden visibility to the shared static module code and exports only the three VST3 entry points from each bundle. The same nested-editor tests exercise this boundary in CI.

After isolating the VST3 symbols, macOS opened both editors and passed 42 of 43 tests. The remaining test checks keyboard focus after opening an effect from its chain. On macOS that test now uses on-screen windows, checks for unexpected focused peers and accounts for another application being active. Studio restores the editor's native key status after reordering an owned window when Studio is active. The release-source builder also archives the pinned Ableton Link and standalone Asio checkouts, verifies the README illustration and configures the extracted source without fetching dependencies on macOS.

## 2026-11-27 — Scale Editor score exchange, text workflow and sung ノット

Branch `feat/ostf-52-studio`. The header exposes the audition instrument, test note, language choices, Studio score input, clipboard and a separate drag grip. Studio score input is enabled only after the hosting instance supplies a score through the VST3 score interface. A recalled document or an OSTF file opened in another host does not enable it. Dragging captures the current assignments when the pointer crosses the threshold, even when the browser releases pointer capture during the gesture. The receiving Studio instance still checks the original score revision and supports Undo.

The text view names the document open in the plug-in and distinguishes displaying it in the text box from loading the text box into the plug-in. Save As writes the edited OSTF to a file. Whole-song scale proposals have an explicit local apply step. The chord timeline reserves width for the section name, with its disclosure arrow on the left and its completion count on the right. Unnamed sections show just their chord count beside the arrow. The three language choices and the song style menu use the Studio palette. Coverage includes the seven native finishes and computed control colours in the embedded editor.

Formant Singer accepts a written オ for the English dictionary AA vowel when the consonants and remaining katakana agree. In “not / ノット” it carries the ノ vowel into a single /t/ release. Tests also cover “clock / クロック”, the unmatched reading ネット and literal Japanese. An offline A/B from the Paper Lantern Replies bridge first differs at 1.54 s on the target note. Subjective checking on the user's audio output remains open.

Windows x64 Release was built locally. The 44-test run passed 43 checks and exposed a recall test that still expected the old Save label. After updating its English and Japanese assertions and rebuilding, all nine affected Scale Editor and host checks passed, including session recall. The embedded editor was tested from an empty state and a recalled project. A separate Edge check exercised continuous pointer movement across a capture loss, Japanese text validation and import, unnamed sections and a 760-pixel window. The OS file-drop receiver and web drag gesture have separate coverage. A manual cross-DAW drag and the macOS build remain unverified for this change.

The Portable under `E:/OSTF-Studio-build-cache/menu-contrast-sung-vowels/Portable` contains the Studio executable and 38 bundled VST3s. The executable and all 764 bundle files were hash-checked. The common Windows Scale Editor VST3 matches the Portable build.

## 2026-11-27 — Studio colour themes in plug-ins and short English releases

Branch `feat/ostf-52-studio`. All bundled plug-in editor families share the Studio console theme and control rendering. A window reads the saved theme when it opens. The Scale Editor also applies it to its embedded workspace and independent instrument picker. In the search field, Up/Down selects an instrument, Enter loads it, and Shift+Enter loads and plays C4 with the search and manufacturer filters still in place.

The Singer now recognises the written small ッ in a matching English syllable ending in a stop. On “Look / ルック” and “Let / レット” it keeps the authored vowel and uses the English stop's closure and release. The regression checks 88 ms of vowel and 32 ms of consonant on a 120 ms note, and checks literal Japanese and mismatched English spellings separately. For the listening comparison use Paper Lantern Replies, Pre-Chorus, the phrase “Look for the flame”, built-in Mei, original tempo and note velocities.

Windows x64 Release built successfully. All 44 CTest cases passed. A separate run loaded the installed FM8 from the picker and measured a C4 peak of 0.07170 with Shift+Enter. The new Portable is `E:/OSTF-Studio-build-cache/studio-plugin-theme-short-stops/Portable` with eight demo projects. The executable and all 764 files in its 38 plug-in bundles were hash-checked against Release. Use the GM bundle from `OSTFGMSoundModule_artefacts/Release/VST3`. The common Windows VST3 Scale Editor binary matches this Portable. A separate run of the packaged Studio opened Paper Lantern Replies and wrote a four-bar vocal WAV through its Singer.

Next to the Portable, `look-before-after.wav` contains two 1.60-second mono excerpts at 48 kHz and equal gain. The new one starts at 2.00 seconds. The full before/after renders first differ at 6.734 seconds, during “Look”. `studio-chorus.png` is an actual Chorus editor capture. Subjective listening, macOS, CI, rebuilding installers, and a new interactive check in Ableton Live are outstanding for this build.

## 2026-11-27 — integrated Scale Editor workspace

Branch `feat/ostf-52-studio`. The embedded Scale Editor opens directly to an empty file/drop prompt or the supplied score. File operations, assignment history, automatic assignment and OSTF text use the original workspace controls. Studio exchange, explicit apply to the plug-in score, language and the simple editor are in **Studio / Settings**. Instrument selection and editor, the test note and both MIDI switches are beside the audition keyboard. The development demo menu and automatic demo loading have been removed from the plug-in.

Windows x64 Release passed all 44 CTest cases on the integrated toolbar build. After adding the empty startup screen, all eight Scale Editor and Studio plug-in focus tests passed again. The linked-save test opens an empty embedded editor before dropping a real score, saving a scale and detecting an external file change. The workspace test checks the full editor bounds and uses the embedded picker and apply action. The latest local Portable remains `E:/OSTF-Studio-build-cache/vocal-tempo-scale-relink/Portable` (38 VST3 bundles, eight demo projects). Both the Portable and registered common Scale Editor bundles matched the Release output. CI, macOS, installer regeneration, physical drag to another DAW and an interactive Ableton Live session were not exercised this round.

The user removed REAPER from the development environment. Its five local test hosts, the installer, matching factory plug-ins/resources and the MIDI-through JSFX probe were moved to the Recycle Bin. Keep future verification on the Studio/JUCE test hosts or the user's designated DAW. Do not relaunch or reinstall REAPER for these checks.

## 2026-11-26 — connected sung syllables and Scale Editor instrument recovery

Branch `feat/ostf-52-studio`. Windows x64 Release passed all 44 CTest cases. A previous run timed out in `ostf_studio_written_notation`; the full repeat passed this case in 3.14 seconds. The local development Portable is `E:/OSTF-Studio-build-cache/vocal-tempo-scale-relink/Portable` with 38 VST3 bundles and eight demo projects. The application and every file of both changed bundles matched the Release output. The common Windows VST3 location also contains this Scale Editor. CI, installer generation, macOS and a new Ableton Live set round trip were not verified.

Singer now handles syllable-aligned multisyllable English with an authored katakana reading, as well as a single syllable sung over several notes. The regression uses “flame” on three pitches with the note references out of time order. The opening consonant is attached to the first note, the middle sustains the vowel and the last note releases the glide and /m/. The OSTF reader schedules articulations using the tempo map even when a tempo change falls within the note. The 480-PPQ regression for “street” starts at tick 480 at 240 BPM, drops to 120 BPM at tick 720 and ends at tick 960. All phone edges match a 375 ms note in elapsed time.

For the listening check, a temporary Paper Lantern Replies fixture put “flame” on three short notes at 78 BPM. The published local comparison `flame-before-after.wav`, next to the Portable, plays the old rendering at 0 seconds and the new one at 1 second. Both excerpts are 0.5 seconds, stereo, 48 kHz, matched to the quieter RMS. The current Portable's full vocal render was byte-identical to the “after” source. Subjective vocal quality still needs listening feedback.

Scale Editor's visual keyboard opens the instrument list. Selecting a relocated VST3 of the same class restores its saved parameters. The Windows regression moves the saved FM Synth path out of reach and checks the Tone parameter returns to 0.19. A separate test loaded the installed FM8 from the picker and measured a peak of 0.07170. The linked-save test wrote edited scales to a disposable OSTF, preserved an unrelated high-precision number and rejected a subsequent overwrite after an external edit. Scale returns to Studio also work through the clipboard with source-revision checks and Undo.

REAPER 7.86 x64 loaded the registered Scale Editor VST3 from Common Files in an isolated test project and rendered the reference instrument for three seconds (48 kHz stereo, 24-bit PCM, peak 0.09449). The source project was seeded with the unchanged Neon Platforms OSTF as plug-in state. The project was saved and reopened through REAPER. Reading the recalled VST state returned the exact original UTF-8 score with all 74 chords and its scale assignment. This exercises external-host audio and project persistence. Interactive scale editing and linked-file saving were exercised separately by the Windows workspace test. For a manual repeat, open Neon Platforms in the VST3, save the host project, reopen it and inspect the OSTF Text tab. `paper-lantern-chorus-before-after.wav` beside the Portable compares four bars at 78 BPM; the second excerpt starts at 13.08 seconds.

The strengthened `ostf_scale_linked_save` case then passed separately in 6.31 seconds. It opens a demo copy with an empty scale lane, selects the first chord, invokes the same Set Scale action as the UI, saves the linked OSTF and checks the scale intervals and exact chord range from disk. It also checks the unrelated high-precision decimal and an external edit conflict.

The supplied Scale Editor v1.0 Max device contains its editor in the codebox's base64 HTML_PARTS. Compared with `ScaleWorkspace.html`, every original named JavaScript function and each of the 174 literal element IDs was found. A syntax-tree comparison counted 239 named function declarations including repeated names. 198 bodies were identical after normalizing line endings and 41 differed. Running each embedded adviser's `SA.candidates` on the same unmodified demos produced identical ordered candidate tonics, scale names and intervals for all 55 chords of Paper Lantern Replies and all 74 of Neon Platforms. A comparison of the actual M4L and VST3 behaviour for every control, preview/MIDI route and file operation is still open.

## 2026-11-26 — singing katakana on short notes and comparing hosted instruments

Branch `feat/ostf-52-studio`. The Windows x64 development Portable is `E:/OSTF-Studio-build-cache/katakana-phrasing-52/Portable` (38 VST3 bundles, eight demo projects). The app and the contents of the Singer and Scale Editor bundles were checked against the Release build. All 44 Windows Release CTest cases passed. CI, installers, macOS hardware and an external DAW round trip were not exercised for this change.

Use Paper Lantern Replies at its original 78 BPM, the Mei voice and the four bars of Pre-Chorus. With the score's English lyric and matching katakana reading, the 337 ms test note for “street” allocates 204 ms to the central written vowel, up from 134.8 ms. The test also covers “lights”, “flame”, unknown or deliberately different readings, and katakana-only input at two note lengths. Several syllables within one English word still require further work. The old and new mono excerpts each contain 591872 samples at 48 kHz. To reproduce, run `ostf_singing_tests <paper-lantern-replies.ostf> <new-output.wav> bilingual-mei` at each revision. The machine-local `prechorus-A-B.wav` next to Portable joins the two renders at matched RMS, with the new render starting at 13.08 seconds. A separate `--vocal-track-smoke` capture of the Japanese opening vocals through the new Portable was byte-identical to the previous Portable's capture. Audio renders and timing tests do not establish perceived vocal quality.

In Scale Editor, search under **Instruments**, use **Load and audition** to hear C4 and compare additional results with the filter intact. **Load** finishes the selection. The Windows test exercised an installed FM8 instrument through the picker with a 0.07170 peak. Full M4L feature parity is still unverified. The Japanese take guide now distinguishes native 5.1/5.2 MIDI comps from the remaining audio-take, recording and live-edit milestones.

## 2026-11-26 — global Scale lane, short vowels and instrument audition

Branch `feat/ostf-52-studio`. Open the Blue Hour Waltz demo: it has a key and no assigned scale. Its global Scale row now sits between Key and Meter. Double-click an unassigned bar to choose the tonic and mode. Use **Set scale for this bar** to override a song default. The row shows the inherited scale on either side of a timed assignment. Splitting an inherited interval respects nearby shared assignments, and a join can retain either side. The display alone does not create events in the score.

The four-note Mei test uses 72 ms notes separated by 8 ms. The Singer now advances a short stable vowel and nasal body through the recorded sustain at up to its natural speed. Note pitch, consonant timing and the length of the score remain separate. A CC11 change on a sounding voice ramps over 4 ms. The test checks that an initially silent channel stays silent, another channel is unaffected, and a 10 ms stable vowel uses 10 ms of its recording. Use `ostf_singing_tests <paper-lantern-replies.ostf> <unused-output.wav> short-mei` to audition the short fixture.

Windows Scale Editor keeps the open native editor and hosted instrument when the same plug-in is auditioned again. A failed load leaves the filtered picker open with the error. The Windows hosted test checks the active native editor survives; a separate audition with the installed third-party FM8 produced a peak of 0.07170. External DAW interaction, subjective vocal quality, complete M4L feature parity, CI and macOS hardware remain unverified for this change.

The development Portable is `E:/OSTF-Studio-build-cache/global-scale-52/Portable` (38 VST3 bundles, eight demos). The executable and the two changed plug-in bundles were checked against the Release build. Use `--track-view-smoke tests/fixtures/10-comprehensive-core.ostfp` with an absolute fixture path to exercise the empty row and the Dorian preset. Set `OSTF_GLOBAL_SCALE_PNG` to a new PNG path to capture the arrangement.

Windows x64 Release passed all 44 CTest cases. The demo gallery checks an imported 5.1 song with an empty row, a timed override, inherited names on both sides, splitting, both join choices and Undo. The updated Windows Portable is local. Installer builds and release publication were not run.

For a matched listening check, copy the standalone Paper Lantern Replies score and its referenced chimes WAV, change the test copy's first tempo from 78 to 312 BPM, and run `--vocal-track-smoke <test-score> <new-output.wav>` with the previous and current Portables. Both four-bar captures lasted 3.077 seconds. Their normalized sample-difference RMS was 0.01426; the updated peak was 0.2573. The same four bars at the original 78 BPM were sample-identical. The test copy and listening WAVs are machine-local.

## 2026-11-26 — waveform pitch and warp in one editor

Branch `feat/ostf-52-studio`. Select an audio region in the arrangement. Double-click the upper waveform to add a pitch-preserving warp marker, then drag it horizontally. Drag a note in the lower lane vertically to retune its source interval by semitones. Both lanes use the same timeline and Undo history. For aligned stems, enable **Link aligned stems** before moving a marker. It links matching region timing and leaves each stem's pitch edits independent. Saved older rate-based warps retain their playback policy.

The 5.2 reference used for this change is `yoh-nak/Open-Song-Timeline-Format-5.2` at `2be1c2ddd62708fdd4f9ffd86403c86336cc7a9f`. Use `11-audio-single-edit-render.ostfp` to reproduce editing both an original and a replacement region. For supported Production packages the project round-trips Studio-specific edits, preserves score and source asset bytes, and updates the Production digest. Standard linear fit can specify `preserve` or `followRate`. Independent note isolation in a polyphonic mix and interchange of the new region edits as native Audio Model edits are still open.

Build the Windows Release targets `OSTFStudio`, `ostf_studio_ostfp_tests`, `ostf_singing_tests`, and `ostf_scale_instrument_tests`. `ostf_studio_52` checks pitch, warp and package reopening: the 48 kHz one-second reference measured approximately 520 Hz in the +3-semitone interval and 440 Hz in the unchanged interval after moving the warp marker. `ostf_studio_written_notation` exercises mouse pitch and warp editing and TAB fingering export. `ostf_singing_tests` compares short-note boundaries with intervening expression or pitch-bend events. `ostf_scale_instrument_tests` checks selection across filters. An installed FM8 VST3 produced a nonzero audition (peak 0.0717) on Windows. Subjective voice quality, macOS hardware, external DAW interaction and complete M4L parity remain unverified for this change.

Windows verification on this branch: `ctest --test-dir <gui-build> -C Release --output-on-failure` passed all 44 cases. The separate GUI-off LLVM-MinGW build passed both headless tests with its `bin` folder on `PATH`. `ostf_studio_track_view` includes three stems and checks that a single Undo restores the linked pair, retains its individual pitch edit, and leaves the offset stem untouched. The GM checks exercise the five MIDI channels routed to the two GM instances in the current Neon Platforms arrangement. The new development Portable at `E:/OSTF-Studio-build-cache/pitch-warp-52/Portable` contains 38 VST3 bundles and eight demo projects. The executable, Singer and Scale Editor binaries matched their Release outputs. The portable opened the 5.2 audio example and the Scale Editor window, passed the three-stem test and rendered `paper-lantern-vocal.wav` (12.308 seconds at 48 kHz). No installer, CI or release was produced.

## 5.1 / 5.2 take and audio follow-up

On `feat/ostf-52-studio`, the first native MIDI take in a section can include multiple contained, disjoint clips. `ostf_studio_52` builds this case at both source versions, auditions the empty second take, edits the adopted first take, switches away and back, and verifies the original score survives a rejected overlap. The test also checks the asset digest, exclusive end frame and trim boundaries of the audio pitch readout.

`ostf_studio_written_notation` adds the official `14-notation-tab-percussion.ostf` example from the pinned 5.2 snapshot below. It checks the kick and snare staff positions, instrument names and MusicXML references, and produces `written-drums.pdf`. It also moves the pointer over the waveform editor for the original and replacement regions in `11-audio-single-edit-render.ostfp`.

With Node installed at configure time, `ostf_scale_take_context` compares the native adviser script and the embedded WebView script using the shared-vocal-track example. `ostf_scale_instrument_tests <FM8.vst3> <paper-lantern-replies.ostf> --audition` measured a 0.0717 output peak with the third-party instrument on Windows.

`ostf_singing_tests <paper-lantern-replies.ostf>` measures equivalent same-frame MIDI orderings, connected velocity changes and the tail of a held versus short Mei vowel. To compare the same four demo bars through two portable builds, run each executable with `--vocal-track-smoke <paper-lantern-replies.ostf> <new-output.wav>`. The build cache and listening WAVs are machine-local.

Windows x64 Release passed 30 focused CTest cases. The verified Portable build contains 38 VST3 bundles and eight demos. Its Studio, Singer and Scale Editor binaries matched the build outputs. The portable executable opened the official rendered-audio project, opened the Scale Editor window and rendered four dry lead-vocal bars of Paper Lantern Replies at 48 kHz. In the 12.31-second render, the release of the first note measured RMS 0.00793 at 30–35 ms after note-off, versus zero in the previous portable. Both were silent at 45–47 ms. In the separate short-note test the peak difference between MIDI orderings was zero. The connected 100-to-36 velocity change measured relative RMS 0.795 early and 0.360 after settling. Subjective vocal quality, a new external DAW session, CI, installers and macOS hardware remain unverified for this change. Interactive audio pitch editing and full Max for Live parity remain in progress.

## OSTF 5.2 Windows preview

Branch `feat/ostf-52-studio`. The schema snapshot and test fixtures come from official commit `2be1c2ddd62708fdd4f9ffd86403c86336cc7a9f`. Build `OSTFStudio`, `OSTFSynthScaleEditor_VST3`, `ostf_studio_ostfp_tests` and `ostf_pitch_probe` in a GUI-enabled Release build. CTest includes `ostf_studio_52`, `ostf_studio_written_notation`, the native-comp tests and the pitch-probe self-test. The written-notation test renders the official grand-staff piano example to PDF and checks transposing clarinet MusicXML.

Run `ostf_pitch_probe --self-test <existing-empty-directory>` for before/after WAVs. The 48 kHz two-note fixture measured 220.00 to 329.45 Hz for a 329.63 Hz target. The official audio-single-edit-render source measured 440.00 to 524.59 Hz over seconds 0.1–0.9 for a 523.25 Hz target. This demonstrates offline correction of a known monophonic interval. A user-facing pitch editor, polyphonic note isolation and macOS hardware verification remain open.

Windows x64 Release passed the 23 Studio/format checks followed by eight focused plug-in/format checks. The official fixture suite reopens six standalone scores and round-trips 14 of the 16 official packages. The remaining two exercise explicit import errors for unsupported sidechain and state-asset routing. The additional edited-score test reopens a changed score from a 5.2 package and compares its audio assets. The portable (38 VST3 bundles and eight demos) passed hybrid-score startup, Scale Editor window and vocal-track smoke checks. CI, installers and macOS were not run for this branch.

In the Scale Editor instrument picker, **Load and audition** plays one C4 locally even when preview MIDI is routed externally. A third-party FM8 test measured peak 0.0717. Run `ostf_scale_instrument_tests <path-to-FM8.vst3> <paper-lantern-replies.ostf> --audition`. Singer’s `nasal-join` option renders Mei entering ん from C4 toward E4. The first periodic window after the change measures 272.7 Hz and the later window 328.8 Hz. The regression also checks fresh vowel attacks and existing consonant closures. Expressive singing quality and full Max for Live parity require listening and host-level comparisons.

## Scale Editor keyboard MIDI thru and Mei stop releases

Branch `feat/scale-midi-thru-and-vocal-stops`. New Scale Editor instances enable **MIDI thru**. Existing host state without that option starts with it off. For external playback, route the plug-in's outgoing MIDI to an instrument track in the host. **Preview MIDI out** controls the comparison phrases independently. The packaged Windows VST3 test sends notes on channels 3 and 8 and compares their velocities and sample offsets. Processor tests cover a live key interrupting an audition, cancellation while the key is held, pedal release, and saved settings.

The Singer regression renders /pa ta ka/ using Mei, with a 35 ms consonant followed by a 65 ms vowel. The final 10 ms of /t/ before its vowel previously had zero RMS and now measure 0.00928. The test also checks closure and silence after the phrase. Reproduce with `ostf_singing_tests <paper-lantern-replies.ostf> <output.wav> stops-mei`.

## Scale Editor language and short sung phrases

Branch `feat/scale-language-short-phrase`. Scale Editor's upper-right menu starts on System and allows English and Japanese overrides. Its per-user setting works across host launches. The embedded editor changes language in place. Some detailed musical analysis, tooltips and diagnostic messages remain in English. Windows tests exercise a real WebView2 page with an unfinished JSON draft and a song titled “Save” to check that changing the UI language preserves both.

The Mei regression sends four 72 ms notes with 8 ms gate gaps. The early C4-to-E4 estimate moved from 328.8 to 275.9 Hz, reaching 328.8 Hz later in the same note. The first 5 ms RMS of the following /ma/ changed from 0.064 to 0.115. The phrase ends in silence. Reproduce with `ostf_singing_tests <paper-lantern-replies.ostf> <unused-output.wav> short-mei`.

Windows Release passed all ten tests selected by `ctest -C Release -R "scale|singing|^ostf_studio_(core_tests|open_score|languages)$" --output-on-failure`. The Windows development portable with 38 VST3 bundles and eight demo projects passed both `--vocal-track-smoke` and `--plugin-focus-smoke`. No macOS build, external DAW session or physical speaker listening was verified for this change.

## Linked scale files, audition MIDI output and singer pitch depth

Windows Release passed all nine targeted CTests. Reproduce with `ctest -C Release -R "scale|singing|^ostf_studio_core_tests$|^ostf_studio_open_score$" --output-on-failure` in the GUI build directory.

Branch `feat/scale-midi-linked-save-and-vocal-legato`. Windows Release builds use `OSTFSynthScaleEditor_VST3` and `OSTFSynthSinger_VST3`. Scale Editor can open a score from its file chooser or a drop on its header. Visual Save updates the linked file after a digest check. Save As creates a new binding. Host state stores the chosen preview route. Connect the plug-in's MIDI output on channel 1 to a downstream instrument when using **Preview MIDI out**. With the option off, **Instruments...** and **Test sound** audition the nested instrument. Windows tested the installed FM8 instrument through that picker (peak 0.0717).

The Windows linked-save regression loads the built VST3 through a JUCE host to check its event buses, then exercises the real embedded editor with a temporary copy of Neon Platforms. It verifies preservation of a high-precision decimal, an external-edit conflict and retention of unsaved work. The processor test checks generated note events at the correct sample offsets and note release when switching destinations. Native file opening supports Core 5.0 and 5.1. Complete Max device parity, Ableton downstream playback and macOS remain unverified.

Formant Singer joins adjacent recorded vowels on a single pitch trajectory. On the Mei C4-to-E4 regression, the early estimate changed from 328.8 to 272.7 Hz and settled at 328.8 Hz. **Vibrato / scoop depth** scales the score's two gestures and defaults to 100%. Run `ostf_singing_tests <paper-lantern-replies.ostf> <new-file.wav> bridge-mei` and repeat with `bridge-mei-40` to hear the same passage at 100% and 40%. The Bridge was sample-identical after the legato fix alone. The two depth settings produced different audio at approximately −19.48 dBFS RMS. Subjective listening and physical outputs are unverified. The Windows portable passed the vocal-track and Scale Editor host-window checks.

## Track-specific scale returns and recorded voice joins

Branch `feat/track-scale-return-voiced-stops`. The embedded editor saves OSTF 5.0 and 5.1 explicit improvisation scales on pitched tracks. A Studio return applies these directions and shared scales together in one undo step, preserving other directions and checking the source digest. The Mei singer closes English B, D and G within their allotted duration and phase-aligns connected voiced cycles. Windows Release passed eight focused CTests and the portable vocal-track and FX-window smoke checks. REAPER 7.86 rendered four MIDI notes through the Scale Editor to a stereo WAV (peak 0.0945). The manual external-host edit/save/drop workflow was interrupted. macOS and physical monitoring are unverified.

## Scale Editor instrument selection and short sung morae

Branch `feat/scale-instrument-browser-and-audition`. Build `OSTFStudio`, `OSTFSynthScaleEditor_VST3`, `OSTFSynthSinger_VST3`, `ostf_scale_instrument_tests`, `ostf_scale_editor_tests` and `ostf_singing_tests` in Release. The instrument picker reads the Studio scan and VST3 bundle metadata. Use Instruments → search by manufacturer/name → Enter, then Test sound. A missing score allows testing the audio path with a reference tone or nested instrument. Visual assignments can be dragged to the matching open Studio arrangement. The return file includes the digest of the opened score and unimported text is protected.

Windows Release passed six focused CTests for host resizing, instrument selection and audition, the embedded workspace, state recall, Singer and the scale document. The third-party check `ostf_scale_instrument_tests <FM8.vst3> <paper-lantern-replies.ostf> --audition` rendered a peak of 0.0717. The 38-plug-in development portable passed Studio vocal-track and FX-window smoke runs. The 45 ms Japanese /shi/ regression compares the last 15 ms at MIDI 55 and 67. Their RMS difference increased from 0 to 0.208. An RMS difference measures pitch sensitivity, not perceived vocal quality. Speaker listening and macOS are unverified.

## Sustained nasals and Scale Editor project recall

Branch `feat/singer-nasals-scale-resume`. With Mei at fixed pitch, switching the following vowel between A and I changed the last 40 ms of isolated English M, N and NG. The previous RMS differences were 0.084, 0.134 and 0.111. All three differences now measure zero and all three sustains have a nonzero RMS of 0.116. Run `ostf_singing_tests` for this comparison and for Japanese length marks on successive notes after ん. For a listening comparison render the same `bilingual-mei` excerpt of Paper Lantern Replies with each binary and match RMS.

Paper Lantern Replies has explicit katakana pronunciations. Its pre-chorus rendered identically after the English nasal fix alone. Japanese recorded morae now retain the duration of the voiced consonant-to-vowel transition on long notes. Tests cover long, short and open-ended MIDI notes.

The hosted Scale Editor now saves draft assignments, raw text and analysis settings as part of VST3 state. The Windows `ostf_scale_workspace_recall` test edits a real embedded workspace, reopens it on a fresh plug-in, checks the independently saved score and draft, applies the assignments, rejects a mismatched score digest and restores the original state while the editor is open. Rebuild Studio, Singer and Scale Editor together. Hardware listening, macOS WebKit, macOS package testing and CI builds remain separate checks.

Windows Release passed all seven focused CTests covering the core, Singer and Scale Editor. A development portable containing 38 VST3s passed Studio's plug-in window and vocal-track checks. The before/after pre-chorus is 12.33 s at 48 kHz. Both listening files have an RMS of −20 dBFS. The update changes the rendered katakana phrase. Perceived vocal quality still needs listening evaluation.

## Mei consonants and MIDI input in Scale Editor

Branch `feat/singer-consonants-scale-midi`. An isolated English /s/ rendered with Mei at MIDI 45 and 69 had an RMS sample difference of 0.171 in the previous build. The CV renderer was including the following pitched vowel. `ostf_singing_tests` now checks a non-silent, pitch-independent /s/ and /t/, a voiced Japanese /sa/, and a 100 ms noise-to-vowel transition with a 45 ms nominal attack. For listening comparisons run `ostf_singing_tests <paper-lantern-replies.ostf> <new-file.wav> bilingual-mei` for the English pre-chorus or `bridge-mei` for the Japanese bridge, and match RMS between revisions.

Rebuild `OSTFSynthSinger_VST3`, `OSTFSynthScaleEditor_VST3`, `ostf_singing_tests` and `ostf_scale_instrument_tests` in Release. Windows tests exercised the hosted WebView keyboard with notes on two channels, channel-specific note release, VST3 state recall into a fresh editor, and host window resizing. The Windows portable copy also runs the Studio host smoke tests. Physical MIDI keyboards, speaker monitoring and the macOS WebKit build need separate validation.

## Vowel resonance and hosted Scale Editor resizing

Branch `feat/singer-envelope-scale-window`. The former pitch-window renderer kept the score F0 but transposed the recorded vowel's resonances. A reproducible UTAU test vowel has a broad resonance at 1,600 Hz. At A2 and A4 its strongest measured harmonic moved from 990 and 2,200 Hz in the previous build to 1,650 and 1,760 Hz in this build. The test measures the stationary portion and checks the score pitch separately. Compare the same Mei phrase at matched RMS when evaluating audible changes. Source material is a short bank of pre-synthesized phones. Expressive singing and perceived naturalness still need listening evaluation.

The embedded Scale Editor's Open, Save and Save As actions now use the native validated score file path. The plugin remembers the window size while the same instance is open. Studio forwards resize constraints through its native plugin windows. Rebuild the Windows Release host and both VST3s together. Run `ostf_singing_tests`, `ostf_scale_workspace`, `ostf_scale_instrument_tests`, `ostf_scale_editor_tests` and `ostf_scale_host_resize`. The last test opens the VST3 on a real Studio track and changes its window size. The workspace test also checks that the embedded browser changes size. macOS hosting, hardware listening and manual file chooser interaction remain unverified for this change.

## Parallel racks, voice rendering and embedded Scale Editor

Branch `feat/performance-racks-and-voice`. Build both rack VST3s together with the Singer, Scale Editor and Studio app. The Scale Editor bundles the original offline workspace. The Windows build uses the pinned WebView2 SDK and ships its loader notices. The browser's scale and A/B auditions send note sequences to the plug-in's instrument. Applying assignments checks the opening score snapshot before updating the plug-in document.

Windows Release checks cover summed VST3 layers with serial inserts, the embedded workspace editing a demo and auditioning its nested instrument, singer rendering, Camelot mapping and the drum loop controls. For the same 12.33-second Mei phrase, the old and new renders had zero clipped samples. The factory A vowel supplies 2,312 source samples to the new sustain trajectory. Hardware listening and the macOS WebKit/VST3 path still need validation.

## Selectable plug-in installers

Branch `feat/selectable-plugin-installers`. Windows Setup and the Apple silicon PKG share the stock catalogue in `packaging/plugin_choices.py`. Run `python tests/installer_choices.py` to check both selection trees, the Windows helper payloads and macOS receipt mappings. Windows Setup and Portable ZIP were built locally from the 5.1 Studio build and 36 stock VST3s. The workflow exercises selective installation on each OS and full installation afterward. The macOS package and native install paths still need a macOS run.

## 5.1 score integration and demo arrangements

Branch `feat/ostf51-studio`. Schemas and the MIDI comp fixture are from upstream revision `957bd071cecc58a12f417ad212c40723ba9812ca`. To refresh the arrangements run `python examples/demo-songs/generate.py`, then run `examples/demo-songs/verify.py` with the checked-out reference repository path. Build the app, stock VST3s and GUI tests in Release. Run `ostf_native_comps`, `ostf_studio_demo_gallery`, `ostf_studio_stock_effects`, the two scale tests and `ostf_singing_tests`. ScaleWorkspace.html adapts the offline HTML bundled in the supplied OSTF Scale Editor v1.0 Max device. Scale-only return validates against the original working snapshot. On Windows the eight generated projects passed upstream package validation and Score, Production and Manifest schemas. The gallery load/save checks also passed. A real browser applied a scale to Paper Lantern Replies and the native ScaleDocument imported the export successfully. Both a standalone bridge and a hosted lead vocal rendered to 48 kHz WAV. Hardware monitoring, macOS and subjective vocal listening require separate checks.

## Live performance queue, singer onset and Scale Flow

The live-session matrix has independent cell audition, per-cell looping and a section queue with take snapshots. The performer display follows the queue across section jumps. The count-in can run silently. Audio inputs can be armed together and recorded as separate regions. External MIDI destinations have no isolated cell preview.

Formant Singer detects regular voicing before the annotated consonant boundary, allowing the pitched portion of an onset to follow the sung note. Scale Editor draws the original adviser's Scale Flow pitch-class matrix and Connections resolutions for the selected chord and candidate.

Windows x64 verification on `feat/live-midi-takes` covers the core, section queue, transport, track view, piano editing, singer and scale instrument. Run `--live-session-smoke` with `examples/demo-songs/paper-lantern-replies.ostf` for the queue and performer view. Set `OSTF_LIVE_MATRIX_PNG` to capture that screen. The portable build also renders the lead from the packaged project using `--vocal-track-smoke <project.ostfp> <lead.wav>`. For the scale-instrument test, supply the bundled FM Synth and a score. Two players on physical inputs, timing under third-party plug-in load and macOS still require device validation.

Playback supports appending and duplicating sections. Rebuilding or removing an arbitrary sounding track or section during a performance and per-track selection of multiple MIDI input ports in one recording remain open.

## Previous MIDI take implementation

Branch `feat/live-midi-takes`. The arrangement track menu and piano roll and each live MIDI cell expose T1 and alternate takes. Selecting T2 for editing leaves T1 adopted until the user explicitly adopts T2. The live renderer stages auditions and note edits until a section boundary. The button with the filled triangle shows the active audition and the outlined triangle marks a pending audition. The current section's sounding combination can be adopted together. OSTF/OSTFP preserve MIDI take ownership and adopted intervals using a Studio extension. SMF uses the adopted notes.

The cell play/stop button starts a temporary audition or returns to the adopted take. A row launch while playing is queued to the next bar or the current section end, whichever comes first. Row counts start at one. A zero row is skipped. During live playback, section append/duplicate preserves the current cursor and remaining passes. MIDI capture from an armed track can be committed during playback. Print previews select existing credit lines; the plug-in browser filters the local catalogue by name, maker and category.

The Windows x64 portable is `dist/windows-midi-takes/Portable/OSTF Studio.exe`. This package reuses the 36 bundled VST3 plug-ins from the session-edit portable. Both JUCE-free core tests passed. The Windows suite passed 32 of 33 in one run, and the Link transport test passed on its isolated retry. The final transport, matrix, piano editing, notation, language and SMF tests passed together. The portable UI smoke captures `build-visuals/live-midi-takes.png`. It runs on the packaged comprehensive score, including optional lyric-unit timing.

Open items include audio take lanes, resolving sustains across a comp cut, and rearranging or removing source sections/tracks during playback. Dedicated recording still uses the linear/cycle transport. macOS, hardware monitoring and real-device recording remain unverified. [Take workflow and acceptance scenarios](docs/TAKES_AND_LIVE_SESSION.ja.md)

## Live session editing and global scissors

The Windows portable folder for this change is `dist/windows-session-edit/Portable`. Live session has one grid. Its column chooser, M/R buttons and track/section menus sit above a resizable piano roll or mixer. New four-bar sections and section copies go at the end of the arrangement. Track colours are available from the arrangement track icon, Track menu and live column header.

Scissors insert a boundary inside a section, chord, key, scale, tempo or meter interval. An identical meter marker keeps the downbeat. Section splits expand finite visit references across both halves. The track-view smoke clicks each lane in Neon Platforms, exercises append/undo and checks the live divider and mute state.

Print preview offers credit entry for songs without attribution and individual line selection for credited songs. Both print formats use the selection for pagination and output. Paper Lantern Replies has no supplied author names. Its bundled metadata was preserved.

Formant Singer tracks periods from the steady voiced recording, filters upward-transposed cycles before playback and applies pitch gestures from the score. The Windows vocal-track smoke can render an isolated lead with the saved track and output inserts by setting `OSTF_VOCAL_INSERTS=1`. Dry and processed verse renders are in `build-visuals/paper-lantern-session-dry.wav` and `build-visuals/paper-lantern-session-fx.wav`. macOS, hardware printing, live input and listening on the user's playback system remain unverified.

Windows Release verification on `feat/live-sections-track-console` covered all 33 CTest cases. The final suite passed 32 together and the GM plug-in test passed on its individual retry. Link transport also needed a retry on an earlier run. Both core-only tests passed. The selected-credits PDF was rasterised and inspected with only the chosen composer visible. The portable executable and singer module matched the built binaries.

## Live session grid, annotated scores and instrument updates

The Windows x64 build is in `dist/windows-live-session-grid/Portable`. **Live session** (ライブセッション) opens with track settings above the section grid. Select a MIDI cell to edit its source notes below. Neighbouring sections scroll into view and are shaded. A note is editable from its starting section and may extend across the boundary. Audio-track cells show overlapping region names.

The staff view and print preview support song chord symbols and an independently chosen lyric voice. Written lyrics and pronunciation can be shown together. Credit visibility participates in print pagination. The lead-sheet print icon uses C7 and the score-print icon uses beamed notes. A piano-part PDF with English lyrics and Japanese pronunciation is generated at `build-win-plugins/notation-check/piano-chords-and-lyrics.pdf` by the notation test.

The Scale Editor adds a pinned A/B scale comparison, per-track Note Fit weighted by the time each note sounds during the chord, navigation to the next unassigned chord, and safe assignment over a selected range, section or song. The original Max device's Scale Flow and Connections screens still need a full native port. Formant Singer uses one phase-aligned playback path for pitched vowel cycles, including upward transpositions. A solo Mei render is at `build-visuals/mei-single-period-prechorus.wav`.

Windows Release coverage includes section-onset locking and cross-boundary sustains, score annotations on an instrumental part, credit pagination, Scale Editor assignment and undo, Note Fit, and vowel pitch purity. Physical printers, macOS and listening on the user's audio chain still need verification.

## Live section input and stage navigation

Branch `feat/live-sections-track-console`. The microphone icon opens Live session. Under **Section input**, select a section-row and MIDI-track-column cell to edit the shared arrangement piano roll. Chord boundaries, chord fit and scale fit appear inside the cells. Row launch and extra-pass controls operate on the full section independently of the selected track. Stage rows show the first and last bar and section length. Audio tracks can be monitored from Stage. Independent cross-section clip playback and AI performers are outside this implementation.

Windows x64 portable folder: `dist/windows-live-tracks/Portable`. The track-view regression checks the section bar label, changing a different row's repeat count, editing the underlying arrangement, and undo across views. The theory regression checks time-local chord fits. Windows screenshots can be captured with `OSTF_LIVE_MATRIX_PNG` and `OSTF_LIVE_SECTIONS_PNG`. macOS and live hardware are unverified for this update.

## Live track selection

On `feat/live-sections-track-console`, the live piano roll has direct track buttons and a per-song Favourites filter. Use the star beside each track to edit the set. The header identifies the piano-roll target even when it is filtered out. Narrow windows wrap the track list and allow vertical scrolling. The ordinary arrangement retains its track picker.

Windows x64 portable build: `dist/windows-live-tracks/Portable/OSTF Studio.exe`. The track-view smoke test exercises direct selection, empty and multi-track favourites, document isolation, restored settings, narrow-window scrolling and wide-window wrapping. macOS and physical-controller operation have not been tested for this change.

## Live sections, track colours and print layout

Branch `feat/live-sections-track-console`. Windows x64 portable build: `dist/windows-live-sections/Portable/OSTF Studio.exe`. The folder includes 36 VST3 bundles and their licences.

- View → Live session opens an editable section piano roll and a launch list. A repeat count of zero advances at the end of the current pass. Counts can be changed during playback. The local transport exposes bounded upcoming visits by section ID and source ticks. A live note edit takes effect at a section boundary. Guitar input monitoring is opt-in via the track arm, with input gain and track FX. Network performance negotiation and physical-AI players remain future work.
- An arrangement or mixer track menu edits the OSTF presentation colour for that track. Input gain, meters and MIDI activity share the track routing. The instrument and FX strip controls display the current instrument and insert count.
- The Scale Editor projects the Max adviser into three native panes, with chord selection, ranked candidates, inspector, map selection, Pin A, audition and whole-song auto-assignment with undo/redo. `build-visuals/scale-editor-live.png` is a captured editor.
- File → Print and two printer toolbar buttons open separate lead-sheet and part-score previews. The first page reserves room for subtitle, credits and description. Subsequent pages use a compact title. Windows uses PrintDlg/GDI and macOS uses PDFKit/NSPrintOperation. A 15-credit fixture rendered three pages, with the first 20 measures on page one.
- Singer retains consonant attacks and uses the analysed voiced region for pitch-synchronous vowel playback. A 12.33 s isolated Mei render is available in `build-visuals/mei-live-section-prechorus.wav` (mono, 48 kHz, peak −6.21 dBFS).

Windows Release regression coverage includes section navigation, instrument monitoring, repeat changes across subdivided buffers, colour round-trip, print pagination and sung pitch. The independent MSVC core ran 2/2 tests. Physical inputs, printer drivers, macOS compilation and listening quality on the user’s equipment need validation.

## Mixer recording, output routing and MIDI capture

Branch `feat/plugin-names-keys-player`. The playable Windows x64 package is `dist/windows-mixer-capture/Portable`.

- The mixer shares the track header MIDI and audio input selectors and audio recording gain. Arming or recording from the mixer keeps it open. Armed MIDI tracks retain up to 4,096 note events across a 120-second performance window. Capture inserts a score clip with pitch, duration and velocity and can be undone. Stopped performances start at the edit cursor. Playing performances use transport ticks.
- Master and Cue can select active output pairs and open device settings. Their destinations are stored locally per device. Browser instruments and inserts can be dropped onto compatible mixer strips, including effect drops on the master, buses and returns.
- The track and global chord and scale fit indicators combine a numeric percentage with a thin colour-coded line. The snapshot is `build-visuals/mixer-capture-fit.png`.
- Of the 36 bundled VST3 classes, 34 have generic names. OSTF Scale Editor and OSTF Formant Singer retain their prefix. Compatible dynamics processors accept a detector source through the FX key menu. Scale Editor uses its genre selector for candidate ranking and audition. Lead sheet and score exports use the preview paper size and orientation.
- Formant Singer splices successive recorded sounds using a continuous waveform and keeps ordinary voice levels linear. The isolated English passage is `build-visuals/mei-mixer-capture-prechorus.wav` (48 kHz, 12.33 s). Perceived naturalness needs listening validation.

The independent core suite passed 2/2. The final Windows Release suite passed 32/33 on its main run. The intermittent Link transport check passed on the CTest rerun and four direct runs. The portable app passed demo startup, stock effects and the vocal-track smoke, which includes filtered retrospective MIDI capture, undo and a browser-to-master EQ drop. Physical input devices, headphones on multiple outputs and other DAWs have not been validated in this build.

## Print preview, scale ranges, singer and sidechain unmasking

Branch `feat/lead-print-scale-unmask`. The Windows x64 portable is in `dist/windows-print-scale-unmask/Portable`. It includes the Studio application and the new OSTF Unmask VST3.

- The master mute sits below the master fader. The scope column combines the phase display with stereo waveform traces from the post-fader sample history.
- Paper Lantern Replies stores English in its written lyric phrases and their note units. The 135 English note units have separate katakana pronunciations. The recorded singer now resamples neighbouring recorded cycles at a common glottal phase. The backing channel's chorus insert was removed. `build-visuals/mei-phase-aligned-prechorus.wav` is the isolated pre-chorus render.
- The Scale Editor song map supports contiguous chord selection, exact repeated progressions, chord-targeted scale assignment and a one-step undo. The existing nested instrument, A/B playback, save and Studio drop paths remain in place.
- Lead sheet and score PDF export open an A4 paper preview. Both output paths draw the same score pages, honour millimetre margins and start new pages at the requested bars. The lead sheet exposes its chord, scale, lyric and layout controls in the preview. `build-win-plugins/notation-check/lead-with-breaks.pdf` uses 20 mm margins and starts new pages at bars 5 and 9.
- OSTF Unmask uses a mono or stereo key bus and five frequency bands. Studio's FX chain key selector taps the source before its FX, fader and mute. The supported routing round-trips in the production session. Existing projects without a key bypass the extra source-buffer copy.

The final Windows Release suite passed 33/33 and the independent core suite passed 2/2. The portable executable opened the packaged demo and passed its stock-effect routing smoke. The initial full run reproduced the pre-existing intermittent Link stop failure. Five direct runs and the final full suite passed. Commercial hosts, macOS and hardware listening need separate validation. The current native Scale Editor and Player views cover part of the supplied Max devices.

## Scale instrument, vocal and track console

Branch `feat/scale-instrument-console`. The Scale Editor is a new VST3 instrument class (`Ose1`). It uses the supplied Max device's candidate, flow, genre/lens and contextual A/B audition engines. Load a VST3 instrument inside the editor or use the built-in reference tone. Studio supplies its score in the instrument slot and supports preview in its stopped-transport monitor path. External hosts use Open OSTF. Chord assignment, whole-score export and digest-checked drag return use the existing 5.0 path. The Max pattern/range tools and complete original workspace remain future work.

Paper Lantern Replies stores katakana in the printed English phrases, note text and per-note pronunciations. The standalone and packaged scores are identical. All 42 phrases and 204 lyric units have been checked. The Japanese bank's missing-consonant path now uses recorded voicing and an unvoiced onset. Voiced transitions are shortened. The isolated English pre-chorus render is `build-visuals/mei-prechorus-single-voice.wav`.

Transport fields, the prompt panel, current lyric panels and the master's digital displays use a shared black LCD surface. Track headers reserve eight send controls and disable unmapped returns. Width and interaction coverage is in the vocal-track smoke. Set `OSTF_TRACK_HEADER_PREVIEWS` to an existing output directory for narrow and wide audio-track screenshots. Windows nested FM rendering, state restoration, MIDI and A/B playback have been exercised with `ostf_scale_instrument_tests`. Commercial DAWs, macOS and hardware listening remain unverified.

The Windows Portable build is `dist/windows-scale-instrument/Portable`. Its packaged vocal-track and stock-plugin smoke tests passed, as did both independent core tests. The final full Windows suite passed 32 of 33 tests. The unrelated Link transport test intermittently reports that playback is still active immediately after stop (exit 2, one failure in ten direct runs).

## Scale Editor, sung English readings and send slots

Branch `feat/scale-editor-and-vocal-reading`. Scale Editor opens a Studio chord snapshot or an OSTF file in another VST3 host. Assignments are chord-targeted timed scales. Dragging back checks the originating score and uses Studio's timeline undo history. The native editor includes the 24 scale collections from the Max device. Run `ostf_scale_editor_tests`, the stock VST3 smoke and the vocal track smoke for file, host and drop coverage. Paper Lantern Replies has separate printed English and katakana readings throughout the lead and backing parts. The bilingual-mei render now starts at the first Pre-Chorus. Eight mixer sends are displayed with inactive slots dimmed. Expanded narrow headers wrap active sends across two rows.

Windows Release passed all 32 CTest cases and the independent core build passed both tests. The portable executable in `dist/windows-scale-editor/Portable` passed `--vocal-track-smoke` with the bundled Paper Lantern project, including stale-return rejection and undo. The 135 English lyric units have katakana readings in both the standalone and packaged score. `build-visuals/mei-prechorus-katakana.wav` is a 12.33-second render of the opening English pre-chorus. Commercial DAW operation, macOS and perceived vocal naturalness still need independent verification.

## Song loading, LCD panels and vocal articulation

Branch `feat/song-loading-and-vocal-display` adds asynchronous song opening and a filename overlay, revises the mixer and track send layouts, and gives the prompt guide and lyric captions a common LCD face. The bridge of Paper Lantern Replies uses explicit kana readings. The singer adapts recorded consonants to the following vowel, carries long vowels and shortens closure and nasal timing. Pass `bridge-mei` as the last argument of `ostf_singing_tests` to render the opening of the bridge.

The Windows portable contains the same Paper Lantern Replies project as the demo gallery source. Its vocal smoke check covers the loading overlay, error recovery with the previous song intact, the LCD lyric panel, eight accessible send knobs at a 487 px header width and independent lead and backing playback. Two 12.33-second Bridge renders compare the same Mei voice with explicit katakana or dictionary input. Listening quality and macOS rendering still need listening and device checks.

## Cue switches, mixer peak hold and bilingual singers

Branch `feat/consistent-singer-console` aligns the track and mixer Cue switches with the other transport switches. The master has independent channel peak holds beside its fader. The mixer source strips and track headers use staggered send controls around a larger pan. Imported sessions with no voicing mix open muted. The Singer voice selector recalls Mei, KAL16 or a local voice folder for either lyric language. `ostf_singing_tests` can render the Japanese-to-English transition of Paper Lantern Replies with `bilingual-mei` or `bilingual-kal16` as its final argument.

The Windows Release suite passed all 31 tests and the standalone core build passed both tests. The staged Windows executable and singer VST3 match the build outputs. The portable also passed `--vocal-track-smoke` with Paper Lantern Replies. The bilingual samples cover the same 12.33-second excerpt for each singer. These checks cover rendering and saved state, with listening quality and physical headphone output still requiring listening on a device.

## Chord lyric headers and mixer controls

The header beside each vocal part’s lyric lanes follows its written chord cell. The mixer has a fixed instrument and split FX control row. The master VUs, phase scope and measurement panel share one view. Per-return send gains remain available in the mixer and track headers. Singer pitch marks use waveform similarity, with transitions timed by incoming phoneme and English vowel stress.

Windows Release passed 31/31 tests and the separate core build passed 2/2. The packaged executable in `dist/windows-lyric-console/Portable` also passed the hosted lead/backing vocal check. `build-visuals/lyric-console-header.png` shows the demo at the vocal entrance. `build-visuals/lyric-console-mixer.png` uses deterministic meter inputs.

The same 12.33-second Paper Lantern Replies passage is rendered at 48 kHz in `build-visuals/mixer-singer-phrasing.wav` (previous) and `build-visuals/lyric-console-singer.wav` (current). The automated render does not rate perceived voice quality. On the Windows workstation, older compiler objects from the timeline and startup-fix debug builds were copied and hash-verified under `E:/OSTF-Studio-build-cache/timeline-objects-for-console-build` and `E:/OSTF-Studio-build-cache/legacy-objects-lyric-console` to make space for the portable.

## Mixer send racks, right-hand master and singer articulation

Branch `feat/master-meter-plugin-strips`. A return owns a named send knob on every source track in both the arrangement and the mixer. Both views update the same channel send. Long rows scroll horizontally in the header and vertically within a two-row mixer send rack. A rotary pan remains accessible beside them. Each output kind allows one through eight members, including restored legacy mixes. Delete and duplicate commands use the same limits.

The stereo mixer measures track, individual send, bus, return and Cue signals independently. The fixed right master shows twin VUs and a phase scope, with optional loudness/true-peak, balance, correlation, history and spectrum displays. Mixer instrument and insert buttons open their existing host editors. The singer advances through the recorded Japanese vowel over the syllable duration, connects pitch across syllables and gives English consonants different articulation lengths. The A/B passage is in `build-visuals/console-singer-after.wav` and `build-visuals/mixer-singer-phrasing.wav`.

Windows Release passed 31/31 tests, the core-only build passed 2/2 and the packaged host passed the lead/backing singer playback check. The verified portable is in `dist/windows-master-section/Portable` with 34 VST3 bundles. The layout snapshot in `build-visuals/master-section-mixer.png` uses deterministic meters. Hardware listening and macOS validation remain open. To free packaging space the Release host object files were hash-verified and archived under `E:/OSTF-Studio-build-cache/master-section-objects-3ed4d2d62ba54b769fb3638cfa01643f`. CMake regenerates them on rebuild.

## Console VUs, drum loop range and singer phrasing

Branch `feat/console-meters-drum-loop-singer`. Source channels have needle VUs. The master at the far left has independent left/right VUs and a phase scope, tapped after master gain and before Cue selection. The numbered button beside the step-sequencer Loop switch sets a first bar and length. Paging the step editor preserves an explicit loop. The singer tracks source pitch marks, overlaps neighbouring syllables and fits English vowel transitions and consonants to their allocated duration.

The Windows Release portable in `dist/windows-console-vu/Portable` passed the hosted Paper Lantern Replies lead/backing vocal check, including both master VUs and the scope. Both core tests passed. Of 31 Windows tests, 29 passed on the first run. The track-view test passed on its isolated retry. The Link transport check failed twice in the network-enabled test environment and passed in a separate isolated run. The mixer screenshot uses deterministic test signals. Matching 12.33-second vocal renders are in `build-visuals/console-singer-before.wav` and `console-singer-after.wav`. Hardware listening and macOS were not verified.

## Chorus display lyrics and mixer monitoring

The arrangement and piano roll share the written lyric cells derived from the original phrases and the exact chord boundaries. Paper Lantern Replies has 55 chord cells per voice. Its first backing “Ah” starts on the offbeat of beat two in bar 18. The backing track opens at 100 px. Note timing and the portable score schema are unchanged.

Edit commands are in the toolbar and Edit menu. Settings → Performance controls history capacity and meter refresh rate. Source mixer strips include record arm and VU, with momentary and integrated loudness, true peak and a stereo phase scope on the master. The singer includes the CMU pronunciation dictionary and local English speech sounds, with sustained vocal pitch and short consonants.

Windows Release passed all 31 CTest cases, and the core-only build passed both tests. The verified portable executable in `dist/windows-chorus-lyrics/Portable` opens Paper Lantern Replies with the lead and backing controls visible and renders both independent singers. Listening quality and macOS operation were not assessed in this run.

## Plug-in catalogue and global chord and scale fit

Branch `feat/plugin-catalog-global-fit` retires the fixed-phrase OSTF Arranger from the host, CMake targets and Windows/macOS package definitions. The Windows scan cache contained stock components from the shared VST3 directory. Portable startup also registered the same classes beside the executable. The browser and track menus now select a single usable copy for each class, preferring the portable bundle. Previously scanned Arranger entries are hidden.

The corresponding View switches show a percentage at the right of each global chord or scale. Each pitched note contributes its duration inside that interval. A scale with explicit targets counts matching tracks, sections, chords, clips or notes. The generated chord voicing does not duplicate the ensemble's harmonic evidence. Empty intervals display a dash. The model test covers a sustained note across two chords, unequal part durations, independent scale targets, the song scale and disabled clips.

The Windows Release suite passed all 31 tests, with two additional checks in the core-only build. The executable in `dist/windows-global-fit/Portable` passed the actual catalogue check for 34 bundled classes and the chord/scale drawing test. Large unchanged plug-in resources use NTFS hard links to conserve disk space. macOS and installer upgrades were not exercised locally.

## Chord review, edit history and Japanese singing

Branch `feat/review-performance-history`. The piano roll opens chord review when a pitch or timing edit or a material drop creates pending decisions. The lane collapses after the final decision. The whole ensemble supplies the candidate ranking, while each candidate displays its chord-tone coverage for the selected part, weighted by sounding duration in that interval. Untouched intervals have no decision controls.

The footer offers Undo, Redo and a menu of recorded score and clip edits. Keeping a chord is also a history step and undoing it reopens the review. CPU and RAM show system usage at one-second intervals. The tooltip includes used and total physical memory in GiB.

The Japanese singer preserves recorded consonant timing across pitches, crossfades neighbouring articulations and adds subtle motion to sustained vowels. The singing test checks the source-rate onset and the pitch of a transposed sustain. The portable host rendered the first verse of Paper Lantern Replies as a 12.308-second stereo WAV at 48 kHz. The waveform differs from the previous Mei render. Physical listening and macOS are unverified.

The final Windows Release run passed all 31 CTest cases. The separate core build passed both tests with the local LLVM runtime on PATH. An earlier full run observed the known intermittent Link transport failure, which also passed in isolation. Track-view tests cover duration-weighted candidate percentages on separate tracks, a silent track, the hidden lane, restoring a pending decision from history and the small-window footer. The unpacked host also passed the packaged OSTFP vocal check. The portable folder, verified ZIP (552 files including 35 plug-in bundles) and vocal WAV are under `dist/windows-review-history`.

## Piano roll restoration and vocal track order

Branch `fix/vocal-track-groups`. The mixer temporarily occupies the lower pane. Closing it restores the previous track editor and its size, or the full-height arrangement if the editor was closed. Chord Voicing is fixed above the lead. Each vocal part owns a display-lyric lane, a pronunciation lane and its melody row. Backing vocal groups can be reordered by dragging the handle beside their track name or by using the header menu. Their row order is fixed, and arrangement tracks retain their own ordering. These changes use the existing score and session formats.

The packaged Windows x64 host passed `--vocal-track-smoke` with Paper Lantern Replies. The check opens and closes the mixer with the piano roll initially open and initially closed, and verifies its track, bounds, visibility and toolbar state. The demo gallery checks the lead's 32 written phrases and 194 readings and the backing part's ten written phrases and ten readings. The GM plug-in host regression drags two backing vocal groups, checks their bounds, and switches their lyric lanes on and off. macOS has not been exercised for this change.

Windows Release CTest passed 30 of 31 cases, including the GM host, track view and demo gallery. The independent Link transport check intermittently reports that playback is still active immediately after stop. Eight isolated executions returned six passes and two failures at that assertion. The verified Windows executable and portable ZIP are under `dist/windows-vocal-track-groups`.

## Japanese factory voice and lead-sheet lyrics

Branch `fix/vocal-lyrics-and-chorus`. Paper Lantern Replies opens with two independent Formant Singer instances. Its lead enters in bar 5 and its backing vocal enters in bar 18. The demo's Japanese verses have timed written phrases and separate note-level readings. Studio uses the same written phrases in the arrangement, piano roll, lead sheet and ChordPro. The compact vocal header exposes the instrument. Overlaying the other singing parts in the piano roll affects display only.

The VST3 embeds a local syllable bank derived from MMDAgent's Mei voice. Its source notice and the offline generator are under `assets/voices`. The singing regression checks the factory vowel against the samples emitted by the processor. The hosted `--vocal-track-smoke` checks the two instruments, the written phrase and the first simultaneous lead and harmony notes. Pass a third argument to render the lead verse as a WAV file.

Both the packaged and standalone demo passed the portable host check on Windows x64. Rendering the lead verse produced a 12.308-second stereo WAV at 48 kHz. Changing only the second note reading from め to し changed the PCM at that note and left the preceding and subsequent notes sample-identical. At tick 66720, the lead F4 and backing D4 overlap and both independent singer channels register output. The seven demo scores and projects passed the pinned official format checks. All 31 CTest cases passed in the Windows Release build. The verified executable, corresponding portable ZIP and lead-only WAV are in `dist/windows-vocal-parts`. Physical-speaker listening and macOS playback remain unverified.

## Cue monitoring

Branch `fix/cue-monitor-routing`. Track headphone switches feed a stereo Cue bus independently of the number of device outputs. The Cue strip meters the sum after its fader. With four enabled outputs the second pair carries Cue. **Listen on 1-2** auditions the same bus on the primary pair, and a second click restores Master. The strip reports the active destination when the audio device opens or changes.

The Windows `ostf_studio_stock_effects` regression checks the Cue samples and meters with a hosted GM instrument and the audio clip from Paper Lantern Replies. It covers two track sends, two to four device outputs, Cue gain, pan, disabled sends and switching back to Master. `ostf_studio_track_view` checks the mixer control and destination labels. Physical headphone routing and macOS playback still require device testing.

The Windows Release suite passed 30 of 31 tests on the first run. The Link timing test passed on a separate rerun. The executable in `dist/windows-cue-monitor/Portable` passed both Cue regressions with its bundled plug-ins and matches the executable in the portable ZIP by SHA-256.

## Vocal timeline and track playback

`feature/vocal-piano-roll` adds written and pronounced lyric lanes, per-note delivery editing and a voicebank portrait. The first verse of Paper Lantern Replies enters in bar 5. Its lead and backing tracks use separate Formant Singer instances. The Windows app's `--vocal-track-smoke INPUT [OUTPUT.wav]` opens the score through Studio, checks both singers and the piano-roll lanes, edits and undoes a delivery parameter, and renders the lead on its own. Run it from a portable folder containing the bundled VST3s. The preview tests also cover package save and reopen after changing a reading.

## Plug-in editor focus

Branch `fix/plugin-editor-focus`. Track instruments, track/output FX and Splice open in desktop windows associated with the Studio workspace. Their native peers are created on explicit open. The FX chain's Edit action exits its modal callout before showing the editor. Audio-device setup and Mackie port discovery can run with their settings windows off the desktop.

The `ostf_studio_plugin_focus` regression opens the real OSTF Harmonizer from the master FX chain. It checks the editor following an idle period and during off-device transport playback, then activates the arrangement and closes and reopens the effect. On Windows it also checks the OS owner, keyboard focus and window stacking order.

The Windows x64 desktop regression passed three times in succession, including 16 seconds without input in each run. The final Release suite passed all 31 tests. The executable and Harmonizer in `dist/windows-plugin-focus/Portable` also passed the focus regression together. macOS window behavior has not been exercised locally.

## Japanese Formant Singer and local voices

Branch `feature/japanese-formant-singer`. In the demo gallery, select **Paper Lantern Replies** and play bar 5. The two verses use Japanese morae aligned to melody notes. The singer reads kana or the optional OSTF 5.0 lyric pronunciation field and supports note-targeted scoop and vibrato. Studio also sends pitch bend and expression to the instrument. In other hosts the VST3 file player follows the selected melodic part.

**Load voice folder...** accepts kana- or romaji-named WAV recordings and Japanese UTAU CV folders with UTF-8 or CP932 `oto.ini`. Choose one pitch folder. It estimates the recorded pitch and sustain loop at load time. The folder path is saved in plugin state. A missing folder uses the built-in voice. Multi-pitch mapping, VCV and automatic kanji readings remain open.

The Windows singing test renders the authored score, checks imported sample playback against known waveforms and verifies pitch, note length, pronunciation, expressive articulation and state recall. For a listening excerpt, pass the full path to the demo score and a new WAV path to `ostf_singing_tests.exe`. An optional third argument selects a voice folder. A four-bar excerpt rendered with both the built-in voice and 125 imported morae from Kasane Teto's free 2008 Lite CV library. Those third-party recordings remain local to validation. [Original voicebank](https://kasaneteto.jp/utau/)

The final Windows Release suite passed all 30 tests in one run. In earlier runs the piano-roll editing and Link timing checks each failed once and subsequently passed. All seven demo projects passed the pinned OSTF 5.0 schema, manifest and production validation. The extracted app and singer under `dist/windows-japanese-singer/Portable` matched the build binaries by SHA-256 and passed the hosted instruments test. The built-in voice excerpt is next to the Portable folder. macOS, third-party DAWs and listening on physical audio hardware remain unverified.

## Track header and mixer controls

Branch `feature/track-header-button-order` places Record Arm immediately before headphone Cue in all three arrangement row layouts. The mixer has adjacent **+ Bus** and **+ Return** buttons. The track-view regression checks hit targets at all three heights, adds buses from the mixer, routes a track to each new bus and checks the eight-bus limit independently of returns.

The Windows Release suite passed all 30 tests. macOS has not been tested for this change.

## Two-voice harmonizer

On `feature/harmonizer-effect`, insert **OSTF Harmonizer** in a track's FX chain. The two fixed chromatic intervals each span −12 to +12 semitones. The default adds a perfect fifth and an octave above the input. A/B blend sets the relative voice levels and Wet sets their combined level against the time-aligned original. Both mono and stereo layouts report the pitch shifter's latency to the host.

The Windows Release `ostf_studio_stock_effects` test loads the actual VST3, opens its editor, recalls its four parameters, and measures the original, upper fifth and lower octave against neighbouring pitches. It also checks stereo channel isolation and the dry impulse position at the reported latency after switching to mono at a different sample rate. It passed three consecutive runs and the full Windows suite passed 30/30. The extracted application under `dist/windows-harmonizer/Portable` passed the hosted FX test using the shipped bundles. macOS and listening through physical audio hardware remain unverified.

## Two GM instances in Neon Platforms

On `feature/two-gm-demo-routing`, the gallery's first song stores eight MIDI parts on two independent GM devices. Open the guitar and bass instrument buttons at bar 17 to compare their editors. Guitar (#1) takes channels 1, 2, 5, 7 and 8. Bass (#3) takes channels 3, 6 and 10. Both the standalone score and the packaged project carry the routes. The Sharing dropdown starts with the relevant detach actions and preserves musical tracks.

Windows Release tests rendered the chorus through the transport into two GM processors and inspected both editors' 16 meter columns. The hosted VST3 test checked independent program states, audio on both stereo returns, editor ownership and isolated detach. The first full run passed 29 of 30 tests. The unrelated Link transport test then passed three consecutive isolated runs. Both core tests and the demo schema verifier passed. Hardware listening and macOS remain unverified.

## Per-chord decisions and reading views

Branch `feature/per-chord-actions-reading-views`. Each pending chord has its own three-action menu anchored to its interval. The left gutter contains individual batch buttons for Confirm all, Keep all and Cancel all. The lead sheet, score and mixer can be opened while edits await review. Returning to the piano roll restores the same pending decisions. Toolbar icons use the standard hover tooltip.

Windows x64 Release passed the transport, track-view, notation, piano-edit, theory-guide, open-project and open-score tests in one run. Both JUCE-free core tests passed. The track-view regression exercises a decision for a second chord, all three batch controls, and switching views with unresolved notes. It also checks button and grid geometry at the minimum 680 × 550 window size. At that size the compact layout reserves a two-row review lane, combines timeline navigation on one row when it fits, and returns space from the performance lane to the notes when the lane is too short to edit. The transport screenshot verified the compact layout and visible playhead. macOS and manual interaction remain unverified.

## Shared instrument windows and arrangement handles

Branch `feature/shared-part-monitor-track-drag`. Each shared instrument button opens the owner's native editor. Its adjacent arrow opens the routing menu. Selecting the current plug-in again on a routed part reuses the owner. Replacing the instrument from a member requires confirmation and preserves the member routes. In the arrangement, a dotted handle supports dragging a row above or below another row in its group. The lead is first among global note rows, and only backing vocals can reorder within that group. Source track IDs and MIDI destinations stay attached to the original tracks.

Windows x64 Release passed the hosted GM, native channel-meter, track view, OSTFP, open-score and open-project checks, plus both JUCE-free core tests. The GM regression compares simultaneous piano and bass playback through the real VST3 against the sum of their isolated waveforms. It also opens one window from multiple member buttons and repeats the instrument assignment. The track test drags across multiple rows and attempts drops onto protected rows. A separate transport smoke run failed its piano playhead screenshot check (exit 14) on both this build and the preceding portable build. macOS, physical audio hardware and third-party instruments have not been tested for this change.

## Chord decisions and per-interval clip fit

Branch `feature/persistent-chord-review-lane`. The pitched piano roll keeps its chord review lane visible. Only intervals touched by a note edit require a decision. The gold **Decide chords** menu applies Confirm, Cancel or Keep to the selected interval or all pending intervals. Cancel restores the affected notes with their original IDs and attributes, including notes spanning or moving between intervals. Keep preserves the edited notes and the destination harmony. Undoing a cancellation restores the pending review.

Arrangement chord and scale fit are indexed by clip and score chord. The drawing test compares the four visible chord intervals in the Neon Platforms electric piano clip against a render with both fit indicators hidden. The track-view test exercises the actual decision menu, independent edits and a batch containing a moved note, a deletion and a duplicate. The score format remains OSTF 5.0.

Windows x64 Release compiled locally. Track view, piano edits, theory guide and both JUCE-free core tests passed. The development portable ZIP in `dist/windows-chord-review-lane/` contains the tested executable. macOS and physical-device operation were not exercised for this change.

## Whole-score chord analysis

Branch `feature/whole-score-chord-analysis`. Chord review after piano edits and material drops ranks each interval using all pitched score tracks. The track that initiated an edit determines which intervals need a decision. Clip fit percentages continue to describe each individual clip. The track-view regression uses a sustained C melody over bass and keys changing from C major to F major, including disabled events and generated voicing as exclusion cases.

Local Windows x64 Release compiled. The track-view, piano-edit and theory-guide tests all passed. macOS and real-device interaction were not tested in this change.

## Mixing, shared instruments and vocal playback

Branch `feature/stock-rigs-vocal-shared-arrangement`. The effects catalog contains independent VST3 identities for the mixing processors and guitar/bass rigs. `OSTF Formant Singer` renders aligned lyric units locally using formant synthesis. The Studio transport delivers articulation with the pitched track timeline and restores it on seek. The file player stores its OSTF source and selected part in plugin state and follows host PPQ. Its initial dictionary covers five vowels, limited consonants and kana. File playback takes one melodic line per part. Expressive vocal curves, native SVP conversion and third-party DAW/device validation remain open.

The Neon Platforms demo stores a guitar-owned GM instance and routes its piano part there on channel 2. Arrange-order changes use stable source track IDs in Studio session data. Track reordering does not renumber mixer channels.

The chord review is now aligned with the piano-roll time axis. The first note edit opens each score chord for review, with untouched chords set to Keep. Individual confirmation leaves other intervals pending. The former per-track fit rows are replaced by per-clip chord and scale readouts.

Windows x64 Release and all 34 VST3 bundles built locally. The final CTest suite passed 29 of 30 in a single run. The notation test timed out in that run and passed on its own in 26 seconds. Both JUCE-free core tests passed. The demo verifier checked the updated projects against the supplied OSTF 5.0 schemas. Regression coverage includes cross-boundary note ranking and review-cell widths, track switching and height, shared instruments and hosted singer vowel changes. macOS, listening on physical hardware and third-party DAW playback were not verified.

## Timeline tools and chord review

Branch `feature/timeline-tools-chord-review`. The scissors and join icons dispatch arrangement clip commands and global boundary edits. The global-lane context menu persists which side supplies a joined value. The chord review strip shows affected intervals after pitched-note edits and OSTF or OSTFP drops. Users can apply a ranked candidate, retain the destination chord, or use an imported chord with its voicing. The source and destination tempo maps determine the imported ranges. Resolve pending decisions before switching tracks. Note edits and score-changing decisions carry review snapshots in local undo history.

Regression coverage is in `checkSamplePlacement` and the piano-edit smoke test. It exercises audio tool clicks, global splits and both join policies, ranked triads, partial chord replacement, note-edit undo/redo, both score container forms and the track-switch gate. The format remains OSTF 5.0. Engraving performance-plan repeats and comparing the playing technique of two sections remain future work.

Windows x64 Release built locally. All 29 Windows CTest cases passed across the delivery run and a targeted rerun. The Link test failed once in the full run and passed three consecutive isolated runs. The separate JUCE-free build passed both core tests. macOS, physical controllers and real-device audio were not exercised in this change.

## Media library and shared GM instruments

Branch `feature/media-browser-gm-racks`. The folder tab accepts local audio, MIDI and OSTF or OSTFP material. A score or SMF drop lets the user choose a source track and uses the import placement and undo path. Program changes, CC 0–119, pitch bend, poly pressure and channel pressure are carried with the selected part.

The track instrument menu identifies each host by track number and name. It can connect existing tracks, disconnect individual or all parts, and separately review empty, unassigned parts with generated names. The GM VST3 meters the audio of all 16 SoundFont parts. Its editor and the four stock synths emit program edit gestures. Studio asks which score event to write and keeps the existing bank selects. Use the rebuilt GM VST3 with the rebuilt application.

The two-instance routing test in `checkGallery` saves and reads back both supported project forms. The GM editor test exercises two independent level meters and an editor-initiated program change. The track-view smoke test drops MIDI, OSTF and OSTFP. The hosted GM smoke test exercises part creation, routing and reuse. No new OSTF schema version was introduced. Windows x64 Release passed all 29 CTest cases, including the real hosted GM VST3, and the separate JUCE-free core passed both tests. macOS and third-party hardware or plug-in preset workflows were not exercised.

## Arrangement clip editing

Branch `feature/arrangement-clip-editing`. MIDI and audio clip editing lives in `ArrangementClipEdits.cpp`, with regression cases in the track-view, transport and OSTFP tests. Each track can hold multiple audio regions. The OSTFP production layer binds them to shared audio sources, and the existing Studio timing extension stores the source phase of a split region. Existing OSTF 5 scores can be loaded without migration. Test references include both parts of a split warped loop and copying or moving an imported MIDI clip. Windows x64 Release passed all 29 tests including reruns. Startup reached its timeout and the waveform check missed its asynchronous thumbnail during the full run. Both passed on the isolated rerun. The JUCE-free core passed 2/2. The locally packaged portable executable passed the track-view and transport checks and matched the compiled executable. The Setup and Portable packages were built. Real-device playback and macOS were not validated in this change.

## Sample placement, stem separation and shared-part feedback

Branch `feature/sample-placement-stem-separator`. Windows x64 Release passed all 29 CTest cases. The separate JUCE-free core build passed 2/2. The Audio files button next to Plug-ins opens the right-hand folder browser. Drop a sample to place it at the pointer, then drag the clip body to move it. Dropping over an occupied audio track opens a replacement menu. The current model has one audio clip per track.

The bundled **OSTF Stem Separator** VST3 accepts a file or records its audio insert input. It reuses Studio's local separation and transcription and writes WAV stems, detected MIDI parts and a named chord MIDI track to the user's Music folder under `OSTF Studio/Stems`. MIDI uses the importer's provisional 120 BPM grid. The named chord markers can be dropped on Studio's chord lane. Test file and capture paths with `ostf_stem_separator_tests` and host loading with `ostf_studio_stock_effects`. Real-device monitoring, macOS and file dragging in a third-party host require separate verification.

The GM editor shows the edited part and currently sounding channels separately. Its periodic display refresh no longer takes the synthesizer lock. Stop sharing from a child track's instrument menu or choose a child by name on the owner. The Windows tests `ostf_gm_channel_activity_tests`, `ostf_studio_gm_plugin` and `ostf_studio_track_view` cover sustained multi-channel activity, rendering each of the seven shared GM demo parts, unlinking one sibling and moving samples.

## Shared multitimbral instrument tracks

Branch `feature/shared-instrument-parts`. Open a loaded instrument's button and choose **Add MIDI track sharing this instrument**. The same command on a child creates a sibling. Studio finds a free channel on that instance. A shared GM part on channel 10 uses the drum editor. To route an existing track, choose **Instrument destination and channel**. Occupied channels show their track names.

The **Blue Hour Waltz (Shared GM)** gallery entry routes seven parts into one GM instrument on the piano track. The package stores the instrument assignment, routes and MIDI patch events. Its stereo return goes to the piano strip. Reproduce the Windows checks with the Release CTest cases `ostf_studio_gm_plugin`, `ostf_studio_demo_gallery`, `ostf_studio_transport` and `ostf_studio_track_view`. The GM case reads back all seven part programs from the hosted VST3 after a seek and exercises track creation from the owner and a child. Independent audio returns and arbitrary third-party plug-in state recall are outside this implementation.

Windows x64 Release passed 27/27 CTest cases, and the core-only build passed 2/2. All eight demo packages passed the pinned OSTF 5.0 package and schema checks. The GM playback check renders to memory. macOS execution and listening through a physical audio interface remain unverified.

## Local samples, performance entry and factory instruments

Branch `feature/instruments-browser-midi-entry`. The information icon opens metadata, the note-and-arrows menu offers score and audition transforms, and divider lines group the toolbar commands. In the right browser choose **Audio files**, select a folder and drag a file to an audio track. WAV stays linked during editing. AIFF, FLAC and MP3 are decoded to 24-bit WAV for the project. The current one-region-per-audio-track rule prompts before replacement. In a performance lane, **Enter value…** accepts an exact tick and value. Velocity applies to the selected notes. Pitch bend uses −8192 to 8191, and mixer pan uses −100 to 100 percent.

First Light Vector uses four locally synthesized VST3 instruments with four presets each. The embedded demo and standalone package switch all four parts to PC 2 at bar 49. The catalog in `src/plugins/instruments` drives wrapper metadata and factory registration. Release packages include the four wrappers alongside the existing twelve.

Windows x64 Release compiled. The hosted instrument test distinguished all sixteen program renders, verified preset-state recall, matched the demo's class IDs and rendered all four tracks after a seek to bar 49. The toolbar, piano and browser tests passed, including internal WAV placement and AIFF-to-WAV sample fidelity. All seven gallery packages passed the pinned official schema/package checks. Core-only CTest passed 2/2. The full Windows suite passed 26/27. The existing Link transport test intermittently reported playing after an immediate start/stop (4 failures in 12 standalone runs). macOS execution and listening on physical outputs are unverified.

## PDF recognition, shared instruments and the warp demo

The Windows import panel finds the Audiveris per-user installation under LocalAppData/Programs. When the executable is missing it offers the official installation instructions and retries the selected PDF after setup. The Windows x64 Release import ran with Audiveris 5.11.0 plus English OCR data. On the eight-bar Lantern Walk sample the 23 pitches, starts and durations matched the source MusicXML. Recognition took the subtitle as title, supplied 120 BPM (source 96), and recognised the last four of eight chords. The unedited result is in `examples/score-interchange/lantern-walk-from-pdf.ostf`.

Logic Pro's [New Track with Next Channel](https://support.apple.com/guide/logicpro/lgcp4369dca8/mac) shares an instrument among tracks. [Cubase's MIDI channel and output controls](https://www.steinberg.help/r/cubase-pro/15.0/en/cubase_nuendo/topics/recording/recording_setting_the_midi_channel_and_output_t.html) select the receiving part. Studio's instrument destination menu now pairs a loaded track instrument with a channel. An in-process playback test sends two tracks and a channel-explicit patch to a single instrument on different channels. The GM VST3 test plays separate kits on channels 10 and 11, then switches channel 10 to piano and selects an electric-piano variation. GM2 sound-set and controller/effect coverage is incomplete. The official logo is absent.

First Light Vector repeats the warped Transition Sweep three times from bar 8 beat 3. The standalone score, manifest and production document passed the official release schemas. The packed member hashes matched. The gallery regression reads the warped source frame positions in each cycle and after saving both formats. No OSTF version increase was needed for the Studio extension.

The compressor suggests a threshold from local peak measurements. Windows core tests passed 2/2. All 26 Windows Release tests passed, and the optional PDF fixture also passed in a fresh output directory. macOS and hands-on third-party multitimbral instrument playback were not tested on this change.

## Console controls and colour themes

Branch `feature/console-controls-themes` updates the mixer, GM Sound Module and the nine stock effects with numeric parameters. Settings → Colour theme selects one of seven finishes. Workspace finish keys live in the existing local view preferences. Each effect editor binds to the same three parameter IDs used by existing sessions and other VST3 hosts.

`ostf_console_editor_tests` checks both directions of parameter updates, fader/knob layout, editable values and default resets for all nine effects. Give the test executable a PNG path to capture the Chorus panel. Setting `OSTF_CONSOLE_MIXER_PNG` to an absolute output path when running `ostf_studio_theory_guide` captures four full-size mixer strips from the demo.

Windows x64 Release built locally. Both core-only tests and all 26 Release tests passed. The GUI suite exercised the seven theme menu entries, musical colour legend, GM VST3 and effect parameters. The first full run had a Link timing failure and transport timeout. Both passed on isolated rerun and on the final full run. Mixer and Chorus snapshots were inspected. macOS build and hands-on control-surface testing are pending for this change.

## Splice Sounds window, Mackie Control, Link and prompt navigation

The horizontal divider adjusts the mixer height independently of the piano-roll height. The arrangement bar heading uses the global lane header background.
The File menu exports partwise MusicXML and ChordPro. The import window accepts MusicXML and compressed MXL. The matching eight-bar PDF and MusicXML example is in `examples/score-interchange`. The optional `OSTF_PDF_IMPORT_FIXTURE` environment variable enables a local Audiveris integration check in the notation smoke test. On Windows, Audiveris 5.11.0 with the legacy English OCR data reproduced all 23 note pitches, onsets and durations. It recognised the last four chord symbols and used 120 BPM instead of the printed 96. Direct MusicXML import retained all eight chords and 96 BPM.

External connections → Open Splice Sounds opens the scanned VST3 in an independent window. The optional Windows integration check `OSTF Studio.exe --splice-window-smoke` exercises menu launch, native window ownership, close/reopen and browser layout stability. Exit 77 indicates that the plugin is unavailable. The packaged x64 preview passed with the installed Splice Sounds VST3 on Windows. A WAV file drop is covered by the track-view test. A drag initiated inside the vendor editor and macOS behavior have not been exercised.

Mackie Control input and optional feedback output replace the SMK preset editor and fixed mixer shortcuts. The Link follower uses the remote start timestamp and catches up when the local audio engine starts late. Two SDK peers exchanged tempo, beat phase, play and stop on Windows. Live 12 did not advertise a peer during a passive check. Physical MCU controls still need verification. Each Studio mode has three local prompt examples with 15-second rotation and manual previous/next navigation.

## Mixer shortcuts and clip loops

SMK-25 II presets select permanent groups of eight tracks. Banks A and B control volume and pan. Mapped controls display channel and CC or note in their tooltip. The editor previews all sixteen banks and the Windows BLE bulk transfer uses its existing slot backup and read-back path. The recommended mixer mapping is independent of MIDI Learn and plug-in focus.

One-shot audio region extensions retain the source onset and trimmed end. Waveforms indicate loop boundaries and all warp cycles share one marker set. MIDI loops materialise standard notes and MIDI events and save their edit period in the Studio MIDI-loops extension. The score format remains OSTF 5.0. The transport combines click and count-in and can jump to the end of the song.

Windows Release passed all 26 CTest cases, including mixer shortcut addresses, warp repeats, silence, the transport controls and split/loop/undo. The independent core configuration passed all three tests. Bulk hardware writes with this mapping and macOS execution still require device/platform validation.

## Studio mode menu and prompt guide

On `feature/studio-mode-prompt-guide`, the Mode menu changes the stored AI analysis mode and its two examples. The ChatGPT connection, model and refresh controls sit at the right of the toolbar. The read-only guide occupies the space left of the global lane headings and scrolls out of view above the track headers. The examples are local text. Prompt submission and generation are future work.

The Windows track-view smoke test exercises all three menu entries, the displayed examples, the toolbar at narrow widths and the guide boundary when scrolling. All 26 Windows Release tests passed locally. The English and Japanese strings ship with the application. Live account sign-in and macOS were not retested for this layout change.

## Workspace controller targets, Link and clip editing

On `feature/studio-controls-link-clips`, transport and mixer share a control target. The MIDI and waveform panes and each instrument or effect editor have their own assignment button. Port identifiers distinguish separate units, and SMK-25 II preset addresses select per-preset targets. Effect assignments follow insert reordering. MIDI assignments and destinations are saved in local Studio preferences. Track names are editable inline by double-click, F2 or the track menu.

The Windows tests cover inline editing, separate controller inputs and presets, reorder/delete rules for targeted inserts, clip selection, cropped Melodyne WAV replacement, the model catalogue, and MIDI/audio transport. The desktop account catalogue returned GPT-6.1-Sol. Two SDK participants exchanged tempo, phase and start/stop. A separate passive test detected Live 12 Standard at 120 BPM while stopped. Simultaneous operation of two physical controllers and an editing round trip in the Melodyne application still need human-device validation. Installer and portable ZIP for this build are generated in `dist/windows-workspace-control-link`.

## SMK-25 II rig and live MIDI monitoring

Branch `feature/controller-rig-and-midi-monitor` adds Bluetooth discovery on opening the editor, per-preset read/write, verified bulk provisioning of 8 × 2 banks, contextual mixer/plugin knobs and coloured performance/command pads. Edited files can supply both banks of a slot. Armed MIDI tracks monitor through their instrument and FX while stopped. The instrument menu offers an external MIDI destination for monitoring and playback.

Physical Windows BLE validation read all eight presets. With explicit permission, the slot 8 diagnostic changed one pad colour, verified the written image, restored the original and independently re-read all 2,504 bytes. No bulk overwrite was performed. Automatic tests exercise MIDI routing, monitor meters, score position, stopped monitoring with the bundled GM VST3, bank address conflicts and the BLE protocol. Hardware audio returns and macOS are unverified. Windows preview packages are under `dist/windows-controller-rig`.

## Track inputs, cue and program editing

Branch `feature/input-cue-program-editors` adds per-track recording input selection, digital recording gain, stopped-transport input meters, headphone cue controls and distinct mute/solo/arm colours. Use IN or arm the audio track to open its device. The Track menu sets the bank and program at the start or cursor. MIDI tracks also have editable program and bank lanes below the piano roll. MIDI-receiving track inserts share the destination's patch messages. The tempo grid follows both edges of the arrangement ruler.

The global AI selector chooses arrangement, lyric or vocal guidance for import. The connection menu refreshes the official CLI model catalog for the isolated Studio sign-in. Audio devices, a third-party amp simulator and a live ChatGPT account still require interactive verification for this change.

The Windows Release test suite passed 25 cases and the GUI-free core suite passed three. The recording test decodes the captured WAV, checks the chosen channels and gain, and exercises count-in and loop capture. The MIDI probe consumes messages in the instrument and first effect to verify delivery to the next insert. GUI coverage compares the tempo grid edges with the arrangement ruler. The account test uses an isolated CLI fixture. Windows packages for this branch are under `dist/windows-track-workspace`.

## Native SMK-25 II preset editor

Branch `feature/native-mvave-editor` replaces the vendor application launcher with a JUCE preset editor in Settings → M-VAVE. It supports new and imported .mkcII presets, two banks, pad note/program, channel, RGB, absolute knob CCs, local input mapping and crash-recoverable edits. The Studio settings tab also accepts manual note/CC mappings for generic controllers. No vendor executables, preset binaries or libraries are included.

Windows Bluetooth settings transfer uses the SMK-25 II vendor service, independent of its performance MIDI port. A device model query and addressed reads identify the target. Preset writes save the original slot in the user application data backup directory, send changed spans, and compare the full slot before and after the device save command. The manufacturer distributes the Android CubeSuite app and lists SMK-25 II support on its [downloads page](https://www.m-vave.com/download).

On this Windows machine the native transport discovered and identified a physical SMK-25 II and read slot 1 successfully. Repeat with `OSTF Studio.exe --smk25-read-smoke <absolute-path-to-new-report>` and exactly one matching device. The check reads only. Physical writes and macOS execution are unverified. Direct settings transfer currently targets the SMK-25 II on Windows over Bluetooth. File editing and Studio mappings use the cross-platform UI. Other models and USB preset transfer need their own transport validation.

The GUI-free tests cover bank offsets, unsupported controls, byte-preserving edits, MIDI bindings, slot bounds, bad acknowledgements and read-back mismatches. Eight existing user .mkcII exports also round-tripped byte for byte. The GUI regression exercises bank selection and recovery of a changed note. The Windows x64 Release passed all 25 CTest cases and the GUI-free build passed its three tests. Local Windows packaging uses `dist/windows-native-mvave-editor`.

## MIDI input routing

On `feature/midi-input-routing`, open M-VAVE from Settings. The generic profile learns up to 16 notes and eight CC controls. The panel can launch the installed vendor editor. Per-track IN filters by port and channel, a lamp shows matching input, and R arms one destination. Audio rows omit all fit lanes. ChatGPT shows connection state in the global header and supports a locally saved choice of analysis model.

On the local Windows machine, the OS enumerated SMK25II-bt, SMK25II-bt-DAW and MiniFuse 4 MIDI In. The routing regression injects matching and nonmatching MIDI messages and checks the recorded notes. The layout regression enables both fit lanes, measures the spacing between audio tracks, and checks fixed-height fit lanes on pitched tracks under vertical zoom. The Windows x64 Release passed all 24 CTest cases on a sequential run and both GUI-free core checks passed. During packaging two tests timed out and one portable GUI smoke run hung. The two tests then passed individually, and both track view and transport passed in the final extracted portable build. Local installer and ZIP are in `dist/windows-midi-input-routing`. Account consent, physical pad and knob input, vendor preset writes and macOS remain unverified.

## Controller workspace

Branch `feature/controller-workspace` uses a dedicated Studio CLI profile for browser sign-in and puts the connection controls to the left of the global timeline labels. Import placement can extend a score transactionally and write pitched and drum notes into editable clips. The arrangement accepts new parts outside compatible tracks. Melody rows start at 100 px plus independent fit lanes.

On the earlier controller-workspace build, M-VAVE opened from the timeline header. The SMK-25 II profile follows the selected drum kit. Its initial input preset is notes 36–51 on channel 10 and CC16–23 on channel 1. MIDI Learn can adapt it to the physical preset. The SMC-Mixer input profile supports the first eight Mackie faders and pan encoders in each track bank. Account consent, physical control movement, hardware output and macOS require separate verification.

Windows PDF analysis renders each page in a disposable worker. A debugger reproduced an intermittent shutdown exception (0x87a) inside Windows.Data.Pdf and DXGI after the analysis had already succeeded. The worker releases its page, files and COM objects before stopping. The main process consumes one rendered page at a time.

Windows x64 Release passed all 24 CTest cases, both GUI-free core tests passed, and the notation/import smoke passed five consecutive runs after isolating PDF rendering. The OAuth fixture checks separate credentials and a new sign-in URL on each connect. The arrangement test checks the viewport drag source, target hit testing and clip placement. Physical mouse dragging, external account consent, hardware signalling and macOS still need hands-on validation. The local installer and portable build are in `dist/windows-controller-workspace`.

Read this file after `AGENTS.md` when resuming work on another computer. Update it in the same change as significant implementations, fixes, or validation results. Record what changed, what was verified on each platform, and what remains to be done. Keep durable policy in `AGENTS.md` and detailed procedures in the linked documents.

## Current state

- On `feature/media-services`, score import handles recordings past 256 bars. FFT analysis keeps a bounded overlapping buffer across sequential reads. Windows prefers the system MP3 decoder. The import review defaults to local analysis and offers only connected AI providers. The first adapter uses the official Codex CLI for ChatGPT browser sign-in and schema-constrained proposals. Studio stores the local opt-in. No provider credentials enter a score or project.
- Local PDF import requires Audiveris for optical recognition and imports the resulting MXL directly. AI PDF import renders the pages with Windows.Data.Pdf on Windows/MSVC and CoreGraphics on macOS. Other builds use pdftoppm. Audio AI analysis sends detected note/timbre measurements, MIDI sends summaries and PDF sends page images. All routes return editable score data for the same review and placement workflow.
- The waveform editor opens the official Splice Sounds instrument in its own hosted window with an audition output. The Melodyne action opens a per-source WAV copy in the installed standalone editor. Use Replace Audio there, then Apply edited WAV in Studio. This workflow uses file exchange.
- Windows x64 Release `1.0.0-alpha.3+media-services` passed all 23 CTest cases. The two GUI-free core tests passed. Regression coverage includes a note after 513 seconds in WAV and MP3 (with LAME on the test PATH), preservation of MIDI timing and meter, Windows PDF page rendering, rejection of invalid provider responses and disconnected providers. The suite used a test provider. Melodyne started with a test WAV argument. Its onscreen waveform, a live ChatGPT session, the Splice Sounds account library, installed local OMR engines and macOS have not been verified. Windows installer and portable package are in `dist/windows-media-services`.

- On `feature/song-header-tempo-editor`, the top song defaults strip opens complete song information, credits and musical defaults. The native title bar identifies the document and unsaved changes. Select BPM in the timeline to draw tempo changes in the lower editor. Ramps use bounded sequences of standard OSTF 5.0 tempo events. Arrangement zoom applies to the 100 px track body independently of the 16 px chord and scale fit rows.
- Windows x64 Release passed all 23 CTest cases for `1.0.0-alpha.3+tempo-editor`. Both GUI-free core tests passed. Opening the comprehensive fixture through the normal Windows entry point showed its song title and filename in the native window caption. The track view test checks a combined 32 px for both fit rows at 42, 100 and 155 px arrangement heights. It also selects the tempo lane, draws a ramp, undoes the edit and returns to the instrument editor. The transport test checks the ramp after OSTF/OSTFP round trips and in SMF tempo events. macOS build and display testing for this change are pending.

- On `feature/editor-loop-recording`, the lower piano and waveform editors record from the cursor into an arbitrary tick range. The transport can count one bar and play a metronome. MIDI takes collect notes across passes. Audio takes use the first one or two enabled inputs, replace the recorded portion on each pass and produce one embedded PCM WAV on stop. Replacing an existing region asks for confirmation. WAV regions retain per-clip trim, loop and re-pitch timing. The current audio limit is one region per track and 16 MiB per recording.
- Step rows start with Kick at the bottom. Row moves preserve slot IDs. MIDI Learn maps incoming pitches to kit output pitches in local preferences. Enabled MIDI inputs can light the pad and its row with playback stopped. The arrangement opens at up to ten bars with 100 px arrangement rows and minimum-height global and output rows. The waveform editor accepts downloaded Splice WAVs from its file picker as well as drag-and-drop.
- The pinned OSTF 5.0 schemas are unchanged. Notes, drum kit ordering and instrument assignments use existing score data. Studio stores the editor cycle, audio recording width and per-clip timing in the Production Session host extension. Physical controller mappings and device identifiers stay on the workstation.

- Windows x64 Release for `1.0.0-alpha.3+editor-recording` passed 23 CTest cases. The GUI-free build passed both core tests. Synthetic input covered count-in exclusion, loop boundaries, mono/stereo PCM, drum mapping, kit order and take persistence. The GUI checks covered stopped-pad illumination and narrow-window transport/track layout. Windows output is in `dist/windows-editor-recording`. Physical MIDI and audio hardware, Splice plugin interaction, Melodyne online services and macOS remain unverified.

- On `feature/score-import-workspace`, audio-to-score import detects note and percussion events and major/minor chord candidates using local DSP. A single result window supports individual track drops and loading the entire score into the original editor. The initial audio grid is 120 BPM in 4/4. Isolated fundamentals can supply instrument-family candidates through conservative harmonic matching against the Studio preview bank. Mixed and ambiguous spectra leave the role alone.
- Windows x64 Release passed all 23 CTest cases for `1.0.0-alpha.3+score-workspace`, including WAV/AIFF note extraction, silence, a synthetic reed timbre, chord changes, new-track drops and dock relocation. The shared harmonic data regenerates the original GM preview SoundFont byte for byte. Accuracy on mixed commercial recordings, macOS and physical-device operation remain unverified.
- Song defaults can be edited in the global header or moved to the transport area. Ruler, degree/progression and function lanes follow the global height control, and track-fit rows follow their parent track. All piano-roll themes share the harmonic interval and underline colours.

- The previous waveform/MIDI review and drum mapping implementation is on `feature/import-parts-drum-pads`. Windows package path: `dist/windows-import-drum-pads`. PDF OMR and physical pad testing remain open.

- Windows x64 Release passed all 23 CTest cases for `1.0.0-alpha.3+audio-clip-editor`, including real WAV drop placement, selection-driven editor switching, warp-marker movement, loop edge dragging, waveform/PCM checks across a tempo boundary, and saving/reopening Studio timing. The edited-WAV regression checks source identity and retention of trim and markers. The local Studio scanner cache lists Melodyne as a Celemony VST3 effect. macOS, hardware monitoring, and end-to-end UI interaction in Melodyne and Splice have not been tested for this change.
- On `feature/audio-clip-editor`, the Theory Guide fits the chord degrees and recognised progressions on one bracketed row above the harmonic functions. Added plagal, deceptive and turnaround readings with same-key adjacency checks.
- The bottom editor now follows the selected audio track. Looping repeats the trimmed source under the arrangement right-edge handle. Re-pitch warp uses a cycle length in quarter notes and draggable interior anchors. The thumbnail and transport share the source mapping. Loop and marker edits round-trip in the Studio host extension.
- An audio lane accepts a single local WAV dropped from Splice Desktop or a file manager. Melodyne can edit a separate source WAV and return the rendered samples to the project. Replace Audio in Melodyne and Apply edited WAV in Studio complete the round trip. The existing VST3 host can also open the installed Melodyne in Transfer mode. The source-copy workflow preserves edits in saved projects. ARA region hosting, pitch-preserving stretching and Splice catalogue browsing remain open. See [Celemony's external editor workflow](https://helpcenter.celemony.com/M5/doc/melodyneEditor5/en/M5tour_LoadingSavingAudio?env=standAlone) and [Splice's desktop drag workflow](https://support.splice.com/en/articles/8652634-how-do-i-add-samples-to-my-daw).

- `feature/studio-timeline-editor` adds in-memory import results. Opening a draft creates a separate unsaved Studio window. Results can also be placed on audio, pitched or chord lanes. Audio and note placement follows elapsed time across different tempo maps. An occupied audio track or a fully covered chord progression asks for replacement approval. Partial chord overlap keeps the existing material and reports the boundary conflict.
- The song information editor supports OSTF genre and mood records. The global lane editor supports value changes, cut, copy and paste. Wide function cells show their names. The Settings menu adds Graphite and Aubergine, and the piano editor adds pitch-row zoom and a draggable parameter divider.
- The native chord estimator covers major/minor triads. Four-stem separation calls a separately installed Demucs CLI. Four aligned stem WAVs can also be imported directly. The notation and theory smoke tests cover unsaved opening, stem round trips, chord detection, import placement, timeline edits, tags and pitch rows. Windows x64 Release passed all 23 CTest checks. Windows output for this change is `dist/windows-timeline-editor`. Model inference, physical audio interfaces and macOS still require separate validation.

- On `feature/wave-analyzer`, the stock FX catalog includes OSTF Wave Analyzer (Of10). For a local Windows trial, open the plug-in browser, scan the complete bundle in `dist/windows-wave-analyzer` and insert it on Master. The single-plug-in ZIP contains the same x64 binary and license notices. The meter test uses silence, calibrated mono/stereo tones, reversed polarity, relative gating and an intersample peak. The editor test checks the Hann spectrum and waveform freeze. Set `OSTF_ANALYZER_SMOKE_PNG` to capture a render. The stock-effects test also loads the actual VST3 and checks transparent mono/stereo processing, span recall and editor construction. Commercial DAW and hardware trials and macOS validation are pending.

- The Windows development build `1.0.0-alpha.3+drum-automation` adds editable MIDI performance lanes and track pan automation, slot-based drum step entry and range looping. Copper Mile exercises bend, pressure, CC, moving pan and equal-bar-length meter changes. Windows x64 Release passed all 21 CTest checks, including real editor gestures, CC/bend/pressure persistence and playback chase, offline stereo pan output, loop-boundary timing and a newly programmed drum hit on the next pass. The seven demo packages passed the pinned reference validation. The piano and slot-view smoke renders were inspected. The local distribution directory is `dist/windows-drum-automation`. Physical audio hardware and macOS have not been tested for this change.

- The Windows development build `1.0.0-alpha.3+note-entry` adds Settings → Colour theme with Studio Blue as the default and Harmonic colours as an alternative. Both bar rulers use larger labels. In the piano inspector, B toggles pencil input. Drag to draw a note or Alt/Option-drag to paint repeated grid steps. The inspector also splits selected notes into triplets or strums simultaneous notes by pitch in either direction or alternating strokes. Each gesture uses a single undo step.
- Windows x64 Release passed all 21 CTest checks. Added checks exercise both palettes through the Settings menu, pencil and repeat gestures, fractional triplet boundaries, split-note identity and undo, and strum direction, unisons, short notes, percussion exclusion and selection boundaries. The rendered Neon Platforms arrangement and piano roll were inspected. Windows installer and portable outputs belong in `dist/windows-note-entry`. macOS, manual installation and physical audio devices have not been exercised for this build.

- The 1.0.0-alpha.3+piano-workspace Windows development build shares zoom, scroll and ruler geometry between the arrangement and piano roll. Drag the horizontal divider to adjust heights or the grip beside the keyboard to resize both headers. The piano inspector applies onset quantization and velocity ramps to a selection through the existing undo history. Relative and absolute snapping work on body and edge drags, with Shift temporarily bypassing the grid.
- Piano-key, chord and scale modes are available in the inspector. Degree colours follow the active root or tonic, with a separate role stripe for fifths, authored or available tensions and avoid candidates. Every pitched track displays both fit lanes when enabled. The global degree, abbreviated function and progression lanes distinguish tritone substitutes, IV in the predominant position, and local ii–V resolutions. Notes crossing a boundary retain one editable identity.
- Windows x64 Release passed 21 CTest checks. Regression checks cover ruler alignment and common zoom, dragging both dividers, snap bypass, both trim edges, quantize strength, velocity ramps, undo, explicit chord extensions and substitute cadences. A rendered Neon Platforms snapshot was inspected. macOS and physical audio devices have not been exercised for this change.

- The song settings toolbar and File menu expose score defaults, undoable whole-score transposition and tempo scaling, and session-only audition controls. The Theory Guide button is beside the timeline lanes button. The piano roll displays chord names and updates selected-note and aggregate fit while dragging. The theory-guide smoke test exercises score defaults, tempo-map preservation, transposition, save/reopen, and piano-roll editing on Neon Platforms. The Windows development package for this change uses the build identifier `1.0.0-alpha.3+song-controls`.
- Windows x64 Release passed all 21 CTest checks. The GUI check dragged C to C-sharp over Cmaj7 and verified both the drag preview and the committed result. The rendered four-bar piano-roll view was inspected. The audition clock was exercised by offline audio rendering. macOS and physical audio-device playback have not been checked for this change.

- The [arranger exchange design](docs/ARRANGER_PHRASE_EXCHANGE.ja.md) proposes embedding Composer’s chord functions in every part arranger. Test that the same notes and settings produce the same analysis in both plug-ins and that a bass arranger works on its own. Keep existing OSTF chord spans, analyse gaps with pitched evidence, and label newly composed harmony as a suggestion. The cross-part check uses a mid-bar chord change on the global lane. The current preview still uses its fixed pattern.

- The proposed native editor’s first musical test regenerates only the ending of a four-bar bass phrase. Compare takes on the same loop, adopt one, save/reopen and compare both exports. Include a bass note sustained across the selection boundary and verify old instrument-only plug-in state still opens.

- For the proposed Studio chord comparison, test a single-bar substitution with a dependent bass clip and unrelated performances. Verify cancel, chords-only acceptance, selective part adoption, concurrent edits, undo and reopening. Keep the optional score-level dependency status distinct from any clip-level review label.

- On `feature/theory-guide-lanes`, **View → Theory Guide** controls arrangement analysis. Select a pitched track or expand its row. The guide headers show the readings at the cursor even at full-song zoom. The piano roll has an independent colour selector beside the snap grid. Check its four modes with the arrangement guide on and off, and hover either side of a held note across a chord change. For a C-major A7 → Dm7, the arrangement identifies A7 as V/ii and its hover text names Dm7. Set `OSTF_THEORY_SMOKE_PNG` to an absolute file path when running the theory smoke test to capture the editor at bar 14 of Neon Platforms.

- Run `ostf_studio_theory_guide` in CTest. It checks bar 14 of Neon Platforms: Electric Piano Comp contains 13,176 note-ticks over A7, all chord tones, with 9,904 note-ticks in C Ionian. Other tests cover held notes, missing or overlapping context, key changes, track/section/chord/clip/note scopes, fixed triggers, modal uncertainty, minor cadences and piano-roll layer switching.

- Toggle the proposed guitar scale row for a solo with an A-minor pentatonic improvisation direction. Verify that its range and strict/preferred labels stay local to the part, that drum rows remain neutral and that identical chord results are shown with the scale row open or closed.

- The guide caches the analysis outside the audio callback. Benchmark GUI scrolling and physical playback under plug-in load separately. Previewing arranger proposals and applying a reharmonisation with undo remain design work.

- Windows x64 Release validation in `build-win-plugins` includes 21 CTests and a snapshot of the chord/scale colours at bar 14. One piano-edit test run timed out. Four consecutive isolated reruns passed. macOS compilation and physical-device playback under load are unverified for this change.

- Both bar rulers seek the shared transport using their own zoom and scroll. Audio regions draw stereo peaks from linked or embedded WAVs with source trims and tempo changes. Relay Circuit has four audio tracks; First Light Vector has five. Sample-by-sample rendering is reproducible with the demo generator. The transport smoke test checks the seek coordinates and waveform against a known pulse; the stock FX test checks both overlapping stems during playback.

- The piano roll edits source MIDI notes, including mapped drum hits, by stable OSTF note ID. It supports multi-selection, copying, trimming either edge, grid nudge, velocity and bounded undo/redo. Test with `ostf_studio_piano_edits`, which exercises pointer gestures, round trips in both formats and SMF. A note referenced by vocal or other data stays in its owning clip. The chord voicing projection remains read-only.

- `feature/track-actions-ui-scale` adds toolbar actions for melody, chorus, pitched, drum, audio, bus and return tracks. Right-click the name in the arrangement or mixer to duplicate a part or remove it after confirmation. Master, Cue and the derived chord voicing are fixed. Source parts can occupy 15 of the 16 playback channels. There are up to eight buses and eight returns. Existing output slot IDs remain compatible.
- The magnifiers set application scale to 75%, 100%, 125% or 150% and save it in view settings. At narrow widths the toolbar wraps to a second line. Test with `ostf_studio_track_view`, the round-trip and gallery tests, and the core mixer tests. The Windows x64 Release passed all 19 CTests, including copying the vocal demo's notes, voices and lyric alignments. Local development packages use `dist/windows-track-actions/`. Physical-device playback has not been verified for these changes.

- On `feature/windows-vst3-installer-repair`, Windows Setup can install Studio alone, or repair the shared VST3 set while matching versioned binaries are loaded. The shared task is selected by default. Deferring it also defers migration of legacy bundles. The application binary is the `transport-nav` build. The revised installer is in `dist/windows-transport-nav-setup2/`.
- An isolated Windows installer test held a matching VST3 open, restored missing bundle resources, reproduced exit code 5 with a changed and locked binary, deferred the shared update and successfully retried after releasing the lock. The workflow includes the locked repair and app-only paths. The local test used isolated paths and ran without UAC. The installed transport application and all 112 files in the 11 shared bundles on this workstation matched the build.

- On `feature/transport-navigation`, Home locates tick zero, Rewind and Forward step one source bar and repeat on hold. Stop parks the playhead for the next Play or Record MIDI. A running recording keeps a continuous take. The section readout follows source intervals. Follow defaults on for the arrangement and piano roll, and switching it off leaves both scroll ranges under manual control. The reading modes retain their own Follow playback switch.
- Windows x64 Release passed all 19 CTests. Run `ostf_studio_transport`, `ostf_studio_stock_effects` and `ostf_studio_notation` for tempo-aware seeking, follow at independent zoom settings, GM note chase and WAV positioning. The UI snapshots are in `build-win-plugins/transport-check/`. Local Windows development packages use `dist/windows-transport-nav/`. macOS execution and physical-device playback for this feature remain unverified.

- On `feature/legacy-ostf-import`, use **File → Open** for standalone 3.5.0, 4.0.0, 4.1.0, 4.2.0, 4.3.0 and 5.0.0 scores. The old score stays intact until an explicit save. The initial save dialog suggests a sibling with `-5.0.0` in the name. The versioned schemas are embedded and work offline. Score-only 4.3.0 OSTFP packages can be opened. Historical companion session documents require a separate migration.
- Windows x64 Release passed all 19 CTests. Run `ctest --test-dir build-win-plugins -C Release -R ostf_studio_read_ --output-on-failure` to check each historical version through score and package save/reopen. Ten of the eleven full 3.5 demos passed the round trip. The application also opened *City Lights Again* through its regular document entry point. The eleventh, *Shifting Ground*, reaches the existing mixed-meter diagnostic. The reader currently supports one meter, eight source tracks and 256 projected bars. The local development packages use `dist/windows-legacy-ostf/`. macOS execution and physical-device playback are unverified for this change.

- On `feature/track-height-zoom`, the arrangement footer has a track-type selector and a height slider. Try **Buses** to resize both buses, then **Timeline lanes** to resize the global information rows. Individual row grips still fold and resize. Each editor has a separate horizontal zoom slider with a whole-song reset on double-click. Check these controls with `ostf_studio_track_view` and `ostf_studio_transport` in CTest.
- Windows x64 Release passed all 14 CTests, including type isolation, new-track inheritance, mixed heights, independent zoom ranges and playback following. The 1280- and 680-pixel-wide UI snapshots are in the build's `transport-check` directory. Windows development packages use `dist/windows-track-zoom/`. macOS and physical-device operation are unverified for this change.

- `feature/new-project-genre-demos` starts with an unsaved 32-bar project in 4/4 at 120 BPM. File → Demo songs offers six playable Studio projects, including Copper Mile (Rock) and First Light Vector (Trance). The upstream comprehensive fixture is still used in tests. Offset Bridges remains a mixed-meter interchange example in the gallery directory.
- Windows Setup keeps the app per user and installs the eleven shared VST3 bundles below `%CommonProgramFiles%\VST3\OSTF Studio` with an elevated plug-in installer. It backs up recognized legacy per-user bundles outside the scan path. The macOS DMG's combined PKG targets the system VST3 directory. The workflow now checks the installed binaries on both platforms and checks a per-user migration on its Windows runner.
- Windows x64 Release passed all 14 CTests, including empty startup, adding the first track, saving and reopening a blank OSTF/OSTFP, and reading the expanded gallery. The pinned official schemas accepted the blank score and all seven demo packages. Local Setup and Portable ZIP are under `dist/windows-genre-demos/`. The ZIP passed CRC verification and its app and eleven VST3 binaries matched the build. The new workflow install checks, macOS build, live upgrade and external DAW scans are pending.

- On `feature/transport-song-info`, the transport, arrangement, piano roll and reading views use the same sample-derived musical position. Try a zoomed piano roll and a song with an in-bar tempo or chord change. The view toolbar shows the open filename. **File → Song information** edits the title, subtitle, description and contributor credits. Apply, then save as OSTF or OSTFP. The reader still requires one meter for the song.
- Windows x64 Release passed all 14 CTests. Reproduce the UI and round-trip check with `ctest --test-dir build-win-plugins -C Release -R ostf_studio_transport --output-on-failure`. The test renders across a tempo change, checks bar/beat/tick and timecode, compares the piano cursor at different positions, exercises zoom following, and writes snapshots plus a saved OSTF in `transport-check/`. The saved score with two credits passed the pinned OSTF 5.0.0 JSON Schema. The local Windows package directory is `dist/windows-transport-preview/`. Physical audio/MIDI device operation and macOS are unverified for this change.

- On `feature/lead-sheet-notation`, the Arrangement, Lead sheet and Score icons on the view bar select the main workspace. The transport remains accessible. Open Paper Lantern Replies to try the lyric layers and Neon Platforms to show its authored scale. Browse with the arrows or enable Follow playback to track the beat cursor. The score view remembers a clef or TAB choice per part for the open song. PDF / Print on each view writes an A4 layout, and Score can export the selected part as MusicXML. See [the architecture notes](docs/ARCHITECTURE.md#notation-and-transcription).
- Windows x64 passed all 13 CTests for the embedded views. `ostf_studio_notation` selects both toolbar icons on the main component, renders the demo through the offline transport to bar 41, checks manual browsing and renewed following, and compares the rendered scale layer on Neon Platforms. Inspect `lead-workspace.png`, `scale-workspace.png` and `score-workspace.png` in the build's `notation-check/` directory. The current Windows packages are under `dist/windows-reading-views/`. Physical-device playback and macOS GUI operation remain unverified for this build.
- **File → Import and transcription** creates a separate OSTF from an SMF, a linked WAV, or a linked WAV plus a draft monophonic transcription. The notation test also generates two lead-sheet pages, seven piano pages, eight MusicXML fixtures and three OSTF imports. The original notation build validated the eight exports against the W3C MusicXML 4.0 XSD and all three imports against the pinned OSTF 5.0.0 Core schema. The sine-wave fixture covers two isolated pitches separated by silence. Accuracy on recorded performances and physical printing remain unverified.

- `feature/track-level-meters` adds stereo sample-peak meters to track headers and all mixer strips, including buses, returns, Master and Cue. Drag the bottom edge of a source or output row to resize it. Double-click to fold or restore it. Expanded note rows show pitch and duration on the clip timeline. Row heights belong to the open view and reset when opening a song.
- The Windows x64 Release configuration passed 12 CTests. `ostf_studio_track_view` exercises hit-testing, drag resizing, folding, scrolling and meter/clip drawing. `ostf_studio_stock_effects` compares post-insert/fader master and Cue meter readings with rendered samples and checks the bus, return, pan and mute paths. The local package output directory is `dist/windows-track-meters/`. macOS arm64 and listening through a physical audio device remain to be verified for this change.

- On `feature/studio-effects-demos`, each stock effect is an independent OSTF Studio stereo VST3. The five demos include a GM instrument per source track, ordered inserts, two mix buses, post-fader sends to a wet reverb, and a master limiter. For a quick audition, solo the opening piano in Blue Hour Waltz and alternate muting Bus B and Return 1. See [the demo gallery and verification procedure](examples/demo-songs/README.md).
- The stock device catalog supplies stable VST3 class IDs to the production reader/writer and generator. Keep the class codes stable when changing plug-ins. The pinned Score, Production Session and Manifest schemas, reference package validator and routing checks passed for all five demo pairs. Offset Bridges remains a mixed-meter interchange fixture. New installers are development builds until an explicit release.
- The Windows x64 Release build passed 11 CTests, including stock VST3 discovery, audio processing, state recall, and an offline render of the Blue Hour Waltz piano through its authored bus and reverb return. Inno Setup produced the installer. The extracted Portable ZIP passed the same stock audio test with all nine effect bundles and their notices. Test the real device output and interactive mixer separately. The macOS arm64 build and installer have not been run for this branch.

- The `feature/smf-language-toolbar` branch adds File → Save as MIDI (SMF) for merged format 0 and multitrack format 1. It exports the current score, including recorded or inserted clips, and uses explicit event channels or the current track channel. The visual chord-voicing projection is excluded from source-track export. Song MIDI readback and language fallback checks run in CTest.
- Settings → Language stores `system`, `en` or `ja` in the local view preferences. The UI chooses its catalog before creating the splash screen. A new launch applies the preference. Maintain Japanese Studio strings in `assets/Japanese.txt`. External plug-in editors supply their own language. The icon toolbar shares commands and visibility state with View. English and Japanese READMEs link to each other and to the published installers.
- Local Windows x64 Release passed all 10 CTests. Windows x64 and macOS arm64 CI both built, tested and packaged the SMF and language changes at `ec0e406`. Interactive menu testing and physical audio-device checks remain open. [Cross-platform validation](https://github.com/yoh-nak/OSTF-Studio/actions/runs/45060796272)

- The release target is `v1.0.0-alpha.2` for Windows x64 and macOS arm64. The two READMEs link to the public installer assets. See [the alpha 2 release notes](docs/releases/v1.0.0-alpha.2.md), [release procedure](docs/RELEASING.md) and [publication history](https://github.com/yoh-nak/OSTF-Studio/releases).
- This alpha uses GPL-3.0-only for original app and plug-in code. Windows enables WASAPI and the ASIO SDK's GPLv3 option. JUCE uses its AGPLv3 option. Binary packages carry licenses and releases include the matching source archive. Physical ASIO and Core Audio playback still require separate verification.

- The GM VST3 uses a sixteen-part editor with standard program names, MIDI activity and saved controls. Deployment builds package the checksum-pinned FluidR3 GM bank with its license notice. See README for development provisioning.
- Demo scores now use varied chord lengths. The arrangement and piano roll have independent horizontal zoom and scroll controls. Demo files use regular Production Session instrument devices with VST3 class IDs. OSTF Core track MIDI channels and Program Change events select the GM programs. Standalone scores use the common Studio production settings. The original preview SF2 built into the VST3 uses four pitch zones and band-limited harmonic samples. A user SoundFont can still be loaded. Mixed meter, vocal synthesis and physical audio verification remain pending.
- Global note rows share the normal mixer and piano roll. Chord Voicing is the sole global voicing row, derived from Core harmony snapshots. Its mixer settings are stored in the Studio extension. Performed parts with the `voicing` role stay in Arrangement Tracks. Lead, melody and vocal roles continue to display in the global note rows. Core score tracks and voicing snapshots retain their original representation.
- The five demo songs now run approximately 2:22 to 3:00 with seven or eight tracks. Paper Lantern Replies aligns all lead and backing vocals to original lyrics and contains per-section vocal expression, pitch, technique and breath data. The preview displays the supported lanes and requires a separate sound source for playback; vocal synthesis is pending.
- OSTF Arranger uses the normal track Instrument slot. Inside its editor, the manufacturer menu reads the Studio VST3 cache and offers direct file browsing. The MIDI drag creates a MIDI clip for another DAW. The Studio editor wrapper has a separately labeled native note drag.
- The Piano Roll toolbar places **Drag MIDI to another DAW** at its right edge. Source and output FX buttons open an ordered panel with drag handles and direct Up and Down controls.
- The original demo gallery now uses voiced inversions and distinct sectional arrangements. File → Demo songs bundles the four supported songs. Offset Bridges remains a mixed-meter fixture on disk. Paper Lantern Replies covers lyric alignment, MIDI expression, five normalized vocal curves, pitch, breath and technique metadata. See examples/demo-songs/README.md for display and playback coverage.
- The Track menu adds pitched, drum/percussion or audio tracks and deletes selected tracks with confirmation. The edit keeps surviving track settings and WAV links. Windows test coverage includes track edits, FX order and output mute persistence. The edited score passed Core Schema validation. Drum-grid editing, drum recording and macOS remain pending.
- The Plug-in Browser lists the bundled VST3 as **OSTF Studio → OSTF Arranger** when it finds the bundle in an install or portable location, independently of the scan cache. Drag it onto a source track and use its editor to load a VST3 instrument. The editor provides separate OSTF and MIDI drag controls when hosted by Studio. External DAWs get the MIDI drag control.
- Master, buses and returns have synchronized volume and mute controls in the arrangement and Mixer. Source and output tracks support ordered chains of up to eight stereo VST3 effects, managed from FX or added by dropping onto a track. Both save formats preserve assignments and order. Plug-in state, automation, latency compensation and external effects testing remain pending.
- OSTF and OSTFP restore the supported mixer, MIDI routing and output insert assignments. OSTF stores these settings in a Studio extension and copies linked WAVs into a sibling `<song>.media` directory. OSTFP bundles the linked WAVs and a hash-linked Production Session 0.3 document. Instrument assignments, internal plug-in state and hardware settings are outside this save subset.
- `.ostf` and `.ostfp` have distinct document and package icon resources for Windows and macOS.
- The Windows read/write regression reopens both formats, checks added notes and mixer settings, and compares the bytes of an unchanged score. The saved example passed the pinned Core, OSTFP manifest and Production Session schemas and both SHA-256 pins. Explorer/Finder icon rendering and the native save dialog remain unverified.

- **OSTF Arranger** is the supported arrangement plug-in in Studio and external DAWs. It hosts one user-selected VST3 instrument, renders the fixed pattern according to host transport and can restore the instrument's state. The standalone MIDI Generator and its track slot have been retired from the browser and packages.
- Arrangement tracks have a horizontal volume control and their own **Mix** popover for volume, stereo pan, bus output and return level. These share mixer state. The track reports the current instrument preset when it is provided by the plug-in.
- Arrangement clips show note counts. The piano roll displays authored velocity, CC, channel/key pressure and the vocal pitch/expression curves present in Core clips. **Paper Lantern Replies** exercises these lanes. Rendering singing expression and editing performance lanes remain pending.
- Windows x64 passed the five CTest checks, including a hosted VST3 state restore and audio render through Arranger with the GM test instrument. All five demo archives passed the pinned score and manifest Schema plus payload identity checks. UI interaction, commercial instruments, external DAWs and macOS remain unverified.
- Windows Setup registers the OSTF Studio icon and open command for `.ostf` and `.ostfp` per user. It preserves existing defaults and removes its own registrations at uninstall. The app accepts document paths at launch and through the macOS document-open callback. The macOS bundle declares both extensions through JUCE.

- Studio playback sends arrangement notes to a loaded VST3 instrument. OSTF Arranger instead produces audio from its internal pattern and hosted instrument. A track can also send on a selected channel to an instrument on another track. Each instance renders once and returns its main mono/stereo output to its owner track. Per-part mixing, effect chains, multi-output routing and project persistence remain pending.
- **OSTF GM Sound Module** is a separate VST3 with 16 MIDI channels and channel 10 percussion. It loads a local GM-compatible SF2 and is packaged with its pinned MIT-licensed TinySoundFont engine. SoundFont libraries are supplied by users.
- Windows x64 passed a VST3 render test using a one-preset SoundFont. The test checks that two configured MIDI channels render and that an unavailable program and missing percussion bank stay silent. Full-bank audition, external instruments, external DAWs and macOS playback remain unverified.

- Studio adds **Drag notes to an OSTF Studio track** to the Arranger editor and inserts its pattern at the drop bar in the in-memory OSTF preview. Dragging a pitched track's name to an external DAW exports MIDI. OSTFP persistence and interactive cross-host drag verification remain pending.

- OSTF Studio is a JUCE UI bootstrap. The Global Timeline displays a 32-bar internal demo with sections, chords, key/scale, meter, tempo, phrasing and named arrangement regions in five tracks. The ruler and both lane groups use the same tested, bar-based projection. The separate fixed-meter beat converter and the JSON object/array inspector remain available.
- The preview opens supported OSTF 5.0 scores and OSTFP projects. The bundled example opens at startup and via **File → Open demo song**. Full schema conformance, AI editing and remote collaboration are planned. [Fixture provenance](tests/fixtures/README.md) · [Architecture and roadmap](docs/ARCHITECTURE.md)
- The official fixture tests verify piano-roll pitch, note length and conversion from clip-relative to song ticks. Current editing and percussion coverage is listed above.
- Startup selects the official demo's first pitched track. A track chooser supports keyboard selection. Mixer settings are session-local. The audio and MIDI selector uses JUCE and stores its configuration outside the project.
- Windows builds enable JUCE ASIO by default. Use **Settings → Audio / MIDI Devices**. Arrangement rows share mix controls with the Mixer. A track slot can load one explicitly selected VST3 instance and open its native or generic parameter editor for the session. State persistence, third-party interoperability and ASIO hardware loopback checks remain pending.
- The VST3 browser caches scan results locally, groups by manufacturer and loads on track drop. Transport supports playback of pitched notes at a fixed source tempo and MIDI note capture into the selected track. Audio recording remains pending.
- The VST3 browser separates instruments and effects using plug-in metadata, displays category icons and highlights the destination arrangement row during a drag. **Scan one…** retries a specific VST3 file or bundle in the scan worker, including previously skipped entries.
- Windows x64 build and four CTest checks passed, including the startup smoke test. The individual scan worker registered installed EZdrummer 3, EZkeys 2 and EZbass as instruments, and the cache classified Toontrack Audio Sender as an effect. Manual drag/drop, plug-in audio and macOS validation remain pending.
- Startup shows progress for the workspace and built-in demo. VST3 scanning starts from the browser, runs in a separate app process, and reports progress through a local status file. Scan failures preserve the last written catalogue. The host displays each explicit track plug-in load on the slot and status bar.
- A Windows preview built with localized MSVC/Ninja include output carried stale objects and crashed after the splash. Use the Visual Studio generator for incremental builds on this Japanese Windows installation. The one-off recovery package was built from a clean directory. The Windows GUI build includes a startup smoke test.
- The mixer places source voicing-role, vocal-role and pitched tracks before other arrangement tracks. Instrument audio returns route to Master or either bus, with independent post-fader sends to up to eight summing returns. Cue is pre-fader and goes to the third and fourth enabled audio outputs. Project persistence and physical loopback verification remain pending.
- Bus, return, Master and Cue strips occupy the right mixer group. The **View → Global Timeline Lanes** menu stores display preferences through local application settings and excludes legacy demo-only fields. A scanner timeout restarts the isolated worker and skips the plug-in recorded in JUCE's scan guard. Verify recovery with the user's installed plug-ins on Windows.
- The last verified GitHub `main` commit is `9abc25b`. Its [initial Actions run](https://github.com/yoh-nak/OSTF-Studio/actions/runs/44952075164) succeeded on Windows x64 and macOS arm64. It used the original ZIP workflow.
- `feature/release-packaging` contains the proposed installer and DMG workflow, seven-day Actions Artifact retention, and explicit manual Stable/Pre-release publication. It is based on `main` commit `9abc25b`. At handoff, the feature commits are local and await approval to push.
- The app icon is wired into JUCE's desktop bundles, the Windows window peer and Inno Setup. Windows resource and packaging checks passed. macOS bundle verification remains pending.

## Validation and remaining work

The [original demo song gallery](examples/demo-songs/README.md) contains five OSTF 5.0 songs spanning City Pop, Jazz Waltz, Techno, R&B and Progressive Rock. The notes, voicings, phrasing, percussion, vocal alternatives and performance plans in the files are broader than the current preview engine. The gallery CTest checks that four songs open and the mixed-meter song reaches the expected unsupported-format diagnostic.

| Area | Verified | Pending |
|---|---|---|
| Core and OSTFP | Current local Windows Release build and CTest passed (2/2), including fixture parsing and mixer routing | Rerun on both current CI targets |
| Global Timeline | Core coverage for clipping, bounds and demo region order | Build and inspect the updated GUI at different window sizes on both platforms |
| Windows packaging | Current `0.1.0-startup-preview` Setup.exe and Portable ZIP generated from a local MSVC build. Portable payload hash matched. Earlier installer smoke test verified install, upgrade, uninstall and user-data preservation | Generate packages from a feature-branch CI build and verify artifact download |
| macOS packaging | Prior CI `.app` path and arm64 Mach-O header verified | Generate and verify the new DMG on macOS CI |
| Release workflow | `actionlint`, Bash syntax and local mock cases passed for release gating, missing assets and duplicate versions | Run an artifacts-only CI check. Actual Release publication requires separate authorization |
| Desktop operation | Earlier Windows build showed the demo and default piano roll. The current packaged scanner entry point rejected an invalid token without loading installed plug-ins | Verify the current UI, scan with actual plug-ins, and test audio/MIDI devices on Windows and Mac. Windows Authenticode, macOS Developer ID and notarization are unconfigured |

## Resume on another computer

1. Install the platform prerequisites and clone the repository using your own GitHub login if prompted. Open the clone in Codex and read [AGENTS.md](AGENTS.md), this handoff, and the [build instructions](README.md#build-core-tests-no-juce-download-needed).
2. Run `git fetch origin`, `git status --short --branch`, and `git branch -avv`. Continue from the verified remote feature branch if it exists. After the approved branch is pushed, a fresh clone can use `git switch --track origin/feature/release-packaging`. Otherwise the clone has only the changes already published to GitHub.
3. Build in a fresh local build directory. Git carries source and project documentation. Compilers, SDKs, credentials, plugins, personal settings and generated packages are managed separately on each machine.
4. Run the build and tests relevant to the next change, update this handoff, and commit on the feature branch. The pending CI check for this branch must use the artifacts-only workflow option. Follow [release and packaging procedures](docs/RELEASING.md) for packaging and approvals.

### Audio demo tracks and song information

The toolbar information icon opens the existing song metadata editor. Rename score tracks and production outputs from their context menus. Paper Lantern Replies and First Light Vector include original stereo WAV cues, two track inserts, a Harmony bus and a Room send. The preview reads one native, unwarped WAV region per score track, with source-frame trims, region mute/gain, tick placement and verified package bindings. Standalone saves place the WAV in a sibling media directory. The stock-effects smoke test renders the actual audio and checks routing, gating and gain offline.

The pinned arrangement ruler locates on click and pans on horizontal drag. Shift-wheel and horizontal trackpad motion pan the timeline; Space toggles transport, Home returns to the start, and F1 opens the localized shortcut guide in Help. Manual horizontal navigation during playback switches off Follow.

## OSTF SDK 1.1.28 · Offline singing

[OSTF Formant Singer · SDK render](docs/SDK_SINGER.md) — Windows x64 experimental offline worker, per-instance stem playback and state restore. JUCE processor tested at 44.1/48/96 kHz. External DAW testing remains open.
Copy OSTF score for Singer and Paste score transfer an explicit snapshot. Edited UTF-8 input verified in memory, clipboard UI untested.

On `codex/sdk-1-1-28`, Windows x64 Release built Studio, OSTFSynthSinger_VST3 and ostf_singing_tests. Use SDK branch `codex/studio-singer-128` based on `79bc4952583accfb0d1d65a9db8c9f11f8637ecc` for the optional CTest in the linked guide. Both voice/profile pairs matched the SDK worker byte for byte. The legacy test and VST3 factory smoke passed. CI, packaging, macOS and device playback remain unverified.

Windows x64 Release passed the SDK and legacy singing tests plus transport, language and vocal piano checks. The SDK launcher sets process-local paths. The Studio VST3 host recalled both voices separately and matched the stereo master at 44.1/48/96 kHz. Rebuild Studio and the VST3 before running the SDK test. See the linked guide for the local launcher. GUI operation, physical audio, macOS and CI remain unverified.

Restored the native monitor and its Singer dependencies from `1993d24` on `codex/sdk-1-1-28`, alongside the SDK 1.1.28 worker. Preserve the Studio branch’s existing mixer metering. The GUI monitor test runs last because it terminates the JUCE dispatch loop. Windows Release editor snapshots, native switching and SDK playback checks are described in the Singer guide. Recheck the VST3 beside the application after rebuilding. macOS and device listening remain unverified.
