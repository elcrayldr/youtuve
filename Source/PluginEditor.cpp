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
        setColour (juce::TextButton::buttonColourId, juce::Colour (0xff10243d));
        setColour (juce::TextButton::buttonOnColourId, juce::Colour (0xff123b58));
        setColour (juce::TextButton::textColourOffId, juce::Colour (0xffdcecff));
        setColour (juce::TextButton::textColourOnId, juce::Colour (0xffffffff));
        setColour (juce::ComboBox::backgroundColourId, juce::Colour (0xff071528));
        setColour (juce::ComboBox::textColourId, juce::Colour::fromRGB (246, 242, 222));
        setColour (juce::ComboBox::outlineColourId, juce::Colour (0xff08dfff).withAlpha (0.72f));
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
        g.setFont (juce::FontOptions (13.0f, juce::Font::bold).withName ("Arial"));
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
    setSize (1152, 648);
    getConstrainer()->setFixedAspectRatio (16.0 / 9.0);
    setResizable (true, true);
    setResizeLimits (960, 540, 1920, 1080);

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
    const auto sx = static_cast<float> (getWidth()) / 1536.0f;
    const auto sy = static_cast<float> (getHeight()) / 864.0f;
    return { juce::roundToInt (152.0f * sx), juce::roundToInt (268.0f * sy),
             juce::roundToInt (1236.0f * sx), juce::roundToInt (203.0f * sy) };
}

