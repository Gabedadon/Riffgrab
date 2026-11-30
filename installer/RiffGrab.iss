; RiffGrab installer. Compile with Inno Setup 6.3 or newer (https://jrsoftware.org/isdl.php).
; The plugin must be built first, see build-installer.bat.

#define AppName    "RiffGrab"
#define AppVersion "1.0.0"
#define BuildDir   "..\build\RiffGrab_artefacts\Release"

[Setup]
AppId={{B7E2D4A1-3C5F-4E8B-9D12-6A0F7C1E5B93}
AppName={#AppName}
AppVersion={#AppVersion}
AppPublisher={#AppName}
WizardStyle=modern
PrivilegesRequired=admin
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
; The folder you pick on the "Select Destination" page is the VST3 folder.
DefaultDirName={commoncf64}\VST3
AppendDefaultDirName=no
DirExistsWarning=no
UsePreviousAppDir=yes
DisableProgramGroupPage=yes
UninstallFilesDir={autopf}\{#AppName}
OutputDir=Output
OutputBaseFilename=RiffGrab-Setup
Compression=lzma2
SolidCompression=yes

[Messages]
WizardSelectDir=Select VST3 folder
SelectDirDesc=Where should the VST3 plug-in be installed?
SelectDirLabel3=Setup will install the VST3 plug-in into the folder below. FL Studio looks in C:\Program Files\Common Files\VST3 by default, so keep it unless you scan a different folder.
FinishedLabel=RiffGrab is installed.%n%nIn FL Studio, open Options > Manage plugins > Find installed plugins. Then load RiffGrab on a mixer insert.

[Types]
Name: "full";   Description: "Full installation"
Name: "custom"; Description: "Custom installation"; Flags: iscustom

[Components]
Name: "vst3";       Description: "Install VST3 plug-in";                                          Types: full custom
Name: "tools";      Description: "Download yt-dlp and ffmpeg (needed for converting)";            Types: full custom
Name: "standalone"; Description: "Install standalone app (optional, for testing outside FL Studio)"; Types: full

[Dirs]
; Users need write access here so the plugin's "Update yt-dlp" button works.
Name: "{commonappdata}\{#AppName}\tools"; Components: tools; Permissions: users-modify

[Files]
Source: "{#BuildDir}\VST3\RiffGrab.vst3\*"; DestDir: "{app}\RiffGrab.vst3"; Components: vst3; Flags: ignoreversion recursesubdirs createallsubdirs
Source: "{#BuildDir}\Standalone\RiffGrab.exe"; DestDir: "{autopf}\{#AppName}"; Components: standalone; Flags: ignoreversion

; Downloaded during setup (see [Code])
Source: "{tmp}\yt-dlp.exe"; DestDir: "{commonappdata}\{#AppName}\tools"; Components: tools; Flags: external ignoreversion; Check: YtDlpDownloaded

; Helper script that unpacks ffmpeg
Source: "install-ffmpeg.ps1"; Flags: dontcopy

[Icons]
Name: "{autoprograms}\{#AppName}"; Filename: "{autopf}\{#AppName}\RiffGrab.exe"; Components: standalone

[UninstallDelete]
Type: filesandordirs; Name: "{commonappdata}\{#AppName}"

[Code]
var
  DownloadPage: TDownloadWizardPage;
  YtDlpOk: Boolean;
  FfmpegZipOk: Boolean;

function YtDlpDownloaded: Boolean;
begin
  Result := YtDlpOk;
end;

function OnDownloadProgress(const Url, FileName: String; const Progress, ProgressMax: Int64): Boolean;
begin
  Result := True;
end;

procedure InitializeWizard;
begin
  DownloadPage := CreateDownloadPage('Downloading yt-dlp and ffmpeg',
    'These free tools do the downloading and converting inside RiffGrab.', @OnDownloadProgress);
end;

function TryDownload(const Url, FileName: String): Boolean;
begin
  DownloadPage.Clear;
  DownloadPage.Add(Url, FileName, '');
  DownloadPage.Show;
  try
    try
      DownloadPage.Download;
      Result := True;
    except
      if DownloadPage.AbortedByUser then
        Log('Download cancelled by user: ' + FileName)
      else
        Log('Download failed: ' + FileName + ' - ' + GetExceptionMessage);
      Result := False;
    end;
  finally
    DownloadPage.Hide;
  end;
end;

function NextButtonClick(CurPageID: Integer): Boolean;
var
  Missing: String;
begin
  Result := True;

  if (CurPageID = wpReady) and WizardIsComponentSelected('tools') then
  begin
    YtDlpOk := TryDownload('https://github.com/yt-dlp/yt-dlp/releases/latest/download/yt-dlp.exe', 'yt-dlp.exe');
    FfmpegZipOk := TryDownload('https://www.gyan.dev/ffmpeg/builds/ffmpeg-release-essentials.zip', 'ffmpeg.zip');

    if not (YtDlpOk and FfmpegZipOk) then
    begin
      Missing := '';
      if not YtDlpOk then Missing := Missing + #13#10 + '  - yt-dlp.exe';
      if not FfmpegZipOk then Missing := Missing + #13#10 + '  - ffmpeg.exe';

      Result := MsgBox('Setup couldn''t download:' + Missing + #13#10#13#10 +
        'Check your internet connection. You can also continue now and copy the files into' + #13#10 +
        ExpandConstant('{commonappdata}\{#AppName}\tools') + #13#10 + 'later.' + #13#10#13#10 +
        'Continue installing without them?', mbConfirmation, MB_YESNO) = IDYES;
    end;
  end;
end;

procedure CurStepChanged(CurStep: TSetupStep);
var
  Ps1, Args: String;
  ResultCode: Integer;
begin
  if (CurStep = ssPostInstall) and FfmpegZipOk and WizardIsComponentSelected('tools') then
  begin
    WizardForm.StatusLabel.Caption := 'Unpacking ffmpeg...';
    ExtractTemporaryFile('install-ffmpeg.ps1');
    Ps1 := ExpandConstant('{tmp}\install-ffmpeg.ps1');
    Args := '-NoProfile -ExecutionPolicy Bypass -File "' + Ps1 + '"' +
            ' -ZipPath "' + ExpandConstant('{tmp}\ffmpeg.zip') + '"' +
            ' -Dest "' + ExpandConstant('{commonappdata}\{#AppName}\tools') + '"';

    if not Exec('powershell.exe', Args, '', SW_HIDE, ewWaitUntilTerminated, ResultCode) or (ResultCode <> 0) then
      MsgBox('Setup couldn''t unpack ffmpeg. Copy ffmpeg.exe into' + #13#10 +
             ExpandConstant('{commonappdata}\{#AppName}\tools') + #13#10 + 'yourself.', mbError, MB_OK);
  end;
end;
