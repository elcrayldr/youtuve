#include "PluginEditor.h"
#include <BinaryData.h>
#include <cmath>
#include <vector>
#if JUCE_WINDOWS
 #include <Windows.h>
 #include <wincodec.h>
#endif

namespace
{
// Calibrated against the approved 1920x1080 Blender front render.
// One transform is shared by the glass UI, child components and waveform hit area.
constexpr float kScreenScaleX = 1.1970f;
constexpr float kScreenScaleY = 1.2415f;
constexpr float kScreenOffsetX = -21.224f;
constexpr float kScreenOffsetY = -29.375f;

constexpr float kKnobTopY = 372.0f;
constexpr float kKnobBottomY = 520.0f;
constexpr float kKnobLeftX = 320.0f;
constexpr float kKnobRightX = 1218.0f;
constexpr float kKnobHitRadius = 64.0f;

// Crop the 16:9 render to the physical rack silhouette. The VST editor is
// intentionally wide so FL Studio's opaque host background is outside the window.
constexpr float kCanvasCropX = 100.0f;
constexpr float kCanvasCropY = 210.0f;
constexpr float kCanvasWidth = 1336.0f;
constexpr float kCanvasHeight = 430.0f;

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
    static const char* encoded = "/9j/4AAQSkZJRgABAQAAAQABAAD/2wBDAA8LDA0MCg8NDA0REA8SFyYZFxUVFy8iJBwmODE7OjcxNjU9RVhLPUFUQjU2TWlOVFteY2RjPEpsdGxgc1hhY1//2wBDARARERcUFy0ZGS1fPzY/X19fX19fX19fX19fX19fX19fX19fX19fX19fX19fX19fX19fX19fX19fX19fX1//wgARCABkANwDASIAAhEBAxEB/8QAGgAAAgMBAQAAAAAAAAAAAAAAAAUBAgMEBv/EABgBAQEBAQEAAAAAAAAAAAAAAAABAgME/9oADAMBAAIQAxAAAAHhrwRrPbXjDsywJSwERMAABIRpVxrkmjWmelSYUiQAIAAmCgkIJgCZIL2MSYAAlwn7tccG+eW/PnpvmLue1eXtAlYLhQsFbFSQAksR1drLUXKvSedM6dGWbSLaGWlIRxTLg3waZct15g6Md8Laua4pYqbNuV6gMKTXNmYsSz5XmpC7iqOr+ffpzdGPEt+qYSyxpdeZNpnDTFr56nV+TnGvJ1SmF+hUvQnIlCSJvXpscL2fm7IndlLi241dmm3XC3PPNzLSywx6eZpG6V9lWlOtMmjVJ1r18qhkcEPlhzVmsXYqtx3z7cup2oqVzWym1DVipC9qSOUfZx1LtGR24YhtiB3ctagBF9ecrTMAsBNQCAAAAAsBEAACgEgAAAAKAAAn/8QAJhAAAgEEAQQBBQEAAAAAAAAAAQIDAAQREhMQICEwFCIjMTNAMv/aAAgBAQABBQL471wtXG1cZrjNMcdMegIzezHfk1k+i0J0b/X9EWskDRsp/SlymHhhIMpVpPRk9+KZde62bEvJh3+ptwqGRuD3xxO9R25Un89qHDOInfSKtIanZdOopLdjGLU0bU0QEo90VvX4pm1VQWOpNEY6MjKMHFC3OlIu7SxmNq4ZMaFaThjqWTjT5UhK51mfaTttY6dxGsLGaaReYoiRj5a5nxw2iZa8/VIoNrbx7vdyYWrRaujmWFYlqebiqGXlWGMC6u8sYbcR1PPqO2FN3JCrLIZGSRkobEyZEMMIiE83JR+xBd/ptztBGohhkYu1RjjhY7NZL5uG3nReGGFSFYhKkui3fCuqXUmTQBJt4htVxyl7eBleVYzUz8cdq52un8VAm8t02sdQjjt4IdKlm3kduNEmR6ltw1FSpxWOsK7Ss2qVHC0lEJEtv9S8zCYGOdCeGIkmpzm2tFwkrbSVZipIeVykKVkIs85kq2GZbtvFR3OKPHKHj0onoKttd5U3jjtlWpJFjEjlyZBHDUfh+RJgwwdiyt9qHos6cb3LtUbal5Gc1bvpTsXPQHFcmaI6xuUZJlepLmiSTTHJ658KcGdst358egUTn0j8/wAH/8QAIREAAQMEAQUAAAAAAAAAAAAAAQACEQMSICEQEyIwUFH/2gAIAQMBAT8BhRlVfY2UD5Kw7ZCcS/Tlc+21AQM5Q5K6R+oU97Pvv//EAB0RAAICAgMBAAAAAAAAAAAAAAARASACMBAhQUD/2gAIAQIBAT8BYx1xh7cSIQoehE0Y+eieYHfy00Z5ZaJ+b//EADMQAAEDAgQEBAUCBwAAAAAAAAEAAhEhMRASQVEgIoGRAzBhcTIzQEKxEyNDUFKSocHw/9oACAEBAAY/Ars/uV2919vdaK7e6yi+p8qgt5t+K6v5Boj9SWADMoITG91Is5Z32RLbeTfyI14h6os8SsGhUoF1SE5x+6g+goKbol0GLKvECs36sL5y+cmNa6Y4a0PqquVHLc8cv7YFx0wsVXCSKKYwzOMUnANC9NMBy3X7jXAIZYr3RddUAQzX1To4s5HssxWd1m6LIHUb8S5QoDXFOzLOdEPdGBpKrYLINb4Of0UbID+J3QpMo0TtmpvhtqbqTVyysvxRotgFOmi5Vlk1WRgrZZnGv4WRlvyvX/a6qD7KvuVmOFdBJRO6c7ojHsq9US74nGUXFQ2g4xN1kGl8ICzE1GGV1tIQc9A+IbeqzXThvVZMB3Uf1YT1Wd/xfhANsi46KnZSyhUOEcIRdthsN0YRcdUXjVR/wXM6SqodEXbpxwc7opc6myygcxVTACgUavZNb1wh9fVaFUrjdGNkWhS7mVeykrKNsAZhZX0ULKo1jGbei5eUIu1XNg7/ACpONFD6hSDIxzBbe6jw+6k8UKUBsPII3/kn/8QAJxABAAICAQQBBQADAQAAAAAAAQARITFBEFFhcSAwgZGhsUDh8MH/2gAIAQEAAT8hpkRjS5h5fygkGfk4H8lQwVsn5+ZCs8qlfRrplqVFeZmW95nv08ieZFXb8a6UPg4e8uolK6lf45AQgMqSxoePMsA3uPYxK0ADTDBpfRCKEfIOjc+0fgSrcYQrOnoI1/wgaOCRD+VR2j8AlSpUSvjUCftY1MJA15ZdTteYnx8ENxlRbgh30e4mDZ1VBbRFTlOPCcLPROFvsqNoCPKambb8CBMYbc2AujiHrAuI6y5WcZvtEVBPcpWgtYaWJoUiQSp56d9lFxuUSoO3RkLvhLw901GF9teVMS4cXGuLegLnBcdJahi+0V+BAe25Rzp7d4lXBjgQMMzU/kWpVWW7uWC2QtuBjwy/0a+4/wAWVJBSpM/3bKFM5enTeekpjxr7xvGrfZAqzeUJzWsJwysfDKL2ZBNB9zgh7Lv7S/gQ7l0yxEtAl7YGnaA0qzcdJk99w5CRWLiPfxF0syhhnrGn0nj63FeFhBX0ACARHauZLxhGJnWEPvTPtCzqwgWF3QmKfNzFtty9ahCJSAjNTOeP2dAQKugm8S6NfmWRh2NdGAEFaPMxpGg0mBHYRjjH4IYRty9KjwZTztV9ulDyT8pk02zClxLi+XvDyj+ptee6WvquGX+LovL8EIQXW4DXC4qqu2NX91KYF1Sv/fqJVYWPASwuFruR2vucwqtHpeYhatlt72gKbc7G3jptfSEDAFAlbcw7t/1H7uKbD/rK9TBue+5TTGoNOzcqRo4ZYbU/cVlwHIJtKpyIjCliFtu3EsNL4jhxwGiEa1/9/wDPRWyA5SGKnx79yzhJeWyoxTpj0NwJZhisxH2G5oyhj3CStaOgWVmr9D/c5a1XVXaqXNH9iVnUBPJ3O8Kaum+BBMF+UdIq8vTJaAA+CkJwalHS01La2Q+/oDAa2+b02i4cHB9F0HtFVV2/4H//2gAMAwEAAgADAAAAEAgcgUddNWhXSxyepNRPfLv9tucdZZjoFAknv4RgHBBSlEE/q6OUOM/tMpW2Q0phN5E7PHWSvIhzdfE8UfU8TYYXffQYQAw4wgg//8QAIREAAwABAwUBAQAAAAAAAAAAAAERIRAgMTBBUXHRYYH/2gAIAQMBAT8QrzomyjYVSi6jW3IskJGOfx+BMRPV+fwkJb2GuqVQSFE8Xr4QRsc9aNwVYm3q2JDUwRXByyzAkLLJk4oq1BKarOSkrL2Idx8CagsjWYScF0YqJTYhq9VdD//EAB4RAQEBAAICAwEAAAAAAAAAAAERABAhIDEwQXFR/9oACAECAQE/EPxvxn+PGiZPkXccXYyFZa3zME5GZ+6Zs6OAuY94ByPvPbDe9UO8kJpUctc9E1mSy5g1y3TjoTBrDTu4q71gVyK5hh6uEenMcDme8ty4ZyGavhfM+H//xAAoEAEAAgEDAgUFAQEAAAAAAAABABEhMUFRYXEQgZGh0SAwscHh8PH/2gAIAQEAAT8QdZ6KEZbsYRlugZyTtUF3JAKRMIs7P2wXD6S5CjQDVjd6CW8svvPXxqErxaGhGkqVKlEqUSiUSnWUdYPKqdWop1B6xRoXtO5nUesvk9YWNjTzD+5FdfVgxY1pb9AS0qVMat5FaRCpBQaZjCfYNadJS6DLuVvH6KlSvo1TVSoK29bl+4a4djCv2fk7/wC6QQHYVzvAi4IdumtbTbG4qvP6a8K8KsjgYFUmEjla0jKgS3wWQMS+ldoMfSvhwr/UMlyCW8L+ZlGmnZLOazGb2ek00wGg6e/0A8Fk8F1ke0qLbbnw1hbwVLptnAPmWxFgVnVOnEt4rTbW9/CSvoyvVfujQqAgPX1JSo9SUjXbT2uLKhCgCroBaw5tGDND2t9iVc9w7KxdcSIWGmkLoRKIq7sudE8BcsYXNg2V1+I3wFgvBewRJKQoSBoVrjVlK+3Nl0LwKYFuRQGqxYmKBaa4gABWUwmkGNWGYO3A/wC4hOoQ8vBuzVFaq7sHfrEmM1lgLQ6x3oEP22gWMi+59/xMOUgFS7YSWqrEvGYLiOTQB3lCxiLyaxcdr4hBFVCKtq92XwowDVcE1ggLUcFfMqIQDqXa2kAYVsoDrMySopBexDzLtbrsV5yhW31v4JktaYvszGkgNF6v5Ywlpdd2IXBmbDQ838RzFDQf0f1FyKmnVn4jBD7F28xgjBU61hQQKd19vBKR2632XT0zEj1OwbF8bwsej/D8xZYmrMdRyxSqqrqvjUENihwb9F2iR5NwBFV2FwvmLQWDd1BD0u4RtjEtSXV5jtAQmxuvGLggoZeh0+Yp14L5XjEIqAKVutX/AHEA15fXwwguuoeP+M1skvLx+CCRS0BwQ15gaQsAxnV+JnjQvOXhYB3HLAabwzev7LtSrFutj2JYJIeOCH22qwV4hb1ayviIyKarq+FRXgGIKABAquCVGYWzfYeXgwNqBasBtlDd/wAq6QWwRTU4maBNT/07wS0Vtt6ntKJbeAW71qwNQk6NmGbxRpov7HeXDDobXNZelX+Qf2LTfxDL+oI6zArdqGVaH4ilWUrcDfPMLM8Js0rHHEGPAYMW0hNV78L/AGJUVy/6VHgDswgTQjTB5kEzChuc1maYC9z/ANjN2ir1gADvhr25jZhC60Vo1nPDXtEKYBcHCDBvpHdvL0DQfKagGqubk+Y5AiI1bBEbEbVgO0YAvSABVEeh/blcOVOwwTMcQbCe7KSRhy8txABNQ1PX8oBSAArjTvFmsOjr39OkW+EPvoe7KCut7Bg/cMCKJojpD6ZxtO5vLAK0nI9HZ6TEkttnludSYC52SlZHVz6EG6etA52gTatLphuFKXpSh5byyuHE0vwROoBXC/p1juoqN8qv8peIdtsRTUpvRu2j0bHvhiPjhwpVnMvoyTgCgjB1TpzdL6sSmIAoIOjvBfFVpUehxGVe+y7vxLRsi7ltudesvwgoND+y4YCQ2TFGDzRBT2R6PAZfAt63j0WuaXkf04laZ2r0R4TbwIDBTCbOItY22K8zSWlhuePI+YjdrUtfCkpQC9AK8L8Lfj6tunaV+E2Ou3vHJbtcLYt/XVwUdwN19er4hBZHSBjoxGII/YoIGw06R2rRV6/Y2+x//9k=";
    juce::MemoryOutputStream decoded;
    if (! juce::Base64::convertFromBase64 (decoded, encoded))
        return {};
#if JUCE_WINDOWS
    return loadJpegWithWindowsImagingComponent (decoded.getData(), decoded.getDataSize());
#else
    return juce::ImageFileFormat::loadFrom (decoded.getData(), decoded.getDataSize());
#endif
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
    rackImage = juce::ImageCache::getFromMemory (BinaryData::CRAY_LDR_SAMPLE_GRABBER_FRONT_png, BinaryData::CRAY_LDR_SAMPLE_GRABBER_FRONT_pngSize);
    // Remove only the near-black pixels connected to the image perimeter.
    // This keys the external backdrop while preserving dark details inside the chassis.
    if (rackImage.isValid())
    {
        auto keyed = rackImage.convertedToFormat (juce::Image::ARGB);
        juce::Image::BitmapData pixels (keyed, juce::Image::BitmapData::readWrite);
        const auto imageWidth = pixels.width;
        const auto imageHeight = pixels.height;
        std::vector<juce::Point<int>> pending;
        std::vector<uint8_t> visited (static_cast<size_t> (imageWidth * imageHeight), 0);
        const auto isBackdrop = [&keyed] (int x, int y)
        {
            const auto c = keyed.getPixelAt (x, y);
            const auto hi = juce::jmax (c.getRed(), c.getGreen(), c.getBlue());
            const auto lo = juce::jmin (c.getRed(), c.getGreen(), c.getBlue());
            return hi <= 34 && hi - lo <= 14;
        };
        const auto enqueue = [&] (int x, int y)
        {
            if (x < 0 || y < 0 || x >= imageWidth || y >= imageHeight)
                return;
            const auto index = static_cast<size_t> (y * imageWidth + x);
            if (visited[index] == 0 && isBackdrop (x, y))
            {
                visited[index] = 1;
                pending.emplace_back (x, y);
            }
        };

        for (int x = 0; x < imageWidth; ++x)
        {
            enqueue (x, 0);
            enqueue (x, imageHeight - 1);
        }
        for (int y = 0; y < imageHeight; ++y)
        {
            enqueue (0, y);
            enqueue (imageWidth - 1, y);
        }

        for (size_t cursor = 0; cursor < pending.size(); ++cursor)
        {
            const auto point = pending[cursor];
            const auto c = keyed.getPixelAt (point.x, point.y);
            const auto brightness = juce::jmax (c.getRed(), c.getGreen(), c.getBlue());
            const auto alpha = static_cast<juce::uint8> (juce::jlimit (0, 255, brightness * 8));
            keyed.setPixelAt (point.x, point.y, c.withAlpha (alpha));
            enqueue (point.x - 1, point.y);
            enqueue (point.x + 1, point.y);
            enqueue (point.x, point.y - 1);
            enqueue (point.x, point.y + 1);
        }
        rackImage = keyed;
    }
    setOpaque (false);
    setColour (juce::ResizableWindow::backgroundColourId, juce::Colours::transparentBlack);
    editorLookAndFeel = std::make_unique<CyberpunkLookAndFeel>();
    auto& cyberpunkLookAndFeel = *editorLookAndFeel;
    setSize (1152, 370);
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

