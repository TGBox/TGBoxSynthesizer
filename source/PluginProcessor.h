#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_audio_utils/juce_audio_utils.h>
#include "dsp/MonoPolySynthesiser.h"
#include "dsp/StereoChorus.h"
#include "dsp/SynthVoice.h"

/**
 * Main JUCE AudioProcessor handling DSP/MIDI processing and APVTS parameter state.
 */
class PluginAudioProcessor : public juce::AudioProcessor
{
public:
    PluginAudioProcessor();
    ~PluginAudioProcessor() override = default;

    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;

    bool isBusesLayoutSupported(const BusesLayout& layouts) const override;

    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using AudioProcessor::processBlock;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override;

    const juce::String getName() const override;

    bool acceptsMidi() const override;
    bool producesMidi() const override;
    bool isMidiEffect() const override;
    double getTailLengthSeconds() const override;

    int getNumPrograms() override;
    int getCurrentProgram() override;
    void setCurrentProgram(int index) override;
    const juce::String getProgramName(int index) override;
    void changeProgramName(int index, const juce::String& newName) override;

    void getStateInformation(juce::MemoryBlock& destData) override;
    void setStateInformation(const void* data, int sizeInBytes) override;

    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

    juce::AudioProcessorValueTreeState apvts;
    juce::MidiKeyboardState keyboardState;

    static constexpr int numVoices = 16;

    /** Reads the current parameter values into the settings every voice uses. */
    VoiceSettings readVoiceSettings() const noexcept;

private:
    /** Raw parameter values, cached once so the audio thread never looks up IDs by string. */
    struct ParameterPointers
    {
        std::atomic<float>* osc1Shape = nullptr;
        std::atomic<float>* osc2Shape = nullptr;
        std::atomic<float>* osc2Octave = nullptr;
        std::atomic<float>* osc2Detune = nullptr;
        std::atomic<float>* oscMix = nullptr;
        std::atomic<float>* noiseLevel = nullptr;
        std::atomic<float>* filterCutoff = nullptr;
        std::atomic<float>* filterResonance = nullptr;
        std::atomic<float>* filterEnvAmount = nullptr;
        std::atomic<float>* filterAttack = nullptr;
        std::atomic<float>* filterDecay = nullptr;
        std::atomic<float>* filterSustain = nullptr;
        std::atomic<float>* filterRelease = nullptr;
        std::atomic<float>* ampAttack = nullptr;
        std::atomic<float>* ampDecay = nullptr;
        std::atomic<float>* ampSustain = nullptr;
        std::atomic<float>* ampRelease = nullptr;
        std::atomic<float>* velocity = nullptr;
        std::atomic<float>* lfoRate = nullptr;
        std::atomic<float>* lfoDepth = nullptr;
        std::atomic<float>* lfoTarget = nullptr;
        std::atomic<float>* chorusMix = nullptr;
        std::atomic<float>* reverbMix = nullptr;
        std::atomic<float>* macroCharacter = nullptr;
        std::atomic<float>* macroSpace = nullptr;
        std::atomic<float>* glide = nullptr;
        std::atomic<float>* playMode = nullptr;
        std::atomic<float>* gain = nullptr;
    };

    ParameterPointers params;
    SharedVoiceState sharedVoiceState;
    MonoPolySynthesiser synth;
    juce::SmoothedValue<float> masterGain;
    StereoChorus chorus;
    juce::Reverb reverb;

    /** Applies chorus and reverb mix values, including the "Raum" macro. */
    void updateEffects() noexcept;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(PluginAudioProcessor)
};