#include "ui/MixerPanel.h"
#include "ui/ConsoleMeterFace.h"
#include "ui/PreviewTransport.h"
#include "ui/ConsoleLookAndFeel.h"
#include <algorithm>
#include <numeric>

namespace {
constexpr int stripWidth = 246, outputWidth = 200, masterWidth = 620;

const char* groupName(ostfstudio::MixerTrackGroup group) {
    using enum ostfstudio::MixerTrackGroup;
    switch (group) {
        case voicing: return "Voicing";
        case melody: return "Melody";
        case vocal: return "Vocal";
        case pitched: return "Pitched";
        case other: return "Arrangement";
    }
    return "";
}
}

MixerPanel::Send::Send() {
    addAndMakeVisible(name);
    addAndMakeVisible(knob);
    knob.getProperties().set("consoleHardware", true);
    knob.setRange(0,100,1);
    knob.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
    knob.setTextBoxStyle(juce::Slider::TextBoxBelow,false,38,13);
    knob.setTextValueSuffix("%");
    name.setJustificationType(juce::Justification::centred);
    name.setFont(juce::FontOptions(11.f,juce::Font::bold));
}
void MixerPanel::Send::resized() {
    auto row=getLocalBounds();
    name.setBounds(row.removeFromTop(13));
    knob.setBounds(row);
}

MixerPanel::Strip::Strip(const juce::String& title, const juce::String& group, bool track) : isTrack(track) {
    for (auto* label : {&name, &classification, &status}) label->setInterceptsMouseClicks(false, false);
    name.setText(title, juce::dontSendNotification);
    name.setJustificationType(juce::Justification::centred);
    classification.setText(juce::translate(group), juce::dontSendNotification);
    classification.setJustificationType(juce::Justification::centred);
    classification.setColour(juce::Label::textColourId, juce::Colour(0xffe7b46c));
    classification.setFont(juce::FontOptions(11.0f));
    status.setJustificationType(juce::Justification::centred);
    volume.getProperties().set("consoleHardware", true);
    pan.getProperties().set("consoleHardware", true);
    volume.setName(title + " volume");
    volume.setSliderStyle(juce::Slider::LinearVertical);
    volume.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 58, 18);
    volume.setRange(-60.0, 6.0, 0.1);
    volume.setValue(0.0, juce::dontSendNotification);
    volume.setDoubleClickReturnValue(true, 0.0);
    volume.setTextValueSuffix(" dB");
    instrument.setTitle(title + " instrument editor");
    effect.setTitle(title + " effect editor");
    selectEffect.setTitle(title + " effect selection");
    effect.setConnectedEdges(juce::Button::ConnectedOnRight);
    selectEffect.setConnectedEdges(juce::Button::ConnectedOnLeft);
    icon = group == "BUS" ? ViewButton::Icon::bus : group == "RETURN" ? ViewButton::Icon::send
         : group == "MONITOR" ? ViewButton::Icon::headphones : ViewButton::Icon::outputs;
    instrument.setColour(juce::TextButton::buttonColourId,juce::Colour(0xff302b25));
    instrument.setColour(juce::TextButton::textColourOffId,juce::Colour(0xffffc479));
    if (isTrack) addAndMakeVisible(instrument);
    if (group != "MONITOR") {
        addAndMakeVisible(effect);
        addAndMakeVisible(selectEffect);
    }
    instrument.onClick = [this] { if (openSlot) openSlot(-1); };
    effect.onClick = [this] { if (effectSlot >= 0 && openSlot) openSlot(effectSlot); };
    selectEffect.onClick = [this] {
        juce::PopupMenu menu;
        for (const auto& entry : entries)
            if (entry.slot >= 0) menu.addItem(entry.slot + 1, entry.name, entry.available, entry.slot == effectSlot);
        menu.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(&selectEffect),
            [self = juce::Component::SafePointer<Strip>(this), revision = pluginRevision](int id) {
                if (!self || !id || revision != self->pluginRevision) return;
                self->effectSlot = id - 1;
                self->updatePluginButtons();
                if (self->openSlot) self->openSlot(id - 1);
            });
    };
    updatePluginButtons();
    addAndMakeVisible(name);
    addAndMakeVisible(classification);
    addAndMakeVisible(volume);
    addAndMakeVisible(meter);
    addAndMakeVisible(status);
    mute.setClickingTogglesState(true);
    solo.setClickingTogglesState(true);
    cue.setClickingTogglesState(true);
    mute.setColour(juce::TextButton::buttonOnColourId, juce::Colour(0xffffce42));
    mute.setColour(juce::TextButton::textColourOnId, juce::Colour(0xff211f15));
    solo.setColour(juce::TextButton::buttonOnColourId, juce::Colour(0xff277bdf));
    mute.setTitle(title + " mute");
    if (group == "MONITOR") {
        listenOnMain = std::make_unique<juce::TextButton>(TRANS("Listen on 1-2"));
        listenOnMain->setTitle(TRANS("Monitor Cue on the selected Master output"));
        listenOnMain->setTooltip(TRANS("Switch outputs 1-2 between Master and Cue."));
        listenOnMain->setClickingTogglesState(true);
        listenOnMain->setColour(juce::TextButton::buttonOnColourId, juce::Colour(0xff216d68));
        addAndMakeVisible(*listenOnMain);
    } else addAndMakeVisible(mute);
    if (isTrack) {
        arm.setClickingTogglesState(false);
        arm.setTitle(title + " mixer record arm");
        arm.setColour(juce::TextButton::buttonOnColourId, juce::Colour(0xffb63e50));
        arm.setTooltip(TRANS("Arm this track for recording"));
        solo.setTitle(title + " solo");
        cue.setTitle(title + " pre-fader cue");
        cue.setTooltip("Send to the independent Cue output pair.");
        output.setTitle(title + " output");
        output.addItem(TRANS("Out: Master"), 1);
        output.setSelectedId(1, juce::dontSendNotification);
        sendViewport.setViewedComponent(&sendRack,false);
        sendViewport.setScrollBarsShown(true,false);
        sendViewport.setScrollBarThickness(7);
        addAndMakeVisible(sendViewport);
        pan.setName(title + " pan");
        pan.setTitle(title + " mixer pan");
        pan.setRange(-100, 100, 1);
        pan.setDoubleClickReturnValue(true, 0.0);
        pan.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
        pan.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 44, 16);
        addAndMakeVisible(pan);
        addAndMakeVisible(solo);
        addAndMakeVisible(cue);
        addAndMakeVisible(output);
    }
}

