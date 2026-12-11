#include "PluginEditor.h"
#include <cmath>
#if JUCE_WINDOWS
 #include <Windows.h>
 #include <wincodec.h>
#endif

namespace
{
#if JUCE_WINDOWS
juce::Image loadJpegWithWindowsImagingComponent (const void* bytes, size_t byteCount)
{
    if (bytes == nullptr || byteCount == 0 || byteCount > 0xffffffffu)
        return {};

    const auto comResult = CoInitializeEx (nullptr, COINIT_APARTMENTTHREADED);
    const auto shouldUninitialize = SUCCEEDED (comResult);
    if (FAILED (comResult) && comResult != RPC_E_CHANGED_MODE)
        return {};

    IWICImagingFactory* factory = nullptr;
    IWICStream* stream = nullptr;
    IWICBitmapDecoder* decoder = nullptr;
    IWICBitmapFrameDecode* frame = nullptr;
    IWICFormatConverter* converter = nullptr;
    juce::Image result;

    HRESULT hr = CoCreateInstance (CLSID_WICImagingFactory, nullptr, CLSCTX_INPROC_SERVER,
                                   IID_PPV_ARGS (&factory));
    if (SUCCEEDED (hr))
        hr = factory->CreateStream (&stream);
    if (SUCCEEDED (hr))
        hr = stream->InitializeFromMemory (const_cast<BYTE*> (static_cast<const BYTE*> (bytes)),
                                           static_cast<DWORD> (byteCount));
    if (SUCCEEDED (hr))
        hr = factory->CreateDecoderFromStream (stream, nullptr, WICDecodeMetadataCacheOnLoad, &decoder);
    if (SUCCEEDED (hr))
        hr = decoder->GetFrame (0, &frame);
    if (SUCCEEDED (hr))
        hr = factory->CreateFormatConverter (&converter);

    UINT width = 0, height = 0;
    if (SUCCEEDED (hr))
        hr = frame->GetSize (&width, &height);
    if (SUCCEEDED (hr) && width > 0 && height > 0 && width <= 8192 && height <= 8192)
        hr = converter->Initialize (frame, GUID_WICPixelFormat32bppBGRA,
                                    WICBitmapDitherTypeNone, nullptr, 0.0,
                                    WICBitmapPaletteTypeCustom);
    else if (SUCCEEDED (hr))
        hr = E_INVALIDARG;

    if (SUCCEEDED (hr))
    {
        result = juce::Image (juce::Image::ARGB, static_cast<int> (width),
                              static_cast<int> (height), true);
        juce::Image::BitmapData bitmap (result, juce::Image::BitmapData::writeOnly);
        hr = converter->CopyPixels (nullptr, static_cast<UINT> (bitmap.lineStride),
                                    static_cast<UINT> (bitmap.lineStride * bitmap.height), bitmap.data);
        if (FAILED (hr))
            result = {};
    }

    if (converter != nullptr) converter->Release();
    if (frame != nullptr) frame->Release();
    if (decoder != nullptr) decoder->Release();
    if (stream != nullptr) stream->Release();
    if (factory != nullptr) factory->Release();
    if (shouldUninitialize)
        CoUninitialize();

    return result;
}
#endif

juce::Image createCrayLdrLogo()
{
    static const char* encoded = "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";
    juce::MemoryOutputStream decoded;
    if (! juce::Base64::convertFromBase64 (decoded, encoded))
        return {};
#if JUCE_WINDOWS
    return loadJpegWithWindowsImagingComponent (decoded.getData(), decoded.getDataSize());
#else
    return juce::ImageFileFormat::loadFrom (decoded.getData(), decoded.getDataSize());
#endif
    juce::MemoryOutputStream decoded;
    if (! juce::Base64::convertFromBase64 (decoded, encoded))
        return {};
    return juce::ImageFileFormat::loadFrom (decoded.getData(), decoded.getDataSize());
}

class CyberpunkLookAndFeel final : public juce::LookAndFeel_V4
{
public:
    CyberpunkLookAndFeel()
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

    void drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height,
                           float sliderPosProportional, float rotaryStartAngle,
                           float rotaryEndAngle, juce::Slider& slider) override
    {
        juce::ignoreUnused (slider);
        const auto bounds = juce::Rectangle<float> (static_cast<float> (x),
            static_cast<float> (y), static_cast<float> (width), static_cast<float> (height)).reduced (5.0f);
        const auto diameter = juce::jmin (bounds.getWidth(), bounds.getHeight());
        const auto knob = juce::Rectangle<float> (bounds.getCentreX() - diameter * 0.5f,
            bounds.getCentreY() - diameter * 0.5f, diameter, diameter);
        const auto centre = knob.getCentre();
        const auto radius = diameter * 0.5f;
        const auto cyan = juce::Colour (0xff08dfff);
        const auto violet = juce::Colour (0xffb52cff);
        const auto angle = rotaryStartAngle + sliderPosProportional * (rotaryEndAngle - rotaryStartAngle);

        // Physical outer halo, machined metal rim and recessed control cap.
        g.setColour (cyan.withAlpha (0.12f));
        g.fillEllipse (knob.expanded (4.0f));
        g.setGradientFill (juce::ColourGradient (juce::Colour (0xff9db6d2),
            knob.getX(), knob.getY(), juce::Colour (0xff111c2c),
            knob.getRight(), knob.getBottom(), true));
        g.fillEllipse (knob);
        g.setColour (juce::Colour (0xff020711));
        g.fillEllipse (knob.reduced (3.0f));
        g.setGradientFill (juce::ColourGradient (juce::Colour (0xff405875),
            knob.getX() + radius * 0.25f, knob.getY() + radius * 0.12f,
            juce::Colour (0xff080f1c), knob.getRight(), knob.getBottom(), true));
        g.fillEllipse (knob.reduced (7.0f));
        g.setColour (juce::Colour (0xffb6cce2).withAlpha (0.45f));
        g.drawEllipse (knob.reduced (2.0f), 1.2f);

        // Illuminated value arc and precise position marker.
        juce::Path arc;
        arc.addCentredArc (centre.x, centre.y, radius - 2.0f, radius - 2.0f,
                           0.0f, rotaryStartAngle, rotaryEndAngle, true);
        g.setColour (juce::Colour (0xff263b54));
        g.strokePath (arc, juce::PathStrokeType (2.8f));
        juce::Path activeArc;
        activeArc.addCentredArc (centre.x, centre.y, radius - 2.0f, radius - 2.0f,
                                 0.0f, rotaryStartAngle, angle, true);
        g.setColour (violet.withAlpha (0.92f));
        g.strokePath (activeArc, juce::PathStrokeType (3.2f));
        const auto markerX = centre.x + std::sin (angle) * (radius - 10.0f);
        const auto markerY = centre.y - std::cos (angle) * (radius - 10.0f);
        g.setColour (cyan.withAlpha (0.22f));
        g.drawLine (centre.x, centre.y, markerX, markerY, 6.0f);
        g.setColour (juce::Colours::white.withAlpha (0.96f));
        g.drawLine (centre.x, centre.y, markerX, markerY, 2.2f);
        g.setColour (cyan);
        g.fillEllipse (markerX - 2.5f, markerY - 2.5f, 5.0f, 5.0f);
        if (slider.isMouseOverOrDragging())
        {
            g.setColour (cyan.withAlpha (0.24f));
            g.drawEllipse (knob.expanded (5.0f), 2.0f);
        }
    }

