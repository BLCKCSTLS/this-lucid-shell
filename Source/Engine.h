// This Lucid Shell sound engine. Plain C++ with no framework code, so it can be tested on its own.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <vector>
#include "Sample.h"

namespace nm {

constexpr float kPi = 3.14159265358979f;

// ---------------------------------------------------------------- parameters
//      id            name            min     max      default  centre(0 = linear)
#define NM_PARAMS(X) \
    X(saw,        "Strings",      0.f,    1.f,     0.7f,   0.f)    \
    X(detune,     "Detune",       0.f,    1.f,     0.45f,  0.f)    \
    X(pulse,      "Pulse",        0.f,    1.f,     0.25f,  0.f)    \
    X(sub,        "Depth",        0.f,    1.f,     0.35f,  0.f)    \
    X(air,        "Breath",       0.f,    1.f,     0.1f,   0.f)    \
    X(choir,      "Choir",        0.f,    1.f,     0.2f,   0.f)    \
    X(cutoff,     "Cutoff",       60.f,   12000.f, 1400.f, 900.f)  \
    X(reso,       "Resonance",    0.f,    0.9f,    0.15f,  0.f)    \
    X(bloom,      "Bloom",        0.f,    1.f,     0.35f,  0.f)    \
    X(drift,      "Drift",        0.f,    1.f,     0.35f,  0.f)    \
    X(attack,     "Attack",       0.005f, 12.f,    1.2f,   1.5f)   \
    X(decay,      "Decay",        0.05f,  12.f,    3.f,    2.f)    \
    X(sustain,    "Sustain",      0.f,    1.f,     0.8f,   0.f)    \
    X(release,    "Release",      0.05f,  20.f,    4.f,    3.f)    \
    X(tide,       "Tide",         0.f,    1.f,     0.f,    0.f)    \
    X(tideRate,   "Tide Rate",    0.f,    4.f,     2.f,    0.f)    \
    X(glint,      "Glints",       0.f,    1.f,     0.15f,  0.f)    \
    X(glintRate,  "Glint Rate",   0.f,    3.f,     2.f,    0.f)    \
    X(haze,       "Haze",         0.f,    1.f,     0.25f,  0.f)    \
    X(chorus,     "Chorus",       0.f,    1.f,     0.5f,   0.f)    \
    X(memory,     "Memory",       0.f,    1.f,     0.2f,   0.f)    \
    X(echoMix,    "Echo",         0.f,    1.f,     0.3f,   0.f)    \
    X(echoTime,   "Echo Time",    0.f,    4.f,     1.f,    0.f)    \
    X(echoFb,     "Repeats",      0.f,    0.92f,   0.45f,  0.f)    \
    X(space,      "Reverb",       0.f,    1.f,     0.45f,  0.f)    \
    X(size,       "Size",         0.f,    1.f,     0.65f,  0.f)    \
    X(dark,       "Darkness",     0.f,    1.f,     0.55f,  0.f)    \
    X(shimmer,    "Shimmer",      0.f,    1.f,     0.2f,   0.f)    \
    X(volume,     "Volume",       -36.f,  12.f,    0.f,    0.f)    \
    X(smpLevel,   "Level",        0.f,    1.f,     0.f,    0.f)    \
    X(smpMode,    "Sample Mode",  0.f,    3.f,     0.f,    0.f)    \
    X(smpPos,     "Position",     0.f,    1.f,     0.f,    0.f)    \
    X(smpLen,     "Length",       0.f,    1.f,     1.f,    0.f)    \
    X(smpTune,    "Tune",         -24.f,  24.f,    0.f,    0.f)    \
    X(lfo1Shape,  "LFO 1 Shape",  0.f,    8.f,     0.f,    0.f)    \
    X(lfo1Target, "LFO 1 Target", 0.f,    12.f,    1.f,    0.f)    \
    X(lfo1Sync,   "LFO 1 Sync",   0.f,    8.f,     0.f,    0.f)    \
    X(lfo1Rate,   "Rate",         0.02f,  20.f,    0.25f,  1.f)    \
    X(lfo1Depth,  "Depth",        0.f,    1.f,     0.f,    0.f)    \
    X(lfo2Shape,  "LFO 2 Shape",  0.f,    8.f,     1.f,    0.f)    \
    X(lfo2Target, "LFO 2 Target", 0.f,    12.f,    4.f,    0.f)    \
    X(lfo2Sync,   "LFO 2 Sync",   0.f,    8.f,     0.f,    0.f)    \
    X(lfo2Rate,   "Rate",         0.02f,  20.f,    0.1f,   1.f)    \
    X(lfo2Depth,  "Depth",        0.f,    1.f,     0.f,    0.f)

enum Param {
#define X(id, ...) p_##id,
    NM_PARAMS(X)
#undef X
    kNumParams
};

struct ParamInfo { const char* id; const char* name; float min, max, def, centre; };
inline const ParamInfo kParams[kNumParams] = {
#define X(id, name, mn, mx, df, c) { #id, name, mn, mx, df, c },
    NM_PARAMS(X)
#undef X
};
// names for the stepped parameters, separated by '|'; nullptr for continuous ones
inline const char* choiceNames(int p) {
    switch (p) {
        case p_tideRate:  return "1/16|1/8|1/4|1/2|1 bar";
        case p_glintRate: return "1/16|1/8|3/16|1/4";
        case p_echoTime:  return "1/8|3/16|1/4|3/8|1/2";
        case p_smpMode:   return "Loop|Cloud|Clone|Dub Chord";
        case p_lfo1Shape: case p_lfo2Shape:
            return "Sine|Triangle|Saw Up|Saw Down|Square|Random Steps|Random Smooth|Sample Contour|Sample Wave";
        case p_lfo1Target: case p_lfo2Target:
            return "Off|Cutoff|Pitch|Volume|Pan|Sample Position|Detune|Choir|Haze|Memory|Echo|Reverb|Shimmer";
        case p_lfo1Sync: case p_lfo2Sync:
            return "Free (Rate)|4 bars|2 bars|1 bar|1/2|1/4|1/8|1/16|Sample length";
        default: return nullptr;
    }
}
inline bool isChoice(int p) { return choiceNames(p) != nullptr; }
inline const float kLfoBeats[] = { 0.f, 16.f, 8.f, 4.f, 2.f, 1.f, 0.5f, 0.25f, 0.f };
// lengths in quarter notes
inline const float kTideBeats[]  = { 0.25f, 0.5f, 1.f, 2.f, 4.f };
inline const float kGlintBeats[] = { 0.25f, 0.5f, 0.75f, 1.f };
inline const float kEchoBeats[]  = { 0.5f, 0.75f, 1.f, 1.5f, 2.f };

// ---------------------------------------------------------------- presets
struct Setting { int param; float value; };
struct Preset { const char* name; std::vector<Setting> settings; };

inline const std::vector<Preset>& presets()
{
    static const std::vector<Preset> list = {
        { "Sea Fog", { {p_volume,2} } },
        { "Night Ferry", { {p_saw,.8f},{p_detune,.6f},{p_sub,.55f},{p_cutoff,800},{p_attack,2.5f},{p_release,7},{p_tide,.35f},{p_tideRate,2},{p_haze,.45f},{p_echoTime,3},{p_echoFb,.55f},{p_dark,.7f},{p_glint,.1f},{p_volume,-2.5f} } },
        { "Drowned Choir", { {p_saw,.25f},{p_pulse,0},{p_choir,.9f},{p_air,.25f},{p_cutoff,2200},{p_attack,3},{p_release,8},{p_memory,.45f},{p_space,.65f},{p_size,.85f},{p_shimmer,.3f},{p_glint,0},{p_volume,2.0f} } },
        { "Harbour Lights", { {p_saw,.4f},{p_pulse,.4f},{p_choir,.1f},{p_cutoff,1800},{p_attack,.4f},{p_release,5},{p_glint,.75f},{p_glintRate,2},{p_echoMix,.5f},{p_echoFb,.6f},{p_shimmer,.25f},{p_volume,2.0f} } },
        { "Wall of Rain", { {p_saw,1},{p_detune,.8f},{p_pulse,.5f},{p_cutoff,2600},{p_haze,.9f},{p_chorus,.8f},{p_attack,.8f},{p_release,5},{p_space,.55f},{p_air,.3f},{p_glint,.1f},{p_volume,-8.0f} } },
        { "Undertow", { {p_saw,.5f},{p_sub,.9f},{p_pulse,.45f},{p_choir,0},{p_cutoff,380},{p_reso,.45f},{p_bloom,.75f},{p_drift,.7f},{p_attack,3.5f},{p_release,9},{p_memory,.4f},{p_dark,.8f},{p_shimmer,0},{p_glint,0},{p_volume,-1.5f} } },
        { "Northern Halo", { {p_saw,.55f},{p_detune,.3f},{p_choir,.45f},{p_cutoff,3200},{p_attack,4},{p_release,10},{p_space,.7f},{p_size,.95f},{p_shimmer,.7f},{p_dark,.35f},{p_glint,.25f},{p_glintRate,3} } },
        { "Slow Arrival", { {p_cutoff,300},{p_bloom,1},{p_attack,9},{p_decay,10},{p_sustain,1},{p_release,14},{p_drift,.55f},{p_memory,.35f},{p_size,.9f},{p_space,.6f},{p_saw,.85f},{p_volume,-0.5f} } },
        { "Tidal Pulse", { {p_saw,.9f},{p_pulse,.35f},{p_cutoff,1600},{p_attack,.15f},{p_release,3},{p_tide,.85f},{p_tideRate,1},{p_echoTime,1},{p_echoMix,.4f},{p_haze,.4f},{p_glint,.3f},{p_glintRate,0},{p_volume,-0.5f} } },
        { "Faded Photograph", { {p_saw,.35f},{p_pulse,.6f},{p_air,.4f},{p_cutoff,950},{p_drift,.9f},{p_haze,.65f},{p_chorus,.9f},{p_memory,.75f},{p_echoMix,.35f},{p_dark,.65f},{p_shimmer,.1f},{p_attack,1.5f},{p_volume,-6.0f} } },
        { "Deep Chamber", { {p_saw,0},{p_pulse,0},{p_sub,.15f},{p_air,.05f},{p_choir,0},{p_smpLevel,.9f},{p_smpMode,3},{p_cutoff,1500},{p_attack,.6f},{p_release,6},{p_echoTime,1},{p_echoMix,.4f},{p_echoFb,.6f},{p_haze,.2f},{p_glint,0},{p_memory,.1f},{p_dark,.6f},{p_shimmer,.05f},{p_lfo1Depth,.22f},{p_lfo1Rate,.12f},{p_volume,0} } },
        { "Shell Breathing", { {p_saw,.7f},{p_choir,.35f},{p_cutoff,900},{p_attack,2},{p_release,7},{p_lfo1Shape,0},{p_lfo1Target,1},{p_lfo1Sync,2},{p_lfo1Depth,.4f},{p_lfo2Shape,6},{p_lfo2Target,4},{p_lfo2Rate,.3f},{p_lfo2Depth,.5f},{p_volume,1} } },
        { "Sample Loop", { {p_saw,0},{p_pulse,0},{p_sub,0},{p_air,0},{p_choir,0},{p_smpLevel,.9f},{p_smpMode,0},{p_cutoff,9000},{p_bloom,0},{p_attack,.05f},{p_release,3},{p_haze,0},{p_chorus,.15f},{p_memory,0},{p_glint,0},{p_echoMix,.15f},{p_space,.25f},{p_shimmer,0},{p_dark,.3f},{p_volume,1} } },
        { "Sample Cloud", { {p_saw,0},{p_pulse,0},{p_sub,.1f},{p_air,0},{p_choir,0},{p_smpLevel,.9f},{p_smpMode,1},{p_smpPos,.3f},{p_smpLen,.6f},{p_cutoff,5000},{p_attack,2},{p_release,8},{p_space,.6f},{p_size,.85f},{p_lfo1Shape,1},{p_lfo1Target,5},{p_lfo1Rate,.05f},{p_lfo1Depth,.6f},{p_glint,0},{p_volume,2} } },
        { "Sample Clone", { {p_saw,.15f},{p_pulse,0},{p_air,0},{p_choir,0},{p_smpLevel,.9f},{p_smpMode,2},{p_cutoff,4000},{p_attack,2},{p_release,8},{p_shimmer,.25f},{p_lfo1Shape,7},{p_lfo1Target,1},{p_lfo1Sync,8},{p_lfo1Depth,.35f},{p_glint,0},{p_volume,1} } },
    };
    return list;
}

inline std::array<float, kNumParams> presetValues(int index)
{
    std::array<float, kNumParams> v{};
    for (int i = 0; i < kNumParams; ++i) v[(size_t) i] = kParams[i].def;
    for (const auto& s : presets()[(size_t) index].settings) v[(size_t) s.param] = s.value;
    return v;
}

// ---------------------------------------------------------------- small DSP blocks
struct Rng {
    uint32_t s = 0x9e3779b9u;
    float uni()  { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return (float) (s >> 8) * (1.f / 16777216.f); }
    float bi()   { return uni() * 2.f - 1.f; }
};

struct Svf {                       // topology-preserving state variable filter
    float ic1 = 0, ic2 = 0, g = 0.1f, k = 1.4f, a1 = 0, a2 = 0, a3 = 0;
    void set(float hz, float q, float sr) {
        g = std::tan(kPi * std::min(hz, sr * 0.45f) / sr); k = 1.f / q;
        a1 = 1.f / (1.f + g * (g + k)); a2 = g * a1; a3 = g * a2;
    }
    void step(float x, float& bp, float& lp) {
        const float v3 = x - ic2;
        bp = a1 * ic1 + a2 * v3;
        lp = ic2 + a2 * ic1 + a3 * v3;
        ic1 = 2.f * bp - ic1; ic2 = 2.f * lp - ic2;
    }
    float low(float x)  { float b, l; step(x, b, l); return l; }
    float band(float x) { float b, l; step(x, b, l); return b * k; }
    void reset() { ic1 = ic2 = 0; }
};

struct Delay {
    std::vector<float> d; int w = 0, mask = 0;
    void init(int minLength) { int n = 1; while (n < minLength + 4) n <<= 1; d.assign((size_t) n, 0.f); mask = n - 1; w = 0; }
    void push(float x) { d[(size_t) w] = x; w = (w + 1) & mask; }
    float read(float delay) const {             // delay >= 1 sample
        const int i = (int) delay; const float f = delay - (float) i;
        const float a = d[(size_t) ((w - i) & mask)], b = d[(size_t) ((w - i - 1) & mask)];
        return a + (b - a) * f;
    }
    void clear() { std::fill(d.begin(), d.end(), 0.f); }
};

inline float polyBlep(float t, float dt) {
    if (t < dt)       { t /= dt;             return t + t - t * t - 1.f; }
    if (t > 1.f - dt) { t = (t - 1.f) / dt;  return t * t + t + t + 1.f; }
    return 0.f;
}
inline float wrap(float x) { return x - std::floor(x); }

// ---------------------------------------------------------------- voice
struct Voice {
    enum Stage { Off, Attack, Decay, Release, Kill };
    Stage stage = Off;
    int note = -1, pendingNote = -1;
    float pendingVel = 0, vel = 0, env = 0, freq = 440;
    bool keyDown = false, pedalHeld = false;
    uint64_t age = 0;

