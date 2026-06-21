param(
  [string]$ProjectRoot = "c:\Users\frionic\Desktop\Arma_Gear_Export\GRAY_MOD\CIE7\WorkbenchProject_DroneControl",
  [string]$OutputRoot = "c:\Users\frionic\Desktop\Arma_Gear_Export\GRAY_MOD\CIE7\test-results",
  [int]$TimeoutSeconds = 90,
  [switch]$KeepWorkbenchOpen
)

$ErrorActionPreference = "Stop"

function New-Result {
  param(
    [string]$Status,
    [string]$Reason,
    [string]$LogDir = "",
    [array]$ScriptErrors = @(),
    [array]$ProjectErrors = @(),
    [array]$Warnings = @()
  )

  [pscustomobject]@{
    status = $Status
    reason = $Reason
    logDir = $LogDir
    scriptErrors = $ScriptErrors
    projectErrors = $ProjectErrors
    warnings = $Warnings
    timestamp = (Get-Date).ToString("o")
  }
}

function Save-Result {
  param([object]$Result)
  if (-not (Test-Path $OutputRoot)) {
    New-Item -ItemType Directory -Path $OutputRoot -Force | Out-Null
  }
  $path = Join-Path $OutputRoot "fpv-test-result.json"
  $Result | ConvertTo-Json -Depth 8 | Set-Content -Path $path -Encoding UTF8
  $Result | ConvertTo-Json -Depth 8
}

function Ensure-DependencyLinks {
  $wbAddons = "C:\Users\frionic\Documents\My Games\ArmaReforgerWorkbench\addons"
  if (-not (Test-Path $wbAddons)) {
    New-Item -ItemType Directory -Path $wbAddons -Force | Out-Null
  }

  $wanted = @(
    @{ Name = "core_5614BBCCBB55ED1C"; Target = "C:\Program Files (x86)\Steam\steamapps\common\Arma Reforger\addons\core" },
    @{ Name = "ArmaReforger_58D0FB3206B6F859"; Target = "C:\Program Files (x86)\Steam\steamapps\common\Arma Reforger\addons\data" }
  )

  foreach ($w in $wanted) {
    $path = Join-Path $wbAddons $w.Name
    if (-not (Test-Path $w.Target)) {
      throw "Missing dependency target: $($w.Target)"
    }
    if (-not (Test-Path $path)) {
      New-Item -ItemType Junction -Path $path -Target $w.Target | Out-Null
    }
  }

  # Do not remove any extra Workbench addon folders here. Some Windows builds
  # traverse junction targets on Remove-Item and can hang the test runner.
  # Dependency isolation is enforced by addon.gproj, not by mutating this folder.
}

function Stop-Workbench {
  Get-Process -ErrorAction SilentlyContinue |
    Where-Object { $_.ProcessName -eq "ArmaReforgerWorkbenchSteamDiag" } |
    Stop-Process -Force -ErrorAction SilentlyContinue
}

function Stop-TestProcess {
  param($Process)
  try {
    if ($Process) {
      Start-Process -FilePath "cmd.exe" -ArgumentList "/c taskkill /PID $($Process.Id) /F >nul 2>nul" -WindowStyle Hidden | Out-Null
    }
  } catch {
    # If the process already died, that's fine for the runner.
  }
}

function Get-LatestLogDir {
  param([datetime]$NotBefore = [datetime]::MinValue)
  $logRoot = "C:\Users\frionic\Documents\My Games\ArmaReforgerWorkbench\logs"
  if (-not (Test-Path $logRoot)) { return $null }
  Get-ChildItem $logRoot -Directory |
    Where-Object { $_.LastWriteTime -ge $NotBefore } |
    Sort-Object LastWriteTime -Descending |
    Select-Object -First 1
}

