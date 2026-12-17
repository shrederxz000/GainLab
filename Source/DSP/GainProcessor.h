#pragma once
#include <JuceHeader.h>

class GainProcessor{
public:
    void prepare(double sampleRate, float initialGainDb, float initialPan);
    void process(juce::AudioBuffer<float>& buffer);
    void setGainDb(float gainDb);
    void setPan(float pan); // -100 (L) ... 0 (C) ... +100 (R)
private:
    static constexpr double rampSeconds = 0.02; // 20 мс
    using Smoothed = juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear>;
    Smoothed gain { 1.0f };
    Smoothed panLeft { 1.0f };
    Smoothed panRight { 1.0f };
};
