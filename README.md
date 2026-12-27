# The Knock Machine

Eighteen things to knock on, and a pegged wooden barrel to do the knocking. A percussion instrument for 64-bit Windows: a VST3 plugin, and a program that runs alone. No recordings are used: every sound is calculated.

![The window, with the barrel turning](manual/images/window.jpg)

**[Download](https://github.com/SJHOne/The-Knock-Machine/releases/latest)** · **[The manual (PDF)](manual/The%20Knock%20Machine%20Manual.pdf)** · **[Hear it](https://sjhone.github.io/Radiophonic-Instruments/#knock)**

An early version. The plan is `IMPLEMENTATION_PLAN.md`.

- **Strike them:** drums, claves, blocks, five temple blocks, a door, castanets, a coconut and a tin. Click on one, or play it from a keyboard. Where it is struck changes the sound.
- **The barrel** plays patterns in time with the song. Its pegs lift hammers as it turns. Click a hole to put in a hard peg, again for a soft one, and again to take it out. Or lay it flat, as a chart.
- **Tunes:** the upper keys play the chosen thing in tune.
- **Treatments:** filter, tape, echo and plate.
- **Eight cards** keep whole sounds and patterns in the song. **Drag as WAV** takes a blow or a pattern to a folder or a track.

The door was fitted to measurements of real knocks. The rest follow the usual ratios for things of their kind.

## Code
- `dsp/` the blows, barrel and treatments, plain C++17, no JUCE · `plugin/` JUCE 9 plugin and window
- `art/` the Blender script for the window's pictures. Blender is needed only to change them: `blender -b --factory-startup -P art/bench.py -- build/art`, then `python art/pack.py build/art` (needs Pillow and numpy)
- `manual/` the manual: `python manual/build.py build/checks` makes the PDF from `manual.html` and the tests' pictures (needs Pillow, pypdf, and Chrome or Edge)
- `release/` `Make release.bat` builds, tests, packs and uploads a draft release; with `-NoUpload` it stops at the zip
- `trial/` the first sketches of the sound, and the measuring of doors, in Python
- `tests/` engine, plugin and VST3 host tests

## Building
Visual Studio 2022 C++ tools with CMake. The first build downloads JUCE 9.0.7, unless `-DFETCHCONTENT_SOURCE_DIR_JUCE=` names a copy.

    cmake -S . -B build/full -G "Visual Studio 17 2022" -A x64
    cmake --build build/full --config Release --parallel
    sh tests/check.sh

The last needs pluginval in `tools/pluginval`, which is not in git. The plugin and the program are in `build/full/TheKnockMachine_artefacts/Release`.

## Licence
GNU AGPL, version 3: see `LICENSE` and `NOTICE`. An independent work, not made or endorsed by the BBC.
