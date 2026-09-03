param([int]$TargetPid)

$p = Get-Process -Id $TargetPid -ErrorAction Stop
Write-Host "Closing PID $($p.Id): $($p.MainWindowTitle)"
$null = $p.CloseMainWindow()

$deadline = (Get-Date).AddSeconds(45)
while (-not $p.HasExited -and (Get-Date) -lt $deadline) {
    Start-Sleep -Seconds 3
    $p.Refresh()
}

if ($p.HasExited) {
    Write-Host "PID $($p.Id) exited gracefully."
} else {
    Write-Host "PID $($p.Id) still running (likely a dialog is blocking)."
    # capture a screenshot of the whole screen for inspection
    Add-Type -AssemblyName System.Windows.Forms,System.Drawing
    $b = [System.Windows.Forms.Screen]::PrimaryScreen.Bounds
    $bmp = New-Object System.Drawing.Bitmap $b.Width, $b.Height
    $g = [System.Drawing.Graphics]::FromImage($bmp)
    $g.CopyFromScreen($b.Location, [System.Drawing.Point]::Empty, $b.Size)
    $bmp.Save("F:/UE5Projects/unreal-mcp/Scripts/close_dialog_$TargetPid.png")
    $g.Dispose(); $bmp.Dispose()
    Write-Host "Screen saved to close_dialog_$TargetPid.png"
}
