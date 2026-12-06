# Native URL playback and process-loopback capture

## Current flow

1. The VST editor validates an HTTP(S) URL.
2. Direct WAV/AIFF/FLAC/OGG URLs continue through the existing direct-file downloader. Other URLs launch `CrayWebCaptureHost.exe`.
3. The host owns an invisible WebView2 controller and navigates to the page. It sets Chromium's best-effort `--autoplay-policy=no-user-gesture-required` flag, uses a persistent per-user WebView2 profile for cookies/site state, and makes a JavaScript request to play visible-page `audio` and `video` elements.
4. After successful top-level navigation, the host launches `CrayProcessCapture.exe` targeting the host PID with `PROCESS_LOOPBACK_MODE_INCLUDE_TARGET_PROCESS_TREE`.
5. The capture helper writes 48 kHz stereo PCM16 WAV. It checks a stop-flag file at bounded intervals, finalizes the WAV header on stop, rejects silent captures, and writes status-file states.
6. The VST polls the status file. Its green indicator is enabled only after non-silent PCM samples are detected.
7. When the host exits, the VST decodes the finalized WAV into the existing waveform/selection/export workflow.

The capture helper runs outside the VST audio callback. Control currently uses local stop/status files rather than a named pipe.

## Implemented in this branch

- WASAPI process-loopback capture for a target process tree.
- Hidden WebView2 host and best-effort HTML media play request.
- Graceful stop flag and status-file reporting.
- Non-silent sample detection and silent-capture rejection.
- VST editor launch, stop, completion polling and WAV loading.
- Green capture indicator tied to actual non-silent samples.
- CMake helper packaging beside the VST3 module and into JUCE's copied VST3 bundle.
- Windows GitHub Actions build jobs for the VST3 and native helpers, plus a synthetic hidden-WebView2-to-WAV end-to-end smoke test.

## Not yet validated

- Runtime installation/bootstrapper for WebView2 Evergreen.
- Hidden-window playback behavior across supported sites.
- Whether every WebView2 media renderer process is included in the target process tree on the target Windows build.
- End-to-end process isolation against unrelated audio.
- Real URL-to-waveform operation in FL Studio and Cubase.
- Site-specific autoplay, authentication, cookie, player and DRM behavior.

No claim is made that arbitrary video sites will autoplay or expose media. The page-level play request is best effort only. DRM, authentication, paywalls, provider terms, and browser restrictions are not bypassed. A successful CI compile does not prove runtime audio capture.
