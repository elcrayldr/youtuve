# Native process-loopback test plan

Run on a real Windows 10 build 20348+ or Windows 11 machine.

1. Start a known audio-rendering test process and note its PID.
2. Run CrayProcessCapture.exe --capture <PID> capture.wav 10.
3. During capture, play audio from a second unrelated process.
4. Verify the WAV contains the target process audio and excludes the unrelated process.
5. Repeat with a target process that has a child process rendering audio; both should be captured.
6. Verify a silent target process produces silence rather than fabricated signal.
7. Open the WAV in an audio editor and verify it is valid PCM, 48 kHz, stereo, 16-bit.
8. Test repeated capture start/stop and inspect for truncated headers, hangs, or leaked processes.

Record OS build, test process, child-process behavior, file duration, and result.
A successful CI compile does not satisfy this test plan.
