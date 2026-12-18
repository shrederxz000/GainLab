#pragma once
#include <JuceHeader.h>

namespace PluginParameters{
    inline constexpr auto gainId = "gain";
    inline constexpr auto panId = "pan";
    inline constexpr float minGainDb = -60.0f;   // это значение и всё ниже = -Inf (тишина)
    inline constexpr float maxGainDb = 24.0f;

    // Дробные значения: шаг фейдеров и число знаков после запятой в окне.
    // 1 знак = шаг 0.1, 2 знака = шаг 0.01 (меняйте оба значения вместе)
    inline constexpr int displayDecimals = 1;
    inline constexpr float valueStep = 0.1f;

    inline juce::AudioProcessorValueTreeState::ParameterLayout createLayout(){
        auto gainAttributes = juce::AudioParameterFloatAttributes()
            .withLabel("dB")
            .withStringFromValueFunction([](float value, int) -> juce::String {
                if (value <= minGainDb)
                    return "-Inf";
                return juce::String(value, displayDecimals);
            })
            .withValueFromStringFunction([](const juce::String& text) -> float {
                if (text.containsIgnoreCase("-inf"))
                    return minGainDb;
                return text.getFloatValue();
            });

        // панорама: -100 = полностью влево, 0 = центр, +100 = полностью вправо
        auto panAttributes = juce::AudioParameterFloatAttributes()
            .withStringFromValueFunction([](float value, int) -> juce::String {
                const float scale = std::pow(10.0f, (float) displayDecimals);
                const float v = std::round(value * scale) / scale;
                if (v == 0.0f)
                    return "C";
                if (v <= -100.0f)
                    return "L";
                if (v >= 100.0f)
                    return "R";
                return (v < 0.0f ? "L" : "R") + juce::String(std::abs(v), displayDecimals);
            })
            .withValueFromStringFunction([](const juce::String& text) -> float {
                const auto trimmed = text.trim();
                if (trimmed.startsWithIgnoreCase("l")){
                    const auto rest = trimmed.substring(1).trim();
                    return rest.isEmpty() ? -100.0f : -rest.getFloatValue();
                }
                if (trimmed.startsWithIgnoreCase("r")){
                    const auto rest = trimmed.substring(1).trim();
                    return rest.isEmpty() ? 100.0f : rest.getFloatValue();
                }
                if (trimmed.startsWithIgnoreCase("c"))
                    return 0.0f;
                return trimmed.getFloatValue();
            });

        juce::AudioProcessorValueTreeState::ParameterLayout layout;
        layout.add(
            std::make_unique<juce::AudioParameterFloat>(
                juce::ParameterID { gainId, 1 },
                "Gain",
                juce::NormalisableRange<float> { minGainDb, maxGainDb, valueStep },
                0.0f,
                gainAttributes
            )
        );
        layout.add(
            std::make_unique<juce::AudioParameterFloat>(
                juce::ParameterID { panId, 1 },
                "Pan",
                juce::NormalisableRange<float> { -100.0f, 100.0f, valueStep },
                0.0f,
                panAttributes
            )
        );
        return layout;
    }
}
