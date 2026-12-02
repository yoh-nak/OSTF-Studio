# 用 ChatGPT 创建 OSTF 并生成乐谱 PDF

[![English](../images/navigation/lang-en.svg)](chatgpt-files.en.md) [![日本語](../images/navigation/lang-ja.svg)](chatgpt-files.ja.md) [![Español](../images/navigation/lang-es.svg)](chatgpt-files.es.md) [![简体中文](../images/navigation/lang-zh.svg)](chatgpt-files.zh-CN.md)

[项目首页](../languages/zh-CN.md)

## 创建与编辑 OSTF

下载 [Evening Walk 示例](../../examples/chatgpt/evening-walk.ostf)，将其上传到 ChatGPT 或粘贴完整 JSON。如果对话可以读 JSON 但无法识别 `.ostf` 扩展名，可以上传扩展名为 `.json` 的副本。也可以告诉 ChatGPT 曲风、段落和乐器声部，并请它参照示例创建新曲。

```text
用附件作为 OSTF 的结构示例，创作 8 小节的四四拍爵士乐，96 BPM。
写主旋律和贝司，维持示例的 OSTF 版本和 PPQ。为事件分配唯一 ID，
检查小节范围、音符起点与时值。返回完整 OSTF。无法生成附件时，
返回一个代码块中的完整 JSON。
```

确定最终版本后，可从同一份 OSTF 生成分轨 MIDI，并在 Studio 中打开 OSTF 试听或修改。 [导入操作图解（英语）](chatgpt-files.en.md#apply-to-tracks) · [更多提示词（英语）](chatgpt-prompts.en.md)

## 从 OSTF 制作主旋律和弦谱或总谱 PDF

提供最终的 OSTF，让 ChatGPT 先确认小节范围、声部、采用的演奏版本，再生成可编辑的 MusicXML。如果对话环境提供制谱工具，也可同时生成可下载的 PDF。

```text
把附件转成排练用主旋律和弦谱。使用 OSTF 曲名。作曲、作词、编曲署名
分别填写 [姓名]，无资料的字段省略。A4 纵向，第 1–4 小节，Melody 用
高音谱号。按原事件的位置在谱表上方标和弦，已对齐的书面歌词写在音符下。
指定的音阶以文字显示。保留现有调号、拍号和速度，勿用音阶推断调号。
用实际音高；若演奏版本或反复结构不明确，先确认。输出 MusicXML。
能使用制谱工具时，同时生成 PDF，并核对小节、和弦和音符。
```

要制作合奏总谱，可指定 Melody 用高音谱号、Bass 用低音谱号，并按该顺序保留两条谱表与休止符。可以选择分谱或总谱，也可以给每个演奏者单独导出。检查署名、歌词对齐、音高、首末小节和分页。

如无法直接生成 PDF，在 MuseScore Studio 打开 MusicXML，选择 **文件 → 导出 → PDF**。如果只返回 XML 文本，以 UTF-8 另存为 `.musicxml`。 [打开 MusicXML](https://handbook.musescore.org/en_gb/file-management/working-with-musicxml-files) · [导出 PDF](https://handbook.musescore.org/it/file-management/file-export/)
