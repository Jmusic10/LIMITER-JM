#include "PluginEditor.h"

namespace
{
    const juce::Colour neon (0xffa414ff), pink (0xffe04bff), violet (0xff5a12e8),
                       text (0xffe8ddf7), line (0xff3b1466), panel (0xff150a24);

    juce::Font font (float height, int style = juce::Font::plain)
    {
        return juce::Font (juce::FontOptions (height, style));
    }

    void glowRect (juce::Graphics& g, juce::Rectangle<float> r, float radius, juce::Colour c, float width)
    {
        for (int i = 4; i > 0; --i)
        {
            g.setColour (c.withMultipliedAlpha (0.07f));
            g.drawRoundedRectangle (r, radius, width + (float) i * 3.0f);
        }
        g.setColour (c);
        g.drawRoundedRectangle (r, radius, width);
    }

    void drawIcon (juce::Graphics& g, int type, juce::Rectangle<float> a)
    {
        const float x = a.getX(), y = a.getY(), s = a.getWidth() / 40.0f;
        auto rect = [&] (float px, float py, float w, float h) { g.fillRoundedRectangle (x + px * s, y + py * s, w * s, h * s, 1.5f * s); };
        auto stroke = [&] (const juce::Path& p, float w) { g.strokePath (p, juce::PathStrokeType (w * s, juce::PathStrokeType::curved, juce::PathStrokeType::rounded), juce::AffineTransform::scale (s).translated (x, y)); };
        juce::Path p;

        switch (type)
        {
            case 0: rect (2, 22, 9, 16); rect (15, 12, 9, 26); rect (28, 3, 9, 35); break;
            case 1: case 2: // guitarra / bajo
                p.addEllipse (3, 21, 18, 16); p.addEllipse (11, 17, 13, 13);
                g.fillPath (p, juce::AffineTransform::scale (s).translated (x, y));
                p.clear(); p.startNewSubPath (16, 24); p.lineTo (35, 5); stroke (p, 4.5f);
                p.clear(); p.startNewSubPath (31, 3); p.lineTo (38, 10); stroke (p, 4.0f); break;
            case 3:
                rect (1, 3, 38, 34);
                g.setColour (panel);
                for (int i = 1; i < 4; ++i) { rect (1 + i * 9.5f - 0.7f, 3, 1.4f, 34); rect (i * 9.5f - 2.0f, 3, 6, 20); }
                break;
            case 4:
                rect (13, 1, 14, 25);
                p.startNewSubPath (7, 18); p.cubicTo (7, 36, 33, 36, 33, 18);
                p.startNewSubPath (20, 32); p.lineTo (20, 39); p.startNewSubPath (13, 39); p.lineTo (27, 39); stroke (p, 3.5f); break;
            case 5:
            {
                const float h[] { 6, 18, 36, 24, 12, 5 };
                for (int i = 0; i < 6; ++i) rect ((float) i * 7.0f, 20 - h[i] / 2, 4, h[i]);
                break;
            }
            case 6: p.addStar ({ 20, 21 }, 5, 8.0f, 20.0f); g.fillPath (p, juce::AffineTransform::scale (s).translated (x, y)); break;
            case 7: // guardar
                p.addRoundedRectangle (4, 4, 32, 32, 4); p.addRectangle (12, 4, 15, 10); p.addRectangle (11, 23, 18, 13); stroke (p, 3.0f); break;
            case 8: // abrir
                p.startNewSubPath (3, 34); p.lineTo (3, 7); p.lineTo (15, 7); p.lineTo (19, 12); p.lineTo (37, 12); p.lineTo (37, 34); p.closeSubPath(); stroke (p, 3.0f); break;
            default: // engranaje
                for (int i = 0; i < 8; ++i)
                {
                    juce::Path tooth;
                    tooth.addRoundedRectangle (16.0f, 1.0f, 8.0f, 10.0f, 2.0f);
                    p.addPath (tooth, juce::AffineTransform::rotation ((float) i * juce::MathConstants<float>::pi / 4.0f, 20, 20));
                }
                g.fillPath (p, juce::AffineTransform::scale (s).translated (x, y));
                p.clear(); p.addEllipse (11, 11, 18, 18); stroke (p, 7.0f); break;
        }
    }
}

