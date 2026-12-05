// PB Kit Demo: Bausteinbögen des Designschemas Alu v2 als Plugin-Editor (Schema 25.11.2026, HANDOFF Schritt 2).
// Bogen über PB_DEMO_SHEET: komponenten | funktionsregler | neue-regler | kopf-presets | bauteile (Standard: bauteile).
// Alle Bedienelemente sind echte Kit-Bauteile (pb::ParamControl bzw. ds::Alu*), an Parameter gebunden.

#include "PbPlugin.h"
#include "PbLayout.h"
#include "PbDisplays.h"

using namespace juce;
namespace m = ds::aluMetrics;
namespace alu = ds::alu;

namespace
{
    String sheetName()
    {
        const auto s = SystemStats::getEnvironmentVariable ("PB_DEMO_SHEET", "bauteile").trim().toLowerCase();
        return s.isEmpty() ? String ("bauteile") : s;
    }

    StringArray utf8 (std::initializer_list<const char*> texts)
    {
        StringArray s;
        for (auto* t : texts) s.add (String::fromUTF8 (t));
        return s;
    }

    StringArray beats()
    {
        StringArray s;
        for (auto* b : { "kit.free", "1/1", "1/2 \xe2\x80\xa2", "1/2", "1/2 T", "1/4 \xe2\x80\xa2", "1/4", "1/8 \xe2\x80\xa2", "1/8", "1/8 T",
                         "1/16 \xe2\x80\xa2", "1/16", "1/16 T", "1/32" })
            s.add (String::fromUTF8 (b));
        return s;
    }
}

//==============================================================================
class DemoProcessor : public pb::Processor
{
public:
    DemoProcessor() : pb::Processor (createLayout()) {}

    static pb::Layout createLayout()
    {
        pb::Layout l;
        // Komponenten
        l.add (pb::percentParam ("k_drive", "param.drive", 0.62f));
        l.add (pb::percentParam ("k_driveOff", "param.drive", 0.62f));
        l.add (pb::dbParam ("k_gain", "param.gain", -24.0f, 24.0f, -9.0f));
        l.add (pb::floatParam ("k_pan", "param.pan", -100.0f, 100.0f, 40.0f, {}, 0.0f, 0));
        l.add (pb::percentParam ("k_mix", "param.mix", 0.0f));
        l.add (pb::boolParam ("k_mono1", "param.mono", false));
        l.add (pb::boolParam ("k_mono2", "param.mono", true));
        l.add (pb::boolParam ("k_mono3", "param.mono", false));
        l.add (pb::choiceParam ("k_combo", "param.mode", { "Peak", "RMS", "1/16" }, 0));
        // Funktionsregler
        l.add (pb::percentParam ("f_mix", "param.mix", 0.7f));
        l.add (pb::dbParam ("f_drive", "param.drive", 0.0f, 48.0f, 30.0f));
        l.add (pb::dbParam ("f_thresh", "param.threshold", -60.0f, 0.0f, -18.0f));
        l.add (pb::percentParam ("f_spread", "param.spread", 0.6f));
        l.add (pb::dbParam ("f_output", "param.output", -24.0f, 24.0f, -6.0f));
        l.add (pb::hzParam ("f_cutoff", "param.cutoff", 20.0f, 20000.0f, 1000.0f));
        l.add (pb::msParam ("f_time", "param.time", 1.0f, 2000.0f, 375.0f));
        l.add (pb::msParam ("f_attack", "param.attack", 0.1f, 100.0f, 10.0f));
        l.add (pb::msParam ("f_release", "param.release", 10.0f, 1000.0f, 120.0f));
        l.add (pb::msParam ("f_hold", "param.hold", 10.0f, 500.0f, 30.0f));
        l.add (pb::floatParam ("f_rate", "param.rate", 0.05f, 8.0f, 0.8f, "Hz", 0.63f, 2));
        l.add (pb::floatParam ("f_feedback", "param.feedback", -95.0f, 95.0f, 50.0f, "%", 0.0f, 0));
        l.add (pb::floatParam ("f_tone", "param.tone", -100.0f, 100.0f, -30.0f, {}, 0.0f, 0));
        l.add (pb::msParam ("g_time1", "param.time", 1.0f, 2000.0f, 375.0f));
        l.add (pb::choiceParam ("g_beat1", "param.beat", beats(), 7));
        l.add (pb::msParam ("g_time2", "param.time", 1.0f, 2000.0f, 375.0f));
        l.add (pb::choiceParam ("g_beat2", "param.beat", beats(), 0));
        // Neue Regler
        l.add (pb::dbParam ("n_input", "param.input", -24.0f, 24.0f, -6.0f));
        l.add (pb::dbParam ("n_output", "param.output", -24.0f, 24.0f, 3.0f));
        l.add (pb::dbParam ("n_gain", "param.gain", -48.0f, 24.0f, 0.0f));
        l.add (pb::dbParam ("n_knee", "param.knee", 0.0f, 24.0f, 6.0f));
        l.add (pb::percentParam ("n_smooth", "param.smooth", 0.35f));
        l.add (pb::choiceParam ("n_mode", "param.mode", { "Peak", "RMS" }, 0));
        l.add (pb::choiceParam ("n_channel", "param.channel", { "Mono", "Stereo", "Ping-Pong", "kit.off" }, 1));
        // Kopf mit Presets: wie PB Compressor
        l.add (pb::dbParam ("threshold", "param.threshold", -60.0f, 0.0f, -18.0f));
        l.add (pb::floatParam ("ratio", "param.ratio", 1.0f, 20.0f, 4.0f, ": 1", 4.0f, 1));
        l.add (pb::msParam ("attack", "param.attack", 0.1f, 100.0f, 10.0f));
        l.add (pb::msParam ("release", "param.release", 10.0f, 1000.0f, 120.0f));
        l.add (pb::dbParam ("knee", "param.knee", 0.0f, 24.0f, 6.0f));
        l.add (pb::dbParam ("makeup", "param.makeup", 0.0f, 24.0f, 0.0f));
        l.add (pb::percentParam ("mix", "param.mix", 1.0f));
        l.add (pb::choiceParam ("mode", "param.mode", { "Peak", "RMS" }, 0));
        // weitere Bauteile
        l.add (pb::choiceParam ("b_type", "param.type", { "filter.lp", "filter.hp", "filter.bp", "filter.notch", "filter.peak",
                                                          "filter.lowShelf", "filter.highShelf" }, 0));
        l.add (pb::choiceParam ("b_vowel", "param.vowel", { "A", "E", "I", "O", "U" }, 0));
        l.add (pb::choiceParam ("b_key", "param.key", utf8 ({ "C", "C\xe2\x99\xaf", "D", "D\xe2\x99\xaf", "E", "F", "F\xe2\x99\xaf", "G",
                                                        "G\xe2\x99\xaf", "A", "A\xe2\x99\xaf", "B" }), 9));
        StringArray voices;
        for (int i = 1; i <= 16; ++i) voices.add (String (i));
        l.add (pb::choiceParam ("b_voices", "param.voices", voices, 3));
        l.add (pb::choiceParam ("b_steps", "param.beat", { "1/4", "1/8", "1/16", "1/32", "1/64" }, 2));
        StringArray notes;
        const char* names[] = { "C", "C\xe2\x99\xaf", "D", "D\xe2\x99\xaf", "E", "F", "F\xe2\x99\xaf", "G", "G\xe2\x99\xaf", "A", "A\xe2\x99\xaf", "B" };
        for (int n = 24; n <= 96; ++n) notes.add (String::fromUTF8 (names[n % 12]) + String (n / 12 - 1));
        l.add (pb::choiceParam ("b_note", "param.pitch", notes, 48 - 24));
        l.add (pb::choiceParam ("b_chord", "param.chord", chordKeys(), 0));
        l.add (pb::boolParam ("b_follow", "param.follow", true));
        l.add (pb::boolParam ("b_auto", "param.autoMakeup", true));
        l.add (pb::boolParam ("b_truePeak", "param.truePeak", false));
        l.add (pb::percentParam ("b_decay", "param.decay", 0.55f));
        l.add (pb::msParam ("b_look", "param.lookahead", 0.0f, 10.0f, 2.0f));
        // Nachträge (Kit-Lücken)
        l.add (pb::panParam ("x_pan", "param.pan", 0.0f));
        l.add (pb::dbParam ("x_side", "param.sideReturn", -60.0f, 6.0f, -60.0f));
        l.add (std::make_unique<pb::Translated<AudioParameterInt>> (ParameterID { "x_voices", 1 }, "param.voices", 1, 8, 4));
        l.add (pb::floatParam ("x_length", "param.length", 1.0f, 16.0f, 8.0f, {}, 0.0f, 0));
        l.add (std::make_unique<pb::Translated<AudioParameterFloat>> (ParameterID { "x_note", 1 }, "param.pitch",
                                                                      NormalisableRange<float> (24.0f, 96.0f, 1.0f), 59.0f));
        l.add (pb::dbParam ("x_bandGain1", "param.band1Gain", -18.0f, 18.0f, 3.0f));
        l.add (pb::dbParam ("x_bandGain2", "param.band2Gain", -18.0f, 18.0f, -6.0f));
        l.add (pb::hzParam ("x_freq", "param.cutoff", 20.0f, 20000.0f, 1200.0f));
        l.add (pb::dbParam ("x_level", "param.bassLevel", -24.0f, 12.0f, 0.0f));
        l.add (pb::boolParam ("x_solo", "param.solo", true));
        l.add (pb::choiceParam ("x_target", "param.target", { "Mono", "Stereo", "Ping-Pong", "kit.off" }, 1));
        l.add (pb::percentParam ("x_smooth", "param.smooth", 0.4f));
        return l;
    }

