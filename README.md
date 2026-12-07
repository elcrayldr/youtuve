# CRAY LDR — SAMPLE GRABBER

Windows x64 VST3 utility for downloading permitted audio sources, previewing them, selecting precise regions, exporting clips and dragging rendered files into a DAW.

## Current implementation

- URL import through bundled yt-dlp.exe, ffmpeg.exe and deno.exe (required for full YouTube extraction).
- WAV or MP3 output selection; download and conversion run outside the audio thread.
- Progress display and cancellation through STOP while a download is active.
- Local WAV, MP3, AIFF, FLAC and OGG import.
- Waveform overview, draggable IN/OUT boundaries and zero-crossing snap.
- Selection-only preview through the plugin output.
- WAV region export (16/24/32-bit, mono option) and DRAG TO DAW handoff.
- Source path and selection persistence in the DAW project state.

## Target platform

- Windows 10/11 x64, VST3
- FL Studio and Cubase
- JUCE 8.0.6, C++17, CMake 3.22+, Visual Studio 2022
- GitHub Actions Windows x64 build

## Download behaviour

1. Paste an HTTP/HTTPS media URL.
2. Select WAV or MP3.
3. Press DESCARGAR. yt-dlp obtains the media and FFmpeg extracts/converts the audio as quickly as the source and network permit.
4. The resulting file is loaded automatically into the waveform editor.
5. Set IN/OUT, preview, export, or drag the selection into the DAW.

Direct audio URLs and supported media pages are handled by yt-dlp. This does not capture browser playback and does not use WebView2, WASAPI loopback, a microphone, or the system audio device. Downloads are limited to sources the user is authorised to access. The plugin does not bypass DRM, login walls, paywalls, access controls or provider restrictions. Availability and permitted use depend on the source provider and applicable rights.

## Runtime tools

The Windows VST3 artifact bundles yt-dlp.exe, ffmpeg.exe, ffprobe.exe and deno.exe beside the plugin module. For local builds, place these executables in the same VST3 module directory or in %APPDATA%\\CRAY LDR\\Sample Grabber\\Tools, or make them available on PATH.

## Build and validation

See docs/BUILDING_WINDOWS.md. A successful CI compile does not prove that the VST3 scans, loads, downloads or drags correctly in FL Studio or Cubase. Host validation must be reported separately after an actual test in each DAW.