    void drawButtonBackground (juce::Graphics& g, juce::Button& button,
                               const juce::Colour&, bool highlighted, bool down) override
    {
        const auto bounds = button.getLocalBounds().toFloat().reduced (3.0f);
        const auto label = button.getButtonText();
        const auto isTransport = label.containsIgnoreCase ("PLAY") || label.containsIgnoreCase ("STOP") || label.containsIgnoreCase ("CANCEL");
        const auto isViolet = label.containsIgnoreCase ("DRAG") || label.containsIgnoreCase ("OUT");
        const auto accent = isViolet ? juce::Colour (0xffb52cff) : juce::Colour (0xff08dfff);

        // Deep, layered hardware face with a machined bevel and restrained edge glow.
        g.setColour (juce::Colour (0xff01040b).withAlpha (0.96f));
        if (isTransport)
        {
            const auto diameter = juce::jmin (bounds.getWidth(), bounds.getHeight()) - 8.0f;
            const auto circle = juce::Rectangle<float> (bounds.getCentreX() - diameter * 0.5f,
                bounds.getCentreY() - diameter * 0.5f, diameter, diameter);
            g.fillEllipse (circle.expanded (7.0f));
            g.setGradientFill (juce::ColourGradient (juce::Colour (0xff3d5874),
                circle.getX(), circle.getY(), juce::Colour (0xff030814),
                circle.getRight(), circle.getBottom(), true));
            g.fillEllipse (circle);
            g.setColour (juce::Colour (0xff7897b8).withAlpha (0.72f));
            g.drawEllipse (circle, 2.2f);
            g.setColour (accent.withAlpha (highlighted || down ? 0.95f : 0.55f));
            g.drawEllipse (circle.reduced (5.0f), 2.0f);
            if (highlighted || down)
            {
                g.setColour (accent.withAlpha (down ? 0.24f : 0.13f));
                g.fillEllipse (circle.reduced (3.0f));
            }
            return;
        }

        g.fillRoundedRectangle (bounds.translated (2.0f, 4.0f), 13.0f);
        g.setGradientFill (juce::ColourGradient (juce::Colour (0xff354a64),
            bounds.getX(), bounds.getY(), juce::Colour (0xff050b16),
            bounds.getRight(), bounds.getBottom(), false));
        g.fillRoundedRectangle (bounds, 13.0f);
        g.setColour (juce::Colour (0xff829ab8).withAlpha (0.72f));
        g.drawRoundedRectangle (bounds.reduced (1.0f), 12.0f, 2.0f);
        g.setColour (juce::Colour (0xff00040a).withAlpha (0.95f));
        g.drawRoundedRectangle (bounds.reduced (5.0f), 9.0f, 2.0f);
        g.setColour (accent.withAlpha (highlighted || down ? 0.96f : 0.58f));
        g.drawRoundedRectangle (bounds.reduced (3.0f), 10.0f, highlighted ? 2.8f : 1.25f);
        if (highlighted || down)
        {
            g.setColour (accent.withAlpha (down ? 0.20f : 0.10f));
            g.fillRoundedRectangle (bounds.reduced (4.0f), 9.0f);
        }
    }

    void drawButtonText (juce::Graphics& g, juce::TextButton& button,
                         bool highlighted, bool down) override
    {
        juce::ignoreUnused (highlighted, down);
        const auto label = button.getButtonText();
        const auto pale = juce::Colour (0xffe6f4ff);
        const auto cyan = juce::Colour (0xff12dfff);
        const auto violet = juce::Colour (0xffd18aff);
        const auto colour = label.containsIgnoreCase ("OUT") || label.containsIgnoreCase ("DRAG")
                         ? violet : pale;
        g.setColour (button.isEnabled() ? colour : colour.withAlpha (0.30f));

        const auto cx = static_cast<float> (button.getWidth()) * 0.5f;
        const auto cy = static_cast<float> (button.getHeight()) * 0.5f;
        if (label.containsIgnoreCase ("PLAYING") || label.containsIgnoreCase ("PAUSE"))
        {
            g.setColour (cyan);
            g.fillRoundedRectangle (cx - 16.0f, cy - 25.0f, 10.0f, 50.0f, 3.0f);
            g.fillRoundedRectangle (cx + 6.0f, cy - 25.0f, 10.0f, 50.0f, 3.0f);
            return;
        }
        if (label.containsIgnoreCase ("PLAY"))
        {
            juce::Path play;
            play.addTriangle (cx - 16.0f, cy - 29.0f, cx - 16.0f, cy + 29.0f, cx + 31.0f, cy);
            g.setColour (cyan.withAlpha (0.16f));
            g.fillPath (play, juce::AffineTransform::scale (1.22f, 1.22f, cx, cy));
            g.setColour (cyan);
            g.fillPath (play);
            return;
        }
        if (label.containsIgnoreCase ("STOP") || label.containsIgnoreCase ("CANCEL"))
        {
            g.setColour (pale);
            g.fillRoundedRectangle (cx - 15.0f, cy - 15.0f, 30.0f, 30.0f, 4.0f);
            return;
        }
        if (label.containsIgnoreCase ("DRAG"))
        {
            juce::Path arrow;
            arrow.startNewSubPath (62.0f, cy - 27.0f);
            arrow.lineTo (62.0f, cy + 13.0f);
            arrow.startNewSubPath (43.0f, cy - 4.0f);
            arrow.lineTo (62.0f, cy + 15.0f);
            arrow.lineTo (81.0f, cy - 4.0f);
            g.setColour (violet);
            g.strokePath (arrow, juce::PathStrokeType (7.0f, juce::PathStrokeType::curved,
                                                       juce::PathStrokeType::rounded));
            g.setFont (juce::FontOptions (19.0f, juce::Font::bold).withName ("Arial"));
            g.drawFittedText (label, button.getLocalBounds().withTrimmedLeft (112).reduced (5, 2),
                              juce::Justification::centred, 1);
            return;
        }
        if (label.containsIgnoreCase ("EXPORT WAV"))
        {
            juce::Path folder;
            folder.startNewSubPath (28.0f, cy - 10.0f);
            folder.lineTo (44.0f, cy - 10.0f);
            folder.lineTo (51.0f, cy - 3.0f);
            folder.lineTo (70.0f, cy - 3.0f);
            folder.lineTo (70.0f, cy + 15.0f);
            folder.lineTo (28.0f, cy + 15.0f);
            folder.closeSubPath();
            g.setColour (cyan);
            g.strokePath (folder, juce::PathStrokeType (3.2f, juce::PathStrokeType::curved,
                                                        juce::PathStrokeType::rounded));
            g.setFont (juce::FontOptions (18.0f, juce::Font::bold).withName ("Arial"));
            g.drawFittedText (label, button.getLocalBounds().withTrimmedLeft (88).reduced (4, 2),
                              juce::Justification::centred, 1);
            return;
        }
        if (label.containsIgnoreCase ("OPEN"))
        {
            juce::Path note;
            note.startNewSubPath (cx + 7.0f, cy - 19.0f);
            note.lineTo (cx + 7.0f, cy + 10.0f);
            note.startNewSubPath (cx + 7.0f, cy - 19.0f);
            note.lineTo (cx + 23.0f, cy - 23.0f);
            note.lineTo (cx + 23.0f, cy + 5.0f);
            g.setColour (cyan);
            g.strokePath (note, juce::PathStrokeType (3.0f, juce::PathStrokeType::curved,
                                                      juce::PathStrokeType::rounded));
            g.fillEllipse (cx - 7.0f, cy + 4.0f, 15.0f, 11.0f);
            g.fillEllipse (cx + 9.0f, cy - 1.0f, 15.0f, 11.0f);
            return;
        }
        if (label.containsIgnoreCase ("SETTINGS"))
        {
            g.setColour (cyan);
            g.drawEllipse (cx - 10.0f, cy - 10.0f, 20.0f, 20.0f, 3.0f);
            g.fillEllipse (cx - 3.0f, cy - 3.0f, 6.0f, 6.0f);
            for (int i = 0; i < 8; ++i)
            {
                const auto angle = juce::MathConstants<float>::twoPi * i / 8.0f;
                g.drawLine (cx + std::cos (angle) * 11.0f, cy + std::sin (angle) * 11.0f,
                            cx + std::cos (angle) * 17.0f, cy + std::sin (angle) * 17.0f, 3.0f);
            }
            return;
        }
        if (label.containsIgnoreCase ("INFO"))
        {
            g.setColour (pale);
            g.setFont (juce::FontOptions (25.0f, juce::Font::bold));
            g.drawText ("i", button.getLocalBounds(), juce::Justification::centred);
            return;
        }
        if (label.containsIgnoreCase ("SET IN") || label.containsIgnoreCase ("SET OUT"))
        {
            juce::Path flag;
            flag.startNewSubPath (22.0f, cy - 14.0f);
            flag.lineTo (22.0f, cy + 15.0f);
            flag.startNewSubPath (22.0f, cy - 13.0f);
            flag.lineTo (39.0f, cy - 7.0f);
            flag.lineTo (22.0f, cy - 1.0f);
            g.setColour (label.containsIgnoreCase ("OUT") ? violet : cyan);
            g.strokePath (flag, juce::PathStrokeType (2.6f));
            g.setFont (juce::FontOptions (15.0f, juce::Font::bold).withName ("Arial"));
            g.drawFittedText (label, button.getLocalBounds().withTrimmedLeft (42).reduced (3, 2),
                              juce::Justification::centred, 1);
            return;
        }
        g.setFont (juce::FontOptions (13.0f, juce::Font::bold).withName ("Arial"));
        g.drawFittedText (label, button.getLocalBounds().reduced (5, 2),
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
        g.setFont (juce::FontOptions (12.0f).withName ("Arial"));
        g.drawFittedText (button.getButtonText(), 25, 2, button.getWidth() - 27,
                          button.getHeight() - 4, juce::Justification::centredLeft, 1);
    }
};

const juce::Image& getCrayLdrLogo()
{
    // Decode on first editor paint, not during DLL static initialization.
    static const juce::Image logo = createCrayLdrLogo();
    return logo;
}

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
    editorLookAndFeel = std::make_unique<CyberpunkLookAndFeel>();
    auto& cyberpunkLookAndFeel = *editorLookAndFeel;
    setSize (1152, 648);
    // setResizable creates the constrainer; configure it only after creation.
    setResizable (true, true);
    if (auto* constrainer = getConstrainer())
        constrainer->setFixedAspectRatio (16.0 / 9.0);
    setResizeLimits (960, 540, 1920, 1080);

