# CRAY LDR Process Capture — native proof of concept

Command line:

    CrayProcessCapture.exe --capture <PID> <output.wav> <seconds>

This test harness captures the specified process and its child-process tree through
ActivateAudioInterfaceAsync with AUDIOCLIENT_ACTIVATION_TYPE_PROCESS_LOOPBACK.
It does not open the default Windows render endpoint and does not record unrelated
applications.

## Requirements

- Windows 10 build 20348 or later.
- Windows SDK with audioclientactivationparams.h.
- Visual Studio 2022 / MSVC.
- The target process must actually render audio. A silent process produces silence.

## Current scope

This is a capture-engine test harness, not yet the finished URL-to-WAV workflow.
It deliberately accepts a PID so the capture engine can be tested without claiming
that WebView2 process ownership, autoplay, DRM-protected media, or VST/helper IPC
integration have already been solved.

The next integration stage is to launch a dedicated WebView2 helper, pass its root PID
to this capture engine, and return a finalized WAV plus progress/state messages to
the VST over a named pipe. Do not use endpoint loopback as a substitute.
