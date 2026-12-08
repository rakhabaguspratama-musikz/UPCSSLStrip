#include "PluginEditor.h"

namespace
{
    constexpr float kTwoPi = 6.28318530718f;
    constexpr double kPiD  = 3.14159265358979323846;

    // Compute exact digital biquad magnitude |H(e^jw)| at frequency f
    double biquadMagSq (double b0, double b1, double b2, double a1, double a2, double w) noexcept
    {
        const double cw1 = std::cos (w);
        const double sw1 = std::sin (w);
        const double cw2 = std::cos (2.0 * w);
        const double sw2 = std::sin (2.0 * w);

        const double numRe = b0 + b1 * cw1 + b2 * cw2;
        const double numIm = -b1 * sw1 - b2 * sw2;
        const double denRe = 1.0 + a1 * cw1 + a2 * cw2;
        const double denIm = -a1 * sw1 - a2 * sw2;

        const double numSq = numRe * numRe + numIm * numIm;
        const double denSq = std::max (1.0e-18, denRe * denRe + denIm * denIm);
        return numSq / denSq;
    }
}

// ============================================================================
// SSLY2KKnob Implementation (Glossy Y2K Gel Cap + Fluted SSL Skirt)
// ============================================================================
juce::String SSLY2KKnob::formatDisplayValue() const
{
    const double v = getValue();
    if (suffix == " Hz")
    {
        if (label == "HPF" && v <= 20.5)    return "OFF";
        if (label == "LPF" && v >= 21800.0) return "OFF";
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

void SSLY2KKnob::paint (juce::Graphics& g)
{
    auto bounds = getLocalBounds().toFloat();
    const float topLabelH = 14.0f;
    const float botPillH  = 15.0f;

    g.setFont (juce::FontOptions (10.0f, juce::Font::bold));
    g.setColour (juce::Colour (0xffe4f1ff));
    g.drawText (label, bounds.removeFromTop (topLabelH), juce::Justification::centred, false);

    auto pillArea = bounds.removeFromBottom (botPillH);

    const float diam = std::min (bounds.getWidth(), bounds.getHeight()) - 10.0f;
    const float r = std::max (11.5f, diam * 0.5f);
    const float cx = bounds.getCentreX();
    const float cy = bounds.getCentreY();

    const float norm = static_cast<float> ((getValue() - getMinimum()) / std::max (1e-6, getMaximum() - getMinimum()));
    const float angStart = -2.356194f;
    const float angEnd   =  2.356194f;
    const float angCur   = angStart + norm * (angEnd - angStart);

    // 1. Radial Y2K Scale Dots
    for (int i = 0; i <= 10; ++i)
    {
        const float t = static_cast<float> (i) / 10.0f;
        const float a = angStart + t * (angEnd - angStart);
        const float dr = r + 5.2f;
        const float dx = cx + std::sin (a) * dr;
        const float dy = cy - std::cos (a) * dr;
        const bool lit = (t <= norm + 0.01f);
        g.setColour (lit ? gelColour.brighter (0.35f) : juce::Colour (0x557c94b0));
        const float dotR = (i % 5 == 0) ? 1.8f : 1.2f;
        g.fillEllipse (dx - dotR, dy - dotR, dotR * 2.0f, dotR * 2.0f);
    }

    // 2. Glowing Cyber Value Arc
    juce::Path arcBg, arcVal;
    arcBg.addCentredArc (cx, cy, r + 2.0f, r + 2.0f, 0.0f, angStart, angEnd, true);
    g.setColour (juce::Colour (0xaa080d14));
    g.strokePath (arcBg, juce::PathStrokeType (2.2f));

    if (norm > 0.005f)
    {
        arcVal.addCentredArc (cx, cy, r + 2.0f, r + 2.0f, 0.0f, angStart, angCur, true);
        g.setColour (gelColour.withAlpha (0.32f));
        g.strokePath (arcVal, juce::PathStrokeType (4.5f));
        g.setColour (gelColour.brighter (0.35f));
        g.strokePath (arcVal, juce::PathStrokeType (2.2f));
    }

    // 3. Fluted SSL Skirt (24 flutes) + Chrome Rim
    g.setColour (juce::Colour (0xaa04070c));
    g.fillEllipse (cx - r + 1.5f, cy - r + 2.5f, r * 2.0f, r * 2.0f);

    g.setColour (juce::Colour (0xff181e28));
    g.fillEllipse (cx - r, cy - r, r * 2.0f, r * 2.0f);

    constexpr int numFlutes = 24;
    for (int i = 0; i < numFlutes; ++i)
    {
        const float a = angCur + (static_cast<float> (i) / numFlutes) * kTwoPi;
        const float fx = cx + std::sin (a) * (r * 0.90f);
        const float fy = cy - std::cos (a) * (r * 0.90f);
        g.setColour (juce::Colour (0xff0a0e14));
        g.fillEllipse (fx - 1.2f, fy - 1.2f, 2.4f, 2.4f);
    }

    g.setColour (juce::Colour (0x88b4cbe0));
    g.drawEllipse (cx - r, cy - r, r * 2.0f, r * 2.0f, 1.0f);

    // 4. Translucent Y2K Gel Top Dome + Specular Glass Glare
    const float rCap = r * 0.72f;
    juce::ColourGradient gelGrad (gelColour.brighter (isHovered ? 0.42f : 0.28f), cx - rCap * 0.35f, cy - rCap * 0.45f,
                                  gelColour.darker (0.48f), cx + rCap * 0.65f, cy + rCap * 0.65f, true);
    g.setGradientFill (gelGrad);
    g.fillEllipse (cx - rCap, cy - rCap, rCap * 2.0f, rCap * 2.0f);

    // Y2K Glossy Upper Crescent Highlight
    juce::ColourGradient glareGrad (juce::Colours::white.withAlpha (0.58f), cx, cy - rCap * 0.90f,
                                    juce::Colours::white.withAlpha (0.0f),  cx, cy + rCap * 0.10f, false);
    g.setGradientFill (glareGrad);
    g.fillEllipse (cx - rCap * 0.76f, cy - rCap * 0.84f, rCap * 1.52f, rCap * 0.95f);

    g.setColour (gelColour.brighter (0.55f).withAlpha (0.75f));
    g.drawEllipse (cx - rCap, cy - rCap, rCap * 2.0f, rCap * 2.0f, 1.0f);

    // 5. Crisp Luminous Pointer Line
    const float px1 = cx + std::sin (angCur) * (r * 0.16f);
    const float py1 = cy - std::cos (angCur) * (r * 0.16f);
    const float px2 = cx + std::sin (angCur) * (r * 0.92f);
    const float py2 = cy - std::cos (angCur) * (r * 0.92f);
    g.setColour (juce::Colour (0xffffffff));
    g.drawLine (px1, py1, px2, py2, 2.0f);

    // 6. Smoked-Glass Digital Value Pill
    const auto valStr = formatDisplayValue();
    const float pillW = std::min (pillArea.getWidth() - 2.0f, 56.0f);
    auto pillRect = pillArea.withSizeKeepingCentre (pillW, 13.5f);
    g.setColour (isHovered || isMouseButtonDown() ? juce::Colour (0xf00b131e) : juce::Colour (0xcc080e16));
    g.fillRoundedRectangle (pillRect, 3.5f);
    g.setColour (gelColour.withAlpha (isHovered ? 0.90f : 0.48f));
    g.drawRoundedRectangle (pillRect, 3.5f, 1.0f);

    g.setFont (juce::FontOptions (9.5f, juce::Font::bold));
    g.setColour (juce::Colour (0xfff0f7ff));
    g.drawText (valStr, pillRect, juce::Justification::centred, false);
}

// ============================================================================
// SSLY2KButton Implementation (Glossy Polycarbonate Button + Jewel LED)
// ============================================================================
void SSLY2KButton::paintButton (juce::Graphics& g, bool shouldDrawButtonAsHighlighted, bool)
{
    auto b = getLocalBounds().toFloat().reduced (1.0f);
    const bool on = getToggleState();

    g.setColour (juce::Colour (0xaa04070b));
    g.fillRoundedRectangle (b.translated (0.0f, 1.5f), 4.5f);

    juce::Colour topCol = on ? ledColour.darker (0.25f)
                             : (shouldDrawButtonAsHighlighted ? juce::Colour (0xff2b3848) : juce::Colour (0xff1f2936));
    juce::Colour botCol = on ? ledColour.darker (0.65f) : juce::Colour (0xff121822);

    g.setGradientFill (juce::ColourGradient (topCol, b.getX(), b.getY(), botCol, b.getX(), b.getBottom(), false));
    g.fillRoundedRectangle (b, 4.5f);

    // Glossy Y2K top glass strip
    auto gloss = b.reduced (1.0f, 1.0f).removeFromTop (b.getHeight() * 0.44f);
    g.setGradientFill (juce::ColourGradient (juce::Colours::white.withAlpha (on ? 0.32f : 0.14f), gloss.getX(), gloss.getY(),
                                             juce::Colours::white.withAlpha (0.01f), gloss.getX(), gloss.getBottom(), false));
    g.fillRoundedRectangle (gloss, 3.5f);

    g.setColour (on ? ledColour.brighter (0.35f) : juce::Colour (0x667f96b0));
    g.drawRoundedRectangle (b, 4.5f, 1.0f);

    // Jewel LED
    const float ledR = 3.2f;
    const float lx = b.getX() + 8.5f;
    const float ly = b.getCentreY();
    if (on)
    {
        g.setColour (ledColour.withAlpha (0.38f));
        g.fillEllipse (lx - 6.5f, ly - 6.5f, 13.0f, 13.0f);
        g.setColour (ledColour.brighter (0.35f));
        g.fillEllipse (lx - ledR, ly - ledR, ledR * 2.0f, ledR * 2.0f);
        g.setColour (juce::Colours::white.withAlpha (0.85f));
        g.fillEllipse (lx - 1.3f, ly - 1.3f, 2.2f, 2.2f);
    }
    else
    {
        g.setColour (juce::Colour (0xff0c1118));
        g.fillEllipse (lx - ledR, ly - ledR, ledR * 2.0f, ledR * 2.0f);
    }

    auto textRect = b.withTrimmedLeft (15.0f);
    g.setFont (juce::FontOptions (9.5f, juce::Font::bold));
    g.setColour (on ? juce::Colour (0xffffffff) : juce::Colour (0xff9eb2c8));
    g.drawText (btnText, textRect, juce::Justification::centred, false);
}

// ============================================================================
// Main Animated Y2K × SSL Editor Implementation
// ============================================================================
UPCSSLStripAudioProcessorEditor::UPCSSLStripAudioProcessorEditor (UPCSSLStripAudioProcessor& p)
    : AudioProcessorEditor (&p), audioProcessor (p)
{
    // Initialize deterministic Y2K bokeh bubbles
    for (size_t i = 0; i < bokehMotes.size(); ++i)
    {
        const float fi = static_cast<float> (i);
        bokehMotes[i] = {
            std::fmod (fi * 0.273f + 0.11f, 1.0f),
            std::fmod (fi * 0.419f + 0.23f, 1.0f),
            3.0f + std::fmod (fi * 3.7f, 7.5f),
            0.035f + std::fmod (fi * 0.017f, 0.055f),
            fi * 0.9f,
            (i % 3 != 0)
        };
    }

    auto addK = [this] (SSLY2KKnob& k) { addAndMakeVisible (k); };
    auto addB = [this] (SSLY2KButton& b) { addAndMakeVisible (b); };

    addK (inTrimKnob);     addK (satDriveKnob); addB (satModeBtn); addB (phaseBtn);
    addK (hpfKnob);        addK (lpfKnob);
    addK (lfGainKnob);     addK (lfFreqKnob);   addB (lfBellBtn);
    addK (lmfGainKnob);    addK (lmfFreqKnob);  addK (lmfQKnob);
    addK (hmfGainKnob);    addK (hmfFreqKnob);  addK (hmfQKnob);
    addK (hfGainKnob);     addK (hfFreqKnob);   addB (hfBellBtn);  addB (eqInBtn);
    addK (compThreshKnob); addK (compRatioKnob); addK (compRelKnob); addB (compFastBtn); addB (dynInBtn);
    addK (stochKnob);      addK (outTrimKnob);  addB (bypassBtn);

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
    setResizeLimits (920, 470, 1440, 700);
    setSize (1040, 520);

    startTimerHz (30);
}

UPCSSLStripAudioProcessorEditor::~UPCSSLStripAudioProcessorEditor()
{
    stopTimer();
}

void UPCSSLStripAudioProcessorEditor::timerCallback()
{
    animPhase += 1.0f / 30.0f;
    if (animPhase > 1000.0f)
        animPhase -= 1000.0f;

    uiInL      = audioProcessor.inLevelL.load (std::memory_order_relaxed);
    uiInR      = audioProcessor.inLevelR.load (std::memory_order_relaxed);
    uiOutL     = audioProcessor.outLevelL.load (std::memory_order_relaxed);
    uiOutR     = audioProcessor.outLevelR.load (std::memory_order_relaxed);
    uiGrDb     = audioProcessor.grLevelDb.load (std::memory_order_relaxed);
    uiSatEnv   = audioProcessor.satHarmonicEnv.load (std::memory_order_relaxed);
    uiStochDbL = audioProcessor.stochDeltaDbL.load (std::memory_order_relaxed);
    uiStochDbR = audioProcessor.stochDeltaDbR.load (std::memory_order_relaxed);
    uiStochUsL = audioProcessor.stochDelayUsL.load (std::memory_order_relaxed);
    uiStochUsR = audioProcessor.stochDelayUsR.load (std::memory_order_relaxed);

    // Peak hold ballistics
    pkInL  = (uiInL  > pkInL)  ? uiInL  : pkInL  * 0.965f;
    pkInR  = (uiInR  > pkInR)  ? uiInR  : pkInR  * 0.965f;
    pkOutL = (uiOutL > pkOutL) ? uiOutL : pkOutL * 0.965f;
    pkOutR = (uiOutR > pkOutR) ? uiOutR : pkOutR * 0.965f;
    pkGrDb = (uiGrDb > pkGrDb) ? uiGrDb : std::max (0.0f, pkGrDb - 0.14f);

    repaint();
}

void UPCSSLStripAudioProcessorEditor::drawHexScrew (juce::Graphics& g, float cx, float cy, float r)
{
    g.setColour (juce::Colour (0xcc04070c));
    g.fillEllipse (cx - r + 1.0f, cy - r + 1.2f, r * 2.0f, r * 2.0f);
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xff9eb4cc), cx - r * 0.5f, cy - r * 0.5f,
                                             juce::Colour (0xff48586c), cx + r * 0.6f, cy + r * 0.6f, true));
    g.fillEllipse (cx - r, cy - r, r * 2.0f, r * 2.0f);
    g.setColour (juce::Colour (0xff121822));
    g.drawLine (cx - r * 0.55f, cy - r * 0.35f, cx + r * 0.55f, cy + r * 0.35f, 1.3f);
}

