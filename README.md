# Smart Chode (JUCE project)

This is a lightweight JUCE source project that builds a VST3 and Standalone target.

## Important limitations
- The current analyzer uses a simple monophonic autocorrelation pitch estimate. It is not a trained AI model, does not separate vocals from instruments, and cannot promise 100% accuracy.
- Chord generation includes a scale-based progression with Basic triads or Advanced seventh/extension voicings. It remains a prototype, not a production-grade vocal-harmony engine.
- “Drag MIDI to DAW” currently opens the MIDI export dialog. Native file drag-out is not implemented in this version.
- The piano graphic is a visual keyboard; it is not yet an interactive piano instrument.
- MP3 support depends on JUCE/platform codec availability. WAV is the safest input format.

## Build on Windows
1. Install Visual Studio 2022 with **Desktop development with C++**.
2. Install CMake 3.22+ and Git.
3. Open a Developer PowerShell in this folder:
   ```powershell
   cmake -B build -S . -G "Visual Studio 17 2022" -A x64
   cmake --build build --config Release --target SmartChode_VST3 SmartChode_Standalone
   ```
4. Build output is under `build/SmartChode_artefacts/Release/`.

JUCE 8.0.6 is fetched by CMake during configure, so the first build needs an internet connection.

## Features in this prototype
- VST3 and Standalone build targets
- Vocal file picker and drag-in audio file loading
- Manual key, major/minor scale, chord style, and Basic/Advanced chord selectors
- Advanced chord colors include major7, minor7, dominant7, diminished7/half-diminished, add9 and 11th-style extensions
- Basic pitch analysis
- Chord MIDI generation and MIDI export
- Two mode buttons
