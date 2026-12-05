#include "PluginProcessor.h"
#include "PluginEditor.h"

#include "Parameters.h"
#include "Utf8.h"

#include <memory>

namespace
{
std::unique_ptr<juce::AudioParameterFloat> makeFloat(const char* id,
                                                     const juce::String& name,
                                                     juce::NormalisableRange<float> range,
                                                     float defaultValue,
                                                     const juce::String& label = {})
{
    return std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID(id, 1), name, range, defaultValue,
        juce::AudioParameterFloatAttributes().withLabel(label));
}

std::unique_ptr<juce::AudioParameterFloat> makeShape(const char* id, const juce::String& name)
{
    // Shows the waveform name at the four corners and "A/B" while morphing in between.
    auto toText = [](float value, int) {
        static const char* const names[] = { "Sinus", "Dreieck", "Säge", "Rechteck" };
        const int lower = juce::jlimit(0, 3, static_cast<int>(value + 0.05f));
        const float offset = value - static_cast<float>(lower);
        if (std::abs(offset) < 0.05f || lower == 3)
            return utf8(names[lower]);
        return utf8(names[lower]) + "/" + utf8(names[lower + 1]);
    };

    return std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID(id, 1), name, juce::NormalisableRange<float>(0.0f, 3.0f, 0.001f), 2.0f,
        juce::AudioParameterFloatAttributes().withStringFromValueFunction(toText));
}

std::unique_ptr<juce::AudioParameterFloat> makeTime(const char* id, const juce::String& name,
                                                    float minSeconds, float maxSeconds, float defaultSeconds)
{
    return makeFloat(id, name, juce::NormalisableRange<float>(minSeconds, maxSeconds, 0.001f, 0.35f),
                     defaultSeconds, "s");
}

std::unique_ptr<juce::AudioParameterFloat> makePercent(const char* id, const juce::String& name, float defaultValue)
{
    return makeFloat(id, name, juce::NormalisableRange<float>(0.0f, 1.0f, 0.001f), defaultValue);
}

juce::ADSR::Parameters toEnvelope(const std::atomic<float>* attack, const std::atomic<float>* decay,
                                  const std::atomic<float>* sustain, const std::atomic<float>* release) noexcept
{
    return { attack->load(), decay->load(), sustain->load(), release->load() };
}
} // namespace

PluginAudioProcessor::PluginAudioProcessor()
    : AudioProcessor(
          BusesProperties()
              .withOutput("Output", juce::AudioChannelSet::stereo(), true)
      ),
      apvts(*this, nullptr, "PARAMETERS", createParameterLayout())
{
    auto pointer = [this](const char* id) {
        auto* value = apvts.getRawParameterValue(id);
        jassert(value != nullptr);
        return value;
    };

    params.osc1Shape = pointer(ParamIDs::osc1Shape);
    params.osc2Shape = pointer(ParamIDs::osc2Shape);
    params.osc2Octave = pointer(ParamIDs::osc2Octave);
    params.osc2Detune = pointer(ParamIDs::osc2Detune);
    params.oscMix = pointer(ParamIDs::oscMix);
    params.noiseLevel = pointer(ParamIDs::noiseLevel);
    params.filterCutoff = pointer(ParamIDs::filterCutoff);
    params.filterResonance = pointer(ParamIDs::filterResonance);
    params.filterEnvAmount = pointer(ParamIDs::filterEnvAmount);
    params.filterAttack = pointer(ParamIDs::filterAttack);
    params.filterDecay = pointer(ParamIDs::filterDecay);
    params.filterSustain = pointer(ParamIDs::filterSustain);
    params.filterRelease = pointer(ParamIDs::filterRelease);
    params.ampAttack = pointer(ParamIDs::ampAttack);
    params.ampDecay = pointer(ParamIDs::ampDecay);
    params.ampSustain = pointer(ParamIDs::ampSustain);
    params.ampRelease = pointer(ParamIDs::ampRelease);
    params.velocity = pointer(ParamIDs::velocity);
    params.lfoRate = pointer(ParamIDs::lfoRate);
    params.lfoDepth = pointer(ParamIDs::lfoDepth);
    params.lfoTarget = pointer(ParamIDs::lfoTarget);
    params.chorusMix = pointer(ParamIDs::chorusMix);
    params.reverbMix = pointer(ParamIDs::reverbMix);
    params.macroCharacter = pointer(ParamIDs::macroCharacter);
    params.macroSpace = pointer(ParamIDs::macroSpace);
    params.glide = pointer(ParamIDs::glide);
    params.playMode = pointer(ParamIDs::playMode);
    params.gain = pointer(ParamIDs::gain);

    for (int i = 0; i < numVoices; ++i)
        synth.addVoice(new SynthVoice(sharedVoiceState));

    synth.addSound(new SynthSound());
}

