#include "PluginEditor.h"

using namespace juce;

namespace
{
// Music Easel: kerman värinen alumiini, mustat painatukset, osioiden värit
const Colour panelC (0xffe9e4d4), panelDark (0xffd9d2be), ink (0xff1c1b19), dim (0xff5d5a52);
const Colour cBlue (0xff2f6db5), cRed (0xffc9442f), cYel (0xffe3ae24), cGreen (0xff3f8f5a), cOrange (0xffe07a2c),
             cViolet (0xff7a55a8), cTeal (0xff2a8f99), copper (0xffc58a4e);

void drawJack (Graphics& g, Point<float> c, Colour col)
{
    // banaaniliitin: värillinen kaulus ja musta reikä
    g.setColour (Colours::black.withAlpha (0.18f));
    g.fillEllipse (c.x - 7.5f, c.y - 6.5f, 15.0f, 15.0f);
    g.setColour (col);
    g.fillEllipse (c.x - 7.0f, c.y - 7.0f, 14.0f, 14.0f);
    g.setColour (col.darker (0.5f));
    g.drawEllipse (c.x - 7.0f, c.y - 7.0f, 14.0f, 14.0f, 1.0f);
    g.setColour (Colour (0xff111111));
    g.fillEllipse (c.x - 3.0f, c.y - 3.0f, 6.0f, 6.0f);
}

void drawLed (Graphics& g, Rectangle<float> r, Colour col, bool on)
{
    if (on) { g.setColour (col.withAlpha (0.3f)); g.fillEllipse (r.expanded (4.0f)); }
    g.setColour (on ? col : col.darker (2.2f).withSaturation (0.4f));
    g.fillEllipse (r);
    g.setColour (Colours::black.withAlpha (0.7f));
    g.drawEllipse (r, 1.0f);
    if (on) { g.setColour (Colours::white.withAlpha (0.6f)); g.fillEllipse (r.reduced (r.getWidth() * 0.3f).translated (-1.5f, -1.5f)); }
}
} // namespace

// ---------------------------------------------------------------------------
RannikkoLook::RannikkoLook()
{
    setColour (Slider::textBoxTextColourId, ink);
    setColour (Slider::textBoxOutlineColourId, Colours::transparentBlack);
    setColour (Slider::textBoxBackgroundColourId, Colours::transparentBlack);
    setColour (Slider::textBoxHighlightColourId, cOrange.withAlpha (0.3f));
    setColour (Label::textColourId, ink);
    setColour (ComboBox::backgroundColourId, panelC);
    setColour (ComboBox::outlineColourId, ink);
    setColour (ComboBox::textColourId, ink);
    setColour (ComboBox::arrowColourId, ink);
    setColour (PopupMenu::backgroundColourId, panelC);
    setColour (PopupMenu::textColourId, ink);
    setColour (PopupMenu::highlightedBackgroundColourId, cOrange.withAlpha (0.35f));
    setColour (PopupMenu::highlightedTextColourId, ink);
    setColour (TextButton::buttonColourId, panelDark);
    setColour (TextButton::textColourOffId, ink);
    setColour (TooltipWindow::backgroundColourId, Colour (0xfff6f2e6));
    setColour (TooltipWindow::textColourId, ink);
    setColour (TooltipWindow::outlineColourId, ink);
}

Label* RannikkoLook::createSliderTextBox (Slider& s)
{
    auto* l = LookAndFeel_V4::createSliderTextBox (s);
    l->setFont (FontOptions (12.0f, Font::bold));
    l->setColour (Label::backgroundColourId, Colours::transparentBlack);
    l->setColour (Label::outlineColourId, Colours::transparentBlack);
    l->setColour (Label::textColourId, ink);
    return l;
}

