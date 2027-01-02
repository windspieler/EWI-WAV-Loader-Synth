# EWI WAV Loader Synth (Meister Wind) 0.9.2

Brand update based on 0.9.1; existing plugin ID, user bank path and DSP preserved.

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
- 32 mono factory presets with FX off, all 12 standard waves represented, a separate permanent **Meister Wind 1** bank of 32 user-created sounds, and 8 named user banks with 32 presets each, automatic disk memory and common JSFX/VST3 bank exchange. The preset bar is at the top.

## Presets and WAVs
Choose a sound with the top preset selector: Factory presets (32), Meister Wind 1 (32), or User presets (8 × 32). Meister Wind 1 preserves the author's patch names, order, effects, curves, caps and volumes. Three oscillator references to empty custom WAV slots are represented by their equivalent Sine fallback, so the bank does not depend on external WAV files. The bank is embedded in the instrument, not placed in the user library. An optional copy is included in Presets/Meister Wind 1.ewibank for editing in a user bank. Existing user slots remain unchanged; older selected preset indices are migrated.

STORE selects a user-bank slot and NAME renames it. BANK NAME renames a bank. BANKS > Export bank (JSFX / VST3) creates the shared `.ewibank` format; both versions can read it (JSFX uses the included EWI_Bank_IO.lua helper). The shared format contains parameters, not custom WAV audio; names are portable ASCII. Use Export bank + custom WAVs (VST3 only) for a native backup including both custom User WAV slots. Import replaces all 32 slots of the selected bank; native VST3 imports also replace the two global User WAV slots. Master reverb and MIDI source assignments stay global when selecting a preset. Volume is saved/restored with each user preset.

VST3 saves user bank edits automatically to per-user application data (EWI Instruments/EWI WAV Loader Synth/User Banks). A new instance reads these banks when its editor opens; menus refresh the shared bank memory. Old project-only slots are recovered into vacant memory slots on first opening; existing global entries take priority over conflicting project entries. Keep a project backup and exported banks. User WAV audio is still project-specific, or can be backed up with the native WAV-inclusive export. The JSFX has shared session memory, and automatic disk persistence when its updated Lua helper is running. The two versions use separate internal libraries; exchange banks manually using the common format. They have separate DSP implementations, so patches may not sound perfectly identical.

All 12 standard waves are embedded in the binary; the EWI_Waves folder contains the supplied original WAVs for reference. Import your own single-cycle WAVs in USER WAVES, then select User 1 / User 2 in either oscillator. Empty slots are labelled "empty" and fall back to a sine wave.

## Build
The source requires CMake 3.22+, Visual Studio 2022 C++ tools and JUCE 8.0.6 (CMake retrieves it automatically; or supply local JUCE/). Run the supplied Build_Windows.bat, or use the GitHub Actions workflow **Build Windows VST3**. On a successful build, download the **EWI-WAV-Loader-Synth-Windows-x64-VST3** artifact. Optionally select the `publish_release` checkbox to publish the tested build to GitHub Releases. Version tags are based on CMakeLists.txt and cannot be overwritten by the workflow. The public download filename is the same for every release.

See README_DE.md for detailed German instructions. Source version 0.9.2. The standalone DSP and bank-codec tests passed on Linux; the Windows JUCE wrapper and REAPER integration still require a successful GitHub build and real-world test. This port uses the same plugin identity as earlier versions and migrates older stored slot-Reverb effects to Off; the expanded choice ranges may affect pre-existing host automation. Back up older projects and patches first.
