param(
    [int]$TargetPid = 0
)

Add-Type @"
using System;
using System.Runtime.InteropServices;
public class Win32Keys {
    [DllImport("user32.dll")] public static extern bool SetForegroundWindow(IntPtr hWnd);
    [DllImport("user32.dll")] public static extern bool ShowWindow(IntPtr hWnd, int nCmdShow);
    [DllImport("user32.dll")] public static extern void keybd_event(byte bVk, byte bScan, uint dwFlags, UIntPtr dwExtraInfo);
}
"@

$procs = if ($TargetPid -gt 0) { Get-Process -Id $TargetPid } else { Get-Process -Name UnrealEditor -ErrorAction SilentlyContinue }

foreach ($p in $procs) {
    if ($p.MainWindowHandle -eq 0) { Write-Host "PID $($p.Id): no main window, skip"; continue }
    Write-Host "Activating PID $($p.Id) window: $($p.MainWindowTitle)"
    [Win32Keys]::ShowWindow($p.MainWindowHandle, 9) | Out-Null  # SW_RESTORE
    [Win32Keys]::SetForegroundWindow($p.MainWindowHandle) | Out-Null
    Start-Sleep -Milliseconds 800
    # Ctrl down, Alt down, F11 tap, release
    [Win32Keys]::keybd_event(0xA2, 0, 0, [UIntPtr]::Zero)   # LCTRL
    [Win32Keys]::keybd_event(0xA4, 0, 0, [UIntPtr]::Zero)   # LALT
    [Win32Keys]::keybd_event(0x7A, 0, 0, [UIntPtr]::Zero)   # F11 down
    Start-Sleep -Milliseconds 120
    [Win32Keys]::keybd_event(0x7A, 0, 2, [UIntPtr]::Zero)    # F11 up
    [Win32Keys]::keybd_event(0xA4, 0, 2, [UIntPtr]::Zero)   # LALT up
    [Win32Keys]::keybd_event(0xA2, 0, 2, [UIntPtr]::Zero)   # LCTRL up
    Write-Host "Sent Ctrl+Alt+F11 to PID $($p.Id)"
    Start-Sleep -Seconds 5
}
Write-Host "Done."
