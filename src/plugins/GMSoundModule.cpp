#include "PluginCcMap.h"
#include "StudioPluginEditor.h"
#include "RackSurface.h"
#include <optional>
#include "EditorProgramParameter.h"
#include <juce_audio_processors/juce_audio_processors.h>
#include <GMPreviewData.h>
#define TSF_IMPLEMENTATION
#include "tsf.h"
#include <array>

namespace {
juce::CriticalSection& sharedBankLock() {
    static juce::CriticalSection lock;
    return lock;
}

void closeBank(tsf* bank) {
    const juce::ScopedLock lock(sharedBankLock());
    tsf_close(bank);
}

using Bank = std::unique_ptr<tsf, decltype(&closeBank)>;

// The sample and region tables are immutable and shared between factory-bank instances.

Bank copyFactoryBank() {
    const juce::ScopedLock lock(sharedBankLock());
    static const Bank factory([] {
        const auto module = juce::File::getSpecialLocation(juce::File::currentExecutableFile);
        const auto file = module.getParentDirectory().getParentDirectory().getChildFile("Resources/FluidR3_GM.sf2");
        juce::MemoryBlock bytes;
        const auto length = file.getSize();
        return length > 0 && length <= 256 * 1024 * 1024 && file.loadFileAsData(bytes)
            ? tsf_load_memory(bytes.getData(), static_cast<int>(bytes.getSize())) : nullptr;
    }(), closeBank);
    return Bank(tsf_copy(factory.get()), closeBank);
}

class SoundModule final : public juce::AudioProcessor {
public:
    ostfstudio::PluginCcMap ccMap{*this};
    enum Control { volume, pan, expression, tuning, bendRange, sustain, mute, solo, controlCount };
    static constexpr std::array<int, controlCount> defaults {100, 64, 127, 0, 2, 0, 0, 0};
    static constexpr std::array<int, controlCount> minimum {0, 0, 0, -100, 0, 0, 0, 0};
    static constexpr std::array<int, controlCount> maximum {127, 127, 127, 100, 24, 1, 1, 1};