// Buchla-nuppi: värillinen muovinuppi, mustat asteikkoviivat paneelissa
void RannikkoLook::drawRotarySlider (Graphics& g, int x, int y, int w, int h, float pos, float start, float end, Slider& s)
{
    const auto b = Rectangle<int> (x, y, w, h).toFloat();
    const float r = jmin (b.getWidth(), b.getHeight()) * 0.5f - 2.0f;
    const auto c = b.getCentre();
    const Colour col = s.findColour (Slider::rotarySliderFillColourId);
    // asteikko
    g.setColour (ink);
    for (int i = 0; i <= 10; ++i)
    {
        const float a = start + (end - start) * (float) i / 10.0f;
        const float r0 = r - 3.0f, r1 = r + (i % 5 == 0 ? 2.0f : 0.5f);
        g.drawLine ({ c.getPointOnCircumference (r0, a), c.getPointOnCircumference (r1, a) }, i % 5 == 0 ? 1.4f : 0.9f);
    }
    const float kr = r - 7.0f;
    // varjo, helma ja kansi
    g.setColour (Colours::black.withAlpha (0.25f));
    g.fillEllipse (c.x - kr + 1.5f, c.y - kr + 2.5f, kr * 2, kr * 2);
    g.setColour (col.darker (0.35f));
    g.fillEllipse (c.x - kr, c.y - kr, kr * 2, kr * 2);
    const float cr = kr * 0.72f;
    g.setGradientFill (ColourGradient (col.brighter (0.35f), c.x - cr, c.y - cr, col.darker (0.1f), c.x + cr, c.y + cr, false));
    g.fillEllipse (c.x - cr, c.y - cr, cr * 2, cr * 2);
    // osoitin
    const float ang = start + pos * (end - start);
    g.setColour (Colours::white);
    g.drawLine ({ c.getPointOnCircumference (cr * 0.15f, ang), c.getPointOnCircumference (kr - 1.0f, ang) }, 2.4f);
}

// Easelin pystyliukusäädin: musta ura, asteikko molemmin puolin, värillinen hattu
void RannikkoLook::drawLinearSlider (Graphics& g, int x, int y, int w, int h, float pos, float, float,
                                     Slider::SliderStyle style, Slider& s)
{
    if (style != Slider::LinearVertical) { LookAndFeel_V4::drawLinearSlider (g, x, y, w, h, pos, 0, 0, style, s); return; }
    const Colour col = s.findColour (Slider::thumbColourId);
    const float cx = (float) x + (float) w * 0.5f;
    const float top = (float) y + 6.0f, bot = (float) (y + h) - 6.0f;
    g.setColour (ink);
    for (int i = 0; i <= 10; ++i)
    {
        const float yy = bot - (bot - top) * (float) i / 10.0f;
        const float len = i % 5 == 0 ? 9.0f : 5.0f;
        g.drawLine (cx - 9.0f - len, yy, cx - 9.0f, yy, i % 5 == 0 ? 1.3f : 0.8f);
        g.drawLine (cx + 9.0f, yy, cx + 9.0f + len, yy, i % 5 == 0 ? 1.3f : 0.8f);
    }
    // nollakohta kaksisuuntaisille
    if (s.getMinimum() < 0 && s.getMaximum() > 0)
    {
        const float z = (float) s.valueToProportionOfLength (0.0);
        const float yy = bot - (bot - top) * z;
        g.setColour (cRed);
        g.drawLine (cx - 22.0f, yy, cx - 10.0f, yy, 1.6f);
    }
    g.setColour (Colour (0xff141414));
    g.fillRoundedRectangle (cx - 2.5f, top - 3.0f, 5.0f, bot - top + 6.0f, 2.5f);
    // hattu
    const float ty = pos;
    auto cap = Rectangle<float> (cx - 9.0f, ty - 11.0f, 18.0f, 22.0f);
    g.setColour (Colours::black.withAlpha (0.3f));
    g.fillRoundedRectangle (cap.translated (1.0f, 2.0f), 3.0f);
    g.setGradientFill (ColourGradient (col.brighter (0.3f), cap.getX(), cap.getY(), col.darker (0.25f), cap.getRight(), cap.getBottom(), false));
    g.fillRoundedRectangle (cap, 3.0f);
    g.setColour (col.darker (0.6f));
    g.drawRoundedRectangle (cap, 3.0f, 1.0f);
    g.setColour (Colours::white.withAlpha (0.9f));
    g.drawLine (cap.getX() + 2.0f, ty, cap.getRight() - 2.0f, ty, 1.6f);
}

