#pragma once
#include <JuceHeader.h>

namespace PluginParameters{
    inline constexpr auto gainId = "gain";
    inline constexpr auto panId = "pan";
    inline constexpr float minGainDb = -60.0f;   // это значение и всё ниже = -Inf (тишина)
    inline constexpr float maxGainDb = 24.0f;

    inline juce::AudioProcessorValueTreeState::ParameterLayout createLayout(){
        auto gainAttributes = juce::AudioParameterFloatAttributes()
            .withLabel("dB")
            .withStringFromValueFunction([](float value, int) -> juce::String {
                if (value <= minGainDb)
                    return "-Inf";
                return juce::String(value, 1);
            })
            .withValueFromStringFunction([](const juce::String& text) -> float {
                if (text.containsIgnoreCase("-inf"))
                    return minGainDb;
                return text.getFloatValue();
            });

        // панорама: -100 = полностью влево, 0 = центр, +100 = полностью вправо
        auto panAttributes = juce::AudioParameterFloatAttributes()
            .withStringFromValueFunction([](float value, int) -> juce::String {
                const int percent = juce::roundToInt(value);
                if (percent == 0)
                    return "C";
                if (percent <= -100)
                    return "L";
                if (percent >= 100)
                    return "R";
                return (percent < 0 ? "L" : "R") + juce::String(std::abs(percent));
            })
            .withValueFromStringFunction([](const juce::String& text) -> float {
                const auto trimmed = text.trim();
                if (trimmed.startsWithIgnoreCase("l")){
                    const auto rest = trimmed.substring(1).trim();
                    return rest.isEmpty() ? -100.0f : -(float) rest.getIntValue();
                }
                if (trimmed.startsWithIgnoreCase("r")){
                    const auto rest = trimmed.substring(1).trim();
                    return rest.isEmpty() ? 100.0f : (float) rest.getIntValue();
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
                juce::NormalisableRange<float> { minGainDb, maxGainDb, 0.1f },
                0.0f,
                gainAttributes
            )
        );
        layout.add(
            std::make_unique<juce::AudioParameterFloat>(
                juce::ParameterID { panId, 1 },
                "Pan",
                juce::NormalisableRange<float> { -100.0f, 100.0f, 1.0f },
                0.0f,
                panAttributes
            )
        );
        return layout;
    }
}
