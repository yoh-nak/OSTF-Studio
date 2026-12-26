#include "SelectionToolProcessor.h"
#include "SectionToolPanel.h"
#include "SequenceOptions.h"
#include "../StudioToolEditor.h"
#include <span>
#include <utility>

namespace {
using namespace juce;
using namespace ostfstudio::tools;
namespace seq=ostfstudio::tools::sequence;
using Theme=ostfstudio::console::ToolPalette;

class ShapeEditor final : public Component, public SettableTooltipClient {
public:
    explicit ShapeEditor(const ostfstudio::console::Finish& finish):palette(finish) {
        setTitle(toolText("Phrase contour","フレーズの形状"));
    }

    void load(const seq::Settings& source) {
        config=source;
        setTooltip(toolText("Drag the five points to shape density and velocity.",
                            "5つの点をドラッグして発音密度と強弱を調整します。"));
        repaint();
    }

    void select(seq::Shape shape) {
        config.shape=shape;
        config.customShape=false;
        repaint();
    }

    enum class Transform { reverse,invert,smooth,random };
    void transform(Transform operation,std::uint32_t seed=0) {
        capturePoints();
        auto points=config.shapePoints;
        switch (operation) {
            case Transform::reverse: std::reverse(points.begin(),points.end()); break;
            case Transform::invert: for (auto& point:points) point=-point; break;
            case Transform::smooth:
                for (size_t i=1;i+1<points.size();++i)
                    points[i]=(config.shapePoints[i-1]+2*config.shapePoints[i]+config.shapePoints[i+1])/4;
                break;
            case Transform::random: {
                std::mt19937 rng(seed);
                for (auto& point:points) point=int(rng()%151)-75;
                break;
            }
        }
        config.shapePoints=points;
        repaint();
        if (changed) changed();
    }

    const seq::Settings& settings() const {return config;}
    std::function<void()> changed;

    void paint(Graphics& g) override {
        g.setColour(palette.surface);
        g.fillRoundedRectangle(getLocalBounds().toFloat(),5.f);
        const auto frame=plot();
        if (frame.isEmpty()) return;
        g.setColour(palette.outline.withAlpha(.48f));
        g.drawHorizontalLine(roundToInt(frame.getCentreY()),frame.getX(),frame.getRight());
        Path path;
        for (int i=0;i<=64;++i) {
            const auto unit=i/64.;
            const auto p=Point<float>{frame.getX()+float(unit)*frame.getWidth(),
                frame.getCentreY()-float(seq::contour(config,unit))*frame.getHeight()*.5f};
            if (i==0) path.startNewSubPath(p); else path.lineTo(p);
        }
        g.setColour(palette.accent);
        g.strokePath(path,PathStrokeType(2.f));
        for (size_t i=0;i<config.shapePoints.size();++i) {
            const auto t=double(i)/(config.shapePoints.size()-1);
            const auto x=frame.getX()+float(t)*frame.getWidth();
            const auto y=frame.getCentreY()-float(seq::contour(config,t))*frame.getHeight()*.5f;
            g.fillEllipse(x-4,y-4,8,8);
        }
    }

    void mouseDown(const MouseEvent& event) override {
        const auto frame=plot();
        if (frame.isEmpty()) return;
        capturePoints();
        const auto width=frame.getWidth()/float(config.shapePoints.size()-1);
        dragged=std::clamp(roundToInt((event.position.x-frame.getX())/width),0,int(config.shapePoints.size())-1);
        mouseDrag(event);
    }

    void mouseDrag(const MouseEvent& event) override {
        const auto frame=plot();
        if (dragged<0 || frame.isEmpty()) return;
        config.shapePoints[size_t(dragged)]=std::clamp(roundToInt(200*(frame.getCentreY()-event.position.y)/frame.getHeight()),-100,100);
        repaint();
    }

    void mouseUp(const MouseEvent&) override {
        if (dragged<0) return;
        dragged=-1;
        if (changed) changed();
    }

private:
    void capturePoints() {
        if (config.customShape) return;
        for (size_t i=0;i<config.shapePoints.size();++i)
            config.shapePoints[i]=roundToInt(100.*seq::contour(config.shape,double(i)/(config.shapePoints.size()-1)));
        config.customShape=true;
    }

