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
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;

private:
    void timerCallback() override;
    void chooseAudioFile();
    void fetchDirectAudioUrl();
    void exportAndDrag();
    void updateSelectionReadout();
    void setSelectionFromWaveform (int x);
    juce::Rectangle<int> getWaveformBounds() const;

    SampleGrabberAudioProcessor& audioProcessor;
    juce::TextButton loadButton { "LOAD AUDIO" };
    juce::TextButton fetchUrlButton { "FETCH AUDIO URL" };
    juce::TextEditor urlInput;
    juce::TextButton previewButton { "PREVIEW" };
    juce::TextButton stopButton { "STOP" };
    juce::TextButton exportButton { "EXPORT + DRAG" };
    juce::ToggleButton snapButton { "ZERO-CROSS SNAP" };
    juce::ToggleButton monoButton { "MONO EXPORT" };
    juce::ComboBox bitDepthBox;
    juce::Slider startSlider;
    juce::Slider endSlider;
    juce::Label fileLabel;
    juce::Label startLabel;
    juce::Label endLabel;
    juce::Label selectionInfo;
    juce::File lastExportedFile;
    bool draggingStart = false;
    bool draggingEnd = false;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (SampleGrabberAudioProcessorEditor)
};
