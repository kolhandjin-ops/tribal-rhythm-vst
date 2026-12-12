# Tribal Rhythm VST  (DJ Narsingh, Chakradharpur)

Jharkhand / Nagpuri / Adivasi Mandar beat studio. Sample-based VST3 instrument
with your Dumeng / Kolhan one-shots built in (38 samples, no extra files needed).

## Kaise bajaye
Piano roll me notes daalo (FL Studio me **C3 = pehla sample**).

| Mode  | Kya hota hai |
|-------|--------------|
| KIT   | Har key ka apna sample. Bank ka pehla sample C3 (MIDI 36) par, phir upar chromatic. Keyboard par numbers (1, 2, 3 ...) dikhte hain. |
| KEYS  | Ek sample (< > se chuno) poore keyboard par pitch hoke bajta hai. Original pitch = C5 (MIDI 60). |

| Trigger  | Matlab |
|----------|--------|
| ONE-SHOT | Sample poora bajta hai, note chhota ho to bhi. |
| GATE     | Note chhodte hi Release ke saath band. |

## Tumhare FLP ka beat (Kolhan Mandar Narsingh.flp)
Plugin ka pehla bank **Kolhan FLP Kit** hai (default yahi khulta hai). Isme FPC ke 18 pads ke samples
tumhare piano roll ke hisaab se keys **F5 se A#6** (MIDI 65 se 82) par rakhe hain. Poora map `Extras/KEYMAP.txt` me hai.
FPC ki jagah plugin lagao, wahi notes chalenge. `Extras/Kolhan_Mandar_Narsingh_beat.mid` me wahi 66 notes
(130 BPM, velocity samet) hain, agar piano roll me dobara daalna ho.
`Extras/Beat_preview_from_plugin.wav` plugin se render kiya hua beat hai.

## Banks
Kolhan FLP Kit (18, keys F5-A#6) / Dumeng Mandar (23) / Kolhan Mandar (3) / Mandar Hits (6: Ding, Chang, Chak, Dheng, Kick) /
Dholak & Perc (4) / Jhankar (2) / All Samples (38).

## Controls
Volume, Pan, Pitch (-12..+12 st), Glide (Keys mode me slide), ADSR, Filter (LP/HP/BP),
LFO (Sine/Tri/Square/Saw -> Pitch / Filter / Volume), FX: EQ, Comp, Chorus, Delay, Reverb
(power button on/off, `>` dabao to settings), Master + meter. Mod wheel = LFO depth, Pitch wheel = +/-2 semitone.

## Windows par VST3 banana (bina coding ke)
1. github.com par free account banao, **New repository** banao (Private chalega).
2. Is poore folder ki files upload karo (Add file > Upload files; `.github` folder samet).
3. **Actions** tab > "Build Tribal Rhythm VST" > Run workflow. ~10-15 min lagte hain.
4. Khatam hone par run kholo, neeche **Artifacts** se `Tribal-Rhythm-VST3-Windows` download karo.
5. Zip kholo, `Tribal Rhythm VST.vst3` folder ko copy karo:
   `C:\Program Files\Common Files\VST3\`
6. FL Studio: Options > Manage plugins > **Find installed plugins**. Phir Add > Tribal Rhythm VST.

## Khud compile karna ho (Visual Studio 2022 + CMake)
```
cmake -S . -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Release --target TribalRhythm_VST3
```
Output: `build/TribalRhythm_artefacts/Release/VST3/`

## License note
Plugin JUCE 8 framework par bana hai. Personal use theek hai. Plugin bechna / publicly
distribute karna ho to JUCE ka license (juce.com/juce-8-licence) check kar lo.
