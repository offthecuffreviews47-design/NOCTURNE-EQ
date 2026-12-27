#include <vector>
#include <limits>
#include "PluginEditor.h"
#include "BinaryData.h"

namespace {
const juce::Colour bg{0xff08070c}, panel{0xff15111b}, panel2{0xff1d1725}, grid{0xff302738};
const juce::Colour violet{0xffb77bfa}, violetBright{0xffd7b5ff}, text{0xfff0eaf5}, muted{0xff94899e};
juce::String key(int b,const juce::String& s){ return "band"+juce::String(b+1)+"_"+s; }
juce::Colour bandColour(int i){ return juce::Colour::fromHSV(std::fmod(0.73f+i*0.071f,1.0f),0.52f,0.98f,1.0f); }

}
NocturneEQAudioProcessorEditor::NocturneEQAudioProcessorEditor(NocturneEQAudioProcessor& p)
 : AudioProcessorEditor(&p), processor(p), graph(*this) {
    setSize(920,640); setResizable(true,true); setResizeLimits(820,570,2200,1400);
    setLookAndFeel(&interfaceLookAndFeel);
    interfaceLookAndFeel.setAssets(BinaryData::nocturne_button_svg, BinaryData::nocturne_button_svgSize, BinaryData::nocturne_dropdown_svg, BinaryData::nocturne_dropdown_svgSize);
    logoImage=juce::ImageFileFormat::loadFrom(BinaryData::logo2_png,BinaryData::logo2_pngSize);
    headerImage=juce::ImageFileFormat::loadFrom(BinaryData::nocturne_header_jpg,BinaryData::nocturne_header_jpgSize);
    backgroundImage=juce::ImageFileFormat::loadFrom(BinaryData::BGNEW_png,BinaryData::BGNEW_pngSize);
    auto knobOnImage = juce::ImageFileFormat::loadFrom(BinaryData::knob_on_png, BinaryData::knob_on_pngSize);
    auto knobOffImage = juce::ImageFileFormat::loadFrom(BinaryData::knob_off_png, BinaryData::knob_off_pngSize);
    if (knobOnImage.isValid()) knobOnImage = knobOnImage.rescaled(512, 512, juce::Graphics::highResamplingQuality);
    if (knobOffImage.isValid()) knobOffImage = knobOffImage.rescaled(512, 512, juce::Graphics::highResamplingQuality);
    knobLookAndFeel.setImages(knobOnImage, knobOffImage);
    logo.setImage(logoImage); logo.setImagePlacement(juce::RectanglePlacement::centred);
    addAndMakeVisible(logo);
    bandLabel.setColour(juce::Label::textColourId,text); bandLabel.setFont(juce::Font(juce::FontOptions(15.0f,juce::Font::bold))); addAndMakeVisible(bandLabel);
    footer.setText("NOCTURNE EQ  |  48-BAND PARAMETRIC ENGINE",juce::dontSendNotification);
    footer.setColour(juce::Label::textColourId,muted); footer.setFont(juce::Font(juce::FontOptions(10.0f))); addAndMakeVisible(footer);
    for(auto* l:{&fLabel,&gLabel,&qLabel,&outLabel}){l->setColour(juce::Label::textColourId,muted);l->setFont(juce::Font(juce::FontOptions(9.5f)));addAndMakeVisible(*l);}
    fLabel.setText("FREQUENCY",juce::dontSendNotification);gLabel.setText("GAIN",juce::dontSendNotification);
    qLabel.setText("Q / WIDTH",juce::dontSendNotification);outLabel.setText("OUTPUT",juce::dontSendNotification);
    for(auto* s:{&freq,&gain,&q,&output}){
        s->setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);s->setLookAndFeel(&knobLookAndFeel);s->setTextBoxStyle(juce::Slider::TextBoxBelow,false,86,22);
        s->setColour(juce::Slider::rotarySliderFillColourId,violet);s->setColour(juce::Slider::thumbColourId,text);
        s->setColour(juce::Slider::textBoxTextColourId,text);s->setColour(juce::Slider::textBoxBackgroundColourId,panel2);
        s->setColour(juce::Slider::textBoxOutlineColourId,grid);addAndMakeVisible(*s);
    }
    freq.setNumDecimalPlacesToDisplay(1);gain.setNumDecimalPlacesToDisplay(1);q.setNumDecimalPlacesToDisplay(2);output.setNumDecimalPlacesToDisplay(1);
    midiLearn.setButtonText("MIDI LEARN");midiLearn.setColour(juce::ToggleButton::textColourId,text);midiLearn.setTooltip("Enable MIDI Learn, then move a MIDI CC control to assign it to this band gain.");addAndMakeVisible(midiLearn);
    midiLearn.onClick=[this]{auto* p=processor.parameters.getParameter("midi_learn");p->setValueNotifyingHost(midiLearn.getToggleState()?1.0f:0.0f);};
    dynamicBand.setButtonText("DYNAMIC");dynamicBand.setColour(juce::ToggleButton::textColourId,text);dynamicBand.setTooltip("Enable level-dependent dynamic gain for this EQ band.");addAndMakeVisible(dynamicBand);
    for(auto* ds:{&dynThreshold,&dynRange,&dynAttack,&dynRelease}){ds->setSliderStyle(juce::Slider::LinearHorizontal);ds->setTextBoxStyle(juce::Slider::TextBoxRight,false,52,18);ds->setColour(juce::Slider::textBoxTextColourId,text);ds->setColour(juce::Slider::textBoxBackgroundColourId,panel2);addAndMakeVisible(*ds);ds->setVisible(false);}
    for(auto* l:{&dynThresholdLabel,&dynRangeLabel,&dynAttackLabel,&dynReleaseLabel}){l->setColour(juce::Label::textColourId,muted);l->setFont(juce::Font(juce::FontOptions(9.0f,juce::Font::bold)));l->setJustificationType(juce::Justification::centredLeft);addAndMakeVisible(*l);l->setVisible(false);}
    dynThresholdLabel.setText("THRESHOLD (dBFS)",juce::dontSendNotification);dynRangeLabel.setText("RANGE (dB)",juce::dontSendNotification);dynAttackLabel.setText("ATTACK (ms)",juce::dontSendNotification);dynReleaseLabel.setText("RELEASE (ms)",juce::dontSendNotification);
    dynThreshold.setTooltip("Dynamic detector threshold in dBFS.");dynRange.setTooltip("Dynamic gain range in dB.");dynAttack.setTooltip("Dynamic detector attack in milliseconds.");dynRelease.setTooltip("Dynamic detector release in milliseconds.");
    type.addItemList({"Bell","Low Cut","High Cut","Low Shelf","High Shelf","Notch","Band Pass","All Pass"},1);addAndMakeVisible(type);
    channelMode.addItemList({"STEREO","MID","SIDE","LEFT","RIGHT"},1);addAndMakeVisible(channelMode);
    phaseMode.addItemList({"NATURAL PHASE","LINEAR PHASE"},1);phaseMode.setTooltip("Natural Phase uses the low-latency biquad engine. Linear Phase uses a symmetric FIR with reported latency.");addAndMakeVisible(phaseMode);
    analyzerSource.addItemList({"PRE EQ","POST EQ","EXTERNAL SC"},1);analyzerSource.setTooltip("Choose the live spectrum source: before EQ, after EQ, or the external sidechain input.");addAndMakeVisible(analyzerSource);
    analyzerSmoothing.addItemList({"FAST","MED","SLOW"},1);analyzerSmoothing.setSelectedId(2,juce::dontSendNotification);analyzerSmoothing.setTooltip("Analyzer averaging: Fast follows transients, Medium balances movement and stability, Slow smooths the spectrum.");addAndMakeVisible(analyzerSmoothing);
    slope.addItemList({"12 dB/oct","24 dB/oct","36 dB/oct","48 dB/oct"},1);slope.setTooltip("Select 12, 24, 36 or 48 dB/octave roll-off for low-cut and high-cut filters.");addAndMakeVisible(slope);
    bandChannel.addItemList({"FOLLOW GLOBAL","ALL CHANNELS","LEFT","RIGHT","CHANNEL 1","CHANNEL 2","CHANNEL 3","CHANNEL 4","CHANNEL 5","CHANNEL 6","CHANNEL 7","CHANNEL 8","CHANNEL 9","CHANNEL 10","CHANNEL 11","CHANNEL 12","CHANNEL 13","CHANNEL 14","CHANNEL 15","CHANNEL 16"},1);bandChannel.setTooltip("Route this band to all channels, left/right, or an individual channel in a discrete multichannel layout.");addAndMakeVisible(bandChannel);
    channelMode.setTooltip("Process the stereo signal, Mid, Side, Left or Right channel.");
    bandPicker.setTextWhenNothingSelected("BAND");for(int i=1;i<=NocturneEQAudioProcessor::bandCount;++i)bandPicker.addItem("Band "+juce::String(i),i);addAndMakeVisible(bandPicker);
    bandPreset.setTextWhenNothingSelected("BAND PRESET");
    bandPreset.addSectionHeading("FILTER PRESETS");
    bandPreset.addItem("Bell - Neutral",1);
    bandPreset.addItem("Low Cut - 12 dB/oct",2);bandPreset.addItem("Low Cut - 24 dB/oct",3);bandPreset.addItem("Low Cut - 36 dB/oct",4);bandPreset.addItem("Low Cut - 48 dB/oct",5);
    bandPreset.addItem("High Cut - 12 dB/oct",6);bandPreset.addItem("High Cut - 24 dB/oct",7);bandPreset.addItem("High Cut - 36 dB/oct",8);bandPreset.addItem("High Cut - 48 dB/oct",9);
    bandPreset.addSeparator();bandPreset.addItem("Low Shelf",10);bandPreset.addItem("High Shelf",11);bandPreset.addItem("Presence Bell",12);bandPreset.addItem("Air Shelf",13);bandPreset.addItem("Notch",14);bandPreset.addItem("Band Pass",15);
    bandPreset.setTooltip("Apply a professional starting filter shape to the selected EQ band. Frequency, gain, Q and slope remain editable.");addAndMakeVisible(bandPreset);
    bandPreset.onChange=[this]{applyBandPreset(bandPreset.getSelectedId());};
    active.setButtonText("BAND ON");active.setColour(juce::ToggleButton::textColourId,text);addAndMakeVisible(active);
    bypass.setButtonText("BYPASS");bypass.setColour(juce::ToggleButton::textColourId,text);bypass.setColour(juce::ToggleButton::tickColourId,violet);addAndMakeVisible(bypass);
    analyzer.setButtonText("SPECTRUM");analyzer.setToggleState(true,juce::dontSendNotification);processor.analyzerEnabled.store(true,std::memory_order_relaxed);analyzer.setColour(juce::ToggleButton::textColourId,text);addAndMakeVisible(analyzer);
    mixView.setButtonText("MIX VIEW");mixView.setColour(juce::ToggleButton::textColourId,text);mixView.setColour(juce::ToggleButton::tickColourId,violet);addAndMakeVisible(mixView);
    sketch.setButtonText("EQ SKETCH");sketch.setColour(juce::ToggleButton::textColourId,text);sketch.setColour(juce::ToggleButton::tickColourId,violet);sketch.setTooltip("Draw an EQ response directly on the graph and convert it into editable parametric bands.");addAndMakeVisible(sketch);
    freezeSpectrum.setButtonText("FREEZE");freezeSpectrum.setColour(juce::ToggleButton::textColourId,text);freezeSpectrum.setColour(juce::ToggleButton::tickColourId,violet);addAndMakeVisible(freezeSpectrum);
    learnButton.setTooltip("Start playback and let the analyzer listen for 10 seconds. You can stop the scan manually at any time.");
    learnButton.setClickingTogglesState(true);
    learnButton.setColour(juce::TextButton::buttonColourId,juce::Colour(0xff39244a));
    learnButton.setColour(juce::TextButton::textColourOffId,juce::Colour(0xffffeaff));
    learnButton.onClick=[this]{
        const bool learning=learnButton.getToggleState();
        if (learning) {
            resonancePanelDismissed = false;
            processor.clearResonanceCandidates();
            resonanceSolo = -1;
            processor.setResonanceSolo(-1);
            for (int i = 0; i < NocturneEQAudioProcessor::resonanceCandidateCount; ++i) {
                processor.setResonanceNotchPreview(i, false);
                resonanceNotchButtons[(size_t)i].setToggleState(false, juce::dontSendNotification);
                resonanceNotchButtons[(size_t)i].setButtonText("A/B OFF");
                resonanceSelections[(size_t)i].setToggleState(false, juce::dontSendNotification);
            }
        }
        processor.setResonanceLearning(learning);
        learnButton.setButtonText(learning?"STOP LEARN":"LEARN");
        footer.setText(learning?"RESONANCE SCAN  |  LISTENING...":"NOCTURNE EQ  |  48-BAND PARAMETRIC ENGINE",juce::dontSendNotification);
        if (learning) updateResonancePanel();
    };
    addAndMakeVisible(learnButton);
    // Compact candidate-results overlay occupying the graph footprint.
    resonanceTitle.setButtonText("RESONANCE FINDER");
    resonanceTitle.setColour(juce::TextButton::buttonColourId, juce::Colour(0xff251a31));
    resonanceTitle.setColour(juce::TextButton::textColourOffId, violetBright);
    addAndMakeVisible(resonanceTitle);
    for (int i = 0; i < NocturneEQAudioProcessor::resonanceCandidateCount; ++i) {
        auto& label = resonanceLabels[(size_t)i];
        label.setColour(juce::Label::textColourId, text);
        label.setFont(juce::Font(juce::FontOptions(10.0f, juce::Font::bold)));
        label.setText("", juce::dontSendNotification);
        addAndMakeVisible(label);
        auto& select = resonanceSelections[(size_t)i];
        select.setButtonText("USE");
        select.setColour(juce::ToggleButton::textColourId, text);
        addAndMakeVisible(select);
        auto& notch = resonanceNotchButtons[(size_t)i];
        notch.setButtonText("A/B OFF");
        notch.setClickingTogglesState(true);
        notch.setTooltip("Toggle this candidate's notch cut while hearing the full mix.");
        addAndMakeVisible(notch);
        auto& solo = resonanceSoloButtons[(size_t)i];
        solo.setButtonText("SOLO");
        solo.setTooltip("Audition only this candidate's frequency band.");
        addAndMakeVisible(solo);
        notch.onClick = [this, i] {
            processor.setResonanceNotchPreview(i, resonanceNotchButtons[(size_t)i].getToggleState());
            resonanceNotchButtons[(size_t)i].setButtonText(resonanceNotchButtons[(size_t)i].getToggleState() ? "A/B ON" : "A/B OFF");
        };
        solo.onClick = [this, i] {
            resonanceSolo = resonanceSolo == i ? -1 : i;
            processor.setResonanceSolo(resonanceSolo);
            for (int row = 0; row < NocturneEQAudioProcessor::resonanceCandidateCount; ++row)
                resonanceSoloButtons[(size_t)row].setButtonText(resonanceSolo == row ? "STOP" : "SOLO");
        };
    }
    for (auto* button : {&resonanceAddSelected, &resonanceAddAll, &resonanceClose}) {
        button->setColour(juce::TextButton::buttonColourId, panel2);
        button->setColour(juce::TextButton::textColourOffId, text);
        addAndMakeVisible(*button);
    }
    resonanceAddSelected.setButtonText("ADD SELECTED");
    resonanceAddAll.setButtonText("ADD ALL");
    resonanceClose.setButtonText("HIDE RESULTS");
    resonanceAddSelected.onClick = [this] { addResonanceBands(true); };
    resonanceAddAll.onClick = [this] { addResonanceBands(false); };
    resonanceClose.onClick = [this] {
        resonancePanelVisible = false;
        resonancePanelDismissed = true;
        graph.setVisible(true);
        for (int i = 0; i < NocturneEQAudioProcessor::resonanceCandidateCount; ++i) {
            resonanceLabels[(size_t)i].setVisible(false);
            resonanceSelections[(size_t)i].setVisible(false);
            resonanceNotchButtons[(size_t)i].setVisible(false);
            resonanceSoloButtons[(size_t)i].setVisible(false);
        }
        resonanceTitle.setVisible(false); resonanceAddSelected.setVisible(false);
        resonanceAddAll.setVisible(false); resonanceClose.setVisible(false);
    };
    std::array<juce::Component*, 4 + NocturneEQAudioProcessor::resonanceCandidateCount * 4> resonanceComponents{};
    resonanceComponents[0] = &resonanceTitle;
    resonanceComponents[1] = &resonanceAddSelected;
    resonanceComponents[2] = &resonanceAddAll;
    resonanceComponents[3] = &resonanceClose;
    for (int i = 0; i < NocturneEQAudioProcessor::resonanceCandidateCount; ++i) {
        resonanceComponents[(size_t)(4 + i * 4)] = &resonanceLabels[(size_t)i];
        resonanceComponents[(size_t)(5 + i * 4)] = &resonanceSelections[(size_t)i];
        resonanceComponents[(size_t)(6 + i * 4)] = &resonanceNotchButtons[(size_t)i];
        resonanceComponents[(size_t)(7 + i * 4)] = &resonanceSoloButtons[(size_t)i];
    }
    for (auto* component : resonanceComponents) component->setVisible(false);
    for(auto* b:{&addButton,&deleteButton,&resetButton,&abButton,&grabButton,&captureReferenceButton,&matchButton,&undoButton,&redoButton}){b->setColour(juce::TextButton::buttonColourId,panel2);b->setColour(juce::TextButton::textColourOffId,text);addAndMakeVisible(*b);}
    grabButton.setTooltip("Capture the current spectrum as a reference trace. The live analyzer remains visible and no EQ settings are changed.");captureReferenceButton.setTooltip("Capture the current spectrum as the EQ Match reference.");matchButton.setTooltip("Create EQ bands that move the current spectrum toward the captured reference.");
    grabButton.setClickingTogglesState(true);
    grabButton.onClick=[this]{if(grabButton.getToggleState()){grabSpectrum();grabButton.setButtonText("GRAB HELD");}else{spectrumGrabActive=false;grabButton.setButtonText("SPECTRUM GRAB");graph.repaint();}};
    captureReferenceButton.onClick=[this]{for(int i=0;i<NocturneEQAudioProcessor::analyserBins;++i)referenceSpectrum[(size_t)i]=processor.getSpectrumBin(i);referenceCaptured=true;captureReferenceButton.setButtonText("REF CAPTURED");};matchButton.onClick=[this]{matchSpectrum();};undoButton.onClick=[this]{undoEdit();};redoButton.onClick=[this]{redoEdit();};
    lastStateXml=processor.parameters.copyState().toXmlString();
    addAndMakeVisible(graph);
    fa=std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(processor.parameters,key(0,"frequency"),freq);
    ga=std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(processor.parameters,key(0,"gain"),gain);
    qa=std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(processor.parameters,key(0,"q"),q);
    ta=std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(processor.parameters,key(0,"type"),type);
    ea=std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(processor.parameters,key(0,"enabled"),active);
    outAttach=std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(processor.parameters,"output_gain",output);
    bypassAttach=std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(processor.parameters,"global_bypass",bypass);
    channelModeAttach=std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(processor.parameters,"channel_mode",channelMode);
    analyzerSourceAttach=std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(processor.parameters,"analyzer_source",analyzerSource);
    analyzerSmoothingAttach=std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(processor.parameters,"analyzer_smoothing",analyzerSmoothing);
    phaseModeAttach=std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(processor.parameters,"phase_mode",phaseMode);
    bandPicker.onChange=[this]{selectBand(bandPicker.getSelectedId()-1);};
    addButton.onClick=[this]{addBandAt({graph.getWidth()*0.5f,graph.getHeight()*0.5f});};
    deleteButton.onClick=[this]{removeSelected();};
    resetButton.onClick=[this]{resetSelected();};
    analyzer.onClick=[this]{analyzerEnabled=analyzer.getToggleState();processor.analyzerEnabled.store(analyzerEnabled,std::memory_order_relaxed);graph.repaint();};
    mixView.onClick=[this]{mixViewEnabled=mixView.getToggleState();graph.repaint();};
    freezeSpectrum.onClick=[this]{spectrumFrozen=freezeSpectrum.getToggleState();if(spectrumFrozen)for(int i=0;i<NocturneEQAudioProcessor::analyserBins;++i)frozenSpectrum[(size_t)i]=processor.getSpectrumBin(i);graph.repaint();};
    sketch.onClick=[this]{sketchEnabled=sketch.getToggleState();sketchPoints.clear();graph.repaint();};
    abButton.onClick=[this]{toggleAB();};
    selectBand(0);startTimerHz(30);
}
NocturneEQAudioProcessorEditor::~NocturneEQAudioProcessorEditor(){stopTimer();for(auto* s:{&freq,&gain,&q,&output})s->setLookAndFeel(nullptr);setLookAndFeel(nullptr);}
float NocturneEQAudioProcessorEditor::frequencyToX(float f)const{
    return 28.0f+(graph.getWidth()-56.0f)*std::log(juce::jlimit(20.0f,20000.0f,f)/20.0f)/std::log(1000.0f);
}
float NocturneEQAudioProcessorEditor::xToFrequency(float x)const{
    return 20.0f*std::pow(1000.0f,juce::jlimit(0.0f,1.0f,(x-28.0f)/(float)juce::jmax(1,graph.getWidth()-56)));
}
void NocturneEQAudioProcessorEditor::selectBand(int b){
    selected=juce::jlimit(0,NocturneEQAudioProcessor::bandCount-1,b);bandPicker.setSelectedId(selected+1,juce::dontSendNotification);
    fa.reset();ga.reset();qa.reset();ta.reset();ea.reset();bandChannelAttach.reset();slopeAttach.reset();dynamicAttach.reset();thresholdAttach.reset();rangeAttach.reset();attackAttach.reset();releaseAttach.reset();
    bandLabel.setText("BAND "+juce::String(selected+1),juce::dontSendNotification);
    if(auto* p=processor.parameters.getParameter("midi_band"))p->setValueNotifyingHost(p->convertTo0to1((float)selected));
    fa=std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(processor.parameters,key(selected,"frequency"),freq);
    ga=std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(processor.parameters,key(selected,"gain"),gain);
    qa=std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(processor.parameters,key(selected,"q"),q);
    ta=std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(processor.parameters,key(selected,"type"),type);
    ea=std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(processor.parameters,key(selected,"enabled"),active);
    bandChannelAttach=std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(processor.parameters,key(selected,"channel"),bandChannel);
    slopeAttach=std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(processor.parameters,key(selected,"slope"),slope);
    dynamicAttach=std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(processor.parameters,key(selected,"dynamic"),dynamicBand);
    dynamicBand.onClick=[this]{updateDynamicPanel();};
    thresholdAttach=std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(processor.parameters,key(selected,"threshold"),dynThreshold);
    rangeAttach=std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(processor.parameters,key(selected,"range"),dynRange);
    attackAttach=std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(processor.parameters,key(selected,"attack"),dynAttack);
    releaseAttach=std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(processor.parameters,key(selected,"release"),dynRelease);
    updateDynamicPanel();
    graph.repaint();
}
void NocturneEQAudioProcessorEditor::applyBandPreset(int presetId){
    if(presetId<=0)return;
    float frequency=1000.0f,gainDb=0.0f,qValue=1.0f,typeValue=0.0f,slopeValue=1.0f;
    switch(presetId){
        case 1: break;
        case 2: case 3: case 4: case 5: typeValue=1.0f;frequency=80.0f;slopeValue=(float)(presetId-2);qValue=0.7071f;break;
        case 6: case 7: case 8: case 9: typeValue=2.0f;frequency=16000.0f;slopeValue=(float)(presetId-6);qValue=0.7071f;break;
        case 10: typeValue=3.0f;frequency=120.0f;gainDb=3.0f;qValue=0.7071f;break;
        case 11: typeValue=4.0f;frequency=8000.0f;gainDb=2.0f;qValue=0.7071f;break;
        case 12: typeValue=0.0f;frequency=3500.0f;gainDb=2.0f;qValue=1.2f;break;
        case 13: typeValue=4.0f;frequency=12000.0f;gainDb=3.0f;qValue=0.7071f;break;
        case 14: typeValue=5.0f;frequency=1000.0f;qValue=4.0f;break;
        case 15: typeValue=6.0f;frequency=1000.0f;qValue=1.0f;break;
        default: return;
    }
    auto set=[this](const juce::String& name,float value){if(auto* parameter=processor.parameters.getParameter(key(selected,name)))parameter->setValueNotifyingHost(parameter->convertTo0to1(value));};
    set("frequency",frequency);set("gain",gainDb);set("q",qValue);set("type",typeValue);set("slope",slopeValue);set("enabled",1.0f);
    graph.repaint();
}
void NocturneEQAudioProcessorEditor::updateDynamicPanel(){
    const bool show=dynamicBand.getToggleState();
    std::array<juce::Component*,8> dynamicComponents{{&dynThreshold,&dynRange,&dynAttack,&dynRelease,&dynThresholdLabel,&dynRangeLabel,&dynAttackLabel,&dynReleaseLabel}};for(auto* c:dynamicComponents)c->setVisible(show);
    std::array<juce::Component*,6> footerComponents{{&deleteButton,&resetButton,&phaseMode,&analyzerSmoothing,&analyzerSource,&channelMode}};for(auto* c:footerComponents)c->setVisible(!show);
    resized();
}
int NocturneEQAudioProcessorEditor::hitBand(juce::Point<float> p)const{
    int found=-1;float best=22.0f;
    for(int i=0;i<NocturneEQAudioProcessor::bandCount;++i){
        if(processor.parameters.getRawParameterValue(key(i,"enabled"))->load()<0.5f)continue;
        const float f=processor.parameters.getRawParameterValue(key(i,"frequency"))->load();
        const float g=processor.parameters.getRawParameterValue(key(i,"gain"))->load();
        const float x=frequencyToX(f),y=graph.getHeight()*(0.5f-g/48.0f),d=p.getDistanceFrom({x,y});
        if(d<best){best=d;found=i;}
    }return found;
}
void NocturneEQAudioProcessorEditor::moveSelected(juce::Point<float> p,bool adjustQ){
    if(adjustQ){
        auto* qp=processor.parameters.getParameter(key(selected,"q"));const float old=processor.parameters.getRawParameterValue(key(selected,"q"))->load();
        const float next=juce::jlimit(0.1f,18.0f,old*std::exp((graph.getHeight()*0.5f-p.y)*0.012f));
        qp->setValueNotifyingHost(qp->convertTo0to1(next));return;
    }
    auto* fp=processor.parameters.getParameter(key(selected,"frequency"));auto* gp=processor.parameters.getParameter(key(selected,"gain"));
    const float f=xToFrequency(p.x),g=juce::jlimit(-24.0f,24.0f,(0.5f-p.y/(float)graph.getHeight())*48.0f);
    fp->setValueNotifyingHost(fp->convertTo0to1(f));gp->setValueNotifyingHost(gp->convertTo0to1(g));
}
void NocturneEQAudioProcessorEditor::addBandAt(juce::Point<float> p){
    int free=-1;for(int i=0;i<NocturneEQAudioProcessor::bandCount;++i)if(processor.parameters.getRawParameterValue(key(i,"enabled"))->load()<0.5f){free=i;break;}
    if(free<0)return;selectBand(free);
    auto* ep=processor.parameters.getParameter(key(free,"enabled"));ep->setValueNotifyingHost(1.0f);
    moveSelected(p);graph.repaint();
}
void NocturneEQAudioProcessorEditor::removeSelected(){
    auto* ep=processor.parameters.getParameter(key(selected,"enabled"));ep->setValueNotifyingHost(0.0f);graph.repaint();}
