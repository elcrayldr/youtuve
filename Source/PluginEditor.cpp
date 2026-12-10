#include "PluginEditor.h"
#include <cmath>
#include <array>
#include <thread>
#include <cstring>

SampleGrabberAudioProcessorEditor::SampleGrabberAudioProcessorEditor (SampleGrabberAudioProcessor& p)
    : AudioProcessorEditor (&p), audioProcessor (p)
{
    setSize (1040, 700);
    setResizable (true, true);
    setResizeLimits (860, 650, 1600, 1100);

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
    stopButton.onClick = [this] { audioProcessor.stopPreview(); };
    exportButton.onClick = [this] { exportAndDrag(); };

    updateSelectionReadout();
    startTimerHz (30);
}

juce::Rectangle<int> SampleGrabberAudioProcessorEditor::getWaveformBounds() const
{
    return { 36, 195, getWidth() - 72, 220 };
}

void SampleGrabberAudioProcessorEditor::paint (juce::Graphics& g)
{
    const auto w = static_cast<float> (getWidth());
    const auto h = static_cast<float> (getHeight());
    const auto panel = juce::Colour::fromRGB (18, 23, 31);
    const auto panel2 = juce::Colour::fromRGB (25, 33, 44);
    const auto cyan = juce::Colour::fromRGB (62, 226, 218);
    const auto violet = juce::Colour::fromRGB (126, 104, 255);
    const auto white = juce::Colour::fromRGB (235, 243, 250);
    const auto muted = juce::Colour::fromRGB (137, 153, 170);

    g.fillAll (juce::Colour::fromRGB (8, 11, 17));
    g.setGradientFill (juce::ColourGradient (juce::Colour::fromRGB (22, 31, 45), 0.0f, 0.0f,
                                              juce::Colour::fromRGB (8, 12, 19), w, h, false));
    g.fillRoundedRectangle (getLocalBounds().toFloat().reduced (8.0f), 18.0f);

    // Fine technical grid and restrained ambient lighting.
    g.setColour (cyan.withAlpha (0.035f));
    for (int x = 18; x < getWidth(); x += 28)
        g.drawVerticalLine (x, 12.0f, h - 12.0f);
    for (int y = 18; y < getHeight(); y += 28)
        g.drawHorizontalLine (y, 12.0f, w - 12.0f);
    g.setColour (cyan.withAlpha (0.055f));
    g.fillEllipse (w - 290.0f, -115.0f, 360.0f, 280.0f);
    g.setColour (violet.withAlpha (0.045f));
    g.fillEllipse (-150.0f, h - 250.0f, 390.0f, 300.0f);

    // Header panel.
    auto header = juce::Rectangle<float> (22.0f, 18.0f, w - 44.0f, 86.0f);
    g.setColour (panel2.withAlpha (0.96f));
    g.fillRoundedRectangle (header, 12.0f);
    g.setColour (cyan.withAlpha (0.65f));
    g.drawRoundedRectangle (header, 12.0f, 1.0f);
    g.setColour (white);
    g.setFont (juce::FontOptions (27.0f, juce::Font::bold).withName ("Segoe UI"));
    g.drawText ("CRAY LDR", 42, 30, 250, 34, juce::Justification::left);
    g.setColour (cyan);
    g.setFont (juce::FontOptions (10.5f, juce::Font::bold).withName ("Segoe UI"));
    g.drawText ("SAMPLE GRABBER  /  AUDIO WORKSTATION", 44, 67, 390, 18,
                juce::Justification::left);
    g.setColour (muted);
    g.setFont (juce::FontOptions (10.0f).withName ("Segoe UI"));
    g.drawText ("REAL-TIME REGION EDITOR", getWidth() - 280, 43, 220, 18,
                juce::Justification::right);
    const auto pulse = 0.45f + 0.25f * std::sin (animationPhase);
    g.setColour (cyan.withAlpha (pulse));
    g.fillEllipse (w - 49.0f, 47.0f, 8.0f, 8.0f);

    // Import and source status surfaces.
    auto sourceCard = juce::Rectangle<float> (22.0f, 116.0f, w - 44.0f, 116.0f);
    g.setColour (panel.withAlpha (0.98f));
    g.fillRoundedRectangle (sourceCard, 11.0f);
    g.setColour (white.withAlpha (0.10f));
    g.drawRoundedRectangle (sourceCard, 11.0f, 1.0f);
    g.setColour (cyan);
    g.setFont (juce::FontOptions (10.0f, juce::Font::bold).withName ("Segoe UI"));
    g.drawText ("01  /  SOURCE INPUT", 40, 128, 230, 18, juce::Justification::left);
    g.setColour (muted);
    g.setFont (juce::FontOptions (10.0f).withName ("Segoe UI"));
    g.drawText ("Load a local audio file or paste a direct audio URL. Video pages are not supported.",
                40, 150, getWidth() - 80, 18, juce::Justification::left);

    // Waveform editor surface.
    const auto wave = getWaveformBounds().toFloat();
    g.setColour (juce::Colour::fromRGB (10, 16, 25));
    g.fillRoundedRectangle (wave, 9.0f);
    g.setColour (cyan.withAlpha (0.24f));
    g.drawRoundedRectangle (wave, 9.0f, 1.0f);
    for (int division = 1; division < 10; ++division)
    {
        const auto x = wave.getX() + wave.getWidth() * division / 10.0f;
        g.setColour (white.withAlpha (0.065f));
        g.drawVerticalLine (juce::roundToInt (x), wave.getY() + 8.0f, wave.getBottom() - 8.0f);
    }
    for (int division = 1; division < 4; ++division)
    {
        const auto y = wave.getY() + wave.getHeight() * division / 4.0f;
        g.setColour (white.withAlpha (0.045f));
        g.drawHorizontalLine (juce::roundToInt (y), wave.getX() + 8.0f, wave.getRight() - 8.0f);
    }

    if (audioProcessor.hasSourceAudio())
    {
        const auto startX = wave.getX() + startSlider.getValue() * wave.getWidth();
        const auto endX = wave.getX() + endSlider.getValue() * wave.getWidth();
        g.setColour (cyan.withAlpha (0.10f));
        g.fillRect (juce::Rectangle<float> (startX, wave.getY(), juce::jmax (1.0f, endX - startX), wave.getHeight()));
        const auto peaks = audioProcessor.getWaveformPeaks (juce::jmax (1, juce::roundToInt (wave.getWidth())));
        const auto mid = wave.getCentreY();
        for (int x = 0; x < peaks.size(); ++x)
        {
            const auto peak = juce::jlimit (0.0f, 1.0f, peaks.getReference (x));
            const auto amplitude = juce::jmax (1.0f, peak * wave.getHeight() * 0.43f);
            const auto px = wave.getX() + static_cast<float> (x);
            g.setColour (cyan.withAlpha (0.35f));
            g.drawLine (px, mid - amplitude - 1.0f, px, mid + amplitude + 1.0f, 3.0f);
            g.setColour (white.withAlpha (0.92f));
            g.drawLine (px, mid - amplitude, px, mid + amplitude, 1.0f);
        }
        g.setColour (violet.withAlpha (0.95f));
        g.drawLine (startX, wave.getY() + 3.0f, startX, wave.getBottom() - 3.0f, 2.0f);
        g.setColour (cyan);
        g.drawLine (endX, wave.getY() + 3.0f, endX, wave.getBottom() - 3.0f, 2.0f);
        g.setColour (violet);
        g.fillRoundedRectangle (startX - 4.0f, wave.getY() + 8.0f, 8.0f, 18.0f, 3.0f);
        g.setColour (cyan);
        g.fillRoundedRectangle (endX - 4.0f, wave.getY() + 8.0f, 8.0f, 18.0f, 3.0f);
    }
    else
    {
        g.setColour (muted.withAlpha (0.9f));
        g.setFont (juce::FontOptions (13.0f).withName ("Segoe UI"));
        g.drawText ("NO AUDIO LOADED  —  OPEN FILE OR IMPORT A DIRECT AUDIO URL",
                    wave.toNearestInt(), juce::Justification::centred);
        g.setColour (cyan.withAlpha (0.18f));
        const auto cx = wave.getCentreX();
        const auto cy = wave.getCentreY();
        g.drawEllipse (cx - 28.0f, cy - 28.0f, 56.0f, 56.0f, 1.2f);
        g.drawLine (cx - 13.0f, cy, cx + 13.0f, cy, 1.2f);
        g.drawLine (cx, cy - 13.0f, cx, cy + 13.0f, 1.2f);
    }

    // Section labels and footer guidance.
    g.setColour (white);
    g.setFont (juce::FontOptions (10.0f, juce::Font::bold).withName ("Segoe UI"));
    g.drawText ("02  /  WAVEFORM & REGION", 36, 235, 260, 18, juce::Justification::left);
    g.setColour (muted);
    g.setFont (juce::FontOptions (9.5f).withName ("Segoe UI"));
    g.drawText ("Drag the IN / OUT handles to define the exact region. SNAP ZERO aligns to a zero crossing.",
                36, 255, getWidth() - 72, 17, juce::Justification::left);
    g.setColour (cyan.withAlpha (0.75f));
    g.drawLine (36.0f, h - 34.0f, w - 36.0f, h - 34.0f, 1.0f);
    g.setColour (muted);
    g.setFont (juce::FontOptions (9.0f).withName ("Segoe UI"));
    g.drawText ("CRAY LDR  •  SAMPLE GRABBER  •  PRECISION AUDIO WORKFLOW",
                36, getHeight() - 27, getWidth() - 72, 16, juce::Justification::centred);
}

