#pragma once

#include <JuceHeader.h>
#include "PluginProcessor.h"

class SampleGrabberAudioProcessorEditor final : public juce::AudioProcessorEditor,
                                                 private juce::Timer
{
public:
    explicit SampleGrabberAudioProcessorEditor (SampleGrabberAudioProcessor&);
    ~SampleGrabberAudioProcessorEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;

private:
    void timerCallback() override;
    void chooseAudioFile();
    void fetchDirectAudioUrl();
    bool startWebCapture (const juce::String& address);
    void requestCaptureStop();
    void finishWebCapture();
    void exportAndDrag();
    void updateSelectionReadout();
    void setSelectionFromWaveform (int x);
    juce::Rectangle<int> getWaveformBounds() const;

    SampleGrabberAudioProcessor& audioProcessor;
    juce::TextButton loadButton { "OPEN AUDIO" };
    juce::TextButton fetchUrlButton { "DESCARGAR" };
    juce::TextEditor urlInput;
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
    juce::ChildProcess webCaptureProcess;
    juce::File captureOutputFile;
    juce::File captureStopFile;
    juce::File captureStatusFile;
    bool captureAudioDetected = false;
    bool captureInProgress = false;
    bool captureStopRequested = false;
    bool captureFailed = false;
    bool draggingStart = false;
    bool draggingEnd = false;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (SampleGrabberAudioProcessorEditor)
};
