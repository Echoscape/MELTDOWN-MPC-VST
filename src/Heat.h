// Heat.h - Meltdown's distortion stage (ECHOSCAPE). Each stage takes a frequency band out of
// the signal (or the whole signal), drives it through one of 34 distortion types with a short
// feedback loop around it, runs an effect slot, then tone shelves, mid/side width and level, and
// puts it back with the untouched low and high bands.
#pragma once

#include "OxFx.h"

namespace ox {

constexpr int kHeatTypes = 34;
// 17 families; types 17..33 are the "hot" variants of 0..16
inline const char* const kHeatNames[kHeatTypes] = {
    "Warm", "Tube", "Fuzz", "Fold", "Rectify", "Crush", "Clip", "Tape", "Sine", "Harmonics", "Ring", "Dust", "Octave",
    "Sputter", "Diode", "Comb Burn", "Squash",
    "Warm Hot", "Tube Hot", "Fuzz Hot", "Fold Hot", "Rectify Hot", "Crush Hot", "Clip Hot", "Tape Hot", "Sine Hot",
    "Harmonics Hot", "Ring Hot", "Dust Hot", "Octave Hot", "Sputter Hot", "Diode Hot", "Comb Burn Hot", "Squash Hot" };
inline const char* const kHeatCtl[17][3] = {          // what Control 2, 3 and 4 do for each family
    { "Tone", "Bias", "Grit" }, { "Tone", "Bias", "Sag" }, { "Tone", "Gate", "Bite" }, { "Tone", "Folds", "Symmetry" },
    { "Tone", "Full/Half", "Smooth" }, { "Tone", "Rate", "Bits" }, { "Tone", "Knee", "Bias" }, { "Tone", "Wow", "Hiss" },
    { "Tone", "Frequency", "Mix Up" }, { "Tone", "Order", "Even/Odd" }, { "Tone", "Frequency", "Sync" },
    { "Tone", "Density", "Crackle" }, { "Tone", "Octave Mix", "Sub" }, { "Tone", "Hold", "Chaos" },
    { "Tone", "Forward", "Leak" }, { "Tone", "Pitch", "Resonance" }, { "Tone", "Squash", "Air" } };

struct Biquad
{
    float b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0, z1 = 0, z2 = 0;
    void reset() { z1 = z2 = 0; }
    float tick (float x) { const float y = b0 * x + z1; z1 = b1 * x - a1 * y + z2; z2 = b2 * x - a2 * y; return y; }
    void shelf (bool high, double fc, double db, double sr)          // RBJ shelf, S = 1
    {
        const double A = std::pow (10.0, db / 40.0), w = 2 * kPi * fc / sr, c = std::cos (w), s = std::sin (w);
        const double al = s / 2 * std::sqrt (2.0), sq = 2 * std::sqrt (A) * al;
        double B0, B1, B2, A0, A1, A2;
        if (high)
        {
            B0 = A * ((A + 1) + (A - 1) * c + sq); B1 = -2 * A * ((A - 1) + (A + 1) * c); B2 = A * ((A + 1) + (A - 1) * c - sq);
            A0 = (A + 1) - (A - 1) * c + sq; A1 = 2 * ((A - 1) - (A + 1) * c); A2 = (A + 1) - (A - 1) * c - sq;
        }
        else
        {
            B0 = A * ((A + 1) - (A - 1) * c + sq); B1 = 2 * A * ((A - 1) - (A + 1) * c); B2 = A * ((A + 1) - (A - 1) * c - sq);
            A0 = (A + 1) + (A - 1) * c + sq; A1 = -2 * ((A - 1) + (A + 1) * c); A2 = (A + 1) + (A - 1) * c - sq;
        }
        b0 = (float) (B0 / A0); b1 = (float) (B1 / A0); b2 = (float) (B2 / A0); a1 = (float) (A1 / A0); a2 = (float) (A2 / A0);
    }
};

struct HeatSettings
{
    bool on = false;
    int type = 0;
    float c[4] {};                 // Control 1..4 (0..1)
    double timeSec = 0.01;
    float feedback = 0, fbRelease = 0.1f;
    bool fbFollow = false;
    float inGainDb = 0, outGainDb = 0;
    bool inComp = false;
    bool multiBand = false, solo = false, refilter = false;
    float lowHz = 30, highHz = 22000;
    float lowShelfDb = 0, highShelfDb = 0, sideDb = 0, spread = 0, levelDb = 0;
};

class HeatStage
{
public:
    Slot fx;                       // the stage's own effect (configured by the plugin)

