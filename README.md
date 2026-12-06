# CRAY LDR — SAMPLE GRABBER

VST3 audio-sampling workstation for importing audio sources the user is authorised to access, previewing them, selecting precise regions, exporting clips and dragging the rendered files into a DAW.

## Current development status

**Prototype v0.2 — source implementation in progress.** The current source includes local-file loading, waveform peak rendering, normalized start/end selection, selection-only preview, 24-bit WAV region export, file drag-and-drop handoff and source-path project-state persistence. These features still require a successful Windows build and in-host validation. No compiled or tested binary is claimed yet.

## Target platform

- Windows 10/11 x64
- VST3
- FL Studio and Cubase
- JUCE 8.0.6, C++17, CMake
- Visual Studio 2022 / MSVC
- GitHub Actions for reproducible builds and VST3 artifact publishing

## Current workflow

1. Load a supported local audio file.
2. Inspect its waveform.
3. Set start and end points with the selection controls.
4. Preview only the selected region through the plugin output.
5. Export the region as WAV PCM 24-bit.
6. Drag the rendered WAV from the plugin into FL Studio or Cubase.

## Source policy

The plugin must not bypass DRM, login walls, paywalls, access controls, or platform restrictions. It will not implement universal YouTube extraction. Supported sources are local files, direct audio URLs, and provider integrations only where the provider explicitly permits the requested access and use.

## Build

See [docs/BUILDING_WINDOWS.md](docs/BUILDING_WINDOWS.md). A successful GitHub Actions build should publish a downloadable VST3 artifact.

## Validation rule

A successful CI compile is not proof that the plugin works in FL Studio or Cubase. Host validation must be reported separately and only after an actual test in each DAW.


## CI validation
The `ci/validate-sample-grabber-v2` pull request validates the current Windows x64 VST3 implementation against JUCE 8.0.6.
