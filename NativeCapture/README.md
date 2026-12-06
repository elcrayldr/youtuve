# CRAY LDR native process capture — integrated prototype

## Components

- `CrayWebCaptureHost.exe`: starts an invisible WebView2 controller, navigates to an HTTP(S) page, starts process-tree capture, waits for the capture helper's `CAPTURING` state, and only then makes a best-effort request to play HTML audio/video elements.
- `CrayProcessCapture.exe`: captures the host PID and descendants with Windows WASAPI Process Loopback and writes 48 kHz stereo PCM16 WAV.
- The VST3 launches the host for page URLs, requests stop through a stop-flag file, polls a status file, and loads the finalized WAV into the existing waveform.
- Direct WAV, AIFF, FLAC and OGG file URLs continue to use the direct downloader.
- CMake copies both helper executables beside the VST3 module and into JUCE's copied VST3 bundle.

## Developer invocation

```powershell
.\CrayWebCaptureHost.exe "https://example.com/audio-page" "$env:TEMP\sample-grabber-test.wav" 20 "$env:TEMP\sample-grabber.stop" "$env:TEMP\sample-grabber.status"
```

Direct capture helper:

```powershell
.\CrayProcessCapture.exe --capture <PID> <output.wav> <seconds> <stop.flag> <status.txt>
```

Create the stop flag file to request graceful capture finalization. Status values are `CAPTURING`, `AUDIO_DETECTED`, `COMPLETE`, `NO_AUDIO` and `ERROR`. The GUI indicator turns green only after non-silent PCM samples are observed.

## Requirements

- Windows 10 build 20348 or later (conservative project baseline) or Windows 11.
- Microsoft Edge WebView2 Evergreen Runtime installed.
- Visual Studio 2022 / MSVC and a recent Windows SDK to build.

The WebView2 SDK is fetched for compilation; it is not the browser runtime. The current branch does not install the Evergreen Runtime automatically.

## Validation boundary

Windows CI compiles the native helpers and VST3 and now runs `EndToEndSmokeTest.ps1`, which serves a generated tone page locally, captures it through hidden WebView2 + process-loopback, and checks for a finalized non-silent WAV. A passing run validates this synthetic local-page path, not arbitrary streaming providers. The complete URL → hidden page playback → process-tree capture → non-silent WAV → VST waveform path still requires validation on a real Windows machine.

A successful navigation does not guarantee playback. A page may require a user gesture, login, cookies, or provider-specific interaction. The helper makes a best-effort HTML media play request; it does not bypass DRM, paywalls, authentication, or provider restrictions. WebView2 child-process audio routing and process-loopback isolation must be verified with a target process and an unrelated simultaneous audio source.
