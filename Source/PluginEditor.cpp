#include "PluginEditor.h"

namespace
{
    constexpr float kTwoPi = 6.28318530718f;
}

// ============================================================================
// SSLKnob Implementation
// ============================================================================
juce::String SSLKnob::formatDisplayValue() const
{
    const double v = getValue();
    if (suffix == " Hz")
    {
        if (label == "HPF" && v <= 20.5)   return "OFF";
        if (label == "LPF" && v >= 21800.) return "OFF";
        if (v >= 1000.0) return juce::String (v / 1000.0, 2) + " kHz";
        return juce::String (static_cast<int> (std::round (v))) + " Hz";
    }
    if (suffix == " dB")
        return (v >= 0.0 ? "+" : "") + juce::String (v, 1) + " dB";
    if (suffix == "%")
        return juce::String (static_cast<int> (std::round (v))) + "%";
    if (suffix == " ms")
        return (v >= 1000.0) ? (juce::String (v / 1000.0, 2) + " s")
                             : (juce::String (static_cast<int> (std::round (v))) + " ms");
    return juce::String (v, 2) + suffix;
}

void SSLKnob::paint (juce::Graphics& g)
{
    auto bounds = getLocalBounds().toFloat();
    const float topLabelH = 15.0f;
    const float botPillH  = 15.0f;

    // Silkscreen Top Label
    g.setFont (juce::FontOptions (10.5f, juce::Font::bold));
    g.setColour (juce::Colour (0xffd8e0e8));
    g.drawText (label, bounds.removeFromTop (topLabelH), juce::Justification::centred, false);

    auto pillArea = bounds.removeFromBottom (botPillH);

    // Knob circle geometry
    const float diam = std::min (bounds.getWidth(), bounds.getHeight()) - 12.0f;
    const float r = std::max (12.0f, diam * 0.5f);
    const float cx = bounds.getCentreX();
    const float cy = bounds.getCentreY();

    const float norm = static_cast<float> ((getValue() - getMinimum()) / std::max (1e-6, getMaximum() - getMinimum()));
    const float angStart = -2.356194f;
    const float angEnd   =  2.356194f;
    const float angCur   = angStart + norm * (angEnd - angStart);

    // 1. Radial SSL Console Scale Ticks (11 ticks)
    for (int i = 0; i <= 10; ++i)
    {
        const float t = static_cast<float> (i) / 10.0f;
        const float a = angStart + t * (angEnd - angStart);
        const float rIn  = r + 3.0f;
        const float rOut = r + ((i % 5 == 0) ? 7.5f : 5.5f);
        g.setColour ((t <= norm + 0.01f) ? capColour.brighter (0.35f) : juce::Colour (0x668a96a6));
        g.drawLine (cx + std::sin (a) * rIn,  cy - std::cos (a) * rIn,
                    cx + std::sin (a) * rOut, cy - std::cos (a) * rOut, 1.2f);
    }

    // 2. Glowing Active Value Arc
    juce::Path arcBg, arcVal;
    arcBg.addCentredArc (cx, cy, r + 2.0f, r + 2.0f, 0.0f, angStart, angEnd, true);
    g.setColour (juce::Colour (0xaa0b0e13));
    g.strokePath (arcBg, juce::PathStrokeType (2.0f));

    if (norm > 0.005f)
    {
        arcVal.addCentredArc (cx, cy, r + 2.0f, r + 2.0f, 0.0f, angStart, angCur, true);
        g.setColour (capColour.brighter (0.4f));
        g.strokePath (arcVal, juce::PathStrokeType (2.2f));
    }

    // 3. Drop Shadow & Fluted Skirt (24 flutes)
    g.setColour (juce::Colour (0x9905070a));
    g.fillEllipse (cx - r + 1.5f, cy - r + 2.5f, r * 2.0f, r * 2.0f);

    g.setColour (juce::Colour (0xff1c2026));
    g.fillEllipse (cx - r, cy - r, r * 2.0f, r * 2.0f);

    constexpr int numFlutes = 24;
    for (int i = 0; i < numFlutes; ++i)
    {
        const float a = angCur + (static_cast<float> (i) / numFlutes) * kTwoPi;
        const float fx = cx + std::sin (a) * (r * 0.90f);
        const float fy = cy - std::cos (a) * (r * 0.90f);
        g.setColour (juce::Colour (0xff0e1115));
        g.fillEllipse (fx - 1.3f, fy - 1.3f, 2.6f, 2.6f);
    }

    // 4. Color-Coded Machined SSL Top Cap
    const float rCap = r * 0.72f;
    juce::ColourGradient capGrad (capColour.brighter (isHovered ? 0.32f : 0.18f), cx - rCap * 0.35f, cy - rCap * 0.35f,
                                  capColour.darker (0.45f), cx + rCap * 0.65f, cy + rCap * 0.65f, true);
    g.setGradientFill (capGrad);
    g.fillEllipse (cx - rCap, cy - rCap, rCap * 2.0f, rCap * 2.0f);

    g.setColour (capColour.brighter (0.45f).withAlpha (0.55f));
    g.drawEllipse (cx - rCap, cy - rCap, rCap * 2.0f, rCap * 2.0f, 1.0f);

    // 5. Crisp Ivory Pointer Line
    const float px1 = cx + std::sin (angCur) * (r * 0.18f);
    const float py1 = cy - std::cos (angCur) * (r * 0.18f);
    const float px2 = cx + std::sin (angCur) * (r * 0.92f);
    const float py2 = cy - std::cos (angCur) * (r * 0.92f);
    g.setColour (juce::Colour (0xfff6f8fa));
    g.drawLine (px1, py1, px2, py2, 2.0f);

    // 6. Value Readout Pill
    const auto valStr = formatDisplayValue();
    const float pillW = std::min (pillArea.getWidth() - 4.0f, 54.0f);
    auto pillRect = pillArea.withSizeKeepingCentre (pillW, 13.0f);
    g.setColour (isHovered || isMouseButtonDown() ? juce::Colour (0xee10161e) : juce::Colour (0xbb0c1016));
    g.fillRoundedRectangle (pillRect, 3.0f);
    g.setColour (capColour.withAlpha (isHovered ? 0.85f : 0.40f));
    g.drawRoundedRectangle (pillRect, 3.0f, 1.0f);

    g.setFont (juce::FontOptions (9.5f, juce::Font::bold));
    g.setColour (juce::Colour (0xffe8eff7));
    g.drawText (valStr, pillRect, juce::Justification::centred, false);
}