    SoundModule() : AudioProcessor(BusesProperties().withOutput("Main", juce::AudioChannelSet::stereo(), true)) {
        for (int channel = 0; channel < 16; ++channel)
            for (int control = 0; control < controlCount; ++control) setControl(channel, control, defaults[control]);
        for (int ch = 0; ch < 16; ++ch) {
            const auto n = juce::String(ch + 1);
            addParameter(editorPrograms_[ch] = new ostfstudio::EditorProgramParameter("gmProgram" + n, "MIDI Program Ch " + n, programs_[ch], 128));
        }
        resetBanks();
        loadFactoryBank();
    }

    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 2.0; }
    bool hasEditor() const override { return true; }
    juce::AudioProcessorEditor* createEditor() override;
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return {}; }
    void changeProgramName(int, const juce::String&) override {}
    bool isBusesLayoutSupported(const BusesLayout& layout) const override {
        return layout.getMainOutputChannelSet() == juce::AudioChannelSet::stereo();
    }

    bool loadBank(const juce::File& file) {
        juce::MemoryBlock bytes;
        if (!file.hasFileExtension("sf2") || file.getSize() <= 0 || file.getSize() > 256 * 1024 * 1024
            || !file.loadFileAsData(bytes)) return false;
        return loadBankBytes(bytes.getData(), static_cast<int>(bytes.getSize()), file);
    }

    bool loadFactoryBank() {
        auto factory = copyFactoryBank();
        if (factory) return installBank(std::move(factory), {}, "FluidR3 GM");
        return loadBankBytes(GMPreviewData::StudioPreview_sf2, GMPreviewData::StudioPreview_sf2Size, {});
    }

    bool loadBankBytes(const void* bytes, int size, const juce::File& file) {
        return installBank(Bank(tsf_load_memory(bytes, size), closeBank), file,
                           file == juce::File{} ? "Studio Preview GM" : file.getFileName());
    }

    bool installBank(Bank next, const juce::File& file, const juce::String& name) {
        if (!next || !tsf_set_max_voices(next.get(), 128)) return false;
        for (int channel = 0; channel < 16; ++channel)
            if (!tsf_channel_set_presetindex(next.get(), channel, 0)) return false;
        juce::StringArray names, kits;
        for (int i = 0; i < tsf_get_presetcount(next.get()); ++i)
            names.add(juce::String::fromUTF8(tsf_get_presetname(next.get(), i)));
        for (int i = 0; i < 128; ++i)
            kits.add(names[tsf_get_presetindex(next.get(), 128, i)]);
        const juce::ScopedLock lock(bankLock_);
        tsf_set_output(next.get(), TSF_STEREO_INTERLEAVED, sampleRate_, -12.0f);
        bank_.swap(next);
        file_ = file;
        {
            const juce::ScopedLock metadata(metadataLock_);
            presetNames_.swapWith(names);
            kitNames_.swapWith(kits);
            bankName_ = name;
            for (int ch = 0; ch < 16; ++ch) selectProgram(ch, program(ch));
        }
        return true;
    }

    juce::String bankName() const {
        const juce::ScopedLock lock(metadataLock_);
        return bankName_.isEmpty() ? "No SoundFont loaded" : bankName_;
    }

    void chooseProgram(int ch, int index) {
        editorPrograms_[ch]->choose(index);
        const juce::ScopedLock lock(bankLock_);
        if (bank_) selectProgram(ch, program(ch));
    }
    float peakLevel(int ch) const { return peaks_[ch].load(std::memory_order_relaxed); }
    int program(int channel) const { return programs_[channel].load(); }
    void setProgram(int channel, int program) { programs_[channel] = program; }
    int control(int channel, int id) const { return controls_[channel][id].load(); }
    void setControl(int channel, int id, int value) {
        controls_[channel][id] = juce::jlimit(minimum[id], maximum[id], value);
    }
    void editControl(int channel, int id, int value) {
        setControl(channel, id, value);
        stateEdited();
    }

    enum Detail { bankMsb, bankLsb, transpose, bendCents, masterLevel, masterSemitones, masterFine, detailCount };

    std::optional<std::array<int, detailCount>> detailValues(int channel) const {
        const juce::ScopedTryLock lock(bankLock_);
        if (!lock.isLocked()) return std::nullopt;
        return std::array<int, detailCount>{active_[channel].msb, active_[channel].lsb,
            rpn_[channel].coarse - 64, rpn_[channel].bendCents,
            masterVolume_, masterCoarse_ - 64, masterFine_ - 8192};
    }

    void editDetail(int channel, Detail detail, int value) {
        {
            const juce::ScopedLock lock(bankLock_);
            switch (detail) {
                case bankMsb:
                case bankLsb: {
                    auto& address = active_[channel];
                    (detail == bankMsb ? address.msb : address.lsb) = juce::jlimit(0, 127, value);
                    pending_[channel] = address;
                    if (bank_) selectProgram(channel, program(channel));
                    break;
                }
                case transpose: rpn_[channel].coarse = juce::jlimit(-64, 63, value) + 64; break;
                case bendCents: rpn_[channel].bendCents = juce::jlimit(0, 99, value); break;
                case masterLevel: masterVolume_ = juce::jlimit(0, 16383, value); break;
                case masterSemitones: masterCoarse_ = juce::jlimit(-64, 63, value) + 64; break;
                case masterFine: masterFine_ = juce::jlimit(-8192, 8191, value) + 8192; break;
                case detailCount: return;
            }
        }
        stateEdited();
    }

    void stateEdited() {
        updateHostDisplay(juce::AudioProcessorListener::ChangeDetails{}.withNonParameterStateChanged(true));
    }

    bool hasActivity(int channel) const {
        const auto last = activity_[channel].load();
        return (soundingMask_.load() & (1u << channel)) != 0 || (last != 0 && juce::Time::getMillisecondCounter() - last < 350);
    }
    juce::String presetName(int channel) const {
        const juce::ScopedLock lock(metadataLock_);
        return presetNames_[displayPreset_[channel].load()];
    }
    bool isDrum(int ch) const {
        return drumMode_[ch].load();
    }
    juce::String drumKitName(int program) const {
        const juce::ScopedLock lock(metadataLock_);
        return kitNames_[program];
    }

    void prepareToPlay(double rate, int) override {
        const juce::ScopedLock lock(bankLock_);
        sampleRate_ = juce::roundToInt(rate);
        if (bank_) tsf_set_output(bank_.get(), TSF_STEREO_INTERLEAVED, sampleRate_, -12.0f);
    }
    void releaseResources() override { reset(); }
    void reset() override {
        const juce::ScopedLock lock(bankLock_);
        soundingMask_ = 0;
        for (auto& peak : peaks_) peak = 0;
        for (auto& stamp : activity_) stamp = 0;
        if (!bank_) return;
        for (int channel = 0; channel < 16; ++channel) tsf_channel_sounds_off_all(bank_.get(), channel);
        // TinySoundFont's sounds-off uses a short release. Consume it before restarting.
        for (int remaining = sampleRate_ / 40; remaining > 0;) {
            const auto count = std::min(512, remaining);
            tsf_render_float(bank_.get(), scratch_.data(), count, 0);
            remaining -= count;
        }
    }

    void getStateInformation(juce::MemoryBlock& block) override {
        const juce::ScopedLock lock(bankLock_);
        juce::XmlElement state("OSTF_GM");
        state.setAttribute("bank", file_.getFullPathName());
        state.setAttribute("bankName", bankName_);
        state.setAttribute("masterVolume", masterVolume_);
        state.setAttribute("masterFine", masterFine_);
        state.setAttribute("masterCoarse", masterCoarse_);
        for (int i = 0; i < 16; ++i) {
            state.setAttribute("p" + juce::String(i), program(i));
            auto* part = state.createNewChildElement("part");
            part->setAttribute("channel", i);
            part->setAttribute("bankMsb", active_[i].msb);
            part->setAttribute("bankLsb", active_[i].lsb);
            part->setAttribute("nextMsb", pending_[i].msb);
            part->setAttribute("nextLsb", pending_[i].lsb);
            part->setAttribute("coarse", rpn_[i].coarse);
            part->setAttribute("bendCents", rpn_[i].bendCents);
            for (int id = 0; id < controlCount; ++id) part->setAttribute("c" + juce::String(id), control(i, id));
        }
        ccMap.save(state);
        copyXmlToBinary(state, block);
    }
    void setStateInformation(const void* data, int size) override {
        const auto state = getXmlFromBinary(data, size);
        if (!state || !state->hasTagName("OSTF_GM")) return;
        ccMap.restore(*state);
        {
            const juce::ScopedLock lock(bankLock_);
            resetBanks();
            masterVolume_ = juce::jlimit(0, 16383, state->getIntAttribute("masterVolume", 16383));
            masterFine_ = juce::jlimit(0, 16383, state->getIntAttribute("masterFine", 8192));
            masterCoarse_ = juce::jlimit(0, 127, state->getIntAttribute("masterCoarse", 64));
            for (int i = 0; i < 16; ++i) {
                setProgram(i, juce::jlimit(0, 127, state->getIntAttribute("p" + juce::String(i))));
                for (int id = 0; id < controlCount; ++id) setControl(i, id, defaults[id]);
            }
            for (const auto* part : state->getChildIterator()) {
                const int channel = part->getIntAttribute("channel", -1);
                if (!part->hasTagName("part") || channel < 0 || channel >= 16) continue;
                auto value = [&](const char* name, int fallback) { return juce::jlimit(0, 127, part->getIntAttribute(name, fallback)); };
                active_[channel] = {value("bankMsb", channel == 9 ? 120 : 121), value("bankLsb", 0)};
                pending_[channel] = {value("nextMsb", active_[channel].msb), value("nextLsb", active_[channel].lsb)};
                rpn_[channel].coarse = value("coarse", 64);
                rpn_[channel].bendCents = value("bendCents", 0);
                for (int id = 0; id < controlCount; ++id)
                    setControl(channel, id, part->getIntAttribute("c" + juce::String(id), defaults[id]));
            }
        }
        const auto path = state->getStringAttribute("bank");
        if (juce::File::isAbsolutePath(path) && loadBank(juce::File(path))) return;
        {
            const juce::ScopedLock lock(bankLock_);
            if (bank_ && file_ == juce::File{}) {
                for (int ch = 0; ch < 16; ++ch) selectProgram(ch, program(ch));
                return;
            }
        }
        loadFactoryBank();
    }

    void processBlock(juce::AudioBuffer<float>& audio, juce::MidiBuffer& midi) override {
        ccMap.process(midi);
        audio.clear();
        const juce::ScopedTryLock lock(bankLock_);
        if (!lock.isLocked() || !bank_ || audio.getNumChannels() < 2) return;
        for (int channel = 0; channel < 16; ++channel) {
            const auto next = program(channel);
            if (next != current_[channel]) selectProgram(channel, next);
            applyControls(channel);
        }
        blockPeaks_.fill(0.f);
        int rendered = 0;
        for (const auto event : midi) {
            const auto end = juce::jlimit(rendered, audio.getNumSamples(), event.samplePosition);
            render(audio, rendered, end);
            rendered = end;
            applyMidi(event);
        }
        render(audio, rendered, audio.getNumSamples());
        unsigned sounding = 0;
        for (int i = 0; i < bank_->voiceNum; ++i) {
            const auto& voice = bank_->voices[i];
            if (voice.playingPreset >= 0 && juce::isPositiveAndBelow(voice.playingChannel, 16))
                sounding |= 1u << voice.playingChannel;
        }
        soundingMask_ = sounding;
        const float decay = std::exp(-5.f * audio.getNumSamples() / sampleRate_);
        for (int ch = 0; ch < 16; ++ch)
            peaks_[ch].store(std::max(blockPeaks_[ch], peakLevel(ch) * decay), std::memory_order_relaxed);
    }

