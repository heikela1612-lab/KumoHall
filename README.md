# Kumo Hall 雲の響

Ein VST3-Hall-Plugin mit genau einer Funktion: Es legt einen edlen Konzertsaal-Hall unter das Signal.
Es gibt keine Regler. Ein Klick auf die Wolke schaltet auf Bypass, die Wolke wird dann düster und es regnet.
Ein weiterer Klick schaltet den Hall wieder ein.

## Klang

| Eigenschaft | Wert |
|---|---|
| Mischung | 90 % Original (unverändert), 10 % Hall |
| Nachhallzeit (RT60) | 2,0 s in den Mitten, 2,3 s im Bass, ca. 1,2 s in den Höhen |
| Pre-Delay | 21 ms |
| Engine | 16-kanaliges Feedback-Delay-Netzwerk (Hadamard-Matrix), Eingangsdiffusion, 22 frühe Reflexionen, 3-Band-Nachhallzeit, sehr dezente Modulation gegen metallisches Klingeln |
| Stereo | echtes Stereo, L/R dekorreliert; auch Mono → Stereo |
| Latenz | 0 Samples |

**Bypass:** Der Hall klingt nach dem Klick natürlich aus. Danach (nach ca. 3 s) wird das Signal bitgenau unverändert durchgereicht.
Der Bypass-Zustand wird mit dem Projekt gespeichert und ist auch mit dem Bypass-Schalter der DAW verknüpft.

## Installation

Kopiere `Kumo Hall.vst3` in den VST3-Ordner:

- **Windows:** `C:\Program Files\Common Files\VST3\`
- **macOS:** `/Library/Audio/Plug-Ins/VST3/` oder `~/Library/Audio/Plug-Ins/VST3/`
  (falls macOS das Plugin blockiert: `xattr -cr ~/Library/Audio/Plug-Ins/VST3/Kumo\ Hall.vst3`)
- **Linux:** `~/.vst3/`

## Selbst bauen

Voraussetzungen: CMake ≥ 3.22 und ein C++17-Compiler (Visual Studio 2022, Xcode oder GCC/Clang). JUCE wird automatisch heruntergeladen.

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
```

Das Plugin liegt danach in `build/KumoHall_artefacts/Release/VST3/`.

**Ohne eigenen Compiler:** Lade diesen Ordner in ein GitHub-Repository hoch. Der Workflow
`.github/workflows/build.yml` baut dann automatisch Windows-, macOS- (Universal: Apple Silicon und Intel) und Linux-Versionen.
Du findest sie im Tab *Actions* unter *Artifacts*.

## Weitere Dateien

- `tools/make_art.py` und `tools/render_art.js` erzeugen das Bild (SVG → Chromium → JPEG/PNG).
- `tools/ir_test.cpp` misst die Hall-Engine offline (RT60 pro Oktave, Echodichte, Stabilität).
- `tools/plugin_test.cpp` ist ein End-to-End-Test für Mischung, Klick auf die Wolke, Bypass und State
  (`cmake -DKUMO_BUILD_TESTS=ON`).
- Mix und Klang lassen sich in `Source/PluginProcessor.h` (`kDryLevel`, `kWetLevel`) und
  `Source/KumoReverb.h` (`HallSettings`) anpassen.
