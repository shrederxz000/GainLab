#include "GainProcessor.h"
#include "../Parameters/PluginParameters.h"

namespace {
    float toLinear(float gainDb){
        // при gainDb <= minGainDb возвращает ровно 0
        return juce::Decibels::decibelsToGain(gainDb, PluginParameters::minGainDb);
    }

    // Баланс: в центре оба канала без изменений,
    // при сдвиге в сторону затихает противоположный канал (линейно до нуля)
    float leftFactor(float pan)  { return pan > 0.0f ? 1.0f - pan / 100.0f : 1.0f; }
    float rightFactor(float pan) { return pan < 0.0f ? 1.0f + pan / 100.0f : 1.0f; }
}

void GainProcessor::prepare(double sampleRate, float initialGainDb, float initialPan){
    for (auto* s : { &gain, &panLeft, &panRight })
        s->reset(sampleRate, rampSeconds);
    gain.setCurrentAndTargetValue(toLinear(initialGainDb));
    panLeft.setCurrentAndTargetValue(leftFactor(initialPan));
    panRight.setCurrentAndTargetValue(rightFactor(initialPan));
}

void GainProcessor::process(juce::AudioBuffer<float>& buffer){
    const int numSamples = buffer.getNumSamples();

    // моно: панорамы нет, только громкость
    if (buffer.getNumChannels() < 2){
        gain.applyGain(buffer, numSamples);
        panLeft.skip(numSamples);
        panRight.skip(numSamples);
        return;
    }

    auto* left = buffer.getWritePointer(0);
    auto* right = buffer.getWritePointer(1);
    for (int i = 0; i < numSamples; ++i){
        const float g = gain.getNextValue();
        left[i]  *= g * panLeft.getNextValue();
        right[i] *= g * panRight.getNextValue();
    }
}

void GainProcessor::setGainDb(float gainDb){
    gain.setTargetValue(toLinear(gainDb));
}

void GainProcessor::setPan(float pan){
    panLeft.setTargetValue(leftFactor(pan));
    panRight.setTargetValue(rightFactor(pan));
}
