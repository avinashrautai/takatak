param([switch]$AllowMachineChanges, [switch]$RequireSigning, [string]$ExpectedThumbprint = '')
$ErrorActionPreference = 'Stop'
Set-Location (Split-Path $PSScriptRoot -Parent)
if (!$AllowMachineChanges -or $env:CI -ne 'true') {
    throw 'Run this installation test only on a disposable CI machine with -AllowMachineChanges.'
}
$appKey = 'Software\Microsoft\Windows\CurrentVersion\Uninstall\{36C48572-8DA5-44D2-8AEF-AFA29A1C3E88}_is1'
if (Test-Path "HKLM:\$appKey") { throw 'An existing installation was found; refusing to replace it.' }
$testRoot = Join-Path $env:ProgramFiles 'Taktak-CI-Validation'
$setupFile = if ($RequireSigning) { 'dist\Vishwa-1.0.0-RC-Signed-Setup-x64.exe' } else { 'dist\Vishwa-1.0.0-RC-Setup-x64.exe' }
$setup = (Resolve-Path $setupFile).Path
function Check-Signature([string]$File) {
    $sig = Get-AuthenticodeSignature -LiteralPath $File
    if ($sig.Status -ne 'Valid' -or !$sig.TimeStamperCertificate -or $sig.SignerCertificate.Thumbprint -ne $ExpectedThumbprint) {
        throw "Invalid or unexpected Authenticode signature: $File"
    }
}
if ($RequireSigning) {
    $ExpectedThumbprint = $ExpectedThumbprint.Replace(' ','').ToUpperInvariant()
    if ($ExpectedThumbprint -notmatch '^[A-F0-9]{40}$') { throw 'Expected signer certificate thumbprint required.' }
    Check-Signature $setup
}
$uninstall = Join-Path $testRoot 'unins000.exe'
$clsid = '{8A7D47A5-E313-45D4-A3C8-6F1A59B6C720}'
Write-Host "CI desktop session: $((Get-Process -Id $PID).SessionId)"
# Match the documented end-user precondition: Marathi is present in Language settings.
$languages = Get-WinUserLanguageList
if (!($languages | Where-Object LanguageTag -eq 'mr-IN')) {
    $languages.Add('mr-IN')
    Set-WinUserLanguageList $languages -Force
}
function Run-Checked([string]$file, [string[]]$arguments, [int[]]$RetryExitCodes = @()) {
    $watch = [Diagnostics.Stopwatch]::StartNew()
    while ($true) {
        $info = New-Object System.Diagnostics.ProcessStartInfo
        $info.FileName = $file
        $info.Arguments = $arguments -join ' '
        $info.UseShellExecute = $false
        $process = New-Object System.Diagnostics.Process
        $process.StartInfo = $info
        try {
            if (!$process.Start()) { throw "Could not start $file" }
            if (!$process.WaitForExit(90000)) {
                $process.Kill()
                throw "Process timed out: $file"
            }
            $exitCode = $process.ExitCode
        } finally { $process.Dispose() }
        if ($exitCode -eq 0) { return }
        # Fresh processes avoid keeping a stale TSF catalog snapshot. This is
        # bounded verification, not an assumption that registration succeeded.
        if (($RetryExitCodes -contains $exitCode) -and $watch.Elapsed.TotalSeconds -lt 15) {
            Start-Sleep -Milliseconds 500
            continue
        }
        throw "$file returned $exitCode"
    }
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
        if ($RequireSigning) {
            foreach ($pe in @('x86\TaktakTIP.dll','x64\TaktakTIP.dll','TaktakSettings.exe','unins000.exe')) {
                Check-Signature (Join-Path $testRoot $pe)
            }
        }
        $metadata = Get-ItemProperty "HKLM:\$appKey"
        if ($metadata.DisplayName -ne 'Vishwa Marathi Typing Tool' -or $metadata.DisplayVersion -ne '1.0.0 RC') {
            throw 'Incorrect installer product name or candidate version.'
        }
        foreach ($archDir in @('x86','x64')) {
            $ver = (Get-Item (Join-Path $testRoot "$archDir\TaktakTIP.dll")).VersionInfo
            if ($ver.ProductName -ne 'Vishwa Marathi Typing Tool' -or $ver.FileVersion -ne '1.0.0.0') {
                throw "Incorrect DLL product metadata for $archDir"
            }
        }
        Write-Host "Installed attempt $attempt; verifying current-user profile and both application architectures."
        $settings = Join-Path $testRoot 'TaktakSettings.exe'
        Run-Checked $settings @('/enable-profile')
        Run-Checked $settings @('/check-profile')
        $failures = @()
        foreach ($arch in @('x64','Win32')) {
            foreach ($test in @('taktak_registration_tests','taktak_tsf_tests')) {
                try {
                    Write-Host "Running $arch $test"
                    $parameters = if ($test -eq 'taktak_registration_tests') { @('installed') } else { @() }
                    if ($test -eq 'taktak_registration_tests') { Run-Checked "$PWD\build\$arch\Release\$test.exe" $parameters @(5) }
                    else { Run-Checked "$PWD\build\$arch\Release\$test.exe" $parameters }
                } catch { Write-Warning $_; $failures += $_.ToString() }
            }
        }
        if ($failures.Count) { throw ($failures -join "`n") }
        foreach ($file in @('docs\Keyboard-Layout.html','docs\KEYMAP.md','docs\LGPL-2.1.txt','docs\LICENSE','docs\LICENSE-NOTICE.md','docs\PRIVACY.md','docs\CODE-SIGNING-POLICY.md','source\Vishwa-1.0.0-RC-Source.zip')) {
            if (!(Test-Path (Join-Path $testRoot $file))) { throw "Installed file missing: $file" }
        }
        $installedGuide = Join-Path $testRoot 'docs\Keyboard-Layout.html'
        if ((Get-FileHash $installedGuide).Hash -ne (Get-FileHash 'docs\Keyboard-Layout.html').Hash) {
            throw 'Installed guide differs from the reviewed source.'
        }
        $guide = Get-Content -LiteralPath $installedGuide -Raw -Encoding UTF8
        if (([regex]::Matches($guide, 'class="keycap"')).Count -ne 47) { throw 'Keyboard guide must contain all 47 physical keys.' }
        foreach ($required in @('Noto+Sans+Devanagari','Noto+Serif+Devanagari','font-list/nirmala-ui','yMMw','jkmwr','dSj~;k','Win + Space')) {
            if (!$guide.Contains($required)) { throw "Missing guide entry: $required" }
        }
    }
} finally {
    if (Test-Path $uninstall) {
        Run-Checked $uninstall @('/VERYSILENT','/SUPPRESSMSGBOXES','/NORESTART',"/LOG=`"$PWD\dist\uninstall.log`"")
    }
}
Check-ComRegistry $false
foreach ($arch in @('x64','Win32')) {
    Run-Checked "$PWD\build\$arch\Release\taktak_registration_tests.exe" @('absent') @(6)
}
$cleanupDeadline = [Diagnostics.Stopwatch]::StartNew()
while ((Test-Path $testRoot) -and $cleanupDeadline.Elapsed.TotalSeconds -lt 10) {
    Start-Sleep -Milliseconds 250
}
if (Test-Path $testRoot) {
    Get-ChildItem $testRoot -Recurse | Select-Object -ExpandProperty FullName | Write-Host
    Get-Content 'dist\uninstall.log' -Tail 40 | Write-Host
    throw 'Installation files survived uninstall.'
}
if (Test-Path "HKLM:\$appKey") { throw 'Uninstall entry survived uninstall.' }
Write-Host 'Install, reinstall, per-user enablement, x86/x64 COM activation and clean uninstall passed.'
