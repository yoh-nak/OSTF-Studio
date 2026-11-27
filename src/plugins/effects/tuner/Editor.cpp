#include "../../StudioPluginEditor.h"
#include "Tuner.h"
#include "TunerArt.h"

namespace ostfstudio::tuner {
namespace {
using Colour = juce::Colour;
using Rect = juce::Rectangle<float>;
const Colour panel{0xff20292c}, line{0xff425053}, lcd{0xff030506},
    ink{0xffebf2ee}, dim{0xffa6b8b7}, cyan{0xff5ce4e6}, amber{0xffffbe64},
    green{0xff88e0a2};
constexpr int width = 720, height = 432;
void text(juce::Graphics &g, Rect r, const juce::String &s, float size,
          Colour colour,
          juce::Justification align = juce::Justification::centredLeft,
          bool bold = false) {
  g.setFont(
      juce::FontOptions(size, bold ? juce::Font::bold : juce::Font::plain));
  g.setColour(colour);
  g.drawText(s, r, align, true);
}
void plate(juce::Graphics &g, Rect r, Colour fill) {
  g.setColour(fill);
  g.fillRoundedRectangle(r, 8.f);
  g.setColour(line);
  g.drawRoundedRectangle(r.reduced(.5f), 8.f, 1.f);
}
class Editor final : public StudioPluginEditor, private juce::Timer {
public:
  explicit Editor(Tuner &p)
      : StudioPluginEditor(p), tuner(p), cc(p.cc),
        instruments(juce::ImageCache::getFromMemory(
            TunerArt::instruments_png, TunerArt::instruments_pngSize)),
        segments(juce::ImageCache::getFromMemory(TunerArt::segments_png,
                                                 TunerArt::segments_pngSize)) {
    addAndMakeVisible(cc);
    addAndMakeVisible(mute);
    mute.setClickingTogglesState(true);
    mute.setTooltip("Silence the track output while continuing to tune the input");
    mute.setColour(juce::TextButton::buttonOnColourId, Colour(0xff934327));
    muteAttachment = std::make_unique<juce::ButtonParameterAttachment>(*p.mute, mute);
    addAndMakeVisible(mode);
    mode.setTitle("Instrument");
    for (const auto &profile : profiles)
      mode.addItem(profile.name, mode.getNumItems() + 1);
    modeAttachment = std::make_unique<juce::ComboBoxParameterAttachment>(
        *p.instrument, mode);
    const juce::StringArray captions{"-1", "-0.1", "440", "+0.1", "+1"};
    for (int i = 0; i < int(buttons.size()); ++i) {
      auto &b = buttons[i];
      b.setButtonText(captions[i]);
      b.setTitle(i == 2 ? "Reset reference to 440 Hz"
                        : "Change reference by " + captions[i] + " Hz");
      b.setTooltip(b.getTitle());
      addAndMakeVisible(b);
      b.onClick = [this, i] {
        constexpr float deltas[]{-1, -.1f, 0, .1f, 1};
        const float next =
            i == 2 ? 440.f
                   : juce::jlimit(430.f, 450.f,
                                  tuner.reference->get() + deltas[i]);
        tuner.reference->beginChangeGesture();
        tuner.reference->setValueNotifyingHost(
            tuner.reference->convertTo0to1(next));
        tuner.reference->endChangeGesture();
        repaint();
      };
    }
    addAndMakeVisible(ref);
    ref.setTitle("Reference pitch A4");
    ref.setSliderStyle(juce::Slider::LinearBar);
    ref.setTextBoxStyle(juce::Slider::TextBoxLeft, false, 145, 33);
    ref.setNumDecimalPlacesToDisplay(1);
    ref.setTextValueSuffix(" Hz");
    ref.setTooltip("Drag or enter a reference pitch from 430.0 to 450.0 Hz");
    refAttachment =
        std::make_unique<juce::SliderParameterAttachment>(*p.reference, ref);
    setResizable(true, true);
    setResizeLimits(540, 324, 1440, 864);
    getConstrainer()->setFixedAspectRatio(double(width) / height);
    setSize(width, height);
    tuner.read(frame); // Ignore any snapshot left by an earlier editor.
    startTimerHz(25);
  }
  void resized() override {
    const auto s = zoom();
    auto place = [&](juce::Component &c, Rect r) {
      c.setBounds(r.transformedBy(juce::AffineTransform::scale(s).translated(
                                      (getWidth() - width * s) * .5f,
                                      (getHeight() - height * s) * .5f))
                      .toNearestInt());
    };
    place(cc, {621, 15, 77, 27});
    place(mute, {504, 15, 106, 27});
    place(mode, {153, 327, 160, 29});
    place(ref, {443, 322, 204, 35});
    for (int i = 0; i < int(buttons.size()); ++i)
      place(buttons[i], {387.f + 60 * i, 372, 55, 28});
  }
  void paint(juce::Graphics &g) override {
    g.fillAll(Colour(0xff151c1f));
    const auto s = zoom();
    g.addTransform(juce::AffineTransform::scale(s).translated(
        (getWidth() - width * s) * .5f, (getHeight() - height * s) * .5f));
    g.setColour(cyan);
    g.fillRoundedRectangle(20, 18, 4, 21, 2);
    text(g, {33, 9, 240, 37}, "UNIVERSAL TUNER", 24, ink,
         juce::Justification::centredLeft, true);
    text(g, {258, 13, 245, 31}, "MONOPHONIC  /  CHROMATIC", 13, dim);
    plate(g, {16, 54, 688, 218}, lcd);
    drawDisplay(g);
    plate(g, {16, 283, 321, 133}, panel);
    plate(g, {349, 283, 355, 133}, panel);
    drawInstrument(g);
    text(g, {370, 292, 198, 23}, "REFERENCE PITCH", 13, dim,
         juce::Justification::centredLeft, true);
    text(g, {564, 292, 118, 23}, "430 - 450 Hz", 13, dim,
         juce::Justification::centredRight);
    text(g, {386, 321, 54, 34}, "A4", 24, ink, juce::Justification::centred,
         true);
  }

private:
  float zoom() const {
    return std::min(getWidth() / float(width), getHeight() / float(height));
  }
  void timerCallback() override {
    if (tuner.read(frame)) {
      reading = detector.measure(frame);
      lastFrame = juce::Time::getMillisecondCounterHiRes();
    } else if (juce::Time::getMillisecondCounterHiRes() - lastFrame > 300.)
      reading = {};
    repaint();
  }
  void glyph(juce::Graphics &g, int id, int x, int y, int w, int h,
             int sourceWidth) const {
    g.setColour(juce::Colours::white);
    g.drawImage(segments, x, y, w, h, (id % 4) * 312, (id / 4) * 174,
                sourceWidth, 174);
  }
  void drawDisplay(juce::Graphics &g) {
    const bool pitched = reading.hz > 0;
    const double cents = pitched ? reading.cents(tuner.reference->get()) : 0;
    const double distance = std::abs(cents);
    const auto statusColour = !pitched         ? dim
                              : distance <= 2  ? green
                              : distance <= 10 ? cyan
                                               : amber;
    const juce::String state =
        !pitched        ? (reading.peak < .00005f ? "NO SIGNAL" : "DETECTING")
        : distance <= 2 ? "IN TUNE"
                        : juce::String(cents < 0 ? "FLAT" : "SHARP") +
                              (distance <= 10 ? "  /  CLOSE" : "");
    text(g, {39, 65, 180, 22}, state, 15, statusColour,
         juce::Justification::centredLeft, true);
    text(g, {528, 65, 59, 22}, "INPUT", 12, dim);
    const auto level = juce::jlimit(
        0.f, 1.f,
        (juce::Decibels::gainToDecibels(reading.peak, -60.f) + 60.f) / 60.f);
    for (int i = 0; i < 15; ++i) {
      g.setColour(level * 15 > i ? (i > 12 ? amber : cyan)
                                 : Colour(0xff273235));
      g.fillRoundedRectangle(576.f + 7 * i, 72, 5, 9, 1);
    }
    if (pitched) {
      const int note = reading.midi(tuner.reference->get());
      glyph(g, note % 12, 244, 91, 139, 77, 312);
      const int octave = note / 12 - 1;
      if (juce::isPositiveAndBelow(octave, 10))
        glyph(g, 12 + octave, 389, 91, 76, 77, 170);
      else
        text(g, {386, 91, 89, 77}, juce::String(octave), 52, cyan);
    } else {
      text(g, {240, 87, 240, 82}, "-  -", 60, Colour(0xff536064),
           juce::Justification::centred);
    }
    auto arrow = [&](float x, bool left, bool lit) {
      juce::Path triangle;
      const float tip = left ? x + 14 : x - 14;
      triangle.addTriangle(x, 113, x, 133, tip, 123);
      g.setColour(lit ? statusColour : Colour(0xff273235));
      g.fillPath(triangle);
    };
    arrow(205, true, pitched && cents <= 2);
    arrow(515, false, pitched && cents >= -2);
    text(g, {180, 167, 168, 26},
         pitched ? juce::String(reading.hz, 2) + " Hz" : "-- Hz", 17, ink,
         juce::Justification::centredRight);
    text(g, {369, 167, 180, 26},
         pitched ? (cents > 0 ? "+" : "") + juce::String(cents, 1) + " cent"
                 : "-- cent",
         17, ink);
    const auto x = [](double value) {
      return 48.f + float(value + 50.) * 6.24f;
    };
    for (int i = -50; i <= 50; ++i) {
      const int a = std::abs(i);
      auto col = a <= 2 ? green : a <= 10 ? cyan : amber;
      g.setColour(col.withAlpha(.42f));
      g.fillRect(x(i) - 1.6f, 207.f, 3.2f, i % 5 == 0 ? 14.f : 8.f);
    }
    if (pitched) {
      const float at = x(cents);
      g.setColour(statusColour);
      juce::Path marker;
      marker.addTriangle(at - 5, 198, at + 5, 198, at, 206);
      g.fillPath(marker);
      g.fillRect(at - 1.5f, 207.f, 3.f, 19.f);
    }
    for (int i = -50; i <= 50; i += 25)
      text(g, {x(i) - 24, 230, 48, 23}, (i > 0 ? "+" : "") + juce::String(i),
           13, dim, juce::Justification::centred);
  }
  void drawInstrument(juce::Graphics &g) const {
    const int index = tuner.instrument->getIndex();
    g.setColour(juce::Colours::white);
    g.drawImage(instruments, 28, 301, 116, 78, (index % 4) * 116,
                (index / 4) * 78, 116, 78);
    text(g, {153, 296, 160, 23}, "INSTRUMENT", 13, dim,
         juce::Justification::centredLeft, true);
    const auto &profile = profiles[index];
    const int sounding =
        reading.hz > 0 ? reading.midi(tuner.reference->get()) : -1;
    if (profile.strings[0] == 0) {
      text(g, {33, 377, 278, 27}, "All single notes", 15, dim);
      return;
    }
    int x = 31;
    for (auto note : profile.strings) {
      if (note == 0)
        break;
      Rect r{float(x), 378, 42, 26};
      g.setColour(note == sounding ? cyan : Colour(0xff344144));
      g.fillRoundedRectangle(r, 4);
      text(g, r, juce::MidiMessage::getMidiNoteName(note, true, true, 4), 14,
           note == sounding ? lcd : ink, juce::Justification::centred, true);
      x += 47;
    }
  }
  Tuner &tuner;
  PluginCcButton cc;
  juce::TextButton mute{"Mute output"};
  std::unique_ptr<juce::ButtonParameterAttachment> muteAttachment;
  juce::ComboBox mode;
  juce::Slider ref;
  std::array<juce::TextButton, 5> buttons;
  std::unique_ptr<juce::ComboBoxParameterAttachment> modeAttachment;
  std::unique_ptr<juce::SliderParameterAttachment> refAttachment;
  juce::TooltipWindow tooltips{this, 500};
  juce::Image instruments, segments;
  Frame frame;
  PitchDetector detector;
  Reading reading;
  double lastFrame = 0;
};
} // namespace
juce::AudioProcessorEditor *Tuner::createEditor() { return new Editor(*this); }
} // namespace ostfstudio::tuner
