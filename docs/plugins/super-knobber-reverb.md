# Visual Reverb

[![English](../images/navigation/lang-en.svg)](super-knobber-reverb.en.md) [![日本語](../images/navigation/lang-ja.svg)](super-knobber-reverb.md) [![Español](../images/navigation/lang-es.svg)](super-knobber-reverb.es.md) [![简体中文](../images/navigation/lang-zh.svg)](super-knobber-reverb.zh-CN.md)

[図鑑の目次](README.md)

**用途と入出力**　モノ入力にはモノ出力、ステレオ入力にはステレオ出力で使えます。トラックのFX枠ではDry / Wetで原音と混ぜ、センド用リターンでは100% wetにして送り量を調整します。

曲の中で余韻を確認するには、リバーブが減衰する間にマスターを **周波数** と **ステレオ** に切り替えます。リバーブの画面では残響成分を、マスターでは曲全体の出力を読めます。[マスターの解析表示](../manual/README.md#master-analysis)

**Visual** は高品位エフェクトのシリーズです。標準の **Core Reverb** は部屋の広さ・ダンピング・ミックスの3つを操作できます。Visual Reverbでは、曲の代表的な部分を再生して **Listen (2 s)** を押します。提案された空間・残響時間・プリディレイ・ダンピングを確認し、**Apply** で試聴します。端末内でインサートまたはセンドに届いた音の低域・明るさ・強弱の変化を測り、ホストからテンポを取得できる場合は曲の拍に合わせて時間を計算します。Dry / Wetと出力ゲインは設定した値を保ちます。

**Tail spectrogram** は音を切った後に残る帯域を色で示します。**Wet / input band balance** は31帯域ごとのウェットと入力のレベル差です。中心より上の琥珀色はウェットが強い帯域、下の青緑色は入力が強い帯域で、表示範囲は±18 dBです。ラックのメーターには入力、リバーブ、出力のレベルが並びます。**Hold** を押すと、リバーブをかけたまま解析表示を止めて確認できます。

![Visual Reverbの操作画面](../images/plugins/super-knobber-reverb.png)

| 操作 | 聴きどころ・読み方 |
| --- | --- |
| 空間タイプ、素材、スタイル | 調整したい音場の出発点を選びます。短い打音だと残響の違いが分かりやすくなります。 |
| Pre Delay・Decay | 原音から残響が始まるまでの間隔と、残響が消えるまでの長さを調整します。 |
| Early Level・Tail Level | 最初に届く反射音と後続の余韻のバランスを取ります。 |
| 入出力のスペクトル・EQ比較 | 入力フィルターやポストEQを調整し、処理前後を比較します。 |
| WETピーク、RMS、相関 | ピークで瞬間的な大きさ、RMSで平均的な大きさ、相関で左右の似かよりを確認します。RT60の5帯域表示は設定上の減衰目標です。 |

曲を書き出す際は **曲末に残す余韻** を選び、最後の残響が収まる時間を確保します。[全コントロールの範囲と初期値](../../src/plugins/effects/knobber/Controls.h)
