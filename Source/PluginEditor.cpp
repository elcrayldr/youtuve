#include "PluginEditor.h"
#include <BinaryData.h>
#include <cmath>
#include <array>
#include <thread>
#include <cstring>
#if JUCE_WINDOWS
 #include <Windows.h>
#endif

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

juce::File findSampleGrabberTool (const juce::String& executableName)
{
#if JUCE_WINDOWS
    const auto moduleDir = getSampleGrabberModuleDirectory();
    const auto appDataTools = juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory)
        .getChildFile ("CRAY LDR").getChildFile ("Sample Grabber").getChildFile ("Tools");
    const auto localTools = juce::File::getSpecialLocation (juce::File::userHomeDirectory)
        .getChildFile ("AppData").getChildFile ("Local").getChildFile ("Microsoft").getChildFile ("WinGet").getChildFile ("Links");
    const juce::File candidates[] = {
        moduleDir.getChildFile (executableName),
        appDataTools.getChildFile (executableName),
        localTools.getChildFile (executableName)
    };
    for (const auto& candidate : candidates)
        if (candidate.existsAsFile())
            return candidate;
    wchar_t resolved[MAX_PATH] {};
    if (SearchPathW (nullptr, executableName.toWideCharPointer(), nullptr,
                     MAX_PATH, resolved, nullptr) > 0)
        return juce::File (juce::String (resolved));
#endif
    return {};
}

