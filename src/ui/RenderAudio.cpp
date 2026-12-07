#include "ui/MainComponent.h"

namespace ae = ostfstudio::audioexport;
namespace {
using Tick = juce::int64;
struct Segment {
  Tick tick, endTick, endFrame;
};
void freezeMessage(juce::Component& parent, juce::Component& anchor, juce::Label& status,
                   const juce::String& text, int duration = 4600) {
  status.setText(text, juce::dontSendNotification);
  if (!anchor.isShowing()) return;
  const auto bubbleId = "track-freeze-feedback";
  delete parent.findChildWithID(bubbleId);
  auto* bubble = new juce::BubbleMessageComponent;
  bubble->setComponentID(bubbleId);
  bubble->setInterceptsMouseClicks(false, false);
  parent.addChildComponent(bubble);
  juce::AttributedString message;
  message.append(text, juce::FontOptions(14.f), juce::Colour(0xffe1eeee));
  bubble->showAt(&anchor, message, duration, true, true);
}

juce::String freezeBusyMessage(bool rendering, bool playing) {
  if (rendering) return TRANS("Wait for the current audio render to finish.");
  if (playing) return TRANS("Stop playback, recording or the Live session before changing track freeze.");
  return TRANS("Wait for the project and its plug-ins to finish loading.");
}
class RenderJob final : public juce::ThreadWithProgressWindow {
public:
  explicit RenderJob(juce::Component *parent)
      : ThreadWithProgressWindow(TRANS("Rendering audio"), true, true, -1,
                                 TRANS("Cancel"), parent) {}
  std::vector<std::unique_ptr<juce::AudioPluginInstance>> plugins;
  PreviewTransport transport;
  ae::Settings settings;
  juce::File file;
  juce::String trackName;
  std::vector<Segment> segments;
  std::vector<ostfstudio::ProjectAudio> clips;
  std::map<size_t, std::shared_ptr<PreviewTransport::FrozenAudio>> frozen;
  Tick frames = 0, position = 0;
  juce::Result result = juce::Result::ok();
  std::function<void(RenderJob &)> completed;
  bool read(juce::AudioBuffer<float> &block, int size) {
    if (threadShouldExit())
      return false;
    transport.renderBlock(block.getArrayOfWritePointers(), 2, size);
    position += size;
    setProgress(double(position) / frames);
    return true;
  }
  void run() override {
    if (!frozen.empty()) {
      juce::AudioBuffer<float> block(2, ae::blockSize);
      while (position < frames) {
        if (!read(block, int(std::min<Tick>(ae::blockSize, frames - position)))) {
          result = juce::Result::fail("Cancelled");
          return;
        }
      }
      return;
    }
    if (segments.empty()) {
      result = ae::encode(
          file, settings, frames, [this](auto &b, int n) { return read(b, n); },
          [this] { return threadShouldExit(); });
      return;
    }
    juce::AudioBuffer<float> block(2, ae::blockSize);
    juce::WavAudioFormat wav;
    for (auto part : segments) {
      auto &clip = clips.emplace_back();
      clip.path = juce::File::createLegalFileName(trackName) + "-" +
                  juce::String(int(clips.size())) + ".wav";
      clip.startTick = part.tick;
      clip.durationTicks = part.endTick - part.tick;
      std::unique_ptr<juce::OutputStream> out =
          std::make_unique<juce::MemoryOutputStream>(clip.embedded.writable(),
                                                     false);
      auto writer = wav.createWriterFor(out, juce::AudioFormatWriterOptions{}
                                                 .withNumChannels(2)
                                                 .withSampleRate(settings.rate)
                                                 .withBitsPerSample(24));
      if (!writer) {
        result = juce::Result::fail("Could not open the audio encoder.");
        return;
      }
      while (position < part.endFrame) {
        const int count =
            int(std::min<Tick>(ae::blockSize, part.endFrame - position));
        if (!read(block, count)) {
          result = juce::Result::fail("Cancelled");
          return;
        }
        if (!writer->writeFromAudioSampleBuffer(block, 0, count)) {
          result = juce::Result::fail("Could not write audio data.");
          return;
        }
      }
    }
  }
  void threadComplete(bool cancelled) override {
    transport.stop();
    plugins.clear();
    if (cancelled && (position != frames || !segments.empty() || !frozen.empty()))
      result = juce::Result::fail("Cancelled");
    completed(*this);
    clips.clear();
  }
};
} // namespace
std::vector<MainComponent::ClipHit> MainComponent::bounceClipSelection(const ClipHit& clicked) const {
  if (!bounceClipIds_.contains({project_->trackIds[int(clicked.track)],clicked.id})) return {clicked};
  std::vector<ClipHit> selection;
  for (size_t i=0; i<project_->sourceTrackCount(); ++i)
    for (const auto& clip : clipsOn(i)) if (bounceClipIds_.contains({project_->trackIds[int(i)],clip.id})) selection.push_back(clip);
  return selection;
}
std::set<size_t> MainComponent::bounceSelection(size_t clicked) const {
  std::set<size_t> selected;
  for (const auto& id : bounceTracks_) {
    const int i = project_->trackIds.indexOf(id);
    if (i >= 0 && size_t(i)<project_->sourceTrackCount()) selected.insert(size_t(i));
  }
  if (selected.empty() || (!selected.contains(clicked) && selectedTrack_ != clicked)) return {clicked};
  return selected;
}
void MainComponent::bounceTracks(size_t clicked) {
  auto selected = bounceSelection(clicked);
  const auto first = *selected.begin();
  renderAudio(first,{},0,{},std::move(selected));
}
bool MainComponent::canBounce(size_t track) const {
  return canEditTracks() && !recordTrack_ && !rendering_ &&
         track < project_->sourceTrackCount() &&
         project_->sourceTrackCount() < project_->maxTracks &&
         !project_->importedProduction;
}
bool MainComponent::canChangeFreeze() const {
  return canEditTracks() && !transportActive_ && !recordTrack_ && cellPlayers_.empty() && !rendering_;
}