void UPCSSLStripAudioProcessorEditor::drawY2KVisorFrame (juce::Graphics& g, juce::Rectangle<float> bounds,
                                                         juce::Colour borderCol, bool drawGrid)
{
    // Smoked Midnight-Cyan Y2K Polycarbonate Interior
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xff07131f), bounds.getX(), bounds.getY(),
                                             juce::Colour (0xff0b1d2e), bounds.getX(), bounds.getBottom(), false));
    g.fillRoundedRectangle (bounds, 5.0f);

    if (drawGrid)
    {
        juce::Graphics::ScopedSaveState state (g);
        g.reduceClipRegion (bounds.reduced (1.5f).toNearestInt());

        const float scrollX = std::fmod (animPhase * 12.0f, 14.0f);
        g.setColour (colY2KCyan.withAlpha (0.08f));
        for (float x = bounds.getX() - scrollX; x < bounds.getRight(); x += 14.0f)
            g.drawVerticalLine (static_cast<int> (x), bounds.getY(), bounds.getBottom());

        for (float y = bounds.getY() + 10.0f; y < bounds.getBottom(); y += 10.0f)
            g.drawHorizontalLine (static_cast<int> (y), bounds.getX(), bounds.getRight());
    }

    // Upper Y2K Glass Specular Reflection
    auto gloss = bounds.reduced (1.5f).removeFromTop (bounds.getHeight() * 0.34f);
    g.setGradientFill (juce::ColourGradient (juce::Colours::white.withAlpha (0.14f), gloss.getX(), gloss.getY(),
                                             juce::Colours::white.withAlpha (0.00f), gloss.getX(), gloss.getBottom(), false));
    g.fillRoundedRectangle (gloss, 4.0f);

    g.setColour (borderCol.withAlpha (0.65f));
    g.drawRoundedRectangle (bounds, 5.0f, 1.0f);
}