// Buchla-vipukytkin: musta runko, vipu ylös (päällä) tai alas, värillinen merkkivalo
void RannikkoLook::drawToggleButton (Graphics& g, ToggleButton& b, bool over, bool)
{
    auto r = b.getLocalBounds().toFloat();
    const bool on = b.getToggleState();
    const Colour col = b.findColour (ToggleButton::tickColourId);
    auto sw = r.removeFromLeft (22.0f).withSizeKeepingCentre (14.0f, 26.0f);
    g.setColour (Colour (0xff2a2a2a));
    g.fillRoundedRectangle (sw, 3.0f);
    g.setColour (Colour (0xff8a8a8a));
    const float ly = on ? sw.getY() + 2.0f : sw.getBottom() - 12.0f;
    g.fillRoundedRectangle (sw.getX() + 2.5f, ly, sw.getWidth() - 5.0f, 10.0f, 2.0f);
    g.setColour (Colours::white.withAlpha (0.5f));
    g.drawLine (sw.getX() + 4.0f, ly + 2.0f, sw.getRight() - 4.0f, ly + 2.0f, 1.0f);
    drawLed (g, Rectangle<float> (r.getX() + 3.0f, r.getCentreY() - 4.5f, 9.0f, 9.0f), col, on);
    g.setColour (over ? ink : ink.withAlpha (0.85f));
    g.setFont (FontOptions (13.0f, Font::bold));
    g.drawText (b.getButtonText(), r.withTrimmedLeft (16.0f), Justification::centredLeft);
}

void RannikkoLook::drawComboBox (Graphics& g, int w, int h, bool, int, int, int, int, ComboBox&)
{
    auto r = Rectangle<int> (w, h).toFloat().reduced (0.5f);
    g.setColour (Colour (0xfff4f0e3));
    g.fillRect (r);
    g.setColour (ink);
    g.drawRect (r, 1.2f);
    Path p;
    const float ax = (float) w - 14.0f, ay = (float) h * 0.5f;
    p.addTriangle (ax - 4.0f, ay - 2.5f, ax + 4.0f, ay - 2.5f, ax, ay + 3.0f);
    g.fillPath (p);
}

Font RannikkoLook::getComboBoxFont (ComboBox&) { return Font (FontOptions (14.0f, Font::bold)); }

// ---------------------------------------------------------------------------
// Kosketuslevy
Rectangle<float> TouchPlate::plateRect (int i) const
{
    // valkoiset levyt alarivissä, mustat ylärivissä (Buchla 218 -henkinen painettu levy)
    static const int whiteIdx[12] = { 0, -1, 1, -1, 2, 3, -1, 4, -1, 5, -1, 6 };
    const auto b = getLocalBounds().toFloat().reduced (2.0f);
    const int oct = i / 12, k = i % 12;
    const float ww = b.getWidth() / 15.0f;   // 15 valkoista (2 oktaavia + C)
    if (whiteIdx[k] >= 0)
    {
        const float xx = b.getX() + ww * (float) (oct * 7 + whiteIdx[k]);
        return { xx + 2.0f, b.getY() + b.getHeight() * 0.42f, ww - 4.0f, b.getHeight() * 0.58f };
    }
    const int left = whiteIdx[k - 1];
    const float xx = b.getX() + ww * (float) (oct * 7 + left) + ww * 0.55f;
    return { xx, b.getY(), ww * 0.9f, b.getHeight() * 0.38f };
}

int TouchPlate::noteAt (Point<float> p, float& pressure) const
{
    for (int pass = 0; pass < 2; ++pass)            // mustat ensin (ne ovat ylempänä)
        for (int i = 0; i < 25; ++i)
        {
            const bool black = plateRect (i).getY() < getHeight() * 0.3f;
            if ((pass == 0) != black) continue;
            const auto r = plateRect (i);
            if (r.contains (p))
            {
                pressure = jlimit (0.0f, 1.0f, (p.y - r.getY()) / r.getHeight());
                return baseNote + i;
            }
        }
    return -1;
}

void TouchPlate::paint (Graphics& g)
{
    const auto b = getLocalBounds().toFloat();
    g.setColour (Colour (0xff20201e));
    g.fillRoundedRectangle (b, 4.0f);
    for (int i = 0; i < 25; ++i)
    {
        const auto r = plateRect (i);
        const bool black = r.getY() < getHeight() * 0.3f;
        const bool on = current == baseNote + i;
        Colour c = black ? Colour (0xff8a5a34) : copper;
        if (on) c = c.brighter (0.25f + 0.5f * curPress);
        g.setGradientFill (ColourGradient (c.brighter (0.25f), r.getX(), r.getY(), c.darker (0.25f), r.getRight(), r.getBottom(), false));
        g.fillRoundedRectangle (r, 3.0f);
        g.setColour (Colours::black.withAlpha (0.55f));
        g.drawRoundedRectangle (r, 3.0f, 1.0f);
        // painettu kuvio: kaksi ohutta viivaa (kapasitiivinen levy)
        g.setColour (Colours::black.withAlpha (0.25f));
        g.drawLine (r.getX() + 4.0f, r.getBottom() - 8.0f, r.getRight() - 4.0f, r.getBottom() - 8.0f, 1.0f);
        if (i % 12 == 0)
        {
            g.setColour (Colours::black.withAlpha (0.6f));
            g.setFont (FontOptions (11.0f, Font::bold));
            g.drawText ("C" + String ((baseNote + i) / 12 - 1), r.withTrimmedBottom (12.0f).toNearestInt(), Justification::centredBottom);
        }
    }
}

