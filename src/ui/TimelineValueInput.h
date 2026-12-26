#pragma once
#include "ui/GlobalTimelineEdit.h"
#include "ui/SongBasicsPanel.h"

namespace ostfstudio::timelineInput {
inline juce::Rectangle<int> valueBounds(juce::Rectangle<int> row, int grip) {
    row.removeFromBottom(2);
    row.removeFromLeft(4);
    row.removeFromRight(grip);
    row.reduce(7,0);
    row.removeFromLeft(std::min(156,row.getWidth()*2/5));
    return row.withSizeKeepingCentre(row.getWidth(),std::min(22,row.getHeight()-2));
}

inline juce::String normalise(juce::String s) {
    return s.trim().replaceCharacters(juce::String::fromUTF8("\xe2\x99\xad\xe2\x99\xaf\xef\xbc\x90\xef\xbc\x91\xef\xbc\x92\xef\xbc\x93\xef\xbc\x94\xef\xbc\x95\xef\xbc\x96\xef\xbc\x97\xef\xbc\x98\xef\xbc\x99\xef\xbc\x8f\xef\xbc\x8e"),"b#0123456789/.");
}

inline juce::Result parse(TimelineLane kind, juce::String value, juce::var& event, juce::String defaultRoot) {
    const auto bad = [] { return juce::Result::fail(TRANS("Enter a valid musical value.")); };
    if (value.trim().isEmpty() || value.containsAnyOf("\r\n\t") || value.length()>512) return bad();
    if (kind==TimelineLane::displayLyrics || kind==TimelineLane::pronunciation) return juce::Result::ok();
    auto* o=event.getDynamicObject();
    if (!o) return bad();
    if (kind==TimelineLane::section) {
        o->setProperty("name",value.trim());
        return juce::Result::ok();
    }
    auto v=normalise(value);
    if (kind==TimelineLane::chord) {
        auto result=editChordSymbol(event,v.substring(0,1).toUpperCase()+v.substring(1));
        return result.failed()?juce::Result::fail(juce::translate(result.getErrorMessage())):result;
    }
    if (kind==TimelineLane::tempo) {
        if (!v.containsOnly("0123456789.") || v.indexOfChar('.')!=v.lastIndexOfChar('.')
            || v.endsWithChar('.') || !(v.getDoubleValue()>0 && v.getDoubleValue()<=1000))
            return juce::Result::fail(TRANS("Enter a tempo above zero and at most 1000 BPM."));
        o->setProperty("bpm",v.getDoubleValue());
    } else if (kind==TimelineLane::meter) {
        const auto parts=juce::StringArray::fromTokens(v,"/","");
        auto number=[](juce::String part) {
            part=part.trim();
            return part.length()<=3 && part.containsOnly("0123456789") ? part.getIntValue() : 0;
        };
        int n=number(parts[0]), d=number(parts[1]);
        if (parts.size()!=2 || !n || !d || (d & (d-1)) || d>64)
            return juce::Result::fail(TRANS("Enter a time signature such as 4/4 or 6/8."));
        o->setProperty("numerator",n);
        o->setProperty("denominator",d);
    } else if (kind==TimelineLane::key || kind==TimelineLane::scale) {
        // Japanese key names use I-ro-ha spelling (\xe3\x82\xa4 = A).
        const auto names=juce::String::fromUTF8("\xe3\x82\xa4\xe3\x83\xad\xe3\x83\x8f\xe3\x83\x8b\xe3\x83\x9b\xe3\x83\x98\xe3\x83\x88");
        for (int i=0;i<7;++i) {
            auto kana=juce::String::charToString(names[i]);
            for (auto* sign:{"","\xe5\xa4\x89","\xe5\xac\xb0"}) {
                auto prefix=juce::String::fromUTF8(sign);
                auto jp=prefix+kana;
                if (v==jp+juce::String::fromUTF8("\xe9\x95\xb7\xe8\xaa\xbf") || v==jp+juce::String::fromUTF8("\xe7\x9f\xad\xe8\xaa\xbf")) {
                    auto accidental=prefix.isEmpty()?"":prefix==juce::String::fromUTF8("\xe5\xa4\x89")?"b":"#";
                    v=juce::String::charToString("ABCDEFG"[i])+accidental
                        +(v.endsWith(juce::String::fromUTF8("\xe7\x9f\xad\xe8\xaa\xbf"))?" minor":" major");
                }
            }
        }
        int index=-1;
        auto modeIndex=[](const juce::String& name) {
            if (name.equalsIgnoreCase("major") || name=="maj" || name=="M") return 0;
            if (name.equalsIgnoreCase("minor") || name=="min" || name=="m") return 5;
            static constexpr const char* kana[]{"\xe3\x82\xa2\xe3\x82\xa4\xe3\x82\xaa\xe3\x83\x8b\xe3\x82\xa2\xe3\x83\xb3","\xe3\x83\x89\xe3\x83\xaa\xe3\x82\xa2\xe3\x83\xb3","\xe3\x83\x95\xe3\x83\xaa\xe3\x82\xb8\xe3\x82\xa2\xe3\x83\xb3","\xe3\x83\xaa\xe3\x83\x87\xe3\x82\xa3\xe3\x82\xa2\xe3\x83\xb3","\xe3\x83\x9f\xe3\x82\xaf\xe3\x82\xbd\xe3\x83\xaa\xe3\x83\x87\xe3\x82\xa3\xe3\x82\xa2\xe3\x83\xb3","\xe3\x82\xa8\xe3\x82\xaa\xe3\x83\xaa\xe3\x82\xa2\xe3\x83\xb3","\xe3\x83\xad\xe3\x82\xaf\xe3\x83\xaa\xe3\x82\xa2\xe3\x83\xb3"};
            for (int i=0;i<int(std::size(SongBasicsPanel::scaleNames));++i)
                if (name.equalsIgnoreCase(SongBasicsPanel::scaleNames[i]) || name==juce::String::fromUTF8(kana[i])) return i;
            return -1;
        };
        auto root=defaultRoot;
        if (kind==TimelineLane::scale) index=modeIndex(v);
        if (index<0) {
            int pos=1;
            while (pos<v.length() && (v[pos]=='#' || v[pos]=='b')) ++pos;
            root=v.substring(0,pos);
            auto mode=v.substring(pos).trim();
            index=mode.isEmpty() && kind==TimelineLane::key ? 0 : modeIndex(mode);
        }
        auto tonic=parseSpelling(root);
        if (tonic.isVoid() || index<0) return bad();
        if (kind==TimelineLane::key) {
            auto key=event["key"].clone();
            if (!key.isObject()) key=new juce::DynamicObject();
            auto* k=key.getDynamicObject();
            k->removeProperty("label");
            k->setProperty("state","tonal");
            k->setProperty("tonic",tonic);
            k->setProperty("mode",index==0?"major":index==5?"minor":juce::String(SongBasicsPanel::scaleNames[index]).toLowerCase());
            o->setProperty("key",key);
        } else {
            juce::Array<juce::var> steps;
            for (int step:SongBasicsPanel::scaleSteps[index]) steps.add(step);
            o->setProperty("tonic",tonic);
            o->setProperty("intervals",steps);
            o->setProperty("label",pitchText(tonic)+" "+SongBasicsPanel::scaleNames[index]);
        }
    } else return bad();
    return juce::Result::ok();
}

inline juce::StringArray matches(TimelineLane kind, juce::String text, const juce::String& defaultRoot,
                                 const juce::StringArray& existing) {
    juce::StringArray list;
    auto v=normalise(text);
    auto add=[&](const juce::String& s) {
        if (list.size()<5 && s.isNotEmpty() && s!=v && s.startsWithIgnoreCase(v)) list.addIfNotAlreadyThere(s);
    };
    for (auto& s:existing) add(s);
    if (kind==TimelineLane::meter) for (auto* s:{"4/4","3/4","6/8","7/8","5/4"}) add(s);
    if (kind==TimelineLane::section) for (auto* s:{"Intro","Verse","Chorus","Bridge","Outro"}) add(s);
    int end=1;
    while (end<v.length() && (v[end]=='b'||v[end]=='#')) ++end;
    auto root=pitchText(parseSpelling(v.substring(0,end)));
    if (root.isEmpty()) root=defaultRoot;
    if (kind==TimelineLane::chord && root.isNotEmpty())
        for (auto* suffix:{"","m","7","m7","maj7","m9","m7b5","sus4","dim","aug","add9","9","13"}) add(root+suffix);
    if (kind==TimelineLane::key && root.isNotEmpty()) { add(root+" major"); add(root+" minor"); }
    if (kind==TimelineLane::scale && defaultRoot.isNotEmpty())
        for (auto* mode:SongBasicsPanel::scaleNames) add(mode);
    if ((kind==TimelineLane::scale || kind==TimelineLane::key) && root.isNotEmpty())
        for (auto* mode:SongBasicsPanel::scaleNames) add(root+" "+mode);
    return list;
}

class Editor final : public juce::Component {
public:
    struct Field : juce::TextEditor {
        bool composing=false;
        void setTemporaryUnderlining(const juce::Array<juce::Range<int>>& ranges) override {
            composing=!ranges.isEmpty();
            juce::TextEditor::setTemporaryUnderlining(ranges);
        }
    } field;
    std::function<juce::Result(juce::String,bool)> submit;
    std::function<juce::StringArray(juce::String)> suggest;
    std::function<void(juce::String)> report;
    juce::String original;
    std::array<juce::TextButton,5> buttons;
    bool ended=false;
    Editor() {
        field.setComponentID("timeline-value");
        addAndMakeVisible(field);
        field.onReturnKey=[this]{ if (!field.composing) finish(false); };
        field.onEscapeKey=[this]{ if (!field.composing) { report({}); close(); } };
        field.onFocusLost=[this]{ if (field.composing) close(); else finish(true); };
        field.onTextChange=[this]{ refresh(); };
        for (auto& b:buttons) {
            addChildComponent(b);
            b.setWantsKeyboardFocus(false);
            b.setMouseClickGrabsKeyboardFocus(false);
            b.onClick=[this,&b]{ field.setText(b.getButtonText(),false); finish(false); };
        }
    }
    void start(juce::Rectangle<int> bounds) {
        setBounds(bounds);
        field.setBounds(getLocalBounds());
        field.setText(original,false);
        toFront(true);
        field.grabKeyboardFocus();
        field.selectAll();
    }
    void refresh() {
        if (ended || field.composing) return;
        const auto text=field.getText();
        auto result=text==original ? juce::Result::ok() : submit(text,false);
        field.setColour(juce::TextEditor::focusedOutlineColourId, juce::Colour(result.failed()?0xffff726b:0xff4acfc1));
        report(result.getErrorMessage());
        const auto options=suggest(text);
        const int h=field.getHeight();
        const int space=std::max(0,getParentHeight()-getBottom()+getHeight()-h);
        const auto visible=std::min(options.size(),space/24);
        setSize(getWidth(),h+24*visible);
        int i=0;
        for (auto& b:buttons) {
            b.setVisible(i<visible);
            b.setBounds(0,h+24*i,getWidth(),24);
            b.setButtonText(options[i++]);
        }
    }
    void close() { ended=true; setVisible(false); }
    void finish(bool blur) {
        if (ended) return;
        const auto text=field.getText();
        if (text==original) { report({}); close(); return; }
        ended=true;
        auto result=submit(text,true);
        if (result.failed()) {
            report(result.getErrorMessage());
            if (!blur) { ended=false; field.selectAll(); return; }
        }
        close();
    }
};
}
