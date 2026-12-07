#pragma once
#include <array>
#include <juce_audio_devices/juce_audio_devices.h>
#include <juce_gui_basics/juce_gui_basics.h>

class ControllerSurface final : public juce::Component, private juce::Timer {
public:
    ControllerSurface() {
        addAndMakeVisible(status);
        addAndMakeVisible(previous_);
        addAndMakeVisible(next_);
        addAndMakeVisible(bank_);
        previous_.onClick = [this] { if (bankChanged) bankChanged(-1); };
        next_.onClick = [this] { if (bankChanged) bankChanged(1); };
        for (size_t index = 0; index < units_.size(); ++index) {
            auto& unit = units_[index];
            unit.heading.setText(index == 0 ? "Mackie Control" : "Mackie Control XT", juce::dontSendNotification);
            unit.heading.setFont(juce::FontOptions(15.f, juce::Font::bold));
            unit.inputLabel.setText(TRANS("MIDI input"), juce::dontSendNotification);
            unit.outputLabel.setText(TRANS("Feedback output"), juce::dontSendNotification);
            for (auto* control : std::array<juce::Component*, 5>{&unit.heading, &unit.inputLabel, &unit.input, &unit.outputLabel, &unit.output})
                addAndMakeVisible(*control);
            unit.input.setTitle(unit.heading.getText() + " / " + TRANS("MIDI input"));
            unit.output.setTitle(unit.heading.getText() + " / " + TRANS("Feedback output"));
            unit.input.onChange = [this, index] {
                const auto item = units_[index].input.getSelectedId() - 2;
                if (selected) selected(index, juce::isPositiveAndBelow(item, inputs_.size()) ? inputs_[item] : juce::MidiDeviceInfo{});
            };
            unit.output.onChange = [this, index] {
                const auto item = units_[index].output.getSelectedId() - 2;
                if (selectOutput) selectOutput(index, juce::isPositiveAndBelow(item, outputs_.size()) ? outputs_[item].identifier : juce::String{});
            };
        }
        startTimerHz(15);
    }
    void showBank(int bank, int width, int count) {
        bank_.setText(count > 0 ? TRANS("Tracks") + " " + juce::String(bank + 1)
            + "-" + juce::String(std::min(bank + width, count)) : juce::String{}, juce::dontSendNotification);
        previous_.setEnabled(bank > 0);
        next_.setEnabled(bank + width < count);
    }
    void refreshPorts(const std::array<juce::String, 2>& inputs, const std::array<juce::String, 2>& outputs) {
        inputs_ = juce::MidiInput::getAvailableDevices();
        outputs_ = juce::MidiOutput::getAvailableDevices();
        const auto populate = [](auto& box, const auto& ports, const auto& id, const auto& other) {
            box.clear(juce::dontSendNotification);
            box.addItem(TRANS("Disconnected"), 1);
            int selection = 1;
            for (int i = 0; i < ports.size(); ++i) {
                box.addItem(ports[i].name, i + 2);
                box.setItemEnabled(i + 2, ports[i].identifier != other);
                if (ports[i].identifier == id) selection = i + 2;
            }
            box.setSelectedId(selection, juce::dontSendNotification);
        };
        for (size_t i = 0; i < units_.size(); ++i) {
            populate(units_[i].input, inputs_, inputs[i], inputs[1 - i]);
            populate(units_[i].output, outputs_, outputs[i], outputs[1 - i]);
        }
    }
    void resized() override {
        auto area = getLocalBounds().reduced(12);
        for (auto& unit : units_) {
            unit.heading.setBounds(area.removeFromTop(24));
            auto input = area.removeFromTop(28);
            unit.inputLabel.setBounds(input.removeFromLeft(130));
            unit.input.setBounds(input);
            area.removeFromTop(4);
            auto output = area.removeFromTop(28);
            unit.outputLabel.setBounds(output.removeFromLeft(130));
            unit.output.setBounds(output);
            area.removeFromTop(8);
        }
        auto controls = area.removeFromTop(27);
        next_.setBounds(controls.removeFromRight(110).reduced(2, 0));
        previous_.setBounds(controls.removeFromRight(110).reduced(2, 0));
        bank_.setBounds(controls);
        status.setBounds(area);
    }
    std::function<void(size_t, juce::MidiDeviceInfo)> selected;
    std::function<void(size_t, juce::String)> selectOutput;
    std::function<void()> feedback;
    std::function<void(int)> bankChanged;
    juce::Label status;
private:
    void timerCallback() override { if (feedback) feedback(); }
    struct Unit { juce::Label heading, inputLabel, outputLabel; juce::ComboBox input, output; };
    std::array<Unit, 2> units_;
    juce::TextButton previous_{TRANS("Previous bank")}, next_{TRANS("Next bank")};
    juce::Label bank_;
    juce::Array<juce::MidiDeviceInfo> inputs_, outputs_;
};