LimiterLookAndFeel::LimiterLookAndFeel()
{
    setColour (juce::ComboBox::textColourId, text);
    setColour (juce::PopupMenu::backgroundColourId, panel);
    setColour (juce::PopupMenu::textColourId, text);
    setColour (juce::PopupMenu::highlightedBackgroundColourId, violet);
}

void LimiterLookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos,
                                           float start, float end, juce::Slider&)
{
    const auto c = juce::Rectangle<int> (x, y, w, h).toFloat().getCentre();
    const float radius = 88.0f, angle = start + pos * (end - start);
    auto arc = [&] (float to)
    {
        juce::Path p;
        p.addCentredArc (c.x, c.y, radius, radius, 0.0f, start, to, true);
        return p;
    };
    auto style = [] (float width) { return juce::PathStrokeType (width, juce::PathStrokeType::curved, juce::PathStrokeType::butt); };

    g.setColour (juce::Colour (0xff2a1748));
    g.strokePath (arc (end), style (10.0f));
    for (float extra : { 16.0f, 9.0f, 4.0f })
    {
        g.setColour (neon.withAlpha (0.12f));
        g.strokePath (arc (angle), style (10.0f + extra));
    }
    g.setGradientFill ({ pink, c.x, c.y - radius, violet.brighter (0.3f), c.x - radius, c.y + radius, false });
    g.strokePath (arc (angle), style (10.0f));

    const auto body = juce::Rectangle<float> (144.0f, 144.0f).withCentre (c);
    g.setColour (juce::Colours::black.withAlpha (0.45f));
    g.fillEllipse (body.expanded (6.0f).translated (0.0f, 6.0f));
    g.setGradientFill ({ juce::Colour (0xff47306c), body.getX() + 30, body.getY() + 20,
                         juce::Colour (0xff170c2b), body.getRight(), body.getBottom(), false });
    g.fillEllipse (body);
    g.setColour (juce::Colour (0xff5b3d86));
    g.drawEllipse (body, 1.5f);

    g.setColour (text);
    g.drawLine ({ c.getPointOnCircumference (22.0f, angle), c.getPointOnCircumference (72.0f, angle) }, 9.0f);
}

void LimiterLookAndFeel::drawButtonBackground (juce::Graphics& g, juce::Button& b, const juce::Colour&,
                                               bool over, bool down)
{
    const auto r = b.getLocalBounds().toFloat().reduced (8.0f);
    const bool on = b.getToggleState();
    g.setColour (on ? juce::Colour (0xff5b0fb8) : juce::Colour (over || down ? 0xff2b1648 : 0xff1b0e30));
    g.fillRoundedRectangle (r, 14.0f);
    if (on) glowRect (g, r, 14.0f, neon, 2.5f);
    else { g.setColour (line); g.drawRoundedRectangle (r, 14.0f, 2.0f); }
}

void LimiterLookAndFeel::drawButtonText (juce::Graphics& g, juce::TextButton& b, bool, bool)
{
    const int icon = b.getProperties()["icon"];
    auto r = b.getLocalBounds().toFloat().reduced (8.0f);
    g.setColour (b.getToggleState() ? juce::Colours::white : text);

    if (b.getButtonText().isEmpty())
        return drawIcon (g, icon, r.withSizeKeepingCentre (44.0f, 44.0f));

    const auto f = font (28.0f, b.getToggleState() ? juce::Font::bold : juce::Font::plain);
    const float textWidth = juce::GlyphArrangement::getStringWidth (f, b.getButtonText());
    auto content = r.withSizeKeepingCentre (juce::jmin (r.getWidth() - 8.0f, textWidth + 52.0f), 38.0f);
    drawIcon (g, icon, content.removeFromLeft (38.0f));
    content.removeFromLeft (12.0f);
    g.setColour (b.getToggleState() ? juce::Colours::white : text);
    g.setFont (f);
    g.drawFittedText (b.getButtonText(), content.toNearestInt(), juce::Justification::centredLeft, 1, 0.8f);
}

