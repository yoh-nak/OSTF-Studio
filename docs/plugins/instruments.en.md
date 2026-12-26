# Instruments

[![English](../images/navigation/lang-en.svg)](instruments.en.md) [![日本語](../images/navigation/lang-ja.svg)](instruments.md) [![Español](../images/navigation/lang-es.svg)](instruments.es.md) [![简体中文](../images/navigation/lang-zh.svg)](instruments.zh-CN.md)

[All plug-ins](en.md) · [Studio user manual](../manual/en.md)

The development build combines Lead and Pad in Asterism and lists the physical models as PM Synth Guitar, Organ and Piano. [See the current editors](../manual/development-preview.en.md#instrument-plug-ins)

[OSTF Studio](#ostf-studio) · [GM Sound Module](#gm-sound-module) · [OSTF Formant Singer](#ostf-formant-singer) · [FM Synth](#fm-synth) · [AN Synth](#an-synth) · [WT Synth](#wt-synth) · [Drum Machine](#drum-machine) · [Instrument Rack](#instrument-rack) · [Asterism](#asterism) · [PM Synth Piano](#pm-synth-piano) · [PM Synth Organ](#pm-synth-organ) · [PM Synth Guitar](#pm-synth-guitar)

## OSTF Studio

The complete workstation on a stereo instrument track. Choose **OSTF Studio (VST3)** in the Public Alpha 2 installer, open Paper Lantern Replies inside the plug-in, and start your host transport to hear the arrangement.

To compare guitar parts, open Copper Mile and audition the two opening takes. The headphones on a take let you hear it before you decide which take to adopt.

![OSTF Studio showing DAW transport follow above the arrangement and piano roll](../images/plugins/ostf-studio.png)

[Signal path and controls](ostf-studio.en.md)

## GM Sound Module

A 16-part General MIDI instrument that plays multiple MIDI channels through a single instance. The screens below show the development build.

Use the **16-Part Mixer** to adjust program, volume, pan, expression, mute and solo for all 16 channels on one screen. The top meters and **Playing Ch** identify sounding parts. In **Blue Hour Waltz (Shared GM)**, play from bar 9 to compare the drum channel's activity with the shared audio output.

![GM Sound Module 16-part mixer](../images/plugins/gm-sound-module-mixer.png)

Click a channel number in the mixer or select a channel in **Part Detail**. Edit bank MSB and LSB, transpose, fine tuning, pitch-bend semitones and cents, and sustain for that part. **System / All Parts** applies its level and tuning to every part. Use **Load SoundFont** to load an SF2 or **Factory bank** to restore the supplied bank. Missing variations fall back to the base program.

![GM Sound Module part detail and system controls](../images/plugins/gm-sound-module-part.png)

## OSTF Formant Singer

Sings the notes and lyrics of an OSTF vocal part. In an external host, use **Load OSTF**, select the vocal part and play the song. In Public Alpha 3, **Vocal expression depth** adjusts the attack accent, fall, scoop and vibrato written on the notes.

For a short phrase, try a vocal part with the English word as its display lyric and matching katakana aligned to its notes. The chorus in **Paper Lantern Replies** is an example for comparing joined consonants and sustained vowels.

In Paper Lantern Replies, select Lead Vocal and use the piano-roll pronunciation editor to try a different reading for one note.

In the development build, **Vocal Input** shows the aligned lyric, current phone, note and channel while the singer plays. **Received Expression** displays CC11, the authored vibrato, scoop, fall and accent amounts, and the MIDI pitch bend. **Recent Articulation** follows the last few syllables or breath events. Play a vocal track in Studio, or load an OSTF and play its part from the host transport. A MIDI note with no aligned lyrics is shown as an untexted note.

![OSTF Formant Singer with a received Japanese lyric, phone, expression and articulation history](../images/plugins/ostf-formant-singer-monitor.png)

## FM Synth

Choose a patch to change the modulation ratio, then turn **Tone**. The display overlays the modulator with the resulting waveform at note onset.

Hold the same note while changing the timbre, then repeat it higher to hear how the upper partials change.

![FM Synth — Glass Keys with overlaid modulation and carrier waveforms, a 2-to-1 ratio and a Tone knob](../images/plugins/fm-synth.png)

<a id="analog-synth"></a>

## AN Synth

Turn **Tone** while playing a bass line. The amber curve shows how the low-pass response at note onset shifts toward higher frequencies.

Compare a held bass note and a short repeated note when choosing the envelope for a bass line.

![AN Synth — wood-sided panel with the amber Round Bass filter response](../images/plugins/analog-synth.png)

<a id="wavetable-synth"></a>

## WT Synth

Turn **Tone** to move the highlighted reference waveform through the table. Compare the movement of **Air Pad** with **Digital Stab**.

Sustain a chord while moving through the table to hear which positions leave room for the lead.

![WT Synth — stacked Air Pad waveforms with the reference frame highlighted at 15%](../images/plugins/wavetable-synth.png)

## Drum Machine

In the Public Alpha 3, click any of the twelve pads to audition its voice. The pad also lights when its MIDI note arrives. Choose a kit in the header and use the output fader to match levels.

A drum instrument that maps MIDI notes to percussion voices. Play the same beat with **Studio Kit** and **Tight Machine** to compare the length and tone of the hits.

Audition the kick and snare pads first, then compare them with the same hits in the programmed groove.

![Drum Machine showing Studio Kit preset and level fader](../images/plugins/drum-machine.png)

## Instrument Rack

Layer instruments on one MIDI part. Add two devices with **+ Instrument layer**, then use each **Layer level** to blend a quiet pad under a piano.

Start with one layer, add the second, then adjust layer levels while repeating the same chord.

![Instrument Rack showing instrument layers, level and serial inserts](../images/plugins/instrument-rack.png)

<a id="super-knobber-lead"></a>
<a id="super-knobber-pad"></a>

## Asterism

Play the LEAD v1.2 instrument on a MIDI track in Studio or another VST3 host. Choose a genre and preset at the top. Try **Lead / GM → GM 082 Lead 2 sawtooth**, then open **FM / Table / Filter** and turn **Cutoff** to hear the change in brightness. The host can automate each sound control directly.

**Original rate** is the default. Try **2x oversampling** on a bright, driven lead and listen to the upper notes. Both modes report 16 samples of latency.

Test a sustained note and a two-note leap when choosing a preset. The leap makes the glide easy to hear.

![Asterism showing oscillator and source mixer page with genre and preset selection](../images/plugins/super-knobber-lead.png)

[Signal path and controls](super-knobber-lead.en.md)

<a id="super-knobber-piano"></a>

## PM Synth Piano

**New in Public Alpha 3**

The 88-key display follows the notes held by the three model voices.

Choose **GM → GM 001 Acoustic Grand Piano**. Play a three-note chord, hold the sustain pedal and release the keys. **Damper**, **Sympathetic** and **Pedal Resonance** shape the tail. Compare **GM 005 Electric Piano 1** for a different attack. The instrument ports 119 programs across 38 banks from PIANO v1.5. It shares LEAD’s quality selector, MIDI CC learn and effects layout.

Play the same chord softly and firmly before adjusting the tone for a verse or chorus.

![PM Synth Piano showing hammer, strings, resonances and damper](../images/plugins/super-knobber-piano.png)

## PM Synth Organ

**New in Public Alpha 3**

The registration display follows the nine drawbars.

Select **GM / Core → GM 017 Drawbar Organ**. Pull the 16-foot and 8-foot drawbars toward you to bring out the lower harmonics, then raise Rotary Mix and change Rotary Speed while holding a chord. Compare the rock, church and reed programs. The v1.0 factory bank contains 242 programs in 40 categories. The three-voice instrument shares LEAD’s effects, MIDI CC Learn and 2× quality switch.

Compare the same registration on a held chord and a short offbeat stab.

![PM Synth Organ](../images/plugins/super-knobber-organ.png)

## PM Synth Guitar

**New in Public Alpha 3**

The neck shows possible positions on the first twelve frets in standard tuning. A pitch may appear on several strings.

Choose a genre and preset, then play a riff. The bank contains 296 sounds across 37 genres. Use **Strings / Body** for pickup and string colour, **Pick / Articulation** for muting and slides, and **Amp / Cabinet** for the amp and microphone. Turn on **Manual wah** in **Pedalboard** to sweep the pedal with MIDI CC11.

Compare the same short riff with the wah parked at two pedal positions before recording a CC11 sweep.

![PM Synth Guitar](../images/plugins/super-knobber-guitar.png)
