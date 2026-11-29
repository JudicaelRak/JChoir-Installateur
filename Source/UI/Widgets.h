// JChoir - par J'Cael Rk : composants animes (note chantee, vumetres, affichage du choeur, vectorscope, interrupteur a segments)
#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include "JChoirLookAndFeel.h"

namespace jchoir::ui
{
//==============================================================================
// Accordeur : note detectee + ecart en cents
class NoteDisplay : public juce::Component, public juce::SettableTooltipClient
{
public:
    void setMidi (float m)
    {
        if (m >= 0.0f) { midi = m; hold = 10; }
        else if (hold > 0) --hold;
        const float target = hold > 0 ? 1.0f : 0.0f;
        alpha += 0.25f * (target - alpha);
        repaint();
    }

    void paint (juce::Graphics& g) override
    {
        static const char* names[12] = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };
        const bool active = hold > 0;
        auto r = getLocalBounds().toFloat();

        const int n = (int) std::lround (midi);
        const float cents = juce::jlimit (-50.0f, 50.0f, (midi - (float) n) * 100.0f);
        const juce::String name = juce::String (names[((n % 12) + 12) % 12]) + juce::String (n / 12 - 1);

        if (alpha > 0.02f)                                                       // halo discret quand une note est chantee
        {
            g.setGradientFill (juce::ColourGradient (col::accent.withAlpha (0.18f * alpha), r.getCentreX(), r.getY() + 20.0f, col::accent.withAlpha (0.0f), r.getCentreX(), r.getY() + 62.0f, true));
            g.fillRect (r);
        }
        g.setColour (active ? col::text : col::dim.withAlpha (0.5f));
        g.setFont (font (28.0f, true));
        g.drawText (active ? name : juce::String ("--"), r.removeFromTop (34.0f), juce::Justification::centred);

        auto bar = r.reduced (30.0f, 0.0f).withTrimmedTop (6.0f).withHeight (4.0f);
        g.setColour (col::stroke);
        g.fillRoundedRectangle (bar, 2.0f);
        g.setColour (col::dim);
        g.fillRect (bar.getCentreX() - 0.5f, bar.getY() - 2.0f, 1.0f, bar.getHeight() + 4.0f);
        if (active)
        {
            const float x = bar.getCentreX() + cents / 50.0f * (bar.getWidth() * 0.5f);
            const auto c = std::abs (cents) < 10.0f ? col::accent2 : col::accent;
            g.setColour (c.withAlpha (0.3f));
            g.fillEllipse (x - 7.0f, bar.getCentreY() - 7.0f, 14.0f, 14.0f);
            g.setColour (c);
            g.fillEllipse (x - 4.0f, bar.getCentreY() - 4.0f, 8.0f, 8.0f);
        }
    }

private:
    float midi = 60.0f, alpha = 0.0f;
    int hold = 0;
};

//==============================================================================
class LevelMeter : public juce::Component, public juce::SettableTooltipClient
{
public:
    void setLevel (float linear)
    {
        disp += (linear > disp ? 0.6f : 0.15f) * (linear - disp);
        repaint();
    }
    void paint (juce::Graphics& g) override
    {
        auto r = getLocalBounds().toFloat();
        g.setColour (col::stroke);
        g.fillRoundedRectangle (r, r.getHeight() * 0.5f);
        const float db = juce::Decibels::gainToDecibels (disp, -60.0f);
        const float prop = juce::jlimit (0.0f, 1.0f, (db + 60.0f) / 60.0f);
        if (prop > 0.0f)
        {
            auto fill = r.withWidth (juce::jmax (r.getHeight(), r.getWidth() * prop));
            g.setGradientFill (juce::ColourGradient (col::accent, r.getX(), 0.0f, db > -3.0f ? col::pink : col::accent2, r.getRight(), 0.0f, false));
            g.fillRoundedRectangle (fill, r.getHeight() * 0.5f);
        }
    }
private:
    float disp = 0.0f;
};

