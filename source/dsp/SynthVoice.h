#pragma once

#include <juce_audio_basics/juce_audio_basics.h>

#include "Oscillator.h"
#include "WarmLadderFilter.h"

#include <cmath>

/** Sound parameters handed to every voice once per audio block (plain data, no allocation). */
struct VoiceSettings
{
    float osc1Shape = 2.0f; // 0 sine, 1 triangle, 2 saw, 3 square
    float osc2Shape = 2.0f;
    int osc2Octave = 0;
    float osc2DetuneCents = 7.0f;
    float oscMix = 0.5f;
    float noiseLevel = 0.0f;

    float filterCutoffHz = 2000.0f;
    float filterResonance = 0.2f;
    float filterEnvAmount = 0.4f; // -1..1, scaled to +/- filterEnvOctaves
    juce::ADSR::Parameters filterEnvelope { 0.005f, 0.4f, 0.3f, 0.4f };

    juce::ADSR::Parameters ampEnvelope { 0.01f, 0.3f, 0.8f, 0.4f };
    float velocitySensitivity = 0.7f;

    float glideSeconds = 0.0f;
};

/** State shared by all voices of one synth; touched only on the audio thread. */
struct SharedVoiceState
{
    double lastNoteHz = 0.0;
};

/** Sound descriptor accepted by SynthVoice. */
class SynthSound : public juce::SynthesiserSound
{
public:
    bool appliesToNote(int) override { return true; }
    bool appliesToChannel(int) override { return true; }
};

/**
 * Subtractive synth voice: two morphing PolyBLEP oscillators plus noise, a warm ladder lowpass
 * with its own envelope, an amplitude envelope, velocity, pitch bend and glide.
 */
class SynthVoice : public juce::SynthesiserVoice
{
public:
    static constexpr float filterEnvOctaves = 6.0f;
    static constexpr float pitchBendSemitones = 2.0f;
    static constexpr float filterKeyTracking = 0.5f;
    static constexpr float voiceLevel = 0.2f;

    explicit SynthVoice(SharedVoiceState& sharedStateToUse) : sharedState(sharedStateToUse) {}

    bool canPlaySound(juce::SynthesiserSound* sound) override
    {
        return dynamic_cast<SynthSound*>(sound) != nullptr;
    }

    void prepareToPlay(double sampleRate)
    {
        ampEnvelope.setSampleRate(sampleRate);
        filterEnvelope.setSampleRate(sampleRate);
        filter.prepare(sampleRate);

        constexpr double smoothingSeconds = 0.02;
        cutoffSmoothed.reset(sampleRate, smoothingSeconds);
        mixSmoothed.reset(sampleRate, smoothingSeconds);
        noiseSmoothed.reset(sampleRate, smoothingSeconds);
        shape1Smoothed.reset(sampleRate, smoothingSeconds);
        shape2Smoothed.reset(sampleRate, smoothingSeconds);
        shape1Smoothed.setCurrentAndTargetValue(settings.osc1Shape);
        shape2Smoothed.setCurrentAndTargetValue(settings.osc2Shape);
        cutoffSmoothed.setCurrentAndTargetValue(settings.filterCutoffHz);
        mixSmoothed.setCurrentAndTargetValue(settings.oscMix);
        noiseSmoothed.setCurrentAndTargetValue(settings.noiseLevel);
        frequencyHz.setCurrentAndTargetValue(440.0f);
    }

    void setSettings(const VoiceSettings& newSettings) noexcept
    {
        settings = newSettings;
        shape1Smoothed.setTargetValue(settings.osc1Shape);
        shape2Smoothed.setTargetValue(settings.osc2Shape);
        filter.setResonance(settings.filterResonance);
        ampEnvelope.setParameters(settings.ampEnvelope);
        filterEnvelope.setParameters(settings.filterEnvelope);
        cutoffSmoothed.setTargetValue(settings.filterCutoffHz);
        mixSmoothed.setTargetValue(settings.oscMix);
        noiseSmoothed.setTargetValue(settings.noiseLevel);
    }

