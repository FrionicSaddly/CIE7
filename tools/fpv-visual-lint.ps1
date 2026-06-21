$ErrorActionPreference = "Stop"

$root = "c:\Users\frionic\Desktop\Arma_Gear_Export\GRAY_MOD\CIE7\WorkbenchProject_DroneControl"
$targets = @(
  "Prefabs\Drones\CIE7_Test\CIE7_DC_TestDrone_Light.et",
  "Prefabs\Drones\CIE7_Test\CIE7_DC_TestDrone_Heavy.et",
  "Prefabs\Test\CIE7_DC_Test_FPV_Controller.et",
  "Prefabs\Test\CIE7_DC_Test_FPV_Goggles.et"
)

$errors = New-Object System.Collections.Generic.List[string]
$forbidden = @(
  "ArsenalBox",
  "GeneratorAirfield",
  "SupplyCrate",
  "AmmoBox"
)

foreach ($rel in $targets) {
  $path = Join-Path $root $rel
  if (-not (Test-Path $path)) {
    $errors.Add("Missing visual test prefab: $rel")
    continue
  }

  $bytes = [IO.File]::ReadAllBytes($path)
  if ($bytes.Length -ge 3 -and $bytes[0] -eq 239 -and $bytes[1] -eq 187 -and $bytes[2] -eq 191) {
    $errors.Add("UTF-8 BOM in $rel")
    continue
  }

  $txt = [IO.File]::ReadAllText($path)
  if ($txt -match 'MeshObject\s+"[^"]+"\s*\{\s*Object\s+""') {
    $errors.Add("Empty MeshObject.Object in $rel")
  }
  foreach ($bad in $forbidden) {
    if ($txt -match [regex]::Escape($bad)) {
      $errors.Add("Forbidden placeholder '$bad' in $rel")
    }
  }
}

if ($errors.Count -gt 0) {
  $errors | ForEach-Object { Write-Host "VISUAL_LINT_FAIL $_" }
  exit 1
}

Write-Host "VISUAL_LINT_PASS"
exit 0
