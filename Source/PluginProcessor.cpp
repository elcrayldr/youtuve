#include "PluginProcessor.h"
#include "PluginEditor.h"

SampleGrabberAudioProcessor::SampleGrabberAudioProcessor()
    : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true))
{
    formatManager.registerBasicFormats();
}

bool SampleGrabberAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto output = layouts.getMainOutputChannelSet();
    return output == juce::AudioChannelSet::mono() || output == juce::AudioChannelSet::stereo();
}

void SampleGrabberAudioProcessor::prepareToPlay (double sampleRate, int)
{
    hostSampleRate = sampleRate > 0.0 ? sampleRate : 44100.0;
    playbackPosition.store (0.0);
}

void SampleGrabberAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    buffer.clear();

    if (! previewing.load())
        return;

    const juce::ScopedTryLock lock (sourceLock);
    if (! lock.isLocked() || sourceBuffer.getNumSamples() == 0)
        return;

    auto position = playbackPosition.load();
    const auto total = sourceBuffer.getNumSamples();
    const auto increment = sourceSampleRate / hostSampleRate;

    for (int i = 0; i < buffer.getNumSamples(); ++i)
    {
        if (position >= static_cast<double> (total))
        {
            previewing.store (false);
            break;
        }

        const auto index0 = juce::jlimit (0, total - 1, static_cast<int> (position));
        const auto index1 = juce::jmin (index0 + 1, total - 1);
        const auto fraction = static_cast<float> (position - static_cast<double> (index0));

        for (int channel = 0; channel < buffer.getNumChannels(); ++channel)
        {
            const auto sourceChannel = juce::jmin (channel, sourceBuffer.getNumChannels() - 1);
            const auto a = sourceBuffer.getSample (sourceChannel, index0);
            const auto b = sourceBuffer.getSample (sourceChannel, index1);
            buffer.setSample (channel, i, a + (b - a) * fraction);
        }

        position += increment;
    }

    playbackPosition.store (position);
}

bool SampleGrabberAudioProcessor::loadAudioFile (const juce::File& file)
{
    if (! file.existsAsFile())
        return false;

    std::unique_ptr<juce::AudioFormatReader> reader (formatManager.createReaderFor (file));
    if (reader == nullptr || reader->lengthInSamples <= 0
        || reader->lengthInSamples > std::numeric_limits<int>::max())
        return false;

    juce::AudioBuffer<float> loaded (static_cast<int> (reader->numChannels),
                                    static_cast<int> (reader->lengthInSamples));
    if (! reader->read (&loaded, 0, loaded.getNumSamples(), 0, true, true))
        return false;

    const juce::ScopedLock lock (sourceLock);
    sourceBuffer = std::move (loaded);
    sourceSampleRate = reader->sampleRate;
    loadedFileName = file.getFileName();
    playbackPosition.store (0.0);
    previewing.store (false);
    return true;
}

bool SampleGrabberAudioProcessor::exportSelection (const juce::File& destination, double start01, double end01)
{
    const juce::ScopedLock lock (sourceLock);
    const auto total = sourceBuffer.getNumSamples();
    if (total <= 0 || ! destination.hasFileExtension ("wav"))
        return false;

    const auto start = juce::jlimit (0, total - 1,
        static_cast<int> (std::floor (juce::jlimit (0.0, 1.0, start01) * total)));
    const auto end = juce::jlimit (start + 1, total,
        static_cast<int> (std::ceil (juce::jlimit (0.0, 1.0, end01) * total)));

    juce::WavAudioFormat wav;
    std::unique_ptr<juce::FileOutputStream> stream (destination.createOutputStream());
    if (stream == nullptr)
        return false;

    juce::AudioFormatWriterOptions options;
    options = options.withSampleRate (sourceSampleRate)
                     .withNumChannels (sourceBuffer.getNumChannels())
                     .withBitsPerSample (24);

    auto writer = wav.createWriterFor (stream.release(), options);
    if (writer == nullptr)
        return false;

    return writer->writeFromAudioSampleBuffer (sourceBuffer, start, end - start);
}

void SampleGrabberAudioProcessor::startPreview()
{
    const juce::ScopedLock lock (sourceLock);
    if (sourceBuffer.getNumSamples() <= 0)
        return;

    playbackPosition.store (0.0);
    previewing.store (true);
}

void SampleGrabberAudioProcessor::stopPreview()
{
    previewing.store (false);
}

juce::String SampleGrabberAudioProcessor::getLoadedFileName() const
{
    const juce::ScopedLock lock (sourceLock);
    return loadedFileName;
}

void SampleGrabberAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    juce::MemoryOutputStream stream (destData, true);
    stream.writeString (loadedFileName);
}

void SampleGrabberAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    juce::MemoryInputStream stream (data, static_cast<size_t> (sizeInBytes), false);
    const auto path = stream.readString();
    if (juce::File (path).existsAsFile())
        loadAudioFile (juce::File (path));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new SampleGrabberAudioProcessor();
}
