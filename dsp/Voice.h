#pragma once
#include "Things.h"
#include "Treatment.h"
#include <xmmintrin.h>

namespace knock
{
struct Pair { double left = 0, right = 0; void add (Pair p, double g = 1) { left += g * p.left; right += g * p.right; } };

/** How one thing is set up. The middle of stick, 0.5, and 1 for pitch and ring, are as first made. */
struct Strike { double pitch = 1, ring = 1, stick = .5 /* 0 felt, 1 bare wood */, place = .5, bend = 0 /* semitones */, level = 1, side = .5; };
inline Strike standard (int kind) { Strike s; s.place = thing (kind).place; s.bend = thing (kind).bend; s.side = thing (kind).side; return s; }

/** One blow, as its tones. */
class Voice
{
public:
    static constexpr int most = 28;
    void start (int which, const Strike& p, double hard, double sampleRate, uint32_t luck)
    {
        rate = sampleRate; kind = which; const double h = std::clamp (hard, 0.0, 1.0); auto b = blow (kind, std::clamp (p.place, 0.0, 1.0), h); const double touch = b.touch * std::pow (10.0, .5 - p.stick);
        count = 0; age = 0; tick = 0; fading = -1; peak = 0; last = -1; glide = b.glide * h; settle = b.settle; bend = p.bend; pitch = p.pitch; on = true;
        Random q; q.s = 77u + 131u * (uint32_t) kind + luck * 2654435u; q.even(); double sum = 0;
        for (auto& t : b.tones) if (count < most && t.hertz * pitch < rate * .45) { const auto n = (size_t) count++; const double a = t.much * push (t.hertz * pitch, touch), turn = .6 * q.even() - .3; hz[n] = t.hertz; die[n] = 6.9078 / (t.die * p.ring); x[n] = (float) (a * std::sin (turn)); y[n] = (float) (a * std::cos (turn)); sum += a * a; }
        // A soft stick wakes fewer tones. They are made as strong together, so that sticks differ in sound and not in loudness.
        const double loud = .42 * thing (kind).loud * p.level * std::pow (std::max (.02, h), 1.3) / std::sqrt (sum + 1e-12); for (int i = 0; i < count; ++i) { x[(size_t) i] *= (float) loud; y[(size_t) i] *= (float) loud; }
        kick = x; kick2 = y; again = b.again; later = b.later > 0 ? (int) (b.later * rate) : -1;
        while (count % 4) { const auto n = (size_t) count++; hz[n] = 0; die[n] = 1; x[n] = y[n] = kick[n] = kick2[n] = 0; }
        rise = 1 / (std::max (3e-5, touch * .35) * rate); grit = {}; grit.s = 91u + 17u * (uint32_t) kind + luck * 40503u; grit.even();
        const double top = std::min (b.high * std::pow (3.0, p.stick - .5), rate * .45); noise = loud * b.scuff * (.5 + p.stick) / std::sqrt ((top - b.low) / (rate / 2)); noiseFall = std::exp (-6.9078 / (b.die * rate)); noiseNow = noise; noiseRise = 1 / (.0002 * rate);
        low.clear(); high.clear(); low.low (top, rate); { const double w = 2 * pi * b.low / rate, q1 = std::cos (w), a = std::sin (w) / 1.41421356; high.set ((1 + q1) / 2, -(1 + q1), (1 + q1) / 2, 1 + a, -2 * q1, 1 - a); }
        const double across = std::clamp (p.side, 0.0, 1.0); left = std::cos (across * pi / 2) * 1.41421356; right = std::sin (across * pi / 2) * 1.41421356;
    }
    bool sounding() const { return on; }
    void cut (double seconds) { if (on && fading < 0) { fading = 1; fade = 1 / std::max (1.0, seconds * rate); } }
    double loudness() const { return on ? peak : 0; }
    double agedSeconds() const { return age / rate; }
    int kind = 0;

    Pair next (double wheel)
    {
        if (! on) return {};
        if (tick == 0) control (wheel);
        if (later >= 0 && later-- == 0) { for (int i = 0; i < count; ++i) { x[(size_t) i] += (float) again * kick[(size_t) i]; y[(size_t) i] += (float) again * kick2[(size_t) i]; } noiseNow += again * noise; }
        tick = (tick + 1) % 16; __m128 all = _mm_setzero_ps();
        for (int i = 0; i < count; i += 4)
        {
            const auto n = (size_t) i; const __m128 X = _mm_loadu_ps (&x[n]), Y = _mm_loadu_ps (&y[n]), C = _mm_loadu_ps (&c[n]), S = _mm_loadu_ps (&s[n]), nx = _mm_add_ps (_mm_mul_ps (X, C), _mm_mul_ps (Y, S));
            all = _mm_add_ps (all, X); _mm_storeu_ps (&y[n], _mm_sub_ps (_mm_mul_ps (Y, C), _mm_mul_ps (X, S))); _mm_storeu_ps (&x[n], nx);
        }
        alignas (16) float p[4]; _mm_store_ps (p, all); double v = (double) p[0] + p[1] + p[2] + p[3]; if (age * rise < 14) v *= 1 - std::exp (-age * rise);
        if (noiseNow > 1e-6) { v += high.next (low.next (grit.bell())) * noiseNow * (age * noiseRise < 14 ? 1 - std::exp (-age * noiseRise) : 1); noiseNow *= noiseFall; }
        if (fading >= 0) { v *= fading; fading -= fade; if (fading <= 0) on = false; }
        ++age; peak = std::max (std::abs (v), peak * .9995); return { v * left, v * right };
    }
private:
    void control (double wheel)
    {
        const double t = age / rate, way = std::clamp (t / .28, 0.0, 1.0), go = pitch * wheel * (1 + glide * std::exp (-t / settle)) * (bend != 0 ? std::pow (2.0, bend * way * way * (3 - 2 * way) / 12) : 1);
        if (std::abs (go / last - 1) > 1e-5) { last = go; for (int i = 0; i < count; ++i) { const auto n = (size_t) i; const double w = 2 * pi * hz[n] * go / rate; if (w > 2.9) { c[n] = s[n] = 0; continue; } const double q = std::exp (-die[n] / rate); c[n] = (float) (q * std::cos (w)); s[n] = (float) (q * std::sin (w)); } }
        if (++rest < 16) return; rest = 0; float left_ = 0; for (int i = 0; i < count; ++i) left_ += std::abs (x[(size_t) i]) + std::abs (y[(size_t) i]); if (left_ < 1.5e-5f && noiseNow < 1e-5 && t > .01) on = false;
    }
    std::array<float, most> x {}, y {}, c {}, s {}, kick {}, kick2 {}; std::array<double, most> hz {}, die {}; Biquad low, high; Random grit;
    int count = 0, tick = 0, rest = 0, later = -1; bool on = false; double rate = 48000, pitch = 1, bend = 0, glide = 0, settle = .05, last = -1, age = 0, rise = 0, noise = 0, noiseNow = 0, noiseFall = 0, noiseRise = 0, left = 1, right = 1, fading = -1, fade = 0, peak = 0, again = 0;
};
}
