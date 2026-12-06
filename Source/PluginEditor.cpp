#include "PluginEditor.h"

SampleGrabberAudioProcessorEditor::SampleGrabberAudioProcessorEditor (SampleGrabberAudioProcessor& p)
    : AudioProcessorEditor (&p), audioProcessor (p)
{
    setSize (760, 520);

    for (auto* button : { &loadButton, &previewButton, &stopButton, &exportButton })
        addAndMakeVisible (*button);

    addAndMakeVisible (fileLabel);
    fileLabel.setText ("No audio loaded", juce::dontSendNotification);
    fileLabel.setColour (juce::Label::textColourId, juce::Colours::white);

    for (auto* slider : { &startSlider, &endSlider })
    {
        addAndMakeVisible (*slider);
        slider->setSliderStyle (juce::Slider::LinearHorizontal);
        slider->setTextBoxStyle (juce::Slider::TextBoxRight, false, 70, 24);
    }
    startSlider.setRange (0.0, 0.9999, 0.0001);
    endSlider.setRange (0.0001, 1.0, 0.0001);
    startSlider.setValue (0.0);
    endSlider.setValue (1.0);

    addAndMakeVisible (startLabel);
    addAndMakeVisible (endLabel);
    startLabel.setText ("START", juce::dontSendNotification);
    endLabel.setText ("END", juce::dontSendNotification);
    startLabel.setColour (juce::Label::textColourId, juce::Colours::silver);
    endLabel.setColour (juce::Label::textColourId, juce::Colours::silver);

    startSlider.onValueChange = [this]
    {
        if (startSlider.getValue() >= endSlider.getValue())
            endSlider.setValue (juce::jmin (1.0, startSlider.getValue() + 0.0001), juce::dontSendNotification);
        repaint();
    };
    endSlider.onValueChange = [this]
    {
        if (endSlider.getValue() <= startSlider.getValue())
            startSlider.setValue (juce::jmax (0.0, endSlider.getValue() - 0.0001), juce::dontSendNotification);
        repaint();
    };

    loadButton.onClick = [this] { chooseAudioFile(); };
    previewButton.onClick = [this]
    {
        audioProcessor.startPreview (startSlider.getValue(), endSlider.getValue());
    };
    stopButton.onClick = [this] { audioProcessor.stopPreview(); };
    exportButton.onClick = [this] { exportAndDrag(); };

    startTimerHz (15);
}

void SampleGrabberAudioProcessorEditor::paint (juce::Graphics& g)
{
    g.fillAll (juce::Colour::fromRGB (18, 20, 24));
    const juce::Rectangle<int> waveformArea (34, 105, getWidth() - 68, 160);
    g.setColour (juce::Colour::fromRGB (30, 34, 41));
    g.fillRoundedRectangle (waveformArea.toFloat(), 8.0f);

    g.setColour (juce::Colours::white);
    g.setFont (juce::FontOptions (24.0f, juce::Font::bold));
    g.drawText ("CRAY LDR", 24, 18, 240, 32, juce::Justification::left);
    g.setColour (juce::Colour::fromRGB (0, 210, 180));
    g.setFont (juce::FontOptions (13.0f, juce::Font::bold));
    g.drawText ("SAMPLE GRABBER  /  V0.2", 26, 52, 300, 20, juce::Justification::left);

    if (audioProcessor.hasSourceAudio())
    {
        const auto startX = waveformArea.getX() + static_cast<int> (startSlider.getValue() * waveformArea.getWidth());
        const auto endX = waveformArea.getX() + static_cast<int> (endSlider.getValue() * waveformArea.getWidth());

        g.setColour (juce::Colour (0x5530d8c0));
        g.fillRect (juce::Rectangle<int> (startX, waveformArea.getY(), juce::jmax (0, endX - startX), waveformArea.getHeight()));

        const auto peaks = audioProcessor.getWaveformPeaks (waveformArea.getWidth());
        const auto mid = waveformArea.getCentreY();
        g.setColour (juce::Colour::fromRGB (0, 210, 180));
        for (int x = 0; x < peaks.size(); ++x)
        {
            const auto height = juce::jmax (1.0f, peaks.getReference (x) * 65.0f);
            g.drawVerticalLine (waveformArea.getX() + x,
                                static_cast<float> (mid) - height,
                                static_cast<float> (mid) + height);
        }

        g.setColour (juce::Colours::white.withAlpha (0.8f));
        g.drawVerticalLine (startX, static_cast<float> (waveformArea.getY()), static_cast<float> (waveformArea.getBottom()));
        g.drawVerticalLine (endX, static_cast<float> (waveformArea.getY()), static_cast<float> (waveformArea.getBottom()));
    }
    else
    {
        g.setColour (juce::Colours::grey);
        g.setFont (juce::FontOptions (15.0f));
        g.drawText ("Load a local audio file to preview and select a region",
                    waveformArea, juce::Justification::centred);
    }

    g.setColour (juce::Colours::grey);
    g.setFont (juce::FontOptions (11.0f));
    g.drawText ("LOCAL FILES  •  WAV EXPORT  •  DRAG TO DAW",
                24, getHeight() - 24, getWidth() - 48, 16, juce::Justification::centred);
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
    previewButton.setBounds (buttons.removeFromLeft (150));
    buttons.removeFromLeft (10);
    stopButton.setBounds (buttons.removeFromLeft (90));
    buttons.removeFromLeft (10);
    exportButton.setBounds (buttons.removeFromLeft (170));
}

void SampleGrabberAudioProcessorEditor::timerCallback()
{
    const auto currentName = audioProcessor.getLoadedFileName();
    fileLabel.setText (currentName.isNotEmpty() ? currentName : "No audio loaded",
                       juce::dontSendNotification);
    previewButton.setButtonText (audioProcessor.isPreviewing() ? "PLAYING..." : "PREVIEW SELECTION");
}

void SampleGrabberAudioProcessorEditor::chooseAudioFile()
{
    auto chooser = std::make_shared<juce::FileChooser> (
        "Select audio file", juce::File{}, "*.wav;*.aif;*.aiff;*.flac;*.ogg");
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
                                  else
                                  {
                                      startSlider.setValue (0.0, juce::dontSendNotification);
                                      endSlider.setValue (1.0, juce::dontSendNotification);
                                      repaint();
                                  }
                              }
                          });
}

void SampleGrabberAudioProcessorEditor::exportAndDrag()
{
    if (! audioProcessor.hasSourceAudio())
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
