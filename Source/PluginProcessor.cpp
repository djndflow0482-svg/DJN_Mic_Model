#include "PluginProcessor.h"
#include "PluginEditor.h"

// orden de smooth[]: in, out, character, proximity, presence, air, warmth, saturation, mix, bypass
static const char* kIds[10]={"input","output","character","proximity","presence","air","warmth","saturation","mix","bypass"};

juce::AudioProcessorValueTreeState::ParameterLayout VintageMicProcessor::layout(){
    juce::AudioProcessorValueTreeState::ParameterLayout p;
    juce::StringArray names; for(auto& m:kModels) names.add(m.name);
    p.add(std::make_unique<juce::AudioParameterChoice>(juce::ParameterID{"model",1},"Microphone Model",names,0));
    auto add=[&](const char* id,const char* n,float lo,float hi,float def){
        p.add(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{id,1},n,juce::NormalisableRange<float>(lo,hi,0.1f),def)); };
    add("input","Input Gain",-24,24,0); add("output","Output Gain",-24,24,0);
    add("character","Character",0,100,70); add("proximity","Proximity",0,100,0);
    add("presence","Presence",-6,6,0); add("air","Air",-6,8,0); add("warmth","Warmth",0,100,20);
    add("saturation","Saturation",0,100,20); add("mix","Mix",0,100,100);
    p.add(std::make_unique<juce::AudioParameterBool>(juce::ParameterID{"bypass",1},"Bypass",false));
    return p;
}

VintageMicProcessor::VintageMicProcessor()
 : AudioProcessor(BusesProperties().withInput("Input",juce::AudioChannelSet::stereo(),true)
                                   .withOutput("Output",juce::AudioChannelSet::stereo(),true)),
   apvts(*this,nullptr,"STATE",layout()) {}

bool VintageMicProcessor::isBusesLayoutSupported(const BusesLayout& l) const {
    auto o=l.getMainOutputChannelSet();
    return o==l.getMainInputChannelSet() && (o==juce::AudioChannelSet::mono()||o==juce::AudioChannelSet::stereo());
}

void VintageMicProcessor::prepareToPlay(double rate,int){
    sr=rate;
    const auto ch=(size_t)juce::jmax(1,getTotalNumOutputChannels());
    os=std::make_unique<juce::dsp::Oversampling<double>>(ch,1,
        juce::dsp::Oversampling<double>::filterHalfBandPolyphaseIIR,true,true);
    os->initProcessing(kChunk);
    const int lat=juce::roundToInt(os->getLatencyInSamples());
    setLatencySamples(lat);
    dry.prepare({rate,(juce::uint32)kChunk,(juce::uint32)ch}); dry.setDelay((double)lat);
    const auto n=(size_t)(rate*0.002)+1;           // IR de 2 ms
    for(auto& r:ir) r.assign(n,0.0);
    taps.assign(n,0.0); irPos[0]=irPos[1]=0;
    for(auto& f:eq) f.reset();
    for(int i=0;i<10;++i) smooth[i]=raw(kIds[i]);
    ironZ[0]=ironZ[1]=fast=slow=rmsIn=rmsOut=0; fade=1; current=-1;
}

void VintageMicProcessor::update(int n){
    const double k=1.0-std::exp(-n/(0.02*sr));
    for(int i=0;i<10;++i) smooth[i]+=k*(raw(kIds[i])-smooth[i]);

    const int wanted=juce::jlimit(0,kNumModels-1,(int)raw("model"));
    if(current<0) current=wanted;
    // cambio de modelo sin clics: bajar, cambiar, subir
    fade=juce::jlimit(0.0,1.0,fade+(wanted!=current?-1.0:1.0)*n/(0.008*sr));
    const bool changed = wanted!=current && fade<=0.0;
    if(changed){ current=wanted; for(auto& f:eq) f.reset(); }

    const auto& m=kModels[current];
    const double c=smooth[2]*0.01, prox=smooth[3]*0.01, warm=smooth[6]*0.01;
    eq[0].set(Biquad::HP,sr,m.hpf,0.707,0);
    eq[1].set(Biquad::LowShelf,sr,m.lowHz,0.707,m.lowDb*c);
    eq[2].set(Biquad::Peak,sr,m.bodyHz,m.bodyQ,m.bodyDb*c);
    eq[3].set(Biquad::Peak,sr,m.presHz,m.presQ,m.presDb*c);
    eq[4].set(Biquad::Peak,sr,m.resHz,2.0,m.resDb*c);
    eq[5].set(Biquad::HighShelf,sr,m.airHz,0.707,m.airDb*c);
    eq[6].set(Biquad::LP,sr,m.lpf,0.65,0);
    eq[7].set(Biquad::LowShelf,sr,140,0.8,m.proximity*prox);
    eq[8].set(Biquad::Peak,sr,4500,0.8,smooth[4]);
    eq[9].set(Biquad::HighShelf,sr,11000,0.707,smooth[5]);
    eq[10].set(Biquad::LowShelf,sr,320,0.6,4.0*warm);

    // respuesta impulsional sintética: resonancias amortiguadas
    const double twoPi=juce::MathConstants<double>::twoPi;
    for(size_t i=1;i<taps.size();++i){
        const double t=i/sr;
        taps[i]=m.ringAmt*c*(44100.0/sr)*std::exp(-t/0.00035)
               *(std::sin(twoPi*m.ringHz1*t)-0.6*std::sin(twoPi*m.ringHz2*t));
    }
}

