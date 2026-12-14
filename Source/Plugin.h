#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_audio_utils/juce_audio_utils.h>
#include "Engine.h"

class ShellProcessor : public juce::AudioProcessor
{
public:
    ShellProcessor();

    void prepareToPlay(double sampleRate, int) override { engine.prepare(sampleRate); }
    void releaseResources() override {}
    void reset() override { engine.reset(); }
    bool isBusesLayoutSupported(const BusesLayout& l) const override { return l.getMainOutputChannelSet() == juce::AudioChannelSet::stereo(); }
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "This Lucid Shell"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 30.0; }

    int getNumPrograms() override { return (int) nm::presets().size(); }
    int getCurrentProgram() override { return program; }
    void setCurrentProgram(int) override;
    const juce::String getProgramName(int i) override { return juce::isPositiveAndBelow(i, getNumPrograms()) ? nm::presets()[(size_t) i].name : ""; }
    void changeProgramName(int, const juce::String&) override {}

    void getStateInformation(juce::MemoryBlock&) override;
    void setStateInformation(const void*, int) override;

    // recording handling (never called from the audio thread)
    bool loadSample(const juce::File&);
    void clearSample();
    std::shared_ptr<const nm::SampleData> getSample() const { return current; }
    juce::String getSampleName() const { return sampleName; }
    int sampleVersion() const { return version.load(); }

    juce::AudioProcessorValueTreeState apvts;
    juce::MidiKeyboardState keyboard;          // lets you play from the on-screen keys
    std::atomic<float> level { 0.f };

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout layout();
    void handle(const juce::MidiMessage&);

    void install(std::shared_ptr<const nm::SampleData>, const juce::String& name, juce::MemoryBlock flac);
    bool decode(std::unique_ptr<juce::AudioFormatReader>, const juce::String& name);

    nm::Engine engine;
    std::shared_ptr<const nm::SampleData> current;
    juce::String sampleName;
    juce::MemoryBlock sampleFlac;             // saved inside the Logic project
    std::atomic<int> version { 0 };
    std::array<std::atomic<float>*, nm::kNumParams> raw {};
    int program = 0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(ShellProcessor)
};
