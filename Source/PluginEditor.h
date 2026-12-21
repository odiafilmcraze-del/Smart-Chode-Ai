
#pragma once

#include <JuceHeader.h>
#include "PluginProcessor.h"

class SmartChodeAudioProcessorEditor final
    : public juce::AudioProcessorEditor,
      private juce::FileDragAndDropTarget
{
public:

    explicit SmartChodeAudioProcessorEditor(
        SmartChodeAudioProcessor& processor);

    ~SmartChodeAudioProcessorEditor() override = default;

    void paint(juce::Graphics& g) override;

    void resized() override;

private:

    SmartChodeAudioProcessor& audioProcessor;

    juce::TextButton chordMode { "Chord Mode" };
    juce::TextButton melodyMode { "Melody + Chord" };

    juce::TextButton loadButton { "Load Vocal" };
    juce::TextButton playButton { "Play" };

    juce::TextButton exportButton { "Export MIDI" };
    juce::TextButton dragButton { "Drag MIDI to DAW" };

    juce::TextButton settingsButton { "Settings" };

    juce::ComboBox keyBox;
    juce::ComboBox scaleBox;
    juce::ComboBox styleBox;
    juce::ComboBox complexityBox;

    juce::Label statusLabel;
    juce::Label infoLabel;
    juce::Label brandLabel;

    juce::File loadedFile;

    bool melodySelected = false;

    bool isInterestedInFileDrag(
        const juce::StringArray& files) override;

    void filesDropped(
        const juce::StringArray& files,
        int x,
        int y) override;

    void loadFile(const juce::File& file);

    void exportMidi();

    void configureButton(
        juce::TextButton& button,
        juce::Colour colour);

    void updateStatus(const juce::String& message);

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(
        SmartChodeAudioProcessorEditor)
};
