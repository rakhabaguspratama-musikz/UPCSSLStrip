#pragma once

#include <JuceHeader.h>
#include <atomic>
#include <array>
#include <cmath>

class UPCSSLStripAudioProcessor : public juce::AudioProcessor
{
public:
    UPCSSLStripAudioProcessor();
    ~UPCSSLStripAudioProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;

    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState apvts;

    // Lock-free UI telemetry
    std::atomic<float> vuLevelL { 0.0f };
    std::atomic<float> vuLevelR { 0.0f };
    std::atomic<float> grLevelDb { 0.0f };
    std::atomic<float> stochDeltaL { 0.0f };
    std::atomic<float> stochDeltaR { 0.0f };

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

    // Lightweight Direct-Form II Transposed Biquad with denormal protection
    struct Biquad
    {
        double b0 = 1.0, b1 = 0.0, b2 = 0.0, a1 = 0.0, a2 = 0.0;
        double z1 = 0.0, z2 = 0.0;

        void reset() noexcept { z1 = z2 = 0.0; }

        inline float process (float x) noexcept
        {
            const double in = static_cast<double> (x);
            const double y = b0 * in + z1;
            z1 = b1 * in - a1 * y + z2;
            z2 = b2 * in - a2 * y;
            if (std::abs (z1) < 1.0e-25) z1 = 0.0;
            if (std::abs (z2) < 1.0e-25) z2 = 0.0;
            return static_cast<float> (y);
        }

        void setLowPass2nd (double fs, double freq, double q = 0.70710678) noexcept;
        void setHighPass2nd (double fs, double freq, double q = 0.70710678) noexcept;
        void setHighPass1st (double fs, double freq) noexcept;
        void setLowShelf (double fs, double freq, double gainDb, double q = 0.70710678) noexcept;
        void setHighShelf (double fs, double freq, double gainDb, double q = 0.70710678) noexcept;
        void setPeak (double fs, double freq, double gainDb, double q) noexcept;
    };

    // Fast deterministic PRNG for Ornstein-Uhlenbeck thermal drift
    struct FastRng
    {
        uint32_t state = 0x12345678u;
        inline float nextBipolar() noexcept
        {
            uint32_t x = state;
            x ^= x << 13;
            x ^= x >> 17;
            x ^= x << 5;
            state = x;
            return static_cast<float> (static_cast<int32_t> (x)) * 4.65661287e-10f;
        }
    };

    void updateFiltersAndEQ (double fs);
    void updateStochasticBlock (double fs, float amount);

    double currentSampleRate = 44100.0;

    // Smoothed gains
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> inGainSmoothed;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> outGainSmoothed;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> satDriveSmoothed;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> stochAmtSmoothed;

    // Saturation state (pre-emphasis, silk LPF, DC blocker)
    float satPreStateL = 0.0f, satPreStateR = 0.0f;
    float satSilkStateL = 0.0f, satSilkStateR = 0.0f;
    float dcPrevInL = 0.0f, dcPrevOutL = 0.0f;
    float dcPrevInR = 0.0f, dcPrevOutR = 0.0f;

    // Filters (18 dB/oct HPF = 2nd + 1st order; 12 dB/oct LPF = 2nd order)
    Biquad hpf2L, hpf2R, hpf1L, hpf1R;
    Biquad lpf2L, lpf2R;
    bool hpfActive = false;
    bool lpfActive = false;

    // 4-Band SSL EQ (LF, LMF, HMF, HF)
    Biquad eqLfL, eqLfR;
    Biquad eqLmfL, eqLmfR;
    Biquad eqHmfL, eqHmfR;
    Biquad eqHfL, eqHfR;

    // Cached filter/EQ parameters to avoid redundant trig
    float lastHpf = -1.0f, lastLpf = -1.0f;
    float lastLfG = -999.0f, lastLfF = -1.0f; bool lastLfB = false;
    float lastLmfG = -999.0f, lastLmfF = -1.0f, lastLmfQ = -1.0f;
    float lastHmfG = -999.0f, lastHmfF = -1.0f, lastHmfQ = -1.0f;
    float lastHfG = -999.0f, lastHfF = -1.0f; bool lastHfB = false;

    // VCA Compressor state
    float compEnv = 0.0f;
    float compGrGain = 1.0f;

    // Subtle Stochastic Dual Mono (SDM) Engine
    FastRng rngL, rngR;
    int stochCounter = 0;
    static constexpr int stochControlInterval = 32;

    // Dual-timescale Ornstein-Uhlenbeck walks (slow thermal + fast shimmer) x 4 per channel
    std::array<float, 4> ouSlowL { { 0.0f, 0.0f, 0.0f, 0.0f } };
    std::array<float, 4> ouFastL { { 0.0f, 0.0f, 0.0f, 0.0f } };
    std::array<float, 4> ouSlowR { { 0.0f, 0.0f, 0.0f, 0.0f } };
    std::array<float, 4> ouFastR { { 0.0f, 0.0f, 0.0f, 0.0f } };
    float stochEnvL = 0.0f, stochEnvR = 0.0f;

    // 3 staggered subtle analog tolerance biquads per channel (LF, MF, HF)
    std::array<Biquad, 3> sdmFilterL;
    std::array<Biquad, 3> sdmFilterR;

    // Smoothly interpolated per-sample SDM parameters
    float sdmGainL = 1.0f, sdmGainTargetL = 1.0f;
    float sdmGainR = 1.0f, sdmGainTargetR = 1.0f;
    float sdmBiasL = 0.0f, sdmBiasTargetL = 0.0f;
    float sdmBiasR = 0.0f, sdmBiasTargetR = 0.0f;
    float sdmDelayL = 0.2f, sdmDelayTargetL = 0.2f;
    float sdmDelayR = 0.2f, sdmDelayTargetR = 0.2f;

    // Tiny fractional delay ring buffers (8 samples)
    std::array<float, 8> delayBufL {};
    std::array<float, 8> delayBufR {};
    int delayWriteIdx = 0;

    // UI Meter ballistics
    float meterVuL = 0.0f, meterVuR = 0.0f, meterGr = 0.0f;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (UPCSSLStripAudioProcessor)
};