    void prepare (double s)
    {
        sr = s;
        uiRel = (float) std::exp (-1.0 / (0.25 * s));
        fbL.prepare ((int) (s * 2.2)); fbR.prepare ((int) (s * 2.2));
        hazeL.prepare ((int) (s * 0.03)); hazeR.prepare ((int) (s * 0.03));
        combL.prepare ((int) (s * 0.05)); combR.prepare ((int) (s * 0.05));
        spreadD.prepare ((int) (s * 0.03));
        fx.prepare (s);
        reset();
    }
    void reset()
    {
        fbL.clear(); fbR.clear(); hazeL.clear(); hazeR.clear(); combL.clear(); combR.clear(); spreadD.clear();
        for (auto* f : { &loL, &loR, &hiL, &hiR, &rfL, &rfR, &rf2L, &rf2R }) f->reset();
        for (auto* b : { &lsL, &lsR, &hsL, &hsR }) b->reset();
        toneL.z = toneR.z = dcL.z = dcR.z = 0;
        env = holdL = holdR = 0; holdNL = holdNR = 0; phase = 0; lastL = lastR = 0;
        fx.reset();
    }

    void configure (const HeatSettings& s)
    {
        st = s;
        loL.set (s.lowHz, 0.5, sr); loR.set (s.lowHz, 0.5, sr);
        hiL.set (std::max (s.highHz, s.lowHz + 1.0f), 0.5, sr); hiR.set (std::max (s.highHz, s.lowHz + 1.0f), 0.5, sr);
        rfL.set (s.lowHz, 0.707, sr); rfR.set (s.lowHz, 0.707, sr); rf2L.set (s.highHz, 0.707, sr); rf2R.set (s.highHz, 0.707, sr);
        lsL.shelf (false, 180.0, s.lowShelfDb, sr); lsR = copyCoef (lsR, lsL);
        hsL.shelf (true, 4500.0, s.highShelfDb, sr); hsR = copyCoef (hsR, hsL);
        const int fam = s.type % 17;
        family = fam;
        hot = s.type >= 17;
        const float heat = std::clamp (s.c[0], 0.0f, 1.0f);
        drive = 1.0f + heat * heat * (hot ? 120.0f : 40.0f);
        makeup = std::min (1.0f, 1.2f / std::sqrt (drive)) * (hot ? 0.85f : 1.0f);      // keep loudness roughly level
        // tone: 0 = open, 1 = dark
        toneL.lowpass (20000.0 * std::pow (0.04, (double) s.c[1]), sr); toneR.a = toneL.a;
        dcL.lowpass (12.0, sr); dcR.a = dcL.a;
        inGain = dbToGain (s.inGainDb);
        outGain = dbToGain (s.outGainDb) * (s.inComp ? 1.0f / std::max (0.05f, inGain) : 1.0f);
        level = dbToGain (s.levelDb);
        side = dbToGain (s.sideDb);
        fbSamples = std::clamp (s.timeSec * sr, 1.0, sr * 2.0);
        envRel = (float) (1.0 - std::exp (-1.0 / (std::max (0.005f, s.fbRelease) * sr)));
        comb = (float) (sr / (80.0 * std::pow (20.0, (double) s.c[2])));   // Comb Burn pitch 80 Hz..1.6 kHz
        ringHz = 30.0 * std::pow (100.0, (double) s.c[2]);
    }

