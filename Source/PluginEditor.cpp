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
    setSize(1180,760); setResizable(true,true); setResizeLimits(820,600,1920,1200);
    logoImage=juce::ImageFileFormat::loadFrom(BinaryData::logo2_png,BinaryData::logo2_pngSize);
    auto knobOnImage = juce::ImageFileFormat::loadFrom(BinaryData::knob_on_png, BinaryData::knob_on_pngSize);
    auto knobOffImage = juce::ImageFileFormat::loadFrom(BinaryData::knob_off_png, BinaryData::knob_off_pngSize);
    if (knobOnImage.isValid()) knobOnImage = knobOnImage.rescaled(512, 512, juce::Graphics::highResamplingQuality);
    if (knobOffImage.isValid()) knobOffImage = knobOffImage.rescaled(512, 512, juce::Graphics::highResamplingQuality);
    knobLookAndFeel.setImages(knobOnImage, knobOffImage);
    logo.setImage(logoImage); logo.setImagePlacement(juce::RectanglePlacement::centred);
    addAndMakeVisible(logo);
    bandLabel.setColour(juce::Label::textColourId,text); bandLabel.setFont(juce::Font(juce::FontOptions(15.0f,juce::Font::bold))); addAndMakeVisible(bandLabel);
    footer.setText("NOCTURNE EQ     •     24-BAND PARAMETRIC ENGINE",juce::dontSendNotification);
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
    type.addItemList({"Bell","Low Cut","High Cut","Low Shelf","High Shelf","Notch","Band Pass","All Pass"},1);addAndMakeVisible(type);
    bandPicker.setTextWhenNothingSelected("BAND");for(int i=1;i<=24;++i)bandPicker.addItem("Band "+juce::String(i),i);addAndMakeVisible(bandPicker);
    active.setButtonText("BAND ON");active.setColour(juce::ToggleButton::textColourId,text);addAndMakeVisible(active);
    bypass.setButtonText("BYPASS");bypass.setColour(juce::ToggleButton::textColourId,text);bypass.setColour(juce::ToggleButton::tickColourId,violet);addAndMakeVisible(bypass);
    analyzer.setButtonText("SPECTRUM");analyzer.setToggleState(true,juce::dontSendNotification);analyzer.setColour(juce::ToggleButton::textColourId,text);addAndMakeVisible(analyzer);
    mixView.setButtonText("MIX VIEW");mixView.setColour(juce::ToggleButton::textColourId,text);mixView.setColour(juce::ToggleButton::tickColourId,violet);addAndMakeVisible(mixView);
    freezeSpectrum.setButtonText("FREEZE");freezeSpectrum.setColour(juce::ToggleButton::textColourId,text);freezeSpectrum.setColour(juce::ToggleButton::tickColourId,violet);addAndMakeVisible(freezeSpectrum);
    for(auto* b:{&addButton,&deleteButton,&resetButton,&abButton}){b->setColour(juce::TextButton::buttonColourId,panel2);b->setColour(juce::TextButton::textColourOffId,text);addAndMakeVisible(*b);}
    addAndMakeVisible(graph);
    fa=std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(processor.parameters,key(0,"frequency"),freq);
    ga=std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(processor.parameters,key(0,"gain"),gain);
    qa=std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(processor.parameters,key(0,"q"),q);
    ta=std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(processor.parameters,key(0,"type"),type);
    ea=std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(processor.parameters,key(0,"enabled"),active);
    outAttach=std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(processor.parameters,"output_gain",output);
    bypassAttach=std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(processor.parameters,"global_bypass",bypass);
    bandPicker.onChange=[this]{selectBand(bandPicker.getSelectedId()-1);};
    addButton.onClick=[this]{addBandAt({graph.getWidth()*0.5f,graph.getHeight()*0.5f});};
    deleteButton.onClick=[this]{removeSelected();};
    resetButton.onClick=[this]{resetSelected();};
    analyzer.onClick=[this]{analyzerEnabled=analyzer.getToggleState();graph.repaint();};
    mixView.onClick=[this]{mixViewEnabled=mixView.getToggleState();graph.repaint();};
    freezeSpectrum.onClick=[this]{spectrumFrozen=freezeSpectrum.getToggleState();if(spectrumFrozen)for(int i=0;i<NocturneEQAudioProcessor::analyserBins;++i)frozenSpectrum[(size_t)i]=processor.getSpectrumBin(i);graph.repaint();};
    abButton.onClick=[this]{toggleAB();};
    selectBand(0);startTimerHz(60);
}
NocturneEQAudioProcessorEditor::~NocturneEQAudioProcessorEditor(){stopTimer();for(auto* s:{&freq,&gain,&q,&output})s->setLookAndFeel(nullptr);}
float NocturneEQAudioProcessorEditor::frequencyToX(float f)const{
    return graph.getWidth()*std::log(juce::jlimit(20.0f,20000.0f,f)/20.0f)/std::log(1000.0f);
}
float NocturneEQAudioProcessorEditor::xToFrequency(float x)const{
    return 20.0f*std::pow(1000.0f,juce::jlimit(0.0f,1.0f,x/(float)juce::jmax(1,graph.getWidth())));
}
void NocturneEQAudioProcessorEditor::selectBand(int b){
    selected=juce::jlimit(0,23,b);bandPicker.setSelectedId(selected+1,juce::dontSendNotification);
    fa.reset();ga.reset();qa.reset();ta.reset();ea.reset();
    bandLabel.setText("BAND "+juce::String(selected+1),juce::dontSendNotification);
    fa=std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(processor.parameters,key(selected,"frequency"),freq);
    ga=std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(processor.parameters,key(selected,"gain"),gain);
    qa=std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(processor.parameters,key(selected,"q"),q);
    ta=std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(processor.parameters,key(selected,"type"),type);
    ea=std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(processor.parameters,key(selected,"enabled"),active);
    graph.repaint();
}
int NocturneEQAudioProcessorEditor::hitBand(juce::Point<float> p)const{
    int found=-1;float best=22.0f;
    for(int i=0;i<24;++i){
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
    int free=-1;for(int i=0;i<24;++i)if(processor.parameters.getRawParameterValue(key(i,"enabled"))->load()<0.5f){free=i;break;}
    if(free<0)return;selectBand(free);
    auto* ep=processor.parameters.getParameter(key(free,"enabled"));ep->setValueNotifyingHost(1.0f);
    moveSelected(p);graph.repaint();
}
void NocturneEQAudioProcessorEditor::removeSelected(){
    auto* ep=processor.parameters.getParameter(key(selected,"enabled"));ep->setValueNotifyingHost(0.0f);graph.repaint();
}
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
    if(e.mods.isRightButtonDown()){int hit=owner.hitBand(e.position);if(hit>=0){owner.selectBand(hit);owner.removeSelected();}return;}
    int hit=owner.hitBand(e.position);
    if(hit>=0)owner.selectBand(hit);else owner.addBandAt(e.position);
    owner.graph.repaint();
}
void NocturneEQAudioProcessorEditor::Graph::mouseDrag(const juce::MouseEvent& e){owner.moveSelected(e.position,e.mods.isShiftDown());repaint();}
void NocturneEQAudioProcessorEditor::Graph::mouseDoubleClick(const juce::MouseEvent& e){
    int hit=owner.hitBand(e.position);if(hit>=0){owner.selectBand(hit);auto* gp=owner.processor.parameters.getParameter(key(hit,"gain"));gp->setValueNotifyingHost(gp->convertTo0to1(0.0f));}
    else owner.addBandAt(e.position);repaint();
}
void NocturneEQAudioProcessorEditor::Graph::mouseWheelMove(const juce::MouseEvent&,const juce::MouseWheelDetails& w){
    auto* qp=owner.processor.parameters.getParameter(key(owner.selected,"q"));float old=owner.processor.parameters.getRawParameterValue(key(owner.selected,"q"))->load();
    float next=juce::jlimit(0.1f,18.0f,old*std::exp(-w.deltaY*0.16f));qp->setValueNotifyingHost(qp->convertTo0to1(next));repaint();
}
void NocturneEQAudioProcessorEditor::Graph::paint(juce::Graphics& g){
    auto r=getLocalBounds().toFloat();g.setColour(bg);g.fillRoundedRectangle(r,8);
    const float w=r.getWidth(),h=r.getHeight();
    const int dbs[]={-24,-18,-12,-6,0,6,12,18,24};
    for(int db:dbs){float y=h*(0.5f-(float)db/48.0f);g.setColour(db==0?juce::Colour(0xff65556f):grid);g.drawHorizontalLine((int)y,0,w);}
    const float freqs[]={20,30,40,50,60,80,100,150,200,300,400,500,700,1000,1500,2000,3000,4000,6000,8000,10000,15000,20000};
    for(float f:freqs){float x=w*std::log(f/20.0f)/std::log(1000.0f);bool major=(f==20||f==50||f==100||f==200||f==500||f==1000||f==2000||f==5000||f==10000||f==20000);
        g.setColour(major?juce::Colour(0xff51445a):grid.withAlpha(0.55f));g.drawVerticalLine((int)x,0,h);}
    g.setFont(10.0f);g.setColour(muted);
    for(int db:dbs){float y=h*(0.5f-(float)db/48.0f);g.drawText(juce::String(db),3,(int)y-7,28,14,juce::Justification::centredLeft);}
    g.setColour(muted.withAlpha(0.78f));g.setFont(9.0f);g.drawText("dB",5,5,24,12,juce::Justification::left);
    g.drawText(owner.spectrumFrozen?"SPECTRUM FROZEN":"LIVE INPUT SPECTRUM",38,5,190,12,juce::Justification::left);
    const std::pair<float,const char*> labels[]={{20,"20"},{50,"50"},{100,"100"},{200,"200"},{500,"500"},{1000,"1k"},{2000,"2k"},{5000,"5k"},{10000,"10k"},{20000,"20k"}};
    for(auto item:labels){float x=w*std::log(item.first/20.0f)/std::log(1000.0f);g.drawText(item.second,(int)x-17,(int)h-17,34,13,juce::Justification::centred);}
    if(owner.analyzerEnabled){
        if(owner.mixViewEnabled){
            int visibleInstances=0;
            for(int slot=0;slot<NocturneMixRegistry::maxInstances;++slot){
                const auto instanceId=NocturneEQAudioProcessor::getMixInstanceIdAt(slot);
                if(instanceId==0) continue;
                ++visibleInstances;
                if(instanceId==owner.processor.getMixInstanceId()) continue;
                const auto hue=std::fmod(0.11f+(float)(instanceId%13)*0.071f,1.0f);
                const auto traceColour=juce::Colour::fromHSV(hue,0.68f,0.95f,0.82f);
                juce::Path trace; bool traceStarted=false;
                for(int px=0;px<(int)w;px+=2){
                    const float hz=20.0f*std::pow(1000.0f,(float)px/w);
                    const double sampleRate=juce::jmax(1.0,owner.processor.getSampleRate());
                    const int bin=juce::jlimit(0,NocturneEQAudioProcessor::analyserBins-1,(int)std::round(hz*4096.0/sampleRate));
                    const float level=NocturneEQAudioProcessor::getMixSpectrumBin(slot,bin);
                    const float y=h-22-level*h*0.62f;
                    if(!traceStarted){trace.startNewSubPath((float)px,y);traceStarted=true;}else trace.lineTo((float)px,y);
                }
                g.setColour(traceColour);g.strokePath(trace,juce::PathStrokeType(1.35f));
            }
            g.setColour(violetBright);g.setFont(11.0f);
            g.drawText("MIX VIEW  /  "+juce::String(visibleInstances)+" REGISTERED INSTANCES",12,8,260,16,juce::Justification::left);
        }
        juce::Path spectrum, peak; bool spectrumStarted=false, peakStarted=false;
        spectrum.startNewSubPath(0.0f,h-22.0f);
        for(int px=0;px<(int)w;++px){
            const float hz=20.0f*std::pow(1000.0f,(float)px/juce::jmax(1.0f,w));
            const double sampleRate=juce::jmax(1.0,owner.processor.getSampleRate());
            const float binPosition=juce::jlimit(1.0f,(float)(NocturneEQAudioProcessor::analyserBins-2),hz*4096.0f/(float)sampleRate);
            const int bin=(int)binPosition;
            const float fraction=binPosition-(float)bin;
            const auto readBin=[&](int index){return owner.spectrumFrozen?owner.frozenSpectrum[(size_t)index]:owner.processor.getSpectrumBin(index);};
            const float level=juce::jmap(fraction,readBin(bin),readBin(bin+1));
            const float y=h-22.0f-level*h*0.86f;
            spectrum.lineTo((float)px,y);
            const float peakLevel=juce::jmax(level,juce::jmap(fraction,owner.peakHold[(size_t)bin],owner.peakHold[(size_t)(bin+1)]));
            const float py=h-22.0f-peakLevel*h*0.86f;
            if(!peakStarted){peak.startNewSubPath((float)px,py);peakStarted=true;}else peak.lineTo((float)px,py);
        }
        juce::Path spectrumFill=spectrum;spectrumFill.lineTo(w,h-22.0f);spectrumFill.lineTo(0.0f,h-22.0f);spectrumFill.closeSubPath();
        juce::ColourGradient spectrumGradient(juce::Colour(0xffb77bfa).withAlpha(0.34f),0,h*0.30f,
                                                juce::Colour(0xff6d438d).withAlpha(0.015f),0,h-22.0f,false);
        g.setGradientFill(spectrumGradient);g.fillPath(spectrumFill);
        g.setColour(juce::Colour(0xffcba4f5).withAlpha(0.78f));g.strokePath(peak,juce::PathStrokeType(1.0f));
        g.setColour(owner.spectrumFrozen?juce::Colour(0xffffcf70):juce::Colour(0xffc99af8));
        g.strokePath(spectrum,juce::PathStrokeType(1.8f));
    }
    juce::Path curve;bool started=false;
    for(int px=0;px<(int)w;px+=2){float f=20.0f*std::pow(1000.0f,(float)px/w);float db=owner.processor.getResponseDbAt(f);
        float y=h*(0.5f-juce::jlimit(-24.0f,24.0f,db)/48.0f);
        if(!started){curve.startNewSubPath((float)px,y);started=true;}else curve.lineTo((float)px,y);
    }
    g.setColour(violet.withAlpha(0.18f));juce::Path fill=curve;fill.lineTo(w,h*0.5f);fill.lineTo(0,h*0.5f);fill.closeSubPath();g.fillPath(fill);
    g.setColour(violetBright);g.strokePath(curve,juce::PathStrokeType(2.0f));
    for(int b=0;b<24;++b){if(owner.processor.parameters.getRawParameterValue(key(b,"enabled"))->load()<0.5f)continue;
        float f=owner.processor.parameters.getRawParameterValue(key(b,"frequency"))->load(),v=owner.processor.parameters.getRawParameterValue(key(b,"gain"))->load();
        float x=w*std::log(f/20.0f)/std::log(1000.0f),y=h*(0.5f-v/48.0f);auto c=bandColour(b);
        g.setColour(c.withAlpha(b==owner.selected?0.20f:0.10f));g.fillEllipse(x-13,y-13,26,26);
        g.setColour(b==owner.selected?text:c);g.fillEllipse(x-6,y-6,12,12);
        g.setColour(juce::Colour(0xff09070e));g.drawEllipse(x-6,y-6,12,12,1.2f);
        if(b==owner.selected){g.setColour(c);g.drawEllipse(x-10,y-10,20,20,1.5f);}
    }
}
void NocturneEQAudioProcessorEditor::paint(juce::Graphics& g){
    g.fillAll(bg);auto bounds=getLocalBounds().toFloat().reduced(10.0f);
    g.setColour(panel);g.fillRoundedRectangle(bounds,12.0f);
    g.setColour(juce::Colour(0xff493456));g.drawRoundedRectangle(bounds,12.0f,1.0f);
    g.setColour(juce::Colour(0xff382b42));g.drawHorizontalLine(100,22,(float)getWidth()-22);
    g.drawHorizontalLine(getHeight()-194,22,(float)getWidth()-22);
}
void NocturneEQAudioProcessorEditor::resized(){
    auto area=getLocalBounds().reduced(24);auto top=area.removeFromTop(68);
    logo.setBounds(top.withSizeKeepingCentre(250,58));
    area.removeFromTop(12);
    auto bottom=area.removeFromBottom(176);graph.setBounds(area.reduced(0,4));
    bandLabel.setBounds(bottom.removeFromTop(24));
    auto row=bottom.removeFromTop(142);
    auto left=row.removeFromLeft(128);bandPicker.setBounds(left.removeFromTop(28));active.setBounds(left.removeFromTop(30));
    type.setBounds(left.removeFromTop(32).reduced(0,2));
    auto buttons=row.removeFromLeft(116);addButton.setBounds(buttons.removeFromTop(29).reduced(2));deleteButton.setBounds(buttons.removeFromTop(27).reduced(2));resetButton.setBounds(buttons.removeFromTop(27).reduced(2));
    auto dial=[&](juce::Label& l,juce::Slider& s,int width){auto r=row.removeFromLeft(width);l.setBounds(r.removeFromTop(18));s.setBounds(r);};
    dial(fLabel,freq,142);dial(gLabel,gain,142);dial(qLabel,q,142);
    auto right=row.removeFromRight(180);outLabel.setBounds(right.removeFromTop(18));output.setBounds(right);
    auto topRight=getLocalBounds().reduced(24).removeFromTop(66).removeFromRight(590);
    bypass.setBounds(topRight.removeFromRight(82).reduced(2,15));analyzer.setBounds(topRight.removeFromRight(94).reduced(2,15));
    freezeSpectrum.setBounds(topRight.removeFromRight(82).reduced(2,15));mixView.setBounds(topRight.removeFromRight(96).reduced(2,15));abButton.setBounds(topRight.removeFromRight(72).reduced(2,15));
    footer.setBounds(26,getHeight()-22,400,14);
}
void NocturneEQAudioProcessorEditor::timerCallback(){
    if(!spectrumFrozen)for(int i=0;i<NocturneEQAudioProcessor::analyserBins;++i){const float v=processor.getSpectrumBin(i);peakHold[(size_t)i]=juce::jmax(v,peakHold[(size_t)i]*0.985f);}
    graph.repaint();
}
