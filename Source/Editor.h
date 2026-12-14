#pragma once
#include "Plugin.h"

class NightLook : public juce::LookAndFeel_V4
{
public:
    NightLook();
    void drawRotarySlider(juce::Graphics&, int, int, int, int, float, float, float, juce::Slider&) override;
};

class ShellEditor : public juce::AudioProcessorEditor, public juce::FileDragAndDropTarget, private juce::Timer
{
public:
    explicit ShellEditor(ShellProcessor&);
    ~ShellEditor() override;
    void paint(juce::Graphics&) override;
    void resized() override;
    bool isInterestedInFileDrag(const juce::StringArray&) override;
    void filesDropped(const juce::StringArray&, int, int) override;

private:
    struct Knob
    {
        juce::Slider slider;
        juce::Label name;
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attachment;
    };
    struct Group { juce::String title; juce::Rectangle<int> area; std::vector<int> params; int columns; };

    struct Choice
    {
        juce::ComboBox box;
        juce::Label name;
        std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> attachment;
    };

    void timerCallback() override;
    void load(const juce::File&);
    void addKnob(int param);
    void addChoice(int param, const juce::String& title);

    ShellProcessor& processor;
    NightLook look;
    std::vector<Group> groups;
    std::array<std::unique_ptr<Knob>, nm::kNumParams> knobs;
    juce::ComboBox presetBox;
    juce::TextButton previous { "<" }, next { ">" };
    juce::MidiKeyboardComponent keys;
    float phase = 0, glow = 0;
    std::array<std::unique_ptr<Choice>, nm::kNumParams> choices;
    juce::TextButton loadButton { "Load sample..." }, clearButton { "Remove" };
    std::unique_ptr<juce::FileChooser> chooser;
    juce::Rectangle<int> waveArea, shapeArea[2];
    juce::String message;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(ShellEditor)
};
