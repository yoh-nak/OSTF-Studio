# OSTF Tools C++ SDK

`tools_vst3_draft.hpp` is an unmodified copy from the official SDK at commit `a409e2a39b89ce77e62f228debb55311ef8cfcfd`. Studio, Motif Expander, Velocity Shaper and Velocity Range compile against this copy. The header depends on the VST3 headers already provided by JUCE. [Upstream source](https://github.com/yoh-nak/Open-Song-Timeline-Format/blob/a409e2a39b89ce77e62f228debb55311ef8cfcfd/sdk/cpp/include/ostf/tools_vst3_draft.hpp) · [MIT license](../../licenses/OSTF-Tools-SDK-MIT.txt)

When updating, compare the official discovery revision, interface IDs, size limits and ownership rules, then run the Studio track-tool host test against the rebuilt module. The upstream Python and TypeScript velocity proposals describe a different operation. Studio uses its own selection, audition and take transactions for motif variations.

Velocity Shaper implements the SDK’s discovery and velocity proposal interfaces for a selected-note offset. Both sizing and copying observe the same settings. The parameter is `selection-offset`. Entries with inherited velocity are preserved. Studio adds its own time and take context for section curves, beat accents and audition.

Velocity Range also implements discovery and the velocity proposal. Studio calls the pinned SDK’s two-pass reader on the VST3 component, validates the returned edits against its selected notes and takes ownership of undo. This uses existing note velocity fields on save. The Studio-specific track-slot attachment is still required to open an interactive tool in Studio.

Practice Drummer and Transpose reuse this pinned discovery interface. Their operation IDs are `org.ostf.studio.generate-practice-drums` and `org.ostf.studio.transpose-notes`. Both declare the Studio section-tool and edit-transaction requirements. Their committed results are ordinary OSTF MIDI score data.
