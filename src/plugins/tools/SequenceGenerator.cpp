#include "SelectionToolProcessor.h"
#include "SectionToolPanel.h"
#include "SequenceOptions.h"
#include "../StudioToolEditor.h"

namespace {
using namespace juce;
using namespace ostfstudio::tools;
namespace seq=ostfstudio::tools::sequence;

class Sequence final : public SelectionToolProcessor<sequenceNotes> {
public:
    Sequence():SelectionToolProcessor("Sequence Generator") {}
    AudioProcessorEditor* createEditor() override;
};

class Editor final : public ostfstudio::StudioToolEditor, private Timer {
public:
    explicit Editor(Sequence& processor):StudioToolEditor(processor),proc(processor) {
        title.setText("Sequence Generator",dontSendNotification);
        title.setFont(FontOptions(24.f,Font::bold));
        for (auto* component:std::initializer_list<Component*>{&title,&target,&section,&instrument,&drafts,&message,&resolve,&lockSeed})
            addAndMakeVisible(component);
        target.setText(toolText("Section","構成"),dontSendNotification);
        section.setTitle(target.getText());
        section.setComponentID("sequence-section");
        drafts.setTitle(toolText("Sequence ideas","シーケンス候補"));
        drafts.setComponentID("sequence-draft");
        section.onChange=[this]{run("section");};
        drafts.onChange=[this]{run("draft");};
        const auto saved=proc.settings.read();
        const auto options=seq::fromOptions(saved);
        addChoices(mode,0,"Mode","生成方式",{"Arpeggio","Step","Chord pulse","Motif","Hybrid"},int(options.mode));
        addChoices(pitch,1,"Pitch pattern","音高パターン",StringArray(seq::pitchNames.data(),int(seq::pitchNames.size())),options.pitchPattern);
        StringArray patterns;
        for (auto& entry:seq::rhythms) patterns.add(entry.name);
        addChoices(rhythm,2,"Rhythm pattern","リズムパターン",patterns,options.rhythmPattern);
        addChoices(shape,3,"Phrase shape","フレーズの起伏",{
            toolText("Level","一定"),toolText("Rise","上昇"),toolText("Fall","下降"),
            toolText("Arch","山型"),toolText("Wave","波型")},int(options.shape));
        addKnob(rate,4,"Steps / quarter","4分音符あたりのステップ",1,12,options.subdivision);
        addKnob(motif,5,"Motif beats","モチーフの拍数",1,8,options.motifBeats);
        addKnob(octave,6,"Octave","オクターブ",1,7,options.octave);
        addKnob(inversion,7,"Inversion","転回",0,3,options.inversion);
        addKnob(density,8,"Density %","密度 %",0,100,options.density);
        addKnob(gate,9,"Gate %","ゲート %",5,100,options.gate);
        addKnob(swing,10,"Swing %","スウィング %",0,50,options.swing);
        addKnob(complexity,11,"Complexity %","複雑さ %",0,100,options.complexity);
        addKnob(ratchet,12,"Ratchet","ラチェット",1,4,options.ratchet);
        addKnob(chance,13,"Chance %","発音確率 %",0,100,options.chance);
        addKnob(humanize,14,"Velocity variation","ベロシティの揺れ",0,30,options.humanize);
        addKnob(seed,15,"Seed","シード",1,999999,std::clamp(int(saved.getProperty("seed",1)),1,999999));
        seed.setEnabled(bool(saved["seedLock"]));
        lockSeed.setButtonText(toolText("Lock seed","シード固定"));
        lockSeed.setToggleState(bool(saved["seedLock"]),dontSendNotification);
        lockSeed.onClick=[this]{seed.setEnabled(lockSeed.getToggleState());persist();};
        resolve.setButtonText(toolText("Resolve final note","最後の音をルートへ"));
        resolve.setToggleState(options.resolve,dontSendNotification);
        resolve.onClick=[this]{persist();};
        addAndMakeVisible(genrePreset);
        genrePreset.setButtonText(toolText("Use project genre","曲のジャンルから設定"));
        genrePreset.onClick=[this]{loadGenre();};
        addButton(cursor,"Use cursor section","再生位置の構成","cursor");
        addButton(generate,"Generate","生成","generate");
        addButton(compare,"Generate 4 ideas","4案を生成","compare");
        addButton(listen,"Audition","試聴","listen");
        addButton(stop,"Stop","停止","stop");
        addButton(apply,"Add as new take","新規テイクに追加","apply");
        apply.setColour(TextButton::buttonColourId,findColour(TextButton::buttonOnColourId));
        setResizable(true,true);
        setResizeLimits(760,640,INT_MAX,INT_MAX);
        setSize(930,690);
        run("status");
        startTimerHz(1);
    }

