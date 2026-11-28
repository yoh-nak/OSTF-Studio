[Setup]
AppId={{24B8E27B-6719-48E3-8F10-122734FA07F7}
AppName=OSTF Studio VST3 Plug-ins
AppPublisher=OSTF Studio
AppVersion={#AppVersion}
VersionInfoVersion={#BinaryVersion}
PrivilegesRequired=admin
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
DefaultDirName={commonpf64}\OSTF Studio VST3
DisableDirPage=yes
DisableProgramGroupPage=yes
CreateUninstallRegKey=yes
AppModifyPath="{app}\Manage OSTF Plug-ins.exe" /MAINTAIN=1
UsePreviousSetupType=no
SetupMutex=OSTFStudioSharedVst3Setup
CloseApplications=no
RestartApplications=no
SetupLogging=yes
OutputDir={#OutputDir}
OutputBaseFilename=OSTF-Studio-VST3-Setup
SetupIconFile=..\..\assets\AppIcon.ico

[Languages]
Name: "en"; MessagesFile: "compiler:Default.isl"
Name: "ja"; MessagesFile: "compiler:Languages\Japanese.isl"

[CustomMessages]
en.Manage=Manage OSTF Studio plug-ins
ja.Manage=OSTF Studio プラグインの管理
en.Choose=Checked plug-ins will be installed or kept. Clear a check to remove that plug-in.
ja.Choose=使うプラグインにチェックを入れてください。チェックを外したプラグインは削除されます。
en.Failed=Could not remove %1. Close any DAW using this plug-in and retry. %2
ja.Failed=%1 を削除できません。このプラグインを使用する DAW を閉じてから再試行してください。%2
en.NeedsApp=%1 needs OSTF Studio. Run the full OSTF Studio installer to add it together with Studio.
ja.NeedsApp=%1 には OSTF Studio 本体が必要です。本体のインストーラーで一緒に追加してください。
en.AllDevices=All plug-ins
ja.AllDevices=すべてのプラグイン
en.CustomDevices=Choose individual plug-ins
ja.CustomDevices=プラグインを個別に選択

[Types]
Name: "full"; Description: "{cm:AllDevices}"
Name: "custom"; Description: "{cm:CustomDevices}"; Flags: iscustom

[Components]
#include HelperComponents

[Files]
#include PluginFiles
#include ReceiptDir + "\receipts.iss"
Source: "{#ReceiptDir}\*.lst"; Flags: dontcopy
Source: "{srcexe}"; DestDir: "{app}"; DestName: "Manage OSTF Plug-ins.exe"; Flags: external ignoreversion; Check: CopyManager

[Icons]
Name: "{commonprograms}\{cm:Manage}"; Filename: "{app}\Manage OSTF Plug-ins.exe"; Parameters: "/MAINTAIN=1"

[Code]
#include "PluginMaintenance.iss"

[UninstallDelete]
#include ReceiptDir + "\receipt-cleanup.iss"
Type: dirifempty; Name: "{app}\Components"