void SampleGrabberAudioProcessorEditor::resized()
{
    const auto width = getWidth();
    const auto contentWidth = width - 80;

    loadButton.setButtonText ("OPEN FILE");
    fetchUrlButton.setButtonText ("IMPORT URL");
    previewButton.setButtonText (audioProcessor.isPreviewing() ? "PLAYING..." : "PREVIEW");
    stopButton.setButtonText ("STOP");
    exportButton.setButtonText ("EXPORT + DRAG");

    loadButton.setBounds (40, 176, 128, 36);
    fileLabel.setBounds (180, 176, contentWidth - 140, 36);
    urlInput.setBounds (40, 132, width - 224, 34);
    fetchUrlButton.setBounds (width - 172, 132, 132, 34);

    startLabel.setVisible (false);
    endLabel.setVisible (false);
    startSlider.setVisible (false);
    endSlider.setVisible (false);
    selectionInfo.setBounds (40, 457, contentWidth, 25);

    auto options = juce::Rectangle<int> (40, 505, contentWidth, 34);
    snapButton.setBounds (options.removeFromLeft (150));
    monoButton.setBounds (options.removeFromLeft (100));
    bitDepthBox.setBounds (options.removeFromLeft (145).reduced (2, 1));

    auto actions = juce::Rectangle<int> (40, 565, contentWidth, 48);
    previewButton.setBounds (actions.removeFromLeft (150));
    actions.removeFromLeft (12);
    stopButton.setBounds (actions.removeFromLeft (100));
    actions.removeFromLeft (12);
    exportButton.setBounds (actions.removeFromLeft (190));
}

tton.setButtonText ("STOP");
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
