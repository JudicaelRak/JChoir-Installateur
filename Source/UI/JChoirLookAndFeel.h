// JChoir - par J'Cael Rk : theme sombre "studio" (panneaux de verre, halos, graduations, couleurs par voix)
#pragma once
#include <juce_audio_utils/juce_audio_utils.h>

namespace jchoir::ui
{
namespace col
{
    inline const juce::Colour bg0 { 0xff07080c }, bg1 { 0xff0f1119 }, panel { 0xff12151e }, panelHi { 0xff1b2030 },
                              stroke { 0xff262b3b }, text { 0xffeceff6 }, dim { 0xff8a92a6 },
                              accent { 0xff8f73ff }, accent2 { 0xff36e2c5 }, pink { 0xffff6cc4 };
}

// une couleur par partie du choeur : la meme dans le mixeur, les vumetres et l'affichage du choeur
inline juce::Colour layerColour (int i)
{
    static const juce::uint32 c[7] = { 0xff36e2c5, 0xff5b8cff, 0xff7a6cff, 0xff9d7cff, 0xffc77cff, 0xffff6cc4, 0xffffa07a };
    return juce::Colour (c[juce::jlimit (0, 6, i)]);
}

inline juce::Font font (float height, bool bold = false)
{
    return juce::Font (juce::FontOptions (height, bold ? juce::Font::bold : juce::Font::plain));
}

// couleur d'un composant (memorisee dans ses proprietes)
inline void tint (juce::Component& c, juce::Colour k) { c.getProperties().set ("colour", (int) k.getARGB()); }
inline bool hasTint (const juce::Component& c) { return c.getProperties().contains ("colour"); }
inline juce::Colour tintOf (const juce::Component& c, juce::Colour fallback)
{
    return hasTint (c) ? juce::Colour ((juce::uint32) (int) c.getProperties()["colour"]) : fallback;
}
inline void setBipolar (juce::Component& c) { c.getProperties().set ("bipolar", true); }

// panneau de verre avec un titre
inline void paintPanel (juce::Graphics& g, juce::Rectangle<int> r, const juce::String& title, juce::Colour accent = col::accent)
{
    const auto f = r.toFloat();
    g.setGradientFill (juce::ColourGradient (col::panelHi.withAlpha (0.95f), f.getX(), f.getY(), col::panel.withAlpha (0.97f), f.getX(), f.getBottom(), false));
    g.fillRoundedRectangle (f, 14.0f);
    g.setGradientFill (juce::ColourGradient (accent.withAlpha (0.09f), f.getX() + 60.0f, f.getY(), accent.withAlpha (0.0f), f.getX() + 60.0f, f.getY() + 110.0f, true));
    g.fillRoundedRectangle (f, 14.0f);
    g.setColour (col::stroke);
    g.drawRoundedRectangle (f.reduced (0.5f), 14.0f, 1.0f);
    g.setColour (juce::Colours::white.withAlpha (0.05f));
    g.drawLine (f.getX() + 16.0f, f.getY() + 1.5f, f.getRight() - 16.0f, f.getY() + 1.5f, 1.0f);
    g.setColour (accent.withAlpha (0.25f));
    g.fillEllipse (f.getX() + 13.0f, f.getY() + 11.0f, 12.0f, 12.0f);
    g.setColour (accent);
    g.fillEllipse (f.getX() + 16.0f, f.getY() + 14.0f, 6.0f, 6.0f);
    g.setColour (col::dim);
    g.setFont (font (11.0f, true));
    g.drawText (title, r.getX() + 30, r.getY() + 8, 300, 18, juce::Justification::centredLeft);
}

class LookAndFeel : public juce::LookAndFeel_V4
{
public:
    LookAndFeel()
    {
        setColour (juce::Slider::textBoxTextColourId, col::text);
        setColour (juce::Slider::textBoxBackgroundColourId, juce::Colours::transparentBlack);
        setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
        setColour (juce::Slider::textBoxHighlightColourId, col::accent.withAlpha (0.4f));
        setColour (juce::Label::textColourId, col::dim);
        setColour (juce::ComboBox::textColourId, col::text);
        setColour (juce::ComboBox::backgroundColourId, col::panel);
        setColour (juce::PopupMenu::backgroundColourId, col::bg1);
        setColour (juce::PopupMenu::textColourId, col::text);
        setColour (juce::PopupMenu::highlightedBackgroundColourId, col::accent.withAlpha (0.35f));
        setColour (juce::PopupMenu::highlightedTextColourId, col::text);
        setColour (juce::TooltipWindow::backgroundColourId, col::bg1);
        setColour (juce::TooltipWindow::textColourId, col::text);
        setColour (juce::TooltipWindow::outlineColourId, col::accent.withAlpha (0.5f));
        setColour (juce::TextEditor::backgroundColourId, col::panel);
        setColour (juce::TextEditor::textColourId, col::text);
        setColour (juce::TextEditor::highlightColourId, col::accent.withAlpha (0.4f));
        setColour (juce::CaretComponent::caretColourId, col::accent2);
    }