juce::AudioProcessorValueTreeState::ParameterLayout PluginAudioProcessor::createParameterLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;

    // Oscillators
    // Shape morphs continuously: 0 sine, 1 triangle, 2 saw, 3 square.
    layout.add(makeShape(ParamIDs::osc1Shape, "Oszillator 1 Form"));
    layout.add(makeShape(ParamIDs::osc2Shape, "Oszillator 2 Form"));
    layout.add(std::make_unique<juce::AudioParameterInt>(
        juce::ParameterID(ParamIDs::osc2Octave, 1), "Oszillator 2 Oktave", -2, 2, 0));
    layout.add(makeFloat(ParamIDs::osc2Detune, "Oszillator 2 Verstimmung",
                         juce::NormalisableRange<float>(-100.0f, 100.0f, 0.1f), 7.0f, "ct"));
    layout.add(makePercent(ParamIDs::oscMix, "Oszillator-Mix", 0.5f));
    layout.add(makePercent(ParamIDs::noiseLevel, "Rauschen", 0.0f));

    // Filter
    layout.add(makeFloat(ParamIDs::filterCutoff, "Filter Cutoff",
                         juce::NormalisableRange<float>(20.0f, 20000.0f, 0.1f, 0.25f), 2500.0f, "Hz"));
    layout.add(makePercent(ParamIDs::filterResonance, "Filter Resonanz", 0.2f));
    layout.add(makeFloat(ParamIDs::filterEnvAmount, utf8("Filter H\u00fcllkurve"),
                         juce::NormalisableRange<float>(-1.0f, 1.0f, 0.001f), 0.35f));
    layout.add(makeTime(ParamIDs::filterAttack, "Filter Attack", 0.001f, 5.0f, 0.005f));
    layout.add(makeTime(ParamIDs::filterDecay, "Filter Decay", 0.005f, 5.0f, 0.5f));
    layout.add(makePercent(ParamIDs::filterSustain, "Filter Sustain", 0.3f));
    layout.add(makeTime(ParamIDs::filterRelease, "Filter Release", 0.005f, 8.0f, 0.5f));

    // Amplifier
    layout.add(makeTime(ParamIDs::ampAttack, "Attack", 0.001f, 5.0f, 0.005f));
    layout.add(makeTime(ParamIDs::ampDecay, "Decay", 0.005f, 5.0f, 0.4f));
    layout.add(makePercent(ParamIDs::ampSustain, "Sustain", 0.8f));
    layout.add(makeTime(ParamIDs::ampRelease, "Release", 0.005f, 8.0f, 0.4f));
    layout.add(makePercent(ParamIDs::velocity, "Anschlagdynamik", 0.7f));

    // Modulation
    layout.add(makeFloat(ParamIDs::lfoRate, "LFO Tempo",
                         juce::NormalisableRange<float>(0.05f, 20.0f, 0.001f, 0.35f), 5.0f, "Hz"));
    layout.add(makePercent(ParamIDs::lfoDepth, "LFO Tiefe", 0.0f));
    layout.add(std::make_unique<juce::AudioParameterChoice>(
        juce::ParameterID(ParamIDs::lfoTarget, 1), "LFO Ziel",
        juce::StringArray { utf8("Tonhöhe"), "Filter", utf8("Lautstärke") }, 0));

    // Effects
    layout.add(makePercent(ParamIDs::chorusMix, "Chorus", 0.0f));
    layout.add(makePercent(ParamIDs::reverbMix, "Hall", 0.0f));

    // Macros: "Charakter" is neutral at 0.5 (darker below, brighter and sharper above);
    // "Raum" adds reverb, a larger room and chorus on top of the effect knobs.
    layout.add(makePercent(ParamIDs::macroCharacter, "Charakter", 0.5f));
    layout.add(makePercent(ParamIDs::macroSpace, "Raum", 0.0f));

    // Performance and output
    layout.add(makeTime(ParamIDs::glide, "Glide", 0.0f, 2.0f, 0.0f));
    layout.add(std::make_unique<juce::AudioParameterChoice>(
        juce::ParameterID(ParamIDs::playMode, 1), "Spielmodus", juce::StringArray { "Poly", "Mono" }, 0));
    layout.add(makeFloat(ParamIDs::gain, utf8("Lautst\u00e4rke"),
                         juce::NormalisableRange<float>(-60.0f, 6.0f, 0.1f), -6.0f, "dB"));

    return layout;
}

