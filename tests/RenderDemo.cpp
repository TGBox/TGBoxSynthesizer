#include <catch2/catch_test_macros.hpp>

#include "Parameters.h"
#include "PluginProcessor.h"

#include <juce_audio_formats/juce_audio_formats.h>

namespace
{
void setParameter(PluginAudioProcessor& processor, const char* id, float value)
{
    auto* param = processor.apvts.getParameter(id);
    REQUIRE(param != nullptr);
    param->setValueNotifyingHost(param->convertTo0to1(value));
}

struct NoteEvent
{
    double startSeconds;
    double lengthSeconds;
    int note;
};
} // namespace

// Hidden test (run with: PluginTests "[.demo]"): renders a short demo to TGBox_demo.wav
// in the working directory, for listening checks during sound design.
TEST_CASE("Render demo WAV", "[.demo]")
{
    juce::ScopedJuceInitialiser_GUI juceInit;
    constexpr double sampleRate = 48000.0;
    constexpr int blockSize = 256;

    PluginAudioProcessor processor;
    processor.prepareToPlay(sampleRate, blockSize);
    setParameter(processor, ParamIDs::ampRelease, 0.8f);
    // Pad: slow filter LFO, chorus and some room.
    setParameter(processor, ParamIDs::lfoTarget, 1.0f);
    setParameter(processor, ParamIDs::lfoRate, 0.4f);
    setParameter(processor, ParamIDs::lfoDepth, 0.35f);
    setParameter(processor, ParamIDs::chorusMix, 0.7f);
    setParameter(processor, ParamIDs::macroSpace, 0.5f);

    // Pad chords (C minor, A flat major, E flat major, B flat major), then a plucky mono bass line.
    std::vector<NoteEvent> events;
    const int chords[4][3] = { { 60, 63, 67 }, { 56, 60, 63 }, { 55, 58, 63 }, { 58, 62, 65 } };
    for (int c = 0; c < 4; ++c)
        for (const int note : chords[c])
            events.push_back({ c * 1.5, 1.3, note });

    const int bassLine[8] = { 36, 36, 48, 36, 39, 41, 43, 34 };
    for (int n = 0; n < 8; ++n)
        events.push_back({ 6.5 + n * 0.25, 0.2, bassLine[n] });

    const double totalSeconds = 10.5;
    const int totalSamples = static_cast<int>(totalSeconds * sampleRate);
    juce::AudioBuffer<float> output(2, totalSamples);
    juce::AudioBuffer<float> block(2, blockSize);

    for (int pos = 0; pos < totalSamples; pos += blockSize)
    {
        const double blockStart = pos / sampleRate;
        if (blockStart >= 6.4)
        {
            setParameter(processor, ParamIDs::playMode, 1.0f);
            setParameter(processor, ParamIDs::glide, 0.04f);
            setParameter(processor, ParamIDs::filterCutoff, 300.0f);
            setParameter(processor, ParamIDs::filterEnvAmount, 0.6f);
            setParameter(processor, ParamIDs::filterDecay, 0.18f);
            setParameter(processor, ParamIDs::filterSustain, 0.0f);
            setParameter(processor, ParamIDs::filterResonance, 0.45f);
            setParameter(processor, ParamIDs::ampRelease, 0.1f);
            setParameter(processor, ParamIDs::lfoDepth, 0.0f);
            setParameter(processor, ParamIDs::chorusMix, 0.0f);
            setParameter(processor, ParamIDs::macroSpace, 0.1f);
        }

        juce::MidiBuffer midi;
        for (const auto& e : events)
        {
            const auto onSample = static_cast<int>(e.startSeconds * sampleRate) - pos;
            const auto offSample = static_cast<int>((e.startSeconds + e.lengthSeconds) * sampleRate) - pos;
            if (onSample >= 0 && onSample < blockSize)
                midi.addEvent(juce::MidiMessage::noteOn(1, e.note, static_cast<juce::uint8>(100)), onSample);
            if (offSample >= 0 && offSample < blockSize)
                midi.addEvent(juce::MidiMessage::noteOff(1, e.note), offSample);
        }

        processor.processBlock(block, midi);
        const int count = std::min(blockSize, totalSamples - pos);
        for (int ch = 0; ch < 2; ++ch)
            output.copyFrom(ch, pos, block, ch, 0, count);
    }

    const juce::File file = juce::File::getCurrentWorkingDirectory().getChildFile("TGBox_demo.wav");
    file.deleteFile();
    juce::WavAudioFormat wav;
    std::unique_ptr<juce::AudioFormatWriter> writer(
        wav.createWriterFor(new juce::FileOutputStream(file), sampleRate, 2, 24, {}, 0));
    REQUIRE(writer != nullptr);
    REQUIRE(writer->writeFromAudioSampleBuffer(output, 0, totalSamples));

    const float peak = output.getMagnitude(0, totalSamples);
    INFO("Peak level: " << juce::Decibels::gainToDecibels(peak) << " dBFS");
    CHECK(peak < 1.0f);
    WARN("Demo written to " << file.getFullPathName() << ", peak "
                            << juce::Decibels::gainToDecibels(peak) << " dBFS");
}

// Hidden test (run with: PluginTests "[.screenshot]"): saves the editor as TGBox_editor.png.
TEST_CASE("Render editor screenshot", "[.screenshot]")
{
    juce::ScopedJuceInitialiser_GUI juceInit;
    PluginAudioProcessor processor;
    std::unique_ptr<juce::AudioProcessorEditor> editor(processor.createEditor());
    REQUIRE(editor != nullptr);

    const auto image = editor->createComponentSnapshot(editor->getLocalBounds(), true, 2.0f);
    const juce::File file = juce::File::getCurrentWorkingDirectory().getChildFile("TGBox_editor.png");
    file.deleteFile();
    juce::FileOutputStream stream(file);
    REQUIRE(stream.openedOk());
    juce::PNGImageFormat png;
    REQUIRE(png.writeImageToStream(image, stream));
}