private:
    struct BankAddress { int msb{}, lsb{}; };
    void resetBanks() {
        for (int i = 0; i < 16; ++i) pending_[i] = active_[i] = {i == 9 ? 120 : 121, 0};
        current_.fill(-1);
        rpn_.fill({});
    }

    int presetIndex(int channel, int program) const {
        const auto address = active_[channel];
        const bool drums = (channel == 9 || channel == 10) && address.msb == 120;
        int bank = drums ? 128 : address.lsb;
        if (!drums && file_ == juce::File{} && address.msb == 121 && address.lsb != 0) {
            // Match GM2 variations to their FluidR3 SF2 banks. Missing variations use the base timbre.
            bank = 0;
            if (address.lsb == 1) {
                switch (program) {
                    case 4: case 5: case 16: case 17: case 24: case 25: case 28: case 30: case 31:
                    case 38: case 39: case 40: case 115: case 116: case 117: case 118: bank = 8; break;
                }
            } else if (address.lsb == 2 && program == 25) bank = 16;
            else if (address.lsb == 2 && program == 80) bank = 8;
        }
        auto preset = tsf_get_presetindex(bank_.get(), bank, program);
        if (preset < 0) preset = tsf_get_presetindex(bank_.get(), drums ? 128 : 0, drums ? 0 : program);
        return preset;
    }

    void systemOn() {
        resetBanks();
        masterVolume_ = 16383;
        masterFine_ = 8192;
        masterCoarse_ = 64;
        for (int ch = 0; ch < 16; ++ch) {
            tsf_channel_sounds_off_all(bank_.get(), ch);
            tsf_channel_midi_control(bank_.get(), ch, 121, 0);
            tsf_channel_set_pitchwheel(bank_.get(), ch, 8192);
            for (int id = 0; id <= sustain; ++id) setControl(ch, id, defaults[id]);
            setProgram(ch, 0);
            selectProgram(ch, 0);
            applyControls(ch);
        }
    }

    void applyControls(int channel) {
        bool anySolo = false;
        for (int part = 0; part < 16; ++part) anySolo = anySolo || control(part, solo) != 0;
        const bool audible = control(channel, mute) == 0 && (!anySolo || control(channel, solo) != 0);
        const auto level = control(channel, volume) * control(channel, expression) / 16129.0f;
        tsf_channel_set_volume(bank_.get(), channel, audible ? level * level : 0.0f);
        tsf_channel_set_pan(bank_.get(), channel, control(channel, pan) / 127.0f);
        tsf_channel_set_tuning(bank_.get(), channel, control(channel, tuning) / 100.0f
                               + (rpn_[channel].coarse - 64) + (masterCoarse_ - 64) + (masterFine_ - 8192) / 8192.f);
        tsf_channel_set_pitchrange(bank_.get(), channel, control(channel, bendRange) + rpn_[channel].bendCents / 100.f);
        tsf_channel_set_sustain(bank_.get(), channel, control(channel, sustain));
    }

    void selectProgram(int channel, int program) {
        const auto preset = presetIndex(channel, program);
        current_[channel] = program;
        displayPreset_[channel] = preset;
        drumMode_[channel] = (channel == 9 || channel == 10) && active_[channel].msb == 120;
        valid_[channel] = preset >= 0;
        if (preset >= 0) tsf_channel_set_presetindex(bank_.get(), channel, preset);
    }

    void applyMidi(juce::MidiMessageMetadata event) {
        if (event.numBytes < 2) return;
        const int status = event.data[0];
        const int channel = status & 15;
        const int first = event.data[1];
        const int second = event.numBytes >= 3 ? event.data[2] : 0;
        auto* bank = bank_.get();
        if (status == 0xf0 && event.data[event.numBytes - 1] == 0xf7 && event.numBytes >= 6
            && (event.data[2] == 0x7f || event.data[2] == 0)) {
            if (event.numBytes == 6 && first == 0x7e && event.data[3] == 9
                && (event.data[4] == 1 || event.data[4] == 3)) systemOn();
            if (event.numBytes == 8 && first == 0x7f && event.data[3] == 4) {
                const int value = (event.data[5] & 127) | ((event.data[6] & 127) << 7);
                if (event.data[4] == 1) masterVolume_ = value;
                if (event.data[4] == 3 || event.data[4] == 4) {
                    if (event.data[4] == 3) masterFine_ = value;
                    else masterCoarse_ = value >> 7;
                    for (int i = 0; i < 16; ++i) applyControls(i);
                }
            }
            return;
        }
        switch (status & 0xf0) {
            case 0x80: tsf_channel_note_off(bank, channel, first); break;
            case 0x90:
                if (second == 0) tsf_channel_note_off(bank, channel, first);
                else if (valid_[channel]) {
                    activity_[channel] = juce::Time::getMillisecondCounter();
                    tsf_channel_note_on(bank, channel, first, second / 127.0f);
                }
                break;
            case 0xb0:
                switch (first) {
                    case 0: pending_[channel].msb = second; return;
                    case 32: pending_[channel].lsb = second; return;
                    case 101: rpn_[channel].msb = second; return;
                    case 100: rpn_[channel].lsb = second; return;
                    case 98: case 99: rpn_[channel].msb = rpn_[channel].lsb = 127; return;
                    case 6: case 38: {
                        auto& edit = rpn_[channel];
                        if (edit.msb != 0) return;
                        if (edit.lsb == 0) {
                            if (first == 6) setControl(channel, bendRange, second);
                            else edit.bendCents = std::min(99, second);
                        } else if (edit.lsb == 1) {
                            edit.fine = first == 6 ? (second << 7) | (edit.fine & 127) : (edit.fine & 16256) | second;
                            setControl(channel, tuning, juce::roundToInt((edit.fine - 8192) * 100.0 / 8192));
                        } else if (edit.lsb == 2 && first == 6) edit.coarse = second;
                        break;
                    }
                    case 7: setControl(channel, volume, second); break;
                    case 10: setControl(channel, pan, second); break;
                    case 11: setControl(channel, expression, second); break;
                    case 64: setControl(channel, sustain, second >= 64); break;
                    case 121:
                        setControl(channel, expression, defaults[expression]);
                        setControl(channel, sustain, 0);
                        rpn_[channel].msb = rpn_[channel].lsb = 127;
                        tsf_channel_set_pitchwheel(bank, channel, 8192);
                        tsf_channel_midi_control(bank, channel, first, second);
                        break;
                    default:
                        tsf_channel_midi_control(bank, channel, first, second);
                        return;
                }
                applyControls(channel);
                break;
            case 0xc0:
                active_[channel] = pending_[channel];
                // Older GM scores often send bank 0 to every part, including the standard drum channel.
                if (channel == 9 && active_[channel].msb == 0) active_[channel].msb = 120;
                setProgram(channel, first);
                selectProgram(channel, first);
                break;
            case 0xe0: tsf_channel_set_pitchwheel(bank, channel, first | (second << 7)); break;
            default: break;
        }
    }

    void render(juce::AudioBuffer<float>& audio, int start, int end) {
        const float master = masterVolume_ / 16383.f;
        while (start < end) {
            const auto count = std::min(512, end - start);
            unsigned used = 0;
            for (int i = 0; i < bank_->voiceNum; ++i) {
                auto& voice = bank_->voices[i];
                if (voice.playingPreset < 0 || !juce::isPositiveAndBelow(voice.playingChannel, 16)) continue;
                const int ch = voice.playingChannel;
                auto* stereo = partAudio_[ch].data();
                if (!(used & (1u << ch))) std::fill_n(stereo, count * 2, 0.f);
                used |= 1u << ch;
                tsf_voice_render(bank_.get(), &voice, stereo, count);
            }
            for (int ch = 0; ch < 16; ++ch) if (used & (1u << ch)) {
                const auto* stereo = partAudio_[ch].data();
                for (int side = 0; side < 2; ++side) {
                    auto* out = audio.getWritePointer(side, start);
                    for (int i = 0; i < count; ++i) {
                        const float sample = stereo[2 * i + side] * master;
                        blockPeaks_[ch] = std::max(blockPeaks_[ch], std::abs(sample));
                        out[i] += sample;
                    }
                }
            }
            start += count;
        }
    }

    mutable juce::CriticalSection bankLock_;
    Bank bank_ {nullptr, closeBank};
    juce::File file_;
    juce::CriticalSection metadataLock_;
    juce::StringArray presetNames_, kitNames_;
    std::array<std::atomic<int>,16> displayPreset_{};
    std::array<std::atomic<bool>,16> drumMode_{};
    std::atomic<unsigned> soundingMask_{0};
    juce::String bankName_;
    std::array<std::atomic<int>, 16> programs_ {};
    std::array<ostfstudio::EditorProgramParameter*, 16> editorPrograms_{};
    std::array<std::array<float, 1024>, 16> partAudio_{};
    std::array<float, 16> blockPeaks_{};
    std::array<std::atomic<float>, 16> peaks_{};
    std::array<std::array<std::atomic<int>, controlCount>, 16> controls_ {};
    std::array<std::atomic<juce::uint32>, 16> activity_ {};
    std::array<BankAddress, 16> active_{}, pending_{};
    struct RegisteredParameter { int msb = 127, lsb = 127, fine = 8192, coarse = 64, bendCents = 0; };
    std::array<RegisteredParameter, 16> rpn_{};
    int masterVolume_ = 16383, masterFine_ = 8192, masterCoarse_ = 64;
    std::array<int, 16> current_ {};
    std::array<bool, 16> valid_ {};
    std::array<float, 1024> scratch_ {};
    int sampleRate_ = 44100;
};

