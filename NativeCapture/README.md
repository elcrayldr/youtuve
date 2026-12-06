# CRAY LDR native process capture — prototype

## Executables

- `CrayProcessCapture.exe`: captures a target PID and its descendants using Windows WASAPI Process Loopback and writes 48 kHz stereo PCM WAV.
- `CrayWebCaptureHost.exe`: creates an invisible WebView2 controller, navigates to an HTTP(S) URL, then launches the process capture helper against its own PID after successful navigation.

Both executables must be in the same directory. The Microsoft Edge WebView2 Evergreen Runtime must be installed.

## Developer invocation

```powershell
.\CrayWebCaptureHost.exe "https://example.com/audio-page" "$env:TEMP\sample-grabber-test.wav" 20
```

Duration is currently fixed at process launch (1–3600 seconds). This is a developer harness, not yet the final VST workflow.

## Requirements

- Windows 10 build 20348 or later.
- Visual Studio 2022 / MSVC and a recent Windows SDK.
- Microsoft Edge WebView2 Evergreen Runtime on the test machine.

## Not yet implemented or validated

- The VST does not yet launch this host or receive its output file.
- There is no VST-to-helper named-pipe control channel.
- Navigation completion does not prove that media playback has started or that non-silent audio samples are arriving.
- Autoplay, authentication, cookies, site-specific player behavior, and protected/DRM media can prevent capture. This implementation does not bypass DRM.
- Process-tree isolation and silent-window playback still require validation on a real Windows machine with two independent audio sources.

The WebView2 SDK is fetched only for compilation; it is not the browser runtime. Do not mark the product feature complete until the full URL → playback → non-silent WAV → VST waveform path has been tested.
