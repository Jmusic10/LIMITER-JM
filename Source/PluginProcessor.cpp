#include "PluginProcessor.h"
#include "PluginEditor.h"

using APVTS = juce::AudioProcessorValueTreeState;

APVTS::ParameterLayout LimiterJMProcessor::createLayout()
{
    APVTS::ParameterLayout layout;
    auto add = [&layout] (const char* id, const char* name, float lo, float hi,
                          float step, float def, const char* unit, float centre = 0.0f)
    {
        juce::NormalisableRange<float> range (lo, hi, step);
        if (centre > 0.0f) range.setSkewForCentre (centre);
        const int decimals = step < 0.5f ? 1 : 0;
        const bool sign = juce::String (id) == "gain";
        layout.add (std::make_unique<juce::AudioParameterFloat> (
            juce::ParameterID { id, 1 }, name, range, def,
            juce::AudioParameterFloatAttributes()
                .withLabel (unit)
                .withStringFromValueFunction ([decimals, sign] (float v, int)
                {
                    auto s = decimals ? juce::String (v, 1) : juce::String (juce::roundToInt (v));
                    return sign && v > 0.0f ? "+" + s : s;
                })));
    };
    add ("gain",      "Gain",      -24.0f,  24.0f, 0.1f,  6.0f, "dB");
    add ("ceiling",   "Ceiling",    -3.0f,   0.0f, 0.1f, -0.1f, "dB");
    add ("release",   "Release",    10.0f, 500.0f, 1.0f, 60.0f, "ms", 70.0f);
    add ("lookahead", "Lookahead",   0.0f,   5.0f, 0.1f,  1.0f, "ms", 1.2f);
    layout.add (std::make_unique<juce::AudioParameterBool> (
        juce::ParameterID { "softknee", 1 }, "Soft Knee", true));
    return layout;
}

LimiterJMProcessor::LimiterJMProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput ("Input", juce::AudioChannelSet::stereo(), true)
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "LimiterJM", createLayout())
{
    gain      = apvts.getRawParameterValue ("gain");
    ceiling   = apvts.getRawParameterValue ("ceiling");
    release   = apvts.getRawParameterValue ("release");
    lookahead = apvts.getRawParameterValue ("lookahead");
    knee      = apvts.getRawParameterValue ("softknee");
}

void LimiterJMProcessor::prepareToPlay (double sampleRate, int)
{
    dsp.prepare (sampleRate);
    setLatencySamples (dsp.getLatency());
    gainSmooth.reset (sampleRate, 0.02);
    ceilingSmooth.reset (sampleRate, 0.02);
    gainSmooth.setCurrentAndTargetValue (juce::Decibels::decibelsToGain (gain->load()));
    ceilingSmooth.setCurrentAndTargetValue (juce::Decibels::decibelsToGain (ceiling->load()));
}

bool LimiterJMProcessor::isBusesLayoutSupported (const BusesLayout& l) const
{
    const auto in = l.getMainInputChannelSet();
    return in == l.getMainOutputChannelSet()
        && (in == juce::AudioChannelSet::mono() || in == juce::AudioChannelSet::stereo());
}

void LimiterJMProcessor::pushPeak (int i, float value)
{
    auto old = meters[i].load();
    while (value > old && ! meters[i].compare_exchange_weak (old, value)) {}
}

void LimiterJMProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    const int n = buffer.getNumSamples(), channels = juce::jmin (2, buffer.getNumChannels());
    if (channels == 0 || n == 0) return;

    dsp.setParameters (lookahead->load(), release->load(), knee->load() > 0.5f);
    gainSmooth.setTargetValue (juce::Decibels::decibelsToGain (gain->load()));
    ceilingSmooth.setTargetValue (juce::Decibels::decibelsToGain (ceiling->load()));

    auto* left = buffer.getWritePointer (0);
    auto* right = channels > 1 ? buffer.getWritePointer (1) : nullptr;
    float peak[4] {};

    for (int i = 0; i < n; ++i)
    {
        float l = std::isfinite (left[i]) ? left[i] : 0.0f;
        float r = right != nullptr && std::isfinite (right[i]) ? right[i] : (right != nullptr ? 0.0f : l);
        peak[0] = juce::jmax (peak[0], std::abs (l));
        peak[1] = juce::jmax (peak[1], std::abs (r));

        const float g = gainSmooth.getNextValue();
        l *= g;
        r *= g;
        dsp.process (l, r, ceilingSmooth.getNextValue());

        peak[2] = juce::jmax (peak[2], std::abs (l));
        peak[3] = juce::jmax (peak[3], std::abs (r));
        left[i] = l;
        if (right != nullptr) right[i] = r;
    }
    for (int i = 0; i < 4; ++i) pushPeak (i, peak[i]);
}

// En bypass se conserva el retardo para no romper la compensación de latencia.
void LimiterJMProcessor::processBlockBypassed (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    const int channels = juce::jmin (2, buffer.getNumChannels());
    if (channels == 0) return;
    for (int i = 0; i < buffer.getNumSamples(); ++i)
    {
        float l = buffer.getSample (0, i), r = buffer.getSample (channels - 1, i);
        dsp.process (l, r, 1.0e9f);
        buffer.setSample (0, i, l);
        if (channels > 1) buffer.setSample (1, i, r);
    }
}

void LimiterJMProcessor::setCurrentProgram (int index)
{
    if (! juce::isPositiveAndBelow (index, numPresets)) return;
    currentPreset = index;
    const auto& p = factoryPresets[index];
    auto set = [this] (const char* id, float value)
    {
        auto* param = apvts.getParameter (id);
        param->beginChangeGesture();
        param->setValueNotifyingHost (param->convertTo0to1 (value));
        param->endChangeGesture();
    };
    set ("gain", p.gain);
    set ("ceiling", p.ceiling);
    set ("release", p.release);
    set ("lookahead", p.lookahead);
    set ("softknee", p.softKnee ? 1.0f : 0.0f);
}

const juce::String LimiterJMProcessor::getProgramName (int index)
{
    return juce::isPositiveAndBelow (index, numPresets) ? factoryPresets[index].name : "";
}

std::unique_ptr<juce::XmlElement> LimiterJMProcessor::createStateXml()
{
    auto xml = apvts.copyState().createXml();
    xml->setAttribute ("preset", currentPreset.load());
    xml->setAttribute ("uiScale", uiScale.load());
    return xml;
}

bool LimiterJMProcessor::restoreStateXml (const juce::XmlElement& xml)
{
    if (! xml.hasTagName (apvts.state.getType())) return false;
    currentPreset = juce::jlimit (-1, numPresets - 1, xml.getIntAttribute ("preset", -1));
    uiScale = juce::jlimit (100, 150, xml.getIntAttribute ("uiScale", 100));
    apvts.replaceState (juce::ValueTree::fromXml (xml));
    return true;
}

void LimiterJMProcessor::getStateInformation (juce::MemoryBlock& data)
{
    copyXmlToBinary (*createStateXml(), data);
}

void LimiterJMProcessor::setStateInformation (const void* data, int size)
{
    if (auto xml = getXmlFromBinary (data, size))
        restoreStateXml (*xml);
}

juce::AudioProcessorEditor* LimiterJMProcessor::createEditor() { return new LimiterJMEditor (*this); }

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new LimiterJMProcessor(); }
