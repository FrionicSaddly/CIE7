param(
  [int]$DebounceSeconds = 10,
  [int]$HeartbeatMinutes = 15
)

$ErrorActionPreference = "Continue"

$root = "c:\Users\frionic\Desktop\Arma_Gear_Export\GRAY_MOD\CIE7"
$watchRoot = Join-Path $root "WorkbenchProject_DroneControl"
$resultPath = Join-Path $root "test-results\fpv-background-status.json"
$quickHook = Join-Path $root ".cursor\hooks\fpv-quick-check.ps1"
$compileLoop = Join-Path $root "tools\fpv-test-loop.ps1"

function Write-Status {
  param(
    [string]$Status,
    [string]$Reason,
    [string]$Log = "",
    [int]$ExitCode = 0
  )
  $obj = [pscustomobject]@{
    status = $Status
    reason = $Reason
    log = $Log
    exitCode = $ExitCode
    checkedAt = (Get-Date).ToString("o")
  }
  $dir = Split-Path $resultPath -Parent
  if (-not (Test-Path $dir)) { New-Item -ItemType Directory -Path $dir -Force | Out-Null }
  $obj | ConvertTo-Json -Depth 5 | Set-Content $resultPath -Encoding UTF8
  return $obj
}

function Invoke-FPVCheck {
  param([string]$Reason)
  Write-Host "[FPV-BG] check: $Reason"

  $quickOut = ""
  if (Test-Path $quickHook) {
    $quickOut = ("" | powershell -NoProfile -ExecutionPolicy Bypass -File $quickHook 2>&1 | Out-String)
    if ($LASTEXITCODE -ne 0 -or $quickOut -match '"status"\s*:\s*"FAIL"') {
      $status = Write-Status "FAIL_QUICK" "Quick hook failed" $quickOut $LASTEXITCODE
      Write-Host "FPV_BG_FAIL quick $($status.checkedAt)"
      return
    }
  }

  if (-not (Test-Path $compileLoop)) {
    $status = Write-Status "FAIL" "Compile loop script missing" "" 1
    Write-Host "FPV_BG_FAIL missing_loop $($status.checkedAt)"
    return
  }

  $compileOut = (powershell -NoProfile -ExecutionPolicy Bypass -File $compileLoop -MaxIterations 2 -TimeoutSeconds 45 2>&1 | Out-String)
  $code = $LASTEXITCODE
  if ($code -eq 0 -and $compileOut -match "PASS_SCRIPT") {
    $status = Write-Status "PASS" "Quick hook and compile loop passed" $compileOut 0
    Write-Host "[FPV-BG] pass $($status.checkedAt)"
    return
  }

  $status = Write-Status "FAIL_COMPILE" "Compile loop failed" $compileOut $code
  Write-Host "FPV_BG_FAIL compile $($status.checkedAt)"
}

if (-not (Test-Path $watchRoot)) {
  Write-Status "FAIL" "Watch root missing: $watchRoot" "" 1 | Out-Null
  Write-Host "FPV_BG_FAIL missing_watch_root"
  exit 1
}

Invoke-FPVCheck "startup"

$watcher = New-Object System.IO.FileSystemWatcher
$watcher.Path = $watchRoot
$watcher.IncludeSubdirectories = $true
$watcher.EnableRaisingEvents = $true
$watcher.Filter = "*.*"

$lastRun = Get-Date
$pending = $false
$lastHeartbeat = Get-Date

Register-ObjectEvent $watcher Changed -SourceIdentifier FPVChanged | Out-Null
Register-ObjectEvent $watcher Created -SourceIdentifier FPVCreated | Out-Null
Register-ObjectEvent $watcher Deleted -SourceIdentifier FPVDeleted | Out-Null
Register-ObjectEvent $watcher Renamed -SourceIdentifier FPVRenamed | Out-Null

Write-Host "[FPV-BG] watching $watchRoot"
Write-Host "[FPV-BG] no GUI automation; logs in $resultPath"

while ($true) {
  $event = Wait-Event -Timeout 2
  if ($event) {
    Remove-Event -EventIdentifier $event.EventIdentifier -ErrorAction SilentlyContinue
    $pending = $true
  }

  if ($pending -and ((Get-Date) - $lastRun).TotalSeconds -ge $DebounceSeconds) {
    $pending = $false
    $lastRun = Get-Date
    Invoke-FPVCheck "file change"
  }

  if (((Get-Date) - $lastHeartbeat).TotalMinutes -ge $HeartbeatMinutes) {
    $lastHeartbeat = Get-Date
    Invoke-FPVCheck "heartbeat"
  }
}
