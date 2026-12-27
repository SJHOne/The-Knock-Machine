#pragma once
#include "Common.h"

namespace knock
{
/** What can be struck. Songs know them by number: new ones go at the end. */
enum Kind { greatDrum, handBass, handTone, handSlap, talkingDrum, frameDrum, claves, woodBlock, templeBlock, slitDrum, door, castanets, coconut, tin, temple1, temple2, temple4, temple5, things };
/** As they are laid out in the window: the five temple blocks together, from the largest. */
inline int inOrder (int i) { static const int k[things] { greatDrum, handBass, handTone, handSlap, talkingDrum, frameDrum, claves, woodBlock, slitDrum, temple1, temple2, templeBlock, temple4, temple5, door, castanets, coconut, tin }; return k[std::clamp (i, 0, things - 1)]; }
/** place: where it is struck as it starts out. bend: semitones that its pitch moves while it sounds. side: 0 left, 1 right. one: those with the same number are one drum, and stop one another. */
struct Thing { const char* name; double tone, place, bend, side, loud; int one; bool skin; };
inline const Thing& thing (int i)
{
    static const Thing all[things] {
        { "Great drum", 62, .28, 0, .50, 1.00, 0, true }, { "Hand drum, bass", 78, .05, 0, .42, .92, 1, true }, { "Hand drum, tone", 205, .72, 0, .42, .80, 1, true }, { "Hand drum, slap", 235, .86, 0, .42, .85, 1, true }, { "Talking drum", 165, .5, 5, .62, .85, 2, false }, { "Frame drum", 98, .4, 0, .34, .85, 3, true },
        { "Claves", 2480, .5, 0, .68, .60, 4, false }, { "Wood block", 880, .5, 0, .60, .70, 5, false }, { "Temple block 3", 420, .5, 0, .30, .75, 6, false }, { "Slit drum", 138, .5, 0, .56, .85, 7, false }, { "Knuckles on a door", 88, .5, 0, .46, .85, 8, false }, { "Castanets", 1180, .5, 0, .74, .70, 9, false }, { "Coconut", 640, .5, 0, .26, .75, 10, false }, { "Tin", 560, .5, 0, .70, .65, 11, false },
        { "Temple block 1", 280, .5, 0, .18, .78, 12, false }, { "Temple block 2", 336, .5, 0, .24, .76, 13, false }, { "Temple block 4", 504, .5, 0, .36, .74, 14, false }, { "Temple block 5", 630, .5, 0, .42, .72, 15, false } };
    return all[std::clamp (i, 0, things - 1)];
}

/** One tone of a thing: how high, how many seconds it takes to fall by 60 dB, and how strong. */
struct Tone { double hertz, die, much; };
/** Everything about one blow. touch: seconds that the stick stays on it. scuff: the noise of the touch itself, between two frequencies. later, again: a second touch, so many seconds after, and how strong. glide: how far above its pitch a hard blow starts, since it stretches a skin. */
struct Blow { std::vector<Tone> tones; double touch = .001, glide = 0, settle = .05, scuff = .05, low = 300, high = 4000, die = .03, later = 0, again = 0; };

/** A round skin: waves across it (m) and rings round its middle (k), from the zeros of Bessel functions. air pulls its low tones down. */
inline void skin (Blow& b, double tone, double place, double die, double air, double fall, double lift = 1, double much = 1, double shorter = 1)
{
    static const double zero[8][3] { { 2.40483, 5.52008, 8.65373 }, { 3.83171, 7.01559, 10.17347 }, { 5.13562, 8.41724, 11.61984 }, { 6.38016, 9.76102, 13.01520 }, { 7.58834, 11.06471, 14.37254 }, { 8.77148, 12.33860, 15.70017 }, { 9.93611, 13.58929, 17.00382 }, { 11.08637, 14.82127, 18.28758 } };
    place *= 1 - .06 * std::pow (place, 8);             // at the very rim nothing would sound
    for (int m = 0; m < 8; ++m) for (int k = 0; k < 3; ++k)
    {
        const double z = zero[m][k], r = z / zero[0][0], a = std::abs (std::cyl_bessel_j ((double) m, z * place)) / (std::abs (std::cyl_bessel_j (m + 1.0, z)) + .05) * (m ? 1.4 : 1) / std::sqrt (r), f = tone * r * (1 - air / (r * r)) / (1 - air);
        b.tones.push_back ({ f * lift, die * (m == 0 && k == 0 ? .7 : 1) / std::pow (r, fall) * shorter, a * much * (lift > 1 ? (f < 400 ? .35 : 1.3) : 1) });
    }
}
inline Blow blow (int kind, double place, double hard)
{
    Blow b; const double t = thing (kind).tone, firm = .5 + .5 * hard; const auto is = [&] (std::initializer_list<Tone> v) { for (auto& q : v) b.tones.push_back ({ q.hertz * t, q.die, q.much * std::pow (q.hertz, 1.8 * (place - .5)) }); };
    switch (kind)
    {
        case greatDrum:   skin (b, t, place, 1.5, .12, 1.25); b.touch = .0045 / (.6 + .4 * hard); b.glide = .22; b.settle = .07; b.scuff = .05; b.low = 120; b.high = 1400; b.die = .09; break;
        case handBass:    skin (b, t, place, .5, .1, 1.5, 1, 1.2); b.tones.push_back ({ 74, .42, .9 }); b.touch = .007; b.glide = .12; b.settle = .04; b.scuff = .05; b.low = 150; b.high = 1500; b.die = .05; break;
        case handTone:    skin (b, t, place, .34, .1, .9); b.touch = .0022; b.glide = .06; b.settle = .03; b.scuff = .05; b.low = 400; b.high = 4000; b.die = .03; break;
        case handSlap:    skin (b, t, place, .4, .05, .6, 1.55, .8, .62); b.touch = .00045; b.glide = .05; b.settle = .02; b.scuff = .22; b.low = 1500; b.high = 9000; b.die = .045; break;
        case talkingDrum: is ({ { 1, .55, 1 }, { 1.59, .3, .45 }, { 2.14, .22, .35 }, { 2.65, .16, .2 }, { 3.5, .1, .12 } }); b.touch = .0018; b.scuff = .05; b.low = 500; b.high = 5000; b.die = .025; break;
        case frameDrum:   skin (b, t, place, 1.1, .22, 1.05); b.touch = .0035; b.glide = .08; b.scuff = .05; b.low = 300; b.high = 3000; b.die = .05; break;
        case claves:      is ({ { 1, .115, 1 }, { 1.022, .075, .45 }, { 2.71, .035, .3 }, { 5.1, .014, .15 }, { .4355, .03, .12 } }); b.touch = .00012 / firm; b.scuff = .03; b.low = 3000; b.high = 14000; b.die = .006; break;
        case woodBlock:   is ({ { 1, .085, 1 }, { 1.47, .055, .55 }, { 2.39, .035, .5 }, { 3.6, .022, .3 }, { 5.2, .013, .2 } }); b.touch = .00025 / firm; b.glide = .01; b.settle = .01; b.scuff = .05; b.low = 1500; b.high = 9000; b.die = .008; break;
        case templeBlock: case temple1: case temple2: case temple4: case temple5: is ({ { 1, .17, 1 }, { 2.02, .06, .16 }, { 2.9, .045, .22 }, { 4.6, .025, .1 } }); b.touch = .0008 / firm; b.glide = .015; b.settle = .02; b.scuff = .03; b.low = 600; b.high = 4000; b.die = .012; for (auto& q : b.tones) q.die *= std::sqrt (420 / t); /* a big one rings longer */ break;
        case slitDrum:    is ({ { 1, .6, 1 }, { 2.35, .22, .35 }, { 3.9, .12, .25 }, { 6.3, .07, .18 }, { 9.1, .04, .1 } }); b.touch = .0016 / firm; b.glide = .01; b.settle = .03; b.scuff = .04; b.low = 300; b.high = 3500; b.die = .02; break;
        // Fitted to a real door by trial/door.py. Two knuckles, which never land together.
        case door:        is ({ { 1.05, .20, .41 }, { 1.43, .165, .5 }, { 2.01, .165, .5 }, { 2.58, .135, .3 }, { 3.41, .11, .52 }, { 4.57, .11, .39 }, { 5.08, .095, .39 }, { 5.93, .115, .92 }, { 6.38, .10, .92 }, { 7.27, .095, .92 }, { 8.69, .08, .96 }, { 10.8, .074, .96 }, { 13.4, .06, 1 }, { 15.1, .058, 1 }, { 18.6, .054, .19 } });
                          b.touch = .00054 / firm; b.scuff = .28; b.low = 400; b.high = 2200; b.die = .022; b.later = .0043; b.again = .5; break;
        case castanets:   is ({ { 1, .035, .5 }, { 1.822, .03, 1 }, { 2.814, .022, .7 }, { 4.153, .014, .5 } }); b.touch = .00015; b.scuff = .06; b.low = 2500; b.high = 12000; b.die = .007; break;
        case coconut:     is ({ { 1, .07, 1 }, { 1.83, .04, .4 }, { 3.1, .022, .35 }, { 4.7, .014, .2 } }); b.touch = .0006; b.glide = .05; b.settle = .012; b.scuff = .09; b.low = 700; b.high = 5000; b.die = .018; break;
        default:          is ({ { 1, .15, 1 }, { 1.52, .19, .7 }, { 2.12, .17, .8 }, { 2.71, .15, .6 }, { 3.46, .13, .6 }, { 4.4, .1, .45 }, { 5.9, .08, .35 }, { 7.7, .06, .25 }, { 10.1, .04, .2 } }); b.touch = .0003; b.glide = .01; b.settle = .01; b.scuff = .03; b.low = 2000; b.high = 12000; b.die = .01; break;
    }
    return b;
}
/** How much of a frequency is in the push of a stick that touches for so long. */
inline double push (double f, double touch) { const double x = f * touch; double d = 1 - 4 * x * x; if (std::abs (d) < 1e-3) d = 1e-3; return std::min (1.0, std::abs (std::cos (pi * x) / d)) * .9 + .1 / (1 + std::pow (2 * x, 4)); }
}
