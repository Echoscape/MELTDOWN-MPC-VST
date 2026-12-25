// Meltdown - a multi-stage, band-split distortion for the MPC by ECHOSCAPE, in the spirit of
// Output's Thermal. Plays Thermal presets (.xml) as well as its own:
//   <plugin>/Content/Presets/          ECHOSCAPE factory presets
//   <drive>/Meltdown Presets/          your presets
//   <drive>/Thermal Presets/           copy Thermal preset folders here (sub-folders are fine)
//
// Signal flow (the same as the preset format): input -> Stage 1 -> Stage 2 -> Stage 3 -> FX slot 1
// -> FX slot 2 -> master compressor -> output bus. Each stage: band split (or full band) ->
// input gain -> distortion (34 types, feedback loop) -> refilter -> stage FX -> tone shelves ->
// mid/side -> level. Two drawn envelopes and two macros modulate any of it.

#include "OxPlugin.h"
#include "Heat.h"

using namespace ox;

namespace {

// Thermal's effect order (ActiveSlot index), used by the master slots and the stage effects
const SlotFlavour kThermalSlots { { kCrush, kChorus, kComp, kDelay, kFilter, kFlanger, kShift, kPhaser, kReverb } };

const std::string C = "MKUCompressor_MasterCompressor_";
const std::string O = "MKUOutputBus_MainOutput_";

double timeFreeSec (float k) { return 0.0001 * std::pow (10000.0, (double) k); }      // 0.1 ms .. 1 s

} // namespace

