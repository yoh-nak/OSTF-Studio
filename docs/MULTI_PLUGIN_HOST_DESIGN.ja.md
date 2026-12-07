# マルチプラグインホスト設計レビュー

2026-12-05。調査対象は Studio の開発ブランチ b81e681。以下は実装前の提案です。

## 現在の実装

単体 Studio と Studio VST3 は JUCE 9.0.5 の共通ソースを使い、ホストとして登録している形式は VST3 です。macOSのファイル選択に .component が含まれますが、AUアダプターの登録とスキャンは確認できません。配布用プラグインのビルド形式も現在はVST3です。

プラグイン一覧の通常スキャンは別プロセスで実行し、中断後のスキップ情報を持ちます。同梱VST3の検出には別経路があります。トラック・FXのロード、復元時の識別、形式表示にはVST3への依存があります。再生時はJUCEのインスタンスと音声・MIDIバッファを使用し、書き出しやフリーズでは状態を引き継いだ別インスタンスを使います。状態の保存・復元と一部のパラメーター復元は実装済みです。全ホスト形式を対象とした統一オートメーション、外部操作契約、再生プロセスの隔離は提案段階です。

- ビルドと形式登録は [CMakeLists.txt](../CMakeLists.txt) と [MainComponent.cpp](../src/ui/MainComponent.cpp)
- スキャンと識別は [PluginBrowser.cpp](../src/ui/PluginBrowser.cpp)、[PluginLibrary.h](../src/ui/PluginLibrary.h)、[PluginRoles.h](../src/ui/PluginRoles.h)
- 再生とオフライン処理は [PreviewTransport.cpp](../src/ui/PreviewTransport.cpp) と [RenderAudio.cpp](../src/ui/RenderAudio.cpp)

## 対象環境、依存関係、難易度

| 形式 | Windows x64 | macOS arm64 | 条件と主な作業 |
|---|---|---|---|
| VST3 | 実装済み | ビルド対象 | 既存JUCEアダプターを維持。JUCE同梱VST3 SDKのMIT通知を保持。クラスID、既存プロジェクトの再読込、スキャナー、エディターとオフライン処理を回帰で固定。難易度は既存機能の整理として中 |
| CLAP | 実装候補 | 実装候補 | 公式MITヘッダーのリビジョンを固定。ファクトリー検出、ライフサイクル、イベント、パラメーター、状態ストリーム、GUIとホストコールバックの接続が必要。難易度は高 |
| AU | 対象外 | 実装候補 | AppleのSDKとmacOS実機を使用。JUCEのAUホスト経路でAUv2を先行検証し、AUv3は非同期生成・ビュー・プロセス分離を別途検証。難易度はAUv2が中、AUv3が高 |
| AAX | Avid確認待ち | Avid確認待ち | 公開案内は対応Avid製品向けにプラグインを作る条件を説明。第三者DAWのホスト権限、ホスト向けインターフェース、GPL配布との両立、試験条件を確認してから見積もる |

