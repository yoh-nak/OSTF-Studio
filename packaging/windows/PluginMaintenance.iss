const
  StudioUninstallKey = 'Software\Microsoft\Windows\CurrentVersion\Uninstall\{6296B3E9-263E-4F3E-B29E-D5DF48519D34}_is1';
  PluginUninstallKey = 'Software\Microsoft\Windows\CurrentVersion\Uninstall\{24B8E27B-6719-48E3-8F10-122734FA07F7}_is1';

type
  TDevice = record
    Code, Bundle: String;
    RequiresStudio, Legacy, KeepPayload: Boolean;
  end;
var
  Devices: array of TDevice;
  Managing, SelectionRestored: Boolean;
  PreviousComponents: String;

function CopyManager: Boolean;
begin
  Result := CompareText(GetShortName(ExpandConstant('{srcexe}')),
                        GetShortName(ExpandConstant('{app}\Manage OSTF Plug-ins.exe'))) <> 0;
end;

function DeviceRoot: String;
begin
  Result := ExpandConstant('{commoncf64}\VST3\OSTF Studio');
end;

function Receipt(const Code: String): String;
begin
  Result := ExpandConstant('{app}\Components\') + Code + '.receipt';
end;

function PathAttributes(const Path: String): LongWord;
  external 'GetFileAttributesW@kernel32.dll stdcall';

function SafePath(Path: String): Boolean;
var
  Bits: LongWord;
  Parent: String;
begin
  Result := False;
  while Length(Path) > 3 do begin
    Bits := PathAttributes(Path);
    if (Bits <> $FFFFFFFF) and ((Bits and $400) <> 0) then exit;
    Parent := ExtractFileDir(Path);
    if Parent = Path then exit;
    Path := Parent;
  end;
  Result := True;
end;

procedure RegisterDevice(const Code, Bundle: String; RequiresStudio: Boolean);
var
  N: Integer;
begin
  N := GetArrayLength(Devices);
  SetArrayLength(Devices, N+1);
  Devices[N].Code := Code;
  Devices[N].Bundle := Bundle;
  Devices[N].RequiresStudio := RequiresStudio;
  Devices[N].Legacy := Pos(',' + Lowercase(Code) + ',', ',' + Lowercase(PreviousComponents) + ',') > 0;
end;

function InitializeSetup: Boolean;
begin
  Managing := ExpandConstant('{param:MAINTAIN|0}') = '1';
  RegQueryStringValue(HKLM64, PluginUninstallKey, 'Inno Setup: Selected Components', PreviousComponents);
  #include ReceiptDir + "\maintenance.iss"
  Result := True;
end;

function Installed(const D: TDevice): Boolean;
begin
  Result := FileExists(Receipt(D.Code)) or
    (D.Legacy and FileExists(DeviceRoot + '\' + D.Bundle + '\Contents\x86_64-win\' + D.Bundle));
end;

function InstallPayload(const Code: String): Boolean;
var
  I: Integer;
begin
  Result := True;
  if not Managing then exit;
  for I := 0 to GetArrayLength(Devices)-1 do
    if Devices[I].Code = Code then begin Result := not Devices[I].KeepPayload; exit; end;
end;

procedure CurPageChanged(CurPageID: Integer);
var
  I: Integer;
begin
  if not Managing or (CurPageID <> wpSelectComponents) or SelectionRestored then exit;
  SelectionRestored := True;
  WizardForm.SelectComponentsLabel.Caption := CustomMessage('Choose');
  if ExpandConstant('{param:COMPONENTS|<unspecified>}') <> '<unspecified>' then exit;
  { Keep the list stable when going Back. The manager opens on actual receipts. }
  WizardForm.TypesCombo.ItemIndex := 1;
  WizardForm.TypesCombo.OnChange(WizardForm.TypesCombo);
  for I := 0 to GetArrayLength(Devices)-1 do
    if Installed(Devices[I]) then WizardSelectComponents(Devices[I].Code)
    else WizardSelectComponents('!' + Devices[I].Code);
end;

function RemoveDevice(const D: TDevice): String;
var
  List: TArrayOfString;
  I: Integer;
  Base, Path, Rel, Parent: String;
begin
  Base := DeviceRoot + '\' + D.Bundle;
  Result := Base;
  if not SafePath(Base) or not SafePath(Receipt(D.Code)) then exit;
  if not LoadStringsFromFile(Receipt(D.Code), List) then exit;
  if GetArrayLength(List) = 0 then exit;
  { Check every target before touching this device. Only the installer payload
    is listed. Presets and other files added by users stay in their folders. }
  for I := 0 to GetArrayLength(List)-1 do begin
    Rel := List[I];
    if (Copy(Rel,1,9) <> 'Contents\') or (Pos('..',Rel) <> 0) or (Pos(':',Rel) <> 0)
        or (Pos('/',Rel) <> 0) or not SafePath(Base + '\' + Rel) then exit;
  end;
  for I := 0 to GetArrayLength(List)-1 do begin
    Path := Base + '\' + List[I];
    if FileExists(Path) and not DeleteFile(Path) then begin Result := Path; exit; end;
    Parent := ExtractFileDir(Path);
    while Length(Parent) >= Length(Base) do begin
      if not RemoveDir(Parent) then break;
      Parent := ExtractFileDir(Parent);
    end;
  end;
  if DeleteFile(Receipt(D.Code)) then Result := '';
end;

function PrepareToInstall(var NeedsRestart: Boolean): String;
var
  I: Integer;
  AppPath, Detail, Target: String;
  HasStudio: Boolean;
begin
  Result := '';
  HasStudio := RegQueryStringValue(HKCU, StudioUninstallKey, 'Inno Setup: App Path', AppPath)
    and FileExists(AppPath + '\OSTF Studio.exe');
  for I := 0 to GetArrayLength(Devices)-1 do begin
    Devices[I].KeepPayload := Installed(Devices[I]) and
      FileExists(DeviceRoot + '\' + Devices[I].Bundle + '\Contents\x86_64-win\' + Devices[I].Bundle);
    if Managing and WizardIsComponentSelected(Devices[I].Code) and Devices[I].RequiresStudio
        and not Installed(Devices[I]) and not HasStudio then begin
      Result := FmtMessage(CustomMessage('NeedsApp'), [Devices[I].Bundle]); exit;
    end;
    if not WizardIsComponentSelected(Devices[I].Code) and not Installed(Devices[I]) then continue;
    Target := Receipt(Devices[I].Code);
    if not SafePath(Target) or not SafePath(DeviceRoot + '\' + Devices[I].Bundle) then begin
      Result := FmtMessage(CustomMessage('Failed'), [Devices[I].Bundle, Target]); exit;
    end;
    { Previous releases recorded their last component selection in the pack's
      uninstall key. Seed missing receipts so an additive update retains it. }
    if Devices[I].Legacy and Installed(Devices[I]) and not FileExists(Target) then begin
      ExtractTemporaryFile(Devices[I].Code + '.lst');
      if not ForceDirectories(ExtractFileDir(Target)) or not FileCopy(
          ExpandConstant('{tmp}\') + Devices[I].Code + '.lst', Target, True) then begin
        Result := Target; exit;
      end;
    end;
  end;
  if not Managing then exit;
  for I := 0 to GetArrayLength(Devices)-1 do
    if Installed(Devices[I]) and not WizardIsComponentSelected(Devices[I].Code) then begin
      Detail := RemoveDevice(Devices[I]);
      if Detail <> '' then begin
        Result := FmtMessage(CustomMessage('Failed'), [Devices[I].Bundle, Detail]); exit;
      end;
    end;
end;
