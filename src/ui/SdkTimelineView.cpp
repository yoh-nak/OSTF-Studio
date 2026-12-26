#include "ui/SdkTimelineView.h"
#include "ui/SdkProjectHistory.h"
#include "ostf/ostfp_manifest_json.hpp"
#include <algorithm>
#include <map>
#include <set>
#include <tuple>

namespace ostfstudio {
namespace {
juce::String displayText(const std::string& s) {
    return juce::String::fromUTF8(s.c_str()).replaceCharacters("\r\n\t", "   ");
}

struct EventRow {
    const ostf::OstfClipOverview& clip;
    const ostf::OstfNoteOverview* note;

    std::uint64_t start() const { return note ? note->startTick : clip.startTick; }
    std::uint64_t end() const { return start() + (note ? note->durationTicks : clip.durationTicks); }
    bool enabled() const { return clip.enabled && (!note || note->enabled); }
    juce::String name() const {
        if (!note) return TRANS("Clip") + "  " + displayText(clip.name && !clip.name->empty() ? *clip.name : clip.id);
        if (note->pitch) return TRANS("MIDI note") + "  " + juce::String(int(*note->pitch));
        return TRANS("Sound slot") + "  " + displayText(note->soundSlotId.value_or(""));
    }
};

struct ClipOwner {
    juce::String group, take, comp;
    juce::StringArray clips;
};

struct VelocityRange {
    juce::String kind, id;
    std::uint64_t start, end;
};

class Timeline final : public juce::Component, private juce::ListBoxModel, private juce::Timer {
public:
    Timeline(std::shared_ptr<const ostf::OstfScoreOverview> s, juce::var groups, std::shared_ptr<SdkCopyEdits> pending,
             SdkCopyTool tool, std::function<void(size_t, size_t)> save, juce::var voices, bool packaged, SdkRangeReader reader,
             std::function<void()> onEdit, SdkFrameReader readFrames)
        : score(std::move(s)), takeGroups(std::move(groups)), edits(std::move(pending)), propose(std::move(tool)),
          saveClip(std::move(save)), changed(std::move(onEdit)), readExactFrames(std::move(readFrames)) {
        for (auto* box : {&tracks, &clips, &rate, &velocityTarget}) addAndMakeVisible(*box);
        velocityTarget.setName(TRANS("Velocity target"));
        velocityTarget.setComponentID("velocityTarget");
        velocityTarget.addItem(TRANS("Selected note"), 1);
        const auto addTarget = [this](const juce::String& kind, const juce::String& label, const juce::String& id,
                                      std::uint64_t start, std::uint64_t duration) {
            constexpr std::uint64_t maxSafeTick = (std::uint64_t{1} << 53) - 1;
            if (id.isEmpty() || duration == 0 || start > maxSafeTick || duration > maxSafeTick - start) return;
            ranges.push_back({kind, id, start, start + duration});
            velocityTarget.addItem((kind == "section" ? TRANS("Section") : TRANS("Chord")) + "  " + label
                + "   [" + juce::String(start) + "]", int(ranges.size()) + 1);
        };
        for (const auto& section : score->timeline.sections)
            if (section.id.find('\0') == std::string::npos)
                addTarget("section", displayText(section.name.empty() ? section.id : section.name), juce::String(section.id),
                          section.startTick, section.durationTicks);
        for (const auto& chord : score->chords)
            if (chord.id.find('\0') == std::string::npos)
                addTarget("chord", displayText(chord.label.value_or(chord.id)), juce::String(chord.id),
                          chord.startTick, chord.durationTicks);
        velocityTarget.setSelectedId(1, juce::dontSendNotification);
        velocityTarget.onChange = [this] {
            const bool bulk = selectedRange() != nullptr;
            velocity.setRange(bulk ? -126 : 1, bulk ? 126 : 127, 1);
            velocity.setName(bulk ? TRANS("Velocity offset") : TRANS("Velocity"));
            if (bulk) velocity.setValue(8, juce::dontSendNotification);
            updateRows();
        };
        addChildComponent(owners);
        owners.setName(TRANS("Take or comp output"));
        owners.setComponentID("owners");
        owners.onChange = [this] { updateClips(false); };
        for (auto* label : {&axis, &details, &frames, &empty}) addAndMakeVisible(*label);
        tracks.setName(TRANS("Track"));
        clips.setName(TRANS("Clip"));
        clips.setComponentID("clips");
        rate.setComponentID("rate");
        frames.setComponentID("frames");
        list.setComponentID("events");
        rate.setName(TRANS("Sample rate"));
        tracks.setTextWhenNothingSelected(TRANS("No tracks"));
        for (const auto& track : score->tracks)
            tracks.addItem(displayText(track.name.empty() ? track.id : track.name), tracks.getNumItems() + 1);
        for (const int hz : {44100, 48000, 88200, 96000, 192000})
            rate.addItem(juce::String(hz) + " Hz", hz);
        rate.setSelectedId(48000, juce::dontSendNotification);
        rate.onChange = [this] { updateSelection(); };
        if (reader) {
            addAndMakeVisible(inspectRange);
            inspectRange.setComponentID("inspectRange");
            inspectRange.setButtonText(TRANS("Inspect range..."));
            inspectRange.onClick = [this, voices, packaged, reader] { openRange(voices, packaged, reader); };
        }
        tracks.onChange = [this] { updateClips(); };
        clips.onChange = [this] { updateRows(); };
        addAndMakeVisible(copyClip);
        copyClip.setButtonText(TRANS("Save editable clip..."));
        copyClip.setComponentID("saveEditableClip");
        copyClip.setTooltip(TRANS("Select one saved clip to copy its pitched notes and MIDI events into an editable score."));
        copyClip.onClick = [this] {
            if (copyClip.isEnabled()) saveClip(size_t(tracks.getSelectedItemIndex()), size_t(clips.getSelectedId() - 2));
        };
        list.setModel(this);
        list.setName(TRANS("Clip and note timeline"));
        list.setRowHeight(26);
        list.setMultipleSelectionEnabled(false);
        addAndMakeVisible(list);
        velocity.setRange(1, 127, 1);
        velocity.setTextBoxStyle(juce::Slider::TextBoxRight, false, 42, 24);
        velocity.setName(TRANS("Velocity"));
        velocity.setComponentID("velocity");
        setVelocity.setButtonText(TRANS("Set note velocity"));
        setVelocity.setComponentID("setVelocity");
        resetVelocity.setButtonText(TRANS("Restore note velocity"));
        resetVelocity.setComponentID("resetVelocity");
        for (juce::Component* c : std::initializer_list<juce::Component*>{&velocity, &setVelocity, &resetVelocity})
            addAndMakeVisible(c);
        setVelocity.onClick = [this] { if (selectedRange()) editRange(false); else editVelocity(false); };
        resetVelocity.onClick = [this] { if (selectedRange()) editRange(true); else editVelocity(true); };
        for (auto* button : {&split, &scales, &clearTools}) addAndMakeVisible(*button);
        split.setButtonText(TRANS("Preview note split..."));
        scales.setButtonText(TRANS("Suggest scales for this clip..."));
        clearTools.setButtonText(TRANS("Clear tool proposals"));
        split.setComponentID("previewSplit");
        scales.setComponentID("previewScales");
        clearTools.setComponentID("clearProposals");
        split.onClick = [this] { previewTool(SdkCopyProposal::split); };
        scales.onClick = [this] { previewTool(SdkCopyProposal::scales); };
        clearTools.onClick = [this] { edits->proposals.clear(); updateSelection(); changed(); };
        empty.setJustificationType(juce::Justification::centred);
        if (!score->tracks.empty()) tracks.setSelectedItemIndex(0, juce::dontSendNotification);
        updateClips();
        setSize(720, 420);
    }