SampleGrabberAudioProcessorEditor::SampleGrabberAudioProcessorEditor (SampleGrabberAudioProcessor& p)
    : AudioProcessorEditor (&p), audioProcessor (p)
{
    rackImage = juce::ImageCache::getFromMemory (BinaryData::CRAY_LDR_SAMPLE_GRABBER_FRONT_png, BinaryData::CRAY_LDR_SAMPLE_GRABBER_FRONT_pngSize);
    setSize (1536, 864);
    setResizable (true, true);
    setResizeLimits (1200, 675, 1920, 1080);

    for (auto* button : { &loadButton, &fetchUrlButton, &previewButton, &stopButton, static_cast<juce::TextButton*> (&exportButton) })
        addAndMakeVisible (*button);

    addAndMakeVisible (fileLabel);
    addAndMakeVisible (urlInput);
    addAndMakeVisible (downloadFormatBox);
    downloadFormatBox.addItem ("WAV", 1);
    downloadFormatBox.addItem ("MP3", 2);
    downloadFormatBox.setSelectedId (1, juce::dontSendNotification);
    downloadFormatBox.setTooltip ("Download or export as WAV or MP3. MP3 export uses the bundled FFmpeg encoder.");
    urlInput.setTextToShowWhenEmpty ("PEGA UN ENLACE DE AUDIO O PÁGINA COMPATIBLE", juce::Colour::fromRGB (190, 196, 177));
    urlInput.setColour (juce::TextEditor::backgroundColourId, juce::Colour::fromRGB (10, 16, 25));
    urlInput.setColour (juce::TextEditor::textColourId, juce::Colour::fromRGB (245, 241, 220));
    urlInput.setColour (juce::TextEditor::outlineColourId, juce::Colour::fromRGB (62, 226, 218));
    urlInput.setColour (juce::TextEditor::focusedOutlineColourId, juce::Colour::fromRGB (126, 104, 255));
    urlInput.setFont (juce::FontOptions (13.0f).withName ("Segoe UI"));
    fileLabel.setText ("No audio loaded", juce::dontSendNotification);
    fileLabel.setColour (juce::Label::textColourId, juce::Colour::fromRGB (245, 241, 220));
    fileLabel.setFont (juce::FontOptions (13.0f).withName ("Segoe UI"));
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
        label->setFont (juce::FontOptions (12.0f).withName ("Segoe UI"));
    }
    startLabel.setText ("START", juce::dontSendNotification);
    endLabel.setText ("END", juce::dontSendNotification);
    selectionInfo.setJustificationType (juce::Justification::centredRight);
    selectionInfo.setFont (juce::FontOptions (11.0f).withName ("Segoe UI"));

    addAndMakeVisible (snapButton);
    addAndMakeVisible (monoButton);
    snapButton.setToggleState (true, juce::dontSendNotification);

    addAndMakeVisible (bitDepthBox);
    urlInput.setTooltip ("Paste a supported audio or media page URL. yt-dlp handles compatible sources; provider restrictions still apply.");
    loadButton.setTooltip ("Load an audio file from your computer.");
    fetchUrlButton.setTooltip ("Download and convert audio from a supported URL using yt-dlp and FFmpeg.");
    previewButton.setTooltip ("Preview the selected IN / OUT region.");
    stopButton.setTooltip ("Stop audio preview.");
    exportButton.setTooltip ("Export the selected region and drag the resulting audio into your DAW.");
    snapButton.setTooltip ("Align IN / OUT positions to the nearest zero crossing to reduce clicks.");
    monoButton.setTooltip ("Export the selected audio as mono.");
    bitDepthBox.setTooltip ("Choose WAV bit depth. This setting is ignored when MP3 is selected.");
    bitDepthBox.addItem ("16-bit WAV", 16);
    bitDepthBox.addItem ("24-bit WAV", 24);
    bitDepthBox.addItem ("32-bit WAV", 32);
    bitDepthBox.setSelectedId (24);

    const auto chalk = juce::Colour::fromRGB (235, 243, 250);
    const auto board = juce::Colour::fromRGB (25, 33, 44);
    for (auto* button : { &loadButton, &fetchUrlButton, &previewButton, &stopButton, static_cast<juce::TextButton*> (&exportButton) })
    {
        button->setColour (juce::TextButton::buttonColourId, board.brighter (0.12f));
        button->setColour (juce::TextButton::buttonOnColourId, juce::Colour::fromRGB (41, 104, 111));
        button->setColour (juce::TextButton::textColourOffId, chalk);
        button->setColour (juce::TextButton::textColourOnId, chalk);
        button->setLookAndFeel (nullptr);
    }
    loadButton.setColour (juce::TextButton::buttonColourId, juce::Colour::fromRGB (31, 43, 58));
    fetchUrlButton.setColour (juce::TextButton::buttonColourId, juce::Colour::fromRGB (24, 91, 101));
    previewButton.setColour (juce::TextButton::buttonColourId, juce::Colour::fromRGB (25, 104, 111));
    stopButton.setColour (juce::TextButton::buttonColourId, juce::Colour::fromRGB (48, 55, 70));
    exportButton.setColour (juce::TextButton::buttonColourId, juce::Colour::fromRGB (83, 67, 151));
    for (auto* toggle : { &snapButton, &monoButton })
        toggle->setColour (juce::ToggleButton::textColourId, chalk);
    downloadFormatBox.setColour (juce::ComboBox::backgroundColourId, board);
    downloadFormatBox.setColour (juce::ComboBox::textColourId, chalk);
    downloadFormatBox.setColour (juce::ComboBox::outlineColourId, chalk.withAlpha (0.8f));
    bitDepthBox.setColour (juce::ComboBox::backgroundColourId, board);
    bitDepthBox.setColour (juce::ComboBox::textColourId, chalk);
    bitDepthBox.setColour (juce::ComboBox::outlineColourId, chalk.withAlpha (0.8f));
    for (auto* slider : { &startSlider, &endSlider })
    {
        slider->setColour (juce::Slider::thumbColourId, juce::Colour::fromRGB (62, 226, 218));
        slider->setColour (juce::Slider::trackColourId, juce::Colour::fromRGB (62, 226, 218).withAlpha (0.75f));
        slider->setColour (juce::Slider::backgroundColourId, juce::Colour::fromRGB (10, 16, 25));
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
        if (downloadInProgress)
        {
            downloadCancelRequested = true;
            downloadProcess.kill();
            fileLabel.setText ("Cancelling download...", juce::dontSendNotification);
        }
        else audioProcessor.stopPreview();
    };
    exportButton.onClick = [this]
    {
        if (exportSelectionToFile())
            fileLabel.setText (downloadFormatBox.getSelectedId() == 2
                ? "MP3 EXPORTED" : "WAV EXPORTED", juce::dontSendNotification);
    };
    exportButton.setDragCallback ([this] { exportAndDrag(); });

    updateSelectionReadout();
    startTimerHz (30);
}