    void startNote(int midiNoteNumber, float velocity, juce::SynthesiserSound*, int pitchWheelPosition) override
    {
        const auto targetHz = static_cast<float>(juce::MidiMessage::getMidiNoteInHertz(midiNoteNumber));
        const bool wasSounding = ampEnvelope.isActive();
        const double glideStartHz = wasSounding ? frequencyHz.getCurrentValue() : sharedState.lastNoteHz;

        frequencyHz.reset(getSampleRate(), settings.glideSeconds);
        if (settings.glideSeconds > 0.0f && glideStartHz > 0.0)
            frequencyHz.setCurrentAndTargetValue(static_cast<float>(glideStartHz));
        else
            frequencyHz.setCurrentAndTargetValue(targetHz);
        frequencyHz.setTargetValue(targetHz);
        sharedState.lastNoteHz = targetHz;

        keyTrackingFactor = std::exp2(filterKeyTracking * static_cast<float>(midiNoteNumber - 60) / 12.0f);
        velocityGain = 1.0f - settings.velocitySensitivity + settings.velocitySensitivity * velocity;
        pitchWheelMoved(pitchWheelPosition);

        if (! wasSounding)
            filter.reset();

        ampEnvelope.noteOn();
        filterEnvelope.noteOn();
    }

    void stopNote(float, bool allowTailOff) override
    {
        if (allowTailOff)
        {
            ampEnvelope.noteOff();
            filterEnvelope.noteOff();
            return;
        }

        // Hard stop (voice stealing / mono retrigger): keep envelope levels so a new note
        // started on this voice continues smoothly from the current level.
        clearCurrentNote();
    }

    void pitchWheelMoved(int newPitchWheelValue) override
    {
        const float normalised = static_cast<float>(newPitchWheelValue - 8192) / 8192.0f;
        pitchBendFactor = std::exp2(normalised * pitchBendSemitones / 12.0f);
    }

    void controllerMoved(int, int) override {}

    void renderNextBlock(juce::AudioBuffer<float>& outputBuffer, int startSample, int numSamples) override
    {
        if (! isVoiceActive())
        {
            // A hard-stopped voice that was not restarted right away starts fresh next time.
            ampEnvelope.reset();
            filterEnvelope.reset();
            return;
        }

        const double sampleRate = getSampleRate();
        const float detuneFactor = std::exp2(static_cast<float>(settings.osc2Octave)
                                             + settings.osc2DetuneCents / 1200.0f);

        for (int i = 0; i < numSamples; ++i)
        {
            const double baseHz = static_cast<double>(frequencyHz.getNextValue() * pitchBendFactor);
            const float mix = mixSmoothed.getNextValue();
            const float noise = noiseSmoothed.getNextValue();
            osc1.setShape(shape1Smoothed.getNextValue());
            osc2.setShape(shape2Smoothed.getNextValue());

            const float oscillators = (1.0f - mix) * osc1.process(baseHz / sampleRate)
                                    + mix * osc2.process(baseHz * detuneFactor / sampleRate);
            const float source = oscillators + noise * (random.nextFloat() * 2.0f - 1.0f);

            const float filterEnv = filterEnvelope.getNextSample();
            const float cutoff = cutoffSmoothed.getNextValue() * keyTrackingFactor
                               * std::exp2(settings.filterEnvAmount * filterEnv * filterEnvOctaves);
            filter.setCutoff(cutoff);

            const float sample = filter.process(source) * ampEnvelope.getNextSample() * velocityGain * voiceLevel;

            for (int channel = 0; channel < outputBuffer.getNumChannels(); ++channel)
                outputBuffer.addSample(channel, startSample + i, sample);

            if (! ampEnvelope.isActive())
            {
                clearCurrentNote();
                break;
            }
        }
    }

private:
    SharedVoiceState& sharedState;
    VoiceSettings settings;

    Oscillator osc1;
    Oscillator osc2;
    WarmLadderFilter filter;
    juce::ADSR ampEnvelope;
    juce::ADSR filterEnvelope;
    juce::Random random;

    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Multiplicative> frequencyHz { 440.0f };
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Multiplicative> cutoffSmoothed { 2000.0f };
    juce::SmoothedValue<float> mixSmoothed;
    juce::SmoothedValue<float> noiseSmoothed;
    juce::SmoothedValue<float> shape1Smoothed;
    juce::SmoothedValue<float> shape2Smoothed;

    float pitchBendFactor = 1.0f;
    float keyTrackingFactor = 1.0f;
    float velocityGain = 1.0f;
};
