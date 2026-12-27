#include "Processor.h"
#include "Editor.h"
using namespace juce;

const StringArray& KnockProcessor::steps() { static const StringArray s { "1/32", "1/16 triplet", "1/16", "1/8 triplet", "1/8", "1/8 dotted", "1/4", "1/2" }; return s; }
double KnockProcessor::stepBeats (int i) { static const double b[] = { .125, 1 / 6.0, .25, 1 / 3.0, .5, .75, 1, 2 }; return b[jlimit (0, 7, i)]; }
String KnockProcessor::id (int kind, int part) { static const char* n[] { "pitch", "ring", "stick", "place", "bend", "level", "side" }; return "t" + String (kind) + n[part]; }

static AudioProcessorValueTreeState::ParameterLayout makeParameters()
{
    AudioProcessorValueTreeState::ParameterLayout layout;
    auto number = [&] (const String& id, const String& name, float lo, float hi, float def, const char* unit, int places, float middle = 0) { NormalisableRange<float> range (lo, hi); if (middle > 0) range.setSkewForCentre (middle); layout.add (std::make_unique<AudioParameterFloat> (ParameterID (id, 1), name, range, def, AudioParameterFloatAttributes().withLabel (unit).withStringFromValueFunction ([places] (float v, int) { return places > 0 ? String (v, places) : String (roundToInt (v)); }))); };
    auto toggle = [&] (const char* id, const char* name) { layout.add (std::make_unique<AudioParameterBool> (ParameterID (id, 1), name, false)); };
    auto choice = [&] (const char* id, const char* name, StringArray of, int def) { layout.add (std::make_unique<AudioParameterChoice> (ParameterID (id, 1), name, of, def)); };
    StringArray names; for (int i = 0; i < knock::things; ++i) names.add (knock::thing (i).name); choice ("chosen", "Chosen", names, 0);
    number ("vary", "Vary", 0, 10, 2, "", 1); number ("output", "Output", -24, 12, 0, "dB", 1);
    choice ("turn", "Barrel", { "Stopped", "With the song", "Always" }, 0); layout.add (std::make_unique<AudioParameterInt> (ParameterID ("round", 1), "Places Round", 2, KnockProcessor::places, KnockProcessor::places)); choice ("step", "Barrel Step", KnockProcessor::steps(), 2); number ("swing", "Swing", 0, 10, 0, "", 1);
    toggle ("filter", "Filter"); number ("lowcut", "Low Cut", 20, 4000, 30, "c/s", 0, 300); number ("highcut", "High Cut", 100, 16000, 8000, "c/s", 0, 1500); toggle ("tape", "Tape"); number ("drive", "Tape Drive", 0, 10, 3, "", 1); number ("wobble", "Wobble", 0, 10, 0, "", 1);
    toggle ("echo", "Echo"); choice ("echosync", "Echo Step", [] { auto s = KnockProcessor::steps(); s.insert (0, "Free"); return s; }(), 0); number ("echotime", "Echo Time", 20, 2000, 300, "ms", 0, 350); number ("again", "Echo Repeats", 0, 10, 4, "", 1); number ("echomuch", "Echo Amount", 0, 10, 4, "", 1); toggle ("plate", "Plate"); number ("platetime", "Plate Length", .5f, 12, 1.5f, "s", 1, 4); number ("platemuch", "Plate Amount", 0, 10, 3, "", 1);
    // Last, so that a new thing's come after all the others.
    for (int i = 0; i < knock::things; ++i)
    {
        const auto s = knock::standard (i); const String n (names[i] + " "); const auto id = [i] (int part) { return KnockProcessor::id (i, part); };
        number (id (0), n + "Pitch", -24, 24, 0, "semitones", 1); number (id (1), n + "Ring", 0, 10, 5, "", 1); number (id (2), n + "Stick", 0, 10, 5, "", 1); number (id (3), n + "Place", 0, 10, (float) s.place * 10, "", 1); number (id (4), n + "Bend", -12, 12, (float) s.bend, "semitones", 1); number (id (5), n + "Level", -36, 9, 0, "dB", 1); number (id (6), n + "Side", -10, 10, (float) (s.side * 20 - 10), "", 1);
    }
    return layout;
}
KnockProcessor::KnockProcessor() : AudioProcessor (BusesProperties().withOutput ("Output", AudioChannelSet::stereo())), state (*this, nullptr, "TheKnockMachine", makeParameters()) { for (int i = 0; i < knock::things; ++i) for (int p = 0; p < parts; ++p) own[(size_t) i][(size_t) p] = state.getRawParameterValue (id (i, p)); }
bool KnockProcessor::isBusesLayoutSupported (const BusesLayout& l) const { const auto& s = l.getMainOutputChannelSet(); return l.inputBuses.isEmpty() && (s == AudioChannelSet::mono() || s == AudioChannelSet::stereo()); }
void KnockProcessor::prepareToPlay (double rate, int) { engine.prepare (rate); asked = -1; wheel = 0; free = 0; }
double KnockProcessor::tuned (int kind, int note) { const double t = knock::thing (kind).tone; return knock::hertz (note) * std::pow (2.0, std::round (std::log2 (t / knock::hertz (tuneFrom + 12)))) / t; }

