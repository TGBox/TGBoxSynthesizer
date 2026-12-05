#include "PluginEditor.h"
#include "Parameters.h"
#include "PluginProcessor.h"
#include "Utf8.h"

namespace Palette
{
const juce::Colour background { 0xff1a1b26 };
const juce::Colour panel { 0xff24283b };
const juce::Colour outline { 0xff414868 };
const juce::Colour accent { 0xff7aa2f7 };
const juce::Colour thumb { 0xffbb9af7 };
const juce::Colour text { 0xffc0caf5 };
const juce::Colour textDim { 0xffa9b1d6 };
} // namespace Palette

namespace
{
constexpr int headerHeight = 48;
constexpr int keyboardHeight = 80;
constexpr int groupTitleHeight = 22;
constexpr int labelHeight = 18;
} // namespace

PluginAudioProcessorEditor::PluginAudioProcessorEditor(PluginAudioProcessor& p)
    : AudioProcessorEditor(&p),
      audioProcessor(p),
      keyboardComponent(p.keyboardState, juce::MidiKeyboardComponent::horizontalKeyboard)
{
    titleLabel.setText("TGBoxSynthesizer", juce::dontSendNotification);
    titleLabel.setFont(juce::FontOptions(20.0f, juce::Font::bold));
    titleLabel.setColour(juce::Label::textColourId, Palette::accent);
    addAndMakeVisible(titleLabel);

    // Global controls first, then the signal flow left to right, top to bottom.
    addGroup("Makros", { { ParamIDs::macroCharacter, "Charakter" },
                         { ParamIDs::macroSpace, "Raum" } });
    addGroup("Spiel", { { ParamIDs::playMode, "Modus" },
                        { ParamIDs::glide, "Glide" },
                        { ParamIDs::gain, utf8("Lautstärke") } });
    addGroup("Oszillatoren", { { ParamIDs::osc1Shape, "Form 1" },
                               { ParamIDs::osc2Shape, "Form 2" },
                               { ParamIDs::osc2Octave, "Oktave 2" },
                               { ParamIDs::osc2Detune, "Stimmung" },
                               { ParamIDs::oscMix, "Mix 1/2" },
                               { ParamIDs::noiseLevel, "Rauschen" } });
    addGroup("Filter", { { ParamIDs::filterCutoff, "Cutoff" },
                         { ParamIDs::filterResonance, "Resonanz" },
                         { ParamIDs::filterEnvAmount, utf8("Hüllkurve") },
                         { ParamIDs::filterAttack, "Attack" },
                         { ParamIDs::filterDecay, "Decay" },
                         { ParamIDs::filterSustain, "Sustain" },
                         { ParamIDs::filterRelease, "Release" } });
    addGroup(utf8("Verstärker"), { { ParamIDs::ampAttack, "Attack" },
                                   { ParamIDs::ampDecay, "Decay" },
                                   { ParamIDs::ampSustain, "Sustain" },
                                   { ParamIDs::ampRelease, "Release" },
                                   { ParamIDs::velocity, "Dynamik" } });
    addGroup("LFO", { { ParamIDs::lfoTarget, "Ziel" },
                      { ParamIDs::lfoRate, "Tempo" },
                      { ParamIDs::lfoDepth, "Tiefe" } });
    addGroup("Effekte", { { ParamIDs::chorusMix, "Chorus" },
                          { ParamIDs::reverbMix, "Hall" } });

    keyboardComponent.setKeyWidth(18.0f);
    addAndMakeVisible(keyboardComponent);

    setResizable(true, true);
    setResizeLimits(820, 600, 1700, 1100);
    setSize(1000, 700);
}