    static std::vector<ds::AluChordPanel::Group> chordGroups()
    {
        // Texte über das Wörterbuch (Namen in der aktuellen Sprache)
        const auto e = [] (const char* key, Array<int> iv) { return ds::AluChordPanel::Entry { pb::tr (key), iv }; };
        return { { pb::tr ("chord.triads"), { e ("chord.major", { 0, 4, 7 }), e ("chord.minor", { 0, 3, 7 }), e ("chord.dim", { 0, 3, 6 }),
                                            e ("chord.aug", { 0, 4, 8 }), e ("chord.sus2", { 0, 2, 7 }), e ("chord.sus4", { 0, 5, 7 }) }, 0 },
                 { pb::tr ("chord.sevenths"), { e ("chord.maj7", { 0, 4, 7, 11 }), e ("chord.min7", { 0, 3, 7, 10 }),
                                              e ("chord.dom7", { 0, 4, 7, 10 }), e ("chord.halfDim", { 0, 3, 6, 10 }) }, 1 },
                 { pb::tr ("chord.single"), { e ("chord.root", { 0 }), e ("chord.octave", { 0 }), e ("chord.fifth", { 0, 7 }) }, 1 } };
    }

    static StringArray chordKeys()
    {
        return { "chord.major", "chord.minor", "chord.dim", "chord.aug", "chord.sus2", "chord.sus4", "chord.maj7", "chord.min7",
                 "chord.dom7", "chord.halfDim", "chord.root", "chord.octave", "chord.fifth" };
    }

    StringArray getEditorParameters() const override
    {
        // Kopf-Extras und Abschnitte (7b, 7c) im Kit-Editor
        if (sheetName() == "plate")
            return {};
        if (sheetName() == "kopf-abschnitte")
            return { "#section.lows", "x_bandGain1", "x_freq", "#section.mids", "x_bandGain2", "x_voices", "x_length", "x_pan",
                     "#section.out", "x_level", "mix" };
        return { "mode", "threshold", "ratio", "attack", "release", "knee", "makeup", "mix" };
    }

    std::vector<HeadItem> getHeadItems() const override
    {
        if (sheetName() != "kopf-abschnitte")
            return {};
        HeadItem gr;     gr.captionKey = "GR";            gr.value = [] { return ds::alu::withRealMinus ("-5.9 dB"); };
        HeadItem makeup; makeup.captionKey = "param.makeup"; makeup.value = [] { return String ("+5.3 dB"); };
        HeadItem key;    key.kind = HeadItem::Kind::key;  key.parameterId = "b_auto";
        HeadItem lamp;   lamp.kind = HeadItem::Kind::status; lamp.captionKey = "demo.closed"; lamp.value = [] { return pb::tr ("demo.open"); };
        lamp.lit = [] { return true; };
        return { gr, makeup, key, lamp };
    }

    bool showsLatency() const override { return sheetName() != "kopf-abschnitte"; }

