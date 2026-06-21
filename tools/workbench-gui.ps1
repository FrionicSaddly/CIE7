param(
  [ValidateSet("screenshot", "click", "key", "type", "focus")]
  [string]$Action = "screenshot",
  [int]$X = 0,
  [int]$Y = 0,
  [string]$Keys = "",
  [string]$Text = "",
  [string]$Out = "c:\Users\frionic\Desktop\Arma_Gear_Export\GRAY_MOD\CIE7\test-results\workbench.png"
)

$ErrorActionPreference = "Stop"

Add-Type -AssemblyName System.Drawing
Add-Type -AssemblyName System.Windows.Forms

Add-Type @"
using System;
using System.Runtime.InteropServices;
public class WBUser32 {
  [DllImport("user32.dll")] public static extern bool SetForegroundWindow(IntPtr hWnd);
  [DllImport("user32.dll")] public static extern bool ShowWindow(IntPtr hWnd, int nCmdShow);
  [DllImport("user32.dll")] public static extern bool GetWindowRect(IntPtr hWnd, out RECT lpRect);
  [DllImport("user32.dll")] public static extern bool SetCursorPos(int X, int Y);
  [DllImport("user32.dll")] public static extern void mouse_event(uint dwFlags, uint dx, uint dy, uint dwData, UIntPtr dwExtraInfo);
  public const int SW_RESTORE = 9;
  public const uint MOUSEEVENTF_LEFTDOWN = 0x0002;
  public const uint MOUSEEVENTF_LEFTUP = 0x0004;
}
public struct RECT { public int Left; public int Top; public int Right; public int Bottom; }
"@

function Get-WorkbenchWindow {
  $p = Get-Process -ErrorAction SilentlyContinue |
    Where-Object { $_.ProcessName -eq "ArmaReforgerWorkbenchSteamDiag" -and $_.MainWindowHandle -ne 0 } |
    Sort-Object StartTime -Descending |
    Select-Object -First 1
  if (-not $p) { throw "Workbench window not found" }
  return $p
}

function Get-Rect($handle) {
  $rect = New-Object RECT
  [WBUser32]::GetWindowRect($handle, [ref]$rect) | Out-Null
  return $rect
}

$proc = Get-WorkbenchWindow
$handle = $proc.MainWindowHandle
[WBUser32]::ShowWindow($handle, [WBUser32]::SW_RESTORE) | Out-Null
[WBUser32]::SetForegroundWindow($handle) | Out-Null
Start-Sleep -Milliseconds 150
$rect = Get-Rect $handle
$width = [Math]::Max(1, $rect.Right - $rect.Left)
$height = [Math]::Max(1, $rect.Bottom - $rect.Top)

if ($Action -eq "focus") {
  Write-Output "focused $($proc.Id) $($proc.MainWindowTitle)"
  exit 0
}

if ($Action -eq "screenshot") {
  $dir = Split-Path $Out -Parent
  if (-not (Test-Path $dir)) { New-Item -ItemType Directory -Path $dir -Force | Out-Null }
  $bmp = New-Object System.Drawing.Bitmap $width, $height
  $gfx = [System.Drawing.Graphics]::FromImage($bmp)
  $gfx.CopyFromScreen($rect.Left, $rect.Top, 0, 0, $bmp.Size)
  $bmp.Save($Out, [System.Drawing.Imaging.ImageFormat]::Png)
  $gfx.Dispose()
  $bmp.Dispose()
  Write-Output $Out
  exit 0
}

if ($Action -eq "click") {
  $absX = $rect.Left + $X
  $absY = $rect.Top + $Y
  [WBUser32]::SetCursorPos($absX, $absY) | Out-Null
  Start-Sleep -Milliseconds 50
  [WBUser32]::mouse_event([WBUser32]::MOUSEEVENTF_LEFTDOWN, 0, 0, 0, [UIntPtr]::Zero)
  Start-Sleep -Milliseconds 50
  [WBUser32]::mouse_event([WBUser32]::MOUSEEVENTF_LEFTUP, 0, 0, 0, [UIntPtr]::Zero)
  Write-Output "clicked $X,$Y"
  exit 0
}

if ($Action -eq "key") {
  [System.Windows.Forms.SendKeys]::SendWait($Keys)
  Write-Output "sent keys $Keys"
  exit 0
}

if ($Action -eq "type") {
  [System.Windows.Forms.SendKeys]::SendWait($Text)
  Write-Output "typed text"
  exit 0
}