void TouchPlate::mouseDown (const MouseEvent& e)
{
    float pr = 0;
    const int n = noteAt (e.position, pr);
    if (n < 0) return;
    current = n; curPress = pr;
    state.noteOn (1, n, 0.4f + 0.6f * pr);
    press.store (pr);
    repaint();
}

void TouchPlate::mouseDrag (const MouseEvent& e)
{
    float pr = 0;
    const int n = noteAt (e.position, pr);
    if (n >= 0 && n != current)
    {
        // liuku levyltä toiselle: uusi nuotti ensin (legato / liuku mono-tilassa), sitten vanha pois
        state.noteOn (1, n, 0.4f + 0.6f * pr);
        if (current >= 0) state.noteOff (1, current, 0.0f);
        current = n;
    }
    if (n >= 0) { curPress = pr; press.store (pr); }
    repaint();
}

void TouchPlate::mouseUp (const MouseEvent&)
{
    if (current >= 0) state.noteOff (1, current, 0.0f);
    current = -1; curPress = 0;
    press.store (0.0f);
    repaint();
}

// ---------------------------------------------------------------------------
RannikkoEditor::Ctl& RannikkoEditor::fader (const char* pid, const String& name, const String& tip, Colour c)
{
    auto k = std::make_unique<Ctl>();
    k->slider.setSliderStyle (Slider::LinearVertical);
    k->slider.setTextBoxStyle (Slider::TextBoxBelow, false, 70, 16);
    k->slider.setColour (Slider::thumbColourId, c);
    k->slider.setTooltip (tip);
    k->label.setText (name, dontSendNotification);
    k->label.setJustificationType (Justification::centred);
    k->label.setFont (FontOptions (12.0f, Font::bold));
    k->label.setMinimumHorizontalScale (0.55f);
    k->att = std::make_unique<AudioProcessorValueTreeState::SliderAttachment> (proc.apvts, pid, k->slider);
    addAndMakeVisible (k->slider);
    addAndMakeVisible (k->label);
    ctlById[pid] = k.get();
    ctls.push_back (std::move (k));
    return *ctls.back();
}

RannikkoEditor::Ctl& RannikkoEditor::knob (const char* pid, const String& name, const String& tip, Colour c)
{
    auto& k = fader (pid, name, tip, c);
    k.slider.setSliderStyle (Slider::RotaryHorizontalVerticalDrag);
    k.slider.setColour (Slider::rotarySliderFillColourId, c);
    return k;
}

RannikkoEditor::Toggle& RannikkoEditor::toggle (const char* pid, const String& name, const String& tip, Colour c)
{
    auto t = std::make_unique<Toggle>();
    t->button.setButtonText (name);
    t->button.setTooltip (tip);
    t->button.setColour (ToggleButton::tickColourId, c);
    t->att = std::make_unique<AudioProcessorValueTreeState::ButtonAttachment> (proc.apvts, pid, t->button);
    addAndMakeVisible (t->button);
    togById[pid] = &t->button;
    toggles.push_back (std::move (t));
    return *toggles.back();
}

void RannikkoEditor::combo (ComboBox& box, std::unique_ptr<AudioProcessorValueTreeState::ComboBoxAttachment>& att,
                            const char* pid, const StringArray& items, const String& tip)
{
    box.addItemList (items, 1);
    att = std::make_unique<AudioProcessorValueTreeState::ComboBoxAttachment> (proc.apvts, pid, box);
    box.setTooltip (tip);
    addAndMakeVisible (box);
}

