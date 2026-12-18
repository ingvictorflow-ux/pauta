#pragma once
#include "PluginProcessor.h"
#include "DragonLookAndFeel.h"

//==============================================================================
class ArtView : public juce::Component
{
public:
    void setInfo (const juce::String& s) { if (s != info) { info = s; repaint(); } }
    void paint (juce::Graphics&) override;
private:
    juce::String info;
};

//==============================================================================
class EnvelopeView : public juce::Component
{
public:
    explicit EnvelopeView (juce::AudioProcessorValueTreeState& s) : apvts (s) {}
    void paint (juce::Graphics&) override;
private:
    juce::AudioProcessorValueTreeState& apvts;
};

//==============================================================================
class MeterView : public juce::Component
{
public:
    explicit MeterView (DragonProcessor& p) : proc (p) {}
    void tick();
    void paint (juce::Graphics&) override;
private:
    DragonProcessor& proc;
    float l = 0.f, r = 0.f;
};

//==============================================================================
class DragonEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit DragonEditor (DragonProcessor&);
    ~DragonEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    using SliderAtt = juce::AudioProcessorValueTreeState::SliderAttachment;
    using ButtonAtt = juce::AudioProcessorValueTreeState::ButtonAttachment;
    using ComboAtt  = juce::AudioProcessorValueTreeState::ComboBoxAttachment;

    struct KnobBox
    {
        juce::Slider slider { juce::Slider::RotaryHorizontalVerticalDrag, juce::Slider::NoTextBox };
        juce::Label label;
        std::unique_ptr<SliderAtt> att;
    };
    struct FaderBox
    {
        juce::Slider slider { juce::Slider::LinearVertical, juce::Slider::NoTextBox };
        juce::Label label;
        std::unique_ptr<SliderAtt> att;
    };
    struct ToggleBox
    {
        juce::TextButton btn;
        std::unique_ptr<ButtonAtt> att;
    };

    void timerCallback() override;
    void initKnob (KnobBox&, const char* id, const juce::String& text);
    void initFader (FaderBox&, const char* id, const juce::String& text);
    void initToggle (ToggleBox&, const char* id, const juce::String& text);
    static void place (KnobBox&, juce::Rectangle<int>);
    static void drawSection (juce::Graphics&, const juce::String& text, int x, int y, int w);

    DragonProcessor& proc;
    DragonLookAndFeel laf;

    // cabecera
    juce::TextButton prevBtn { "<" }, nextBtn { ">" }, saveBtn { "Save" }, loadBtn { "Load" }, samplesBtn { "Samples" };
    juce::ComboBox presetBox;

    // mood
    juce::TextButton moodBtn[3];
    std::unique_ptr<juce::ParameterAttachment> moodAtt;

    // performance
    ToggleBox portaT, legatoT, monoT, sordinoT, trailsT;
    KnobBox timeK, sensK;

    // envelope
    EnvelopeView envView;
    KnobBox curveK, attackK, holdK, decayK, sustainK, releaseK;

    // stereo double
    ToggleBox dblLT, dblOnT, dblRT;
    KnobBox dblAmtK;

    // reverb
    ToggleBox revOnT;
    KnobBox revPreK, revWidthK, revSizeK, revLcK, revHcK, revVolK;

    // microfonos
    FaderBox mics[6];

    // tune / master
    KnobBox transposeK, fineK, panK;
    FaderBox gainF;
    MeterView meter;

    // centro
    ArtView art;
    juce::ComboBox sectionBox;
    std::unique_ptr<ComboAtt> sectionAtt;
    juce::ComboBox articBox;
    std::unique_ptr<ComboAtt> articAtt;

    juce::MidiKeyboardComponent keyboard;
    std::unique_ptr<juce::FileChooser> chooser;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (DragonEditor)
};
