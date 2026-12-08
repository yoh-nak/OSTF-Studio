#include "SelectionToolProcessor.h"
#include "../StudioPluginEditor.h"
#include <ScaleGuideData.h>
#include <juce_gui_extra/juce_gui_extra.h>

namespace {
using namespace juce;
using namespace ostfstudio::tools;

struct GuidePage {
    const char* title;
    const char* componentId;
    const char* html;
    int byteCount;
    const char* engine = nullptr;
    int engineBytes = 0;
};

const GuidePage scalePage{"Scale Guide", "scale-guide-browser",
    ScaleGuideData::ScaleGuide_html, ScaleGuideData::ScaleGuide_htmlSize};
const GuidePage cagedPage{"CAGED Guitar Chord Scale Guide", "caged-guide-browser",
    ScaleGuideData::CagedGuide_html, ScaleGuideData::CagedGuide_htmlSize};
const GuidePage chordVoicingPage{"Chord Voicing Guide", "chord-voicing-guide-browser",
    ScaleGuideData::ChordVoicingGuide_html, ScaleGuideData::ChordVoicingGuide_htmlSize,
    ScaleGuideData::VoicingEngine_js, ScaleGuideData::VoicingEngine_jsSize};

class LearningGuideProcessor final : public SelectionToolProcessor<learningGuideNotes> {
public:
    explicit LearningGuideProcessor(const GuidePage& page) : SelectionToolProcessor(page.title), page(page) {}
    AudioProcessorEditor* createEditor() override;
    const GuidePage& page;
};

class LearningGuideBrowser final : public WebBrowserComponent {
public:
    using WebBrowserComponent::WebBrowserComponent;
    bool pageAboutToLoad(const String& url) override {
        return url == getResourceProviderRoot() || url == "about:blank";
    }
    void newWindowAttemptingToLoad(const String&) override {}
};

class LearningGuideEditor final : public ostfstudio::StudioPluginEditor, private Timer {
public:
    explicit LearningGuideEditor(LearningGuideProcessor& processor)
        : StudioPluginEditor(processor), proc(processor) {
        fallback.setText(TRANS("This guide needs the system web view."), dontSendNotification);
        fallback.setJustificationType(Justification::centred);
        addAndMakeVisible(fallback);
        setResizable(true, true);
        setResizeLimits(580, 490, 8192, 8192);
        setSize(1220, 780);
       #if JUCE_WEB_BROWSER_RESOURCE_PROVIDER_AVAILABLE
        using Browser = WebBrowserComponent;
        auto options = Browser::Options{}.withKeepPageLoadedWhenBrowserIsHidden();
       #if JUCE_WINDOWS
        options = options.withBackend(Browser::Options::Backend::webview2)
            .withWinWebView2Options(Browser::Options::WinWebView2{}.withUserDataFolder(
                File::getSpecialLocation(File::tempDirectory).getChildFile("OSTF Learning Guides WebView")));
       #endif
        if (!Browser::areOptionsSupported(options)) return;
        const auto colour = [](Colour c) { return "#" + c.toDisplayString(false); };
        const Colour background(face.background), panel(face.panel), accent(face.accent);
        const auto theme = "<style>:root{--bg:" + colour(background)
                         + ";--sidebar:" + colour(background.interpolatedWith(panel, .25f))
                         + ";--panel:" + colour(background.interpolatedWith(panel, .65f))
                         + ";--panel2:" + colour(panel) + ";--border:" + colour(panel.brighter(.2f))
                         + ";--mint:" + colour(accent) + ";--line:" + colour(panel.brighter(.2f)) + "}</style>";
        auto html = String::fromUTF8(proc.page.html, proc.page.byteCount)
            .replace("<!--STUDIO_THEME-->", theme);
        if (proc.page.engine != nullptr)
            html = html.replace("<!--VOICING_ENGINE-->",
                "<script>" + String::fromUTF8(proc.page.engine, proc.page.engineBytes) + "</script>");
        const auto saved = proc.settings.read();
        const auto language = ostfstudio::resolvedLanguage(
            PropertiesFile(ostfstudio::viewSettingsOptions()).getValue("language", "system"),
            SystemStats::getUserLanguage());
        options = options.withNativeIntegrationEnabled()
            .withInitialisationData("scaleGuideSettings", saved)
            .withInitialisationData("scaleGuideLanguage", language)
            .withEventListener("scaleGuideCommand", [safe=SafePointer<LearningGuideEditor>(this)](var request) {
                if (safe && safe->browser && safe->isShowing()) safe->handle(request);
            })
            .withResourceProvider([html=std::move(html)](const String& path) -> std::optional<Browser::Resource> {
                if (path != "/") return {};
                const auto* bytes = reinterpret_cast<const std::byte*>(html.toRawUTF8());
                return Browser::Resource{std::vector<std::byte>(bytes, bytes + html.getNumBytesAsUTF8()), "text/html"};
            });
        browser = std::make_unique<LearningGuideBrowser>(options);
        browser->setComponentID(proc.page.componentId);
        addAndMakeVisible(*browser);
        fallback.setVisible(false);
        resized();
        browser->goToURL(Browser::getResourceProviderRoot());
        startTimerHz(2);
       #endif
    }

