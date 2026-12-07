#include "PluginEditor.h"
#include <cmath>
#include <array>
#include <thread>
#include <cstring>
#if JUCE_WINDOWS
 #include <Windows.h>
#endif

namespace
{
#if JUCE_WINDOWS
juce::File getSampleGrabberModuleDirectory()
{
    HMODULE module = nullptr;
    const auto address = reinterpret_cast<LPCWSTR> (&getSampleGrabberModuleDirectory);
    if (! GetModuleHandleExW (GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                              address, &module))
        return {};
    wchar_t path[MAX_PATH] {};
    const auto length = GetModuleFileNameW (module, path, MAX_PATH);
    return length > 0 && length < MAX_PATH ? juce::File (juce::String (path)).getParentDirectory() : juce::File();
}
#endif
}

SampleGrabberAudioProcessorEditor::SampleGrabberAudioProcessorEditor (SampleGrabberAudioProcessor& p)
    : AudioProcessorEditor (&p), audioProcessor (p)
{
    setSize (820, 640);
    setResizable (true, true);
    setResizeLimits (700, 600, 1400, 1000);

    for (juce::TextButton* button : { static_cast<juce::TextButton*> (&loadButton), &fetchUrlButton, &previewButton, &stopButton, &exportButton })
        addAndMakeVisible (*button);

    addAndMakeVisible (fileLabel);
    addAndMakeVisible (urlInput);
    urlInput.setTextToShowWhenEmpty ("PEGA UN ENLACE DE AUDIO O PÁGINA", juce::Colour::fromRGB (190, 196, 177));
    urlInput.setColour (juce::TextEditor::backgroundColourId, juce::Colour::fromRGB (24, 47, 34));
    urlInput.setColour (juce::TextEditor::textColourId, juce::Colour::fromRGB (245, 241, 220));
    urlInput.setColour (juce::TextEditor::outlineColourId, juce::Colour::fromRGB (230, 226, 204));
    urlInput.setColour (juce::TextEditor::focusedOutlineColourId, juce::Colour::fromRGB (255, 249, 224));
    urlInput.setFont (juce::FontOptions (13.0f).withName ("Segoe Print"));
    fileLabel.setText ("No audio loaded", juce::dontSendNotification);
    fileLabel.setColour (juce::Label::textColourId, juce::Colour::fromRGB (245, 241, 220));
    fileLabel.setFont (juce::FontOptions (13.0f).withName ("Segoe Print"));
    fileLabel.setJustificationType (juce::Justification::centredLeft);

    for (auto* slider : { &startSlider, &endSlider })
    {
        addAndMakeVisible (*slider);
        slider->setSliderStyle (juce::Slider::LinearHorizontal);
        slider->setTextBoxStyle (juce::Slider::TextBoxRight, false, 78, 24);
        slider->setNumDecimalPlacesToDisplay (4);
    }

    startSlider.setRange (0.0, 0.99999, 0.00001);
    endSlider.setRange (0.00001, 1.0, 0.00001);
    startSlider.setValue (audioProcessor.getSelectionStart());
    endSlider.setValue (audioProcessor.getSelectionEnd());

    for (auto* label : { &startLabel, &endLabel, &selectionInfo })
    {
        addAndMakeVisible (*label);
        label->setColour (juce::Label::textColourId, juce::Colour::fromRGB (235, 231, 210));
        label->setFont (juce::FontOptions (12.0f).withName ("Segoe Print"));
    }
    startLabel.setText ("START", juce::dontSendNotification);
    endLabel.setText ("END", juce::dontSendNotification);
    selectionInfo.setJustificationType (juce::Justification::centredRight);
    selectionInfo.setFont (juce::FontOptions (11.0f).withName ("Segoe Print"));

    addAndMakeVisible (snapButton);
    addAndMakeVisible (monoButton);
    snapButton.setToggleState (true, juce::dontSendNotification);

    addAndMakeVisible (bitDepthBox);
    bitDepthBox.addItem ("16-bit WAV", 16);
    bitDepthBox.addItem ("24-bit WAV", 24);
    bitDepthBox.addItem ("32-bit WAV", 32);
    bitDepthBox.setSelectedId (24);

    const auto chalk = juce::Colour::fromRGB (244, 240, 218);
    const auto board = juce::Colour::fromRGB (29, 57, 41);
    for (juce::TextButton* button : { static_cast<juce::TextButton*> (&loadButton), &fetchUrlButton, &previewButton, &stopButton, &exportButton })
    {
        button->setColour (juce::TextButton::buttonColourId, board.brighter (0.12f));
        button->setColour (juce::TextButton::buttonOnColourId, juce::Colour::fromRGB (74, 105, 68));
        button->setColour (juce::TextButton::textColourOffId, chalk);
        button->setColour (juce::TextButton::textColourOnId, chalk);
        button->setLookAndFeel (nullptr);
    }
    for (auto* toggle : { &snapButton, &monoButton })
        toggle->setColour (juce::ToggleButton::textColourId, chalk);
    bitDepthBox.setColour (juce::ComboBox::backgroundColourId, board);
    bitDepthBox.setColour (juce::ComboBox::textColourId, chalk);
    bitDepthBox.setColour (juce::ComboBox::outlineColourId, chalk.withAlpha (0.8f));
    for (auto* slider : { &startSlider, &endSlider })
    {
        slider->setColour (juce::Slider::thumbColourId, chalk);
        slider->setColour (juce::Slider::trackColourId, chalk.withAlpha (0.75f));
        slider->setColour (juce::Slider::backgroundColourId, juce::Colour::fromRGB (15, 35, 25));
        slider->setColour (juce::Slider::textBoxTextColourId, chalk);
        slider->setColour (juce::Slider::textBoxBackgroundColourId, board);
        slider->setColour (juce::Slider::textBoxOutlineColourId, chalk.withAlpha (0.7f));
    }

    startSlider.onValueChange = [this]
    {
        if (startSlider.getValue() >= endSlider.getValue())
            endSlider.setValue (juce::jmin (1.0, startSlider.getValue() + 0.00001), juce::dontSendNotification);
        audioProcessor.setSelection (startSlider.getValue(), endSlider.getValue());
        updateSelectionReadout();
        repaint();
    };
    endSlider.onValueChange = [this]
    {
        if (endSlider.getValue() <= startSlider.getValue())
            startSlider.setValue (juce::jmax (0.0, endSlider.getValue() - 0.00001), juce::dontSendNotification);
        audioProcessor.setSelection (startSlider.getValue(), endSlider.getValue());
        updateSelectionReadout();
        repaint();
    };

    loadButton.onClick = [this] { chooseAudioFile(); };
    fetchUrlButton.onClick = [this] { fetchDirectAudioUrl(); };
    previewButton.onClick = [this]
    {
        audioProcessor.startPreview (startSlider.getValue(), endSlider.getValue());
    };
    stopButton.onClick = [this]
    {
        if (captureInProgress) requestCaptureStop();
        else audioProcessor.stopPreview();
    };
    exportButton.onClick = [this]
    {
        if (exportSelectionToFile())
            fileLabel.setText ("WAV EXPORTED — DRAG TO DAW", juce::dontSendNotification);
    };
    exportButton.setDragCallback ([this] { exportAndDrag(); });

    updateSelectionReadout();
    startTimerHz (12);
}

