#include <catch2/catch_test_macros.hpp>

#include "dsp/Oscillator.h"
#include "dsp/WarmLadderFilter.h"

#include <cmath>
#include <vector>

namespace
{
constexpr double sampleRate = 48000.0;

float rms(const std::vector<float>& samples)
{
    double sum = 0.0;
    for (const float s : samples)
        sum += static_cast<double>(s) * s;
    return static_cast<float>(std::sqrt(sum / static_cast<double>(samples.size())));
}

std::vector<float> sine(double frequency, int numSamples)
{
    Oscillator osc;
    osc.setWaveform(Waveform::sine);
    std::vector<float> out(static_cast<size_t>(numSamples));
    for (auto& s : out)
        s = osc.process(frequency / sampleRate);
    return out;
}
} // namespace

TEST_CASE("Oscillator waveforms stay within [-1.1, 1.1] and run at the requested pitch", "[dsp][oscillator]")
{
    for (const auto waveform : { Waveform::sine, Waveform::triangle, Waveform::saw, Waveform::square })
    {
        Oscillator osc;
        osc.setWaveform(waveform);
        osc.setPhase(0.25);

        int risingZeroCrossings = 0;
        float previous = osc.process(440.0 / sampleRate);
        for (int i = 1; i < static_cast<int>(sampleRate); ++i)
        {
            const float sample = osc.process(440.0 / sampleRate);
            REQUIRE(std::abs(sample) <= 1.1f);
            if (previous < 0.0f && sample >= 0.0f)
                ++risingZeroCrossings;
            previous = sample;
        }

        // Saw rises through zero once per cycle too, mid-ramp; one second -> ~440 cycles.
        REQUIRE(risingZeroCrossings >= 438);
        REQUIRE(risingZeroCrossings <= 442);
    }
}

TEST_CASE("Ladder filter passes low and attenuates high frequencies", "[dsp][filter]")
{
    auto filtered = [](double frequency) {
        WarmLadderFilter filter;
        filter.prepare(sampleRate);
        filter.setCutoff(500.0f);
        filter.setResonance(0.0f);

        auto signal = sine(frequency, 24000);
        for (auto& s : signal)
            s = filter.process(0.5f * s);
        signal.erase(signal.begin(), signal.begin() + 4800); // skip settling time
        return rms(signal);
    };

    const float low = filtered(100.0);
    const float high = filtered(8000.0);

    REQUIRE(low > 0.25f);       // input RMS is ~0.354
    REQUIRE(high < low * 0.01f); // 4 octaves above cutoff: more than 40 dB down
}

TEST_CASE("Ladder filter stays stable at full resonance and extreme cutoffs", "[dsp][filter]")
{
    WarmLadderFilter filter;
    filter.prepare(sampleRate);
    filter.setResonance(1.0f);

    Oscillator osc;
    osc.setWaveform(Waveform::saw);

    for (int i = 0; i < 96000; ++i)
    {
        // Sweep the cutoff from 20 Hz past Nyquist (it is clamped internally).
        filter.setCutoff(20.0f + static_cast<float>(i) * 0.3f);
        const float out = filter.process(osc.process(110.0 / sampleRate));
        REQUIRE(std::isfinite(out));
        REQUIRE(std::abs(out) < 5.0f);
    }
}
