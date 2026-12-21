
#include "PluginEditor.h"
#include <memory>

SmartChodeAudioProcessorEditor::SmartChodeAudioProcessorEditor(
    SmartChodeAudioProcessor& p)
    : juce::AudioProcessorEditor(&p),
      audioProcessor(p)
{
    setSize(900, 500);
    setResizable(true, true);
    setResizeLimits(720, 400, 1200, 700);

    configureButton(chordMode, juce::Colour(0xff168bff));
    configureButton(melodyMode, juce::Colour(0xff26364d));
    configureButton(loadButton, juce::Colour(0xff26364d));
    configureButton(playButton, juce::Colour(0xff087df0));
    configureButton(exportButton, juce::Colour(0xff26364d));
    configureButton(dragButton, juce::Colour(0xff26364d));
    configureButton(settingsButton, juce::Colour(0xff26364d));

    const char* names[] = {
        "C", "C#", "D", "D#", "E", "F",
        "F#", "G", "G#", "A", "A#", "B"
    };

    for (int i = 0; i < 12; ++i)
        keyBox.addItem(names[i], i + 1);

    keyBox.setSelectedId(1);

    scaleBox.addItem("Major", 1);
    scaleBox.addItem("Minor", 2);
    scaleBox.setSelectedId(1);

    styleBox.addItem("Pop", 1);
    styleBox.addItem("Sad", 2);
    styleBox.addItem("Romantic", 3);
    styleBox.addItem("Cinematic", 4);
    styleBox.setSelectedId(1);

    complexityBox.addItem("Basic", 1);
    complexityBox.addItem("Advanced", 2);
    complexityBox.setSelectedId(2);

    keyBox.setColour(
        juce::ComboBox::backgroundColourId,
        juce::Colour(0xff172438));

    scaleBox.setColour(
        juce::ComboBox::backgroundColourId,
        juce::Colour(0xff172438));

    styleBox.setColour(
        juce::ComboBox::backgroundColourId,
        juce::Colour(0xff172438));

    complexityBox.setColour(
        juce::ComboBox::backgroundColourId,
        juce::Colour(0xff172438));

    statusLabel.setText(
        "Ready - Load a vocal file and press Play",
        juce::dontSendNotification);

    statusLabel.setColour(
        juce::Label::textColourId,
        juce::Colour(0xff35e477));

    infoLabel.setText(
        "No vocal loaded",
        juce::dontSendNotification);

    infoLabel.setColour(
        juce::Label::textColourId,
        juce::Colours::lightgrey);

    brandLabel.setText(
        "Powered by Smart Chode",
        juce::dontSendNotification);

    brandLabel.setColour(
        juce::Label::textColourId,
        juce::Colour(0xff35cfff));

    addAndMakeVisible(chordMode);
    addAndMakeVisible(melodyMode);
    addAndMakeVisible(loadButton);
    addAndMakeVisible(playButton);
    addAndMakeVisible(exportButton);
    addAndMakeVisible(dragButton);
    addAndMakeVisible(settingsButton);

    addAndMakeVisible(keyBox);
    addAndMakeVisible(scaleBox);
    addAndMakeVisible(styleBox);
    addAndMakeVisible(complexityBox);

    addAndMakeVisible(statusLabel);
    addAndMakeVisible(infoLabel);
    addAndMakeVisible(brandLabel);

    chordMode.onClick = [this]()
    {
        melodySelected = false;
        audioProcessor.setMode(false);
        repaint();
    };

    melodyMode.onClick = [this]()
    {
        melodySelected = true;
        audioProcessor.setMode(true);
        repaint();
    };

    loadButton.onClick = [this]()
    {
        auto chooser = std::make_shared<juce::FileChooser>(
            "Choose a vocal file",
            juce::File{},
            "*.wav;*.mp3;*.aif;*.aiff");

        chooser->launchAsync(
            juce::FileBrowserComponent::openMode
            | juce::FileBrowserComponent::canSelectFiles,

            [this, chooser](const juce::FileChooser& fc)
            {
                const auto file = fc.getResult();

                if (file.existsAsFile())
                    loadFile(file);
            });
    };

    playButton.onClick = [this]()
    {
        if (!loadedFile.existsAsFile())
        {
            updateStatus("Please load a vocal file first");
            return;
        }

        juce::String message;

        const bool ok = audioProcessor.loadAndAnalyzeVocal(
            loadedFile,
            keyBox.getSelectedId() - 1,
            scaleBox.getSelectedId() == 2,
            styleBox.getSelectedId() - 1,
            complexityBox.getSelectedId() - 1,
            melodySelected,
            message);

        updateStatus(
            ok ? message : "Analysis failed: " + message);

        infoLabel.setText(
            audioProcessor.getDetectedInfo(),
            juce::dontSendNotification);
    };

    exportButton.onClick = [this]()
    {
        exportMidi();
    };

    dragButton.onClick = [this]()
    {
        exportMidi();
    };

    settingsButton.onClick = [this]()
    {
        updateStatus(
            "Settings: choose Key, Scale and Chord Style above");
    };
}

void SmartChodeAudioProcessorEditor::configureButton(
    juce::TextButton& b,
    juce::Colour colour)
{
    b.setColour(
        juce::TextButton::buttonColourId,
        colour);

    b.setColour(
        juce::TextButton::textColourOffId,
        juce::Colours::white);

    b.setColour(
        juce::TextButton::textColourOnId,
        juce::Colours::white);

    b.setClickingTogglesState(false);
}