juce::Rectangle<int> SampleGrabberAudioProcessorEditor::getWaveformBounds() const
{
    return { 36, 195, getWidth() - 72, 220 };
}

void SampleGrabberAudioProcessorEditor::paint (juce::Graphics& g)
{
    const auto bounds = getLocalBounds().toFloat();
    const auto chalk = juce::Colour::fromRGB (245, 241, 220);
    const auto board = juce::Colour::fromRGB (30, 59, 42);

    g.fillAll (juce::Colour::fromRGB (17, 19, 17));

    // Layered, worn timber frame.
    g.setColour (juce::Colour::fromRGB (75, 43, 25));
    g.fillRoundedRectangle (bounds.reduced (5.0f), 13.0f);
    g.setColour (juce::Colour::fromRGB (137, 91, 52));
    g.drawRoundedRectangle (bounds.reduced (7.0f), 11.0f, 5.0f);
    g.setColour (juce::Colour::fromRGB (184, 137, 82).withAlpha (0.72f));
    g.drawRoundedRectangle (bounds.reduced (13.0f), 8.0f, 1.5f);
    juce::Random woodNoise (0x4c4452);
    for (int i = 0; i < 34; ++i)
    {
        const auto x = 15.0f + woodNoise.nextFloat() * (getWidth() - 30.0f);
        const auto y = (i % 2 == 0 ? 10.0f : getHeight() - 10.0f) + woodNoise.nextFloat() * 5.0f;
        g.setColour (juce::Colour::fromRGB (35, 22, 14).withAlpha (0.18f));
        g.drawLine (x, y, x + 12.0f + woodNoise.nextFloat() * 45.0f, y + 0.7f, 1.0f);
    }

    // Chalkboard surface and subtle deterministic chalk dust.
    auto boardBounds = bounds.reduced (21.0f);
    g.setColour (board.darker (0.35f));
    g.fillRoundedRectangle (boardBounds, 5.0f);
    g.setColour (board);
    g.fillRoundedRectangle (boardBounds.reduced (3.0f), 4.0f);
    juce::Random dust (0x51a1c0);
    for (int i = 0; i < 1250; ++i)
    {
        const auto x = boardBounds.getX() + 8.0f + dust.nextFloat() * (boardBounds.getWidth() - 16.0f);
        const auto y = boardBounds.getY() + 8.0f + dust.nextFloat() * (boardBounds.getHeight() - 16.0f);
        const auto radius = 0.25f + dust.nextFloat() * 0.85f;
        g.setColour (chalk.withAlpha (0.025f + dust.nextFloat() * 0.055f));
        g.fillEllipse (x, y, radius, radius);
    }

    g.setColour (chalk.withAlpha (0.92f));
    g.setFont (juce::FontOptions (31.0f, juce::Font::bold).withName ("Segoe Print"));
    g.drawText ("CRAY LDR", 35, 27, 330, 43, juce::Justification::left);
    g.setFont (juce::FontOptions (13.0f).withName ("Segoe Print"));
    g.drawText ("SAMPLE GRABBER  /  AUDIO REGION WORKSTATION", 39, 72, 550, 23,
                juce::Justification::left);
    g.setColour (captureAudioDetected ? juce::Colour::fromRGB (112, 205, 124) : chalk.withAlpha (0.25f));
    g.fillEllipse (static_cast<float> (getWidth() - 57), 49.0f, 9.0f, 9.0f);

    // Hand-drawn chalk underline and small dust flecks around the title.
    g.setColour (chalk.withAlpha (0.72f));
    g.drawLine (37.0f, 98.0f, 356.0f, 96.5f, 1.4f);
    g.drawLine (39.0f, 100.0f, 350.0f, 99.0f, 0.55f);
    juce::Random titleDust (0x77aa);
    for (int i = 0; i < 42; ++i)
    {
        const auto x = 36.0f + titleDust.nextFloat() * 326.0f;
        const auto y = 89.0f + titleDust.nextFloat() * 14.0f;
        g.setColour (chalk.withAlpha (0.12f));
        g.fillEllipse (x, y, 0.8f, 0.8f);
    }

    // Waveform panel framed as a chalk sketch.
    const auto wave = getWaveformBounds();
    g.setColour (juce::Colour::fromRGB (16, 39, 27).withAlpha (0.96f));
    g.fillRoundedRectangle (wave.toFloat(), 3.0f);
    g.setColour (chalk.withAlpha (0.82f));
    g.drawRoundedRectangle (wave.toFloat().reduced (1.0f), 3.0f, 1.25f);
    for (int division = 1; division < 8; ++division)
    {
        const auto x = wave.getX() + wave.getWidth() * division / 8;
        g.setColour (chalk.withAlpha (0.10f));
        g.drawVerticalLine (x, static_cast<float> (wave.getY() + 5),
                            static_cast<float> (wave.getBottom() - 5));
    }

    if (audioProcessor.hasSourceAudio())
    {
        const auto startX = wave.getX() + juce::roundToInt (startSlider.getValue() * wave.getWidth());
        const auto endX = wave.getX() + juce::roundToInt (endSlider.getValue() * wave.getWidth());
        g.setColour (juce::Colour::fromRGB (205, 218, 164).withAlpha (0.12f));
        g.fillRect (juce::Rectangle<int> (startX, wave.getY(), juce::jmax (1, endX - startX), wave.getHeight()));

        const auto peaks = audioProcessor.getWaveformPeaks (wave.getWidth());
        const auto mid = wave.getCentreY();
        juce::Random waveformDust (0x91c2);
        for (int x = 0; x < peaks.size(); ++x)
        {
            const auto peak = juce::jlimit (0.0f, 1.0f, peaks.getReference (x));
            const auto height = juce::jmax (1.0f, peak * static_cast<float> (wave.getHeight()) * 0.44f);
            const auto px = wave.getX() + x;
            g.setColour (chalk.withAlpha (0.83f));
            g.drawVerticalLine (px, static_cast<float> (mid) - height,
                                static_cast<float> (mid) + height);
            if (x % 3 == 0)
            {
                g.setColour (chalk.withAlpha (0.20f));
                g.fillEllipse (static_cast<float> (px) + waveformDust.nextFloat(),
                               static_cast<float> (mid) - height - 1.0f, 1.0f, 1.0f);
            }
        }

        g.setColour (chalk);
        g.drawLine (static_cast<float> (startX), static_cast<float> (wave.getY() + 2),
                    static_cast<float> (startX), static_cast<float> (wave.getBottom() - 2), 1.8f);
        g.drawLine (static_cast<float> (endX), static_cast<float> (wave.getY() + 2),
                    static_cast<float> (endX), static_cast<float> (wave.getBottom() - 2), 1.8f);
        g.fillEllipse (static_cast<float> (startX - 4), static_cast<float> (wave.getY() + 7), 8.0f, 8.0f);
        g.fillEllipse (static_cast<float> (endX - 4), static_cast<float> (wave.getY() + 7), 8.0f, 8.0f);
    }
    else
    {
        g.setColour (chalk.withAlpha (0.76f));
        g.setFont (juce::FontOptions (14.0f).withName ("Segoe Print"));
        g.drawText ("OPEN AUDIO  •  WAV / AIFF / FLAC / OGG",
                    wave, juce::Justification::centred);
    }

    g.setColour (chalk.withAlpha (0.55f));
    g.setFont (juce::FontOptions (10.0f).withName ("Segoe Print"));
    g.drawText ("IN / OUT  •  PREVIEW  •  WAV EXPORT",
                35, getHeight() - 38, getWidth() - 70, 18, juce::Justification::centred);
}
void SampleGrabberAudioProcessorEditor::resized()
{
    const auto width = getWidth();
    const auto contentWidth = width - 72;

    loadButton.setButtonText ("OPEN FILE");
    fetchUrlButton.setButtonText ("DESCARGAR");
    previewButton.setButtonText (audioProcessor.isPreviewing() ? "PLAYING..." : "PLAY");
    stopButton.setButtonText ("STOP");
    exportButton.setButtonText ("DRAG TO DAW");

    loadButton.setBounds (36, 105, 118, 30);
    fileLabel.setBounds (166, 105, contentWidth - 130, 30);

    urlInput.setBounds (36, 145, width - 214, 38);
    fetchUrlButton.setBounds (width - 166, 145, 130, 38);

    // IN / OUT are dragged directly on the waveform; legacy sliders are hidden.
    startLabel.setVisible (false);
    endLabel.setVisible (false);
    startSlider.setVisible (false);
    endSlider.setVisible (false);
    selectionInfo.setBounds (36, 425, contentWidth, 28);

    auto options = juce::Rectangle<int> (36, 466, contentWidth, 32);
    snapButton.setBounds (options.removeFromLeft (145));
    monoButton.setBounds (options.removeFromLeft (92));
    bitDepthBox.setBounds (options.removeFromLeft (132).reduced (2, 1));

    auto actions = juce::Rectangle<int> (36, 520, contentWidth, 48);
    previewButton.setBounds (actions.removeFromLeft (112));
    actions.removeFromLeft (10);
    stopButton.setBounds (actions.removeFromLeft (82));
    actions.removeFromLeft (12);
    exportButton.setBounds (actions);
}
void SampleGrabberAudioProcessorEditor::updateSelectionReadout()
{
    const auto startSeconds = audioProcessor.getSourceDurationSeconds() * startSlider.getValue();
    const auto endSeconds = audioProcessor.getSourceDurationSeconds() * endSlider.getValue();
    const auto duration = juce::jmax (0.0, endSeconds - startSeconds);
    selectionInfo.setText ("IN  " + juce::String (startSeconds, 3) + " s    OUT  "
        + juce::String (endSeconds, 3) + " s    LENGTH  " + juce::String (duration, 3)
        + " s    SOURCE  " + juce::String (audioProcessor.getSourceSampleRate(), 0) + " Hz",
        juce::dontSendNotification);
}

