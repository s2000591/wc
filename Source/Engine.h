#pragma once
// Rannikko: West Coast -tyyppinen syntikkamoottori (ei JUCEa).
//
// Ääni (per ääni, 4× ylinäytteistettynä):
//   modulaatio-oskillaattori (sini → kolmio → saha, taajuus = suhde × nuotti)
//     → läpi nollan menevä lineaarinen FM ja AM/rengas pääoskillaattoriin
//   pääoskillaattori (sini ↔ kolmio) → sinitaittaja (Taitto, Symmetria)
//   → lowpass gate: vaktroolimalli (nopea nousu, hidas ja epälineaarinen palautuminen)
//     ohjaa yhtä aikaa alipäästöä ja voimakkuutta (Combi / LP / VCA)
// Verho (Buchla 281 -henkinen): Attack, Decay, Pito (pois = isku/pluck, päällä = pito).
// Epävarmuus (Source of Uncertainty): nuottikohtainen satunnaisuus ja hidas ajelehtiminen.
// Music Easel -henkiset lisät:
//   Matala: modulaatio-oskillaattori LFO-alueelle (0.25–16 Hz): FM = vibrato, AM = tremolo.
//   Pulssi (Easelin Pulser): vapaa tai tempoon tahdistettu pulssi, joka iskee verhon uudestaan
//     pohjassa olevilla nuoteilla ja/tai askeltaa sekvensseriä.
//   Sekvensseri (Easelin 5-portainen Sequential Voltage Source): 2–5 askelta, ohjaa säveltä
//     (valinnaisesti puolisävelille lukittuna) ja sointia (taitto + FM).
//   Paine: kosketinpaine (MIDI aftertouch tai editorin kosketuslevy) avaa LPG:tä ja taittaa.
// Lopussa jousikaiku (Easelin jousi-henkinen) ja turvaketju pluginissa.
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <vector>
#include "KhFilters.h"
#include "WestCoast.h"
#include "Fx.h"           // kfx::Spring