    void resized() override {
        auto area=getLocalBounds().reduced(16,12);
        auto row=area.removeFromTop(36);
        instrument.setBounds(row.removeFromRight(row.getWidth()/2));
        title.setBounds(row);
        row=area.removeFromTop(34);
        target.setBounds(row.removeFromLeft(95));
        cursor.setBounds(row.removeFromRight(160).reduced(2));
        section.setBounds(row.reduced(2));
        area.removeFromTop(7);
        const auto column=area.getWidth()/4;
        for (int i=0;i<int(controls.size());++i) {
            if (i%4==0) row=area.removeFromTop(48);
            auto cell=row.removeFromLeft(column).reduced(4,2);
            captions[size_t(i)].setBounds(cell.removeFromTop(18));
            controls[size_t(i)]->setBounds(cell);
        }
        row=area.removeFromTop(30);
        resolve.setBounds(row.removeFromLeft(190));
        lockSeed.setBounds(row.removeFromLeft(130));
        genrePreset.setBounds(row.removeFromLeft(172).reduced(3,1));
        row=area.removeFromTop(36);
        generate.setBounds(row.removeFromLeft(108).reduced(2));
        compare.setBounds(row.removeFromLeft(135).reduced(2));
        drafts.setBounds(row.reduced(2));
        row=area.removeFromBottom(33);
        apply.setBounds(row.removeFromRight(175).reduced(2));
        listen.setBounds(row.removeFromLeft(100).reduced(2));
        stop.setBounds(row.removeFromLeft(75).reduced(2));
        message.setBounds(area.removeFromBottom(40).reduced(4));
        roll=area.reduced(2,5);
    }

    void paint(Graphics& g) override {
        StudioToolEditor::paint(g);
        if (roll.isEmpty()) return;
        const auto palette=ostfstudio::console::ToolPalette(face);
        g.setColour(palette.surface);
        g.fillRoundedRectangle(roll.toFloat(),5.f);
        auto area=roll.reduced(6);
        auto chordLane=area.removeFromTop(24);
        const auto span=std::max<int64>(1,state["span"]);
        const auto x=[&](const var& tick) {return float(area.getX()+area.getWidth()*double(tick)/double(span));};
        if (const auto* chords=state["chords"].getArray()) for (const auto& chord:*chords) {
            const auto start=x(chord["at"]),end=x(chord["end"]);
            g.setColour(palette.selected);
            g.fillRoundedRectangle(start,chordLane.getY(),std::max(0.f,end-start-1),float(chordLane.getHeight()),3);
            g.setColour(ostfstudio::console::controlText);
            g.setFont(13.f);
            g.drawFittedText(chord["label"].toString(),Rectangle<float>{start+4,float(chordLane.getY()),
                             std::max(0.f,end-start-8),float(chordLane.getHeight())}.toNearestInt(),Justification::centredLeft,1);
            g.setColour(palette.outline.withAlpha(.45f));
            g.drawVerticalLine(int(start),float(area.getY()),float(area.getBottom()));
        }
        const auto* notes=state["notes"].getArray();
        if (!notes || notes->isEmpty()) {
            g.setColour(ostfstudio::console::controlText.withAlpha(.75f));
            g.drawText(toolText("Generate a sequence to preview it here.","生成したシーケンスをここに表示します。"),
                       area,Justification::centred);
            return;
        }
        area.reduce(0,5);
        int low=127,high=0;
        for (const auto& note:*notes) {low=std::min(low,int(note[2]));high=std::max(high,int(note[2]));}
        const float row=float(area.getHeight())/std::max(5,high-low+3);
        for (const auto& note:*notes) {
            const auto start=x(note[0]),end=x(note[1]);
            const auto y=float(area.getY())+row*(high-int(note[2])+1);
            g.setColour(palette.accent.withMultipliedAlpha(.4f+.6f*float(int(note[3]))/127.f));
            g.fillRoundedRectangle(start,y,std::max(1.f,end-start-1.f),std::clamp(row-1.f,2.f,8.f),1.f);
        }
        const int64 playhead=state.getProperty("playhead",-1);
        if (playhead>=0 && playhead<span) {
            g.setColour(palette.accent);
            g.drawVerticalLine(int(x(var(playhead))),float(chordLane.getY()),float(area.getBottom()));
        }
    }

private:
    Sequence& proc;
    Label title,target,instrument,message;
    ComboBox section,drafts,mode,pitch,rhythm,shape;
    Slider rate,motif,octave,inversion,density,gate,swing,complexity,ratchet,chance,humanize,seed;
    ToggleButton resolve,lockSeed;
    TextButton cursor,generate,compare,listen,stop,apply,genrePreset;
    std::array<Label,16> captions;
    std::array<Component*,16> controls{};
    var state;
    StringArray ids;
    Array<int> draftIds;
    Rectangle<int> roll;

