# Product specification — CRAY LDR Sample Grabber

## Product objective
A Windows VST3 utility that imports permitted audio sources, auditions them, isolates a region and exports that region without leaving the DAW workflow.

## Primary user journey
1. Paste an HTTP/HTTPS URL and choose WAV or MP3.
2. Download/extract audio through yt-dlp and FFmpeg without recording real-time browser or system playback.
3. Load the resulting audio into the waveform editor.
4. Set precise IN/OUT boundaries and preview the selection.
5. Export the region as WAV.
6. Drag the rendered file into FL Studio or Cubase.

## Functional requirements

### Import and download
- Local WAV, MP3, AIFF, FLAC and OGG import.
- URL import through yt-dlp for direct audio URLs and supported media pages.
- WAV or MP3 output selection using FFmpeg post-processing.
- Bundle Deno and the official yt-dlp EJS components so YouTube JavaScript challenges can be processed with a supported runtime.
- Run downloads outside the audio thread; display progress and allow cancellation.
- Bundle yt-dlp and FFmpeg with the Windows VST3 release; support local tool lookup beside the module, in the app Tools folder, or on PATH.
- Show a clear error for unsupported, inaccessible or malformed sources.
- Do not use WebView2, browser playback capture, WASAPI loopback, microphone capture or system-output capture.
- Never bypass DRM, login walls, paywalls, access controls, or provider restrictions. The user must have rights and authorisation to download the source.

### Preview
- Playback must be sample-rate-correct at common host rates (44.1, 48, 88.2 and 96 kHz).
- Stop at end-of-file and stop immediately when a different source is loaded.
- Audio-thread work must be bounded; no file I/O, allocation or blocking mutex waits in processBlock.

### Region selection
- Start and end are normalized to the source duration.
- Enforce end > start and clamp both boundaries to the file.
- Waveform handles, snap-to-zero-crossing and numeric time readouts.
- Export must preserve source sample rate and selected source samples.

### Export / DAW handoff
- WAV PCM 24-bit is the default export format.
- 16-bit, 32-bit and mono/stereo options.
- Exported file must be fully closed/flushed before initiating OS drag-and-drop.

### Persistence
- Save the source path and selection with the DAW project state.
- If the original file is missing when a project reopens, show a relink state rather than silently clearing state.

## Non-functional requirements
- Windows 10/11 x64, VST3, FL Studio and Cubase.
- JUCE 8.0.6, C++17, CMake, MSVC.
- Resizable interface with proportional layout; no clipped controls.
- No network calls, file I/O or downloader process management on the audio thread.

## Explicitly out of scope
- Recording browser or system audio in real time.
- DRM, login, paywall or access-control circumvention.
- Capturing protected streams or bypassing provider restrictions.
- Claiming host compatibility from CI alone.
