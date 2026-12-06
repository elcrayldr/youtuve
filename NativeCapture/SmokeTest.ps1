param(
    [Parameter(Mandatory = $false)]
    [string]$CaptureExe = ""
)

$ErrorActionPreference = "Stop"
if ([string]::IsNullOrWhiteSpace($CaptureExe)) {
    $candidates = @(
        (Join-Path $PSScriptRoot "..\build-native\Release\CrayProcessCapture.exe"),
        (Join-Path $PSScriptRoot "..\build\Release\CrayProcessCapture.exe")
    )
    $CaptureExe = $candidates | Where-Object { Test-Path $_ } | Select-Object -First 1
}
if (-not $CaptureExe -or -not (Test-Path $CaptureExe)) {
    throw "Pass -CaptureExe with the built CrayProcessCapture.exe path."
}
$CaptureExe = (Resolve-Path $CaptureExe).Path
$work = Join-Path $env:TEMP ("CrayProcessCaptureSmoke_" + [guid]::NewGuid().ToString("N"))
New-Item -ItemType Directory -Path $work | Out-Null

$sourceWav = Join-Path $work "known_440hz.wav"
$capturedWav = Join-Path $work "captured_process.wav"
$stopFile = Join-Path $work "stop.flag"
$statusFile = Join-Path $work "status.txt"
$playerScript = Join-Path $work "play.ps1"

try {
    # Generate an 8-second, 440 Hz, stereo PCM16 test signal.
    $sampleRate = 48000
    $frames = $sampleRate * 8
    $dataBytes = $frames * 4
    $stream = [System.IO.File]::Create($sourceWav)
    $writer = [System.IO.BinaryWriter]::new($stream)
    $writer.Write([System.Text.Encoding]::ASCII.GetBytes("RIFF"))
    $writer.Write([int](36 + $dataBytes))
    $writer.Write([System.Text.Encoding]::ASCII.GetBytes("WAVEfmt "))
    $writer.Write([int]16)
    $writer.Write([short]1)
    $writer.Write([short]2)
    $writer.Write([int]$sampleRate)
    $writer.Write([int]($sampleRate * 4))
    $writer.Write([short]4)
    $writer.Write([short]16)
    $writer.Write([System.Text.Encoding]::ASCII.GetBytes("data"))
    $writer.Write([int]$dataBytes)

    for ($i = 0; $i -lt $frames; $i++) {
        $value = [int16]([math]::Sin(2.0 * [math]::PI * 440.0 * $i / $sampleRate) * 9000.0)
        $writer.Write($value)
        $writer.Write($value)
    }
    $writer.Dispose()
    $stream.Dispose()

    @'
param([string]$WavePath)
$player = [System.Media.SoundPlayer]::new($WavePath)
$player.PlaySync()
'@ | Set-Content -Path $playerScript -Encoding UTF8

    $powershell = Join-Path $env:SystemRoot "System32\WindowsPowerShell\v1.0\powershell.exe"
    $arguments = '-NoProfile -ExecutionPolicy Bypass -File "' + $playerScript + '" "' + $sourceWav + '"'
    $playerProcess = Start-Process -FilePath $powershell -ArgumentList $arguments -PassThru -WindowStyle Hidden

    Start-Sleep -Milliseconds 350
    & $CaptureExe --capture $playerProcess.Id $capturedWav 6 $stopFile $statusFile
    if ($LASTEXITCODE -ne 0) {
        throw "The process-loopback executable returned exit code $LASTEXITCODE."
    }

    if (-not (Test-Path $capturedWav)) {
        throw "Capture WAV was not created."
    }

    $bytes = [System.IO.File]::ReadAllBytes($capturedWav)
    if ($bytes.Length -le 44 -or [System.Text.Encoding]::ASCII.GetString($bytes, 0, 4) -ne "RIFF") {
        throw "The capture file is missing or has an invalid RIFF/WAV header."
    }

    $declaredDataBytes = [BitConverter]::ToInt32($bytes, 40)
    if ($declaredDataBytes -le 0 -or $declaredDataBytes -gt ($bytes.Length - 44)) {
        throw "The WAV data chunk is empty or inconsistent."
    }

    $sumSquares = 0.0
    $sampleCount = 0
    for ($offset = 44; $offset -lt (44 + $declaredDataBytes); $offset += 2) {
        $sample = [BitConverter]::ToInt16($bytes, $offset)
        $sumSquares += [double]$sample * [double]$sample
        $sampleCount++
    }

    $rms = [math]::Sqrt($sumSquares / [math]::Max(1, $sampleCount)) / 32768.0
    if ($rms -lt 0.001) {
        throw ("The capture is silent (RMS {0:F6}). Process-loopback did not receive the test tone." -f $rms)
    }

    Write-Host ("PASS: valid process-loopback WAV, {0} bytes, RMS {1:F4}" -f $declaredDataBytes, $rms)
    Write-Host ("Captured file: {0}" -f $capturedWav)
}
finally {
    if ($playerProcess -and -not $playerProcess.HasExited) {
        Stop-Process -Id $playerProcess.Id -Force -ErrorAction SilentlyContinue
    }
    Write-Host ("Smoke-test workspace: {0}" -f $work)
}
