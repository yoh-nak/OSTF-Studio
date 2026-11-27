#include <juce_audio_processors/juce_audio_processors.h>
#include "../src/plugins/effects/CompressorListen.h"
#include "../src/plugins/StudioPluginEditor.h"
#include "../src/plugins/instruments/StudioInstrument.h"
#include <cmath>
#include <iostream>

juce::AudioProcessor* makeStudioEffect(const char*, const char*);

static double luminance(juce::Colour colour) {
    const auto linear = [](double channel) {
        return channel <= .04045 ? channel / 12.92 : std::pow((channel + .055) / 1.055, 2.4);
    };
    return .2126 * linear(colour.getFloatRed()) + .7152 * linear(colour.getFloatGreen())
         + .0722 * linear(colour.getFloatBlue());
}

static bool checkHardwarePanel(juce::AudioProcessor& processor, int expectedControls,
                               const juce::File& imageDirectory) {
    std::unique_ptr<juce::AudioProcessorEditor> editor(processor.createEditorIfNeeded());
    if (!editor || !editor->isResizable() || !editor->getConstrainer()) return false;
    const auto normal = editor->getLocalBounds();
    if (imageDirectory.isDirectory()) {
        juce::MemoryOutputStream image;
        const auto file = imageDirectory.getChildFile(processor.getName().toLowerCase().replace(" ", "-") + ".png");
        if (!juce::PNGImageFormat().writeImageToStream(editor->createComponentSnapshot(normal), image)
            || !file.replaceWithData(image.getData(), image.getDataSize())) return false;
    }
    auto& limits = *editor->getConstrainer();
    for (const auto size : {juce::Point<int>(limits.getMinimumWidth(), limits.getMinimumHeight()),
                            juce::Point<int>(limits.getMaximumWidth(), limits.getMaximumHeight())}) {
        editor->setSize(size.x,size.y);
        int count = 0;
        bool cc = false;
        for (auto* child : editor->getChildren()) {
            if (!child->isVisible()) continue;
            if (child->getBounds().isEmpty() || !editor->getLocalBounds().contains(child->getBounds())) return false;
            if (auto* button = dynamic_cast<juce::TextButton*>(child))
                cc |= button->getButtonText() == "MIDI CC";
            if (auto* slider = dynamic_cast<juce::Slider*>(child)) {
                if (count >= expectedControls) return false;
                auto* param = dynamic_cast<juce::RangedAudioParameter*>(processor.getParameters()[count++]);
                if (!param || !slider->isTextBoxEditable() || slider->getWidth()<slider->getTextBoxWidth()) return false;
                param->setValueNotifyingHost(.31f);
                if (std::abs(slider->getValue()-param->convertFrom0to1(.31f))>.005f) return false;
                slider->setValue(param->convertFrom0to1(.77f),juce::sendNotificationSync);
                if (std::abs(param->getValue()-.77f)>.0001f) return false;
            }
        }
        if (!cc || count!=expectedControls) return false;
    }
    if (expectedControls == 2) {
        auto* display = editor->findChildWithID("synthesis-display");
        if (!display) return false;
        const auto before = display->createComponentSnapshot(display->getLocalBounds());
        processor.getParameters()[0]->setValueNotifyingHost(.02f);
        const auto after = display->createComponentSnapshot(display->getLocalBounds());
        int changed=0;
        for (int y=0;y<before.getHeight();y+=3)
            for (int x=0;x<before.getWidth();x+=3)
                if (before.getPixelAt(x,y)!=after.getPixelAt(x,y)) ++changed;
        if (changed < 12) return false;
        for (auto* child : editor->getChildren()) if (auto* presets=dynamic_cast<juce::ComboBox*>(child)) {
            presets->setSelectedId(3,juce::sendNotificationSync);
            return processor.getCurrentProgram()==2;
        }
        return false;
    }
    return true;
}

