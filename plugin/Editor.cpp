#include "Editor.h"
using namespace juce;
using art::face;

// The things.
/** As they lie on the bench: art/bench.py. */
static Point<float> sizeOf (int kind)
{
    switch (kind) { case knock::talkingDrum: return { 96, 47 }; case knock::claves: return { 98, 38 }; case knock::woodBlock: return { 88, 40 }; case knock::slitDrum: return { 100, 38 }; case knock::door: return { 84, 68 }; case knock::castanets: return { 82, 46 }; case knock::coconut: return { 91, 45 }; case knock::tin: return { 84, 46 }; default: { const float w = 92 - 32 * (float) std::log2 (knock::thing (kind).tone / 280); return { w, .8f * w }; } }
}
Pad::Pad (KnockProcessor& p, int k) : processor (p), kind (k) { setTitle (knock::thing (k).name); setMouseCursor (MouseCursor::PointingHandCursor); setTooltip (String (knock::thing (k).name) + ", key " + KnockProcessor::noteName (KnockProcessor::keyOf (k)) + (knock::thing (k).skin ? ". Click to strike it: in the middle it is deep, at the edge it is thin" : ". Click to strike it: to the left it is duller, to the right brighter") + ". For a softer or harder blow, press, draw back a little or a lot, and let go"); }
Rectangle<float> Pad::shape() const { const Point<float> c (59, 45), s = knock::thing (kind).skin ? Point<float> (70, 70) : sizeOf (kind); return Rectangle<float> (s.x, s.y).withCentre (c); }
float Pad::placeAt (Point<float> p) const { const auto s = shape(); if (knock::thing (kind).skin) { const float d = p.getDistanceFrom (s.getCentre()) / (s.getWidth() / 2); return d <= 1.05f ? jmin (1.0f, d) : -1; } return s.expanded (3).contains (p) ? jlimit (0.0f, 1.0f, (p.x - s.getX()) / s.getWidth()) : -1; }
void Pad::mouseDown (const MouseEvent& e) { processor.choose (kind); place = placeAt (e.position); held = place >= 0 && ! e.mods.isPopupMenu(); back = 0; repaint(); }
void Pad::mouseDrag (const MouseEvent& e) { if (held) { back = (float) e.getDistanceFromDragStart(); repaint(); } }
void Pad::mouseUp (const MouseEvent&)
{
    if (! held) return; held = false; auto* p = processor.state.getParameter (KnockProcessor::id (kind, KnockProcessor::place)); p->beginChangeGesture(); p->setValueNotifyingHost (p->convertTo0to1 (place * 10)); p->endChangeGesture(); processor.strikeNow (kind, force()); back = 0; repaint();
}
void Pad::look (bool now) { const float g = jmin (1.0f, processor.glow[(size_t) kind].load() * 2.5f); shake += .9f; if (now != chosen || std::abs (g - glow) > .01f || g > .02f || (g <= 0 && glow > 0)) { chosen = now; glow = g; repaint(); } }
void Pad::paint (Graphics& g)
{
    // The thing itself is in the picture. Struck, its outline trembles.
    const auto r = getLocalBounds().toFloat().reduced (2); const auto s = shape(); const bool skin = knock::thing (kind).skin; if (chosen) { g.setColour (art::gilt); g.drawRoundedRectangle (r, 5, 1.6f); } else if (isMouseOver()) { g.setColour (art::gilt.withAlpha (.35f)); g.drawRoundedRectangle (r, 5, 1); }
    if (glow > .02f) { g.setColour (Colour (0xfffff0c8).withAlpha (.75f * glow)); const auto o = s.expanded (4 + 2.5f * glow * std::sin (shake), 4 + 2.5f * glow * std::sin (shake + 1.6f)); if (skin) g.drawEllipse (o, 1.6f); else g.drawRoundedRectangle (o, 9, 1.6f); }
    const float p = held ? place : processor.state.getRawParameterValue (KnockProcessor::id (kind, KnockProcessor::place))->load() / 10; const Point<float> at = skin ? s.getCentre().getPointOnCircumference (p * s.getWidth() / 2, 2.2f) : Point<float> (s.getX() + p * s.getWidth(), s.getCentreY()); g.setColour (Colours::white.withAlpha (.9f)); g.drawEllipse (Rectangle<float> (8, 8).withCentre (at), 3.4f); g.setColour (art::red); g.drawEllipse (Rectangle<float> (8, 8).withCentre (at), 1.7f);
    g.setFont (face (11, chosen)); art::gold (g, knock::thing (kind).name, r.withTrimmedTop (84).withHeight (16), Justification::centred); g.setFont (face (10, false, true)); art::gold (g, held ? String (roundToInt (force() * 100)) + "%" : KnockProcessor::noteName (KnockProcessor::keyOf (kind)), r.reduced (3, 1).removeFromTop (14), Justification::right);
}