class SoundModuleEditor final : public ostfstudio::StudioPluginEditor, private juce::Timer {
public:
    explicit SoundModuleEditor(SoundModule& module) : StudioPluginEditor(module), module_(module), ccButton(module.ccMap) {
        for (auto* item : std::array<juce::Component*, 11>{&ccButton, &bank_, &load_, &factory_, &program_,
                &preset_, &part_, &heading_, &mixer_, &detail_, &channelPicker_})
            addAndMakeVisible(*item);
        heading_.setText(JucePlugin_Name, juce::dontSendNotification);
        heading_.setFont(juce::FontOptions(25.0f, juce::Font::bold));
        heading_.setColour(juce::Label::textColourId, juce::Colour(0xffc3f2e7));
        mixer_.setComponentID("gm-mixer");
        detail_.setComponentID("gm-detail");
        mixer_.onClick = [this] { showDetail(false); };
        detail_.onClick = [this] { showDetail(true); };
        channelPicker_.setTitle("MIDI channel to edit");
        channelPicker_.onChange = [this] { selectChannel(channelPicker_.getSelectedId() - 1); };
        program_.setComponentID("gm-part-program");
        program_.setTitle("GM program for the selected MIDI channel");
        program_.onChange = [this] { chooseProgram(selected_, program_); };
        for (int ch = 0; ch < 16; ++ch) {
            const auto number = juce::String(ch + 1);
            const auto title = "MIDI channel " + number;
            channelPicker_.addItem("Channel " + number, ch + 1);
            auto& row = rows_[ch];
            row.channel.setButtonText(number.paddedLeft('0', 2));
            row.channel.setTitle("Open details for " + title);
            row.channel.setComponentID("gm-channel-" + number);
            row.channel.onClick = [this, ch] { selectChannel(ch); showDetail(true); };
            row.program.setTitle(title + " program");
            row.program.setComponentID("gm-program-" + number);
            row.program.onChange = [this, ch] { chooseProgram(ch, rows_[ch].program); };
            addAndMakeVisible(row.channel);
            addAndMakeVisible(row.program);
            for (int id = 0; id < 3; ++id) {
                auto& slider = row.sliders[id];
                setupSlider(slider, SoundModule::minimum[id], SoundModule::maximum[id], SoundModule::defaults[id], false);
                slider.setTitle(title + " " + controlNames[id]);
                slider.setComponentID("gm-control-" + number + "-" + juce::String(id));
                slider.onValueChange = [this, ch, id] { module_.editControl(ch, id, int(rows_[ch].sliders[id].getValue())); };
                addAndMakeVisible(slider);
            }
            for (int i = 0; i < 2; ++i) {
                auto& toggle = row.toggles[i];
                toggle.setTitle(title + " " + controlNames[SoundModule::mute + i]);
                toggle.setClickingTogglesState(true);
                toggle.setButtonText(i == 0 ? "M" : "S");
                toggle.onClick = [this, ch, i] { module_.editControl(ch, SoundModule::mute + i, rows_[ch].toggles[i].getToggleState()); };
                addAndMakeVisible(toggle);
            }
        }
        for (int id = 0; id < SoundModule::controlCount; ++id) {
            auto& control = controls_[id];
            setupLabel(control.label, controlNames[id]);
            if (id < SoundModule::sustain) {
                setupSlider(control.slider, SoundModule::minimum[id], SoundModule::maximum[id], SoundModule::defaults[id], true);
                control.slider.setTitle(controlNames[id]);
                if (id == SoundModule::tuning) control.slider.setTextValueSuffix(" cents");
                if (id == SoundModule::bendRange) control.slider.setTextValueSuffix(" st");
                control.slider.onValueChange = [this, id] { module_.editControl(selected_, id, int(controls_[id].slider.getValue())); };
                addAndMakeVisible(control.label);
                addAndMakeVisible(control.slider);
            } else {
                control.toggle.setButtonText(controlNames[id]);
                control.toggle.onClick = [this, id] { module_.editControl(selected_, id, controls_[id].toggle.getToggleState()); };
                addAndMakeVisible(control.toggle);
            }
        }

        constexpr int minima[]{0, 0, -64, 0, 0, -64, -8192};
        constexpr int maxima[]{127, 127, 63, 99, 16383, 63, 8191};
        constexpr int defaults[]{121, 0, 0, 0, 16383, 0, 0};
        for (int id = 0; id < SoundModule::detailCount; ++id) {
            auto& item = advanced_[id];
            setupLabel(item.label, detailNames[id]);
            setupSlider(item.slider, minima[id], maxima[id], defaults[id], true);
            item.slider.setTitle(detailNames[id]);
            item.slider.setComponentID("gm-advanced-" + juce::String(id));
            item.slider.onValueChange = [this, id] {
                module_.editDetail(selected_, static_cast<SoundModule::Detail>(id), int(advanced_[id].slider.getValue()));
            };
            addAndMakeVisible(item.label);
            addAndMakeVisible(item.slider);
        }
        auto& level = advanced_[SoundModule::masterLevel].slider;
        level.textFromValueFunction = [](double raw) { return juce::String(raw * 100.0 / 16383.0, 1) + " %"; };
        level.valueFromTextFunction = [](const juce::String& text) { return text.getDoubleValue() * 16383.0 / 100.0; };
        auto& fine = advanced_[SoundModule::masterFine].slider;
        fine.textFromValueFunction = [](double raw) { return juce::String(raw * 100.0 / 8192.0, 1) + " cents"; };
        fine.valueFromTextFunction = [](const juce::String& text) { return text.getDoubleValue() * 8192.0 / 100.0; };
        level.updateText();
        fine.updateText();
        load_.onClick = [this] { chooseBank(); };
        factory_.onClick = [this] {
            if (module_.loadFactoryBank()) module_.stateEdited();
            refreshBank();
        };
        setResizable(true, true);
        setResizeLimits(830, 690, 1500, 1050);
        setSize(1000, 744);
        refreshBank();
        showDetail(false);
        startTimerHz(12);
    }

