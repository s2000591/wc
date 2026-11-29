// Rannikon demot ilman JUCEa:  g++ -O2 -std=c++17 -Ilib/kirjasto/include tools/render.cpp -o render && ./render kansio
#include "../Source/Engine.h"
#include <chrono>
#include <cstdio>
#include <functional>
#include <string>
#include <vector>
using namespace wc;

static void wav (const std::string& path, const std::vector<float>& L, const std::vector<float>& R, int sr)
{
    FILE* f = std::fopen (path.c_str(), "wb"); if (! f) return;
    auto u32 = [f] (uint32_t v) { std::fwrite (&v, 4, 1, f); }; auto u16 = [f] (uint16_t v) { std::fwrite (&v, 2, 1, f); };
    const uint32_t n = (uint32_t) L.size();
    std::fwrite ("RIFF", 1, 4, f); u32 (36 + n * 4); std::fwrite ("WAVEfmt ", 1, 8, f);
    u32 (16); u16 (1); u16 (2); u32 (sr); u32 (sr * 4); u16 (4); u16 (16); std::fwrite ("data", 1, 4, f); u32 (n * 4);
    for (uint32_t i = 0; i < n; ++i)
        for (float v : { L[i], R[i] }) { int16_t s = (int16_t) std::lround (std::clamp (v, -1.f, 1.f) * 32767); std::fwrite (&s, 2, 1, f); }
    std::fclose (f);
}

struct Ev { double t; int note; float vel; bool on; };
constexpr int kPress = -100; // Ev.note: paine-tapahtuma (vel = paine)

static int fails = 0;
static void scene (const std::string& dir, const char* name, const Params& p, const std::vector<Ev>& ev, double secs, float maxPk = 1.0f)
{
    const int sr = 48000; Engine e; e.setParams (p); e.prepare (sr);
    const int N = (int) (secs * sr); std::vector<float> L (N), R (N);
    size_t k = 0; int pos = 0;
    auto t0 = std::chrono::steady_clock::now();
    while (pos < N)
    {
        int next = N;
        if (k < ev.size()) next = std::min (N, (int) (ev[k].t * sr));
        while (pos < next) { int n = std::min (64, next - pos); e.render (&L[pos], &R[pos], n); pos += n; }
        while (k < ev.size() && (int) (ev[k].t * sr) <= pos)
        {
            if (ev[k].note == kPress) e.pressure (-1, ev[k].vel);          // kanavapaine
            else if (ev[k].on) e.noteOn (ev[k].note, ev[k].vel); else e.noteOff (ev[k].note);
            ++k;
        }
    }
    const double cpu = std::chrono::duration<double> (std::chrono::steady_clock::now() - t0).count() / secs * 100;
    double rms = 0; float pk = 0; bool fin = true;
    for (int i = 0; i < N; ++i) { rms += L[i] * L[i]; pk = std::max (pk, std::abs (L[i])); fin &= std::isfinite (L[i]); }
    rms = std::sqrt (rms / N);
    const bool ok = fin && rms > 0.02 && pk < maxPk;
    if (! ok) ++fails;
    std::printf ("%s %-22s rms %.3f  huippu %.2f  cpu %.1f %%\n", ok ? "  ok  " : "  FAIL", name, rms, pk, cpu);
    if (! dir.empty()) wav (dir + "/" + name + ".wav", L, R, sr);
}

static std::vector<Ev> seq (const std::vector<int>& notes, double step, double gate, int reps = 1, float vel = 0.9f)
{
    std::vector<Ev> ev; double t = 0.05;
    for (int r = 0; r < reps; ++r)
        for (size_t i = 0; i < notes.size(); ++i)
        {
            if (notes[i] >= 0) { ev.push_back ({ t, notes[i], vel * (i % 4 == 0 ? 1.0f : 0.7f), true }); ev.push_back ({ t + step * gate, notes[i], 0, false }); }
            t += step;
        }
    return ev;
}

