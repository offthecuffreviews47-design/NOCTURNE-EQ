#pragma once
#include <JuceHeader.h>
#include "PluginProcessor.h"
#include <vector>

class NocturneInterfaceLookAndFeel final : public juce::LookAndFeel_V4 {
public:
    void setAssets(const char* buttonData, int buttonSize, const char* dropdownData, int dropdownSize) {
        if (auto xml = juce::XmlDocument::parse(juce::String::fromUTF8(buttonData, buttonSize))) buttonAsset = juce::Drawable::createFromSVG(*xml);
        if (auto xml = juce::XmlDocument::parse(juce::String::fromUTF8(dropdownData, dropdownSize))) dropdownAsset = juce::Drawable::createFromSVG(*xml);
    }
    void drawButtonBackground(juce::Graphics& g, juce::Button& button, const juce::Colour&, bool highlighted, bool down) override {
        auto r=button.getLocalBounds().toFloat().reduced(1.0f);
        if(buttonAsset) buttonAsset->drawWithin(g,r,juce::RectanglePlacement::stretchToFit,1.0f); else {g.setColour(juce::Colour(0xff17131f));g.fillRoundedRectangle(r,7.0f);}
        if(down||highlighted||button.getToggleState()){g.setColour(juce::Colour(0xffd8b4ff).withAlpha(down?0.20f:0.10f));g.fillRoundedRectangle(r.reduced(4.0f),5.0f);}
    }
    void drawButtonText(juce::Graphics& g, juce::TextButton& button, bool, bool) override {
        g.setColour(button.getToggleState()?juce::Colour(0xffffedff):juce::Colour(0xffeee4f4));g.setFont(juce::Font(juce::FontOptions(10.5f,juce::Font::bold)));
        g.drawFittedText(button.getButtonText(),button.getLocalBounds().reduced(8,2),juce::Justification::centred,1);
    }
    void drawToggleButton(juce::Graphics& g, juce::ToggleButton& button, bool highlighted, bool down) override {
        auto r=button.getLocalBounds().toFloat().reduced(1.0f);
        if(buttonAsset) buttonAsset->drawWithin(g,r,juce::RectanglePlacement::stretchToFit,1.0f); else {g.setColour(juce::Colour(0xff17131f));g.fillRoundedRectangle(r,7.0f);}
        if(button.getToggleState()||down||highlighted){g.setColour(juce::Colour(0xffc28cff).withAlpha(button.getToggleState()?0.18f:0.08f));g.fillRoundedRectangle(r.reduced(4.0f),5.0f);}
        g.setColour(button.getToggleState()?juce::Colour(0xffffeaff):juce::Colour(0xffd8cddd));g.setFont(juce::Font(juce::FontOptions(10.0f,juce::Font::bold)));
        g.drawFittedText(button.getButtonText(),button.getLocalBounds().reduced(8,2),juce::Justification::centred,1);
    }
    void drawComboBox(juce::Graphics& g,int w,int h,bool,int,int,int,int,juce::ComboBox&) override {
        auto r=juce::Rectangle<float>(0.0f,0.0f,(float)w,(float)h);
        if(dropdownAsset) dropdownAsset->drawWithin(g,r,juce::RectanglePlacement::stretchToFit,1.0f); else {g.setColour(juce::Colour(0xff17131f));g.fillRoundedRectangle(r.reduced(1.0f),6.0f);}
    }
    void drawPopupMenuBackground(juce::Graphics& g,int width,int height) override {g.setColour(juce::Colour(0xff100c16));g.fillAll();g.setColour(juce::Colour(0xff9866bb));g.drawRect(0,0,width,height,1);}
    void drawPopupMenuItem(juce::Graphics& g,const juce::Rectangle<int>& area,bool separator,bool active,bool highlighted,bool ticked,bool hasSubMenu,const juce::String& itemText,const juce::String&,const juce::Drawable*,const juce::Colour*) override {
        if(separator){g.setColour(juce::Colour(0xff594763));g.drawHorizontalLine(area.getCentreY(),(float)area.getX()+8.0f,(float)area.getRight()-8.0f);return;}
        if(highlighted&&active){g.setColour(juce::Colour(0xff56366c).withAlpha(0.78f));g.fillRect(area.reduced(2,1));}
        g.setColour(ticked?juce::Colour(0xffffe6ff):juce::Colour(0xffd1c7d7));g.setFont(juce::Font(juce::FontOptions(12.0f,active?juce::Font::plain:juce::Font::italic)));
        g.drawFittedText(itemText,area.reduced(14,0),juce::Justification::centredLeft,1);
        if(ticked){g.setColour(juce::Colour(0xffd5a6ff));g.fillEllipse((float)area.getX()+5.0f,(float)area.getCentreY()-2.5f,5.0f,5.0f);}
        if(hasSubMenu){g.setColour(juce::Colour(0xffc99af8));g.drawText(">",juce::Rectangle<int>(area.getRight()-16,area.getY(),16,area.getHeight()),juce::Justification::centred);}
    }
    void drawLinearSlider(juce::Graphics& g,int x,int y,int w,int h,float pos,float,float,juce::Slider::SliderStyle,juce::Slider&) override {
        const float cy=y+h*0.5f;g.setColour(juce::Colour(0xff292431));g.fillRoundedRectangle((float)x,cy-2.0f,(float)w,4.0f,2.0f);
        g.setColour(juce::Colour(0xffa76cdb));g.fillRoundedRectangle((float)x,cy-2.0f,juce::jmax(0.0f,pos-(float)x),4.0f,2.0f);g.setColour(juce::Colour(0xffffeaff));g.fillEllipse(pos-4.0f,cy-4.0f,8.0f,8.0f);
    }
private:
    std::unique_ptr<juce::Drawable> buttonAsset, dropdownAsset;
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
    void updateDynamicPanel();
    void updateResonancePanel();
    void addResonanceBands(bool selectedOnly);
    void applyBandPreset(int presetId);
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
    juce::Image logoImage, headerImage, backgroundImage;
    NocturneInterfaceLookAndFeel interfaceLookAndFeel;
    NocturneKnobLookAndFeel knobLookAndFeel;
    juce::ImageComponent logo;
    juce::Label bandLabel, fLabel, gLabel, qLabel, outLabel, footer;
    juce::ComboBox bandPicker, type, channelMode, bandChannel, analyzerSource, analyzerSmoothing, slope, phaseMode, bandPreset;
    juce::ToggleButton dynamicBand, midiLearn;
    juce::Slider dynThreshold,dynRange,dynAttack,dynRelease;
    juce::Label dynThresholdLabel,dynRangeLabel,dynAttackLabel,dynReleaseLabel;
    juce::Slider freq, gain, q, output;
    juce::ToggleButton active, bypass, analyzer, mixView, freezeSpectrum, sketch;
    juce::TextButton resonanceTitle{"RESONANCE FINDER"}, resonanceAddSelected{"ADD SELECTED"}, resonanceAddAll{"ADD ALL"}, resonanceClose{"HIDE RESULTS"};
    std::array<juce::Label, NocturneEQAudioProcessor::resonanceCandidateCount> resonanceLabels;
    std::array<juce::ToggleButton, NocturneEQAudioProcessor::resonanceCandidateCount> resonanceSelections;
    std::array<juce::TextButton, NocturneEQAudioProcessor::resonanceCandidateCount> resonanceNotchButtons;
    std::array<juce::TextButton, NocturneEQAudioProcessor::resonanceCandidateCount> resonanceSoloButtons;
    juce::TextButton learnButton{"LEARN"}, addButton{"＋ ADD"}, deleteButton{"REMOVE"}, resetButton{"RESET"}, abButton{"A / B"}, grabButton{"SPECTRUM GRAB"}, captureReferenceButton{"CAPTURE REF"}, matchButton{"EQ MATCH"}, undoButton{"UNDO"}, redoButton{"REDO"};
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> fa, ga, qa, outAttach, thresholdAttach, rangeAttach, attackAttach, releaseAttach;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> ta, channelModeAttach, bandChannelAttach, analyzerSourceAttach, analyzerSmoothingAttach, slopeAttach, phaseModeAttach;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> ea, bypassAttach, dynamicAttach;
    juce::ValueTree snapshotA, snapshotB;
    bool abInitialised = false, showingB = false, analyzerEnabled = true, mixViewEnabled = false, spectrumFrozen = false, spectrumGrabActive = false, sketchEnabled = false;
    std::vector<juce::Point<float>> sketchPoints;
    std::array<float,NocturneEQAudioProcessor::analyserBins> referenceSpectrum{};
    bool referenceCaptured=false;
    std::vector<juce::ValueTree> undoStates,redoStates;
    juce::String lastStateXml;
    int historyTick=0, lastMidiCounter=0, lastLearnedCC=-1;
    void undoEdit(); void redoEdit(); void grabSpectrum(); void matchSpectrum();
    std::array<float, NocturneEQAudioProcessor::analyserBins> frozenSpectrum{};
    std::array<float, NocturneEQAudioProcessor::analyserBins> grabbedSpectrum{};
    std::array<float, NocturneEQAudioProcessor::analyserBins> peakHold{};
    int selected = 0, resonanceSolo = -1;
    bool resonancePanelVisible = false, resonancePanelDismissed = false;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(NocturneEQAudioProcessorEditor)
};
