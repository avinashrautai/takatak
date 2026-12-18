; Development installer. Do not publish as production without Windows QA/signing.
[Setup]
AppId={{36C48572-8DA5-44D2-8AEF-AFA29A1C3E88}
AppName=Vishwa Marathi Typing Tool
AppVersion=1.0.0 RC
AppVerName=Vishwa Marathi Typing Tool 1.0.0 RC
AppPublisher=Avinash Raut
AppPublisherURL=https://github.com/avinashrautai/takatak
AppSupportURL=https://github.com/avinashrautai/takatak/issues
AppUpdatesURL=https://github.com/avinashrautai/takatak/releases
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
WizardSizePercent=120,120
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
  LayoutPage: TWizardPage;
  FontsPage: TWizardPage;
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

procedure AddLabel(Page: TWizardPage; const Value: String; Top, Height: Integer; Marathi: Boolean);
var
  LabelControl: TNewStaticText;
begin
  LabelControl := TNewStaticText.Create(Page);
  LabelControl.Parent := Page.Surface;
  LabelControl.AutoSize := False;
  LabelControl.WordWrap := True;
  LabelControl.ShowAccelChar := False;
  LabelControl.Left := 0;
  LabelControl.Top := ScaleY(Top);
  LabelControl.Width := Page.SurfaceWidth;
  LabelControl.Height := ScaleY(Height);
  if Marathi then begin
    LabelControl.Font.Name := 'Nirmala UI';
    LabelControl.Font.Size := 11;
  end;
  LabelControl.Caption := Value;
end;

function NewGuideButton(Page: TWizardPage; const Caption: String; Left, Top, Width: Integer): TNewButton;
begin
  Result := TNewButton.Create(Page);
  Result.Parent := Page.Surface;
  Result.Caption := Caption;
  Result.Left := ScaleX(Left);
  Result.Top := ScaleY(Top);
  Result.Width := ScaleX(Width);
  Result.Height := ScaleY(26);
end;

procedure KeyText(const Value: String; X, Y, W, H, FontSize: Integer; IsMarathi: Boolean);
var
  L: TNewStaticText;
begin
  L := TNewStaticText.Create(LayoutPage);
  L.Parent := LayoutPage.Surface;
  L.AutoSize := False;
  L.ShowAccelChar := False;
  L.Alignment := taCenter;
  L.Left := X;
  L.Top := Y;
  L.Width := W;
  L.Height := H;
  if IsMarathi then L.Font.Name := 'Nirmala UI';
  L.Font.Size := FontSize;
  L.Caption := Value;
end;

procedure AddKey(Row, Col: Integer; const PhysicalKey, Normal, Shifted: String);
var
  W, X, Y: Integer;
begin
  W := LayoutPage.SurfaceWidth div 13;
  X := Col * W;
  if Row = 2 then X := X + W div 2;
  if Row = 3 then X := X + W;
  Y := ScaleY(23 + Row * 52);
  KeyText(PhysicalKey, X, Y, W, ScaleY(13), 8, False);
  KeyText(Normal, X, Y + ScaleY(13), W, ScaleY(19), 10, True);
  KeyText(Shifted, X, Y + ScaleY(32), W, ScaleY(19), 10, True);
end;

procedure InitializeWizard();
begin
  if WizardSilent then Exit;
  GuidePage := CreateCustomPage(wpWelcome, 'Getting started / सुरुवात', 'Install, switch keyboards and practise typing');
  AddLabel(GuidePage, '1. Install Vishwa. If Marathi (India) is missing, add it in Windows Language settings.', 0, 30, False);
  AddLabel(GuidePage, '2. Win + Space: choose Vishwa Marathi Typing Tool. Caps Lock OFF = Normal; ON = Shift.', 33, 32, False);
  AddLabel(GuidePage, '3. In Notepad or Word, try these keys with Caps Lock OFF. Uppercase letters mean Shift.', 67, 32, False);
  AddLabel(GuidePage, 'ejkBh 1234  →  मराठी १२३४     |     yMMw  →  लड्डू', 101, 28, True);
  AddLabel(GuidePage, 'jkmwr  →  राऊत     |     dSj~;k  →  कैऱ्या', 131, 28, True);
  AddLabel(GuidePage, 'Vishwa Settings: enable the Marathi profile or choose Western digits. Switch away and back after changing digits.', 162, 38, False);
  GuideButton := NewGuideButton(GuidePage, 'Open full offline typing guide', 0, 206, 280);
  GuideButton.OnClick := @ShowGuide;

  LayoutPage := CreateCustomPage(GuidePage.ID, 'Keyboard layout / कीबोर्ड रचना', 'Physical US ANSI keys: top = key, middle = Normal, bottom = Shift');
  AddLabel(LayoutPage, '◌ shows where a vowel sign attaches; reph = postfix र्. Use Win + Space for English.', 0, 23, True);
  AddKey(0, 0, '`', '◌ृ', '◌्');
  AddKey(0, 1, '1', '१', '!');
  AddKey(0, 2, '2', '२', '@');
  AddKey(0, 3, '3', '३', '#');
  AddKey(0, 4, '4', '४', '₹');
  AddKey(0, 5, '5', '५', ':');
  AddKey(0, 6, '6', '६', '''');
  AddKey(0, 7, '7', '७', '-');
  AddKey(0, 8, '8', '८', '*');
  AddKey(0, 9, '9', '९', '(');
  AddKey(0, 10, '0', '०', ')');
  AddKey(0, 11, '-', '.', 'ऋ');
  AddKey(0, 12, '=', 'त्र', '◌़');
  AddKey(1, 0, 'Q', '◌ु', 'फ');
  AddKey(1, 1, 'W', '◌ू', '◌ॅ');
  AddKey(1, 2, 'E', 'म', 'म्');
  AddKey(1, 3, 'R', 'त', 'त्');
  AddKey(1, 4, 'T', 'ज', 'ज्');
  AddKey(1, 5, 'Y', 'ल', 'ल्');
  AddKey(1, 6, 'U', 'न', 'न्');
  AddKey(1, 7, 'I', 'प', 'प्');
  AddKey(1, 8, 'O', 'व', 'व्');
  AddKey(1, 9, 'P', 'च', 'च्');
  AddKey(1, 10, '[', 'ख्', 'क्ष्');
  AddKey(1, 11, ']', ',', 'द्व');
  AddKey(1, 12, '\', '?', '|');
  AddKey(2, 0, 'A', '◌ं', '।');
  AddKey(2, 1, 'S', '◌े', '◌ै');
  AddKey(2, 2, 'D', 'क', 'क्');
  AddKey(2, 3, 'F', '◌ि', 'थ्');
  AddKey(2, 4, 'G', 'ह', 'ळ');
  AddKey(2, 5, 'H', '◌ी', 'भ्');
  AddKey(2, 6, 'J', 'र', 'श्र');
  AddKey(2, 7, 'K', '◌ा', 'ज्ञ');
  AddKey(2, 8, 'L', 'स', 'स्');
  AddKey(2, 9, ';', 'य', 'रू');
  AddKey(2, 10, '''', 'श्', 'ष्');
  AddKey(3, 0, 'Z', '◌्र', 'reph');
  AddKey(3, 1, 'X', 'ग', 'ग्');
  AddKey(3, 2, 'C', 'ब', 'ब्');
  AddKey(3, 3, 'V', 'अ', 'ट');
  AddKey(3, 4, 'B', 'इ', 'ठ');
  AddKey(3, 5, 'N', 'द', 'छ');
  AddKey(3, 6, 'M', 'उ', 'ड');
  AddKey(3, 7, ',', 'ए', 'ढ');
  AddKey(3, 8, '.', 'ण्', 'झ');
  AddKey(3, 9, '/', 'ध्', 'घ्');

  FontsPage := CreateCustomPage(LayoutPage.ID, 'Unicode fonts / युनिकोड फॉन्ट', 'Optional fonts for documents, books and everyday typing');
  AddLabel(FontsPage, 'Vishwa produces Unicode text; the selected font controls its appearance. No additional font is required to type.', 0, 35, False);
  AddLabel(FontsPage, 'Nirmala UI — Windows font, suitable for everyday documents.', 40, 22, False);
  NirmalaButton := NewGuideButton(FontsPage, 'Microsoft font information', 0, 63, 250);
  NirmalaButton.OnClick := @ShowNirmala;
  AddLabel(FontsPage, 'Noto Sans Devanagari — modern, general-purpose Unicode font.', 94, 20, False);
  SansButton := NewGuideButton(FontsPage, 'Open Noto Sans download page', 0, 117, 250);
  SansButton.OnClick := @ShowSans;
  AddLabel(FontsPage, 'Noto Serif Devanagari — reading, printing and longer documents.', 148, 22, False);
  SerifButton := NewGuideButton(FontsPage, 'Open Noto Serif download page', 0, 171, 250);
  SerifButton.OnClick := @ShowSerif;
  AddLabel(FontsPage, 'For optional downloads: unzip the font, right-click its TTF/OTF file and select Install. Reopen your document app and select the font. Setup does not download or install fonts.', 204, 43, False);
end;