namespace wc
{
constexpr double kPi = 3.14159265358979323846;
inline double clampd (double x, double a, double b) { return std::min (b, std::max (a, x)); }

enum LpgMode { lpgCombi = kfx::VactrolLpg::combi, lpgLp = kfx::VactrolLpg::lp, lpgVca = kfx::VactrolLpg::vca };
using kfx::sinPh;

struct Params
{
    // modulaatio-oskillaattori
    float modRatio = 2.0f;    // modulaattorin taajuus = suhde × nuotti
    bool ratioSnap = true;    // suhde lukittuu puolikkaisiin (harmoninen)
    float modShape = 0.0f;    // 0 sini, 0.5 kolmio, 1 saha
    float fmIndex = 0.0f;     // 0..1
    float fmEnv = 0.0f;       // verho -> FM
    float am = 0.0f;          // 0..1 (1 = rengasmodulaatio)
    // pääoskillaattori
    float tune = 0.0f;        // puolisävelinä
    float priShape = 0.0f;    // 0 sini, 1 kolmio
    float fold = 0.0f;        // 0..1
    float foldSym = 0.0f;     // -1..1
    float foldEnv = 0.0f;     // verho -> taitto
    // lowpass gate
    int lpgMode = lpgCombi;
    float lpgLevel = 0.0f;    // perusavaus 0..1
    float lpgEnv = 1.0f;      // verho -> LPG
    float lpgDecay = 0.4f;    // vaktroolin palautumisaika (s)
    float lpgRes = 0.0f;      // 0..1
    // verho
    float attack = 0.001f;    // s
    float decay = 0.05f;      // s
    bool hold = false;        // Pito: verho pysyy ylhäällä niin kauan kuin kosketin on pohjassa
    // muut
    float uncertainty = 0.0f; // 0..1
    float velocity = 0.6f;    // velocityn vaikutus LPG:hen
    float spring = 0.0f;      // jousikaiun määrä
    float width = 0.3f;       // äänien stereolevitys
    float glide = 0.0f;       // s
    bool mono = false;
    float volumeDb = 0.0f;
    // Easel-lisät (oletuksilla ääni on täsmälleen sama kuin ennen)
    bool modLow = false;      // modulaatio-oskillaattori LFO-alueelle
    int pulseMode = 0;        // 0 pois, 1 iskee verhon, 2 askeltaa sekvensseriä, 3 molemmat
    int pulseDiv = 0;         // 0 vapaa (pulseRate), muuten tahdistettu (pulseQuarters)
    float pulseRate = 4.0f;   // Hz
    std::array<float, 5> seq { 0, 0, 0, 0, 0 }; // -1..1
    int seqLen = 5;           // 2..5
    float seqPitch = 0.0f;    // puolisävelinä täydellä arvolla
    bool seqQuant = true;     // sävel lukittuu puolisävelille
    float seqTimbre = 0.0f;   // -1..1: taitto + FM
    float pressLpg = 0.0f;    // paine -> LPG
    float pressFold = 0.0f;   // paine -> taitto
};

// tahdistetun pulssin pituus neljäsosina (pulseDiv 1..)
inline double pulseQuarters (int div)
{
    static const double q[] = { 0, 4.0, 2.0, 1.0, 0.5, 0.25, 2.0 / 3.0, 1.0 / 3.0, 1.0 / 6.0 };
    return q[std::clamp (div, 0, 8)];
}

inline double snapRatio (double r)
{
    // harmoniset suhteet: 1/4, 1/2, 1, 1.5, 2, 2.5, ... (FM:n kellomaiset epäharmoniset suhteet saa kun snap on pois)
    if (r < 1.0) return r < 0.375 ? 0.25 : (r < 0.75 ? 0.5 : 1.0);
    return std::round (r * 2.0) / 2.0;
}

// pieni deterministinen satunnaisgeneraattori (xorshift)
struct Rng
{
    uint32_t s = 0x9E3779B9u;
    float uni() { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return (float) (s >> 8) * (1.0f / 16777216.0f); }
    float bi() { return uni() * 2.0f - 1.0f; }
};

// ---------------------------------------------------------------------------
class Engine
{
public:
    static constexpr int kVoices = 8;
    static constexpr int kOs = 8;   // v0.3: 4 -> 8 (taittajan ja FM:n laskostuminen, ks. README: Äänen siivous)

    void prepare (double sampleRate)
    {
        fs = sampleRate;
        fs4 = fs * kOs;   // (nimi historiallinen: ylinäytteistetty taajuus)
        spring.prepare (fs);
        heldStack.clear(); heldStack.reserve (128);
        for (auto& v : voices) v = Voice {};
        for (int i = 0; i < kVoices; ++i) voices[(size_t) i].rng.s = 0x1234567u + 7919u * (uint32_t) i;
        dcL = dcR = 0; dcXL = dcXR = 0;
    }
    void setParams (const Params& np) { p = np; }

    void noteOn (int note, float vel)
    {
        ++age;
        if (p.mono)
        {
            Voice& v = voices[0];
            const bool legato = v.active && v.gate;
            heldStack.erase (std::remove (heldStack.begin(), heldStack.end(), note), heldStack.end());
            heldStack.push_back (note);
            start (v, note, vel, legato);
            return;
        }
        // vapaa ääni tai vanhin
        Voice* best = nullptr;
        for (auto& v : voices) if (! v.active) { best = &v; break; }
        if (! best)
        {
            best = &voices[0];
            for (auto& v : voices) if (v.age < best->age) best = &v;
        }
        start (*best, note, vel, false);
        best->pan = (float) (((age % 2) ? 1 : -1) * (0.3 + 0.7 * ((age / 2) % 3) / 2.0));
    }

