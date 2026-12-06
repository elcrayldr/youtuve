#pragma once

#include <JuceHeader.h>
#include <atomic>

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
    bool exportSelection (const juce::File& destination, double start01, double end01);
    void startPreview (double start01, double end01);
    void stopPreview();

    bool isPreviewing() const noexcept { return previewing.load(); }
    bool hasSourceAudio() const;
    juce::Array<float> getWaveformPeaks (int numberOfPoints) const;
    juce::String getLoadedFileName() const;
    juce::String getLoadedFilePath() const;
    double getSourceSampleRate() const noexcept { return sourceSampleRate; }

private:
    juce::AudioFormatManager formatManager;
    juce::AudioBuffer<float> sourceBuffer;
    juce::Array<float> waveformCache;
    juce::String loadedFilePath;
    double sourceSampleRate = 44100.0;
    double hostSampleRate = 44100.0;
    std::atomic<double> playbackPosition { 0.0 };
    std::atomic<double> previewEndPosition { 0.0 };
    std::atomic<bool> previewing { false };
    juce::CriticalSection sourceLock;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (SampleGrabberAudioProcessor)
};