RannikkoEditor::RannikkoEditor (RannikkoProcessor& p)
    : AudioProcessorEditor (p), proc (p), plate (p.keyboardState, p.uiPressure)
{
    setLookAndFeel (&look);
    using namespace wc;

    for (int i = 0; i < proc.getNumPrograms(); ++i) presetBox.addItem (proc.getProgramName (i), i + 1);
    presetBox.setTextWhenNothingSelected ("presetit");
    presetBox.onChange = [this] { if (const int i = presetBox.getSelectedId(); i > 0) proc.setCurrentProgram (i - 1); };
    addAndMakeVisible (presetBox);

    // modulaatio-oskillaattori
    knob (id::modRatio, "suhde", u8 ("Modulaattorin taajuus suhteessa soitettuun nuottiin. Harmoninen lukitsee puolikkaisiin (sointuvat), "
                                     "pois päältä vapaa suhde antaa kellomaisia epäharmonisia ääniä. Matala-tilassa nupin arvo on taajuus hertseinä (0.25–16 Hz)."), cBlue);
    toggle (id::ratioSnap, "harmoninen", u8 ("Suhde lukittuu harmonisiin arvoihin (1/4, 1/2, 1, 1.5, 2 …)."), cBlue);
    toggle (id::modLow, "matala", u8 ("Easelin LOW-alue: modulaattori hidastuu LFO:ksi (Suhde = 0.25–16 Hz). FM tekee silloin vibratoa ja AM tremoloa."), cBlue);
    fader (id::modShape, "muoto", u8 ("Modulaattorin aaltomuoto: sini → kolmio → saha."), cBlue);
    fader (id::fmIndex, "fm", u8 ("Läpi nollan menevä lineaarinen FM pääoskillaattoriin (Matala-tilassa vibraton syvyys)."), cBlue);
    fader (id::fmEnv, "fm-verho", u8 ("Verho lisää FM:ää: isku on kirkas ja häntä pehmeä."), cBlue);
    fader (id::am, "am", u8 ("Amplitudimodulaatio. Täysillä rengasmodulaatio (Matala-tilassa tremolo)."), cBlue);
    // pääoskillaattori
    knob (id::tune, "viritys", u8 ("Puolisävelinä."), cRed);
    fader (id::priShape, "muoto", u8 ("Pääoskillaattori: sini ↔ kolmio."), cRed);
    fader (id::fold, "taitto", u8 ("Aaltotaittaja (Buchla 259 -henkinen): aalto taittuu yhä useammin ja yläsävelet lisääntyvät."), cRed);
    fader (id::foldSym, "symmetria", u8 ("Siirtää taittoa epäsymmetriseksi: parilliset yläsävelet ja ontto, nasaalinen sävy."), cRed);
    fader (id::foldEnv, "taitto-verho", u8 ("Verho lisää taittoa: isku kirkastuu."), cRed);
    // lpg
    combo (lpgBox, lpgAtt, id::lpgMode, lpgModeNames(), u8 ("Combi = Buchlan klassinen: vaktrooli avaa yhtä aikaa suodinta ja voimakkuutta. LP = vain suodin. VCA = vain voimakkuus."));
    fader (id::lpgLevel, "taso", u8 ("LPG:n perusavaus koskettimen ollessa pohjassa. 0 = vain verho avaa."), cYel);
    fader (id::lpgEnv, "verho", u8 ("Kuinka paljon verho avaa porttia."), cYel);
    fader (id::lpgDecay, "vaktrooli", u8 ("Vaktroolin palautumisaika: lyhyt = kuiva 'plok', pitkä = soiva häntä. Palautuminen hidastuu luonnollisesti loppua kohden."), cYel);
    fader (id::lpgRes, "reso", u8 ("Pieni resonanssi LPG:n suotimeen (Buchlassa ei ole, mutta goassa siitä on iloa)."), cYel);
    // verho
    fader (id::attack, "attack", u8 ("Verhon nousu."), cGreen);
    fader (id::decay, "decay", u8 ("Verhon lasku. Pito pois: isku (pluck) soi aina tämän mittaisena, vaikka kosketin olisi pohjassa."), cGreen);
    toggle (id::hold, "pito", u8 ("Päällä: verho pysyy ylhäällä niin kauan kuin kosketin on pohjassa. Pois: jokainen nuotti on isku."), cGreen);
    // pulssi ja sekvensseri
    combo (pulseModeBox, pulseModeAtt, id::pulseMode, pulseModeNames(),
           u8 ("Easelin Pulser. Isku = pulssi iskee verhon uudestaan pohjassa olevilla nuoteilla (pidä kosketinta pohjassa ja se rytmittää). "
               "Askel = pulssi askeltaa sekvensseriä. Isku + askel = molemmat. Rytmi alkaa alusta, kun painat ensimmäisen koskettimen."));
    combo (pulseDivBox, pulseDivAtt, id::pulseDiv, pulseDivNames(), u8 ("Vapaa = nopeus-nupin mukaan (Hz). Muut = tahdistettu isännän tempoon."));
    knob (id::pulseRate, "nopeus", u8 ("Pulssin nopeus, kun tahti on Vapaa."), cTeal);
    const char* stepTips = "Sekvensserin askeleen arvo. Ohjaa säveltä (sekv. sävel) ja sointia (sekv. sointi).";
    for (int i = 0; i < 5; ++i) fader (id::seqIds[i], String (i + 1), u8 (stepTips), cTeal);
    knob (id::seqLen, "askelia", u8 ("Kuinka monta askelta kiertää (2–5)."), cTeal);
    knob (id::seqPitch, u8 ("sekv. sävel"), u8 ("Askeleen täysi arvo siirtää säveltä näin monta puolisävelaskelta (± askeleen arvon mukaan)."), cTeal);
    knob (id::seqTimbre, u8 ("sekv. sointi"), u8 ("Askel ohjaa taittoa ja FM:ää. Negatiivinen kääntää suunnan."), cTeal);
    toggle (id::seqQuant, u8 ("puolisävelet"), u8 ("Sekvensserin sävel lukittuu puolisävelaskeliin. Pois: liukuvat, epävireiset askeleet kuten Easelissa."), cTeal);
    // epävarmuus ja paine
    fader (id::uncertainty, u8 ("epävarmuus"), u8 ("Source of Uncertainty: jokainen nuotti saa hieman eri taiton, FM:n, avauksen ja vireen, ja ääni ajelehtii hitaasti."), cViolet);
    fader (id::velocity, "velocity", u8 ("Kuinka paljon lyöntivoima avaa LPG:tä."), cViolet);
    fader (id::pressLpg, "paine lpg", u8 ("Kosketinpaine (aftertouch tai kosketuslevyn painallus alempana) avaa porttia."), cViolet);
    fader (id::pressFold, "paine taitto", u8 ("Kosketinpaine lisää taittoa."), cViolet);
    // ulos
    fader (id::spring, "jousi", u8 ("Jousikaiku Easelin henkeen."), cOrange);
    fader (id::width, "leveys", u8 ("Äänien levitys stereokuvaan."), cOrange);
    fader (id::glide, "liuku", u8 ("Portamento (mono-tilassa)."), cOrange);
    fader (id::volume, "voimakkuus", "", cOrange);
    toggle (id::mono, "mono", u8 ("Yksi ääni, liuku ja legato."), cOrange);

    for (auto* l : { &lpgLabel, &pulseModeLabel, &pulseDivLabel })
    {
        l->setFont (FontOptions (12.5f, Font::bold));
        l->setJustificationType (Justification::centredLeft);
        addAndMakeVisible (*l);
    }
    lpgLabel.setText ("tila", dontSendNotification);
    pulseModeLabel.setText ("pulssi", dontSendNotification);
    pulseDivLabel.setText ("tahti", dontSendNotification);

    addAndMakeVisible (plate);
    octDown.onClick = [this] { plate.baseNote = jmax (24, plate.baseNote - 12); plate.repaint(); };
    octUp.onClick = [this] { plate.baseNote = jmin (84, plate.baseNote + 12); plate.repaint(); };
    octDown.setTooltip ("Kosketuslevy oktaavin alas");
    octUp.setTooltip ("Kosketuslevy oktaavin ylös");
    addAndMakeVisible (octDown);
    addAndMakeVisible (octUp);

    sendLookAndFeelChange();   // arvolaatikot luodaan uudestaan tämän ulkoasun väreillä
    setSize (1240, 770);
    startTimerHz (30);
}