    Rectangle<float> plot() const {return getLocalBounds().toFloat().reduced(16,12);}
    Theme palette;
    seq::Settings config;
    int dragged=-1;
};

class Sequence final : public SelectionToolProcessor<sequenceNotes> {
public:
    Sequence():SelectionToolProcessor("Sequence Generator") {}
    AudioProcessorEditor* createEditor() override;
};

class Editor final : public ostfstudio::StudioToolEditor, private Timer {
public:
    explicit Editor(Sequence& processor):StudioToolEditor(processor),proc(processor),shapeEditor(face) {
        for (auto* component:std::initializer_list<Component*>{&title,&instrument,&sections,&takeHeading,&banks,&ideas,&views,&shapes,
            &shapeHeading,&shapeEditor,&message,&resolve,&lockSeed,&loop,&follow,&mix,&genrePreset})
            addAndMakeVisible(component);
        title.setText("Sequence Generator",dontSendNotification);
        title.setFont(FontOptions(23.f,Font::bold));
        instrument.setJustificationType(Justification::centredRight);
        sections.setTitle(toolText("Song sections","曲の構成"));
        sections.setComponentID("sequence-section");
        takeHeading.setText(toolText("Takes","テイク"),dontSendNotification);
        takeHeading.setFont(FontOptions(14.f,Font::bold));
        banks.setTitle(toolText("Section takes","構成のテイク"));
        banks.setComponentID("sequence-bank");
        banks.changed=[this](int i){if (isPositiveAndBelow(i,bankIds.size())) run("bank",bankIds[i]);};
        ideas.setTitle(toolText("Phrase ideas","フレーズ候補"));
        ideas.setComponentID("sequence-ideas");
        ideas.changed=[this](int id){run("candidate",String(id));};
        views.setItems({{0,toolText("Shape","形状"),TabGlyph::rise},{1,toolText("Musical","音楽設定"),TabGlyph::notes},
                        {2,toolText("Advanced","詳細"),TabGlyph::offset},{3,toolText("Phrase","フレーズ"),TabGlyph::pulse}});
        views.setTitle(toolText("Generator controls","生成設定"));
        views.setComponentID("sequence-view");
        views.select(0);
        views.changed=[this](int i){page=i;views.select(i);resized();};
        shapes.setItems({{0,toolText("Level","一定"),TabGlyph::even},{1,toolText("Rise","上昇"),TabGlyph::rise},
            {2,toolText("Fall","下降"),TabGlyph::fall},{3,toolText("Arch","山型"),TabGlyph::blend},
            {4,toolText("Wave","波型"),TabGlyph::pulse}});
        shapes.setTitle(toolText("Shape presets","形状プリセット"));
        shapes.changed=[this](int i){shapeEditor.select(seq::Shape(i));updateShape();persist();};
        shapeEditor.changed=[this]{updateShape();persist();};

        const auto saved=proc.settings.read();
        const auto options=seq::fromOptions(saved);
        shapeEditor.load(options);
        updateShape();
        addChoices(mode,0,"Mode","生成方式",{"Arpeggio","Step","Chord pulse","Motif","Hybrid"},int(options.mode));
        addChoices(pitch,1,"Pitch pattern","音高パターン",StringArray(seq::pitchNames.data(),int(seq::pitchNames.size())),options.pitchPattern);
        StringArray patterns;
        for (const auto& entry:seq::rhythms) patterns.add(entry.name);
        addChoices(rhythm,2,"Rhythm pattern","リズムパターン",patterns,options.rhythmPattern);
        addSlider(rate,3,"Steps / quarter","4分音符あたりのステップ",1,12,options.subdivision);
        addSlider(motif,4,"Motif beats","モチーフの拍数",1,8,options.motifBeats);
        addSlider(octave,5,"Octave","オクターブ",1,7,options.octave);
        addSlider(inversion,6,"Inversion","転回",0,3,options.inversion);
        addSlider(density,7,"Density %","密度 %",0,200,options.density);
        addSlider(gate,8,"Gate %","ゲート %",5,100,options.gate);
        addSlider(swing,9,"Swing %","スウィング %",0,50,options.swing);
        addSlider(complexity,10,"Complexity %","複雑さ %",0,100,options.complexity);
        addSlider(ratchet,11,"Ratchet","ラチェット",1,4,options.ratchet);
        addSlider(chance,12,"Chance %","発音確率 %",0,100,options.chance);
        addSlider(humanize,13,"Velocity variation","ベロシティの揺れ",0,30,options.humanize);
        addSlider(scatterAmount,15,"Timing scatter %","タイミングの揺れ %",0,100,int(saved.getProperty("scatter",35)));
        addSlider(seed,14,"Seed","シード",1,999999,std::clamp(int(saved.getProperty("seed",1)),1,999999));
        addChoices(role,16,"Section role","構成ロール",
            {toolText("Automatic","構成から自動"),toolText("Opening","導入"),toolText("Groove","グルーヴ"),
             toolText("Build","盛り上げ"),toolText("Peak","ピーク"),toolText("Contrast","対比"),toolText("Closing","余韻")},int(options.role));
        addChoices(retrigger,17,"Restart phase","パターンの再始動",
            {toolText("Chord","コード"),toolText("Bar","小節"),toolText("Section","構成"),toolText("Free run","曲全体で継続")},int(options.retrigger));
        addChoices(endingLogic,18,"Ending","フレーズの終止",
            {toolText("Automatic","自動"),toolText("Resolve","解決"),toolText("Lift","上昇"),toolText("Loop","ループへ接続"),
             toolText("Open","余韻を残す"),toolText("Off","処理なし")},int(options.ending));
        addChoices(voicing,19,"Voicing","ボイシング",
            {toolText("Close","密集"),toolText("Open","開離"),toolText("Wide","広い音域"),toolText("Smooth","近い音へ接続")},int(options.voicing));
        const StringArray cycleLabels{toolText("Automatic","自動"),"4","5","6","7","8","12","16"};
        addChoices(pitchCycle,20,"Pitch cycle","音高周期",cycleLabels,cycleId(options.pitchCycle)-1);
        addChoices(rhythmCycle,21,"Rhythm cycle","リズム周期",cycleLabels,cycleId(options.rhythmCycle)-1);
        addSlider(lowPitch,22,"MIDI pitch minimum","最低MIDI音高",0,127,options.lowPitch);
        addSlider(highPitch,23,"MIDI pitch maximum","最高MIDI音高",0,127,options.highPitch);
        lowPitch.onValueChange=[this] {
            if (lowPitch.getValue()>highPitch.getValue()) highPitch.setValue(lowPitch.getValue(),dontSendNotification);
            persist();
        };
        highPitch.onValueChange=[this] {
            if (highPitch.getValue()<lowPitch.getValue()) lowPitch.setValue(highPitch.getValue(),dontSendNotification);
            persist();
        };
        addSlider(passing,24,"Passing tones %","経過音 %",0,60,options.passing);
        addSlider(shapeStrength,25,"Contour strength %","輪郭の強さ %",0,100,options.shapeStrength);
        for (auto* button:{&reverseShape,&invertShape,&smoothShape,&randomShape}) addAndMakeVisible(button);
        reverseShape.setButtonText(toolText("Reverse","左右反転"));
        invertShape.setButtonText(toolText("Invert","上下反転"));
        smoothShape.setButtonText(toolText("Smooth","平滑化"));
        randomShape.setButtonText(toolText("Randomize","ランダム"));
        reverseShape.onClick=[this]{shapeEditor.transform(ShapeEditor::Transform::reverse);};
        invertShape.onClick=[this]{shapeEditor.transform(ShapeEditor::Transform::invert);};
        smoothShape.onClick=[this]{shapeEditor.transform(ShapeEditor::Transform::smooth);};
        randomShape.onClick=[this]{shapeEditor.transform(ShapeEditor::Transform::random,
            std::uint32_t(lockSeed.getToggleState()?int(seed.getValue()):Random::getSystemRandom().nextInt()));};
        seed.setEnabled(bool(saved["seedLock"]));
        toggle(lockSeed,"Lock seed","シード固定",bool(saved["seedLock"]));
        lockSeed.onClick=[this]{seed.setEnabled(lockSeed.getToggleState());persist();};
        toggle(resolve,"Resolve final note","最後の音をルートへ",options.resolve);
        toggle(loop,"Loop","ループ",bool(saved.getProperty("loop",false)));
        toggle(follow,"Follow playhead","再生位置に追従",bool(saved.getProperty("follow",true)));
        toggle(mix,"Play with DAW","DAW全体で再生",bool(saved["mix"]));
        mix.onClick=[this]{persist();updatePlayButtons();};
        loop.setTooltip(toolText("Use this loop setting on the next playback.","次の再生からこの設定を使います。"));
        genrePreset.setButtonText(toolText("Use project genre","曲のジャンルから設定"));
        genrePreset.onClick=[this]{loadGenre();};

        addButton(cursor,"Cursor section","現在位置の構成","cursor");
        addButton(generate,"Generate section","構成を生成","generate");
        addButton(generateSong,"Generate whole song","全体を生成","generateSong");
        addButton(compare,"Compare 4 ideas","4案を比較","compare");
        addButton(useIdea,"Use in selected take","選択中のテイクで使う","useIdea");
        addButton(dismissIdeas,"Close ideas","比較を閉じる","dismissIdeas");
        addButton(listen,"Play section","構成を再生","listen");
        addButton(listenSong,"Play whole song","全体を再生","listenSong");
        addButton(stop,"Stop","停止","stop");
        addButton(newTake,"Empty take","空のテイク","newTake");
        addButton(copyTake,"Duplicate take","テイクを複製","copyTake");
        addButton(adoptTake,"Choose production take","本番採用","adoptTake");
        addButton(deleteTake,"Delete unused take","未採用を削除","deleteTake");
        deleteTake.onClick=[this] {
            const auto selected=state;
            Component::SafePointer<Editor> safe(this);
            AlertWindow::showAsync(MessageBoxOptions().withIconType(MessageBoxIconType::WarningIcon)
                .withTitle(toolText("Delete take?","テイクを削除しますか？"))
                .withMessage(toolText("This removes the selected unused take from the track. You can undo this in Studio.",
                    "選択した未採用テイクをトラックから削除します。Studioで取り消せます。"))
                .withButton(MessageBoxButtonOptions(toolText("Delete","削除"),1).withRole(MessageBoxButtonRole::destroy))
                .withButton(MessageBoxButtonOptions(toolText("Cancel","キャンセル"),0)
                    .withRole(MessageBoxButtonRole::cancel).withPreferredAction(true))
                .withAssociatedComponent(this),[safe,selected](int result) {
                    if (safe && result==1 && safe->samePhrase(selected)) safe->run("deleteTake");
                });
        };
        addButton(vary,"Variation","変奏","variation");
        addButton(scatter,"Scatter timing","タイミングを散らす","scatter");
        addButton(revoice,"Octave voicing","音域を調整","revoice");
        addButton(ending,"Resolve ending","終止音を調整","ending");
        for (auto* button:{&generate,&adoptTake})
            button->setColour(TextButton::buttonColourId,findColour(TextButton::buttonOnColourId));
        setResizable(true,true);
        setResizeLimits(770,640,INT_MAX,INT_MAX);
        setSize(1040,755);
        run("status");
        startTimerHz(15);
    }