juce::Rectangle<int> SampleGrabberAudioProcessorEditor::getWaveformBounds() const
{
    const auto sx = static_cast<float> (getWidth()) / 1536.0f;
    const auto sy = static_cast<float> (getHeight()) / 864.0f;
    return { juce::roundToInt (410.0f * sx), juce::roundToInt (343.0f * sy),
             juce::roundToInt (505.0f * sx), juce::roundToInt (68.0f * sy) };
}

void SampleGrabberAudioProcessorEditor::paint (juce::Graphics& g)
{
    const auto w = static_cast<float> (getWidth());
    const auto h = static_cast<float> (getHeight());
    const auto cyan = juce::Colour::fromRGB (62, 226, 218);
    const auto violet = juce::Colour::fromRGB (126, 104, 255);
    const auto white = juce::Colour::fromRGB (235, 243, 250);
    const auto muted = juce::Colour::fromRGB (151, 169, 186);

    // Pre-rendered 3D rack chassis from the approved Blender scene.
    if (rackImage.isValid())
        g.drawImageWithin (rackImage, 0, 0, getWidth(), getHeight(),
                           juce::RectanglePlacement::stretchToFit);
    else
        g.fillAll (juce::Colour::fromRGB (5, 8, 13));

    // Keep every overlay aligned with the rendered chassis while resizing.
    g.addTransform (juce::AffineTransform::scale (w / 1536.0f, h / 864.0f));

    // Printed function legends for the four physical rack controls.
    g.setColour (cyan.withAlpha (0.88f));
    g.setFont (juce::FontOptions (8.5f, juce::Font::bold).withName ("Segoe UI"));
    g.drawText ("IN", 230, 263, 88, 14, juce::Justification::centred);
    g.drawText ("OUT", 230, 390, 88, 14, juce::Justification::centred);
    g.drawText ("BIT DEPTH", 990, 263, 108, 14, juce::Justification::centred);
    g.drawText ("MONO", 1000, 390, 88, 14, juce::Justification::centred);

    // Animated edge-light arcs and live pointer overlays on the four rendered metal encoders.
    const std::array<juce::Point<float>, 4> knobCentres {{
        { 274.0f, 318.0f }, { 274.0f, 446.0f }, { 1044.0f, 318.0f }, { 1044.0f, 446.0f }
    }};
    const auto knobValues = std::array<float, 4> {{
        static_cast<float> (startSlider.getValue()),
        static_cast<float> (endSlider.getValue()),
        bitDepthBox.getSelectedId() == 16 ? 0.16f : (bitDepthBox.getSelectedId() == 32 ? 0.84f : 0.50f),
        monoButton.getToggleState() ? 0.82f : 0.18f
    }};
    for (size_t i = 0; i < knobCentres.size(); ++i)
    {
        const auto centre = knobCentres[i];
        const auto phase = animationPhase + static_cast<float> (i) * 1.35f;
        const auto glow = 0.22f + 0.16f * (0.5f + 0.5f * std::sin (phase));
        g.setColour ((i == 1 || i == 3 ? violet : cyan).withAlpha (glow));
        juce::Path arc;
        arc.addCentredArc (centre.x, centre.y, 61.0f, 61.0f, 0.0f,
                           phase, phase + 1.05f, true);
        g.strokePath (arc, juce::PathStrokeType (2.2f, juce::PathStrokeType::curved,
                                                 juce::PathStrokeType::rounded));
        const auto angle = juce::degreesToRadians (-135.0f + 270.0f * knobValues[i]);
        g.setColour (white.withAlpha (0.95f));
        g.drawLine (centre.x, centre.y,
                    centre.x + std::cos (angle) * 27.0f,
                    centre.y + std::sin (angle) * 27.0f, 2.4f);
    }

    // Functional display is composited into the physical glass screen.
    const juce::Rectangle<float> screen (392.0f, 250.0f, 536.0f, 236.0f);
    g.setColour (juce::Colour (0xE9080D14));
    g.fillRoundedRectangle (screen, 9.0f);
    g.setColour (cyan.withAlpha (0.50f));
    g.drawRoundedRectangle (screen, 9.0f, 1.0f);

    // Screen glass, subtle scan grid and animated energy line.
    g.setColour (cyan.withAlpha (0.035f));
    for (int x = 0; x < 18; ++x)
        g.drawVerticalLine (410 + x * 29, 260.0f, 477.0f);
    for (int y = 0; y < 8; ++y)
        g.drawHorizontalLine (266 + y * 29, 402.0f, 918.0f);
    const auto sweepX = 405.0f + (0.5f + 0.5f * std::sin (animationPhase * 0.7f)) * 510.0f;
    g.setColour (cyan.withAlpha (0.12f));
    g.drawLine (sweepX, 260.0f, sweepX, 477.0f, 1.0f);

    g.setColour (white);
    g.setFont (juce::FontOptions (17.0f, juce::Font::bold).withName ("Segoe UI"));
    g.drawText ("CRAY LDR", 410, 256, 150, 22, juce::Justification::left);
    g.setColour (cyan);
    g.setFont (juce::FontOptions (8.5f, juce::Font::bold).withName ("Segoe UI"));
    g.drawText ("SAMPLE GRABBER  /  DIGITAL AUDIO SYSTEM", 565, 260, 340, 16,
                juce::Justification::right);
    const auto pulse = 0.45f + 0.35f * std::sin (animationPhase);
    g.setColour (cyan.withAlpha (pulse));
    g.fillEllipse (908.0f, 263.0f, 6.0f, 6.0f);

    g.setColour (muted);
    g.setFont (juce::FontOptions (8.5f).withName ("Segoe UI"));
    g.drawText ("SOURCE INPUT  /  LOCAL FILE OR DIRECT AUDIO URL",
                410, 329, 500, 12, juce::Justification::left);

    const juce::Rectangle<float> wave (410.0f, 343.0f, 505.0f, 68.0f);
    g.setColour (juce::Colour::fromRGB (5, 10, 16).withAlpha (0.96f));
    g.fillRoundedRectangle (wave, 5.0f);
    g.setColour (cyan.withAlpha (0.24f));
    g.drawRoundedRectangle (wave, 5.0f, 1.0f);

    for (int division = 1; division < 10; ++division)
    {
        const auto x = wave.getX() + wave.getWidth() * division / 10.0f;
        g.setColour (white.withAlpha (0.07f));
        g.drawVerticalLine (juce::roundToInt (x), wave.getY() + 4.0f, wave.getBottom() - 4.0f);
    }
    for (int division = 1; division < 3; ++division)
    {
        const auto y = wave.getY() + wave.getHeight() * division / 3.0f;
        g.setColour (white.withAlpha (0.05f));
        g.drawHorizontalLine (juce::roundToInt (y), wave.getX() + 4.0f, wave.getRight() - 4.0f);
    }

    if (audioProcessor.hasSourceAudio())
    {
        const auto startX = wave.getX() + static_cast<float> (startSlider.getValue()) * wave.getWidth();
        const auto endX = wave.getX() + static_cast<float> (endSlider.getValue()) * wave.getWidth();
        g.setColour (cyan.withAlpha (0.12f));
        g.fillRect (juce::Rectangle<float> (startX, wave.getY(), juce::jmax (1.0f, endX - startX), wave.getHeight()));
        const auto peaks = audioProcessor.getWaveformPeaks (juce::jmax (1, juce::roundToInt (wave.getWidth())));
        const auto mid = wave.getCentreY();
        for (int x = 0; x < peaks.size(); ++x)
        {
            const auto peak = juce::jlimit (0.0f, 1.0f, peaks.getReference (x));
            const auto amplitude = juce::jmax (1.0f, peak * wave.getHeight() * 0.43f);
            const auto px = wave.getX() + static_cast<float> (x);
            g.setColour (cyan.withAlpha (0.40f));
            g.drawLine (px, mid - amplitude - 1.0f, px, mid + amplitude + 1.0f, 2.2f);
            g.setColour (white.withAlpha (0.92f));
            g.drawLine (px, mid - amplitude, px, mid + amplitude, 0.8f);
        }
        g.setColour (violet);
        g.drawLine (startX, wave.getY() + 2.0f, startX, wave.getBottom() - 2.0f, 2.0f);
        g.setColour (cyan);
        g.drawLine (endX, wave.getY() + 2.0f, endX, wave.getBottom() - 2.0f, 2.0f);
    }
    else
    {
        g.setColour (muted.withAlpha (0.9f));
        g.setFont (juce::FontOptions (9.5f).withName ("Segoe UI"));
        g.drawText ("NO AUDIO LOADED  /  OPEN FILE OR IMPORT A DIRECT AUDIO URL",
                    wave.toNearestInt(), juce::Justification::centred);
    }

    g.setColour (muted);
    g.setFont (juce::FontOptions (8.0f).withName ("Segoe UI"));
    g.drawText ("IN / OUT REGION  •  DRAG THE WAVEFORM HANDLES  •  SNAP ZERO = ZERO-CROSSING ALIGNMENT",
                410, 415, 510, 12, juce::Justification::left);
    g.setColour (cyan.withAlpha (0.55f));
    g.drawLine (410.0f, 438.0f, 920.0f, 438.0f, 0.7f);
}
void SampleGrabberAudioProcessorEditor::resized()
{
    const auto sx = static_cast<float> (getWidth()) / 1536.0f;
    const auto sy = static_cast<float> (getHeight()) / 864.0f;
    const auto place = [sx, sy] (juce::Component& component, int x, int y, int width, int height)
    {
        component.setBounds (juce::roundToInt (x * sx), juce::roundToInt (y * sy),
                             juce::roundToInt (width * sx), juce::roundToInt (height * sy));
    };

    loadButton.setButtonText ("OPEN FILE");
    fetchUrlButton.setButtonText (downloadInProgress ? "DOWNLOADING..." : "DOWNLOAD");
    previewButton.setButtonText (audioProcessor.isPreviewing() ? "PLAYING..." : "PREVIEW");
    stopButton.setButtonText ("STOP");
    exportButton.setButtonText ("EXPORT + DRAG");

    // Controls are positioned inside the 3D rack's central glass display.
    place (urlInput, 410, 281, 410, 27);
    place (fetchUrlButton, 826, 281, 94, 27);
    place (loadButton, 410, 311, 112, 23);
    place (fileLabel, 530, 311, 250, 23);
    place (downloadFormatBox, 786, 311, 134, 23);

    startLabel.setVisible (false);
    endLabel.setVisible (false);
    startSlider.setVisible (false);
    endSlider.setVisible (false);
    place (selectionInfo, 410, 422, 510, 15);
    place (snapButton, 410, 443, 105, 20);
    place (monoButton, 518, 443, 62, 20);
    place (bitDepthBox, 586, 442, 122, 22);
    place (previewButton, 410, 462, 125, 22);
    place (stopButton, 541, 462, 76, 22);
    place (exportButton, 623, 462, 160, 22);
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
    const auto sx = static_cast<float> (getWidth()) / 1536.0f;
    const auto sy = static_cast<float> (getHeight()) / 864.0f;
    const auto logicalX = static_cast<float> (event.x) / sx;
    const auto logicalY = static_cast<float> (event.y) / sy;
    const auto nearKnob = [logicalX, logicalY] (float x, float y)
    {
        const auto dx = logicalX - x;
        const auto dy = logicalY - y;
        return dx * dx + dy * dy <= 54.0f * 54.0f;
    };

    if (nearKnob (274.0f, 318.0f))
    {
        draggingStartKnob = true;
        lastKnobMouseY = event.y;
        return;
    }
    if (nearKnob (274.0f, 446.0f))
    {
        draggingEndKnob = true;
        lastKnobMouseY = event.y;
        return;
    }
    if (nearKnob (1044.0f, 318.0f))
    {
        const auto next = bitDepthBox.getSelectedId() == 16 ? 24
                        : (bitDepthBox.getSelectedId() == 24 ? 32 : 16);
        bitDepthBox.setSelectedId (next);
        return;
    }
    if (nearKnob (1044.0f, 446.0f))
    {
        monoButton.setToggleState (! monoButton.getToggleState(), juce::sendNotification);
        return;
    }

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
    if (draggingStartKnob || draggingEndKnob)
    {
        const auto delta = static_cast<double> (lastKnobMouseY - event.y) * 0.003;
        lastKnobMouseY = event.y;
        if (draggingStartKnob)
            startSlider.setValue (juce::jlimit (0.0, endSlider.getValue() - 0.00001,
                                                startSlider.getValue() + delta));
        else
            endSlider.setValue (juce::jlimit (startSlider.getValue() + 0.00001, 1.0,
                                              endSlider.getValue() + delta));
        return;
    }
    if (draggingStart || draggingEnd)
        setSelectionFromWaveform (event.x);
}