class Meltdown : public OxPlugin
{
public:
    Meltdown() : OxPlugin (makeInfo())
    {
        presetNode = "MKUDustDistoNode";
        pOutput = addParam (mpc::floatParam ("output", "Output", -24.0f, 12.0f, 0.0f, "dB", 1));
        addPresetParams();
        std::vector<std::string> types (kHeatNames, kHeatNames + kHeatTypes);
        for (int s = 0; s < 3; ++s)
        {
            StageParams& p = sp[s];
            const std::string n = std::to_string (s + 1), id = "s" + n + "_", nm = "S" + n + " ";
            const std::string D = "MKUDustDistoNode_Stage_" + n + "_", SP = "MKUThreeBandSplitterNode_Stage_" + n + "_",
                              SU = "MKUThreeBandSummerNode_Stage_" + n + "_", T = "MKUToneControl_Stage_" + n + "_",
                              MS = "MKUMidSideGainNode_Stage_" + n + "_", GB = "MKUGainBus_Stage_" + n + "_";
            p.on = addParam (mpc::boolParam (keep (id + "on"), keep (nm + "On"), s == 0));
            p.type = addParam (mpc::choiceParam (keep (id + "type"), keep (nm + "Type"), types, 0)); uMap[D + "DistortionType"] = p.type;
            p.heat = addPct (id + "heat", nm + "Heat", 30.0f, D + "Control1");
            for (int c = 0; c < 3; ++c) p.ctl[c] = addKnob (id + "ctl" + std::to_string (c + 2), nm + "Ctl " + std::to_string (c + 2), 0.0f, D + "Control" + std::to_string (c + 2));
            p.time = addKnob (id + "time", nm + "Time", 0.5f, D + "Time");
            p.timeSync = addParam (mpc::boolParam (keep (id + "time_sync"), keep (nm + "Time Sync"), false));
            p.feedback = addPct (id + "feedback", nm + "Feedback", 0.0f, D + "Feedback");
            p.follow = addParam (mpc::boolParam (keep (id + "fb_follow"), keep (nm + "FB Follow"), false)); uMap[D + "FeedbackEnvFollow"] = p.follow;
            p.release = addU (id + "fb_release", nm + "FB Release", 10, 1000, 4, 100, "ms", 0, D + "FeedbackEnvFollowRelease");
            p.inGain = addU (id + "in_gain", nm + "Drive In", -36, 36, 1, 0, "dB", 1, D + "InputGain");
            p.inComp = addParam (mpc::boolParam (keep (id + "in_comp"), keep (nm + "Auto Gain"), false)); uMap[D + "InputGainComp"] = p.inComp;
            p.outGain = addU (id + "out_gain", nm + "Drive Out", -36, 36, 1, 0, "dB", 1, D + "OutputGain");
            p.band = addParam (mpc::boolParam (keep (id + "band"), keep (nm + "Band"), false)); uMap[SP + "MultiBand"] = p.band;
            p.low = addU (id + "low", nm + "Band Low", 30, 22000, 4, 30, "Hz", 0, SP + "Band1Hz");
            p.high = addU (id + "high", nm + "Band High", 30, 22000, 4, 22000, "Hz", 0, SP + "Band2Hz");
            p.solo = addParam (mpc::boolParam (keep (id + "solo"), keep (nm + "Solo Band"), false)); uMap[SU + "SoloBand"] = p.solo;
            p.refilter = addParam (mpc::boolParam (keep (id + "refilter"), keep (nm + "Refilter"), false)); uMap[SU + "Refilter"] = p.refilter;
            p.lowShelf = addU (id + "low_shelf", nm + "Low Shelf", -18, 18, 1, 0, "dB", 1, T + "LowShelf");
            p.highShelf = addU (id + "high_shelf", nm + "High Shelf", -18, 18, 1, 0, "dB", 1, T + "HighShelf");
            p.side = addU (id + "side", nm + "Side", -36, 12, 1, 0, "dB", 1, MS + "SideGain");
            p.spread = addPct (id + "spread", nm + "Spread", 0.0f, MS + "TimeSpreadAmount");
            p.level = addU (id + "level", nm + "Level", -60, 6, 1, 0, "dB", 1, GB + "Gain");
            p.slot = addSlot (id + "fx", nm + "FX", kThermalSlots, "Stage_" + n + "_Effects", "Stage_" + n);
        }
        addSlot ("fx1", "FX1", kThermalSlots, "Slot1", "Slot1");
        addSlot ("fx2", "FX2", kThermalSlots, "Slot2", "Slot2");
        pCompOn = addParam (mpc::boolParam ("comp", "Comp", true));
        pThresh = addU ("comp_thresh", "Comp Thresh", -30, 0, 1, -6, "dB", 1, C + "Threshold");
        pRatio = addU ("comp_ratio", "Comp Ratio", 2, 20, 1, 4, ":1", 1, C + "Ratio");
        pAttack = addU ("comp_attack", "Comp Attack", 0.02f, 100, 5, 5, "ms", 2, C + "Attack");
        pRelease = addU ("comp_release", "Comp Release", 50, 2000, 2.857f, 200, "ms", 0, C + "Release");
        pMakeup = addU ("comp_makeup", "Comp Makeup", 0, 24, 1, 0, "dB", 1, C + "MakeupGain");
        pCompMix = addPct ("comp_mix", "Comp Mix", 100.0f, C + "WetDry");
        pInput = addU ("input", "Input", -60, 6, 1, 0, "dB", 1, "MKUInputBus_MainInput_InputGain");
        pLowCut = addU ("lowcut", "Low Cut", 30, 22000, 4, 30, "Hz", 0, O + "HighpassCutoff");
        pHighCut = addU ("highcut", "High Cut", 30, 22000, 4, 22000, "Hz", 0, O + "LowpassCutoff");
        pDryWet = addPct ("drywet", "Dry/Wet", 100.0f, O + "DryWet");
        pLevel = addU ("level", "Level", -60, 6, 1, 0, "dB", 1, O + "OutputGain");
        addModParams();
        addPerformParams();                 // 2.0: XY strip + visualizers (after every 1.0 parameter, so old projects load)
        for (int s = 0; s < 3; ++s)
        {
            const std::string n = std::to_string (s + 1);
            pVisHeat[s] = addVis ("vis_heat_" + n, "Vis Heat " + n, kHeatSteps);
            pVisType[s] = addVis ("vis_type_" + n, "Vis Type " + n, kHeatTypes + 1);
            pVisLo[s] = addVis ("vis_lo_" + n, "Vis Lo " + n, kBandPos + 1);
            pVisHi[s] = addVis ("vis_hi_" + n, "Vis Hi " + n, kBandPos + 1);
        }

        scanLibrary ({ "Meltdown Presets", "Thermal Presets", "Output/Thermal Presets" });
        updateFolderKey();
        std::vector<float> init;
        for (int i = 0; i < numParams(); ++i) init.push_back (get (i));
        addProgram ("Init", init);
        if (! files.empty()) { loadedFile = 0; loadPresetFile (files[0]); updateFolderKey(); }
    }

