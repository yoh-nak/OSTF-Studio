#include "SectionToolPanel.h"
#include "SelectionToolProcessor.h"
#include "../StudioPluginEditor.h"
#include <juce_audio_processors/juce_audio_processors.h>
namespace {
using namespace ostfstudio::tools;
class Guitar final : public SelectionToolProcessor<guitarNotes> {
public:
    Guitar():SelectionToolProcessor("OSTF Guitar Voicer") {}
    juce::AudioProcessorEditor* createEditor() override;
};

class GuitarEditor final : public ostfstudio::StudioPluginEditor, private juce::Timer {
public:
    explicit GuitarEditor(Guitar& guitar):StudioPluginEditor(guitar),proc(guitar),panel(guitar.host,guitar.settings,true) {
        addAndMakeVisible(panel);
        setResizable(true,true); setResizeLimits(650,410,1400,960); setSize(860,490);startTimerHz(5);
    }
    void resized() override {panel.setBounds(getLocalBounds().reduced(14).removeFromBottom(panel.controlsHeight()));}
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
                const float radius=std::clamp(std::min(dx,dy)*.37f,6.f,12.f);
                g.setColour(juce::Colour(0xff81ddc8));g.fillEllipse(x-radius,y-radius,radius*2,radius*2);
                if(radius>=8.f) {
                    g.setColour(juce::Colour(0xff132b29));
                    g.drawText(juce::String((*voicing)[i]-guitarTuning[i]),int(x-radius),int(y-radius),int(2*radius),int(2*radius),juce::Justification::centred);
                }
            }
        }
        if (!voicing) {
            const auto hint=neck.withSizeKeepingCentre(std::min(465,neck.getWidth()),32);
            g.setColour(juce::Colour(0xff243740));g.fillRoundedRectangle(hint.toFloat(),5);
            g.setColour(juce::Colour(0xffd7eeea));
            g.drawFittedText(toolText("Choose a target with a 3–6 note chord, or widen the fret range.",
                "3～6音の和音を含む対象を選ぶか、フレット範囲を広げてください。"),hint.reduced(6,1),juce::Justification::centred,2);
        }
    }
private:
    Guitar& proc;
    SectionToolPanel panel;
    std::uint64_t revision=0;
    void timerCallback() override {
        if (panel.getHeight()!=panel.controlsHeight()) {resized();repaint();}
        if (!panel.pianoSelection() || !proc.selectionHost.selection) return;
        std::uint64_t next=0;
        proc.selectionHost.selection(proc.selectionHost.context,&next);
        if (next!=revision) {revision=next;panel.refreshSelectedGuitar();}
    }
};
juce::AudioProcessorEditor* Guitar::createEditor() {return new GuitarEditor(*this);}
}
#if defined(OSTF_NATIVE_TOOL)
std::unique_ptr<NativeTool> ostfstudio::tools::makeGuitarVoicer() { return std::make_unique<Guitar>(); }
#else
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() {return new Guitar();}
#endif
