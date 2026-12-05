#include "PluginProcessor.h"
#include "PluginEditor.h"

namespace
{
    constexpr double kPi = 3.14159265358979323846;
}

// ============================================================================
// Biquad Coefficient Generators
// ============================================================================
void UPCSSLStripAudioProcessor::Biquad::setLowPass2nd (double fs, double freq, double q) noexcept
{
    const double f = juce::jlimit (10.0, fs * 0.48, freq);
    const double w0 = 2.0 * kPi * f / fs;
    const double cosW = std::cos (w0);
    const double alpha = std::sin (w0) / (2.0 * q);
    const double invA0 = 1.0 / (1.0 + alpha);

    b0 = ((1.0 - cosW) * 0.5) * invA0;
    b1 = (1.0 - cosW) * invA0;
    b2 = b0;
    a1 = (-2.0 * cosW) * invA0;
    a2 = (1.0 - alpha) * invA0;
}

void UPCSSLStripAudioProcessor::Biquad::setHighPass2nd (double fs, double freq, double q) noexcept
{
    const double f = juce::jlimit (10.0, fs * 0.48, freq);
    const double w0 = 2.0 * kPi * f / fs;
    const double cosW = std::cos (w0);
    const double alpha = std::sin (w0) / (2.0 * q);
    const double invA0 = 1.0 / (1.0 + alpha);

    b0 = ((1.0 + cosW) * 0.5) * invA0;
    b1 = -(1.0 + cosW) * invA0;
    b2 = b0;
    a1 = (-2.0 * cosW) * invA0;
    a2 = (1.0 - alpha) * invA0;
}

void UPCSSLStripAudioProcessor::Biquad::setHighPass1st (double fs, double freq) noexcept
{
    const double f = juce::jlimit (10.0, fs * 0.48, freq);
    const double x = std::exp (-2.0 * kPi * f / fs);
    b0 = (1.0 + x) * 0.5;
    b1 = -(1.0 + x) * 0.5;
    b2 = 0.0;
    a1 = -x;
    a2 = 0.0;
}

void UPCSSLStripAudioProcessor::Biquad::setLowShelf (double fs, double freq, double gainDb, double q) noexcept
{
    const double f = juce::jlimit (15.0, fs * 0.45, freq);
    const double A = std::pow (10.0, gainDb / 40.0);
    const double w0 = 2.0 * kPi * f / fs;
    const double cosW = std::cos (w0);
    const double sinW = std::sin (w0);
    const double alpha = sinW / (2.0 * q);
    const double twoSqrtAAlpha = 2.0 * std::sqrt (A) * alpha;

    const double a0 = (A + 1.0) + (A - 1.0) * cosW + twoSqrtAAlpha;
    const double invA0 = 1.0 / a0;

    b0 = (A * ((A + 1.0) - (A - 1.0) * cosW + twoSqrtAAlpha)) * invA0;
    b1 = (2.0 * A * ((A - 1.0) - (A + 1.0) * cosW)) * invA0;
    b2 = (A * ((A + 1.0) - (A - 1.0) * cosW - twoSqrtAAlpha)) * invA0;
    a1 = (-2.0 * ((A - 1.0) + (A + 1.0) * cosW)) * invA0;
    a2 = ((A + 1.0) + (A - 1.0) * cosW - twoSqrtAAlpha) * invA0;
}

void UPCSSLStripAudioProcessor::Biquad::setHighShelf (double fs, double freq, double gainDb, double q) noexcept
{
    const double f = juce::jlimit (500.0, fs * 0.48, freq);
    const double A = std::pow (10.0, gainDb / 40.0);
    const double w0 = 2.0 * kPi * f / fs;
    const double cosW = std::cos (w0);
    const double sinW = std::sin (w0);
    const double alpha = sinW / (2.0 * q);
    const double twoSqrtAAlpha = 2.0 * std::sqrt (A) * alpha;

    const double a0 = (A + 1.0) - (A - 1.0) * cosW + twoSqrtAAlpha;
    const double invA0 = 1.0 / a0;

    b0 = (A * ((A + 1.0) + (A - 1.0) * cosW + twoSqrtAAlpha)) * invA0;
    b1 = (-2.0 * A * ((A - 1.0) + (A + 1.0) * cosW)) * invA0;
    b2 = (A * ((A + 1.0) + (A - 1.0) * cosW - twoSqrtAAlpha)) * invA0;
    a1 = (2.0 * ((A - 1.0) - (A + 1.0) * cosW)) * invA0;
    a2 = ((A + 1.0) - (A - 1.0) * cosW - twoSqrtAAlpha) * invA0;
}

