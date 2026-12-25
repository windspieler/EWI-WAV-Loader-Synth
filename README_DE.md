# EWI WAV Loader Synth – native VST3-Portierung
Entwicklungsstand: 0.1.0 / Portierung des eigenen JSFX-Synthesizers v3.

**Wichtig: Dies ist ein vollständiges Quellcode-Projekt, noch keine installierbare .vst3-Datei.**
Der eigenständige C++-DSP-Kern wurde mit GCC auf Linux kompiliert und getestet. Der JUCE-/VST3-Wrapper und die Oberfläche konnten in dieser Umgebung nicht kompiliert oder in REAPER geprüft werden. Der erste Windows-Build und ein Praxisvergleich mit dem JSFX sind deshalb noch erforderlich. Die Portierung ist nicht bitidentisch (u. a. anderer Zufallszahlengenerator und samplegenaue MIDI-Ereignisse statt blockweiser Verarbeitung).

## 1. Was wurde übertragen?
- 49 Klang- und Steuerparameter mit den Wertebereichen und Standardwerten aus der v3-Datei.
- Oszillatoren: Saw, Pulse, Triangle, Sine, Supersaw, Organ, Noise und die beiden User-WAV-Slots; zusätzlich Sub und Noise.
- PolyBLEP, bandbegrenztes Hard Sync, Add/Morph, Analog Drift, Key Follow.
- Zehn Filtertypen inkl. Ladder, SVF, Comb und Formant; Filter-ADSR, Amp-Hüllkurve, Glide, Punch.
- Monophoner Note-Stack und bis zu sechs polyphone Stimmen, globales Breath/Bite/Pitch Bend wie im Original.
- CC2, CC11, Channel Pressure, Poly Pressure, CC1/CC11/CC74 als Bite-Quelle.
- Randomize in den ursprünglichen Bereichen und einstufiges Undo.
- Neu gestaltete, am Original orientierte, skalierbare Oberfläche mit Reglern, Menüs, Levelmeter, Wellenform- und Hüllkurvenvorschau und Scope.
- Zwei WAV-Dateiauswahldialoge. Der resampelte Single-Cycle-Inhalt wird im Plugin-Zustand eingebettet, sodass Projekt und Host-Preset nicht die ursprüngliche Datei benötigen.
- Automatisierbare Parameter; MIDI wird im Audio-Block samplegenau verarbeitet.

Die MIDI-Daten (insbesondere CC2 und Channel/Poly Pressure) müssen vom VST3-Host an das Plugin weitergeleitet werden. Das muss im konkreten Host überprüft werden. Standardmäßig ist Breath Source = CC2; ohne Breath-Daten ist der Dauerton stumm, der Punch-Transient kann jedoch hörbar sein. Für die Bedienung mit einer normalen MIDI-Tastatur Breath Source vorübergehend auf Off (gate only) stellen.

## 2. Windows x64: Plugin erstellen
Einmalig installieren:
1. Visual Studio **2022 Community**, Workload „Desktopentwicklung mit C++“ inklusive MSVC und Windows SDK.
   https://visualstudio.microsoft.com/de/vs/community/
2. CMake ab 3.22 (bei der Installation „Add CMake to the system PATH“ auswählen).
   https://cmake.org/download/
3. Git for Windows (im PATH verfügbar).
   https://git-scm.com/download/win

ZIP vollständig entpacken (nicht innerhalb des ZIP starten).
Anschließend **Build_Windows.bat** doppelklicken. CMake lädt JUCE 8.0.6 beim ersten Build automatisch von GitHub. Eine Internetverbindung ist erforderlich. Alternativ die offizielle JUCE-8.0.6-Quellcode-Version extrahieren und so ablegen, dass JUCE/CMakeLists.txt existiert.
Der erste Build kann einige Minuten dauern.

Alternativ im Terminal im Projektordner:

```bat
cmake -S . -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Release --target EWIWavLoader_VST3 ewi_dsp_tests --parallel
ctest --test-dir build -C Release --output-on-failure
```

Ergebnis (wenn der Build erfolgreich war):
`build\EWIWavLoader_artefacts\Release\VST3\EWI WAV Loader Synth.vst3`

