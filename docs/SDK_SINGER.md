# OSTF Formant Singer · SDK render

[日本語](#ja) · [English](#en) · [Processor](../src/plugins/instruments/Singer.cpp) · [Reader and job](../src/plugins/instruments/SdkSinger.h) · [Test](../tests/singing_tests.cpp)

## ja

通常の歌唱中は歌詞、音素、CC11、ビブラートなどと直近の発音を表示します。SDK 合成済み音声には個別の MIDI 表情値が含まれないため、音声の波形、長さ、曲中の位置を表示します。Studio 内では単体ホスト用の Load OSTF とパート選択欄が非表示になります。

![歌詞と表情を表示する通常モード](images/plugins/ostf-formant-singer.png)

![SDK の合成済み音声と再生区間](images/plugins/ostf-formant-singer-sdk.png)

### Studio の再生ボタンで試聴する

この開発環境では `build/Start-SDK-Singer.cmd` で起動できます。今回の Windows 用ローカル設定です。別の環境では下記の起動コマンドを使います。環境変数は起動したプロセスにだけ渡します。

1. 6 秒以上のプロジェクトを開き、単独のトラックに **OSTF Formant Singer** を割り当てます。
2. **SDK render...** で時間付き音素のあるスコアを選びます。試験には SDK の `examples/sdk/offline-singing/mixed.ostf` と **voice.lead / extended** を使えます。
3. 合成中はエディタを開いたままにします。**SDK voice ready** と再生区間が表示されたら Studio で曲頭に戻り、再生します。試験用の声は約 0.438 秒後に始まります。ミュートと出力先も確認してください。

再生位置は絶対時間です。ノートやテンポを変えたときは再合成してください。**Return to original** で通常の MIDI 歌唱に戻ります。

### Launch from a trusted SDK checkout

Use the executable and bundle from the same build. For a development build, place the new Singer VST3 bundle beside the application before starting Studio. Keep any existing bundle intact. Run this command from the Studio root, adjusting the paths as needed. Add `--check` to inspect paths without launching.

```powershell
python -I -B -X utf8 build/sdk-singer-128/examples/sdk/offline-singing/clap/launch_studio.py --studio "build-win-plugins/OSTFStudio_artefacts/Release/OSTF Studio.exe"
```

Choose **SDK render...** in Formant Singer. When **SDK voice ready** appears, press Play from the beginning of a project long enough to cover the indicated interval. Studio plays the prepared voice on its own transport clock, so edits need a fresh render.

Windows x64 用の試験機能です。既存の歌唱を残したまま、プラグインごとに SDK で準備した一声部を再生できます。次の PowerShell 設定を Studio のソースルートで実行し、同じ端末からホストを起動してください。信頼できるローカルの Python と SDK 作業ツリーを指定します。既存の同梱 SDK だけでは再合成できません。

1. ホストで下記の VST3 バンドルを読み込み、**SDK render...** で SDK の `examples/sdk/offline-singing/mixed.ostf` を開きます。**voice.lead / extended** を選び、完了までエディタを開いておきます。下声は別インスタンスで **voice.lower** を選びます。
2. 曲頭から再生します。先行子音を含む先頭位置は 48 kHz の 21,000 フレームです。ホストに再生位置がない場合や停止中は無音です。スコアやテンポの変更後は再実行してください。Studio のファイルメニューで **Copy OSTF score for Singer** を選び、プラグインの **Paste score** で声部と歌手を選び直すと、スコアを保存せずに再合成できます。コピー操作はシステムのクリップボードを上書きし、歌詞を含むスコア全体が履歴や同期の対象になり得ます。自動転送は行いません。音素時刻がない歌詞や、ミキサーだけの変更はこの経路では合成できません。
3. **Cancel render** は処理中の要求を取り消し、**Return to original** は従来の音源へ戻します。保存したプラグイン状態には音声が含まれます。Python がなくても準備済みの `.ostfpcm` を直接開けます。音声だけでは再編集・再合成できません。

## en

The native monitor shows lyric and phone events, expression and articulation history. A prepared SDK voice shows its actual PCM waveform, duration and absolute time span. The screenshots use the Windows processor test host. Studio hides the separate Load OSTF and part selectors. Capture the two views with `ostf_singing_tests --capture-monitor <output.png>` and `ostf_singing_tests --capture-sdk-monitor <stem.ostfpcm> <output.png>` using absolute paths.

Run from the Studio repository, then launch your host from this shell. Use a trusted Python interpreter and the full SDK 1.1.28 source checkout (`79bc4952583accfb0d1d65a9db8c9f11f8637ecc`). The worker is an offline example with its own imports and assets. The embedded writer ZIP alone cannot run it. The two-voice test below uses the SDK branch `codex/studio-singer-128` based on that revision.

```powershell
$env:OSTF_SINGING_PYTHON = (Get-Command python.exe).Source
$env:OSTF_SINGING_SDK = (Resolve-Path build/sdk-singer-128).Path
$dir = "$env:OSTF_SINGING_SDK/examples/sdk/offline-singing"
$stem = Join-Path $env:TEMP ("lead-" + [guid]::NewGuid() + ".ostfpcm")
& $env:OSTF_SINGING_PYTHON -I -B -X utf8 "$dir/clap/render_voice.py" --score "$dir/mixed.ostf" --voice voice.lead --singer extended --output $stem
if ($LASTEXITCODE) { throw "Render failed" }
& build-win-plugins/src/plugins/effects/Release/ostf_singing_tests.exe --sdk-voice "$dir/mixed.ostf" $stem
```

### 両プロジェクトの結合試験 / Cross-project test

上記の SDK パスは今回の作業ツリーです。別の環境では信頼できる SDK のルートに変更してください。再合成には時間付き音素を含むスコアが必要です。通常の MIDI 歌唱では Python を使いません。次の試験は SDK 側の `check_studio.py` がある場合に明示的に有効化します。

Set the path above to your trusted SDK checkout. In a configured Windows build tree, opt into the SDK check with the following commands. To disable it, configure with `-DOSTF_SINGING_TEST_SDK=`.

```powershell
cmake -S . -B build-win-plugins "-DOSTF_SINGING_TEST_SDK=$env:OSTF_SINGING_SDK" "-DPython3_EXECUTABLE=$env:OSTF_SINGING_PYTHON"
cmake --build build-win-plugins --config Release --target OSTFStudio ostf_singing_tests OSTFSynthSinger_VST3
ctest --test-dir build-win-plugins -C Release -R "^ostf_singing_(sdk_worker|tests)$" -V
```

The SDK generates two independent reference files from `mixed.ostf`. Studio runs its own jobs for `voice.lead / extended` and `voice.lower / compact-wide`. Both complete OSTFPCM1 files matched on Windows x64 with Python 3.12.16. Each started at 21000 and contained 231480 frames. The default Singer stays independent until a render is accepted.

The SDK also passes each reference separately to the Studio executable with `--sdk-singer-playback`. Studio loads the VST3, restores its state on a fresh instance and renders a six-second track without MIDI notes through PreviewTransport. Both master channels matched the PCM reference within 1e-7 at 44.1/48/96 kHz after seeking to one second and returning to zero. The check runs without a physical audio device. It does not exercise the editor buttons or measure audio deadlines.

Build Release targets `OSTFSynthSinger_VST3` and `ostf_singing_tests` in the configured build-win-plugins tree. Load `build-win-plugins/StudioEffects/Release/OSTF Formant Singer.vst3`. Choose **SDK render...** and open the prepared stem or select a score and a voice/profile pair. Keep the editor open while the child runs. Each instance plays one absolute stem. Start the transport at song zero. **Return to original** restores the existing instrument.

The score path accepts up to 1 MiB, timed pronunciation supported by the worker and voice IDs of 1–256 ASCII letters, digits or . _ : - . Only extended and compact-wide are menu choices. For a pinned external formant bank use the SDK worker CLI, then open its output. Existing voicebanks are not converted. Live MIDI is consumed during stem playback. Re-render after edits, including tempo changes. The worker never runs in processBlock. A cancelled or stale result cannot replace the active take.

OSTFPCM1 carries an 8-byte magic followed by little-endian uint32 rate (48000), uint32 frames (1–2880000), uint64 absolute first frame and mono signed 16-bit little-endian PCM. The OSTFSinger XML keeps sdkPcm1 (JUCE MemoryBlock encoding) and sdkLabel. Keep the source score, profile and bank separately. Older plug-ins cannot restore the SDK audio.

Windows x64 Release checks used the linked JUCE processor, a child process and mixed.ostf. The test compares state reload, seek, stop and both channels at 44.1/48/96 kHz, rejects a bad rate and checks MIDI after legacy state restore. The paper-lantern-replies.ostf legacy suite also ran. External DAW loading, GUI interaction, live synthesis and listening quality remain unverified.

Run [the factory smoke test](../tests/sdk_singer_factory.py) with `python -B tests/sdk_singer_factory.py` from the Studio root using Windows x64 CPython without -O. The built VST3 loaded, enumerated processor and controller classes, created and released IComponent and shut down. This test does not process audio through the VST3 wrapper.

Windows x64 で VST3 本体の動的読み込みとコンポーネント生成・解放まで確認しました。音声の比較は JUCE プロセッサ単体で行いました。

### Score edits without saving a file

In the Studio file menu choose **Copy OSTF score for Singer**. This explicitly replaces the system clipboard with the full current sourceScore JSON, including lyrics. Clipboard history and sync may retain it. In the plug-in choose **Paste score**, then a voice and profile. Both input paths use the same voice list and render job. Paste only reads the clipboard on request. Recopy and paste after each edit. External hosts can supply the same UTF-8 OSTF JSON as text. Mixer settings, transport offsets and changes outside sourceScore do not travel with it. Timed pronunciation is still required. A display lyric change alone does not rewrite phonemes.

Release builds of OSTFStudio and OSTFSynthSinger_VST3 succeeded on Windows x64. The --sdk-voice processor test round-tripped the mixed.ostf UTF-8 text in memory, rejected duplicate IDs, an oversized block and empty JSON, then changed the last lead note from 69 to 71 and display text from est to Est. Re-rendered PCM differed while its start, length and first second matched. This combined edit does not isolate the effect of display text. It did not operate the system clipboard or menus.
