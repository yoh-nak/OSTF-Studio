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
    if (editor->findChildWithID("drum-voice-36")) {
        processor.setPlayConfigDetails(0,2,48000,512);
        processor.prepareToPlay(48000,512);
        juce::AudioBuffer<float> buffer(2,512);
        juce::MidiBuffer midi;
        processor.processBlock(buffer,midi);
        if (buffer.getMagnitude(0,0,512)!=0) return false;
        for (const int key : {36,38,39,37,42,46,41,45,50,56,49,51}) {
            auto* pad=dynamic_cast<juce::TextButton*>(editor->findChildWithID("drum-voice-"+juce::String(key)));
            if (!pad || pad->getBounds().isEmpty()) return false;
            processor.reset();
            pad->onClick();
            processor.processBlock(buffer,midi);
            if (buffer.getMagnitude(0,0,512)<.001f || !midi.isEmpty()) return false;
        }
    } else if (expectedControls == 2) {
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
    const juce::File imageDir = argc==3 && juce::String(argv[1])=="--hardware-images"
        ? juce::File::getCurrentWorkingDirectory().getChildFile(argv[2]) : juce::File{};
    for (const auto* type : {"Reverb", "Chorus", "EQ", "Compressor", "Limiter", "Phaser", "Flanger", "Distortion", "Amp"}) {
        const auto title = juce::String(type)=="Amp" ? juce::String("Guitar Amp") : juce::String(type);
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
            const bool fader = slider->getName() == "Wet %" || slider->getName().endsWith(" dB");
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
        if (imageDir.isDirectory() || juce::String(type)=="EQ") {
            processor->setRateAndBufferSizeDetails(48000,256); processor->prepareToPlay(48000,256);
            juce::AudioBuffer<float> tone(2,256); juce::MidiBuffer midi;
            for (int block=0;block<40;++block) {
                for (int i=0;i<256;++i) for (int ch=0;ch<2;++ch)
                    tone.setSample(ch,i,float((ch ? .30 : .45)*std::sin((block*256+i)*.054)));
                processor->processBlock(tone,midi);
            }
            juce::Thread::sleep(60);
            juce::Timer::callPendingTimersSynchronously();
            juce::MemoryOutputStream png;
            const auto slug=juce::String(type)=="Amp" ? juce::String("guitar-amp") : juce::String(type).toLowerCase();
            const auto shot=editor->createComponentSnapshot(editor->getLocalBounds());
            if (juce::String(type)=="EQ") {
                int lit=0;
                for (int x=24;x<75;++x) for (int y=80;y<shot.getHeight()-30;++y)
                    if (shot.getPixelAt(x,y)==juce::Colour(0xff73d6aa)) ++lit;
                if (lit<20) {std::cerr<<"No measured signal on EQ output meters"; return 15;}
            }
            if (imageDir.isDirectory() && (!juce::PNGImageFormat{}.writeImageToStream(shot,png) ||
                !imageDir.getChildFile(slug+".png").replaceWithData(png.getData(),png.getDataSize()))) return 13;
        }
        if (argc == 2 && juce::String(type) == "Chorus") {
            juce::FileOutputStream stream(juce::File::getCurrentWorkingDirectory().getChildFile(argv[1]));
            if (!stream.openedOk() || !stream.setPosition(0) || stream.truncate().failed()
                || !juce::PNGImageFormat().writeImageToStream(editor->createComponentSnapshot(editor->getLocalBounds(), true, 1.5f), stream))
                return 7;
        }
    }
    if (imageDir.isDirectory()) {
        for (auto [type,name] : {std::pair{"EightBandEQ","8-Band EQ"},{"DynamicEQ","Dynamic EQ"},
                {"MultibandCompressor","Multiband Compressor"},{"BusCompressor","Bus Compressor"},
                {"MultibandBusCompressor","Multiband Bus Compressor"},{"Gate","Gate"},{"Delay","Delay"},
                {"DeEsser","De-Esser"},{"Filter","Filter"},{"HighPass","High-Pass Filter"},{"LowPass","Low-Pass Filter"},
                {"GraphicEQ","Graphic EQ"},{"ParametricEQ","Parametric EQ"}}) {
            const auto label=juce::String(name);
            std::unique_ptr<juce::AudioProcessor> processor(makeStudioEffect(type,label.toRawUTF8()));
            std::unique_ptr<juce::AudioProcessorEditor> editor(processor->createEditorIfNeeded());
            juce::MemoryOutputStream png;
            if (!juce::PNGImageFormat{}.writeImageToStream(editor->createComponentSnapshot(editor->getLocalBounds()),png) ||
                !imageDir.getChildFile(label.toLowerCase().replace(" ","-")+".png").replaceWithData(png.getData(),png.getDataSize())) return 14;
        }
    }
    for (auto [key, name] : {std::pair{"ElectricRig","Electric Guitar Rig"}, {"AcousticRig","Acoustic Guitar Rig"},
                             {"BassRig","Bass Rig"}}) {
        std::unique_ptr<juce::AudioProcessor> rig(makeStudioEffect(key,name));
        if (!checkHardwarePanel(*rig,5,imageDir)) { std::cerr << name << " panel failed\n"; return 11; }
    }
    using ostfstudio::Engine;
    for (auto [engine, name] : {std::pair{Engine::FM,"FM Synth"}, {Engine::Analog,"Analog Synth"},
                                {Engine::Wavetable,"Wavetable Synth"},{Engine::Drums,"Drum Machine"}}) {
        std::unique_ptr<juce::AudioProcessor> synth(ostfstudio::makeStudioInstrument(engine,name));
        if (!checkHardwarePanel(*synth,2,imageDir)) { std::cerr << name << " panel failed\n"; return 12; }
    }
    std::cout << "Rack, rig and synth editors passed layout and control checks.\n";
}