// ============================================================================
// SSLConsoleButton Implementation
// ============================================================================
void SSLConsoleButton::paintButton (juce::Graphics& g, bool shouldDrawButtonAsHighlighted, bool)
{
    auto b = getLocalBounds().toFloat().reduced (1.0f);
    const bool on = getToggleState();

    // Shadow
    g.setColour (juce::Colour (0x9906080b));
    g.fillRoundedRectangle (b.translated (0.0f, 1.5f), 4.0f);

    // Cap gradient
    juce::Colour topCol = on ? juce::Colour (0xff36404d) : (shouldDrawButtonAsHighlighted ? juce::Colour (0xff2c343f) : juce::Colour (0xff232932));
    juce::Colour botCol = on ? juce::Colour (0xff212730) : juce::Colour (0xff171b22);
    g.setGradientFill (juce::ColourGradient (topCol, b.getX(), b.getY(), botCol, b.getX(), b.getBottom(), false));
    g.fillRoundedRectangle (b, 4.0f);

    g.setColour (on ? ledColour.withAlpha (0.85f) : juce::Colour (0x557c8a9c));
    g.drawRoundedRectangle (b, 4.0f, 1.0f);

    // Jewel LED on left
    const float ledR = 3.2f;
    const float lx = b.getX() + 8.0f;
    const float ly = b.getCentreY();
    if (on)
    {
        g.setColour (ledColour.withAlpha (0.32f));
        g.fillEllipse (lx - 6.0f, ly - 6.0f, 12.0f, 12.0f);
        g.setColour (ledColour.brighter (0.25f));
        g.fillEllipse (lx - ledR, ly - ledR, ledR * 2.0f, ledR * 2.0f);
        g.setColour (juce::Colours::white.withAlpha (0.75f));
        g.fillEllipse (lx - 1.4f, ly - 1.4f, 2.2f, 2.2f);
    }
    else
    {
        g.setColour (juce::Colour (0xff12161c));
        g.fillEllipse (lx - ledR, ly - ledR, ledR * 2.0f, ledR * 2.0f);
    }

    // Label
    auto textRect = b.withTrimmedLeft (14.0f);
    g.setFont (juce::FontOptions (9.5f, juce::Font::bold));
    g.setColour (on ? juce::Colour (0xfff4f7fa) : juce::Colour (0xff9aa6b5));
    g.drawText (btnText, textRect, juce::Justification::centred, false);
}

