#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_audio_utils/juce_audio_utils.h>
#include <juce_gui_basics/juce_gui_basics.h>

#include <memory>
#include <vector>

#include "PluginProcessor.h"

/**
 * Plugin editor: controls grouped along the signal flow (oscillators, filter,
 * amplifier, performance) plus an on-screen keyboard. Resizable.
 */
class PluginAudioProcessorEditor : public juce::AudioProcessorEditor
{
public:
    explicit PluginAudioProcessorEditor(PluginAudioProcessor&);
    ~PluginAudioProcessorEditor() override = default;

    void paint(juce::Graphics&) override;
    void resized() override;

private:
    /** One parameter control: a rotary slider or, for choice parameters, a combo box. */
    struct Control
    {
        juce::Slider slider;
        juce::ComboBox comboBox;
        juce::Label label;
        bool isChoice = false;
    };

    /** A titled panel holding a consecutive range of controls. */
    struct Group
    {
        juce::String title;
        int firstControl = 0;
        int numControls = 0;
        juce::Rectangle<int> bounds;
    };

    void addGroup(const juce::String& title, std::initializer_list<std::pair<const char*, juce::String>> parameters);
    void layoutRow(juce::Rectangle<int> row, int firstGroup, int numGroups);

    PluginAudioProcessor& audioProcessor;

    juce::Label titleLabel;
    juce::MidiKeyboardComponent keyboardComponent;
    std::vector<std::unique_ptr<Control>> controls;
    std::vector<Group> groups;

    // Declared after the controls so attachments are destroyed first (reverse order).
    std::vector<std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment>> sliderAttachments;
    std::vector<std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment>> comboAttachments;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(PluginAudioProcessorEditor)
};
