#include "PluginEditor.h"
#include <cmath>
#if JUCE_WINDOWS
 #include <Windows.h>
#endif

namespace
{
juce::Image createChalkboardTexture()
{
    constexpr int textureSize = 512;
    juce::Image texture (juce::Image::RGB, textureSize, textureSize, true);
    juce::Random random (0x4c445243);
    for (int y = 0; y < textureSize; ++y)
        for (int x = 0; x < textureSize; ++x)
        {
            const auto grain = random.nextInt (31) - 15;
            const auto broad = static_cast<int> (7.0 * std::sin (x * 0.031) + 5.0 * std::sin (y * 0.047));
            const auto edge = juce::jlimit (0, 15, (juce::jmin (juce::jmin (x, y), juce::jmin (textureSize - 1 - x, textureSize - 1 - y))) / 18);
            texture.setPixelAt (x, y, juce::Colour::fromRGB (
                static_cast<juce::uint8> (juce::jlimit (0, 255, 31 + grain + broad - edge)),
                static_cast<juce::uint8> (juce::jlimit (0, 255, 59 + grain + broad - edge)),
                static_cast<juce::uint8> (juce::jlimit (0, 255, 42 + grain + broad - edge))));
        }
    return texture;
}

class ChalkLookAndFeel final : public juce::LookAndFeel_V4
{
public:
    ChalkLookAndFeel()
    {
        setColour (juce::TextButton::buttonColourId, juce::Colour::fromRGB (39, 68, 49));
        setColour (juce::TextButton::buttonOnColourId, juce::Colour::fromRGB (67, 94, 62));
        setColour (juce::TextButton::textColourOffId, juce::Colour::fromRGB (246, 242, 222));
        setColour (juce::TextButton::textColourOnId, juce::Colour::fromRGB (255, 252, 235));
        setColour (juce::ComboBox::backgroundColourId, juce::Colour::fromRGB (25, 48, 34));
        setColour (juce::ComboBox::textColourId, juce::Colour::fromRGB (246, 242, 222));
        setColour (juce::ComboBox::outlineColourId, juce::Colour::fromRGB (218, 218, 194).withAlpha (0.72f));
        setColour (juce::ToggleButton::textColourId, juce::Colour::fromRGB (246, 242, 222));
    }

    void drawButtonBackground (juce::Graphics& g, juce::Button& button,
                               const juce::Colour&, bool highlighted, bool down) override
    {
        const auto area = button.getLocalBounds().toFloat().reduced (2.0f);
        const auto enabled = button.isEnabled();
        const auto active = button.getToggleState();

        if (down)
        {
            g.setColour (juce::Colour::fromRGB (12, 27, 19).withAlpha (0.72f));
            g.fillRoundedRectangle (area, 2.0f);
        }
        else if (highlighted)
        {
            g.setColour (juce::Colour::fromRGB (145, 167, 123).withAlpha (0.10f));
            g.fillRoundedRectangle (area, 2.0f);
        }

        const auto chalk = active ? juce::Colour::fromRGB (166, 197, 140)
                                  : juce::Colour::fromRGB (237, 233, 213);
        juce::Path outline;
        outline.startNewSubPath (area.getX() + 2.0f, area.getY() + 1.5f);
        outline.lineTo (area.getRight() - 2.0f, area.getY() + 1.0f);
        outline.lineTo (area.getRight() - 0.8f, area.getCentreY() - 1.0f);
        outline.lineTo (area.getRight() - 1.8f, area.getBottom() - 1.5f);
        outline.lineTo (area.getX() + 1.0f, area.getBottom() - 0.8f);
        outline.closeSubPath();

        g.setColour (chalk.withAlpha (enabled ? 0.82f : 0.25f));
        g.strokePath (outline, juce::PathStrokeType (1.15f));
        g.setColour (chalk.withAlpha (enabled ? 0.18f : 0.07f));
        g.strokePath (outline, juce::PathStrokeType (2.8f));
    }

    void drawButtonText (juce::Graphics& g, juce::TextButton& button,
                         bool highlighted, bool down) override
    {
        juce::ignoreUnused (highlighted, down);
        const auto textColour = button.findColour (button.getToggleState()
            ? juce::TextButton::textColourOnId : juce::TextButton::textColourOffId);
        g.setColour (textColour.withAlpha (button.isEnabled() ? 1.0f : 0.38f));
        g.setFont (juce::FontOptions (13.0f, juce::Font::bold).withName ("Kalam"));
        g.drawFittedText (button.getButtonText(), button.getLocalBounds().reduced (5, 2),
                          juce::Justification::centred, 1);
    }

