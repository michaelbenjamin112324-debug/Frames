# Everything in one go, for TEST ON THIS PC.bat. Reads Tools\test_plan.txt: one line per step, such as "build DryDock".
# The report is written step by step, so it can be read while the test runs.
$Game = Split-Path $PSScriptRoot; $Logs = "$Game\Saved\Workflow"; $Report = "$Logs\report.txt"
New-Item -ItemType Directory -Force $Logs | Out-Null
$gpu = (Get-CimInstance Win32_VideoController | ForEach-Object Name) -join ', '; $cpu = (Get-CimInstance Win32_Processor | Select-Object -First 1).Name; $ram = [Math]::Round((Get-CimInstance Win32_ComputerSystem).TotalPhysicalMemory / 1GB)
"STARTED $(Get-Date -Format s)", "PC: $cpu | $gpu | $ram GB" | Set-Content $Report -Encoding UTF8
foreach ($line in Get-Content "$PSScriptRoot\test_plan.txt") {
    $step = $line.Trim(); if (-not $step -or $step.StartsWith('#')) { continue }
    Write-Host "`n$step" -ForegroundColor Cyan; $w = [Diagnostics.Stopwatch]::StartNew()
    $out = & powershell -NoProfile -ExecutionPolicy Bypass -File "$PSScriptRoot\frames.ps1" @($step -split '\s+') 2>&1 | ForEach-Object { "$_" }; $code = $LASTEXITCODE
    $out | Out-Host
    "", "== $step   exit $code   $([Math]::Round($w.Elapsed.TotalSeconds)) s" | Add-Content $Report -Encoding UTF8; $out | Add-Content $Report -Encoding UTF8
    if ($code -and $step -eq 'compile') { break } # nothing else makes sense
}
"", "FINISHED $(Get-Date -Format s)" | Add-Content $Report -Encoding UTF8