void SampleGrabberAudioProcessorEditor::setSelectionFromWaveform (int x)
{
    const auto wave = getWaveformBounds();
    auto position = juce::jlimit (0.0, 1.0,
        static_cast<double> (x - wave.getX()) / static_cast<double> (wave.getWidth()));

    if (snapButton.getToggleState())
        position = audioProcessor.snapToNearestZeroCrossing (position);

    if (draggingStart)
        startSlider.setValue (juce::jmin (position, endSlider.getValue() - 0.00001));
    else if (draggingEnd)
        endSlider.setValue (juce::jmax (position, startSlider.getValue() + 0.00001));
}

void SampleGrabberAudioProcessorEditor::mouseDown (const juce::MouseEvent& event)
{
    const auto wave = getWaveformBounds();
    if (! audioProcessor.hasSourceAudio() || ! wave.contains (event.getPosition()))
        return;

    const auto startX = wave.getX() + juce::roundToInt (startSlider.getValue() * wave.getWidth());
    const auto endX = wave.getX() + juce::roundToInt (endSlider.getValue() * wave.getWidth());
    const auto distanceStart = std::abs (event.x - startX);
    const auto distanceEnd = std::abs (event.x - endX);

    draggingStart = distanceStart <= distanceEnd;
    draggingEnd = ! draggingStart;
    setSelectionFromWaveform (event.x);
}

