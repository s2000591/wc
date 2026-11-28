#include "PluginEditor.h"

using namespace juce;

namespace
{
// Buchla-paneelin henkeen: tumma pohja, kerman värinen teksti, osioilla omat värit
const Colour bg (0xff17181b), panel (0xff222428), edge (0xff383b42), ink (0xffece6d6), dim (0xff8c877c);
const Colour cBlue (0xff4fa3d9), cRed (0xffe0533d), cYel (0xfff0c23b), cGreen (0xff6dbf67), cOrange (0xffe8893a), cViolet (0xffb07fd9);
}

// ---------------------------------------------------------------------------
RannikkoLook::RannikkoLook()
{
    setColour (Slider::textBoxTextColourId, ink);
    setColour (Slider::textBoxOutlineColourId, Colours::transparentBlack);
    setColour (Slider::textBoxBackgroundColourId, Colours::transparentBlack);
    setColour (Label::textColourId, ink);
    setColour (ComboBox::backgroundColourId, panel);
    setColour (ComboBox::outlineColourId, edge);
    setColour (ComboBox::textColourId, ink);
    setColour (ComboBox::arrowColourId, cOrange);
    setColour (PopupMenu::backgroundColourId, panel);
    setColour (PopupMenu::textColourId, ink);
    setColour (PopupMenu::highlightedBackgroundColourId, cOrange.withAlpha (0.25f));
    setColour (PopupMenu::highlightedTextColourId, ink);
    setColour (TooltipWindow::backgroundColourId, panel.brighter (0.1f));
    setColour (TooltipWindow::textColourId, ink);
}

void RannikkoLook::drawRotarySlider (Graphics& g, int x, int y, int w, int h, float pos, float start, float end, Slider& s)
{
    const auto b = Rectangle<int> (x, y, w, h).toFloat().reduced (4.0f);
    const float r = jmin (b.getWidth(), b.getHeight()) * 0.5f;
    const auto c = b.getCentre();
    const float ang = start + pos * (end - start);
    const Colour acc = s.findColour (Slider::rotarySliderFillColourId);

    Path track;
    track.addCentredArc (c.x, c.y, r - 2, r - 2, 0.0f, start, end, true);
    g.setColour (edge);
    g.strokePath (track, PathStrokeType (3.0f, PathStrokeType::curved, PathStrokeType::rounded));

    Path val;
    const bool bipolar = s.getMinimum() < 0 && s.getMaximum() > 0;
    const float from = bipolar ? (float) (start + (end - start) * s.valueToProportionOfLength (0.0)) : start;
    val.addCentredArc (c.x, c.y, r - 2, r - 2, 0.0f, jmin (from, ang), jmax (from, ang), true);
    g.setColour (acc);
    g.strokePath (val, PathStrokeType (3.0f, PathStrokeType::curved, PathStrokeType::rounded));

    const float kr = r - 7.0f;
    g.setColour (Colour (0xff2e3036));
    g.fillEllipse (c.x - kr, c.y - kr, kr * 2, kr * 2);
    g.setColour (ink);
    const Point<float> tip (c.x + (kr - 3) * std::sin (ang), c.y - (kr - 3) * std::cos (ang));
    g.drawLine ({ c.getPointOnCircumference (kr * 0.25f, ang), tip }, 2.0f);
}

void RannikkoLook::drawGroupComponentOutline (Graphics& g, int w, int h, const String& text, const Justification&, GroupComponent& gc)
{
    const Colour acc = gc.findColour (GroupComponent::textColourId);
    auto b = Rectangle<int> (0, 0, w, h).toFloat().reduced (1.0f).withTrimmedTop (8);
    g.setColour (panel);
    g.fillRoundedRectangle (b, 6.0f);
    g.setColour (acc.withAlpha (0.55f));
    g.fillRect (b.getX() + 6, b.getY(), b.getWidth() - 12, 2.0f); // värijuova kuin Buchlan paneelissa
    g.setColour (edge);
    g.drawRoundedRectangle (b, 6.0f, 1.0f);
    g.setFont (FontOptions (12.0f, Font::bold));
    const int tw = GlyphArrangement::getStringWidthInt (g.getCurrentFont(), text) + 12;
    g.setColour (bg);
    g.fillRect (10, 0, tw, 16);
    g.setColour (acc);
    g.drawText (text, 16, 0, tw, 16, Justification::centredLeft);
}

