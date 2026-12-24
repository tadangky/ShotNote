; Windows installer. Build it with "scripts\app.cmd installer", which passes the defines below.
; Installs for the current user, so no administrator rights are needed.

#ifndef AppVersion
  #error Pass /DAppVersion=<x.y.z>. scripts\app.cmd installer reads it from CMakeLists.txt.
#endif
#ifndef StageDir
  #error Pass /DStageDir=<folder made by cmake --install>
#endif
#ifndef OutputDir
  #define OutputDir "..\dist"
#endif

#define AppName "ShotNote"
#define AppExe "bin\shotnote.exe"
#define AppUrl "https://github.com/tadangky/ShotNote"

[Setup]
; Never change the AppId: Windows uses it to find the installed copy for upgrades and uninstalling.
AppId={{7E0B6C53-2B0E-4C7B-9C51-5D0F1A6E8B42}
AppName={#AppName}
AppVersion={#AppVersion}
AppVerName={#AppName} {#AppVersion}
AppPublisher=tadangky
AppPublisherURL={#AppUrl}
AppSupportURL={#AppUrl}/issues
VersionInfoVersion={#AppVersion}
PrivilegesRequired=lowest
DefaultDirName={autopf}\{#AppName}
; Always its own folder, because an upgrade empties the subfolders listed in InstallDelete.
DisableDirPage=yes
DisableProgramGroupPage=yes
ArchitecturesAllowed=x64
ArchitecturesInstallIn64BitMode=x64
MinVersion=10.0
OutputDir={#OutputDir}
OutputBaseFilename={#AppName}-Setup-{#AppVersion}
SetupIconFile=..\resources\app.ico
UninstallDisplayIcon={app}\{#AppExe}
UninstallDisplayName={#AppName}
WizardStyle=modern
Compression=lzma2/max
SolidCompression=yes
; The code below asks the app to quit. Windows would close it without saving the image.
CloseApplications=no

[Languages]
Name: "english"; MessagesFile: "compiler:Default.isl"

[Tasks]
Name: "desktopicon"; Description: "{cm:CreateDesktopIcon}"; GroupDescription: "{cm:AdditionalIcons}"; Flags: unchecked

[InstallDelete]
; Files that a newer version no longer has.
Type: filesandordirs; Name: "{app}\bin"
Type: filesandordirs; Name: "{app}\plugins"
Type: filesandordirs; Name: "{app}\translations"

[Files]
Source: "{#StageDir}\*"; DestDir: "{app}"; Flags: ignoreversion recursesubdirs createallsubdirs
Source: "..\LICENSE"; DestDir: "{app}"; Flags: ignoreversion

[Icons]
Name: "{autoprograms}\{#AppName}"; Filename: "{app}\{#AppExe}"
Name: "{autodesktop}\{#AppName}"; Filename: "{app}\{#AppExe}"; Tasks: desktopicon

[Run]
Filename: "{app}\{#AppExe}"; Description: "{cm:LaunchProgram,{#AppName}}"; Flags: nowait postinstall skipifsilent

[Code]
const
  QuitSeconds = 30;
  RunKey = 'Software\Microsoft\Windows\CurrentVersion\Run';
  ApprovedKey = 'Software\Microsoft\Windows\CurrentVersion\Explorer\StartupApproved\Run';
  StillRunning = 'ShotNote is still running. If it asks about an unsaved image, answer there. '
    + 'Then quit it with File > Quit and try again.';

// Windows does not let anyone write to the file of a running program.
function IsRunning(const Exe: String): Boolean;
var
  Stream: TFileStream;
begin
  Result := False;
  if not FileExists(Exe) then
    Exit;
  try
    Stream := TFileStream.Create(Exe, fmOpenReadWrite or fmShareExclusive);
    Stream.Free;
  except
    Result := True;
  end;
end;

// The app runs in the background without a window. It asks about an unsaved image before it quits.
function QuitApp: Boolean;
var
  Exe: String;
  Code, Tries: Integer;
begin
  Exe := ExpandConstant('{app}\{#AppExe}');
  if IsRunning(Exe) then
  begin
    Exec(Exe, '--quit', '', SW_SHOWNORMAL, ewWaitUntilTerminated, Code);
    Tries := QuitSeconds * 5;
    while IsRunning(Exe) and (Tries > 0) do
    begin
      Sleep(200);
      Tries := Tries - 1;
    end;
  end;
  Result := not IsRunning(Exe);
end;

function PrepareToInstall(var NeedsRestart: Boolean): String;
begin
  if QuitApp then
    Result := ''
  else
    Result := StillRunning;
end;

function InitializeUninstall: Boolean;
begin
  Result := QuitApp;
  if not Result then
    SuppressibleMsgBox(StillRunning, mbError, MB_OK, IDOK);
end;

// "Start with the computer" is written by the app. Another copy of the app may own the entry.
procedure CurUninstallStepChanged(Step: TUninstallStep);
var
  Command: String;
begin
  if (Step = usUninstall) and RegQueryStringValue(HKCU, RunKey, 'shotnote', Command)
    and (Pos(Lowercase(ExpandConstant('"{app}\')), Lowercase(Command)) = 1) then
  begin
    RegDeleteValue(HKCU, RunKey, 'shotnote');
    RegDeleteValue(HKCU, ApprovedKey, 'shotnote');
  end;
end;
