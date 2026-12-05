#pragma once

#include <juce_core/juce_core.h>

#include <cmath>

/** Waveforms offered by Oscillator; order matches the choice parameters. */
enum class Waveform
{
    sine = 0,
    triangle,
    saw,
    square
};

/**
 * Free-running oscillator with PolyBLEP band-limiting for saw and square.
 * Real-time safe: no allocations, phase kept in [0, 1).
 */
class Oscillator
{
public:
    void setWaveform(Waveform newWaveform) noexcept { waveform = newWaveform; }

    void setPhase(double newPhase) noexcept { phase = newPhase - std::floor(newPhase); }

    /** Returns the next sample in [-1, 1]; phaseIncrement is frequency / sampleRate. */
    float process(double phaseIncrement) noexcept
    {
        const double dt = juce::jlimit(0.0, 0.5, phaseIncrement);
        float value = 0.0f;

        switch (waveform)
        {
            case Waveform::sine:
                value = static_cast<float>(std::sin(juce::MathConstants<double>::twoPi * phase));
                break;

            case Waveform::triangle:
                // Harmonics fall off at 12 dB/octave, so the naive shape aliases very little.
                value = static_cast<float>(1.0 - 4.0 * std::abs(phase - 0.5));
                break;

            case Waveform::saw:
                value = static_cast<float>(2.0 * phase - 1.0 - polyBlep(phase, dt));
                break;

            case Waveform::square:
            {
                double square = phase < 0.5 ? 1.0 : -1.0;
                square += polyBlep(phase, dt);
                square -= polyBlep(std::fmod(phase + 0.5, 1.0), dt);
                value = static_cast<float>(square);
                break;
            }
        }

        phase += dt;
        if (phase >= 1.0)
            phase -= 1.0;

        return value;
    }

private:
    /** Polynomial band-limited step residual around a discontinuity at phase 0. */
    static double polyBlep(double t, double dt) noexcept
    {
        if (dt <= 0.0)
            return 0.0;

        if (t < dt)
        {
            t /= dt;
            return t + t - t * t - 1.0;
        }

        if (t > 1.0 - dt)
        {
            t = (t - 1.0) / dt;
            return t * t + t + t + 1.0;
        }

        return 0.0;
    }

    Waveform waveform = Waveform::saw;
    double phase = 0.0;
};
