#pragma once
#include "SectionPlan.h"
#include "TrackTool.h"
#include "VelocityGraph.h"
#include "PhraseDynamics.h"
#include "ToolTabs.h"
#include "../../ui/StudioLanguage.h"
#include "../../ui/AiGenerationControls.h"
#include <juce_gui_basics/juce_gui_basics.h>

namespace ostfstudio::tools {
inline juce::String toolText(const char* en,const char* ja) {
    static const bool japanese=[] {
        juce::PropertiesFile preferences(ostfstudio::viewSettingsOptions());
        return ostfstudio::resolvedLanguage(preferences.getValue("language","system"),juce::SystemStats::getDisplayLanguage())=="ja";
    }();
    return juce::String::fromUTF8(japanese?ja:en);
}
class SectionToolPanel final : public juce::Component {
public:
    using VelocityMapper=std::function<NotePlan(const juce::var&,bool)>;
    SectionToolPanel(SectionHost& connection,SectionSettings& saved,bool isGuitar,VelocityMapper mapper={})
        : host(connection),store(saved),guitar(isGuitar),customVelocity(std::move(mapper)) {
        for (auto* c:std::initializer_list<juce::Component*>{&target,&take,&first,&second,&refresh,&preview,&listen,&original,&stop,&apply,&fork,&status})
            addAndMakeVisible(c);
        target.setComponentID("section-target"); take.setComponentID("target-take");
        first.setComponentID("section-shape"); second.setComponentID("section-transition");
        preview.setComponentID("preview-plan"); apply.setComponentID("apply-plan");
        refresh.setButtonText(guitar?toolText("Refresh","更新"):toolText("Use selection","選択を取得"));
        refresh.setTooltip(toolText("Read the current target and take from Studio.","Studioの現在の選択範囲とテイクを読み直します。"));
        refresh.onClick=[this]{loadTargets(guitar);};
        preview.setButtonText(toolText("Preview edits","変更を確認")); preview.onClick=[this]{prepare();};
        original.setButtonText(toolText("Listen A","元を試聴")); listen.setButtonText(toolText("Listen B","案を試聴"));
        original.onClick=[this]{run("listen",true);}; listen.onClick=[this]{run("listen",false);};
        stop.setButtonText(toolText("Stop","停止")); stop.onClick=[this]{send(toolObject({{"action","stop"}}));};
        apply.setButtonText(toolText("Apply","適用")); apply.onClick=[this]{run("apply",false);};
        fork.setButtonText(toolText("To new take","別テイクへ")); fork.onClick=[this]{run("fork",false);};
        status.setFont(juce::FontOptions(14.f));
        target.onChange=[this]{setTakes({});}; take.onChange=[this]{restoreSettings();};
        if (guitar) {
            for (int i=0;i<24;++i) first.addItem(toolText("Low fret ","最低フレット ")+juce::String(i),i+1);
            for (int i=1;i<=24;++i) second.addItem(toolText("High fret ","最高フレット ")+juce::String(i),i);
        } else {
            first.addItemList({toolText("Original dynamics","元の強弱"),toolText("Gentle","穏やか"),
                toolText("Beat accents","強拍を強調"),toolText("Lift","全体を強める")},1);
            if (customVelocity) {
                first.addItem(toolText("Beat controls","拍別パラメーター"),5);
                first.addItem(toolText("Velocity offset","オフセット"),6);
                first.addItem(toolText("Dynamics","構成と抑揚"),7);
                for (auto* c:std::initializer_list<juce::Component*>{&prompt,&examples,&suggest}) addAndMakeVisible(c);
                prompt.setTitle(toolText("Velocity prompt","強弱の指示"));
                prompt.setTextToShowWhenEmpty(toolText("Describe the dynamics…","例：入りは弱く、サビに向けて少しずつ強く"),juce::Colour(0xffb7c8d0));
                examples.setButtonText(toolText("Prompt guide","指示の例"));
                examples.onClick=[this] {
                    juce::StringArray ideas{toolText("Keep the verse quieter than the chorus; build gently towards the end.","Aメロはサビより控えめに。後半から徐々に強くする。"),
                        toolText("Keep the section level; lean into the chord change and release the ending.","構成全体の強さを保ち、このコードの入りを強め、語尾を弱くする。"),
                        toolText("Keep this bar relaxed and give only the downbeat a gentle lift.","この小節は落ち着いたまま、小節頭の拍だけ少し立てる。")};
                    juce::PopupMenu menu;for (int i=0;i<ideas.size();++i) menu.addItem(i+1,ideas[i]);
                    menu.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(examples),
                        [safe=juce::Component::SafePointer<SectionToolPanel>(this),ideas](int id) {
                            if (safe && id>0) safe->prompt.setText(ideas[id-1],false);
                        });
                };
                suggest.setButtonText(toolText("AI proposal","AIで提案"));suggest.onClick=[this]{requestPhrase();};
                addChildComponent(aiBusy);
                level.setComponentID("section-level");level.setRange(-32,32,1);level.setTextBoxStyle(juce::Slider::TextBoxRight,false,45,20);
                level.onValueChange=[this]{if (snapshot.isObject()) calculate();};
                addChildComponent(level);addChildComponent(levelLabel);
                prompt.setInputRestrictions(2000);prompt.onReturnKey=[this]{requestPhrase();};
                const juce::String names[]{toolText("Entry","入り"),toolText("Ending","終わり"),toolText("Accent","強拍")};
                const char* ids[]{"phrase-entry","phrase-exit","phrase-accent"};
                for (size_t i=0;i<3;++i) {
                    auto& s=phraseSliders[i];s.setRange(-32,32,1);s.setTextBoxStyle(juce::Slider::TextBoxRight,false,42,20);
                    s.setComponentID(ids[i]);
                    s.setTitle(names[i]);phraseLabels[i].setText(names[i],juce::dontSendNotification);
                    s.onValueChange=[this]{if (snapshot.isObject()) calculate();};
                    addChildComponent(s);addChildComponent(phraseLabels[i]);
                }
            }
            graph.beforeLabel=toolText("Before","変更前"); graph.afterLabel=toolText("After","変更後");
            graph.emptyLabel=toolText("No notes in target","対象のノートがありません");
            graph.orderLabel=toolText("Click a bar number · drag notes · double-click for all","小節番号で1小節を選択 ／ ドラッグで範囲選択 ／ ダブルクリックで全体");
            graph.setComponentID("velocity-graph");
            graph.selectionChanged=[this]{if (!allBoundaries() && snapshot["notes"].isArray()) {if (velocityMode()==7) recallLayer(); calculate();}};
            addAndMakeVisible(graph);
            second.addItemList({toolText("Immediate","即時切替"),toolText("Blend · 1 beat","自動移行・1拍"),
                toolText("Blend · 2 beats","自動移行・2拍"),toolText("Blend · 4 beats","自動移行・4拍")},1);
        }
        if (guitar) {
            voiceLeading.setButtonText(toolText("Link positions","前の和音に寄せる"));
            voiceLeading.onClick=[this]{prepare();}; addAndMakeVisible(voiceLeading);
        }
        first.onChange=second.onChange=[this]{
            if (guitar) prepare();
            else if (snapshot["notes"].isArray()) calculate();
            else prepare();
            resized();
        };
        for(auto* c:std::initializer_list<juce::Component*>{&scopes,&places,&takeTabs,&shapeTabs,&transitions}) addAndMakeVisible(c);
        for(auto* c:{&target,&take,&first,&second}) c->setVisible(false);
        scopes.setComponentID("scope-tabs");places.setComponentID("target-tabs");
        takeTabs.setComponentID("take-tabs");shapeTabs.setComponentID("shape-tabs");
        scopes.changed=[this](int group){
            int choice=0;
            for(int i=0;i<target.getNumItems();++i) {
                const int id=target.getItemId(i);if(groupFor(id)!=group) continue;
                if(!choice) choice=id;
                if(group==2 && bool(sections[id-2]["current"])) {choice=id;break;}
            }
            if(choice) target.setSelectedId(choice,juce::sendNotificationSync);
        };
        places.changed=[this](int id){target.setSelectedId(id,juce::sendNotificationSync);};
        takeTabs.changed=[this](int id){take.setSelectedId(id,juce::sendNotificationSync);};
        shapeTabs.changed=[this](int id){
            if(!guitar){first.setSelectedId(id,juce::sendNotificationSync);return;}
            constexpr int lo[]{0,0,4,8},hi[]{4,7,12,17};
            first.setSelectedId(lo[id-1]+1,juce::dontSendNotification);second.setSelectedId(hi[id-1],juce::dontSendNotification);prepare();
        };
        transitions.changed=[this](int id){second.setSelectedId(id,juce::sendNotificationSync);};
        if(guitar) {
            frets.setSliderStyle(juce::Slider::TwoValueHorizontal);frets.setRange(0,24,1);
            frets.setTextBoxStyle(juce::Slider::NoTextBox,false,0,0);frets.setTitle(toolText("Fret range","フレット範囲"));
            frets.onValueChange=[this]{
                const int lo=std::min(23,int(frets.getMinValue())),hi=std::max(lo+1,int(frets.getMaxValue()));
                first.setSelectedId(lo+1,juce::dontSendNotification);second.setSelectedId(hi,juce::dontSendNotification);prepare();
            };
            addAndMakeVisible(frets);addAndMakeVisible(fretLabel);
        }
        loadTargets(false);
    }
    std::optional<StringPitches> visibleVoicing() const { return snapshot.isObject()?plan.firstVoicing:std::nullopt; }
    int lowFret() const {return first.getSelectedId()-1;}
    int highFret() const {return second.getSelectedId();}
    int velocityMode() const {return allBoundaries()?0:first.getSelectedId();}
    bool pianoSelection() const {return sectionId()=="selected";}
    void refreshVelocity() {if (!guitar) prepare();}
    void refreshSelectedGuitar() {if (guitar && pianoSelection()) prepare();}
    void parametersChanged() {if (!guitar && velocityMode()>=5 && snapshot["notes"].isArray()) calculate();}
    void pollPhrase() {
        if (!awaiting) return;
        auto reply=send(toolObject({{"action","velocityAIResult"}}));
        if (bool(reply["pending"])) return;
        awaiting=false;
        aiBusy.setVisible(false);
        PhraseDynamics phrase;
        if (!phrase.decode(reply["phrase"])) {message(reply["error"].toString());return;}
        if (key(layerId(),takeId())!=requestedLayer || snapshot["stamp"]!=requestedStamp || graph.selectedNotes()!=requestedNotes) {
            message(toolText("Target changed. Request another proposal.","対象が変わりました。もう一度提案を取得してください。"));return;
        }
        level.setValue(phrase.level,juce::dontSendNotification);
        phraseSliders[0].setValue(phrase.entry,juce::dontSendNotification);
        phraseSliders[1].setValue(phrase.exit,juce::dontSendNotification);
        phraseSliders[2].setValue(phrase.accent,juce::dontSendNotification);
        first.setSelectedId(7,juce::dontSendNotification);calculate();resized();
        message(toolText("AI proposal ready. Listen before applying.","AIの提案を表示しました。「案を試聴」で確認できます。"));
    }
    juce::String ownerName() const {return trackName;}
    int controlsHeight() const {
        return 36+(places.isVisible()?35:0)+32+(guitar || shapeTabs.isVisible()?36:0)
            +(guitar || transitions.isVisible()?34:0)+32+26;
    }
    void resized() override {
        aiBusy.setBounds(getLocalBounds());
        auto area=getLocalBounds();
        auto row=area.removeFromTop(36);
        refresh.setBounds(row.removeFromRight(90).reduced(2));scopes.setBounds(row);
        if(places.isVisible()) places.setBounds(area.removeFromTop(35));
        takeTabs.setBounds(area.removeFromTop(32));
        if (guitar || shapeTabs.isVisible()) {
            row=area.removeFromTop(36);
            if(guitar) voiceLeading.setBounds(row.removeFromRight(156).reduced(2));
            shapeTabs.setBounds(row);
        }
        if (guitar || transitions.isVisible()) {
            row=area.removeFromTop(34);
            if(guitar){fretLabel.setBounds(row.removeFromLeft(145));frets.setBounds(row);}else transitions.setBounds(row);
        }
        if (!guitar && customVelocity) {
            const bool active=!allBoundaries();
            for (auto* c:std::initializer_list<juce::Component*>{&examples,&suggest,&prompt}) c->setVisible(active);
            if (active) {
                row=area.removeFromTop(32);
                suggest.setBounds(row.removeFromRight(88).reduced(2));examples.setBounds(row.removeFromRight(84).reduced(2));prompt.setBounds(row.reduced(2));
            }
            const bool phrase=active && first.getSelectedId()==7;
            level.setVisible(phrase);levelLabel.setVisible(phrase);
            if (phrase) {
                row=area.removeFromTop(30);
                levelLabel.setBounds(row.removeFromLeft(220));level.setBounds(row);
                row=area.removeFromTop(32);
            }
            const int w=row.getWidth()/3;
            for (size_t i=0;i<3;++i) {
                phraseLabels[i].setVisible(phrase);phraseSliders[i].setVisible(phrase);
                if (phrase) {auto cell=row.removeFromLeft(w);phraseLabels[i].setBounds(cell.removeFromLeft(54));phraseSliders[i].setBounds(cell);}
            }
        }
        row=area.removeFromTop(32);
        const int width=row.getWidth()/6;
        for (auto* b:{&preview,&original,&listen,&stop,&apply,&fork}) b->setBounds(row.removeFromLeft(width).reduced(2));
        status.setBounds(area.removeFromTop(26));
        if (!guitar) graph.setBounds(area.reduced(2));
    }
private:
    SectionHost& host;
    SectionSettings& store;
    juce::var settings;
    bool guitar;
    VelocityMapper customVelocity;
    VelocityGraph graph;
    juce::TextEditor prompt;
    juce::Slider level;
    juce::Label levelLabel;

