# Windows x64, VS2022 C++, Windows SDK, CMake and Inno Setup 6.7.1+.
param(
    [switch]$NoInstaller,
    [switch]$RequireSigning,
    [string]$SignToolPath = '',
    [string]$SigningThumbprint = '',
    [string]$TimestampUrl = ''
)
$ErrorActionPreference = 'Stop'
Set-Location $PSScriptRoot
function Invoke-Checked([string]$Exe, [string[]]$Arguments) {
    & $Exe @Arguments
    if ($LASTEXITCODE -ne 0) { throw "$Exe failed with exit code $LASTEXITCODE" }
}
# Signed builds fail closed; never fall back to an unsigned installer.
if ($RequireSigning) {
    if ($NoInstaller) { throw '-RequireSigning cannot be combined with -NoInstaller.' }
    if (!$SignToolPath -or !(Test-Path -LiteralPath $SignToolPath -PathType Leaf)) { throw 'Specify the Windows SDK signtool.exe using -SignToolPath.' }
    $SignToolPath = (Resolve-Path -LiteralPath $SignToolPath).Path
    if ($SignToolPath -match '["$]') { throw 'Unsupported SignTool path characters.' }
    $SigningThumbprint = $SigningThumbprint.Replace(' ','').ToUpperInvariant()
    if ($SigningThumbprint -notmatch '^[A-F0-9]{40}$') { throw 'A certificate SHA-1 thumbprint is required.' }
    if ($TimestampUrl -notmatch '^https://[^\s"$]+$') { throw 'Specify the CA-approved HTTPS RFC 3161 timestamp URL.' }
    $certificate = Get-Item "Cert:\CurrentUser\My\$SigningThumbprint" -ErrorAction Stop
    if (!$certificate.HasPrivateKey) { throw 'Certificate has no accessible private key. Connect the supported hardware token or cloud CSP first.' }
}
function Confirm-Signed([string]$File) {
    Invoke-Checked $SignToolPath @('verify','/pa','/all','/tw',$File)
    $signature = Get-AuthenticodeSignature -LiteralPath $File
    if ($signature.Status -ne 'Valid' -or $signature.SignerCertificate.Thumbprint -ne $SigningThumbprint -or !$signature.TimeStamperCertificate) {
        throw "Trusted publisher or timestamp verification failed for $File."
    }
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
if (!(Test-Path -LiteralPath $iscc)) { throw 'Inno Setup 6.7.1+ not found; install it or use -NoInstaller.' }
New-Item -ItemType Directory -Force -Path 'dist' | Out-Null
if (Test-Path '.git') {
    Invoke-Checked 'git' @('archive','--format=zip','--output=dist/Vishwa-1.0.0-RC-Source.zip','HEAD')
} else {
    Compress-Archive -Path @('src','windows','tests','docs','installer','CMakeLists.txt','build-windows.ps1','README.md','LICENSE','LICENSE-NOTICE.md','scripts') -DestinationPath 'dist\Vishwa-1.0.0-RC-Source.zip' -Force
}
$setup = if ($RequireSigning) { 'dist\Vishwa-1.0.0-RC-Signed-Setup-x64.exe' } else { 'dist\Vishwa-1.0.0-RC-Setup-x64.exe' }
if (Test-Path -LiteralPath $setup) { Remove-Item -LiteralPath $setup -Force }
if ($RequireSigning) {
    foreach ($pe in @('build\Win32\Release\TaktakTIP.dll','build\x64\Release\TaktakTIP.dll','build\x64\Release\TaktakSettings.exe')) {
        Invoke-Checked $SignToolPath @('sign','/sha1',$SigningThumbprint,'/fd','SHA256','/tr',$TimestampUrl,'/td','SHA256',$pe)
        Confirm-Signed $pe
    }
    # Inno invokes the same signing tool for the generated uninstaller,
    # temporary self-copies and setup. $q and $f are Inno substitutions.
    $signCommand = '$q' + $SignToolPath + '$q sign /sha1 ' + $SigningThumbprint + ' /fd SHA256 /tr ' + $TimestampUrl + ' /td SHA256 $f'
    Invoke-Checked $iscc @('/DRequireSigning',("/Srelease=" + $signCommand),'installer\Taktak.iss')
    Confirm-Signed $setup
} else {
    Invoke-Checked $iscc @('installer\Taktak.iss')
}
if (!(Test-Path -LiteralPath $setup)) { throw 'Expected installer not generated.' }
$hashes = foreach ($file in @($setup, 'dist\Vishwa-1.0.0-RC-Source.zip')) {
    $hash = Get-FileHash -Algorithm SHA256 $file
    "$($hash.Hash.ToLower())  $([IO.Path]::GetFileName($file))"
}
$hashes | Set-Content -Encoding ascii 'dist\SHA256SUMS.txt'
if ($RequireSigning) { Write-Host "Signed candidate installer: $setup (Windows acceptance remains required)." } else { Write-Host "Unsigned development installer: $setup" }