    juce::TextButton* buttons[] = { &loadButton, &fetchUrlButton, &setInButton, &setOutButton, &previewButton, &stopButton, &exportButton, &settingsButton, &infoButton, &saveWavButton };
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
    urlInput.setColour (juce::TextEditor::backgroundColourId, juce::Colour (0xff071528));
    urlInput.setColour (juce::TextEditor::textColourId, juce::Colour (0xffdcecff));
    urlInput.setColour (juce::TextEditor::outlineColourId, juce::Colour (0xff08dfff));
    urlInput.setColour (juce::TextEditor::focusedOutlineColourId, juce::Colour (0xff8ef2ff));
    urlInput.setFont (juce::FontOptions (14.0f).withName ("Arial"));
    fileLabel.setText ("No audio loaded", juce::dontSendNotification);
    fileLabel.setColour (juce::Label::textColourId, juce::Colour::fromRGB (245, 241, 220));
    fileLabel.setFont (juce::FontOptions (13.0f).withName ("Arial"));
    fileLabel.setJustificationType (juce::Justification::centredLeft);
    fileLabel.setTooltip ("Current audio source. Click OPEN to load or relink a local file.");
    loadButton.setTooltip ("Open a local audio file.");
    fetchUrlButton.setTooltip ("Download audio from a supported HTTP or HTTPS source.");
    setInButton.setTooltip ("Set the IN point to the current preview playhead.");
    setOutButton.setTooltip ("Set the OUT point to the current preview playhead.");
    previewButton.setTooltip ("Play or pause the selected region.");
    stopButton.setTooltip ("Stop preview or cancel the current download.");
    exportButton.setTooltip ("Drag the selected region directly into FL Studio or Cubase.");
    saveWavButton.setTooltip ("Export the selected region to a WAV file.");
    settingsButton.setTooltip ("Show advanced export options.");
    infoButton.setTooltip ("About CRAY LDR Sample Grabber.");

    for (auto* slider : { &startSlider, &endSlider })
    {
        addAndMakeVisible (*slider);
        slider->setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
        slider->setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
        slider->setRotaryParameters (juce::MathConstants<float>::pi * 1.25f,
                                     juce::MathConstants<float>::pi * 2.75f, true);
        slider->setNumDecimalPlacesToDisplay (3);
    }

    startSlider.setRange (0.0, 0.99999, 0.00001);
    endSlider.setRange (0.00001, 1.0, 0.00001);
    startSlider.setValue (audioProcessor.getSelectionStart());
    endSlider.setValue (audioProcessor.getSelectionEnd());

    for (auto* label : { &startLabel, &endLabel, &selectionInfo })
    {
        addAndMakeVisible (*label);
        label->setColour (juce::Label::textColourId, juce::Colour::fromRGB (235, 231, 210));
        label->setFont (juce::FontOptions (12.0f).withName ("Arial"));
    }
    startLabel.setText ("IN  0.000", juce::dontSendNotification);
    endLabel.setText ("OUT  1.000", juce::dontSendNotification);
    startLabel.setJustificationType (juce::Justification::centred);
    endLabel.setJustificationType (juce::Justification::centred);
    startSlider.setTooltip ("IN trim: rotate to move the start point of the selected audio.");
    endSlider.setTooltip ("OUT trim: rotate to move the end point of the selected audio.");
    selectionInfo.setJustificationType (juce::Justification::centredRight);
    selectionInfo.setFont (juce::FontOptions (11.0f).withName ("Arial"));

    addAndMakeVisible (zoomBox);
    zoomBox.addItem ("1x", 1);
    zoomBox.addItem ("2x", 2);
    zoomBox.addItem ("4x", 4);
    zoomBox.addItem ("8x", 8);
    zoomBox.setSelectedId (1, juce::dontSendNotification);
    zoomBox.setTooltip ("Zoom the waveform timeline. Drag the selection handles to set the region.");
    zoomBox.setColour (juce::ComboBox::backgroundColourId, juce::Colour (0xff071528));
    zoomBox.setColour (juce::ComboBox::textColourId, juce::Colour (0xffdcecff));
    zoomBox.setColour (juce::ComboBox::outlineColourId, juce::Colour (0xff08dfff).withAlpha (0.8f));

    addAndMakeVisible (snapButton);
    addAndMakeVisible (monoButton);
    snapButton.setToggleState (true, juce::dontSendNotification);
    snapButton.setTooltip ("Snap IN and OUT points to nearby zero crossings.");
    monoButton.setTooltip ("Export the selected region as mono.");

    addAndMakeVisible (bitDepthBox);
    bitDepthBox.addItem ("16-bit WAV", 16);
    bitDepthBox.addItem ("24-bit WAV", 24);
    bitDepthBox.addItem ("32-bit WAV", 32);
    bitDepthBox.setSelectedId (24);
    bitDepthBox.setTooltip ("Select WAV export bit depth (16, 24, or 32-bit).");

    const auto pale = juce::Colour (0xffdcecff);
    const auto panel = juce::Colour (0xff071528);
    for (auto* button : buttons)
    {
        button->setColour (juce::TextButton::buttonColourId, panel.brighter (0.12f));
        button->setColour (juce::TextButton::buttonOnColourId, juce::Colour (0xff0a3b59));
        button->setColour (juce::TextButton::textColourOffId, pale);
        button->setColour (juce::TextButton::textColourOnId, pale);
        button->setLookAndFeel (nullptr);
    }
    for (auto* toggle : { &snapButton, &monoButton })
        toggle->setColour (juce::ToggleButton::textColourId, pale);
    downloadFormatBox.setColour (juce::ComboBox::backgroundColourId, panel);
    downloadFormatBox.setColour (juce::ComboBox::textColourId, pale);
    downloadFormatBox.setColour (juce::ComboBox::outlineColourId, pale.withAlpha (0.8f));
    bitDepthBox.setColour (juce::ComboBox::backgroundColourId, panel);
    bitDepthBox.setColour (juce::ComboBox::textColourId, pale);
    bitDepthBox.setColour (juce::ComboBox::outlineColourId, pale.withAlpha (0.8f));
    for (auto* slider : { &startSlider, &endSlider })
    {
        slider->setColour (juce::Slider::thumbColourId, pale);
        slider->setColour (juce::Slider::trackColourId, pale.withAlpha (0.75f));
        slider->setColour (juce::Slider::backgroundColourId, panel);
        slider->setColour (juce::Slider::textBoxTextColourId, pale);
        slider->setColour (juce::Slider::textBoxBackgroundColourId, panel);
        slider->setColour (juce::Slider::textBoxOutlineColourId, pale.withAlpha (0.7f));
    }

