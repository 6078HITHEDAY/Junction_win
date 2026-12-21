#define Client "Software\Clients\StartMenuInternet\Junction"
#define Capabilities Client + "\Capabilities"
#define ProgID "Software\Classes\Junction.URL"

[Setup]
AppId=re.sonny.Junction.Windows
AppName=Junction
AppVersion={#GetFileVersion("publish\Junction.exe")}
DefaultDirName={localappdata}\Programs\Junction
PrivilegesRequired=lowest
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
MinVersion=10.0.19045
ChangesAssociations=yes
WizardStyle=modern
SetupIconFile=Junction\Junction.ico
UninstallDisplayIcon={app}\Junction.exe
OutputBaseFilename=Junction-Setup-x64
Compression=lzma2
SolidCompression=yes

[Files]
Source: "publish\*"; DestDir: "{app}"; Excludes: "*.pdb"; Flags: recursesubdirs ignoreversion
Source: "..\COPYING"; DestDir: "{app}"

[Icons]
Name: "{userprograms}\Junction"; Filename: "{app}\Junction.exe"

[Registry]
Root: HKCU; Subkey: "{#ProgID}"; ValueType: string; ValueData: "Junction URL"; Flags: uninsdeletekey
Root: HKCU; Subkey: "{#ProgID}"; ValueType: string; ValueName: "URL Protocol"; ValueData: ""
Root: HKCU; Subkey: "{#ProgID}\DefaultIcon"; ValueType: string; ValueData: """{app}\Junction.exe"",0"
Root: HKCU; Subkey: "{#ProgID}\shell\open\command"; ValueType: string; ValueData: """{app}\Junction.exe"" ""%1"""
Root: HKCU; Subkey: "{#Client}"; ValueType: string; ValueData: "Junction"; Flags: uninsdeletekey
Root: HKCU; Subkey: "{#Client}\DefaultIcon"; ValueType: string; ValueData: """{app}\Junction.exe"",0"
Root: HKCU; Subkey: "{#Client}\shell\open\command"; ValueType: string; ValueData: """{app}\Junction.exe"""
Root: HKCU; Subkey: "{#Capabilities}"; ValueType: string; ValueName: "ApplicationName"; ValueData: "Junction"
Root: HKCU; Subkey: "{#Capabilities}"; ValueType: string; ValueName: "ApplicationDescription"; ValueData: "Choose a browser for each link."
Root: HKCU; Subkey: "{#Capabilities}"; ValueType: string; ValueName: "ApplicationIcon"; ValueData: """{app}\Junction.exe"",0"
Root: HKCU; Subkey: "{#Capabilities}\URLAssociations"; ValueType: string; ValueName: "http"; ValueData: "Junction.URL"
Root: HKCU; Subkey: "{#Capabilities}\URLAssociations"; ValueType: string; ValueName: "https"; ValueData: "Junction.URL"
Root: HKCU; Subkey: "Software\RegisteredApplications"; ValueType: string; ValueName: "Junction"; ValueData: "{#Capabilities}"; Flags: uninsdeletevalue

[Run]
Filename: "{app}\Junction.exe"; Description: "Open Junction to configure default apps"; Flags: nowait postinstall skipifsilent

[Code]
procedure CurUninstallStepChanged(Step: TUninstallStep);
begin
  if (Step = usPostUninstall) and not UninstallSilent then
    MsgBox('Choose your preferred browser in Windows Settings > Apps > Default apps for HTTP and HTTPS.', mbInformation, MB_OK);
end;
