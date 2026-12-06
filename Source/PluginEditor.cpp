#include "PluginEditor.h"

SampleGrabberAudioProcessorEditor::SampleGrabberAudioProcessorEditor (SampleGrabberAudioProcessor& p)
    : AudioProcessorEditor (&p), audioProcessor (p)
{
    setSize (760, 440);

    for (auto* button : { &loadButton, &previewButton, &stopButton, &exportButton })
        addAndMakeVisible (*button);

    addAndMakeVisible (fileLabel);
    fileLabel.setText ("No audio loaded", juce::dontSendNotification);
    fileLabel.setColour (juce::Label::textColourId, juce::Colours::white);

    for (auto* slider : { &startSlider, &endSlider })
    {
        addAndMakeVisible (*slider);
        slider->setRange (0.0, 1.0, 0.0001);
        slider->setSliderStyle (juce::Slider::LinearHorizontal);
        slider->setTextBoxStyle (juce::Slider::TextBoxRight, false, 70, 24);
    }
    startSlider.setValue (0.0);
    endSlider.setValue (1.0);

    addAndMakeVisible (startLabel);
    addAndMakeVisible (endLabel);
    startLabel.setText ("START", juce::dontSendNotification);
    endLabel.setText ("END", juce::dontSendNotification);
    startLabel.setColour (juce::Label::textColourId, juce::Colours::silver);
    endLabel.setColour (juce::Label::textColourId, juce::Colours::silver);

    loadButton.onClick = [this] { chooseAudioFile(); };
    previewButton.onClick = [this] { audioProcessor.startPreview(); };
    stopButton.onClick = [this] { audioProcessor.stopPreview(); };
    exportButton.onClick = [this] { exportAndDrag(); };

    startTimerHz (15);
}

void SampleGrabberAudioProcessorEditor::paint (juce::Graphics& g)
{
    g.fillAll (juce::Colour::fromRGB (18, 20, 24));
    g.setColour (juce::Colour::fromRGB (30, 34, 41));
    g.fillRoundedRectangle (20.0f, 90.0f, static_cast<float> (getWidth() - 40), 190.0f, 10.0f);

    g.setColour (juce::Colours::white);
    g.setFont (juce::FontOptions (24.0f, juce::Font::bold));
    g.drawText ("CRAY LDR", 24, 18, 240, 32, juce::Justification::left);
    g.setColour (juce::Colour::fromRGB (0, 210, 180));
    g.setFont (juce::FontOptions (13.0f, juce::Font::bold));
    g.drawText ("SAMPLE GRABBER  /  V0.1", 26, 52, 300, 20, juce::Justification::left);

    const auto& source = audioProcessor.getSourceBuffer();
    if (source.getNumSamples() > 0)
    {
        auto area = juce::Rectangle<int> (34, 105, getWidth() - 68, 160);
        const auto* samples = source.getReadPointer (0);
        const auto step = juce::jmax (1, source.getNumSamples() / area.getWidth());
        const auto mid = area.getCentreY();

        g.setColour (juce::Colour::fromRGB (0, 210, 180));
        for (int x = 0; x < area.getWidth(); ++x)
        {
            const auto index = juce::jmin (source.getNumSamples() - 1, x * step);
            float peak = 0.0f;
            for (int j = 0; j < step && index + j < source.getNumSamples(); ++j)
                peak = juce::jmax (peak, std::abs (samples[index + j]));
            const auto height = juce::jmax (1.0f, peak * 65.0f);
            g.drawVerticalLine (area.getX() + x, static_cast<float> (mid) - height, static_cast<float> (mid) + height);
        }

        g.setColour (juce::Colour (0x5530d8c0));
        const auto x1 = area.getX() + static_cast<int> (startSlider.getValue() * area.getWidth());
        const auto x2 = area.getX() + static_cast<int> (endSlider.getValue() * area.getWidth());
        g.fillRect (juce::Rectangle<int> (x1, area.getY(), juce::jmax (0, x2 - x1), area.getHeight()));
    }
    else
    {
        g.setColour (juce::Colours::grey);
        g.setFont (juce::FontOptions (15.0f));
        g.drawText ("Load a local audio file to preview and select a region", 35, 155, getWidth() - 70, 30, juce::Justification::centred);
    }

    g.setColour (juce::Colours::grey);
    g.setFont (juce::FontOptions (11.0f));
    g.drawText ("LOCAL FILES  •  WAV EXPORT  •  DRAG TO DAW", 24, getHeight() - 24, getWidth() - 48, 16, juce::Justification::centred);
}