    Point<int> getEditorSize() const override
    {
        const auto s = sheetName();
        if (s == "komponenten")     return { 900, 420 };
        if (s == "funktionsregler") return { 1180, 625 };
        if (s == "neue-regler")     return { 1180, 330 };
        if (s == "kopf-presets")    return { 820, 340 };
        if (s == "kopf-abschnitte") return { 1100, 380 };
        if (s == "nachtraege")      return { 1180, 600 };
        if (s == "plate")           return { 1100, 300 };
        if (s == "anzeigen")        return { 1180, 620 };
        return { 1180, 560 };
    }

    Colour getPluginColour() const override
    {
        return sheetName() == "komponenten" ? ds::AluTheme::aluIndigo() : Colour (0xffff6b4a);
    }

    bool isControlActive (const String& id) const override { return id != "k_driveOff" && id != "k_mono3" && id != "b_look"; }

    pb::ControlStyle getControlStyle (const String& id) const override
    {
        pb::ControlStyle s;
        if (id == "x_side") s.arcFromStart = true;
        return s;
    }

    std::vector<pb::Preset> getFactoryPresets() const override
    {
        return { { "Drums", "Kick", { { "threshold", -20 } } }, { "Bass", "Bass", { { "threshold", -22 } } },
                 { "Gesang", "Vocal", { { "threshold", -20 } } }, { "Bus", "Bus", { { "threshold", -12 } } },
                 { "Kreativ", "Pump", { { "threshold", -30 } } } };
    }

    std::unique_ptr<Component> createDisplay() override;
    AudioProcessorEditor* createEditor() override;

    void prepareDsp (double, int, int) override {}
    void processDsp (AudioBuffer<float>&) override {}
};

//==============================================================================
/** Anzeige-Fläche für die Bögen: Frequenzgang mit Raster (wie das Mockup). */
struct CurveDisplay : pb::Display
{
    bool threshold = false;

    void paintBackground (Graphics& g, Rectangle<float> area, const ds::AluTheme& t, Colour) override
    {
        g.setFont (alu::scaleFont());
        for (int i = 0; i <= 4; ++i)
        {
            const float y = area.getY() + 8.0f + (area.getHeight() - 26.0f) * (float) i / 4.0f;
            g.setColour (i == 2 ? t.gridStrong : t.grid);
            g.fillRect (area.getX(), y, area.getWidth(), 1.0f);
        }
        for (float f : { 100.0f, 1000.0f, 10000.0f })
        {
            const float x = area.getX() + area.getWidth() * std::log (f / 20.0f) / std::log (1000.0f);
            g.setColour (t.gridStrong);
            g.fillRect (x, area.getY(), 1.0f, area.getHeight());
        }
    }

    void paintContent (Graphics& g, Rectangle<float> area, const ds::AluTheme& t, Colour pc) override
    {
        const float mid = area.getY() + 8.0f + (area.getHeight() - 26.0f) * 0.5f;
        Path curve, fill;
        fill.startNewSubPath (area.getX(), mid);
        for (float x = 0.0f; x <= area.getWidth(); x += 2.0f)
        {
            const float u = x / area.getWidth();
            const float y = mid - 30.0f * std::exp (-std::pow ((u - 0.65f) / 0.12f, 2.0f)) + 18.0f * std::exp (-std::pow ((u - 0.25f) / 0.1f, 2.0f));
            if (x == 0.0f) curve.startNewSubPath (area.getX(), y); else curve.lineTo (area.getX() + x, y);
            fill.lineTo (area.getX() + x, y);
        }
        fill.lineTo (area.getRight(), mid);
        fill.closeSubPath();
        g.setColour (pc.withAlpha (0.18f));
        g.fillPath (fill);
        alu::strokeGlow (g, curve, pc, 2.0f, 2.2f);
        alu::drawHandle (g, { area.getX() + area.getWidth() * 0.37f, mid + 2.0f }, pc, t);
        if (threshold)
        {
            g.setColour (pc.withAlpha (0.9f));
            const float dash[] = { 5.0f, 4.0f };
            g.drawDashedLine ({ area.getX(), area.getY() + 44.0f, area.getRight(), area.getY() + 44.0f }, dash, 2, 1.5f);
            g.setFont (alu::font (11.0f, ds::Weight::semiBold, true));
            g.drawText ("THRESHOLD " + alu::withRealMinus ("-18.0") + " dB", area.translated (8.0f, 28.0f).withHeight (13.0f), Justification::centredLeft);
        }
    }
};

/** Freie Fläche (große Plugins): Plate mit eigener Reihe kleiner Regler (7e.1); b_look ist gesperrt und muss schon
    im ersten Bild ausgegraut sein (Runde 2 #1). */
struct DemoPlate : pb::Plate
{
    explicit DemoPlate (pb::Processor& p) : pb::Plate (&p)
    {
        pb::ControlStyle small;
        small.size = pb::ControlStyle::Size::small;
        decay = &control ("b_decay", small);
        look = &control ("b_look", small);
        attack = &control ("f_attack", small);
        pb::ControlStyle smallFader = small;
        smallFader.widget = pb::Widget::fader;
        level = &control ("x_level", smallFader);
        auto seg = pb::LabeledChoice::segments (p.params, "n_mode");
        mode = &own (std::move (seg));
        target = &make<pb::LabeledChoice> (p.params, "x_target", 9.0f, 14);
        target->setCompact (true);
        target->setInset (5);
        key = &make<pb::KeyCell> (p.params, "x_solo", "param.solo");
        side = &make<pb::SideRow> (p.params, "x_smooth", pb::SideRow::Kind::mini);
        side->setLabelKey ("param.decay");
        side->setReadoutWidth (84);
        setTickRate (30);
    }

    void layout() override
    {
        title ("section.lows", { 24, 70, 520, 18 });
        int x = 40;
        for (auto* c : { decay, look, attack, level })
            x += placeColumn (*c, x, 92, 84) + 6;
        place (*mode, x, 92, mode->getIdealWidth(), 118);
        x += mode->getIdealWidth() + 10;
        place (*target, x, 92, 110, 60);
        x += 116;
        place (*key, x, 92, key->getIdealWidth(), 60);
        seamH (24, 200, 1052);
        place (*side, 40, 220, 420, pb::SideRow::height);
    }

