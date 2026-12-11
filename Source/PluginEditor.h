#pragma once

#include <JuceHeader.h>
#include "PluginProcessor.h"
#include <atomic>
#include <mutex>
#include <thread>

class SampleGrabberExportButton final : public juce::TextButton
{
public:
    using DragCallback = std::function<void()>;

    explicit SampleGrabberExportButton (const juce::String& text) : juce::TextButton (text) {}
    void setDragCallback (DragCallback callback) { dragCallback = std::move (callback); }

    void mouseDown (const juce::MouseEvent& event) override
    {
        dragStarted = false;
        juce::TextButton::mouseDown (event);
    }

    void mouseDrag (const juce::MouseEvent& event) override
    {
        juce::TextButton::mouseDrag (event);
        if (! dragStarted && event.getDistanceFromDragStart() >= 6)
        {
            dragStarted = true;
            if (dragCallback)
                dragCallback();
        }
    }

    void mouseUp (const juce::MouseEvent& event) override
    {
        if (dragStarted)
            setState (juce::Button::buttonNormal);
        else
            juce::TextButton::mouseUp (event);
    }

private:
    DragCallback dragCallback;
    bool dragStarted = false;
};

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
    void showDownloadDialog();
    void exportSelectionAsWav();
    bool startMediaDownload (const juce::String& address);
    void finishMediaDownload();
    void stopAndJoinDownloadThread();
    bool exportSelectionToFile();
    void exportAndDrag();
    void updateSelectionReadout();
    void refreshWaveformCache();
    void setSelectionFromWaveform (int x);
    juce::Rectangle<int> getWaveformBounds() const;

    SampleGrabberAudioProcessor& audioProcessor;
    juce::Image rackImage;
    // Lifetime is owned by this editor; never share a JUCE LookAndFeel singleton across host instances.
    std::unique_ptr<juce::LookAndFeel> editorLookAndFeel;
    juce::TooltipWindow tooltipWindow { this, 450 };
    juce::TextButton loadButton { "OPEN AUDIO" };
    juce::TextButton fetchUrlButton { "DESCARGAR" };
    juce::TextEditor urlInput;
    juce::ComboBox downloadFormatBox;
    juce::TextButton setInButton { "SET IN" };
    juce::TextButton setOutButton { "SET OUT" };
    juce::TextButton settingsButton { "SETTINGS" };
    juce::TextButton infoButton { "INFO" };
    juce::TextButton saveWavButton { "EXPORT WAV" };
    juce::ComboBox zoomBox;
    juce::TextButton previewButton { "PREVIEW" };
    juce::TextButton stopButton { "STOP" };
    SampleGrabberExportButton exportButton { "DRAG TO DAW" };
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
    std::unique_ptr<juce::FileChooser> exportChooser;

    std::thread downloadThread;
    std::mutex downloadMutex;
    std::unique_ptr<juce::ChildProcess> activeDownloadProcess;
    juce::File downloadOutputFile;
    juce::String downloadOutput;
    juce::String downloadStatusLine;
    int downloadExitCode = -1;
    std::atomic<bool> downloadInProgress { false };
    std::atomic<bool> downloadCompletedPending { false };
    std::atomic<float> downloadProgress { 0.0f };
    std::atomic<bool> downloadCancelRequested { false };
    std::atomic<bool> downloadFailed { false };

    bool draggingStart = false;
    bool draggingEnd = false;
    bool draggingStartKnob = false;
    bool draggingEndKnob = false;
    int lastKnobMouseY = 0;
    float animationPhase = 0.0f;
    double waveformZoom = 1.0;
    double waveformViewStart = 0.0;
    bool settingsVisible = false;
    juce::Array<float> cachedWaveformPeaks;
    float meterLeft = 0.0f;
    float meterRight = 0.0f;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (SampleGrabberAudioProcessorEditor)
};
