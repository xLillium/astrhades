# Windows integration tests for the shipped ZIP. The game makes its own GPU captures.
[CmdletBinding()]
param([switch]$Soak)
$ErrorActionPreference = 'Stop'
Add-Type -AssemblyName System.IO.Compression.FileSystem
Add-Type -AssemblyName System.Drawing
$root = (Get-Item -LiteralPath (Join-Path $PSScriptRoot '..')).FullName
$zip = Join-Path $root 'release\AshenVow-Windows-x64.zip'
$target = Join-Path $root ('build\Release check ' + [Guid]::NewGuid().ToString('N').Substring(0,8))
[System.IO.Compression.ZipFile]::ExtractToDirectory($zip,$target)
$game = Join-Path $target 'Ashen Vow'
$bin = Join-Path $game 'bin'
$exe = Join-Path $bin 'AshenVow.exe'
$log = Join-Path $bin 'run.txt'
$shots = Join-Path $game 'screenshots'
Write-Output "Testing $game"
if ((Get-FileHash -LiteralPath $exe).Hash -ne (Get-FileHash -LiteralPath (Join-Path $root 'bin\AshenVow.exe')).Hash) {
    throw 'The packaged executable differs from the local build.'
}
function Invoke-AshenCheck {
    param([string]$Name,[string]$Flags,[string]$Match)
    $process = Start-Process -FilePath $exe -WorkingDirectory $root -WindowStyle Hidden -PassThru -ArgumentList "--qa $Flags"
    if (-not $process.WaitForExit(180000)) { throw "$Name timed out" }
    $output = Get-Content -Raw -LiteralPath $log
    Copy-Item -LiteralPath $log -Destination (Join-Path $target ($Name+'.log'))
    Write-Output $Name
    Get-Content -LiteralPath $log -TotalCount 6
    if ($process.ExitCode -ne 0 -or $output -notmatch $Match -or $output -match 'FAIL|\[Error\]|\[Warning\]') {
        throw "$Name failed. See $log"
    }
    if ($output -notmatch 'Audio 33/33 clips' -or $output -notmatch 'music frames [1-9]') {
        throw "Audio did not play during $Name"
    }
}
function Test-AshenFrame {
    param([string]$Name)
    $image = [System.Drawing.Bitmap]::new((Join-Path $shots ($Name+'.png')))
    try {
        # Geometry can be absent while the UI and bright particle pass still draw.
        # Verify a broad sample of the floor, away from the braziers and HUD.
        $visible = 0
        for ($v=22; $v -lt 82; $v+=2) {
            for ($u=22; $u -lt 78; $u+=2) {
                $c = $image.GetPixel([int]($image.Width*$u/100),[int]($image.Height*$v/100))
                if ([int]$c.R+[int]$c.G+[int]$c.B -gt 54) { $visible++ }
            }
        }
        if ($visible -lt 490) { throw "Missing or too dark geometry in $Name" }
    } finally { $image.Dispose() }
}
Invoke-AshenCheck 'tour' '--tour --warming --width=1920 --height=1080' 'Wave 4 kills 19 hp \d+ result 1'
$trials = @(Get-ChildItem -LiteralPath $shots -Filter 'trial-*.png')
if ($trials.Count -lt 20) { throw 'Incomplete tour' }
foreach ($shot in $trials) { Test-AshenFrame $shot.BaseName }
Write-Output ("Checked the arena in {0} gameplay captures" -f $trials.Count)
Invoke-AshenCheck 'menus' '--menus --width=1600 --height=900' 'Frames 256'
Invoke-AshenCheck 'defeat' '--idle --width=1280 --height=720' 'Wave 1 kills 0 hp 0 result 2'
Invoke-AshenCheck 'input' '--inputs' 'Passed \d+ live checks'
foreach ($name in @('preparing','title','options','controls','pause','input','gamepad','resized','victory','defeat')) {
    if (-not (Test-Path -LiteralPath (Join-Path $shots ($name+'.png')))) { throw "Missing $name" }
}
Test-AshenFrame 'input'
Test-AshenFrame 'gamepad'
Test-AshenFrame 'resized'
if ($Soak) {
    Invoke-AshenCheck 'soak' '--soak --width=1440 --height=810' 'Run 6 victory'
}
if (Get-ChildItem -LiteralPath (Join-Path $bin 'shaders') -File -Recurse -Filter '*.wishadermeta') {
    throw 'Missing packaged shader variants caused a runtime compilation.'
}
Write-Output 'All release checks passed.'