    ~Timeline() override { stopTimer(); list.setModel(nullptr); }
    void paint(juce::Graphics& g) override { g.fillAll(juce::Colour(0xff222c34)); }
    void resized() override {
        auto area = getLocalBounds().reduced(12);
        auto controls = area.removeFromTop(30);
        rate.setBounds(controls.removeFromRight(108).reduced(2, 0));
        tracks.setBounds(controls.removeFromLeft(controls.getWidth() / 2).reduced(2, 0));
        clips.setBounds(controls.reduced(2, 0));
        auto targets = area.removeFromTop(28);
        copyClip.setBounds(targets.removeFromRight(150).reduced(2, 1));
        if (owners.isVisible()) owners.setBounds(targets.removeFromLeft(targets.getWidth() / 2).reduced(2, 1));
        velocityTarget.setBounds(targets.reduced(2, 1));
        auto tools = area.removeFromBottom(28);
        const int w = tools.getWidth() / 3;
        split.setBounds(tools.removeFromLeft(w).reduced(2, 1));
        scales.setBounds(tools.removeFromLeft(w).reduced(2, 1));
        clearTools.setBounds(tools.reduced(2, 1));
        auto edit = area.removeFromBottom(28);
        resetVelocity.setBounds(edit.removeFromRight(140).reduced(2, 0));
        setVelocity.setBounds(edit.removeFromRight(130).reduced(2, 0));
        velocity.setBounds(edit);
        frames.setBounds(area.removeFromBottom(24));
        details.setBounds(area.removeFromBottom(24));
        auto clock = area.removeFromTop(26);
        if (inspectRange.isVisible()) inspectRange.setBounds(clock.removeFromRight(140).reduced(2, 1));
        axis.setBounds(clock);
        list.setBounds(area);
        empty.setBounds(area);
    }

private:
    void openRange(const juce::var& voices, bool packaged, SdkRangeReader reader) {
        using Window = juce::Component::SafePointer<juce::AlertWindow>;
        SdkRangeQuery base;
        base.rate = rate.getSelectedId();
        base.start = 0;
        base.end = juce::int64(score->timeline.durationTicks.value_or(score->ppq));
        const auto* track = selectedTrack();
        if (track && track->id.find('\0') == std::string::npos) base.track = juce::String(track->id);
        if (juce::isPositiveAndBelow(list.getSelectedRow(), getNumRows())) {
            const auto& row = rows[size_t(list.getSelectedRow())];
            if (row.clip.id.find('\0') == std::string::npos) base.clip = juce::String(row.clip.id);
            base.start = juce::int64(row.start());
            base.end = juce::int64(row.end());
        }
        if (const auto* range = selectedRange()) {
            base.start = juce::int64(range->start);
            base.end = juce::int64(range->end);
        }
        juce::StringArray labels;
        std::vector<SdkRangeQuery> options;
        const auto add = [&](juce::String kind, juce::String label) {
            labels.add(label);
            options.push_back(base);
            options.back().kind = kind;
        };
        if (score->version == "6.0.0" && base.track.isNotEmpty()) {
            if (base.clip.isNotEmpty()) {
                add("notes", TRANS("Notes") + " / " + base.clip);
                add("midi", TRANS("MIDI events") + " / " + base.clip);
                if (const auto* rowsForVoices = voices.getArray()) for (const auto& voice : *rowsForVoices) {
                    if (voice["trackId"].toString() != base.track || voice["id"].toString().isEmpty()) continue;
                    add("phonemes", TRANS("Phonemes") + " / " + voice["id"].toString() + " / " + base.clip);
                    options.back().voice = voice["id"].toString();
                }
            }
            add("lyrics", TRANS("Lyrics") + " / " + base.track);
        }
        add("frames", TRANS("Sample frames") + " / " + juce::String(base.rate) + " Hz");
        add("sourceFrame", TRANS("Frame from score start") + " / " + juce::String(base.rate) + " Hz");
        for (const auto& plan : score->performancePlans) {
            if (plan.id.find('\0') != std::string::npos) continue;
            add("route", TRANS("Performance plan") + " / " + displayText(plan.id));
            options.back().plan = juce::String(plan.id);
            if (packaged) {
                add("planFrame", TRANS("Frame from plan start") + " / " + displayText(plan.id) + " / " + juce::String(base.rate) + " Hz");
                options.back().plan = juce::String(plan.id);
            }
            if (score->version == "6.0.0") {
                add("performance", TRANS("Performance plan") + " / " + displayText(plan.id) + " / " + TRANS("Notes"));
                options.back().plan = juce::String(plan.id);
            }
        }
        Window form(new juce::AlertWindow(TRANS("Inspect saved range"), TRANS("Use source ticks except for performance plans."),
                                          juce::MessageBoxIconType::NoIcon, this));
        form->addComboBox("kind", labels, TRANS("Saved events"));
        form->getComboBoxComponent("kind")->setSelectedItemIndex(0, juce::dontSendNotification);
        form->addTextEditor("start", juce::String(base.start), TRANS("Start tick"));
        form->addTextEditor("end", juce::String(base.end), TRANS("End tick (exclusive)"));
        form->addTextEditor("frame", "0", TRANS("Audio frame"));
        form->getTextEditor("frame")->setEnabled(false);
        if (packaged) {
            form->addTextEditor("region", {}, TRANS("Audio region ID (optional for frame lookup)"));
            form->getTextEditor("region")->setEnabled(false);
        }
        juce::Array<int> frameItems;
        for (int i = 0; i < labels.size(); ++i)
            if (options[size_t(i)].isFramePoint()) frameItems.add(i);
        form->getComboBoxComponent("kind")->onChange = [form, frameItems] {
            if (!form) return;
            const bool point = frameItems.contains(form->getComboBoxComponent("kind")->getSelectedItemIndex());
            form->getTextEditor("start")->setEnabled(!point);
            form->getTextEditor("end")->setEnabled(!point);
            form->getTextEditor("frame")->setEnabled(point);
            if (auto* region = form->getTextEditor("region")) region->setEnabled(point);
            form->setMessage(point ? TRANS("Enter a non-negative audio frame.") : TRANS("Use source ticks except for performance plans."));
        };
        const auto submit = TRANS("Inspect");
        form->addButton(submit, 1, juce::KeyPress(juce::KeyPress::returnKey));
        form->addButton(TRANS("Close"), 0, juce::KeyPress(juce::KeyPress::escapeKey));
        form->getButton(submit)->onClick = [form, reader, submit, labels, options = std::move(options)] {
            if (!form) return;
            const auto index = form->getComboBoxComponent("kind")->getSelectedItemIndex();
            if (!juce::isPositiveAndBelow(index, int(options.size()))) return;
            auto query = options[size_t(index)];
            const auto tick = [form](const char* field) -> juce::int64 {
                const auto text = form->getTextEditorContents(field).trim();
                return text.isNotEmpty() && text.length() <= 16 && text.containsOnly("0123456789") ? text.getLargeIntValue() : -1;
            };
            query.start = tick("start");
            query.end = tick("end");
            query.frame = tick("frame");
            if (query.isFramePoint()) {
                form->setMessage(TRANS("Enter a non-negative audio frame."));
                if (query.frame < 0 || query.frame > 9007199254740991LL) return;
                if (auto* region = form->getTextEditor("region")) query.region = region->getText();
            } else if (query.start < 0 || query.end <= query.start || query.end > 9007199254740991LL) {
                form->setMessage(TRANS("Enter an increasing range of non-negative ticks."));
                return;
            } else form->setMessage(TRANS("Use source ticks except for performance plans."));
            form->getButton(submit)->setEnabled(false);
            reader(query, [form, submit, title = labels[index]](juce::String report) {
                if (!form) return;
                form->getButton(submit)->setEnabled(true);
                if (report.isEmpty()) return;
                auto* result = new juce::AlertWindow(title, {}, juce::MessageBoxIconType::NoIcon, form.getComponent());
                result->addTextBlock(report);
                result->addButton(TRANS("Close"), 0, juce::KeyPress(juce::KeyPress::escapeKey));
                result->enterModalState(true, nullptr, true);
            });
        };
        form->enterModalState(true, nullptr, true);
    }
    const VelocityRange* selectedRange() const {
        const int index = velocityTarget.getSelectedId() - 2;
        return juce::isPositiveAndBelow(index, int(ranges.size())) ? &ranges[size_t(index)] : nullptr;
    }
    const ostf::OstfTrackOverview* selectedTrack() const {
        const int i = tracks.getSelectedItemIndex();
        return juce::isPositiveAndBelow(i, int(score->tracks.size())) ? &score->tracks[size_t(i)] : nullptr;
    }
    const ClipOwner* owner() const {
        const int index = owners.getSelectedId() - 2;
        return juce::isPositiveAndBelow(index, int(ownerList.size())) ? &ownerList[size_t(index)] : nullptr;
    }
    void updateOwners(const ostf::OstfTrackOverview* track) {
        owners.clear(juce::dontSendNotification);
        ownerList.clear();
        owners.addItem(TRANS("All clips"), 1);
        if (track) if (const auto* groups = takeGroups.getArray()) for (const auto& group : *groups) {
            if (group["trackId"].toString().toStdString() != track->id) continue;
            for (bool comp : {false, true}) {
                if (auto* rows = group[comp ? "comps" : "takes"].getArray()) for (const auto& row : *rows) {
                    ClipOwner entry;
                    entry.group = group["id"].toString();
                    auto& id = comp ? entry.comp : entry.take;
                    id = row["id"].toString();
                    if (auto* ids = row[comp ? "outputClipIds" : "clipIds"].getArray())
                        for (const auto& clip : *ids) entry.clips.add(clip.toString());
                    if (entry.clips.isEmpty()) continue;
                    owners.addItem(entry.group + " / " + (comp ? TRANS("Comp output") : TRANS("Take")) + "  " + id, int(ownerList.size()) + 2);
                    ownerList.push_back(std::move(entry));
                }
            }
        }
        owners.setSelectedId(1, juce::dontSendNotification);
        owners.setVisible(!ownerList.empty());
    }
    void updateClips(bool refreshOwners = true) {
        clips.clear(juce::dontSendNotification);
        clips.addItem(TRANS("All clips"), 1);
        const auto* track = selectedTrack();
        if (refreshOwners) updateOwners(track);
        if (track) for (size_t i = 0; i < track->clips.size(); ++i) {
            const auto& clip = track->clips[i];
            if (!owner() || owner()->clips.contains(juce::String(clip.id)))
                clips.addItem(displayText(clip.name && !clip.name->empty() ? *clip.name : clip.id), int(i) + 2);
        }
        clips.setSelectedId(1, juce::dontSendNotification);
        clips.setEnabled(clips.getNumItems() > 1);
        updateRows();
        resized();
    }
    void updateRows() {
        list.deselectAllRows();
        rows.clear();
        rangeNotes.clear();
        needsOwner = false;
        const auto* range = selectedRange();
        const int selected = clips.getSelectedId() - 2; // "All clips" precedes the individual clips.
        firstTick = selected < 0 ? 0 : std::numeric_limits<std::uint64_t>::max();
        lastTick = selected < 0 ? score->timeline.durationTicks.value_or(0) : 0;
        if (const auto* track = selectedTrack()) {
            for (size_t i = 0; i < track->clips.size(); ++i) {
                if (selected >= 0 && i != size_t(selected)) continue;
                const auto& clip = track->clips[i];
                if (owner() && !owner()->clips.contains(juce::String(clip.id))) continue;
                bool showClip = !range;
                if (showClip) rows.push_back({clip, nullptr});
                for (const auto& note : clip.notes) {
                    if (range && (note.startTick < range->start || note.startTick >= range->end)) continue;
                    if (!showClip) {
                        rows.push_back({clip, nullptr});
                        showClip = true;
                    }
                    rows.push_back({clip, &note});
                    if (range) rangeNotes.emplace(clip.id, note.id);
                }
                if (range && showClip && !owner())
                    needsOwner |= std::any_of(ownerList.begin(), ownerList.end(), [&](const auto& o) {
                        return o.clips.contains(juce::String(clip.id));
                    });
            }
        }
        for (const auto& row : rows) {
            firstTick = std::min(firstTick, row.start());
            lastTick = std::max(lastTick, row.end());
        }
        if (range) { firstTick = range->start; lastTick = range->end; }
        const bool populated = !rows.empty();
        axis.setText(populated ? TRANS("Source ticks") + "   " + juce::String(firstTick) + " - " + juce::String(lastTick) : juce::String{},
                     juce::dontSendNotification);
        empty.setText(range ? TRANS("No notes in this range") : score->tracks.empty() ? TRANS("No tracks") : TRANS("No clips on this track"), juce::dontSendNotification);
        empty.setVisible(!populated);
        list.setVisible(populated);
        list.updateContent();
        if (populated) list.selectRow(0);
        updateSelection();
        list.repaint();
    }
    int getNumRows() override { return int(rows.size()); }
    juce::String getNameForRow(int row) override {
        return juce::isPositiveAndBelow(row, getNumRows()) ? rows[size_t(row)].name() : juce::String{};
    }
    void paintListBoxItem(int index, juce::Graphics& g, int width, int height, bool selected) override {
        if (!juce::isPositiveAndBelow(index, getNumRows())) return;
        const auto& row = rows[size_t(index)];
        g.fillAll(selected ? juce::Colour(0xff314e5b) : row.note ? juce::Colour(0xff1a262e) : juce::Colour(0xff273943));
        int labelWidth = juce::jlimit(100, 220, width / 3);
        auto plot = juce::Rectangle<int>(labelWidth, 0, std::max(1, width - labelWidth - 7), height);
        g.setColour(juce::Colour(0xff364851));
        for (int i = 0; i < 5; ++i) g.drawVerticalLine(plot.getX() + i * (plot.getWidth() - 1) / 4, 0, float(height));
        const auto position = [&](std::uint64_t tick) {
            tick = std::clamp(tick, firstTick, lastTick);
            return plot.getX() + int(double(tick - firstTick) / double(std::max<std::uint64_t>(1, lastTick - firstTick)) * (plot.getWidth() - 1));
        };
        const int begin = position(row.start());
        const auto colour = row.note ? juce::Colour(0xff9be0cf) : juce::Colour(0xff7fadd6);
        g.setColour(row.enabled() ? colour : juce::Colour(0xff829197));
        auto bar = juce::Rectangle<int>(begin, height / 4, std::max(1, position(row.end()) - begin), height / 2);
        if (row.start() < lastTick && row.end() > firstTick) {
            if (row.enabled()) g.fillRect(bar); else g.drawRect(bar);
        }
        g.setColour(juce::Colour(0xffdeeaed));
        const int indent = row.note ? 20 : 5;
        g.drawFittedText(row.name(), indent, 0, labelWidth - indent - 4, height, juce::Justification::centredLeft, 1);
    }
    void selectedRowsChanged(int) override { updateSelection(); }
    auto matchingEdit(const EventRow& row) {
        return std::find_if(edits->velocities.begin(), edits->velocities.end(), [&](const auto& edit) {
            return edit.trackId == selectedTrack()->id && edit.clipId == row.clip.id && edit.noteId == row.note->id;
        });
    }
    using NoteKey = std::pair<std::string, std::string>;
    bool inCurrentRange(const SdkVelocityEdit& edit) const {
        return selectedTrack() && edit.trackId == selectedTrack()->id && rangeNotes.contains({edit.clipId, edit.noteId});
    }
    void editRange(bool restore) {
        const auto* range = selectedRange();
        if (!range || !(restore ? resetVelocity : setVelocity).isEnabled()) return;
        const auto delta = int(velocity.getValue());
        if (!restore && delta == 0) return;
        std::map<NoteKey, int> previous;
        std::erase_if(edits->velocities, [&](const auto& edit) {
            if (!inCurrentRange(edit)) return false;
            previous.emplace(NoteKey{edit.clipId, edit.noteId}, edit.after);
            return true;
        });
        if (!restore) for (const auto& row : rows) {
            if (!row.note) continue;
            const auto before = row.note->velocity;
            const auto staged = previous.find({row.clip.id, row.note->id});
            const int current = staged == previous.end() ? before.value_or(64) : staged->second;
            const int value = std::clamp(current + delta, 1, 127);
            if (value == before.value_or(64)) continue;
            edits->velocities.push_back({selectedTrack()->id, row.clip.id, row.note->id, before, value,
                owner() ? owner()->group : juce::String{}, owner() ? owner()->take : juce::String{},
                owner() ? owner()->comp : juce::String{}, range->kind, range->id});
        }
        updateSelection();
        changed();
    }
    void editVelocity(bool restore) {
        if (!juce::isPositiveAndBelow(list.getSelectedRow(), getNumRows())) return;
        const auto& row = rows[size_t(list.getSelectedRow())];
        if (!row.note || !setVelocity.isEnabled()) return;
        const int value = int(velocity.getValue());
        const auto it = matchingEdit(row);
        if (it != edits->velocities.end()) edits->velocities.erase(it);
        if (!restore && row.note->velocity != value)
            edits->velocities.push_back({selectedTrack()->id, row.clip.id, row.note->id, row.note->velocity, value,
                owner() ? owner()->group : juce::String{}, owner() ? owner()->take : juce::String{}, owner() ? owner()->comp : juce::String{}});
        updateSelection();
        changed();
    }
    void previewTool(SdkCopyProposal::Kind kind) {
        if (!juce::isPositiveAndBelow(list.getSelectedRow(), getNumRows())) return;
        const auto& row = rows[size_t(list.getSelectedRow())];
        SdkCopyProposal proposal{kind};
        const bool splitting = kind == SdkCopyProposal::split;
        if (!(splitting ? split : scales).isEnabled()) return;
        proposal.track = juce::String(selectedTrack()->id);
        proposal.clip = juce::String(row.clip.id);
        if (splitting) proposal.note = juce::String(row.note->id);
        proposal.start = splitting ? row.start() : row.clip.startTick;
        proposal.end = splitting ? row.end() : row.clip.startTick + row.clip.durationTicks;
        juce::String summary;
        if (auto result = propose(proposal, summary); result.failed()) {
            details.setText(result.getErrorMessage(), juce::dontSendNotification);
            details.setTooltip(result.getErrorMessage());
            return;
        }
        juce::AlertWindow::showOkCancelBox(juce::MessageBoxIconType::QuestionIcon,
            splitting ? TRANS("Preview note split...") : TRANS("Suggest scales for this clip..."), summary,
            TRANS("Use in saved copy"), TRANS("Cancel"), this, juce::ModalCallbackFunction::create(
                [safe = juce::Component::SafePointer<Timeline>(this), proposal = std::move(proposal)](int accepted) {
                    if (!safe || !accepted) return;
                    safe->edits->proposals.push_back(proposal);
                    safe->updateSelection();
                    safe->changed();
                }));
    }
    using FrameSelection = std::tuple<std::uint64_t, std::uint64_t, std::uint32_t>;

