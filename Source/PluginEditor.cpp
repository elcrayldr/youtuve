#include "PluginEditor.h"
#include <BinaryData.h>
#include <cmath>
#include <array>
#include <thread>
#include <cstring>

SampleGrabberAudioProcessorEditor::SampleGrabberAudioProcessorEditor (SampleGrabberAudioProcessor& p)
    : AudioProcessorEditor (&p), audioProcessor (p)
{
    rackImage = juce::ImageCache::getFromMemory (BinaryData::CRAY_LDR_SAMPLE_GRABBER_FRONT_png, BinaryData::CRAY_LDR_SAMPLE_GRABBER_FRONT_pngSize);
    setSize (1536, 864);
    setResizable (true, true);
    setResizeLimits (1200, 675, 1920, 1080);

    for (auto* button : { &loadButton, &fetchUrlButton, &previewButton, &stopButton, &exportButton })
        addAndMakeVisible (*button);

    addAndMakeVisible (fileLabel);
    addAndMakeVisible (urlInput);
    urlInput.setTextToShowWhenEmpty ("PEGA UN ENLACE DIRECTO DE AUDIO", juce::Colour::fromRGB (190, 196, 177));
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
    urlInput.setTooltip ("Paste a direct HTTP or HTTPS audio-file URL. Video and streaming pages are not supported.");
    loadButton.setTooltip ("Load an audio file from your computer.");
    fetchUrlButton.setTooltip ("Import audio from the direct URL above.");
    previewButton.setTooltip ("Preview the selected IN / OUT region.");
    stopButton.setTooltip ("Stop audio preview.");
    exportButton.setTooltip ("Export the selected region and drag the resulting audio into your DAW.");
    snapButton.setTooltip ("Align IN / OUT positions to the nearest zero crossing to reduce clicks.");
    monoButton.setTooltip ("Export the selected audio as mono.");
    bitDepthBox.setTooltip ("Choose the exported WAV bit depth.");
    bitDepthBox.addItem ("16-bit WAV", 16);
    bitDepthBox.addItem ("24-bit WAV", 24);
    bitDepthBox.addItem ("32-bit WAV", 32);
    bitDepthBox.setSelectedId (24);

    const auto chalk = juce::Colour::fromRGB (235, 243, 250);
    const auto board = juce::Colour::fromRGB (25, 33, 44);
    for (auto* button : { &loadButton, &fetchUrlButton, &previewButton, &stopButton, &exportButton })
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
    stopButton.onClick = [this] { audioProcessor.stopPreview(); };
    exportButton.onClick = [this] { exportAndDrag(); };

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
    fetchUrlButton.setButtonText ("IMPORT URL");
    previewButton.setButtonText (audioProcessor.isPreviewing() ? "PLAYING..." : "PREVIEW");
    stopButton.setButtonText ("STOP");
    exportButton.setButtonText ("EXPORT + DRAG");

    // Controls are positioned inside the 3D rack's central glass display.
    place (urlInput, 410, 281, 410, 27);
    place (fetchUrlButton, 826, 281, 94, 27);
    place (loadButton, 410, 311, 112, 23);
    place (fileLabel, 530, 311, 390, 23);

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
    const auto path = audioProcessor.getLoadedFilePath();
    const auto name = audioProcessor.getLoadedFileName();
    if (name.isNotEmpty() && ! juce::File (path).existsAsFile())
        fileLabel.setText ("MISSING: " + name + "  —  LOAD AUDIO TO RELINK", juce::dontSendNotification);
    else
        fileLabel.setText (name.isNotEmpty() ? name : "No audio loaded", juce::dontSendNotification);

    previewButton.setButtonText (audioProcessor.isPreviewing() ? "PLAYING..." : "PLAY");
    previewButton.setEnabled (audioProcessor.hasSourceAudio());
    stopButton.setEnabled (audioProcessor.isPreviewing());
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

void SampleGrabberAudioProcessorEditor::fetchDirectAudioUrl()
{
    const auto address = urlInput.getText().trim();
    const juce::URL sourceUrl (address);
    const auto scheme = sourceUrl.getScheme().toLowerCase();

    if (! sourceUrl.isWellFormed() || (scheme != "https" && scheme != "http"))
    {
        juce::AlertWindow::showMessageBoxAsync (juce::AlertWindow::WarningIcon,
            "Sample Grabber", "Enter a valid direct HTTP or HTTPS audio-file URL. Video pages and streaming platforms are not supported.");
        return;
    }

    auto extension = juce::File (sourceUrl.getFileName()).getFileExtension()
                         .toLowerCase().trimCharactersAtStart (".");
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

void SampleGrabberAudioProcessorEditor::exportAndDrag()
{
    if (! audioProcessor.hasSourceAudio())
        return;

    auto exportFolder = juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory)
        .getChildFile ("CRAY LDR").getChildFile ("Sample Grabber").getChildFile ("Exports");

    if (exportFolder.createDirectory().failed())
    {
        juce::AlertWindow::showMessageBoxAsync (juce::AlertWindow::WarningIcon,
            "Sample Grabber", "The export folder could not be created.");
        return;
    }

    auto baseName = juce::File (audioProcessor.getLoadedFilePath()).getFileNameWithoutExtension();
    if (baseName.isEmpty())
        baseName = "CRAY_LDR_SAMPLE";

    const auto unique = juce::String (juce::Time::getMillisecondCounter())
                      + "_" + juce::String (juce::Random::getSystemRandom().nextInt());
    const auto destination = exportFolder.getChildFile (baseName + "_" + unique + ".wav");

    const auto depth = bitDepthBox.getSelectedId();
    const auto mono = monoButton.getToggleState();
    if (! audioProcessor.exportSelection (destination,
            startSlider.getValue(), endSlider.getValue(), depth, mono))
    {
        juce::AlertWindow::showMessageBoxAsync (juce::AlertWindow::WarningIcon,
            "Sample Grabber", "The selected region could not be exported.");
        return;
    }

    lastExportedFile = destination;
    juce::DragAndDropContainer::performExternalDragDropOfFiles (
        juce::StringArray { destination.getFullPathName() }, true, this);
}
