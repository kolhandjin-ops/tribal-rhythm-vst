#include <JuceHeader.h>
#include "../Source/PluginProcessor.h"
#include "../Source/PluginEditor.h"

static void setP (TribalProcessor& p, const char* id, float realValue)
{
    auto* par = p.apvts.getParameter (id);
    par->setValueNotifyingHost (par->convertTo0to1 (realValue));
}

static bool render (TribalProcessor& p, int note, int blocks, float& peak, bool& bad)
{
    juce::AudioBuffer<float> buf (2, 512);
    peak = 0; bad = false;
    for (int b = 0; b < blocks; ++b)
    {
        juce::MidiBuffer m;
        if (b == 0) m.addEvent (juce::MidiMessage::noteOn (1, note, 0.9f), 10);
        if (b == 2) m.addEvent (juce::MidiMessage::noteOff (1, note), 5);
        p.processBlock (buf, m);
        for (int c = 0; c < 2; ++c)
            for (int i = 0; i < 512; ++i)
            {
                const float v = buf.getSample (c, i);
                if (! std::isfinite (v)) bad = true;
                peak = juce::jmax (peak, std::abs (v));
            }
    }
    return peak > 0.001f && ! bad;
}

int main()
{
    juce::ScopedJuceInitialiser_GUI init;
    int fails = 0;
    {
        TribalProcessor p;
        p.setPlayConfigDetails (0, 2, 44100.0, 512);
        p.prepareToPlay (44100.0, 512);
        std::cout << "banks: " << p.getNumBanks() << "\n";
        for (int b = 0; b < p.getNumBanks(); ++b)
        {
            setP (p, "bank", (float) b);
            for (int i = 0; i < p.getBankSize (b); ++i)
            {
                float pk; bool bad;
                const bool ok = render (p, p.getBankBase (b) + i, 6, pk, bad);
                if (! ok) { ++fails; std::cout << "FAIL kit bank " << b << " idx " << i << " peak " << pk << " bad " << bad << "\n"; }
            }
            std::cout << p.getBankName (b) << " (" << p.getBankSize (b) << ") ok\n";
        }
        // keys mode, pitched, glide, filter, lfo, all fx
        setP (p, "bank", 0); setP (p, "mode", 1); setP (p, "sel", 3); setP (p, "glide", 120);
        setP (p, "ftype", 2); setP (p, "cutoff", 1500); setP (p, "res", 0.7f);
        setP (p, "ldepth", 0.6f); setP (p, "ltarget", 1); setP (p, "trig", 1);
        setP (p, "atk", 20); setP (p, "sus", 0.5f);
        for (auto id : { "eq_on", "cp_on", "ch_on", "dl_on", "rv_on" }) setP (p, id, 1.0f);
        setP (p, "eq_lo", 6); setP (p, "eq_hi", -6);
        for (int n : { 48, 60, 72, 84 })
        {
            float pk; bool bad;
            if (! render (p, n, 40, pk, bad)) { ++fails; std::cout << "FAIL keys/fx note " << n << " peak " << pk << " bad " << bad << "\n"; }
            else std::cout << "keys/fx note " << n << " peak " << pk << "\n";
        }
        // state round trip
        juce::MemoryBlock mb; p.getStateInformation (mb);
        p.setStateInformation (mb.getData(), (int) mb.getSize());

        // reset to defaults for the screenshot
        setP (p, "mode", 0); setP (p, "trig", 0); setP (p, "glide", 0); setP (p, "ftype", 0);
        setP (p, "cutoff", 20000); setP (p, "res", 0.1f); setP (p, "ldepth", 0); setP (p, "atk", 0); setP (p, "sus", 1);
        for (auto id : { "eq_on", "cp_on", "ch_on", "dl_on", "rv_on" }) setP (p, id, 0.0f);
        setP (p, "eq_on", 1); setP (p, "rv_on", 1);
        setP (p, "master", -3.0f);
        p.lastBank.store (0); p.lastIndex.store (4); p.playFrac.store (0.35f);
        p.keyboardState.noteOn (1, 40, 0.8f);
        p.keyboardState.noteOn (1, 44, 0.8f);

        std::unique_ptr<juce::AudioProcessorEditor> ed (p.createEditor());
        ed->setBounds (0, 0, 1200, 675);
        auto* te = dynamic_cast<TribalEditor*> (ed.get());
        (void) te;
        juce::Thread::sleep (50);
        auto img = ed->createComponentSnapshot (ed->getLocalBounds(), true, 1.0f);
        juce::File out ("/home/claude/ui_snapshot.png");
        out.deleteFile();
        juce::FileOutputStream fo (out);
        juce::PNGImageFormat().writeImageToStream (img, fo);
        std::cout << "snapshot " << img.getWidth() << "x" << img.getHeight() << "\n";
    }
    // ---- render the FLP beat through the plugin (bank 0 = Kolhan FLP Kit, keys 65-82) ----
    {
        TribalProcessor p;
        p.setPlayConfigDetails (0, 2, 44100.0, 512);
        p.prepareToPlay (44100.0, 512);
        setP (p, "bank", 0); setP (p, "mode", 0);
        struct N { double t; int key; float vel; };
        std::vector<N> ns;
        juce::StringArray lines; lines.addLines (juce::File ("/home/claude/flp/notes.txt").loadFileAsString());
        for (auto& l : lines)
        {
            auto tk = juce::StringArray::fromTokens (l, " ", "");
            if (tk.size() < 4) continue;
            ns.push_back ({ tk[0].getDoubleValue() / 96.0 * 60.0 / 130.0 * 44100.0, tk[2].getIntValue(), tk[3].getFloatValue() / 127.0f });
        }
        const int total = (int) (44100.0 * (16.0 * 60.0 / 130.0 + 1.5));
        juce::AudioBuffer<float> out (2, total);
        juce::AudioBuffer<float> blk (2, 512);
        int unmapped = 0; for (auto& n : ns) if (p.getMappedIndex (n.key) < 0) ++unmapped;
        std::cout << "beat notes " << ns.size() << " unmapped " << unmapped << "\n";
        for (int pos = 0; pos < total; pos += 512)
        {
            const int n = juce::jmin (512, total - pos);
            juce::MidiBuffer m;
            for (auto& x : ns) if (x.t >= pos && x.t < pos + n)
            {
                m.addEvent (juce::MidiMessage::noteOn (1, x.key, x.vel), (int) (x.t - pos));
            }
            juce::AudioBuffer<float> b (blk.getArrayOfWritePointers(), 2, n);
            p.processBlock (b, m);
            for (int c = 0; c < 2; ++c) out.copyFrom (c, pos, b, c, 0, n);
        }
        float pk = out.getMagnitude (0, total);
        std::cout << "beat peak " << pk << "\n";
        juce::File wf ("/home/claude/beat_preview.wav"); wf.deleteFile();
        juce::WavAudioFormat wav;
        std::unique_ptr<juce::AudioFormatWriter> w (wav.createWriterFor (new juce::FileOutputStream (wf), 44100.0, 2, 16, {}, 0));
        if (w) w->writeFromAudioSampleBuffer (out, 0, total);
        if (pk < 0.01f || unmapped > 0) ++fails;
    }
    std::cout << (fails == 0 ? "ALL OK" : "FAILURES") << "\n";
    return fails;
}