void NocturneEQAudioProcessorEditor::resetSelected(){
    auto set=[this](const juce::String& name,float v){auto* p=processor.parameters.getParameter(key(selected,name));p->setValueNotifyingHost(p->convertTo0to1(v));};
    set("frequency",1000.0f);set("gain",0.0f);set("q",1.0f);set("type",0.0f);graph.repaint();
}
void NocturneEQAudioProcessorEditor::toggleAB(){
    if(!abInitialised){snapshotA=processor.parameters.copyState().createCopy();snapshotB=snapshotA.createCopy();abInitialised=true;showingB=false;}
    if(showingB){snapshotB=processor.parameters.copyState().createCopy();processor.parameters.replaceState(snapshotA.createCopy());showingB=false;}
    else{snapshotA=processor.parameters.copyState().createCopy();processor.parameters.replaceState(snapshotB.createCopy());showingB=true;}
    abButton.setButtonText(showingB?"B  /  A":"A  /  B");graph.repaint();
}
void NocturneEQAudioProcessorEditor::Graph::mouseDown(const juce::MouseEvent& e){
    if(owner.sketchEnabled){owner.sketchPoints.clear();owner.sketchPoints.push_back(e.position);repaint();return;}
    if(e.mods.isRightButtonDown()){int hit=owner.hitBand(e.position);if(hit>=0){owner.selectBand(hit);owner.removeSelected();}return;}
    int hit=owner.hitBand(e.position);
    if(hit>=0)owner.selectBand(hit);else owner.addBandAt(e.position);
    owner.graph.repaint();
}
void NocturneEQAudioProcessorEditor::Graph::mouseDrag(const juce::MouseEvent& e){if(owner.sketchEnabled){if(owner.sketchPoints.empty()||owner.sketchPoints.back().getDistanceFrom(e.position)>3.0f)owner.sketchPoints.push_back(e.position);repaint();return;}owner.moveSelected(e.position,e.mods.isShiftDown());repaint();}
void NocturneEQAudioProcessorEditor::Graph::mouseUp(const juce::MouseEvent&){
    if(!owner.sketchEnabled)return;
    auto points=owner.sketchPoints;
    owner.sketchPoints.clear();
    if(points.size()<2){repaint();return;}
    // Sort by frequency-axis position so strokes work in either drawing direction.
    std::stable_sort(points.begin(),points.end(),[](const auto& a,const auto& b){return a.x<b.x;});
    const float minX=juce::jlimit(0.0f,(float)getWidth()-34.0f,points.front().x);
    const float maxX=juce::jlimit(0.0f,(float)getWidth()-34.0f,points.back().x);
    const float span=maxX-minX;
    if(span<8.0f){repaint();return;}
    const int samples=juce::jlimit(2,12,(int)std::round(span/115.0f)+1);
    for(int sample=0;sample<samples;++sample){
        const float x=juce::jmap((float)sample/(float)(samples-1),minX,maxX);
        auto upper=std::lower_bound(points.begin(),points.end(),x,[](const auto& point,float px){return point.x<px;});
        float y=points.front().y;
        if(upper==points.begin())y=upper->y;
        else if(upper==points.end())y=points.back().y;
        else{
            const auto& b=*upper;const auto& a=*(upper-1);
            const float width=juce::jmax(0.001f,b.x-a.x);
            y=juce::jmap((x-a.x)/width,a.y,b.y);
        }
        owner.addBandAt({x,y});
        auto* qp=owner.processor.parameters.getParameter(key(owner.selected,"q"));
        if(qp)qp->setValueNotifyingHost(qp->convertTo0to1(0.9f));
    }
    repaint();
}
void NocturneEQAudioProcessorEditor::Graph::mouseDoubleClick(const juce::MouseEvent& e){
    int hit=owner.hitBand(e.position);if(hit>=0){owner.selectBand(hit);auto* gp=owner.processor.parameters.getParameter(key(hit,"gain"));gp->setValueNotifyingHost(gp->convertTo0to1(0.0f));}
    else owner.addBandAt(e.position);repaint();
}
void NocturneEQAudioProcessorEditor::Graph::mouseWheelMove(const juce::MouseEvent&,const juce::MouseWheelDetails& w){
    auto* qp=owner.processor.parameters.getParameter(key(owner.selected,"q"));float old=owner.processor.parameters.getRawParameterValue(key(owner.selected,"q"))->load();
    float next=juce::jlimit(0.1f,18.0f,old*std::exp(-w.deltaY*0.16f));qp->setValueNotifyingHost(qp->convertTo0to1(next));repaint();
}
void NocturneEQAudioProcessorEditor::Graph::paint(juce::Graphics& g){
    const auto bounds=getLocalBounds().toFloat();
    const float w=bounds.getWidth(), h=bounds.getHeight(), plotW=juce::jmax(1.0f,w-56.0f);
    g.setColour(juce::Colour(0xff08050d).withAlpha(0.23f));g.fillRoundedRectangle(bounds.reduced(2.0f),7.0f);
    g.setColour(juce::Colour(0xffc49be0).withAlpha(0.30f));g.drawRoundedRectangle(bounds.reduced(2.0f),7.0f,1.0f);
    // Reserve separate outer gutters for the input and output meters.
    g.addTransform(juce::AffineTransform::translation(28.0f, 0.0f));
    // Subtle edge vignette and a central reference glow give the analyzer depth without obscuring data.
    juce::ColourGradient aura(juce::Colour(0xff8d54b8).withAlpha(0.075f),plotW*0.48f,h*0.48f,
                              juce::Colour(0xff08090f).withAlpha(0.0f),plotW*0.48f,0.0f,true);
    g.setGradientFill(aura);g.fillRect(0.0f,0.0f,plotW,h);
    const int dbs[]={-24,-18,-12,-6,0,6,12,18,24};
    for(int db:dbs){
        const float y=h*(0.5f-(float)db/48.0f);
        g.setColour(db==0?juce::Colour(0xffa77bc7).withAlpha(0.72f):juce::Colour(0xff39313f).withAlpha(db%12==0?0.78f:0.42f));
        g.drawHorizontalLine((int)y,0.0f,plotW);
        if(db!=0){g.setColour(juce::Colour(0xff8e63b5).withAlpha(0.10f));g.drawHorizontalLine((int)y,0.0f,plotW);}
        if(db%12==0){g.setFont(9.0f);g.setColour(juce::Colour(0xff898694));g.drawText(juce::String(db),2,(int)y-8,24,14,juce::Justification::left);}
    }
    const float freqs[]={20,30,40,50,60,80,100,150,200,300,400,500,700,1000,1500,2000,3000,4000,6000,8000,10000,15000,20000};
    for(float f:freqs){
        const float x=plotW*std::log(f/20.0f)/std::log(1000.0f);
        const bool major=(f==20||f==50||f==100||f==200||f==500||f==1000||f==2000||f==5000||f==10000||f==20000);
        g.setColour(major?juce::Colour(0xff454653):juce::Colour(0xff252630).withAlpha(0.68f));
        g.drawVerticalLine((int)x,0.0f,h);
    }
    const std::pair<float,const char*> labels[]={{20,"20"},{50,"50"},{100,"100"},{200,"200"},{500,"500"},{1000,"1k"},{2000,"2k"},{5000,"5k"},{10000,"10k"},{20000,"20k"}};
    g.setFont(10.0f);g.setColour(juce::Colour(0xffa19cab));
    for(auto item:labels){
        const float x=plotW*std::log(item.first/20.0f)/std::log(1000.0f);
        g.drawText(item.second,(int)x-20,(int)h-20,40,14,juce::Justification::centred);
        g.setColour(juce::Colour(0xffbd8bf0).withAlpha(0.55f));g.drawVerticalLine((int)x,h-7.0f,h-3.0f);
    }
    g.setFont(9.0f);g.setColour(juce::Colour(0xffaaa4b4));
    g.drawText(owner.spectrumFrozen?"FROZEN ANALYSIS":"NOCTURNE  /  LIVE SPECTRUM",(int)12,8,250,14,juce::Justification::left);
    if(owner.sketchEnabled&&owner.sketchPoints.size()>1){juce::Path sketchPath;sketchPath.startNewSubPath(owner.sketchPoints.front());for(size_t i=1;i<owner.sketchPoints.size();++i)sketchPath.lineTo(owner.sketchPoints[i]);g.setColour(juce::Colour(0xffe7c9ff));g.strokePath(sketchPath,juce::PathStrokeType(2.5f));}
    if(owner.analyzerEnabled){
        if(owner.mixViewEnabled){
            int visibleInstances=0;
            for(int slot=0;slot<NocturneMixRegistry::maxInstances;++slot){
                const auto id=NocturneEQAudioProcessor::getMixInstanceIdAt(slot);
                if(id==0)continue;
                ++visibleInstances;
                if(id==owner.processor.getMixInstanceId())continue;
                const auto hue=std::fmod(0.11f+(float)(id%13)*0.071f,1.0f);
                const auto colour=juce::Colour::fromHSV(hue,0.62f,0.88f,0.65f);
                juce::Path trace; std::vector<juce::Point<float>> pts;
                for(int px=0;px<(int)plotW;++px){
                    const float hz=20.0f*std::pow(1000.0f,(float)px/plotW);
                    const float binPos=juce::jlimit(1.0f,(float)(NocturneEQAudioProcessor::analyserBins-2),hz*4096.0f/(float)juce::jmax(1.0,owner.processor.getSampleRate()));
                    const int bin=(int)binPos;const float frac=binPos-(float)bin;
                    const float a=NocturneEQAudioProcessor::getMixSpectrumBin(slot,bin),b=NocturneEQAudioProcessor::getMixSpectrumBin(slot,bin+1);
                    pts.emplace_back((float)px,h-22.0f-juce::jmap(frac,a,b)*h*0.84f);
                }
                if(!pts.empty()){trace.startNewSubPath(pts.front());for(size_t i=1;i+1<pts.size();++i){auto mid=(pts[i]+pts[i+1])*0.5f;trace.quadraticTo(pts[i],mid);}if(pts.size()>1)trace.lineTo(pts.back());}
                g.setColour(colour);g.strokePath(trace,juce::PathStrokeType(1.2f));
            }
            g.setColour(juce::Colour(0xffc8a6ee));g.setFont(10.0f);
            g.drawText("MIX VIEW  /  "+juce::String(visibleInstances)+" INSTANCES",12,25,240,14,juce::Justification::left);
        }
        juce::Path spectrum, peak, grabbed;std::vector<juce::Point<float>> points,peakPoints,grabbedPoints;
        points.reserve((size_t)plotW);peakPoints.reserve((size_t)plotW);
        if(owner.spectrumGrabActive)grabbedPoints.reserve((size_t)plotW);
        for(int px=0;px<(int)plotW;++px){
            const float hz=20.0f*std::pow(1000.0f,(float)px/plotW);
            const float binPos=juce::jlimit(1.0f,(float)(NocturneEQAudioProcessor::analyserBins-2),hz*4096.0f/(float)juce::jmax(1.0,owner.processor.getSampleRate()));
            const int bin=(int)binPos;const float frac=binPos-(float)bin;
            const auto read=[&](int index){return owner.spectrumFrozen?owner.frozenSpectrum[(size_t)index]:owner.processor.getSpectrumBin(index);};
            const float level=juce::jlimit(0.0f,1.0f,juce::jmap(frac,read(bin),read(bin+1)));
            const float y=h-22.0f-level*h*0.84f;
            points.emplace_back((float)px,y);
            const float held=juce::jlimit(0.0f,1.0f,juce::jmax(level,juce::jmap(frac,owner.peakHold[(size_t)bin],owner.peakHold[(size_t)(bin+1)])));
            peakPoints.emplace_back((float)px,h-22.0f-held*h*0.84f);
            if(owner.spectrumGrabActive){
                const float captured=juce::jlimit(0.0f,1.0f,juce::jmap(frac,owner.grabbedSpectrum[(size_t)bin],owner.grabbedSpectrum[(size_t)(bin+1)]));
                grabbedPoints.emplace_back((float)px,h-22.0f-captured*h*0.84f);
            }
        }
        const auto makeSmooth=[](const std::vector<juce::Point<float>>& pts){
            juce::Path path;if(pts.empty())return path;path.startNewSubPath(pts.front());
            for(size_t i=1;i+1<pts.size();++i){const auto mid=(pts[i]+pts[i+1])*0.5f;path.quadraticTo(pts[i],mid);}
            if(pts.size()>1)path.lineTo(pts.back());return path;
        };
        spectrum=makeSmooth(points);peak=makeSmooth(peakPoints);
        if(owner.spectrumGrabActive)grabbed=makeSmooth(grabbedPoints);
        juce::Path area=spectrum;area.lineTo(plotW,h-22.0f);area.lineTo(0.0f,h-22.0f);area.closeSubPath();
        juce::ColourGradient grad(juce::Colour(0xffbd8cf0).withAlpha(0.27f),0,h*0.18f,juce::Colour(0xff76509a).withAlpha(0.008f),0,h-22.0f,false);
        g.setGradientFill(grad);g.fillPath(area);
        g.setColour(juce::Colour(0xffd8c4ee).withAlpha(0.44f));g.strokePath(peak,juce::PathStrokeType(0.9f));
        g.setColour(owner.spectrumFrozen?juce::Colour(0xffffcf70):juce::Colour(0xffc99af8));g.strokePath(spectrum,juce::PathStrokeType(1.65f));
        if(owner.spectrumGrabActive){
            g.setColour(juce::Colour(0xff8be3dc).withAlpha(0.96f));
            g.strokePath(grabbed,juce::PathStrokeType(2.0f));
            g.setFont(9.0f);g.drawText("GRABBED REFERENCE",juce::Rectangle<int>((int)plotW-142,7,132,14),juce::Justification::centredRight);
        }
    }
    juce::Path response;std::vector<juce::Point<float>> responsePts;responsePts.reserve((size_t)plotW);
    for(int px=0;px<(int)plotW;++px){
        const float hz=20.0f*std::pow(1000.0f,(float)px/plotW);
        const float db=owner.processor.getResponseDbAt(hz);
        responsePts.emplace_back((float)px,h*(0.5f-juce::jlimit(-24.0f,24.0f,db)/48.0f));
    }
    if(!responsePts.empty()){
        response.startNewSubPath(responsePts.front());
        for(size_t i=1;i+1<responsePts.size();++i){const auto mid=(responsePts[i]+responsePts[i+1])*0.5f;response.quadraticTo(responsePts[i],mid);}
        if(responsePts.size()>1)response.lineTo(responsePts.back());
    }
    juce::Path responseFill=response;responseFill.lineTo(plotW,h*0.5f);responseFill.lineTo(0.0f,h*0.5f);responseFill.closeSubPath();
    g.setColour(juce::Colour(0xffb47be8).withAlpha(0.10f));g.fillPath(responseFill);
    g.setColour(juce::Colour(0xffb879ef).withAlpha(0.22f));g.strokePath(response,juce::PathStrokeType(7.0f));
    g.setColour(juce::Colour(0xfff0dcff));g.strokePath(response,juce::PathStrokeType(2.25f));
    g.setColour(juce::Colour(0xffd7a9ff).withAlpha(0.85f));g.strokePath(response,juce::PathStrokeType(0.75f));
    for(int b=0;b<NocturneEQAudioProcessor::bandCount;++b){
        if(owner.processor.parameters.getRawParameterValue(key(b,"enabled"))->load()<0.5f)continue;
        const float f=owner.processor.parameters.getRawParameterValue(key(b,"frequency"))->load();
        const float v=owner.processor.parameters.getRawParameterValue(key(b,"gain"))->load();
        const float x=plotW*std::log(f/20.0f)/std::log(1000.0f),y=h*(0.5f-v/48.0f);
        const auto colour=bandColour(b);
        if(b==owner.selected){
            g.setColour(colour.withAlpha(0.11f));g.fillEllipse(x-24,y-24,48,48);
            g.setColour(colour.withAlpha(0.25f));g.drawEllipse(x-19,y-19,38,38,1.0f);
            g.setColour(colour.withAlpha(0.42f));g.drawEllipse(x-13,y-13,26,26,1.0f);
        } else {g.setColour(colour.withAlpha(0.08f));g.fillEllipse(x-13,y-13,26,26);}
        g.setColour(colour.withAlpha(0.32f));g.fillEllipse(x-7.5f,y-7.5f,15,15);
        g.setColour(b==owner.selected?juce::Colour(0xfffff5ff):colour);g.fillEllipse(x-4.2f,y-4.2f,8.4f,8.4f);
        g.setColour(juce::Colour(0xff09070e));g.drawEllipse(x-4.2f,y-4.2f,8.4f,8.4f,1.0f);
        if(b==owner.selected){
            g.setColour(colour);g.drawEllipse(x-11,y-11,22,22,1.5f);
            const float hz=owner.processor.parameters.getRawParameterValue(key(b,"frequency"))->load();
            const float db=owner.processor.parameters.getRawParameterValue(key(b,"gain"))->load();
            const juce::String readout=juce::String("B")+juce::String(b+1)+"  /  "+juce::String(hz>=1000.0f?hz/1000.0f:hz, hz>=1000.0f?2:0)+(hz>=1000.0f?" kHz":" Hz")+"  /  "+juce::String(db,1)+" dB";
            g.setFont(juce::Font(juce::FontOptions(9.0f,juce::Font::bold)));
            auto tag=juce::Rectangle<float>(juce::jlimit(4.0f,plotW-150.0f,x-66.0f),juce::jlimit(5.0f,h-30.0f,y-35.0f),132.0f,19.0f);
            g.setColour(juce::Colour(0xff100b17).withAlpha(0.94f));g.fillRoundedRectangle(tag,4.0f);
            g.setColour(colour.withAlpha(0.9f));g.drawRoundedRectangle(tag,4.0f,0.9f);            g.setColour(juce::Colour(0xfffff2ff));g.drawFittedText(readout,tag.toNearestInt().reduced(4,1),juce::Justification::centred,1);
        }
    }
    // Return to full component coordinates and draw independent L/R meters in the graph gutters.
    g.addTransform(juce::AffineTransform::translation(-28.0f, 0.0f));
    const float meterTop=34.0f,meterHeight=juce::jmax(48.0f,h-88.0f);
    const float meterW=5.0f, meterGap=3.0f;
    const float inX=8.0f,outX=w-8.0f-(meterW*2.0f+meterGap);
    const juce::Colour meterTrack(0xff17131f);
    auto drawMeter=[&](float x,float peak,juce::Colour accent,const juce::String& channel){
        const float db=juce::Decibels::gainToDecibels(peak,-60.0f);
        const float level=juce::jmap(juce::jlimit(-60.0f,0.0f,db),-60.0f,0.0f,0.0f,meterHeight);
        g.setColour(meterTrack);g.fillRoundedRectangle(x,meterTop,meterW,meterHeight,2.5f);
        g.setColour(accent.withAlpha(0.92f));g.fillRoundedRectangle(x,meterTop+meterHeight-level,meterW,level,2.0f);
        g.setColour(juce::Colour(0xffbca9ca));g.setFont(7.0f);
        g.drawText(channel,(int)x-1,(int)(meterTop+meterHeight+3.0f),meterW+2.0f,9,juce::Justification::centred);
    };
    for(int tick : {-48,-24,-12,-6,0}){
        const float y=meterTop+meterHeight*(1.0f-(float)(tick+60)/60.0f);
        g.setColour(juce::Colour(0xffbca9ca).withAlpha(0.38f));
        g.drawHorizontalLine((int)y,inX-2.0f,inX+meterW*2.0f+meterGap+2.0f);
        g.drawHorizontalLine((int)y,outX-2.0f,outX+meterW*2.0f+meterGap+2.0f);
    }
    drawMeter(inX,owner.processor.getInputChannelPeak(0),juce::Colour(0xffa875d7),"L");
    drawMeter(inX+meterW+meterGap,owner.processor.getInputChannelPeak(1),juce::Colour(0xffa875d7),"R");
    drawMeter(outX,owner.processor.getOutputChannelPeak(0),juce::Colour(0xffb5d98b),"L");
    drawMeter(outX+meterW+meterGap,owner.processor.getOutputChannelPeak(1),juce::Colour(0xffb5d98b),"R");
    g.setFont(7.0f);g.setColour(juce::Colour(0xffc9b9d4));
    g.drawText("IN",inX-1.0f,meterTop-13.0f,18.0f,10.0f,juce::Justification::centred);
    g.drawText("OUT",outX-2.0f,meterTop-13.0f,20.0f,10.0f,juce::Justification::centred);
}
void NocturneEQAudioProcessorEditor::paint(juce::Graphics& g){
    g.fillAll(juce::Colour(0xff050509));
    if(backgroundImage.isValid()) {
        constexpr float designW=1040.0f,designH=720.0f;
        const float scale=juce::jmin((float)getWidth()/designW,(float)getHeight()/designH);
        const int w=juce::roundToInt(designW*scale),h=juce::roundToInt(designH*scale);
        const int x=(getWidth()-w)/2,y=(getHeight()-h)/2;
        g.drawImage(backgroundImage, juce::Rectangle<float>((float)x,(float)y,(float)w,(float)h), juce::RectanglePlacement::centred);
        g.setColour(juce::Colour(0xff07040d).withAlpha(0.18f));g.fillRect(x,y,w,h);

        // A restrained translucent violet-glass surface separates only the
        // EQ graph, band selectors and main dial row from the artwork.
        const juce::Rectangle<float> workSurface(
            (float)x + 96.0f * scale, (float)y + 194.0f * scale,
            848.0f * scale, 408.0f * scale);
        juce::ColourGradient surfaceTint(
            juce::Colour(0xff21172b).withAlpha(0.23f),
            workSurface.getX(), workSurface.getY(),
            juce::Colour(0xff100c17).withAlpha(0.19f),
            workSurface.getRight(), workSurface.getBottom(), false);
        g.setGradientFill(surfaceTint);
        g.fillRoundedRectangle(workSurface, 12.0f * scale);
        g.setColour(juce::Colour(0xffc19ae4).withAlpha(0.16f));
        g.drawRoundedRectangle(workSurface, 12.0f * scale, 1.0f * scale);
    }
    if (resonancePanelVisible) {
        constexpr float designW = 1040.0f, designH = 720.0f;
        const float scale = juce::jmin((float)getWidth()/designW, (float)getHeight()/designH);
        const float ox = ((float)getWidth() - designW*scale) * 0.5f;
        const float oy = ((float)getHeight() - designH*scale) * 0.5f;
        auto panelBounds = juce::Rectangle<float>(ox + 110.0f*scale, oy + 204.0f*scale, 820.0f*scale, 220.0f*scale);
        g.setColour(juce::Colour(0xf20b0811));
        g.fillRoundedRectangle(panelBounds, 10.0f*scale);
        g.setColour(juce::Colour(0xff8e62b5).withAlpha(0.65f));
        g.drawRoundedRectangle(panelBounds, 10.0f*scale, 1.0f*scale);
    }
    g.setColour(juce::Colour(0xff59416b).withAlpha(0.48f));
    g.drawRoundedRectangle(getLocalBounds().toFloat().reduced(5.0f),10.0f,1.0f);
}
void NocturneEQAudioProcessorEditor::resized(){
    // Keep the complete interface aligned to the artwork while moving the
    // working surface lower. The graph and control groups are slightly
    // compacted vertically so the footer remains clear at the default size.
    constexpr float designW=1040.0f, designH=720.0f;
    const float scale=juce::jmin((float)getWidth()/designW,(float)getHeight()/designH);
    const int ox=juce::roundToInt(((float)getWidth()-designW*scale)*0.5f);
    const int oy=juce::roundToInt(((float)getHeight()-designH*scale)*0.5f);
    auto b=[&](int x,int y,int w,int h){return juce::Rectangle<int>(ox+juce::roundToInt(x*scale),oy+juce::roundToInt(y*scale),juce::jmax(1,juce::roundToInt(w*scale)),juce::jmax(1,juce::roundToInt(h*scale)));};

    // Keep the larger centered NOCTURNE mark, with the controls starting lower.
    logo.setBounds(b(170,8,700,112));

    // Upper utility row: lowered and kept centered over the graph.
    addButton.setBounds(b(225,132,76,28));
    bypass.setBounds(b(307,132,76,28));
    abButton.setBounds(b(389,132,76,28));
    undoButton.setBounds(b(471,132,76,28));
    redoButton.setBounds(b(553,132,76,28));
    bandPreset.setBounds(b(635,132,180,28));
    learnButton.setBounds(b(825,132,100,28));

    // Analyzer / graph action row follows the utility row.
    analyzer.setBounds(b(183,166,92,28));
    freezeSpectrum.setBounds(b(280,166,92,28));
    mixView.setBounds(b(377,166,92,28));
    sketch.setBounds(b(474,166,92,28));
    grabButton.setBounds(b(571,166,92,28));
    captureReferenceButton.setBounds(b(668,166,92,28));
    matchButton.setBounds(b(765,166,92,28));

    // The graph is moved down and made a little shorter to protect the
    // selector, dial and footer rows from crowding.
    graph.setBounds(b(110,204,820,220));
    resonanceTitle.setBounds(b(110,204,820,25));
    const int rowY = 232, rowH = 27;
    for (int i = 0; i < NocturneEQAudioProcessor::resonanceCandidateCount; ++i) {
        const int column = i / 6, row = i % 6;
        const int x = 116 + column * 410, y = rowY + row * rowH;
        resonanceLabels[(size_t)i].setBounds(b(x,y,205,23));
        resonanceSelections[(size_t)i].setBounds(b(x+207,y,48,23));
        resonanceNotchButtons[(size_t)i].setBounds(b(x+258,y,72,23));
        resonanceSoloButtons[(size_t)i].setBounds(b(x+333,y,68,23));
    }
    resonanceAddSelected.setBounds(b(430,397,125,25));
    resonanceAddAll.setBounds(b(562,397,90,25));
    resonanceClose.setBounds(b(659,397,130,25));


    // Center the band/filter selectors directly beneath the graph.
    auto selectors=b(204,432,632,32);
    bandLabel.setBounds(selectors.removeFromLeft(66).reduced(2,2));
    bandPicker.setBounds(selectors.removeFromLeft(74).reduced(2,2));
    active.setBounds(selectors.removeFromLeft(72).reduced(2,2));
    type.setBounds(selectors.removeFromLeft(100).reduced(2,2));
    slope.setBounds(selectors.removeFromLeft(92).reduced(2,2));
    bandChannel.setBounds(selectors.removeFromLeft(142).reduced(2,2));

    // Slightly tighter dial row, moved lower with the rest of the interface.
    auto dialRow=b(260,474,520,116);
    const int dialWidth=130;
    auto dial=[&](juce::Label& label,juce::Slider& slider,const juce::String& caption){
        auto cell=dialRow.removeFromLeft(dialWidth);
        label.setText(caption,juce::dontSendNotification);
        label.setJustificationType(juce::Justification::centred);
        label.setBounds(cell.removeFromTop(12).reduced(3,0));
        slider.setBounds(cell.reduced(3,0));
    };
    dial(fLabel,freq,"FREQUENCY");
    dial(gLabel,gain,"GAIN");
    dial(qLabel,q,"Q / WIDTH");
    dial(outLabel,output,"OUTPUT");

    const bool show=dynamicBand.getToggleState();
    const int dynX[]={116,311,506,701};
    juce::Label* labels[]={&dynThresholdLabel,&dynRangeLabel,&dynAttackLabel,&dynReleaseLabel};
    juce::Slider* sliders[]={&dynThreshold,&dynRange,&dynAttack,&dynRelease};
    for(int i=0;i<4;++i){
        labels[i]->setBounds(b(dynX[i],606,180,15));
        sliders[i]->setBounds(b(dynX[i],622,190,20));
        labels[i]->setVisible(show);
        sliders[i]->setVisible(show);
    }

    footer.setBounds(b(18,674,190,26));
    // Footer controls share one centered row; Dynamic and MIDI Learn remain here.
    int footerX=250;
    auto footerButton=[&](juce::Component& component,int width){
        component.setBounds(b(footerX,674,width,26));
        footerX+=width+5;
    };
    footerButton(deleteButton,70);
    footerButton(resetButton,68);
    footerButton(phaseMode,112);
    footerButton(analyzerSmoothing,66);
    footerButton(analyzerSource,94);
    footerButton(channelMode,104);
    footerButton(dynamicBand,82);
    footerButton(midiLearn,100);

    std::array<juce::Component*,6> footerComponents{{&deleteButton,&resetButton,&phaseMode,&analyzerSmoothing,&analyzerSource,&channelMode}};
    for(auto* component : footerComponents) component->setVisible(!show);
    dynamicBand.setVisible(true);
    midiLearn.setVisible(true);
}

