#include "PluginEditor.h"

VintageMicEditor::VintageMicEditor(VintageMicProcessor& p):AudioProcessorEditor(p),proc(p){
    const juce::Colour dark(0xff24262b), silver(0xffc8ccd2), blue(0xff1e90ff);
    look.setColour(juce::TextButton::buttonColourId,dark);
    look.setColour(juce::TextButton::buttonOnColourId,blue);
    look.setColour(juce::Slider::rotarySliderFillColourId,silver);
    look.setColour(juce::Slider::rotarySliderOutlineColourId,dark);
    look.setColour(juce::Slider::textBoxOutlineColourId,juce::Colours::transparentBlack);
    setLookAndFeel(&look);

    modelAtt=std::make_unique<juce::ParameterAttachment>(*proc.apvts.getParameter("model"),[this](float v){
        selected=juce::jlimit(0,kNumModels-1,juce::roundToInt(v));
        for(int i=0;i<kNumModels;++i) preset[i].setToggleState(i==selected,juce::dontSendNotification);
        repaint();
    });
    for(int i=0;i<kNumModels;++i){
        preset[i].setButtonText(kModels[i].name);
        preset[i].onClick=[this,i]{ modelAtt->setValueAsCompleteGesture((float)i); };
        addAndMakeVisible(preset[i]);
    }
    bypass.setClickingTogglesState(true);
    addAndMakeVisible(bypass);
    bypassAtt=std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(proc.apvts,"bypass",bypass);

    const char* ids[4]={"input","character","mix","output"};
    const char* txt[4]={"INPUT","CHARACTER","MIX","OUTPUT"};
    for(int i=0;i<4;++i){
        knobs[i].setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
        knobs[i].setTextBoxStyle(juce::Slider::TextBoxBelow,false,64,16);
        labels[i].setText(txt[i],juce::dontSendNotification);
        labels[i].setJustificationType(juce::Justification::centred);
        addAndMakeVisible(knobs[i]); addAndMakeVisible(labels[i]);
        att[i]=std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(proc.apvts,ids[i],knobs[i]);
    }
    modelAtt->sendInitialUpdate();
    setResizable(true,true);
    setResizeLimits(720,420,1440,840);
    getConstrainer()->setFixedAspectRatio(12.0/7.0);
    setSize(960,560);
}
VintageMicEditor::~VintageMicEditor(){ setLookAndFeel(nullptr); }

void VintageMicEditor::paint(juce::Graphics& g){
    const float w=(float)getWidth(), h=(float)getHeight();
    g.fillAll(juce::Colour(0xff111215));
    g.setGradientFill(juce::ColourGradient(juce::Colour(0xfff4f6f8),0,0,juce::Colour(0xff6d727a),w,h,false));
    g.drawRoundedRectangle(getLocalBounds().toFloat().reduced(5),18,6);
    g.setColour(juce::Colours::white); g.setFont(juce::FontOptions(h*0.045f,juce::Font::bold));
    g.drawText("DJN Vintage & Modern Mic Models",(int)(w*0.04f),(int)(h*0.04f),(int)(w*0.7f),(int)(h*0.07f),juce::Justification::centredLeft);

    const auto& m=kModels[selected];
    const juce::Colour col(m.colour);
    const float cx=w*0.5f, u=h*0.01f;      // ilustraciones propias, sin logotipos
    auto metal=[&](juce::Rectangle<float> r,float radius){
        g.setGradientFill(juce::ColourGradient(col.brighter(0.5f),r.getX(),r.getY(),col.darker(0.9f),r.getRight(),r.getY(),false));
        g.fillRoundedRectangle(r,radius);
    };
    auto grille=[&](juce::Rectangle<float> r,float radius){
        metal(r,radius);
        juce::Graphics::ScopedSaveState save(g);
        juce::Path clip; clip.addRoundedRectangle(r,radius); g.reduceClipRegion(clip);
        g.setColour(juce::Colours::black.withAlpha(0.45f));
        for(float x=r.getX()-r.getHeight();x<r.getRight();x+=u*1.6f){
            g.drawLine(x,r.getY(),x+r.getHeight(),r.getBottom(),1.0f);
            g.drawLine(x+r.getHeight(),r.getY(),x,r.getBottom(),1.0f);
        }
    };
    if(m.shape==0){ grille({cx-u*8,u*15,u*16,u*19},u*6); metal({cx-u*7,u*34,u*14,u*14},u*3); }
    else if(m.shape==1){ grille({cx-u*16,u*22,u*17,u*17},u*7); metal({cx,u*23,u*17,u*15},u*3); metal({cx+u*5,u*38,u*3,u*10},u); }
    else if(m.shape==2){ grille({cx-u*7,u*14,u*14,u*14},u*7); metal({cx-u*4.5f,u*27,u*9,u*21},u*2); }
    else { grille({cx-u*5,u*14,u*10,u*12},u*5); metal({cx-u*3.5f,u*26,u*7,u*6},u); metal({cx-u*8,u*31,u*16,u*17},u*4); }

    g.setColour(col); g.setFont(juce::FontOptions(h*0.055f,juce::Font::bold));
    g.drawText(m.name,0,(int)(h*0.49f),(int)w,(int)(h*0.07f),juce::Justification::centred);
    g.setColour(juce::Colours::lightgrey); g.setFont(juce::FontOptions(h*0.028f));
    g.drawText(m.info,0,(int)(h*0.555f),(int)w,(int)(h*0.04f),juce::Justification::centred);
    g.setColour(juce::Colour(0xffc8ccd2)); g.setFont(juce::FontOptions(h*0.05f,juce::Font::bold));
    g.drawText("DJN",(int)(w*0.03f),(int)(h*0.89f),(int)(w*0.1f),(int)(h*0.07f),juce::Justification::centredLeft);
}

void VintageMicEditor::resized(){
    const int w=getWidth(), h=getHeight();
    bypass.setBounds(w*83/100,h*5/100,w*13/100,h*6/100);
    for(int i=0;i<4;++i){
        const int x=(i<2?w*5/100+i*w*13/100:w*69/100+(i-2)*w*13/100);
        labels[i].setBounds(x,h*27/100,w*13/100,h*5/100);
        knobs[i].setBounds(x,h*32/100,w*13/100,h*20/100);
    }
    for(int i=0;i<kNumModels;++i)
        preset[i].setBounds(w*4/100+i*w*115/1000,h*70/100,w*105/1000,h*11/100);
}
