# Windows installer

## Build

Install Inno Setup 6:

```powershell
winget install --id JRSoftware.InnoSetup -e
```

Build the plugin DLL in Release mode, then run from the repository root:

```powershell
.\installer\windows\build-installer.ps1
```

Or provide the DLL explicitly:

```powershell
.\installer\windows\build-installer.ps1 `
  -DllPath 'C:\path\to\task_assistant_pi.dll'
```

The version is read from `CMakeLists.txt`; `-Version` can override it.

Output for version 1.0.3:

```text
installer\windows\output\TaskAssistantSetup-1.0.3-Windows-x64.exe
```

The installer copies the plugin to:

```text
%LOCALAPPDATA%\opencpn\plugins\task_assistant_pi.dll
```

It also removes the old per-user `demo_pi.dll`. It does not modify Program Files and does not require administrator privileges.