    pb::ParamControl *decay, *look, *attack, *level;
    pb::LabeledChoice *mode, *target;
    pb::KeyCell* key;
    pb::SideRow* side;
};

std::unique_ptr<Component> DemoProcessor::createDisplay()
{
    if (sheetName() == "plate")
        return std::make_unique<DemoPlate> (*this);
    auto d = std::make_unique<CurveDisplay>();
    d->threshold = true;
    return d;
}

//==============================================================================
/** Bogen: Platte ohne Kopf, Abschnittstitel, Zellen mit Titel und Beschreibung (wie die Mockup-Bögen). */
class SheetEditor : public AudioProcessorEditor, private pb::i18n::Listener
{
public:
    explicit SheetEditor (DemoProcessor& p) : AudioProcessorEditor (&p), processor (p)
    {
        lnf.setPluginColour (p.getPluginColour());
        setLookAndFeel (&lnf);
        lnf.onThemeChanged = [this] { if (display != nullptr) display->setLook (lnf.isDark(), lnf.getPluginColour()); repaint(); };
        const auto size = p.getEditorSize();
        setSize (size.x, size.y);

        const auto s = sheetName();
        if (s == "komponenten")          buildComponents();
        else if (s == "funktionsregler") buildFunctions();
        else if (s == "neue-regler")     buildNew();
        else if (s == "nachtraege")      buildAdditions();
        else if (s == "anzeigen")        buildDisplays();
        else                             buildParts();

        sendLookAndFeelChange();
        for (auto* c : controls)
            c->setActive (processor.isControlActive (c->getParameterId()));
        if (display != nullptr) display->setLook (lnf.isDark(), lnf.getPluginColour());
    }

    ~SheetEditor() override
    {
        controls.clear();
        extras.clear();
        display.reset();
        setLookAndFeel (nullptr);
    }

    void paint (Graphics& g) override
    {
        const auto& t = lnf.theme();
        lnf.drawPlate (g, getLocalBounds());
        for (auto& [r, key] : sections)
        {
            g.setFont (alu::captionFont());
            alu::drawEngraved (g, alu::upper (pb::tr (key)), r, Justification::centredLeft, t.textLabel, t);
        }
        for (auto& c : cells)
        {
            g.setFont (alu::font (12.0f, ds::Weight::bold));
            alu::drawEngraved (g, pb::tr (c.title), c.area.withHeight (16.0f), Justification::centredTop, t.textTitle, t);
            g.setFont (alu::font (11.5f, ds::Weight::regular));
            g.setColour (t.textLabel);
            g.drawFittedText (pb::tr (c.text), c.area.withTrimmedTop (19.0f).toNearestInt().withSizeKeepingCentre (170, 64),
                              Justification::centredTop, 4, 1.0f);
        }
        for (auto& [r, key] : smallCaptions)
        {
            g.setFont (alu::font (12.0f, ds::Weight::semiBold, false, 0.04f));
            alu::drawEngraved (g, pb::tr (key), r, Justification::centred, t.textLabel, t);
        }
        for (auto& r : groups)
            alu::drawGroupWell (g, r, t);
        for (auto& r : seams)
            alu::drawVerticalSeam (g, r, t);
        for (auto& [r, text] : readouts)
            alu::drawReadout (g, r, text, t);
        for (auto& [r, colour] : tags)
        {
            Path p;
            p.addRoundedRectangle (r, 2.0f);
            DropShadow (colour.withAlpha (0.6f), 6, {}).drawForPath (g, p);
            g.setColour (colour);
            g.fillPath (p);
        }
    }

private:
    struct Cell { Rectangle<float> area; String title, text; };

    void languageChanged() override { for (auto* c : controls) c->updateTexts(); repaint(); }

    pb::ParamControl& add (const String& id, int x, int y, pb::ControlStyle style = {}, int flexW = 112)
    {
        auto* c = controls.add (new pb::ParamControl (processor, id, std::move (style)));
        addAndMakeVisible (*c);
        c->setBounds (x, y, c->getColumnWidth (flexW), c->getRowHeight());
        return *c;
    }

    pb::ParamControl& addMini (const String& id, int colX, int rowTop, int index, pb::ControlStyle style = {}, int colW = 112)
    {
        style.widget = pb::Widget::mini;
        auto* c = controls.add (new pb::ParamControl (processor, id, std::move (style)));
        addAndMakeVisible (*c);
        c->setBounds (colX + m::colPad, rowTop + m::miniTop + m::miniGap + index * (m::miniHeadH + 4 + m::miniTrackH + m::miniGap),
                      colW - 2 * m::colPad, m::miniHeadH + 4 + m::miniTrackH);
        return *c;
    }

    template <typename T>
    T& extra (std::unique_ptr<T> c, Rectangle<int> bounds)
    {
        auto& ref = *c;
        addAndMakeVisible (ref);
        ref.setBounds (bounds);
        extras.push_back (std::move (c));
        return ref;
    }

    void section (const String& key, int x, int y, int w = 600) { sections.push_back ({ Rectangle<float> ((float) x, (float) y, (float) w, 13.0f), key }); }

