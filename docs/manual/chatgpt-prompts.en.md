# ChatGPT prompt guide for creating OSTF

[![English](../images/navigation/lang-en.svg)](chatgpt-prompts.en.md) [![日本語](../images/navigation/lang-ja.svg)](chatgpt-prompts.ja.md)

[Create your first OSTF score — illustrated guide](chatgpt-files.en.md)

“I want the guitar in the interlude to sound like the vocal in bars 3–4.” An OSTF score gives the chat the melody, the location of the interlude and the chords under both. These prompts name the source, the destination and a musical choice you can listen for.

**Starting from a blank chat?** Copy the first prompt with its one-note score from the illustrated guide. **Here to arrange?** Download the before-solo score below, attach it or paste its JSON into a web chat, and try the [verse-to-guitar-solo prompt](#motif). Compose and revise the OSTF first. Once you choose a performance, convert that score to MIDI.

[Score before the solo](../../examples/chatgpt/motif-study.ostf) · [Worked score with the solo](../../examples/chatgpt/motif-study-solo.ostf) · [MIDI converted from the worked score](../../examples/chatgpt/motif-study-solo.mid)

**Bar numbers** count from one at the start of the song and include both ends of a range. In the 16-bar study, Verse A occupies bars 1–8 and Interlude occupies bars 9–16. Substitute the track names and ranges from your song. When a prompt calls for a particular version, such as the one with drums, supply that version.

For edit requests, you can append “Keep the performance, form and existing IDs outside this edit. Return the complete OSTF under a new name and list the changed bars.” This lets you compare the two scores. If your chat cannot create files, request the complete OSTF JSON to save locally, or code you can run to convert and check a MIDI file.

- [Build a score](#score)
- [Turn a verse motif into a guitar solo](#motif)
- [Arrange harmony and rhythm](#harmony)
- [Shape phrasing, dynamics and groove](#expression)
- [Exchange parts and revise a passage](#collaborate)
- [Convert the finished OSTF and check the performance](#midi)
- [Create lead sheets, full scores and parts](#score-pdf-prompts)

<a id="score"></a>

## Build a score

### 1. Four bars at dusk

```text
Start with the one-note OSTF in the illustrated guide. Write four bars in 4/4 at 96 BPM over C, Am, F and G. Give Melody four quarter notes per bar in descending phrases and Bass a whole-note root. Title the piece Evening Walk and return the 20-note score as evening-walk.ostf.
```

### 2. Sketch a verse and an interlude

```text
Extend evening-walk.ostf to 16 bars. Name bars 1–8 Verse A and 9–16 Interlude. Repeat the four chords. Play Melody only in the verse and Bass throughout. Create an empty Solo Guitar clip for the interlude and return this score ready for a solo.
```

### 3. Leave room for words

```text
Reshape Melody in bars 1–2 of motif-study.ostf for three syllables per bar. Hold the last vowel of bar 1 for two beats and leave beat four of bar 2 for breath. Keep the entry to the motif in bar 3. Include the note names and syllable onsets in the reply.
```

### 4. Turn around in three

```text
Append bar 17 in 3/4 and bar 18 in 4/4 to motif-study.ostf. Over G, have Bass play G–D–G in quarters in bar 17. Resolve to a whole-note C in bar 18. Report the two meter-change positions and the new song end in ticks.
```

### 5. Give collaborators a common form

```text
Read motif-study.ostf and give the players a chart of section names, start bars, lengths, chords per bar and playing parts. Append an Outro in bars 17–20 with F, G, Am and C. Leave the new passage open for the players and return the score with its form and chord changes.
```


<a id="motif"></a>

## Turn a verse motif into a guitar solo

![Verse bars 3–4 compared with guitar bars 9–10 on a beat grid. The two phrases share the opening eighth rest and rhythm.](../images/chatgpt/motif-to-solo.svg)

In the worked score, bar 3 starts with an eighth rest and A4 → C5 → A4 → G4. The guitar answers in bar 9 with the same entrance and E4 → G4 → E4 → D4. The prompt leaves room for a different choice of notes.

### 6. Turn bars 3–4 into an eight-bar solo

```text
Read motif-study.ostf. Use Melody in bars 3–4 of Verse A as the motif. Write a single-note solo only on Solo Guitar in bars 9–16 of the Interlude, counting from the start of the song.
In bars 9–10 keep the opening eighth rest and melodic contour, choosing landing notes that fit C and Am. Make bars 11–12 a short answer and rest on beat four of bar 12. Climb to E5 in bars 13–14. Close on G4 for two beats starting on beat three of bar 16.
Keep Melody, Bass, the chords and the tempo. Return motif-study-solo.ostf and tell me where I can hear each borrowed idea, by bar.
```

### 7. Quote just the rhythm

```text
Make a variation of the completed solo. Copy just onsets and durations from bar 3 of Melody to bar 9 of Solo Guitar. Rebuild the pitches around E and G over C. Answer with the same rhythm over Am in bar 10. Show both two-bar rhythms side by side.
```

### 8. Invert the contour

```text
Trace the rises and falls between successive Melody notes in bars 3–4. Reverse those directions on Solo Guitar in bars 11–12. Start each bar on a chord tone of F and G respectively, and leave the last beat silent. Report the guitar register.
```

### 9. Audition two endings

```text
Return two separate OSTF copies of motif-study-solo.ostf which differ only in bars 15–16 of Solo Guitar. Let version A sing in long notes. Have B ask a question in eighths, arriving at the same G4. End both at the end of bar 16 and tell me which beats to compare.
```

### 10. Let the accompaniment answer

```text
Hear bars 9–10 of Solo Guitar as a question. Add an Electric Piano part that answers only in bars 11–12. Borrow the rhythm of the last three guitar notes and place the response into rests. If space is tight, identify the available gaps and choose one short answer that fits.
```


<a id="harmony"></a>

## Arrange harmony and rhythm

### 11. Approach the next chord

```text
Split the G in bar 8 into two beats of G and two beats of G7, leading into C in bar 9. Move the end of the bass line from G to B. Keep Melody and Solo Guitar intact. Report the updated symbols, chord tones and bass onsets.
```

### 12. Connect the bass notes

```text
Keep the beat-one roots in bars 5–8 of Bass. Use beat four for a semitone or whole-tone approach to the next root, including C in bar 9. Leave the vocal motif in bars 3–4 alone. Identify the semitone approaches.
```

### 13. Voice a four-chord loop

```text
Add Piano in bars 1–4. Play each of C, Am, F and G twice as a three-note half-note voicing. Keep the right hand within C4–C5, retain common tones and move the other voices to nearby chord tones. List the top voice by bar and retain the original chord symbols.
```

### 14. Lock kick and bass together

```text
Add GM Drums only in bars 9–12. Lock the kick to the bass downbeat, snare to beats two and four, and play eighths on closed hat. Leave beat four of bar 12 silent so the guitar phrase can breathe. Of the existing notes, shorten only the bass sustain that crosses this rest.
```

### 15. Weave in a countermelody

```text
Find rests of at least one beat in Melody across bars 1–8. Add a new Clarinet part with answers in two of those gaps, C4–G4, at most three notes per answer. Shorten answers where necessary to clear the next melody onset. Report which rests you used. If fewer than two fit, use those available.
```


<a id="expression"></a>

## Shape phrasing, dynamics and groove

### 16. Fit a lyric to the melody

```text
Set the four notes in bar 3 of Verse A to the four syllables “hi-ka-ri-ga”, with 光が as the display lyric. Keep the timing. Use the attached version-matched OSTF lyric example for the alignment and list each syllable beside its note ID. If no lyric example is supplied, propose the table first.
```

### 17. Give a section a dynamic arc

```text
Start Solo Guitar around velocity 70 in bar 9, reach about 100 at the crest in bars 13–14 and resolve around 76 in bar 16. Give strong beats a slight accent within each bar. Keep rests, pitches and durations. Report the peak velocities of bars 9, 14 and 16.
```

### 18. Lay the snare back

```text
Use the version with drums. Delay only the beat-two and beat-four snare hits in bars 9–11 by 12 ticks at 480 PPQ, scaled to the file’s PPQ. Keep durations, velocities, kick and hi-hat. Show one absolute onset before and after.
```

### 19. Give the guitar an articulation contrast

```text
Shorten eighth notes in bars 9–10 of Solo Guitar to 75% of their original duration. Keep quarter notes and longer notes there. In bars 13–14 connect successive notes within each phrase up to the next onset, preserving phrase-ending rests. Compare the first changed duration in each passage.
```

### 20. Bring in a harmony voice

```text
Add Harmony Vocal only on the final two melody onsets across bars 7–8. Start a third below, choosing another chord tone if the bass clashes. Match each melody onset and end. Give a note-by-note table of melody, harmony and chord.
```


<a id="collaborate"></a>

## Exchange parts and revise a passage

### 21. Send a solo brief

```text
Make a player's copy of motif-study.ostf with the Melody motif from bars 3–4, the interlude chords and Bass, and an empty Solo Guitar part. Keep the 16-bar timeline so the player can return the solo in place. Add three lines about the entrance, suggested range and ending.
```

### 22. Bring a collaborator’s part home

```text
Compare the original score with the guitarist’s returned OSTF. If meter, tempo and interlude start agree, transfer only Solo Guitar notes in bars 9–16 to that part of the original. If alignment differs, show a bar map first. Return the merged score and the affected bars.
```

### 23. Try a reharmonization on a copy

```text
Make a copy with a reharmonized ending. Change bars 13–16 from C–Am–F–G to C–Am–Dm–G and put D in the bass in bar 15. Keep the guitar line and explain which notes rub against Dm and where they resolve. Save the variation under a different name.
```

### 24. Improvise with a density limit

```text
Improvise an alternative to the finished solo in bars 9–16. Use at most three notes per bar in the first half and five in the second. Keep the entrance in bar 9 and the final G4 in bar 16. Return a separate score with the same backing and a note count for each bar.
```

### 25. Check the edit boundary

```text
Compare motif-study.ostf with motif-study-solo.ostf by section, chord, tempo, Melody, Bass and Solo Guitar. Give the bar and beat of the first new onset and last note end. Identify changes in pitch, onset, duration and velocity. Return only a comparison table.
```


<a id="midi"></a>

## Convert the finished OSTF and check the performance

### 26. Deliver the whole performance

```text
Convert the completed motif-study-solo.ostf to SMF format 1 using its stored performance. Write a conductor track for tempo and meter and a named track per part. Preserve PPQ, channels, program changes, pitches, absolute start/end ticks and velocities. Read back the MIDI and report differences per part.
```

### 27. Export a song-aligned guitar part

```text
Export only Solo Guitar from the finished OSTF. Keep tick zero at the song start, preserving eight silent bars and the opening eighth rest of bar 9. At 480 PPQ confirm that the first note-on is tick 15600 on the original 16-bar timeline. Return song-aligned-guitar.mid.
```

### 28. Export a clip to place at bar nine

```text
Extract only bars 9–16 of Solo Guitar. Set the downbeat of bar 9 to tick zero and keep the guitar’s opening eighth rest. Carry the active tempo, meter and guitar program into the start. Return interlude-guitar.mid with first onset at tick 240 and length 15360 ticks at 480 PPQ.
```

### 29. Check what the MIDI carries

```text
Compare the finished OSTF and its exported MIDI note by note in guitar bars 9, 12 and 16. Separately report which chord symbols or section names actually appear as MIDI events. Mark missing entries ‘see OSTF’ and identify which file the other DAW should play.
```

### 30. Recover an editable score from an existing MIDI

```text
I am attaching an existing MIDI file and a version-matched OSTF example. Transcribe the performance to converted.ostf and compare tempo, meter, patches, onsets and dynamics by part. List inferred chords and verse/interlude boundaries separately when the MIDI lacks labels. I will choose which suggestions to add to the score later.
```


<a id="score-pdf-prompts"></a>

## Create lead sheets, full scores and parts

Attach the final OSTF before using these prompts. Provide any credits and lyrics you want printed. [PDF workflow](chatgpt-files.en.md#score-pdf)

**Vocal lead sheet for rehearsal**

```text
Make an A4 portrait lead sheet with the lead vocal from bars 1–8 in treble clef.
Include the title and the credited songwriter and lyricist. Place chord symbols
at their stored beats and written lyrics under the aligned notes. Carry a
syllable through a tie. Keep scale annotations separate from the key signature.
Deliver MusicXML and a PDF if notation rendering is available.
```

**Guitar and bass ensemble score and parts**

```text
Read bars 9–16 of motif-study-solo.ostf. Make a two-staff score and individual
parts. Solo Guitar uses treble clef at concert pitch and goes above Bass,
which uses bass clef at concert pitch. Show chords over guitar. Omit Melody.
Keep the original bar numbers and the supplied arranger credit. Verify rests,
pitches and the final beat. Return MusicXML and render the score and each part
as PDFs if a notation renderer is available.
```