int KnockProcessor::kindOn (int note) { static const int blocks[] { knock::temple1, knock::temple2, knock::templeBlock, knock::temple4, knock::temple5 }; const int n = note - firstKey; return n < 0 ? -1 : n <= knock::tin ? n : n < 19 ? blocks[n - 14] : -1; }
int KnockProcessor::keyOf (int kind) { for (int n = tuneFrom; --n >= firstKey;) if (kindOn (n) == kind) return n; return -1; }

knock::Settings KnockProcessor::settings (bool still) const
{
    knock::Settings s; for (size_t i = 0; i < knock::things; ++i) { const auto v = [&] (int p) { return (double) own[i][(size_t) p]->load(); }; auto& t = s.strike[i]; t.pitch = std::pow (2.0, v (pitch) / 12); t.ring = std::pow (2.0, (v (ring) - 5) / 1.8); t.stick = v (stick) / 10; t.place = v (place) / 10; t.bend = v (bend); t.level = v (level) <= -35.9 ? 0 : knock::gain (v (level)); t.side = (v (side) + 10) / 20; }
    s.vary = value ("vary") / 10; s.bend = still ? 1 : std::pow (2.0, wheel / 12); s.filter = { value ("filter") > .5f, value ("lowcut"), value ("highcut") }; if (value ("tape") > .5f) { s.drive = jmax (.001, value ("drive") / 10.0); s.wobble = value ("wobble") / 5; }
    if (value ("echo") > .5f) s.echo = value ("echomuch") / 10; const int step = (int) value ("echosync"); s.echoTime = step == 0 ? value ("echotime") / 1000 : stepBeats (step - 1) * 60 / tempo; s.again = value ("again") / 10; if (value ("plate") > .5f) s.plate = value ("platemuch") / 10; s.plateTime = value ("platetime"); s.output = Decibels::decibelsToGain (value ("output")); return s;
}