void UPCSSLStripAudioProcessorEditor::drawModuleBay (juce::Graphics& g, juce::Rectangle<int> bounds,
                                                     const juce::String& numTag, const juce::String& title,
                                                     juce::Colour accent)
{
    auto b = bounds.toFloat();
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xff1a2330), b.getX(), b.getY(),
                                             juce::Colour (0xff101620), b.getX(), b.getBottom(), false));
    g.fillRoundedRectangle (b, 6.0f);

    g.setColour (juce::Colour (0x5584a0bf));
    g.drawRoundedRectangle (b, 6.0f, 1.0f);

    // Top Y2K Chrome + Neon Header Strip
    auto hdr = b.removeFromTop (22.0f).reduced (2.0f, 2.0f);
    g.setGradientFill (juce::ColourGradient (accent.withAlpha (0.30f), hdr.getX(), hdr.getY(),
                                             accent.withAlpha (0.08f), hdr.getRight(), hdr.getBottom(), false));
    g.fillRoundedRectangle (hdr, 4.0f);
    g.setColour (accent.withAlpha (0.50f));
    g.drawRoundedRectangle (hdr, 4.0f, 1.0f);

    auto badge = hdr.removeFromLeft (24.0f).reduced (2.0f, 2.0f);
    g.setColour (accent.withAlpha (0.85f));
    g.fillRoundedRectangle (badge, 3.0f);
    g.setFont (juce::FontOptions (9.0f, juce::Font::bold));
    g.setColour (juce::Colour (0xff060c14));
    g.drawText (numTag, badge, juce::Justification::centred, false);

    g.setFont (juce::FontOptions (10.0f, juce::Font::bold));
    g.setColour (juce::Colour (0xffeaf4ff));
    g.drawText (title, hdr.withTrimmedLeft (4.0f), juce::Justification::centredLeft, false);
}

