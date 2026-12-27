// The program that runs alone. JUCE's own leaves every MIDI keyboard switched off until it is ticked under Options. This one opens them all, and those plugged in later.
#include <juce_audio_utils/juce_audio_utils.h>
#include <juce_audio_plugin_client/juce_audio_plugin_client.h>
#include <juce_audio_plugin_client/Standalone/juce_StandaloneFilterWindow.h>
using namespace juce;

class KnockApp : public JUCEApplication
{
public:
    KnockApp() { PropertiesFile::Options o; o.applicationName = JucePlugin_Name; o.filenameSuffix = ".settings"; o.osxLibrarySubFolder = "Application Support"; settings.setStorageParameters (o); }
    const String getApplicationName() override { return JucePlugin_Name; } const String getApplicationVersion() override { return JucePlugin_VersionString; } bool moreThanOneInstanceAllowed() override { return true; }
    void initialise (const String&) override { window = std::make_unique<StandaloneFilterWindow> (getApplicationName(), Colours::black, std::make_unique<StandalonePluginHolder> (settings.getUserSettings(), false, String(), nullptr, Array<StandalonePluginHolder::PluginInOuts>(), true)); window->setVisible (true); }
    void shutdown() override { window = nullptr; settings.saveIfNeeded(); }
    void systemRequestedQuit() override
    {
        if (window != nullptr) window->pluginHolder->savePluginState();
        if (ModalComponentManager::getInstance()->cancelAllModalComponents()) Timer::callAfterDelay (100, [] { if (auto* a = JUCEApplicationBase::getInstance()) a->systemRequestedQuit(); }); else quit();
    }
private: ApplicationProperties settings; std::unique_ptr<StandaloneFilterWindow> window;
};
JUCE_CREATE_APPLICATION_DEFINE (KnockApp)
