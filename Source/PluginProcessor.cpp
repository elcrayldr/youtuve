#include "PluginProcessor.h"
#include "PluginEditor.h"

#include <cmath>
#include <limits>

SampleGrabberAudioProcessor::SampleGrabberAudioProcessor()
    : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true))
{
    formatManager.registerBasicFormats();
}

std::shared_ptr<const SampleGrabberAudioProcessor::SourceData>
SampleGrabberAudioProcessor::getSourceSnapshot() const noexcept
{
    return std::atomic_load_explicit (&sourceData, std::memory_order_acquire);
}

bool SampleGrabberAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto output = layouts.getMainOutputChannelSet();
    return output == juce::AudioChannelSet::mono() || output == juce::AudioChannelSet::stereo();
}

void SampleGrabberAudioProcessor::prepareToPlay (double sampleRate, int)
{
    hostSampleRate = sampleRate > 0.0 ? sampleRate : 44100.0;
    playbackPosition.store (0.0, std::memory_order_relaxed);
}

void SampleGrabberAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    buffer.clear();

    if (! previewing.load (std::memory_order_relaxed))
    {
        outputPeakLeft.store (0.0f, std::memory_order_relaxed);
        outputPeakRight.store (0.0f, std::memory_order_relaxed);
        return;
    }

    // Immutable source snapshots keep file decoding and UI work off the audio thread.
    const auto source = getSourceSnapshot();
    if (source == nullptr || source->audio.getNumSamples() == 0)
    {
        previewing.store (false, std::memory_order_relaxed);
        return;
    }

    auto position = playbackPosition.load (std::memory_order_relaxed);
    const auto endPosition = previewEndPosition.load (std::memory_order_relaxed);
    const auto total = source->audio.getNumSamples();
    const auto increment = source->sampleRate / hostSampleRate;
    float peakLeft = 0.0f;
    float peakRight = 0.0f;

    for (int i = 0; i < buffer.getNumSamples(); ++i)
    {
        if (position >= endPosition || position >= static_cast<double> (total))
        {
            previewing.store (false, std::memory_order_relaxed);
            break;
        }

        const auto base = static_cast<int> (std::floor (position));
        const auto frac = static_cast<float> (position - static_cast<double> (base));
        const auto i0 = juce::jlimit (0, total - 1, base - 1);
        const auto i1 = juce::jlimit (0, total - 1, base);
        const auto i2 = juce::jlimit (0, total - 1, base + 1);
        const auto i3 = juce::jlimit (0, total - 1, base + 2);

        for (int channel = 0; channel < buffer.getNumChannels(); ++channel)
        {
            const auto sourceChannel = juce::jmin (channel, source->audio.getNumChannels() - 1);
            const auto y0 = source->audio.getSample (sourceChannel, i0);
            const auto y1 = source->audio.getSample (sourceChannel, i1);
            const auto y2 = source->audio.getSample (sourceChannel, i2);
            const auto y3 = source->audio.getSample (sourceChannel, i3);

            // Four-point cubic interpolation is smoother than linear interpolation
            // when the source is played at a different host sample rate.
            const auto c0 = y1;
            const auto c1 = 0.5f * (y2 - y0);
            const auto c2 = y0 - 2.5f * y1 + 2.0f * y2 - 0.5f * y3;
            const auto c3 = 0.5f * (y3 - y0) + 1.5f * (y1 - y2);
            const auto sample = ((c3 * frac + c2) * frac + c1) * frac + c0;
            buffer.setSample (channel, i, sample);
            if (channel == 0) peakLeft = juce::jmax (peakLeft, std::abs (sample));
            if (channel == 1) peakRight = juce::jmax (peakRight, std::abs (sample));
        }

        position += increment;
    }

    outputPeakLeft.store (peakLeft, std::memory_order_relaxed);
    outputPeakRight.store (peakRight, std::memory_order_relaxed);
    playbackPosition.store (position, std::memory_order_relaxed);
}

