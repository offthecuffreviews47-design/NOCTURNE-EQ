#include "PluginProcessor.h"

namespace
{
juce::String bandParameterId(int band, const juce::String& suffix)
{
    return "band" + juce::String(band + 1) + "_" + suffix;
}
}

NocturneEQAudioProcessor::NocturneEQAudioProcessor()
    : AudioProcessor(BusesProperties()
          .withInput("Input", juce::AudioChannelSet::stereo(), true)
          .withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      parameters(*this, nullptr, "NOCTURNE_EQ_STATE", createParameterLayout())
{
    for (int i = 0; i < bandCount; ++i)
    {
        auto& band = bands[static_cast<size_t>(i)];
        band.enabled = parameters.getRawParameterValue(bandParameterId(i, "enabled"));
        band.frequency = parameters.getRawParameterValue(bandParameterId(i, "frequency"));
        band.gain = parameters.getRawParameterValue(bandParameterId(i, "gain"));
        band.q = parameters.getRawParameterValue(bandParameterId(i, "q"));
    }
}

juce::AudioProcessorValueTreeState::ParameterLayout
NocturneEQAudioProcessor::createParameterLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;
    for (int i = 0; i < bandCount; ++i)
    {
        const auto prefix = "Band " + juce::String(i + 1) + " ";
        const float defaultFrequency = juce::jlimit(20.0f, 20000.0f,
            20.0f * std::pow(1000.0f, static_cast<float>(i) / static_cast<float>(bandCount - 1)));
        layout.add(std::make_unique<juce::AudioParameterBool>(
            juce::ParameterID { bandParameterId(i, "enabled"), 1 }, prefix + "Enabled", false));
        layout.add(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID { bandParameterId(i, "frequency"), 1 }, prefix + "Frequency",
            juce::NormalisableRange<float>(20.0f, 20000.0f, 0.01f, 0.25f), defaultFrequency,
            juce::AudioParameterFloatAttributes().withLabel("Hz")));
        layout.add(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID { bandParameterId(i, "gain"), 1 }, prefix + "Gain",
            juce::NormalisableRange<float>(-24.0f, 24.0f, 0.01f), 0.0f,
            juce::AudioParameterFloatAttributes().withLabel("dB")));
        layout.add(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID { bandParameterId(i, "q"), 1 }, prefix + "Q",
            juce::NormalisableRange<float>(0.1f, 18.0f, 0.001f, 0.35f), 1.0f));
    }
    return layout;
}

void NocturneEQAudioProcessor::prepareToPlay(double sampleRate, int)
{
    currentSampleRate = sampleRate;
    for (auto& band : bands)
    {
        for (auto& channel : band.state)
            channel.reset();
        band.lastFrequency = -1.0f;
        band.wasEnabled = false;
    }
}

void NocturneEQAudioProcessor::releaseResources()
{
    for (auto& band : bands)
        for (auto& channel : band.state)
            channel.reset();
}

bool NocturneEQAudioProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const
{
    const auto& input = layouts.getMainInputChannelSet();
    const auto& output = layouts.getMainOutputChannelSet();
    if (input != output)
        return false;
    return input == juce::AudioChannelSet::mono() || input == juce::AudioChannelSet::stereo();
}

NocturneEQAudioProcessor::Coefficients
NocturneEQAudioProcessor::makePeakingCoefficients(double sampleRate, float frequency,
                                                    float gainDb, float q) noexcept
{
    const double f = juce::jlimit(10.0, sampleRate * 0.45, static_cast<double>(frequency));
    const double safeQ = juce::jlimit(0.1, 18.0, static_cast<double>(q));
    const double A = std::pow(10.0, static_cast<double>(gainDb) / 40.0);
    const double w0 = juce::MathConstants<double>::twoPi * f / sampleRate;
    const double alpha = std::sin(w0) / (2.0 * safeQ);
    const double cosw = std::cos(w0);
    const double a0 = 1.0 + alpha / A;

    Coefficients c;
    c.b0 = static_cast<float>((1.0 + alpha * A) / a0);
    c.b1 = static_cast<float>((-2.0 * cosw) / a0);
    c.b2 = static_cast<float>((1.0 - alpha * A) / a0);
    c.a1 = static_cast<float>((-2.0 * cosw) / a0);
    c.a2 = static_cast<float>((1.0 - alpha / A) / a0);
    return c;
}

void NocturneEQAudioProcessor::updateBand(Band& band) noexcept
{
    const bool enabled = band.enabled->load(std::memory_order_relaxed) > 0.5f;
    const float frequency = band.frequency->load(std::memory_order_relaxed);
    const float gain = band.gain->load(std::memory_order_relaxed);
    const float q = band.q->load(std::memory_order_relaxed);

    if (! enabled)
    {
        if (band.wasEnabled)
            for (auto& state : band.state)
                state.reset();
        band.wasEnabled = false;
        return;
    }

    if (! band.wasEnabled || frequency != band.lastFrequency ||
        gain != band.lastGain || q != band.lastQ)
    {
        band.coefficients = makePeakingCoefficients(currentSampleRate, frequency, gain, q);
        band.lastFrequency = frequency;
        band.lastGain = gain;
        band.lastQ = q;
        band.wasEnabled = true;
    }
}

void NocturneEQAudioProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    const int channels = juce::jmin(2, getTotalNumInputChannels());
    for (int channel = getTotalNumInputChannels(); channel < getTotalNumOutputChannels(); ++channel)
        buffer.clear(channel, 0, buffer.getNumSamples());

    for (auto& band : bands)
        updateBand(band);

    const int samples = buffer.getNumSamples();
    for (int channel = 0; channel < channels; ++channel)
    {
        auto* data = buffer.getWritePointer(channel);
        for (int sample = 0; sample < samples; ++sample)
        {
            float value = data[sample];
            for (auto& band : bands)
                if (band.wasEnabled)
                    value = band.state[static_cast<size_t>(channel)].process(value, band.coefficients);
            data[sample] = value;
        }
    }
}

juce::AudioProcessorEditor* NocturneEQAudioProcessor::createEditor()
{
    return new juce::GenericAudioProcessorEditor(*this);
}

void NocturneEQAudioProcessor::getStateInformation(juce::MemoryBlock& destData)
{
    const auto state = parameters.copyState();
    std::unique_ptr<juce::XmlElement> xml(state.createXml());
    copyXmlToBinary(*xml, destData);
}

void NocturneEQAudioProcessor::setStateInformation(const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xml(getXmlFromBinary(data, sizeInBytes));
    if (xml != nullptr && xml->hasTagName(parameters.state.getType()))
        parameters.replaceState(juce::ValueTree::fromXml(*xml));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new NocturneEQAudioProcessor();
}