// ============================================================================
// 1. Exact Stereo dBFS Plasma Meter (IN / OUT)
// ============================================================================
void UPCSSLStripAudioProcessorEditor::drawStereoDbfsMeter (juce::Graphics& g, juce::Rectangle<float> bounds,
                                                           const juce::String& title, float lvlL, float lvlR,
                                                           float& peakHoldL, float& peakHoldR, juce::Colour barCol)
{
    drawY2KVisorFrame (g, bounds, barCol, false);
    auto inner = bounds.reduced (6.0f, 4.0f);

    auto topRow = inner.removeFromTop (13.0f);
    g.setFont (juce::FontOptions (9.0f, juce::Font::bold));
    g.setColour (barCol.brighter (0.35f));
    g.drawText (title, topRow.removeFromLeft (52.0f), juce::Justification::centredLeft, false);

    const float pkMax = std::max (peakHoldL, peakHoldR);
    const float pkDb = 20.0f * std::log10 (std::max (pkMax, 1.0e-4f));
    const juce::String dbStr = (pkDb <= -60.0f) ? "-inf dBFS" : (juce::String (pkDb, 1) + " dBFS");

    g.setColour (pkDb > -0.2f ? colSSLRed.brighter (0.2f) : juce::Colour (0xffe8f4ff));
    g.drawText (dbStr, topRow, juce::Justification::centredRight, false);

    inner.removeFromTop (2.0f);
    const float barH = (inner.getHeight() - 11.0f) * 0.5f;

    auto drawChannelBar = [&] (juce::Rectangle<float> rBar, float lin, float pkLin)
    {
        g.setColour (juce::Colour (0xff050a10));
        g.fillRoundedRectangle (rBar, 2.5f);

        const float db = 20.0f * std::log10 (std::max (lin, 1.0e-4f));
        const float norm = juce::jlimit (0.0f, 1.0f, (db + 48.0f) / 48.0f);

        if (norm > 0.005f)
        {
            auto fill = rBar.withWidth (rBar.getWidth() * norm);
            g.setGradientFill (juce::ColourGradient (barCol, fill.getX(), fill.getY(),
                                                     norm > 0.92f ? colSSLRed : barCol.brighter (0.4f),
                                                     fill.getRight(), fill.getY(), false));
            g.fillRoundedRectangle (fill, 2.5f);
        }

        const float pkDbCh = 20.0f * std::log10 (std::max (pkLin, 1.0e-4f));
        const float pkNorm = juce::jlimit (0.0f, 1.0f, (pkDbCh + 48.0f) / 48.0f);
        if (pkNorm > 0.02f)
        {
            const float px = rBar.getX() + rBar.getWidth() * pkNorm;
            g.setColour (pkDbCh > -0.2f ? colSSLRed : juce::Colours::white);
            g.fillRect (px - 1.0f, rBar.getY(), 2.0f, rBar.getHeight());
        }
    };

    drawChannelBar (inner.removeFromTop (barH), lvlL, peakHoldL);
    inner.removeFromTop (2.0f);
    drawChannelBar (inner.removeFromTop (barH), lvlR, peakHoldR);

    // dBFS Scale Ticks (-48, -24, -12, -6, 0)
    auto scaleRow = inner;
    g.setFont (juce::FontOptions (7.5f, juce::Font::bold));
    g.setColour (juce::Colour (0xff88a4c2));
    const float ticks[] = { -48.0f, -24.0f, -12.0f, -6.0f, 0.0f };
    for (float tDb : ticks)
    {
        const float tx = scaleRow.getX() + scaleRow.getWidth() * ((tDb + 48.0f) / 48.0f);
        g.drawText (juce::String (static_cast<int> (tDb)),
                    juce::Rectangle<float> (tx - 12.0f, scaleRow.getY(), 24.0f, scaleRow.getHeight()),
                    juce::Justification::centred, false);
    }
}

// ============================================================================
// 2. Exact SSL Saturation Telemetry (Harmonic Flux % & dB)
// ============================================================================
void UPCSSLStripAudioProcessorEditor::drawSaturationTelemetry (juce::Graphics& g, juce::Rectangle<float> bounds,
                                                               float satEnv, float drivePct, int mode)
{
    drawY2KVisorFrame (g, bounds, colY2KAmber, true);
    auto inner = bounds.reduced (6.0f, 4.0f);

    auto topRow = inner.removeFromTop (13.0f);
    g.setFont (juce::FontOptions (8.5f, juce::Font::bold));
    g.setColour (colY2KAmber.brighter (0.35f));
    g.drawText (mode == 0 ? "4000E THD" : "4000G THD", topRow.removeFromLeft (56.0f), juce::Justification::centredLeft, false);

    // Exact harmonic activity % and harmonic level dB
    const float harmPct = juce::jlimit (0.0f, 100.0f, satEnv * 420.0f + drivePct * 0.12f);
    const float harmDb  = 20.0f * std::log10 (std::max (satEnv, 1.0e-5f));
    const juce::String readStr = juce::String (static_cast<int> (std::round (harmPct))) + "% ("
                               + (harmDb <= -65.0f ? "-inf" : juce::String (harmDb, 1)) + "dB)";

    g.setColour (juce::Colour (0xfff4f8ff));
    g.drawText (readStr, topRow, juce::Justification::centredRight, false);

    inner.removeFromTop (3.0f);
    auto barRect = inner.removeFromTop (9.0f);
    g.setColour (juce::Colour (0xff050a10));
    g.fillRoundedRectangle (barRect, 3.0f);

    const float norm = juce::jlimit (0.0f, 1.0f, harmPct / 100.0f);
    if (norm > 0.005f)
    {
        auto fill = barRect.withWidth (barRect.getWidth() * norm);
        g.setGradientFill (juce::ColourGradient (colY2KAmber, fill.getX(), fill.getY(),
                                                 colY2KMagenta, fill.getRight(), fill.getY(), false));
        g.fillRoundedRectangle (fill, 3.0f);
    }

    // Animated Y2K Harmonic Ripple
    inner.removeFromTop (3.0f);
    juce::Path wave;
    const float cy = inner.getCentreY();
    const float amp = inner.getHeight() * 0.45f * std::max (0.12f, norm);
    for (int i = 0; i <= 32; ++i)
    {
        const float t = static_cast<float> (i) / 32.0f;
        const float x = inner.getX() + t * inner.getWidth();
        const float y = cy - std::sin (t * 9.0f + animPhase * 7.5f) * amp
                           - std::sin (t * 18.0f - animPhase * 11.0f) * (amp * 0.45f * norm);
        if (i == 0) wave.startNewSubPath (x, y);
        else        wave.lineTo (x, y);
    }
    g.setColour (colY2KAmber.brighter (0.4f).withAlpha (0.88f));
    g.strokePath (wave, juce::PathStrokeType (1.4f));
}

