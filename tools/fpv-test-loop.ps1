param(
  [int]$MaxIterations = 5,
  [int]$TimeoutSeconds = 45,
  [int]$DelaySeconds = 2
)

$ErrorActionPreference = "Stop"

$root = "c:\Users\frionic\Desktop\Arma_Gear_Export\GRAY_MOD\CIE7"
$runner = Join-Path $root "tools\test-cie7-fpv.ps1"
$visualLint = Join-Path $root "tools\fpv-visual-lint.ps1"
$resultPath = Join-Path $root "test-results\fpv-test-result.json"

if (-not (Test-Path $runner)) {
  throw "FPV test runner missing: $runner"
}

for ($i = 1; $i -le $MaxIterations; $i++) {
  Write-Host "[FPV-LOOP] iteration $i / $MaxIterations"

  if (Test-Path $visualLint) {
    & powershell -ExecutionPolicy Bypass -File $visualLint
    if ($LASTEXITCODE -ne 0) {
      Write-Host "[FPV-LOOP] visual lint failed"
      exit 1
    }
  }

  & powershell -ExecutionPolicy Bypass -File $runner -TimeoutSeconds $TimeoutSeconds
  $exitCode = $LASTEXITCODE

  if (-not (Test-Path $resultPath)) {
    Write-Host "[FPV-LOOP] no result JSON produced"
    exit 1
  }

  $result = Get-Content $resultPath -Raw | ConvertFrom-Json
  Write-Host "[FPV-LOOP] status=$($result.status) reason=$($result.reason)"

  if ($result.status -eq "PASS_SCRIPT" -or $result.status -eq "PASS_SCRIPT_RENDER_CRASH") {
    Write-Host "[FPV-LOOP] target reached"
    exit 0
  }

  if ($result.status -eq "FAIL" -or $result.status -eq "FAIL_EXTERNAL") {
    Write-Host "[FPV-LOOP] stopping on failure"
    exit 1
  }

  Start-Sleep -Seconds $DelaySeconds
}

Write-Host "[FPV-LOOP] max iterations reached without pass"
exit 1