    for (auto* button : buttons)
        button->setLookAndFeel (&cyberpunkLookAndFeel);
    for (auto* combo : { &downloadFormatBox, &bitDepthBox, &zoomBox })
        combo->setLookAndFeel (&cyberpunkLookAndFeel);
    for (auto* toggle : { &snapButton, &monoButton })
        toggle->setLookAndFeel (&cyberpunkLookAndFeel);
    for (auto* slider : { &startSlider, &endSlider })
        slider->setLookAndFeel (&cyberpunkLookAndFeel);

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
    fetchUrlButton.onClick = [this] { showDownloadDialog(); };
    saveWavButton.onClick = [this] { exportSelectionAsWav(); };
    settingsButton.onClick = [this]
    {
        settingsVisible = ! settingsVisible;
        snapButton.setVisible (settingsVisible);
        monoButton.setVisible (settingsVisible);
        bitDepthBox.setVisible (settingsVisible);
        repaint();
    };
    infoButton.onClick = [this]
    {
        juce::AlertWindow::showMessageBoxAsync (juce::AlertWindow::InfoIcon,
            "CRAY LDR — SAMPLE GRABBER",
            "Audio capture, waveform selection and WAV export.\n\n"
            "Drag IN and OUT markers to define the region. Use the zoom selector to inspect transients.\n"
            "PREVIEW plays the selected region; DRAG TO DAW exports the region and starts a file drag.\n"
            "The downloader uses yt-dlp, Deno and FFmpeg. Use only sources you are authorised to download.");
    };
    zoomBox.onChange = [this]
    {
        const auto centre = 0.5 * (startSlider.getValue() + endSlider.getValue());
        waveformZoom = static_cast<double> (zoomBox.getSelectedId());
        const auto visibleRange = 1.0 / waveformZoom;
        waveformViewStart = juce::jlimit (0.0, 1.0 - visibleRange, centre - visibleRange * 0.5);
        refreshWaveformCache();
        repaint();
    };
    setInButton.onClick = [this]
    {
        const auto position = audioProcessor.getPlaybackPosition01();
        startSlider.setValue (juce::jmin (position, endSlider.getValue() - 0.00001));
    };
    setOutButton.onClick = [this]
    {
        const auto position = audioProcessor.getPlaybackPosition01();
        endSlider.setValue (juce::jmax (position, startSlider.getValue() + 0.00001));
    };
    previewButton.onClick = [this]
    {
        if (audioProcessor.isPreviewing())
            audioProcessor.stopPreview();
        else
            audioProcessor.startPreview (startSlider.getValue(), endSlider.getValue());
    };
    stopButton.onClick = [this]
    {
        if (downloadInProgress.load())
        {
            downloadCancelRequested.store (true);
            {
                std::lock_guard<std::mutex> lock (downloadMutex);
                if (activeDownloadProcess != nullptr)
                    activeDownloadProcess->kill();
            }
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

    snapButton.setVisible (false);
    monoButton.setVisible (false);
    bitDepthBox.setVisible (false);
    urlInput.setVisible (false);
    downloadFormatBox.setVisible (false);
    refreshWaveformCache();
    updateSelectionReadout();
    startTimerHz (60);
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
    const auto violet = juce::Colour (0xffb52cff);
    const auto pale = juce::Colour (0xffe4f2ff);
    const auto ink = juce::Colour (0xff030814);
    const auto pulse = 0.5f + 0.5f * std::sin (animationPhase);

    g.fillAll (ink);
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xff1a2b43), 0.0f, 0.0f,
        juce::Colour (0xff02050c), 1536.0f, 864.0f, false));
    g.fillRect (0, 0, 1536, 864);

    // Dark titanium chassis with chamfered corners and a machined double edge.
    juce::Path chassis;
    chassis.startNewSubPath (42.0f, 12.0f);
    chassis.lineTo (1490.0f, 12.0f);
    chassis.lineTo (1524.0f, 47.0f);
    chassis.lineTo (1524.0f, 817.0f);
    chassis.lineTo (1488.0f, 852.0f);
    chassis.lineTo (45.0f, 852.0f);
    chassis.lineTo (12.0f, 818.0f);
    chassis.lineTo (12.0f, 46.0f);
    chassis.closeSubPath();
    g.setColour (juce::Colour (0xff000208));
    g.fillPath (chassis, juce::AffineTransform::translation (0.0f, 8.0f));
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xff526984), 0.0f, 0.0f,
        juce::Colour (0xff07101e), 1536.0f, 864.0f, false));
    g.fillPath (chassis);
    g.setColour (juce::Colour (0xff9db6d2).withAlpha (0.62f));
    g.strokePath (chassis, juce::PathStrokeType (2.5f));
    g.setColour (juce::Colour (0xff00030a));
    g.strokePath (chassis, juce::PathStrokeType (9.0f));
    g.setColour (cyan.withAlpha (0.34f + pulse * 0.25f));
    g.drawLine (28.0f, 44.0f, 28.0f, 815.0f, 5.0f);
    g.drawLine (28.0f, 44.0f, 388.0f, 20.0f, 3.0f);
    g.setColour (violet.withAlpha (0.31f + (1.0f - pulse) * 0.25f));
    g.drawLine (1507.0f, 44.0f, 1507.0f, 815.0f, 5.0f);
    g.drawLine (1150.0f, 20.0f, 1507.0f, 44.0f, 3.0f);

    auto metalPanel = [&g] (float x, float y, float w, float h, juce::Colour edge)
    {
        g.setColour (juce::Colour (0xff000208).withAlpha (0.96f));
        g.fillRoundedRectangle (x + 5.0f, y + 7.0f, w, h, 14.0f);
        g.setGradientFill (juce::ColourGradient (juce::Colour (0xff334a65), x, y,
            juce::Colour (0xff050b16), x + w, y + h, false));
        g.fillRoundedRectangle (x, y, w, h, 13.0f);
        g.setColour (juce::Colour (0xff819bb8).withAlpha (0.72f));
        g.drawRoundedRectangle (x + 1.0f, y + 1.0f, w - 2.0f, h - 2.0f, 12.0f, 2.6f);
        g.setColour (juce::Colour (0xff020611));
        g.drawRoundedRectangle (x + 5.0f, y + 5.0f, w - 10.0f, h - 10.0f, 9.0f, 3.0f);
        g.setColour (edge.withAlpha (0.72f));
        g.drawRoundedRectangle (x + 7.0f, y + 7.0f, w - 14.0f, h - 14.0f, 8.0f, 1.2f);
        g.setColour (juce::Colour (0xffe2f1ff).withAlpha (0.15f));
        g.drawLine (x + 18.0f, y + 9.0f, x + w - 18.0f, y + 9.0f, 1.0f);
    };

    auto screw = [&g] (float x, float y)
    {
        g.setColour (juce::Colour (0xff02050b));
        g.fillEllipse (x - 5.0f, y - 5.0f, 10.0f, 10.0f);
        g.setGradientFill (juce::ColourGradient (juce::Colour (0xff9aacc0), x - 4.0f, y - 4.0f,
            juce::Colour (0xff202d40), x + 4.0f, y + 4.0f, true));
        g.fillEllipse (x - 3.7f, y - 3.7f, 7.4f, 7.4f);
        g.setColour (juce::Colour (0xff111a28));
        g.drawLine (x - 2.0f, y + 2.0f, x + 2.0f, y - 2.0f, 1.0f);
    };

    metalPanel (28, 20, 1480, 162, cyan);
    metalPanel (28, 197, 1480, 320, cyan);
    metalPanel (60, 523, 1385, 143, violet);
    metalPanel (72, 680, 350, 136, cyan);
    metalPanel (434, 680, 620, 136, cyan);
    metalPanel (1090, 680, 356, 136, violet);

    // Layered inner glass surfaces and recessed side-meter wells.
    g.setColour (juce::Colour (0xff020713));
    g.fillRoundedRectangle (145.0f, 260.0f, 1246.0f, 218.0f, 8.0f);
    g.setColour (juce::Colour (0xff4b6685).withAlpha (0.75f));
    g.drawRoundedRectangle (145.0f, 260.0f, 1246.0f, 218.0f, 8.0f, 2.0f);
    g.setColour (cyan.withAlpha (0.22f + pulse * 0.12f));
    g.drawRoundedRectangle (149.0f, 264.0f, 1238.0f, 210.0f, 6.0f, 1.0f);

    for (int i = 0; i < 7; ++i)
    {
        const auto y = 228.0f + i * 15.0f;
        g.setColour (cyan.withAlpha (0.09f));
        g.drawLine (47.0f, y, 99.0f, y, 4.0f);
        g.setColour (violet.withAlpha (0.09f));
        g.drawLine (1437.0f, y, 1488.0f, y, 4.0f);
    }

    // Ambient light sweeps across the chassis without affecting audio processing.
    const auto sweepX = 180.0f + 1180.0f * (0.5f + 0.5f * std::sin (animationPhase * 0.31f));
    g.setColour (cyan.withAlpha (0.075f));
    g.drawLine (sweepX, 24.0f, sweepX + 170.0f, 24.0f, 7.0f);
    g.setColour (violet.withAlpha (0.08f));
    g.drawLine (1536.0f - sweepX, 838.0f, 1536.0f - sweepX + 130.0f, 838.0f, 6.0f);

    // Header identity and live status.
    const auto& logo = getCrayLdrLogo();
    if (logo.isValid())
    {
        g.setColour (juce::Colours::white.withAlpha (0.97f));
        g.drawImage (logo, 91, 40, 282, 126, 0, 0, logo.getWidth(), logo.getHeight());
    }
    g.setColour (pale);
    g.setFont (juce::FontOptions (38.0f, juce::Font::bold).withName ("Arial"));
    g.drawText ("SAMPLE GRABBER", 430, 78, 410, 52, juce::Justification::centredLeft);
    g.setColour (juce::Colour (0xff8298b8));
    g.setFont (juce::FontOptions (16.0f).withName ("Arial"));
    g.drawText ("DOWNLOAD   •   PREVIEW   •   EXPORT", 432, 130, 410, 25,
                juce::Justification::centredLeft);

    for (int i = 0; i < 26; ++i)
    {
        const auto h = 8.0f + 38.0f * (0.18f + 0.82f * std::abs (
            std::sin (animationPhase * 1.4f + i * 0.47f)));
        const auto x = 868.0f + i * 9.0f;
        g.setColour (cyan.withAlpha (0.38f + 0.48f * pulse));
        g.fillRoundedRectangle (x, 151.0f - h, 5.0f, h, 2.0f);
        g.setColour (cyan.withAlpha (0.12f));
        g.drawLine (x + 2.5f, 151.0f - h, x + 2.5f, 151.0f, 4.0f);
    }

    g.setColour (juce::Colour (0xff020713).withAlpha (0.85f));
    g.fillRoundedRectangle (1140.0f, 82.0f, 224.0f, 70.0f, 12.0f);
    g.setColour (cyan.withAlpha (0.55f));
    g.drawRoundedRectangle (1140.0f, 82.0f, 224.0f, 70.0f, 12.0f, 1.2f);
    const auto statusColour = downloadFailed.load() ? juce::Colour (0xffff4f72)
        : (downloadInProgress.load() ? juce::Colour (0xffffbd48) : juce::Colour (0xff20f6a0));
    g.setColour (statusColour.withAlpha (0.72f + pulse * 0.28f));
    g.fillEllipse (1160.0f, 101.0f, 17.0f, 17.0f);
    g.setColour (statusColour);
    g.setFont (juce::FontOptions (21.0f, juce::Font::bold));
    g.drawText (downloadFailed.load() ? "ERROR" : (downloadInProgress.load() ? "WORKING" : "READY"),
                1190, 91, 160, 28, juce::Justification::centredLeft);
    g.setColour (pale.withAlpha (0.78f));
    g.setFont (juce::FontOptions (16.0f));
    g.drawText (downloadInProgress.load() ? juce::String (downloadProgress.load() * 100.0f, 0) + "%  •  Download"
                : (audioProcessor.hasSourceAudio() ? "Audio loaded" : "Idle..."),
                1190, 120, 166, 25, juce::Justification::centredLeft);

    // Waveform grid, timeline and live audio display.
    const juce::Rectangle<float> wave (152.0f, 268.0f, 1236.0f, 203.0f);
    g.setColour (juce::Colour (0xff020816));
    g.fillRoundedRectangle (wave, 6.0f);
    g.setColour (juce::Colour (0xff263e5c));
    g.drawRoundedRectangle (wave, 6.0f, 1.4f);
    for (int i = 0; i <= 24; ++i)
    {
        const auto x = wave.getX() + wave.getWidth() * static_cast<float> (i) / 24.0f;
        g.setColour (pale.withAlpha (i % 4 == 0 ? 0.17f : 0.055f));
        g.drawVerticalLine (juce::roundToInt (x), wave.getY() + 6.0f, wave.getBottom() - 6.0f);
    }
    for (int i = 0; i < 5; ++i)
    {
        const auto y = wave.getY() + wave.getHeight() * static_cast<float> (i) / 4.0f;
        g.setColour (pale.withAlpha (0.07f));
        g.drawHorizontalLine (juce::roundToInt (y), wave.getX(), wave.getRight());
    }

    const auto visibleRange = 1.0 / waveformZoom;
    const auto viewEnd = waveformViewStart + visibleRange;
    const auto duration = audioProcessor.getSourceDurationSeconds();
    auto mapToX = [&wave, this, visibleRange] (double position)
    {
        return wave.getX() + static_cast<float> ((position - waveformViewStart) / visibleRange) * wave.getWidth();
    };

    if (audioProcessor.hasSourceAudio())
    {
        const auto start = audioProcessor.getSelectionStart();
        const auto end = audioProcessor.getSelectionEnd();
        const auto startX = mapToX (start);
        const auto endX = mapToX (end);
        const auto visibleLeft = juce::jmax (wave.getX(), startX);
        const auto visibleRight = juce::jmin (wave.getRight(), endX);
        if (visibleRight > visibleLeft)
        {
            g.setColour (cyan.withAlpha (0.16f + pulse * 0.045f));
            g.fillRect (visibleLeft, wave.getY(), visibleRight - visibleLeft, wave.getHeight());
            g.setColour (cyan.withAlpha (0.12f));
            g.fillRect (visibleLeft, wave.getY() + 2.0f, visibleRight - visibleLeft, wave.getHeight() - 4.0f);
        }

        const auto& peaks = cachedWaveformPeaks;
        const auto mid = wave.getCentreY();
        const auto totalPeaks = peaks.size();
        for (int x = 0; x < juce::roundToInt (wave.getWidth()) && totalPeaks > 0; ++x)
        {
            const auto position = waveformViewStart
                + (static_cast<double> (x) / wave.getWidth()) * visibleRange;
            const auto peakIndex = juce::jlimit (0, juce::jmax (0, totalPeaks - 1),
                juce::roundToInt (position * static_cast<double> (totalPeaks - 1)));
            const auto peak = juce::jlimit (0.0f, 1.0f, peaks.getReference (peakIndex));
            const auto h = juce::jmax (1.0f, peak * wave.getHeight() * 0.43f);
            const auto px = wave.getX() + static_cast<float> (x);
            const auto selected = position >= start && position <= end;
            const auto colour = selected ? cyan : violet;
            g.setColour (colour.withAlpha (selected ? 0.94f : 0.72f));
            g.drawLine (px, mid - h, px, mid + h, selected ? 1.55f : 1.12f);
            if (selected && (x % 3 == 0))
            {
                g.setColour (cyan.withAlpha (0.10f));
                g.drawLine (px, mid - h - 2.0f, px, mid + h + 2.0f, 3.0f);
            }
        }

        // Real-time playhead and editable IN / OUT marker rails.
        if (audioProcessor.isPreviewing())
        {
            const auto playX = mapToX (audioProcessor.getPlaybackPosition01());
            if (playX >= wave.getX() && playX <= wave.getRight())
            {
                g.setColour (cyan.withAlpha (0.20f));
                g.drawLine (playX, wave.getY() + 3.0f, playX, wave.getBottom() - 3.0f, 9.0f);
                g.setColour (juce::Colours::white.withAlpha (0.98f));
                g.drawLine (playX, wave.getY() + 3.0f, playX, wave.getBottom() - 3.0f, 2.0f);
            }
        }
        auto drawMarker = [&] (float x, const juce::String& text, juce::Colour colour)
        {
            if (x < wave.getX() || x > wave.getRight())
                return;
            g.setColour (colour.withAlpha (0.16f));
            g.drawLine (x, wave.getY(), x, wave.getBottom(), 7.0f);
            g.setColour (colour);
            g.drawLine (x, wave.getY() - 1.0f, x, wave.getBottom(), 2.4f);
            g.fillRoundedRectangle (x - (text == "OUT" ? 29.0f : 26.0f),
                                    wave.getY() - 37.0f, text == "OUT" ? 58.0f : 52.0f, 29.0f, 6.0f);
            g.setColour (ink);
            g.setFont (juce::FontOptions (17.0f, juce::Font::bold));
            g.drawText (text, juce::roundToInt (x - 29.0f), juce::roundToInt (wave.getY() - 36.0f),
                        58, 27, juce::Justification::centred);
            g.setColour (colour);
            g.fillEllipse (x - 6.0f, wave.getBottom() - 6.0f, 12.0f, 12.0f);
        };
        drawMarker (mapToX (start), "IN", cyan);
        drawMarker (mapToX (end), "OUT", violet);

        g.setColour (pale.withAlpha (0.78f));
        g.setFont (juce::FontOptions (16.0f));
        g.drawText (juce::String (duration * waveformViewStart, 2), 153, 235, 120, 25,
                    juce::Justification::centredLeft);
        g.drawText (juce::String (duration * (waveformViewStart + visibleRange * 0.5), 2),
                    700, 235, 140, 25, juce::Justification::centred);
        g.drawText (juce::String (duration * viewEnd, 2), 1260, 235, 120, 25,
                    juce::Justification::centredRight);
    }
    else
    {
        g.setColour (pale.withAlpha (0.55f));
        g.setFont (juce::FontOptions (21.0f));
        g.drawText ("LOAD AUDIO OR DOWNLOAD FROM A URL", wave.toNearestInt(),
                    juce::Justification::centred);
    }

    // Stereo peak meters: -60 dBFS floor, with violet upper segments.
    for (int channel = 0; channel < 2; ++channel)
    {
        const auto x = channel == 0 ? 48.0f : 1452.0f;
        const auto peak = juce::jmax (channel == 0 ? meterLeft : meterRight, 0.000001f);
        const auto peakDb = 20.0f * std::log10 (peak);
        const auto meterPosition = juce::jlimit (0.0f, 1.0f, (peakDb + 60.0f) / 60.0f);
        const auto lit = juce::jlimit (0, 12, static_cast<int> (std::ceil (meterPosition * 12.0f)));
        for (int n = 0; n < 12; ++n)
        {
            const auto y = 451.0f - n * 18.0f;
            const auto active = n < lit;
            const auto colour = n >= 9 ? violet : cyan;
            g.setColour (colour.withAlpha (active ? 0.94f : 0.12f));
            g.fillRoundedRectangle (x, y, 22.0f, 12.0f, 3.0f);
            if (active)
            {
                g.setColour (colour.withAlpha (0.12f));
                g.drawRoundedRectangle (x - 2.0f, y - 2.0f, 26.0f, 16.0f, 4.0f, 2.0f);
            }
        }
        g.setColour (pale);
        g.setFont (juce::FontOptions (18.0f, juce::Font::bold));
        g.drawText (channel == 0 ? "L" : "R", static_cast<int> (x - 3), 476, 30, 25,
                    juce::Justification::centred);
    }

    // Lower information, activity and export bays.
    g.setColour (pale.withAlpha (0.84f));
    g.setFont (juce::FontOptions (15.0f, juce::Font::bold));
    g.drawText (settingsVisible ? "EXPORT OPTIONS" : "SOURCE", 174, 699, 220, 22,
                juce::Justification::centredLeft);
    if (! settingsVisible)
    {
        g.setFont (juce::FontOptions (11.0f).withName ("Arial"));
        g.setColour (pale.withAlpha (0.62f));
        g.drawText ("TRIM IN / OUT", 174, 688, 220, 18, juce::Justification::centredLeft);
    }
    g.setColour (pale.withAlpha (0.92f));
    g.setFont (juce::FontOptions (17.0f));
    const auto statusText = downloadInProgress ? "Downloading and converting..."
        : (downloadFailed ? "Download failed — check source URL"
        : (audioProcessor.hasSourceAudio() ? "Ready to preview..." : "Waiting for audio..."));
    g.drawText (statusText, 466, 706, 540, 28, juce::Justification::centredLeft);

    g.setColour (juce::Colour (0xff111d31));
    g.fillRoundedRectangle (466, 744, 560, 22, 11);
    const auto progress = downloadInProgress ? downloadProgress.load()
        : (audioProcessor.hasSourceAudio() ? 1.0f : 0.0f);
    if (progress > 0.0f)
    {
        g.setGradientFill (juce::ColourGradient (cyan.withAlpha (0.85f), 466.0f, 0.0f,
            blue.withAlpha (0.95f), 466.0f + 560.0f * progress, 0.0f, false));
        g.fillRoundedRectangle (466, 744, 560.0f * progress, 22, 11);
        g.setColour (cyan.withAlpha (0.22f + pulse * 0.16f));
        g.drawRoundedRectangle (464, 742, 564.0f * progress, 26, 13, 3.0f);
    }
    g.setColour (cyan.withAlpha (0.75f));
    g.drawRoundedRectangle (466, 744, 560, 22, 11, 1.4f);

    // Fine vents, corner fasteners and small engraved panel markings.
    for (int i = 0; i < 8; ++i)
    {
        const auto x = 1335.0f + i * 13.0f;
        g.setColour (juce::Colour (0xff9ab0ca).withAlpha (0.24f));
        g.drawLine (x, 692.0f, x + 17.0f, 676.0f, 2.0f);
        g.drawLine (x, 812.0f, x + 17.0f, 796.0f, 2.0f);
    }
    screw (45, 39); screw (1490, 39); screw (45, 825); screw (1490, 825);
    screw (414, 194); screw (1120, 194); screw (414, 671); screw (1120, 671);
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

    // Controls are aligned to the approved 1536 x 864 hardware artwork.
    place (loadButton, 82, 695, 76, 64);
    place (fileLabel, 174, 716, 230, 22);
    place (startLabel, 177, 738, 76, 16);
    place (endLabel, 282, 738, 76, 16);
    place (startSlider, 181, 752, 68, 62);
    place (endSlider, 286, 752, 68, 62);

    // URL entry is intentionally collected in a focused download dialog so the
    // main panel stays visually faithful to the approved reference.
    place (urlInput, 0, 0, 1, 1);
    place (downloadFormatBox, 0, 0, 1, 1);
    urlInput.setVisible (false);
    downloadFormatBox.setVisible (false);
    place (fetchUrlButton, 425, 126, 145, 38);

    place (zoomBox, 66, 541, 207, 77);
    place (setInButton, 290, 540, 166, 82);
    place (setOutButton, 468, 540, 168, 82);
    place (previewButton, 654, 508, 186, 152);
    place (stopButton, 846, 510, 150, 150);
    place (exportButton, 1037, 520, 410, 140);
    place (saveWavButton, 1094, 688, 348, 112);
    place (settingsButton, 1374, 85, 52, 62);
    place (infoButton, 1433, 85, 50, 62);

    place (snapButton, 78, 778, 105, 28);
    place (monoButton, 185, 778, 78, 28);
    place (bitDepthBox, 270, 776, 136, 31);
    place (selectionInfo, 440, 780, 600, 24);

    selectionInfo.setVisible (false);
    startLabel.setVisible (true);
    endLabel.setVisible (true);
    startSlider.setVisible (true);
    endSlider.setVisible (true);
    snapButton.setVisible (settingsVisible);
    monoButton.setVisible (settingsVisible);
    bitDepthBox.setVisible (settingsVisible);
}