void VintageMicProcessor::chunk(double* const* d,int channels,int n){
    update(n);
    const auto& m=kModels[current];
    const double inG=juce::Decibels::decibelsToGain(smooth[0]), outG=juce::Decibels::decibelsToGain(smooth[1]);
    const double c=smooth[2]*0.01, sat=smooth[7]*0.01, byp=juce::jlimit(0.0,1.0,smooth[9]);
    const double mix=smooth[8]*0.01*(1.0-byp);
    double clean[2][kChunk], pIn=inPeak.load(), pOut=outPeak.load();
    const double kRms=1.0-std::exp(-1.0/(0.3*sr)), kFast=1.0-std::exp(-1.0/(0.001*sr)), kSlow=1.0-std::exp(-1.0/(0.03*sr));

    for(int s=0;s<n;++s){
        double level=0;
        for(int ch=0;ch<channels;++ch){
            dry.pushSample(ch,d[ch][s]); clean[ch][s]=dry.popSample(ch);
            d[ch][s]*=inG;
            level=juce::jmax(level,std::abs(d[ch][s]));
        }
        pIn=juce::jmax(pIn,level); rmsIn+=kRms*(level*level-rmsIn);
        fast+=kFast*(level-fast); slow+=kSlow*(level-slow);
        const double tr=1.0+m.transient*c*juce::jlimit(-1.0,1.0,(fast-slow)/(fast+1.0e-6));
        for(int ch=0;ch<channels;++ch){
            double x=d[ch][s]*tr;
            for(auto& f:eq) x=f.process(ch,x);
            auto& buf=ir[ch]; const int len=(int)buf.size();
            buf[(size_t)irPos[ch]]=x;
            double y=x;
            for(int i=1;i<len;++i) y+=taps[(size_t)i]*buf[(size_t)((irPos[ch]-i+len)%len)];
            irPos[ch]=(irPos[ch]+1)%len;
            d[ch][s]=y;
        }
    }

    // saturación asimétrica + "transformador" con 2x oversampling
    juce::dsp::AudioBlock<double> block(d,(size_t)channels,(size_t)n);
    auto up=os->processSamplesUp(block);
    const double drive=0.2+m.drive*sat*2.0, bias=m.bias*sat, t0=std::tanh(drive*bias);
    const double norm=1.0/(drive*(1.0-t0*t0));
    const double kIron=1.0-std::exp(-juce::MathConstants<double>::twoPi*120.0/(sr*2.0));
    const double iron=m.iron*c*sat*2.0;
    for(int ch=0;ch<channels;++ch){
        auto* u=up.getChannelPointer((size_t)ch);
        for(size_t s=0;s<up.getNumSamples();++s){
            double x=u[s];
            ironZ[ch]+=kIron*(x-ironZ[ch]);
            x+=iron*(std::tanh(1.5*ironZ[ch])/1.5-ironZ[ch]);
            u[s]=(std::tanh(drive*(x+bias))-t0)*norm;
        }
    }
    os->processSamplesDown(block);

    for(int s=0;s<n;++s){
        double level=0;
        for(int ch=0;ch<channels;++ch){
            const double wet=d[ch][s]*fade*(outG*(1.0-byp)+byp);
            const double dr=clean[ch][s]*(outG*(1.0-byp)+byp);
            d[ch][s]=dr+mix*(wet-dr);
            level=juce::jmax(level,std::abs(d[ch][s]));
        }
        pOut=juce::jmax(pOut,level); rmsOut+=kRms*(level*level-rmsOut);
    }
    inPeak=(float)pIn; outPeak=(float)pOut;
    inRms=(float)std::sqrt(rmsIn); outRms=(float)std::sqrt(rmsOut);
}

template<typename T> void VintageMicProcessor::run(juce::AudioBuffer<T>& b){
    juce::ScopedNoDenormals noDenormals;
    const int channels=juce::jmin(2,b.getNumChannels());
    if(channels==0||os==nullptr) return;
    double tmp[2][kChunk]; double* ptr[2]={tmp[0],tmp[1]};
    for(int start=0;start<b.getNumSamples();start+=kChunk){
        const int n=juce::jmin(kChunk,b.getNumSamples()-start);
        for(int c=0;c<channels;++c) for(int s=0;s<n;++s) tmp[c][s]=(double)b.getSample(c,start+s);
        chunk(ptr,channels,n);
        for(int c=0;c<channels;++c) for(int s=0;s<n;++s) b.setSample(c,start+s,(T)tmp[c][s]);
    }
}

void VintageMicProcessor::getStateInformation(juce::MemoryBlock& d){
    if(auto x=apvts.copyState().createXml()) copyXmlToBinary(*x,d);
}
void VintageMicProcessor::setStateInformation(const void* data,int size){
    if(auto x=getXmlFromBinary(data,size)) apvts.replaceState(juce::ValueTree::fromXml(*x));
}
juce::AudioProcessorEditor* VintageMicProcessor::createEditor(){ return new VintageMicEditor(*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter(){ return new VintageMicProcessor(); }
