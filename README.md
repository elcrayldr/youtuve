# CRAY LDR — SAMPLE GRABBER

VST3 audio-sampling workstation for importing audio sources the user is authorised to access, previewing them, selecting precise regions, exporting clips and dragging the rendered files into a DAW.

## Current development status

**Phase 0 — project foundation.** Product requirements and implementation boundaries are being established. No compiled plugin or working binary is claimed at this stage.

## Target platform

- Windows 10/11 x64
- VST3
- FL Studio and Cubase
- JUCE 8.0.6, C++17, CMake
- Visual Studio 2022 / MSVC
- GitHub Actions for reproducible builds

## Core workflow

1. Load a local audio file or a direct audio URL that permits access.
2. Inspect its waveform and audition it inside the plugin.
3. Set start and end points with sample-accurate bounds.
4. Export the selected region as WAV (PCM 16/24/32-bit or float where supported).
5. Drag the rendered WAV from the plugin into FL Studio or Cubase.

## Source policy

The plugin must not bypass DRM, login walls, paywalls, access controls, or platform restrictions. It will not implement universal YouTube extraction. Supported sources are local files, direct audio URLs, and provider integrations only where the provider explicitly permits the requested access and use.

## Build

The project uses CMake and JUCE. See `docs/TECHNICAL_ARCHITECTURE.md` and `docs/PRODUCT_SPEC.md` before implementation.

## Validation rule

A successful CI compile is not proof that the plugin works in FL Studio or Cubase. Host validation must be reported separately and only after an actual test in each DAW.