void SampleGrabberAudioProcessorEditor::refreshWaveformCache()
{
    const auto points = 1236 * juce::jmax (1, static_cast<int> (waveformZoom));
    cachedWaveformPeaks = audioProcessor.getWaveformPeaks (points);
}

void SampleGrabberAudioProcessorEditor::updateSelectionReadout()
{
    startLabel.setText ("IN  " + juce::String (startSlider.getValue(), 3), juce::dontSendNotification);
    endLabel.setText ("OUT  " + juce::String (endSlider.getValue(), 3), juce::dontSendNotification);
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
    const auto visibleRange = 1.0 / waveformZoom;
    auto position = juce::jlimit (waveformViewStart, waveformViewStart + visibleRange,
        waveformViewStart + static_cast<double> (x - wave.getX())
            / static_cast<double> (wave.getWidth()) * visibleRange);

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

    const auto visibleRange = 1.0 / waveformZoom;
    const auto startX = wave.getX() + juce::roundToInt (
        (startSlider.getValue() - waveformViewStart) / visibleRange * wave.getWidth());
    const auto endX = wave.getX() + juce::roundToInt (
        (endSlider.getValue() - waveformViewStart) / visibleRange * wave.getWidth());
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
    stopAndJoinDownloadThread();
    for (auto* component : { static_cast<juce::Component*> (&loadButton),
                             static_cast<juce::Component*> (&fetchUrlButton),
                             static_cast<juce::Component*> (&setInButton),
                             static_cast<juce::Component*> (&setOutButton),
                             static_cast<juce::Component*> (&previewButton),
                             static_cast<juce::Component*> (&stopButton),
                             static_cast<juce::Component*> (&exportButton),
                             static_cast<juce::Component*> (&settingsButton),
                             static_cast<juce::Component*> (&infoButton),
                             static_cast<juce::Component*> (&saveWavButton),
                             static_cast<juce::Component*> (&downloadFormatBox),
                             static_cast<juce::Component*> (&zoomBox),
                             static_cast<juce::Component*> (&bitDepthBox),
                             static_cast<juce::Component*> (&snapButton),
                             static_cast<juce::Component*> (&monoButton),
                             static_cast<juce::Component*> (&startSlider),
                             static_cast<juce::Component*> (&endSlider) })
        component->setLookAndFeel (nullptr);
}