    void timerCallback() override {
        stopTimer();
        if (!frameSelection || readingExactFrames) return;
        readingExactFrames = true;
        const auto selection = *frameSelection;
        const auto [start, end, hz] = selection;
        readExactFrames(start, end, hz, [safe = juce::Component::SafePointer<Timeline>(this), selection](juce::String result) {
            if (!safe) return;
            safe->readingExactFrames = false;
            if (safe->frameSelection != selection) {
                if (safe->frameSelection) safe->startTimer(150);
            } else if (result.isNotEmpty()) {
                safe->exactFrames = std::move(result);
                safe->updateSelection();
            }
        });
    }

    void updateSelection() {
        copyClip.setEnabled(saveClip && canCopySdkClip(*score, size_t(tracks.getSelectedItemIndex()), size_t(clips.getSelectedId() - 2)));
        juce::String info, positions;
        std::optional<FrameSelection> nextFrameSelection;
        const auto* range = selectedRange();
        setVelocity.setButtonText(range ? TRANS("Apply offset") : TRANS("Set note velocity"));
        resetVelocity.setButtonText(range ? TRANS("Restore range") : TRANS("Restore note velocity"));
        velocity.setEnabled(false);
        setVelocity.setEnabled(false);
        resetVelocity.setEnabled(false);
        split.setEnabled(false);
        scales.setEnabled(false);
        clearTools.setEnabled(!edits->proposals.empty());
        if (juce::isPositiveAndBelow(list.getSelectedRow(), getNumRows())) {
            const auto& row = rows[size_t(list.getSelectedRow())];
            const auto clip = juce::String(row.clip.id);
            const auto track = juce::String(selectedTrack()->id);
            const bool scoped = std::any_of(ownerList.begin(), ownerList.end(), [&](const auto& group) { return group.clips.contains(clip); });
            const auto hasProposal = [&](SdkCopyProposal::Kind kind) {
                return std::any_of(edits->proposals.begin(), edits->proposals.end(), [&](const auto& p) {
                    if (p.kind != kind) return false;
                    if (kind == SdkCopyProposal::scales)
                        return p.start < juce::int64(row.clip.startTick + row.clip.durationTicks) && juce::int64(row.clip.startTick) < p.end;
                    return row.note && p.track == track && p.clip == clip && p.note.toStdString() == row.note->id;
                });
            };
            scales.setEnabled(row.clip.durationTicks > 0 && !hasProposal(SdkCopyProposal::scales));
            info = TRANS("Source ticks") + "   " + juce::String(row.start()) + " - " + juce::String(row.end());
            if (row.note) {
                info += "    " + TRANS("Clip offset") + "  " + juce::String(row.note->relativeStartTick);
                const auto it = matchingEdit(row);
                const bool pending = it != edits->velocities.end();
                info += "    " + TRANS("Velocity") + "  " + (row.note->velocity ? juce::String(int(*row.note->velocity)) : TRANS("Inherited"));
                if (pending) info += " -> " + juce::String(it->after);
                if (!range) velocity.setValue(pending ? it->after : row.note->velocity.value_or(64), juce::dontSendNotification);
                const bool editable = (!scoped || owner() != nullptr) && !hasProposal(SdkCopyProposal::split);
                if (scoped && !owner()) info += "   /   " + TRANS("Select a take or comp output to edit.");
                if (hasProposal(SdkCopyProposal::split)) info += "   /   " + TRANS("Split pending");
                velocity.setEnabled(editable);
                setVelocity.setEnabled(editable);
                resetVelocity.setEnabled(editable && pending);
                split.setEnabled(!scoped && !pending && editable && row.note->durationTicks > 1
                    && row.note->id.find('\0') == std::string::npos && row.clip.id.find('\0') == std::string::npos
                    && selectedTrack()->id.find('\0') == std::string::npos);
            }
            if (!row.enabled()) info += "    " + TRANS("Disabled");
            const auto hz = static_cast<std::uint32_t>(rate.getSelectedId());
            if (readExactFrames && !range) nextFrameSelection.emplace(row.start(), row.end(), hz);
            const auto values = nextFrameSelection && frameSelection == nextFrameSelection && exactFrames.isNotEmpty()
                ? exactFrames : sdkFramePosition(*score, row.start(), hz) + " - " + sdkFramePosition(*score, row.end(), hz);
            positions = TRANS("Sample frames") + "   " + values;
            const auto key = sdkEffectiveScale(*score, row.start());
            if (key.isNotEmpty()) positions += "    " + TRANS("Key scale") + "   " + key;
        }
        if (range) {
            const bool hasSplit = std::any_of(edits->proposals.begin(), edits->proposals.end(), [&](const auto& proposal) {
                return proposal.kind == SdkCopyProposal::split && selectedTrack() && selectedTrack()->id == proposal.track.toStdString()
                    && rangeNotes.contains({proposal.clip.toStdString(), proposal.note.toStdString()});
            });
            const bool editable = !rangeNotes.empty() && !needsOwner && !hasSplit;
            const auto pending = std::count_if(edits->velocities.begin(), edits->velocities.end(),
                [&](const auto& edit) { return inCurrentRange(edit); });
            velocity.setEnabled(editable);
            setVelocity.setEnabled(editable);
            resetVelocity.setEnabled(!needsOwner && pending > 0);
            positions = TRANS("Notes") + "  " + juce::String(rangeNotes.size());
            if (pending > 0) positions += "   /   " + TRANS("Edited notes") + "  " + juce::String(int(pending));
            if (needsOwner) positions += "   /   " + TRANS("Select a take or comp output to edit.");
            else if (hasSplit) positions += "   /   " + TRANS("Split pending");
            else positions += "   /   " + TRANS("Velocity offset") + "  (-126 ... +126)";
        }
        details.setText(info, juce::dontSendNotification);
        if (frameSelection != nextFrameSelection) {
            stopTimer();
            frameSelection = nextFrameSelection;
            exactFrames.clear();
            if (frameSelection) startTimer(150);
        }
        frames.setText(positions, juce::dontSendNotification);
        details.setTooltip(info);
        frames.setTooltip(positions);
    }
    std::shared_ptr<const ostf::OstfScoreOverview> score;
    juce::var takeGroups;
    std::shared_ptr<SdkCopyEdits> edits;
    SdkCopyTool propose;
    std::function<void(size_t, size_t)> saveClip;
    std::function<void()> changed;
    juce::Slider velocity;
    juce::TextButton setVelocity, resetVelocity;
    juce::TextButton split, scales, clearTools, copyClip, inspectRange;
    juce::ComboBox owners, velocityTarget;
    std::vector<ClipOwner> ownerList;
    std::vector<VelocityRange> ranges;
    std::set<NoteKey> rangeNotes;
    bool needsOwner = false;
    std::vector<EventRow> rows;
    std::uint64_t firstTick = 0, lastTick = 0;
    juce::ComboBox tracks, clips, rate;
    SdkFrameReader readExactFrames;
    bool readingExactFrames = false;
    std::optional<FrameSelection> frameSelection;
    juce::String exactFrames;
    juce::Label axis, details, frames, empty;
    juce::ListBox list;
};

class ScoreDetails final : public juce::Component {
public:
    explicit ScoreDetails(const std::vector<SdkScoreInspection::Detail>& pages) : details(pages) {
        addAndMakeVisible(section);
        addAndMakeVisible(body);
        section.setComponentID("contextSection");
        body.setComponentID("contextText");
        section.setName(TRANS("Musical context"));
        for (const auto& page : details) section.addItem(page.title, section.getNumItems() + 1);
        body.setMultiLine(true);
        body.setReadOnly(true);
        body.setScrollbarsShown(true);
        section.onChange = [this] {
            const auto& page = details.at(size_t(section.getSelectedItemIndex()));
            body.setText(page.text, false);
            body.setCaretPosition(0);
            body.setName(page.title);
        };
        section.setSelectedItemIndex(0, juce::sendNotificationSync);
        setSize(680, 380);
    }
    void resized() override {
        auto area = getLocalBounds().reduced(10);
        section.setBounds(area.removeFromTop(28));
        area.removeFromTop(6);
        body.setBounds(area);
    }
private:
    std::vector<SdkScoreInspection::Detail> details;
    juce::ComboBox section;
    juce::TextEditor body;
};

class SessionPartsWindow final : public juce::AlertWindow {
public:
    SessionPartsWindow(juce::Component& owner, const SdkScoreInspection& song, juce::var report)
        : AlertWindow(TRANS("Session parts"), report["session"].toString() + "  /  " + report["plan"].toString(),
                      juce::MessageBoxIconType::NoIcon, &owner), data(std::move(report)) {
        juce::StringArray visitNames, participantNames{TRANS("All tracks")};
        const auto start = int(data["startVisit"]);
        for (const auto& visit : *data["visits"].getArray()) {
            auto label = visit["id"].toString();
            if (visitNames.size() == start) label += "  /  " + TRANS("Starting visit");
            visitNames.add(label);
        }
        for (const auto& person : *data["participants"].getArray())
            participantNames.add(person["participantId"].toString());
        for (const auto& track : song.score->tracks)
            tracks.emplace_back(juce::String(track.id), displayText(track.name.empty() ? track.id : track.name));
        addComboBox("visit", visitNames, TRANS("Performance plan / visit"));
        addComboBox("participant", participantNames, TRANS("Participant"));
        auto* visits = getComboBoxComponent("visit");
        auto* people = getComboBoxComponent("participant");
        visits->setSelectedItemIndex(start, juce::dontSendNotification);
        people->setSelectedItemIndex(0, juce::dontSendNotification);
        people->setEnabled(participantNames.size() > 1);
        visits->onChange = people->onChange = [this] { refresh(); };
        rows.setMultiLine(true);
        rows.setReadOnly(true);
        rows.setScrollbarsShown(true);
        rows.setSize(540, 225);
        rows.setName(TRANS("Session parts"));
        addCustomComponent(&rows);
        addButton(TRANS("Close"), 0, juce::KeyPress(juce::KeyPress::escapeKey));
        refresh();
    }
    ~SessionPartsWindow() override { removeCustomComponent(0); }
private:
    static juce::String realization(const juce::String& value) {
        if (value == "fixed") return TRANS("Fixed");
        if (value == "open") return TRANS("Open performance");
        if (value == "silent") return TRANS("Silent");
        return TRANS("Unspecified");
    }
    void refresh() {
        const auto& visit = data["visits"][getComboBoxComponent("visit")->getSelectedItemIndex()];
        juce::StringArray lines;
        for (const auto& segment : *visit["segments"].getArray()) {
            const auto source = juce::int64(segment["sourceStartTick"]);
            const auto performance = juce::int64(segment["performanceStartTick"]);
            const auto duration = juce::int64(segment["durationTicks"]);
            lines.add(TRANS("Source ticks") + "  [" + juce::String(source) + ", " + juce::String(source + duration)
                      + ")    " + TRANS("Performance ticks") + "  [" + juce::String(performance) + ", "
                      + juce::String(performance + duration) + ")");
        }
        lines.add("");
        const auto participant = getComboBoxComponent("participant")->getSelectedItemIndex() - 1;
        std::set<juce::String> assigned;
        if (participant >= 0)
            for (const auto& id : *data["participants"][participant]["assignedTrackIds"].getArray())
                assigned.insert(id.toString());
        std::map<juce::String, juce::var> parts;
        for (const auto& part : *visit["parts"].getArray()) parts.emplace(part["trackId"].toString(), part);
        for (const auto& [id, name] : tracks) {
            if (participant >= 0 && !assigned.contains(id)) continue;
            const auto part = parts.find(id);
            const auto label = id == name ? id : name + "  /  " + id;
            if (part == parts.end()) {
                lines.add(label + "    " + realization(data["defaultRealization"].toString()) + "  (" + TRANS("Plan default") + ")");
            } else {
                const auto role = part->second["role"].toString();
                lines.add(label + "    " + realization(part->second["realization"].toString())
                          + (role.isNotEmpty() ? "    " + TRANS("Role") + "  " + role : juce::String{}));
            }
        }
        if (participant >= 0 && assigned.empty()) lines.add(TRANS("No tracks assigned to this participant."));
        rows.setText(lines.joinIntoString("\n"), false);
        rows.setCaretPosition(0);
    }
    juce::var data;
    std::vector<std::pair<juce::String, juce::String>> tracks;
    juce::TextEditor rows;
};

class ScoreNoteWindow final : public juce::AlertWindow {
public:
    ScoreNoteWindow(juce::Component& owner, std::shared_ptr<const SdkScoreInspection> song, juce::File python,
                   std::function<void(std::function<void()>)> schedule)
        : AlertWindow(song->originalLite.isEmpty() ? TRANS("Find Core notes") : TRANS("Find Lite notes"),
                      song->originalLite.isEmpty() ? TRANS("Search the saved score or the notes in a fixed performance plan.")
                          + "  PPQ " + juce::String(song->score->ppq)
                          : TRANS("Search the saved melody in source ticks (960 per quarter note)."),
                      juce::MessageBoxIconType::NoIcon, &owner) {
        if (song->originalLite.isEmpty()) {
            juce::StringArray axes{TRANS("Source ticks")};
            for (const auto& plan : song->score->performancePlans) {
                if (plan.visits.empty()) continue;
                planIds.add(juce::String(plan.id));
                axes.add(TRANS("Performance ticks") + "  /  " + displayText(plan.id));
            }
            if (!planIds.isEmpty()) {
                addComboBox("axis", axes, TRANS("Time axis"));
                getComboBoxComponent("axis")->setSelectedItemIndex(0, juce::dontSendNotification);
            }
            juce::StringArray labels{TRANS("All tracks")};
            for (const auto& track : song->score->tracks)
                labels.add(displayText(track.name.empty() ? track.id : track.name) + "  /  " + displayText(track.id));
            addComboBox("track", labels, TRANS("Track"));
            addComboBox("clip", {TRANS("All clips")}, TRANS("Clip"));
            auto* tracks = getComboBoxComponent("track");
            tracks->setSelectedItemIndex(0, juce::dontSendNotification);
            tracks->onChange = [this, song, tracks] {
                clearResult();
                auto* clips = getComboBoxComponent("clip");
                clips->clear(juce::dontSendNotification);
                clips->addItem(TRANS("All clips"), 1);
                const auto track = tracks->getSelectedItemIndex() - 1;
                if (juce::isPositiveAndBelow(track, int(song->score->tracks.size())))
                    for (const auto& clip : song->score->tracks[size_t(track)].clips)
                        clips->addItem(displayText(clip.id), clips->getNumItems() + 1);
                clips->setSelectedItemIndex(0, juce::dontSendNotification);
                clips->setEnabled(clips->getNumItems() > 1);
            };
            tracks->onChange();
            getComboBoxComponent("clip")->onChange = [this] { clearResult(); };
            if (auto* axis = getComboBoxComponent("axis"))
                axis->onChange = [this, axis, tracks] {
                    clearResult();
                    const bool source = axis->getSelectedItemIndex() == 0;
                    tracks->setEnabled(source);
                    auto* clips = getComboBoxComponent("clip");
                    clips->setEnabled(source && clips->getNumItems() > 1);
                };
        }
        addTextEditor("start", "0", TRANS("From tick (inclusive)"));
        addTextEditor("end", juce::String(juce::int64(song->score->ppq) * 4), TRANS("To tick (exclusive)"));
        for (auto* key : {"start", "end"}) {
            getTextEditor(key)->setInputRestrictions(16, "0123456789");
            getTextEditor(key)->onTextChange = [this] { clearResult(); };
        }
        rows.setSize(520, 230);
        rows.setMultiLine(true);
        rows.setReadOnly(true);
        rows.setScrollbarsShown(true);
        rows.setName(TRANS("Matching notes"));
        addCustomComponent(&rows);
        const auto label = TRANS("Find notes");
        addButton(label, 1, juce::KeyPress(juce::KeyPress::returnKey));
        getButton(label)->onClick = [this, song, python, schedule, label] {
            const auto start = getTextEditorContents("start"), end = getTextEditorContents("end");
            juce::String trackId, clipId, plan;
            if (auto* axis = getComboBoxComponent("axis"); axis && axis->getSelectedItemIndex() > 0)
                plan = planIds[axis->getSelectedItemIndex() - 1];
            if (auto* tracks = getComboBoxComponent("track"); tracks && plan.isEmpty()) {
                const auto index = tracks->getSelectedItemIndex() - 1;
                if (juce::isPositiveAndBelow(index, int(song->score->tracks.size()))) {
                    const auto& track = song->score->tracks[size_t(index)];
                    trackId = juce::String(track.id);
                    const auto clip = getComboBoxComponent("clip")->getSelectedItemIndex() - 1;
                    if (juce::isPositiveAndBelow(clip, int(track.clips.size()))) clipId = juce::String(track.clips[size_t(clip)].id);
                }
            }
            getButton(label)->setEnabled(false);
            submitted_ = currentSelection();
            rows.setText(TRANS("Reading notes..."), false);
            schedule([self = juce::Component::SafePointer(this), song, python, start, end, trackId, clipId, plan, label] {
                juce::var report;
                const auto status = readSdkNoteWindow(*song, python, start, end, trackId, clipId, report, plan);
                juce::MessageManager::callAsync([self, report, status, start, end, trackId, clipId, plan, label] {
                    if (!self) return;
                    self->getButton(label)->setEnabled(true);
                    if (self->submitted_ != self->currentSelection()) return;
                    self->rows.setText(status.failed() ? status.getErrorMessage() : describeNotes(report, start, end, trackId, clipId, plan), false);
                    self->rows.setCaretPosition(0);
                });
            });
        };
        addButton(TRANS("Close"), 0, juce::KeyPress(juce::KeyPress::escapeKey));
    }
    ~ScoreNoteWindow() override { removeCustomComponent(0); }
private:
    using Selection = std::tuple<juce::String, juce::String, int, int, int>;
    Selection currentSelection() {
        const auto selected = [this](const char* name) {
            auto* box = getComboBoxComponent(name);
            return box ? box->getSelectedId() : 0;
        };
        return {getTextEditorContents("start"), getTextEditorContents("end"), selected("axis"), selected("track"), selected("clip")};
    }
    void clearResult() {
        if (submitted_ && *submitted_ != currentSelection()) {
            submitted_.reset();
            rows.clear();
        }
    }
    static juce::String describeNotes(const juce::var& report, const juce::String& start, const juce::String& end,
                                      const juce::String& track, const juce::String& clip, const juce::String& plan) {
        const auto& notes = *report["notes"].getArray();
        juce::StringArray lines{TRANS("Matching notes") + "  " + report["count"].toString() + "    [" + start + ", " + end + ")"};
        if (track.isNotEmpty()) lines.getReference(0) += "    " + track + (clip.isEmpty() ? juce::String{} : " / " + clip);
        if (plan.isNotEmpty()) lines.getReference(0) += "    " + TRANS("Performance ticks") + " / " + plan;
        if (int(report["count"]) > notes.size()) lines.add(TRANS("Showing the first 256 matches. Narrow the range to see more."));
        for (const auto& note : notes) {
            const auto target = note["pitch"].isVoid() ? note["soundSlotId"].toString()
                : juce::MidiMessage::getMidiNoteName(int(note["pitch"]), true, true, 4) + " (" + note["pitch"].toString() + ")";
            auto owner = note["clipId"].toString() + " / " + note["id"].toString();
            if (note.hasProperty("trackId")) owner = note["trackId"].toString() + " / " + owner;
            const auto probability = note.hasProperty("probability") ? "    " + TRANS("Probability") + " "
                + juce::String::formatted("%.6g%%", 100.0 * double(note["probability"])) : juce::String{};
            auto timing = note["startTick"].toString() + " - " + note["endTick"].toString();
            if (plan.isNotEmpty())
                timing = note["visitId"].toString() + "  " + note["performanceStartTick"].toString() + " - "
                    + note["performanceEndTick"].toString() + "    (" + TRANS("Source ticks") + " " + timing + ")";
            lines.add(target + "    " + timing + "    " + TRANS("Velocity") + " "
                    + (note["velocity"].isVoid() ? TRANS("Unspecified") : note["velocity"].toString())
                    + probability + "    " + owner);
        }
        return lines.joinIntoString("\n");
    }
    juce::TextEditor rows;
    juce::StringArray planIds;
    std::optional<Selection> submitted_;
};

class DurationWindow final : public juce::AlertWindow, private juce::FilenameComponentListener {
public:
    DurationWindow(juce::Component& owner, std::shared_ptr<const SdkScoreInspection> song, juce::File python,
                   std::function<void(std::function<void()>)> schedule)
        : AlertWindow(TRANS("Check duration limit"), TRANS("Choose the provider's Offer JSON and the interval to compare."),
                      juce::MessageBoxIconType::NoIcon, &owner), targets(sdkDurationTargets(*song)) {
        juce::StringArray labels;
        for (const auto& target : targets) {
            if (target.clock == SdkDurationTarget::sourceTicks) labels.add(TRANS("Source ticks"));
            else if (target.clock == SdkDurationTarget::visitTicks)
                labels.add(TRANS("Performance ticks") + "  /  " + target.planId + "  /  " + target.itemId);
            else labels.add(TRANS("Source frames") + "  /  " + target.itemId);
        }
        addComboBox("target", labels, TRANS("Time axis"));
        addTextEditor("start", {}, TRANS("Start (inclusive)"));
        addTextEditor("end", {}, TRANS("End (exclusive)"));
        for (const auto* key : {"start", "end"}) {
            getTextEditor(key)->setInputRestrictions(16, "0123456789");
            getTextEditor(key)->onTextChange = [this] { clearResult(); };
        }
        offer.setSize(460, 28);
        offer.addListener(this);
        addCustomComponent(&offer);
        result.setSize(460, 52);
        result.setMultiLine(true);
        result.setReadOnly(true);
        result.setName(TRANS("Duration check result"));
        addCustomComponent(&result);
        addButton(TRANS("Compare interval"), 1, juce::KeyPress(juce::KeyPress::returnKey));
        addButton(TRANS("Close"), 0, juce::KeyPress(juce::KeyPress::escapeKey));
        auto* target = getComboBoxComponent("target");
        target->onChange = [this, target, previous = -1]() mutable {
            const auto index = target->getSelectedItemIndex();
            if (index == previous || !juce::isPositiveAndBelow(index, int(targets.size()))) return;
            previous = index;
            getTextEditor("start")->setText(juce::String(targets[size_t(index)].start), false);
            getTextEditor("end")->setText(juce::String(targets[size_t(index)].end), false);
            clearResult();
        };
        target->setSelectedItemIndex(0, juce::dontSendNotification);
        target->onChange();
        auto* check = getButton(TRANS("Compare interval"));
        check->onClick = [this, target, check, song, python, schedule] {
            const auto index = target->getSelectedItemIndex();
            if (!juce::isPositiveAndBelow(index, int(targets.size()))) return;
            submitted = currentSelection();
            const auto file = offer.getCurrentFile();
            if (!file.existsAsFile()) { result.setText(TRANS("Choose an Offer JSON file."), false); return; }
            const auto start = getTextEditorContents("start"), end = getTextEditorContents("end");
            check->setEnabled(false);
            result.setText(TRANS("Checking interval..."), false);
            schedule([self = juce::Component::SafePointer(this), song, python, file, selected = targets[size_t(index)], start, end] {
                bool within = false;
                const auto status = compareSdkOfferDuration(*song, python, file, selected, start, end, within);
                juce::MessageManager::callAsync([self, status, within] {
                    if (!self) return;
                    self->getButton(TRANS("Compare interval"))->setEnabled(true);
                    if (self->submitted == self->currentSelection())
                        self->result.setText(status.failed() ? status.getErrorMessage() : within
                            ? TRANS("Within the offered duration limit.") : TRANS("Exceeds the offered duration limit."), false);
                });
            });
        };
    }
    ~DurationWindow() override {
        offer.removeListener(this);
        removeCustomComponent(1);
        removeCustomComponent(0);
    }
private:
    using Selection = std::tuple<int, juce::String, juce::String, juce::File>;
    Selection currentSelection() {
        return {getComboBoxComponent("target")->getSelectedItemIndex(),
                getTextEditorContents("start"), getTextEditorContents("end"), offer.getCurrentFile()};
    }
    void clearResult() {
        if (submitted && *submitted != currentSelection()) {
            submitted.reset();
            result.clear();
        }
    }
    void filenameComponentChanged(juce::FilenameComponent*) override { clearResult(); }
    const std::vector<SdkDurationTarget> targets;
    juce::FilenameComponent offer{TRANS("Offer JSON"), {}, false, false, false, "*.json", {}, TRANS("Choose an Offer JSON file.")};
    juce::TextEditor result;
    std::optional<Selection> submitted;
};

class OverviewWindow final : public juce::AlertWindow {
public:
    OverviewWindow(const juce::String& title, const SdkScoreInspection& inspection, juce::Component& owner,
                   std::shared_ptr<SdkCopyEdits> edits, SdkCopyTool propose, SdkClipSaver saveClip, SdkRangeReader reader, SdkFrameReader readFrames)
        : AlertWindow(title, inspection.description, juce::MessageBoxIconType::InfoIcon, &owner) {
        timeline.setButtonText(TRANS("Clip and note timeline"));
        timeline.setSize(320, 28);
        timeline.onClick = [this, score = inspection.score, groups = inspection.takeGroups, voices = inspection.voices,
                            edits, propose, saveClip, packaged = bool(inspection.package), reader, readFrames] {
            if (timelineWindow) { timelineWindow->toFront(true); return; }
            juce::DialogWindow::LaunchOptions options;
            options.dialogTitle = TRANS("Clip and note timeline") + " / " + displayText(score->title);
            options.dialogBackgroundColour = juce::Colour(0xff222c34);
            juce::Component::SafePointer<OverviewWindow> safe(this);
            std::function<void(size_t, size_t)> save;
            if (saveClip) save = [safe, saveClip](size_t track, size_t clip) {
                if (safe) saveClip(track, clip, *safe.getComponent());
            };
            options.content.setOwned(new Timeline(score, groups, edits, propose, std::move(save), voices, packaged, reader, [safe, edits] {
                auto text = TRANS("Clip and note timeline");
                if (!edits->velocities.empty()) text += "  /  " + TRANS("Edited notes") + " " + juce::String(edits->velocities.size());
                if (!edits->proposals.empty()) text += "  /  " + TRANS("Tool proposals") + " " + juce::String(edits->proposals.size());
                if (safe) safe->timeline.setButtonText(text);
            }, readFrames));
            options.componentToCentreAround = this;
            options.associatedComponent = this;
            options.useNativeTitleBar = true;
            options.resizable = true;
            timelineWindow = options.launchAsync();
            if (timelineWindow) timelineWindow->setResizeLimits(460, 260, 3200, 2000);
        };
        addCustomComponent(&timeline);
        if (!inspection.details.empty()) {
            context.setButtonText(TRANS("Musical context"));
            context.setSize(320, 28);
            context.onClick = [this, pages = inspection.details] {
                if (contextWindow) { contextWindow->toFront(true); return; }
                juce::DialogWindow::LaunchOptions options;
                options.dialogTitle = TRANS("Musical context");
                options.dialogBackgroundColour = juce::Colour(0xff222c34);
                options.content.setOwned(new ScoreDetails(pages));
                options.componentToCentreAround = this;
                options.associatedComponent = this;
                options.useNativeTitleBar = true;
                options.resizable = true;
                contextWindow = options.launchAsync();
            };
            addCustomComponent(&context);
        }
    }
    ~OverviewWindow() override {
        if (timelineWindow) timelineWindow->exitModalState(0);
        if (contextWindow) contextWindow->exitModalState(0);
        if (getNumCustomComponents() > 1) removeCustomComponent(1);
        removeCustomComponent(0);
    }
private:
    juce::TextButton timeline, context;
    juce::Component::SafePointer<juce::DialogWindow> timelineWindow, contextWindow;
};
}

void showSdkSessionParts(juce::AlertWindow& owner, std::shared_ptr<const SdkScoreInspection> song, juce::File python,
                         std::function<void(std::function<void()>)> schedule) {
    juce::Component::SafePointer<juce::Button> button(owner.getButton(TRANS("Session parts")));
    if (!button || !button->isEnabled()) return;
    button->setEnabled(false);
    schedule([owner = juce::Component::SafePointer(&owner), button, song, python] {
        juce::var data;
        const auto status = readSdkSessionParts(*song, python, data);
        juce::MessageManager::callAsync([owner, button, song, status, data] {
            if (!owner || !button) return;
            button->setEnabled(true);
            if (status.failed()) {
                juce::AlertWindow::showMessageBoxAsync(juce::MessageBoxIconType::WarningIcon, TRANS("Session parts"),
                    status.getErrorMessage(), TRANS("Close"), owner.getComponent());
                return;
            }
            (new SessionPartsWindow(*owner.getComponent(), *song, data))->enterModalState(true, nullptr, true);
        });
    });
}

std::unique_ptr<juce::AlertWindow> makeSdkOverviewWindow(const juce::String& title,
    const SdkScoreInspection& inspection, juce::Component& owner, std::shared_ptr<SdkCopyEdits> edits, SdkCopyTool tool,
    SdkClipSaver saveClip, SdkRangeReader reader, SdkFrameReader readFrames) {
    return std::make_unique<OverviewWindow>(title, inspection, owner, std::move(edits), std::move(tool), std::move(saveClip), std::move(reader), std::move(readFrames));
}

void showSdkDurationWindow(juce::Component& owner, std::shared_ptr<const SdkScoreInspection> song, juce::File python,
                           std::function<void(std::function<void()>)> schedule) {
    (new DurationWindow(owner, std::move(song), python, std::move(schedule)))->enterModalState(true, nullptr, true);
}

void showSdkNoteWindow(juce::Component& owner, std::shared_ptr<const SdkScoreInspection> song, juce::File python,
                      std::function<void(std::function<void()>)> schedule) {
    auto* dialog = new ScoreNoteWindow(owner, std::move(song), python, std::move(schedule));
    dialog->enterModalState(true, nullptr, true);
    dialog->getButton(TRANS("Find notes"))->onClick();
}

static void showSdkNativeRestoreDialog(juce::Component& owner, std::shared_ptr<const SdkScoreInspection> project,
    const juce::File& python, SdkReadinessFiles supplied, juce::Array<juce::var> devices,
    const std::function<void(std::function<void()>)>& schedule) {
    struct RestoreWindow final : juce::AlertWindow {
        explicit RestoreWindow(juce::Component& parent)
            : AlertWindow(TRANS("Native plug-in restore check"),
                TRANS("Enter the renderer reported by the receiving host. This check does not load the plug-in."),
                juce::MessageBoxIconType::NoIcon, &parent) {
            result.setName(TRANS("Restore check result"));
            result.setMultiLine(true);
            result.setReadOnly(true);
            result.setSize(520, 125);
        }

        ~RestoreWindow() override { removeCustomComponent(0); }

        juce::TextEditor result;
    };

    auto* dialog = new RestoreWindow(owner);
    juce::StringArray labels;
    for (const auto& device : devices) {
        const auto renderer = device["savedRenderer"];
        labels.add(device["channelId"].toString() + " / " + device["deviceId"].toString()
            + " / " + renderer["format"].toString() + " " + renderer["pluginId"].toString());
    }
    dialog->addComboBox("device", labels, TRANS("Saved device"));
    dialog->addTextEditor("format", {}, TRANS("Reported plug-in format"));
    dialog->addTextEditor("pluginId", {}, TRANS("Reported plug-in ID"));
    dialog->addTextEditor("version", {}, TRANS("Reported version (optional)"));
    dialog->addTextEditor("namespace", {}, TRANS("Reported namespace (optional)"));
    dialog->addCustomComponent(&dialog->result);
    dialog->addButton(TRANS("Check reported plug-in"), 1);
    dialog->addButton(TRANS("No matching plug-in"), 2);
    dialog->addButton(TRANS("Close"), 0, juce::KeyPress(juce::KeyPress::escapeKey));
    const auto assess = [safe = juce::Component::SafePointer(dialog), project, python,
                         supplied = std::move(supplied), devices = std::move(devices), schedule](bool found) {
        if (!safe) return;
        auto* selection = safe->getComboBoxComponent("device");
        const int index = selection->getSelectedItemIndex();
        if (!juce::isPositiveAndBelow(index, devices.size())) return;
        juce::var renderer;
        if (found) {
            const auto format = safe->getTextEditor("format")->getText().trim();
            const auto id = safe->getTextEditor("pluginId")->getText().trim();
            if (format.isEmpty() || id.isEmpty()) {
                safe->result.setText(TRANS("Enter the reported format and plug-in ID."), false);
                return;
            }
            renderer = new juce::DynamicObject();
            renderer.getDynamicObject()->setProperty("format", format);
            renderer.getDynamicObject()->setProperty("pluginId", id);
            for (const auto* key : {"version", "namespace"})
                if (const auto value = safe->getTextEditor(key)->getText().trim(); value.isNotEmpty())
                    renderer.getDynamicObject()->setProperty(key, value);
        }
        juce::var assessment(new juce::DynamicObject());
        assessment.getDynamicObject()->setProperty("channelId", devices[index]["channelId"]);
        assessment.getDynamicObject()->setProperty("deviceId", devices[index]["deviceId"]);
        assessment.getDynamicObject()->setProperty("renderer", renderer);
        selection->setEnabled(false);
        safe->getButton(TRANS("Check reported plug-in"))->setEnabled(false);
        safe->getButton(TRANS("No matching plug-in"))->setEnabled(false);
        safe->result.setText(TRANS("Checking OSTFP package..."), false);
        schedule([safe, project, python, supplied, assessment] {
            juce::var report;
            const auto status = assessSdkNativeRestore(*project, python, supplied, assessment, report);
            juce::MessageManager::callAsync([safe, status, report] {
                if (!safe) return;
                safe->getComboBoxComponent("device")->setEnabled(true);
                safe->getButton(TRANS("Check reported plug-in"))->setEnabled(true);
                safe->getButton(TRANS("No matching plug-in"))->setEnabled(true);
                if (status.failed()) { safe->result.setText(status.getErrorMessage(), false); return; }
                const auto outcome = report["status"].toString() == "blocked" ? TRANS("Blocked") : TRANS("Further checks required");
                auto text = outcome + " / " + juce::translate(report["reason"].toString());
                if (const auto policy = report["onUnavailable"].toString(); policy.isNotEmpty())
                    text += "\n" + TRANS("Saved policy when the plug-in is unavailable") + "  " + juce::translate(policy);
                if (const auto state = report["savedState"]["assetId"].toString(); state.isNotEmpty())
                    text += "\n" + TRANS("Verified saved state") + "  " + state;
                if (const auto* findings = report["findings"].getArray())
                    for (const auto& row : *findings)
                        text += "\n" + row["code"].toString() + "  " + row["pointer"].toString()
                            + "\n" + row["cause"].toString();
                safe->result.setText(text, false);
            });
        });
    };
    dialog->getButton(TRANS("Check reported plug-in"))->onClick = [assess] { assess(true); };
    dialog->getButton(TRANS("No matching plug-in"))->onClick = [assess] { assess(false); };
    dialog->getComboBoxComponent("device")->onChange = [dialog] { dialog->result.clear(); };
    dialog->enterModalState(true, nullptr, true);
}

void showSdkPackageReadiness(juce::Component& owner, std::shared_ptr<const SdkScoreInspection> song, juce::File python,
                             juce::File source, std::function<void(std::function<void()>)> schedule) {
    struct ReadinessWindow final : juce::AlertWindow {
        ReadinessWindow(juce::Component& parent, std::shared_ptr<const SdkScoreInspection> project, juce::File runtime,
                        juce::File openedSource, std::function<void(std::function<void()>)> run)
            : AlertWindow(TRANS("OSTFP readiness"), {}, juce::MessageBoxIconType::NoIcon, &parent),
              song(std::move(project)), python(std::move(runtime)), source(std::move(openedSource)), schedule(std::move(run)) {
            if (!song->externalAssets.empty()) {
                juce::StringArray labels;
                for (const auto& asset : song->externalAssets) {
                    labels.add(asset.id + "  /  " + asset.purpose);
                    files.add(juce::File{});
                }
                addComboBox("external", labels, TRANS("External asset"));
                addButton(TRANS("Supply local file…"), 1);
                addButton(TRANS("Remove supplied file"), 2);
                getComboBoxComponent("external")->onChange = [this] { updateControls(); };
                getButton(TRANS("Supply local file…"))->onClick = [this] { chooseFile(); };
                getButton(TRANS("Remove supplied file"))->onClick = [this] {
                    setFile(getComboBoxComponent("external")->getSelectedItemIndex(), {});
                };
            }
            result.setMultiLine(true);
            result.setReadOnly(true);
            result.setSize(640, 360);
            result.setText(TRANS("Checking OSTFP package..."), false);
            addCustomComponent(&result);
            addButton(TRANS("Close"), 0, juce::KeyPress(juce::KeyPress::escapeKey));
        }
        ~ReadinessWindow() override { removeCustomComponent(0); }

        void updateControls() {
            if (auto* assets = getComboBoxComponent("external")) {
                const int index = assets->getSelectedItemIndex();
                const bool available = !busy && !chooser && juce::isPositiveAndBelow(index, files.size());
                getButton(TRANS("Supply local file…"))->setEnabled(available);
                getButton(TRANS("Remove supplied file"))->setEnabled(available && files[index] != juce::File{});
                assets->setEnabled(!busy && !chooser);
            }
            if (auto* save = getButton(TRANS("Save stored WAV...")))
                save->setEnabled(!busy && !chooser && !waveIds.isEmpty());
            if (auto* restore = getButton(TRANS("Check native plug-in restore...")))
                restore->setEnabled(!busy && !chooser && !nativeDevices.isEmpty());
        }

        void chooseFile() {
            const int index = getComboBoxComponent("external")->getSelectedItemIndex();
            chooser = std::make_shared<juce::FileChooser>(TRANS("Supply local file…"), files[index], "*");
            updateControls();
            chooser->launchAsync(juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
                [safe = juce::Component::SafePointer(this), index](const juce::FileChooser& selected) {
                    if (!safe) return;
                    const auto file = selected.getResult();
                    const auto keepAlive = std::move(safe->chooser);
                    if (file != juce::File{}) safe->setFile(index, file);
                    else safe->updateControls();
                });
        }

        void setFile(int index, const juce::File& file) {
            if (!juce::isPositiveAndBelow(index, files.size())) return;
            files.set(index, file);
            const auto& asset = song->externalAssets[static_cast<size_t>(index)];
            auto label = asset.id + "  /  " + asset.purpose;
            if (file != juce::File{}) label += "  /  " + file.getFileName();
            getComboBoxComponent("external")->changeItemText(index + 1, label);
            refresh();
        }

        SdkReadinessFiles suppliedFiles() const {
            SdkReadinessFiles supplied;
            for (int index = 0; index < files.size(); ++index) {
                if (files[index] != juce::File{})
                    supplied.emplace_back(song->externalAssets[static_cast<size_t>(index)].id, files[index]);
            }
            return supplied;
        }

        void selectWave() {
            if (busy || chooser || waveIds.isEmpty()) return;
            if (waveIds.size() == 1) { chooseWaveDestination(waveIds[0]); return; }
            juce::PopupMenu menu;
            for (int i = 0; i < waveIds.size(); ++i) menu.addItem(i + 1, waveIds[i]);
            menu.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(getButton(TRANS("Save stored WAV..."))),
                [safe = juce::Component::SafePointer(this), ids = waveIds](int choice) {
                    if (safe && juce::isPositiveAndBelow(choice - 1, ids.size()))
                        safe->chooseWaveDestination(ids[choice - 1]);
                });
        }

        void chooseWaveDestination(const juce::String& id) {
            if (busy || chooser || !waveIds.contains(id)) return;
            const auto folder = source == juce::File{} ? juce::File::getSpecialLocation(juce::File::userDocumentsDirectory)
                                                       : source.getParentDirectory();
            chooser = std::make_shared<juce::FileChooser>(TRANS("Save stored WAV..."),
                folder.getChildFile(juce::File::createLegalFileName(id) + ".wav"), "*.wav");
            updateControls();
            chooser->launchAsync(juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles
                                     | juce::FileBrowserComponent::warnAboutOverwriting,
                [safe = juce::Component::SafePointer(this), id](const juce::FileChooser& selected) {
                    if (!safe) return;
                    const auto output = selected.getResult();
                    const auto keepAlive = std::move(safe->chooser);
                    if (output == juce::File{}) { safe->updateControls(); return; }
                    safe->busy = true;
                    safe->updateControls();
                    safe->schedule([safe, project = safe->song, runtime = safe->python, opened = safe->source,
                                    supplied = safe->suppliedFiles(), id, output] {
                        const auto status = saveSdkReviewedFallbackWave(*project, runtime, id, opened, output, supplied);
                        juce::MessageManager::callAsync([safe, status, output] {
                            if (!safe) return;
                            safe->busy = false;
                            safe->updateControls();
                            safe->setMessage(status.failed() ? status.getErrorMessage() : TRANS("Saved") + "  " + output.getFileName());
                        });
                    });
                });
        }

        void refresh() {
            setMessage(song->rejectedPackage ? TRANS("Studio could not open this project. Review the SDK diagnostics below.")
                                             : juce::String{});
            busy = true;
            updateControls();
            result.setText(TRANS("Checking OSTFP package..."), false);
            schedule([safe = juce::Component::SafePointer(this), project = song, runtime = python,
                      supplied = suppliedFiles()] {
                juce::var data;
                const auto status = project->rejectedPackage ? inspectRejectedSdkPackage(*project, runtime, data)
                                                             : inspectSdkPackageReadiness(*project, runtime, data, supplied);
                juce::MessageManager::callAsync([safe, status, data] {
                    if (!safe) return;
                    safe->result.setText(status.failed() ? status.getErrorMessage() : formatSdkPackageReadiness(data), false);
                    safe->result.setCaretPosition(0);
                    safe->waveIds.clear();
                    if (const auto waves = data["retainedWaves"]; !safe->song->rejectedPackage && status.wasOk() && waves.isArray())
                        for (const auto& wave : *waves.getArray()) safe->waveIds.add(wave.toString());
                    if (!safe->waveIds.isEmpty() && !safe->getButton(TRANS("Save stored WAV..."))) {
                        safe->addButton(TRANS("Save stored WAV..."), 3);
                        safe->getButton(TRANS("Save stored WAV..."))->onClick = [safe] { if (safe) safe->selectWave(); };
                    }
                    safe->nativeDevices.clear();
                    if (const auto devices = data["nativeDevices"]; !safe->song->rejectedPackage && status.wasOk() && devices.isArray())
                        safe->nativeDevices = *devices.getArray();
                    if (!safe->nativeDevices.isEmpty() && !safe->getButton(TRANS("Check native plug-in restore..."))) {
                        safe->addButton(TRANS("Check native plug-in restore..."), 4);
                        safe->getButton(TRANS("Check native plug-in restore..."))->onClick = [safe] {
                            if (safe && !safe->busy && !safe->chooser && !safe->nativeDevices.isEmpty())
                                showSdkNativeRestoreDialog(*safe.getComponent(), safe->song, safe->python,
                                    safe->suppliedFiles(), safe->nativeDevices, safe->schedule);
                        };
                    }
                    safe->busy = false;
                    safe->updateControls();
                });
            });
        }

        std::shared_ptr<const SdkScoreInspection> song;
        juce::File python;
        juce::File source;
        std::function<void(std::function<void()>)> schedule;
        juce::Array<juce::File> files;
        juce::StringArray waveIds;
        juce::Array<juce::var> nativeDevices;
        std::shared_ptr<juce::FileChooser> chooser;
        juce::TextEditor result;
        bool busy = false;
    };
    auto* dialog = new ReadinessWindow(owner, std::move(song), std::move(python), std::move(source), std::move(schedule));
    dialog->enterModalState(true, nullptr, true);
    dialog->refresh();
}

