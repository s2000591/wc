#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "Engine.h"
#include "Params.h"
#include "SafetyChain.h"
#include <atomic>

class RannikkoProcessor : public juce::AudioProcessor
{
public:
    RannikkoProcessor();

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using AudioProcessor::processBlock;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "Rannikko"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 2.0; }

    int getNumPrograms() override;
    int getCurrentProgram() override { return currentProgram; }
    void setCurrentProgram (int index) override;
    const juce::String getProgramName (int index) override;
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState apvts;
    juce::MidiKeyboardState keyboardState;           // editorin kosketuslevy
    std::atomic<float> uiPressure { -1.0f };          // kosketuslevyn paine 0..1 (-1 = ei muutosta)
    std::atomic<int> seqStepUi { 0 };                 // editorille: sekvensserin askel
    std::atomic<uint32_t> pulseCountUi { 0 };         //            ja pulssien määrä

private:
    wc::Params readParams() const;
    float p (const char* pid) const { return apvts.getRawParameterValue (pid)->load(); }

    wc::Engine engine;
    kh::SafetyChain safety;
    bool prepared = false;
    int currentProgram = 0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (RannikkoProcessor)
};
