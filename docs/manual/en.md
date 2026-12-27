# OSTF Studio user manual

[![English](../images/navigation/lang-en.svg)](en.md) [![日本語](../images/navigation/lang-ja.svg)](README.md) [![Español](../images/navigation/lang-es.svg)](es.md) [![简体中文](../images/navigation/lang-zh.svg)](zh-CN.md)

[Illustrated plug-in guide](../plugins/en.md) · [Project home](../../README.md)

[See Public Alpha 4 · DAW / OSTF Tools / plug-ins](development-preview.en.md)

Public Alpha 4 includes the standalone application and 62 VST3s for Windows x64 and Apple silicon. The screenshots show Studio running on Windows.

Create or revise a score in ChatGPT, then generate MIDI or printable notation from the saved OSTF. [Illustrated guide](chatgpt-files.en.md) · [Prompt guide](chatgpt-prompts.en.md) · [Lead sheets and score PDFs](chatgpt-files.en.md#score-pdf) · [Multitrack MIDI import](chatgpt-files.en.md#multitrack-midi)

[Freeze and unfreeze tracks](#track-freeze) · [Edit a chord voicing](#chord-roll)

<a name="ostf-in-practice"></a>

## Making music with a shared OSTF score

### Share the changes and the song form

If the last chord of the chorus changes, send the pianist and bassist a score that places the new chord at the same musical position for both players. Open **File → Demo songs → Paper Lantern Replies** and select a section in Live Session. Read the current and upcoming chords while you listen to the parts in that section. Share an **.ostf** for the score, or an **.ostfp** containing the session and the recordings your collaborator needs.

![Paper Lantern Replies in Live Session, with the current and upcoming chords above the section and take grid](../images/ostf-studio-live-session.png)

**From exchanging parts to a distributed session.** A guitarist can work from your score and send back a recording for you to audition as another take. In the development build, a prepared project can also tell the guitarist which tracks to play on each repeat. One future use is a remote synth and a drum machine receiving the same cue to enter the chorus, each playing its own sounds. Networked live synchronization and simultaneous collaborative editing remain future Studio work. [Find your part in a shared rehearsal](#sdk-session-parts)

### Give an improviser musical instructions

Consider an eight-bar guitar solo. In **Scale Editor**, select the guitar and the passage, audition a scale against its chords and save the assignment. A compatible generator can use that direction to choose notes for the solo. To try a variation today, give **Motif Expander** a short phrase, audition its proposal and keep it as another take. An improviser that plays chorus after chorus in real time is a future application of the same musical information.

![The scale lane places each scale assignment on the same timeline as the chord changes](../images/scale-lane.png)

### Ask AI for two bars or start with an image for the whole song

**For a partial arrangement**, try “Give the bass a busier rhythm in the last two bars of the verse. Keep the chords and vocal pitches.” Naming the passage, part and elements to keep makes it easier to compare the proposal with the original. In Studio, select source notes and use an AI-connected tool to propose a motif variation or a change in dynamics. Audition the result before adopting it.

[Composition and arrangement prompts](https://github.com/yoh-nak/OSTF-Studio/blob/main/docs/manual/chatgpt-prompts.en.md)

**For a whole-song sketch**, start with “A station at dawn. Open with a quiet waltz and let the last chorus open out.” Ask an external AI that can write OSTF for the form and chords, then for the parts aligned to that score. Open a supported version in Studio to revise one chorus or replace the bass with a player's take. In this workflow the external AI supplies the composition. One-click whole-song composition inside Studio remains a future feature.

## Inspect a newer score

Choose **File → Open** and select an OSTF 5.4.0 score, a 6.0.0 candidate, or its matching OSTFP package. The overview lists the title, timing information and up to eight tracks. Close the overview to resume work in the current project with its undo history. When the score declares its duration, the window shows it in ticks. If its tempo map covers the interval, it also shows the elapsed time in seconds, including tempo changes.

<a name="sdk-core-window"></a>

**Find the adopted take alongside other tracks.** Open [Two takes, one chorus](../../examples/score-interchange/two-takes-one-chorus.ostf) using **File → Open**. Choose **Find Core notes**, enter **360** and **600**, and choose **Find notes**. This score uses 480 ticks per quarter note. With all tracks selected you will see a sustained G from the active comp, a rhythm pickup and a brush hit with 50% probability. Select the **rhythm** track and **fill** clip and search again to see just the two rhythm events.

The search reads the saved Core 6.0 score, including the verified score inside an OSTFP 2.0 project. Each result retains its full start and end, track, clip and note IDs. A probability describes a possible hit. The SDK excludes scores that use Clip Choices from this query.

<a name="sdk-providers"></a>

### Check a generation provider's offers (development build)

1. Open **Settings → Generation providers**. Select Python 3.11 or later if prompted.
2. Download the [discovery request](../../examples/score-interchange/discovery-request.json) and its [reply](../../examples/score-interchange/discovery-reply.json). Select them in that order and click **Inspect files**. This official example advertises the `transform` operation with `symbolic` output under `structured-transform-offer`. A filtered catalogue covers only the capabilities returned for that query.
3. Click **Check a saved Submit**. Select the [original parent project](../../tests/fixtures/sdk/10-generative-portable-project.ostfp) and the [Submit message](../../tests/fixtures/sdk/11-generation-submit.json). Enter the request document's path inside the archive, `resources/request.json` for this example. Click **Check offer**. The result is **Unconfirmed** at `/prompt/language` because the offer leaves support for the requested language unspecified.
4. To query a service, enter its discovery URL and click **Query provider**. Studio posts a fresh discovery message to a compatible JSON-over-HTTPS endpoint. Local providers can also use HTTP on loopback. The project and saved Submit are checked locally.

<a name="sdk-generation-job"></a>

### Send a generation request and verify its candidate (development build)

1. Open **Settings → Generation providers → Check a saved Submit**. Select the [parent project](../../tests/fixtures/sdk/10-generative-portable-project.ostfp) and [saved Submit](../../tests/fixtures/sdk/11-generation-submit.json), enter `resources/request.json`, then select **Open generation job**. You can open this dialog before querying a catalogue.
2. To try the workflow offline, leave the endpoint blank. Select **Import submission receipt**, choose the [sample receipt](../../examples/score-interchange/job-receipt.json) and click the button with the same name. Job `job-structured54` is queued. Choose **Import job state** and load the [completion notice](../../examples/score-interchange/job-finished.json) to see `succeeded` at sequence 3.
3. Select **Verify candidate project** and choose the [publication message](../../examples/score-interchange/job-candidate.json) and the [candidate OSTFP](../../tests/fixtures/sdk/12-generation-candidate.ostfp). The result shows the archive hash, SDK findings and whether the job lists this candidate. If you verify before its publication sequence reaches Studio, the result reads `awaiting-job-state`. Update the state and check again to see `listed`. Verification leaves the current song open.
4. To work online, enter the provider's endpoint, select **Send saved Submit** and click the send button. The Submit includes your prompt and request data. Arrange access to the parent archive with the provider separately. Click **Refresh job status** for a new state report.
5. After restarting Studio, select the same parent project, Submit, document path and endpoint. **View saved job** reads the last verified state from this computer. If the connection dropped during submission, retry using the exact same Submit file and endpoint.

Under **Changed project files**, the sample lists `expression.json` (point value 0.75 → 0.8), `dsp.json` (gain 0.25 → 0.2) and the updated manifest. The list covers added, removed and changed members. Small JSON documents show up to eight example changes to existing scalar values. Once the job lists the candidate, the SDK confirms its base and output contexts, and validation reports no errors, choose **Save output project...**. Open the saved OSTFP via **File → Open**. This copy contains the verified output snapshot, including its resources. Keep the original delivery archive for its request and generation history.

**Use one phrase in the song you are editing**

1. Open the editable song that will receive the phrase. If you want the phrase at a particular beat, move the playhead there before opening the generation job.
2. After **Verify candidate project**, or after resolving a comparison, choose **Place MIDI clip...**. Pick the source clip and a pitched destination track. The sample offers two melody clips. Its generated changes affect gain and expression, so both melody clips also occur in its parent.
3. Choose **End of song** or **Playhead**, check the tick shown, then click **Place clip**. Studio copies the notes and MIDI events into the open arrangement. An occupied range is refused. Different PPQs work when every event falls exactly on the destination grid.
4. Close the dialogs and play the phrase with the destination track’s instrument. Use **Edit → Undo** to remove the copy or **Redo** to restore it. Save the open song when ready. For the complete generated project, including DSP and Expression, use **Save output project...** above.

**If you edited the song after sending the request**

1. Save your edits as an OSTFP 1.4 project. In the generation job, select **Compare candidate with saved edits**. Choose the candidate notice JSON, the delivered candidate OSTFP and your saved OSTFP, in that order. Click the comparison button.
2. Read the **Local edit** entries. If you adjusted the input gain and the generator adjusted feedback gain in the same DSP document, Studio keeps both. It can also combine edits to different points on an Expression lane.
3. If both edits set the same parameter to different values, click **Choose parameter values...**. Try the [saved edits example](../../examples/score-interchange/job-saved-edits.ostfp) as the third file. Choose **Saved value 0.15** for feedback and **Candidate value 0.8** for the expression point at tick 30720. The resulting project also keeps your input gain of 0.375 and final expression value of 0.85. Cancel during selection to start over.
4. Choose **Save compared project as...** after SDK verification. Compare again if you save further edits before writing the copy. Competing titles, changes to node order or point timing, and other unsupported same-document conflicts need manual reconciliation. The source archives contain the generation history.

To stop a running job, select **Request cancellation** and click its button. A `requested` acknowledgement can arrive while the job is still running. Refresh its status to see the eventual outcome.

<a id="sdk-session-parts"></a>

### Find your part in a shared rehearsal (development build)

1. Open the [band rehearsal project](../../examples/score-interchange/band-rehearsal.ostfp) with **File → Open**. In the overview choose **Session parts**. If prompted, select Python 3.11 or later. The project starts the rehearsal at `second`, the return to the opening phrase.
2. Select `drummer` under **Participant**. During `second`, the Rhythm track is **Silent**. Change the visit to `first` to see **Fixed (Plan default)**. The source and performance tick ranges show where the music comes from and when it occurs in the performance. The end tick is exclusive.
3. Select `bandleader` to see the Melody track, or `listener` to see a participant with no assigned tracks. **All tracks** restores the full arrangement. In the overview, **Audio model and comps…** starts its playback inspection at the same saved visit.

This page reads a prepared session snapshot embedded in an OSTFP 2.0 project. Participant names and assignments describe the saved rehearsal. Live attendance and accepted changes require an authenticated session service.

<a name="sdk-visit-window"></a>

### Find the notes in each pass of a repeated passage (development build)

Open [Repeated chorus](../../examples/score-interchange/repeated-chorus.ostf) with **File → Open** and select **Find Core notes**. Set **Time axis** to **Performance ticks / repeat**, enter `0` and `1200`, and choose **Find notes**.

| Visit | Selected melody | Source ticks | Performance ticks |
| --- | --- | --- | --- |
| first | G (MIDI 67) | 240–720 | 240–720 |
| second | C (MIDI 60) | 240–720 | 960–1200 |

The second visit selects a different take and ends partway through the written note. Switch back to **Source ticks** to filter the saved score by track and clip.

Open [Rest on repeat](../../examples/score-interchange/rest-on-repeat.ostf) and repeat the search from 0 to 1200. The first visit returns three notes (melody, drum pickup and hit). Only the melody falls in the second visit, at ticks 960–1200. A fully silent interval returns zero matches. If a track’s realization is open or unspecified, or the score uses Clip Choices, the SDK returns a diagnostic for the query.

<a name="sdk-duration"></a>

**Check a selection against a generation provider's duration limit (development build)**

1. Choose **File → Open**, open the [two-tempo score](../../examples/score-interchange/two-tempos.ostf), and choose **Check duration limit** in the overview. Select Python 3.11 or later when prompted.
2. Browse to the [0.72-second example Offer](../../examples/score-interchange/720ms.offer.json). For your own project, use the original JSON of the selected provider Offer object containing `maxDurationSeconds`. Studio checks the interval locally.
3. Select **Source ticks**, set the start to **480** and the end to **1440**, and choose **Compare interval**. The two tempos contribute 0.48 and 0.24 seconds. The interval fits exactly. Change the end to **1441** to exceed the limit.
4. Select **Performance ticks / reversed / ba** to follow the visit that plays section B first. Its first 480 ticks take 0.24 seconds. Count performance ticks from the start of the plan.

Source-tick checks require Core 6.0 and a declared timeline duration. Saved visits are available in Core 5.4 and 6.0. OSTFP 2.0 projects with a bound PCM WAV also offer **Source frames**. In the [48 kHz example project](../../tests/fixtures/sdk/portable-dsp.candidate.ostfp), frames 33600 to 48000 of `source-audio` take 0.3 seconds. All three clocks exclude the end position.

<a name="sdk-import-original"></a>

**Recover the file you imported.** Open an OSTFP 1.4 project. In the score overview, select **Project item to extract**, then the **Import original** entry for the MusicXML, MIDI or other source you need. Choose **Extract selected item…** and a destination. The SDK checks the stored package member against the hash in the score before saving its original bytes. Only sources marked as retained appear in the selector.

<a name="sdk-lite"></a>

**Find notes sounding across a bar line.** Open [Across the bar](../../examples/score-interchange/across-the-bar.ostfl.json) using **File → Open**. Choose **Find Lite notes** in the overview. Enter **3600** for the start and **4320** for the end, then choose **Find notes**. The search reads the saved Lite melody at 960 ticks per quarter note.

C4 (60) started at tick 3360 and ends at 3840. G4 (67) and E4 (64) both start at 3840. C5 (72) starts exactly at the exclusive end and belongs in the next selection. Each row shows the full start and end ticks, velocity when specified, and clip and note IDs. Rows follow the order in the song. For more than 256 matches, narrow the interval to see a smaller set.

**Open or share a Lite score.** Choose **File → Open** and select a `.ostfl.json` file. The official SDK expands Lite 1.0 to Core 5.4 so you can inspect its tracks and notes in the overview. This operation uses Python 3.11 or later.

To share a saved Core 5.4 score or OSTFP 1.4 project, open its overview and choose **Review Lite copy…**. If a conversion would lose extra tracks, notation, clip MIDI CC or companion documents, the review identifies the affected fields or files. When the score fits Lite, choose a separate `.ostfl.json` destination. To include pending overview edits, save a copy and reopen it before running the review.

Packages default to **Keep project ID**. To share just the score, choose **Omit project ID in Lite copy** and review again. Studio shows the ID before you choose where to save the file.

For example, to share the notes and chords of a standalone Core 5.4 song while keeping a session note private, open **Song metadata in Lite copy** and select **Omit  description**. The menu lists combinations of the subtitle, description and language tags present in the saved song. It starts at **Keep all song metadata**. Choose **Review Lite copy…** and check the field paths. If anything else would be lost, the review shows where conversion stopped.

Choose **Save score and report (.zip)…**. Unzip the result and open `score.ostfl.json` in Studio. The accompanying `conversion-report.json` lists the omitted fields, byte sizes and SHA-256 hashes of the original score and the Lite file. To make a different choice, reopen the original score.

<a name="editable-sdk-clip"></a>

**Edit the whole song.** Open a Core 5.4 or candidate 6 score or project. In the overview, choose **Score copy format → Editable arrangement (Core 5.2)**, then **Save score copy…**. Open the new file to edit its tracks together in the arrangement and piano roll. The copy includes the score's lyrics, tempo, chords, MIDI events, take groups and supported edits staged in the overview. A candidate score also offers **Exchange score (Core 5.4)** when the SDK can reconstruct the original candidate exactly.

This workflow requires Python 3.11 or later. A standalone score copy contains the musical score. Use **Save project copy…** to keep mixer settings, audio and other project documents together. Studio checks that the editable copy opens before writing it and reports incompatible content. If the score refers to package-bound material, keep it in its project. For a standalone score with a relative resource path, save the copy in the original folder.

**Edit a clip from a 5.4 or candidate 6.0 score.** Open the score or project, choose **Clip and note timeline**, select a track and an individual pitched MIDI clip, then choose **Save editable clip…**. Open the resulting `.ostf` to move or resize its notes in the normal piano roll. The clip keeps its score position, tempo, harmony and saved MIDI events. You can extract an inactive take this way and audition it on its own. The new file contains the saved notes of that clip. Pending overview edits, other tracks, lyrics, take groups and audio assets stay in the original document.

**Check a saved MIDI take.** In a standalone score overview, choose **Check MIDI takes…**. For a project, open **Audio model and comps…**. The report shows the SDK diagnostic code and field path for each finding. For example, a missing selected comp points to `/takeGroups/0/activeCompId`. An intentionally silent comp is valid. These checks use Python 3.11 or later.

For a fixed 5.4 score or OSTFP 1.4 project, the same report also lists the public SDK's candidate migration blockers. A package finding can include both the member path and the field inside it. This check is read-only.

<a id="sdk-expression-dsp"></a>

### Read an Expression lane or render a Portable DSP graph

In the development build, open an OSTFP with **File → Open** and choose **Expression and Portable DSP** in the overview. The window lists the lanes and graphs in the project. If prompted, choose a Python 3.11 or newer executable.

- **Read a curve.** Select `energy.main` in the Expression example. Enter Source Tick `15360` and choose **Read lane value** to see normalized energy `0.5`. At the end tick `61440` the window reports that the position is outside the lane. Use ticks from the start of the score. [Expression example](../../tests/fixtures/sdk/03-musical-expression.ostfp)
- **Render a WAV.** Select `delayed-inversion` in the delay example and choose **Include the graph tail**. Click **Render a WAV…**, select a 48 kHz stereo WAV and choose the output path. This graph multiplies amplitude by −2 and delays both channels by two frames. **Input duration only** trims the result to the input length. Studio writes a separate 32-bit float WAV. [Delay example](../../tests/fixtures/sdk/serial-delay.ostfp)

The input must match the graph's sample rate and channel count. The offline renderer supports static gain and integer-frame delay chains, preserves raw output alignment and writes samples at their rendered level.

**Preview a note velocity.** Open the Expression example above, select `velocity.main` under **Velocity interpretation** and click **Preview note velocity**. The first note has a saved velocity of 80. The energy curve suggests 60. Try `velocity.conflict` to see `priority-tie` when equally ranked lanes disagree. Previewing a suggestion leaves the saved performance intact.

**Hear the proposed velocity in your arrangement.** First open an editable song with a pitched MIDI track, then open the Expression example through **File → Open** and preview `velocity.main`. Choose **Place interpreted clip...**, select a destination track, and choose **End of song** or **Playhead**. **Place clip** adds a copy of the phrase. Play it to hear the first note at 60 and the remaining notes at their authored velocities. **Edit → Undo** removes the phrase and **Redo** restores it. Save the song to keep the new clip. Selecting another interpretation clears the previous proposal. A tied or protected mapping cannot be placed.

In a generation job, **Expression and Portable DSP** opens the verified output directly. After comparing saved edits, this button opens the reconciled output. Use **Read lane value** to inspect the curve or **Render a WAV...** to hear a supported DSP graph. The merged sample includes production metadata that requires separate review before a velocity can be proposed.

<a id="sdk-stored-render"></a>

### Compare two stored renders

1. Open the [retained-render example](../../tests/fixtures/sdk/05-dsp-fallback.ostfp) through **File → Open**. In the overview choose **Expression and Portable DSP**. Select `retained-alternative` under **Stored render alternative**.
2. Choose **Compare stored WAV…** and select a second OSTFP. To try a known match, choose a renamed copy of the example. Studio finds the same alternative, device and graph IDs, then shows both asset IDs and SHA-256 fingerprints. A change to a WAV header can also produce a difference even when the two files sound alike.
3. Choose **Save stored WAV…** to listen in your audio editor. The file contains the original bytes from the open project. The selector lists alternatives with a verified embedded WAV binding. This workflow supports OSTFP 1.4 and 2.0 and compares only the chosen WAV. It leaves the project's playback selection intact.

<a id="sdk-external-asset"></a>

### Check a file delivered separately

1. Save the [example project](../../examples/score-interchange/external-reference.ostfp) and its [reference WAV](../../tests/fixtures/sdk/pcm/reference.wav). In Studio, use **File → Open** to open the project.
2. In the overview, choose **Verify project resources…**. Select `reference.wav` under **External asset**, then choose **Check local file…** and pick the WAV. Studio shows the filename, **Match**, and its SHA-256 fingerprint. A renamed copy with the same contents also matches.
3. Select a file with different contents to see **Mismatch**. For a declaration without a fingerprint, Studio shows **No reference hash in project** alongside the fingerprint of the file you chose.

Studio checks up to 64 MiB per file on your computer. Downloading an asset and importing it onto a track are separate operations.

<a id="sdk-resource-comparison"></a>

### Check whether packaged resources match

In the development build, open the [Reproducibility example](../../tests/fixtures/sdk/09-reproducibility.ostfp) and choose **Verify project resources…** in the overview. Select `different-stored-bytes`, click **Verify and save report…**, and choose a JSON filename. The result is **Mismatch**. Select `same-json-values` and save a second report. The result is **Match**. The two files store different bytes and represent the same JSON value.

Each saved Reproducibility report retains the original observations and adds one measurement with its criterion, resource IDs, environment and UTC time. This operation supports unconditional byte and JSON equality claims for local resources in OSTFP 1.4.

### Save a copy with a subtitle

To edit a Core 5.4 or 6.0 subtitle, open the file, enter the text in **Song subtitle for copy** and choose **Save score copy…** or **Save project copy…**. Clear an existing subtitle to remove it from the copy. You can change the title and subtitle in the same save.

<a id="sdk-pcm-evidence"></a>

### Compare actual WAV samples

1. Download the three files in the [example folder](../../tests/fixtures/sdk/pcm). In the development build, use **File → Open** to open `two-frames.ostfp`. In the overview, choose **Verify project resources… → Compare WAV evidence…**.
2. Use **Choose profile…** to open `profile.json`. Select the `measured-peak` observation and click **Compare samples**. When Studio asks for resource `reference-b`, choose `reference.wav`. The project already contains the other WAV.
3. The example has two stereo frames at 48 kHz. The maximum absolute error is **0.5**, exactly the allowed tolerance. Choose `measured-rms` and the same WAV to see a root-mean-square error of **about 0.354**, exceeding its tolerance of 0.25. Both values use normalized amplitude. The display shows the computed and reported decisions together.

If the verified operands differ in sample rate, channel count or compared frame count, **Save audit…** exports a record of the incompatibility. To check a received audit, select its observation, choose **Verify audit…** and supply any requested external resources. Studio verifies the report, the selected evidence bytes, their origin inside or outside the project, and the archive identity when the audit includes one. Sample comparison currently supports signed 16-bit PCM WAV evidence referenced by an OSTFP 1.4 Reproducibility report.

<a id="sdk-file-exchange"></a>

### Exchange individual project files

Open a standalone `.ostf` with **File → Open**, then choose **Create project from score…** in the overview. Save to a destination ending in `.ostfp`. Core 5.4 produces OSTFP 1.4 and Core 6.0 produces OSTFP 2.0. Each new project has its own ID. Pending overview edits are included. Without edits, the embedded score is byte-for-byte identical to the original. Supply any separately referenced media to your collaborator as well.

In the development build, use **File → Open** with a self-contained OSTFP 1.4 project. Choose **Project exchange…** in the overview. If prompted, select a Python 3.11 or later executable.

Choose **Exchange contents** before sending anything. **Full project** is selected when you open the window. Choose **Musical snapshot** to share the score, its supported musical documents and assets while omitting generation and verification history. Review the member list. **Save musical snapshot…** saves a separate `.ostfp` you can send directly. If Studio reports an unsupported document or dependency, review the diagnostic before choosing what to share.

For a collaborator who only needs one file, keep the same scope when saving the inventory and answering requests, then follow these steps.

1. The sender chooses **Save inventory…** and shares the JSON file. It contains the project manifest, member names, sizes and hashes. The WAV itself is sent in a later step.
2. The recipient opens that JSON in Studio, picks a member and chooses **Save range request…**. The start is zero-based. For a file larger than 1 MiB, saving a request fills in the start and size of the next range. Keep each request and send a copy to the sender. Studio supports members up to 64 MiB.
3. In the original project's exchange window, the sender selects the member, chooses **Answer request…** and opens the request. Review the member, offset and byte count in the Save dialog, then share the resulting reply.
4. To **Recover member…**, select the same member in the inventory, then select its original requests and their replies together. They may be in any order. Studio offers to save the recovered file once the ranges cover it and its length and SHA-256 match the inventory.

Each person chooses how to deliver the files. Projects with unresolved external dependencies cannot publish a full inventory here.

<a id="sdk-edit-proposal"></a>

### Send and review an edit proposal

For a first example, open a self-contained OSTFP 1.4, edit the song title in its overview and choose **Save project copy…**. Keep the original and the edited file. These operations use Python 3.11 or later.

1. In the **original** project's overview, choose **Project exchange… → Create an edit proposal…**. Leave **Proposed change** on **Song title** and select the edited project. The SDK allows the score title and its revision ID to change. Check the two titles and choose **Save proposal…**.
2. For an edit to other fields or assets, select **Use an SDK intent file**. Choose the edited project, then the intent JSON. It names the files, operations, allowed JSON pointers and protected pointers. Give a new proposal its own message, transaction, idempotency and proposal IDs. [Official example intent](https://github.com/yoh-nak/Open-Song-Timeline-Format/blob/7aac15d11471654845186ab3830cb9fe0d4028d7/examples/sdk/score-proposal-intent.json)
3. Send the proposal JSON and the edited musical snapshot to your collaborator. They also need the matching original for verification. **File → Open** on the JSON displays the declared change. **Verify against two projects…** asks for the original first, then the edited copy. Studio checks their inventories, member bytes and document scopes.
4. After verification, **Save verified project copy…** writes the edited musical snapshot to a separate OSTFP. Open that copy to listen. If the project identities or edit scope differ, Studio displays the diagnostic.
5. Choose **Approve locally** to record your decision under your computer account. When you reopen a previously approved proposal, choose **Verify against two projects…** and **Approve locally** again to renew approval against the files you have now. **Discard locally** permanently closes the local decision for that proposal after confirmation. You can still inspect it and save a verified listening copy. To submit a revision after discard, the sender creates a new proposal with fresh identifiers. Your open song changes only when you explicitly open another project.

6. To send your decision back, choose **Save status reply…** after approval or discard. Share that JSON with the person who sent the proposal. You can save a discard reply again when you reopen the proposal. For an approval reply, verify and approve again after reopening.
7. As the sender, open the reply with **File → Open**, then **Match original proposal…** and select the proposal JSON you sent. Studio matches the transaction ID and the SHA-256 of the proposal. To follow up, use **Compare another reply…** for the same reviewer's next reply. Studio keeps the latest consistent state in this window, even if a reply arrives late. The sender of the file is identified through your own sharing channel. Opening a reply only displays the other person's decision.

<a id="sdk-project-history"></a>

**Recover an earlier project.** Open a candidate OSTFP 2.0 project and choose **Project history…**. Each entry shows its ID, package version and size. Select an entry and choose **Restore a copy…** to recover the exact stored ZIP, including its score, mixer and embedded assets. **Migration source** identifies the project from before the format migration. Recovery supports stored OSTFP 1.4, 2.0 draft 1 and 2.0 candidate projects.

To keep a restore point, choose **Save checkpoint copy…** and give the new project a filename. Reopen that copy to find the checkpoint. It captures the project as opened. To include pending edits, save the edited project first and open it. Projects containing embedded evidence show the affected roles and offer **Reissue and save checkpoint…**. Restoring that point also recovers the original evidence. History operations require Python 3.11 or later.

<a name="saved-audio-comp"></a>

For candidate projects with active generation evidence, the history window checks the input and its resource dependencies locally. It shows the context ID, path and SHA-256, or the SDK diagnostic if verification fails.

**Compare saved audio comps in the development build.** Open an OSTFP and choose **Audio model and comps…** in the overview. Choose a performance plan and visit, then **Inspect saved playback** to see which comp each group uses there. A visit can explicitly select silence or choose its own comp. Repeated visits to the same bars can therefore sound different.

For OSTFP 1.4 and 2.0 projects with a Portable DSP render alternative, the report identifies the graph and audio asset, the author's declared relationship and its basis, and how many saved regions select that audio.

**Saved device chains** lists each channel's devices in processing order, with the saved enable and bypass flags.

Enter a visit-relative tick to see its original score position, track realization and active notes. Leave the field blank to inspect the entire visit.

Choose **Mixer and MIDI at this tick** to inspect the channel or send values at that score position. The view shows whether a value is interpolated or held, which output, send and sidechain routes pass signal, and the track, clip, event and bus for earlier MIDI messages whose state the SDK could not restore. Each list shows up to 64 rows and reports any additional rows. This view is read-only.

For an OSTFP 1.4 or a candidate OSTFP 2.0 with existing audio comps, choose **Select comp for project copy…**, open the group and choose a comp or **No active comp**. Review the selection and choose **Save project copy…** in the overview. The original and its per-visit choices are preserved. If saved renders depend on the change, the review lists their region references. OSTFP 1.4 retains those renders and blocks the change. Candidate 2.0 can retire eligible renders and inactive outputs after confirmation and retains the preceding package in the copy’s history. The SDK reports dependencies it cannot safely update. Reopen the copy to inspect its saved playback.

The same package report includes **MIDI velocity edit check**. Before editing a take’s dynamics, check whether the SDK requires review of an expression, production or DSP document. Each affected member is listed with the reason. A standalone score copy is available when you only need the musical score.

<a id="visit-midi-setup"></a>

**Set up an instrument before a visit.** Enter visit tick **0** and click **Inspect saved playback**. When the score specifies MIDI setup at the start of the run, choose a **Logical MIDI bus**. The list shows the messages in send order, the bank active at each program change and the resulting parameter values. For example, a later CC 0 can prepare the next bank while the current program continues sounding.

Choose **Save setup MIDI…** for a one-track MIDI file with all messages at tick zero. In standalone Studio, stop playback and recording, then choose **Send setup to output…** and select the physical port. Select the appropriate bus for each external instrument. A missing bank component uses the receiving instrument's current state. At a later tick the inspector gives the visit tick where the run begins. It reports earlier events separately, and disables output for a bus whose route or event order cannot be established.

To make a titled copy, enter the new name in **Song title for score copy**, choose **Save score copy…**, and select a different .ostf file. Open the copy to check its new title. This also works on the score inside a package. Select **Save project copy…** to keep supported production documents and assets together in an OSTFP. An unchanged package copy preserves the original archive byte for byte. Some companions require separate review. If the SDK declines the edit, the overview displays its reason and keeps your pending changes.

On tracks with takes, choose the **Take** or **Comp output** above the event list before changing a velocity. Editing an inactive comp preserves the active comp selection and its linked source notes.

To bring a chorus up, change **Selected note** to the chorus in the velocity target menu. Check the note count, enter a signed offset such as **+8** and choose **Apply offset**. Choose a chord and apply **−3** to soften just that chord. Each offset adds to the pending values and stops at 1 or 127. The copy editor uses 64 for notes whose velocity is inherited. **Restore range** returns the visible range to the original file’s values, including inheritance. Track, clip and take selections limit both actions. Notes belong to the range where they start, including pickups from a later clip. Close the timeline and save the copy.

On a direct clip, select a note and choose **Preview note split…** to review the stroke intervals and velocities. **Suggest scales for this clip…** uses the chords in the selected row’s clip. Select **Use in saved copy**, then close the timeline and save the score or project copy. Both operations require their corresponding VST3 and Python 3.11 or later. If Studio cannot locate the tool, scan it in the plug-in browser.

For note dynamics, open **Clip and note timeline**, select a note, set a value from 1 to 127 and click **Set note velocity**. Repeat for other clips or tracks. **Restore note velocity** removes the pending edit for that note, including one whose original velocity was inherited. Close the timeline and save a score or project copy. Studio uses the original track, clip and note IDs. Python 3.11 or later is required for velocity writes and changed project copies. Studio bundles the SDK. If Studio cannot find Python on PATH, it asks you to choose the interpreter on the first write that needs it. You can change it later under **Settings → SDK writer Python…**.

For OSTFP 1.4 with a Core 5.4 score or candidate OSTFP 2.0 with a Core 6 score, choose **Extract score…** to save the original score. When the package includes companion documents, choose **Score** or a document by role and path under **Document to extract**, then choose **Extract document…**. Studio verifies the selected document against the manifest and saves its original bytes, including any vendor-specific fields. Companion extraction requires Python 3.11 or later. Standalone scores up to 4 MiB reopen in the same overview.

The overview also shows up to four section names, the initial key and the first key change with its source tick when present.

Choose **Clip and note timeline** to inspect a track. The clip selector zooms the time axis to that clip and its notes, including pickups. Select a row to see its start and exclusive end in source ticks and in sample frames measured from the beginning of the score. Change the Hz selector to compare rates. A fraction preserves a position between two frames. An outline marks a disabled clip or note. **Unavailable** means the SDK could not resolve the frame position, for example when the initial tempo is missing. Closing the timeline returns to the overview.

![Three notes in the verse receive a velocity offset of +8. The selected note changes from 80 to 88.](../images/sdk-timeline.png)

Try the timeline with the [Musical Expression example](../../tests/fixtures/sdk/03-musical-expression.ostfp).

To reuse a WAV from the package, select its entry under **Embedded audio**, then choose **Extract WAV…** and a destination. Each entry shows the package path. If a document references the asset, its document path and resource ID distinguish that source. Studio verifies the selected reference before writing the original bytes. Try the [Portable DSP example](../../tests/fixtures/sdk/04-portable-dsp.ostfp) and select the source from production.json.

<a name="take-notes"></a>

## Take lanes and notes

The piano roll's **Take** menu opens above its button when space permits. Opening **Takes** from a track's context menu keeps the menu near that track. Lane headings use Take 1, Take 2 and so on. Authored names from a score remain visible on the take clip and in the adoption menu. Use the notebook icon on a take lane to edit its Markdown. The lane displays a preview aligned with the project notes above.

Sections, chords, explicit scale events and audio or MIDI clips show a notebook icon when there is room on the timeline. A filled icon indicates that the object has notes. Narrow clips also offer **Clip notes** in the context menu. Save as OSTFP to keep these notes with the project. The song memo uses Production Session notes, and the attached memos use Studio's Production host extension.

Choose **View → Show take lanes** to fold the alternate performances and reclaim their space. Turn it on again to compare them. **Project notes** at the top left shows a scrollable Markdown preview. Select the notebook icon to open a resizable window with the editor on the left and live preview on the right. Use `- [ ]` for an open task and `- [x]` for a completed task. Click a checkbox in either preview to update the source text. The dark field beside a take shows its listening notes. Its right-hand heading identifies the performance. When different sections share the same row, use that heading to choose the section. Save as **OSTFP** to keep the notes with the project.

Open the mixer button on the top row of a track and use **IN** to select the recording source. On MIDI tracks, **VEL** shows the note-on velocity (1–127). On audio tracks, adjust the recording gain in the top row. Mixing view places input level next to gain and track output below. Recording view gives the full lower meter to the input.

![Recording gain and input level above the track output meter](../images/recording-input-strip.png)

![Compact Project Notes preview with checkable tasks](../images/project-notes.png)

In the expanded window, use **Open** to read a Markdown or plain-text file into the current project's notes. **Save** writes to that file, and **Save As** creates a separate `.md` or `.txt` file in UTF-8. Use **Edit**, **Split** or **Preview** to change the layout. The preview supports checklists, headings, tables, links, and images stored alongside the opened file. Use **Find** to search and replace text, including with a regular expression. The **Lines**, **Wrap** and zoom icons adjust the editor display.

The **File**, **Edit** and **View** menus provide file commands, clipboard and undo operations, and display settings. The icon toolbar opens and saves files, searches, jumps to a heading, and adjusts zoom. Drag the split divider to change the pane widths or double-click it to centre the split. Double-click a table cell in the expanded preview to edit its Markdown. The bottom status bar shows the active file, an asterisk for changes to that file, the cursor position, text counts, and zoom.

Click a web link in the preview to open it in your browser. Inline links, references and bare HTTPS addresses are supported. Links to a heading jump within the preview. Checking a task preserves the preview and editor scroll positions.

![Expanded Markdown editor and live preview](../images/project-notes-editor.png)

In **Copper Mile**, use the headphones on **Original riff** and **Octave accents** to compare the opening guitar takes. Write what you hear in the field beside the corresponding take. The note follows that performance when you adopt another take. Hiding the lanes also hides their notes.

The project-wide note uses the standard OSTFP Production Session `notes` field. Individual take notes use Studio’s host extension in the Production companion. A standalone OSTF score carries the music. If an imported package has no writable Production companion and opens as protected, both note fields are read-only.

![The compact mixer for a MIDI track, with input and output selectors above the fader and send](../images/track-mixer-module.png)

## Edit a vocal line against another part

1. Open **Paper Lantern Replies** in Public Alpha 4 and select a **Lead Vocal** clip. Use **First lyric** to jump to the vocal entrance.
2. Turn on **Overlay vocal parts**. The other voices appear as outlines in their track colours. Note edits act on the selected voice. Select a **Backing Vocal Harmony** clip to edit the harmony instead.
3. Select a note and choose **Enter pronunciation**. Type its reading and press **Enter** or **Tab** to save and advance. **Shift+Tab** saves and goes back. The arrow buttons do the same. **Esc** discards the current uncommitted reading. Existing written lyrics stay in the score.
4. Click a note's position in the **Vocal expression** row to set its delivery and strength. **Fall** lowers the pitch at the end of the note. **Accent** boosts the attack. Play the part with **OSTF Formant Singer** to hear the result. Choose **Fall depth** or **Accent strength** in the lower parameter lane to adjust individual notes by dragging points.

On **Lead Vocal** in **Paper Lantern Replies**, compare the words in **Display lyrics** with the syllables assigned to individual notes in **Pronunciation**.

![Display lyrics / Pronunciation](../images/lyric-header.png)

![Entering a lead vocal reading with the backing vocal overlaid in the piano roll](../images/vocal-piano-edit.png)

## Choose the meters while recording or mixing

Choose **View: recording** to meter the audio input after trim, or **View: mixing** to meter the output after the track fader. **Spectrum** opens by default. Choose **Spectrogram** to see how the frequency balance changes over time, or **VU** for analogue needles. The peak bars show brief transients in all three views. The arrangement and mixer remember their choices separately.

In **Blue Hour Waltz (Shared GM)**, seven MIDI parts drive one instrument. On **Ride and Brushes**, **VEL** shows how hard each note is played on channel 10, and the arrow points to **Acoustic Piano Comp**, where the combined stereo output is metered. Start at bar 9 to hear the drums enter. The **Room** return shows the audio it receives from sends. To see the audio spectrum of each instrument separately, open [Blue Hour Waltz with individual instruments](../../examples/demo-songs/blue-hour-waltz.ostfp).

Open the mixer button on a track for its output, pan, sends and fader. With eight returns the popup fits all eight send controls in two rows.

![All eight return sends in the compact channel strip](../images/eight-sends.png)

<a name="master-analysis"></a>

### Read the master

Use the selector inside the master strip to change its display independently of the other channels. **Overview** brings the readings together. **Spectrum** shows the current balance and its peak-hold trace above a scrolling spectrogram. The newest readings enter at the bottom. **Loudness** shows momentary, short-term and integrated LUFS and the last minute of short-term readings. Pick a reference to see how far the integrated level is from it. **Stereo** shows phase, left/right waveforms and mid/side levels. Freeze holds the display while playback continues.

![Master spectrum, peak hold and frequency history with a test signal](../images/master-spectrum.png)
![Master loudness history and reference with a test signal](../images/master-loudness.png)
![Master stereo display with a test signal](../images/master-stereo.png)

## Edit recorded MIDI expression

Open **File → Demo songs → Blue Hour Waltz (Shared GM / CC Expression)** in Public Alpha 4. The first eight bars are a piano introduction in 3/4. **Acoustic Piano Comp** plays 24 expression changes on MIDI channel 2. The steps over the MIDI clips show where CC11 changes. The dots below the piano roll represent the same events.

![Recorded CC11 over the piano clips and in the piano-roll editor](../images/cc-expression.png)

Click **Overlay** beside the track mixer button. Choose velocity, an individual recorded CC, all CCs, aftertouch, pitch bend, volume, pan or **All**. **CC 7** and **CC 10** show MIDI messages. **Volume** shows the channel fader setting and **Pan** shows its position and any authored pan envelope. Choose a recorded controller in the piano roll to edit its points. The separate **Record MIDI performance** menu controls what an armed track writes during recording. Choose **Expression only** to add a controller pass over existing notes. Track fader and mixer pan automation remain separate.

In the piano roll, select a phrase and press **Ctrl+D** (Windows) or **Cmd+D** (Mac) to repeat it after its last note. The copy keeps the original spacing and velocities. In Arrangement, **Shift-click a take** to adopt it directly. Undo restores the previous take.

To move a group of clips, Ctrl/Cmd-click the clips you want and drag the body of any selected clip horizontally on its own track. Their spacing and tracks stay together. Shift-clicking track headers selects the range in the visible track order.

### Find instruments and effects in the browser

In the plug-in browser, select **OSTF Studio** as manufacturer. Choose **Inst** to find **Asterism**, **AN Synth** (analog), **WT Synth** (wavetable), **FM Synth**, and **PM Synth Guitar / Organ / Piano** (physical modeling). Choose a Lead or Pad preset inside Asterism. For the premium reverb, select **FX**, search for **Visual Reverb**, and drag it onto the track. The standard reverb is **Core Reverb**.

![Asterism and the three physical models in the instrument list](../images/flagship-browser.png)

![Visual Reverb in the effects search](../images/visual-reverb-browser.png)

## Add or remove Windows plug-ins individually

Install at least one shared VST3 using the Public Alpha 4 installer. Open **Control Panel → Programs and Features → OSTF Studio VST3 Plug-ins → Change** or search Start for **Manage OSTF Studio plug-ins**. Check the devices to keep or install. Clear the devices to remove, then finish the wizard. Open the same manager to reinstall any of them. Close a DAW that has a device loaded before removing it.

When upgrading an older installation, run the new Setup once with the devices you want to manage. Setup adds those devices, and the management window remembers them individually. A newly added Studio-dependent tool also requires the Studio application. Use the full Setup for that combination. Portable copies are independent. On macOS each device is a separate bundle in /Library/Audio/Plug-Ins/VST3. Move the desired bundle to the Trash in Finder or use **Customize** in the package installer to add it again.

<a name="studio-vst3"></a>

## Play a song inside your usual DAW

If you work in Ableton Live, Cubase or another VST3 host, load **OSTF Studio** as an instrument on a track in that DAW. You can edit the score inside Studio and record or mix the rest of the production in your host.

1. **Install the workstation instrument.** In the Windows Public Alpha 4 installer, all components start selected. Choose **Studio VST3 for another DAW** for the workstation and the instruments and effects used in the demo. The individual workstation checkbox is **OSTF Studio (VST3)**.
2. **Create an instrument track.** Rescan VST3s in your host and search for **OSTF Studio** in its instrument browser. In Ableton Live, drag it from the browser to a MIDI track. In Cubase, open **Add Track → Instrument** and select it as the instrument. [Ableton VST3 setup](https://help.ableton.com/hc/en-us/articles/209071729-Using-VST-plug-ins-on-Windows) · [Cubase instrument tracks](https://www.steinberg.help/r/cubase-pro/16.0/en/cubase_nuendo/topics/tracks_about/tracks_about_add_track_instrument_settings_r.html)
3. **Open the song inside the plug-in.** Choose **File → Demo songs → Paper Lantern Replies**, or open your own `.ostfp` project or `.ostf` score.
4. **Start your DAW at the beginning.** Enable **Follow DAW transport** at the top left of the plug-in. Studio sends a stereo mix to the host track. The lead vocal enters at bar 5. To audition with Studio’s own transport, turn follow off.

![Hosted workstation with the DAW transport follow switch above the Studio transport, arrangement and piano roll](../images/plugins/ostf-studio.png)

The plug-in follows the host’s play, stop and time position. Studio reads tempo changes from the OSTF score. To line up bars with other tracks, match the host tempo map to the song. This demo starts at **78 BPM in 4/4**.

## Edit a global lane boundary

Split a section, chord, key, scale or meter interval to expose a triangular handle. Drag it with the pointer or scissors tool. Sections and meters snap to bars, keys to beats, and chords and scales to half beats.

Use **Remove boundary / join clips** beside the scissors, right-click a boundary, or select it and press Delete. Clicking inside a global interval with the tool highlights its following boundary. All three gestures ask which side to keep. Choose **Keep earlier value** or **Keep later value**. For example, keeping the later value at a 4/4 to 3/4 boundary extends 3/4 into the preceding interval. Notes retain their tick positions and lengths. Audio placement and tempo events stay in place. The musical bar and beat count changes. Undo restores the boundary. Pasting into an existing section, chord, key, scale or meter interval replaces its value and keeps its two edges.

<a name="scale-assignment"></a>

## Assign a scale to the project

In Public Alpha 2, load **OSTF Scale Editor** on an instrument track **inside OSTF Studio**. In another DAW, load **OSTF Studio (VST3)** first and open the project there. Choose a chord in the left pane, audition candidates, then choose **Set scale**. The check mark and scale name show the assignment for the selected target. **Harmony** updates Studio’s global scale lane. A pitched track receives its own scale direction. Save the project in Studio or in the DAW containing it.

In Public Alpha 4, open **wrench → OSTF Scale Editor** on a MIDI track to audition through its assigned instrument. For shared harmony you can also open it from the wrench in the top-left project panel.

For a quick suggestion, right-click the **Scale** lane at the bar you want and choose **Suggest scales for this bar…**. Review the tonic, intervals and tick range for each placement, then choose **Apply**. A chord crossing the bar line contributes only the portion inside the bar. Existing scales are kept. Use **Undo** to remove all additions from that review in one step. If Studio cannot find the device, scan the installed Scale Editor VST3 in the plug-in browser.

<a id="sdk-tools"></a>

**Use another SDK tool.** In an editable project, select a bar on the global timeline or select notes in the current take’s piano roll. Right-click the scanned VST3 in the plug-in browser and choose **Suggest scales for this bar…**, **Suggest velocities for selected notes…** or **Suggest splits for selected notes…**. With no global selection, the scale command uses the bar at the cursor. Studio checks whether the plug-in supports the requested operation. An assigned, enabled instance supplies its current settings. A device used directly from the browser starts with its defaults.

The split review lists the total strokes and examples of start tick, end tick and velocity. Apply uses the reviewed intervals in the current take. Changing the take or selection requires another review.

The velocity review shows the changed-note count and up to eight before-and-after examples. Choose **Apply** to commit the reviewed changes together, or **Cancel** to keep the performance. If you change the selection or edit the song, request a fresh preview. One **Undo** restores the previous values.

If you choose the DAW installer preset, also select **OSTF Scale Editor** under **Composition**.

Choose the section in the header, then click **Play section**, or use **Play song** to start from the beginning. The header shows the sounding scale. A completely unassigned range plays suggested scales. A gap between saved assignments stays silent. In Public Alpha 2, to check the audio route, select the reference tone or an instrument in the header and play a test note.

![Scale Editor showing the Neon Platforms chord list, comparison cards and audition controls](../images/plugins/ostf-scale-editor.png)

## Start in standalone Studio

Open the Studio application, choose your audio output under **Settings**, then choose a project under **File → Demo songs** and press Play. To add devices, scan VST3s in the plug-in browser and drag an instrument or effect to the corresponding mixer slot.

In Public Alpha 4, select **Plug-ins → OSTF Tools** to show devices marked with a blue wrench. In a narrow browser the button reads **Tools**. You can also choose a manufacturer or enter a search term, then drag the tool onto a compatible MIDI track.

<a name="fx-rack"></a>

### Reorder and bypass effects (Public Alpha 4)

Open **FX** on a track to see its signal path from top to bottom. Drag a slot by the left grip to move it. Bypassing a slot lights its amber indicator and changes the button label. A processor with a sidechain input has a key selector on its rack unit.

![Two effects in the track rack with drag handles on the left and sidechain inputs on the right](../images/effect-chain-rack.png)

<a name="track-tools"></a>

### Try a phrase in a different take (Public Alpha 4)

Select a track. In the inspector on the left, use **Add OSTF tool** to add a tool or **Add effect** to insert an effect. Drop Scale Editor on the scale or chord lane, then open it from the wrench in the top-left project panel. The voicing and audio track wrenches list tools compatible with those tracks.

The wrench opens a rack for that track, or for the project when opened from the global timeline. **Add OSTF tool** lists compatible devices. Use **Edit** to open a tool, **Bypass** to suspend it, or drag the left handle to reorder. The saved project restores the slot order.

![Copper Mile · Overdrive Lead · Add OSTF tool](../images/copper-mile-session.png)

1. Open the take you want on a pitched MIDI track with an instrument assigned. Select a phrase in its piano roll.
2. Open **OSTF Motif Expander** from that track’s wrench and capture the selection. Generate a variation and listen to both versions. For an AI variation, the tool window’s title bar gives access to Studio’s shared AI connection.
3. Choose **New take here** to keep both performances at the same position. Their lanes appear below the source track, with **Adopted** on the current performance. To place the phrase later, move the cursor to an empty span on the destination track and take, then choose **Place at cursor**. Use this placement to write a variation of a lyric-linked phrase as MIDI.

![Motif Expander showing the source track, take and bar above the original notes and their variation](../images/plugins/ostf-motif-expander.png)

In Velocity Shaper, choose a section and take, balance its overall level, then shape the entrance and ending. Click a bar number for its rhythmic accent, or select the specific chord change. The prompt guide supplies editable AI examples. Audition the result before applying. Guitar Voicer compares fret positions and Note Split creates repeated notes. [See the tool controls](../plugins/workstations.en.md#ostf-velocity-shaper)

For a harmony part, select root notes and use **Chord Trigger**. For a beat, place the cursor in the destination bar and use **Rhythm Generator** on a pitched or drum track. To tighten an existing performance, select the notes and use **Quantize**. Each tool previews its edits and writes them to the score when you press **Apply**. One Undo reverses the whole edit. [MIDI tool controls](../plugins/workstations.en.md#ostf-chord-trigger)

<a name="velocity"></a>

### Balance a phrase’s dynamics (Public Alpha 4)

To lift quiet notes or tame loud accents, select the phrase in the take you are editing. Open **OSTF Velocity Range** from the track wrench and read the selection. For example, with a floor of 60 and a ceiling of 100, a velocity of 45 rises to 60, 112 falls to 100, and 80 stays at 80.

Review the change count, then press **Apply**. One Undo restores the original values. For uniform hits, set the start velocity in the piano roll and press **Fixed**. For a crescendo across a section, shape its entry and ending with [Velocity Shaper](../plugins/workstations.en.md#ostf-velocity-shaper).

![Velocity Range’s floor, ceiling and curve mapping played velocities to edited values](../images/plugins/ostf-velocity-range.png)

### Arrangement and mixer

Use **File** to create, open and save OSTF and OSTFP documents, or open a bundled demo. Use **Convert** for DAWproject, media transcription, MIDI, audio, score formats and printing. **Edit** contains song information, transposition and tempo. **Settings** contains generation services and AI connections.

Use **Go to global timeline** in the global lanes menu to return to the top of the arrangement. Turning a global lane back on brings it into view. **Clip memo buttons** next to the chord and scale fit controls shows or hides MIDI and audio clip memo icons.

The section, chord, key and scale lanes apply across tracks. Select a MIDI clip to open the piano roll below the arrangement. Drag a note to change its pitch or start time. For audio clips, the lower editor shows the waveform and detected pitches.

![Arrangement view with chord regions above the piano roll](../images/arrangement-piano.png)

Use **M** to mute a mixer strip and **S** to solo it. To play a track from a keyboard, select its **IN** source and arm it with **R**. The illustrated guide lists the instruments you can put on a track and the effects you can insert after them. [Browse the plug-ins](../plugins/en.md)

### Edit audio timing and pitch

On an audio clip, double-click the upper waveform to add a warp marker and drag sideways to change its timing. Select a detected note below the waveform, then drag vertically or use the semitone buttons. **Reset pitch** restores that note. Pitch edits apply to the selected clip. **Link aligned stems** shares timing edits with matching clips.

<a name="chord-roll"></a>

### Edit a chord voicing

Open **File → Demo songs → Blue Hour Waltz**. In Arrangement, click the first **Dm7** in the **Chord** lane. Drag the highest note up one semitone in the piano roll. The chord keeps its start and duration. Drag a velocity handle at the bottom to change the loudness of one note.

In this example the voicing’s fit drops from **100%** to **75%**. **Fit across tracks** on the left stays at **97%** because it measures the performed parts. Use Undo to restore the original voicing.

![Dm7 voices by colour in the piano roll and fit across tracks on the left](../images/chord-voicing.png)

<a name="timeline-edit"></a>

### Enter a chord or scale

Select a region in the **Chord** lane and click **Edit value...** on the left. Choose its root, quality and optional bass note. Click the **Scale** lane at the same position to edit the scale instead. Choose a tonic and preset, then apply it. When a saved scale spans several chords, use **This chord only** to change one chord while preserving the rest.

![Chord lane editor showing the selected Am9 chord, its root, quality and bass selectors](../images/chord-lane.png)

![Scale lane editor with tonic, preset and semitone intervals ready to apply](../images/scale-lane.png)

![Global timeline with separate Chord, Key and Scale rows, including an unassigned scale interval](../images/global-scale.png)

| Lane | Where a shared boundary snaps |
| --- | --- |
| Section and meter | Bar line |
| Key | Beat |
| Chord and scale | Half beat |

Split a region with the scissors, turn the scissors off, then drag the shared edge left or right. The adjoining regions resize together. To add time, right-click a global lane and choose the number of bars to insert before the clicked bar. Split a repeating MIDI clip first if the insertion falls inside it. Bar insertion is restricted for scores with authored notation or musical time maps.

Select an arrangement clip and press **Ctrl+A** (**⌘A** on Mac) to select all clips. To move a selection together, right-click it and choose the command to move it to the cursor. Relative spacing is preserved, including the takes and comp ranges of a selected take group.

<a name="drum-loop"></a>

### Set a drum loop on the ruler

In the drum step editor, drag across the bar ruler to mark the range. Drag the left handle to change the first bar or the right handle to change the last. Check **Loop** and the displayed range. Zoom out in the piano roll to see more bars on the shared time axis.

![Step editor bar ruler and loop handles above kick and snare hits](../images/drum-steps.png)

### Compare takes in Live Session

**Compare guitar takes.** Open **File → Demo songs → Copper Mile**. In **Riff Intro**, the **Overdrive Lead** track has two lanes. Click a lane and open **Adopt take** to switch between **Original riff** and **Octave accents**. The latter lifts selected notes an octave and uses shorter releases. The adopted take appears first. Both lanes follow the parent track height, pitch scale and overlay selection. Click the headphones in a take to loop that passage with the arrangement. Click the other take to switch at the current position, or click the lit headphones to stop. Right-click an alternative and choose **Move to top of alternatives** to keep it close. The guitar belongs to the arrangement. The Lead Vocal sings the Japanese lyrics from the verse.

In Live Session, find **Riff Intro × Overdrive Lead**. **T1/2** means the first of two performances. Hover for the name, use **Audition take** to pick the alternative and press the cell’s play button to listen. **Adopt take** commits the choice to the arrangement. The opening Warm Electric Piano part in **Paper Lantern Replies** offers the same comparison with chords.

![Two guitar takes under Overdrive Lead in the opening of Copper Mile](../images/copper-mile-takes.png)

[See the same two takes in Live Session](../images/copper-mile-session.png)

Rows are song sections and columns are tracks. Pick MIDI takes for a section, set its play count and add the combination to the queue. Performers can follow the chord display above the grid. Adopting a take updates the arrangement for the same song.

![Live Session with chord display, section queue, track grid and piano roll](../images/ostf-studio-live-session.png)

<a name="score-piano"></a>

### Read and print a part

Use the lead sheet to read chords and lyrics, or select a track in the score view to read its part. Open **Print preview**, choose the paper, margins, page breaks and stored credits to show, then select **Save PDF**.

![Paper Lantern Replies part showing bar numbers, chord symbols and staff notation](../images/score-view.png)

Open **Score** and click **Piano Roll** in the top toolbar. Picking a part in the score updates the editor below it. Move or draw a note in the piano roll to update the staff. Click **Piano Roll** again for a full-height score.

![The same part open in the score above and the editable piano roll below](../images/score-piano.png)

## Choose a save format

| What you want to keep | Where to save |
| --- | --- |
| The session in your usual DAW | Save the **host DAW project**. It stores Studio’s song and device state with the plug-in instance. |
| A Studio production to reopen or move | Save an **OSTFP project** from Studio. The destination computer also needs the VST3s and any external sound libraries used by the project. |
| The musical score to exchange with another tool | Save an **OSTF score** in Studio. This includes the scales you assigned in Scale Editor. |

## If you hear silence

- **Studio is missing from the instrument browser.** Check that your build includes **OSTF Studio (VST3)**. Windows Setup installs it under `C:\Program Files\Common Files\VST3\OSTF Studio`. Enable the system VST3 folder in the host and rescan.
- **The song position does not move.** Return the DAW to the song start and check **Follow DAW transport** and the host Play button.
- **The timeline moves but the track is silent.** Check instrument assignments in Studio, then the Studio master meter and the host track’s stereo output in order. Install the demo’s instruments and effects on the same computer.

<a name="track-freeze"></a>

## Freeze and unfreeze tracks

1. Stop playback. Right-click a track header in Arrangement or Mixer and choose **Freeze track**.
2. When rendering finishes, the Arrangement track name starts with **[Frozen]**. Choose **Unfreeze track** from the same menu to resume processing the original instrument and inserts.
3. In the Arrangement header, use the snowflake on an individual track to freeze or unfreeze it. The main toolbar has separate **Freeze all tracks** and **Unfreeze all tracks** icons. Both commands are also available in the **Track** menu.

The toolbar reports preparation, completion, and why a command is unavailable. If Studio reports that the cache limit has been reached, freeze a smaller selection or unfreeze tracks to free capacity.

In the mixer toolbar, **Output strips** controls the visibility of Buses, Returns and Cue separately. The Master remains visible and hidden strips continue to process audio. **Settings → Plug-ins → Plug-in scan folders** shows the platform's standard locations. Use **Save and scan** for the configured roots, **Scan selected folder** for one added root, or **Scan local drives** to search fixed local storage. Registered Audio Units are included in the standard macOS scan. The OSTF Tools draft roots are searched for descriptor files as discovery candidates.

During normal Arrangement playback, Studio reuses temporary audio from the instrument and track inserts. Volume, pan, mute, solo, sends and output routing remain adjustable. Tracks sharing an instrument freeze together. Batch freeze skips external MIDI, tracks involved in sidechaining, and MIDI tracks without a playable instrument.

Notes, takes and audio clips stay in the project. Freeze lasts for the open session and clears when the song is reopened or source material or plug-in routing changes. Editing the source during frozen playback also stops playback. Recording, take audition, Live Session and export use the original processing path.

![Two audio tracks marked Frozen in the Arrangement view](../images/track-freeze-development.png)

<a name="audio-export"></a>

## Export audio and bounce a track

Choose **Convert → Export mix as audio** to render the arrangement from its beginning. Choose a format, sample rate and bit depth or encoding rate. **Effect tail after song end** keeps up to 30 seconds of reverb and delay. The stereo file includes track inserts, buses, returns and the master. Record an external MIDI instrument to an audio track before exporting its sound.

WAV supports 16/24-bit PCM and 32-bit float. AIFF and FLAC offer 16/24-bit PCM. Ogg Vorbis and Opus offer encoding quality choices. Windows uses Media Foundation for MP3 and AAC (.m4a). macOS uses the system AAC converter and offers MP3 when LAME is installed in a standard Homebrew location.

Click a track name, then Ctrl-click (Command-click on macOS) other track names. Shift-click selects a contiguous range. Right-click a selected header and choose **Bounce tracks to one audio track**. The number beside the command is the number of source tracks. The piano roll keeps its editing focus while you extend the selection. A single source prints its instrument and inserts before its fader. Multiple sources are summed with their strip levels and pan before bus and master processing.

To render an excerpt, select the clip in the arrangement and right-click it. Ctrl/Cmd-click additional clips to select passages across tracks. The new audio starts at the earliest selected clip and ends at the last selected clip boundary. Gaps keep their original duration. The new 48 kHz, 24-bit track starts muted. Save the project as OSTFP to keep its audio.

## Mixer, song information and AI prompts

Open **Mixer** to see the track instruments, inserts, sends, output routing and master. Set the input and arm each track you want to play or record.

![Studio mixer with the track faders, sends and output meters](../images/mixer.png)

**Public Alpha 4.** The arrangement shows a knob and number for each configured return. Match the number to the mixer return strip to see its name and the send percentage. Each mixer track has separate full-width input and output selectors. MIDI Capture sits below the routes on MIDI tracks.

![Full-width input and output selectors, with MIDI Capture below](../images/mixer-routing.png)

Open **Details** beside the song information strip to edit the song and its credits. Print preview lets you select which of the stored credits to display.

![Song information and credit settings](../images/song-settings.png)

The toolbar shows the ChatGPT connection status. When working with an external AI, choose the OSTF material to share and review the result before importing it.

[ChatGPT prompt examples](https://github.com/yoh-nak/OSTF-Studio/blob/main/docs/manual/chatgpt-prompts.en.md)

## DAWproject exchange

Choose **Convert → Import DAWproject** or drop a `.dawproject` file onto Studio. Embed the audio when exporting from the source DAW. Studio reads WAV, AIFF and FLAC and converts the latter two to WAV. Studio opens a new editable arrangement. Use **Save as OSTFP** to keep the converted song and its audio together.

Choose **Convert → Export DAWproject** to send the arrangement to another DAW. MIDI parts retain their clip positions, note lengths, channels and velocities. The exchange also carries track names and colours, volume, pan, mute and solo, section markers, meter and stepped tempo changes. Pan automation supports both linear transitions and held values. Imported loops and linked clips become editable clip instances. Audio with Studio pitch, warp or loop edits is rendered into an embedded WAV so the recipient hears those edits.

Assign an instrument to each MIDI track in the receiving DAW. Keep the native project for device states, bus routing, take selection, lyrics and chord/scale editing. The conversion report identifies omitted features. Studio accepts up to 15 source tracks and mono or stereo embedded WAV files up to 16 MiB each and 64 MiB combined. Split hybrid note/audio tracks in the source DAW. [DAWproject 1.0 specification](https://github.com/bitwig/dawproject)

<a name="practice-pitch"></a>

## Compare an audio pitch edit

Choose **File → Demo songs → Four Notes (Audio Pitch A/B)** and play from the start. Bar 1 plays C, D, E-flat, G. In bar 2, listen for E natural on beat 3. The corrected region opens in the audio editor. The project contains the source recording, its four note objects, the +100 cent edit and the rendered take. The two other pitches around the correction and the beat positions stay the same. This example uses a monophonic source.

Drag a rectangle around sounds in the pitch grid, Shift-click individual sounds, or use Ctrl/Cmd+A. Up and Down transpose by semitones, Shift+Up/Down by octaves. Clicking a piano key moves the focused sound there and transposes the selection with it. Choose Fit notes, 12, 24 or 48 visible pitches. Each group edit can be undone in one step.

Drag a note in the lower grid to move or transpose it. Drag either end to stretch it with pitch preservation. The grid, triplets and chord/scale colours use the piano roll settings. Hold **Alt** for unsnapped timing. Moving a shared boundary in a continuous phrase changes both adjoining sounds.

For an independent note, click **Separate into note regions**. Studio mutes the source and places editable regions over it. Select a region and drag its edge to leave a rest or overlap the next sound. Click an outlined neighbouring note to edit its region. Select a separated note and double-click an empty pitch row to play a second copy at that time and pitch. Ctrl/Cmd+C, V and D copy, paste at the cursor and duplicate. Delete silences the focused sound. Undo restores the previous arrangement.

![Pitch-corrected region in Studio](../images/audio-pitch-study.png)

### Waveform and pitch editing

A new recording opens in waveform view. Use it for intact audio, drum loops and timing edits. Turn on **Pitch piano roll** for a single voice or bass. Drag a detected sound in the waveform or its pitch row vertically. The outline shows its original row. Hover over a pitch block to see the chord and scale at that time when the score supplies them. Turn on **Audition source pitch** to hear the track before the current pitch edits. The comparison is local to playback. The saved edits and audio export use the edited pitches. Previously rendered audio already contains its printed pitch.

For a sustained kick or tom, use the pitch piano roll on its isolated track to tune the tail to the bass. Keep a drum loop in waveform view to adjust its timing.

If the instruments are on separate tracks, select the stem you want to edit. To isolate part of a mix, drop the file into **Stem Separator**, then drag its estimated vocal or bass WAV back to a new track. The pitch editor handles one detected pitch at a time. Overlapping pitch observations in a mixed recording are read-only. Independent note regions play the source sample for each voice. [Stem Separator guide](../plugins/analysis.en.md#stem-separator)

## Vocal project export

Use **Convert → Export Synthesizer V (.svp)**, **Export VOCALOID (.vsqx)** or **Export OpenUtau (.ustx)**, then choose the lead, chorus, or both. The current comp supplies enabled vocal notes and aligned lyric text. The output includes tempo and meter changes. Overlapping notes are placed on separate vocal tracks.

In VOCALOID, import the VSQX and select an installed voice. Regenerate or check pronunciation from the imported lyrics. In OpenUtau, open the USTX and choose a singer and phonemizer for each track. These exports carry score data. Voice libraries and detailed OSTF vocal expression remain in their original environments.

[Official VOCALOID import compatibility](https://www.vocaloid.com/en/support/faq/603) · [OpenUtau USTX reference](https://github.com/openutau/OpenUtau/wiki/USTX-file-format)

## Installed OSTF Tools

In **Settings → Plug-ins → Scan folders**, the default OSTF Tools roots are listed independently of plug-in folders. Put a package descriptor at `<toolId>/<version>/ostf-tool.json`, then use **Scan plug-ins**. The **OSTF Tools** tab lists these packages separately and shows whether an entry point matches the OS and CPU. The scanner reads descriptors without starting their programs. The bundled tools, including Scale Editor and the development build's Scale Guide, open inside Studio. Existing VST3 assignments still use their saved device identity.

| OS | User installation root | System installation root |
| --- | --- | --- |
| Windows | `%LOCALAPPDATA%/OSTF/Tools` | `%ProgramData%/OSTF/Tools` |
| macOS | `~/Library/Application Support/OSTF/Tools` | `/Library/Application Support/OSTF/Tools` |
| Linux | `$XDG_DATA_HOME/ostf/tools` or `~/.local/share/ostf/tools` | `ostf/tools` under each absolute XDG data directory |

For a configured scan, Studio enumerates the user installation root, custom roots in registration order, then system roots. External packages are discoverable. Execution and automatic version selection are pending.

## Capture recently played MIDI

In the development build, arm a MIDI track, play, then use **Capture MIDI** in the mixer toolbar or the track’s input menu. The toolbar button becomes active once the armed MIDI input has notes. With transport stopped, the clip starts at the edit cursor. During playback, the captured notes retain their performed arrangement positions. Each MIDI strip has its own **VEL** input meter.

## Generate a new project

Install the optional **New Project Generator** component. Open **Plug-ins → OSTF Tools** and drag **New Project Generator** onto the arrangement or **Global Tools**, or double-click it to open a Global Tools slot.

1. Set the genre, mood, form, key and tempo. **Find a template** searches 196 forms across 28 genres and previews a match. **Add section** is at the end of the section list. Enable presets or choose **Add a track** to create an independent melodic or drum part. Open **…** to edit the name, preset or custom role and optional MIDI program, or remove an added part. Choose **Create template only** or **Create and plan chords**. Studio asks before replacing a displayed project. Choose **Use open project** to start with its current chords, or plan chords if it has none. This route supports one meter and whole-bar sections and drafts new MIDI where a track has no existing performance.
2. Compare **Local draft 1–3** in the chord workspace. Each draft has section-specific movement, sustained chords and cadences. Where a repeated loop suits the style, the draft can still use one. Choose a section to try a variation or edit the chord symbols. The chord draft selector recalls local, edited and AI proposals for the active template.
3. Use **Listen section** or **Listen song** to hear the chords with the built-in GM piano and bass. Change the audition BPM for the next listen, or reset to the score tempo. This leaves the project tempo and the tracks' instrument assignments intact.
4. Browse the right-hand **Prompt guide**, which puts the project’s genre, mood and selected chord section first. Search examples by title or text. Selecting an example appends it to your prompt. Describe the sections, harmonic motion or ending you want, then choose **Generate chords only**. Studio dims the workspace while the AI prepares the proposal.
5. Use **Apply chords and close** to update the Studio chord lane and close the tool. The proposal can change chords within a bar or hold a chord across several bars. For exact timing in 4/4, enter spans such as `Dm7@8 G7@8` for one bar, with lengths in sixteenth notes that cover the entire section.
6. Choose **Continue to song draft** to compose from the selected progression. Set the direction and density, then choose **Generate local draft** to create a MIDI sketch with no connection. To use your text instructions, insert examples from the prompt guide or write your own, then choose **Generate arrangement with AI**.
7. Switch drafts in the composition selector. The overview aligns each track’s MIDI notes with the sections and chord changes. Choose **Fit width** or a wider percentage from the preview width selector. The playback cursor follows the preview during chord and song audition. Use **Listen to draft** and the audition BPM control to hear the selected draft through the built-in GM bank. Assign instruments to the MIDI tracks as needed after applying. Choose **Apply composition and close** to commit the selected draft. Drafts are held in the tool for the current template. The instrument menu’s **Initial MIDI patch…** opens numeric program and bank settings for the track’s MIDI channel near the pointer.

![Template settings with song structure and empty tracks](../images/new-project-generator-start.png)

![Chord progression workspace showing the section and bar map](../images/new-project-generator-music.png)

![Song draft overview with generated MIDI notes and arrangement prompt ideas](../images/new-project-generator-song.png)

In the mixer, **Track strips** lets you choose which sources to display. The view resets when you open a different project. Hidden sources continue to play and retain their routing. Bus, Return and Cue visibility has its own control. On the arrangement, clip memo buttons sit to the left of the fit indicators. Take lanes show their fit indicators at the top. The FX and Tools icons light up when their slots are populated.

## Scale Guide

Drag **Scale Guide** from **Plug-ins → OSTF Tools** onto a pitched MIDI track, or add it from the track's wrench menu. Search by name or alias and filter by genre or category. Choose a root and display note names or degrees. Adjust the keyboard range, or choose guitar and bass tunings for 3–12 strings and set the visible fret range. The similarity panel compares common and differing notes.

With an active local instrument on the track, click a note or choose **Play scale** or **Compare A/B**. Set the audition BPM or turn off click audition as needed. The separate preview uses the track's instrument settings and leaves the project score and playback position intact. Study settings are saved with the tool slot in an OSTFP project.

Choose an ascending, descending, or round-trip audition. For classical melodic minor, the descending view shows the natural-minor pitches. Jazz melodic minor uses one collection in both directions. When the round-trip audition is selected, the diagram shows the ascending form. [Minor scales](https://viva.pressbooks.pub/openmusictheorycopy/chapter/minor-scales/)

Use **Same notes, different tonic** to move between modes of the same parent collection. For example, switching from C major to D Dorian keeps C–D–E–F–G–A–B and moves the tonic to D. The similarity panel compares scales on a shared tonic. [Diatonic modes](https://viva.pressbooks.pub/openmusictheory/chapter/diatonic-modes/)

Open **Chords from the scale** to see the triads or seventh chords built from supported Western seven-note scales. Each card shows the scale degree, the chord symbol where one is available, and the notes. **Listen** plays the notes together through the assigned instrument. The keyboard and fretboards preserve the scale's note spelling and written octave, including C♭ and B♯. [Building seventh chords](https://musictheory.pugetsound.edu/mt21c/SeventhChordsIntroduction.html)

The Marwa raga and its parent thaat have separate entries. The raga omits Pa, while the thaat includes it. The diagrams give equal-tempered pitch references. [The Rāgs of North Indian Music](https://eprints.soas.ac.uk/29748/1/10752720.pdf#page=78)

## CAGED Guitar Chord Scale Guide

To compare keyboard, orchestral and ensemble voicings, open [Chord Voicing Guide](#chord-voicing-guide).

On a pitched MIDI track, add **CAGED Guitar Chord Scale Guide** from **Plug-ins → OSTF Tools** or the track wrench. Choose one of the C, A, G, E and D forms. The whole neck shows the low and high positions, and the two fingering diagrams show frets, open and muted strings, and barre placement. Switch between chord, chord-tone and scale layers. Filter by key, chord, compatible scale or voicing source. You can also specify a slash bass, add tensions or lock a form for the chord drill.

Open **Connect forms along the neck** to follow the reference root anchors in fret order. For C major the path begins C–A–G–E–D. A different root can start on another shape and continues in the same order. Each button selects its form and position. [Fender Play CAGED lesson](https://www.youtube.com/watch?v=BblaQ-GjVlQ)

Compare the current form with its neighbor in the same panel. Teal rings mark shared string and fret positions on the fretboard, and the pitch list also includes unisons played on different strings. **Listen A/B** starts the second grip one beat after the first at the preview tempo.

When the scale source is **Chord Root**, **Auto** checks the pitches of the selected chord and any slash bass. If the overlay leaves pitches out, the guide lists them. The degree labels on scale-only notes are relative to that scale’s tonic. The chord list uses ø7 for half-diminished sevenths.

Assign a local track instrument and choose **Play chord**, **Arpeggio** or **Play scale**. Play each position from its own diagram or click a fret marker to hear a single note. The BPM control sets the arpeggio and scale pace. The diagrams describe standard guitar tuning and the preview uses the track's instrument. Scale, voicing and display preferences save with the tool slot in an OSTFP project.

## Chord Voicing Guide

Add **Chord Voicing Guide** to a pitched MIDI track from **Plug-ins → OSTF Tools** or the track wrench. Set the root, chord quality, study instrument and genre. Choose a performer count, role, independent voice count or technique to narrow the candidates. The selected study instrument determines the reference range and part assignments. The track instrument supplies the audition sound.

Step through the voicings with the arrows or the candidate list. Colored keys identify the notes in each part. Part cards show written pitch where it differs from the sounding pitch. The summary lists tones omitted from the voicing. Use the playback buttons to audition the whole voicing, an arpeggio, an individual part or a single key. To compare two candidates, choose **Save as A**, select another voicing and click **Listen A/B**. Preview tempo and the saved comparison belong to the tool slot. Audition leaves score notes, chord lanes and the project transport untouched.

For a Drop 2 or Drop 3 candidate, the study row shows the close voicing and the note that moves down an octave. **Compare close → drop** plays both through the same track instrument. The inversion readout follows the actual bass. The summary identifies shared unisons across parts and separates intentional omissions in shells and four-note Drop voicings from other absent tones.

Use **Root spelling** to swap enharmonic spellings such as C♯ and D♭. The chord-tone row displays the full formula, and the part cards display the candidate's pitches. Written labels follow the instrument's transposition and preserve the harmonic spelling. A D♯ from a concert C7♯9 is written as E♯ for a B♭ trumpet. The keyboard and auditions use concert pitch.