void showSdkProjectHistory(juce::Component& owner, const juce::Result& status, const juce::var& report, SdkHistorySave save) {
    auto* dialog = new juce::AlertWindow(TRANS("Project history"), {}, juce::MessageBoxIconType::NoIcon, &owner);
    if (status.failed()) dialog->addTextBlock(status.getErrorMessage());
    else {
        dialog->addTextBlock(TRANS("A checkpoint stores the project as it was when opened, before pending edits."));
        const auto generation = report["generation"];
        if (generation.isObject()) {
            const auto detail = generation.hasProperty("error") ? generation["error"].toString()
                : generation["path"].toString() + "   SHA-256 " + generation["sha256"].toString();
            dialog->addTextBlock(TRANS("Generation input") + "   " + generation["id"].toString() + "\n" + detail);
        }
        const auto entries = report["entries"];
        if (entries.size() == 0) dialog->addTextBlock(TRANS("No stored project history."));
        else {
            juce::StringArray labels;
            int first = -1;
            for (const auto& row : *entries.getArray()) {
                if (first < 0 && bool(row["restorable"])) first = labels.size();
                auto label = row["id"].toString().replaceCharacters("\r\n\t", "   ") + "  /  OSTFP " + row["version"].toString()
                    + "  /  " + juce::File::descriptionOfSizeInBytes(juce::int64(row["bytes"]));
                if (bool(row["migration"])) label += "  /  " + TRANS("Migration source");
                if (!bool(row["restorable"])) label += "  /  " + TRANS("Inspection only");
                labels.add(label);
            }
            dialog->addComboBox("historyEntry", labels, TRANS("Stored project"));
            auto* selected = dialog->getComboBoxComponent("historyEntry");
            selected->setSelectedItemIndex(std::max(0, first), juce::dontSendNotification);
            const auto text = TRANS("Restore a copy...");
            dialog->addButton(text, 1);
            auto* restore = dialog->getButton(text);
            selected->onChange = [entries, selected, restore] {
                restore->setEnabled(bool(entries[selected->getSelectedItemIndex()]["restorable"]));
            };
            selected->onChange();
            restore->onClick = [selected, dialog, save] { save(selected->getSelectedItemIndex(), false, *dialog); };
        }
        juce::StringArray roles;
        for (const auto& role : *report["evidenceRoles"].getArray()) roles.add(role.toString());
        if (!roles.isEmpty())
            dialog->addTextBlock(TRANS("Creating a checkpoint reissues these embedded evidence records:") + " " + roles.joinIntoString(", "));
        const auto text = roles.isEmpty() ? TRANS("Save checkpoint copy...") : TRANS("Reissue and save checkpoint...");
        dialog->addButton(text, 2);
        dialog->getButton(text)->onClick = [dialog, save, reissue = !roles.isEmpty()] { save(std::nullopt, reissue, *dialog); };
    }
    dialog->addButton(TRANS("Close"), 0, juce::KeyPress(juce::KeyPress::escapeKey));
    dialog->enterModalState(true, nullptr, true);
}

