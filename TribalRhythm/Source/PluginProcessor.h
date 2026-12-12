#pragma once
#include <JuceHeader.h>
#include "SampleBanks.h"

struct LoadedSample
{
    juce::AudioBuffer<float> buf;   // always 2 channels
    double sr = 44100.0;
    juce::String name;
    std::shared_ptr<LoadedSample> layer;   // optional 2nd layer (plays together)
};

class TribalProcessor : public juce::AudioProcessor
{
public:
    static constexpr int kKitBaseNote  = 36;   // default first key of a bank (a bank can override)
    static constexpr int kKeysRootNote = 60;   // pitched mode: sample plays original pitch here
    static constexpr int kMaxVoices    = 48;

    TribalProcessor();
    ~TribalProcessor() override = default;

    // AudioProcessor
    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "Tribal Rhythm VST"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 3.0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    // ---- banks / samples (read by the editor) ----
    int getNumBanks() const { return (int) banks.size(); }
    juce::String getBankName (int b) const { return banks[(size_t) b].name; }
    int getBankSize (int b) const { return (int) banks[(size_t) b].samples.size(); }
    const LoadedSample* getSample (int bank, int idx) const;
    int  getCurrentBank() const;
    int  getSelectedIndex() const;            // clamped to current bank
    bool isKitMode() const;
    int  getMappedIndex (int note) const;     // sample index that this key plays, or -1
    int  noteForIndex (int idx) const;
    int  getBankBase (int b) const { return banks[(size_t) b].baseNote; }        // key that triggers sample idx in current mode

    juce::AudioProcessorValueTreeState apvts;
    juce::MidiKeyboardState keyboardState;

    // ---- live feedback for the GUI ----
    std::atomic<int>   lastBank { 0 }, lastIndex { -1 };
    std::atomic<float> playFrac { -1.0f };
    std::atomic<float> meterL { 0.0f }, meterR { 0.0f };
    std::atomic<float> bendValue { 0.0f };    // -1..1
    std::atomic<float> modValue  { 0.0f };    //  0..1

private:
    struct SVF
    {
        float s1 = 0, s2 = 0;
        inline float process (float x, float a1, float a2, float a3, float k, int type) noexcept
        {
            const float v3 = x - s2;
            const float v1 = a1 * s1 + a2 * v3;
            const float v2 = s2 + a2 * s1 + a3 * v3;
            s1 = 2.0f * v1 - s1;
            s2 = 2.0f * v2 - s2;
            if (type == 0) return v2;                 // low-pass
            if (type == 1) return x - k * v1 - v2;    // high-pass
            return v1 * k;                            // band-pass (normalised)
        }
    };

    struct Voice
    {
        bool active = false, held = false, fastRel = false;
        int note = 0;
        uint64_t age = 0;
        const LoadedSample* s = nullptr;
        double pos = 0.0;
        float semiCur = 0.0f, vel = 1.0f, env = 0.0f, lfoPh = 0.0f;
        int stage = 0;                 // 0 atk, 1 dec, 2 sus, 3 rel
        int ctr = 0;
        float a1 = 0, a2 = 0, a3 = 0;
        SVF f[2];
    };

    struct BlockParams
    {
        bool kit = true, gate = false, fBypass = true;
        float pitchSemis = 0, sus = 1, atkInc = 1, decStep = 0, relCoef = 0.99f, fastRelCoef = 0.9f;
        float glideCoef = 1;
        int fType = 0, lfoShape = 0, lfoTarget = 0;
        float cutoff = 20000, k = 1.4f, lfoInc = 0, depth = 0;
        double sr = 44100;
    };

    struct Bank { juce::String name; std::vector<std::shared_ptr<LoadedSample>> samples; int baseNote = 36; };
    std::vector<Bank> banks;

    struct Biquad
    {
        float b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0, z1[2] {}, z2[2] {};
        void setup (int type, double sr, double f, double q, double gainDb);
        inline float process (int ch, float x) noexcept
        {
            const float y = b0 * x + z1[ch];
            z1[ch] = b1 * x - a1 * y + z2[ch];
            z2[ch] = b2 * x - a2 * y;
            return y;
        }
        void reset() { z1[0] = z1[1] = z2[0] = z2[1] = 0; }
    };

    void loadSamples();
    BlockParams makeBlockParams() const;
    void handleMidi (const juce::MidiMessage&, const BlockParams&);
    void startVoice (int note, float vel, const BlockParams&);
    void spawnVoice (const LoadedSample*, int note, float vel, const BlockParams&);
    void renderVoice (Voice&, float* L, float* R, int n, const BlockParams&);
    void applyFx (int n, double sr);

    float raw (const char* id) const { return apvts.getRawParameterValue (id)->load(); }

    std::array<Voice, kMaxVoices> voices;
    uint64_t ageCounter = 0;
    int lastSpawned = 0;
    float lastKeysSemis = 0.0f;
    bool haveLast = false;

    juce::AudioBuffer<float> mixBuf;
    double currentSr = 44100.0;

    // FX
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> smGainL, smGainR, smMaster;
    Biquad eqLo, eqMid, eqHi;
    float eqCache[3] { 1000, 1000, 1000 };
    juce::dsp::Compressor<float> comp;
    juce::dsp::Chorus<float> chorus;
    juce::Reverb reverb;
    std::vector<float> dlyBuf[2];
    int dlyWrite = 0;
    float dlyTime = 300.0f, dlyLp[2] { 0, 0 };
    bool prevOn[5] { false, false, false, false, false };
    float peakL = 0, peakR = 0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (TribalProcessor)
};
