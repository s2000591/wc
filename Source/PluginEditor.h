#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_audio_utils/juce_audio_utils.h>
#include <map>
#include "PluginProcessor.h"
#include "ui/Tooltip.h"

// Buchla Music Easel -henkinen ulkoasu: kerman värinen alumiinipaneeli, mustat painatukset,
// osiot värikoodattu, pystyliukusäätimet värillisillä hatuilla, värilliset Buchla-nupit,
// koristeelliset banaaniliittimet ja soitettava kosketuslevy (218-henkinen).
class RannikkoLook : public juce::LookAndFeel_V4
{
public:
    RannikkoLook();
    void drawRotarySlider (juce::Graphics&, int x, int y, int w, int h, float pos, float start, float end,
                           juce::Slider&) override;
    void drawLinearSlider (juce::Graphics&, int x, int y, int w, int h, float pos, float minPos, float maxPos,
                           juce::Slider::SliderStyle, juce::Slider&) override;
    void drawToggleButton (juce::Graphics&, juce::ToggleButton&, bool, bool) override;
    void drawComboBox (juce::Graphics&, int w, int h, bool down, int bx, int by, int bw, int bh, juce::ComboBox&) override;
    juce::Font getComboBoxFont (juce::ComboBox&) override;
    juce::Label* createSliderTextBox (juce::Slider&) override;
    juce::Rectangle<int> getTooltipBounds (const juce::String& t, juce::Point<int> p, juce::Rectangle<int> a) override
        { return kh::ui::tooltipBounds (t, p, a); }
    void drawTooltip (juce::Graphics& g, const juce::String& t, int w, int h) override { kh::ui::drawTooltip (*this, g, t, w, h); }
};

// Kosketuslevy: 25 levyä (2 oktaavia). Painallus soittaa, vaakaveto liukuu levyltä toiselle,
// pystysuunta on paine (levyn yläreuna = kevyt, alareuna = täysi paine).
class TouchPlate : public juce::Component
{
public:
    TouchPlate (juce::MidiKeyboardState& s, std::atomic<float>& pressure) : state (s), press (pressure) {}
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    int baseNote = 48;

private:
    juce::MidiKeyboardState& state;
    std::atomic<float>& press;
    int current = -1;
    float curPress = 0;
    juce::Rectangle<float> plateRect (int i) const;   // i = 0..24
    int noteAt (juce::Point<float>, float& pressure) const;
};

class RannikkoEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit RannikkoEditor (RannikkoProcessor&);
    ~RannikkoEditor() override;
    void paint (juce::Graphics&) override;
    void paintOverChildren (juce::Graphics&) override;
    void resized() override;
    void pollNow() { timerCallback(); }

private:
    struct Ctl
    {
        juce::Slider slider;
        juce::Label label;
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> att;
    };
    struct Toggle
    {
        juce::ToggleButton button;
        std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> att;
    };
    struct Section { juce::String title; juce::Colour col; juce::Rectangle<int> r; };

    void timerCallback() override;
    Ctl& fader (const char* pid, const juce::String& name, const juce::String& tip, juce::Colour c);
    Ctl& knob (const char* pid, const juce::String& name, const juce::String& tip, juce::Colour c);
    Toggle& toggle (const char* pid, const juce::String& name, const juce::String& tip, juce::Colour c);
    void combo (juce::ComboBox&, std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment>&,
                const char* pid, const juce::StringArray& items, const juce::String& tip);
    void placeFaders (juce::Rectangle<int> area, std::initializer_list<const char*> ids);
    void placeCtl (const char* pid, juce::Rectangle<int> cell);
    void drawSection (juce::Graphics&, const Section&);

    RannikkoProcessor& proc;
    RannikkoLook look;
    std::vector<std::unique_ptr<Ctl>> ctls;
    std::vector<std::unique_ptr<Toggle>> toggles;
    std::map<juce::String, Ctl*> ctlById;
    std::map<juce::String, juce::ToggleButton*> togById;
    std::vector<Section> sections;

    juce::ComboBox presetBox, lpgBox, pulseModeBox, pulseDivBox;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> lpgAtt, pulseModeAtt, pulseDivAtt;
    juce::Label lpgLabel, pulseModeLabel, pulseDivLabel;
    TouchPlate plate;
    juce::TextButton octDown { "-" }, octUp { "+" };

    // LEDit: sekvensserin askel ja pulssi
    std::array<juce::Rectangle<int>, 5> stepLeds;
    juce::Rectangle<int> pulseLed;
    int shownStep = -1, pulseFlash = 0;
    uint32_t lastPulses = 0;

    juce::TooltipWindow tooltips { this, 500 };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (RannikkoEditor)
};