// The barrel.
static constexpr float strikes = MathConstants<float>::pi / 4;          // how far above its middle the hammers touch it
static const char* const barrelTip = "Click a hole to put in a peg that strikes hard, again to make it a soft one, and again to take it out. Drag to do several. While the barrel is stopped, turn it by its numbers or with the mouse wheel";
Pegs::Pegs (KnockProcessor& p) : processor (p) { setTitle ("The barrel"); setTooltip (barrelTip); }
Point<float> Pegs::centre (int kind, int at) const
{
    const float x = columns + wide * ((float) line (kind) + .5f); if (processor.flat) return { x, sheetTop + row * ((float) at + .5f) };
    const int m = about(), n = round(); double best = 9; for (int q = at; q < m; q += n) { const double t = strikes - wrapped (q - shown, m) * MathConstants<double>::twoPi / m; if (std::abs (t) < std::abs (best)) best = t; } return { x, middle - radius * (float) std::sin (best) };
}
bool Pegs::find (Point<float> p, int& kind, int& at) const
{
    const int l = (int) std::floor ((p.x - columns) / wide); kind = knock::inOrder (l); at = -1; if (! isPositiveAndBelow (l, (int) knock::things)) return false; if (p.y < rail) return p.y >= 0;
    if (processor.flat) { at = (int) std::floor ((p.y - sheetTop) / row); return isPositiveAndBelow (at, round()); }
    // The nearest hole, or the middle of the peg that stands in it.
    if (std::abs (p.y - middle) > radius + 2) return false; const int m = about(), n = round(); double best = 1e9; for (int q = 0; q < m; ++q)
    {
        const double t = strikes - wrapped (q - shown, m) * MathConstants<double>::twoPi / m; if (std::cos (t) <= 0) continue; const int peg = processor.peg (kind, q % n); const double y = middle - (radius + (peg == 1 ? 7 : peg == 2 ? 3.5 : 0)) * std::sin (t); if (std::abs (y - p.y) < best) { best = std::abs (y - p.y); at = q % n; }
    }
    return at >= 0;
}
void Pegs::mouseMove (const MouseEvent& e) { int k, at; setMouseCursor (find (e.position, k, at) ? MouseCursor::PointingHandCursor : ! processor.flat && processor.top < 0 && e.position.y > rail ? MouseCursor::UpDownResizeCursor : MouseCursor::NormalCursor); }
void Pegs::mouseDown (const MouseEvent& e)
{
    int k, at; brush = -1; turning = false; if (! find (e.position, k, at)) { turning = ! processor.flat && processor.top < 0 && e.position.y > rail; from = hand; return; }
    if (at < 0) { processor.choose (k); processor.strikeNow (k, .75f); return; } const int was = processor.peg (k, at); brush = e.mods.isPopupMenu() ? 0 : (was + 1) % 3; processor.setPeg (k, at, brush);
}
void Pegs::mouseDrag (const MouseEvent& e)
{
    if (turning) { hand = from - e.getDistanceFromDragStartY() * about() / (MathConstants<double>::twoPi * radius); shown = hand; repaint(); return; }
    int k, at; if (brush >= 0 && find (e.position, k, at) && at >= 0 && processor.peg (k, at) != brush) processor.setPeg (k, at, brush);
}
void Pegs::mouseUp (const MouseEvent&) { if (turning) hand = std::round (hand); turning = false; brush = -1; }
void Pegs::mouseWheelMove (const MouseEvent&, const MouseWheelDetails& w) { if (! processor.flat && processor.top < 0 && ! turning) hand -= (w.isReversed ? -1 : 1) * jlimit (-2.0, 2.0, w.deltaY * 4.0); }
void Pegs::look()
{
    const double was = shown; if (processor.top >= 0) { shown = processor.position; hand = std::round (shown); turning = false; } else if (! turning) { const double to = std::abs (hand - shown) > .5 ? hand : std::round (hand); shown += (to - shown) * .35; if (std::abs (to - shown) < .004) shown = to; if (std::abs (hand - to) > .001 && shown == to) hand = to; }
    float loud = 0; for (auto& g : processor.glow) loud += g.load() > .004f ? g.load() : 0.0f; const int n = (processor.changes * 64 + round()) * 4 + (processor.flat ? 2 : 0) + (processor.top >= 0 ? 1 : 0) + processor.chosen() * 7919; if (std::abs (shown - was) > 1e-6 || n != seen || std::abs (loud - loudness) > .004f) { seen = n; loudness = loud; repaint(); }
}
void Pegs::unroll (float scale)
{
    // The whole skin of the barrel, laid flat, with its holes and numbers. Only made again when the size or the number of places changes.
    scaled = scale; drilled = round(); const int m = about(), w = roundToInt ((right - left) * scale), h = roundToInt (MathConstants<float>::twoPi * radius * scale); staves = Image (Image::RGB, w, h, false, SoftwareImageType()); view = Image (Image::RGB, w, roundToInt (2 * radius * scale), false, SoftwareImageType());
    Graphics g (staves); g.setImageResamplingQuality (Graphics::highResamplingQuality); g.drawImage (art::picture (artdata::staves_jpg, artdata::staves_jpgSize), staves.getBounds().toFloat()); g.addTransform (AffineTransform::scale (scale)); const float each = MathConstants<float>::twoPi * radius / (float) m;
    for (int q = 0; q <= m; ++q)
    {
        const int i = q % drilled; const float y = each * (float) q; if (i % 4 == 0) { g.setColour (art::gilt.withAlpha (i == 0 ? .55f : .28f)); g.fillRect (columns - left, y - .5f, wide * (float) knock::things, 1.0f); }
        for (int l = 0; l < knock::things; ++l) { const auto c = Rectangle<float> (6.4f, 6.4f).withCentre ({ columns - left + wide * ((float) l + .5f), y }); g.setColour (Colour (0xffb98a58).withAlpha (.5f)); g.fillEllipse (c.translated (.3f, .8f)); g.setColour (Colour (0xff120804)); g.fillEllipse (c); }
        g.setFont (face (i % 4 == 0 ? 12.0f : 9.0f, i % 4 == 0)); g.setColour (Colour (0xffffe0a0).withAlpha (i % 4 == 0 ? 1.0f : .8f)); g.drawText (String (i + 1), Rectangle<float> (26, 16).withCentre ({ 18, y }), Justification::centred);
    }
}
void Pegs::paintBarrel (Graphics& g)
{
    const float s = jlimit (.5f, 2.0f, g.getInternalContext().getPhysicalPixelScaleFactor()); if (std::abs (s - scaled) > .001f || drilled != round()) unroll (s); const int m = about(); const double turn = MathConstants<double>::twoPi / m;
    {
        // Each line of the picture is a line of the skin, lit by the way it faces.
        const Image::BitmapData in (staves, Image::BitmapData::readOnly); Image::BitmapData to (view, Image::BitmapData::writeOnly); const int w = view.getWidth(), h = view.getHeight(), all = staves.getHeight();
        for (int j = 0; j < h; ++j)
        {
            const double up = jlimit (-.9999, .9999, 1 - 2 * (j + .5) / h), t = std::asin (up), deep = std::sqrt (1 - up * up), facing = jmax (0.0, .413 * up + .845 * deep), y = (j + .5) / s + middle - radius; const double v = (shown + (strikes - t) / turn) / m; const int first = (int) ((v - std::floor (v)) * all), many = jlimit (1, 4, (int) std::ceil (1 / deep));
            const int light = (int) (256 * (.24 + .92 * facing) * std::pow (deep, .22) * jlimit (.42, 1.0, .42 + .58 * (y - rail - 2) / 30) / many), shine = (int) (24 * std::pow (jmax (0.0, .215 * up + .96 * deep), 30)); const uint8* row_[4]; for (int k = 0; k < 4; ++k) row_[k] = in.getLinePointer (((first + (k % many)) % all + all) % all); auto* o = to.getLinePointer (j);
            for (int x = 0; x < w; ++x) for (int c = 0; c < 3; ++c) { int sum = 0; for (int k = 0; k < many; ++k) sum += row_[k][x * in.pixelStride + c]; o[x * to.pixelStride + c] = (uint8) jmin (255, (sum * light >> 8) + shine); }
        }
    }
    g.setOpacity (1); g.drawImage (view, Rectangle<float> (left, middle - radius, right - left, 2 * radius));
    const auto peg = art::picture (artdata::pegs_png, artdata::pegs_pngSize); const int n = round(); { const Graphics::ScopedSaveState keep (g); g.reduceClipRegion (0, (int) rail, getWidth(), getHeight() - (int) rail); g.setImageResamplingQuality (Graphics::highResamplingQuality);
        for (int q = 0; q < m; ++q)
        {
            const double t = strikes - wrapped (q - shown, m) * turn, a = radiansToDegrees (std::atan2 (std::sin (t), std::cos (t))); if (std::abs (a) > 104) continue; const int f = jlimit (0, 70, roundToInt ((a + 105) / 3));
            for (int l = 0; l < knock::things; ++l) if (const int p = processor.peg (knock::inOrder (l), q % n)) { const float x = columns + wide * ((float) l + .5f), y = middle - radius * (float) std::sin (t); g.drawImageTransformed (peg.getClippedImage ({ 96 * f, 96 * (p - 1), 96, 96 }), AffineTransform::translation (-48, -48).scaled (.5f).translated (x, y)); }
        }
        // The hammers' tails. A peg lifts one, and it drops as the peg goes by.
        const auto tail = art::picture (artdata::lever_png, artdata::lever_pngSize); for (int l = 0; l < knock::things; ++l) { float lift = 0; for (int i = 0; i < n; ++i) if (const int p = processor.peg (knock::inOrder (l), i)) { const float d = (float) wrapped (i - shown, n); lift = jmax (lift, (p == 1 ? 1.0f : .55f) * jlimit (0.0f, 1.0f, d >= 0 ? 1 - d / .6f : 1 + d / .2f)); } g.drawImage (tail, Rectangle<float> (60, 60).withCentre ({ columns + wide * ((float) l + .5f), 46.5f - 9 * lift })); }
    }
    g.setColour (art::gilt); const float y = middle - radius * std::sin (strikes); Path p; p.addTriangle (left - 11, y - 4.5f, left - 11, y + 4.5f, left - 3, y); p.addTriangle (right + 11, y - 4.5f, right + 11, y + 4.5f, right + 3, y); g.fillPath (p);
}
void Pegs::paintSheet (Graphics& g)
{
    // The same pegs as a chart on paper, with every place in sight.
    const Rectangle<float> r (left - 2, rail + 1, right - left + 4, 234); for (int k = 4; k > 0; --k) { g.setColour (Colours::black.withAlpha (.18f)); g.fillRect (r.translated (.7f * (float) k, .8f * (float) k)); } g.setColour (Colour (0xffece2c8)); g.fillRect (r); const int n = round(), top = processor.top; g.setColour (Colour (0x18604020)); for (int l = 1; l < knock::things; l += 2) g.fillRect (columns + wide * (float) l, r.getY(), wide, r.getHeight()); if (top >= 0) { g.setColour (art::gilt.withAlpha (.7f)); g.fillRect (r.getX(), sheetTop + row * (float) top, r.getWidth(), row); }
    for (int i = 0; i < n; ++i)
    {
        const float y = sheetTop + row * ((float) i + .5f); const bool beat = i % 4 == 0; g.setColour (Colour (0xff7896aa).withAlpha (beat ? .7f : .3f)); g.fillRect (columns, y - .4f, wide * (float) knock::things, .8f); g.setFont (face (beat ? 10.5f : 9.0f, beat)); g.setColour (beat ? art::red : art::pencil); g.drawText (String (i + 1), Rectangle<float> (left, y - 7, columns - left - 6, row), Justification::centredRight);
        for (int l = 0; l < knock::things; ++l) { const Point<float> c (columns + wide * ((float) l + .5f), y); const int p = processor.peg (knock::inOrder (l), i); g.setColour (p == 0 ? art::pencil.withAlpha (.45f) : art::red.withAlpha (p == 1 ? 1.0f : .6f)); const float d = p == 0 ? 2.6f : p == 1 ? 11.5f : 7.0f; g.fillEllipse (Rectangle<float> (d, d).withCentre (c)); }
    }
}
void Pegs::paintNames (Graphics& g)
{
    // On the ivory plates of the rail.
    static const char* words[knock::things][2] { { "Great", "drum" }, { "Hand", "bass" }, { "Hand", "tone" }, { "Hand", "slap" }, { "Talking", "drum" }, { "Frame", "drum" }, { "Claves", "" }, { "Wood", "block" }, { "Temple", "3" }, { "Slit", "drum" }, { "Door", "" }, { "Casta-", "nets" }, { "Coco-", "nut" }, { "Tin", "" }, { "Temple", "1" }, { "Temple", "2" }, { "Temple", "4" }, { "Temple", "5" } };
    for (int l = 0; l < knock::things; ++l)
    {
        const int k = knock::inOrder (l); const Rectangle<float> r (columns + wide * (float) l + 1.5f, 5.5f, 37, 28); const float v = jmin (1.0f, processor.glow[(size_t) k].load() * 2.5f); if (v > .02f) { g.setColour (Colour (0xffffb648).withAlpha (.7f * v)); g.fillRoundedRectangle (r, 2); } const bool now = processor.chosen() == k, one = words[k][1][0] == 0;
        g.setColour (now ? art::red : art::ink); g.setFont (face (8.6f, now)); g.drawFittedText (words[k][0], r.withHeight (one ? 28.0f : 15.0f).toNearestInt(), Justification::centred, 1, .75f); if (! one) g.drawFittedText (words[k][1], r.withTrimmedTop (13).toNearestInt(), Justification::centred, 1, .75f);
    }
}
void Pegs::paint (Graphics& g) { paintBarrel (g); if (processor.flat) paintSheet (g); paintNames (g); }

