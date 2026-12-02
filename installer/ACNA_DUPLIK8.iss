; ACNA DUPLIK8 - Inno Setup 6 script
; Build the plugin first with build.ps1, then compile this script with ISCC.exe.

#define MyAppName "ACNA DUPLIK8"
#define MyAppVersion "1.0.0"
#define MyAppPublisher "ACNA Audio"
#define MyPluginBundle "..\build\DUPLIK8_artefacts\Release\VST3\ACNA DUPLIK8.vst3"
#define MyStandalone "..\build\DUPLIK8_artefacts\Release\Standalone\ACNA DUPLIK8.exe"

[Setup]
WizardImageFile=..\Assets\acna-wizard.bmp
WizardSmallImageFile=..\Assets\acna-wizard-small.bmp
AppId={{3F7B2C1D-8E4A-4B6C-9D21-7A5E8C4B1F32}
AppName={#MyAppName}
AppVersion={#MyAppVersion}
AppVerName={#MyAppName} {#MyAppVersion}
AppPublisher={#MyAppPublisher}
DefaultDirName={autopf}\ACNA Audio\DUPLIK8
DefaultGroupName=ACNA Audio\DUPLIK8
DisableProgramGroupPage=yes
OutputDir=..\dist
OutputBaseFilename=ACNA_DUPLIK8_{#MyAppVersion}_Setup
Compression=lzma2/max
SolidCompression=yes
WizardStyle=modern
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
PrivilegesRequired=admin
UninstallDisplayName={#MyAppName}
UninstallDisplayIcon={app}\ACNA DUPLIK8.exe
SetupIconFile=..\Assets\acna-audio.ico
SetupLogging=yes
VersionInfoVersion=1.0.0.0
VersionInfoCompany={#MyAppPublisher}
VersionInfoProductName={#MyAppName}
VersionInfoDescription=DUPLIK8 installer

[Languages]
Name: "english"; MessagesFile: "compiler:Default.isl"

[Tasks]
Name: "desktopicon"; Description: "Create a desktop shortcut"; GroupDescription: "Additional shortcuts:"; Flags: unchecked

[Files]
Source: "{#MyPluginBundle}\*"; DestDir: "{commoncf64}\VST3\ACNA DUPLIK8.vst3"; Flags: ignoreversion recursesubdirs createallsubdirs
Source: "{#MyStandalone}"; DestDir: "{app}"; Flags: ignoreversion
Source: "..\README.md"; DestDir: "{app}"; Flags: ignoreversion
Source: "..\CHANGELOG.md"; DestDir: "{app}"; Flags: ignoreversion
Source: "..\docs\MANUAL.md"; DestDir: "{app}\Docs"; Flags: ignoreversion
Source: "..\docs\VALIDATION.md"; DestDir: "{app}\Docs"; Flags: ignoreversion
Source: "..\docs\images\*"; DestDir: "{app}\Docs\images"; Flags: ignoreversion

Source: "..\docs\*.docx"; DestDir: "{app}\docs"; Flags: ignoreversion skipifsourcedoesntexist
Source: "..\README.md"; DestDir: "{app}"; Flags: ignoreversion skipifsourcedoesntexist

[Icons]
Name: "{group}\ACNA DUPLIK8"; Filename: "{app}\ACNA DUPLIK8.exe"
Name: "{group}\DUPLIK8 Manual"; Filename: "{app}\Docs\MANUAL.md"
Name: "{group}\Uninstall ACNA DUPLIK8"; Filename: "{uninstallexe}"
Name: "{autodesktop}\ACNA DUPLIK8"; Filename: "{app}\ACNA DUPLIK8.exe"; Tasks: desktopicon

[Run]
Filename: "{app}\ACNA DUPLIK8.exe"; Description: "Launch ACNA DUPLIK8"; Flags: nowait postinstall skipifsilent

[UninstallDelete]
Type: filesandordirs; Name: "{commoncf64}\VST3\ACNA DUPLIK8.vst3"