    void process (float& l, float& r)
    {
        if (! st.on) return;
        double lp, bp, hp;
        float lowL = 0, lowR = 0, highL = 0, highR = 0, ml = l, mr = r;
        if (st.multiBand)
        {
            loL.tick (l, lp, bp, hp); lowL = (float) lp;
            loR.tick (r, lp, bp, hp); lowR = (float) lp;
            hiL.tick (l, lp, bp, hp); highL = (float) hp;
            hiR.tick (r, lp, bp, hp); highR = (float) hp;
            ml = l - lowL - highL; mr = r - lowR - highR;
        }
        ml *= inGain; mr *= inGain;
        // feedback loop around the shaper
        float fb = st.feedback;
        if (st.fbFollow)
        {
            const float a = std::fabs (ml) + std::fabs (mr);
            env += (a > env ? 0.2f : envRel) * (a - env);
            fb *= std::min (1.0f, env * 2.0f);
        }
        if (fb > 0.0001f)
        {
            ml += fastTanh (fbL.read (fbSamples) * fb * 1.1f);
            mr += fastTanh (fbR.read (fbSamples) * fb * 1.1f);
        }
        { const float a = (std::fabs (ml) + std::fabs (mr)) * 0.5f * drive; uiDrive = a > uiDrive ? a : uiDrive * uiRel; }
        float yl = shape (ml, 0), yr = shape (mr, 1);
        yl -= dcL.lp (yl); yr -= dcR.lp (yr);                      // remove DC from asymmetric curves
        yl = toneL.lp (yl); yr = toneR.lp (yr);
        fbL.push (yl); fbR.push (yr);
        if (st.refilter && st.multiBand)
        {
            rfL.tick (yl, lp, bp, hp); rf2L.tick (hp, lp, bp, hp); yl = (float) lp;
            rfR.tick (yr, lp, bp, hp); rf2R.tick (hp, lp, bp, hp); yr = (float) lp;
        }
        yl *= outGain; yr *= outGain;
        fx.process (yl, yr);
        yl = hsL.tick (lsL.tick (yl)); yr = hsR.tick (lsR.tick (yr));
        // mid / side: side level and a short time spread on the side signal
        float mid = 0.5f * (yl + yr), sd = 0.5f * (yl - yr) * side;
        if (st.spread > 0.001f)
        {
            spreadD.push (mid);
            sd += (mid - spreadD.read (st.spread * 0.02 * sr)) * 0.5f * st.spread;
        }
        yl = (mid + sd) * level; yr = (mid - sd) * level;
        if (st.solo) { l = yl; r = yr; }
        else { l = lowL + highL + yl; r = lowR + highR + yr; }
    }

public:
    float uiDrive = 0, uiRel = 0.9995f;         // how hard the shaper is pushed (for the visualizer)
    float probe (float x) { return shape (x, 0); }  // transfer curve (for the skin builder)
    void flushUi() { if (uiDrive < 1e-20f) uiDrive = 0; }

private:
    double sr = 44100, fbSamples = 441, phase = 0, ringHz = 300;
    HeatSettings st;
    DelayLine fbL, fbR, hazeL, hazeR, combL, combR, spreadD;
    Svf loL, loR, hiL, hiR, rfL, rfR, rf2L, rf2R;
    Biquad lsL, lsR, hsL, hsR;
    OnePole toneL, toneR, dcL, dcR;
    int family = 0, holdNL = 0, holdNR = 0;
    bool hot = false;
    float drive = 1, makeup = 1, inGain = 1, outGain = 1, level = 1, side = 1, env = 0, envRel = 0.001f, comb = 100;
    float holdL = 0, holdR = 0, lastL = 0, lastR = 0;
    uint32_t rng = 0x12345678u;

    static Biquad copyCoef (Biquad dst, const Biquad& src) { dst.b0 = src.b0; dst.b1 = src.b1; dst.b2 = src.b2; dst.a1 = src.a1; dst.a2 = src.a2; return dst; }
    float rnd() { rng ^= rng << 13; rng ^= rng >> 17; rng ^= rng << 5; return (rng & 0xffffff) / 16777216.0f * 2.0f - 1.0f; }
    static float fold (float x) { x = 0.25f * x + 0.25f; return 4.0f * (std::fabs (x - std::floor (x + 0.5f))) - 1.0f; }   // triangle fold to -1..1

