# For 4 KEEP TESTING.bat: takes in every update.zip that arrives in the game's folder and runs Tools\test_plan.txt, until midnight.
$Game = Split-Path $PSScriptRoot; $Zip = "$Game\update.zip"; $Logs = "$Game\Saved\Workflow"; $End = (Get-Date).Date.AddDays(1)
New-Item -ItemType Directory -Force $Logs | Out-Null; Set-Location $Game
Write-Host "Waiting for updates until midnight. Close this window to stop." -ForegroundColor Cyan
while ((Get-Date) -lt $End) {
    if (-not (Test-Path $Zip)) { Start-Sleep 5; continue }
    if (Get-Process UnrealEditor -ErrorAction SilentlyContinue) { Write-Host 'Unreal is open. Waiting until it is closed.'; Start-Sleep 30; continue }
    $size = (Get-Item $Zip).Length; Start-Sleep 3; if ($size -eq 0 -or (Get-Item $Zip).Length -ne $size) { continue } # still arriving
    & tar -xmf $Zip; # m: new files count as new, or the compiler thinks it has them already
     if ($LASTEXITCODE) { "STARTED $(Get-Date -Format s)", 'update.zip could not be unpacked', "FINISHED $(Get-Date -Format s)" | Set-Content "$Logs\report.txt"; Remove-Item $Zip; continue }
    Remove-Item $Zip
    & powershell -NoProfile -ExecutionPolicy Bypass -File "$PSScriptRoot\test_all.ps1"
    Write-Host "`nDone. Waiting for the next update." -ForegroundColor Cyan
}