// ============================================================================
// Main Editor Implementation
// ============================================================================
UPCSSLStripAudioProcessorEditor::UPCSSLStripAudioProcessorEditor (UPCSSLStripAudioProcessor& p)
    : AudioProcessorEditor (&p), audioProcessor (p)
{
    auto addK = [this] (SSLKnob& k) { addAndMakeVisible (k); };
    auto addB = [this] (SSLConsoleButton& b) { addAndMakeVisible (b); };

    addK (inTrimKnob);   addK (satDriveKnob); addB (satModeBtn); addB (phaseBtn);
    addK (hpfKnob);      addK (lpfKnob);
    addK (lfGainKnob);   addK (lfFreqKnob);   addB (lfBellBtn);
    addK (lmfGainKnob);  addK (lmfFreqKnob);  addK (lmfQKnob);
    addK (hmfGainKnob);  addK (hmfFreqKnob);  addK (hmfQKnob);
    addK (hfGainKnob);   addK (hfFreqKnob);   addB (hfBellBtn);  addB (eqInBtn);
    addK (compThreshKnob); addK (compRatioKnob); addK (compRelKnob); addB (compFastBtn); addB (dynInBtn);
    addK (stochKnob);    addK (outTrimKnob);  addB (bypassBtn);

    auto& ap = audioProcessor.apvts;
    attInTrim     = std::make_unique<SliderAtt> (ap, "in_trim",     inTrimKnob);
    attSatDrive   = std::make_unique<SliderAtt> (ap, "sat_drive",   satDriveKnob);
    attSatMode    = std::make_unique<ButtonAtt> (ap, "sat_mode",    satModeBtn);
    attPhase      = std::make_unique<ButtonAtt> (ap, "phase_inv",   phaseBtn);

    attHpf        = std::make_unique<SliderAtt> (ap, "hpf_freq",    hpfKnob);
    attLpf        = std::make_unique<SliderAtt> (ap, "lpf_freq",    lpfKnob);

    attLfGain     = std::make_unique<SliderAtt> (ap, "lf_gain",     lfGainKnob);
    attLfFreq     = std::make_unique<SliderAtt> (ap, "lf_freq",     lfFreqKnob);
    attLfBell     = std::make_unique<ButtonAtt> (ap, "lf_bell",     lfBellBtn);

    attLmfGain    = std::make_unique<SliderAtt> (ap, "lmf_gain",    lmfGainKnob);
    attLmfFreq    = std::make_unique<SliderAtt> (ap, "lmf_freq",    lmfFreqKnob);
    attLmfQ       = std::make_unique<SliderAtt> (ap, "lmf_q",       lmfQKnob);

    attHmfGain    = std::make_unique<SliderAtt> (ap, "hmf_gain",    hmfGainKnob);
    attHmfFreq    = std::make_unique<SliderAtt> (ap, "hmf_freq",    hmfFreqKnob);
    attHmfQ       = std::make_unique<SliderAtt> (ap, "hmf_q",       hmfQKnob);

    attHfGain     = std::make_unique<SliderAtt> (ap, "hf_gain",     hfGainKnob);
    attHfFreq     = std::make_unique<SliderAtt> (ap, "hf_freq",     hfFreqKnob);
    attHfBell     = std::make_unique<ButtonAtt> (ap, "hf_bell",     hfBellBtn);
    attEqIn       = std::make_unique<ButtonAtt> (ap, "eq_in",       eqInBtn);

    attCompThresh = std::make_unique<SliderAtt> (ap, "comp_thresh", compThreshKnob);
    attCompRatio  = std::make_unique<SliderAtt> (ap, "comp_ratio",  compRatioKnob);
    attCompRel    = std::make_unique<SliderAtt> (ap, "comp_rel",    compRelKnob);
    attCompFast   = std::make_unique<ButtonAtt> (ap, "comp_fast",   compFastBtn);
    attDynIn      = std::make_unique<ButtonAtt> (ap, "dyn_in",      dynInBtn);

    attStoch      = std::make_unique<SliderAtt> (ap, "stoch_amt",   stochKnob);
    attOutTrim    = std::make_unique<SliderAtt> (ap, "out_trim",    outTrimKnob);
    attBypass     = std::make_unique<ButtonAtt> (ap, "bypass",      bypassBtn);

    setResizable (true, true);
    setResizeLimits (840, 390, 1320, 620);
    setSize (960, 440);

    startTimerHz (30);
}