// The cards.
Card::Card (KnockProcessor& p, int i) : processor (p), index (i) { setMouseCursor (MouseCursor::PointingHandCursor); setRepaintsOnMouseActivity (true); refresh(); }
void Card::refresh() { setTitle ("Store " + String (index + 1) + ": " + processor.describe (index)); setTooltip (processor.kept (index) ? processor.describe (index) + ". Click to bring it back. Right-click to replace or clear it" : "Empty. Click to keep everything here, pegs and all"); repaint(); }
void Card::choose (int what) { if (what == 1) processor.keep (index); else if (what == 2) processor.clear (index); else if (what == 3) { processor.recall (index); if (processor.top < 0) processor.playAgain(); } }
void Card::mouseDown (const MouseEvent& e) { if (! e.mods.isPopupMenu()) return; PopupMenu m; const bool full = processor.kept (index); m.addItem (3, "Use", full); m.addItem (1, full ? "Replace with the present set" : "Keep the present set here"); m.addItem (2, "Clear", full); m.showMenuAsync (PopupMenu::Options().withTargetComponent (this), [safe = SafePointer<Card> (this)] (int r) { if (safe != nullptr) safe->choose (r); }); }
void Card::mouseUp (const MouseEvent& e) { if (! e.mods.isPopupMenu() && getLocalBounds().contains (e.getPosition())) choose (processor.kept (index) ? 3 : 1); }
void Card::paint (Graphics& g)
{
    // Laid down by hand: never quite straight. The pegs are as on the barrel: things across, places down.
    const float turned[] = { -.7f, .8f, -.3f, .6f, -.9f, .3f, .9f, -.5f }; const auto r = getLocalBounds().toFloat().reduced (3, 2.5f); g.addTransform (AffineTransform::rotation (degreesToRadians (turned[index]), r.getCentreX(), r.getCentreY())); for (int k = 3; k > 0; --k) { g.setColour (Colours::black.withAlpha (.16f)); g.fillRoundedRectangle (r.translated (.6f * (float) k, .8f * (float) k), 1.5f); }
    const bool full = processor.kept (index); g.setColour (isMouseOver() ? Colour (0xfffbf2d8) : Colour (0xffe6dcc2)); g.fillRect (r); g.setColour (full ? art::red : art::ink.withAlpha (.5f)); g.setFont (face (11, true)); g.drawText (String (index + 1), r.reduced (4, 2).removeFromTop (13), Justification::left); if (! full) return; bool any = false;
    g.setColour (art::pencil); for (int l = 0; l < knock::things; ++l) for (int i = 0; i < KnockProcessor::places; ++i) if (const auto p = (processor.storedPegs (index, knock::inOrder (l)) >> (2 * i)) & 3) { any = true; const float d = p == 1 ? 2.9f : 1.9f; g.fillEllipse (Rectangle<float> (d, d).withCentre ({ r.getX() + 17 + 2.6f * (float) l, r.getY() + 5 + 2.7f * (float) i })); }
    if (! any) { g.setFont (face (9, false, true)); g.drawFittedText (processor.describe (index).upToFirstOccurrenceOf (",", false, false), r.reduced (4, 14).toNearestInt(), Justification::centred, 2, .8f); }
}