size_t MainComponent::freezeOwner(size_t track) const {
  return trackControls_[track]->outputTrack.value_or(track);
}

bool MainComponent::trackFrozen(size_t track) const {
  return track < trackControls_.size() && frozenTracks_.contains(freezeOwner(track));
}

bool MainComponent::canFreeze(size_t track) const {
  if (!canChangeFreeze() || track >= project_->sourceTrackCount() || track >= trackControls_.size())
    return false;
  const auto owner = freezeOwner(track);
  if (owner >= project_->sourceTrackCount() || owner >= trackControls_.size() ||
      owner >= PreviewTransport::maxTracks || frozenTracks_.contains(owner))
    return false;
  const auto& strip = *trackControls_[owner];
  if (project_->trackKinds[owner] == ostfstudio::TrackKind::audio) {
    if (std::none_of(project_->audio.begin(), project_->audio.end(), [owner](const auto& clip) {
      return clip.track == owner;
    })) return false;
  } else if (!strip.instance || !strip.playableInstrument || strip.instrumentPower.bypassed->load()) {
    return false;
  }
  for (size_t i = 0; i < trackControls_.size(); ++i) {
    if (freezeOwner(i) == owner && midiOutputs_.contains(project_->trackIds[int(i)])) return false;
    for (const auto& fx : trackControls_[i]->effects.slots) {
      if (fx.power.bypassed->load()) continue;
      const auto key = project_->trackIds.indexOf(fx.keyTrackId);
      if ((i == owner && !fx.effect && fx.id.isNotEmpty()) ||
          (fx.effect && key >= 0 && size_t(key) < trackControls_.size() &&
           (i == owner || freezeOwner(size_t(key)) == owner))) return false;
    }
  }
  for (const auto& output : outputControls_)
    for (const auto& fx : output.effects.slots) {
      const auto key = project_->trackIds.indexOf(fx.keyTrackId);
      if (fx.effect && !fx.power.bypassed->load() && key >= 0 &&
          size_t(key) < trackControls_.size() && freezeOwner(size_t(key)) == owner) return false;
    }
  return true;
}

