#include "ui/MainComponent.h"
#include "ui/SdkPitch.h"

void AudioClipEditor::offerSdkPitchCopy(ostfstudio::ProjectAudio clip, juce::int64 offset, juce::int64 count) {
    const auto title = TRANS("SDK pitch / Export source note");
    const auto warn = [title](const juce::String& text) {
        juce::AlertWindow::showMessageBoxAsync(juce::MessageBoxIconType::WarningIcon, title, text);
    };
    if (clip.startFrame < 0 || clip.startFrame > UINT32_MAX - offset || count > 96000) {
        warn(TRANS("Select a note lasting about 50 ms to 2 seconds."));
        return;
    }
    const auto first = clip.startFrame + offset;
    juce::Component::SafePointer<AudioClipEditor> self(this);
    juce::Component::SafePointer<juce::AlertWindow> form(new juce::AlertWindow(title,
        TRANS("Export only the original source note to a new WAV. No warp, gain or previous edits. Mono 16-bit, 16 to 48 kHz, up to 2 seconds."),
        juce::MessageBoxIconType::NoIcon, this));
    form->addTextEditor("cents", "0", TRANS("Pitch shift in cents (-600 to 600)"));
    form->addButton(TRANS("Measure and render"), 1, juce::KeyPress(juce::KeyPress::returnKey));
    form->addButton(TRANS("Cancel"), 0, juce::KeyPress(juce::KeyPress::escapeKey));
    form->enterModalState(true, juce::ModalCallbackFunction::create(
        [self, form, clip, first, count, title, warn](int choice) {
            if (!choice || !form || !self) return;
            const auto value = form->getTextEditorContents("cents").trim();
            const auto digits = value.startsWithChar('-') || value.startsWithChar('+') ? value.substring(1) : value;
            const int cents = value.getIntValue();
            if (digits.isEmpty() || digits.length() > 3 || !digits.containsOnly("0123456789") || cents < -600 || cents > 600) {
                warn(TRANS("Select one short note and a shift between -600 and 600 cents."));
                return;
            }
            self->analyser.addJob([self, clip, first, count, cents, title, warn] {
                std::unique_ptr<juce::InputStream> input;
                if (clip.embedded.isEmpty()) input = clip.localFile.createInputStream();
                else input = std::make_unique<juce::MemoryInputStream>(clip.embedded, false);
                auto copy = std::make_shared<ostfstudio::SdkPitchCopy>();
                const auto result = ostfstudio::makeSdkPitchCopy(std::move(input), first, count, cents, *copy);
                juce::MessageManager::callAsync([self, result, copy, cents, title, warn] {
                    if (!self) return;
                    if (result.failed()) { warn(result.getErrorMessage()); return; }
                    const auto measured = TRANS("Median source pitch") + "  " + juce::String(copy->medianHz, 2)
                        + " Hz    /    " + juce::String(cents) + " cents";
                    auto chooser = std::make_shared<juce::FileChooser>(title + "    " + measured,
                        juce::File::getSpecialLocation(juce::File::userDocumentsDirectory).getNonexistentChildFile("SDK pitch", ".wav"), "*.wav");
                    chooser->launchAsync(juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles,
                        [self, chooser, copy, warn](const juce::FileChooser& selected) {
                            if (!self || selected.getResult() == juce::File{}) return;
                            auto file = selected.getResult();
                            if (file.getFileExtension().isEmpty()) file = file.withFileExtension("wav");
                            if (auto saved = ostfstudio::saveSdkPitchCopy(file, *copy); saved.failed()) warn(saved.getErrorMessage());
                        });
                });
            });
        }), true);
}

