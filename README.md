# EWI WAV Loader Synth

A vibe-coded Windows x64 VST3 synthesizer for MIDI wind controllers, ported from the EWI WAV Loader Synth JSFX for REAPER.

**[Download the latest Windows VST3 release](../../releases/latest)** (once a release has been published). Download the Windows x64 ZIP under **Assets**, not the automatically generated source-code ZIP. Extract the entire `EWI WAV Loader Synth.vst3` bundle and copy it to `C:\Program Files\Common Files\VST3\`, then rescan plugins in your DAW.

## Features
- Two oscillators, 7 classic waveforms, 12 embedded single-cycle WAV waveforms and 2 custom User WAV slots (User 1 / User 2 listed first).
- Breath-controlled sound, bite vibrato, pitch bend, legato mono and six-voice polyphony, 10 filter types, filter/amp envelopes, punch, hard sync and morphing.
- Two freely selectable, independent MIDI-controlled effects: chorus, exciter, overdrive, breath noise, phaser, tremolo, wah, flanger, cup mute, flutter tongue, Aye-Aye vowel and Lo-Fi Tape. Each has a response curve, MIDI input ceiling, depth and character control.
- CC 0–119, channel aftertouch, Fixed or Off for each effect; CC2 is the default source. Both slots start Off.
- Separate master stereo hall (0% = off), independent of the internal presets and Randomize.
- Randomize generates playable sounds with distinct FX, no additional oscillator interval/sub-octave and center output volume; Undo restores the previous settings except master reverb.
- 15 mono factory presets with FX off, 8 named user banks with 32 presets each, native bank import/export including the two shared custom WAVs.

## Presets and WAVs
Choose a sound with the preset selector; STORE selects a user-bank slot and NAME renames it. BANK NAME renames a bank. BANKS exports or imports a portable `.ewibank` file without Lua. Import replaces the selected bank; native bank files also replace the two global User WAV slots after confirmation. A legacy JSFX `.ewibank` file created by the earlier Lua helper can be imported (parameter data only; no custom WAVs). Bank files do not change MIDI source assignments or the master reverb when you select a preset. Volume is saved/restored with each user preset. These internal banks are also saved in the plugin state with the DAW project; exporting a bank lets you reuse it in another project.

All 12 standard waves are embedded in the binary; the EWI_Waves folder contains the supplied original WAVs for reference. Import your own single-cycle WAVs in USER WAVES, then select User 1 / User 2 in either oscillator. Empty slots are labelled "empty" and fall back to a sine wave.

## Build
The source requires CMake 3.22+, Visual Studio 2022 C++ tools and JUCE 8.0.6 (CMake retrieves it automatically; or supply local JUCE/). Run the supplied Build_Windows.bat, or use the GitHub Actions workflow **Build Windows VST3**. On a successful build, download the **EWI-WAV-Loader-Synth-Windows-x64-VST3** artifact. Optionally select the `publish_release` checkbox to publish the tested build to GitHub Releases. Version tags are based on CMakeLists.txt and cannot be overwritten by the workflow. The public download filename is the same for every release.

See README_DE.md for detailed German instructions. Source version 0.8.1. The standalone DSP and bank-codec tests passed on Linux; the Windows JUCE wrapper and REAPER integration still require a successful GitHub build and real-world test. This port uses the same plugin identity as earlier versions and migrates older stored slot-Reverb effects to Off; the expanded choice ranges may affect pre-existing host automation. Back up older projects and patches first.