void KnockProcessor::processBlock (AudioBuffer<float>& buffer, MidiBuffer& messages)
{
    ScopedNoDenormals noDenormals; const int total = buffer.getNumSamples(); if (total == 0) return; bool playing = false; double beat = 0;
    if (auto* h = getPlayHead()) if (const auto p = h->getPosition()) { if (const auto b = p->getBpm()) if (*b > 1) tempo = *b; if (p->getIsPlaying()) if (const auto q = p->getPpqPosition()) { playing = true; beat = *q; } }
    auto s = settings(); auto* out = buffer.getWritePointer (0); auto* right = buffer.getNumChannels() > 1 ? buffer.getWritePointer (1) : nullptr; auto next = messages.begin();
    const auto strike = [&] (int kind, float hard, double ratio) { engine.on (kind, hard, s, ratio); lastKind = kind; lastHard = hard; lastRatio = ratio; };
    if (const float hard = asked.exchange (-1); hard >= 0) engine.on (lastKind, hard, s, lastRatio);
    // What the barrel strikes in this block, in order.
    struct Hit { int at, place; }; std::array<Hit, 64> hits; int count = 0, done = 0; const int turn = (int) value ("turn");
    if (turn == 2 || (turn == 1 && playing))
    {
        const double step = stepBeats ((int) value ("step")), each = tempo / 60 / getSampleRate() / step, from = playing ? beat / step : free; const int round = (int) value ("round");
        knock::Barrel::turn (from, each, total, round, value ("swing") / 10, [&] (int at, int place) { if (count < (int) hits.size()) hits[(size_t) count++] = { at, place }; }); free = from + each * total; position = free; const int now = (int) std::floor (free - each); top = ((now % round) + round) % round;
    }
    else { free = 0; top = -1; }
    for (int i = 0; i < total; ++i)
    {
        for (; done < count && hits[(size_t) done].at <= i; ++done) for (int k = 0; k < knock::things; ++k) if (const int p = peg (k, hits[(size_t) done].place)) engine.on (k, hardness (p), s);
        for (; next != messages.end() && (*next).samplePosition <= i; ++next)
        {
            const auto m = (*next).getMessage();
            if (m.isNoteOn()) { const int n = m.getNoteNumber(); if (n >= tuneFrom) strike (chosen(), m.getFloatVelocity(), tuned (chosen(), n)); else if (const int k = kindOn (n); k >= 0) strike (k, m.getFloatVelocity(), 1); heard = n; }
            else if (m.isPitchWheel()) { wheel = 2.0 * (m.getPitchWheelValue() - 8192) / 8192; s.bend = std::pow (2.0, wheel / 12); } else if (m.isAllNotesOff() || m.isAllSoundOff()) engine.allOff();
        }
        const auto v = engine.next (s); if (right != nullptr) { out[i] = (float) v.left; right[i] = (float) v.right; } else out[i] = (float) ((v.left + v.right) / 2);
    }
    messages.clear(); for (int ch = 2; ch < buffer.getNumChannels(); ++ch) buffer.clear (ch, 0, total); for (int k = 0; k < knock::things; ++k) glow[(size_t) k] = (float) engine.loudness (k); loud = buffer.getMagnitude (0, total);
}

void KnockProcessor::put (RangedAudioParameter& p, float v) { if (std::abs (v - p.getValue()) > 1e-6f) { p.beginChangeGesture(); p.setValueNotifyingHost (v); p.endChangeGesture(); } }
void KnockProcessor::choose (int kind) { auto* p = state.getParameter ("chosen"); put (*p, p->convertTo0to1 ((float) kind)); }
void KnockProcessor::setPeg (int kind, int at, int what) { auto& p = pegs[(size_t) kind]; p = (p.load() & ~(3u << (2 * at))) | ((uint32_t) what << (2 * at)); ++changes; }
void KnockProcessor::clearPegs() { for (auto& p : pegs) p = 0; ++changes; }
bool KnockProcessor::anyPegs() const { for (auto& p : pegs) if (p != 0) return true; return false; }

// Stores.
bool KnockProcessor::kept (int i) const { return isPositiveAndBelow (i, (int) stores) && store[(size_t) i].isValid(); }
void KnockProcessor::keep (int i)
{
    if (! isPositiveAndBelow (i, (int) stores)) return; ValueTree t ("STORE"); t.setProperty ("place", i, nullptr); for (int k = 0; k < knock::things; ++k) t.setProperty ("pegs" + String (k), (int64) pegs[(size_t) k].load(), nullptr);
    for (auto* raw : getParameters()) if (auto* p = dynamic_cast<RangedAudioParameter*> (raw)) if (! stays (p->getParameterID())) t.setProperty ("p_" + p->getParameterID(), p->convertFrom0to1 (p->getValue()), nullptr); store[(size_t) i] = t; ++changes;
}
void KnockProcessor::recall (int i)
{
    if (! kept (i)) return; const auto& t = store[(size_t) i]; for (int k = 0; k < knock::things; ++k) pegs[(size_t) k] = storedPegs (i, k); lastKind = jlimit (0, knock::things - 1, (int) t["p_chosen"]); lastRatio = 1;
    for (auto* raw : getParameters()) if (auto* p = dynamic_cast<RangedAudioParameter*> (raw)) if (const Identifier n ("p_" + p->getParameterID()); t.hasProperty (n)) put (*p, p->convertTo0to1 ((float) t[n])); ++changes;
}
void KnockProcessor::clear (int i) { if (kept (i)) { store[(size_t) i] = {}; ++changes; } }
uint32_t KnockProcessor::storedPegs (int i, int kind) const { return kept (i) ? (uint32_t) (int64) store[(size_t) i]["pegs" + String (kind)] : 0; }
String KnockProcessor::describe (int i) const { if (! kept (i)) return "Empty"; StringArray s; for (int k = 0; k < knock::things; ++k) if (storedPegs (i, k) != 0) s.add (knock::thing (k).name); return s.isEmpty() ? knock::thing ((int) store[(size_t) i]["p_chosen"]).name + String (", no pegs") : s.joinIntoString (", "); }