    ~SoundModuleEditor() override { stopTimer(); }

    void paint(juce::Graphics& g) override {
        using namespace ostfstudio::rack;
        metal(g, getLocalBounds().toFloat(), juce::Colour(0xff293841), juce::Colour(0xff111a21));
        for (float x : {8.f, float(getWidth() - 8)})
            for (float y : {8.f, float(getHeight() - 8)}) screw(g, x, y);
        const auto accent = juce::Colour(0xff69dfb4);
        glass(g, meters_.toFloat(), accent);
        for (int ch = 0; ch < 16; ++ch) {
            auto strip = meters_.withLeft(meters_.getX() + ch * meters_.getWidth() / 16)
                                .withRight(meters_.getX() + (ch + 1) * meters_.getWidth() / 16).reduced(5, 4);
            g.setFont(12.f);
            g.setColour(ch == selected_ ? juce::Colour(0xfff2c480) : juce::Colour(0xff9bb9ba));
            g.drawText(juce::String(ch + 1).paddedLeft('0', 2), strip.removeFromBottom(17), juce::Justification::centred);
            const float db = juce::Decibels::gainToDecibels(module_.peakLevel(ch), -54.f);
            for (int i = 0; i < 10; ++i) {
                g.setColour(juce::Colour(db > -54.f + i * 5.4f ? (i >= 8 ? 0xffffbd62 : 0xff69dfb4) : 0xff22383b));
                g.fillRect(strip.getX(), strip.getBottom() - (i + 1) * 4, strip.getWidth(), 3);
            }
        }
        if (detailVisible_) {
            for (const auto& panel : panels_) {
                glass(g, panel.bounds.toFloat(), accent);
                caption(g, panel.name, panel.bounds.reduced(13, 3).removeFromTop(24));
            }
        } else {
            glass(g, table_.toFloat(), accent);
            const auto widths = columnWidths(table_.getWidth() - 12);
            constexpr const char* captions[]{"PART", "PROGRAM", "VOLUME", "PAN", "EXPRESSION", "MUTE", "SOLO"};
            auto headers = table_.reduced(6, 0).removeFromTop(26);
            for (int i = 0; i < 7; ++i) caption(g, captions[i], headers.removeFromLeft(widths[i]).reduced(4, 0));
            for (int i = 0; i < 16; ++i) {
                g.setColour(juce::Colour(i % 2 == 0 ? 0xff202e36 : 0xff17232c));
                g.fillRoundedRectangle(rowBounds_[i].toFloat(), 3.f);
                if (module_.hasActivity(i)) {
                    g.setColour(accent);
                    g.fillRect(rowBounds_[i].reduced(0, 4).removeFromLeft(2));
                }
            }
        }
    }

