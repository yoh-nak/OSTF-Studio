# Create OSTF with ChatGPT and turn it into MIDI or a printed score

[![English](../images/navigation/lang-en.svg)](chatgpt-files.en.md) [![日本語](../images/navigation/lang-ja.svg)](chatgpt-files.ja.md) [![Español](../images/navigation/lang-es.svg)](chatgpt-files.es.md) [![简体中文](../images/navigation/lang-zh.svg)](chatgpt-files.zh-CN.md)

[30 composition and arrangement prompts](chatgpt-prompts.en.md) · [Studio user manual](en.md)

Ask for “four bars that feel like an evening walk,” and ChatGPT can write an OSTF score with chords, a melody and a bass line. OSTF began with this way of composing in conversation.

**Open a new chat in your browser and paste the complete prompt below.** Once you save the `.ostf` file from the reply, you have the score. To keep composing, try “change just the last bar” in the same conversation. [Open ChatGPT](https://chatgpt.com/)

To try the result first, open either example on GitHub and choose **Download raw file**. Both contain the same four bars at 96 BPM. The OSTF also carries the composer's chord symbols. [Evening Walk score](../../examples/chatgpt/evening-walk.ostf) · [Matching MIDI performance](../../examples/chatgpt/evening-walk.mid)

The screenshots show these reference files opened in the Windows development build. Your conversation can produce a different melody from the same prompt.

[Create a lead sheet or score PDF from OSTF](#score-pdf)

## 1. Make an OSTF score using only a prompt

![Illustrated example showing the prompt composer, Send button and downloadable song file in a web chat](../images/chatgpt/web-chat-en.svg)

Paste the entire block into a new conversation. Change the opening lines to describe your own piece. The embedded one-note example gives ChatGPT an editable Core 5.2.0 score to work from, so you can start without uploading anything.

```text
Write four bars that feel like an evening walk. Use 4/4 at 96 BPM, one bar each
of C, Am, F and G. Give Melody four quarter notes per bar, accenting beat one.
Give Bass a whole-note root in each bar. Start from this one-note score:

{"format":"OSTF","version":"5.2.0","ppq":480,"song":{"title":"Evening Walk"},"timeline":{"duration":1920,"sections":[{"id":"a","name":"A","start":0,"duration":1920}],"meterChanges":[{"at":0,"numerator":4,"denominator":4}],"tempoChanges":[{"at":0,"bpm":96}]},"harmony":{"chords":[{"id":"c1","start":0,"duration":1920,"label":"C","root":{"step":"C","alter":0},"intervals":[0,4,7]}],"scales":[]},"tracks":[{"id":"mel","name":"Melody","trackType":"melodic","midi":{"mode":"singleChannel","channel":1},"clips":[{"id":"mel-clip","start":0,"duration":1920,"notes":[{"id":"m1","start":0,"duration":480,"velocity":84,"pitch":64}]}]}],"soundSlots":[],"lyrics":{"documents":[],"phrases":[],"units":[],"alignments":[]},"resources":[]}

Extend the song, section and both clips to 7680 ticks. Add Bass on channel 2.
Give notes unique IDs and starts in ticks relative to the clip. For minor triads use
intervals [0,3,7]. Write a downloadable UTF-8 JSON file called evening-walk.ostf.
Read it back and check tempo, four chord symbols, 16 melody notes, four bass notes
and the final note end. Report which checks you ran. If file creation is unavailable,
return the complete JSON in one code block so I can save it locally.
```

Download the file from the reply. If you received text, copy the contents of the code block into a plain-text editor and save as UTF-8 with the extension `.ostf`. In Windows Notepad, choose **All files** to keep it from adding `.txt`. File and data-analysis tools vary by model, plan and workspace. [OpenAI’s guide to data analysis in ChatGPT](https://help.openai.com/en/articles/8437071-data-analysis-with-chatgpt)

## 2. Convert the finished OSTF score to MIDI

Keep composing and revising in OSTF. To turn a vocal phrase into an instrumental break, try the [verse-to-guitar-solo prompt and worked score](chatgpt-prompts.en.md#motif). Once you choose a version, name that **finished score** in the same chat. In a new chat, attach the file or paste its full JSON.

```text
Use the finished evening-walk.ostf as input. Convert its stored performance to evening-walk.mid.
Read the score's PPQ, tempo and meter. Write SMF format 1 with a conductor track and a named
track for each part. Add clip starts to note offsets. Preserve channel, pitch, absolute onset,
end tick and velocity for every note, and copy the program changes present in the file.
Ask which take to use if the performance is ambiguous. Read the MIDI binary back, compare
each note with the input OSTF, list any differences and information omitted such as chord
labels, and attach the actual .mid file.
```

The four-bar example has 16 melody notes, four bass notes and a final note-off at tick 7680. For the 16-bar solo, change the input to `motif-study-solo.ostf`. Keep the OSTF for the next arrangement so the recipient can work with the chord progression and song form.

<a id="apply-to-tracks"></a>

## 3. Listen in Studio or apply a part to an existing song

These instructions cover [Public Alpha 3 (`v1.0.0-public-alpha.3`)](https://github.com/yoh-nak/OSTF-Studio/releases/tag/v1.0.0-public-alpha.3). The screenshots show the Windows development build. Choose the route for opening a whole score or adding one performance to the song you already have open.

### Open the OSTF score

1. Save your current song. Choose **File → Open project…** and select `evening-walk.ostf`.
2. Check the tempo, chord lane and both parts in Arrangement. In the example, each long bass note supports four shorter melody notes.
3. Assign an instrument to each track and press Play. Use **File → Save as OSTF…** for an edited score, or **Save as OSTFP…** for a working project with instrument assignments.

![Evening Walk opened as OSTF in Studio, showing the chord progression and two parts](../images/chatgpt/evening-walk-ostf.png)

### Add only the guitar solo to an existing song

1. Download the [score before the solo](../../examples/chatgpt/motif-study.ostf) and the [score with the solo](../../examples/chatgpt/motif-study-solo.ostf). Open the first file in Studio. In **Arrangement**, stop playback and return the cursor to bar 1, beat 1.
2. From Explorer or Finder, drag the second **file itself** onto the **Solo Guitar track name** in the open song. This destination has space for the notes. Dropping on the header uses the cursor position. Dropping on the timeline uses the horizontal drop position.
3. From **Choose a source track**, select **3  Solo Guitar**. A single-track file places its one part directly. If Studio offers a chord review, keep the destination song’s progression for this exercise.
4. Listen from the interlude. The worked source includes eight bars of lead-in. With both scores still at 96 BPM, the first guitar note, E4, enters **an eighth after the downbeat of bar 9**. The last G4 begins on **beat three of bar 16**. Check Melody and Bass alongside the solo and save under a new name.

Align this worked file to the song start. A short excerpt trimmed to start at bar 9 belongs at the interlude downbeat instead. If the destination already has notes, an empty compatible track lets you compare the two parts without doubling them. [Song-aligned and excerpt export prompts](chatgpt-prompts.en.md#midi)

<a id="multitrack-midi"></a>

### Import a multitrack MIDI file

Try the [three-part MIDI with Melody, Bass and Solo Guitar](../../examples/chatgpt/motif-study-solo.mid). Choose the action for the result you want.

| Goal | Action | Result |
|---|---|---|
| Add one part to the current song | Drop the `.mid` onto a compatible track in Arrangement. Under **Choose a source track**, select one part from the file. | Places that part on the destination. A single-part file skips the chooser. |
| Distribute several parts within the current song | Read the file once in **Convert → Import and transcription**. Drag individual result rows. | Choose an existing or new track for each part. |
| Open all parts as a separate song | In the import window choose **Open score here as a new unsaved song → Open score**. | Creates separate tracks for the imported parts and switches the current window to the new song. |

**To distribute parts in the current song**

1. Save the current song, stop recording and show **Arrangement**. Choose **Convert → Import and transcription**, leave **Local analysis** selected, and use **Import audio, MIDI, PDF or MusicXML** at the upper right to select the `.mid`.

![Studio import window with the file picker at upper right, analysis method at left and the open button below](../images/chatgpt/midi-import-window.png)

2. The analysis lists the parts. For example, drag the **Bass** row onto the desired bar of an existing bass track. To use the track header, set the playback cursor first. Use the same origin for parts that should line up.
3. To give the guitar a new track, drag the **Solo Guitar** row onto **Drop to add a new track**, which appears at the bottom of Arrangement during the drag. Repeat for the parts you want and assign instruments as needed. The button for opening a new song performs the third action in the table.

![Placement diagram. The Bass row goes to an existing track and the Solo Guitar row to a new track. Opening a new song loads all three parts together.](../images/chatgpt/midi-part-placement.svg)

Local analysis reads SMF format 0 or 1 with PPQ timing. If a source track uses multiple MIDI channels, each channel becomes a part. A conductor track containing only tempo and meter does not create a performance track.

**Opening the whole performance.** The screenshot below shows the two-part `evening-walk.mid` opened as a new song. Check note positions, lengths and velocities. **File → Save as OSTF…** writes the imported performance as an editable score. The original four chord symbols are in the OSTF example.

![The matching MIDI performance after opening the import result as a new song in Studio](../images/chatgpt/evening-walk-midi.png)

## 4. Start a new arrangement from an existing MIDI file

**MIDI → OSTF.** Supply your MIDI and the OSTF example or its JSON in a conversation with file processing available.

```text
Read the MIDI and write converted.ostf using the example's Core 5.2.0 structure.
List PPQ, track names, channel and note counts, tempos and time signatures.
Keep note onsets, pitches, lengths and velocities. Identify drums on channel 10.
Return inferred chords separately as suggestions. Add a chord or section name
to the score only when the source identifies it. List controllers, bends,
pedal or other events you could not map. Read back the output and compare note
counts and final tick per part. Attach the resulting file.
```

Choose a passage to develop next. [30 prompts for motif development, collaboration, dynamics and conversion](chatgpt-prompts.en.md)


<a id="score-pdf"></a>

## Create a lead sheet or score PDF from OSTF

1. Attach the approved `.ostf` or paste its full JSON. If the extension is unrecognized, attach a copy with the `.json` extension. Confirm the score version, PPQ, bar range, tracks and adopted takes before making the score. [ChatGPT file uploads](https://help.openai.com/en/articles/8555545-uploading-files-and-audio-to-chatgpt)
2. Specify the score, parts, credits and paper size. Try [Evening Walk](../../examples/chatgpt/evening-walk.ostf) with Melody and chord symbols as a lead sheet, or Melody and Bass as a two-staff score.
3. Ask for editable MusicXML and a PDF if a notation renderer is available. When the conversation cannot render a PDF, open MusicXML in MuseScore Studio and choose **File → Export → PDF**. If it can only return text, save the complete XML as a UTF-8 `.musicxml` file. [Open MusicXML](https://handbook.musescore.org/en_gb/file-management/working-with-musicxml-files) · [Export PDF in MuseScore Studio](https://handbook.musescore.org/it/file-management/file-export)

| Choose in the prompt | Example |
| --- | --- |
| Title and credits | OSTF title, named composer, lyricist and arranger. Omit empty fields. |
| Lyrics | Put aligned display lyrics under their notes. Select which verse to print and whether a pronunciation guide is needed. |
| Chords and scales | Put chord symbols at their stored beats. Show an explicit scale as an annotation. Specify the key signature independently. |
| Staves and parts | Melody in treble clef, Bass in bass clef, Piano on a grand staff. Specify which parts, staff order, and concert or written pitch. |
| Order and print format | Bars 1–4 in score order, A4 portrait. Ask for a full score, selected parts or individual parts. |

```text
Make an A4 portrait lead sheet from bars 1–4 of evening-walk.ostf.
Use the OSTF title and these credits: composer [name], lyricist [name],
arranger [name]. Omit credits without a name.
Show only Melody in treble clef at concert pitch, with original chord symbols
at their stored beats. Place aligned written lyrics under the corresponding
notes if present. Keep notated meter, tempo and key changes. Show any explicitly
assigned scale as text, separately from the key signature.
Confirm the take or repeat order if ambiguous. Check pitch, durations, rests,
and ties against the source. Save editable MusicXML and attach a rendered PDF
if a notation renderer is available. Report any quantization or omissions.
```

Check the credits, chord placement, lyric alignment, first and last bar, and page edges in the PDF. Correct the editable MusicXML and export the PDF again if needed. [More full-score and part prompts](chatgpt-prompts.en.md#score-pdf-prompts)
