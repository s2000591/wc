#include "PluginProcessor.h"
#include "PluginEditor.h"

RannikkoProcessor::RannikkoProcessor()
    : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "PARAMS", wc::createLayout())
{
}

bool RannikkoProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    return layouts.getMainOutputChannelSet() == juce::AudioChannelSet::stereo();
}

void RannikkoProcessor::prepareToPlay (double sampleRate, int)
{
    engine.setParams (readParams());
    engine.prepare (sampleRate);
    safety.prepare (sampleRate);
    prepared = true;
}

wc::Params RannikkoProcessor::readParams() const
{
    using namespace wc;
    Params e;
    e.modRatio = p (id::modRatio);
    e.ratioSnap = p (id::ratioSnap) > 0.5f;
    e.modShape = p (id::modShape);
    e.fmIndex = p (id::fmIndex);
    e.fmEnv = p (id::fmEnv);
    e.am = p (id::am);
    e.tune = p (id::tune);
    e.priShape = p (id::priShape);
    e.fold = p (id::fold);
    e.foldSym = p (id::foldSym);
    e.foldEnv = p (id::foldEnv);
    e.lpgMode = juce::jlimit (0, 2, (int) std::lround (p (id::lpgMode)));
    e.lpgLevel = p (id::lpgLevel);
    e.lpgEnv = p (id::lpgEnv);
    e.lpgDecay = p (id::lpgDecay);
    e.lpgRes = p (id::lpgRes);
    e.attack = p (id::attack);
    e.decay = p (id::decay);
    e.hold = p (id::hold) > 0.5f;
    e.uncertainty = p (id::uncertainty);
    e.velocity = p (id::velocity);
    e.spring = p (id::spring);
    e.width = p (id::width);
    e.glide = p (id::glide);
    e.mono = p (id::mono) > 0.5f;
    e.volumeDb = p (id::volume);
    e.modLow = p (id::modLow) > 0.5f;
    e.pulseMode = juce::jlimit (0, 3, (int) std::lround (p (id::pulseMode)));
    e.pulseDiv = juce::jlimit (0, 8, (int) std::lround (p (id::pulseDiv)));
    e.pulseRate = p (id::pulseRate);
    for (int i = 0; i < 5; ++i) e.seq[(size_t) i] = p (id::seqIds[i]);
    e.seqLen = juce::jlimit (2, 5, (int) std::lround (p (id::seqLen)));
    e.seqPitch = p (id::seqPitch);
    e.seqQuant = p (id::seqQuant) > 0.5f;
    e.seqTimbre = p (id::seqTimbre);
    e.pressLpg = p (id::pressLpg);
    e.pressFold = p (id::pressFold);
    return e;
}

void RannikkoProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    buffer.clear();
    if (! prepared || buffer.getNumChannels() < 2)
        return;

    engine.setParams (readParams());
    {
        double bpm = 120, ppqPos = 0; bool isPlaying = false;
        if (auto* ph = getPlayHead())
            if (auto pos = ph->getPosition())
            {
                if (auto b = pos->getBpm()) bpm = *b;
                if (auto q = pos->getPpqPosition()) ppqPos = *q;
                isPlaying = pos->getIsPlaying();
            }
        engine.setTransport (bpm, ppqPos, isPlaying);
    }
    // editorin kosketuslevy: nuotit ja paine
    keyboardState.processNextMidiBuffer (midi, 0, buffer.getNumSamples(), true);
    {
        const float pr = uiPressure.exchange (-1.0f);
        if (pr >= 0.0f) midi.addEvent (juce::MidiMessage::channelPressureChange (1, juce::jlimit (0, 127, (int) std::lround (pr * 127.0f))), 0);
    }

    float* L = buffer.getWritePointer (0);
    float* R = buffer.getWritePointer (1);
    const int total = buffer.getNumSamples();
    int cursor = 0;
    for (const auto meta : midi)
    {
        const int at = juce::jlimit (0, total, meta.samplePosition);
        if (at > cursor)
        {
            engine.render (L + cursor, R + cursor, at - cursor);
            cursor = at;
        }
        const auto m = meta.getMessage();
        if (m.isNoteOn())
            engine.noteOn (m.getNoteNumber(), m.getFloatVelocity());
        else if (m.isNoteOff())
            engine.noteOff (m.getNoteNumber());
        else if (m.isAllNotesOff() || m.isAllSoundOff())
            engine.allNotesOff (m.isAllSoundOff());
        else if (m.isChannelPressure())
            engine.pressure (-1, (float) m.getChannelPressureValue() / 127.0f);
        else if (m.isAftertouch())
            engine.pressure (m.getNoteNumber(), (float) m.getAfterTouchValue() / 127.0f);
    }
    if (cursor < total)
        engine.render (L + cursor, R + cursor, total - cursor);

    seqStepUi.store (engine.seqStep());
    pulseCountUi.store (engine.pulseCount());
    safety.process (L, R, total);
    for (int ch = 2; ch < buffer.getNumChannels(); ++ch)
        buffer.clear (ch, 0, total);
}

int RannikkoProcessor::getNumPrograms() { return (int) wc::factoryPresets().size(); }

const juce::String RannikkoProcessor::getProgramName (int index)
{
    const auto& p = wc::factoryPresets();
    return juce::isPositiveAndBelow (index, (int) p.size()) ? wc::u8 (p[(size_t) index].name) : juce::String();
}

void RannikkoProcessor::setCurrentProgram (int index)
{
    const auto& presets = wc::factoryPresets();
    if (! juce::isPositiveAndBelow (index, (int) presets.size()))
        return;
    currentProgram = index;
    for (auto* prm : getParameters())
        if (auto* rp = dynamic_cast<juce::RangedAudioParameter*> (prm))
            rp->setValueNotifyingHost (rp->getDefaultValue());
    for (const auto& [pid, value] : presets[(size_t) index].values)
        if (auto* rp = apvts.getParameter (pid))
            rp->setValueNotifyingHost (rp->convertTo0to1 (value));
}

juce::AudioProcessorEditor* RannikkoProcessor::createEditor() { return new RannikkoEditor (*this); }

void RannikkoProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    if (auto xml = apvts.copyState().createXml())
        copyXmlToBinary (*xml, destData);
}

void RannikkoProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
        if (xml->hasTagName (apvts.state.getType()))
            apvts.replaceState (juce::ValueTree::fromXml (*xml));
}

#ifndef WC_NO_PLUGIN_ENTRY
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new RannikkoProcessor(); }
#endif