    //--- Komponentenbogen ---------------------------------------------------------------
    void buildComponents()
    {
        section ("demo.knobStates", 24, 20);
        const char* ids[] = { "k_drive", "k_drive", "k_drive", "k_gain", "k_pan", "k_mix", "k_driveOff" };
        const char* caps[] = { "demo.normal", "demo.hover", "demo.focus", "demo.bipolarMinus", "demo.bipolarPlus", "demo.minimum", "demo.disabled" };
        for (int i = 0; i < 7; ++i)
        {
            const int x = 24 + i * 116;
            add (ids[i], x, 39);
            smallCaptions.push_back ({ Rectangle<float> ((float) x, 39.0f + 118.0f + 4.0f, 112.0f, 16.0f), caps[i] });
        }

        section ("demo.choiceField", 24, 198, 240);
        int x = 24;
        for (auto text : { "Peak", "RMS", "1/16" })
        {
            auto box = std::make_unique<ComboBox>();
            box->addItem (text, 1);
            box->setSelectedId (1, dontSendNotification);
            extra (std::move (box), ds::AluLookAndFeel::boundsForRaised ({ x, 218, 84, m::comboH }));
            x += 94;
        }

        section ("demo.toggles", 337, 198, 300);
        x = 337;
        for (auto id : { "k_mono1", "k_mono2", "k_mono3" })
            x += add (id, x, 192).getWidth() + 6;

        section ("demo.bypass", 636, 198, 200);
        for (int i = 0; i < 2; ++i)
        {
            auto& b = extra (std::make_unique<ds::AluPowerButton> ("Bypass"), ds::AluLookAndFeel::boundsForRaised ({ 636 + i * 128, 220, 32, 32 }));
            b.setToggleState (i == 0, dontSendNotification);
            smallCaptions.push_back ({ Rectangle<float> ((float) (636 + i * 128 + 40), 228.0f, 80.0f, 16.0f), i == 0 ? "demo.effectOn" : "demo.bypassed" });
        }

        section ("demo.display", 24, 333, 300);
        display = std::make_unique<CurveDisplay>();
        addAndMakeVisible (*display);
        display->setBounds (24, 353, 360, 111);

        section ("demo.readoutTag", 408, 333, 300);
        readouts.push_back ({ Rectangle<float> (408.0f, 355.0f, 84.0f, 20.0f), alu::withRealMinus ("-18.0 dB") });
        int tx = 502;
        for (auto c : { ds::AluTheme::aluIndigo(), Colour (0xFFFF6B4A), Colour (0xFF3CC878), Colour (0xFF3FA9FF), Colour (0xFFF5A524), Colour (0xFFE879F9) })
        {
            tags.push_back ({ Rectangle<float> ((float) tx, 355.0f, 4.0f, 20.0f), c });
            tx += 14;
        }
    }

    //--- Funktionsregler ----------------------------------------------------------------
    void buildFunctions()
    {
        section ("demo.functions", 24, 20, 1100);
        const float cellW = (1180.0f - 48.0f - 50.0f) / 6.0f;
        const auto cellX = [cellW] (int i) { return 24.0f + (float) i * (cellW + 10.0f); };
        struct Item { const char* id; const char* title; const char* text; };
        const Item grid[2][6] = {
            { { "f_mix", "demo.f.mix", "demo.f.mix.text" }, { "f_drive", "demo.f.drive", "demo.f.drive.text" },
              { "f_thresh", "demo.f.thresh", "demo.f.thresh.text" }, { "f_spread", "demo.f.spread", "demo.f.spread.text" },
              { "f_output", "demo.f.fader", "demo.f.fader.text" }, { "f_cutoff", "demo.f.freq", "demo.f.freq.text" } },
            { { "f_time", "demo.f.time", "demo.f.time.text" }, { "f_attack", "demo.f.attack", "demo.f.attack.text" },
              { "f_release", "demo.f.release", "demo.f.release.text" }, { "f_hold", "demo.f.hold", "demo.f.hold.text" },
              { "f_rate", "demo.f.rate", "demo.f.rate.text" }, { "f_feedback", "demo.f.feedback", "demo.f.feedback.text" } } };
        for (int r = 0; r < 2; ++r)
            for (int i = 0; i < 6; ++i)
            {
                const int top = 44 + r * 212;
                auto& c = add (grid[r][i].id, 0, top);
                c.setTopLeftPosition (roundToInt (cellX (i) + (cellW - (float) c.getWidth()) * 0.5f), top);
                cells.push_back ({ Rectangle<float> (cellX (i), (float) top + 118.0f + 8.0f, cellW, 90.0f), grid[r][i].title, grid[r][i].text });
            }

        const int top = 438;
        auto& tone = add ("f_tone", 0, top);
        tone.setTopLeftPosition (roundToInt (cellX (0) + (cellW - 112.0f) * 0.5f), top);
        cells.push_back ({ Rectangle<float> (cellX (0), (float) top + 126.0f, cellW, 90.0f), "demo.f.tone", "demo.f.tone.text" });

        // Zeit + Takt: links Sync an (Zeit gedimmt), rechts Sync aus (Takt gedimmt)
        int gx = roundToInt (cellX (1));
        for (int k = 0; k < 2; ++k)
        {
            groups.push_back (Rectangle<float> ((float) gx + 1.0f, (float) top - 4.0f, 232.0f, 126.0f));
            auto& time = add (k == 0 ? "g_time1" : "g_time2", gx + 5, top);
            pb::ControlStyle beat;
            beat.widget = pb::Widget::beat;
            beat.beatShownWhenFree = 7;
            auto& takt = add (k == 0 ? "g_beat1" : "g_beat2", gx + 5 + 112, top, beat);
            takt.setTimePartner (&time);
            gx += 236;
        }
        cells.push_back ({ Rectangle<float> (cellX (1), (float) top + 126.0f, cellW * 3.0f + 20.0f, 90.0f), "demo.f.group", "demo.f.group.text" });
    }

    //--- Neue Reglertypen ---------------------------------------------------------------
    void buildNew()
    {
        section ("demo.newTypes", 24, 20, 1100);
        const int top = 44;
        add ("n_input", 41, top);
        add ("n_output", 109, top);
        cells.push_back ({ Rectangle<float> (24.0f, 170.0f, 170.0f, 90.0f), "demo.n.level", "demo.n.level.text" });
        pb::ControlStyle fader;
        fader.widget = pb::Widget::fader;
        add ("n_gain", 263, top, fader);
        cells.push_back ({ Rectangle<float> (212.0f, 170.0f, 170.0f, 90.0f), "demo.n.gain", "demo.n.gain.text" });
        addMini ("n_knee", 429, top, 0);
        addMini ("n_smooth", 429, top, 1);
        cells.push_back ({ Rectangle<float> (400.0f, 170.0f, 170.0f, 90.0f), "demo.n.mini", "demo.n.mini.text" });
        auto& mode = add ("n_mode", 588, top);
        add ("n_channel", 588 + mode.getWidth(), top);
        cells.push_back ({ Rectangle<float> (588.0f, 170.0f, 180.0f, 90.0f), "demo.n.switch", "demo.n.switch.text" });
    }