RannikkoEditor::~RannikkoEditor()
{
    stopTimer();
    setLookAndFeel (nullptr);
}

void RannikkoEditor::timerCallback()
{
    const int st = proc.seqStepUi.load();
    const uint32_t pc = proc.pulseCountUi.load();
    bool dirty = false;
    if (pc != lastPulses) { lastPulses = pc; pulseFlash = 3; dirty = true; }
    else if (pulseFlash > 0) { if (--pulseFlash == 0) dirty = true; }
    if (st != shownStep) { shownStep = st; dirty = true; }
    if (dirty)
    {
        repaint (pulseLed.expanded (6));
        for (auto& r : stepLeds) repaint (r.expanded (6));
    }
}

void RannikkoEditor::drawSection (Graphics& g, const Section& s)
{
    const auto r = s.r.toFloat();
    g.setColour (panelDark.withAlpha (0.35f));
    g.fillRect (r);
    g.setColour (ink);
    g.drawRect (r, 1.5f);
    // värinauha ja otsikko
    auto band = r.withHeight (22.0f).reduced (1.5f, 1.5f);
    g.setColour (s.col);
    g.fillRect (band);
    g.setColour (Colours::white);
    g.setFont (FontOptions (13.0f, Font::bold));
    g.drawText (s.title, band.withTrimmedLeft (8.0f).toNearestInt(), Justification::centredLeft);
    // koristeelliset banaaniliittimet värinauhaan oikealle
    for (int i = 0; i < 3; ++i)
        drawJack (g, { band.getRight() - 12.0f - 19.0f * (float) i, band.getCentreY() }, i == 1 ? Colour (0xff1c1c1c) : (i == 0 ? Colours::white : s.col.brighter (0.6f)));
}

