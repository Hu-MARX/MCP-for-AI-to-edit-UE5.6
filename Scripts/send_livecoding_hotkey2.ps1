param(
    [int]$TargetPid = 0
)

Add-Type @"
using System;
using System.Runtime.InteropServices;
public class Win32Keys2 {
    [DllImport("user32.dll")] public static extern bool SetForegroundWindow(IntPtr hWnd);
    [DllImport("user32.dll")] public static extern bool ShowWindow(IntPtr hWnd, int nCmdShow);
    [DllImport("user32.dll")] public static extern IntPtr GetForegroundWindow();
    [DllImport("user32.dll")] public static extern bool IsIconic(IntPtr hWnd);
    [DllImport("user32.dll")] public static extern void keybd_event(byte bVk, byte bScan, uint dwFlags, UIntPtr dwExtraInfo);
}
"@

$procs = if ($TargetPid -gt 0) { Get-Process -Id $TargetPid } else { Get-Process -Name UnrealEditor -ErrorAction SilentlyContinue }

foreach ($p in $procs) {
    if ($p.MainWindowHandle -eq 0) { Write-Host "PID $($p.Id): no main window, skip"; continue }
    if ([Win32Keys2]::IsIconic($p.MainWindowHandle)) {
        [Win32Keys2]::ShowWindow($p.MainWindowHandle, 9) | Out-Null
        Start-Sleep -Milliseconds 500
    }
    $ok = $false
    for ($i = 0; $i -lt 5 -and -not $ok; $i++) {
        [Win32Keys2]::SetForegroundWindow($p.MainWindowHandle) | Out-Null
        Start-Sleep -Milliseconds 900
        $fg = [Win32Keys2]::GetForegroundWindow()
        if ($fg -eq $p.MainWindowHandle) { $ok = $true } else { Write-Host "foreground retry $($i+1) for PID $($p.Id)" }
    }
    if (-not $ok) { Write-Host "PID $($p.Id): could not bring to foreground"; continue }

    [Win32Keys2]::keybd_event(0xA2, 0, 0, [UIntPtr]::Zero)   # LCTRL down
    [Win32Keys2]::keybd_event(0xA4, 0, 0, [UIntPtr]::Zero)   # LALT down
    Start-Sleep -Milliseconds 100
    [Win32Keys2]::keybd_event(0x7A, 0, 0, [UIntPtr]::Zero)   # F11 down
    Start-Sleep -Milliseconds 150
    [Win32Keys2]::keybd_event(0x7A, 0, 2, [UIntPtr]::Zero)   # F11 up
    [Win32Keys2]::keybd_event(0xA4, 0, 2, [UIntPtr]::Zero)   # LALT up
    [Win32Keys2]::keybd_event(0xA2, 0, 2, [UIntPtr]::Zero)   # LCTRL up
    Write-Host "Sent Ctrl+Alt+F11 to PID $($p.Id) (foreground confirmed)"
    Start-Sleep -Seconds 6
}
Write-Host "Done."
