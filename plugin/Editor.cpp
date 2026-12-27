#include "Editor.h"
using namespace juce;
using look::face;

look::Style::Style()
{
    setColour (Slider::textBoxTextColourId, ink); setColour (Slider::textBoxOutlineColourId, Colours::transparentBlack); setColour (Slider::textBoxHighlightColourId, gilt); setColour (Label::textColourId, ink); setColour (TextEditor::textColourId, ink); setColour (TextEditor::backgroundColourId, paper); setColour (CaretComponent::caretColourId, red);
    setColour (ComboBox::backgroundColourId, ink); setColour (ComboBox::textColourId, paper); setColour (ComboBox::arrowColourId, gilt); setColour (ComboBox::outlineColourId, ink); setColour (PopupMenu::backgroundColourId, ink); setColour (PopupMenu::textColourId, paper); setColour (PopupMenu::highlightedBackgroundColourId, red);
    setColour (TextButton::buttonColourId, paper); setColour (TextButton::textColourOffId, ink); setColour (ToggleButton::textColourId, ink); setColour (ToggleButton::tickColourId, red); setColour (ToggleButton::tickDisabledColourId, ink); setColour (TooltipWindow::backgroundColourId, paper); setColour (TooltipWindow::textColourId, ink);
}
void look::Style::drawRotarySlider (Graphics& g, int x, int y, int w, int h, float at, float a0, float a1, Slider& s)
{
    const Point<float> c ((float) x + (float) w / 2, (float) y + (float) h / 2); g.setColour (ink); for (int m = 0; m <= 10; ++m) { const float a = a0 + (a1 - a0) * (float) m / 10; g.drawLine ({ c.getPointOnCircumference (21, a), c.getPointOnCircumference (m % 5 == 0 ? 25.5f : 24.0f, a) }, 1.2f); }
    const float a = a0 + (a1 - a0) * at; g.fillEllipse (Rectangle<float> (36, 36).withCentre (c)); g.setColour (paper); g.drawLine ({ c.getPointOnCircumference (7, a), c.getPointOnCircumference (16, a) }, 2.2f); if (s.hasKeyboardFocus (false)) { g.setColour (red); g.drawEllipse (Rectangle<float> (41, 41).withCentre (c), 1.2f); }
}

