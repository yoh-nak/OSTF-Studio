# OSTF Tools

[![English](../images/navigation/lang-en.svg)](ostf-tools.en.md) [![日本語](../images/navigation/lang-ja.svg)](ostf-tools.md) [![Español](../images/navigation/lang-es.svg)](ostf-tools.es.md) [![简体中文](../images/navigation/lang-zh.svg)](ostf-tools.zh-CN.md)

[插件目录](zh-CN.md) · [Studio 操作手册](../manual/zh-CN.md)

通过与工具作用范围对应的扳手按钮打开工具。

[New Project Generator](#new-project-generator) · [OSTF Scale Editor](#ostf-scale-editor) · [OSTF Velocity Shaper](#ostf-velocity-shaper) · [OSTF Guitar Voicer](#ostf-guitar-voicer) · [OSTF Motif Expander](#ostf-motif-expander) · [OSTF Note Split](#ostf-note-split) · [OSTF Chord Trigger](#ostf-chord-trigger) · [OSTF Rhythm Generator](#ostf-rhythm-generator) · [OSTF Quantize](#ostf-quantize) · [OSTF Arpeggiator](#ostf-arpeggiator) · [OSTF Velocity Range](#ostf-velocity-range) · [OSTF Legato](#ostf-legato) · [OSTF Practice Drummer](#ostf-practice-drummer) · [OSTF Transpose](#ostf-transpose)

## New Project Generator

**开发版** · [源代码和操作手册](https://github.com/yoh-nak/OSTF-Studio/blob/codex/new-project-generator-development/docs/manual/en.md#generate-a-new-project)

在开发版安装时启用可选的 **New Project Generator** 组件，然后从 OSTF Tools 浏览器把它拖到编曲区或全局工具区。

1. 跨 **28 种风格** 搜索 **196 种曲式**，其中包括 City Pop、K-Pop、新灵魂乐和福音音乐。设定速度和拍号，调整段落及要创建的轨道。
2. 试听三个本地和弦方案，按段落编辑。提示词指南优先展示与歌曲风格相符的示例，并支持搜索。可切换本地、手动编辑和 AI 生成的方案进行比较。
3. 根据选定的和弦在本地或通过 AI 生成 MIDI 编曲。使用内置 GM 音源试听，可单独调整试听速度并查看播放游标。可放大轨道概览，应用草案后再为 MIDI 轨道分配乐器。

[![曲式与轨道](../images/new-project-generator-start.png)](../images/new-project-generator.png)

[![和弦方案和提示词指南](../images/new-project-generator-music.png)](../images/new-project-generator-music.png)

[![编曲草案与试听轨道](../images/new-project-generator-song.png)](../images/new-project-generator-song.png)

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

## OSTF Practice Drummer

**公开 Alpha 3 新增**

选择练习节奏并将其发送到自己的鼓音源，使用熟悉的鼓声练习。

![OSTF Practice Drummer 操作界面](../images/plugins/ostf-practice-drummer.png)

## OSTF Transpose

**公开 Alpha 3 新增**

更改半音移调量，演奏同一乐句以试听不同音区。

![OSTF Transpose 操作界面](../images/plugins/ostf-transpose.png)

[插件目录](zh-CN.md)