    float shape (float x, int ch)
    {
        const float c3 = st.c[2], c4 = st.c[3];
        const float g = drive;
        float y;
        switch (family)
        {
            case 0:  y = fastTanh (x * g + c3 * 0.6f) - fastTanh (c3 * 0.6f); y += c4 * 0.3f * (fastTanh (x * g * 4.0f) - y); break;     // Warm
            case 1:                                                                                                                       // Tube
            {
                const float b = 0.2f + c3 * 0.6f, v = x * g + b;
                y = (v > 0 ? 1.0f - std::exp (-v) : -1.0f + std::exp (v * (1.4f + c4))) - (1.0f - std::exp (-b));
                break;
            }
            case 2:                                                                                                                       // Fuzz
            {
                const float gate = c3 * 0.05f;
                float v = std::fabs (x) < gate ? 0.0f : x;
                y = std::clamp (v * g * 6.0f, -1.0f, 1.0f);
                y = lerpf (y, fastTanh (v * g * 20.0f), 0.5f + 0.5f * c4);
                break;
            }
            case 3: y = fold (x * g * (1.0f + c3 * 3.0f) + c4 * 0.5f); break;                                                           // Fold
            case 4:                                                                                                                       // Rectify
            {
                const float v = fastTanh (x * g);
                const float half = v > 0 ? v : v * c3 * -1.0f;      // c3: 0 = half, 1 = full wave
                y = lerpf (half * 2.0f - 0.5f, fastTanh (half * 3.0f), c4);
                break;
            }
            case 5:                                                                                                                       // Crush
            {
                int& hn = ch == 0 ? holdNL : holdNR;
                float& h = ch == 0 ? holdL : holdR;
                if (--hn <= 0) { hn = 1 + (int) (c3 * c3 * 40.0f); h = x; }
                const float levels = std::pow (2.0f, 12.0f - c4 * 9.0f) / std::max (1.0f, g * 0.5f);
                y = std::round (fastTanh (h * g * 0.5f) * levels) / levels;
                break;
            }
            case 6:                                                                                                                       // Clip
            {
                const float v = x * g + c4 * 0.3f, knee = 0.05f + c3 * 0.9f;
                y = std::fabs (v) < 1.0f - knee ? v : (v > 0 ? 1.0f - knee + knee * fastTanh ((v - 1.0f + knee) / knee) : -1.0f + knee - knee * fastTanh ((-v - 1.0f + knee) / knee));
                break;
            }
            case 7:                                                                                                                       // Tape
            {
                DelayLine& h = ch == 0 ? hazeL : hazeR;
                h.push (x);
                if (ch == 0) phase += (0.6 + c3 * 3.0) / sr;
                const float w = h.read (40.0 + c3 * 30.0 * (1.0f + fastSin01 (phase)));
                y = fastTanh (w * g * 0.7f) * 1.1f + c4 * 0.02f * rnd();
                break;
            }
            case 8:                                                                                                                       // Sine
            {
                const float v = fastTanh (x * 1.5f) * g * (0.25f + c3);
                y = lerpf (fastSin01 (v * 0.25), fastSin01 (v * 0.5), c4);
                break;
            }
            case 9:                                                                                                                       // Harmonics (Chebyshev)
            {
                const float v = fastTanh (x * g * 0.5f);
                const float t2 = 2 * v * v - 1, t3 = 4 * v * v * v - 3 * v, t4 = 8 * v * v * v * v - 8 * v * v + 1;
                const float even = lerpf (t2, t4, c3), odd = lerpf (v, t3, c3);
                y = lerpf (odd, even * 0.7f, c4) + v * 0.5f;
                break;
            }
            case 10:                                                                                                                      // Ring
            {
                if (ch == 0) phase += ringHz * (1.0 + c4 * std::fabs (x) * 8.0) / sr;
                const float v = fastTanh (x * g * 0.3f);
                y = v * fastSin01 (phase) * 1.4f + v * 0.3f;
                break;
            }
            case 11:                                                                                                                      // Dust
            {
                const float v = fastTanh (x * g * 0.5f);
                const float dens = 0.02f + c3 * 0.5f;
                const float n = (std::fabs (rnd()) < dens) ? rnd() : 0.0f;
                y = v + n * std::fabs (v) * (1.0f + c4 * 3.0f) * 1.5f;
                break;
            }
            case 12:                                                                                                                      // Octave
            {
                const float v = fastTanh (x * g * 0.5f);
                y = lerpf (v, std::fabs (v) * 2.0f - 0.6f, 0.5f + 0.5f * c3);
                float& last = ch == 0 ? lastL : lastR;
                if ((v > 0) != (last > 0)) last = v;            // crude sub flip-flop
                y += c4 * 0.4f * (last > 0 ? 1.0f : -1.0f) * std::fabs (v);
                break;
            }
            case 13:                                                                                                                      // Sputter
            {
                int& hn = ch == 0 ? holdNL : holdNR;
                float& hold = ch == 0 ? holdL : holdR;
                if (--hn <= 0) { hn = 1 + (int) ((c3 * 600.0f + 4.0f) * (1.0f + c4 * rnd())); hold = x; }
                const bool frozen = hn > 1 && std::fabs (rnd()) < 0.7f + c3 * 0.3f;
                y = fastTanh ((frozen ? hold : x) * g * 0.6f);
                break;
            }
            case 14:                                                                                                                      // Diode
            {
                const float v = x * g * 0.5f, vf = 0.1f + c3 * 0.6f;
                y = (v > vf ? fastTanh (v - vf) : v < -vf * 2.0f ? fastTanh (v + vf * 2.0f) * 0.6f : 0.0f) + v * c4 * 0.1f;
                y *= 1.5f;
                break;
            }
            case 15:                                                                                                                      // Comb Burn
            {
                DelayLine& d = ch == 0 ? combL : combR;
                const float v = x + d.read (comb) * (0.5f + c4 * 0.45f);
                y = fastTanh (v * g * 0.4f);
                d.push (y);
                break;
            }
            default:                                                                                                                      // Squash
            {
                const float a = std::fabs (x);
                env += (a > env ? 0.01f : 0.0005f) * (a - env);
                const float comp = 1.0f / (1.0f + env * g * (1.0f + c3 * 4.0f));
                y = fastTanh (x * g * comp * 2.0f) + c4 * 0.1f * rnd() * std::fabs (x);
                break;
            }
        }
        if (! std::isfinite (y)) y = 0;
        return y * makeup;
    }
};

} // namespace ox
