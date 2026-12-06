# Native process-loopback test plan

Windows CI runs `EndToEndSmokeTest.ps1` for the synthetic local HTML media path. Run the broader matrix below on a real Windows 10 build 20348+ or Windows 11 machine with WebView2 Evergreen Runtime installed.

## Process isolation

1. Start a known audio-rendering test process and note its PID.
2. Run `CrayProcessCapture.exe --capture <PID> capture.wav 10 stop.flag status.txt`.
3. During capture, play audio from a second unrelated process.
4. Verify the WAV contains the target process audio and excludes the unrelated process.
5. Repeat with a target process that has a child process rendering audio; both should be captured.
6. Verify a silent target process returns `NO_AUDIO` and does not produce a successful import.
7. Verify the status file transitions to `AUDIO_DETECTED` only after non-silent PCM samples arrive.
8. Create the stop flag while capture is running. Verify the helper exits promptly and the WAV header is finalized and decodable.
9. Test stop before navigation completes; verify the hidden host exits without leaving a capture child.
10. Inspect repeated starts/stops for truncated files, hangs, and leaked processes.

## VST integration

1. Build/install the VST3 bundle with both helper executables in `Contents/x86_64-win`.
2. Load the plugin in FL Studio and Cubase without changing the audio interface, Windows output device, or ASIO driver.
3. Paste a permitted public page URL and press DESCARGAR.
4. Verify no visible browser window appears, capture is armed before page playback is requested, the status light remains off until audio samples arrive, and then turns green. Verify the WebView2 profile folder is writable and its cookies/site state persist between captures.
5. Verify a finite HTML audio/video item finalizes capture automatically on `ended`; also press STOP CAPTURE to test manual finalization. Verify the final WAV loads into the waveform and IN/OUT, preview, export and drag-to-DAW remain functional.
6. Test a page requiring interaction/login and a page with no playable media; the plugin must report failure rather than present a silent file as success.

Record OS build, WebView2 Runtime version, DAW, source page, process tree behavior, file duration, RMS/peak and result. A successful CI compile does not satisfy this test plan.
