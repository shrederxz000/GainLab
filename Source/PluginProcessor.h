#pragma once
#include <JuceHeader.h>
#include "DSP/GainProcessor.h"
#include "DSP/LevelSource.h"
#include "Parameters/PluginParameters.h"

class GainLabAudioProcessor  : public juce::AudioProcessor{
public:
    GainLabAudioProcessor();
    ~GainLabAudioProcessor() override;
    juce::AudioProcessorValueTreeState& getParameters(){return parameters;}
    LevelSource& getInputLevel(){return inputLevel;}
    LevelSource& getOutputLevel(){return outputLevel;}
    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;
   #ifndef JucePlugin_PreferredChannelConfigurations
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
   #endif
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override;
    const juce::String getName() const override;
    bool acceptsMidi() const override;
    bool producesMidi() const override;
    bool isMidiEffect() const override;
    double getTailLengthSeconds() const override;
    int getNumPrograms() override;
    int getCurrentProgram() override;
    void setCurrentProgram (int index) override;
    const juce::String getProgramName (int index) override;
    void changeProgramName (int index, const juce::String& newName) override;
    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

private:
    GainProcessor gainProcessor;
    LevelSource inputLevel;
    LevelSource outputLevel;
    juce::AudioProcessorValueTreeState parameters;
    std::atomic<float>* gainParameter = nullptr;
    std::atomic<float>* panParameter = nullptr;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (GainLabAudioProcessor)
};