    void noteOff (int note)
    {
        if (p.mono)
        {
            heldStack.erase (std::remove (heldStack.begin(), heldStack.end(), note), heldStack.end());
            Voice& v = voices[0];
            if (v.note == note)
            {
                if (! heldStack.empty()) start (v, heldStack.back(), v.vel, true); // palaa edelliseen (liuku)
                else v.gate = false;
            }
            return;
        }
        for (auto& v : voices) if (v.active && v.gate && v.note == note) v.gate = false;
    }

    void allNotesOff (bool hard)
    {
        heldStack.clear();
        for (auto& v : voices) { v.gate = false; if (hard) v.active = false; }
    }

    void render (float* L, float* R, int n)
    {
        const double g = std::pow (10.0, p.volumeDb / 20.0) * 0.5;
        envAtt = 1.0 / (std::max (0.0005, (double) p.attack) * fs);
        envDec = std::exp (-6.9 / (std::max (0.002, (double) p.decay) * fs));
        driftK = 1.0 / (0.8 * fs);
        pressK = 1.0 - std::exp (-1.0 / (0.01 * fs));
        for (int i = 0; i < n; ++i)
        {
            pulseTick();
            double l = 0, r = 0;
            for (auto& v : voices)
            {
                if (! v.active) continue;
                const double y = tick (v);
                l += y * v.panL;
                r += y * v.panR;
            }
            // DC pois (taittajan symmetria ja AM tuottavat DC:tä)
            const double ol = l - dcXL + 0.9995 * dcL; dcXL = l; dcL = ol;
            const double orr = r - dcXR + 0.9995 * dcR; dcXR = r; dcR = orr;
            float fl = (float) (ol * g), fr = (float) (orr * g);
            spring.process (fl, fr, p.spring * 0.9f);
            L[i] = fl; R[i] = fr;
        }
    }

    int activeVoices() const { int c = 0; for (auto& v : voices) c += v.active; return c; }

    void setTransport (double bpm_, double ppq_, bool playing_) { bpm = bpm_ > 1 ? bpm_ : 120.0; ppq = ppq_; playing = playing_; }
    // paine 0..1: note < 0 = kanavapaine (kaikki äänet)
    void pressure (int note, float value)
    {
        for (auto& v : voices) if (v.active && (note < 0 || v.note == note)) v.pressTarget = std::clamp (value, 0.0f, 1.0f);
    }
    // editorille
    int seqStep() const { return step; }
    uint32_t pulseCount() const { return pulses; }

private:
    struct Voice
    {
        bool active = false, gate = false;
        int note = 60;
        float vel = 1;
        uint64_t age = 0;
        float pan = 0;
        double pitch = 60, pitchTarget = 60;   // puolisävelinä
        double phM = 0, phP = 0;                // vaiheet 0..1
        // verho
        int envStage = 0;                       // 0 = pois, 1 = nousu, 2 = pito, 3 = lasku
        double env = 0;
        // epävarmuus
        float rFold = 0, rFm = 0, rLpg = 0, rPitch = 0;
        double drift = 0, driftTarget = 0;
        int driftCount = 0;
        Rng rng;
        kfx::Decim2 dnA, dnB, dnC;               // 8x -> 4x -> 2x -> 1x
        kfx::VactrolLpg lpg;
        double panL = 0.7071, panR = 0.7071;
        // ohjausnopeudella (joka 8. näyte) lasketut
        int ctl = 0;
        double incP = 0, incM = 0, I = 0, foldAmt = 0;
        double vib = 0;                          // Matala: vibraton syvyys (oktaaveina)
        float pressTarget = 0; double press = 0; // kosketinpaine
    };
    static constexpr int kCtl = 8;

    Params p;
    double fs = 48000, fs4 = 192000;
    std::array<Voice, kVoices> voices {};
    std::vector<int> heldStack;
    uint64_t age = 0;
    kfx::Spring spring;
    double dcL = 0, dcR = 0, dcXL = 0, dcXR = 0;
    double envAtt = 0.01, envDec = 0.999, driftK = 1e-5;
    // pulssi ja sekvensseri
    double bpm = 120, ppq = 0, pulsePh = 0, pressK = 0.001;
    bool playing = false;
    long long lastPulseIdx = -1;
    int step = 0;
    uint32_t pulses = 0;