    void drawComboBox (juce::Graphics& g, int width, int height, bool isButtonDown,
                       int buttonX, int buttonY, int buttonW, int buttonH,
                       juce::ComboBox& box) override
    {
        juce::ignoreUnused (isButtonDown, buttonX, buttonY, buttonW, buttonH);
        auto area = juce::Rectangle<float> (0.8f, 0.8f, static_cast<float> (width) - 1.6f,
                                            static_cast<float> (height) - 1.6f);
        g.setColour (box.findColour (juce::ComboBox::backgroundColourId));
        g.fillRoundedRectangle (area, 3.5f);
        g.setColour (box.findColour (juce::ComboBox::outlineColourId));
        g.drawRoundedRectangle (area, 3.5f, 1.0f);
        juce::Path arrow;
        const auto cx = static_cast<float> (width) - 15.0f;
        const auto cy = static_cast<float> (height) * 0.5f;
        arrow.startNewSubPath (cx - 4.0f, cy - 2.0f);
        arrow.lineTo (cx, cy + 2.0f);
        arrow.lineTo (cx + 4.0f, cy - 2.0f);
        g.strokePath (arrow, juce::PathStrokeType (1.5f));
    }

    void drawToggleButton (juce::Graphics& g, juce::ToggleButton& button,
                           bool highlighted, bool down) override
    {
        juce::ignoreUnused (highlighted, down);
        const auto box = juce::Rectangle<float> (1.0f, 6.0f, 17.0f, 17.0f);
        g.setColour (juce::Colour::fromRGB (20, 39, 28));
        g.fillRoundedRectangle (box, 2.0f);
        g.setColour (juce::Colour::fromRGB (236, 232, 209).withAlpha (0.85f));
        g.drawRoundedRectangle (box, 2.0f, 1.0f);
        if (button.getToggleState())
        {
            juce::Path tick;
            tick.startNewSubPath (4.0f, 14.0f);
            tick.lineTo (8.0f, 18.0f);
            tick.lineTo (15.0f, 10.0f);
            g.strokePath (tick, juce::PathStrokeType (2.0f));
        }
        g.setColour (button.findColour (juce::ToggleButton::textColourId));
        g.setFont (juce::FontOptions (12.0f).withName ("Kalam"));
        g.drawFittedText (button.getButtonText(), 25, 2, button.getWidth() - 27,
                          button.getHeight() - 4, juce::Justification::centredLeft, 1);
    }
};

ChalkLookAndFeel chalkLookAndFeel;
const juce::Image chalkboardTexture = createChalkboardTexture();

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
}