    juce::Font getLabelFont (juce::Label&) override        { return font (12.0f); }
    juce::Font getComboBoxFont (juce::ComboBox&) override  { return font (13.0f); }
    juce::Font getPopupMenuFont() override                 { return font (13.0f); }

    //------------------------------------------------------------------ potentiometre
    void drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos,
                           float startAngle, float endAngle, juce::Slider& s) override
    {
        const bool hot = s.isMouseOverOrDragging();
        const auto cA = tintOf (s, col::accent);
        const auto cB = hasTint (s) ? cA.brighter (0.35f) : col::accent2;
        const bool bipolar = (bool) s.getProperties()["bipolar"];

        const auto bounds = juce::Rectangle<float> ((float) x, (float) y, (float) w, (float) h).reduced (4.0f);
        const float radius = juce::jmin (bounds.getWidth(), bounds.getHeight()) * 0.5f;
        const auto c = bounds.getCentre();
        const float angle = startAngle + pos * (endAngle - startAngle);
        const float arcR = radius - 7.5f;
        const float thick = juce::jlimit (2.5f, 4.0f, radius * 0.11f);

        if (radius > 20.0f)                                                   // graduations
        {
            g.setColour (col::dim.withAlpha (0.35f));
            for (int i = 0; i <= 10; ++i)
            {
                const float a = startAngle + (endAngle - startAngle) * (float) i / 10.0f;
                const auto p1 = c.getPointOnCircumference (radius - 0.5f, a), p2 = c.getPointOnCircumference (radius - (i % 5 == 0 ? 4.5f : 3.0f), a);
                g.drawLine (p1.x, p1.y, p2.x, p2.y, i % 5 == 0 ? 1.4f : 1.0f);
            }
        }

        const juce::PathStrokeType thin (thick, juce::PathStrokeType::curved, juce::PathStrokeType::rounded);
        juce::Path track;
        track.addCentredArc (c.x, c.y, arcR, arcR, 0.0f, startAngle, endAngle, true);
        g.setColour (col::stroke);
        g.strokePath (track, thin);

        const float fromAngle = bipolar ? startAngle + 0.5f * (endAngle - startAngle) : startAngle;
        if (std::abs (angle - fromAngle) > 0.01f)
        {
            juce::Path value;
            value.addCentredArc (c.x, c.y, arcR, arcR, 0.0f, juce::jmin (fromAngle, angle), juce::jmax (fromAngle, angle), true);
            g.setColour (cA.withAlpha (hot ? 0.34f : 0.18f));                                   // halo
            g.strokePath (value, juce::PathStrokeType (thick + (hot ? 7.0f : 5.0f), juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
            g.setGradientFill (juce::ColourGradient (cA, bounds.getX(), bounds.getBottom(), cB, bounds.getRight(), bounds.getY(), false));
            g.strokePath (value, thin);
        }

        const float bodyR = arcR - thick - 2.5f;
        if (hot) { g.setColour (cA.withAlpha (0.10f)); g.fillEllipse (c.x - bodyR - 4.0f, c.y - bodyR - 4.0f, (bodyR + 4.0f) * 2.0f, (bodyR + 4.0f) * 2.0f); }
        g.setGradientFill (juce::ColourGradient (col::panelHi.brighter (0.15f), c.x, c.y - bodyR, col::bg1, c.x, c.y + bodyR, false));
        g.fillEllipse (c.x - bodyR, c.y - bodyR, bodyR * 2.0f, bodyR * 2.0f);
        g.setColour (hot ? cA.withAlpha (0.8f) : col::stroke.brighter (0.2f));
        g.drawEllipse (c.x - bodyR, c.y - bodyR, bodyR * 2.0f, bodyR * 2.0f, 1.0f);

        const auto p1 = c.getPointOnCircumference (bodyR * 0.30f, angle), p2 = c.getPointOnCircumference (bodyR * 0.86f, angle);
        g.setColour (col::text);
        g.drawLine (p1.x, p1.y, p2.x, p2.y, 2.4f);
    }

    //------------------------------------------------------------------ fader vertical (graduations en dB)
    void drawLinearSlider (juce::Graphics& g, int x, int y, int w, int h, float sliderPos, float minPos, float maxPos,
                           const juce::Slider::SliderStyle style, juce::Slider& s) override
    {
        if (style != juce::Slider::LinearVertical) { juce::LookAndFeel_V4::drawLinearSlider (g, x, y, w, h, sliderPos, minPos, maxPos, style, s); return; }

        const bool hot = s.isMouseOverOrDragging();
        const auto cA = tintOf (s, col::accent);
        const float cx = (float) x + (float) w * 0.5f;
        const float top = (float) y + 8.0f, bottom = (float) y + (float) h - 8.0f;
        const juce::Rectangle<float> groove (cx - 3.0f, top, 6.0f, bottom - top);

        g.setColour (col::dim.withAlpha (0.45f));                                           // graduations : +6, 0, -6, -12, -24, -48 dB
        static const float marks[] = { 6.0f, 0.0f, -6.0f, -12.0f, -24.0f, -48.0f };
        for (float db : marks)
        {
            const float yy = bottom - (float) s.valueToProportionOfLength (db) * (bottom - top);
            g.drawLine (cx + 9.0f, yy, cx + 14.0f, yy, db == 0.0f ? 1.6f : 1.0f);
        }

        g.setColour (col::stroke);
        g.fillRoundedRectangle (groove, 3.0f);
        const auto fill = groove.withTop (juce::jlimit (top, bottom, sliderPos));
        g.setColour (cA.withAlpha (hot ? 0.30f : 0.16f));
        g.fillRoundedRectangle (fill.expanded (3.0f, 0.0f), 5.0f);
        g.setGradientFill (juce::ColourGradient (cA.brighter (0.3f), 0.0f, groove.getY(), cA.darker (0.2f), 0.0f, groove.getBottom(), false));
        g.fillRoundedRectangle (fill, 3.0f);

        const juce::Rectangle<float> thumb (cx - 17.0f, sliderPos - 8.0f, 34.0f, 16.0f);
        g.setGradientFill (juce::ColourGradient (col::panelHi.brighter (0.25f), 0.0f, thumb.getY(), col::bg1, 0.0f, thumb.getBottom(), false));
        g.fillRoundedRectangle (thumb, 5.0f);
        g.setColour (hot ? cA : col::dim);
        g.drawRoundedRectangle (thumb, 5.0f, 1.0f);
        g.setColour (col::text);
        g.fillRect (cx - 11.0f, sliderPos - 0.75f, 22.0f, 1.5f);
    }

    //------------------------------------------------------------------ boutons
    void drawButtonBackground (juce::Graphics& g, juce::Button& b, const juce::Colour&, bool highlighted, bool down) override
    {
        const auto r = b.getLocalBounds().toFloat().reduced (1.0f);
        const auto c = tintOf (b, col::accent);
        g.setGradientFill (juce::ColourGradient ((down ? c.withAlpha (0.35f) : (highlighted ? col::panelHi.brighter (0.1f) : col::panelHi)), 0.0f, r.getY(),
                                                 col::panel, 0.0f, r.getBottom(), false));
        g.fillRoundedRectangle (r, 8.0f);
        g.setColour (highlighted ? c : col::stroke);
        g.drawRoundedRectangle (r, 8.0f, 1.2f);
    }

    void drawButtonText (juce::Graphics& g, juce::TextButton& b, bool, bool) override
    {
        g.setColour (col::text);
        g.setFont (font (11.0f, true));
        g.drawText (b.getButtonText(), b.getLocalBounds(), juce::Justification::centred);
    }

    void drawToggleButton (juce::Graphics& g, juce::ToggleButton& b, bool highlighted, bool) override
    {
        const auto r = b.getLocalBounds().toFloat().reduced (1.0f);
        const bool on = b.getToggleState();
        const auto c = tintOf (b, col::accent);
        if (on) { g.setColour (c.withAlpha (0.16f)); g.fillRoundedRectangle (r.expanded (1.5f), 9.0f); }
        g.setGradientFill (juce::ColourGradient (on ? c.withAlpha (0.28f) : (highlighted ? col::panelHi.brighter (0.1f) : col::panelHi), 0.0f, r.getY(),
                                                 on ? c.withAlpha (0.10f) : col::panel, 0.0f, r.getBottom(), false));
        g.fillRoundedRectangle (r, 8.0f);
        g.setColour (on ? c : (highlighted ? col::dim : col::stroke));
        g.drawRoundedRectangle (r, 8.0f, 1.2f);

        const bool small = r.getWidth() < 34.0f;
        if (! small)                                                                         // DEL
        {
            const float d = 7.0f, lx = r.getX() + 9.0f, ly = r.getCentreY() - d * 0.5f;
            if (on) { g.setColour (c.withAlpha (0.35f)); g.fillEllipse (lx - 3.0f, ly - 3.0f, d + 6.0f, d + 6.0f); }
            g.setColour (on ? c : col::stroke.brighter (0.3f));
            g.fillEllipse (lx, ly, d, d);
        }
        g.setColour (on ? col::text : col::dim);
        const float fs = (float) b.getProperties().getWithDefault ("fontSize", small ? 11.0f : 11.5f);
        g.setFont (font (fs, true));
        const auto textArea = (small ? r : r.withTrimmedLeft (18.0f)).toNearestInt();
        g.drawFittedText (b.getButtonText(), textArea, juce::Justification::centred, 1, 0.55f);     // le texte se resserre plutot que d'etre coupe
    }

    void drawComboBox (juce::Graphics& g, int w, int h, bool, int, int, int, int, juce::ComboBox& box) override
    {
        const auto r = juce::Rectangle<float> (0.0f, 0.0f, (float) w, (float) h).reduced (1.0f);
        const bool hot = box.isMouseOver (true);
        g.setGradientFill (juce::ColourGradient (hot ? col::panelHi.brighter (0.1f) : col::panelHi, 0.0f, r.getY(), col::panel, 0.0f, r.getBottom(), false));
        g.fillRoundedRectangle (r, 8.0f);
        g.setColour (hot ? col::accent.withAlpha (0.8f) : col::stroke);
        g.drawRoundedRectangle (r, 8.0f, 1.2f);
        juce::Path arrow;
        const float cx = (float) w - 16.0f, cy = (float) h * 0.5f;
        arrow.addTriangle (cx - 4.0f, cy - 2.0f, cx + 4.0f, cy - 2.0f, cx, cy + 3.0f);
        g.setColour (hot ? col::accent : col::dim);
        g.fillPath (arrow);
    }

    void positionComboBoxText (juce::ComboBox& box, juce::Label& label) override
    {
        label.setBounds (10, 1, box.getWidth() - 30, box.getHeight() - 2);
        label.setFont (getComboBoxFont (box));
    }
};
} // namespace jchoir::ui