    bool anyGate() const { for (auto& v : voices) if (v.active && v.gate) return true; return false; }

    void onPulse()
    {
        ++pulses;
        if (p.pulseMode & 2) step = (step + 1) % std::clamp (p.seqLen, 2, 5);
        if (p.pulseMode & 1)
            for (auto& v : voices) if (v.active && v.gate) v.envStage = 1;
    }

    void pulseTick()
    {
        if (p.pulseMode == 0) return;
        if (p.pulseDiv == 0)
        {
            pulsePh += p.pulseRate / fs;
            if (pulsePh >= 1.0) { pulsePh -= std::floor (pulsePh); onPulse(); }
            return;
        }
        const double q = pulseQuarters (p.pulseDiv);
        if (playing)
        {
            const long long idx = (long long) std::floor (ppq / q + 1e-9);
            if (lastPulseIdx >= 0 && idx != lastPulseIdx) onPulse();
            lastPulseIdx = idx;
        }
        else
        {
            lastPulseIdx = -1;
            pulsePh += bpm / 60.0 / q / fs;
            if (pulsePh >= 1.0) { pulsePh -= std::floor (pulsePh); onPulse(); }
        }
        ppq += bpm / 60.0 / fs;
    }

    double seqValue() const { return p.seq[(size_t) std::clamp (step, 0, 4)]; }

    void start (Voice& v, int note, float vel, bool legato)
    {
        // ensimmäinen nuotti (muita ei pohjassa): pulssi ja sekvensseri alkavat alusta, jotta rytmi alkaa nuotista
        if (! legato && ! anyGate()) { step = 0; pulsePh = 0; }
        v.pressTarget = 0;
        v.note = note;
        v.vel = vel;
        v.age = age;
        v.gate = true;
        v.pitchTarget = note;
        if (! v.active || p.glide <= 0.0005f || ! p.mono) v.pitch = note;
        v.lpg.inputSat = false;   // v0.3: kyllästys tehdään ylinäytteistettynä (tick)
        if (! v.active) { v.lpg.reset(); v.phM = v.phP = 0; v.env = 0; v.dnA.reset(); v.dnB.reset(); v.dnC.reset(); }
        v.active = true;
        if (! legato || ! p.hold) v.envStage = 1; // pluck soi aina uudestaan; pito-tilassa legato ei iske
        const float u = p.uncertainty;
        v.rFold = u * v.rng.bi();
        v.rFm = u * v.rng.bi();
        v.rLpg = u * v.rng.bi();
        v.rPitch = u * v.rng.bi();
    }

    // verho: nousu lineaarisena, lasku eksponentiaalisena (-60 dB decay-ajassa)
    void envTick (Voice& v)
    {
        switch (v.envStage)
        {
            case 1:
                v.env += envAtt;
                if (v.env >= 1.0) { v.env = 1.0; v.envStage = (p.hold && v.gate) ? 2 : 3; }
                break;
            case 2:
                if (! v.gate || ! p.hold) v.envStage = 3;
                break;
            case 3:
                v.env *= envDec;
                if (v.env < 1e-5) { v.env = 0; v.envStage = 0; }
                break;
            default: break;
        }
    }