void SampleGrabberAudioProcessorEditor::stopAndJoinDownloadThread()
{
    downloadCancelRequested.store (true);
    {
        std::lock_guard<std::mutex> lock (downloadMutex);
        if (activeDownloadProcess != nullptr)
            activeDownloadProcess->kill();
    }
    if (downloadThread.joinable())
        downloadThread.join();
}

void SampleGrabberAudioProcessorEditor::timerCallback()
{
    if (downloadCompletedPending.exchange (false))
    {
        if (downloadThread.joinable())
            downloadThread.join();
        finishMediaDownload();
    }
    else if (downloadInProgress.load())
    {
        juce::String line;
        {
            std::lock_guard<std::mutex> lock (downloadMutex);
            line = downloadStatusLine;
        }
        if (line.isNotEmpty())
            fileLabel.setText (line, juce::dontSendNotification);
    }
    else
    {
        const auto path = audioProcessor.getLoadedFilePath();
        const auto name = audioProcessor.getLoadedFileName();
        if (! downloadFailed.load())
        {
            if (name.isNotEmpty() && ! juce::File (path).existsAsFile())
                fileLabel.setText ("MISSING: " + name + "  —  LOAD AUDIO TO RELINK", juce::dontSendNotification);
            else
                fileLabel.setText (name.isNotEmpty() ? name : "No audio loaded", juce::dontSendNotification);
        }
    }
    meterLeft = juce::jmax (audioProcessor.getOutputPeak (0), meterLeft * 0.92f);
    meterRight = juce::jmax (audioProcessor.getOutputPeak (1), meterRight * 0.92f);
    animationPhase = std::fmod (animationPhase + 0.0525f, juce::MathConstants<float>::twoPi);
    const auto downloading = downloadInProgress.load();
    previewButton.setButtonText (audioProcessor.isPreviewing() ? "PLAYING" : "PLAY");
    previewButton.setEnabled (audioProcessor.hasSourceAudio() && ! downloading);
    stopButton.setButtonText (downloading ? "CANCEL DOWNLOAD" : "STOP");
    stopButton.setEnabled (downloading || audioProcessor.isPreviewing());
    fetchUrlButton.setEnabled (! downloading);
    exportButton.setEnabled (audioProcessor.hasSourceAudio() && ! downloading);
    saveWavButton.setEnabled (audioProcessor.hasSourceAudio() && ! downloading);
    setInButton.setEnabled (audioProcessor.hasSourceAudio() && ! downloading);
    setOutButton.setEnabled (audioProcessor.hasSourceAudio() && ! downloading);
    exportButton.setColour (juce::TextButton::buttonColourId, audioProcessor.hasSourceAudio()
        ? juce::Colour (0xff42116d) : juce::Colour (0xff17243a));
    repaint();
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
            safeThis->waveformZoom = 1.0;
            safeThis->waveformViewStart = 0.0;
            safeThis->zoomBox.setSelectedId (1, juce::dontSendNotification);
            safeThis->refreshWaveformCache();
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

    stopAndJoinDownloadThread();

    const auto unique = juce::String (juce::Time::getMillisecondCounter()) + "_"
                      + juce::String (juce::Random::getSystemRandom().nextInt());
    const auto format = downloadFormatBox.getSelectedId() == 2 ? "mp3" : "wav";
    const auto outputBase = downloads.getChildFile ("CRAY_SG_" + unique);
    downloadOutputFile = downloads.getChildFile ("CRAY_SG_" + unique + "." + format);
    {
        std::lock_guard<std::mutex> lock (downloadMutex);
        downloadOutput.clear();
        downloadStatusLine.clear();
        downloadExitCode = -1;
    }
    downloadProgress.store (0.0f);
    downloadCancelRequested.store (false);
    downloadCompletedPending.store (false);

    juce::StringArray args {
        downloader.getFullPathName(),
        "--no-playlist", "--no-warnings", "--newline", "--progress", "--js-runtimes", "deno",
        "--extract-audio", "--audio-format", format, "--audio-quality", "0",
        "--ffmpeg-location", ffmpeg.getParentDirectory().getFullPathName(),
        "--no-part", "--force-overwrites", "--no-mtime",
        "--output", outputBase.getFullPathName() + ".%(ext)s",
        "--", address
    };

    auto process = std::make_unique<juce::ChildProcess>();
    if (! process->start (args, juce::ChildProcess::wantStdOut | juce::ChildProcess::wantStdErr))
    {
        downloadFailed.store (true);
        fileLabel.setText ("Could not start yt-dlp", juce::dontSendNotification);
        return false;
    }

    {
        std::lock_guard<std::mutex> lock (downloadMutex);
        activeDownloadProcess = std::move (process);
    }

    downloadInProgress.store (true);
    downloadFailed.store (false);
    audioProcessor.stopPreview();
    fileLabel.setText ("Starting download / conversion...", juce::dontSendNotification);
    repaint();

    downloadThread = std::thread ([this]
    {
        char buffer[1024];
        for (;;)
        {
            int bytesRead = 0;
            {
                std::lock_guard<std::mutex> lock (downloadMutex);
                if (activeDownloadProcess == nullptr)
                    break;
                bytesRead = activeDownloadProcess->readProcessOutput (buffer, static_cast<int> (sizeof (buffer) - 1));
            }
            if (bytesRead <= 0)
                break;

            buffer[bytesRead] = '\0';
            const auto chunk = juce::String::fromUTF8 (buffer, bytesRead);
            {
                std::lock_guard<std::mutex> lock (downloadMutex);
                downloadOutput += chunk;
                const auto percentPosition = chunk.lastIndexOfChar ('%');
                if (percentPosition > 0)
                {
                    const auto lineStart = chunk.substring (0, percentPosition).lastIndexOfChar ('\n');
                    auto percentText = chunk.substring (lineStart + 1, percentPosition).trim();
                    const auto lastSpace = percentText.lastIndexOfChar (' ');
                    if (lastSpace >= 0)
                        percentText = percentText.substring (lastSpace + 1);
                    const auto percent = percentText.getFloatValue();
                    if (percent >= 0.0f && percent <= 100.0f)
                        downloadProgress.store (percent / 100.0f);
                }
                const auto lines = juce::StringArray::fromLines (chunk.trim());
                if (! lines.isEmpty())
                    downloadStatusLine = lines[lines.size() - 1].trim().substring (0, 150);
            }
        }

        int exitCode = -1;
        {
            std::lock_guard<std::mutex> lock (downloadMutex);
            if (activeDownloadProcess != nullptr)
            {
                activeDownloadProcess->waitForProcessToFinish (2000);
                exitCode = activeDownloadProcess->getExitCode();
                activeDownloadProcess.reset();
            }
            downloadExitCode = exitCode;
        }
        downloadInProgress.store (false);
        downloadCompletedPending.store (true);
    });
    return true;
#else
    juce::ignoreUnused (address);
    downloadFailed.store (true);
    fileLabel.setText ("URL download is currently supported on Windows only", juce::dontSendNotification);
    return false;
#endif
}