void Handle::paint (Graphics& g)
{
    // A luggage label.
    g.addTransform (AffineTransform::rotation (-0.008f, (float) getWidth() / 2, (float) getHeight() / 2)); const auto r = getLocalBounds().toFloat().reduced (2, 2.5f); Path p; p.startNewSubPath (r.getX() + 11, r.getY()); p.lineTo (r.getTopRight()); p.lineTo (r.getBottomRight()); p.lineTo (r.getX() + 11, r.getBottom()); p.lineTo (r.getX(), r.getBottom() - 8); p.lineTo (r.getX(), r.getY() + 8); p.closeSubPath();
    for (int k = 3; k > 0; --k) { g.setColour (Colours::black.withAlpha (0.16f)); g.fillPath (p, AffineTransform::translation (0.6f * (float) k, 0.7f * (float) k)); } g.setColour (Colour (isMouseOver() ? 0xffdcb87c : 0xffceaa70)); g.fillPath (p);
    const Point<float> eye (r.getX() + 13, r.getCentreY()); g.setColour (art::red); g.fillEllipse (Rectangle<float> (10, 10).withCentre (eye)); g.setColour (Colour (0xff1e140e)); g.fillEllipse (Rectangle<float> (4, 4).withCentre (eye)); g.setColour (art::ink); g.setFont (art::face (12.5f)); g.drawText ("Drag as WAV", r, Justification::centred);
}
void Handle::mouseDrag (const MouseEvent& e) { if (dragging || e.getDistanceFromDragStart() < 6 || make == nullptr) return; dragging = true; if (const auto f = make(); f.existsAsFile()) DragAndDropContainer::performExternalDragDropOfFiles ({ f.getFullPathName() }, false, this); }