    void resized() override {
        auto area = getLocalBounds().reduced(16);
        auto top = area.removeFromTop(34);
        ccButton.setBounds(top.removeFromRight(76).reduced(2));
        load_.setBounds(top.removeFromRight(114).reduced(2));
        factory_.setBounds(top.removeFromRight(108).reduced(2));
        heading_.setBounds(top);
        bank_.setBounds(area.removeFromTop(21));
        meters_ = area.removeFromTop(69);
        area.removeFromTop(6);
        auto nav = area.removeFromTop(32);
        mixer_.setBounds(nav.removeFromLeft(105).reduced(2));
        detail_.setBounds(nav.removeFromLeft(115).reduced(2));
        channelPicker_.setBounds(nav.removeFromRight(126).reduced(2));
        part_.setBounds(nav.reduced(8, 0));
        area.removeFromTop(6);

        if (detailVisible_) {
            auto programLine = area.removeFromTop(32);
            program_.setBounds(programLine.removeFromLeft(340).reduced(2));
            preset_.setBounds(programLine.reduced(8, 0));
            area.removeFromTop(8);
            const auto rowHeight = (area.getHeight() - 14) / 3;
            for (auto& panel : panels_) {
                panel.bounds = area.removeFromTop(rowHeight);
                area.removeFromTop(7);
            }
            auto mix = controlsArea(panels_[0].bounds);
            auto switches = mix.removeFromRight(128);
            for (int id = SoundModule::sustain; id < SoundModule::controlCount; ++id)
                controls_[id].toggle.setBounds(switches.removeFromTop(switches.getHeight() / (SoundModule::controlCount - id)));
            for (int id = 0; id < 3; ++id)
                layoutKnob(controls_[id], mix.removeFromLeft(mix.getWidth() / (3 - id)));
            auto voice = controlsArea(panels_[1].bounds);
            for (int id = 3; id < SoundModule::sustain; ++id)
                layoutKnob(controls_[id], voice.removeFromLeft(voice.getWidth() / (SoundModule::sustain - id + SoundModule::masterLevel)));
            for (int id = SoundModule::bankMsb; id < SoundModule::masterLevel; ++id)
                layoutKnob(advanced_[id], voice.removeFromLeft(voice.getWidth() / (SoundModule::masterLevel - id)));
            auto master = controlsArea(panels_[2].bounds);
            for (int id = SoundModule::masterLevel; id < SoundModule::detailCount; ++id)
                layoutKnob(advanced_[id], master.removeFromLeft(master.getWidth() / (SoundModule::detailCount - id)));
        } else {
            table_ = area;
            area.reduce(6, 0);
            area.removeFromTop(26);
            area.removeFromBottom(6);
            const auto widths = columnWidths(area.getWidth());
            for (int i = 0; i < 16; ++i) {
                auto line = area.removeFromTop(area.getHeight() / (16 - i));
                rowBounds_[i] = line.reduced(0, 1);
                auto& row = rows_[i];
                row.channel.setBounds(line.removeFromLeft(widths[0]).reduced(4, 3));
                row.program.setBounds(line.removeFromLeft(widths[1]).reduced(4, 3));
                for (int id = 0; id < 3; ++id)
                    row.sliders[id].setBounds(line.removeFromLeft(widths[id + 2]).reduced(5, 3));
                for (int id = 0; id < 2; ++id)
                    row.toggles[id].setBounds(line.removeFromLeft(widths[id + 5]).reduced(7, 3));
            }
        }
    }

private:
    struct PartControl { juce::Label label; juce::Slider slider; juce::ToggleButton toggle; };
    struct MixerRow {
        juce::TextButton channel;
        juce::ComboBox program;
        std::array<juce::Slider, 3> sliders;
        std::array<juce::TextButton, 2> toggles;
        std::optional<bool> drums;
    };
    struct Panel { const char* name; juce::Rectangle<int> bounds; };
    static constexpr const char* controlNames[]{"Volume", "Pan", "Expression", "Fine tuning", "Bend range", "Sustain", "Mute", "Solo"};
    static constexpr const char* detailNames[]{"Bank MSB", "Bank LSB", "Transpose (st)", "Bend cents", "Master level", "Master transpose (st)", "Master fine tuning"};