    void addButton(TextButton& button,const char* en,const char* ja,const char* action) {
        button.setButtonText(toolText(en,ja));
        button.setComponentID("sequence-"+String(action));
        button.onClick=[this,action]{run(action);};
        addAndMakeVisible(button);
    }
    void addChoices(ComboBox& box,size_t index,const char* en,const char* ja,const StringArray& labels,int selected) {
        addControl(box,index,en,ja);
        box.addItemList(labels,1);
        box.setSelectedId(selected+1,dontSendNotification);
        box.onChange=[this]{persist();};
    }
    void addKnob(Slider& slider,size_t index,const char* en,const char* ja,int low,int high,int value) {
        addControl(slider,index,en,ja);
        slider.setSliderStyle(Slider::LinearHorizontal);
        slider.setTextBoxStyle(Slider::TextBoxRight,false,55,22);
        slider.setRange(low,high,1);
        slider.setValue(value,dontSendNotification);
        slider.onValueChange=[this]{persist();};
    }
    void addControl(Component& control,size_t index,const char* en,const char* ja) {
        captions[index].setText(toolText(en,ja),dontSendNotification);
        control.setTitle(captions[index].getText());
        controls[index]=&control;
        addAndMakeVisible(captions[index]);
        addAndMakeVisible(control);
    }
    var options() const {
        return toolObject({{"mode",mode.getSelectedId()-1},{"pitch",pitch.getSelectedId()-1},
            {"rhythm",rhythm.getSelectedId()-1},{"shape",shape.getSelectedId()-1},{"rate",int(rate.getValue())},
            {"motif",int(motif.getValue())},{"octave",int(octave.getValue())},{"inversion",int(inversion.getValue())},
            {"density",int(density.getValue())},{"gate",int(gate.getValue())},{"swing",int(swing.getValue())},
            {"complexity",int(complexity.getValue())},{"ratchet",int(ratchet.getValue())},{"chance",int(chance.getValue())},
            {"humanize",int(humanize.getValue())},{"seed",int(seed.getValue())},{"seedLock",lockSeed.getToggleState()},
            {"resolve",resolve.getToggleState()}});
    }
    var send(const var& request) {
        var response;
        const auto& host=proc.host;
        if (host.request) host.request(host.context,JSON::toString(request,true).toRawUTF8(),&response,
            [](void* data,const char* json){*static_cast<var*>(data)=JSON::parse(String::fromUTF8(json));});
        return response;
    }
    void loadGenre() {
        const auto s=seq::genreDefaults(state["genre"].toString());
        mode.setSelectedId(int(s.mode)+1,dontSendNotification); shape.setSelectedId(int(s.shape)+1,dontSendNotification);
        pitch.setSelectedId(s.pitchPattern+1,dontSendNotification); rhythm.setSelectedId(s.rhythmPattern+1,dontSendNotification);
        rate.setValue(s.subdivision,dontSendNotification); motif.setValue(s.motifBeats,dontSendNotification);
        octave.setValue(s.octave,dontSendNotification); gate.setValue(s.gate,dontSendNotification);
        density.setValue(s.density,dontSendNotification); swing.setValue(s.swing,dontSendNotification);
        ratchet.setValue(s.ratchet,dontSendNotification);
        persist();
    }
    void persist() {
        proc.settings.replace(options());
        send(toolObject({{"action","settingsChanged"}}));
    }
    void timerCallback() override {run("status");}
    void run(String action) {
        const bool comparison=action=="compare";
        if (comparison) action="generate";
        const int draftIndex=drafts.getSelectedId()-1;
        auto query=toolObject({{"action",action},{"section",ids[section.getSelectedId()-1]},
                               {"draft",isPositiveAndBelow(draftIndex,draftIds.size())?draftIds[draftIndex]:-1}});
        if (action=="generate") {
            auto* fields=query.getDynamicObject();
            fields->setProperty("options",options());
            fields->setProperty("compare",comparison);
            fields->setProperty("seed",lockSeed.getToggleState()?int(seed.getValue()):Random::getSystemRandom().nextInt());
        }
        const auto response=send(query);
        if (response.hasProperty("error") || response.isVoid()) {
            message.setText(response.getProperty("error",toolText("Open on a pitched MIDI track.","音程のあるMIDIトラックで開いてください。")).toString(),dontSendNotification);
            generate.setEnabled(false);compare.setEnabled(false);
            listen.setEnabled(false);apply.setEnabled(false);
            return;
        }
        if (action=="stop") return;
        state=response;
        if (const auto list=state["sections"]; const auto* values=list.getArray()) {
            StringArray next;
            StringArray labels;
            for (const auto& item:*values) {
                next.add(item["id"].toString());
                labels.add(item["label"].toString()+"  /  "+toolText("Bar ","小節 ")+item["bar"].toString());
            }
            if (ids!=next || section.getNumItems()!=labels.size()
                || [&]{for(int i=0;i<labels.size();++i) if(section.getItemText(i)!=labels[i]) return true; return false;}()) {
                ids=next;
                section.clear(dontSendNotification);
                section.addItemList(labels,1);
            }
            section.setSelectedId(ids.indexOf(state["section"].toString())+1,dontSendNotification);
        }
        if (const auto list=state["drafts"]; const auto* values=list.getArray()) {
            Array<int> next;
            for (const auto& item:*values) next.add(int(item["id"]));
            if (next!=draftIds) {
                draftIds=next;
                drafts.clear(dontSendNotification);
                for (int i=0;i<values->size();++i) {
                    const auto& item=values->getReference(i);
                    drafts.addItem(toolText("Idea ","候補 ")+item["id"].toString()+"  /  "+item["size"].toString()
                                   +toolText(" notes"," 音"),i+1);
                }
            }
            drafts.setSelectedId(draftIds.indexOf(int(state["draft"]))+1,dontSendNotification);
        }
        const bool hasIdea=state["notes"].size()>0;
        const bool ready=bool(state["ready"]);
        genrePreset.setEnabled(state["genre"].toString().isNotEmpty());
        genrePreset.setTooltip(state["genre"].toString());
        generate.setEnabled(bool(state["allowed"])); compare.setEnabled(generate.isEnabled());
        listen.setEnabled(hasIdea && ready);
        apply.setEnabled(hasIdea && bool(state["canApply"]));
        instrument.setJustificationType(Justification::centredRight);
        instrument.setText(ready?state["instrument"].toString():
            toolText("Assign a track instrument to audition","試聴するにはトラックに音源を設定"),dontSendNotification);
        const auto details=state["message"].toString();
        if (action!="status" || message.getText().isEmpty() || details.isNotEmpty())
            message.setText(details.isNotEmpty()?details:state["chords"].size()==0
                ?toolText("Add chords in Studio to generate a sequence.","Studioのコードレーンにコードを追加してください。")
                :toolText("Choose a section and generate a phrase.","構成を選び、フレーズを生成します。"),dontSendNotification);
        repaint();
    }
};

AudioProcessorEditor* Sequence::createEditor() {return new Editor(*this);}
}
std::unique_ptr<NativeTool> ostfstudio::tools::makeSequenceGenerator() {return std::make_unique<Sequence>();}