int main (int argc, char** argv)
{
    const std::string dir = argc > 1 ? argv[1] : "";
    const double s16 = 60.0 / 140.0 / 4.0;
    { // Bongo: klassinen isketty LPG
        Params p; p.lpgDecay = 0.25f; p.decay = 0.01f; p.fold = 0.15f; p.spring = 0.2f;
        scene (dir, "01_bongo", p, seq ({ 50, -1, 57, 50, -1, 62, 50, 57, 50, -1, 55, -1, 50, 62, 57, -1 }, s16, 0.5, 2), 4.0);
    }
    { // Kello: epäharmoninen FM
        Params p; p.ratioSnap = false; p.modRatio = 3.41f; p.fmIndex = 0.25f; p.fmEnv = 0.45f; p.decay = 0.8f; p.lpgDecay = 1.2f;
        p.lpgRes = 0.2f; p.spring = 0.35f;
        scene (dir, "02_kello", p, seq ({ 72, -1, 79, -1, 76, -1, 84, -1 }, s16 * 2, 0.3, 2), 5.0);
    }
    { // Goa-pluck: taitto verholla
        Params p; p.fold = 0.25f; p.foldEnv = 0.5f; p.foldSym = 0.2f; p.decay = 0.12f; p.lpgDecay = 0.18f; p.lpgRes = 0.4f; p.modRatio = 1.0f; p.fmIndex = 0.15f;
        scene (dir, "03_goa_pluck", p, seq ({ 45, 57, 52, 57, 45, 57, 55, 57, 45, 57, 52, 60, 45, 57, 55, 52 }, s16, 0.4, 3), 5.5);
    }
    { // Easel-lead: pito, taitto ja liuku
        Params p; p.mono = true; p.glide = 0.08f; p.hold = true; p.attack = 0.01f; p.decay = 0.4f; p.fold = 0.45f; p.foldSym = 0.3f;
        p.modRatio = 2.0f; p.fmIndex = 0.2f; p.lpgDecay = 0.3f; p.uncertainty = 0.3f; p.spring = 0.25f;
        scene (dir, "04_easel_lead", p, seq ({ 64, 67, 69, 71, 69, 67, 64, 62 }, s16 * 3, 0.9, 2), 6.0);
    }
    { // Drone: hidas, epävarma, rengas
        Params p; p.hold = true; p.attack = 1.5f; p.decay = 3.0f; p.lpgDecay = 2.0f; p.lpgEnv = 0.7f; p.am = 0.5f; p.modRatio = 1.5f;
        p.fold = 0.3f; p.uncertainty = 0.8f; p.spring = 0.5f; p.width = 0.8f;
        scene (dir, "05_drone", p, { { 0.05, 38, 0.8f, true }, { 0.05, 45, 0.7f, true }, { 0.05, 50, 0.7f, true },
                                     { 6.0, 38, 0, false }, { 6.0, 45, 0, false }, { 6.0, 50, 0, false } }, 9.0);
    }
    { // Taittobasso
        Params p; p.mono = true; p.fold = 0.55f; p.foldEnv = 0.3f; p.foldSym = -0.4f; p.decay = 0.2f; p.lpgDecay = 0.15f; p.lpgMode = lpgLp;
        p.priShape = 1.0f; p.lpgRes = 0.3f;
        scene (dir, "06_taittobasso", p, seq ({ 33, 33, 45, 33, 36, 33, 43, 33 }, s16, 0.6, 4), 4.5);
    }
    { // Sadepisarat: korkeat, satunnaiset
        Params p; p.decay = 0.015f; p.lpgDecay = 0.15f; p.uncertainty = 1.0f; p.fmIndex = 0.3f; p.modRatio = 2.5f; p.spring = 0.6f; p.width = 1.0f;
        scene (dir, "07_sadepisarat", p, seq ({ 84, 91, 88, -1, 96, 86, -1, 93, 89, 84, -1, 98 }, s16, 0.3, 3), 5.0);
    }
    // --- Easel-lisät
    { // pulssi iskee: yksi pohjassa oleva nuotti, 8 Hz, lyhyt isku -> noin 8 iskua sekunnissa
        Params p; p.pulseMode = 1; p.pulseRate = 8.0f; p.decay = 0.01f; p.lpgDecay = 0.05f;
        Engine e; e.setParams (p); e.prepare (48000);
        std::vector<float> L (48000), R (48000);
        e.noteOn (57, 1.0f);
        for (int i = 0; i < 48000; i += 64) e.render (&L[(size_t) i], &R[(size_t) i], 64);
        int hits = 0; float env = 0; bool up = false;
        for (float v : L) { env = std::max (std::abs (v), env * 0.999f); if (! up && env > 0.05f) { ++hits; up = true; } if (up && env < 0.01f) up = false; }
        const bool ok = hits >= 7 && hits <= 9; if (! ok) ++fails;
        std::printf ("%s pulssi iskee pohjassa olevaa nuottia: %d iskua / s (8 Hz)\n", ok ? "  ok  " : "  FAIL", hits);
    }
    { // sekvensseri: 2 askelta (0, +1) x 12 st -> sävel vaihtelee 220 / 440 Hz
        Params p; p.pulseMode = 2; p.pulseRate = 2.0f; p.seqLen = 2; p.seq = { 0, 1, 0, 0, 0 }; p.seqPitch = 12; p.hold = true;
        p.lpgLevel = 1.0f; p.lpgMode = lpgVca;
        Engine e; e.setParams (p); e.prepare (48000);
        std::vector<float> L (96000), R (96000);
        e.noteOn (57, 1.0f);
        for (int i = 0; i < 96000; i += 64) e.render (&L[(size_t) i], &R[(size_t) i], 64);
        auto freq = [&] (int a, int b) { int z = 0; for (int i = a + 1; i < b; ++i) z += (L[(size_t) i - 1] < 0 && L[(size_t) i] >= 0); return z * 48000.0 / (b - a); };
        const double f1 = freq (4800, 19200), f2 = freq (28800, 43200);   // askel 1 (0–0.5 s), askel 2 (0.5–1 s)
        const bool ok = std::abs (f1 - 220) < 6 && std::abs (f2 - 440) < 10; if (! ok) ++fails;
        std::printf ("%s sekvensseri: askel 1 %.0f Hz, askel 2 %.0f Hz\n", ok ? "  ok  " : "  FAIL", f1, f2);
    }
    { // Easel-sekvenssi: pito pois, pulssi iskee ja askeltaa, sävelsekvenssi
        Params p; p.pulseMode = 3; p.pulseDiv = 4; p.seq = { 0.0f, 0.5f, -0.25f, 1.0f, 0.25f }; p.seqPitch = 12; p.decay = 0.08f;
        p.lpgDecay = 0.2f; p.fold = 0.3f; p.foldEnv = 0.3f; p.fmIndex = 0.12f; p.spring = 0.25f;
        scene (dir, "08_easel_sekvenssi", p, { { 0.05, 45, 0.9f, true }, { 4.0, 45, 0, false }, { 4.0, 52, 0.9f, true }, { 7.0, 52, 0, false } }, 7.5);
    }
    { // pulssikello: sointu pohjassa, vapaa pulssi iskee kelloja
        Params p; p.pulseMode = 1; p.pulseRate = 5.0f; p.ratioSnap = false; p.modRatio = 3.41f; p.fmIndex = 0.2f; p.fmEnv = 0.4f;
        p.decay = 0.3f; p.lpgDecay = 0.6f; p.uncertainty = 0.5f; p.spring = 0.4f; p.width = 0.8f;
        scene (dir, "09_pulssikello", p, { { 0.05, 72, 0.8f, true }, { 0.05, 79, 0.7f, true }, { 0.05, 84, 0.7f, true },
                                           { 5.0, 72, 0, false }, { 5.0, 79, 0, false }, { 5.0, 84, 0, false } }, 6.0);
    }
    { // Matala: vibrato-huilu
        Params p; p.modLow = true; p.modRatio = 5.5f; p.fmIndex = 0.3f; p.hold = true; p.attack = 0.08f; p.decay = 0.3f; p.lpgEnv = 0.8f;
        p.lpgDecay = 0.2f; p.foldSym = 0.5f; p.fold = 0.2f; p.mono = true; p.glide = 0.05f; p.spring = 0.3f;
        scene (dir, "10_vibrato_huilu", p, seq ({ 72, 74, 76, 79, 76, 74 }, s16 * 4, 0.95, 1), 4.5);
    }
    { // sointisekvenssi: sävel pysyy, taitto ja FM askeltavat 1/16
        Params p; p.pulseMode = 3; p.pulseDiv = 5; p.seq = { 1.0f, -0.6f, 0.3f, -1.0f, 0.6f }; p.seqTimbre = 0.9f; p.fold = 0.3f;
        p.decay = 0.06f; p.lpgDecay = 0.12f; p.lpgRes = 0.3f; p.modRatio = 2.0f; p.fmIndex = 0.1f;
        scene (dir, "11_sointisekvenssi", p, { { 0.05, 40, 1.0f, true }, { 5.0, 40, 0, false } }, 5.5);
    }
    { // paine: kosketinpaine avaa porttia ja taittaa
        Params p; p.hold = true; p.pressLpg = 0.9f; p.pressFold = 0.7f; p.lpgEnv = 0.25f; p.attack = 0.05f; p.decay = 0.5f;
        p.lpgDecay = 0.3f; p.foldSym = 0.2f; p.spring = 0.3f;
        std::vector<Ev> ev { { 0.05, 52, 0.8f, true } };
        for (int i = 0; i <= 40; ++i) { const double t = 0.1 + i * 0.1; ev.push_back ({ t, kPress, (float) (0.5 - 0.5 * std::cos (i * 0.31)), true }); }
        ev.push_back ({ 4.3, 52, 0, false });
        scene (dir, "12_paine", p, ev, 5.0);
    }
    { // stressi: maksimit
        Params p; p.fmIndex = 1; p.fmEnv = 1; p.fold = 1; p.foldEnv = 1; p.am = 1; p.lpgRes = 1; p.uncertainty = 1; p.spring = 1; p.modShape = 1;
        p.ratioSnap = false; p.modRatio = 16; p.hold = true; p.lpgLevel = 1;
        std::vector<Ev> ev; for (int i = 0; i < 8; ++i) ev.push_back ({ 0.05 + i * 0.1, 24 + i * 12, 1.0f, true });
        scene (dir, "99_stressi", p, ev, 3.0, 4.0f); // turvaketju rajaa pluginissa
    }
    std::printf (fails ? "%d VIRHETTÄ\n" : "KAIKKI OK\n", fails);
    return fails ? 1 : 0;
}