void SampleGrabberAudioProcessorEditor::mouseUp (const juce::MouseEvent&)
{
    draggingStart = false;
    draggingEnd = false;
    draggingStartKnob = false;
    draggingEndKnob = false;
}

void SampleGrabberAudioProcessorEditor::timerCallback()
{
    if (downloadInProgress)
    {
        downloadOutput += downloadProcess.readAllProcessOutput();
        if (! downloadProcess.isRunning())
        {
            finishMediaDownload();
            return;
        }
        const auto output = downloadOutput.trim();
        const auto line = output.fromLastOccurrenceOf ("\n", false, false).trim();
        if (line.isNotEmpty())
            fileLabel.setText ("DOWNLOAD: " + line.substring (0, 100), juce::dontSendNotification);
        fetchUrlButton.setButtonText ("DOWNLOADING...");
        stopButton.setButtonText ("CANCEL");
    }

    const auto path = audioProcessor.getLoadedFilePath();
    const auto name = audioProcessor.getLoadedFileName();
    if (! downloadInProgress)
    {
        if (name.isNotEmpty() && ! juce::File (path).existsAsFile())
            fileLabel.setText ("MISSING: " + name + "  —  LOAD AUDIO TO RELINK", juce::dontSendNotification);
        else
            fileLabel.setText (name.isNotEmpty() ? name : "No audio loaded", juce::dontSendNotification);
    }

    previewButton.setButtonText (audioProcessor.isPreviewing() ? "PLAYING..." : "PLAY");
    previewButton.setEnabled (audioProcessor.hasSourceAudio());
    stopButton.setEnabled (downloadInProgress || audioProcessor.isPreviewing());
    stopButton.setButtonText (downloadInProgress ? "CANCEL" : "STOP");
    fetchUrlButton.setEnabled (! downloadInProgress);
    exportButton.setEnabled (audioProcessor.hasSourceAudio());
    exportButton.setColour (juce::TextButton::buttonColourId, audioProcessor.hasSourceAudio()
        ? juce::Colour::fromRGB (34, 111, 117) : juce::Colour::fromRGB (29, 39, 53));
    updateSelectionReadout();
    animationPhase += 0.045f;
    if (animationPhase > juce::MathConstants<float>::twoPi)
        animationPhase -= juce::MathConstants<float>::twoPi;
    repaint();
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

            safeThis->startSlider.setValue (0.0, juce::dontSendNotification);
            safeThis->endSlider.setValue (1.0, juce::dontSendNotification);
            safeThis->audioProcessor.setSelection (0.0, 1.0);
            safeThis->updateSelectionReadout();
            safeThis->repaint();
        });
}