void RannikkoEditor::paint (Graphics& g)
{
    // harjattu alumiini
    g.fillAll (panelC);
    Random rnd (7);
    for (int y = 0; y < getHeight(); y += 2)
    {
        g.setColour (Colours::black.withAlpha (0.012f + 0.012f * rnd.nextFloat()));
        g.drawHorizontalLine (y, 0.0f, (float) getWidth());
    }
    // yläpalkki
    auto top = getLocalBounds().removeFromTop (54).toFloat();
    g.setColour (Colour (0xff161616));
    g.fillRect (top);
    g.setColour (Colours::white);
    g.setFont (FontOptions (30.0f, Font::bold));
    g.drawText ("rannikko", top.withTrimmedLeft (18.0f).toNearestInt(), Justification::centredLeft);
    g.setColour (Colour (0xffb8b2a2));
    g.setFont (FontOptions (12.5f));
    g.drawText (wc::u8 ("electronic music easel -henkinen  ·  fm · taitto · vaktrooli-lpg · pulssi · sekvensseri  ·  v" WC_VERSION),
                top.withTrimmedLeft (190.0f).toNearestInt(), Justification::centredLeft);
    // värijuova yläpalkin alla
    const Colour stripes[] = { cBlue, cRed, cYel, cGreen, cTeal, cViolet, cOrange };
    const float sw = (float) getWidth() / 7.0f;
    for (int i = 0; i < 7; ++i) { g.setColour (stripes[i]); g.fillRect ((float) i * sw, top.getBottom(), sw, 4.0f); }

    for (const auto& s : sections) drawSection (g, s);

    // kosketuslevyn alusta
    auto pr = plate.getBounds().toFloat().expanded (8.0f, 8.0f);
    g.setColour (ink);
    g.setFont (FontOptions (12.5f, Font::bold));
    g.drawText (wc::u8 ("kosketuslevy · paina alempaa = enemmän painetta"), pr.withHeight (18.0f).translated (0, -20.0f).toNearestInt(),
                Justification::centredLeft);
}

void RannikkoEditor::paintOverChildren (Graphics& g)
{
    drawLed (g, pulseLed.toFloat(), Colour (0xffff4433), pulseFlash > 0);
    for (int i = 0; i < 5; ++i)
    {
        auto r = stepLeds[(size_t) i];
        if (r.isEmpty()) continue;
        const int len = (int) proc.apvts.getRawParameterValue (wc::id::seqLen)->load();
        const bool used = i < len;
        drawLed (g, r.toFloat(), used ? Colour (0xffffb020) : Colour (0xff777777), used && i == shownStep && proc.apvts.getRawParameterValue (wc::id::pulseMode)->load() >= 1.5f);
    }
}

void RannikkoEditor::placeCtl (const char* pid, Rectangle<int> cell)
{
    auto* k = ctlById[pid];
    k->label.setBounds (cell.removeFromTop (18));
    k->slider.setBounds (cell);
}

void RannikkoEditor::placeFaders (Rectangle<int> area, std::initializer_list<const char*> ids)
{
    const int w = area.getWidth() / jmax (1, (int) ids.size());
    for (auto* pid : ids) placeCtl (pid, area.removeFromLeft (w).reduced (2, 0));
}

