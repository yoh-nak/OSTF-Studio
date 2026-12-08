# OSTF Tools

[![English](../images/navigation/lang-en.svg)](ostf-tools.en.md) [![日本語](../images/navigation/lang-ja.svg)](ostf-tools.md) [![Español](../images/navigation/lang-es.svg)](ostf-tools.es.md) [![简体中文](../images/navigation/lang-zh.svg)](ostf-tools.zh-CN.md)

[All plug-ins](en.md) · [Studio user manual](../manual/en.md)

Open a tool from the wrench for its scope.

[New Project Generator](#new-project-generator) · [Scale Guide](#scale-guide) · [CAGED Guitar Chord Scale Guide](#caged-guitar-chord-scale-guide) · [Chord Voicing Guide](#chord-voicing-guide) · [OSTF Scale Editor](#ostf-scale-editor) · [OSTF Velocity Shaper](#ostf-velocity-shaper) · [OSTF Guitar Voicer](#ostf-guitar-voicer) · [OSTF Motif Expander](#ostf-motif-expander) · [OSTF Note Split](#ostf-note-split) · [OSTF Chord Trigger](#ostf-chord-trigger) · [OSTF Rhythm Generator](#ostf-rhythm-generator) · [OSTF Quantize](#ostf-quantize) · [OSTF Arpeggiator](#ostf-arpeggiator) · [OSTF Velocity Range](#ostf-velocity-range) · [OSTF Legato](#ostf-legato) · [OSTF Practice Drummer](#ostf-practice-drummer) · [OSTF Transpose](#ostf-transpose)

## New Project Generator

**Development build** · [Source and manual](https://github.com/yoh-nak/OSTF-Studio/blob/codex/new-project-generator-development/docs/manual/en.md#generate-a-new-project)

Enable the optional **New Project Generator** component in a development setup. Drag the tool from the OSTF Tools browser onto the arrangement or Global Tools.

1. Search **196 song forms across 28 genres**, including City Pop, K-Pop, Neo Soul and Gospel. Set the tempo and meter, then edit sections and the tracks to create.
2. Audition three local chord drafts and edit individual sections. The searchable prompt guide starts with the song’s genre. Compare and recall local, edited and AI-generated chord drafts.
3. Use the chosen progression to generate local or AI-assisted MIDI arrangements. Audition through the built-in GM sounds at a separate tempo. The playback cursor follows the music, and the track overview can be widened for closer inspection. Assign instruments to the MIDI tracks after applying the draft.

[![Song form and tracks](../images/new-project-generator-start.png)](../images/new-project-generator.png)

[![Chord drafts and prompt guide](../images/new-project-generator-music.png)](../images/new-project-generator-music.png)

[![Song draft and audition tracks](../images/new-project-generator-song.png)](../images/new-project-generator-song.png)

## Learning Tools

**Development build**

Assign an instrument to a pitched MIDI track. Drag a guide from **Plug-ins → OSTF Tools** onto that track, or open it from the track wrench. Audition uses the track instrument and runs independently of the score and project transport. Study settings are saved in the tool slot in the OSTFP project.

### Scale Guide

Study scale tones and degrees on piano, guitar and bass. For supported seven-note scales, explore the triads and seventh chords on each degree. Switch from C major to D Dorian to hear how the same pitch collection sounds with a different tonic.

[![Scale Guide keyboard, related modes and scale-degree seventh chords](../images/plugins/scale-guide.png)](../images/plugins/scale-guide.png)

### CAGED Guitar Chord Scale Guide

Trace the C, A, G, E and D forms across the fretboard and inspect scale overlays in low and high positions. For C major, open **Connect forms along the neck** and compare the open C form with the neighboring A form. See which notes share a string and fret and which sound at the same pitch on different strings.

[![CAGED guide fretboard with a comparison of the C and A forms](../images/plugins/caged-guide.png)](../images/plugins/caged-guide.png)

### Chord Voicing Guide

Choose a chord, study instrument, genre, performer count and technique, then inspect the hand and player assignments. Select a Cmaj7 **Drop 2** candidate to see the note that moves down an octave and hear the close and open voicings. Transposing instruments show concert and written notes, with an enharmonic spelling choice.

[![Chord Voicing Guide with the Drop 2 comparison, keyboard and hand assignments](../images/plugins/chord-voicing-guide.png)](../images/plugins/chord-voicing-guide.png)

## OSTF Scale Editor

Public Alpha 3 also accepts Scale Editor in the global wrench beside the prompt arrows and the voicing and audio track wrenches. These slots show compatible tools.

In Public Alpha 3, choose **Tools → OSTF Scale Editor** on the MIDI track whose instrument you want to hear. Older projects that used Scale Editor in the instrument slot retain their saved audition instrument.

In Public Alpha 2, load **OSTF Scale Editor** on an instrument track **inside OSTF Studio**. In another DAW, load **OSTF Studio (VST3)** first and open the project there. Choose a chord in the left pane, audition candidates, then choose **Set scale**. The check mark and scale name show the assignment for the selected target. **Harmony** updates Studio’s global scale lane. A pitched track receives its own scale direction. Save the project in Studio or in the DAW containing it.

Select the section in the header and click **Play section**, or choose **Play song** to start at the beginning. The header names the sounding scale. In Public Alpha 2 the header also lets you choose the audition instrument. [Assign and audition scales](../manual/en.md#scale-assignment)

Check a chord on either side of a section boundary before applying a scale across repeated sections.

![OSTF Scale Editor showing section selector, chord list and scale comparison](../images/plugins/ostf-scale-editor.png)

## OSTF Velocity Shaper

**New in Public Alpha 3**

Select **Sections**, the section and its take. In **Dynamics**, set **Overall level** to balance the section against the rest of the song. Shape **Entry** and **Ending** to build or relax inside the section. The graph shows one bar per note, with a line for its original velocity. Click **Listen A / B**, then **Apply**.

Click a bar number on the ruler to adjust that measure’s pulse. Use **Chords** when the gesture follows a harmony change halfway through the bar. The levels add together. Revising the section later preserves an applied bar or chord adjustment. Double-click the graph to return to the parent target.

**Prompt guide** inserts an editable instruction such as “Keep the verse quieter than the chorus and build towards its ending.” **AI proposal** uses the selected target, take, section levels, meter and chord context to fill the four controls. Audition the proposal before applying it.

In Public Alpha 3, click **Sections** to see the named section tabs. Choose a section, take and shape to compare the original velocities with the proposed bars. **Beat controls** exposes one vertical fader per rhythmic position.

Open the tool on a MIDI track, then choose a section, take and shape. Gentle, Beat accents and Lift apply offsets to the played velocities. Choose an immediate switch or a blend over 1, 2 or 4 beats. Apply sections in song order to blend from the preceding adopted take's shape. An unconfigured predecessor uses the original dynamics. Reapplying the same shape preserves the previously calculated velocities.

After editing sections out of order, choose **All configured section transitions** in the target list to recompute just the entrances of adopted takes in one edit.

Click **Preview edits** to inspect the count, then **Listen A** or **Listen B** through the track's local instrument. **Apply** writes the target. **To new take** copies a supported whole section in OSTF 5.1 or 5.2 and writes the result there. The original stays adopted until you choose a different take in Studio.

Choose **Piano roll · selected notes**, one **Chord** by bar and beat, a section, a take range or **Entire MIDI track**. The take selector shows the available performances for that range. A whole track spanning multiple comp regions uses the adopted performance. Choose one take range to edit an alternate. Piano-roll selection uses the notes in the displayed take.

In **Beat controls**, adjust downbeats, offbeats, contrast or limits. **Velocity offset** adds a fixed amount to the current values. The graph updates before you apply. Each grey mark shows the played velocity and each green bar shows the proposed velocity, at its position on the bar ruler. Notes struck together appear side by side. Hover for exact values. Click or drag across the graph to restrict the edit to individual notes, or double-click to include the whole target again. **Apply** writes the previewed changes in one Studio Undo step.

Listen to a verse and a chorus at the same fader setting to judge the difference the edited velocities make.

![Velocity Shaper comparing the original and proposed phrase dynamics on a bar ruler](../images/plugins/ostf-velocity-shaper.png)

## OSTF Guitar Voicer

**New in Public Alpha 3**

After creating a take, find its lane below the source track over the same section. The highlight marks the adopted performance. Click the lane to open the take menu.

Open **Tools → OSTF Guitar Voicer** on a pitched MIDI track. Select a section and take, set a fret range and preview. The fretboard shows the first voicing, from low E at the bottom to high E at the top. **Link positions** also considers the preceding chord when choosing a fingering. The target can be changed to the current piano-roll note selection.

The tool voices groups of 3–6 simultaneous notes from the same clip containing at least three pitch classes. Each string receives one chord tone in standard tuning. Existing gates and velocities are retained, and additional voices inherit those of the upper source note. Single notes, arpeggios and unplayable groups are counted as skipped. Audition and apply use the same section controls as Velocity Shaper.

Compare how far the fretting hand travels on the change into the next chord. Use a second take to keep a different voicing for that passage.

![Guitar Voicer showing the first chord across six strings](../images/plugins/ostf-guitar-voicer.png)

Click a section tab to see its first fingering. Try Open, Low, Middle or High, or drag both ends of the range to choose exact frets.

## OSTF Motif Expander

**New in Public Alpha 3**

You can capture and audition a vocal melody with linked lyrics. Place the variation as MIDI in a gap. Linked vocal clips require an authored take map to fork their lyrics.

Open the wrench on a pitched MIDI track, add **OSTF Motif Expander**, select 1–96 piano-roll notes in one take and click **Capture selection**. The header identifies the source track, take and bar. Choose a variation style and similarity, then click **Generate**. The two lanes share a time axis and pitch range. Use **Hear source** and **Hear variation** to compare them. **AI variation** sends the captured notes and settings to the AI connected to Studio. Manage that connection from the top of any tool window.

- **New take here** copies the source clips or existing comp range in an OSTF 5.1 or 5.2 score. It changes the selected notes in the copy and preserves the adopted performance. Linked vocal notes and clips requiring dedicated performance maps can restrict take creation.
- **Place at cursor** writes the variation into the selected MIDI track and editing take. Inside a comp group, the entire phrase must fit in an empty range of the chosen take’s output clip. Both placement operations have a single undo step.

Try just the last few notes of a sung line as the source. Compare the resulting ending at the same bar position in a new take.

![Motif Expander showing the original phrase and the generated variation on aligned pitch and time axes](../images/plugins/ostf-motif-expander.png)

## OSTF Note Split

**New in Public Alpha 3**

Choose **Tools → OSTF Note Split** on a MIDI track. Select notes in its piano roll. A bright outline and check mark identify the selection. Each note is divided within its original duration, including when several notes overlap.

Use **Even** for a fixed count per note. **Bar gradient** cycles between two densities over a given number of bars. **Continuous** varies density over each note, with optional beat or bar alignment. The preview shows up to six source notes. Each bar's width shows its gate and its height shows velocity. **Split selection** applies to every selected note. If chance drops all strokes for a source note, Studio keeps the original. One Studio Undo restores the selection's original performance.

From the plug-in browser, **Suggest splits for selected notes…** uses even subdivisions (four per note with factory settings). For subdivisions aligned to the song’s meter, open the track tool editor.

On Apply, the development host checks that the preview still belongs to the selected notes. If the selection changed, refresh the preview before trying again. The first stroke retains the original note ID.

On a sustained guitar or keyboard note, listen to the attack of each subdivision through the track instrument.

![A nine-note selection with the bar-gradient split preview](../images/plugins/ostf-note-split.png)

## OSTF Chord Trigger

**New in Public Alpha 3**

Select the root notes in the piano roll, open Chord Trigger from the track wrench and choose Major, Minor, Sus2, Sus4, 7, Maj7, m7, Dim or Aug. Set an inversion, check the additional pitches, then press **Apply**. The roots retain their timing and velocity. Existing pitches at the same onset are skipped.

Try the generated notes against the chord names above the piano roll before applying the change.

![OSTF Chord Trigger](../images/plugins/ostf-chord-trigger.png)

## OSTF Rhythm Generator

**New in Public Alpha 3**

Place the edit cursor in a complete bar on a MIDI or drum track. Choose the step count, hits per bar and MIDI pitch or kit sound. The tool spreads the hits across the actual meter and accents the first hit. Press **Read cursor bar** after moving the cursor. **Apply** writes the pattern to the editing take. An empty selection is valid. Use Rotate to shift the hits and first accent around the bar while retaining the pulse count.

Loop one bar while choosing the pulse pattern so you can hear how the last hit leads into the next downbeat.

![OSTF Rhythm Generator](../images/plugins/ostf-rhythm-generator.png)

## OSTF Quantize

**New in Public Alpha 3**

Select pitched or drum notes and choose a straight or triplet grid. **Strength** sets how far the attacks move. **Swing** delays every other grid point. The amber marks show original attacks and the green notes show the proposed positions. Press **Apply** to keep the new timing. Durations and velocities are retained.

Start with the notes that should lock to the beat. Leave expressive pickups outside the selection.

![OSTF Quantize](../images/plugins/ostf-quantize.png)

<a id="super-knobber-organ"></a>

## OSTF Arpeggiator

**New in Public Alpha 3**

Select simultaneous notes in one clip. Choose Up, Down or Up / Down, set the number of steps per quarter and the gate, then press Apply. The pattern repeats until the shortest selected note ends. Chords too short for one pass and chords with lyrics are skipped.

Use a held triad for the first pass. Its three distinct pitches make the note order easy to follow.

![OSTF Arpeggiator](../images/plugins/ostf-arpeggiator.png)

## OSTF Velocity Range

**New in Public Alpha 3** · Select notes in the piano roll and open this tool from the track wrench. Read the selection, set the floor and ceiling, and check how many notes will change. Quiet notes rise to the floor, loud notes fall to the ceiling, and notes in between keep their original dynamics. Both limits can meet at one fixed velocity. Notes with inherited velocity keep that inheritance.

Try a phrase with one quiet pickup and one loud accent to hear both ends of the mapping.

![OSTF Velocity Range](../images/plugins/ostf-velocity-range.png)

## OSTF Legato

**New in Public Alpha 3**

Select a phrase, choose 100%, 90% or 75%, then set the largest interval to connect in quarter notes. The last selected onset in each clip keeps its release. For a quick 100% connection with a four-quarter limit, press Legato in the piano-roll inspector.

Listen to the gap before the next phrase when setting the maximum interval to connect.

![OSTF Legato](../images/plugins/ostf-legato.png)

<a id="super-knobber-guitar"></a>

## OSTF Practice Drummer

**New in Public Alpha 3**

Assign a drum instrument to the track and open Practice Drummer from its wrench. Pick a preset, then choose Drums, Click or Drums + click. The grid previews the hits in the bars starting at the cursor. Loop audition plays them through the track instrument. Write MIDI inserts those notes into the editing take. Adjust the drum and click pitches at the bottom for your kit.

Use Click to check the meter, then audition Drums + click through the assigned kit before writing the notes.

![OSTF Practice Drummer](../images/plugins/ostf-practice-drummer.png)

## OSTF Transpose

**New in Public Alpha 3**

Select pitched notes in the piano roll. Choose a fifth or octave up or down, adjust the semitone offset and compare the pitches in the preview. Audition the phrase through the track instrument, then apply. In the piano roll, Alt/Option + Up or Down moves selected notes by a fifth.

Try moving a guitar answer up an octave, then check its register against the sung melody.

![OSTF Transpose](../images/plugins/ostf-transpose.png)
