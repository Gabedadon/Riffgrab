#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "Converter.h"

// RiffGrab doesn't process audio: it passes it straight through, so it can sit
// in any mixer slot in FL Studio without changing your sound.
class RiffGrabProcessor : public juce::AudioProcessor
{
public:
    RiffGrabProcessor();
    ~RiffGrabProcessor() override = default;

    void prepareToPlay (double, int) override {}
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override {}
    using juce::AudioProcessor::processBlock;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "RiffGrab"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    // Settings saved with your FL Studio project
    juce::String format { "wav" };   // "wav" or "mp3"
    juce::File outputDir;

    Converter converter;

private:
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (RiffGrabProcessor)
};