SampleGrabberAudioProcessorEditor::SampleGrabberAudioProcessorEditor (SampleGrabberAudioProcessor& p)
    : AudioProcessorEditor (&p), audioProcessor (p)
{
    setSize (820, 640);
    setResizable (true, true);
    setResizeLimits (700, 600, 1400, 1000);

    juce::TextButton* buttons[] = { &loadButton, &fetchUrlButton, &previewButton, &stopButton, &exportButton };
    for (auto* button : buttons)
        addAndMakeVisible (*button);

    addAndMakeVisible (fileLabel);
    addAndMakeVisible (urlInput);
    addAndMakeVisible (downloadFormatBox);
    downloadFormatBox.addItem ("WAV", 1);
    downloadFormatBox.addItem ("MP3", 2);
    downloadFormatBox.setSelectedId (1, juce::dontSendNotification);
    downloadFormatBox.setTooltip ("Download and convert audio to WAV or MP3 using yt-dlp and FFmpeg.");
    urlInput.setTextToShowWhenEmpty ("PEGA UN ENLACE DE AUDIO O PÁGINA", juce::Colour::fromRGB (190, 196, 177));
    urlInput.setColour (juce::TextEditor::backgroundColourId, juce::Colour::fromRGB (24, 47, 34));
    urlInput.setColour (juce::TextEditor::textColourId, juce::Colour::fromRGB (245, 241, 220));
    urlInput.setColour (juce::TextEditor::outlineColourId, juce::Colour::fromRGB (230, 226, 204));
    urlInput.setColour (juce::TextEditor::focusedOutlineColourId, juce::Colour::fromRGB (255, 249, 224));
    urlInput.setFont (juce::FontOptions (13.0f).withName ("Kalam"));
    fileLabel.setText ("No audio loaded", juce::dontSendNotification);
    fileLabel.setColour (juce::Label::textColourId, juce::Colour::fromRGB (245, 241, 220));
    fileLabel.setFont (juce::FontOptions (13.0f).withName ("Kalam"));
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
        label->setFont (juce::FontOptions (12.0f).withName ("Kalam"));
    }
    startLabel.setText ("START", juce::dontSendNotification);
    endLabel.setText ("END", juce::dontSendNotification);
    selectionInfo.setJustificationType (juce::Justification::centredRight);
    selectionInfo.setFont (juce::FontOptions (11.0f).withName ("Kalam"));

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
    for (auto* button : buttons)
    {
        button->setColour (juce::TextButton::buttonColourId, board.brighter (0.12f));
        button->setColour (juce::TextButton::buttonOnColourId, juce::Colour::fromRGB (74, 105, 68));
        button->setColour (juce::TextButton::textColourOffId, chalk);
        button->setColour (juce::TextButton::textColourOnId, chalk);
        button->setLookAndFeel (nullptr);
    }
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
        slider->setColour (juce::Slider::thumbColourId, chalk);
        slider->setColour (juce::Slider::trackColourId, chalk.withAlpha (0.75f));
        slider->setColour (juce::Slider::backgroundColourId, juce::Colour::fromRGB (15, 35, 25));
        slider->setColour (juce::Slider::textBoxTextColourId, chalk);
        slider->setColour (juce::Slider::textBoxBackgroundColourId, board);
        slider->setColour (juce::Slider::textBoxOutlineColourId, chalk.withAlpha (0.7f));
    }

    for (auto* button : buttons)
        button->setLookAndFeel (&chalkLookAndFeel);
    for (auto* combo : { &downloadFormatBox, &bitDepthBox })
        combo->setLookAndFeel (&chalkLookAndFeel);
    for (auto* toggle : { &snapButton, &monoButton })
        toggle->setLookAndFeel (&chalkLookAndFeel);
    for (auto* slider : { &startSlider, &endSlider })
        slider->setLookAndFeel (&chalkLookAndFeel);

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

    // Full chalkboard canvas with a restrained, physical frame.
    auto boardBounds = bounds.reduced (13.0f);
    g.setColour (juce::Colour::fromRGB (8, 15, 11));
    g.fillRect (bounds);
    g.setColour (juce::Colour::fromRGB (43, 62, 47));
    g.fillRoundedRectangle (boardBounds, 5.0f);
    g.setColour (juce::Colour::fromRGB (108, 126, 91).withAlpha (0.72f));
    g.drawRoundedRectangle (boardBounds.reduced (1.5f), 4.0f, 1.4f);
    g.setColour (juce::Colour::fromRGB (8, 18, 12).withAlpha (0.72f));
    g.fillRoundedRectangle (boardBounds.reduced (7.0f), 2.0f);

    auto texturedArea = boardBounds.reduced (9.0f);
    {
        juce::Graphics::ScopedSaveState savedState (g);
        juce::Path boardClip;
        boardClip.addRoundedRectangle (texturedArea.toFloat(), 2.0f);
        g.reduceClipRegion (boardClip);
        g.drawImage (chalkboardTexture, texturedArea.toFloat());
        g.setGradientFill (juce::ColourGradient (
            juce::Colour::fromRGB (5, 13, 8).withAlpha (0.34f),
            static_cast<float> (texturedArea.getX()), static_cast<float> (texturedArea.getY()),
            juce::Colour::fromRGB (5, 13, 8).withAlpha (0.02f),
            static_cast<float> (texturedArea.getRight()), static_cast<float> (texturedArea.getCentreY()), false));
        g.fillRect (texturedArea);
    }

    // Fixed-seed chalk dust: stable across repaints and inexpensive to render.
    juce::Random dust (0x51a1c0);
    for (int i = 0; i < 950; ++i)
    {
        const auto x = texturedArea.getX() + 5.0f + dust.nextFloat() * (texturedArea.getWidth() - 10.0f);
        const auto y = texturedArea.getY() + 5.0f + dust.nextFloat() * (texturedArea.getHeight() - 10.0f);
        const auto radius = 0.25f + dust.nextFloat() * 0.75f;
        g.setColour (chalk.withAlpha (0.018f + dust.nextFloat() * 0.045f));
        g.fillEllipse (x, y, radius, radius);
    }

    g.setColour (chalk.withAlpha (0.92f));
    g.setFont (juce::FontOptions (34.0f, juce::Font::bold).withName ("Cabin Sketch"));
    g.drawText ("CRAY LDR", 35, 27, 330, 43, juce::Justification::left);
    g.setFont (juce::FontOptions (13.0f).withName ("Kalam"));
    g.drawText ("SAMPLE GRABBER  /  AUDIO REGION WORKSTATION", 39, 72, 550, 23,
                juce::Justification::left);
    g.setColour (downloadInProgress ? juce::Colour::fromRGB (112, 205, 124) : chalk.withAlpha (0.25f));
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
            const auto top = static_cast<float> (mid) - height;
            const auto bottom = static_cast<float> (mid) + height;
            const auto wobble = (waveformDust.nextFloat() - 0.5f) * 0.8f;
            g.setColour (chalk.withAlpha (0.22f));
            g.drawLine (static_cast<float> (px) - 0.45f, top - 0.6f,
                        static_cast<float> (px) - 0.45f, bottom + 0.6f, 2.0f);
            g.setColour (chalk.withAlpha (0.88f));
            g.drawLine (static_cast<float> (px) + wobble, top,
                        static_cast<float> (px) + wobble * 0.35f, bottom, 1.0f);
            if (x % 4 == 0)
            {
                g.setColour (chalk.withAlpha (0.24f));
                g.fillEllipse (static_cast<float> (px) + waveformDust.nextFloat() * 2.0f - 1.0f,
                               top - 1.2f, 0.8f, 0.8f);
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
        g.setFont (juce::FontOptions (14.0f).withName ("Kalam"));
        g.drawText ("OPEN AUDIO  •  WAV / AIFF / FLAC / OGG",
                    wave, juce::Justification::centred);
    }

    g.setColour (chalk.withAlpha (0.55f));
    g.setFont (juce::FontOptions (10.0f).withName ("Kalam"));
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

    urlInput.setBounds (36, 145, width - 300, 38);
    downloadFormatBox.setBounds (width - 254, 145, 78, 38);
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
    for (auto* component : { static_cast<juce::Component*> (&loadButton),
                             static_cast<juce::Component*> (&fetchUrlButton),
                             static_cast<juce::Component*> (&previewButton),
                             static_cast<juce::Component*> (&stopButton),
                             static_cast<juce::Component*> (&exportButton),
                             static_cast<juce::Component*> (&downloadFormatBox),
                             static_cast<juce::Component*> (&bitDepthBox),
                             static_cast<juce::Component*> (&snapButton),
                             static_cast<juce::Component*> (&monoButton),
                             static_cast<juce::Component*> (&startSlider),
                             static_cast<juce::Component*> (&endSlider) })
        component->setLookAndFeel (nullptr);
    if (downloadInProgress && downloadProcess.isRunning())
    {
        downloadProcess.kill();
        downloadProcess.waitForProcessToFinish (2000);
    }
}