VoiceSettings PluginAudioProcessor::readVoiceSettings() const noexcept
{
    VoiceSettings settings;
    settings.osc1Shape = params.osc1Shape->load();
    settings.osc2Shape = params.osc2Shape->load();
    settings.osc2Octave = juce::roundToInt(params.osc2Octave->load());
    settings.osc2DetuneCents = params.osc2Detune->load();
    settings.oscMix = params.oscMix->load();
    settings.noiseLevel = params.noiseLevel->load();
    settings.filterCutoffHz = params.filterCutoff->load();
    settings.filterResonance = params.filterResonance->load();
    settings.filterEnvAmount = params.filterEnvAmount->load();
    settings.filterEnvelope = toEnvelope(params.filterAttack, params.filterDecay,
                                         params.filterSustain, params.filterRelease);
    settings.ampEnvelope = toEnvelope(params.ampAttack, params.ampDecay, params.ampSustain, params.ampRelease);
    settings.velocitySensitivity = params.velocity->load();
    settings.glideSeconds = params.glide->load();
    settings.lfoRateHz = params.lfoRate->load();
    settings.lfoDepth = params.lfoDepth->load();
    settings.lfoTarget = static_cast<LfoTarget>(juce::jlimit(0, 2, juce::roundToInt(params.lfoTarget->load())));

    // Macro "Charakter": -1 (dark, soft) .. +1 (bright, resonant, punchy filter envelope).
    const float character = 2.0f * params.macroCharacter->load() - 1.0f;
    settings.filterCutoffHz = juce::jlimit(20.0f, 20000.0f, settings.filterCutoffHz * std::exp2(2.5f * character));
    settings.filterResonance = juce::jlimit(0.0f, 1.0f, settings.filterResonance + 0.25f * juce::jmax(0.0f, character));
    settings.filterEnvAmount = juce::jlimit(-1.0f, 1.0f, settings.filterEnvAmount + 0.25f * character);
    return settings;
}

void PluginAudioProcessor::updateEffects() noexcept
{
    const float space = params.macroSpace->load();
    const float reverbAmount = juce::jlimit(0.0f, 1.0f, params.reverbMix->load() + 0.5f * space);

    chorus.setMix(juce::jlimit(0.0f, 1.0f, params.chorusMix->load() + 0.4f * space));

    juce::Reverb::Parameters reverbParameters;
    reverbParameters.roomSize = 0.5f + 0.45f * space;
    reverbParameters.damping = 0.45f;
    reverbParameters.width = 1.0f;
    reverbParameters.wetLevel = 0.45f * reverbAmount;
    reverbParameters.dryLevel = 1.0f - 0.4f * reverbAmount;
    reverb.setParameters(reverbParameters);
}

const juce::String PluginAudioProcessor::getName() const
{
    return "TGBoxSynthesizer";
}

bool PluginAudioProcessor::acceptsMidi() const
{
    return true;
}

bool PluginAudioProcessor::producesMidi() const
{
    return false;
}