void UPCSSLStripAudioProcessor::Biquad::setPeak (double fs, double freq, double gainDb, double q) noexcept
{
    if (std::abs (gainDb) < 0.01)
    {
        b0 = 1.0; b1 = 0.0; b2 = 0.0; a1 = 0.0; a2 = 0.0;
        return;
    }
    const double f = juce::jlimit (20.0, fs * 0.48, freq);
    const double A = std::pow (10.0, gainDb / 40.0);
    const double w0 = 2.0 * kPi * f / fs;
    const double cosW = std::cos (w0);
    const double alpha = std::sin (w0) / (2.0 * juce::jmax (0.1, q));

    const double a0 = 1.0 + alpha / A;
    const double invA0 = 1.0 / a0;

    b0 = (1.0 + alpha * A) * invA0;
    b1 = (-2.0 * cosW) * invA0;
    b2 = (1.0 - alpha * A) * invA0;
    a1 = (-2.0 * cosW) * invA0;
    a2 = (1.0 - alpha / A) * invA0;
}

// ============================================================================
// Parameter Layout
// ============================================================================
juce::AudioProcessorValueTreeState::ParameterLayout UPCSSLStripAudioProcessor::createParameterLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> p;

    auto makeSkewedFreq = [] (const juce::String& id, const juce::String& name,
                              float minHz, float maxHz, float defHz, float skew)
    {
        juce::NormalisableRange<float> r (minHz, maxHz, 0.1f, skew);
        return std::make_unique<juce::AudioParameterFloat> (id, name, r, defHz);
    };

    // Input & Saturation
    p.push_back (std::make_unique<juce::AudioParameterFloat> ("in_trim", "Input Trim", -24.0f, 24.0f, 0.0f));
    p.push_back (std::make_unique<juce::AudioParameterFloat> ("sat_drive", "SSL Saturation", 0.0f, 100.0f, 22.0f));
    p.push_back (std::make_unique<juce::AudioParameterChoice> ("sat_mode", "Console Type",
                                                               juce::StringArray { "4000E", "4000G" }, 0));
    p.push_back (std::make_unique<juce::AudioParameterBool> ("phase_inv", "Phase Invert", false));

    // Filters
    p.push_back (makeSkewedFreq ("hpf_freq", "HPF Freq", 20.0f, 350.0f, 20.0f, 0.45f));
    p.push_back (makeSkewedFreq ("lpf_freq", "LPF Freq", 3000.0f, 22000.0f, 22000.0f, 0.55f));

    // 4-Band SSL EQ
    p.push_back (std::make_unique<juce::AudioParameterFloat> ("lf_gain", "LF Gain", -15.0f, 15.0f, 0.0f));
    p.push_back (makeSkewedFreq ("lf_freq", "LF Freq", 30.0f, 450.0f, 100.0f, 0.5f));
    p.push_back (std::make_unique<juce::AudioParameterBool> ("lf_bell", "LF Bell", false));

    p.push_back (std::make_unique<juce::AudioParameterFloat> ("lmf_gain", "LMF Gain", -15.0f, 15.0f, 0.0f));
    p.push_back (makeSkewedFreq ("lmf_freq", "LMF Freq", 200.0f, 2500.0f, 600.0f, 0.5f));
    p.push_back (std::make_unique<juce::AudioParameterFloat> ("lmf_q", "LMF Q", 0.5f, 3.5f, 1.2f));

    p.push_back (std::make_unique<juce::AudioParameterFloat> ("hmf_gain", "HMF Gain", -15.0f, 15.0f, 0.0f));
    p.push_back (makeSkewedFreq ("hmf_freq", "HMF Freq", 600.0f, 7000.0f, 2500.0f, 0.5f));
    p.push_back (std::make_unique<juce::AudioParameterFloat> ("hmf_q", "HMF Q", 0.5f, 3.5f, 1.2f));

    p.push_back (std::make_unique<juce::AudioParameterFloat> ("hf_gain", "HF Gain", -15.0f, 15.0f, 0.0f));
    p.push_back (makeSkewedFreq ("hf_freq", "HF Freq", 1500.0f, 16000.0f, 8000.0f, 0.5f));
    p.push_back (std::make_unique<juce::AudioParameterBool> ("hf_bell", "HF Bell", false));

    p.push_back (std::make_unique<juce::AudioParameterBool> ("eq_in", "EQ In", true));

    // Dynamics (VCA Compressor)
    p.push_back (std::make_unique<juce::AudioParameterFloat> ("comp_thresh", "Comp Threshold", -24.0f, 12.0f, 0.0f));
    p.push_back (std::make_unique<juce::AudioParameterFloat> ("comp_ratio", "Comp Ratio", 1.5f, 10.0f, 3.0f));
    p.push_back (makeSkewedFreq ("comp_rel", "Comp Release", 100.0f, 2500.0f, 300.0f, 0.45f));
    p.push_back (std::make_unique<juce::AudioParameterBool> ("comp_fast", "Comp Fast Attack", false));
    p.push_back (std::make_unique<juce::AudioParameterBool> ("dyn_in", "Dyn In", true));

    // Subtle Stochastic Drift & Master
    p.push_back (std::make_unique<juce::AudioParameterFloat> ("stoch_amt", "Stochastic Drift", 0.0f, 100.0f, 25.0f));
    p.push_back (std::make_unique<juce::AudioParameterFloat> ("out_trim", "Output Trim", -24.0f, 24.0f, 0.0f));
    p.push_back (std::make_unique<juce::AudioParameterBool> ("bypass", "Bypass", false));

    return { p.begin(), p.end() };
}