    static void setupSlider(juce::Slider& slider, int low, int high, int reset, bool rotary) {
        slider.setRange(low, high, 1);
        slider.setSliderStyle(rotary ? juce::Slider::RotaryHorizontalVerticalDrag : juce::Slider::LinearHorizontal);
        slider.setTextBoxStyle(rotary ? juce::Slider::TextBoxBelow : juce::Slider::TextBoxRight, false, rotary ? 73 : 35, 17);
        slider.setDoubleClickReturnValue(true, reset);
    }

    static void setupLabel(juce::Label& label, const char* text) {
        label.setText(text, juce::dontSendNotification);
        label.setJustificationType(juce::Justification::centred);
    }

    static void caption(juce::Graphics& g, const char* text, juce::Rectangle<int> bounds) {
        g.setFont(juce::FontOptions(12.f, juce::Font::bold));
        g.setColour(juce::Colour(0xffa5cbc9));
        g.drawText(text, bounds, juce::Justification::centredLeft);
    }

    static std::array<int, 7> columnWidths(int width) {
        const int program = width * 29 / 100;
        const int control = (width - program - 156) / 3;
        return {56, program, control, control, width - program - 156 - 2 * control, 50, 50};
    }

    static juce::Rectangle<int> controlsArea(juce::Rectangle<int> area) {
        area.removeFromTop(27);
        return area.reduced(10, 3);
    }

    static void layoutKnob(PartControl& control, juce::Rectangle<int> area) {
        control.label.setBounds(area.removeFromTop(20));
        control.slider.setBounds(area.withSizeKeepingCentre(juce::jmin(105, area.getWidth()), area.getHeight()));
    }

    void selectChannel(int channel) {
        if (!juce::isPositiveAndBelow(channel, 16)) return;
        selected_ = channel;
        advanced_[SoundModule::bankMsb].slider.setDoubleClickReturnValue(true, selected_ == 9 ? 120 : 121);
        detailDrums_.reset();
        timerCallback();
    }

    void showDetail(bool visible) {
        detailVisible_ = visible;
        mixer_.setToggleState(!visible, juce::dontSendNotification);
        detail_.setToggleState(visible, juce::dontSendNotification);
        channelPicker_.setVisible(visible);
        program_.setVisible(visible);
        preset_.setVisible(visible);
        for (auto& row : rows_) {
            row.channel.setVisible(!visible);
            row.program.setVisible(!visible);
            for (auto& slider : row.sliders) slider.setVisible(!visible);
            for (auto& toggle : row.toggles) toggle.setVisible(!visible);
        }
        for (int id = 0; id < SoundModule::controlCount; ++id) {
            controls_[id].label.setVisible(visible && id < SoundModule::sustain);
            controls_[id].slider.setVisible(visible && id < SoundModule::sustain);
            controls_[id].toggle.setVisible(visible && id >= SoundModule::sustain);
        }
        for (auto& item : advanced_) {
            item.label.setVisible(visible);
            item.slider.setVisible(visible);
        }
        resized();
        timerCallback();
    }