void PluginAudioProcessorEditor::addGroup(const juce::String& title,
                                          std::initializer_list<std::pair<const char*, juce::String>> parameters)
{
    Group group;
    group.title = title;
    group.firstControl = static_cast<int>(controls.size());

    for (const auto& [parameterId, labelText] : parameters)
    {
        auto control = std::make_unique<Control>();
        auto* parameter = audioProcessor.apvts.getParameter(parameterId);
        jassert(parameter != nullptr);

        control->label.setText(labelText, juce::dontSendNotification);
        control->label.setJustificationType(juce::Justification::centred);
        control->label.setColour(juce::Label::textColourId, Palette::textDim);
        control->label.setFont(juce::FontOptions(13.0f));
        addAndMakeVisible(control->label);

        if (auto* choice = dynamic_cast<juce::AudioParameterChoice*>(parameter))
        {
            control->isChoice = true;
            control->comboBox.addItemList(choice->choices, 1);
            control->comboBox.setColour(juce::ComboBox::backgroundColourId, Palette::background);
            control->comboBox.setColour(juce::ComboBox::outlineColourId, Palette::outline);
            control->comboBox.setColour(juce::ComboBox::textColourId, Palette::text);
            addAndMakeVisible(control->comboBox);
            comboAttachments.push_back(std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(
                audioProcessor.apvts, parameterId, control->comboBox));
        }
        else
        {
            auto& slider = control->slider;
            slider.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
            slider.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 70, 18);
            slider.setColour(juce::Slider::rotarySliderFillColourId, Palette::accent);
            slider.setColour(juce::Slider::rotarySliderOutlineColourId, Palette::outline);
            slider.setColour(juce::Slider::thumbColourId, Palette::thumb);
            slider.setColour(juce::Slider::textBoxTextColourId, Palette::text);
            slider.setColour(juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
            addAndMakeVisible(slider);
            sliderAttachments.push_back(std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
                audioProcessor.apvts, parameterId, slider));
        }

        controls.push_back(std::move(control));
    }

    group.numControls = static_cast<int>(controls.size()) - group.firstControl;
    groups.push_back(group);
}

void PluginAudioProcessorEditor::paint(juce::Graphics& g)
{
    g.fillAll(Palette::background);

    for (const auto& group : groups)
    {
        const auto bounds = group.bounds.toFloat();
        g.setColour(Palette::panel);
        g.fillRoundedRectangle(bounds, 8.0f);
        g.setColour(Palette::outline);
        g.drawRoundedRectangle(bounds.reduced(0.5f), 8.0f, 1.0f);

        g.setColour(Palette::accent);
        g.setFont(juce::FontOptions(14.0f, juce::Font::bold));
        g.drawText(group.title, group.bounds.withHeight(groupTitleHeight).reduced(10, 0),
                   juce::Justification::centredLeft);
    }
}

void PluginAudioProcessorEditor::layoutRow(juce::Rectangle<int> row, int firstGroup, int numGroups)
{
    constexpr int gap = 8;
    // Combo boxes need more room than knobs to show their text.
    auto weightOf = [this](int controlIndex) { return controls[static_cast<size_t>(controlIndex)]->isChoice ? 1.7f : 1.0f; };
    auto groupWeight = [&weightOf](const Group& group) {
        float weight = 0.0f;
        for (int c = group.firstControl; c < group.firstControl + group.numControls; ++c)
            weight += weightOf(c);
        return weight;
    };

    float totalWeight = 0.0f;
    for (int i = firstGroup; i < firstGroup + numGroups; ++i)
        totalWeight += groupWeight(groups[static_cast<size_t>(i)]);

    const int usableWidth = row.getWidth() - gap * (numGroups - 1);

    for (int i = firstGroup; i < firstGroup + numGroups; ++i)
    {
        auto& group = groups[static_cast<size_t>(i)];
        const float weight = groupWeight(group);
        const int width = juce::roundToInt(static_cast<float>(usableWidth) * weight / totalWeight);
        group.bounds = row.removeFromLeft(width);
        row.removeFromLeft(gap);

        auto content = group.bounds.reduced(6);
        content.removeFromTop(groupTitleHeight);
        const float unitWidth = static_cast<float>(content.getWidth()) / weight;

        for (int c = group.firstControl; c < group.firstControl + group.numControls; ++c)
        {
            auto& control = *controls[static_cast<size_t>(c)];
            auto column = content.removeFromLeft(juce::roundToInt(unitWidth * weightOf(c))).reduced(2, 0);
            control.label.setBounds(column.removeFromTop(labelHeight));

            if (control.isChoice)
                control.comboBox.setBounds(column.withSizeKeepingCentre(column.getWidth(), 24));
            else
                control.slider.setBounds(column);
        }
    }
}

void PluginAudioProcessorEditor::resized()
{
    auto area = getLocalBounds().reduced(10);
    titleLabel.setBounds(area.removeFromTop(headerHeight - 10));

    keyboardComponent.setBounds(area.removeFromBottom(keyboardHeight));
    area.removeFromBottom(8);

    constexpr int rowGap = 8;
    const int rowHeight = (area.getHeight() - 2 * rowGap) / 3;

    // Row 1: macros and performance; rows 2 and 3 follow the signal flow.
    layoutRow(area.removeFromTop(rowHeight).withTrimmedRight(area.getWidth() / 3), 0, 2);
    area.removeFromTop(rowGap);
    layoutRow(area.removeFromTop(rowHeight), 2, 2);
    area.removeFromTop(rowGap);
    layoutRow(area, 4, 3);
    repaint();
}
