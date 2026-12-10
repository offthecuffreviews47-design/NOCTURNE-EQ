#pragma once

#include <JuceHeader.h>
#include <array>
#include <atomic>

class NocturneEQAudioProcessor final : public juce::AudioProcessor
{
public:
    static constexpr int bandCount = 24;

    NocturneEQAudioProcessor();
    ~NocturneEQAudioProcessor() override = default;

    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;
    bool isBusesLayoutSupported(const BusesLayout& layouts) const override;
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return {}; }
    void changeProgramName(int, const juce::String&) override {}

    void getStateInformation(juce::MemoryBlock& destData) override;
    void setStateInformation(const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState parameters;

private:
    struct Coefficients
    {
        float b0 = 1.0f, b1 = 0.0f, b2 = 0.0f;
        float a1 = 0.0f, a2 = 0.0f;
    };

    struct ChannelState
    {
        float z1 = 0.0f, z2 = 0.0f;
        float process(float input, const Coefficients& c) noexcept
        {
            const float output = c.b0 * input + z1;
            z1 = c.b1 * input - c.a1 * output + z2;
            z2 = c.b2 * input - c.a2 * output;
            return output;
        }
        void reset() noexcept { z1 = z2 = 0.0f; }
    };

    struct Band
    {
        std::atomic<float>* enabled = nullptr;
        std::atomic<float>* frequency = nullptr;
        std::atomic<float>* gain = nullptr;
        std::atomic<float>* q = nullptr;
        Coefficients coefficients;
        std::array<ChannelState, 2> state {};
        float lastFrequency = -1.0f;
        float lastGain = 999.0f;
        float lastQ = -1.0f;
        bool wasEnabled = false;
    };

    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();
    static Coefficients makePeakingCoefficients(double sampleRate, float frequency,
                                                 float gainDb, float q) noexcept;
    void updateBand(Band& band) noexcept;

    std::array<Band, bandCount> bands {};
    double currentSampleRate = 44100.0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(NocturneEQAudioProcessor)
};