void RannikkoLook::drawToggleButton (Graphics& g, ToggleButton& b, bool over, bool)
{
    auto r = b.getLocalBounds().toFloat().reduced (2.0f);
    const bool on = b.getToggleState();
    const Colour acc = b.findColour (ToggleButton::tickColourId);
    g.setColour (on ? acc.withAlpha (0.85f) : panel.brighter (over ? 0.15f : 0.05f));
    g.fillRoundedRectangle (r, 5.0f);
    g.setColour (on ? acc : edge);
    g.drawRoundedRectangle (r, 5.0f, 1.0f);
    g.setColour (on ? Colours::black : ink);
    g.setFont (FontOptions (13.0f, Font::bold));
    g.drawText (b.getButtonText(), r, Justification::centred);
}

// ---------------------------------------------------------------------------
RannikkoEditor::Knob& RannikkoEditor::knob (const char* pid, const String& name, const String& tip)
{
    auto k = std::make_unique<Knob>();
    k->slider.setSliderStyle (Slider::RotaryHorizontalVerticalDrag);
    k->slider.setTextBoxStyle (Slider::TextBoxBelow, false, 80, 18);
    k->slider.setTooltip (tip);
    k->label.setText (name, dontSendNotification);
    k->label.setJustificationType (Justification::centred);
    k->label.setFont (FontOptions (13.0f));
    k->att = std::make_unique<AudioProcessorValueTreeState::SliderAttachment> (proc.apvts, pid, k->slider);
    addAndMakeVisible (k->slider);
    addAndMakeVisible (k->label);
    byId[pid] = &k->slider;
    knobs.push_back (std::move (k));
    return *knobs.back();
}

RannikkoEditor::Toggle& RannikkoEditor::toggle (const char* pid, const String& name, const String& tip)
{
    auto t = std::make_unique<Toggle>();
    t->button.setButtonText (name);
    t->button.setTooltip (tip);
    t->att = std::make_unique<AudioProcessorValueTreeState::ButtonAttachment> (proc.apvts, pid, t->button);
    addAndMakeVisible (t->button);
    byId[pid] = &t->button;
    toggles.push_back (std::move (t));
    return *toggles.back();
}

