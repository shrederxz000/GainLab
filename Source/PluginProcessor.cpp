#include "PluginProcessor.h"
#include "PluginEditor.h"

GainLabAudioProcessor::GainLabAudioProcessor()
#ifndef JucePlugin_PreferredChannelConfigurations
    : AudioProcessor(
        BusesProperties()
            #if ! JucePlugin_IsMidiEffect
                #if ! JucePlugin_IsSynth
                    .withInput("Input",juce::AudioChannelSet::stereo(),true)
                #endif
                    .withOutput("Output",juce::AudioChannelSet::stereo(),true)
            #endif
    ),
#endif
    parameters(*this,nullptr,"Parameters",PluginParameters::createLayout()) {
    gainParameter = parameters.getRawParameterValue(PluginParameters::gainId);
    panParameter = parameters.getRawParameterValue(PluginParameters::panId);
}

GainLabAudioProcessor::~GainLabAudioProcessor(){}

const juce::String GainLabAudioProcessor::getName() const {return JucePlugin_Name;}

bool GainLabAudioProcessor::acceptsMidi() const{
   #if JucePlugin_WantsMidiInput
    return true;
   #else
    return false;
   #endif
}

bool GainLabAudioProcessor::producesMidi() const{
   #if JucePlugin_ProducesMidiOutput
    return true;
   #else
    return false;
   #endif
}

bool GainLabAudioProcessor::isMidiEffect() const{
   #if JucePlugin_IsMidiEffect
    return true;
   #else
    return false;
   #endif
}

double GainLabAudioProcessor::getTailLengthSeconds() const{return 0.0;}

int GainLabAudioProcessor::getNumPrograms(){return 1;}

int GainLabAudioProcessor::getCurrentProgram(){return 0;}

void GainLabAudioProcessor::setCurrentProgram (int index){juce::ignoreUnused(index);}

const juce::String GainLabAudioProcessor::getProgramName (int index){juce::ignoreUnused(index); return {};}

void GainLabAudioProcessor::changeProgramName (int index, const juce::String& newName){juce::ignoreUnused(index, newName);}

void GainLabAudioProcessor::prepareToPlay(double sampleRate,int samplesPerBlock){
    juce::ignoreUnused(samplesPerBlock);
    // стартуем сразу с текущего значения, без "въезда" от 0 dB
    gainProcessor.prepare(sampleRate, gainParameter->load(), panParameter->load());
    inputLevel.prepare(sampleRate);
    outputLevel.prepare(sampleRate);
}

void GainLabAudioProcessor::releaseResources(){}

#ifndef JucePlugin_PreferredChannelConfigurations
bool GainLabAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const {
  #if JucePlugin_IsMidiEffect
    juce::ignoreUnused (layouts);
    return true;
  #else
    if (layouts.getMainOutputChannelSet() != juce::AudioChannelSet::mono()
     && layouts.getMainOutputChannelSet() != juce::AudioChannelSet::stereo())
        return false;

   #if ! JucePlugin_IsSynth
    if (layouts.getMainOutputChannelSet() != layouts.getMainInputChannelSet())
        return false;
   #endif
    return true;
  #endif
}
#endif

void GainLabAudioProcessor::processBlock(
    juce::AudioBuffer<float>& buffer,
    juce::MidiBuffer& midiMessages
){
    juce::ScopedNoDenormals noDenormals;
    juce::ignoreUnused(midiMessages);
    const auto totalNumInputChannels = getTotalNumInputChannels();
    const auto totalNumOutputChannels = getTotalNumOutputChannels();
    for (auto channel = totalNumInputChannels;channel < totalNumOutputChannels;++channel){
        buffer.clear(channel, 0, buffer.getNumSamples());
    }
    inputLevel.measure(buffer, totalNumInputChannels);    // до gain
    gainProcessor.setGainDb(gainParameter->load());
    gainProcessor.setPan(panParameter->load());
    gainProcessor.process(buffer);
    outputLevel.measure(buffer, totalNumOutputChannels);  // после gain
}

bool GainLabAudioProcessor::hasEditor() const {return true;}

juce::AudioProcessorEditor* GainLabAudioProcessor::createEditor() {
    return new GainLabAudioProcessorEditor (*this);
}

void GainLabAudioProcessor::getStateInformation(juce::MemoryBlock& destData){
    auto state = parameters.copyState();
    std::unique_ptr<juce::XmlElement> xml(state.createXml());
    copyXmlToBinary(*xml, destData);
}

void GainLabAudioProcessor::setStateInformation(const void* data,int sizeInBytes){
    std::unique_ptr<juce::XmlElement> xml(getXmlFromBinary(data, sizeInBytes));
    if (xml != nullptr && xml->hasTagName(parameters.state.getType())){
        parameters.replaceState(juce::ValueTree::fromXml(*xml));
    }
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() {return new GainLabAudioProcessor();}
