# EQ・フィルター・ダイナミクス

[![English](../images/navigation/lang-en.svg)](eq-dynamics.en.md) [![日本語](../images/navigation/lang-ja.svg)](eq-dynamics.md) [![Español](../images/navigation/lang-es.svg)](eq-dynamics.es.md) [![简体中文](../images/navigation/lang-zh.svg)](eq-dynamics.zh-CN.md)

[図鑑の目次](README.md) · [Studio操作マニュアル](../manual/README.md)

周波数の偏り、音量差、他のトラックとの重なりを調整するときに使います。音を処理したいトラックかバスのFX枠に挿します。

[EQ](#eq) · [Parametric EQ](#parametric-eq) · [8-Band EQ](#8-band-eq) · [Graphic EQ](#graphic-eq) · [Dynamic EQ](#dynamic-eq) · [Filter](#filter) · [High-Pass Filter](#high-pass-filter) · [Low-Pass Filter](#low-pass-filter) · [Compressor](#compressor) · [Bus Compressor](#bus-compressor) · [Multiband Compressor](#multiband-compressor) · [Multiband Bus Compressor](#multiband-bus-compressor) · [Limiter](#limiter) · [Gate](#gate) · [De-Esser](#de-esser) · [Unmask](#unmask) · [Visual Mic](#visual-mic) · [Visual Pickup](#visual-pickup) · [Visual Noise Gate](#visual-noise-gate) · [Visual Noise Cancel](#visual-noise-cancel) · [Visual Rider](#visual-rider)

対応エフェクトの **MIDI CC** では、パラメーターを選んでコントローラーを動かすと、チャンネルとCC番号が登録されます。エフェクトにもMIDIが届くようにホストでルーティングしてください。割り当て済みの項目から再学習・解除ができ、設定はそのインスタンスに保存されます。

迷ったら、帯域の音量を整えるにはEQ、音量の山を抑えるにはCompressor、キックや歌のために別トラックの帯域を空けるにはUnmaskから試せます。

音色全体のバランスには3バンドのEQ、特定の共鳴にはParametric EQ、特定の音だけで目立つ共鳴にはDynamic EQが向いています。

ボーカルは子音をDe-Esserで、フレーズ全体の強弱をCompressorで確認します。ドラム全体にはBus Compressorを試し、キックが突出するときはMultiband Bus Compressorの低域も比較します。

## EQ

公開アルファ3では、低域・中域・高域のいずれかのフェーダーを動かすと、周波数ごとに設定したゲインがグラフに表示されます。隣のピークメーターは、実際に音を通したときの出力レベルを示します。

低域・1 kHz付近・高域を3つのノブで調整します。音色の輪郭を手早く変えたいときは、まず **Mid 1 kHz dB** を少し上下してみてください。

![EQの画面。ローシェルフ、1 kHzの中域、ハイシェルフ](../images/plugins/eq.png)

## Parametric EQ

4バンドそれぞれで周波数、ゲイン、帯域幅を設定できます。1つのバンドの **Hz** で気になる響きを探し、**dB** と **Q** で削る深さと幅を決めます。

![Parametric EQの画面。各帯域の周波数、ゲイン、Q](../images/plugins/parametric-eq.png)

## 8-Band EQ

ボーカルや楽器の複数の響きを個別に整えられる8バンドEQです。各バンドの **Hz・dB・Q** を独立して設定できるため、狭いカットと広いブーストを同時に使えます。

![8-Band EQの画面。8帯域の周波数、ゲイン、帯域幅](../images/plugins/8-band-eq.png)

## Graphic EQ

周波数が固定された10本のフェーダーで音色を描くように調整します。低い帯域から1本ずつ動かすと、どの帯域が音の厚みや明るさを担うかを確認できます。

![Graphic EQの画面。周波数別に並ぶ10本のフェーダー](../images/plugins/graphic-eq.png)

## Dynamic EQ

対象の帯域が強く鳴ったときだけ、その帯域を抑えます。**Detector Hz** で響きの中心を選び、**Threshold** と **Maximum cut** で働き始める音量と最大の削り幅を決めます。

![Dynamic EQの画面。検出帯域、しきい値、最大カット量、リリース](../images/plugins/dynamic-eq.png)

## Filter

ローパス、バンドパス、ハイパスの間を連続的に動かせるフィルターです。音を伸ばしたまま **Low / band / high** と **Cutoff Hz** を動かすと、通過する帯域が変わります。

![Filterの画面。カットオフ、レゾナンス、フィルターの種類](../images/plugins/filter.png)

## High-Pass Filter

低域を取り除いて上の帯域を通します。ボーカルやギターの低い振動音を聴きながら **Cutoff Hz** を上げ、音の厚みが残る位置を探します。

![High-Pass Filterの画面。カットオフ周波数とレゾナンス](../images/plugins/high-pass-filter.png)

## Low-Pass Filter

高域を落として音を暗くします。明るいパッドで **Cutoff Hz** を下げ、**Resonance Q** で境目の強調具合を変えてみてください。

![Low-Pass Filterの画面。カットオフ周波数とレゾナンス](../images/plugins/low-pass-filter.png)

## Compressor

大きい音を抑えて演奏の音量差を整えます。**Threshold dB** を下げて効き始める位置を探し、**Ratio** と **Release ms** で抑える量と戻り方を決めます。

![Compressorの画面。しきい値のフェーダー、レシオ、リリース](../images/plugins/compressor.png)

## Bus Compressor

ドラムや楽器グループ全体の強弱をまとめます。バスに挿して **Attack ms** で打音の先端を残し、**Wet %** で原音と混ぜます。

![Bus Compressorの画面。しきい値、レシオ、アタック、リリース、ウェット量](../images/plugins/bus-compressor.png)

## Multiband Compressor

低・中・高域の音量差を別々に抑えます。**Low split Hz** と **High split Hz** で境目を決め、たとえば低音だけに強めの圧縮をかけられます。

![Multiband Compressorの画面。クロスオーバーと帯域別の圧縮設定](../images/plugins/multiband-compressor.png)

## Multiband Bus Compressor

バス全体の強弱を3帯域で整え、処理音を原音に混ぜます。キックで低域が膨らむときは低域のしきい値を調整し、**Wet %** で効きを加減します。

![Multiband Bus Compressorの画面。クロスオーバーと低・中・高域の圧縮設定](../images/plugins/multiband-bus-compressor.png)

## Limiter

ピークの上限を決めるエフェクトです。チェーンの最後で **Ceiling dB** を決め、**Input gain dB** を上げながらピークの変化を確認します。

![Limiterの画面。シーリング、入力ゲイン、リリース](../images/plugins/limiter.png)

## Gate

休符やフレーズの隙間の小さい音を下げます。**Open dB** で開くしきい値を決め、**Release ms** を延ばして語尾やドラムの余韻を残します。

![Gateの画面。開閉のしきい値、アタック、リリース](../images/plugins/gate.png)

## De-Esser

ボーカルのサ行など、突出する高域を抑えます。**Detector Hz** を発音に合わせ、**Maximum cut dB** で子音を残せる深さにします。

![De-Esserの画面。検出周波数、帯域幅、最大カット量](../images/plugins/de-esser.png)

## Unmask

別のトラックが鳴る間、重なる帯域を伴奏側で下げます。たとえばギターに挿し、歌をサイドチェーンに送ると、**Max cut (dB)** で声のために空ける量を調整できます。

![Unmaskの画面。最大カット量、キー入力のしきい値、アタック、リリース](../images/plugins/unmask.png)

[プラグイン図鑑の目次に戻る](README.md)

## Visual Mic

**公開アルファ4に試作版を収録しています。公開アルファ3の配布版には含まれません。**

録音した声やマイク入力に挿し、録音に使ったマイクと目標のマイクを選びます。U 87 Aiのカーディオイドでは **Low cut** を入力と出力で個別に設定できます。**Proximity** は指向性マイクの近接効果を Reference／Near／Close の低域カーブで近似します。入力側の設定は補正EQに、出力側の設定は変換音に反映されます。上段のグラフは適用するEQを、下段は入力・補正後・変換後の実測スペクトルを表示します。

**Audition input**、**Flatten**、**Convert** で試聴位置を切り替えます。補正は各段およそ8 dBに制限されます。マイクのイラストは独自に描画し、メーカー資料へリンクしています。 [Shure SM57](https://www.shure.com/en-US/docs/guide/SM57) · [Shure SM58](https://www.shure.com/en-US/docs/guide/SM58) · [Neumann U 87 Ai](https://www.neumann.com/en/products/microphones/u-87-ai/)

![Visual Micの入力・補正・変換グラフ](../images/plugins/visual-mic.png)

## Visual Pickup

**公開アルファ4に試作版を収録しています。公開アルファ3の配布版には含まれません。**

クリーンなDI録音に挿し、**Electric guitar** または **Electric bass** を選びます。録音に近い入力ピックアップと試したい出力ピックアップを選び、**Audition input**、**Flatten**、**Convert** を比較します。上段は適用するEQ、下段は実測スペクトルです。イラストとカーブはピックアップの種類を表した独自のモデルです。

![Visual Pickupのピックアップ形状と入力・補正・変換グラフ](../images/plugins/visual-pickup.png)

アコースティック風の音にするには、**Acoustic body IR** を有効にし、**Load WAV IR** で利用権限のあるギターやベースのボディIRを読み込みます。0.5秒、1 MiB以内のモノラル／ステレオWAVに対応します。**Convert** を選び、補正後のDIとIR処理音の混合比を調整します。**Body EQ** と **Comp** はIR処理音に個別に適用でき、変化を下段のスペクトルで確認できます。上段は読み込んだIRの周波数応答です。WAVはプラグイン状態に保存され、IRが空の場合は補正後のDIが出力されます。

楽器のボディやピックアップに合うIRを選ぶと比較しやすくなります。IRで加えられるのは主にボディの共鳴で、弦の反応や生楽器の鳴り方は入力の演奏に依存します。Fishmanのガイドでは楽器に合わせたイメージの選択、DIとのブレンド、EQ、コンプを解説しています。 [Aura Spectrumガイド](https://www.fishman.com/wp-content/uploads/2025/06/Aura-Spectrum-User-Guide.pdf)

## Visual Noise Gate

**公開アルファ4に試作版を収録しています。公開アルファ3の配布版には含まれません。** ギター、ベース、キーボードなどのライン入力トラックに挿します。機材の音量と入力ゲインを演奏時のままにして、音を出さずに **Learn idle noise (2 s)** を押します。測定値を確認し、**Apply learned threshold** でゲートを有効にします。測定中に入力レベルが大きく変動したり、信号が小さすぎたりした場合は、入力を確認して再測定します。

グラフに入力の検出レベルとしきい値、右上に出力と減衰量を表示します。ゲートが開いた間は等倍で通し、約4 msの先読みで音の立ち上がりを保ちます。弱く弾くと音が途切れる場合は **Open threshold** を下げます。余韻を伸ばすには **Hold** や **Release** を長くし、切れ方を穏やかにするには **Reduction** を小さくします。演奏音と重なったノイズはゲートが開いている間も残ります。入力をモニターするとプラグインの先読み分だけ遅延が加わります。

![入力の履歴、しきい値、減衰量を表示するVisual Noise Gate](../images/plugins/visual-noise-gate.png)


## Visual Noise Cancel

**公開アルファ4に試作版を収録しています。公開アルファ3の配布版には含まれません。** 入力に合わせてモードを選びます。

- **Line** は電気的なハムやヒス向けです。機材を演奏時の音量にして音を止め、**Learn idle noise (2 s)** を押します。
- **Mic** はエアコンなど、マイクが拾った定常音向けです。録音時のマイク位置とゲインを保ち、歌い始める前に **Learn room noise (3 s)** を押します。歌声のほうが強い帯域では減衰を弱めます。

**Apply profile** を押して、**Input** と **Cleaned** を比較します。**Removed** で取り除いた成分を聴き、音符や子音が聞き取れる場合は **Maximum reduction** を下げます。学習したプロファイルはモードごとに保存されます。

入力、学習したノイズ、補正後の推定スペクトルを表示します。ノイズの見積もりより十分に強い帯域の減衰は小さくなります。弱い演奏音とノイズが同じ帯域に重なると、演奏音も減衰することがあります。48 kHzでは約43 msの処理遅延が加わるため、録音後の編集・ミックスに向いています。適用したプロファイルと設定は保存されます。入力ゲイン、ノイズの状態、サンプルレートが変わったら再学習します。

休符で信号全体を下げる用途には [Visual Noise Gate](#visual-noise-gate) を使えます。周波数ベースの方式は定常ノイズに向いており、変動が大きいノイズや演奏に重なる強いノイズでは音への影響が増えます。 [AudacityのNoise Reduction解説](https://manual.audacityteam.org/man/noise_reduction.html)

![Visual Noise Cancelの入力、ノイズプロファイル、補正後スペクトル](../images/plugins/visual-noise-cancel.png)


## Visual Rider

**公開アルファ4に試作版を収録しています。公開アルファ3の配布版には含まれません。** ボーカルやベースのトラックに挿し、ミックスを聴きながら **Target level** を設定します。フレーズの平均レベルに合わせてフェーダー相当のゲインを上下します。入力・出力・目標の推移をグラフで、適用中のゲインを右側のフェーダーとdB値で確認できます。

**Max boost** と **Max cut** で上下限、**Response** で追従の速さを調整します。**Ignore below** より小さい信号ではゲインを等倍に戻すので、休符のノイズを持ち上げにくくできます。**Ride enabled** で比較できます。先読みやピークリミッターを使わないため、強いアタックのあるトラックでは出力に余裕を持たせます。

![入力・出力と自動フェーダーの動きを表示するVisual Rider](../images/plugins/visual-rider.png)
