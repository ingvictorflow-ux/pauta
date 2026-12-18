#pragma once
#include "Common.h"

namespace DragonColours
{
    inline const juce::Colour gold      { 0xffe9b23a };
    inline const juce::Colour goldDim   { 0xff8a6a1c };
    inline const juce::Colour panel     { 0xff222223 };
    inline const juce::Colour panelDark { 0xff161617 };
    inline const juce::Colour bg        { 0xff111112 };
    inline const juce::Colour text      { 0xffb9b9b9 };
}

class DragonLookAndFeel : public juce::LookAndFeel_V4
{
public:
    DragonLookAndFeel()
    {
        using namespace DragonColours;
        setColour (juce::Label::textColourId, text);
        setColour (juce::ComboBox::backgroundColourId, panelDark);
        setColour (juce::ComboBox::textColourId, gold);
        setColour (juce::ComboBox::outlineColourId, juce::Colour (0xff4a4a4c));
        setColour (juce::ComboBox::arrowColourId, gold);
        setColour (juce::PopupMenu::backgroundColourId, juce::Colour (0xff1b1b1c));
        setColour (juce::PopupMenu::textColourId, text);
        setColour (juce::PopupMenu::highlightedBackgroundColourId, goldDim);
        setColour (juce::PopupMenu::highlightedTextColourId, juce::Colours::white);
        setColour (juce::BubbleComponent::backgroundColourId, juce::Colour (0xff0c0c0d));
        setColour (juce::BubbleComponent::outlineColourId, goldDim);
        setColour (juce::TooltipWindow::textColourId, text);
    }

    static juce::Font makeFont (float h, float kerning = 0.1f)
    {
        return juce::Font (juce::FontOptions (h)).withExtraKerningFactor (kerning);
    }

    void drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos,
                           float startAngle, float endAngle, juce::Slider&) override
    {
        using namespace DragonColours;
        auto b = juce::Rectangle<int> (x, y, w, h).toFloat().reduced (4.0f);
        const float r = juce::jmin (b.getWidth(), b.getHeight()) * 0.5f;
        const auto c = b.getCentre();
        const float ang = startAngle + pos * (endAngle - startAngle);

        // cuerpo del knob
        const float kr = r * 0.74f;
        g.setGradientFill (juce::ColourGradient (juce::Colour (0xff3d3d40), c.x, c.y - kr,
                                                 juce::Colour (0xff131314), c.x, c.y + kr, false));
        g.fillEllipse (c.x - kr, c.y - kr, kr * 2.0f, kr * 2.0f);
        g.setColour (juce::Colour (0xff0a0a0b));
        g.drawEllipse (c.x - kr, c.y - kr, kr * 2.0f, kr * 2.0f, 1.0f);

        // arco
        juce::Path track;
        track.addCentredArc (c.x, c.y, r - 1.5f, r - 1.5f, 0.0f, startAngle, endAngle, true);
        g.setColour (juce::Colour (0xff0b0b0c));
        g.strokePath (track, juce::PathStrokeType (3.0f));

        juce::Path val;
        val.addCentredArc (c.x, c.y, r - 1.5f, r - 1.5f, 0.0f, startAngle, ang, true);
        g.setColour (gold);
        g.strokePath (val, juce::PathStrokeType (3.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

        // indicador
        juce::Path p;
        p.addRoundedRectangle (-1.5f, -kr * 0.92f, 3.0f, kr * 0.42f, 1.5f);
        g.setColour (gold);
        g.fillPath (p, juce::AffineTransform::rotation (ang).translated (c.x, c.y));
    }

    void drawLinearSlider (juce::Graphics& g, int x, int y, int w, int h, float sliderPos,
                           float minPos, float maxPos, juce::Slider::SliderStyle style, juce::Slider& s) override
    {
        using namespace DragonColours;
        if (style != juce::Slider::LinearVertical)
        {
            LookAndFeel_V4::drawLinearSlider (g, x, y, w, h, sliderPos, minPos, maxPos, style, s);
            return;
        }

        const float cx = (float) x + (float) w * 0.5f;
        const float top = (float) y, bottom = (float) (y + h);

        g.setColour (juce::Colour (0xff0a0a0b));
        g.fillRoundedRectangle (cx - 2.5f, top, 5.0f, bottom - top, 2.5f);
        g.setColour (goldDim);
        g.fillRoundedRectangle (cx - 2.5f, sliderPos, 5.0f, bottom - sliderPos, 2.5f);

        // marcas de escala
        g.setColour (juce::Colour (0xff3a3a3c));
        for (int i = 0; i <= 10; ++i)
        {
            const float yy = top + (bottom - top) * (float) i / 10.0f;
            g.drawHorizontalLine ((int) yy, cx - 12.0f, cx - 7.0f);
            g.drawHorizontalLine ((int) yy, cx + 7.0f, cx + 12.0f);
        }

        // tirador
        juce::Rectangle<float> hnd (cx - 12.0f, sliderPos - 9.0f, 24.0f, 18.0f);
        g.setGradientFill (juce::ColourGradient (juce::Colour (0xff4b4b4e), hnd.getX(), hnd.getY(),
                                                 juce::Colour (0xff1b1b1c), hnd.getX(), hnd.getBottom(), false));
        g.fillRoundedRectangle (hnd, 3.0f);
        g.setColour (juce::Colour (0xff0a0a0b));
        g.drawRoundedRectangle (hnd, 3.0f, 1.0f);
        g.setColour (gold);
        g.fillRect (hnd.getX() + 3.0f, hnd.getCentreY() - 1.0f, hnd.getWidth() - 6.0f, 2.0f);
    }

    void drawButtonBackground (juce::Graphics& g, juce::Button& b, const juce::Colour&,
                               bool over, bool down) override
    {
        using namespace DragonColours;
        auto r = b.getLocalBounds().toFloat().reduced (1.0f);
        const bool on = b.getToggleState();

        g.setColour (on ? gold.withAlpha (0.20f) : juce::Colour (0xff1b1b1c));
        g.fillRoundedRectangle (r, 8.0f);
        if (over || down)
        {
            g.setColour (juce::Colours::white.withAlpha (down ? 0.10f : 0.05f));
            g.fillRoundedRectangle (r, 8.0f);
        }
        g.setColour (on ? gold : juce::Colour (0xff4a4a4c));
        g.drawRoundedRectangle (r, 8.0f, 1.4f);
    }

    void drawButtonText (juce::Graphics& g, juce::TextButton& b, bool, bool) override
    {
        using namespace DragonColours;
        g.setFont (makeFont (11.5f, 0.1f));
        g.setColour (b.getToggleState() ? gold : text);
        g.drawFittedText (b.getButtonText().toUpperCase(), b.getLocalBounds(), juce::Justification::centred, 1);
    }

    juce::Font getComboBoxFont (juce::ComboBox&) override { return makeFont (13.0f, 0.04f); }
    juce::Font getPopupMenuFont() override               { return makeFont (13.0f, 0.04f); }
    juce::Font getLabelFont (juce::Label& l) override
    {
        const float h = l.getFont().getHeight();
        return makeFont (h > 0.0f ? h : 11.0f, 0.1f);
    }
};