UPCSSLStripAudioProcessorEditor::~UPCSSLStripAudioProcessorEditor()
{
    stopTimer();
}

void UPCSSLStripAudioProcessorEditor::timerCallback()
{
    uiVuL    = audioProcessor.vuLevelL.load (std::memory_order_relaxed);
    uiVuR    = audioProcessor.vuLevelR.load (std::memory_order_relaxed);
    uiGr     = audioProcessor.grLevelDb.load (std::memory_order_relaxed);
    uiStochL = audioProcessor.stochDeltaL.load (std::memory_order_relaxed);
    uiStochR = audioProcessor.stochDeltaR.load (std::memory_order_relaxed);
    repaint (bayMeters);
}

void UPCSSLStripAudioProcessorEditor::drawScrew (juce::Graphics& g, float cx, float cy, float r)
{
    g.setColour (juce::Colour (0xcc080a0d));
    g.fillEllipse (cx - r + 1.0f, cy - r + 1.0f, r * 2.0f, r * 2.0f);
    g.setColour (juce::Colour (0xff56606e));
    g.fillEllipse (cx - r, cy - r, r * 2.0f, r * 2.0f);
    g.setColour (juce::Colour (0xff1a1e24));
    g.drawLine (cx - r * 0.55f, cy - r * 0.35f, cx + r * 0.55f, cy + r * 0.35f, 1.3f);
}

void UPCSSLStripAudioProcessorEditor::drawModuleBay (juce::Graphics& g, juce::Rectangle<int> bounds,
                                                     const juce::String& title, juce::Colour accent)
{
    auto b = bounds.toFloat();
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xff20262f), b.getX(), b.getY(),
                                             juce::Colour (0xff161a21), b.getX(), b.getBottom(), false));
    g.fillRoundedRectangle (b, 6.0f);

    g.setColour (juce::Colour (0x55788699));
    g.drawRoundedRectangle (b, 6.0f, 1.0f);

    // Top silkscreen header bar
    auto hdr = b.removeFromTop (20.0f);
    g.setColour (accent.withAlpha (0.20f));
    g.fillRoundedRectangle (hdr.reduced (2.0f, 2.0f), 4.0f);
    g.setFont (juce::FontOptions (10.0f, juce::Font::bold));
    g.setColour (juce::Colour (0xffe2e8f0));
    g.drawText (title, hdr, juce::Justification::centred, false);
}

