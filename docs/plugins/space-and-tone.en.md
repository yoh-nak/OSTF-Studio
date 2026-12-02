# Space, modulation, guitars and racks

[![English](../images/navigation/lang-en.svg)](space-and-tone.en.md) [![日本語](../images/navigation/lang-ja.svg)](space-and-tone.md) [![Español](../images/navigation/lang-es.svg)](space-and-tone.es.md) [![简体中文](../images/navigation/lang-zh.svg)](space-and-tone.zh-CN.md)

[All plug-ins](en.md) · [Studio user manual](../manual/en.md)

The development build adds the Visual Reverb analyzer rack and lists the standard spatial effects as Core Reverb and Core Delay. [See the current editors](../manual/development-preview.en.md#visual-reverb)

Add space, echoes, movement or drive. This group also includes instrument-specific rigs and a rack for parallel effect chains.

[Core Reverb](#core-reverb) · [Core Delay](#core-delay) · [Chorus](#chorus) · [Phaser](#phaser) · [Flanger](#flanger) · [Harmonizer](#harmonizer) · [Distortion](#distortion) · [Guitar Amp](#guitar-amp) · [Electric Guitar Rig](#electric-guitar-rig) · [Acoustic Guitar Rig](#acoustic-guitar-rig) · [Bass Rig](#bass-rig) · [Effect Rack](#effect-rack) · [Visual Reverb](#visual-reverb)

In the Windows development rack panels for Reverb, Delay, Chorus, Phaser and Flanger, play a phrase and move the **Wet %** fader to hear the blend. The two peak meters show the processed output. [Reorder the track’s FX chain](../manual/en.md#fx-rack)

To place a vocal in a room, start with a reverb return. To hear individual repeats between lines, try Delay. Solo a return to hear the tail, then listen with the vocal again to set the send.

To shape a guitar tone, play a short riff through Guitar Amp. Try modulation on the same riff to compare the motion of Chorus, Phaser and Flanger.

<a id="reverb"></a>

## Core Reverb

Adds room reflections and a reverb tail. On a return, set **Wet %** to 100 and control the amount from the track send. Change **Room size %** to vary the space.

![Reverb showing room size, damping and wet level](../images/plugins/reverb.png)

<a id="delay"></a>

## Core Delay

Repeats the signal as an echo. Set **Delay ms** for the space between repeats, then use **Feedback %** to control how long a phrase trails away.

![Delay showing delay time, feedback and wet level](../images/plugins/delay.png)

## Chorus

Thickens keys or guitar with modulated, delayed copies. Set **Rate Hz** for the movement and **Wet %** for how much of it you hear.

![Chorus showing rate, depth and wet fader](../images/plugins/chorus.png)

## Phaser

Creates sweeping notches in the spectrum. Hold a chord, slow **Rate Hz**, then raise **Depth %** to bring the sweep forward.

![Phaser showing rate, depth and wet fader](../images/plugins/phaser.png)

## Flanger

Uses a short modulated delay for a metallic sweep. Raise **Depth %** on a drum fill, then balance it against the original with **Wet %**.

![Flanger showing rate, depth and wet fader](../images/plugins/flanger.png)

## Harmonizer

Adds two pitch-shifted voices. Set **Voice A (st)** to +7 and **Voice B (st)** to +12 to hear a fifth and an octave above the input.

![Harmonizer showing two voice intervals, blend and wet level](../images/plugins/harmonizer.png)

## Distortion

Adds harmonics by driving the input. Set **Drive dB**, shape the brightness with **Tone Hz**, then blend in the original signal using **Wet %**.

![Distortion showing drive, tone and wet level](../images/plugins/distortion.png)

## Guitar Amp

Adds preamp drive and cabinet coloration to a direct guitar. Set **Preamp dB** for the amount of drive and **Cabinet tone Hz** for the high end.

![Guitar Amp showing preamp level, cabinet tone and wet level](../images/plugins/guitar-amp.png)

## Electric Guitar Rig

Set **Threshold** on the compressor pedal, then balance **Drive** and **Amp mix** on the amp. Alternate light and heavy picking to hear the difference.

![Electric Guitar Rig — rust-red compressor pedal beside the drive, cabinet, mix and output controls on the amp](../images/plugins/electric-guitar-rig.png)

## Acoustic Guitar Rig

Use **Notch** on the green EQ pedal to find a resonant body frequency and **Depth** to reduce it. Adjust **Air** and **Room** on the cabinet to finish the sound.

![Acoustic Guitar Rig — green three-knob EQ pedal and a wood-trimmed acoustic amp with Air and Room](../images/plugins/acoustic-guitar-rig.png)

## Bass Rig

Use **Threshold** on the compressor pedal to control accented notes. On the metal-grille amp, adjust **Drive** and **Amp blend** to add harmonics while retaining the bass foundation.

![Bass Rig — blue compressor pedal next to the metal-grille bass amp](../images/plugins/bass-rig.png)

## Effect Rack

Sends the same audio into parallel effect chains. Add a chain with **+ Effect layer**, then use **Layer level** to balance, for example, a short reverb against a longer echo.

![Effect Rack showing parallel layers with a level control and serial inserts](../images/plugins/effect-rack.png)

<a id="super-knobber-reverb"></a>

## Visual Reverb

Choose a space, source profile and style. Dry / Wet, Decay, Pre Delay and Output stay visible above the detail pages. On a return, use 100% wet. The IN, WET and OUT meters show the peaks of the input, the reverb contribution after mixing, and the combined output.

Use the analyzer to compare input with wet, hear and see the effect of input filtering or post EQ, inspect the five decay targets, or follow a tail in the wet history and stereo waveform. Changing pre-delay blends the two delay positions over 20 ms.

For a tail comparison, play a short hit and stop the input. Select the wet RMS and stereo correlation display. RMS follows the average wet level. Correlation shows how similar the left and right tails are. The five RT60 values are the decay targets for each band.

![Visual Reverb showing input and wet spectrum, peak meters and reflection controls](../images/plugins/super-knobber-reverb.png)

[Signal path and controls](super-knobber-reverb.en.md)

[Return to the plug-in guide](en.md)