void MainComponent::setupAudioNoteEditing() {
    audioEditor_.noteCommand=[this](AudioClipEditor::NoteCommand op,juce::int64 tick,int transpose) {
        using Cmd=AudioClipEditor::NoteCommand;
        if (!project_ || !selectedTrack_ || recordTrack_ || livePerformanceActive_) return false;
        auto* active=clipOn(*selectedTrack_);
        if (!active) return false;
        if (op==Cmd::copy) { copiedAudioNote_=*active; return true; }
        const auto* source=op==Cmd::paste ? (copiedAudioNote_?&*copiedAudioNote_:nullptr) : active;
        if (!source || source->muted) return false;
        auto note=*source;
        if (op!=Cmd::erase) {
            if (project_->audio.size()>=project_->maxAudioRegions) return false;
            if (op==Cmd::paste) tick=cursorTick_;
            if (op==Cmd::duplicate) tick=source->startTick+source->durationTicks;
            if (tick<0 || note.durationTicks<1 || tick+note.durationTicks>project_->playbackEndTick()) return false;
            if (project_->importedProduction && note.track!=*selectedTrack_) return false;
            note.track=*selectedTrack_;
            note.startTick=tick; note.regionId="region-"+juce::Uuid().toString();
            if (op==Cmd::draw) {
                if (std::abs(transpose)>24) return false;
                note.timing.pitches.clear();
                if (transpose) note.timing.pitches.push_back({0,1,transpose});
            }
            const auto fade=std::clamp<juce::int64>(std::llround(project_->clock.tickAt(project_->clock.secondsAt(tick)+.003)-tick),1,note.durationTicks);
            note.fadeInTicks=std::max(note.fadeInTicks,fade); note.fadeOutTicks=std::max(note.fadeOutTicks,fade);
        }
        const bool playing=transportActive_;
        if (playing) stopTransport();
        auto before=project_->audio;
        if (op==Cmd::erase) {
            active->muted=true;
            for (const auto& neighbour:project_->audio)
                if (neighbour.track==*selectedTrack_ && !neighbour.muted) { selectedAudioId_=neighbour.regionId; break; }
        } else {
            selectedAudioId_=note.regionId;
            project_->audio.push_back(std::move(note));
        }
        rememberAudioEdit(std::move(before),{},op==Cmd::erase?"Silence audio note":"Place audio note");
        waveforms_.load(project_->audio);
        markSessionEdited(); finishNoteEdit(playing); refreshTrackTheory(*selectedTrack_);
        return true;
    };
    audioEditor_.selectRegion=[this](const juce::String& id) {
        selectedAudioId_=id;
        if (auto* clip=selectedTrack_?clipOn(*selectedTrack_):nullptr)
            clipLane_.selected=1.+double(clip->startTick)/project_->ticksPerBar;
        refreshEditor(); repaint();
    };
    audioEditor_.trackNotes=[this]() -> const std::vector<ostfstudio::PitchedNote>* {
        return selectedTrack_ && *selectedTrack_<audioTheoryNotes_.size() ? &audioTheoryNotes_[*selectedTrack_] : nullptr;
    };
    audioEditor_.onSeparate=[this](const std::vector<double>& edges) {
        if (!project_ || !selectedTrack_ || recordTrack_) return;
        auto* clip=clipOn(*selectedTrack_);
        if (!clip || clip->muted || edges.size()<3 || clip->timing.loop || clip->timing.phaseOffset ||
            clip->timing.sourceLimitTicks || clip->fadeInTicks || clip->fadeOutTicks) return;
        if (project_->audio.size()+edges.size()-1>project_->maxAudioRegions) {
            statusLabel_.setText(TRANS("Too many audio regions."),juce::dontSendNotification); return;
        }
        const auto total=waveforms_.frameCount(*clip);
        const auto onset=clip->sourceTick();
        const auto seconds=waveforms_.nativeSeconds(*clip);
        const auto end=std::llround(waveforms_.endTick(*clip,project_->clock));
        const auto& map=clip->timing;
        auto tick=[&](double src) {
            return std::llround(map.cycleTicks ? onset+map.timelinePhase(src)*map.cycleTicks :
                project_->clock.tickAt(project_->clock.secondsAt(onset)+seconds*src));
        };
        std::vector<ostfstudio::ProjectAudio> pieces;
        for (size_t i=1;i<edges.size();++i) {
            const auto a=edges[i-1], b=edges[i];
            const auto start=tick(a),stop=std::min(end,tick(b));
            const auto first=std::llround(a*total),last=std::llround(b*total);
            if (stop<=start || last<=first) {
                statusLabel_.setText(TRANS("This clip has a cropped or sub-tick note boundary."),juce::dontSendNotification); return;
            }
            if (stop!=tick(b)) {
                statusLabel_.setText(TRANS("This clip has a cropped or sub-tick note boundary."),juce::dontSendNotification); return;
            }
            auto part=*clip;
            part.regionId="region-"+juce::Uuid().toString();
            part.startTick=start; part.durationTicks=stop-start;
            part.startFrame+=first; part.frameCount=last-first; part.timing={};
            if (map.cycleTicks) {
                part.timing.cycleTicks=part.durationTicks; part.timing.preservePitch=map.preservePitch;
                const double left=map.timelinePhase(a),length=map.timelinePhase(b)-left;
                for (auto p:map.markers) if (p.source>a && p.source<b)
                    part.timing.markers.push_back({(p.position-left)/length,(p.source-a)/(b-a)});
            }
            for (auto p:map.pitches) if (p.end>a && p.start<b)
                part.timing.pitches.push_back({std::max(0.,(p.start-a)/(b-a)),std::min(1.,(p.end-a)/(b-a)),p.semitones});
            if (!part.timing.valid()) return;
            pieces.push_back(std::move(part));
        }
        const bool playing=transportActive_;
        if (playing) stopTransport();
        auto before=project_->audio;
        clip->muted=true;
        selectedAudioId_=pieces.front().regionId;
        project_->audio.insert(project_->audio.end(),pieces.begin(),pieces.end());
        rememberAudioEdit(std::move(before),{},"Separate audio notes");
        waveforms_.load(project_->audio);
        markSessionEdited(); finishNoteEdit(playing); refreshTrackTheory(*selectedTrack_);
    };
    audioEditor_.guideChanged=[this] {
        if (project_ && selectedTrack_) { refreshTrackTheory(*selectedTrack_); repaint(); }
    };
    audioEditor_.songEnd=[this]{ return project_ ? project_->playbackEndTick() : juce::int64{}; };
    audioEditor_.setPianoOptions(pianoSnap_.getSelectedId(),pianoColours_.getSelectedId());
    audioEditor_.gridChanged=[this](int id){ pianoSnap_.setSelectedId(id,juce::sendNotificationSync); };
    audioEditor_.colourChanged=[this](int id){ pianoColours_.setSelectedId(id,juce::sendNotificationSync); };
    audioEditor_.harmonySpans=[this](double start,double end) {
        std::vector<AudioClipEditor::HarmonySpan> spans;
        if (!theory_ || !selectedTrack_) return spans;
        for (auto i=theory_->firstCell(start);i<theory_->cells.size();++i) {
            const auto& cell=theory_->cells[i];
            if (cell.start>=end) break;
            const auto* chord=cell.chord<0 ? nullptr : &theory_->chords[size_t(cell.chord)];
            int scale=-1;
            if (*selectedTrack_<theoryTracks_.size() && i<theoryTracks_[*selectedTrack_].size())
                scale=theoryTracks_[*selectedTrack_][i].backgroundScale;
            const auto* s=scale<0 ? nullptr : &theory_->scales[size_t(scale)];
            spans.push_back({double(cell.start),double(cell.end),chord,s?s->mask:0,s?s->tonic:-1,s?s->name:juce::String{}});
        }
        return spans;
    };
    audioEditor_.harmonyAt = [this](double tick, int pitch) {
        juce::StringArray matches;
        if (!selectedTrack_ || !theory_ || pitch < 0 || pitch > 127) return juce::String{};
        const auto cell = theory_->firstCell(tick);
        if (cell >= theory_->cells.size()) return juce::String{};
        const int chord = theory_->cells[cell].chord;
        if (chordFitVisible_ && chord >= 0) {
            const auto& c = theory_->chords[size_t(chord)];
            matches.add(c.name + " · " + (theory_->contains(c.mask,pitch) ? TRANS("Chord tone") : TRANS("Outside chord")));
        }
        if (scaleFitVisible_ && *selectedTrack_ < theoryTracks_.size() && cell < theoryTracks_[*selectedTrack_].size()) {
            const int scale = theoryTracks_[*selectedTrack_][cell].backgroundScale;
            if (scale >= 0) {
                const auto& s = theory_->scales[size_t(scale)];
                matches.add(s.name + " · " + (theory_->contains(s.mask,pitch) ? TRANS("In scale") : TRANS("Outside scale")));
            }
        }
        return matches.joinIntoString(" / ");
    };
    audioEditor_.selectWave = [this] {
        if (auto* clip = audioEditor_.sourceClip()) {
            selectedAudioId_=clip->regionId;
            clipLane_.selected=1.+double(clip->startTick)/project_->ticksPerBar;
            clipLane_.repaint();
        }
    };
    audioEditor_.onEdit = [this](const ostfstudio::ClipTiming& edit) {
        auto* clip = selectedTrack_ ? clipOn(*selectedTrack_) : nullptr;
        const auto placement=audioEditor_.placementStart();
        if (!clip || recordTrack_ || (edit==clip->timing && (!placement || *placement==clip->startTick))) return;
        const auto original=clip->timing;
        auto before=project_->audio;
        const bool playing = transportActive_;
        if (playing) stopTransport();
        const bool warpChanged=edit.cycleTicks!=original.cycleTicks || edit.leadingTicks!=original.leadingTicks || edit.markers!=original.markers;
        const auto duration=clip->durationTicks;
        if (placement) {
            clip->startTick=*placement;
            clip->durationTicks=edit.cycleTicks;
            // The cut edges can be away from zero crossings after placement.
            const auto fade=std::clamp<juce::int64>(std::llround(project_->clock.tickAt(project_->clock.secondsAt(*placement)+.003)-*placement),1,edit.cycleTicks);
            clip->fadeInTicks=std::min(edit.cycleTicks,std::max(clip->fadeInTicks,fade));
            clip->fadeOutTicks=std::min(edit.cycleTicks,std::max(clip->fadeOutTicks,fade));
        }
        for (auto& region:project_->audio) {
            if (&region!=clip) {
                if (placement || !audioEditor_.linkWarp() || !warpChanged || region.track==clip->track || region.startTick!=clip->startTick
                        || region.durationTicks!=duration || !waveforms_.available(region)
                        || std::abs(waveforms_.nativeSeconds(*clip)-waveforms_.nativeSeconds(region))>.00002) continue;
                auto compare=region.timing; compare.pitches=original.pitches;
                if (compare!=original) continue;
            }
            auto timing=edit;
            if (&region!=clip) timing.pitches=region.timing.pitches;
            if (edit.cycleTicks!=original.cycleTicks || edit.leadingTicks!=original.leadingTicks) {
                timing.sourceLimitTicks=0;
                if (!edit.loop && edit.cycleTicks) region.durationTicks=std::clamp<juce::int64>(
                    edit.leadingTicks+edit.cycleTicks,1,project_->playbackEndTick()-region.startTick);
            }
            region.timing=std::move(timing);
        }
        rememberAudioEdit(std::move(before),{},warpChanged ? "Edit audio warp" : "Edit audio clip");
        markSessionEdited();
        finishNoteEdit(playing);
        if (selectedTrack_) refreshTrackTheory(*selectedTrack_);
    };
}