void Tag::paintButton (Graphics& g, bool over, bool down)
{
    const auto r = getLocalBounds().toFloat().reduced (1); g.setColour (paper ? Colour (over ? 0xffd9c9a0 : 0xffe6dcc2) : Colours::black.withAlpha (over ? 0.2f : 0.45f)); g.fillRoundedRectangle (r, 4); g.setColour (paper ? art::red : art::gilt.withAlpha (over ? 1.0f : 0.75f)); g.drawRoundedRectangle (r, 4, hasKeyboardFocus (true) ? 2.0f : 1.0f);
    g.setFont (art::face (12)); const auto t = r.translated (0, down ? 1.0f : 0.0f); if (paper) { g.setColour (art::ink); g.drawText (getButtonText(), t, Justification::centred); } else art::gold (g, getButtonText(), t, Justification::centred);
}

About::About() { setTitle ("About The Knock Machine"); setDescription ("Eighteen things to knock on, all calculated, and a pegged barrel to play them."); setWantsKeyboardFocus (true); setFocusContainerType (FocusContainerType::keyboardFocusContainer); addAndMakeVisible (done); done.onClick = [this] { close(); }; }
void About::show() { setVisible (true); toFront (false); if (isShowing()) done.grabKeyboardFocus(); }
bool About::keyPressed (const KeyPress& k) { if (k == KeyPress::escapeKey) close(); return true; }
void About::resized() { done.setBounds (card().toNearestInt().removeFromBottom (72).withSizeKeepingCentre (96, 28)); }
void About::paint (Graphics& g)
{
    g.fillAll (Colours::black.withAlpha (.62f)); auto r = card(); for (int k = 6; k > 0; --k) { g.setColour (Colours::black.withAlpha (.1f)); g.fillRoundedRectangle (r.translated (0, 1.5f * (float) k).expanded ((float) k), 5); } g.setColour (Colour (0xfff6ecd2)); g.fillRoundedRectangle (r, 3); g.setColour (art::red); g.drawRect (r.reduced (10), 1.5f); g.drawRect (r.reduced (14), .6f);
    const auto line = [&] (const String& t, float y, float high, Font f, Colour c, Justification j = Justification::topLeft) { g.setFont (f); g.setColour (c); g.drawFittedText (t, Rectangle<float> (r.getX() + 50, r.getY() + y, r.getWidth() - 100, high).toNearestInt(), j, 6, 1.0f); };
    line ("The Knock Machine", 34, 34, face (24, true), art::ink); line ("Version " JucePlugin_VersionString, 68, 18, face (11), art::pencil); line ("Eighteen things to knock on, and a barrel to do the knocking.", 98, 24, face (14, false, true), art::ink);
    line ("Every sound is calculated. The drums, blocks and the rest follow the usual ratios for things of their kind. The door was fitted to measurements of real knocks. No recordings are in it.", 138, 44, face (12), art::ink);
    line ("The barrel works as in a musical box or a church carillon: a peg comes round, lifts the tail of a hammer, and lets it fall.", 196, 44, face (12), art::ink);
    line (String::fromUTF8 ("Copyright \xc2\xa9 2026 Stephen Hobley.\nFree software, with no warranty, under the GNU Affero General Public License, version 3.\nAn independent work, not made or endorsed by the BBC."), r.getHeight() - 128, 46, face (10.5f), art::pencil, Justification::centred);
}