void MixerPanel::Strip::resized() {
    auto area = getLocalBounds().reduced(5, 3);
    if (compactModule) {
        area.removeFromTop(4);
        if (input.isVisible()) input.setBounds(area.removeFromTop(30).reduced(5,1));
        if (inputGain.isVisible()) {
            auto trim = area.removeFromTop(24).reduced(5,1);
            inputMeter.setBounds(trim.removeFromRight(trim.getWidth()/3).reduced(3,5));
            inputGain.setBounds(trim);
        }
        output.setBounds(area.removeFromTop(32).reduced(5,2));
        area.removeFromTop(5);
        auto column = area.removeFromLeft(area.getWidth()-74);
        column.removeFromTop(14);
        pan.setBounds(column.removeFromTop(24));
        column.removeFromTop(5);
        sendViewport.setBounds(column);
        constexpr int rowHeight = 46;
        const int height = int(sends.size()) * rowHeight;
        const int width = column.getWidth() - (height > column.getHeight() ? sendViewport.getScrollBarThickness() : 0);
        sendRack.setSize(width,height);
        for (int i=0; i<int(sends.size()); ++i)
            sends[size_t(i)]->setBounds(0,i*rowHeight,width,rowHeight-2);
        volume.setBounds(area.reduced(4,1));
        return;
    }
    classification.setBounds(area.removeFromTop(15));
    name.setBounds(area.removeFromTop(20).withTrimmedLeft(24).withTrimmedRight(8));
    if (!isMaster) status.setBounds(area.removeFromBottom(17));
    if (listenOnMain) listenOnMain->setBounds(area.removeFromBottom(21));
    if (!isTrack && !isMaster && mute.isVisible()) mute.setBounds(area.removeFromBottom(21).withSizeKeepingCentre(40, 21));
    diagnostics = isMaster ? juce::Rectangle<int>{} : area.removeFromTop(isTrack ? 71 : 63);
    if (!listenOnMain) {
        auto slots = area.removeFromTop(26).reduced(1,2);
        if (isTrack) instrument.setBounds(slots.removeFromLeft(slots.getWidth()*3/5).withTrimmedRight(3));
        updatePluginButtons();
        selectEffect.setBounds(slots.removeFromRight(28));
        effect.setBounds(slots);
    }
    if (hardware.isVisible()) hardware.setBounds(area.removeFromTop(32).reduced(1, 2));
    if (isMaster) {
        auto outputSection = area.removeFromRight(std::clamp(area.getWidth()/5,82,112));
        auto faderColumn = outputSection.withTrimmedRight(40);
        status.setBounds(faderColumn.removeFromBottom(17));
        mute.setBounds(faderColumn.removeFromBottom(22).withSizeKeepingCentre(42, 21));
        outputSection.setBottom(faderColumn.getBottom());
        meter.setBounds(outputSection.removeFromRight(40).withTrimmedBottom(23).reduced(1,2));
        volume.setBounds(outputSection);
        diagnostics = area.reduced(2);
        if (masterDisplay) masterDisplay->setBounds(diagnostics);
        return;
    }
    if (isTrack) {
        auto routeRow = [&area] { return area.removeFromTop(32).reduced(1, 2); };
        if (input.isVisible()) input.setBounds(routeRow());
        output.setBounds(routeRow());
        if (velocity.isVisible()) velocity.setBounds(area.removeFromTop(21).reduced(1, 2));
        if (inputGain.isVisible()) {
            auto trim = area.removeFromTop(34);
            inputGain.setBounds(trim.removeFromLeft(98));
            inputMeter.setBounds(trim.reduced(4, 10));
        }
        auto switches = area.removeFromBottom(21);
        mute.setBounds(switches.removeFromLeft(switches.getWidth() / (arm.isVisible() ? 4 : 3)));
        solo.setBounds(switches.removeFromLeft(switches.getWidth() / (arm.isVisible() ? 3 : 2)));
        if (arm.isVisible()) arm.setBounds(switches.removeFromLeft(switches.getWidth() / 2));
        cue.setBounds(switches);
        auto knobs = area.removeFromLeft(std::min(126, area.getWidth()/2)).reduced(1);
        pan.setBounds(knobs.removeFromTop(std::clamp(knobs.getHeight()/4,54,85)).withTrimmedTop(13));
        const int rows=std::max(1,(int(sends.size())+1)/2);
        const int cellHeight=std::clamp(knobs.getHeight()/rows,45,80);
        const int total=rows*cellHeight;
        sendViewport.setBounds(knobs);
        const int width=std::max(1,knobs.getWidth()-(total>knobs.getHeight()?sendViewport.getScrollBarThickness():0));
        sendRack.setSize(width,total);
        for (int i=0;i<int(sends.size());++i)
            sends[size_t(i)]->setBounds((i%2)*width/2,(i/2)*cellHeight,width/2,cellHeight);
    }
    meter.setBounds(area.removeFromRight(38).withTrimmedBottom(20).reduced(0,2));
    volume.setBounds(area);
}

void MixerPanel::updateMeters(const ostfstudio::MeterFrame& frame, double now) {
    for (std::size_t i = 0; i < std::min(strips_.size(), frame.tracks.size()); ++i) {
        auto& strip = *strips_[i];
        strip.meter.update(frame.tracks[i], now);
        if (strip.vu != frame.vu[i]) { strip.vu = frame.vu[i]; strip.repaint(strip.diagnostics); }
    }
    auto output = [&](Strip& strip, const auto& vu, const auto& peak) {
        strip.meter.update(peak, now);
        if (strip.vu != vu) { strip.vu = vu; strip.repaint(strip.diagnostics); }
    };
    for (size_t i = 0; i < buses_.size(); ++i) {
        const auto slot = ostfstudio::busOutput(i);
        output(*buses_[i], frame.outputVu[slot], frame.outputs[slot]);
    }
    for (size_t i = 0; i < returns_.size(); ++i) {
        const auto slot = ostfstudio::returnOutput(i);
        output(*returns_[i], frame.outputVu[slot], frame.outputs[slot]);
    }
    if (master_) { master_->meter.update(frame.outputs[0], now); masterAnalyzer_.update(frame.master); }
    if (cue_) output(*cue_,frame.cueVu,frame.cue);
}

bool MixerPanel::showingAnalysis() const {
    return masterAnalyzer_.isShowing() && masterAnalyzer_.needsBands();
}
void MixerPanel::setSpectrum(const std::array<float,31>& bands) {
    if (master_) masterAnalyzer_.setBands(bands);
}

void MixerPanel::setChannelAnalyzer(MeterSelector::Mode mode) {
    meterMode_.setMode(mode);
    auto apply = [mode](auto& strip) {
        if (strip && strip->analyzerMode != mode) {
            strip->analyzerMode = mode;
            strip->history.clear(); strip->bands = {};
            strip->repaint(strip->diagnostics);
        }
    };
    for (auto& strip : strips_) apply(strip);
    for (auto& strip : buses_) apply(strip);
    for (auto& strip : returns_) apply(strip);
    apply(cue_);
}
std::uint64_t MixerPanel::visibleSpectrumSlots() const {
    if (!isShowing() || !meterMode_.needsBands()) return 0;
    std::uint64_t mask = 0;
    auto include = [&](const auto& strip, const auto& view, size_t slot) {
        if (strip && strip->getBounds().intersects(view.getViewArea())) mask |= std::uint64_t{1} << slot;
    };
    for (size_t i=0; i<strips_.size(); ++i) include(strips_[i],viewport_,i);
    for (size_t i=0; i<buses_.size(); ++i) include(buses_[i],outputViewport_,PreviewTransport::maxTracks+ostfstudio::busOutput(i));
    for (size_t i=0; i<returns_.size(); ++i) include(returns_[i],outputViewport_,PreviewTransport::maxTracks+ostfstudio::returnOutput(i));
    include(cue_,outputViewport_,PreviewTransport::cueSpectrumSlot);
    return mask;
}
void MixerPanel::setChannelBands(size_t slot, const std::array<float,31>& bands) {
    Strip* strip = nullptr;
    if (slot < strips_.size()) strip = strips_[slot].get();
    else if (slot == PreviewTransport::cueSpectrumSlot) strip = cue_.get();
    else if (slot > PreviewTransport::maxTracks && slot < PreviewTransport::cueSpectrumSlot) {
        const auto output = slot - PreviewTransport::maxTracks;
        if (routing_.hasOutput(output))
            strip = ostfstudio::isReturnOutput(output) ? returns_[output - ostfstudio::returnOutput(0)].get()
                                                       : buses_[ostfstudio::outputBusIndex(output)].get();
    }
    if (strip) {
        strip->bands=bands;
        if (strip->analyzerMode==MeterSelector::Mode::spectrogram) strip->history.push(bands);
        strip->repaint(strip->diagnostics);
    }
}

