#pragma once

#include <juce_core/juce_core.h>

#include <array>
#include <cmath>

/**
 * 24 dB/octave zero-delay-feedback ladder lowpass (four TPT one-pole stages with
 * resolved global feedback) and a tanh stage at the input for analog-style warmth.
 * The cutoff may change every sample without internal smoothing, so fast filter
 * envelopes stay snappy. Real-time safe.
 */
class WarmLadderFilter
{
public:
    void prepare(double newSampleRate) noexcept
    {
        sampleRate = newSampleRate;
        reset();
        setCutoff(1000.0f);
    }

    void reset() noexcept { stages.fill(0.0f); }

    /** Sets the cutoff in Hz; it is clamped below Nyquist. */
    void setCutoff(float cutoffHz) noexcept
    {
        const double maxCutoff = 0.45 * sampleRate;
        const double clamped = juce::jlimit(20.0, maxCutoff, static_cast<double>(cutoffHz));
        const double g = std::tan(juce::MathConstants<double>::pi * clamped / sampleRate);
        gain = static_cast<float>(g / (1.0 + g));
    }

    /** Resonance in [0, 1]; values near 1 approach self-oscillation. */
    void setResonance(float resonance) noexcept
    {
        feedback = 3.9f * juce::jlimit(0.0f, 1.0f, resonance);
    }

    float process(float input) noexcept
    {
        const float G = gain;
        const float oneMinusG = 1.0f - G; // equals 1 / (1 + g)

        // Contribution of each stage's state to the ladder output.
        const float S = G * G * G * stages[0] * oneMinusG
                      + G * G * stages[1] * oneMinusG
                      + G * stages[2] * oneMinusG
                      + stages[3] * oneMinusG;
        const float G4 = G * G * G * G;

        // Compensate the bass loss that resonance causes in a ladder.
        const float drivenInput = input * (1.0f + 0.5f * feedback);
        const float estimatedOutput = (G4 * drivenInput + S) / (1.0f + feedback * G4);
        float stageInput = std::tanh(drivenInput - feedback * estimatedOutput);

        for (auto& state : stages)
        {
            const float v = (stageInput - state) * G;
            const float y = v + state;
            state = y + v;
            stageInput = y;
        }

        return stageInput;
    }

private:
    double sampleRate = 44100.0;
    float gain = 0.0f;
    float feedback = 0.0f;
    std::array<float, 4> stages {};
};