// The window.
File KnockEditor::inDocuments() const { return File::getSpecialLocation (File::userDocumentsDirectory).getChildFile ("The Knock Machine").getNonexistentChildFile ("Knock " + Time::getCurrentTime().formatted ("%Y-%m-%d %H-%M-%S"), ".wav"); }
File KnockEditor::manualFor (const File& program)
{
    const String name ("The Knock Machine Manual.pdf"); for (auto& f : { program.getSiblingFile (name), program.getParentDirectory().getSiblingFile ("Resources").getChildFile (name) }) if (f.existsAsFile()) return f;
    return {};
}
void KnockEditor::openManual()
{
    const auto f = manualFor (File::getSpecialLocation (File::currentExecutableFile));
    if (f == File() || ! f.startAsProcess()) AlertWindow::showMessageBoxAsync (MessageBoxIconType::InfoIcon, "The Knock Machine", "The manual could not be opened. It is \"The Knock Machine Manual.pdf\", which came with the plugin.");
}
void KnockEditor::save()
{
    chooser = std::make_unique<FileChooser> ("Save this sound", inDocuments(), "*.wav");
    chooser->launchAsync (FileBrowserComponent::saveMode | FileBrowserComponent::canSelectFiles | FileBrowserComponent::warnAboutOverwriting, [this] (const FileChooser& c) { const auto f = c.getResult(); if (f != File() && ! processor.writeWav (f.withFileExtension ("wav"))) AlertWindow::showMessageBoxAsync (MessageBoxIconType::WarningIcon, "The Knock Machine", "That file could not be written."); });
}
static void dress (Slider& s, const RangedAudioParameter& p) { const auto unit = p.getLabel(); s.setTextValueSuffix (unit == "c/s" || unit == "ms" || unit == "dB" || unit == "s" ? " " + unit : String()); s.setDoubleClickReturnValue (true, p.convertFrom0to1 (p.getDefaultValue())); s.setTitle (p.getName (64)); }
std::unique_ptr<Slider> KnockEditor::dial (int x, int y, const char* tip) { auto s = std::make_unique<Slider> (Slider::RotaryHorizontalVerticalDrag, Slider::TextBoxBelow); s->setTextBoxStyle (Slider::TextBoxBelow, false, 66, 15); s->setColour (Slider::textBoxTextColourId, Colour (0xff15171a)); s->setColour (Slider::textBoxOutlineColourId, Colours::transparentBlack); s->setBounds (x - 33, y + 34, 66, 73); s->setTooltip (tip); content.addAndMakeVisible (*s); return s; }
void KnockEditor::knob (int x, int y, const char* id, const char* text, const char* tip) { Control c; auto s = dial (x, y, tip); c.slider = std::make_unique<State::SliderAttachment> (processor.state, id, *s); dress (*s, *processor.state.getParameter (id)); c.label = text; c.part = std::move (s); controls.push_back (std::move (c)); }
void KnockEditor::lever (int x, int y, int w, const char* id, const char* text, const char* tip) { Control c; auto b = std::make_unique<ToggleButton> (text); b->setBounds (x - 9, y - 6, w + 9, 46); b->setTitle (processor.state.getParameter (id)->getName (64)); b->setTooltip (tip); content.addAndMakeVisible (*b); c.button = std::make_unique<State::ButtonAttachment> (processor.state, id, *b); c.part = std::move (b); controls.push_back (std::move (c)); }
void KnockEditor::choice (int x, int y, int w, const char* id, const char* text, const char* tip) { Control c; auto b = std::make_unique<ComboBox>(); b->addItemList (dynamic_cast<AudioParameterChoice*> (processor.state.getParameter (id))->choices, 1); b->setBounds (x, y, w, 24); b->setTitle (processor.state.getParameter (id)->getName (64)); b->setTooltip (tip); content.addAndMakeVisible (*b); c.box = std::make_unique<State::ComboBoxAttachment> (processor.state, id, *b); c.label = text; c.part = std::move (b); controls.push_back (std::move (c)); }
void KnockEditor::follow (int kind) { followed = kind; for (size_t p = 0; p < own.size(); ++p) { ties[p] = nullptr; const auto name = KnockProcessor::id (kind, (int) p); dress (*own[p], *processor.state.getParameter (name)); ties[p] = std::make_unique<State::SliderAttachment> (processor.state, name, *own[p]); } repaint(); }