void MainComponent::refreshFreezeButtons() {
  const bool ready = canChangeFreeze();
  bool anyFreezable = false;
  for (size_t i = 0; i < trackControls_.size(); ++i) {
    auto& button = trackControls_[i]->freeze;
    const bool frozen = trackFrozen(i);
    const bool freezable = ready && !frozen && canFreeze(i);
    anyFreezable |= freezable;
    button.setEnabled(freezable || (ready && frozen));
    button.setToggleState(frozen, juce::dontSendNotification);
    const auto label = frozen ? TRANS("Unfreeze track") : TRANS("Freeze track");
    button.setTitle(label);
    button.setTooltip(label);
  }
  freezeAllButton_.setEnabled(project_ != nullptr);
  unfreezeAllButton_.setEnabled(project_ != nullptr);
  freezeAllButton_.setTooltip(anyFreezable ? TRANS("Freeze all tracks")
      : ready ? TRANS("Freeze all tracks (no eligible tracks)") : TRANS("Freeze all tracks"));
  unfreezeAllButton_.setTooltip(ready && frozenTracks_.empty() ? TRANS("Unfreeze all tracks (no frozen tracks)")
      : TRANS("Unfreeze all tracks"));
}

void MainComponent::invalidateFrozenTracks() {
  ++freezeRevision_;
  if (frozenTracks_.empty()) return;
  const bool playingFrozen = transportActive_ && !recordTrack_ && !listeningTake_ &&
      workspaceMode_ == WorkspaceMode::arrangement && auditionShift_ == 0 && auditionRate_ == 1.0 &&
      sourcePitchAuditions_.empty();
  frozenTracks_.clear();
  frozenScore_.reset();
  frozenRegions_.clear();
  if (playingFrozen) stopTransport();
  refreshFreezeButtons();
  repaint();
}

void MainComponent::verifyFrozenSources() {
  if (!frozenTracks_.empty() && (project_->sourceScore != frozenScore_ || project_->audio != frozenRegions_))
    invalidateFrozenTracks();
}

void MainComponent::unfreezeTracks(std::optional<size_t> track) {
  if (!canChangeFreeze()) {
    if (!track) freezeMessage(*this, unfreezeAllButton_, statusLabel_,
        freezeBusyMessage(rendering_, transportActive_ || recordTrack_.has_value() || !cellPlayers_.empty()));
    return;
  }
  if (track) {
    if (!trackFrozen(*track)) return;
    if (frozenTracks_.size() == 1) invalidateFrozenTracks();
    else frozenTracks_.erase(freezeOwner(*track));
  } else {
    if (frozenTracks_.empty()) {
      freezeMessage(*this, unfreezeAllButton_, statusLabel_, TRANS("There are no frozen tracks."));
      return;
    }
    const auto count = static_cast<int>(frozenTracks_.size());
    invalidateFrozenTracks();
    freezeMessage(*this, unfreezeAllButton_, statusLabel_,
                  TRANS("All tracks unfrozen") + "  (" + juce::String(count) + ")", 2600);
  }
  refreshFreezeButtons();
  if (track) statusLabel_.setText(TRANS("Track unfrozen"), juce::dontSendNotification);
  repaint();
}

void MainComponent::freezeTracks(std::optional<size_t> track) {
  if (!canChangeFreeze()) {
    if (!track) freezeMessage(*this, freezeAllButton_, statusLabel_,
        freezeBusyMessage(rendering_, transportActive_ || recordTrack_.has_value() || !cellPlayers_.empty()));
    return;
  }
  verifyFrozenSources();
  std::set<size_t> owners;
  if (track) {
    if (canFreeze(*track)) owners.insert(freezeOwner(*track));
  } else {
    for (size_t i = 0; i < trackControls_.size(); ++i)
      if (canFreeze(i)) owners.insert(freezeOwner(i));
  }
  if (owners.empty()) {
    if (!track) freezeMessage(*this, freezeAllButton_, statusLabel_,
        frozenTracks_.empty()
          ? TRANS("No tracks can be frozen. Freeze requires audio clips or a loaded local instrument.")
          : TRANS("There are no additional tracks to freeze."));
    return;
  }
  ae::Settings settings;
  if (deviceSettings_)
    if (auto* device = deviceSettings_->devices().getCurrentAudioDevice())
      settings.rate = juce::roundToInt(device->getCurrentSampleRate());
  if (track) {
    renderAudio({}, settings, 0, {}, std::move(owners), {}, true);
    return;
  }
  const auto count = static_cast<int>(owners.size());
  rendering_ = true;
  freezeMessage(*this, freezeAllButton_, statusLabel_,
                TRANS("Preparing track freeze") + "  (" + juce::String(count) + ")", 1600);
  // Let the toolbar feedback paint before plug-in clones run on the message thread.
  juce::Timer::callAfterDelay(60, [safe = juce::Component::SafePointer<MainComponent>(this),
      generation = projectGeneration_, revision = freezeRevision_, settings, owners = std::move(owners)]() mutable {
    if (!safe) return;
    safe->rendering_ = false;
    if (generation != safe->projectGeneration_ || revision != safe->freezeRevision_ || !safe->canChangeFreeze()) {
      safe->refreshFreezeButtons();
      freezeMessage(*safe, safe->freezeAllButton_, safe->statusLabel_,
                   TRANS("The session changed. Start the audio render again."));
      return;
    }
    safe->renderAudio({}, settings, 0, {}, std::move(owners), {}, true);
  });
}

