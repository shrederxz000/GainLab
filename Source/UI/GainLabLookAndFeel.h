#pragma once
#include <JuceHeader.h>
#include "Theme.h"

class GainLabLookAndFeel : public juce::LookAndFeel_V4{
public:
    GainLabLookAndFeel(){
        setColour(juce::Slider::textBoxTextColourId, Theme::text);
        setColour(juce::Slider::textBoxBackgroundColourId, juce::Colours::transparentBlack);
        setColour(juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
        setColour(juce::Slider::textBoxHighlightColourId, Theme::accent);
    }

    int getSliderThumbRadius(juce::Slider&) override { return 16; }

    // Слайдер = область хода центра ручки (от y=76 до y=522 в окне), рядом поле с цифрой
    juce::Slider::SliderLayout getSliderLayout(juce::Slider&) override{
        juce::Slider::SliderLayout layout;
        const int pad = (int) Theme::pad;
        layout.sliderBounds  = juce::Rectangle<int>(pad, 16 + pad, 32, 446);
        layout.textBoxBounds = juce::Rectangle<int>(pad, 478 + pad, 32, 28);
        return layout;
    }

    juce::Label* createSliderTextBox(juce::Slider& slider) override{
        auto* label = juce::LookAndFeel_V4::createSliderTextBox(slider);
        label->setFont(Theme::font());
        label->setBorderSize(juce::BorderSize<int>(0));
        label->setMinimumHorizontalScale(0.7f); // "L100" влезает в 32 px
        label->setJustificationType(juce::Justification::centred);
        label->setColour(juce::Label::backgroundWhenEditingColourId, Theme::bgEnd);
        label->setColour(juce::Label::outlineWhenEditingColourId, Theme::outline);
        label->setColour(juce::Label::textWhenEditingColourId, Theme::text);
        return label;
    }

    void drawLinearSlider(juce::Graphics& g, int, int, int, int, float, float, float,
                          juce::Slider::SliderStyle, juce::Slider& slider) override{
        g.setOrigin((int) Theme::pad, (int) Theme::pad); // дальше координаты колонки без запаса

        // центр ручки: значение max сверху (y=76), min снизу (y=522), в координатах окна
        const float proportion = (float) slider.valueToProportionOfLength(slider.getValue());
        const float centerY = 16.0f + (1.0f - proportion) * 446.0f; // 16..462 локально

        const juce::Rectangle<float> border(0.0f, 0.0f, Theme::colWidth, Theme::trackH);
        const juce::Rectangle<float> digits(0.0f, Theme::digitTop, Theme::colWidth, Theme::digitH);

        // синяя полоса от центра ручки вниз, обрезана рамкой
        g.saveState();
        g.reduceClipRegion(Theme::roundedPath(border, 16, 16, 0, 0));
        g.setColour(Theme::accent);
        g.fillPath(Theme::roundedPath({ 0.0f, centerY, Theme::colWidth, Theme::trackH }, 16, 16, 0, 0));
        g.restoreState();

        Theme::strokeInside(g, border, 16, 16, 0, 0);
        Theme::strokeInside(g, digits, 0, 0, 16, 16);

        juce::Path thumb;
        thumb.addEllipse(0.0f, centerY - 16.0f, 32.0f, 32.0f);
        juce::DropShadow(juce::Colours::black.withAlpha(0.7f), 8, { 0, 3 }).drawForPath(g, thumb);
        g.setColour(Theme::accent);
        g.fillPath(thumb);
    }
};