void SampleGrabberAudioProcessorEditor::timerCallback()
{
    if (downloadInProgress)
    {
        const auto output = downloadProcess.readAllProcessOutput();
        if (output.isNotEmpty())
        {
            downloadOutput += output;
            const auto lines = juce::StringArray::fromLines (output.trim());
            if (! lines.isEmpty())
                fileLabel.setText (lines[lines.size() - 1].trim().substring (0, 150), juce::dontSendNotification);
        }
        if (! downloadProcess.isRunning())
            finishMediaDownload();
    }
    else
    {
        const auto path = audioProcessor.getLoadedFilePath();
        const auto name = audioProcessor.getLoadedFileName();
        if (! downloadFailed)
        {
            if (name.isNotEmpty() && ! juce::File (path).existsAsFile())
                fileLabel.setText ("MISSING: " + name + "  —  LOAD AUDIO TO RELINK", juce::dontSendNotification);
            else
                fileLabel.setText (name.isNotEmpty() ? name : "No audio loaded", juce::dontSendNotification);
        }
    }
    previewButton.setButtonText (audioProcessor.isPreviewing() ? "PLAYING..." : "PLAY");
    previewButton.setEnabled (audioProcessor.hasSourceAudio() && ! downloadInProgress);
    stopButton.setButtonText (downloadInProgress ? "CANCEL DOWNLOAD" : "STOP");
    stopButton.setEnabled (downloadInProgress || audioProcessor.isPreviewing());
    fetchUrlButton.setEnabled (! downloadInProgress);
    exportButton.setEnabled (audioProcessor.hasSourceAudio() && ! downloadInProgress);
    exportButton.setColour (juce::TextButton::buttonColourId, audioProcessor.hasSourceAudio()
        ? juce::Colour::fromRGB (66, 94, 57) : juce::Colour::fromRGB (34, 48, 37));
    updateSelectionReadout();
}

void SampleGrabberAudioProcessorEditor::chooseAudioFile()
{
    auto chooser = std::make_shared<juce::FileChooser> (
        "Load or relink audio", juce::File{}, "*.wav;*.mp3;*.aif;*.aiff;*.flac;*.ogg");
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
            safeThis->downloadFailed = false;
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