void UPCSSLStripAudioProcessorEditor::drawVUMeter (juce::Graphics& g, juce::Rectangle<float> bounds,
                                                   float levelLinear, const juce::String& chLabel)
{
    g.setColour (juce::Colour (0xff0d1015));
    g.fillRoundedRectangle (bounds, 5.0f);
    g.setColour (juce::Colour (0x77768496));
    g.drawRoundedRectangle (bounds, 5.0f, 1.0f);

    auto face = bounds.reduced (3.0f);
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xfff6dba6), face.getX(), face.getY(),
                                             juce::Colour (0xffd8b16e), face.getX(), face.getBottom(), false));
    g.fillRoundedRectangle (face, 3.0f);

    // Calibrate -12 dBFS to ~0 VU (norm = 0.72)
    const float db = 20.0f * std::log10 (std::max (levelLinear, 1.0e-5f));
    const float norm = juce::jlimit (0.0f, 1.05f, (db + 28.0f) / 22.0f);

    const float pivX = face.getCentreX();
    const float pivY = face.getBottom() + face.getHeight() * 0.35f;
    const float rad  = std::min (face.getWidth() * 0.45f, face.getHeight() * 1.05f);
    const float a0 = -0.75f, a1 = 0.75f;
    const float aCur = a0 + norm * (a1 - a0);

    // Scale ticks
    for (int i = 0; i <= 10; ++i)
    {
        const float a = a0 + (static_cast<float> (i) / 10.0f) * (a1 - a0);
        g.setColour (i >= 7 ? juce::Colour (0xffb8241e) : juce::Colour (0xff2c231a));
        g.drawLine (pivX + std::sin (a) * (rad - 5.0f), pivY - std::cos (a) * (rad - 5.0f),
                    pivX + std::sin (a) * (rad + 1.5f), pivY - std::cos (a) * (rad + 1.5f), 1.2f);
    }

    g.setFont (juce::FontOptions (9.0f, juce::Font::bold));
    g.setColour (juce::Colour (0xff3a2e22));
    g.drawText (chLabel, face.reduced (5.0f, 2.0f), juce::Justification::bottomLeft, false);
    g.setColour (juce::Colour (0xffb8241e));
    g.drawText ("+3", face.reduced (5.0f, 2.0f), juce::Justification::bottomRight, false);

    // Needle
    const float nx = pivX + std::sin (aCur) * (rad + 2.0f);
    const float ny = pivY - std::cos (aCur) * (rad + 2.0f);
    g.setColour (juce::Colour (0xff1a1612));
    g.drawLine (pivX, pivY, nx, ny, 1.5f);
}

