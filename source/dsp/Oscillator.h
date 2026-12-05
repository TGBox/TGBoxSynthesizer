#pragma once

#include <juce_core/juce_core.h>

#include <cmath>

/** Waveforms on the oscillator's shape axis: shape 0 = sine ... 3 = square. */
enum class Waveform
{
    sine = 0,
    triangle,
    saw,
    square
};

/**
 * Free-running morphing oscillator. A continuous shape value in [0, 3] crossfades
 * between neighbouring waveforms (sine, triangle, saw, square); saw and square are
 * band-limited with PolyBLEP. Real-time safe: no allocations, phase kept in [0, 1).
 */
class Oscillator
{
public:
    void setWaveform(Waveform newWaveform) noexcept { shape = static_cast<float>(newWaveform); }

    /** Continuous shape in [0, 3]: 0 sine, 1 triangle, 2 saw, 3 square, blended in between. */
    void setShape(float newShape) noexcept { shape = juce::jlimit(0.0f, 3.0f, newShape); }

    void setPhase(double newPhase) noexcept { phase = newPhase - std::floor(newPhase); }

    /** Returns the next sample in [-1, 1]; phaseIncrement is frequency / sampleRate. */
    float process(double phaseIncrement) noexcept
    {
        const double dt = juce::jlimit(0.0, 0.5, phaseIncrement);
        const int lower = juce::jmin(2, static_cast<int>(shape));
        const float blend = shape - static_cast<float>(lower);

        float value = waveform(static_cast<Waveform>(lower), dt);
        if (blend > 0.0f)
            value += blend * (waveform(static_cast<Waveform>(lower + 1), dt) - value);

        phase += dt;
        if (phase >= 1.0)
            phase -= 1.0;

        return value;
    }

private:
    float waveform(Waveform type, double dt) const noexcept
    {
        switch (type)
        {
            case Waveform::sine:
                return static_cast<float>(std::sin(juce::MathConstants<double>::twoPi * phase));

            case Waveform::triangle:
                // Harmonics fall off at 12 dB/octave, so the naive shape aliases very little.
                return static_cast<float>(1.0 - 4.0 * std::abs(phase - 0.5));

            case Waveform::saw:
                return static_cast<float>(2.0 * phase - 1.0 - polyBlep(phase, dt));

            case Waveform::square:
            {
                double square = phase < 0.5 ? 1.0 : -1.0;
                square += polyBlep(phase, dt);
                square -= polyBlep(std::fmod(phase + 0.5, 1.0), dt);
                return static_cast<float>(square);
            }
        }
        return 0.0f;
    }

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

    float shape = static_cast<float>(Waveform::saw);
    double phase = 0.0;
};
