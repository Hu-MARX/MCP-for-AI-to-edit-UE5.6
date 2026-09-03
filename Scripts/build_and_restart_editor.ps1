# Build the editor target and restart the Unreal Editor for this project.
# Usage: powershell -NoProfile -ExecutionPolicy Bypass -File build_and_restart_editor.ps1
#
# Flow: save all dirty packages via the MCP bridge -> graceful WM_CLOSE -> Build.bat -> relaunch -> wait for bridge.
# Safe to run while the editor is NOT running too (it will just build and launch).

param(
    [string]$ProjectPath = "F:\UE5Projects\test0609 (3)\test0609.uproject",
    [string]$EditorExe = "E:\UnrealEngine\UE_5.6\Engine\Binaries\Win64\UnrealEditor.exe",
    [string]$BuildBat = "E:\UnrealEngine\UE_5.6\Engine\Build\BatchFiles\Build.bat",
    [string]$Target = "test0609Editor",
    [int]$BridgePort = 55557,
    [int]$EditorReadyTimeoutSec = 420
)

$ErrorActionPreference = "Stop"

function Send-McpCommand($Cmd, $Params = @{}) {
    try {
        $client = New-Object System.Net.Sockets.TcpClient
        $client.Connect("127.0.0.1", $BridgePort)
        $stream = $client.GetStream()
        $payload = (@{ type = $Cmd; params = $Params } | ConvertTo-Json -Compress) + "`n"
        $bytes = [System.Text.Encoding]::UTF8.GetBytes($payload)
        $stream.Write($bytes, 0, $bytes.Length)
        $buffer = New-Object byte[] 65536
        $read = $stream.Read($buffer, 0, $buffer.Length)
        $client.Close()
        return [System.Text.Encoding]::UTF8.GetString($buffer, 0, $read)
    } catch {
        return $null
    }
}

function Test-BridgeReady {
    $resp = Send-McpCommand "ping"
    return ($resp -ne $null -and $resp -match '"pong"')
}

# --- Step 1: save dirty packages in all running editor instances of this project ---
$editors = Get-Process -Name UnrealEditor -ErrorAction SilentlyContinue
$projectEditors = @()
foreach ($e in $editors) {
    if ($e.Path -and ($e.Path -eq $EditorExe)) {
        # check the command line targets this project
        $cmdLine = (Get-CimInstance Win32_Process -Filter "ProcessId=$($e.Id)").CommandLine
        if ($cmdLine -and $cmdLine.Contains($ProjectPath)) {
            $projectEditors += $e
        }
    }
}

if ($projectEditors.Count -gt 0) {
    Write-Host "Step 1: saving dirty packages ($($projectEditors.Count) editor instance(s) for this project)"
    # The bridge TCP port is shared across instances; ping a few times to hit them all best-effort.
    for ($i = 0; $i -lt 12; $i++) {
        Send-McpCommand "save_all_dirty" | Out-Null
        Start-Sleep -Milliseconds 400
    }

    # --- Step 2: graceful close ---
    Write-Host "Step 2: closing editor instance(s)"
    foreach ($e in $projectEditors) {
        Write-Host "  WM_CLOSE -> PID $($e.Id)"
        $null = $e.CloseMainWindow()
    }
    $deadline = (Get-Date).AddSeconds(60)
    foreach ($e in $projectEditors) {
        while (-not $e.HasExited -and (Get-Date) -lt $deadline) {
            Start-Sleep -Seconds 2
            $e.Refresh()
        }
        if ($e.HasExited) { Write-Host "  PID $($e.Id) exited." }
        else { Write-Warning "  PID $($e.Id) did not exit in 60s (modal dialog?). Aborting build; resolve the dialog manually."
               exit 1 }
    }
} else {
    Write-Host "No editor running for this project; skipping save/close."
}

# --- Step 3: build ---
Write-Host "Step 3: building $Target"
& $BuildBat $Target Win64 Development "-project=$ProjectPath" -WaitMutex
if ($LASTEXITCODE -ne 0) {
    Write-Error "Build failed (exit $LASTEXITCODE). Editor was NOT relaunched."
    exit $LASTEXITCODE
}
Write-Host "Build succeeded."

# --- Step 4: relaunch ---
Write-Host "Step 4: launching editor"
Start-Process -FilePath $EditorExe -ArgumentList "`"$ProjectPath`""

# --- Step 5: wait for the MCP bridge ---
Write-Host "Step 5: waiting for MCP bridge on port $BridgePort (up to $EditorReadyTimeoutSec s)"
$readyDeadline = (Get-Date).AddSeconds($EditorReadyTimeoutSec)
while ((Get-Date) -lt $readyDeadline) {
    if (Test-BridgeReady) {
        Write-Host "Bridge is ready."
        $status = Send-McpCommand "get_editor_status"
        Write-Host "Editor status: $status"
        exit 0
    }
    Start-Sleep -Seconds 5
}
Write-Error "Editor did not expose the MCP bridge within $EditorReadyTimeoutSec s."
exit 2