    void control (Voice& v)
    {
        const double u = p.uncertainty;
        const double sv = (p.pulseMode & 2) ? seqValue() : 0.0;
        double seqSt = p.seqPitch * sv;
        if (p.seqQuant) seqSt = std::round (seqSt);
        const double note = v.pitch + p.tune + seqSt + u * (0.15 * v.rPitch + 0.12 * v.drift);
        const double fP = 440.0 * std::pow (2.0, (note - 69.0) / 12.0);
        const double ratio = p.ratioSnap ? snapRatio (p.modRatio) : p.modRatio;
        const double fM = p.modLow ? (double) p.modRatio : fP * ratio;   // Matala: suhde-nuppi = Hz
        const double e = v.env;
        const double pr = v.press;
        const double idx = clampd (p.fmIndex + p.fmEnv * e + 0.3 * u * (v.rFm + 0.5 * v.drift) + 0.3 * p.seqTimbre * sv, 0.0, 1.5);
        if (p.modLow) { v.I = 0; v.vib = 0.25 * idx * idx; }   // vibrato enintään ~±0.56 oktaavia
        else { v.I = 8.0 * idx * idx; v.vib = 0; }
        v.incP = fP / fs4;
        v.incM = fM / fs4;
        v.foldAmt = clampd (p.fold + p.foldEnv * e + 0.35 * u * (v.rFold + 0.5 * v.drift) + 0.5 * p.seqTimbre * sv
                            + p.pressFold * pr, 0.0, 1.2);
        v.lpg.control (fs, p.lpgDecay, p.lpgMode);
        const double pan = std::clamp ((double) v.pan * p.width, -1.0, 1.0);
        v.panL = std::sqrt (0.5 * (1 - pan));
        v.panR = std::sqrt (0.5 * (1 + pan));
    }