void MixerPanel::setStripPlugins(bool output, size_t index, int channels, std::vector<PluginEntry> entries) {
    Strip* strip = nullptr;
    if (!output && index < strips_.size()) strip = strips_[index].get();
    if (output && routing_.hasOutput(index)) {
        if (index == 0) strip = master_.get();
        else if (ostfstudio::isReturnOutput(index)) strip = returns_[ostfstudio::outputReturnIndex(index)].get();
        else strip = buses_[ostfstudio::outputBusIndex(index)].get();
    }
    if (!strip) return;
    if (strip->meterChannels != channels) {
        strip->meterChannels = channels; strip->repaint(strip->diagnostics);
    }
    if (strip->entries == entries) return;
    ++strip->pluginRevision;
    strip->openSlot = [this,output,index](int slot) { if (openPlugin) openPlugin(output,index,slot); };
    strip->entries = std::move(entries);
    strip->updatePluginButtons();
}

void MixerPanel::Strip::updatePluginButtons() {
    const PluginEntry* assigned = nullptr;
    const PluginEntry* selected = nullptr;
    for (const auto& entry : entries) {
        if (entry.slot < 0) assigned = &entry;
        else if (entry.available && (!selected || entry.slot == effectSlot)) selected = &entry;
    }
    auto label = assigned ? assigned->name : TRANS("Instrument");
    const auto font = getLookAndFeel().getTextButtonFont(instrument,std::max(20,instrument.getHeight()));
    const auto fits = [&](const juce::String& s) { return juce::GlyphArrangement::getStringWidth(font,s) <= instrument.getWidth()-12; };
    if (instrument.getWidth() > 20 && !fits(label)) {
        const auto ellipsis = juce::String::charToString(0x2026);
        while (label.isNotEmpty() && !fits(label + ellipsis)) label = label.dropLastCharacters(1);
        label += ellipsis;
    }
    instrument.setButtonText(label);
    effect.setButtonText("FX " + juce::String(int(std::count_if(entries.begin(),entries.end(),[](const auto& e){return e.slot >= 0;}))));
    instrument.setEnabled(assigned && assigned->available);
    instrument.setTooltip(assigned ? assigned->name : TRANS("Instrument"));
    effectSlot = selected ? selected->slot : -1;
    effect.setEnabled(selected != nullptr);
    effect.setTooltip(selected ? selected->name : juce::String("FX"));
    selectEffect.setEnabled(std::any_of(entries.begin(),entries.end(),[](const auto& entry){return entry.slot >= 0;}));
    selectEffect.setTooltip(TRANS("Effects"));
}

void MixerPanel::setRecordState(std::size_t track, bool armed, bool enabled) {
    if (track >= strips_.size()) return;
    strips_[track]->input.setEnabled(enabled);
    auto& button = strips_[track]->arm;
    button.setToggleState(armed, juce::dontSendNotification);
    button.setEnabled(enabled);
    button.setTooltip(armed ? TRANS("Record armed. Press Record to start.") : TRANS("Arm this track for recording"));
}

void MixerPanel::setMeterRoute(size_t track,const juce::String& owner,int channel) {
    if (track<strips_.size() && strips_[track]->meter.setSharedDestination(owner,channel))
        strips_[track]->repaint(strips_[track]->diagnostics);
}
void MixerPanel::clearMeters() {
    auto clear = [](Strip& strip) {
        strip.meter.clear(); strip.vu = {}; strip.bands = {}; strip.history.clear(); strip.repaint();
    };
    for (auto& strip : strips_) clear(*strip);
    for (auto& strip : buses_) clear(*strip);
    for (auto& strip : returns_) clear(*strip);
    if (master_) { masterAnalyzer_.clear(); clear(*master_); }
    if (cue_) clear(*cue_);
}

void MixerPanel::Strip::paint(juce::Graphics& g) {
    const auto bounds = getLocalBounds().toFloat();
    const auto face = getLookAndFeel().isColourSpecified(ostfstudio::console::LookAndFeel::panelColourId)
        ? findColour(ostfstudio::console::LookAndFeel::panelColourId) : juce::Colour(0xff364448);
    ostfstudio::console::LookAndFeel::verticalGradient(g, bounds, face.brighter(.08f).getARGB(), face.darker(.48f).getARGB());
    g.fillRoundedRectangle(bounds, 4.f);
    g.setColour(face.brighter(.30f));
    g.drawRoundedRectangle(bounds.reduced(.5f), 4.f, 1.f);
    g.setColour(colour.withAlpha(.27f));
    g.fillRoundedRectangle(2.f,2.f,bounds.getWidth()-4,34.f,3.f);
    g.setColour(colour);
    g.fillRect(4,4,3,30);
    if (!compactModule) ViewButton::drawIcon(g,icon,10.f,16.f);
    if (!isMaster && !diagnostics.isEmpty()) {
        auto box = diagnostics.reduced(1, 2).toFloat();
        if (!meter.drawSharedDestination(g, box)) {
            if (analyzerMode == MeterSelector::Mode::spectrogram)
                history.draw(g, box);
            else if (analyzerMode == MeterSelector::Mode::spectrum)
                ostfstudio::console::drawSpectrumPlot(g, box, bands);
            else
                ostfstudio::console::drawChannelVu(g, box, vu, meterChannels, "VU");
        }
    }
    if (isTrack) {
        g.setColour(juce::Colour(0xffe1e4de));
        g.setFont(juce::FontOptions(11.f));
        g.drawText(TRANS("Pan"),pan.getX(),pan.getY()-14,pan.getWidth(),14,juce::Justification::centred);
    }
}