int main(int argc, char** argv) {
    ostfstudio::CompressorListen meter;
    for (float magnitude : {0.f, .1f, .5f}) {
        meter.state.store(meter.requested);
        meter.beginBlock(1000);
        for (int i = 0; i < 3000; ++i) meter.measure(magnitude);
        if (magnitude == 0 ? meter.state.load() != meter.noSignal :
            meter.state.load() != meter.ready || std::abs(meter.threshold(4) - (magnitude == .1f ? -24.f : -10.f)) > .01f) return 8;
    }
    juce::ScopedJuceInitialiser_GUI gui;
    using namespace ostfstudio::console;
    if (themeForKey("unknown")!=Theme::studioBlue) return 9;
    for (const auto& finish : finishes) {
        if (&finishFor(themeForKey(finish.key))!=&finish) return 9;
        LookAndFeel style(finish);
        const auto contrast = [&](int foreground, int background) {
            auto a=luminance(style.findColour(foreground)), b=luminance(style.findColour(background));
            return (std::max(a,b)+.05)/(std::min(a,b)+.05);
        };
        if (contrast(juce::ComboBox::textColourId,juce::ComboBox::backgroundColourId)<4.5
            || contrast(juce::PopupMenu::textColourId,juce::PopupMenu::backgroundColourId)<4.5
            || contrast(juce::PopupMenu::highlightedTextColourId,juce::PopupMenu::highlightedBackgroundColourId)<4.5) return 10;
    }
    const juce::PropertiesFile settings(ostfstudio::viewSettingsOptions());
    const auto& finish=finishFor(themeForKey(settings.getValue("workspaceTheme")));
    for (const auto* type : {"Reverb", "Chorus", "EQ", "Compressor", "Limiter", "Phaser", "Flanger", "Distortion", "Amp"}) {
        const auto title = juce::String("OSTF ") + type;
        std::unique_ptr<juce::AudioProcessor> processor(makeStudioEffect(type, title.toRawUTF8()));
        std::unique_ptr<juce::AudioProcessorEditor> editor(processor->createEditorIfNeeded());
        if (!editor) return 1;
        const auto& style=editor->getLookAndFeel();
        if (style.findColour(LookAndFeel::accentColourId)!=juce::Colour(finish.accent)
            || style.findColour(juce::TextButton::buttonColourId)!=juce::Colour(finish.panel)) return 9;
        int index = 0;
        for (auto* child : editor->getChildren()) {
            auto* slider = dynamic_cast<juce::Slider*>(child);
            if (!slider) continue;
            auto* param = dynamic_cast<juce::RangedAudioParameter*>(processor->getParameters()[index++]);
            if (!param || slider->getName() != param->getName(64) || !slider->isTextBoxEditable()) return 2;
            const bool fader = slider->getName() == "Wet %" || slider->getName() == "Ceiling dB" || slider->getName() == "Threshold dB";
            if (slider->getSliderStyle() != (fader ? juce::Slider::LinearVertical : juce::Slider::RotaryHorizontalVerticalDrag)) return 3;
            param->setValueNotifyingHost(.33f);
            if (std::abs(slider->getValue() - param->convertFrom0to1(.33f)) > .01f) return 4;
            const auto target = param->convertFrom0to1(.72f);
            slider->setValue(target, juce::sendNotificationSync);
            if (std::abs(param->getValue() - param->convertTo0to1(target)) > .00001f
                || !slider->isDoubleClickReturnEnabled()
                || std::abs(slider->getDoubleClickReturnValue() - param->convertFrom0to1(param->getDefaultValue())) > .0001f) {
                std::cerr << title << " / " << slider->getName() << ": parameter or reset value mismatch\n";
                return 5;
            }
            param->setValueNotifyingHost(param->getDefaultValue());
        }
        if (index != 3) return 6;
        if (argc == 2 && juce::String(type) == "Chorus") {
            juce::FileOutputStream stream(juce::File::getCurrentWorkingDirectory().getChildFile(argv[1]));
            if (!stream.openedOk() || !stream.setPosition(0) || stream.truncate().failed()
                || !juce::PNGImageFormat().writeImageToStream(editor->createComponentSnapshot(editor->getLocalBounds(), true, 1.5f), stream))
                return 7;
        }
    }
    const juce::File imageDir = argc==3 && juce::String(argv[1])=="--hardware-images"
        ? juce::File::getCurrentWorkingDirectory().getChildFile(argv[2]) : juce::File{};
    for (auto [key, name] : {std::pair{"ElectricRig","Electric Guitar Rig"}, {"AcousticRig","Acoustic Guitar Rig"},
                             {"BassRig","Bass Rig"}}) {
        std::unique_ptr<juce::AudioProcessor> rig(makeStudioEffect(key,name));
        if (!checkHardwarePanel(*rig,5,imageDir)) { std::cerr << name << " panel failed\n"; return 11; }
    }
    using ostfstudio::Engine;
    for (auto [engine, name] : {std::pair{Engine::FM,"FM Synth"}, {Engine::Analog,"Analog Synth"},
                                {Engine::Wavetable,"Wavetable Synth"}}) {
        std::unique_ptr<juce::AudioProcessor> synth(ostfstudio::makeStudioInstrument(engine,name));
        if (!checkHardwarePanel(*synth,2,imageDir)) { std::cerr << name << " panel failed\n"; return 12; }
    }
    std::cout << "Rack, rig and synth editors passed layout and control checks.\n";
}
