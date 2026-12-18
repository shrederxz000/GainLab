#pragma once
#include <JuceHeader.h>
#include "../DSP/LevelSource.h"
#include "Theme.h"
#include "../Parameters/PluginParameters.h"

// Индикатор уровня: две полосы (L и R), снизу пиковое значение в dB
class LevelMeter : public juce::Component, private juce::Timer {
public:
    static constexpr float floorDb = -60.0f;
    static constexpr float ceilingDb = 12.0f; // при этом 0 dB попадает на y ≈ 140 в окне

    // 478 (тишина) ... 0 (максимум) в локальных координатах колонки
    static float dbToY(float db){
        return juce::jmap(juce::jlimit(floorDb, ceilingDb, db), floorDb, ceilingDb, Theme::digitTop, 0.0f);
    }

    explicit LevelMeter(LevelSource& levelSource) : source(levelSource){
        // выбросить пики, накопленные пока окно было закрыто
        source.takePeak(0);
        source.takePeak(1);
        startTimerHz(30);
    }

    void paint(juce::Graphics& g) override{
        const juce::Rectangle<float> border(0.0f, 0.0f, Theme::colWidth, Theme::trackH);
        const juce::Rectangle<float> digits(0.0f, Theme::digitTop, Theme::colWidth, Theme::digitH);

        // полосы, обрезаны рамкой; цвет зависит от уровня (высоты) и не меняется вместе с полосой
        g.saveState();
        g.reduceClipRegion(Theme::roundedPath(border, 8, 8, 0, 0));
        g.setGradientFill(makeGradient());
        if (channels[0].levelDb > floorDb)
            g.fillRect(0.0f, dbToY(channels[0].levelDb), 16.0f, Theme::trackH);
        if (channels[1].levelDb > floorDb)
            g.fillRect(16.0f, dbToY(channels[1].levelDb), 16.0f, Theme::trackH);
        g.restoreState();

        // линия 0 dB
        g.setColour(Theme::text.withAlpha(0.3f));
        g.fillRect(0.0f, dbToY(0.0f) - 2.0f, Theme::colWidth, 4.0f);

        Theme::strokeInside(g, border, 8, 8, 0, 0);
        Theme::strokeInside(g, digits, 0, 0, 8, 8);

        // число краснеет, когда уровень достиг 0 dB и выше
        const juce::Colour textColour = clipping ? juce::Colour(0xFFFF3B3B) : Theme::text;
        Theme::drawCentered(g, Theme::signedText(shownDb, floorDb, PluginParameters::displayDecimals),
                            { 0.0f, Theme::digitTop, Theme::colWidth, 28.0f }, textColour);
    }

private:
    static constexpr int textUpdateTicks = 3; // число обновляется раз в 3 тика (30 Гц) = 10 раз в секунду

    struct Channel{
        float levelDb = floorDb;
        float holdDb = floorDb;
        int holdTicks = 0;
    };

    // цвета по уровню (палитра C): тихо тёмно-синий, на -3 голубой, на 0 почти белый, выше 0 красный
    static juce::ColourGradient makeGradient(){
        struct Stop { float db; juce::uint32 argb; };
        static constexpr Stop stops[] = {
            { -24.0f, 0xFF243B7A },
            { -12.0f, 0xFF2F4FA8 },
            {  -9.0f, 0xFF3A63C9 },
            {  -6.0f, 0xFF3F86C4 },
            {  -3.0f, 0xFF6BB4E3 },
            {   0.0f, 0xFFDCEBF5 },
        };
        const juce::Colour red { 0xFFE03C3C };   // +1 dB и выше

        const float yTop = dbToY(1.0f);
        const float yLow = dbToY(stops[0].db);
        const float span = yLow - yTop;
        juce::ColourGradient gradient(red, 0.0f, yTop, juce::Colour(stops[0].argb), 0.0f, yLow, false);
        for (const auto& stop : stops)
            gradient.addColour((dbToY(stop.db) - yTop) / span, juce::Colour(stop.argb));
        return gradient;
    }

    void timerCallback() override{
        const auto count = source.getBlockCount();
        staleTicks = count == lastCount ? staleTicks + 1 : 0;
        lastCount = count;

        for (int side = 0; side < 2; ++side){
            auto& c = channels[side];
            const float peakDb = juce::Decibels::gainToDecibels(source.takePeak(side), floorDb);
            c.levelDb = juce::jmax(peakDb, c.levelDb - 1.0f, floorDb); // спад 30 dB/с

            if (peakDb >= c.holdDb){
                c.holdDb = peakDb;
                c.holdTicks = 30; // держим пик 1 секунду
            } else if (c.holdTicks > 0){
                --c.holdTicks;
            } else {
                c.holdDb = juce::jmax(c.holdDb - 1.0f, floorDb);
            }
        }

        // красный горит, пока удерживается пик >= 0 dB (около секунды после последнего превышения)
        clipping = juce::jmax(channels[0].holdDb, channels[1].holdDb) >= 0.0f;

        // число повторяет уровень полосы (с её спадом); для удержания пика замените levelDb на holdDb
        if (++textTicks >= textUpdateTicks){
            textTicks = 0;
            shownDb = staleTicks > 15 ? floorDb
                                      : juce::jmax(channels[0].levelDb, channels[1].levelDb);
        }
        repaint();
    }

    LevelSource& source;
    Channel channels[2];
    float shownDb = floorDb;
    bool clipping = false;
    int textTicks = 0;
    int staleTicks = 0;
    juce::uint32 lastCount = 0;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (LevelMeter)
};
