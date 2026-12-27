# The Knock Machine (VST3)

**Status, 2026-12-27:** 0.1.1 works, with a **plain window**, and is committed here only: no GitHub yet. Steps 2 and 3 are done. Stephen said to start without choosing among the trials, so all of them are in, except the gong. **Next: he tries it, in Cubase or alone, and says what to change or drop; then the drawn window.**

A percussion instrument: short sounds of striking and knocking, all synthesized. Asked for by Stephen: tribal drums, wood blocks, claves and the like. The gong goes to the Lampshade Oscillator.

## The trials
| Trial | Things |
|---|---|
| 1 to 4, skins | Great drum; hand drum with bass, tone and slap; talking drum, squeezed; frame drum |
| 5 to 8, wood | Claves; wood blocks; temple blocks; slit drum |
| 9 and 10, odds and ends | Knuckles on a door; castanets, coconuts, a tin |
| 11 | All together, a pattern of our own |
| 12 | A gong, soft and then hard: for the Lampshade Oscillator |

## How they are made
Each thing is a set of modes, with the ratios of its kind from textbooks: a round skin (Bessel zeros, with the place of the blow and the air it carries), a bar, a hollow. The stick is how long it touches, which sets the brightness, and a breath of noise. A hard blow stretches a skin, so its pitch starts high and settles. **Decays, strengths and pitches are guesses, to be judged by ear.** No recordings.

## What is built
- **Eighteen things,** on keys C1 to C#2 (36 to 49), and five temple blocks on D2 to F#2 (50 to 54; the middle one is on G#1 too). 55 to 59 are left for more. From C3 (60) upwards the keys play tunes on the chosen thing, in tune, in the octave that suits it. Each has pitch, ring, stick, place, bend, level and side.
- **Strike by mouse:** where it is clicked is where it is struck; draw back for a softer or harder blow.
- **The barrel:** a row of up to 16 pegs for each thing, hard or soft; still, with the song, or always turning. **Stephen has not confirmed this idea.** It is off to begin with, and easy to take out before the first release. Afterwards songs would depend on it.
- Filter, tape, echo, plate; eight cards that keep everything with its pegs; ten presets with patterns of our own; save or drag as WAV (a blow, or two turns of the barrel).
- `trial/against.py` compares the engine with the trials: within 2.5 dB in every octave. `tests/check.sh` runs every check, pluginval too, after a build in `build/full`.
- **The door** (Stephen, of 0.1.0: "a bit dull") is fitted to measured knocks: `trial/knocks.py` measures, `trial/door.py` fits. The recordings, from Wikimedia Commons, are in `E:\Claude\The Knock Machine Sources`, for measuring only. Two knuckles, 4 ms apart.
- **MIDI alone:** `plugin/Standalone.cpp` opens every MIDI keyboard; JUCE's own start-up leaves them off. The rest of the family still uses JUCE's.
- New things go at the end of the list in `dsp/Things.h`. Their settings are made last, so that nothing before them moves.

## Order of work
1. Stephen listens and chooses. 2. Engine in plain C++ with tests. 3. Plugin with a plain window, tried in Cubase. 4. Rendered window. 5. Manual, Help, About; GitHub when asked.

The gong is in the Lampshade Oscillator 0.2.0, with an orchestral cymbal (2026-12-27). Both were fitted to CC0 recordings, not taken from trial 12.