void SampleGrabberAudioProcessorEditor::mouseDrag (const juce::MouseEvent& event)
{
    if (draggingStart || draggingEnd)
        setSelectionFromWaveform (event.x);
}

void SampleGrabberAudioProcessorEditor::mouseUp (const juce::MouseEvent&)
{
    draggingStart = false;
    draggingEnd = false;
}

SampleGrabberAudioProcessorEditor::~SampleGrabberAudioProcessorEditor()
{
    if (captureInProgress)
    {
        requestCaptureStop();
        if (! webCaptureProcess.waitForProcessToFinish (6000))
        {
            // The helper host owns a kill-on-close job for its capture child.
            // If shutdown stalls, killing the host also terminates that child.
            webCaptureProcess.kill();
            webCaptureProcess.waitForProcessToFinish (1000);
        }
    }
}

void SampleGrabberAudioProcessorEditor::timerCallback()
{
    const auto path = audioProcessor.getLoadedFilePath();
    const auto name = audioProcessor.getLoadedFileName();
    if (! captureInProgress && ! captureFailed)
    {
        if (name.isNotEmpty() && ! juce::File (path).existsAsFile())
            fileLabel.setText ("MISSING: " + name + "  —  LOAD AUDIO TO RELINK", juce::dontSendNotification);
        else
            fileLabel.setText (name.isNotEmpty() ? name : "No audio loaded", juce::dontSendNotification);
    }

    previewButton.setButtonText (audioProcessor.isPreviewing() ? "PLAYING..." : "PLAY");
    previewButton.setEnabled (audioProcessor.hasSourceAudio());
    stopButton.setButtonText (captureInProgress ? "STOP CAPTURE" : "STOP");
    stopButton.setEnabled (captureInProgress || audioProcessor.isPreviewing());
    if (captureInProgress)
    {
        const auto captureStatus = captureStatusFile.loadFileAsString().trim();
        const bool audioDetected = captureStatus == "AUDIO_DETECTED";
        if (audioDetected != captureAudioDetected)
        {
            captureAudioDetected = audioDetected;
            repaint();
        }
        if (! webCaptureProcess.isRunning())
            finishWebCapture();
    }
    exportButton.setEnabled (audioProcessor.hasSourceAudio());
    exportButton.setColour (juce::TextButton::buttonColourId, audioProcessor.hasSourceAudio()
        ? juce::Colour::fromRGB (66, 94, 57) : juce::Colour::fromRGB (34, 48, 37));
    updateSelectionReadout();
}