bool SampleGrabberAudioProcessorEditor::startMediaDownload (const juce::String& address)
{
#if JUCE_WINDOWS
    const auto downloader = findSampleGrabberTool ("yt-dlp.exe");
    const auto ffmpeg = findSampleGrabberTool ("ffmpeg.exe");
    const auto deno = findSampleGrabberTool ("deno.exe");
    if (! downloader.existsAsFile() || ! ffmpeg.existsAsFile() || ! deno.existsAsFile())
    {
        downloadFailed = true;
        fileLabel.setText ("yt-dlp.exe, ffmpeg.exe or deno.exe is missing", juce::dontSendNotification);
        juce::AlertWindow::showMessageBoxAsync (juce::AlertWindow::WarningIcon, "Sample Grabber",
            "The downloader tools are missing. Reinstall the complete VST3 package or place yt-dlp.exe, ffmpeg.exe and deno.exe in %APPDATA%\\CRAY LDR\\Sample Grabber\\Tools.");
        return false;
    }

    const auto downloads = juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory)
        .getChildFile ("CRAY LDR").getChildFile ("Sample Grabber").getChildFile ("Downloads");
    if (downloads.createDirectory().failed())
    {
        downloadFailed = true;
        fileLabel.setText ("Download folder could not be created", juce::dontSendNotification);
        return false;
    }

    const auto unique = juce::String (juce::Time::getMillisecondCounter()) + "_"
                      + juce::String (juce::Random::getSystemRandom().nextInt());
    const auto format = downloadFormatBox.getSelectedId() == 2 ? "mp3" : "wav";
    const auto outputBase = downloads.getChildFile ("CRAY_SG_" + unique);
    downloadOutputFile = downloads.getChildFile ("CRAY_SG_" + unique + "." + format);
    downloadOutput.clear();
    downloadCancelRequested = false;

    juce::StringArray args {
        downloader.getFullPathName(),
        "--no-playlist", "--no-warnings", "--newline", "--progress", "--js-runtimes", "deno",
        "--extract-audio", "--audio-format", format, "--audio-quality", "0",
        "--ffmpeg-location", ffmpeg.getParentDirectory().getFullPathName(),
        "--no-part", "--force-overwrites", "--no-mtime",
        "--output", outputBase.getFullPathName() + ".%(ext)s",
        "--", address
    };

    if (! downloadProcess.start (args, juce::ChildProcess::wantStdOut | juce::ChildProcess::wantStdErr))
    {
        downloadFailed = true;
        fileLabel.setText ("Could not start yt-dlp", juce::dontSendNotification);
        return false;
    }
    downloadInProgress = true;
    downloadFailed = false;
    audioProcessor.stopPreview();
    fileLabel.setText ("Starting download / conversion...", juce::dontSendNotification);
    repaint();
    return true;
