# Official OSTF SDK in Studio

Studio builds the C++ reader and VST3 tool interfaces and follows the JUCE stream example from revision `f498d071a10b6e1ea2ec63e6940b1079061c6ec2` of the official repository. The package sources and interface header are unmodified. Each file’s upstream path, destination and SHA-256 are in the [pin manifest](upstream.json). [Official Studio integration guide](https://github.com/yoh-nak/Open-Song-Timeline-Format/blob/f498d071a10b6e1ea2ec63e6940b1079061c6ec2/docs/STUDIO_INTEGRATION.ja.md) · [SDK scope](https://github.com/yoh-nak/Open-Song-Timeline-Format/blob/f498d071a10b6e1ea2ec63e6940b1079061c6ec2/sdk/SCOPE.json)

| Studio operation | Where the SDK applies |
| --- | --- |
| Open a 5.4.0 score or a 6.0.0 candidate | `inspectOstfScoreOverview` reads the fields needed for the display. File → Open shows an overview and keeps the current project active. |
| Open an OSTFP containing one of those scores | `classifyOstfpVersions` selects 1.4.0 + 5.4.0 or 2.0.0 + 6.0.0. Studio uses the same bounded stream and ZIP checks as the upstream JUCE example. It calls `prepareOstfpReadOnlyScore` to obtain the verified score member for both the overview and extraction. |
| Extract the original score | The inspection retains the bytes verified against the Manifest. **Extract score…** writes that snapshot as a standalone .ostf. No reserialization, version upgrade or reread of the source file is needed. |
| Extract an embedded WAV | `decodeOstfpManifestJson` lists assets declared as `audio/wav`. Studio resolves the chosen document reference with `readOstfpDeclaredResource` or an unbound asset with `readOstfpEmbeddedAsset`. An unresolved declared reference fails the export and preserves the destination. |
| Inspect the song structure | The overview displays SDK section names, the initial key and the first key change with its source tick. |
| Inspect clips, notes and exact frame positions | The timeline uses the retained native track, clip and note projections from the opened score. It calls `ostfElapsedSampleFrames` for the selected event's start and end. The displayed rate is local to the inspector. |
| Apply a Note Split preview in an editable take | The bundled tool sends the preview's stroke intervals and velocities through its Studio host connection. The host runs `parseDraftNoteSplits` on its own selection and `stageDraftNoteSplits` with the edit revision and host-reserved IDs in JUCE's embedded JavaScript engine. The accepted strokes use Studio's existing take-aware edit and Undo transaction. |
| Display the declared score length | The overview uses `ostfElapsedScoreSeconds` over the declared tick span when the tempo map resolves it. |
| Edit, save and reopen supported older projects | Studio owns its existing schema-pinned readers, writers and undo transactions. The SDK overview does not provide an editable document or a version migration. |
| Discover OSTF Tools and adjust selected-note velocity | Studio and the devices use the [draft VST3 interface](../ostf-tools-sdk/README.md). The host validates proposals against the current selection before editing. |
| Negotiate and validate public proposals | The host uses `parseDraftToolDescription` and `negotiateDraftTool` with its supported revision, operation, target and host features. It decodes velocity replies with `parseDraftVelocityChanges` and checks the original values against the selected notes. Scale proposals go through `stageDraftScaleAdditions` at preview and again at Apply with the current edit revision. The SDK detects ID and time conflicts against the existing placements. |
| Request a proposal from a scanned VST3 | The browser accepts revision 1 velocity, scale and note split proposals from a JUCE-hostable VST3 class, including classes without the Studio track-tool interface. Targets are selected notes in the editable take and the selected or cursor bar. Studio retains the reviewed changes across the approval dialog. |
| Scale Editor | The VST3 advertises revision 1 `edit-scale` for `harmony-range`. On the global scale lane, **Suggest scales for this bar…** uses `readScaleProposal`. Studio checks the range, IDs, intervals, occupied spans and source bytes before committing one undoable edit. Replacement, deletion and track-specific directions use the Studio editor. |
| Playback, metering, hardware and audio DSP | Studio owns the real-time engine. SDK file inspection and package hashing run on the song-loading worker. Tool negotiation and proposal checks run on the control thread when the tool is connected or an edit is requested. |

## Remaining integration points

Studio now uses all four published draft VST3 interfaces (discovery, scale, velocity and note split), the native read-only timeline and exact frame conversion. The package inspector extracts scores and WAVs. Additional local asset types need a Studio operation that consumes them.

Note Splitter proposal validation now runs in the desktop app without installing Node or Python. Studio checks the captured project, take and selection, and commits the staged notes as one undoable edit. Older tool/host combinations and generated previews beyond the draft's 65,536-byte single-proposal limit use Studio's deterministic settings path. An invalid submitted proposal fails the edit.

Before committing a validated proposal, Studio reserves the additional note IDs and calls `stageDraftNoteSplits` against the captured edit revision. Studio checks those IDs against every stored track before it inserts the duplicates. The SDK's standalone and package writers target direct notes in Core 5.4.0 and selected 6.0 formats. Studio's editable projects currently go up to Core 5.2.0. Connecting those writers to File → Save requires matching the selected clip and take to the saved document, checking references and preserving the rest of the package. Studio and Note Split use the public `readNoteSplitProposal` and `INoteSplitProposal` for the browser workflow. [Upstream transaction APIs at the reviewed revision](https://github.com/yoh-nak/Open-Song-Timeline-Format/blob/f498d071a10b6e1ea2ec63e6940b1079061c6ec2/sdk/API_REFERENCE.md)

The embedded code contains the pinned SDK's discovery, negotiation, scale, velocity and split functions together with their JSON checks and diagnostics. To reproduce it, use a checkout of the official SDK with its TypeScript 5.9.3 development dependency installed. Run `node tools/generate_sdk_proposals.mjs ../Open-Song-Timeline-Format --check` from Studio. Normal Studio builds use the checked-in output. The shared proposal fixture and the generated code are covered by the pin check.

## Reviewing a change

1. Check the official default branch’s `STATUS.json`, `sdk/SCOPE.json`, `sdk/API_REFERENCE.md`, and its Studio integration guide. Look up the relevant registry entry, released schema and example for a format change. A sibling SDK checkout can be used to examine work ahead of the pin.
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

For Note Split, the matching official Windows probe loads the built VST3. This check sends the shared intervals and writes its proposal with the official Python SDK. It reopens the standalone score and package from disk, compares their score bytes and checks each stroke for both Core 5.4 / OSTFP 1.4 and candidate Core 6.0 / OSTFP 2.0. [Build the official Windows probe](https://github.com/yoh-nak/Open-Song-Timeline-Format/blob/f498d071a10b6e1ea2ec63e6940b1079061c6ec2/sdk/cpp/README.md)

```sh
python tools/check_note_split_sdk.py --upstream ../Open-Song-Timeline-Format --probe <path-to-sdk-probe.exe> --module "<bundle>/Contents/x86_64-win/OSTF Note Split.vst3"
```

The reader accepts a 4 MiB standalone score. Its OSTFP budget is 64 MiB on disk, 1,024 members, 128 MiB expanded, 4 MiB for the manifest and 64 MiB per member. Embedded sources stay in memory during inspection. No external audio or plug-in is loaded. The overview checks the subset of score fields it displays. The released 5.4 samples and the upstream migration fixture exercise the native integration. [Fixture provenance](../../tests/fixtures/sdk/README.md)

The reader links Studio’s existing jsoncons and JUCE zlib. Windows uses the upstream CNG SHA-256 backend. Other platforms use JUCE SHA-256 over the same original bytes. The SDK uses the [MIT license](../../licenses/OSTF-Tools-SDK-MIT.txt). The generated path table carries the [Unicode notice](../../licenses/OSTF-SDK-Unicode.txt).