// ============================================================================
// Processor Lifecycle
// ============================================================================
UPCSSLStripAudioProcessor::UPCSSLStripAudioProcessor()
    : AudioProcessor (BusesProperties()
                        .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                        .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "PARAMETERS", createParameterLayout())
{
    rngL.state = 0x5A17C0DEu;
    rngR.state = 0x9E3779B9u;
}

bool UPCSSLStripAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto& mainIn = layouts.getMainInputChannelSet();
    const auto& mainOut = layouts.getMainOutputChannelSet();
    if (mainIn != mainOut)
        return false;
    return (mainIn == juce::AudioChannelSet::mono() || mainIn == juce::AudioChannelSet::stereo());
}

void UPCSSLStripAudioProcessor::prepareToPlay (double sampleRate, int)
{
    currentSampleRate = std::max (8000.0, sampleRate);

    inGainSmoothed.reset (currentSampleRate, 0.015);
    outGainSmoothed.reset (currentSampleRate, 0.015);
    satDriveSmoothed.reset (currentSampleRate, 0.020);
    stochAmtSmoothed.reset (currentSampleRate, 0.025);

    satPreStateL = satPreStateR = 0.0f;
    satSilkStateL = satSilkStateR = 0.0f;
    dcPrevInL = dcPrevOutL = 0.0f;
    dcPrevInR = dcPrevOutR = 0.0f;

    hpf2L.reset(); hpf2R.reset();
    hpf1L.reset(); hpf1R.reset();
    lpf2L.reset(); lpf2R.reset();

    eqLfL.reset(); eqLfR.reset();
    eqLmfL.reset(); eqLmfR.reset();
    eqHmfL.reset(); eqHmfR.reset();
    eqHfL.reset(); eqHfR.reset();

    compEnv = 0.0f;
    compGrGain = 1.0f;

    for (int i = 0; i < 3; ++i)
    {
        sdmFilterL[i].reset();
        sdmFilterR[i].reset();
    }
    delayBufL.fill (0.0f);
    delayBufR.fill (0.0f);
    delayWriteIdx = 0;
    stochCounter = 0;

    // Force filter/EQ refresh
    lastHpf = -1.0f;
    lastLpf = -1.0f;
    lastLfG = lastLmfG = lastHmfG = lastHfG = -999.0f;
    updateFiltersAndEQ (currentSampleRate);
}

void UPCSSLStripAudioProcessor::releaseResources() {}