// The things.
static Colour colourOf (int kind) { static const uint32 c[] { 0xffd9c7a0, 0xffe2d3b2, 0xffe2d3b2, 0xffe2d3b2, 0xffcfae7c, 0xffe8dcc0, 0xff8a4a26, 0xffb07a42, 0xffa53a28, 0xff6f4426, 0xff56714f, 0xff3a2620, 0xff6d4a30, 0xffa9b0b2, 0xffa53a28, 0xffa53a28, 0xffa53a28, 0xffa53a28 }; return Colour (c[kind]); }
Pad::Pad (KnockProcessor& p, int k) : processor (p), kind (k) { setTitle (knock::thing (k).name); setMouseCursor (MouseCursor::PointingHandCursor); setTooltip (String (knock::thing (k).name) + ", key " + KnockProcessor::noteName (KnockProcessor::keyOf (k)) + (knock::thing (k).skin ? ". Click to strike it: in the middle it is deep, at the edge it is thin" : ". Click to strike it: to the left it is duller, to the right brighter") + ". For a softer or harder blow, press, draw back a little or a lot, and let go"); }
Rectangle<float> Pad::shape() const { const auto r = getLocalBounds().toFloat(); return knock::thing (kind).skin ? Rectangle<float> (74, 74).withCentre ({ r.getCentreX(), 45 }) : Rectangle<float> (kind >= knock::temple1 || kind == knock::templeBlock ? 92 - 32 * (float) std::log2 (knock::thing (kind).tone / 280) : r.getWidth() - 24, 38).withCentre ({ r.getCentreX(), 48 }); }
float Pad::placeAt (Point<float> p) const { const auto s = shape(); if (knock::thing (kind).skin) { const float d = p.getDistanceFrom (s.getCentre()) / (s.getWidth() / 2); return d <= 1.05f ? jmin (1.0f, d) : -1; } return s.expanded (3).contains (p) ? jlimit (0.0f, 1.0f, (p.x - s.getX()) / s.getWidth()) : -1; }
void Pad::mouseDown (const MouseEvent& e) { processor.choose (kind); place = placeAt (e.position); held = place >= 0 && ! e.mods.isPopupMenu(); back = 0; repaint(); }
void Pad::mouseDrag (const MouseEvent& e) { if (held) { back = (float) e.getDistanceFromDragStart(); repaint(); } }
void Pad::mouseUp (const MouseEvent&)
{
    if (! held) return; held = false; auto* p = processor.state.getParameter (KnockProcessor::id (kind, KnockProcessor::place)); p->beginChangeGesture(); p->setValueNotifyingHost (p->convertTo0to1 (place * 10)); p->endChangeGesture(); processor.strikeNow (kind, force()); back = 0; repaint();
}
void Pad::look (bool now) { const float g = jmin (1.0f, processor.glow[(size_t) kind].load() * 2.5f); if (now != chosen || std::abs (g - glow) > .01f || (g <= 0 && glow > 0)) { chosen = now; glow = g; repaint(); } }
void Pad::paint (Graphics& g)
{
    const auto r = getLocalBounds().toFloat().reduced (2); g.setColour (chosen ? look::gilt : look::paper.withAlpha (.35f)); g.drawRoundedRectangle (r, 5, chosen ? 2.0f : 1.0f); const auto s = shape(); const bool skin = knock::thing (kind).skin; const auto c = colourOf (kind);
    g.setColour (c.interpolatedWith (Colours::white, .55f * glow)); if (skin) g.fillEllipse (s); else g.fillRoundedRectangle (s, 8); g.setColour (c.darker (.7f)); if (skin) g.drawEllipse (s, 3); else g.drawRoundedRectangle (s, 8, 2);
    const float p = held ? place : processor.state.getRawParameterValue (KnockProcessor::id (kind, KnockProcessor::place))->load() / 10; const Point<float> at = skin ? s.getCentre().getPointOnCircumference (p * s.getWidth() / 2, 2.2f) : Point<float> (s.getX() + p * s.getWidth(), s.getCentreY()); g.setColour (Colours::white.withAlpha (.9f)); g.drawEllipse (Rectangle<float> (8, 8).withCentre (at), 3.6f); g.setColour (look::red); g.drawEllipse (Rectangle<float> (8, 8).withCentre (at), 1.8f);
    g.setColour (look::paper); g.setFont (face (11, chosen)); g.drawFittedText (knock::thing (kind).name, r.withTrimmedTop (84).withHeight (16).toNearestInt(), Justification::centred, 1, .8f); g.setFont (face (10, false, true)); g.setColour (look::gilt); g.drawText (held ? String (roundToInt (force() * 100)) + "%" : KnockProcessor::noteName (KnockProcessor::keyOf (kind)), r.reduced (6, 3).removeFromTop (14), Justification::right);
}

