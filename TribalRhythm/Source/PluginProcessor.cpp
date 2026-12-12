#include "PluginProcessor.h"
#include "PluginEditor.h"

using namespace juce;

//==============================================================================
static AudioProcessorValueTreeState::ParameterLayout createLayout()
{
    std::vector<std::unique_ptr<RangedAudioParameter>> p;
    auto F = [&] (const char* id, const char* name, NormalisableRange<float> r, float def, const char* unit = "")
    {
        p.push_back (std::make_unique<AudioParameterFloat> (ParameterID { id, 1 }, name, r, def,
                     AudioParameterFloatAttributes().withLabel (unit)));
    };
    auto B = [&] (const char* id, const char* name, bool def)
    {
        p.push_back (std::make_unique<AudioParameterBool> (ParameterID { id, 1 }, name, def));
    };
    auto C = [&] (const char* id, const char* name, StringArray items, int def)
    {
        p.push_back (std::make_unique<AudioParameterChoice> (ParameterID { id, 1 }, name, items, def));
    };

    F ("vol",   "Volume", { 0.0f, 1.0f, 0.001f }, 0.6f);
    F ("pan",   "Pan",    { -1.0f, 1.0f, 0.001f }, 0.0f);
    F ("pitch", "Pitch",  { -12.0f, 12.0f, 0.01f }, 0.0f, " st");
    F ("glide", "Glide",  { 0.0f, 1000.0f, 1.0f, 0.4f }, 0.0f, " ms");

    F ("atk", "Attack",  { 0.0f, 2000.0f, 0.1f, 0.35f }, 0.0f, " ms");
    F ("dec", "Decay",   { 5.0f, 5000.0f, 1.0f, 0.4f }, 5000.0f, " ms");
    F ("sus", "Sustain", { 0.0f, 1.0f, 0.001f }, 1.0f);
    F ("rel", "Release", { 2.0f, 3000.0f, 1.0f, 0.4f }, 120.0f, " ms");

    C ("ftype", "Filter Type", { "Low Pass", "High Pass", "Band Pass" }, 0);
    F ("cutoff", "Cutoff",    { 20.0f, 20000.0f, 0.1f, 0.3f }, 20000.0f, " Hz");
    F ("res",    "Resonance", { 0.0f, 1.0f, 0.001f }, 0.1f);

    C ("lshape",  "LFO Shape",  { "Sine", "Triangle", "Square", "Saw" }, 0);
    C ("ltarget", "LFO Target", { "Pitch", "Filter", "Volume" }, 1);
    F ("lrate",  "LFO Rate",  { 0.1f, 20.0f, 0.01f, 0.5f }, 4.0f, " Hz");
    F ("ldepth", "LFO Depth", { 0.0f, 1.0f, 0.001f }, 0.0f);

    C ("mode", "Mode",    { "Kit", "Keys" }, 0);
    C ("trig", "Trigger", { "One-Shot", "Gate" }, 0);
    {
        StringArray bankNames;
        for (auto& b : getBanks()) bankNames.add (b.name);
        C ("bank", "Instrument", bankNames, 0);
    }
    p.push_back (std::make_unique<AudioParameterInt> (ParameterID { "sel", 1 }, "Sample", 0, 63, 0));

    F ("master", "Master", { -60.0f, 6.0f, 0.1f, 2.5f }, 0.0f, " dB");

    B ("eq_on", "EQ On", false);
    F ("eq_lo",  "EQ Low",  { -12.0f, 12.0f, 0.1f }, 0.0f, " dB");
    F ("eq_mid", "EQ Mid",  { -12.0f, 12.0f, 0.1f }, 0.0f, " dB");
    F ("eq_hi",  "EQ High", { -12.0f, 12.0f, 0.1f }, 0.0f, " dB");

    B ("cp_on", "Comp On", false);
    F ("cp_th",    "Comp Threshold", { -48.0f, 0.0f, 0.1f }, -14.0f, " dB");
    F ("cp_ratio", "Comp Ratio",     { 1.0f, 20.0f, 0.1f, 0.5f }, 4.0f, ":1");
    F ("cp_gain",  "Comp Makeup",    { 0.0f, 18.0f, 0.1f }, 3.0f, " dB");

    B ("ch_on", "Chorus On", false);
    F ("ch_rate",  "Chorus Rate",  { 0.1f, 5.0f, 0.01f, 0.5f }, 0.8f, " Hz");
    F ("ch_depth", "Chorus Depth", { 0.0f, 1.0f, 0.001f }, 0.4f);
    F ("ch_mix",   "Chorus Mix",   { 0.0f, 1.0f, 0.001f }, 0.35f);

    B ("dl_on", "Delay On", false);
    F ("dl_time", "Delay Time",     { 20.0f, 1500.0f, 1.0f, 0.5f }, 280.0f, " ms");
    F ("dl_fb",   "Delay Feedback", { 0.0f, 0.9f, 0.001f }, 0.35f);
    F ("dl_mix",  "Delay Mix",      { 0.0f, 1.0f, 0.001f }, 0.25f);

    B ("rv_on", "Reverb On", false);
    F ("rv_size", "Reverb Size",    { 0.0f, 1.0f, 0.001f }, 0.5f);
    F ("rv_damp", "Reverb Damping", { 0.0f, 1.0f, 0.001f }, 0.5f);
    F ("rv_mix",  "Reverb Mix",     { 0.0f, 1.0f, 0.001f }, 0.25f);

    return { p.begin(), p.end() };
}

