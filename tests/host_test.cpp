// Loads the built VST3 as a DAW would. Usage: host_test plugin.vst3
#include <juce_audio_processors/juce_audio_processors.h>
#include <cstdio>
using namespace juce;
static int failures = 0;
static void check (bool ok, const String& what) { std::printf ("%s  %s\n", ok ? "ok  " : "FAIL", what.toRawUTF8()); failures += ! ok; }
int main (int argc, char** argv)
{
    ScopedJuceInitialiser_GUI init; if (argc < 2) return 2;
    VST3PluginFormat format; OwnedArray<PluginDescription> found; format.findAllTypesForFile (found, String::fromUTF8 (argv[1])); check (found.size() == 1 && found[0]->isInstrument, "scans as an instrument"); if (found.isEmpty()) return 1;
    String error; auto plugin = format.createInstanceFromDescription (*found[0], 48000, 512, error); check (plugin != nullptr, "loads " + error); if (plugin == nullptr) return 1;
    auto find = [&] (const char* name) { AudioProcessorParameter* p = nullptr; for (auto* q : plugin->getParameters()) if (q->getName (64) == name) p = q; return p; };
    // An export of three notes, as a song would make it.
    auto play = [&] (int block, bool notes)
    {
        plugin->releaseResources(); plugin->setNonRealtime (true); plugin->setRateAndBufferSizeDetails (48000, 512); plugin->prepareToPlay (48000, 512); AudioBuffer<float> store (jmax (2, plugin->getTotalNumOutputChannels()), 512); std::vector<float> y; const int total = 48000 * 6;
        for (int at = 0; at < total; at += block) { const int n = jmin (block, total - at); AudioBuffer<float> b (store.getArrayOfWritePointers(), store.getNumChannels(), n); b.clear(); MidiBuffer m; if (notes) for (int k = 0; k < 3; ++k) if (const int t = 4800 + k * 72000; t >= at && t < at + n) m.addEvent (MidiMessage::noteOn (1, 36 + 5 * k, 0.8f), t - at); plugin->processBlock (b, m); y.insert (y.end(), b.getReadPointer (0), b.getReadPointer (0) + n); }
        return y;
    };
    auto peak = [] (const std::vector<float>& y) { float m = 0; for (float v : y) m = jmax (m, std::abs (v)); return m; };
    check (peak (play (512, false)) == 0, "silent until it is struck"); const auto a = play (512, true); check (peak (a) > 0.1f && peak (a) < 1, "keys strike it, peak " + String (peak (a), 2)); check (a == play (512, true), "two exports are identical");
    { const auto c = play (37, true); float worst = 0; for (size_t i = 0; i < a.size(); ++i) worst = jmax (worst, std::abs (a[i] - c[i])); check (worst < 1e-4f, "block size makes no difference: " + String (worst, 7)); }
    if (auto* o = find ("Claves Pitch")) { const float was = o->getValue(); o->setValue (.8f); const auto b = play (512, true); check (b == play (512, true), "a changed setting exports alike too"); o->setValue (was); } else check (false, "has Claves Pitch");
    plugin->setNonRealtime (false); plugin->prepareToPlay (48000, 512); AudioBuffer<float> b (jmax (2, plugin->getTotalNumOutputChannels()), 512); MidiBuffer m;
    auto* press = find ("Great drum Ring"); check (press != nullptr, "has its controls"); if (press == nullptr) return 1;
    press->setValue (0.7f); plugin->processBlock (b, m); MemoryBlock s; plugin->getStateInformation (s); press->setValue (0.1f); plugin->processBlock (b, m); plugin->setStateInformation (s.getData(), (int) s.getSize()); check (std::abs (press->getValue() - 0.7f) < 0.01f, "a song keeps the settings: " + String (press->getValue(), 2));
    { std::unique_ptr<AudioProcessorEditor> e (plugin->createEditorIfNeeded()); check (e != nullptr && e->getWidth() > 500, "its window opens"); }
    plugin->releaseResources(); std::printf ("\n%d failure(s)\n", failures); return failures != 0;
}
