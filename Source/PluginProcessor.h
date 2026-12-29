#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include <juce_dsp/juce_dsp.h>
#include <array>
#include <atomic>
#include <cmath>
#include <memory>
#include <vector>
#include "Models.h"

struct Biquad {                       // RBJ, 64 bits, sin reservar memoria en tiempo real
    double b0=1,b1=0,b2=0,a1=0,a2=0, z1[2]{}, z2[2]{};
    void reset() { z1[0]=z1[1]=z2[0]=z2[1]=0; }
    double process(int c,double x){ double y=b0*x+z1[c]; z1[c]=b1*x-a1*y+z2[c]; z2[c]=b2*x-a2*y; return y; }
    enum Type { HP, LP, Peak, LowShelf, HighShelf };
    void set(Type t,double sr,double f,double q,double db){
        f=juce::jlimit(10.0,sr*0.45,f);
        const double w=juce::MathConstants<double>::twoPi*f/sr, cs=std::cos(w), al=std::sin(w)/(2*q),
                     A=std::pow(10.0,db/40.0), s=2*std::sqrt(A)*al;
        double n0,n1,n2,d0,d1,d2;
        switch(t){
          case HP: n0=(1+cs)/2; n1=-(1+cs); n2=n0; d0=1+al; d1=-2*cs; d2=1-al; break;
          case LP: n0=(1-cs)/2; n1=1-cs; n2=n0; d0=1+al; d1=-2*cs; d2=1-al; break;
          case Peak: n0=1+al*A; n1=-2*cs; n2=1-al*A; d0=1+al/A; d1=-2*cs; d2=1-al/A; break;
          case LowShelf: n0=A*((A+1)-(A-1)*cs+s); n1=2*A*((A-1)-(A+1)*cs); n2=A*((A+1)-(A-1)*cs-s);
                         d0=(A+1)+(A-1)*cs+s; d1=-2*((A-1)+(A+1)*cs); d2=(A+1)+(A-1)*cs-s; break;
          default: n0=A*((A+1)+(A-1)*cs+s); n1=-2*A*((A-1)+(A+1)*cs); n2=A*((A+1)+(A-1)*cs-s);
                   d0=(A+1)-(A-1)*cs+s; d1=2*((A-1)-(A+1)*cs); d2=(A+1)-(A-1)*cs-s; break;
        }
        b0=n0/d0; b1=n1/d0; b2=n2/d0; a1=d1/d0; a2=d2/d0;
    }
};

class VintageMicProcessor : public juce::AudioProcessor {
public:
    VintageMicProcessor();
    void prepareToPlay(double,int) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported(const BusesLayout&) const override;
    bool supportsDoublePrecisionProcessing() const override { return true; }
    void processBlock(juce::AudioBuffer<float>& b,juce::MidiBuffer&) override  { run(b); }
    void processBlock(juce::AudioBuffer<double>& b,juce::MidiBuffer&) override { run(b); }
    juce::AudioProcessorParameter* getBypassParameter() const override { return apvts.getParameter("bypass"); }
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "DJN Vintage & Modern Mic Models"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 0.05; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return {}; }
    void changeProgramName(int,const juce::String&) override {}
    void getStateInformation(juce::MemoryBlock&) override;
    void setStateInformation(const void*,int) override;

    juce::AudioProcessorValueTreeState apvts;
    std::atomic<float> inPeak{0},outPeak{0},inRms{0},outRms{0};
private:
    static constexpr int kChunk=32;
    static juce::AudioProcessorValueTreeState::ParameterLayout layout();
    template<typename T> void run(juce::AudioBuffer<T>&);
    void chunk(double* const*,int,int);
    void update(int);
    float raw(const char* id) const { return apvts.getRawParameterValue(id)->load(); }

    double sr=44100, smooth[10]{}, fade=1, ironZ[2]{}, fast=0, slow=0, rmsIn=0, rmsOut=0;
    int current=-1;
    std::array<Biquad,11> eq;
    std::vector<double> ir[2]; int irPos[2]{}; std::vector<double> taps;
    std::unique_ptr<juce::dsp::Oversampling<double>> os;
    juce::dsp::DelayLine<double,juce::dsp::DelayLineInterpolationTypes::None> dry{512};
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(VintageMicProcessor)
};
