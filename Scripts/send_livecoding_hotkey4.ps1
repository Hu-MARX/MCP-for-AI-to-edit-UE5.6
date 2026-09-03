$ws = New-Object -ComObject WScript.Shell
foreach ($p in Get-Process -Name UnrealEditor -ErrorAction SilentlyContinue) {
    $title = $p.MainWindowTitle
    if (-not $title) { Write-Host "PID $($p.Id): no title"; continue }
    $ok = $ws.AppActivate($p.Id)
    Write-Host "AppActivate PID $($p.Id) (title='$title'): $ok"
    if ($ok) {
        Start-Sleep -Milliseconds 800
        $sent = $ws.SendKeys("^{%}{F11}")
        Write-Host "SendKeys sent to PID $($p.Id)"
        Start-Sleep -Seconds 6
    }
}
Write-Host "Done."
