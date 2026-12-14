#pragma once
#include <JuceHeader.h>
#include "PluginProcessor.h"
#include <vector>

class NocturneInterfaceLookAndFeel final : public juce::LookAndFeel_V4 {
public:
    void drawButtonBackground(juce::Graphics& g, juce::Button& button, const juce::Colour&,
                              bool highlighted, bool down) override {
        auto r=button.getLocalBounds().toFloat().reduced(1.0f);
        const bool toggled=button.getToggleState();
        auto fill=toggled?juce::Colour(0xff342044):juce::Colour(0xff17151e);
        if(down) fill=juce::Colour(0xff56366d);
        else if(highlighted) fill=toggled?juce::Colour(0xff49305c):juce::Colour(0xff26212e);
        g.setColour(fill); g.fillRoundedRectangle(r,5.0f);
        g.setColour(toggled?juce::Colour(0xffbd8bf0):juce::Colour(0xff393441));
        g.drawRoundedRectangle(r,5.0f,toggled?1.35f:0.8f);
        if(toggled){g.setColour(juce::Colour(0xffc99af8).withAlpha(0.16f));g.fillRoundedRectangle(r.reduced(2.0f),4.0f);}
    }
    void drawButtonText(juce::Graphics& g, juce::TextButton& button, bool, bool) override {
        auto c=button.getToggleState()?juce::Colour(0xfffff4ff):juce::Colour(0xffc9c1d0);
        g.setColour(c);g.setFont(juce::Font(juce::FontOptions(9.5f,juce::Font::bold)));
        g.drawFittedText(button.getButtonText(),button.getLocalBounds().reduced(5,1),juce::Justification::centred,1);
    }
    void drawComboBox(juce::Graphics& g,int w,int h,bool,int,int,int,int,juce::ComboBox&) override {
        auto r=juce::Rectangle<float>(0.5f,0.5f,(float)w-1.0f,(float)h-1.0f);
        g.setColour(juce::Colour(0xff121018));g.fillRoundedRectangle(r,4.0f);
        g.setColour(juce::Colour(0xff4a3a55));g.drawRoundedRectangle(r,4.0f,0.8f);
        juce::Path arrow;const float x=w-13.0f,y=h*0.5f;
        arrow.startNewSubPath(x-3.0f,y-1.5f);arrow.lineTo(x,y+2.0f);arrow.lineTo(x+3.0f,y-1.5f);
        g.setColour(juce::Colour(0xffbd8bf0));g.strokePath(arrow,juce::PathStrokeType(1.2f));
    }
    void drawLinearSlider(juce::Graphics& g,int x,int y,int w,int h,float pos,float,float,
                          juce::Slider::SliderStyle,juce::Slider&) override {
        const float cy=y+h*0.5f;
        g.setColour(juce::Colour(0xff292431));g.fillRoundedRectangle((float)x,cy-2.0f,(float)w,4.0f,2.0f);
        g.setColour(juce::Colour(0xffa76cdb));g.fillRoundedRectangle((float)x,cy-2.0f,juce::jmax(0.0f,pos-(float)x),4.0f,2.0f);
        g.setColour(juce::Colour(0xfff0ddff));g.fillEllipse(pos-4.0f,cy-4.0f,8.0f,8.0f);
    }
};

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
    juce::Image logoImage, headerImage;
    NocturneInterfaceLookAndFeel interfaceLookAndFeel;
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
