# Official OSTF SDK in Studio

Studio builds the C++ reader, JUCE stream example and VST3 tool interfaces from revision `58ce1897cc3bfd777deee193c1d5b3129e27eaf0` of the official repository. The package sources and interface header are unmodified. Each file’s upstream path, destination and SHA-256 are in the [pin manifest](upstream.json). [Official Studio integration guide](https://github.com/yoh-nak/Open-Song-Timeline-Format/blob/58ce1897cc3bfd777deee193c1d5b3129e27eaf0/docs/STUDIO_INTEGRATION.ja.md) · [SDK scope](https://github.com/yoh-nak/Open-Song-Timeline-Format/blob/58ce1897cc3bfd777deee193c1d5b3129e27eaf0/sdk/SCOPE.json)

| Studio operation | Where the SDK applies |
| --- | --- |
| Open a 5.4.0 score or a 6.0.0 candidate | `inspectOstfScoreOverview` reads the fields needed for the display. File → Open shows an overview and keeps the current project active. |
| Open an OSTFP containing one of those scores | `classifyOstfpVersions` selects 1.4.0 + 5.4.0 or 2.0.0 + 6.0.0. The upstream JUCE stream example calls `readOstfpReadOnly` and the SDK checks local member identities before returning the overview. |
| Edit, save and reopen supported older projects | Studio owns its existing schema-pinned readers, writers and undo transactions. The SDK overview does not provide an editable document or a version migration. |
| Discover OSTF Tools and adjust selected-note velocity | Studio and the devices use the [draft VST3 interface](../ostf-tools-sdk/README.md). The host validates proposals against the current selection before editing. |
| Scale Editor | The pinned interface offers a scale proposal. Adopting it for bounded additions is a future integration. Existing operations also replace scales across ranges and tracks, and need equivalent selection, conflict and undo behaviour. |
| Playback, metering, hardware and audio DSP | Studio owns the real-time engine. SDK file inspection, JSON and hashing run on the song-loading worker. |

## Reviewing a change

1. Check the official default branch’s `STATUS.json`, `sdk/SCOPE.json`, `sdk/API_REFERENCE.md`, and its Studio integration guide. Look up the relevant registry entry, released schema and example for a format change. A sibling SDK checkout can be used to examine work ahead of the pin.
2. Compare the applicable API with the complete Studio operation, including old projects, undo and failure behaviour. Record which interface or fixture was reused, or the specific missing operation, with the change.
3. Run the check with `--upstream` to see which native sources, interfaces and guidance changed between the pin and the checkout’s HEAD. For an upgrade, import exact files from the chosen commit, update the manifest hashes and notices together, and run the relevant integration tests. Builds use the committed pin.

```sh
python tools/check_ostf_sdk.py
python tools/check_ostf_sdk.py --upstream ../Open-Song-Timeline-Format
ctest --test-dir <gui-build> -C Release -R "ostf_sdk_pin|ostf_studio_sdk_overview|ostf_studio_52|ostf_studio_demo_gallery" --output-on-failure
```

The reader accepts a 4 MiB standalone score. Its OSTFP budget is 64 MiB on disk, 1,024 members, 128 MiB expanded, 4 MiB for the manifest and 64 MiB per member. Embedded sources stay in memory during inspection. No external audio or plug-in is loaded. The overview checks the subset of score fields it displays. The released 5.4 samples and the upstream migration fixture exercise the native integration. [Fixture provenance](../../tests/fixtures/sdk/README.md)

The reader links Studio’s existing jsoncons and JUCE zlib. Windows uses the upstream CNG SHA-256 backend. Other platforms use JUCE SHA-256 over the same original bytes. The SDK uses the [MIT license](../../licenses/OSTF-Tools-SDK-MIT.txt). The generated path table carries the [Unicode notice](../../licenses/OSTF-SDK-Unicode.txt).