AUv2はホスト内で実行されます。macOSのAUv3は標準で別プロセスですが、プラグインによってホスト内で読み込める場合もあります。AUv2とAUv3の検証結果を個別に記録します。[Appleのホスティングガイド](https://developer.apple.com/documentation/audiotoolbox/incorporating-audio-effects-and-instruments)

AAX SDKの利用申請やプラグインの署名条件から、StudioがAAXをロードできるとは判断できません。Avidから第三者ホストについて確認できるまでは、実装順序上の最後の調査項目とします。[Avid AAX SDK](https://developer.avid.com/aax/)

依存資料は [Studioのライセンス通知](../licenses/NOTICE.md)、[Steinberg VST3 SDK](https://github.com/steinbergmedia/vst3sdk)、[CLAPライセンス](https://github.com/free-audio/clap/blob/main/LICENSE) を参照します。

## 共通の管理層

- 検出と生成を形式ごとのアダプターに寄せます。初期の再生境界は既存JUCEのインスタンスと処理グラフを活用します。VST3のスキャンとロードを回帰で固定し、必要になった箇所から汎用化します。
- カタログは形式とネイティブIDで識別し、パスはローカル検索の手がかりとして扱います。VST3はクラスID、CLAPはdescriptor ID、AUはコンポーネントの種別・サブタイプ・メーカーを使います。既存のVST3識別子や状態の復元経路を維持します。
- インスタンスの識別子とプラグイン製品の識別子を分けます。パラメーターも表示名や配列の位置ではなく、形式が提供するIDで参照します。メタデータには範囲、単位、離散値、読み取り専用、オートメーション対応を保持し、形式固有の操作は能力照会を通じて公開します。
- スキャンを形式対応の子プロセスに広げ、ファイル単位のタイムアウトと失敗履歴を持たせます。スキャン隔離とは別に、再生中のクラッシュ対策として実行プロセスの分離を検討します。状態の読み書き、ロード、ファイル操作、AI通信は音声コールバックの外で実行します。
- パラメーター操作を指定サンプル位置付きのイベントに変換し、形式が対応する精度で配信します。形式固有のポート、ノート、MIDI、パラメーター通知と遅延変更をアダプターに残します。バウンスやフリーズには非リアルタイム処理を伝えます。初期CLAPはステレオ、基本ノートイベント、パラメーター、状態、GUIを対象にし、サイドチェーンやノート単位の表現は能力ごとに追加します。[CLAP公式API](https://github.com/free-audio/clap) · [スレッド契約](https://github.com/free-audio/clap/blob/main/include/clap/ext/thread-check.h)
- OSTFPには正式な契約で記述できる識別情報と状態を保存します。新形式の表現は対象の公開仕様とSDKを照合してから確定し、未解決のプラグインでも元の参照と状態を保持します。スキャンパスと配布バイナリはプロジェクトに埋め込みません。

## OSTF ToolsとAIの接続

Studioの固定SDKは 0.5.0、リビジョンは 706fd8395183b200f1551cae15e13e27e636ff02。既存のVST3ツールは IToolDiscovery と IToolProposal で対応操作を照会し、SDKの検証を通した譜面編集案をStudio側の確認とUndoへ渡します。別チェックアウトの develop 78a3059955dc86bd01c499c5950171954306fa59 にあるPortable DSPのCLAP例は、ホスト接続の参考になります。任意のVST3・AU・CLAP・AAXを共通制御する公開OSTF Tools Core契約は、確認した資料では見当たりませんでした。[StudioのSDK固定情報](../third_party/ostf-sdk/README.md) · [既存ツールの接続](../third_party/ostf-tools-sdk/README.md) · [上流CLAP例](https://github.com/yoh-nak/Open-Song-Timeline-Format/tree/78a3059955dc86bd01c499c5950171954306fa59/sdk/portable-dsp/examples/clap)

1. 基本操作は形式が公開するパラメーターから取得し、Studioの共通操作に変換します。取得できる意味情報は表示ラベル・単位・範囲などの実際に確認できた情報を返します。
2. ネイティブ対応ツールでは、公式SDKが宣言する操作と対象だけを使います。今後、形式横断の公開契約が提供された段階で接続します。Studioローカルの管理インターフェースは公式APIとして公開しません。
3. GUIと外部操作を同じ変更処理に通します。変更案には対象インスタンス、パラメーターID、現値、提案値を含め、実行時に権限、値域、ステップ、対象の更新を確認します。設定値と既存オートメーションの変更は別操作として扱います。承認済みの編集をUndoに記録し、状態復元や独自操作は対応能力を確認した場合に限ります。初期段階では外部から任意の状態データを注入する操作を公開しません。

## 開発順序と合格条件

1. **VST3回帰の固定**。既存のブラウザー、音源、FX、外部VST3ホスト、トラックツールのテストを実行します。既存OSTFPの再読込、欠落時の状態保持、フリーズ・書き出しを確認してから共通境界を抽出します。
2. **CLAPの最小ホスト**。Windowsで既知のテスト用エフェクトと音源の検出・ロード、ノートとオートメーション、状態復元を通し、macOS arm64でも同じ確認を行います。対象範囲を確認後に、GUI、遅延、サイドチェーンを拡張します。
3. **AU**。macOSでAUv2の最小経路を検証します。AUv3は非同期ロード、エディター終了、状態復元、プロセス分離と小バッファ再生を別の合格条件にします。macOS実機が先に使える場合は、JUCE経由のAUv2試作だけCLAPと並行できます。
4. **外部操作**。共通APIの読み取りを先行し、GUIと同じ処理によるパラメーター編集、Undo、オートメーション、異常入力の拒否を検証してから書き込みを開放します。
5. **AAX**。Avidに確認したホスト利用・配布条件に従って着手可否を判断します。

### 最小テスト

| 項目 | 合格条件 |
|---|---|
| 検出と再スキャン | 複数クラス、形式違いの同名、移動済み、スキャン失敗とタイムアウト。失敗後も一覧の再構築が可能 |
| 再生とオフライン | 既知の音源でノートオン・オフ、エフェクトで既知のゲイン変更。44.1/48 kHzと異なるブロックサイズで、サンプル位置とフリーズ・書き出しを照合 |
| 状態と互換性 | 開く・保存・再読込で値と音声が再現する。プラグイン欠落時も元の状態を保持する。旧VST3プロジェクトが引き続き開く |
| 共通操作とOSTF Tools | GUI、オートメーション、外部操作の値を照合。範囲外・古い対象・読み取り専用を拒否。変更をUndoでき、既存のSDK提案が通る |
| 実機・配布 | Windows x64とmacOS arm64で、ビルド、テスト、実機再生、パッケージ、署名を個別記録。該当する形式でロードとGUIを実機確認 |

今回は実装前レビューです。各形式の追加実装、ビルド、実機検証はこの調査では行っていません。

## 2026-12-07 implementation status

Studio registers JUCE Audio Units in Apple builds and scans installed AU components in the existing scanner child process. The single-file scan command remains the VST3 path. The current synchronous scanner covers AUv2 candidates. AUv3 asynchronous discovery and CLAP hosting remain open. AU instrument state is restored by matching its persisted component identifier against the scanned inventory. No OSTF schema or SDK pin was changed.

Reviewed official develop 598dd045b018f08b7c3d799ea4569a4e0e40ca2c, including the format scope, instance-list contract and discovered-identity checks. OSTF Tools Core describes format-independent tool operations and the SDK VST3 ABI remains a legacy transport for existing proposals. The current Studio Tools path has not yet been switched over to the independent catalog and instance-list operations. AAX is outside the requested format set.

## AUv3 discovery follow-up

The macOS scan subprocess runs installed plug-in discovery on a worker thread while its main thread dispatches messages. This permits the JUCE scanner to include Audio Units that require asynchronous instantiation. Manual VST3 bundle scanning keeps its previous dispatch path. AUv3 load, GUI, project recall and offline rendering still require macOS verification. Offline paths which synchronously clone plug-ins need separate review.

Reviewed official develop 51c94087cf56d08cefcb9330fd27eeca5add45bb. Its AUv3 reference exercises discrete parameters through the shared Tools host. The public draft parser parse_draft_tool_parameter_catalog is present there and absent from Studio's 0.5.0 pin. The reference-host result is distinct from Studio support. The Studio Tools transport and SDK pin are unchanged in this pass.

Windows x64 Release built; ostf_sdk_pin, ostf_studio_gm_plugin and ostf_studio_flagship_browser passed. The Apple-only branch was not compiled or exercised.

## Audio Unit offline render follow-up

Mix export, bounce and freeze create Audio Unit clones asynchronously on JUCE's message thread. State is captured from the active instance before queuing the clone, and rendering begins once the complete graph is ready. Project switches and relevant edits invalidate pending preparation. The existing VST3 clone path remains synchronous. Live Session cell audition uses a separate clone path.

Reviewed upstream develop 2fd854b9 for the shared Tools AUv3 discrete-parameter results. Those results exercise the SDK reference host. The independent parameter-catalog/edit API and CLAP hosting are still pending in Studio. SDK 0.5.0 remains pinned at 706fd8395183b200f1551cae15e13e27e636ff02. This change is at the JUCE host boundary and does not change OSTF or OSTFP.

Windows x64 Release built and passed SDK pin, pitch/freeze demo, GM plug-in and flagship browser checks. AU load and rendering on macOS were not exercised.

## プラグインの検出と OSTF Tools の一覧

開発版の一括スキャンは VST3 と CLAP を対象にし、macOS では登録済み AU を加えます。個別スキャンは選択した形式へ処理を振り分けます。CLAP は標準のインストール先と `CLAP_PATH` を検索し、別プロセスでファクトリーの記述子を読みます。CLAP の行は検索・表示用で、トラックへのドロップと再生はアダプターの実装後に有効になります。過去の VST3 スキャンキャッシュとプロジェクトの識別子は維持します。

OSTF Tools の一覧には、Studio が直接登録する12本と、検出された互換 VST3 ツールが表示されます。Scale Editor は引き続き互換 VST3 です。一括スキャンの完了後に一覧を再構築します。内蔵12本は起動時にも登録されるため、スキャン操作は不要です。

開発環境で一覧を確認する場合は `python tools/build.py --target OSTFStudioWithTools` で本体とツールをまとめてビルドします。ビルドした Studio を `--bundled-tools-browser-smoke` 付きで起動すると、13本が OSTF Tools の一覧に1件ずつ現れることを検査します。

上流 `53acbc148c00605aa545dcb569d0072869670349` を確認しました。Editing Profile は楽譜編集の共通契約、Parameter Catalog は読み込んだ音源・FX に対する権限付きの実行時契約です。SDK の比較例ではネイティブ ID、プロジェクトとインスタンスのスコープ、値域、変更後の読み戻し、Undo を同じ操作経路で検査しています。今回のスキャナーは CLAP のファクトリーを調べる段階で、Catalog が対象とするライブインスタンスや編集セッションは提供しません。既存の VST3 ツールを読み込む互換経路は引き続き利用できます。Studio の固定 SDK 0.5.0 および OSTF/OSTFP の保存契約はそのままです。

## 外部 OSTF Tools の発見とインストール先

確認した上流 `eb5fe20cd39c6d764fc43a4b0944de47840b2e5c` では、Editing Profile が、ホストとツールの接続後に行う操作の合意、編集案の交換、検証、確定と Undo を定めています。配布形式と発見手順は接続方式ごとの扱いです。Parameter Catalog の参考実装にある `list-instances` は、接続先のホストが許可した稼働中のインスタンスを列挙する操作です。ディスクにインストールされた外部 OSTF Tools は列挙しません。現在の Studio にも、VST3 を使わない外部ツールの検出・接続機能はありません。

サードパーティーの DAW とツールが相互に発見できるようにするには、両者が実装できる任意の発見プロファイルが必要です。候補となる設計では、**プラグインをスキャン**する操作から音声プラグインのスキャナーと OSTF Tools の検出処理を別々に呼び出し、同じブラウザーに結果を表示します。ツール検出は、実行前に読める記述子から ID、バージョン、対応する操作・対象・必要なホスト機能、対応環境、接続方式を取得します。接続時に SDK の共通契約で、実際に使える機能を再確認します。公開する際は、別々に実装した DAW とツールで検出から提案の確定・Undo までを検証します。

OS ごとの推奨インストール先があれば、ユーザーが各 DAW に同じフォルダを設定する手間を減らせます。共通化する場合は、ディレクトリと追加検索先の扱いを発見プロファイルで定め、ユーザーによる変更も認めます。Windows のユーザー別アプリデータや macOS のユーザー別 Application Support は候補です。OSTF スコアや OSTFP に保存する必要がある場合は、環境をまたいで解決できるツール ID と互換条件を使い、インストール先の絶対パスはホストのローカル設定に置く設計が適しています。

[OSTF Tools Editing Profile](https://github.com/yoh-nak/Open-Song-Timeline-Format/blob/eb5fe20cd39c6d764fc43a4b0944de47840b2e5c/spec/6.0/OSTF_TOOLS_EDITING_PROFILE.md) · [Parameter Catalog](https://github.com/yoh-nak/Open-Song-Timeline-Format/blob/eb5fe20cd39c6d764fc43a4b0944de47840b2e5c/spec/6.0/OSTF_TOOLS_PARAMETER_CATALOG.md)
