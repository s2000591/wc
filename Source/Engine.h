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
// Lopussa jousikaiku (Easelin jousi-henkinen) ja turvaketju pluginissa.
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <vector>
#include "KhFilters.h"

namespace wc
{
constexpr double kPi = 3.14159265358979323846;
inline double clampd (double x, double a, double b) { return std::min (b, std::max (a, x)); }

// nopea sini vaiheesta (0..1): 2 * pi * ph; virhe < 1e-4 (riittää 4x ylinäytteistetylle)
inline double sinPh (double ph)
{
    double x = ph - std::floor (ph + 0.5);               // -0.5..0.5
    x *= 2.0;                                            // -1..1 vastaa -pi..pi
    // sin(pi*x) ≈ x*(pi - x^2*(...)) — 7. asteen pariton polynomi välillä [-1,1]
    const double ax = std::abs (x) > 0.5 ? (x > 0 ? 1.0 - x : -1.0 - x) : x; // symmetria pi - a
    const double z = ax * ax;
    return ax * (3.14159265358979 + z * (-5.16771278 + z * (2.55016403 + z * (-0.59926453))));
}
inline double fastSin (double rad) { return sinPh (rad * (1.0 / (2.0 * kPi))); }

enum LpgMode { lpgCombi = 0, lpgLp, lpgVca };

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
};

inline double snapRatio (double r)
{
    // harmoniset suhteet: 1/4, 1/2, 1, 1.5, 2, 2.5, ... (FM:n kellomaiset epäharmoniset suhteet saa kun snap on pois)
    if (r < 1.0) return r < 0.375 ? 0.25 : (r < 0.75 ? 0.5 : 1.0);
    return std::round (r * 2.0) / 2.0;
}

// 2x-desimaattori: sama 31-kertoiminen Blackman-halfband kuin kirjaston Oversampler2x,
// mutta laskee vain nollasta poikkeavat kertoimet (8 symmetristä paria + keskikerroin).
struct Decim2
{
    static constexpr int N = 31, C = 15;
    struct Coefs
    {
        double h[N] {};
        Coefs()
        {
            double sum = 0;
            for (int n = 0; n < N; ++n)
            {
                const double t = n - C;
                const double sinc = t == 0 ? 0.5 : std::sin (kPi * 0.5 * t) / (kPi * t);
                const double w = 0.42 - 0.5 * std::cos (2 * kPi * n / (N - 1)) + 0.08 * std::cos (4 * kPi * n / (N - 1));
                h[n] = sinc * w; sum += h[n];
            }
            for (auto& c : h) c /= sum;
        }
    };
    static const Coefs& co() { static const Coefs c; return c; }
    double buf[2 * N] {};
    int pos = 0;
    void reset() { std::fill (std::begin (buf), std::end (buf), 0.0); pos = 0; }
    void push (double v) { buf[pos] = v; buf[pos + N] = v; if (++pos == N) pos = 0; }
    double down (double a, double b)
    {
        push (a); push (b);
        const double* x = buf + pos;   // x[0] vanhin ... x[N-1] uusin
        const auto& h = co().h;
        double acc = h[C] * x[C];
        for (int k = 1; k < C; k += 2) acc += h[C - k] * (x[C - k] + x[C + k]);
        return acc;
    }
};

// pieni deterministinen satunnaisgeneraattori (xorshift)
struct Rng
{
    uint32_t s = 0x9E3779B9u;
    float uni() { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return (float) (s >> 8) * (1.0f / 16777216.0f); }
    float bi() { return uni() * 2.0f - 1.0f; }
};