#else
    juce::ignoreUnused (address);
    downloadFailed = true;
    fileLabel.setText ("URL download is currently supported on Windows only", juce::dontSendNotification);
    return false;
#endif
}

void SampleGrabberAudioProcessorEditor::finishMediaDownload()
{
    downloadOutput += downloadProcess.readAllProcessOutput();
    const auto exitCode = downloadProcess.getExitCode();
    downloadInProgress = false;
    repaint();
    if (downloadCancelRequested)
    {
        downloadOutputFile.deleteFile();
        downloadFailed = false;
        fileLabel.setText ("Download cancelled", juce::dontSendNotification);
        return;
    }
    if (exitCode == 0 && downloadOutputFile.existsAsFile() && downloadOutputFile.getSize() > 44
        && audioProcessor.loadAudioFile (downloadOutputFile))
    {
        startSlider.setValue (0.0, juce::dontSendNotification);
        endSlider.setValue (1.0, juce::dontSendNotification);
        audioProcessor.setSelection (0.0, 1.0);
        updateSelectionReadout();
        downloadFailed = false;
        fileLabel.setText (audioProcessor.getLoadedFileName(), juce::dontSendNotification);
        repaint();
        return;
    }
    downloadFailed = true;
    downloadOutputFile.deleteFile();
    juce::String reason = "The source could not be downloaded or converted. Check the URL and network connection.";
    if (downloadOutput.containsIgnoreCase ("ffmpeg") && downloadOutput.containsIgnoreCase ("not found"))
        reason = "FFmpeg was not found. Reinstall the complete plugin package and retry.";
    else if (downloadOutput.containsIgnoreCase ("unsupported URL"))
        reason = "This URL is not supported by yt-dlp.";
    else if (downloadOutput.containsIgnoreCase ("DRM") || downloadOutput.containsIgnoreCase ("login required"))
        reason = "The provider requires access that this plugin does not bypass. Use a source you are authorised to download.";
    fileLabel.setText ("DOWNLOAD FAILED", juce::dontSendNotification);
    juce::AlertWindow::showMessageBoxAsync (juce::AlertWindow::WarningIcon, "Sample Grabber",
        reason + "\n\nProtected streams, DRM, login walls and provider restrictions are not bypassed.");
}

