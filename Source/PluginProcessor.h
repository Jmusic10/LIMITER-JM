#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include "LimiterDSP.h"

struct FactoryPreset
{
    const char* name;
    float gain, ceiling, release, lookahead;
    bool softKnee;
};

inline constexpr FactoryPreset factoryPresets[] {
    { "Drums",   4.0f, -0.3f,  40.0f, 0.5f, false },
    { "Guitar",  3.0f, -0.5f, 150.0f, 2.0f, true  },
    { "Bass",    3.0f, -0.5f, 220.0f, 3.0f, true  },
    { "Keys",    2.0f, -0.3f, 200.0f, 3.0f, true  },
    { "Vocals",  4.0f, -1.0f, 120.0f, 2.0f, true  },
    { "Mix Bus", 3.0f, -0.3f, 100.0f, 1.5f, true  },
    { "Default", 6.0f, -0.1f,  60.0f, 1.0f, true  },
};
inline constexpr int numPresets = 7, defaultPreset = 6;

class LimiterJMProcessor : public juce::AudioProcessor
{
public:
    LimiterJMProcessor();

    void prepareToPlay (double, int) override;
    void releaseResources() override {}
    void reset() override { dsp.reset(); }
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    void processBlockBypassed (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using juce::AudioProcessor::processBlock;
    using juce::AudioProcessor::processBlockBypassed;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "Limiter JM"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 0.005; }
    int getNumPrograms() override { return numPresets; }
    int getCurrentProgram() override { return currentPreset; }
    void setCurrentProgram (int) override;
    const juce::String getProgramName (int) override;
    void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    std::unique_ptr<juce::XmlElement> createStateXml();
    bool restoreStateXml (const juce::XmlElement&);

    juce::AudioProcessorValueTreeState apvts;
    std::atomic<float> meters[4] {}; // inL, inR, outL, outR (pico lineal)
    std::atomic<int> currentPreset { defaultPreset };
    std::atomic<int> uiScale { 100 };

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
    void pushPeak (int, float);

    LimiterDSP dsp;
    juce::SmoothedValue<float> gainSmooth, ceilingSmooth;
    std::atomic<float>* gain {};
    std::atomic<float>* ceiling {};
    std::atomic<float>* release {};
    std::atomic<float>* lookahead {};
    std::atomic<float>* knee {};
};
