#pragma once
#include "SectionPlan.h"
#include <juce_audio_processors/juce_audio_processors.h>
#if defined(OSTF_NATIVE_TOOL)
#include "NativeTool.h"
#else
#include "TrackTool.h"
#endif
namespace ostfstudio::tools {
template<unsigned capability>
class SelectionToolProcessor :
#if defined(OSTF_NATIVE_TOOL)
    public NativeTool {
    using ToolBase = NativeTool;
#else
    public juce::AudioProcessor, public juce::VST3ClientExtensions {
    using ToolBase = juce::AudioProcessor;
#endif
protected:
    // A retained proposal interface can outlive the processor that published its settings.
    const std::shared_ptr<SectionSettings> settingsStore = std::make_shared<SectionSettings>();
public:
    explicit SelectionToolProcessor(juce::String title):ToolBase(BusesProperties().withInput("Input",juce::AudioChannelSet::stereo(),true)
                                           .withOutput("Output",juce::AudioChannelSet::stereo(),true)),name(std::move(title)) {}
    juce::String name;
    Host selectionHost;
    SectionHost host;
    SectionSettings& settings = *settingsStore;
    void attachTool(const Host* h) {selectionHost=h?*h:Host{};}
    void attachTool(const SectionHost* h) {host=h?*h:SectionHost{};}
#if defined(OSTF_NATIVE_TOOL)
    unsigned capabilities() const override { return capability; }
#else
    juce::VST3ClientExtensions* getVST3ClientExtensions() override {return this;}
    int32_t queryIAudioProcessor(const Steinberg::TUID id,void** out) override {
        if (!out) return Steinberg::kInvalidArgument;
        if (!std::memcmp(id,trackToolId,16)) *out=static_cast<TrackTool*>(new Connection<SelectionToolProcessor,capability>(*this));
        else if (!std::memcmp(id,sectionToolId,16)) *out=static_cast<SectionTool*>(new Connection<SelectionToolProcessor,capability,SectionTool>(*this));
        else return juce::VST3ClientExtensions::queryIAudioProcessor(id,out);
        return Steinberg::kResultOk;
    }
#endif
    const juce::String getName() const override {return name;}
    bool acceptsMidi() const override {return true;}
    bool producesMidi() const override {return true;}
    bool isMidiEffect() const override {return false;}
    bool hasEditor() const override {return true;}

    void prepareToPlay(double,int) override {}
    void releaseResources() override {}
    void processBlock(juce::AudioBuffer<float>&,juce::MidiBuffer&) override {}
    double getTailLengthSeconds() const override {return 0;}
    int getNumPrograms() override {return 1;}
    int getCurrentProgram() override {return 0;}
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override {return {};}
    void changeProgramName(int,const juce::String&) override {}
    void getStateInformation(juce::MemoryBlock& data) override {
        const auto json=juce::JSON::toString(settings.read(),true);
        data.replaceAll(json.toRawUTF8(),json.getNumBytesAsUTF8());
    }
    void setStateInformation(const void* bytes,int count) override {
        const auto stored=juce::JSON::parse(juce::String::fromUTF8(static_cast<const char*>(bytes),count));
        if (stored.isObject() || stored.isArray() || stored.isVoid()) settings.replace(stored);
    }
};
}
