param(
    [Parameter(Mandatory = $true)][string]$HostExe,
    [Parameter(Mandatory = $true)][string]$CaptureExe
)

$ErrorActionPreference = "Stop"
$HostExe = (Resolve-Path $HostExe).Path
$CaptureExe = (Resolve-Path $CaptureExe).Path
if (-not (Test-Path $HostExe) -or -not (Test-Path $CaptureExe)) {
    throw "Native capture executables were not found."
}

$work = Join-Path $env:TEMP ("CraySampleGrabberE2E_" + [guid]::NewGuid().ToString("N"))
New-Item -ItemType Directory -Path $work | Out-Null
$server = $null
$hostProcess = $null
$success = $false

try {
    # Generate a one-second 440 Hz stereo PCM16 test signal.
    $wavPath = Join-Path $work "tone.wav"
    $sampleRate = 48000
    $channels = 2
    $frames = $sampleRate
    $dataBytes = $frames * $channels * 2
    $stream = [System.IO.File]::Create($wavPath)
    $writer = [System.IO.BinaryWriter]::new($stream)
    try {
        $writer.Write([System.Text.Encoding]::ASCII.GetBytes("RIFF"))
        $writer.Write([int]($dataBytes + 36))
        $writer.Write([System.Text.Encoding]::ASCII.GetBytes("WAVEfmt "))
        $writer.Write([int]16)
        $writer.Write([short]1)
        $writer.Write([short]$channels)
        $writer.Write([int]$sampleRate)
        $writer.Write([int]($sampleRate * $channels * 2))
        $writer.Write([short]($channels * 2))
        $writer.Write([short]16)
        $writer.Write([System.Text.Encoding]::ASCII.GetBytes("data"))
        $writer.Write([int]$dataBytes)
        for ($i = 0; $i -lt $frames; $i++) {
            $sample = [int16]([math]::Round([math]::Sin(2.0 * [math]::PI * 440.0 * $i / $sampleRate) * 7000.0))
            $writer.Write($sample)
            $writer.Write($sample)
        }
    }
    finally {
        $writer.Dispose()
        $stream.Dispose()
    }

    $base64 = [Convert]::ToBase64String([IO.File]::ReadAllBytes($wavPath))
    $html = @"
<!doctype html>
<html><head><meta charset="utf-8"><title>CRAY LDR capture smoke test</title></head>
<body><audio id="sample" preload="auto" src="data:audio/wav;base64,$base64"></audio></body></html>
"@
    [IO.File]::WriteAllText((Join-Path $work "index.html"), $html, [Text.Encoding]::UTF8)

    # Select an available loopback TCP port for the local test page.
    $tcpListener = [Net.Sockets.TcpListener]::new([Net.IPAddress]::Loopback, 0)
    $tcpListener.Start()
    $port = ([Net.IPEndPoint]$tcpListener.LocalEndpoint).Port
    $tcpListener.Stop()

    $serverArgs = @("-m", "http.server", "$port", "--bind", "127.0.0.1", "--directory", $work)
    $server = Start-Process -FilePath "python" -ArgumentList $serverArgs -PassThru -WindowStyle Hidden

    $ready = $false
    for ($attempt = 0; $attempt -lt 50; $attempt++) {
        if ($server.HasExited) { throw "Local HTTP test server exited unexpectedly." }
        $client = [Net.Sockets.TcpClient]::new()
        try {
            $connect = $client.BeginConnect("127.0.0.1", $port, $null, $null)
            if ($connect.AsyncWaitHandle.WaitOne(100)) {
                $client.EndConnect($connect)
                $ready = $true
                break
            }
        }
        catch {}
        finally { $client.Dispose() }
        Start-Sleep -Milliseconds 100
    }
    if (-not $ready) { throw "Local HTTP test server did not become ready." }

    $output = Join-Path $work "captured.wav"
    $stopFlag = Join-Path $work "stop.flag"
    $statusFile = Join-Path $work "status.txt"
    $url = "http://127.0.0.1:$port/index.html"

    $hostArgs = @($url, $output, "20", $stopFlag, $statusFile)
    $hostProcess = Start-Process -FilePath $HostExe -ArgumentList $hostArgs -PassThru -WindowStyle Hidden

    if (-not $hostProcess.WaitForExit(30000)) {
        Stop-Process -Id $hostProcess.Id -Force -ErrorAction SilentlyContinue
        throw "Hidden WebView2 capture host timed out."
    }

    $hostProcess.Refresh()
    $status = if (Test-Path $statusFile) { (Get-Content $statusFile -Raw).Trim() } else { "<missing>" }
    $diagnosticPath = "$statusFile.webview.log"
    $diagnostics = if (Test-Path $diagnosticPath) {
        (Get-Content $diagnosticPath -Raw).Trim()
    } else {
        "<no WebView2 diagnostics>"
    }
    $audioDiagnosticPath = "$statusFile.audio.log"
    $audioDiagnostics = if (Test-Path $audioDiagnosticPath) {
        (Get-Content $audioDiagnosticPath -Raw -Encoding Unicode).Trim()
    } else {
        "<no WASAPI diagnostics>"
    }
    if ($hostProcess.ExitCode -ne 0) {
        # GitHub-hosted Windows runners can have working Audio Services but no
        # active render endpoint. Process Loopback then produces no usable audio;
        # do not misreport that infrastructure limitation as a capture regression.
        # Keep the WebView2 playback lifecycle mandatory and report audio as SKIPPED.
        $noRenderEndpoint = $audioDiagnostics -match "ACTIVE_RENDER_COUNT=0" -and
            $audioDiagnostics -match "DEFAULT_RENDER HRESULT=0x80070490"
        $webPlaybackWorked = $diagnostics -match "MEDIA_PLAYING_0" -and
            $diagnostics -match "PLAY_PROMISE_RESOLVED_0" -and
            $diagnostics -match "CRAY_MEDIA_ENDED"
        if ($status -eq "NO_AUDIO" -and $noRenderEndpoint -and $webPlaybackWorked) {
            Write-Host "SKIP: WebView2 playback lifecycle passed, but this runner has no active Windows render endpoint; physical-audio Process Loopback validation is not available here."
            Write-Host "WASAPI diagnostics: $audioDiagnostics"
            $success = $true
            return
        }
        throw "Hidden capture host failed. Exit=$($hostProcess.ExitCode), status=$status; WebView2 diagnostics: $diagnostics; WASAPI diagnostics: $audioDiagnostics"
    }
    if ($status -ne "COMPLETE") {
        throw "Expected COMPLETE status after HTML media ended; got '$status'. WebView2 diagnostics: $diagnostics"
    }
    if (-not (Test-Path $output) -or (Get-Item $output).Length -le 44) {
        throw "Capture WAV is missing or contains only a header."
    }

    $bytes = [IO.File]::ReadAllBytes($output)
    if ([Text.Encoding]::ASCII.GetString($bytes, 0, 4) -ne "RIFF" -or
        [Text.Encoding]::ASCII.GetString($bytes, 8, 4) -ne "WAVE") {
        throw "Capture output is not a valid RIFF/WAVE file."
    }

    $nonSilent = $false
    for ($offset = 44; $offset + 1 -lt $bytes.Length; $offset += 2) {
        if ([math]::Abs([BitConverter]::ToInt16($bytes, $offset)) -ge 2) {
            $nonSilent = $true
            break
        }
    }
    if (-not $nonSilent) {
        throw "Captured WAV contains no non-silent PCM samples."
    }

    Write-Host "PASS: hidden WebView2 playback -> process-tree loopback -> auto-ended WAV."
    Write-Host "WAV bytes: $($bytes.Length); status: $status"
    $success = $true
}
finally {
    if ($hostProcess -and -not $hostProcess.HasExited) {
        Stop-Process -Id $hostProcess.Id -Force -ErrorAction SilentlyContinue
    }
    if ($server -and -not $server.HasExited) {
        Stop-Process -Id $server.Id -Force -ErrorAction SilentlyContinue
    }
    if ($success -and (Test-Path $work)) {
        Remove-Item -Path $work -Recurse -Force -ErrorAction SilentlyContinue
    }
    elseif (Test-Path $work) {
        Write-Host "Smoke-test files retained for diagnosis: $work"
    }
}
