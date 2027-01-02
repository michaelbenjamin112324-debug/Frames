# Everything in one go, for 3 TEST ON THIS PC.bat. Reads Tools\test_plan.txt: one line per step, such as "build DryDock".
# The report is written step by step, so it can be read while the test runs.
# Mike works on this PC: everything runs at low priority, building gets half of the processor, a match stops by itself at 83 degrees (frames.ps1).
# After every step that works the graphics card, the PC rests: at least 75 seconds, and until the card is back at 50 degrees (six minutes at most).
$Game = Split-Path $PSScriptRoot; $Logs = "$Game\Saved\Workflow"; $Report = "$Logs\report.txt"; $Heat = "$Logs\heat.txt"
New-Item -ItemType Directory -Force $Logs | Out-Null
$gpu = (Get-CimInstance Win32_VideoController | ForEach-Object Name) -join ', '; $cpu = (Get-CimInstance Win32_Processor | Select-Object -First 1).Name; $ram = [Math]::Round((Get-CimInstance Win32_ComputerSystem).TotalPhysicalMemory / 1GB)
"STARTED $(Get-Date -Format s)", "PC: $cpu | $gpu | $ram GB" | Set-Content $Report -Encoding UTF8
$smi = (Get-Command nvidia-smi -ErrorAction SilentlyContinue).Source
function Get-Heat { if ($smi) { [int](& $smi --query-gpu=temperature.gpu --format=csv,noheader,nounits | Select-Object -First 1) } else { 0 } }
$Me = [Diagnostics.Process]::GetCurrentProcess(); $Me.PriorityClass = 'BelowNormal'; $All = [int64]$Me.ProcessorAffinity # what it starts inherits both
$Half = [int64]([Math]::Pow(2, [Math]::Max(2, [Math]::Floor([Environment]::ProcessorCount / 2))) - 1)
foreach ($line in Get-Content "$PSScriptRoot\test_plan.txt") {
    $step = $line.Trim(); if (-not $step -or $step.StartsWith('#')) { continue }
    $Me.ProcessorAffinity = [IntPtr]$(if ($step -match '^play') { $All } else { $Half }) # only a match is measured, so only a match gets all of it
    Write-Host "`n$step" -ForegroundColor Cyan; $w = [Diagnostics.Stopwatch]::StartNew()
    $watch = if ($smi) { Remove-Item $Heat -ErrorAction SilentlyContinue; Start-Process $smi -ArgumentList '--query-gpu=temperature.gpu,power.draw', '--format=csv,noheader,nounits', '-l', '2' -RedirectStandardOutput $Heat -NoNewWindow -PassThru }
    $out = & powershell -NoProfile -ExecutionPolicy Bypass -File "$PSScriptRoot\frames.ps1" @($step -split '\s+') 2>&1 | ForEach-Object { "$_" }; $code = $LASTEXITCODE
    if ($watch) { Stop-Process -Id $watch.Id -Force -Confirm:$false -ErrorAction SilentlyContinue; Start-Sleep -Milliseconds 300 }
    $most = if ($watch -and (Test-Path $Heat)) { Get-Content $Heat | Where-Object { $_ -match '^\d+' } | ForEach-Object { [int]($_ -split ',')[0] } | Measure-Object -Maximum | ForEach-Object Maximum }
    $out | Out-Host
    "", "== $step   exit $code   $([Math]::Round($w.Elapsed.TotalSeconds)) s   warmest $most C" | Add-Content $Report -Encoding UTF8; $out | Add-Content $Report -Encoding UTF8
    if ($code -and $step -eq 'compile') { break } # nothing else makes sense
    if ($step -notmatch '^(play|film|tour)') { continue }
    $r = [Diagnostics.Stopwatch]::StartNew(); Start-Sleep 75; while ($r.Elapsed.TotalSeconds -lt 360 -and (Get-Heat) -gt 50) { Start-Sleep 5 }
    "rested $([Math]::Round($r.Elapsed.TotalSeconds)) s, now $(Get-Heat) C" | Add-Content $Report -Encoding UTF8
}
"", "FINISHED $(Get-Date -Format s)" | Add-Content $Report -Encoding UTF8