    //--- Nachträge (Kit-Lücken 27.11.2026) ----------------------------------------------
    void buildAdditions()
    {
        section ("demo.additions", 24, 20, 1100);
        const int top = 44;
        int x = 24;
        // Pan "C", Bogen vom Anfang (Aus), Int als Rastregler, Länge ohne Uhr, Picker an Float (deutsch H)
        x += add ("x_pan", x, top).getWidth() + 4;
        pb::ControlStyle side;
        side.arcFromStart = true;
        x += add ("x_side", x, top, side).getWidth() + 4;
        x += add ("x_voices", x, top).getWidth() + 4;
        x += add ("x_length", x, top).getWidth() + 4;
        pb::ControlStyle note;
        note.widget = pb::Widget::picker;
        x += add ("x_note", x, top, note).getWidth() + 4;
        // eigene Beschriftung + Tooltip, an APVTS gebunden (ohne pb::Processor), umbindbar
        pb::ControlStyle band;
        band.tooltipKey = "demo.tip.band";
        auto* bandGain = controls.add (new pb::ParamControl (processor.params, "x_bandGain1", band));
        addAndMakeVisible (*bandGain);
        bandGain->setBounds (x, top, 112, 118);
        bandGain->setCaption ("Gain");
        bandGain->rebind ("x_bandGain2");
        x += 116;
        // kompakter Regler (EQ 2)
        pb::ControlStyle compact;
        compact.size = pb::ControlStyle::Size::compact;
        compact.captionKey = "param.cutoff";
        auto& c = add ("x_freq", x, top + 20, compact);
        x += c.getWidth() + 8;
        // kleine Regler (Bass Control 2): Knopf, Fader, flache Taste
        pb::ControlStyle small;
        small.size = pb::ControlStyle::Size::small;
        x += add ("x_freq", x, top, small, 74).getWidth() + 4;
        pb::ControlStyle smallFader = small;
        smallFader.widget = pb::Widget::fader;
        x += add ("x_level", x, top, smallFader).getWidth() + 4;
        pb::ControlStyle smallKey = small;
        smallKey.widget = pb::Widget::flatKey;
        auto& k = add ("x_solo", x, top + 30, smallKey);
        k.setBounds (ds::AluLookAndFeel::boundsForRaised ({ x, top + 30, k.getFixedWidth() - 12, 22 }));

        // zweite Reihe: Meter-Panel, VU mit Vorzeichen, Seitenleiste, Stepper mit Label, helle Varianten, Tasten
        const int top2 = 200;
        auto& meters = extra (std::make_unique<pb::MeterPanel> (std::vector<pb::MeterPanel::Channel> { { "IN", {} }, { "OUT", {} } }),
                              { 24, top2, 96, 170 });
        meters.setLevels (0, -4.0f, -1.5f);
        meters.setLevels (1, -7.5f, -5.0f);
        meters.setLook (lnf.isDark(), lnf.getPluginColour());
        auto& vu = extra (std::make_unique<pb::VuPanel> ("Gain Reduction", pb::VuPanel::Source::vu, std::function<float()>()), { 132, top2, 246, 170 });
        vu.setValue (-4.0f);

        auto& r1 = extra (std::make_unique<pb::SideRow> (processor.params, "x_target", pb::SideRow::Kind::stepper), { 396, top2, 300, 28 });
        auto& r2 = extra (std::make_unique<pb::SideRow> (processor.params, "x_smooth", pb::SideRow::Kind::mini), { 396, top2 + 34, 300, 28 });
        auto& r3 = extra (std::make_unique<pb::SideRow> (processor.params, "x_solo", pb::SideRow::Kind::key), { 396, top2 + 68, 300, 28 });
        ignoreUnused (r1, r2, r3);
        extra (std::make_unique<pb::LabeledChoice> (processor.params, "x_target"), { 396, top2 + 106, 150, 50 });

        auto& lightStepper = extra (std::make_unique<pb::Bound<ds::AluStepper>> (processor.params, "x_target"), { 716, top2, 170, 34 });
        lightStepper.setLight (true);
        lightStepper.setTooltip ("Stepper");
        auto& soft = extra (std::make_unique<pb::Bound<ds::AluKeypad>> (processor.params, "x_target"), { 716, top2 + 44, 300, 32 });
        soft.setSegmentRow (true);
        soft.setSoft (true);
        auto& seg = extra (std::make_unique<pb::Bound<ds::AluKeypad>> (processor.params, "x_target"), { 716, top2 + 86, 300, 32 });
        seg.setSegmentRow (true);

        auto& key = extra (std::make_unique<ds::AluKey>(), { 716, top2 + 128, 150, 38 });
        key.setButtonText ("Record");
        key.setLed (true);
        key.setToggleState (true, dontSendNotification);
        key.setIcon (ds::Icon::folder);
        key.setSize (key.getPreferredWidth(), 38);
        auto& textKey = extra (std::make_unique<pb::TextKey> ("demo.learn"), { 900, top2 + 128, 120, 42 });
        textKey.setSize (textKey.idealWidth() + 10, 42);

        // Noten-Panel nur Tonklasse (Tonart), Statuszeile mit Einheiten
        auto keyPanel = std::make_unique<ds::AluNotePanel> (9, 0, 11, pb::tr ("kit.octave"), String(), false);
        keyPanel->noteName = [] (int pc) { return pb::noteName (pc); };
        keyPanel->setPitchClassOnly (true);
        keyPanel->setHighlightedClasses ({ 9, 11, 0, 2, 4, 5, 7 });   // a-Moll
        const auto kp = keyPanel->getBounds();
        extra (std::move (keyPanel), { 24, 400, kp.getWidth(), kp.getHeight() });
        statusDemo = std::make_unique<StatusDisplay>();
        addAndMakeVisible (*statusDemo);
        statusDemo->setBounds (340, 400, 400, 110);
        statusDemo->setLook (lnf.isDark(), lnf.getPluginColour());
    }

