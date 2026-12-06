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
    const auto endPosition = previewEndPosition.load();
    const auto total = sourceBuffer.getNumSamples();
    const auto increment = sourceSampleRate / hostSampleRate;

    for (int i = 0; i < buffer.getNumSamples(); ++i)
    {
        if (position >= endPosition || position >= static_cast<double> (total))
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
        || reader->lengthInSamples > std::numeric_limits<int>::max()
        || reader->numChannels <= 0)
        return false;

    juce::AudioBuffer<float> loaded (static_cast<int> (reader->numChannels),
                                    static_cast<int> (reader->lengthInSamples));
    if (! reader->read (&loaded, 0, loaded.getNumSamples(), 0, true, true))
        return false;

    const juce::ScopedLock lock (sourceLock);
    previewing.store (false);
    sourceBuffer = std::move (loaded);
    sourceSampleRate = reader->sampleRate;
    loadedFilePath = file.getFullPathName();
    playbackPosition.store (0.0);
    previewEndPosition.store (static_cast<double> (sourceBuffer.getNumSamples()));

    waveformCache.clear();
    constexpr int cachePoints = 2048;
    const auto total = sourceBuffer.getNumSamples();
    waveformCache.ensureStorageAllocated (juce::jmin (cachePoints, total));
    const auto points = juce::jmin (cachePoints, total);

    for (int point = 0; point < points; ++point)
    {
        const auto start = static_cast<int> ((static_cast<int64_t> (point) * total) / points);
        const auto end = juce::jmax (start + 1,
            static_cast<int> ((static_cast<int64_t> (point + 1) * total) / points));
        float peak = 0.0f;

        for (int channel = 0; channel < sourceBuffer.getNumChannels(); ++channel)
            for (int sample = start; sample < juce::jmin (end, total); ++sample)
                peak = juce::jmax (peak, std::abs (sourceBuffer.getSample (channel, sample)));

        waveformCache.add (peak);
    }
    return true;
}

bool SampleGrabberAudioProcessor::exportSelection (const juce::File& destination, double start01, double end01)
{
    const juce::ScopedLock lock (sourceLock);
    const auto total = sourceBuffer.getNumSamples();
    if (total <= 0 || ! destination.hasFileExtension ("wav"))
        return false;

    const auto safeStart = juce::jlimit (0.0, 1.0, start01);
    const auto safeEnd = juce::jlimit (0.0, 1.0, end01);
    if (safeEnd <= safeStart)
        return false;

    const auto start = juce::jlimit (0, total - 1,
        static_cast<int> (std::floor (safeStart * static_cast<double> (total))));
    const auto end = juce::jlimit (start + 1, total,
        static_cast<int> (std::ceil (safeEnd * static_cast<double> (total))));

    juce::WavAudioFormat wav;
    std::unique_ptr<juce::OutputStream> stream (destination.createOutputStream());
    if (stream == nullptr)
        return false;

    juce::AudioFormatWriterOptions options;
    options = options.withSampleRate (sourceSampleRate)
                     .withNumChannels (sourceBuffer.getNumChannels())
                     .withBitsPerSample (24);

    auto writer = wav.createWriterFor (stream, options);
    if (writer == nullptr)
        return false;

    return writer->writeFromAudioSampleBuffer (sourceBuffer, start, end - start);
}

void SampleGrabberAudioProcessor::startPreview (double start01, double end01)
{
    const juce::ScopedLock lock (sourceLock);
    const auto total = sourceBuffer.getNumSamples();
    if (total <= 0)
        return;

    const auto safeStart = juce::jlimit (0.0, 1.0, start01);
    const auto safeEnd = juce::jlimit (0.0, 1.0, end01);
    if (safeEnd <= safeStart)
        return;

    const auto start = safeStart * static_cast<double> (total);
    const auto end = safeEnd * static_cast<double> (total);
    playbackPosition.store (start);
    previewEndPosition.store (end);
    previewing.store (true);
}

void SampleGrabberAudioProcessor::stopPreview()
{
    previewing.store (false);
}

bool SampleGrabberAudioProcessor::hasSourceAudio() const
{
    const juce::ScopedLock lock (sourceLock);
    return sourceBuffer.getNumSamples() > 0;
}

juce::Array<float> SampleGrabberAudioProcessor::getWaveformPeaks (int numberOfPoints) const
{
    juce::Array<float> peaks;
    const juce::ScopedLock lock (sourceLock);
    if (waveformCache.isEmpty() || numberOfPoints <= 0)
        return peaks;

    const auto points = juce::jmin (numberOfPoints, waveformCache.size());
    peaks.ensureStorageAllocated (points);

    for (int point = 0; point < points; ++point)
    {
        const auto start = static_cast<int> ((static_cast<int64_t> (point) * waveformCache.size()) / points);
        const auto end = juce::jmax (start + 1,
            static_cast<int> ((static_cast<int64_t> (point + 1) * waveformCache.size()) / points));
        float peak = 0.0f;

        for (int index = start; index < juce::jmin (end, waveformCache.size()); ++index)
            peak = juce::jmax (peak, waveformCache.getReference (index));

        peaks.add (peak);
    }

    return peaks;
}

juce::String SampleGrabberAudioProcessor::getLoadedFileName() const
{
    const juce::ScopedLock lock (sourceLock);
    return loadedFilePath.isNotEmpty() ? juce::File (loadedFilePath).getFileName() : juce::String();
}

juce::String SampleGrabberAudioProcessor::getLoadedFilePath() const
{
    const juce::ScopedLock lock (sourceLock);
    return loadedFilePath;
}

void SampleGrabberAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    juce::MemoryOutputStream stream (destData, true);
    stream.writeInt (1);
    stream.writeString (getLoadedFilePath());
}

void SampleGrabberAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (data == nullptr || sizeInBytes <= 0)
        return;

    juce::MemoryInputStream stream (data, static_cast<size_t> (sizeInBytes), false);
    const auto version = stream.readInt();
    if (version != 1)
        return;

    const auto path = stream.readString();
    const juce::File source (path);
    if (source.existsAsFile())
        loadAudioFile (source);
    else if (path.isNotEmpty())
    {
        const juce::ScopedLock lock (sourceLock);
        loadedFilePath = path;
        sourceBuffer.setSize (0, 0);
        waveformCache.clear();
        previewing.store (false);
    }
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new SampleGrabberAudioProcessor();
}