void UPCSSLStripAudioProcessorEditor::drawGRMeter (juce::Graphics& g, juce::Rectangle<float> bounds, float grDb)
{
    g.setColour (juce::Colour (0xff0d1015));
    g.fillRoundedRectangle (bounds, 5.0f);
    g.setColour (juce::Colour (0x77768496));
    g.drawRoundedRectangle (bounds, 5.0f, 1.0f);

    auto face = bounds.reduced (3.0f);
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xffe8eef5), face.getX(), face.getY(),
                                             juce::Colour (0xffbcc7d4), face.getX(), face.getBottom(), false));
    g.fillRoundedRectangle (face, 3.0f);

    // SSL GR Meter rests at 0 dB on right and deflects left up to -20 dB
    const float normGr = juce::jlimit (0.0f, 1.0f, grDb / 20.0f);
    const float pivX = face.getCentreX();
    const float pivY = face.getBottom() + face.getHeight() * 0.35f;
    const float rad  = std::min (face.getWidth() * 0.45f, face.getHeight() * 1.05f);
    const float a0 = -0.75f, a1 = 0.75f;
    const float aCur = a1 - normGr * (a1 - a0);

    for (int i = 0; i <= 10; ++i)
    {
        const float a = a0 + (static_cast<float> (i) / 10.0f) * (a1 - a0);
        g.setColour (i <= 3 ? juce::Colour (0xffb8241e) : juce::Colour (0xff1f2630));
        g.drawLine (pivX + std::sin (a) * (rad - 5.0f), pivY - std::cos (a) * (rad - 5.0f),
                    pivX + std::sin (a) * (rad + 1.5f), pivY - std::cos (a) * (rad + 1.5f), 1.2f);
    }

    g.setFont (juce::FontOptions (9.0f, juce::Font::bold));
    g.setColour (juce::Colour (0xff1f2630));
    g.drawText ("GR dB", face.reduced (5.0f, 2.0f), juce::Justification::bottomLeft, false);
    g.drawText ("0", face.reduced (5.0f, 2.0f), juce::Justification::bottomRight, false);

    const float nx = pivX + std::sin (aCur) * (rad + 2.0f);
    const float ny = pivY - std::cos (aCur) * (rad + 2.0f);
    g.setColour (juce::Colour (0xffb8241e));
    g.drawLine (pivX, pivY, nx, ny, 1.6f);
}

void UPCSSLStripAudioProcessorEditor::drawStochScope (juce::Graphics& g, juce::Rectangle<float> bounds,
                                                      float deltaL, float deltaR, float amountPct)
{
    g.setColour (juce::Colour (0xff0c1016));
    g.fillRoundedRectangle (bounds, 4.0f);
    g.setColour (colSSLAmber.withAlpha (0.45f));
    g.drawRoundedRectangle (bounds, 4.0f, 1.0f);

    const float cx = bounds.getCentreX();
    const float cy = bounds.getCentreY();
    g.setColour (juce::Colour (0x33ffffff));
    g.drawLine (cx, bounds.getY() + 3.0f, cx, bounds.getBottom() - 3.0f, 1.0f);

    // Subtle L vs R thermal drift bars
    const float scale = (bounds.getWidth() * 0.42f);
    const float barL = juce::jlimit (-scale, scale, deltaL * 65.0f);
    const float barR = juce::jlimit (-scale, scale, deltaR * 65.0f);

    g.setColour (colSSLAmber.brighter (0.3f));
    g.fillRect (std::min (cx, cx + barL), cy - 6.0f, std::max (2.0f, std::abs (barL)), 4.0f);
    g.setColour (colSSLBlue.brighter (0.45f));
    g.fillRect (std::min (cx, cx + barR), cy + 2.0f, std::max (2.0f, std::abs (barR)), 4.0f);

    g.setFont (juce::FontOptions (8.5f, juce::Font::bold));
    g.setColour (juce::Colour (0xffb8c4d4));
    g.drawText ("SDM L/R DRIFT: " + juce::String (static_cast<int> (amountPct)) + "%",
                bounds.reduced (4.0f, 1.0f), juce::Justification::topLeft, false);
}