    //--- Gemeinsame Anzeigen (PbDisplays.h) und Spot-Bauteile (Runde 3) ---------------------
    void buildDisplays()
    {
        section ("demo.displays", 24, 20, 1100);
        // Verlauf mit drei Linien-Stilen: zusammengefasst (Vintage Limiter), Linien (Leveler), Gate
        std::vector<pb::HistoryDisplay::Frame> frames;
        for (int k = 0; k < pb::HistoryDisplay::numFrames; ++k)
        {
            const float in = -30.0f + 16.0f * std::sin ((float) k * 0.21f) + 6.0f * std::sin ((float) k * 0.53f);
            const float gr = jmax (0.0f, (in + 18.0f) * 0.6f);
            frames.push_back ({ in, in - gr, gr });
        }
        const auto add = [this, &frames] (Rectangle<int> r, pb::HistoryDisplay::Look look, pb::HistoryDisplay::LineLabels labels)
        {
            auto d = std::make_unique<pb::HistoryDisplay> ([] { return pb::HistoryDisplay::Frame(); });
            d->look = look;
            d->lineLabels = labels;
            d->lines.push_back ({ "param.threshold", [] { return -18.0f; }, {} });
            d->lines.push_back ({ "param.ceiling", [] { return -20.0f; }, {}, true });
            d->fill (frames);
            auto& ref = extra (std::move (d), r);
            ref.setLook (lnf.isDark(), lnf.getPluginColour());
        };
        add ({ 24, 44, 370, 170 }, pb::HistoryDisplay::Look::area, pb::HistoryDisplay::LineLabels::merged);
        add ({ 404, 44, 370, 170 }, pb::HistoryDisplay::Look::lines, pb::HistoryDisplay::LineLabels::plain);
        add ({ 784, 44, 370, 170 }, pb::HistoryDisplay::Look::gate, pb::HistoryDisplay::LineLabels::boxed);

        // Frequenzgang: EQ-Fassung (±15 dB, Fläche zur 0) und Filter-Fassung (−36 ... +12, Statuszeile links)
        const auto bell = [] (double hz) { return 9.0 * std::exp (-std::pow (std::log2 (hz / 800.0), 2.0)) - 6.0 * std::exp (-std::pow (std::log2 (hz / 90.0), 2.0)); };
        auto eq = std::make_unique<pb::ResponseDisplay> ([] { return String ("eq"); }, bell, 15.0f, 5.0f,
                                                         [] { return std::vector<double> { 90.0, 800.0 }; });
        extra (std::move (eq), { 24, 232, 560, 170 }).setLook (lnf.isDark(), lnf.getPluginColour());
        const auto lp = [] (double hz) { return -10.0 * std::log10 (1.0 + std::pow (hz / 1200.0, 4.0)); };
        auto filter = std::make_unique<pb::ResponseDisplay> ([] { return String ("lp"); }, lp, -36.0f, 12.0f, 12.0f,
                                                             [] { return pb::tr ("filter.lp") + " · 24 dB/oct · 1.2 kHz"; },
                                                             [] { return std::vector<double> { 1200.0 }; });
        extra (std::move (filter), { 594, 232, 560, 170 }).setLook (lnf.isDark(), lnf.getPluginColour());

        // Spot-Bauteile: Mini-Slider an der Stelle eines Reglers, Auswahl mit Label (Segment-Reihe, Stepper)
        auto& mini = extra (std::make_unique<pb::spot::MiniSpot> (processor, "x_smooth"), { 40, 420, 112, 118 });
        mini.setCaption ("Smooth");
        auto& seg = extra (std::make_unique<pb::spot::ChoiceSpot> (processor, "n_mode", pb::spot::ChoiceSpot::Kind::segment, true),
                           { 170, 420, 150, 118 });
        seg.setSize (jmax (150, seg.getIdealWidth()), 118);
        extra (std::make_unique<pb::spot::ChoiceSpot> (processor, "x_target", pb::spot::ChoiceSpot::Kind::stepper, true),
               { 340, 420, 150, 118 });
        // KeyCell ohne Label (Runde 3 #4) neben einer mit Label: Tasten auf derselben Linie
        extra (std::make_unique<pb::KeyCell> (processor.params, "x_solo", "param.solo"), { 520, 420, 70, 60 });
        extra (std::make_unique<pb::KeyCell> (processor.params, "b_auto"), { 600, 420, 70, 60 });
        segKeyDemo = true;
    }

    bool segKeyDemo = false;

    void paintOverChildren (Graphics& g) override
    {
        if (! segKeyDemo) return;
        // drawSegmentKey für Anzeigen, die Tasten selbst zeichnen
        const auto& t = lnf.theme();
        int x = 700;
        for (auto [text, sel] : { std::pair<const char*, bool> { "Kick", true }, { "808", false } })
        {
            pb::spot::drawSegmentKey (g, Rectangle<float> ((float) x, 446.0f, 64.0f, 26.0f), text, sel, false, t, lnf.getPluginColour());
            x += 70;
        }
    }

    /** Statuszeile in einer Mulde (Großbuchstaben, Einheiten bleiben). */
    struct StatusDisplay : pb::Display
    {
        void paintContent (Graphics& g, Rectangle<float> area, const ds::AluTheme&, Colour) override
        {
            drawStatus (g, area, pb::tr ("demo.status", 6, "440 Hz"));
        }
    };
    std::unique_ptr<StatusDisplay> statusDemo;

