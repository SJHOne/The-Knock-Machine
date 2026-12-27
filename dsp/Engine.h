#pragma once
#include "Voice.h"

namespace knock
{
struct Settings
{
    std::array<Strike, things> strike; double vary = 0, bend = 1;
    struct { bool on = false; double low = 30, high = 8000; } filter;
    double drive = 0, wobble = 0, echo = 0, echoTime = .3, again = .4, plate = 0, plateTime = 2, output = 1;
    Settings() { for (int i = 0; i < things; ++i) strike[(size_t) i] = standard (i); }
};

/** The barrel: pegs that strike as it turns. A row for each thing, and up to sixteen places round it. */
struct Barrel
{
    static constexpr int places = 16;
    /** Calls f (sample, place) for each place that comes to the top within the next n samples. from: where the barrel is now, in places. each: places a sample. swing: how late every other place is, 0 to 1. */
    template <typename F> static void turn (double from, double each, int n, int round, double swing, F&& f)
    {
        if (each <= 0) return; const double end = from + each * n; const auto late = [&] (int64_t k) { return (double) k + (k & 1 ? swing / 3 : 0.0); };
        for (auto k = (int64_t) std::floor (from) - 1; (double) k <= end + 1; ++k) { const double at = std::ceil ((late (k) - from) / each - 1e-3); if (at >= 0 && at < n) f ((int) at, (int) (((k % round) + round) % round)); }
    }
};

/** Tape, filter, echo and plate for one side. */
struct Chain { Tape tape; Echo echo; Plate plate; std::array<Biquad, 2> filters; void prepare (double rate, double size) { tape.prepare (rate); echo.prepare (rate); plate.prepare (rate, size); for (auto& f : filters) f.clear(); } };

class Engine
{
public:
    static constexpr int voices = 24;
    void prepare (double r) { rate = r; reset(); }
    void reset() { for (auto& v : voice) v = {}; chance = {}; tick = 0; fresh = true; side[0].prepare (rate, 1); side[1].prepare (rate, 1.063); amount = {}; blows = 0; }
    /** hard: 0 to 1. ratio: for tunes, on top of the thing's own pitch. */
    void on (int kind, double hard, const Settings& s, double ratio = 1)
    {
        if (kind < 0 || kind >= things || hard <= 0) return; auto p = s.strike[(size_t) kind]; p.pitch *= ratio;
        if (s.vary > 0) { p.pitch *= std::pow (2.0, .35 * s.vary * chance.bell() / 12); p.place = std::clamp (p.place + .10 * s.vary * chance.bell(), 0.0, 1.0); p.stick = std::clamp (p.stick + .12 * s.vary * chance.bell(), 0.0, 1.0); hard *= std::clamp (1 + .15 * s.vary * chance.bell(), .4, 1.5); }
        int best = 0; double least = 1e9; for (int i = 0; i < voices; ++i) { auto& v = voice[(size_t) i]; if (v.sounding() && thing (v.kind).one == thing (kind).one) v.cut (.03); const double much = v.sounding() ? v.loudness() + 1 / (1 + 20 * v.agedSeconds()) : -1; if (much < least) { least = much; best = i; } }
        voice[(size_t) best].start (kind, p, hard, rate, s.vary > 0 ? ++blows : 0);
    }
    void allOff() { for (auto& v : voice) v.cut (.004); }
    Pair next (const Settings& s) { if (tick == 0) control (s); tick = (tick + 1) % 16; Pair sum; for (auto& v : voice) if (v.sounding()) sum.add (v.next (s.bend)); return { through (side[0], sum.left, s), through (side[1], sum.right, s) }; }
    int sounding() const { int n = 0; for (auto& v : voice) n += v.sounding(); return n; }
    double loudness (int kind) const { double m = 0; for (auto& v : voice) if (kind < 0 || v.kind == kind) m = std::max (m, v.loudness()); return m; }
private:
    double through (Chain& k, double y, const Settings& s)
    {
        if (amount[0] > 1e-4) { double f = y; for (auto& b : k.filters) f = b.next (f); y += amount[0] * (f - y); }
        { const double t = k.tape.next (y * 2, amount[6]); if (amount[1] > 1e-4) y += amount[1] * (.5 * t * makeup - y); }
        const double dry = y; y += amount[2] * k.echo.next (dry, s.echoTime, s.again) + amount[3] * .16 * k.plate.next (dry); y *= amount[4];
        const double m = std::abs (y); return m < .7 ? y : std::copysign (.7 + .3 * std::tanh ((m - .7) / .3), y);
    }
    void control (const Settings& s)
    {
        const double k = fresh ? 1 : towards (.015, rate / 16), goal[] = { s.filter.on ? 1.0 : 0.0, s.drive > 0 || s.wobble > 0 ? 1.0 : 0.0, s.echo, s.plate, s.output, s.drive, s.wobble }; fresh = false; for (size_t i = 0; i < amount.size(); ++i) amount[i] += k * (goal[i] - amount[i]);
        const double d = .3 + 2.4 * amount[5]; makeup = 1 + 1.3 * amount[5];
        for (auto& q : side) { q.tape.set (d, mix (12000, 4200, std::min (1.0, amount[5]))); q.plate.last (s.plateTime); if (s.filter.on || amount[0] > 1e-4) { const auto keep = [] (Biquad& b, auto set) { const double a = b.z1, c = b.z2; set (b); b.z1 = a; b.z2 = c; }; keep (q.filters[0], [&] (Biquad& b) { const double w = 2 * pi * std::min (s.filter.low, rate * .45) / rate, c = std::cos (w), a = std::sin (w) / 1.41421356; b.set ((1 + c) / 2, -(1 + c), (1 + c) / 2, 1 + a, -2 * c, 1 - a); }); keep (q.filters[1], [&] (Biquad& b) { b.low (s.filter.high, rate); }); } }
    }
    std::array<Voice, voices> voice; Random chance; Chain side[2]; std::array<double, 7> amount {}; double rate = 48000, makeup = 1; int tick = 0; uint32_t blows = 0; bool fresh = true;
};
}
