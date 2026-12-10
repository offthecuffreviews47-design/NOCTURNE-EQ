#include "PluginProcessor.h"
#include "PluginEditor.h"
namespace {
juce::String pid(int b,const juce::String& s){ return "band"+juce::String(b+1)+"_"+s; }
}
NocturneEQAudioProcessor::NocturneEQAudioProcessor()
 : AudioProcessor(BusesProperties().withInput("Input",juce::AudioChannelSet::stereo(),true).withOutput("Output",juce::AudioChannelSet::stereo(),true)),
   parameters(*this,nullptr,"NOCTURNE_EQ_STATE",createParameterLayout())
{
 for(int i=0;i<bandCount;++i){ auto& b=bands[(size_t)i]; b.enabled=parameters.getRawParameterValue(pid(i,"enabled")); b.frequency=parameters.getRawParameterValue(pid(i,"frequency")); b.gain=parameters.getRawParameterValue(pid(i,"gain")); b.q=parameters.getRawParameterValue(pid(i,"q")); b.type=parameters.getRawParameterValue(pid(i,"type")); }
 for(auto& v:spectrum) v.store(0.0f);
}
juce::AudioProcessorValueTreeState::ParameterLayout NocturneEQAudioProcessor::createParameterLayout(){
 juce::AudioProcessorValueTreeState::ParameterLayout p;
 const juce::StringArray types{"Bell","Low Cut","High Cut","Low Shelf","High Shelf","Notch"};
 for(int i=0;i<bandCount;++i){
  const auto n="Band "+juce::String(i+1)+" ";
  const float f=juce::jlimit(20.0f,20000.0f,20.0f*std::pow(1000.0f,(float)i/(float)(bandCount-1)));
  p.add(std::make_unique<juce::AudioParameterBool>(juce::ParameterID{pid(i,"enabled"),1},n+"Enabled",false));
  p.add(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{pid(i,"frequency"),1},n+"Frequency",juce::NormalisableRange<float>(20,20000,0.01f,0.25f),f,juce::AudioParameterFloatAttributes().withLabel("Hz")));
  p.add(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{pid(i,"gain"),1},n+"Gain",juce::NormalisableRange<float>(-24,24,0.01f),0,juce::AudioParameterFloatAttributes().withLabel("dB")));
  p.add(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{pid(i,"q"),1},n+"Q",juce::NormalisableRange<float>(0.1f,18.0f,0.001f,0.35f),1));
  p.add(std::make_unique<juce::AudioParameterChoice>(juce::ParameterID{pid(i,"type"),1},n+"Type",types,0));
 }
 return p;
}
void NocturneEQAudioProcessor::prepareToPlay(double sr,int){
 currentSampleRate=sr; analysisFifoIndex=0; analysisFifo.fill(0); fftBuffer.fill(0);
 for(auto& b:bands){ for(auto& s:b.state)s.reset(); b.lastFrequency=-1; b.wasEnabled=false; }
}
void NocturneEQAudioProcessor::releaseResources(){for(auto& b:bands)for(auto& s:b.state)s.reset();}
bool NocturneEQAudioProcessor::isBusesLayoutSupported(const BusesLayout& l)const{
 const auto& in=l.getMainInputChannelSet(); return in==l.getMainOutputChannelSet()&&(in==juce::AudioChannelSet::mono()||in==juce::AudioChannelSet::stereo());
}
NocturneEQAudioProcessor::Coefficients NocturneEQAudioProcessor::makeCoefficients(double sr,float freq,float gain,float q,int type)noexcept{
 const double f=juce::jlimit(10.0,sr*0.45,(double)freq), Q=juce::jlimit(0.1,18.0,(double)q);
 const double A=std::pow(10.0,(double)gain/40.0), w=juce::MathConstants<double>::twoPi*f/sr, cs=std::cos(w), sn=std::sin(w), alpha=sn/(2.0*Q);
 double b0=1,b1=0,b2=0,a0=1,a1=0,a2=0;
 if(type==1||type==2){ const bool low=type==1; b0=low?(1-cs)/2:(1+cs)/2; b1=low?1-cs:-(1+cs); b2=b0; a0=1+alpha; a1=-2*cs; a2=1-alpha; }
 else if(type==5){ b0=1; b1=-2*cs; b2=1; a0=1+alpha; a1=-2*cs; a2=1-alpha; }
 else if(type==3||type==4){
  const double S=1.0, al=sn/2.0*std::sqrt((A+1/A)*(1/S-1)+2), t=2*std::sqrt(A)*al;
  if(type==3){ b0=A*((A+1)-(A-1)*cs+t); b1=2*A*((A-1)-(A+1)*cs); b2=A*((A+1)-(A-1)*cs-t); a0=(A+1)+(A-1)*cs+t; a1=-2*((A-1)+(A+1)*cs); a2=(A+1)+(A-1)*cs-t; }
  else { b0=A*((A+1)+(A-1)*cs+t); b1=-2*A*((A-1)+(A+1)*cs); b2=A*((A+1)+(A-1)*cs-t); a0=(A+1)-(A-1)*cs+t; a1=2*((A-1)-(A+1)*cs); a2=(A+1)-(A-1)*cs-t; }
 } else { b0=1+alpha*A; b1=-2*cs; b2=1-alpha*A; a0=1+alpha/A; a1=-2*cs; a2=1-alpha/A; }
 Coefficients c; c.b0=(float)(b0/a0); c.b1=(float)(b1/a0); c.b2=(float)(b2/a0); c.a1=(float)(a1/a0); c.a2=(float)(a2/a0); return c;
}
void NocturneEQAudioProcessor::updateBand(Band& b)noexcept{
 const bool en=b.enabled->load(std::memory_order_relaxed)>0.5f;
 if(!en){ if(b.wasEnabled)for(auto& s:b.state)s.reset(); b.wasEnabled=false; return; }
 const float f=b.frequency->load(std::memory_order_relaxed),g=b.gain->load(std::memory_order_relaxed),qv=b.q->load(std::memory_order_relaxed),t=b.type->load(std::memory_order_relaxed);
 if(!b.wasEnabled||f!=b.lastFrequency||g!=b.lastGain||qv!=b.lastQ||t!=b.lastType){
  b.target=makeCoefficients(currentSampleRate,f,g,qv,(int)t);
  if(!b.wasEnabled)b.current=b.target;
  b.lastFrequency=f;b.lastGain=g;b.lastQ=qv;b.lastType=t;b.wasEnabled=true;
 }
}
void NocturneEQAudioProcessor::pushAnalyserSamples(const float* data,int n)noexcept{
 for(int i=0;i<n;++i){ analysisFifo[(size_t)analysisFifoIndex++]=data[i]; if(analysisFifoIndex==2048){ performAnalysis(); analysisFifoIndex=0; } }
}
void NocturneEQAudioProcessor::performAnalysis()noexcept{
 std::copy(analysisFifo.begin(),analysisFifo.end(),fftBuffer.begin()); window.multiplyWithWindowingTable(fftBuffer.data(),2048); fft.performFrequencyOnlyForwardTransform(fftBuffer.data());
 for(int i=0;i<analyserBins;++i){ const float v=juce::jlimit(0.0f,1.0f,std::sqrt(fftBuffer[(size_t)i]/2048.0f)*0.22f); const float old=spectrum[(size_t)i].load(std::memory_order_relaxed); spectrum[(size_t)i].store(juce::jmax(v,old*0.78f),std::memory_order_relaxed); }
}
void NocturneEQAudioProcessor::processBlock(juce::AudioBuffer<float>& buffer,juce::MidiBuffer&){
 juce::ScopedNoDenormals guard; const int channels=juce::jmin(2,getTotalNumInputChannels());
 for(int c=getTotalNumInputChannels();c<getTotalNumOutputChannels();++c)buffer.clear(c,0,buffer.getNumSamples());
 for(auto& b:bands)updateBand(b);
 const int n=buffer.getNumSamples();
 if(channels>0)pushAnalyserSamples(buffer.getReadPointer(0),n);
 for(int ch=0;ch<channels;++ch){ auto* d=buffer.getWritePointer(ch); for(int i=0;i<n;++i){ float x=d[i]; for(auto& b:bands)if(b.wasEnabled){ auto& c=b.current; const auto& t=b.target; constexpr float smooth=0.0025f; c.b0+=(t.b0-c.b0)*smooth;c.b1+=(t.b1-c.b1)*smooth;c.b2+=(t.b2-c.b2)*smooth;c.a1+=(t.a1-c.a1)*smooth;c.a2+=(t.a2-c.a2)*smooth; x=b.state[(size_t)ch].process(x,c); } d[i]=x; } }
}
juce::AudioProcessorEditor* NocturneEQAudioProcessor::createEditor(){return new NocturneEQAudioProcessorEditor(*this);}
void NocturneEQAudioProcessor::getStateInformation(juce::MemoryBlock& d){auto s=parameters.copyState();std::unique_ptr<juce::XmlElement>x(s.createXml());copyXmlToBinary(*x,d);}
void NocturneEQAudioProcessor::setStateInformation(const void* d,int n){std::unique_ptr<juce::XmlElement>x(getXmlFromBinary(d,n));if(x&&x->hasTagName(parameters.state.getType()))parameters.replaceState(juce::ValueTree::fromXml(*x));}
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter(){return new NocturneEQAudioProcessor();}