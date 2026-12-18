; Development installer. Do not publish as production without Windows QA/signing.
[Setup]
AppId={{36C48572-8DA5-44D2-8AEF-AFA29A1C3E88}
AppName=Vishwa Marathi Typing Tool
AppVersion=1.0.0 RC
AppVerName=Vishwa Marathi Typing Tool 1.0.0 RC
AppPublisher=Avinash Raut
VersionInfoVersion=1.0.0.0
VersionInfoProductVersion=1.0.0.0
VersionInfoProductTextVersion=1.0.0.0
VersionInfoProductName=Vishwa Marathi Typing Tool
VersionInfoCompany=Avinash Raut
DefaultDirName={autopf}\Taktak
DefaultGroupName=Vishwa
DisableProgramGroupPage=yes
DisableWelcomePage=no
PrivilegesRequired=admin
ArchitecturesAllowed=x64os
ArchitecturesInstallIn64BitMode=x64os
MinVersion=10.0
OutputDir=..\dist
#ifdef RequireSigning
OutputBaseFilename=Vishwa-1.0.0-RC-Signed-Setup-x64
#else
#ifdef SignPathPackage
OutputBaseFilename=Vishwa-1.0.0-RC-Setup-ToSign-x64
#else
OutputBaseFilename=Vishwa-1.0.0-RC-Setup-x64
#endif
#endif
Compression=lzma2
SolidCompression=yes
WizardStyle=modern
#ifdef RequireSigning
SignTool=release
SignedUninstaller=yes
#endif
#ifdef SignPathPackage
SignedUninstaller=yes
SignedUninstallerDir=..\dist\signpath-uninstaller
#endif
UninstallDisplayName=Vishwa Marathi Typing Tool
UninstallDisplayIcon={app}\TaktakSettings.exe
CloseApplications=yes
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
Source: "..\LICENSE"; DestDir: "{app}\docs"; Flags: ignoreversion
Source: "..\LICENSE-NOTICE.md"; DestDir: "{app}\docs"; Flags: ignoreversion
Source: "..\docs\PRIVACY.md"; DestDir: "{app}\docs"; Flags: ignoreversion
Source: "..\docs\CODE-SIGNING-POLICY.md"; DestDir: "{app}\docs"; Flags: ignoreversion
Source: "..\docs\Keyboard-Layout.html"; DestDir: "{app}\docs"; Flags: ignoreversion
Source: "..\dist\Vishwa-1.0.0-RC-Source.zip"; DestDir: "{app}\source"; Flags: ignoreversion
[Icons]
Name: "{group}\Vishwa Settings"; Filename: "{app}\TaktakSettings.exe"
Name: "{group}\Getting Started and Keyboard Layout"; Filename: "{app}\docs\Keyboard-Layout.html"
Name: "{group}\Uninstall Vishwa"; Filename: "{uninstallexe}"
[Run]
Filename: "{app}\TaktakSettings.exe"; Parameters: "/enable-profile"; Flags: runhidden waituntilterminated runasoriginaluser
Filename: "{app}\TaktakSettings.exe"; Description: "Open Vishwa Settings"; Flags: postinstall nowait skipifsilent runasoriginaluser unchecked
Filename: "{app}\docs\Keyboard-Layout.html"; Description: "Open the getting-started guide and keyboard layout"; Flags: postinstall shellexec nowait skipifsilent runasoriginaluser
[UninstallRun]
Filename: "{app}\TaktakSettings.exe"; Parameters: "/disable-profile"; Flags: runhidden waituntilterminated skipifdoesntexist; RunOnceId: "DisableCurrentUserProfile"

[Code]
var
  GuidePage: TWizardPage;
  GuideButton: TNewButton;
  NirmalaButton: TNewButton;
  SansButton: TNewButton;
  SerifButton: TNewButton;

procedure OpenReference(const Target: String);
var
  ErrorCode: Integer;
begin
  if not ShellExecAsOriginalUser('open', Target, '', '', SW_SHOWNORMAL, ewNoWait, ErrorCode) then
    MsgBox('Windows could not open the reference. You can open it after installation from the Vishwa Start menu.', mbInformation, MB_OK);
end;

procedure ShowGuide(Sender: TObject);
begin
  try
    ExtractTemporaryFile('Keyboard-Layout.html');
    OpenReference(ExpandConstant('{tmp}\Keyboard-Layout.html'));
  except
    MsgBox('The full guide will be available from the Start menu after installation.', mbInformation, MB_OK);
  end;
end;

procedure ShowNirmala(Sender: TObject);
begin
  OpenReference('https://learn.microsoft.com/en-us/typography/font-list/nirmala-ui');
end;

procedure ShowSans(Sender: TObject);
begin
  OpenReference('https://fonts.google.com/specimen/Noto+Sans+Devanagari');
end;

procedure ShowSerif(Sender: TObject);
begin
  OpenReference('https://fonts.google.com/specimen/Noto+Serif+Devanagari');
end;

procedure AddGuideLabel(const Value: String; Top: Integer);
var
  LabelControl: TNewStaticText;
begin
  LabelControl := TNewStaticText.Create(GuidePage);
  LabelControl.Parent := GuidePage.Surface;
  LabelControl.AutoSize := False;
  LabelControl.WordWrap := True;
  LabelControl.Left := 0;
  LabelControl.Top := ScaleY(Top);
  LabelControl.Width := GuidePage.SurfaceWidth;
  LabelControl.Height := ScaleY(36);
  LabelControl.Caption := Value;
end;

function NewGuideButton(const Caption: String; Left, Top, Width: Integer): TNewButton;
begin
  Result := TNewButton.Create(GuidePage);
  Result.Parent := GuidePage.Surface;
  Result.Caption := Caption;
  Result.Left := ScaleX(Left);
  Result.Top := ScaleY(Top);
  Result.Width := ScaleX(Width);
  Result.Height := ScaleY(26);
end;

procedure InitializeWizard();
begin
  if WizardSilent then Exit;
  GuidePage := CreateCustomPage(wpWelcome, 'Start typing Marathi', 'Keyboard layout, Unicode fonts and first steps');
  AddGuideLabel('1. Install Vishwa. Add Marathi (India) in Windows language settings if needed.', 0);
  AddGuideLabel('2. Use Win + Space to select Vishwa. Caps Lock OFF = Normal; ON = Shift.', 39);
  AddGuideLabel('3. Open Notepad or Word. Type ejkBh with Caps Lock OFF to try Marathi.', 78);
  GuideButton := NewGuideButton('View full keyboard layout and examples', 0, 119, 290);
  GuideButton.OnClick := @ShowGuide;
  AddGuideLabel('Optional Unicode fonts: Nirmala UI is included in Windows. Noto fonts are optional downloads. No font is required or downloaded by Setup.', 155);
  NirmalaButton := NewGuideButton('Nirmala UI', 0, 205, 105);
  NirmalaButton.OnClick := @ShowNirmala;
  SansButton := NewGuideButton('Noto Sans', 111, 205, 105);
  SansButton.OnClick := @ShowSans;
  SerifButton := NewGuideButton('Noto Serif', 222, 205, 105);
  SerifButton.OnClick := @ShowSerif;
end;
