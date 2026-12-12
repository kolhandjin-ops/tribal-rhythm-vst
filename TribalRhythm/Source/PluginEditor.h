#pragma once
#include <JuceHeader.h>
#include "PluginProcessor.h"

namespace Th
{
    const juce::Colour gold    { 0xffffc233 };
    const juce::Colour orange  { 0xffff8a1f };
    const juce::Colour deep    { 0xff0f0805 };
    const juce::Colour panelA  { 0xff25170d };
    const juce::Colour panelB  { 0xff0e0805 };
    const juce::Colour text    { 0xfff6ecd9 };

    inline juce::Font font (float h, bool bold = true)
    {
        return juce::Font (juce::FontOptions (h, bold ? juce::Font::bold : juce::Font::plain));
    }
}

//==============================================================================
class TribalLNF : public juce::LookAndFeel_V4
{
public:
    TribalLNF();
    void drawRotarySlider (juce::Graphics&, int x, int y, int w, int h, float pos,
                           float startAngle, float endAngle, juce::Slider&) override;
    void drawComboBox (juce::Graphics&, int w, int h, bool, int, int, int, int, juce::ComboBox&) override;
    juce::Font getComboBoxFont (juce::ComboBox&) override { return Th::font (12.5f); }
    juce::Font getPopupMenuFont() override { return Th::font (13.0f); }
    void positionComboBoxText (juce::ComboBox&, juce::Label&) override;
};

//==============================================================================
class Knob : public juce::Component
{
public:
    Knob (juce::AudioProcessorValueTreeState&, const juce::String& paramId, const juce::String& labelText);
    void resized() override;
    juce::Slider slider { juce::Slider::RotaryHorizontalVerticalDrag, juce::Slider::NoTextBox };
    juce::Label label;
private:
    juce::AudioProcessorValueTreeState::SliderAttachment att;
};

class Panel : public juce::Component
{
public:
    explicit Panel (const juce::String& t = {}, bool centredTitle = false) : title (t), centred (centredTitle) {}
    void paint (juce::Graphics&) override;
    static void drawPanel (juce::Graphics&, juce::Rectangle<float>, float radius = 10.0f);
    juce::String title;
    bool centred;
};

class SegmentedChoice : public juce::Component
{
public:
    SegmentedChoice (juce::AudioProcessorValueTreeState&, const juce::String& paramId, juce::StringArray items);
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
private:
    juce::StringArray names;
    int current = 0;
    juce::ParameterAttachment att;
};

class PowerButton : public juce::ToggleButton
{
public:
    void paintButton (juce::Graphics&, bool over, bool down) override;
};

class Wheel : public juce::Component
{
public:
    Wheel (bool bipolar) : bip (bipolar) {}
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent& e) override { drag (e); }
    void mouseDrag (const juce::MouseEvent& e) override { drag (e); }
    void mouseUp (const juce::MouseEvent&) override;
    std::function<void (float)> onChange;
    float value = 0.0f;
    void setValue (float v) { if (! dragging && v != value) { value = v; repaint(); } }
private:
    void drag (const juce::MouseEvent&);
    bool bip, dragging = false;
};

class TribalKeyboard : public juce::MidiKeyboardComponent
{
public:
    TribalKeyboard (juce::MidiKeyboardState& s) : juce::MidiKeyboardComponent (s, horizontalKeyboard) {}
    std::function<int (int)> mappedIndex;
protected:
    void drawWhiteNote (int note, juce::Graphics&, juce::Rectangle<float>, bool down, bool over,
                        juce::Colour line, juce::Colour text) override;
    void drawBlackNote (int note, juce::Graphics&, juce::Rectangle<float>, bool down, bool over,
                        juce::Colour fill) override;
};

class BankList : public juce::Component
{
public:
    BankList (TribalProcessor&);
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
private:
    TribalProcessor& proc;
    int current = 0;
    juce::ParameterAttachment att;
    static constexpr int rowH = 36, top = 52;
};

class HeroPanel : public juce::Component
{
public:
    explicit HeroPanel (TribalProcessor&);
    void paint (juce::Graphics&) override;
    void resized() override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void tick();
private:
    void buildPeaks (const LoadedSample*);
    void step (int dir);
    TribalProcessor& proc;
    juce::Image hero;
    SegmentedChoice modeSeg, trigSeg;
    juce::TextButton prevBtn { "<" }, nextBtn { ">" };
    std::vector<float> peaks;
    const LoadedSample* peaksFor = nullptr;
    const LoadedSample* shown = nullptr;
    int shownIdx = -1;
    float frac = -1.0f;
    int heldNote = -1;
    juce::Rectangle<int> waveArea;
};

class FxSettings : public juce::Component
{
public:
    struct Item { juce::String id, label; };
    FxSettings (juce::AudioProcessorValueTreeState&, const std::vector<Item>&);
    ~FxSettings() override { setLookAndFeel (nullptr); }
private:
    juce::SharedResourcePointer<TribalLNF> lnf;
    void resized() override;
    juce::OwnedArray<Knob> knobs;
};

class FxRow : public juce::Component
{
public:
    FxRow (juce::AudioProcessorValueTreeState&, const juce::String& name, const juce::String& onId,
           std::vector<FxSettings::Item> items);
    void paint (juce::Graphics&) override;
    void resized() override;
    void mouseDown (const juce::MouseEvent&) override;
private:
    juce::AudioProcessorValueTreeState& apvts;
    juce::String name;
    std::vector<FxSettings::Item> items;
    PowerButton power;
    juce::AudioProcessorValueTreeState::ButtonAttachment att;
};

class MasterPanel : public Panel
{
public:
    explicit MasterPanel (juce::AudioProcessorValueTreeState&);
    ~MasterPanel() override { }
    void paint (juce::Graphics&) override;
    void resized() override;
    float lvlL = 0, lvlR = 0;
private:
    Knob knob;
};

//==============================================================================
class TribalEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit TribalEditor (TribalProcessor&);
    ~TribalEditor() override;
    void paint (juce::Graphics&) override;
    void resized() override;
private:
    void timerCallback() override;
    TribalProcessor& proc;
    juce::SharedResourcePointer<TribalLNF> lnf;
    juce::Image header;

    BankList bankList;
    Knob volume, pan, glide, pitch;
    HeroPanel hero;
    Panel envPanel { "ENV (ADSR)" }, filterPanel { "FILTER" }, lfoPanel { "LFO" }, fxPanel { "FX SECTION", true };
    Knob atk, dec, sus, rel, cutoff, res, lrate, ldepth;
    juce::ComboBox ftype, lshape, ltarget;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> ftypeAtt, lshapeAtt, ltargetAtt;
    FxRow fxEq, fxComp, fxChorus, fxDelay, fxReverb;
    MasterPanel master;
    Wheel modWheel { false }, pitchWheel { true };
    juce::Label modLbl, pitchLbl;
    TribalKeyboard keyboard;
};