KnockEditor::KnockEditor (KnockProcessor& p) : AudioProcessorEditor (p), pegs (p), processor (p)
{
    setLookAndFeel (&style); addAndMakeVisible (content); content.setInterceptsMouseClicks (false, true); for (int i = 0; i < knock::things; ++i) { auto* q = pads.add (new Pad (p, i)); content.addAndMakeVisible (q); }
    for (int i = 0; i < knock::things; ++i) pads[knock::inOrder (i)]->setBounds (14 + roundToInt (119.2 * (i % 9)), 42 + 108 * (i / 9), 118, 106);
    presets.getProperties().set ("framed", true); presets.addItemList (KnockProcessor::presetNames(), 1); presets.setTextWhenNothingSelected ("Choose a set"); presets.setTitle ("Presets"); content.addAndMakeVisible (presets); presets.setBounds (252, 9, 230, 24); presets.onChange = [this] { processor.usePreset (presets.getSelectedItemIndex()); };
    const char* tip[] { "Higher or lower, in semitones", "How long it rings. Low is a hand laid on it", "What strikes it, from soft felt to bare wood", "Where it is struck. Clicking on it sets this too", "How far its pitch moves while it sounds, in semitones, as when a talking drum is squeezed", "How loud it is against the others", "Left or right" }; for (size_t i = 0; i < own.size(); ++i) own[i] = dial (62 + 86 * (int) i, 264, tip[i]);
    knob (674, 264, "vary", "Vary", "How much one blow differs from the next"); knob (748, 264, "output", "Output", "Loudness"); for (int i = 0; i < KnockProcessor::stores; ++i) { auto* c = cards.add (new Card (p, i)); content.addAndMakeVisible (c); c->setBounds (799 + 72 * (i % 4), 266 + 57 * (i / 4), 71, 55); }
    content.addAndMakeVisible (pegs); pegs.setBounds (14, 388, 802, 272); groups.push_back ({ "The barrel", { 826, 388, 260, 272 } }); choice (840, 430, 112, "turn", "Turning", "With the song: it turns while the song plays. Always: it turns by itself too"); choice (964, 430, 108, "step", "Step", "The time from one place to the next"); knob (896, 452, "round", "Places round", "How many places there are before the pattern comes round again"); knob (1018, 452, "swing", "Swing", "How late every other place is");
    const auto key = [this] (TextButton& b, int x, int y, const char* help_) { content.addAndMakeVisible (b); b.setBounds (x, y, 112, 26); b.setTooltip (help_); }; key (flat, 838, 566, "Shows the same pegs as a chart, with every place in sight. Easier while the barrel turns"); flat.onClick = [this] { processor.flat = ! processor.flat; timerCallback(); }; key (bare, 962, 566, "Takes out every peg"); bare.onClick = [this] { processor.clearPegs(); }; key (again, 838, 596, "Strikes the last thing again, with the settings as they are now"); again.onClick = [this] { processor.playAgain(); }; key (saver, 962, 596, "The last blow, or two turns of the barrel if it is turning"); saver.onClick = [this] { save(); };
    content.addAndMakeVisible (handle); handle.setBounds (836, 625, 240, 30); handle.setMouseCursor (MouseCursor::DraggingHandCursor); handle.setRepaintsOnMouseActivity (true); handle.setTooltip ("Drag from here to a track or a folder: the last blow, or two turns of the barrel if it is turning. The file is kept in Documents, The Knock Machine"); handle.make = [this] { const auto f = inDocuments(); return processor.writeWav (f) ? f : File(); };
    const int y = 666; groups.push_back ({ "Filter", { 14, 668, 222, 114 } }); lever (26, y + 48, 62, "filter", "On", "Takes away part of the sound"); knob (128, y, "lowcut", "Low cut", "Takes away what is below"); knob (198, y, "highcut", "High cut", "Takes away what is above"); groups.push_back ({ "Tape", { 244, 668, 222, 114 } }); lever (256, y + 48, 62, "tape", "On", "Recorded on tape"); knob (358, y, "drive", "Drive", "How far it is recorded too loud"); knob (428, y, "wobble", "Wobble", "An unsteady machine");
    groups.push_back ({ "Echo", { 474, 668, 380, 114 } }); lever (486, y + 48, 62, "echo", "On", "Repeats off tape"); choice (558, y + 54, 104, "echosync", "Step", "In time with the song, or free"); knob (690, y, "echotime", "Time", "When it is free: the time between repeats"); knob (755, y, "again", "Repeats", "How much goes round again"); knob (820, y, "echomuch", "Amount", "How loud the repeats are"); groups.push_back ({ "Plate", { 862, 668, 224, 114 } }); lever (874, y + 48, 62, "plate", "On", "A big metal plate, for reverberation"); knob (978, y, "platetime", "Length", "How long it lasts"); knob (1048, y, "platemuch", "Amount", "How loud it is");
    content.addAndMakeVisible (help); help.setBounds (822, 9, 48, 25); help.setTooltip ("Opens the manual, a PDF"); help.onClick = [this] { openManual(); }; content.addAndMakeVisible (about); about.setBounds (876, 9, 52, 25); about.setTooltip ("What this is"); about.onClick = [this] { card.show(); }; content.addChildComponent (card); card.setBounds (0, 0, width, height);
    follow (p.chosen()); setResizable (true, true); getConstrainer()->setFixedAspectRatio ((double) width / height); setResizeLimits (width * 2 / 3, height * 2 / 3, width * 2, height * 2); setSize (width, height); timerCallback(); startTimerHz (40);
}
void KnockEditor::timerCallback()
{
    const int k = processor.chosen(); if (k != followed) follow (k); for (int i = 0; i < pads.size(); ++i) pads[i]->look (i == k); pegs.look(); flat.setButtonText (processor.flat ? "Roll it up" : "Lay it flat"); if (const int n = processor.changes; n != seen) { seen = n; for (auto* c : cards) c->refresh(); }
    const int h = processor.heard; const float db = Decibels::gainToDecibels (processor.loud.load(), -50.0f); const int now = roundToInt (116 * jlimit (0.0f, 1.0f, (db + 50) / 50)); const auto say = h >= 0 && h < KnockProcessor::tuneFrom && KnockProcessor::kindOn (h) < 0 ? "There is nothing on " + KnockProcessor::noteName (h) : "From " + KnockProcessor::noteName (KnockProcessor::tuneFrom) + " up, keys play: " + String (knock::thing (k).name).toLowerCase(); if (now != bar || say != said) { bar = now; said = say; repaint (0, 0, getWidth(), getHeight() * 42 / height); }
}
void KnockEditor::paint (Graphics& g)
{
    g.addTransform (AffineTransform::scale ((float) getWidth() / width)); g.setImageResamplingQuality (Graphics::mediumResamplingQuality); backdrop.draw (g);
    g.setFont (face (18.5f, true)); art::gold (g, "The Knock Machine", { 30, 6, 216, 30 }, Justification::centredLeft); g.setFont (face (12, false, true)); art::gold (g, said, { 502, 7, 312, 28 }, Justification::centredLeft); g.setColour (bar > 108 ? Colour (0xffe04a30) : Colour (0xffe2a03c)); g.fillRoundedRectangle (942.0f, 19.0f, (float) bar, 5.0f, 2);
    g.setFont (face (12.5f, true)); for (auto& x : groups) art::engraved (g, x.title, x.area.toFloat().withTrimmedLeft (22).withTrimmedTop (4).withHeight (18), Justification::centredLeft); art::engraved (g, knock::thing (followed).name, { 36, 268, 300, 18 }, Justification::centredLeft);
    static const char* names[] { "Pitch", "Ring", "Stick", "Place", "Bend", "Level", "Side" }; g.setFont (face (11)); const auto over = [&] (const Component& c, const String& t, bool turns) { const auto r = c.getBounds().toFloat(); art::engraved (g, t, { r.getX() - (turns ? 8.0f : -2.0f), r.getY() - (turns ? 14.0f : 17.0f), r.getWidth() + 16, 15 }, turns ? Justification::centred : Justification::centredLeft); }; for (size_t i = 0; i < own.size(); ++i) over (*own[i], names[i], true); for (auto& c : controls) if (c.label.isNotEmpty()) over (*c.part, c.label, c.slider != nullptr);
}
void KnockEditor::resized() { content.setBounds (0, 0, width, height); content.setTransform (AffineTransform::scale ((float) getWidth() / width)); }
