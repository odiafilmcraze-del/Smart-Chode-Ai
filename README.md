# Smart Chode (JUCE VST3 project)

Windows x64 VST3 source project using JUCE 8.0.6. Standalone is not built.

## Build

GitHub Actions runs CMake on Windows 2022 and builds the `SmartChode_VST3` target.
The VST3 artifact is uploaded as `Smart-Chode-Windows-x64-VST3`.

## Current implemented workflow

- Load a supported audio file (WAV, AIFF; MP3 depends on JUCE's available format support).
- Select a musical key, Major/Minor scale, chord style, and Basic/Advanced voicing.
- Run a lightweight monophonic pitch estimate and generate a scale-based MIDI chord progression.
- In Melody + Chord mode, include the estimated vocal pitch sequence in the exported MIDI.
- Export the generated MIDI file.

## Important limitations

This is a prototype, not a guaranteed professional vocal transcription or harmony engine. Pitch estimation can be inaccurate on polyphonic mixes, noisy recordings, breathy vocals, vibrato, or overlapping instruments. Chord progression generation is scale-based and does not yet perform robust musical phrase/chord-fit analysis. The current `Drag MIDI to DAW` control opens the MIDI export dialog; it does not implement native external drag-and-drop. The plugin does not promise real-time MIDI output to the DAW.

A successful CI compile confirms compilation only; test the VST3 in the intended host and emulator separately.
