#include "SelectionToolProcessor.h"
#include "../StudioPluginEditor.h"
#include <ScaleGuideData.h>
#include <juce_gui_extra/juce_gui_extra.h>

namespace {
using namespace juce;
using namespace ostfstudio::tools;

class ScaleGuideProcessor final : public SelectionToolProcessor<scaleGuideNotes> {
public:
    ScaleGuideProcessor() : SelectionToolProcessor("Scale Guide") {}
    AudioProcessorEditor* createEditor() override;
};

class ScaleGuideBrowser final : public WebBrowserComponent {
public:
    using WebBrowserComponent::WebBrowserComponent;
    bool pageAboutToLoad(const String& url) override {
        return url == getResourceProviderRoot() || url == "about:blank";
    }
    void newWindowAttemptingToLoad(const String&) override {}
};

class ScaleGuideEditor final : public ostfstudio::StudioPluginEditor, private Timer {
public:
    explicit ScaleGuideEditor(ScaleGuideProcessor& processor)
        : StudioPluginEditor(processor), proc(processor) {
        fallback.setText(TRANS("Scale Guide needs the system web view."), dontSendNotification);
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
                File::getSpecialLocation(File::tempDirectory).getChildFile("OSTF Scale Guide WebView")));
       #endif
        if (!Browser::areOptionsSupported(options)) return;
        const auto colour = [](Colour c) { return "#" + c.toDisplayString(false); };
        const Colour background(face.background), panel(face.panel), accent(face.accent);
        const auto theme = "<style>:root{--bg:" + colour(background)
                         + ";--sidebar:" + colour(background.interpolatedWith(panel, .25f))
                         + ";--panel:" + colour(background.interpolatedWith(panel, .65f))
                         + ";--panel2:" + colour(panel) + ";--border:" + colour(panel.brighter(.2f))
                         + ";--mint:" + colour(accent) + "}</style>";
        auto html = String::fromUTF8(ScaleGuideData::ScaleGuide_html, ScaleGuideData::ScaleGuide_htmlSize)
            .replace("<!--STUDIO_THEME-->", theme);
        const auto saved = proc.settings.read();
        const auto language = ostfstudio::resolvedLanguage(
            PropertiesFile(ostfstudio::viewSettingsOptions()).getValue("language", "system"),
            SystemStats::getUserLanguage());
        options = options.withNativeIntegrationEnabled()
            .withInitialisationData("scaleGuideSettings", saved)
            .withInitialisationData("scaleGuideLanguage", language)
            .withEventListener("scaleGuideCommand", [safe=SafePointer<ScaleGuideEditor>(this)](var request) {
                if (safe && safe->browser && safe->isShowing()) safe->handle(request);
            })
            .withResourceProvider([html=std::move(html)](const String& path) -> std::optional<Browser::Resource> {
                if (path != "/") return {};
                const auto* bytes = reinterpret_cast<const std::byte*>(html.toRawUTF8());
                return Browser::Resource{std::vector<std::byte>(bytes, bytes + html.getNumBytesAsUTF8()), "text/html"};
            });
        browser = std::make_unique<ScaleGuideBrowser>(options);
        browser->setComponentID("scale-guide-browser");
        addAndMakeVisible(*browser);
        fallback.setVisible(false);
        resized();
        browser->goToURL(Browser::getResourceProviderRoot());
       #endif
    }

    void resized() override {
        fallback.setBounds(getLocalBounds().reduced(20));
        if (browser) browser->setBounds(getLocalBounds());
    }

private:
    var call(const var& request) const {
        if (!proc.host.request)
            return toolObject({{"ready", false}, {"error", TRANS("Open Scale Guide on a pitched track.")}});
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
            if (state.isObject() && JSON::toString(state, true).getNumBytesAsUTF8() <= 8192)
                proc.settings.replace(state);
            return;
        }
        if (operation == "guideContext") {
            lastContext.clear();
            refreshContext();
            startTimerHz(2);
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

    ScaleGuideProcessor& proc;
    Label fallback;
    std::unique_ptr<ScaleGuideBrowser> browser;
    String lastContext;
};

AudioProcessorEditor* ScaleGuideProcessor::createEditor() { return new ScaleGuideEditor(*this); }
}

std::unique_ptr<ostfstudio::tools::NativeTool> ostfstudio::tools::makeScaleGuide() {
    return std::make_unique<ScaleGuideProcessor>();
}