    // Apply the 3D-screen layout after every child component has been created.
    snapButton.setVisible (true);
    monoButton.setVisible (false);
    bitDepthBox.setVisible (false);
    urlInput.setVisible (true);
    downloadFormatBox.setVisible (false);
    resized();
    refreshWaveformCache();
    updateSelectionReadout();
    startTimerHz (60);
}

juce::Rectangle<int> SampleGrabberAudioProcessorEditor::getWaveformBounds() const
{
    const auto sx = static_cast<float> (getWidth()) / kCanvasWidth;
    const auto sy = static_cast<float> (getHeight()) / kCanvasHeight;
    const auto x = kScreenOffsetX + 410.0f * kScreenScaleX - kCanvasCropX;
    const auto y = kScreenOffsetY + 343.0f * kScreenScaleY - kCanvasCropY;
    return { juce::roundToInt (x * sx), juce::roundToInt (y * sy),
             juce::roundToInt (505.0f * kScreenScaleX * sx),
             juce::roundToInt (68.0f * kScreenScaleY * sy) };
}

void SampleGrabberAudioProcessorEditor::paint (juce::Graphics& g)
{
    const auto w = static_cast<float> (getWidth());
    const auto h = static_cast<float> (getHeight());
    const auto cyan = juce::Colour::fromRGB (62, 226, 218);
    const auto violet = juce::Colour::fromRGB (126, 104, 255);
    const auto white = juce::Colour::fromRGB (235, 243, 250);
    const auto muted = juce::Colour::fromRGB (151, 169, 186);

    // Crop the source render to the rack itself. This avoids relying on alpha
    // transparency support in FL Studio's VST host window.
    const auto sx = w / kCanvasWidth;
    const auto sy = h / kCanvasHeight;
    {
        juce::Graphics::ScopedSaveState chassisState (g);
        if (rackImage.isValid())
            g.drawImage (rackImage, 0, 0, getWidth(), getHeight(),
                         juce::roundToInt (kCanvasCropX * 1.25f),
                         juce::roundToInt (kCanvasCropY * 1.25f),
                         juce::roundToInt (kCanvasWidth * 1.25f),
                         juce::roundToInt (kCanvasHeight * 1.25f));
    }

    // Physical encoder graphics use the rack canvas directly. Save/restore this
    // transform before mapping the display so the glass calibration cannot move knobs.
    {
        juce::Graphics::ScopedSaveState knobOverlayState (g);
        g.addTransform (juce::AffineTransform (sx, 0.0f, -kCanvasCropX * sx,
                                                        0.0f, sy, -kCanvasCropY * sy));

    // Encoder overlays aligned to centres measured on the 1920x1080 front render,
    // normalized to the 1536x864 JUCE design canvas.
    g.setColour (cyan.withAlpha (0.88f));
    g.setFont (juce::FontOptions (8.5f, juce::Font::bold).withName ("Segoe UI"));
    g.drawText ("IN", 270, 285, 100, 14, juce::Justification::centred);
    g.drawText ("OUT", 270, 435, 100, 14, juce::Justification::centred);
    g.drawText ("BIT DEPTH", 1168, 278, 100, 13, juce::Justification::centred);
    g.setColour (white);
    g.setFont (juce::FontOptions (10.5f, juce::Font::bold).withName ("Segoe UI"));
    g.drawText (juce::String (bitDepthBox.getSelectedId()) + " BIT", 1168, 294, 100, 15,
                juce::Justification::centred);
    g.setColour (cyan.withAlpha (0.88f));
    g.setFont (juce::FontOptions (8.5f, juce::Font::bold).withName ("Segoe UI"));
    g.drawText ("CHANNEL", 1168, 426, 100, 13, juce::Justification::centred);
    g.setColour (white);
    g.setFont (juce::FontOptions (10.5f, juce::Font::bold).withName ("Segoe UI"));
    g.drawText (monoButton.getToggleState() ? "MONO" : "STEREO", 1168, 442, 100, 15,
                juce::Justification::centred);

    // Animated edge-light arcs and live pointers sit over the four physical encoder centres.
    const std::array<juce::Point<float>, 4> knobCentres {{
        { kKnobLeftX, kKnobTopY }, { kKnobLeftX, kKnobBottomY },
        { kKnobRightX, kKnobTopY }, { kKnobRightX, kKnobBottomY }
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
        arc.addCentredArc (centre.x, centre.y, 69.0f, 69.0f, 0.0f,
                           phase, phase + 1.05f, true);
        g.strokePath (arc, juce::PathStrokeType (2.2f, juce::PathStrokeType::curved,
                                                 juce::PathStrokeType::rounded));
        const auto angle = juce::degreesToRadians (-135.0f + 270.0f * knobValues[i]);
        g.setColour (white.withAlpha (0.95f));
        g.drawLine (centre.x, centre.y,
                    centre.x + std::cos (angle) * 27.0f,
                    centre.y + std::sin (angle) * 27.0f, 2.4f);
    }

    } // Restore the unmodified canvas transform after the physical encoders.

    // Map the original UI design grid onto the measured recessed glass opening.
    // Compose screen calibration and editor scaling into one matrix. This is
    // deliberately identical to the mapping used by resized() and getWaveformBounds().
    {
        juce::Graphics::ScopedSaveState displayOverlayState (g);
        g.addTransform (juce::AffineTransform (
            kScreenScaleX * sx, 0.0f, (kScreenOffsetX - kCanvasCropX) * sx,
            0.0f, kScreenScaleY * sy, (kScreenOffsetY - kCanvasCropY) * sy));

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

    const auto pulse = 0.45f + 0.35f * std::sin (animationPhase);
    g.setColour (cyan.withAlpha (pulse));
    g.fillEllipse (908.0f, 263.0f, 6.0f, 6.0f);

    g.setColour (muted);
    g.setFont (juce::FontOptions (8.5f).withName ("Segoe UI"));
    g.drawText (downloadInProgress.load()
                    ? "DOWNLOADING  " + juce::String (downloadProgress.load() * 100.0f, 0) + "%"
                    : (audioProcessor.hasSourceAudio() ? "AUDIO LOADED" : "READY"),
                410, 329, 500, 12, juce::Justification::left);
    if (downloadInProgress.load())
    {
        g.setColour (juce::Colour::fromRGB (20, 32, 46));
        g.fillRoundedRectangle (410.0f, 334.0f, 505.0f, 3.0f, 1.5f);
        g.setColour (cyan.withAlpha (0.9f));
        g.fillRoundedRectangle (410.0f, 334.0f, 505.0f * juce::jlimit (0.0f, 1.0f, downloadProgress.load()), 3.0f, 1.5f);
    }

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
        const auto& peaks = cachedWaveformPeaks;
        const auto mid = wave.getCentreY();
        for (int x = 0; x < juce::roundToInt (wave.getWidth()) && peaks.size() > 0; ++x)
        {
            const auto peakIndex = juce::jlimit (0, peaks.size() - 1,
                juce::roundToInt (static_cast<float> (x) / wave.getWidth() * (peaks.size() - 1)));
            const auto peak = juce::jlimit (0.0f, 1.0f, peaks.getReference (peakIndex));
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
        g.drawText ("NO AUDIO LOADED", wave.toNearestInt(), juce::Justification::centred);
    }

    g.setColour (muted);
    g.setFont (juce::FontOptions (8.0f).withName ("Segoe UI"));


    // Final optical layer: restrained glass reflection, clipped to the display.
    // It sits above the waveform UI like a real protective screen cover.
    {
        juce::Graphics::ScopedSaveState glassState (g);
        juce::Path glassClip;
        glassClip.addRoundedRectangle (392.0f, 250.0f, 536.0f, 236.0f, 9.0f);
        g.reduceClipRegion (glassClip);
        g.setGradientFill (juce::ColourGradient (
            juce::Colours::white.withAlpha (0.045f), 418.0f, 251.0f,
            juce::Colours::white.withAlpha (0.0f), 740.0f, 392.0f, false));
        g.fillRect (392, 250, 536, 236);
        juce::Path sheen;
        sheen.startNewSubPath (407.0f, 252.0f);
        sheen.lineTo (475.0f, 252.0f);
        sheen.lineTo (675.0f, 486.0f);
        sheen.lineTo (632.0f, 486.0f);
        sheen.closeSubPath();
        g.setColour (juce::Colours::white.withAlpha (0.014f));
        g.fillPath (sheen);
        g.setColour (juce::Colours::white.withAlpha (0.11f));
        g.drawLine (403.0f, 252.0f, 916.0f, 252.0f, 0.8f);
    }
    } // Restore the component's native coordinate system.
}

void SampleGrabberAudioProcessorEditor::resized()
{
    const auto sx = static_cast<float> (getWidth()) / kCanvasWidth;
    const auto sy = static_cast<float> (getHeight()) / kCanvasHeight;
    const auto place = [sx, sy] (juce::Component& component, int x, int y, int width, int height)
    {
        const auto mappedX = kScreenOffsetX + static_cast<float> (x) * kScreenScaleX - kCanvasCropX;
        const auto mappedY = kScreenOffsetY + static_cast<float> (y) * kScreenScaleY - kCanvasCropY;
        component.setBounds (juce::roundToInt (mappedX * sx), juce::roundToInt (mappedY * sy),
                             juce::roundToInt (width * kScreenScaleX * sx),
                             juce::roundToInt (height * kScreenScaleY * sy));
    };

    // Main controls sit inside the approved 3D render's recessed glass display.
    loadButton.setButtonText ("OPEN AUDIO");
    fetchUrlButton.setButtonText ("DESCARGAR");
    previewButton.setButtonText (audioProcessor.isPreviewing() ? "PLAYING..." : "PREVIEW");
    stopButton.setButtonText ("STOP");
    exportButton.setButtonText ("DRAG TO DAW");
    saveWavButton.setButtonText ("EXPORT WAV");

    place (urlInput, 410, 281, 410, 27);
    place (fetchUrlButton, 826, 281, 94, 27);
    place (loadButton, 410, 311, 112, 23);
    place (fileLabel, 530, 311, 250, 23);
    place (saveWavButton, 786, 311, 134, 23);

    place (selectionInfo, 410, 422, 510, 15);
    place (snapButton, 410, 443, 105, 20);
    place (previewButton, 410, 462, 112, 22);
    place (stopButton, 528, 462, 72, 22);
    place (exportButton, 606, 462, 154, 22);

    urlInput.setVisible (true);
    snapButton.setVisible (true);
    saveWavButton.setVisible (true);

    startLabel.setVisible (false);
    endLabel.setVisible (false);
    startSlider.setVisible (false);
    endSlider.setVisible (false);
    monoButton.setVisible (false);
    bitDepthBox.setVisible (false);
    zoomBox.setVisible (false);
    downloadFormatBox.setVisible (false);
    setInButton.setVisible (false);
    setOutButton.setVisible (false);
    settingsButton.setVisible (false);
    infoButton.setVisible (false);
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
        + juce::String (endSeconds, 3) + " s    LENGTH  " + juce::String (duration, 3) + " s",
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
    const auto sx = static_cast<float> (getWidth()) / kCanvasWidth;
    const auto sy = static_cast<float> (getHeight()) / kCanvasHeight;
    const auto logicalX = static_cast<float> (event.x) / sx + kCanvasCropX;
    const auto logicalY = static_cast<float> (event.y) / sy + kCanvasCropY;
    const auto nearKnob = [logicalX, logicalY] (float x, float y)
    {
        const auto dx = logicalX - x;
        const auto dy = logicalY - y;
        return dx * dx + dy * dy <= kKnobHitRadius * kKnobHitRadius;
    };

    if (nearKnob (kKnobLeftX, kKnobTopY))
    {
        draggingStartKnob = true;
        lastKnobMouseY = event.y;
        return;
    }
    if (nearKnob (kKnobLeftX, kKnobBottomY))
    {
        draggingEndKnob = true;
        lastKnobMouseY = event.y;
        return;
    }
    if (nearKnob (kKnobRightX, kKnobTopY))
    {
        const auto next = bitDepthBox.getSelectedId() == 16 ? 24
                        : (bitDepthBox.getSelectedId() == 24 ? 32 : 16);
        bitDepthBox.setSelectedId (next);
        repaint();
        return;
    }
    if (nearKnob (kKnobRightX, kKnobBottomY))
    {
        monoButton.setToggleState (! monoButton.getToggleState(), juce::sendNotification);
        repaint();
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