// The barrel.
Pegs::Pegs (KnockProcessor& p) : processor (p) { setTitle ("Pegs"); setTooltip ("Click to put in a peg that strikes hard, again to make it a soft one, and again to take it out. Drag to do several. Click a name to hear it"); }
bool Pegs::find (Point<float> p, int& kind, int& at) const { const int l = (int) (p.y / row); kind = knock::inOrder (l); at = p.x < names ? -1 : (int) ((p.x - names) / wide()); return isPositiveAndBelow (l, (int) knock::things) && p.y >= 0 && at < round(); }
void Pegs::mouseDown (const MouseEvent& e) { int k, at; brush = -1; if (! find (e.position, k, at)) return; if (at < 0) { processor.choose (k); processor.strikeNow (k, .75f); return; } const int was = processor.peg (k, at); brush = e.mods.isPopupMenu() ? 0 : (was + 1) % 3; processor.setPeg (k, at, brush); }
void Pegs::mouseDrag (const MouseEvent& e) { int k, at; if (brush >= 0 && find (e.position, k, at) && at >= 0 && processor.peg (k, at) != brush) processor.setPeg (k, at, brush); }
void Pegs::look() { const int now = processor.top, n = processor.changes * 64 + round() * 2; if (now != top || n != seen) { top = now; seen = n; repaint(); } }
void Pegs::paint (Graphics& g)
{
    const int n = round(); if (top >= 0) { g.setColour (look::gilt.withAlpha (.55f)); g.fillRect (names + wide() * (float) top, 0.0f, wide(), (float) getHeight()); } g.setFont (face (9.5f));
    for (int l = 0; l < knock::things; ++l)
    {
        const int k = knock::inOrder (l); const float y = row * (float) l; g.setColour (look::ink); g.drawText (knock::thing (k).name, Rectangle<float> (0, y, names - 6, row), Justification::centredLeft); g.setColour (look::ink.withAlpha (.25f)); g.fillRect (names, y + row / 2, wide() * (float) n, .7f);
        for (int i = 0; i < KnockProcessor::places; ++i) { const auto c = centre (k, i); if (i >= n) continue; const int p = processor.peg (k, i); if (p == 0) { g.setColour (look::ink.withAlpha (i % 4 == 0 ? .6f : .35f)); g.fillEllipse (Rectangle<float> (4, 4).withCentre (c)); } else { g.setColour (p == 1 ? look::red : look::red.withAlpha (.55f)); g.fillEllipse (Rectangle<float> (p == 1 ? 11.5f : 7.0f, p == 1 ? 11.5f : 7.0f).withCentre (c)); } }
    }
}

// The cards.
Card::Card (KnockProcessor& p, int i) : processor (p), index (i) { setMouseCursor (MouseCursor::PointingHandCursor); setRepaintsOnMouseActivity (true); refresh(); }
void Card::refresh() { setTitle ("Store " + String (index + 1) + ": " + processor.describe (index)); setTooltip (processor.kept (index) ? processor.describe (index) + ". Click to bring it back. Right-click to replace or clear it" : "Empty. Click to keep everything here, pegs and all"); repaint(); }
void Card::choose (int what) { if (what == 1) processor.keep (index); else if (what == 2) processor.clear (index); else if (what == 3) { processor.recall (index); if (processor.top < 0) processor.playAgain(); } }
void Card::mouseDown (const MouseEvent& e) { if (! e.mods.isPopupMenu()) return; PopupMenu m; const bool full = processor.kept (index); m.addItem (3, "Use", full); m.addItem (1, full ? "Replace with the present set" : "Keep the present set here"); m.addItem (2, "Clear", full); m.showMenuAsync (PopupMenu::Options().withTargetComponent (this), [safe = SafePointer<Card> (this)] (int r) { if (safe != nullptr) safe->choose (r); }); }
void Card::mouseUp (const MouseEvent& e) { if (! e.mods.isPopupMenu() && getLocalBounds().contains (e.getPosition())) choose (processor.kept (index) ? 3 : 1); }
void Card::paint (Graphics& g)
{
    const auto r = getLocalBounds().toFloat().reduced (2); const bool full = processor.kept (index); g.setColour (look::paper.withAlpha (isMouseOver() ? 1.0f : full ? .9f : .5f)); g.fillRect (r); g.setColour (look::red); g.setFont (face (11, true)); g.drawText (String (index + 1), r.reduced (4, 1).removeFromTop (14), Justification::left); if (! full) return;
    g.setColour (look::ink); for (int k = 0; k < knock::things; ++k) for (int i = 0; i < KnockProcessor::places; ++i) if (const auto p = (processor.storedPegs (index, knock::inOrder (k)) >> (2 * i)) & 3) g.fillRect (r.getX() + 14 + 3 * (float) i, r.getY() + 6 + 2.2f * (float) k, p == 1 ? 2.6f : 1.5f, 1.8f);
}
void Handle::paint (Graphics& g) { const auto r = getLocalBounds().toFloat().reduced (1); g.setColour (Colour (isMouseOver() ? 0xffdcb87c : 0xffceaa70)); g.fillRoundedRectangle (r, 4); g.setColour (look::ink); g.setFont (face (12)); g.drawText ("Drag as WAV", r, Justification::centred); }
void Handle::mouseDrag (const MouseEvent& e) { if (dragging || e.getDistanceFromDragStart() < 6 || make == nullptr) return; dragging = true; if (const auto f = make(); f.existsAsFile()) DragAndDropContainer::performExternalDragDropOfFiles ({ f.getFullPathName() }, false, this); }