bool SampleGrabberAudioProcessor::loadAudioFile (const juce::File& file)
{
    if (! file.existsAsFile())
        return false;

    std::unique_ptr<juce::AudioFormatReader> reader (formatManager.createReaderFor (file));
    if (reader == nullptr || reader->lengthInSamples <= 0
        || reader->lengthInSamples > std::numeric_limits<int>::max()
        || reader->numChannels <= 0 || reader->numChannels > 8
        || reader->sampleRate <= 0.0)
        return false;

    constexpr uint64_t maxDecodedBytes = 1024ull * 1024ull * 1024ull;
    const auto estimatedBytes = static_cast<uint64_t> (reader->lengthInSamples)
                             * static_cast<uint64_t> (reader->numChannels) * sizeof (float);
    if (estimatedBytes > maxDecodedBytes)
        return false;

    auto loaded = std::make_shared<SourceData>();
    loaded->audio.setSize (static_cast<int> (reader->numChannels),
                           static_cast<int> (reader->lengthInSamples));
    if (! reader->read (&loaded->audio, 0, loaded->audio.getNumSamples(), 0, true, true))
        return false;

    loaded->sampleRate = reader->sampleRate;
    loaded->path = file.getFullPathName();

    constexpr int cachePoints = 4096;
    const auto total = loaded->audio.getNumSamples();
    const auto points = juce::jmin (cachePoints, total);
    loaded->waveform.ensureStorageAllocated (points);

    for (int point = 0; point < points; ++point)
    {
        const auto start = static_cast<int> ((static_cast<int64_t> (point) * total) / points);
        const auto end = juce::jmax (start + 1,
            static_cast<int> ((static_cast<int64_t> (point + 1) * total) / points));
        float peak = 0.0f;

        for (int channel = 0; channel < loaded->audio.getNumChannels(); ++channel)
            for (int sample = start; sample < juce::jmin (end, total); ++sample)
                peak = juce::jmax (peak, std::abs (loaded->audio.getSample (channel, sample)));

        loaded->waveform.add (peak);
    }

    previewing.store (false, std::memory_order_relaxed);
    playbackPosition.store (0.0, std::memory_order_relaxed);
    previewEndPosition.store (static_cast<double> (total), std::memory_order_relaxed);
    std::shared_ptr<const SourceData> immutable = loaded;
    std::atomic_store_explicit (&sourceData, std::move (immutable), std::memory_order_release);
    return true;
}

bool SampleGrabberAudioProcessor::exportSelection (const juce::File& destination,
                                                    double start01, double end01,
                                                    int bitDepth, bool forceMono)
{
    const auto source = getSourceSnapshot();
    if (source == nullptr || source->audio.getNumSamples() <= 0)
        return false;

    const auto safeStart = juce::jlimit (0.0, 1.0, start01);
    const auto safeEnd = juce::jlimit (0.0, 1.0, end01);
    if (safeEnd <= safeStart || ! destination.hasFileExtension ("wav"))
        return false;

    const auto total = source->audio.getNumSamples();
    const auto start = juce::jlimit (0, total - 1,
        static_cast<int> (std::floor (safeStart * static_cast<double> (total))));
    const auto end = juce::jlimit (start + 1, total,
        static_cast<int> (std::ceil (safeEnd * static_cast<double> (total))));

    const auto channels = forceMono ? 1 : source->audio.getNumChannels();
    juce::AudioBuffer<float> rendered (channels, end - start);
    if (forceMono)
    {
        rendered.clear();
        const auto gain = 1.0f / static_cast<float> (source->audio.getNumChannels());
        for (int channel = 0; channel < source->audio.getNumChannels(); ++channel)
            rendered.addFrom (0, 0, source->audio, channel, start, end - start, gain);
    }
    else
    {
        for (int channel = 0; channel < channels; ++channel)
            rendered.copyFrom (channel, 0, source->audio, channel, start, end - start);
    }

    juce::WavAudioFormat wav;
    std::unique_ptr<juce::OutputStream> stream (destination.createOutputStream());
    if (stream == nullptr)
        return false;

    const auto safeBitDepth = bitDepth == 16 || bitDepth == 32 ? bitDepth : 24;
    std::unique_ptr<juce::AudioFormatWriter> writer (wav.createWriterFor (
        stream.get(), source->sampleRate, static_cast<unsigned int> (channels),
        safeBitDepth, juce::StringPairArray(), 0));
    if (writer == nullptr)
        return false;

    stream.release(); // Ownership transfers to the writer on successful creation.
    const auto success = writer->writeFromAudioSampleBuffer (rendered, 0, rendered.getNumSamples());
    writer.reset(); // Flush and close before the caller starts OS drag-and-drop.
    return success && destination.existsAsFile() && destination.getSize() > 44;
}

