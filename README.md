# OSTF Studio

🌐 <img src="docs/images/flags/gb.svg" width="28" alt="English" title="English"> **English** · [<img src="docs/images/flags/jp.svg" width="28" alt="日本語" title="日本語">](README.ja.md) · [<img src="docs/images/flags/es.svg" width="28" alt="Español" title="Español">](docs/languages/es.md) · [<img src="docs/images/flags/fr.svg" width="28" alt="Français" title="Français">](docs/languages/fr.md) · [<img src="docs/images/flags/de.svg" width="28" alt="Deutsch" title="Deutsch">](docs/languages/de.md) · [<img src="docs/images/flags/br.svg" width="28" alt="Português (Brasil)" title="Português (Brasil)">](docs/languages/pt-BR.md) · [<img src="docs/images/flags/cn.svg" width="28" alt="简体中文" title="简体中文">](docs/languages/zh-CN.md) · [<img src="docs/images/flags/kr.svg" width="28" alt="한국어" title="한국어">](docs/languages/ko.md) · [<img src="docs/images/flags/tw.svg" width="28" alt="繁體中文" title="繁體中文">](docs/languages/zh-TW.md) · [<img src="docs/images/flags/it.svg" width="28" alt="Italiano" title="Italiano">](docs/languages/it.md) · [<img src="docs/images/flags/nl.svg" width="28" alt="Nederlands" title="Nederlands">](docs/languages/nl.md) · [<img src="docs/images/flags/ua.svg" width="28" alt="Українська" title="Українська">](docs/languages/uk.md) · [<img src="docs/images/flags/tr.svg" width="28" alt="Türkçe" title="Türkçe">](docs/languages/tr.md) · [<img src="docs/images/flags/id.svg" width="28" alt="Bahasa Indonesia" title="Bahasa Indonesia">](docs/languages/id.md)

