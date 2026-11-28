#include "ui/MasterAnalyzer.h"
#include "ui/ConsoleMeterFace.h"

using namespace ostfstudio::console;
namespace {
using Area=juce::Rectangle<float>;
const juce::Colour aqua{0xff80ead4}, gold{0xfff6bf78}, muted{0xffabc0ca}, grid{0xff30444e};
constexpr float floorDb=-84.f;
float heightFor(float gain) {
    return std::clamp((juce::Decibels::gainToDecibels(gain,floorDb)-floorDb)/-floorDb,0.f,1.f);
}
float frequencyX(Area a,float hz) {
    return a.getX()+a.getWidth()*std::clamp(std::log2(hz/20.f)/10.f,0.f,1.f);
}
void frequencyAxis(juce::Graphics& g,Area labels,Area plot,bool guides) {
    g.setFont(juce::FontOptions(10.f));
    for (float hz : {20.f,100.f,1000.f,10000.f,20000.f}) {
        if (labels.getWidth()<150 && (hz==100 || hz==10000)) continue;
        if (labels.getWidth()<290 && hz==10000) continue;
        const float x=frequencyX(plot,hz);
        if (guides) { g.setColour(grid); g.drawVerticalLine(juce::roundToInt(x),plot.getY(),plot.getBottom()); }
        const auto label=hz>=1000 ? juce::String(int(hz/1000))+"k" : juce::String(int(hz));
        g.setColour(muted);
        g.drawText(label,labels.withX(std::clamp(x-13.f,labels.getX(),std::max(labels.getX(),labels.getRight()-26.f))).withWidth(26),
                   juce::Justification::centred);
    }
}
void title(juce::Graphics& g,Area row,const juce::String& label) {
    g.setColour(muted); g.setFont(juce::FontOptions(11.f,juce::Font::bold));
    g.drawText(label,row,juce::Justification::centredLeft);
}
double db(double gain) { return gain>0 ? 20.*std::log10(gain) : -INFINITY; }
juce::String valueText(double v) { return std::isfinite(v) ? juce::String(v,1) : juce::String::charToString(0x2014); }
void metric(juce::Graphics& g,Area box,const juce::String& label,double value,juce::Colour colour) {
    drawLcd(g,box.toNearestInt());
    box.reduce(6,4);
    title(g,box.removeFromTop(15),label);
    g.setColour(colour); g.setFont(juce::FontOptions(std::clamp(box.getHeight(),13.f,26.f),juce::Font::bold));
    g.drawText(valueText(value),box,juce::Justification::centredLeft);
}
void historyPlot(juce::Graphics& g,Area box,const ostfstudio::MasterReadout& data,int reference) {
    drawLcd(g,box.toNearestInt());
    auto a=box.reduced(9,5);
    title(g,a.removeFromTop(17),juce::translate("Short-term loudness")+"    LUFS");
    auto scale=a.removeFromBottom(15);
    g.setFont(juce::FontOptions(10.f));g.setColour(muted);
    g.drawText("-60 s",scale,juce::Justification::centredLeft);
    g.drawText("0 s",scale,juce::Justification::centredRight);
    auto left=a.removeFromLeft(29);
    auto y=[&](float v){return a.getBottom()-a.getHeight()*std::clamp((v+60.f)/66.f,0.f,1.f);};
    for (int level : {-48,-36,-24,-12,0}) {
        g.setColour(grid); g.drawHorizontalLine(int(y(float(level))),a.getX(),a.getRight());
        g.setColour(muted); g.drawText(juce::String(level),left.withY(y(float(level))-6).withHeight(12),juce::Justification::centredLeft);
    }
    const float dash[]={4,4};
    g.setColour(gold);g.drawDashedLine({a.getX(),y(float(reference)),a.getRight(),y(float(reference))},dash,2);
    juce::Path trace;
    bool connected=false;
    const auto size=unsigned(data.shortHistory.size());
    for (unsigned i=0;i<data.historyCount;++i) {
        const auto v=data.shortHistory[(data.historyWrite+size-data.historyCount+i)%size];
        if (!std::isfinite(v)) { connected=false; continue; }
        const float x=a.getX()+a.getWidth()*float(size-data.historyCount+i)/(size-1);
        if (connected) trace.lineTo(x,y(v)); else trace.startNewSubPath(x,y(v));
        connected=true;
    }
    g.setColour(aqua); g.strokePath(trace,juce::PathStrokeType(1.7f));
}
}

