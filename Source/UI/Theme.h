#pragma once
#include <JuceHeader.h>

// Цвета, шрифт и общие геометрические функции интерфейса
namespace Theme{
    // 1 = шрифт Ubuntu Sans из BinaryData (добавьте UbuntuSans-Regular.ttf в Projucer как Resource)
    // 0 = обычный системный шрифт
    #define GAINLAB_USE_EMBEDDED_FONT 1

    inline const juce::Colour bgStart   { 0xFF030408 };
    inline const juce::Colour bgEnd     { 0xFF090E1B };
    inline const juce::Colour bgStroke  { 0xFF0D1426 };
    inline const juce::Colour outline   { 0xFF24428F };
    inline const juce::Colour accent    { 0xFF1443B8 };
    inline const juce::Colour text      { 0xFFFFFFFF };

    // размеры колонки (фейдер или индикатор)
    inline constexpr float colWidth   = 32.0f;
    inline constexpr float trackH     = 480.0f;  // рамка
    inline constexpr float digitTop   = 478.0f;  // рамка цифр (перекрывает рамку на 2 px)
    inline constexpr float digitH     = 32.0f;
    inline constexpr float columnH    = 510.0f;  // рамка + цифры
    inline constexpr float colTopY    = 60.0f;   // верх колонок в окне
    inline constexpr float pad        = 12.0f;   // запас вокруг фейдера, чтобы влезла тень ручки

    inline juce::Font font(float size = 16.0f){
       #if GAINLAB_USE_EMBEDDED_FONT
        static const juce::Typeface::Ptr typeface = juce::Typeface::createSystemTypefaceFor(
            BinaryData::UbuntuSansRegular_ttf, BinaryData::UbuntuSansRegular_ttfSize);
        return juce::Font(juce::FontOptions(typeface).withPointHeight(size));
       #else
        return juce::Font(juce::FontOptions().withPointHeight(size));
       #endif
    }

    // Прямоугольник с разными радиусами углов (радиус может быть больше половины ширины)
    inline juce::Path roundedPath(juce::Rectangle<float> r, float tl, float tr, float bl, float br){
        using juce::MathConstants;
        constexpr float pi = MathConstants<float>::pi;
        juce::Path p;
        p.startNewSubPath(r.getX() + tl, r.getY());
        p.lineTo(r.getRight() - tr, r.getY());
        if (tr > 0.0f) p.addArc(r.getRight() - 2*tr, r.getY(), 2*tr, 2*tr, 0.0f, pi * 0.5f);
        p.lineTo(r.getRight(), r.getBottom() - br);
        if (br > 0.0f) p.addArc(r.getRight() - 2*br, r.getBottom() - 2*br, 2*br, 2*br, pi * 0.5f, pi);
        p.lineTo(r.getX() + bl, r.getBottom());
        if (bl > 0.0f) p.addArc(r.getX(), r.getBottom() - 2*bl, 2*bl, 2*bl, pi, pi * 1.5f);
        p.lineTo(r.getX(), r.getY() + tl);
        if (tl > 0.0f) p.addArc(r.getX(), r.getY(), 2*tl, 2*tl, pi * 1.5f, pi * 2.0f);
        p.closeSubPath();
        return p;
    }

    // Обводка 2 px внутри прямоугольника
    inline void strokeInside(juce::Graphics& g, juce::Rectangle<float> r,
                             float tl, float tr, float bl, float br){
        auto inner = r.reduced(1.0f);
        auto less = [](float v){ return juce::jmax(0.0f, v - 1.0f); };
        g.setColour(outline);
        g.strokePath(roundedPath(inner, less(tl), less(tr), less(bl), less(br)),
                     juce::PathStrokeType(2.0f));
    }

    // "+5", "0", "-12", "-Inf"; с decimals = 1: "+5.3", "0.0", "-12.5"
    inline juce::String signedText(float db, float floorDb, int decimals = 0){
        if (db <= floorDb)
            return "-Inf";
        const float scale = std::pow(10.0f, (float) decimals);
        const float v = std::round(db * scale) / scale;
        const auto number = juce::String(std::abs(v), decimals);
        if (v > 0.0f) return "+" + number;
        if (v < 0.0f) return "-" + number;
        return number;
    }

    inline void drawCentered(juce::Graphics& g, const juce::String& s, juce::Rectangle<float> area,
                             juce::Colour colour = text, float size = 16.0f){
        g.setColour(colour);
        g.setFont(font(size));
        g.drawText(s, area, juce::Justification::centred, false);
    }
}
