# Build on Windows

## Requirements
- Windows 10/11 x64
- Visual Studio 2022 with the Desktop development with C++ workload
- CMake 3.22+
- Git
- Internet access for the first configure (JUCE is fetched at configure time)

## Configure

Open **x64 Native Tools Command Prompt for VS 2022** or PowerShell with CMake available:

```powershell
cmake -S . -B build -A x64 -DCMAKE_BUILD_TYPE=Release
```

## Build the VST3

```powershell
cmake --build build --config Release --target CRAY_LDR_SAMPLE_GRABBER_VST3 --parallel
```

The VST3 output is generated under the build tree. With `COPY_PLUGIN_AFTER_BUILD TRUE`, JUCE also attempts to copy the built plugin to the standard VST3 directory.

## Host validation

After a successful build:
1. Open FL Studio and run a plugin rescan.
2. Insert **CRAY LDR Sample Grabber** on an instrument channel.
3. Load a short WAV and confirm the preview is audible.
4. Export a short selection and drag the resulting WAV into the Playlist.
5. Repeat in Cubase.

Record the exact DAW version, plugin build commit and test result. CI success alone is not host validation.