    void resized() override {
        auto area=getLocalBounds().reduced(15,10);
        auto row=area.removeFromTop(32);
        instrument.setBounds(row.removeFromRight(row.getWidth()/2));
        title.setBounds(row);
        row=area.removeFromTop(36);
        cursor.setBounds(row.removeFromRight(130).reduced(2,4));
        sections.setBounds(row);
        row=area.removeFromTop(36);
        listen.setBounds(row.removeFromLeft(119).reduced(2,3));
        listenSong.setBounds(row.removeFromLeft(126).reduced(2,3));
        stop.setBounds(row.removeFromLeft(69).reduced(2,3));
        loop.setBounds(row.removeFromLeft(86).reduced(4,1));
        follow.setBounds(row.removeFromLeft(150).reduced(4,1));
        mix.setBounds(row.removeFromLeft(144).reduced(4,1));
        songStrip=area.removeFromTop(20).reduced(2,2);
        area.removeFromTop(5);
        row=area.removeFromTop(32);
        adoptTake.setBounds(row.removeFromRight(114).reduced(2,1));
        deleteTake.setBounds(row.removeFromRight(113).reduced(2,1));
        copyTake.setBounds(row.removeFromRight(117).reduced(2,1));
        newTake.setBounds(row.removeFromRight(98).reduced(2,1));
        takeHeading.setBounds(row.removeFromLeft(58));
        banks.setBounds(row.reduced(1,0));
        row=area.removeFromTop(32);
        ending.setBounds(row.removeFromRight(104).reduced(2,1));
        revoice.setBounds(row.removeFromRight(104).reduced(2,1));
        vary.setBounds(row.removeFromRight(86).reduced(2,1));
        scatter.setBounds(row.removeFromRight(147).reduced(2,1));
        const bool hasIdeas=state["candidates"].size()>0;
        for (auto* control:std::initializer_list<Component*>{&ideas,&useIdea,&dismissIdeas}) control->setVisible(hasIdeas);
        if (hasIdeas) {
            row=area.removeFromTop(32);
            dismissIdeas.setBounds(row.removeFromRight(114).reduced(2,1));
            useIdea.setBounds(row.removeFromRight(170).reduced(2,1));
            ideas.setBounds(row.reduced(1,0));
        }

        message.setBounds(area.removeFromBottom(26).reduced(4,1));
        const auto controlsHeight=page==0?std::clamp(area.getHeight()/2,212,300):page==3?213:194;
        auto lower=area.removeFromBottom(controlsHeight);
        roll=area.reduced(2,6);
        row=lower.removeFromTop(34);
        generateSong.setBounds(row.removeFromRight(140).reduced(2,2));
        compare.setBounds(row.removeFromRight(125).reduced(2,2));
        generate.setBounds(row.removeFromRight(132).reduced(2,2));
        views.setBounds(row.reduced(1,1));

        for (size_t i=0;i<controls.size();++i) {
            captions[i].setVisible(false);
            controls[i]->setVisible(false);
        }
        const auto commonWidth=lower.getWidth()/3;
        auto common=lower.removeFromTop(44);
        for (size_t i=0;i<3;++i) {
            auto cell=common.removeFromLeft(commonWidth).reduced(4,2);
            captions[i].setBounds(cell.removeFromTop(17));controls[i]->setBounds(cell);
            captions[i].setVisible(true);controls[i]->setVisible(true);
        }
        for (auto* c:std::initializer_list<Component*>{&shapeHeading,&shapes,&shapeEditor,&genrePreset,&reverseShape,&invertShape,&smoothShape,&randomShape}) c->setVisible(page==0);
        resolve.setVisible(page==1);lockSeed.setVisible(page==2);
        if (page==0) {
            auto shapeBar=lower.removeFromTop(35);
            genrePreset.setBounds(shapeBar.removeFromRight(155).reduced(2,3));
            shapes.setBounds(shapeBar);
            auto shapeActions=lower.removeFromTop(28);
            for (auto* button:{&randomShape,&smoothShape,&invertShape,&reverseShape})
                button->setBounds(shapeActions.removeFromRight(96).reduced(2,2));
            shapeHeading.setBounds(shapeActions.reduced(3,0));
            shapeEditor.setBounds(lower.reduced(2,2));
        } else {
            static constexpr std::array<int,5> musical{3,4,5,7,8};
            static constexpr std::array<int,8> advanced{6,9,10,11,12,13,14,15};
            static constexpr std::array<int,10> phrase{16,17,18,19,20,21,22,23,24,25};
            const auto settings=page==1?std::span<const int>(musical):page==2?std::span<const int>(advanced):
                std::span<const int>(phrase);
            const auto width=lower.getWidth()/4;
            for (size_t i=0;i<settings.size();++i) {
                if (i%4==0) row=lower.removeFromTop(44);
                const auto j=size_t(settings[i]);
                auto box=row.removeFromLeft(width).reduced(4,2);
                captions[j].setVisible(true);controls[j]->setVisible(true);
                captions[j].setBounds(box.removeFromTop(17));
                controls[j]->setBounds(box);
            }
            if (page!=3) (page==1?resolve:lockSeed).setBounds(lower.removeFromTop(28).removeFromLeft(190));
        }
    }

