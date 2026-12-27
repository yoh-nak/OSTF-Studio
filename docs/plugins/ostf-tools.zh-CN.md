# OSTF Tools

[![English](../images/navigation/lang-en.svg)](ostf-tools.en.md) [![日本語](../images/navigation/lang-ja.svg)](ostf-tools.md) [![Español](../images/navigation/lang-es.svg)](ostf-tools.es.md) [![简体中文](../images/navigation/lang-zh.svg)](ostf-tools.zh-CN.md)

[插件目录](zh-CN.md) · [Studio 操作手册](../manual/zh-CN.md)

通过与工具作用范围对应的扳手按钮打开工具。

[New Project Generator](#new-project-generator) · [Scale Guide](#scale-guide) · [CAGED Guitar Chord Scale Guide](#caged-guitar-chord-scale-guide) · [Chord Voicing Guide](#chord-voicing-guide) · [OSTF Scale Editor](#ostf-scale-editor) · [OSTF Velocity Shaper](#ostf-velocity-shaper) · [OSTF Guitar Voicer](#ostf-guitar-voicer) · [OSTF Motif Expander](#ostf-motif-expander) · [OSTF Note Split](#ostf-note-split) · [OSTF Chord Trigger](#ostf-chord-trigger) · [OSTF Rhythm Generator](#ostf-rhythm-generator) · [OSTF Quantize](#ostf-quantize) · [OSTF Arpeggiator](#ostf-arpeggiator) · [OSTF Velocity Range](#ostf-velocity-range) · [OSTF Legato](#ostf-legato) · [OSTF Practice Drummer](#ostf-practice-drummer) · [OSTF Transpose](#ostf-transpose)

## New Project Generator

**开发版** · [源代码和操作手册](https://github.com/yoh-nak/OSTF-Studio/blob/codex/new-project-generator-development/docs/manual/en.md#generate-a-new-project)

在开发版安装时启用可选的 **New Project Generator** 组件，然后从 OSTF Tools 浏览器把它拖到编曲区或全局工具区。

1. 跨 **28 种风格** 搜索 **196 种曲式**，其中包括 City Pop、K-Pop、新灵魂乐和福音音乐。设定速度和拍号，调整段落及要创建的轨道。
2. 试听三个本地和弦方案，按段落编辑。提示词指南优先展示与歌曲风格相符的示例，并支持搜索。可切换本地、手动编辑和 AI 生成的方案进行比较。
3. 根据选定的和弦在本地或通过 AI 生成 MIDI 编曲。使用内置 GM 音源试听，可单独调整试听速度并查看播放游标。可放大轨道概览，应用草案后再为 MIDI 轨道分配乐器。

[![曲式与轨道](../images/new-project-generator-start.png)](../images/new-project-generator.png)

[![和弦方案和提示词指南](../images/new-project-generator-music.png)](../images/new-project-generator-music.png)

[![编曲草案与试听轨道](../images/new-project-generator-song.png)](../images/new-project-generator-song.png)

## Learning Tools

**开发版**

给有音高的 MIDI 轨道分配一个乐器。从 **Plug-ins → OSTF Tools** 将指南拖到该轨道，也可以通过轨道的扳手菜单打开。试听使用轨道乐器，独立于乐谱和项目的播放位置。学习设置随 OSTFP 项目的工具槽保存。

### Scale Guide

在钢琴、吉他和贝斯视图中查看音阶音与音级。对于支持的七声音阶，可以学习各级的三和弦及七和弦。试着从 C 大调切换到 D 多利亚，比较相同音集在主音改变后的听感。

[![Scale Guide 中的键盘、同音集调式和各级七和弦](../images/plugins/scale-guide.png)](../images/plugins/scale-guide.png)

### CAGED Guitar Chord Scale Guide

沿指板查看 C、A、G、E、D 五种指型，以及高低把位的音阶叠加。在 C 大调中试听开放 C 指型和相邻 A 指型，可看出哪些音留在相同的弦和品位，哪些音在不同弦上保持相同音高。

[![CAGED 指板以及 C 和 A 指型对比](../images/plugins/caged-guide.png)](../images/plugins/caged-guide.png)

### Chord Voicing Guide

选择和弦、学习用乐器、风格、演奏者人数和技巧，查看各只手或各声部的分配。选择 Cmaj7 的 **Drop 2**，查看降低八度的音，并试听密集排列与开放排列。移调乐器同时显示实际音高和记谱音高，也可以切换等音拼写。

[![Chord Voicing Guide 的 Drop 2 对比、键盘和双手分配](../images/plugins/chord-voicing-guide.png)](../images/plugins/chord-voicing-guide.png)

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
