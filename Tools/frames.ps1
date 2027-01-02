# One door to every step of the map workflow. See Docs/3_TEST.md.
#   Tools\frames compile            build the C++ code
#   Tools\frames look               import new models and sounds from ArtSource
#   Tools\frames people             copies Epic's Manny and Quinn out of this Unreal into the project, for the soldiers
#   Tools\frames cloth              builds the coat's cloth graph, after look
#   Tools\frames kit                bring new kit pieces and signs into Unreal
#   Tools\frames new   MyMap        start a new map script from Low Tide
#   Tools\frames build MyMap        build the map from its script (the old map file is kept in Saved\MapBackups)
#   Tools\frames check MyMap        measure routes, spawns and sight lines
#   Tools\frames play  MyMap [-East] a short match without a window: crashes, frame rate, two pictures
#                       [-Graphics 0] level 0 to 2   [-Width 2560] picture size   [-Try "r.X=1;r.Y=2"] more settings
#                       [-Sneak] the player goes from cover to cover instead, also with film -Eyes. [-Hang] hangs on walls and swings with both hooks. [-Cover] is thrown at walls and takes cover
#                       The player runs, hops, grapples and shoots by himself. [-Still] he stands
#   Tools\frames film  MyMap        pictures along the camera path in Tools\film\MyMap.txt, upright for shorts, in Saved\Film\MyMap. [-Eyes] instead through the eyes of the player, who plays by himself. [-Falls] soldiers knocked over and getting up. [-Menu] the frame screen
#   Tools\frames tour               every map on the Maps page in one session
#   Tools\frames open  MyMap        play it yourself
#   Tools\frames package           the finished game without the editor, in Saved\Package. Takes a while the first time
#                       Tools\frames play MyMap -Packaged   the same match in the finished game
# Unreal is looked for in the usual places. Set UE_ROOT to its folder if it is somewhere else.
param([Parameter(Mandatory)][ValidateSet('compile','look','kit','people','cloth','new','build','check','play','film','tour','open','package')][string]$Do, [string]$Map, [switch]$East, [int]$Seconds = 35, [int]$Graphics = -1, [string]$Try = "", [int]$Width = 1920, [switch]$Stats, [switch]$Packaged, [switch]$Still, [switch]$Eyes, [switch]$Falls, [switch]$Sneak, [switch]$Hang, [switch]$Cover, [switch]$Menu)
$Game = Split-Path $PSScriptRoot; $Project = "$Game\Frames.uproject"; $Kit = "$Game\ArtSource\ArenaKit"; $Logs = "$Game\Saved\Workflow"
New-Item -ItemType Directory -Force $Logs | Out-Null
function Stop-Here($Text) { Write-Host $Text -ForegroundColor Red; exit 1 }

$Engine = @($env:UE_ROOT) + (5.9, 5.8 | ForEach-Object { "$env:USERPROFILE\Epic Games\UE_$_"; "$env:ProgramFiles\Epic Games\UE_$_" }) | Where-Object { $_ -and (Test-Path "$_\Engine\Build\BatchFiles\Build.bat") } | Select-Object -First 1
if (-not $Engine -and $Do -ne 'new') { Stop-Here 'Could not find Unreal 5.9 or 5.8. Set UE_ROOT to its folder.' }
$Editor = "$Engine\Engine\Binaries\Win64\UnrealEditor.exe"
if ($Do -ne 'new' -and (Get-Process UnrealEditor -ErrorAction SilentlyContinue)) { Stop-Here 'Unreal is open. Save your work, close it, then run this again.' }

# LowTide -> L_LowTide -> build_map_low_tide.py
if ($Do -in 'new', 'build', 'check', 'play', 'film', 'open') {
    if ($Map -notmatch '^(L_)?[A-Z][A-Za-z0-9]*$') { Stop-Here 'Give the map a name like LowTide: letters and digits, starting with a capital.' }
    $Short = $Map -creplace '^L_', ''; $Level = "L_$Short"; $File = "$Game\Content\ArenaKit\Maps\$Level.umap"
    $Script = if ($Short -eq 'DeadAir') { "$Kit\build_level.py" } else { "$Kit\build_map_$(($Short -creplace '(?<=[a-z0-9])(?=[A-Z])', '_').ToLower()).py" }
    if ($Do -in 'check', 'play', 'film', 'open' -and -not (Test-Path $File)) { Stop-Here "There is no $Level yet. Build it first." }
}