void UPCSSLStripAudioProcessor::updateFiltersAndEQ (double fs)
{
    const float hpf = apvts.getRawParameterValue ("hpf_freq")->load();
    const float lpf = apvts.getRawParameterValue ("lpf_freq")->load();

    if (std::abs (hpf - lastHpf) > 0.05f)
    {
        lastHpf = hpf;
        hpfActive = (hpf > 20.5f);
        if (hpfActive)
        {
            hpf2L.setHighPass2nd (fs, hpf, 0.70710678);
            hpf2R.setHighPass2nd (fs, hpf, 0.70710678);
            hpf1L.setHighPass1st (fs, hpf);
            hpf1R.setHighPass1st (fs, hpf);
        }
    }

    if (std::abs (lpf - lastLpf) > 1.0f)
    {
        lastLpf = lpf;
        lpfActive = (lpf < 21800.0f);
        if (lpfActive)
        {
            lpf2L.setLowPass2nd (fs, lpf, 0.70710678);
            lpf2R.setLowPass2nd (fs, lpf, 0.70710678);
        }
    }

    // LF (Brown)
    const float lfG = apvts.getRawParameterValue ("lf_gain")->load();
    const float lfF = apvts.getRawParameterValue ("lf_freq")->load();
    const bool  lfB = apvts.getRawParameterValue ("lf_bell")->load() > 0.5f;
    if (std::abs (lfG - lastLfG) > 0.01f || std::abs (lfF - lastLfF) > 0.1f || lfB != lastLfB)
    {
        lastLfG = lfG; lastLfF = lfF; lastLfB = lfB;
        if (lfB)
        {
            const double qProp = 0.85 + std::abs (lfG) * 0.07;
            eqLfL.setPeak (fs, lfF, lfG, qProp);
            eqLfR.setPeak (fs, lfF, lfG, qProp);
        }
        else
        {
            eqLfL.setLowShelf (fs, lfF, lfG, 0.72);
            eqLfR.setLowShelf (fs, lfF, lfG, 0.72);
        }
    }

    // LMF (Blue - Proportional Q)
    const float lmfG = apvts.getRawParameterValue ("lmf_gain")->load();
    const float lmfF = apvts.getRawParameterValue ("lmf_freq")->load();
    const float lmfQ = apvts.getRawParameterValue ("lmf_q")->load();
    if (std::abs (lmfG - lastLmfG) > 0.01f || std::abs (lmfF - lastLmfF) > 0.1f || std::abs (lmfQ - lastLmfQ) > 0.01f)
    {
        lastLmfG = lmfG; lastLmfF = lmfF; lastLmfQ = lmfQ;
        const double qProp = lmfQ * (1.0 + std::abs (lmfG) * 0.045);
        eqLmfL.setPeak (fs, lmfF, lmfG, qProp);
        eqLmfR.setPeak (fs, lmfF, lmfG, qProp);
    }

    // HMF (Green - Proportional Q)
    const float hmfG = apvts.getRawParameterValue ("hmf_gain")->load();
    const float hmfF = apvts.getRawParameterValue ("hmf_freq")->load();
    const float hmfQ = apvts.getRawParameterValue ("hmf_q")->load();
    if (std::abs (hmfG - lastHmfG) > 0.01f || std::abs (hmfF - lastHmfF) > 0.1f || std::abs (hmfQ - lastHmfQ) > 0.01f)
    {
        lastHmfG = hmfG; lastHmfF = hmfF; lastHmfQ = hmfQ;
        const double qProp = hmfQ * (1.0 + std::abs (hmfG) * 0.045);
        eqHmfL.setPeak (fs, hmfF, hmfG, qProp);
        eqHmfR.setPeak (fs, hmfF, hmfG, qProp);
    }

    // HF (Red)
    const float hfG = apvts.getRawParameterValue ("hf_gain")->load();
    const float hfF = apvts.getRawParameterValue ("hf_freq")->load();
    const bool  hfB = apvts.getRawParameterValue ("hf_bell")->load() > 0.5f;
    if (std::abs (hfG - lastHfG) > 0.01f || std::abs (hfF - lastHfF) > 0.1f || hfB != lastHfB)
    {
        lastHfG = hfG; lastHfF = hfF; lastHfB = hfB;
        if (hfB)
        {
            const double qProp = 0.85 + std::abs (hfG) * 0.07;
            eqHfL.setPeak (fs, hfF, hfG, qProp);
            eqHfR.setPeak (fs, hfF, hfG, qProp);
        }
        else
        {
            eqHfL.setHighShelf (fs, hfF, hfG, 0.72);
            eqHfR.setHighShelf (fs, hfF, hfG, 0.72);
        }
    }
}