// The window.
File KnockEditor::inDocuments() const { return File::getSpecialLocation (File::userDocumentsDirectory).getChildFile ("The Knock Machine").getNonexistentChildFile ("Knock " + Time::getCurrentTime().formatted ("%Y-%m-%d %H-%M-%S"), ".wav"); }
void KnockEditor::save()
{
    chooser = std::make_unique<FileChooser> ("Save this sound", inDocuments(), "*.wav");
    chooser->launchAsync (FileBrowserComponent::saveMode | FileBrowserComponent::canSelectFiles | FileBrowserComponent::warnAboutOverwriting, [this] (const FileChooser& c) { const auto f = c.getResult(); if (f != File() && ! processor.writeWav (f.withFileExtension ("wav"))) AlertWindow::showMessageBoxAsync (MessageBoxIconType::WarningIcon, "The Knock Machine", "That file could not be written."); });
}
static void dress (Slider& s, const RangedAudioParameter& p) { const auto unit = p.getLabel(); s.setTextValueSuffix (unit == "c/s" || unit == "ms" || unit == "dB" || unit == "s" ? " " + unit : String()); s.setDoubleClickReturnValue (true, p.convertFrom0to1 (p.getDefaultValue())); s.setTitle (p.getName (64)); }
std::unique_ptr<Slider> KnockEditor::dial (int x, int y, const char* tip) { auto s = std::make_unique<Slider> (Slider::RotaryHorizontalVerticalDrag, Slider::TextBoxBelow); s->setTextBoxStyle (Slider::TextBoxBelow, false, 62, 15); s->setColour (Slider::textBoxTextColourId, look::ink); s->setColour (Slider::textBoxOutlineColourId, Colours::transparentBlack); s->setBounds (x - 32, y + 34, 64, 70); s->setTooltip (tip); content.addAndMakeVisible (*s); return s; }
void KnockEditor::knob (int x, int y, const char* id, const char* text, const char* tip) { Control c; auto s = dial (x, y, tip); c.slider = std::make_unique<State::SliderAttachment> (processor.state, id, *s); dress (*s, *processor.state.getParameter (id)); c.label = text; c.part = std::move (s); controls.push_back (std::move (c)); }
void KnockEditor::lever (int x, int y, const char* id, const char* text, const char* tip) { Control c; auto b = std::make_unique<ToggleButton> (text); b->setBounds (x, y, 58, 26); b->setTitle (processor.state.getParameter (id)->getName (64)); b->setTooltip (tip); content.addAndMakeVisible (*b); c.button = std::make_unique<State::ButtonAttachment> (processor.state, id, *b); c.part = std::move (b); controls.push_back (std::move (c)); }
void KnockEditor::choice (int x, int y, int w, const char* id, const char* text, const char* tip) { Control c; auto b = std::make_unique<ComboBox>(); b->addItemList (dynamic_cast<AudioParameterChoice*> (processor.state.getParameter (id))->choices, 1); b->setBounds (x, y, w, 24); b->setTitle (processor.state.getParameter (id)->getName (64)); b->setTooltip (tip); content.addAndMakeVisible (*b); c.box = std::make_unique<State::ComboBoxAttachment> (processor.state, id, *b); c.label = text; c.part = std::move (b); controls.push_back (std::move (c)); }
void KnockEditor::follow (int kind) { followed = kind; for (size_t p = 0; p < own.size(); ++p) { ties[p] = nullptr; const auto name = KnockProcessor::id (kind, (int) p); dress (*own[p], *processor.state.getParameter (name)); ties[p] = std::make_unique<State::SliderAttachment> (processor.state, name, *own[p]); } repaint(); }