void SampleGrabberAudioProcessorEditor::finishMediaDownload()
{
    int exitCode = -1;
    juce::String outputSnapshot;
    {
        std::lock_guard<std::mutex> lock (downloadMutex);
        exitCode = downloadExitCode;
        outputSnapshot = downloadOutput;
    }
    downloadInProgress.store (false);
    repaint();
    if (downloadCancelRequested.load())
    {
        downloadOutputFile.deleteFile();
        downloadProgress.store (0.0f);
        downloadFailed.store (false);
        fileLabel.setText ("Download cancelled", juce::dontSendNotification);
        return;
    }
    if (exitCode == 0 && downloadOutputFile.existsAsFile() && downloadOutputFile.getSize() > 44
        && audioProcessor.loadAudioFile (downloadOutputFile))
    {
        startSlider.setValue (0.0, juce::dontSendNotification);
        endSlider.setValue (1.0, juce::dontSendNotification);
        audioProcessor.setSelection (0.0, 1.0);
        waveformZoom = 1.0;
        waveformViewStart = 0.0;
        zoomBox.setSelectedId (1, juce::dontSendNotification);
        refreshWaveformCache();
        updateSelectionReadout();
        downloadFailed.store (false);
        downloadProgress.store (1.0f);
        fileLabel.setText (audioProcessor.getLoadedFileName(), juce::dontSendNotification);
        repaint();
        return;
    }
    downloadFailed.store (true);
    downloadOutputFile.deleteFile();
    juce::String reason = "The source could not be downloaded or converted. Check the URL and network connection.";
    if (outputSnapshot.containsIgnoreCase ("ffmpeg") && outputSnapshot.containsIgnoreCase ("not found"))
        reason = "FFmpeg was not found. Reinstall the complete plugin package and retry.";
    else if (outputSnapshot.containsIgnoreCase ("unsupported URL"))
        reason = "This URL is not supported by yt-dlp.";
    else if (outputSnapshot.containsIgnoreCase ("DRM") || outputSnapshot.containsIgnoreCase ("login required"))
        reason = "The provider requires access that this plugin does not bypass. Use a source you are authorised to download.";
    fileLabel.setText ("DOWNLOAD FAILED", juce::dontSendNotification);
    juce::AlertWindow::showMessageBoxAsync (juce::AlertWindow::WarningIcon, "Sample Grabber",
        reason + "\n\nProtected streams, DRM, login walls and provider restrictions are not bypassed.");
}