    float phase[5] {}, inc[5] {}, pulsePhase = 0, pulseInc = 0, width = 0.5f, subPhase = 0, subInc = 0;
    float lfoA = 0, lfoB = 0, rateA = 0.1f, rateB = 0.07f;
    double loopTime = 0, tablePos = 0;
    float ratio = 1, grainPhase[4] {};
    double grainStart[4] {};
    Svf fl, fr, breath, formant[3];
    Rng rng;

    void start(int n, float v, uint64_t order) {
        const bool wasOff = stage == Off;
        note = n; vel = v; age = order; keyDown = true; pedalHeld = false; stage = Attack; pendingNote = -1;
        freq = 440.f * std::pow(2.f, (float) (n - 69) / 12.f);
        if (wasOff) {
            env = 0;
            for (auto& p : phase) p = rng.uni();
            pulsePhase = rng.uni(); subPhase = 0; lfoA = rng.uni(); lfoB = rng.uni();
            fl.reset(); fr.reset(); breath.reset(); for (auto& f : formant) f.reset();
        }
        if (wasOff) {
            loopTime = 0; tablePos = rng.uni() * (float) kTableSize;
            for (int i = 0; i < 4; ++i) { grainPhase[i] = 0.25f * (float) i; grainStart[i] = -1; }
        }
        rateA = 0.05f + 0.17f * rng.uni(); rateB = 0.03f + 0.12f * rng.uni();
    }
};

struct Lfo { float phase = 0, from = 0, to = 0.4f, value = 0; };
struct Glint { float phase = 0, mod = 0, inc = 0, env = 0, attack = 0, gl = 0, gr = 0; };

// ---------------------------------------------------------------- engine
class Engine {
public:
    // Swaps in a new recording and hands the old one back, so it is freed outside the audio thread.
    void setSample(std::shared_ptr<const SampleData>& next) {
        sample.swap(next);
        for (auto& v : voices) { v.loopTime = 0; for (auto& g : v.grainStart) g = -1; }
    }
    void setBuiltIn(std::shared_ptr<const SampleData> s) { builtIn = std::move(s); }