KnockEditor::KnockEditor (KnockProcessor& p) : AudioProcessorEditor (p), pegs (p), processor (p)
{
    setLookAndFeel (&style); addAndMakeVisible (content); content.setInterceptsMouseClicks (false, true); for (int i = 0; i < knock::things; ++i) { auto* q = pads.add (new Pad (p, i)); content.addAndMakeVisible (q); }
    for (int i = 0; i < knock::things; ++i) pads[knock::inOrder (i)]->setBounds (14 + roundToInt (119.2 * (i % 9)), 42 + 108 * (i / 9), 118, 106);
    presets.addItemList (KnockProcessor::presetNames(), 1); presets.setTextWhenNothingSelected ("Choose a set"); presets.setTitle ("Presets"); content.addAndMakeVisible (presets); presets.setBounds (240, 9, 240, 24); presets.onChange = [this] { processor.usePreset (presets.getSelectedItemIndex()); };
    const char* tip[] { "Higher or lower, in semitones", "How long it rings. Low is a hand laid on it", "What strikes it, from soft felt to bare wood", "Where it is struck. Clicking on it sets this too", "How far its pitch moves while it sounds, in semitones, as when a talking drum is squeezed", "How loud it is against the others", "Left or right" }; groups.push_back ({ "", { 14, 264, 610, 116 } }); for (size_t i = 0; i < own.size(); ++i) own[i] = dial (62 + 86 * (int) i, 270, tip[i]);
    groups.push_back ({ "", { 632, 264, 454, 116 } }); knob (676, 270, "vary", "Vary", "How much one blow differs from the next"); knob (752, 270, "output", "Output", "Loudness"); for (int i = 0; i < KnockProcessor::stores; ++i) { auto* c = cards.add (new Card (p, i)); content.addAndMakeVisible (c); c->setBounds (798 + 71 * (i % 4), 270 + 52 * (i / 4), 70, 50); }
    groups.push_back ({ "The barrel", { 14, 388, 1072, 272 } }); content.addAndMakeVisible (pegs); pegs.setBounds (28, 414, 760, 238); choice (812, 430, 124, "turn", "Turning", "With the song: it turns while the song plays. Always: it turns by itself too"); choice (950, 430, 122, "step", "Step", "The time from one place to the next"); knob (850, 462, "round", "Places round", "How many places there are before it comes round again"); knob (940, 462, "swing", "Swing", "How late every other place is");
    content.addAndMakeVisible (bare); bare.setBounds (980, 512, 92, 26); bare.setTooltip ("Takes out every peg"); bare.onClick = [this] { processor.clearPegs(); }; content.addAndMakeVisible (again); again.setBounds (812, 584, 124, 28); again.onClick = [this] { processor.playAgain(); }; again.setTooltip ("Strikes the last thing again, with the settings as they are now");
    content.addAndMakeVisible (saver); saver.setBounds (948, 584, 124, 28); saver.onClick = [this] { save(); }; content.addAndMakeVisible (handle); handle.setBounds (812, 620, 260, 30); handle.setMouseCursor (MouseCursor::DraggingHandCursor); handle.setRepaintsOnMouseActivity (true); handle.setTooltip ("Drag from here to a track or a folder: the last blow, or two turns of the barrel if it is turning. The file is kept in Documents, The Knock Machine"); handle.make = [this] { const auto f = inDocuments(); return processor.writeWav (f) ? f : File(); };
    const int y = 668; groups.push_back ({ "Filter", { 14, y, 216, 114 } }); lever (22, y + 46, "filter", "On", "Takes away part of the sound"); knob (114, y, "lowcut", "Low cut", "Takes away what is below"); knob (190, y, "highcut", "High cut", "Takes away what is above"); groups.push_back ({ "Tape", { 238, y, 216, 114 } }); lever (246, y + 46, "tape", "On", "Recorded on tape"); knob (338, y, "drive", "Drive", "How far it is recorded too loud"); knob (414, y, "wobble", "Wobble", "An unsteady machine");
    groups.push_back ({ "Echo", { 462, y, 400, 114 } }); lever (470, y + 46, "echo", "On", "Repeats off tape"); choice (532, y + 48, 110, "echosync", "Step", "In time with the song, or free"); knob (686, y, "echotime", "Time", "When it is free: the time between repeats"); knob (756, y, "again", "Repeats", "How much goes round again"); knob (826, y, "echomuch", "Amount", "How loud the repeats are"); groups.push_back ({ "Plate", { 870, y, 216, 114 } }); lever (878, y + 46, "plate", "On", "A big metal plate, for reverberation"); knob (970, y, "platetime", "Length", "How long it lasts"); knob (1046, y, "platemuch", "Amount", "How loud it is");
    follow (p.chosen()); setResizable (true, true); getConstrainer()->setFixedAspectRatio ((double) width / height); setResizeLimits (width * 2 / 3, height * 2 / 3, width * 2, height * 2); setSize (width, height); timerCallback(); startTimerHz (40);
}
void KnockEditor::timerCallback()
{
    if (const int h = processor.heard; h != key) { key = h; repaint(); }
    const int k = processor.chosen(); if (k != followed) follow (k); for (int i = 0; i < pads.size(); ++i) pads[i]->look (i == k); pegs.look(); if (const int n = processor.changes; n != seen) { seen = n; for (auto* c : cards) c->refresh(); }
}
void KnockEditor::paint (Graphics& g)
{
    g.fillAll (look::wood); g.addTransform (AffineTransform::scale ((float) getWidth() / width)); g.setColour (look::gilt); g.setFont (face (18.5f, true)); g.drawText ("The Knock Machine", 22, 6, 214, 30, Justification::centredLeft); g.setFont (face (11.5f, false, true)); g.drawText ("From " + KnockProcessor::noteName (KnockProcessor::tuneFrom) + " upwards the keys play tunes on: " + String (knock::thing (followed).name).toLowerCase(), 500, 8, 390, 26, Justification::centredLeft); if (key >= 0) g.drawText ("Last key: " + KnockProcessor::noteName (key) + (key < KnockProcessor::tuneFrom && KnockProcessor::kindOn (key) < 0 ? ", which has nothing" : ""), 880, 8, 200, 26, Justification::centredRight);
    for (auto& x : groups) { g.setColour (look::panel); g.fillRoundedRectangle (x.area.toFloat(), 4); g.setColour (look::ink); g.setFont (face (12, true)); g.drawText (x.title, x.area.withTrimmedLeft (12).withTrimmedTop (4).withHeight (18), Justification::centredLeft); } g.setColour (look::red); g.setFont (face (12, true)); g.drawText (knock::thing (followed).name, 26, 267, 300, 18, Justification::centredLeft); g.setColour (look::ink); g.setFont (face (10.5f));
    static const char* names[] { "Pitch", "Ring", "Stick", "Place", "Bend", "Level", "Side" }; const auto over = [&] (const Component& c, const String& t, bool round) { const auto r = c.getBounds(); g.drawText (t, r.getX() - 8, r.getY() - (round ? 14 : 17), r.getWidth() + 16, 15, round ? Justification::centred : Justification::left); }; for (size_t i = 0; i < own.size(); ++i) over (*own[i], names[i], true); for (auto& c : controls) if (c.label.isNotEmpty()) over (*c.part, c.label, c.slider != nullptr);
}
void KnockEditor::resized() { content.setBounds (0, 0, width, height); content.setTransform (AffineTransform::scale ((float) getWidth() / width)); }