void RannikkoEditor::resized()
{
    using namespace wc;
    sections.clear();
    auto b = getLocalBounds().withTrimmedTop (62).reduced (12, 6);
    presetBox.setBounds (getWidth() - 262, 12, 244, 30);

    auto sect = [this] (Rectangle<int> r, const char* t, Colour c)
    {
        sections.push_back ({ u8 (t), c, r });
        return r.reduced (10, 0).withTrimmedTop (30).withTrimmedBottom (8);
    };
    const int rowH = 268, gap = 10;

    // rivi 1: modulaatio-osk | pääosk | lpg
    auto row = b.removeFromTop (rowH);
    {
        auto r = sect (row.removeFromLeft (430), "MODULAATIO-OSKILLAATTORI", cBlue);
        auto left = r.removeFromLeft (110);
        placeCtl (id::modRatio, left.removeFromTop (118).reduced (8, 0));
        left.removeFromTop (8);
        togById[id::ratioSnap]->setBounds (left.removeFromTop (30));
        togById[id::modLow]->setBounds (left.removeFromTop (30));
        placeFaders (r.withTrimmedRight (40), { id::modShape, id::fmIndex, id::fmEnv, id::am });
        row.removeFromLeft (gap);

        r = sect (row.removeFromLeft (400), "PÄÄOSKILLAATTORI", cRed);
        placeCtl (id::tune, r.removeFromLeft (90).removeFromTop (118).reduced (4, 0));
        placeFaders (r.withTrimmedRight (30), { id::priShape, id::fold, id::foldSym, id::foldEnv });
        row.removeFromLeft (gap);

        r = sect (row, "LOWPASS GATE", cYel);
        auto head = r.removeFromTop (28).withTrimmedRight (60);
        lpgLabel.setBounds (head.removeFromLeft (40));
        lpgBox.setBounds (head.removeFromLeft (110).reduced (0, 2));
        r.removeFromTop (4);
        placeFaders (r, { id::lpgLevel, id::lpgEnv, id::lpgDecay, id::lpgRes });
    }
    b.removeFromTop (gap);
    // rivi 2: pulssi & sekvensseri | verho | epävarmuus & paine | ulos
    row = b.removeFromTop (rowH);
    {
        auto r = sect (row.removeFromLeft (510), "PULSSI JA SEKVENSSERI", cTeal);
        auto ctrl = r.removeFromLeft (150);
        auto l1 = ctrl.removeFromTop (26);
        pulseModeLabel.setBounds (l1.removeFromLeft (44));
        pulseModeBox.setBounds (l1.reduced (0, 1));
        ctrl.removeFromTop (6);
        auto l2 = ctrl.removeFromTop (26);
        pulseDivLabel.setBounds (l2.removeFromLeft (44));
        pulseDivBox.setBounds (l2.reduced (0, 1));
        ctrl.removeFromTop (4);
        auto rateRow = ctrl.removeFromTop (100);
        pulseLed = rateRow.removeFromRight (26).withSizeKeepingCentre (14, 14).translated (0, 6);
        placeCtl (id::pulseRate, rateRow);
        togById[id::seqQuant]->setBounds (ctrl.removeFromTop (30));
        r.removeFromLeft (6);
        auto knobs = r.removeFromRight (96);
        placeCtl (id::seqLen, knobs.removeFromTop (72));
        placeCtl (id::seqPitch, knobs.removeFromTop (76));
        placeCtl (id::seqTimbre, knobs.removeFromTop (76));
        auto ledRow = r.removeFromTop (16);
        const int w = r.getWidth() / 5;
        for (int i = 0; i < 5; ++i) stepLeds[(size_t) i] = ledRow.withX (r.getX() + i * w).withWidth (w).withSizeKeepingCentre (12, 12);
        placeFaders (r, { id::seq1, id::seq2, id::seq3, id::seq4, id::seq5 });
        row.removeFromLeft (gap);

        r = sect (row.removeFromLeft (150), "VERHO", cGreen);
        togById[id::hold]->setBounds (r.removeFromBottom (30).withTrimmedLeft (20));
        placeFaders (r, { id::attack, id::decay });
        row.removeFromLeft (gap);

        r = sect (row.removeFromLeft (290), "EPÄVARMUUS JA PAINE", cViolet);
        placeFaders (r, { id::uncertainty, id::velocity, id::pressLpg, id::pressFold });
        row.removeFromLeft (gap);

        r = sect (row, "ULOS", cOrange);
        togById[id::mono]->setBounds (r.removeFromBottom (30).withTrimmedLeft (20));
        placeFaders (r, { id::spring, id::width, id::glide, id::volume });
    }
    b.removeFromTop (30);
    // kosketuslevy
    auto kb = b;
    auto oct = kb.removeFromLeft (44);
    octUp.setBounds (oct.removeFromTop (kb.getHeight() / 2).reduced (4));
    octDown.setBounds (oct.reduced (4));
    plate.setBounds (kb.withTrimmedLeft (8));
}