void SampleGrabberAudioProcessor::startPreview (double start01, double end01)
{
    const auto source = getSourceSnapshot();
    if (source == nullptr || source->audio.getNumSamples() <= 0)
        return;

    const auto safeStart = juce::jlimit (0.0, 1.0, start01);
    const auto safeEnd = juce::jlimit (0.0, 1.0, end01);
    if (safeEnd <= safeStart)
        return;

    const auto total = static_cast<double> (source->audio.getNumSamples());
    playbackPosition.store (safeStart * total, std::memory_order_relaxed);
    previewEndPosition.store (safeEnd * total, std::memory_order_relaxed);
    previewing.store (true, std::memory_order_release);
}

void SampleGrabberAudioProcessor::stopPreview()
{
    previewing.store (false, std::memory_order_relaxed);
}

void SampleGrabberAudioProcessor::setSelection (double start01, double end01) noexcept
{
    const auto start = juce::jlimit (0.0, 0.99999, start01);
    const auto end = juce::jlimit (start + 0.00001, 1.0, end01);
    selectionStart.store (start, std::memory_order_relaxed);
    selectionEnd.store (end, std::memory_order_relaxed);
}

double SampleGrabberAudioProcessor::getPlaybackPosition01() const noexcept
{
    const auto source = getSourceSnapshot();
    if (source == nullptr || source->audio.getNumSamples() <= 0)
        return 0.0;
    return juce::jlimit (0.0, 1.0,
        playbackPosition.load (std::memory_order_relaxed)
        / static_cast<double> (source->audio.getNumSamples()));
}

bool SampleGrabberAudioProcessor::hasSourceAudio() const
{
    const auto source = getSourceSnapshot();
    return source != nullptr && source->audio.getNumSamples() > 0;
}

juce::Array<float> SampleGrabberAudioProcessor::getWaveformPeaks (int numberOfPoints) const
{
    juce::Array<float> peaks;
    const auto source = getSourceSnapshot();
    if (source == nullptr || source->waveform.isEmpty() || numberOfPoints <= 0)
        return peaks;

    const auto points = juce::jmin (numberOfPoints, source->waveform.size());
    peaks.ensureStorageAllocated (points);
    for (int point = 0; point < points; ++point)
    {
        const auto start = static_cast<int> ((static_cast<int64_t> (point) * source->waveform.size()) / points);
        const auto end = juce::jmax (start + 1,
            static_cast<int> ((static_cast<int64_t> (point + 1) * source->waveform.size()) / points));
        float peak = 0.0f;
        for (int index = start; index < juce::jmin (end, source->waveform.size()); ++index)
            peak = juce::jmax (peak, source->waveform.getReference (index));
        peaks.add (peak);
    }
    return peaks;
}

juce::String SampleGrabberAudioProcessor::getLoadedFileName() const
{
    const auto source = getSourceSnapshot();
    if (source != nullptr && source->path.isNotEmpty())
        return juce::File (source->path).getFileName();

    return {};
}

juce::String SampleGrabberAudioProcessor::getLoadedFilePath() const
{
    const auto source = getSourceSnapshot();
    return source != nullptr ? source->path : juce::String();
}