// ============================================================================
// 3. Live Animated EQ Frequency Response Visor
// ============================================================================
void UPCSSLStripAudioProcessorEditor::drawEQCurveVisor (juce::Graphics& g, juce::Rectangle<float> bounds)
{
    const bool eqActive = audioProcessor.apvts.getRawParameterValue ("eq_in")->load() > 0.5f;
    drawY2KVisorFrame (g, bounds, eqActive ? colSSLGreen : juce::Colour (0xff586b80), true);

    auto inner = bounds.reduced (6.0f, 3.0f);
    auto topRow = inner.removeFromTop (12.0f);
    g.setFont (juce::FontOptions (8.5f, juce::Font::bold));
    g.setColour (eqActive ? colSSLGreen.brighter (0.35f) : juce::Colour (0xff8ca0b8));
    g.drawText (eqActive ? "SSL PROPORTIONAL-Q RESPONSE (±18 dB)" : "SSL EQ BYPASSED",
                topRow.removeFromLeft (210.0f), juce::Justification::centredLeft, false);

    g.setColour (juce::Colour (0xff90aac7));
    g.drawText ("20Hz   100Hz   500Hz   2kHz   10kHz   20kHz", topRow, juce::Justification::centredRight, false);

    // 0 dB center axis
    const float midY = inner.getCentreY();
    g.setColour (juce::Colour (0x44ffffff));
    g.drawHorizontalLine (static_cast<int> (midY), inner.getX(), inner.getRight());

    const double fs = std::max (8000.0, audioProcessor.getSampleRate());
    const float hpf = audioProcessor.apvts.getRawParameterValue ("hpf_freq")->load();
    const float lpf = audioProcessor.apvts.getRawParameterValue ("lpf_freq")->load();

    const float lfG  = audioProcessor.apvts.getRawParameterValue ("lf_gain")->load();
    const float lfF  = audioProcessor.apvts.getRawParameterValue ("lf_freq")->load();
    const bool  lfB  = audioProcessor.apvts.getRawParameterValue ("lf_bell")->load() > 0.5f;

    const float lmfG = audioProcessor.apvts.getRawParameterValue ("lmf_gain")->load();
    const float lmfF = audioProcessor.apvts.getRawParameterValue ("lmf_freq")->load();
    const float lmfQ = audioProcessor.apvts.getRawParameterValue ("lmf_q")->load();

    const float hmfG = audioProcessor.apvts.getRawParameterValue ("hmf_gain")->load();
    const float hmfF = audioProcessor.apvts.getRawParameterValue ("hmf_freq")->load();
    const float hmfQ = audioProcessor.apvts.getRawParameterValue ("hmf_q")->load();

    const float hfG  = audioProcessor.apvts.getRawParameterValue ("hf_gain")->load();
    const float hfF  = audioProcessor.apvts.getRawParameterValue ("hf_freq")->load();
    const bool  hfB  = audioProcessor.apvts.getRawParameterValue ("hf_bell")->load() > 0.5f;

    juce::Path curve;
    juce::Path fillPath;
    constexpr int numPts = 72;

    for (int i = 0; i <= numPts; ++i)
    {
        const float normX = static_cast<float> (i) / static_cast<float> (numPts);
        const double freq = 20.0 * std::pow (1000.0, static_cast<double> (normX));
        const double w = 2.0 * kPiD * std::min (freq, fs * 0.48) / fs;

        double totalMagSq = 1.0;

        // 18 dB/oct HPF
        if (hpf > 20.5f)
        {
            const double r = static_cast<double> (hpf) / freq;
            const double r2 = r * r;
            totalMagSq *= 1.0 / (1.0 + r2 * r2 * r2);
        }
        // 12 dB/oct LPF
        if (lpf < 21800.0f)
        {
            const double r = freq / static_cast<double> (lpf);
            const double r2 = r * r;
            totalMagSq *= 1.0 / (1.0 + r2 * r2);
        }

        if (eqActive)
        {
            auto addPeak = [&] (double f0, double gDb, double q)
            {
                if (std::abs (gDb) < 0.02) return;
                const double A = std::pow (10.0, gDb / 40.0);
                const double w0 = 2.0 * kPiD * std::min (f0, fs * 0.48) / fs;
                const double cw = std::cos (w0);
                const double alpha = std::sin (w0) / (2.0 * std::max (0.1, q));
                const double invA0 = 1.0 / (1.0 + alpha / A);
                totalMagSq *= biquadMagSq ((1.0 + alpha * A) * invA0, (-2.0 * cw) * invA0, (1.0 - alpha * A) * invA0,
                                           (-2.0 * cw) * invA0, (1.0 - alpha / A) * invA0, w);
            };

            auto addShelf = [&] (double f0, double gDb, bool isHigh)
            {
                if (std::abs (gDb) < 0.02) return;
                const double A = std::pow (10.0, gDb / 40.0);
                const double w0 = 2.0 * kPiD * std::min (f0, fs * 0.48) / fs;
                const double cw = std::cos (w0);
                const double sw = std::sin (w0);
                const double alpha = sw / (2.0 * 0.72);
                const double twoSqrtAAlpha = 2.0 * std::sqrt (A) * alpha;

                if (! isHigh)
                {
                    const double invA0 = 1.0 / ((A + 1.0) + (A - 1.0) * cw + twoSqrtAAlpha);
                    totalMagSq *= biquadMagSq ((A * ((A + 1.0) - (A - 1.0) * cw + twoSqrtAAlpha)) * invA0,
                                               (2.0 * A * ((A - 1.0) - (A + 1.0) * cw)) * invA0,
                                               (A * ((A + 1.0) - (A - 1.0) * cw - twoSqrtAAlpha)) * invA0,
                                               (-2.0 * ((A - 1.0) + (A + 1.0) * cw)) * invA0,
                                               ((A + 1.0) + (A - 1.0) * cw - twoSqrtAAlpha) * invA0, w);
                }
                else
                {
                    const double invA0 = 1.0 / ((A + 1.0) - (A - 1.0) * cw + twoSqrtAAlpha);
                    totalMagSq *= biquadMagSq ((A * ((A + 1.0) + (A - 1.0) * cw + twoSqrtAAlpha)) * invA0,
                                               (-2.0 * A * ((A - 1.0) + (A + 1.0) * cw)) * invA0,
                                               (A * ((A + 1.0) + (A - 1.0) * cw - twoSqrtAAlpha)) * invA0,
                                               (2.0 * ((A - 1.0) - (A + 1.0) * cw)) * invA0,
                                               ((A + 1.0) - (A - 1.0) * cw - twoSqrtAAlpha) * invA0, w);
                }
            };

            if (lfB) addPeak (lfF, lfG, 0.85 + std::abs (lfG) * 0.07);
            else     addShelf (lfF, lfG, false);

            addPeak (lmfF, lmfG, lmfQ * (1.0 + std::abs (lmfG) * 0.045));
            addPeak (hmfF, hmfG, hmfQ * (1.0 + std::abs (hmfG) * 0.045));

            if (hfB) addPeak (hfF, hfG, 0.85 + std::abs (hfG) * 0.07);
            else     addShelf (hfF, hfG, true);
        }

        const float db = static_cast<float> (10.0 * std::log10 (std::max (1.0e-6, totalMagSq)));
        const float clampedDb = juce::jlimit (-18.0f, 18.0f, db);
        const float px = inner.getX() + normX * inner.getWidth();
        const float py = midY - (clampedDb / 18.0f) * (inner.getHeight() * 0.45f);

        if (i == 0)
        {
            curve.startNewSubPath (px, py);
            fillPath.startNewSubPath (px, midY);
            fillPath.lineTo (px, py);
        }
        else
        {
            curve.lineTo (px, py);
            fillPath.lineTo (px, py);
        }
    }

    fillPath.lineTo (inner.getRight(), midY);
    fillPath.closeSubPath();

    const juce::Colour curveCol = eqActive ? colY2KAqua : juce::Colour (0xff7890aa);
    g.setColour (curveCol.withAlpha (0.22f));
    g.fillPath (fillPath);

    g.setColour (curveCol.brighter (0.35f));
    g.strokePath (curve, juce::PathStrokeType (1.8f));
}

