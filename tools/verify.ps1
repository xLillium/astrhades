# Windows integration tests for the shipped ZIP. The game makes its own GPU captures.
[CmdletBinding()]
param(
    [switch]$Soak,
    [ValidateRange(0,100)][int]$LaunchChecks=0
)
$ErrorActionPreference = 'Stop'
Add-Type -AssemblyName System.IO.Compression.FileSystem
Add-Type -AssemblyName System.Drawing
$root = (Get-Item -LiteralPath (Join-Path $PSScriptRoot '..')).FullName
$zip = Join-Path (& (Join-Path $PSScriptRoot 'release-dir.ps1')) 'AshenVow-Descent-Windows-x64.zip'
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
$scene = 'assets\characters\hero\AshenVow.wiscene'
if ((Get-FileHash -LiteralPath (Join-Path $root $scene)).Hash -ne (Get-FileHash -LiteralPath (Join-Path $game $scene)).Hash) {
    throw 'The packaged hero differs from the verified scene.'
}
function Invoke-AshenCheck {
    param([string]$Name,[string]$Flags,[string]$Match)
    $process = Start-Process -FilePath $exe -WorkingDirectory $root -WindowStyle Hidden -PassThru -ArgumentList "--qa $Flags"
    if (-not $process.WaitForExit(1200000)) {
        $process.Kill()
        $process.WaitForExit()
        throw "$Name timed out"
    }
    if (!(Test-Path -LiteralPath $log)) { throw ("{0} ended before logging. Exit 0x{1:X8}" -f $Name,$process.ExitCode) }
    $output = Get-Content -Raw -LiteralPath $log
    Copy-Item -LiteralPath $log -Destination (Join-Path $target ($Name+'.log'))
    Write-Output $Name
    Get-Content -LiteralPath $log -TotalCount 6
    if ($process.ExitCode -ne 0 -or $output -notmatch $Match -or $output -match 'FAIL|\[Error\]|\[Warning\]') {
        throw ("{0} failed with exit 0x{1:X8}. See {2}" -f $Name,$process.ExitCode,$log)
    }
    if ($output -notmatch 'Audio 55/55 clips' -or $output -notmatch 'music frames [1-9]') {
        throw "Audio did not play during $Name"
    }
    if ($Name -in @('hero','tour','rematches','soak','practice','breakage') -and
        $output -notmatch 'GPU particle peaks [1-9][0-9]* sparks / [1-9][0-9]* dust') {
        throw "No live GPU particles during $Name"
    }
    if ($Name -in @('hero','tour','rematches','soak','breakage') -and
        $output -notmatch 'Fragments [1-9][0-9]* cast / [1-9][0-9]* peak / [1-9][0-9]* contacts / [1-9][0-9]* at rest') {
        throw "Missing rigid fragment contacts during $Name"
    }
    if ($output -match 'Rig ([0-9]+) poses / max wrist ([0-9.]+) deg / support gap ([0-9.eE+-]+) mm / low point ([0-9.eE+-]+) m / boot clearance ([0-9.eE+-]+) mm') {
        $culture = [Globalization.CultureInfo]::InvariantCulture
        $bend = [double]::Parse($Matches[2],$culture)
        $slip = [double]::Parse($Matches[3],$culture)
        $endpoint = [double]::Parse($Matches[4],$culture)
        $boot = [double]::Parse($Matches[5],$culture)
        if ($bend -gt 33 -or $slip -gt 0.5 -or $endpoint -lt 0 -or $boot -lt -0.01) {
            throw "Unexpected rig movement during $Name. See $log"
        }
        Write-Output $Matches[0]
    } elseif ($Name -like 'motion-*' -or $Name -in @('hero','poses','tour','rematches','soak','practice','breakage')) {
        throw "Missing rig measurements for $Name"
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
# Recreate the device and the worker pools in a fresh process for every pass.
# Keep the driver's caches intact and check the title captured by this launch.
$dimensions = @('1600x900','1440x810','1280x720','1920x1080')
for ($i=0; $i -lt $LaunchChecks; $i++) {
    $bounds = $dimensions[$i % $dimensions.Count].Split('x')
    $started = [DateTime]::UtcNow
    Invoke-AshenCheck ('launch-{0:d2}' -f ($i+1)) ("--title --frames=80 --width={0} --height={1}" -f $bounds[0],$bounds[1]) 'Frames 80'
    $title = Get-Item -LiteralPath (Join-Path $shots 'title.png')
    if ($title.LastWriteTimeUtc -lt $started -or $title.Length -lt 100000) { throw 'No new title capture' }
    $image = [System.Drawing.Bitmap]::new($title.FullName)
    try {
        if ($image.Width -ne [int]$bounds[0] -or $image.Height -ne [int]$bounds[1]) { throw 'Unexpected title dimensions' }
        $red = 0
        for ($v=485; $v -lt 516; $v+=4) {
            for ($u=167; $u -lt 325; $u+=4) {
                $c = $image.GetPixel([int]($image.Width*$u/1000),[int]($image.Height*$v/1000))
                if ($c.R -gt 85 -and $c.G -lt 54 -and $c.B -lt 68) { $red++ }
            }
        }
        if ($red -lt 70) { throw 'First menu option not visible' }
    } finally { $image.Dispose() }
    $logText = Get-Content -Raw -LiteralPath $log
    if ($logText -notmatch 'Low priority threads: ([0-9]+)' -or [int]$Matches[1] -gt 6) { throw 'Unexpected worker count' }
    Write-Output ("Launch {0}/{1} passed in {2:N2}s including 80 frames, PNG export and shutdown" -f ($i+1),$LaunchChecks,([DateTime]::UtcNow-$started).TotalSeconds)
}
Invoke-AshenCheck 'tour' '--tour --warming --width=1920 --height=1080' 'Wave 12 kills [0-9]+ hp [1-9][0-9]* result 1'
$trials = @(Get-ChildItem -LiteralPath $shots -Filter 'trial-*.png')
if ($trials.Count -lt 35) { throw 'Incomplete tour' }
foreach ($depth in @(1,2,3,4,6,7,8,10,11,12)) {
    if (-not ($trials | Where-Object { $_.BaseName -like "trial-$depth-*" })) { throw "No gameplay from chamber $depth" }
}
foreach ($shot in $trials) { Test-AshenFrame $shot.BaseName }
Write-Output ("Checked all three realms in {0} gameplay captures" -f $trials.Count)
Invoke-AshenCheck 'menus' '--menus --width=1600 --height=900' 'Frames 360'
Invoke-AshenCheck 'defeat' '--idle --width=1280 --height=720' 'Wave 1 kills 0 hp 0 result 2'
Invoke-AshenCheck 'input' '--inputs' 'Passed [1-9][0-9]+ live checks'
Invoke-AshenCheck 'practice' '--practice --ultra --width=1440 --height=810' 'Passed [1-9][0-9]{3,} live checks'
foreach ($name in @('practice','walking','backpedal','slow-dash','free','practice-pad')) { Test-AshenFrame $name }
Invoke-AshenCheck 'breakage' '--breakage --ultra --width=1440 --height=810' 'Passed [1-9][0-9]{2,} live checks'
foreach ($name in @('impact-0-8','impact-0-48','impact-0-51','impact-1-48','impact-2-70')) { Test-AshenFrame $name }
# Exercise the packaged rig without any source clips or offline tools.
$study = '--footwork --trace-only --fast --width=1120 --height=630'
foreach ($case in @(
    @{Name='run'; Args='--scan'; Frames=1920; Rows=768},
    @{Name='walk'; Args='--walk --side --talons'; Frames=1920},
    @{Name='dodge'; Args='--dashes --side --meridian --scan'; Frames=480; Rows=1344},
    @{Name='body'; Args='--body --scan --talons'; Frames=1920; Rows=12960},
    @{Name='combo'; Args='--combos --scan'; Frames=1200; Rows=7344},
    @{Name='impact'; Args='--reactions --scan'; Frames=480; Rows=1152}
)) {
    $label = 'motion-'+$case.Name
    Invoke-AshenCheck $label "$study $($case.Args)" 'Passed [1-9][0-9]{3,} live checks'
    $trace = Join-Path $bin 'footwork.csv'
    $count = (Get-Content -LiteralPath $trace).Count - 1
    if ($count -ne $case.Frames*2) { throw "Incomplete boot trace during $label" }
    Copy-Item -LiteralPath $trace -Destination (Join-Path $target ($label+'.csv'))
    if ($case.Name -eq 'run') {
        $turns = Join-Path $bin 'pivot-scan.csv'
        if ((Get-Content -LiteralPath $turns).Count -ne 409) { throw 'Incomplete turn scan' }
        Copy-Item -LiteralPath $turns -Destination (Join-Path $target 'motion-pivots.csv')
        $starts = Join-Path $bin 'start-scan.csv'
        if ((Get-Content -LiteralPath $starts).Count -ne 769) { throw 'Incomplete acceleration scan' }
        Copy-Item -LiteralPath $starts -Destination (Join-Path $target 'motion-starts.csv')
    }
    if ($case.Name -eq 'body') {
        $turns = Join-Path $bin 'cancel-scan.csv'
        if ((Get-Content -LiteralPath $turns).Count -ne 529) { throw 'Incomplete cancellation scan' }
        Copy-Item -LiteralPath $turns -Destination (Join-Path $target 'motion-cancels.csv')
    }
    if ($case.Rows) {
        $scan = Join-Path $bin 'footwork-scan.csv'
        if ((Get-Content -LiteralPath $scan).Count -ne $case.Rows+1) { throw "Incomplete pose scan during $label" }
        Copy-Item -LiteralPath $scan -Destination (Join-Path $target ($label+'-scan.csv'))
    }
}
Invoke-AshenCheck 'hero' '--hero' 'Passed [1-9][0-9]+ live checks'
foreach ($name in @('hero','helm','talons','talons-right','talons-left','talons-quarter','talons-other',
                    'talons-full','talons-frozen','talons-unfold','meridian','photo','isolated','strike','returned')) {
    if (!(Test-Path -LiteralPath (Join-Path $shots ($name+'.png')))) { throw "Missing $name" }
}
Invoke-AshenCheck 'poses' '--poses --ultra --width=1440 --height=810' 'Rig 720 poses'
$poses = @(Get-ChildItem -LiteralPath $shots -Filter 'study-*.png')
if ($poses.Count -ne 53) { throw 'Incomplete hero pose captures' }
foreach ($pose in $poses) {
    if ($pose.Length -lt 100000) { throw "Missing geometry in $($pose.Name)" }
}
Write-Output 'All 53 hero poses captured.'
foreach ($name in @('preparing','title','options','controls','pause','input','gamepad','resized','victory','defeat',
                    'armory','reliquary','build','opening','map-pad','bonds-pad','collection-pad','path','visitor-5','visitor-9',
                    'guardian-4','guardian-8','guardian-12','fallen-4-33','fallen-8-33','fallen-12-33',
                    'oaths-pad','oaths-locked','choice-4','choice-8','gate-1-39','gate-4-39','gate-8-39')) {
    if (-not (Test-Path -LiteralPath (Join-Path $shots ($name+'.png')))) { throw "Missing $name" }
}
Test-AshenFrame 'input'
Test-AshenFrame 'gamepad'
Test-AshenFrame 'resized'
if ($Soak) {
    Invoke-AshenCheck 'rematches' '--tour --ember --width=1600 --height=900' 'Ember III verified all three rematch warnings and attacks'
    foreach ($depth in 4,8,12) {
        Test-AshenFrame "ember-tell-$depth"
        Test-AshenFrame "ember-danger-$depth"
    }
    if (!(Test-Path -LiteralPath (Join-Path $shots 'ember-victory.png'))) { throw 'No Ember III victory' }
    Write-Output 'All three Ember III warnings, attacks and the victory screen passed.'
    Invoke-AshenCheck 'soak' '--soak --width=1440 --height=810' 'Run 6 victory'
    $runs = @(Get-Content -LiteralPath $log | Where-Object { $_ -match '^Run [1-6] ' })
    if ($runs.Count -ne 6) { throw 'Incomplete repeat-run test' }
    $runs
    if ($runs[0] -notmatch 'defeat' -or $runs[1] -notmatch 'victory' -or $runs[4] -notmatch 'defeat') {
        throw 'Missing win or loss restart'
    }
}
if (Get-ChildItem -LiteralPath (Join-Path $bin 'shaders') -File -Recurse -Filter '*.wishadermeta') {
    throw 'Missing packaged shader variants caused a runtime compilation.'
}
Write-Output 'All release checks passed.'