    static constexpr int kVoices = 16, kGlints = 10, kControl = 32;

    void prepare(double sampleRate) {
        sr = (float) sampleRate;
        for (int i = 0; i < 2; ++i) { chorusLine[i].init((int) (0.05f * sr)); echoLine[i].init((int) (4.2f * sr)); preDelay[i].init((int) (0.1f * sr)); }
        memLine.init((int) (4.5f * sr));
        const float apMs[2][4] = { { 4.7f, 3.6f, 12.7f, 9.3f }, { 5.1f, 3.9f, 11.9f, 8.7f } };
        for (int c = 0; c < 2; ++c) for (int i = 0; i < 4; ++i) { apLen[c][i] = apMs[c][i] * 0.001f * sr; ap[c][i].init((int) apLen[c][i] + 2); }
        for (auto& l : fdn) l.init((int) (0.17f * sr));
        shiftLine.init((int) (0.2f * sr));
        for (int i = 0; i < kVoices; ++i) voices[(size_t) i].rng.s = 0x1234567u + (uint32_t) i * 7919u;
        smoothCoef = 1.f - std::exp(-1.f / (0.03f * sr));
        reset();
    }

    void reset() {
        for (auto& v : voices) { v.stage = Voice::Off; v.env = 0; v.keyDown = v.pedalHeld = false; v.pendingNote = -1; }
        for (auto& g : glints) g.env = 0;
        for (int i = 0; i < 2; ++i) { chorusLine[i].clear(); echoLine[i].clear(); preDelay[i].clear(); for (auto& a : ap[i]) a.clear(); echoLp[i] = echoHp[i] = hazeLp[i] = dcX[i] = dcY[i] = 0; }
        memLine.clear(); shiftLine.clear(); for (auto& l : fdn) l.clear();
        for (auto& x : fdnLp) x = 0;
        for (auto& x : fdnHp) x = 0;
        shimmerOut = shimmerLp = shiftPhase = 0; controlCount = 0;
        grain[0] = { 0.f, 1.f }; grain[1] = { 0.5f, 0.5f };
        for (auto& o : mod) o = 0;
        for (auto& f : lfo) f = Lfo {};
        pitchMod = cutoffMod = panMod = 0; volTarget = volNow = 1; panNow = 0;
        sustainPedal = false; bend = 0; wheel = 0; tideGain = 1; echoTimeNow = 0;
        snap = true;
    }

