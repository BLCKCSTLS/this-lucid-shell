// Sample analysis: plain C++. Turns a recording into playable material.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <memory>
#include <vector>
#include "DubPartials.h"

namespace nm {

constexpr int kShapePoints = 512, kTableBits = 18, kTableSize = 1 << kTableBits, kLevels = 4;

struct SampleData {
    std::vector<float> l, r;                        // the recording (empty for the built-in sound)
    double rate = 48000;
    int rootNote = 60;                              // key that plays the original pitch
    std::vector<float> table[2][kLevels];           // spectral "clone": endless loop, one per channel and octave range
    std::array<float, kShapePoints> contour {};     // loudness curve, -1..1
    std::array<float, kShapePoints> cycle {};       // one waveform cycle, -1..1
};

// in-place radix-2 FFT, sign = -1 forward, +1 inverse (unscaled)
inline void fft(std::vector<float>& re, std::vector<float>& im, int sign) {
    const size_t n = re.size();
    for (size_t i = 1, j = 0; i < n; ++i) {
        size_t bit = n >> 1;
        for (; j & bit; bit >>= 1) j ^= bit;
        j ^= bit;
        if (i < j) { std::swap(re[i], re[j]); std::swap(im[i], im[j]); }
    }
    for (size_t len = 2; len <= n; len <<= 1) {
        const double ang = sign * 6.283185307179586 / (double) len, wr = std::cos(ang), wi = std::sin(ang);
        for (size_t i = 0; i < n; i += len) {
            double cr = 1, ci = 0;
            for (size_t k = 0; k < len / 2; ++k) {
                const size_t a = i + k, b = a + len / 2;
                const float vr = (float) (re[b] * cr - im[b] * ci), vi = (float) (re[b] * ci + im[b] * cr);
                re[b] = re[a] - vr; im[b] = im[a] - vi; re[a] += vr; im[a] += vi;
                const double t = cr * wr - ci * wi; ci = cr * wi + ci * wr; cr = t;
            }
        }
    }
}

// magnitude per table bin -> looping tables with random phases
inline void buildTables(SampleData& s, const std::vector<float>& mag) {
    uint32_t seed = 0x51f0aa17u;
    auto uni = [&seed] { seed ^= seed << 13; seed ^= seed >> 17; seed ^= seed << 5; return (float) (seed >> 8) / 16777216.f; };
    for (int c = 0; c < 2; ++c) {
        std::vector<float> phase((size_t) kTableSize / 2);
        for (auto& p : phase) p = uni() * 6.2831853f;
        float gain = 0;
        for (int lv = 0; lv < kLevels; ++lv) {
            std::vector<float> re((size_t) kTableSize, 0.f), im((size_t) kTableSize, 0.f);
            const int top = (kTableSize / 2 - 1) >> lv;      // fewer highs for higher notes, avoids aliasing
            for (int i = 8; i < top; ++i) { re[(size_t) i] = mag[(size_t) i] * std::cos(phase[(size_t) i]); im[(size_t) i] = mag[(size_t) i] * std::sin(phase[(size_t) i]); }
            fft(re, im, 1);
            if (lv == 0) {
                double sum = 0; for (float x : re) sum += (double) x * x;
                gain = 0.22f / (float) std::sqrt(sum / kTableSize + 1e-20);
            }
            for (auto& x : re) x *= gain;
            s.table[c][lv] = std::move(re);
        }
    }
}

inline std::shared_ptr<SampleData> builtInSound() {
    auto s = std::make_shared<SampleData>();
    std::vector<float> mag((size_t) kTableSize / 2, 0.f);
    const float binHz = 48000.f / (float) kTableSize;
    for (const auto& p : kDubPartials) {
        const float centre = p[0] / binHz, width = std::max(1.5f, centre * 0.004f);
        for (int i = (int) (centre - 3 * width); i <= (int) (centre + 3 * width); ++i)
            if (i > 0 && i < kTableSize / 2) { const float d = ((float) i - centre) / width; mag[(size_t) i] += p[1] * std::exp(-d * d) / std::sqrt(width); }
    }
    buildTables(*s, mag);
    return s;
}

// returns 0 unless the recording is clearly a single pitched note
inline double detectPitch(const std::vector<float>& m, double rate) {
    const int n = 4096, minLag = (int) (rate / 1500.0), maxLag = (int) (rate / 40.0);
    if ((int) m.size() < n + maxLag + 1) return 0;
    double found[3] {}; int good = 0;
    for (int w = 0; w < 3; ++w) {
        const size_t at = (size_t) ((double) (m.size() - (size_t) (n + maxLag)) * (0.15 + 0.3 * w));
        std::vector<double> d((size_t) maxLag + 1, 1.0);
        double running = 0;
        for (int lag = 1; lag <= maxLag; ++lag) {
            double sum = 0;
            for (int i = 0; i < n; i += 2) { const double e = m[at + (size_t) i] - m[at + (size_t) (i + lag)]; sum += e * e; }
            running += sum;
            d[(size_t) lag] = running > 0 ? sum * lag / running : 1.0;
        }
        for (int lag = std::max(2, minLag); lag < maxLag; ++lag)
            if (d[(size_t) lag] < 0.12) {
                while (lag + 1 < maxLag && d[(size_t) lag + 1] < d[(size_t) lag]) ++lag;
                found[good++] = rate / lag; break;
            }
    }
    if (good < 3) return 0;
    std::sort(found, found + 3);
    return found[2] / found[0] < 1.06 ? found[1] : 0;
}

inline std::shared_ptr<SampleData> analyse(std::vector<float> l, std::vector<float> r, double rate) {
    if (l.size() < 2048 || l.size() != r.size() || rate < 8000) return nullptr;
    auto s = std::make_shared<SampleData>();
    s->rate = rate;
    const size_t len = l.size();
    std::vector<float> mono(len);
    float peak = 0;
    for (size_t i = 0; i < len; ++i) { mono[i] = 0.5f * (l[i] + r[i]); peak = std::max({ peak, std::fabs(l[i]), std::fabs(r[i]) }); }
    if (peak < 1e-4f) return nullptr;
    for (size_t i = 0; i < len; ++i) { l[i] *= 0.8f / peak; r[i] *= 0.8f / peak; }

    const double f0 = detectPitch(mono, rate);
    if (f0 > 0) s->rootNote = (int) std::lround(69 + 12 * std::log2(f0 / 440.0));

    // average power spectrum of the whole recording
    constexpr int n = 16384;
    std::vector<double> power(n / 2 + 1, 0.0);
    const size_t hop = std::max<size_t>(n / 4, len / 400);
    for (size_t at = 0; at == 0 || at + n <= len; at += hop) {
        std::vector<float> re(n, 0.f), im(n, 0.f);
        for (size_t i = 0; i < n && at + i < len; ++i) re[i] = mono[at + i] * (0.5f - 0.5f * std::cos(6.2831853f * (float) i / n));
        fft(re, im, -1);
        for (size_t i = 0; i <= n / 2; ++i) power[i] += (double) re[i] * re[i] + (double) im[i] * im[i];
    }
    std::vector<float> mag((size_t) kTableSize / 2, 0.f);
    const double ratio = (double) n / kTableSize;
    for (int i = 0; i < kTableSize / 2; ++i) {
        const double x = i * ratio; const int a = (int) x;
        if (a + 1 <= n / 2) mag[(size_t) i] = (float) std::sqrt(power[(size_t) a] + (power[(size_t) a + 1] - power[(size_t) a]) * (x - a));
    }
    buildTables(*s, mag);                    // tables are read at this recording's own rate

    float lo = 1e9f, hi = 0;
    for (int p = 0; p < kShapePoints; ++p) {
        const size_t a = len * (size_t) p / kShapePoints, b = std::max(a + 1, len * (size_t) (p + 1) / kShapePoints);
        double e = 0; for (size_t i = a; i < b && i < len; ++i) e += (double) mono[i] * mono[i];
        const float v = (float) std::sqrt(e / (double) (b - a));
        s->contour[(size_t) p] = v; lo = std::min(lo, v); hi = std::max(hi, v);
    }
    for (auto& v : s->contour) v = hi > lo ? 2.f * (v - lo) / (hi - lo) - 1.f : 0.f;

    // one cycle: from a rising zero crossing near the middle
    const size_t period = (size_t) std::max(32.0, std::min((double) len / 4, rate / (f0 > 0 ? f0 : 90.0)));
    size_t start = len / 2;
    while (start + 1 < len - period - 1 && !(mono[start] <= 0 && mono[start + 1] > 0)) ++start;
    start = std::min(start, len - period - 2);
    float cmax = 1e-6f;
    for (int p = 0; p < kShapePoints; ++p) {
        const double x = (double) start + (double) period * p / kShapePoints; const size_t a = (size_t) x;
        s->cycle[(size_t) p] = mono[a] + (mono[a + 1] - mono[a]) * (float) (x - (double) a);
    }
    const float tilt = s->cycle[kShapePoints - 1] - s->cycle[0];
    for (int p = 0; p < kShapePoints; ++p) { s->cycle[(size_t) p] -= tilt * (float) p / kShapePoints; cmax = std::max(cmax, std::fabs(s->cycle[(size_t) p])); }
    for (auto& v : s->cycle) v /= cmax;

    s->l = std::move(l); s->r = std::move(r);
    return s;
}

} // namespace nm
