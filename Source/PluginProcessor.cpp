
#include "PluginProcessor.h"
#include "PluginEditor.h"

#include <numeric>
#include <cmath>
#include <algorithm>
#include <array>
#include <vector>

SmartChodeAudioProcessor::SmartChodeAudioProcessor()
#ifndef JucePlugin_PreferredChannelConfigurations
    : AudioProcessor(
        BusesProperties()
            .withOutput(
                "Output",
                juce::AudioChannelSet::stereo(),
                true))
#endif
{
}

void SmartChodeAudioProcessor::prepareToPlay(
    double sampleRate,
    int samplesPerBlock)
{
    juce::ignoreUnused(samplesPerBlock);

    currentSampleRate = sampleRate;

    for (auto& voice : synthVoices)
        voice = SynthVoice{};
}

void SmartChodeAudioProcessor::releaseResources()
{
    for (auto& voice : synthVoices)
        voice = SynthVoice{};
}

bool SmartChodeAudioProcessor::isBusesLayoutSupported(
    const BusesLayout& layouts) const
{
    const auto output = layouts.getMainOutputChannelSet();

    return output == juce::AudioChannelSet::mono()
        || output == juce::AudioChannelSet::stereo();
}

juce::AudioProcessorEditor*
SmartChodeAudioProcessor::createEditor()
{
    return new SmartChodeAudioProcessorEditor(*this);
}

// =====================================================
// AUDIO + MIDI PROCESSING
// =====================================================

void SmartChodeAudioProcessor::processBlock(
    juce::AudioBuffer<float>& buffer,
    juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;

    buffer.clear();

    if (currentSampleRate <= 0.0)
        return;

    juce::MidiBuffer::Iterator iterator(midi);

    juce::MidiMessage message;
    int eventPosition = 0;

    bool hasEvent =
        iterator.getNextEvent(message, eventPosition);

    const int numSamples = buffer.getNumSamples();

    const float attackRate =
        1.0f / (float)(currentSampleRate * 0.01);

    const float releaseRate =
        1.0f / (float)(currentSampleRate * 0.25);

    for (int sample = 0; sample < numSamples; ++sample)
    {
        // Handle MIDI events at the correct sample position
        while (hasEvent && eventPosition <= sample)
        {
            if (message.isNoteOn())
            {
                const int note = message.getNoteNumber();

                SynthVoice* selectedVoice = nullptr;

                // Find an unused voice
                for (auto& voice : synthVoices)
                {
                    if (!voice.active)
                    {
                        selectedVoice = &voice;
                        break;
                    }
                }

                // Voice stealing if all voices are busy
                if (selectedVoice == nullptr)
                    selectedVoice = &synthVoices[0];

                selectedVoice->active = true;
                selectedVoice->releasing = false;
                selectedVoice->note = note;
                selectedVoice->phase = 0.0;

                selectedVoice->frequency =
                    juce::MidiMessage::getMidiNoteInHertz(note);

                selectedVoice->velocity =
                    message.getFloatVelocity();

                selectedVoice->envelope = 0.0f;
            }
            else if (message.isNoteOff())
            {
                const int note = message.getNoteNumber();

                for (auto& voice : synthVoices)
                {
                    if (voice.active && voice.note == note)
                        voice.releasing = true;
                }
            }
            else if (message.isAllNotesOff()
                     || message.isAllSoundOff())
            {
                for (auto& voice : synthVoices)
                    voice.releasing = true;
            }

            hasEvent =
                iterator.getNextEvent(message, eventPosition);
        }

        float output = 0.0f;

        // Render all active voices
        for (auto& voice : synthVoices)
        {
            if (!voice.active)
                continue;

            // Attack envelope
            if (!voice.releasing)
            {
                voice.envelope = juce::jmin(
                    1.0f,
                    voice.envelope + attackRate);
            }
            else
            {
                // Release envelope
                voice.envelope -= releaseRate;

                if (voice.envelope <= 0.0f)
                {
                    voice = SynthVoice{};
                    continue;
                }
            }

            const double increment =
                juce::MathConstants<double>::twoPi
                * voice.frequency / currentSampleRate;

            voice.phase += increment;

            if (voice.phase >=
                juce::MathConstants<double>::twoPi)
            {
                voice.phase -=
                    juce::MathConstants<double>::twoPi;
            }

            // Sine wave oscillator
            const float sound =
                (float)std::sin(voice.phase);

            output += sound
                * voice.envelope
                * voice.velocity
                * 0.18f;
        }

        output = juce::jlimit(-0.95f, 0.95f, output);

        // Stereo / mono output
        for (int channel = 0;
             channel < buffer.getNumChannels();
             ++channel)
        {
            buffer.setSample(channel, sample, output);
        }
    }

    // This is a synthesizer, not a MIDI output effect.
    midi.clear();
}