    void setParam(int p, float v) { target[(size_t) p] = std::min(kParams[p].max, std::max(kParams[p].min, v)); }

    // beatPosition < 0 means the host is stopped: keep free-running
    void setTransport(double newBpm, double beatPosition) {
        if (newBpm > 20 && newBpm < 400) bpm = (float) newBpm;
        if (beatPosition >= 0) beats = beatPosition;
    }

    void noteOn(int note, float velocity) {
        for (auto& v : voices)          // same key again: retrigger its voice
            if (v.stage != Voice::Off && v.stage != Voice::Kill && v.note == note) { v.start(note, velocity, ++order); return; }
        for (auto& v : voices)
            if (v.stage == Voice::Off) { v.start(note, velocity, ++order); return; }
        Voice* best = nullptr; float bestScore = 1e30f;
        for (auto& v : voices) {
            if (v.stage == Voice::Kill) continue;
            const float score = (v.keyDown || v.pedalHeld) ? 10.f + (float) v.age * 1e-9f : v.env;
            if (score < bestScore) { bestScore = score; best = &v; }
        }
        if (best == nullptr) best = &voices[0];
        best->stage = Voice::Kill; best->pendingNote = note; best->pendingVel = velocity; best->age = ++order;
    }
    void noteOff(int note) {
        for (auto& v : voices) {
            if (v.pendingNote == note) v.pendingNote = -1;
            if (v.stage != Voice::Off && v.note == note && v.keyDown) {
                v.keyDown = false;
                if (sustainPedal) v.pedalHeld = true; else if (v.stage != Voice::Kill) v.stage = Voice::Release;
            }
        }
    }
    void setSustainPedal(bool down) {
        sustainPedal = down;
        if (! down) for (auto& v : voices) if (v.pedalHeld) { v.pedalHeld = false; if (v.stage != Voice::Off && v.stage != Voice::Kill) v.stage = Voice::Release; }
    }
    void allNotesOff() { sustainPedal = false; for (auto& v : voices) { v.keyDown = v.pedalHeld = false; v.pendingNote = -1; if (v.stage != Voice::Off) v.stage = Voice::Release; } }
    void setPitchBend(float semitones) { bend = semitones; }
    void setModWheel(float amount) { wheel = amount; }

    void process(float* outL, float* outR, int numSamples) {
        if (snap) { cur = target; echoTimeNow = echoSeconds(); controlCount = 0; snap = false; }
        for (int n = 0; n < numSamples; ++n) {
            for (int i = 0; i < kNumParams; ++i) cur[(size_t) i] += (target[(size_t) i] - cur[(size_t) i]) * smoothCoef;
            if (controlCount == 0) updateControl();
            controlCount = (controlCount + 1) % kControl;

            float l = 0, r = 0;
            renderVoices(l, r);
            volNow += (volTarget - volNow) * smoothCoef * 4.f; panNow += (panMod - panNow) * smoothCoef * 4.f;
            l *= volNow * std::min(1.f, 1.f - panNow); r *= volNow * std::min(1.f, 1.f + panNow);
            tide(l, r);
            renderGlints(l, r);
            haze(l, r);
            chorus(l, r);
            memory(l, r);
            echo(l, r);
            reverb(l, r);
            output(l, r);
            outL[n] = l; outR[n] = r;
            beats += bpm / 60.0 / sr;
        }
    }

private:
    float val(int p) const { return std::min(kParams[p].max, std::max(kParams[p].min, cur[(size_t) p] + mod[(size_t) p])); }

