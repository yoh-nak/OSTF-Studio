#pragma once
#include "SectionPlan.h"
#include "TrackTool.h"
#include "../../ui/StudioLanguage.h"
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
    SectionToolPanel(SectionHost& connection,SectionSettings& saved,bool isGuitar)
        : host(connection),store(saved),guitar(isGuitar) {
        for (auto* c:std::initializer_list<juce::Component*>{&target,&take,&first,&second,&refresh,&preview,&listen,&original,&stop,&apply,&fork,&status})
            addAndMakeVisible(c);
        target.setComponentID("section-target"); take.setComponentID("target-take");
        first.setComponentID("section-shape"); second.setComponentID("section-transition");
        preview.setComponentID("preview-plan"); apply.setComponentID("apply-plan");
        refresh.setButtonText(toolText("Refresh","更新")); refresh.onClick=[this]{loadTargets(true);};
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
            second.addItemList({toolText("Immediate","即時切替"),toolText("Blend · 1 beat","自動移行・1拍"),
                toolText("Blend · 2 beats","自動移行・2拍"),toolText("Blend · 4 beats","自動移行・4拍")},1);
        }
        if (guitar) {
            voiceLeading.setButtonText(toolText("Link positions","前の和音に寄せる"));
            voiceLeading.onClick=[this]{invalidate();}; addAndMakeVisible(voiceLeading);
        }
        first.onChange=second.onChange=[this]{invalidate();};
        loadTargets(false);
    }
    std::optional<StringPitches> visibleVoicing() const { return snapshot.isObject()?plan.firstVoicing:std::nullopt; }
    int lowFret() const {return first.getSelectedId()-1;}
    int highFret() const {return second.getSelectedId();}
    void resized() override {
        auto area=getLocalBounds();
        auto row=area.removeFromTop(30);
        refresh.setBounds(row.removeFromRight(74).reduced(2)); take.setBounds(row.removeFromRight(row.getWidth()/3).reduced(2));
        target.setBounds(row.reduced(2)); row=area.removeFromTop(30);
        if (guitar) voiceLeading.setBounds(row.removeFromRight(145).reduced(2));
        first.setBounds(row.removeFromLeft(row.getWidth()/2).reduced(2)); second.setBounds(row.reduced(2));
        row=area.removeFromTop(32);
        const int width=row.getWidth()/6;
        for (auto* b:{&preview,&original,&listen,&stop,&apply,&fork}) b->setBounds(row.removeFromLeft(width).reduced(2));
        status.setBounds(area);
    }