void SampleGrabberAudioProcessorEditor::showDownloadDialog()
{
    auto* window = new juce::AlertWindow ("DOWNLOAD SOURCE",
        "Paste a video or audio page URL. The source must be accessible and authorised for download.",
        juce::AlertWindow::NoIcon);
    window->addTextEditor ("url", {}, "SOURCE URL");
    window->getTextEditor ("url")->setTextToShowWhenEmpty ("https://...", juce::Colour (0xff71869d));
    window->addComboBox ("format", juce::StringArray { "WAV", "MP3" }, "OUTPUT FORMAT");
    window->getComboBoxComponent ("format")->setSelectedId (downloadFormatBox.getSelectedId());
    window->addButton ("DOWNLOAD", 1, juce::KeyPress (juce::KeyPress::returnKey));
    window->addButton ("CANCEL", 0, juce::KeyPress (juce::KeyPress::escapeKey));

    juce::Component::SafePointer<SampleGrabberAudioProcessorEditor> safeThis (this);
    window->enterModalState (true,
        juce::ModalCallbackFunction::create ([safeThis, window] (int result)
        {
            if (safeThis != nullptr && result == 1)
            {
                const auto address = window->getTextEditorContents ("url").trim();
                const auto selectedFormat = window->getComboBoxComponent ("format")->getSelectedId();
                safeThis->urlInput.setText (address, juce::dontSendNotification);
                safeThis->downloadFormatBox.setSelectedId (selectedFormat, juce::dontSendNotification);
                safeThis->fetchDirectAudioUrl();
            }
            delete window;
        }), false);
}

void SampleGrabberAudioProcessorEditor::exportSelectionAsWav()
{
    if (! audioProcessor.hasSourceAudio() || downloadInProgress)
        return;

    auto suggestedName = juce::File (audioProcessor.getLoadedFilePath()).getFileNameWithoutExtension();
    if (suggestedName.isEmpty())
        suggestedName = "CRAY_LDR_SAMPLE";
    const auto initialFile = juce::File::getSpecialLocation (juce::File::userMusicDirectory)
        .getChildFile (suggestedName + "_selection.wav");

    exportChooser = std::make_unique<juce::FileChooser> (
        "Export selected region as WAV", initialFile, "*.wav");
    juce::Component::SafePointer<SampleGrabberAudioProcessorEditor> safeThis (this);
    exportChooser->launchAsync (juce::FileBrowserComponent::saveMode
                                | juce::FileBrowserComponent::canSelectFiles,
        [safeThis] (const juce::FileChooser& chooser)
        {
            if (safeThis == nullptr)
                return;
            auto destination = chooser.getResult();
            if (destination == juce::File())
                return;
            if (! destination.hasFileExtension ("wav"))
                destination = destination.withFileExtension (".wav");

            if (! safeThis->audioProcessor.exportSelection (destination,
                    safeThis->startSlider.getValue(), safeThis->endSlider.getValue(),
                    safeThis->bitDepthBox.getSelectedId(), safeThis->monoButton.getToggleState()))
            {
                juce::AlertWindow::showMessageBoxAsync (juce::AlertWindow::WarningIcon,
                    "CRAY LDR Sample Grabber", "The selected region could not be exported.");
                return;
            }

            safeThis->lastExportedFile = destination;
            safeThis->fileLabel.setText (destination.getFileName(), juce::dontSendNotification);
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