    float lfoShape(int shape, float ph, const Lfo& f) const {
        switch (shape) {
            case 0: return std::sin(2 * kPi * ph);
            case 1: return 1.f - 4.f * std::fabs(wrap(ph + 0.25f) - 0.5f);
            case 2: return 2.f * ph - 1.f;
            case 3: return 1.f - 2.f * ph;
            case 4: return ph < 0.5f ? 1.f : -1.f;
            case 5: return f.to;
            case 6: return f.from + (f.to - f.from) * (0.5f - 0.5f * std::cos(kPi * ph));
            default: break;
        }
        if (sample == nullptr) return std::sin(2 * kPi * ph);         // no recording loaded yet
        const auto& t = shape == 7 ? sample->contour : sample->cycle;
        const float x = ph * (float) kShapePoints; const int i = (int) x % kShapePoints;
        return t[(size_t) i] + (t[(size_t) ((i + 1) % kShapePoints)] - t[(size_t) i]) * (x - std::floor(x));
    }

    void updateLfos(float dt) {
        for (auto& o : mod) o = 0;
        pitchMod = cutoffMod = panMod = 0; volTarget = 1;
        for (int n = 0; n < 2; ++n) {
            const int base = n == 0 ? p_lfo1Shape : p_lfo2Shape;     // shape, target, sync, rate, depth
            const int shape = choice(base), dest = choice(base + 1), sync = choice(base + 2);
            auto& f = lfo[n];
            float ph;
            if (sync >= 1 && sync <= 7) {
                const double c = beats / kLfoBeats[sync]; ph = (float) (c - std::floor(c));
            } else {
                float hz = cur[(size_t) (base + 3)];
                if (sync == 8 && sample != nullptr && ! sample->l.empty()) hz = (float) (sample->rate / (double) sample->l.size());
                ph = wrap(f.phase + hz * dt);
            }
            if (ph < f.phase - 0.5f) { f.from = f.to; f.to = lfoRng[n].bi(); }
            f.phase = ph;
            const float v = lfoShape(shape, ph, f), depth = cur[(size_t) (base + 4)], x = v * depth;
            f.value = x;
            switch (dest) {
                case 1:  cutoffMod += x * 3.f; break;
                case 2:  pitchMod += x * depth * 12.f; break;
                case 3:  volTarget *= 1.f - depth * (0.5f - 0.5f * v); break;
                case 4:  panMod += x; break;
                case 5:  mod[p_smpPos] += x * 0.5f; break;
                case 6:  mod[p_detune] += x * 0.6f; break;
                case 7:  mod[p_choir] += x; break;
                case 8:  mod[p_haze] += x * 0.6f; break;
                case 9:  mod[p_memory] += x * 0.6f; break;
                case 10: mod[p_echoMix] += x * 0.6f; break;
                case 11: mod[p_space] += x * 0.5f; break;
                case 12: mod[p_shimmer] += x * 0.6f; break;
                default: break;
            }
        }
    }

    // one frame of the recording (or its clone) for this voice
    void renderSample(Voice& v, int mode, float& l, float& r) {
        const SampleData* s = mode == 3 ? builtIn.get() : sample.get();
        if (s == nullptr) return;
        if (mode >= 2) {
            const double inc = (double) v.ratio * s->rate / sr;
            int lv = 0; while (lv < kLevels - 1 && inc > (double) (1 << lv) * 1.05) ++lv;
            v.tablePos += inc; while (v.tablePos >= kTableSize) v.tablePos -= kTableSize;
            const int i = (int) v.tablePos, j = (i + 1) & (kTableSize - 1); const float f = (float) (v.tablePos - i);
            const auto& a = s->table[0][lv]; const auto& b = s->table[1][lv];
            l = a[(size_t) i] + (a[(size_t) j] - a[(size_t) i]) * f;
            r = b[(size_t) i] + (b[(size_t) j] - b[(size_t) i]) * f;
            return;
        }
        const int size = (int) s->l.size();
        if (size < 2) return;
        auto read = [&](double at, float gain) {
            const double c = std::min((double) size - 1.001, std::max(0.0, at));
            const int i = (int) c; const float f = (float) (c - i);
            l += (s->l[(size_t) i] + (s->l[(size_t) i + 1] - s->l[(size_t) i]) * f) * gain;
            r += (s->r[(size_t) i] + (s->r[(size_t) i + 1] - s->r[(size_t) i]) * f) * gain;
        };
        const double step = (double) v.ratio * s->rate / sr;
        if (mode == 0) {                                   // crossfaded loop
            const double start = val(p_smpPos) * std::max(0.0, size - 0.2 * s->rate);
            const double span = std::max(std::min(0.2 * s->rate, (double) size), (size - start) * val(p_smpLen));
            const double fade = std::min(0.25 * span, 0.5 * s->rate), period = span - fade;
            while (v.loopTime >= period) v.loopTime -= period;
            if (v.loopTime < fade) {
                const float x = (float) (v.loopTime / fade) * kPi * 0.5f;
                read(start + v.loopTime, std::sin(x)); read(start + period + v.loopTime, std::cos(x));
            } else read(start + v.loopTime, 1.f);
            v.loopTime += step;
        } else {                                           // cloud of short overlapping grains
            const double grainLen = (0.06 + 0.5 * val(p_smpLen)) * s->rate;
            for (int i = 0; i < 4; ++i) {
                v.grainPhase[i] += (float) (s->rate / sr / grainLen);
                if (v.grainPhase[i] >= 1.f || v.grainStart[i] < 0) {
                    if (v.grainPhase[i] >= 1.f) v.grainPhase[i] -= 1.f;
                    v.grainStart[i] = std::max(0.0, val(p_smpPos) * (size - grainLen) + v.rng.bi() * 0.12 * s->rate);
                }
                const float w = std::sin(kPi * v.grainPhase[i]);
                read(v.grainStart[i] + v.grainPhase[i] * grainLen * v.ratio, w * w * 0.6f);
            }
        }
    }
    int choice(int p) const { return (int) std::lround(target[(size_t) p]); }
    float echoSeconds() const { return std::min(4.f, kEchoBeats[choice(p_echoTime)] * 60.f / bpm); }

