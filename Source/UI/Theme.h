#pragma once
#include <juce_gui_basics/juce_gui_basics.h>

namespace theme
{
    inline const juce::Colour bg { 0xff050506 }, panel { 0xff0d0d10 }, red { 0xffff1f2d }, white { 0xfff4f4f4 },
                              grey { 0xff8b8b93 }, line { 0xff26262c }, teal { 0xff00d5c0 }, amber { 0xffffbf00 };

    inline juce::Font font (float h, bool bold = false)
    {
        return juce::Font (juce::FontOptions (h, bold ? juce::Font::bold : juce::Font::plain));
    }
    inline void text (juce::Graphics& g, const juce::String& s, juce::Rectangle<float> r, float h,
                      juce::Colour c = white, juce::Justification j = juce::Justification::centredLeft, bool bold = false)
    {
        g.setColour (c); g.setFont (font (h, bold)); g.drawText (s, r, j, false);
    }
    inline juce::Rectangle<float> box (juce::Graphics& g, juce::Rectangle<float> r, const juce::String& title)
    {
        g.setColour (panel); g.fillRoundedRectangle (r, 8);
        g.setColour (red.withAlpha (0.75f)); g.drawRoundedRectangle (r, 8, 1);
        auto in = r.reduced (14, 10);
        text (g, title, in.removeFromTop (18), 13, white, juce::Justification::centredLeft, true);
        return in;
    }

    struct Look : juce::LookAndFeel_V4
    {
        Look()
        {
            setColour (juce::TextButton::buttonColourId, panel);
            setColour (juce::TextButton::buttonOnColourId, red.withAlpha (0.35f));
            setColour (juce::TextButton::textColourOffId, white);
            setColour (juce::TextButton::textColourOnId, white);
            setColour (juce::ComboBox::backgroundColourId, panel);
            setColour (juce::ComboBox::outlineColourId, line);
            setColour (juce::ComboBox::textColourId, white);
            setColour (juce::PopupMenu::backgroundColourId, panel);
            setColour (juce::PopupMenu::highlightedBackgroundColourId, red);
            setColour (juce::Slider::trackColourId, red.withAlpha (0.25f));
            setColour (juce::Slider::textBoxTextColourId, white);
            setColour (juce::TextEditor::backgroundColourId, panel);
            setColour (juce::TextEditor::textColourId, white);
            setColour (juce::TextEditor::outlineColourId, line);
            setColour (juce::CaretComponent::caretColourId, teal);
        }
    };
}
