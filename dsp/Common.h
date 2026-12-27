#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <vector>

/** Short things to strike, and a pinned barrel to strike them. Plain C++, no JUCE. Everything is calculated: the ratios of the tones are
    the textbook ones for skins, bars and hollows, and the rest is by ear. */
namespace knock
{
constexpr double pi = 3.14159265358979323846;
inline double towards (double seconds, double rate) { return seconds <= 0 ? 1.0 : 1 - std::exp (-1 / (seconds * rate)); }
inline double mix (double a, double b, double x) { return a + (b - a) * x; }
inline double gain (double dB) { return std::pow (10.0, dB / 20); }
inline double hertz (double note) { return 440 * std::pow (2.0, (note - 69) / 12); }

struct Random
{
    uint32_t s = 1963;
    double even() { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return s * (1 / 4294967296.0); }
    double bell() { double t = -3; for (int i = 0; i < 6; ++i) t += even(); return t * 1.4142; }
};
}
