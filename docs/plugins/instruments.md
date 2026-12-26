# インストゥルメント

[![English](../images/navigation/lang-en.svg)](instruments.en.md) [![日本語](../images/navigation/lang-ja.svg)](instruments.md) [![Español](../images/navigation/lang-es.svg)](instruments.es.md) [![简体中文](../images/navigation/lang-zh.svg)](instruments.zh-CN.md)

[図鑑の目次](README.md) · [Studio操作マニュアル](../manual/README.md)

開発版ではLeadとPadをAsterismに統合し、物理モデリング音源をPM Synth Guitar、Organ、Pianoと表示します。 [開発版の操作画面](../manual/development-preview.ja.md#音源プラグイン)

[OSTF Studio](#ostf-studio) · [GM Sound Module](#gm-sound-module) · [OSTF Formant Singer](#ostf-formant-singer) · [FM Synth](#fm-synth) · [AN Synth](#an-synth) · [WT Synth](#wt-synth) · [Drum Machine](#drum-machine) · [Instrument Rack](#instrument-rack) · [Asterism](#asterism) · [PM Synth Piano](#pm-synth-piano) · [PM Synth Organ](#pm-synth-organ) · [PM Synth Guitar](#pm-synth-guitar)

## OSTF Studio

いつものDAWでOSTFの曲全体を演奏するワークステーションです。公開アルファ2のインストーラーで **OSTF Studio (VST3)** を選び、DAWの音源枠で開きます。まず「Paper Lantern Replies」を読み込み、ホストの再生ボタンで伴奏を鳴らしてください。

ギターパートを比較するには「Copper Mile」を開きます。冒頭の各テイクにあるヘッドホンで試聴し、採用する演奏を選べます。

![OSTF Studioの画面。ホスト追従ボタン、アレンジ、ピアノロール](../images/plugins/ostf-studio.png)

[詳しい操作と入出力](ostf-studio.md)

## GM Sound Module

複数のMIDIチャンネルを1台で鳴らせる16パートの音源です。以下の画面は開発版のものです。

**16-Part Mixer** では、全16チャンネルの音色・音量・パン・エクスプレッション・ミュート・ソロを一画面で操作できます。上段のメーターと **Playing Ch** で発音中のパートを確認できます。付属デモ **Blue Hour Waltz (Shared GM)** を9小節目から再生すると、ドラムのチャンネルと共有音源の出力を見比べられます。

![GM Sound Moduleの16パートミキサー](../images/plugins/gm-sound-module-mixer.png)

ミキサーのチャンネル番号をクリックするか、**Part Detail** でチャンネルを選びます。パートごとにバンクのMSB・LSB、移調、微調律、ピッチベンド幅とセント、サステインを設定できます。**System / All Parts** の音量と調律は全パートに適用されます。**Load SoundFont** でSF2を読み込み、**Factory bank** で標準バンクに戻せます。選んだバンクに目的のバリエーションがなければ基本音色にフォールバックします。

![GM Sound Moduleのパート詳細設定と全体設定](../images/plugins/gm-sound-module-part.png)

## OSTF Formant Singer

OSTFの旋律と歌詞を歌わせる音源です。普段のDAWでは **Load OSTF** で歌詞と音符のある曲を開き、歌唱パートを選んで再生します。公開アルファ3の **Vocal expression depth** で歌い出しのアクセントや語尾のフォール、しゃくり、ビブラートのかかり具合を調整できます。

短いフレーズでは、表示歌詞に英単語、対応する発音歌詞にカタカナを入れたボーカルパートを試せます。デモの **Paper Lantern Replies** のコーラスで、短い子音のつながりと伸ばした母音を聴き比べられます。

「Paper Lantern Replies」のLead Vocalを選ぶと、ピアノロールの発音入力で1音の読みを変更して試せます。

開発版では、再生中の**歌唱入力（Vocal Input）**に、ノートに割り当てた歌詞、現在の音素、音程、MIDIチャンネルを表示します。**Received Expression**ではCC11、ノートに設定したビブラート・しゃくり・フォール・アクセントの量と、MIDIピッチベンドを確認できます。**Recent Articulation**には直前の発音やブレスが並びます。Studioで歌唱トラックを再生するか、OSTFを読み込んでホストからパートを再生します。歌詞の割り当てがないMIDIノートも確認できます。

![日本語の受信歌詞、音素、歌唱表現と直近の発音履歴を表示したOSTF Formant Singer](../images/plugins/ostf-formant-singer-monitor.png)

## FM Synth

プリセットで変調比を選び、**Tone** を動かしてみてください。画面には発音開始時の変調波と、その変調をかけた波形が重なります。

同じ音を伸ばして音色を変え、次に高い音でも試すと倍音の変化を聴き取りやすくなります。

![FM Synth — Glass Keysの変調波と出力波形、変調比2対1、Toneノブ](../images/plugins/fm-synth.png)

<a id="analog-synth"></a>

## AN Synth

木製サイドパネルの内側に、発音開始時のローパス特性を表示します。**Tone** を上げてカーブの折れ曲がりが高域側へ移る様子を見ながら、同じベースラインを弾いてみてください。

ベースラインのエンベロープは、伸ばした低音と短い連打の両方で聴くと決めやすくなります。

![AN Synth — Round Bassのローパス特性を示す琥珀色の画面と木製の側板](../images/plugins/analog-synth.png)

<a id="wavetable-synth"></a>

## WT Synth

**Tone** を動かすと、積層表示の中で基準位置の波形が明るく浮かびます。**Air Pad** と **Digital Stab** を切り替えて、音の動きも聴き比べてください。

コードを伸ばしてテーブル位置を動かし、主旋律と一緒に鳴らしても聞き取りやすい位置を探します。

![WT Synth — Air Padの波形を積み重ねて描画し、基準位置15%を強調した画面](../images/plugins/wavetable-synth.png)

## Drum Machine

公開アルファ3の12パッドはクリックで試聴でき、対応するMIDIノートを受けると点灯します。

MIDIノートをキック、スネア、ハイハットなどに割り当てるドラム音源です。同じパターンを **Studio Kit** と **Tight Machine** で再生し、キットによる減衰の違いを比べられます。

キックとスネアをパッドで鳴らし、ステップに打ち込んだときの音と聴き比べます。

![Drum Machineの画面。Studio Kitプリセットと出力フェーダー](../images/plugins/drum-machine.png)

## Instrument Rack

1つのMIDI演奏で複数の音源を重ねます。**+ Instrument layer** で音源を2つ追加し、それぞれの **Layer level** で、たとえばピアノに薄くパッドを重ねられます。

最初に1レイヤーを鳴らし、同じコードを繰り返しながら2番目のレイヤーの音量を合わせます。

![Instrument Rackの画面。音源レイヤー、音量、インサートの操作欄](../images/plugins/instrument-rack.png)

<a id="super-knobber-lead"></a>
<a id="super-knobber-pad"></a>

## Asterism

M4L版LEAD v1.2の音色を、Studioや他のDAWのMIDIトラックで演奏できます。上部でジャンルとプリセットを選びます。たとえば **Lead / GM → GM 082 Lead 2 sawtooth** を選び、**FM / Table / Filter → Cutoff** を動かすと、原音の明るさを調整できます。ノブはDAWから直接オートメーションできます。

**Original rate** が初期設定です。高音で歪みを使うときは **2x oversampling** に切り替えて響きを比べられます。どちらもホストに報告するレイテンシーは16サンプルです。

プリセットを選ぶときはロングトーンと跳躍する2音を弾きます。後者でグライドのかかり方を確認できます。

![Asterismの画面。オシレーターとミキサー、ジャンルと音色の選択](../images/plugins/super-knobber-lead.png)

[詳しい操作と入出力](super-knobber-lead.md)

<a id="super-knobber-piano"></a>

## PM Synth Piano

**公開アルファ3で追加**

上部の88鍵が、3ボイスで押さえている音を示します。

**GM → GM 001 Acoustic Grand Piano** で3音の和音を弾き、ペダルを踏んだまま鍵盤を離します。**Damper**、**Sympathetic**、**Pedal Resonance** で離鍵後の響きを変えられます。エレピのアタックは **GM 005 Electric Piano 1** と聴き比べられます。PIANO v1.5の38分類・119音色を収録し、LEADと同じ操作で品質切替、MIDI CCの割り当て、エフェクトの調整ができます。

同じコードを弱く弾いたときと強く弾いたときの響きを聴いてから、Aメロやサビの音色を決めます。

![PM Synth Pianoのハンマー、弦、共鳴とダンパーの操作画面](../images/plugins/super-knobber-piano.png)

## PM Synth Organ

**公開アルファ3で追加**

上部に9本のドローバーの設定が表示されます。

**GM / Core → GM 017 Drawbar Organ** を選び、16′と8′のドローバーを手前に引いて低い倍音を加えます。和音を伸ばしたまま **Rotary Mix** と **Rotary Speed** を動かし、ロック、教会、リードの各プリセットとも聴き比べられます。元のv1.0から40分類・242音色を収録した3音ポリの音源です。エフェクト、MIDI CC割り当て、2倍オーバーサンプリングの操作はLEADと共通です。

同じ音色設定で伸ばした和音と裏拍の短い和音を弾き、曲中での聞こえ方を比較します。

![PM Synth Organ](../images/plugins/super-knobber-organ.png)

## PM Synth Guitar

**公開アルファ3で追加**

上部の指板に、演奏中の音を標準チューニングの開放弦から12フレットまでで弾ける位置が表示されます。同じ音が複数の弦に現れることがあります。

ジャンルと音色を選び、鍵盤でリフを弾きます。37ジャンル・296音色を収録しています。「Strings / Body」で弦とピックアップ、「Pick / Articulation」でミュートやスライド、「Amp / Cabinet」でアンプとマイクを調整できます。「Pedalboard」でManual wahを有効にすると、MIDI CC11でペダルを操作できます。

同じ短いリフでワウのペダル位置を2か所試し、ペダルを動かしたい区間にCC11を録音します。

![PM Synth Guitar](../images/plugins/super-knobber-guitar.png)