// =====================================================
// NOTE NAMES
// =====================================================

juce::String SmartChodeAudioProcessor::noteName(int pc)
{
    static const char* names[] =
    {
        "C", "C#", "D", "D#", "E", "F",
        "F#", "G", "G#", "A", "A#", "B"
    };

    return names[(pc % 12 + 12) % 12];
}

// =====================================================
// VOCAL ANALYSIS
// =====================================================

bool SmartChodeAudioProcessor::loadAndAnalyzeVocal(
    const juce::File& file,
    int key,
    bool minor,
    int style,
    int chordComplexity,
    bool melodyMode,
    juce::String& status)
{
    if (!file.existsAsFile())
    {
        status = "Audio file does not exist";
        return false;
    }

    juce::AudioFormatManager manager;
    manager.registerBasicFormats();

    std::unique_ptr<juce::AudioFormatReader> reader(
        manager.createReaderFor(file));

    if (reader == nullptr)
    {
        status = "Could not read this audio file";
        return false;
    }

    const int channels =
        juce::jmin(2, (int)reader->numChannels);

    const int sampleCount = (int)juce::jmin(
        (juce::int64)reader->lengthInSamples,
        (juce::int64)(reader->sampleRate * 180.0));

    if (sampleCount < 2048)
    {
        status = "Audio is too short";
        return false;
    }

    juce::AudioBuffer<float> audio(channels, sampleCount);

    audio.clear();

    if (!reader->read(
            &audio,
            0,
            sampleCount,
            0,
            true,
            channels > 1))
    {
        status = "Could not decode audio file";
        return false;
    }

    previewBuffer.makeCopyOf(audio);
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
        float value = 0.0f;

        for (int c = 0; c < channels; ++c)
            value += audio.getSample(c, i);

        mono[(size_t)i] = value / (float)channels;
    }

    const int minLag = juce::jmax(
        1, (int)(reader->sampleRate / 1000.0));

    const int maxLag = juce::jmin(
        window - 1,
        (int)(reader->sampleRate / 70.0));

    for (int start = 0;
         start + window <= sampleCount;
         start += hop)
    {
        double energy = 0.0;

        for (int i = 0; i < window; i += 4)
        {
            const float value =
                mono[(size_t)(start + i)];

            energy += value * value;
        }

        if (energy < 0.002)
            continue;

        int bestLag = 0;
        double bestCorr = 0.0;

        for (int lag = minLag;
             lag <= maxLag;
             ++lag)
        {
            double correlation = 0.0;

            for (int i = 0;
                 i < window - lag;
                 i += 8)
            {
                correlation +=
                    mono[(size_t)(start + i)]
                    * mono[(size_t)(start + i + lag)];
            }

            if (correlation > bestCorr)
            {
                bestCorr = correlation;
                bestLag = lag;
            }
        }

        if (bestLag > 0)
        {
            const double hz =
                reader->sampleRate / (double)bestLag;

            if (hz > 0.0)
            {
                const int note = (int)std::round(
                    69.0 + 12.0 * std::log2(hz / 440.0));

                if (note >= 36 && note <= 96)
                    notes.push_back(note);
            }
        }
    }

    selectedKey = juce::jlimit(0, 11, key);
    selectedMinor = minor;
    selectedStyle = juce::jlimit(0, 3, style);
    selectedComplexity = juce::jlimit(
        0, 1, chordComplexity);

    melodyModeEnabled = melodyMode;

    std::array<int, 12> histogram{};

    for (int note : notes)
        histogram[(size_t)midiNoteToPitchClass(note)]++;

    int detectedKey = selectedKey;
    int bestCount = -1;

    for (int pc = 0; pc < 12; ++pc)
    {
        if (histogram[(size_t)pc] > bestCount)
        {
            bestCount = histogram[(size_t)pc];
            detectedKey = pc;
        }
    }

    buildChordMidi(
        notes,
        melodyMode,
        selectedKey,
        selectedMinor,
        selectedStyle,
        selectedComplexity,
        120.0);

    detectedInfo =
        "Manual key: " + noteName(selectedKey)
        + (selectedMinor ? " Minor" : " Major")
        + " | Estimated key: " + noteName(detectedKey)
        + " | Pitch frames: " + juce::String((int)notes.size())
        + " | Generated MIDI events: "
        + juce::String((int)generatedMidi.getNumEvents());

    status = notes.empty()
        ? "Loaded; no clear pitch detected"
        : "Vocal analysis completed";

    return true;
}

