# Existing Studio operations and the OSTF SDK

## SDK 1.1.29 review

Studio pins `6cd49f4faa445822ec61a1b247a1bd70b5685dbe`. [Release scope](https://github.com/yoh-nak/Open-Song-Timeline-Format/blob/sdk-v1.1.29/sdk/SCOPE.json) · [Developer guide](https://github.com/yoh-nak/Open-Song-Timeline-Format/blob/sdk-v1.1.29/sdk/DEVELOPER_GUIDE.ja.md)

* The file-copy dialog uses conversion_worker with the large media capability profile. Tests cover score extraction, DAWproject arrangements and archives, MIDI events and notes, SVP 113, USTX 0.6, VSQX 4, ChordPro, MusicXML/MXL and cancellation, changed input and exclusive output. MusicXML requires opening tempo. The optional single-part PDF profile uses ReportLab 4.4.9 or 4.4.10. These preview routes do not change default project writers.
* PCM exchange uses SoundFile 0.13.1. Additional render_worker copies use PyAV 16.0.1 with SoundFile. Studio only offers these for stereo WAV/AIFF/FLAC up to 16 MiB and four million frames at a supported native rate of 44.1 or 48 kHz. Opus requires 48 kHz. Installed encoders determine the list. This does not replace the live mixer or change export defaults.
* The ostf.theory/1 report analyzes Core 6 or OSTFP 2 with notes or chart evidence. Native SDK review and functions handle ranking, chord regions, tone roles and progressions. Over-budget region splitting keeps the existing algorithm. Scale proposals use SDK collision-free IDs for equivalent gap additions. Test with tests/scale_take_context.js and the Studio theory guide smoke check.
* Keep Studio timeline scopes, disabled-clip filtering, instrument presets, interactive scale choices and live Singer voice state. The singing DSP examples do not establish equivalent output for these user settings. The Studio SDK playback and pitch probes cover the existing paths. Codec availability, vendor application compatibility, GUI behavior and cross-platform verification are separate checks.

### DAWproject clip rendering

The optional `renderClips` settings on arrangement JSON and arrangement ZIP exports need the package-local SDK module for pitch preservation and regional transposition. The SDK archive alone cannot load a shared library by a path inside the ZIP. Studio builds the pinned clip_stretch.cpp and stages the native module beside the matching Python adapter for this operation. No native code is loaded from the input arrangement.

For the test clip at 120 BPM, this example extends a 0.5-second WAV to 1.5 beats and raises it by twelve semitones. Replace the placeholder with the actual digest of the complete original WAV. The clip index starts at zero. Range positions are normalized to the source span.

```json
{"renderClips":[{"clip":0,"sourceSha256":"<64 hex digits>","warp":{"cycleBeats":1.5,"preservePitch":true},"pitchRanges":[{"start":0,"end":1,"semitones":12}]}]}
```

The ostf_sdk_clip_stretch test checks both containers, validates the rendered WAV digest, verifies the original input stays intact, and checks the missing-module refusal. For a 440 Hz signal the 18,000-frame output at 24 kHz measured 294 Hz with rate change alone, 440 Hz with pitch preservation and 880 Hz with the added octave. This test checks timing and pitch. It does not measure perceived quality.

### Chord and scale fit

The native SDK theory/timeline.hpp Fit operation supplies pitch-class membership weighted by overlap ticks and percentage rounding. Studio keeps the original wide calculation above 9,007,199,254,740,991 ticks. The theory guide smoke test compares all 128 MIDI pitches against all 4096 masks, checks rounding for all integer ratios through 512 ticks, and checks empty and oversized inputs. The complete Timeline analysis requires unique gate IDs and has different reference and fallback behavior. Studio retains its own scope resolution for interactive edits and shared clips.

The 1.1.29 global audition example uses a sample host namespace. It does not define a Studio device binding for released projects. Persisting those example IDs or replacing Studio live voice state with a different DSP model would change existing sessions or playback.

### Track-based vocal export

The 1.1.29 worker advertises separate Core 6 track and voice routes with the same VSQX and USTX identifiers. The host now preserves both when LibreSVIP 2.9.3 is available. The track route also supports SVP 100. The SDK requires constant tempo, 4/4 meter and compatible timing on a 480 PPQ grid. The host displays the first 128 melodic IDs and the total count. The SDK validates the selection and reports omissions, including lost pronunciation.

The route-menu regression checks SDK capabilities against the host's choices for each input type. The local environment exposed all 87 worker routes with optional codecs and 78 available routes without them. This covers discovery. Separate round trips use the upstream examples/sdk/conversion-host/cases.json selections and singing/voices.ostf. LibreSVIP reopened 1, 2 and 3 tracks respectively for SVP, VSQX and USTX. External vendor editors remain unverified.

### Conversion transaction coverage

Run `python tests/sdk_conversion.py --all-routes` to check that every available conversion_worker route completes preview, acceptance and exclusive publication for at least one input. The assertions distinguish built-in and LibreSVIP exports. The tests extract the original score from copper-mile (OSTFP 1.1), 06-plugin-applied-transaction (1.2), 03-musical-expression (1.4) and a score-only 2.0 package. They exercise each version both directly and inside its package. Explicit track selection covers instrumental melodies. An altered package member fails its digest check and provides no vocal IDs. PCM copies are checked against the original samples.

The local Windows test completed 87/87 routes with the optional codecs and 78/78 available routes in the base environment. These numbers exclude the separate rendered-audio worker and theory reports. This is worker transaction coverage. It does not establish external product compatibility or cover all combinations of options and input content.

### Whole-song scale report

The SDK planScales API accepts Core 6.0 without Clip Choices. The editable Studio ScaleDocument accepts 5.0–5.2. Feeding it directly into the new planner would require an edition change. The file-copy dialog instead accepts a saved Core 6.0 score or the active score in OSTFP 2.0. The host limits score bytes to 16 MiB and report output to 16 MiB. The SDK limits charts to 4096 chords.

Set OSTF_SDK_NODE to an absolute Node.js executable. The worker uses planScales and inspectSelection. A supplied catalog of ascending interval lists additionally invokes selectAssignments. For example, `{"strategy":"smooth","catalog":[[0,2,3,5,7,9,10],[0,2,3,5,7,8,10]]}` covers the D minor test fixture. Unsupported catalog entries or missing matches fail without publishing a partial report. Rows include issues, proposed ranges and comparison data. The report is host JSON and is never written back into a score.

## SDK 1.1.28 review (historical)

Studio pins the published revision `79bc4952583accfb0d1d65a9db8c9f11f8637ecc`. The release includes new stable scoped operations and retains the nine SDK 1.0 stable operations. The edits to the 6.0 Tools profile document optional preview operations. The published score and package schemas retain their meanings. [Release](https://github.com/yoh-nak/Open-Song-Timeline-Format/releases/tag/sdk-v1.1.28) · [Scope](https://github.com/yoh-nak/Open-Song-Timeline-Format/blob/sdk-v1.1.28/sdk/SCOPE.json)

| SDK surface | Studio integration |
| --- | --- |
| Note Split, Scale and Velocity proposal code | The pinned JavaScript subset picks up the shipped input validation and negotiation. Its Note Split staging also pulls in the SDK's new ID-list validator. Existing proposal operations and host selection scopes apply. |
| `read_core_tempo_meter_map` | OSTFP 2.0 readiness shows the SDK's authored Source Tick tempo and meter points when the package's Production or retained-audio review has already verified the score. BPM is represented exactly as a rational number. The display is bounded and errors from the supplementary map leave readiness diagnostics available. |
| `plan_transport_block` | The deterministic frame spans are useful as a reference for continuous transport. Live Studio transport also owns wall-clock or host synchronization, rendered media, MIDI chase and state recovery. The Python path has no real-time callback contract. |
| Native Audio Region staging and Visit Audio Comp selection | The stable SDK functions stage reviewed, constrained OSTFP 2.0 copies. Studio's editing commands operate on the live session model and own revision checks and Undo. Direct replacement requires a mapping and validated commit path, including companion and saved-render handling. |
| Direct note and MIDI value staging, MIDI sessions, notation and DAWproject | The preview APIs and format adapters have their own version and feature boundaries. Existing native editing, routing, score notation and project exchange paths have broader Studio-specific state to retain. |
| Offline audio, singing, analysis and device references | Existing DSP, instruments and audio features have separate offline, state, timing and live-host contracts. Reference results and installation evidence apply to their documented inputs. |

## SDK 1.1.27 review

The published SDK 1.1.27 pin is `3c0c143b745afa5e3158a67bd0100c90a3409611`. The native archive reader, Python worker and generated JavaScript use the same upstream revision. [Release](https://github.com/yoh-nak/Open-Song-Timeline-Format/releases/tag/sdk-v1.1.27) · [Stable scope](https://github.com/yoh-nak/Open-Song-Timeline-Format/blob/sdk-v1.1.27/sdk/SCOPE.json)

| SDK surface | Integration decision |
| --- | --- |
| Native OSTFP Manifest opening | The pinned reader uses the upstream rules for retained-render coverage and rejects bindings that point to opaque supplement or metadata documents as resource registries. The existing CTests exercise legacy and current score/package opening, including retained audio. |
| `assess_ostfp_native_restore` | The readiness dialog compares observed renderer details with a selected saved device. It submits the reviewed archive and explicitly selected local assets to the SDK. The read-only report identifies a matching saved state, unavailable or mismatched renderer, and any further checks. Studio displays the SDK's saved `onUnavailable` policy when present. The regression covers a match, absence and wrong ID on the official retained-preset fixture. |
| `export_notation_multi_measure_rests` and D6-113 | The new export API targets preview notation documents and can report display loss for a published 6.0 target. Studio's existing edited score and MusicXML paths have no D6-113 writing contract. The 1.1.27 tag adds no normative changes under `spec/6.0`. |
| Portable DSP room, plate and loudness | Room and plate use new offline plan IDs. The bundled live reverb has its own saved parameters and streaming contract. The loudness comparison covers bounded mono/stereo selections at 44.1 and 48 kHz. Studio's live meters retain history across editor openings and prepare at the host sample rate. Neither SDK path covers the full behavior of the live counterpart. |
| Bundled singing, OCR, pitch audition, grouped generation and DSP examples | Their example and preview contracts were reviewed independently of the SDK distribution. Existing product engines have separate host, file-format and real-time requirements. |

The standalone HPSS candidate has an installable C ABI with harmonic and percussive outputs. Those two estimates cannot replace Studio's instrument-stem output contract. [Standalone release record](https://github.com/yoh-nak/Open-Song-Timeline-Format/releases/tag/source-separation-v2026.12.20-rc.1)

## SDK 1.1.25 review

Studio pins the published SDK at `10504ad28343111a0c282a276f7ffee9c1fba4e1`. The native reader and the generated Python and JavaScript bundles use this revision. The reviewed release keeps OSTF 6.0.0 and the nine stable SDK 1.0 operations. [Publication receipt](https://github.com/yoh-nak/Open-Song-Timeline-Format/blob/66daf0295/docs/releases/receipts/SDK-1.1.25.json)

| SDK surface | Studio integration |
| --- | --- |
| `preflight_edition_ostfp` | The OSTFP 2.0 readiness dialog identifies the reviewed archive by SHA-256 and compares the SDK score member identity with the native reader. It displays score-overview availability independently of full package opening and shows the Manifest location of a failed binding. Current tests exercise malformed bindings, unavailable external assets, stale evidence and original-byte preservation. |
| `preflight_portable_dsp_serial` | The offline WAV worker checks the saved graph, frame count and main and detector layout before loading interleaved PCM into Python. The renderer still validates and executes the invocation, and the existing writer verifies the result before replacing a destination. |
| Notation previews and experimental IPA singing | The notation staging helpers target Core 6 preview documents. D6-113 remains a draft and the IPA example is experimental. Studio keeps its published-edition writers, editable notation and singing engine. |
| Native opening ABI and retained playback evidence | The native C facade provides another entry to the packaged inspection and reported host evidence. Studio's existing native reader and Python report cover the current overview. The published CLAP seek results qualify the specified hosts and routes. |
| Instrument DSP Keys 0.24.0 | Reviewed separately at `7784d056743ea5f94765bd8013eec00fa836824e`. Keys exposes a standalone C++ instrument library with its own setup format. The documented benchmark reports callback-budget overruns in all measured configurations. No compatible replacement for Studio's instrument or track audition entry points was identified. [Release](https://github.com/yoh-nak/Open-Song-Timeline-Format/releases/tag/instrument-dsp-v0.24.0) · [Benchmark](https://github.com/yoh-nak/Open-Song-Timeline-Format/blob/instrument-dsp-v0.24.0/sdk/instrument-dsp/BENCHMARK.ja.md) |

Upstream also records SDK 1.1.26 as a distribution candidate, source-separation HPSS as an offline preview, and the parallel Portable DSP effect examples as local verification. HPSS supplies harmonic and percussive components, so it has a different output contract from Studio's stem separator. These branches were reviewed against the published 1.1.25 pin. [Upstream status](https://github.com/yoh-nak/Open-Song-Timeline-Format/blob/66daf0295/STATUS.json)

Studio also uses the `external_assets` input and `verifiedExternalAssets` results of `preflight_edition_ostfp`. The readiness dialog associates explicitly selected files with declared asset IDs and rechecks the pinned archive on each change. The regression supplies none, one, both and deliberately swapped files for two required assets and checks that the original archive and source files remain intact. The existing native single-file verifier remains available for the individual resource workflow.

The same report now displays `retainedAudioCandidates` with the SDK's declared binding status, saved playback region IDs and diagnostics. In the upstream retained-preset fixture the missing preset blocks package reading and preview. Supplying the matching preset reveals the bound retained alternative and the SDK still returns `requires-check` for preview. The existing WAV extraction and playback workflows continue to run their dedicated validation. [Fixture provenance](../tests/fixtures/sdk/README.md)

The readiness dialog also uses `validate_edition_ostfp(external_assets=…)` to open the exact reviewed archive and resolve stored WAV bindings. The save action reruns validation with the explicitly supplied bytes before writing. It rejects a destination that aliases the source archive or any supplied asset. The regression compares the output to the embedded WAV and verifies that missing or mismatched presets preserve the existing destination.

If native OSTFP 2.0 verification refuses an invalid Manifest, the SDK preflight can report details from the same bounded archive. The regression checks an undeclared binding ID that is refused by the normal reader and independently reports the affected Manifest row and the verified Score. This window inherits the loader's rejection and has no write or playback entry points.

## SDK 1.1.0 review

The upstream publication record at `d96d49ec09da47a6f4ab964f80bf239185218886` confirms release 1.1.0 at the pinned revision. The local pin check verified the bundled files against that release and the SDK sources have no intervening changes on the reviewed upstream default branch. [Publication receipt](https://github.com/yoh-nak/Open-Song-Timeline-Format/blob/d96d49ec09da47a6f4ab964f80bf239185218886/docs/releases/receipts/SDK-1.1.0.json)

Reviewed the published tag `55fd568e7f1d0cad7e1584598174624601565656` against the previous 1.0 operation inventory. SDK 1.1 retains the nine stable operations and targets the same published OSTF 6.0.0 edition. The committed reader sources, generated JavaScript, and Python worker use the same release revision. Existing Core 5.1/5.2 import and editing use their existing model. [Release notes](https://github.com/yoh-nak/Open-Song-Timeline-Format/blob/sdk-v1.1.0/docs/releases/SDK-1.1.0.md) · [Scope](https://github.com/yoh-nak/Open-Song-Timeline-Format/blob/sdk-v1.1.0/sdk/SCOPE.json) · [Adoption guide](https://github.com/yoh-nak/Open-Song-Timeline-Format/blob/sdk-v1.1.0/docs/SDK_ADOPTION.md)

| SDK 1.1 interface or evidence | Studio integration |
| --- | --- |
| Python `preflight_edition_ostfp` | The OSTFP 2.0 overview separates reading, byte retention, editing, retained-audio preview, offline rendering and real-time processing. Studio verifies the preflight archive identity and lists bounded findings. Missing required external assets can block an SDK read while the original remains available. Studio leaves the audio-model inspector and legacy package path independent. |
| C++ `preflightOstfpExternalAssets` | The OSTFP overview reports unresolved required and optional declarations from the opened snapshot. No URI is accessed. The report does not grant access to a media file or bind it to Production. Malformed declarations produce a diagnostic while the read-only score remains available. The same interface now verifies explicitly supplied bytes from the resource verification window; it can report a result for one asset while separate required assets remain unresolved. The original Python inspector still supplies supported comparison and PCM evidence reports. |
| `inspect_ostfp_tools_edit_scope` | The package report uses the shared companion-review API for velocity, scales and note splits. The existing velocity-specific editor keeps its narrower entry point and all copy/undo boundaries. |
| Python edition package validation and Portable DSP serial render | The existing operations consume the pinned 1.1 worker. Studio’s offline workflow supplies the main WAV plus an independently selected detector WAV for a declared sidechain port. The SDK checks width and topology, including its supported mono-to-stereo detector matrix. Processing retains the authored route and sample clock. The native C package interface would duplicate the integrated C++ reader. |
| `stage_core_note_placements` and `read_core_source_tick_positions` | The standalone Core 6.0 score overview uses both APIs through the exact pinned MIT-licensed reference example. The user chooses an empty melodic clip and the score tick corresponding to WAV frame zero. The review shows exact Source Tick fractions and grid placement before saving a separate score. The SDK verifies disjoint notes, in-clip positions and valid note IDs. Studio's editable generators retain their existing layering, polyphony and takes. |
| Independent instrument routes, preset restoration, prepared Portable DSP C ABI and retained audio | The SDK demonstrates bounded host and offline evidence. The local saved-render extraction and serial-WAV audition use the existing SDK path. The preview C ABI and VST3/CLAP examples have no equivalent contract for Studio's complete audio graph, plug-in routing, automation, reset and real-time behavior. |

The readiness regression covers the prepared-route fixture and its stale-evidence variant, audio-comp variants with two unresolved required assets and an optional-only declaration, and the OSTFP 1.4 entry guard. It checks the original archive identity, both required-asset pointers and the operation statuses. The standalone smoke checks the overview action and asynchronous result.

The native overview regression uses the pinned candidate route package with the required and optional declarations from the SDK 1.1 handoff example. It verifies the diagnostic code and pointer, original score bytes and stream position. It also exercises the no-Python selector, hash match, mismatch, absent asset and unsigned hash report while another required asset is missing. The worker regressions cover both package editions and the current Portable DSP WAV workflow. [SDK handoff fixture generator](https://github.com/yoh-nak/Open-Song-Timeline-Format/blob/sdk-v1.1.0/examples/sdk/check-ostfp-handoff.py)

## SDK 1.0.0 review

Reviewed `0d7d58bb822507a17709f91014c26ff0ed403e3e` against the Studio file overview, interchange, offline generators, playback and tool host. [Release](https://github.com/yoh-nak/Open-Song-Timeline-Format/blob/sdk-v1.0.0/docs/releases/SDK-1.0.0.md) · [Measured scope](https://github.com/yoh-nak/Open-Song-Timeline-Format/blob/sdk-v1.0.0/sdk/SCOPE.json) · [Developer guide](https://github.com/yoh-nak/Open-Song-Timeline-Format/blob/sdk-v1.0.0/sdk/DEVELOPER_GUIDE.ja.md)

| Stable operation group | Studio entry or compatibility boundary |
| --- | --- |
| Open and package supported scores | The shared reader and package-as-copy operation already use `open_project` and `package_score`. The Core 5.1/5.2 editable model keeps its own readers and writers. |
| Lite expansion and collapse | The overview expands Lite with the SDK and now uses its conversion result for standalone or packaged collapse. Output identity and explicit loss approval are checked by the existing export path. |
| Core migration | The SDK stage requires a standalone 5.4 score and the caller's bound resource bytes. The score copy workflow uses the SDK’s resource migration for standalone Core 5.4. Pinned relative files can be supplied from under the source directory when the copy remains beside the source. Missing or mismatched bytes, paths outside the directory, URI schemes, and resource aliases as outputs are refused. Source bytes and existing destinations survive refusal. |
| MusicXML opening tempo | The score overview uses the SDK preview and strict stage APIs to save a separate resource-free Core 6.0 score. An authored tick-zero tempo conflict or ambiguous printed mark target prevents the copy. The usual MusicXML importer still creates editable tracks and timing. |
| MusicXML finite repeats | The score overview reads explicit MusicXML and SDK measure-map files and verifies the staged Core 6.0 or OSTFP 2.0 copy before saving. For supported bound native PCM recordings, the package workflow also displays the verified WAV identities and per-visit source-frame review before offering the copy. Unsupported playback modes and companion bindings are refused by the SDK when adding a new plan. A matching existing plan still permits a byte-identical copy. |
| Package validation | The existing package diagnostics now use the SDK's 1.4 and 2.0 validators. Studio retains its audio diagnostics, including saved renders and audio-comp data, and treats structural findings as read-only review information. |
| Portable DSP | The saved-project render path already uses `render_portable_dsp_serial` for the supported serial subset. Studio owns live routing, plug-in hosting and the transport. |
| PCM evidence | Existing fingerprint and saved-resource comparison paths already use SDK PCM evidence. Studio owns interactive audio rendering and capture. |
| Offline phrase materialization | The overview uses the SDK to stage one bar for three explicitly selected lead, bass and drum clips in standalone Core 6.0 or supported OSTFP 2.0. The package route uses `materialize_ostfp_phrase_candidate` with the archive identity. It shows note counts before saving the separate copy. The editable 5.2 generators retain sections, arbitrary tracks, take alternatives and audition. |

The 1.0 native binary reader is vendored with its decimal clock source. The byte-based exact frame query reparses the source JSON. The timeline requests it on the song worker after the selection settles, with at most one exact request in flight per timeline. Only the current row and sample rate can adopt the returned value. The parsed overview provides the immediate display and the fallback if the exact query cannot represent the range. The SDK scope still marks independent OSTF Tools host adapters as previews. Studio carries the updated shared VST3 contract with its existing negotiation and operation-specific fallbacks.

The MusicXML conversion regression uses five input fixtures copied byte-for-byte from the pinned SDK example and verified by the vendor manifest. It checks playback and print tempo, repeat visits in both file formats, and preservation of the source and destination on refusal. [Official example and map](https://github.com/yoh-nak/Open-Song-Timeline-Format/blob/sdk-v1.0.0/examples/sdk/musicxml-playback/README.md) · [Native regression](../tests/sdk_musicxml_copy.py)

To try a phrase copy, open the pinned [prepared score](../tests/fixtures/sdk/phrase-clips.ostf) or the [routing project](../tests/fixtures/sdk/phrase-routing.ostfp). Save the value of the `request` member from the [SDK fixture](../tests/fixtures/sdk/phrase-generation.json) as a JSON file, then choose **Offline phrase…** and select it. Its three parts identify the target tracks and clips, with a shared `startTick`. The melodic pitches are MIDI note numbers and the rhythm request uses the three drum slot IDs from the score. [Native phrase regression](../tests/sdk_phrase_copy.py) · [Resource migration regression](../tests/sdk_arrangement_copy.py)

## Historical SDK 0.5.0 audit

This audit covers the Studio feature branch at `d32f07e` and SDK 0.5.0 at `706fd8395183b200f1551cae15e13e27e636ff02`. The integration uses the committed C++ reader, JavaScript tool and metadata bundles, and Python worker bundle. The native reader and tool headers at this pin are byte-identical to their published 0.1.0 sources. The pin manifest identifies the imported files and fixtures. [Pin manifest](../third_party/ostf-sdk/upstream.json) · [SDK scope](https://github.com/yoh-nak/Open-Song-Timeline-Format/blob/706fd8395183b200f1551cae15e13e27e636ff02/sdk/SCOPE.json) · [Developer guide](https://github.com/yoh-nak/Open-Song-Timeline-Format/blob/706fd8395183b200f1551cae15e13e27e636ff02/sdk/DEVELOPER_GUIDE.ja.md) · [Public API and examples](https://github.com/yoh-nak/Open-Song-Timeline-Format/blob/706fd8395183b200f1551cae15e13e27e636ff02/sdk/API_REFERENCE.md)

## Replacements

`tools/check_ostf_sdk.py --upstream` verified 38 upstream files and the hashes of three generated bundles at the pin. The separate SDK checkout was at `0258b7f5c0b54965588183e8330a7696a8a4578c` during this check. All API eligibility decisions below use the pinned revision.

| Existing entry and worker operation | Previously computed by Studio | Public SDK result and compatibility check |
| --- | --- | --- |
| Package audio inspector → `inspectSdkAudioModel` → `read_production_document` | Decode the Manifest to find the Production companion. | Use the ordered `documents` from `inspect_ostfp_host_inventory` on the already opened project. Preserve the role selection, missing-document result and exact declared-member verification. The writer test opens fixed 1.4 and released 2.0 Audio Comp projects. |
| Project history → `inspectSdkProjectHistory`, checkpoint or restore → `project_history` | Decode the Manifest to list evidence roles and find the Generation declaration. | Use the same inventory for OSTFP 2.0. Evidence order, checkpoint consent and Generation ID verification still use the opened project. The history tests exercise projects with and without evidence and a Manifest with a high-precision number. |
| Restore a historical project → `project_history` | Compare the restored ZIP's SHA-256 and length to the two saved fields. | `matches_migration_history_member(output, ArtifactIdentity(...))` checks the complete restored bytes. Only a match can produce output and the receipt. Each historical edition still uses its original restore/inspect API. The history tests compare the saved ZIP byte-for-byte and check that a failed restore preserves the destination. |
| Create, verify or approve a proposal → `prepareSdkExchange` → `project_proposal` | Parse each projected Score again to read its song title. | Read `snapshot.score.title` from the `OstfpInspection` returned by `project_ostfp_musical_snapshot`. Both ends use the Score title even when the Manifest has a different title. Tests use `direct-clips.ostfp`, check an unchanged title is refused and reopen the verified output. |
| Generation job dialog → `runSdkGenerationJob` → `generation_job` | Hash the frozen Submit again with a separate SHA-256 implementation to key the saved receipt. | `inspect_generation_submit_binding(...).original.identify().sha256` uses the exact wire message. The local endpoint/key namespace, SQLite schema and transaction remain host-owned. Tests check the stored digest against the previous algorithm, concurrent retries and rejection after a whitespace-only change. |

The first two entries share one adapter. SDK inventory enforces decimal round-trip precision on the entire Manifest. Package opening accepts some more precise fractional values in unrelated metadata. Only `SDK.NUMBER_RANGE` from inventory selects the previous declaration reader on the already inspected bytes. All other errors propagate. The compatibility test exercises this case through the native history entry point. [Worker](../src/ui/sdk_writer.py) · [History regression](../tests/sdk_project_history.py) · [Generation regression](../tests/sdk_generation_job.py) · [Proposal regression](../tests/sdk_proposal_exchange.py)

## Other entry points checked

| Studio entry | Result at this pin |
| --- | --- |
| File open, Save As and project/score extraction | The edition router already uses the SDK native overview, Manifest/member checks and original bytes for the newer editions. Title and subtitle edits, versioned copy writers and Lite conversion already use their corresponding SDK calls. |
| File exchange, Generation and proposals | Snapshot projection, proposal validation, chunk recovery, transaction state and candidate verification already use public SDK calls. The endpoint, local approval database, file choices and the user's merge resolutions belong to Studio. |
| Piano roll, clip paste, Scale Editor, Note Split and velocity edits | Shared tool negotiation, proposals, scoped note selection and version-specific writes already use the SDK. The host supplies clip/take ownership, revision, selection, fresh IDs and undo. A note window filters notes for playback and cannot stand in for editing all saved notes. |
| Package timeline, audio, Expression, DSP and session parts | Musical time, applicable key scale, finite visits, MIDI entry state, Comp choices, device chains, resource binding, Expression evaluation and offline DSP render inspection already have SDK calls. MIDI device delivery, SMF encoding, realtime audio buffers, wave display and meters are host operations. |

The integration table records the actual APIs used on those paths. The fixture index identifies the examples used by the native test host. [Operation-to-API table](../third_party/ostf-sdk/README.md) · [Fixture provenance](../tests/fixtures/sdk/README.md)

## Deferred comparisons

These are seven replacement candidates or explicitly requested comparisons with a missing prerequisite. The grouping follows the existing operation or shared compatibility boundary.

| Operation | What prevents an equivalent replacement |
| --- | --- |
| Edit and write legacy scores and projects | The full editor and its undo operate through Core 5.2 and OSTFP 1.2, including older supported editions. The pinned modern Score/package writers take 5.4/1.4 or 6.0/2.0 and cannot produce those older files. |
| Open a seekable project once and retain its members | C++ `readOstfpReadOnly` returns versions and an overview. Studio also needs the same verified archive for later exact member extraction and must restore the caller's stream position. Its stream adapter retains the archive produced by `inspectOstfpZip`. |
| Read all accepted Manifest metadata | The inventory precision restriction above still requires a compatibility path. Its report also omits `projectId`, needed by the existing Lite wrapper-omission option. A transfer inventory that exposes a project ID requires a closed transfer project. |
| Verify files and borrowed buffers on native load/save paths | The C++ identity API owns a bounded byte vector. The current native callers also hash streams and JUCE buffers without another full-size copy. Forcing capture changes peak memory or I/O behavior and introduces a native crypto failure mode. The native side independently checks bytes returned by the worker. |
| Compare and merge a generated snapshot with locally edited members | Efficient Exchange inventory creates a bounded wire record for a closed transfer profile. It does not implement Studio's complete member comparison, numeric-token-sensitive Manifest comparison or user-resolved three-way parameter merge. The existing code already uses SDK member identities and validates the merged snapshot. |
| Read distributed session event history | `read_baseline_session_history` requires a trusted baseline snapshot and an independently authenticated participant ID. The existing released-package rehearsal view has a saved visit and roster. Neither a roster entry nor the selected part authenticates a sender. |
| Verify a whole project after replacing a fallback WAV | `verify_draft_dsp_fallback_replacement` opens both packages as historic native drafts. The existing comparison accepts released OSTFP 1.4 and 2.0. It checks the bound WAV and the device/graph correspondence. |

The checks cover existing Studio entry points at the revision above. A new SDK export alone is insufficient to reopen a deferred item. Compare its input edition, required evidence, output bytes and failure behavior with the corresponding row first.

## Follow-up at Studio 6abc1b0

The retained pin is SDK 0.5.0 (706fd8395183b200f1551cae15e13e27e636ff02). The prior replacement commit is 6195801. The subsequent changes do not modify the SDK writer, the native package overview, or OstfpPreview. The worker's remaining direct Manifest reads serve its numeric-precision compatibility fallback, Lite wrapper ID and three-way merge. The remaining SHA-256 call identifies a local endpoint/key namespace. The native package overview retains its verified archive for subsequent member reads.

Compared the pinned SDK scope and developer guide against upstream develop at d5562c4a3fd4c31ba954b3d4163e1e45dd46b949. Its new Core MIDI, lyric and phoneme windows and standalone resource migration require an SDK update and separate input-compatibility checks. They do not apply to the pinned worker or the historical arrangement readers in this pass. Within the checked entry points, zero additional replacements meet the existing compatibility requirements. The seven deferred groups above remain.

The existing Windows x64 Release build passed all eight selected regressions: SDK pin, OSTFP, overview, open project, Lite, history, proposals, and MIDI entry. Runtime source did not change. macOS was not exercised.

## Recovery request reuse

File → Open → Project exchange → Recover uses the already validated request from inspect_efficient_blob_request to check its matching reply with inspect_efficient_blob_chunk. The pinned SDK 0.5.0 reference documents both calls. At 706fd839, restore_efficient_blob_chunk is exactly the composition of those calls. Studio still requires a correlated reply ID, rejects duplicate messages, and passes the resulting chunks to assemble_efficient_blob. No transfer format, compatibility rule or SDK pin changes. The fixed-package exchange fixture covers shuffled requests and replies, wrong correlations, a damaged chunk, missing ranges and empty assets.

Compared the separate upstream develop revisions d5562c4a and 3c60d6c4. The SDK changes between them are CLAP examples and Portable DSP documentation, with no newly applicable replacement for the seven deferred groups.

Windows x64 Release built both OSTFStudio and ostf_studio_ostfp_tests. The SDK pin and native exchange regressions passed. There were no further equivalent replacements in the rechecked paths. macOS and manual dialog operation were not exercised.

## Follow-up at Studio 21ddae6

Reviewed SDK develop `eb5fe20cd39c6d764fc43a4b0944de47840b2e5c`, its Editing Profile, Parameter Catalog, developer guide and examples, then compared the changes since `e09e096a`. The new standalone C++ filter/limiter chain composes existing Portable DSP calls. The Python MCP examples compare rendered PCM files in bounded windows and can report whole-file sample peaks and RMS. Studio's live meters consume audio blocks continuously and its export path renders the existing track and plug-in graph. Neither existing path has the file inputs and output contract of those examples. The discovery profiles also provide no installed-tool scanner to substitute into Studio. The reviewed paths have zero additional equivalent replacements and the seven earlier deferred groups remain. The released SDK pin is unchanged.
