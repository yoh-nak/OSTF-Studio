# Official OSTF SDK in Studio

Studio builds the C++ reader and VST3 tool interfaces and follows the JUCE stream example from SDK 1.1.28 (tag `sdk-v1.1.28`), revision `79bc4952583accfb0d1d65a9db8c9f11f8637ecc` of the official repository. The package sources and interface header are unmodified. Each file’s upstream path, destination and SHA-256 are in the [pin manifest](upstream.json). [Official SDK developer guide](https://github.com/yoh-nak/Open-Song-Timeline-Format/blob/79bc4952583accfb0d1d65a9db8c9f11f8637ecc/sdk/DEVELOPER_GUIDE.ja.md) · [SDK scope](https://github.com/yoh-nak/Open-Song-Timeline-Format/blob/79bc4952583accfb0d1d65a9db8c9f11f8637ecc/sdk/SCOPE.json)

| Studio operation | Where the SDK applies |
| --- | --- |
| Extract a retained Interchange original | `extract_ostfp_interchange_original` resolves the embedded Core resource and checks its declared digest for OSTFP 1.4. The native regression in `tests/sdk_project_history.py` adapts the binding example from `sdk/python/tests/test_bytes.py`. |
| Review baseline references | `validate_ostfp` reports the stage reached. Standalone Core 5.4 uses `validate_core_resource_structure`, `validate_core_song_references`, `validate_core_special_track_references`, `validate_core_vocal_references` and `validate_core_interchange`. |
| Inspect a saved range | `read_core_source_frame_positions` and `inspect_score_performance_plan_route` support both Core editions. Core 6 uses `read_core_note_window`, `read_core_midi_event_window`, `read_core_lyric_window`, `read_core_phoneme_window` and `read_core_visit_note_window`. See the pinned `examples/sdk/{core-note,lyric,phoneme,visit-note}-window/read.py` examples. |
| Check a local resource | `inspectSuppliedCoreResource` follows `examples/sdk/check_recording.cpp`. A declaration without a hash never confirms identity. |
| Inspect time and dependencies | `ostfElapsedSourceSampleFrames`, `read_core_tempo_meter_map`, `preflightOstfpExternalAssets` and `inspect_ostfp_host_inventory` use the opened snapshot. Studio never follows a resource URI. |
| Review Visit audio | `inspect_audio_visit_override_diagnostics`, `validate_visit_audio_model` and `inspect_production_sidechain` supplement saved playback inspection. |
| Edit a project copy | `stage_ostfp_audio_visit_comp_selection`, `clear_ostfp_audio_visit_comp_selection`, `inspect_native_audio_region_placements`, `stage_ostfp_native_audio_region_move` and `stage_ostfp_native_audio_region_crop` run outside the audio callback. |
| Exchange individual project files | `make_full_project_inventory` and `inspect_bound_inventory` supply the sender and recipient views. `inspect_efficient_blob_request`, `read_blob_range`, `inspect_efficient_blob_chunk` and `assemble_efficient_blob` check selected ranges and the recovered member. |
| Map one frame to a source tick | `read_core_source_tick_positions` and package `inspect_plan_source_ticks` return exact fractions. See upstream `examples/sdk/check_core_tempo_meter_map.py` and `tools/check_production_wave_binding.py`. |
| Review OSTFP 2.0 readiness | `preflight_edition_ostfp` supplies findings and six independent operation statuses. See upstream `sdk/python/tests/test_bytes.py`. |
| Inspect a source asset frame | `inspect_native_audio_region_frames` and `inspect_fit_audio_region_frames` accept exact source ticks. See the pinned `tools/check_production_wave_binding.py` and Studio's `tests/sdk_midi_entry.py`. |
| Open or share a Lite score | `convert_lite_to_core` expands Lite 1.0 to Core 5.4. `convert_core_to_lite_result` and `convert_ostfp_to_lite_result` return strict conversion reports and optional candidate bytes. Studio presents the wrapper ID, losses and locations before offering a copy. See upstream `sdk/python/tests/test_bytes.py` and Studio's `tests/sdk_lite.py`. |
| Inspect MIDI events at a visit tick | `inspect_visit_playback` supplies event identities, optional note targets and target status in `fixed_events.midi_events`. |
| Check saved MIDI takes and clip choices | Standalone and packaged scores use the corresponding fixed or candidate take validator. The fixed-version migration inventory and the package migration plan supply blockers, member paths and field pointers. Studio displays these findings without running a migration. |
| Extract a pitched clip for arrangement editing | The native score overview identifies the selected track, clip and notes. Studio copies their saved MIDI data into a separate 5.2 score and checks it through the normal editable reader. |
| Edit a whole arrangement in a separate score | `inspect_core` and `project_candidate_core_to_baseline` establish the 5.4 input. The candidate projection requires exact replay. Studio validates takes and opens the complete copy with its existing Core 5.2 schema and editable reader. |
| Identify the standalone Lite converter | The review uses `describe_capabilities`, `select_offer` and `inspect_implementation_profile` for the current conversion direction. It displays the provider and declared feature IDs alongside the strict converter's result. The Python binding declares bounded standalone support. |
| Review or export MIDI setup for a visit | `inspect_visit_playback` returns `midi_entry_order`, `midi_entry_state`, `midi_entry_programs` and `midi_entry_warnings`. At run entry, Studio can send the resolved messages to a local MIDI output or export them as SMF. |
| Inspect mixer and MIDI state at a visit tick | The visit supplies the original score tick, routing edges and earlier-event warnings. `inspect_production_automation` evaluates authored lanes at that score tick, including held, interpolated and unresolved values. |
| Inspect saved effects and retained audio | `inspect_production_device_chain` returns ordered device slots and their enable and bypass flags. For fixed 1.4 projects, `stored_renderers.alternatives` supplies the declared relationship, its basis and the regions that actually use each render. |
| Verify an active generation context | When a candidate has generation evidence, the history view uses `inspect_candidate_generation_input` with the captured package identity to verify the context and its known resource dependencies locally. |
| Save or recover a candidate project checkpoint | `append_candidate_history_snapshot` stores the opened ZIP. The evidence-aware variant reissues the reviewed roles. `restore_candidate_migration_source`, `inspect_draft_history_project`, `restore_candidate_history_snapshot` and the public native draft inspector verify the selected historical project before Studio saves its exact bytes. |
| Check whether velocity edits affect companions | `inspect_ostfp_velocity_edit_scope` returns package-level review requirements, document paths, roles and reason codes for both supported package readers. |
| Open a 5.4.0 score or a 6.0.0 candidate | `inspectOstfScoreOverview` reads the fields needed for the display. File → Open shows an overview and keeps the current project active. |
| Open an OSTFP containing one of those scores | `classifyOstfpVersions` selects 1.4.0 + 5.4.0 or 2.0.0 + 6.0.0. Studio uses the same bounded stream and ZIP checks as the upstream JUCE example. It calls `prepareOstfpReadOnlyScore` to obtain the verified score member for both the overview and extraction. |
| Extract the original score | The inspection retains the bytes verified against the Manifest. **Extract score…** writes that snapshot as a standalone .ostf. No reserialization, version upgrade or reread of the source file is needed. |
| Extract a declared companion | The native Manifest reader supplies the role and exact path. The worker calls `read_ostfp_document_bytes` against the same archive snapshot and Studio verifies the result before saving the original JSON, including opaque extension fields. The audio comp catalog reads its declared Production document through the same SDK operation. |
| Save a standalone score with a new title | **Save score copy…** uses the pinned TypeScript Core metadata implementation on the inspected bytes. It replaces the original `/song/title` token and writes a separate .ostf of the same version. Scores up to 4 MiB are supported. The candidate writer checks current document-dependent extensions before making an edit. |
| Extract an embedded WAV | `decodeOstfpManifestJson` lists assets declared as `audio/wav`. Studio resolves the chosen document reference with `readOstfpDeclaredResource` or an unbound asset with `readOstfpEmbeddedAsset`. An unresolved declared reference fails the export and preserves the destination. |
| Inspect the song structure | The overview displays SDK section names, the initial key and the first key change with its source tick. |
| Inspect harmony, vocal assignments and directions | **Musical context** lists authored chords, scales, voicings, track directions and primary melody/lyric references. **Clip and note timeline** uses the native chord spans for velocity targets and `ostfEffectiveKeyScale` for the selected event. |
| Follow a finite plan | **Musical context → Performance plans** shows the source and performance positions of the visits. For a candidate package with a distributed-session document, `inspectCandidatePreparedSessionRoute` verifies the anchor. A failed check appears on the prepared-session page. |
| Check audio, takes and comps | **Audio model and comps…** runs the public Audio Model and Audio Take Group validators for the opened version. It reports missing Production data, semantic diagnostics and deferred renders. Python 3.11+ is required. |
| Change a saved Audio Comp | `inspect_ostfp_audio_comp_selection` and `write_ostfp_audio_comp_selection` handle fixed 1.4. Their candidate counterparts handle 2.0. The copy editor binds each reviewed selection to the original archive digest. |
| Inspect playback by visit | `inspect_audio_visit` returns comp choices and their origin. `inspect_visit_playback` resolves a visit-relative tick to its source position, effective tracks and active fixed notes. |
| Inspect clips, notes and exact frame positions | The timeline uses the retained native track, clip and note projections from the opened score. It calls `ostfElapsedSampleFrames` for the selected event's start and end. The displayed rate is local to the inspector. |
| Apply a Note Split preview in an editable take | The bundled tool sends the preview's stroke intervals and velocities through its Studio host connection. The host runs `parseDraftNoteSplits` on its own selection and `stageDraftNoteSplits` with the edit revision and host-reserved IDs in JUCE's embedded JavaScript engine. The accepted strokes use Studio's existing take-aware edit and Undo transaction. |
| Display the declared score length | The overview uses `ostfElapsedScoreSeconds` over the declared tick span when the tempo map resolves it. |
| Edit, save and reopen supported older projects | Studio owns its existing schema-pinned readers, writers and undo transactions. The SDK overview does not provide an editable document or a version migration. |
| Discover OSTF Tools and adjust selected-note velocity | Studio and the devices use the [draft VST3 interface](../ostf-tools-sdk/README.md). The host validates proposals against the current selection before editing. |
| Negotiate and validate public proposals | The host uses `parseDraftToolDescription` and `negotiateDraftTool` with its supported revision, operation, target and host features. It decodes velocity replies with `parseDraftVelocityChanges` and checks the original values against the selected notes. Scale proposals go through `stageDraftScaleAdditions` at preview and again at Apply with the current edit revision. The SDK detects ID and time conflicts against the existing placements. |
| Request a proposal from a scanned VST3 | The browser accepts revision 1 velocity, scale and note split proposals from a JUCE-hostable VST3 class, including classes without the Studio track-tool interface. Targets are selected notes in the editable take and the selected or cursor bar. Studio retains the reviewed changes across the approval dialog. |
| Scale Editor | The VST3 advertises revision 1 `edit-scale` for `harmony-range`. On the global scale lane, **Suggest scales for this bar…** requests the negotiated operation through the common transport. Studio checks the range, IDs, intervals, occupied spans and source bytes before committing one undoable edit. Replacement, deletion and track-specific directions use the Studio editor. |
| Playback, metering, hardware and audio DSP | Studio owns the real-time engine. SDK file inspection and package hashing run on the song-loading worker. Tool negotiation and proposal checks run on the control thread when the tool is connected or an edit is requested. |

## Saving project and velocity copies

The timeline stages direct-note velocities for multiple clips. Each edit records its original owner and velocity. Studio calls the official Python SDK’s `write_draft_core_velocity_batch` or `write_ostfp_velocity_batch`, plus its Core and OSTFP song-title operations. The version-specific writer checks supported companions and rebinds their score hashes. Some production or expression documents require a separate review. The worker abandons the whole output if any operation fails. The native SDK verifies the edited score or package before Studio writes the destination.

Studio bundles the MIT-licensed Python SDK source in `writer-sdk.zip`. Select Python 3.11+ under **Settings → SDK writer Python…** to override discovery, or set `OSTF_SDK_PYTHON` to an absolute interpreter path. Each write runs in a separate process with isolated imports and its own temporary files. No package installation is needed. An unchanged OSTFP copy and a title-only standalone score copy work without Python. Reproduce the bundled ZIP with `python tools/bundle_sdk_python.py ../Open-Song-Timeline-Format --check`.

## Remaining integration points

The 1.1.28 review compared the pinned SCOPE, developer guide, feature list and
public API index with the operations above. Multiple language bindings, examples
and convenience wrappers can cover the same operation. In particular, the SDK's
`restore_efficient_blob_chunk` parses a request and calls `inspect_efficient_blob_chunk`.
Studio already validates the request to reject duplicate IDs before assembly.
The recovery pass reuses that inspected object. See `tests/sdk_exchange.py`.

| Boundary reviewed | What a further integration would require |
| --- | --- |
| Core note, notation, MIDI and velocity staging | The editable 5.2 model needs undo, take ownership and clip attachment. A Core 6 staging call alone cannot preserve these or all package companions. |
| Transport and region mapping | The renderer uses Studio's session clock. The inspector resolves an explicit region ID only. Plan frame lookup alone does not select an audio region. Keep bounded Python work outside audio callbacks. |
| Migration, history, external assets and plug-in restore | Explicit copy review, authorized local bytes or observed host state are necessary. A readable document or retained byte sequence grants none of these. |
| Tools, reference instruments and generation examples | Preserve independent tool negotiation. Rack attachment, presets, audition and generated take placement depend on Studio. |
| Network transactions and checkpoints | Exchange currently verifies user-selected files. Live commit authority, storage and conflict resolution require a session host. |

The overview covers harmony, directions, vocal references, finite routes, prepared-session anchors, package audio diagnostics and effective audio selections per visit. Both fixed 1.4 and candidate 2.0 project copies support selecting and clearing an existing Audio Comp. The candidate writer also supports reviewed render retirement. The overview uses `inspect_visit_playback` for tick-level track realization and fixed note gates. The real-time transport and full editable arrangement still use the Core 5.2 model. Studio uses the SDK’s MIDI entry order, state, bank/program resolution and earlier-event warnings to review one logical bus at a time. At a run entry, the user can write an SMF or choose a standalone MIDI output. Automatic chase at arbitrary transport positions in these package versions remains open. [Public SDK interfaces](https://github.com/yoh-nak/Open-Song-Timeline-Format/blob/79bc4952583accfb0d1d65a9db8c9f11f8637ecc/sdk/API_REFERENCE.md)

Adopt SDK operations that independent hosts can implement. Keep Studio rack attachment, audition, pattern generation and take placement in Studio. The bundled Motif Expander can advertise its historical namespaced operation for older clients. Studio attaches it through its actual editing interfaces. The pinned SDK provides a draft common transport. Studio uses it for every supported public tool operation. A component that lacks the common IID can still receive the existing operation-specific request. [Upstream shared proposal contract](https://github.com/yoh-nak/Open-Song-Timeline-Format/blob/79bc4952583accfb0d1d65a9db8c9f11f8637ecc/spec/6.0/OSTF_TOOLS_DRAFT.ja.md)

Studio uses draft VST3 discovery and shared proposals for scale, velocity and note splits, the native read-only timeline and exact frame conversion. The package inspector extracts scores and WAVs. Additional local asset types need a Studio operation that consumes them.

Note Splitter proposal validation now runs in the desktop app without installing Node or Python. Studio checks the captured project, take and selection, and commits the staged notes as one undoable edit. Older tool/host combinations and generated previews beyond the draft's 65,536-byte single-proposal limit use Studio's deterministic settings path. An invalid submitted proposal fails the edit.

Before applying a Note Split in the arrangement, Studio reserves the additional note IDs and calls `stageDraftNoteSplits` against the captured edit revision. It checks those IDs against every stored track before inserting the new notes. The browser and the bundled tool exchange the proposal through `IToolProposal`. Older hosts and devices can use the revision-1 Note Split interface. [Upstream transaction APIs at the reviewed revision](https://github.com/yoh-nak/Open-Song-Timeline-Format/blob/79bc4952583accfb0d1d65a9db8c9f11f8637ecc/sdk/API_REFERENCE.md)

The copy editor uses the following public SDK operations. The full arrangement editor and its undo history still support files through Core 5.2.

| User action | Public SDK operation | Studio selection and persistence |
| --- | --- | --- |
| Adjust an explicitly selected comp output | `resolve_draft_core_comp_output_notes`, `write_draft_core_comp_output_velocities` and `write_ostfp_comp_output_velocities` | The owner selector lists source takes and comp outputs, including inactive comps. The worker checks the group, clip and note identity before writing. |
| Save a Note Split tool proposal into a newer file | `write_draft_core_note_splits` and `write_ostfp_note_splits` | The host requests a proposal from the installed Note Split VST3 for a selected direct note, displays its strokes and retains their new IDs across save retries. |
| Save Scale Editor additions into a newer file | `write_draft_core_scale_additions` and `write_ostfp_scale_additions` | The host uses the selected clip’s score-tick interval and authored harmony to request additions from the Scale Editor VST3. The worker commits the accepted proposal and reopens the result. |
| Offset velocities across a section or chord | `resolve_draft_velocity_target_range` and `resolve_draft_velocity_scope` | The timeline stages changes for the current track, clip and take filters. The writer resolves the range ID against the original score, checks absolute note onsets and original velocities, and passes those edits to the same direct-note or comp-output writer. |

The previously listed copy-editor connections are implemented for the pinned formats. Editing directly in the original 5.4 or 6.0 format still needs a version-preserving editable document and undo path. Compatible scores can now be opened as complete Core 5.2 arrangement copies. The SDK currently exposes scoped readers and writers for specific operations.

Before replacing the destination, the Python writer checks the edited score’s lyric and vocal references with `validate_core_vocal_references`. The standalone title editor uses the corresponding TypeScript API, `validateCoreVocalReferences`, so it can check the same references without a Python installation. An unresolved reference leaves the destination intact. Unchanged copies retain their original bytes.

The embedded modules contain the pinned SDK's discovery, negotiation, scale, velocity, split and Core title-edit functions, including their JSON checks and diagnostics. To reproduce both modules, use a checkout of the official SDK with its TypeScript 5.9.3 development dependency installed. Run `node tools/generate_sdk_proposals.mjs ../Open-Song-Timeline-Format --check` from Studio. Normal Studio builds use the checked-in output. The shared proposal fixture, both generated modules and the Python SDK archive are covered by the pin check.

## Reviewing a change

Run `python tests/sdk_copy_tools.py <Studio-executable> <StudioEffects-directory>` to exercise the installed VST3s, source takes and comp outputs, section and chord offsets, and pickups across clip boundaries. The test reopens the resulting standalone scores and projects for Core 5.4 / OSTFP 1.4 and candidate Core 6 / OSTFP 2. On GUI builds configured with Python this is also the `ostf_studio_sdk_copy_tools` CTest.

With Python 3.11+ detected at configure time, run `ctest --test-dir <gui-build> -C Release -R "^ostf_studio_sdk_writer$" --output-on-failure`. For an existing build configured without Python, run `ostf_studio_ostfp_tests --sdk-writer <absolute-Studio-checkout> <absolute-python-executable>`. This covers unchanged copies, edited standalone and packaged scores, preserved embedded assets and destinations protected after a rejected edit.

For the four public tool implementations, build the official Windows host from the pinned SDK and run the following check. It reads each installed VST3's descriptor, negotiates and encodes a request with the Python SDK, then compares the shared and legacy replies from the actual component. Tool discovery and proposals run in-process and do not require Python or the test host.

```sh
python tools/check_shared_tool_sdk.py --upstream ../Open-Song-Timeline-Format --probe <path-to-sdk-loader.exe> --plugins <path-to-StudioEffects/Release>
```

1. Check the official default branch’s `STATUS.json`, `sdk/SCOPE.json`, `sdk/API_REFERENCE.md`, and its product-independent developer guide. Look up the relevant registry entry, released schema and example for a format change. A sibling SDK checkout can be used to examine work ahead of the pin.
2. Compare the applicable API with the complete Studio operation, including old projects, undo and failure behaviour. Record which interface or fixture was reused, or the specific missing operation, with the change.
3. Run the check with `--upstream` to see which native sources, interfaces and guidance changed between the pin and the checkout’s HEAD. For an upgrade, import exact files from the chosen commit, update the manifest hashes and notices together, and run the relevant integration tests. Builds use the committed pin.

```sh
python tools/check_ostf_sdk.py
python tools/check_ostf_sdk.py --upstream ../Open-Song-Timeline-Format
ctest --test-dir <gui-build> -C Release -R "ostf_sdk_pin|ostf_studio_sdk_overview|ostf_studio_52|ostf_studio_demo_gallery" --output-on-failure
ctest --test-dir <gui-build> -C Release -R "^(ostf_note_split_tests|ostf_sdk_split_contract|ostf_studio_(external_host|track_tools|piano_edits|ostfp_tests|52|sdk_overview|sdk_timeline|startup|open_project|open_score)|ostf_scale_host_resize)$" --output-on-failure
```

For the Scale Editor, run the Windows SDK probe that supports `--scale-context` against the built module. This check feeds the official Python host a Core 5.4 score in a score-only OSTFP 1.4 archive, requests two chord placements from the VST3, commits and reopens the archive, then compares the bytes after Undo. The Studio host test `ostf_scale_host_resize` also exercises existing assignments, an editable Studio project and Redo.

```sh
python tools/check_scale_sdk.py --upstream ../Open-Song-Timeline-Format --probe <path-to-sdk-probe.exe> --module "<bundle>/Contents/x86_64-win/OSTF Scale Editor.vst3"
```

For Note Split, the matching official Windows probe loads the built VST3. This check sends the shared intervals and writes its proposal with the official Python SDK. It reopens the standalone score and package from disk, compares their score bytes and checks each stroke for both Core 5.4 / OSTFP 1.4 and candidate Core 6.0 / OSTFP 2.0. [Build the official Windows probe](https://github.com/yoh-nak/Open-Song-Timeline-Format/blob/79bc4952583accfb0d1d65a9db8c9f11f8637ecc/sdk/cpp/README.md)

```sh
python tools/check_note_split_sdk.py --upstream ../Open-Song-Timeline-Format --probe <path-to-sdk-probe.exe> --module "<bundle>/Contents/x86_64-win/OSTF Note Split.vst3"
```

The reader accepts a 4 MiB standalone score. Its OSTFP budget is 64 MiB on disk, 1,024 members, 128 MiB expanded, 4 MiB for the manifest and 64 MiB per member. Embedded sources stay in memory during inspection. No external audio or plug-in is loaded. The overview checks the subset of score fields it displays. The released 5.4 samples and the upstream migration fixture exercise the native integration. [Fixture provenance](../../tests/fixtures/sdk/README.md)

The reader links Studio’s existing jsoncons and JUCE zlib. Windows uses the upstream CNG SHA-256 backend. Other platforms use JUCE SHA-256 over the same original bytes. The SDK uses the [MIT license](../../licenses/OSTF-Tools-SDK-MIT.txt). The generated path table carries the [Unicode notice](../../licenses/OSTF-SDK-Unicode.txt).

## Portable DSP pitch

The MIT renderer and license in pitch/ come from SDK 1.1.28 at 79bc4952583accfb0d1d65a9db8c9f11f8637ecc. The C++ mono_pitch.hpp example adapts the SDK Python yin-cmnd-v1 estimator at separate development commit 7c2a65a9063e44b7ebb319c70ed62f9edc058871. It adds no exported ABI. Run `python tools/check_ostf_sdk.py --upstream <release-checkout> --pitch-upstream <development-checkout>` for both Git comparisons. Local file checks require neither checkout.