    void updateControl() {
        const float dt = (float) kControl / sr;
        const float drift = val(p_drift);
        static const float spread[5] = { -1.f, -0.53f, 0.f, 0.49f, 0.96f };
        updateLfos(dt);
        const float detuneNow = val(p_detune), tune = val(p_smpTune);
        const SampleData* src = choice(p_smpMode) == 3 ? builtIn.get() : sample.get();
        const int root = src != nullptr ? src->rootNote : 60;
        for (auto& v : voices) {
            if (v.stage == Voice::Off) continue;
            v.ratio = std::min(8.f, std::pow(2.f, ((float) (v.note - root) + tune + bend + pitchMod) / 12.f));
            v.lfoA = wrap(v.lfoA + v.rateA * dt); v.lfoB = wrap(v.lfoB + v.rateB * dt);
            const float a = std::sin(2 * kPi * v.lfoA), b = std::sin(2 * kPi * v.lfoB);
            const float f = v.freq * std::pow(2.f, (bend + pitchMod + a * drift * 0.09f) / 12.f);
            for (int i = 0; i < 5; ++i) v.inc[i] = std::min(0.45f, f * std::pow(2.f, spread[i] * detuneNow * 32.f / 1200.f) / sr);
            v.pulseInc = std::min(0.45f, f * std::pow(2.f, b * detuneNow * 6.f / 1200.f) / sr);
            v.width = 0.5f + 0.38f * b;
            v.subInc = f * 0.5f / sr;
            // Bloom: the filter opens along with the envelope
            const float open = val(p_bloom) * (v.env * 2.6f - 1.3f) + wheel * 2.5f + drift * b * 0.6f + v.vel * 0.8f - 0.4f + cutoffMod;
            const float cut = std::min(16000.f, std::max(40.f, val(p_cutoff) * std::pow(2.f, open) * std::pow(v.freq / 261.6f, 0.35f)));
            const float q = 0.6f + val(p_reso) * 5.f;
            v.fl.set(cut * (1.f + 0.04f * a), q, sr); v.fr.set(cut * (1.f - 0.04f * a), q, sr);
            v.breath.set(std::min(9000.f, f * 4.f), 6.f, sr);
            const float m = 0.5f + 0.5f * a;                  // vowel moves between "ooh" and "aah"
            v.formant[0].set(320.f + 410.f * m, 6.f, sr);
            v.formant[1].set(800.f + 290.f * m, 8.f, sr);
            v.formant[2].set(2400.f + 200.f * b, 10.f, sr);
        }
        chorusRate[0] = 0.23f; chorusRate[1] = 0.31f;
        const float t60 = 1.5f * std::pow(20.f, val(p_size));          // 1.5 s to 30 s
        const float scale = 0.55f + 1.0f * val(p_size);
        static const float ms[8] = { 31.3f, 37.9f, 43.7f, 53.1f, 61.7f, 71.3f, 79.9f, 89.3f };
        float meanSq = 0;
        for (int i = 0; i < 8; ++i) {
            fdnLen[i] = ms[i] * scale * 0.001f * sr;
            fdnGain[i] = std::pow(10.f, -3.f * ms[i] * scale * 0.001f / t60);
            meanSq += fdnGain[i] * fdnGain[i] / 8.f;
        }
        fdnInput = std::sqrt(std::max(0.02f, 1.f - meanSq));           // keeps level steady at long decays
        dampCoef = 1.f - std::exp(-2 * kPi * (11000.f * std::pow(0.11f, val(p_dark))) / sr);
        echoCoef = 1.f - std::exp(-2 * kPi * (6500.f * std::pow(0.25f, val(p_dark))) / sr);
        outGain = std::pow(10.f, val(p_volume) / 20.f);
    }

    void renderVoices(float& outL, float& outR) {
        const float saw = val(p_saw), pul = val(p_pulse), sub = val(p_sub), air = val(p_air), cho = val(p_choir);
        const float smpLevel = val(p_smpLevel);
        const int mode = choice(p_smpMode);
        for (auto& v : voices) {
            if (v.stage == Voice::Off) continue;
            switch (v.stage) {
                case Voice::Attack:  v.env += (1.25f - v.env) * (1.6f / (val(p_attack) * sr)); if (v.env >= 1.f) { v.env = 1.f; v.stage = Voice::Decay; } break;
                case Voice::Decay:   v.env += (val(p_sustain) - v.env) * (3.f / (val(p_decay) * sr)); break;
                case Voice::Release: v.env -= v.env * (4.6f / (val(p_release) * sr)); if (v.env < 2e-4f) { v.stage = Voice::Off; v.env = 0; } break;
                case Voice::Kill:
                    v.env -= 1.f / (0.008f * sr);
                    if (v.env <= 0) {
                        v.env = 0; v.stage = Voice::Off;
                        if (v.pendingNote >= 0) v.start(v.pendingNote, v.pendingVel, v.age);
                    }
                    break;
                default: break;
            }
            if (v.stage == Voice::Off) continue;

            float l = 0, r = 0, centre = 0;
            static const float pan[5] = { 0.1f, 0.75f, 0.5f, 0.25f, 0.9f };
            for (int i = 0; i < 5; ++i) {
                v.phase[i] += v.inc[i]; if (v.phase[i] >= 1.f) v.phase[i] -= 1.f;
                const float s = 2.f * v.phase[i] - 1.f - polyBlep(v.phase[i], v.inc[i]);
                l += s * (1.f - pan[i]); r += s * pan[i];
                if (i == 2) centre = s;
            }
            l *= saw * 0.45f; r *= saw * 0.45f;

            v.pulsePhase += v.pulseInc; if (v.pulsePhase >= 1.f) v.pulsePhase -= 1.f;
            const float p = (v.pulsePhase < v.width ? 1.f : -1.f) + polyBlep(v.pulsePhase, v.pulseInc)
                            - polyBlep(wrap(v.pulsePhase - v.width + 1.f), v.pulseInc) - (2.f * v.width - 1.f);
            l += p * pul * 0.4f; r += p * pul * 0.4f;

            if (smpLevel > 0.001f) {
                float sl = 0, sr2 = 0;
                renderSample(v, mode, sl, sr2);
                l += sl * smpLevel * 1.8f; r += sr2 * smpLevel * 1.8f;
            }

            l = v.fl.low(l); r = v.fr.low(r);

            v.subPhase += v.subInc; if (v.subPhase >= 1.f) v.subPhase -= 1.f;
            const float s = std::sin(2 * kPi * v.subPhase) * sub * 0.6f;
            const float noise = v.rng.bi();
            const float br = v.breath.band(noise) * air * 0.9f;
            const float src = centre + noise * 0.15f;
            const float voxA = v.formant[0].band(src), voxB = v.formant[1].band(src), voxC = v.formant[2].band(src);
            const float vox = cho * 1.3f;
            l += s + br + vox * (voxA + 0.7f * voxB + 0.15f * voxC);
            r += s - br * 0.3f + vox * (0.8f * voxA + 0.55f * voxB + 0.3f * voxC);

            const float amp = v.env * v.env * (0.35f + 0.65f * v.vel) * 0.16f;
            outL += l * amp; outR += r * amp;
        }
    }

