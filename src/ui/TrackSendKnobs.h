#pragma once
#include "ui/MixerPanel.h"

// Arrangement sends share the one-based numbering on the mixer return strips.
class TrackSendKnobs : public juce::Viewport {
public:
    TrackSendKnobs() {
        setViewedComponent(&row, false);
        setScrollBarsShown(false, true);
        setScrollBarThickness(6);
        setScrollOnDragMode(ScrollOnDragMode::never);
    }
    ~TrackSendKnobs() override { setViewedComponent(nullptr, false); }

    void sync(MixerPanel& mixer, size_t track, const juce::String& trackName) {
        const size_t count = mixer.returnCount();
        const bool countChanged = count != controls.size();
        controls.resize(count);
        for (size_t i = 0; i < count; ++i) {
            auto& control = controls[i];
            if (!control) {
                control = std::make_unique<Control>();
                row.addAndMakeVisible(*control);
                control->knob.onValueChange = [this, i, slider = &control->knob] {
                    if (!slider->isEnabled()) return;
                    if (onChange) onChange(i, static_cast<float>(slider->getValue() / 100.0));
                };
            }
            const auto name = mixer.outputName(ostfstudio::returnOutput(i));
            const auto title = trackName + " / " + TRANS("Send: ") + name;
            control->label.setText(juce::String(int(i + 1)), juce::dontSendNotification);
            if (control->knob.getTitle() != title) {
                control->knob.setTitle(title);
                control->knob.setTooltip(title);
            }
            control->knob.setValue(100.0 * mixer.channel(track).returnSends[i], juce::dontSendNotification);
        }
        if (countChanged) resized();
    }
    std::function<void(size_t, float)> onChange;

    void resized() override {
        juce::Viewport::resized();
        const int count = std::max(1, static_cast<int>(controls.size()));
        const int slotWidth = std::clamp(getWidth() / count, 36, 54);
        const int width = slotWidth * count;
        const int height = std::max(0, getHeight() - (width > getWidth() ? getScrollBarThickness() : 0));
        row.setSize(width, height);
        for (size_t i = 0; i < controls.size(); ++i)
            controls[i]->setBounds(int(i) * slotWidth, 0, slotWidth, height);
    }

private:
    struct Control : juce::Component {
        Control() {
            knob.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
            knob.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
            knob.getProperties().set("consoleHardware", true);
            knob.setRange(0, 100, 1);
            knob.setTextValueSuffix("%");
            knob.setDoubleClickReturnValue(true, 0);
            label.setFont(juce::FontOptions(13.f, juce::Font::bold));
            label.setComponentID("sendNumber");
            label.setBorderSize({});
            label.setInterceptsMouseClicks(false, false);
            addAndMakeVisible(knob);
            addAndMakeVisible(label);
        }
        void resized() override {
            auto area = getLocalBounds().reduced(1, 0);
            const int diameter = std::min({area.getHeight(), area.getWidth() - 12, 32});
            knob.setBounds(area.removeFromLeft(diameter).withSizeKeepingCentre(diameter, diameter));
            label.setBounds(area);
        }
        juce::Slider knob;
        juce::Label label;
    };
    juce::Component row;
    std::vector<std::unique_ptr<Control>> controls;
};