// ---------------------------------------------------------------------------
// Easelin jousikaiku -henkinen: dispersio-allpassit (jousen "tsiu") viiveen silmukassa
class Spring
{
public:
    void prepare (double fs)
    {
        sr = fs;
        for (int c = 0; c < 2; ++c)
        {
            buf[c].assign ((size_t) (fs * 0.08) + 4, 0.0f);
            pos[c] = 0;
            len[c] = (int) (fs * (c == 0 ? 0.0337 : 0.0391));
            for (auto& z : ap[c]) z = 0;
            lp[c] = 0;
        }
        aLp = 1.0 - std::exp (-2.0 * kPi * 4200.0 / fs);
    }
    void process (float& l, float& r, float mix)
    {
        if (mix <= 0.0f) return;
        float in[2] = { l, r }, out[2];
        for (int c = 0; c < 2; ++c)
        {
            auto& b = buf[c];
            int rp = pos[c] - len[c]; if (rp < 0) rp += (int) b.size();
            double y = b[(size_t) rp];
            // dispersio: sarja ensimmäisen kertaluvun allpasseja (korkea kerroin = chirp)
            for (auto& z : ap[c]) { const double a = 0.62; const double o = -a * y + z; z = y + a * o; y = o; }
            lp[c] += aLp * (y - lp[c]);
            const double fb = lp[c] * 0.72;
            b[(size_t) pos[c]] = (float) (0.5 * (in[0] + in[1]) * 0.6 + std::tanh (fb));
            pos[c] = (pos[c] + 1) % (int) b.size();
            out[c] = (float) lp[c];
        }
        l += mix * out[0];
        r += mix * out[1];
    }

private:
    double sr = 48000, aLp = 0.5;
    std::vector<float> buf[2];
    int pos[2] {}, len[2] {};
    std::array<double, 10> ap[2] {};
    double lp[2] {};
};

// ---------------------------------------------------------------------------
class Engine
{
public:
    static constexpr int kVoices = 8;
    static constexpr int kOs = 4;