function Invoke-InUnreal([string]$Python, [int]$Limit) {
    $out = "$Logs\$Do-$Level.txt"; Remove-Item $out -ErrorAction SilentlyContinue
    $env:FRAMES_SCRIPT = $Python; $env:FRAMES_OUT = $out; $env:FRAMES_MAP = $Level; $env:FRAMES_LOAD = if ($Do -eq 'check') { "/Game/ArenaKit/Maps/$Level" } else { '' }; $env:UE_PYTHONPATH = $PSScriptRoot  # by name: Unreal cuts a script path at a space
    $p = Start-Process $Editor -ArgumentList "`"$Project`" -RenderOffscreen -unattended -nosplash -nosound `"-ExecCmds=py import run_in_unreal`" `"-abslog=$Logs\$Do-$Level.log`"" -PassThru
    $w = [Diagnostics.Stopwatch]::StartNew()
    while (-not $p.HasExited -and -not (Test-Path $out) -and $w.Elapsed.TotalSeconds -lt $Limit) { Start-Sleep -Milliseconds 500 }
    if (-not $p.WaitForExit(20000)) { Stop-Process -Id $p.Id -Force -Confirm:$false }
    if (-not (Test-Path $out)) { Stop-Here "No answer from Unreal. See $Logs\$Do-$Level.log" }
    Get-Content $out -Encoding UTF8
    if ((Get-Content $out -Tail 1) -ne 'DONE') { Stop-Here "The script failed. See above." }
}

