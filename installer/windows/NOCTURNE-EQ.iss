; NOCTURNE EQ - Windows 10+ x64 VST3 installer
#define MyAppName "NOCTURNE EQ"
#define MyAppVersion "0.1.0"
#define MyAppPublisher "NOCTURNE FX"
#define MyVst3Path "..\..\build\NOCTURNE_EQ_artefacts\Release\VST3\NOCTURNE EQ.vst3"

[Setup]
AppId={{B8BCE47C-7A6A-4E2A-8D9A-3F1D6D4B6E21}
AppName={#MyAppName}
AppVersion={#MyAppVersion}
AppPublisher={#MyAppPublisher}
DefaultDirName={autopf}\NOCTURNE EQ
DisableProgramGroupPage=yes
PrivilegesRequired=admin
ArchitecturesAllowed=x64
ArchitecturesInstallIn64BitMode=x64
OutputDir=..\..\build
OutputBaseFilename=NOCTURNE-EQ-Windows-x64-Setup
Compression=lzma2
SolidCompression=yes
WizardStyle=modern
UninstallDisplayIcon={commoncf64}\VST3\NOCTURNE EQ.vst3\Contents\x86_64-win\NOCTURNE EQ.vst3

[Files]
Source: "{#MyVst3Path}\*"; DestDir: "{commoncf64}\VST3\NOCTURNE EQ.vst3"; Flags: ignoreversion recursesubdirs createallsubdirs

[UninstallDelete]
Type: filesandordirs; Name: "{commoncf64}\VST3\NOCTURNE EQ.vst3"

[Code]
function InitializeSetup(): Boolean;
begin
  if GetWindowsVersion < $0A000000 then
  begin
    MsgBox('NOCTURNE EQ requires Windows 10 or newer.', mbError, MB_OK);
    Result := False;
  end
  else if not IsWin64 then
  begin
    MsgBox('NOCTURNE EQ requires 64-bit Windows.', mbError, MB_OK);
    Result := False;
  end
  else
    Result := True;
end;
