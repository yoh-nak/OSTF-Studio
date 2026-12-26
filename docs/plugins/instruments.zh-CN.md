# 乐器

[![English](../images/navigation/lang-en.svg)](instruments.en.md) [![日本語](../images/navigation/lang-ja.svg)](instruments.md) [![Español](../images/navigation/lang-es.svg)](instruments.es.md) [![简体中文](../images/navigation/lang-zh.svg)](instruments.zh-CN.md)

[插件目录](zh-CN.md) · [Studio 操作手册](../manual/zh-CN.md)

[OSTF Studio](#ostf-studio) · [GM Sound Module](#gm-sound-module) · [OSTF Formant Singer](#ostf-formant-singer) · [FM Synth](#fm-synth) · [AN Synth](#an-synth) · [WT Synth](#wt-synth) · [Drum Machine](#drum-machine) · [Instrument Rack](#instrument-rack) · [Asterism](#asterism) · [PM Synth Piano](#pm-synth-piano) · [PM Synth Organ](#pm-synth-organ) · [PM Synth Guitar](#pm-synth-guitar)

## OSTF Studio

从 **File** 菜单打开 OSTFP。作为 VST3 乐器，Studio 接收 MIDI，可跟随宿主的走带位置，并输出立体声混音。在 **Copper Mile** 中用耳机按钮比较吉他录音片段。

[操作与参数指南](ostf-studio.zh-CN.md)

![OSTF Studio 操作界面](../images/plugins/ostf-studio.png)

## GM Sound Module

一个实例即可播放多个 MIDI 通道的 16 声部 General MIDI 音源。下图来自开发版本。

在 **16-Part Mixer** 中，可以在同一屏幕上调整全部 16 个通道的音色、音量、声像、表情、静音和独奏。顶部电平表和 **Playing Ch** 显示正在发声的声部。将 **Blue Hour Waltz (Shared GM)** 从第 9 小节开始播放，即可对照鼓组通道的活动和共享音源的音频输出。

![GM Sound Module 的 16 声部混音器](../images/plugins/gm-sound-module-mixer.png)

单击混音器中的通道编号，或在 **Part Detail** 中选择通道。每个声部可设置音色库的 MSB 和 LSB、移调、微调音、弯音范围（半音及音分）和延音。**System / All Parts** 的电平及调音作用于全部声部。用 **Load SoundFont** 载入 SF2，或用 **Factory bank** 恢复预置音色库。找不到变体时会回退到基础音色。

![GM Sound Module 的声部详细设置和系统设置](../images/plugins/gm-sound-module-part.png)

## OSTF Formant Singer

给旋律分配歌声音源，在 Studio 中编辑歌词和发音。更改音节与音符的对应关系后试听效果。

在开发版中，**Vocal Input** 显示与音符对齐的歌词、当前音素、音高和 MIDI 通道。**Received Expression** 显示 CC11、已写入的颤音、上滑音、下滑音、重音和 MIDI 弯音。**Recent Articulation** 显示最近的音节或换气。可在 Studio 中播放声乐轨，也可加载 OSTF 并用宿主控制播放。没有对齐歌词的 MIDI 音符也会显示。

![OSTF Formant Singer 显示接收的日语歌词、音素、表情和发音历史](../images/plugins/ostf-formant-singer-monitor.png)

## FM Synth

选择调制比，持续按住音符并调整 **Tone**。图形显示载波和调制后的信号。

![FM Synth 操作界面](../images/plugins/fm-synth.png)

## AN Synth

按住一个低音并调节 **Tone**，试听低通滤波变化如何影响亮度。

![AN Synth 操作界面](../images/plugins/analog-synth.png)

## WT Synth

比较 **Air Pad** 和 **Digital Stab**。按住和弦并调整 **Tone**，观察波表中的当前位置。

![WT Synth 操作界面](../images/plugins/wavetable-synth.png)

## Drum Machine

点击打击垫或发送 MIDI 音符，用 **Studio Kit** 和 **Tight Machine** 试听同一个节奏型。

![Drum Machine 操作界面](../images/plugins/drum-machine.png)

## Instrument Rack

添加两个响应同一次 MIDI 演奏的乐器层，按住和弦并调节 **Layer level**。

![Instrument Rack 操作界面](../images/plugins/instrument-rack.png)

## Asterism

选择 **Lead / GM** 或 **Pad / GM**。拖动 OSC 曲线改变波形，用 FM 图查看算子之间的调制路径。

[操作与参数指南](super-knobber-lead.zh-CN.md)

![Asterism 操作界面](../images/plugins/super-knobber-lead.png)

## PM Synth Piano

**公开 Alpha 3 新增**

踩下延音踏板演奏和弦，调整 **Damper**、**Sympathetic** 和 **Pedal Resonance** 比较尾音共鸣。

![PM Synth Piano 操作界面](../images/plugins/super-knobber-piano.png)

## PM Synth Organ

**公开 Alpha 3 新增**

按住和弦并改变音栓设置，比较拉杆如何改变谐波比例。

![PM Synth Organ 操作界面](../images/plugins/super-knobber-organ.png)

## PM Synth Guitar

**公开 Alpha 3 新增**

用不同力度演奏同一乐句，并用 CC11 试奏哇音，比较发音与琴弦响应。

![PM Synth Guitar 操作界面](../images/plugins/super-knobber-guitar.png)
