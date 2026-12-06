#pragma once

#include <JuceHeader.h>
#include "PluginProcessor.h"

class SampleGrabberAudioProcessorEditor final : public juce::AudioProcessorEditor,
                                                 private juce::Timer
{
public:
    explicit SampleGrabberAudioProcessorEditor (SampleGrabberAudioProcessor&);
    ~SampleGrabberAudioProcessorEditor() override = default;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;
    void chooseAudioFile();
    void exportAndDrag();

    SampleGrabberAudioProcessor& audioProcessor;
    juce::TextButton loadButton { "LOAD AUDIO" };
    juce::TextButton previewButton { "PREVIEW SELECTION" };
    juce::TextButton stopButton { "STOP" };
    juce::TextButton exportButton { "EXPORT + DRAG" };
    juce::Slider startSlider;
    juce::Slider endSlider;
    juce::Label fileLabel;
    juce::Label startLabel;
    juce::Label endLabel;
    juce::File lastExportedFile;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (SampleGrabberAudioProcessorEditor)
};
