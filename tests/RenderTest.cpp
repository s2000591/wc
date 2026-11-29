// Offline-testi: presetit, polyfonia, mono/liuku, tilan tallennus ja käyttöliittymän kuva.
#include <juce_audio_utils/juce_audio_utils.h>
#include "PluginProcessor.h"
#include "PluginEditor.h"
using namespace juce;

namespace
{
constexpr double SR = 48000.0;
struct Ev { double t; int note; uint8 vel; bool on; };

AudioBuffer<float> render (RannikkoProcessor& proc, const std::vector<Ev>& ev, double secs)
{
    const int block = 256, total = (int) (secs * SR);
    proc.setPlayConfigDetails (0, 2, SR, block);
    proc.prepareToPlay (SR, block);
    AudioBuffer<float> out (2, total), buf (2, block);
    for (int pos = 0; pos < total; pos += block)
    {
        const int len = jmin (block, total - pos);
        buf.setSize (2, len, false, false, true);
        MidiBuffer midi;
        for (auto& e : ev)
        {
            const int s = (int) std::lround (e.t * SR);
            if (s >= pos && s < pos + len)
                midi.addEvent (e.on ? MidiMessage::noteOn (1, e.note, e.vel) : MidiMessage::noteOff (1, e.note), s - pos);
        }
        proc.processBlock (buf, midi);
        for (int ch = 0; ch < 2; ++ch) out.copyFrom (ch, pos, buf, ch, 0, len);
    }
    return out;
}

std::vector<Ev> pattern()
{
    std::vector<Ev> ev;
    const int notes[] = { 45, 57, 52, 60, 45, 64, 55, 57 };
    const double step = 60.0 / 140.0 / 2.0;
    for (int i = 0; i < 8; ++i)
    {
        ev.push_back ({ 0.05 + i * step, notes[i], (uint8) (i % 2 ? 80 : 120), true });
        ev.push_back ({ 0.05 + i * step + step * 0.8, notes[i], 0, false });
    }
    ev.push_back ({ 2.0, 48, 110, true }); ev.push_back ({ 2.0, 55, 100, true }); ev.push_back ({ 2.0, 64, 100, true });
    ev.push_back ({ 2.8, 48, 0, false }); ev.push_back ({ 2.8, 55, 0, false }); ev.push_back ({ 2.8, 64, 0, false });
    return ev;
}

void writeWav (const File& f, const AudioBuffer<float>& a)
{
    f.deleteFile();
    WavAudioFormat wav;
    if (auto os = f.createOutputStream())
        if (auto w = std::unique_ptr<AudioFormatWriter> (wav.createWriterFor (os.get(), SR, 2, 24, {}, 0)))
        {
            os.release();
            w->writeFromAudioSampleBuffer (a, 0, a.getNumSamples());
        }
}
} // namespace

int main (int argc, char** argv)
{
    ScopedJuceInitialiser_GUI init;
    const File dir = argc > 1 ? File::getCurrentWorkingDirectory().getChildFile (argv[1]) : File::getCurrentWorkingDirectory();
    dir.createDirectory();
    int failures = 0;
    auto check = [&] (bool ok, const String& what) { std::printf ("%s %s\n", ok ? "  ok  " : "  FAIL", what.toRawUTF8()); if (! ok) ++failures; };

    {
        RannikkoProcessor proc;
        for (int i = 0; i < proc.getNumPrograms(); ++i)
        {
            proc.setCurrentProgram (i);
            auto a = render (proc, pattern(), 4.0);
            float peak = 0; bool finite = true; double s = 0;
            for (int n = 0; n < a.getNumSamples(); ++n)
            {
                const float v = a.getSample (0, n);
                finite &= std::isfinite (v); peak = jmax (peak, std::abs (v)); s += v * v;
            }
            const double rms = std::sqrt (s / a.getNumSamples());
            check (finite && rms > 0.01 && peak <= 1.0f, "preset " + proc.getProgramName (i) + String::formatted (": peak %.2f rms %.3f", peak, rms));
            writeWav (dir.getChildFile ("preset_" + String (i) + ".wav"), a);
        }
    }
    { // ääni vapautuu: hiljaisuus pitkän tauon jälkeen
        RannikkoProcessor proc;
        auto a = render (proc, { { 0.05, 60, 100, true }, { 0.1, 60, 0, false } }, 6.0);
        float tail = 0;
        for (int n = (int) (5.0 * SR); n < a.getNumSamples(); ++n) tail = jmax (tail, std::abs (a.getSample (0, n)));
        check (tail < 1e-3f, String::formatted ("ääni hiljenee: häntä %.5f", tail));
    }
    { // tila
        RannikkoProcessor a, b;
        if (auto* rp = a.apvts.getParameter (wc::id::fold)) rp->setValueNotifyingHost (0.7f);
        MemoryBlock mb; a.getStateInformation (mb); b.setStateInformation (mb.getData(), (int) mb.getSize());
        const float f = b.apvts.getRawParameterValue (wc::id::fold)->load();
        check (std::abs (f - 0.7f) < 0.01f, String::formatted ("tila: taitto %.2f", f));
    }
    {
        RannikkoProcessor proc;
        std::unique_ptr<AudioProcessorEditor> ed (proc.createEditor());
        auto img = ed->createComponentSnapshot (ed->getLocalBounds(), true, 1.0f);
        File f = dir.getChildFile ("editor.png"); f.deleteFile();
        if (auto os = f.createOutputStream()) PNGImageFormat().writeImageToStream (img, *os);
        // pulssi + sekvensseri päällä, askel 3 ja pulssi-LED
        if (auto* pm = proc.apvts.getParameter (wc::id::pulseMode)) pm->setValueNotifyingHost (1.0f);
        proc.seqStepUi.store (2); proc.pulseCountUi.store (5);
        if (auto* re = dynamic_cast<RannikkoEditor*> (ed.get())) re->pollNow();
        auto img2 = ed->createComponentSnapshot (ed->getLocalBounds(), true, 1.0f);
        File f2 = dir.getChildFile ("editor_ledit.png"); f2.deleteFile();
        if (auto os = f2.createOutputStream()) PNGImageFormat().writeImageToStream (img2, *os);
    }
    std::printf (failures == 0 ? "KAIKKI OK\n" : "%d VIRHETTÄ\n", failures);
    return failures == 0 ? 0 : 1;
}
