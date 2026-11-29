# OSTF Tools C++ SDK

`tools_vst3_draft.hpp` is an unmodified copy from the official SDK at commit `090659e4fb05beaba04ac0470528125c990bcffb`. Studio and its SDK-capable tools compile against this copy. The header depends on the VST3 headers already provided by JUCE. [Upstream source](https://github.com/yoh-nak/Open-Song-Timeline-Format/blob/090659e4fb05beaba04ac0470528125c990bcffb/sdk/cpp/include/ostf/tools_vst3_draft.hpp) · [MIT license](../../licenses/OSTF-Tools-SDK-MIT.txt)

The header and package reader share one [verified SDK pin](../ostf-sdk/upstream.json). When updating, compare the official discovery revision, interface IDs, size limits and ownership rules, then run the Studio track-tool host test against the rebuilt module. The upstream Python and TypeScript velocity proposals describe a different operation. Studio uses its own selection, audition and take transactions for motif variations.

Velocity Shaper implements the SDK’s discovery and velocity proposal interfaces for a selected-note offset. Both sizing and copying observe the same settings. The parameter is `selection-offset`. Entries with inherited velocity are preserved. Studio adds its own time and take context for section curves, beat accents and audition.

Velocity Range also implements discovery and the velocity proposal. Studio calls the pinned SDK’s two-pass reader on the VST3 component, validates the returned edits against its selected notes and takes ownership of undo. This uses existing note velocity fields on save. The Studio-specific track-slot attachment is still required to open an interactive tool in Studio.

Scale Editor, Velocity Shaper, Velocity Range and Note Split expose the same draft `IToolProposal` interface. Studio negotiates the operation, target and revision, then uses the SDK request encoder. Devices validate the envelope with the SDK before processing the input. A declined proposal ends the request. The host consults the older operation-specific interface only when the component lacks the common IID.

The plug-in browser can run scale, velocity and note split proposals directly for a scanned VST3. The user chooses a class, reviews the scale placements, velocity changes or proposed strokes, and applies the result as one Studio edit. The host checks capability declarations and bounded JSON replies before opening the review dialog. Persistent rack editors and take audition use the track-slot attachment. [Browser workflow](../../docs/manual/en.md#sdk-tools)

Note Split implements `INoteSplitProposal`. The public request carries absolute Score tick intervals. The device uses its even split count, gate, velocity contour, chance and humanize settings. It retains the same bytes between sizing and copying. The track editor also receives meter and PPQ for bar-based patterns.

Practice Drummer and Transpose reuse this pinned discovery interface. Their operation IDs are `org.ostf.studio.generate-practice-drums` and `org.ostf.studio.transpose-notes`. Both declare the Studio section-tool and edit-transaction requirements. Their committed results are ordinary OSTF MIDI score data.
