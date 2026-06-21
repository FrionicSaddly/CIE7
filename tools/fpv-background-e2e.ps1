param(
  [int]$WorkbenchTimeoutSeconds = 60
)

$ErrorActionPreference = "Continue"

$root = "c:\Users\frionic\Desktop\Arma_Gear_Export\GRAY_MOD\CIE7"
$project = Join-Path $root "WorkbenchProject_DroneControl"
$shots = Join-Path $root "test-results\fpv-e2e"
$verdictPath = Join-Path $root "test-results\fpv-e2e-verdict.json"
$compileLoop = Join-Path $root "tools\fpv-test-loop.ps1"
$guiTool = Join-Path $root "tools\workbench-gui.ps1"

function Write-Verdict {
  param(
    [string]$Status,
    [string]$Reason,
    [array]$Screenshots = @(),
    [array]$Errors = @(),
    [string]$CompileLog = ""
  )
  $obj = [pscustomobject]@{
    status = $Status
    reason = $Reason
    screenshots = $Screenshots
    errors = $Errors
    compileLog = $CompileLog
    checkedAt = (Get-Date).ToString("o")
  }
  $obj | ConvertTo-Json -Depth 8 | Set-Content $verdictPath -Encoding UTF8
  $obj | ConvertTo-Json -Depth 8
}

function Stop-Workbench {
  Get-Process -ErrorAction SilentlyContinue |
    Where-Object { $_.ProcessName -eq "ArmaReforgerWorkbenchSteamDiag" } |
    Stop-Process -Force -ErrorAction SilentlyContinue
}

function Wait-Workbench {
  param([int]$TimeoutSeconds)
  $deadline = (Get-Date).AddSeconds($TimeoutSeconds)
  while ((Get-Date) -lt $deadline) {
    $p = Get-Process -ErrorAction SilentlyContinue |
      Where-Object { $_.ProcessName -eq "ArmaReforgerWorkbenchSteamDiag" -and $_.MainWindowHandle -ne 0 -and $_.MainWindowTitle -match "CIE7 Drone Control|Workbench" } |
      Sort-Object StartTime -Descending |
      Select-Object -First 1
    if ($p) { return $p }
    Start-Sleep -Milliseconds 500
  }
  return $null
}

function Set-ResourceSearch {
  param([string]$Text)
  Add-Type -AssemblyName UIAutomationClient
  Add-Type -AssemblyName UIAutomationTypes
  $p = Get-Process -ErrorAction SilentlyContinue |
    Where-Object { $_.ProcessName -eq "ArmaReforgerWorkbenchSteamDiag" -and $_.MainWindowHandle -ne 0 } |
    Sort-Object StartTime -Descending |
    Select-Object -First 1
  if (-not $p) { throw "Workbench window not found for UIA search" }
  $rootEl = [System.Windows.Automation.AutomationElement]::FromHandle($p.MainWindowHandle)
  $edits = $rootEl.FindAll(
    [System.Windows.Automation.TreeScope]::Descendants,
    (New-Object System.Windows.Automation.PropertyCondition([System.Windows.Automation.AutomationElement]::ControlTypeProperty, [System.Windows.Automation.ControlType]::Edit))
  )
  if ($edits.Count -lt 1) { throw "Resource Browser search edit not found" }
  $edit = $edits[0]
  $vp = $edit.GetCurrentPattern([System.Windows.Automation.ValuePattern]::Pattern)
  $vp.SetValue($Text)
}

function Shot {
  param([string]$Name)
  $out = Join-Path $shots $Name
  powershell -ExecutionPolicy Bypass -File $guiTool -Action screenshot -Out $out | Out-Null
  return $out
}

try {
  if (-not (Test-Path $shots)) { New-Item -ItemType Directory -Path $shots -Force | Out-Null }
  Get-ChildItem $shots -File -ErrorAction SilentlyContinue | Remove-Item -Force -ErrorAction SilentlyContinue

  Write-Host "[FPV-E2E] compile loop"
  $compileOut = (powershell -ExecutionPolicy Bypass -File $compileLoop -MaxIterations 2 -TimeoutSeconds 45 2>&1 | Out-String)
  if ($LASTEXITCODE -ne 0 -or $compileOut -notmatch "PASS_SCRIPT") {
    Write-Verdict "FAIL" "Compile loop failed" @() @($compileOut) $compileOut
    exit 1
  }

  Stop-Workbench
  $steam = "C:\Program Files (x86)\Steam\steam.exe"
  $gproj = Join-Path $project "addon.gproj"
  Write-Host "[FPV-E2E] launch Workbench"
  if (Test-Path $steam) {
    Start-Process -FilePath $steam -ArgumentList @("-applaunch", "1874910", "-gproj", $gproj) | Out-Null
  } else {
    Start-Process "steam://rungameid/1874910" | Out-Null
  }

  $wb = Wait-Workbench $WorkbenchTimeoutSeconds
  if (-not $wb) {
    Write-Verdict "FAIL" "Workbench window did not appear" @() @("Workbench timeout") $compileOut
    exit 1
  }

  Start-Sleep -Seconds 5
  $screens = New-Object System.Collections.Generic.List[string]
  $screens.Add((Shot "01_project_loaded.png"))

  $queries = @(
    "CIE7_DC_TestDrone_Light.et",
    "CIE7_DC_TestDrone_Heavy.et",
    "CIE7_DC_Test_FPV_Controller.et",
    "CIE7_DC_Test_FPV_Goggles.et"
  )
  $idx = 2
  foreach ($q in $queries) {
    Set-ResourceSearch $q
    Start-Sleep -Seconds 1
    $safe = $q.Replace(".et", "").Replace("CIE7_DC_", "")
    $screens.Add((Shot ("{0:00}_{1}.png" -f $idx, $safe)))
    $idx++
  }

  $latest = Get-ChildItem "C:\Users\frionic\Documents\My Games\ArmaReforgerWorkbench\logs" -Directory |
    Sort-Object LastWriteTime -Descending |
    Select-Object -First 1
  $logErrors = @()
  if ($latest) {
    $console = Join-Path $latest.FullName "console.log"
    if (Test-Path $console) {
      $logErrors = @(Select-String -Path $console -Pattern "SCRIPT    \(E\)|ENGINE    \(F\)|DXGI_ERROR|Could not load the prefab|Unexpected data|null" | ForEach-Object { $_.Line })
    }
  }

  if ($logErrors.Count -gt 0) {
    Write-Verdict "FAIL" "Workbench log contains load/script/runtime errors" $screens.ToArray() $logErrors $compileOut
    exit 1
  }

  Write-Verdict "PASS_READY_FOR_MANUAL_PLAY" "Compile, Workbench launch, and resource-browser screenshots passed. Manual play input is the remaining step." $screens.ToArray() @() $compileOut
  exit 0
}
catch {
  Write-Verdict "FAIL" $_.Exception.Message @() @($_.ScriptStackTrace) ""
  exit 1
}