void SampleGrabberAudioProcessorEditor::chooseAudioFile()
{
    auto chooser = std::make_shared<juce::FileChooser> (
        "Load or relink audio", juce::File{}, "*.wav;*.aif;*.aiff;*.flac;*.ogg");
    juce::Component::SafePointer<SampleGrabberAudioProcessorEditor> safeThis (this);
    chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
        [safeThis, chooser] (const juce::FileChooser& fc)
        {
            if (safeThis == nullptr)
                return;

            const auto file = fc.getResult();
            if (! file.existsAsFile())
                return;

            safeThis->audioProcessor.stopPreview();
            if (! safeThis->audioProcessor.loadAudioFile (file))
            {
                juce::AlertWindow::showMessageBoxAsync (juce::AlertWindow::WarningIcon,
                    "Sample Grabber", "The file could not be decoded or exceeds the 1 GB decoded-memory safety limit.");
                return;
            }

            safeThis->captureFailed = false;
            safeThis->startSlider.setValue (0.0, juce::dontSendNotification);
            safeThis->endSlider.setValue (1.0, juce::dontSendNotification);
            safeThis->audioProcessor.setSelection (0.0, 1.0);
            safeThis->updateSelectionReadout();
            safeThis->repaint();
        });
}

bool SampleGrabberAudioProcessorEditor::startWebCapture (const juce::String& address)
{
#if JUCE_WINDOWS
    const auto moduleDir = getSampleGrabberModuleDirectory();
    const auto hostExe = moduleDir.getChildFile ("CrayWebCaptureHost.exe");
    if (! hostExe.existsAsFile())
    {
        captureFailed = true;
        fileLabel.setText ("Capture helper missing beside VST3 module", juce::dontSendNotification);
        return false;
    }
    const auto downloads = juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory)
        .getChildFile ("CRAY LDR").getChildFile ("Sample Grabber").getChildFile ("Downloads");
    if (downloads.createDirectory().failed())
    {
        captureFailed = true;
        fileLabel.setText ("Capture download folder could not be created", juce::dontSendNotification);
        return false;
    }
    const auto unique = juce::String (juce::Time::getMillisecondCounter()) + "_"
                      + juce::String (juce::Random::getSystemRandom().nextInt());
    captureOutputFile = downloads.getChildFile ("capture_" + unique + ".wav");
    captureStopFile = downloads.getChildFile ("capture_" + unique + ".stop");
    captureStatusFile = downloads.getChildFile ("capture_" + unique + ".status");
    captureStopFile.deleteFile();
    captureStatusFile.deleteFile();
    captureAudioDetected = false;
    juce::StringArray args { hostExe.getFullPathName(), address, captureOutputFile.getFullPathName(),
                             "3600", captureStopFile.getFullPathName(), captureStatusFile.getFullPathName() };
    if (! webCaptureProcess.start (args))
    {
        captureFailed = true;
        fileLabel.setText ("Could not start hidden WebView2 host", juce::dontSendNotification);
        return false;
    }
    captureInProgress = true;
    captureStopRequested = false;
    captureFailed = false;
    fetchUrlButton.setEnabled (false);
    fileLabel.setText ("Opening page / waiting for audio...", juce::dontSendNotification);
    return true;
