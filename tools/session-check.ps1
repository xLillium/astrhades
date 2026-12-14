# Exercise the packaged game without test mode. Run in Windows PowerShell.
# The game and Studio inherit a private save location. The probes address
# only the matching process and game window, never the active desktop.
[CmdletBinding()]
param(
    [ValidateRange(1,180)][int]$StartupSeconds=9,
    [switch]$CloseDuringStartup,
    [switch]$UpgradeFrom020,
    [switch]$UpgradeFrom030,
    [switch]$OnlyStudio,
    [string]$Package
)
$ErrorActionPreference='Stop'
if ($UpgradeFrom020 -and $UpgradeFrom030) { throw 'Select only one source version per upgrade check.' }
$upgrade=$UpgradeFrom020 -or $UpgradeFrom030
$root=(Get-Item -LiteralPath (Join-Path $PSScriptRoot '..')).FullName
Add-Type -AssemblyName System.IO.Compression.FileSystem
Add-Type -AssemblyName System.Drawing
$test=Join-Path $root ('build\Real play '+[Guid]::NewGuid().ToString('N').Substring(0,8))
$zip = if ($Package) { (Get-Item -LiteralPath $Package).FullName }
       else { Join-Path (& (Join-Path $PSScriptRoot 'release-dir.ps1')) 'AshenVow-Descent-Windows-x64.zip' }