MixerPanel::MixerPanel() {
    addAndMakeVisible(caption_);
    addAndMakeVisible(capture_);
    capture_.setComponentID("mixer-capture-midi");
    capture_.setTooltip(TRANS("Create a clip from the recent notes played while armed"));
    capture_.setEnabled(false);
    capture_.onClick = [this] { if (captureTrack_ && captureMidi) captureMidi(*captureTrack_); };
    meterMode_.setTitle(TRANS("Mixer meter mode"));
    meterMode_.onChange = [this](MeterSelector::Mode mode) {
        setChannelAnalyzer(mode);
        if (analyzerChanged) analyzerChanged(mode);
    };
    addAndMakeVisible(meterMode_);
    addAndMakeVisible(addBusButton_);
    addAndMakeVisible(addReturnButton_);
    addAndMakeVisible(trackVisibility_);
    trackVisibility_.setComponentID("mixer-track-visibility");
    trackVisibility_.onClick = [this] {
        juce::PopupMenu menu;
        menu.addItem(1, TRANS("Show all tracks"), !hiddenTrackIds_.empty());
        menu.addSeparator();
        for (size_t index : trackOrder_)
            menu.addItem(int(index + 2), strips_[index]->name.getText(), true, trackStripVisible(index));
        menu.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(&trackVisibility_),
            [safe = SafePointer<MixerPanel>(this), ids = trackIds_](int choice) {
                if (!safe || choice == 0 || safe->trackIds_ != ids) return;
                if (choice == 1) safe->resetTrackVisibility();
                else {
                    const auto index = size_t(choice - 2);
                    safe->setTrackStripVisible(index, !safe->trackStripVisible(index));
                }
            });
    };
    addAndMakeVisible(outputVisibility_);
    outputViewport_.setComponentID("mixer-output-strips");
    masterViewport_.setComponentID("mixer-master-strip");
    outputVisibility_.setComponentID("mixer-output-visibility");
    outputVisibility_.onClick = [this] {
        juce::PopupMenu menu;
        menu.addItem(1, TRANS("Buses"), true, (visibleOutputs_ & 1) != 0);
        menu.addItem(2, TRANS("Returns"), true, (visibleOutputs_ & 2) != 0);
        menu.addItem(3, TRANS("Cue"), true, (visibleOutputs_ & 4) != 0);
        menu.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(&outputVisibility_),
            [safe = SafePointer<MixerPanel>(this)](int choice) {
                if (!safe || choice < 1 || choice > 3) return;
                safe->setOutputVisibility(safe->visibleOutputs_ ^ (1 << (choice - 1)));
                if (safe->outputVisibilityChanged) safe->outputVisibilityChanged(safe->visibleOutputs_);
            });
    };
    addAndMakeVisible(masterViewport_);
    masterViewport_.setScrollBarsShown(true, true);
    addAndMakeVisible(viewport_);
    addAndMakeVisible(outputViewport_);
    viewport_.setViewedComponent(&rack_, false);
    viewport_.setScrollBarsShown(true, true);
    outputViewport_.setViewedComponent(&outputRack_, false);
    outputViewport_.setScrollBarsShown(true, true);
    addBusButton_.setTitle(TRANS("Add bus track"));
    addReturnButton_.setTitle(TRANS("Add return track"));
    addBusButton_.onClick = [this] { if (requestAddOutput) requestAddOutput(false); };
    addReturnButton_.onClick = [this] { if (requestAddOutput) requestAddOutput(true); };
}

void MixerPanel::setAddOutputAvailability(bool canAddBus, bool canAddReturn) {
    addBusButton_.setEnabled(canAddBus);
    addReturnButton_.setEnabled(canAddReturn);
}

void MixerPanel::renameTrack(std::size_t index, const juce::String& name) {
    if (index < strips_.size()) {
        strips_[index]->name.setText(name, juce::dontSendNotification);
        strips_[index]->name.setTooltip(name);
    }
}

ViewButton::Icon MixerPanel::trackIcon(const ostfstudio::OstfpPreview& project,size_t i) {
    using Icon = ViewButton::Icon;
    const auto kind = project.trackKinds[i];
    const auto group = project.mixerGroups[i];
    if (kind == ostfstudio::TrackKind::drum) return Icon::drums;
    if (kind == ostfstudio::TrackKind::audio) return Icon::audio;
    if (project.chordVoicingTrack == i) return Icon::score;
    if (group == ostfstudio::MixerTrackGroup::vocal) return Icon::chorus;
    if (group == ostfstudio::MixerTrackGroup::melody) return Icon::melody;
    return Icon::pitched;
}
void MixerPanel::setTracks(const ostfstudio::OstfpPreview& project) {
    setCaptureAvailable({}, false);
    trackIds_ = project.trackIds;
    if (project.chordVoicingTrack) trackIds_.add({});
    std::erase_if(hiddenTrackIds_, [&](const auto& id) { return !trackIds_.contains(id); });
    strips_.clear();
    buses_.clear();
    returns_.clear();
    routing_ = {};
    outputNames_ = {};
    routing_.returnCount = routing_.busCount = 0;
    const auto& tracks = project.trackLanes;
    channels_.assign(tracks.size(), {});
    if (project.chordVoicingTrack) channels_[*project.chordVoicingTrack].muted = true;
    trackOrder_.resize(tracks.size());
    std::iota(trackOrder_.begin(), trackOrder_.end(), std::size_t{0});
    std::stable_sort(trackOrder_.begin(), trackOrder_.end(), [&](auto a, auto b) { return project.mixerGroups[a] < project.mixerGroups[b]; });
    caption_.setText(project.chordVoicings > 0
        ? TRANS("Global Timeline: ") + juce::String(project.chordVoicings) + TRANS(" chord voicings")
        : TRANS("Global Timeline tracks"), juce::dontSendNotification);

    for (std::size_t i = 0; i < tracks.size(); ++i) {
        auto strip = std::make_unique<Strip>(juce::String::fromUTF8(tracks[i].label), project.trackKinds[i] == ostfstudio::TrackKind::audio ? "Audio" : groupName(project.mixerGroups[i]), true);
        strip->icon = trackIcon(project,i);
        strip->colour = juce::Colour(project.trackColour(i));
        strip->contextMenu = [this, i] { if (rowMenu) rowMenu(false, i); };
        using namespace ostfstudio;
        strip->name.setTooltip(strip->name.getText());
        strip->volume.setTooltip(TRANS("Volume"));
        strip->pan.setTooltip(TRANS("Pan"));
        strip->mute.setTooltip(TRANS("Mute"));
        strip->mute.setToggleState(channels_[i].muted,juce::dontSendNotification);
        strip->solo.setTooltip(TRANS("Solo"));
        strip->cue.setTooltip(TRANS("Send this track to Cue before its fader."));
        auto* controls = strip.get();
        strip->volume.onValueChange = [this, i, controls] { setVolumeDb(i, controls->volume.getValue()); };
        strip->pan.onValueChange = [this, i, controls] { setPan(i, static_cast<float>(controls->pan.getValue() / 100.0)); };
        strip->mute.onClick = [this, i, controls] { setMuted(i, controls->mute.getToggleState()); };
        strip->solo.onClick = [this, i, controls] { setSoloed(i, controls->solo.getToggleState()); };
        if (i < project.sourceTrackCount()) {
            strip->input.setTitle(strip->name.getText() + " mixer input");
            strip->addAndMakeVisible(strip->input);
            strip->input.onClick = [this, i, controls] { if (chooseInput) chooseInput(i, &controls->input); };
            if (project.trackKinds[i] != ostfstudio::TrackKind::audio) {
                strip->addAndMakeVisible(strip->velocity);
            } else {
                auto& gain = strip->inputGain;
                gain.setTitle(strip->name.getText() + " mixer input gain");
                gain.setTooltip(TRANS("Recording input gain (dB)"));
                strip->addAndMakeVisible(strip->inputMeter);
                strip->inputMeter.setTitle(TRANS("Recording input level"));
                gain.getProperties().set("consoleHardware",true);
                gain.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
                gain.setTextBoxStyle(juce::Slider::TextBoxRight,false,50,17);
                gain.setRange(-60.0,24.0,0.1);
                gain.setDoubleClickReturnValue(true,0.0);
                gain.setTextValueSuffix(" dB");
                gain.onValueChange = [this,i,controls] {
                    if (inputGainChanged) inputGainChanged(i,controls->inputGain.getValue());
                };
                strip->addAndMakeVisible(gain);
            }
            strip->addAndMakeVisible(strip->arm);
            strip->arm.onClick = [this, i, controls] {
                if (recordArmChanged) recordArmChanged(i, !controls->arm.getToggleState());
            };
        }
        strip->cue.onClick = [this, i, controls] {
            setCue(i, controls->cue.getToggleState());
        };
        strip->output.onChange = [this, i, controls] {
            setOutputBus(i, controls->output.getSelectedId() - 2);
        };
        rack_.addAndMakeVisible(*strip);
        strips_.push_back(std::move(strip));
    }

    addBus();
    addBus();
    master_ = std::make_unique<Strip>(TRANS("Master"), "OUTPUT", false);
    master_->isMaster = true;
    masterAnalyzer_.clear();
    master_->masterDisplay=&masterAnalyzer_;
    master_->addAndMakeVisible(masterAnalyzer_);
    cue_ = std::make_unique<Strip>("Cue", "MONITOR", false);
    for (auto* strip : {master_.get(), cue_.get()}) {
        const bool cue = strip == cue_.get();
        strip->hardware.setTitle(cue ? "Cue hardware output" : "Master hardware output");
        strip->addAndMakeVisible(strip->hardware);
        strip->hardware.onClick = [this, cue, strip] { if (chooseHardwareOutput) chooseHardwareOutput(cue, &strip->hardware); };
    }
    cue_->status.setTitle(TRANS("Cue output"));
    master_->contextMenu = [this] { if (rowMenu) rowMenu(true, 0); };
    master_->mute.onClick = [this] { setOutputMuted(0, master_->mute.getToggleState()); };
    master_->status.setText(TRANS("Out 1-2"), juce::dontSendNotification);
    cue_->listenOnMain->setToggleState(listeningOnMain_, juce::dontSendNotification);
    cue_->listenOnMain->onClick = [this] {
        listeningOnMain_ = cue_->listenOnMain->getToggleState();
        updateCueStatus();
        if (cueMonitorChanged) cueMonitorChanged(listeningOnMain_);
    };
    updateCueStatus();
    master_->volume.onValueChange = [this] {
        routing_.masterDb = master_->volume.getValue();
        if (routingChanged) routingChanged();
    };
    cue_->volume.onValueChange = [this] {
        routing_.cueDb = cue_->volume.getValue();
        if (routingChanged) routingChanged();
    };
    master_->meter.setTitle("Master stereo peak meter");
    master_->setComponentID("master-strip");
    masterViewport_.setViewedComponent(master_.get(), false);
    outputRack_.addAndMakeVisible(*cue_);
    addReturn();
    refreshAudibility();
    viewport_.setViewPosition(0, 0);
    outputViewport_.setViewPosition(0, 0);
}