void LimiterLookAndFeel::drawToggleButton (juce::Graphics& g, juce::ToggleButton& b, bool, bool)
{
    const bool on = b.getToggleState();
    const auto r = b.getLocalBounds().toFloat().reduced (6.0f);
    g.setColour (juce::Colour (0xff1b0b33));
    g.fillRoundedRectangle (r, r.getHeight() / 2);
    glowRect (g, r, r.getHeight() / 2, on ? juce::Colour (0xff7a18d8) : line, 2.5f);

    const auto dot = juce::Rectangle<float> (48.0f, 48.0f).withCentre ({ on ? r.getRight() - 34 : r.getX() + 34, r.getCentreY() });
    if (on) glowRect (g, dot, 24.0f, pink.withAlpha (0.7f), 2.0f);
    g.setColour (on ? pink : juce::Colour (0xff65557d));
    g.fillEllipse (dot);
    g.setColour (on ? pink : text);
    g.setFont (font (34.0f, juce::Font::bold));
    g.drawText (on ? "ON" : "OFF", r.withTrimmedLeft (on ? 0.0f : 60.0f).withTrimmedRight (on ? 60.0f : 0.0f),
                juce::Justification::centred);
}

void LimiterLookAndFeel::drawComboBox (juce::Graphics& g, int w, int h, bool, int, int, int, int, juce::ComboBox&)
{
    const auto r = juce::Rectangle<int> (w, h).toFloat().reduced (3.0f);
    g.setColour (juce::Colour (0xff160b29));
    g.fillRoundedRectangle (r, 18.0f);
    g.setColour (juce::Colour (0xff4f1a8a));
    g.drawRoundedRectangle (r, 18.0f, 2.5f);
    juce::Path p;
    const float x = (float) w - 40.0f, y = (float) h * 0.5f;
    p.startNewSubPath (x - 11, y - 5); p.lineTo (x, y + 7); p.lineTo (x + 11, y - 5);
    g.setColour (text);
    g.strokePath (p, juce::PathStrokeType (4.0f));
}

void LimiterLookAndFeel::drawComboBoxTextWhenNothingSelected (juce::Graphics& g, juce::ComboBox& box, juce::Label& label)
{
    g.setColour (text);
    g.setFont (getComboBoxFont (box));
    g.drawText (box.getTextWhenNothingSelected(), label.getBounds().reduced (5, 0), juce::Justification::centredLeft);
}

juce::Font LimiterLookAndFeel::getComboBoxFont (juce::ComboBox&) { return font (34.0f); }

void LimiterLookAndFeel::positionComboBoxText (juce::ComboBox& box, juce::Label& label)
{
    label.setBounds (18, 1, box.getWidth() - 80, box.getHeight() - 2);
    label.setFont (getComboBoxFont (box));
}

Canvas::Canvas (LimiterJMProcessor& p) : processor (p)
{
    const char* ids[] { "gain", "ceiling", "release", "lookahead" };
    const int centres[] { 547, 819, 1093, 1364 };
    for (int i = 0; i < 4; ++i)
    {
        auto& k = knobs[i];
        k.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
        k.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
        k.setRotaryParameters (juce::MathConstants<float>::pi * 1.25f, juce::MathConstants<float>::pi * 2.75f, true);
        k.setBounds (centres[i] - 100, 479, 200, 200);
        addAndMakeVisible (k);
        knobAttach[i] = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (p.apvts, ids[i], k);
        k.setDoubleClickReturnValue (true, p.apvts.getParameter (ids[i])->convertFrom0to1 (p.apvts.getParameter (ids[i])->getDefaultValue()));
        k.onValueChange = [this] { repaint (430, 400, 1070, 70); };
    }

    const int xs[] { 53, 262, 462, 665, 861, 1059, 1277 }, ws[] { 209, 201, 204, 198, 200, 219, 212 };
    for (int i = 0; i < numPresets; ++i)
    {
        auto& b = presetButtons[i];
        b.setButtonText (factoryPresets[i].name);
        b.getProperties().set ("icon", i);
        b.setBounds (xs[i], 201, ws[i], 88);
        b.onClick = [this, i] { choosePreset (i); };
        addAndMakeVisible (b);
        presetBox.addItem (factoryPresets[i].name, i + 1);
    }

    juce::TextButton* tools[] { &save, &open, &settings };
    const int toolX[] { 1160, 1271, 1383 };
    for (int i = 0; i < 3; ++i)
    {
        tools[i]->getProperties().set ("icon", 7 + i);
        tools[i]->setBounds (toolX[i], 66, 100, 92);
        addAndMakeVisible (*tools[i]);
    }
    save.setTooltip ("Guardar preset");
    open.setTooltip ("Abrir preset");
    save.onClick = [this] { savePreset(); };
    open.onClick = [this] { openPreset(); };
    settings.onClick = [this] { showSettings(); };

    presetBox.setTextWhenNothingSelected ("Presets");
    presetBox.setColour (juce::ComboBox::textColourId, text);
    presetBox.setBounds (806, 72, 330, 80);
    presetBox.onChange = [this] { if (presetBox.getSelectedId() > 0) choosePreset (presetBox.getSelectedId() - 1); };
    addAndMakeVisible (presetBox);

    modeBox.addItem ("Transparent", 1); // único modo: no es parámetro automatizable
    modeBox.setSelectedId (1, juce::dontSendNotification);
    modeBox.setBounds (513, 785, 305, 72);
    addAndMakeVisible (modeBox);

    knee.setBounds (1055, 787, 182, 74);
    addAndMakeVisible (knee);
    kneeAttach = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (p.apvts, "softknee", knee);

    startTimerHz (30);
    timerCallback();
}