$Height = [int]($Width * 9 / 16)
function Start-Match([string]$Level, [string]$Vars, [string]$Until, [int]$Limit) {
    $name = if ($Level) { $Level } else { 'all' }; $log = "$Logs\$Do-$name.log"; Remove-Item $log -ErrorAction SilentlyContinue
    $where = if ($Level) { "/Game/ArenaKit/Maps/$Level" } else { '' }
    $exe, $first = if ($Packaged) { "$Game\Saved\Package\Windows\Frames\Binaries\Win64\Frames.exe"; '' } else { $Editor; "`"$Project`"" }
    $p = Start-Process $exe -ArgumentList "$first $where -game -RenderOffscreen -unattended -nosplash -nosound -ResX=$Width -ResY=$Height -ForceRes `"-dpcvars=bl.AutoStart=1,$Vars`" `"-abslog=$log`"" -PassThru
    $w = [Diagnostics.Stopwatch]::StartNew(); $seen = $null; $done = $false; $smi = (Get-Command nvidia-smi -ErrorAction SilentlyContinue).Source; $look = 0
    while (-not $p.HasExited -and $w.Elapsed.TotalSeconds -lt $Limit -and -not $done) {
        Start-Sleep -Milliseconds 500
        if ($smi -and ++$look % 6 -eq 0 -and [int](& $smi --query-gpu=temperature.gpu --format=csv,noheader,nounits | Select-Object -First 1) -ge 83) { 'Stopped: the graphics card reached 83 degrees.'; break }
        if ($Until) { $done = (Test-Path $log) -and (Select-String $log -Pattern $Until -Quiet) }
        elseif ($seen) { $done = ($w.Elapsed.TotalSeconds - $seen) -ge $Seconds }
        elseif ((Test-Path $log) -and (Select-String $log -Pattern 'BOTLOG fps' -Quiet)) { $seen = $w.Elapsed.TotalSeconds }
    }
    $crashed = $p.HasExited; if (-not $crashed) { Stop-Process -Id $p.Id -Force -Confirm:$false }
    Start-Sleep 1; $fps = Select-String $log -Pattern 'BOTLOG fps (\d+)' | ForEach-Object { $_.Matches[0].Groups[1].Value }
    Select-String $log -Pattern 'BOTLOG map test|BOTLOG match over|BOTLOG (fall|hang|hook|let go|cover)|BOTLOG (soldier|no animation|Manny|coat)|Fatal error|Ensure condition' | ForEach-Object { $_.Line -replace '^(\[.*?\])+', '' } | ForEach-Object { $_.Substring(0, [Math]::Min(150, $_.Length)) }
    "crashed: $crashed   finished: $done   frames per second: $($fps -join ' ')"
    Select-String $log -Pattern 'BOTLOG (fps|me)' | Select-Object -Last 6 | ForEach-Object { $_.Line -replace '^(\[.*?\])+', '' }
    if ($Stats) { Select-String $log -Pattern 'LogStats|LogRHI' | ForEach-Object { $_.Line -replace '^(\[.*?\])+', '' } | Set-Content "$Logs\stats-$name.txt" -Encoding UTF8 }
    if ($crashed -or -not $done) { Stop-Here "Something went wrong. See $log" }
}

# Automatic matches count as matches. The player's career is put back afterwards
function Invoke-WithoutSaving([scriptblock]$Run) {
    $save = "$Game\Saved\SaveGames"; $keep = "$Logs\career"; $had = Test-Path $save
    Remove-Item $keep -Recurse -ErrorAction SilentlyContinue; if ($had) { Copy-Item $save $keep -Recurse }
    try { & $Run } finally { if ($had) { Copy-Item "$keep\*" $save -Force } else { Remove-Item "$save\Frames*.sav" -ErrorAction SilentlyContinue } }
}

switch ($Do) {
    'compile' {
        & "$Engine\Engine\Build\BatchFiles\Build.bat" FramesEditor Win64 Development "-Project=$Project" -WaitMutex > "$Logs\compile.log"
        if ($LASTEXITCODE) { Select-String "$Logs\compile.log" -Pattern 'error' | Select-Object -First 15 | ForEach-Object Line; Stop-Here 'The build failed.' }
        'The code is built.'
    }
    'new' {
        if ((Test-Path $Script) -or (Test-Path $File)) { Stop-Here "$Level already exists. Choose another name." }
        $text = [IO.File]::ReadAllText("$Kit\build_map_low_tide.py").Replace('L_LowTide', $Level).Replace('LOW TIDE', $Short.ToUpper())
        [IO.File]::WriteAllText($Script, $text, (New-Object Text.UTF8Encoding $false))
        "Made $Script. Change it, then: Tools\frames build $Short"
    }
    'build' {
        if (-not (Test-Path $Script)) { Stop-Here "There is no $Script. Start one with: Tools\frames new $Short" }
        if (Test-Path $File) { New-Item -ItemType Directory -Force "$Game\Saved\MapBackups" | Out-Null; $copy = "$Game\Saved\MapBackups\$Level $(Get-Date -Format 'yyyy-MM-dd HH-mm-ss').umap"; Copy-Item $File $copy; "The map as it was: $copy" }
        Invoke-InUnreal $Script 300
    }
    'look' { $Level = 'all'; Invoke-InUnreal "$PSScriptRoot\build_look.py" 900 }
    'kit' { $Level = 'all'; Invoke-InUnreal "$PSScriptRoot\add_kit.py" 1200 }
    'people' {
        $from = "$Engine\Templates\TemplateResources\High\Characters\Content\Mannequins"; $to = "$Game\Content\Characters\Mannequins"
        if (-not (Test-Path $from)) { Stop-Here "This Unreal has no $from" }
        foreach ($part in 'Meshes', 'Materials', 'Textures', 'Rigs', 'Anims\Rifle', 'Anims\Death') { New-Item -ItemType Directory -Force "$to\$part" | Out-Null; Copy-Item "$from\$part\*" "$to\$part" -Recurse -Force }
        $Level = 'all'; Invoke-InUnreal "$PSScriptRoot\bring_people.py" 900
    }
    'cloth' { $Level = 'all'; Invoke-InUnreal "$PSScriptRoot\make_cloth.py" 600 }
    'check' { Invoke-InUnreal "$PSScriptRoot\check_map.py" 300 }
    'play' {
        Invoke-WithoutSaving { Start-Match $Level "bl.Side=$([int]$East.IsPresent),bl.Graphics=$Graphics,bl.Try=$Try,bl.Stats=$([int]$Stats.IsPresent),bl.AutoPlay=$(if ($Cover) { 4 } elseif ($Hang) { 3 } elseif ($Sneak) { 2 } else { [int](-not $Still) })" '' ($Seconds + 200) }
        foreach ($shot in 'menu', 'match') { Copy-Item "$Game\Saved\Screenshots\WindowsEditor\ak_$shot.png" "$Logs\$Level-$shot.png" -Force -ErrorAction SilentlyContinue }
        "Pictures: $Logs\$Level-menu.png and $Level-match.png"
    }
    'film' {
        if (-not ($Eyes -or $Falls -or $Menu)) { Copy-Item "$PSScriptRoot\film\$Short.txt" "$Logs\film.txt" -Force }; if ($Menu -or $Hang -or $Cover) { $Height = 1080 } else { $Width = 1080; $Height = 1920 }; $shots = "$Game\Saved\Screenshots\WindowsEditor"
        Remove-Item "$shots\ak_photo_*.png" -ErrorAction SilentlyContinue
        Invoke-WithoutSaving { Start-Match $Level $(if ($Eyes) { "bl.PhotoTour=eyes,bl.AutoPlay=$(if ($Cover) { 4 } elseif ($Hang) { 3 } elseif ($Sneak) { 2 } else { 1 }),bl.Graphics=2" } elseif ($Falls) { 'bl.PhotoTour=falls,bl.Graphics=2' } elseif ($Menu) { 'bl.PhotoTour=menu,bl.AutoStart=0,bl.Graphics=2' } else { 'bl.PhotoTour=film,bl.Graphics=2' }) 'photo tour done' 900 }
        $to = "$Game\Saved\Film\$Short$(if ($Cover) { 'Cover' } elseif ($Hang) { 'Hang' } elseif ($Sneak) { 'Sneak' } elseif ($Eyes) { 'Eyes' } elseif ($Falls) { 'Falls' } elseif ($Menu) { 'Menu' })"; New-Item -ItemType Directory -Force $to | Out-Null; Move-Item "$shots\ak_photo_*.png" $to -Force; "Pictures: $((Get-ChildItem $to).Count) in $to"
    }
    'tour' { Invoke-WithoutSaving { Start-Match '' 'bl.MapTest=1' 'map test done' 300 } }
    'package' {
        $Level = 'all'; Invoke-InUnreal "$PSScriptRoot\build_look.py" 900; Invoke-InUnreal "$PSScriptRoot\make_cloth.py" 600  # with the latest models
        & "$Engine\Engine\Build\BatchFiles\RunUAT.bat" BuildCookRun "-project=$Project" -noP4 -platform=Win64 -clientconfig=Development -build -cook -stage -pak -iostore -compressed -archive "-archivedirectory=$Game\Saved\Package" -unattended -utf8output > "$Logs\package.log"
        $bad = $LASTEXITCODE; Select-String "$Logs\package.log" -Pattern 'Error:|requires|BUILD |Target package' | Select-Object -Last 14 | ForEach-Object { $_.Line.Substring(0, [Math]::Min(220, $_.Line.Length)) }
        if ($bad) { Stop-Here 'Packaging failed. See Saved\Workflow\package.log' }
        "Finished game: $([Math]::Round((Get-ChildItem "$Game\Saved\Package" -Recurse -File | Measure-Object Length -Sum).Sum / 1MB)) MB in Saved\Package\Windows. Start Frames.exe."
    }
    'open' { Start-Process $Editor -ArgumentList "`"$Project`" /Game/ArenaKit/Maps/$Level -game -windowed -ResX=1600 -ResY=900"; "Opening $Level." }
}