AudioBuffer<float> KnockProcessor::rendered (double rate) const
{
    auto e = std::make_unique<knock::Engine>(); e->prepare (rate); const auto s = settings (true); const bool barrel = value ("turn") > .5f && anyPegs(); const double step = stepBeats ((int) value ("step")), each = tempo / 60 / rate / step; const int round = (int) value ("round"), most = (int) (rate * 60), start = barrel ? jmin (most - (int) (rate * 15), (int) std::round (2 * round / each)) : (int) (rate * .02);
    std::vector<std::pair<int, int>> hits; if (barrel) knock::Barrel::turn (0, each, start, round, value ("swing") / 10, [&] (int at, int place) { hits.push_back ({ at, place }); }); else e->on (lastKind, lastHard, s, lastRatio);
    AudioBuffer<float> y (2, most); size_t done = 0; int n = 0, quiet = 0; const int patience = (int) (rate * (s.echo > 0 ? s.echoTime + .3 : s.plate > 0 ? .5 : .1));
    for (; n < most; ++n) { for (; done < hits.size() && hits[done].first <= n; ++done) for (int k = 0; k < knock::things; ++k) if (const int p = peg (k, hits[done].second)) e->on (k, hardness (p), s); const auto v = e->next (s); y.setSample (0, n, (float) v.left); y.setSample (1, n, (float) v.right); quiet = std::max (std::abs (v.left), std::abs (v.right)) < .0002 ? quiet + 1 : 0; if (n >= start && quiet >= patience) break; }
    n = jlimit (1, most, jmax (start, n - jmax (0, quiet - (int) (rate * .02)))); y.setSize (2, n, true); const int fade = jmin (n, (int) (rate * .01)); y.applyGainRamp (n - fade, fade, 1, 0); return y;
}
bool KnockProcessor::writeWav (const File& f) const
{
    const auto y = rendered (48000); if (! f.getParentDirectory().createDirectory() || ! f.deleteFile()) return false; std::unique_ptr<OutputStream> out = f.createOutputStream(); if (out == nullptr) return false;
    WavAudioFormat wav; auto w = wav.createWriterFor (out, AudioFormatWriterOptions().withSampleRate (48000).withNumChannels (2).withBitsPerSample (24)); return w != nullptr && w->writeFromAudioSampleBuffer (y, 0, y.getNumSamples());
}
void KnockProcessor::getStateInformation (MemoryBlock& block)
{
    auto t = state.copyState(); ValueTree b ("BARREL"); for (int k = 0; k < knock::things; ++k) b.setProperty ("pegs" + String (k), (int64) pegs[(size_t) k].load(), nullptr); t.appendChild (b, nullptr); for (auto& s : store) if (s.isValid()) t.appendChild (s.createCopy(), nullptr); if (auto xml = t.createXml()) copyXmlToBinary (*xml, block);
}
void KnockProcessor::setStateInformation (const void* data, int size)
{
    auto xml = getXmlFromBinary (data, size); if (xml == nullptr || ! xml->hasTagName (state.state.getType())) return; auto t = ValueTree::fromXml (*xml); for (auto& s : store) s = {}; for (auto& p : pegs) p = 0;
    for (int i = t.getNumChildren(); --i >= 0;) { auto c = t.getChild (i); if (c.hasType ("STORE")) { t.removeChild (i, nullptr); if (const int at = c["place"]; isPositiveAndBelow (at, (int) stores)) store[(size_t) at] = c; } else if (c.hasType ("BARREL")) { t.removeChild (i, nullptr); for (int k = 0; k < knock::things; ++k) pegs[(size_t) k] = (uint32_t) c["pegs" + String (k)].toString().getLargeIntValue(); } }
    state.replaceState (t); lastKind = chosen(); lastRatio = 1; ++changes;
}