    void resized() override {
        fallback.setBounds(getLocalBounds().reduced(20));
        if (browser) browser->setBounds(getLocalBounds());
    }

private:
    var call(const var& request) const {
        if (!proc.host.request)
            return toolObject({{"ready", false}, {"error", TRANS("Open this guide on a pitched track.")}});
        var reply;
        proc.host.request(proc.host.context, JSON::toString(request, true).toRawUTF8(), &reply,
            [](void* result, const char* bytes) {
                *static_cast<var*>(result) = JSON::parse(String::fromUTF8(bytes));
            });
        return reply;
    }

    void handle(const var& request) {
        const auto operation = request["action"].toString();
        if (operation == "guideSettings") {
            const auto state = request["state"];
            if (!state.isObject()) return;
            const auto encoded = JSON::toString(state, true);
            if (encoded.getNumBytesAsUTF8() > 8192) return;
            const bool changed = encoded != JSON::toString(proc.settings.read(), true);
            if (changed) {
                proc.settings.replace(state);
                if (receivedInitialSettings)
                    call(toolObject({{"action", "settingsChanged"}}));
            }
            receivedInitialSettings = true;
            return;
        }
        if (operation == "guideContext") {
            lastContext.clear();
            refreshContext();
        } else if (operation == "guideListen" || operation == "stop") {
            const auto reply = call(request);
            if (reply.hasProperty("error")) {
                browser->emitEventIfBrowserIsVisible("scaleGuideStatus", reply);
            } else {
                lastContext.clear();
                refreshContext();
            }
        }
    }

    void refreshContext() {
        const auto reply = call(toolObject({{"action", "guideContext"}}));
        const auto fingerprint = JSON::toString(reply, true);
        if (fingerprint == lastContext) return;
        lastContext = fingerprint;
        browser->emitEventIfBrowserIsVisible("scaleGuideStatus", reply);
    }

    void timerCallback() override {
        if (browser && isShowing()) refreshContext();
    }

    LearningGuideProcessor& proc;
    Label fallback;
    std::unique_ptr<LearningGuideBrowser> browser;
    String lastContext;
    bool receivedInitialSettings = false;
};

AudioProcessorEditor* LearningGuideProcessor::createEditor() { return new LearningGuideEditor(*this); }
}

std::unique_ptr<ostfstudio::tools::NativeTool> ostfstudio::tools::makeScaleGuide() {
    return std::make_unique<LearningGuideProcessor>(scalePage);
}

std::unique_ptr<ostfstudio::tools::NativeTool> ostfstudio::tools::makeCagedGuide() {
    return std::make_unique<LearningGuideProcessor>(cagedPage);
}

std::unique_ptr<ostfstudio::tools::NativeTool> ostfstudio::tools::makeChordVoicingGuide() {
    return std::make_unique<LearningGuideProcessor>(chordVoicingPage);
}
