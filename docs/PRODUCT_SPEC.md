# Product specification — v0.1

## Product objective
A VST3 sampler utility that lets a producer bring permitted audio into a project, audition it, isolate a region and export that region without leaving the DAW workflow.

## Primary user journey
1. Load a supported local audio file.
2. See a waveform overview.
3. Audition the source through the plugin's output.
4. Set precise start/end boundaries.
5. Export the region as a WAV file.
6. Drag the exported file from the plugin into the DAW.

## Functional requirements

### Import
- Initial milestone: local WAV, AIFF, FLAC, MP3 and OGG, subject to the decoders available in the JUCE build.
- Later milestone: direct audio URLs only when the endpoint permits access and the response is an audio stream/file.
- Show a clear error for unsupported, inaccessible or malformed sources.
- Never download or cache an entire video as a hidden side effect.

### Preview
- Playback must be sample-rate-correct at common host rates (44.1, 48, 88.2 and 96 kHz).
- Stop at end-of-file and stop immediately when a different source is loaded.
- Audio-thread work must be bounded; no file I/O, allocation or blocking mutex waits in processBlock.

### Region selection
- Start and end are normalized to the source duration.
- Enforce end > start and clamp both boundaries to the file.
- Next iteration: draggable waveform handles, zoom, snap-to-zero-crossing and numeric time readouts.
- Export must preserve source sample rate and selected source samples.

### Export / DAW handoff
- WAV PCM 24-bit is the default export format.
- Later: 16-bit, 32-bit float, mono/stereo options and configurable output folder.
- Exported file must be fully closed/flushed before initiating OS drag-and-drop.
- Keep a predictable filename and avoid overwriting without user confirmation.

### Persistence
- Save the source path and selection with the DAW project state.
- If the original file is missing when a project reopens, show a relink prompt rather than silently clearing state.

## Non-functional requirements
- Windows 10/11 x64, VST3, FL Studio and Cubase.
- JUCE 8.0.6, C++17, CMake, MSVC.
- Resizable interface with proportional layout; no clipped controls.
- No network calls from the audio thread.
- Clear separation between UI, source decoding, playback, selection and export.

## Explicitly out of scope
- Universal YouTube extraction.
- DRM, login, paywall or access-control circumvention.
- Recording protected streams or bypassing provider restrictions.
- Claiming host compatibility from CI alone.
