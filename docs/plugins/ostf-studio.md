# OSTF Studio

[![English](../images/navigation/lang-en.svg)](ostf-studio.en.md) [![日本語](../images/navigation/lang-ja.svg)](ostf-studio.md) [![Español](../images/navigation/lang-es.svg)](ostf-studio.es.md) [![简体中文](../images/navigation/lang-zh.svg)](ostf-studio.zh-CN.md)

[図鑑の目次](README.md)

**用途と入出力**　外部DAWのインストゥルメントトラックに読み込みます。ホストからMIDIと再生位置を受け、Studio内の楽曲をステレオで返します。音声入力・MIDI出力はありません。

公開アルファ3で **Copper Mile** を開くと、冒頭のギターテイクをヘッドホンボタンで試聴できます。聴き比べたメモを別のStudioセッションへ渡すには、ワークステーション内のファイルメニューからOSTFPを保存します。[テイクレーンとメモ](../manual/README.md#take-notes)

![OSTF Studioの操作画面](../images/plugins/ostf-studio.png)

1. DAWのVST3音源一覧から **OSTF Studio** を選び、Studio内のファイルメニューでOSTFPを開きます。
2. 左上のホスト追従を有効にしてDAWを再生します。Studio内蔵音源とFXを含んだ音がDAWのトラックへ戻ります。Studio内で個別に試聴するときは追従を解除します。
3. 公開アルファ2ではStudio内の音源枠、公開アルファ3ではトラックのスパナから **OSTF Scale Editor** を開いてコードにスケールを設定します。プロジェクト全体と追従設定は、ホストのプロジェクトを保存すると復元できます。

小節番号を一致させるには、曲頭の位置とテンポ・拍子マップを両方で揃えます。別のPCで同じ音を出すには曲で使う音源、FX、外部音色ライブラリーも必要です。