    void paint(Graphics& g) override {
        StudioToolEditor::paint(g);
        const Theme palette(face);
        paintSong(g,palette);
        if (roll.isEmpty()) return;
        g.setColour(palette.surface);
        g.fillRoundedRectangle(roll.toFloat(),5.f);
        const auto grid=rollGrid();
        auto headings=roll.reduced(6).withTrimmedLeft(46);
        const auto numbers=headings.removeFromTop(18);
        const auto ruler=headings.removeFromTop(24);
        const auto area=grid.area;
        const auto keys=area.withX(area.getX()-46).withWidth(46);
        const auto span=grid.span;
        const auto x=[&](int64 tick){return grid.x(tick);};
        const auto* notes=state["notes"].getArray();
        const int low=grid.low,high=grid.high;
        const float row=grid.row();
        static constexpr const char* pitches[]{"C","C#","D","D#","E","F","F#","G","G#","A","A#","B"};
        g.setFont(12.f);
        for (int midi=std::max(0,low);midi<=std::min(127,high);++midi) {
            const auto y=area.getY()+(high-midi)*row;
            const auto pc=midi%12;
            const bool black=pc==1 || pc==3 || pc==6 || pc==8 || pc==10;
            g.setColour(black?palette.background.withAlpha(.56f):palette.control.withAlpha(.42f));
            g.fillRect(Rectangle<float>{float(keys.getX()),y,float(keys.getWidth()+area.getWidth()),std::max(1.f,row-1.f)});
            if ((pc==0 || pc==5) && row>9.f) {
                g.setColour(ostfstudio::console::controlText.withAlpha(.82f));
                g.drawText(String(pitches[pc])+String(midi/12-1),Rectangle<float>{float(keys.getX()+4),y,float(keys.getWidth()-4),row},
                           Justification::centredLeft);
            }
        }
        if (const auto* bars=state["measures"].getArray()) for (const auto& bar:*bars) {
            const auto start=x(bar["at"]);
            g.setColour(palette.outline.withAlpha(.64f));
            g.drawVerticalLine(roundToInt(start),float(numbers.getY()),float(area.getBottom()));
            g.setColour(ostfstudio::console::controlText);
            g.drawText(bar["number"].toString(),Rectangle<float>{start+4,float(numbers.getY()),24.f,float(numbers.getHeight())},
                       Justification::centredLeft);
        }
        if (const auto* chords=state["chords"].getArray()) for (const auto& chord:*chords) {
            const auto start=x(chord["at"]),end=x(chord["end"]);
            g.setColour(palette.selected);
            g.fillRoundedRectangle(start,float(ruler.getY()),std::max(0.f,end-start-1),float(ruler.getHeight()),3.f);
            g.setColour(ostfstudio::console::controlText);
            g.drawFittedText(chord["label"].toString(),Rectangle<float>{start+4,float(ruler.getY()),
                             std::max(0.f,end-start-8),float(ruler.getHeight())}.toNearestInt(),Justification::centredLeft,1);
        }
        if (!notes || notes->isEmpty()) {
            g.setColour(ostfstudio::console::controlText.withAlpha(.81f));
            g.drawText(toolText("Double-click to add a note, or generate a phrase.","ダブルクリックでノートを追加するか、フレーズを生成できます。"),
                       area,Justification::centred);
        } else for (const auto& note:*notes) {
            const auto start=x(note[0]),end=x(note[1]);
            const auto y=area.getY()+row*(high-int(note[2]));
            g.setColour(palette.accent.withMultipliedAlpha(.42f+.58f*float(int(note[3]))/127.f));
            g.fillRoundedRectangle(start,y+1.f,std::max(1.f,end-start-1.f),std::clamp(row-2.f,1.f,13.f),1.f);
        }
        const auto local=playhead-int64(state["start"]);
        if (playhead>=0 && local>=0 && local<span) {
            g.setColour(Colours::wheat);
            g.drawVerticalLine(roundToInt(x(local)),float(numbers.getY()),float(area.getBottom()));
        }
    }

