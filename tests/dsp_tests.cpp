// The engine's promises, measured. dsp_tests write folder: leaves each thing there as raw 32-bit sound, for trial/against.py.
#include "Engine.h"
#include <chrono>
#include <cstdio>
#include <functional>
#include <string>
using namespace knock; using Sound = std::vector<double>;
static int failures = 0;
static void check (bool ok, const std::string& what, double v = 0) { std::printf ("%s  %s: %.4g\n", ok ? "ok  " : "FAIL", what.c_str(), v); failures += ! ok; }
static double peak (const Sound& y) { double m = 0; for (double v : y) m = std::max (m, std::abs (v)); return m; }
static double rms (const Sound& y, size_t a, size_t b) { double t = 0; b = std::min (b, y.size()); for (auto i = a; i < b; ++i) t += y[i] * y[i]; return std::sqrt (t / (double) std::max<size_t> (1, b - a)); }
static double dB (double x) { return 20 * std::log10 (x + 1e-12); }
static double at (const Sound& y, double hz, double from, double to, double rate = 48000) { double c = 0, s = 0, n = 0; const auto a = (size_t) (from * rate), b = std::min (y.size(), (size_t) (to * rate)); for (auto i = a; i < b; ++i) { const double w = .5 - .5 * std::cos (2 * pi * (double) (i - a) / (double) (b - a)); c += w * y[i] * std::cos (2 * pi * hz * (double) i / rate); s += w * y[i] * std::sin (2 * pi * hz * (double) i / rate); n += w; } return 2 * std::sqrt (c * c + s * s) / n; }
static double loudest (const Sound& y, double lo, double hi, double from, double to) { double best = 0, f = 0; for (double h = lo; h < hi; h *= 1.004) if (const double v = at (y, h, from, to); v > best) { best = v; f = h; } return f; }
static double gone (const Sound& y) { double all = 0, left = 0; for (double v : y) all += v * v; for (size_t i = y.size(); i-- > 0;) { left += y[i] * y[i]; if (left > 1e-4 * all) return (double) i / 48; } return 0; }        // ms until 40 dB of it are spent
static Sound run (double seconds, const Settings& s, const std::function<void (Engine&, int)>& hands, double rate = 48000) { Engine e; e.prepare (rate); Sound y; for (int i = 0; i < seconds * rate; ++i) { hands (e, i); const auto p = e.next (s); y.push_back ((p.left + p.right) / 2); } return y; }
static Sound one (int kind, const Settings& s = {}, double hard = .8, double seconds = 2, double rate = 48000, double ratio = 1) { return run (seconds, s, [&] (Engine& e, int i) { if (i == 0) e.on (kind, hard, s, ratio); }, rate); }
int main (int argc, char** argv)
{
    _mm_setcsr (_mm_getcsr() | 0x8040);
    if (argc > 2) { for (int k = 0; k < things; ++k) { Settings s; s.strike[(size_t) k].bend = 0; s.strike[(size_t) k].side = .5; const auto y = one (k, s, 1, 2.2); std::vector<float> f; for (double v : y) f.push_back ((float) v); if (auto* o = std::fopen ((std::string (argv[2]) + "/" + std::to_string (k) + ".f32").c_str(), "wb")) { std::fwrite (f.data(), 4, f.size(), o); std::fclose (o); } } return 0; }
    check (peak (run (.3, {}, [] (Engine&, int) {})) == 0, "silent until struck");
    const double spent[] { 675, 227, 153, 94, 0, 492, 75, 55, 114, 400, 0, 21, 47, 136, 140, 127, 104, 93 };             // ms, in the trials
    for (int k = 0; k < things; ++k)
    {
        const std::string name = thing (k).name; const auto y = one (k); check (std::abs (y[0]) < .02 && peak (y) > .2 && peak (y) < .72, name + " starts from nothing and is loud enough, peak", peak (y)); if (spent[k] > 0) check (std::abs (std::log2 (gone (y) / spent[k])) < .5, "   and is over as soon as in the trials, ms", gone (y));
        double least = 9, most = 0; for (double stick : { 0.0, 1.0 }) for (double place : { 0.0, .5, 1.0 }) for (double pitch : { .5, 2.0 }) { Settings s; auto& p = s.strike[(size_t) k]; p.stick = stick; p.place = place; p.pitch = pitch; const double m = peak (one (k, s, 1, .4)); least = std::min (least, m); most = std::max (most, m); } check (least > .12 && most <= 1, "   whatever the stick, place and pitch, least", least);
        Settings s; const auto soft = one (k, s, .3); check (dB (peak (y) / peak (soft)) > 6, "   softer when struck softly, dB", dB (peak (y) / peak (soft))); s.strike[(size_t) k].ring = 2.5; check (gone (one (k, s, .8, 4)) > 1.4 * gone (y), "   Ring makes it last, ms", gone (one (k, s, .8, 4)));
        Engine e; e.prepare (48000); s = {}; s.strike[(size_t) k].ring = 4; e.on (k, 1, s, .25); int n = 0; for (; n < 48000 * 30 && e.sounding(); ++n) e.next (s); check (n < 48000 * 30, "   and comes to an end, seconds", n / 48000.0);
    }
    {   // Pitches.
        for (auto [k, f] : { std::pair<int, double> { greatDrum, 62 }, { claves, 2480 }, { woodBlock, 880 }, { templeBlock, 420 }, { slitDrum, 138 } }) { const double h = loudest (one (k), f * .8, f * 1.25, k == greatDrum ? .3 : .005, k == greatDrum ? .9 : .1); check (std::abs (h / f - 1) < .02, std::string (thing (k).name) + " is at its pitch, c/s", h); }
        for (int k : { temple1, temple2, temple4, temple5 }) { const double f = thing (k).tone, h = loudest (one (k), f * .8, f * 1.25, .005, .1); check (std::abs (h / f - 1) < .02, std::string (thing (k).name) + " is at its pitch, c/s", h); }
        { const auto y = one (door); double all = 0, knock_ = 0, dull = 0; for (double f = 60; f < 4000; f += 5) { double c = 0, d = 0; for (size_t i = 0; i < 7680; ++i) { c += y[i] * std::cos (2 * pi * f * (double) i / 48000); d += y[i] * std::sin (2 * pi * f * (double) i / 48000); } const double v = c * c + d * d; /* no window: the knock is in the first few ms */ all += v; if (f >= 500 && f < 1400) knock_ += v; if (f < 180) dull += v; } check (knock_ / all > .35 && dull / all < .3, "the door knocks more than it thumps, as real ones do: share from 500 to 1400 c/s", knock_ / all); }
        const double up = loudest (one (slitDrum, {}, .8, 1, 48000, 1.5), 150, 300, .02, .3); check (std::abs (up / 207 - 1) < .015, "a fifth up is a fifth up, c/s", up);
        const auto y = one (greatDrum, {}, 1); const double a = loudest (y, 50, 95, 0, .09), b = loudest (y, 50, 95, .4, .9); check (a > 1.04 * b, "a hard blow starts high and settles", a / b);
        Settings s; s.strike[talkingDrum].bend = 7; const auto t = one (talkingDrum, s, .8); check (loudest (t, 120, 320, .3, .45) > 1.4 * loudest (t, 120, 320, 0, .06), "the talking drum rises as it is squeezed", loudest (t, 120, 320, .3, .45));
        const auto bright = [&] (double stick) { Settings q; q.strike[frameDrum].stick = stick; const auto z = one (frameDrum, q); double hi = 0; for (double f = 500; f < 1500; f += 25) hi += std::pow (at (z, f, 0, .3), 2); return dB (std::sqrt (hi) / at (z, 98, 0, .3)); }; check (bright (1) > bright (0) + 6, "a hard stick is brighter than a soft one, dB", bright (1) - bright (0));
    }
    {   // The barrel.
        std::vector<std::pair<int, int>> whole, parts; const double each = 1 / 5512.5; Barrel::turn (0, each, 200000, 12, 0, [&] (int i, int p) { whole.push_back ({ i, p }); }); int done = 0; for (int n = 1; done < 200000; n = 1 + (n * 37) % 700) { const int m = std::min (n, 200000 - done); Barrel::turn (done * each, each, m, 12, 0, [&] (int i, int p) { parts.push_back ({ done + i, p }); }); done += m; }
        check (whole.size() == 37 && whole == parts, "the barrel strikes at the same samples whatever the block size", (double) whole.size()); check (whole[0] == std::pair (0, 0) && whole[12] == std::pair (66150, 0) && whole[13].second == 1, "and goes round after twelve", whole[12].first);
        std::vector<int> late; Barrel::turn (0, .001, 4000, 16, 1, [&] (int i, int) { late.push_back (i); }); check (late.size() == 4 && late[1] > 1332 && late[1] < 1335 && late[2] == 2000, "swing makes every other one late", late[1]);
    }
    {   // Repeats, rates, one drum at a time, and treatments.
        Settings s; s.drive = .5; s.plate = .4; check (one (handSlap, s) == one (handSlap, s), "two goes are identical"); double worst = 0; for (int k = 0; k < things; ++k) for (double r : { 44100.0, 96000.0 }) { const auto a = one (k), b = one (k, {}, .8, 2, r); worst = std::max (worst, std::abs (dB (rms (a, 0, a.size()) / rms (b, 0, b.size())))); } check (worst < 1, "44.1, 48 and 96 kHz agree, dB", worst);
        s = {}; s.vary = 1; const auto v = run (2, s, [&] (Engine& e, int i) { if (i % 48000 == 0) e.on (woodBlock, .8, s); }); check (Sound (v.begin(), v.begin() + 9000) != Sound (v.begin() + 48000, v.begin() + 57000), "Vary makes each blow differ");
        s = {}; Engine e; e.prepare (48000); for (int i = 0; i < 4; ++i) { e.on (greatDrum, 1, s); for (int j = 0; j < 4800; ++j) e.next (s); } check (e.sounding() == 1, "a new blow stops the last on the same drum", e.sounding());
        s = {}; s.echo = .6; s.echoTime = .4; const auto y = one (claves, s); check (rms (y, 19200, 21600) > .004 && rms (y, 12000, 19000) < 1e-4, "the echo comes when it should", rms (y, 19200, 21600)); s = {}; s.plate = .6; const auto z = one (claves, s); check (rms (z, 24000, 36000) > 50 * rms (one (claves), 24000, 36000) + 1e-4, "the plate rings on", rms (z, 24000, 36000));
        s.echo = s.again = s.drive = s.plate = 1; s.vary = 1; const auto l = run (4, s, [&] (Engine& g, int i) { if (i % 3000 == 0) for (int k = 0; k < things; ++k) if ((i / 3000 + k) % 3 == 0) g.on (k, 1, s); }); check (peak (l) <= 1, "everything at once stays within bounds, peak", peak (l));
        const auto t0 = std::chrono::steady_clock::now(); double sum = 0; Engine g; g.prepare (48000); for (int i = 0; i < 96000; ++i) { if (i % 4800 == 0) for (int k = 0; k < things; ++k) g.on (k, 1, s); sum += g.next (s).left; } const double t = std::chrono::duration<double> (std::chrono::steady_clock::now() - t0).count() / 2; check (t < .2 && std::isfinite (sum), "share of one processor core with everything struck ten times a second", t);
    }
    std::printf ("\n%d failure(s)\n", failures); return failures != 0;
}
