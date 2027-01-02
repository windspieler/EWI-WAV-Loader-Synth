# EWI WAV Loader Synth – VST3 Update 0.9.2

Dieses Paket enthält den vollständigen Quellcode, **noch keine fertige Windows-VST3**. Der DSP-Kern wurde mit GCC auf Linux kompiliert und getestet. Der Windows/JUCE-Build und ein Test in REAPER stehen noch aus. Die bewährte Plug-in-Kennung, Produktname und vorhandenen Parameter-IDs bleiben erhalten.

## 1. Update des bereits vorhandenen GitHub-Repositories
1. Die ZIP-Datei vollständig entpacken. Es ist kein neues Repository nötig.
2. Im bestehenden Repository auf **Code** und den Hauptbranch (meist `main`) wechseln. Optional vor dem Update die alte Fassung über Code > Download ZIP sichern.
3. **Add file > Upload files**. Den Inhalt des entpackten Hauptordners hochladen (nicht den übergeordneten ZIP-Ordner):
   - **Source/** vollständig (einschließlich neuer Header BankFile.h und MasterReverb.h),
   - **Tests/**,
   - **Original/**,
   - **Presets/** (neu: enthält die Meister-Wind-Bank; für den DSP-Test nötig),
   - **EWI_Waves/**,
   - **CMakeLists.txt**,
   - **README.md**, **README_DE.md**, **Build_Windows.bat**, **TEST_REPORT.txt**, **Factory_Presets.txt**.
   Vorhandene Dateien an denselben Pfaden werden durch den neuen Stand aktualisiert. Commit changes.
4. Der Workflow ist gegenüber 0.9.0 unverändert. Ist bereits die aktuelle `.github/workflows/build-windows.yml` vorhanden, muss sie nicht erneut hochgeladen werden. Wenn du noch die ältere Fassung verwendest, ersetze sie wie gehabt.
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
- Der Workflow baut, testet und veröffentlicht bei Erfolg die Datei **EWI-WAV-Loader-Synth-Windows-x64.zip** unter GitHub **Releases**. Er legt den Versionstag **v0.9.2** auf genau dem gebauten Commit an. Bestehende Tags/Versionen werden nicht überschrieben; bei späteren Updates die Versionsnummer in CMakeLists.txt erhöhen.
- Falls eine Repo-/Organisationsrichtlinie das Schreiben von Releases für Actions verbietet, das getestete ZIP manuell über Releases > Draft a new release hochladen, neuen Tag v0.9.2 anlegen und Publish release wählen.
- Dauerhafter Link zur jeweils neuesten Release: `https://github.com/DEIN-NAME/DEIN-REPO/releases/latest`.
- Dauerhafter Direktdownload: `https://github.com/DEIN-NAME/DEIN-REPO/releases/latest/download/EWI-WAV-Loader-Synth-Windows-x64.zip`.

## 4. Funktionen gegenüber VST3 0.4.0
- Alle zwölf originalen Standard-WAVs (Accordion, Brass, Buzz, Flute, Hollow, Metallic, Oboe, Reed, Sax, SoftSquare, VoiceAh, Vowel) direkt in beiden Oszillator-Menüs. User 1 und User 2 stehen ganz oben. Die WAVs sind im VST3 eingebettet; für Nutzer ist kein extra Datenordner nötig.
- Zwei FX-Slots mit insgesamt zwölf Effekten inklusive Flanger, Cup Mute, Flutter Tongue, Aye-Aye (Vowel) und Lo-Fi Tape. Reverb ist kein Slot-Effekt mehr, sondern ein eigener Stereo-Hall oben rechts unter LEVEL (0% = aus).
- Randomization: beide FX-Slots unabhängig, keine Dopplung desselben Typs, MAX IN bis 127, neue WAVs einbezogen. OSC2-Intervall und Sub-Oszillator immer 0, Detune moderat, Volume immer -9 dB (Mitte seines Wertebereichs). Die übrigen Controller-Zuordnungen und der Hall bleiben erhalten; Undo lässt den Hall unverändert.
- 32 Factory Presets, alle mit mittlerer Lautstärke, FX aus und monophon. User-Presets speichern die Lautstärke, FX-Typen und ihre Kurven, MAX IN, Charakter und Depth. Die MIDI-Quellen und der Master Reverb bleiben bei internem Presetwechsel global.
- 8 User-Bänke mit je 32 Slots. Bank-Export/-Import direkt in der VST3 – kein Lua, keine REAPER-Actions.
- Schwarze Werte unter Drehreglern und "empty" bei geleerten User-Slots bleiben erhalten.

## 5. Presets und Memory
- Neu in 0.9.1: **Meister Wind 1** als separates fest integriertes Preset-Untermenü mit 32 Klängen. Die Namen, Reihenfolge, FX-Parameter, MIDI-Kurven, MAX IN und Lautstärken aus der mitgelieferten Bank bleiben erhalten. Die drei leeren User-WAV-Verweise in Vowel_Funk, Bassy_LoFi und Guitar_Pluck werden durch den klanggleichen Sinus-Fallback ersetzt. Es werden keine User-WAVs geladen oder gelöscht.
- Die acht frei belegbaren User-Bänke bleiben unabhängig davon erhalten. Für eigene Varianten: STORE in einer User-Bank. Eine optionale Kopie liegt unter Presets/Meister Wind 1.ewibank; Import nur in eine geeignete freie Bank. Alte Presetauswahl-Indizes von 0.9.0 werden beim Laden migriert.
- Die Presetleiste liegt jetzt oben, direkt unter dem Kopfbereich. Die Oberfläche lässt sich weiterhin in der Größe verändern und startet möglichst passend zur Bildschirmhöhe.
- Breathy Flute wurde entfernt. 14 bisherige und 18 neue Factory-Presets ergeben 32 Klänge (siehe Factory_Presets.txt). Alle 12 Standard-WAVs kommen vor; beide FX-Slots sind aus, Mono-Modus und Volume -9 dB.
- Klang einstellen, STORE > User presets > Bank > gewünschter Slot. NAME zum Umbenennen. BANK NAME: Bank auswählen und Namen vergeben.
- Die VST3 speichert User-Bänke automatisch im persönlichen Anwendungsdatenordner EWI Instruments/EWI WAV Loader Synth/User Banks. Beim Öffnen des Editors werden sie geladen; beim Öffnen der Preset-/Bankmenüs werden sie aktualisiert. Alte projektinterne Slots werden in noch freie globale Slots übernommen. Bei Konflikten haben globale Slots Vorrang; vorhandene Projekte vorher sichern. Eigene User-WAVs bleiben projektspezifisch.
- BANKS > Export bank (JSFX / VST3): Das gemeinsame Format .ewibank speichert die Klangparameter (ASCII-Namen, keine eigenen WAVs). Die aktuelle JSFX-Version kann mit ihrem aktualisierten Lua-Helper dieselben Dateien importieren und exportieren. Die einzelnen Bibliotheken werden nicht automatisch zwischen den zwei Pluginformaten synchronisiert.
- BANKS > Export bank + custom WAVs (VST3 only): native Sicherung einschließlich beider User-WAVs, auch leerer Slots. Beim Import eines solchen Backups werden die WAVs ebenfalls ersetzt; bei gemeinsamen Banken bleiben die WAV-Slots unverändert. Import ersetzt immer alle 32 Slots der Zielbank. Vorher sichern.
- REAPER-interne JSFX-Presets und VST3-Host-Presets sind weiterhin verschiedene Formate; der gemeinsame Austausch erfolgt über .ewibank. Nur aktuelle JSFX-Bänke importieren (ältere FX-8-Reverb-Bänke können nicht automatisch unterschieden werden).
- JSFX speichert ohne Lua in der laufenden REAPER-Sitzung und im Projekt; für dauerhafte Disk-Memory und Bankdateien den aktualisierten EWI_Bank_IO.lua einmal pro Sitzung starten.
- Klangähnlichkeit: Beide Fassungen verwenden dieselben Factory-Parameter und WAVs, die DSP-Implementierungen sind jedoch nicht bitidentisch.

## 6. Alte REAPER-Presets und Tests
Die Plug-in-ID, Herstellerkennung und bisherigen Parameter-IDs sind unverändert. Alte VST3-Zustände werden weiter gelesen; vorhandene Lautstärkewerte bleiben bei der Wiederherstellung erhalten. Der alte MIDI-Slot-Reverb wird als Off geladen (keine stille Umwandlung zu Flanger). Aufgrund erweiterter Auswahllisten ist alte Host-Automation für Waveform/FX-Type möglicherweise nicht identisch; bitte prüfen. Eine vollständige Kompatibilitätsgarantie für alte REAPER-Presets ist erst nach dem praktischen Test möglich. Sichere vorhandene .rpl-Dateien und REAPER-Projekte.
Die automatisierten Tests prüfen den DSP, WAVs, Effekte, Hall und Bank-Dateiformate, nicht die JUCE-Oberfläche, Dateidialoge oder Windows-/REAPER-Integration. Bei rotem GitHub-Build bitte die erste konkrete Fehlermeldung im Actions-Protokoll hierher kopieren.

- Neu in 0.9.2: Namenszusatz (Meister Wind) und gemeinsames Logo, DSP und Bankpfad unveraendert. Alte VST3 bei gleichem Plugin-ID vor dem Kopieren der neuen Version sichern und aus dem VST3-Ordner entfernen.
