#ifndef MyAppVersion
  #error MyAppVersion is required. Use build-installer.ps1.
#endif

#ifndef SourceDll
  #error SourceDll is required. Use /DSourceDll="C:\path\to\task_assistant_pi.dll"
#endif

#define PluginDir "{localappdata}\opencpn\plugins"
#define ProductName "Navigation Task Assistant"

[Setup]
AppId={{3F00C0E4-4937-4F56-AF67-CF9C39F684C1}
AppName={#ProductName}
AppVersion={#MyAppVersion}
AppVerName={#ProductName} {#MyAppVersion}
DefaultDirName={localappdata}\Programs\Navigation Task Assistant
DisableDirPage=yes
DisableProgramGroupPage=yes
PrivilegesRequired=lowest
ArchitecturesAllowed=x64compatible
OutputDir=output
OutputBaseFilename=TaskAssistantSetup-{#MyAppVersion}-Windows-x64
Compression=lzma2
SolidCompression=yes
WizardStyle=modern
Uninstallable=yes
CloseApplications=yes
RestartApplications=no
InfoBeforeFile=before-install.txt
InfoAfterFile=after-install.txt
SetupLogging=yes

[InstallDelete]
Type: files; Name: "{#PluginDir}\demo_pi.dll"

[Files]
Source: "{#SourceDll}"; DestDir: "{#PluginDir}"; DestName: "task_assistant_pi.dll"; Flags: ignoreversion restartreplace uninsrestartdelete

[UninstallDelete]
Type: dirifempty; Name: "{#PluginDir}"

[Run]
; Remove Windows download blocking from the installed plugin DLL.
Filename: "{sys}\WindowsPowerShell\v1.0\powershell.exe"; Parameters: "-NoProfile -NonInteractive -ExecutionPolicy Bypass -Command ""Unblock-File -LiteralPath '{#PluginDir}\task_assistant_pi.dll' -ErrorAction SilentlyContinue"""; Flags: runhidden waituntilterminated

[Code]
procedure CurStepChanged(CurStep: TSetupStep);
var
  OpenCpnIni: String;
begin
  if CurStep = ssPostInstall then
  begin
    OpenCpnIni := ExpandConstant(
      '{commonappdata}\opencpn\opencpn.ini'
    );

    if not FileExists(OpenCpnIni) then
    begin
      Log(
        'OpenCPN config not found; skipping automatic plugin enable: ' +
        OpenCpnIni
      );
      Exit;
    end;

    if SetIniString(
      'PlugIns/task_assistant_pi.dll',
      'bEnabled',
      '1',
      OpenCpnIni
    ) then
      Log('Navigation Task Assistant enabled in OpenCPN configuration.')
    else
      Log(
        'WARNING: Could not enable Navigation Task Assistant in OpenCPN configuration.'
      );
  end;
end;