void ostfstudio::console::drawSpectrumPlot(juce::Graphics& g,Area box,const SpectrumBands& bands,const SpectrumBands* held) {
    if (box.isEmpty()) return;
    drawLcd(g,box.toNearestInt());
    auto a=box.reduced(6,4);
    const bool full=a.getHeight()>88;
    if (full) {
        auto row=a.removeFromTop(18);
        title(g,row,juce::translate("Spectrum")+"    dBFS");
        if (held && row.getWidth()>330) {
            g.setColour(gold);
            g.drawText(juce::translate("Peak hold"),row,juce::Justification::centred);
        }
        const auto top=std::max_element(bands.begin(),bands.end());
        if (*top>0.0000631f && row.getWidth()>200) {
            const int hz=juce::roundToInt(20.*std::exp2(std::distance(bands.begin(),top)/3.));
            g.setColour(aqua);g.drawText(juce::String(hz)+" Hz   "+valueText(db(*top))+" dBFS",row,juce::Justification::centredRight);
        }
    }
    auto labels=a.removeFromBottom(a.getHeight()>21 ? 12.f : 0.f);
    auto left=a.removeFromLeft(full ? 26.f : 0.f);
    if (a.getWidth()<=1 || a.getHeight()<=1) return;
    frequencyAxis(g,labels.withLeft(a.getX()),a,true);
    for (int level : {-72,-48,-24,0}) {
        const float y=a.getY()+level/floorDb*a.getHeight();
        g.setColour(grid); g.drawHorizontalLine(int(y),a.getX(),a.getRight());
        if (full) {g.setColour(muted);g.drawText(juce::String(level),left.withY(y-5).withHeight(11),juce::Justification::centredLeft);}
    }
    auto trace=[&](const SpectrumBands& data) {
        juce::Path path;
        for (size_t i=0;i<data.size();++i) {
            const float x=a.getX()+i*a.getWidth()/(data.size()-1);
            const float y=a.getBottom()-heightFor(data[i])*a.getHeight();
            if (!i) path.startNewSubPath(x,y); else path.lineTo(x,y);
        }
        return path;
    };
    if (held) {g.setColour(gold.withAlpha(.82f));g.strokePath(trace(*held),juce::PathStrokeType(1.f));}
    auto line=trace(bands),fill=line;
    fill.lineTo(a.getBottomRight());fill.lineTo(a.getBottomLeft());fill.closeSubPath();
    g.setGradientFill(juce::ColourGradient(aqua.withAlpha(.78f),a.getTopLeft(),juce::Colour(0x152cb7d3),a.getBottomLeft(),false));
    g.fillPath(fill);g.setColour(aqua);g.strokePath(line,juce::PathStrokeType(full?1.8f:1.3f));
}

void SpectralHistory::push(const SpectrumBands& bands) {
    if (image.isNull()) image=juce::Image(juce::Image::RGB,int(bands.size()),depth,true);
    juce::Image::BitmapData pixels(image,juce::Image::BitmapData::writeOnly);
    const juce::Colour stops[]={juce::Colour(0xff111c27),juce::Colour(0xff234c78),juce::Colour(0xff279aa0),aqua,gold};
    for (int i=0;i<int(bands.size());++i) {
        const float v=heightFor(bands[size_t(i)])*4.f;
        const int segment=std::min(3,int(v));
        pixels.setPixelColour(i,next,stops[segment].interpolatedWith(stops[segment+1],v-segment));
    }
    next=(next+1)%depth;count=std::min(depth,count+1);
}
void SpectralHistory::draw(juce::Graphics& g,Area box) const {
    if (box.isEmpty()) return;
    drawLcd(g,box.toNearestInt());
    auto plot=box.reduced(5,3);
    if (plot.getHeight()>78) {
        auto heading=plot.removeFromTop(17);
        title(g,heading,juce::translate("Spectrogram"));
        g.setColour(muted);
        g.drawText("-84 ... 0 dBFS",heading,juce::Justification::centredRight);
    }
    auto labels=plot.removeFromBottom(12);
    const auto rect=plot.toNearestInt();
    auto segment=[&](int source,int dest,int n) {
        const int y0=rect.getY()+dest*rect.getHeight()/depth, y1=rect.getY()+(dest+n)*rect.getHeight()/depth;
        if (n>0 && y1>y0) g.drawImage(image,rect.getX(),y0,rect.getWidth(),y1-y0,0,source,image.getWidth(),n);
    };
    if (count) {
        const int start=(next-count+depth)%depth, first=std::min(count,depth-start);
        g.setColour(juce::Colours::white);
        segment(start,depth-count,first);segment(0,depth-count+first,count-first);
    }
    frequencyAxis(g,labels,plot,false);
}

