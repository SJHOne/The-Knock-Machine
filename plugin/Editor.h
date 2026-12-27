#pragma once
#include "Processor.h"

/** A plain window, to try the sounds in. The drawn one comes later, and keeps these parts and places. */
namespace look
{
inline const juce::Colour wood { 0xff2b1a12 }, panel { 0xffcfc6b0 }, ink { 0xff221c18 }, red { 0xff96281e }, gilt { 0xffdeb668 }, paper { 0xffe6dcc2 };
inline juce::Font face (float size, bool bold = false, bool italic = false) { return juce::Font (juce::FontOptions ("Georgia", size, (bold ? juce::Font::bold : 0) | (italic ? juce::Font::italic : 0)).withPointHeight (size)); }
class Style : public juce::LookAndFeel_V4
{
public:
    Style(); juce::Font getComboBoxFont (juce::ComboBox&) override { return face (12); } juce::Font getPopupMenuFont() override { return face (13); } juce::Font getLabelFont (juce::Label&) override { return face (10.5f); } juce::Font getTextButtonFont (juce::TextButton&, int) override { return face (12); }
    void drawRotarySlider (juce::Graphics&, int, int, int, int, float, float, float, juce::Slider&) override;
};
}

/** One thing. Where it is clicked is where it is struck; drawn back and let go, the blow is softer or harder. */
class Pad : public juce::Component, public juce::SettableTooltipClient
{
public:
    Pad (KnockProcessor&, int); void paint (juce::Graphics&) override; void mouseDown (const juce::MouseEvent&) override; void mouseDrag (const juce::MouseEvent&) override; void mouseUp (const juce::MouseEvent&) override; void look (bool chosen);
    float placeAt (juce::Point<float>) const; juce::Rectangle<float> shape() const;
private: float force() const { return back < 5 ? .75f : juce::jlimit (.1f, 1.0f, back / 90); } KnockProcessor& processor; const int kind; float glow = 0, back = 0, place = -1; bool held = false, chosen = false;
};

/** The barrel, unrolled: a row for each thing. A click puts in a peg, another makes it soft, a third takes it out. */
class Pegs : public juce::Component, public juce::SettableTooltipClient
{
public:
    explicit Pegs (KnockProcessor&); void paint (juce::Graphics&) override; void mouseDown (const juce::MouseEvent&) override; void mouseDrag (const juce::MouseEvent&) override; void look();
    static constexpr float names = 124, row = 13.2f; juce::Point<float> centre (int kind, int at) const { return { names + wide() * ((float) at + .5f), row * ((float) line (kind) + .5f) }; }
private: float wide() const { return ((float) getWidth() - names) / KnockProcessor::places; } bool find (juce::Point<float>, int& kind, int& at) const; static int line (int kind) { for (int i = 0; i < knock::things; ++i) if (knock::inOrder (i) == kind) return i; return 0; } int round() const { return (int) processor.state.getRawParameterValue ("round")->load(); } KnockProcessor& processor; int brush = 0, top = -1, seen = 0;
};

class Card : public juce::Component, public juce::SettableTooltipClient
{
public:
    Card (KnockProcessor&, int); void paint (juce::Graphics&) override; void mouseDown (const juce::MouseEvent&) override; void mouseUp (const juce::MouseEvent&) override; void refresh(); void choose (int); /* 1 keep, 2 clear, 3 use and play */
private: KnockProcessor& processor; const int index;
};

/** Drag it out of the window to take the sound along as a WAV file. */
class Handle : public juce::Component, public juce::SettableTooltipClient
{
public: void paint (juce::Graphics&) override; void mouseDrag (const juce::MouseEvent&) override; void mouseUp (const juce::MouseEvent&) override { dragging = false; } std::function<juce::File()> make;
private: bool dragging = false;
};

class KnockEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    static constexpr int width = 1100, height = 790; explicit KnockEditor (KnockProcessor&); ~KnockEditor() override { setLookAndFeel (nullptr); } void paint (juce::Graphics&) override; void resized() override; void timerCallback() override;
    juce::OwnedArray<Pad> pads; juce::OwnedArray<Card> cards; Pegs pegs; std::array<std::unique_ptr<juce::Slider>, KnockProcessor::parts> own;
private:
    using State = juce::AudioProcessorValueTreeState; struct Control { std::unique_ptr<juce::Component> part; juce::String label; std::unique_ptr<State::SliderAttachment> slider; std::unique_ptr<State::ButtonAttachment> button; std::unique_ptr<State::ComboBoxAttachment> box; }; struct Group { juce::String title; juce::Rectangle<int> area; };
    std::unique_ptr<juce::Slider> dial (int x, int y, const char* tip); void knob (int x, int y, const char* id, const char* label, const char* tip); void lever (int x, int y, const char* id, const char* label, const char* tip); void choice (int x, int y, int w, const char* id, const char* label, const char* tip); void follow (int kind); juce::File inDocuments() const; void save();
    KnockProcessor& processor; look::Style style; juce::Component content; std::vector<Control> controls; std::vector<Group> groups; std::array<std::unique_ptr<State::SliderAttachment>, KnockProcessor::parts> ties; juce::ComboBox presets; juce::TextButton again { "Play again" }, bare { "Take all out" }, saver { "Save as WAV..." }; Handle handle; std::unique_ptr<juce::FileChooser> chooser; juce::TooltipWindow tips { this, 700 }; int seen = -1, followed = -1, key = -2;
};
