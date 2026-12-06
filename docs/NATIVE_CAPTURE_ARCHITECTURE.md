# Native URL playback and process-loopback capture architecture

## Target design

The intended one-action workflow is:

1. The VST receives a URL and asks a dedicated native helper to start.
2. The helper owns an embedded WebView2 instance and its browser child processes.
3. The helper reports its root PID to the native capture engine.
4. The capture engine uses Windows process loopback in INCLUDE_TARGET_PROCESS_TREE mode.
5. The helper navigates to the URL and reports navigation/playback state.
6. On completion, capture is stopped, the WAV header is finalized, and the WAV path is returned to the VST.
7. The VST decodes the WAV into its existing waveform/selection/export workflow.

The capture engine must remain outside the VST real-time audio callback. IPC should use a local named pipe with explicit states and bounded messages.

## Implemented in this branch

- A standalone C++ process-loopback capture executable.
- Explicit target PID capture, including child-process render streams.
- 48 kHz, stereo, 16-bit PCM WAV output.
- A capture test plan to verify process isolation on a real Windows host.
- A separate CMake target and Windows CI build job.

## Not implemented yet

- WebView2 bootstrapper/runtime detection and installation strategy.
- Hidden WebView2 host process and URL navigation.
- Named-pipe IPC between VST and helper.
- Automatic start/stop based on navigation and media playback.
- Delivery of the resulting WAV into the VST.
- End-to-end tests against permitted public audio sources.

No claim is made that arbitrary video sites will autoplay or expose media. DRM, authentication, paywalls, provider terms, and browser restrictions are not bypassed. A CI compile of the capture harness does not prove that WebView2 audio is emitted by a descendant process; that relationship must be verified on Windows before wiring the VST workflow to it.