void SmartChodeAudioProcessorEditor::paint(
    juce::Graphics& g)
{
    g.fillAll(juce::Colour(0xff111a28));

    g.setColour(juce::Colour(0xff26364d));

    g.drawRoundedRectangle(
        getLocalBounds().toFloat().reduced(8.0f),
        14.0f,
        2.0f);

    g.setColour(juce::Colours::white);

    g.setFont(juce::Font(
        juce::FontOptions(27.0f, juce::Font::bold)));

    g.drawText(
        "Smart Chode",
        24, 12, 320, 42,
        juce::Justification::centredLeft);

    g.setColour(juce::Colour(0xff42cfff));

    g.setFont(juce::Font(juce::FontOptions(13.0f)));

    g.drawText(
        "Smart Chord & Melody Generator",
        350, 22, 350, 28,
        juce::Justification::centredLeft);

    g.setColour(juce::Colour(0xff26364d));

    g.drawRoundedRectangle(
        18.0f, 72.0f,
        (float)getWidth() - 36.0f,
        120.0f, 12.0f, 1.5f);

    g.drawRoundedRectangle(
        18.0f, 205.0f,
        (float)getWidth() - 36.0f,
        95.0f, 12.0f, 1.5f);

    const int x0 = 25;
    const int y0 = 315;
    const int h = juce::jmax(40, getHeight() - 385);
    const int count = 28;

    const float keyW =
        (float)(getWidth() - 50) / (float)count;

    for (int i = 0; i < count; ++i)
    {
        auto r = juce::Rectangle<float>(
            (float)x0 + i * keyW,
            (float)y0,
            keyW - 1.0f,
            (float)h);

        g.setColour(juce::Colours::white);
        g.fillRoundedRectangle(r, 3.0f);

        g.setColour(juce::Colour(0xff111111));
        g.drawRoundedRectangle(r, 3.0f, 1.0f);

        const int pc = i % 7;

        if (pc == 0 || pc == 1 || pc == 3
            || pc == 4 || pc == 5)
        {
            g.setColour(juce::Colour(0xff10141b));

            g.fillRoundedRectangle(
                r.withWidth(keyW * 0.52f)
                 .withHeight((float)h * 0.58f)
                 .translated(keyW * 0.72f, 0.0f),
                2.0f);
        }
    }

    g.setColour(juce::Colour(0xff26364d));

    g.drawLine(
        20.0f,
        (float)getHeight() - 42.0f,
        (float)getWidth() - 20.0f,
        (float)getHeight() - 42.0f,
        1.0f);
}

void SmartChodeAudioProcessorEditor::resized()
{
    const int w = getWidth();

    chordMode.setBounds(20, 70, 220, 42);
    melodyMode.setBounds(246, 70, 250, 42);

    loadButton.setBounds(28, 130, 205, 48);

    keyBox.setBounds(300, 145, 90, 30);
    scaleBox.setBounds(465, 145, 115, 30);
    styleBox.setBounds(650, 145, 120, 30);
    complexityBox.setBounds(780, 145, 95, 30);

    playButton.setBounds(350, 225, 170, 54);

    statusLabel.setBounds(38, 225, 290, 28);
    infoLabel.setBounds(38, 255, w - 76, 25);

    exportButton.setBounds(545, 230, 145, 44);
    dragButton.setBounds(700, 230, 155, 44);

    settingsButton.setBounds(
        w - 130, getHeight() - 38, 110, 28);

    brandLabel.setBounds(
        25, getHeight() - 38, 280, 28);
}

bool SmartChodeAudioProcessorEditor::isInterestedInFileDrag(
    const juce::StringArray& files)
{
    for (const auto& f : files)
    {
        if (juce::File(f).hasFileExtension(
            "wav;mp3;aif;aiff"))
            return true;
    }

    return false;
}

void SmartChodeAudioProcessorEditor::filesDropped(
    const juce::StringArray& files,
    int,
    int)
{
    if (!files.isEmpty())
        loadFile(juce::File(files[0]));
}

void SmartChodeAudioProcessorEditor::loadFile(
    const juce::File& file)
{
    loadedFile = file;

    updateStatus(
        "Loaded: " + file.getFileName()
        + " - press Play to analyze");

    infoLabel.setText(
        "Vocal file ready for analysis",
        juce::dontSendNotification);
}

void SmartChodeAudioProcessorEditor::updateStatus(
    const juce::String& text)
{
    statusLabel.setText(
        text,
        juce::dontSendNotification);
}

void SmartChodeAudioProcessorEditor::exportMidi()
{
    const auto sequence = audioProcessor.getGeneratedMidi();

    if (sequence.getNumEvents() == 0)
    {
        updateStatus(
            "Analyze a vocal first, then export MIDI");
        return;
    }

    auto chooser = std::make_shared<juce::FileChooser>(
        "Save MIDI file",
        juce::File::getSpecialLocation(
            juce::File::userDocumentsDirectory)
            .getChildFile("SmartChode.mid"),
        "*.mid");

    chooser->launchAsync(
        juce::FileBrowserComponent::saveMode
        | juce::FileBrowserComponent::canSelectFiles,

        [this, chooser](const juce::FileChooser& fc)
        {
            auto file = fc.getResult();

            if (file == juce::File{})
                return;

            file = file.withFileExtension(".mid");

            juce::MidiFile midi;
            midi.setTicksPerQuarterNote(960);
            midi.addTrack(audioProcessor.getGeneratedMidi());

            juce::FileOutputStream stream(file);

            if (stream.openedOk() && midi.writeTo(stream))
            {
                updateStatus(
                    "MIDI exported: " + file.getFileName());
            }
            else
            {
                updateStatus("Could not save MIDI file");
            }
        });
}
