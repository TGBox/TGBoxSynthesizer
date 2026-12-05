#pragma once

#include <juce_audio_basics/juce_audio_basics.h>

/**
 * juce::Synthesiser that can switch between polyphonic and monophonic (last-note) play.
 * In mono mode every note reuses the first voice, so envelopes continue legato and glide
 * always starts from the previous pitch.
 */
class MonoPolySynthesiser : public juce::Synthesiser
{
public:
    /** Call from the audio thread only, e.g. once per processBlock. */
    void setMonophonic(bool shouldBeMono) noexcept { monophonic = shouldBeMono; }

    bool isMonophonic() const noexcept { return monophonic; }

protected:
    juce::SynthesiserVoice* findFreeVoice(juce::SynthesiserSound* sound,
                                          int midiChannel,
                                          int midiNoteNumber,
                                          bool stealIfNoneAvailable) const override
    {
        if (monophonic && getNumVoices() > 0)
            return getVoice(0);

        return juce::Synthesiser::findFreeVoice(sound, midiChannel, midiNoteNumber, stealIfNoneAvailable);
    }

private:
    bool monophonic = false;
};
