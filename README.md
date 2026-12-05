# TGBoxSynthesizer

A synthesizer VST plugin.

## Architektur & Plugin-Typ

- **Typ:** Subtraktiver Synthesizer / Instrument (`IS_SYNTH TRUE`, 16 Stimmen, Poly/Mono mit Glide)
- **Klang:** 2 bandbegrenzte Oszillatoren mit stufenlos morphender Form (Sinus → Dreieck → Sägezahn → Rechteck) + Rauschen, 24-dB-Ladder-Tiefpass mit eigener Hüllkurve, Verstärker-Hüllkurve, Anschlagdynamik, Pitch-Bend (±2 Halbtöne)
- **Bewegung & Raum:** LFO (Tonhöhe, Filter oder Lautstärke), Stereo-Chorus, Hall, Makro-Regler „Charakter“ (dunkel ↔ hell) und „Raum“ (mehr Hall, Raumgröße, Chorus)
- **C++-Standard:** C++20
- **Parameter-Management:** `juce::AudioProcessorValueTreeState` (APVTS) mit XML-State-Persistenz

## Voraussetzungen

- **CMake:** Version >= 3.22
- **C++-Compiler:** MSVC (Visual Studio 2022), Clang oder GCC mit C++20-Unterstützung
- **Git:** Für CMake FetchContent

## Build & Tests

Projekt mit CMake konfigurieren und kompilieren:

```bash
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release --parallel
ctest --test-dir build -C Release --output-on-failure
```

Alternativ können die vordefinierten Presets aus `CMakePresets.json` verwendet werden:

```bash
cmake --preset release
cmake --build --preset release
ctest --preset release
```

## Plugin-Installationspfade (VST3)

Nach einem erfolgreichen Release-Build befinden sich die gebauten Artefakte unter `build/tgboxsynthesizer_artefacts/Release/`. Für den Test in einer DAW (z. B. Reaper, Ableton Live, Cubase, FL Studio) können die `.vst3`-Bundles in den jeweiligen Systemordner kopiert werden (oder per `-DCOPY_PLUGIN_AFTER_BUILD=TRUE` automatisch kopiert werden):

- **Windows:** `C:\Program Files\Common Files\VST3`
- **macOS:** `~/Library/Audio/Plug-Ins/VST3`
- **Linux:** `~/.vst3`

Tipp: Nutze [pluginval](https://github.com/Tracktion/pluginval), um das gebaute VST3-Plugin automatisiert auf Host-Kompatibilität, Thread-Sicherheit und Parameter-Automationen zu prüfen.

## Hinweise zu JUCE-Lizenzen & IDs

- **Plugin-IDs:** Passe `PLUGIN_MANUFACTURER_CODE` und `PLUGIN_CODE` in `CMakeLists.txt` vor einer Veröffentlichung auf eindeutige 4-Zeichen-Codes an.
- **JUCE-Lizenz:** JUCE 8 steht wahlweise unter der **GPLv3** (Open Source) oder einer kommerziellen/kostenlosen **JUCE Personal/Indie/Pro**-Lizenz zur Verfügung.

## Hörproben & Screenshot

Zwei versteckte Tests helfen beim Sounddesign. Sie schreiben ihre Dateien ins aktuelle Arbeitsverzeichnis:

```bash
build/release/tests/Release/PluginTests "[.demo]"        # TGBox_demo.wav
build/release/tests/Release/PluginTests "[.screenshot]"  # TGBox_editor.png
```
