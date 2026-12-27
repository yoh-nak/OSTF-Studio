#pragma once
#include "ui/GlobalTimelineEdit.h"
#include "ui/TheoryGuide.h"
#include "ui/FitColour.h"
#include "ui/OstfpPreview.h"
#include "ui/SongBasicsPanel.h"

class GlobalLaneEditor final : public juce::Component, private juce::ListBoxModel {
    using Lane = ostfstudio::TimelineLane;
    using Tick = juce::int64;
public:
    std::function<void(Tick)> navigate;
    std::function<void(juce::Array<juce::var>, juce::Array<juce::var>)> commit;

    static bool supports(Lane lane) {
        return lane == Lane::scale || lane == Lane::chord || lane == Lane::key || lane == Lane::meter || lane == Lane::section;
    }
    GlobalLaneEditor() {
        setComponentID("global-lane-editor");
        for (juce::Component* c : std::initializer_list<juce::Component*>{&title,&sections,&chords,&root,&value,&preset,&steps,&apply,&message})
            addAndMakeVisible(c);
        apply.setButtonText(TRANS("Apply")); apply.setTitle(TRANS("Apply"));
        addAndMakeVisible(progression);
        progression.setTitle(TRANS("Chord progression"));
        progression.setRowHeight(26);
        progression.setColour(juce::ListBox::backgroundColourId,juce::Colour(0xff17232e));
        addChildComponent(chordRoot); addChildComponent(chordQuality); addChildComponent(chordBass);
        chordRoot.setTitle(TRANS("Root")); chordQuality.setTitle(TRANS("Chord")); chordBass.setTitle(TRANS("Bass"));
        chordBass.addItem(TRANS("Root position"),1);
        for (auto note : {"C","C#","Db","D","D#","Eb","E","F","F#","Gb","G","G#","Ab","A","A#","Bb","B","Cb","B#","E#","Fb"}) {
            chordRoot.addItem(note,chordRoot.getNumItems()+1);
            chordBass.addItem(note,chordBass.getNumItems()+1);
        }
        for (auto quality : {"major","m","5","dim","aug","sus2","sus4","6","m6","7","maj7","m7","m7b5","dim7","9","maj9","m9","add9","11","13","7(b9)"})
            chordQuality.addItem(quality,chordQuality.getNumItems()+1);
        chordRoot.onChange=chordQuality.onChange=chordBass.onChange=[this]{
            if (chordRoot.getSelectedId() && chordQuality.getSelectedId())
                value.setText(chordRoot.getText()+(chordQuality.getSelectedId()==1?juce::String{}:chordQuality.getText())
                              +(chordBass.getSelectedId()>1?"/"+chordBass.getText():juce::String{}),false);
        };
        addAndMakeVisible(chordOnly);
        chordOnly.setButtonText(TRANS("This chord only"));
        sections.setTitle(TRANS("Section")); chords.setTitle(TRANS("Chord"));
        root.setTitle(TRANS("Tonic")); steps.setTitle(TRANS("Intervals in semitones"));
        preset.setTitle(TRANS("Preset")); preset.setTextWhenNothingSelected(TRANS("Preset"));
        for (auto* mode : SongBasicsPanel::scaleNames) preset.addItem(mode,preset.getNumItems()+1);
        preset.onChange = [this] {
            const int i=preset.getSelectedItemIndex();
            if (i<0) return;
            juce::StringArray pattern;
            for (int n : SongBasicsPanel::scaleSteps[i]) pattern.add(juce::String(n));
            steps.setText(pattern.joinIntoString(" "),false);
            presetLabel=root.getText().trim()+" "+preset.getText();
            value.setText(presetLabel,false);
        };
        root.onTextChange=[this]{
            if(preset.getSelectedId() && value.getText()==presetLabel) {
                presetLabel=root.getText().trim()+" "+preset.getText();
                value.setText(presetLabel,false);
            }
        };
        sections.onChange=[this]{ choose(sections,sectionTicks); };
        chords.onChange=[this]{ chordOnly.setToggleState(true,juce::dontSendNotification); choose(chords,chordTicks); };
        apply.onClick=[this]{ save(); };
        value.onReturnKey=apply.onClick;
        root.setTextToShowWhenEmpty(TRANS("Tonic"),juce::Colours::lightgrey);
        steps.setTextToShowWhenEmpty(TRANS("Intervals in semitones"),juce::Colours::lightgrey);
    }
    void bind(const juce::var& score,Lane selection,Tick tick,const ostfstudio::OstfpPreview& project,bool writable) {
        using namespace ostfstudio;
        const auto songEnd = project.durationTicks;
        lane=selection;
        const auto section=globalEventAt(score,Lane::section,tick), chord=globalEventAt(score,Lane::chord,tick);
        const auto span=[](const juce::var& item){ return juce::Range<Tick>::withStartAndLength(Tick(item["start"]),Tick(item["duration"])); };
        auto location=[&](Tick t){return juce::String(project.measureNumber(t))+"  ·  ";};
        auto fill=[&](juce::ComboBox& box,std::vector<Tick>& ticks,juce::var entries,const juce::var& current,bool filter) {
            box.clear(juce::dontSendNotification); ticks.clear();
            if (auto* list=entries.getArray()) for (const auto& item:*list) {
                const Tick start=item["start"];
                if (filter && section.isObject() && !span(section).intersects(span(item))) continue;
                ticks.push_back(filter && section.isObject()?std::max(start,span(section).getStart()):start);
                box.addItem(location(start)+item[filter?"label":"name"].toString(),int(ticks.size()));
                if (item["id"]==current["id"]) box.setSelectedId(int(ticks.size()),juce::dontSendNotification);
            }
            box.setTextWhenNothingSelected(box.getTitle());
        };
        fill(sections,sectionTicks,score["timeline"]["sections"],section,false);
        fill(chords,chordTicks,score["harmony"]["chords"],chord,true);
        rowTicks=chordTicks;
        rowNames.clear();
        for (int i=0;i<chords.getNumItems();++i) rowNames.add(chords.getItemText(i));
        int currentRow=chords.getSelectedItemIndex();
        canEditVoices = writable && lane == Lane::chord;
        drag.reset();
        hits.clear();
        voicings.clear();
        if (lane == Lane::chord) {
            const auto entries = score["harmony"]["chords"];
            if (auto* list = entries.getArray()) for (const auto& item : *list) {
                auto interval = span(item);
                if (section.isObject() && !interval.intersects(span(section))) continue;
                if (interval.isEmpty()) continue;
                VoiceColumn column {interval, item["label"].toString(), {}, interval.contains(tick), item,
                                    TheoryGuide::chordToneMask(item)};
                const auto pitches = item["voicing"]["pitches"];
                if (auto* values = pitches.getArray()) for (const auto& pitch : *values)
                    if (juce::isPositiveAndBelow(int(pitch), 128)) column.keys.push_back(int(pitch));
                voicings.push_back(std::move(column));
            }
        }
        repaint();
        if (lane==Lane::scale) {
            rowNames.clear(); rowTicks.clear(); currentRow=-1;
            const auto whole=section.isObject()?span(section):juce::Range<Tick>{0,songEnd};
            std::vector<Tick> edges{whole.getStart(),whole.getEnd()};
            const auto scales=score["harmony"]["scales"];
            if (const auto* list=scales.getArray()) for (const auto& s:*list) {
                if(s.hasProperty("targets")) continue;
                const auto region=whole.getIntersectionWith(span(s));
                if (!region.isEmpty()) { edges.push_back(region.getStart()); edges.push_back(region.getEnd()); }
            }
            std::sort(edges.begin(),edges.end());
            for (size_t i=1;i<edges.size();++i) {
                const auto at=edges[i-1];
                if (edges[i]==at) continue;
                const auto s=globalEventAt(score,Lane::scale,at);
                const auto scale=s.isObject()?s:score["song"]["scale"];
                if(at<=tick && tick<edges[i]) currentRow=int(rowTicks.size());
                rowTicks.push_back(at);
                rowNames.add(location(at)+(scale.isObject()?scale.getProperty("label",scale["id"]).toString():TRANS("No scale assigned")));
            }
        }
        {
            juce::ScopedValueSetter<bool> updating(binding,true);
            progression.updateContent();
            progression.selectRow(currentRow);
        }
        original=globalEventAt(score,lane,tick);
        draft=original.clone();
        auto range = project.measureRange(tick);
        if (section.isObject()) range=range.getIntersectionWith(span(section));
        if (lane==Lane::scale && chord.isObject()) range=span(chord).getIntersectionWith({0,songEnd});
        if (original.isVoid()) {
            draft=new juce::DynamicObject();
            if (lane==Lane::key) {
                draft.getDynamicObject()->setProperty("key",score["song"]["key"].isObject()?score["song"]["key"].clone():juce::var(new juce::DynamicObject()));
                draft.getDynamicObject()->setProperty("id","key-"+juce::Uuid().toString());
                draft.getDynamicObject()->setProperty("at",range.getStart());
            } else if (globalSource(lane).span) {
                if (lane==Lane::scale) {
                    range=sharedScaleGap(score,tick,range);
                    if (score["song"]["scale"].isObject()) draft=score["song"]["scale"].clone();
                } else {
                    const auto src=globalSource(lane);
                    auto entries=score[src.group][src.events];
                    if (auto* list=entries.getArray()) for(const auto& item:*list) {
                        const auto other=span(item);
                        if(other.getEnd()<=tick) range.setStart(std::max(range.getStart(),other.getEnd()));
                        if(other.getStart()>tick) range.setEnd(std::min(range.getEnd(),other.getStart()));
                    }
                }
                draft.getDynamicObject()->setProperty("id","event-"+juce::Uuid().toString());
                draft.getDynamicObject()->setProperty("start",range.getStart());
                draft.getDynamicObject()->setProperty("duration",range.getLength());
            }
        }
        const bool scale=lane==Lane::scale, key=lane==Lane::key;
        chordRange=chord.isObject() && original.isObject()?span(chord).getIntersectionWith(span(original)):juce::Range<Tick>{};
        chordOnly.setVisible(scale && !chordRange.isEmpty() && chordRange!=span(original));
        const auto name=juce::translate(scale?"Scale":key?"Key":lane==Lane::meter?"Meter":lane==Lane::section?"Section":"Chord");
        const auto start=Tick(draft[globalSource(lane).span?"start":"at"]);
        auto barLabel=juce::String(project.measureNumber(start));
        if (globalSource(lane).span && Tick(draft["duration"])>0) {
            const auto last=project.measureNumber(start+Tick(draft["duration"])-1);
            if(last>project.measureNumber(start))barLabel+=" - "+juce::String(last);
        }
        title.setText(name+"    "+TRANS("Bar")+" "+barLabel,juce::dontSendNotification);
        value.setTitle(name); value.setTextToShowWhenEmpty(name,juce::Colours::lightgrey);
        auto keyEvent=globalEventAt(score,Lane::key,tick);
        auto activeKey=keyEvent.isObject()?keyEvent["key"]:score["song"]["key"];
        auto tonic=key?draft["key"]["tonic"]:draft["tonic"];
        if (!tonic.isObject()) tonic=activeKey["tonic"];
        root.setText(tonic.isObject()?pitchText(tonic):"C",false);
        root.setVisible(scale||key); preset.setVisible(scale); steps.setVisible(scale);
        preset.setSelectedId(0,juce::dontSendNotification);
        value.setText(key?draft["key"]["mode"].toString():lane==Lane::meter?
            draft["numerator"].toString()+"/"+draft["denominator"].toString():draft[lane==Lane::section?"name":"label"].toString(),false);
        for (auto* box : {&chordRoot,&chordQuality,&chordBass}) box->setVisible(lane==Lane::chord);
        if (lane==Lane::chord) {
            const auto rootName=pitchText(draft["root"]);
            auto label=value.getText().upToFirstOccurrenceOf("/",false,false);
            const auto quality=label.substring(rootName.length());
            chordRoot.setText(rootName,juce::dontSendNotification);
            chordQuality.setText(quality.isEmpty() || quality=="maj" ? "major" : quality=="min" ? "m" : quality,juce::dontSendNotification);
            if (draft["bass"].isObject()) chordBass.setText(pitchText(draft["bass"]),juce::dontSendNotification);
            else chordBass.setSelectedId(1,juce::dontSendNotification);
        }
        steps.setText(intervalsText(draft),false); message.setText({},juce::dontSendNotification);
        apply.setEnabled(writable && tick>=0 && tick<songEnd && (original.isObject() || key || (!range.isEmpty() && globalSource(lane).span)));
        resized();
    }
    void resized() override {
        auto area=getLocalBounds().reduced(10,4);
        auto nav=area.removeFromTop(30); title.setBounds(nav.removeFromLeft(std::min(150,nav.getWidth()/3)));
        sections.setBounds(nav.removeFromLeft(std::min(260,nav.getWidth()/2)).reduced(2)); chords.setBounds(nav.removeFromLeft(std::min(260,nav.getWidth())).reduced(2));
        auto row=area.removeFromTop(34); apply.setBounds(row.removeFromRight(std::min(100,row.getWidth()/6)).reduced(2));
        if(chordOnly.isVisible()) chordOnly.setBounds(row.removeFromRight(std::min(146,row.getWidth()/4)).reduced(2));
        if(chordRoot.isVisible()) for (auto* box : {&chordRoot,&chordQuality,&chordBass})
            box->setBounds(row.removeFromLeft(std::min(112,row.getWidth()/3)).reduced(2));
        if(root.isVisible()) root.setBounds(row.removeFromLeft(std::min(72,row.getWidth()/5)).reduced(2));
        if(preset.isVisible()) preset.setBounds(row.removeFromLeft(std::min(140,row.getWidth()/4)).reduced(2));
        value.setBounds(row.removeFromLeft(std::min(270,steps.isVisible()?row.getWidth()/2:row.getWidth())).reduced(2));
        if(steps.isVisible()) steps.setBounds(row.removeFromLeft(std::min(240,row.getWidth())).reduced(2));
        message.setBounds(area.removeFromBottom(24));
        hits.clear();
        roll = {};
        if (lane == Lane::chord) {
            progression.setBounds(area.removeFromLeft(std::min(270,area.getWidth()/4)).reduced(2));
            roll = area.reduced(3,2);
        } else progression.setBounds(area.reduced(2));
    }
    void mouseDown(const juce::MouseEvent& e) override {
        if (!canEditVoices || !e.mods.isLeftButtonDown()) return;
        for (auto hit : hits) if (hit.box.contains(e.getPosition())) {
            const auto& col = voicings[hit.column];
            if (!col.selected && navigate) {
                const auto at = col.span.getStart();
                navigate(at);
            }
            if (hit.column >= voicings.size() || !voicings[hit.column].selected) return;
            hit.velocity |= e.mods.isCommandDown();
            const auto& current = voicings[hit.column];
            hit.start = hit.velocity ? current.velocity(hit.voice) : current.keys[hit.voice];
            hit.value = hit.start;
            drag = hit;
            repaint();
            return;
        }
    }
    void mouseDrag(const juce::MouseEvent& e) override {
        if (!drag) return;
        auto& d = *drag;
        const int delta = juce::roundToInt(float(e.getDistanceFromDragStartY()) / d.pixels);
        d.value = std::clamp(d.start-delta, d.velocity ? 1 : 0, 127);
        repaint();
    }
    void mouseUp(const juce::MouseEvent&) override {
        if (!drag) return;
        const auto d = *drag;
        drag.reset();
        repaint();
        if (!canEditVoices || !commit || d.value == d.start) return;
        const auto& col = voicings[d.column];
        auto copy = col.event.clone();
        auto voicing = copy["voicing"];
        if (d.velocity) {
            auto values = voicing["velocities"];
            juce::Array<juce::var> updated;
            for (int i=0; i<int(col.keys.size()); ++i)
                updated.add(i == int(d.voice) ? juce::var(d.value) : values.isArray() && i<values.size() ? values[i] : juce::var{});
            voicing.getDynamicObject()->setProperty("velocities", updated);
        } else {
            voicing["pitches"].getArray()->set(int(d.voice), d.value);
        }
        commit({col.event}, {copy});
    }
    void paint(juce::Graphics& g) override {
        hits.clear();
        if (roll.isEmpty() || lane != Lane::chord) return;
        auto area = roll;
        g.setColour(juce::Colour(0xff17232e));
        g.fillRect(area);
        g.setColour(juce::Colour(0xff73dfcc));
        auto titleText = TRANS("Chord Voicings") + "   /   " + TRANS("Chord fit");
        if (drag) titleText += "    " + (drag->velocity ? TRANS("Velocity") + " " + juce::String(drag->value)
                                                        : juce::MidiMessage::getMidiNoteName(drag->value,true,true,3));
        g.drawText(titleText,
                   area.removeFromTop(22).reduced(5,0), juce::Justification::centredLeft);
        if (area.getHeight() < 48 || voicings.empty()) return;
        const int selected = std::max(0, chords.getSelectedItemIndex());
        const int count = std::min(int(voicings.size()), std::max(1, area.getWidth()/110));
        const int first = juce::jlimit(0, int(voicings.size())-count, selected-count/2);
        const auto begin = voicings[size_t(first)].span.getStart();
        const auto end = voicings[size_t(first+count-1)].span.getEnd();
        if (end <= begin) return;
        int low = 128, high = -1;
        for (int i=first; i<first+count; ++i) for (int key : voicings[size_t(i)].keys) {
            low = std::min(low,key);
            high = std::max(high,key);
        }
        if (high < 0) { low = 48; high = 71; }
        low = std::max(0,low-2);
        high = std::min(127,high+2);
        auto velocityRow = area.removeFromBottom(std::min(86,area.getHeight()/3));
        auto velocityTitle = velocityRow.removeFromLeft(46);
        g.setFont(10.f);
        g.drawFittedText(TRANS("Velocity"),velocityTitle,juce::Justification::centred,2);
        g.setColour(juce::Colour(0xff111c24));
        g.fillRect(velocityRow);
        auto keyboard = area.removeFromLeft(46);
        auto header = area.removeFromTop(20);
        const float step = float(area.getHeight()) / float(high-low+1);
        auto y = [&](int k) { return float(area.getY()) + step * float(high-k); };
        auto x = [&](Tick t) { return area.getX()+juce::roundToInt(area.getWidth()*double(t-begin)/double(end-begin)); };
        g.setFont(11.f);
        for (int k=low; k<=high; ++k) {
            const bool black = juce::MidiMessage::isMidiNoteBlack(k);
            g.setColour(juce::Colour(black ? 0xff18212a : 0xff23323e));
            g.fillRect(float(area.getX()), y(k), float(area.getWidth()), step);
            g.setColour(juce::Colour(black ? 0xff10181f : 0xffc8d5d9));
            g.fillRect(float(keyboard.getX()), y(k), black ? 32.f : 45.f, std::max(.5f,step-.5f));
            if ((step >= 12 || k%12 == 0) && step >= 1) {
                g.setColour(black ? juce::Colours::white : juce::Colours::black);
                g.drawText(juce::MidiMessage::getMidiNoteName(k,true,true,3), keyboard.getX()+2,
                           juce::roundToInt(y(k)+step*.5f)-6, 29,12,juce::Justification::centredLeft);
            }
        }
        for (int i=first; i<first+count; ++i) {
            const auto& col = voicings[size_t(i)];
            const int left = x(col.span.getStart()), width = x(col.span.getEnd())-left;
            if (width < 1) continue;
            g.setColour(juce::Colour(col.selected ? 0xff33665f : 0xff53476a));
            g.fillRect(left,header.getY(),width,header.getHeight());
            g.setColour(juce::Colours::white);
            auto caption = header.withX(left).withWidth(width).reduced(3,1);
            ostfstudio::TheoryGuide::Fit fit;
            for (size_t v=0; v<col.keys.size(); ++v) {
                const bool editing = drag && drag->column == size_t(i) && drag->voice == v;
                const int pitch = editing && !drag->velocity ? drag->value : col.keys[v];
                if (col.mask) fit.add(ostfstudio::TheoryGuide::contains(col.mask,pitch), col.span.getLength());
            }
            if (width >= 72 && fit.percent() >= 0) {
                auto badge = caption.removeFromRight(40);
                g.setColour(ostfstudio::fitColour(fit.percent()));
                g.fillRoundedRectangle(badge.toFloat(),3.f);
                g.setColour(juce::Colour(0xff102131));
                g.drawText(juce::String(fit.percent())+"%",badge,juce::Justification::centred);
            }
            g.setColour(juce::Colours::white);
            if (width>8) g.drawText(col.label,caption,juce::Justification::centredLeft);
            g.setColour(juce::Colour(0xff435765));
            g.drawVerticalLine(left,float(area.getY()),float(area.getBottom()));
            g.setColour(juce::Colour(col.selected ? 0xff78e3ca : 0xffb6aada));
            if (col.keys.empty()) g.drawText("-",left,area.getY(),width,area.getHeight(),juce::Justification::centred);
            for (size_t v=0; v<col.keys.size(); ++v) {
                const bool editing = drag && drag->column == size_t(i) && drag->voice == v;
                const int pitch = editing && !drag->velocity ? drag->value : col.keys[v];
                const int vel = editing && drag->velocity ? drag->value : col.velocity(v);
                const auto colour = editing ? juce::Colour(0xffffd079) :
                    col.mask && !ostfstudio::TheoryGuide::contains(col.mask,pitch) ? juce::Colour(0xfffa9499) :
                    juce::Colour(col.selected ? 0xff78e3ca : 0xffb6aada);
                const auto name = juce::MidiMessage::getMidiNoteName(pitch,true,true,3);
                juce::Rectangle<float> note(float(left)+.5f,y(pitch),float(std::max(1,width-1)),std::max(1.f,step-1.f));
                note = note.getIntersection(area.toFloat());
                g.setColour(colour);
                g.fillRoundedRectangle(note, std::min(2.f,step*.25f));
                if (note.getHeight() >= 11 && width>36) {
                    g.setColour(juce::Colour(0xff102131));
                    g.drawText(name,note.reduced(4,0),juce::Justification::centredLeft);
                }
                const auto n = int(col.keys.size());
                const int a = left+width*int(v)/n, b = left+width*int(v+1)/n;
                auto laneBox = velocityRow.withX(a).withWidth(b-a);
                auto bar = laneBox;
                g.setColour(colour);
                if (bar.getHeight()>32 && bar.getWidth()>18)
                    g.drawText(juce::String(vel),bar.removeFromTop(14),juce::Justification::centred);
                const int h = std::max(1,bar.getHeight()-5);
                const int tip = bar.getBottom()-2-juce::roundToInt(float(vel)*h/127.f);
                g.fillRect(bar.getCentreX()-1,tip,2,bar.getBottom()-tip);
                g.fillEllipse(float(bar.getCentreX()-3),float(tip-3),6.f,6.f);
                hits.push_back({note.toNearestInt(),size_t(i),v,false,step});
                hits.push_back({laneBox,size_t(i),v,true,float(h)/127.f});
            }
        }
    }
private:
    int getNumRows() override { return rowNames.size(); }
    void paintListBoxItem(int index,juce::Graphics& g,int w,int h,bool selected) override {
        if(!juce::isPositiveAndBelow(index,getNumRows())) return;
        g.fillAll(selected?juce::Colour(0xff365867):juce::Colour(index%2?0xff202d37:0xff1a2833));
        g.setColour(juce::Colours::white);
        g.drawText(rowNames[index],10,0,w-20,h,juce::Justification::centredLeft,true);
    }
    void selectedRowsChanged(int row) override {
        if(binding || !juce::isPositiveAndBelow(row,int(rowTicks.size()))) return;
        chordOnly.setToggleState(false,juce::dontSendNotification);
        if(navigate) navigate(rowTicks[size_t(row)]);
    }
    void choose(juce::ComboBox& box,const std::vector<Tick>& ticks) {
        const int i=box.getSelectedItemIndex();
        if(navigate && juce::isPositiveAndBelow(i,int(ticks.size()))) navigate(ticks[size_t(i)]);
    }
    void save() {
        using namespace ostfstudio;
        if(!apply.isEnabled() || !commit) return;
        auto copy=draft.clone();
        auto* obj=copy.getDynamicObject();
        const auto text=value.getText().trim();
        const auto invalid=[this]{message.setText(TRANS("Enter a valid musical value."),juce::dontSendNotification);};
        if(lane==Lane::section) obj->setProperty("name",text);
        if(lane==Lane::chord) {
            if(auto result=editChordSymbol(copy,text);result.failed()){message.setText(juce::translate(result.getErrorMessage()),juce::dontSendNotification);return;}
        }
        if(lane==Lane::meter) {
            auto parts=juce::StringArray::fromTokens(text,"/","");
            if(parts.size()!=2 || parts[0].isEmpty() || parts[1].isEmpty() || !parts[0].containsOnly("0123456789") || !parts[1].containsOnly("0123456789")){invalid();return;}
            obj->setProperty("numerator",parts[0].getIntValue());obj->setProperty("denominator",parts[1].getIntValue());
        }
        if(lane==Lane::key || lane==Lane::scale) {
            const auto tonic=parseSpelling(root.getText());
            if(tonic.isVoid() || text.isEmpty()){invalid();return;}
            if(lane==Lane::key) {
                auto* key=copy["key"].getDynamicObject();
                key->removeProperty("label");key->setProperty("state","tonal");key->setProperty("tonic",tonic);key->setProperty("mode",text);
            } else {
                juce::Array<juce::var> intervals;
                for(const auto& part:juce::StringArray::fromTokens(steps.getText()," ,","")) {
                    if(part.isEmpty())continue;
                    if(!part.containsOnly("0123456789")){invalid();return;}
                    const int pitch=part.getIntValue();
                    if(pitch<0 || pitch>11 || (intervals.isEmpty()?pitch!=0:pitch<=int(intervals.getLast()))){invalid();return;}
                    intervals.add(pitch);
                }
                if(intervals.isEmpty()){invalid();return;}
                obj->setProperty("tonic",tonic);obj->setProperty("label",text);obj->setProperty("intervals",intervals);
            }
        }
        juce::Array<juce::var> remove;
        if(original.isObject()) remove.add(original);
        juce::Array<juce::var> insert;
        if(lane==Lane::scale && chordOnly.isVisible() && chordOnly.getToggleState()) {
            const Tick start=original["start"], end=start+Tick(original["duration"]);
            auto append=[&](const juce::var& source,Tick a,Tick b) {
                if(b<=a)return;
                auto piece=source.clone();
                auto* fields=piece.getDynamicObject();
                if(!insert.isEmpty())fields->setProperty("id","scale-"+juce::Uuid().toString());
                fields->setProperty("start",a);fields->setProperty("duration",b-a);insert.add(piece);
            };
            append(original,start,chordRange.getStart());
            append(copy,chordRange.getStart(),chordRange.getEnd());
            append(original,chordRange.getEnd(),end);
        } else insert.add(copy);
        commit(std::move(remove),std::move(insert));
    }
    Lane lane=Lane::none;
    juce::var original,draft;
    std::vector<Tick> sectionTicks,chordTicks;
    juce::Range<Tick> chordRange;
    struct VoiceColumn {
        juce::Range<Tick> span;
        juce::String label;
        std::vector<int> keys;
        bool selected;
        juce::var event;
        int mask;
        int velocity(size_t index) const {
            const auto values = event["voicing"]["velocities"];
            return values.isArray() && int(index)<values.size() && (values[int(index)].isInt() || values[int(index)].isInt64())
                ? int(values[int(index)]) : 96;
        }
    };
    struct Hit {
        juce::Rectangle<int> box;
        size_t column, voice;
        bool velocity;
        float pixels;
        int start=0, value=0;
    };
    bool canEditVoices = false;
    std::vector<Hit> hits;
    std::optional<Hit> drag;
    std::vector<VoiceColumn> voicings;
    juce::Rectangle<int> roll;
    std::vector<Tick> rowTicks;
    juce::StringArray rowNames;
    juce::ComboBox chordRoot,chordQuality,chordBass;
    juce::String presetLabel;
    bool binding=false;
    juce::Label title,message;
    juce::ComboBox sections,chords,preset;
    juce::TextEditor root,value,steps;
    juce::TextButton apply;
    juce::ToggleButton chordOnly;
    juce::ListBox progression{"",this};
};