void UPCSSLStripAudioProcessorEditor::paint (juce::Graphics& g)
{
    auto full = getLocalBounds().toFloat();

    // Brushed SSL Gunmetal Chassis
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xff2b323d), 0.0f, 0.0f,
                                             juce::Colour (0xff1b2028), 0.0f, full.getBottom(), false));
    g.fillAll();

    // Subtle horizontal brushed grain lines
    g.setColour (juce::Colour (0x08ffffff));
    for (float y = 4.0f; y < full.getBottom(); y += 3.0f)
        g.drawHorizontalLine (static_cast<int> (y), 2.0f, full.getRight() - 2.0f);

    g.setColour (juce::Colour (0x668c9bae));
    g.drawRect (full.reduced (1.0f), 1.5f);

    // Corner Console Screws
    drawScrew (g, 11.0f, 11.0f, 4.2f);
    drawScrew (g, full.getRight() - 11.0f, 11.0f, 4.2f);
    drawScrew (g, 11.0f, full.getBottom() - 11.0f, 4.2f);
    drawScrew (g, full.getRight() - 11.0f, full.getBottom() - 11.0f, 4.2f);

    // Top SSL Console Header Strip
    auto topBar = getLocalBounds().reduced (22, 8).removeFromTop (30);
    g.setColour (juce::Colour (0xff12161c));
    g.fillRoundedRectangle (topBar.toFloat(), 5.0f);
    g.setColour (juce::Colour (0x557c8b9e));
    g.drawRoundedRectangle (topBar.toFloat(), 5.0f, 1.0f);

    g.setFont (juce::FontOptions (15.0f, juce::Font::bold));
    g.setColour (juce::Colour (0xfff0f4f8));
    g.drawText ("UP-C SSL CHANNEL STRIP", topBar.withTrimmedLeft (12), juce::Justification::centredLeft, false);

    g.setFont (juce::FontOptions (10.0f, juce::Font::bold));
    g.setColour (colSSLAmber.brighter (0.25f));
    g.drawText ("4000E/G ANALOGUE TOPOLOGY  •  STOCHASTIC DUAL-MONO DRIFT",
                topBar.withTrimmedRight (12), juce::Justification::centredRight, false);

    // Module Bays
    drawModuleBay (g, bayInput,   "INPUT / PRE",    colSSLAmber);
    drawModuleBay (g, bayFilters, "FILTERS",        colSSLSlate);
    drawModuleBay (g, bayEQ,      "SSL 4-BAND EQ",  colSSLGreen);
    drawModuleBay (g, bayDyn,     "DYNAMICS",       colSSLBlue);
    drawModuleBay (g, bayMaster,  "STOCH / MASTER", colSSLRed);

    // Meter Bridge (inside bayMeters)
    const int mGap = 6;
    const int mW = (bayMeters.getWidth() - mGap * 2) / 3;
    auto mLeft  = bayMeters.withWidth (mW).toFloat();
    auto mRight = bayMeters.withX (bayMeters.getX() + mW + mGap).withWidth (mW).toFloat();
    auto mGr    = bayMeters.withX (bayMeters.getX() + (mW + mGap) * 2).withWidth (mW).toFloat();

    drawVUMeter (g, mLeft,  uiVuL, "VU L");
    drawVUMeter (g, mRight, uiVuR, "VU R");
    drawGRMeter (g, mGr,    uiGr);

    // Subtle Stochastic Drift Live Scope inside Master Bay
    const float stochPct = audioProcessor.apvts.getRawParameterValue ("stoch_amt")->load();
    auto scopeRect = juce::Rectangle<float> (
        static_cast<float> (bayMaster.getX() + 10),
        static_cast<float> (bayMaster.getBottom() - 74),
        static_cast<float> (bayMaster.getWidth() - 20),
        34.0f
    );
    drawStochScope (g, scopeRect, uiStochL, uiStochR, stochPct);
}