double SampleGrabberAudioProcessor::getSourceSampleRate() const noexcept
{
    const auto source = getSourceSnapshot();
    return source != nullptr ? source->sampleRate : 0.0;
}

double SampleGrabberAudioProcessor::getSourceDurationSeconds() const noexcept
{
    const auto source = getSourceSnapshot();
    return source != nullptr && source->sampleRate > 0.0
        ? static_cast<double> (source->audio.getNumSamples()) / source->sampleRate : 0.0;
}

double SampleGrabberAudioProcessor::getSelectionDurationSeconds (double start01, double end01) const noexcept
{
    return getSourceDurationSeconds() * juce::jmax (0.0, end01 - start01);
}

double SampleGrabberAudioProcessor::snapToNearestZeroCrossing (double normalizedPosition, double searchMs) const
{
    const auto source = getSourceSnapshot();
    if (source == nullptr || source->audio.getNumSamples() < 2)
        return juce::jlimit (0.0, 1.0, normalizedPosition);

    const auto total = source->audio.getNumSamples();
    const auto target = juce::jlimit (0, total - 1,
        static_cast<int> (normalizedPosition * static_cast<double> (total)));
    const auto radius = juce::jmax (1, static_cast<int> (source->sampleRate * searchMs / 1000.0));
    const auto first = juce::jmax (1, target - radius);
    const auto last = juce::jmin (total - 1, target + radius);
    auto best = target;
    auto bestDistance = std::numeric_limits<int>::max();

    const auto monoAt = [&] (int index)
    {
        float sum = 0.0f;
        for (int channel = 0; channel < source->audio.getNumChannels(); ++channel)
            sum += source->audio.getSample (channel, index);
        return sum / static_cast<float> (source->audio.getNumChannels());
    };

    for (int index = first; index <= last; ++index)
    {
        const auto previous = monoAt (index - 1);
        const auto current = monoAt (index);
        if ((previous <= 0.0f && current >= 0.0f) || (previous >= 0.0f && current <= 0.0f))
        {
            const auto distance = std::abs (index - target);
            if (distance < bestDistance)
            {
                best = index;
                bestDistance = distance;
            }
        }
    }

    return static_cast<double> (best) / static_cast<double> (total);
}

void SampleGrabberAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    juce::MemoryOutputStream stream (destData, true);
    stream.writeInt (3);
    stream.writeString (getLoadedFilePath());
    stream.writeDouble (getSelectionStart());
    stream.writeDouble (getSelectionEnd());
}

void SampleGrabberAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (data == nullptr || sizeInBytes < 4)
        return;

    juce::MemoryInputStream stream (data, static_cast<size_t> (sizeInBytes), false);
    const auto version = stream.readInt();
    if (version < 1 || version > 3)
        return;

    const auto path = stream.readString();
    auto restoredStart = 0.0;
    auto restoredEnd = 1.0;
    if (version >= 3 && stream.getNumBytesRemaining() >= static_cast<int64_t> (sizeof (double) * 2))
    {
        restoredStart = stream.readDouble();
        restoredEnd = stream.readDouble();
    }
    setSelection (restoredStart, restoredEnd);
    if (path.isEmpty())
        return;

    const juce::File source (path);
    if (source.existsAsFile())
    {
        loadAudioFile (source);
    }
    else
    {
        previewing.store (false, std::memory_order_relaxed);
        std::atomic_store_explicit (&sourceData, std::shared_ptr<const SourceData>{},
                                    std::memory_order_release);
        // Keep the unresolved path in a tiny placeholder so the editor can offer relinking.
        auto missing = std::make_shared<SourceData>();
        missing->path = path;
        std::shared_ptr<const SourceData> immutable = missing;
        std::atomic_store_explicit (&sourceData, std::move (immutable), std::memory_order_release);
    }
}

juce::AudioProcessorEditor* SampleGrabberAudioProcessor::createEditor()
{
    return new SampleGrabberAudioProcessorEditor (*this);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new SampleGrabberAudioProcessor();
}