juce::String MixerPanel::busName(std::size_t index) {
    return TRANS("Bus ") + juce::String(int(index + 1));
}

juce::String MixerPanel::outputName(std::size_t slot) const {
    if (outputNames_[slot].isNotEmpty()) return outputNames_[slot];
    if (slot == 0) return TRANS("Master");
    if (ostfstudio::isReturnOutput(slot)) return TRANS("Return ") + juce::String(static_cast<int>(ostfstudio::outputReturnIndex(slot) + 1));
    return busName(ostfstudio::outputBusIndex(slot));
}

juce::String MixerPanel::numberedOutputName(std::size_t slot) const {
    const auto name = outputName(slot);
    if (slot == 0 || outputNames_[slot].isEmpty()) return name;
    const auto number = ostfstudio::isReturnOutput(slot)
        ? TRANS("Return ") + juce::String(int(ostfstudio::outputReturnIndex(slot) + 1))
        : busName(ostfstudio::outputBusIndex(slot));
    return name == number ? name : number + " / " + name;
}

void MixerPanel::renameOutput(std::size_t slot, const juce::String& name) {
    if (!routing_.hasOutput(slot)) return;
    outputNames_[slot] = name;
    const auto label = outputName(slot);
    const bool send = ostfstudio::isReturnOutput(slot);
    auto* strip = slot == 0 ? master_.get() : send ? returns_[ostfstudio::outputReturnIndex(slot)].get()
                                                  : buses_[ostfstudio::outputBusIndex(slot)].get();
    strip->name.setText(label, juce::dontSendNotification);
    if (slot != 0) {
        const auto number = send ? TRANS("Return ") + juce::String(int(ostfstudio::outputReturnIndex(slot) + 1))
                                 : busName(ostfstudio::outputBusIndex(slot));
        const auto group = send ? TRANS("RETURN") : TRANS("BUS");
        strip->classification.setText(label == number ? group : number, juce::dontSendNotification);
    }
    if (send) { updateReturnOptions(); return; }
    for (auto& track : strips_) {
        auto& selector = track->output;
        const auto id = slot == 0 ? 1 : static_cast<int>(ostfstudio::outputBusIndex(slot) + 2);
        const bool selected = selector.getSelectedId() == id;
        selector.changeItemText(id, TRANS("Out: ") + numberedOutputName(slot));
        if (selected) selector.setSelectedId(id, juce::dontSendNotification);
    }
}

void MixerPanel::addBus() {
    if (routing_.busCount >= ostfstudio::maxMixerBuses) return;
    const auto index = routing_.busCount++;
    auto strip = std::make_unique<Strip>(busName(index), "BUS", false);
    strip->contextMenu = [this, index] { if (rowMenu) rowMenu(true, ostfstudio::busOutput(index)); };
    strip->mute.onClick = [this, index, button = &strip->mute] {
        setOutputMuted(ostfstudio::busOutput(index), button->getToggleState());
    };
    strip->status.setText(TRANS("To Master"), juce::dontSendNotification);
    strip->volume.onValueChange = [this, index, control = &strip->volume] {
        routing_.busDb[index] = control->getValue();
        if (routingChanged) routingChanged();
    };
    outputRack_.addAndMakeVisible(*strip);
    buses_.push_back(std::move(strip));
    for (auto& track : strips_)
        track->output.addItem(TRANS("Out: ") + busName(index), static_cast<int>(index + 2));
    resized();
}

void MixerPanel::addReturn() {
    if (routing_.returnCount >= ostfstudio::maxMixerReturns) return;
    const auto index = routing_.returnCount++;
    auto strip = std::make_unique<Strip>(TRANS("Return ") + juce::String(static_cast<int>(index + 1)), "RETURN", false);
    strip->contextMenu = [this, index] { if (rowMenu) rowMenu(true, ostfstudio::returnOutput(index)); };
    strip->mute.onClick = [this, index, button = &strip->mute] { setOutputMuted(index + 3, button->getToggleState()); };
    strip->status.setText(TRANS("To Master"), juce::dontSendNotification);
    strip->volume.onValueChange = [this, index, control = &strip->volume] {
        routing_.returnDb[index] = control->getValue();
        if (routingChanged) routingChanged();
    };
    outputRack_.addAndMakeVisible(*strip);
    returns_.push_back(std::move(strip));
    updateReturnOptions();
    resized();
}