bool PluginAudioProcessor::isMidiEffect() const
{
    return false;
}

double PluginAudioProcessor::getTailLengthSeconds() const
{
    constexpr double reverbTailSeconds = 4.0;
    return static_cast<double>(params.ampRelease->load()) + reverbTailSeconds;
}

int PluginAudioProcessor::getNumPrograms()
{
    return 1;
}

int PluginAudioProcessor::getCurrentProgram()
{
    return 0;
}

void PluginAudioProcessor::setCurrentProgram(int index)
{
    juce::ignoreUnused(index);
}

const juce::String PluginAudioProcessor::getProgramName(int index)
{
    juce::ignoreUnused(index);
    return {};
}

void PluginAudioProcessor::changeProgramName(int index, const juce::String& newName)
{
    juce::ignoreUnused(index, newName);
}

void PluginAudioProcessor::prepareToPlay(double sampleRate, int samplesPerBlock)
{
    synth.setCurrentPlaybackSampleRate(sampleRate);

    const auto settings = readVoiceSettings();
    for (int i = 0; i < synth.getNumVoices(); ++i)
    {
        if (auto* voice = dynamic_cast<SynthVoice*>(synth.getVoice(i)))
        {
            voice->setSettings(settings);
            voice->prepareToPlay(sampleRate);
        }
    }

    chorus.prepare(sampleRate, samplesPerBlock);
    reverb.setSampleRate(sampleRate);
    reverb.reset();
    updateEffects();

    masterGain.reset(sampleRate, 0.02);
    masterGain.setCurrentAndTargetValue(juce::Decibels::decibelsToGain(params.gain->load(), -60.0f));
}

void PluginAudioProcessor::releaseResources()
{
}

bool PluginAudioProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const
{
    return layouts.getMainOutputChannelSet() == juce::AudioChannelSet::mono()
        || layouts.getMainOutputChannelSet() == juce::AudioChannelSet::stereo();
}

void PluginAudioProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages)
{
    juce::ScopedNoDenormals noDenormals;

    buffer.clear();
    keyboardState.processNextMidiBuffer(midiMessages, 0, buffer.getNumSamples(), true);

    const auto settings = readVoiceSettings();
    for (int i = 0; i < synth.getNumVoices(); ++i)
    {
        if (auto* voice = dynamic_cast<SynthVoice*>(synth.getVoice(i)))
            voice->setSettings(settings);
    }

    synth.setMonophonic(juce::roundToInt(params.playMode->load()) == 1);
    synth.renderNextBlock(buffer, midiMessages, 0, buffer.getNumSamples());

    updateEffects();
    chorus.process(buffer);
    if (buffer.getNumChannels() >= 2)
        reverb.processStereo(buffer.getWritePointer(0), buffer.getWritePointer(1), buffer.getNumSamples());
    else
        reverb.processMono(buffer.getWritePointer(0), buffer.getNumSamples());

    masterGain.setTargetValue(juce::Decibels::decibelsToGain(params.gain->load(), -60.0f));
    masterGain.applyGain(buffer, buffer.getNumSamples());
}

bool PluginAudioProcessor::hasEditor() const
{
    return true;
}

juce::AudioProcessorEditor* PluginAudioProcessor::createEditor()
{
    return new PluginAudioProcessorEditor(*this);
}

void PluginAudioProcessor::getStateInformation(juce::MemoryBlock& destData)
{
    const auto state = apvts.copyState();
    const std::unique_ptr<juce::XmlElement> xml(state.createXml());
    if (xml != nullptr)
    {
        copyXmlToBinary(*xml, destData);
    }
}

void PluginAudioProcessor::setStateInformation(const void* data, int sizeInBytes)
{
    const std::unique_ptr<juce::XmlElement> xmlState(getXmlFromBinary(data, sizeInBytes));
    if (xmlState != nullptr && xmlState->hasTagName(apvts.state.getType()))
    {
        apvts.replaceState(juce::ValueTree::fromXml(*xmlState));
    }
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new PluginAudioProcessor();
}