Arrange chords, lyrics and takes on one musical timeline. Play the song in standalone Studio or load the workstation as a VST3 instrument in your usual DAW. [Explore what a shared OSTF score makes possible.](docs/manual/en.md#ostf-in-practice)

**Compose in ChatGPT, then open the score in Studio.** Try a four-bar prompt, download the matching OSTF and MIDI examples, and follow the illustrated import steps. [ChatGPT file guide](docs/manual/chatgpt-files.en.md)

[![Download](docs/images/navigation/download-en.svg)](#downloads) [![User manual](docs/images/navigation/manual-en.svg)](docs/manual/en.md) [![Plug-in guide](docs/images/navigation/plugins-en.svg)](docs/plugins/en.md) [![Support OSTF Studio on Buy Me a Coffee](docs/images/support-development.svg)](https://buymeacoffee.com/yohsukenak)

Studio is free to download. A coffee helps fund the next round of instrument development, testing and documentation.

![Paper Lantern Replies in Live Session, with current and upcoming chords above the section and take grid](docs/images/ostf-studio-live-session.png)

<a name="downloads"></a>

## Download Public Alpha 3

Choose Setup for Windows x64 or the disk image for a Mac with Apple silicon. Both include the standalone application and 58 selectable VST3 plug-ins.

[![Windows x64 Setup](docs/images/navigation/win-setup.svg)](https://github.com/yoh-nak/OSTF-Studio/releases/download/v1.0.0-public-alpha.3/OSTF_Studio_1.0.0-public-alpha.3_Windows_x64_Setup.exe) [![macOS Apple silicon](docs/images/navigation/mac-arm.svg)](https://github.com/yoh-nak/OSTF-Studio/releases/download/v1.0.0-public-alpha.3/OSTF_Studio_1.0.0-public-alpha.3_macOS_arm64.dmg)

[Release notes and corresponding source](https://github.com/yoh-nak/OSTF-Studio/releases/tag/v1.0.0-public-alpha.3) · [Public Alpha 2, including Intel Mac and Windows Portable](https://github.com/yoh-nak/OSTF-Studio/releases/tag/v1.0.0-public-alpha.2) · [Changelog](CHANGELOG.md)

## Try Public Alpha 3

The illustrated guides cover **62 devices**. The development build combines Lead and Pad in Asterism and includes Visual Mic for microphone response matching and Visual Pickup for guitar/bass DI shaping with optional acoustic body IR. Visual Noise Gate controls quiet intervals, Visual Noise Cancel learns line or room-noise profiles, and Visual Rider moves track gain toward a target. [Visual Mic](docs/plugins/eq-dynamics.en.md#visual-mic) · [Visual Pickup](docs/plugins/eq-dynamics.en.md#visual-pickup) · [Visual Noise Gate](docs/plugins/eq-dynamics.en.md#visual-noise-gate) · [Visual Noise Cancel](docs/plugins/eq-dynamics.en.md#visual-noise-cancel) · [Visual Rider](docs/plugins/eq-dynamics.en.md#visual-rider)

Open **File → Demo songs** to try these workflows.

| Demo | What to try |
| --- | --- |
| Copper Mile | Click the headphones on either opening guitar take to hear it with the band. Compare velocities and choose the take for this section. [Take lanes](docs/manual/en.md#take-notes) |
| Paper Lantern Replies | Overlay the backing vocal on the lead melody and enter the pronunciation one note at a time. [Vocal editing](docs/manual/en.md#edit-a-vocal-line-against-another-part) |
| Blue Hour Waltz (Shared GM) | Follow the piano’s CC11 expression, then play from bar 9 to compare the drum part’s MIDI activity with the shared instrument’s audio output. [Recorded expression](docs/manual/en.md#edit-recorded-midi-expression) |
| Four Notes (Audio Pitch A/B) | Compare the original phrase with the edited note. Drag a note edge to adjust its duration in the audio piano roll. [Audio pitch editing](docs/manual/en.md#practice-pitch) |

The track and mixer displays offer Spectrum, VU and Spectrogram. The master has its own spectrum, loudness and stereo views. [Master analysis](docs/manual/en.md#master-analysis)

To try a new instrument or editing tool, start with SUPER KNOBBER GUITAR, Practice Drummer or Transpose. The Windows plug-in manager lets you add or remove individual VST3s. [Illustrated catalogue](docs/plugins/en.md) · [Plug-in installation](docs/manual/en.md#add-or-remove-windows-plug-ins-individually)

## In development

In the OSTFP 2.0 overview, **Check OSTFP readiness** shows whether the SDK can read the opened archive and retain its original bytes. Select local files for the declared external assets to reassess the package without downloading assets or changing the project. The report lists retained audio candidates and their saved playback regions. **Save stored WAV** copies an eligible saved render after the SDK verifies its binding and any supplied assets.

With the SDK Python runtime configured, OSTFP 2.0 files rejected for an invalid Manifest can also show the SDK's diagnostic location and affected resource.

For a readable OSTFP 2.0 with saved native plug-ins, **Check native plug-in restore** compares the renderer reported by the receiving host with the saved device and state. The result also shows the project's saved policy for an unavailable plug-in.

OSTFP 2.0 readiness can also show the authored tempo and meter changes in Source Ticks for verified production packages.

The development build uses OSTF SDK 1.1.29 for score and package exchange. Expression and Portable DSP can render supported saved graphs with a separate sidechain WAV. The package overview reports missing required and optional external assets without downloading them. It can verify an explicitly selected local file against the package’s declared SHA-256 using the native SDK. Package diagnostics run the SDK validator for OSTFP 1.4 or 2.0, and Lite export uses the SDK conversion result. The score overview can save a standalone Core 5.4 score with no declared resources as a separate Core 6.0 exchange score. The overview also supports a same-folder copy of a score with verified local relative resources, and can stage an offline phrase in three explicitly selected clips in an existing Core 6.0 score. Existing Core 6.0 scores can also receive a reviewed MusicXML opening tempo or finite repeat plan in a separate copy. OSTFP 2.0 supports the SDK’s bounded repeat copy with an explicit measure map, including a recording review for supported bound native PCM WAVE. The offline phrase copy also works in OSTFP 2.0 projects supported by the SDK’s score-edit contract. A standalone Core 6.0 score can preview a WAV analysis report and save reviewed notes into an existing empty melodic clip in a separate copy. [SDK coverage and compatibility boundaries](third_party/ostf-sdk/README.md)

**Asterism** combines the Lead and Pad banks in one 376-preset instrument. Drag an oscillator trace to morph its sound or follow the FM routing while playing. The instrument browser uses **AN Synth**, **WT Synth**, **FM Synth**, and **PM Synth Guitar / Organ / Piano**. [Asterism guide](docs/plugins/super-knobber-lead.en.md) · [Instrument models](docs/plugins/instruments.en.md#pm-synth-organ)

**Visual Reverb** opens the premium Visual effects series. Watch the tail across time and frequency, compare wet and input levels by band, or listen to two seconds of dry input for a space suggestion. **Core Reverb** and **Core Delay** are the standard spatial effects. [Visual Reverb guide](docs/plugins/super-knobber-reverb.en.md)

Received a project and its reference WAV separately? Studio can check the WAV against the fingerprint the author saved in the project. [Check a shared file](docs/manual/en.md#sdk-external-asset)

When two versions of a project carry a stored DSP render, Studio can compare the embedded WAV files and save the selected render for listening. [Compare stored renders](docs/manual/en.md#sdk-stored-render)

Open a prepared rehearsal, pick a participant and see which parts they play on each repeat. The band example gives the drummer a rest on the return. [Find your session part](docs/manual/en.md#sdk-session-parts)

Hear how an Expression lane shapes a phrase. In the example, the SDK proposes softening the opening note from 80 to 60. **Place interpreted clip...** puts the phrase on a track in your open song for playback and editing. [Try the Expression example](docs/manual/en.md#sdk-expression-dsp)

Choose **Place MIDI clip...** in a verified generation job to put one of its phrases on a track in the open song. You can keep editing, undo the placement, or try the phrase with another instrument. [Place a candidate clip](docs/manual/en.md#sdk-generation-job)

Open [Rest on repeat](examples/score-interchange/rest-on-repeat.ostf) and choose **Find Core notes → Performance ticks / repeat**. The first pass has melody and drums. The second pass uses a different melody take and leaves the drums silent. [Find the notes in each pass](docs/manual/en.md#sdk-visit-window)

Under **Settings → Generation providers**, compare a candidate with the project you saved after submission. Keep your input gain while accepting the generator’s feedback gain, or choose which value to keep when both edited the same gain or expression point. Save the verified result as a separate OSTFP. [Check an offer](docs/manual/en.md#sdk-providers) · [Try the offline comparison](docs/manual/en.md#sdk-generation-job)

Check whether a phrase fits a generation provider's time limit before sending it. The two-tempo example contains a 960-tick selection that lasts exactly 0.72 seconds. [Compare a score, visit or audio interval](docs/manual/en.md#sdk-duration)

Open [Two takes, one chorus](examples/score-interchange/two-takes-one-chorus.ostf) and choose **Find Core notes**. Search ticks 360 to 600 to see where the adopted melody overlaps the rhythm. You can also recover the original MusicXML or MIDI bytes retained inside an OSTFP 1.4 project. [Search a Core score](docs/manual/en.md#sdk-core-window) · [Recover an import](docs/manual/en.md#sdk-import-original)

Open [Across the bar](examples/score-interchange/across-the-bar.ostfl.json) and choose **Find Lite notes**. Search ticks 3600 to 4320 to see the C that rings into the selection and the two notes that start together in the next bar. [Search a Lite melody](docs/manual/en.md#sdk-lite)

To share a Core 5.4 score in Lite format, you can explicitly omit its subtitle, description or language tags. Studio shows which fields would be lost and saves the Lite score and the SDK’s conversion report together in a ZIP. [Share a Lite score](docs/manual/en.md#sdk-lite)

To set up an external instrument for a saved visit, open its MIDI setup in **Audio model and comps…**. Inspect the visit at tick 0, choose the score's MIDI bus and review its bank, program, controllers and pitch bend. Save the messages as a MIDI file or send them to a selected port in standalone Studio. [Visit setup guide](docs/manual/en.md#visit-midi-setup)

Open a Core 5.4 or 6.0 score and choose **Musical context** to inspect harmony, vocal assignments and ordered visits. In a package, **Audio model and comps…** shows diagnostics and which comp a visit will use. In OSTFP 1.4 and OSTFP 2.0, you can select or clear the default comp and save a separate project copy. These package operations use Python 3.11 or later. [Read the guide](docs/manual/en.md#saved-audio-comp)

For a packaged score, enter an optional **Audio region ID** in a frame query to
see the exact position in the source asset. This lookup uses the region's
native or fit timing. It does not indicate whether the region is audible.

In **Inspect saved range**, choose **Frame from score start** for an exact source
tick at the displayed sample rate. For a packaged finite plan, **Frame from plan
start** also identifies the visit. **Audio model and comps…** shows the OSTFP 2.0
SDK preflight results separately for reading, preservation, editing, preview,
offline rendering and real-time use. These checks do not enable playback or edits.

For an OSTFP 1.4 package that preserves an imported original, choose **Document to extract → Retained original** and save a separate copy. Studio checks the resource binding and SHA-256 before writing. It does not follow the source URI. **Check MIDI takes…** on a Core 5.4 score also checks references. **Audio model and comps…** reports the last validation stage reached for an OSTFP 1.4 package. These operations use Python 3.11+.

In **Clip and note timeline → Inspect range…**, choose the saved events and enter a start tick and an exclusive end tick. Core 5.4 and 6.0 show exact sample positions and map finite performance plans back to the score. Core 6.0 also offers notes, MIDI events, timed phonemes, track lyrics and repeated note occurrences where supported. Range queries use Python 3.11+. For a standalone score with resources, **Check local file…** compares a file you choose with the saved SHA-256. A missing hash leaves the match unconfirmed.

The development build uses OSTF SDK 1.1.29. In **Audio model and comps…**, choose a plan and Visit, then use the comp menu to select a different comp, silence or the saved selection for that Visit. On supported device-free OSTFP 2.0 projects, **Edit audio region…** moves a native WAV region in source ticks or changes its source frame range. Review the edit and choose **Save project copy**. The original project and WAV stay unchanged. The score checks also show exact BPM ratios and grouped meters.

To edit the whole song in the arrangement, open a compatible Core 5.4 or candidate 6 score and choose **Score copy format → Editable arrangement (Core 5.2)**. The copy keeps the tracks, lyrics, MIDI events and take groups together. To work on just one alternate take, select its clip in the SDK timeline. [Edit a score, extract a clip or check a take](docs/manual/en.md#editable-sdk-clip)
To edit the whole song in the arrangement, open a compatible Core 5.4 or 6.0 score and choose **Score copy format → Editable arrangement (Core 5.2)**. The copy keeps the tracks, lyrics, MIDI events and take groups together. To work on just one alternate take, select its clip in the SDK timeline. [Edit a score, extract a clip or check a take](docs/manual/en.md#editable-sdk-clip)

In the development build, open a self-contained OSTFP 1.4 project and choose what to share. **Full project** lists every member. **Musical snapshot** creates a separate project containing the score and its supported musical documents and assets, omitting generation and verification history. You can share that project directly or send an inventory so collaborators can request individual files. [Share a project or an individual file](docs/manual/en.md#sdk-file-exchange)

Choose **Create project from score…** to package a standalone Core 5.4 or 6.0 score in its matching project format. For an OSTFP 1.4 edit proposal, a collaborator can verify the original and edited projects and send back a decision. Open their reply and choose **Match original proposal…** to see which edit it covers. [Create a project](docs/manual/en.md#sdk-file-exchange) · [Exchange an edit proposal and reply](docs/manual/en.md#sdk-edit-proposal)

Open **Expression and Portable DSP** in a project overview to read an authored expression curve at a score position or render a WAV through a saved gain and delay graph. The guide includes a curve with known values and a stereo delay you can try. [Expression and DSP examples](docs/manual/en.md#sdk-expression-dsp)

Preview the velocity an Expression curve suggests for a particular note. For a project with a Reproducibility report, compare its packaged resources and save the measured result alongside the author's observations. [Preview a velocity](docs/manual/en.md#sdk-expression-dsp) · [Compare resources](docs/manual/en.md#sdk-resource-comparison)

Check an audio comparison against the original WAV samples. In the two-frame example, the peak error meets its tolerance and the RMS error exceeds its own. Studio can also verify the source files behind a received PCM audit. [Try the WAV comparison](docs/manual/en.md#sdk-pcm-evidence)

In the project overview, the score and project copy commands can now save a revised title and subtitle together for Core 5.4 and 6.0 scores.

OSTFP 2.0 projects can keep restore points and recover the exact earlier project. OSTFP 1.4 and 2.0 projects can show mixer automation, signal routes and earlier MIDI events at a chosen performance tick. [Project history and playback inspection](docs/manual/en.md#sdk-project-history)

In the project overview, extract a companion such as a Production session or Portable DSP document in its original form. The audio report lists effects in channel order, including their saved bypass state. [Saved device chains and companion documents](docs/manual/en.md#saved-audio-comp)

Open an OSTF Lite song in the score overview, or check whether a saved Core 5.4 score or OSTFP 1.4 project can be shared as Lite. The review identifies material the smaller format cannot carry before you save. [Share a Lite score](docs/manual/en.md#sdk-lite)

## Feedback

[![Share feedback](docs/images/navigation/feedback-en.svg)](https://github.com/yoh-nak/OSTF-Studio/issues/new?template=feedback.yml) [![Report a bug](docs/images/navigation/bug-en.svg)](https://github.com/yoh-nak/OSTF-Studio/issues/new?template=bug.yml)

Posts are public. English and Japanese are welcome. [Read existing feedback](https://github.com/yoh-nak/OSTF-Studio/issues)

## OSTF 5.2 studio preview

In Public Alpha 3, **File → Open** also opens an overview for OSTF 5.4.0 and the OSTF 6.0.0 candidate, as standalone scores or their matching OSTFP packages. You can check the title, first tempo and meter, and each listed track’s clip and note counts while keeping your current song open. **Clip and note timeline** lets you inspect each event against the score clock and compare its sample-frame positions at a selected rate. For a package, choose **Extract score…** to save the verified original score as a standalone .ostf file. When a package declares an embedded WAV, select the source and choose **Extract WAV…** to save its original audio. In **Clip and note timeline**, select a note and set its velocity. **Save score copy…** exports a separate score. **Save project copy…** keeps the package and its supported companions and assets together. Choose a source take or comp output to edit its velocities. You can also review a Note Split or Scale Editor proposal and save it with the copy. These edits use the bundled official SDK with Python 3.11 or later. [SDK coverage and file versions](third_party/ostf-sdk/README.md)

To adjust dynamics in a 5.4 or candidate 6.0 copy, choose a section or chord in the timeline’s velocity menu and apply a signed offset. You can raise a whole chorus and then soften one chord within it. The note count follows the selected track, clip and take.

To fill gaps in an editable song’s harmony, right-click a bar on the global scale lane and choose **Suggest scales for this bar…**. Studio asks the built-in Scale Editor for chord-based suggestions using the official SDK editing contract. Review the placements and apply them together. One Undo restores the previous scales.

In Public Alpha 3, Note Split can apply its previewed strokes to the current take through the official SDK proposal validator. A single Undo restores the original passage. [Note Split guide](docs/plugins/workstations.en.md#ostf-note-split)

Right-click a scanned VST3 in the plug-in browser to request scales for a bar or request velocities and note splits for selected piano-roll notes. Studio uses the SDK’s shared proposal interface and shows the result for review. Scale Editor, Velocity Shaper, Velocity Range and Note Split also accept these requests from an independent host. [Using an SDK tool](docs/manual/en.md#sdk-tools)

In Public Alpha 2, choose **File → Export Synthesizer V (.svp)** and select the lead melody, chorus, or both. The combined file opens as one song with separate vocal tracks. Notes retain their pitches, timing and lyrics, including the saved arrangement take. Select the singers and adjust their expression in Synthesizer V.

The transport retains the last key at the end of the score. Click its coloured Camelot number to see the 24 major and minor keys with the current key highlighted. Switch **Bypass** on in an FX chain, the instrument destination menu, or a rack to audition the mix with an individual device inactive. Save the session as an OSTFP to recall the assignments and switch settings.

### Run Studio inside another DAW

Windows Setup initially selects the standalone Studio application and every bundled VST3. To install only the workstation plug-in and the devices used by **Paper Lantern Replies**, choose **Studio VST3 for another DAW**. After installation, rescan VST3s in your DAW, load **OSTF Studio** as an instrument, then choose **File → Demo songs → Paper Lantern Replies** in the plug-in and press Play in the DAW.

Load **OSTF Studio** on a stereo instrument track and open an `.ostf` or `.ostfp` in its editor. The arrangement, live session, piano roll and mixer use the same project as the standalone application. **Follow DAW transport** starts and stops the song with the host and follows its timeline position in seconds. The OSTF tempo map controls the song's tempo. Turn follow off to audition Studio independently.

Saving the host project stores the Studio session, packaged audio and instrument/effect settings. The host receives the stereo mix and supplies MIDI input. Use real-time playback for this preview. The workstation VST3 is available in builds after Public Alpha 1.

Scale Editor pairs short labels with action icons. Hover over a toolbar button or use Tab to read its description, including which score or file it changes. Press Escape to dismiss the hint.

In Public Alpha 2, choose **Play section** or **Play song** in Scale Editor to hear the scales already assigned to the selected lane. The audition instrument plays ascending eighth notes at the song's tempo, including tempo changes. Unassigned spans are rests. **Stop** ends the audition independently of Studio playback.

Bundled VST3 editors read Studio’s saved colour theme when their windows open. Their controls use the same console knobs and faders as Studio. Choose **Colour theme** in Studio, then reopen an editor to use the new finish. In Scale Editor’s instrument search, use the arrow keys to select a result, **Enter** to load it, or **Shift+Enter** to load it and hear C4 while keeping the list open.

Scale Editor shows **Display language** as three labelled choices in the header. The **Song style** field and its menu use the Studio theme’s text and selection colours. Both controls support Windows contrast themes.

Formant Singer recognises the small ッ before a matching English final stop in readings such as **Look / ルック**, **Let / レット** and **not / ノット**. It sustains the written vowel, including the オ in ノット, and reserves time for one consonant release. When the English word “hands” has the reading ハンズ, the voice sings the nasal and final /z/ without an extra pitched ウ. A separately written ド retains its stop. Literal Japanese readings keep their written sounds.

When a single lyric spans several pitches, Formant Singer sings the initial consonant once and releases the word on the last note. Its OSTF reader follows tempo changes inside a note when timing the consonants and vowels.

The development Singer editor shows the current lyric and phone, received expression, and recent articulations during Studio or OSTF score playback. [Singer editor](docs/plugins/workstations.en.md#ostf-formant-singer)

Hear two Japanese phrases before and after the pronunciation changes, then listen to an inhale placed between phrases in the same score. The comparison includes editable scores and a separate blind listening protocol. Listener parity with Synthesizer V is pending. [Japanese singing examples](tests/fixtures/singer-listening/README.md)

On the development branch, listen for the Japanese **s** in そ or **sh** in し after a rest. Formant Singer can begin the consonant in the rest so the vowel lands on the beat. A score can also place that consonant on the beat and set the exact tick where the vowel begins. The two examples include both timings. [Compare the dry takes and open their scores](tests/fixtures/singer-listening/README.md#休符後のそとし)

A long note can hold a steady vowel and introduce vibrato halfway through. The singer follows the targeted vibrato interval on its clip's timeline. [Hear two examples with late vibrato](tests/fixtures/singer-listening/README.md#ロングトーンの後半にビブラートを入れる)

The same note can carry an accent, a scoop into pitch, vibrato and a falling release. Changing the order of these four techniques in the score gives the same performance. [Compare the dry Japanese recordings](tests/fixtures/singer-listening/README.md#一音に複数の表現を重ねる)

On a held note you can place the accent halfway through the vowel or finish the fall before the note ends. [Hear the timed accents on two songs](tests/fixtures/singer-listening/README.md#伸ばした母音の途中でアクセントを付ける)

An accent can also bring out the written consonant in Japanese *so* or *shi*. [Hear the sibilant enter before the sustained vowel](tests/fixtures/singer-listening/README.md#そしの子音を強める)

In the Singer's score player, a release follows a host tempo change during a sustained note. [Hear the end of the phrase at two tempos](tests/fixtures/singer-listening/README.md#音符の途中でテンポが変わる語尾)

Starting playback inside that note also restores a written accent at its elapsed position when the host follows the score tempo. [Hear the two mid-note starts](tests/fixtures/singer-listening/README.md#テンポ変更後の母音から再生する)

Scale Editor follows the project open in Studio. Choose **Harmony** or a pitched track, select a chord, and use **Set scale** to write the assignment back to that project. Choose the audition instrument in the header. [Assign and audition scales](docs/manual/en.md#scale-assignment)

Formant Singer matches complete multisyllable English words against their written katakana, within one note or across syllable-aligned notes. In the Paper Lantern Replies chorus this lets the short ending of **little** keep the time and pitch of its own note.

In Formant Singer, the lyric **street** with the reading **ストリート** sustains the written vowel and fits the surrounding consonants within the same note. This applies to one-syllable dictionary words whose pronunciation matches the supplied katakana. With **ストリート** entered in katakana alone, the singer keeps every syllable and gives **リー** more time on short notes. In Scale Editor, **Load and audition** plays C4 and keeps the instrument list open. Use **Load** after comparing instruments to close the list.

Click an interval in the **Scale** lane to edit its tonic and scale in the lower pane. Click the **Chord** lane to edit a chord’s root, quality and optional bass. Drag a shared edge to adjust the boundary. [Edit a chord or scale](docs/manual/en.md#timeline-edit)

Scale Editor keeps the current instrument and its preset when you audition it again. If an instrument fails to load, the picker stays open with the search and manufacturer filter intact. In Formant Singer, a short recorded vowel or sustained nasal now advances through its recorded timbre at up to the original speed. Long notes still use the full sustain. Incoming MIDI Expression (CC11) changes use a 4 ms ramp while a voice is sounding.

In Arrangement or Live Session, **Add take** can start a take group from several non-overlapping MIDI clips inside the selected section. Take 1 keeps the original notes, clip positions and intervening silence. The new take starts empty. Selecting a take for audition leaves the adopted comp in place until you adopt the alternative.

Select an audio clip to see its waveform and pitch lanes together. Double-click the waveform to add a warp marker, then drag it horizontally. Drag a note vertically to transpose its source interval in semitones. Arrow keys fine-tune the selected marker or note. New warps preserve pitch. Old rate-based warps keep their saved behavior. **Link aligned stems** shares warp edits with matching clips on other tracks and keeps their pitch edits independent. The editor reads pinned 5.2 note observations when present and estimates stable pitches in other WAVs in the background. Gray overlapping observations are available for inspection. Single-interval retuning processes all sound in that interval. Written percussion uses the supplied staff positions, and TAB preserves fingerings in the score, PDF and MusicXML.

Scale Editor includes explicit 5.2 vocal lanes when evaluating scale candidates and note fit, even when several voices share an instrument track. It counts the enabled comp output once. Formant Singer joins adjacent MIDI notes consistently when a host delivers note-on before note-off at the same sample and smooths velocity changes across connected syllables. A held voiced syllable can decay for up to 44 ms at note-off.

In **Scale Editor → Instruments**, select a manufacturer or search by name, select an instrument, then choose **Load and audition** to hear C4 through its audio outputs. The **Preview MIDI out** routing for comparison phrases stays available. **OSTF Formant Singer** now carries pitch into a connected sung nasal. With the Mei bank, a connected Japanese ん enters the voiced nasal directly.

New songs use OSTF 5.2. Studio opens 5.2 scores and Manifest 1.2 projects and preserves 5.1 MIDI takes and comp selections at their source version. In the arrangement, **Melody / Lyrics Tracks** groups the melody and vocal lanes at their original position. Declared lyrics, vocal and chorus names appear in the heading. A shared Core track sounds once. The plug-in browser and Scale Editor's instrument picker now have a manufacturer filter that combines with text search.

The score view, print path and MusicXML exporter read written parts from the 5.2 Notation profile. They support written pitches, separate voices and staves, ties and grace notes. MusicXML retains common enharmonic spellings and the initial transposition. Complex engraving and microtonal pitch export are incomplete.

The audio preview plays materialized Production regions, including selected comp regions with fades. Studio saves regional warp markers and pitch offsets in its Production host extension in OSTFP. Imported acoustic objects, render plans and source assets retain their identities. Other readers need support for the Studio extension to reproduce those edits. Authoring portable Audio Model edit plans, polyphonic note isolation and ARA hosting remain open. [Official specification and examples](https://github.com/yoh-nak/Open-Song-Timeline-Format-5.2)

## OSTF 5.1 studio preview

In **OSTF Scale Editor**, turn on **MIDI thru** to send played notes to another instrument through the host's MIDI routing. The receiving instrument gets the original channel, velocity and timing. **Preview MIDI out** separately routes the scale audition. On the shared output, a held keyboard note takes priority over an audition of the same pitch and channel. MIDI thru starts on for a new instance. Projects saved before this option was added start with it off.

**OSTF Formant Singer** places the release of a scored English /p/, /t/ or /k/ immediately before its vowel when using the Mei voice. This closes an audible gap in short syllables such as /ta/.

Scale Editor starts in the operating system’s display language. Choose **System**, **English** or **日本語** in its header. System selects Japanese for Japanese locales and English for other locales. The preference is stored on this computer.

Formant Singer now carries the pitch between short recorded vowels across brief MIDI gate gaps and trims the lead-in when a short sung consonant follows another note. The regression phrase uses four 72 ms notes with 8 ms gaps and a final rest.

For another DAW, load the OSTF Studio instrument and open Scale Editor inside that workstation. Save the project in Studio or in the host DAW. [Workstation setup](docs/manual/en.md#studio-vst3)

**OSTF Formant Singer** connects adjoining recorded vowels with a short pitch transition. In Public Alpha 3, **Vocal expression depth** scales the written vibrato, scoop, fall and attack accent. At 100% the instrument plays the written strength. At 40% the inflection is gentler. The host can automate the control and recall it with the instrument.

The eight gallery projects use Core 5.1.0 and include a shared-GM alternative. Open an OSTFP from File → Demo songs for its instrument patches, routing and insert settings. In the arrangement or live cell take menu, choose an authored comp to change the materialized performance. In Live Session, **Audition take** previews another comp independently. Queue the section to keep that combination, then choose **Adopt combination** to apply it to the arrangement. [Demo guide](examples/demo-songs/README.md)

Drag the Scale Editor window border to resize its workspace. The left pane shows each chord and its assigned scale. Choose a section in the header to hear how its scales change, or play the whole score.

Choose **OSTF Instrument Rack** as the track sound, then **+ Instrument layer** for each VST3 that should play the incoming notes. Choose **OSTF Effect Rack** in an FX insert to process the incoming sound in parallel. In either rack, select a layer to set its level or add serial effects with **+ Insert effect**. **Open plug-in** edits the selected device. Saving the project stores the layers and nested plug-in settings.

In the development build, arm a MIDI track with **R**, play, then choose **Capture MIDI** in the mixer toolbar or the armed track’s input menu. The toolbar button becomes available when that track has captured notes. Stopped performances start at the edit cursor. During playback notes use the arrangement position. The IN selector is shared by the mixer and track header. Drop an instrument or effect from the browser onto the channel strip. The output selectors on Master and Cue offer physical channels and device settings.

The transport and current vocal lyrics use black inset displays. Select a track to open the left inspector. The **Mixer**, **FX** and **Tools** sections share one scrolling column. Drag a rack handle to change processing order, or focus it and use the arrow keys. When adding an effect or tool, combine manufacturer and category filters with space-separated search words. Double-click a result or press Enter to add it. The top row mirrors mute, solo, record arm and Cue. **Ø** inverts both audio channels after track effects, before Cue, sends and the main mix. Use the clip display buttons to select a parameter or show all. Pan and sends use horizontal sliders in the inspector. For MIDI tracks, use **Choose instrument** or open **Plug-in Browser** from the instrument section and double-click an instrument for the selected track. Click **Edit** to open the assigned instrument, including the owner of a shared part. **MIDI** opens routing and channel settings. The track row displays the peak Note On velocity (1–127) between updates. External MIDI output replaces the audio analyzer with a full-width velocity meter. To analyze a hardware synth, monitor its audio return on an audio track. The inspector follows track selection. Use **View → Track inspector** to toggle it. It starts hidden below a window width of 920 px. Use the space below the track name to compare levels, spectra or spectrograms across tracks. Increase the row height if the analyzer is too small.

Select a master, bus or return row to adjust mute, volume and the FX rack in the inspector. The row keeps the audio analyzer, mute and volume. Output, degree and harmonic function selections explain why the lower pane has no notes to edit. For takes, select a clip to target its section or follow the playhead with the parent track selected. Check the bar range before pressing **Adopt take**. Each section keeps its own choice. The sounding take shows the parent output during playback or audition. Each MIDI take shows its own note velocities at the playhead, including unselected alternatives. Take notes follow the selected group and comp.

Key changes show how many pitch classes the two major or natural minor scales share. Green means 6–7, amber 5 and coral 2–4. The indicator estimates harmonic distance.

In selection mode, double-click the current value on the left to edit a section, chord, key, scale, time signature or BPM. Degree and harmonic function are read-only. Enter or leaving the field accepts a valid edit. Escape cancels it. Examples include `Dm7`, `G/B`, `Am`, `D Dorian`, `7/8` and `128.5`. A scale name alone uses the current tonic. With no existing scale, the edit fills the available gap in the current bar. Double-click written lyrics to change a phrase or pronunciation to change the sung note. Choose a target if the cell contains several entries.

The green **Global Musical Timeline** heading groups the song lanes. Each header shows the value at the playhead. Click a header to open that lane’s OSTF tool rack. Drag a compatible global tool onto a lane to add it there. Select a musical track to return to its inspector. Click a global clip for its value, time range, locate action and available edits. Drag the bottom edge of a global, lyric or take lane to resize it independently. Double-click the divider to fold or restore it. Degree clips combine the degree, chord, progression and a position indicator. Taller clips reveal more detail. Lyric and take clips show the tools of their parent track, so changes apply to that track. Existing project notes are preserved when saving.

Select an authored global lane and use **Choose instrument** or **Plug-in Browser** to set its audition sound. Open a compatible tool such as Scale Editor and audition notes. The lane sends the instrument through its own FX rack to Master. Clear the instrument to use the tool's own audio. These audition instruments and effects last only while the project is open. Adjust **Volume** below the instrument browser to change that lane's post-FX audition level. The left end mutes the lane and double-click resets it to 0 dB. Normal transport playback excludes this path. Degree and harmonic function are derived views with no instrument, FX or tool rack.

Open the notebook beside the inspector title for the selected track, output, global lane, lyric lane or take. A filled icon indicates a note. The preview follows the last inspector module and scrolls with the other controls. Click **Project memo** beside **Details** in the song settings strip or **View → Project notes** to edit the project notebook. Clip notebooks sit at the visible left edge of each supported clip, before its name. Fit badges stay on the right. The clip memo toolbar button only shows or hides memo buttons on clips. Save as OSTFP to keep these notes with the project. Standalone OSTF exports omit Studio notes.

Audio track headers show a stereo **IN** peak meter for the selected recording input. It follows input gain even before recording. Click the meter to link a WAV file. The lower analyzer continues to follow the recording or mixing display mode.

Double-click the inspector track name to rename it. Press Enter or move focus away to confirm. Escape cancels. The track and inspector Ø switches share one polarity setting. The inspector shows three send rows, expands to four, then scrolls sends 5–8 independently of pan and volume.

Development builds prefer their own StudioEffects configuration. Asterism combines Lead and Pad. PM Synth Piano, Organ and Guitar, AN Synth, WT Synth, Core Delay, Core Reverb and Visual Reverb use their updated names. Visual Mic, Pickup, Noise Gate, Noise Cancel and Rider are available as separate effects.

**Paper Lantern Replies** displays its English lyrics in English and uses note-aligned katakana for the singer. Japanese verse text retains its original spelling.

In Scale Editor, choose the audition instrument in the header, search by name or manufacturer and play a test note. Use the reference tone to check the host audio path.

The project in Studio holds the global and track scale assignments. Reopening the song restores those assignments in the editor.

Drag across the song scale map to select a chord range. **Include matching progressions** highlights its occurrences with the same chord sequence and timing. Assign applies the selected scale to the highlighted chords in a single edit. **Undo apply** restores the previous assignments.

The lead sheet and part score offer an A4 print preview with page navigation, adjustable margins and explicit page breaks. Enter the one-based bar numbers which should start a new page. PDF export shares the preview renderer. The master strip displays a stereo waveform below its phase scope and has its mute directly below its fader.

**Unmask** accepts an auxiliary VST3 audio input. In Studio, insert it on the signal to attenuate, open its FX chain, and choose the detector track under **Key**. This uses that track's pre-insert signal independently of its fader and mute. External hosts route audio to its Sidechain bus.

Japanese long-vowel marks within one unit extend the vowel recording. With English dictionary input, the Japanese bank uses a closed sound and a short release for B, D and G. Connected recorded vowels align their glottal pulses as the voice changes syllable.

The mixer pins the master on the far right. Independent white markers hold left and right peaks for 1.5 seconds. The headphone switch lights when Cue is active in the track header and mixer. Select a source track and use **Mixer** in the inspector for pan, output and one numbered send per configured return. The mixer shows each destination name and its editable send percentage. Buses and returns each support one to eight strips. Its two VU needles show the post-fader left and right signals, with a phase scope underneath. Source strips show one needle for mono and two for stereo. Bus, return and Cue meters follow their own signals. The master shows loudness, true peak, spectrum and phase alongside its stereo VUs. Click Instrument to open the instrument editor. Click FX to reopen the selected insert, or use its arrow to select another insert. A steady sine at −18 dBFS reads 0 VU.

During playback and seeking, each vocal part shows the current chord’s written lyric beside its lyric lanes. The pronunciation lane follows individual notes.

In the drum step sequencer, open **Loop range**, enter the first bar and length, then enable **Loop**. Page through the step grid while that range repeats, or choose **Use visible step range** to follow the grid again. The transport shows a coloured Camelot number beside a major or minor key. The built-in singer crossfades neighbouring syllables and times English vowel changes and consonants to the sung note.

Enable **Chord fit** or **Scale fit** in View to see a colour-coded percentage on each corresponding global timeline region. The denominator is the total pitched note duration sounding within that region across tracks. A targeted scale counts the notes to which it applies. Hover over short regions for a numeric reading.

The VST3 browser lists a scanned component class once across installation paths and prefers a bundled copy in a portable build. The fixed-phrase OSTF Arranger preview has been retired.

Editing note pitch or timing opens chord review for the affected intervals. Candidate percentages show how much of the selected track's sounding note duration fits each chord. The lane closes after the last decision. The toolbar and Edit menu provide Undo, Redo and Edit history for score and clip edits. Settings → Performance controls history entries, history memory and mixer-meter refresh rate. The right side of the menu bar shows status messages and system-wide CPU and RAM usage. Hover over them for physical memory in use and total capacity.

In **Paper Lantern Replies**, bar 5 pairs the lead-sheet text 雨の音が with Am9. The lead singer articulates the kana on the melody notes. The backing track opens at 100 px. Its first written “Ah” fills the Dm9 chord in bar 18, and its pronunciation starts on the offbeat of beat two. Written lyric cells follow the chord boundaries, including chords without words. Use **First lyric** on either part to locate its entrance and **Overlay vocal parts** to view both melodies. Choose Mei or KAL16 in the singer editor. The selected voice sings both Japanese and English using its own recordings. English pronunciations come from the local dictionary. A note can specify a kana pronunciation while preserving the written English lyric.

Instrument and FX editors stay visible above the Studio arrangement while you work. Click **Edit** in an FX chain to open its controls directly. Click the arrangement to give it keyboard focus while keeping the editor in view.

The mixing collection adds 8-band, dynamic, graphic and parametric EQ, multimode and high/low-pass filters, gate, delay, de-esser, three compressor configurations and dedicated electric-guitar, acoustic-guitar and bass rigs. Each is a separate VST3.

Open **File → Demo songs → Paper Lantern Replies**, select **Lead Vocal**, click **First lyric**, then press **Play**. The lead enters at bar 5. The lead and backing singers receive their own notes, syllables and expression from Studio. The arrangement shows the lead's written lyrics and pronunciation. Select a vocal track to see its readings above the notes and its note-level pitch contours. Click a lyric cell or double-click a note to edit words, pronunciation, scoop or vibrato. The parameter lane also edits the depth of each technique.

**OSTF Formant Singer** analyzes the recorded vowel spectrum at load time. The note supplies the fundamental frequency and the sample supplies the evolving resonance envelope. Connected voiced syllables blend on the same pitch clock. The factory Japanese syllables come from offline HTS Voice Mei speech synthesis. English words sung with Mei use the isolated attack of a recorded mora for unvoiced consonants such as the final S in “lights”. Japanese syllables retain their full consonant and vowel. Choose **Load voice folder...** to use your own kana-named WAVs or a Japanese UTAU single-pitch CV folder with `oto.ini`. The editor displays the singer name and portrait if supplied in `character.txt`. Select **Mei** or **KAL16** to return to a built-in singer. In other VST3 hosts, open an `.ostf` in the instrument and choose a part to follow the host transport.

The first demo, **Neon Platforms**, plays eight tracks through two GM Sound Modules. At bar 17, open **GM #1** from Electric Guitar Hook and **GM #3** from Bass to compare their channel meters during the chorus. The number after # identifies the track hosting that instrument. Each part opens its own group's editor. **Sharing ▾** lets you disconnect the current part, or choose one or all parts from the host. Disconnecting preserves the tracks and clips.

Blue Hour Waltz (Shared GM) demonstrates seven tracks playing one module. Select Chords to see the voicing on the piano roll in the lower editor. Each vocal part shows its display lyrics, pronunciation and melody in that order. The pronunciation header follows sung note boundaries, including rests inside one written line. Drag the dotted handle beside a backing vocal's name to move all three rows together. Arrangement tracks can also be reordered within their group. The track header menu offers one-step moves. Closing the mixer restores the track editor if it was open beforehand.

After editing pitched notes, review the chords directly above the piano keys at their timeline positions. Candidates use notes from all pitched score tracks, weighted by how long each note overlaps the interval. For example, the bass and piano can establish a chord under a single sustained melody note. Disabled clips and notes, drum triggers, and the voicing generated from the existing chord are excluded. Click a narrow interval for its choices or use the interval list. Resolve the affected intervals before opening another track. Inside each pitched clip, the upper-right corner of each chord interval shows its duration-weighted chord and scale fit. Hover over an interval for both named percentages at compact zoom levels. Both are enabled by default and have independent toolbar and View menu switches.

**English** · [日本語](README.ja.md)

**Media library** opens a folder of audio, MIDI and OSTF material. Drag a MIDI file into the arrangement to convert the selected part to editable OSTF notes and MIDI events. Drag an OSTF or OSTFP file to place a part, or use File → Open to restore its complete session.

A shared instrument belongs to its host track. Use the instrument menu to connect an existing MIDI track, add a new part on a free channel, or disconnect one or all parts. Track numbers distinguish two instances of the same plug-in. Disconnecting keeps the tracks and their clips. **Review unused MIDI parts** lists empty, unassigned parts with their generated names for optional removal. The GM editor meters all 16 parts. Selecting a preset in the editor offers to write the MIDI program to the destination track at the song start or edit cursor.

When several tracks share one instrument, open the GM Sound Module to see its sounding parts in **Playing Ch**. Click a channel number or open **Part Detail** to edit its bank and tuning. Open a child track's instrument menu and choose **Stop sharing this instrument**, or select the child from **Stop sharing with track** on the owner.

The **Audio files** toolbar button sits beside **Plug-ins**. Drop a sample onto the arrangement at the desired time. Drag the body of the resulting audio clip to move it or drag an edge to trim it. A track can hold several audio clips. On MIDI and audio tracks, drag the clip body to move it or right-click for **Split clip here**, **Join with next clip**, **Copy clip**, **Paste clip here**, and **Duplicate clip**. Click an empty time position to set the paste destination. With the arrangement focused, use Ctrl (Cmd on macOS) with C, V, D, E, or J for copy, paste, duplicate, split at the playhead, or join. Undo and redo use Ctrl/Cmd+Z and Ctrl/Cmd+Shift+Z. Clips can move to a matching track type. A placement that would overlap a clip is declined.

Insert **Stem Separator** on an audio track. Drop a file into the editor or use **Capture track**, play the passage, and select **Finish capture**. Drag the estimated Drums, Bass, Other and Vocals WAV files to audio tracks. Detected notes and chords are also available as standard MIDI files. Dropping the chord MIDI onto Studio's chord lane places the timed chord symbols. The local separator uses spectral and transient estimates, so stems can contain bleed. Results are stored under the user's Music folder in `OSTF Studio/Stems`.

In the upcoming release, mixer strips have metal-capped level faders and separate pan and send knobs with editable values. **Settings → Colour theme** offers seven finishes, including Forest Console, Midnight Indigo and Copper Console. The bundled GM Sound Module and nine stock effects use hardware-style controls. Each effect has its own rack panel and retains its existing automation parameters.

Use **File** for OSTF and OSTFP. Use **Convert** for import, export and printing. **Edit** contains song information, transposition and tempo. **View → Project notes** opens a separate window. The former Mode menu is retired. The [ChatGPT prompt examples](https://github.com/yoh-nak/OSTF-Studio/blob/main/docs/manual/chatgpt-prompts.en.md) are available on GitHub. The ChatGPT connection button sits at the right of the top toolbar, alongside the model selector and refresh button when signed in. Open **Settings → Mackie Control** to connect a control surface. Drag an analysed part onto a compatible track or into the arrangement to create one. Its notes extend the song as needed. Melody track bodies open at 100 px.

In Public Alpha 2, open Splice and Melodyne through the VST3 browser. To follow transport in another DAW, load the Studio VST3 and turn on **Follow DAW transport**. Match the starting downbeat, tempo and meter maps to align bar numbers.

OSTF Studio is intended to become an AI-native DAW with OSTF 5.0 as canonical musical score, OSTFP as the project format, a powerful global musical timeline, VST3/AU hosting, optional audio assets, AI arrangement, and future distributed sessions.

## Sharing a multitimbral instrument

Load one instrument on a MIDI track. Open its instrument button and choose **Add MIDI track sharing this instrument**. Studio creates an empty part on the next unused channel. Existing tracks can choose **Instrument destination and channel** and see which tracks already use each channel. Use **Initial MIDI patch** or the program-change lane to change the part's sound. Audio returns in stereo on the instrument's track. **File → Demo songs → Blue Hour Waltz (Shared GM)** plays seven parts with one GM Sound Module.

## Mackie Control

Set the device to Mackie Control mode in the standalone app and open **Settings → Mackie Control / XT**. Assign separate MIDI input and feedback output ports to the main surface and one XT. Together they show 16 consecutive tracks, with the XT to the right. Each strip controls volume, pan, record arm, solo, mute and selection. The main unit provides transport, and the settings window also offers previous and next bank buttons. [Mackie owner’s manual](https://mackie.com/img/file_resources/MCU_Pro-XT_Pro_OM.pdf#page=8)

Arm a MIDI track to play its assigned instrument while stopped and see its post-fader audio level. The track instrument menu's **MIDI OUT** destination sends live and sequenced MIDI to a hardware port. A separate audio input can receive the hardware's sound. Port selections are local to this computer.

Audio loops show a seam at each repeat. Editing a warp marker in one repetition updates the same point in every repetition. Extending a one-shot clip adds silence outside its source. To loop a MIDI phrase, right-click its clip to split at the pointer or cursor, enable **Loop clip**, then drag the right edge or choose **Add one repeat**. Studio writes repeated notes and MIDI events into the score and stores the period in a Studio extension.

## Recording in the lower editor

For a pitched or drum track, open its mixer and use **IN** to choose the MIDI input port and channel. Play a note to read its velocity on **VEL**. The audio output meter shows the level produced by the instrument. Press **R** on the destination track and then the transport record button. Only one track is armed at a time. The lower editor’s **Record** button also arms its track. Audio tracks display their waveform.

Open a pitched, drum or audio track. Click the editor ruler to park the cursor. Shift-drag on the piano or waveform ruler to select a cycle, or enable **Loop range** and drag. The step view uses its existing bar-range control. **Record** starts at the cursor. **Stop recording** finalizes the clip and closes the editor. Click the metronome face to toggle the click. Use its arrow to set the recording count-in to Off or 1–8 bars. The song-end button beside fast-forward locates the end of the project. MIDI passes overdub into one clip. Audio uses the first one or two enabled input channels and records a single WAV. On each pass, newly captured audio replaces that part of the current take. Replacing an existing clip requires confirmation. The per-clip WAV size limit is 16 MiB.

In slot steps the first pad appears at the bottom. Select a pad, assign its output note, and use **MIDI Learn** to bind the next incoming note to it. Enable the controller in Audio / MIDI Settings. A strike lights the pad and its row while stopped. **Move up/down** changes the kit order. The mapping stays on this computer. New views show up to ten bars, with 100-pixel arrangement lanes and compact global and output lanes.

## Import analysis

Use **Convert → Import and transcription** to analyse audio, MIDI or a PDF score. Review the musical parts in the result window, drag an individual part into the arrangement, or open the complete score in the current window. Long recordings can extend past bar 256. Audio analysis uses a provisional 120 BPM, 4/4 grid. The import limits of 60,000 notes and 15 source tracks still apply.

**Local analysis** runs offline. Local PDF recognition uses an installed copy of Audiveris. Use **Convert → Import and transcription** for partwise MusicXML (.musicxml, .xml or compressed .mxl), then open the result and choose **Save as OSTF**. The Convert menu also exports a multi-part MusicXML score or a ChordPro chord and lyric sheet. Compare the [eight-bar test PDF](examples/score-interchange/lantern-walk.pdf) with its [MusicXML source](examples/score-interchange/lantern-walk.musicxml). For **AI analysis**, use **Connect ChatGPT** in the global track header or **Settings → AI connections**. Studio uses the official Codex CLI and its ChatGPT browser sign-in. The first connection opens a dedicated Studio sign-in. If the browser does not appear, click **Open sign-in page**. The analysis selector lists connected providers. Audio sends pitch, timing and timbre measurements, MIDI sends musical summaries, and PDF sends rendered score pages. Model estimates can be corrected after import. Disconnecting affects Studio's connection only. [ChatGPT sign-in](https://developers.openai.com/codex/auth) · [Audiveris CLI](https://audiveris.github.io/audiveris/_pages/guides/advanced/cli/)

## Audio clip editing

Select an audio track to open its waveform below the arrangement. Enable **Loop** and drag the clip’s amber right edge to repeat it. **Warp (re-pitch)** fits one cycle to the chosen number of quarter notes. Double-click the waveform to add or remove a marker and drag it to move that point in time. Pitch follows the change in speed in re-pitch mode.

The lower audio editor supports warp markers and semitone edits for detected notes. [Audio editing and export](docs/manual/en.md)

## Universal Tuner

Insert **Universal Tuner** on a microphone or instrument track to see the note, frequency and cent offset. Its twelve instrument profiles and segmented display come from the original Max for Live device. Mute the output for silent tuning on stage. [Universal Tuner controls and screenshot](docs/plugins/analysis.en.md#universal-tuner)

## Wave Analyzer

Insert **Wave Analyzer** on a track or master bus. It shows left and right waveforms, a 4096-sample spectrum, sample peak and RMS, stereo correlation, momentary/short-term/integrated LUFS and maximum 4× interpolated true peak. Hover over the spectrum for frequency and level. Freeze holds the display while measurement continues. Reset meters starts a fresh measurement on the next audio block. The plug-in runs locally and passes its input to the output with zero added latency.

## ☕ Support development on Buy Me a Coffee

OSTF Studio is in active development. If a demo makes you want to write a song with it, buying me a coffee helps me keep refining the GM instruments and testing playback on Windows and macOS.

**[Buy me a coffee](https://buymeacoffee.com/yohsukenak)**

## Opening older scores in alpha 3

Use **File → Open** to open a standalone OSTF 3.5.0, 4.0.0, 4.1.0, 4.2.0, 4.3.0 or 5.0.0 score directly. Opening an older song leaves the source file intact. **Save as OSTF** and **Save as OSTFP** write a 5.0.0 score and initially suggest a new filename. The preview supports up to fifteen source tracks.

## Transport and song information in alpha 3

The horizontal **Song defaults** strip beside or below the transport provides quick edits. **Details** opens the complete song information, credits and musical settings even in a narrow window. Select the **BPM** lane to open the tempo editor below the arrangement. Click to set a tempo or drag between two positions to draw an acceleration or slowdown. All colour themes use the same degree and note-underline palette. Local key and scale events apply in their own ranges. **Transpose or change tempo of score** shifts pitched notes and harmony and scales every tempo change. Use **Undo score edit** to revert. **Playback and display overrides** lets you audition another key or speed before committing to an edit. Opening a song resets the audition settings. Recorded audio plays at its native pitch and speed.

The Theory Guide toolbar button toggles the arrangement analysis. Arrangement tracks start at 100 px. Chord and scale badges share the clip header, so toggling them preserves track heights. Track headers distinguish pitched instruments, drums and audio with keyboard, drum and waveform icons. The piano roll shows chord names under the bar ruler. Select or drag a pitched note with harmony colouring enabled to read its chord and scale percentages. A sustained note is evaluated over the time it spends on each side of a harmony change.

The transport shows the active section, tempo, meter, key, scale and chord alongside bar/beat/tick and 30 fps timecode. **Home** returns to the beginning. **Rewind** and **Forward** move one bar per click and repeat when held. Stop parks the playhead and Play resumes there. At the end of the song, Play starts again from the beginning.

**Follow** is on by default. As the playhead approaches the right edge, the arrangement and piano roll scroll together at the same zoom level. Turn Follow off to inspect another passage while playback continues. Turning it back on brings the playhead into view. The window title shows the song title, filename and unsaved status.

Open **Edit → Song information** to edit the title, subtitle, description and ordered credits. Enter a contributor name and role for each credit (for example, `composer`, `lyricist` or `arranger`). Apply the changes, then save as OSTF or OSTFP. Both formats retain the credit assignments.

## Notation and import in alpha 3

The first three buttons on the view bar switch the main workspace between **Arrangement**, **Lead sheet** and **Score**. The View menu opens the same modes. Playback and the transport stay available as you switch. The moving gold line marks the current position. **Follow playback** advances the bars in view. Turn it off to browse another section during playback.

In the lead sheet, switch chords, scales and lyrics on or off independently. Choose 1, 2, 4, 8 or 16 bars per line. For songs with timed lyrics, select the voice and display text, pronunciation or both. Pronunciation comes from the OSTF lyric unit, with its text as a fallback. In Score, choose a track and its treble, alto, bass, grand staff, guitar TAB, bass TAB or percussion notation. **PDF / Print** lays out the chosen content on A4 pages for printing. **MusicXML** exports the selected score part for a notation editor.

**Convert → Import and transcription** opens a separate score review. Audio analysis estimates pitched notes, percussion hits and major/minor triads locally on a provisional 120 BPM, 4/4 grid. Melody, accompaniment, bass and percussion are estimated roles. Where an isolated tone consistently matches a Studio GM family’s harmonic balance, the part name also includes an instrument-family candidate. MIDI retains its track and channel groupings. Drag an individual part or chord progression to a compatible arrangement lane. Dropping a part on **Drop to add a new track** creates its destination. Choose **Open score here as a new unsaved song** to edit all results in the original window. Audio decoding uses the registered JUCE formats, including WAV, AIFF and FLAC. PDF import uses the local OMR tools or a connected analysis provider.

New drum tracks have 16 GM assignments. In the drum editor, choose a pad and a MIDI note to remap it, or add and remove pads. The step editor shows kit order and a paged 4×4 or 8×8 surface. The piano roll shows mapped pitches in descending order. Record from an enabled MIDI keyboard or pad in either view. The on-screen pads also work during MIDI recording. Click a step cell to enter a hit while stopped.

## Install OSTF Studio

Run Setup on Windows x64. On an Apple silicon Mac, open the DMG and run **Install OSTF Studio and VST3.pkg**. The installers and matching sources are listed under **Assets** on each [GitHub Release](https://github.com/yoh-nak/OSTF-Studio/releases).

Windows Setup and the macOS package let you uncheck individual VST3s or whole categories. On a fresh install all stock plug-ins are selected. Scale Editor appears under **Composition tools** and Wave Analyzer and Stem Separator under **Utilities**. To add a plug-in later, rerun the installer and select it.

For use in another DAW, clear **OSTF Studio application** and select the VST3s you want. Selecting Scale Editor also selects the Studio application. Selecting a plug-in that requires the application automatically checks and locks Studio until the last such plug-in is deselected.

### MIDI export, language and view controls

- Choose **Convert → Save as MIDI (SMF)** for a song-wide `.mid` file. Format 0 merges the parts into one track while retaining their MIDI channels. Format 1 writes a conductor track and named part tracks. Both preserve the source resolution, meter, tempo changes, notes, mapped GM percussion and supported channel events. Audio, plug-in state and vocal expression curves stay in the OSTF project. The derived Chord Voicing display does not create an extra MIDI part.
- **Settings → Language** offers the system language, English and Japanese. The selection takes effect on the next launch. An unsupported system language uses English.
- The icons below the menu bar open or hide the Piano Roll, Mixer, Plug-in Browser and Output Tracks. The lanes icon chooses which Global Timeline lanes to display. The View menu provides the same controls.

## This starter contains
- Portable C++20 timeline model with unit tests (internal only; not OSTF spec definitions)
- JUCE 9.0.5 desktop window with a **32-bar demo** ruler, global musical lanes, and named arrangement regions aligned to the same bar positions
- Standalone `.ostf` scores open in the workspace. The `.json` inspector accepts generic JSON objects and arrays.
- **OSTF 5.1.0 and OSTFP 1.1.0** support the score and mixer features described above. Studio also opens supported 5.0 projects. **File → Demo songs** opens the Studio gallery, including Copper Mile (Rock) and First Light Vector (Trance). **Open OSTF / OSTFP** opens supported files from disk.
- Select a MIDI track to edit its notes in the piano roll. Click its bar ruler to move playback there, or drag it to scroll horizontally. Both rulers follow the same horizontal zoom and scroll position. Scrolling over the grid moves the visible pitch range.
- Audio tracks show the stereo WAV waveform. Open **Relay Circuit** and click bar 45 to hear the toms and dub chords together. In **First Light Vector**, click bar 49 to hear the gated chords and bell echoes. Solo each layer to hear its part.
- Studio starts with an untitled, empty 32-bar project in 4/4 at 120 BPM. Add the first part from the Track menu. **File → New project** opens another blank session. The transport sends pitched notes to assigned VST3 instruments. Choose an input with **IN**, arm the track with **R** and press the transport record button to capture notes from the current position. The navigation keys become available again when you stop recording. Stop turns the captured notes into a clip that can be saved. For audio takes, choose mono or stereo in the waveform editor.
- **View → Live session** opens the section-by-track grid. Use **Visible tracks** to choose columns. The column headers provide mute, record arm, input, instrument, FX and track colour. Select a MIDI cell to edit its arrangement notes in the piano roll below. Scroll across the section boundary to see adjacent notes. A note that starts in the selected section can sustain into the next one. Audio cells show the names of overlapping regions. Switch the lower pane between **Piano Roll** and **Mixer** and drag the divider to adjust its height. **Tracks…** and **Sections…** provide add and duplicate commands. A new section adds four bars at the end. Duplicating a section appends a copy of its material.
- Each row shows its bar range and length. Cell colours show chord fit above scale fit. Hover for the exact percentage. Press **+** beside a section to put its selected combination and pass count in the performance queue. The same section can appear several times with different takes. Open **Queue** to change or remove a waiting entry. Start with the main transport. The next queued section starts after the current passes, and playback ends when the explicit queue finishes. Without a queue, playback follows the section list and skips zero-count sections.
- Both musicians can follow the current and upcoming chord above the matrix. **Performer display** enlarges these chords and shows upcoming section visits. Count-in works for live playback as well as recording. Turn the metronome off for a silent visual count-in.
- Click **T1** inside a MIDI cell to add or choose a take. Press the small triangle for independent local instrument or WAV audition. Toggle the circular arrow to repeat that cell. Choose **Adopt take** or **Adopt combination** to commit the choice to the arrangement. MIDI take ownership and adopted ranges survive saving to OSTF or OSTFP. The performance queue is temporary.
- Arm audio tracks with **R**, assign independent mono or stereo inputs, and record them together. One routed MIDI instrument can be armed alongside audio tracks. Each audio take receives its own WAV and uses the same recording clock.
- Live playback supports adding or duplicating a section at the end while the transport runs. The new row uses the shared song timeline. MIDI sources and audio regions belonging to the copied section are prepared before handover.
- **Take workflow.** The current Windows preview implements MIDI take selection and live section appends. The product specification also describes future audio takes, shared cuts and live structural editing. [Studio take specification (Japanese)](docs/TAKES_AND_LIVE_SESSION.ja.md)
- In **Score** and **Print score**, choose the instrumental part and lyric voice independently. Show written lyrics, pronunciation or both, and toggle chord symbols. Both print previews list the existing song credits so each line can be included or omitted. Songs without attribution display a disabled credit selector.
- **Convert → Print** opens dedicated lead-sheet and part-score previews. Paper size, orientation, margin, content and bar breaks apply to PDF export and printing. Opening pages include the credits entered in Song Information.
- Track colours link arrangement rows and mixer channels. Open the track menu to choose a colour. Mixer strips show the instrument, insert count and recording input activity.
- Use **File** to open a project or demo, **View** to switch editors, and **Settings → Audio / MIDI Devices** to select devices. The Windows x64 alpha supports **Windows Audio (WASAPI)** and **ASIO** with a compatible manufacturer driver installed. Apple silicon Macs use **Core Audio**.
- Arrangement rows have a horizontal volume fader, mute, solo, and an **Instrument** slot. **Mix** opens track-local volume, pan, output bus and return-send controls backed by the same mixer state. The row and Mix controls display the preset name when the plug-in reports it.
- Use **Settings → Plug-ins** to start a scan or configure folders. The scanner can combine the standard locations with additional VST3 and CLAP folders. On macOS, the standard scan includes registered Audio Units. **Scan one…** scans a selected bundle or file. VST3 and AU rows can be dragged to a track. CLAP rows are available for discovery and search while its playback adapter is pending. The **OSTF Tools** view lists the native tools and installed independent packages.
- The Mixer puts voicing-role, vocal-role and pitched tracks on the left. Source chord voicings are shown as Global Timeline context when present. Use **Out** for Master or one of the project buses, **Send** for per-return send levels, and **+ Return** to add up to eight returns. Buses and post-fader returns sum to Master. Each headphone switch sends the track to the stereo Cue bus before its fader. The Cue strip meters the sum after its own fader, including on stereo devices. Enable four device outputs for a separate Cue feed on 3–4. To audition Cue through the main speakers or headphones, toggle **Listen on 1–2** on the Cue strip. Toggle it again to hear Master. Tracks that share one instrument show its combined audio level on the track hosting the instrument.

### Level meters and track height

In alpha 3, each track header and mixer strip shows left and right sample peaks after its effects, pan and fader. The mixer also meters buses, returns, Master and the independent Cue output. The red indicator holds for one second when the signal reaches 0 dBFS.

At the bottom of the arrangement, choose a track type beside **Height** and drag the adjacent slider to resize the group. You can target all tracks, a section, or a type such as drums, buses or returns. **Mixed** means the rows currently have different heights. The **Zoom** slider controls the arrangement and piano roll together. Drag the divider between the two views to adjust their heights. Drag the grip beside the piano keys to resize the inspector and track headers together. Drag right to zoom in, double-click to fit the song, and use the adjacent scrollbar to move through it. Drag the lower edge of a track to change its height individually. Double-click the edge to fold the track or restore its previous height. Compact rows keep mute, solo, FX and metering within reach. Taller rows show more instrument and mix controls and display the notes inside their clips. Use the vertical scrollbar to reach the remaining tracks.

### Global note tracks

OSTF Core stores chord voicing snapshots under `harmony.chords[].voicing` and performed notes under `tracks[].clips[].notes`. Expand **Chords** to see the voiced pitches as horizontal lines. Select a chord to open the same piano roll as a pitched MIDI track. Double-click an empty row within a chord to add a voice, select notes to edit them together, or press Delete to remove them. Drag a note vertically for pitch or drag its velocity handle below the keyboard. Ctrl-drag (Command-drag on Mac) on a note also adjusts velocity. Unspecified velocity displays as 96 until edited. Each note fills the entire chord with no independent timing or quantize control. An empty span can receive its first voice. The roll scores only the chord's own voicing. The timeline badge scores the performed parts, excluding the voicing. The projection has no arrangement row, analyzer or mixer strip. A performed part such as **Keys Voicing** appears under **Arrangement Tracks**, even when its role is `voicing`. Tracks with the `melody`, `lead`, `vocal` or `vocals` role still appear above **Arrangement Tracks**. All these note rows open the piano roll and expose mute, solo, volume and pan.

### Factory synthesizers and audio samples

In **File → Demo songs → First Light Vector**, Prism Arpeggio plays the FM synth, Offbeat Sub the analog synth, Drums the drum machine, and Wide Halo Pad the wavetable synth. Each VST3 has four factory presets numbered PC 0–3. Select **Program Change** in a MIDI track's performance lane and use **Enter value…** to set the tick and program number. At bar 49 all four tracks switch to PC 2. Open the pad's Wave Analyzer insert to see the change in its spectrum.

Public Alpha 3 adds hardware-style editors for the three [guitar and bass rigs](docs/plugins/space-and-tone.en.md#electric-guitar-rig) and interactive synthesis displays for [FM Synth, AN Synth and WT Synth](docs/plugins/workstations.en.md#fm-synth).

Open **Plug-in Browser → Audio files** and choose a local sample folder. Drag a WAV, AIFF, FLAC or MP3 onto an audio track at the desired time. Studio offers to replace the clip on occupied tracks. Compressed audio and AIFF are decoded to PCM WAV for project playback. The current import limit is 16 MiB per asset, mono or stereo.

The information button opens song details. The adjacent note-and-arrows button opens the score and audition transpose/tempo commands. The performance lane's numeric entry accepts note velocity, program, controller, aftertouch, signed pitch bend and mixer pan values. Select one or more notes first when entering velocity.

### Shared instruments and GM Sound Module

Load **GM Sound Module** on one arrangement track. The **16-Part Mixer** shows all channels at once with program, volume, pan, expression, mute and solo. **Part Detail** adds SoundFont bank selection, part tuning, pitch bend, sustain and system-wide level and tuning. Channel 10 defaults to percussion. Incoming MIDI changes update the editor and the settings persist in VST3 state.

Distribution builds use **FluidR3 GM** as the factory SoundFont. The bundle includes its MIT redistribution notice. The sample tables are shared by instances of the module. **Load SoundFont** still accepts a local SF2, and **Factory bank** returns to the distributed bank. For a development build with FluidR3, run `python packaging/prepare_fluid_r3.py` before configuring CMake. CI downloads the pinned Debian package and verifies its SHA-256. A build without the downloaded resources uses the original synthesized Studio Preview GM bank. [Debian package](https://packages.debian.org/sid/sound/fluid-soundfont-gm) · [Redistribution notice](https://sources.debian.org/src/fluid-soundfont/3.1-6/debian/copyright/)

On another track, choose **Instrument → Instrument destination** and select the track holding the module. Select the intended **MIDI channel** in that track's menu. Repeat for each part. Preview playback routes up to 16 Studio tracks to channels 1–16. The shared stereo audio, fader, mute, solo, bus and cue are controlled by the track holding the instrument. Per-part faders and individual audio outputs are pending. Track assignments are session-local.
- Tracks and mixer outputs scroll independently, with buses, returns, Master and Cue grouped on the right. **View → Global Timeline Lanes** controls the visible OSTF 5.0 lanes and saves that preference locally. Optional lanes show supported bar-aligned data when it exists in the score. Legacy demo fields are excluded from the menu.
- The VST3 browser can cancel a scan and retain saved entries. If a plug-in stalls for 25 seconds, scanning skips that plug-in and resumes, with a bounded retry count.
- Use **Instruments** or **Effects** in the plug-in browser to filter the manufacturer list. A keyboard icon marks instruments and a waveform icon marks effects. Drag a plug-in over an arrangement row and release when the row lights up to assign it to that track.
- If an installed VST3 is missing, choose **Scan one…** and select its `.vst3` file or bundle. This retries only the selected plug-in, including a previously skipped one. Windows commonly installs VST3 files under `C:\Program Files\Common Files\VST3`. Legacy VST2 DLLs are unsupported.

In OSTF Studio, open a supported `.ostfp` and drag the name of an arrangement track with pitched notes onto a MIDI track in another DAW. **Drag MIDI to another DAW**, at the right edge of the Piano Roll toolbar, does the same for the selected track. The Standard MIDI File keeps the notes' project-relative start, duration and pitch and uses a fixed velocity. The source project stays in OSTF format.

### Piano-roll performance lanes

Choose **View → Theory Guide → Show Theory Guide** to see separate degree, function and progression lanes. T, S and D mark tonic, subdominant and dominant. An apostrophe marks a substitute. In C major, Dm7–D♭7–C appears as ii–subV–I. Every pitched track, including the voicing row, shows separate chord-tone and scale membership percentages weighted by sounding duration. Red marks under 50%, orange 50–74%, amber 75–89% and green 90–100%. A dash means there is no measurable material or reference. Drums and audio show “Not applicable”.

In the piano roll’s left panel, **Piano keys** shows a conventional keyboard. **Chord mode** names the current chords and colours each pitch by its interval from the chord root. **Scale mode** names the active scale and measures from its tonic. The lower stripe identifies the chord role, including perfect fifths, available tensions and avoid candidates. Over Cmaj7 with C Ionian, G is the fifth, D is an available ninth, and F is an avoid candidate when sustained against E. Explicit extensions take priority. Held notes change colour at harmonic boundaries while remaining one editable event. The colour key is below the editing controls.

Select notes to use **Quantize selection** with a grid and strength, or **Shape velocity** to draw a ramp from the first onset to the last. Notes beginning together receive the same velocity. Drag the body to move, either edge to trim, and hold Shift after starting the drag to temporarily disable snapping. Relative snap retains timing offsets. Absolute snap places the grabbed onset or end on a grid line. Both batch tools support Undo.

Select a drum track and choose **Slot steps** in the piano inspector. On a 1/16 grid, select the hi-hat row and use **Fill every 2** for eighth notes. Set **Hits per step** to 3 and click an empty step for a three-hit roll. Shift-click accents a new hit. Choose **At cursor**, a length of one, two or four bars, and **Loop** to audition the range. Switch to **Drum notes** to move individual mapped hits.

Open the **Velocity** selector next to the track name to edit CC, pitch bend, channel aftertouch or track pan automation. Click to add a point, drag to move it, or right-click to delete it. The Copper Mile lead has a bent guitar solo and moving pan from bar 33, followed by a 2/2 break at 104 BPM from bar 41. Public Alpha 3 supports changing bar lengths, including 4/4 to 3/4, while preserving authored note ticks.

In the piano inspector, turn on **Pencil** to click in a note at the current grid size or drag right to draw its length. Press **B** in the roll to toggle the pencil. Alt/Option-drag paints a row of repeated hits, including on a triplet grid. Shift-drag selects a group. **Split into triplets** fits three retriggers inside each selected note, including drum hits. To play a chord as a strum, select its simultaneous notes, choose low to high, high to low or alternating strokes, set the spread as a percentage of a quarter note, and click **Strum chords**. One Undo restores the selection's original timing. Choose **Settings → Colour theme** to switch between Studio Blue (default) and Harmonic colours. The preference applies to the arrangement and piano roll across projects.

Double-click an empty cell to add a note. Drag its body to move it, either edge to trim it, or Alt/Option-drag to copy it. Shift-click or drag a selection box to edit several notes together. Ctrl/Command-drag vertically to adjust velocity. Choose a snap division in the piano-roll footer. Delete removes the selection, and Ctrl/Command+Z undoes the last note edit. The Help menu lists the shortcuts.

The scissors and join tools in the toolbar act on the arrangement clip you click. Click the active tool again to return to selection. In a global lane, splitting preserves both values and joining combines adjacent intervals. Right-click the lane to choose which value survives. Section and meter cuts use the clicked tick. Cutting a meter interval keeps the existing downbeat.

After a pitched-note edit, each affected chord interval in the piano roll shows up to three ranked candidates and its own **Decide chord ▾** button. Select a candidate, then choose **Confirm** to apply it, **Keep** to retain the edited notes with the original chord, or **Cancel** to restore the affected notes. Cancelling a note that crosses a boundary restores the whole note. The left pane has separate **Confirm all**, **Keep all** and **Cancel all** buttons for the remaining intervals. Before an edit, candidates show a dash and batch actions are disabled. You can open the lead sheet, score or mixer during review and return to the same pending intervals. Resolve them before editing a different track. Dropping an OSTF or OSTFP part also shows its source chords against the score at the destination. Keeping the score chords retains the placed part.

Arrangement clips show the number of stored notes. In **Piano Roll**, the performance selector shows authored velocity and, when present, individual CCs, channel/polyphonic aftertouch and vocal pitch and expression curves by voice. **Paper Lantern Replies** has example CC11, channel pressure, pitch and dynamics on **Lead Vocal**. The lower lane edits CC, pitch bend, aftertouch, and per-note scoop, vibrato, fall and accent strength. Imported continuous vocal curves are read-only. Velocity drives pitched-note preview playback and MIDI export. An unspecified source velocity stays unspecified in the read model.

### OSTF and OSTFP files

**File → Open OSTF / OSTFP** opens supported OSTF 5.0 scores and projects in the same arrangement and piano-roll views. A plain score restores Studio settings when its Studio extension is present.

**Save as OSTF** writes the score and Studio mixer settings. If tracks have linked WAVs, it creates a sibling `<song>.media` folder and copies the WAVs there. The score references those copies by relative path. Move the score and media folder together. **Save as OSTFP** bundles the score, the Production Session 0.3 mixer document and the linked WAVs. Use **Instrument → Link WAV on this track…** to link a WAV for playback from the song start, or drop files at other positions on the arrangement. Studio supports up to 256 audio regions and WAV assets of up to 16 MiB each, subject to the total project size limit. Under **Output Tracks**, each bus, return and Master has its own arrangement lane with a fader and mute synchronized with the Mixer. Open **FX** on a source or output track to see up to eight stereo VST3 effects in processing order. Drag a row handle or use **Up** and **Down** to reorder it. Use the same panel to add, open or remove effects. Dropping an effect onto a track appends it. Source effects process instrument and WAV audio in order before the fader and post-fader sends. Output effects process the summed signal before the output fader. Changing a chain stops preview playback. Both save formats preserve these effect assignments and supported mixer and MIDI settings. Supported VST3 instrument assignments are saved as Production Session devices in OSTFP and in the common Studio production settings for standalone OSTF. Core MIDI Program Change uses the authored channel or the track channel. Instrument preset blobs and hardware settings remain outside this save implementation.

In Public Alpha 2, use the toolbar to add melody and chorus parts, pitched, drum and audio tracks, buses and returns. Right-click a track name in the arrangement or mixer to duplicate or delete it. The magnifying-glass buttons change the interface size (75–150%) and remember it on this computer. Hover over an icon to see its action. Audio tracks have a **Link WAV** control. The preview supports up to fifteen source tracks. Drum-grid editing and recording on drum tracks are pending.

Recordable track headers show Mute, Solo, Record Arm and headphone Cue in that order. In the upper right of the mixer, **+ Bus** adds a destination to each track's output selector and **+ Return** adds a send destination.

Windows Setup registers a document icon for `.ostf` and a package icon for `.ostfp`. If another default app is already set, select **Open with → Choose another app → OSTF Studio → Always**. The Portable ZIP does not register file types. The macOS app bundle declares matching document icons.

In alpha 3, the shared VST3 task in Windows Setup requests administrator approval to install both instruments and all nine effects in `%CommonProgramFiles%\VST3\OSTF Studio`. Other DAWs can find them with their system-folder scan. Setup keeps matching, versioned plug-in binaries in place and installs missing files. If a DAW is using a binary that needs updating, you can install Studio first. Save your session, close the DAW, and rerun Setup with the shared VST3 task selected to finish the update. After a successful shared install, recognized copies from older per-user installs move to `%LOCALAPPDATA%\OSTF Studio\Previous VST3`. The shared plug-ins have their own uninstaller. The Portable ZIP keeps them beside the app.

On either Mac architecture, run **Install OSTF Studio and VST3.pkg** inside the DMG to install the plug-ins in `/Library/Audio/Plug-Ins/VST3`. Dragging just the app installs the application alone. Signing and notarization are pending.
- GitHub Actions Windows + macOS **preview** builds, unsigned
- `AGENTS.md` instructions for continuing in Codex
- Architecture/roadmap/checklists

Pending work includes full OSTFP conformance, verification in the Synthesizer V desktop editor, network sync, AI-assisted editing and signed binaries.

## Stock effects and mixed demos in alpha 3

Insert **Harmonizer** on a track to mix its original audio with two pitch-shifted voices. **Voice A (st)** and **Voice B (st)** set fixed intervals from −12 to +12 semitones. **A / B blend %** selects the balance between the voices (0% is A only), and **Wet %** mixes the harmony with the original. The default intervals are a perfect fifth and an octave above the input.

Alpha 3 includes nine stereo VST3 effects by OSTF Studio. Open **File → Demo songs → Paper Lantern Replies** and inspect the lead vocal's **EQ → Compressor** chain. Drums and bass share Bus A. Accompaniment shares Bus B. Individual post-fader sends feed a fully wet reverb on Return 1, which returns to Master. Both file formats recall the mix. The demo gallery lists starting points for listening and testing each song. [Demo mixes](examples/demo-songs/README.md)

## Resume development from GitHub

```bash
git clone https://github.com/yoh-nak/OSTF-Studio.git
cd OSTF-Studio
git branch -avv
```

Open the clone in Codex. Read the [development rules](AGENTS.md), the [current handoff](HANDOFF.md), and the [architecture and roadmap](docs/ARCHITECTURE.md). For an existing clone, fetch `origin` and check the working tree before switching to the relevant remote branch. Install the local build prerequisites below on each machine. Keep GitHub credentials, personal settings, and generated build files local.

## Quick start — Codex desktop
1. Extract this ZIP into a folder named `OSTF-Studio` (retain all directories).
2. In Codex desktop, select **Add project / Open folder**, then point it to the extracted folder.
3. Read `AGENTS.md`, then use `CODEX_START_HERE.md` as the first prompt.
4. Optional: create a GitHub repository `OSTF-Studio` and push the files; link it in Codex Cloud so tasks persist in Git.

## Quick start — Codex Cloud
1. Create a new GitHub repo, add all contents of this ZIP to its root and commit.
2. At https://chatgpt.com/codex create/publish a cloud environment with this repo (if your plan permits).
3. Select the environment; paste the contents of `CODEX_START_HERE.md`.

## Build core tests (no JUCE download needed)
```bash
cmake -S . -B build-core -DCMAKE_BUILD_TYPE=Release -DOSTF_STUDIO_BUILD_GUI=OFF
cmake --build build-core --config Release
ctest --test-dir build-core -C Release --output-on-failure --no-tests=error
```

## Build GUI (fetches JUCE 9.0.5, needs network)
```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DOSTF_STUDIO_BUILD_GUI=ON
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure --no-tests=error
```

Install CMake 3.22 or later and Git for the JUCE download. On Windows use MSVC with the Windows SDK. On macOS use the Xcode Command Line Tools. GitHub Actions provides both build environments.

For Windows, use the `Visual Studio 17 2022` generator with `-A x64` for incremental builds, as in CI. When using MSVC/Ninja, check that `ninja -t deps` lists the project's headers before relying on incremental output. If localized compiler include lines are unrecognized, use the Visual Studio generator in a fresh directory. The Windows GUI CTest runs a startup smoke test through the splash screen.

## Build outputs
Manual product builds compile and test the standalone workstation and VST3s on Windows x64 and Apple silicon. Development checks run separately. Product artifacts are available for three days. [Packaging and releases](docs/RELEASING.md)

See the [development roadmap](docs/ARCHITECTURE.md#user-visible-milestones) for the official OSTF 5.0 intake requirements and the sequence for implementing DAW features.

## Official formats and gallery

The developer guide maps Studio's file, editing and exchange operations to the pinned OSTF SDK and lists the remaining compatibility constraints. [SDK integration audit](docs/SDK_REPLACEMENT_AUDIT.md)

The gallery contains seven songs in eight projects. Package loading verifies declared scores, hashes and supported production documents. Public Alpha 2 supports equal-length meter changes. Public Alpha 3 also follows variable-length measures in the global ruler, transport, metronome and score. Packaged WAVs are supported. [Demo arrangements](examples/demo-songs/README.md) · [Official 5.1 release](https://github.com/yoh-nak/Open-Song-Timeline-Format-5.1/tree/957bd071cecc58a12f417ad212c40723ba9812ca) · [Fixture provenance](tests/fixtures/README.md)

## Licensing
OSTF Studio's original application and bundled plug-in code is available under **GPL-3.0-only**. Distribution uses the GPLv3 option for the ASIO SDK and AGPLv3 for JUCE. Each release includes the matching source and build scripts. [GPLv3](LICENSE) · [Dependency licenses and source](licenses/NOTICE.md)

### Track freeze

The development build includes a freeze toggle on each Arrangement track and separate toolbar buttons to freeze all eligible tracks and unfreeze all frozen tracks. Arrangement playback reuses rendered instrument and insert audio while the track's mixer controls remain available. Unfreeze restores live processing. [Freeze and unfreeze tracks](docs/manual/en.md#track-freeze)

### Track inputs and patch changes

Track headers show mute in yellow, solo in blue and record arm in red. The headphone switch sends pre-fader audio to the Cue strip. On an audio track, IN selects an enabled mono input or adjacent stereo pair. Its input meter follows the recording gain even with playback stopped.

The Track menu offers initial and cursor-position MIDI patches. Select Program Change, CC 0 or CC 32 below the piano roll to edit changes over time. ChatGPT import analysis has Arrangement, Lyric and Vocal focus modes and a model-list refresh in the connected account menu.

## Chord and scale fit

The development build uses the SDK to weight chord and scale fit by the duration of each note inside the region. Studio retains the selected reference scale, clip filtering and timeline scope. Empty regions have no percentage.

## SDK file conversion

Choose **Convert → SDK file conversion...** to preview a saved file. Check the warnings and omissions before accepting a new copy. The open song and existing files remain unchanged. Configure Python 3.11 or later under **Settings → SDK writer Python**.

Available routes depend on the input. They include MIDI, MusicXML/MXL, DAWproject, SVP, VSQX, USTX, ChordPro and score extraction. Select lead or chorus for supported vocal exports. Check the listed options for each route. For example, enter `{"missingVelocity":92}` to supply missing velocities for DAWproject. The `ostf.theory/1` route saves a JSON analysis of Core 6 or OSTFP 2.

When exporting an SDK arrangement JSON or ZIP to DAWproject, the `renderClips` option supports `pitchRanges` and pitch-preserving warp. Check `preservePitch` in the displayed capabilities. The worker needs the SHA-256 of the complete source WAV. See the [tested example](docs/SDK_REPLACEMENT_AUDIT.md#dawproject-clip-rendering).

For built-in vocal exports, check the displayed melodic track and voice IDs. To nominate a melody without lyrics, enter `{"trackIds":["guitar"]}` with a track ID from the score. To restrict export to an existing voice, use an ID from `availableVoiceIds`, for example `{"voiceIds":["v.lead"]}`. The SDK checks the selection at preview time.

For Core 6.0, the optional LibreSVIP 2.9.3 routes export SVP 100, VSQX 4 and USTX 0.6 by track. Choose a **LibreSVIP** entry and enter, for example, `{"trackIds":["upper","lower"]}` using IDs from `melodicTrackIds`. Review the pronunciation and excluded-track warnings. Set `OSTF_SDK_CONVERSION_PYTHON` to an absolute Python executable path for conversion-only dependencies. Standard voice export remains available.

For Core 6.0 and OSTFP 2.0, **SDK scale plan** saves a read-only JSON report of chord choices, alternatives, conflicts and voice leading. To enable it, set `OSTF_SDK_NODE` to the absolute path of a trusted Node.js executable (tested with Node 24). Try `{"strategy":"smooth"}` to favor shared pitches. Clip Choices are unsupported.

PDF, PCM and rendered stereo exports require optional Python packages. See the [integration audit](docs/SDK_REPLACEMENT_AUDIT.md) for versions and scope.

## OSTF SDK 1.1.29 · Offline singing

[OSTF Formant Singer · SDK render](docs/SDK_SINGER.md) — Windows x64 experimental offline worker, per-instance stem playback and state restore. JUCE processor tested at 44.1/48/96 kHz. External DAW testing remains open.
Copy OSTF score for Singer and Paste score transfer an explicit snapshot. Edited UTF-8 input verified in memory, clipboard UI untested.

The Studio VST3 host plays prepared SDK voices when you press Play. The two test voices matched the master output separately at 44.1/48/96 kHz. Render again after timing or score edits.

The Formant Singer editor shows lyrics, phones, expression and recent articulation. After an SDK render it displays the prepared waveform and its position in the song.

## SDK pitch export on Windows

In the pitch piano roll, right-click one non-overlapping note and enter a shift in cents. The save dialog shows median source pitch. Choose a new WAV name. This exports only the original source range before warp, gain or other edits. Use continuously voiced mono PCM16 WAV at 16–48 kHz, about 50 ms to 2 s, 80–1000 Hz, ±600 cents. Playback and the pitch guide still use Studio processing.
The development build exports lead and backing vocals to SVP, VSQX and USTX. The 17 bundled OSTF Tools open natively in Studio, and independent tool packages can be discovered through their installation descriptors. [Vocal export](docs/manual/en.md#vocal-project-export) · [OSTF Tools discovery](docs/manual/en.md#installed-ostf-tools)

Bundled OSTF Tools and the plug-in browser use the Studio theme for buttons, menus and text fields. The learning diagrams keep their own colors for pitches, scale degrees and parts.

**Sequence Generator** starts each section on its existing track performance, or on one empty take when there are no notes. Generate into the selected take, audition up to four ranked ideas before using one, or explicitly add another take. Empty additions are visible only in the tool until they have notes. Select a production performance once two takes exist. The phrase editor supports section roles, motif shape transforms, register limits, independent pitch and rhythm cycles, retrigger phase, passing tones, and ending logic. Section and whole-song audition can use the owning track alone or the full DAW mix. Native take authoring supports editable OSTF 5.1 and 5.2 scores.

The development build includes **Scale Guide**, a learning tool with 114 searchable scale entries, keyboard and fretboard diagrams, custom tunings and scale comparison. It also provides playable triads and seventh chords for supported Western scales. Drop it on a pitched MIDI track to audition through its instrument. [Scale Guide](docs/manual/en.md#scale-guide)

**CAGED Guitar Chord Scale Guide** brings the five guitar forms, low/high position diagrams, chord and scale overlays, and alternate voicing practice into the learning tools. Follow one chord through its positions and compare neighboring voicings by shared finger positions and sounding pitches. Audition either form, both forms in sequence, an arpeggio, a scale or a fret through the track's instrument. [CAGED guide](docs/manual/en.md#caged-guitar-chord-scale-guide)

**Chord Voicing Guide** studies 79 chord qualities across 58 instrument profiles and 38 genres. Compare candidate voicings, hand or player allocations, and concert and written spellings. Audition the whole chord, a part or two alternatives through the track instrument. The Drop study shows which pitch moves down an octave and auditions the close and open voicings in sequence. [Chord Voicing Guide](docs/manual/en.md#chord-voicing-guide)

The [GitHub OSTF Tools catalogue](https://github.com/yoh-nak/OSTF-Studio/blob/main/docs/plugins/ostf-tools.en.md#learning-tools) introduces all three guides and includes a short study example for each.

The optional **New Project Generator** creates an editable song template offline. Browse or search 196 forms across 28 genres. Create the template directly in the arrangement, or preview and edit its sections and empty tracks before opening it. Choose template only or continue to the chord workspace, where three genre-aware drafts, adjustable chord lengths, retained alternatives, a searchable AI prompt guide and tempo-adjustable audition help refine the progression. Apply the harmony and close the tool, or continue to the song page. Generate role-based MIDI drafts locally or send an arrangement brief to a connected AI provider. Compare retained alternatives in the song overview and apply the selected draft. Audition chords and MIDI drafts at a separate tempo with the built-in GM bank and follow the synchronized playhead. Widen the song-draft timeline using the preview width selector. Add MIDI or drum tracks and customize part names, musical roles and initial MIDI programs, or start from the open project to draft MIDI into sections without an existing performance. The template carries numeric MIDI program changes. Assign instruments to the MIDI tracks after applying. [New Project Generator](docs/manual/en.md#generate-a-new-project)
