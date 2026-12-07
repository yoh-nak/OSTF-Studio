# Visual Reverb

[![English](../images/navigation/lang-en.svg)](super-knobber-reverb.en.md) [![日本語](../images/navigation/lang-ja.svg)](super-knobber-reverb.md) [![Español](../images/navigation/lang-es.svg)](super-knobber-reverb.es.md) [![简体中文](../images/navigation/lang-zh.svg)](super-knobber-reverb.zh-CN.md)

[All plug-ins](en.md)

**Signal path.** Use matching mono or stereo input and output. On a track insert, mix the reverb with **Dry / Wet**. On a return, set it to 100% wet and adjust the track send.

To judge this return in the whole mix, open the master strip and switch between **Spectrum** and **Stereo** while a tail decays. The reverb editor shows the effect’s wet signal, and the master shows the combined output. [Read the master displays](../manual/en.md#master-analysis)

**Visual** is the premium effects series. **Core Reverb** is its three-control standard counterpart. Play a representative passage and press **Listen (2 s)**. Review the proposed space, decay, pre-delay and damping, then press **Apply** to audition. The assistant measures bass energy, brightness and level variation at the insert or send. Playback tempo sets the suggested timing when supplied by the host. Dry / Wet and output gain keep their current settings.

**Tail spectrogram** shows where energy lingers after a note ends. **Wet / input band balance** plots the level difference in 31 bands. Amber above the centre means wet predominates, teal below means the input predominates. The range is ±18 dB. The rack meters show the input, reverb and output levels. Select **Hold** to pause the analyzer display while the effect continues processing audio.

![Visual Reverb controls](../images/plugins/super-knobber-reverb.png)

| Control or display | How to use it |
| --- | --- |
| Space, source profile and style | Choose a starting point. Short hits make differences in the tail easier to hear. |
| Pre Delay and Decay | Adjust the gap after the dry sound and how long the tail rings. |
| Early Level and Tail Level | Balance the first reflections against the diffuse tail. |
| Spectrum and EQ comparisons | Compare the input filtering or post EQ before and after processing. |
| WET peak, RMS and correlation | Peak follows instantaneous level, RMS follows average level, and correlation shows left/right similarity. The five RT60 values are decay targets. |

When exporting a song, set **Effect tail after song end** long enough to hear the final decay. [Complete control ranges and defaults](../../src/plugins/effects/knobber/Controls.h)
