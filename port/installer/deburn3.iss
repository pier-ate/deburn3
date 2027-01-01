; The Windows installer of deburn3 (Inno Setup 7). tools/portpackage.py calls it:
;   ISCC /DAppVersion=1.2.3 /DStage=<folder with the files> /O<output folder> port\installer\deburn3.iss
;
; It asks at the start: for all users (Program Files (x86), administrator rights) or only for this one
; (%LOCALAPPDATA%\Programs, none). An update keeps the choice; unattended: /ALLUSERS or /CURRENTUSER. Saves, settings and the log are in Saved Games\deburn3, the
; shader cache in %LOCALAPPDATA%\deburn3 (port/platform/gamefolder.cpp).
; It never copies the disc image: disc.txt holds its path (port/platform/gamefolder.cpp).

#ifndef AppVersion
  #error AppVersion is not given: use tools/portpackage.py
#endif
#ifndef Stage
  #error Stage is not given: use tools/portpackage.py
#endif

[Setup]
AppId={{6B5B1B0E-6E0C-4F0B-9C0A-3D2B7E3F4A15}
AppName=deburn3
AppVersion={#AppVersion}
AppVerName=deburn3 {#AppVersion}
DefaultDirName={autopf32}\deburn3
DisableProgramGroupPage=yes
PrivilegesRequired=admin
PrivilegesRequiredOverridesAllowed=dialog
; {localappdata} below: after an installation for all users, only the uninstalling user's shader cache is removed
UsedUserAreasWarning=no
ArchitecturesAllowed=x64compatible
; deburn3.exe is a 64-bit program, but Setup stays in 32-bit mode (no ArchitecturesInstallIn64BitMode, autopf32 above): it would not find
; the installations of 0.1.0 and 0.2.0 otherwise, and install a second copy beside them
; UTF-8 paths (port/platform/deburn3.manifest)
MinVersion=10.0.18362
OutputBaseFilename=deburn3-{#AppVersion}-setup
UninstallDisplayIcon={app}\deburn3.exe
Compression=lzma2
SolidCompression=yes
WizardStyle=modern

[Tasks]
Name: desktopicon; Description: "{cm:CreateDesktopIcon}"; Flags: unchecked

; what only the 32-bit versions (0.1.0, 0.2.0) had
[InstallDelete]
Type: files; Name: "{app}\dxc.exe"
Type: files; Name: "{app}\dxcompiler.dll"
Type: files; Name: "{app}\dxil.dll"

[Files]
Source: "{#Stage}\*"; DestDir: "{app}"; Flags: recursesubdirs ignoreversion

[Icons]
Name: "{autoprograms}\deburn3"; Filename: "{app}\deburn3.exe"; WorkingDir: "{app}"
Name: "{autodesktop}\deburn3"; Filename: "{app}\deburn3.exe"; WorkingDir: "{app}"; Tasks: desktopicon

[Run]
Filename: "{app}\deburn3.exe"; WorkingDir: "{app}"; Description: "{cm:LaunchProgram,deburn3}"; Flags: nowait postinstall skipifsilent unchecked

; The saves and deburn3.ini stay when deburn3 is uninstalled.
[UninstallDelete]
Type: filesandordirs; Name: "{localappdata}\deburn3\cache"
Type: dirifempty; Name: "{localappdata}\deburn3"
Type: files; Name: "{app}\disc.txt"

[Code]
var
  DiscPage: TInputFileWizardPage;

procedure InitializeWizard;
begin
  DiscPage := CreateInputFilePage(wpSelectDir, 'Your copy of the game',
    'Where is your disc image of Burnout 3: Takedown?',
    'deburn3 plays the game from your own disc image (.iso) of the USA or European version for the original Xbox. ' +
    'It is not copied: leave the file where it is.' + #13#10#13#10 +
    'You can leave this empty and put the .iso next to deburn3.exe later.');
  DiscPage.Add('Disc image:', 'Disc images (*.iso)|*.iso|All files|*.*', '.iso');
  { for an unattended installation: /ISO="path" }
  DiscPage.Values[0] := ExpandConstant('{param:ISO}');
end;

procedure CurPageChanged(CurPageID: Integer);
var
  Lines: TArrayOfString;
begin
  { an update: show the image that was chosen before }
  if (CurPageID = DiscPage.ID) and (DiscPage.Values[0] = '') then
    if LoadStringsFromFile(ExpandConstant('{app}\disc.txt'), Lines) and (GetArrayLength(Lines) > 0) then
      if FileExists(Lines[0]) then
        DiscPage.Values[0] := Lines[0];
end;

function NextButtonClick(CurPageID: Integer): Boolean;
begin
  Result := True;
  if (CurPageID = DiscPage.ID) and (DiscPage.Values[0] <> '') and not FileExists(DiscPage.Values[0]) then
  begin
    MsgBox('There is no such file:' + #13#10 + DiscPage.Values[0], mbError, MB_OK);
    Result := False;
  end;
end;

procedure CurStepChanged(CurStep: TSetupStep);
var
  Lines: TArrayOfString;
begin
  if (CurStep = ssPostInstall) and (DiscPage.Values[0] <> '') and FileExists(DiscPage.Values[0]) then
  begin
    SetArrayLength(Lines, 1);
    Lines[0] := DiscPage.Values[0];
    if not SaveStringsToUTF8FileWithoutBOM(ExpandConstant('{app}\disc.txt'), Lines, False) then
      Log('disc.txt could not be written');
  end;
end;
