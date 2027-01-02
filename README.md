# Meister Wind Plugins
**Free, community-developed VST3 plugins for MIDI wind controllers.** Vibe-coded originals, intended for expressive playing with EWI, Clarii and similar instruments. Feedback, bug reports and pull requests are welcome.

## Downloads (Windows x64)
**[All three plugins – latest GitHub Release](https://github.com/windspieler/Meister-Wind-Plugins/releases/latest)**

Select the combined ZIP, or individual plugin ZIPs, under Assets. The release includes the matching complete source archive (including the pinned JUCE 8.0.6 source), checksums and GUI previews. Suite releases are published only after CI tests and an isolated ClamAV scan. The plugins are unsigned; a negative scan is not a security guarantee. A real REAPER/Windows hardware playing test is still needed.

| Instrument / effect | Current suite source | Details |
| --- | --- | --- |
| EWI WAV Loader Synth (Meister Wind) | 0.9.2 | [Manual](README_WAV_LOADER.md) / [Deutsch](README_DE.md) |
| Meister Wind Synth (formerly AeroHarmonic) | 0.4.0 | [Source and manual](MeisterWindSynth/) |
| Breath Controlled FX | 0.2.0 | [Source and manual](BreathControlledFX/) |

Suite 1.1.0 introduces a redesigned Shimmer, tempo-synced delay, switchable reverb/delay routing, drive and final dynamics, and 32 new Meister Wind Synth factory sounds. See the latest release for verified binaries.

### Installation
Close REAPER. Extract complete .vst3 folders to your VST3 path (typically C:/Program Files/Common Files/VST3). Remove or move older duplicate bundles out of scanned paths, including AeroHarmonic.vst3; back up projects and user banks first. Rescan VST3 plugins. The two synths load on instrument tracks, Breath Controlled FX after an instrument or audio input with MIDI routed to it. CC2 is the default breath source. Begin at a low monitoring level.

### Build from source
Windows x64, CMake 3.22+, Visual Studio 2022 or newer with C++ desktop tooling. Use the source archive or clone this repository. For the archive, the JUCE checkout is in JUCE/. The GitHub workflow defines the exact versions, commands and tests. The projects are independent.

```powershell
cmake -S . -B build-wav -A x64
cmake --build build-wav --config Release --parallel 2
ctest --test-dir build-wav -C Release --output-on-failure
cmake -S MeisterWindSynth -B build-synth -A x64
cmake --build build-synth --config Release --parallel 2
ctest --test-dir build-synth -C Release --output-on-failure
cmake -S BreathControlledFX -B build-fx -A x64
cmake --build build-fx --config Release --parallel 2
ctest --test-dir build-fx -C Release --output-on-failure
```

### Licensing and contributions
The three active VST3 projects, including their build scripts, authored artwork and preset data, are offered under **AGPL-3.0-only**, see [LICENSE](LICENSE). JUCE is used under its AGPLv3 option; its own license and third-party notices apply. Historical JSFX files in Original/ are retained for reference and are outside the scope of this new VST3 license declaration. Contributions to the active plugins must be compatible with AGPLv3 and may be submitted by pull request. Please include REAPER/DAW version, plugin version and steps to reproduce when reporting bugs. Do not include private presets, audio or credentials in issue reports.