    void prepare (double sampleRate)
    {
        fs = sampleRate;
        fs4 = fs * kOs;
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
        for (int i = 0; i < n; ++i)
        {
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
        // vaktrooli ja LPG-suodin
        double light = 0, s1 = 0, s2 = 0;
        // epävarmuus
        float rFold = 0, rFm = 0, rLpg = 0, rPitch = 0;
        double drift = 0, driftTarget = 0;
        int driftCount = 0;
        Rng rng;
        Decim2 dnA, dnB;                         // 4x -> 2x -> 1x
        double panL = 0.7071, panR = 0.7071;
        // ohjausnopeudella (joka 8. näyte) lasketut
        int ctl = 0;
        double incP = 0, incM = 0, I = 0, gFold = 1, foldMix = 0, gg = 0.1, kUp = 0.1, kDn = 0.01;
    };
    static constexpr int kCtl = 8;

    Params p;
    double fs = 48000, fs4 = 192000;
    std::array<Voice, kVoices> voices {};
    std::vector<int> heldStack;
    uint64_t age = 0;
    Spring spring;
    double dcL = 0, dcR = 0, dcXL = 0, dcXR = 0;
    double envAtt = 0.01, envDec = 0.999, driftK = 1e-5;

    void start (Voice& v, int note, float vel, bool legato)
    {
        v.note = note;
        v.vel = vel;
        v.age = age;
        v.gate = true;
        v.pitchTarget = note;
        if (! v.active || p.glide <= 0.0005f || ! p.mono) v.pitch = note;
        if (! v.active) { v.light = 0; v.s1 = v.s2 = 0; v.phM = v.phP = 0; v.env = 0; v.dnA.reset(); v.dnB.reset(); }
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
        const double note = v.pitch + p.tune + u * (0.15 * v.rPitch + 0.12 * v.drift);
        const double fP = 440.0 * std::pow (2.0, (note - 69.0) / 12.0);
        const double ratio = p.ratioSnap ? snapRatio (p.modRatio) : p.modRatio;
        const double fM = fP * ratio;
        const double e = v.env;
        const double idx = clampd (p.fmIndex + p.fmEnv * e + 0.3 * u * (v.rFm + 0.5 * v.drift), 0.0, 1.5);
        v.I = 8.0 * idx * idx;
        v.incP = fP / fs4;
        v.incM = fM / fs4;
        const double foldAmt = clampd (p.fold + p.foldEnv * e + 0.35 * u * (v.rFold + 0.5 * v.drift), 0.0, 1.2);
        v.gFold = 1.0 + 11.0 * foldAmt;
        v.foldMix = std::min (1.0, foldAmt * 5.0);
        // vaktrooli: syttyy ~0.4 ms:ssa (lyhytkin isku sytyttää), palautuu sitä hitaammin, mitä pimeämpi se on
        v.kUp = 1.0 - std::exp (-1.0 / (0.0004 * fs));
        const double tau = std::max (0.01, (double) p.lpgDecay) * (0.35 + 1.65 * (1.0 - v.light));
        v.kDn = 1.0 - std::exp (-1.0 / (tau * fs));
        double fc = 30.0 * std::pow (2.0, v.light * 9.4);
        if (p.lpgMode == lpgVca) fc = 18000.0;
        v.gg = std::tan (kPi * std::min (fc, 0.45 * fs) / fs);
        const double pan = std::clamp ((double) v.pan * p.width, -1.0, 1.0);
        v.panL = std::sqrt (0.5 * (1 - pan));
        v.panR = std::sqrt (0.5 * (1 + pan));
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
        if (--v.ctl <= 0) { v.ctl = kCtl; control (v); }
        const double I = v.I, gFold = v.gFold, foldMix = v.foldMix, sym = p.foldSym;
        const double fMinc = v.incM;
        // 4x: oskillaattorit ja taittaja
        double s4[kOs];
        for (int k = 0; k < kOs; ++k)
        {
            // modulaattori
            v.phM += fMinc; v.phM -= std::floor (v.phM);
            const double ms = sinPh (v.phM);
            const double mt = 1.0 - 4.0 * std::abs (v.phM - 0.5) ;               // kolmio -1..1 (huippu keskellä)
            const double mw = 2.0 * v.phM - 1.0;                                   // saha (4x: siedettävä)
            const double sh = p.modShape;
            const double m = sh < 0.5 ? ms + (mt - ms) * (sh * 2.0) : mt + (mw - mt) * ((sh - 0.5) * 2.0);
            // pääoskillaattori: läpi nollan menevä lineaarinen FM
            v.phP += v.incP + I * fMinc * m; v.phP -= std::floor (v.phP);
            const double ps = sinPh (v.phP);
            const double pt = 1.0 - 4.0 * std::abs (v.phP - 0.5);
            double x = ps + (pt - ps) * p.priShape;
            x *= 1.0 - p.am + p.am * m;                                            // AM -> rengas
            // sinitaittaja
            const double f = sinPh (0.25 * (gFold * x + sym));
            s4[k] = x + (f - x) * foldMix;
        }
        const double a = v.dnA.down (s4[0], s4[1]);
        const double b = v.dnA.down (s4[2], s4[3]);
        const double osc = v.dnB.down (a, b);

        // lowpass gate
        const double velG = 1.0 - p.velocity + p.velocity * v.vel;
        // Taso pitää portin auki vain koskettimen ollessa pohjassa (muuten polyfoniset äänet jäisivät soimaan)
        const double c = clampd ((v.gate ? p.lpgLevel : 0.0f) + p.lpgEnv * e * velG + 0.25 * u * v.rLpg * (e > 0.001 ? 1.0 : 0.0), 0.0, 1.0);
        v.light += (c - v.light) * (c > v.light ? v.kUp : v.kDn);
        const double L = v.light;
        double gain = L * std::sqrt (L);                          // ~L^1.5
        if (p.lpgMode == lpgLp) gain = std::min (1.0, L * 10.0);  // ei loputonta droonia suljettuna
        const double gg = v.gg;
        const double kq = 2.0 - 1.7 * p.lpgRes;
        const double xi = osc * 0.9;                                   // pehmeä tulo (nopea tanh-approksimaatio)
        const double in = xi * (27.0 + xi * xi) / (27.0 + 9.0 * xi * xi);
        const double hp = (in - (kq + gg) * v.s1 - v.s2) / (1.0 + gg * (kq + gg));
        const double bp = gg * hp + v.s1; v.s1 = gg * hp + bp;
        const double lp = gg * bp + v.s2; v.s2 = gg * bp + lp;
        const double y = lp * gain;

        // ääni vapautuu, kun verho on loppunut ja vaktrooli pimennyt (pluck vapautuu vaikka kosketin olisi pohjassa)
        if (v.envStage == 0 && v.light < 2e-4 && (! v.gate || p.lpgLevel <= 0.0005f)) v.active = false;
        return y;
    }
};
} // namespace wc
