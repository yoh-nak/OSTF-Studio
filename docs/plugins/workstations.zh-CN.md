# 作曲工具与乐器

[![English](../images/navigation/lang-en.svg)](workstations.en.md) [![日本語](../images/navigation/lang-ja.svg)](workstations.md) [![Español](../images/navigation/lang-es.svg)](workstations.es.md) [![简体中文](../images/navigation/lang-zh.svg)](workstations.zh-CN.md)

[插件目录](zh-CN.md) · [Studio 操作手册](../manual/zh-CN.md)

[OSTF Studio](#ostf-studio) · [OSTF Scale Editor](#ostf-scale-editor) · [OSTF Velocity Shaper](#ostf-velocity-shaper) · [OSTF Guitar Voicer](#ostf-guitar-voicer) · [OSTF Motif Expander](#ostf-motif-expander) · [OSTF Note Split](#ostf-note-split) · [GM Sound Module](#gm-sound-module) · [OSTF Formant Singer](#ostf-formant-singer) · [FM Synth](#fm-synth) · [AN Synth](#an-synth) · [WT Synth](#wt-synth) · [Drum Machine](#drum-machine) · [Instrument Rack](#instrument-rack) · [Asterism](#asterism) · [PM Synth Piano](#pm-synth-piano) · [OSTF Chord Trigger](#ostf-chord-trigger) · [OSTF Rhythm Generator](#ostf-rhythm-generator) · [OSTF Quantize](#ostf-quantize) · [PM Synth Organ](#pm-synth-organ) · [OSTF Arpeggiator](#ostf-arpeggiator) · [OSTF Velocity Range](#ostf-velocity-range) · [OSTF Legato](#ostf-legato) · [PM Synth Guitar](#pm-synth-guitar) · [OSTF Practice Drummer](#ostf-practice-drummer) · [OSTF Transpose](#ostf-transpose)

## OSTF Studio

从 **File** 菜单打开 OSTFP。作为 VST3 乐器，Studio 接收 MIDI，可跟随宿主的走带位置，并输出立体声混音。在 **Copper Mile** 中用耳机按钮比较吉他录音片段。

[操作与参数指南](ostf-studio.zh-CN.md)

![OSTF Studio 操作界面](../images/plugins/ostf-studio.png)

## OSTF Scale Editor

查看段落和弦并试用音阶。通过轨道扳手打开工具，可先查看建议的应用位置，再确认应用。

![OSTF Scale Editor 操作界面](../images/plugins/ostf-scale-editor.png)

## OSTF Velocity Shaper

**公开 Alpha 3 新增**

在钢琴卷帘中选择音符，预览力度曲线，试听重音变化后再应用。

![OSTF Velocity Shaper 操作界面](../images/plugins/ostf-velocity-shaper.png)

## OSTF Guitar Voicer

**公开 Alpha 3 新增**

从和弦出发比较吉他把位，选择指法时查看空弦和音区。

![OSTF Guitar Voicer 操作界面](../images/plugins/ostf-guitar-voicer.png)

## OSTF Motif Expander

**公开 Alpha 3 新增**

选择乐句并试用仍能识别原动机的变体，在应用到录制版本前查看建议。

![OSTF Motif Expander 操作界面](../images/plugins/ostf-motif-expander.png)

## OSTF Note Split

**公开 Alpha 3 新增**

将所选音符拆成多个短音，预览每次起音的位置、时值和力度。

![OSTF Note Split 操作界面](../images/plugins/ostf-note-split.png)

## GM Sound Module

选择 GM 音色并试听。同一个模块可在多个 MIDI 通道上接收不同的节目设置。

![GM Sound Module 操作界面](../images/plugins/gm-sound-module.png)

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

## OSTF Chord Trigger

**公开 Alpha 3 新增**

按下 MIDI 音符触发已分配的和弦。切换和弦并比较输出音符的音区。

![OSTF Chord Trigger 操作界面](../images/plugins/ostf-chord-trigger.png)

## OSTF Rhythm Generator

**公开 Alpha 3 新增**

选择节奏型、按住音符，比较各次起音在小节内的分布。

![OSTF Rhythm Generator 操作界面](../images/plugins/ostf-rhythm-generator.png)

## OSTF Quantize

**公开 Alpha 3 新增**

选择网格，比较把起音移向节拍前后的演奏。

![OSTF Quantize 操作界面](../images/plugins/ostf-quantize.png)

## PM Synth Organ

**公开 Alpha 3 新增**

按住和弦并改变音栓设置，比较拉杆如何改变谐波比例。

![PM Synth Organ 操作界面](../images/plugins/super-knobber-organ.png)

## OSTF Arpeggiator

**公开 Alpha 3 新增**

按住和弦并比较琶音顺序。切换节拍细分以调整琶音速度。

![OSTF Arpeggiator 操作界面](../images/plugins/ostf-arpeggiator.png)

## OSTF Velocity Range

**公开 Alpha 3 新增**

调整力度上下限，在同一乐器上比较轻弹和重弹的效果。

![OSTF Velocity Range 操作界面](../images/plugins/ostf-velocity-range.png)

## OSTF Legato

**公开 Alpha 3 新增**

调整时值连接相邻音符，用可持续发声的音色试听。

![OSTF Legato 操作界面](../images/plugins/ostf-legato.png)

## PM Synth Guitar

**公开 Alpha 3 新增**

用不同力度演奏同一乐句，并用 CC11 试奏哇音，比较发音与琴弦响应。

![PM Synth Guitar 操作界面](../images/plugins/super-knobber-guitar.png)

## OSTF Practice Drummer

**公开 Alpha 3 新增**

选择练习节奏并将其发送到自己的鼓音源，使用熟悉的鼓声练习。

![OSTF Practice Drummer 操作界面](../images/plugins/ostf-practice-drummer.png)

## OSTF Transpose

**公开 Alpha 3 新增**

更改半音移调量，演奏同一乐句以试听不同音区。

![OSTF Transpose 操作界面](../images/plugins/ostf-transpose.png)

[插件目录](zh-CN.md)