    void mouseDown(const MouseEvent& event) override {
        const auto grid=rollGrid();
        if (!bool(state["canEditRoll"]) || !grid.area.contains(event.getPosition())) return;
        const int hit=hitNote(grid,event.getPosition());
        if (event.mods.isPopupMenu()) {
            if (hit>=0) sendRollEdit("rollErase",hit,0,0,0);
        } else if (hit>=0 && event.mods.isLeftButtonDown()) {
            dragIndex=hit;
            dragNote=state["notes"][hit];
            dragContext=state;
        }
    }

    void mouseUp(const MouseEvent& event) override {
        const auto index=std::exchange(dragIndex,-1);
        if (index<0 || !event.mouseWasDraggedSinceMouseDown() || !samePhrase(dragContext)) return;
        const auto grid=rollGrid();
        const auto step=snapStep();
        const auto length=int64(dragNote[1])-int64(dragNote[0]);
        if (length<1 || length>grid.span) return;
        const auto difference=double(event.getDistanceFromDragStartX())*grid.span/std::max(1,grid.area.getWidth());
        const auto at=std::clamp(int64(dragNote[0])+int64(std::llround(difference/step))*step,int64(0),grid.span-length);
        const auto pitch=std::clamp(int(dragNote[2])-roundToInt(event.getDistanceFromDragStartY()/std::max(1.f,grid.row())),0,127);
        if (at!=int64(dragNote[0]) || pitch!=int(dragNote[2])) sendRollEdit("rollMove",index,at,pitch,0);
    }

    void mouseDoubleClick(const MouseEvent& event) override {
        const auto grid=rollGrid();
        if (!event.mods.isLeftButtonDown() || !bool(state["canEditRoll"]) || !grid.area.contains(event.getPosition())
            || hitNote(grid,event.getPosition())>=0) return;
        const auto step=snapStep();
        const auto at=std::min(grid.span-1,grid.tick(event.x)/step*step);
        const auto pitch=std::clamp(grid.high-int((event.y-grid.area.getY())/std::max(.01f,grid.row())),0,127);
        const auto length=std::min(grid.span-at,std::max(int64(1),step*int(gate.getValue())/100));
        sendRollEdit("rollInsert",-1,at,pitch,length);
    }

private:
    struct RollGrid {
        Rectangle<int> area;
        int low=55,high=74;
        int64 span=1;
        float row() const {return float(area.getHeight())/(high-low+1);}
        float x(int64 at) const {return float(area.getX()+area.getWidth()*double(at)/span);}
        int64 tick(int xPos) const {return int64(double(xPos-area.getX())*span/std::max(1,area.getWidth()));}
    };