// ============================================================================
// 4. Exact VCA Gain Reduction Display (-X.X dB + Plasma Bar + Peak Hold)
// ============================================================================
void UPCSSLStripAudioProcessorEditor::drawGainReductionMeter (juce::Graphics& g, juce::Rectangle<float> bounds,
                                                              float grDb, float grPeak, float threshDb,
                                                              float ratioVal, bool dynActive)
{
    drawY2KVisorFrame (g, bounds, dynActive ? colY2KMagenta : juce::Colour (0xff5a6d82), true);
    auto inner = bounds.reduced (6.0f, 4.0f);

    auto topRow = inner.removeFromTop (14.0f);
    g.setFont (juce::FontOptions (8.5f, juce::Font::bold));
    g.setColour (dynActive ? colY2KMagenta.brighter (0.35f) : juce::Colour (0xff8ca0b8));
    g.drawText (dynActive ? "GAIN REDUCTION" : "DYN BYPASSED", topRow.removeFromLeft (92.0f), juce::Justification::centredLeft, false);

    // Exact -X.X dB Readout
    const juce::String grText = (grDb < 0.05f) ? "0.0 dB" : ("-" + juce::String (grDb, 1) + " dB");
    g.setFont (juce::FontOptions (11.0f, juce::Font::bold));
    g.setColour (grDb > 0.1f ? colY2KMagenta.brighter (0.45f) : juce::Colour (0xffe8f4ff));
    g.drawText (grText, topRow, juce::Justification::centredRight, false);

    inner.removeFromTop (3.0f);
    auto barRect = inner.removeFromTop (11.0f);
    g.setColour (juce::Colour (0xff050a10));
    g.fillRoundedRectangle (barRect, 3.0f);

    // SSL GR sweeps right-to-left (0 dB on right -> -20 dB on left)
    const float normGr = juce::jlimit (0.0f, 1.0f, grDb / 20.0f);
    if (normGr > 0.004f)
    {
        const float w = barRect.getWidth() * normGr;
        auto fill = juce::Rectangle<float> (barRect.getRight() - w, barRect.getY(), w, barRect.getHeight());
        g.setGradientFill (juce::ColourGradient (colY2KMagenta, fill.getRight(), fill.getY(),
                                                 colY2KCyan, fill.getX(), fill.getY(), false));
        g.fillRoundedRectangle (fill, 3.0f);
    }

    // Peak-hold crystal
    const float pkNorm = juce::jlimit (0.0f, 1.0f, grPeak / 20.0f);
    if (pkNorm > 0.01f)
    {
        const float px = barRect.getRight() - barRect.getWidth() * pkNorm;
        g.setColour (juce::Colours::white);
        g.fillRect (px - 1.0f, barRect.getY(), 2.0f, barRect.getHeight());
    }

    // Scale Ticks (-20, -15, -10, -6, -3, 0 dB) + Ratio/Thresh Summary
    inner.removeFromTop (2.0f);
    g.setFont (juce::FontOptions (7.8f, juce::Font::bold));
    g.setColour (juce::Colour (0xff90aac7));
    g.drawText ("-20    -15    -10     -6     -3      0dB", inner.removeFromTop (10.0f), juce::Justification::centred, false);

    g.setColour (juce::Colour (0xffb8d0e8));
    const juce::String summary = "THR " + juce::String (threshDb, 1) + "dB  |  " + juce::String (ratioVal, 1) + ":1";
    g.drawText (summary, inner, juce::Justification::centred, false);
}

