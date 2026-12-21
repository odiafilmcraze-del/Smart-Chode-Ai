
#include "PluginProcessor.h"
#include "PluginEditor.h"
#include <numeric>
#include <cmath>
#include <vector>
#include <array>

SmartChodeAudioProcessor::SmartChodeAudioProcessor()
#ifndef JucePlugin_PreferredChannelConfigurations
    : AudioProcessor(BusesProperties().withOutput(
        "Output",
        juce::AudioChannelSet::stereo(),
        true))
#endif
{
}

void SmartChodeAudioProcessor::prepareToPlay(double, int) {}

void SmartChodeAudioProcessor::releaseResources() {}

// FIX: Editor implementation
juce::AudioProcessorEditor*
SmartChodeAudioProcessor::createEditor()
{
    return new SmartChodeAudioProcessorEditor(*this);
}

bool SmartChodeAudioProcessor::isBusesLayoutSupported(
    const BusesLayout& layouts) const
{
    return layouts.getMainOutputChannelSet() == juce::AudioChannelSet::mono()
        || layouts.getMainOutputChannelSet() == juce::AudioChannelSet::stereo();
}

juce::String SmartChodeAudioProcessor::noteName(int pc)
{
    static const char* names[] = {
        "C", "C#", "D", "D#", "E", "F",
        "F#", "G", "G#", "A", "A#", "B"
    };

    return names[(pc % 12 + 12) % 12];
}

void SmartChodeAudioProcessor::processBlock(
    juce::AudioBuffer<float>& buffer,
    juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;

    for (int ch = getTotalNumInputChannels();
         ch < getTotalNumOutputChannels(); ++ch)
    {
        buffer.clear(ch, 0, buffer.getNumSamples());
    }

    juce::ignoreUnused(midi);
}

bool SmartChodeAudioProcessor::loadAndAnalyzeVocal(
    const juce::File& file,
    int key,
    bool minor,
    int style,
    int chordComplexity,
    bool melodyMode,
    juce::String& status)
{
    juce::AudioFormatManager manager;
    manager.registerBasicFormats();

    std::unique_ptr<juce::AudioFormatReader> reader(
        manager.createReaderFor(file));

    if (reader == nullptr)
    {
        status = "Could not read this audio file";
        return false;
    }

    const int channels = juce::jmin(2, (int)reader->numChannels);

    const int sampleCount = (int)juce::jmin(
        (juce::int64)reader->lengthInSamples,
        (juce::int64)(reader->sampleRate * 180.0));

    if (sampleCount < 2048)
    {
        status = "Audio is too short";
        return false;
    }

    juce::AudioBuffer<float> audio(channels, sampleCount);

    reader->read(
        &audio, 0, sampleCount, 0, true, channels > 1);

    previewBuffer = audio;
    previewSampleRate = reader->sampleRate;
    previewPosition = 0;
    previewing = false;

    std::vector<int> notes;

    const int window = 4096;
    const int hop = 4096;

    std::vector<float> mono(
        (size_t)sampleCount, 0.0f);

    for (int i = 0; i < sampleCount; ++i)
    {
        float v = 0.0f;

        for (int c = 0; c < channels; ++c)
            v += audio.getSample(c, i);

        mono[(size_t)i] = v / (float)channels;
    }

    for (int start = 0;
         start + window < sampleCount;
         start += hop)
    {
        double energy = 0.0;

        for (int i = 0; i < window; i += 4)
        {
            const float s = mono[(size_t)(start + i)];
            energy += s * s;
        }

        if (energy < 0.002)
            continue;

        int bestLag = 0;
        double bestCorr = 0.0;

        const int minLag =
            (int)(reader->sampleRate / 1000.0);

        const int maxLag =
            (int)(reader->sampleRate / 70.0);

        for (int lag = minLag; lag <= maxLag; ++lag)
        {
            double corr = 0.0;

            for (int i = 0; i < window - lag; i += 8)
            {
                corr += mono[(size_t)(start + i)]
                      * mono[(size_t)(start + i + lag)];
            }

            if (corr > bestCorr)
            {
                bestCorr = corr;
                bestLag = lag;
            }
        }

        if (bestLag > 0)
        {
            const double hz =
                reader->sampleRate / (double)bestLag;

            const int note = (int)std::round(
                69.0 + 12.0 * std::log2(hz / 440.0));

            if (note >= 36 && note <= 96)
                notes.push_back(note);
        }
    }

    selectedKey = key;
    selectedMinor = minor;
    selectedStyle = style;
    selectedComplexity = chordComplexity;
    melodyModeEnabled = melodyMode;

    std::array<int, 12> histogram{};

    for (int n : notes)
        histogram[(size_t)midiNoteToPitchClass(n)]++;

    int detectedKey = key;

    if (std::accumulate(
        histogram.begin(), histogram.end(), 0) > 0)
    {
        int best = -1;

        for (int pc = 0; pc < 12; ++pc)
        {
            if (histogram[(size_t)pc] > best)
            {
                best = histogram[(size_t)pc];
                detectedKey = pc;
            }
        }
    }

    juce::ignoreUnused(detectedKey);

    const double bpm = 120.0;

    buildChordMidi(
        notes,
        melodyMode,
        key,
        minor,
        style,
        chordComplexity,
        bpm);

    detectedInfo =
        "Manual key: " + noteName(key)
        + (minor ? " Minor" : " Major")
        + " | Pitch frames: " + juce::String((int)notes.size())
        + " | Generated: "
        + juce::String((int)generatedMidi.getNumEvents())
        + " MIDI events";

    status = notes.empty()
        ? "Loaded; no clear pitch detected"
        : "Vocal analyzed (basic pitch estimate)";

    return true;
}

