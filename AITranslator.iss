
#define MyAppName "AITranslator"
#define MyAppVersion "0.1.1.0"
#define MyAppPublisher "Typestart"
#define MyAppURL "https://typestart.ru"
#define MyAppExeName "AITranslator.exe"
[Setup]
AppId={{52a1603711f6aadee008e6c8fba6816e}
AppName={#MyAppName}
AppVersion={#MyAppVersion}
AppVerName={#MyAppName}-{#MyAppVersion}
AppPublisher={#MyAppPublisher}
AppPublisherURL={#MyAppURL}
AppSupportURL={#MyAppURL}
AppUpdatesURL={#MyAppURL}
DefaultDirName={autopf}\{#MyAppName}
DisableDirPage=yes
DefaultGroupName={#MyAppPublisher}
DisableProgramGroupPage=yes
PrivilegesRequired=lowest
PrivilegesRequiredOverridesAllowed=commandline
OutputDir=C:/Users/sc-frame/Nextcloud2/projects/aitranslator
OutputBaseFilename=AITranslator-x64-0.1.1.0
Compression=lzma
SolidCompression=yes
WizardStyle=modern
[Files]
Source: "C:/Users/sc-frame/Nextcloud2/projects/aitranslator/windows/release\{#MyAppExeName}"; DestDir: "{app}"; Flags: ignoreversion
Source: "C:/Users/sc-frame/Nextcloud2/projects/aitranslator/windows/release\*"; DestDir: "{app}"; Flags: ignoreversion recursesubdirs createallsubdirs
[Languages]
Name: "russian"; MessagesFile: "compiler:Languages\Russian.isl"
[Tasks]
Name: "desktopicon"; Description: "{cm:CreateDesktopIcon}"; GroupDescription: "{cm:AdditionalIcons}"; Flags: unchecked
[Icons]
Name: "{group}\{#MyAppName}"; Filename: "{app}\{#MyAppExeName}"
Name: "{group}\{cm:UninstallProgram,{#MyAppName}}"; Filename: "{uninstallexe}"
Name: "{autodesktop}\{#MyAppName}"; Filename: "{app}\{#MyAppExeName}"; Tasks: desktopicon
[Run]
Filename: "{app}\{#MyAppExeName}"; Description: "{cm:LaunchProgram,{#StringChange(MyAppName, '&', '&&')}}"; Flags: nowait postinstall skipifsilent