void NocturneEQAudioProcessorEditor::undoEdit(){if(undoStates.empty())return;redoStates.push_back(processor.parameters.copyState());auto state=undoStates.back();undoStates.pop_back();processor.parameters.replaceState(state);lastStateXml=processor.parameters.copyState().toXmlString();graph.repaint();}
void NocturneEQAudioProcessorEditor::redoEdit(){if(redoStates.empty())return;undoStates.push_back(processor.parameters.copyState());auto state=redoStates.back();redoStates.pop_back();processor.parameters.replaceState(state);lastStateXml=processor.parameters.copyState().toXmlString();graph.repaint();}
void NocturneEQAudioProcessorEditor::grabSpectrum(){
    // Capture a visual reference only. Keep the live analyzer and EQ parameters untouched.
    for(int i=0;i<NocturneEQAudioProcessor::analyserBins;++i){
        const float value=spectrumFrozen?frozenSpectrum[(size_t)i]:processor.getSpectrumBin(i);
        grabbedSpectrum[(size_t)i]=juce::jlimit(0.0f,1.0f,value);
    }
    spectrumGrabActive=true;
    graph.repaint();
}
void NocturneEQAudioProcessorEditor::matchSpectrum(){
    if(!referenceCaptured)return;    int made=0;
    for(int band=0;band<12;++band){
        const float hz=31.0f*std::pow(20000.0f/31.0f,(float)band/11.0f);
        const int bin=juce::jlimit(1,NocturneEQAudioProcessor::analyserBins-2,(int)std::round(hz*4096.0/juce::jmax(1.0,processor.getSampleRate())));
        const float current=processor.getSpectrumBin(bin),target=referenceSpectrum[(size_t)bin];
        const float delta=juce::jlimit(-6.0f,6.0f,(target-current)*96.0f);
        if(std::abs(delta)<0.8f)continue;
        int free=-1;for(int b=0;b<NocturneEQAudioProcessor::bandCount;++b)if(processor.parameters.getRawParameterValue(key(b,"enabled"))->load()<0.5f){free=b;break;}if(free<0)break;
        auto set=[&](const juce::String& name,float value){auto* p=processor.parameters.getParameter(key(free,name));p->setValueNotifyingHost(p->convertTo0to1(value));};
        set("frequency",hz);set("gain",delta);set("q",1.0f);set("type",0);set("enabled",1);++made;
    }
    graph.repaint();
}
void NocturneEQAudioProcessorEditor::updateResonancePanel() {
    const int count = processor.getResonanceCandidateCount();
    if (!resonancePanelDismissed && (resonancePanelVisible || count > 0 || processor.isResonanceLearning() || processor.didResonanceLearningAutoStop())) {
        resonancePanelVisible = true;
        graph.setVisible(false);
        resonanceTitle.setVisible(true);
        resonanceAddSelected.setVisible(count > 0);
        resonanceAddAll.setVisible(count > 0);
        resonanceClose.setVisible(true);
        const bool noInput = processor.getInputPeak() < 0.0001f;
        resonanceTitle.setButtonText(processor.isResonanceLearning()
            ? "RESONANCE FINDER  |  ANALYZING  |  " + juce::String(count) + " FOUND"
            : (count > 0 ? "RESONANCE FINDER  |  " + juce::String(count) + " CANDIDATES"
               : (processor.didResonanceLearningAutoStop()
                    ? (noInput ? "NO INPUT SIGNAL  |  CHECK PLAYBACK / ROUTING"
                               : "SCAN COMPLETE  |  NO CLEAR RESONANCES FOUND")
                    : "SCAN STOPPED  |  NO CANDIDATES FOUND")));
        for (int i = 0; i < NocturneEQAudioProcessor::resonanceCandidateCount; ++i) {
            const bool available = i < count;
            auto& label = resonanceLabels[(size_t)i];
            label.setVisible(true);
            resonanceSelections[(size_t)i].setVisible(available);
            resonanceNotchButtons[(size_t)i].setVisible(available);
            resonanceSoloButtons[(size_t)i].setVisible(available);
            if (available) {
                const auto candidate = processor.getResonanceCandidate(i);
                label.setText(juce::String(i + 1) + ".  " + juce::String(candidate.frequencyHz, 1)
                    + " Hz   |   Q " + juce::String(candidate.qEstimate, 2)
                    + "   |   +" + juce::String(candidate.prominenceDb, 1) + " dB"
                    + "   |   " + juce::String(juce::roundToInt(candidate.confidence * 100.0f)) + "%",
                    juce::dontSendNotification);
            } else {
                label.setText(processor.isResonanceLearning() ? "Listening for persistent peaks..." : "",
                              juce::dontSendNotification);
            }
        }
        repaint();
    }
}
void NocturneEQAudioProcessorEditor::addResonanceBands(bool selectedOnly) {
    int made = 0, firstCreatedBand = -1;
    const int count = processor.getResonanceCandidateCount();
    for (int i = 0; i < count; ++i) {
        if (selectedOnly && !resonanceSelections[(size_t)i].getToggleState()) continue;
        int freeBand = -1;
        for (int band = 0; band < NocturneEQAudioProcessor::bandCount; ++band)
            if (processor.parameters.getRawParameterValue(key(band, "enabled"))->load() < 0.5f) {
                freeBand = band; break;
            }
        if (freeBand < 0) break;
        const auto candidate = processor.getResonanceCandidate(i);
        auto set = [this, freeBand](const juce::String& name, float value) {
            if (auto* parameter = processor.parameters.getParameter(key(freeBand, name)))
                parameter->setValueNotifyingHost(parameter->convertTo0to1(value));
        };
        set("frequency", candidate.frequencyHz);
        set("gain", -6.0f);
        set("q", candidate.qEstimate);
        set("type", 5.0f);
        set("slope", 0.0f);
        set("dynamic", 0.0f);
        set("enabled", 1.0f);
        if (firstCreatedBand < 0) firstCreatedBand = freeBand;
        ++made;
    }
    if (made > 0) {
        selectBand(firstCreatedBand);
        footer.setText("RESONANCE FINDER  |  " + juce::String(made) + " NOTCH BANDS ADDED", juce::dontSendNotification);
        graph.repaint();
    } else {
        footer.setText(selectedOnly ? "SELECT CANDIDATES TO ADD" : "NO FREE EQ BANDS AVAILABLE", juce::dontSendNotification);
    }
}
void NocturneEQAudioProcessorEditor::timerCallback(){
    const int learned=processor.learnedMidiCC.load(std::memory_order_relaxed);if(learned>=0&&learned!=lastLearnedCC){lastLearnedCC=learned;auto* cc=processor.parameters.getParameter("midi_cc");cc->setValueNotifyingHost(cc->convertTo0to1((float)learned));auto* learn=processor.parameters.getParameter("midi_learn");learn->setValueNotifyingHost(0.0f);midiLearn.setToggleState(false,juce::dontSendNotification);}
    const int midiCounter=processor.midiCCCounter.load(std::memory_order_relaxed);if(midiCounter!=lastMidiCounter){lastMidiCounter=midiCounter;const int value=processor.midiCCValue.load(std::memory_order_relaxed);const int band=juce::roundToInt(processor.parameters.getRawParameterValue("midi_band")->load());if(value>=0){auto* gainParam=processor.parameters.getParameter(key(band,"gain"));gainParam->setValueNotifyingHost(gainParam->convertTo0to1(juce::jmap((float)value,0.0f,127.0f,-24.0f,24.0f)));}}
    if(processor.isResonanceLearning()){
        learnButton.setButtonText("STOP LEARN");
        footer.setText("RESONANCE SCAN  |  LISTENING  |  "+juce::String(processor.getResonanceCandidateCount())+" CANDIDATES",juce::dontSendNotification);
    } else {
        learnButton.setButtonText("LEARN");
        if(processor.didResonanceLearningAutoStop()) {
            const int found = processor.getResonanceCandidateCount();
            footer.setText(found > 0
                ? "SCAN COMPLETE  |  "+juce::String(found)+" CANDIDATES FOUND"
                : "SCAN COMPLETE  |  NO CLEAR RESONANCES FOUND",
                juce::dontSendNotification);
        } else if(processor.getResonanceCandidateCount()>0) {
            footer.setText("RESONANCE SCAN  |  "+juce::String(processor.getResonanceCandidateCount())+" CANDIDATES FOUND",juce::dontSendNotification);
        } else if(footer.getText().startsWith("RESONANCE SCAN")) {
            footer.setText("NOCTURNE EQ  |  48-BAND PARAMETRIC ENGINE",juce::dontSendNotification);
        }
    }
    if (resonancePanelVisible || processor.isResonanceLearning() || processor.getResonanceCandidateCount() > 0 || processor.didResonanceLearningAutoStop()) updateResonancePanel();
    if(learnButton.getToggleState()!=processor.isResonanceLearning())
        learnButton.setToggleState(processor.isResonanceLearning(),juce::dontSendNotification);
    if(++historyTick>=12){historyTick=0;const auto state=processor.parameters.copyState();const auto xml=state.toXmlString();if(xml!=lastStateXml){auto previousXml=juce::XmlDocument::parse(lastStateXml);if(previousXml)undoStates.push_back(juce::ValueTree::fromXml(*previousXml));if(undoStates.size()>80)undoStates.erase(undoStates.begin());redoStates.clear();lastStateXml=xml;}}
    for(int i=0;i<NocturneEQAudioProcessor::analyserBins;++i){const float v=juce::jlimit(0.0f,1.0f,processor.getSpectrumBin(i));peakHold[(size_t)i]=juce::jmax(v,peakHold[(size_t)i]*0.985f);}
    graph.repaint();
}