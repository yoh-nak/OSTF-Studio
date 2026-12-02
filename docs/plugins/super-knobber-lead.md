# Asterism

[![English](../images/navigation/lang-en.svg)](super-knobber-lead.en.md) [![日本語](../images/navigation/lang-ja.svg)](super-knobber-lead.md) [![Español](../images/navigation/lang-es.svg)](super-knobber-lead.es.md) [![简体中文](../images/navigation/lang-zh.svg)](super-knobber-lead.zh-CN.md)

[図鑑の目次](README.md)

MIDIトラックの音源に **Asterism** を選びます。ジャンル欄の **Lead / GM** と **Pad / GM** から両方のバンクを開けます。どちらも同じ3ボイスで演奏できます。リードに弦の音を重ねるには、Oscillators ページの **String Mix** を上げます。

音を伸ばしながらOSCの波形を左右にドラッグすると、三角波からのこぎり波、パルス波へ連続的に変わります。表示には発音中の位相・周波数・変調後のパルス幅を使います。**FM Mix** を上げ、右の図でオペレーター6から胴鳴り・タイン・ベルまでの変調経路をたどれます。6のループはフィードバックを示します。


手前の明るい波形は演奏中の状態に追従します。奥の波形で、モーフを少し動かしたときの形を見比べられます。

![Asterismの操作画面](../images/plugins/super-knobber-lead.png)

| 操作 | 聴きどころ |
| --- | --- |
| ジャンルとプリセット | GMのリードなど、376音色から演奏の出発点を選びます。 |
| オシレーターとミキサー | 波形・ピッチと各音源の量を決めます。少しずつ足すと、どの成分が音を太くしたか分かります。 |
| FM / Table / Filter | 長いノートを押しながらCutoffを動かし、アタックと明るさを調整します。 |
| AMP ENV・Portamento | 短い音の立ち上がりと、連続する音の間の滑り方を設定します。 |
| Original rate / 2x oversampling | 歪ませた高音を同じフレーズで比較できます。どちらもホストへ16サンプルの遅延を報告します。 |

対応パラメーターはDAWのオートメーション、または **MIDI CC** の学習で動かせます。[全コントロールの範囲と初期値](../../src/plugins/instruments/knobber/Controls.h)