void SampleGrabberAudioProcessorEditor::resized()
{
    auto area = getLocalBounds().reduced (24);
    loadButton.setBounds (area.removeFromTop (38).withWidth (130));
    fileLabel.setBounds (145, 22, getWidth() - 170, 30);

    area.removeFromTop (260);
    startLabel.setBounds (area.removeFromTop (22).withWidth (55));
    startSlider.setBounds (area.removeFromTop (34));
    endLabel.setBounds (area.removeFromTop (22).withWidth (55));
    endSlider.setBounds (area.removeFromTop (34));

    auto buttons = area.removeFromTop (42);
    previewButton.setBounds (buttons.removeFromLeft (120));
    buttons.removeFromLeft (10);
    stopButton.setBounds (buttons.removeFromLeft (90));
    buttons.removeFromLeft (10);
    exportButton.setBounds (buttons.removeFromLeft (170));
}

void SampleGrabberAudioProcessorEditor::timerCallback()
{
    fileLabel.setText (audioProcessor.getLoadedFileName().isNotEmpty()
                           ? audioProcessor.getLoadedFileName()
                           : "No audio loaded",
                       juce::dontSendNotification);
    previewButton.setButtonText (audioProcessor.isPreviewing() ? "PLAYING..." : "PREVIEW");
    repaint (20, 90, getWidth() - 40, 190);
}

void SampleGrabberAudioProcessorEditor::chooseAudioFile()
{
    auto chooser = std::make_shared<juce::FileChooser> (
        "Select audio file", juce::File{}, "*.wav;*.aif;*.aiff;*.flac;*.mp3;*.ogg");
    chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
                          [this, chooser] (const juce::FileChooser& fc)
                          {
                              const auto file = fc.getResult();
                              if (file.existsAsFile())
                              {
                                  audioProcessor.stopPreview();
                                  if (! audioProcessor.loadAudioFile (file))
                                      juce::AlertWindow::showMessageBoxAsync (juce::AlertWindow::WarningIcon,
                                          "Sample Grabber", "The selected audio file could not be decoded.");
                              }
                          });
}

void SampleGrabberAudioProcessorEditor::exportAndDrag()
{
    const auto& source = audioProcessor.getSourceBuffer();
    if (source.getNumSamples() == 0)
    {
        juce::AlertWindow::showMessageBoxAsync (juce::AlertWindow::InfoIcon,
            "Sample Grabber", "Load an audio file first.");
        return;
    }

    auto chooser = std::make_shared<juce::FileChooser> (
        "Export selected region", juce::File::getSpecialLocation (juce::File::userMusicDirectory)
            .getChildFile ("CRAY_LDR_SAMPLE.wav"), "*.wav");

    chooser->launchAsync (juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles
                              | juce::FileBrowserComponent::warnAboutOverwriting,
                          [this, chooser] (const juce::FileChooser& fc)
                          {
                              auto destination = fc.getResult();
                              if (destination == juce::File{})
                                  return;
                              if (! destination.hasFileExtension ("wav"))
                                  destination = destination.withFileExtension ("wav");

                              if (! audioProcessor.exportSelection (destination, startSlider.getValue(), endSlider.getValue()))
                              {
                                  juce::AlertWindow::showMessageBoxAsync (juce::AlertWindow::WarningIcon,
                                      "Sample Grabber", "The selected region could not be exported.");
                                  return;
                              }

                              lastExportedFile = destination;
                              juce::Component::performExternalDragDropOfFiles (
                                  juce::StringArray { destination.getFullPathName() }, true, this);
                          });
}
