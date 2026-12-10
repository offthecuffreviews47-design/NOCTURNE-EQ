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
 public: explicit Graph(NocturneEQAudioProcessorEditor& o):owner(o){} void paint(juce::Graphics&) override; void mouseDown(const juce::MouseEvent&) override; void mouseDrag(const juce::MouseEvent&) override;
 private: NocturneEQAudioProcessorEditor& owner;
 };
 void timerCallback() override; void selectBand(int); int hitBand(juce::Point<float>) const; void moveSelected(juce::Point<float>);
 NocturneEQAudioProcessor& processor; Graph graph;
 juce::Label brand,sub,bandLabel,fLabel,gLabel,qLabel;
 juce::ComboBox type; juce::Slider freq,gain,q; juce::ToggleButton active;
 std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> fa,ga,qa;
 std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> ta;
 std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> ea;
 int selected=0;
 JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(NocturneEQAudioProcessorEditor)
};