RannikkoEditor::RannikkoEditor (RannikkoProcessor& p) : AudioProcessorEditor (p), proc (p)
{
    setLookAndFeel (&look);
    using namespace wc;
    struct G { GroupComponent* g; const char* text; Colour c; };
    for (auto [gr, text, col] : { G { &gMod, "MODULAATIO-OSKILLAATTORI", cBlue }, G { &gPri, "PÄÄOSKILLAATTORI", cRed },
                                  G { &gLpg, "LOWPASS GATE", cYel }, G { &gEnv, "VERHO", cGreen },
                                  G { &gRnd, "EPÄVARMUUS", cViolet }, G { &gOut, "ULOS", cOrange } })
    {
        gr->setText (u8 (text));
        gr->setColour (GroupComponent::textColourId, col);
        addAndMakeVisible (*gr);
    }

    title.setText ("RANNIKKO", dontSendNotification);
    title.setFont (FontOptions (26.0f, Font::bold));
    title.setColour (Label::textColourId, cOrange);
    addAndMakeVisible (title);
    hint.setText (u8 ("West Coast -syntikka: FM ja taittaja → vaktrooli-lowpass gate · v" WC_VERSION), dontSendNotification);
    hint.setFont (FontOptions (12.0f));
    hint.setColour (Label::textColourId, dim);
    addAndMakeVisible (hint);

    for (int i = 0; i < proc.getNumPrograms(); ++i) presetBox.addItem (proc.getProgramName (i), i + 1);
    presetBox.setTextWhenNothingSelected ("Presetit");
    presetBox.onChange = [this] { if (const int i = presetBox.getSelectedId(); i > 0) proc.setCurrentProgram (i - 1); };
    addAndMakeVisible (presetBox);

    lpgBox.addItemList (lpgModeNames(), 1);
    lpgAtt = std::make_unique<AudioProcessorValueTreeState::ComboBoxAttachment> (proc.apvts, id::lpgMode, lpgBox);
    lpgBox.setTooltip (u8 ("Combi = Buchlan klassinen: vaktrooli avaa yhtä aikaa suodinta ja voimakkuutta. "
                           "LP = vain suodin. VCA = vain voimakkuus."));
    addAndMakeVisible (lpgBox);

    auto colourOf = [] (Component& c, Colour col)
    {
        c.setColour (Slider::rotarySliderFillColourId, col);
        c.setColour (ToggleButton::tickColourId, col);
    };

    knob (id::modRatio, "Suhde", u8 ("Modulaattorin taajuus suhteessa soitettuun nuottiin. Harmoninen-kytkin lukitsee puolikkaisiin (sointuvat), pois päältä vapaa suhde antaa kellomaisia epäharmonisia ääniä."));
    toggle (id::ratioSnap, "Harmoninen", u8 ("Suhde lukittuu harmonisiin arvoihin (1/4, 1/2, 1, 1.5, 2 …)."));
    knob (id::modShape, "Muoto", u8 ("Modulaattorin aaltomuoto: sini → kolmio → saha."));
    knob (id::fmIndex, "FM", u8 ("Läpi nollan menevä lineaarinen FM pääoskillaattoriin."));
    knob (id::fmEnv, "FM-verho", u8 ("Verho lisää FM:ää: isku on kirkas ja häntä pehmeä."));
    knob (id::am, "AM", u8 ("Amplitudimodulaatio. Täysillä rengasmodulaatio."));
    knob (id::tune, "Viritys", u8 ("Puolisävelinä."));
    knob (id::priShape, "Muoto", u8 ("Pääoskillaattori: sini ↔ kolmio."));
    knob (id::fold, "Taitto", u8 ("Aaltotaittaja (Buchla 259 -henkinen): aalto taittuu yhä useammin ja yläsävelet lisääntyvät."));
    knob (id::foldSym, "Symmetria", u8 ("Siirtää taittoa epäsymmetriseksi: parilliset yläsävelet ja ontto, nasaalinen sävy."));
    knob (id::foldEnv, "Taitto-verho", u8 ("Verho lisää taittoa: isku kirkastuu."));
    knob (id::lpgLevel, "Taso", u8 ("LPG:n perusavaus koskettimen ollessa pohjassa. 0 = vain verho avaa."));
    knob (id::lpgEnv, "Verho", u8 ("Kuinka paljon verho avaa porttia."));
    knob (id::lpgDecay, "Vaktrooli", u8 ("Vaktroolin palautumisaika: lyhyt = kuiva 'plok', pitkä = soiva häntä. Palautuminen hidastuu luonnollisesti loppua kohden."));
    knob (id::lpgRes, "Reso", u8 ("Pieni resonanssi LPG:n suotimeen (Buchlassa ei ole, mutta goassa siitä on iloa)."));
    knob (id::attack, "Attack", u8 ("Verhon nousu."));
    knob (id::decay, "Decay", u8 ("Verhon lasku. Pito pois: isku (pluck) soi aina tämän mittaisena, vaikka kosketin olisi pohjassa."));
    toggle (id::hold, "Pito", u8 ("Päällä: verho pysyy ylhäällä niin kauan kuin kosketin on pohjassa. Pois: jokainen nuotti on isku."));
    knob (id::uncertainty, u8 ("Epävarmuus"), u8 ("Source of Uncertainty: jokainen nuotti saa hieman eri taiton, FM:n, avauksen ja vireen, ja ääni ajelehtii hitaasti."));
    knob (id::velocity, "Velocity", u8 ("Kuinka paljon lyöntivoima avaa LPG:tä."));
    knob (id::spring, "Jousi", u8 ("Jousikaiku Easelin henkeen."));
    knob (id::width, "Leveys", u8 ("Äänien levitys stereokuvaan."));
    knob (id::glide, "Liuku", u8 ("Portamento (mono-tilassa)."));
    toggle (id::mono, "Mono", u8 ("Yksi ääni, liuku ja legato."));
    knob (id::volume, "Voimakkuus", "");

    for (const char* pid : { id::modRatio, id::ratioSnap, id::modShape, id::fmIndex, id::fmEnv, id::am }) colourOf (*byId[pid], cBlue);
    for (const char* pid : { id::tune, id::priShape, id::fold, id::foldSym, id::foldEnv }) colourOf (*byId[pid], cRed);
    for (const char* pid : { id::lpgLevel, id::lpgEnv, id::lpgDecay, id::lpgRes }) colourOf (*byId[pid], cYel);
    for (const char* pid : { id::attack, id::decay, id::hold }) colourOf (*byId[pid], cGreen);
    for (const char* pid : { id::uncertainty, id::velocity }) colourOf (*byId[pid], cViolet);
    for (const char* pid : { id::spring, id::width, id::glide, id::mono, id::volume }) colourOf (*byId[pid], cOrange);

    setSize (1000, 560);
}

