#pragma once
#include "PluginProcessor.h"

class VintageMicEditor : public juce::AudioProcessorEditor {
public:
    explicit VintageMicEditor(VintageMicProcessor&);
    ~VintageMicEditor() override;
    void paint(juce::Graphics&) override;
    void resized() override;
private:
    VintageMicProcessor& proc;
    juce::LookAndFeel_V4 look;
    juce::TextButton preset[kNumModels], bypass{"BYPASS"};
    juce::Slider knobs[4];
    juce::Label labels[4];
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> att[4];
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> bypassAtt;
    std::unique_ptr<juce::ParameterAttachment> modelAtt;
    int selected=0;
};
