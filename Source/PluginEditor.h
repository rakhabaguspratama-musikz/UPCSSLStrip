#pragma once

#include <JuceHeader.h>
#include "PluginProcessor.h"
#include <array>

// ============================================================================
// Glossy Y2K Gel-Capped SSL 4000E/G Rotary Knob
// ============================================================================
class SSLY2KKnob : public juce::Slider
{
public:
    SSLY2KKnob (const juce::String& labelText, juce::Colour gelCol, const juce::String& unitSuffix = "")
        : label (labelText), gelColour (gelCol), suffix (unitSuffix)
    {
        setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
        setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
        setRotaryParameters (-2.356194f, 2.356194f, true);
        setMouseDragSensitivity (155);
    }

    void paint (juce::Graphics& g) override;
    void mouseEnter (const juce::MouseEvent& e) override { isHovered = true; repaint(); juce::Slider::mouseEnter (e); }
    void mouseExit  (const juce::MouseEvent& e) override { isHovered = false; repaint(); juce::Slider::mouseExit (e); }

private:
    juce::String formatDisplayValue() const;

    juce::String label;
    juce::Colour gelColour;
    juce::String suffix;
    bool isHovered = false;
};

// ============================================================================
// Translucent Y2K Polycarbonate Console Pushbutton with Glowing Jewel LED
// ============================================================================
class SSLY2KButton : public juce::ToggleButton
{
public:
    SSLY2KButton (const juce::String& text, juce::Colour ledCol)
        : btnText (text), ledColour (ledCol)
    {
        setClickingTogglesState (true);
    }

    void paintButton (juce::Graphics& g, bool shouldDrawButtonAsHighlighted, bool shouldDrawButtonAsDown) override;

private:
    juce::String btnText;
    juce::Colour ledColour;
};

