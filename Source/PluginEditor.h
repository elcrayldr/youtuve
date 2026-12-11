#pragma once

#include <JuceHeader.h>
#include "PluginProcessor.h"

class SampleGrabberAudioProcessorEditor final : public juce::AudioProcessorEditor,
                                                 private juce::Timer
{
public:
    explicit SampleGrabberAudioProcessorEditor (SampleGrabberAudioProcessor&);
    ~SampleGrabberAudioProcessorEditor() override { if (downloadInProgress) downloadProcess.kill(); }

    void paint (juce::Graphics&) override;
    void resized() override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;

private:
    void timerCallback() override;
    void chooseAudioFile();
    void fetchDirectAudioUrl();
    bool startMediaDownload (const juce::String& address);
    void finishMediaDownload();
    bool exportSelectionToFile();
    void exportAndDrag();
    void updateSelectionReadout();
    void setSelectionFromWaveform (int x);
    juce::Rectangle<int> getWaveformBounds() const;

    SampleGrabberAudioProcessor& audioProcessor;
    juce::Image rackImage;
    juce::TextButton loadButton { "OPEN AUDIO" };
    juce::TextButton fetchUrlButton { "IMPORT URL" };
    juce::TextEditor urlInput;
    juce::ComboBox downloadFormatBox;
    juce::TextButton previewButton { "PREVIEW" };
    juce::TextButton stopButton { "STOP" };
    juce::TextButton exportButton { "DRAG TO DAW" };
    juce::ToggleButton snapButton { "SNAP ZERO" };
    juce::ToggleButton monoButton { "MONO" };
    juce::ComboBox bitDepthBox;
    juce::Slider startSlider;
    juce::Slider endSlider;
    juce::Label fileLabel;
    juce::Label startLabel;
    juce::Label endLabel;
    juce::Label selectionInfo;
    juce::File lastExportedFile;
    juce::ChildProcess downloadProcess;
    juce::File downloadOutputFile;
    juce::String downloadOutput;
    bool downloadInProgress = false;
    bool downloadCancelRequested = false;
    bool downloadFailed = false;
    bool draggingStart = false;
    bool draggingEnd = false;
    bool draggingStartKnob = false;
    bool draggingEndKnob = false;
    int lastKnobMouseY = 0;
    float animationPhase = 0.0f;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (SampleGrabberAudioProcessorEditor)
};