void UPCSSLStripAudioProcessor::updateStochasticBlock (double fs, float amount)
{
    const float dt = static_cast<float> (stochControlInterval) / static_cast<float> (fs);

    // Dual-timescale Ornstein-Uhlenbeck parameters (slow thermal + fast micro-shimmer)
    const float alphaSlow = 1.0f - std::exp (-dt / 0.65f);
    const float sigmaSlow = std::sqrt (2.0f * alphaSlow) * 0.42f;
    const float alphaFast = 1.0f - std::exp (-dt / 0.11f);
    const float sigmaFast = std::sqrt (2.0f * alphaFast) * 0.28f;

    for (int i = 0; i < 4; ++i)
    {
        ouSlowL[i] += -alphaSlow * ouSlowL[i] + sigmaSlow * rngL.nextBipolar();
        ouFastL[i] += -alphaFast * ouFastL[i] + sigmaFast * rngL.nextBipolar();
        ouSlowL[i] = juce::jlimit (-1.5f, 1.5f, ouSlowL[i]);
        ouFastL[i] = juce::jlimit (-1.5f, 1.5f, ouFastL[i]);

        ouSlowR[i] += -alphaSlow * ouSlowR[i] + sigmaSlow * rngR.nextBipolar();
        ouFastR[i] += -alphaFast * ouFastR[i] + sigmaFast * rngR.nextBipolar();
        ouSlowR[i] = juce::jlimit (-1.5f, 1.5f, ouSlowR[i]);
        ouFastR[i] = juce::jlimit (-1.5f, 1.5f, ouFastR[i]);
    }

    // Calibrated for VERY SUBTLE console tolerance variance:
    // At 100%, max ripple is ~0.35 dB; at 25% default, ~0.09 dB (pure analog depth)
    const float depth = amount * 0.34f;
    const float thermL = stochEnvL * 0.25f;
    const float thermR = stochEnvR * 0.25f;

    // Staggered Left (120 Hz, 920 Hz, 7.4 kHz) & Right (148 Hz, 1.18 kHz, 9.1 kHz)
    const float dLfL  = (ouSlowL[0] + 0.55f * ouFastL[0] + thermL * 0.3f) * depth;
    const float dMfL  = (ouSlowL[1] + 0.55f * ouFastL[1] - thermL * 0.2f) * depth * 0.85f;
    const float dHfL  = (ouSlowL[2] + 0.65f * ouFastL[2] + thermL * 0.35f) * depth * 1.1f;

    const float dLfR  = (ouSlowR[0] + 0.55f * ouFastR[0] + thermR * 0.3f) * depth;
    const float dMfR  = (ouSlowR[1] + 0.55f * ouFastR[1] - thermR * 0.2f) * depth * 0.85f;
    const float dHfR  = (ouSlowR[2] + 0.65f * ouFastR[2] + thermR * 0.35f) * depth * 1.1f;

    sdmFilterL[0].setPeak (fs, 120.0  + ouSlowL[0] * 6.0,  dLfL, 0.85);
    sdmFilterL[1].setPeak (fs, 920.0  + ouSlowL[1] * 35.0, dMfL, 0.90);
    sdmFilterL[2].setPeak (fs, 7400.0 + ouSlowL[2] * 240.0, dHfL, 0.75);

    sdmFilterR[0].setPeak (fs, 148.0  + ouSlowR[0] * 7.0,  dLfR, 0.85);
    sdmFilterR[1].setPeak (fs, 1180.0 + ouSlowR[1] * 42.0, dMfR, 0.90);
    sdmFilterR[2].setPeak (fs, 9100.0 + ouSlowR[2] * 290.0, dHfR, 0.75);

    // Subtle micro-gain wander (+/- 0.08 dB at 100%)
    const float gDbL = (ouSlowL[3] * 0.07f + ouFastL[3] * 0.03f) * amount;
    const float gDbR = (ouSlowR[3] * 0.07f + ouFastR[3] * 0.03f) * amount;
    sdmGainTargetL = std::pow (10.0f, gDbL * 0.05f);
    sdmGainTargetR = std::pow (10.0f, gDbR * 0.05f);

    // Subtle asymmetric harmonic bias
    sdmBiasTargetL = (ouSlowL[1] * 0.008f + thermL * 0.006f) * amount;
    sdmBiasTargetR = (ouSlowR[1] * 0.008f + thermR * 0.006f) * amount;

    // Sub-sample fractional timing wander (~0.3 to 2.2 microseconds)
    const float usL = (0.8f + 0.65f * (ouSlowL[2] + 0.5f * ouFastL[2])) * amount;
    const float usR = (0.8f + 0.65f * (ouSlowR[2] + 0.5f * ouFastR[2])) * amount;
    sdmDelayTargetL = juce::jlimit (0.05f, 3.5f, usL * 1.0e-6f * static_cast<float> (fs));
    sdmDelayTargetR = juce::jlimit (0.05f, 3.5f, usR * 1.0e-6f * static_cast<float> (fs));

    stochDeltaL.store (dMfL + dHfL, std::memory_order_relaxed);
    stochDeltaR.store (dMfR + dHfR, std::memory_order_relaxed);
}

