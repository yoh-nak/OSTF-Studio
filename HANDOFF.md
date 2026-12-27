# OSTF Studio development handoff

## 2026-12-27 — Hosted Studio and remaining workstation screenshots

From ad382e1 on docs/complete-screen-audit, rebuild OSTFStudioPlugin_VST3 in build-win-plugins (Windows x64 Release). Capture Paper Lantern Replies from the Studio plug-in editor with Follow DAW transport visible. The same image is used by the manuals and device catalogues. Check the left inspector, global lanes, toolbar and Project notes beside Details. Use examples/chatgpt/evening-walk.ostf and .mid for the two import views. The local capture helper used the Studio editor, openDocument and analyseScoreImport. It is outside the source tree.

CTest external_host, track_view, track_tools, plugin_focus, piano_edits and theory_guide passed (ostf_studio_ prefix). Track View and Track Tools timed out during compilation and passed afterward. Project notes smoke passed. Check OSTF_DRUM_SMOKE_PNG, OSTF_GLOBAL_SCALE_PNG, OSTF_MIXER_ROUTE_PNG, OSTF_SENDS_8_PNG and OSTF_EFFECT_RACK_PNG when refreshing the manual. No SDK or format changes, third-party DAW, macOS, hardware or installer verification.

## 2026-12-27 — Public Alpha 4 illustrated guides

Documentation branch `docs/alpha4-ui-refresh` from db0b8dc. Windows x64 Release in build-win-plugins. No application, SDK (1.1.29) or format changes. Run `python tests/illustrated_guides.py` (66 entries per language, 58 guides). Live Session, guitar takes, CC, pitch, generator and browser checks passed. Track View timed out once and passed on retry. No new macOS, hardware or installer checks.

For the chord example set OSTF_VOICING_PREVIEW_PNG to an absolute PNG path and run ostf_studio_cc_demo. Use OSTF_LYRIC_HEADER_PNG with --vocal-track-smoke on paper-lantern-replies.ostf. Run each song separately to avoid overwriting shared image paths. With OSTF_VOCAL_EDIT_PNG set, ostf_studio_vocal_piano writes the image then fails check 196 (timeline input after the capture changes layout). Clear the variable for the normal test, which passed. The capture-only failure remains open.

## 2026-12-27 — Public Alpha 4 published