    RollGrid rollGrid() const {
        RollGrid grid{roll.reduced(6).withTrimmedTop(42).withTrimmedLeft(46)};
        grid.span=std::max<int64>(1,state["span"]);
        if (const auto* notes=state["notes"].getArray())
            for (const auto& note:*notes) {
                grid.low=std::min(grid.low,int(note[2])-1);
                grid.high=std::max(grid.high,int(note[2])+1);
            }
        return grid;
    }

    int hitNote(const RollGrid& grid,Point<int> position) const {
        const auto* notes=state["notes"].getArray();
        if (!notes) return -1;
        const auto row=grid.row();
        for (int i=notes->size();--i>=0;) {
            const auto& note=notes->getReference(i);
            const auto start=grid.x(note[0]);
            const auto top=grid.area.getY()+(grid.high-int(note[2]))*row;
            if (Rectangle<float>{start,top,std::max(2.f,grid.x(note[1])-start),row}.contains(position.toFloat())) return i;
        }
        return -1;
    }

    int64 snapStep() const {return std::max<int64>(1,int64(state["ppq"])/std::max(1,int(rate.getValue())));}

    bool samePhrase(const var& other) const {
        return state["section"]==other["section"] && state["bank"]==other["bank"]
            && state["revision"]==other["revision"] && state["candidate"]==other["candidate"] && state["notes"]==other["notes"];
    }

    void updatePlayButtons() {
        const bool withDaw=mix.getToggleState() && !state.isVoid();
        listen.setEnabled(withDaw || (bool(state["ready"]) && state["notes"].size()>0));
        listenSong.setEnabled(withDaw || (bool(state["ready"]) && bool(state["anyNotes"])));
    }

    void sendRollEdit(String action,int note,int64 at,int pitch,int64 length) {
        const auto response=send(toolObject({{"action",action},{"section",state["section"]},{"bank",state["bank"]},
            {"revision",state["revision"]},{"note",note},{"at",at},{"pitch",pitch},{"length",length}}));
        if (response.hasProperty("error")) message.setText(response["error"].toString(),dontSendNotification);
        else run("status");
    }

    Sequence& proc;
    Label title,instrument,message,shapeHeading,takeHeading;
    ToolTabs sections,banks,views,shapes,ideas;
    ShapeEditor shapeEditor;
    ComboBox mode,pitch,rhythm,role,retrigger,endingLogic,voicing,pitchCycle,rhythmCycle;
    Slider rate,motif,octave,inversion,density,gate,swing,complexity,ratchet,chance,humanize,seed,scatterAmount,lowPitch,highPitch,passing,shapeStrength;
    ToggleButton resolve,lockSeed,loop,follow,mix;
    TextButton cursor,generate,generateSong,compare,listen,listenSong,stop,adoptTake,deleteTake,newTake,copyTake,vary,scatter,revoice,ending,genrePreset,useIdea,dismissIdeas,reverseShape,invertShape,smoothShape,randomShape;
    std::array<Label,26> captions;
    std::array<Component*,26> controls{};
    var state;
    StringArray sectionIds,bankIds;
    Rectangle<int> roll,songStrip;
    static constexpr std::array<int,8> cycles{0,4,5,6,7,8,12,16};
    static int cycleId(int value) {
        const auto found=std::find(cycles.begin(),cycles.end(),value);
        return found==cycles.end()?1:int(found-cycles.begin())+1;
    }
    int page=0, timerCount=0;
    int64 playhead=-1;
    bool playing=false;
    int dragIndex=-1;
    var dragNote,dragContext;

    void paintSong(Graphics& g,const Theme& palette) {
        const auto* items=state["sections"].getArray();
        if (!items || items->isEmpty() || songStrip.isEmpty()) return;
        int64 length=1;
        for (const auto& item:*items) length=std::max(length,int64(item["end"]));
        const auto x=[&](int64 tick){return float(songStrip.getX()+songStrip.getWidth()*double(tick)/length);};
        for (const auto& item:*items) {
            auto colour=bool(item["populated"])?palette.selected:palette.control;
            if (item["id"]==state["section"]) colour=colour.interpolatedWith(palette.accent,.25f);
            const auto start=x(item["at"]),end=x(item["end"]);
            g.setColour(colour);
            g.fillRoundedRectangle(start,float(songStrip.getY()),std::max(1.f,end-start-1.f),float(songStrip.getHeight()),2.f);
        }
        if (playhead>=0) {
            g.setColour(Colours::wheat);
            g.drawVerticalLine(roundToInt(x(playhead)),float(songStrip.getY()),float(songStrip.getBottom()));
        }
    }

    void updateShape() {
        const auto& s=shapeEditor.settings();
        shapes.select(s.customShape?-1:int(s.shape));
        shapeHeading.setText(s.customShape?toolText("Custom contour","カスタム形状"):
                                           toolText("Phrase contour","フレーズの形状"),dontSendNotification);
    }