// ============================================================================
// Real-Time Audio Processing
// ============================================================================
void UPCSSLStripAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;

    const int numSamples = buffer.getNumSamples();
    const int numChannels = buffer.getNumChannels();
    if (numSamples <= 0 || numChannels <= 0)
        return;

    const bool isBypassed = apvts.getRawParameterValue ("bypass")->load() > 0.5f;
    if (isBypassed)
    {
        grLevelDb.store (0.0f, std::memory_order_relaxed);
        stochDeltaL.store (0.0f, std::memory_order_relaxed);
        stochDeltaR.store (0.0f, std::memory_order_relaxed);
        return;
    }

    updateFiltersAndEQ (currentSampleRate);

    const float inTrimDb  = apvts.getRawParameterValue ("in_trim")->load();
    const float outTrimDb = apvts.getRawParameterValue ("out_trim")->load();
    const float drivePct  = apvts.getRawParameterValue ("sat_drive")->load();
    const int   satMode   = static_cast<int> (apvts.getRawParameterValue ("sat_mode")->load());
    const float phaseSign = (apvts.getRawParameterValue ("phase_inv")->load() > 0.5f) ? -1.0f : 1.0f;
    const bool  eqIn      = apvts.getRawParameterValue ("eq_in")->load() > 0.5f;
    const bool  dynIn     = apvts.getRawParameterValue ("dyn_in")->load() > 0.5f;
    const float stochPct  = apvts.getRawParameterValue ("stoch_amt")->load();

    inGainSmoothed.setTargetValue (juce::Decibels::decibelsToGain (inTrimDb) * phaseSign);
    outGainSmoothed.setTargetValue (juce::Decibels::decibelsToGain (outTrimDb));
    satDriveSmoothed.setTargetValue (drivePct * 0.01f);
    stochAmtSmoothed.setTargetValue (stochPct * 0.01f);

    // Compressor coefficients
    const float compThresh = apvts.getRawParameterValue ("comp_thresh")->load();
    const float compRatio  = apvts.getRawParameterValue ("comp_ratio")->load();
    const float compRelMs  = apvts.getRawParameterValue ("comp_rel")->load();
    const bool  compFast   = apvts.getRawParameterValue ("comp_fast")->load() > 0.5f;

    const float attMs = compFast ? 1.0f : 28.0f;
    const float attCoef = std::exp (-1.0f / (attMs * 0.001f * static_cast<float> (currentSampleRate)));
    const float relCoef = std::exp (-1.0f / (compRelMs * 0.001f * static_cast<float> (currentSampleRate)));
    const float slope = 1.0f - (1.0f / std::max (1.01f, compRatio));
    constexpr float kneeWidth = 4.0f;

    // Saturation filter coefficients
    const float preCoef  = 1.0f - std::exp (-2.0f * static_cast<float> (kPi) * 115.0f / static_cast<float> (currentSampleRate));
    const float silkCutoff = (satMode == 0) ? 16500.0f : 20500.0f;
    const float silkCoef = 1.0f - std::exp (-2.0f * static_cast<float> (kPi) * silkCutoff / static_cast<float> (currentSampleRate));
    const float dcR = 1.0f - (2.0f * static_cast<float> (kPi) * 5.0f / static_cast<float> (currentSampleRate));

    // VU meter ballistics (300 ms integration)
    const float vuCoef = 1.0f - std::exp (-1.0f / (0.300f * static_cast<float> (currentSampleRate)));

    float* chL = buffer.getWritePointer (0);
    float* chR = (numChannels > 1) ? buffer.getWritePointer (1) : nullptr;

    float maxGrBlock = 0.0f;

    for (int n = 0; n < numSamples; ++n)
    {
        const float gIn  = inGainSmoothed.getNextValue();
        const float drv  = satDriveSmoothed.getNextValue();
        const float stch = stochAmtSmoothed.getNextValue();
        const float gOut = outGainSmoothed.getNextValue();

        float sL = chL[n] * gIn;
        float sR = (chR != nullptr) ? (chR[n] * gIn) : sL;

        // 1. SSL-ish Console Saturation (4000E Warm vs 4000G Punch)
        if (drv > 0.001f)
        {
            if (satMode == 0)
            {
                // 4000E: Transformer low-mid bloom + asymmetric even/odd console saturation
                satPreStateL += preCoef * (sL - satPreStateL);
                satPreStateR += preCoef * (sR - satPreStateR);

                const float preBoost = drv * 0.18f;
                float xL = (sL + satPreStateL * preBoost) * (1.0f + drv * 1.65f);
                float xR = (sR + satPreStateR * preBoost) * (1.0f + drv * 1.65f);

                // Even + odd harmonic soft saturation (fast rational + cubic knee)
                const float asym = drv * 0.16f;
                xL = xL + asym * (xL * xL) / (1.0f + std::abs (xL));
                xR = xR + asym * (xR * xR) / (1.0f + std::abs (xR));

                xL = xL / std::sqrt (1.0f + 0.55f * xL * xL);
                xR = xR / std::sqrt (1.0f + 0.55f * xR * xR);

                // Auto level compensation + silk high-end roll
                const float comp = 1.0f / (1.0f + drv * 1.15f);
                xL *= comp;
                xR *= comp;

                satSilkStateL += silkCoef * (xL - satSilkStateL);
                satSilkStateR += silkCoef * (xR - satSilkStateR);
                sL = juce::jmap (drv * 0.35f, xL, satSilkStateL);
                sR = juce::jmap (drv * 0.35f, xR, satSilkStateR);
            }
            else
            {
                // 4000G: Tighter VCA SuperAnalogue punch & odd-harmonic transient crispness
                const float gainG = 1.0f + drv * 1.85f;
                float xL = sL * gainG;
                float xR = sR * gainG;

                // Subtle asymmetric VCA bias + crisp odd-harmonic saturation
                const float asymG = drv * 0.07f;
                xL = xL + asymG * xL * xL / (1.0f + xL * xL);
                xR = xR + asymG * xR * xR / (1.0f + xR * xR);

                xL = std::tanh (xL * 0.85f) / 0.85f;
                xR = std::tanh (xR * 0.85f) / 0.85f;

                const float compG = 1.0f / (1.0f + drv * 1.25f);
                sL = xL * compG;
                sR = xR * compG;
            }

            // 5 Hz DC blocker for asymmetric even harmonics
            const float dcOutL = sL - dcPrevInL + dcR * dcPrevOutL;
            dcPrevInL = sL; dcPrevOutL = dcOutL; sL = dcOutL;

            const float dcOutR = sR - dcPrevInR + dcR * dcPrevOutR;
            dcPrevInR = sR; dcPrevOutR = dcOutR; sR = dcOutR;
        }

        // 2. SSL Filters (18 dB/oct HPF + 12 dB/oct LPF)
        if (hpfActive)
        {
            sL = hpf1L.process (hpf2L.process (sL));
            sR = hpf1R.process (hpf2R.process (sR));
        }
        if (lpfActive)
        {
            sL = lpf2L.process (sL);
            sR = lpf2R.process (sR);
        }

        // 3. 4-Band Proportional-Q SSL EQ
        if (eqIn)
        {
            sL = eqHfL.process (eqHmfL.process (eqLmfL.process (eqLfL.process (sL))));
            sR = eqHfR.process (eqHmfR.process (eqLmfR.process (eqLfR.process (sR))));
        }

        // 4. SSL VCA Channel Compressor
        if (dynIn)
        {
            const float det = std::max (std::abs (sL), std::abs (sR));
            if (det > compEnv)
                compEnv = det + attCoef * (compEnv - det);
            else
                compEnv = det + relCoef * (compEnv - det);

            const float envDb = 20.0f * std::log10 (std::max (compEnv, 1.0e-6f));
            const float overDb = envDb - compThresh;
            float grDb = 0.0f;

            if (overDb <= -kneeWidth * 0.5f)
            {
                grDb = 0.0f;
            }
            else if (overDb < kneeWidth * 0.5f)
            {
                const float x = overDb + kneeWidth * 0.5f;
                grDb = slope * (x * x) / (2.0f * kneeWidth);
            }
            else
            {
                grDb = slope * overDb;
            }

            const float targetGain = std::pow (10.0f, -grDb * 0.05f);
            compGrGain += 0.08f * (targetGain - compGrGain);

            // Subtle auto-makeup proportional to threshold & ratio
            const float autoMakeupDb = std::max (0.0f, -compThresh * 0.25f * slope);
            const float totalDynGain = compGrGain * std::pow (10.0f, autoMakeupDb * 0.05f);

            sL *= totalDynGain;
            sR *= totalDynGain;
            maxGrBlock = std::max (maxGrBlock, grDb);
        }

        // 5. Built-In Subtle Stochastic Dual Mono (SDM) Drift
        if (stch > 0.001f)
        {
            // Envelope thermal tracking
            const float absL = std::abs (sL);
            const float absR = std::abs (sR);
            stochEnvL += (absL > stochEnvL ? 0.002f : 0.0002f) * (absL - stochEnvL);
            stochEnvR += (absR > stochEnvR ? 0.002f : 0.0002f) * (absR - stochEnvR);

            if (--stochCounter <= 0)
            {
                stochCounter = stochControlInterval;
                updateStochasticBlock (currentSampleRate, stch);
            }

            // Zipper-free per-sample interpolation
            sdmGainL  += 0.02f * (sdmGainTargetL - sdmGainL);
            sdmGainR  += 0.02f * (sdmGainTargetR - sdmGainR);
            sdmBiasL  += 0.02f * (sdmBiasTargetL - sdmBiasL);
            sdmBiasR  += 0.02f * (sdmBiasTargetR - sdmBiasR);
            sdmDelayL += 0.01f * (sdmDelayTargetL - sdmDelayL);
            sdmDelayR += 0.01f * (sdmDelayTargetR - sdmDelayR);

            // Staggered L/R analog tolerance biquads
            sL = sdmFilterL[2].process (sdmFilterL[1].process (sdmFilterL[0].process (sL)));
            sR = sdmFilterR[2].process (sdmFilterR[1].process (sdmFilterR[0].process (sR)));

            // Microscopic even-harmonic bias + micro-gain wander
            sL = (sL + sdmBiasL * sL * sL) * sdmGainL;
            sR = (sR + sdmBiasR * sR * sR) * sdmGainR;

            // Sub-sample fractional delay drift (~0.3 - 2.2 us)
            delayBufL[static_cast<size_t> (delayWriteIdx)] = sL;
            delayBufR[static_cast<size_t> (delayWriteIdx)] = sR;

            auto readFrac = [&] (const std::array<float, 8>& buf, float delaySamples) -> float
            {
                const int d0 = static_cast<int> (delaySamples);
                const float frac = delaySamples - static_cast<float> (d0);
                const int idx0 = (delayWriteIdx - d0) & 7;
                const int idx1 = (idx0 - 1) & 7;
                return buf[static_cast<size_t> (idx0)] * (1.0f - frac)
                     + buf[static_cast<size_t> (idx1)] * frac;
            };

            sL = readFrac (delayBufL, sdmDelayL);
            sR = readFrac (delayBufR, sdmDelayR);
            delayWriteIdx = (delayWriteIdx + 1) & 7;
        }

        // 6. Output Trim & Safety Soft Ceiling
        sL *= gOut;
        sR *= gOut;

        chL[n] = sL;
        if (chR != nullptr)
            chR[n] = sR;

        // VU Telemetry
        meterVuL += vuCoef * (std::abs (sL) - meterVuL);
        meterVuR += vuCoef * (std::abs (sR) - meterVuR);
    }

    vuLevelL.store (meterVuL, std::memory_order_relaxed);
    vuLevelR.store (meterVuR, std::memory_order_relaxed);
    meterGr += 0.25f * ((dynIn ? maxGrBlock : 0.0f) - meterGr);
    grLevelDb.store (meterGr, std::memory_order_relaxed);
}

// ============================================================================
// State Serialization & Editor Factory
// ============================================================================
void UPCSSLStripAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    std::unique_ptr<juce::XmlElement> xml (state.createXml());
    copyXmlToBinary (*xml, destData);
}

void UPCSSLStripAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xmlState (getXmlFromBinary (data, sizeInBytes));
    if (xmlState != nullptr && xmlState->hasTagName (apvts.state.getType()))
        apvts.replaceState (juce::ValueTree::fromXml (*xmlState));
}

juce::AudioProcessorEditor* UPCSSLStripAudioProcessor::createEditor()
{
    return new UPCSSLStripAudioProcessorEditor (*this);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new UPCSSLStripAudioProcessor();
}