    void prepare (double sampleRate, int) override
    {
        sr = sampleRate;
        for (auto& s : stage) s.prepare (sr);
        for (auto& s : fx) s.prepare (sr);
        comp.prepare (sr);
        bus.prepare (sr);
        outGain = dbToGain (get (pOutput));
        preparePerform (sr);
    }

    void reset() override
    {
        for (auto& s : stage) s.reset();
        for (auto& s : fx) s.reset();
        comp.reset();
        visClock.holdFor (sr, 3.0);
    }

    void process (mpc::ProcessContext& ctx) override
    {
        if (ctx.numInputs < 2 || ctx.numOutputs < 2 || ctx.inputs == nullptr) return;
        const int n = ctx.numFrames;
        const auto& t = ctx.transport;
        const double bpm = (t.valid && t.tempoValid) ? std::clamp (t.bpm, 20.0, 400.0) : 120.0;
        applyStrip();
        modulate (n, sr, t);

        for (int s = 0; s < 3; ++s)
        {
            const StageParams& p = sp[s];
            HeatSettings h;
            h.on = getBool (p.on);
            h.type = (int) effPlain (p.type);
            h.c[0] = eff[p.heat];
            for (int c = 0; c < 3; ++c) h.c[c + 1] = eff[p.ctl[c]];
            h.timeSec = getBool (p.timeSync) ? kDiv19[divIndex (eff[p.time], 19)].beats * 60.0 / bpm : timeFreeSec (eff[p.time]);
            h.feedback = eff[p.feedback];
            h.fbFollow = eff[p.follow] >= 0.5f;
            h.fbRelease = effPlain (p.release) / 1000.0f;
            h.inGainDb = effPlain (p.inGain);
            h.inComp = eff[p.inComp] >= 0.5f;
            h.outGainDb = effPlain (p.outGain);
            h.multiBand = eff[p.band] >= 0.5f;
            h.lowHz = effPlain (p.low);
            h.highHz = effPlain (p.high);
            h.solo = eff[p.solo] >= 0.5f;
            h.refilter = eff[p.refilter] >= 0.5f;
            h.lowShelfDb = effPlain (p.lowShelf);
            h.highShelfDb = effPlain (p.highShelf);
            h.sideDb = effPlain (p.side);
            h.spread = eff[p.spread];
            h.levelDb = effPlain (p.level);
            stage[s].configure (h);
            configureSlot (stage[s].fx, slots[(size_t) p.slot], eff, bpm);
        }
        for (int k = 0; k < 2; ++k) configureSlot (fx[k], slots[(size_t) (3 + k)], eff, bpm);
        comp.set (effPlain (pThresh), effPlain (pRatio), effPlain (pAttack) / 1000.0f, effPlain (pRelease) / 1000.0f, effPlain (pMakeup), eff[pCompMix]);
        bus.set (effPlain (pLowCut), effPlain (pHighCut), eff[pDryWet], effPlain (pLevel));
        const bool compOn = getBool (pCompOn);
        const float inGain = dbToGain (effPlain (pInput));

        const float target = dbToGain (get (pOutput));
        const float step = (target - outGain) / (float) (n > 0 ? n : 1);
        for (int i = 0; i < n; ++i)
        {
            const float dryL = ctx.inputs[0][i], dryR = ctx.inputs[1][i];
            mIn[0].push (dryL); mIn[1].push (dryR);
            float l = dryL * inGain, r = dryR * inGain;
            for (auto& s : stage) s.process (l, r);
            fx[0].process (l, r);
            fx[1].process (l, r);
            if (compOn) comp.process (l, r);
            bus.process (dryL, dryR, l, r);
            outGain += step;
            ctx.outputs[0][i] = safety (l * outGain);
            ctx.outputs[1][i] = safety (r * outGain);
            mOut[0].push (ctx.outputs[0][i]); mOut[1].push (ctx.outputs[1][i]);
            specVis.push (ctx.outputs[0][i], ctx.outputs[1][i]);
        }
        outGain = target;
        if (visClock.tick (n)) updateVisuals();
    }

    void parameterChanged (int index, float plain) override
    {
        if (index == pPreset) presetKnobChanged (plain);
    }

