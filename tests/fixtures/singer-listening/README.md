# 日本語歌唱の聴き比べ

## テンポ変更後の母音から再生する

最後の音の途中でテンポを2倍にし、アクセントの途中から再生した短い抜粋です。改善前は頭が弱く、改善後はその位置まで通して歌ったときと同程度のアクセントが聞こえます。同じ抜粋を作るには、試聴用コマンドの出力WAV名の後に下表の開始tickを指定します。

| 調整曲 | 開始tick | 譜面 | 改善前 | 改善後 |
| --- | ---: | --- | --- | --- |
| ガラス越しの朝 | 4896 | [OSTF](gestures/seek/glass.ostf) | [WAV](gestures/seek/glass-before.wav) | [WAV](gestures/seek/glass-after.wav) |
| 風を待つ | 4416 | [OSTF](gestures/seek/wind.ostf) | [WAV](gestures/seek/wind-before.wav) | [WAV](gestures/seek/wind-after.wav) |

## 音符の途中でテンポが変わる語尾

最後の音を伸ばし、その半分の位置でテンポを2倍にしています。後半に書く音の長さも2倍にしたので、耳で聴く母音の長さは一定テンポの作例と同じです。改善前は語尾がほぼまっすぐでした。改善後は、音が終わる前に指定したフォールが聞こえます。

| 調整曲 | テンポの変わる譜面 | 改善前 | 改善後 |
| --- | --- | --- | --- |
| ガラス越しの朝（100 → 200 BPM） | [OSTF](gestures/tempo/glass.ostf) | [WAV](gestures/tempo/glass-before.wav) | [WAV](gestures/tempo/glass-after.wav) |
| 風を待つ（126 → 252 BPM） | [OSTF](gestures/tempo/wind.ostf) | [WAV](gestures/tempo/wind-before.wav) | [WAV](gestures/tempo/wind-after.wav) |

## 「そ」「し」の子音を強める

子音を音符の頭から120 tickに割り当て、その区間だけを強く歌う指定です。「そ」の s と「し」の ɕ を聴き比べてください。続く母音の音量は同じです。

| 調整曲 | 編集できる譜面 | 改善前 | 改善後 |
| --- | --- | --- | --- |
| ガラス越しの朝「そー」 | [OSTF](gestures/consonant/glass.ostf) | [WAV](gestures/consonant/glass-before.wav) | [WAV](gestures/consonant/glass-after.wav) |
| 風を待つ「しろく」 | [OSTF](gestures/consonant/wind.ostf) | [WAV](gestures/consonant/wind-before.wav) | [WAV](gestures/consonant/wind-after.wav) |

## 伸ばした母音の途中でアクセントを付ける

最後の母音を伸ばしたまま、その半分の位置で少し強く歌う指定です。「ガラス越しの朝」は母音の開始から450 ms、「風を待つ」は約238 msで強くなります。改善前は音の出だしで強くなっていました。どちらもMei、表現量100%、エフェクトなしです。

| 調整曲 | 編集できる譜面 | 改善前 | 改善後 |
| --- | --- | --- | --- |
| ガラス越しの朝 | [OSTF](gestures/timing/glass.ostf) | [WAV](gestures/timing/glass-before.wav) | [WAV](gestures/timing/glass-after.wav) |
| 風を待つ | [OSTF](gestures/timing/wind.ostf) | [WAV](gestures/timing/wind-before.wav) | [WAV](gestures/timing/wind-after.wav) |

## 一音に複数の表現を重ねる

どちらの作例も最後の一音にアクセントとしゃくりを付け、後半にビブラートを入れ、語尾をフォールさせます。改善前は最後に記録したフォールだけが聞こえます。声はMei、表現量100%、リバーブなしです。

| 調整曲 | 同じ入力譜面 | 改善前 | 改善後 |
| --- | --- | --- | --- |
| ガラス越しの朝 | [OSTF](gestures/layers/glass.ostf) | [WAV](gestures/layers/glass-before.wav) | [WAV](gestures/layers/glass-after.wav) |
| 風を待つ | [OSTF](gestures/layers/wind.ostf) | [WAV](gestures/layers/wind-before.wav) | [WAV](gestures/layers/wind-after.wav) |

