# 均衡、滤波与动态

[![English](../images/navigation/lang-en.svg)](eq-dynamics.en.md) [![日本語](../images/navigation/lang-ja.svg)](eq-dynamics.md) [![Español](../images/navigation/lang-es.svg)](eq-dynamics.es.md) [![简体中文](../images/navigation/lang-zh.svg)](eq-dynamics.zh-CN.md)

[插件目录](zh-CN.md) · [Studio 操作手册](../manual/zh-CN.md)

[EQ](#eq) · [Parametric EQ](#parametric-eq) · [8-Band EQ](#8-band-eq) · [Graphic EQ](#graphic-eq) · [Dynamic EQ](#dynamic-eq) · [Filter](#filter) · [High-Pass Filter](#high-pass-filter) · [Low-Pass Filter](#low-pass-filter) · [Compressor](#compressor) · [Bus Compressor](#bus-compressor) · [Multiband Compressor](#multiband-compressor) · [Multiband Bus Compressor](#multiband-bus-compressor) · [Limiter](#limiter) · [Gate](#gate) · [De-Esser](#de-esser) · [Unmask](#unmask) · [Visual Mic](#visual-mic) · [Visual Pickup](#visual-pickup) · [Visual Noise Gate](#visual-noise-gate) · [Visual Noise Cancel](#visual-noise-cancel) · [Visual Rider](#visual-rider)

## EQ

略微削减一个频段，在相近音量下与旁通时比较。

![EQ 操作界面](../images/plugins/eq.png)

## Parametric EQ

设置频率、增益和带宽，调整指定频段。

![Parametric EQ 操作界面](../images/plugins/parametric-eq.png)

## 8-Band EQ

使用八个频段调整音色，先对低频和中频做小幅调整。

![8-Band EQ 操作界面](../images/plugins/8-band-eq.png)

## Graphic EQ

移动固定频率的滑块，试听频谱平衡的变化。

![Graphic EQ 操作界面](../images/plugins/graphic-eq.png)

## Dynamic EQ

设置阈值，使问题频段过强时才触发该频段的调整。

![Dynamic EQ 操作界面](../images/plugins/dynamic-eq.png)

## Filter

切换滤波器类型，在循环播放中移动截止频率。

![Filter 操作界面](../images/plugins/filter.png)

## High-Pass Filter

提高截止频率以削弱低频噪声，同时保留轨道的厚度。

![High-Pass Filter 操作界面](../images/plugins/high-pass-filter.png)

## Low-Pass Filter

降低截止频率以柔化高频，并在完整混音中试听。

![Low-Pass Filter 操作界面](../images/plugins/low-pass-filter.png)

## Compressor

调节阈值和压缩比，查看增益衰减，并在相近音量下比较。

![Compressor 操作界面](../images/plugins/compressor.png)

## Bus Compressor

将它插入编组总线，调整起音时间，在控制整体电平时保留节奏冲击。

![Bus Compressor 操作界面](../images/plugins/bus-compressor.png)

## Multiband Compressor

分别压缩需要控制的频段，并监听其他频段的表现。

![Multiband Compressor 操作界面](../images/plugins/multiband-compressor.png)

## Multiband Bus Compressor

在总线上对各频段做适度调整，再与旁通状态比较。

![Multiband Bus Compressor 操作界面](../images/plugins/multiband-bus-compressor.png)

## Limiter

设置输出上限，观察最高峰处的增益衰减。

![Limiter 操作界面](../images/plugins/limiter.png)

## Gate

提高阈值以减弱乐句间的噪声，确认轻柔的起音仍能通过。

![Gate 操作界面](../images/plugins/gate.png)

## De-Esser

用 **Detector Hz** 定位齿音，再用 **Maximum cut dB** 限制最大衰减。

![De-Esser 操作界面](../images/plugins/de-esser.png)

## Unmask

将人声送入侧链输入，用 **Max cut (dB)** 在插入效果的轨道中为人声腾出空间。

![Unmask 操作界面](../images/plugins/unmask.png)

## Visual Mic

**公开 Alpha 4 原型。可在开发构建中试用。**公开 Alpha 3 安装包未包含此插件。

选择输入麦克风和目标麦克风。心形指向的 U 87 Ai 在输入端和输出端均可独立设置 **Low cut**。**Proximity** 模拟定向麦克风的近讲低频提升。上方显示 EQ，下方显示实测频谱。用 **Audition input**、**Flatten** 和 **Convert** 对比三种信号。每一级的调整限制在约 8 dB。

[U 87 Ai 厂商频响图](https://www.neumann.com/en/products/microphones/u-87-ai/)

![Visual Mic 操作界面](../images/plugins/visual-mic.png)

## Visual Pickup

**公开 Alpha 4 原型。可在开发构建中试用。**公开 Alpha 3 安装包未包含此插件。

把效果器插在干净的 DI 信号上，选择 **Electric guitar** 或 **Electric bass**。设置输入和目标拾音器，用 **Audition input**、**Flatten** 和 **Convert** 试听。若要加入原声琴体共鸣，启用 **Acoustic body IR**，加载不超过 0.5 秒、1 MiB 的单声道或立体声 WAV，再调整混合比例。**Body EQ** 和 **Comp** 作用于处理后的信号。WAV 随 VST3 状态保存，曲线和示意图采用通用模型。

请选择允许使用且与乐器类型相符的 IR。分析器显示各阶段的信号，IR 的上方曲线显示施加均衡和压缩前的响应。

![Visual Pickup 操作界面](../images/plugins/visual-pickup.png)

## Visual Noise Gate

**公开 Alpha 4 原型。** 公开 Alpha 3 安装包未包含此插件。

保持线路输入的演奏音量，停奏后按 **Learn idle noise (2 s)**，再按 **Apply learned threshold**。用 **Hold** 和 **Release** 保留尾音。门限在静音段衰减信号，开启时让信号通过。

![操作界面：Visual Noise Gate](../images/plugins/visual-noise-gate.png)

## Visual Noise Cancel

**公开 Alpha 4 原型。** 公开 Alpha 3 安装包未包含此插件。

用 **Line** 处理线路嗡声，在停奏时测量两秒。用 **Mic** 处理空调等稳定的室内噪声，保持录音用的麦克风位置和增益，在开唱前测量三秒。两种模式分别保存噪声轮廓。按 **Apply profile** 后用 **Removed** 检查是否同时削弱了演奏。48 kHz 时延迟约 43 毫秒。

![操作界面：Visual Noise Cancel](../images/plugins/visual-noise-cancel.png)

## Visual Rider

**公开 Alpha 4 原型。** 公开 Alpha 3 安装包未包含此插件。

按混音需要设定 **Target level**。自动推子升降左右声道共用的增益，图形显示输入、输出和推子动作。用 **Max boost** 和 **Max cut** 限制调整范围。低于 **Ignore below** 时，推子回到等倍增益。效果器没有前瞻延迟。

![操作界面：Visual Rider](../images/plugins/visual-rider.png)

[插件目录](zh-CN.md)
