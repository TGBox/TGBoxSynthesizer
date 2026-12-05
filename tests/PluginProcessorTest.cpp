#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

#include "Parameters.h"
#include "PluginProcessor.h"

#include <cmath>

TEST_CASE("PluginAudioProcessor initializes with expected name and parameter defaults", "[processor]")
{
    juce::ScopedJuceInitialiser_GUI juceInit;
    PluginAudioProcessor processor;

    REQUIRE(processor.getName() == "TGBoxSynthesizer");
    REQUIRE(processor.acceptsMidi());
    REQUIRE(processor.apvts.getRawParameterValue(ParamIDs::gain)->load() == Catch::Approx(-6.0f));
    REQUIRE(processor.apvts.getRawParameterValue(ParamIDs::ampAttack)->load() == Catch::Approx(0.005f));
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

    const char* paramId = ParamIDs::ampSustain;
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
    REQUIRE(restored.apvts.getRawParameterValue(paramId)->load() == Catch::Approx(targetVal).margin(0.01f));
}

namespace
{
/** Renders a held note for the given number of blocks and returns the peak level. */
float renderNote(PluginAudioProcessor& processor, int blocks, int note = 48)
{
    constexpr int blockSize = 256;
    juce::AudioBuffer<float> buffer(2, blockSize);
    float peak = 0.0f;

    for (int b = 0; b < blocks; ++b)
    {
        juce::MidiBuffer midi;
        if (b == 0)
            midi.addEvent(juce::MidiMessage::noteOn(1, note, static_cast<juce::uint8>(110)), 0);

        processor.processBlock(buffer, midi);
        for (int ch = 0; ch < buffer.getNumChannels(); ++ch)
        {
            for (int i = 0; i < blockSize; ++i)
            {
                const float sample = buffer.getSample(ch, i);
                REQUIRE(std::isfinite(sample));
                peak = std::max(peak, std::abs(sample));
            }
        }
    }
    return peak;
}

void setParameter(PluginAudioProcessor& processor, const char* id, float value)
{
    auto* param = processor.apvts.getParameter(id);
    REQUIRE(param != nullptr);
    param->setValueNotifyingHost(param->convertTo0to1(value));
}
} // namespace

TEST_CASE("Every shape, max resonance and mono mode render finite, bounded audio", "[dsp]")
{
    juce::ScopedJuceInitialiser_GUI juceInit;
    PluginAudioProcessor processor;
    processor.prepareToPlay(48000.0, 256);

    setParameter(processor, ParamIDs::filterResonance, 1.0f);
    setParameter(processor, ParamIDs::noiseLevel, 0.5f);
    setParameter(processor, ParamIDs::gain, 0.0f);

    for (int wave = 0; wave < 4; ++wave)
    {
        setParameter(processor, ParamIDs::osc1Shape, static_cast<float>(wave));
        setParameter(processor, ParamIDs::osc2Shape, static_cast<float>(wave) * 0.75f + 0.4f);
        setParameter(processor, ParamIDs::playMode, static_cast<float>(wave % 2));

        const float peak = renderNote(processor, 40, 36 + wave * 12);
        REQUIRE(peak > 0.0f);
        REQUIRE(peak < 4.0f);
    }
}

TEST_CASE("Glide and pitch bend keep the output finite", "[dsp]")
{
    juce::ScopedJuceInitialiser_GUI juceInit;
    PluginAudioProcessor processor;
    processor.prepareToPlay(44100.0, 256);
    setParameter(processor, ParamIDs::glide, 0.3f);
    setParameter(processor, ParamIDs::playMode, 1.0f);

    renderNote(processor, 10, 40);

    juce::AudioBuffer<float> buffer(2, 256);
    juce::MidiBuffer midi;
    midi.addEvent(juce::MidiMessage::noteOn(1, 64, static_cast<juce::uint8>(90)), 0);
    midi.addEvent(juce::MidiMessage::pitchWheel(1, 16383), 100);
    processor.processBlock(buffer, midi);

    for (int i = 0; i < buffer.getNumSamples(); ++i)
        REQUIRE(std::isfinite(buffer.getSample(0, i)));
}
