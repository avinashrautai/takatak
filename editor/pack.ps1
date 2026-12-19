param(
    [string] $Identity = 'Vishwa.MarathiEditor.Test',
    [string] $Publisher = 'CN=VishwaEditorTest',
    [string] $PublisherDisplayName = 'Avinash Raut'
)
$ErrorActionPreference = 'Stop'
$root = Split-Path $PSScriptRoot
$output = Join-Path $root 'editor-dist'
$stage = Join-Path $output 'package'
New-Item -ItemType Directory -Force (Join-Path $stage 'Assets') | Out-Null
Push-Location $stage
try {
    & cl.exe /nologo /std:c++17 /EHsc /W4 /O2 /utf-8 /MT /DUNICODE /D_UNICODE "/I$root\src" "$PSScriptRoot\main.cpp" "$root\src\engine.cpp" /link /SUBSYSTEM:WINDOWS /OUT:VishwaEditor.exe user32.lib gdi32.lib comctl32.lib shell32.lib
    if ($LASTEXITCODE) { throw 'Native editor compilation failed.' }
    Remove-Item main.obj,engine.obj
    Copy-Item "$root\docs\Keyboard-Layout.html","$root\LICENSE","$root\LICENSE-NOTICE.md","$root\docs\THIRD-PARTY.md","$root\docs\LGPL-2.1.txt" .
    Compress-Archive -Path "$root\src","$root\editor","$root\LICENSE","$root\LICENSE-NOTICE.md","$root\docs\LGPL-2.1.txt","$root\docs\THIRD-PARTY.md" -DestinationPath Source.zip -Force
    Add-Type -AssemblyName System.Drawing
    $icon = [Drawing.Icon]::new("$root\windows\taktak.ico", 256, 256)
    $source = $icon.ToBitmap()
    try {
        foreach ($asset in @{ Logo = 50; Small = 44; Large = 150 }.GetEnumerator()) {
            $bitmap = [Drawing.Bitmap]::new($asset.Value, $asset.Value)
            $graphics = [Drawing.Graphics]::FromImage($bitmap)
            try {
                $graphics.Clear([Drawing.Color]::Transparent)
                $graphics.InterpolationMode = [Drawing.Drawing2D.InterpolationMode]::HighQualityBicubic
                $graphics.DrawImage($source, 0, 0, $asset.Value, $asset.Value)
                $bitmap.Save((Join-Path $stage "Assets\$($asset.Key).png"), [Drawing.Imaging.ImageFormat]::Png)
            } finally { $graphics.Dispose(); $bitmap.Dispose() }
        }
    } finally { $source.Dispose(); $icon.Dispose() }
    [xml] $manifest = Get-Content -Raw "$PSScriptRoot\AppxManifest.xml"
    $manifest.Package.Identity.Name = $Identity
    $manifest.Package.Identity.Publisher = $Publisher
    $manifest.Package.Properties.PublisherDisplayName = $PublisherDisplayName
    $manifest.Save((Join-Path $stage 'AppxManifest.xml'))
    $kits = Join-Path ${env:ProgramFiles(x86)} 'Windows Kits\10\bin'
    $makeappx = Get-ChildItem "$kits\*\x64\makeappx.exe" | Sort-Object FullName -Descending | Select-Object -First 1
    if (!$makeappx) { throw 'Windows SDK MakeAppx is required.' }
    & $makeappx.FullName pack /d $stage /p (Join-Path $output 'Vishwa-Marathi-Editor-x64.msix') /o
    if ($LASTEXITCODE) { throw 'MakeAppx failed.' }
    Compress-Archive -Path VishwaEditor.exe,Keyboard-Layout.html,LICENSE,LICENSE-NOTICE.md,THIRD-PARTY.md,LGPL-2.1.txt,Source.zip -DestinationPath (Join-Path $output 'Vishwa-Marathi-Editor-Portable-x64.zip') -Force
} finally { Pop-Location }
