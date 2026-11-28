#include "SectionToolPanel.h"
#include "../StudioPluginEditor.h"
#include <juce_audio_processors/juce_audio_processors.h>

namespace {
using namespace ostfstudio::tools;
class Guitar final : public juce::AudioProcessor,public juce::VST3ClientExtensions {
public:
    Guitar():AudioProcessor(BusesProperties().withInput("Input",juce::AudioChannelSet::stereo(),true)
                                           .withOutput("Output",juce::AudioChannelSet::stereo(),true)) {}
    SectionHost host;
    SectionSettings settings;
    void attachTool(const Host*) {}
    void attachTool(const SectionHost* h) {host=h?*h:SectionHost{};}
    juce::VST3ClientExtensions* getVST3ClientExtensions() override {return this;}
    int32_t queryIAudioProcessor(const Steinberg::TUID id,void** out) override {
        if (!out) return Steinberg::kInvalidArgument;
        if (!std::memcmp(id,trackToolId,16)) *out=static_cast<TrackTool*>(new Connection<Guitar,guitarNotes>(*this));
        else if (!std::memcmp(id,sectionToolId,16)) *out=static_cast<SectionTool*>(new Connection<Guitar,guitarNotes,SectionTool>(*this));
        else return juce::VST3ClientExtensions::queryIAudioProcessor(id,out);
        return Steinberg::kResultOk;
    }
    const juce::String getName() const override {return "OSTF Guitar Voicer";}
    bool acceptsMidi() const override {return true;}
    bool producesMidi() const override {return true;}
    bool isMidiEffect() const override {return false;}
    bool hasEditor() const override {return true;}
    juce::AudioProcessorEditor* createEditor() override;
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
        if (stored.isObject() || stored.isVoid()) settings.replace(stored);
    }
};

class GuitarEditor final : public ostfstudio::StudioPluginEditor {
public:
    explicit GuitarEditor(Guitar& guitar):StudioPluginEditor(guitar),panel(guitar.host,guitar.settings,true) {
        addAndMakeVisible(panel);
        setResizable(true,true); setResizeLimits(495,300,1024,640); setSize(638,340);
    }
    void resized() override {panel.setBounds(getLocalBounds().reduced(14).removeFromBottom(132));}
    void paint(juce::Graphics& g) override {
        StudioPluginEditor::paint(g);
        g.setColour(juce::Colour(0xffe1edea)); g.setFont(juce::FontOptions(21.f,juce::Font::bold));
        g.drawText("OSTF Guitar Voicer",16,7,getWidth()-32,30,juce::Justification::centredLeft);
        auto neck=getLocalBounds().withTrimmedTop(49).withBottom(panel.getY()-15).reduced(17,0);
        const int low=std::max(0,panel.lowFret()), high=std::max(low+1,panel.highFret());
        const int count=high-low+1;
        const float x0=float(neck.getX()+26), dx=float(neck.getWidth()-29)/count;
        const float top=float(neck.getY()+20),dy=float(neck.getHeight()-29)/5;
        const auto voicing=panel.visibleVoicing();
        g.setFont(12.f);
        for (int i=0;i<count;++i) {
            const float edge=x0+dx*i;
            g.setColour(juce::Colour(0xff617773));g.drawVerticalLine(int(edge),top-6,top+5*dy+6);
            g.drawText(juce::String(low+i),int(edge),neck.getY(),int(dx),17,juce::Justification::centred);
        }
        for (int i=0;i<6;++i) {
            const float y=top+(5-i)*dy;
            g.setColour(juce::Colour(0xffa0b8b4));g.drawLine(x0,y,x0+count*dx,y,1.f+(5-i)*.23f);
            g.drawText(juce::String::charToString("EADGBE"[i]),neck.getX(),int(y)-8,22,16,juce::Justification::centredLeft);
            if (voicing) {
                float x=x0+dx*((*voicing)[i]-guitarTuning[i]-low+.5f);
                g.setColour(juce::Colour(0xff81ddc8));g.fillEllipse(x-6,y-6,12,12);
            }
        }
    }
private:
    SectionToolPanel panel;
};
juce::AudioProcessorEditor* Guitar::createEditor() {return new GuitarEditor(*this);}
}
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() {return new Guitar();}
