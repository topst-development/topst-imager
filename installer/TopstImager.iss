; Copyright (C) 2026 Telechips Inc.
; SPDX-License-Identifier: LGPL-3.0-only

#ifndef AppVersion
  #define AppVersion "0.9.0-b"
#endif

#ifndef AppNumericVersion
  #define AppNumericVersion "0.9.0"
#endif

#ifndef DistDir
  #define DistDir "..\dist"
#endif

#ifndef OutputDir
  #define OutputDir "..\release"
#endif

#ifndef IconFile
  #define IconFile "..\images\topstlogo.ico"
#endif

#ifndef InstallerAssetsDir
  #define InstallerAssetsDir "assets"
#endif

#ifndef InstallerBaseName
  #define InstallerBaseName "TOPST-Imager-" + AppVersion + "-Windows-x64-Setup"
#endif

#define AppExeName "TOPST Imager.exe"

[Setup]
AppId={{9EA594B8-C09C-4A17-AEB7-18FC1F8EBFAA}
AppName=TOPST Imager
AppVersion={#AppVersion}
AppVerName=TOPST Imager v{#AppVersion}
AppPublisher=Telechips
DefaultDirName={localappdata}\Programs\TOPST Imager
DisableDirPage=no
DefaultGroupName=TOPST Imager
DisableProgramGroupPage=yes
DisableWelcomePage=no
OutputDir={#OutputDir}
OutputBaseFilename={#InstallerBaseName}
SetupIconFile={#IconFile}
UninstallDisplayIcon={app}\{#AppExeName}
PrivilegesRequired=lowest
SetupArchitecture=x64
MinVersion=10.0
Compression=lzma2/ultra64
SolidCompression=yes
WizardStyle=modern dynamic windows11 hidebevels
WizardSizePercent=120
WizardBackColor=#F5F7FB
WizardBackColorDynamicDark=#111827
WizardImageFile={#InstallerAssetsDir}\wizard-banner.png
WizardImageFileDynamicDark={#InstallerAssetsDir}\wizard-banner.png
WizardImageBackColor=#0B1F3A
WizardImageBackColorDynamicDark=#0B1F3A
WizardSmallImageFile={#InstallerAssetsDir}\wizard-logo.png
WizardSmallImageFileDynamicDark={#InstallerAssetsDir}\wizard-logo.png
WizardSmallImageBackColor=none
WizardSmallImageBackColorDynamicDark=none
CloseApplications=yes
RestartApplications=no
ShowLanguageDialog=auto
UsePreviousAppDir=yes
UsePreviousLanguage=yes
UsePreviousTasks=yes
VersionInfoCompany=Telechips
VersionInfoDescription=TOPST Imager Setup
VersionInfoProductName=TOPST Imager
VersionInfoProductVersion={#AppNumericVersion}
VersionInfoVersion={#AppNumericVersion}
VersionInfoProductTextVersion={#AppVersion}
VersionInfoTextVersion={#AppVersion}
VersionInfoOriginalFileName={#InstallerBaseName}.exe

[Languages]
Name: "korean"; MessagesFile: "compiler:Languages\Korean.isl"
Name: "english"; MessagesFile: "compiler:Default.isl"

[Messages]
korean.WelcomeLabel1=TOPST Imager 설치를 시작합니다
korean.WelcomeLabel2=이 설치 프로그램은 [name/ver]을(를) 사용자 계정에 설치합니다.%n%n설치를 계속하기 전에 실행 중인 TOPST Imager와 다른 프로그램을 종료하는 것이 좋습니다.
english.WelcomeLabel1=Welcome to TOPST Imager
english.WelcomeLabel2=This wizard installs [name/ver] for your Windows account.%n%nWe recommend closing TOPST Imager and other running applications before continuing.

[CustomMessages]
korean.DesktopShortcut=바탕 화면에 TOPST Imager 바로 가기 만들기
korean.AdditionalTasks=추가 옵션
korean.LaunchApp=TOPST Imager 바로 실행
korean.AlreadyInstalled=TOPST Imager가 이미 설치되어 있습니다.%n%n기존 버전을 제거한 후 TOPST Imager v%s을(를) 다시 설치하시겠습니까?
korean.UninstallFailed=기존 TOPST Imager를 제거하지 못했습니다. 실행 중인 TOPST Imager를 종료한 후 다시 시도하세요.
korean.UninstallerMissing=기존 TOPST Imager의 제거 프로그램을 찾을 수 없습니다. Windows 앱 설정에서 기존 프로그램을 제거한 후 다시 시도하세요.
english.DesktopShortcut=Create a TOPST Imager desktop shortcut
english.AdditionalTasks=Additional options
english.LaunchApp=Launch TOPST Imager now
english.AlreadyInstalled=TOPST Imager is already installed.%n%nDo you want to remove the existing version and reinstall TOPST Imager v%s?
english.UninstallFailed=The existing TOPST Imager installation could not be removed. Close TOPST Imager and try again.
english.UninstallerMissing=The uninstaller for the existing TOPST Imager installation could not be found. Remove it from Windows Settings and try again.

[Tasks]
Name: "desktopicon"; Description: "{cm:DesktopShortcut}"; GroupDescription: "{cm:AdditionalTasks}"; Flags: unchecked

[Files]
Source: "{#DistDir}\*"; DestDir: "{app}"; Flags: ignoreversion recursesubdirs createallsubdirs

[Icons]
Name: "{group}\TOPST Imager"; Filename: "{app}\{#AppExeName}"
Name: "{autodesktop}\TOPST Imager"; Filename: "{app}\{#AppExeName}"; Tasks: desktopicon

[Registry]
Root: HKCU; Subkey: "Software\TOPST\TopstImager"; ValueType: string; ValueName: "InstallDir"; ValueData: "{app}"; Flags: uninsdeletekey
Root: HKCU; Subkey: "Software\TOPST\TopstImager"; ValueType: string; ValueName: "Version"; ValueData: "{#AppVersion}"; Flags: uninsdeletekey

[Run]
Filename: "{app}\{#AppExeName}"; Description: "{cm:LaunchApp}"; Flags: nowait postinstall skipifsilent

[Code]
const
  WM_CLOSE = $0010;

var
  ExistingInstallChecked: Boolean;

function ExistingInstallDirectory(): String;
begin
  Result := '';
  RegQueryStringValue(HKCU, 'Software\TOPST\TopstImager',
    'InstallDir', Result);

  if (Result = '') and
     FileExists(ExpandConstant('{localappdata}\Programs\TOPST Imager\{#AppExeName}')) then
    Result := ExpandConstant('{localappdata}\Programs\TOPST Imager');
end;

function FindInstalledApplicationWindow(const InstallDirectory: String): HWND;
var
  Major: Word;
  Minor: Word;
  Revision: Word;
  Build: Word;
  ApplicationPath: String;
  WindowTitle: String;
  InstalledVersion: String;
begin
  Result := 0;
  ApplicationPath := AddBackslash(InstallDirectory) + '{#AppExeName}';
  if RegQueryStringValue(HKCU, 'Software\TOPST\TopstImager',
       'Version', InstalledVersion) and (InstalledVersion <> '') then
    Result := FindWindowByWindowName('TOPST Imager v' + InstalledVersion);

  if (Result = 0) and
     GetVersionComponents(ApplicationPath, Major, Minor, Revision, Build) then
  begin
    WindowTitle := Format('TOPST Imager v%d.%d.%d', [Major, Minor, Revision]);
    Result := FindWindowByWindowName(WindowTitle);
  end;

  if Result = 0 then
    Result := FindWindowByWindowName('TOPST Imager v{#AppVersion}');
end;

function UseKoreanStartupMessages(): Boolean;
var
  RequestedLanguage: String;
begin
  RequestedLanguage := Lowercase(ExpandConstant('{param:LANG|}'));
  if RequestedLanguage = 'korean' then
  begin
    Result := True;
    exit;
  end;
  if RequestedLanguage = 'english' then
  begin
    Result := False;
    exit;
  end;
  Result := GetUILanguage = $0412;
end;

function RunningApplicationPromptText(): String;
begin
  if UseKoreanStartupMessages() then
    Result := 'TOPST Imager가 현재 실행 중입니다.' + #13#10 + #13#10 +
      '앱을 종료하고 설치를 계속하시겠습니까?'
  else
    Result := 'TOPST Imager is currently running.' + #13#10 + #13#10 +
      'Do you want to close it and continue with the installation?';
end;

function ApplicationCloseFailedText(): String;
begin
  if UseKoreanStartupMessages() then
    Result := '실행 중인 TOPST Imager를 종료하지 못했습니다. ' +
      '앱을 직접 종료한 후 다시 시도하세요.'
  else
    Result := 'The running TOPST Imager application could not be closed. ' +
      'Close it manually and try again.';
end;

function CloseInstalledApplication(const InstallDirectory: String): Boolean;
var
  ApplicationWindow: HWND;
  Attempt: Integer;
begin
  Result := True;
  ApplicationWindow := FindInstalledApplicationWindow(InstallDirectory);
  if ApplicationWindow = 0 then
    exit;

  if MsgBox(RunningApplicationPromptText(),
       mbConfirmation, MB_YESNO) <> IDYES then
  begin
    Result := False;
    exit;
  end;

  if not PostMessage(ApplicationWindow, WM_CLOSE, 0, 0) then
  begin
    MsgBox(ApplicationCloseFailedText(), mbError, MB_OK);
    Result := False;
    exit;
  end;

  for Attempt := 1 to 100 do
  begin
    Sleep(100);
    if FindInstalledApplicationWindow(InstallDirectory) = 0 then
      exit;
  end;

  MsgBox(ApplicationCloseFailedText(), mbError, MB_OK);
  Result := False;
end;

function InitializeSetup(): Boolean;
var
  InstallDirectory: String;
begin
  Result := True;
  InstallDirectory := ExistingInstallDirectory();
  if InstallDirectory = '' then
    exit;

  Result := CloseInstalledApplication(InstallDirectory);
end;

function RemoveExistingInstallation(const InstallDirectory: String): Boolean;
var
  Uninstaller: String;
  Parameters: String;
  ResultCode: Integer;
begin
  Result := False;
  Uninstaller := AddBackslash(InstallDirectory) + 'unins000.exe';
  Parameters := '/VERYSILENT /SUPPRESSMSGBOXES /NORESTART';

  if not FileExists(Uninstaller) then
  begin
    Uninstaller := AddBackslash(InstallDirectory) + 'Uninstall.exe';
    Parameters := '/S';
  end;

  if not FileExists(Uninstaller) then
  begin
    SuppressibleMsgBox(CustomMessage('UninstallerMissing'), mbError, MB_OK, IDOK);
    exit;
  end;

  if (not Exec(Uninstaller, Parameters, InstallDirectory, SW_SHOW,
      ewWaitUntilTerminated, ResultCode)) or (ResultCode <> 0) then
  begin
    SuppressibleMsgBox(CustomMessage('UninstallFailed'), mbError, MB_OK, IDOK);
    exit;
  end;

  Result := True;
end;

function NextButtonClick(CurPageID: Integer): Boolean;
var
  InstallDirectory: String;
begin
  Result := True;
  if (CurPageID <> wpWelcome) or ExistingInstallChecked then
    exit;

  InstallDirectory := ExistingInstallDirectory();
  if (InstallDirectory = '') or
     (not FileExists(AddBackslash(InstallDirectory) + '{#AppExeName}')) then
  begin
    ExistingInstallChecked := True;
    exit;
  end;

  if SuppressibleMsgBox(
       Format(CustomMessage('AlreadyInstalled'), ['{#AppVersion}']),
       mbConfirmation, MB_YESNO, IDNO) <> IDYES then
  begin
    Result := False;
    exit;
  end;

  Result := RemoveExistingInstallation(InstallDirectory);
  ExistingInstallChecked := Result;
end;