    void addButton(TextButton& button,const char* en,const char* ja,const char* action) {
        button.setButtonText(toolText(en,ja));
        button.setComponentID("sequence-"+String(action));
        button.onClick=[this,action]{run(action);};
        addAndMakeVisible(button);
    }
    void toggle(ToggleButton& button,const char* en,const char* ja,bool checked) {
        button.setButtonText(toolText(en,ja));
        button.setToggleState(checked,dontSendNotification);
        button.onClick=[this]{persist();};
    }
    void addChoices(ComboBox& box,size_t index,const char* en,const char* ja,const StringArray& labels,int selected) {
        addControl(box,index,en,ja);
        box.addItemList(labels,1);
        box.setSelectedId(selected+1,dontSendNotification);
        box.onChange=[this]{persist();};
    }
    void addSlider(Slider& slider,size_t index,const char* en,const char* ja,int low,int high,int value) {
        addControl(slider,index,en,ja);
        slider.setSliderStyle(Slider::LinearHorizontal);
        slider.setTextBoxStyle(Slider::TextBoxRight,false,54,22);
        slider.setRange(low,high,1);
        slider.setValue(value,dontSendNotification);
        slider.onValueChange=[this]{persist();};
    }
    void addControl(Component& control,size_t index,const char* en,const char* ja) {
        captions[index].setText(toolText(en,ja),dontSendNotification);
        control.setTitle(captions[index].getText());
        controls[index]=&control;
        addAndMakeVisible(captions[index]);
        addAndMakeVisible(control);
    }
    var options() const {
        const auto& s=shapeEditor.settings();
        auto result=toolObject({{"mode",mode.getSelectedId()-1},{"pitch",pitch.getSelectedId()-1},
            {"rhythm",rhythm.getSelectedId()-1},{"shape",int(s.shape)},{"rate",int(rate.getValue())},
            {"motif",int(motif.getValue())},{"octave",int(octave.getValue())},{"inversion",int(inversion.getValue())},
            {"density",int(density.getValue())},{"gate",int(gate.getValue())},{"swing",int(swing.getValue())},
            {"complexity",int(complexity.getValue())},{"ratchet",int(ratchet.getValue())},{"chance",int(chance.getValue())},
            {"humanize",int(humanize.getValue())},{"scatter",int(scatterAmount.getValue())},{"seed",int(seed.getValue())},{"seedLock",lockSeed.getToggleState()},
            {"role",role.getSelectedId()-1},{"retrigger",retrigger.getSelectedId()-1},{"ending",endingLogic.getSelectedId()-1},
            {"voicing",voicing.getSelectedId()-1},{"pitchCycle",cycles[size_t(std::max(1,pitchCycle.getSelectedId())-1)]},
            {"rhythmCycle",cycles[size_t(std::max(1,rhythmCycle.getSelectedId())-1)]},
            {"lowPitch",int(lowPitch.getValue())},{"highPitch",int(highPitch.getValue())},{"passing",int(passing.getValue())},{"shapeStrength",int(shapeStrength.getValue())},
            {"resolve",resolve.getToggleState()},{"loop",loop.getToggleState()},{"follow",follow.getToggleState()},{"mix",mix.getToggleState()}});
        if (s.customShape) {
            Array<var> points;
            for (const auto point:s.shapePoints) points.add(point);
            result.getDynamicObject()->setProperty("shapePoints",points);
        }
        return result;
    }
    var send(const var& request) {
        var response;
        const auto& host=proc.host;
        if (host.request) host.request(host.context,JSON::toString(request,true).toRawUTF8(),&response,
            [](void* data,const char* json){*static_cast<var*>(data)=JSON::parse(String::fromUTF8(json));});
        return response;
    }
    void loadGenre() {
        const auto s=seq::genreDefaults(state["genre"].toString());
        mode.setSelectedId(int(s.mode)+1,dontSendNotification);
        shapeEditor.select(s.shape);updateShape();
        pitch.setSelectedId(s.pitchPattern+1,dontSendNotification);rhythm.setSelectedId(s.rhythmPattern+1,dontSendNotification);
        rate.setValue(s.subdivision,dontSendNotification);motif.setValue(s.motifBeats,dontSendNotification);
        octave.setValue(s.octave,dontSendNotification);gate.setValue(s.gate,dontSendNotification);
        density.setValue(s.density,dontSendNotification);swing.setValue(s.swing,dontSendNotification);
        ratchet.setValue(s.ratchet,dontSendNotification);
        retrigger.setSelectedId(int(s.retrigger)+1,dontSendNotification);
        endingLogic.setSelectedId(int(s.ending)+1,dontSendNotification);
        voicing.setSelectedId(int(s.voicing)+1,dontSendNotification);
        pitchCycle.setSelectedId(cycleId(s.pitchCycle),dontSendNotification);
        rhythmCycle.setSelectedId(cycleId(s.rhythmCycle),dontSendNotification);
        passing.setValue(s.passing,dontSendNotification);
        persist();
    }
    void persist() {
        proc.settings.replace(options());
        send(toolObject({{"action","settingsChanged"}}));
    }
    void timerCallback() override {
        if (++timerCount==15) {timerCount=0;run("status");}
        if (!playing) return;
        const auto current=send(toolObject({{"action","position"}}));
        if (bool(current["refresh"]) || !bool(current["playing"])) {run("status");return;}
        if (follow.getToggleState() && bool(current["whole"]) && bool(current["inSection"]) && current["section"]!=state["section"])
            run("section",current["section"].toString());
        playhead=current.getProperty("tick",-1);
        repaint();
    }
    void run(String action,const String& section={}) {
        const bool comparison=action=="compare";
        auto query=toolObject({{"action",action},{"section",action=="section"?var(section):state["section"]},
            {"bank",action=="bank"?var(section):state["bank"]},{"revision",state["revision"]},
            {"loop",loop.getToggleState()},{"mix",mix.getToggleState()},{"candidate",section.getIntValue()}});
        if (comparison || action=="generate" || action=="generateSong" || action=="variation" || action=="revoice" || action=="ending" || action=="scatter") {
            auto* fields=query.getDynamicObject();
            fields->setProperty("options",options());
            fields->setProperty("seed",lockSeed.getToggleState()?int(seed.getValue()):Random::getSystemRandom().nextInt());
        }
        const auto response=send(query);
        if (response.hasProperty("error") || response.isVoid()) {
            message.setText(response.getProperty("error",toolText("Open on a pitched MIDI track.","音程のあるMIDIトラックで開いてください。")).toString(),dontSendNotification);
            if (action=="status") {
                playing=false;playhead=-1;
                for (auto* button:{&generate,&generateSong,&compare,&listen,&listenSong,&adoptTake,&deleteTake,&newTake,&copyTake,&vary,&scatter,&revoice,&ending,&stop}) button->setEnabled(false);
                repaint();
            }
            return;
        }
        if (action=="stop") {run("status");return;}
        state=response;
        playhead=state.getProperty("tick",-1);
        const bool wasPlaying=playing;
        playing=bool(state["playing"]);
        if (const auto* list=state["sections"].getArray()) {
            std::vector<ToolTabs::Item> items;
            sectionIds.clear();
            for (const auto& item:*list) {
                const auto name=item["label"].toString()+ "  ·  " + item["bar"].toString();
                items.push_back({sectionIds.size(),name,bool(item["populated"])?TabGlyph::notes:TabGlyph::none});
                sectionIds.add(item["id"].toString());
            }
            sections.setItems(std::move(items));
            sections.select(sectionIds.indexOf(state["section"].toString()));
        }
        if (const auto* list=state["banks"].getArray()) {
            std::vector<ToolTabs::Item> items;
            bankIds.clear();
            for (const auto& item:*list) {
                const auto name=item["label"].toString();
                const auto label=(name.startsWith("Take ")?toolText("Take ","テイク ")+name.substring(5):name)
                    +(bool(item["active"])?toolText("  Production","  本番"):String{})
                    +(bool(item["empty"])?toolText("  Empty","  空"):String{});
                items.push_back({bankIds.size(),label,bool(item["active"])?TabGlyph::notes:TabGlyph::none});
                bankIds.add(item["id"].toString());
            }
            banks.setItems(std::move(items));
            banks.select(bankIds.indexOf(state["bank"].toString()));
        }
        if (const auto* list=state["candidates"].getArray()) {
            std::vector<ToolTabs::Item> items;
            for (const auto& item:*list) items.push_back({int(item["id"]),toolText("Idea ","候補 ")+String(int(item["id"])+1)});
            ideas.setItems(std::move(items));
            ideas.select(int(state.getProperty("candidate",-1)));
        }
        useIdea.setEnabled(bool(state["canUseIdea"]));
        if (ideas.isVisible()!=(state["candidates"].size()>0)) resized();
        const bool hasIdea=state["notes"].size()>0;
        const bool ready=bool(state["ready"]);
        genrePreset.setEnabled(state["genre"].toString().isNotEmpty());
        genrePreset.setTooltip(state["genre"].toString());
        generate.setEnabled(bool(state["allowed"]));compare.setEnabled(generate.isEnabled());
        generateSong.setEnabled(bool(state["songAllowed"]));
        updatePlayButtons();
        stop.setEnabled(playing);
        adoptTake.setEnabled(bool(state["canAdopt"]));
        deleteTake.setEnabled(bool(state["canDelete"]));
        newTake.setEnabled(bool(state["canCreateTake"]));
        copyTake.setEnabled(bool(state["canCopyTake"]));
        for (auto* button:{&vary,&scatter,&revoice,&ending}) button->setEnabled(bool(state["canVary"]));
        instrument.setText(ready?state["instrument"].toString():
            toolText("Assign a track instrument to audition","試聴するにはトラックに音源を設定"),dontSendNotification);
        auto details=state["message"].toString();
        if (action=="status" && wasPlaying && !playing)
            details=toolText("Playback stopped.","再生を停止しました。");
        if (action!="status" || message.getText().isEmpty() || details.isNotEmpty())
            message.setText(details.isNotEmpty()?details:state["chords"].size()==0
                ?toolText("Add chords to this section in Studio.","Studioでこの構成にコードを追加してください。")
                :hasIdea?toolText("Double-click to add, drag to move, right-click to delete.","ダブルクリックで追加・ドラッグで移動・右クリックで削除")
                :toolText("Generate takes or add notes to an empty take.","テイクを生成するか、空のテイクにノートを追加します。"),dontSendNotification);
        repaint();
    }
};

AudioProcessorEditor* Sequence::createEditor() {return new Editor(*this);}
}
std::unique_ptr<NativeTool> ostfstudio::tools::makeSequenceGenerator() {return std::make_unique<Sequence>();}