// ============================================================================
// 5. Exact Stochastic Dual Mono (SDM) Drift Telemetry
// ============================================================================
void UPCSSLStripAudioProcessorEditor::drawStochasticTelemetry (juce::Graphics& g, juce::Rectangle<float> bounds,
                                                               float dDbL, float dDbR, float usL, float usR,
                                                               float amountPct)
{
    drawY2KVisorFrame (g, bounds, colY2KAmber, true);
    auto inner = bounds.reduced (6.0f, 4.0f);

    auto topRow = inner.removeFromTop (13.0f);
    g.setFont (juce::FontOptions (8.5f, juce::Font::bold));
    g.setColour (colY2KAmber.brighter (0.35f));
    g.drawText ("SDM ANALOG DRIFT", topRow.removeFromLeft (104.0f), juce::Justification::centredLeft, false);

    const float deltaUs = std::abs (usL - usR);
    g.setColour (juce::Colour (0xffe8f4ff));
    g.drawText ("Δt " + juce::String (deltaUs, 2) + " µs", topRow, juce::Justification::centredRight, false);

    inner.removeFromTop (2.0f);

    // Exact L & R dB Drift Readouts
    auto midRow = inner.removeFromTop (12.0f);
    g.setFont (juce::FontOptions (8.0f, juce::Font::bold));
    g.setColour (colY2KAmber.brighter (0.25f));
    g.drawText ("L: " + juce::String (dDbL >= 0.0f ? "+" : "") + juce::String (dDbL, 2) + " dB",
                midRow.removeFromLeft (midRow.getWidth() * 0.5f), juce::Justification::centredLeft, false);
    g.setColour (colY2KCyan.brighter (0.25f));
    g.drawText ("R: " + juce::String (dDbR >= 0.0f ? "+" : "") + juce::String (dDbR, 2) + " dB",
                midRow, juce::Justification::centredRight, false);

    // Bipolar Center-Zero L vs R Drift Bars
    inner.removeFromTop (2.0f);
    const float cx = inner.getCentreX();
    const float halfW = inner.getWidth() * 0.46f;
    g.setColour (juce::Colour (0x55ffffff));
    g.drawVerticalLine (static_cast<int> (cx), inner.getY(), inner.getBottom());

    const float barL = juce::jlimit (-halfW, halfW, dDbL * 190.0f);
    const float barR = juce::jlimit (-halfW, halfW, dDbR * 190.0f);

    if (amountPct > 0.5f)
    {
        g.setColour (colY2KAmber);
        g.fillRoundedRectangle (std::min (cx, cx + barL), inner.getY() + 1.0f, std::max (2.5f, std::abs (barL)), 4.5f, 2.0f);
        g.setColour (colY2KCyan);
        g.fillRoundedRectangle (std::min (cx, cx + barR), inner.getY() + 7.5f, std::max (2.5f, std::abs (barR)), 4.5f, 2.0f);
    }
}

// ============================================================================
// Main Paint & Layout
// ============================================================================
void UPCSSLStripAudioProcessorEditor::paint (juce::Graphics& g)
{
    auto full = getLocalBounds().toFloat();

    // 1. Cyber-Slate & Brushed Titanium SSL Chassis
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xff232f3e), 0.0f, 0.0f,
                                             juce::Colour (0xff121923), 0.0f, full.getBottom(), false));
    g.fillAll();

    // Subtle Animated Y2K Metallic Light Sheen
    const float sheenX = std::fmod (animPhase * 0.14f, 1.4f) * full.getWidth() - full.getWidth() * 0.2f;
    g.setGradientFill (juce::ColourGradient (colY2KCyan.withAlpha (0.045f), sheenX, 0.0f,
                                             colY2KCyan.withAlpha (0.0f), sheenX + full.getWidth() * 0.28f, 0.0f, false));
    g.fillRect (full);

    // Outer Chrome Bezel & Corner Hex Screws
    g.setColour (juce::Colour (0x889cb8d6));
    g.drawRect (full.reduced (1.0f), 1.5f);
    drawHexScrew (g, 11.0f, 11.0f, 4.2f);
    drawHexScrew (g, full.getRight() - 11.0f, 11.0f, 4.2f);
    drawHexScrew (g, 11.0f, full.getBottom() - 11.0f, 4.2f);
    drawHexScrew (g, full.getRight() - 11.0f, full.getBottom() - 11.0f, 4.2f);

    // 2. Animated Y2K Smoked-Glass Top Console Header Visor
    auto topBar = getLocalBounds().reduced (22, 8).removeFromTop (36).toFloat();
    drawY2KVisorFrame (g, topBar, colY2KCyan, true);

    // Floating Y2K Glass Bokeh Motes inside Header Visor
    const float energy = juce::jlimit (0.0f, 1.0f, (uiOutL + uiOutR) * 1.4f);
    {
        juce::Graphics::ScopedSaveState state (g);
        g.reduceClipRegion (topBar.reduced (2.0f).toNearestInt());
        for (const auto& m : bokehMotes)
        {
            const float bx = topBar.getX() + std::fmod (m.x + animPhase * m.speed, 1.0f) * topBar.getWidth();
            const float by = topBar.getY() + (0.5f + 0.36f * std::sin (animPhase * 1.8f + m.phase)) * topBar.getHeight();
            const juce::Colour c = m.isCyan ? colY2KCyan : colY2KAqua;
            g.setColour (c.withAlpha (0.12f + energy * 0.22f));
            g.fillEllipse (bx - m.r, by - m.r, m.r * 2.0f, m.r * 2.0f);
            g.setColour (juce::Colours::white.withAlpha (0.25f));
            g.drawEllipse (bx - m.r, by - m.r, m.r * 2.0f, m.r * 2.0f, 0.8f);
        }
    }

    // Audio-Reactive Y2K Core Orb in Header
    const float orbX = topBar.getX() + 22.0f;
    const float orbY = topBar.getCentreY();
    const float orbR = 7.5f + energy * 2.5f;
    g.setColour (colY2KCyan.withAlpha (0.28f + energy * 0.35f));
    g.fillEllipse (orbX - orbR - 3.0f, orbY - orbR - 3.0f, (orbR + 3.0f) * 2.0f, (orbR + 3.0f) * 2.0f);
    g.setGradientFill (juce::ColourGradient (juce::Colours::white, orbX - 2.0f, orbY - 2.0f,
                                             colY2KAqua, orbX + orbR, orbY + orbR, true));
    g.fillEllipse (orbX - orbR, orbY - orbR, orbR * 2.0f, orbR * 2.0f);

    g.setFont (juce::FontOptions (15.5f, juce::Font::bold));
    g.setColour (juce::Colour (0xfff4faff));
    g.drawText ("UP-C SSL CHANNEL STRIP", topBar.withTrimmedLeft (38.0f), juce::Justification::centredLeft, false);

    g.setFont (juce::FontOptions (10.0f, juce::Font::bold));
    g.setColour (colY2KCyan.brighter (0.25f));
    g.drawText ("Y2K CYBER-CONSOLE EDITION  •  4000E/G TOPOLOGY  •  SDM ENGINE",
                topBar.withTrimmedRight (14.0f), juce::Justification::centredRight, false);

    // 3. Module Bays
    drawModuleBay (g, bayInput,   "01", "INPUT / SATURATION", colY2KAmber);
    drawModuleBay (g, bayFilters, "02", "FILTERS",            colY2KCyan);
    drawModuleBay (g, bayEQ,      "03", "SSL 4-BAND EQ",      colSSLGreen);
    drawModuleBay (g, bayDyn,     "04", "VCA DYNAMICS",       colY2KMagenta);
    drawModuleBay (g, bayMaster,  "05", "STOCH / MASTER I/O", colY2KAqua);

    // 4. Exact Telemetry Displays inside Module Bays
    const float drivePct = audioProcessor.apvts.getRawParameterValue ("sat_drive")->load();
    const int   satMode  = static_cast<int> (audioProcessor.apvts.getRawParameterValue ("sat_mode")->load());
    drawSaturationTelemetry (g, visSatRect.toFloat(), uiSatEnv, drivePct, satMode);

    drawEQCurveVisor (g, visEqCurveRect.toFloat());

    const float threshDb = audioProcessor.apvts.getRawParameterValue ("comp_thresh")->load();
    const float ratioVal = audioProcessor.apvts.getRawParameterValue ("comp_ratio")->load();
    const bool  dynIn    = audioProcessor.apvts.getRawParameterValue ("dyn_in")->load() > 0.5f;
    drawGainReductionMeter (g, visGrRect.toFloat(), uiGrDb, pkGrDb, threshDb, ratioVal, dynIn);

    const float stochPct = audioProcessor.apvts.getRawParameterValue ("stoch_amt")->load();
    drawStochasticTelemetry (g, visStochRect.toFloat(), uiStochDbL, uiStochDbR, uiStochUsL, uiStochUsR, stochPct);

    // Split visIoRect into exact IN dBFS and OUT dBFS meters
    auto ioBounds = visIoRect.toFloat();
    const float ioHalfW = (ioBounds.getWidth() - 6.0f) * 0.5f;
    drawStereoDbfsMeter (g, ioBounds.withWidth (ioHalfW), "IN LEVEL", uiInL, uiInR, pkInL, pkInR, colY2KCyan);
    drawStereoDbfsMeter (g, ioBounds.withX (ioBounds.getX() + ioHalfW + 6.0f).withWidth (ioHalfW),
                         "OUT LEVEL", uiOutL, uiOutR, pkOutL, pkOutR, colY2KAqua);
}

