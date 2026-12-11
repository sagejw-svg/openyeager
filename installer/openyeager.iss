; Inno Setup script for Open Yeager.
; The compiler is given /DMyAppVersion=0.5.13 from the release workflow.
; This script copies only the staged build. It never reads the DOS data folder
; the player selects; that path is written into their open-yeager.cfg.
; An update prefills the saved data= path and rewrites only that line.
; The same rules are checked by installer/update-data-line.ps1.

#ifndef MyAppVersion
  #define MyAppVersion "0.5.13"
#endif

#define MyAppName "Open Yeager"
#define MyAppExe "open-yeager.exe"

[Setup]
AppId={{7C4E9A21-6B0D-4E58-9F3A-2D1C8B7E5A04}
AppName={#MyAppName}
AppVersion={#MyAppVersion}
AppVerName={#MyAppName} {#MyAppVersion}
AppPublisher=Open Yeager
DefaultDirName={autopf}\OpenYeager
DefaultGroupName=Open Yeager
DisableProgramGroupPage=yes
LicenseFile=..\LICENSE
SetupIconFile=..\assets\icon\openyeager.ico
OutputDir=..\dist
OutputBaseFilename=OpenYeager-Setup-{#MyAppVersion}
Compression=lzma2
SolidCompression=yes
WizardStyle=modern
PrivilegesRequired=admin
PrivilegesRequiredOverridesAllowed=dialog
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
UninstallDisplayIcon={app}\{#MyAppExe}
UninstallDisplayName={#MyAppName}
VersionInfoVersion={#MyAppVersion}.0
VersionInfoDescription=Open Yeager flight sandbox
VersionInfoProductName={#MyAppName}
VersionInfoProductVersion={#MyAppVersion}.0
CloseApplications=yes

[Tasks]
Name: "desktopicon"; Description: "Create a desktop shortcut"; GroupDescription: "Additional icons:"; Flags: unchecked

[Files]
Source: "..\release\open-yeager.exe"; DestDir: "{app}"; Flags: ignoreversion
Source: "..\release\open-yeager-unlib.exe"; DestDir: "{app}"; Flags: ignoreversion
Source: "..\release\README.md"; DestDir: "{app}"; Flags: ignoreversion
Source: "..\release\LICENSE"; DestDir: "{app}"; Flags: ignoreversion
Source: "..\release\data\*"; DestDir: "{app}\data"; Flags: ignoreversion recursesubdirs createallsubdirs

[Icons]
Name: "{group}\Open Yeager"; Filename: "{app}\{#MyAppExe}"; Comment: "Open Yeager"
Name: "{group}\Uninstall Open Yeager"; Filename: "{uninstallexe}"
Name: "{autodesktop}\Open Yeager"; Filename: "{app}\{#MyAppExe}"; Tasks: desktopicon

[Code]
var
  DataPage: TWizardPage;
  DataEdit: TEdit;

procedure BrowseDataClick(Sender: TObject);
var
  Directory: String;
begin
  Directory := DataEdit.Text;
  if BrowseForFolder('Select the folder with YEAGER.EXE and the .LIB files. Nothing will be copied.', Directory, False) then
    DataEdit.Text := Directory;
end;

function UnquoteData(const Value: String): String;
begin
  Result := Trim(Value);
  if (Length(Result) >= 2) and (Result[1] = '"') and (Result[Length(Result)] = '"') then
    Result := Copy(Result, 2, Length(Result) - 2);
end;

function RememberedDataPath: String;
var
  ConfigPath, Line, Key: String;
  Lines: TArrayOfString;
  I, Eq: Integer;
begin
  Result := '';
  ConfigPath := ExpandConstant('{localappdata}\OpenYeager\open-yeager.cfg');
  if not FileExists(ConfigPath) then
    Exit;
  if not LoadStringsFromFile(ConfigPath, Lines) then
    Exit;
  for I := 0 to GetArrayLength(Lines) - 1 do
  begin
    Line := Trim(Lines[I]);
    if (Line = '') or (Copy(Line, 1, 1) = '#') then
      Continue;
    Eq := Pos('=', Line);
    if Eq < 2 then
      Continue;
    Key := Trim(Copy(Line, 1, Eq - 1));
    if CompareText(Key, 'data') = 0 then
      Result := UnquoteData(Copy(Line, Eq + 1, MaxInt));
  end;
end;

procedure InitializeWizard;
var
  DataInfo: TNewStaticText;
  DataBrowse: TNewButton;
  SavedPath: String;
begin
  DataPage := CreateCustomPage(wpSelectDir,
    'DOS v1.0 data folder',
    'Optional. A folder saved from an earlier install is filled in below.');

  DataInfo := TNewStaticText.Create(DataPage);
  DataInfo.Parent := DataPage.Surface;
  DataInfo.Caption :=
    'Open Yeager does not include the original game. If you already have the DOS v1.0 release, choose the folder that contains YEAGER.EXE and the .LIB files.' + #13#10 + #13#10 +
    'The path is saved in %LOCALAPPDATA%\OpenYeager\open-yeager.cfg. Nothing is copied from that folder. An update fills in the folder you already saved. Other lines in that file, including pitch invert, are kept. Leave the box empty to leave an existing file unchanged.';
  DataInfo.Left := 0;
  DataInfo.Top := 0;
  DataInfo.Width := DataPage.SurfaceWidth;
  DataInfo.Height := ScaleY(110);
  DataInfo.AutoSize := False;
  DataInfo.WordWrap := True;

  DataEdit := TEdit.Create(DataPage);
  DataEdit.Parent := DataPage.Surface;
  DataEdit.Left := 0;
  DataEdit.Top := ScaleY(118);
  DataEdit.Width := DataPage.SurfaceWidth - ScaleX(90);
  SavedPath := RememberedDataPath;
  DataEdit.Text := SavedPath;
  if SavedPath <> '' then
    DataPage.Description := 'The folder from your last install is filled in. Browse if you want a different one.';

  DataBrowse := TNewButton.Create(DataPage);
  DataBrowse.Parent := DataPage.Surface;
  DataBrowse.Caption := 'Browse...';
  DataBrowse.Left := DataEdit.Left + DataEdit.Width + ScaleX(8);
  DataBrowse.Top := DataEdit.Top - ScaleY(1);
  DataBrowse.Width := ScaleX(80);
  DataBrowse.Height := ScaleY(25);
  DataBrowse.OnClick := @BrowseDataClick;
end;

procedure WriteDataConfig(const DataPath: String);
var
  Lines, OutLines: TArrayOfString;
  ConfigDir, ConfigPath, Line, Trimmed, Key: String;
  I, Eq, Count: Integer;
  Replaced: Boolean;
begin
  ConfigDir := ExpandConstant('{localappdata}\OpenYeager');
  if not ForceDirectories(ConfigDir) then
    RaiseException('Could not create ' + ConfigDir);
  ConfigPath := ConfigDir + '\open-yeager.cfg';
  Replaced := False;
  Count := 0;
  if FileExists(ConfigPath) then
  begin
    if not LoadStringsFromFile(ConfigPath, Lines) then
      RaiseException('Could not read ' + ConfigPath);
    SetArrayLength(OutLines, GetArrayLength(Lines) + 1);
    for I := 0 to GetArrayLength(Lines) - 1 do
    begin
      Line := Lines[I];
      Trimmed := Trim(Line);
      Eq := Pos('=', Trimmed);
      if (Trimmed <> '') and (Eq > 1) and (Copy(Trimmed, 1, 1) <> '#') then
      begin
        Key := Trim(Copy(Trimmed, 1, Eq - 1));
        if CompareText(Key, 'data') = 0 then
        begin
          OutLines[Count] := 'data=' + DataPath;
          Count := Count + 1;
          Replaced := True;
          Continue;
        end;
      end;
      OutLines[Count] := Line;
      Count := Count + 1;
    end;
  end;
  if not Replaced then
  begin
    if Count = 0 then
    begin
      SetArrayLength(OutLines, 2);
      OutLines[0] := '# Open Yeager data folder. Leave data empty to fly the built-in Arrow.';
      OutLines[1] := 'data=' + DataPath;
      Count := 2;
    end
    else
    begin
      if GetArrayLength(OutLines) < Count + 1 then
        SetArrayLength(OutLines, Count + 1);
      OutLines[Count] := 'data=' + DataPath;
      Count := Count + 1;
    end;
  end;
  SetArrayLength(OutLines, Count);
  if not SaveStringsToUTF8FileWithoutBOM(ConfigPath, OutLines, False) then
    RaiseException('Could not write ' + ConfigPath);
end;

procedure CurStepChanged(CurStep: TSetupStep);
var
  DataPath: String;
begin
  if CurStep = ssPostInstall then
  begin
    DataPath := Trim(DataEdit.Text);
    if DataPath <> '' then
      WriteDataConfig(DataPath);
  end;
end;
