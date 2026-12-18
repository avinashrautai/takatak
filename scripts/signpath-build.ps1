# SignPath preparation/package stages. No certificates or credentials in source.
param(
    [ValidateSet('Prepare','Package','Verify')][string]$Stage = 'Prepare',
    [string]$ExpectedThumbprint = ''
)
$ErrorActionPreference = 'Stop'
Set-Location (Split-Path $PSScriptRoot -Parent)
$compiler = Join-Path ${env:ProgramFiles(x86)} 'Inno Setup 6\ISCC.exe'
if (!(Test-Path -LiteralPath $compiler)) { throw 'Inno Setup 6 is required.' }
$uninstallDir = Join-Path $PWD 'dist\signpath-uninstaller'
$payload = [ordered]@{
    'tip-x86.dll' = 'build\Win32\Release\TaktakTIP.dll'
    'tip-x64.dll' = 'build\x64\Release\TaktakTIP.dll'
    'settings.exe' = 'build\x64\Release\TaktakSettings.exe'
}
function Invoke-Checked([string]$Exe,[string[]]$ArgumentList) {
    & $Exe @ArgumentList
    if ($LASTEXITCODE -ne 0) { throw "$Exe failed: $LASTEXITCODE" }
}
function Verify-Signature([string]$File) {
    $signature = Get-AuthenticodeSignature -LiteralPath $File
    if ($signature.Status -ne 'Valid' -or !$signature.TimeStamperCertificate -or $signature.SignerCertificate.Thumbprint -ne $ExpectedThumbprint) {
        throw "Expected trusted, timestamped SignPath signature missing: $File"
    }
}
function Find-Uninstaller {
    $items = @(Get-ChildItem -LiteralPath $uninstallDir -File | Where-Object Name -Like 'uninst-*')
    if ($items.Count -ne 1) { throw "Expected exactly one Inno uninstaller seed, found $($items.Count)." }
    return $items[0]
}
if ($Stage -ne 'Prepare') {
    $ExpectedThumbprint = $ExpectedThumbprint.Replace(' ','').ToUpperInvariant()
    if ($ExpectedThumbprint -notmatch '^[A-F0-9]{40}$') { throw 'Configure the approved SignPath certificate thumbprint.' }
}
switch ($Stage) {
    'Prepare' {
        Invoke-Checked 'powershell.exe' @('-NoProfile','-ExecutionPolicy','Bypass','-File','build-windows.ps1','-NoInstaller')
        New-Item -ItemType Directory -Force -Path 'dist' | Out-Null
        Invoke-Checked 'git' @('archive','--format=zip','--output=dist/Vishwa-1.0.0-RC-Source.zip','HEAD')
        if (Test-Path -LiteralPath $uninstallDir) { throw 'Use a fresh runner for uninstaller preparation.' }
        New-Item -ItemType Directory -Path $uninstallDir | Out-Null
        # First pass writes Inno's exact uninstaller seed and intentionally fails
        # because the required signed copy is not yet available.
        $oldPreference = $ErrorActionPreference
        $ErrorActionPreference = 'Continue'
        $output = & $compiler /DSignPathPackage 'installer\Taktak.iss' 2>&1
        $code = $LASTEXITCODE
        $ErrorActionPreference = $oldPreference
        $output | Write-Host
        if ($code -eq 0) { throw 'Unexpected successful compilation without signed uninstaller.' }
        $uninstaller = Find-Uninstaller
        $stageDir = 'dist\signpath-payload'
        New-Item -ItemType Directory -Path $stageDir | Out-Null
        foreach ($name in $payload.Keys) { Copy-Item -LiteralPath $payload[$name] -Destination (Join-Path $stageDir $name) }
        Copy-Item -LiteralPath $uninstaller.FullName -Destination (Join-Path $stageDir 'uninstaller.exe')
        foreach ($file in Get-ChildItem -LiteralPath $stageDir -File) {
            $ver = $file.VersionInfo
            if ($ver.ProductName.Trim() -ne 'Vishwa Marathi Typing Tool' -or $ver.ProductVersion.Trim() -ne '1.0.0.0') { throw "Product metadata mismatch: $($file.Name): $($ver.ProductName) $($ver.ProductVersion)" }
            Write-Host "$($file.Name) $($ver.ProductName) $($ver.ProductVersion)"
        }
        Write-Host 'Prepared four unsigned PE inputs for the first approved SignPath request.'
        $global:LASTEXITCODE = 0
    }
    'Package' {
        $signed = 'dist\signpath-payload-signed'
        foreach ($name in $payload.Keys) {
            $file = Join-Path $signed $name
            Verify-Signature $file
            Copy-Item -LiteralPath $file -Destination $payload[$name] -Force
        }
        $signedUninstaller = Join-Path $signed 'uninstaller.exe'
        Verify-Signature $signedUninstaller
        $uninstaller = Find-Uninstaller
        Copy-Item -LiteralPath $signedUninstaller -Destination $uninstaller.FullName -Force
        Invoke-Checked $compiler @('/DSignPathPackage','installer\Taktak.iss')
        $setup = 'dist\Vishwa-1.0.0-RC-Setup-ToSign-x64.exe'
        if (!(Test-Path -LiteralPath $setup)) { throw 'Expected installer missing.' }
        Write-Host 'Prepared installer containing signed children; outer installer still needs signing.'
    }
    'Verify' {
        $signedSetup = 'dist\signpath-setup-signed\Vishwa-1.0.0-RC-Setup-ToSign-x64.exe'
        Verify-Signature $signedSetup
        $destination = 'dist\Vishwa-1.0.0-RC-Signed-Setup-x64.exe'
        Copy-Item -LiteralPath $signedSetup -Destination $destination -Force
        Invoke-Checked 'powershell.exe' @('-NoProfile','-ExecutionPolicy','Bypass','-File','tests\test-installer.ps1','-AllowMachineChanges','-RequireSigning','-ExpectedThumbprint',$ExpectedThumbprint)
        $hashes = foreach ($p in @($destination,'dist\Vishwa-1.0.0-RC-Source.zip')) {
            $hash = Get-FileHash -Algorithm SHA256 $p
            "$($hash.Hash.ToLower())  $([IO.Path]::GetFileName($p))"
        }
        $hashes | Set-Content -Encoding ascii 'dist\SHA256SUMS-SIGNED.txt'
    }
}
