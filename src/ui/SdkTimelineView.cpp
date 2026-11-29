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

class Timeline final : public juce::Component, private juce::ListBoxModel {
public:
    explicit Timeline(std::shared_ptr<const ostf::OstfScoreOverview> s) : score(std::move(s)) {
        for (auto* box : {&tracks, &clips, &rate}) addAndMakeVisible(*box);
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
    void updateClips() {
        clips.clear(juce::dontSendNotification);
        clips.addItem(TRANS("All clips"), 1);
        if (const auto* track = selectedTrack())
            for (const auto& clip : track->clips)
                clips.addItem(displayText(clip.name && !clip.name->empty() ? *clip.name : clip.id), clips.getNumItems() + 1);
        clips.setSelectedId(1, juce::dontSendNotification);
        clips.setEnabled(clips.getNumItems() > 1);
        updateRows();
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
    void updateSelection() {
        juce::String info, positions;
        if (juce::isPositiveAndBelow(list.getSelectedRow(), getNumRows())) {
            const auto& row = rows[size_t(list.getSelectedRow())];
            info = TRANS("Source ticks") + "   " + juce::String(row.start()) + " - " + juce::String(row.end());
            if (row.note) {
                info += "    " + TRANS("Clip offset") + "  " + juce::String(row.note->relativeStartTick);
                if (row.note->velocity) info += "    " + TRANS("Velocity") + "  " + juce::String(int(*row.note->velocity));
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
    std::vector<EventRow> rows;
    std::uint64_t firstTick = 0, lastTick = 0;
    juce::ComboBox tracks, clips, rate;
    juce::Label axis, details, frames, empty;
    juce::ListBox list;
};

class OverviewWindow final : public juce::AlertWindow {
public:
    OverviewWindow(const juce::String& title, const SdkScoreInspection& inspection, juce::Component& owner)
        : AlertWindow(title, inspection.description, juce::MessageBoxIconType::InfoIcon, &owner) {
        timeline.setButtonText(TRANS("Clip and note timeline"));
        timeline.setSize(230, 28);
        timeline.onClick = [this, score = inspection.score] {
            juce::DialogWindow::LaunchOptions options;
            options.dialogTitle = TRANS("Clip and note timeline") + " / " + displayText(score->title);
            options.dialogBackgroundColour = juce::Colour(0xff222c34);
            options.content.setOwned(new Timeline(score));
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
    const SdkScoreInspection& inspection, juce::Component& owner) {
    return std::make_unique<OverviewWindow>(title, inspection, owner);
}
}
