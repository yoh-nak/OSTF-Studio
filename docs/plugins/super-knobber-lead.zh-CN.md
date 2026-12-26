# Asterism

[![English](../images/navigation/lang-en.svg)](super-knobber-lead.en.md) [![日本語](../images/navigation/lang-ja.svg)](super-knobber-lead.md) [![Español](../images/navigation/lang-es.svg)](super-knobber-lead.es.md) [![简体中文](../images/navigation/lang-zh.svg)](super-knobber-lead.zh-CN.md)

[插件目录](zh-CN.md) · [Studio 操作手册](../manual/zh-CN.md)

在风格菜单选择 **Lead / GM** 或 **Pad / GM**，两组共用三路声源。调整 **String Mix** 可为 Lead 音色加入弓弦层。

按住音符并横向拖动 OSC 曲线，可从三角波过渡到锯齿波与脉冲波。明亮曲线跟随当前声部。提高 **FM Mix** 后沿算子 6 的箭头查看调制路线，环形线表示反馈。

用高亮度、带驱动的音色比较 **Original rate** 与 **2x oversampling**。两种模式都向宿主报告 16 采样点延迟。通过宿主自动化或 **MIDI CC** 控制可用参数。 [参数范围与默认值](../../src/plugins/instruments/knobber/Controls.h)

![Asterism 操作界面](../images/plugins/super-knobber-lead.png)