function Test-StaticProject {
  $required = @(
    "addon.gproj",
    "Configs\DroneControl\CIE7_DC_FPVControlSettings.conf",
    "Scripts\Game\DroneControl\FPV\CIE7_DC_FPVTypes.c",
    "Scripts\Game\DroneControl\FPV\CIE7_DC_FPVControlSettings.c",
    "Scripts\Game\DroneControl\FPV\CIE7_DC_FPVSession.c",
    "Scripts\Game\DroneControl\FPV\CIE7_DC_FPVSessionManager.c",
    "Scripts\Game\DroneControl\FPV\CIE7_DC_FPVDroneComponent.c",
    "Scripts\Game\DroneControl\FPV\CIE7_DC_FPVControllerComponent.c",
    "Scripts\Game\DroneControl\FPV\CIE7_DC_FPVGogglesComponent.c",
    "Scripts\Game\DroneControl\FPV\CIE7_DC_FPVConnectAction.c",
    "Scripts\Game\DroneControl\FPV\CIE7_DC_FPVDisconnectAction.c",
    "Scripts\Game\DroneControl\FPV\CIE7_DC_FPVPlayerControllerHook.c"
  )
  $missing = @()
  foreach ($r in $required) {
    if (-not (Test-Path (Join-Path $ProjectRoot $r))) {
      $missing += $r
    }
  }
  if ($missing.Count -gt 0) {
    throw "Missing required files: $($missing -join ', ')"
  }

  $scripts = Get-ChildItem (Join-Path $ProjectRoot "Scripts") -Recurse -Filter "*.c"
  foreach ($f in $scripts) {
    $txt = [IO.File]::ReadAllText($f.FullName)
    $open = ([regex]::Matches($txt, "\{")).Count
    $close = ([regex]::Matches($txt, "\}")).Count
    if ($open -ne $close) {
      throw "Brace mismatch: $($f.FullName) open=$open close=$close"
    }
  }
}

function Read-LogLines {
  param([string]$Path)
  if (-not (Test-Path $Path)) { return @() }
  try {
    $fs = [System.IO.File]::Open($Path, [System.IO.FileMode]::Open, [System.IO.FileAccess]::Read, [System.IO.FileShare]::ReadWrite)
    try {
      $sr = New-Object System.IO.StreamReader($fs, [System.Text.Encoding]::UTF8, $true)
      try {
        $text = $sr.ReadToEnd()
      } finally {
        $sr.Dispose()
      }
    } finally {
      $fs.Dispose()
    }
    if ([string]::IsNullOrWhiteSpace($text)) { return @() }
    return $text -split "`r?`n"
  } catch {
    return @()
  }
}

function Analyze-Logs {
  param([string]$LogDir)

  $scriptLog = Join-Path $LogDir "script.log"
  $errorLog = Join-Path $LogDir "error.log"
  $consoleLog = Join-Path $LogDir "console.log"

  $scriptLines = Read-LogLines $scriptLog
  $errorLines = Read-LogLines $errorLog
  $consoleLines = Read-LogLines $consoleLog

  $scriptErrors = @($scriptLines | Where-Object { $_ -match "SCRIPT\s+\(E\)|Can't compile|Undefined function|Syntax error|Broken expression|Unknown type|Can't find class" })
  $ourErrors = @($scriptErrors | Where-Object { $_ -match "DroneControl|CIE7_DC|CIE7DroneControl" })
  $projectErrors = @($errorLines | Where-Object { $_ -match "Wrong GUID|ENGINE\s+\(E\)|RESOURCES\s+\(E\)|CIE7DroneControl" })
  $renderCrash = @($consoleLines + $errorLines | Where-Object { $_ -match "DXGI_ERROR_DEVICE_HUNG|Device removed|Invalid copy queue fence|ENGINE\s+\(F\): Crashed" })
  $gameLoaded = @($scriptLines | Where-Object { $_ -match "Module:\s+Game;\s+loaded" })

  if ($ourErrors.Count -gt 0) {
    return New-Result "FAIL" "CIE7 FPV script compile errors" $LogDir $ourErrors $projectErrors @()
  }
  if ($scriptErrors.Count -gt 0) {
    return New-Result "FAIL_EXTERNAL" "External/vanilla script errors; no CIE7 FPV compile errors found" $LogDir $scriptErrors $projectErrors @()
  }
  if ($gameLoaded.Count -gt 0) {
    if ($renderCrash.Count -gt 0) {
      return New-Result "PASS_SCRIPT_RENDER_CRASH" "CIE7 scripts compiled; Workbench later crashed in GPU/render" $LogDir @() $projectErrors $renderCrash
    }
    return New-Result "PASS_SCRIPT" "CIE7 scripts compiled and Game module loaded" $LogDir @() $projectErrors @()
  }

  return New-Result "UNKNOWN" "No compile verdict detected before timeout" $LogDir $scriptErrors $projectErrors $renderCrash
}

