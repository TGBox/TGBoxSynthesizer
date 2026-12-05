#include "PluginEditor.h"
#include "PluginProcessor.h"

namespace
{
void configureRotarySlider(juce::Slider& slider, juce::Label& label, const juce::String& text, juce::Component& parent)
{
    slider.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
    slider.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 72, 20);
    slider.setColour(juce::Slider::rotarySliderFillColourId, juce::Colour(0xff7aa2f7));
    slider.setColour(juce::Slider::thumbColourId, juce::Colour(0xffbb9af7));
    slider.setColour(juce::Slider::textBoxTextColourId, juce::Colour(0xffc0caf5));
    slider.setColour(juce::Slider::textBoxOutlineColourId, juce::Colour(0xff414868));
    parent.addAndMakeVisible(slider);

    label.setText(text, juce::dontSendNotification);
    label.setJustificationType(juce::Justification::centred);
    label.setColour(juce::Label::textColourId, juce::Colour(0xffa9b1d6));
    parent.addAndMakeVisible(label);
}
} // namespace

PluginAudioProcessorEditor::PluginAudioProcessorEditor(PluginAudioProcessor& p)
    : AudioProcessorEditor(&p),
      audioProcessor(p)
      ,
      keyboardComponent(p.keyboardState, juce::MidiKeyboardComponent::horizontalKeyboard)
{
    titleLabel.setText("TGBoxSynthesizer", juce::dontSendNotification);
    titleLabel.setFont(juce::FontOptions(20.0f, juce::Font::bold));
    titleLabel.setColour(juce::Label::textColourId, juce::Colour(0xff7aa2f7));
    addAndMakeVisible(titleLabel);

    subtitleLabel.setText("Polyphonic Synthesizer (VST3 / AU / Standalone)", juce::dontSendNotification);
    subtitleLabel.setFont(juce::FontOptions(12.0f));
    subtitleLabel.setColour(juce::Label::textColourId, juce::Colour(0xff73daca));
    addAndMakeVisible(subtitleLabel);

    configureRotarySlider(gainSlider, gainLabel, "Gain", *this);
    configureRotarySlider(attackSlider, attackLabel, "Attack", *this);
    configureRotarySlider(decaySlider, decayLabel, "Decay", *this);
    configureRotarySlider(sustainSlider, sustainLabel, "Sustain", *this);
    configureRotarySlider(releaseSlider, releaseLabel, "Release", *this);

    addAndMakeVisible(keyboardComponent);

    gainAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
        audioProcessor.apvts, "gain", gainSlider);
    attackAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
        audioProcessor.apvts, "attack", attackSlider);
    decayAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
        audioProcessor.apvts, "decay", decaySlider);
    sustainAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
        audioProcessor.apvts, "sustain", sustainSlider);
    releaseAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
        audioProcessor.apvts, "release", releaseSlider);

    setSize(620, 360);

    setResizable(true, true);
    setResizeLimits(360, 260, 960, 680);
}

void PluginAudioProcessorEditor::paint(juce::Graphics& g)
{
    g.fillAll(juce::Colour(0xff1a1b26));

    auto headerBounds = getLocalBounds().removeFromTop(64);
    g.setColour(juce::Colour(0xff24283b));
    g.fillRect(headerBounds);

    g.setColour(juce::Colour(0xff414868));
    g.drawLine(0.0f, 64.0f, static_cast<float>(getWidth()), 64.0f, 1.0f);
}

void PluginAudioProcessorEditor::resized()
{
    auto area = getLocalBounds();
    auto header = area.removeFromTop(64).reduced(16, 10);
    titleLabel.setBounds(header.removeFromTop(24));
    subtitleLabel.setBounds(header);

    auto content = area.reduced(16);

    auto keyboardArea = content.removeFromBottom(84);
    keyboardComponent.setBounds(keyboardArea);
    content.removeFromBottom(10);

    const int numControls = 5;
    const int colWidth = content.getWidth() / numControls;

    auto layoutControl = [colWidth](juce::Rectangle<int>& row, juce::Label& lbl, juce::Slider& sld) {
        auto col = row.removeFromLeft(colWidth).reduced(4);
        lbl.setBounds(col.removeFromTop(22));
        sld.setBounds(col);
    };

    layoutControl(content, gainLabel, gainSlider);
    layoutControl(content, attackLabel, attackSlider);
    layoutControl(content, decayLabel, decaySlider);
    layoutControl(content, sustainLabel, sustainSlider);
    layoutControl(content, releaseLabel, releaseSlider);
}