    void tide(float& l, float& r) {
        const double len = kTideBeats[choice(p_tideRate)];
        const float ph = (float) (beats / len - std::floor(beats / len));
        const float want = 1.f - val(p_tide) * std::exp(-4.5f * ph);
        tideGain += (want - tideGain) * std::min(1.f, 220.f / sr);     // about 5 ms, so no clicks
        l *= tideGain; r *= tideGain;
    }

    void renderGlints(float& l, float& r) {
        const long long tick = (long long) std::floor(beats / kGlintBeats[choice(p_glintRate)]);
        if (tick != lastTick) {
            lastTick = tick;
            int held[kVoices], count = 0;
            for (auto& v : voices) if (v.stage != Voice::Off && (v.keyDown || v.pedalHeld)) held[count++] = v.note;
            const float amount = val(p_glint);
            if (count > 0 && amount > 0.01f && glintRng.uni() < 0.25f + 0.7f * amount) {
                auto& g = glints[(size_t) (nextGlint++ % kGlints)];
                const int note = held[(int) (glintRng.uni() * (float) count) % count] + (glintRng.uni() < 0.7f ? 12 : 24);
                g.inc = std::min(0.2f, 440.f * std::pow(2.f, (float) (note - 69) / 12.f) / sr);
                g.phase = g.mod = 0; g.env = 1; g.attack = 0;
                const float pan = 0.15f + 0.7f * glintRng.uni(), level = 0.11f * amount * (0.5f + 0.5f * glintRng.uni());
                g.gl = level * std::cos(pan * kPi * 0.5f); g.gr = level * std::sin(pan * kPi * 0.5f);
            }
        }
        const float fall = 1.f - 3.5f / sr;
        for (auto& g : glints) {
            if (g.env < 1e-4f) continue;
            g.phase = wrap(g.phase + g.inc); g.mod = wrap(g.mod + g.inc * 2.f);
            g.attack = std::min(1.f, g.attack + 1.f / (0.006f * sr));
            const float s = std::sin(2 * kPi * g.phase + 1.2f * g.env * std::sin(2 * kPi * g.mod)) * g.env * g.attack;
            g.env *= fall;
            l += s * g.gl; r += s * g.gr;
        }
    }

    void haze(float& l, float& r) {
        const float amt = val(p_haze);
        const float drive = 1.f + 14.f * amt * amt, makeup = 0.5f / std::tanh(0.5f * drive) * (1.f - 0.25f * amt);
        float* x[2] = { &l, &r };
        for (int c = 0; c < 2; ++c) {
            const float wet = std::tanh(*x[c] * drive) * makeup;
            hazeLp[c] += (wet - hazeLp[c]) * (1.f - 0.6f * amt);
            *x[c] += (hazeLp[c] - *x[c]) * std::min(1.f, amt * 2.f);
        }
    }

    void chorus(float& l, float& r) {
        float* x[2] = { &l, &r };
        for (int c = 0; c < 2; ++c) {
            chorusPhase[c] = wrap(chorusPhase[c] + chorusRate[c] / sr);
            chorusLine[c].push(*x[c]);
            const float a = chorusLine[c].read((0.012f + 0.004f * std::sin(2 * kPi * chorusPhase[c])) * sr);
            const float b = chorusLine[c].read((0.021f + 0.005f * std::sin(2 * kPi * (chorusPhase[c] + 0.37f))) * sr);
            const float amt = val(p_chorus);
            *x[c] = *x[c] * (1.f - 0.25f * amt) + (a + b) * 0.42f * amt;
        }
    }

    // Memory: overlapping slices of what you just played, running backwards, some an octave down
    void memory(float& l, float& r) {
        memLine.push(0.5f * (l + r));
        const float len = 1.3f * sr;
        float m[2] = { 0, 0 };
        for (int i = 0; i < 2; ++i) {
            auto& g = grain[i];
            g.pos += 1.f / len;
            if (g.pos >= 1.f) { g.pos -= 1.f; g.speed = glintRng.uni() < 0.55f ? 0.5f : 1.f; }
            const float w = std::sin(kPi * g.pos);
            m[i] = memLine.read(2.f + (1.f + g.speed) * g.pos * len) * w * w;
        }
        const float amt = val(p_memory) * 1.3f;
        l += (m[0] * 0.9f + m[1] * 0.35f) * amt;
        r += (m[1] * 0.9f + m[0] * 0.35f) * amt;
    }

