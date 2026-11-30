# Asterism

[日本語](super-knobber-lead.md) · [All plug-ins](en.md)

Choose **Asterism** on a MIDI instrument track. Select **Lead / GM** or **Pad / GM** in the genre menu. Both banks use the same three voices. Raise **String Mix** on a lead patch to layer in the bowed ensemble.

Hold a note and drag an OSC trace horizontally to morph from triangle through saw to pulse. The waveform follows the voice's phase, tuning and modulated pulse width. Raise **FM Mix**, then trace the arrows from operator 6 to the body, tine and bell carriers. The loop shows operator 6 feedback.

Earlier Lead sessions load Asterism. Earlier Pad sessions load **Legacy Pad**. All 188 Pad programs are also available in Asterism.

![Asterism controls](../images/plugins/super-knobber-lead.png)

| Control | What to listen for |
| --- | --- |
| Genre and preset | Start with one of the 376 sounds, for example a GM lead. |
| Oscillators and source mixer | Set the wave, tuning and source levels. Bring in each source while holding a note to hear what it contributes. |
| FM / Table / Filter | Sustain a note and move Cutoff to shape brightness. |
| AMP ENV and Portamento | Set the attack of short notes and the glide between successive pitches. |
| Original rate / 2x oversampling | Compare a bright, driven phrase in both modes. Both report 16 samples of latency to the host. |

Use DAW automation or **MIDI CC** learn to move the exposed sound parameters. [Complete control ranges and defaults](../../src/plugins/instruments/knobber/Controls.h)
