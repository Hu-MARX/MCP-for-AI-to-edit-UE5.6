param(
    [int]$TargetPid = 0
)

Add-Type @"
using System;
using System.Runtime.InteropServices;
public class Win32Keys3 {
    [DllImport("user32.dll")] public static extern bool SetForegroundWindow(IntPtr hWnd);
    [DllImport("user32.dll")] public static extern IntPtr GetForegroundWindow();
    [DllImport("user32.dll")] public static extern uint GetWindowThreadProcessId(IntPtr hWnd, out uint lpdwProcessId);
    [DllImport("kernel32.dll")] public static extern uint GetCurrentThreadId();
    [DllImport("user32.dll")] public static extern bool AttachThreadInput(uint idAttach, uint idAttachTo, bool fAttach);
    [DllImport("user32.dll")] public static extern bool ShowWindow(IntPtr hWnd, int nCmdShow);
    [DllImport("user32.dll")] public static extern bool IsIconic(IntPtr hWnd);
    [DllImport("user32.dll")] public static extern void keybd_event(byte bVk, byte bScan, uint dwFlags, UIntPtr dwExtraInfo);
}
"@

function Send-HotkeyToWindow([IntPtr]$hWnd) {
    $fg = [Win32Keys3]::GetForegroundWindow()
    $fgPid = 0
    $fgTid = [Win32Keys3]::GetWindowThreadProcessId($fg, [ref]$fgPid)
    $myTid = [Win32Keys3]::GetCurrentThreadId()
    [Win32Keys3]::AttachThreadInput($myTid, $fgTid, $true) | Out-Null
    $targetTid = 0
    $tPid = 0
    $targetTid = [Win32Keys3]::GetWindowThreadProcessId($hWnd, [ref]$tPid)
    [Win32Keys3]::AttachThreadInput($myTid, $targetTid, $true) | Out-Null
    try {
        [Win32Keys3]::SetForegroundWindow($hWnd) | Out-Null
        Start-Sleep -Milliseconds 700
        [Win32Keys3]::keybd_event(0xA2, 0, 0, [UIntPtr]::Zero)   # LCTRL down
        [Win32Keys3]::keybd_event(0xA4, 0, 0, [UIntPtr]::Zero)   # LALT down
        Start-Sleep -Milliseconds 100
        [Win32Keys3]::keybd_event(0x7A, 0, 0, [UIntPtr]::Zero)   # F11 down
        Start-Sleep -Milliseconds 150
        [Win32Keys3]::keybd_event(0x7A, 0, 2, [UIntPtr]::Zero)   # F11 up
        [Win32Keys3]::keybd_event(0xA4, 0, 2, [UIntPtr]::Zero)   # LALT up
        [Win32Keys3]::keybd_event(0xA2, 0, 2, [UIntPtr]::Zero)   # LCTRL up
    } finally {
        [Win32Keys3]::AttachThreadInput($myTid, $fgTid, $false) | Out-Null
        [Win32Keys3]::AttachThreadInput($myTid, $targetTid, $false) | Out-Null
    }
}

$procs = if ($TargetPid -gt 0) { Get-Process -Id $TargetPid } else { Get-Process -Name UnrealEditor -ErrorAction SilentlyContinue }

foreach ($p in $procs) {
    if ($p.MainWindowHandle -eq 0) { Write-Host "PID $($p.Id): no main window, skip"; continue }
    if ([Win32Keys3]::IsIconic($p.MainWindowHandle)) {
        [Win32Keys3]::ShowWindow($p.MainWindowHandle, 9) | Out-Null
        Start-Sleep -Milliseconds 500
    }
    Send-HotkeyToWindow $p.MainWindowHandle
    Write-Host "Sent Ctrl+Alt+F11 to PID $($p.Id)"
    Start-Sleep -Seconds 6
}
Write-Host "Done."
