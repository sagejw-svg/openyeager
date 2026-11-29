; Inno Setup script for Open Yeager.
; The compiler is given /DMyAppVersion=0.3.5 from the release workflow.
; This script copies only the staged build. It never reads the DOS data folder
; the player selects; that path is written into their open-yeager.cfg.

#ifndef MyAppVersion
  #define MyAppVersion "0.3.5"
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

procedure InitializeWizard;
var
  DataInfo: TNewStaticText;
  DataBrowse: TNewButton;
begin
  DataPage := CreateCustomPage(wpSelectDir,
    'DOS v1.0 data folder',
    'Optional. Leave this blank and the game will ask once on first launch.');

  DataInfo := TNewStaticText.Create(DataPage);
  DataInfo.Parent := DataPage.Surface;
  DataInfo.Caption :=
    'Open Yeager does not include the original game. If you already have the DOS v1.0 release, choose the folder that contains YEAGER.EXE and the .LIB files.' + #13#10 + #13#10 +
    'The path is saved in %LOCALAPPDATA%\OpenYeager\open-yeager.cfg. Nothing is copied from that folder.';
  DataInfo.Left := 0;
  DataInfo.Top := 0;
  DataInfo.Width := DataPage.SurfaceWidth;
  DataInfo.Height := ScaleY(88);
  DataInfo.AutoSize := False;
  DataInfo.WordWrap := True;

  DataEdit := TEdit.Create(DataPage);
  DataEdit.Parent := DataPage.Surface;
  DataEdit.Left := 0;
  DataEdit.Top := ScaleY(100);
  DataEdit.Width := DataPage.SurfaceWidth - ScaleX(90);
  DataEdit.Text := '';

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
  Lines: TArrayOfString;
  ConfigDir, ConfigPath: String;
begin
  ConfigDir := ExpandConstant('{localappdata}\OpenYeager');
  if not ForceDirectories(ConfigDir) then
    RaiseException('Could not create ' + ConfigDir);
  ConfigPath := ConfigDir + '\open-yeager.cfg';
  SetArrayLength(Lines, 2);
  Lines[0] := '# Open Yeager data folder. Leave data empty to fly the built-in Arrow.';
  Lines[1] := 'data=' + DataPath;
  if not SaveStringsToUTF8FileWithoutBOM(ConfigPath, Lines, False) then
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
