#pragma once

#include <JuceHeader.h>
#include "PluginProcessor.h"

// ============================================================================
// Custom Machined SSL 4000E/G Fluted Rotary Knob
// ============================================================================
class SSLKnob : public juce::Slider
{
public:
    SSLKnob (const juce::String& labelText, juce::Colour capCol, const juce::String& unitSuffix = "")
        : label (labelText), capColour (capCol), suffix (unitSuffix)
    {
        setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
        setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
        setRotaryParameters (-2.356194f, 2.356194f, true);
        setMouseDragSensitivity (160);
    }

    void paint (juce::Graphics& g) override;
    void mouseEnter (const juce::MouseEvent& e) override { isHovered = true; repaint(); juce::Slider::mouseEnter (e); }
    void mouseExit  (const juce::MouseEvent& e) override { isHovered = false; repaint(); juce::Slider::mouseExit (e); }

private:
    juce::String formatDisplayValue() const;

    juce::String label;
    juce::Colour capColour;
    juce::String suffix;
    bool isHovered = false;
};

// ============================================================================
// Custom Illuminated SSL Console Pushbutton with Jewel LED
// ============================================================================
class SSLConsoleButton : public juce::ToggleButton
{
public:
    SSLConsoleButton (const juce::String& text, juce::Colour ledCol)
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
// Main SSL Console Channel Strip Editor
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
    void timerCallback() override;
    void drawModuleBay (juce::Graphics& g, juce::Rectangle<int> bounds, const juce::String& title, juce::Colour accent);
    void drawScrew (juce::Graphics& g, float cx, float cy, float r);
    void drawVUMeter (juce::Graphics& g, juce::Rectangle<float> bounds, float levelLinear, const juce::String& chLabel);
    void drawGRMeter (juce::Graphics& g, juce::Rectangle<float> bounds, float grDb);
    void drawStochScope (juce::Graphics& g, juce::Rectangle<float> bounds, float deltaL, float deltaR, float amountPct);

    UPCSSLStripAudioProcessor& audioProcessor;

    // SSL Colour Palette
    const juce::Colour colSSLBrown  { 0xff8c583a };
    const juce::Colour colSSLBlue   { 0xff2b6ca3 };
    const juce::Colour colSSLGreen  { 0xff2d8259 };
    const juce::Colour colSSLRed    { 0xffb8322a };
    const juce::Colour colSSLSlate  { 0xff5a6675 };
    const juce::Colour colSSLAmber  { 0xffd98a2b };

    // Bay 1: Input & SSL Preamp
    SSLKnob inTrimKnob   { "IN TRIM", colSSLSlate, " dB" };
    SSLKnob satDriveKnob { "SSL SAT", colSSLAmber, "%" };
    SSLConsoleButton satModeBtn { "4000G", colSSLAmber };
    SSLConsoleButton phaseBtn   { "PHASE", colSSLRed };

    // Bay 2: Filters
    SSLKnob hpfKnob { "HPF", colSSLSlate, " Hz" };
    SSLKnob lpfKnob { "LPF", colSSLSlate, " Hz" };

    // Bay 3: 4-Band SSL EQ
    SSLKnob lfGainKnob  { "LF GAIN", colSSLBrown, " dB" };
    SSLKnob lfFreqKnob  { "LF FREQ", colSSLBrown, " Hz" };
    SSLConsoleButton lfBellBtn { "BELL", colSSLBrown };

    SSLKnob lmfGainKnob { "LMF GAIN", colSSLBlue, " dB" };
    SSLKnob lmfFreqKnob { "LMF FREQ", colSSLBlue, " Hz" };
    SSLKnob lmfQKnob    { "LMF Q",    colSSLBlue, "" };

    SSLKnob hmfGainKnob { "HMF GAIN", colSSLGreen, " dB" };
    SSLKnob hmfFreqKnob { "HMF FREQ", colSSLGreen, " Hz" };
    SSLKnob hmfQKnob    { "HMF Q",    colSSLGreen, "" };

    SSLKnob hfGainKnob  { "HF GAIN", colSSLRed, " dB" };
    SSLKnob hfFreqKnob  { "HF FREQ", colSSLRed, " Hz" };
    SSLConsoleButton hfBellBtn { "BELL", colSSLRed };

    SSLConsoleButton eqInBtn { "EQ IN", colSSLGreen };

    // Bay 4: Dynamics (VCA Compressor)
    SSLKnob compThreshKnob { "THRESH",  colSSLBlue,  " dB" };
    SSLKnob compRatioKnob  { "RATIO",   colSSLRed,   ":1" };
    SSLKnob compRelKnob    { "RELEASE", colSSLSlate, " ms" };
    SSLConsoleButton compFastBtn { "FAST ATK", colSSLAmber };
    SSLConsoleButton dynInBtn    { "DYN IN",   colSSLBlue };

    // Bay 5: Stochastic Drift & Master
    SSLKnob stochKnob   { "STOCH",    colSSLAmber, "%" };
    SSLKnob outTrimKnob { "OUT TRIM", colSSLRed,   " dB" };
    SSLConsoleButton bypassBtn { "BYPASS", colSSLRed };

    // Module bay rectangles computed in resized()
    juce::Rectangle<int> bayInput, bayFilters, bayEQ, bayDyn, bayMaster, bayMeters;

    // APVTS Attachments
    using SliderAtt = juce::AudioProcessorValueTreeState::SliderAttachment;
    using ButtonAtt = juce::AudioProcessorValueTreeState::ButtonAttachment;

    std::unique_ptr<SliderAtt> attInTrim, attSatDrive, attHpf, attLpf;
    std::unique_ptr<SliderAtt> attLfGain, attLfFreq, attLmfGain, attLmfFreq, attLmfQ;
    std::unique_ptr<SliderAtt> attHmfGain, attHmfFreq, attHmfQ, attHfGain, attHfFreq;
    std::unique_ptr<SliderAtt> attCompThresh, attCompRatio, attCompRel;
    std::unique_ptr<SliderAtt> attStoch, attOutTrim;

    std::unique_ptr<ButtonAtt> attSatMode, attPhase, attLfBell, attHfBell, attEqIn, attCompFast, attDynIn, attBypass;

    float uiVuL = 0.0f, uiVuR = 0.0f, uiGr = 0.0f;
    float uiStochL = 0.0f, uiStochR = 0.0f;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (UPCSSLStripAudioProcessorEditor)
};