RannikkoEditor::~RannikkoEditor() { setLookAndFeel (nullptr); }

void RannikkoEditor::paint (Graphics& g) { g.fillAll (bg); }

void RannikkoEditor::placeRow (Rectangle<int> area, std::initializer_list<Component*> items)
{
    const int n = (int) items.size();
    const int w = area.getWidth() / jmax (1, n);
    int i = 0;
    for (auto* c : items)
    {
        auto cell = Rectangle<int> (area.getX() + i * w, area.getY(), w, area.getHeight());
        if (auto* s = dynamic_cast<Slider*> (c))
        {
            for (auto& k : knobs)
                if (&k->slider == s)
                    k->label.setBounds (cell.removeFromTop (18));
            s->setBounds (cell.reduced (4, 0));
        }
        else
            c->setBounds (cell.withSizeKeepingCentre (jmin (cell.getWidth() - 8, 104), 30));
        ++i;
    }
}

void RannikkoEditor::resized()
{
    using namespace wc;
    auto b = getLocalBounds().reduced (12);
    auto top = b.removeFromTop (40);
    title.setBounds (top.removeFromLeft (190));
    presetBox.setBounds (top.removeFromRight (240).reduced (0, 5));
    hint.setBounds (top);
    b.removeFromTop (6);

    auto inner = [] (GroupComponent& g, Rectangle<int> r) { g.setBounds (r); return r.reduced (10, 0).withTrimmedTop (22).withTrimmedBottom (8); };
    auto K = [this] (const char* pid) { return byId[pid]; };
    const int rowH = 160, kh = 108;

    auto row1 = b.removeFromTop (rowH);
    {
        auto r = inner (gMod, row1.removeFromLeft (row1.getWidth() / 2 - 5));
        placeRow (r.withHeight (kh), { K (id::modRatio), K (id::modShape), K (id::fmIndex), K (id::fmEnv), K (id::am) });
        byId[id::ratioSnap]->setBounds (r.getX() + 6, r.getBottom() - 26, 104, 26);
        row1.removeFromLeft (10);
        r = inner (gPri, row1);
        placeRow (r.withHeight (kh), { K (id::tune), K (id::priShape), K (id::fold), K (id::foldSym), K (id::foldEnv) });
    }
    b.removeFromTop (10);
    auto row2 = b.removeFromTop (rowH);
    {
        auto r = inner (gLpg, row2.removeFromLeft (560));
        auto modeCol = r.removeFromLeft (110);
        lpgBox.setBounds (modeCol.withSizeKeepingCentre (100, 28).withY (r.getY() + 40));
        placeRow (r.withHeight (kh), { K (id::lpgLevel), K (id::lpgEnv), K (id::lpgDecay), K (id::lpgRes) });
        row2.removeFromLeft (10);
        r = inner (gEnv, row2);
        placeRow (r.withHeight (kh), { K (id::attack), K (id::decay), K (id::hold) });
    }
    b.removeFromTop (10);
    auto row3 = b;
    {
        auto r = inner (gRnd, row3.removeFromLeft (260));
        placeRow (r.withHeight (kh), { K (id::uncertainty), K (id::velocity) });
        row3.removeFromLeft (10);
        r = inner (gOut, row3);
        placeRow (r.withHeight (kh), { K (id::spring), K (id::width), K (id::glide), K (id::mono), K (id::volume) });
    }
}
