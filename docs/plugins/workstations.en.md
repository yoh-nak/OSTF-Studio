# Instruments / OSTF Tools

[![English](../images/navigation/lang-en.svg)](workstations.en.md) [![日本語](../images/navigation/lang-ja.svg)](workstations.md) [![Español](../images/navigation/lang-es.svg)](workstations.es.md) [![简体中文](../images/navigation/lang-zh.svg)](workstations.zh-CN.md)

[All plug-ins](en.md) · [Studio user manual](../manual/en.md)

The development build combines Lead and Pad in Asterism and lists the physical models as PM Synth Guitar, Organ and Piano. [See the current editors](../manual/development-preview.en.md#instrument-plug-ins)

Load the workstation or a playable instrument in your DAW’s instrument slot. To edit the notes of a Studio project in Public Alpha 3, open an OSTF Tool from a compatible track’s wrench inside Studio.

<a name="catalogue-instruments"></a>

## Instruments

[OSTF Studio](#ostf-studio) · [GM Sound Module](#gm-sound-module) · [OSTF Formant Singer](#ostf-formant-singer) · [FM Synth](#fm-synth) · [AN Synth](#an-synth) · [WT Synth](#wt-synth) · [Drum Machine](#drum-machine) · [Instrument Rack](#instrument-rack) · [Asterism](#asterism) · [PM Synth Piano](#pm-synth-piano) · [PM Synth Organ](#pm-synth-organ) · [PM Synth Guitar](#pm-synth-guitar)

### OSTF Studio

The complete workstation on a stereo instrument track. Choose **OSTF Studio (VST3)** in the Public Alpha 2 installer, open Paper Lantern Replies inside the plug-in, and start your host transport to hear the arrangement.

To compare guitar parts, open Copper Mile and audition the two opening takes. The headphones on a take let you hear it before you decide which take to adopt.

![OSTF Studio showing DAW transport follow above the arrangement and piano roll](../images/plugins/ostf-studio.png)

[Signal path and controls](ostf-studio.en.md)

### GM Sound Module

A 16-part General MIDI instrument that plays multiple MIDI channels through a single instance. The screens below show the development build.

Use the **16-Part Mixer** to adjust program, volume, pan, expression, mute and solo for all 16 channels on one screen. The top meters and **Playing Ch** identify sounding parts. In **Blue Hour Waltz (Shared GM)**, play from bar 9 to compare the drum channel's activity with the shared audio output.

![GM Sound Module 16-part mixer](../images/plugins/gm-sound-module-mixer.png)

Click a channel number in the mixer or select a channel in **Part Detail**. Edit bank MSB and LSB, transpose, fine tuning, pitch-bend semitones and cents, and sustain for that part. **System / All Parts** applies its level and tuning to every part. Use **Load SoundFont** to load an SF2 or **Factory bank** to restore the supplied bank. Missing variations fall back to the base program.

![GM Sound Module part detail and system controls](../images/plugins/gm-sound-module-part.png)

### OSTF Formant Singer

Sings the notes and lyrics of an OSTF vocal part. In an external host, use **Load OSTF**, select the vocal part and play the song. In Public Alpha 3, **Vocal expression depth** adjusts the attack accent, fall, scoop and vibrato written on the notes.

For a short phrase, try a vocal part with the English word as its display lyric and matching katakana aligned to its notes. The chorus in **Paper Lantern Replies** is an example for comparing joined consonants and sustained vowels.

In Paper Lantern Replies, select Lead Vocal and use the piano-roll pronunciation editor to try a different reading for one note.

In the development build, **Vocal Input** shows the aligned lyric, current phone, note and channel while the singer plays. **Received Expression** displays CC11, the authored vibrato, scoop, fall and accent amounts, and the MIDI pitch bend. **Recent Articulation** follows the last few syllables or breath events. Play a vocal track in Studio, or load an OSTF and play its part from the host transport. A MIDI note with no aligned lyrics is shown as an untexted note.

![OSTF Formant Singer with a received Japanese lyric, phone, expression and articulation history](../images/plugins/ostf-formant-singer-monitor.png)

### FM Synth

Choose a patch to change the modulation ratio, then turn **Tone**. The display overlays the modulator with the resulting waveform at note onset.

Hold the same note while changing the timbre, then repeat it higher to hear how the upper partials change.

![FM Synth — Glass Keys with overlaid modulation and carrier waveforms, a 2-to-1 ratio and a Tone knob](../images/plugins/fm-synth.png)

<a id="analog-synth"></a>

### AN Synth

Turn **Tone** while playing a bass line. The amber curve shows how the low-pass response at note onset shifts toward higher frequencies.

Compare a held bass note and a short repeated note when choosing the envelope for a bass line.

![AN Synth — wood-sided panel with the amber Round Bass filter response](../images/plugins/analog-synth.png)

<a id="wavetable-synth"></a>

### WT Synth

Turn **Tone** to move the highlighted reference waveform through the table. Compare the movement of **Air Pad** with **Digital Stab**.

Sustain a chord while moving through the table to hear which positions leave room for the lead.

![WT Synth — stacked Air Pad waveforms with the reference frame highlighted at 15%](../images/plugins/wavetable-synth.png)

### Drum Machine

In the Public Alpha 3, click any of the twelve pads to audition its voice. The pad also lights when its MIDI note arrives. Choose a kit in the header and use the output fader to match levels.

A drum instrument that maps MIDI notes to percussion voices. Play the same beat with **Studio Kit** and **Tight Machine** to compare the length and tone of the hits.

Audition the kick and snare pads first, then compare them with the same hits in the programmed groove.

![Drum Machine showing Studio Kit preset and level fader](../images/plugins/drum-machine.png)

### Instrument Rack

Layer instruments on one MIDI part. Add two devices with **+ Instrument layer**, then use each **Layer level** to blend a quiet pad under a piano.

Start with one layer, add the second, then adjust layer levels while repeating the same chord.

![Instrument Rack showing instrument layers, level and serial inserts](../images/plugins/instrument-rack.png)

<a id="super-knobber-lead"></a>
<a id="super-knobber-pad"></a>

### Asterism

Play the LEAD v1.2 instrument on a MIDI track in Studio or another VST3 host. Choose a genre and preset at the top. Try **Lead / GM → GM 082 Lead 2 sawtooth**, then open **FM / Table / Filter** and turn **Cutoff** to hear the change in brightness. The host can automate each sound control directly.

**Original rate** is the default. Try **2x oversampling** on a bright, driven lead and listen to the upper notes. Both modes report 16 samples of latency.

Test a sustained note and a two-note leap when choosing a preset. The leap makes the glide easy to hear.

![Asterism showing oscillator and source mixer page with genre and preset selection](../images/plugins/super-knobber-lead.png)

[Signal path and controls](super-knobber-lead.en.md)

<a id="super-knobber-piano"></a>

### PM Synth Piano

**New in Public Alpha 3**

The 88-key display follows the notes held by the three model voices.

Choose **GM → GM 001 Acoustic Grand Piano**. Play a three-note chord, hold the sustain pedal and release the keys. **Damper**, **Sympathetic** and **Pedal Resonance** shape the tail. Compare **GM 005 Electric Piano 1** for a different attack. The instrument ports 119 programs across 38 banks from PIANO v1.5. It shares LEAD’s quality selector, MIDI CC learn and effects layout.

Play the same chord softly and firmly before adjusting the tone for a verse or chorus.

![PM Synth Piano showing hammer, strings, resonances and damper](../images/plugins/super-knobber-piano.png)

### PM Synth Organ

**New in Public Alpha 3**

The registration display follows the nine drawbars.

Select **GM / Core → GM 017 Drawbar Organ**. Pull the 16-foot and 8-foot drawbars toward you to bring out the lower harmonics, then raise Rotary Mix and change Rotary Speed while holding a chord. Compare the rock, church and reed programs. The v1.0 factory bank contains 242 programs in 40 categories. The three-voice instrument shares LEAD’s effects, MIDI CC Learn and 2× quality switch.

Compare the same registration on a held chord and a short offbeat stab.

![PM Synth Organ](../images/plugins/super-knobber-organ.png)

### PM Synth Guitar

**New in Public Alpha 3**

The neck shows possible positions on the first twelve frets in standard tuning. A pitch may appear on several strings.

Choose a genre and preset, then play a riff. The bank contains 296 sounds across 37 genres. Use **Strings / Body** for pickup and string colour, **Pick / Articulation** for muting and slides, and **Amp / Cabinet** for the amp and microphone. Turn on **Manual wah** in **Pedalboard** to sweep the pedal with MIDI CC11.

Compare the same short riff with the wah parked at two pedal positions before recording a CC11 sweep.

![PM Synth Guitar](../images/plugins/super-knobber-guitar.png)

<a name="catalogue-ostf-tools"></a>

## OSTF Tools

[OSTF Scale Editor](#ostf-scale-editor) · [OSTF Velocity Shaper](#ostf-velocity-shaper) · [OSTF Guitar Voicer](#ostf-guitar-voicer) · [OSTF Motif Expander](#ostf-motif-expander) · [OSTF Note Split](#ostf-note-split) · [OSTF Chord Trigger](#ostf-chord-trigger) · [OSTF Rhythm Generator](#ostf-rhythm-generator) · [OSTF Quantize](#ostf-quantize) · [OSTF Arpeggiator](#ostf-arpeggiator) · [OSTF Velocity Range](#ostf-velocity-range) · [OSTF Legato](#ostf-legato) · [OSTF Practice Drummer](#ostf-practice-drummer) · [OSTF Transpose](#ostf-transpose)

### OSTF Scale Editor

Public Alpha 3 also accepts Scale Editor in the global wrench beside the prompt arrows and the voicing and audio track wrenches. These slots show compatible tools.

In Public Alpha 3, choose **Tools → OSTF Scale Editor** on the MIDI track whose instrument you want to hear. Older projects that used Scale Editor in the instrument slot retain their saved audition instrument.

In Public Alpha 2, load **OSTF Scale Editor** on an instrument track **inside OSTF Studio**. In another DAW, load **OSTF Studio (VST3)** first and open the project there. Choose a chord in the left pane, audition candidates, then choose **Set scale**. The check mark and scale name show the assignment for the selected target. **Harmony** updates Studio’s global scale lane. A pitched track receives its own scale direction. Save the project in Studio or in the DAW containing it.

Select the section in the header and click **Play section**, or choose **Play song** to start at the beginning. The header names the sounding scale. In Public Alpha 2 the header also lets you choose the audition instrument. [Assign and audition scales](../manual/en.md#scale-assignment)

Check a chord on either side of a section boundary before applying a scale across repeated sections.

![OSTF Scale Editor showing section selector, chord list and scale comparison](../images/plugins/ostf-scale-editor.png)

### OSTF Velocity Shaper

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

### OSTF Guitar Voicer

**New in Public Alpha 3**

After creating a take, find its lane below the source track over the same section. The highlight marks the adopted performance. Click the lane to open the take menu.

Open **Tools → OSTF Guitar Voicer** on a pitched MIDI track. Select a section and take, set a fret range and preview. The fretboard shows the first voicing, from low E at the bottom to high E at the top. **Link positions** also considers the preceding chord when choosing a fingering. The target can be changed to the current piano-roll note selection.

The tool voices groups of 3–6 simultaneous notes from the same clip containing at least three pitch classes. Each string receives one chord tone in standard tuning. Existing gates and velocities are retained, and additional voices inherit those of the upper source note. Single notes, arpeggios and unplayable groups are counted as skipped. Audition and apply use the same section controls as Velocity Shaper.

Compare how far the fretting hand travels on the change into the next chord. Use a second take to keep a different voicing for that passage.

![Guitar Voicer showing the first chord across six strings](../images/plugins/ostf-guitar-voicer.png)

Click a section tab to see its first fingering. Try Open, Low, Middle or High, or drag both ends of the range to choose exact frets.

### OSTF Motif Expander

**New in Public Alpha 3**

You can capture and audition a vocal melody with linked lyrics. Place the variation as MIDI in a gap. Linked vocal clips require an authored take map to fork their lyrics.

Open the wrench on a pitched MIDI track, add **OSTF Motif Expander**, select 1–96 piano-roll notes in one take and click **Capture selection**. The header identifies the source track, take and bar. Choose a variation style and similarity, then click **Generate**. The two lanes share a time axis and pitch range. Use **Hear source** and **Hear variation** to compare them. **AI variation** sends the captured notes and settings to the AI connected to Studio. Manage that connection from the top of any tool window.

- **New take here** copies the source clips or existing comp range in an OSTF 5.1 or 5.2 score. It changes the selected notes in the copy and preserves the adopted performance. Linked vocal notes and clips requiring dedicated performance maps can restrict take creation.
- **Place at cursor** writes the variation into the selected MIDI track and editing take. Inside a comp group, the entire phrase must fit in an empty range of the chosen take’s output clip. Both placement operations have a single undo step.

Try just the last few notes of a sung line as the source. Compare the resulting ending at the same bar position in a new take.

![Motif Expander showing the original phrase and the generated variation on aligned pitch and time axes](../images/plugins/ostf-motif-expander.png)

### OSTF Note Split

**New in Public Alpha 3**

Choose **Tools → OSTF Note Split** on a MIDI track. Select notes in its piano roll. A bright outline and check mark identify the selection. Each note is divided within its original duration, including when several notes overlap.

Use **Even** for a fixed count per note. **Bar gradient** cycles between two densities over a given number of bars. **Continuous** varies density over each note, with optional beat or bar alignment. The preview shows up to six source notes. Each bar's width shows its gate and its height shows velocity. **Split selection** applies to every selected note. If chance drops all strokes for a source note, Studio keeps the original. One Studio Undo restores the selection's original performance.

From the plug-in browser, **Suggest splits for selected notes…** uses even subdivisions (four per note with factory settings). For subdivisions aligned to the song’s meter, open the track tool editor.

On Apply, the development host checks that the preview still belongs to the selected notes. If the selection changed, refresh the preview before trying again. The first stroke retains the original note ID.

On a sustained guitar or keyboard note, listen to the attack of each subdivision through the track instrument.

![A three-note selection with a bar-gradient split preview](../images/plugins/ostf-note-split.png)

### OSTF Chord Trigger

**New in Public Alpha 3**

Select the root notes in the piano roll, open Chord Trigger from the track wrench and choose Major, Minor, Sus2, Sus4, 7, Maj7, m7, Dim or Aug. Set an inversion, check the additional pitches, then press **Apply**. The roots retain their timing and velocity. Existing pitches at the same onset are skipped.

Try the generated notes against the chord names above the piano roll before applying the change.

![OSTF Chord Trigger](../images/plugins/ostf-chord-trigger.png)

### OSTF Rhythm Generator

**New in Public Alpha 3**

Place the edit cursor in a complete bar on a MIDI or drum track. Choose the step count, hits per bar and MIDI pitch or kit sound. The tool spreads the hits across the actual meter and accents the first hit. Press **Read cursor bar** after moving the cursor. **Apply** writes the pattern to the editing take. An empty selection is valid. Use Rotate to shift the hits and first accent around the bar while retaining the pulse count.

Loop one bar while choosing the pulse pattern so you can hear how the last hit leads into the next downbeat.

![OSTF Rhythm Generator](../images/plugins/ostf-rhythm-generator.png)

### OSTF Quantize

**New in Public Alpha 3**

Select pitched or drum notes and choose a straight or triplet grid. **Strength** sets how far the attacks move. **Swing** delays every other grid point. The amber marks show original attacks and the green notes show the proposed positions. Press **Apply** to keep the new timing. Durations and velocities are retained.

Start with the notes that should lock to the beat. Leave expressive pickups outside the selection.

![OSTF Quantize](../images/plugins/ostf-quantize.png)

<a id="super-knobber-organ"></a>

### OSTF Arpeggiator

**New in Public Alpha 3**

Select simultaneous notes in one clip. Choose Up, Down or Up / Down, set the number of steps per quarter and the gate, then press Apply. The pattern repeats until the shortest selected note ends. Chords too short for one pass and chords with lyrics are skipped.

Use a held triad for the first pass. Its three distinct pitches make the note order easy to follow.

![OSTF Arpeggiator](../images/plugins/ostf-arpeggiator.png)

### OSTF Velocity Range

**New in Public Alpha 3** · Select notes in the piano roll and open this tool from the track wrench. Read the selection, set the floor and ceiling, and check how many notes will change. Quiet notes rise to the floor, loud notes fall to the ceiling, and notes in between keep their original dynamics. Both limits can meet at one fixed velocity. Notes with inherited velocity keep that inheritance.

Try a phrase with one quiet pickup and one loud accent to hear both ends of the mapping.

![OSTF Velocity Range](../images/plugins/ostf-velocity-range.png)

### OSTF Legato

**New in Public Alpha 3**

Select a phrase, choose 100%, 90% or 75%, then set the largest interval to connect in quarter notes. The last selected onset in each clip keeps its release. For a quick 100% connection with a four-quarter limit, press Legato in the piano-roll inspector.

Listen to the gap before the next phrase when setting the maximum interval to connect.

![OSTF Legato](../images/plugins/ostf-legato.png)

<a id="super-knobber-guitar"></a>

### OSTF Practice Drummer

**New in Public Alpha 3**

Assign a drum instrument to the track and open Practice Drummer from its wrench. Pick a preset, then choose Drums, Click or Drums + click. The grid previews the hits in the bars starting at the cursor. Loop audition plays them through the track instrument. Write MIDI inserts those notes into the editing take. Adjust the drum and click pitches at the bottom for your kit.

Use Click to check the meter, then audition Drums + click through the assigned kit before writing the notes.

![OSTF Practice Drummer](../images/plugins/ostf-practice-drummer.png)

### OSTF Transpose

**New in Public Alpha 3**

Select pitched notes in the piano roll. Choose a fifth or octave up or down, adjust the semitone offset and compare the pitches in the preview. Audition the phrase through the track instrument, then apply. In the piano roll, Alt/Option + Up or Down moves selected notes by a fifth.

Try moving a guitar answer up an octave, then check its register against the sung melody.

![OSTF Transpose](../images/plugins/ostf-transpose.png)