    static void sinit (const double (&ph)[kOs], double (&u)[kOs])
    {
#if KFX_WC_SSE2
        for (int k = 0; k < kOs; k += 2) _mm_storeu_pd (u + k, kfx::sinPh2 (_mm_loadu_pd (ph + k)));
#else
        for (int k = 0; k < kOs; ++k) u[k] = sinPh (ph[k]);
#endif
    }
    double tick (Voice& v)
    {
        envTick (v);
        // liuku ja ajelehtiminen (hidas satunnainen, ~0.5 Hz)
        if (p.glide > 0.0005f && p.mono) v.pitch += (v.pitchTarget - v.pitch) * (1.0 - std::exp (-1.0 / (p.glide * fs)));
        else v.pitch = v.pitchTarget;
        if (--v.driftCount <= 0) { v.driftTarget = v.rng.bi(); v.driftCount = (int) (fs * (0.6 + 1.4 * v.rng.uni())); }
        v.drift += (v.driftTarget - v.drift) * driftK;
        const double u = p.uncertainty;
        const double e = v.env;
        v.press += (v.pressTarget - v.press) * pressK;
        if (--v.ctl <= 0) { v.ctl = kCtl; control (v); }
        const double I = v.I, foldAmt = v.foldAmt, sym = p.foldSym;
        const double fMinc = v.incM;
        // 4x: oskillaattorit ja taittaja
        double s4[kOs], phM[kOs], ms[kOs], mm[kOs], phP[kOs];
        const double sh = p.modShape, am = p.am, priShape = p.priShape;
        // modulaattori
        for (auto& x : phM) { v.phM += fMinc; v.phM -= kfx::lattia (v.phM); x = v.phM; }
        if (sh < 0.5) sinit (phM, ms);
        for (int k = 0; k < kOs; ++k)
        {
            const double mt = 1.0 - 4.0 * std::abs (phM[k] - 0.5);                // kolmio -1..1 (huippu keskellä)
            if (sh < 0.5) { mm[k] = ms[k] + (mt - ms[k]) * (sh * 2.0); continue; }
            double mw = 2.0 * phM[k] - 1.0;                                        // saha, PolyBLEP (v0.3: ennen paljas -> laskostui FM:ssä)
            const double t = phM[k], dt = std::min (0.5, fMinc);
            if (t < dt) { const double q = t / dt; mw -= q + q - q * q - 1.0; }
            else if (t > 1.0 - dt) { const double q = (t - 1.0) / dt; mw -= q * q + q + q + 1.0; }
            mm[k] = mt + (mw - mt) * ((sh - 0.5) * 2.0);
        }
        // pääoskillaattori: läpi nollan menevä lineaarinen FM
        for (int k = 0; k < kOs; ++k)
        {
            v.phP += (v.vib > 0 ? v.incP * std::exp2 (v.vib * mm[k]) : v.incP) + I * fMinc * mm[k]; v.phP -= kfx::lattia (v.phP); phP[k] = v.phP;
        }
        // Muodon valinta, AM -> rengas, sinitaittaja ja LPG:n tulon pehmeä kyllästys (v0.3: ylinäytteistettynä, ennen peruskellolla: laskostui)
#if KFX_WC_SSE2
        const auto k2 = [] (double x) { return _mm_set1_pd (x); };
        for (int k = 0; k < kOs; k += 2)      // kaksi näytettä kerralla, bitilleen sama tulos kuin alla
        {
            const __m128d ph = _mm_loadu_pd (phP + k), ps = kfx::sinPh2 (ph);
            const __m128d pt = _mm_sub_pd (k2 (1.0), _mm_mul_pd (k2 (4.0), _mm_andnot_pd (k2 (-0.0), _mm_sub_pd (ph, k2 (0.5)))));
            __m128d x = _mm_add_pd (ps, _mm_mul_pd (_mm_sub_pd (pt, ps), k2 (priShape)));
            x = _mm_mul_pd (x, _mm_add_pd (k2 (1.0 - am), _mm_mul_pd (k2 (am), _mm_loadu_pd (mm + k))));
            const __m128d xi = _mm_mul_pd (k2 (0.9), kfx::sinFold2 (x, foldAmt, sym));
            const __m128d y = _mm_div_pd (_mm_mul_pd (xi, _mm_add_pd (k2 (27.0), _mm_mul_pd (xi, xi))), _mm_add_pd (k2 (27.0), _mm_mul_pd (_mm_mul_pd (k2 (9.0), xi), xi)));
            _mm_storeu_pd (s4 + k, _mm_div_pd (y, k2 (0.9)));
        }
#else
        for (int k = 0; k < kOs; ++k)
        {
            const double ps = sinPh (phP[k]), pt = 1.0 - 4.0 * std::abs (phP[k] - 0.5);
            double x = ps + (pt - ps) * priShape;
            x *= 1.0 - am + am * mm[k];
            s4[k] = kfx::VactrolLpg::softSat (0.9 * kfx::sinFold (x, foldAmt, sym)) / 0.9;
        }
#endif
        const double a = v.dnA.down (s4[0], s4[1]), b = v.dnA.down (s4[2], s4[3]);
        const double c4 = v.dnA.down (s4[4], s4[5]), d4 = v.dnA.down (s4[6], s4[7]);
        const double ab = v.dnB.down (a, b), cd = v.dnB.down (c4, d4);
        const double osc = v.dnC.down (ab, cd);

        // lowpass gate
        const double velG = 1.0 - p.velocity + p.velocity * v.vel;
        // Taso pitää portin auki vain koskettimen ollessa pohjassa (muuten polyfoniset äänet jäisivät soimaan)
        const double c = clampd ((v.gate ? p.lpgLevel + p.pressLpg * v.press : 0.0) + p.lpgEnv * e * velG
                                 + 0.25 * u * v.rLpg * (e > 0.001 ? 1.0 : 0.0), 0.0, 1.0);
        const double y = v.lpg.process (osc, c, p.lpgMode, p.lpgRes);
        // ääni vapautuu, kun verho on loppunut ja vaktrooli pimennyt (pluck vapautuu vaikka kosketin olisi pohjassa)
        // (pulssin iskiessä tai paineen avatessa porttia pohjassa oleva nuotti pidetään hengissä)
        const bool keepHeld = p.lpgLevel > 0.0005f || p.pressLpg > 0.0005f || (p.pulseMode & 1) != 0;
        if (v.envStage == 0 && v.lpg.lightLevel() < 2e-4 && (! v.gate || ! keepHeld)) v.active = false;
        return y;
    }
};
} // namespace wc
