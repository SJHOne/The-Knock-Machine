# The Knock Machine

A percussion instrument (VST3, and a program that runs alone, for 64-bit Windows): drums, blocks, claves, a door, a tin and other short things to strike, all calculated, with a pegged barrel that can knock by itself in time with a song. No recordings are used.

Unfinished: the window is a plain one, to try the sounds in.

To build: `cmake -S . -B build/full`, then `cmake --build build/full --config Release`. `sh tests/check.sh` runs every check.

Free software under the GNU Affero General Public License, version 3. An independent work, not made or endorsed by the BBC.
