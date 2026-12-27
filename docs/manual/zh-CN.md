# OSTF Studio 入门

[![English](../images/navigation/lang-en.svg)](en.md) [![日本語](../images/navigation/lang-ja.svg)](README.md) [![Español](../images/navigation/lang-es.svg)](es.md) [![简体中文](../images/navigation/lang-zh.svg)](zh-CN.md)

[项目首页](../languages/zh-CN.md)

1. 从[项目首页](https://github.com/yoh-nak/OSTF-Studio/releases/tag/v1.0.0-public-alpha.4)下载 Studio。启动应用后，在 **Settings** 选择音频和 MIDI 设备。
2. 选择 **File → Demo songs → Paper Lantern Replies**，点击 **Play**。**Live Session** 按段落显示不同演奏版本，**Piano Roll** 可查看音符。
3. 用 **File → Open project…** 打开 `.ostf` 文件。保存为 OSTF 可共享乐谱；保存为 OSTFP 可保留 Studio 的制作配置。
4. 在插件浏览器中查找乐器或效果，并拖到适用的轨道。选择 **OSTF Tools** 可筛选作曲与编配工具。

![OSTF Studio 的实时演奏界面](../images/development-preview/ostf-studio-live-session.png)

[用 ChatGPT 创建 OSTF 和乐谱 PDF](chatgpt-files.zh-CN.md) · [插件图鉴](../plugins/zh-CN.md) · [完整手册（英语）](en.md)

<a name="chord-roll"></a>

## 编辑和弦声部

选择 **File → Demo songs → Blue Hour Waltz**。在编曲视图的 **Chord** 行点击第一个 **Dm7**，然后在下方钢琴卷帘中将最高音向上拖动一个半音。和弦的起点和时长保持不变。上下拖动音符下方的力度控制点即可单独调整该音的力度。要修改和弦标记，请在左侧面板选择 **Edit value...**。

![钢琴卷帘中用不同颜色标出的 Dm7 和弦音](../images/chord-voicing.png)

<a name="track-freeze"></a>

## 冻结和解冻轨道

停止播放。在 Arrangement 或 Mixer 中右键单击轨道标题并选择 **Freeze track**。渲染完成后，Arrangement 中的轨道名会显示 **[Frozen]**。从同一菜单选择 **Unfreeze track** 可恢复原来的音源和效果处理。批量操作可用 **Track → Freeze all tracks** 或 **Track → Unfreeze all tracks**。

在正常的 Arrangement 播放中，Studio 会临时复用音源和轨道插入效果处理后的音频，仍可调整音量、声像和发送。共享同一音源的轨道会一起冻结。批量操作会跳过外部 MIDI、涉及侧链的轨道，以及没有可播放音源的 MIDI 轨道。缓存仅用于当前打开的会话，音符、演奏版本和音频片段仍保留在项目中。

![Arrangement 中显示已冻结的两条音频轨道](../images/track-freeze-development.png)