    bool formatValue (int index, float plain, std::string& out) override
    {
        if (formatCommon (index, plain, out)) return true;
        for (int s = 0; s < 3; ++s)
        {
            const StageParams& p = sp[s];
            if (index == p.time)
            {
                out = getBool (p.timeSync) ? std::string (kDiv19[divIndex (plain, 19)].name) : fmtSec ((float) timeFreeSec (plain));
                return true;
            }
            for (int c = 0; c < 3; ++c)
                if (index == p.ctl[c])
                {
                    const int fam = getInt (p.type) % 17;
                    out = std::string (kHeatCtl[fam][c]) + " " + fmtPct (plain);
                    return true;
                }
        }
        return false;
    }

    void saveExtraState (std::vector<uint8_t>& out) override { saveCommon (out, "MLT1"); }
    void loadExtraState (const uint8_t* data, size_t size) override { loadCommon (data, size, "MLT1"); stripStateLoaded(); }

protected:
    void applyEngine (const opx::Preset& pr, std::map<std::string, int>&) override
    {
        for (int s = 0; s < 3; ++s)
        {
            const std::string n = std::to_string (s + 1);
            const std::string node = "MKUDustDistoNode_Stage_" + n;
            setB (sp[s].on, pr.hasNode (node) ? ! pr.bypassed (node) : s == 0);
            setB (sp[s].timeSync, pr.attr (node, "TimeCurrentMapping", 0) > 0.5f);
        }
        setB (pCompOn, ! pr.bypassed ("MKUCompressor_MasterCompressor"));
    }

private:
    static constexpr int kHeatSteps = 12, kBandPos = 24;
    int pVisHeat[3] {}, pVisType[3] {}, pVisLo[3] {}, pVisHi[3] {};

    static int bandPos (float hz)          // 1..24 on the spectrum's 40 Hz .. 10 kHz axis
    {
        const float t = std::log (std::max (1.0f, hz) / 40.0f) / std::log (250.0f);
        return 1 + std::clamp ((int) std::floor (t * (kBandPos - 1) + 0.5f), 0, kBandPos - 1);
    }
    void updateVisuals()
    {
        showCommon();
        for (int s = 0; s < 3; ++s)
        {
            const StageParams& p = sp[s];
            const bool on = getBool (p.on);
            show (pVisHeat[s], on ? vis::level (stage[s].uiDrive * 0.25f, -36.0f, kHeatSteps) : 0, 18 + s);
            show (pVisType[s], on ? 1 + std::clamp ((int) effPlain (p.type), 0, kHeatTypes - 1) : 0, 21 + s);
            const bool band = on && eff[p.band] >= 0.5f;
            show (pVisLo[s], band ? bandPos (effPlain (p.low)) : 0, 24 + s);
            show (pVisHi[s], band ? bandPos (effPlain (p.high)) : 0, 27 + s);
            stage[s].flushUi();
        }
    }

    struct StageParams
    {
        int on, type, heat, ctl[3], time, timeSync, feedback, follow, release, inGain, inComp, outGain, band, low, high, solo, refilter,
            lowShelf, highShelf, side, spread, level, slot;
    };

    static mpc::PluginInfo makeInfo()
    {
        mpc::PluginInfo info;
        info.name = "Meltdown";
        info.vendor = "ECHOSCAPE";
        info.uniqueId = MPC_FOURCC ('E', 'M', 'l', 't');
        info.version = 2000;
        info.isInstrument = false;
        info.numInputs = 2;
        info.numOutputs = 2;
        info.tailSamples = 44100 * 6;
        return info;
    }

    static float safety (float x)
    {
        if (! std::isfinite (x)) return 0.0f;
        const float a = std::fabs (x), knee = 0.8f;
        if (a <= knee) return x;
        const float over = (a - knee) / (1.0f - knee);
        const float y = knee + (1.0f - knee) * (over / (1.0f + over));
        return x < 0 ? -y : y;
    }

    StageParams sp[3] {};
    int pOutput, pCompOn, pThresh, pRatio, pAttack, pRelease, pMakeup, pCompMix, pInput, pLowCut, pHighCut, pDryWet, pLevel;

    double sr = 44100;
    HeatStage stage[3];
    Slot fx[2];
    Compressor comp;
    OutputBus bus;
    float outGain = 1.0f;
};

MPC_PLUGIN_ENTRY (Meltdown)