try {
  $runStartedAt = Get-Date
  Write-Host "[FPV-TEST] static preflight"
  Test-StaticProject
  Write-Host "[FPV-TEST] dependency links"
  Ensure-DependencyLinks
  Write-Host "[FPV-TEST] stopping stale Workbench"
  Stop-Workbench

  $exe = "C:\Program Files (x86)\Steam\steamapps\common\Arma Reforger Tools\Workbench\ArmaReforgerWorkbenchSteamDiag.exe"
  $gproj = Join-Path $ProjectRoot "addon.gproj"
  $outDir = Join-Path $OutputRoot "wb-build-output"

  $args = @(
    "-wbModule", "ResourceManager",
    "-buildData", "PC",
    $outDir,
    "CIE7DroneControl",
    "-gproj", $gproj,
    "-filterPath", "Scripts/Game/DroneControl/FPV"
  )

  Write-Host "[FPV-TEST] starting Workbench ResourceManager"
  $psi = New-Object System.Diagnostics.ProcessStartInfo
  $psi.FileName = $exe
  $psi.UseShellExecute = $false
  $psi.CreateNoWindow = $true
  $psi.Arguments = ($args | ForEach-Object {
    if ($_ -match '\s') { '"' + ($_ -replace '"', '\"') + '"' } else { $_ }
  }) -join " "
  $p = [System.Diagnostics.Process]::Start($psi)
  Write-Host "[FPV-TEST] Workbench PID $($p.Id)"
  $deadline = (Get-Date).AddSeconds($TimeoutSeconds)
  $lastLog = $null
  $lastDebugAt = Get-Date

  while ((Get-Date) -lt $deadline) {
    Start-Sleep -Milliseconds 500
    $latest = Get-LatestLogDir -NotBefore $runStartedAt
    if ($latest) {
      $lastLog = $latest.FullName
      $analysis = Analyze-Logs $lastLog
      if (((Get-Date) - $lastDebugAt).TotalSeconds -ge 2) {
        Write-Host "[FPV-TEST] verdict probe: $($analysis.status) :: $($analysis.reason)"
        Write-Host "[FPV-TEST] log: $lastLog"
        $lastDebugAt = Get-Date
      }
      if ($analysis.status -eq "FAIL" -or $analysis.status -eq "FAIL_EXTERNAL") {
        Save-Result $analysis
        if (-not $KeepWorkbenchOpen) { Stop-TestProcess $p }
        exit 1
      }
      if ($analysis.status -eq "PASS_SCRIPT" -or $analysis.status -eq "PASS_SCRIPT_RENDER_CRASH") {
        Save-Result $analysis
        if (-not $KeepWorkbenchOpen) {
          Start-Process -FilePath "cmd.exe" -ArgumentList "/c taskkill /PID $($p.Id) /F >nul 2>nul" -WindowStyle Hidden | Out-Null
        }
        exit 0
      }
    }
  }

  if ($lastLog) {
    $analysis = Analyze-Logs $lastLog
    Save-Result $analysis
    if (-not $KeepWorkbenchOpen) { Stop-TestProcess $p }
    if ($analysis.status -like "PASS*") { exit 0 }
    exit 1
  }

  Save-Result (New-Result "FAIL" "Workbench did not produce a log directory")
  if (-not $KeepWorkbenchOpen) { Stop-TestProcess $p }
  exit 1
}
catch {
  $msg = $_.Exception.Message
  if ($_.ScriptStackTrace) {
    $msg = $msg + "`n" + $_.ScriptStackTrace
  }
  Save-Result (New-Result "FAIL" $msg)
  exit 1
}