[System.IO.Compression.ZipFile]::ExtractToDirectory($zip,$test)
$game=Join-Path $test 'Ashen Vow'
if($upgrade){
    # Pin the original published ZIP and keep the two installs separate.
    $version=if($UpgradeFrom030){'0.3.0'}else{'0.2.0'}
    $expected=if($UpgradeFrom030){'35fc7dda641a79534b1be3348e80052a769836ecd987b3c0ac5b8a434894214c'}
              else{'1e48e1dd188f4bb63d80aa4ff725a618b48537c6b7c5d0966f47f69f155721b8'}
    $old=Join-Path $root "release\v$version\AshenVow-Descent-Windows-x64.zip"
    if((Get-FileHash -LiteralPath $old).Hash -ne $expected){
        throw "Upgrade test requires the original v$version Windows ZIP"
    }
    $previous=Join-Path $test 'Previous'
    [System.IO.Compression.ZipFile]::ExtractToDirectory($old,$previous)
    $legacy=Join-Path $previous 'Ashen Vow'
}
$exe=Join-Path $game 'bin\AshenVow.exe'
$localData=Join-Path $test 'Local data'
[void][System.IO.Directory]::CreateDirectory($localData)
$profile=Join-Path $localData 'AshenVow\profile.sav'
$slot=Join-Path $localData 'AshenVow\descent.sav'
$shots=Join-Path $game 'screenshots'
$watch=[System.Diagnostics.Stopwatch]::StartNew()
"Extracted into $test"
if (-not ('VowTestWindow' -as [type])) {
Add-Type -TypeDefinition @"
using System;
using System.Runtime.InteropServices;
public static class VowTestWindow {
    [DllImport("user32.dll",CharSet=CharSet.Unicode)] static extern IntPtr FindWindowExW(IntPtr parent, IntPtr prev, string type, string text);
    [DllImport("user32.dll")] static extern uint GetWindowThreadProcessId(IntPtr handle,out uint process);
    [DllImport("user32.dll")] static extern bool PostMessageW(IntPtr handle,uint code,IntPtr wp, IntPtr lp);
    [DllImport("user32.dll")] static extern int GetSystemMetrics(int index);
    [DllImport("user32.dll")] static extern uint MapVirtualKeyW(uint code,uint type);
    [DllImport("user32.dll")] static extern bool SetWindowPos(IntPtr window,IntPtr order,int x,int y,int w,int h,uint flags);
    public static bool Place(uint expected){
        IntPtr window=Handle(expected);
        // Keep the hidden test client clear of the user's pointer. The game
        // samples the absolute cursor position even when a window is hidden.
        const uint NoSize=1,NoZOrder=4,NoActivate=16,Hide=128,Async=16384;
        return window!=IntPtr.Zero && SetWindowPos(window,IntPtr.Zero,
            GetSystemMetrics(76)-4096,0,0,0,NoSize|NoZOrder|NoActivate|Hide|Async);
    }
    public static IntPtr Handle(uint expected){
        IntPtr found=IntPtr.Zero;
        do {
            found=FindWindowExW(IntPtr.Zero,found,"AshenVow.Window",null);
            uint id;
            if(found!=IntPtr.Zero&&GetWindowThreadProcessId(found,out id)!=0&&id==expected)return found;
        }while(found!=IntPtr.Zero);
        return IntPtr.Zero;
    }
    public static bool Send(uint expected,uint code,int key){
        IntPtr source=Handle(expected);
        if(source==IntPtr.Zero)return false;
        // A WM_KEYUP without the transition flag is interpreted by
        // TranslateMessage as an additional printable key on some layouts.
        int data=0;
        if(code==256||code==257){
            data=1|((int)(MapVirtualKeyW((uint)key,0)&255)<<16);
            if(code==257)data|=unchecked((int)0xc0000000);
        }
        return PostMessageW(source,code,(IntPtr)key,(IntPtr)data);
    }
}
"@
}
$proc=$null
function Start-VowSession([int]$waitMilliseconds=($StartupSeconds*1000),[string]$Arguments='') {
    $original=$env:LOCALAPPDATA
    try {
        $env:LOCALAPPDATA=$localData
        $script:proc=Start-Process -FilePath $exe -WorkingDirectory $test -WindowStyle Hidden -PassThru -ArgumentList "--seed=37031 --width=1280 --height=720 $Arguments"
    } finally { $env:LOCALAPPDATA=$original }
    $until=$watch.Elapsed.TotalSeconds+60
    while([VowTestWindow]::Handle($proc.Id) -eq [IntPtr]::Zero){
        if($proc.HasExited -or $watch.Elapsed.TotalSeconds -gt $until){throw 'No game window'}
        Start-Sleep -Milliseconds 80
    }
    if(![VowTestWindow]::Place($proc.Id)){throw 'Failed to isolate the test window'}
    Start-Sleep -Milliseconds $waitMilliseconds
}
function Send-VowKey([int]$key,[int]$ms=69) {
    if($proc.HasExited -or ![VowTestWindow]::Send($proc.Id,256,$key)){throw 'Key input unavailable'}
    Start-Sleep -Milliseconds $ms
    if(![VowTestWindow]::Send($proc.Id,257,$key)){throw 'Input not released'}
    Start-Sleep -Milliseconds 120
}
function Get-VowCapture([string]$name,[int]$key=123) {
    # Use F12 or the full-view capture key. The file write time distinguishes
    # the current frame from earlier screenshots with the same timestamp.
    $before=[DateTime]::Now
    Send-VowKey $key
    $until=$watch.Elapsed.TotalSeconds+15
    do{
        $match=Get-ChildItem -LiteralPath $shots -Filter 'AshenVow-*.png' -ErrorAction SilentlyContinue|Where-Object { $_.LastWriteTime -ge $before -and $_.Length -gt 25000 }|Sort-Object LastWriteTime -Descending|Select-Object -First 1
        if($watch.Elapsed.TotalSeconds -gt $until){throw "No screenshot $name"}
        Start-Sleep -Milliseconds 85
    }while(!$match)
    Start-Sleep -Milliseconds 220
    Copy-Item -LiteralPath $match.FullName -Destination (Join-Path $test ($name+'.png'))
    "$name at $([math]::Round($watch.Elapsed.TotalSeconds,2))"
}
function Wait-VowTitle([string]$name) {
    $deadline=$watch.Elapsed.TotalSeconds+60
    do {
        Get-VowCapture $name
        $bmp=[System.Drawing.Bitmap]::new((Join-Path $test ($name+'.png')))
        try {
            # Wait for the red selection marker in the first title row.
            # The illustrated loading screen can still accept an F12 capture.
            $s=[Math]::Min($bmp.Width/1370.0,$bmp.Height/900.0)
            $cx=[Math]::Max(323*$s,$bmp.Width*0.5-404*$s)
            $red=0
            for($i=-135;$i -le 135;$i+=4){
                for($j=-16;$j -le 16;$j+=2){
                    $c=$bmp.GetPixel([int]($cx+$i*$s),[int]($bmp.Height*0.5+$j*$s))
                    if($c.R -gt 85 -and $c.G -lt 54 -and $c.B -lt 68){$red++}
                }
            }
            if($red -gt 250){return}
        } finally { $bmp.Dispose() }
        Start-Sleep -Milliseconds 690
    } while($watch.Elapsed.TotalSeconds -lt $deadline)
    throw 'The first menu option never became ready'
}
function Stop-VowSession {
    if($null -eq $proc){return}
    if(!$proc.HasExited){
        if(![VowTestWindow]::Send($proc.Id,16,0)){throw "Unable to close test window"}
        if(!$proc.WaitForExit(35000)){throw "Timeout closing test session"}
    }
    if($proc.ExitCode -ne 0){throw "Nonzero exit $($proc.ExitCode)"}
    "Exit $($proc.ExitCode)"
    $script:proc=$null
}
function Get-VowReview([string]$name,[int]$key=123,[string]$extension='.png') {
    # Sidecar creation follows the image write. Check its contents as well
    # as the image so a stale frame or a missing callback cannot pass.
    $folder=Join-Path $shots 'Studio'
    $before=[DateTime]::Now
    Send-VowKey $key
    $until=$watch.Elapsed.TotalSeconds+65
    $retry=$watch.Elapsed.TotalSeconds+2
    do{
        Start-Sleep -Milliseconds 88
        if($proc.HasExited){throw "Studio closed before $name"}
        $match=Get-ChildItem -LiteralPath $folder -Filter '*.txt' -ErrorAction SilentlyContinue |
            Where-Object { $_.LastWriteTime -ge $before -and $_.Length -gt 48 } |
            Sort-Object LastWriteTime -Descending | Select-Object -First 1
        # The loading page accepts F12 but saves a normal screenshot. Retry
        # only that first capture until the cast has finished loading.
        if(!$match -and $name -eq 'studio-overview' -and $watch.Elapsed.TotalSeconds -gt $retry){
            $retry=$watch.Elapsed.TotalSeconds+2
            Send-VowKey $key
        }
        if($watch.Elapsed.TotalSeconds -gt $until){throw "No review $name"}
    }while(!$match)
    $image=[IO.Path]::ChangeExtension($match.FullName,$extension)
    if((Get-Item -LiteralPath $image).Length -lt 20000){throw "Empty review $name"}
    Copy-Item -LiteralPath $image -Destination (Join-Path $test ($name+$extension))
    $script:review=[IO.File]::ReadAllLines($match.FullName)
    if($review.Length -ne 3 -or !$review[2].StartsWith('Studio.bat --actor=')){throw "Incomplete review $name"}
    "$name at $([math]::Round($watch.Elapsed.TotalSeconds,2))  $($review[0])"
}
function Test-VowStudio {
    $controlsBefore=if(Test-Path -LiteralPath $profile){(Get-FileHash -LiteralPath $profile).Hash}
    $saveBefore=if(Test-Path -LiteralPath $slot){(Get-FileHash -LiteralPath $slot).Hash}
    Start-VowSession -Arguments '--studio'
    Get-VowReview 'studio-overview'
    if($review[2] -notlike '* --grid=1 *'){throw 'Studio did not open on the cast'}
    Send-VowKey 113 # F2
    Send-VowKey 34  # Page Down, Bront to Thessa
    Send-VowKey 9   # Actions
    Send-VowKey 40
    Send-VowKey 40
    Send-VowKey 75  # K
    Send-VowKey 36  # Home
    Send-VowKey 39  # One simulation tick
    Send-VowKey 71  # Rig
    Send-VowKey 84  # Arena
    Send-VowKey 78  # Note
    $note='Animation des '+[char]0xE9+'paules'
    foreach($c in $note.ToCharArray()){
        if(![VowTestWindow]::Send($proc.Id,258,[int]$c)){throw 'Studio text input unavailable'}
    }
    Get-VowReview 'studio-note' 13
    $cue=$review[2]
    if($review[1] -cne $note -or $cue -notlike 'Studio.bat --actor=thessa --take=whirlpool --frame=1 * --rig=1 *' -or
       $cue -notlike '* --set=arena *'){throw "Unexpected review $review"}
    Send-VowKey 34 # different character
    Send-VowKey 66 # Saved frames
    Send-VowKey 13
    Get-VowReview 'studio-reopen'
    if($review[2] -cne $cue -or $review[1] -cne $note){throw 'Could not restore a saved review'}
    Send-VowKey 69 # Export
    Get-VowReview 'studio-loop' 13 '.gif'
    if($review[2] -cne $cue -or $review[1] -cne $note){throw 'Export lost the reviewed frame'}
    Get-VowReview 'studio-after-export'
    if($review[2] -cne $cue){throw 'Export moved the playhead'}
    Stop-VowSession
    $controlsAfter=if(Test-Path -LiteralPath $profile){(Get-FileHash -LiteralPath $profile).Hash}
    $saveAfter=if(Test-Path -LiteralPath $slot){(Get-FileHash -LiteralPath $slot).Hash}
    if($controlsAfter -ne $controlsBefore -or $saveAfter -ne $saveBefore){throw 'Studio changed player data'}
    'Studio gallery, Thessa, exact seek, Unicode note, history and GIF passed. Profile and checkpoint unchanged.'
}
function Test-VowBook {
    # The title shortcut must also work with an unfinished run. Follow
    # a real page change, a frozen attack and a full-view photo.
    Send-VowKey 66 # B
    Send-VowKey 39 # Bront -> Thessa
    Get-VowCapture 'book-page'
    Send-VowKey 40 # Scatter
    Send-VowKey 76 # Loop
    Send-VowKey 72 # Full view
    Send-VowKey 113 # Freeze
    Get-VowCapture 'book-motion' 13
    Send-VowKey 27
    Get-VowCapture 'book-frozen'
    Send-VowKey 27
    Wait-VowTitle 'after-book'
}
function Test-VowArmory {
    # Use the normal keyboard path, including Space, which is also a menu
    # confirmation on other screens. Here it should leave the Armory open.
    Send-VowKey 40
    Send-VowKey 13
    Start-Sleep -Milliseconds 440
    Get-VowCapture 'armory'
    Send-VowKey 39
    Send-VowKey 72 # H centers the Rose Talons without equipping them.
    # Leave the preview running long enough for both weight transfers,
    # including the change in gaze and the return to a relaxed guard.
    $idleStart=$watch.ElapsedMilliseconds
    foreach($ms in 0,1800,3250,5050,6200,7750,9900,11300){
        $wait=$ms-($watch.ElapsedMilliseconds-$idleStart)
        if($wait -gt 0){Start-Sleep -Milliseconds $wait}
        Get-VowCapture "rest-$ms"
    }
    if(![VowTestWindow]::Send($proc.Id,256,16)){throw 'Shift down failed'}
    Send-VowKey 32
    Start-Sleep -Milliseconds 131
    Send-VowKey 113 # F2 freezes both arms, the trails and the scarf.
    if(![VowTestWindow]::Send($proc.Id,257,16)){throw 'Shift up failed'}
    Get-VowCapture 'full' 13 # Enter saves the shot and keeps the Armory open.
    Get-VowCapture 'full-repeat'
    Send-VowKey 27
    Get-VowCapture 'preview'
    Send-VowKey 113
    Send-VowKey 39
    Get-VowCapture 'spear'
    Send-VowKey 49
    Wait-VowTitle 'equipped'
}
function Test-VowPauseCamera {
    Send-VowKey 113 # F2 from pause
    Send-VowKey 39 395
    Send-VowKey 70 # Portrait focus
    Get-VowCapture 'photograph'
    Send-VowKey 73 # Isolate the hero while the scene stays frozen
    Get-VowCapture 'solo'
    Send-VowKey 73
    Send-VowKey 113
}
try{
    if($OnlyStudio){Test-VowStudio;return}
    if($CloseDuringStartup){
        foreach($delay in 120,1250,3200){
            Start-VowSession $delay
            if($proc.HasExited){throw "Process exited before the early close at $delay ms"}
            Stop-VowSession
            if(Test-Path -LiteralPath $slot){throw 'Early close created a checkpoint'}
            "Clean close after $delay ms from window creation"
        }
    }
    if($upgrade){
        $exe=Join-Path $legacy 'bin\AshenVow.exe'
        $shots=Join-Path $legacy 'screenshots'
        $from=(Get-Item -LiteralPath $exe).VersionInfo.ProductVersion
        if($from -ne $version){throw "Expected v$version, got $from"}
    }
    Start-VowSession
    Wait-VowTitle 'title'
    if(!$upgrade){Test-VowArmory}
    Send-VowKey 13
    Start-Sleep -Milliseconds 740
    Get-VowCapture 'opening'
    if(!(Test-Path -LiteralPath $profile)){throw 'No isolated player profile'}
    # Card 3 is Afterimage on this seed. Move, swing and cast before pausing.
    Send-VowKey 51
    Send-VowKey 87 490
    Send-VowKey 74 334
    Send-VowKey 69
    Get-VowCapture 'combat'
    Send-VowKey 27
    if(!$upgrade){Test-VowPauseCamera}
    Get-VowCapture 'pause'
    Send-VowKey 38
    Send-VowKey 13  # Save & Leave
    Start-Sleep -Milliseconds 490
    Get-VowCapture 'saved'
    if((Get-Item -LiteralPath $slot).Length -lt 100){throw 'Checkpoint not written'}
    $fileBefore=(Get-FileHash -LiteralPath $slot).Hash
    Stop-VowSession
    if($upgrade){
        $exe=Join-Path $game 'bin\AshenVow.exe'
        $shots=Join-Path $game 'screenshots'
        $to=(Get-Item -LiteralPath $exe).VersionInfo.ProductVersion
        if([version]$to -le [version]$from){throw "No upgrade from $from to $to"}
        "Reopening $from checkpoint with $to"
    }
    Test-VowStudio
    Start-VowSession
    Wait-VowTitle 'reopened'
    if((Get-FileHash -LiteralPath $slot).Hash -ne $fileBefore){throw 'Unexpected change loading checkpoint'}
    Test-VowBook
    if((Get-FileHash -LiteralPath $slot).Hash -ne $fileBefore){throw 'Bestiary altered the saved descent'}
    # Enter the real Practice floor while a checkpoint is present. The
    # hidden test window places the cursor to the hero's right.
    Send-VowKey 40
    Send-VowKey 40
    Send-VowKey 13
    Send-VowKey 39
    Send-VowKey 114  # F3
    Start-Sleep -Milliseconds 420
    Get-VowCapture 'practice'
    Send-VowKey 70   # F locks the current heading.
    foreach($code in 17,65,83){
        if(![VowTestWindow]::Send($proc.Id,256,$code)){throw 'Practice walk input unavailable'}
    }
    Start-Sleep -Milliseconds 495
    Get-VowCapture 'backstep'
    foreach($code in 17,83){
        if(![VowTestWindow]::Send($proc.Id,257,$code)){throw 'Practice walk input stuck'}
    }
    if(![VowTestWindow]::Send($proc.Id,256,9)){throw 'Slow practice input unavailable'}
    Send-VowKey 32
    Get-VowCapture 'slow-dodge'
    foreach($code in 9,65){
        if(![VowTestWindow]::Send($proc.Id,257,$code)){throw 'Slow practice input stuck'}
    }
    Send-VowKey 51
    Send-VowKey 113
    Get-VowCapture 'practice-photo'
    Send-VowKey 113
    Send-VowKey 27
    Get-VowCapture 'back-in-armory'
    Send-VowKey 27
    Send-VowKey 38
    Send-VowKey 38
    Wait-VowTitle 'after-practice'
    if((Get-FileHash -LiteralPath $slot).Hash -ne $fileBefore){throw 'Practice altered the saved descent'}
    Send-VowKey 13
    Start-Sleep -Milliseconds 480
    Get-VowCapture 'continued'
    if($upgrade){
        Send-VowKey 113
        Send-VowKey 73
        Send-VowKey 70
        Get-VowCapture 'hero'
        Send-VowKey 113
    }
    Send-VowKey 9
    Get-VowCapture 'build'
    Send-VowKey 71  # G opens the collection from the journal
    Get-VowCapture 'powers'
    Send-VowKey 27
    Send-VowKey 9
    $until=$watch.Elapsed.TotalSeconds+90
    while((Get-Item -LiteralPath $slot).Length -gt 16){
        if($proc.HasExited -or $watch.Elapsed.TotalSeconds -gt $until){throw 'No result on idle'}
        Start-Sleep -Milliseconds 193
    }
    Start-Sleep -Milliseconds 1510
    Get-VowCapture 'defeat'
    Send-VowKey 82  # R starts a new run from Game Over
    Start-Sleep -Milliseconds 709
    Get-VowCapture 'next'
    if((Get-Item -LiteralPath $slot).Length -lt 100){throw 'No new run after R'}
    Stop-VowSession
    'Normal save, close, reopen, game over and restart passed.'
    "Review the captured frames in $test"
}finally{
    Stop-VowSession
}