namespace {
using AudioWindow = juce::Component::SafePointer<juce::AlertWindow>;

class VisitDetailWindow final : public juce::AlertWindow {
public:
    using AlertWindow::AlertWindow;
    juce::TextEditor midiPreview;
};

juce::String midiParameter(const juce::var& row) {
    const auto kind = row["kind"].toString();
    return kind == "controlChange" ? "CC " + row["controller"].toString()
        : kind == "pitchBend" ? TRANS("Pitch bend") : TRANS("Program");
}

void addMidiEntryControls(VisitDetailWindow& detail, const juce::var& entry, const juce::var& tick, SdkEntryOutput output) {
    const auto buses = entry["buses"];
    const auto sourceEntry = entry["sourceEntryTick"];
    juce::StringArray summary;
    if (!sourceEntry.isVoid()) summary.add(TRANS("MIDI setup at source tick") + "  " + sourceEntry.toString());
    if (int(entry["priorEvents"]) > 0)
        summary.add(TRANS("Earlier MIDI events with no restored value") + "  " + entry["priorEvents"].toString());
    if (int(entry["unsupportedTracks"]) > 0)
        summary.add(TRANS("Tracks outside fixed MIDI inspection") + "  " + entry["unsupportedTracks"].toString());
    if (!sourceEntry.isVoid() && tick.toString() != sourceEntry.toString())
        summary.add(TRANS("Visit tick for sending this setup") + "  " + entry["visitEntryTick"].toString());
    if (!summary.isEmpty()) detail.addTextBlock(summary.joinIntoString("\n"));
    if (buses.size() == 0) return;
    juce::StringArray names;
    for (const auto& bus : *buses.getArray())
        names.add(bus["bus"].toString().isEmpty() ? TRANS("Undeclared MIDI bus") : bus["bus"].toString());
    detail.addComboBox("midiBus", names, TRANS("Logical MIDI bus"));
    auto* select = detail.getComboBoxComponent("midiBus");
    select->setSelectedItemIndex(0, juce::dontSendNotification);
    auto* preview = &detail.midiPreview;
    preview->setName(TRANS("Authored MIDI messages"));
    preview->setReadOnly(true);
    preview->setMultiLine(true);
    preview->setSize(380, 116);
    detail.addCustomComponent(preview);
    const auto save = TRANS("Save setup MIDI...");
    const auto send = TRANS("Send setup to output...");
    detail.addButton(save, 1);
    detail.addButton(send, 2);
    auto update = [select, buses, preview, &detail, save, send, external = output.externalMidi] {
        const auto bus = buses[select->getSelectedItemIndex()];
        juce::StringArray lines;
        for (const auto& row : *bus["messages"].getArray()) {
            const auto kind = row["kind"].toString();
            auto label = midiParameter(row);
            if (kind == "programChange") {
                if (row["bank"].toString() == "explicit")
                    label += " (" + TRANS("Bank MSB/LSB") + " " + row["msb"].toString() + "/" + row["lsb"].toString() + ")";
                else if (row["bank"].toString() == "missing-bank") label += " (" + TRANS("Uses destination bank state") + ")";
            }
            lines.add("Ch " + (row["channel"].isVoid() ? "?" : row["channel"].toString()) + "   " + label + "   " + row["value"].toString());
        }
        if (const auto* states = bus["state"].getArray(); states && !states->isEmpty()) {
            lines.add({});
            lines.add(TRANS("Resulting entry state"));
            for (const auto& row : *states)
                lines.add("Ch " + row["channel"].toString() + "   " + midiParameter(row) + "   "
                    + (row["value"].isVoid() ? "?" : row["value"].toString()));
        }
        const bool ready = bool(bus["ready"]);
        if (!ready && std::any_of(bus["messages"].getArray()->begin(), bus["messages"].getArray()->end(), [](const auto& row) {
                return row["ordering"].toString() != "unique-key" || row["bank"].toString() == "ambiguous-order";
            })) lines.insert(0, TRANS("Unresolved route or event order. Sending is unavailable."));
        preview->setText(lines.joinIntoString("\n"), false);
        preview->setCaretPosition(0);
        detail.getButton(save)->setEnabled(ready);
        detail.getButton(send)->setEnabled(ready && external);
    };
    select->onChange = update;
    update();
    auto act = [&detail, buses, select, output](SdkEntryAction action) {
        juce::MidiBuffer messages;
        const auto status = buildSdkEntryMidi(buses[select->getSelectedItemIndex()], messages);
        if (status.failed()) detail.setMessage(status.getErrorMessage());
        else output.perform(action, messages, detail);
    };
    detail.getButton(save)->onClick = [act] { act(SdkEntryAction::saveMidi); };
    detail.getButton(send)->onClick = [act] { act(SdkEntryAction::sendMidi); };
}

void showVisitPlaybackDetails(juce::AlertWindow& owner, const juce::var& info) {
    juce::StringArray lines;
    const auto group = [&](const juce::String& label, int count, int shown) {
        if (!lines.isEmpty()) lines.add({});
        lines.add(label + "  " + juce::String(count));
        if (count > shown) lines.add(TRANS("Additional rows") + "  " + juce::String(count - shown));
    };
    lines.add(TRANS("Visit tick / source tick") + "  " + info["visitTick"].toString() + " / " + info["sourceTick"].toString());
    const auto lanes = info["automation"];
    group(TRANS("Production automation"), int(info["automationCount"]), lanes.size());
    for (const auto& row : *lanes.getArray()) {
        const auto value = row["value"];
        auto display = value.toString();
        if (value.isVoid()) display = TRANS("Unresolved");
        else if (value.isBool()) display = bool(value) ? TRANS("On") : TRANS("Off");
        lines.add(row["lane"].toString() + "   " + row["kind"].toString() + " / " + row["target"].toString()
                  + " / " + row["parameter"].toString() + " = " + display + "   (" + juce::translate(row["source"].toString()) + ")");
    }
    const auto routes = info["routes"];
    group(TRANS("Mixer routing"), int(info["routeCount"]), routes.size());
    for (const auto& row : *routes.getArray())
        lines.add(row["from"].toString() + " -> " + row["to"].toString() + "   " + juce::translate(row["kind"].toString())
                  + " " + row["id"].toString() + "   " + juce::translate(row["gate"].toString()) + " " + row["tap"].toString());
    const auto entry = info["midiEntry"], earlier = entry["earlier"];
    group(TRANS("Earlier MIDI events with no restored value"), int(entry["priorEvents"]), earlier.size());
    for (const auto& row : *earlier.getArray())
        lines.add(TRANS("Tick") + " " + row["tick"].toString() + "   " + row["track"].toString() + " / "
                  + row["clip"].toString() + " / " + row["event"].toString() + "   " + row["kind"].toString()
                  + "   " + row["bus"].toString() + "  Ch " + (row["channel"].isVoid() ? "?" : row["channel"].toString())
                  + "   " + juce::translate(row["route"].toString()));
    auto* details = new VisitDetailWindow(TRANS("Mixer and MIDI at this tick"), {}, juce::MessageBoxIconType::NoIcon, &owner);
    auto& view = details->midiPreview;
    view.setMultiLine(true);
    view.setReadOnly(true);
    view.setSize(490, 240);
    view.setText(lines.joinIntoString("\n"), false);
    view.setCaretPosition(0);
    details->addCustomComponent(&view);
    details->addButton(TRANS("Close"), 0, juce::KeyPress(juce::KeyPress::escapeKey));
    details->enterModalState(true, nullptr, true);
}

void showVisitDetail(juce::Component& parent, const juce::String& caption, const juce::Result& status,
                     const juce::var& info, SdkEntryOutput output) {
    juce::StringArray lines;
    if (status.failed()) lines.add(status.getErrorMessage());
    else {
        for (const auto& row : *info["groups"].getArray())
            lines.add(row["group"].toString() + " / " + (row["comp"].isVoid() ? TRANS("No active comp") : row["comp"].toString())
                + " / " + (row["source"].toString() == "visit" ? TRANS("Visit override") : TRANS("Saved selection")));
        if (lines.isEmpty()) lines.add(TRANS("No audio take groups intersect this visit."));
        lines.add(TRANS("Segments") + "  " + info["segments"].toString() + "    " + TRANS("Audio slices") + "  " + info["slices"].toString());
        if (info.hasProperty("checkedIntervals"))
            lines.add(TRANS("Checked intervals") + "  " + info["checkedIntervals"].toString()
                      + "    " + TRANS("Visit end tick") + "  " + info["visitEnd"].toString());
        if (info.hasProperty("visitError")) lines.add(info["visitError"].toString());
        if (info.hasProperty("visitTick")) {
            lines.add(TRANS("Visit tick / source tick") + "  " + info["visitTick"].toString() + " / " + info["sourceTick"].toString());
            lines.add(TRANS("Tracks") + "  " + info["trackCount"].toString());
            for (const auto& track : *info["tracks"].getArray())
                lines.add(track["id"].toString() + "   " + track["status"].toString() + "   " + track["role"].toString());
            lines.add(TRANS("Active note gates") + "  " + info["gateCount"].toString() + "    MIDI  " + info["midiCount"].toString());
            for (const auto& gate : *info["gates"].getArray())
                lines.add(gate["track"].toString() + " / " + gate["clip"].toString() + " / " + gate["id"].toString()
                    + "    " + gate["on"].toString() + " - " + gate["off"].toString()
                    + (bool(gate["conditional"]) ? "   " + TRANS("Conditional") : juce::String{}));
            if (const auto* events = info["midiEvents"].getArray(); events && !events->isEmpty()) {
                lines.add(TRANS("MIDI events at this tick (track / clip / event)"));
                for (const auto& event : *events) {
                    const auto target = event["target"].toString();
                    lines.add(event["track"].toString() + " / " + event["clip"].toString() + " / " + event["id"].toString()
                        + "    " + juce::translate(event["status"].toString()) + (target.isEmpty() ? juce::String{} : "   " + target));
                }
            }
            const auto omitted = int(info["trackCount"]) - info["tracks"].size() + int(info["gateCount"]) - info["gates"].size()
                + int(info["midiCount"]) - info["midiEvents"].size();
            if (omitted > 0) lines.add(TRANS("Additional rows") + "  " + juce::String(omitted));
        }
    }
    auto* detail = new VisitDetailWindow(caption, {}, juce::MessageBoxIconType::NoIcon, &parent);
    detail->addTextBlock(lines.joinIntoString("\n"));
    if (status.wasOk() && info.hasProperty("midiEntry")) {
        addMidiEntryControls(*detail, info["midiEntry"], info["sourceTick"], std::move(output));
        const auto label = TRANS("Mixer and MIDI at this tick");
        detail->addButton(label, 3);
        detail->getButton(label)->onClick = [detail, info] { showVisitPlaybackDetails(*detail, info); };
    }
    detail->addButton(TRANS("Close"), 0, juce::KeyPress(juce::KeyPress::escapeKey));
    detail->enterModalState(true, nullptr, true);
}

void reviewSavedComp(AudioWindow dialog, AudioWindow owner, std::shared_ptr<SdkCopyEdits> edits,
                     const juce::Result& status, juce::var review) {
    const auto* refs = review["references"].getArray();
    const bool hasRenders = refs && !refs->isEmpty();
    const bool retire = hasRenders && bool(review["canRetire"]);
    const bool blocked = status.failed() || bool(review["requiresReview"]) || (hasRenders && !retire);
    const auto name = [](const juce::var& v) { return v.isVoid() ? TRANS("No active comp") : v.toString(); };
    auto* confirm = new juce::AlertWindow(TRANS("Review audio edit"), {}, juce::MessageBoxIconType::NoIcon, dialog.getComponent());
    juce::StringArray lines;
    if (status.failed()) lines.add(status.getErrorMessage());
    else {
        const auto& choice = review["comp"];
        auto next = name(choice);
        auto previous = name(review["previous"]);
        if (choice["mode"].toString() == "move") {
            lines.add(TRANS("Source ticks"));
            next = choice["tick"].toString();
        } else if (choice["mode"].toString() == "crop") {
            lines.add(TRANS("Start frame / frame count"));
            previous = review["previous"][0].toString() + " / " + review["previous"][1].toString();
            next = choice["start"].toString() + " / " + choice["count"].toString();
        } else if (choice.isObject()) {
            lines.add(choice["plan"].toString() + " / " + choice["visit"].toString());
            next = choice["mode"].toString() == "inherit" ? TRANS("Saved selection")
                : choice["value"].isVoid() ? TRANS("Silence") : choice["value"].toString();
        }
        lines.add(review["group"].toString() + "   " + previous + "  ->  " + next);
        if (bool(review["requiresReview"])) lines.add(TRANS("Additional package dependencies require review before this selection can be saved."));
    }
    if (hasRenders) {
        lines.add(TRANS("Affected renders (render / region / location)"));
        for (const auto& ref : *refs)
            lines.add(ref["render"].toString() + " / " + ref["region"].toString() + " / " + ref["pointer"].toString());
        if (!retire) lines.add(TRANS("This package version retains referenced renders and cannot save this change."));
        else if (!blocked) lines.add(TRANS("Retirement removes the listed renders and eligible inactive outputs or comps. The copy keeps the preceding package in its history."));
    }
    confirm->addTextBlock(lines.joinIntoString("\n"));
    if (!blocked) confirm->addButton(retire ? TRANS("Retire listed renders in copy") : TRANS("Use in project copy"), 1);
    confirm->addButton(blocked ? TRANS("Close") : TRANS("Cancel"), 0, juce::KeyPress(juce::KeyPress::escapeKey));
    confirm->enterModalState(true, juce::ModalCallbackFunction::create([dialog, owner, edits, review, retire](int ok) mutable {
        if (!dialog || !owner || ok != 1) return;
        const auto& choice = review["comp"];
        for (int i = edits->audioComps.size(); --i >= 0;) {
            const auto& pending = edits->audioComps.getReference(i);
            if (pending["group"] == review["group"] && pending["comp"]["plan"] == choice["plan"]
                && pending["comp"]["visit"] == choice["visit"]) edits->audioComps.remove(i);
        }
        if (choice.isObject() ? review["digest"] != review["resultDigest"] : review["previous"] != choice) {
            review.getDynamicObject()->setProperty("retire", retire);
            edits->audioComps.add(review);
        }
        owner->setMessage(owner->getProperties()["scoreOverview"].toString() + "\n"
            + TRANS("Pending audio edits for Save project copy") + "  " + juce::String(edits->audioComps.size()));
        dialog->exitModalState(0);
    }), true);
}
}

