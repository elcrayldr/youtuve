# CRAY LDR Chrome Tab Capture companion

This is a bundled, adapted companion based on agenciaRSE/tab-audio-recorder (MIT). It captures only the selected Chrome tab, routes the captured stream back to playback, and exports PCM 16-bit WAV to:

`Downloads/CRAY LDR Sample Grabber/Captures/`

## Install (one-time)
1. Open `chrome://extensions`.
2. Enable Developer mode.
3. Choose **Load unpacked** and select this folder.
4. Open the desired tab. Use the extension popup's **RECORD THIS TAB**, or assign/use `Alt+Shift+U` in `chrome://extensions/shortcuts`.
5. Stop and save WAV.

## Important browser restriction
Chrome's `tabCapture` API requires a user gesture associated with the extension (the extension action or its registered command). A click inside the VST cannot grant that permission. This companion therefore does not pretend to start recording invisibly from the VST. A native bridge and a supported user-activation handoff are still required before the VST can control it end-to-end.

The current companion is a functional tab-to-WAV recorder; it is not yet wired to auto-import the resulting WAV into the VST.