    void echo(float& l, float& r) {
        echoTimeNow += (echoSeconds() - echoTimeNow) * (2.5f / sr);      // tape-like glide
        wow = wrap(wow + 0.37f / sr);
        const float d = std::max(2.f, echoTimeNow * sr + std::sin(2 * kPi * wow) * 0.0011f * sr);
        const float a = echoLine[0].read(d), b = echoLine[1].read(d);
        const float fb = val(p_echoFb);
        const float in[2] = { 0.5f * (l + r) + b * fb, a * fb };        // ping-pong
        for (int c = 0; c < 2; ++c) {
            echoLp[c] += (in[c] - echoLp[c]) * echoCoef;
            echoHp[c] += (echoLp[c] - echoHp[c]) * (750.f / sr);
            echoLine[c].push(std::tanh(echoLp[c] - echoHp[c]));
        }
        const float mix = val(p_echoMix);
        l += a * mix; r += b * mix;
    }

    static float allpass(Delay& d, float len, float x) {
        const float z = d.read(len), v = x + 0.62f * z;
        d.push(v);
        return z - 0.62f * v;
    }

    void reverb(float& l, float& r) {
        const float shim = val(p_shimmer) * 0.55f;
        float in[2] = { l, r };
        for (int c = 0; c < 2; ++c) {
            preDelay[c].push(in[c] + shimmerOut * shim);
            float x = preDelay[c].read(0.028f * sr);
            for (int i = 0; i < 4; ++i) x = allpass(ap[c][i], apLen[c][i], x);
            in[c] = x;
        }
        fdnMod = wrap(fdnMod + 0.11f / sr);
        const float m1 = std::sin(2 * kPi * fdnMod) * 0.0007f * sr, m2 = std::cos(2 * kPi * fdnMod) * 0.0007f * sr;
        float y[8];
        for (int i = 0; i < 8; ++i) {
            const float raw = fdn[i].read(fdnLen[i] + ((i & 1) ? m1 : m2) * ((i & 2) ? 1.f : -1.f));
            fdnLp[i] += (raw - fdnLp[i]) * dampCoef;
            fdnHp[i] += (fdnLp[i] - fdnHp[i]) * (250.f / sr);
            y[i] = fdnLp[i] - fdnHp[i] * 0.85f;
        }
        const float wetL = (y[0] - y[2] + y[4] - y[6]) * 0.9f, wetR = (y[1] - y[3] + y[5] - y[7]) * 0.9f;
        for (int h = 1; h < 8; h <<= 1)                     // Hadamard mixing
            for (int i = 0; i < 8; i += h * 2)
                for (int j = i; j < i + h; ++j) { const float a = y[j], b = y[j + h]; y[j] = a + b; y[j + h] = a - b; }
        for (int i = 0; i < 8; ++i)
            fdn[i].push(y[i] * 0.35355339f * fdnGain[i] + in[i & 1] * fdnInput);

        // shimmer: feed an octave-up copy of the tail back into the reverb
        shiftLine.push(0.5f * (wetL + wetR));
        const float window = 0.09f * sr;
        shiftPhase = wrap(shiftPhase + 1.f / window);
        float up = 0;
        for (int i = 0; i < 2; ++i) {
            const float p = wrap(shiftPhase + 0.5f * (float) i), w = std::sin(kPi * p);
            up += shiftLine.read(2.f + (1.f - p) * window) * w * w;
        }
        shimmerLp += (up - shimmerLp) * std::min(1.f, 2 * kPi * 4500.f / sr);
        shimmerOut = std::tanh(shimmerLp);

        const float mix = val(p_space);
        const float dry = std::cos(mix * kPi * 0.42f), wet = std::sin(mix * kPi * 0.5f) * 1.2f;
        l = l * dry + wetL * wet; r = r * dry + wetR * wet;
    }

    void output(float& l, float& r) {
        float* x[2] = { &l, &r };
        for (int c = 0; c < 2; ++c) {
            const float in = *x[c] * outGain * 1.4f;
            const float y = in - dcX[c] + (1.f - 30.f / sr) * dcY[c];
            dcX[c] = in; dcY[c] = y;
            const float a = std::fabs(y);                    // soft ceiling just under full scale
            const float z = a <= 0.7f ? a : 0.7f + 0.28f * std::tanh((a - 0.7f) / 0.28f);
            *x[c] = std::copysign(z, y);
        }
    }

    struct Grain { float pos, speed; };
    std::shared_ptr<const SampleData> sample, builtIn;
    std::array<float, kNumParams> mod {};
    Lfo lfo[2];
    Rng lfoRng[2] { { 0x1f123bb5u }, { 0x6a09e667u } };
    float pitchMod = 0, cutoffMod = 0, panMod = 0, panNow = 0, volTarget = 1, volNow = 1;
    float sr = 44100, bpm = 110, bend = 0, wheel = 0, smoothCoef = 0.001f;
    double beats = 0;
    bool snap = true, sustainPedal = false;
    int controlCount = 0, nextGlint = 0;
    long long lastTick = 0;
    uint64_t order = 0;
    std::array<float, kNumParams> target = presetValues(0), cur = presetValues(0);
    std::array<Voice, kVoices> voices;
    std::array<Glint, kGlints> glints;
    Rng glintRng;
    float tideGain = 1, hazeLp[2] {}, chorusPhase[2] {}, chorusRate[2] {}, outGain = 1, dcX[2] {}, dcY[2] {};
    Delay chorusLine[2], memLine, echoLine[2], preDelay[2], ap[2][4], fdn[8], shiftLine;
    Grain grain[2] {};
    float echoLp[2] {}, echoHp[2] {}, echoTimeNow = 0, echoCoef = 0.5f, wow = 0;
    float apLen[2][4] {}, fdnLen[8] {}, fdnGain[8] {}, fdnLp[8] {}, fdnHp[8] {}, fdnInput = 0.3f, fdnMod = 0, dampCoef = 0.5f;
    float shimmerOut = 0, shimmerLp = 0, shiftPhase = 0;
};

} // namespace nm