    juce::String layerId() const {
        const auto bar=graph.barSelection();
        if (bar.isObject()) return "bar/"+bar["bar"].toString();
        if (!graph.limited() && !pianoSelection()) return sectionId();
        juce::Array<juce::var> ids;
        for (const auto& note:graph.selectedNotes()) ids.add(note["id"]);
        return "notes/"+juce::String::toHexString(juce::JSON::toString(ids,true).hashCode64());
    }
    void recallLayer() {
        auto recipe=settings.getProperty(key(layerId(),takeId()),{});
        if (pianoSelection() && !recipe.isObject()) recipe=settings.getProperty(key(sectionId(),takeId()),{});
        level.setValue(int(recipe["level"]),juce::dontSendNotification);
        for (int i=0;i<3;++i)
            phraseSliders[size_t(i)].setValue((recipe["phrase"].size()==3?int(recipe["phrase"][i]):0),juce::dontSendNotification);
    }
    juce::String scopeLabel() const {
        const auto bar=graph.barSelection();
        if (bar.isObject()) return toolText("Bar ","小節 ")+bar["bar"].toString();
        if (graph.limited() || pianoSelection()) return toolText("Selected notes","選択ノート");
        return selectedSection()["name"].toString();
    }
    juce::TextButton examples;
    ostfstudio::AiGenerationButton suggest;
    ostfstudio::AiGenerationOverlay aiBusy;
    std::array<juce::Label,3> phraseLabels;
    std::array<juce::Slider,3> phraseSliders;
    bool awaiting=false;
    juce::var requestedStamp;
    juce::String requestedLayer;
    juce::Array<juce::var> requestedNotes;
    void requestPhrase() {
        if (awaiting) return;
        if (allBoundaries() || !snapshot["notes"].size()) {message(toolText("Select a target with notes.","音符のある対象を選んでください。"));return;}
        auto context=toolObject({{"target",scopeLabel()},{"track",trackName},{"take",take.getText()},
            {"section",selectedSection()["name"]},{"timeline",snapshot["musicalContext"]},
            {"level",int(level.getValue())}});
        juce::Array<juce::var> arrangement;
        if (const auto* list=sections.getArray()) for (const auto& item:*list) {
            if (arrangement.size()>=32) break;
            auto takeKey=takeId();
            if (const auto* takes=item["takes"].getArray()) {
                if (std::none_of(takes->begin(),takes->end(),[&](const auto& t){return t["id"]==takeKey;}))
                    for (const auto& t:*takes) if (bool(t["active"])) {takeKey=t["id"].toString();break;}
            }
            const auto recipe=settings.getProperty(key(item["id"].toString(),takeKey),{});
            arrangement.add(toolObject({{"name",item["name"].toString().substring(0,72)},{"level",int(recipe["level"])}}));
        }
        context.getDynamicObject()->setProperty("arrangement",arrangement);
        const auto bar=graph.barSelection();
        if (bar.isObject()) context.getDynamicObject()->setProperty("bar",bar);
        const auto hits=graph.selectedNotes();
        if (hits.isEmpty()) {message(toolText("Select notes to shape.","強弱を調整するノートを選んでください。"));return;}
        int minimum=127,maximum=1;
        double sum=0;
        for (const auto& hit:hits) {
            const int velocity=hit["velocity"];
            minimum=std::min(minimum,velocity);maximum=std::max(maximum,velocity);sum+=velocity;
        }
        context.getDynamicObject()->setProperty("performance",toolObject({{"notes",hits.size()},{"softest",minimum},
            {"loudest",maximum},{"mean",juce::roundToInt(sum/hits.size())},{"entry",int(phraseSliders[0].getValue())},
            {"exit",int(phraseSliders[1].getValue())},{"accent",int(phraseSliders[2].getValue())}}));
        const auto reply=send(toolObject({{"action","velocityAI"},{"prompt",prompt.getText()},{"context",context}}));
        awaiting=bool(reply["pending"]);requestedLayer=key(layerId(),takeId());requestedNotes=graph.selectedNotes();requestedStamp=snapshot["stamp"];
        const auto working = toolText("Generating a velocity proposal...","AIが演奏の強弱案を作成中です…");
        if (awaiting) aiBusy.show(working,toolText("Studio AI","Studio AI"));
        message(awaiting?working:reply["error"].toString());
    }
    ToolTabs scopes,places,takeTabs,shapeTabs,transitions;
    juce::Slider frets;juce::Label fretLabel;
    int groupFor(int id) const {
        if(id<=1) return 1;
        if(id<sections.size()+2) return 2;
        if(id==sections.size()+2) return !guitar && sections.size()>1?6:0;
        const auto key=ranges[id-sections.size()-3]["id"].toString();
        return key=="track"?4:key.startsWith("group/")?5:key.startsWith("chord/")?3:0;
    }
    void navigation() {
        using G=TabGlyph;
        const ToolTabs::Item cats[]={{1,toolText("Notes","選択ノート"),G::notes},{2,toolText("Sections","構成"),G::sections},
            {3,toolText("Chords","コード"),G::chords},{4,toolText("Whole track","トラック全体"),G::track},
            {5,toolText("Take ranges","テイク区間"),G::takes},{6,toolText("Transitions","構成間"),G::blend}};
        const int current=groupFor(target.getSelectedId());
        std::vector<ToolTabs::Item> groups,entries,options;
        for(auto cat:cats) {
            bool exists=false;
            for(int i=0;i<target.getNumItems();++i) {
                const int id=target.getItemId(i);if(groupFor(id)!=cat.id) continue;
                exists=true;if(cat.id==current && (current==2 || current==3 || current==5))
                    {
                    auto label=target.getItemText(i);
                    if (!guitar && current==2) {
                        const auto sec=sections[id-2];
                        if (const auto* takes=sec["takes"].getArray()) for(auto& t:*takes) if(bool(t["active"])) {
                            const int v=settings.getProperty(key(sec["id"].toString(),t["id"].toString()),{})["level"];
                            if(v) label+=" ("+juce::String(v>0?"+":"")+juce::String(v)+")";
                        }
                    }
                    entries.push_back({id,label});
                }
            }
            if(exists) groups.push_back(cat);
        }
        scopes.setItems(std::move(groups));scopes.select(current);
        places.setVisible(!entries.empty());places.setItems(std::move(entries));places.select(target.getSelectedId());
        for(int i=0;i<take.getNumItems();++i) options.push_back({take.getItemId(i),take.getItemText(i),G::takes});
        takeTabs.setItems(std::move(options));takeTabs.select(take.getSelectedId());
        if(guitar) shapeTabs.setItems({{1,toolText("Open","開放位置"),G::chords},{2,toolText("Low","ロー"),G::chords},
            {3,toolText("Middle","ミドル"),G::chords},{4,toolText("High","ハイ"),G::chords}});
        else {
            std::vector<ToolTabs::Item> shapes,blends;
            const G icons[]{G::even,G::fall,G::pulse,G::rise,G::sections,G::offset,G::rise};
            for(int i=0;i<first.getNumItems();++i) shapes.push_back({first.getItemId(i),first.getItemText(i),icons[i]});
            for(int i=0;i<second.getNumItems();++i) blends.push_back({second.getItemId(i),second.getItemText(i),G::blend});
            shapeTabs.setItems(std::move(shapes));transitions.setItems(std::move(blends));
        }
        syncShape();resized();
    }
    void syncShape() {
        if(guitar) {
            frets.setMinAndMaxValues(lowFret(),highFret(),juce::dontSendNotification);
            fretLabel.setText(toolText("Frets ","フレット ")+juce::String(lowFret())+" – "+juce::String(highFret()),juce::dontSendNotification);
            const int lo=lowFret(),hi=highFret();
            shapeTabs.select(lo==0 && hi==4?1:lo==0 && hi==7?2:lo==4 && hi==12?3:lo==8 && hi==17?4:0);
        } else {
            shapeTabs.setVisible(!allBoundaries());shapeTabs.select(first.getSelectedId());
            transitions.setVisible(groupFor(target.getSelectedId())==2 && first.getSelectedId()<=4);
            transitions.select(second.getSelectedId());
        }
    }
    juce::ComboBox target,take,first,second;
    juce::TextButton refresh,preview,listen,original,stop,apply,fork;
    juce::Label status;
    juce::ToggleButton voiceLeading;
    juce::var sections,ranges,snapshot;
    juce::String trackName;
    NotePlan plan;
    bool allBoundaries() const {return !guitar && target.getSelectedId()==sections.size()+2;}
    juce::String sectionId() const {
        if (target.getSelectedId()<2) return "selected";
        return allBoundaries()?"boundaries":selectedSection()["id"].toString();
    }
    juce::var selectedSection() const {
        const int index=target.getSelectedId()-2;
        const int extra=index-sections.size()-1;
        if (juce::isPositiveAndBelow(extra,ranges.size())) return ranges[extra];
        return juce::isPositiveAndBelow(index,sections.size())?sections[index]:juce::var{};
    }
    juce::String takeId() const {
        if (target.getSelectedId()<2 || allBoundaries() || take.getSelectedId()<=0) return {};
        return selectedSection()["takes"][take.getSelectedId()-1]["id"].toString();
    }
    static juce::String key(const juce::String& section,const juce::String& number) {
        return juce::Base64::toBase64(juce::JSON::toString(juce::Array<juce::var>{section,number},true));
    }
    juce::var send(const juce::var& args) const {
        juce::var result;
        if (host.request) host.request(host.context,juce::JSON::toString(args,true).toRawUTF8(),&result,
            [](void* out,const char* reply){*static_cast<juce::var*>(out)=juce::JSON::parse(juce::String::fromUTF8(reply));});
        return result;
    }
    void message(const juce::String& s) {
        status.setText(s,juce::dontSendNotification); status.setTooltip(s);
        if (auto* parent=getParentComponent()) parent->repaint();
    }
    void invalidate(bool clearGraph=true) {
        snapshot=juce::var{}; plan=NotePlan{}; apply.setEnabled(false); fork.setEnabled(false); listen.setEnabled(false); original.setEnabled(false);
        if (!guitar && clearGraph) graph.setNotes({});
        const bool valid=host.request && target.getSelectedId()>0 && (!guitar || first.getSelectedId()-1<second.getSelectedId());
        preview.setEnabled(valid);
        message(!host.request ? toolText("Open in the track's OSTF Tools slot.","トラックのOSTFツール枠で開いてください。") :
            !valid ? toolText("Check the target and fret range.","対象とフレット範囲を確認してください。") :
            toolText("Preview the target before applying.","対象を選び「変更を確認」を押してください。"));
    }
    void loadTargets(bool retain) {
        const auto old=retain?sectionId():juce::String{}, oldTake=retain?takeId():juce::String{};
        const auto result=send(toolObject({{"action","targets"}}));
        sections=result["sections"]; ranges=result["ranges"]; trackName=result["track"].toString();
        const auto desired=old.isEmpty()?result["preferred"].toString():old;
        target.clear(juce::dontSendNotification);
        target.addItem(toolText("Piano roll · selected notes","ピアノロール・選択ノート"),1);
        int chosen=1;
        for (int i=0;i<sections.size();++i) {
            const auto s=sections[i];
            target.addItem(juce::String(i+1)+" · "+s["name"].toString(),i+2);
            if (desired.isEmpty() ? bool(s["current"]) || (i==0 && chosen==1) : desired==s["id"].toString()) chosen=i+2;
        }
        if (!guitar && sections.size()>1) {
            target.addItem(toolText("All configured section transitions","設定済みの構成間をなじませる"),sections.size()+2);
            if (old=="boundaries") chosen=sections.size()+2;
        }
        if (!guitar) {
            juce::PopupMenu chordMenu,takeMenu;
            for (int i=0;i<ranges.size();++i) {
                const int item=sections.size()+3+i;
                auto r=ranges[i]; const auto id=r["id"].toString();
                if (id.startsWith("chord/")) chordMenu.addItem(item,r["name"].toString());
                else if (id.startsWith("group/")) takeMenu.addItem(item,r["name"].toString());
                else target.addItem(r["name"].toString(),item);
                if (id==desired) chosen=item;
            }
            if (chordMenu.getNumItems()) target.getRootMenu()->addSubMenu(toolText("Chord","コード"),chordMenu);
            if (takeMenu.getNumItems()) target.getRootMenu()->addSubMenu(toolText("Take lanes","テイク区間"),takeMenu);
        }
        target.setSelectedId(chosen,juce::dontSendNotification);
        setTakes(oldTake);
        if (result.hasProperty("error")) message(result["error"].toString());
    }
    void setTakes(const juce::String& preferred) {
        take.clear(juce::dontSendNotification);
        const auto options=selectedSection()["takes"];
        int chosen=1,editing=0;
        for (int i=0;i<options.size();++i) {
            const auto t=options[i]; bool active=bool(t["active"]);
            take.addItem(t["name"].toString()+(active?toolText(" (adopted)","（採用）"):""),i+1);
            if (preferred.isEmpty()?active:preferred==t["id"].toString()) chosen=i+1;
            if (bool(t["editing"])) editing=i+1;
        }
        if (!options.size()) take.addItem(allBoundaries()?toolText("Adopted takes","採用テイク"):toolText("Piano roll take","表示中のテイク"),1);
        take.setSelectedId(preferred.isEmpty() && editing?editing:chosen,juce::dontSendNotification); take.setEnabled(options.size()>1);
        restoreSettings();
    }
    void restoreSettings() {
        settings=store.read();
        auto s=settings.getProperty(key(sectionId(),takeId()),{});
        const bool section=target.getSelectedId()>=2 && target.getSelectedId()<sections.size()+2;
        level.setValue(int(s["level"]),juce::dontSendNotification);
        first.setSelectedId(int(s.getProperty("first",guitar?1:customVelocity?7:3)),juce::dontSendNotification);
        const auto phrase=s["phrase"];
        for (int i=0;i<3;++i) phraseSliders[size_t(i)].setValue(phrase.size()==3?int(phrase[i]):0,juce::dontSendNotification);
        second.setSelectedId(int(s.getProperty("second",guitar?7:2)),juce::dontSendNotification);
        voiceLeading.setToggleState(bool(s["connected"]),juce::dontSendNotification);
        navigation();
        second.setEnabled(guitar || section); invalidate();
        if (host.request) prepare(true);
    }
    void prepareBoundaries() {
        juce::Array<juce::var> jobs,notes;
        for (const auto& section:*sections.getArray()) {
            const auto id=section["id"].toString();
            for (const auto& t:*section["takes"].getArray()) {
                if (!bool(t["active"])) continue;
                const auto takeKey=t["id"].toString();
                const auto preset=settings.getProperty(key(id,takeKey),{});
                if (!preset.isObject() || int(preset["first"])>4 || int(preset["second"])<2) continue;
                auto r=send(toolObject({{"action","read"},{"section",id},{"take",takeKey}}));
                if (r.hasProperty("error")) {message(r["error"].toString());return;}
                if (r["previous"].toString().isEmpty()) continue;
                const auto prev=settings.getProperty(key(r["previous"].toString(),r["previousTake"].toString()),{});
                constexpr int beats[]{0,0,1,2,4};
                const int duration=beats[std::clamp(int(preset["second"]),2,4)];
                juce::Array<juce::var> entrance;
                for (auto n:*r["notes"].getArray()) if (double(n["beatsIn"])<duration) entrance.add(n);
                if (entrance.isEmpty()) continue;
                const int priorShape=int(prev.getProperty("first",1));
                auto part=shapeSection(entrance,int(preset["first"]),priorShape>4?1:priorShape,duration,settings["baseline"]);
                jobs.add(toolObject({{"action","boundary"},{"section",id},{"take",takeKey},{"stamp",r["stamp"]},{"changes",part.changes}}));
                plan.changes.addArray(part.changes); notes.addArray(entrance);
                for (const auto& prop:part.originals.getDynamicObject()->getProperties())
                    plan.originals.getDynamicObject()->setProperty(prop.name,prop.value);
            }
        }
        snapshot=toolObject({{"plans",jobs},{"notes",notes}});
        graph.setTimeline({});graph.setNotes(notes); graph.setChanges(plan.changes);
        message(juce::String(jobs.size())+toolText(" transitions · "," 箇所の移行・")+juce::String(plan.changes.size())+toolText(" edits"," 変更"));
        listen.setEnabled(!jobs.isEmpty()); original.setEnabled(!jobs.isEmpty()); apply.setEnabled(!plan.changes.isEmpty());
    }
    void prepare(bool restoreLayer=false) {
        const auto oldLayer=guitar?juce::String{}:layerId();
        settings=store.read();syncShape();
        invalidate(false);
        graph.setInterceptsMouseClicks(!allBoundaries(),false);
        if (allBoundaries()) {prepareBoundaries();return;}
        snapshot=send(toolObject({{"action","read"},{"section",sectionId()},{"take",takeId()}}));
        graph.setTimeline(snapshot);
        if (!snapshot["notes"].isArray()) {graph.setNotes({});message(snapshot["error"].toString());return;}
        if (!guitar && !graph.setNotes(snapshot["notes"],true)) {
            invalidate(); message(toolText("Notes changed. Preview and select the range again.","ノートが変わりました。もう一度プレビューして範囲を選んでください。"));return;
        }
        if (!guitar && velocityMode()==7 && (restoreLayer || oldLayer!=layerId())) recallLayer();
        calculate();
    }
    void calculate() {
        syncShape();
        if (!guitar && pianoSelection()) {
            const auto label=snapshot["pianoTake"].toString();
            take.changeItemText(1,label.isEmpty()?toolText("Piano roll take","表示中のテイク"):label);
            take.setSelectedId(1,juce::dontSendNotification);
            takeTabs.setItems({{1,take.getText(),TabGlyph::takes}});takeTabs.select(1);
        }
        auto notes=guitar?snapshot["notes"]:juce::var(graph.selectedNotes());
        if (guitar) plan=voiceChords(notes,first.getSelectedId()-1,second.getSelectedId(),voiceLeading.getToggleState(),snapshot["precedingPitches"]);
        else if (first.getSelectedId()==7) {
            PhraseDynamics dynamics{int(phraseSliders[0].getValue()),int(phraseSliders[1].getValue()),
                                   int(phraseSliders[2].getValue()),int(level.getValue())};
            const auto bar=graph.barSelection();
            juce::int64 from=snapshot["from"], until=snapshot["until"];
            if (bar.isObject()) {from=bar["at"];until=bar["end"];}
            else if (graph.limited() && notes.size()) {from=notes[0]["start"];until=notes[notes.size()-1]["start"];}
            levelLabel.setText(scopeLabel()+toolText(" · overall level"," ・ 全体の強さ"),juce::dontSendNotification);
            level.setTitle(levelLabel.getText());
            // Earlier snapshots identified a local range by its first and last note.
            juce::String legacySelection;
            if (notes.size() && (graph.limited() || pianoSelection()))
                legacySelection=sectionId()+juce::JSON::toString(juce::Array<juce::var>{
                    notes[0]["id"],notes[notes.size()-1]["id"],notes.size()},true);
            plan=dynamics.layered(*notes.getArray(),settings["baseline"],layerId(),from,until,legacySelection);
        } else if (first.getSelectedId()>=5 && customVelocity) plan=customVelocity(notes,first.getSelectedId()==6);
        else {
            const auto prior=settings.getProperty(key(snapshot["previous"].toString(),snapshot["previousTake"].toString()),{});
            constexpr int durations[]{0,0,1,2,4};
            const int priorShape=int(prior.getProperty("first",1));
            plan=shapeSection(notes,first.getSelectedId(),priorShape>4?1:priorShape,
                 sectionId()=="selected" || snapshot["previous"].toString().isEmpty()?0:durations[second.getSelectedId()],settings["baseline"]);
        }
        if (!guitar) {
            graph.setChanges(plan.changes);
            second.setEnabled(sectionId().startsWith("section/") && first.getSelectedId()<=4);
        }
        juce::String summary=juce::String(notes.size())+toolText(" notes · "," 音符・")+juce::String(plan.changes.size())+toolText(" edits"," 変更");
        if (!guitar && first.getSelectedId()==7 && plan.changes.isEmpty() && notes.size()>0)
            summary+=toolText("  ·  Set the level, contour or beat accent, then listen.","  ／  全体の強さ・入り・終わり・強拍を調整して試聴");
        if (guitar) summary+="   "+juce::String(plan.groups)+toolText(" chords, "," 和音、")+juce::String(plan.skipped)+toolText(" skipped   "," 対象外   ")+plan.detail;
        message(summary);
        apply.setEnabled(!plan.changes.isEmpty() || (!guitar && notes.size()>0 && (first.getSelectedId()<=4 || first.getSelectedId()==7)));
        fork.setEnabled(apply.isEnabled() && bool(snapshot["canFork"]));
        original.setEnabled(notes.size()>0); listen.setEnabled(notes.size()>0);
    }
    void run(const juce::String& action,bool dry) {
        if (!snapshot["notes"].isArray()) return;
        auto command=toolObject({{"action",action},{"section",sectionId()},{"take",takeId()},
            {"stamp",snapshot["stamp"]},{"changes",dry?juce::Array<juce::var>{}:plan.changes}});
        if (allBoundaries()) {
            auto jobs=snapshot["plans"].clone();
            if (dry) for (auto& job:*jobs.getArray()) job.getDynamicObject()->setProperty("changes",juce::Array<juce::var>{});
            command=toolObject({{"action","boundaries"},{"mode",action},{"plans",jobs}});
        }
        const auto reply=send(command);
        if (!bool(reply["ok"])) {message(reply["error"].toString());return;}
        if (action=="listen") return;
        const auto dest=action=="fork"?reply["newTake"].toString():takeId();
        settings=store.read().clone();
        if (!settings.isObject()) settings=toolObject({});
        const auto source=settings.getProperty(key(sectionId(),takeId()),{});
        if (source.isObject() && reply["sourceTake"].toString().isNotEmpty())
            settings.getDynamicObject()->setProperty(key(sectionId(),reply["sourceTake"].toString()),source);
        if (!allBoundaries() && (guitar || !graph.limited())) settings.getDynamicObject()->setProperty(key(sectionId(),dest),toolObject({{"first",first.getSelectedId()},
            {"second",second.getSelectedId()},{"connected",voiceLeading.getToggleState()},
            {"phrase",juce::Array<juce::var>{int(phraseSliders[0].getValue()),int(phraseSliders[1].getValue()),int(phraseSliders[2].getValue())}}}));
        if (!guitar && !allBoundaries() && velocityMode()==7) {
            const auto layerKey=key(layerId(),dest);
            auto recipe=settings.getProperty(layerKey,{}).clone();
            if (!recipe.isObject()) recipe=toolObject({});
            recipe.getDynamicObject()->setProperty("first",7);
            recipe.getDynamicObject()->setProperty("level",int(level.getValue()));
            recipe.getDynamicObject()->setProperty("phrase",juce::Array<juce::var>{
                int(phraseSliders[0].getValue()),int(phraseSliders[1].getValue()),int(phraseSliders[2].getValue())});
            settings.getDynamicObject()->setProperty(layerKey,recipe);
        }
        if (!guitar) {
            auto base=settings["baseline"];
            if (!base.isObject()) base=toolObject({});
            if (action!="fork") for (const auto& n:graph.selectedNotes()) base.getDynamicObject()->removeProperty(n["id"].toString());
            for (const auto& p:plan.originals.getDynamicObject()->getProperties()) {
                const auto id=action=="fork"?reply["copiedIds"].getProperty(p.name,{}).toString():p.name.toString();
                if (id.isNotEmpty()) base.getDynamicObject()->setProperty(id,p.value);
            }
            settings.getDynamicObject()->setProperty("baseline",base);
        }
        store.replace(settings);
        navigation();
        send(toolObject({{"action","settingsChanged"}}));
        if (action=="fork") {loadTargets(true); setTakes(dest);}
        if (guitar) prepare();
        else if (allBoundaries()) invalidate();
        else {
            const auto response=send(toolObject({{"action","read"},{"section",sectionId()},{"take",takeId()}}));
            if (response["notes"].isArray() && graph.setNotes(response["notes"],true)) {
                snapshot=response; calculate();
            } else invalidate();
        }
        message(toolText("Applied to ","適用先　")+target.getText()+" / "+take.getText());
    }
};
}