//==============================================================================
// Vumetre vertical a segments, de la couleur de la partie, avec maintien du crete
class StripMeter : public juce::Component, public juce::SettableTooltipClient
{
public:
    void setTint (juce::Colour c) { colour = c; }
    void setLevel (float linear)
    {
        disp += (linear > disp ? 0.5f : 0.12f) * (linear - disp);
        if (disp >= peak) { peak = disp; hold = 24; }
        else if (hold > 0) --hold;
        else peak = juce::jmax (0.0f, peak - 0.03f * peak - 0.0005f);
        repaint();
    }
    void paint (juce::Graphics& g) override
    {
        const auto r = getLocalBounds().toFloat();
        constexpr int N = 22;
        const float segH = r.getHeight() / (float) N;
        const float lit = juce::jlimit (0.0f, 1.0f, (juce::Decibels::gainToDecibels (disp, -60.0f) + 60.0f) / 60.0f) * (float) N;
        const int pk = juce::jlimit (0, N - 1, (int) (juce::jlimit (0.0f, 1.0f, (juce::Decibels::gainToDecibels (peak, -60.0f) + 60.0f) / 60.0f) * (float) N));
        for (int i = 0; i < N; ++i)
        {
            const float y = r.getBottom() - (float) (i + 1) * segH;
            const juce::Rectangle<float> seg (r.getX(), y + 1.0f, r.getWidth(), segH - 2.0f);
            const bool on = (float) i < lit;
            auto c = i >= N - 3 ? col::pink : colour;
            g.setColour (on ? c.withAlpha (0.55f + 0.45f * (float) i / (float) N) : col::stroke.withAlpha (0.55f));
            g.fillRoundedRectangle (seg, 1.5f);
            if (i == pk && peak > 0.002f) { g.setColour (juce::Colours::white.withAlpha (0.85f)); g.fillRoundedRectangle (seg, 1.5f); }
        }
    }
private:
    juce::Colour colour { col::accent };
    float disp = 0.0f, peak = 0.0f;
    int hold = 0;
};

//==============================================================================
// Ce que chante le choeur : defilement de la hauteur de chaque partie (meme couleur que sa tranche du mixeur)
class ChoirRoll : public juce::Component, public juce::SettableTooltipClient
{
public:
    static constexpr int kHist = 320;

    ChoirRoll() { for (auto& row : hist) row.fill (-1.0f); }

    void setScale (int key, int minor) { scaleKey = key; scaleMinor = minor; }

    // m[0] = note chantee, m[1..7] = les 7 parties (-1 = silence)
    void push (const std::array<float, 8>& m)
    {
        for (size_t i = 0; i < 8; ++i) hist[i][(size_t) head] = m[i];
        head = (head + 1) % kHist;
        if (m[0] >= 0.0f) { if (! haveCentre) { centre = m[0]; haveCentre = true; } centre += 0.04f * (m[0] - centre); }
        repaint();
    }

    void paint (juce::Graphics& g) override
    {
        static const char* names[12] = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };
        static const int maj[7] = { 0, 2, 4, 5, 7, 9, 11 }, mnr[7] = { 0, 2, 3, 5, 7, 8, 10 };
        const int* pat = scaleMinor ? mnr : maj;

        const auto r = getLocalBounds().toFloat();
        g.setGradientFill (juce::ColourGradient (col::bg0.brighter (0.05f), 0.0f, r.getY(), col::bg0, 0.0f, r.getBottom(), false));
        g.fillRoundedRectangle (r, 10.0f);

        juce::Graphics::ScopedSaveState state (g);
        juce::Path clip;
        clip.addRoundedRectangle (r, 10.0f);
        g.reduceClipRegion (clip);

        const float labelW = 36.0f;
        const auto plot = r.reduced (0.0f, 8.0f).withTrimmedLeft (labelW);
        const float span = 30.0f, lo = centre - span * 0.5f, hi = centre + span * 0.5f;
        const float rowH = plot.getHeight() / span;
        auto yOf = [&] (float m) { return plot.getBottom() - (m - lo) / span * plot.getHeight(); };

        for (int n = (int) std::floor (lo) - 1; n <= (int) std::ceil (hi) + 1; ++n)          // notes de la tonalite en bandes claires
        {
            const int rel = ((n - scaleKey) % 12 + 12) % 12;
            bool inScale = false;
            for (int i = 0; i < 7; ++i) inScale = inScale || pat[i] == rel;
            const float y = yOf ((float) n);
            if (inScale) { g.setColour (col::accent.withAlpha (rel == 0 ? 0.10f : 0.045f)); g.fillRect (plot.getX(), y - rowH * 0.5f, plot.getWidth(), rowH); }
            const int pc = ((n % 12) + 12) % 12;
            g.setColour (col::text.withAlpha (pc == 0 ? 0.14f : 0.035f));
            g.drawHorizontalLine ((int) y, plot.getX(), plot.getRight());
            if (inScale && (pc == 0 || rowH >= 5.5f) && y > plot.getY() - 2.0f && y < plot.getBottom() + 2.0f)
            {
                g.setColour (pc == 0 ? col::text.withAlpha (0.75f) : col::dim.withAlpha (0.7f));
                g.setFont (font (rowH >= 7.0f ? 10.0f : 9.0f, pc == 0));
                g.drawText (juce::String (names[pc]) + (pc == 0 ? juce::String (n / 12 - 1) : juce::String()), (int) r.getX() + 6, (int) (y - 6.0f), (int) labelW - 6, 12, juce::Justification::centredLeft);
            }
        }