private:
    SectionHost& host;
    SectionSettings& store;
    juce::var settings;
    bool guitar;
    juce::ComboBox target,take,first,second;
    juce::TextButton refresh,preview,listen,original,stop,apply,fork;
    juce::Label status;
    juce::ToggleButton voiceLeading;
    juce::var sections, snapshot;
    NotePlan plan;
    bool allBoundaries() const {return !guitar && target.getSelectedId()==sections.size()+2;}
    juce::String sectionId() const {
        if (target.getSelectedId()<2) return "selected";
        return allBoundaries()?"boundaries":selectedSection()["id"].toString();
    }
    juce::var selectedSection() const {
        const int index=target.getSelectedId()-2;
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
    void invalidate() {
        snapshot=juce::var{}; plan=NotePlan{}; apply.setEnabled(false); fork.setEnabled(false); listen.setEnabled(false); original.setEnabled(false);
        const bool valid=host.request && target.getSelectedId()>0 && (!guitar || first.getSelectedId()-1<second.getSelectedId());
        preview.setEnabled(valid);
        message(!host.request ? toolText("Open in the track's OSTF Tools slot.","トラックのOSTFツール枠で開いてください。") :
            !valid ? toolText("Check the target and fret range.","対象とフレット範囲を確認してください。") :
            toolText("Preview the target before applying.","対象を選び「変更を確認」を押してください。"));
    }
    void loadTargets(bool retain) {
        const auto old=retain?sectionId():juce::String{}, oldTake=retain?takeId():juce::String{};
        const auto result=send(toolObject({{"action","targets"}}));
        sections=result["sections"];
        target.clear(juce::dontSendNotification);
        target.addItem(toolText("Piano roll · selected notes","ピアノロール・選択ノート"),1);
        int chosen=1;
        for (int i=0;i<sections.size();++i) {
            const auto s=sections[i];
            target.addItem(juce::String(i+1)+" · "+s["name"].toString(),i+2);
            if (old.isEmpty() ? bool(s["current"]) || (i==0 && chosen==1) : old==s["id"].toString()) chosen=i+2;
        }
        if (!guitar && sections.size()>1) {
            target.addItem(toolText("All configured section transitions","設定済みの構成間をなじませる"),sections.size()+2);
            if (old=="boundaries") chosen=sections.size()+2;
        }
        target.setSelectedId(chosen,juce::dontSendNotification);
        setTakes(oldTake);
        if (result.hasProperty("error")) message(result["error"].toString());
    }
    void setTakes(const juce::String& preferred) {
        take.clear(juce::dontSendNotification);
        const auto options=selectedSection()["takes"];
        int chosen=1;
        for (int i=0;i<options.size();++i) {
            const auto t=options[i]; bool active=bool(t["active"]);
            take.addItem(t["name"].toString()+(active?toolText(" (adopted)","（採用）"):""),i+1);
            if (preferred.isEmpty()?active:preferred==t["id"].toString()) chosen=i+1;
        }
        if (!options.size()) take.addItem(allBoundaries()?toolText("Adopted takes","採用テイク"):toolText("Piano roll take","表示中のテイク"),1);
        take.setSelectedId(chosen,juce::dontSendNotification); take.setEnabled(options.size()>1);
        restoreSettings();
    }
    void restoreSettings() {
        settings=store.read();
        auto s=settings.getProperty(key(sectionId(),takeId()),{});
        first.setSelectedId(int(s.getProperty("first",guitar?1:3)),juce::dontSendNotification);
        second.setSelectedId(int(s.getProperty("second",guitar?7:2)),juce::dontSendNotification);
        voiceLeading.setToggleState(bool(s["connected"]),juce::dontSendNotification);
        first.setVisible(!allBoundaries()); second.setVisible(!allBoundaries());
        second.setEnabled(guitar || sectionId()!="selected"); invalidate();
    }
    void prepareBoundaries() {
        juce::Array<juce::var> jobs,notes;
        for (const auto& section:*sections.getArray()) {
            const auto id=section["id"].toString();
            for (const auto& t:*section["takes"].getArray()) {
                if (!bool(t["active"])) continue;
                const auto takeKey=t["id"].toString();
                const auto preset=settings.getProperty(key(id,takeKey),{});
                if (!preset.isObject() || int(preset["second"])<2) continue;
                auto r=send(toolObject({{"action","read"},{"section",id},{"take",takeKey}}));
                if (r.hasProperty("error")) {message(r["error"].toString());return;}
                if (r["previous"].toString().isEmpty()) continue;
                const auto prev=settings.getProperty(key(r["previous"].toString(),r["previousTake"].toString()),{});
                constexpr int beats[]{0,0,1,2,4};
                const int duration=beats[std::clamp(int(preset["second"]),2,4)];
                juce::Array<juce::var> entrance;
                for (auto n:*r["notes"].getArray()) if (double(n["beatsIn"])<duration) entrance.add(n);
                if (entrance.isEmpty()) continue;
                auto part=shapeSection(entrance,int(preset["first"]),int(prev.getProperty("first",1)),duration,settings["baseline"]);
                jobs.add(toolObject({{"action","boundary"},{"section",id},{"take",takeKey},{"stamp",r["stamp"]},{"changes",part.changes}}));
                plan.changes.addArray(part.changes); notes.addArray(entrance);
                for (const auto& prop:part.originals.getDynamicObject()->getProperties())
                    plan.originals.getDynamicObject()->setProperty(prop.name,prop.value);
            }
        }
        snapshot=toolObject({{"plans",jobs},{"notes",notes}});
        message(juce::String(jobs.size())+toolText(" transitions · "," 箇所の移行・")+juce::String(plan.changes.size())+toolText(" edits"," 変更"));
        listen.setEnabled(!jobs.isEmpty()); original.setEnabled(!jobs.isEmpty()); apply.setEnabled(!plan.changes.isEmpty());
    }
    void prepare() {
        settings=store.read();
        invalidate();
        if (allBoundaries()) {prepareBoundaries();return;}
        snapshot=send(toolObject({{"action","read"},{"section",sectionId()},{"take",takeId()}}));
        if (!snapshot["notes"].isArray()) {message(snapshot["error"].toString());return;}
        auto notes=snapshot["notes"];
        if (guitar) plan=voiceChords(notes,first.getSelectedId()-1,second.getSelectedId(),voiceLeading.getToggleState(),snapshot["precedingPitches"]);
        else {
            const auto prior=settings.getProperty(key(snapshot["previous"].toString(),snapshot["previousTake"].toString()),{});
            constexpr int durations[]{0,0,1,2,4};
            plan=shapeSection(notes,first.getSelectedId(),int(prior.getProperty("first",1)),
                 sectionId()=="selected" || snapshot["previous"].toString().isEmpty()?0:durations[second.getSelectedId()],settings["baseline"]);
        }
        juce::String summary=juce::String(notes.size())+toolText(" notes · "," 音符・")+juce::String(plan.changes.size())+toolText(" edits"," 変更");
        if (guitar) summary+="   "+juce::String(plan.groups)+toolText(" chords, "," 和音、")+juce::String(plan.skipped)+toolText(" skipped   "," 対象外   ")+plan.detail;
        message(summary);
        apply.setEnabled(notes.size()>0 && (!guitar || !plan.changes.isEmpty()));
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
        if (!allBoundaries()) settings.getDynamicObject()->setProperty(key(sectionId(),dest),toolObject({{"first",first.getSelectedId()},
            {"second",second.getSelectedId()},{"connected",voiceLeading.getToggleState()}}));
        if (!guitar) {
            auto base=settings["baseline"];
            if (!base.isObject()) base=toolObject({});
            if (action!="fork") for (const auto& n:*snapshot["notes"].getArray()) base.getDynamicObject()->removeProperty(n["id"].toString());
            for (const auto& p:plan.originals.getDynamicObject()->getProperties()) {
                const auto id=action=="fork"?reply["copiedIds"].getProperty(p.name,{}).toString():p.name.toString();
                if (id.isNotEmpty()) base.getDynamicObject()->setProperty(id,p.value);
            }
            settings.getDynamicObject()->setProperty("baseline",base);
        }
        store.replace(settings);
        send(toolObject({{"action","settingsChanged"}}));
        if (action=="fork") {loadTargets(true); setTakes(dest);}
        invalidate(); message(toolText("Applied to ","適用先　")+target.getText()+" / "+take.getText());
    }
};
}
