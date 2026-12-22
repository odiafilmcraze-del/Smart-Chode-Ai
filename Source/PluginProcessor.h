
#pragma once

#include <JuceHeader.h>
#include <array>
#include <vector>

class SmartChodeAudioProcessor final : public juce::AudioProcessor
{
public:
    SmartChodeAudioProcessor();
    ~SmartChodeAudioProcessor() override = default;

    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;

    bool isBusesLayoutSupported(const BusesLayout& layouts) const override;

    void processBlock(
        juce::AudioBuffer<float>& buffer,
        juce::MidiBuffer& midi) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override
    {
        return JucePlugin_Name;
    }

    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }

    double getTailLengthSeconds() const override { return 1.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }

    void setCurrentProgram(int) override {}

    const juce::String getProgramName(int) override
    {
        return {};
    }

    void changeProgramName(int, const juce::String&) override {}

    void getStateInformation(juce::MemoryBlock& destData) override;
    void setStateInformation(const void* data, int sizeInBytes) override;

    bool loadAndAnalyzeVocal(
        const juce::File& file,
        int key,
        bool minor,
        int style,
        int chordComplexity,
        bool melodyMode,
        juce::String& status);

    juce::MidiMessageSequence getGeneratedMidi() const;
    juce::String getDetectedInfo() const;

    void setMode(bool melodyMode)
    {
        melodyModeEnabled = melodyMode;
    }

    bool isMelodyMode() const
    {
        return melodyModeEnabled;
    }

    void setManualScale(int newKey, bool newMinor)
    {
        selectedKey = juce::jlimit(0, 11, newKey);
        selectedMinor = newMinor;
    }

    void setStyle(int s)
    {
        selectedStyle = juce::jlimit(0, 3, s);
    }

private:

    // Basic polyphonic synthesizer voice
    struct SynthVoice
    {
        bool active = false;
        bool releasing = false;

        int note = -1;

        double phase = 0.0;
        double frequency = 440.0;

        float envelope = 0.0f;
        float velocity = 0.0f;
    };

    std::array<SynthVoice, 32> synthVoices;

    double currentSampleRate = 44100.0;

    // MIDI generation
    juce::MidiMessageSequence generatedMidi;

    juce::String detectedInfo =
        "Load a vocal file and press Analyze";

    bool melodyModeEnabled = false;

    int selectedKey = 0;
    bool selectedMinor = false;
    int selectedStyle = 0;
    int selectedComplexity = 1;

    // Vocal preview data
    juce::AudioBuffer<float> previewBuffer;

    double previewSampleRate = 44100.0;

    int previewPosition = 0;
    bool previewing = false;

    static int midiNoteToPitchClass(int note)
    {
        return (note % 12 + 12) % 12;
    }

    static juce::String noteName(int pc);

    void buildChordMidi(
        const std::vector<int>& detectedNotes,
        bool includeMelody,
        int key,
        bool minor,
        int style,
        int chordComplexity,
        double bpm);

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(
        SmartChodeAudioProcessor)
};