void UPCSSLStripAudioProcessorEditor::resized()
{
    auto area = getLocalBounds().reduced (16, 44);
    const int gap = 8;
    const int totalW = area.getWidth();

    // Proportional module widths
    const int wIn     = static_cast<int> (totalW * 0.12f);
    const int wFilt   = static_cast<int> (totalW * 0.10f);
    const int wEQ     = static_cast<int> (totalW * 0.37f);
    const int wDyn    = static_cast<int> (totalW * 0.18f);
    const int wMaster = totalW - wIn - wFilt - wEQ - wDyn - gap * 4;

    bayInput   = area.removeFromLeft (wIn);
    area.removeFromLeft (gap);
    bayFilters = area.removeFromLeft (wFilt);
    area.removeFromLeft (gap);
    bayEQ      = area.removeFromLeft (wEQ);
    area.removeFromLeft (gap);
    bayDyn     = area.removeFromLeft (wDyn);
    area.removeFromLeft (gap);
    bayMaster  = area;

    // 1. INPUT / PREAMP
    {
        auto b = bayInput.reduced (6, 24);
        const int rowH = (b.getHeight() - 62) / 2;
        inTrimKnob.setBounds (b.removeFromTop (rowH));
        satDriveKnob.setBounds (b.removeFromTop (rowH));
        b.removeFromTop (4);
        satModeBtn.setBounds (b.removeFromTop (24).reduced (4, 0));
        b.removeFromTop (4);
        phaseBtn.setBounds (b.removeFromTop (24).reduced (4, 0));
    }

    // 2. FILTERS
    {
        auto b = bayFilters.reduced (6, 24);
        const int rowH = (b.getHeight() - 32) / 2;
        hpfKnob.setBounds (b.removeFromTop (rowH));
        b.removeFromTop (12);
        lpfKnob.setBounds (b.removeFromTop (rowH));
    }

    // 3. SSL 4-BAND EQ (4 Columns: LF, LMF, HMF, HF)
    {
        auto b = bayEQ.reduced (6, 24);
        auto botRow = b.removeFromBottom (26);
        eqInBtn.setBounds (botRow.withSizeKeepingCentre (96, 22));

        const int colW = b.getWidth() / 4;
        const int rowH = (b.getHeight() - 6) / 3;

        auto col1 = b.removeFromLeft (colW);
        lfGainKnob.setBounds (col1.removeFromTop (rowH));
        lfFreqKnob.setBounds (col1.removeFromTop (rowH));
        lfBellBtn.setBounds  (col1.withSizeKeepingCentre (colW - 10, 22));

        auto col2 = b.removeFromLeft (colW);
        lmfGainKnob.setBounds (col2.removeFromTop (rowH));
        lmfFreqKnob.setBounds (col2.removeFromTop (rowH));
        lmfQKnob.setBounds    (col2.removeFromTop (rowH));

        auto col3 = b.removeFromLeft (colW);
        hmfGainKnob.setBounds (col3.removeFromTop (rowH));
        hmfFreqKnob.setBounds (col3.removeFromTop (rowH));
        hmfQKnob.setBounds    (col3.removeFromTop (rowH));

        auto col4 = b;
        hfGainKnob.setBounds (col4.removeFromTop (rowH));
        hfFreqKnob.setBounds (col4.removeFromTop (rowH));
        hfBellBtn.setBounds  (col4.withSizeKeepingCentre (colW - 10, 22));
    }

    // 4. DYNAMICS
    {
        auto b = bayDyn.reduced (6, 24);
        auto botRow = b.removeFromBottom (54);
        compFastBtn.setBounds (botRow.removeFromTop (24).reduced (8, 0));
        botRow.removeFromTop (4);
        dynInBtn.setBounds (botRow.removeFromTop (24).reduced (8, 0));

        const int halfW = b.getWidth() / 2;
        const int rowH  = b.getHeight() / 2;
        auto topRow = b.removeFromTop (rowH);
        compThreshKnob.setBounds (topRow.removeFromLeft (halfW));
        compRatioKnob.setBounds  (topRow);
        compRelKnob.setBounds    (b.withSizeKeepingCentre (halfW + 10, rowH));
    }

    // 5. METER BRIDGE + STOCH / MASTER
    {
        auto b = bayMaster.reduced (8, 24);
        bayMeters = b.removeFromTop (84);
        b.removeFromTop (6);

        auto botRow = b.removeFromBottom (30);
        bypassBtn.setBounds (botRow.withSizeKeepingCentre (100, 24));

        // Reserve 40 px above bypass for the live SDM drift scope
        b.removeFromBottom (42);

        const int halfW = b.getWidth() / 2;
        stochKnob.setBounds   (b.removeFromLeft (halfW));
        outTrimKnob.setBounds (b);
    }
}