#else
    juce::ignoreUnused (address);
    return false;
#endif
}

void SampleGrabberAudioProcessorEditor::requestCaptureStop()
{
    if (! captureInProgress || captureStopRequested)
        return;
    captureStopRequested = true;
    captureStopFile.replaceWithText ("stop");
    fileLabel.setText ("Finalizing WAV...", juce::dontSendNotification);
}

void SampleGrabberAudioProcessorEditor::finishWebCapture()
{
    captureInProgress = false;
    captureAudioDetected = false;
    repaint();
    fetchUrlButton.setEnabled (true);
    const auto exitCode = webCaptureProcess.getExitCode();
    if (exitCode == 0 && captureOutputFile.existsAsFile() && captureOutputFile.getSize() > 44
        && audioProcessor.loadAudioFile (captureOutputFile))
    {
        startSlider.setValue (0.0, juce::dontSendNotification);
        endSlider.setValue (1.0, juce::dontSendNotification);
        audioProcessor.setSelection (0.0, 1.0);
        updateSelectionReadout();
        captureFailed = false;
        fileLabel.setText (audioProcessor.getLoadedFileName(), juce::dontSendNotification);
        repaint();
    }
    else
    {
        captureFailed = true;
        const auto status = captureStatusFile.loadFileAsString().trim();
        juce::String reason = "No decodable audio was captured.";
        if (status == "WEBVIEW2_INIT_FAILED")
            reason = "Microsoft Edge WebView2 Runtime could not be initialized. Install or repair the Evergreen Runtime.";
        else if (status == "NAVIGATION_FAILED")
            reason = "The page could not be loaded. Check the URL, network access, and any site restrictions.";
        else if (status == "HELPER_MISSING")
            reason = "The native capture helper is missing from the VST3 module folder. Reinstall the complete plugin package.";
        else if (status == "ERROR_88890010")
            reason = "The Windows Audio service (Audiosrv) is not running. Start the Windows Audio service and try again.";
        else if (status == "CAPTURE_START_FAILED" || status == "ERROR" || status.startsWith ("ERROR_"))
            reason = "Windows process-loopback capture failed (" + status + "). Check Windows audio services and process-loopback support.";
        else if (status == "NO_AUDIO")
            reason = "The page loaded, but no non-silent audio was detected. The player may require interaction or may not expose capturable audio.";
        else if (status == "STOPPED" || captureStopRequested)
            reason = "Capture was stopped before valid audio was detected.";
        fileLabel.setText ("CAPTURE FAILED", juce::dontSendNotification);
        juce::AlertWindow::showMessageBoxAsync (juce::AlertWindow::WarningIcon, "Sample Grabber",
            reason + " DRM and provider restrictions are not bypassed.");
    }
    captureStopFile.deleteFile();
    captureStatusFile.deleteFile();
}

