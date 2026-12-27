#pragma once
#include <JuceHeader.h>
#include <array>
#include <atomic>
#include "MixRegistry.h"

class NocturneEQAudioProcessor final : public juce::AudioProcessor
{
public:
    static constexpr int bandCount = 48;
    static constexpr int maxAudioChannels = 16;
    static constexpr int analyserBins = NocturneMixRegistry::spectrumBins;
    static constexpr int resonanceCandidateCount = 12;
    struct ResonanceCandidate {
        float frequencyHz = 0.0f;
        float peakDb = -120.0f;
        float prominenceDb = 0.0f;
        float qEstimate = 1.0f;
        float confidence = 0.0f;
    };
    NocturneEQAudioProcessor();
    ~NocturneEQAudioProcessor() override;
    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;
    bool isBusesLayoutSupported(const BusesLayout&) const override;
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return {}; }
    void changeProgramName(int, const juce::String&) override {}
    void getStateInformation(juce::MemoryBlock&) override;
    void setStateInformation(const void*, int) override;
    juce::AudioProcessorValueTreeState parameters;
    float getSpectrumBin(int index) const noexcept { return spectrum[static_cast<size_t>(juce::jlimit(0, analyserBins - 1, index))].load(std::memory_order_relaxed); }
    int getMixSlot() const noexcept { return mixHandle.slot; }
    std::uint32_t getMixInstanceId() const noexcept { return mixHandle.id; }
    static std::uint32_t getMixInstanceIdAt(int slot) noexcept { return NocturneMixRegistry::instanceId(slot); }
    static float getMixSpectrumBin(int slot, int index) noexcept { return NocturneMixRegistry::spectrumAt(slot, index); }
    float getResponseDbAt(float frequencyHz) const noexcept;
    void setResonanceLearning(bool enabled) noexcept;
    bool isResonanceLearning() const noexcept { return resonanceLearning.load(std::memory_order_relaxed); }
    bool didResonanceLearningAutoStop() const noexcept { return resonanceAutoStopped.load(std::memory_order_relaxed); }
    int getResonanceCandidateCount() const noexcept { return resonancePublishedCount.load(std::memory_order_relaxed); }
    ResonanceCandidate getResonanceCandidate(int index) const noexcept;
    void clearResonanceCandidates() noexcept;
    void setResonanceNotchPreview(int index, bool enabled) noexcept;
    void setResonanceSolo(int index) noexcept;
    float getInputPeak() const noexcept { return inputPeak.load(std::memory_order_relaxed); }
    float getOutputPeak() const noexcept { return outputPeak.load(std::memory_order_relaxed); }
    float getInputChannelPeak(int channel) const noexcept { return inputChannelPeak[(size_t)juce::jlimit(0, 1, channel)].load(std::memory_order_relaxed); }
    float getOutputChannelPeak(int channel) const noexcept { return outputChannelPeak[(size_t)juce::jlimit(0, 1, channel)].load(std::memory_order_relaxed); }
    std::atomic<float>* globalBypass = nullptr;
    std::atomic<float>* outputGainDb = nullptr;
    std::atomic<float>* globalChannelMode = nullptr;
    std::atomic<float>* analyzerSource = nullptr;
    std::atomic<float>* analyzerSmoothing = nullptr;
    std::atomic<float>* phaseMode = nullptr;
    std::atomic<bool> analyzerEnabled{true};
    std::atomic<int> learnedMidiCC{-1}, midiCCValue{-1}, midiCCCounter{0};
