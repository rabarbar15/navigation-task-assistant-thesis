[CmdletBinding()]
param(
    [string]$DllPath,
    [ValidatePattern('^\d+\.\d+\.\d+([.-][0-9A-Za-z.-]+)?$')]
    [string]$Version
)

$ErrorActionPreference = 'Stop'
Set-StrictMode -Version Latest

$ScriptDir = Split-Path -Parent $MyInvocation.MyCommand.Path
$RepoRoot = (Resolve-Path (Join-Path $ScriptDir '..\..')).Path
$IssPath = Join-Path $ScriptDir 'task-assistant.iss'

# Use the same version as the plugin unless an explicit override is supplied.
if (-not $Version) {
    $cmakeText = Get-Content -LiteralPath (Join-Path $RepoRoot 'CMakeLists.txt') -Raw
    $parts = foreach ($component in @('MAJOR', 'MINOR', 'PATCH')) {
        $match = [regex]::Match($cmakeText, ('set\(VERSION_' + $component + '\s+"(\d+)"\)'))
        if (-not $match.Success) {
            throw "Could not read VERSION_$component from CMakeLists.txt."
        }
        $match.Groups[1].Value
    }
    $Version = $parts -join '.'
}


Write-Host "Installer DllPath parameter: '$DllPath'"

function Find-Iscc {
    $candidates = @(
        @(
            (Join-Path ${env:ProgramFiles(x86)} 'Inno Setup 6\ISCC.exe'),
            (Join-Path $env:ProgramFiles 'Inno Setup 6\ISCC.exe'),
            (Join-Path $env:LOCALAPPDATA 'Programs\Inno Setup 6\ISCC.exe')
        ) | Where-Object {
            $_ -and (Test-Path -LiteralPath $_)
        }
    )

    if ($candidates.Count -eq 0) {
        throw "Inno Setup 6 was not found. Install it with: winget install --id JRSoftware.InnoSetup -e"
    }

    return $candidates[0]
}

function Find-PluginDll {
    param([string]$ExplicitPath)

    if ($ExplicitPath) {
        return Get-Item -LiteralPath (Resolve-Path -LiteralPath $ExplicitPath).Path
    }

    $matches = @(
        Get-ChildItem `
            -Path $RepoRoot `
            -Filter 'task_assistant_pi.dll' `
            -File `
            -Recurse `
            -ErrorAction SilentlyContinue |
        Where-Object {
            $_.FullName -notmatch '\\installer\\windows\\output\\'
        } |
        Sort-Object LastWriteTime -Descending
    )

    if (-not $matches) {
        throw "task_assistant_pi.dll was not found. Build Release first or pass -DllPath."
    }

    if ($matches.Count -gt 1) {
        Write-Host 'Found multiple DLL files. Using the newest one:' -ForegroundColor Yellow
        $matches |
            Select-Object LastWriteTime, FullName |
            Format-Table -AutoSize |
            Out-Host
    }

    return $matches[0]
}

$iscc = Find-Iscc
$dll = Find-PluginDll -ExplicitPath $DllPath

if ($dll.Name -ne 'task_assistant_pi.dll') {
    throw "Unexpected DLL name: $($dll.Name)"
}

Write-Host "Building installer for version $Version"
Write-Host "DLL: $($dll.FullName)"

Push-Location $ScriptDir
try {
    & $iscc "/DMyAppVersion=$Version" "/DSourceDll=$($dll.FullName)" $IssPath
    if ($LASTEXITCODE -ne 0) {
        throw "ISCC failed with exit code $LASTEXITCODE."
    }
}
finally {
    Pop-Location
}

$output = Join-Path $ScriptDir "output\TaskAssistantSetup-$Version-Windows-x64.exe"
if (-not (Test-Path -LiteralPath $output)) {
    throw "Expected installer was not created: $output"
}

Write-Host "Installer created: $output" -ForegroundColor Green
