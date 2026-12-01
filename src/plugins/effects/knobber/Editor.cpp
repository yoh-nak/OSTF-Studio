#include "Reverb.h"
#include "../../RackSurface.h"

namespace knobverb {
namespace {
class MacroFinish final : public juce::LookAndFeel_V4 {
  void drawRotarySlider(juce::Graphics& g,int x,int y,int w,int h,float position,
                        float start,float end,juce::Slider&) override {
    const float radius=std::max(2.f,.47f*std::min(w,h));
    const float cx=x+w*.5f, cy=y+h*.5f, angle=start+position*(end-start);
    const juce::Colour amber(0xffedba88);
    auto point=[&](float a,float distance) {
      return juce::Point<float>(cx+std::sin(a)*distance,cy-std::cos(a)*distance);
    };
    for (int n=0;n<=20;++n) {
      const float a=start+(end-start)*n/20;
      g.setColour(a<=angle ? amber : juce::Colour(0xff687171));
      g.drawLine({point(a,radius*(n%5 ? .92f : .86f)),point(a,radius)},n%5 ? 1.f : 1.5f);
    }
    auto disk=juce::Rectangle<float>(radius*1.58f,radius*1.58f).withCentre({cx,cy});
    g.setColour(juce::Colour(0xff080f13));g.fillEllipse(disk.expanded(2));
    juce::ColourGradient rim(juce::Colour(0xffc2b6a8),cx-radius,cy-radius,
                             juce::Colour(0xff343e42),cx+radius,cy+radius,false);
    rim.addColour(.46,juce::Colour(0xff4e5656));rim.addColour(.63,juce::Colour(0xff938e83));
    g.setGradientFill(rim);g.fillEllipse(disk);
    for (int n=0;n<40;++n) {
      const float a=n*juce::MathConstants<float>::twoPi/40;
      g.setColour(juce::Colours::black.withAlpha(.32f));
      g.drawLine({point(a,radius*.72f),point(a,radius*.78f)},1.f);
    }
    g.setGradientFill(juce::ColourGradient(juce::Colour(0xff5b6262),cx-radius*.6f,cy-radius*.6f,
                                           juce::Colour(0xff252d30),cx+radius*.65f,cy+radius*.65f,false));
    g.fillEllipse(disk.reduced(radius*.12f));
    g.setColour(amber);g.drawLine({point(angle,radius*.31f),point(angle,radius*.68f)},2.5f);
  }
};
struct Dial : juce::Component {
  juce::Slider slider{juce::Slider::RotaryHorizontalVerticalDrag,
                      juce::Slider::TextBoxBelow};
  juce::Label label;
  juce::AudioProcessorValueTreeState::SliderAttachment attachment;
  Dial(juce::AudioProcessorValueTreeState &state, const Control &c)
      : attachment(state, c.id, slider) {
    label.setText(c.name, juce::dontSendNotification);
    label.setJustificationType(juce::Justification::centred);
    slider.setName(c.name);
    slider.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 66, 18);
    slider.setNumDecimalPlacesToDisplay(2);
    addAndMakeVisible(slider);
    addAndMakeVisible(label);
  }
  void resized() override {
    auto area = getLocalBounds();
    label.setBounds(area.removeFromTop(20));
    slider.setBounds(area);
  }
};
// The four controls used to judge a sound stay above every detail page.
constexpr std::array<int, 4> primary{62, 1, 2, 63};
int pageFor(int n) {
  if (n < 16 || (n >= 66 && n < 74)) return 0;
  if (n <= 23) return 1;
  if (n < 32 || (n >= 56 && n <= 65)) return 2;
  if (n < 50) return 3;
  if (n < 56 || (n >= 88 && n < 96)) return 4;
  return 5;
}
class Editor final : public ostfstudio::StudioPluginEditor,
                     private juce::Timer {
  Reverb &processor;
  juce::Label title, suggestion;
  juce::TextButton learn{"Listen (2 s)"}, apply{"Apply"};
  SpaceListener::Status lastStatus=SpaceListener::Status::idle;
  std::optional<SpaceAdvice> advice;
  static constexpr int historyWidth=144, bandCount=31;
  juce::Image heat{juce::Image::RGB,historyWidth,bandCount,true};
  int nextColumn=0;
  juce::TextButton hold{"Hold"};
  WetWaveform::Columns wave{};
  float wetDb=-84, correlation=0;
  juce::Rectangle<int> macroDeck;
  const juce::Colour copper{0xffefb782}, teal{0xff74d8cc};

  static float level(float gain) {
    return juce::jlimit(0.f,1.f,1.f+juce::Decibels::gainToDecibels(gain,-84.f)/84.f);
  }
  static juce::Colour heatColour(float value) {
    constexpr juce::uint32 palette[]{0xff0d171e,0xff27374b,0xff396b83,0xff4eb8b1,0xffe8bf84,0xffffead0};
    const float scaled=juce::jlimit(0.f,1.f,value)*5;
    const int i=std::min(4,int(scaled));
    return juce::Colour(palette[i]).interpolatedWith(juce::Colour(palette[i+1]),scaled-i);
  }
  juce::TextButton ccButton{"MIDI CC"};
  juce::ComboBox algorithm, source, style, view, analyzer;
  juce::Viewport scroll;
  juce::Component panel;
  MacroFinish macroFinish;
  std::vector<std::unique_ptr<Dial>> dials;
  std::array<float, 31> spectrum{}, input{}, preEq{}, postEq{}, filtered{};
  std::array<float, 3> peaks{};
  std::array<float, 96> envelope{};
  juce::Rectangle<int> graph;
  std::array<int,3> observedBank{-1,-1,-1};
  static void fill(juce::ComboBox &box, auto &names) {
    for (const auto *n : names)
      box.addItem(n, box.getNumItems() + 1);
  }
  void timerCallback() override {
    // ComboBox delivers menu selections asynchronously. A meter tick must not
    // overwrite a pending click while the processor still reports the old bank.
    const std::array<int,3> bank{processor.getCurrentProgram(),processor.sourceIndex.load(),processor.styleIndex.load()};
    std::array<juce::ComboBox*,3> boxes{&algorithm,&source,&style};
    for(size_t i=0;i<bank.size();++i) if (bank[i]!=observedBank[i]) {
      boxes[i]->setSelectedId(bank[i]+1,juce::dontSendNotification);
      observedBank[i]=bank[i];
    }
    const auto status=processor.listener.status();
    if (status!=lastStatus || (status==SpaceListener::Status::ready && !advice)) {
      using Status=SpaceListener::Status;
      lastStatus=status;
      const bool busy=status==Status::requested || status==Status::listening;
      learn.setEnabled(!busy);
      apply.setEnabled(status==Status::ready);
      if (status==Status::ready) {
        advice=processor.listener.advice();
        suggestion.setText(juce::String(advice->name)+"   "+juce::String(advice->decay,2)+" s   /   "+
                           juce::String(advice->predelay,0)+" ms   /   Damp "+juce::String(advice->damping,0)+"%",juce::dontSendNotification);
      } else {
        advice.reset();
        suggestion.setText(busy ? "Listening to dry input..." : status==Status::quiet ? "Input too quiet. Play a passage and listen again." : "Play a passage to suggest a space.",juce::dontSendNotification);
      }
    }
    const std::array<float,3> current{processor.inputPeak.exchange(0),processor.wetPeak.exchange(0),processor.outputPeak.exchange(0)};
    if (hold.getToggleState()) return;
    processor.inputSpectrum.read(input);
    processor.preEqSpectrum.read(preEq);
    processor.postEqSpectrum.read(postEq);
    processor.filteredSpectrum.read(filtered);
    if (processor.wetSpectrum.read(spectrum)) {
      juce::Image::BitmapData pixels(heat,juce::Image::BitmapData::writeOnly);
      for (int band=0;band<bandCount;++band)
        pixels.setPixelColour(nextColumn,bandCount-1-band,heatColour(level(spectrum[size_t(band)])));
      nextColumn=(nextColumn+1)%historyWidth;
    }
    wetDb=processor.wetRmsDb.load();
    correlation=processor.wetCorrelation.load();
    wave=processor.waveform.read();
    std::move(envelope.begin()+1,envelope.end(),envelope.begin());
    for (size_t i=0; i<peaks.size(); ++i) peaks[i]=std::max(current[i], peaks[i]*.87f);
    envelope.back() = current[1];
    repaint(graph);
  }

public:
  explicit Editor(Reverb &p) : StudioPluginEditor(p), processor(p) {
    title.setText(p.getName(), juce::dontSendNotification);
    title.setFont(juce::Font(juce::FontOptions{21.f, juce::Font::bold}));
    title.setColour(juce::Label::textColourId,copper.brighter(.2f));
    addAndMakeVisible(title);
    hold.setClickingTogglesState(true);
    hold.setTitle("Hold analyzer measurements");
    hold.setTooltip("Hold the analyzer display while audio continues playing");
    addAndMakeVisible(hold);
    heat.clear(heat.getBounds(),heatColour(0));
    addAndMakeVisible(ccButton); ccButton.onClick=[this]{processor.ccMap.open(ccButton);};
    for (juce::Component* c : std::initializer_list<juce::Component*>{&learn,&apply,&suggestion}) addAndMakeVisible(c);
    suggestion.setText("Play a passage to suggest a space.",juce::dontSendNotification);
    learn.setTitle("Listen to input and suggest reverb");
    learn.onClick=[this]{processor.listener.request(); timerCallback();};
    apply.setEnabled(false);
    apply.onClick=[this]{if (advice && processor.listener.status()==SpaceListener::Status::ready) {
      processor.applyAdvice(*advice); apply.setEnabled(false);
      suggestion.setText("Applied   /   "+suggestion.getText(),juce::dontSendNotification);
    }};
    fill(algorithm, types);
    fill(source, sources);
    fill(style, styles);
    algorithm.setName("Reverb type");
    source.setName("Source profile");
    style.setName("Style");
    const char *pages[] = {"Space & reflections", "Decay bands",
                           "EQ & colour",    "Motion & dynamics",
                           "Pitch & delay", "Textures"};
    fill(view, pages);
    view.setSelectedId(1, juce::dontSendNotification);
    const char *meters[] = {"Input / wet spectrum", "Post EQ: before / after",
                            "Decay targets (RT60)", "Wet level history", "Input filter: before / after", "Wet waveform / tail", "Wet stereo correlation / level", "Tail spectrogram", "Wet / input band balance"};
    fill(analyzer, meters);
    analyzer.setSelectedId(8, juce::dontSendNotification);
    for (auto *box : {&algorithm, &source, &style, &view, &analyzer})
      addAndMakeVisible(box);
    algorithm.onChange = source.onChange = style.onChange = [this] {
      processor.select(algorithm.getSelectedId() - 1,
                       source.getSelectedId() - 1, style.getSelectedId() - 1);
      observedBank={processor.getCurrentProgram(),processor.sourceIndex.load(),processor.styleIndex.load()};
    };
    view.onChange = [this] {
      scroll.setViewPosition(0, 0);
      resized();
    };
    for (const auto &c : controls) {
      auto dial = std::make_unique<Dial>(p.state, c);
      panel.addChildComponent(*dial);
      dials.push_back(std::move(dial));
    }
    for (int i : primary) {
      auto& dial=*dials[size_t(i)];
      dial.slider.setLookAndFeel(&macroFinish);
      dial.slider.setColour(juce::Slider::textBoxBackgroundColourId,juce::Colour(0xff172025));
      dial.slider.setColour(juce::Slider::textBoxTextColourId,copper.brighter(.25f));
      dial.slider.setColour(juce::Slider::textBoxOutlineColourId,juce::Colour(0xff485151));
      addAndMakeVisible(dial);
    }
    dials[62]->slider.setTextValueSuffix(" %");
    dials[1]->slider.setTextValueSuffix(" s");
    dials[2]->slider.setTextValueSuffix(" ms");
    dials[63]->slider.setTextValueSuffix(" dB");
    scroll.setViewedComponent(&panel, false);
    scroll.setScrollBarsShown(true, false);
    addAndMakeVisible(scroll);
    setResizable(true, true);
    setResizeLimits(560, 510, 1800, 1200);
    setSize(990, 704);
    timerCallback();
    startTimerHz(18);
  }
  ~Editor() override {
    stopTimer();
    for (int i : primary) dials[size_t(i)]->slider.setLookAndFeel(nullptr);
    scroll.setViewedComponent(nullptr, false);
  }
  void paint(juce::Graphics &g) override {
    const auto shell=getLocalBounds().toFloat();
    ostfstudio::rack::metal(g,shell,juce::Colour(0xff494746),juce::Colour(0xff23282a));
    ostfstudio::rack::metal(g,shell.withHeight(56),juce::Colour(0xff635e57),juce::Colour(0xff343737));
    for (float x : {7.f,shell.getRight()-7.f}) {
      ostfstudio::rack::screw(g,x,9.f); ostfstudio::rack::screw(g,x,shell.getBottom()-9.f);
    }
    g.setColour(copper); g.fillRect(18,13,3,30);
    g.setFont(juce::FontOptions(10.5f,juce::Font::bold));
    g.setColour(juce::Colour(0xffdee0da));
    for (auto* box : {&algorithm,&source,&style})
      g.drawText(box->getName(),box->getBounds().translated(3,-13).withHeight(13),juce::Justification::centredLeft);
    ostfstudio::rack::glass(g,macroDeck.toFloat(),copper);
    ostfstudio::rack::glass(g,graph.toFloat(),teal);
    auto r=graph.toFloat().reduced(9);
    auto footer=r.removeFromBottom(21);
    g.setColour(teal.withAlpha(.25f)); g.drawHorizontalLine(int(footer.getY()+2),footer.getX(),footer.getRight());
    g.setColour(teal);
    const auto rms=wetDb<=-84 ? juce::String("-inf") : juce::String(wetDb,1);
    g.drawText("WET RMS   "+rms+" dBFS",footer.removeFromLeft(footer.getWidth()*.52f),juce::Justification::centredLeft);
    g.setColour(copper);
    g.drawText("L/R CORR   "+(wetDb<=-84 ? juce::String("--") : juce::String(correlation,2)),footer,juce::Justification::centredRight);
    auto meters=r.removeFromRight(r.getWidth()>520 ? 112.f : 90.f);
    const char* names[]{"IN","WET","OUT"};
    for (size_t i=0;i<peaks.size();++i) {
      auto column=meters.removeFromLeft(meters.getWidth()/int(peaks.size()-i)).reduced(2,0);
      g.setColour(juce::Colour(0xffd9ddd8));
      g.drawText(names[i],column.removeFromTop(16),juce::Justification::centred);
      const float db=juce::Decibels::gainToDecibels(peaks[i],-84.f);
      g.setColour(db>=0 ? juce::Colours::coral : copper);
      g.drawText(db<=-84 ? juce::String("-inf") : juce::String(db,1),column.removeFromBottom(15),juce::Justification::centred);
      const auto bar=column.withSizeKeepingCentre(std::min(15.f,column.getWidth()),column.getHeight()-3);
      constexpr int segments=28;
      for (int step=0;step<segments;++step) {
        const float threshold=float(step+1)/segments;
        const auto ink=threshold>.97f ? juce::Colour(0xffff826e) : threshold>.84f ? copper : teal;
        g.setColour(ink.withAlpha(level(peaks[i])>=threshold ? 1.f : .12f));
        const float h=bar.getHeight()/segments;
        g.fillRect(bar.getX(),bar.getBottom()-(step+1)*h,bar.getWidth(),std::max(.5f,h-1));
      }
    }
    r.removeFromRight(8);
    const int mode = analyzer.getSelectedId();
    if (mode == 9) {
      g.setColour(juce::Colours::lightgrey);
      g.drawText("Wet relative to input   /   +/-18 dB",r.removeFromTop(18),juce::Justification::centredLeft);
      auto labels=r.removeFromBottom(14);
      g.drawText("20 Hz",labels,juce::Justification::left);
      g.drawText("640 Hz",labels,juce::Justification::centred);
      g.drawText("20 kHz",labels,juce::Justification::right);
      const float middle=r.getCentreY(), w=r.getWidth()/spectrum.size();
      g.drawHorizontalLine(int(middle),r.getX(),r.getRight());
      for (size_t i=0;i<spectrum.size();++i) {
        if (std::max(input[i],spectrum[i])<.00025f) continue;
        const float delta=juce::Decibels::gainToDecibels(std::max(spectrum[i],.00001f)/std::max(input[i],.00001f));
        const float height=std::min(1.f,std::abs(delta)/18)*r.getHeight()*.49f;
        g.setColour(delta>0 ? juce::Colour(0xffedbc87) : juce::Colour(0xff72cabf));
        g.fillRect(r.getX()+w*i,delta>0 ? middle-height : middle,std::max(1.f,w-1),height);
      }
      return;
    }
    if (mode == 8) {
      g.setColour(juce::Colours::lightgrey);
      auto legend=r.removeFromTop(18);
      g.drawText("Wet tail   /   recent FFT frames",legend,juce::Justification::centredLeft);
      auto key=legend.removeFromRight(150);
      g.drawText("-84",key.removeFromLeft(27),juce::Justification::centred);
      g.drawText("0 dBFS",key.removeFromRight(48),juce::Justification::centredRight);
      for (int i=0;i<32;++i) {
        g.setColour(heatColour(float(i)/31));
        g.fillRect(key.getX()+key.getWidth()*i/32,key.getCentreY()-2,key.getWidth()/32+1,4.f);
      }
      g.setColour(juce::Colours::lightgrey);
      auto timeAxis=r.removeFromBottom(14);
      g.drawText("Earlier",timeAxis.withTrimmedLeft(45),juce::Justification::left);
      g.drawText("Now",timeAxis,juce::Justification::right);
      auto axis=r.removeFromLeft(45);
      g.drawText("640 Hz",axis,juce::Justification::centredLeft);
      g.drawText("20 kHz",axis.removeFromTop(14),juce::Justification::left);
      g.drawText("20 Hz",axis.removeFromBottom(14),juce::Justification::left);
      const auto plot=r.toNearestInt();
      const int older=historyWidth-nextColumn;
      const int split=plot.getWidth()*older/historyWidth;
      g.setColour(juce::Colours::white);
      g.drawImage(heat,plot.getX(),plot.getY(),split,plot.getHeight(),nextColumn,0,older,bandCount);
      if (nextColumn && split<plot.getWidth())
        g.drawImage(heat,plot.getX()+split,plot.getY(),plot.getWidth()-split,plot.getHeight(),0,0,nextColumn,bandCount);
      g.setColour(juce::Colours::white.withAlpha(.095f));
      for (int i=1;i<4;++i) g.drawHorizontalLine(plot.getY()+plot.getHeight()*i/4,r.getX(),r.getRight());
      return;
    }
    if (mode == 7) {
      const auto db=wetDb;
      g.setColour(juce::Colours::white);
      g.drawText("Wet RMS   "+(db<=-84 ? juce::String("-inf") : juce::String(db,1))+" dBFS",r.removeFromTop(20),juce::Justification::centredLeft);
      auto axis=r.removeFromBottom(20);
      g.drawText("-1",axis,juce::Justification::centredLeft);
      g.drawText("0",axis,juce::Justification::centred);
      g.drawText("+1",axis,juce::Justification::centredRight);
      const float y=r.getCentreY();
      g.drawHorizontalLine(int(y),r.getX(),r.getRight());
      if (db>-84) {
        const float x=r.getX()+r.getWidth()*(1.f+correlation)*.5f;
        g.setColour(juce::Colour(face.accent)); g.fillEllipse(x-4,y-4,8,8);
      }
      return;
    }
    if (mode == 6) {
      auto labels = r.removeFromBottom(16);
      g.setColour(juce::Colours::lightgrey);
      g.drawText("-5 s",labels,juce::Justification::centredLeft);
      g.drawText("0 s",labels,juce::Justification::centredRight);
      const float mid=r.getCentreY();
      g.drawHorizontalLine(int(mid),r.getX(),r.getRight());
      const auto& samples=wave;
      const float step=r.getWidth()/samples.size();
      g.setColour(juce::Colour(face.accent));
      for (size_t i=0;i<samples.size();++i) {
        const float top=mid-.5f*r.getHeight()*level(samples[i].high);
        const float bottom=mid+.5f*r.getHeight()*level(-samples[i].low);
        if(bottom>top) g.fillRect(r.getX()+step*i,top,step,bottom-top);
      }
      return;
    }
    if (mode != 3) {
      auto legend = r.removeFromTop(19);
      g.setColour(juce::Colours::lightblue);
      g.drawText(mode==1 ? "Input" : mode==2 ? "Before EQ" : mode==5 ? "Input" : "Wet level",legend,juce::Justification::centredLeft);
      g.setColour(juce::Colour(face.accent));
      g.drawText(mode==1 ? "Wet in mix" : mode==2 ? "After EQ" : mode==5 ? "After filter" : "Last 5 s",legend,juce::Justification::centredRight);
      auto axis=r.removeFromBottom(15);
      auto dbAxis=r.removeFromLeft(30);
      g.setColour(juce::Colours::lightgrey);
      for (int d : {0, -24, -48, -72}) {
        float y=r.getY()-d*r.getHeight()/84;
        g.drawText(juce::String(d),dbAxis.withY(y-2).withHeight(13),juce::Justification::centredLeft);
        g.setColour(juce::Colours::lightgrey.withAlpha(.18f)); g.drawHorizontalLine(int(y),r.getX(),r.getRight()); g.setColour(juce::Colours::lightgrey);
      }
      if(mode != 4) {
        axis.removeFromLeft(30);
        g.drawText("20 Hz",axis,juce::Justification::centredLeft);
        g.drawText("640 Hz",axis,juce::Justification::centred);
        g.drawText("20 kHz",axis,juce::Justification::centredRight);
      }
    }
    g.setColour(juce::Colour(face.accent));
    if (mode == 3) {
      const float decay = processor.state.getRawParameterValue("decay")->load();
      const char *bands[] = {"Sub", "Low", "Mid", "High", "Air"};
      for (int i = 0; i < 5; ++i) {
        float seconds = std::max(
            .1f, decay *
                     processor.state.getRawParameterValue(controls[16 + i].id)
                         ->load() *
                     .01f);
        float width = r.getWidth() / 5, x = r.getX() + i * width;
        float h =
            (r.getHeight() - 18) *
            juce::jlimit(0.f, 1.f, std::log(seconds / .1f) / std::log(800.f));
        g.fillRect(x, r.getBottom() - h, width - 3, h);
        g.drawText(juce::String(bands[i]) + " " + juce::String(seconds, 1) +
                       " s",
                   int(x), int(r.getY()), int(width), 16,
                   juce::Justification::centred);
      }
    } else if (analyzer.getSelectedId() == 4) {
      juce::Path trace;
      trace.startNewSubPath(
          r.getX(), r.getBottom() - r.getHeight() * level(envelope.front()));
      for (size_t i = 1; i < envelope.size(); ++i)
        trace.lineTo(r.getX() + r.getWidth() * i / (envelope.size() - 1),
                     r.getBottom() - r.getHeight() * level(envelope[i]));
      ostfstudio::rack::phosphor(g,trace,teal);
    } else {
      const auto &reference = analyzer.getSelectedId() == 2 ? preEq : input;
      const auto &signal = mode == 2 ? postEq : mode == 5 ? filtered : spectrum;
      const float w = r.getWidth() / spectrum.size();
      juce::Path trace;
      for (size_t i = 0; i < spectrum.size(); ++i) {
        const float x = r.getX() + float(i) * w,
                    h = r.getHeight() * level(signal[i]);
        g.fillRect(x, r.getBottom() - h, w - 1, h);
        const float y = r.getBottom() - r.getHeight() * level(reference[i]);
        if (i)
          trace.lineTo(x + w * .5f, y);
        else
          trace.startNewSubPath(x + w * .5f, y);
      }
      g.setColour(juce::Colours::lightblue);
      ostfstudio::rack::phosphor(g,trace,juce::Colours::lightblue);
    }
  }
  void resized() override {
    auto area=getLocalBounds().reduced(15,8);
    auto head=area.removeFromTop(46);
    const int brandWidth=std::clamp(getWidth()/4,140,235);
    title.setBounds(head.removeFromLeft(brandWidth).reduced(12,2));
    head.removeFromTop(12);
    const int third=head.getWidth()/3;
    algorithm.setBounds(head.removeFromLeft(third).reduced(2));
    source.setBounds(head.removeFromLeft(third).reduced(2));
    style.setBounds(head.reduced(2));
    area.removeFromTop(7);
    auto assistant=area.removeFromTop(28);
    learn.setBounds(assistant.removeFromLeft(110).reduced(1));
    apply.setBounds(assistant.removeFromRight(62).reduced(1));
    suggestion.setBounds(assistant.reduced(6,0));
    auto displayRow=area.removeFromTop(30);
    hold.setBounds(displayRow.removeFromRight(62).reduced(1,2));
    analyzer.setBounds(displayRow.removeFromLeft(std::min(244,displayRow.getWidth())).reduced(1,2));
    if (getWidth()>=760) {
      auto hero=area.removeFromTop(std::clamp(getHeight()/3,178,258));
      macroDeck=hero.removeFromRight(std::clamp(getWidth()/4,205,276)).reduced(2);
      graph=hero.reduced(2);
      auto knobs=macroDeck.reduced(5,4);
      auto top=knobs.removeFromTop(knobs.getHeight()/2);
      for (int i=0;i<4;++i) {
        auto& row=i<2 ? top : knobs;
        dials[size_t(primary[size_t(i)])]->setBounds(row.removeFromLeft(i%2 ? row.getWidth() : row.getWidth()/2).reduced(3,1));
      }
    } else {
      graph=area.removeFromTop(std::clamp(getHeight()/4,135,200)).reduced(2);
      macroDeck=area.removeFromTop(80).reduced(2);
      auto row=macroDeck.reduced(4);
      for (size_t i=0;i<primary.size();++i)
        dials[size_t(primary[i])]->setBounds(row.removeFromLeft(row.getWidth()/int(primary.size()-i)).reduced(2,0));
    }
    area.removeFromTop(5);
    auto detailRow=area.removeFromTop(30);
    view.setBounds(detailRow.removeFromLeft(220).reduced(2));
    ccButton.setBounds(detailRow.removeFromRight(84).reduced(2));
    scroll.setBounds(area);
    const int width =
        std::max(1, area.getWidth() - scroll.getScrollBarThickness());
    const int cols = std::max(1, width / 110);
    int slot = 0;
    for (size_t i = 0; i < dials.size(); ++i) {
      if (std::find(primary.begin(),primary.end(),int(i))!=primary.end()) continue;
      const bool active = pageFor(int(i)) == view.getSelectedId() - 1;
      dials[i]->setVisible(active);
      if (active) {
        dials[i]->setBounds((slot % cols) * width / cols, (slot / cols) * 94,
                            width / cols, 92);
        ++slot;
      }
    }
    panel.setSize(width, ((slot + cols - 1) / cols) * 94);
  }
};
} // namespace
juce::AudioProcessorEditor *Reverb::createEditor() { return new Editor(*this); }
} // namespace knobverb
