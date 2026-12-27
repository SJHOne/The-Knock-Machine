#pragma once
#include "Processor.h"
#include "Art.h"

/** One thing. Where it is clicked is where it is struck; drawn back and let go, the blow is softer or harder. */
class Pad : public juce::Component, public juce::SettableTooltipClient
{
public:
    Pad (KnockProcessor&, int); void paint (juce::Graphics&) override; void mouseDown (const juce::MouseEvent&) override; void mouseDrag (const juce::MouseEvent&) override; void mouseUp (const juce::MouseEvent&) override; void look (bool chosen);
    float placeAt (juce::Point<float>) const; juce::Rectangle<float> shape() const;
private: float force() const { return back < 5 ? .75f : juce::jlimit (.1f, 1.0f, back / 90); } KnockProcessor& processor; const int kind; float glow = 0, back = 0, place = -1, shake = 0; bool held = false, chosen = false;
};

/** The barrel in its well: a column of holes for each thing, and a hammer over each. It turns upwards, and the hammers strike where they touch it.
    A click puts in a peg, another makes it soft, a third takes it out. Still, it can be turned by hand. Its places come round more than once in a turn. */
class Pegs : public juce::Component, public juce::SettableTooltipClient
{
public:
    explicit Pegs (KnockProcessor&); void paint (juce::Graphics&) override; void mouseDown (const juce::MouseEvent&) override; void mouseDrag (const juce::MouseEvent&) override; void mouseUp (const juce::MouseEvent&) override; void mouseMove (const juce::MouseEvent&) override; void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override; void look();
    juce::Point<float> centre (int kind, int at) const; bool find (juce::Point<float>, int& kind, int& at) const; void turnTo (double place) { hand = shown = place; repaint(); } double turned() const { return shown; }
    // As in art/bench.py, from the corner of the well.
    static constexpr float left = 20, right = 784, columns = 56, wide = 40, middle = 155, radius = 114, rail = 36, sheetTop = 40, row = 14;
private:
    static int line (int kind) { for (int i = 0; i < knock::things; ++i) if (knock::inOrder (i) == kind) return i; return 0; } int round() const { return (int) processor.state.getRawParameterValue ("round")->load(); }
    int about() const { const int n = round(); return n * juce::jmax (1, juce::roundToInt (30.0f / (float) n)); } static double wrapped (double d, double n) { return d - n * std::floor (d / n + .5); }
    void unroll (float scale); void paintBarrel (juce::Graphics&); void paintSheet (juce::Graphics&); void paintNames (juce::Graphics&);
    KnockProcessor& processor; int brush = -1, seen = 0; bool turning = false; double shown = 0, hand = 0, from = 0; float loudness = 0;
    juce::Image staves, view; float scaled = 0; int drilled = 0;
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

class Tag : public juce::Button
{
public:
    explicit Tag (const juce::String& t, bool onPaper = false) : juce::Button (t), paper (onPaper) { setMouseCursor (juce::MouseCursor::PointingHandCursor); } void paintButton (juce::Graphics&, bool, bool) override;
private: const bool paper;
};

class About : public juce::Component
{
public:
    About(); void show(); void close() { setVisible (false); } void paint (juce::Graphics&) override; void resized() override; bool keyPressed (const juce::KeyPress&) override;
    void mouseDown (const juce::MouseEvent& e) override { if (! card().contains (e.position)) close(); } void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override {}
    Tag done { "Close", true };
private: juce::Rectangle<float> card() const { return getLocalBounds().toFloat().withSizeKeepingCentre (620, 420); }
};

class KnockEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    static constexpr int width = 1100, height = 790; explicit KnockEditor (KnockProcessor&); ~KnockEditor() override { setLookAndFeel (nullptr); } void paint (juce::Graphics&) override; void resized() override; void timerCallback() override;
    /** The PDF: inside the plugin's own folder, or beside the program that runs alone. A program is given to test this. */
    static juce::File manualFor (const juce::File& program);
    juce::OwnedArray<Pad> pads; juce::OwnedArray<Card> cards; Pegs pegs; Tag help { "Help" }, about { "About" }; About card; juce::TextButton flat; std::array<std::unique_ptr<juce::Slider>, KnockProcessor::parts> own;
private:
    using State = juce::AudioProcessorValueTreeState; struct Control { std::unique_ptr<juce::Component> part; juce::String label; std::unique_ptr<State::SliderAttachment> slider; std::unique_ptr<State::ButtonAttachment> button; std::unique_ptr<State::ComboBoxAttachment> box; }; struct Group { juce::String title; juce::Rectangle<int> area; };
    std::unique_ptr<juce::Slider> dial (int x, int y, const char* tip); void knob (int x, int y, const char* id, const char* label, const char* tip); void lever (int x, int y, int w, const char* id, const char* label, const char* tip); void choice (int x, int y, int w, const char* id, const char* label, const char* tip); void follow (int kind); juce::File inDocuments() const; void save(); void openManual();
    KnockProcessor& processor; art::Look style; art::Backdrop backdrop; juce::Component content; std::vector<Control> controls; std::vector<Group> groups; std::array<std::unique_ptr<State::SliderAttachment>, KnockProcessor::parts> ties; juce::ComboBox presets; juce::TextButton again { "Play again" }, bare { "Take all out" }, saver { "Save as WAV..." }; Handle handle; std::unique_ptr<juce::FileChooser> chooser; juce::TooltipWindow tips { this, 700 }; int seen = -1, followed = -1, bar = -1; juce::String said;
};