// Each lists only what differs from the standard settings, and its pegs: X hard, o soft. The patterns are our own.
struct Preset { const char* name; std::vector<std::pair<const char*, double>> values; std::vector<std::pair<int, const char*>> pegs; };
static const std::vector<Preset>& presets()
{
    using namespace knock; static const std::vector<Preset> all {
        { "Everything as first made", {}, {} },
        { "Round the fire", { { "plate", 1 }, { "platemuch", 2 } }, { { greatDrum, "X.....o.X......." }, { handBass, "...X......X....." }, { handTone, ".....oX......oX." }, { handSlap, "....X.......X..o" }, { claves, "X..X..X...X.X..." } } },
        { "Twelve in a ring", { { "round", 12 }, { "step", 3 }, { "plate", 1 }, { "platemuch", 1.5 } }, { { greatDrum, "X.....X....." }, { slitDrum, "..X.o..X..o." }, { claves, "X.X.X..X.X.X" }, { frameDrum, "...X.....X.." } } },
        { "Horses, at a trot", { { "round", 8 }, { "step", 2 }, { "vary", 4 }, { "chosen", coconut } }, { { coconut, "X.oX..o." } } },
        { "The wooden clock", { { "round", 8 }, { "step", 4 }, { "vary", 0 }, { "chosen", woodBlock } }, { { woodBlock, "X...X..." }, { claves, "..o...o." }, { templeBlock, "X......o" } } },
        { "Someone at the door", { { "chosen", door }, { "plate", 1 }, { "platetime", 2.5 }, { "step", 2 } }, { { door, "X..X..X........." } } },
        { "Something at the door", { { "chosen", door }, { "t10pitch", -13 }, { "t10ring", 7.5 }, { "t10stick", 2 }, { "plate", 1 }, { "platetime", 6 }, { "platemuch", 6 }, { "round", 16 }, { "step", 4 } }, { { door, "X...X...X......." }, { greatDrum, "............o..." } } },
        { "Kitchen cupboard", { { "vary", 5 }, { "tape", 1 }, { "drive", 4 }, { "chosen", tin } }, { { tin, "X..o..X...o..o.." }, { door, "....X.......X..." }, { castanets, "..o.o.o...oo..o." }, { coconut, "X.....X..X......" } } },
        { "Talking, far away", { { "chosen", talkingDrum }, { "t4bend", 7 }, { "filter", 1 }, { "highcut", 1800 }, { "echo", 1 }, { "echosync", 5 }, { "plate", 1 }, { "platemuch", 5 } }, { { talkingDrum, "X.....X...o....." } } },
        { "Small machine, on tape", { { "round", 14 }, { "step", 2 }, { "tape", 1 }, { "drive", 7 }, { "wobble", 3 }, { "echo", 1 }, { "echosync", 6 }, { "again", 5 }, { "chosen", templeBlock } }, { { templeBlock, "X..o..X..o...." }, { woodBlock, "..o...o...X..." }, { slitDrum, "X......X......" }, { castanets, "....o.....o.oo" } } },
        { "Five temple blocks", { { "chosen", templeBlock }, { "plate", 1 }, { "platemuch", 1.5 } }, { { temple5, "X.......X......." }, { temple4, "..X......o......" }, { templeBlock, "...X..o...X....." }, { temple2, ".....X......X..." }, { temple1, ".......X......X." } } } };
    return all;
}
StringArray KnockProcessor::presetNames() { StringArray n; for (auto& p : presets()) n.add (p.name); return n; }
void KnockProcessor::usePreset (int index)
{
    if (! isPositiveAndBelow (index, (int) presets().size())) return; const auto& q = presets()[(size_t) index];
    for (auto* raw : getParameters()) if (auto* p = dynamic_cast<RangedAudioParameter*> (raw)) if (! stays (p->getParameterID())) { float v = p->getDefaultValue(); for (auto& [name, plain] : q.values) if (p->getParameterID() == name) v = p->convertTo0to1 ((float) plain); put (*p, v); }
    for (auto& p : pegs) p = 0; for (auto& [kind, row] : q.pegs) for (int i = 0; row[i] != 0 && i < places; ++i) if (row[i] != '.') setPeg (kind, i, row[i] == 'X' ? 1 : 2); lastKind = chosen(); lastRatio = 1; ++changes;
}
AudioProcessorEditor* KnockProcessor::createEditor() { return new KnockEditor (*this); }
AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new KnockProcessor(); }