Das ist ein VST3-Paketordner (nicht nur eine DLL). Den **gesamten** Ordner mit der Endung .vst3 in `C:\Program Files\Common Files\VST3\` kopieren. Windows fragt ggf. nach Administratorrechten. Dann REAPER: Options > Preferences > Plug-ins > VST > Re-scan. In der FX-Liste nach EWI WAV Loader Synth suchen.
Das JSFX wird weder ersetzt noch überschrieben und bleibt parallel nutzbar.

Wenn statt VS 2022 ein anderer Visual-Studio-Generator verwendet wird, die CMake-Befehle entsprechend anpassen und ggf. einen neuen leeren Build-Ordner nutzen. 
Bei einem Compilerfehler bitte die erste Fehlermeldung mitsamt Datei und Zeile weitergeben.

### Alternativ: Windows-Build ohne lokale Entwicklungsumgebung
Der Ordner .github/workflows enthält einen GitHub-Actions-Workflow für Windows x64. Projektinhalt in ein eigenes Repository hochladen (bei unveröffentlichtem Code privat halten), einschließlich des versteckten Ordners .github. Unter Actions > Build Windows VST3 > Run workflow den Build auslösen. Wenn der Durchlauf erfolgreich ist, das Artefakt EWI-WAV-Loader-Synth-Windows-x64-VST3 herunterladen und entpacken. Dieser Workflow wurde hier nicht ausgeführt. GitHub- und JUCE-Bedingungen sowie mögliche Nutzungskosten beachten.

## 3. WAV Loading
1. Im Panel USER WAVES „Load WAV 1“ oder „Load WAV 2“ anklicken.
2. WAV auswählen, vorzugsweise exakt eine Periode (z. B. 2048 Frames). Wie im JSFX wird nur der erste Kanal genutzt. Es handelt sich nicht um einen Phrase-/Sample-Player.
3. Im jeweiligen Oscillator-Menü „User 1“ oder „User 2“ einstellen.
4. Über „Clear“ den Slot leeren. Leere Slots verwenden als Fallback eine Sinuswelle. Bei einer fehlerhaften neuen Datei bleibt ein vorher erfolgreich geladenes Sample erhalten.
5. DAW-Projekt oder Plugin-Preset speichern.

Maximal 262144 gelesene Samplewerte (je nach Kanalanzahl), mindestens 16 Frames. Aufbereitung: Resampling auf 2048 Punkte, FFT, Entfernen des DC-Anteils, 160 Harmonische im höchsten Detailgrad, 10 bandbegrenzte Mipmaps, Peak-Normalisierung und kubische Interpolation. Der Dateiname erscheint im USER-WAVES-Panel.

## 4. In REAPER überprüfen
1. Auf einem neuen Track das VST3-Instrument laden, Eingang auf den Windcontroller stellen, Track Record Arm + Monitoring aktivieren.
2. Breath Source = CC2; einzelne Noten mit variablem Breath testen. Alternativ CC11 und Aftertouch ausprobieren.
3. Legato, Pitch Bend, Bite, Mono/Poly, Randomize und Undo prüfen.
4. Original-JSFX auf separaten Track mit denselben Parametern laden; die Lautstärke angleichen und den Klang im Direktvergleich kontrollieren.
5. Beide WAV-Slots laden, User-Oszillatoren anwählen und ausprobieren. Projekt schließen, WAV-Quelldatei vorübergehend umbenennen, Projekt neu öffnen und prüfen, ob der User-Klang zurückkehrt.
6. Automation, Presetwechsel, UI-Skalierung und CPU-Belastung prüfen. Falls der Host CC2/Aftertouch nicht liefert, zunächst den MIDI-Eingang mit REAPERs MIDI-Logger überprüfen.

## 5. Projekt und Lizenz
- Source/Engine.h: eigenständiger DSP-Kern.
- Source/Parameters.h: Parameterdefinitionen.
- Source/PluginProcessor.*: JUCE, MIDI, State, WAV-Import, Randomizer.
- Source/PluginEditor.*: GUI.
- Tests/EngineTests.cpp: automatisierter DSP-Test.
- Original/: unveränderte hochgeladene JSFX-Referenz.
- Der Plugin-Kennung und dem Bundle-Namen wurden vorläufige Bezeichnungen zugeteilt. Vor öffentlicher Verteilung diese ggf. auf den gewünschten Herstellernamen ändern. Danach Kennungen stabil halten, damit alte Projekte das Plugin finden.
- JUCE-Quellcode ist nicht enthalten. Vor einer öffentlichen Plugin-Verteilung die passende JUCE-Lizenz klären: https://juce.com/legal/
- Weitere technische Dokumentation: https://github.com/juce-framework/JUCE und https://docs.juce.com/

## 6. DSP-Test ohne JUCE
```sh
cmake -S . -B dspbuild -DEWI_BUILD_PLUGIN=OFF
cmake --build dspbuild
ctest --test-dir dspbuild --output-on-failure
```
Oder direkt mit GCC: `g++ -std=c++17 -O2 -Wall -Wextra -Wpedantic -ISource Tests/EngineTests.cpp -o ewi_tests && ./ewi_tests`.
Die Tests überprüfen die DSP-Funktion unabhängig von DAW, GUI und VST3-Wrapper. Sie ersetzen keinen realen Plugin-Test.