// =====================================================
// CHORD AND MELODY MIDI GENERATION
// =====================================================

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

    bpm = juce::jlimit(40.0, 240.0, bpm);

    key = juce::jlimit(0, 11, key);
    style = juce::jlimit(0, 3, style);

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
            : (degree == 1 || degree == 2 || degree == 5);

        std::vector<int> intervals;

        if (isMinor)
            intervals = { 0, 3, 7 };
        else
            intervals = { 0, 4, 7 };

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
                intervals.push_back(14);
            else if (style == 2)
                intervals.push_back(14);
            else if (style == 3)
                intervals.push_back(17);
        }

        const double start = bar * 4.0 * beat;
        const double end = start + 3.8 * beat;

        for (int interval : intervals)
        {
            const int pitch =
                juce::jlimit(0, 127, root + interval);

            generatedMidi.addEvent(
                juce::MidiMessage::noteOn(
                    1, pitch, (juce::uint8)88),
                start);

            generatedMidi.addEvent(
                juce::MidiMessage::noteOff(1, pitch),
                end);
        }
    }

    if (includeMelody)
    {
        double time = 0.0;

        for (int note : notes)
        {
            const int pitch =
                juce::jlimit(0, 127, note);

            generatedMidi.addEvent(
                juce::MidiMessage::noteOn(
                    2, pitch, (juce::uint8)82),
                time);

            generatedMidi.addEvent(
                juce::MidiMessage::noteOff(2, pitch),
                time + 0.45 * beat);

            time += beat * 0.5;
        }
    }

    generatedMidi.updateMatchedPairs();
}

// =====================================================
// GETTERS
// =====================================================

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

// =====================================================
// SAVE PLUGIN SETTINGS
// =====================================================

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
    if (data == nullptr || sizeInBytes < 14)
        return;

    juce::MemoryInputStream stream(
        data,
        (size_t)sizeInBytes,
        false);

    selectedKey = juce::jlimit(0, 11, stream.readInt());
    selectedMinor = stream.readBool();
    selectedStyle = juce::jlimit(0, 3, stream.readInt());
    selectedComplexity = juce::jlimit(0, 1, stream.readInt());
    melodyModeEnabled = stream.readBool();
}

// =====================================================
// JUCE PLUGIN ENTRY POINT
// =====================================================

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new SmartChodeAudioProcessor();
}
