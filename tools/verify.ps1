# Windows integration tests for the shipped ZIP. The game makes its own GPU captures.
[CmdletBinding()]
param(
    [switch]$Soak,
    [switch]$OnlyStudio,
    [string]$Package,
    [ValidateRange(0,100)][int]$LaunchChecks=0
)
$ErrorActionPreference = 'Stop'
Add-Type -AssemblyName System.IO.Compression.FileSystem
Add-Type -AssemblyName System.Drawing
$root = (Get-Item -LiteralPath (Join-Path $PSScriptRoot '..')).FullName
$zip = if ($Package) { (Get-Item -LiteralPath $Package).FullName }
       else { Join-Path (& (Join-Path $PSScriptRoot 'release-dir.ps1')) 'AshenVow-Descent-Windows-x64.zip' }
$target = Join-Path $root ('build\Release check ' + [Guid]::NewGuid().ToString('N').Substring(0,8))
[System.IO.Compression.ZipFile]::ExtractToDirectory($zip,$target)
$game = Join-Path $target 'Ashen Vow'
$bin = Join-Path $game 'bin'
$exe = Join-Path $bin 'AshenVow.exe'
$log = Join-Path $bin 'run.txt'
$shots = Join-Path $game 'screenshots'
Write-Output "Testing $game"
$version=(Get-Item -LiteralPath $exe).VersionInfo.ProductVersion
if($version -notmatch '^\d+\.\d+\.\d+$'){throw 'Missing Windows version resource.'}
if(!(Get-Content -LiteralPath (Join-Path $game 'How to play.txt') -TotalCount 1).TrimEnd().EndsWith(" v$version")){
    throw "Packaged player guide does not match v$version."
}
Write-Output "Version v$version in the Windows resource and player guide."
if ((Get-FileHash -LiteralPath $exe).Hash -ne (Get-FileHash -LiteralPath (Join-Path $root 'bin\AshenVow.exe')).Hash) {
    throw 'The packaged executable differs from the local build.'
}
$scene = 'assets\characters\hero\AshenVow.wiscene'
if ((Get-FileHash -LiteralPath (Join-Path $root $scene)).Hash -ne (Get-FileHash -LiteralPath (Join-Path $game $scene)).Hash) {
    throw 'The packaged hero differs from the verified scene.'
}
$cast = @('hound','seer','titan','harpy','reaper','ward','bront','thessa','avar','nema','ione')
foreach ($role in $cast) {
    $file = "assets\characters\$role.glb"
    if ((Get-FileHash -LiteralPath (Join-Path $root $file)).Hash -ne (Get-FileHash -LiteralPath (Join-Path $game $file)).Hash) {
        throw "$role differs from the verified character asset."
    }
}
foreach($file in 'Play.bat','Studio.bat','How to play.txt',
                  'assets/weapons/dawnfire.glb','assets/weapons/rose_talon.glb','assets/weapons/meridian.glb'){
    if ((Get-FileHash -LiteralPath (Join-Path $root $file)).Hash -ne (Get-FileHash -LiteralPath (Join-Path $game $file)).Hash) {
        throw "$file differs from the packaged copy."
    }
}
function Invoke-AshenCheck {
    param([string]$Name,[string]$Flags,[string]$Match,[int]$ExpectedExit=0)
    if($Name -eq 'studio'){
        # Verify the actual shortcut, including path quoting and --studio.
        $process = Start-Process -FilePath (Join-Path $game 'Studio.bat') -WorkingDirectory $target -WindowStyle Hidden -PassThru -Wait -ArgumentList "--qa $Flags"
    }else{
        $process = Start-Process -FilePath $exe -WorkingDirectory $root -WindowStyle Hidden -PassThru -ArgumentList "--qa $Flags"
    }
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
    if ($process.ExitCode -ne $ExpectedExit -or $output -notmatch $Match -or $output -match 'FAIL|\[Error\]|\[Warning\]') {
        throw ("{0} failed with exit 0x{1:X8}. See {2}" -f $Name,$process.ExitCode,$log)
    }
    if ($ExpectedExit -ne 0 -or $Name -eq 'close-loading') { return }
    if ($output -notmatch 'Audio 55/55 clips' -or $output -notmatch 'music frames [1-9]') {
        throw "Audio did not play during $Name"
    }
    if ($Name -in @('hero','tour','rematches','soak','practice','breakage','studio','studio-sweep') -and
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
        # The character card occupies the left 58 percent. Sample the stage
        # on that side and keep the text panel out of the exposure check.
        $left = if ($Name -match '^(bestiary-[a-z]+|visitor-(nema|ione)-(raise|gift|art))$') { 1 } else { 22 }
        $visible = 0
        for ($v=22; $v -lt 82; $v+=2) {
            for ($u=$left; $u -lt $left+56; $u+=2) {
                $c = $image.GetPixel([int]($image.Width*$u/100),[int]($image.Height*$v/100))
                if ([int]$c.R+[int]$c.G+[int]$c.B -gt 54) { $visible++ }
            }
        }
        if ($visible -lt 490) { throw "Missing or too dark geometry in $Name" }
    } finally { $image.Dispose() }
}
function Test-StudioFrames {
    foreach($name in 'overview','compare','combo-frame','reconstructed','rig','source','talons','annotation','review-loop','export-progress') {
        $file = Get-Item -LiteralPath (Join-Path $shots "studio-$name.png")
        if($file.Length -lt 65000){throw "Missing $name in Studio"}
    }
    Test-AshenFrame 'studio-whirlpool'
    # Sample the center of each live card, excluding borders and titles.
    $wall=[System.Drawing.Bitmap]::new((Join-Path $shots 'studio-overview.png'))
    try{
        for($i=0;$i -lt 12;++$i){
            $cx=251+385*($i%4)
            $cy=214+247*[int][Math]::Floor($i/4)
            $pixels=0
            for($y=$cy-65;$y -lt $cy+65;$y+=3){
                for($x=$cx-66;$x -lt $cx+66;$x+=3){
                    $c=$wall.GetPixel($x,$y)
                    if([Math]::Max([int]$c.R,[Math]::Max([int]$c.G,[int]$c.B)) -gt 85){$pixels++}
                }
            }
            if($pixels -lt 40){throw "Blank Studio card $i"}
        }
    } finally { $wall.Dispose() }
    # Rewinding through hit stop must put the same contact back on screen.
    # Allow a small rendering difference for temporal effects and rounding.
    $pose=[System.Drawing.Bitmap]::new((Join-Path $shots 'studio-combo-frame.png'))
    $rebuilt=[System.Drawing.Bitmap]::new((Join-Path $shots 'studio-reconstructed.png'))
    try{
        [double]$errorSum=0
        $samples=0
        for($y=125;$y -lt 714;$y+=6){
            for($x=325;$x -lt 1200;$x+=6){
                $a=$pose.GetPixel($x,$y)
                $b=$rebuilt.GetPixel($x,$y)
                foreach($k in 'R','G','B'){
                    $v=[int]$a.$k-[int]$b.$k
                    $errorSum+=$v*$v
                    ++$samples
                }
            }
        }
        if($errorSum/$samples -gt 18){throw 'Studio frame mismatch after rewind'}
    } finally { $pose.Dispose(); $rebuilt.Dispose() }
    $reviews=Join-Path $shots 'Studio-QA'
    $note=@(Get-ChildItem -LiteralPath $reviews -Filter 'bront-*.txt')
    $movie=@(Get-ChildItem -LiteralPath $reviews -Filter 'hero-combo-*.gif')
    if($note.Count -ne 1 -or $movie.Count -ne 1){throw 'Missing Studio exports'}
    if(Get-ChildItem -LiteralPath $reviews -Filter '*.partial'){throw 'Unfinished export after cancellation'}
    $lines=[IO.File]::ReadAllLines($note[0].FullName)
    if($lines[1] -ne 'Check the collar as the arm rises.' -or
       $lines[2] -notlike 'Studio.bat --actor=bront --take=clip-quake --frame=74 --mark=* --joint=* --rig=1 *'){
       throw 'Missing annotation or launcher command'
    }
    $desc = [IO.File]::ReadAllText([IO.Path]::ChangeExtension($movie[0].FullName,'.txt'))
    if($desc -notlike '* --weapon=talons * --in=21 --out=177 *'){throw 'Wrong exported loop'}
    $clip = [System.Drawing.Image]::FromFile($movie[0].FullName)
    try{
        $dim = [System.Drawing.Imaging.FrameDimension]::Time
        if($clip.GetFrameCount($dim) -ne 26 -or $clip.Width -ne 880 -or $clip.Height -ne 612){throw 'Wrong GIF dimensions or timing'}
        for($n=0;$n -lt 26;++$n){[void]$clip.SelectActiveFrame($dim,$n)}
    }finally{ $clip.Dispose() }
    Write-Output 'Studio verified all twelve cast cards, rewind, annotated PNG and 26-frame GIF.'
}
function Test-AshenStudio {
    Invoke-AshenCheck 'studio' '--studio-check --width=1600 --height=900' 'Frames 540'
    $text=Get-Content -Raw -LiteralPath $log
    if($text -notmatch 'Studio library (\d+) entries, (\d+) source clips' -or
       [int]$Matches[1] -lt 358 -or [int]$Matches[2] -lt 82){throw 'Incomplete Studio library'}
    $count=[int]$Matches[1]
    Test-StudioFrames
    $extra=if($Soak){'--more-samples'}else{''}
    $per=if($Soak){23}else{4}
    Invoke-AshenCheck 'studio-sweep' "--studio --studio-sweep --framing --width=1280 --height=720 $extra" "Inspected $count takes at $per frames each"
    Write-Output "Studio inspected $count takes at $per frames each."
}
if($OnlyStudio){Test-AshenStudio;return}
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
Invoke-AshenCheck 'close-loading' '--close-loading --frames=80' 'Frames 0'
# Swap just the disposable, unpacked test copy. Refuse an otherwise valid
# file in the wrong slot before any render resources are used.
$hound = Join-Path $game 'assets\characters\hound.glb'
try {
    Copy-Item -LiteralPath (Join-Path $game 'assets\characters\seer.glb') -Destination $hound -Force
    Invoke-AshenCheck 'wrong-model' '--title --frames=51' 'Missing or incompatible character asset.*hound\.glb' 1
} finally {
    Copy-Item -LiteralPath (Join-Path $root 'assets\characters\hound.glb') -Destination $hound -Force
}
Invoke-AshenCheck 'cast' '--verify-cast --cast-stress --frames=135' 'Cast ione,'
Test-AshenStudio
Invoke-AshenCheck 'bestiary' '--bestiary' 'Frames 1433'
foreach ($role in $cast) {
    foreach ($suffix in @('', '-full', '-peak', '-detail')) { Test-AshenFrame "bestiary-$role$suffix" }
}
Invoke-AshenCheck 'visitors' '--visitors --width=1600 --height=900' 'Passed (?:[6-9]|[1-9][0-9]+) live checks'
foreach ($name in @('nema','ione')) {
    foreach ($suffix in @('raise','gift','art','return')) { Test-AshenFrame "visitor-$name-$suffix" }
}
Invoke-AshenCheck 'hero' '--hero' 'Passed [1-9][0-9]+ live checks'
$heroLog = Get-Content -Raw -LiteralPath $log
foreach ($weapon in 'dawnfire.glb','rose_talon.glb','meridian.glb') {
    if (!$heroLog.Contains("Loaded ../assets/weapons/$weapon (")) { throw "Failed to load $weapon in the Armory." }
}
foreach ($name in @('hero','helm','dawnfire-full','meridian-full','talons','talons-right','talons-left','talons-quarter','talons-other',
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
