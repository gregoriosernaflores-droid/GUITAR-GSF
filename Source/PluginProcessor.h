#pragma once
#include <JuceHeader.h>
#include "ChordRecognition.h"
#include "PatternEngine.h"
#include "GuitarEngine.h"
class GsfProcessor : public juce::AudioProcessor
{
public:
    GsfProcessor();
    void prepareToPlay(double, int) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported(const BusesLayout& l) const override
    { return l.getMainOutputChannelSet() == juce::AudioChannelSet::stereo(); }
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    juce::AudioProcessorEditor* createEditor() override { return new juce::GenericAudioProcessorEditor(*this); }
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "GUITAR GSF"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 4.0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return {}; }
    void changeProgramName(int, const juce::String&) override {}
    void getStateInformation(juce::MemoryBlock&) override;
    void setStateInformation(const void*, int) override;
    juce::AudioProcessorValueTreeState apvts;
private:
    static juce::AudioProcessorValueTreeState::ParameterLayout layout();
    void handle(const juce::MidiMessage&);
    void trigger(int art, char dir);
    float p(juce::StringRef id) const { return apvts.getRawParameterValue(id)->load(); }
    GuitarEngine guitar; Chord chord;
    std::array<bool,128> held{};
    int velocity = 90, arpIndex = 0; long lastStep = -1; double ppq = 0, sr = 44100;
    juce::dsp::Chorus<float> chorus; juce::dsp::Reverb reverb;
    juce::dsp::DelayLine<float> delay { 768000 };
    juce::AudioBuffer<float> fxBus;
};