// ============================================================================
// Main Animated Y2K × SSL Channel Strip Editor
// ============================================================================
class UPCSSLStripAudioProcessorEditor : public juce::AudioProcessorEditor,
                                        private juce::Timer
{
public:
    explicit UPCSSLStripAudioProcessorEditor (UPCSSLStripAudioProcessor&);
    ~UPCSSLStripAudioProcessorEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    struct BokehMote
    {
        float x, y, r, speed, phase;
        bool isCyan;
    };

    void timerCallback() override;
    void drawY2KVisorFrame (juce::Graphics& g, juce::Rectangle<float> bounds, juce::Colour borderCol, bool drawGrid = true);
    void drawModuleBay (juce::Graphics& g, juce::Rectangle<int> bounds, const juce::String& numTag,
                        const juce::String& title, juce::Colour accent);
    void drawHexScrew (juce::Graphics& g, float cx, float cy, float r);

    // Exact Telemetry Visualizers
    void drawStereoDbfsMeter (juce::Graphics& g, juce::Rectangle<float> bounds,
                              const juce::String& title, float lvlL, float lvlR,
                              float& peakHoldL, float& peakHoldR, juce::Colour barCol);
    void drawSaturationTelemetry (juce::Graphics& g, juce::Rectangle<float> bounds,
                                  float satEnv, float drivePct, int mode);
    void drawEQCurveVisor (juce::Graphics& g, juce::Rectangle<float> bounds);
    void drawGainReductionMeter (juce::Graphics& g, juce::Rectangle<float> bounds,
                                 float grDb, float grPeak, float threshDb, float ratioVal, bool dynActive);
    void drawStochasticTelemetry (juce::Graphics& g, juce::Rectangle<float> bounds,
                                  float dDbL, float dDbR, float usL, float usR, float amountPct);

    UPCSSLStripAudioProcessor& audioProcessor;

    // Y2K × SSL Palette
    const juce::Colour colY2KCyan    { 0xff1be7ff };
    const juce::Colour colY2KAqua    { 0xff16f2b3 };
    const juce::Colour colY2KAmber   { 0xffffae2b };
    const juce::Colour colY2KMagenta { 0xffff3b9a };
    const juce::Colour colSSLBrown   { 0xffb36e42 };
    const juce::Colour colSSLBlue    { 0xff2b8cff };
    const juce::Colour colSSLGreen   { 0xff1ed982 };
    const juce::Colour colSSLRed     { 0xffff4252 };

    // Bay 1: Input & SSL Saturation
    SSLY2KKnob inTrimKnob   { "IN TRIM", colY2KCyan,  " dB" };
    SSLY2KKnob satDriveKnob { "SSL SAT", colY2KAmber, "%" };
    SSLY2KButton satModeBtn { "4000G", colY2KAmber };
    SSLY2KButton phaseBtn   { "PHASE", colSSLRed };

    // Bay 2: Filters
    SSLY2KKnob hpfKnob { "HPF", colY2KCyan, " Hz" };
    SSLY2KKnob lpfKnob { "LPF", colY2KCyan, " Hz" };

    // Bay 3: 4-Band SSL EQ
    SSLY2KKnob lfGainKnob  { "LF GAIN", colSSLBrown, " dB" };
    SSLY2KKnob lfFreqKnob  { "LF FREQ", colSSLBrown, " Hz" };
    SSLY2KButton lfBellBtn { "BELL", colSSLBrown };

    SSLY2KKnob lmfGainKnob { "LMF GAIN", colSSLBlue, " dB" };
    SSLY2KKnob lmfFreqKnob { "LMF FREQ", colSSLBlue, " Hz" };
    SSLY2KKnob lmfQKnob    { "LMF Q",    colSSLBlue, "" };

    SSLY2KKnob hmfGainKnob { "HMF GAIN", colSSLGreen, " dB" };
    SSLY2KKnob hmfFreqKnob { "HMF FREQ", colSSLGreen, " Hz" };
    SSLY2KKnob hmfQKnob    { "HMF Q",    colSSLGreen, "" };

    SSLY2KKnob hfGainKnob  { "HF GAIN", colSSLRed, " dB" };
    SSLY2KKnob hfFreqKnob  { "HF FREQ", colSSLRed, " Hz" };
    SSLY2KButton hfBellBtn { "BELL", colSSLRed };

    SSLY2KButton eqInBtn { "EQ IN", colSSLGreen };

    // Bay 4: VCA Dynamics
    SSLY2KKnob compThreshKnob { "THRESH",  colSSLBlue,  " dB" };
    SSLY2KKnob compRatioKnob  { "RATIO",   colY2KMagenta, ":1" };
    SSLY2KKnob compRelKnob    { "RELEASE", colY2KCyan,  " ms" };
    SSLY2KButton compFastBtn { "FAST ATK", colY2KAmber };
    SSLY2KButton dynInBtn    { "DYN IN",   colSSLBlue };

    // Bay 5: Stochastic Drift & Master I/O
    SSLY2KKnob stochKnob   { "STOCH",    colY2KAmber, "%" };
    SSLY2KKnob outTrimKnob { "OUT TRIM", colY2KAqua,  " dB" };
    SSLY2KButton bypassBtn { "BYPASS", colSSLRed };

    // Layout Bay Rectangles
    juce::Rectangle<int> bayInput, bayFilters, bayEQ, bayDyn, bayMaster;
    juce::Rectangle<int> visSatRect, visEqCurveRect, visGrRect, visStochRect, visIoRect;

    // APVTS Attachments
    using SliderAtt = juce::AudioProcessorValueTreeState::SliderAttachment;
    using ButtonAtt = juce::AudioProcessorValueTreeState::ButtonAttachment;

    std::unique_ptr<SliderAtt> attInTrim, attSatDrive, attHpf, attLpf;
    std::unique_ptr<SliderAtt> attLfGain, attLfFreq, attLmfGain, attLmfFreq, attLmfQ;
    std::unique_ptr<SliderAtt> attHmfGain, attHmfFreq, attHmfQ, attHfGain, attHfFreq;
    std::unique_ptr<SliderAtt> attCompThresh, attCompRatio, attCompRel;
    std::unique_ptr<SliderAtt> attStoch, attOutTrim;

    std::unique_ptr<ButtonAtt> attSatMode, attPhase, attLfBell, attHfBell, attEqIn, attCompFast, attDynIn, attBypass;

    // Live Animation & Telemetry State
    float animPhase = 0.0f;
    std::array<BokehMote, 16> bokehMotes {};

    float uiInL = 0.0f, uiInR = 0.0f, pkInL = 0.0f, pkInR = 0.0f;
    float uiOutL = 0.0f, uiOutR = 0.0f, pkOutL = 0.0f, pkOutR = 0.0f;
    float uiGrDb = 0.0f, pkGrDb = 0.0f;
    float uiSatEnv = 0.0f;
    float uiStochDbL = 0.0f, uiStochDbR = 0.0f;
    float uiStochUsL = 0.0f, uiStochUsR = 0.0f;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (UPCSSLStripAudioProcessorEditor)
};
