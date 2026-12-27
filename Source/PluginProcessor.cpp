#include "PluginProcessor.h"
#include "PluginEditor.h"
#include <complex>
namespace {
juce::String pid(int b,const juce::String& s){ return "band"+juce::String(b+1)+"_"+s; }
}
NocturneEQAudioProcessor::NocturneEQAudioProcessor()
 : AudioProcessor(BusesProperties().withInput("Input",juce::AudioChannelSet::stereo(),true).withInput("Sidechain",juce::AudioChannelSet::stereo(),true).withOutput("Output",juce::AudioChannelSet::stereo(),true)),
   parameters(*this,nullptr,"NOCTURNE_EQ_STATE",createParameterLayout())
{
 globalBypass=parameters.getRawParameterValue("global_bypass");
 outputGainDb=parameters.getRawParameterValue("output_gain");
 globalChannelMode=parameters.getRawParameterValue("channel_mode");
 analyzerSource=parameters.getRawParameterValue("analyzer_source");
 analyzerSmoothing=parameters.getRawParameterValue("analyzer_smoothing");
 phaseMode=parameters.getRawParameterValue("phase_mode");
 for(int i=0;i<bandCount;++i){ auto& b=bands[(size_t)i]; b.enabled=parameters.getRawParameterValue(pid(i,"enabled")); b.frequency=parameters.getRawParameterValue(pid(i,"frequency")); b.gain=parameters.getRawParameterValue(pid(i,"gain")); b.q=parameters.getRawParameterValue(pid(i,"q")); b.type=parameters.getRawParameterValue(pid(i,"type")); b.channel=parameters.getRawParameterValue(pid(i,"channel")); b.slope=parameters.getRawParameterValue(pid(i,"slope")); b.dynamicEnabled=parameters.getRawParameterValue(pid(i,"dynamic")); b.threshold=parameters.getRawParameterValue(pid(i,"threshold")); b.range=parameters.getRawParameterValue(pid(i,"range")); b.attack=parameters.getRawParameterValue(pid(i,"attack")); b.release=parameters.getRawParameterValue(pid(i,"release")); }
 for(auto& v:spectrum) v.store(0.0f);
 for(auto& preview : resonancePreviewEnabled) preview.store(false, std::memory_order_relaxed);
 mixHandle = NocturneMixRegistry::registerInstance();
}
juce::AudioProcessorValueTreeState::ParameterLayout NocturneEQAudioProcessor::createParameterLayout(){
 juce::AudioProcessorValueTreeState::ParameterLayout p;
 const juce::StringArray types{"Bell","Low Cut","High Cut","Low Shelf","High Shelf","Notch","Band Pass","All Pass"};
 const juce::StringArray slopes{"12 dB/oct","24 dB/oct","36 dB/oct","48 dB/oct"};
 juce::StringArray bandChannels{"Follow Global","All Channels","Left","Right"};
 for(int ch=1;ch<=16;++ch) bandChannels.add("Channel "+juce::String(ch));
 p.add(std::make_unique<juce::AudioParameterBool>(juce::ParameterID{"global_bypass",1},"Global Bypass",false));
 p.add(std::make_unique<juce::AudioParameterBool>(juce::ParameterID{"midi_learn",1},"MIDI Learn",false));
 p.add(std::make_unique<juce::AudioParameterInt>(juce::ParameterID{"midi_cc",1},"MIDI CC",-1,127,-1));
 p.add(std::make_unique<juce::AudioParameterInt>(juce::ParameterID{"midi_band",1},"MIDI Band",0,47,0));
 p.add(std::make_unique<juce::AudioParameterChoice>(juce::ParameterID{"channel_mode",1},"Channel Mode",juce::StringArray{"Stereo","Mid","Side","Left","Right"},0));
 p.add(std::make_unique<juce::AudioParameterChoice>(juce::ParameterID{"analyzer_source",1},"Analyzer Source",juce::StringArray{"Pre EQ","Post EQ","External Sidechain"},0));
 p.add(std::make_unique<juce::AudioParameterChoice>(juce::ParameterID{"analyzer_smoothing",1},"Analyzer Averaging",juce::StringArray{"Fast","Medium","Slow"},1));
 p.add(std::make_unique<juce::AudioParameterChoice>(juce::ParameterID{"phase_mode",1},"Phase Mode",juce::StringArray{"Natural Phase","Linear Phase"},0));
 p.add(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"output_gain",1},"Output Gain",juce::NormalisableRange<float>(-24.0f,12.0f,0.01f),0.0f,juce::AudioParameterFloatAttributes().withLabel("dB")));
 for(int i=0;i<bandCount;++i){
  const auto n="Band "+juce::String(i+1)+" ";
  const float f=juce::jlimit(20.0f,20000.0f,20.0f*std::pow(1000.0f,(float)i/(float)(bandCount-1)));
  p.add(std::make_unique<juce::AudioParameterBool>(juce::ParameterID{pid(i,"enabled"),1},n+"Enabled",false));
  p.add(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{pid(i,"frequency"),1},n+"Frequency",juce::NormalisableRange<float>(20,20000,0.01f,0.25f),f,juce::AudioParameterFloatAttributes().withLabel("Hz")));
  p.add(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{pid(i,"gain"),1},n+"Gain",juce::NormalisableRange<float>(-24,24,0.01f),0,juce::AudioParameterFloatAttributes().withLabel("dB")));
  p.add(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{pid(i,"q"),1},n+"Q",juce::NormalisableRange<float>(0.1f,18.0f,0.001f,0.35f),1));
  p.add(std::make_unique<juce::AudioParameterChoice>(juce::ParameterID{pid(i,"type"),1},n+"Type",types,0));
  p.add(std::make_unique<juce::AudioParameterChoice>(juce::ParameterID{pid(i,"channel"),1},n+"Channel",bandChannels,0));
  p.add(std::make_unique<juce::AudioParameterChoice>(juce::ParameterID{pid(i,"slope"),1},n+"Slope",slopes,0));
  p.add(std::make_unique<juce::AudioParameterBool>(juce::ParameterID{pid(i,"dynamic"),1},n+"Dynamic",false));
  p.add(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{pid(i,"threshold"),1},n+"Dynamic Threshold",juce::NormalisableRange<float>(-72.0f,0.0f,0.1f),-24.0f));
  p.add(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{pid(i,"range"),1},n+"Dynamic Range",juce::NormalisableRange<float>(-18.0f,18.0f,0.1f),-6.0f));
  p.add(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{pid(i,"attack"),1},n+"Dynamic Attack",juce::NormalisableRange<float>(0.1f,200.0f,0.1f,0.35f),10.0f));
  p.add(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{pid(i,"release"),1},n+"Dynamic Release",juce::NormalisableRange<float>(5.0f,1000.0f,0.1f,0.35f),120.0f));
 }
 return p;
}
NocturneEQAudioProcessor::~NocturneEQAudioProcessor(){ NocturneMixRegistry::unregisterInstance(mixHandle); }
void NocturneEQAudioProcessor::prepareToPlay(double sr,int){
 currentSampleRate=sr; analysisFifoIndex=0; analysisFifo.fill(0); fftBuffer.fill(0); resonanceSoloIndex.store(-1,std::memory_order_relaxed); for(auto& row:resonancePreviewState)for(auto& state:row)state.reset(); for(auto& state:resonanceSoloState)state.reset();linearPhaseHistory={};linearPhaseWrite.fill(0);linearPhaseDirty.store(true,std::memory_order_relaxed);lastPhaseMode=-1;
 for(auto& b:bands){ for(auto& channel:b.stageState)for(auto& s:channel)s.reset(); b.detectorEnvelope.fill(0.0f); for(auto& s:b.detectorState)s.reset(); b.lastFrequency=-1; b.wasEnabled=false; }
}
void NocturneEQAudioProcessor::releaseResources(){for(auto& b:bands)for(auto& channel:b.stageState)for(auto& s:channel)s.reset();}
bool NocturneEQAudioProcessor::isBusesLayoutSupported(const BusesLayout& l)const{
 const auto& in=l.getMainInputChannelSet(); const auto& side=l.getChannelSet(true,1); const bool sideOk=side.isDisabled()||side==juce::AudioChannelSet::mono()||side==juce::AudioChannelSet::stereo(); return sideOk&&in==l.getMainOutputChannelSet()&&(in==juce::AudioChannelSet::mono()||in==juce::AudioChannelSet::stereo()||in==juce::AudioChannelSet::discreteChannels(maxAudioChannels));
}
NocturneEQAudioProcessor::Coefficients NocturneEQAudioProcessor::makeCoefficients(double sr,float freq,float gain,float q,int type)noexcept{
 const double f=juce::jlimit(10.0,sr*0.45,(double)freq), Q=juce::jlimit(0.1,18.0,(double)q);
 const double A=std::pow(10.0,(double)gain/40.0), w=juce::MathConstants<double>::twoPi*f/sr, cs=std::cos(w), sn=std::sin(w), alpha=sn/(2.0*Q);
 double b0=1,b1=0,b2=0,a0=1,a1=0,a2=0;
 if(type==1||type==2){ const bool lowPass=type==2; b0=lowPass?(1-cs)/2:(1+cs)/2; b1=lowPass?1-cs:-(1+cs); b2=b0; a0=1+alpha; a1=-2*cs; a2=1-alpha; }
 else if(type==5){ b0=1; b1=-2*cs; b2=1; a0=1+alpha; a1=-2*cs; a2=1-alpha; }
 else if(type==6){ b0=alpha; b1=0; b2=-alpha; a0=1+alpha; a1=-2*cs; a2=1-alpha; }
 else if(type==7){ b0=1-alpha; b1=-2*cs; b2=1+alpha; a0=1+alpha; a1=-2*cs; a2=1-alpha; }
 else if(type==3||type==4){
  const double S=1.0, al=sn/2.0*std::sqrt((A+1/A)*(1/S-1)+2), t=2*std::sqrt(A)*al;
  if(type==3){ b0=A*((A+1)-(A-1)*cs+t); b1=2*A*((A-1)-(A+1)*cs); b2=A*((A+1)-(A-1)*cs-t); a0=(A+1)+(A-1)*cs+t; a1=-2*((A-1)+(A+1)*cs); a2=(A+1)+(A-1)*cs-t; }
  else { b0=A*((A+1)+(A-1)*cs+t); b1=-2*A*((A-1)+(A+1)*cs); b2=A*((A+1)+(A-1)*cs-t); a0=(A+1)-(A-1)*cs+t; a1=2*((A-1)-(A+1)*cs); a2=(A+1)-(A-1)*cs-t; }
 } else { b0=1+alpha*A; b1=-2*cs; b2=1-alpha*A; a0=1+alpha/A; a1=-2*cs; a2=1-alpha/A; }
 Coefficients c; c.b0=(float)(b0/a0); c.b1=(float)(b1/a0); c.b2=(float)(b2/a0); c.a1=(float)(a1/a0); c.a2=(float)(a2/a0); return c;
}
void NocturneEQAudioProcessor::updateBand(Band& b)noexcept{
 const bool en=b.enabled->load(std::memory_order_relaxed)>0.5f;
 if(!en){ if(b.wasEnabled)for(auto& channel:b.stageState)for(auto& s:channel)s.reset(); b.wasEnabled=false; b.dynamicActive=false; return; }
 float detector=0.0f;for(float e:b.detectorEnvelope)detector=juce::jmax(detector,e);
 const bool dynamic=b.dynamicEnabled && b.dynamicEnabled->load(std::memory_order_relaxed)>0.5f;
 b.dynamicActive=dynamic;
 if(dynamic){
  const float attackSeconds=juce::jmax(0.1f,b.attack->load(std::memory_order_relaxed))*0.001f;
  const float releaseSeconds=juce::jmax(5.0f,b.release->load(std::memory_order_relaxed))*0.001f;
  b.attackCoefficient=std::exp(-1.0f/(float)(currentSampleRate*attackSeconds));
  b.releaseCoefficient=std::exp(-1.0f/(float)(currentSampleRate*releaseSeconds));
 }
 const float threshold=b.threshold?b.threshold->load(std::memory_order_relaxed):-24.0f;
 const float range=b.range?b.range->load(std::memory_order_relaxed):-6.0f;
 const float level=juce::Decibels::gainToDecibels(detector, -120.0f);
 const float amount=dynamic?juce::jlimit(0.0f,1.0f,(level-threshold)/18.0f):0.0f;
 const float dynamicGain=range*amount;
 const float f=b.frequency->load(std::memory_order_relaxed),g=b.gain->load(std::memory_order_relaxed)+dynamicGain,qv=b.q->load(std::memory_order_relaxed),t=b.type->load(std::memory_order_relaxed),sv=b.slope?b.slope->load(std::memory_order_relaxed):0.0f;
 const int stages=((int)t==1||(int)t==2)?juce::jlimit(1,4,(int)sv+1):1;
 if(!b.wasEnabled||f!=b.lastFrequency||g!=b.lastGain||qv!=b.lastQ||t!=b.lastType||sv!=b.lastSlope||dynamicGain!=b.lastDynamicGain){
  static constexpr float butterworthQ[4][4]={{0.70710678f,0.70710678f,0.70710678f,0.70710678f},{0.5411961f,1.306563f,0.70710678f,0.70710678f},{0.5176381f,0.70710678f,1.931852f,0.70710678f},{0.5097956f,0.6013449f,0.8999762f,2.562915f}};
  b.activeStages=stages;
  for(int stage=0;stage<4;++stage){
   const float stageQ=stages>1?butterworthQ[stages-1][stage]:qv;
   b.target[(size_t)stage]=makeCoefficients(currentSampleRate,f,g,stageQ,(int)t);
   if(!b.wasEnabled)b.current[(size_t)stage]=b.target[(size_t)stage];
  }
  b.detectorCoefficients=makeCoefficients(currentSampleRate,f,0.0f,qv,6);
  b.lastFrequency=f;b.lastGain=g;b.lastQ=qv;b.lastType=t;b.lastSlope=sv;b.lastDynamicGain=dynamicGain;b.wasEnabled=true;linearPhaseDirty.store(true,std::memory_order_relaxed);
 }
}
void NocturneEQAudioProcessor::pushAnalyserSamples(const float* left,const float* right,int n)noexcept{
 for(int i=0;i<n;++i){
  const float sample=right!=nullptr?0.5f*(left[i]+right[i]):left[i];
  analysisFifo[(size_t)analysisFifoIndex++]=sample;
  if(analysisFifoIndex==4096){
   performAnalysis();
   std::move(analysisFifo.begin()+1024,analysisFifo.end(),analysisFifo.begin());
   analysisFifoIndex=3072;
  }
 }
}
void NocturneEQAudioProcessor::rebuildLinearPhaseKernel() noexcept {
 linearFFTBuffer.fill(0.0f);
 constexpr int fftSize=1024,half=fftSize/2,center=linearPhaseTaps/2;
 for(int k=0;k<=half;++k){
  const float hz=(float)k*(float)currentSampleRate/(float)fftSize;
  const float mag=juce::Decibels::decibelsToGain(getResponseDbAt(juce::jmax(1.0f,hz)));
  if(k==0)linearFFTBuffer[0]=mag;
  else if(k==half)linearFFTBuffer[1]=mag;
  else linearFFTBuffer[(size_t)(2*k)]=mag;
 }
 linearFFT.performRealOnlyInverseTransform(linearFFTBuffer.data());
 double sum=0.0;
 for(int tap=0;tap<linearPhaseTaps;++tap){
  const int index=(tap-center+fftSize)%fftSize;
  const float phase=juce::MathConstants<float>::twoPi*(float)tap/(float)(linearPhaseTaps-1);
  const float window=0.42f-0.5f*std::cos(phase)+0.08f*std::cos(2.0f*phase);
  const float value=linearFFTBuffer[(size_t)index]/(float)fftSize*window;
  linearPhaseKernel[(size_t)tap]=value;sum+=value;
 }
 if(std::abs(sum)>1.0e-9)for(auto& v:linearPhaseKernel)v=(float)(v/sum);
 linearPhaseHistory={};linearPhaseWrite.fill(0);
 linearPhaseDirty.store(false,std::memory_order_relaxed);
}
void NocturneEQAudioProcessor::setResonanceLearning(bool enabled) noexcept {
    if (enabled && !resonanceLearning.exchange(true, std::memory_order_relaxed)) {
        resonanceAutoStopped.store(false, std::memory_order_relaxed);
        resonanceResetRequested.store(true, std::memory_order_relaxed);
    } else if (!enabled) {
        resonanceLearning.store(false, std::memory_order_relaxed);
    }
}
void NocturneEQAudioProcessor::clearResonanceCandidates() noexcept {
    resonancePublishedCount.store(0, std::memory_order_release);
    resonanceResetRequested.store(true, std::memory_order_relaxed);
    resonanceSoloIndex.store(-1, std::memory_order_relaxed);
    for (auto& enabled : resonancePreviewEnabled) enabled.store(false, std::memory_order_relaxed);
}
void NocturneEQAudioProcessor::setResonanceNotchPreview(int index, bool enabled) noexcept {
    if (index >= 0 && index < resonanceCandidateCount)
        resonancePreviewEnabled[(size_t)index].store(enabled, std::memory_order_relaxed);
}
void NocturneEQAudioProcessor::setResonanceSolo(int index) noexcept {
    resonanceSoloIndex.store(index >= 0 && index < resonanceCandidateCount ? index : -1, std::memory_order_relaxed);
}
NocturneEQAudioProcessor::ResonanceCandidate NocturneEQAudioProcessor::getResonanceCandidate(int index) const noexcept {
    ResonanceCandidate result;
    const int i = juce::jlimit(0, resonanceCandidateCount - 1, index);
    result.frequencyHz = resonanceFrequencyPublished[(size_t)i].load(std::memory_order_relaxed);
    result.peakDb = resonancePeakPublished[(size_t)i].load(std::memory_order_relaxed);
    result.prominenceDb = resonanceProminencePublished[(size_t)i].load(std::memory_order_relaxed);
    result.qEstimate = resonanceQPublished[(size_t)i].load(std::memory_order_relaxed);
    result.confidence = resonanceConfidencePublished[(size_t)i].load(std::memory_order_relaxed);
    return result;
}
void NocturneEQAudioProcessor::publishResonanceCandidates() noexcept {
    struct Ranked { int bin = 0; float score = -1.0f; };
    std::array<Ranked, resonanceCandidateCount> best{};
    for (auto& item : best) item.score = -1.0f;
    for (int bin = 3; bin < resonanceFftBins - 3; ++bin) {
        const int hits = resonanceHitCount[(size_t)bin];
        if (hits < 2) continue;
        const float avgProminence = resonanceProminenceSum[(size_t)bin] / (float)hits;
        const float score = avgProminence + 0.35f * juce::jmin(10.0f, (float)hits);
        if (score <= best.back().score) continue;
        Ranked candidate{bin, score};
        int position = resonanceCandidateCount - 1;
        while (position > 0 && score > best[(size_t)position - 1].score) {
            best[(size_t)position] = best[(size_t)position - 1];
            --position;
        }
        best[(size_t)position] = candidate;
    }
    int count = 0;
    for (const auto& item : best) {
        if (item.score < 0.0f) break;
        const int bin = item.bin;
        const int hits = resonanceHitCount[(size_t)bin];
        const float divisor = (float)juce::jmax(1, hits);
        resonanceFrequencyPublished[(size_t)count].store(resonanceFrequencySum[(size_t)bin] / divisor, std::memory_order_relaxed);
        resonancePeakPublished[(size_t)count].store(resonancePeakSum[(size_t)bin] / divisor, std::memory_order_relaxed);
        resonanceProminencePublished[(size_t)count].store(resonanceProminenceSum[(size_t)bin] / divisor, std::memory_order_relaxed);
        resonanceQPublished[(size_t)count].store(resonanceQSum[(size_t)bin] / divisor, std::memory_order_relaxed);
        resonanceConfidencePublished[(size_t)count].store(juce::jlimit(0.0f, 1.0f, (float)hits / 12.0f), std::memory_order_relaxed);
        ++count;
    }
    resonancePublishedCount.store(count, std::memory_order_release);
}
void NocturneEQAudioProcessor::analyseResonances() noexcept {
    if (resonanceResetRequested.exchange(false, std::memory_order_relaxed)) {
        resonanceProminenceSum.fill(0.0f);
        resonancePeakSum.fill(0.0f);
        resonanceFrequencySum.fill(0.0f);
        resonanceQSum.fill(0.0f);
        resonanceHitCount.fill(0);
        resonanceAnalysisFrames = 0;
        resonancePublishedCount.store(0, std::memory_order_relaxed);
    }
    if (!resonanceLearning.load(std::memory_order_relaxed)) return;

    constexpr int fftSize = 4096;
    constexpr int minBin = 5; // Avoid DC and unreliable sub-bass bins.
    constexpr int shoulderNear = 2;
    constexpr int shoulderFar = 9;
    constexpr float minimumPeakDb = -72.0f;
    constexpr float minimumProminenceDb = 4.5f;
    const float binHz = (float)currentSampleRate / (float)fftSize;
    std::array<float, resonanceFftBins> db{};
    for (int bin = 0; bin < resonanceFftBins; ++bin) {
        const float magnitude = fftBuffer[(size_t)bin] * (4.0f / (float)fftSize);
        db[(size_t)bin] = juce::Decibels::gainToDecibels(magnitude, -120.0f);
    }

    for (int bin = minBin; bin < resonanceFftBins - shoulderFar - 1; ++bin) {
        const float peakDb = db[(size_t)bin];
        if (peakDb < minimumPeakDb || peakDb < db[(size_t)bin - 1] || peakDb <= db[(size_t)bin + 1])
            continue;

        float shoulderSum = 0.0f;
        int shoulderCount = 0;
        for (int offset = shoulderNear; offset <= shoulderFar; ++offset) {
            shoulderSum += db[(size_t)(bin - offset)] + db[(size_t)(bin + offset)];
            shoulderCount += 2;
        }
        const float localFloorDb = shoulderSum / (float)shoulderCount;
        const float prominenceDb = peakDb - localFloorDb;
        if (prominenceDb < minimumProminenceDb) continue;

        // Parabolic interpolation in dB refines the FFT-bin estimate without
        // adding another transform or allocating memory on the audio thread.
        const float left = db[(size_t)bin - 1], centre = peakDb, right = db[(size_t)bin + 1];
        const float curvature = left - 2.0f * centre + right;
        const float offset = std::abs(curvature) > 1.0e-5f
            ? juce::jlimit(-0.5f, 0.5f, 0.5f * (left - right) / curvature) : 0.0f;
        const float frequency = ((float)bin + offset) * binHz;

        const float halfProminenceLevel = localFloorDb + prominenceDb * 0.5f;
        int leftBin = bin, rightBin = bin;
        while (leftBin > 1 && db[(size_t)leftBin] > halfProminenceLevel && bin - leftBin < 48) --leftBin;
        while (rightBin < resonanceFftBins - 1 && db[(size_t)rightBin] > halfProminenceLevel && rightBin - bin < 48) ++rightBin;
        const float widthHz = (float)juce::jmax(1, rightBin - leftBin) * binHz;
        const float qEstimate = juce::jlimit(0.5f, 18.0f, frequency / juce::jmax(binHz, widthHz));

        // Merge small frame-to-frame FFT-bin shifts into one candidate.
        int targetBin = bin;
        for (int neighbour = juce::jmax(minBin, bin - 2); neighbour <= juce::jmin(resonanceFftBins - 1, bin + 2); ++neighbour)
            if (resonanceHitCount[(size_t)neighbour] > 0 &&
                resonanceProminenceSum[(size_t)neighbour] / (float)resonanceHitCount[(size_t)neighbour] > prominenceDb * 0.75f) {
                targetBin = neighbour;
                break;
            }

        auto index = (size_t)targetBin;
        resonanceProminenceSum[index] += prominenceDb;
        resonancePeakSum[index] += peakDb;
        resonanceFrequencySum[index] += frequency;
        resonanceQSum[index] += qEstimate;
        resonanceHitCount[index] = juce::jmin(100000, resonanceHitCount[index] + 1);
    }
    publishResonanceCandidates();

    // Keep the scan running for a useful listening window. Do not stop as
    // soon as a few peaks appear: transient notes and harmonics need time to
    // separate from persistent resonances across the playing material.
    ++resonanceAnalysisFrames;
    constexpr double scanDurationSeconds = 10.0;
    const int maximumFrames = juce::jmax(1, (int)std::ceil(currentSampleRate * scanDurationSeconds / 1024.0));
    if (resonanceAnalysisFrames >= maximumFrames) {
        resonanceLearning.store(false, std::memory_order_relaxed);
        resonanceAutoStopped.store(true, std::memory_order_relaxed);
    }
}
void NocturneEQAudioProcessor::performAnalysis()noexcept{
 std::copy(analysisFifo.begin(),analysisFifo.end(),fftBuffer.begin());
 window.multiplyWithWindowingTable(fftBuffer.data(),4096);
 fft.performFrequencyOnlyForwardTransform(fftBuffer.data());
 analyseResonances();
 for(int i=0;i<analyserBins;++i){
  const float magnitude=fftBuffer[(size_t)i]*(4.0f/4096.0f);
  const float db=juce::Decibels::gainToDecibels(magnitude, -120.0f);
  const float target=juce::jlimit(0.0f,1.0f,(db+96.0f)/96.0f);
  const float old=spectrum[(size_t)i].load(std::memory_order_relaxed);
  const int speed=analyzerSmoothing?juce::roundToInt(analyzerSmoothing->load(std::memory_order_relaxed)):1;
  const float smoothing=target>old?(speed==0?0.88f:(speed==1?0.62f:0.28f)):(speed==0?0.58f:(speed==1?0.14f:0.045f));
  spectrum[(size_t)i].store(old+(target-old)*smoothing,std::memory_order_relaxed);
 }
 std::array<float,analyserBins> published{};
 for(int i=0;i<analyserBins;++i) published[(size_t)i]=spectrum[(size_t)i].load(std::memory_order_relaxed);
 NocturneMixRegistry::publish(mixHandle,published);
}
float NocturneEQAudioProcessor::getResponseDbAt(float frequencyHz) const noexcept {
 const double sr=currentSampleRate, w=juce::MathConstants<double>::twoPi*juce::jlimit(1.0,(double)frequencyHz,sr*0.49)/sr;
 const std::complex<double> z1(std::cos(w),-std::sin(w)), z2=z1*z1;
 std::complex<double> total(1.0,0.0);
 for(int i=0;i<bandCount;++i){
  const auto& p=parameters;
  if(p.getRawParameterValue("band"+juce::String(i+1)+"_enabled")->load(std::memory_order_relaxed)<0.5f) continue;
  const int type=(int)p.getRawParameterValue("band"+juce::String(i+1)+"_type")->load();
  const int stages=(type==1||type==2)?juce::jlimit(1,4,(int)p.getRawParameterValue("band"+juce::String(i+1)+"_slope")->load()+1):1;
  static constexpr float butterworthQ[4][4]={{0.70710678f,0.70710678f,0.70710678f,0.70710678f},{0.5411961f,1.306563f,0.70710678f,0.70710678f},{0.5176381f,0.70710678f,1.931852f,0.70710678f},{0.5097956f,0.6013449f,0.8999762f,2.562915f}};
  for(int stage=0;stage<stages;++stage){
   const float qv=stages>1?butterworthQ[stages-1][stage]:p.getRawParameterValue("band"+juce::String(i+1)+"_q")->load();
   const auto c=makeCoefficients(sr,p.getRawParameterValue("band"+juce::String(i+1)+"_frequency")->load(),p.getRawParameterValue("band"+juce::String(i+1)+"_gain")->load()+bands[(size_t)i].lastDynamicGain,qv,type);
   const std::complex<double> num=(double)c.b0+(double)c.b1*z1+(double)c.b2*z2;
   const std::complex<double> den=1.0+(double)c.a1*z1+(double)c.a2*z2;
   if(std::abs(den)>1.0e-12) total*=num/den;
  }
 }
 return juce::jlimit(-48.0f,48.0f,(float)(20.0*std::log10(juce::jmax(1.0e-8,std::abs(total)))));
}
void NocturneEQAudioProcessor::processBlock(juce::AudioBuffer<float>& buffer,juce::MidiBuffer& midiMessages){
 const bool learning=parameters.getRawParameterValue("midi_learn")->load(std::memory_order_relaxed)>0.5f;
 const int mappedCC=juce::roundToInt(parameters.getRawParameterValue("midi_cc")->load(std::memory_order_relaxed));
 for(const auto metadata:midiMessages){const auto message=metadata.getMessage();if(!message.isController())continue;const int cc=message.getControllerNumber(),value=message.getControllerValue();if(learning){learnedMidiCC.store(cc,std::memory_order_relaxed);midiCCValue.store(value,std::memory_order_relaxed);midiCCCounter.fetch_add(1,std::memory_order_relaxed);break;}if(mappedCC>=0&&cc==mappedCC){midiCCValue.store(value,std::memory_order_relaxed);midiCCCounter.fetch_add(1,std::memory_order_relaxed);}}
 juce::ScopedNoDenormals guard;
 // Always address the main buses through JUCE's bus views. The raw processBlock
 // buffer can also contain sidechain channels, so its channel indices are not a
 // reliable substitute for the main input/output bus layouts.
 auto mainInputBuffer=getBusBuffer(buffer,true,0);
 auto mainOutputBuffer=getBusBuffer(buffer,false,0);
 const int channels=juce::jmin(maxAudioChannels,mainOutputBuffer.getNumChannels());
 auto sidechainBuffer=getBusBuffer(buffer,true,1);const int sidechainChannels=sidechainBuffer.getNumChannels();
 const bool bypassed=globalBypass && globalBypass->load(std::memory_order_relaxed)>0.5f;
 int mode=globalChannelMode?juce::roundToInt(globalChannelMode->load(std::memory_order_relaxed)):0;
 if(channels<2)mode=0;
 for(int c=getTotalNumInputChannels();c<getTotalNumOutputChannels();++c)buffer.clear(c,0,buffer.getNumSamples());
 const int n=buffer.getNumSamples();
 const int analyzerMode=analyzerSource?juce::roundToInt(analyzerSource->load(std::memory_order_relaxed)):0;
 const int currentPhaseMode=phaseMode?juce::roundToInt(phaseMode->load(std::memory_order_relaxed)):0;
 std::array<Band*,bandCount> activeBands{};
 int activeBandCount=0;
 if(!bypassed)for(auto& b:bands){
  updateBand(b);
  if(b.wasEnabled)activeBands[(size_t)activeBandCount++]=&b;
 }
 if(!bypassed&&currentPhaseMode==1){
  for(int ch=0;ch<channels;++ch){
   const auto* mainInput=mainOutputBuffer.getReadPointer(ch);
   const auto* detectorInput=sidechainChannels>0?sidechainBuffer.getReadPointer(juce::jmin(ch,sidechainChannels-1)):mainInput;
   for(int bandIndex=0;bandIndex<activeBandCount;++bandIndex){
    auto& b=*activeBands[(size_t)bandIndex];
    if(!b.dynamicActive)continue;
    float& env=b.detectorEnvelope[(size_t)ch];
    for(int i=0;i<n;++i){
     const float magnitude=std::abs(b.detectorState[(size_t)ch].process(detectorInput[i],b.detectorCoefficients));
     const float coeff=magnitude>env?b.attackCoefficient:b.releaseCoefficient;
     env=coeff*env+(1.0f-coeff)*magnitude;
    }
   }
  }
 }
 float inPeak=0.0f,outPeak=0.0f;
 if(channels>0){
  const auto* left=mainInputBuffer.getReadPointer(0);
  const auto* right=channels>1?mainInputBuffer.getReadPointer(1):nullptr;
  float leftInputPeak=0.0f,rightInputPeak=0.0f;
  for(int i=0;i<n;++i){
   leftInputPeak=juce::jmax(leftInputPeak,std::abs(left[i]));
   if(right!=nullptr)rightInputPeak=juce::jmax(rightInputPeak,std::abs(right[i]));
  }
  inPeak=juce::jmax(leftInputPeak,rightInputPeak);
  inputChannelPeak[0].store(juce::jmax(leftInputPeak,inputChannelPeak[0].load(std::memory_order_relaxed)*0.88f),std::memory_order_relaxed);
  inputChannelPeak[1].store(juce::jmax(rightInputPeak,inputChannelPeak[1].load(std::memory_order_relaxed)*0.88f),std::memory_order_relaxed);
  const bool resonanceLearningNow = resonanceLearning.load(std::memory_order_relaxed);
  if(resonanceLearningNow || (analyzerEnabled.load(std::memory_order_relaxed)&&analyzerMode==0))pushAnalyserSamples(left,right,n);
  else if(analyzerEnabled.load(std::memory_order_relaxed)&&analyzerMode==2&&sidechainChannels>0)pushAnalyserSamples(sidechainBuffer.getReadPointer(0),sidechainChannels>1?sidechainBuffer.getReadPointer(1):nullptr,n);
 }
 // Convert to an orthonormal Mid/Side working pair before filtering.
 if(channels==2&&(mode==1||mode==2)){
  auto* left=mainOutputBuffer.getWritePointer(0);auto* right=mainOutputBuffer.getWritePointer(1);
  constexpr float k=0.70710678118f;
  for(int i=0;i<n;++i){const float l=left[i],r=right[i];left[i]=(l+r)*k;right[i]=(l-r)*k;}
 }
 if(currentPhaseMode!=lastPhaseMode){lastPhaseMode=currentPhaseMode;linearPhaseDirty.store(true,std::memory_order_relaxed);setLatencySamples(currentPhaseMode==1?linearPhaseTaps/2:0);}
 if(!bypassed&&currentPhaseMode==1&&linearPhaseDirty.load(std::memory_order_relaxed))rebuildLinearPhaseKernel();
 const float outGain=bypassed?1.0f:juce::Decibels::decibelsToGain(outputGainDb?outputGainDb->load(std::memory_order_relaxed):0.0f);
 for(int ch=0;ch<channels;++ch){
  const bool processThisChannel=(mode==0)||(mode==1&&ch==0)||(mode==2&&ch==1)||(mode==3&&ch==0)||(mode==4&&ch==1);
  auto* d=mainOutputBuffer.getWritePointer(ch);
  for(int i=0;i<n;++i){
   float x=d[i];
   if(!bypassed&&currentPhaseMode==0)for(int bandIndex=0;bandIndex<activeBandCount;++bandIndex){
    auto& b=*activeBands[(size_t)bandIndex];
    const int bandMode=b.channel?juce::roundToInt(b.channel->load(std::memory_order_relaxed)):0;
    const bool processBand=(bandMode==0?processThisChannel:(bandMode==1?true:(bandMode==2?ch==0:(bandMode==3?ch==1:ch==bandMode-4))));
    if(!processBand)continue;
    if(b.dynamicActive){const float detectorInput=sidechainChannels>0?sidechainBuffer.getReadPointer(juce::jmin(ch,sidechainChannels-1))[i]:x;const float magnitude=std::abs(b.detectorState[(size_t)ch].process(detectorInput,b.detectorCoefficients));float& env=b.detectorEnvelope[(size_t)ch];const float coeff=magnitude>env?b.attackCoefficient:b.releaseCoefficient;env=coeff*env+(1.0f-coeff)*magnitude;}
    constexpr float smooth=0.0025f;
    for(int stage=0;stage<b.activeStages;++stage){ auto& sc=b.current[(size_t)stage];const auto& st=b.target[(size_t)stage];sc.b0+=(st.b0-sc.b0)*smooth;sc.b1+=(st.b1-sc.b1)*smooth;sc.b2+=(st.b2-sc.b2)*smooth;sc.a1+=(st.a1-sc.a1)*smooth;sc.a2+=(st.a2-sc.a2)*smooth;x=b.stageState[(size_t)ch][(size_t)stage].process(x,sc); }
   }
   if(!bypassed&&currentPhaseMode==1){auto& history=linearPhaseHistory[(size_t)ch];int& write=linearPhaseWrite[(size_t)ch];history[(size_t)write]=x;float y=0.0f;for(int tap=0;tap<linearPhaseTaps;++tap){int index=write-tap;if(index<0)index+=linearPhaseTaps;y+=linearPhaseKernel[(size_t)tap]*history[(size_t)index];}x=y;write=(write+1)%linearPhaseTaps;}
   d[i]=x*outGain;
  }
 }
 // Resonance audition is temporary post-EQ monitoring; it never writes saved EQ parameters.
 const int soloCandidate = resonanceSoloIndex.load(std::memory_order_relaxed);
 if (channels > 0 && (soloCandidate >= 0 || !bypassed)) {
  std::array<Coefficients, resonanceCandidateCount> notchCoefficients{};
  std::array<bool, resonanceCandidateCount> notchActive{};
  const int candidateCount = getResonanceCandidateCount();
  for (int candidate = 0; candidate < candidateCount; ++candidate) {
   if (!resonancePreviewEnabled[(size_t)candidate].load(std::memory_order_relaxed)) continue;
   const auto found = getResonanceCandidate(candidate);
   notchActive[(size_t)candidate] = true;
   notchCoefficients[(size_t)candidate] = makeCoefficients(currentSampleRate, found.frequencyHz, 0.0f, found.qEstimate, 5);
  }
  Coefficients soloCoefficients{};
  if (soloCandidate >= 0 && soloCandidate < candidateCount) {
   const auto found = getResonanceCandidate(soloCandidate);
   soloCoefficients = makeCoefficients(currentSampleRate, found.frequencyHz, 0.0f, found.qEstimate, 6);
  }
  for (int ch = 0; ch < channels; ++ch) {
   auto* samples = mainOutputBuffer.getWritePointer(ch);
   for (int sample = 0; sample < n; ++sample) {
    float value = samples[sample];
    if (soloCandidate >= 0 && soloCandidate < candidateCount)
     value = resonanceSoloState[(size_t)ch].process(value, soloCoefficients);
    else
     for (int candidate = 0; candidate < candidateCount; ++candidate)
      if (notchActive[(size_t)candidate])
       value = resonancePreviewState[(size_t)ch][(size_t)candidate].process(value, notchCoefficients[(size_t)candidate]);
    samples[sample] = value;
   }
  }
 }
 // Return Mid/Side processing to stereo Left/Right.
 if(channels==2&&(mode==1||mode==2)){
  auto* left=mainOutputBuffer.getWritePointer(0);auto* right=mainOutputBuffer.getWritePointer(1);
  constexpr float k=0.70710678118f;
  for(int i=0;i<n;++i){const float mid=left[i],side=right[i];left[i]=(mid+side)*k;right[i]=(mid-side)*k;}
 }
 std::array<float,2> blockOutputPeaks{{0.0f,0.0f}};
 for(int ch=0;ch<channels;++ch){
  const auto* d=mainOutputBuffer.getReadPointer(ch);
  for(int i=0;i<n;++i){
   const float samplePeak=std::abs(d[i]);
   outPeak=juce::jmax(outPeak,samplePeak);
   if(ch<2)blockOutputPeaks[(size_t)ch]=juce::jmax(blockOutputPeaks[(size_t)ch],samplePeak);
  }
 }
 for(int ch=0;ch<2;++ch)
  outputChannelPeak[(size_t)ch].store(juce::jmax(blockOutputPeaks[(size_t)ch],outputChannelPeak[(size_t)ch].load(std::memory_order_relaxed)*0.88f),std::memory_order_relaxed);
 if(analyzerEnabled.load(std::memory_order_relaxed)&&analyzerMode==1&&channels>0){
  const auto* postLeft=mainOutputBuffer.getReadPointer(0);
  const auto* postRight=channels>1?mainOutputBuffer.getReadPointer(1):nullptr;
  pushAnalyserSamples(postLeft,postRight,n);
 }
 const float oldIn=inputPeak.load(std::memory_order_relaxed),oldOut=outputPeak.load(std::memory_order_relaxed);
 inputPeak.store(juce::jmax(inPeak,oldIn*0.88f),std::memory_order_relaxed);
 outputPeak.store(juce::jmax(outPeak,oldOut*0.88f),std::memory_order_relaxed);
}
juce::AudioProcessorEditor* NocturneEQAudioProcessor::createEditor(){return new NocturneEQAudioProcessorEditor(*this);}
void NocturneEQAudioProcessor::getStateInformation(juce::MemoryBlock& d){auto s=parameters.copyState();std::unique_ptr<juce::XmlElement>x(s.createXml());copyXmlToBinary(*x,d);}
void NocturneEQAudioProcessor::setStateInformation(const void* d,int n){std::unique_ptr<juce::XmlElement>x(getXmlFromBinary(d,n));if(x&&x->hasTagName(parameters.state.getType()))parameters.replaceState(juce::ValueTree::fromXml(*x));}
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter(){return new NocturneEQAudioProcessor();}