void MixerPanel::updateReturnOptions() {
    for (size_t t=0;t<strips_.size();++t) {
        auto& strip = *strips_[t];
        strip.sends.resize(ostfstudio::maxMixerReturns);
        for (size_t r=0;r<strip.sends.size();++r) {
            auto& send = strip.sends[r];
            if (!send) {
                send = std::make_unique<Send>();
                strip.sendRack.addAndMakeVisible(*send);
                send->knob.onValueChange = [this,t,r,knob=&send->knob] {
                    setSendLevel(t,r,float(knob->getValue()/100.));
                };
            }
            const bool active = r < routing_.returnCount;
            const auto destination = active ? outputName(ostfstudio::returnOutput(r))
                                            : TRANS("Return ") + juce::String(int(r + 1));
            const auto label = TRANS("Send: ") + destination;
            send->setEnabled(active);
            send->setAlpha(active ? 1.0f : 0.42f);
            const auto numbered = active && outputNames_[ostfstudio::returnOutput(r)].isNotEmpty()
                ? juce::String(int(r + 1)) + " " + destination : destination;
            send->name.setText(numbered, juce::dontSendNotification);
            send->name.setTooltip(label);
            send->knob.setName(strip.name.getText() + " / " + label);
            send->knob.setTitle(send->knob.getName());
            send->knob.setTooltip(label);
            send->knob.setValue(active ? channels_[t].returnSends[r]*100. : 0.,juce::dontSendNotification);
        }
        strip.resized();
    }
}

std::unique_ptr<juce::Component> MixerPanel::channelModule(size_t index, std::function<bool()> valid) {
    struct Module final : Strip, private juce::Timer {
        Module(MixerPanel& owner, size_t track, std::function<bool()> guard)
            : Strip(owner.strips_[track]->name.getText(), "", true), mixer(owner), index(track), valid(std::move(guard)) {
            compactModule=true;
            sendViewport.setComponentID("inspector-sends");
            sendViewport.setScrollBarThickness(10);
            colour=mixer.strips_[index]->colour;
            setTitle(name.getText()+" "+TRANS("Mixer"));
            for (auto* child : getChildren()) child->setVisible(false);
            volume.setVisible(true); pan.setVisible(true); output.setVisible(true); sendViewport.setVisible(true);
            if (owner.strips_[index]->input.isVisible()) {
                addAndMakeVisible(input);
                input.setTitle(name.getText() + " module input");
                input.onClick = [this] { if (valid() && mixer.chooseInput) mixer.chooseInput(index, &input); };
            }
            if (owner.strips_[index]->inputGain.isVisible()) {
                addAndMakeVisible(inputGain);
                addAndMakeVisible(inputMeter);
                inputGain.setTitle(owner.strips_[index]->inputGain.getTitle());
                inputGain.setTooltip(TRANS("Recording input gain (dB)"));
                inputGain.setSliderStyle(juce::Slider::LinearHorizontal);
                inputGain.setRange(-60., 24., .1);
                inputGain.setDoubleClickReturnValue(true, 0.);
                inputGain.setTextValueSuffix(" dB");
                inputGain.setTextBoxStyle(juce::Slider::TextBoxRight, false, 58, 18);
                inputGain.onValueChange = [this] {
                    if (valid() && mixer.inputGainChanged) mixer.inputGainChanged(index, inputGain.getValue());
                };
            }
            pan.setComponentID("inspector-pan");
            horizontal(pan);
            volume.onValueChange=[this]{ if (valid()) mixer.setVolumeDb(index,volume.getValue()); };
            pan.onValueChange=[this]{ if (valid()) mixer.setPan(index,float(pan.getValue()/100.)); };
            output.onChange=[this]{ if (valid()) mixer.setOutputBus(index,output.getSelectedId()-2); };
            sizeModule();
            timerCallback();
            startTimerHz(10);
        }
        static void horizontal(juce::Slider& slider) {
            slider.getProperties().remove("consoleHardware");
            slider.setSliderStyle(juce::Slider::LinearHorizontal);
            slider.setTextBoxStyle(juce::Slider::TextBoxRight,false,42,18);
        }
        void timerCallback() override {
            if (!valid()) { setEnabled(false); stopTimer(); return; }
            const auto& original=*mixer.strips_[index];
            input.setButtonText(original.input.getButtonText());
            input.setEnabled(original.input.isEnabled());
            if (inputGain.isVisible()) {
                if (!inputGain.isMouseButtonDown() && !inputGain.hasKeyboardFocus(true))
                    inputGain.setValue(original.inputGain.getValue(), juce::dontSendNotification);
                inputMeter.update(original.inputMeter.peak(), juce::Time::getMillisecondCounterHiRes() * .001);
            }
            if (!volume.isMouseButtonDown() && !volume.hasKeyboardFocus(true))
                volume.setValue(original.volume.getValue(),juce::dontSendNotification);
            if (!pan.isMouseButtonDown() && !pan.hasKeyboardFocus(true))
                pan.setValue(original.pan.getValue(),juce::dontSendNotification);
            if (output.getNumItems()!=original.output.getNumItems()) {
                output.clear(juce::dontSendNotification);
                for (int i=0;i<original.output.getNumItems();++i)
                    output.addItem(original.output.getItemText(i),original.output.getItemId(i));
            }
            for (int i=0;i<output.getNumItems();++i)
                if (output.getItemText(i)!=original.output.getItemText(i))
                    output.changeItemText(output.getItemId(i),original.output.getItemText(i));
            output.setSelectedId(original.output.getSelectedId(),juce::dontSendNotification);
            const size_t count=mixer.routing().returnCount;
            const bool layout=sends.size()!=count;
            sends.resize(count);
            for (size_t r=0;r<count;++r) {
                auto& send=sends[r];
                if (!send) {
                    send=std::make_unique<Send>();
                    horizontal(send->knob);
                    send->name.setJustificationType(juce::Justification::centredLeft);
                    send->name.setFont(juce::FontOptions(12.f,juce::Font::bold));
                    send->knob.setComponentID("inspector-send-" + juce::String(int(r+1)));
                    sendRack.addAndMakeVisible(*send);
                    send->knob.onValueChange=[this,r]{ if (valid()) mixer.setSendLevel(index,r,float(sends[r]->knob.getValue()/100.)); };
                }
                send->name.setText(original.sends[r]->name.getText(),juce::dontSendNotification);
                send->knob.setTooltip(original.sends[r]->knob.getTooltip());
                if (!send->knob.isMouseButtonDown() && !send->knob.hasKeyboardFocus(true))
                    send->knob.setValue(original.sends[r]->knob.getValue(),juce::dontSendNotification);
            }
            if (layout) { sizeModule(); resized(); }
        }
        void sizeModule() {
            // Reserve three complete sends. Grow once, then scroll only the send list.
            const int rows = std::clamp(int(sends.size()), 3, 4);
            setSize(246, 90 + rows * 46 + (input.isVisible() ? 30 : 0) + (inputGain.isVisible() ? 24 : 0));
        }
        MixerPanel& mixer;
        size_t index;
        std::function<bool()> valid;
    };
    return std::make_unique<Module>(*this,index,std::move(valid));
}

void MixerPanel::setVolumeDb(std::size_t index, double db) {
    channels_[index].volumeDb = db;
    strips_[index]->volume.setValue(db, juce::dontSendNotification);
    if (channelChanged) channelChanged(index);
}

void MixerPanel::displayPan(std::size_t index, float pan) {
    if (index < strips_.size() && !strips_[index]->pan.isMouseButtonDown())
        strips_[index]->pan.setValue(pan * 100.0, juce::dontSendNotification);
}

void MixerPanel::setPan(std::size_t index, float pan) {
    channels_[index].pan = std::clamp(pan, -1.0f, 1.0f);
    strips_[index]->pan.setValue(channels_[index].pan * 100.0, juce::dontSendNotification);
    if (channelChanged) channelChanged(index);
}