void SampleGrabberAudioProcessorEditor::fetchDirectAudioUrl()
{
    const auto address = urlInput.getText().trim();
    const juce::URL sourceUrl (address);
    const auto scheme = sourceUrl.getScheme().toLowerCase();
    if (! sourceUrl.isWellFormed() || (scheme != "https" && scheme != "http"))
    {
        juce::AlertWindow::showMessageBoxAsync (juce::AlertWindow::WarningIcon,
            "Sample Grabber", "Enter a valid HTTP or HTTPS URL.");
        return;
    }
    startMediaDownload (address);
}


bool SampleGrabberAudioProcessorEditor::exportSelectionToFile()
{
    if (! audioProcessor.hasSourceAudio())
        return false;
    auto folder = juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory)
        .getChildFile ("CRAY LDR").getChildFile ("Sample Grabber").getChildFile ("Exports");
    if (folder.createDirectory().failed())
    {
        juce::AlertWindow::showMessageBoxAsync (juce::AlertWindow::WarningIcon, "Sample Grabber",
            "The export folder could not be created.");
        return false;
    }
    auto base = juce::File (audioProcessor.getLoadedFilePath()).getFileNameWithoutExtension();
    if (base.isEmpty()) base = "CRAY_LDR_SAMPLE";
    const auto id = juce::String (juce::Time::getMillisecondCounter()) + "_"
                  + juce::String (juce::Random::getSystemRandom().nextInt());
    if (downloadFormatBox.getSelectedId() != 2)
    {
        const auto dest = folder.getChildFile (base + "_" + id + ".wav");
        if (! audioProcessor.exportSelection (dest, startSlider.getValue(), endSlider.getValue(),
                bitDepthBox.getSelectedId(), monoButton.getToggleState()))
        {
            juce::AlertWindow::showMessageBoxAsync (juce::AlertWindow::WarningIcon, "Sample Grabber",
                "The selected WAV region could not be exported.");
            return false;
        }
        lastExportedFile = dest;
        return true;
    }
