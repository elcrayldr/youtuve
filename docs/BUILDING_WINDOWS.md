# Build on Windows

## Requirements
- Windows 10/11 x64
- Visual Studio 2022 with the Desktop development with C++ workload
- CMake 3.22+
- Git
- Internet access for the first configure (JUCE is fetched at configure time)

## Configure and build

```powershell
cmake -S . -B build -A x64 -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release --target CRAY_LDR_SAMPLE_GRABBER_VST3 --parallel
```

The VST3 output is generated under build/CRAY_LDR_SAMPLE_GRABBER_artefacts/Release/VST3/. The GitHub Actions workflow stages yt-dlp.exe, ffmpeg.exe, ffprobe.exe and deno.exe into Contents/x86_64-win before publishing the artifact.

## Local runtime tools

For a local build, put yt-dlp.exe, ffmpeg.exe, deno.exe and (recommended) ffprobe.exe beside the VST3 module in Contents/x86_64-win, or in %APPDATA%\\CRAY LDR\\Sample Grabber\\Tools, or make them available on PATH. The plugin does not invoke a shell; it starts yt-dlp.exe directly with a structured argument list.

## Download validation

- Test a direct audio URL and a supported media page that you are authorised to download.
- Verify WAV and MP3 output selection.
- Verify progress updates and CANCEL DOWNLOAD terminates the child process.
- Verify successful output loads into the waveform and can be previewed, exported and dragged to the DAW.
- Test an unsupported URL and a source that denies access; errors must be visible and no access controls may be bypassed.

## Host validation

After a successful build:
1. Open FL Studio and run a plugin rescan.
2. Insert CRAY LDR Sample Grabber on an instrument channel.
3. Load a short local WAV and confirm the preview is audible.
4. Import an authorised test URL, then confirm the waveform and WAV/MP3 output.
5. Export a short selection and drag the resulting WAV into the Playlist.
6. Repeat in Cubase.

Record the exact DAW version, plugin build commit and test result. CI success alone is not host validation.

## Third-party components

- JUCE 8.0.6: https://github.com/juce-framework/JUCE
- yt-dlp: https://github.com/yt-dlp/yt-dlp (Unlicense)
- Deno: https://github.com/denoland/deno (MIT; required by yt-dlp for full YouTube JavaScript challenge support)
- FFmpeg: https://ffmpeg.org/ (the CI package uses an LGPL build; retain its license and corresponding source notices with redistributed binaries)
