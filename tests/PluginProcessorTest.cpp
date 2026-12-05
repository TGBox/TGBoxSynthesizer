#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

#include "PluginProcessor.h"

#include <cmath>

TEST_CASE("PluginAudioProcessor initializes with expected name and parameter defaults", "[processor]")
{
    juce::ScopedJuceInitialiser_GUI juceInit;
    PluginAudioProcessor processor;

    REQUIRE(processor.getName() == "TGBoxSynthesizer");
    REQUIRE(processor.acceptsMidi());
    REQUIRE(processor.apvts.getRawParameterValue("gain")->load() == Catch::Approx(-6.0f));
    REQUIRE(processor.apvts.getRawParameterValue("attack")->load() == Catch::Approx(0.02f));
}

TEST_CASE("PluginAudioProcessor processes blocks cleanly without NaN or Inf", "[dsp]")
{
    juce::ScopedJuceInitialiser_GUI juceInit;
    PluginAudioProcessor processor;
    const double sampleRate = 48000.0;
    const int blockSize = 256;
    processor.prepareToPlay(sampleRate, blockSize);

    juce::AudioBuffer<float> buffer(2, blockSize);
    juce::MidiBuffer midi;

    buffer.clear();
    midi.addEvent(juce::MidiMessage::noteOn(1, 60, static_cast<juce::uint8>(100)), 0);
    processor.processBlock(buffer, midi);

    float maxAbs = 0.0f;
    for (int ch = 0; ch < buffer.getNumChannels(); ++ch)
    {
        for (int i = 0; i < blockSize; ++i)
        {
            const float sample = buffer.getSample(ch, i);
            REQUIRE(std::isfinite(sample));
            maxAbs = std::max(maxAbs, std::abs(sample));
        }
    }
    REQUIRE(maxAbs > 0.0f);
}

TEST_CASE("PluginAudioProcessor persists and restores state", "[state]")
{
    juce::ScopedJuceInitialiser_GUI juceInit;
    PluginAudioProcessor processor;

    const char* paramId = "sustain";
    const float targetVal = 0.45f;

    if (auto* param = processor.apvts.getParameter(paramId))
    {
        param->setValueNotifyingHost(param->convertTo0to1(targetVal));
    }

    juce::MemoryBlock stateData;
    processor.getStateInformation(stateData);
    REQUIRE(stateData.getSize() > 0);

    PluginAudioProcessor restored;
    restored.setStateInformation(stateData.getData(), static_cast<int>(stateData.getSize()));
    REQUIRE(restored.apvts.getRawParameterValue(paramId)->load() == Catch::Approx(targetVal).margin(0.5f));
}