    //--- Weitere Bauteile: Tastenfeld, Stepper, Rastregler, Takt, Auswahl-Knopf, flache Tasten, Meter -------------
    void buildParts()
    {
        section ("demo.parts", 24, 20, 1100);
        int x = 24;
        const int top = 44;
        pb::ControlStyle type;
        type.keys = { { "TP", alu::Curve::lowPass }, { "HP", alu::Curve::highPass }, { "BP", alu::Curve::bandPass },
                      { "BS", alu::Curve::notch }, { "GL", alu::Curve::peak }, { "TS", alu::Curve::lowShelf }, { "HS", alu::Curve::highShelf } };
        x += add ("b_type", x, top, type).getWidth() + 8;
        pb::ControlStyle vowel;
        vowel.noReadout = true;
        x += add ("b_vowel", x, top, vowel).getWidth() + 8;
        x += add ("b_key", x, top).getWidth() + 8;
        pb::ControlStyle voices;
        voices.widget = pb::Widget::rast;
        x += add ("b_voices", x, top, voices).getWidth() + 8;
        x += add ("b_steps", x, top).getWidth() + 8;
        pb::ControlStyle note;
        note.widget = pb::Widget::picker;
        note.firstMidiNote = 24;
        note.followParameter = "b_follow";
        x += add ("b_note", x, top, note).getWidth() + 8;
        pb::ControlStyle chord;
        chord.widget = pb::Widget::picker;
        chord.picker = pb::ControlStyle::Picker::chord;
        chord.chordGroups = DemoProcessor::chordGroups();
        x += add ("b_chord", x, top, chord).getWidth() + 8;

        // zweite Reihe: großer Regler, inaktiver Regler, flache LED-Tasten, Meter
        const int top2 = 210;
        pb::ControlStyle big;
        big.knobScale = 1.5f;
        x = 24;
        x += add ("b_decay", x, top2, big).getWidth() + 8;
        x += add ("b_look", x, top2).getWidth() + 16;
        pb::ControlStyle flat;
        flat.widget = pb::Widget::flatKey;
        auto& k1 = add ("b_auto", x, top2 + 30, flat);
        k1.setBounds (ds::AluLookAndFeel::boundsForRaised ({ x, top2 + 30, alu::flatKeyWidth (k1.getParameterId().isEmpty() ? "" : pb::tr ("param.autoMakeup")), m::flatKeyH }));
        auto& k2 = add ("b_truePeak", x, top2 + 70, flat);
        k2.setBounds (ds::AluLookAndFeel::boundsForRaised ({ x, top2 + 70, alu::flatKeyWidth (pb::tr ("param.truePeak")), m::flatKeyH }));
        x += 150;

        // Meter (§6.11): LED-Peak mit Hold, GR mit Hold, VU, Lautheit
        section ("demo.meters", x, top2 - 4, 300);
        auto& peak = extra (std::make_unique<ds::AluLevelMeter>(), { x, top2 + 18, 12, 140 });
        peak.setDb (-1.0f);
        peak.setDb (-9.0f);
        auto& peak2 = extra (std::make_unique<ds::AluLevelMeter>(), { x + 20, top2 + 18, 12, 140 });
        peak2.setDb (-14.0f);
        auto& gr = extra (std::make_unique<ds::AluLevelMeter> (ds::AluLevelMeter::Mode::reduction, -24.0f, 0.0f), { x + 40, top2 + 18, 6, 140 });
        gr.setDb (9.0f);
        gr.setDb (5.0f);
        x += 70;
        auto& vu = extra (std::make_unique<ds::AluVuMeter> ("Gain Reduction"), { x, top2 + 18, 246, 140 });
        vu.setVu (-3.0f);
        x += 256;
        auto& lufs = extra (std::make_unique<ds::AluLoudnessMeter>(), { x, top2 + 18, 240, 140 });
        lufs.setValues (-12.4f, -13.1f, -14.2f, -1.3f);

        // Panels des Auswahl-Knopfs (7g) geöffnet als Vorschau
        auto notePanel = std::make_unique<ds::AluNotePanel> (48, 24, 96, pb::tr ("kit.octave"), pb::tr ("kit.followMidi"), true);
        notePanel->frequencyText = [] (int) { return String ("130.8 Hz"); };
        extra (std::move (notePanel), { 24, 380, 300, 162 });
        auto chordPanel = std::make_unique<ds::AluChordPanel> (DemoProcessor::chordGroups(), 0);
        const auto size = chordPanel->getBounds();
        extra (std::move (chordPanel), { 340, 380 - 0, size.getWidth(), jmin (size.getHeight(), 170) });
    }

    DemoProcessor& processor;
    ds::AluLookAndFeel lnf;
    OwnedArray<pb::ParamControl> controls;
    std::vector<std::unique_ptr<Component>> extras;
    std::unique_ptr<CurveDisplay> display;
    std::vector<std::pair<Rectangle<float>, String>> sections, smallCaptions, readouts;
    std::vector<std::pair<Rectangle<float>, Colour>> tags;
    std::vector<Cell> cells;
    std::vector<Rectangle<float>> groups, seams;
};

//==============================================================================
/** Kopf mit offenem Preset-Menü (§6.9): der Kit-Editor (wie PB Compressor) und das Menü als Vorschau, gezeichnet mit
    denselben LookAndFeel-Funktionen wie das echte Menü (das echte ist ein eigenes Fenster und fehlt im Editor-Bild). */
class HeadEditor : public pb::Editor
{
public:
    explicit HeadEditor (DemoProcessor& p) : pb::Editor (p)
    {
        for (auto* c : getChildren())
            if (auto* bar = dynamic_cast<pb::PresetBar*> (c))
            {
                bar->showOpenState (true);
                field = bar->getBounds().reduced (pb::PresetBar::margin + pb::PresetBar::arrowW + pb::PresetBar::gap, 0);
            }
        addAndMakeVisible (menu);
        menu.setBounds (field.getX() - 4, m::headerH, m::presetMenuW, 4 + 6 * 26 + 9 + 2 * 26 + 4);
    }

private:
    struct MenuPreview : Component
    {
        void paint (Graphics& g) override
        {
            auto* lnf = dynamic_cast<ds::AluLookAndFeel*> (&getLookAndFeel());
            if (lnf == nullptr) return;
            const auto options = alu::ledMenu (PopupMenu::Options());
            lnf->drawPopupMenuBackgroundWithOptions (g, getWidth(), getHeight(), options);
            int y = 4;
            const auto row = [&] (PopupMenu::Item item, int h, bool highlight)
            {
                lnf->drawPopupMenuItemWithOptions (g, { 4, y, getWidth() - 8, h }, highlight, item, options);
                y += h;
            };
            PopupMenu::Item standard (pb::tr ("Standard"));
            standard.isTicked = true;
            row (std::move (standard), 26, false);
            int k = 0;
            for (auto key : { "Drums", "Bass", "Gesang", "Bus", "Kreativ" })
            {
                PopupMenu::Item item (pb::tr (key));
                item.subMenu = std::make_unique<PopupMenu>();
                row (std::move (item), 26, k++ == 1);
            }
            PopupMenu::Item sep;
            sep.isSeparator = true;
            row (std::move (sep), 9, false);
            for (auto [key, svg] : { std::pair<const char*, const char*> { "preset.saveAs", "M4 4h10l2 2v10H4z M7 4v4h6V4 M7 16v-5h6v5" },
                                     { "preset.openFolder", "M3 6h5l2 2h7v8H3z" } })
            {
                PopupMenu::Item item (pb::tr (key));
                auto icon = std::make_unique<DrawablePath>();
                icon->setPath (Drawable::parseSVGPath (svg));
                item.image = std::move (icon);
                row (std::move (item), 26, false);
            }
        }
    };

    MenuPreview menu;
    Rectangle<int> field;
};

AudioProcessorEditor* DemoProcessor::createEditor()
{
    if (sheetName() == "kopf-presets")
        return new HeadEditor (*this);
    if (sheetName() == "kopf-abschnitte" || sheetName() == "plate")
        return new pb::Editor (*this);
    return new SheetEditor (*this);
}

AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new DemoProcessor(); }
