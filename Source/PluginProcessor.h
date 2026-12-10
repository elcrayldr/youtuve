#pragma once

#include <JuceHeader.h>
#include <atomic>
#include <memory>

class SampleGrabberAudioProcessor final : public juce::AudioProcessor
{
public:
    SampleGrabberAudioProcessor();
    ~SampleGrabberAudioProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    bool loadAudioFile (const juce::File& file);
    bool exportSelection (const juce::File& destination, double start01, double end01,
                          int bitDepth = 24, bool forceMono = false);
    void startPreview (double start01, double end01);
    void stopPreview();
    void setSelection (double start01, double end01) noexcept;
    double getSelectionStart() const noexcept { return selectionStart.load (std::memory_order_relaxed); }
    double getSelectionEnd() const noexcept { return selectionEnd.load (std::memory_order_relaxed); }

    bool isPreviewing() const noexcept { return previewing.load (std::memory_order_relaxed); }
    double getPlaybackPosition01() const noexcept;
    float getOutputPeak (int channel) const noexcept
    {
        return channel == 0 ? outputPeakLeft.load (std::memory_order_relaxed)
                            : outputPeakRight.load (std::memory_order_relaxed);
    }
    bool hasSourceAudio() const;
    juce::Array<float> getWaveformPeaks (int numberOfPoints) const;
    juce::String getLoadedFileName() const;
    juce::String getLoadedFilePath() const;
    double getSourceSampleRate() const noexcept;
    double getSourceDurationSeconds() const noexcept;
    double getSelectionDurationSeconds (double start01, double end01) const noexcept;
    double snapToNearestZeroCrossing (double normalizedPosition, double searchMs = 8.0) const;

private:
    struct SourceData
    {
        juce::AudioBuffer<float> audio;
        juce::Array<float> waveform;
        juce::String path;
        double sampleRate = 44100.0;
    };

    juce::AudioFormatManager formatManager;
    std::shared_ptr<const SourceData> sourceData;
    std::atomic<double> playbackPosition { 0.0 };
    std::atomic<double> previewEndPosition { 0.0 };
    std::atomic<bool> previewing { false };
    std::atomic<float> outputPeakLeft { 0.0f };
    std::atomic<float> outputPeakRight { 0.0f };
    std::atomic<double> selectionStart { 0.0 };
    std::atomic<double> selectionEnd { 1.0 };
    double hostSampleRate = 44100.0;

    std::shared_ptr<const SourceData> getSourceSnapshot() const noexcept;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (SampleGrabberAudioProcessor)
};