void MainComponent::chooseAudioExport() {
  if (!canEditTracks() || rendering_ || recordTrack_)
    return;
  auto *dialog = new juce::AlertWindow(TRANS("Export mix as audio..."), {},
                                       juce::MessageBoxIconType::NoIcon, this);
  auto formats = ae::availableFormats();
  juce::StringArray names;
  for (auto f : formats)
    names.add(ae::name(f));
  dialog->addComboBox("format", names, TRANS("File format"));
  dialog->addComboBox("rate", {"48000 Hz"}, TRANS("Sample rate"));
  dialog->addComboBox("quality", {"24-bit PCM"},
                      TRANS("Bit depth / encoding rate"));
  dialog->addComboBox("tail", {"0 s", "2 s", "5 s", "10 s", "30 s"},
                      TRANS("Effect tail after song end"));
  dialog->getComboBoxComponent("tail")->setSelectedItemIndex(1);
  auto *format = dialog->getComboBoxComponent("format");
  format->onChange = [dialog, formats, format] {
    auto f = formats[format->getSelectedItemIndex()];
    auto *r = dialog->getComboBoxComponent("rate");
    const int previous = r->getSelectedId();
    r->clear(juce::dontSendNotification);
    for (auto hz : ae::rates(f))
      r->addItem(juce::String(hz) + " Hz", hz);
    r->setSelectedId(ae::rates(f).contains(previous) ? previous : 48000,
                     juce::dontSendNotification);
    auto *q = dialog->getComboBoxComponent("quality");
    q->clear(juce::dontSendNotification);
    q->addItemList(ae::options(f), 1);
    q->setSelectedItemIndex(ae::defaultQuality(f), juce::dontSendNotification);
  };
  format->onChange();
  dialog->addButton(TRANS("Export"), 1,
                    juce::KeyPress(juce::KeyPress::returnKey));
  dialog->addButton(TRANS("Cancel"), 0);
  auto safe = juce::Component::SafePointer<MainComponent>(this);
  dialog->enterModalState(
      true,
      juce::ModalCallbackFunction::create([dialog, safe, formats,
                                           generation =
                                               projectGeneration_](int ok) {
        if (!ok || !safe || generation != safe->projectGeneration_)
          return;
        ae::Settings s{
            formats[dialog->getComboBoxComponent("format")
                        ->getSelectedItemIndex()],
            dialog->getComboBoxComponent("rate")->getSelectedId(),
            dialog->getComboBoxComponent("quality")->getSelectedItemIndex()};
        const int tail =
            dialog->getComboBoxComponent("tail")->getText().getIntValue();
        const auto ext = juce::String(ae::extension(s.format));
        auto title = juce::File::createLegalFileName(safe->project_->title);
        if (title.isEmpty())
          title = "Mix";
        auto start =
            juce::File::getSpecialLocation(juce::File::userMusicDirectory)
                .getChildFile(title + "." + ext);
        safe->chooser_ = std::make_unique<juce::FileChooser>(
            TRANS("Export mix as audio..."), start, "*." + ext);
        safe->chooser_->launchAsync(
            juce::FileBrowserComponent::saveMode |
                juce::FileBrowserComponent::canSelectFiles |
                juce::FileBrowserComponent::warnAboutOverwriting,
            [safe, generation, s, tail, ext](const juce::FileChooser &fc) {
              if (!safe || generation != safe->projectGeneration_ ||
                  fc.getResult() == juce::File{})
                return;
              auto chosen = fc.getResult();
              // Keep overwrite consent tied to the exact destination the
              // chooser displayed.
              if (!chosen.hasFileExtension(ext)) {
                auto corrected = chosen.withFileExtension(ext);
                if (corrected.exists()) {
                  safe->statusLabel_.setText(
                      TRANS("Choose the exact output filename and extension."),
                      juce::dontSendNotification);
                  return;
                }
                chosen = corrected;
              }
              safe->renderAudio({}, s, tail, chosen);
            });
      }),
      true);
}
void MainComponent::renderAudio(std::optional<size_t> track,
                                ae::Settings settings, int tail,
                                const juce::File &target, std::set<size_t> sources, std::vector<ClipHit> clips, bool freeze) {
  if (!canEditTracks() || rendering_ || recordTrack_ ||
      (track && !canBounce(*track)))
    return;
  if (!track && !freeze)
    for (const auto &clip : project_->audio)
      if (clip.localFile == target) {
        statusLabel_.setText(
            TRANS("Choose a different file. This WAV is used by the project."),
            juce::dontSendNotification);
        return;
      }
  auto job = std::make_unique<RenderJob>(this);
  job->settings = settings;
  job->file = target;
  juce::String error;
  auto report = [this, freeze](juce::String message) {
    if (freeze) freezeMessage(*this, freezeAllButton_, statusLabel_, message);
    else statusLabel_.setText(message, juce::dontSendNotification);
  };
  struct PendingClone {
    juce::PluginDescription description;
    juce::MemoryBlock state;
    std::function<void(juce::AudioPluginInstance*)> install;
  };
  auto pending = std::make_shared<std::vector<PendingClone>>();
  auto renderRoutes = std::make_shared<std::vector<PreviewTransport::TrackSetup>>(trackControls_.size());
  auto renderInserts = std::make_shared<PreviewTransport::Inserts>();
  auto& routes = *renderRoutes;
  auto& inserts = *renderInserts;
  const auto activate = [](juce::AudioPluginInstance& copy, const juce::MemoryBlock& state) {
    copy.setNonRealtime(true);
    if (!state.isEmpty()) copy.setStateInformation(state.getData(), int(state.getSize()));
  };
  auto clone = [&](juce::AudioPluginInstance& src, std::function<void(juce::AudioPluginInstance*)> install) {
    const auto description = src.getPluginDescription();
    juce::MemoryBlock state;
    {
      const juce::ScopedLock lock(src.getCallbackLock());
      src.getStateInformation(state);
    }
    if (description.pluginFormatName == "AudioUnit") {
      pending->push_back({description, std::move(state), std::move(install)});
      return;
    }
    juce::String reason;
    auto copy = pluginFormats_.createPluginInstance(description, settings.rate, ae::blockSize, reason);
    if (!copy) {
      error = src.getName() + "  " + reason;
      return;
    }
    activate(*copy, state);
    install(job->plugins.emplace_back(std::move(copy)).get());
  };
  const auto dest = [&](size_t i) {
    return trackControls_[i]->outputTrack.value_or(i);
  };
  if (track) sources.insert(*track);
  for (const auto& clip : clips) sources.insert(clip.track);
  std::set<size_t> owners, keys;
  for (auto source : sources) {
    if ((!freeze && !canBounce(source)) || dest(source)>=routes.size()) {
      report(TRANS("Missing instrument destination."));
      return;
    }
    owners.insert(dest(source));
  }
  for (auto owner : owners)
    for (const auto &fx : trackControls_[owner]->effects.slots) {
      int key = project_->trackIds.indexOf(fx.keyTrackId);
      if (key >= 0 && fx.effect && !fx.power.bypassed->load()) keys.insert(dest(size_t(key)));
    }
  for (auto owner : owners) keys.erase(owner);
  auto chain = [&](const EffectChain &slots, size_t index) {
    for (size_t i = 0; i < slots.slots.size() && error.isEmpty(); ++i) {
      const auto &fx = slots.slots[i];
      if (fx.power.bypassed->load())
        continue;
      if (!fx.effect) {
        if (fx.id.isNotEmpty())
          error = TRANS("Plug-in unavailable") + "  " + fx.id;
        continue;
      }
      const int key = project_->trackIds.indexOf(fx.keyTrackId);
      const auto detector = key >= 0 ? std::optional(dest(size_t(key))) : std::nullopt;
      clone(*fx.effect, [renderInserts, index, i, detector](auto* copy) {
        (*renderInserts)[index][i] = copy;
        if (detector) renderInserts->keyTracks[copy] = *detector;
      });
    }
  };
  if (!track && !freeze)
    for (size_t i = 0; i < outputControls_.size(); ++i)
      chain(outputControls_[i].effects, i);
  for (size_t i = 0; i < routes.size() && error.isEmpty(); ++i) {
    const auto &ctl = *trackControls_[i];
    const auto destination = dest(i);
    if (destination >= routes.size()) {
      error = TRANS("Missing instrument destination.");
      break;
    }
    auto &route = routes[i];
    route.outputTrack = ctl.outputTrack;
    route.midiChannel = ctl.midiChannel;
    route.playSource = freeze ? owners.contains(destination) : !track || sources.contains(i) || keys.contains(destination);
    for (const auto& clip : clips) if (clip.track==i) route.onlyClips.add(clip.id);
    const bool renderStrip = freeze ? owners.contains(i) : !track || owners.contains(i) || keys.contains(i);
    if (route.playSource && midiOutputs_.contains(project_->trackIds[int(i)])) {
      if (track || mixer_.isAudible(i)) {
        error = TRANS("Record the external MIDI instrument to audio first.") +
                "  " + juce::String::fromUTF8(project_->trackLanes[i].label);
        break;
      }
      route.playSource = false;
    }
    if (renderStrip && !ctl.outputTrack &&
        !ctl.instrumentPower.bypassed->load()) {
      if (ctl.instance && ctl.playableInstrument)
        clone(*ctl.instance, [renderRoutes, i](auto* copy) { (*renderRoutes)[i].instrument = copy; });
      else if ((ctl.pluginPath != juce::File{} || ctl.inactiveInstrument) &&
               (track || mixer_.isAudible(i)))
        error =
            TRANS("Plug-in unavailable") + "  " + ctl.plugin.getButtonText();
    }
    if (sources.contains(i) &&
        project_->trackKinds[i] != ostfstudio::TrackKind::audio &&
        !trackControls_[destination]->playableInstrument) {
      error = TRANS("Choose a local instrument before bouncing.");
    }
    if ((!track && !freeze) || owners.contains(i))
      chain(ctl.effects, PreviewTransport::outputCount + i);
    auto mix = (track || freeze) ? ostfstudio::ChannelMix{} : mixer_.channel(i);
    if (track && sources.size()>1) {
      mix.volumeDb = mixer_.channel(i).volumeDb;
      mix.pan = mixer_.channel(i).pan;
    }
    job->transport.setChannelMix(i, mix, (track || freeze) ? owners.contains(i) : mixer_.isAudible(i), 0);
  }
  if (error.isNotEmpty()) {
    report(error);
    return;
  }
  job->transport.setOutputMix((track || freeze) ? ostfstudio::MixerRouting{}
                                    : mixer_.routing());
  job->transport.setOutputPairs(0, -1);
  auto start = [this, track, settings, tail, sources = std::move(sources),
                clips = std::move(clips), freeze, owners = std::move(owners),
                renderRoutes, renderInserts, report](std::unique_ptr<RenderJob> job) {
    auto prepared = job->transport.preparePlayback(
        *project_, *renderRoutes, *renderInserts, settings.rate, ae::blockSize,
        (track || freeze) ? 0 : auditionShift_, (track || freeze) ? 1.0 : auditionRate_);
    if (prepared.failed()) {
      report(prepared.getErrorMessage());
      return;
    }
    job->frames = job->transport.setRenderTail(tail);
    if (freeze) {
      constexpr Tick cacheLimit = 256 * 1024 * 1024;
      Tick bytes = job->frames * 2 * sizeof(float) * owners.size();
      for (const auto& [index, cache] : frozenTracks_)
        bytes += Tick(cache->stereo.getNumSamples()) * 2 * sizeof(float);
      if (bytes > cacheLimit) {
        report(TRANS("The selected tracks exceed the freeze cache capacity. Freeze fewer tracks at a time."));
        return;
      }
      PreviewTransport::FreezeCapture capture{};
      for (auto owner : owners) {
        auto cache = std::make_shared<PreviewTransport::FrozenAudio>();
        cache->sampleRate = settings.rate;
        cache->stereo.setSize(2, int(job->frames));
        cache->stereo.clear();
        capture[owner] = &cache->stereo;
        job->frozen.emplace(owner, std::move(cache));
      }
      job->transport.setFreezeCapture(capture);
    } else if (track) {
      job->trackName =
          juce::String::fromUTF8(project_->trackLanes[*track].label) +
          " - Bounce";
      // Split at score ticks so each embedded 24-bit WAV fits the existing OSTFP
      // asset limit.
      if (sources.size()>1) job->trackName = TRANS("Tracks") + " (" + juce::String(int(sources.size())) + ") - Bounce";
      Tick end = project_->playbackEndTick(), start = 0;
      if (!clips.empty()) {
        start = std::min_element(clips.begin(), clips.end(), [](const auto& a,const auto& b){return a.start<b.start;})->start;
        end = std::min(end,std::max_element(clips.begin(), clips.end(), [](const auto& a,const auto& b){return a.end<b.end;})->end);
      }
      const auto toFrame = [&](Tick t){ return Tick(std::llround(project_->clock.secondsAt(t)*settings.rate)); };
      if (!clips.empty()) {
        if (start<0 || end<=start || toFrame(end)<=toFrame(start)) { report(TRANS("Empty clip")); return; }
        job->transport.seekToTick(start);
        job->position = toFrame(start);
        job->frames = toFrame(end);
      }
      constexpr Tick maxFrames = (16 * 1024 * 1024 - 8192) / 6;
      Tick frame = job->position, tick = start;
      while (frame < job->frames) {
        const bool last = job->frames - frame <= maxFrames;
        const auto next = last ? end
                               : Tick(std::floor(project_->clock.tickAt(
                                     double(frame + maxFrames) / settings.rate)));
        const auto boundary =
            last ? job->frames
                 : Tick(std::llround(project_->clock.secondsAt(next) *
                                     settings.rate));
        if (next <= tick || boundary <= frame || boundary - frame > maxFrames) {
          report(TRANS("Could not split the bounce at a score tick."));
          return;
        }
        job->segments.push_back({tick, next, boundary});
        tick = next;
        frame = boundary;
      }
      std::set<juce::String> media;
      Tick bytes = (job->frames - job->position) * 6 + 8192 * job->segments.size();
      for (const auto &a : project_->audio)
        if (media.insert(a.mediaKey()).second)
          bytes += a.embedded.isEmpty() ? a.localFile.getSize()
                                        : Tick(a.embedded.getSize());
      if (bytes > 68 * 1024 * 1024 ||
          project_->audio.size() + job->segments.size() >
              project_->maxAudioRegions) {
        report(TRANS("Bounce exceeds this project's audio capacity."));
        return;
      }
    }
    job->completed = [safe = juce::Component::SafePointer<MainComponent>(this),
                      generation = projectGeneration_, revision = freezeRevision_, track, freeze,
                      score = freeze ? project_->sourceScore : juce::MemoryBlock{},
                      regions = freeze ? project_->audio : std::vector<ostfstudio::ProjectAudio>{}](RenderJob &done) {
      if (!safe)
        return;
      safe->rendering_ = false;
      safe->refreshFreezeButtons();
      // Release the offline buffers after ThreadWithProgressWindow returns
      // from its completion callback on the message thread.
      juce::MessageManager::callAsync([safe, finished = &done] {
        if (safe && !safe->rendering_ && safe->renderJob_.get() == finished)
          safe->renderJob_.reset();
      });
      if (done.result.failed()) {
        const auto message = juce::translate(done.result.getErrorMessage());
        if (freeze) freezeMessage(*safe, safe->freezeAllButton_, safe->statusLabel_, message);
        else safe->statusLabel_.setText(message, juce::dontSendNotification);
        return;
      }
      if (freeze) {
        if (generation != safe->projectGeneration_ || revision != safe->freezeRevision_ ||
            score != safe->project_->sourceScore || regions != safe->project_->audio) {
          freezeMessage(*safe, safe->freezeAllButton_, safe->statusLabel_,
                       TRANS("The session changed. Start the audio render again."));
          return;
        }
        for (auto& [index, cache] : done.frozen) {
          safe->hideFrozenEditors(index);
          safe->frozenTracks_.emplace(index, std::move(cache));
        }
        safe->frozenScore_ = score;
        safe->frozenRegions_ = regions;
        safe->refreshFreezeButtons();
        freezeMessage(*safe, safe->freezeAllButton_, safe->statusLabel_,
            TRANS("Frozen instrument or audio strips") + "  (" + juce::String(int(done.frozen.size())) + ")", 2600);
        safe->repaint();
      } else if (track) {
        if (generation != safe->projectGeneration_ || !safe->canBounce(*track))
          return;
        Bounce bounce{done.trackName, std::move(done.clips)};
        const auto count = safe->project_->sourceTrackCount();
        safe->editTracks(ostfstudio::TrackKind::audio, {}, {},
                         ostfstudio::MixerTrackGroup::pitched, nullptr, 0, {},
                         &bounce);
        if (safe->project_->sourceTrackCount() == count + 1) {
          safe->markSessionEdited();
          safe->statusLabel_.setText(
              TRANS("Bounce created. Unmute the new track to hear it."),
              juce::dontSendNotification);
        }
      } else
        safe->statusLabel_.setText(TRANS("Exported audio") + "  " +
                                       done.file.getFullPathName(),
                                   juce::dontSendNotification);
    };
    rendering_ = true;
    refreshFreezeButtons();
    renderJob_ = std::move(job);
    renderJob_->launchThread();
  };
  if (pending->empty()) {
    start(std::move(job));
    return;
  }

  rendering_ = true;
  refreshFreezeButtons();
  report(TRANS("Loading plug-ins for offline rendering..."));
  // JUCE delivers Audio Unit creation callbacks on the message thread.
  // Keep routing and state snapshots alive until the entire graph is ready.
  auto queue = std::make_shared<std::function<void(size_t, std::unique_ptr<RenderJob>)>>();
  const std::weak_ptr weakQueue = queue;
  *queue = [safe = juce::Component::SafePointer<MainComponent>(this), pending, weakQueue,
            generation = projectGeneration_, revision = freezeRevision_, freeze, activate,
            start = std::move(start)](size_t index, std::unique_ptr<RenderJob> render) mutable {
    if (!safe) return;
    if (generation != safe->projectGeneration_ || revision != safe->freezeRevision_ ||
        safe->recordTrack_ || (freeze && safe->transportActive_) || !safe->canEditTracks()) {
      safe->rendering_ = false;
      safe->refreshFreezeButtons();
      const auto message = TRANS("The session changed. Start the audio render again.");
      if (freeze) freezeMessage(*safe, safe->freezeAllButton_, safe->statusLabel_, message);
      else safe->statusLabel_.setText(message, juce::dontSendNotification);
      return;
    }
    if (index == pending->size()) {
      safe->rendering_ = false;
      start(std::move(render));
      return;
    }
    auto next = weakQueue.lock();
    auto holder = std::make_shared<std::unique_ptr<RenderJob>>(std::move(render));
    const auto& request = (*pending)[index];
    safe->pluginFormats_.createPluginInstanceAsync(request.description, (*holder)->settings.rate, ae::blockSize,
        [safe, pending, next, holder, index, activate, freeze](auto instance, const juce::String& reason) mutable {
          if (!safe) return;
          auto& request = (*pending)[index];
          if (!instance) {
            safe->rendering_ = false;
            safe->refreshFreezeButtons();
            const auto message = request.description.name + "  " + reason;
            if (freeze) freezeMessage(*safe, safe->freezeAllButton_, safe->statusLabel_, message);
            else safe->statusLabel_.setText(message, juce::dontSendNotification);
            return;
          }
          activate(*instance, request.state);
          request.install((*holder)->plugins.emplace_back(std::move(instance)).get());
          (*next)(index + 1, std::move(*holder));
        });
  };
  (*queue)(0, std::move(job));
}
