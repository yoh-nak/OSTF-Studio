# OSTF Tools C++ SDK

`tools_vst3_draft.hpp` is an unmodified copy from the official SDK at commit `a409e2a39b89ce77e62f228debb55311ef8cfcfd`. Both Studio and Motif Expander compile against this copy. The header depends on the VST3 headers already provided by JUCE. [Upstream source](https://github.com/yoh-nak/Open-Song-Timeline-Format/blob/a409e2a39b89ce77e62f228debb55311ef8cfcfd/sdk/cpp/include/ostf/tools_vst3_draft.hpp) · [MIT license](../../licenses/OSTF-Tools-SDK-MIT.txt)

When updating, compare the official discovery revision, interface IDs, size limits and ownership rules, then run the Studio track-tool host test against the rebuilt module. The upstream Python and TypeScript velocity proposals describe a different operation. Studio uses its own selection, audition and take transactions for motif variations.
