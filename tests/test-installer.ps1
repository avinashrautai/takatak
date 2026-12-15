param([switch]$AllowMachineChanges)
$ErrorActionPreference = 'Stop'
Set-Location (Split-Path $PSScriptRoot -Parent)
if (!$AllowMachineChanges -or $env:CI -ne 'true') {
    throw 'Run this installation test only on a disposable CI machine with -AllowMachineChanges.'
}
$appKey = 'Software\Microsoft\Windows\CurrentVersion\Uninstall\{36C48572-8DA5-44D2-8AEF-AFA29A1C3E88}_is1'
if (Test-Path "HKLM:\$appKey") { throw 'An existing installation was found; refusing to replace it.' }
$testRoot = Join-Path $env:RUNNER_TEMP 'Taktak-install-smoke'
$setup = (Resolve-Path 'dist\Taktak-0.2.1-Test-Setup-x64.exe').Path
$uninstall = Join-Path $testRoot 'unins000.exe'
$clsid = '{8A7D47A5-E313-45D4-A3C8-6F1A59B6C720}'
function Run-Checked([string]$file, [string[]]$arguments) {
    $parameters = @{ FilePath=$file; PassThru=$true; NoNewWindow=$true }
    if ($arguments.Count) { $parameters.ArgumentList=$arguments }
    # -Wait keeps the native process handle alive. Polling a detached process
    # can yield a null ExitCode in Windows PowerShell even after it exits.
    $process = Start-Process @parameters -Wait
    if ($null -eq $process.ExitCode -or $process.ExitCode -ne 0) { throw "$file returned $($process.ExitCode)" }
}
function Check-ComRegistry([bool]$installed) {
    foreach ($pair in @(@('Registry64','x64'), @('Registry32','x86'))) {
        $view = [System.Enum]::Parse([Microsoft.Win32.RegistryView], $pair[0])
        $root = [Microsoft.Win32.RegistryKey]::OpenBaseKey([Microsoft.Win32.RegistryHive]::LocalMachine, $view)
        try {
            $key = $root.OpenSubKey("SOFTWARE\Classes\CLSID\$clsid\InprocServer32")
            if ($installed) {
                if (!$key) { throw "COM entry missing for $($pair[0])" }
                try {
                    $expected = Join-Path $testRoot "$($pair[1])\TaktakTIP.dll"
                    if ($key.GetValue('') -ne $expected -or $key.GetValue('ThreadingModel') -ne 'Apartment') {
                        throw "Incorrect COM entry for $($pair[0])"
                    }
                } finally { $key.Dispose() }
            } elseif ($key) { $key.Dispose(); throw "COM entry survived uninstall for $($pair[0])" }
        } finally { $root.Dispose() }
    }
}
try {
    foreach ($attempt in 1..2) {
        Run-Checked $setup @('/VERYSILENT','/SUPPRESSMSGBOXES','/NORESTART','/SP-',"/DIR=`"$testRoot`"", "/LOG=`"$PWD\dist\install-$attempt.log`"")
        Check-ComRegistry $true
        $settings = Join-Path $testRoot 'TaktakSettings.exe'
        Run-Checked $settings @('/enable-profile')
        Run-Checked $settings @('/check-profile')
        foreach ($arch in @('x64','Win32')) {
            Run-Checked "$PWD\build\$arch\Release\taktak_registration_tests.exe" @('installed')
            Run-Checked "$PWD\build\$arch\Release\taktak_tsf_tests.exe" @()
        }
        foreach ($file in @('docs\Keyboard-Layout.html','docs\LGPL-2.1.txt','source\Taktak-0.2.1-Source.zip')) {
            if (!(Test-Path (Join-Path $testRoot $file))) { throw "Installed file missing: $file" }
        }
    }
} finally {
    if (Test-Path $uninstall) {
        Run-Checked $uninstall @('/VERYSILENT','/SUPPRESSMSGBOXES','/NORESTART',"/LOG=`"$PWD\dist\uninstall.log`"")
    }
}
Check-ComRegistry $false
foreach ($arch in @('x64','Win32')) {
    Run-Checked "$PWD\build\$arch\Release\taktak_registration_tests.exe" @('absent')
}
if (Test-Path $testRoot) { throw 'Installation files survived uninstall.' }
if (Test-Path "HKLM:\$appKey") { throw 'Uninstall entry survived uninstall.' }
Write-Host 'Install, reinstall, per-user enablement, x86/x64 COM activation and clean uninstall passed.'
