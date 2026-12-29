# EWI WAV Loader Synth – VST3 Update 0.8.1

Dieses Paket enthält den vollständigen Quellcode, **noch keine fertige Windows-VST3**. Der DSP-Kern wurde mit GCC auf Linux kompiliert und getestet. Der Windows/JUCE-Build und ein Test in REAPER stehen noch aus. Die bewährte Plug-in-Kennung, Produktname und vorhandenen Parameter-IDs bleiben erhalten.

## 1. Update des bereits vorhandenen GitHub-Repositories
1. Die ZIP-Datei vollständig entpacken. Es ist kein neues Repository nötig.
2. Im bestehenden Repository auf **Code** und den Hauptbranch (meist `main`) wechseln. Optional vor dem Update die alte Fassung über Code > Download ZIP sichern.
3. **Add file > Upload files**. Den Inhalt des entpackten Hauptordners hochladen (nicht den übergeordneten ZIP-Ordner):
   - **Source/** vollständig (einschließlich neuer Header BankFile.h und MasterReverb.h),
   - **Tests/**,
   - **Original/**,
   - **EWI_Waves/**,
   - **CMakeLists.txt**,
   - **README.md**, **README_DE.md**, **Build_Windows.bat**, **TEST_REPORT.txt**.
   Vorhandene Dateien an denselben Pfaden werden durch den neuen Stand aktualisiert. Commit changes.
4. Besonders wichtig: **.github/workflows/build-windows.yml** muss ebenfalls ersetzt werden! In GitHub unter Code in .github > workflows > build-windows.yml navigieren, Stiftsymbol wählen, den vollständigen Inhalt der neuen Datei einfügen, Commit changes. Falls die Datei nicht existiert: Code > Add file > Create new file, als Dateiname exakt `.github/workflows/build-windows.yml` eingeben, Inhalt einfügen, committen.
   Die CMake-Datei kompiliert ausschließlich Source/PluginEditor.cpp; eine eventuell noch vorhandene Kopie im Repository-Hauptverzeichnis wird nicht verwendet.

## 2. Fertige Windows-VST3 erzeugen (ohne eigenes Visual Studio)
1. In GitHub **Actions** oben anklicken.
2. Links **Build Windows VST3** auswählen.
3. **Run workflow** anklicken. Den Branch main auswählen. Beim ersten Durchlauf `publish_release` nicht aktivieren, um zunächst privat zu testen. Run workflow.
4. Auf den erfolgreichen grünen Durchlauf warten. In dessen Zusammenfassung unter **Artifacts** das Paket **EWI-WAV-Loader-Synth-Windows-x64-VST3** herunterladen.
5. ZIP entpacken; der komplette Ordner `EWI WAV Loader Synth.vst3` muss erhalten bleiben (darin Contents/x86_64-win/...). Den kompletten .vst3-Paketordner kopieren nach `C:\Program Files\Common Files\VST3\`. Alte VST3 vorher sichern, REAPER beim Austausch schließen.
6. REAPER öffnen, ggf. Preferences > Plug-ins > VST > Re-scan durchführen. EWI WAV Loader Synth laden und testen.

## 3. Für andere Nutzer direkt auf GitHub veröffentlichen
Das Repository muss **Public** sein, wenn alle ohne Anmeldung herunterladen können sollen. Dadurch wird auch der Quellcode öffentlich; WAV-Rechte und JUCE-Lizenzbedingungen vor Veröffentlichung prüfen.
- Nach dem eigenen Funktionstest erneut **Actions > Build Windows VST3 > Run workflow** öffnen. **publish_release** aktivieren und Run workflow drücken.
- Der Workflow baut, testet und veröffentlicht bei Erfolg die Datei **EWI-WAV-Loader-Synth-Windows-x64.zip** unter GitHub **Releases**. Er legt den Versionstag **v0.8.1** auf genau dem gebauten Commit an. Bestehende Tags/Versionen werden nicht überschrieben; bei späteren Updates die Versionsnummer in CMakeLists.txt erhöhen.
- Falls eine Repo-/Organisationsrichtlinie das Schreiben von Releases für Actions verbietet, das getestete ZIP manuell über Releases > Draft a new release hochladen, neuen Tag v0.8.1 anlegen und Publish release wählen.
- Dauerhafter Link zur jeweils neuesten Release: `https://github.com/DEIN-NAME/DEIN-REPO/releases/latest`.
- Dauerhafter Direktdownload: `https://github.com/DEIN-NAME/DEIN-REPO/releases/latest/download/EWI-WAV-Loader-Synth-Windows-x64.zip`.

## 4. Neu gegenüber VST3 0.4.0
- Alle zwölf originalen Standard-WAVs (Accordion, Brass, Buzz, Flute, Hollow, Metallic, Oboe, Reed, Sax, SoftSquare, VoiceAh, Vowel) direkt in beiden Oszillator-Menüs. User 1 und User 2 stehen ganz oben. Die WAVs sind im VST3 eingebettet; für Nutzer ist kein extra Datenordner nötig.
- Zwei FX-Slots mit insgesamt zwölf Effekten inklusive Flanger, Cup Mute, Flutter Tongue, Aye-Aye (Vowel) und Lo-Fi Tape. Reverb ist kein Slot-Effekt mehr, sondern ein eigener Stereo-Hall oben rechts unter LEVEL (0% = aus).
- Randomization: beide FX-Slots unabhängig, keine Dopplung desselben Typs, MAX IN bis 127, neue WAVs einbezogen. OSC2-Intervall und Sub-Oszillator immer 0, Detune moderat, Volume immer -9 dB (Mitte seines Wertebereichs). Die übrigen Controller-Zuordnungen und der Hall bleiben erhalten; Undo lässt den Hall unverändert.
- 15 Factory Presets, alle mit mittlerer Lautstärke, FX aus und monophon. User-Presets speichern die Lautstärke, FX-Typen und ihre Kurven, MAX IN, Charakter und Depth. Die MIDI-Quellen und der Master Reverb bleiben bei internem Presetwechsel global.
- 8 User-Bänke mit je 32 Slots. Bank-Export/-Import direkt in der VST3 – kein Lua, keine REAPER-Actions.
- Schwarze Werte unter Drehreglern und "empty" bei geleerten User-Slots bleiben erhalten.

## 5. User-Bänke ohne Lua
- Klang einstellen, STORE > User presets > Bank > gewünschter Slot. NAME zum Umbenennen.
- BANK NAME: Bank auswählen und Namen vergeben.
- BANKS > Export bank... > Bank einen beliebigen Ordner/Dateinamen auswählen. `.ewibank` speichern.
- BANKS > Import bank... > Zielbank auswählen, Hinweis bestätigen und Datei öffnen. Die 32 Slots der Zielbank werden ersetzt; andere Bänke bleiben erhalten. Native VST3-Bankdateien enthalten zusätzlich beide gemeinsamen User-WAV-Slots (auch leere). Beim Import werden diese übernommen; das kann Klänge anderer Bänke ändern, die dieselben User-Slots verwenden. Daher vorher eine Sicherung exportieren.
- Bereits erfolgreich exportierte JSFX-Bankdateien im Format EWI_WAV_LOADER_BANK_V1 können ebenfalls importiert werden, ohne Lua. Diese enthalten keine eigenen User-WAVs; die aktuellen WAV-Slots bleiben unverändert. REAPER-interne JSFX-Presets oder alte JSFX-Projektzustände werden nicht automatisch konvertiert. Alte JSFX-Bankversionen, in denen FX 8 früher Reverb bedeutete, können nicht eindeutig von Flanger unterschieden werden; nur aktuelle JSFX-Bänke importieren.
- Die Bänke und User-WAVs werden auch im REAPER-Projekt bzw. im Host-Preset gespeichert, aber nicht automatisch zwischen unabhängigen Plugin-Instanzen synchronisiert. Die Bankdateien können beliebig benannt, abgelegt und wieder geladen werden.

## 6. Alte REAPER-Presets und Tests
Die Plug-in-ID, Herstellerkennung und bisherigen Parameter-IDs sind unverändert. Alte VST3-Zustände werden weiter gelesen; vorhandene Lautstärkewerte bleiben bei der Wiederherstellung erhalten. Der alte MIDI-Slot-Reverb wird als Off geladen (keine stille Umwandlung zu Flanger). Aufgrund erweiterter Auswahllisten ist alte Host-Automation für Waveform/FX-Type möglicherweise nicht identisch; bitte prüfen. Eine vollständige Kompatibilitätsgarantie für alte REAPER-Presets ist erst nach dem praktischen Test möglich. Sichere vorhandene .rpl-Dateien und REAPER-Projekte.
Die automatisierten Tests prüfen den DSP, WAVs, Effekte, Hall und Bank-Dateiformate, nicht die JUCE-Oberfläche, Dateidialoge oder Windows-/REAPER-Integration. Bei rotem GitHub-Build bitte die erste konkrete Fehlermeldung im Actions-Protokoll hierher kopieren.