        auto drawLine = [&] (int idx, juce::Colour c, float thick)
        {
            juce::Path path;
            bool pen = false;
            for (int i = 0; i < kHist; ++i)
            {
                const float v = hist[(size_t) idx][(size_t) ((head + i) % kHist)];
                if (v < 0.0f) { pen = false; continue; }
                const float x = plot.getX() + 6.0f + (plot.getWidth() - 16.0f) * (float) i / (float) (kHist - 1);
                if (! pen) { path.startNewSubPath (x, yOf (v)); pen = true; } else path.lineTo (x, yOf (v));
            }
            g.setColour (c.withAlpha (0.16f));
            g.strokePath (path, juce::PathStrokeType (thick + 5.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
            g.setColour (c);
            g.strokePath (path, juce::PathStrokeType (thick, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        };
        for (int idx = 7; idx >= 1; --idx) drawLine (idx, layerColour (idx - 1), 1.8f);
        drawLine (0, col::text, 2.4f);

        // fondu a gauche (le passe s'efface) et points lumineux "maintenant"
        g.setGradientFill (juce::ColourGradient (col::bg0.withAlpha (0.92f), plot.getX(), 0.0f, col::bg0.withAlpha (0.0f), plot.getX() + 70.0f, 0.0f, false));
        g.fillRect (plot.withWidth (70.0f));
        const float pulse = 0.5f + 0.5f * std::sin ((float) juce::Time::getMillisecondCounterHiRes() * 0.008f);
        const float nowX = plot.getRight() - 10.0f;
        for (int idx = 0; idx < 8; ++idx)
        {
            const float v = hist[(size_t) idx][(size_t) ((head + kHist - 1) % kHist)];
            if (v < 0.0f) continue;
            const auto c = idx == 0 ? col::text : layerColour (idx - 1);
            g.setColour (c.withAlpha (0.20f + 0.10f * pulse));
            g.fillEllipse (nowX - 7.0f - 2.0f * pulse, yOf (v) - 7.0f - 2.0f * pulse, 14.0f + 4.0f * pulse, 14.0f + 4.0f * pulse);
            g.setColour (c);
            g.fillEllipse (nowX - 3.5f, yOf (v) - 3.5f, 7.0f, 7.0f);
        }

        g.setColour (col::stroke);
        g.drawRoundedRectangle (r.reduced (0.5f), 10.0f, 1.0f);
    }

private:
    std::array<std::array<float, kHist>, 8> hist {};
    int head = 0, scaleKey = 0, scaleMinor = 0;
    float centre = 60.0f;
    bool haveCentre = false;
};

//==============================================================================
// Vectorscope + correlation de phase
class Vectorscope : public juce::Component, public juce::SettableTooltipClient
{
public:
    static constexpr int N = 256;

    void setData (const std::array<float, N>& l, const std::array<float, N>& r, int writeIdx)
    {
        float peak = 0.02f, sl = 0.0f, sr2 = 0.0f, slr = 0.0f;
        for (int i = 0; i < N; ++i)
        {
            const size_t k = (size_t) ((writeIdx + i) % N);                    // du plus ancien au plus recent
            L[(size_t) i] = l[k]; R[(size_t) i] = r[k];
            peak = juce::jmax (peak, std::abs (l[k]), std::abs (r[k]));
            sl += l[k] * l[k]; sr2 += r[k] * r[k]; slr += l[k] * r[k];
        }
        const float corr = sl * sr2 > 1e-10f ? slr / std::sqrt (sl * sr2) : 0.0f;
        corrS += 0.2f * (corr - corrS);
        gainS += 0.08f * (juce::jmin (0.9f / peak, 8.0f) - gainS);
        repaint();
    }

    void paint (juce::Graphics& g) override
    {
        auto area = getLocalBounds().toFloat();
        auto barArea = area.removeFromBottom (16.0f);
        const float side = juce::jmin (area.getWidth(), area.getHeight());
        const auto sq = juce::Rectangle<float> (side, side).withCentre (area.getCentre());
        const auto c = sq.getCentre();
        const float rad = side * 0.5f - 2.0f;

        g.setGradientFill (juce::ColourGradient (col::bg1, c.x, c.y, col::bg0, c.x, c.y + rad, true));
        g.fillEllipse (c.x - rad, c.y - rad, rad * 2.0f, rad * 2.0f);
        g.setColour (col::stroke);
        g.drawEllipse (c.x - rad, c.y - rad, rad * 2.0f, rad * 2.0f, 1.2f);
        g.drawEllipse (c.x - rad * 0.5f, c.y - rad * 0.5f, rad, rad, 0.8f);
        g.setColour (col::stroke.withAlpha (0.8f));
        g.drawLine (c.x, c.y - rad, c.x, c.y + rad, 0.8f);                      // mono (M)
        g.drawLine (c.x - rad, c.y, c.x + rad, c.y, 0.8f);                      // cote (S)
        const float d = rad * 0.7071f;
        g.drawLine (c.x - d, c.y + d, c.x + d, c.y - d, 0.6f);
        g.drawLine (c.x - d, c.y - d, c.x + d, c.y + d, 0.6f);
        g.setColour (col::dim);
        g.setFont (font (9.0f, true));
        g.drawText ("L", (int) (c.x - d - 14.0f), (int) (c.y - d - 12.0f), 14, 12, juce::Justification::centred);
        g.drawText ("R", (int) (c.x + d), (int) (c.y - d - 12.0f), 14, 12, juce::Justification::centred);

        for (int i = 0; i < N; ++i)                                             // les points recents sont plus lumineux
        {
            const float age = (float) i / (float) N;
            const float x = c.x + (R[(size_t) i] - L[(size_t) i]) * 0.7071f * rad * gainS;
            const float y = c.y - (L[(size_t) i] + R[(size_t) i]) * 0.7071f * rad * gainS;
            g.setColour (col::accent2.withAlpha (0.08f + 0.75f * age * age));
            g.fillRect (x - 1.0f, y - 1.0f, 2.2f, 2.2f);
        }

        // correlation : -1 ... 0 ... +1
        auto bar = barArea.reduced (6.0f, 5.0f);
        g.setColour (col::stroke);
        g.fillRoundedRectangle (bar, 3.0f);
        const float mid = bar.getCentreX(), x = mid + juce::jlimit (-1.0f, 1.0f, corrS) * bar.getWidth() * 0.5f;
        const auto cc = corrS < 0.0f ? col::pink : col::accent2;
        g.setColour (cc.withAlpha (0.8f));
        g.fillRoundedRectangle (juce::Rectangle<float> (juce::jmin (mid, x), bar.getY(), std::abs (x - mid), bar.getHeight()), 3.0f);
        g.setColour (col::text);
        g.fillRect (mid - 0.5f, bar.getY() - 2.0f, 1.0f, bar.getHeight() + 4.0f);
    }

private:
    std::array<float, N> L {}, R {};
    float corrS = 0.0f, gainS = 2.0f;
};

//==============================================================================
// Interrupteur a segments lie a un parametre "choix" (le curseur glisse d'un choix a l'autre)
class Segmented : public juce::Component, public juce::SettableTooltipClient
{
public:
    explicit Segmented (juce::RangedAudioParameter& p)
        : attachment (p, [this] (float v) { index = (int) std::lround (v); repaint(); })
    {
        attachment.sendInitialUpdate();
        pos = (float) index;
    }

    void setLabels (const juce::StringArray& l) { labels = l; repaint(); }
    void setTint (juce::Colour c) { colour = c; repaint(); }

    void tick()                                                    // appele par l'animation de l'editeur
    {
        const float d = (float) index - pos;
        if (std::abs (d) > 0.002f) { pos += 0.35f * d; repaint(); }
    }

    void paint (juce::Graphics& g) override
    {
        const auto r = getLocalBounds().toFloat().reduced (1.0f);
        const int n = juce::jmax (1, labels.size());
        const float segW = r.getWidth() / (float) n;
        g.setColour (col::panel);
        g.fillRoundedRectangle (r, 9.0f);
        g.setColour (col::stroke);
        g.drawRoundedRectangle (r, 9.0f, 1.2f);

        const auto sel = juce::Rectangle<float> (r.getX() + pos * segW, r.getY(), segW, r.getHeight()).reduced (2.5f);
        g.setColour (colour.withAlpha (0.22f));
        g.fillRoundedRectangle (sel.expanded (2.0f), 8.0f);
        g.setGradientFill (juce::ColourGradient (colour.withAlpha (0.55f), 0.0f, sel.getY(), colour.withAlpha (0.25f), 0.0f, sel.getBottom(), false));
        g.fillRoundedRectangle (sel, 7.0f);
        g.setColour (colour);
        g.drawRoundedRectangle (sel, 7.0f, 1.1f);

        g.setFont (font (11.0f, true));
        for (int i = 0; i < labels.size(); ++i)
        {
            g.setColour (i == index ? col::text : col::dim);
            g.drawText (labels[i], juce::Rectangle<float> (r.getX() + (float) i * segW, r.getY(), segW, r.getHeight()), juce::Justification::centred);
        }
    }

    void mouseDown (const juce::MouseEvent& e) override
    {
        const int n = labels.size();
        if (n == 0) return;
        const int i = juce::jlimit (0, n - 1, (int) (e.position.x / (float) getWidth() * (float) n));
        attachment.setValueAsCompleteGesture ((float) i);
    }

private:
    int index = 0;
    float pos = 0.0f;
    juce::StringArray labels;
    juce::Colour colour { col::accent };
    juce::ParameterAttachment attachment;     // declare en dernier : son rappel utilise les membres ci-dessus
};
} // namespace jchoir::ui