//==============================================================================
TribalProcessor::TribalProcessor()
    : AudioProcessor (BusesProperties().withOutput ("Output", AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "TRIBAL_STATE", createLayout())
{
    loadSamples();
}

void TribalProcessor::loadSamples()
{
    AudioFormatManager fm;
    fm.registerBasicFormats();
    std::map<const char*, std::shared_ptr<LoadedSample>> cache;

    auto decode = [&] (const char* data, int size, const char* name) -> std::shared_ptr<LoadedSample>
    {
        auto it = cache.find (data);
        if (it != cache.end()) return it->second;
        auto ls = std::make_shared<LoadedSample>();
        ls->name = name;
        if (std::unique_ptr<AudioFormatReader> r { fm.createReaderFor (
                std::make_unique<MemoryInputStream> (data, (size_t) size, false)) })
        {
            ls->sr = r->sampleRate;
            ls->buf.setSize (2, (int) r->lengthInSamples);
            r->read (&ls->buf, 0, (int) r->lengthInSamples, 0, true, true);
            if (r->numChannels == 1)
                ls->buf.copyFrom (1, 0, ls->buf, 0, 0, ls->buf.getNumSamples());
        }
        cache.emplace (data, ls);
        return ls;
    };

    for (auto& bd : getBanks())
    {
        Bank bank;
        bank.name = bd.name;
        bank.baseNote = bd.baseNote;
        for (auto& sd : bd.samples)
        {
            auto main = decode (sd.data, sd.size, sd.name);
            if (sd.layerData != nullptr && main->layer == nullptr)
                main->layer = decode (sd.layerData, sd.layerSize, sd.name);
            bank.samples.push_back (main);
        }
        banks.push_back (std::move (bank));
    }
}

//==============================================================================
const LoadedSample* TribalProcessor::getSample (int bank, int idx) const
{
    if (bank < 0 || bank >= (int) banks.size()) return nullptr;
    auto& s = banks[(size_t) bank].samples;
    if (idx < 0 || idx >= (int) s.size()) return nullptr;
    return s[(size_t) idx].get();
}

int  TribalProcessor::getCurrentBank() const { return jlimit (0, getNumBanks() - 1, (int) raw ("bank")); }
bool TribalProcessor::isKitMode() const      { return (int) raw ("mode") == 0; }
int  TribalProcessor::getSelectedIndex() const
{
    return jlimit (0, jmax (0, getBankSize (getCurrentBank()) - 1), (int) raw ("sel"));
}
int TribalProcessor::getMappedIndex (int note) const
{
    const int n = getBankSize (getCurrentBank());
    if (isKitMode()) { const int i = note - getBankBase (getCurrentBank()); return (i >= 0 && i < n) ? i : -1; }
    return note == kKeysRootNote ? getSelectedIndex() : -1;
}
int TribalProcessor::noteForIndex (int idx) const { return isKitMode() ? getBankBase (getCurrentBank()) + idx : kKeysRootNote; }

//==============================================================================
void TribalProcessor::Biquad::setup (int type, double sr, double f, double q, double gainDb)
{
    const double A = std::pow (10.0, gainDb / 40.0);
    const double w0 = MathConstants<double>::twoPi * jmin (f, sr * 0.45) / sr;
    const double cw = std::cos (w0), sw = std::sin (w0);
    const double alpha = sw / (2.0 * q);
    const double sA = std::sqrt (A);
    double B0, B1, B2, A0, A1, A2;
    if (type == 0)        // low shelf
    {
        B0 = A * ((A + 1) - (A - 1) * cw + 2 * sA * alpha);
        B1 = 2 * A * ((A - 1) - (A + 1) * cw);
        B2 = A * ((A + 1) - (A - 1) * cw - 2 * sA * alpha);
        A0 = (A + 1) + (A - 1) * cw + 2 * sA * alpha;
        A1 = -2 * ((A - 1) + (A + 1) * cw);
        A2 = (A + 1) + (A - 1) * cw - 2 * sA * alpha;
    }
    else if (type == 2)   // high shelf
    {
        B0 = A * ((A + 1) + (A - 1) * cw + 2 * sA * alpha);
        B1 = -2 * A * ((A - 1) + (A + 1) * cw);
        B2 = A * ((A + 1) + (A - 1) * cw - 2 * sA * alpha);
        A0 = (A + 1) - (A - 1) * cw + 2 * sA * alpha;
        A1 = 2 * ((A - 1) - (A + 1) * cw);
        A2 = (A + 1) - (A - 1) * cw - 2 * sA * alpha;
    }
    else                  // peak
    {
        B0 = 1 + alpha * A;  B1 = -2 * cw;  B2 = 1 - alpha * A;
        A0 = 1 + alpha / A;  A1 = -2 * cw;  A2 = 1 - alpha / A;
    }
    b0 = (float) (B0 / A0); b1 = (float) (B1 / A0); b2 = (float) (B2 / A0);
    a1 = (float) (A1 / A0); a2 = (float) (A2 / A0);
}

//==============================================================================
void TribalProcessor::prepareToPlay (double sr, int blockSize)
{
    currentSr = sr;
    mixBuf.setSize (2, jmax (blockSize, 512));
    dsp::ProcessSpec spec { sr, (uint32) jmax (blockSize, 512), 2 };
    comp.prepare (spec);
    comp.setAttack (6.0f);
    comp.setRelease (120.0f);
    chorus.prepare (spec);
    chorus.setCentreDelay (8.0f);
    chorus.setFeedback (0.0f);
    reverb.setSampleRate (sr);
    for (auto& d : dlyBuf) d.assign ((size_t) (sr * 2.0) + 8, 0.0f);
    dlyWrite = 0; dlyLp[0] = dlyLp[1] = 0;
    smGainL.reset (sr, 0.02); smGainR.reset (sr, 0.02); smMaster.reset (sr, 0.02);
    smGainL.setCurrentAndTargetValue (1.0f); smGainR.setCurrentAndTargetValue (1.0f);
    smMaster.setCurrentAndTargetValue (1.0f);
    for (auto& v : voices) v.active = false;
    for (auto& b : prevOn) b = false;
    eqCache[0] = eqCache[1] = eqCache[2] = 1000.0f;
}

bool TribalProcessor::isBusesLayoutSupported (const BusesLayout& l) const
{
    return l.getMainOutputChannelSet() == AudioChannelSet::stereo();
}

//==============================================================================
TribalProcessor::BlockParams TribalProcessor::makeBlockParams() const
{
    BlockParams P;
    P.sr = currentSr;
    P.kit  = isKitMode();
    P.gate = (int) raw ("trig") == 1;
    P.pitchSemis = raw ("pitch") + bendValue.load() * 2.0f;
    P.sus = raw ("sus");
    const float atk = raw ("atk"), dec = raw ("dec"), rel = raw ("rel"), glide = raw ("glide");
    P.atkInc  = atk < 0.5f ? 1.0f : (float) (1.0 / (atk * 0.001 * currentSr));
    P.decStep = (float) (1.0 / (dec * 0.001 * currentSr));
    P.relCoef = (float) std::exp (-6.9 / (rel * 0.001 * currentSr));
    P.fastRelCoef = (float) std::exp (-6.9 / (0.004 * currentSr));
    P.glideCoef = glide < 1.0f ? 1.0f : (float) (1.0 - std::exp (-1.0 / (glide * 0.001 * currentSr * 0.3)));
    P.fType = (int) raw ("ftype");
    P.cutoff = raw ("cutoff");
    const float res = raw ("res");
    P.k = 1.0f / (0.707f + res * res * 14.0f);
    P.lfoShape  = (int) raw ("lshape");
    P.lfoTarget = (int) raw ("ltarget");
    P.lfoInc = (float) (raw ("lrate") / currentSr);
    P.depth = jlimit (0.0f, 1.0f, raw ("ldepth") + modValue.load());
    P.fBypass = (P.fType == 0 && P.cutoff >= 19000.0f && res < 0.02f && ! (P.lfoTarget == 1 && P.depth > 0.0f));
    return P;
}

void TribalProcessor::startVoice (int note, float vel, const BlockParams& P)
{
    const int bank = getCurrentBank();
    const int idx  = P.kit ? note - getBankBase (bank) : getSelectedIndex();
    const LoadedSample* s = getSample (bank, idx);
    if (s == nullptr || s->buf.getNumSamples() < 4) return;

    const float baseSemis = P.kit ? 0.0f : (float) (note - kKeysRootNote);
    const float startSemis = (! P.kit && P.glideCoef < 1.0f && haveLast) ? lastKeysSemis : baseSemis + P.pitchSemis;
    if (! P.kit) { lastKeysSemis = baseSemis + P.pitchSemis; haveLast = true; }

    spawnVoice (s, note, vel, P);
    voices[lastSpawned].semiCur = startSemis;
    if (s->layer != nullptr && s->layer->buf.getNumSamples() >= 4)
    {
        spawnVoice (s->layer.get(), note, vel, P);
        voices[lastSpawned].semiCur = startSemis;
    }
    lastBank.store (bank);
    lastIndex.store (idx);
}

void TribalProcessor::spawnVoice (const LoadedSample* s, int note, float vel, const BlockParams& P)
{
    int slot = -1;
    for (int i = 0; i < kMaxVoices; ++i) if (! voices[(size_t) i].active) { slot = i; break; }
    if (slot < 0)
    {
        slot = 0;
        for (int i = 0; i < kMaxVoices; ++i) if (voices[(size_t) i].age < voices[(size_t) slot].age) slot = i;
    }
    auto& v = voices[(size_t) slot];
    const float baseSemis = P.kit ? 0.0f : (float) (note - kKeysRootNote);
    v = Voice();
    v.active = true; v.held = true; v.note = note; v.age = ++ageCounter;
    v.s = s; v.vel = 0.3f + 0.7f * vel;
    v.semiCur = baseSemis + P.pitchSemis;
    v.env = P.atkInc >= 1.0f ? 1.0f : 0.0f;
    v.stage = P.atkInc >= 1.0f ? 1 : 0;
    lastSpawned = slot;
}

void TribalProcessor::handleMidi (const MidiMessage& m, const BlockParams& P)
{
    if (m.isNoteOn())
        startVoice (m.getNoteNumber(), m.getFloatVelocity(), P);
    else if (m.isNoteOff())
    {
        for (auto& v : voices)
            if (v.active && v.held && v.note == m.getNoteNumber())
            {
                v.held = false;
                if (P.gate) v.stage = 3;
            }
    }
    else if (m.isAllNotesOff() || m.isAllSoundOff())
    {
        for (auto& v : voices) if (v.active) { v.held = false; v.fastRel = true; v.stage = 3; }
    }
    else if (m.isPitchWheel())
        bendValue.store ((m.getPitchWheelValue() - 8192) / 8192.0f);
    else if (m.isController() && m.getControllerNumber() == 1)
        modValue.store (m.getControllerValue() / 127.0f);
}

static inline float hermite (float xm1, float x0, float x1, float x2, float t)
{
    const float c = (x1 - xm1) * 0.5f;
    const float v = x0 - x1;
    const float w = c + v;
    const float a = w + v + (x2 - x0) * 0.5f;
    const float bNeg = w + a;
    return ((((a * t) - bNeg) * t + c) * t + x0);
}

void TribalProcessor::renderVoice (Voice& v, float* L, float* R, int n, const BlockParams& P)
{
    const auto& buf = v.s->buf;
    const int len = buf.getNumSamples();
    const float* sl = buf.getReadPointer (0);
    const float* sr = buf.getReadPointer (1);
    const double srRatio = v.s->sr / P.sr;
    const float baseSemis = P.kit ? 0.0f : (float) (v.note - kKeysRootNote);

    for (int i = 0; i < n; ++i)
    {
        // LFO
        float lfo = 0.0f;
        if (P.depth > 0.0f)
        {
            const float ph = v.lfoPh;
            switch (P.lfoShape)
            {
                case 0:  lfo = std::sin (ph * MathConstants<float>::twoPi); break;
                case 1:  lfo = 1.0f - 4.0f * std::abs (ph - 0.5f); break;
                case 2:  lfo = ph < 0.5f ? 1.0f : -1.0f; break;
                default: lfo = 2.0f * ph - 1.0f; break;
            }
            v.lfoPh += P.lfoInc;
            if (v.lfoPh >= 1.0f) v.lfoPh -= 1.0f;
        }

        // pitch
        float target = baseSemis + P.pitchSemis;
        if (P.lfoTarget == 0) target += lfo * P.depth * 2.0f;
        v.semiCur += (target - v.semiCur) * P.glideCoef;
        const double ratio = srRatio * std::exp2 ((double) v.semiCur / 12.0);

        // read (4-point hermite)
        const int ip = (int) v.pos;
        if (ip >= len - 1) { v.active = false; return; }
        const float t = (float) (v.pos - ip);
        const int im = jmax (ip - 1, 0), i1 = ip + 1, i2 = jmin (ip + 2, len - 1);
        float l = hermite (sl[im], sl[ip], sl[i1], sl[i2], t);
        float r = hermite (sr[im], sr[ip], sr[i1], sr[i2], t);
        v.pos += ratio;

        // envelope
        switch (v.stage)
        {
            case 0: v.env += P.atkInc; if (v.env >= 1.0f) { v.env = 1.0f; v.stage = 1; } break;
            case 1: v.env -= P.decStep; if (v.env <= P.sus) { v.env = P.sus; v.stage = 2; } break;
            case 2: break;
            default:
                v.env *= v.fastRel ? P.fastRelCoef : P.relCoef;
                if (v.env < 0.0005f) { v.active = false; return; }
                break;
        }
        float g = v.env * v.vel;
        if (P.lfoTarget == 2) g *= 1.0f - P.depth * 0.5f * (1.0f + lfo);
        l *= g; r *= g;

        // filter
        if (! P.fBypass)
        {
            if ((v.ctr++ & 15) == 0)
            {
                float fc = P.cutoff;
                if (P.lfoTarget == 1) fc *= std::exp2 (lfo * P.depth * 2.0f);
                fc = jlimit (20.0f, (float) (P.sr * 0.45), fc);
                const float gg = std::tan (MathConstants<float>::pi * fc / (float) P.sr);
                v.a1 = 1.0f / (1.0f + gg * (gg + P.k));
                v.a2 = gg * v.a1;
                v.a3 = gg * v.a2;
            }
            l = v.f[0].process (l, v.a1, v.a2, v.a3, P.k, P.fType);
            r = v.f[1].process (r, v.a1, v.a2, v.a3, P.k, P.fType);
        }
        L[i] += l; R[i] += r;
    }
}

//==============================================================================
void TribalProcessor::processBlock (AudioBuffer<float>& buffer, MidiBuffer& midi)
{
    ScopedNoDenormals noDenormals;
    const int n = buffer.getNumSamples();
    buffer.clear();
    keyboardState.processNextMidiBuffer (midi, 0, n, true);
    if (mixBuf.getNumSamples() < n) mixBuf.setSize (2, n, false, false, true);
    mixBuf.clear (0, n);

    const BlockParams P = makeBlockParams();
    float* L = mixBuf.getWritePointer (0);
    float* R = mixBuf.getWritePointer (1);

    auto renderRange = [&] (int a, int b)
    {
        if (b <= a) return;
        for (auto& v : voices)
            if (v.active) renderVoice (v, L + a, R + a, b - a, P);
    };

    int pos = 0;
    for (const auto meta : midi)
    {
        const int t = jlimit (pos, n, meta.samplePosition);
        renderRange (pos, t);
        pos = t;
        handleMidi (meta.getMessage(), P);
    }
    renderRange (pos, n);

    // GUI feedback: position of the newest active voice
    {
        const Voice* newest = nullptr;
        for (auto& v : voices) if (v.active && (newest == nullptr || v.age > newest->age)) newest = &v;
        playFrac.store (newest ? (float) (newest->pos / jmax (1, newest->s->buf.getNumSamples())) : -1.0f);
    }

    applyFx (n, currentSr);

    for (int c = 0; c < jmin (2, buffer.getNumChannels()); ++c)
        buffer.copyFrom (c, 0, mixBuf, c, 0, n);
}

void TribalProcessor::applyFx (int n, double sr)
{
    float* L = mixBuf.getWritePointer (0);
    float* R = mixBuf.getWritePointer (1);

    // volume + pan (constant power, centre = unity)
    const float vol = raw ("vol");
    const float gain = vol * vol * 1.5f;
    const float ang = (raw ("pan") + 1.0f) * MathConstants<float>::pi * 0.25f;
    smGainL.setTargetValue (gain * std::cos (ang) * 1.41421356f);
    smGainR.setTargetValue (gain * std::sin (ang) * 1.41421356f);
    smMaster.setTargetValue (raw ("master") <= -59.9f ? 0.0f : Decibels::decibelsToGain (raw ("master")));
    for (int i = 0; i < n; ++i) { L[i] *= smGainL.getNextValue(); R[i] *= smGainR.getNextValue(); }

    // EQ
    const bool eqOn = raw ("eq_on") > 0.5f;
    if (eqOn)
    {
        const float lo = raw ("eq_lo"), mid = raw ("eq_mid"), hi = raw ("eq_hi");
        if (lo != eqCache[0])  { eqLo.setup (0, sr, 200.0, 0.707, lo);  eqCache[0] = lo; }
        if (mid != eqCache[1]) { eqMid.setup (1, sr, 1200.0, 0.8, mid); eqCache[1] = mid; }
        if (hi != eqCache[2])  { eqHi.setup (2, sr, 5000.0, 0.707, hi); eqCache[2] = hi; }
        for (int i = 0; i < n; ++i)
        {
            L[i] = eqHi.process (0, eqMid.process (0, eqLo.process (0, L[i])));
            R[i] = eqHi.process (1, eqMid.process (1, eqLo.process (1, R[i])));
        }
    }
    else if (prevOn[0]) { eqLo.reset(); eqMid.reset(); eqHi.reset(); }
    prevOn[0] = eqOn;

    dsp::AudioBlock<float> full (mixBuf);
    auto blk = full.getSubBlock (0, (size_t) n);

    // Compressor
    const bool cpOn = raw ("cp_on") > 0.5f;
    if (cpOn)
    {
        comp.setThreshold (raw ("cp_th"));
        comp.setRatio (raw ("cp_ratio"));
        comp.process (dsp::ProcessContextReplacing<float> (blk));
        const float mk = Decibels::decibelsToGain (raw ("cp_gain"));
        for (int i = 0; i < n; ++i) { L[i] *= mk; R[i] *= mk; }
    }
    else if (prevOn[1]) comp.reset();
    prevOn[1] = cpOn;

    // Chorus
    const bool chOn = raw ("ch_on") > 0.5f;
    if (chOn)
    {
        chorus.setRate (raw ("ch_rate"));
        chorus.setDepth (raw ("ch_depth"));
        chorus.setMix (raw ("ch_mix"));
        chorus.process (dsp::ProcessContextReplacing<float> (blk));
    }
    else if (prevOn[2]) chorus.reset();
    prevOn[2] = chOn;

    // Delay
    const bool dlOn = raw ("dl_on") > 0.5f;
    if (dlOn && ! dlyBuf[0].empty())
    {
        const int size = (int) dlyBuf[0].size();
        const float targetTime = raw ("dl_time"), fb = raw ("dl_fb"), mix = raw ("dl_mix");
        float* ch[2] = { L, R };
        for (int i = 0; i < n; ++i)
        {
            dlyTime += (targetTime - dlyTime) * 0.001f;
            const float d = jlimit (1.0f, (float) (size - 4), dlyTime * 0.001f * (float) sr);
            for (int c = 0; c < 2; ++c)
            {
                float rp = (float) dlyWrite - d;
                if (rp < 0) rp += (float) size;
                const int i0 = (int) rp, i1 = (i0 + 1) % size;
                const float fr = rp - (float) i0;
                const float y = dlyBuf[c][(size_t) i0] * (1.0f - fr) + dlyBuf[c][(size_t) i1] * fr;
                dlyLp[c] += 0.4f * (y - dlyLp[c]);
                dlyBuf[c][(size_t) dlyWrite] = ch[c][i] + dlyLp[c] * fb;
                ch[c][i] += y * mix;
            }
            if (++dlyWrite >= size) dlyWrite = 0;
        }
    }
    else if (prevOn[3]) { for (auto& d : dlyBuf) std::fill (d.begin(), d.end(), 0.0f); dlyLp[0] = dlyLp[1] = 0; }
    prevOn[3] = dlOn;

    // Reverb
    const bool rvOn = raw ("rv_on") > 0.5f;
    if (rvOn)
    {
        Reverb::Parameters rp;
        rp.roomSize = raw ("rv_size"); rp.damping = raw ("rv_damp");
        rp.wetLevel = raw ("rv_mix") * 0.7f; rp.dryLevel = 1.0f - raw ("rv_mix") * 0.35f;
        rp.width = 1.0f; rp.freezeMode = 0.0f;
        reverb.setParameters (rp);
        reverb.processStereo (L, R, n);
    }
    else if (prevOn[4]) reverb.reset();
    prevOn[4] = rvOn;

    // Master + meters
    float pl = 0, pr = 0;
    for (int i = 0; i < n; ++i)
    {
        const float m = smMaster.getNextValue();
        L[i] *= m; R[i] *= m;
        pl = jmax (pl, std::abs (L[i])); pr = jmax (pr, std::abs (R[i]));
    }
    meterL.store (jmax (meterL.load(), pl));
    meterR.store (jmax (meterR.load(), pr));
}

//==============================================================================
AudioProcessorEditor* TribalProcessor::createEditor() { return new TribalEditor (*this); }

void TribalProcessor::getStateInformation (MemoryBlock& dest)
{
    if (auto xml = apvts.copyState().createXml()) copyXmlToBinary (*xml, dest);
}
void TribalProcessor::setStateInformation (const void* data, int size)
{
    if (auto xml = getXmlFromBinary (data, size))
        if (xml->hasTagName (apvts.state.getType()))
            apvts.replaceState (ValueTree::fromXml (*xml));
}

AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new TribalProcessor(); }