void MixerPanel::setOutputBus(std::size_t index, int bus) {
    channels_[index].outputBus = std::clamp(bus, -1, static_cast<int>(routing_.busCount) - 1);
    strips_[index]->output.setSelectedId(channels_[index].outputBus + 2, juce::dontSendNotification);
    if (routingChanged) routingChanged();
}

void MixerPanel::setSendLevel(std::size_t index, std::size_t target, float level) {
    if (target >= routing_.returnCount) return;
    channels_[index].returnSends[target] = std::clamp(level, 0.0f, 1.0f);
    strips_[index]->sends[target]->knob.setValue(channels_[index].returnSends[target] * 100.0, juce::dontSendNotification);
    if (routingChanged) routingChanged();
}

void MixerPanel::setCue(std::size_t index, bool enabled) {
    channels_.at(index).cue = enabled;
    strips_.at(index)->cue.setToggleState(enabled, juce::dontSendNotification);
    if (channelChanged) channelChanged(index);
}

void MixerPanel::setInverted(std::size_t index, bool inverted) {
    channels_.at(index).invertPolarity = inverted;
    if (channelChanged) channelChanged(index);
}

void MixerPanel::setActiveOutputCount(int count) {
    activeOutputCount_ = count;
    updateCueStatus();
}

void MixerPanel::setCaptureAvailable(std::optional<size_t> track, bool enabled) {
    if (track && *track >= strips_.size()) track.reset();
    captureTrack_ = track;
    capture_.setEnabled(track.has_value() && enabled);
}

void MixerPanel::setInputState(size_t i, const juce::String& label, bool enabled) {
    if (i >= strips_.size()) return;
    auto& strip = *strips_[i];
    strip.input.setButtonText(label);
    strip.input.setTooltip(label);
    strip.input.setEnabled(enabled);
}

std::optional<size_t> MixerPanel::dropTargetAt(juce::Point<int> point, bool output) const {
    auto* hit = const_cast<MixerPanel*>(this)->getComponentAt(point);
    auto contains = [hit](const auto& strip) { return strip && (strip.get()==hit || strip->isParentOf(hit)); };
    if (output) {
        if (contains(master_)) return 0;
        for (size_t i=0; i<buses_.size(); ++i) if (contains(buses_[i])) return ostfstudio::busOutput(i);
        for (size_t i=0; i<returns_.size(); ++i) if (contains(returns_[i])) return ostfstudio::returnOutput(i);
    } else for (size_t i=0; i<strips_.size(); ++i) if (contains(strips_[i])) return i;
    return {};
}

void MixerPanel::highlightDrop(std::optional<size_t> track, std::optional<size_t> output) {
    auto mark = [](const auto& strip, bool on) {
        if (strip && strip->highlighted != on) { strip->highlighted = on; strip->repaint(); }
    };
    for (size_t i=0; i<strips_.size(); ++i) mark(strips_[i],track==i);
    for (size_t i=0; i<buses_.size(); ++i) mark(buses_[i],output==ostfstudio::busOutput(i));
    for (size_t i=0; i<returns_.size(); ++i) mark(returns_[i],output==ostfstudio::returnOutput(i));
    mark(master_,output==0);
}

void MixerPanel::setHardwareOutputLabels(juce::String master, juce::String cue, bool cueActive) {
    masterDestination_ = master; cueDestination_ = cue; cueDestinationActive_ = cueActive;
    updateCueStatus();
}

void MixerPanel::updateCueStatus() {
    if (!cue_) return;
    const auto master = masterDestination_.isEmpty() ? TRANS("Out 1-2") : masterDestination_;
    const auto cue = cueDestination_.isEmpty() ? TRANS("Out 3-4") : cueDestination_;
    master_->hardware.setButtonText(master + "  ▾");
    cue_->hardware.setButtonText(cue + "  ▾");
    master_->status.setText(master, juce::dontSendNotification);
    cue_->listenOnMain->setButtonText(TRANS("Listen on Master"));
    cue_->listenOnMain->setTooltip(TRANS("Monitor Cue on the selected Master output"));
    juce::String status;
    if (cueDestination_.isNotEmpty()) {
        status = cueDestinationActive_ ? cue : TRANS("Output inactive");
        if (listeningOnMain_) status = cueDestinationActive_ ? master + " + " + cue : master;
    } else if (activeOutputCount_ < 0) status = TRANS("Cue bus");
    else if (activeOutputCount_ == 0) status = TRANS("No audio output");
    else if (listeningOnMain_) status = activeOutputCount_ >= 4 ? TRANS("Out 1-2 + 3-4") : TRANS("Out 1-2");
    else status = activeOutputCount_ >= 4 ? TRANS("Out 3-4") : TRANS("Out 3-4 inactive");
    cue_->status.setText(status, juce::dontSendNotification);
}

void MixerPanel::setMuted(std::size_t index, bool muted) {
    channels_[index].muted = muted;
    strips_[index]->mute.setToggleState(muted, juce::dontSendNotification);
    refreshAudibility();
    if (channelChanged) channelChanged(index);
}

void MixerPanel::setSoloed(std::size_t index, bool soloed) {
    channels_[index].soloed = soloed;
    strips_[index]->solo.setToggleState(soloed, juce::dontSendNotification);
    refreshAudibility();
    if (channelChanged) channelChanged(index);
}

ostfstudio::SessionMix MixerPanel::snapshot() const {
    ostfstudio::SessionMix mix;
    mix.tracks = channels_;
    mix.routing = routing_;
    mix.outputNames = outputNames_;
    return mix;
}

