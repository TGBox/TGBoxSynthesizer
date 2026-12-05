#pragma once

#include <juce_dsp/juce_dsp.h>

#include <cmath>

/**
 * Two-voice stereo chorus: one modulated delay per channel, with the left and right
 * LFOs a quarter cycle apart so a mono synth signal opens up into stereo.
 * Rate and depth are fixed to a gentle, classic setting; only the mix is exposed.
 */
class StereoChorus
{
public:
    static constexpr float rateHz = 0.45f;
    static constexpr float baseDelayMs = 9.0f;
    static constexpr float depthMs = 3.5f;

    void prepare(double newSampleRate, int maximumBlockSize)
    {
        sampleRate = newSampleRate;
        const auto maxDelaySamples = static_cast<int>(std::ceil((baseDelayMs + depthMs) * 0.001 * sampleRate)) + 4;
        delayLine.setMaximumDelayInSamples(maxDelaySamples);
        delayLine.prepare({ sampleRate, static_cast<juce::uint32>(maximumBlockSize), 2 });
        mix.reset(sampleRate, 0.05);
        reset();
    }

    void reset() noexcept
    {
        delayLine.reset();
        phase = 0.0f;
    }

    void setMix(float newMix) noexcept { mix.setTargetValue(juce::jlimit(0.0f, 1.0f, newMix)); }

    /** Processes a stereo buffer in place (a mono buffer is processed on its single channel). */
    void process(juce::AudioBuffer<float>& buffer) noexcept
    {
        const int numChannels = juce::jmin(2, buffer.getNumChannels());
        const float phaseIncrement = rateHz / static_cast<float>(sampleRate);
        const float msToSamples = static_cast<float>(sampleRate) * 0.001f;

        for (int i = 0; i < buffer.getNumSamples(); ++i)
        {
            const float currentMix = mix.getNextValue();

            for (int channel = 0; channel < numChannels; ++channel)
            {
                const float channelPhase = phase + 0.25f * static_cast<float>(channel);
                const float modulation = std::sin(juce::MathConstants<float>::twoPi * channelPhase);
                const float delaySamples = (baseDelayMs + depthMs * modulation) * msToSamples;

                const float dry = buffer.getSample(channel, i);
                delayLine.pushSample(channel, dry);
                const float wet = delayLine.popSample(channel, delaySamples);

                // Full mix is the classic 50/50 blend of dry and delayed signal.
                buffer.setSample(channel, i, dry + 0.5f * currentMix * (wet - dry));
            }

            phase += phaseIncrement;
            if (phase >= 1.0f)
                phase -= 1.0f;
        }
    }

private:
    double sampleRate = 44100.0;
    float phase = 0.0f;
    juce::SmoothedValue<float> mix;
    juce::dsp::DelayLine<float, juce::dsp::DelayLineInterpolationTypes::Lagrange3rd> delayLine;
};