void UPCSSLStripAudioProcessorEditor::resized()
{
    auto area = getLocalBounds().reduced (16, 50);
    const int gap = 8;
    const int totalW = area.getWidth();

    const int wIn     = static_cast<int> (totalW * 0.14f);
    const int wFilt   = static_cast<int> (totalW * 0.10f);
    const int wEQ     = static_cast<int> (totalW * 0.35f);
    const int wDyn    = static_cast<int> (totalW * 0.19f);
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

    // 1. BAY 01: INPUT / SATURATION + EXACT SAT TELEMETRY VISOR
    {
        auto b = bayInput.reduced (7, 26);
        visSatRect = b.removeFromTop (52);
        b.removeFromTop (6);

        auto botBtns = b.removeFromBottom (52);
        satModeBtn.setBounds (botBtns.removeFromTop (24).reduced (4, 0));
        botBtns.removeFromTop (4);
        phaseBtn.setBounds (botBtns.removeFromTop (24).reduced (4, 0));

        const int rowH = (b.getHeight() - 4) / 2;
        inTrimKnob.setBounds (b.removeFromTop (rowH));
        satDriveKnob.setBounds (b);
    }

    // 2. BAY 02: FILTERS
    {
        auto b = bayFilters.reduced (6, 26);
        const int rowH = (b.getHeight() - 24) / 2;
        hpfKnob.setBounds (b.removeFromTop (rowH));
        b.removeFromTop (14);
        lpfKnob.setBounds (b.removeFromTop (rowH));
    }

    // 3. BAY 03: SSL 4-BAND EQ + LIVE ANIMATED EQ CURVE VISOR
    {
        auto b = bayEQ.reduced (7, 26);
        visEqCurveRect = b.removeFromTop (58);
        b.removeFromTop (6);

        auto botRow = b.removeFromBottom (25);
        eqInBtn.setBounds (botRow.withSizeKeepingCentre (104, 22));

        const int colW = b.getWidth() / 4;
        const int rowH = (b.getHeight() - 4) / 3;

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

    // 4. BAY 04: VCA DYNAMICS + EXACT GAIN REDUCTION METER
    {
        auto b = bayDyn.reduced (7, 26);
        visGrRect = b.removeFromTop (58);
        b.removeFromTop (6);

        auto botRow = b.removeFromBottom (52);
        compFastBtn.setBounds (botRow.removeFromTop (24).reduced (8, 0));
        botRow.removeFromTop (4);
        dynInBtn.setBounds (botRow.removeFromTop (24).reduced (8, 0));

        const int halfW = b.getWidth() / 2;
        const int rowH  = b.getHeight() / 2;
        auto topRow = b.removeFromTop (rowH);
        compThreshKnob.setBounds (topRow.removeFromLeft (halfW));
        compRatioKnob.setBounds  (topRow);
        compRelKnob.setBounds    (b.withSizeKeepingCentre (halfW + 14, rowH));
    }

    // 5. BAY 05: STOCHASTIC TELEMETRY + IN/OUT dBFS METERS + KNOBS
    {
        auto b = bayMaster.reduced (7, 26);
        visIoRect = b.removeFromTop (58);
        b.removeFromTop (6);

        visStochRect = b.removeFromTop (50);
        b.removeFromTop (6);

        auto botRow = b.removeFromBottom (28);
        bypassBtn.setBounds (botRow.withSizeKeepingCentre (104, 24));

        const int halfW = b.getWidth() / 2;
        stochKnob.setBounds   (b.removeFromLeft (halfW));
        outTrimKnob.setBounds (b);
    }
}
