#pragma once
#include <JuceHeader.h>
#include "PluginProcessor.h"

class SmartChodeAudioProcessorEditor final : public juce::AudioProcessorEditor,
                                             private juce::FileDragAndDropTarget
{
public:
    explicit SmartChodeAudioProcessorEditor(SmartChodeAudioProcessor&);
    ~SmartChodeAudioProcessorEditor() override = default;
    void paint(juce::Graphics&) override;
    void resized() override;

private:
    SmartChodeAudioProcessor& audioProcessor;
    juce::TextButton chordMode { "Chord Mode" }, melodyMode { "Melody + Chord" };
    juce::TextButton loadButton { "Load Vocal" }, playButton { "Play" };
    juce::TextButton exportButton { "Export MIDI" }, dragButton { "Drag MIDI to DAW" };
    juce::TextButton settingsButton { "Settings" };
    juce::ComboBox keyBox, scaleBox, styleBox, complexityBox;
    juce::Label statusLabel, infoLabel, brandLabel;
    juce::File loadedFile;
    bool melodySelected = false;

    bool isInterestedInFileDrag(const juce::StringArray& files) override;
    void filesDropped(const juce::StringArray& files, int, int) override;
    void loadFile(const juce::File&);
    void exportMidi();
    void configureButton(juce::TextButton&, juce::Colour);
    void updateStatus(const juce::String&);

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(SmartChodeAudioProcessorEditor)
};