void SampleGrabberAudioProcessorEditor::paint (juce::Graphics& g)
{
    const auto sx = static_cast<float> (getWidth()) / 1536.0f;
    const auto sy = static_cast<float> (getHeight()) / 864.0f;
    juce::Graphics::ScopedSaveState state (g);
    g.addTransform (juce::AffineTransform::scale (sx, sy));

    const auto cyan = juce::Colour (0xff08dfff);
    const auto blue = juce::Colour (0xff087cff);
    const auto violet = juce::Colour (0xffa51cff);
    const auto ink = juce::Colour (0xff050b17);
    const auto pale = juce::Colour (0xffdcecff);

    g.fillAll (ink);
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xff101b31), 0, 0,
        juce::Colour (0xff030712), 1536, 864, false));
    g.fillRect (0, 0, 1536, 864);

    // Layered metallic chassis and restrained neon edge lighting.
    for (int i = 0; i < 4; ++i)
    {
        const auto inset = 12.0f + i * 7.0f;
        g.setColour (i == 0 ? juce::Colour (0xff263b58) : juce::Colour (0xff101d31));
        g.drawRoundedRectangle (inset, inset, 1536.0f - inset * 2.0f,
                                864.0f - inset * 2.0f, 18.0f - i, 3.0f - i * 0.45f);
    }
    g.setColour (cyan.withAlpha (0.9f));
    g.drawLine (26, 22, 410, 22, 3.0f);
    g.drawLine (26, 22, 26, 832, 3.0f);
    g.setColour (violet.withAlpha (0.9f));
    g.drawLine (1510, 28, 1510, 836, 3.0f);
    g.drawLine (1120, 22, 1508, 22, 2.5f);

    auto panel = [&g] (float x, float y, float w, float h, juce::Colour edge)
    {
        g.setColour (juce::Colour (0xe9071020));
        g.fillRoundedRectangle (x, y, w, h, 13.0f);
        g.setColour (juce::Colour (0xff233a59));
        g.drawRoundedRectangle (x, y, w, h, 13.0f, 3.0f);
        g.setColour (edge.withAlpha (0.8f));
        g.drawRoundedRectangle (x + 3, y + 3, w - 6, h - 6, 10.0f, 1.2f);
    };

    panel (28, 24, 1480, 158, cyan);
    panel (28, 204, 1480, 308, cyan);
    panel (62, 524, 1380, 142, violet);
    panel (72, 680, 350, 136, cyan);
    panel (434, 680, 620, 136, cyan);
    panel (1090, 680, 356, 136, violet);

    g.setColour (pale);
    g.setFont (juce::FontOptions (38.0f, juce::Font::bold));
    g.drawText ("SAMPLE GRABBER", 430, 78, 410, 52, juce::Justification::centredLeft);
    g.setColour (juce::Colour (0xff8298b8));
    g.setFont (juce::FontOptions (17.0f));
    g.drawText ("DOWNLOAD   •   PREVIEW   •   EXPORT", 432, 130, 410, 25,
                juce::Justification::centredLeft);

    // Header status panel.
    panel (1128, 78, 250, 76, cyan);
    g.setColour (downloadInProgress ? juce::Colour (0xff20f6a0) : juce::Colour (0xff20f6a0));
    g.fillEllipse (1160, 101, 17, 17);
    g.setColour (juce::Colour (0xff20f6a0));
    g.setFont (juce::FontOptions (21.0f, juce::Font::bold));
    g.drawText (downloadInProgress ? "DOWNLOADING" : "READY", 1190, 91, 170, 28,
                juce::Justification::centredLeft);
    g.setColour (pale.withAlpha (0.78f));
    g.setFont (juce::FontOptions (17.0f));
    g.drawText (audioProcessor.hasSourceAudio() ? "Audio loaded" : "Idle...", 1190, 120, 170, 25,
                juce::Justification::centredLeft);

    // Waveform display: actual source peaks, range handles and playback position.
    const auto wave = getWaveformBounds();
    g.setColour (juce::Colour (0xff050c1b));
    g.fillRoundedRectangle (wave.toFloat(), 7.0f);
    g.setColour (cyan.withAlpha (0.75f));
    g.drawRoundedRectangle (wave.toFloat(), 7.0f, 1.5f);
    for (int i = 1; i < 12; ++i)
    {
        const auto x = wave.getX() + wave.getWidth() * i / 12;
        g.setColour (pale.withAlpha (0.08f));
        g.drawVerticalLine (x, static_cast<float> (wave.getY() + 8),
                            static_cast<float> (wave.getBottom() - 8));
    }

    if (audioProcessor.hasSourceAudio())
    {
        const auto startX = wave.getX() + juce::roundToInt (startSlider.getValue() * wave.getWidth());
        const auto endX = wave.getX() + juce::roundToInt (endSlider.getValue() * wave.getWidth());
        g.setColour (cyan.withAlpha (0.20f));
        g.fillRect (juce::Rectangle<int> (startX, wave.getY(), juce::jmax (1, endX - startX), wave.getHeight()));
        const auto peaks = audioProcessor.getWaveformPeaks (wave.getWidth());
        const auto mid = wave.getCentreY();
        for (int x = 0; x < peaks.size(); ++x)
        {
            const auto peak = juce::jlimit (0.0f, 1.0f, peaks.getReference (x));
            const auto h = juce::jmax (1.0f, peak * static_cast<float> (wave.getHeight()) * 0.43f);
            const auto px = wave.getX() + x;
            const auto colour = px < startX || px > endX ? violet : cyan;
            g.setColour (colour.withAlpha (0.95f));
            g.drawLine (static_cast<float> (px), static_cast<float> (mid) - h,
                        static_cast<float> (px), static_cast<float> (mid) + h, 1.25f);
        }
        g.setColour (cyan);
        g.drawLine (static_cast<float> (startX), static_cast<float> (wave.getY()),
                    static_cast<float> (startX), static_cast<float> (wave.getBottom()), 2.5f);
        g.fillRoundedRectangle (static_cast<float> (startX - 25), static_cast<float> (wave.getY() - 36),
                                50, 30, 6);
        g.setColour (ink);
        g.setFont (juce::FontOptions (18.0f, juce::Font::bold));
        g.drawText ("IN", startX - 25, wave.getY() - 35, 50, 28, juce::Justification::centred);
        g.setColour (violet);
        g.drawLine (static_cast<float> (endX), static_cast<float> (wave.getY()),
                    static_cast<float> (endX), static_cast<float> (wave.getBottom()), 2.5f);
        g.fillRoundedRectangle (static_cast<float> (endX - 28), static_cast<float> (wave.getY() - 36),
                                56, 30, 6);
        g.setColour (ink);
        g.drawText ("OUT", endX - 28, wave.getY() - 35, 56, 28, juce::Justification::centred);
    }
    else
    {
        g.setColour (pale.withAlpha (0.6f));
        g.setFont (juce::FontOptions (22.0f));
        g.drawText ("LOAD AUDIO OR PASTE A URL TO BEGIN", wave, juce::Justification::centred);
    }

    // Meter columns and channel labels.
    for (int channel = 0; channel < 2; ++channel)
    {
        const auto x = channel == 0 ? 48.0f : 1452.0f;
        for (int n = 0; n < 12; ++n)
        {
            const auto y = 244.0f + n * 19.0f;
            g.setColour ((n < 8 ? cyan : violet).withAlpha (0.72f));
            g.fillRoundedRectangle (x, y, 22.0f, 12.0f, 3.0f);
        }
        g.setColour (pale);
        g.setFont (juce::FontOptions (18.0f, juce::Font::bold));
        g.drawText (channel == 0 ? "L" : "R", static_cast<int> (x - 3), 462, 30, 25,
                    juce::Justification::centred);
    }

    g.setColour (pale.withAlpha (0.82f));
    g.setFont (juce::FontOptions (19.0f));
    g.drawText (audioProcessor.hasSourceAudio() ? audioProcessor.getLoadedFileName() : "Fuente: YouTube / URL",
                175, 700, 225, 30, juce::Justification::centredLeft);
    g.setFont (juce::FontOptions (16.0f));
    g.drawText ("Duración: " + juce::String (audioProcessor.getSourceDurationSeconds(), 2) + " s",
                175, 744, 225, 26, juce::Justification::centredLeft);
    g.setColour (pale.withAlpha (0.9f));
    g.setFont (juce::FontOptions (18.0f));
    g.drawText (downloadInProgress ? "Descargando y convirtiendo..." :
                (audioProcessor.hasSourceAudio() ? "Listo para reproducir..." : "Esperando audio..."),
                466, 706, 540, 28, juce::Justification::centredLeft);
    g.setColour (juce::Colour (0xff15243b));
    g.fillRoundedRectangle (466, 744, 560, 22, 11);
    g.setColour (cyan.withAlpha (0.9f));
    if (audioProcessor.hasSourceAudio() && audioProcessor.isPreviewing())
        g.fillRoundedRectangle (466, 744, 280, 22, 11);
    else if (audioProcessor.hasSourceAudio())
        g.fillRoundedRectangle (466, 744, 350, 22, 11);
    g.setColour (pale.withAlpha (0.45f));
    g.setFont (juce::FontOptions (13.0f));
    g.drawText ("CRAY LDR  •  SAMPLE GRABBER", 470, 782, 540, 20, juce::Justification::centredLeft);
}
void SampleGrabberAudioProcessorEditor::resized()
{
    const auto sx = static_cast<float> (getWidth()) / 1536.0f;
    const auto sy = static_cast<float> (getHeight()) / 864.0f;
    auto place = [sx, sy] (juce::Component& c, int x, int y, int w, int h)
    {
        c.setBounds (juce::roundToInt (x * sx), juce::roundToInt (y * sy),
                     juce::roundToInt (w * sx), juce::roundToInt (h * sy));
    };

    loadButton.setButtonText ("OPEN FILE");
    fetchUrlButton.setButtonText ("DOWNLOAD");
    previewButton.setButtonText ("PLAY");
    stopButton.setButtonText ("STOP");
    exportButton.setButtonText ("DRAG TO DAW");

    place (loadButton, 92, 700, 130, 82);
    place (fileLabel, 226, 704, 180, 90);
    place (urlInput, 430, 132, 405, 34);
    place (downloadFormatBox, 842, 132, 82, 34);
    place (fetchUrlButton, 932, 126, 160, 46);
    place (previewButton, 655, 535, 182, 122);
    place (stopButton, 850, 535, 168, 122);
    place (exportButton, 1040, 535, 405, 122);

    // Utility/export controls remain available without disturbing the approved layout.
    place (snapButton, 88, 790, 105, 24);
    place (monoButton, 198, 790, 82, 24);
    place (bitDepthBox, 286, 786, 118, 30);
    place (selectionInfo, 440, 780, 600, 24);
    startLabel.setVisible (false);
    endLabel.setVisible (false);
    startSlider.setVisible (false);
    endSlider.setVisible (false);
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