void showSdkAudioReport(juce::AlertWindow& overview, const juce::String& report, const SdkScoreInspection& inspected,
                        juce::Array<juce::var> groups, std::shared_ptr<SdkCopyEdits> edits, SdkAudioInspector inspect, SdkEntryOutput output,
                        juce::Array<juce::var> regions) {
    AudioWindow owner(&overview);
    AudioWindow dialog(new juce::AlertWindow(TRANS("Audio model"), {}, juce::MessageBoxIconType::NoIcon, &overview));
    dialog->addTextBlock(report);
    std::vector<std::pair<juce::String, juce::String>> visits;
    if (inspected.score) {
        juce::StringArray labels;
        std::vector<std::pair<juce::String, juce::String>> visits;
        int initialVisit = 0;
        for (const auto& plan : inspected.score->performancePlans)
            for (const auto& visit : plan.visits) {
                if (plan.id.find('\0') != std::string::npos || visit.id.find('\0') != std::string::npos) continue;
                visits.emplace_back(juce::String(plan.id), juce::String(visit.id));
                if (inspected.preparedVisit && inspected.preparedVisit->planId == visits.back().first
                    && inspected.preparedVisit->visitId == visits.back().second) initialVisit = labels.size();
                labels.add(visits.back().first + " / " + visits.back().second);
            }
        if (!visits.empty()) {
            dialog->addComboBox("visit", labels, TRANS("Performance plan / visit"));
            dialog->getComboBoxComponent("visit")->setSelectedItemIndex(initialVisit, juce::dontSendNotification);
            dialog->addTextEditor("visitTick", {}, TRANS("Visit tick (blank for whole visit)"));
            const auto label = TRANS("Inspect saved playback");
            dialog->addButton(label, 2);
            dialog->getButton(label)->onClick = [dialog, visits, inspect, output, label] {
                const auto index = dialog->getComboBoxComponent("visit")->getSelectedItemIndex();
                if (!juce::isPositiveAndBelow(index, int(visits.size()))) return;
                const auto [plan, visit] = visits[size_t(index)];
                dialog->getButton(label)->setEnabled(false);
                const auto tick = dialog->getTextEditorContents("visitTick").trim();
                inspect(SdkAudioQuery::visit, plan, juce::Array<juce::var>{visit, tick}, [dialog, label, output, caption = plan + " / " + visit](juce::Result status, juce::var info) {
                    if (!dialog) return;
                    dialog->getButton(label)->setEnabled(true);
                    showVisitDetail(*dialog.getComponent(), caption, status, info, output);
                });
            };
        }
    }
    if (!regions.isEmpty()) {
        const auto label = TRANS("Edit audio region...");
        dialog->addButton(label, 3);
        dialog->getButton(label)->onClick = [dialog, owner, edits, inspect, label, regions] {
            juce::PopupMenu menu;
            for (int i = 0; i < regions.size(); ++i)
                menu.addItem(i + 1, regions[i]["id"].toString() + "   " + regions[i]["rate"].toString() + " Hz");
            menu.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(dialog->getButton(label)),
                [dialog, owner, edits, inspect, regions, label](int index) {
                    if (!dialog || !owner || !juce::isPositiveAndBelow(index - 1, regions.size())) return;
                    const auto row = regions[index - 1];
                    const auto id = row["id"].toString();
                    AudioWindow form(new juce::AlertWindow(id, TRANS("A new edit replaces the pending edit for this region."),
                                                           juce::MessageBoxIconType::NoIcon, dialog.getComponent()));
                    form->addTextEditor("tick", row["tick"].toString(), TRANS("Move to source tick"));
                    form->addTextEditor("start", row["start"].toString(), TRANS("Crop from source frame"));
                    form->addTextEditor("count", row["count"].toString(), TRANS("Frame count"));
                    form->addButton(TRANS("Review move"), 1);
                    form->addButton(TRANS("Review crop"), 2);
                    form->addButton(TRANS("Cancel"), 0, juce::KeyPress(juce::KeyPress::escapeKey));
                    form->enterModalState(true, juce::ModalCallbackFunction::create(
                        [form, dialog, owner, edits, inspect, id, label](int action) {
                            if (!form || !dialog || !owner || action == 0) return;
                            auto choice = std::make_unique<juce::DynamicObject>();
                            choice->setProperty("mode", action == 1 ? "move" : "crop");
                            for (const auto* field : {"tick", "start", "count"}) {
                                if ((action == 1) != (juce::String(field) == "tick")) continue;
                                const auto value = form->getTextEditorContents(field).trim();
                                if (value.isEmpty() || value.length() > 16 || !value.containsOnly("0123456789")
                                    || value.getLargeIntValue() > 9007199254740991LL) {
                                    dialog->setMessage(TRANS("Enter a non-negative integer within the SDK range."));
                                    return;
                                }
                                choice->setProperty(field, value.getLargeIntValue());
                            }
                            dialog->getButton(label)->setEnabled(false);
                            inspect(SdkAudioQuery::savedComp, id, juce::var(choice.release()),
                                [dialog, owner, edits, label](juce::Result status, juce::var review) {
                                    if (!dialog || !owner) return;
                                    dialog->getButton(label)->setEnabled(true);
                                    reviewSavedComp(dialog, owner, edits, status, review);
                                });
                        }), true);
                });
        };
    }
    if (!groups.isEmpty()) {
        const auto editButton = TRANS("Select comp for project copy...");
        dialog->addButton(editButton, 1);
        dialog->getButton(editButton)->onClick = [dialog, owner, groups = std::move(groups), edits, inspect, editButton, visits = std::move(visits)] {
            juce::PopupMenu menu;
            struct Choice { juce::String group; juce::var comp; };
            std::vector<Choice> choices;
            for (const auto& group : groups) {
                const auto id = group["group"].toString();
                auto selected = group["active"];
                bool savedPending = false, visitPending = false;
                for (const auto& pending : edits->audioComps) {
                    if (pending["group"].toString() != id) continue;
                    if (pending["comp"].isObject()) visitPending = true;
                    else { savedPending = true; selected = pending["comp"]; }
                }
                juce::PopupMenu options;
                const auto add = [&](juce::var comp) {
                    choices.push_back({id, comp});
                    options.addItem(int(choices.size()), comp.isVoid() ? TRANS("No active comp") : comp.toString(),
                                    !visitPending, selected == comp);
                };
                add({});
                if (const auto* available = group["choices"].getArray()) for (const auto& comp : *available) add(comp);
                if (bool(group["visitEdits"]) && !visits.empty() && !savedPending) {
                    const auto index = dialog->getComboBoxComponent("visit")->getSelectedItemIndex();
                    if (juce::isPositiveAndBelow(index, int(visits.size()))) {
                        const auto& target = visits[size_t(index)];
                        juce::PopupMenu overrides;
                        const auto addVisit = [&](juce::String label, juce::var value, bool inherit) {
                            auto choice = std::make_unique<juce::DynamicObject>();
                            choice->setProperty("plan", target.first);
                            choice->setProperty("visit", target.second);
                            choice->setProperty("mode", inherit ? "inherit" : "override");
                            choice->setProperty("value", value);
                            choices.push_back({id, juce::var(choice.release())});
                            overrides.addItem(int(choices.size()), label);
                        };
                        addVisit(TRANS("Saved selection"), {}, true);
                        addVisit(TRANS("Silence"), {}, false);
                        if (const auto* available = group["choices"].getArray())
                            for (const auto& comp : *available) addVisit(comp.toString(), comp, false);
                        options.addSubMenu(TRANS("Visit override") + " / " + target.second, overrides);
                    }
                }
                menu.addSubMenu(id, options);
            }
            menu.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(dialog->getButton(editButton)),
                [dialog, owner, edits, inspect, editButton, choices = std::move(choices)](int index) {
                    if (!dialog || !owner || index < 1 || size_t(index) > choices.size()) return;
                    dialog->getButton(editButton)->setEnabled(false);
                    const auto& choice = choices[size_t(index - 1)];
                    inspect(SdkAudioQuery::savedComp, choice.group, choice.comp, [dialog, owner, edits, editButton](juce::Result status, juce::var review) {
                        if (!dialog || !owner) return;
                        dialog->getButton(editButton)->setEnabled(true);
                        reviewSavedComp(dialog, owner, edits, status, review);
                    });
                });
        };
    }
    dialog->addButton(TRANS("Close"), 0, juce::KeyPress(juce::KeyPress::escapeKey));
    dialog->enterModalState(true, nullptr, true);
}
}
