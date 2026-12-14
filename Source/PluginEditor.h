#pragma once
#include <JuceHeader.h>
#include "PluginProcessor.h"
#include <vector>

class NocturneKnobLookAndFeel final : public juce::LookAndFeel_V4 {
public:
    void setImages(juce::Image on, juce::Image off) { knobOn = std::move(on); knobOff = std::move(off); }
    void setActive(bool active) noexcept { isActive = active; }
    void drawRotarySlider(juce::Graphics& g, int x, int y, int width, int height,
                          float sliderPos, float, float, juce::Slider&) override {
        const auto& image = isActive ? knobOn : knobOff;
        if (image.isValid()) {
            const float size = (float) juce::jmin(width, height);
            const float cx = x + width * 0.5f, cy = y + height * 0.5f;
            const float angle = (sliderPos - 0.5f) * juce::MathConstants<float>::twoPi;
            auto transform = juce::AffineTransform::translation(-image.getWidth() * 0.5f, -image.getHeight() * 0.5f)
                .scaled(size / image.getWidth(), size / image.getHeight())
                .rotated(angle).translated(cx, cy);
            g.drawImageTransformed(image, transform, false);
        }
    }
private:
    juce::Image knobOn, knobOff;
    bool isActive = true;
};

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
        void mouseUp(const juce::MouseEvent&) override;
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
    NocturneKnobLookAndFeel knobLookAndFeel;
    juce::ImageComponent logo;
    juce::Label bandLabel, fLabel, gLabel, qLabel, outLabel, footer;
    juce::ComboBox bandPicker, type, channelMode, bandChannel, analyzerSource, analyzerSmoothing, slope, phaseMode;
    juce::ToggleButton dynamicBand, midiLearn;
    juce::Slider dynThreshold,dynRange,dynAttack,dynRelease;
    juce::Slider freq, gain, q, output;
    juce::ToggleButton active, bypass, analyzer, mixView, freezeSpectrum, sketch;
    juce::TextButton addButton{"＋ ADD"}, deleteButton{"REMOVE"}, resetButton{"RESET"}, abButton{"A / B"}, grabButton{"SPECTRUM GRAB"}, captureReferenceButton{"CAPTURE REF"}, matchButton{"EQ MATCH"}, undoButton{"UNDO"}, redoButton{"REDO"};
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> fa, ga, qa, outAttach, thresholdAttach, rangeAttach, attackAttach, releaseAttach;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> ta, channelModeAttach, bandChannelAttach, analyzerSourceAttach, analyzerSmoothingAttach, slopeAttach, phaseModeAttach;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> ea, bypassAttach, dynamicAttach;
    juce::ValueTree snapshotA, snapshotB;
    bool abInitialised = false, showingB = false, analyzerEnabled = true, mixViewEnabled = false, spectrumFrozen = false, sketchEnabled = false;
    std::vector<juce::Point<float>> sketchPoints;
    std::array<float,NocturneEQAudioProcessor::analyserBins> referenceSpectrum{};
    bool referenceCaptured=false;
    std::vector<juce::ValueTree> undoStates,redoStates;
    juce::String lastStateXml;
    int historyTick=0, lastMidiCounter=0, lastLearnedCC=-1;
    void undoEdit(); void redoEdit(); void grabSpectrum(); void clearGrabbedBands(); void matchSpectrum();
    std::array<float, NocturneEQAudioProcessor::analyserBins> frozenSpectrum{};
    std::vector<int> grabbedBandIndices;
    std::array<float, NocturneEQAudioProcessor::analyserBins> peakHold{};
    int selected = 0;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(NocturneEQAudioProcessorEditor)
};
