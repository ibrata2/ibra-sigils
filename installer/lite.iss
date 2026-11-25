#ifndef AppVersion
  #define AppVersion "1.0.0"
#endif

[Setup]
AppId={{8C1B5E2A-4F7D-4B8E-9A61-1B2C3D4E5F60}
AppName=IBRA SIGILS Lite
AppVerName=IBRA SIGILS Lite {#AppVersion}
AppVersion={#AppVersion}
VersionInfoVersion={#AppVersion}
AppPublisher=IBRAPROGRAM - ابراهيم الخزرجي
AppPublisherURL=https://ibraprogram.netlify.app/
AppSupportURL=https://t.me/ibraprogram
AppUpdatesURL=https://ibraprogram.netlify.app/
DefaultDirName={autopf}\IBRA SIGILS Lite
DefaultGroupName=IBRA SIGILS
DisableProgramGroupPage=yes
UninstallDisplayIcon={app}\IbraSigils.exe
UninstallDisplayName=IBRA SIGILS Lite
OutputDir=..\release
OutputBaseFilename=IBRA-SIGILS-Lite-Setup-{#AppVersion}
SetupIconFile=..\lite\src\app.ico
Compression=lzma2/max
SolidCompression=yes
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
WizardStyle=modern
PrivilegesRequiredOverridesAllowed=dialog
CloseApplications=yes

[Languages]
#ifexist "Arabic.isl"
Name: "arabic"; MessagesFile: "Arabic.isl"
#endif
Name: "english"; MessagesFile: "compiler:Default.isl"

[Tasks]
Name: "desktopicon"; Description: "{cm:CreateDesktopIcon}"; GroupDescription: "{cm:AdditionalIcons}"

[Files]
Source: "..\dist\*"; DestDir: "{app}"; Flags: ignoreversion recursesubdirs createallsubdirs
#ifexist "MicrosoftEdgeWebview2Setup.exe"
Source: "MicrosoftEdgeWebview2Setup.exe"; DestDir: "{tmp}"; Flags: deleteafterinstall; Check: NeedsWebView2
#endif

[Icons]
Name: "{autoprograms}\IBRA SIGILS Lite"; Filename: "{app}\IbraSigils.exe"
Name: "{autodesktop}\IBRA SIGILS Lite"; Filename: "{app}\IbraSigils.exe"; Tasks: desktopicon

[Run]
#ifexist "MicrosoftEdgeWebview2Setup.exe"
Filename: "{tmp}\MicrosoftEdgeWebview2Setup.exe"; Parameters: "/silent /install"; StatusMsg: "WebView2 Runtime..."; Check: NeedsWebView2; Flags: waituntilterminated
#endif
Filename: "{app}\IbraSigils.exe"; Description: "{cm:LaunchProgram,IBRA SIGILS Lite}"; Flags: nowait postinstall skipifsilent

[Code]
function HasWV(Root: Integer; Key: String): Boolean;
var
  v: String;
begin
  Result := RegQueryStringValue(Root, Key, 'pv', v) and (v <> '') and (v <> '0.0.0.0');
end;

function NeedsWebView2: Boolean;
begin
  Result := not (HasWV(HKLM, 'SOFTWARE\WOW6432Node\Microsoft\EdgeUpdate\Clients\{F3017226-FE2A-4295-8BDF-00C3A9A7E4C5}')
    or HasWV(HKLM, 'SOFTWARE\Microsoft\EdgeUpdate\Clients\{F3017226-FE2A-4295-8BDF-00C3A9A7E4C5}')
    or HasWV(HKCU, 'Software\Microsoft\EdgeUpdate\Clients\{F3017226-FE2A-4295-8BDF-00C3A9A7E4C5}'));
end;
