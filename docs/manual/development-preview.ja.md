# OSTF Studio 開発版の画面ガイド

[![English](../images/navigation/lang-en.svg)](development-preview.en.md) [![日本語](../images/navigation/lang-ja.svg)](development-preview.ja.md)

[ユーザーマニュアル](README.md) · [全プラグイン](../plugins/README.md)

Windows x64の開発版で、アレンジ、録音、OSTF Tools、音源、リバーブの操作を紹介します。公開アルファの操作と配布機材は、ユーザーマニュアルとプラグイン一覧で確認できます。

## DAW

ライブセッションではセクションとトラックが交差するセルからテイクを選び、下のピアノロールで音符や歌詞を編集できます。トラックのスパナはOSTF Tools、FXはエフェクト、フェーダーはミキサーを開きます。MIDIノートオンのベロシティーはトラック上部の **VEL** で確認できます。

![ライブセッションとピアノロール](../images/development-preview/ostf-studio-live-session.png)

![歌唱トラックのコントロールとレベル表示](../images/development-preview/track-tools.png)

![発音歌詞と歌唱表現を設定するピアノロール](../images/development-preview/vocal-piano-edit.png)

## 録音とミックス

入力先はミキサーのポップアップから選びます。オーディオトラックの録音ゲインと入力メーターを見ながらレベルを合わせ、下の出力メーターで再生結果を確認します。トラックと全体ミキサーのアナライザーはそれぞれ切り替えられます。

![録音ゲインと入力・出力のメーター](../images/development-preview/recording-input-strip.png)

![トラックのミキサーポップアップ](../images/development-preview/track-mixer-module.png)

## オーディオ音程とMIDI表現の編集

録音したフレーズを音程ピアノロールに表示すると、元の波形を見ながらノートの音程と長さを調整できます。MIDIクリップは **CC 11** などの演奏データをノートと一緒に確認できます。

![元の波形と音程ピアノロール](../images/development-preview/audio-pitch-study.png)

![CC 11を表示したMIDIクリップ](../images/development-preview/cc-expression.png)

## OSTF Tools

**プラグイン → OSTFツール** で青紫のスパナが付いた機材に絞り、目的のトラックへドラッグします。**Transpose** でフレーズの音域を変え、**Motif Expander** でピアノロールの選択範囲から変奏を作れます。採用候補を聴き比べるにはテイク視聴を使います。**Scale Editor** はスケールやコードのグローバルレーンに配置できます。

![OSTF Toolsで絞り込んだプラグインブラウザー](../images/development-preview/ostf-tools-browser.png)

この画面ではNote SplitとScale Editorを検出しています。利用できるツールはインストールしたVST3に応じて変わります。音符を分割するには、対象ノートをピアノロールで選んで **Note Split** を開きます。 [Note Splitの操作](../plugins/workstations.md#ostf-note-split)

目的に合わせて使い方を選べます。 [Transpose](../plugins/workstations.md#ostf-transpose) · [Motif Expander](../plugins/workstations.md#ostf-motif-expander) · [Scale Editor](../plugins/workstations.md#ostf-scale-editor)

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
