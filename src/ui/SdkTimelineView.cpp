#include "ui/SdkTimelineView.h"
#include "ostf/ostfp_manifest_json.hpp"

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

class Timeline final : public juce::Component, private juce::ListBoxModel {
public:
    Timeline(std::shared_ptr<const ostf::OstfScoreOverview> s, juce::var groups, std::shared_ptr<SdkCopyEdits> pending,
             SdkCopyTool tool, std::function<void()> onEdit)
        : score(std::move(s)), takeGroups(std::move(groups)), edits(std::move(pending)), propose(std::move(tool)), changed(std::move(onEdit)) {
        for (auto* box : {&tracks, &clips, &rate}) addAndMakeVisible(*box);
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
        tracks.onChange = [this] { updateClips(); };
        clips.onChange = [this] { updateRows(); };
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
        setVelocity.onClick = [this] { editVelocity(false); };
        resetVelocity.onClick = [this] { editVelocity(true); };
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

    ~Timeline() override { list.setModel(nullptr); }
    void paint(juce::Graphics& g) override { g.fillAll(juce::Colour(0xff222c34)); }
    void resized() override {
        auto area = getLocalBounds().reduced(12);
        auto controls = area.removeFromTop(30);
        rate.setBounds(controls.removeFromRight(108).reduced(2, 0));
        tracks.setBounds(controls.removeFromLeft(controls.getWidth() / 2).reduced(2, 0));
        clips.setBounds(controls.reduced(2, 0));
        if (owners.isVisible()) owners.setBounds(area.removeFromTop(28).reduced(2, 1));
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
        axis.setBounds(area.removeFromTop(26));
        list.setBounds(area);
        empty.setBounds(area);
    }

private:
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
        const int selected = clips.getSelectedId() - 2; // "All clips" precedes the individual clips.
        firstTick = selected < 0 ? 0 : std::numeric_limits<std::uint64_t>::max();
        lastTick = selected < 0 ? score->timeline.durationTicks.value_or(0) : 0;
        if (const auto* track = selectedTrack()) {
            for (size_t i = 0; i < track->clips.size(); ++i) {
                if (selected >= 0 && i != size_t(selected)) continue;
                const auto& clip = track->clips[i];
                if (owner() && !owner()->clips.contains(juce::String(clip.id))) continue;
                rows.push_back({clip, nullptr});
                for (const auto& note : clip.notes) rows.push_back({clip, &note});
            }
        }
        for (const auto& row : rows) {
            firstTick = std::min(firstTick, row.start());
            lastTick = std::max(lastTick, row.end());
        }
        const bool populated = !rows.empty();
        axis.setText(populated ? TRANS("Source ticks") + "   " + juce::String(firstTick) + " - " + juce::String(lastTick) : juce::String{},
                     juce::dontSendNotification);
        empty.setText(score->tracks.empty() ? TRANS("No tracks") : TRANS("No clips on this track"), juce::dontSendNotification);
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
            return plot.getX() + int(double(tick - firstTick) / double(std::max<std::uint64_t>(1, lastTick - firstTick)) * (plot.getWidth() - 1));
        };
        const int begin = position(row.start());
        const auto colour = row.note ? juce::Colour(0xff9be0cf) : juce::Colour(0xff7fadd6);
        g.setColour(row.enabled() ? colour : juce::Colour(0xff829197));
        auto bar = juce::Rectangle<int>(begin, height / 4, std::max(1, position(row.end()) - begin), height / 2);
        if (row.enabled()) g.fillRect(bar); else g.drawRect(bar);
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
    void updateSelection() {
        juce::String info, positions;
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
                velocity.setValue(pending ? it->after : row.note->velocity.value_or(64), juce::dontSendNotification);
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
            positions = TRANS("Sample frames") + "   " + sdkFramePosition(*score, row.start(), hz) + " - " + sdkFramePosition(*score, row.end(), hz);
        }
        details.setText(info, juce::dontSendNotification);
        frames.setText(positions, juce::dontSendNotification);
        details.setTooltip(info);
        frames.setTooltip(positions);
    }
    std::shared_ptr<const ostf::OstfScoreOverview> score;
    juce::var takeGroups;
    std::shared_ptr<SdkCopyEdits> edits;
    SdkCopyTool propose;
    std::function<void()> changed;
    juce::Slider velocity;
    juce::TextButton setVelocity, resetVelocity;
    juce::TextButton split, scales, clearTools;
    juce::ComboBox owners;
    std::vector<ClipOwner> ownerList;
    std::vector<EventRow> rows;
    std::uint64_t firstTick = 0, lastTick = 0;
    juce::ComboBox tracks, clips, rate;
    juce::Label axis, details, frames, empty;
    juce::ListBox list;
};

class OverviewWindow final : public juce::AlertWindow {
public:
    OverviewWindow(const juce::String& title, const SdkScoreInspection& inspection, juce::Component& owner,
                   std::shared_ptr<SdkCopyEdits> edits, SdkCopyTool propose)
        : AlertWindow(title, inspection.description, juce::MessageBoxIconType::InfoIcon, &owner) {
        timeline.setButtonText(TRANS("Clip and note timeline"));
        timeline.setSize(320, 28);
        timeline.onClick = [this, score = inspection.score, groups = inspection.takeGroups, edits, propose] {
            juce::DialogWindow::LaunchOptions options;
            options.dialogTitle = TRANS("Clip and note timeline") + " / " + displayText(score->title);
            options.dialogBackgroundColour = juce::Colour(0xff222c34);
            options.content.setOwned(new Timeline(score, groups, edits, propose, [safe = juce::Component::SafePointer<OverviewWindow>(this), edits] {
                auto text = TRANS("Clip and note timeline");
                if (!edits->velocities.empty()) text += "  /  " + TRANS("Edited notes") + " " + juce::String(edits->velocities.size());
                if (!edits->proposals.empty()) text += "  /  " + TRANS("Tool proposals") + " " + juce::String(edits->proposals.size());
                if (safe) safe->timeline.setButtonText(text);
            }));
            options.componentToCentreAround = this;
            options.associatedComponent = this;
            options.useNativeTitleBar = true;
            options.resizable = true;
            timelineWindow = options.launchAsync();
            if (timelineWindow) timelineWindow->setResizeLimits(460, 260, 3200, 2000);
        };
        addCustomComponent(&timeline);
    }
    ~OverviewWindow() override {
        if (timelineWindow) timelineWindow->exitModalState(0);
        removeCustomComponent(0);
    }
private:
    juce::TextButton timeline;
    juce::Component::SafePointer<juce::DialogWindow> timelineWindow;
};
}

std::unique_ptr<juce::AlertWindow> makeSdkOverviewWindow(const juce::String& title,
    const SdkScoreInspection& inspection, juce::Component& owner, std::shared_ptr<SdkCopyEdits> edits, SdkCopyTool tool) {
    return std::make_unique<OverviewWindow>(title, inspection, owner, std::move(edits), std::move(tool));
}
}