private:
    struct Coefficients { float b0=1, b1=0, b2=0, a1=0, a2=0; };
    struct ChannelState {
        float z1=0, z2=0;
        float process(float x, const Coefficients& c) noexcept {
            const float y=c.b0*x+z1; z1=c.b1*x-c.a1*y+z2; z2=c.b2*x-c.a2*y; return y;
        }
        void reset() noexcept { z1=z2=0; }
    };
    struct Band {
        std::atomic<float>* enabled=nullptr; std::atomic<float>* frequency=nullptr;
        std::atomic<float>* gain=nullptr; std::atomic<float>* q=nullptr;
        std::atomic<float>* type=nullptr; std::atomic<float>* channel=nullptr;
        std::atomic<float>* slope=nullptr;
        std::atomic<float>* dynamicEnabled=nullptr; std::atomic<float>* threshold=nullptr;
        std::atomic<float>* range=nullptr; std::atomic<float>* attack=nullptr; std::atomic<float>* release=nullptr;
        std::array<float,maxAudioChannels> detectorEnvelope{};
        std::array<ChannelState,maxAudioChannels> detectorState{};
        Coefficients detectorCoefficients{};
        float attackCoefficient=0.0f, releaseCoefficient=0.0f;
        bool dynamicActive=false;
        std::array<Coefficients,4> current{}, target{};
        std::array<std::array<ChannelState,4>,maxAudioChannels> stageState{};
        int activeStages=1;
        float lastFrequency=-1, lastGain=999, lastQ=-1, lastType=-1, lastSlope=-1, lastDynamicGain=999;
        bool wasEnabled=false;
    };
    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();
    static Coefficients makeCoefficients(double, float, float, float, int) noexcept;
    void updateBand(Band&) noexcept;
    void pushAnalyserSamples(const float*, const float*, int) noexcept;
    void performAnalysis() noexcept;
    void analyseResonances() noexcept;
    void publishResonanceCandidates() noexcept;
    void rebuildLinearPhaseKernel() noexcept;
    std::array<Band,bandCount> bands{};
    double currentSampleRate=44100.0;
    juce::dsp::FFT fft{12};
    juce::dsp::WindowingFunction<float> window{4096, juce::dsp::WindowingFunction<float>::hann};
    std::array<float,8192> fftBuffer{};
    std::array<float,4096> analysisFifo{};
    int analysisFifoIndex=0;
    std::array<std::atomic<float>,analyserBins> spectrum{};
    static constexpr int resonanceFftBins = 2049;
    std::atomic<bool> resonanceLearning{false}, resonanceResetRequested{false}, resonanceAutoStopped{false};
    int resonanceAnalysisFrames = 0;
    std::array<float,resonanceFftBins> resonanceProminenceSum{};
    std::array<float,resonanceFftBins> resonancePeakSum{};
    std::array<float,resonanceFftBins> resonanceFrequencySum{};
    std::array<float,resonanceFftBins> resonanceQSum{};
    std::array<int,resonanceFftBins> resonanceHitCount{};
    std::array<std::atomic<float>,resonanceCandidateCount> resonanceFrequencyPublished{};
    std::array<std::atomic<float>,resonanceCandidateCount> resonancePeakPublished{};
    std::array<std::atomic<float>,resonanceCandidateCount> resonanceProminencePublished{};
    std::array<std::atomic<float>,resonanceCandidateCount> resonanceQPublished{};
    std::array<std::atomic<float>,resonanceCandidateCount> resonanceConfidencePublished{};
    std::atomic<int> resonancePublishedCount{0};
    std::array<std::atomic<bool>, resonanceCandidateCount> resonancePreviewEnabled{};
    std::atomic<int> resonanceSoloIndex{-1};
    std::array<std::array<ChannelState, resonanceCandidateCount>, maxAudioChannels> resonancePreviewState{};
    std::array<ChannelState, maxAudioChannels> resonanceSoloState{};
    static constexpr int linearPhaseTaps=513;
    juce::dsp::FFT linearFFT{10};
    std::array<float,2048> linearFFTBuffer{};
    std::array<float,linearPhaseTaps> linearPhaseKernel{};
    std::array<std::array<float,linearPhaseTaps>,maxAudioChannels> linearPhaseHistory{};
    std::array<int,maxAudioChannels> linearPhaseWrite{};
    std::atomic<bool> linearPhaseDirty{true};
    int lastPhaseMode=-1;
    NocturneMixRegistry::Handle mixHandle{};
    std::atomic<float> inputPeak { 0.0f }, outputPeak { 0.0f };
     std::array<std::atomic<float>, 2> inputChannelPeak{{0.0f, 0.0f}}, outputChannelPeak{{0.0f, 0.0f}};
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(NocturneEQAudioProcessor)
};