void SmartChodeAudioProcessor::buildChordMidi(
    const std::vector<int>& notes,
    bool includeMelody,
    int key,
    bool minor,
    int style,
    int chordComplexity,
    double bpm)
{
    generatedMidi.clear();

    const double beat = 60.0 / bpm;

    const int progressionMajor[4] = { 0, 5, 3, 4 };
    const int progressionMinor[4] = { 0, 5, 3, 6 };

    const int* progression =
        minor ? progressionMinor : progressionMajor;

    const int scaleMajor[7] =
        { 0, 2, 4, 5, 7, 9, 11 };

    const int scaleMinor[7] =
        { 0, 2, 3, 5, 7, 8, 10 };

    const int* degrees =
        minor ? scaleMinor : scaleMajor;

    for (int bar = 0; bar < 4; ++bar)
    {
        const int degree =
            progression[(bar + (style % 2)) % 4];

        const int root =
            key + degrees[degree] + 48;

        const bool isMinor =
            minor
            ? (degree == 0 || degree == 2 || degree == 3)
            : (degree == 2 || degree == 3 || degree == 6);

        std::vector<int> intervals;

        if (degree == 1 && !minor)
            intervals = { 0, 4, 7 };
        else
            intervals = isMinor
                ? std::vector<int>{ 0, 3, 7 }
                : std::vector<int>{ 0, 4, 7 };

        if (chordComplexity > 0)
        {
            const bool dominant =
                (!minor && degree == 4)
                || (minor && degree == 6);

            const bool diminished =
                (!minor && degree == 6);

            if (diminished)
                intervals = { 0, 3, 6, 9 };
            else if (dominant)
                intervals = { 0, 4, 7, 10 };
            else if (isMinor)
                intervals = { 0, 3, 7, 10 };
            else
                intervals = { 0, 4, 7, 11 };

            if (style == 1)
            {
                intervals = isMinor
                    ? std::vector<int>{ 0, 3, 7, 10, 14 }
                    : std::vector<int>{ 0, 4, 7, 11, 14 };
            }
            else if (style == 2)
            {
                intervals.push_back(14);
            }
            else if (style == 3)
            {
                intervals.push_back(17);
            }
        }

        const double start = bar * 4.0 * beat;

        for (int n = 0; n < (int)intervals.size(); ++n)
        {
            const int pitch =
                root + intervals[(size_t)n];

            generatedMidi.addEvent(
                juce::MidiMessage::noteOn(
                    1, pitch, (juce::uint8)88),
                start);

            generatedMidi.addEvent(
                juce::MidiMessage::noteOff(1, pitch),
                start + 3.8 * beat);
        }
    }

    if (includeMelody)
    {
        double time = 0.0;

        for (int n : notes)
        {
            generatedMidi.addEvent(
                juce::MidiMessage::noteOn(
                    2, n, (juce::uint8)82),
                time);

            generatedMidi.addEvent(
                juce::MidiMessage::noteOff(2, n),
                time + 0.45 * beat);

            time += beat * 0.5;
        }
    }

    generatedMidi.updateMatchedPairs();
}

juce::MidiMessageSequence
SmartChodeAudioProcessor::getGeneratedMidi() const
{
    return generatedMidi;
}

juce::String
SmartChodeAudioProcessor::getDetectedInfo() const
{
    return detectedInfo;
}

void SmartChodeAudioProcessor::getStateInformation(
    juce::MemoryBlock& destData)
{
    juce::MemoryOutputStream stream(destData, true);

    stream.writeInt(selectedKey);
    stream.writeBool(selectedMinor);
    stream.writeInt(selectedStyle);
    stream.writeInt(selectedComplexity);
    stream.writeBool(melodyModeEnabled);
}

void SmartChodeAudioProcessor::setStateInformation(
    const void* data,
    int sizeInBytes)
{
    juce::MemoryInputStream stream(
        data, (size_t)sizeInBytes, false);

    selectedKey = stream.readInt();
    selectedMinor = stream.readBool();
    selectedStyle = stream.readInt();
    selectedComplexity = stream.readInt();
    melodyModeEnabled = stream.readBool();
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new SmartChodeAudioProcessor();
}