    void chooseProgram(int channel, juce::ComboBox& combo) {
        if (combo.getSelectedId() > 0) module_.chooseProgram(channel, combo.getSelectedId() - 1);
    }

    void syncProgram(int channel, juce::ComboBox& combo, std::optional<bool>& wasDrums) {
        const bool drums = module_.isDrum(channel);
        if (wasDrums != drums) {
            wasDrums = drums;
            combo.clear(juce::dontSendNotification);
            for (int i = 0; i < 128; ++i) {
                const auto name = drums ? module_.drumKitName(i) : juce::String(juce::MidiMessage::getGMInstrumentName(i));
                if (name.isNotEmpty()) combo.addItem(juce::String(i + 1).paddedLeft('0', 3) + "  " + name, i + 1);
            }
        }
        const int program = module_.program(channel);
        combo.setSelectedId(program + 1, juce::dontSendNotification);
        if (combo.getSelectedId() == 0)
            combo.setText(juce::String(program + 1).paddedLeft('0', 3) + "  " + module_.presetName(channel), juce::dontSendNotification);
        combo.setTooltip(module_.presetName(channel));
    }

    void refreshBank() {
        currentBank_ = module_.bankName();
        for (auto& row : rows_) row.drums.reset();
        detailDrums_.reset();
        timerCallback();
    }

    void chooseBank() {
        chooser_ = std::make_unique<juce::FileChooser>("Open GM SoundFont", juce::File{}, "*.sf2");
        chooser_->launchAsync(juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
            [safe = juce::Component::SafePointer<SoundModuleEditor>(this)](const juce::FileChooser& picker) {
                if (!safe || picker.getResult() == juce::File{}) return;
                if (!safe->module_.loadBank(picker.getResult()))
                    juce::AlertWindow::showMessageBoxAsync(juce::MessageBoxIconType::WarningIcon, "SoundFont", "Could not load SoundFont.");
                else safe->module_.stateEdited();
                safe->refreshBank();
            });
    }

    static void syncSlider(juce::Slider& slider, int value) {
        if (!slider.isMouseButtonDown() && !slider.hasKeyboardFocus(true))
            slider.setValue(value, juce::dontSendNotification);
    }

    void timerCallback() override {
        const auto bankName = module_.bankName();
        if (bankName != currentBank_) {
            currentBank_ = bankName;
            for (auto& row : rows_) row.drums.reset();
            detailDrums_.reset();
        }
        juce::StringArray sounding;
        for (int ch = 0; ch < 16; ++ch)
            if (module_.hasActivity(ch)) sounding.add(juce::String(ch + 1));
        bank_.setText(bankName + "     Playing Ch: " + (sounding.isEmpty() ? "-" : sounding.joinIntoString(", ")), juce::dontSendNotification);
        part_.setText("EDIT CH " + juce::String(selected_ + 1) + (module_.isDrum(selected_) ? " / PERCUSSION" : ""), juce::dontSendNotification);
        if (detailVisible_) {
            channelPicker_.setSelectedId(selected_ + 1, juce::dontSendNotification);
            syncProgram(selected_, program_, detailDrums_);
            const auto preset = module_.presetName(selected_);
            preset_.setText(preset.isNotEmpty() ? "Bank patch: " + preset : "Patch unavailable", juce::dontSendNotification);
            for (int id = 0; id < SoundModule::sustain; ++id)
                syncSlider(controls_[id].slider, module_.control(selected_, id));
            for (int id = SoundModule::sustain; id < SoundModule::controlCount; ++id)
                controls_[id].toggle.setToggleState(module_.control(selected_, id) != 0, juce::dontSendNotification);
            if (const auto values = module_.detailValues(selected_))
                for (int id = 0; id < SoundModule::detailCount; ++id) syncSlider(advanced_[id].slider, (*values)[id]);
        } else {
            for (int ch = 0; ch < 16; ++ch) {
                auto& row = rows_[ch];
                row.channel.setToggleState(ch == selected_, juce::dontSendNotification);
                syncProgram(ch, row.program, row.drums);
                for (int id = 0; id < 3; ++id) syncSlider(row.sliders[id], module_.control(ch, id));
                for (int id = 0; id < 2; ++id)
                    row.toggles[id].setToggleState(module_.control(ch, SoundModule::mute + id) != 0, juce::dontSendNotification);
            }
        }
        repaint();
    }

    SoundModule& module_;
    ostfstudio::PluginCcButton ccButton;
    std::array<MixerRow, 16> rows_;
    std::array<PartControl, SoundModule::controlCount> controls_;
    std::array<PartControl, SoundModule::detailCount> advanced_;
    std::array<juce::Rectangle<int>, 16> rowBounds_;
    std::array<Panel, 3> panels_{{{"PART MIX", {}}, {"BANK / PITCH", {}}, {"SYSTEM / ALL PARTS", {}}}};
    juce::Label heading_, bank_, part_, preset_;
    juce::ComboBox program_, channelPicker_;
    juce::TextButton load_{"Load SoundFont"}, factory_{"Factory bank"}, mixer_{"16-Part Mixer"}, detail_{"Part Detail"};
    std::unique_ptr<juce::FileChooser> chooser_;
    juce::Rectangle<int> meters_, table_;
    juce::String currentBank_;
    std::optional<bool> detailDrums_;
    bool detailVisible_ = false;
    int selected_ = 0;
};

juce::AudioProcessorEditor* SoundModule::createEditor() { return new SoundModuleEditor(*this); }
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new SoundModule(); }
