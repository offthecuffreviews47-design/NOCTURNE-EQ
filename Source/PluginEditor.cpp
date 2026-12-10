#include "PluginEditor.h"
namespace { const juce::Colour bg{0xff09070e},panel{0xff17121e},violet{0xffb77bfa},fg{0xffeee7f5},dim{0xff95889f}; juce::String key(int b,const juce::String& s){return "band"+juce::String(b+1)+"_"+s;} }
NocturneEQAudioProcessorEditor::NocturneEQAudioProcessorEditor(NocturneEQAudioProcessor& p):AudioProcessorEditor(&p),processor(p),graph(*this){
 setSize(1060,680);setResizable(true,true);setResizeLimits(760,520,1800,1200);
 brand.setText("NOCTURNE",juce::dontSendNotification);brand.setFont(juce::Font(juce::FontOptions(28,juce::Font::bold)));brand.setColour(juce::Label::textColourId,fg);addAndMakeVisible(brand);
 sub.setText("E Q     /     PRECISION AUDIO",juce::dontSendNotification);sub.setFont(juce::Font(juce::FontOptions(10)));sub.setColour(juce::Label::textColourId,violet);addAndMakeVisible(sub);
 bandLabel.setColour(juce::Label::textColourId,fg);bandLabel.setFont(juce::Font(juce::FontOptions(15,juce::Font::bold)));addAndMakeVisible(bandLabel);
 for(auto* l:{&fLabel,&gLabel,&qLabel}){l->setColour(juce::Label::textColourId,dim);l->setFont(juce::Font(juce::FontOptions(10)));addAndMakeVisible(*l);}
 fLabel.setText("FREQUENCY",juce::dontSendNotification);gLabel.setText("GAIN",juce::dontSendNotification);qLabel.setText("Q / WIDTH",juce::dontSendNotification);
 for(auto* s:{&freq,&gain,&q}){s->setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);s->setTextBoxStyle(juce::Slider::TextBoxBelow,false,90,22);s->setColour(juce::Slider::rotarySliderFillColourId,violet);s->setColour(juce::Slider::thumbColourId,fg);s->setColour(juce::Slider::textBoxTextColourId,fg);s->setColour(juce::Slider::textBoxBackgroundColourId,panel);addAndMakeVisible(*s);}
 freq.setNumDecimalPlacesToDisplay(1);gain.setNumDecimalPlacesToDisplay(1);q.setNumDecimalPlacesToDisplay(2);
 type.addItemList({"Bell","Low Cut","High Cut","Low Shelf","High Shelf","Notch"},1);addAndMakeVisible(type);
 active.setButtonText("ACTIVE");active.setColour(juce::ToggleButton::textColourId,fg);addAndMakeVisible(active);
 addAndMakeVisible(graph);selectBand(0);startTimerHz(24);
}
NocturneEQAudioProcessorEditor::~NocturneEQAudioProcessorEditor(){stopTimer();}
void NocturneEQAudioProcessorEditor::selectBand(int b){
 selected=juce::jlimit(0,23,b);fa.reset();ga.reset();qa.reset();ta.reset();ea.reset();
 bandLabel.setText("BAND "+juce::String(selected+1),juce::dontSendNotification);auto& a=processor.parameters;
 fa=std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(a,key(selected,"frequency"),freq);
 ga=std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(a,key(selected,"gain"),gain);
 qa=std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(a,key(selected,"q"),q);
 ta=std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(a,key(selected,"type"),type);
 ea=std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(a,key(selected,"enabled"),active);graph.repaint();
}
int NocturneEQAudioProcessorEditor::hitBand(juce::Point<float> p)const{
 int found=-1;float best=20;for(int i=0;i<24;++i){if(processor.parameters.getRawParameterValue(key(i,"enabled"))->load()<.5f)continue;
 float f=processor.parameters.getRawParameterValue(key(i,"frequency"))->load(),g=processor.parameters.getRawParameterValue(key(i,"gain"))->load();
 float x=graph.getWidth()*std::log(f/20.0f)/std::log(1000.0f),y=graph.getHeight()*(.5f-g/60.0f),d=p.getDistanceFrom({x,y});if(d<best){best=d;found=i;}}
 return found;
}
void NocturneEQAudioProcessorEditor::moveSelected(juce::Point<float> p){
 float f=20.0f*std::pow(1000.0f,juce::jlimit(0.0f,1.0f,p.x/(float)graph.getWidth()));
 float g=juce::jlimit(-24.0f,24.0f,(.5f-p.y/(float)graph.getHeight())*60.0f);
 auto* fp=processor.parameters.getParameter(key(selected,"frequency"));auto* gp=processor.parameters.getParameter(key(selected,"gain"));
 fp->setValueNotifyingHost(fp->convertTo0to1(f));gp->setValueNotifyingHost(gp->convertTo0to1(g));
}
void NocturneEQAudioProcessorEditor::Graph::mouseDown(const juce::MouseEvent& e){
 int hit=owner.hitBand(e.position);if(hit>=0)owner.selectBand(hit);else{
 int free=-1;for(int i=0;i<24;++i)if(owner.processor.parameters.getRawParameterValue(key(i,"enabled"))->load()<.5f){free=i;break;}
 if(free>=0){owner.selectBand(free);auto* p=owner.processor.parameters.getParameter(key(free,"enabled"));p->setValueNotifyingHost(1.0f);}
 }owner.moveSelected(e.position);repaint();
}
void NocturneEQAudioProcessorEditor::Graph::mouseDrag(const juce::MouseEvent& e){owner.moveSelected(e.position);}
void NocturneEQAudioProcessorEditor::Graph::paint(juce::Graphics& g){
 auto r=getLocalBounds().toFloat();g.setColour(bg);g.fillRoundedRectangle(r,9);
 for(int i=0;i<=10;++i){float x=r.getWidth()*i/10.0f;g.setColour(juce::Colour(0xff302638));g.drawVerticalLine((int)x,0,r.getBottom());}
 for(int i=0;i<=8;++i){float y=r.getHeight()*i/8.0f;g.setColour(juce::Colour(0xff302638));g.drawHorizontalLine((int)y,0,r.getRight());}
 g.setColour(dim);g.setFont(10);const char* labels[]={"20","50","100","200","500","1k","2k","5k","10k","20k"};for(int i=0;i<10;++i)g.drawText(labels[i],(int)(r.getWidth()*i/9)-18,(int)r.getBottom()-17,36,13,juce::Justification::centred);
 juce::Path curve;bool started=false;for(int px=0;px<getWidth();px+=3){float f=20*std::pow(1000.0f,(float)px/(float)getWidth()),db=0;
 for(int b=0;b<24;++b){if(owner.processor.parameters.getRawParameterValue(key(b,"enabled"))->load()<.5f)continue;float bf=owner.processor.parameters.getRawParameterValue(key(b,"frequency"))->load(),v=owner.processor.parameters.getRawParameterValue(key(b,"gain"))->load(),qv=owner.processor.parameters.getRawParameterValue(key(b,"q"))->load();float oct=std::log2(f/bf);db+=v*std::exp(-.5f*std::pow(oct*qv*1.6f,2.0f));}
 float y=r.getHeight()*(.5f-juce::jlimit(-24.0f,24.0f,db)/60.0f);if(!started){curve.startNewSubPath((float)px,y);started=true;}else curve.lineTo((float)px,y);}
 g.setColour(violet);g.strokePath(curve,juce::PathStrokeType(2.1f));
 for(int b=0;b<24;++b){if(owner.processor.parameters.getRawParameterValue(key(b,"enabled"))->load()<.5f)continue;float f=owner.processor.parameters.getRawParameterValue(key(b,"frequency"))->load(),v=owner.processor.parameters.getRawParameterValue(key(b,"gain"))->load(),x=r.getWidth()*std::log(f/20.0f)/std::log(1000.0f),y=r.getHeight()*(.5f-v/60.0f);g.setColour(b==owner.selected?fg:violet);g.fillEllipse(x-5,y-5,10,10);g.setColour(violet.withAlpha(.45f));g.drawEllipse(x-9,y-9,18,18,1.2f);}
 juce::Path live;for(int i=0;i<NocturneEQAudioProcessor::analyserBins;++i){float x=(float)i/(NocturneEQAudioProcessor::analyserBins-1)*r.getWidth(),y=r.getBottom()-18-owner.processor.getSpectrumBin(i)*r.getHeight()*.72f;if(i==0)live.startNewSubPath(x,y);else live.lineTo(x,y);}g.setColour(juce::Colour(0xff9b70c9).withAlpha(.45f));g.strokePath(live,juce::PathStrokeType(1.0f));
}
void NocturneEQAudioProcessorEditor::paint(juce::Graphics& g){g.fillAll(bg);g.setColour(panel);g.fillRoundedRectangle(getLocalBounds().toFloat().reduced(10),12);g.setColour(juce::Colour(0xff493456));g.drawRoundedRectangle(getLocalBounds().toFloat().reduced(10),12,1);g.setColour(juce::Colour(0xff44304f));g.drawHorizontalLine(76,22,(float)getWidth()-22);}
void NocturneEQAudioProcessorEditor::resized(){
 auto a=getLocalBounds().reduced(24);auto h=a.removeFromTop(58);brand.setBounds(h.removeFromLeft(270));sub.setBounds(300,36,250,20);
 auto b=a.removeFromBottom(170);bandLabel.setBounds(b.removeFromTop(26));graph.setBounds(a.reduced(0,8));
 auto left=b.removeFromLeft(130);active.setBounds(left.removeFromTop(27));type.setBounds(left.removeFromTop(32).reduced(0,3));
 auto put=[](juce::Label& l,juce::Slider& s,juce::Rectangle<int> r){l.setBounds(r.removeFromTop(19));s.setBounds(r);};
 put(fLabel,freq,b.removeFromLeft(150));put(gLabel,gain,b.removeFromLeft(150));put(qLabel,q,b.removeFromLeft(150));
}
void NocturneEQAudioProcessorEditor::timerCallback(){graph.repaint();}