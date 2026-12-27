# OSTF Studio Public Alpha 4 in pictures

[![English](../images/navigation/lang-en.svg)](development-preview.en.md) [![日本語](../images/navigation/lang-ja.svg)](development-preview.ja.md)

[User manual](en.md) · [All plug-ins](../plugins/en.md)

Follow along with the demo songs. The screenshots show the English controls on Windows x64.

## DAW

Open **Paper Lantern Replies** in Live Session. Read the current chord (**Am9**) and the next one (**Fmaj9**) above the grid. Choose a take where a section meets a track, then inspect its notes in the piano roll below.

![The live session and piano roll](../images/development-preview/ostf-studio-live-session.png)

[Edit a chord voicing](en.md#chord-roll) · [Blue Hour Waltz](../../examples/demo-songs/blue-hour-waltz-shared-gm.ostfp)

![Dm7 voices by colour in the piano roll and fit across tracks on the left](../images/chord-voicing.png)

On **Lead Vocal** in **Paper Lantern Replies**, compare the words in **Display lyrics** with the syllables assigned to individual notes in **Pronunciation**.

![Display lyrics / Pronunciation](../images/lyric-header.png)

![Piano roll with pronunciation and vocal expression controls](../images/development-preview/vocal-piano-edit.png)

## Recording and mixing

Select a track and choose the recording source under **IN** in the left inspector. Watch the input meter before recording, then switch to mixing view to check playback levels. Arrangement and Mixer have separate analyzer selectors.

![Stereo IN meter on an audio track](../images/development-preview/recording-input-strip.png)

![Input, output, pan, send and fader in the inspector](../images/development-preview/track-mixer-module.png)

## Audio pitch and MIDI expression

The audio piano roll shows the editable notes beneath the source waveform so you can adjust pitch and duration while keeping the phrase in view. MIDI clips can show expressive data such as **CC 11** alongside their notes.

![Source waveform and audio piano roll](../images/development-preview/audio-pitch-study.png)

![MIDI clip with CC 11 expression](../images/development-preview/cc-expression.png)

## OSTF Tools

Choose **Plug-ins → OSTF Tools** to show devices with the blue wrench. Drag a tool to a compatible track. Use **Transpose** to move a phrase to another register and **Motif Expander** to vary a selection from the piano roll. Audition takes to compare versions. **Scale Editor** also accepts a drop on the global scale or chord lane.

![The plug-in browser filtered to OSTF Tools](../images/development-preview/ostf-tools-browser.png)

This example shows Note Split and Scale Editor. The list reflects the VST3s installed on the machine. To split selected notes, select them in the piano roll and open **Note Split**. [Note Split guide](../plugins/ostf-tools.en.md#ostf-note-split)

See the tool guides for input and routing details. [Transpose](../plugins/ostf-tools.en.md#ostf-transpose) · [Motif Expander](../plugins/ostf-tools.en.md#ostf-motif-expander) · [Scale Editor](../plugins/ostf-tools.en.md#ostf-scale-editor)

## Instrument plug-ins

**AN Synth**, **WT Synth** and **FM Synth** cover analog, wavetable and FM synthesis. **PM Synth Guitar / Organ / Piano** are the three physical models. **Asterism** brings together 376 Lead and Pad presets. The front trace follows the playing oscillator and the traces behind it preview nearby morph positions. Follow the arrows in the FM diagram from the modulating operators to the carriers.

![Synths and physical models in the instrument list](../images/development-preview/flagship-browser.png)

![Asterism oscillator traces and FM routing](../images/development-preview/super-knobber-lead.png)

In Guitar, adjust the strings, body and pickup. In Organ, set the drawbars and rotary speaker. In Piano, adjust the hammers, strings and resonance.

![PM Synth Guitar](../images/development-preview/super-knobber-guitar.png)

![PM Synth Organ](../images/development-preview/super-knobber-organ.png)

![PM Synth Piano](../images/development-preview/super-knobber-piano.png)

## Visual Reverb

Use the spectrogram to see how the tail decays across frequencies and the band display to compare wet and input levels. **Hold** freezes the analyzer while audio plays. To try a space for the current passage, select **Listen (2 s)** and then **Apply** to audition the suggested space, decay, pre-delay and damping. **Core Reverb** and **Core Delay** provide the standard spatial effects.

![Input, wet and output meters next to the tail spectrogram](../images/development-preview/visual-reverb.png)

![Visual Reverb in the FX browser](../images/development-preview/visual-reverb-browser.png)

![Core Reverb](../images/development-preview/core-reverb.png)

![Core Delay](../images/development-preview/core-delay.png)
