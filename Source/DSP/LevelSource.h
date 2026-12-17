#pragma once
#include <JuceHeader.h>
#include <atomic>
#include <cmath>

// Уровень сигнала: аудиопоток пишет, интерфейс читает (без блокировок)
class LevelSource{
public:
    void prepare(double newSampleRate){
        sampleRate = newSampleRate;
        meanSquare = 0.0f;
        for (auto& p : peaks)
            p.store(0.0f);
        rms.store(0.0f);
    }

    void measure(const juce::AudioBuffer<float>& buffer, int numChannels){
        const int numSamples = buffer.getNumSamples();
        numChannels = juce::jmin(numChannels, buffer.getNumChannels());
        if (numChannels <= 0 || numSamples <= 0)
            return;

        // пик отдельно для L и R (в моно обе полосы показывают один канал)
        for (int side = 0; side < 2; ++side){
            const int channel = juce::jmin(side, numChannels - 1);
            const float blockPeak = buffer.getMagnitude(channel, 0, numSamples);

            // копим максимум, пока интерфейс его не заберёт
            float previous = peaks[side].load();
            while (previous < blockPeak && ! peaks[side].compare_exchange_weak(previous, blockPeak)) {}
        }

        float blockSquare = 0.0f;
        for (int channel = 0; channel < numChannels; ++channel){
            const float channelRms = buffer.getRMSLevel(channel, 0, numSamples);
            blockSquare += channelRms * channelRms;
        }
        blockSquare /= (float) numChannels;

        // усреднение с постоянной времени 300 мс, не зависит от размера буфера
        const auto keep = (float) std::exp(-numSamples / (sampleRate * 0.5));
        meanSquare = keep * meanSquare + (1.0f - keep) * blockSquare;
        rms.store(std::sqrt(meanSquare));

        blockCount.fetch_add(1);
    }

    float takePeak(int side) { return peaks[side].exchange(0.0f); }
    float getRms() const { return rms.load(); }
    juce::uint32 getBlockCount() const { return blockCount.load(); }

private:
    double sampleRate = 44100.0;
    float meanSquare = 0.0f;
    std::atomic<float> peaks[2] { { 0.0f }, { 0.0f } };
    std::atomic<float> rms { 0.0f };
    std::atomic<juce::uint32> blockCount { 0 };
};