## ロングトーンの後半にビブラートを入れる

どちらの譜面でも、最後の母音をまっすぐ伸ばし、音符の中間からビブラートがかかるよう指定しています。同じ譜面の改善前と改善後を比べてください。「ガラス越しの朝」は最後の音の450ミリ秒後、「風を待つ」は238ミリ秒後が指定位置です。

| 曲 | 編集できる譜面 | 改善前 | 改善後 |
| --- | --- | --- | --- |
| ガラス越しの朝 | [OSTF](vibrato/late/glass.ostf) | [WAV](vibrato/baseline/glass.wav) | [WAV](vibrato/late/glass.wav) |
| 風を待つ | [OSTF](vibrato/late/wind.ostf) | [WAV](vibrato/baseline/wind.wav) | [WAV](vibrato/late/wind.wav) |

## 休符後の「そ」と「し」

下の各行は同じ歌詞、音符、テンポ、声種です。「そ」は100 BPM、「し」は126 BPMです。まず基準音声と自動配置を続けて聴き、休符の最後で子音が聞こえる時刻と、次の母音が拍に乗る位置を比べてください。2行とも開発用のフレーズです。

| 聴きどころ | 改善前 | 自動配置 | 譜面で子音を拍から120 tick指定 | 譜面で子音を拍の96 tick前に指定 |
| --- | --- | --- | --- | --- |
| 「そー」への入り | [WAV](onsets/baseline/glass.wav) | [WAV](onsets/automatic/glass.wav)・[譜面](onsets/automatic/glass.ostf) | [WAV](onsets/on-beat/glass.wav)・[譜面](onsets/on-beat/glass.ostf) | [WAV](onsets/pickup/glass.wav)・[譜面](onsets/pickup/glass.ostf) |
| 「しろく」の「し」 | [WAV](onsets/baseline/wind.wav) | [WAV](onsets/automatic/wind.wav)・[譜面](onsets/automatic/wind.ostf) | [WAV](onsets/on-beat/wind.wav)・[譜面](onsets/on-beat/wind.ostf) | [WAV](onsets/pickup/wind.wav)・[譜面](onsets/pickup/wind.ostf) |

たとえば100 BPM、960 PPQで120 tickは75ミリ秒です。3列目の自動配置では母音を拍に置き、4列目では拍で「ス」の摩擦音を始め、75ミリ秒後に「オ」に移ります。最後の列では摩擦音が60ミリ秒先行します。母音の長さや子音の位置を確かめるには、対応する譜面を開いて再生してください。

同じ OSTF を、付属の日本語声 Mei、パート 1、歌唱表現 100%、48 kHz、ブロック 256、モノラル 16 bit、エフェクトなしでレンダーした。WAV は曲頭から始まり、最後の音符の後に 250 ms の余韻を含む。音源は MMDAgent Project Team の HTS voice “Mei” から生成した Studio の CV バンクを使用。[音源のクレジットと CC BY 3.0 ライセンス](../../../assets/voices/LICENSE-Mei.txt)

| 調整曲 | 聴きどころ | 基準音声 | 更新後 |
| --- | --- | --- | --- |
| [ガラス越しの朝](glass.ostf)・100 BPM、C4–G4 | 冒頭の「が」、「あっさり」の摩擦、「うぇー」の入り | [WAV](audio/baseline/glass.wav) | [WAV](audio/candidate/glass.wav) |
| [風を待つ](wind.ostf)・126 BPM、C4–A4 | 「ウィン」の入り、同音の短音、「まっしろ」、最後の「く」の減衰 | [WAV](audio/baseline/wind.wav) | [WAV](audio/candidate/wind.wav) |

公開 WAV はゲイン調整前の原音。基準は `e3baa17`、歌唱処理はその親 `6195801` と同じ。音量を合わせて試聴するには下記のツールを使用する。

「ガラス越しの朝」の語間に吸気を1つ指定した版もある。2.46 秒付近を上の更新後の音声と聴き比べられる。[息継ぎ付き譜面](glass-inhale.ostf)・[息継ぎ付き WAV](audio/candidate/glass-inhale.wav)

### 最終評価用の3曲

