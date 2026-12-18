# Run from any directory after Build.bat and one launch, which warms the shader cache.
[CmdletBinding()]
param(
    [string]$WickedHome = $env:WICKED_HOME,
    [string]$OutputDirectory,
    [switch]$ChecksumsOnly
)
$ErrorActionPreference = 'Stop'
if (-not $WickedHome) { $WickedHome = Join-Path $env:USERPROFILE 'tools\WickedEngine' }
$root = (Get-Item -LiteralPath (Join-Path $PSScriptRoot '..')).FullName
$destination = if ($OutputDirectory) { [IO.Path]::GetFullPath($OutputDirectory) }
               else { & (Join-Path $PSScriptRoot 'release-dir.ps1') }
[void][System.IO.Directory]::CreateDirectory($destination)
$zipPath = Join-Path $destination 'AshenVow-Descent-Windows-x64.zip'

function Write-ReleaseChecksums {
    if (-not (Test-Path -LiteralPath $zipPath -PathType Leaf)) {
        throw "Package the verified Windows build first. Missing $zipPath"
    }
    $checksums = foreach ($name in @('AshenVow-Descent-Windows-x64.zip','AshenVow-Descent-gameplay.mp4','AshenVow-Descent-showcase.mp4','AshenVow-Cast.mp4','AshenVow-Hero.mp4','AshenVow-Talons.mp4','AshenVow-Footwork.mp4')) {
        $asset = Join-Path $destination $name
        if (Test-Path -LiteralPath $asset -PathType Leaf) {
            $hash = (Get-FileHash -LiteralPath $asset -Algorithm SHA256).Hash.ToLowerInvariant()
            "$hash  $name"
        }
    }
    $sumPath = Join-Path $destination 'SHA256SUMS.txt'
    [System.IO.File]::WriteAllText($sumPath, ($checksums -join "`n") + "`n", [System.Text.Encoding]::ASCII)
    Get-Content -LiteralPath $sumPath
}

# Recordings may finish after the ZIP has been verified. Keep those bytes intact.
if ($ChecksumsOnly) {
    Write-ReleaseChecksums
    return
}

# Catch a stale build or an out-of-date player guide before opening the ZIP.
$cmake = Get-Content -Raw -Encoding UTF8 -LiteralPath (Join-Path $root 'CMakeLists.txt')
if ($cmake -notmatch 'project\(AshenVow VERSION (\d+\.\d+\.\d+)') { throw 'Missing CMake version.' }
$version = $Matches[1]
$built = (Get-Item -LiteralPath (Join-Path $root 'bin/AshenVow.exe')).VersionInfo.ProductVersion
if ($built -ne $version) { throw "Run Build.bat for v$version. The executable is v$built." }
$heading = Get-Content -Encoding UTF8 -LiteralPath (Join-Path $root 'How to play.txt') -TotalCount 1
if (!$heading.TrimEnd().EndsWith(" v$version")) { throw "Check the version in How to play.txt for v$version." }

Add-Type -AssemblyName System.IO.Compression
Add-Type -AssemblyName System.IO.Compression.FileSystem

$files = [ordered]@{}
foreach ($relative in @('Play.bat','Studio.bat','How to play.txt','bin/AshenVow.exe','bin/AshenVow.exe.manifest',
                         'bin/dxcompiler.dll','bin/splash_screen.png','assets/characters/hero/AshenVow.wiscene',
                         'assets/weapons/dawnfire.glb','assets/weapons/rose_talon.glb','assets/weapons/meridian.glb')) {
    $files[$relative] = (Get-Item -LiteralPath (Join-Path $root $relative)).FullName
}
# Pin all eleven cast assets and leave work files and source turnarounds out.
foreach ($role in @('hound','seer','titan','harpy','reaper','ward','bront','thessa','avar','nema','ione')) {
    $relative = "assets/characters/$role.glb"
    $files[$relative] = (Get-Item -LiteralPath (Join-Path $root $relative)).FullName
}
foreach ($subdir in @('assets/art','assets/audio','assets/surface','bin/shaders/hlsl6')) {
    $folder = Join-Path $root $subdir
    $items = @(Get-ChildItem -LiteralPath $folder -File -Recurse | Where-Object {
        @('.ogg','.wav','.png','.cso') -contains $_.Extension
    } | Sort-Object FullName)
    if (-not $items.Count) { throw "No game data in $folder" }
    if ($subdir -eq 'bin/shaders/hlsl6' -and $items.Count -lt 394) {
        throw 'Launch Ashen Vow once to finish compiling the DX12 shader cache.'
    }
    foreach ($item in $items) {
        $key = $item.FullName.Substring($root.Length+1).Replace('\','/')
        $files[$key] = $item.FullName
    }
}
$files['licenses/WickedEngine.txt'] = (Get-Item -LiteralPath (Join-Path $WickedHome 'source/LICENSE.txt')).FullName
$files['licenses/third_party_software.txt'] = (Get-Item -LiteralPath (Join-Path $WickedHome 'source/third_party_software.txt')).FullName

$stream = [System.IO.File]::Open($zipPath,[System.IO.FileMode]::Create)
try {
    $archive = [System.IO.Compression.ZipArchive]::new($stream,[System.IO.Compression.ZipArchiveMode]::Create)
    try {
        foreach ($file in $files.GetEnumerator()) {
            $entry = 'Ashen Vow/' + $file.Key
            [void][System.IO.Compression.ZipFileExtensions]::CreateEntryFromFile(
                $archive, $file.Value, $entry, [System.IO.Compression.CompressionLevel]::Optimal)
        }
    } finally { $archive.Dispose() }
} finally { $stream.Dispose() }
Write-Output ("Packed {0} files in {1}" -f $files.Count, $zipPath)
Write-ReleaseChecksums