Canvas::~Canvas() { stopTimer(); }

void Canvas::choosePreset (int index)
{
    processor.setCurrentProgram (index);
    processor.updateHostDisplay (juce::AudioProcessor::ChangeDetails().withProgramChanged (true));
    shownPreset = -2;
    timerCallback();
}

void Canvas::timerCallback()
{
    for (int i = 0; i < 4; ++i)
    {
        const float db = juce::Decibels::gainToDecibels (processor.meters[i].exchange (0.0f), -100.0f);
        levels[i] = juce::jmax (db, levels[i] - 1.2f); // caída ~36 dB/s
    }
    repaint (125, 395, 240, 440);

    const int preset = processor.currentPreset.load();
    if (preset != shownPreset)
    {
        shownPreset = preset;
        for (int i = 0; i < numPresets; ++i)
            presetButtons[i].setToggleState (i == preset, juce::dontSendNotification);
        presetBox.setSelectedId (0, juce::dontSendNotification);
    }

    const char* ids[] { "gain", "ceiling", "release", "lookahead" };
    for (int i = 0; i < 4; ++i)
    {
        auto* param = processor.apvts.getParameter (ids[i]);
        const auto value = param->getCurrentValueAsText() + " " + param->getLabel();
        if (value != values[i]) { values[i] = value; repaint (430, 400, 1070, 70); }
    }
}

void Canvas::savePreset()
{
    chooser = std::make_unique<juce::FileChooser> ("Guardar preset",
        juce::File::getSpecialLocation (juce::File::userDocumentsDirectory).getChildFile ("MiPreset.ljm"), "*.ljm");
    chooser->launchAsync (juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles
                              | juce::FileBrowserComponent::warnAboutOverwriting,
        [this] (const juce::FileChooser& fc)
        {
            const auto file = fc.getResult();
            if (file == juce::File()) return;
            if (! processor.createStateXml()->writeTo (file.withFileExtension ("ljm")))
                juce::AlertWindow::showAsync (juce::MessageBoxOptions().withTitle ("Limiter JM")
                    .withMessage ("No se pudo guardar el preset.").withButton ("OK")
                    .withAssociatedComponent (this), nullptr);
        });
}

void Canvas::openPreset()
{
    chooser = std::make_unique<juce::FileChooser> ("Abrir preset",
        juce::File::getSpecialLocation (juce::File::userDocumentsDirectory), "*.ljm");
    chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
        [this] (const juce::FileChooser& fc)
        {
            const auto file = fc.getResult();
            if (file == juce::File()) return;
            const int scale = processor.uiScale.load();
            const auto xml = juce::parseXML (file);
            const bool ok = xml != nullptr && processor.restoreStateXml (*xml);
            processor.uiScale = scale;
            if (ok) processor.currentPreset = -1;
            else juce::AlertWindow::showAsync (juce::MessageBoxOptions().withTitle ("Limiter JM")
                     .withMessage (juce::String::fromUTF8 ("El archivo no es un preset válido."))
                     .withButton ("OK").withAssociatedComponent (this), nullptr);
        });
}

