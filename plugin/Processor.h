#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include "Engine.h"

class KnockProcessor : public juce::AudioProcessor
{
public:
    KnockProcessor();
    void prepareToPlay (double, int) override; void releaseResources() override {} void reset() override { engine.reset(); free = 0; }
    bool isBusesLayoutSupported (const BusesLayout&) const override; void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    juce::AudioProcessorEditor* createEditor() override; bool hasEditor() const override { return true; }
    const juce::String getName() const override { return JucePlugin_Name; } bool acceptsMidi() const override { return true; } bool producesMidi() const override { return false; }
    /** The mouse can strike when nothing is playing, so a host must never put it to sleep. */
    double getTailLengthSeconds() const override { return std::numeric_limits<double>::infinity(); }
    int getNumPrograms() override { return 1; } int getCurrentProgram() override { return 0; } void setCurrentProgram (int) override {} const juce::String getProgramName (int) override { return {}; } void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock&) override; void setStateInformation (const void*, int) override;

    static juce::StringArray presetNames(); void usePreset (int);
    static const juce::StringArray& steps(); static double stepBeats (int);

    // The keys. Each thing has its own, upwards from here, with room for more. Above them, the chosen thing plays tunes.
    static constexpr int firstKey = 36, tuneFrom = 60;
    /** What a key strikes, or -1. The five temple blocks are together, from D2 up. */
    static int kindOn (int note); static int keyOf (int kind);
    static juce::String noteName (int note) { return juce::MidiMessage::getMidiNoteName (note, true, true, 3); }
    /** What makes a thing sound a key's note, in the octave that suits it. */
    static double tuned (int kind, int note);

    // What each thing has. The parameter's name is made of its number and one of these.
    enum Part { pitch, ring, stick, place, bend, level, side, parts }; static juce::String id (int kind, int part);
    int chosen() const { return juce::jlimit (0, knock::things - 1, (int) value ("chosen")); } void choose (int);
    /** From the window. hard: 0 to 1. */
    void strikeNow (int kind, float hard) { lastKind = kind; lastRatio = 1; lastHard = hard; asked = hard; } void playAgain() { asked = lastHard.load(); }

    // The pegs in the barrel: 0 none, 1 hard, 2 soft.
    static constexpr int places = knock::Barrel::places; int peg (int kind, int at) const { return (int) (pegs[(size_t) kind].load() >> (2 * at)) & 3; } void setPeg (int kind, int at, int what); void clearPegs(); bool anyPegs() const;

    // Eight stores, each the whole set of things with its pegs. From the message thread only.
    static constexpr int stores = 8; bool kept (int) const; void keep (int); void recall (int); void clear (int); juce::String describe (int) const; uint32_t storedPegs (int store, int kind) const;
    /** What was heard last, as a WAV file: a blow, or two turns of the barrel if it is turning. */
    bool writeWav (const juce::File&) const; juce::AudioBuffer<float> rendered (double rate) const;

    juce::AudioProcessorValueTreeState state; knock::Settings settings (bool still = false) const;
    std::atomic<int> changes { 0 }, lastKind { 0 }, heard { -1 /* the last key */ }, top { -1 /* the place at the top of the barrel */ }; std::atomic<float> lastHard { .8f }, loud { 0 }; std::atomic<double> lastRatio { 1 }, position { 0 /* of the barrel, in places, as far as it has turned */ }; std::atomic<bool> flat { false /* the window shows the barrel unrolled */ }; std::array<std::atomic<float>, knock::things> glow {};
private:
    float value (const char* name) const { return state.getRawParameterValue (name)->load(); } void put (juce::RangedAudioParameter&, float); std::array<std::array<std::atomic<float>*, parts>, knock::things> own {}; std::array<std::atomic<uint32_t>, knock::things> pegs {}; std::array<juce::ValueTree, stores> store;
    static bool stays (const juce::String& name) { return name == "output" || name == "turn"; }         // cards and presets leave these alone
    static float hardness (int peg) { return peg == 1 ? .85f : .42f; } knock::Engine engine; std::atomic<float> asked { -1 }; std::atomic<double> tempo { 120 }; double wheel = 0, free = 0;
};
