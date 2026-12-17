#pragma once
#include <JuceHeader.h>
#include "PluginProcessor.h"
#include "UI/GainLabLookAndFeel.h"
#include "UI/LevelMeter.h"

// Слайдер с перевёрнутой осью: минимум (L) сверху, максимум (R) снизу
class InvertedSlider : public juce::Slider {
public:
    double proportionOfLengthToValue(double proportion) override{
        return juce::Slider::proportionOfLengthToValue(1.0 - proportion);
    }
    double valueToProportionOfLength(double value) override{
        return 1.0 - juce::Slider::valueToProportionOfLength(value);
    }
};

class GainLabAudioProcessorEditor  : public juce::AudioProcessorEditor {
public:
    GainLabAudioProcessorEditor (GainLabAudioProcessor&);
    ~GainLabAudioProcessorEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    GainLabLookAndFeel lookAndFeel; // должен жить дольше всех компонентов
    GainLabAudioProcessor& audioProcessor;
    juce::Slider gainSlider;
    InvertedSlider panSlider;
    LevelMeter inputMeter;
    LevelMeter outputMeter;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> gainAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> panAttachment;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (GainLabAudioProcessorEditor)
};
