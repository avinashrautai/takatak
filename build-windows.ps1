# Windows x64, VS2022 C++, Windows SDK, CMake and Inno Setup 6.3+.
param([switch]$NoInstaller)
$ErrorActionPreference = 'Stop'
Set-Location $PSScriptRoot
function Invoke-Checked([string]$Exe, [string[]]$Arguments) {
    & $Exe @Arguments
    if ($LASTEXITCODE -ne 0) { throw "$Exe failed with exit code $LASTEXITCODE" }
}
foreach ($arch in @('x64','Win32')) {
    $folder = "build\$arch"
    Invoke-Checked 'cmake' @('-S','.','-B',$folder,'-G','Visual Studio 17 2022','-A',$arch)
    Invoke-Checked 'cmake' @('--build',$folder,'--config','Release','--parallel')
    Invoke-Checked 'ctest' @('--test-dir',$folder,'-C','Release','--output-on-failure','-V')
}
if ($NoInstaller) { Write-Host 'Both DLLs built and Windows tests completed. Packaging skipped.'; exit 0 }
$command = Get-Command ISCC.exe -ErrorAction SilentlyContinue
$iscc = if ($command) { $command.Source } else { Join-Path ${env:ProgramFiles(x86)} 'Inno Setup 6\ISCC.exe' }
if (!(Test-Path -LiteralPath $iscc)) { throw 'Inno Setup 6.3+ not found; install it or use -NoInstaller.' }
Invoke-Checked $iscc @('installer\Taktak.iss')
$setup = 'dist\Taktak-0.2.0-Development-Setup-x64.exe'
if (!(Test-Path -LiteralPath $setup)) { throw 'Expected installer not generated.' }
$hash = Get-FileHash -Algorithm SHA256 $setup
"$($hash.Hash.ToLower())  $([IO.Path]::GetFileName($setup))" | Set-Content -Encoding ascii 'dist\SHA256SUMS.txt'
Write-Host "Unsigned development installer: $setup"
