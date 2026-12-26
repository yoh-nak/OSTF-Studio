#pragma once
#include "Lead.h"
#include "../../RackSurface.h"

namespace knobber {
class InstrumentDisplay final : public juce::Component, private juce::Timer {
    using Rect = juce::Rectangle<float>;
    Lead& synth;
    const juce::Colour mint{0xff75e5ce}, amber{0xffefb389}, violet{0xffc7a3ef};
    juce::RangedAudioParameter* dragParameter = nullptr;
    float dragStart = 0;
    void timerCallback() override { if (isShowing()) repaint(); }
    static void caption(juce::Graphics& g, Rect r, const juce::String& label, juce::Colour colour) {
        g.setColour(colour);
        g.setFont(juce::FontOptions(12.f, juce::Font::bold));
        g.drawText(label,r,juce::Justification::centredLeft);
    }
    static bool held(const Lead::DisplayFrame& frame, int key) {
        return std::find(frame.notes.begin(),frame.notes.end(),key) != frame.notes.end();
    }
#if OSTF_ASTERISM
    Rect oscillatorArea(int index) const {
        const float w = getWidth() * .61f / 3;
        return Rect(index*w,0,w,getHeight()).reduced(5,4);
    }
    void oscillator(juce::Graphics& g, int index, const Lead::DisplayFrame& frame) {
        auto r = oscillatorArea(index).reduced(4,2);
        const auto id = "o" + juce::String(index+1);
        const double wave = synth.state.getRawParameterValue(id+"_wave")->load();
        const double pw = frame.sounding ? frame.pulseWidth[index] : synth.state.getRawParameterValue(id+"_pw")->load()*.01;
        const juce::Colour colours[]{mint,amber,violet};
        const auto ink = colours[index];
        ostfstudio::rack::glass(g,oscillatorArea(index),ink);
        r.reduce(5,3);
        auto header=r.removeFromTop(20);
        caption(g,header,"OSC  "+juce::String(index+1),ink);
        g.setFont(juce::FontOptions(11.f));
        g.drawText(juce::String(juce::roundToInt(wave*100))+"%",header,juce::Justification::centredRight);
        const float gain=synth.state.getParameter(id+"_lvl")->getValue();
        auto rail=r.removeFromBottom(4);
        g.setColour(ink.withAlpha(.13f)); g.fillRect(rail);
        g.setColour(ink.withAlpha(.82f)); g.fillRect(rail.withWidth(rail.getWidth()*gain));
        r.reduce(2,5);
        for (int i=0; i<=8; ++i) {
            g.setColour(ink.withAlpha(i%2 ? .055f : .15f));
            g.drawVerticalLine(int(r.getX()+r.getWidth()*i/8),r.getY(),r.getBottom());
        }
        g.setColour(ink.withAlpha(.11f));
        for (int i=1; i<4; ++i) g.drawHorizontalLine(int(r.getY()+r.getHeight()*i/4),r.getX(),r.getRight());

        // The rear slices show nearby settings of the same oscillator. The front slice
        // uses the exact current morph, pulse width and voice phase used for playback.
        constexpr int layers=7, points=144;
        const double start=frame.sounding ? frame.phase[index] : 0.;
        const double step=frame.sounding ? frame.phaseStep[index] : .001;
        const float depthX=r.getWidth()*.14f, depthY=r.getHeight()*.26f;
        const float frontY=r.getCentreY()+depthY*.46f, amplitude=r.getHeight()*.32f;
        for (int layer=layers-1; layer>=0; --layer) {
            const float z=float(layer)/(layers-1);
            const double shape=std::lerp(wave,wave<.5 ? 1. : 0.,double(z)*.52);
            juce::Path line;
            for (int i=0; i<=points; ++i) {
                const double phase=std::fmod(start+double(i)/points,1.);
                const float x=r.getX()+depthX*z+(r.getWidth()-depthX)*i/points;
                const float y=frontY-depthY*z-amplitude*float(vosc(phase,step,shape,pw));
                if (i==0) line.startNewSubPath(x,y); else line.lineTo(x,y);
            }
            if (layer) {
                g.setColour(ink.withAlpha(.085f+.22f*(1.f-z)));
                g.strokePath(line,juce::PathStrokeType(1.f));
            } else {
                ostfstudio::rack::phosphor(g,line,ink);
            }
        }
    }
    void routing(juce::Graphics& g, Rect r) {
        const float depth=synth.state.getRawParameterValue("fm_index")->load();
        const float fb=synth.state.getRawParameterValue("fm_feedback")->load();
        ostfstudio::rack::glass(g,r,amber);
        r.reduce(10,6);
        caption(g,r.removeFromTop(21),"FM   /   Index "+juce::String(depth,1)+"     OP6 feedback "+juce::String(int(fb))+"%",amber);
        struct Node { float x,y; const char* text; };
        constexpr Node nodes[]{{.08f,.48f,"6"},{.32f,.23f,"5"},{.57f,.12f,"4"},{.52f,.87f,"3"},
                               {.85f,.12f,"Body 1"},{.85f,.87f,"Body 2"},{.85f,.37f,"Tine 1 / Bell 2"},{.85f,.62f,"Tine 2 / Bell 1"}};
        const auto pos=[&](int n){return juce::Point<float>(r.getX()+r.getWidth()*nodes[n].x, r.getY()+r.getHeight()*nodes[n].y);};
        g.setColour(amber.withAlpha(.68f));
        for (auto edge : {std::pair{0,1},{1,2},{0,3},{2,4},{3,5},{1,6},{0,7}}) {
            auto a=pos(edge.first), b=pos(edge.second);
            juce::Line<float> wire(a,b);
            g.drawLine(wire,1.5f);
            g.drawArrow({wire.getPointAlongLineProportionally(.48f),wire.getPointAlongLineProportionally(.6f)},1,5,4);
        }
        const auto feedback=pos(0);
        juce::Path loop;
        loop.startNewSubPath(feedback.x-5,feedback.y-6);
        loop.cubicTo(feedback.x-24,feedback.y-34,feedback.x+18,feedback.y-30,feedback.x+6,feedback.y-8);
        g.setColour(amber.withAlpha(.28f+.7f*fb*.01f));
        g.strokePath(loop,juce::PathStrokeType(1.3f));
        g.drawArrow({feedback.translated(10,-16),feedback.translated(6,-8)},1.f,5.f,4.f);
        for (int i=0;i<8;++i) {
            auto box=Rect(i<4 ? 21.f : r.getWidth()*.29f,16.f).withCentre(pos(i));
            g.setColour(juce::Colour(0xff28343e));g.fillRoundedRectangle(box,4);
            g.setColour((i<4 ? amber : mint).withAlpha(.42f));g.drawRoundedRectangle(box,4,1.f);
            g.setColour(i<4 ? amber : mint);g.setFont(juce::FontOptions(11.f));
            g.drawText(nodes[i].text,box,juce::Justification::centred);
        }
    }
#endif
public:
    explicit InstrumentDisplay(Lead& p) : synth(p) {
#if OSTF_ASTERISM
        setTitle("Oscillator shapes and FM routing");
        setDescription("Drag a waveform horizontally to morph it. The moving point follows the played voice.");
#endif
        startTimerHz(25);
    }
    ~InstrumentDisplay() override { if (dragParameter) dragParameter->endChangeGesture(); }
    void mouseDown(const juce::MouseEvent& e) override {
#if OSTF_ASTERISM
        for (int i=0;i<3;++i) if (oscillatorArea(i).contains(e.position)) {
            dragParameter=synth.state.getParameter("o"+juce::String(i+1)+"_wave");
            dragStart=dragParameter->getValue();
            dragParameter->beginChangeGesture();
            break;
        }
#else
        juce::ignoreUnused(e);
#endif
    }
    void mouseDrag(const juce::MouseEvent& e) override {
        if (dragParameter) dragParameter->setValueNotifyingHost(juce::jlimit(0.f,1.f,dragStart+e.getDistanceFromDragStartX()/150.f));
    }
    void mouseUp(const juce::MouseEvent&) override {
        if (dragParameter) dragParameter->endChangeGesture();
        dragParameter=nullptr;
    }
    void paint(juce::Graphics& g) override {
        auto r=getLocalBounds().toFloat();
        juce::ColourGradient background(juce::Colour(0xff101a26),0,0,juce::Colour(0xff202b33),r.getRight(),r.getBottom(),false);
        g.setGradientFill(background);g.fillRoundedRectangle(r,7);
        const auto frame=synth.readDisplay();
#if OSTF_ASTERISM
        for (int i=0;i<3;++i) oscillator(g,i,frame);
        r.removeFromLeft(getWidth()*.61f); routing(g,r.reduced(5,4));
#elif OSTF_KNOBBER_ORGAN
        r.reduce(14,6);caption(g,r.removeFromTop(19),"TONEWHEEL   /   Harmonic registration",amber);
        constexpr const char* ids[]{"draw16","draw53","draw8","draw4","draw223","draw2","draw135","draw113","draw1"};
        constexpr const char* feet[]{"16'","5 1/3'","8'","4'","2 2/3'","2'","1 3/5'","1 1/3'","1'"};
        float w=r.getWidth()/9;
        for (int i=0;i<9;++i) {
            auto lane=r.removeFromLeft(w).reduced(5,1);
            caption(g,lane.removeFromBottom(16),feet[i],amber);
            const float x=lane.getCentreX(), draw=synth.state.getParameter(ids[i])->getValue();
            g.setColour(juce::Colour(0xff101315));g.fillRoundedRectangle(x-5,lane.getY(),10,lane.getHeight(),3);
            g.setColour(i<2 ? amber : (i==4 || i==6 || i==7 ? violet : juce::Colours::ivory));
            g.fillRoundedRectangle(x-16,lane.getY()+draw*(lane.getHeight()-13),32,13,3);
        }
#elif OSTF_KNOBBER_PIANO
        r.reduce(14,6);caption(g,r.removeFromTop(18),"HAMMER   /   Played keys",amber);
        const int first=21, last=108;
        float w=r.getWidth()/52.f; int white=0;
        for (int k=first;k<=last;++k) {
            if (juce::MidiMessage::isMidiNoteBlack(k)) continue;
            g.setColour(held(frame,k) ? amber : juce::Colour(0xffe1dbd2));
            g.fillRoundedRectangle(r.getX()+white++*w,r.getY(),w-1,r.getHeight(),2);
        }
        white=0;
        for (int k=first;k<=last;++k) {
            if (!juce::MidiMessage::isMidiNoteBlack(k)) { ++white; continue; }
            g.setColour(held(frame,k) ? mint : juce::Colour(0xff161d26));
            g.fillRoundedRectangle(r.getX()+(white-.32f)*w,r.getY(),w*.64f,r.getHeight()*.61f,2);
        }
#elif OSTF_KNOBBER_GUITAR
        r.reduce(14,6);caption(g,r.removeFromTop(19),"FRET   /   Played pitches in standard tuning",mint);
        r.reduce(8,6);g.setColour(juce::Colour(0xff523c34));g.fillRoundedRectangle(r,4);
        const auto fret=[&](int n){return r.getX()+r.getWidth()*(1-std::exp2(-n/12.f))/.5f;};
        for (int n=0;n<=12;++n) {g.setColour(amber.withAlpha(.68f));g.drawVerticalLine(int(fret(n)),r.getY(),r.getBottom());}
        constexpr int open[]{64,59,55,50,45,40};
        for (int s=0;s<6;++s) {
            float y=r.getY()+3+(r.getHeight()-6)*s/5;
            g.setColour(juce::Colours::wheat);g.drawLine(r.getX(),y,r.getRight(),y,1.f+s*.2f);
            for (int n=0;n<=12;++n) if (held(frame,open[s]+n)) {
                const float x=n ? (fret(n-1)+fret(n))*.5f : fret(0);
                g.setColour(mint);g.fillEllipse(x-4,y-4,8,8);
            }
        }
#endif
    }
};
} // namespace knobber