void SampleGrabberAudioProcessorEditor::fetchDirectAudioUrl()
{
    const auto address = urlInput.getText().trim();
    const juce::URL sourceUrl (address);
    const auto scheme = sourceUrl.getScheme().toLowerCase();

    if (! sourceUrl.isWellFormed() || (scheme != "https" && scheme != "http"))
    {
        juce::AlertWindow::showMessageBoxAsync (juce::AlertWindow::WarningIcon,
            "Sample Grabber", "Enter a valid HTTP or HTTPS URL to an audio file or a supported media page.");
        return;
    }

    auto extension = juce::File (sourceUrl.getFileName()).getFileExtension()
                         .toLowerCase().trimCharactersAtStart (".");
    const bool directAudioFile = extension == "wav" || extension == "aif" || extension == "aiff"
                              || extension == "flac" || extension == "ogg";
    if (! directAudioFile)
    {
        startWebCapture (address);
        return;
    }
    const auto downloads = juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory)
        .getChildFile ("CRAY LDR").getChildFile ("Sample Grabber").getChildFile ("Downloads");

    if (downloads.createDirectory().failed())
    {
        juce::AlertWindow::showMessageBoxAsync (juce::AlertWindow::WarningIcon,
            "Sample Grabber", "The download folder could not be created.");
        return;
    }

    const auto unique = juce::String (juce::Time::getMillisecondCounter())
                      + "_" + juce::String (juce::Random::getSystemRandom().nextInt());
    const juce::File temporaryFile = downloads.getChildFile ("remote_" + unique + ".part");

    captureFailed = false;
    fetchUrlButton.setEnabled (false);
    fileLabel.setText ("Downloading direct audio URL...", juce::dontSendNotification);

    juce::Component::SafePointer<SampleGrabberAudioProcessorEditor> safeThis (this);
    std::thread ([safeThis, sourceUrl, temporaryFile, extension, unique]
    {
        juce::String error;
        juce::String contentType;
        juce::String finalExtension = extension;
        juce::StringPairArray responseHeaders;
        int statusCode = 0;

        const auto options = juce::URL::InputStreamOptions (juce::URL::ParameterHandling::inAddress)
            .withConnectionTimeoutMs (15000)
            .withNumRedirectsToFollow (5)
            .withResponseHeaders (&responseHeaders)
            .withStatusCode (&statusCode);

        auto input = sourceUrl.createInputStream (options);
        if (input == nullptr)
        {
            error = "The URL could not be opened. Check the address and server permissions.";
        }
        else if (statusCode != 0 && (statusCode < 200 || statusCode >= 300))
        {
            error = "The server returned HTTP " + juce::String (statusCode) + ".";
        }
        else
        {
            const auto keys = responseHeaders.getAllKeys();
            for (const auto& key : keys)
                if (key.equalsIgnoreCase ("Content-Type"))
                    contentType = responseHeaders.getValue (key, {}).upToFirstOccurrenceOf (";", false, false).trim();

            // Do not trust the URL suffix or server MIME type: many legitimate
            // direct-audio hosts use opaque URLs or generic content types.
            // Download first, then identify the actual container from its signature.
            std::unique_ptr<juce::FileOutputStream> output (temporaryFile.createOutputStream());
                if (output == nullptr)
                {
                    error = "The audio could not be written to the download folder.";
                }
                else
                {
                    std::array<char, 65536> buffer {};
                    int64_t totalBytes = 0;
                    bool writeOk = true;
                    constexpr int64_t maxDownloadBytes = 512ll * 1024ll * 1024ll;

                    for (;;)
                    {
                        const auto bytesRead = input->read (buffer.data(), static_cast<int> (buffer.size()));
                        if (bytesRead <= 0)
                            break;

                        totalBytes += bytesRead;
                        if (totalBytes > maxDownloadBytes)
                        {
                            error = "The direct audio file exceeds the 512 MB download limit.";
                            writeOk = false;
                            break;
                        }

                        if (! output->write (buffer.data(), static_cast<size_t> (bytesRead)))
                        {
                            error = "A disk write error interrupted the download.";
                            writeOk = false;
                            break;
                        }
                    }

                    if (writeOk && totalBytes < 12)
                    {
                        error = "The server returned an empty or incomplete audio file.";
                        writeOk = false;
                    }

                    if (writeOk)
                        output->flush();

                    output.reset();

                    if (writeOk && (! temporaryFile.existsAsFile() || temporaryFile.getSize() < 12))
                    {
                        error = "The downloaded audio could not be flushed to disk.";
                        writeOk = false;
                    }

                    // Identify WAV, AIFF/AIFC, FLAC or OGG by file signature.
                    // This accepts direct-file URLs without an extension while
                    // still rejecting HTML pages and unrelated downloads.
                    if (writeOk)
                    {
                        juce::FileInputStream signatureInput (temporaryFile);
                        char header[12] {};
                        const auto bytesForSignature = signatureInput.read (header, 12);
                        const auto hasSignature = [header, bytesForSignature] (const char* id, int offset, int length)
                        {
                            return bytesForSignature >= offset + length
                                && std::memcmp (header + offset, id, static_cast<size_t> (length)) == 0;
                        };

                        if (hasSignature ("RIFF", 0, 4) && hasSignature ("WAVE", 8, 4))
                            finalExtension = "wav";
                        else if (hasSignature ("FORM", 0, 4)
                                 && (hasSignature ("AIFF", 8, 4) || hasSignature ("AIFC", 8, 4)))
                            finalExtension = "aiff";
                        else if (hasSignature ("fLaC", 0, 4))
                            finalExtension = "flac";
                        else if (hasSignature ("OggS", 0, 4))
                            finalExtension = "ogg";
                        else
                        {
                            error = "The URL did not return a supported audio file. Use a direct WAV, AIFF, FLAC or OGG file URL.";
                            writeOk = false;
                        }
                    }

                    input.reset();

                    if (writeOk)
                    {
                        const auto finalFile = temporaryFile.getSiblingFile ("remote_" + unique + "." + finalExtension);
                        if (! temporaryFile.moveFileTo (finalFile))
                            error = "The downloaded audio could not be finalized.";
                        else
                        {
                            juce::MessageManager::callAsync ([safeThis, finalFile]
                            {
                                if (safeThis == nullptr)
                                    return;

                                safeThis->fetchUrlButton.setEnabled (true);
                                if (! safeThis->audioProcessor.loadAudioFile (finalFile))
                                {
                                    juce::AlertWindow::showMessageBoxAsync (juce::AlertWindow::WarningIcon,
                                        "Sample Grabber", "The download is not a valid supported audio file.");
                                    safeThis->fileLabel.setText ("Unsupported or corrupt audio", juce::dontSendNotification);
                                    return;
                                }

                                safeThis->captureFailed = false;
                                safeThis->startSlider.setValue (0.0, juce::dontSendNotification);
                                safeThis->endSlider.setValue (1.0, juce::dontSendNotification);
                                safeThis->audioProcessor.setSelection (0.0, 1.0);
                                safeThis->updateSelectionReadout();
                                safeThis->fileLabel.setText (safeThis->audioProcessor.getLoadedFileName(),
                                                              juce::dontSendNotification);
                                safeThis->repaint();
                            });
                            return;
                        }
                    }
                }
            }

        temporaryFile.deleteFile();
        juce::MessageManager::callAsync ([safeThis, error]
        {
            if (safeThis == nullptr)
                return;
            safeThis->fetchUrlButton.setEnabled (true);
            safeThis->fileLabel.setText ("URL import failed", juce::dontSendNotification);
            juce::AlertWindow::showMessageBoxAsync (juce::AlertWindow::WarningIcon,
                "Sample Grabber", error.isNotEmpty() ? error : "The direct audio URL could not be imported.");
        });
    }).detach();
}