| 譜面 | 聴きどころ |
| --- | --- |
| [川辺](holdout-river.ostf)・86 BPM、C4–A4 | 弱い歌い出し、同音の「そっと」、跳躍、伸ばした「りー」、息を取る間と最後の「を」。 |
| [星を追う](holdout-star.ostf)・138 BPM、D4–A4 | 速い「ほしを」、跳躍する「おって」、休符から歌い直す「あしたー」。 |
| [窓をあけて](holdout-window.ostf)・104 BPM、D4–A4 | 「あけて」と「かぜ」の間に強さ 0.44 の吸気を指定。最後の「ぶ」を緩やかなビブラートで伸ばす。 |

最終評価曲は調整や回帰テストに使わない。両システムで同じ歌詞、音高、開始、長さ、テンポを使う。比較対象には利用許諾のある日本語歌声を使い、製品・音源名と版、声種、音域、表現設定、手動調声の有無と内容を記録する。原則は手動調声なし。ドライでモノラル 48 kHz・16 bit PCM にそろえ、先頭休符を含む曲頭とファイル末尾を合わせる。設定を変えたら別の試行として扱う。

### 再現と配布

Synthesizer V 用の入力は Studio で評価譜面を開き、ファイルの「Synthesizer V (.svp)」書き出しでリードメロディーを選んでも用意できる。歌詞、音の位置と長さ、テンポを照合し、「窓をあけて」では吸気とビブラートの設定も原譜と照合して記録する。参照 WAV は使用する歌声の許諾に従い、歌声の周期音と非周期音の両方を含むドライトラックを書き出す。Studio 側の WAV には Formant Singer のネイティブレンダーを使用する。[Dreamtonics 公式レンダーマニュアル](https://sv2.docs.dreamtonics.com/en/render)

ブランチのルートから実行する。`ostf_singing_tests` は Release 実行ファイルのパスに置き換える。レンダー用の出力ディレクトリを先に作り、各 WAV に新しいファイル名を指定する。

```text
ostf_singing_tests --render-score tests/fixtures/singer-listening/glass.ostf output/glass.wav
ostf_singing_tests --render-score tests/fixtures/singer-listening/wind.ostf output/wind.wav
ostf_singing_tests --render-score tests/fixtures/singer-listening/holdout-river.ostf studio/holdout-river.wav
ostf_singing_tests --render-score tests/fixtures/singer-listening/holdout-star.ostf studio/holdout-star.wav
ostf_singing_tests --render-score tests/fixtures/singer-listening/holdout-window.ostf studio/holdout-window.wav
python tools/singer_listening.py tests/fixtures/singer-listening/audio/baseline output practice glass wind --listeners 6
python tools/singer_listening.py studio synthv final holdout-river holdout-star holdout-window --listeners 6
python tools/singer_listening.py --summarize final
```

ツールは各音声の有音ブロック RMS を合わせ、ペアに共通する減衰でピークを −1 dBFS 以下に収める。圧縮や残響処理は加えない。曲順は評価者ごとにランダム化し、A/B の出力元は各曲で評価者間の偏りを抑えて割り当てる。評価者には自分の `listener-XX` フォルダだけを渡す。対応表とゲインは主催者用の `organizer-only.json` にある。

### 採点と判定

同じ再生音量と機器で聴き、各クリップの3項目を独立して 1～5 点で記入する。1 は「違和感が大きい」、3 は「部分的に気になる」、5 は「自然で気にならない」。自然さは人が歌っているように聞こえるか、歌詞の明瞭さは何と歌ったか聞き取れるか、フレーズのつながりは音符間・語尾・息継ぎが一つのフレーズに聞こえるかで判断する。繰り返し聴こえる大きな問題は曲内時刻とともに記入する。

全員の記入後に対応表を開き、同じ評価者・曲で両音源がそろったペアの「Studio 評点 − Synthesizer V 評点」を項目ごとに平均する。3 項目すべてで絶対値 0.5 点以内を暫定基準とする。複数人が同一箇所に重大な違和感を繰り返し報告したら要改善。曲数、評価者数、試聴環境、声種、調声条件、項目ごとの平均と指摘を記録する。評価曲を聴いて調整したら、新しい未使用曲で最終評価を行う。