#if JUCE_WINDOWS
    const auto ffmpeg = findSampleGrabberTool ("ffmpeg.exe");
    if (! ffmpeg.existsAsFile())
    {
        juce::AlertWindow::showMessageBoxAsync (juce::AlertWindow::WarningIcon, "Sample Grabber",
            "FFmpeg is missing. Reinstall the complete VST3 package.");
        return false;
    }
    const auto temp = folder.getChildFile (base + "_" + id + "_temp.wav");
    const auto dest = folder.getChildFile (base + "_" + id + ".mp3");
    if (! audioProcessor.exportSelection (temp, startSlider.getValue(), endSlider.getValue(),
            24, monoButton.getToggleState()))
        return false;
    juce::ChildProcess encoder;
    const juce::StringArray args { ffmpeg.getFullPathName(), "-hide_banner", "-loglevel", "error", "-y",
        "-i", temp.getFullPathName(), "-codec:a", "libmp3lame", "-q:a", "0", dest.getFullPathName() };
    const bool started = encoder.start (args, juce::ChildProcess::wantStdOut | juce::ChildProcess::wantStdErr);
    const bool completed = started && encoder.waitForProcessToFinish (120000);
    const int exitCode = completed ? encoder.getExitCode() : -1;
    temp.deleteFile();
    if (! completed || exitCode != 0 || ! dest.existsAsFile() || dest.getSize() <= 128)
    {
        dest.deleteFile();
        juce::AlertWindow::showMessageBoxAsync (juce::AlertWindow::WarningIcon, "Sample Grabber",
            "FFmpeg could not encode the selected region as MP3.");
        return false;
    }
    lastExportedFile = dest;
    return true;
#else
    juce::AlertWindow::showMessageBoxAsync (juce::AlertWindow::WarningIcon, "Sample Grabber",
        "MP3 export is currently supported on Windows only.");
    return false;
#endif
}

void SampleGrabberAudioProcessorEditor::exportAndDrag()
{
    if (! exportSelectionToFile())
        return;
    fileLabel.setText (lastExportedFile.getFileName() + " — READY FOR DAW",
                       juce::dontSendNotification);
    juce::DragAndDropContainer::performExternalDragDropOfFiles (
        juce::StringArray { lastExportedFile.getFullPathName() }, true, this);
}