bool SampleGrabberAudioProcessorEditor::exportSelectionToFile()
{
    if (! audioProcessor.hasSourceAudio())
        return false;

    auto exportFolder = juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory)
        .getChildFile ("CRAY LDR").getChildFile ("Sample Grabber").getChildFile ("Exports");

    if (exportFolder.createDirectory().failed())
    {
        juce::AlertWindow::showMessageBoxAsync (juce::AlertWindow::WarningIcon,
            "Sample Grabber", "The export folder could not be created.");
        return false;
    }

    auto baseName = juce::File (audioProcessor.getLoadedFilePath()).getFileNameWithoutExtension();
    if (baseName.isEmpty())
        baseName = "CRAY_LDR_SAMPLE";

    const auto unique = juce::String (juce::Time::getMillisecondCounter()) + "_"
                      + juce::String (juce::Random::getSystemRandom().nextInt());
    const auto destination = exportFolder.getChildFile (baseName + "_" + unique + ".wav");

    if (! audioProcessor.exportSelection (destination,
            startSlider.getValue(), endSlider.getValue(), bitDepthBox.getSelectedId(),
            monoButton.getToggleState()))
    {
        juce::AlertWindow::showMessageBoxAsync (juce::AlertWindow::WarningIcon,
            "Sample Grabber", "The selected region could not be exported.");
        return false;
    }

    lastExportedFile = destination;
    return true;
}

void SampleGrabberAudioProcessorEditor::exportAndDrag()
{
    // JUCE requires external file drag-and-drop to begin from a real mouse-drag
    // gesture. Calling it from a button's onClick (mouse-up) is unreliable in DAWs.
    if (! exportSelectionToFile())
        return;

    juce::DragAndDropContainer::performExternalDragDropOfFiles (
        juce::StringArray { lastExportedFile.getFullPathName() }, true, this);
}