MasterAnalyzer::MasterAnalyzer() {
    pages.setTitle(TRANS("Master analyzer"));pages.setComponentID("master-analysis-view");
    for (auto* label : {"Overview","Spectrum","Loudness","Stereo image"}) pages.addItem(juce::translate(label),pages.getNumItems()+1);
    target.setTitle(TRANS("Loudness reference"));target.setComponentID("master-analysis-target");
    for (int lu : {9,12,14,16,18,20,23,24}) target.addItem(juce::String(-lu)+" LUFS",lu);
    hold.setClickingTogglesState(true);hold.setComponentID("master-analysis-freeze");
    hold.setTooltip(TRANS("Hold this display while audio continues"));
    resetPeaks.setComponentID("master-analysis-clear-peaks");
    resetPeaks.setTooltip(TRANS("Restart the amber spectrum peak trace"));
    resetPeaks.onClick=[this]{maxima=bands;repaint(display);};
    for (juce::Component* c : std::initializer_list<juce::Component*>{&pages,&target,&hold,&resetPeaks}) addAndMakeVisible(c);
    configure(overview,-18);
    pages.onChange=target.onChange=[this] { resized();repaint(); if(onSettings) onSettings(view(),reference()); };
    hold.onClick=[this]{resized();repaint();};
}
void MasterAnalyzer::configure(int mode,int ref) {
    pages.setSelectedId(mode>=overview && mode<=stereo ? mode : overview,juce::dontSendNotification);
    target.setSelectedId(ref>=-24 && ref<=-9 && target.indexOfItemId(-ref)>=0 ? -ref : 18,juce::dontSendNotification);
    resized();repaint();
}
void MasterAnalyzer::resized() {
    display=getLocalBounds().reduced(2);
    auto row=display.removeFromTop(27);
    hold.setBounds(row.removeFromRight(std::min(68,row.getWidth()/4)).reduced(1));
    target.setVisible(view()==overview || view()==loudness);
    if (target.isVisible()) target.setBounds(row.removeFromRight(std::min(105,row.getWidth()/2)).reduced(1));
    resetPeaks.setVisible(view()==frequency);
    resetPeaks.setEnabled(!hold.getToggleState());
    if (resetPeaks.isVisible()) resetPeaks.setBounds(row.removeFromRight(std::min(103,row.getWidth()/2)).reduced(1));
    pages.setBounds(row.reduced(1)); display.removeFromTop(3);
}
void MasterAnalyzer::update(const ostfstudio::MasterReadout& readout) {
    if (!hold.getToggleState()) {frame=readout;if(isShowing()) repaint(display);}
}
void MasterAnalyzer::setBands(const SpectrumBands& current) {
    if (!needsBands()) return;
    bands=current;history.push(current);
    for (size_t i=0;i<bands.size();++i) maxima[i]=std::max(maxima[i],bands[i]);
    if(isShowing()) repaint(display);
}
void MasterAnalyzer::clear() {
    frame={};bands={};maxima={};history.clear();hold.setToggleState(false,juce::dontSendNotification);resized();repaint();
}
void MasterAnalyzer::paint(juce::Graphics& g) {
    auto a=display.toFloat();
    if (a.isEmpty()) return;
    const auto& v=frame.levels;
    const double tp=db(std::max(v.maxTruePeak[0],v.maxTruePeak[1]));
    auto row=[&](auto c1, double v1,auto c2,double v2,auto c3,double v3) {
        auto cells=a.removeFromTop(std::min(61.f,a.getHeight()*.24f));
        const float w=cells.getWidth()/3;
        metric(g,cells.removeFromLeft(w).reduced(1,2),c1,v1,aqua);
        metric(g,cells.removeFromLeft(w).reduced(1,2),c2,v2,gold);
        metric(g,cells.reduced(1,2),c3,v3,aqua);
    };
    if(view()==stereo) {
        const double l=v.rms[0],r=v.rms[1];
        const auto cross=v.hasCorrelation ? l*r*v.correlation : 0.;
        const double mid=.25*(l*l+r*r+2.*cross),side=.25*(l*l+r*r-2.*cross);
        row("MID  dBFS",db(std::sqrt(std::max(0.,mid))),"SIDE  dBFS",db(std::sqrt(std::max(0.,side))),
            juce::translate("Correlation"),v.hasCorrelation?v.correlation:-INFINITY);
        auto phase=a.removeFromTop(a.getHeight()*.57f);
        drawPhaseScope(g,phase.reduced(1,2),frame);
        auto needles=a.removeFromBottom(std::min(121.f,a.getHeight()*.52f));
        drawStereoWave(g,a.reduced(1,2),frame);
        drawChannelVu(g,needles.reduced(1,2),frame.vu,2,"VU");
        return;
    }
    if(view()==frequency) {
        auto spectrum=a.removeFromTop(a.getHeight()*.56f);
        drawSpectrumPlot(g,spectrum.reduced(1,2),bands,&maxima);
        history.draw(g,a.reduced(1,2));
        return;
    }
    row("I   LUFS",v.integrated,"MAX   dBTP",tp,juce::translate("Target delta")+"   LU",v.integrated-reference());
    if(view()==loudness) {
        row("M   LUFS",v.momentary,"S   LUFS",v.shortTerm,"PLR   dB",tp-v.integrated);
        row("L   dBTP",db(v.currentTruePeak[0]),"R   dBTP",db(v.currentTruePeak[1]),"RMS   dBFS",db(std::max(v.rms[0],v.rms[1])));
    } else {
        auto top=a.removeFromTop(a.getHeight()*.59f);
        drawSpectrumPlot(g,top.reduced(1,2),bands,&maxima);
    }
    historyPlot(g,a.reduced(1,2),frame,reference());
}
