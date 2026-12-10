; Development installer. Do not publish as production without Windows QA/signing.
[Setup]
AppId={{36C48572-8DA5-44D2-8AEF-AFA29A1C3E88}
AppName=Taktak Marathi Typewriter
AppVersion=0.2.0 Development
AppPublisher=Taktak
DefaultDirName={autopf}\Taktak
DefaultGroupName=Taktak
DisableProgramGroupPage=yes
PrivilegesRequired=admin
ArchitecturesAllowed=x64os
ArchitecturesInstallIn64BitMode=x64os
MinVersion=10.0
OutputDir=..\dist
OutputBaseFilename=Taktak-0.2.0-Development-Setup-x64
Compression=lzma2
SolidCompression=yes
WizardStyle=modern
UninstallDisplayName=Taktak Marathi Typewriter
UninstallDisplayIcon={app}\TaktakSettings.exe
CloseApplications=no
RestartApplications=no
[Files]
Source: "..\build\Win32\Release\TaktakTIP.dll"; DestDir: "{app}\x86"; Flags: 32bit regserver replacesameversion restartreplace uninsrestartdelete
Source: "..\build\x64\Release\TaktakTIP.dll"; DestDir: "{app}\x64"; Flags: 64bit regserver replacesameversion restartreplace uninsrestartdelete
Source: "..\build\x64\Release\TaktakSettings.exe"; DestDir: "{app}"; Flags: ignoreversion
Source: "..\docs\KEYMAP.md"; DestDir: "{app}\docs"; Flags: ignoreversion
Source: "..\docs\WINDOWS-TESTS.md"; DestDir: "{app}\docs"; Flags: ignoreversion
Source: "..\docs\THIRD-PARTY.md"; DestDir: "{app}\docs"; Flags: ignoreversion
Source: "..\docs\LGPL-2.1.txt"; DestDir: "{app}\docs"; Flags: ignoreversion
Source: "..\README.md"; DestDir: "{app}\docs"; Flags: ignoreversion
[Icons]
Name: "{group}\Taktak Settings"; Filename: "{app}\TaktakSettings.exe"
Name: "{group}\Keyboard Layout"; Filename: "{app}\docs\KEYMAP.md"
Name: "{group}\Uninstall Taktak"; Filename: "{uninstallexe}"
[Run]
Filename: "{app}\TaktakSettings.exe"; Description: "Open Taktak Settings"; Flags: postinstall nowait skipifsilent runasoriginaluser
