# Music prompts for ChatGPT on the web — generate OSTF and MIDI

[日本語](chatgpt-files.ja.md) · [Studio user manual](en.md)

Open a **new chat in your browser**, then paste the prompt for the file you want. Open Studio once you have downloaded the song. [Open ChatGPT on the web](https://chatgpt.com/)

Ask ChatGPT for a four-bar evening walk and take the result into Studio as a score with editable chords and notes. All you need for the transfer is the file you download from the conversation.

To try the result first, open either example on GitHub and choose **Download raw file**. Both contain the same four bars at 96 BPM. The OSTF also carries the composer's chord symbols. [Evening Walk score](../../examples/chatgpt/evening-walk.ostf) · [Matching MIDI performance](../../examples/chatgpt/evening-walk.mid)

The screenshots show these reference files opened in the Windows development build. Your conversation can produce a different melody from the same prompt.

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

## 2. Generate a MIDI file in ChatGPT

```text
Create a four-bar melody and bass in 4/4 at 96 BPM over C, Am, F and G.
Use Python or another file tool to write and attach evening-walk.mid.
Use SMF format 1 at 480 PPQ. Write tempo and meter to the conductor track.
Use separate named tracks Melody and Bass on channels 1 and 2. Sustain the bass
root for each bar. End the last note at tick 7680. Read back the binary file
and check the tempo, track names, note-ons and matching note-offs.
```

## 3. Open the downloaded files in OSTF Studio

### Open the OSTF score

1. Save your current song. Choose **File → Open project…** and select `evening-walk.ostf`.
2. Check the tempo, chord lane and both parts in Arrangement. In the example, each long bass note supports four shorter melody notes.
3. Assign an instrument to each track and press Play. Use **File → Save as OSTF…** for an edited score, or **Save as OSTFP…** for a working project with instrument assignments.

![Evening Walk opened as OSTF in Studio, showing the chord progression and two parts](../images/chatgpt/evening-walk-ostf.png)

### Import the MIDI performance

1. Download the `.mid`. In Studio choose **File → Import and transcription**.
2. Leave **Local analysis** selected. Use **Import audio, MIDI, PDF or MusicXML** in the upper right to select the file.

![Studio import window with the file picker at upper right, analysis method at left and the open button below](../images/chatgpt/midi-import-window.png)

3. Review the resulting parts. Choose **Open score here as a new unsaved song → Open score**. This switches the current window to the imported song, so save your previous work first.
4. Check note positions, lengths and velocities. **File → Save as OSTF…** writes the imported performance as an editable score. The example MIDI contains the two performances. The original four chord labels are stored in the OSTF example.

![The matching MIDI performance after opening the import result as a new song in Studio](../images/chatgpt/evening-walk-midi.png)

## 4. Prompts for conversion and revision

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

**OSTF → MIDI.** Use this to send a performance to another DAW.

```text
Convert this OSTF to a playable arrangement.mid, SMF format 1, with a conductor
track for tempo and meter and a named track per part. Add clip starts when
computing absolute note ticks. Preserve channel, pitch, duration and velocity.
Ask which take to play if there are alternatives and the choice is unclear.
Explain how you handled chord symbols, lyrics, takes and instrument settings.
Read the MIDI back, compare note counts and final ticks with the chosen source
performance, and attach the file with a short list of omissions.
```

To perform the export directly in Studio, choose **File → Save as MIDI (SMF) → Format 1 - separate tracks**. Keep the OSTF alongside the MIDI for future chord and take edits.

**Revise a phrase.** “Work on a copy. Change only the melody in bars 3–4. Keep Bass, chords, tempo and bars 1–2. List the changed pitches and durations by bar, then save under a new name.”

**Repair a file.** “Compare this OSTF and Studio’s error message. Identify the first invalid field, preserve the music and return a corrected copy.” For a MIDI format or time-base error, request **SMF 0 or 1 with PPQ timing**. When a part differs, include the bar and channel that you compared.
