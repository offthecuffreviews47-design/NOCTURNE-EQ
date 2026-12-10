#pragma once
#include <JuceHeader.h>
#include "PluginProcessor.h"

class NocturneEQAudioProcessorEditor final : public juce::AudioProcessorEditor, private juce::Timer {
public:
    explicit NocturneEQAudioProcessorEditor(NocturneEQAudioProcessor&);
    ~NocturneEQAudioProcessorEditor() override;
    void paint(juce::Graphics&) override;
    void resized() override;
private:
    class Graph final : public juce::Component {
    public:
        explicit Graph(NocturneEQAudioProcessorEditor& o) : owner(o) {}
        void paint(juce::Graphics&) override;
        void mouseDown(const juce::MouseEvent&) override;
        void mouseDrag(const juce::MouseEvent&) override;
        void mouseDoubleClick(const juce::MouseEvent&) override;
        void mouseWheelMove(const juce::MouseEvent&, const juce::MouseWheelDetails&) override;
    private:
        NocturneEQAudioProcessorEditor& owner;
    };
    void timerCallback() override;
    void selectBand(int);
    int hitBand(juce::Point<float>) const;
    void moveSelected(juce::Point<float>, bool adjustQ = false);
    void addBandAt(juce::Point<float>);
    void removeSelected();
    void resetSelected();
    void toggleAB();
    float frequencyToX(float) const;
    float xToFrequency(float) const;

    NocturneEQAudioProcessor& processor;
    Graph graph;
    juce::Image logoImage;
    juce::ImageComponent logo;
    juce::Label bandLabel, fLabel, gLabel, qLabel, outLabel, footer;
    juce::ComboBox bandPicker, type;
    juce::Slider freq, gain, q, output;
    juce::ToggleButton active, bypass, analyzer, mixView, freezeSpectrum;
    juce::TextButton addButton{"＋ ADD BAND"}, deleteButton{"DELETE"}, resetButton{"RESET BAND"}, abButton{"A / B"};
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> fa, ga, qa, outAttach;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> ta;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> ea, bypassAttach;
    juce::ValueTree snapshotA, snapshotB;
    bool abInitialised = false, showingB = false, analyzerEnabled = true, mixViewEnabled = false, spectrumFrozen = false;
    std::array<float, NocturneEQAudioProcessor::analyserBins> frozenSpectrum{};
    std::array<float, NocturneEQAudioProcessor::analyserBins> peakHold{};
    int selected = 0;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(NocturneEQAudioProcessorEditor)
};