void Canvas::showSettings()
{
    juce::PopupMenu menu;
    menu.addSectionHeader (juce::String::fromUTF8 ("Tamaño"));
    for (int s : { 100, 125, 150 })
        menu.addItem (s, juce::String (s) + " %", true, processor.uiScale.load() == s);
    menu.addSeparator();
    menu.addItem (1, "Restablecer (Default)");
    menu.addItem (2, "Acerca de: Limiter JM 1.0.0", false);
    menu.setLookAndFeel (&getLookAndFeel());
    juce::Component::SafePointer<Canvas> safe (this);
    menu.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (settings), [safe] (int result)
    {
        if (safe == nullptr || result == 0) return;
        if (result == 1) return safe->choosePreset (defaultPreset);
        safe->processor.uiScale = result;
        if (safe->onScaleChanged) safe->onScaleChanged();
    });
}

void Canvas::paint (juce::Graphics& g)
{
    using J = juce::Justification;
    g.fillAll (juce::Colour (0xff160a26));
    const juce::Rectangle<float> frame (23, 31, 1489, 955);
    g.setGradientFill ({ juce::Colour (0xff0d0618), 0, 30, juce::Colour (0xff1c0b33), 0, 990, false });
    g.fillRoundedRectangle (frame, 32.0f);

    g.setGradientFill ({ juce::Colour (0xff25104a), 850, 600, juce::Colour (0xff0e0719), 100, 340, true });
    g.fillRect (26, 302, 1483, 581);
    g.setGradientFill ({ neon.withAlpha (0.0f), 0, 835, neon.withAlpha (0.2f), 0, 883, false });
    g.fillRect (26, 835, 1483, 48);
    g.setColour (line);
    g.fillRect (26, 300, 1483, 3);
    g.fillRect (26, 882, 1483, 3);
    g.fillRect (413, 316, 2, 564);
    glowRect (g, frame, 32.0f, juce::Colour (0xff8a22e0), 3.0f);

    // Logo y título
    const float bars[] { 26, 62, 104, 70, 38, 18 };
    for (int i = 0; i < 6; ++i)
    {
        juce::Rectangle<float> bar (86.0f + (float) i * 19.0f, 118.0f - bars[i] / 2, 11.0f, bars[i]);
        glowRect (g, bar, 5.5f, neon.withAlpha (0.5f), 1.0f);
        g.setColour (i < 3 ? pink : neon);
        g.fillRoundedRectangle (bar, 5.5f);
    }
    const auto titleFont = font (90.0f, juce::Font::bold | juce::Font::italic);
    auto title = [&] (const juce::String& s, int x, int width)
    {
        juce::GlyphArrangement ga;
        ga.addLineOfText (titleFont, s, 0.0f, 0.0f);
        juce::Path p;
        ga.createPath (p);
        const auto b = p.getBounds();
        g.fillPath (p, juce::AffineTransform::translation (-b.getX(), -b.getY())
                           .scaled ((float) width / b.getWidth(), 66.0f / b.getHeight())
                           .translated ((float) x, 72.0f));
    };
    g.setColour (text);
    title ("Limiter", 232, 286);
    g.setColour (neon);
    title ("JM", 548, 142);
    g.setColour (text.withAlpha (0.85f));
    g.setFont (font (25.0f).withExtraKerningFactor (0.17f));
    g.drawFittedText (juce::String::fromUTF8 ("PRECISION · CONTROL · LOUDNESS"), 229, 147, 520, 30, J::centredLeft, 1);

    // Controles
    g.setColour (text);
    const char* names[] { "Gain", "Ceiling", "Release", "Lookahead" };
    const char* lows[] { "-24", "-3", "10", "0" };
    const char* highs[] { "+24", "0", "500", "5" };
    const int centres[] { 547, 819, 1093, 1364 };
    for (int i = 0; i < 4; ++i)
    {
        const int c = centres[i];
        g.setColour (text);
        g.setFont (font (34.0f));
        g.drawText (names[i], c - 130, 353, 260, 42, J::centred);
        const juce::Rectangle<float> box ((float) c - 84, 408, 168, 55);
        g.setColour (juce::Colour (0xff210d40));
        g.fillRoundedRectangle (box, 25.0f);
        g.setColour (juce::Colour (0xff5a1c9c));
        g.drawRoundedRectangle (box, 25.0f, 2.5f);
        g.setColour (text);
        g.setFont (font (35.0f, juce::Font::bold));
        g.drawText (values[i], box, J::centred);
        g.setFont (font (31.0f));
        g.drawText (lows[i], c - 102, 660, 80, 36, J::centred);
        g.drawText (highs[i], c + 34, 660, 80, 36, J::centred);
    }
    g.setFont (font (32.0f));
    g.drawText ("Mode", 561, 744, 200, 42, J::centred);
    g.drawText ("Soft Knee", 1045, 744, 200, 42, J::centred);

    // Medidores: 0 dB arriba (y=408), -6 dB cada 59 px
    g.setFont (font (34.0f));
    g.drawText ("IN", 120, 338, 80, 42, J::centred);
    g.drawText ("OUT", 260, 338, 100, 42, J::centred);
    g.setFont (font (27.0f));
    for (int i = 0; i <= 6; ++i)
    {
        const int y = 408 + juce::roundToInt ((float) i * 59.0f);
        g.setColour (text);
        g.drawText (juce::String (-6 * i), 40, y - 17, 54, 34, J::centredRight);
        g.setColour (line);
        g.fillRect (103, y - 1, 13, 2);
    }
    const int meterX[] { 133, 177, 272, 317 };
    for (int m = 0; m < 4; ++m)
    {
        const float x = (float) meterX[m];
        g.setColour (juce::Colour (0xff160a2c));
        g.fillRect (x, 400.0f, 31.0f, 426.0f);
        g.setColour (line);
        g.drawRect (x, 400.0f, 31.0f, 426.0f, 2.0f);
        const float top = 408.0f - levels[m] * (59.0f / 6.0f);
        for (float y = 808.0f; y >= 408.0f; y -= 17.5f)
        {
            if (y + 7.0f < top) break;
            g.setColour (violet.interpolatedWith (pink, (808.0f - y) / 320.0f));
            g.fillRect (x + 2, y, 27.0f, 15.0f);
        }
    }

    // Pie
    for (int side = 0; side < 2; ++side)
    {
        const float x0 = side == 0 ? 80.0f : 1008.0f, pulse = side == 0 ? 237.0f : 1228.0f;
        juce::Path p;
        p.startNewSubPath (x0, 937);
        p.lineTo (pulse, 937); p.lineTo (pulse + 8, 931); p.lineTo (pulse + 16, 946); p.lineTo (pulse + 25, 917);
        p.lineTo (pulse + 34, 956); p.lineTo (pulse + 43, 928); p.lineTo (pulse + 52, 942); p.lineTo (pulse + 63, 937);
        p.lineTo (x0 + 452, 937);
        juce::ColourGradient fade (neon.withAlpha (side == 0 ? 0.0f : 1.0f), x0, 0,
                                   neon.withAlpha (side == 0 ? 1.0f : 0.0f), x0 + 452, 0, false);
        fade.addColour (side == 0 ? 0.3 : 0.7, neon);
        g.setGradientFill (fade);
        g.strokePath (p, juce::PathStrokeType (3.5f));
    }
    g.setColour (text);
    auto script = font (45.0f, juce::Font::italic);
    script.setTypefaceName ("Segoe Script");
    g.setFont (script);
    g.drawFittedText ("By Jezoar Martinez", 545, 908, 450, 60, J::centred, 1);
}

LimiterJMEditor::LimiterJMEditor (LimiterJMProcessor& p)
    : AudioProcessorEditor (p), processor (p), canvas (p)
{
    setLookAndFeel (&look);
    canvas.setSize (1536, 1024);
    addAndMakeVisible (canvas);
    canvas.onScaleChanged = [this] { setSize (760 * processor.uiScale / 100, 490 * processor.uiScale / 100); };
    setResizable (true, true);
    setResizeLimits (760, 490, 1140, 735);
    getConstrainer()->setFixedAspectRatio (760.0 / 490.0);
    canvas.onScaleChanged();
}

LimiterJMEditor::~LimiterJMEditor() { setLookAndFeel (nullptr); }

void LimiterJMEditor::resized()
{
    canvas.setTransform (juce::AffineTransform::translation (-22.0f, -28.5f)
                             .scaled ((float) getWidth() / 1490.0f));
}
