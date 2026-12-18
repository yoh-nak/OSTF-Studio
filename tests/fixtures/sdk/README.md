# SDK reader fixtures

`retained-preset-recovery.candidate.ostfp` and `retained-preset-recovery.preset` are the exact `recovery.ostfp` and `external-preset.bin` members of the SDK 1.1.25 retained-preset test fixture at `10504ad28343111a0c282a276f7ffee9c1fba4e1`. Their SHA-256 hashes are `327f5ee24b2449683a97847a77da3bd92fea6b5fdc77333bb39059885cc0e3d1` and `036b95e191e18995f34329b3e0eb5be50809731b245be2f74825c7aba3c343c9`. The regression uses only the test archive and synthetic preset. The archive retains the CC0 baseline `05-dsp-fallback.ostfp` as history. [SDK test fixture source](https://github.com/yoh-nak/Open-Song-Timeline-Format/blob/sdk-v1.1.25/examples/sdk/fixtures/retained-preset-host-acceptance.zip) · [SDK example and test license](../../../licenses/OSTF-Tools-SDK-MIT.txt)

The [PCM comparison example](pcm) pairs an OSTFP 1.4 project with its Implementation Profile and a 52-byte external reference WAV. It derives the package structure and profile from CC0 examples 09 and 07 in the official 5.4.0 baseline. The two stereo frames use the [SDK 0.1.0 comparison vectors](https://github.com/yoh-nak/Open-Song-Timeline-Format/blob/d64393976ac76e5874f2ac4789f5e077de8994b3/sdk/fixtures/pcm-observation-comparison.json). The subject contains the signed samples `0, 0, 16384, -16384`. The reference contains four zeroes. Reading both WAV files yields a maximum absolute error of 0.5 and an RMS error of √0.125. The two observations use tolerances 0.5 and 0.25 respectively. [How to open the example](../../../docs/manual/en.md#sdk-pcm-evidence)

`serial-delay.ostfp` is the official SDK example for a 48 kHz stereo graph with gain −2 and a two-frame delay. The tests use its exact released bytes and generate the 2.0 test project with the same SDK. The pinned [serial compressor example](https://github.com/yoh-nak/Open-Song-Timeline-Format/blob/sdk-v1.1.0/examples/sdk/serial-compressor.ostfp) provides the linked stereo compressor for the sidechain regression. The test binds a mono detector through the SDK 1.1 unity matrix and checks matching output in both OSTFP editions. The file hash and source location are recorded in the pin manifest. [Original SDK example](https://github.com/yoh-nak/Open-Song-Timeline-Format/blob/d64393976ac76e5874f2ac4789f5e077de8994b3/examples/sdk/serial-delay.ostfp) · [Upstream license policy](https://github.com/yoh-nak/Open-Song-Timeline-Format/blob/d64393976ac76e5874f2ac4789f5e077de8994b3/LICENSE-POLICY.md)

The exchange regression uses the four archives named in the official `musical-snapshot-projection.json` vectors. Examples 03, 09, 10 and 12 are unmodified CC0 files from the locked 5.4.0 baseline. The test checks the exact output archive and the omitted members for each example. [Pinned SDK inputs](../../../third_party/ostf-sdk/upstream.json)

| Additional exchange fixture | SHA-256 |
| --- | --- |
| `09-reproducibility.ostfp` | `5849324777a744608eff8801e06923becea4cb64dadd6968d85a85657f104ae8` |
| `10-generative-portable-project.ostfp` | `314929837f4ab1940016f8d1416d0f1395e8f410bbc7064a97aec007f5781873` |
| `12-generation-candidate.ostfp` | `61d637038b1c257d8ec1d0cfe44bfddef8080b0358a578e28712ed696bf92ded` |

`05-dsp-fallback.ostfp` is the unmodified CC0 example from the same locked 5.4.0 baseline archive as `04-portable-dsp.ostfp` (file SHA-256 `55a5ddf6280ff6d279cce3689e089e969f752ead8d17f6609aab3e41a21c42a1`). The Studio regression checks the retained audio asset, its relationship to the DSP graph, the basis for that declaration and its saved region count.

`lite-collapse-cases.json` is the official SDK conversion vector, byte-pinned in the SDK manifest. The native bridge regression uses its Lite song, expanded Core score, wrapper identity and examples that would lose musical data. [Pinned source paths and hashes](../../../third_party/ostf-sdk/upstream.json)

`midi-take-selection.candidate.ostf` is the official candidate example with a muted recording and an active silent comp. The writer regression also uses a fixed-version variant and breaks its selected comp reference in memory to verify the SDK's field pointer.

The Audio Comp regression projects are the exact inputs to the public inspection and write calls in the upstream Python SDK test. The 1.4 fixtures come from the `audio` and `related` cases at `ed3e261`. The candidate fixtures come from `two_comps` and the successful `comp-review` retirement at `a108286`. Each package contains the test score and synthetic assets. [Fixed-package fixtures](https://github.com/yoh-nak/Open-Song-Timeline-Format/blob/ed3e261c676e91e56c97c3b4536dacf0d94613cd/sdk/python/tests/test_tool_negotiation.py) · [Candidate fixtures](https://github.com/yoh-nak/Open-Song-Timeline-Format/blob/a108286160e356d52da6d995dede8145c6ea6e00/sdk/python/tests/test_tool_negotiation.py)

| Project | SHA-256 |
| --- | --- |
| `audio-comps.ostfp` | `9ded06982d9f39c6fff95d6b10a2543cb0224d8dd172ddd5497a1e087ebd57b9` |
| `audio-comp-render.ostfp` | `80c2fb8208dfb353ebe91725369aab93bc815ef7f0a3c34131b2d38548319845` |
| `audio-comps.candidate.ostfp` | `6b1b6459c24e7c26d647d6c45e9d97845f8dcc9c98468e123aba237195afd05c` |
| `audio-comp-render.candidate.ostfp` | `256235b0038fd51550e712d9e092cea9036a7b80049d6e0ef72e6f3df2bf3fd8` |

`prepared-route.candidate.ostfp` is the output of the official [candidate interoperability fixture](https://github.com/yoh-nak/Open-Song-Timeline-Format/blob/ad6215c37573ac8a39aeb5a779c2f5d8e740e21e/sdk/rust/tests/candidate_interop_fixture.mjs). With the upstream TypeScript SDK built, run `node sdk/rust/tests/candidate_interop_fixture.mjs <output.ostfp>`. Its SHA-256 is `64e3eaf3fb09cee53390d7f7ae44bb49c077f4fc48de0b0bdcc82c39de86eea7`. Its first visit starts at source tick 480 and performance tick 0. The prepared session selects the second visit.

`direct-clips.ostfp` is the score-only copy of the CC0 `03-musical-expression.ostfp` fixture used to test supported 1.4 writes. It retains the original `mimetype` and `score.ostf` bytes and uses an empty `documents` list in the manifest. All three members are stored. Its SHA-256 is `f9f97af544226650c1296c32c0d8e17aba2f349f0cf966f515e700aa35782aa5`. The original fixture exercises the SDK’s refusal to change documents that require separate review.

The audio extraction tests use the released `04-portable-dsp.ostfp` (8,282 bytes, SHA-256 `52c50de7fcb95843be67192e8030ca3447d5bdf49c43af2e5ad32be7b0db6a31`) and the candidate generated from it. Both embed the same 96,044-byte WAV and declare its Production resource binding. The release fixture matches the official baseline lock and shares the examples’ CC0 license.

`02-expanded-song.ostf` and `03-musical-expression.ostfp` are unmodified entries from the official 5.4.0 baseline archive, SHA-256 `49e3e9dcc372a83603fc52383598c9429e90b94d8cd3d88e2c84fc2718f7d1cd`. The package contains deflated members. The original examples are distributed under [CC0](LICENSE-CC0.txt). [Baseline lock](https://github.com/yoh-nak/Open-Song-Timeline-Format/blob/58ce1897cc3bfd777deee193c1d5b3129e27eaf0/baseline.lock.json)

`portable-dsp.candidate.ostfp` and its embedded `portable-dsp.candidate.ostf` are generated from the baseline’s `04-portable-dsp.ostfp` using the pinned SDK. The generator asserts that it can recover the original package byte for byte. In a prepared upstream checkout run `node examples/sdk/prepare_studio_candidate_fixture.mjs <new-directory>`. The expected candidate package SHA-256 is `04d30891854f470d9cd433c0fb3e587d21a2223d21fc6b2db28660c15136e554`. [Official generator](https://github.com/yoh-nak/Open-Song-Timeline-Format/blob/58ce1897cc3bfd777deee193c1d5b3129e27eaf0/examples/sdk/prepare_studio_candidate_fixture.mjs)

The WAV alignment fixture combines the pinned [composition-with-intro score](https://github.com/yoh-nak/Open-Song-Timeline-Format/blob/sdk-v1.1.0/examples/sdk/composition-with-intro.ostf) and a JSON report derived from the [official upstream alignment test](https://github.com/yoh-nak/Open-Song-Timeline-Format/blob/sdk-v1.1.0/examples/sdk/test_audio_note_alignment.py). Open [note-alignment-core.ostf](note-alignment-core.ostf), choose **Align WAV note candidates…**, select [note-alignment-analysis.json](note-alignment-analysis.json), and choose `lead / lead-1`, source origin 1440 and grid 24. The reviewed A4 starts at tick 1464 and ends at tick 1488.
