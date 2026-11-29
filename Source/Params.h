#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <utility>
#include <vector>
#include "Engine.h"

namespace wc
{
inline juce::String u8 (const char* s) { return juce::String::fromUTF8 (s); }

namespace id
{
    inline constexpr auto modRatio = "modRatio", ratioSnap = "ratioSnap", modShape = "modShape", fmIndex = "fmIndex",
                          fmEnv = "fmEnv", am = "am";
    inline constexpr auto tune = "tune", priShape = "priShape", fold = "fold", foldSym = "foldSym", foldEnv = "foldEnv";
    inline constexpr auto lpgMode = "lpgMode", lpgLevel = "lpgLevel", lpgEnv = "lpgEnv", lpgDecay = "lpgDecay", lpgRes = "lpgRes";
    inline constexpr auto attack = "attack", decay = "decay", hold = "hold";
    inline constexpr auto uncertainty = "uncertainty", velocity = "velocity";
    inline constexpr auto spring = "spring", width = "width", glide = "glide", mono = "mono", volume = "volume";
    // Easel-lisät
    inline constexpr auto modLow = "modLow", pulseMode = "pulseMode", pulseDiv = "pulseDiv", pulseRate = "pulseRate";
    inline constexpr auto seq1 = "seq1", seq2 = "seq2", seq3 = "seq3", seq4 = "seq4", seq5 = "seq5";
    inline constexpr auto seqLen = "seqLen", seqPitch = "seqPitch", seqQuant = "seqQuant", seqTimbre = "seqTimbre";
    inline constexpr auto pressLpg = "pressLpg", pressFold = "pressFold";
    inline const char* const seqIds[5] = { seq1, seq2, seq3, seq4, seq5 };
}

inline const juce::StringArray& pulseModeNames()
{
    static const juce::StringArray n { "Pois", "Isku", "Askel", "Isku + askel" };
    return n;
}
inline const juce::StringArray& pulseDivNames()
{
    static const juce::StringArray n { "Vapaa", "1/1", "1/2", "1/4", "1/8", "1/16", "1/4T", "1/8T", "1/16T" };
    return n;
}

inline const juce::StringArray& lpgModeNames()
{
    static const juce::StringArray n { "Combi", "LP", "VCA" };
    return n;
}

inline juce::AudioProcessorValueTreeState::ParameterLayout createLayout()
{
    using namespace juce;
    std::vector<std::unique_ptr<RangedAudioParameter>> v;
    auto fl = [&] (const char* pid, const char* name, NormalisableRange<float> r, float def,
                   std::function<String (float, int)> toText = nullptr)
    {
        auto attr = AudioParameterFloatAttributes();
        if (toText) attr = attr.withStringFromValueFunction (toText);
        v.push_back (std::make_unique<AudioParameterFloat> (ParameterID { pid, 1 }, u8 (name), r, def, attr));
    };
    auto bo = [&] (const char* pid, const char* name, bool def)
    { v.push_back (std::make_unique<AudioParameterBool> (ParameterID { pid, 1 }, u8 (name), def)); };
    auto skewed = [] (float lo, float hi, float centre)
    {
        NormalisableRange<float> r (lo, hi);
        r.setSkewForCentre (centre);
        return r;
    };
    auto pct = [] (float x, int) { return String (roundToInt (x * 100.0f)) + " %"; };
    auto secs = [] (float x, int) { return x < 1.0f ? String (x * 1000.0f, x < 0.01f ? 1 : 0) + " ms" : String (x, 2) + " s"; };
    auto bip = [] (float x, int) { return std::abs (x) < 0.01f ? String ("0") : (x > 0 ? "+" : "") + String (roundToInt (x * 100.0f)); };

    // MODULAATIO-OSKILLAATTORI
    fl (id::modRatio, "Suhde", skewed (0.25f, 16.0f, 2.0f), 2.0f, [] (float x, int) { return String (x, x < 1 ? 3 : 2) + "×"; });
    bo (id::ratioSnap, "Harmoninen", true);
    fl (id::modShape, "Mod-muoto", { 0.0f, 1.0f }, 0.0f, [] (float x, int) {
        return x < 0.03f ? String ("Sini") : std::abs (x - 0.5f) < 0.03f ? String ("Kolmio") : x > 0.97f ? String ("Saha") : String (roundToInt (x * 100.0f)) + " %"; });
    fl (id::fmIndex, "FM", { 0.0f, 1.0f }, 0.0f, pct);
    fl (id::fmEnv, "FM-verho", { 0.0f, 1.0f }, 0.0f, pct);
    fl (id::am, "AM", { 0.0f, 1.0f }, 0.0f, pct);

    // PÄÄOSKILLAATTORI
    fl (id::tune, "Viritys", { -24.0f, 24.0f }, 0.0f, [] (float x, int) { return String (x, 2) + " st"; });
    fl (id::priShape, "Muoto", { 0.0f, 1.0f }, 0.0f, [] (float x, int) {
        return x < 0.03f ? String ("Sini") : x > 0.97f ? String ("Kolmio") : String (roundToInt (x * 100.0f)) + " %"; });
    fl (id::fold, "Taitto", { 0.0f, 1.0f }, 0.0f, pct);
    fl (id::foldSym, "Symmetria", { -1.0f, 1.0f }, 0.0f, bip);
    fl (id::foldEnv, "Taitto-verho", { 0.0f, 1.0f }, 0.0f, pct);

    // LOWPASS GATE
    v.push_back (std::make_unique<AudioParameterChoice> (ParameterID { id::lpgMode, 1 }, "LPG-tila", lpgModeNames(), 0));
    fl (id::lpgLevel, "LPG-taso", { 0.0f, 1.0f }, 0.0f, pct);
    fl (id::lpgEnv, "LPG-verho", { 0.0f, 1.0f }, 1.0f, pct);
    fl (id::lpgDecay, "Vaktrooli", skewed (0.03f, 4.0f, 0.4f), 0.4f, secs);
    fl (id::lpgRes, "Resonanssi", { 0.0f, 1.0f }, 0.0f, pct);

    // VERHO
    fl (id::attack, "Attack", skewed (0.0005f, 5.0f, 0.05f), 0.001f, secs);
    fl (id::decay, "Decay", skewed (0.003f, 10.0f, 0.3f), 0.06f, secs);
    bo (id::hold, "Pito", false);

    // EPÄVARMUUS
    fl (id::uncertainty, "Epävarmuus", { 0.0f, 1.0f }, 0.0f, pct);
    fl (id::velocity, "Velocity", { 0.0f, 1.0f }, 0.6f, pct);

    // ULOS
    fl (id::spring, "Jousi", { 0.0f, 1.0f }, 0.15f, pct);
    fl (id::width, "Leveys", { 0.0f, 1.0f }, 0.3f, pct);
    fl (id::glide, "Liuku", skewed (0.0f, 1.0f, 0.15f), 0.0f, secs);
    bo (id::mono, "Mono", false);
    fl (id::volume, "Voimakkuus", { -30.0f, 6.0f }, 0.0f, [] (float x, int) { return String (x, 1) + " dB"; });

    // EASEL-LISÄT (uudet aina loppuun)
    bo (id::modLow, "Matala", false);
    v.push_back (std::make_unique<AudioParameterChoice> (ParameterID { id::pulseMode, 1 }, "Pulssi", pulseModeNames(), 0));
    v.push_back (std::make_unique<AudioParameterChoice> (ParameterID { id::pulseDiv, 1 }, "Pulssin tahti", pulseDivNames(), 0));
    fl (id::pulseRate, "Pulssin nopeus", skewed (0.1f, 30.0f, 3.0f), 4.0f, [] (float x, int) { return String (x, x < 10 ? 2 : 1) + " Hz"; });
    for (int i = 0; i < 5; ++i)
        fl (id::seqIds[i], (std::string ("Askel ") + std::to_string (i + 1)).c_str(), { -1.0f, 1.0f }, 0.0f, bip);
    v.push_back (std::make_unique<AudioParameterInt> (ParameterID { id::seqLen, 1 }, u8 ("Askelia"), 2, 5, 5));
    fl (id::seqPitch, "Sekv. sävel", { 0.0f, 24.0f }, 0.0f, [] (float x, int) { return String (x, 1) + " st"; });
    bo (id::seqQuant, "Puolisävelet", true);
    fl (id::seqTimbre, "Sekv. sointi", { -1.0f, 1.0f }, 0.0f, bip);
    fl (id::pressLpg, "Paine -> LPG", { 0.0f, 1.0f }, 0.0f, pct);
    fl (id::pressFold, "Paine -> taitto", { 0.0f, 1.0f }, 0.0f, pct);

    return { v.begin(), v.end() };
}

struct Preset
{
    const char* name;
    std::vector<std::pair<const char*, float>> values; // muut oletusarvoissa
};

inline const std::vector<Preset>& factoryPresets()
{
    using namespace id;
    static const std::vector<Preset> p {
        { "Init", {} },
        { "Bongo", { { lpgDecay, 0.25f }, { decay, 0.01f }, { fold, 0.15f }, { spring, 0.2f }, { volume, 6.0f } } },
        { "Kello", { { ratioSnap, 0 }, { modRatio, 3.41f }, { fmIndex, 0.25f }, { fmEnv, 0.45f }, { decay, 0.8f },
                     { lpgDecay, 1.2f }, { lpgRes, 0.2f }, { spring, 0.35f }, { volume, -5.0f } } },
        { "Goa-pluck", { { fold, 0.25f }, { foldEnv, 0.5f }, { foldSym, 0.2f }, { decay, 0.12f }, { lpgDecay, 0.18f },
                         { lpgRes, 0.4f }, { modRatio, 1.0f }, { fmIndex, 0.15f }, { volume, 2.0f } } },
        { "Easel-lead", { { mono, 1 }, { glide, 0.08f }, { hold, 1 }, { attack, 0.01f }, { decay, 0.4f }, { fold, 0.45f },
                          { foldSym, 0.3f }, { fmIndex, 0.2f }, { lpgDecay, 0.3f }, { uncertainty, 0.3f }, { spring, 0.25f } } },
        { "Drone", { { hold, 1 }, { attack, 1.5f }, { decay, 3.0f }, { lpgDecay, 2.0f }, { lpgEnv, 0.7f }, { am, 0.5f },
                     { modRatio, 1.5f }, { fold, 0.3f }, { uncertainty, 0.8f }, { spring, 0.5f }, { width, 0.8f } } },
        { "Taittobasso", { { mono, 1 }, { fold, 0.55f }, { foldEnv, 0.3f }, { foldSym, -0.4f }, { decay, 0.2f },
                           { lpgDecay, 0.15f }, { lpgMode, 1 }, { priShape, 1.0f }, { lpgRes, 0.3f }, { spring, 0 }, { tune, -12.0f } } },
        { "Sadepisarat", { { decay, 0.015f }, { lpgDecay, 0.15f }, { uncertainty, 1.0f }, { fmIndex, 0.3f }, { modRatio, 2.5f },
                           { spring, 0.6f }, { width, 1.0f }, { tune, 12.0f }, { volume, 6.0f } } },
        { "Rengaskello", { { ratioSnap, 0 }, { modRatio, 1.47f }, { am, 1.0f }, { decay, 0.6f }, { lpgDecay, 0.9f },
                           { priShape, 0.4f }, { spring, 0.4f } } },
        { "Puupuhallin", { { hold, 1 }, { attack, 0.06f }, { decay, 0.3f }, { lpgEnv, 0.75f }, { lpgDecay, 0.2f },
                           { modRatio, 1.0f }, { fmIndex, 0.12f }, { fmEnv, 0.15f }, { foldSym, 0.5f }, { fold, 0.2f },
                           { uncertainty, 0.2f }, { mono, 1 }, { glide, 0.05f }, { volume, 3.0f } } },
        // Easel-lisät: pidä kosketin pohjassa, pulssi soittaa
        { "Easel-sekvenssi", { { pulseMode, 3 }, { pulseDiv, 4 }, { seq1, 0.0f }, { seq2, 0.5f }, { seq3, -0.25f }, { seq4, 1.0f },
                               { seq5, 0.25f }, { seqPitch, 12.0f }, { decay, 0.08f }, { lpgDecay, 0.2f }, { fold, 0.3f },
                               { foldEnv, 0.3f }, { fmIndex, 0.12f }, { spring, 0.25f }, { volume, 3.0f } } },
        { "Pulssikello", { { pulseMode, 1 }, { pulseRate, 5.0f }, { ratioSnap, 0 }, { modRatio, 3.41f }, { fmIndex, 0.2f },
                           { fmEnv, 0.4f }, { decay, 0.3f }, { lpgDecay, 0.6f }, { uncertainty, 0.5f }, { spring, 0.4f },
                           { width, 0.8f }, { volume, -3.0f } } },
        { "Vibrato-huilu", { { modLow, 1 }, { modRatio, 5.5f }, { fmIndex, 0.3f }, { hold, 1 }, { attack, 0.08f }, { decay, 0.3f },
                             { lpgEnv, 0.8f }, { lpgDecay, 0.2f }, { foldSym, 0.5f }, { fold, 0.2f }, { mono, 1 }, { glide, 0.05f },
                             { spring, 0.3f }, { pressFold, 0.4f }, { volume, 4.0f } } },
        { "Sointisekvenssi", { { pulseMode, 3 }, { pulseDiv, 5 }, { seq1, 1.0f }, { seq2, -0.6f }, { seq3, 0.3f }, { seq4, -1.0f },
                               { seq5, 0.6f }, { seqTimbre, 0.9f }, { fold, 0.3f }, { decay, 0.06f }, { lpgDecay, 0.12f },
                               { lpgRes, 0.3f }, { fmIndex, 0.1f } } },
        { "Painelevy", { { hold, 1 }, { pressLpg, 0.6f }, { pressFold, 0.7f }, { lpgEnv, 0.6f }, { attack, 0.05f }, { decay, 0.5f },
                         { lpgDecay, 0.3f }, { foldSym, 0.2f }, { spring, 0.3f } } },
    };
    return p;
}
} // namespace wc
