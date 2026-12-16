#pragma once
#include <JuceHeader.h>
#include "../DSP/LevelSource.h"
#include "Theme.h"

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
        Theme::drawCentered(g, Theme::signedText(shownDb, floorDb),
                            { 0.0f, Theme::digitTop, Theme::colWidth, 28.0f }, textColour);
    }

private:
    static constexpr int textUpdateTicks = 5; // число обновляется раз в 3 тика (30 Гц) = 10 раз в секунду

    struct Channel{
        float levelDb = floorDb;
        float holdDb = floorDb;
        int holdTicks = 0;
    };

    // цвета по уровню: -24 dB и тише почти чёрный, -6 синий, -3 светлее, 0 dB и выше тёмно-красный
    static juce::ColourGradient makeGradient(){
        const juce::Colour atMinus24 { 0xFF050914 };
        const juce::Colour atMinus6  { 0xFF0740CF };
        const juce::Colour atMinus3  { 0xFF3A6BE9 };
        const juce::Colour atZero    { 0xFF750909 };

        const float yZero = dbToY(0.0f);
        const float yLow = dbToY(-24.0f);
        const float span = yLow - yZero;
        juce::ColourGradient gradient(atZero, 0.0f, yZero, atMinus24, 0.0f, yLow, false);
        gradient.addColour((dbToY(-3.0f) - yZero) / span, atMinus3);
        gradient.addColour((dbToY(-6.0f) - yZero) / span, atMinus6);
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
