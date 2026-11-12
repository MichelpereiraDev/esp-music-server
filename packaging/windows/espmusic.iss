; Instalador do ESP Music para Windows (Inno Setup 6).
; Uso (depois de "flutter build windows --release" dentro de app/):
;   ISCC.exe /DAppVersion=1.0.0 packaging\windows\espmusic.iss
; O instalador é gerado em dist\.

#ifndef AppVersion
  #define AppVersion "1.0.0"
#endif

[Setup]
AppId={{BDD6F283-9D05-43ED-A498-9ECADEAE6D86}
AppName=ESP Music
AppVersion={#AppVersion}
AppPublisher=ESP Music
DefaultDirName={autopf}\ESP Music
DefaultGroupName=ESP Music
DisableProgramGroupPage=yes
OutputDir=..\..\dist
OutputBaseFilename=espmusic-{#AppVersion}-windows-setup
SetupIconFile=..\..\app\windows_overrides\app_icon.ico
UninstallDisplayIcon={app}\espmusic.exe
Compression=lzma2
SolidCompression=yes
WizardStyle=modern
ArchitecturesInstallIn64BitMode=x64compatible
PrivilegesRequired=lowest
PrivilegesRequiredOverridesAllowed=dialog

[Languages]
Name: "brazilianportuguese"; MessagesFile: "compiler:Languages\BrazilianPortuguese.isl"
Name: "english"; MessagesFile: "compiler:Default.isl"

[Tasks]
Name: "desktopicon"; Description: "{cm:CreateDesktopIcon}"; GroupDescription: "{cm:AdditionalIcons}"; Flags: unchecked

[Files]
Source: "..\..\app\build\windows\x64\runner\Release\*"; DestDir: "{app}"; Flags: ignoreversion recursesubdirs createallsubdirs

[Icons]
Name: "{autoprograms}\ESP Music"; Filename: "{app}\espmusic.exe"
Name: "{autodesktop}\ESP Music"; Filename: "{app}\espmusic.exe"; Tasks: desktopicon

[Run]
Filename: "{app}\espmusic.exe"; Description: "{cm:LaunchProgram,ESP Music}"; Flags: nowait postinstall skipifsilent
