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
DisableDirPage=yes
DisableReadyPage=yes
DisableReadyMemo=yes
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
WizardStyle=modern dynamic windows11 hidebevels includetitlebar
WizardSizePercent=115,115
WizardResizable=no
WizardImageFile=brand\app-mark.png
WizardSmallImageFile=brand\app-mark.png
SetupIconFile=..\windows\taktak.ico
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
Name: "{group}\Typing Guide, Keyboard and Fonts"; Filename: "{app}\docs\Keyboard-Layout.html"
Name: "{group}\Uninstall Vishwa"; Filename: "{uninstallexe}"
[Run]
Filename: "{app}\TaktakSettings.exe"; Parameters: "/enable-profile"; Flags: runhidden waituntilterminated runasoriginaluser
[UninstallRun]
Filename: "{app}\TaktakSettings.exe"; Parameters: "/disable-profile"; Flags: runhidden waituntilterminated skipifdoesntexist; RunOnceId: "DisableCurrentUserProfile"

[Code]
var
  OriginalNextLeft, OriginalNextWidth: Integer;

procedure InitializeWizard();
var
  W, IconSize: Integer;
begin
  if WizardSilent then Exit;
  OriginalNextLeft := WizardForm.NextButton.Left;
  OriginalNextWidth := WizardForm.NextButton.Width;
  W := WizardForm.WelcomePage.ClientWidth;
  IconSize := ScaleX(96);
  WizardForm.WizardBitmapImage.SetBounds((W - IconSize) div 2, ScaleY(20), IconSize, IconSize);
  WizardForm.WizardBitmapImage.Stretch := True;
  WizardForm.WelcomeLabel1.AutoSize := False;
  WizardForm.WelcomeLabel1.Alignment := taCenter;
  WizardForm.WelcomeLabel1.Font.Size := 29;
  WizardForm.WelcomeLabel1.SetBounds(ScaleX(20), ScaleY(126), W - ScaleX(40), ScaleY(44));
  WizardForm.WelcomeLabel1.Caption := 'Vishwa';
  WizardForm.WelcomeLabel2.AutoSize := False;
  WizardForm.WelcomeLabel2.WordWrap := True;
  WizardForm.WelcomeLabel2.Alignment := taCenter;
  WizardForm.WelcomeLabel2.Font.Size := 11;
  WizardForm.WelcomeLabel2.SetBounds(ScaleX(20), ScaleY(176), W - ScaleX(40), ScaleY(94));
  WizardForm.WelcomeLabel2.Caption := 'मराठी टायपिंग टूल' + #13#10 + 'Native, offline Unicode typing' + #13#10 + #13#10 +
    '1.0.0 RC  •  Windows 10 / 11 (64-bit)';
end;

procedure CurPageChanged(CurPageID: Integer);
begin
  if WizardSilent then Exit;
  if CurPageID = wpWelcome then begin
    WizardForm.NextButton.Width := ScaleX(152);
    WizardForm.NextButton.Left := WizardForm.CancelButton.Left - ScaleX(8) - WizardForm.NextButton.Width;
    WizardForm.NextButton.Caption := SetupMessage(msgButtonInstall);
  end else begin
    WizardForm.NextButton.Width := OriginalNextWidth;
    WizardForm.NextButton.Left := OriginalNextLeft;
  end;
end;
