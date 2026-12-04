Add-Type -AssemblyName System.Windows.Forms
Add-Type -AssemblyName System.Drawing

$exe = Join-Path $PSScriptRoot "build\bin\example-colorspace.exe"
$out = Join-Path $PSScriptRoot "img\preview.png"
$work = Split-Path $exe
if (-not (Test-Path $exe)) { throw "Build the example first under $PSScriptRoot\build" }

$ini = Join-Path $work "data\user\workspaces\imgui.ini"
Remove-Item $ini -Force -ErrorAction SilentlyContinue

$proc = Start-Process -FilePath $exe -WorkingDirectory $work -PassThru
$deadline = (Get-Date).AddSeconds(20)
$hwnd = [IntPtr]::Zero
while ((Get-Date) -lt $deadline) {
	Start-Sleep -Milliseconds 400
	if ($proc.HasExited) { throw "example-colorspace exited early: $($proc.ExitCode)" }
	$p = Get-Process -Id $proc.Id -ErrorAction SilentlyContinue
	if ($p -and $p.MainWindowHandle -ne [IntPtr]::Zero) {
		$hwnd = $p.MainWindowHandle
		break
	}
}
if ($hwnd -eq [IntPtr]::Zero) { throw "No main window" }
Start-Sleep -Milliseconds 500

$cs = @"
using System;
using System.Runtime.InteropServices;
public static class Win32ShotCs {
  [DllImport("user32.dll")] public static extern bool GetWindowRect(IntPtr hWnd, out RECT lpRect);
  [DllImport("user32.dll")] public static extern bool SetForegroundWindow(IntPtr hWnd);
  [DllImport("user32.dll")] public static extern bool ShowWindow(IntPtr hWnd, int nCmdShow);
  [DllImport("user32.dll")] public static extern bool SetWindowPos(IntPtr hWnd, IntPtr hWndInsertAfter, int X, int Y, int cx, int cy, uint uFlags);
  [StructLayout(LayoutKind.Sequential)] public struct RECT { public int Left; public int Top; public int Right; public int Bottom; }
}
"@
Add-Type -TypeDefinition $cs
$hwndTop = [IntPtr](-1)
[void][Win32ShotCs]::ShowWindow($hwnd, 9)
[void][Win32ShotCs]::SetForegroundWindow($hwnd)
# Move to the top-left so the blit is not covered by other desktop windows.
[void][Win32ShotCs]::SetWindowPos($hwnd, $hwndTop, 8, 8, 0, 0, 0x0001)
Start-Sleep -Milliseconds 600
$rect = New-Object Win32ShotCs+RECT
[void][Win32ShotCs]::GetWindowRect($hwnd, [ref]$rect)
$w = $rect.Right - $rect.Left
$h = $rect.Bottom - $rect.Top
# OpenGL present is on the swapchain; screen blit is the reliable readback.
$bmp = New-Object System.Drawing.Bitmap $w, $h
$g = [System.Drawing.Graphics]::FromImage($bmp)
$g.CopyFromScreen($rect.Left, $rect.Top, 0, 0, (New-Object System.Drawing.Size($w, $h)))
$g.Dispose()
New-Item -ItemType Directory -Path (Split-Path $out) -Force | Out-Null
$bmp.Save($out, [System.Drawing.Imaging.ImageFormat]::Png)
$bmp.Dispose()
Stop-Process -Id $proc.Id -Force -ErrorAction SilentlyContinue
Write-Output "Saved $out ($w x $h)"