void MixerPanel::restore(const ostfstudio::SessionMix& mix) {
    if (mix.tracks.size() != channels_.size() && mix.tracks.size() + 1 != channels_.size()) return;
    const auto buses = std::clamp(mix.routing.busCount, ostfstudio::minMixerOutputsPerKind, ostfstudio::maxMixerBuses);
    const auto returns = std::clamp(mix.routing.returnCount, ostfstudio::minMixerOutputsPerKind, ostfstudio::maxMixerReturns);
    if (routing_.busCount > buses) {
        for (auto& strip : strips_) {
            strip->output.clear(juce::dontSendNotification);
            strip->output.addItem(TRANS("Out: Master"), 1);
            for (std::size_t i = 0; i < buses; ++i)
                strip->output.addItem(TRANS("Out: ") + busName(i), static_cast<int>(i + 2));
        }
        buses_.resize(buses);
        routing_.busCount = buses;
    }
    while (routing_.busCount < buses) addBus();
    if (routing_.returnCount > returns) {
        returns_.resize(returns);
        routing_.returnCount = returns;
        updateReturnOptions();
    }
    while (routing_.returnCount < returns) addReturn();
    outputNames_ = mix.outputNames;
    for (std::size_t slot = 0; slot < outputNames_.size(); ++slot)
        if (routing_.hasOutput(slot)) renameOutput(slot, mix.outputNames[slot]);
    routing_.masterDb = mix.routing.masterDb;
    routing_.cueDb = mix.routing.cueDb;
    routing_.busDb = mix.routing.busDb;
    routing_.returnDb = mix.routing.returnDb;
    master_->volume.setValue(routing_.masterDb, juce::dontSendNotification);
    cue_->volume.setValue(routing_.cueDb, juce::dontSendNotification);
    for (std::size_t i = 0; i < buses_.size(); ++i) buses_[i]->volume.setValue(routing_.busDb[i], juce::dontSendNotification);
    for (std::size_t i = 0; i < returns_.size(); ++i) returns_[i]->volume.setValue(routing_.returnDb[i], juce::dontSendNotification);
    std::copy(mix.tracks.begin(), mix.tracks.end(), channels_.begin());
    for (std::size_t i = 0; i < channels_.size(); ++i) {
        const auto& track = channels_[i];
        auto& strip = *strips_[i];
        strip.volume.setValue(track.volumeDb, juce::dontSendNotification);
        strip.pan.setValue(track.pan * 100.0, juce::dontSendNotification);
        strip.mute.setToggleState(track.muted, juce::dontSendNotification);
        strip.solo.setToggleState(track.soloed, juce::dontSendNotification);
        strip.cue.setToggleState(track.cue, juce::dontSendNotification);
        strip.output.setSelectedId(track.outputBus + 2, juce::dontSendNotification);
        for (size_t r=0;r<strip.sends.size();++r)
            strip.sends[r]->knob.setValue(r < returns ? track.returnSends[r]*100. : 0.,juce::dontSendNotification);
        if (channelChanged) channelChanged(i);
    }
    refreshAudibility();
    routing_.outputMuted = mix.routing.outputMuted;
    master_->mute.setToggleState(routing_.outputMuted[0], juce::dontSendNotification);
    for (std::size_t i = 0; i < buses_.size(); ++i)
        buses_[i]->mute.setToggleState(routing_.outputMuted[ostfstudio::busOutput(i)], juce::dontSendNotification);
    for (std::size_t i = 0; i < returns_.size(); ++i)
        returns_[i]->mute.setToggleState(routing_.outputMuted[3 + i], juce::dontSendNotification);
    resized();
    if (routingChanged) routingChanged();
}

void MixerPanel::setOutputVisibility(int mask) {
    visibleOutputs_ = mask & 7;
    resized();
}

bool MixerPanel::trackStripVisible(size_t index) const {
    return index < size_t(trackIds_.size()) && !hiddenTrackIds_.contains(trackIds_[int(index)]);
}

void MixerPanel::setTrackStripVisible(size_t index, bool visible) {
    if (index >= size_t(trackIds_.size())) return;
    const auto& id = trackIds_[int(index)];
    if (visible) hiddenTrackIds_.erase(id);
    else hiddenTrackIds_.insert(id);
    resized();
}

void MixerPanel::resetTrackVisibility() {
    if (hiddenTrackIds_.empty()) return;
    hiddenTrackIds_.clear();
    resized();
}

void MixerPanel::resized() {
    auto area = getLocalBounds().reduced(6, 0);
    auto toolbar = area.removeFromTop(24);
    addReturnButton_.setBounds(toolbar.removeFromRight(94).reduced(1));
    addBusButton_.setBounds(toolbar.removeFromRight(94).reduced(1));
    outputVisibility_.setBounds(toolbar.removeFromRight(124).reduced(1));
    trackVisibility_.setBounds(toolbar.removeFromLeft(std::min(118, toolbar.getWidth())).reduced(1));
    trackVisibility_.setEnabled(!strips_.empty());
    capture_.setBounds(toolbar.removeFromLeft(std::min(114, toolbar.getWidth())).reduced(1));
    meterMode_.setBounds(toolbar.removeFromLeft(std::min(222,toolbar.getWidth())).reduced(1));
    caption_.setBounds(toolbar);
    setChannelAnalyzer(meterMode_.selected());
    const int height = std::max(routing_.returnCount>4 ? 575 : 468, area.getHeight() - viewport_.getScrollBarThickness());
    masterViewport_.setBounds(area.removeFromRight(std::min(masterWidth, area.getWidth() * 43 / 100)));
    if (master_) {
        const int masterHeight = std::max(masterViewport_.getHeight(), masterViewport_.getWidth() < 510 ? 640 : 490);
        const int scroll = masterHeight > masterViewport_.getHeight() ? masterViewport_.getScrollBarThickness() : 0;
        master_->setSize(std::max(340, masterViewport_.getWidth() - scroll), masterHeight);
    }
    area.removeFromRight(6);
    const auto outputCount = ((visibleOutputs_ & 1) ? int(buses_.size()) : 0)
        + ((visibleOutputs_ & 2) ? int(returns_.size()) : 0) + (((visibleOutputs_ & 4) && cue_) ? 1 : 0);
    const auto groupWidth = std::min(outputWidth * outputCount, area.getWidth() * 2 / 5);
    outputViewport_.setBounds(area.removeFromRight(groupWidth));
    outputViewport_.setVisible(outputCount > 0);
    if (outputCount > 0) area.removeFromRight(6);
    viewport_.setBounds(area);
    rack_.setSize(stripWidth * (static_cast<int>(strips_.size()) - static_cast<int>(hiddenTrackIds_.size())), height);
    outputRack_.setSize(outputWidth * outputCount, height);
    auto tracks = rack_.getLocalBounds();
    for (const auto index : trackOrder_) {
        const bool visible = trackStripVisible(index);
        strips_[index]->setVisible(visible);
        if (visible) strips_[index]->setBounds(tracks.removeFromLeft(stripWidth).reduced(2, 1));
    }
    auto outputs = outputRack_.getLocalBounds();
    const auto place = [&](Strip& strip, int group) {
        const bool visible = (visibleOutputs_ & group) != 0;
        strip.setVisible(visible);
        if (visible) strip.setBounds(outputs.removeFromLeft(outputWidth).reduced(2, 1));
    };
    for (auto& bus : buses_) place(*bus, 1);
    for (auto& strip : returns_) place(*strip, 2);
    if (cue_) place(*cue_, 4);
}

void MixerPanel::refreshAudibility() {
    for (std::size_t i = 0; i < strips_.size(); ++i) {
        const auto label = channels_[i].muted ? TRANS("Muted") : isAudible(i) ? TRANS("Active") : TRANS("Excluded");
        strips_[i]->status.setText(label, juce::dontSendNotification);
    }
}

double MixerPanel::outputVolume(std::size_t index) const {
    if (index == 0) return routing_.masterDb;
    if (!ostfstudio::isReturnOutput(index)) return routing_.busDb[ostfstudio::outputBusIndex(index)];
    return routing_.returnDb[index - 3];
}

void MixerPanel::setOutputVolume(std::size_t index, double db) {
    if (index == 0) master_->volume.setValue(db, juce::sendNotificationSync);
    else if (!ostfstudio::isReturnOutput(index)) buses_[ostfstudio::outputBusIndex(index)]->volume.setValue(db, juce::sendNotificationSync);
    else if (index - 3 < returns_.size()) returns_[index - 3]->volume.setValue(db, juce::sendNotificationSync);
}

void MixerPanel::setOutputMuted(std::size_t index, bool muted) {
    routing_.outputMuted[index] = muted;
    if (index == 0) master_->mute.setToggleState(muted, juce::dontSendNotification);
    else if (!ostfstudio::isReturnOutput(index)) buses_[ostfstudio::outputBusIndex(index)]->mute.setToggleState(muted, juce::dontSendNotification);
    else if (index - 3 < returns_.size()) returns_[index - 3]->mute.setToggleState(muted, juce::dontSendNotification);
    if (routingChanged) routingChanged();
}