[Public Alpha 4](https://github.com/yoh-nak/OSTF-Studio/releases/tag/v1.0.0-public-alpha.4) is a pre-release with Latest disabled. Reproduce the binaries from tag v1.0.0-public-alpha.4 at d14e19e12ddc5be4c4db2961a29345ff1221621e. All local and origin branch tips at integration were ancestors of this revision. The verification commit on main only updates documentation.

[Build 72](https://github.com/yoh-nak/OSTF-Studio/actions/runs/52102935046) passed. Windows x64 compiled, passed 129/129 CTests and verified Setup installation and repair on attempt 1. Two macOS runner allocation cancellations preceded attempt 3, which compiled Apple silicon, passed 128/128 CTests and verified DMG installation and offline source configuration. Development checks 52102934986 passed. Windows Release locally passed the SDK pin, clip stretch and duration UI checks after the CMake change. No physical device, third-party DAW or manual GUI validation in this publication. Authenticode, Developer ID and notarization remain unverified.

Downloaded all three public assets without authentication. Sizes and SHA-256 matched GitHub.

| Asset | Bytes | SHA-256 |
| --- | ---: | --- |
| Windows x64 Setup | 285670209 | `9f3a13296c9a53e2170fd1962676b6a54e4c37ec5c1b2465d0927198e94ba780` |
| macOS arm64 DMG | 466576193 | `0c09ece6784184ed71a32a5b364086aa694e1d16f324b34611a794ae24fc8bbd` |
| Corresponding source | 215203064 | `9199a4c3f40d6378514d25b1f5a122e7aa5162a0bb2cbca45a375bf01f3094f4` |

## Public Alpha 4 source archive check

Run 52096358469 on 81ffa2032be9b7ea5f2c0c8289d37f6c30557d1a passed Windows build, tests and installer validation. After macOS capacity cancellation, attempt 2 passed Apple silicon build, tests and DMG installation. The offline Makefiles configure looked for generated/SdkStretchData.cpp instead of generated/Release/SdkStretchData.cpp. Use CMAKE_BUILD_TYPE for single-config generators. NMake offline generation passed locally with cached JUCE, jsoncons and Windows WebView2, including the explicit Release dependency on _stretch_v1.dll. No SDK or format change.

## Public Alpha 4 duration fixture

Run 52093563539 at 9db97165dd79c5d7664ac3347171647388f0bbbb passed Windows compilation, 129 tests, packaging and installer checks. macOS compiled and passed 127/128. Duration check 37 had no modal window. Pass only two-tempos.ostf as a launch file and supply 720ms.offer.json through OSTF_TEST_DURATION_OFFER. Windows Release rebuilt and both duration regressions passed. No change to SDK or project data.

## Public Alpha 4 regression pass

Run 52086636352 at c18a4dd60a73d7a9b6c5ba09ed15c13b5baee19a compiled on both platforms. Windows 128/129 passed before correcting the CP1252 log arrow. macOS 124/128 passed. Use ntpath.isreserved where available and retain the Python 3.11/3.12 fallback for migration resources. SDK 1.1.29 contract unchanged. Added a reserved filename refusal. Wait for the duration controls and the real singer timer, compare mixer gain with a rounding tolerance of 1e-9 dB. All five affected tests passed locally on Windows Release. Installer wizard and CP1252 singing render passed separately. Confirm macOS with the next run.

## Public Alpha 4 plug-in browser

Run 52085594629 at 7cd76b3efec81ce9e504f9dac63ae66400def7bf stopped on Apple Clang in PluginBrowser.cpp. Use the platform preprocessor guard for case-insensitive Windows folder lookup. No SDK change. Windows Release rebuilt. Track view timed out once at 120 seconds, passed unchanged in 36.55 seconds on retry. Piano edits passed twice.

## Public Alpha 4 Apple Clang fix

Run 52083873887 at 1da81b35181d589a610ec22aff23fb75823cc165 passed macOS dependency tests and stopped at SdkPcmEvidence.cpp:97. Disambiguate the UI file reset with juce::File{}. No SDK binding or data change. Windows Release rebuilt and PCM evidence plus SDK pin passed. Earlier local Windows regression selection passed 22/22. New SHA requires both native builds.
## Public Alpha 4 installer validation

Run 52082873965 on a38d60fedc6cb34447e08a4da7013cc6c12f757c failed macOS dependency validation before compilation. The independent FX test left New Project Generator selected by default, pulling in Studio. Explicitly set all leaf choices and use separate temporary payloads to test independent FX, a dependent tool and the generator. Keep product defaults unchanged. Repeat both builds on the new revision.

## Public Alpha 4 display version

At 253da2bed11f8bf505acf812839b18c600ab2a3c, checks 52082132951 passed. Cancelled product run 52082152571 before publication after reproducing PowerShell splitting the unquoted CMake option at the first period. The generated StudioVersion.cpp returned "1". Quote the entire option and verify the generated package metadata on both runners before compilation. Continue with the same release tag.

## Public Alpha 4 SDK pin correction

At 3497daea60be9156f007c550a4695c6b82fb2ea4, checks 52081561101 and Windows job in run 52081568267 stopped at the generated scale plan hash before compilation. No release was published. Reproduced both digests from 6cd49f4faa445822ec61a1b247a1bd70b5685dbe using Node 24.19.0. Git blob inputs reproduce the committed JS exactly. CRLF inputs reproduce the old pin. Only the generated digest changed. Rebuild both platforms from the corrected SHA with the same Alpha 4 number.

## Public Alpha 4 integration

Branch codex/public-alpha-4 combines bd9b403 and ae6476f with 0a280b8 (same generator patch as 111995f) and ae2b3c2. Compared with v1.0.0-public-alpha.3. SDK 1.1.29 scope and guide at 6cd49f4faa445822ec61a1b247a1bd70b5685dbe reviewed. No SDK or format changes in conflict resolution. The installer inventory has 62 VST3s and the illustrated catalogue also covers four Studio tools.

Windows Release compiled in build-win-plugins. Ninja core 7/7, installer choice 7/7, pinned SDK verification and illustrated guides passed. Cross-checked the Evening Walk and Motif Study guide routes against the import menu, track chooser, new-song controls and guitar timing. Interactive whole-song and track placement, audio hardware, external hosts and signing remain unverified. Track CI and publication separately in the build.yml run for v1.0.0-public-alpha.4. Re-run failed jobs on that SHA before starting a different candidate.

## 2026-12-27 — SDK clip stretch worker

Branch codex/track-inspector after da89511. Reviewed 1.1.29 scope, developer guide, conversion-host instructions, dependency hashes and test_optional_pitch_and_warp at 6cd49f4faa445822ec61a1b247a1bd70b5685dbe. The 87-route test did not cover optional renderClips warp settings. Studio now embeds the private SDK backend for conversion only. See docs/SDK_REPLACEMENT_AUDIT.md for an example.

Windows Release built and embedded module bytes matched. Verified 65 pinned files and four generated hashes. All 12 selected CTest checks passed, including JSON and ZIP clip render exports, missing-backend refusal, pitch copy, conversion, DAWproject, DSP, OSTFP and theory. macOS loading, external DAW playback, manual GUI, CI and installers remain unverified.

## 2026-12-27 — Native SDK chord and scale fit

Branch codex/track-inspector after 0daf515. Reviewed the 1.1.29 scope, guide and native theory example at 6cd49f4faa445822ec61a1b247a1bd70b5685dbe. Added the unchanged MIT sdk/theory/timeline.hpp header to the pin. TheoryGuide uses ostf::theory::Fit for weighted note membership and rounding. Retain Studio's range handling above max_tick, disabled-clip filtering, reference overrides, region aggregation and interactive scope selection. The global audition example uses a sample namespace and does not establish a released Studio binding.

Windows Release rebuilt. Verified 64 upstream files and four generated hashes. All 11 targeted CTest cases passed, including theory guide, piano edits, track view, live session, transport and scale context. Theory guide checks 128 pitches times 4096 masks, all integer ratios for totals from 1 to 512, empty input and oversized totals. The executable path and local SDK launcher were checked. No new CI, installer, macOS or physical audio tests.

## 2026-12-27 — SDK conversion transactions and vocal selection hints

On `codex/track-inspector` after 67717a6, reviewed the 1.1.29 scope, guide, package extraction and vocal projections at `6cd49f4faa445822ec61a1b247a1bd70b5685dbe`. Some instrumental tracks require explicit trackIds. Built-in vocal exports now show track and voice IDs from the source or the SDK digest-checked score projection. Corrupt packages provide no hints. No changes to playback or default writers.

Windows Release rebuilt and embedded assets verified. `python tests/sdk_conversion.py --all-routes` completed 78 available conversion routes with the base interpreter and 87 with build/sdk129-vocal/Scripts/python.exe. Each saved a new file after preview and acceptance. Final CTest subset passed 8/8 including the SDK pin, conversion, OSTFP, overview, timeline, DSP fallback, opening a candidate and theory guide. Manual dialog interaction, third-party editors, macOS, CI and installers remain unverified. Use build/Start-SDK-129-Vocal.cmd locally for the optional conversion dependencies.

## 2026-12-27 — SDK 1.1.29 vocal conversion routes

On `codex/track-inspector` after e9d0a4e, checked SCOPE.json, developer guide, conversion_worker.py and examples/sdk/conversion-host/cases.json at `6cd49f4faa445822ec61a1b247a1bd70b5685dbe`. Preserve duplicate target identifiers with distinct menu labels. Core 6 VSQX 4 and USTX 0.6 now expose optional track exports alongside voices-v1. SVP 100 also shows the available track IDs. No change to live synthesis.

Windows x64 Release built. 10 targeted CTest checks passed. tests/sdk_conversion.py verified menu coverage with and without optional codecs (87 and 78 available routes). The additional environment used LibreSVIP 2.9.3, SoundFile 0.13.1, PyAV 16.0.1, NumPy 2.3.5 and ReportLab 4.4.10. Reopened all three vocal outputs and checked pitches and warning reports. A separate worker run with the executable's embedded assets saved a two-track, 16-note VSQX. Manual GUI testing, vendor editors, CI, installers and macOS remain unverified.

The optional local launcher build/Start-SDK-129-Vocal.cmd sets OSTF_SDK_CONVERSION_PYTHON to build/sdk129-vocal/Scripts/python.exe. The previous launcher and saved settings remain intact. On another machine set the variable to a trusted absolute Python path with the optional dependencies and run tests/sdk_conversion.py with that interpreter.

## 2026-12-27 — SDK 1.1.29 whole-song scale analysis

On `codex/track-inspector` after fb5b8ea, reviewed the pinned scope, developer guide and sdk/theory/check_plan.mjs at `6cd49f4faa445822ec61a1b247a1bd70b5685dbe`. Convert → SDK file conversion → SDK scale plan exports a read-only Core 6.0 or OSTFP 2.0 analysis. Studio reuses its pinned JS via a dedicated Node process. Set OSTF_SDK_NODE to an absolute trusted executable path. The local build/Start-SDK-129.cmd sets this variable. Keep interactive 5.x editing and Studio clip filtering unchanged. The SDK cannot analyze Clip Choices in this path.

Windows x64 Release built and 12 selected CTest checks passed with Node 24.24.0. Pin verification passed. tests/sdk_conversion.py exercised matching score and package reports, catalog assignment, disabled route, cancellation, stale input and invalid options with both Python environments. A separate worker process produced a JSON copy matching its preview. Manual GUI selection, macOS, CI and installers remain unverified.

## 2026-12-27 — OSTF SDK 1.1.29

Branch `codex/track-inspector`, based on `bcfcbec`. Reviewed the SDK scope, developer guide and examples at `sdk-v1.1.29` (`6cd49f4faa445822ec61a1b247a1bd70b5685dbe`). The pin check compared 63 files and verified four generated hashes. Bundle and TypeScript generator checks passed. See docs/SDK_REPLACEMENT_AUDIT.md for limits and opt-in dependencies.

Convert → SDK file conversion opens a separate file transaction. The SDK supplies capabilities and loss reports. The host requests acceptance, checks for stale data and publishes a new file exclusively. Tests cover successful conversions and refusals, including missing tempo. Native theory review, function labels, scope splitting and compatible scale additions now use SDK code. Preserve the interactive adviser and the existing voice renderer when proposals or playback differ.

Windows x64 Release in build-win-plugins built Studio and Scale Editor VST3. Of 52 selected CTest cases, 50 passed initially. Updated the stale OSTFP preview assertion to distinguish three source tracks and a global voicing lane. Fixed a command collision between local resource verification and DSP that also crashed the previous executable. Both failed tests passed on rerun. The final targeted UI run passed 8/8. Scale checks passed 7/7 after retaining the current plug-in for equal catalog priority and checking actual input and gradient theme values. The original Scale Editor reproduced both initial failures. Run `python tests/sdk_conversion.py` with and without optional codecs. The local codec environment passed all seven stereo targets at 48 kHz. The upstream pitch probes matched three PCM cases. The SDK singer check matched 44.1, 48 and 96 kHz plus two Studio VST3 master voices.

The local, untracked build/Start-SDK-129.cmd uses the official examples/sdk/offline-singing/clap/launch_studio.py from the tagged source and sets OSTF_SDK_PYTHON to build/sdk129-python/Scripts/python.exe. Saved writer settings take priority. Use --check to verify the launcher. For a fresh checkout supply a matching SDK tree and Python environment. Manual file chooser interaction, external vendor applications, physical audio devices, macOS, CI and installers remain unverified.

## 2026-12-27 — Clip memo placement

- Branch `codex/track-inspector` after `ad23a06`. Global, MIDI and audio clips reserve the visible left edge for their existing notebook action. Fit badges keep the right edge. Reviewed SDK scope and developer guide at 79bc4952583accfb0d1d65a9db8c9f11f8637ecc. Studio drawing and hit testing only, no SDK or file changes.
- Windows x64 Release OSTFStudio-MemoLeft passed six targeted CTests including cc_demo (scroll half a bar), guitar_takes, live_session, transport, track_view and vocal_piano. Inspected OSTF_TIMELINE_PNG. Narrow captions can truncate. macOS, packaging and CI unverified.

## 2026-12-27 — Japanese global track heading

- Branch `codex/track-inspector` after `631d0ce`. The Japanese arrangement group heading and demo variant now use グローバルトラック. Translation only, with no SDK boundary or format change. Reviewed SDK scope and developer guide at 79bc4952583accfb0d1d65a9db8c9f11f8637ecc.
- Windows x64 Release rebuilt OSTFStudioAssets and OSTFStudio-GlobalTracks. Verified both embedded strings and passed ostf_studio_languages and ostf_studio_cc_demo. Interactive Japanese UI, macOS, CI and packaging unverified.

## 2026-12-27 — Shared MIDI piano roll for chord voicings

- Branch `codex/track-inspector` after `49f6dd4`. Explicit chord lane and picker selections open the arrangement piano roll. A tool referencing a chord keeps its original edited part. Returning to a performed track restores the controller lane. The previous separate voicing painter and hit targets were removed.
- Reviewed official SDK scope and developer guide at 79bc4952583accfb0d1d65a9db8c9f11f8637ecc and the pinned OSTF 3.5.0 voicing schema. Studio maps ordered pitches and optional velocities to full-span grid notes with transient IDs. Edits use changeGlobalEvents and existing score history. No new format fields or playback tracks.
- Regression fixture `examples/demo-songs/blue-hour-waltz-shared-gm.ostfp`. Run ostf_studio_cc_demo with OSTF_CHORD_ROLL_PNG for a screenshot. The first Dm7 starts at 100% locally and 97% across performed parts. Raising the top voice one semitone yields 75% locally with unchanged aggregate. Also check velocity drag, save and reopen, undo, edge drag, add and remove, then return to CC 11. Run ostf_studio_track_tools for take selection with a chord reference.

- Windows x64 Release in build-win-plugins with TargetName=OSTFStudio-ChordRoll passed all 13 targeted CTests, including the controller restoration and tool selection regressions. Inspected the rendered roll screenshot. macOS, CI, packaging and hardware playback remain unverified.

## 2026-12-27 — Syllable headers and audition level

- Branch `codex/track-inspector` after `7953245`. The pronunciation and written headers use their own sorted half-open cells when painting and invalidating on cursor changes. Paper Lantern Replies is the vocal fixture. Use OSTF_LYRIC_HEADER_PNG for a transition within one written lyric.
- Authored global lanes have independent post-FX audition volume with a one-block ramp. The left endpoint mutes, double-click restores unity. This is a transient monitor-only control. Reviewed SDK scope and developer guide at 79bc4952583accfb0d1d65a9db8c9f11f8637ecc. Existing Studio projection and host audio mix only. No format or SDK changes.
- Windows x64 Release target OSTFStudio-LyricMonitor in build-win-plugins. All 13 targeted CTests and --vocal-track-smoke with Paper Lantern Replies passed. Inspected the lyric header and chord volume screenshots. macOS, CI, hardware playback and packaging unverified.

## 2026-12-27 — Chord voicing edits and independent fit

- Branch `codex/track-inspector` after `29c637d`. Expand Chords for horizontal pitch lines. Drag an existing pitch vertically or drag its individual velocity handle. Command/Ctrl-drag adjusts velocity on the note. Chord timing remains fixed. Unspecified velocity displays as 96. The local badge only scores pitches in the current voicing. The timeline badge excludes them.
- Reviewed SDK 1.1.28 at `79bc4952583accfb0d1d65a9db8c9f11f8637ecc`, the pinned voicing schema and the Blue Hour Waltz demo. Use the existing pitches and positional velocities including nulls, Studio changeGlobalEvents, score validation and history. No format change. cc_demo exercises velocity editing, package reload, undo and pitch changes with separate fit checks. Set OSTF_VOICING_PREVIEW_PNG for the expanded lane.
- Windows x64 Release target OSTFStudio-VoicingEdit in build-win-plugins. All 13 targeted CTests passed. Verified the expanded Dm7 snapshot with 97% aggregate and 100% voicing fit. macOS, CI, packaging and individual tool interpretation of velocities unverified.

## 2026-12-27 — Chord lane and derived theory views

- Branch `codex/track-inspector` after `852aef1`. Chord selection opens a read-only roll of authored voicing pitches next to the progression. The projected analysis index remains for older sessions but has no arrangement row or mixer strip. Legacy voicing tool slots load on Chords. Degree and function have clip information and notes only. The audition route runs only in monitor mode.
- Reviewed SDK 1.1.28 at `79bc4952583accfb0d1d65a9db8c9f11f8637ecc`, existing OstfpPreview projection and both OSTF and OSTFP examples. Paper Lantern Replies has 9 tracks and 55 voiced chords, Blue Hour Waltz has 7 tracks and 127 voiced chords. Neither project relies on a Studio voicing strip. No demo, schema, SDK or writer changes.
- Windows x64 Release target OSTFStudio-ChordLane in build-win-plugins. All 13 targeted CTests passed. Verified both snapshots after rebuilding the theory clip card and test. Use OSTF_CHORD_ROLL_PNG and OSTF_EXPANDED_PNG with the cc_demo test for inspector snapshots. Hardware playback, third-party devices, CI, packaging and macOS unverified.

## 2026-12-27 — Global lane audition

- Branch `codex/track-inspector` after `01a66d0`. Select a global header or clip, pick an instrument and add FX. Audition in the Scale Editor tool. Test with another lane, change the selected MIDI track, reorder or bypass FX, then clear the instrument to hear the tool directly through the lane's FX.
- Reviewed SDK 1.1.28 at `79bc4952583accfb0d1d65a9db8c9f11f8637ecc`, the 5.4.0 production 0.7 channel schema and Scale Editor's trackAudition implementation. Studio uses the existing scaleAudition capability. No writer changes. Devices are transient. SDK main chat added a local candidate hostExtensions example in `examples/sdk/global-lane-audition.py`. Review released SDK compatibility and recovery of missing plug-ins before adding persistence.
- Local Windows x64 Release build in `build-win-plugins` with TargetName=OSTFStudio-GlobalAudio. All 13 targeted CTests passed, including transport and cc_demo for the two-lane render and inspector checks. Bundled tools browser passed. Native tools stalled once after the suite, then passed standalone in 6 seconds. The stalled process was terminated. Cause unknown. Hardware playback, third-party editor interaction, macOS, CI and packaging unverified.

## 2026-12-26 — Scroll notes with inspector modules

- Branch `codex/track-inspector` after `9097f5f`. The inspector owns the note data. InspectorStack positions its preview directly after the final module, without reducing the viewport. SongBasicsPanel shows Project memo beside Details. The clip memo toggle and View menu command retain their existing behavior.
- Reviewed SDK 1.1.28 scope and developer guide at `79bc4952583accfb0d1d65a9db8c9f11f8637ecc`. UI only. No SDK boundary, score or package changes.
- Windows Release `OSTFStudio-Memo.exe` passed 11 targeted CTests and --project-notes-smoke. Verified the button beside Details, unchanged clip visibility, OSTFP persistence and the preview immediately after Tools in the scrolling inspector. CI, macOS and packaging unverified.

## 2026-12-26 — Inspector preview and menu bar layout

- Branch `codex/track-inspector` after `bef1dc5`. ProjectNotesPane owns its open button even when MainComponent places it beside the track title or after Help. The inspector preview stays below its scrolling controls. The menu bar carries the project notebook action, status and CPU/RAM meters. Removing the footer returns 26 logical pixels to workspaceBounds.
- Reviewed SDK 1.1.28 scope and developer guide at `79bc4952583accfb0d1d65a9db8c9f11f8637ecc`. This change touches JUCE layout only. No SDK, score or project data changes.
- Windows build uses `OSTFStudio-Layout.exe` to avoid overwriting the running notebook build. All 11 targeted CTests and --project-notes-smoke passed, including the 680 × 550 layout and opening the project notebook directly from its icon. Checked the bottom preview and right-aligned status in the rendered take view. CI, macOS and packaging remain unverified.

## 2026-12-26 — Inspector and project notebooks

- Branch `codex/track-inspector` after `c3ba349`. The notebook icon beside the inspector title opens ProjectNotesPane. Only nonblank notes reserve a preview area. Changing targets rebinds the notebook. View → Project notes keeps the existing project editor and shows a filled icon for a nonempty document. Markdown edits mark session changes without invalidating frozen audio.
- Reviewed SDK 1.1.28 scope and developer guide at `79bc4952583accfb0d1d65a9db8c9f11f8637ecc`. No portable score, SDK or normative package changes. The existing Studio objectMemos map now recognizes track, global, lyrics, voicing and output keys. Takes use track/group/comp identity, and project notes retain Production notes. Imported sessions keep the existing canEditLaneMemos restrictions. Save as OSTFP.
- Local Windows Release executable `OSTFStudio-Notes.exe`. 11 targeted CTests passed including cc_demo, guitar_takes and track_view. The separate --project-notes-smoke passed via the View menu. Verified the rendered filled and empty icons, checklist preview, and OSTFP round trip for track, take, clip and project notes. CI, macOS, packaging and hardware verification are separate and have not run.

## 2026-12-26 — Direct timeline entry

- Branch `codex/track-inspector`, based on `7874aed`. In selection mode double-click the header value at the playhead. Source events, song defaults and lyric targets stay fixed while typing. Degree and harmonic function remain derived and read-only. Written phrases and sung notes edit separately. Empty cells need a sounding unassigned note for new lyrics. Shared note alignments retain the existing safety checks. The seven scale modes come from SongBasicsPanel.
- Reviewed SDK 1.1.28 scope and developer guide at `79bc4952583accfb0d1d65a9db8c9f11f8637ecc`. Studio maps source ticks through its existing score editor. Written text updates the existing phrase by ID and preserves its timing, unit data and alignments. No new document fields, writer version or SDK dependency. Regression fixtures include Blue Hour Waltz (Shared GM) and Paper Lantern Replies.
- Windows Release executable `OSTFStudio-Input.exe` is separate from the running merged build. The Release build passed 9/9 targeted CTests (cc_demo, vocal_piano, track_view, theory_guide, languages, transport, guitar_takes, live_session and piano_edits). Test with the normal OSTFStudio target on a fresh build. CI, packaging, real IME interaction, hardware and macOS remain unverified.

## 2026-12-26 — Integrate menu and tool branches

- Branch `codex/track-inspector` integrates `7b678ee` into `e89cd5c`, including `f11638a` and `5bbe00e`. Preserve the inspector, per-lane tools, take selection and output analysis. File retains project operations, Convert owns external formats and printing, Edit owns song information and transposition. Mode is removed. View opens project notes separately.
- Reviewed SDK 1.1.28 at `79bc4952583accfb0d1d65a9db8c9f11f8637ecc`. Retain range and frame inspection and the SDK review-source reader. Check interchange original extensions against media types before extraction. No new format contract.
- Windows validation uses the existing Release tree with the separate executable `OSTFStudio-Merged.exe`. On a fresh build use the normal OSTFStudio target and run the track_view, project_generator, track_tools and SDK tests. All 21 targeted app cases and 32 SDK/fixture cases passed across runs including corrected reruns. Last rebuild reran track_view, flagship_browser and track_tools. Native tools, bundled tool browser, project notes and sequence plan passed separately. CI, packaging, macOS and hardware checks remain unverified for this merge.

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
## OSTF SDK 1.1.28

The SDK compatibility branch pins release `sdk-v1.1.28` at `79bc4952583accfb0d1d65a9db8c9f11f8637ecc`. The regenerated Tools bundle keeps Note Split's new upstream ID-list validator with its caller. OSTFP 2.0 readiness shows original-source tempo and meter changes when it verifies a production package, with exact BPM ratios and authored beat groups. The report uses the existing SDK package validation and makes no project edits. [Integration review](docs/SDK_REPLACEMENT_AUDIT.md#sdk-1128-review)

Windows x64 Release built the standalone application, Studio VST3 and reader tests. All 16 targeted CTests passed, including both Note Split checks. Three standalone readiness smoke paths passed. The verified-source comparison matched 52 files and reproduced three generated SDK artifacts. The generated JavaScript passed valid and malformed split-ID cases and capability negotiation, and the bundled Python reader preserved an exact 90.125 BPM ratio and a grouped 5/8 meter. macOS, external VST3 hosts and physical audio output were outside the verification.

## OSTF SDK 1.1.27

The follow-up exposes the SDK's saved `onUnavailable` policy in the restore check and clears the old result when the device selection changes. The check displays the policy and findings in a read-only field. Windows x64 Release standalone and Studio VST3 built. Six targeted CTests and the three standalone readiness smoke paths passed. The updated smoke test exercises the no-matching-plug-in response and checks that the saved policy is shown. The first run against the rebuilt executable timed out while the VST3 build was active. A rerun with the same executable passed. The upstream pin check verified 52 source and fixture files and three generated files. macOS, external VST3 hosts and physical audio output remain unverified.

The SDK compatibility branch pins SDK 1.1.27 at `3c0c143b745afa5e3158a67bd0100c90a3409611`. The OSTFP 2.0 readiness dialog lists saved native devices after package validation and can assess deliberately supplied receiving-host renderer information. The SDK checks the saved device, bound state and reviewed archive. A match still requires actual state application and verification in the receiving host. The Studio action only reports the assessment. [Integration review](docs/SDK_REPLACEMENT_AUDIT.md#sdk-1127-review)

Windows x64 Release built the standalone application, Studio VST3 and reader tests. All 11 targeted CTests passed, including the pin, existing score and package readers, the writer, offline DSP and match, absence and ID mismatch checks using the official retained-preset package. The pin check reproduced three generated artifacts and checked 52 upstream files. Three standalone smoke tests passed for the restore-check dialog, regular readiness and rejected-archive diagnostics. macOS, external VST3 hosts, plug-in state application and physical audio were outside this verification.

## OSTF SDK 1.1.25 rejected OSTFP diagnostics

When native OSTFP 2.0 loading rejects an invalid Manifest, Studio retains that exact bounded archive for diagnostic review. If the SDK Python runtime is configured, the readiness window shows the SDK opening findings without loading the project or offering save and audition actions. The regression checks an undeclared binding target, the rejected archive identity and the independently verified Score result. [Integration review](docs/SDK_REPLACEMENT_AUDIT.md#sdk-1125-review)

Windows x64 Release built the standalone application and VST3. Seven targeted CTests passed. Windows standalone smoke passed for an invalid Manifest that triggers the read-only report and for both existing overview paths. macOS, external VST3 hosting and physical audio output were outside the verification.

## OSTF SDK 1.1.25 retained WAV extraction

The OSTFP 2.0 readiness dialog offers **Save stored WAV** for alternatives with an SDK-verified WAV binding. Saving uses `validate_edition_ostfp` with the user-selected assets, then the same SDK resource resolution and checked output writer as the existing fallback tool. The regression compares the extracted WAV with the official retained-preset fixture byte for byte and covers missing and mismatched assets and a destination that aliases a supplied file. [Integration review](docs/SDK_REPLACEMENT_AUDIT.md#sdk-1125-review)

Windows x64 Release built standalone and VST3. Seven targeted CTests passed, and three standalone dialog smoke tests verified the save action's availability and the existing readiness and external-asset screens. The OS save chooser, external VST3 hosts, physical audio output and macOS were outside these checks.

## OSTF SDK 1.1.25 retained audio readiness

The OSTFP 2.0 readiness dialog shows the SDK's retained audio candidates for the reviewed package, including asset binding status, DSP graph, device and saved playback region IDs. The test uses the official 1.1.25 retained-preset fixture before and after supplying its required preset. The SDK continues to require a separate preview check even when it reports a bound candidate. [Integration review](docs/SDK_REPLACEMENT_AUDIT.md#sdk-1125-review)

Windows x64 Release built standalone and VST3. Seven targeted CTests passed, including the retained-preset coverage and the existing offline DSP workflow. The Windows standalone readiness and external-asset window smoke checks passed. macOS, live VST3 hosting and physical audio output were outside this verification.

## OSTF SDK 1.1.25 external asset recovery

The OSTFP 2.0 readiness dialog lets users select a local file for each declared external asset. Each change reruns the SDK check on the already-open archive and the supplied file snapshots. The assignments exist for the life of that dialog. The report lists confirmed assets when the SDK can open the package, and identifies missing or mismatched assets when it cannot. This path uses the SDK worker's bounded local file staging. [Integration review](docs/SDK_REPLACEMENT_AUDIT.md#sdk-1125-review)

Seven targeted Windows CTests passed, including the two-asset recovery, pin, legacy reader, project opening and offline DSP regressions. Standalone smoke passed for the missing-asset dialog and its controls, the ordinary readiness dialog and the existing external-file verifier. The chooser itself was outside the automated UI test. macOS, live VST3 hosting, installers and physical audio output were outside this check.

## OSTF SDK 1.1.25

The SDK compatibility branch pins the released 1.1.25 revision `10504ad28343111a0c282a276f7ffee9c1fba4e1`. The package readiness report shows separate verified-score and full-package results and the Manifest locations of invalid bindings. The offline DSP worker uses the new invocation preflight before reading its staged PCM. The Keys 0.24.0 release and the Notation preview were reviewed for compatibility. [Integration decisions](docs/SDK_REPLACEMENT_AUDIT.md#sdk-1125-review)

The pin check compared 52 files with upstream and regenerated all three bundles byte for byte. Windows x64 Release built the standalone, VST3 and reader test executable. Eleven targeted CTests passed, including package readiness, legacy readers, score and package writers, Lite exchange, phrase and WAV note placement, and offline DSP with main-only and sidechain WAVs. Standalone smoke passed for package readiness, session parts and external assets. macOS, a VST3 host, physical audio output and installers were outside this check.

## OSTF SDK 1.1.0 OSTFP readiness

The OSTFP 2.0 overview runs the pinned SDK's `preflight_edition_ostfp` on the already-open archive. It verifies the original byte length and SHA-256, presents six operation statuses and shows required external-asset blockers without fetching them. The read-only report leaves the audio-model inspector and OSTFP 1.4 flow intact. Repeat with `ctest -C Release -R ostf_studio_sdk_package_readiness` and standalone `--sdk-timeline-smoke tests/fixtures/sdk/prepared-route.candidate.ostfp --package-readiness`. [Integration review](docs/SDK_REPLACEMENT_AUDIT.md#sdk-110-review)

The SDK pin check matched 50 upstream files and three generated files against the release. Windows x64 Release built the standalone, VST3 and reader test targets. Nine targeted CTests passed, covering package and Core 5.2 readers, overview, readiness, open-project, writer, performance tools and WAV note alignment. The standalone smoke passed for readiness and the existing band-rehearsal Session parts dialog. macOS, live VST3 hosting, installer packaging and physical audio output were outside this verification.

## OSTF SDK 1.1.0 WAV note alignment

The standalone Core 6.0 overview can align WAV note-candidate reports to an enabled empty melodic clip without take groups. The user selects the source tick of frame zero, the snap grid and a destination clip. The SDK example returns exact rational endpoints and stages the rounded notes in a verified copy. Studio shows both ranges before the existing save-copy flow writes a file. The official MIT example is reproduced in the Python bundle from `sdk-v1.1.0` at `55fd568e7f1d0cad7e1584598174624601565656`. The worker and score preview protect the input score, report and existing destination. The pin check verified 50 upstream files and three generated SDK files and reproduced the Python ZIP. Eight targeted Windows CTests passed, including the focused rerun for exact alignment across a tempo change, staged score preservation, SDK phrase and note-window review, and legacy readers. Windows x64 Release built the standalone, VST3 and reader test targets. The final standalone includes the updated Japanese labels and passed the alignment menu and existing Core note-window smoke tests. macOS and physical audio devices were not exercised. [Sample procedure](tests/fixtures/sdk/README.md) · [Integration review](docs/SDK_REPLACEMENT_AUDIT.md#sdk-110-review)

## OSTF SDK 1.1.0 offline sidechain WAV rendering

**Expression and Portable DSP → Render a WAV…** can select a second WAV for a declared detector port in a saved Portable DSP graph. Required ports always prompt for the detector. Optional ports retain main-only rendering and allow a detector file explicitly. The adapter checks matching sample rates and frame counts without resampling. SDK 1.1.0 at `55fd568e7f1d0cad7e1584598174624601565656` checks port width, route and DSP topology. The original input files and any previous output are protected on refusal. The comparison fixture uses the official compressor and the SDK 1.1 unity mono-to-stereo detector matrix in both package editions. The real-time host remains on its existing implementation. Windows x64 Release built the standalone application, Studio VST3 and reader tests. The pin checker verified 49 upstream files and three generated SDK files. macOS and hardware playback were not exercised. The focused Windows check passed both package editions, including the missing detector, wrong port, width and clock refusals and destination alias protection. All five targeted CTests passed after the full rerun, including the existing main-only renderer and the new sidechain cases. The standalone sidechain selector and retained DSP fallback smoke tests passed. For `--sdk-timeline-smoke <project> --dsp-sidechain`, use the test detector graph followed by a copy with an optional detector and a copy with its detector branch removed. [Integration coverage](docs/SDK_REPLACEMENT_AUDIT.md#sdk-110-review)

## OSTF SDK 1.1.0 local external asset verification

The SDK-compatibility worktree retains the verified SDK 1.1.0 pin at `55fd568e7f1d0cad7e1584598174624601565656`. **Verify project resources…** can list validated external asset declarations and verify a selected local file through the C++ preflight. This path works independently of the Python process and can verify one asset while other required assets are unresolved. The verification operates on the opened archive snapshot and selected bytes only. Existing comparison reports remain available with Python. Windows x64 Release built the standalone application, Studio VST3, and reader tests. All five targeted CTests passed, covering the native overview, older score and package compatibility, SDK pin, and existing performance tools. macOS and audio hardware were not tested. Two Windows UI smoke tests covered the external asset menu with an available Python and a required external asset with no configured Python. [Scope and regression inputs](docs/SDK_REPLACEMENT_AUDIT.md#sdk-110-review)

## OSTF SDK 1.1.0

The `codex/sdk-1-compatibility` worktree advances the SDK pin to the verified release tag `sdk-v1.1.0` at `55fd568e7f1d0cad7e1584598174624601565656`. The OSTFP overview reports the SDK's unresolved required and optional external assets against the opened archive. Audio model and comps reports use the new shared scope for velocity, scale and note split companion review. Opening the overview only reads local archive bytes. The existing explicit file verification and copy workflows remain available. [Operation review](docs/SDK_REPLACEMENT_AUDIT.md#sdk-110-review)

The Windows x64 Release standalone, Studio VST3 and reader test targets built successfully in the existing `build-tools/sdk-native` CMake tree. The standalone application is `build-tools/sdk-native/OSTFStudio_artefacts/Release/OSTF Studio.exe`. The upstream check verified 48 source and fixture files and reproduced all three generated SDK bundles. All 13 targeted CTests passed, covering the SDK pin, native overview, Core 5.2 and OSTFP compatibility, SDK proposals, saved copies, project exchange, PCM comparison and offline Portable DSP. The final reader also passed the overview regression and the shared Tools scope checks for score-only, Expression and Core 6.0 packages. The standalone SDK timeline, external asset and retained DSP fallback UI smoke tests passed on Windows. macOS, installers and physical audio hardware were outside this run.

## SDK interoperability proposal and Portable DSP verification

Reviewed the official SDK 1.0.0 scope and documented host-neutral changes for SDK maintainers in [OSTF SDK development proposal](docs/OSTF_SDK_INTEROPERABILITY_PROPOSAL.ja.md). The existing workflow renders supported embedded graphs to WAV using the SDK worker. Windows x64 `ostf_studio_sdk_performance_tools` passed on the `d671068` Release build. No code changes were required for the proposal.

## OSTF SDK 1.0.0 project phrase copies and recording review

Continued on `codex/sdk-1-compatibility` from `17dfd42` at SDK pin `0d7d58bb822507a17709f91014c26ff0ed403e3e`. The overview now uses `materialize_ostfp_phrase_candidate` for Core 6.0 inside OSTFP 2.0, using the archive identity and the explicitly selected clip request. SDK companion-review refusals leave the destination intact. MusicXML repeats with supported bound native PCM recordings show the SDK review of recording identities, visit ticks and exact source frames before saving. The SDK still refuses unsupported recording modes or project bindings for new edits. Matching repeat plans retain byte-identical copies.

The Windows x64 Release preview is `build-tools/sdk-1-ostfp-preview/OSTF Studio.exe`. The native-tool, project-generator and both browser smoke checks passed. All 19 targeted CTests passed. The SDK manifest verified 48 upstream files and three generated files. The targeted native tests verified the official routed phrase package identity, refusal of a companion requiring separate review, exact recorded-source review, preserved WAV bytes, and byte-identical reuse. macOS, installer packages and physical audio hardware were outside this run.

## OSTF SDK 1.0.0 offline phrases and pinned score resources

Continued on `codex/sdk-1-compatibility` from `b85ae48` at SDK pin `0d7d58bb822507a17709f91014c26ff0ed403e3e`. The overview stages an offline phrase for three explicitly selected, SDK-eligible clips in a standalone resource-free Core 6.0 score. The staged result is reviewed before saving and the editable Sequence Generator retains its own takes and playback. Core 5.4 exchange copies can now reuse pinned local relative resources under the score directory. The worker checks the bytes through the SDK. A separate output beside the source preserves relative URI resolution. An output that names or aliases a resource is refused.

The Windows x64 Release preview is `build-tools/sdk-1-phrase-preview/OSTF Studio.exe`. Its native tool, project generator and two browser smoke checks passed. All 20 targeted CTests passed, including the official phrase output identity, selected clip isolation, duplicate request rejection, pinned resource hash mismatch, path escape and destination alias refusal, and existing MusicXML and writer workflows. The SDK manifest verified 46 upstream files and three generated files. macOS, installer packages and physical audio hardware were outside this run.

## OSTF SDK 1.0.0 MusicXML playback copies

Continued on `codex/sdk-1-compatibility` from `0317cf0`. The score overview can stage a MusicXML opening tempo in a standalone Core 6.0 score and finite repeat plans in Core 6.0 or OSTFP 2.0. Repeat import takes the official JSON measure map. The worker uses strict SDK staging, then Studio checks the returned bytes and reopens the candidate before showing the copy confirmation. The existing MusicXML import still creates editable Studio arrangements. Standalone scores declaring resources and package recordings requiring a separate review remain outside the copy workflow.

The Windows x64 Release preview is `build-tools/sdk-1-musicxml-preview/OSTF Studio.exe`. Its native tool, project generator and two browser smoke checks passed. The vendor manifest verified 44 upstream files and three generated files. All 18 targeted CTests passed. The MusicXML native regression exercises tempo insertion alongside a later tempo, repeat plans in both file formats, strict refusal, and source and destination preservation. macOS, installer packages and physical audio hardware were outside this run.

## OSTF SDK 1.0.0 score copies and source-frame positions

Continued on `codex/sdk-1-compatibility` from `20a83e5` with the official SDK 1.0.0 pin unchanged. A standalone Core 5.4 score with no resources can be saved as a Core 6.0 exchange copy from the existing overview. The SDK migration runs after any staged edits. Resource-bearing scores require a separate binding workflow. The note timeline uses the SDK’s decimal clock on the background song worker, with a debounced selection and the existing overview calculation as the immediate display and fallback.

The Windows x64 Release preview is `build-tools/sdk-1-score-copy-preview/OSTF Studio.exe`. Its native tool, project generator and both browser smoke checks passed. All 20 targeted CTests passed, covering Core 6.0 copy, resource and source-preservation checks, fractional sample positions, legacy readers, SDK writer paths and timeline UI. The vendor manifest verified 39 upstream files and three generated files. macOS, installer packages and physical audio hardware were outside this run.

## OSTF SDK 1.0.0

Branch `codex/sdk-1-compatibility` updates the committed SDK sources and generated bundles to the `sdk-v1.0.0` tag at `0d7d58bb822507a17709f91014c26ff0ed403e3e`. Package diagnostics run the edition-specific SDK validator. Lite export now reads the candidate and report from the SDK result API and honors existing loss approvals. The [SDK audit](docs/SDK_REPLACEMENT_AUDIT.md#sdk-100-review) records all nine stable operation groups and their integration boundaries.

The Windows x64 Release preview is `build-tools/sdk-1-preview/OSTF Studio.exe`. The staged app passed the native-tool, project-generator, bundled-tool browser and stock browser smoke checks. The first Windows regression run passed 37 of 39 CTests. It identified a Lite worker import and an embedded proposal byte-limit dependency. The final rebuild passed 11 targeted CTests, including both corrected tests, earlier OSTF readers, DAWproject exchange and localization. Across the runs 47 distinct CTests passed. The upstream manifest verified 39 files and three generated bundles. The build used the persistent `build-tools/sdk-native` tree. Verify the vendor manifest, Python ZIP and JavaScript modules using the checks in the [SDK integration guide](third_party/ostf-sdk/README.md). macOS, installer packages and physical audio hardware were outside this run.

## Sequence Generator phrase controls and one initial take

Continued from d0c93cb on codex/sequence-arranger-workspace. The AMXD right-hand editor's section role, phrase contour transforms, density above 100%, register limits, voicing, passing tones, phase reset, independent cycles, ending logic and candidate comparison now have Studio implementations. The standalone generator uses Studio's section labels and meter-aware source-tick bar starts. It has a bounded deterministic candidate search and retains its existing chord and timing validation. Some exact genre strategy engines, controller lanes, and the original editor's additional advanced lock rules remain unported.

Generation updates the selected take. A project without native alternatives starts with its current MIDI as one take. Empty placeholders only exist in the editor and create no main timeline take. An explicitly added alternative is materialized when it receives notes. Comparison candidates are audition-only until used. Existing native alternatives remain available and production adoption requires at least two saved choices. The SDK 0.12.0 (3c4a1cd) scope, developer guide and note/take interfaces were reviewed. Studio reuses the editable Core 5.1/5.2 validation, exact-range comp model and DAW transport; the released saved-score APIs do not author this editable baseline.

The Windows x64 Release preview is build-tools/sequence-phrase-preview/OSTF Studio.exe. Four staged application smokes and 15 targeted CTests passed. The native smoke verifies a single initial take on both populated and empty MIDI sections, unchanged score bytes for comparison and empty placeholders, working audition, materialization of added takes only after notes are present, adoption with two choices, and reopening of saved alternatives. The initial UI snapshot is build-tools/sequence-phrase-preview/sequence-generator-initial.png. macOS and package builds were not verified.

## Sequence Generator production takes and DAW audition

Continued from 1f41d46 on codex/sequence-arranger-workspace. In the original AMXD, Bank deletion and selecting the OSTF Bank are separate operations. The Studio port now writes every generated candidate as a native per-section take during generation and records the full batch as one undoable edit. The production button changes the existing active comp; creating, auditioning, or deleting an inactive take does not change that comp. Deletion is confirmed and limited to a private source/output pair without surviving score references. Choose another production take before deleting the active one.

Section and whole-song audition support both the sequence alone and the full Studio mixer. The latter uses a temporary comp projection and the normal DAW transport with an exact source-tick playback range. Both scopes can loop. The source score and production choices are unchanged by playback. The AMXD-inspired Timing Scatter creates an additional take, with a separate strength control and seeded shifts that preserve onset groups and existing gates. The reference AMXD's Live transfer and performance controller lanes are outside this work.

Reviewed the SDK 0.12.0 (3c4a1cd) developer guide, take validator, and source note-window contract. The released APIs inspect and validate saved Core 5.4/6.0 data. Studio uses its existing editable Core 5.1/5.2 path with schema validation for committed comp changes. There are no new OSTF fields or SDK dependencies.

The Windows x64 Release preview is build-tools/sequence-production-preview/OSTF Studio.exe. Four staged application smokes and 15 targeted CTests passed on the final build. The native tool smoke verifies batch take creation, production adoption, inactive deletion and undo, reopening the score, preserving the original with Timing Scatter, sequence-only section/song playback, DAW mix section/song playback, and section stop/loop boundaries. The screenshot is build-tools/sequence-production-preview/sequence-generator.png. macOS and package builds were not verified.

## Sequence Generator explicit takes and piano-roll edits

Continued from 8ea0ab6 on codex/sequence-arranger-workspace. The original AMXD makes slot selection and official OSTF adoption separate, and supports piano-roll draw, drag and delete. Studio now exposes creating a blank take, duplicating an existing performance, previewing, and adopting from a dedicated take row. Empty and duplicate takes start inactive. Double-click draws, dragging moves with the current subdivision, and right-click deletes. The saved take is edited in place with undo, while editing the arrangement view or a candidate creates a draft. Whole-section take ownership and existing clip boundaries still govern native edits. Performance CC, bend and aftertouch lanes and the original genre-specific strategy engines remain outside this change.

Reviewed the SDK 0.12.0 (3c4a1cd) release, developer guide and source-tick and comp contracts. The released saved-score note query and take audit do not provide in-memory Core 5.1/5.2 authoring. Studio reuses its validated comp edit, copy and note-link synchronization; the SDK pin and score format remain unchanged.

The Windows x64 Release preview is build-tools/sequence-takes-preview/OSTF Studio.exe. Four staged application smokes and fifteen targeted CTests passed, including the shared piano editor and guitar take regressions. The Sequence Generator smoke creates an empty take, inserts and moves a note, duplicates the take, deletes the original note, and confirms the duplicate and current arrangement remain intact. The staged editor snapshot is build-tools/sequence-takes-preview/sequence-generator.png. macOS and installers were not verified.

## Sequence Generator track notes and banks

Continued from 615afc8 on codex/sequence-arranger-workspace. The original AMXD loads existing section notes into Bank A, separates the viewed Bank from the official OSTF Bank, and keeps alternatives per section. Studio shows the owning track's arrangement at open and lists exact-section native takes as lettered bank tabs. An idea can be saved inactive or saved and immediately selected for the arrangement in a single undoable edit. The source comp is retained. Auditioning an alternative changes only the temporary playback projection. Variation, octave voicing and ending resolution can start from the track's existing notes. Legacy Studio take authoring restrictions and native exact-section group bounds still apply.

Reviewed OSTF SDK 0.12.0 (3c4a1cd), scope, developer guide and note/take APIs. Its source note window reads standalone Core 6.0 with the saved comp, and take validation targets Core 5.4/6.0. This editor requires transient projections and immediate writes to editable Core 5.1/5.2. It reuses Studio's version-validated editor and comp projection and adds no format fields or SDK dependency.

The Windows x64 Release preview is build-tools/sequence-banks-preview/OSTF Studio.exe. Four staged application smokes and twelve targeted CTests passed. The native tool smoke verifies opening existing MIDI, bank save and activation, alternate audition without a score change, bank persistence on reopen, variation, and undo. The editor snapshot is build-tools/sequence-banks-preview/sequence-generator.png. macOS and installers were not verified. Direct piano-roll editing and the AMXD performance MIDI lanes remain unported.

## Sequence Generator arrangement workspace

Reworked the original AMXD generation-side layout around section tabs, transport, candidates, a piano roll above the generator, and Shape, Musical, and Advanced pages. Each section retains its own active idea. Whole-song preview schedules selected ideas at their original source ticks through the owning track instrument. Loop and follow apply to private audition. The Shape page provides editable five-point contours for density and velocity.

Reviewed the SDK 0.12.0 (3c4a1cd) scope and Core Visit Note Window example. That operation reads saved visit data. This preview plays in-memory candidates against the editable Studio timeline using the existing tempo and audition APIs. Validated OSTF 5.1/5.2 take creation continues through the existing transaction. No format or pin change was required.

The Windows x64 Release preview is build-tools/sequence-workspace-preview/OSTF Studio.exe (source worktree baseline b1a47aa). Four staged application smokes and twelve targeted CTests passed. The native tool smoke covers candidate retention across section tabs, whole-song audition through the staged FM Synth, switching sections during playback, whole-song generation, and inactive take insertion with undo. The editor snapshot is build-tools/sequence-workspace-preview/sequence-generator.png. macOS and installers were not verified.

## Sequence Generator

This built-in pitched-track tool is the first Studio port of the generation side of OSTF Sequence Arranger v1.1. The supplied AMXD embeds a compressed HTML editor. Its PITCH_DNA and RHYTHM_DNA tables and generic pattern generator informed the thirteen pitch patterns, ten rhythms, five modes, phrase shapes and local comparison. Studio owns section and chord context, audition, candidate lifetime and take insertion. The original per-genre strategy engines, editable shape-point graph and performance CC, bend and aftertouch lanes are outside this first implementation. The original Live device transfer and document editor are outside the Studio design.

Reviewed SDK 0.12.0 (3c4a1cd) scope, developer guide and candidate MIDI Take Group validation examples. This branch edits OSTF 5.1/5.2 on a copy using its existing versioned take and note validators. The public scoped proposal examples do not provide Studio's inactive-take insertion plus local instrument audition as one operation over that baseline. No new OSTF format fields or SDK dependency were introduced.

The Windows x64 Release preview is build-tools/sequence-generator-preview/OSTF Studio.exe. Four staged application smokes and twelve CTests passed. The native tool smoke opens the editor in an untitled score with no genre, loads Neon Platforms, clicks Generate 4 ideas, renders the draft via the staged FM Synth, commits an inactive take and checks its note count, undoes the edit byte-for-byte and rejects a stale candidate. The standalone generation check covers deterministic seeds, chord boundaries, gaps, MIDI bounds, variation and overlapping same-pitch notes. All ten rhythm masks match the supplied AMXD. macOS and installers have not been verified.

## OSTF Tools shared control appearance

Continued from 4731ff4 on codex/visual-mic-prototype. Native tools and the plug-in browser share Studio finish colors for buttons, drop-down menus and input fields. Scale Editor and the three learning guides use those colors in their embedded WebViews. The CAGED selector exposes its expanded state to assistive technology and the common stylesheet.

Reviewed SDK 0.12.0 (3c4a1cd), its scope and developer guide. The change is local to presentation and does not require a new SDK API, score proposal or format revision.

Chromium checks passed for the three learning guides and Scale Editor workspace. They verify shared button, selector and input states, theme token changes, and preservation of diagram styling. The staged Windows x64 Release preview is build-tools/ostf-tools-design-preview/OSTF Studio.exe. The executable matches the build artifact and embeds the current stylesheet. Four staged application smokes and eleven targeted CTests passed. The standalone Scale Editor VST3 embeds the same stylesheet, ships in the preview folder and passed the hosted resize test. macOS and installers were not verified.

## Learning guides audit and public catalogue

Continued from 9c4bed8 on codex/visual-mic-prototype. Re-ran the three original AMXD comparisons for Scale Guide, CAGED Guitar Chord Scale Guide and Chord Voicing Guide. The shared native editor now marks the session after a real study-preference change. Initial page hydration and repeated identical state do not issue an edit notification. The learning host cancels the owning slot’s audition when its track or instrument becomes unavailable, including an instrument bypass. The settings notification affects neither the score edit history nor the frozen-track status.

Reviewed SDK 0.12.0 (3c4a1cd), SCOPE.json and the upstream developer guide. The local study controls use per-slot UI state and a bounded, transient audition transport. Negotiated SDK proposals apply to score operations and have no role in these fixes. No new SDK dependency or format change was required.

Published the Japanese, English, Spanish and Simplified Chinese guide and catalogue changes from a worktree based on public main. GitHub main commit d688092 contains only the eight catalogue pages. Verified the three guide sections from GitHub after publication. The pages identify the guides as development features and preserve the published Alpha catalogue inventory.

The Windows x64 Release preview is build-tools/learning-guides-preview/OSTF Studio.exe. The staged executable matches the SDK native build artifact. All three direct AMXD comparisons passed, as did the CAGED and Chord Voicing Guide domain checks. Four staged application smokes and eight targeted CTests passed. The native test verifies the session-save notification for all three guides, isolated audition cleanup on bypass, and FM Synth audio through the test DAW. macOS and physical audio output remain unverified.

## Chord Voicing Guide written pitch and solo allocation

Continued from 50d5d7a on codex/visual-mic-prototype. Re-audited the original AMXD catalogue, categories, role and technique menus, instrument ranges, plucked profiles and semitone transpositions. The tool shows the full chord formula above the candidate and reports the valid candidate count from the 24 source recipes. The note label derives its diatonic letter from the chord formula. Concert-to-written spelling then moves both the letter and the pitch, including octave-only transpositions. The enharmonic root preference and a pinned comparison's spelling persist in the tool slot. The generated notes and audition MIDI use concert pitch.

A monophonic solo was assigned to the second part by a retained Max convention. Studio's validator and one-player view expect it in the first part. The primary and fallback generators now agree with the Studio part model. The regression check verifies auditionable candidates for every profile in one- and two-performer settings.

Reviewed the official SDK 0.12.0 release (3c4a1cd), scope and developer guide. Written pitch belongs to the local education view. The existing learning host accepts concert MIDI and does not enter the SDK score-proposal flow. No additional SDK component is needed for this change.

The Windows x64 Release preview is build-tools/chord-voicing-notation-preview/OSTF Studio.exe. The staged executable matched the built OSTFStudioGeneratorPreview artifact and contains both final guide resources byte for byte. The direct AMXD comparison, 18,973 piano candidates, 79,056 written pitch checks, all 58 instrument profiles in one- and two-performer settings, and the headless browser audition checks passed. Four staged application smokes and eight CTests passed. The native test rendered through FM Synth on the test DAW and checked score, history and cursor isolation. macOS and physical audio output remain unverified.

## Chord Voicing Guide theory audit

Continued from a8428b6 on codex/visual-mic-prototype. Re-ran the original AMXD audit for the 79 chord formulas, 58 instrument profiles, 38 genres, category mappings, 24 variation recipes, instrument ranges, fingerboard profiles, performance roles, technique options and written transpositions. The Studio version scopes the technique options to the selected performer setup and keeps the original catalogue.

Shell construction now uses literal chord thirds and sevenths, including the diminished seventh where applicable. The four-note Drop recipe keeps the seventh in extended seventh chords. It stores the close source and checks the real octave move. The UI displays the actual bass position, distinguishes intentional omissions, spells quartal examples by stacked fourths, and shows common-pitch unisons shared between parts. The compact one-hand keyboard recipe can move pitches into a playable register while retaining the bass class and chord tones. Single-player Drop and shell recipes stay within single-player allocations. The new Drop study auditions its close and open voicings through the track’s instrument.

Reviewed OSTF SDK 0.12.0 (3c4a1cd), the developer guide and current SCOPE.json. The local audition bridge still accepts only transient concert-pitch note events. SDK proposal negotiation and edit validation do not participate in this study workflow. The SDK pins and OSTF format boundary remain those of the existing host.

The direct AMXD audit passed. `node tests/chord_voicing_guide.cjs` verified 18,973 piano candidates across all 79 qualities and 12 tonics, checked all 58 instrument profiles, and exercised the shell, Drop, inversion and hand-allocation regressions. The headless browser verified the Cmaj7 close-to-Drop 2 display, played both note groups, and exercised the original study and audition controls.

The Windows x64 Release preview is build-tools/chord-voicing-theory-preview/OSTF Studio.exe. It matches the OSTFStudioGeneratorPreview artifact from the sdk-native tree and includes the final study resources. Four staged application smokes and eight selected CTests passed. The native smoke rendered guide audition through FM Synth in the test DAW and checked score, history and cursor isolation. macOS and physical audio output remain unverified.

## Chord Voicing Guide

Continued from 415d631 on codex/visual-mic-prototype. The source is Chord_Voicing_Cheat_Sheet_v1.0 (1).amxd. The Max presentation objects display results from its V8 renderer. The renderer SHA-256 is 01109586371f7270c08f9af9b30a7b940605bf8af52e586c9244ce7ea216b6e9. The port keeps the original 79 chord formulas, 58 instrument profiles, 38 genres, category mappings, 24 variation recipes and performance controls. The Studio page renders one consistent candidate through its keyboard, hand or player cards and concert and written pitch labels.

Added single-key, part, full chord, arpeggio and pinned A/B audition through the current track instrument. Each slot carries its own study and comparison settings. The engine uses the full acoustic piano range and applies bowed double stops and rolled figures per performer. It limits a compact solo guitar grip to four sounding courses. A rolled figure schedules notes in sequence within each performer’s part. Simultaneous unisons remain visible per part and share a single event on the track instrument.

Reviewed SDK 0.12.0 (3c4a1cd), the current SCOPE.json and the official developer guide. SDK proposal and validation contracts apply to score operations. The guide uses the shared local learning host for transient MIDI and has no score operation. Read-only study, generation and playback require neither a format migration nor an additional SDK pin.

Run `python tests/chord_voicing_guide_catalogue.py --reference` with the original AMXD to compare the data and menu mappings. Run `node tests/chord_voicing_guide.cjs` for the dynamics of generation and audition. The latter validates 1,591 piano candidates, all 58 instrument profiles, bowed performer allocation, compact guitar grips, harmonic spelling and concert-pitch audition timing.

Windows x64 Release preview is build-tools/chord-voicing-guide-preview/OSTF Studio.exe. Built OSTFStudioGeneratorPreview in the existing sdk-native tree and checked the staged executable hash. The direct AMXD audit, headless browser fixture, four staged app smokes and eight selected CTests passed. The browser fixture verifies Japanese layout, the 88-key range, study selections, individual and comparison auditions, and saved comparison state. The native smoke discovers and opens the tool, renders the start of a six-note A/B request through FM Synth on the test DAW output, and checks score, undo history and cursor isolation after closing. macOS and physical audio output remain unverified.

## CAGED fingering and adjacent voicing comparison

Continued from d4da1b6 on codex/visual-mic-prototype. Re-ran `python tests/caged_guide_catalogue.py --reference` against CAGED_Guitar_Chord_Scale_Cheat_Sheet_v1.0 (2).amxd and verified the 75 chord definitions, 77 scales, 16 grips and retained controls. Barre preferences now apply to reference grips and searched or published candidates. Compact forms retain the chord formula. A single-position scale overlay stays within the selected octave region. The form path compares the two grips by exact MIDI pitch and by identical string and fret placement. Its A/B button auditions the grips one beat apart through the current track instrument.

Reviewed OSTF SDK 0.12.0 (3c4a1cd), SCOPE.json and the official developer guide. The SDK exposes score exchange and tool proposal contracts. This guide compares local teaching grips and uses bounded host audition without a score request. The existing SDK pin and score contracts still apply.

Run `node tests/caged_guide_fingering.cjs` to verify compact chord tones for 1,620 combinations of reference form, tonic and barre preference, plus the barre, adjacent form and position overlay rules.

Windows x64 Release preview is build-tools/caged-guide-voicing-preview/OSTF Studio.exe. Built OSTFStudioGeneratorPreview in the existing sdk-native tree. Four staged app smokes and fourteen selected CTests passed. Hidden Chromium verified the five reference shapes across twelve roots, barre settings, selected-octave overlay, and an open C to A-form C comparison with four shared sounding pitches and one shared string and fret. It checked the two onset groups at 120 BPM and the unchanged form selection. The native learning-tool smoke exercises audio in a test DAW with the staged FM Synth. macOS and physical audio output remain unverified.

## CAGED source audit and fretboard theory

Continued from a8ada14 on codex/visual-mic-prototype. The optional AMXD audit checks the original 77 interval formulas, 75 chord definitions, 16 reference grips and retained control IDs. The CAGED catalogue test now verifies the pitch classes for each of the 45 reference forms in twelve keys and checks the modal rotations of five parent scale families. Catalogue group labels come from the raw family indices without counting the aggregate All Scales and Jazz / Fusion entries as families.

The chord list distinguishes half-diminished and major seventh labels. Chord-root Auto checks the full chord formula and explicit slash bass against the selected scale; the fit readout reports missing pitches. The fretboard uses scale-relative degrees and note spelling for overlay-only tones. The voicing search accepts a non-chord slash pitch as the actual lowest note, and all-open voicings need zero fretting fingers. The new form path orders the shapes around the neck and shows the reference root string and fret.

Reviewed SDK 0.12.0 (3c4a1cd) and the official developer guide. These fixes use catalogue pitch classes and the existing learning-tool audition bridge, outside the score proposal and portable package boundaries. The SDK pins and score formats remain as previously reviewed.

The Windows x64 Release executable is build-tools/caged-guide-theory-preview/OSTF Studio.exe and matches the built artifact. The direct AMXD audit and the headless browser fixtures passed, including form order, slash bass, category filters, diminished and altered chord cases, and scale-relative note spelling. The final staged build passed four app smokes and the three targeted CTests. In the broader 14-test run, 13 passed and the SDK provider UI stopped at check 62. The provider UI passed on the targeted rerun. macOS and physical audio remain unverified.

## CAGED Guitar Chord Scale Guide

Continued from 0b7754b on codex/visual-mic-prototype. The CAGED page comes from CAGED_Guitar_Chord_Scale_Cheat_Sheet_v1.0 (2).amxd. Its decoded HTML SHA-256 is f3a141bcb9f00201fc2421fdb38127499cd2f25c60705f7a4bf804e62250d69c. The port retains 75 chord qualities, 77 scales, 16 reference grips and the original controls. Run python tests/caged_guide_catalogue.py with --reference and the attached AMXD to compare the original data declarations and control IDs.

The Studio additions are chord, arpeggio, scale, low/high position and individual fret audition, per-slot study settings, and a reset action. Slash-bass matching uses the lowest sounding MIDI pitch even when the strings cross in pitch. The native learning-tool bridge is shared with Scale Guide, with separate state for each tool slot.

Reviewed OSTF SDK 0.12.0 (3c4a1cd), the developer guide and the published tool scope. The SDK contracts cover musical document exchange, generation and agreed score operations. This tool computes fingering examples in its local study page and uses Studio's host audition, outside the score-edit and proposal boundary.

Windows x64 Release build and staging use build-tools/caged-guide-preview/OSTF Studio.exe. The four staged app smokes and fourteen selected CTests passed. The native test rendered the five notes of an open C chord with FM Synth through the test DAW output, then closed the guide and checked the score, undo history and cursor. The browser verified the standard template pitches in all twelve keys, the original search and drill controls, independently auditioned positions, note clicks, arpeggio timing, scale playback and restored preferences. The final layout keeps the neck readable at full width and scrolls at narrow widths. macOS and physical audio output remain unverified.

## Scale Guide source audit and chord study

Continued from 13b5f87 on codex/visual-mic-prototype. The catalogue test accepts the original Scale Cheat Sheet v1.0 .amxd directly and reads its embedded HTML without running the legacy device or its script. The recovered HTML SHA-256 is f159f9dec2e7c7638f11c8b5cd042131e5aef451a28708e1ff2521477bdeba80. The audit compares the 112 original entries, controls, browser functions, genre filters and persisted settings with the current 114-entry guide.

Chord study derives triads and seventh chords over supported Western seven-note families, using the currently displayed form of classical melodic minor. It displays chord tones and offers simultaneous playback through the existing bounded track audition. The same scale spelling now supplies the pitch and octave labels on the keyboard, guitar, bass and selection readout. Tuning selectors retain a canonical pitch name.

Reviewed the official SDK 0.12.0 release (3c4a1cd), its tool scope and development guide. Chord study derives learning examples from the local catalogue and sends transient audition events through Studio's existing host path. No score operation or newer SDK format contract applies to this change.

The Windows x64 Release preview is build-tools/scale-guide-harmony-preview/OSTF Studio.exe. The original AMXD audit passed. Hidden Chromium verified the inherited filters, display modes, tuning, ranges, zoom and similarity controls, along with the new enharmonic labels and simultaneous chord events. The staged native-tools test rendered a three-note chord through FM Synth on the test DAW output and verified score, history and cursor isolation. The Generator and both browser-discovery smokes also passed. macOS and physical audio output were outside the local verification.

Twelve of thirteen selected CTests passed on the first run. The SDK provider UI test timed out, then passed in 34.63 seconds in the targeted rerun alongside the catalogue test. All four staged app smokes passed again on the final build.

## Scale Guide port audit and theory review

Continued from 17832ce on codex/visual-mic-prototype. Compare the decoded AMXD using `python tests/scale_guide_catalogue.py --reference ../scale-reference-decoded.html`. The test checks all 112 original IDs, genre filters, control IDs and settings, plus the theory of the current 114-item catalogue. Only the Max bridge functions were replaced. It checks degree/pitch agreement for every entry and verifies named modes against rotations of their parent pitch set.

Marwa omits Pa and the original seven-note parent collection is available as Marwa Thaat. The Bebop Major ascending reference spells the passing tone as ♯5. The description identifies the complementary orientations of Messiaen mode 2 and the limits of the flamenco pitch reference. Classical melodic minor adds the descending natural-minor form. Seven parent collections support switching to related modes with the same absolute pitches. Auto keyboard range now follows the highest playable MIDI notes. The bounded preview accepts at most 50 notes for two ascending/descending chromatic auditions.

Reviewed the official SDK 0.12.0 release (3c4a1cd), the locally available upstream develop ref 8ac066f7df06c5bbe8811f9edbf3c3cea4e487c8, the scope, and the developer guide. The SDK score scale-proposal contract handles time-bound annotations. Scale Guide studies pitch collections and uses the current track instrument without a score request or write. Existing SDK pins and score formats remain in place.

The Windows x64 Release preview is build-tools/scale-guide-theory-preview/OSTF Studio.exe. The four staged application smokes and twelve existing CTests passed. The catalogue audit passed against the original AMXD, and a headless Chromium check verified the 49 mode rotations in each of the 17 standard tonic spellings, modal navigation, MIDI pitch sequences for classical and jazz minor, the full A/B schedule, keyboard range, tuning and settings. macOS and hardware output were outside the local verification.

## Scale Guide learning tool

Continued from f11638a on codex/visual-mic-prototype. Scale Guide is installed with Studio and opens from the pitched MIDI track wrench or by dropping it from the OSTF Tools browser. The tool carries over the Max for Live reference catalogue verbatim. The embedded dataset contains 112 entries, 99 unique interval sets and 14 genre tags. Its SHA-256 is e3c110b9b0f04496822e4694797894629aff61379d4dc1f1c9d4580c97dd3548. The piano, guitar and bass views retain the source controls for tuning, range and zoom. The similarity view adds a paced A/B audition alongside the original pitch-set comparison.

Reviewed OSTF SDK 0.12.0 and upstream develop 554a96d5c984f9962b95e0d0e8576a811040fa40. The documented SDK tool operation is designed for score requests and proposals. Scale Guide has no score operation, so audition uses the existing Studio transport and per-slot settings reuse the existing session path. Its separate audition transport copies the selected local instrument and track effects, honors internal MIDI routing and the current program change, and plays a bounded note schedule without using the live project transport.

Rebuild on Windows with the existing sdk-native tree and the OSTFStudioGeneratorPreview target. Run --native-tools-smoke and --bundled-tools-browser-smoke from the staged application. The native smoke verifies that the tool rejects edit requests and handles the missing-instrument state. With the stock FM Synth alongside the application it additionally exercises note validation, emitted audio, stop and isolation from the score, undo history and cursor.

Windows x64 Release built and the staged native-tools smoke passed with FM Synth in build-tools/scale-guide-preview. The browser check compared the full embedded catalogue with the AMXD, then exercised alias and genre filtering, an 88-key display, custom seven-string tuning, relative pitch, A/B timing, setting persistence and stop. The test audio was rendered to the DAW output fixture. macOS and physical audio output remain unverified.

## Format conversion menu and Generator guide publication

Continued from 025d609 on codex/visual-mic-prototype. File now handles creation, opening, bundled demos and OSTF or OSTFP saves. Convert groups DAWproject and media import, audio and MIDI export, notation and vocal exchange, and printing. Song information and transpose/tempo are in Edit. The SDK generation-provider exchange is in Settings. The former global Studio Mode and its ChatGPT prompt prefix are removed. Individual tools supply their own request intent.

Reviewed SDK 0.12.0 and official develop a23c7fe53181a4413791fe950c695cad4aeb6438. Provider discovery and saved proposal comparisons continue to use the existing SDK worker and fixtures. The new menu points to the existing conversion handlers. The upstream native Portable DSP gain work targets clip rendering, separate from these menu routes.

The public Generator guide uses screenshots from the 28-genre and 196-form development build in four languages. The guide branch starts from the current public main. The application snapshot is published on a development branch with its existing dependencies.

The Windows development preview is build-tools/conversion-menu-preview/OSTF Studio.exe. Build with OSTFStudioGeneratorPreview, then run the Generator, stock browser and bundled-tools smokes. The Generator smoke checks File, Convert, Edit and Settings routing. The native provider UI smoke launches the moved service entry. The ChatGPT test verifies that the operation prompt and output schema reach the mocked CLI. The four-language guide was audited in the public checkout and passed Studio development checks run 47977521912 for PR 13.

## Generator legibility, audition cursor and clip memo controls

Continued from 0005d96 on codex/visual-mic-prototype. The Generator has larger controls and labels, a compact two-column track roster and a horizontal fit/200–400% preview setting. Both audition views use the output sample position mapped through the score tempo map and audition speed. The arrangement toolbar and View menu share a saved switch for MIDI and audio clip memo buttons. Hidden icons release their hit areas and retain the memo data.

The catalogue has 28 genres and 196 forms. The eight new genres have genre-specific section plans, presets, harmony and translated prompt examples. The tool package directory is 3.2.0. Both guide stages now use the current score's genre; opening a different template clears the previous search. Common imported genre aliases use the same mapping for the guide and offline harmony.

Reviewed SDK 0.12.0 and official develop 183fd25bd80b25c7b1e6a908f9d7118a947e003d. The documented Core 6.0 harmony proposal operation targets four empty bars. The current work uses Studio's editable Core 5.2 score validator and real-time tempo map. The SDK also documents read-only elapsed time and sample-frame selection on Core 5.4 and 6.0. Its excerpt workflow uses an offline asset and source interval. Studio derives the preview cursor from samples rendered by its current output and maps that position back to the editable score at the selected audition BPM. The memo visibility switch is a Studio view preference.

Windows x64 Release built in sdk-native with OSTFStudioGeneratorPreview. Stage the Windows folder build-tools/generator-playhead-preview as a unit with the 3.2.0 tool and stock devices. The staged Generator, stock browser and bundled-tools browser smokes passed. Nine selected CTests passed, including the OSTFP and theory-guide checks. The Generator smoke covers all 196 forms, genre matching, width selection, powered-device audition through the test output and tick mapping before and after a tempo change. The rendered screens were checked and the 66-guide audit passed. The separate track-view test reproduced the prior check 239 at the 680×550 chord-review layout. Live AI, physical audio, macOS and installer execution were outside this verification.

## Global timeline visibility and Generator onboarding

Continued from c8b0568 on codex/visual-mic-prototype. The Global Timeline menu jumps to the first enabled global row and scrolls an enabled row into view when needed. The arrangement keeps an editable key lane for unkeyed scores. The Generator searches all 140 forms across 20 genres, retains validated chord drafts and gives some sectional cadences a change within the last bar. Each prompt guide can search across styles and moods. Producer 1.0's blueprint preview and example search and Composer 3.0's retained candidate selector were checked in the supplied Max for Live files. The optional tool still supports templates, chord-only work, song drafts and previewing through the built-in GM bank.

Reviewed SDK 0.12.0 and official develop 4588aec3789499449b449b8d315ec8e5a2157d99. The released offline harmony API proposes four chords for a bounded Core 6.0 exercise, and the offline melody API targets one bar. The Generator keeps using the existing Core 5.2 writer and score validator for arbitrary multi-section chord spans. Search, draft recall and arrangement scrolling are host controls. The pinned Core 5.2 schema remains the editable-session data contract.
Windows x64 Release compiled in sdk-native with OSTFStudioGeneratorPreview. The staged app passed the Generator smoke, the stock browser smoke and the bundled-tool browser smoke. The Generator smoke covers scrolling back to global lanes, restoring a re-enabled section lane, searching the full catalogue and handling an empty result, validating mid-bar local changes, and switching back to an exact AI draft after selecting another progression. Nine selected CTests passed, including the OSTFP and theory-guide checks. The separate ostf_studio_track_view test fails at check 239 in the 680×550 chord-review and piano-roll layout on both the prior and current executable. The 66-guide audit passed, and template, chord and song layouts were reviewed. Live AI, actual audio hardware, macOS and installers were not exercised.

The Windows preview is build-tools/generator-onboarding-preview/OSTF Studio.exe. Stage the optional tool and stock devices beside it. Thirteen obsolete Generator preview trees were removed, freeing 772,304,896 bytes. The immediately preceding preview and persistent build tree remain available for comparison.

## GM audition, editable track roster and expanded templates

Continued from `11a8f46`. Chords and selected drafts now share an isolated TinySoundFont player backed by the existing embedded Studio Preview bank. The transport converts score ticks through the tempo map and scales the map by the audition BPM. Chords use piano and bass. Draft events use their per-track program changes and MIDI-mapped drum slots. The tool informs users that they assign their MIDI track instruments after applying. Preview state is temporary and separate from the installed GM Sound Module and project.

The template roster scrolls and accepts additional melodic or drum tracks with stable IDs, optional programs, editable names and preset or free-text roles. Added tracks can be disabled or removed. The editor uses Studio's existing source-track limit. The catalogue now has 20 genres and 140 forms. Country, Latin, Drum & Bass and Lo-fi have corresponding harmony profiles and guide entries. Extra harmonic and arrangement ideas are also available. The optional module package is 3.1.0 so Studio can distinguish the expanded catalogue from an older module, with the existing v3 call interface retained.

Reviewed SDK 0.12.0 and official develop `579ca3ce057aab6dd0a5f576cab39a2bb9f573d9`. The current upstream phrase-excerpt check covers exact frame alignment for cutoff steps around a tempo change in an offline WAV renderer. The Generator uses the existing validated Core 5.2 score, Core tempo-map math and a realtime GM player. The regression checks audition duration at two speeds across a tempo change, plus per-track MIDI program and drum-slot mapping. Producer's blueprint editor and Composer's profile-driven candidate preview were used as references for the independent roster and preview workflow.

Windows x64 Release built in the persistent `sdk-native` tree with target `OSTFStudioGeneratorPreview`. The portable Generator smoke checks all 140 distinct forms and exercises the two GM playback buttons, stereo samples through the virtual DAW output, the audible bass voicing, program and drum-slot mapping, stopping on tempo edit, and tick-to-time alignment immediately before and after a tempo change. It validates independent added melodic and drum tracks and a custom role. The stock and bundled-tools browser smokes, seven selected CTests and the 66-guide link audit passed. The updated template and audition screens were reviewed. Physical audio hardware, live AI, macOS and installers were not exercised.

Windows verification executable: `build-tools/generator-gm-preview/OSTF Studio.exe`. Keep the version 3.1 tool module and stock bundles in the same folder.

## Project-aware composition and drum clip previews

Continued from `9f068d1`. The Generator now edits instrument-part names, playable roles and optional MIDI programs. Its add-section control scrolls with the final section row. Both prompt guides prioritize score genre and mood, with a selected-section idea in the chord guide. The existing-project entry reads the current Studio revision and takes a single-meter project directly to composition if it already has chords. Otherwise it opens chord planning. Composition respects the MIDI-track roster, protected clips and production audio exclusions, and adds material in available sections.

Both local and AI drafts use the existing Studio score slot writer for drum and percussion event targets. The editable reader indexes legacy pitch-only notes on drum tracks with their rhythmic events. This fixes arrangement previews while keeping old score bytes usable.

Reviewed SDK 0.12.0 (`3c4a1cd9a973aa1b2eecec45c55f1f2418516e14`) and current official develop (`a6748a3fcff0c75760c462a480db444b6d5a6b4e`). The official Core 6.0 source-note readers preserve either pitch or sound-slot targets, and the offline harmony and melody functions target bounded Core 6.0 examples. This work reuses the pinned Core 5.2 schema and Studio score validation for editable projects and the existing MIDI-program and sound-slot fields.

Producer 1.0's blueprint and prompt example editor and Composer 3.0's profile-based voicing workflow were rechecked. Windows x64 Release built with `OSTFStudioGeneratorPreview` in `sdk-native`. The staged Generator smoke covers the relocated section control, custom part name, role and program, both local and mock-AI drum hit authorship, playback-index classification of a legacy pitch-only drum note, opening composition from current harmony and preserving the occupied clip and excluded track. The stock and bundled-tool browser smokes, seven selected CTests and the 66-guide link audit passed. Template, chord and arrangement snapshots were reviewed. Live AI, macOS and physical audio were not exercised.

Windows verification executable: `build-tools/generator-context-preview/OSTF Studio.exe`. Keep the adjacent native tool module and stock bundles in the same folder.

## Local arrangement drafts and comparison workspace

Continued from `312f1b1`. Producer 1.0 reports when the prompt reaches its worker and waits for AI. Composer 3.0 keeps its generated variations selectable and builds from established chord blocks. The Generator overlay now checks the provider connection, waits for the relevant response and validates the result. Its shared heading is provider-neutral. The patch dialog identifies the track and MIDI channel separately and fits near the pointer on the active display.

The template explains each part's arranging function. Wizard navigation and finish actions share the footer. The song page has its own arranging prompt examples and a whole-song preview with section boundaries, chord spans and per-track note lanes. Local mode uses selected harmony, role, focus, density, meter and a deterministic variation number to draft editable MIDI without an AI provider. Free-text arranging instructions go to AI. Both paths validate the candidate score. Drafts remain selectable in the tool for the active template, and applying a successful draft closes the editor after the existing revision check.

Reviewed SDK 0.12.0 (`3c4a1cd9a973aa1b2eecec45c55f1f2418516e14`) and official develop (`5f3460d6d0d8fa2284e00c86ab16f4e2ec36b235`). The published offline melody API requires a prepared Core 6.0 track and empty clip with a single triad across one bar. The offline harmony API is limited to four Core 6.0 bars. Studio continues to use its validated Core 5.2 writing path for multi-track drafts under variable chord spans. The in-memory draft list does not introduce a new package or generation exchange writer.

Windows x64 Release built with `OSTFStudioGeneratorPreview` in the persistent `sdk-native` tree. The regression test selects distinct local drafts, returns to a previously generated AI proposal, verifies exact retained harmony, and applies the selected proposal before the window closes. It covers the arrangement guide, mock connection and reply states, rejected chord apply and numeric MIDI patch fields. The stock and bundled-tools browser smokes and all seven selected CTests passed. The rendered template, chords and song screens were reviewed, and 66 guide links were audited. Live AI, macOS, physical audio and multi-monitor dialog positioning were not exercised.

Windows verification executable: `build-tools/generator-comparison-preview/OSTF Studio.exe`. Keep the adjacent native tool module and stock bundles in the same folder.

## Timed chord proposals and the song draft page

Continued from `30a4293`. Reviewed the supplied Producer 1.0 plan preview, section-aware prompt and prompt examples, and Composer 3.0 profile-based generation and voicing workflow. The chord workspace has a wider and more legible guide. Applying just the progression closes the tool after the Studio revision check and successful apply. A rejected apply leaves the draft open. The song draft page captures the selected harmony and shows the track roster. It collects arrangement direction, part density and optional instructions before an explicit generation request. Back restores chord editing.

AI chord responses use explicit sixteenth-note spans, validated against the exact template section length. The chord map shows changes inside a bar and audition preserves actual event timing. Manual editing accepts explicit spans and existing chord cycles. Studio writes the existing Core 5.2 chord timing fields.

Reviewed SDK 0.12.0 (`3c4a1cd9a973aa1b2eecec45c55f1f2418516e14`) and upstream develop (`c21e8da56b17631d0a9d9a5b5718e734f5493f22`). The documented `generateHarmony` and `generate_harmony` operations require prepared Core 6.0 input and emit one chord per bar over four bars. This workflow uses Studio's existing validated Core 5.2 writer and score-revision check for arbitrary spans.

Windows x64 Release built in the persistent `sdk-native` tree with target `OSTFStudioGeneratorPreview`. The staged executable passed the Generator, stock browser and bundled tools smoke tests. The Generator smoke verifies exact 3/4 tick spans, a chord change within a bar, a hold across bars, rejection of incomplete sections, arrangement settings reaching a mock provider, and retention of the chosen progression. It also drives Apply in a JUCE window and checks that a failed apply keeps it open and a successful chord-only apply hides it. Seven selected CTests passed. The chord and song draft screenshots were checked. Live AI, physical audio output and macOS were not exercised.

The Windows verification executable is `build-tools/generator-song-draft-preview/OSTF Studio.exe`. Keep the adjacent native tool module and stock bundles in the same folder.

## Chord-to-song wizard, variable harmony and AI workspace

Continued from `4773ba8`. Rechecked Producer's section-aware plan prompt and prompt examples, and Composer's harmonic-profile and song-voicing workflows. Studio now offers two template actions. Chord planning precedes full-song generation. A whole-song request uses the current chord draft, including unapplied changes, and retains the original score revision for an explicit final apply. Back returns to the chord draft. The right-hand pane has 18 localized examples covering genre, harmonic style, pacing, section roles and resolutions. Clicking examples appends them to the existing brief.

Local patterns vary opening holds and endings by section role, genre and mood. Suitable dance and funk forms retain groove loops. Repeated adjacent symbols within a section are persisted as one sustained chord event. The editor expands events back to bars, and the internal-tone audition plays the sustained durations using the tempo map. The audition BPM is temporary and can be reset to the project BPM.

The Generator, Velocity Shaper and Motif Expander share the same native AI button, mark and busy panel. The panel describes whether it is generating chords, MIDI parts, a velocity proposal or a motif variation and clears on success or failure.

Reviewed SDK 0.12.0 (`3c4a1cd9a973aa1b2eecec45c55f1f2418516e14`) and official develop (`b9f92a622e3755c6e8f37bce6e3c435eeb0a8367`). The latest work compares saved CLAP sidechain replay across SDKs. The harmony API still requires prepared Core 6.0 input and covers four chords with fixed supported meters. This wizard preserves Studio's pinned Core 5.2 workflow and existing score-revision guard.

Windows x64 Release built with the persistent `sdk-native` tree. Seven selected CTests passed, including Generator, the Velocity Shaper and Motif Expander tests. The portable Generator smoke checks the two template choices, the prompt pane, distinct local drafts, a sustained chord and different ending across an eight-bar verse, audition timing at 90 and 180 BPM, and stereo reference playback. It checks the busy state clears on mock success and failure, whole-song generation inherits the unapplied harmony, and Back restores the chord draft. Both portable browser smokes and the guide-link check passed. Live AI, physical output and macOS were not exercised.

The Windows verification executable is `build-tools/generator-wizard-preview/OSTF Studio.exe`. Keep it with the adjacent native tool module and stock bundles.

## Local chord choices, prompt guide and internal audition

Continued from `2c19779`. Reviewed the Producer plan prompt and prompt-example catalogue, along with Composer's template selection and profile-based voicing search. Studio exposes three direct template actions. The chord workspace has three whole-song local drafts with recipes for all 16 template genres. They use the entered key and mood, distinguish section functions and expand long blues sections with a 12-bar pattern. Draft selection remains provisional until Apply, and existing per-section edit and variation controls remain available. The AI control passes the brief plus the fixed template context through the existing provider. The guide inserts editable examples for section contrast, chord colour and cadence.

Section and song playback derive note pitches from validated chord spellings and intervals. Timing follows the OSTF tempo map. The Generator uses the existing Scale Editor reference-tone engine through the current Studio device, with a temporary audio callback and no project track or instrument changes. Playback stops on explicit stop, preview changes, completion or leaving the window.

Reviewed SDK 0.12.0 (`3c4a1cd9a973aa1b2eecec45c55f1f2418516e14`) and official develop (`03c9714337b602b5579cbc27b5ae3eea500f78ea`). Develop restores CLAP detector routes via OSTFP. The official harmony API proposes four bars from a prepared Core 6.0 score in a limited set of meters. The interactive Studio template uses Core 5.2 across six meters, so this change uses the pinned reader and does not change the written format or SDK runtime.

Windows x64 Release built using the persistent `sdk-native` tree and `OSTFStudioGeneratorPreview`. The Generator smoke covers the three direct actions, 80 template forms, and three distinct validated drafts for one form in each of the 16 genres. It checks the edited AI prompt reaches the provider callback, and drives the actual Listen and Stop buttons through Studio's DAW output adapter. The reference engine test verifies stereo samples from a draft and silence after callback removal. Five selected CTests and both portable browser smokes passed. The guide-link audit covered 66 guides. Live AI, physical output hardware and macOS were not exercised.

The local Windows verification executable is `build-tools/generator-audition-preview/OSTF Studio.exe`. Keep its adjacent version 3 native tool module and stock bundles.

## Template destinations, progression workspace and numeric MIDI settings

Continued from `43f82b0`. Producer's embedded `generatePlanPreview` validates an empty track plan, and `buildSongPlanPrompt` stages section names, durations and declared or proposed chords. Composer's `template()` applies a song form with replacement confirmation, while `v38GenerateWholeSong` consumes existing chord blocks for voicing. Studio chooses the destination on the configuration screen, adopts the project before any music request and opens only the requested workspace. Its chord stage has local key-aware patterns, a section and bar map, editable chord sequences, section variations and explicit AI review. Chord spelling shares `editChordSymbol` with the timeline editor. The previous menu placement is restored. The floating MIDI dialog uses direct numeric entry with range checking and retains the Bank Select controls.

SDK 0.12.0 and current develop `9efe1b114e1351f4def1ae69d30020f1af1a8792` were reviewed. The documented harmony generator works with prepared Core 6.0 inputs, and the current develop work concerns CLAP sidechain state. The existing Core 5.2 reader, score validation and revision guard still cover this workflow. No new portable fields or SDK runtime dependency were added.

Windows x64 Release built in the persistent `sdk-native` tree with target `OSTFStudioGeneratorPreview`. The portable Generator smoke checked all three destination selections, 80 template forms, both generation modes with fixed replies, rejection of an unsupported chord symbol, manual section edits, and the actual floating patch dialog's numeric initial program and unset Bank MSB. The portable stock and native tools browser smokes and five selected CTests passed. The guide audit checked 66 pages. Live AI and macOS were not exercised. The previously documented narrow track-view failure was outside the selected tests.

The local Windows verification executable is `build-tools/generator-destination-preview/OSTF Studio.exe`. Leave the adjacent tool module and stock bundles in the same folder.

## Template-to-composition workflow and portable patch defaults

Continued from `a676b06` on `codex/visual-mic-prototype`. Decoded the embedded Producer and Composer Max for Live references. Producer validates an offline blueprint and creates empty role-based tracks in `generatePlanPreview`, then builds song-plan and performance prompts. Composer's `template()` selects section profiles and prepares chord patterns, and its whole-song voicing pass works from existing harmony. Studio retains the same Generator window while adopting the confirmed score behind it and enters a separate composition stage. The first screen has one Create template action. Preview form stays on the first screen, and returning from composition to make a new template requires another successful creation before the generation actions appear. A connected Studio AI receives a bounded template context. Chords-only changes harmony. Whole-song generates section-based repeating phrases for the selected parts and uses chords already on the timeline when present. The review is explicit, and apply uses the captured score bytes and current project generation to prevent a stale result from changing the score. Applying generated music is one Undo step.

Templates write time-zero program changes and MIDI channels in standard Core 5.2 clips, without plug-in assignments. Drum and percussion parts use channel 10 and program 0. The track instrument menu shows the initial GM program when present. Its patch dialog preserves the Bank Select controls and lists programs by MIDI number and GM name.

Reviewed the official SDK scope, API reference and developer guide at SDK 0.12.0 (`3c4a1cd9a973aa1b2eecec45c55f1f2418516e14`) and develop (`e5017e75214147f2a4c67e703192378c06ba266c`). The local candidate generators take prepared Core 6.0 musical inputs. Studio's feature edits a Core 5.2 template with a structured remote proposal, so it retains the existing score validation and revision guard. The MIDI-event keys were checked against the pinned Core 5.2 schema and the existing program-change parser. There are no new OSTF keys or SDK dependencies.

Built Windows x64 Release with the persistent `sdk-native` tree and target `OSTFStudioGeneratorPreview`. The portable Generator smoke passed all 80 template forms, verifies GM program changes and an unassigned instrument, checks that the generation actions are hidden in the settings stage, and exercises both composition modes and the explicit Apply action using fixed provider replies. It also checks rejection of malformed proposals, preserving existing harmony on a whole-song pass, regenerating without duplicating tracks, and the return to required template creation. Both portable browser smokes and five of six selected CTests passed. The sixth, track view, fails at the existing narrow chord-review layout check 239 in both this build and the previous `a676b06` portable executable. The four-language guide link check passed for 66 guides. Native-window interaction was stopped before completion, and a live AI provider, macOS and installers were not verified.

The local Windows verification executable is `build-tools/generator-two-stage-preview/OSTF Studio.exe`. Keep the executable with its adjacent optional tool and 48 stock VST3 bundles.

## Confirm and immediately open a generated template

Continued from `f0a4bef` on `codex/visual-mic-prototype`. Create template asks before replacing any displayed score, including a clean project, and warns when unsaved changes would be discarded. Cancel leaves the preview and the main project untouched. On approval the host opens the validated Core 5.2 template directly in the arrangement with empty chord and clip collections. Preview form retains the offline planning and editing workflow, and Open template applies the edited draft through the same replacement check. The project-generation guard rejects an obsolete confirmation if the user has already changed projects.

Reviewed SDK 0.12.0 at `3c4a1cd9a973aa1b2eecec45c55f1f2418516e14` and develop at `fff058fdeeccc319a99586498da3d128f3650309`. The SDK can wrap existing score bytes and generate harmony candidates for compatible Core 6.0 input. The current development changes concern planar audio buffers and sidechain detection. The replacement dialog and adoption of a newly authored Core 5.2 score use Studio's existing validated reader and project lifecycle. The SDK dependency stays pinned at `706fd8395183b200f1551cae15e13e27e636ff02`.

Built Windows x64 Release with `OSTFStudioGeneratorPreview` in the persistent `sdk-native` tree. The Generator smoke verifies that a rejected request neither builds nor applies the selected form, an approved Create request sends the selected form to the host, and all 80 forms produce empty harmony and clips. It also checks that Preview form does not apply the project, opens the resulting Core 5.2 document in Studio, and edits its first chord. Five CTests and the portable stock and native tool browser smokes passed. The guide link check covered 66 guides, and both screenshots came from this build. Native confirmation clicks, macOS and installer generation were not tested.

The local Windows verification executable is `build-tools/generator-create-preview/OSTF Studio.exe`. Keep it with the adjacent version 3 module and the 48 stock VST3 bundles staged in `Tools` and `OSTF Studio Effects`.

## Genre-specific form catalogue and generator resize

Continued from `faa442e`. The Generator previously created a default Pop plan on open, so clicking Create again with the same settings could look inert. Its select callbacks also invalidated the preview without checking whether a queued change had already been applied. The editor now keeps the active genre, mood and form separately, refreshes the form list for the selected genre and checks for unapplied changes by comparing the current selection. Applying a template names the selected form in both the preview summary and the status. The resizable editor retains a minimum operational size and uses the native default maximum instead of fixed application limits.

The shared catalogue contains 16 genres and 80 concrete structures, with instrument-role defaults and 3/4, 4/4, 6/8, 12/8, 5/4 and 7/8 meters. The optional native module uses version 3 of its private structured-template interface and install path. The slot key stays stable for project restoration. Harmony, clips and notes stay empty when a template is opened.

Reviewed SDK 0.12.0 at `3c4a1cd9a973aa1b2eecec45c55f1f2418516e14` and upstream develop `b9a1dedc498859a2c07a7162b3cb41a119d16d9d`. The developer guide, scope and Python generation reference still expose packaging of an authored score and four-bar harmony generation for a supplied compatible score. The newest SDK work compares archived and rendered audition audio. None supplies editable Core 5.2 structure templates or takes the structured local catalogue as input. Studio keeps its existing pinned validation path and SDK revision `706fd8395183b200f1551cae15e13e27e636ff02`.

Windows x64 Release built with the persistent `sdk-native` tree and `OSTFStudioGeneratorPreview` target. The version 3 module returned 80 valid patterns across six meters and 400 genre/form/mood combinations in a standalone export check. Studio then generated and reopened valid scores for all 80 forms, including the Pop intro and chorus-first changes, and verified that a late selection notification preserves the applied template. The actual tool editor's bounds constrainer was checked for the removal of the former 1300 by 860 cap. The optional module omission and the portable stock and native tool browser tests passed. Five CTests, seven installer-choice tests and the 66-guide link check passed.

The Windows verification executable is `build-tools/generator-catalogue-preview/OSTF Studio.exe`. It contains the v3 optional module and reuses the 48 previously verified stock VST3s through NTFS hard links from `stock-verified-preview`. Keep the executable, Tools and OSTF Studio Effects in the same directory. The catalogue screenshots came from the Windows smoke. macOS and new installer generation have not been verified.

## Template-first New Project Generator

Continued from `dc411f7`. Inspected the supplied Max for Live devices and the embedded web code. Producer’s `generatePlanPreview` calls `generateBlueprintDoc` and `buildLocalTemplateArrangement` to produce a validated plan with empty role-based tracks. Its next step sends the form and roles as context. Composer’s `template()` applies a selected section structure and then fills each bar using a separate harmony pattern. Studio uses the same boundary between project structure and musical content, with its own UI and planning profiles.

The version 2 optional module returns only a bounded section and track plan from genre, mood and song form profiles. Studio lets the user name, add, reorder, remove and resize sections, set key, mode, meter and tempo, and choose empty role-named tracks. The saved Core 5.2 template contains no authored chords, clips or notes. The generator has no external provider path. Opening the result retains the existing project identity guard and unsaved-change confirmation. The timeline chord editor and track OSTF Tools are the next editing entry points. The persisted global slot identity is unchanged; Windows and macOS package the private module API separately under `2.0.0`.

Reviewed SDK release 0.12.0 at `3c4a1cd9a973aa1b2eecec45c55f1f2418516e14` and SDK develop `0d320c6c6c2944fc66334e6507f90f81ce9396f5`, including scope, developer guide, the Python harmony example and Portable DSP CLAP audition effect-chain changes. `package_score` wraps an already authored score. `generate_harmony` operates later on a prepared Core 6.0 score, and the current SDK has no host-independent Core 5.2 template builder. Studio reuses its schema-pinned Core 5.2 blank document and existing validation path. Runtime SDK remains pinned at `706fd8395183b200f1551cae15e13e27e636ff02`.

Windows x64 Release built with the persistent `sdk-native` tree and target `OSTFStudioGeneratorPreview`. One incremental link reported LNK1104 while reopening the output executable; the sequential retry succeeded. In the Windows preview, `--project-generator-smoke` checked all five genre profiles, alternative forms, 3/4 meter and mood-derived defaults. It edited a section length and the track roster, verified empty harmony and clip collections, opened the result through Studio and committed the first Fmaj7 chord through the existing chord-lane editor. The optional-module omission, stock browser and native OSTF Tools browser smokes passed. Five CTests passed, along with the 66-guide link check and seven installer-choice configuration tests. Installer generation, macOS build/runtime and live AI editing were not tested.

The verification executable is `build-tools/template-first-preview/OSTF Studio.exe`. That local folder contains the current Release executable and v2 tool module and reuses the unchanged 48 stock VST3s from `stock-verified-preview` via NTFS hard links. Keep the executable, `Tools` and `OSTF Studio Effects` together. The two Generator screenshots were captured from the Windows smoke.

## Complete Windows stock preview and direct song settings

Continued from `020340d`. The earlier portable directory contained only the FM and GM VST3 bundles. Studio therefore resolved most named stock devices from the installed VST3 folders, where the older binaries still advertise names such as SUPER KNOBBER LEAD. Their current source remains in Studio, and the development Asterism module advertises the new class name under the legacy bundle filename. The new staging script verifies stock Windows binaries and advertised names before creating a fresh directory. The host refreshes adjacent Studio-managed bundles from disk rather than trusting stale entries whose package directory timestamp may have survived a replacement. The general scanner and plugin identifiers are unchanged.

The public catalogue update was prepared against public `main`, verified in all four languages and pushed as `c3f2009f3c37de3128f7dfeb39e3111b57587b54`. The new Generator startup screenshots and steps followed in `3a33e1df6d5cfd0f5fc16e9af815f52c29e87807`. The source changes in this feature worktree are separate. The Generator now offers a start directly from editable song settings and its generated chords, alongside the three existing examples and brief input.

Reviewed SDK 0.12.0 at `3c4a1cd9a973aa1b2eecec45c55f1f2418516e14` and upstream develop `d1f6d8ab6f11fbe0d99cc906f58bd99c81972e9b`, including SDK scope, developer guide, the Core 6 harmony example, and the Portable DSP comparison changes. The new CLAP reference chart records audition note frames in a sample host. Neither that reference nor the Core 6 candidate generator replaces this host's VST3 discovery or the editable Core 5.2 new-song path. SDK runtime pin remains `706fd8395183b200f1551cae15e13e27e636ff02`.

Windows x64 Release application built in the persistent `sdk-native` tree. The SDK pin, pitch demo, project generator, live session, GM plug-in and flagship browser CTests passed. The direct song-settings smoke and both Generator screenshots were verified. The earlier portable GM binary and installed GM binary share SHA-256 prefix `BB1570A3A8F7`, while the rebuilt GM uses `559C59623E00`. The staging script rejects incomplete stock directories and leaves the installed program untouched.

The complete Windows preview is `build-tools/stock-verified-preview/OSTF Studio.exe`. From this feature checkout, `python tools/stage_portable.py ../sdk-native ../stock-verified-preview` verified and staged 48 Windows x64 stock bundles. The packaged executable passed `--portable-stock-browser-smoke`, `--flagship-browser-smoke`, `--project-generator-smoke` and `--bundled-tools-browser-smoke` with the older Windows installation still present. Browser validation matched every staged bundle path and checked current names for Asterism, all three PM Synths, AN Synth, WT Synth, GM Sound Module, Core Delay, Core Reverb and the Visual series. The earlier Windows installer was left installed. macOS, a new installer and a live AI provider have not been verified.

## Mixer capture and project starter drafts

Continued from `740a513`. Cue places the output selector immediately below its meters. The mixer has one Capture MIDI action in its toolbar for the currently armed MIDI input. The track input menu still enters the same take-aware capture handler. Source strips use a full-width VEL indicator. The plug-in browser no longer provides hover tooltips on device rows or its type buttons.

The opened Generator offers three online-independent starter drafts and a separate custom brief. An example passes through the existing offline module and the validated Core 5.2 proposal flow. Project fields and chord controls appear after generation, and selecting a starter does not apply its score to the current project. The Japanese labels use the Studio translation resource.

Reviewed SDK release 0.12.0 at `3c4a1cd9a973aa1b2eecec45c55f1f2418516e14` and develop `ba9164c50084e672523142505aa80382bf850335` using the developer guide, scope, Core music generation implementation and examples. The latest Portable DSP changes compare CLAP and C ABI reference output. The documented harmony generator requires a supplied Core 6.0 score. The Studio mixer action consumes a host-local retrospective MIDI input buffer and existing take-aware writer. No equivalent public SDK API covers these inputs and the editable Core 5.2 output. The pinned runtime SDK remains `706fd8395183b200f1551cae15e13e27e636ff02`.

Windows x64 Release built using the existing `sdk-native` MSBuild tree and `OSTFStudioGeneratorPreview` target. The portable executable is `build-tools/mixer-capture-starters-preview/OSTF Studio.exe` in the repository's main checkout. `--project-generator-smoke` exercised all three starter buttons and validated tempo, bar count and meter, then changed a chord and inspected the resulting backing notes. The same smoke writes the before/after Generator screenshots when `OSTF_GENERATOR_START_PNG` and `OSTF_GENERATOR_PNG` are set. The pitch-demo regression checked Cue's selector position and captured a routed MIDI performance from the single mixer button. SDK pin, project generator, pitch demo, live session and Scale Editor resize CTests passed. The broader Track View regression reproduced the known check 239 failure from the prior build. The illustrated guide check passed with 63 entries per language and 66 checked guides.

A live AI provider, Windows installer and macOS runtime were not tested. The next unrelated regression investigation remains the narrow chord-review layout at Track View check 239.

## New Project Generator draft editor and catalogue ordering

Continued from `4f71c67`. The optional project module and project-open protection remain in use. The editor now separates the brief, structured project controls and the chord grid. Generated settings can be revised before opening. Per-bar chord edits regenerate both the score harmony and the backing notes. Grid coloring identifies the section and the preview scrolls for long drafts. Assigned OSTF Tools and FX show a small teal or blue indicator while retaining their count. The four published catalogue languages start with OSTF Tools and list New Project Generator first, with the instrument and tool detail pages remaining separate.

Reviewed released SDK 0.12.0 (`3c4a1cd9a973aa1b2eecec45c55f1f2418516e14`) and upstream develop `4b5033070ad2df16c0c322fe49db0f4142cb70f6`. See `sdk/SCOPE.json`, `sdk/DEVELOPER_GUIDE.ja.md`, `sdk/reference/python/generation.md`, `examples/sdk/compose-offline.py` and its prepared score. `generate_harmony` proposes four bars in a supplied Core 6.0 score. Phrase materialization needs compatible existing tracks and empty clips. `package_score` wraps already authored bytes. The independent discovery draft supplies no released loader for the module. The latest CLAP examples exercise a reference instrument and host, with no equivalent score-generation contract. Studio continues to validate its established Core 5.2 output, and the integrated SDK stays pinned at `706fd8395183b200f1551cae15e13e27e636ff02`.

SDK 0.12.0's draft track-freeze inspection expects a saved manifest binding and embedded PCM. Studio currently freezes into a session-local cache. Adopting that inspection would require a separate persistent freeze feature.

Windows x64 Release built with `cmake --build build-tools/sdk-native --config Release --target OSTFStudioGeneratorPreview --parallel 4` from the repository's parent checkout, using this feature worktree as the configured source. The portable preview is `build-tools/generator-workbench-preview/OSTF Studio.exe`. The generator smoke passed with the separate module installed, and verified that changing tempo and replacing a chord also updates the saved note pitches. It tests a failing AI reply with a local stub. The module-omitted smoke also passed. SDK pin, pitch demo, generator, live session and Scale Editor resize CTests passed. Track View failed at the narrow chord-review layout check 239 in both the prior portable build and this revision. `python tests/illustrated_guides.py` verified 63 entries in each of four languages and links across 66 guides. The catalogue screenshot comes from the Windows generator smoke.

No installer, macOS build or live AI request was tested. Next, reproduce the narrow chord-review layout in the app, and verify generator changes with a real provider when available.

## Optional New Project Generator and browser layout

Continued from `cf447a0`. The File command has been removed. New Project Generator is now a regular native OSTF Tool entry with stable ID `new-project-generator`. Dropping it onto the arrangement or Global Tools adds one persistent global slot and opens the tool. Double-click opens the same slot. Studio reports a missing module when restoring a slot without the optional component.

The offline generator is compiled as the separate `OSTFNewProjectGenerator` module. Its private v1 C entry point takes bounded UTF-8 input and writes a draft into a caller-owned buffer. Studio owns project validation, the AI provider connection and the save/replace confirmation. Windows Setup has an individual component which is off in the app-only preset. The macOS distribution has an independent package entry and ties it to the application dependency. `OSTFStudioGeneratorPreview` stages a developer copy; packaging consumes the separate payload. The VST3 inventory is unchanged.

Browser navigation separates the media view from the plug-in search. Search is first within the plug-in view, type and maker filters are grouped, and one Scan menu contains normal, individual and folder actions. Scan status and progress appear below the results. New Project Generator appears inside the OSTF Studio group when installed.

Reviewed OSTF SDK develop `986a33fa24d5461fd93f5b2301f8d23193f50c65`, the published 0.5.0 scope and the SDK installation draft. The latest changes are per-note pitch support in DSP examples. The discovery and independent process handshake are draft proposals and provide no released loader for this project-generation module. The pinned SDK remains `706fd8395183b200f1551cae15e13e27e636ff02`.

Windows x64 Release passed `--project-generator-smoke` with an installed module, including drag registration, editor creation, duplicate-slot prevention and valid/invalid draft checks. The same executable in a directory without the module passed `--project-generator-missing-smoke`, including restoration of the unavailable slot. The two browser inventories and built-in native tools smoke passed. SDK pin, pitch demo, project generator and live session CTests passed. Seven installer-configuration checks passed. No full Windows installer was built, and the macOS package and live AI service remain untested. The Windows preview is `build-tools/optional-project-tool-preview/OSTF Studio.exe`; the module-omitted comparison is `build-tools/optional-project-tool-app-only/OSTF Studio.exe`.

## New Project Generator, browser appearance and arrangement controls

Continued from `b479344` on `codex/visual-mic-prototype`. The attached Producer and Composer Max for Live references informed the project creation and harmony-draft workflow. The implementation in Studio is native. New Project Generator is a project action in File and the OSTF Tools browser. Both modes produce a bounded arrangement draft and return a validated editable Core 5.2 score with sections, chord events and chord backing notes. The AI request goes through the active Studio provider and receives the user's brief. Opening a draft checks for changes of project and asks before discarding unsaved edits.

The thirteen existing OSTF Tools have short display names. The native slot IDs and saved compatibility VST3 names remain supported. Studio resolves internal SDK copy tools by stable ID. The browser shares the Studio theme's panel and accent colours. Fit badges on normal clips and in take lanes use the upper row, and clip memo icons sit to the left of the final visible fit group when it fits. FX and Tools icons light up when assigned. The mixer selector holds per-track visibility for the current project and never alters audio routing.

Reviewed the released SDK 0.5.0 scope, developer guide and develop `17bc89d87ab415b546ea1038e3395dbd8ffe8bed`. The later SDK examples export chord audition WAV and compare portable DSP, while the existing composition examples work on prepared material. `package_score` wraps a supplied supported score and cannot author the blank editable 5.2 draft. Studio's existing template and Core 5.2 validator remain the generation boundary. The released SDK pin stays `706fd8395183b200f1551cae15e13e27e636ff02`.

The Windows x64 Release build passed generator UI and validation smoke, native-tool registration and restoration, browser naming and action discovery, and the Copper Mile take and memo test. The SDK pin, pitch demo (mixer visibility and preserved gain), Paper Lantern live session, and legacy Scale Editor host-resize checks also passed. Both documentation screenshots came from the final binary. The executable is `build-tools/new-project-workspace-preview/OSTF Studio.exe`. The online path was tested with local structured responses and provider-error handling. An authenticated AI request, audible playback of the newly assigned instrument from this dialog, hosted Studio VST3, macOS and packaging remain unverified.

## Memo badges, vocal interchange and independent OSTF Tools

Continued on `codex/visual-mic-prototype` from `ddf262d`. The empty memo badge has an outlined page and one line. A populated memo uses a yellow badge with a solid page and three lines. Full-height MIDI and audio clips place it at bottom right. Short lanes preserve the fit badges and offer the memo through the context menu when a separate button would cover them.

Studio links the existing Scale Editor UI directly as a native tool. The scale editor synchronizes the project through a native callback and retains the existing generation/hash check and Undo path. The legacy VST3 wrapper and saved VST3 identifiers remain available for older projects. Both paths use the same harmony proposal function and validate results through the existing SDK-backed Editing Profile.

Reviewed published SDK 0.5.0 at `706fd8395183b200f1551cae15e13e27e636ff02` and confirmed the upstream develop head `ff350ad39e1c9db26f300fda907b1f1269d91127`. Upstream changes add standalone composition target selection and phrase audition WAV verification. No equivalent released vocal interchange or local discovery API applies. The installation reference was the SDK worktree draft `docs/OSTF_TOOLS_DISCOVERY_INSTALLATION_DRAFT.ja.md`, SHA-256 `eb7190748799506a2d49c0e66fcd09ca431f67e50a6d68bcbb50a19a2b6e2105`. Studio applies the proposed OS roots, descriptor path, 64 KiB cap, and platform matching for static discovery. Installed packages are shown under OSTF Tools without process launch. Runtime trust, connection negotiation and the portable external reference are still follow-up work. The upstream pin and canonical formats stay unchanged.

The vocal export paths share the existing SVP selection of active vocal notes and lyric alignment. The new exports are VSQX 4 and OpenUtau USTX 0.6. Destination software supplies the voice and phonemizer. VSQX uses unlocked placeholder phonemes and a one-bar pre-roll. Detailed vocal expression mapping is outside this change. [VOCALOID compatibility](https://www.vocaloid.com/en/support/faq/603) · [OpenUtau format](https://github.com/openutau/OpenUtau/wiki/USTX-file-format)

Windows x64 standalone Release built in `build-tools/sdk-native`. The `--native-tools-smoke` passed without a neighboring Scale Editor VST3, and `--bundled-tools-browser-smoke` found all 13 tools without duplicate listings. `--clap-browser-smoke` with the SDK gain fixture passed the custom and selected-folder discovery checks, including a mismatched descriptor directory and duplicate JSON key. CTest `ostf_sdk_pin`, `ostf_studio_synthv_export`, `ostf_studio_guitar_takes` and `ostf_studio_live_session` passed. The vocal export test inspects SVP, VSQX and USTX output and writes its samples to `build-tools/sdk-native/svp-test-output`. The notes smoke and illustrated guide checks passed. The compatibility `OSTFSynthScaleEditor_VST3` built from the same source and passed `ostf_scale_host_resize`, including parity of its scale proposal with the native tool.

The broader `ostf_studio_track_view` returns 239 for the compact chord-review layout with both the new build and the previous `ddf262d` Windows executable. Windows validation app and sample exports are under `build-tools/scale-native-vocal-preview`. Target-app import in VOCALOID/OpenUtau, macOS/Linux discovery, hosted Studio VST3 and installer packaging remain unverified.

## Notes on timeline objects and scan scopes

Continued on `codex/visual-mic-prototype` from `e7f0f42`. Take lanes use the same notebook button, Markdown editor and checklist preview as Project Notes. Their preview widths share the global notes width. Arrangement sections, chords, authored scale events, MIDI clips and audio regions have note badges keyed by their existing IDs. A filled badge indicates content. The transport presents Section, Chord and Scale in that order.

The Production Session schema provides a song-level `notes` string and an extensible `hostExtensions` field. Object memos use Studio's existing Production extension alongside legacy `takeMemos`. MIDI and audio clip keys include their owning track ID. This leaves standalone OSTF Core bytes and existing OSTFP read-only package rules intact.

The plug-in settings show OS-specific default paths and distinguish a configured scan, a single selected folder and fixed local drives. The macOS configured scan includes system-registered AU components. The OSTF Tools default directory suggestions come from the local SDK installation-discovery draft. Discovery counts matching descriptor paths as candidates. It does not load an independent third-party tool from an unfinalized discovery contract.

Reviewed the official SDK scope, the Production Session schema, registries and the developer guide, and upstream develop `8044741e211f029990c58094b6402c16e7219fc1`. The new examples choose eligible prepared clips for offline composition. They do not supply an equivalent memo or OS scanner API. The pinned Studio SDK remains `706fd8395183b200f1551cae15e13e27e636ff02`.

Windows x64 standalone Release built in the existing `build-tools/sdk-native` tree. CTest `ostf_sdk_pin`, `ostf_studio_pitch_demo`, `ostf_studio_guitar_takes` and `ostf_studio_live_session` passed. The two take demos check transport order, preview width and Markdown round trips for take, chord and clip notes. `--project-notes-smoke` and `--clap-browser-smoke <portable_dsp_gain_clap.clap>` passed, including the isolated selected-folder scan. The Copper Mile manual screenshot was captured with `OSTF_OPENING_TAKES_PNG`. The illustrated guide checker verified 62 catalogue entries per language and links in 32 guides.

The local validation executable is `build-tools/timeline-notes-preview/OSTF Studio.exe`. Whole-drive traversal, macOS AU loading, hosted Studio VST3 and distribution packaging remain unverified.

## Mackie XT, scan locations, track views and Markdown links

Continued on `codex/visual-mic-prototype` from `7e9027a`. The standalone controller settings assign separate input and feedback output ports to a main Mackie Control and one XT. The XT occupies the right half when both are active. Each unit has separate feedback state. The transport excludes both reserved inputs from MIDI note capture. The existing main-unit settings keys are retained. [Mackie reference](https://mackie.com/img/file_resources/MCU_Pro-XT_Pro_OM.pdf#page=8)

Settings → Plug-ins opens the existing scanner or edits standard and custom scan locations. VST3 and CLAP use the custom folder list and macOS AU discovery follows the registered system list. The worker reads `scan-folders.xml` in the local plug-in cache directory. The mixer stores bus, return and Cue visibility as a user preference. Routing, sends, monitoring and the Master are independent of this preference. Take menus use the initiating control or the original track context position. Lane headings use take numbers, and authored names remain visible in clips and menus.

Both notes previews link HTTP(S) destinations, Markdown references and heading fragments. Toggling a task preserves both scroll positions in the expanded editor, including horizontal source position. The notes window supports maximization without the previous fixed size ceiling.

Reviewed the official SDK scope, developer guide and develop revision `ede873c5fa8eb2c0fb8527131f9e9df5b20b6ba7`. The newer examples add WAV comparison summaries, reuse the voice-pool session for phrase comparisons and compose four prepared bars into an existing archive. These are example workflows. Studio has no equivalent fixed four-bar offline composition or WAV comparison in the updated operation paths. The port routing, scan preferences, take numbering and Markdown are UI or host behavior. The released SDK pin remains `706fd8395183b200f1551cae15e13e27e636ff02`.

Windows x64 Release built in `build-tools/sdk-native`. Run `OSTF Studio.exe --project-notes-smoke <compact-png> <expanded-png>` for accessible link targets, heading navigation, split-scroll preservation during TODO edits and the existing note save/reload tests. Run `--clap-browser-smoke <SDK gain fixture.clap>` to compare the single-file scan with a custom-only folder scan. The Windows fixture was `artifacts/tools-clap-value-rescan/portable_dsp_gain_clap.clap` from the SDK worktree. CTest `ostf_studio_pitch_demo` exercises the mixer visibility change without affecting freeze and mix behavior. `ostf_studio_guitar_takes` checks take numbering against comp order. `ostf_sdk_pin` and the illustrated guide check passed. The Windows app is at `build-tools/control-workspace-preview/OSTF Studio.exe`. Hardware MIDI surfaces, macOS AU discovery, hosted Studio VST3, installer generation and launch of a real external browser from a link remain outside the verified environments.

## Project Notes chrome and batch freeze feedback

Continued on `codex/visual-mic-prototype` from `2bf8eb1`. The expanded notes window has File, Edit and View menus, an icon toolbar, a draggable split, a heading outline and a status bar. Double-clicking a table cell in the expanded preview changes the corresponding Markdown cell in one Undo step. Escaped pipes remain inside their cell. The supplied M4L reference also contains an outline, text statistics and editable tables. Studio's preview still uses its native Markdown renderer with local image support.

Both batch freeze icons report a reason when the action cannot run, including during transport and when there are no frozen tracks. Batch freeze posts a preparation notice before cloning the requested plug-ins and reports completion or render failure near the toolbar. The renderer continues to enforce its existing 256 MiB session cache budget, and structural edits can invalidate the cache.

Reviewed the official Developer Guide and Portable DSP examples, then verified the GitHub SDK develop revision `9b9f9819efe57e1abc67502d82a66a8a3764581e`. The new standalone CLI batches long PCM WAV comparisons and detects input file changes across batches. It works on explicitly selected WAVs. The Studio freeze path requires a clone of the live plug-in graph and an in-memory track cache. The Markdown is still stored in the existing OSTFP Production notes string. No additional SDK migration applies to these paths; the released Studio pin remains `706fd8395183b200f1551cae15e13e27e636ff02`.

Rebuild Windows Release `OSTFStudio` in `build-tools/sdk-native`. Run `OSTF Studio.exe --project-notes-smoke <compact-png> <expanded-png>`, CTest `ostf_studio_pitch_demo` and `ostf_sdk_pin`, and `python tests/illustrated_guides.py`.

Windows x64 Release built and passed Project Notes smoke, including menu, outline and initial text statistics, search, file encodings and the OSTFP round trip. The updated screenshot shows the escaped-pipe table and the status bar. The pitch demo passed individual and batch freeze/thaw, the playback guard, no frozen tracks, and no additional eligible tracks. The pin and illustrated guide checks passed. The verification executable is `build-tools/notes-toolbar-preview/OSTF Studio.exe`. The table edit dialog, macOS, hosted VST3 and installer packaging were not exercised by the regressions.

## Project Notes files and Arrangement freeze buttons

Worktree `build-tools/sdk-musical-context`, branch `codex/visual-mic-prototype`, starting from `b61d937`. Project Notes uses one editable source for its compact preview and expanded window. The expanded window opens Markdown and text files and saves UTF-8 copies, while the project continues to store its own notes through the existing OSTFP Production field. The expanded views offer Edit, Split and Preview, linked scrolling in Split, search and replace, multiple editable selections, line numbering, wrapping and zoom. The native preview handles tables, checklists, headings with folding, and local images relative to an opened note file. Arbitrary HTML and remote embedded images are outside the native renderer. The supplied Max for Live editor was used to review the feature set.

The Arrangement track header now has one freeze toggle per source track. The main toolbar has separate Freeze All and Unfreeze All buttons. Both call the existing offline renderer and use the existing shared instrument group and eligibility rules. Structural score edits can still invalidate the session freeze cache.

Reviewed official SDK develop `3e6bd762bf2f61bcffd7b3292c92dd53bd351c67`, including the Developer Guide and Portable DSP examples. Lookahead preflight and the PCM chain operate on standalone audio buffers and have no contract for freezing Studio's live plug-in graph. Project Notes still uses the Production notes string. No new SDK boundary applies. The Studio pin remains `706fd8395183b200f1551cae15e13e27e636ff02`.

Build Windows Release `OSTFStudio` in `build-tools/sdk-native`. Run `OSTF Studio.exe --project-notes-smoke <compact-png> <expanded-png>` and CTest `ostf_studio_pitch_demo` for Arrangement freeze button coverage. Run CTest `ostf_sdk_pin` and `python tests/illustrated_guides.py` for the SDK pin and guide links.

Windows x64 Release passed the notes smoke test for Japanese Markdown in UTF-8, UTF-16 text input, empty-file saves, search and replace, task edits in both previews, OSTFP reload and read-only state. The freeze test passed through the track button and both toolbar actions and confirmed the cache contains audio without changing the source score or audio regions. The SDK pin passed (38 inputs, three generated files). The Windows local app is at `build-tools/notes-freeze-preview/OSTF Studio.exe`. macOS, the hosted Studio VST3 and installer packaging were not exercised.

## Project Notes Markdown editor

The left global panel shows a scrollable preview and an icon that opens a resizable window with Markdown source and live preview. Both previews can toggle task markers. The main view has no text entry. The expanded editor can undo a checkbox edit as a one-character source change. Changing projects closes the old editor. Projects with read-only Production companions continue to display their notes and disable editing.

Reviewed the official SDK 0.5.0 pin `706fd8395183b200f1551cae15e13e27e636ff02` and the existing Production notes mapping. The editor uses the existing OSTFP Production `notes` string, with Markdown interpretation confined to Studio. No new schema, extension or SDK boundary. The supplied Max for Live editor and checkbox interaction were reviewed as references. The Studio editor and preview use native JUCE components.

Reproduce with the Windows Release `OSTFStudio` target and `OSTF Studio.exe --project-notes-smoke <compact-png> <expanded-png>`. Either screenshot path can be omitted when running the regression alone.

Windows x64 Release built and passed the notes smoke test. It checks both views' task controls, source edits, the OSTFP round trip and read-only state. The two manual screenshots were captured from the Studio UI. The documentation check passed for 32 guides and the SDK pin check verified 38 source inputs and three generated files. The local executable is `build-tools/project-notes-preview/OSTF Studio.exe`. macOS, the hosted Studio VST3 and distribution packaging were not exercised.

## Built-in OSTF Tools

Started from `cb9db13` in `build-tools/sdk-musical-context`. Twelve of the thirteen bundled editors are now registered, instantiated and attached directly in Studio. They use a Studio session key starting with `ostf-tool:` and the existing tool-slot settings. Previously saved VST3 slots retain their original key and restore through the legacy loader. New insertions prefer the built-in entry. Scale Editor retains its compatible VST3 module and the separate WebView and audition connection.

Reviewed official SDK develop `e09e096a624e19f249a35d31fd9f3a200f79cf50` and the Editing Profile examples. Development SDK adds local MCP access to planar WAV processing. Its standalone PCM operations do not replace the live Studio plug-in graph or the existing project/range render paths. The fixed Studio SDK pin is still `706fd8395183b200f1551cae15e13e27e636ff02`. Direct split and velocity proposals use its common revision 1 encoder and decoder, operation-specific validation and existing commit and Undo. The in-process UI and factory are Studio-owned. This change does not define a new public tool bundle format.

Run `OSTF Studio.exe --native-tools-smoke` for editor opening, session settings, split and Undo, and velocity preview. Run `--bundled-tools-browser-smoke` with the Scale Editor compatibility bundle to verify the thirteen browser entries.

Windows x64 Release standalone built successfully in `build-tools/sdk-native`. Both smoke commands passed from `build-tools/ostf-native-tools-preview/OSTF Studio.exe`. The preview contains the Scale Editor compatibility VST3, FM Synth and GM audition instruments, and demo songs. It contains no VST3 copies of the twelve directly registered tools. The SDK pin check verified 38 upstream files and three generated SDK artifacts. The hosted Studio VST3 build, macOS and distribution packaging were not exercised. Next, separate the Scale Editor's WebView and audition callbacks from its VST3 wrapper and check the global, audio and voicing slots as well as the packaged SDK scale proposal.

## Plug-in browser formats and complete tool builds

Worktree `build-tools/sdk-musical-context`, branch `codex/visual-mic-prototype`, started at `99e00d7`. Build `OSTFStudioWithTools` to stage all 13 compatibility tools alongside the development app. A build of `OSTFStudio` alone can leave the development tool directory incomplete. The scanner now routes single files by format. Full discovery covers VST3 and CLAP on Windows, plus registered Audio Units on macOS. CLAP scan results are discoverable in the browser while the playback adapter is pending.

Reviewed upstream `53acbc148c00605aa545dcb569d0072869670349`, including the developer guide, Editing Profile, Parameter Catalog and Windows CLAP gain fixture. The compatibility Tools pane continues to load the existing modules. The shared SDK's independent parameter catalog concerns authorized live instances and requires a separate host control interface. Newer Portable DSP planar APIs apply to explicit resource-bound PCM. The live Studio graph and installed-plug-in scanner have no equivalent replacement in those APIs. Studio's SDK pin is still `706fd8395183b200f1551cae15e13e27e636ff02`; the pin check verified 38 inputs and three generated artifacts.

Use `--bundled-tools-browser-smoke` to check actual browser rows and `--clap-browser-smoke <absolute-path-to-the-SDK-gain-fixture.clap>` to check individual CLAP discovery in an isolated cache. macOS AU and CLAP discovery, real-device checks and distribution packages require separate verification. [Host design](docs/MULTI_PLUGIN_HOST_DESIGN.ja.md)

Windows x64 Release was linked under an alternate target name because the existing Studio executable was running. CMake generated `OSTFStudioWithTools` with all 13 tool targets. The browser and CLAP smoke commands passed from `build-tools/plugin-browser-preview/OSTF Studio.exe`, using the SDK gain fixture and a compatibility set of 13 existing VST3 tool binaries. The broader `--plugin-focus-smoke <Velocity Shaper.vst3>` opens Scale Editor and Velocity Shaper with FM Synth, then exits 304 at the independent velocity proposal assertion. The unchanged `99e00d7` executable exits 304 with the same test fixtures. A fresh build of all 13 modules and macOS execution remain separate checks.

## 2026-12-05 — Reuse SDK inspection in exchange recovery

The project exchange worker passes the inspected request to inspect_efficient_blob_chunk and retains assemble_efficient_blob for exact coverage and identity. SDK 0.5.0 remains pinned to 706fd8395183b200f1551cae15e13e27e636ff02. Reproduce with the Windows Release ostf_studio_ostfp_tests target and ctest -C Release -R "^ostf_(studio_sdk_exchange|sdk_pin)$". See [the replacement audit](docs/SDK_REPLACEMENT_AUDIT.md#recovery-request-reuse).

## 2026-12-05 — SDK replacement follow-up

On codex/visual-mic-prototype, compared the existing replacements at 6195801 and the SDK-facing paths at 6abc1b0 against the retained 0.5.0 pin. The updated audit records zero additional equivalent replacements in the inspected paths and seven deferred groups. The separate upstream develop snapshot was reviewed without updating the pin. See [the replacement audit](docs/SDK_REPLACEMENT_AUDIT.md).

## Track freeze and unfreeze — 2026-12-02

Right-click an Arrangement or Mixer track header for track freeze or use Track → Freeze all tracks and Unfreeze all tracks. The existing cloned offline transport captures each track after its inserts and before channel mixing. The installed buffers replace live instruments and inserts during normal Arrangement playback. Shared instruments freeze as one group. External MIDI and sidechain participants are excluded. Writes to the original score and media are unnecessary because the bounded float cache lasts for the open session.

Reviewed OSTF SDK 0.5.0 at 706fd8395183b200f1551cae15e13e27e636ff02, the developer guide for stored_renderers.alternatives and render_portable_dsp_serial, and the delayed-inversion example. Those interfaces inspect authored package assets or process explicit PCM with Portable DSP operations. A transient cache of Studio's live VST3 graph stays in Studio. No OSTF/OSTFP schema, package contract or SDK pin changed.

Windows x64 Release uses cmake --build ../sdk-native --config Release --target OSTFStudio ostf_gm_channel_activity_tests --parallel 4. Run ctest --test-dir ../sdk-native -C Release -R "^ostf_(studio_(pitch_demo|track_view|cc_demo|gm_plugin)|gm_channel_activity_tests)$" --output-on-failure. The Windows build and all five selected checks passed. The pitch demo exercises single and batch freeze/unfreeze, score and audio retention, and sample comparison after seek with changed pan and fader. Set OSTF_TRACK_FREEZE_PNG to an absolute path to capture the native frozen header through that test. macOS and package generation are separate checks.

## GM Sound Module 16-part editor — 2026-12-02

The default 16-Part Mixer exposes program, volume, pan, expression, mute and solo for every MIDI channel. The meter bank stays visible in Part Detail, which exposes SoundFont bank MSB/LSB, transpose, fine tuning, pitch bend and sustain for the selected part, plus system level and tuning. The new controls use the existing SoundFont renderer and saved OSTF_GM plug-in state. The published plug-in identifier and program automation parameters are preserved.

Reviewed SDK 0.5.0 at 706fd8395183b200f1551cae15e13e27e636ff02, its developer guide for inspect_visit_playback and the core-visit-note-window fixture in SCOPE.json. These contracts inspect score notes and MIDI references on a Visit. The editor controls a live SF2 instance through the existing Studio VST3 boundary. No OSTF schema, SDK pin or score serialization changed.

Windows x64 Release uses cmake --build ../sdk-native --config Release --target OSTFGMSoundModule_VST3 ostf_gm_channel_activity_tests --parallel 4. Run ctest --test-dir ../sdk-native -C Release -R "^ostf_(gm_channel_activity_tests|studio_gm_plugin|studio_cc_demo)$" --output-on-failure. The Windows build and all three tests passed. Coverage includes the shared-instrument meter isolation, MIDI program callbacks, editing and reloading all 16 levels, bank and tuning recall, and master level reaching the rendered audio. Use ostf_gm_channel_activity_tests --capture <absolute mixer PNG> <absolute detail PNG> for the native editor screenshots. The capture exercises the bundled preview bank. macOS, installer packaging and external DAWs remain unverified.

## OSTF Formant Singer input monitor — 2026-12-02

The redesigned Singer editor shows the aligned lyric, current internal phone, pitch, MIDI channel, received gesture strengths, CC11, pitch bend and recent articulations or breath events. The existing voice, score, part, MIDI CC and expression-depth controls remain available. Studio sends a bounded display-only UTF-8 label before the existing articulation and notes and restores it on seek. File playback retains the aligned lyric in the existing syllable schedule. The snapshot is fixed-size and the render thread never waits on the editor.

Reviewed SDK 0.5.0 at 706fd8395183b200f1551cae15e13e27e636ff02, including the vocal-link inspection and Expression source sampling guide and fixture. The SDK operations concern authored package references or sampled lanes. They do not expose the internal phone being rendered by a live VST3. The change reuses Studio's audible note mapping and leaves the score and plug-in state formats intact.

Windows x64 Release uses cmake --build ../sdk-native --config Release --target OSTFSynthSinger_VST3 ostf_singing_tests OSTFStudio. The Windows build, singing tests, render suite, transport, vocal piano and flagship browser checks passed. The monitor regression sends Japanese metadata, phone and MIDI CC to the native Singer and checks the rendered editor labels and idle state. The command ostf_singing_tests --capture-monitor <absolute PNG> captures the actual editor with received data. The documented screenshot uses test lyrics carried by the same internal input protocol. macOS, external DAWs and hardware listening are separate checks.

## Visual Noise Cancel Mic mode and Visual Rider — 2026-12-02

Line remains the original two-second noise profile. Mic measures three seconds of room tone and reduces cuts in bins dominated by strong foreground sound. Two independent profiles persist in the VST3 state. A legacy single-profile state is loaded as Line. Visual Rider (Ovr2) applies a stereo-linked, gradually changing gain toward a target level, with independent boost and cut bounds, a response control and a minimum activity level. The graph shows input, output and target, with a gain history strip and a moving fader. The effect reports zero additional samples of latency.

Reviewed SDK 0.5.0 (706fd8395183b200f1551cae15e13e27e636ff02) scope and serial gain/delay example. The contract concerns resource-bound rendering and neither implements room-noise analysis nor controls a live plug-in fader. Both effects use Studio's existing VST3 boundary and opaque state.

Build with cmake --build ../sdk-native --config Release --target OSTFFxVisualNoiseCancel_VST3 OSTFFxVisualRider_VST3 ostf_visual_noise_cancel_tests ostf_visual_rider_tests OSTFStudio. Run ctest --test-dir ../sdk-native -C Release -R "^ostf_(visual_(noise_(gate|cancel)|rider)_tests|studio_flagship_browser)$" --output-on-failure. Tests use synthetic inputs at 44.1, 48 and 96 kHz. At 48 kHz Mic mode reduced the 155 Hz fan component by 11.86 dB and preserved the 510 Hz test component to within 0.2 dB. Rider changed stable inputs from -26.75 and -12.91 dBFS to -21.25 and -18.75 dBFS with a -20 dBFS target and checked channel balance, bypass, quiet gaps, boost limits and recall. Both test executables accept an absolute PNG path. The guide assets come from those captures. Physical microphones and instruments, macOS, external DAWs and installer generation remain unverified.

## Visual Noise Cancel — 2026-12-02

Visual Noise Cancel (Ovn1) learns a stationary noise spectrum from two seconds of idle line input. It uses conservative stereo-linked, frequency-dependent attenuation with an adjustable ceiling. Input, Cleaned and Removed let users check the dry signal, processed signal and difference. The applied profile and control values are saved in VST3 state. A sample-rate change requires relearning. Visual Noise Gate (Ovg1) remains a separate effect for quiet gaps.

Reviewed the OSTF SDK 0.5.0 scope and developer-guide serial DSP example at 706fd8395183b200f1551cae15e13e27e636ff02. Live profile capture and spectral attenuation stay behind Studio's existing VST3 host boundary. No OSTF score or SDK change is needed.

In the Windows x64 Release MSBuild tree, build with cmake --build ../sdk-native --config Release --target OSTFFxVisualNoiseCancel_VST3 ostf_visual_noise_cancel_tests OSTFStudio. Run ctest --test-dir ../sdk-native -C Release -R "^ostf_(visual_noise_(gate|cancel)_tests|studio_flagship_browser)$" --output-on-failure. The effect tests use 44.1, 48 and 96 kHz with deterministic hiss and 60/120 Hz hum. On the 48 kHz fixture, the 120 Hz component fell 9.0 dB during playing and the 60 Hz idle component fell 11.6 dB. The 440 and 1975 Hz test tones stay within 0.2 dB of the delayed input. The tests also check residue addition, zero-depth transparency, bypass and profile state restore. The effect test accepts an absolute PNG path for a synthetic-signal screenshot. The bilingual catalogue and installer-choice checks passed. Hardware listening, CPU benchmarking, macOS, external DAWs and platform installers remain unverified.

## Visual Noise Gate — 2026-12-02

Visual Noise Gate (Ovg1) is a new mono/stereo VST3 for quiet intervals on line inputs. Learn measures two seconds of the ungated signal. Apply puts the open threshold 6 dB above the estimated floor and turns on the gate. The detector is stereo-linked. A 4 dB hysteresis band, adjustable reduction, hold and release and a four millisecond lookahead preserve attacks and tails above and around the threshold. A gated interval attenuates the whole signal, and the original input passes while open. The VST3 reports its latency and keeps the same buffer delay when bypassed. Meter drawing is independent of audio gain. The original Gate VST3 retains its parameters and state.

Reviewed SDK 0.5.0 at 706fd8395183b200f1551cae15e13e27e636ff02. The documented serial gain/delay fixture demonstrates package-bound rendering. The live input detector and automatic threshold remain local to the effect and its opaque VST3 state.

To reproduce on the existing Windows x64 Release tree, build with cmake --build ../sdk-native --config Release --target OSTFFxVisualNoiseGate_VST3 ostf_visual_noise_gate_tests OSTFStudio. Run ctest --test-dir ../sdk-native -C Release -R "^ostf_(visual_noise_gate_tests|studio_flagship_browser)$" --output-on-failure. The effect tests verify dry pass-through after delay, learned threshold, 28 dB idle reduction, left/right onset and hold, bypass, state restore and rejection of unstable measurement at 44.1/48/96 kHz. The exe accepts an absolute PNG path and renders the UI with a synthetic decaying note and electrical hum. Catalogue and installer-choice tests passed. Windows hardware monitoring, Studio latency compensation during recording, macOS, other DAWs and installer generation remain unverified.

## Visual Mic controls and Visual Pickup — 2026-12-02

Visual Mic models the U 87 Ai cardioid low cut and a relative proximity contour independently for input and target. Existing parameter IDs and choice indices are retained. The original manufacturer curves remain linked in the editor. The microphone charts and DSP use bounded EQ approximations. Visual Pickup is a new audio effect class (Ovp1) with separate generic guitar and bass libraries and original pickup illustrations. Acoustic body IR replaces the target voicing with WAV convolution, blend, optional body EQ and compression. The original WAV is carried in VST3 state. The plug-in rejects unsupported or empty IRs and falls back to the corrected DI when the slot is empty.

Reviewed upstream OSTF SDK 0.5.0 at 706fd8395183b200f1551cae15e13e27e636ff02, including the documented serial DSP example and fixture. The SDK's portable render contract renders supported resource-bound graphs from an OSTFP archive. This change affects only live plug-in DSP and opaque VST3 state, so it reuses Studio's VST3 host and JUCE signal processing.

To repeat the Windows checks in the existing VS tree, build with cmake --build ../sdk-native --config Release --target OSTFFxVisualMic_VST3 OSTFFxVisualPickup_VST3 ostf_visual_mic_tests ostf_visual_pickup_tests OSTFStudio. Run ctest --test-dir ../sdk-native -C Release -R "^ostf_(visual_mic_tests|visual_pickup_tests|studio_flagship_browser)$" --output-on-failure. Windows x64 Release built both VST3s and Studio in the persistent MSBuild tree. All three targeted CTests passed. The catalogue and installer-choice Python checks passed. Each Visual effect test also accepts a full PNG path for the guide capture. The captures used a synthetic multitone and were visually checked. Windows package generation, macOS builds, external DAWs and listening with physical microphones, guitars and basses require separate verification.

## Visual Mic prototype — 2026-12-02

Visual Mic is a mono/stereo VST3 with Shure SM57, SM58, Neumann U 87 Ai cardioid with low cut off, and a unity reference. The source and target charts are original plots of rounded points from the cited manufacturer data. The chassis icons are original illustrations. The editor reports the source EQ, source, flat and converted spectra, and the selected audible stage.

Windows x64 Release used the persistent `../sdk-native` tree. Build `OSTFFxVisualMic_VST3 ostf_visual_mic_tests OSTFStudio`; run `ctest --test-dir ../sdk-native -C Release -R "^ostf_(visual_mic_tests|studio_flagship_browser)$" --output-on-failure`. Both tests passed. The effect test checks audible mode routing and measured gain at 44.1/48/96 kHz, the per-stage EQ cap, dry/same-model identity, stereo isolation, VST3 parameter state round-trip through the native processor and the editor's Flatten button. The Studio test scans the bundle and instantiates it as an effect. To reproduce the image, run `ostf_visual_mic_tests.exe <absolute output path>`. The test captures all three visible spectra using a synthetic multitone. No listening study or physical microphone, external DAW, macOS or installer validation has been performed.

SDK 0.5.0 at `706fd8395183b200f1551cae15e13e27e636ff02` provides the existing portable plug-in reference boundary. The FFT window, parameter tree and processor coefficients use Studio/JUCE. Model and documentation sources are linked in the bilingual catalogue. The GitHub doc navigation and score PDF guide were independently published at `ffca700`.

## Standalone Pad retirement

The default GitHub documentation was advanced to `a2ecb3e`. The public catalogue links to the current development screenshots and presents the former Lead and Pad banks under Asterism. Published Alpha 3 binaries still have their release inventory.

The development installer catalogue omits Skp1. Studio's browser filters the retired class by vendor and VST3 ID even when an old bundle remains in the host scan cache. The Studio track restore path resolves Skp1 to Asterism and rewrites the assignment on successful load. Asterism reads the historical parameter state, maps the program into its Pad bank and fills Lead-only controls from that Pad preset. The old VST3 is isolated in `PadCompatibilityFixtures` for the regression. The pinned SDK at `706fd8395183b200f1551cae15e13e27e636ff02` was reviewed for portable device references. Replacement and binary VST3 state belong to Studio, with the existing instrument-reference schema.

Windows x64 Release built the stock devices and passed the hosted comparison for two old Pad programs with an edited cutoff. The two-channel rendered output matched within 0.00002 per sample. Browser coverage verifies the retired ID and an unrelated ID with the same name. Run `ctest --test-dir ../sdk-native -C Release -R "^ostf_(knobber_(tests|pad_host|piano_host|organ_host|guitar_host)|studio_(flagship_browser|track_view|vocal_piano))$" --output-on-failure`. The installer catalogue reports 57 devices. macOS, external hosts, in-rack nested device migration and package generation were unverified.

## Flagship rack displays and synth names

Worktree `build-tools/sdk-musical-context`, branch `codex/flagship-rack-displays`, last built baseline `967c50b`. The browser labels are AN Synth, WT Synth, FM Synth and PM Synth Guitar / Organ / Piano. The device catalog still uses the original bundle names and class IDs. Stock VST3 lookup and project recall accept the previous names. The browser regression checks each label and tests name aliases against the correct and incorrect class IDs. Instruments dropped on the chord-voicing tools button now continue through track assignment unless the dragged plug-in is an OSTF Tool. The reported physical synth drop still needs reproduction on an ordinary track.

The velocity meter uses more of the track header. Asterism's oscillator displays show the current waveform and adjacent morph settings. Visual Reverb has a rack-style editor with signal meters, spectrogram and a display Hold control. These are Studio VST3 host and display changes. The pinned OSTF SDK scope and developer guide were reviewed at `706fd8395183b200f1551cae15e13e27e636ff02`. The project reader and plugin fixtures remain the applicable upstream contracts.

Windows x64 Release built Studio and the affected VST3s in `../sdk-native`. The nominal-width velocity meter now reserves 45% of the area available after the track buttons. The vocal-piano smoke check passed at 400, 487 and 760 px. The browser test passed with the new synth labels, old-name lookup and class-ID checks, and filter snapshots for instruments, effects and OSTF Tools. All seven selected instrument and reverb regression cases passed. The 17 current GUI captures are in `../sdk-native/rack-guide-captures`. The documentation is on `codex/current-illustrated-guides`, based on the public main branch. The ordinary browser-to-track mouse drag for a PM Synth and macOS verification are still open.

Use `ctest --test-dir ../sdk-native -C Release -R "^ostf_studio_(flagship_browser|pitch_demo|cc_demo|live_session|vocal_piano|track_view)$" --output-on-failure` for Studio regression and the instrument/reverb cases in the prior entry for the native checks. Set `OSTF_TOOLS_BROWSER_PNG`, `OSTF_INSTRUMENT_BROWSER_PNG` and `OSTF_REVERB_BROWSER_PNG` for the browser. For the lyric header, set `OSTF_LYRIC_HEADER_PNG` and run `--vocal-track-smoke` with `examples/demo-songs/paper-lantern-replies.ostfp`.

## Stock devices in the development browser and recording meters — 2026-12-01

Branch `codex/track-meters-and-bundled-browser`, based on `3bbd3a8`. Windows had an installed copy with the former Lead name, while the latest instrument and effect bundles had built into `StudioEffects/Release`. The standalone now discovers that directory from its own JUCE build layout and prefers its real VST3 classes over duplicates from the system cache. Asterism, the three Physical Modeling Synth instruments and Visual Reverb are tested through the browser filters and plug-in factory. Legacy Pad remains available to existing projects.

The arrangement header’s mixer selects MIDI and audio inputs. Its lower row is available for the main meter. The upper audio controls use the existing recording gain and hardware input meter. MIDI VEL uses positive note-ons from the selected input and playback, including independent channels on a shared output. No routing or score schema changed. SDK 0.5.0 at `706fd8395183b200f1551cae15e13e27e636ff02` provides the portable plug-in identity contract. Development layout, UI metering and discovery priority are local host behavior.

Windows x64 Release: build `OSTFStudio` and the flagship device VST3 targets in the same tree. Run `ctest --test-dir <build> -C Release -R "^ostf_studio_(flagship_browser|track_view|pitch_demo|cc_demo|transport|vocal_piano)$" --output-on-failure`. To reproduce the three manual images, set `OSTF_INSTRUMENT_BROWSER_PNG`, `OSTF_REVERB_BROWSER_PNG`, and `OSTF_AUDIO_HEADER_PNG` to their absolute destinations before running those tests. All six Studio checks and seven instrument/reverb regressions passed on Windows x64 Release. The illustrated guide check verified 58 devices in each language and links in 32 guides. The three captures show the tested build. Physical MIDI and audio hardware, macOS and packaging were not exercised.

## Visual Reverb, Core spatial effects and Asterism — 2026-12-01

Feature branch `codex/flagship-instruments-space`, based on `c8ecd7b`. This worktree uses the existing Windows x64 Release build in `../sdk-native`. The source checkout containing unrelated track-header edits is separate.

- Asterism combines both 188-program banks. The original Lead programs and parameter indices are stable. Its editor draws the played oscillator phases, pulse widths and the FM paths; dragging a trace changes the associated waveform. Skp1 remains available for existing Pad tracks. The three instrument models appear as Physical Modeling Synth - Organ, Piano and Guitar.
- Visual Reverb is the analyzer-led premium effect. Listen measures the routed input for two seconds. Apply writes the algorithm, decay, pre-delay and damping. The wet spectrogram and the 31-band wet/input balance use existing signal taps. Core Reverb and Core Delay identify the standard spatial effects. Existing filenames, VST3 identifiers and stock chain IDs are retained.
- SDK 0.5.0 `706fd8395183b200f1551cae15e13e27e636ff02`. Reviewed SDK scope, developer guide, the VST3 hosting boundary and serial DSP project examples. The portable contract describes plug-in identity and recall, while the native oscillator, editor and space recommendation belong to Studio. No format or SDK update.
- Windows x64 local Release compiled the standalone and all eight affected VST3s. The 11 native/host regressions passed, including moved oscillator pixels during playback, old Lead state, Pad program mapping, matched stereo audio from two independent Pad programs, instrument recall, quiet and antiphase inputs, tempo-dependent suggestions and host automation. Verified the eight built module metadata records against their original class IDs. The installer-choice checks passed six tests, and the bilingual catalogue/link check covered 58 entries per language and 32 guides.
- Windows renders and eight editor images were generated locally. Physical output hardware, third-party DAWs, macOS builds/devices, packaging and release distribution remain unverified in this change. The space suggestions use a small model of four signal textures and 24 procedural examples. A listening study on complete mixes remains open.

Reproduction from a configured checkout (use the build directory and configuration for that platform):

```sh
cmake --build <build> --config Release --target OSTFStudio ostf_knobber_tests ostf_asterism_tests ostf_knobber_pad_tests ostf_knobber_organ_tests ostf_knobber_piano_tests ostf_knobber_guitar_tests ostf_reverb_export_tests
ctest --test-dir <build> -C Release -R "ostf_(asterism|knobber|reverb_export)" --output-on-failure
python tests/installer_choices.py
python tests/illustrated_guides.py
```

The native instrument tests accept a PNG path. For the reverb renders, pass the absolute legacy-named Reverb VST3 bundle and an output directory to `ostf_reverb_export_tests`; this produces the example WAVs and the Visual Reverb, Core Reverb and Core Delay panels.


## Resume a gesture after a tempo change — 2026-12-01

Last verified implementation: `e4fba82` on `codex/formant-singer-japanese`. The Windows standalone, VST3, tests, local package and listening materials below correspond to that revision. The six implementation commits beginning with `ada8b51` are local to the feature branch.

Branch `codex/formant-singer-japanese`. At `61509d6` both development songs lost the first audible part of their accent when starting 96 ticks after the tempo doubled. From 10–30 ms after playback began, comparing a marked note with intensity zero gave 0.00 dB on both songs. The embedded Singer now retains the parsed score clock outside the callback and uses it to restore elapsed gesture time when the destination host BPM agrees with the score. The measured gain became +1.82 dB on glass and +1.96 dB on wind. The regression compares gain with uninterrupted playback at the same musical position for both doubled and halved host tempo (within 0.20 dB). Independent host tempo automation before a jump cannot be reconstructed from a destination BPM alone. Files, input keys and the upstream SDK revision are unchanged from the preceding study.

Reproduce the mid-note excerpt from the feature checkout using this command. For wind, use `wind.ostf` and tick `4416`. For the baseline, build this test driver against the Singer code from `61509d6`. [Compare the two before/after pairs](tests/fixtures/singer-listening/README.md#テンポ変更後の母音から再生する).

```powershell
& ../sdk-native/src/plugins/effects/Release/ostf_singing_tests.exe --render-score tests/fixtures/singer-listening/gestures/seek/glass.ostf new-glass.wav 4896
```

Windows x64 Release built the Singer VST3, native renderer and Studio with the source-matched persistent build. The seven CTests in the playback checkpoint passed in 49.17 s. All 24 listening scores passed the pinned 5.1 schema (AJV 2020, optional format checks disabled). All ten development WAVs matched their checked-in candidates byte for byte; 0.464–3.700 s excerpts took 0.245–0.393 s including startup, peak working set 23.11–23.23 MiB sampled at 10 ms intervals. Three separate holdouts rendered without clipping and were not used for tuning. Audio remains dry 48 kHz mono PCM16, Mei, 100% expression. No new model or voice was introduced.

Latest renders and Windows VST3 ZIP: `build/listening/layer-study/seek-final`. All 18 ZIP entries matched their staged files, SHA-256 `44d1a505e7876728f58771b443a5dcbafe29653e5be8dbb3cabb2e0219bb74c0`. Windows full installer and physical output, CI, and macOS arm64 build/test/package/device remain unverified. The separate development blind sets are in `build/listening/layer-study/seek-development-blind` (ten pairs from two development songs per listener, six blank sheets, no human votes).

Resume the naturalness comparison with the three held-out Studio WAVs in `seek-final`. Record the licensed Synthesizer V voice/version, register, edits, dry export settings and aligned duration. Run `python tools/singer_listening.py build/listening/layer-study/seek-final <matched-reference-directory> <fresh-packet-directory> holdout-river holdout-star holdout-window --listeners 6`. After listeners return their sheets run `python tools/singer_listening.py --summarize <packet-directory>` and reproduce the first repeated timestamp on a development score. There are currently zero reference takes and zero human scores. If investigating expression authoring next, compare two **disjoint accents of the same kind** on one sustained note against the corresponding isolated accents; the reader currently keeps the last event of each kind. Keep that test on glass/wind.

## Sustain and release across a host tempo change — 2026-12-01

Windows x64 Release built Singer, its native tests and Studio. One initial whole-suite run timed out opening a score, which passed on its own in 13.39 s. The complete seven-test run then passed in 71.29 s, including the tempo, pre/post, clipping, note-edit, save/reopen and hosted playback regressions. Build transcripts include the existing MSVC C4819 source-code-page warning.

Branch `codex/formant-singer-japanese`. Starting from `1cfdbc0`, the listening command only accepted a single tempo. The new test driver supplies the score's real BPM/PPQ at each tempo boundary and splits the audio block there. Using that driver with the preceding Singer DSP exposed an audible timing defect. In both development songs we doubled the BPM halfway through the final note and doubled its remaining ticks, preserving the actual sung duration. The fixed-tempo performances fell by 99 and 109 cents 45–15 ms before release; the variable-tempo performances measured 0 cents at the same time. The embedded score player now retimes the sounding and remaining phoneme stages when the live host BPM changes. The two variable-tempo releases measured −99 and −109 cents in the same window, matching their fixed-tempo counterparts. The 10 ms RMS immediately after the tempo change was 93% and 96% of the preceding 10 ms. Regression inputs also halve the tempo. This is Studio voice timing based on the existing OSTF 5.1 tempo and technique contracts at SDK revision `706fd8395183b200f1551cae15e13e27e636ff02`. No schema or SDK update. [Scores and dry audio](tests/fixtures/singer-listening/README.md#音符の途中でテンポが変わる語尾).

Use the build and CTest commands in the playback checkpoint below. To reproduce the before audio with a fresh checkout, build the test driver from this change against Singer.cpp at `1cfdbc0` in a separate worktree. Run `ostf_singing_tests --render-score tests/fixtures/singer-listening/gestures/tempo/glass.ostf <new.wav>` and repeat for wind. The after audio uses both driver and DSP from this change. All 22 listening OSTFs passed the pinned 5.1 schema check. All eight development renders reproduced their tracked WAVs byte for byte. They rendered 2.631–3.700 s of audio in 0.325–0.461 s per process, sampled peak 23.15–23.23 MiB. The three held-out songs rendered without PCM clipping. All used the bundled Mei voice at 100% expression, dry mono 48 kHz/16-bit.

Final local playback files are under `build/listening/layer-study/tempo-final`. The Windows VST3 ZIP in that directory matched all 18 bundle files, SHA-256 `1bfa11399ac8ce8313216b5770b9a79a96a910a3e2a26c01fce75fb4de53d5b9`. Windows hardware output, the full installer, CI, and macOS arm64 compilation/tests/packaging/hardware output remain unverified. Development A/B packets under `tempo-development-blind` have six listeners' blank sheets, eight comparisons per listener across two songs and zero returned ratings. Do not use those sheets for the Synthesizer V decision. Prepare the separate final blind test with `python tools/singer_listening.py build/listening/layer-study/tempo-final <matched-reference-directory> <fresh-packet-directory> holdout-river holdout-star holdout-window --listeners 6`. Matching reference recordings and human ratings are still missing.

Next native timing check: seek into the second half of a held vowel **after** a written tempo change, comparing against continuous playback from the note attack. Continuous tempo changes and fixed-tempo gesture chasing are covered separately. The embedded player currently calculates its elapsed chase offset using the BPM at the seek position. Measure the attack-to-seek interval against the tempo map, keeping arbitrary host transport overrides separate. Keep the three listening holdouts sealed. Multiple written events of the same technique kind on one note still select the last one of that kind.

## Playback and listening checkpoint — 2026-12-01

The Singer now reads its variable-length private articulation and breath messages directly from the incoming MIDI buffer. JUCE 9.0.5's MidiMessageMetadata::getMessage constructs an owning copy; the singer decoder only calls it for messages of at most three bytes. Both legacy and extended articulation still go through the same payload validator. Tests check extended packet sizes and time fields, then exercise the installed VST3 on the Studio transport. No new score fields, SDK revision, model or voice.

Windows x64 Release: built `ostf_singing_tests`, `OSTFSynthSinger_VST3` and `OSTFStudio` in the persistent source-matched VS2022 build (`../sdk-native`). The Ninja checkout points to a different source tree. Seven related CTests passed in 52.61 s. From the feature checkout:

```powershell
& ../cmake-4.5.1-windows-x86_64/bin/cmake.exe --build ../sdk-native --config Release --target ostf_singing_tests OSTFSynthSinger_VST3 OSTFStudio --parallel 3
& ../cmake-4.5.1-windows-x86_64/bin/ctest.exe --test-dir ../sdk-native -C Release -R '^(ostf_singing_tests|ostf_singing_render|ostf_studio_vocal_piano|ostf_studio_open_score|ostf_studio_ostfp_tests|ostf_studio_singer_playback|ostf_studio_transport)$' --output-on-failure
```

The six raw development renders in `build/listening/layer-study/final` reproduced all six checked-in after-WAVs byte for byte. The 2.63–3.70 s development excerpts took 0.37–0.94 s each including startup and state recall; sampled peak process working sets were 23.13–23.21 MiB on this machine. Three sealed holdouts rendered without PCM clipping and were excluded from tuning. Six counterbalanced development packets and empty score sheets are in `build/listening/layer-study/development-blind` (0 of 36 rated pairs). The local Windows VST3 ZIP `build/listening/layer-study/OSTF-Formant-Singer-win-x64.zip` matched all 18 staged files, SHA-256 `3c632eed21c8ce4a1fe0c87d4e8d75268c452c9f47bde924c5c78fe71b99d7d9`. Windows physical-device singing and full installer packaging, macOS arm64 build/test/package/device, and CI are unverified for this change.

For final comparison, use the three holdout OSTFs and Studio WAVs named `holdout-river`, `holdout-star` and `holdout-window`. No licensed Synthesizer V reference WAVs or human ratings were available locally. Record the reference voice, tuning and render settings, then run `python tools/singer_listening.py build/listening/layer-study/final <reference-directory> <fresh-rating-directory> holdout-river holdout-star holdout-window --listeners 6`. See the [listening protocol](tests/fixtures/singer-listening/README.md) for blinding, scoring and repeated complaints. Store the key with the organizer. Recreate omitted local WAVs from the tracked scores with the native render command below.

## Written accent on a Japanese sibilant — 2026-12-01

Windows x64 Release built for native tests, VST3 and Studio. The seven singer/Studio CTests passed in 41.65 s. The pinned OSTF 5.1 JSON Schema validated all 20 listening scores using AJV 2020 with optional formats disabled.

At `5eb18ac`, an accent covering just the authored 120-tick consonant in glass “そー” and wind “しろく” produced 0.00 dB of gain on the hiss in both dry renders. An in-note split now retains the accent on its unvoiced component. In the first 5–30 ms the gain is +2.15 dB for glass and +2.18 dB for wind, measured against the corresponding unaccented consonant. From 15 ms inside the following vowel to the end of each file, samples are identical to the unaccented version. The two-song regression also exercises the longer 240-tick consonant. The pre-beat pickup and ordinary CV paths keep their previous behavior. The score and SDK boundary are the same as the preceding two studies. [Sources and paired WAVs](tests/fixtures/singer-listening/README.md#そしの子音を強める). Reproduce with the render command below, substituting `gestures/consonant` for `gestures/timing`.

## Time a scoop, fall or accent inside a held note — 2026-12-01

At `ada8b51`, a halfway accent rendered identically to a full-note accent in both glass and wind. A first-half fall also lasted to note-off. The same note-level OSTF 5.1 technique fields and SDK revision documented below now drive the written interval, including on a Studio transport seek. At 20–50 ms after the written accent onset, RMS rose 1.62 dB over the straight take in both songs. Before onset the PCM matched the straight take through the 1 ms timing tolerance. At 45–15 ms before the end of a first-half fall, pitch differences from each dry take measured −99 and −74 cents. At 75–105 ms after the boundary both differences measured zero. Straight and full-note controls, including the four-gesture combination, matched the preceding revision byte for byte.

Windows x64 Release, persistent `../sdk-native` build: singer tests, VST3 and Studio built. Seven selected CTests passed in 47.12 s, including hosted seeks before, during and after all four gesture kinds. The native render regression checks both tuning scores and note-external events. [Scores and paired audio](tests/fixtures/singer-listening/README.md#伸ばした母音の途中でアクセントを付ける). From this checkout run `../sdk-native/src/plugins/effects/Release/ostf_singing_tests.exe --render-score tests/fixtures/singer-listening/gestures/timing/glass.ostf <fresh.wav>`; substitute wind for the second song. Human A/B against matched Synthesizer V recordings is pending.

## Independent Japanese vocal gestures — 2026-12-01

Windows x64 Release: built the native singer tests, VST3 and Studio in this checkout's persistent VS2022 tree. All seven singer/Studio CTests passed in 41.00 s after preserving note-window metadata at zero vibrato intensity. The native render test also checked silent removal of each gesture independently. Exact build and test targets are in the timed-vibrato section below.

Baseline `b145040` rendered accent followed by vibrato identically to vibrato alone on both tuning songs. Reversing their order produced accent alone. Four distinct gestures now retain their independent depths during native synthesis and hosted MIDI playback. Reversing all four produced byte-identical audio. Adding the accent to late vibrato raised the first 50 ms RMS by 1.67 dB in glass and 1.24 dB in wind. The five controls (plain, vibrato, scoop, fall, accent alone) matched the original WAVs byte for byte on each score. Peak magnitudes for the four-gesture renders were 15248 and 14880 in signed PCM16. Tests remove each gesture independently. The primary articulation remains available to earlier Singer versions.

The pinned official SDK 0.5.0 revision is `706fd8395183b200f1551cae15e13e27e636ff02`. Reviewed its scope, developer guide, Python score reference and vocal-reference tests. The historical 5.1 schema and shipped shared-lyrics fixture use the existing `vocalPerformances[].techniques` array. The SDK checks references but supplies no acoustic combiner or envelope. Studio resolves note IDs and clip timing before playback and combines pitch in cents and accent in amplitude. The project writer and vocabulary are unchanged.

## Timed vibrato on sustained Japanese vowels — 2026-11-30

Last verified implementation: `9614919` on `codex/formant-singer-japanese`, following automatic pickups `e9d08e7`, in-note IPA timing `ed31e1c` and written pickups `de220d8`.

Final Windows x64 verification: all 7 selected CTests passed in 32.30 s, including actual hosted VST3 playback at three seek positions. The tempo-map test crosses a tempo change inside one vibrato interval; the wire test verifies the legacy articulation and the timed event have the same sample position. The persistent Visual Studio 2022 tree `../sdk-native` points to this feature checkout; the existing Ninja tree points elsewhere. The CP932 C4819 compiler warning in Singer.cpp remains. All 14 checked-in listening scores passed Studio's historical 5.1 schema. Eight candidate files matched the versioned audio byte for byte, and all three held-out renders reproduced. Final test-process times including startup were 0.33–2.03 s for the 2.63/3.70 s tuning excerpts with 22.88–22.95 MiB sampled peak working sets. These wall times varied with workstation load.

The verified Windows VST3-only ZIP is `build/listening/expression-study/verified/OSTF-Formant-Singer-win-x64.zip` (18 files, SHA-256 `ad36581d3d4399e912ab757d6641662c8eb983c9f1611f1a122a975ebefbb517`). Each extracted file matched the staged bundle. A full installer and physical speaker output were not verified. macOS arm64 compilation, tests, package generation and real-device output were not run. No matched reference WAV or human result has been supplied.

Before this change (`de220d8`), moving vibrato halfway along the last note produced exactly the same WAV as vibrato over the whole note in both development songs. With the revised native singer, the first PCM16 difference against the unmodulated recording occurs 450.69 ms into the glass note and 238.90 ms into the wind note. The specified offsets are 450.00 and 238.10 ms. The previous implementation diverged at 90.98 and 91.01 ms. The full-note takes still match their previous files byte for byte. [Scores, reference settings and before/after audio](tests/fixtures/singer-listening/README.md#ロングトーンの後半にビブラートを入れる)

The released 5.1 schema's `vocalTechnique` supplies clip-relative `start`, `duration`, `kind` and a targeted note. SDK 0.5.0 at `706fd8395183b200f1551cae15e13e27e636ff02` covers vocal references but supplies no acoustic vibrato planner. Both Studio playback and the embedded singer use the same tick-to-time planner. The 20 ms boundary smoothing, vibrato phase and MIDI transport messages reside in Studio. Existing clips and project state reopen through their original readers. Overlapping techniques on the same note still follow the previous single-delivery selection.

Reproduce with the Windows Release build and CTest commands in the next section. Render `tests/fixtures/singer-listening/vibrato/late/{glass,wind}.ostf` using `ostf_singing_tests --render-score <input> <new.wav>`. The hosted regression seeks before, inside and after the written gesture and compares actual VST3 output against intensity zero. Source edits, transport state, OSTF/OSTFP reopen, MIDI articulation, pitch, duration, release silence, breath and clipping have independent regressions. No UI controls or file formats changed.

Final listening remains pending. Three held-out songs are in `build/listening/expression-study/final/holdout-*.wav`, with their unchanged scores in `tests/fixtures/singer-listening`. Six randomized development packets for the late-vibrato comparison are in `build/listening/expression-study/blind-development`. The first step for the human comparison is to obtain three licensed dry Synthesizer V renders of those same scores and log voice, tuning and render settings. Then run `python tools/singer_listening.py build/listening/expression-study/final <reference-directory> <new-output> holdout-river holdout-star holdout-window --listeners 6`. Collect listener sheets before revealing the key. In a fresh checkout, regenerate the three Studio WAVs with the render command first. For a new tuning cycle, reproduce a reported timestamp on a separate development score, checking which singer and which gesture drew the comment. Model changes still require matched evidence.

## Japanese phrase-onset alignment — 2026-11-30

The subsequent pre-beat case uses a 96-tick s/ɕ ending exactly on the note. At `ed31e1c`, that edit was inaudible (97 / 85 ms, silence in the rest). With the written pickup the glass and wind windows begin at −11 / −13 ms and the pre-beat RMS reaches −37.4 / −40.7 dBFS. The tests move the pickup between 64 and 96 ticks, check the preceding silence, and reject one crossing the previous note. The 7 Windows x64 CTests passed in 26.08 s. The [onset study](tests/fixtures/singer-listening/README.md#休符後のそとし) contains 6 editable inputs, the original dry audio and the three timing variants. Re-render with `ostf_singing_tests --render-score <input.ostf> <new.wav>`. All six output files matched the checked-in candidate bytes. On this host the two 3.70 / 2.63 s excerpts took 0.29–0.33 s, including startup and state recall, with sampled peak process working sets of 22.73–22.86 MiB. All 12 study/evaluation source scores passed the pinned 5.1 JSON Schema (AJV 2020, optional URI and date-time formats disabled).

Windows build: `cmake --build ../sdk-native --config Release --target ostf_singing_tests OSTFSynthSinger_VST3 OSTFStudio --parallel 3`. Tests: `ctest --test-dir ../sdk-native -C Release -R "^(ostf_singing_tests|ostf_singing_render|ostf_studio_vocal_piano|ostf_studio_open_score|ostf_studio_ostfp_tests|ostf_studio_singer_playback|ostf_studio_transport)$" --output-on-failure`. Packaging: local standalone VST3 ZIP in `build/listening/consonant-study`, 18 files compared byte for byte with the staged bundle. The full installer, physical output and macOS arm64 build/test/package/device are unverified. There are three dry holdout renders in `build/listening/consonant-study/final`, with no tuning on those songs. Six anonymized development packets were prepared; there are zero human ratings and zero matched Synthesizer V references.

At `e9d08e7`, changing the score to specify a 120-tick IPA consonant produced byte-identical audio to the automatic pickup on both tuning excerpts. The singer now resolves a contiguous s/o or ɕ/i pair in a single aligned note against the clip-relative ticks and the tempo map. On glass and wind the first periodic windows moved to +63 and +47 ms for intended vowel boundaries at +75.0 and +59.5 ms. Tests also move each boundary to 240 ticks, omit the optional note reference, and exercise fallback for an unsupported alphabet. The hosted test saves and reopens the score and measures whether the same interval contains frication or a pitched vowel. All seven relevant CTests passed (25.24 s). Pinned contract examples include lead and backing voices at different clip starts in `tests/fixtures/ostf52/30-special-tracks-shared-lyrics.ostf`.

On revision `3e3b3d8`, the glass and wind tuning variants had silence before the post-rest そ and し. The first sustained near-pitch window started 97 and 85 ms after the beat. The new score scheduler placed an isolated consonant in the rest and kept the vowel and note-off on the written grid. Window starts moved to −11 and −13 ms (20 ms windows straddle the beat). Pre-beat RMS in the −40 to −5 ms window was −37.1 and −35.4 dBFS. Compare the dry files in `build/listening/consonant-study/{glass,wind}-{before,after}.wav` locally. The scores are the glass and wind fixtures with the post-rest lyrics specified by `pickup_score` in `tests/singing_render.py`.

The reviewed SDK 0.5.0 revision is `706fd8395183b200f1551cae15e13e27e636ff02`. Its core vocal-reference validation and fixtures describe lyric, voice and note relationships. Acoustic onset planning uses Studio's existing tempo map and private singer articulations. The score, MIDI exports and direct keyboard input retain their existing timing.

## Native Japanese Formant Singer listening work — 2026-11-30

Last verified implementation revision: `bdcd108`. Windows x64 Release passed all seven relevant CTests in 19.66 s, including the real Studio save/reopen → PreviewTransport → VST3 signal and clip-filter controls. All six comparison scores passed Studio's pinned 5.1 JSON schema. The earlier MSVC C4819 warning remains in Singer.cpp on this CP932 host; the Japanese playback regressions passed. No external audio transfer, release, or merge was performed.

On the two tuning scores, the first sustained near-pitch window for the initial が and ウィ began approximately 2 ms and 38 ms after the note boundary; the two post-rest vowel/glide entries yielded 0 ms by this detector. This is a windowed periodicity observation, not an annotation of the start of the vowel. Reproduce using 20 ms mono windows advanced by 2 ms, decimate to 12 kHz, test normalized correlation at the nearest integer lag for the written pitch (>0.70), RMS >90 PCM16 units, and retain the first of three consecutive matches. Compare the same landmarks and times with the reference when received.

Branch `codex/formant-singer-japanese` started at `6195801` in the clean SDK worktree. The unrelated track-header/manual working tree is separate. Render baseline `e3baa17`, voiced kana `43c7fa2`, geminate sibilants `8b19cfc`, recorded w-glides and edit regressions `2bd9ff6`, release-tail contract `513385f`. The [listening kit](tests/fixtures/singer-listening/README.md) includes raw baseline/candidate WAVs and fixed tuning and evaluation scores. Baseline and improved files can be regenerated independently; the reference release is a local 48 kHz, 256-sample, 16-bit dry mono render of the saved first part with Mei and 100% pitch expression.

Studio's vocal/phonetic editor writes lyric units in `OstfpPreview.cpp`. `PreviewTransport::makeMidiTimelines` resolves their note IDs, allocates phone intervals and emits articulation plus MIDI. The plug-in's score reader builds the same pronunciation through `lyricsFor` and renders through the same voices. Mei uses the supplied MMDAgent HTS-derived CV recordings (CC BY 3.0); KAL16 and user CV folders remain available. Pronunciation and timing preparation run before audio processing. The pin is official SDK 0.5.0 `706fd8395183b200f1551cae15e13e27e636ff02`. Reviewed its SCOPE, developer guide, `sdk/reference/python/score.md` and vocal reference cases in `sdk/python/tests/test_bytes.py`. `validate_core_vocal_references` inspects candidate Core document/voice references. It does not render historical OSTF 5.1 voice banks, kana or PCM. These changes use the existing Studio reader and pinned 5.1 schema. The four original authored .ostf scores passed that schema.

On both tuning songs, decomposed kana now produce identical PCM to the composed spelling. Previously the two encodings selected different recordings. The interiors of the っ in あっさり and まっしろ changed from digital silence to −41.7 and −34.5 dBFS RMS respectively, with timing preserved. Both ウィ/イ and ウェ/エ comparisons were byte-identical before correcting bank keys and differ afterwards. Samples after the old 30 ms host tail were still audible (−44.3/−43.9 dBFS RMS over 30–44 ms). The host now receives the full 44 ms release.

Windows x64 Release, existing MSVC tree for this checkout: `cmake --build ../sdk-native --config Release --target OSTFStudio OSTFSynthSinger_VST3 ostf_singing_tests --parallel 3`. `ctest --test-dir ../sdk-native -C Release -R "^(ostf_singing_tests|ostf_singing_render|ostf_studio_vocal_piano|ostf_studio_open_score|ostf_studio_ostfp_tests)$" --output-on-failure`. Native tests cover score/plugin state recall, deterministic re-rendering, phonetic edits, measured pitch, duration, expression, rests and clipping. The two tuning excerpts are 3.70 s and 2.63 s; single process runs including startup/state recall took 422 and 321 ms, sampled peak working set 22.7 MiB each (10 ms sampling, environment-specific). The Windows VST3 bundle was staged locally. Full installers and physical audio output were not verified; macOS arm64 build/tests/package/device and CI remain unverified.

Before breath support at `9e141fd`, adding a scored inhale during the rest on each tuning song yielded the same PCM as an unmarked rest. Both the embedded player and Studio's hosted VST3 now render explicit `vocalPerformances[].breathEvents` (OSTF 5.1 schema definition `vocalBreathEvent`). The 110-tick inhale measured −33.2 dBFS RMS at intensity 0.65 on both tuning scores. Samples outside the interval and zero-intensity renders matched the original. A separate score with an inhale and vibrato was frozen for final listening. The five original scores plus the marked development example are portable OSTF 5.1. No changes to SDK or score format. Studio's test opens, saves, reopens and plays its real Windows VST3 with and without the marker.

Rerun the CTest expression above with `ostf_studio_singer_playback` and `ostf_studio_transport` also selected. The local Windows plug-in archive is `build/listening/OSTF-Formant-Singer-win-x64.zip` (18 staged files, all hashes checked). Generate the same bundle via the VST3 build target, then ZIP the complete staged directory including its notices. The local unblinded evaluation renders are in `build/listening/breaths/holdout-*.wav`. The kit generator was exercised on six counterbalanced development packets, with no listener responses. Peak working set figures above are short process samples, not hard upper bounds.

Human listeners 0, licensed Synthesizer V reference WAVs 0. No Synthesizer V installation was located in the checked Windows program/registry locations. The three final scores have not been used for tuning. The next comparison needs matching reference exports, recorded voice/settings and completed anonymous sheets. Run the final kit command in the listening guide, then `python tools/singer_listening.py --summarize final`. Investigate the most frequently reported timestamp in a fresh development example. For word onsets after a rest, measure the first sustained vowel against the scored beat on Mei and the reference before changing consonant lead-in. Model replacement has not been justified by a matched listening comparison.

## 2026-11-30 — Replace existing Studio operations with SDK 0.5.0 calls

Branch `codex/sdk-musical-context`, starting at `d32f07e`. The package inspector and history worker now read declared companions through the SDK inventory, with a tested precision fallback for previously readable Manifests. History restoration uses the SDK member-identity check. Proposal review reads the SDK Score title. Generation retry uses the immutable Submit's SDK digest and retains compatibility with the existing receipt database. [Audited entry points, API revision and seven deferred comparisons](docs/SDK_REPLACEMENT_AUDIT.md)

Windows x64 Release built the standalone `OSTFStudio` target and `ostf_studio_ostfp_tests`. In the configured GUI tree, run `ctest -C Release --output-on-failure -j 3 -R "^ostf_(sdk_pin|studio_(ostfp_tests|52|sdk_.*))$"` with the companion tools installed for the copy-tools test. The 33 matching cases passed, including native writer, history, proposal exchange, generation job, compatibility and UI smoke tests. CI, macOS arm64/x86_64, package generation and physical audio/MIDI hardware were unverified for this change.

## 2026-11-30 — Read each participant's parts in a prepared rehearsal

On `codex/sdk-musical-context`, open the [band rehearsal project](examples/score-interchange/band-rehearsal.ostfp), choose **Session parts**, then compare the drummer's part in `first` and `second`. The second visit begins at performance tick 720 and returns to source tick zero. A listener has an empty assignment. **Audio model and comps** also starts at the saved visit. [Japanese walkthrough](docs/manual/README.md#sdk-session-parts)

The official default branch was reviewed at `ca9c5343f71b25a5087fe7c519109bed59dd5f31`. The latest published SDK remains 0.5.0 at `706fd8395183b200f1551cae15e13e27e636ff02`. The C++ prepared-route reader gates the command. The Python worker calls `open_project` and `inspect_prepared_session_route` on the same retained bytes. The example uses the notes and plan from `rest-on-repeat.ostf` with document ID `band-rehearsal` and revision `r1`. Its prepared snapshot was authored and attached using the SDK's draft fixture tools and migrated to OSTFP 2.0. The regression test compares the released embedded score with the source example.

Live session history still requires independently authenticated authority. The general baseline SDK history API accepts a trusted positionless 0.7 prepared snapshot and authenticated sender, while the rehearsal view reads a 2.0 package with a saved starting visit. Generation-service resource transport and real-time DSP/Expression processing also remain open.

Windows x64 Release built Studio and its native test host. Reproduce the nine selected CTests with `ctest -C Release --output-on-failure -j 2 -R "^ostf_(sdk_pin|studio_(languages|ostfp_tests|sdk_(writer|overview|performance_tools|session_parts_ui|visit_parts_ui|visit_window_ui)))$"`. The session UI test changes visits and participants, checks the drummer and listener displays, and opens the audio inspector at the saved start. The worker tests cover the official prepared-route fixture, the band example, an omitted roster and an unknown assigned track. macOS validation is outstanding.

## 2026-11-30 — Compare the WAV stored for a DSP render alternative

On `codex/sdk-musical-context`, open the [official retained-render project](tests/fixtures/sdk/05-dsp-fallback.ostfp) and choose **Expression and Portable DSP**. **Compare stored WAV** compares the WAV bound to the same alternative, device and graph IDs in another OSTFP. **Save stored WAV** extracts the original bytes from the current project. The same commands work on a released 2.0 copy of the 1.4 example. The audio-model overview now shows saved alternatives in both editions. [Japanese walkthrough](docs/manual/README.md#sdk-stored-render)

The upstream default branch reviewed was `8716b53e04e90087993905cb89ab6f3a68eb6ebe`; the published SDK pin remains `706fd8395183b200f1551cae15e13e27e636ff02` (0.5.0). Studio uses the public host inventory, stored render inspection and `resolve_resource`. The SDK's `verify_draft_dsp_fallback_replacement` and related adoption operation require historical draft packages. Current-edition whole-replacement verification and adoption, real-time DSP and Expression processing, authenticated generation-service resource exchange and distributed-session history remain open.

Windows x64 Release built `OSTFStudio` and `ostf_studio_ostfp_tests` and all nine selected CTests passed. Reproduce with `ctest -C Release --output-on-failure -j 2 -R "^ostf_(sdk_pin|studio_(languages|ostfp_tests|sdk_(writer|overview|performance_tools|pcm_evidence|external_asset_ui|dsp_fallback_ui)))$"`. The performance test exercised matching and changed WAVs, edition-to-edition comparison, corrupt or unbound resources, a different graph, and extraction with source preservation. The UI smoke test opened the fixture and checked the selector and both actions. macOS validation is outstanding.

## 2026-11-30 — Check separately supplied project assets

On `codex/sdk-musical-context`, open the [shared reference example](examples/score-interchange/external-reference.ostfp) and use **Verify project resources → Check local file** with the [reference WAV](tests/fixtures/sdk/pcm/reference.wav). The official host inventory supplies the asset IDs. `inspect_supplied_ostfp_external_asset` checks the user-selected bytes on the original snapshot. A declaration without a digest produces a fingerprint only. The reader retains its existing `onMissing: fail` behavior. The sample pairs the official expanded 5.4 score with the existing PCM fixture through a standard optional external declaration.

The official default branch was reviewed at `c7865652bb9bb18cc754e1e0e7e4f1f115ebcce3`; SDK 0.5.0 at `706fd8395183b200f1551cae15e13e27e636ff02` remains its latest published SDK. Generation-service authentication and resource transport, live DSP and Expression processing, and authenticated distributed-session history remain open.

Windows x64 Release built Studio and its native test host. Ten CTests passed: SDK pin, project tests, languages, performance tools, PCM evidence, provider, provider UI, generation job, exchange and the external-asset UI. The UI test opened the example through Studio and found its external file selector. The native test checked both file editions, a one-byte difference, an unknown asset ID, an empty file with no reference hash, and refusal above 64 MiB. Run `ctest -C Release --output-on-failure -R "^ostf_(sdk_pin|studio_(sdk_(performance_tools|pcm_evidence|provider|provider_ui|generation_job|exchange|external_asset_ui)|languages|ostfp_tests))$"` in the GUI build tree. macOS was not tested.

## 2026-11-30 — Use an Expression interpretation in the open arrangement

On `codex/sdk-musical-context`, the Expression window can place a clip with the proposed note velocity into an editable song. `interpret_expression_velocity` runs the existing scope and protection checks. Only a proposed result may expose the captured output of `write_draft_core_note_velocities`. Studio checks its digest, reopens it through the SDK, limits the picker to the bound track and clip, and uses the same placement and undo transaction as a candidate clip. Selecting another interpretation invalidates the preview. Generation jobs can now open Expression and Portable DSP on the retained verified or reconciled bytes. The [offline walkthrough](docs/manual/en.md#sdk-expression-dsp) uses the 80 → 60 note in the Expression fixture.

Upstream develop was checked at `eaf7f4eba555ae58ba32036ec1461e7bf3ab532e`. Its latest published SDK remains 0.5.0 at `706fd8395183b200f1551cae15e13e27e636ff02`. Remaining work includes applying complete Expression lanes and DSP graphs to live processing, authenticated generation-service transport, resource transfer and authenticated distributed session history.

Windows x64 Release built the standalone app and native test host. Nine CTests passed. The performance test placed the interpreted phrase from both Core 5.4 and 6.0 packages into a 480 PPQ song, checked its saved notes and restored both sides of the edit. The provider UI test exercised placement, switching to a conflicting interpretation, and opening the DSP controls on the reconciled output. Reproduce with `ctest -C Release --output-on-failure -R "^ostf_(sdk_pin|studio_(sdk_(writer|generation_job|performance_tools|arrangement_copy|provider_ui)|languages|ostfp_tests|piano_edits))$"`. macOS and hardware playback remain unverified.

## 2026-11-30 — Place a verified candidate clip in the open song

On `codex/sdk-musical-context`, a Generation Exchange job can copy a pitched clip from its verified output into the open editable song. **Place MIDI clip...** selects the clip, destination track and position. It works after candidate verification and after a successful comparison. Placement uses the public SDK package and score readers, then the same projection as saving an editable clip. Studio’s paste transaction allocates new IDs, rejects overlaps and records a score edit for Undo and Redo. Exact tick conversion also covers note gates and controller events when the songs have different PPQs. The [manual](docs/manual/en.md#sdk-generation-job) describes the offline exercise.

The upstream default branch was reviewed at `3f586ad83e55e82cf096fba9c7e2985642145b8c`. The published SDK pin is 0.5.0 (`706fd8395183b200f1551cae15e13e27e636ff02`). Further integration includes applying candidate DSP and Expression changes to an unsaved session, authenticated distributed session history, and generation-service authentication and resource transfer.

Windows x64 Release built the standalone app and native test host. Eight CTests passed: SDK pin, SDK writer, generation job, arrangement copy, provider UI, languages, OSTFP project tests and piano edits. The provider UI test selected the second clip from the verified sample. The writer test checked placement and before/after restoration, exact PPQ conversion, overlap and inexact-grid refusal. Reproduce with `ctest -C Release --output-on-failure -R "^ostf_(sdk_pin|studio_(sdk_(writer|generation_job|arrangement_copy|provider_ui)|languages|ostfp_tests|piano_edits))$"`. macOS, external generation-service transport and hardware playback were not tested.

## 2026-11-30 — Reconcile competing gain and expression edits

On `codex/sdk-musical-context`, the 5.4 Generation Exchange job compares edits within Portable DSP and Musical Expression companions identified by the SDK host inventory. Independent changes to gain nodes or expression points are retained together. For a competing value, the comparison shows the node or lane, JSON pointer and both values. **Choose parameter values...** lets the user inspect the original and select a value for each conflict. Choices belong to the exact base, edited archive and output used in that review. The result must pass the public SDK musical snapshot reader before it can be saved. The [offline exercise](docs/manual/en.md#sdk-generation-job) includes a saved project with two competing values and two independent edits.

The official default branch was checked at `3f586ad83e55e82cf096fba9c7e2985642145b8c`. The published SDK pin is 0.5.0 (`706fd8395183b200f1551cae15e13e27e636ff02`). The SDK supplies document roles, project identities and archive validation. Choosing values is Studio behavior. Other conflicts, including changes to point timing and node layout, need separate review. Remaining integration includes applying changes to the unsaved arrangement with undo, authenticated session history and provider authentication/resource transfer.

Windows x64 Release built the standalone application and native test host. Seven distinct CTests passed across two runs. The final run covered the SDK pin, project reader, generation job, languages and provider UI. The provider and exchange tests also passed. The UI test made one saved and one candidate selection in the actual dialog. The data tests reopened the resulting project, checked exact parameter bytes, and refused stale choices and overlapping structural edits. Reproduce the feature checks with `ctest -C Release --output-on-failure -R "ostf_studio_sdk_(generation_job|provider_ui)$"`. macOS and a deployed generation service were not tested.

## 2026-11-30 — Compare a generation candidate with later saved edits

On `codex/sdk-musical-context`, use **Compare candidate with saved edits** in the generation job. Select the publication notice, the candidate carrier and the independently saved OSTFP 1.4. The public SDK projects the saved project to its musical snapshot. Studio compares it with the request’s verified base and the candidate’s verified output. In the [offline walkthrough](docs/manual/en.md#sdk-generation-job), using the parent as the edited project reports no local changes. Using the carrier reports that the candidate is already present.

When both sides edited a project with the same layout, Studio can combine complete documents and a project title, check the combined bytes with the SDK, and save a separate musical project. Divergent edits to one document or to the title require manual resolution. Resource and layout changes that need review are identified before saving. The source archives retain their generation history. A change to the saved input after review requires another comparison. The SDK remains pinned to the published 0.5.0 source `706fd8395183b200f1551cae15e13e27e636ff02`. The public default branch was checked at `3f586ad83e55e82cf096fba9c7e2985642145b8c`.

Remaining integration includes unsaved arrangement edits and field-level conflict resolution, authenticated Distributed Session history, and generation-service authentication and resource transport.

Windows x64 Release built the standalone app and the native test host. All seven selected CTests passed (SDK pin, languages, project open, exchange, provider, generation job and provider UI). The UI test selected the edited project in the actual generation job dialog. The native save test reopened the combined output, checked its member bytes, and rejected both a conflicting DSP edit and an input with changed contents but the same length. Reproduce the generation tests with `ctest -C Release --output-on-failure -R "ostf_studio_sdk_(generation_job|provider_ui)"` in the GUI build tree. macOS and a deployed provider were not tested in this change.

## 2026-11-30 — SDK 0.5 Visit Parts and reviewed generation output

On `codex/sdk-musical-context`, open [Rest on repeat](examples/score-interchange/rest-on-repeat.ostf) and query performance ticks 0–1200 in plan `repeat`. There are three notes on the first pass and one on the second. The SDK returns the original source gate for each. The new capability also covers silent defaults and fully resolved per-track Parts; open Parts and Clip Choices remain outstanding. The pin uses the SDK 0.5.0 release source `706fd8395183b200f1551cae15e13e27e636ff02`; upstream recorded the published assets at `3f586ad83e55e82cf096fba9c7e2985642145b8c`.

Use the [generation job walkthrough](docs/manual/en.md#sdk-generation-job) to compare a candidate against the submitted project. The sample lists changes in the manifest, expression and DSP documents. Saving the reviewed result writes the complete verified output context as an OSTFP copy. The source, delivery archive and active edits are separate. Remaining work includes applying a reviewed change to an already edited arrangement, authenticated Distributed Session history and generation-service resource transport.

Windows x64 Release built the standalone app and native test host. All 27 `ostf_studio_sdk_*` CTests passed, along with the SDK pin and language checks (29 tests total). The visit reader passed all 43 official cases. The generation test compared the saved project byte for byte with the delivered output and checked that saving over the delivery archive is refused. The app tests exercised per-track rests and the change preview, including when the save button becomes available. The pin check matched 38 upstream files and three generated artifacts. The Python bundle and both JavaScript modules reproduced from the release source. macOS and an external generation service have not been tested in this change.

## 2026-11-30 — Generation Exchange client jobs

On `codex/sdk-musical-context`, **File → Generation providers → Check a saved Submit → Open generation job** sends the selected Submit, reads locally retained receipts, polls status, requests cancellation and checks a delivered candidate OSTFP with the public SDK. Reopen with the original project, Submit, request member and endpoint. The SQLite files live under the user's application data in `OSTF Studio/generation-jobs`. The [offline walkthrough](docs/manual/en.md#sdk-generation-job) uses exact messages extracted from the pinned upstream scenario. The pin now uses the source of the official SDK 0.4.0 release, `e5d1349362e521b0b485b79b09baf6e4d7215999`. Upstream recorded the published downloads in `27406862435321d80d97d9f3b847c02f3689f005`.

Remaining integration includes service authentication and resource transport, reviewed candidate adoption into the active score, and Distributed Session history with a trusted starting snapshot and authenticated authority. Live compatibility with a deployed provider and macOS behavior still need verification.

Windows x64 Release built the standalone app and native test host. All ten selected CTests passed, including the File-menu UI, loopback submission, concurrent sends, replay after a lost response, stale status, cancellation, mismatched diagnostics and conflicting candidate redelivery. Reproduce the client tests with `ctest -C Release -R "ostf_studio_sdk_(generation_job|provider)" --output-on-failure` in the GUI build tree. The pin check matched 37 upstream files and three generated artifacts. Both JavaScript modules and the Python SDK archive reproduced from the release source.

## 2026-11-30 — SDK 0.4 performance-note search and generation provider offers

On `codex/sdk-musical-context`, open [Repeated chorus](examples/score-interchange/repeated-chorus.ostf), select **Find Core notes → Performance ticks / repeat**, and search ticks 0–1200. Both visits contain a melody written at tick 240. The first uses MIDI 67 at performance ticks 240–720. The second uses MIDI 60 at 960–1200, where the visit cuts off the gate. The public reader resolves visit-specific comps and carries the original score gate. The bundled SDK and the 27-case fixture are pinned to official commit `ba2fb6a40e5d014315d120339cacc936dbb253b9`. [Visit search](docs/manual/en.md#sdk-visit-window)

**File → Generation providers** can query a user-specified JSON POST endpoint or read saved request and reply files. It uses the SDK to identify the matching catalogue. **Check a saved Submit** corroborates its offer against an independently supplied OSTFP and the exact embedded request. In the documented example the outcome is **Unconfirmed** at `/prompt/language`. The SDK's fixed visit reader excludes per-part overrides and Clip Choices. [Provider fixtures and controls](docs/manual/en.md#sdk-providers)

Windows x64 Release built the standalone app and native test host. All 18 selected CTests passed across the regression run and the final six UI reruns. The UI checks caught a delayed control notification clearing a valid query result. The fix compares the submitted input values with the current controls. Coverage includes all 27 official visit vectors, packaged and standalone input, 16 provider checks and the four POST bodies sent to a loopback fixture. The SDK check matched 37 upstream files and three generated artifacts, and both JavaScript modules and the Python bundle reproduced. No external generation service, macOS build, installer or physical audio device was tested in this change.

## 2026-11-30 — Compare a selected interval with a provider's duration limit

Use **File → Open → Check duration limit** on the [two-tempo example](examples/score-interchange/two-tempos.ostf). Select [the 0.72-second Offer](examples/score-interchange/720ms.offer.json), enter 480 and 1440 on the Source Tick axis, then compare. The result fits exactly. Extending the end by one tick exceeds the limit. Changing the axis to the reversed visit shows the performance positions instead. [User guide](docs/manual/en.md#sdk-duration)

The local file picker provides the selected Offer's original bytes for three public SDK comparators. The frame query takes the captured archive and the Production document's bound audio ID. The other two use the original verified score and include tempo changes. The SDK pin remains the published 0.3.0 tag. Upstream `e708982877e70c00bcbf4465008c0f831999dff5` adds the publication receipt and development plans. Provider discovery and submission still need a host workflow. Distributed-session history verification still needs a trusted prepared snapshot and authenticated authority. The published SDK's next plan covers note-window queries following visit-specific comps. [Upstream plan](https://github.com/yoh-nak/Open-Song-Timeline-Format/blob/e708982877e70c00bcbf4465008c0f831999dff5/docs/DEVELOPMENT_PLAN.ja.md)

Windows x64 Release built the app and native test host. All 15 selected reader and regression CTests and four UI CTests passed. The duration regression ran 23 comparisons, including the eight official frame cases, decimal limits on either side of one sample, and a second visit with a nonzero performance origin. The app test selected an Offer file, checked the exact-fit score interval, changed to the whole visit and verified the over-limit result. The pin check matched 32 upstream files and three generated SDK files. macOS and installers were not tested in this change.

## 2026-11-30 — Search the saved Core comp and recover retained import files

On `codex/sdk-musical-context`, open [Two takes, one chorus](examples/score-interchange/two-takes-one-chorus.ostf). Choose **Find Core notes**, enter **360** and **600**, and search. All tracks give three notes. Selecting **rhythm / fill** gives a pickup and a 50% brush hit. The reader also accepts the verified score bytes from an open OSTFP 2.0 project. Selection uses the score's own PPQ and the saved comp. The SDK returns an unsupported-format diagnostic for Clip Choices. [Japanese guide](docs/manual/README.md#sdk-core-window) · [English guide](docs/manual/en.md#sdk-core-window)

The Studio SDK pin is `34e9873cfacbd09ce21e701a5977a63fda7b70a5`. It supplies the product-neutral `core-note-window` capability and `read_core_note_window`. The regression uses the exact 24-case fixture and score from this revision. For OSTFP 1.4, the project's extraction selector also lists explicitly retained Interchange sources. The public `extract_ostfp_interchange_original` checks the selected source and its bound bytes. A failed extraction preserves the destination. [Recover an original](docs/manual/en.md#sdk-import-original)

The official `sdk-v0.3.0` tag resolves to the pinned commit. Windows x64 Release built the standalone app and test host. All 27 selected CTests passed, covering the Core and Lite search dialogs, native score and project queries, import original recovery, copy tools, older readers and translations. The Core tests exercised all 24 official vectors. Recovery tests verified exact MusicXML, MIDI and empty originals, missing bindings and stale hashes. The 30 upstream files and three generated files matched the pin, and both SDK bundles reproduced. macOS builds and installers were not tested for this change.

Distributed-session history verification still needs a trusted prepared snapshot and an independently authenticated authority identity from the Studio transport. For Generation Exchange, the source-tick and audio-frame duration comparators need the selected provider offer bytes, including its advertised `maxDurationSeconds`. Studio currently has no provider-offer selection in its generation workflow. Seeking into a running performance and selecting live Clip Choices are outside the saved-score query.

## 2026-11-30 — Find the Lite notes sounding across a bar line

On `codex/sdk-musical-context`, open [Across the bar](examples/score-interchange/across-the-bar.ostfl.json), choose **Find Lite notes** in the score overview and search from tick 3600 to 4320. The C4 begins at 3360 and rings into the window. G4 and E4 enter together at 3840. The next C5 starts at the exclusive end and is excluded. The result preserves the written note lengths, simultaneous-note order and omitted velocity. [Japanese guide](docs/manual/README.md#sdk-lite) · [English guide](docs/manual/en.md#sdk-lite)

Studio checks the public `lite-note-window` capability offer and calls `read_lite_note_window` on the original standalone Lite bytes. The dialog shows the total number of matches and up to 256 rows. The SDK source, MIT license, example and all 13 official cases are pinned at `0b35ca83e6264ce060f213eda53320a97cf42434`. That commit is the upstream `sdk-v0.2.0` tag. The bindings and note-window fixture are byte-identical to the reviewed implementation at `f1a1041`. Run `tests/sdk_lite_window.py <ostf_studio_ostfp_tests>` with Python 3.11+ to check boundary behavior, errors and display limits against the native reader.

Windows x64 Release built the standalone app and test host. All 23 selected SDK, package, historical-reader and translation CTests passed. On the final executable, the native range test, Core timeline dialog and new Lite dialog test all passed (24 distinct CTests across both runs). The Lite dialog test opens the example through Studio, checks the initial search, changes both range fields, searches again and verifies the three rows including the unspecified velocity. The 28 pinned upstream files, three generated outputs and regenerated Python and JavaScript bundles match the published tag. macOS and installers were not exercised. The upstream project recorded publication and verified asset downloads in its [0.2.0 release receipt](https://github.com/yoh-nak/Open-Song-Timeline-Format/blob/73aa9d5d79d553dbf4cf859c04ca57077b0a2d25/docs/releases/receipts/SDK-0.2.0.json).

The released 0.2.0 note query covers standalone Lite melodies. Core multi-track and active-take queries are on the upstream roadmap. Distributed-session history verification still needs a trusted prepared snapshot and an independently authenticated authority identity from Studio's session transport. Automatic restoration of MIDI controllers on a seek into a Core 5.4/6.0 playback route remains open.

## 2026-11-30 — Share a Core score with selected song metadata omitted

On `codex/sdk-musical-context`, open a standalone Core 5.4 score with a subtitle, description or language tags. The score overview's **Song metadata in Lite copy** starts at **Keep all song metadata**. Select the fields to omit, choose **Review Lite copy…** and check the listed paths before saving. Unzip the result and open `score.ostfl.json`. The adjacent `conversion-report.json` identifies the original bytes by hash, the Lite file by relative path and each field the SDK omitted. A refusal leaves an existing destination intact. [Japanese instructions](docs/manual/README.md#sdk-lite) · [English instructions](docs/manual/en.md#sdk-lite)

Reviewed the Core 5.4 Lite 1.0 specification and report schema, the SDK's `metadataProjection` vector, released SDK 0.1.0 at `d64393976ac76e5874f2ac4789f5e077de8994b3`, and official `develop` at `fd938ea428444fc7b024800ae4cb32c70afd91de`. The public `project_core_to_lite` operation covers explicit omissions on standalone scores. Strict score and package conversions retain their existing paths. To reproduce the regression, run `tests/sdk_lite.py <ostf_studio_ostfp_tests>` with Python 3.11 or later. Its input comes from `tests/fixtures/sdk/lite-collapse-cases.json`.

The four public byte conversion entry points in the pinned Lite module now have Studio paths. Outside Lite, `verify_baseline_session_state_history` could verify the order and authority of received distributed-session events once Studio has a trusted snapshot and an authenticated participant ID. Automatic MIDI state recovery on a seek into a Core 5.4 or 6.0 performance also remains open. The SDK entry-state operation already used by the viewer describes the start of a run.

Windows x64 Release built the test host and standalone Studio. All 21 selected SDK, package and historical-reader CTests passed. The final build also passed the Lite, timeline and language tests and opened the extracted Lite score with `--startup-smoke`. Both the exported score and its report passed the released Lite JSON Schema. Verified the pin against 26 upstream files and three generated outputs, and regenerated both SDK bundles for comparison. macOS, installers and manual interaction with the export dialog remain unverified for this change.

## 2026-11-30 — Compare PCM evidence, verify received audits and save score subtitles

On `codex/sdk-musical-context`, open [two-frames.ostfp](tests/fixtures/sdk/pcm/two-frames.ostfp) in the Windows development build. Choose **Verify project resources… → Compare WAV evidence…**, select the adjacent `profile.json`, then supply `reference.wav` for `reference-b`. The readings are 0.5 peak error (within tolerance) and √0.125 RMS error (above tolerance). The native worker calls the public SDK on the original archive, compares bound and explicitly supplied bytes, and checks the exact observation selected from the profile. A rate, channel or frame-count mismatch can produce a detached SDK audit. Opening a received audit verifies its scope and origins and indicates whether it pins the archive. [Japanese guide](docs/manual/README.md#sdk-pcm-evidence) · [English guide](docs/manual/en.md#sdk-pcm-evidence)

The overview's existing score and project copy commands also support adding, replacing and removing the original-language subtitle on Core 5.4 and 6.0. A changed title and subtitle can be saved together. The edition-specific SDK writer checks dependencies and bindings, and Studio reads back the saved metadata before replacing the selected output. A refused edit preserves the destination.

Reviewed the public SDK 0.1.0 release pin `d64393976ac76e5874f2ac4789f5e077de8994b3` and the official default branch at `d06b80e2570ceb28eb7244558901b690c2b6b8a5`. The subsequent listening workshop and illustrated SDK installation and development guides add documentation. The public language binding sources match the release. The PCM example follows the released Reproducibility and Implementation Profile schemas. The regression entries are `ostf_studio_sdk_pcm_evidence` and `ostf_studio_sdk_subtitles`.

The example passed the released Reproducibility 1.0 and Implementation Profile 1.0 JSON Schemas. The SDK package validator reported the intended unbound WAV and no diagnostics. The SDK integrity check matched 26 upstream and three generated files, and both bundle regeneration checks passed.

Windows x64 Release built the standalone application and native test host. The application opened the PCM example through `--startup-smoke`. All 21 selected SDK, package and historical-reader CTests passed on the final build. The checks include both error metrics, a wrong observation, substituted external bytes, pinned and unpinned audit records, subtitle round trips in four file/edition combinations, and destination preservation on refusal. macOS, installer behavior, manual dialog interaction and hosting inside another DAW were not tested in this change.

One further integration point is `project_core_to_lite` for a standalone Core 5.4 score. It accepts an explicit selection of song metadata fields to omit and returns a loss report. Studio's current Lite review uses the strict converter. A future export can present the selected omissions and save their report with the Lite copy.

## 2026-11-30 — Preview proposed velocities and measure project resources

The `codex/sdk-musical-context` branch integrates the product-neutral SDK 0.1.0 operations `interpret_expression_velocity` and `record_packaged_equality_observation`. The official default branch advanced to `dac63267f767451c39db841f4aeeb1564d16c10b` during verification. That commit adds illustrated guides, and the binding sources match the published SDK pin `d64393976ac76e5874f2ac4789f5e077de8994b3`. The official Expression guide, the Core 5.4 schema, the 6.0 edition bindings and the upstream observation example define the review and report behavior. Both features operate on the saved project in its overview.

Open `tests/fixtures/sdk/03-musical-expression.ostfp`, choose **Expression and Portable DSP → Preview note velocity**, and compare `velocity.main` (80 saved, 60 proposed) with `velocity.conflict` (unresolved). Open `tests/fixtures/sdk/09-reproducibility.ostfp` and choose **Verify project resources…** to save a native Reproducibility report containing the selected measurement. `different-stored-bytes` is unmet and `same-json-values` is met. [Japanese instructions](docs/manual/README.md#sdk-resource-comparison) · [English instructions](docs/manual/en.md#sdk-resource-comparison)

The regression is part of `ostf_studio_sdk_performance_tools`. Remaining public SDK workflows include recomputing PCM measurements from an implementation claim and its evidence, and verifying the package bindings and scope of a received PCM audit. These require the corresponding implementation profile, report and evidence resources.

The Windows x64 Release executable opened both official projects. All 19 selected SDK, package and historical-reader tests passed. The native export for `different-stored-bytes` validated against the released Reproducibility 1.0 JSON Schema, including its local schema references. The SDK integrity check matched 26 upstream files and three generated files. Both bundle reproducibility checks passed. macOS, installation and use inside an external DAW remain unverified for this change.

## 2026-11-30 — Read an Expression curve, render a Portable DSP graph and package Core 6.0

On `codex/sdk-musical-context`, **File → Open → Expression and Portable DSP** uses the checked OSTFP inventory and the SDK’s `sample_expression_source_lane` and `render_portable_dsp_serial` operations. Open `tests/fixtures/sdk/03-musical-expression.ostfp` and read `energy.main` at Source Tick 15360 to get 0.5 normalized. Open `tests/fixtures/sdk/serial-delay.ostfp` and choose a 48 kHz stereo WAV to hear the inverted, doubled signal two frames later. The offline export preserves headroom and optionally includes the graph tail. [Japanese manual](docs/manual/README.md#sdk-expression-dsp) · [English manual](docs/manual/en.md#sdk-expression-dsp)

The official default branch at `b8c2ac89a1c2d4ac2b694ae9b4242fd0c6caf861` records publication of OSTF 6.0.0 and SDK 0.1.0. Both version tags resolve to Studio’s existing pin `d64393976ac76e5874f2ac4789f5e077de8994b3`. The published version binding pairs Core 6.0 with OSTFP 2.0. Standalone 6.0 scores can now use **Create project from score…** through `package_score`. Both 5.4 and 6.0 copy tests check the embedded score bytes.

The native tests `ostf_studio_sdk_performance_tools` and `ostf_studio_sdk_writer` cover both editions. The former uses the original SDK curve and DSP examples and generates the 2.0 versions locally. It checks end-exclusive lane ranges, interpolation, actual stereo samples, tail on/off, float WAV re-input, rate mismatch, partial-render refusal and source/destination preservation. Further host-independent APIs include authorized interpretation of Expression as note velocity and recording reproducibility observations for compared project artifacts.

Windows x64 Release built. All 19 selected SDK, package and historical-reader tests passed. The rebuilt standalone opened the Expression project, the serial delay project and the 2.0 DSP fixture through its normal file-open path. The SDK pin check matched 26 original files and three generated files. Both bundle reproducibility checks passed. macOS, hosted operation in an external DAW, installer packaging and listening on audio hardware remain unverified for this change.

## 2026-11-30 — Return a proposal decision and create a project from a score

On `codex/sdk-musical-context`, Studio uses the public SDK 0.1.0 source at `d64393976ac76e5874f2ac4789f5e077de8994b3`. The subsequent release-readiness revision `80a655a` changes upstream status and documentation. The binding sources match the pin. This integration uses the fixed Core 5.4 and OSTFP 1.4 specifications from the official 5.4 baseline archive.

Open a proposal, verify and approve it or discard it, then save the status reply. Open the reply in Studio and select the original proposal. The SDK compares follow-up replies by transaction, proposal digest, state and sequence. The receiving window displays the reviewer’s decision without writing to the recipient’s own transaction database. Open `tests/fixtures/sdk/02-expanded-song.ostf` to try creating a score-only OSTFP from the overview. The native regression also checks a retitled score, original bytes and refusal to package a standalone 6.0 candidate. [Japanese guide](docs/manual/README.md#sdk-edit-proposal) · [English guide](docs/manual/en.md#sdk-file-exchange)

Reproduce the native checks with the SDK, OSTFP and pinned-reader tests in CTest. Build `OSTFToolNoteSplit_VST3` and `OSTFSynthScaleEditor_VST3` alongside Studio for the copy-tool case. Run `tests/sdk_proposal_exchange.py <native test executable> <standalone Studio executable>` for standalone file opening. Remaining public APIs with concrete Studio uses include source-tick Expression sampling and offline serial gain/delay rendering.

Windows x64 Release built successfully. All 18 selected CTests passed. The rebuilt standalone executable opened the original proposal, an approved status reply and the verified project, and rejected the damaged proposal and malformed reply. Upstream verification matched 25 original files and three generated files. Both bundle reproducibility checks passed. macOS, installer packaging and manual hardware checks were not run for this change.

## 2026-11-30 — Restore a local proposal review and read both SDK editions

On `codex/sdk-musical-context`, the bundled SDK is 0.1.0-rc.2 at upstream `7aac15d11471654845186ab3830cb9fe0d4028d7`. The Python worker uses the new public `open_project` reader in package inspection, note editing and readback of edited scores or packages. It matches the returned type and edition to the file the user reviewed. The historical editable readers and individual format writers retain their version boundaries.

Open a proposal JSON, verify its original and edited projects, then choose **Approve locally**. Close and reopen the proposal to see the previous approval. Verify and approve again to renew it. **Discard locally** survives restart and subsequent attempts to approve the same proposal. The OS user's `OSTF Studio/proposal-review.sqlite3` contains the SDK's bounded transaction checkpoint. The worker creates it on the first explicit decision. Its host-selected namespace retains up to 8,192 decisions within 8 MiB. Concurrent instances use the SDK SQLite adapter's conditional replacement. An unreadable local decision still allows inspection and a verified copy. [Japanese manual](docs/manual/README.md#sdk-edit-proposal) · [English manual](docs/manual/en.md#sdk-edit-proposal)

Run `tests/sdk_open_project.py` for the two editions and their file-type, version and size boundaries. Run `tests/sdk_proposal_exchange.py <native test executable> <standalone Studio executable>` for review decisions, concurrent workers, restart and opening the resulting files. The source and generated-asset checks use `tools/check_ostf_sdk.py --upstream <checkout>`, `tools/bundle_sdk_python.py <checkout> --check` and `node tools/generate_sdk_proposals.mjs <checkout> --check`.

The Windows x64 Release build and standalone file-open smoke passed. Valid proposals and verified projects opened, and the damaged proposal was rejected. All 18 selected SDK, package and historical-reader tests passed, including the copy-tools retry after building its two VST3s (`OSTFToolNoteSplit_VST3` and `OSTFSynthScaleEditor_VST3`) in the same configuration. The native review regression exercised reopening in fresh processes, concurrent approval/discard, identifier conflicts and damaged decision storage. The Python and JavaScript bundles reproduced from the reviewed SDK revision. macOS builds, packaging and manual hardware tests are unverified for this change. Remaining public API candidates include proposal status exchange, source-tick Expression sampling and offline serial gain/delay rendering.

## 2026-11-30 — Exchange and verify an edit proposal

On `codex/sdk-musical-context`, project exchange and **File → Open** use the product-neutral SDK 0.1.0-rc.1 at `ab3ec815a6201c764da9194e00a287dff4fb59e2`. During this integration the upstream default branch reached `4408634d9033167dae868aefdbc13c2ab1f06269`; its Python, TypeScript and C++ binding sources match the pinned revision. The SDK owns proposal wire encoding, inventory identities and document scope checks. Studio owns local file selection, review and writing the verified result as a separate project.

Start with `tests/fixtures/sdk/direct-clips.ostfp`, change the title in the score overview and save an edited project copy. Open **Project exchange… → Create an edit proposal…** on the original. Select the edited copy and save the proposal JSON. Open that JSON, choose the original and edited projects in order, then save the verified musical snapshot. The same workflow accepts an explicit SDK intent covering selected fields and assets. [English instructions](docs/manual/en.md#sdk-edit-proposal) · [Japanese instructions](docs/manual/README.md#sdk-edit-proposal)

Run `tests/sdk_proposal_exchange.py <ostf_studio_ostfp_tests> <OSTF Studio executable>` with Python 3.11 or newer. It exercises title and note velocity edits, refusal of mismatched inputs, protected source files, explicit intent scope, and invalid proposal JSON. The executable argument adds File → Open smoke checks. Realtime collaboration and transaction approval remain separate integration opportunities, alongside Expression sampling and offline serial DSP rendering.

Windows x64 Release compiled with Visual Studio 2022. The native proposal test and the standalone open-file smoke checks passed for the valid proposal, damaged envelope and verified OSTFP. The source check matched 25 upstream files and three generated SDK files. macOS compilation, packaging and interactive device testing remain unverified for this change.

## 2026-11-30 — Share the musical contents of a project

On `codex/sdk-musical-context`, the project exchange window uses the public Python SDK 0.1.0-rc.1 at `ab3ec815a6201c764da9194e00a287dff4fb59e2`. Open `tests/fixtures/sdk/10-generative-portable-project.ostfp` with **File → Open**, then choose **Project exchange… → Exchange contents → Musical snapshot**. Save the snapshot to share an OSTFP directly, or save its inventory and answer individual requests in the same scope. The official vector for this project removes the nested base project, generation document and generation request. The score and retained DSP assets keep their original bytes.

Run `tests/sdk_exchange.py <ostf_studio_ostfp_tests> <OSTF Studio executable>` with Python 3.11 or newer. The native test uses the embedded worker and compares archives from examples 03, 09, 10 and 12 with the official SHA-256 vectors, recovers each projected manifest by exchanging files, and checks refusals and preservation of the input. The optional executable argument also exercises opening the resulting files. The English and Japanese manuals describe both scopes.

Windows x64 Release built with Visual Studio 2022. The exchange regression passed with the standalone executable, including full and musical inventories, opening the saved OSTFP, and rejecting a damaged inventory. Eight related CTest cases passed for project reading, Core 5.2, SDK overview, writing, Lite, arrangement copy, history and MIDI entry. The SDK source and asset pins and both bundle generators passed their reproducibility checks. macOS compilation, packaging and manual device testing remain unverified for this change.

The next related API is `make_efficient_proposal`, which compares an original and an edited musical snapshot with an explicit edit intent. Studio still needs a sender workflow and a recipient review step for such a proposal. Other available SDK operations include sampling Expression curves at a score tick, interpreting a scoped note velocity and rendering supported serial gain/delay DSP graphs offline.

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
## 2026-12-07 — Multi-format browser and AU first pass

Reviewed official SDK develop at 598dd045b018f08b7c3d799ea4569a4e0e40ca2c, including the independent Tools Instance List and the VST3, CLAP and AU reference design. The current Studio SDK pin remains in place. Studio's existing child-process browser scans VST3 and, in macOS builds, registered AUv2 components. AU restore uses the identifier from JUCE with the existing Production Session format field. The single-file scanner remains the VST3 path. AUv3, CLAP and format-independent Tools catalog/edit integration remain pending. See [the multi-format design](docs/MULTI_PLUGIN_HOST_DESIGN.ja.md).

## 2026-12-07 — AUv3 browser discovery

The macOS scanner subprocess keeps the message loop available while the installed-format scan runs on a worker. JUCE can include AU components that require asynchronous creation. Continue with macOS scanner and editor verification, then offline clone handling. Reviewed OSTF develop 51c94087cf56d08cefcb9330fd27eeca5add45bb. The new independent draft parameter-catalog parser is outside Studio's current 0.5.0 pin. See [the design and status](docs/MULTI_PLUGIN_HOST_DESIGN.ja.md#auv3-discovery-follow-up).

## 2026-12-07 — Audio Unit offline clone preparation

Studio now queues the Audio Unit clones for mix export, bounce and freeze through JUCE asynchronous instantiation, with generation and edit checks before starting the render. Existing VST3 rendering keeps its synchronous preparation. See [the multi-format design](docs/MULTI_PLUGIN_HOST_DESIGN.ja.md#audio-unit-offline-render-follow-up) for SDK review and remaining paths.

## Public OSTF Tools screenshots

The four catalogue editions share the refreshed OSTF Tools images. Native panels, all three New Project Generator steps and the plug-in browser were captured from the Windows x64 development UI with the shared control theme introduced in 5bbe00e. Scale Editor and the three learning guides were rendered from the current embedded pages with the same shared stylesheet and demonstration material. The catalogue indexes now include the three learning guides and count 17 OSTF Tools. The illustrated-guide check verified 66 development entries per language and relative links across 58 guides. The published installer inventory remains 58 VST3s. This work is outside the OSTF SDK boundary.

## Public instrument and OSTF Tools catalogue categories

The four illustrated catalogue editions use dedicated instruments and OSTF Tools pages, each with separate thumbnails and index links. The former combined pages provide links at the original device anchors. OSTF Studio is listed with the instruments because its VST3 loads in a host instrument slot. Existing device anchors and screenshots are retained. The catalogue check verifies classification against the installer inventory and the Studio requirement for the tools. This documentation change does not cross an OSTF SDK boundary.

## Public track freeze manual

The English, Japanese, Spanish and Simplified Chinese manuals document single-track and batch freeze/unfreeze. The shared screenshot shows the Windows Arrangement view with both audio tracks frozen in the Four Notes demo after the batch command. Development commit 6abc1b0 passed the Windows x64 build and five relevant tests. The catalogue and relative-link checker passed across the published guides. This update documents the development build and preserves the existing installer links.

## Public GM Sound Module mixer and detail guide

The four-language plug-in catalogue illustrates the 16-Part Mixer and Part Detail with native Windows editor captures from development commit db09db7. The development VST3 build and three related Windows tests passed. The guide retains the published Public Alpha 3 inventory and installer links. The illustrated-guide check covers 62 catalogue entries in each language and relative links across 50 guides.

## Public Formant Singer input monitor guide

All four editions of the plug-in catalogue show the redesigned development Singer editor. The image comes from the Windows editor test receiving Japanese text, a phoneme and expression events. The entry explains the current note and recent articulations, marks the updated screen as development, and preserves the Public Alpha 3 installer information. The 62-device catalogue and link checks passed. All four Singer sections now reference the dedicated ostf-formant-singer-monitor.png URL so GitHub can load the updated editor independently of the older image URL.

## Public Visual Noise and Visual Rider guide

The four-language gallery covers 62 development devices and now includes Visual Noise Gate, Visual Noise Cancel and Visual Rider. The Noise Cancel entry documents the separate Line and Mic learning modes. The Rider entry illustrates the input and output levels, target, gain history and moving fader. The three editor captures are from the Windows x64 development build. The gallery labels all three effects as development prototypes and retains Public Alpha 3 installer links and inventory. The illustration, four-language navigation and installer-choice checks passed.

## Shared documentation language buttons

The public manual, ChatGPT guides, development preview and development notes use the same locale SVG buttons as the top page and plug-in guide. Each button links to the corresponding edition of the current topic. Topics with two editions expose English and Japanese. Historical repository translations offer the maintained four-language overview row. Fixed the ChatGPT guide buttons by matching each SVG viewBox to its 44 px canvas. This is a documentation change outside the OSTF SDK boundary.

## Repository overview buttons

The seven documentation and feedback links on each of the four repository overview pages now use the existing 44 px SVG button style. Localized labels and link destinations are preserved. This documentation change has no SDK boundary. The guide check verifies button coverage and link targets.

## Four-language plug-in guide

The eight plug-in guide topics each have four directly linked language pages, using the same official OSTF SVG buttons as the repository overview. The Spanish and Simplified Chinese editions provide illustrated usage summaries for all 59 devices and localized pages for OSTF Studio, Asterism and Visual Reverb. Their README and manual entry links open the corresponding catalogue. This is a documentation change outside the OSTF SDK boundary. The guide test checks reciprocal navigation, device coverage, development availability labels and local links.

## Public Visual Mic and Visual Pickup catalogue

The bilingual GitHub gallery covers 59 development devices. Visual Mic documents its independent low-cut and proximity controls. Visual Pickup covers pickup matching, guitar and bass categories, and the WAV body IR, blend, EQ and compressor. The Windows editor captures come from the tested development commit 5e3e94a. Both entries identify the devices as development prototypes outside the Public Alpha 3 installers. This update carries the guide and images. The catalogue and installer-choice checks passed.

## GitHub buttons and Visual Mic catalogue preview

The four overview pages use the OSTF project's language artwork and the original Studio support button. Their download buttons open the currently published alpha release directly. The releases buttons open the full GitHub release history. The catalogue adds Visual Mic with the real Windows prototype capture from `308cd66` and identifies it as a development prototype. The released installers and their inventory retain the Alpha 3 version.

## GitHub landing pages and ChatGPT score printing

The root README pages describe the format and Studio, link to the official develop branch, and keep release and build detail in the development notes. The active overview languages are English, Japanese, Spanish and Simplified Chinese. The localized ChatGPT guides cover OSTF creation and score PDF export, with editable MusicXML as the intermediate format. The pre-existing illustrated Studio manuals remain available in English and Japanese. Older translation URLs still resolve.

## Windows development preview

The regular bilingual catalogue uses the current PM Synth, AN Synth, WT Synth, Visual Reverb and Core effect names and screenshots. Historical section anchors still lead to their current entries. The editor snapshot test captured AN Synth and WT Synth from the current instrument factory.

The English and Japanese manuals link to the same 17 Windows x64 captures in `docs/images/development-preview`. The README and illustrated plug-in guide link to the preview. The published alpha inventory and its download links remain aligned with the release.

Capture from a configured Studio build using the live-session, vocal-track and browser smoke commands. The reverb export and native instrument tests capture Asterism, the three PM Synth editors, Visual Reverb and the Core effects. The browser sample used Note Split and Scale Editor. The guide identifies the image as a sample of the installed devices. macOS and packaging are outside the screenshot validation.

`python -B tests/illustrated_guides.py` checked 58 devices in both languages and links in 38 pages. The six installer-choice checks passed. Seven Windows instrument and reverb cases passed in the development worktree used for capture.

## Web ChatGPT file guides

The public guides start with composing in web ChatGPT, then convert the approved OSTF performance to MIDI. The bilingual prompt library contains 30 examples per language. The Motif Study pair changes only the notes on Solo Guitar, using Verse A bars 3–4 to write the interlude in bars 9–16. The public-alpha.3 source places a part from an external OSTF on a compatible arrangement track at the cursor (header) or the drop time (timeline), retaining source offsets. A multi-part file prompts for its source track. The illustrated guide distinguishes this from opening the whole score and from importing MIDI. Both new OSTFs passed the Windows development build’s startup smoke. Independent MIDI readback matched 30 Melody, 16 Bass and 29 Solo Guitar notes including onsets, ends, pitches, channels, velocities and the three program changes. The guide also covers direct MIDI drops, distributing import result rows and opening a new song. The published Windows Evening Walk screenshots were retained. The updated guitar drop walkthrough was checked against the release source; a fresh Explorer/Finder drag on each platform remains a release-candidate check. [Prompt catalogue](docs/manual/chatgpt-prompts.en.md) · [Release checks](docs/RELEASING.md)
