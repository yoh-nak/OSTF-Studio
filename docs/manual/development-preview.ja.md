# OSTF Studio 公開アルファ4の画面ガイド

[![English](../images/navigation/lang-en.svg)](development-preview.en.md) [![日本語](../images/navigation/lang-ja.svg)](development-preview.ja.md)

[ユーザーマニュアル](README.md) · [全プラグイン](../plugins/README.md)

Windows x64版の画面で操作を紹介します。画像の英語表記と同じボタンを探しながら、デモ曲で試せます。

## DAW

**Paper Lantern Replies** をライブセッションで開きます。左の **Am9** が現在のコード、右の **Fmaj9** が次のコードです。セクションとトラックが交わるセルでテイクを選び、下のピアノロールで音符を確認できます。

![ライブセッションとピアノロール](../images/development-preview/ostf-studio-live-session.png)

[コードの構成音を編集する](README.md#chord-roll) · [Blue Hour Waltz](../../examples/demo-songs/blue-hour-waltz-shared-gm.ostfp)

![Dm7の構成音を色分けしたピアノロールと左側の適合率](../images/chord-voicing.png)

**Paper Lantern Replies** の **Lead Vocal** では、上段の **Display lyrics** に表示用の歌詞、下段の **Pronunciation** に音符ごとの読みが並びます。

![Display lyrics / Pronunciation](../images/lyric-header.png)

![発音歌詞と歌唱表現を設定するピアノロール](../images/development-preview/vocal-piano-edit.png)

## 録音とミックス

トラックを選択し、左側のインスペクターの **IN** で録音元を選びます。録音前に入力メーターを確認し、再生時はミックス表示で出力を確認します。アレンジとミキサーでは個別にアナライザーを選べます。

![オーディオ入力の左右のレベルを示す IN メーター](../images/development-preview/recording-input-strip.png)

![インスペクターの入力、出力、パン、センドとフェーダー](../images/development-preview/track-mixer-module.png)

## オーディオ音程とMIDI表現の編集

録音したフレーズを音程ピアノロールに表示すると、元の波形を見ながらノートの音程と長さを調整できます。MIDIクリップは **CC 11** などの演奏データをノートと一緒に確認できます。

![元の波形と音程ピアノロール](../images/development-preview/audio-pitch-study.png)

![CC 11を表示したMIDIクリップ](../images/development-preview/cc-expression.png)

## OSTF Tools

**プラグイン → OSTFツール** で青紫のスパナが付いた機材に絞り、目的のトラックへドラッグします。**Transpose** でフレーズの音域を変え、**Motif Expander** でピアノロールの選択範囲から変奏を作れます。採用候補を聴き比べるにはテイク視聴を使います。**Scale Editor** はスケールやコードのグローバルレーンに配置できます。

![OSTF Toolsで絞り込んだプラグインブラウザー](../images/development-preview/ostf-tools-browser.png)

この画面ではNote SplitとScale Editorを検出しています。利用できるツールはインストールしたVST3に応じて変わります。音符を分割するには、対象ノートをピアノロールで選んで **Note Split** を開きます。 [Note Splitの操作](../plugins/ostf-tools.md#ostf-note-split)

目的に合わせて使い方を選べます。 [Transpose](../plugins/ostf-tools.md#ostf-transpose) · [Motif Expander](../plugins/ostf-tools.md#ostf-motif-expander) · [Scale Editor](../plugins/ostf-tools.md#ostf-scale-editor)

## 音源プラグイン

基本音源は **AN Synth**（アナログ）、**WT Synth**（ウェーブテーブル）、**FM Synth** です。**PM Synth Guitar / Organ / Piano** は物理モデリングの3機種です。**Asterism** はLeadとPadの376プリセットを収録しています。演奏中の波形は手前、モーフを少し動かしたときの波形は奥に表示されます。FM図の矢印でオペレーターから発音側への経路を追えます。

![シンセと物理モデリング音源の一覧](../images/development-preview/flagship-browser.png)

![Asterismのオシレーター波形とFM経路](../images/development-preview/super-knobber-lead.png)

Guitarでは弦・胴・ピックアップを、Organではドローバーとロータリースピーカーを、Pianoではハンマー・弦・共鳴を調整できます。

![PM Synth Guitar](../images/development-preview/super-knobber-guitar.png)

![PM Synth Organ](../images/development-preview/super-knobber-organ.png)

![PM Synth Piano](../images/development-preview/super-knobber-piano.png)

## Visual Reverb

残響の長さや帯域をスペクトログラムで確認し、入力とウェットの帯域差も確認できます。**Hold** で解析表示を止めて、再生を続けながら確認できます。曲に合う空間を探すには **Listen (2 s)** で入力を測定し、提案された空間・減衰・プリディレイ・ダンピングを **Apply** で試します。標準の空間系は **Core Reverb** と **Core Delay** です。

![入力・残響・出力メーターと残響スペクトログラム](../images/development-preview/visual-reverb.png)

![FXで絞り込んだVisual Reverbの検索結果](../images/development-preview/visual-reverb-browser.png)

![Core Reverb](../images/development-preview/core-reverb.png)

![Core Delay](../images/development-preview/core-delay.png)
