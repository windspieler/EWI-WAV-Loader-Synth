#pragma once
// Included inside namespace breath in Plugin.cpp.
namespace ui {
inline const juce::Colour ink(0xff21172e),face(0xfff0e9fb),line(0xffb6a8cc),gold(0xffffd994),teal(0xff9aeee0);
inline const std::array<juce::Colour,slots> accents{{juce::Colour(0xff68efdc),juce::Colour(0xffbd9bff),juce::Colour(0xffff84cb),juce::Colour(0xff82bfff),juce::Colour(0xffffbc7d)}};
inline juce::Font font(float n,bool bold=false){return juce::Font(juce::FontOptions(n,bold?juce::Font::bold:juce::Font::plain));}
class Look final:public juce::LookAndFeel_V4{
public:
    Look(){setColour(juce::Slider::textBoxTextColourId,juce::Colours::black);setColour(juce::Slider::textBoxBackgroundColourId,face);
        setColour(juce::Slider::textBoxOutlineColourId,line);setColour(juce::Slider::rotarySliderFillColourId,juce::Colour(0xff08848d));
        setColour(juce::Label::textColourId,ink);setColour(juce::ComboBox::backgroundColourId,face);setColour(juce::ComboBox::textColourId,ink);
        setColour(juce::ComboBox::outlineColourId,line);setColour(juce::ComboBox::arrowColourId,ink);setColour(juce::PopupMenu::backgroundColourId,face);
        setColour(juce::PopupMenu::textColourId,ink);setColour(juce::PopupMenu::highlightedBackgroundColourId,teal);setColour(juce::PopupMenu::highlightedTextColourId,ink);
        setColour(juce::TextButton::buttonColourId,face);setColour(juce::TextButton::buttonOnColourId,teal);setColour(juce::TextButton::textColourOffId,ink);setColour(juce::TextButton::textColourOnId,ink);
        setColour(juce::ToggleButton::textColourId,ink);setColour(juce::TextEditor::backgroundColourId,face);setColour(juce::TextEditor::textColourId,juce::Colours::black);}
    juce::Label* createSliderTextBox(juce::Slider& s)override{auto* l=juce::LookAndFeel_V4::createSliderTextBox(s);l->setColour(juce::Label::textColourId,juce::Colours::black);l->setColour(juce::Label::textWhenEditingColourId,juce::Colours::black);l->setColour(juce::Label::backgroundColourId,face);l->setColour(juce::TextEditor::textColourId,juce::Colours::black);l->setFont(font(12,true));return l;}
    juce::Font getTextButtonFont(juce::TextButton&,int h)override{return font(float(juce::jlimit(10,14,h/2)),true);}
    juce::Font getComboBoxFont(juce::ComboBox&)override{return font(12.5f);}
    void drawRotarySlider(juce::Graphics& g,int x,int y,int w,int h,float pos,float start,float end,juce::Slider& s)override{
        const auto center=juce::Rectangle<float>(float(x),float(y),float(w),float(h)).getCentre();float r=std::max(4.f,std::min(w,h)*.34f);
        auto color=s.findColour(juce::Slider::rotarySliderFillColourId);juce::Path arc;arc.addCentredArc(center.x,center.y,r+3,r+3,0,start,end,true);
        g.setColour(line.darker(.3f));g.strokePath(arc,juce::PathStrokeType(2.f));arc.clear();arc.addCentredArc(center.x,center.y,r+3,r+3,0,start,start+pos*(end-start),true);
        g.setColour(color);g.strokePath(arc,juce::PathStrokeType(3.2f,juce::PathStrokeType::curved,juce::PathStrokeType::rounded));
        auto circle=juce::Rectangle<float>(r*2,r*2).withCentre(center);
        g.setGradientFill(juce::ColourGradient(juce::Colour(0xffdfd4ff),center.x,circle.getY(),juce::Colour(0xff544479),center.x,circle.getBottom(),false));g.fillEllipse(circle);g.setColour(ink);g.drawEllipse(circle,1.f);
        g.setColour(ink);g.drawLine(juce::Line<float>(center.getPointOnCircumference(r*.28f,start+pos*(end-start)),center.getPointOnCircumference(r*.82f,start+pos*(end-start))),2.4f);
    }
};
class Control final:public juce::Component {
    juce::Label label;juce::Slider slider;juce::ComboBox combo;
    std::unique_ptr<APVTS::SliderAttachment> sa;std::unique_ptr<APVTS::ComboBoxAttachment> ca;
    bool isChoice,knob;
public:
    Control(Processor& p,const ParamDef& d,juce::String title,bool rotary=false,juce::Colour tint=juce::Colour(0xff087e8d)):isChoice(d.choice!=0),knob(rotary){
        setComponentID(d.id);label.setText(title,juce::dontSendNotification);label.setFont(font(12.f,true));label.setJustificationType(juce::Justification::centred);label.setColour(juce::Label::textColourId,ink);addAndMakeVisible(label);
        if(isChoice){
            auto a=choices(d.choice);
            for(int i=0;i<a.size();++i){if(d.choice==1&&i>0&&std::string_view(fxInfo[i].category)!=fxInfo[i-1].category)combo.addSectionHeading(fxInfo[i].category);
                if(d.choice==2&&i==128)combo.addSectionHeading("Other sources");combo.addItem(a[i],i+1);}
            combo.setName(d.name);combo.setColour(juce::ComboBox::textColourId,juce::Colours::black);addAndMakeVisible(combo);ca=std::make_unique<APVTS::ComboBoxAttachment>(p.params,d.id,combo);
        }else{
            slider.setName(d.name);slider.setSliderStyle(knob?juce::Slider::RotaryHorizontalVerticalDrag:juce::Slider::LinearHorizontal);
            slider.setRotaryParameters(juce::degreesToRadians(225.f),juce::degreesToRadians(495.f),true);
            slider.setTextBoxStyle(knob?juce::Slider::TextBoxBelow:juce::Slider::TextBoxRight,false,48,20);
            slider.setColour(juce::Slider::textBoxTextColourId,juce::Colours::black);slider.setColour(juce::Slider::textBoxBackgroundColourId,face);
            slider.setColour(juce::Slider::rotarySliderFillColourId,tint.darker(.6f));slider.setDoubleClickReturnValue(true,d.initial);
            if(d.max==1.f&&d.min==0.f){slider.textFromValueFunction=[](double v){return juce::String(int(std::round(v*100)))+"%";};slider.valueFromTextFunction=[](const juce::String& s){return s.getDoubleValue()/100.;};}
            addAndMakeVisible(slider);sa=std::make_unique<APVTS::SliderAttachment>(p.params,d.id,slider);
        }
    }
    void title(juce::String s){if(label.getText()!=s)label.setText(s,juce::dontSendNotification);}
    void resized()override{auto a=getLocalBounds().reduced(1);label.setBounds(a.removeFromTop(17));if(isChoice)combo.setBounds(a.withSizeKeepingCentre(a.getWidth(),juce::jmin(26,a.getHeight())));else slider.setBounds(a);}
};
class CurveView final:public juce::Component {
    Processor& p;int index;juce::Colour color;
public:CurveView(Processor& ref,int i):p(ref),index(i),color(accents[i]){}
    void paint(juce::Graphics& g)override{
        auto a=getLocalBounds().toFloat().reduced(1);g.setColour(juce::Colour(0xff211c3e));g.fillRoundedRectangle(a,5.f);
        auto r=a.reduced(10,9);auto s=p.snapshot().fx[index];
        for(int i=0;i<=4;++i){g.setColour(color.withAlpha(.15f));g.drawVerticalLine(int(r.getX()+r.getWidth()*i/4),r.getY(),r.getBottom());g.drawHorizontalLine(int(r.getY()+r.getHeight()*i/4),r.getX(),r.getRight());}
        juce::Path v;for(int j=0;j<=60;++j){float x=j/60.f,y=s.source==fixed?1.f:mapCurve(x,s);float px=r.getX()+r.getWidth()*x,py=r.getBottom()-r.getHeight()*y;if(j==0)v.startNewSubPath(px,py);else v.lineTo(px,py);}
        g.setColour(color.withAlpha(.18f));g.strokePath(v,juce::PathStrokeType(6.f));g.setColour(color);g.strokePath(v,juce::PathStrokeType(1.7f));
        float w=unit(p.mods[index].load());float y=s.source==fixed?1.f:mapCurve(w,s);if(p.snapshot().animate)g.fillEllipse(r.getX()+r.getWidth()*w-3,r.getBottom()-r.getHeight()*y-3,6,6);
        if(s.source==fixed){g.setColour(juce::Colours::white);g.setFont(font(11));g.drawText("FIXED",a.toNearestInt(),juce::Justification::centred);}
    }
};
class SlotPanel final:public juce::Component{
    Processor& p;int index;juce::Colour color;CurveView curve;
    std::vector<std::unique_ptr<Control>> controls;
    juce::TextButton left{"<"},right{">"};
public:
    SlotPanel(Processor& proc,int i):p(proc),index(i),color(accents[i]),curve(p,i){
        const char* labels[]{"Effect","MIDI source","MIDI target","Amount","Character","Mix","Curve","Minimum","Maximum","Smooth ms","Invert","Bypass","Lock"};
        for(int j=0;j<Fields;++j){controls.push_back(std::make_unique<Control>(p,definitions()[i*Fields+j],labels[j],j>=Amount&&j<=Mix,color));addAndMakeVisible(*controls.back());}
        addAndMakeVisible(curve);addAndMakeVisible(left);addAndMakeVisible(right);left.setEnabled(i>0);right.setEnabled(i<slots-1);
        left.onClick=[this]{p.move(index,-1);};right.onClick=[this]{p.move(index,1);};
    }
    void tick(){auto s=p.snapshot().fx[index];if(s.type>=0&&s.type<Count)controls[Character]->title(fxInfo[s.type].character);curve.repaint();repaint();}
    void paint(juce::Graphics& g)override{
        auto box=getLocalBounds().toFloat().reduced(2);auto s=p.snapshot().fx[index];
        g.setColour(color.withAlpha(.25f));g.fillRoundedRectangle(box,9);
        g.setGradientFill(juce::ColourGradient(juce::Colour(0xfff7f1ff),box.getX(),box.getY(),juce::Colour(0xffd8cdeb),box.getRight(),box.getBottom(),false));g.fillRoundedRectangle(box.reduced(3),7);
        g.setColour(s.type==Off||s.bypass?line:color);g.fillRoundedRectangle(box.getX()+4,box.getY()+4,box.getWidth()-8,26,6);
        g.setColour(ink);g.setFont(font(14,true));g.drawText("FX "+juce::String(index+1),8,5,getWidth()-16,23,juce::Justification::centred);
    }
    void resized()override{
        auto a=getLocalBounds().reduced(9,8);auto head=a.removeFromTop(22);left.setBounds(head.removeFromLeft(25));right.setBounds(head.removeFromRight(25));a.removeFromTop(5);
        controls[Type]->setBounds(a.removeFromTop(42));auto row=a.removeFromTop(40);controls[Source]->setBounds(row.removeFromLeft(row.getWidth()/2));controls[Target]->setBounds(row);
        auto knobs=a.removeFromTop(80);for(int j=Amount;j<=Mix;++j){auto w=knobs.getWidth()/(Mix-j+1);controls[j]->setBounds(knobs.removeFromLeft(w));}
        curve.setBounds(a.removeFromTop(63));a.removeFromTop(3);
        for(int j=Curve;j<=Smooth;++j)controls[j]->setBounds(a.removeFromTop(34));
        auto tail=a.removeFromTop(38);for(int j=Invert;j<=Lock;++j)controls[j]->setBounds(tail.removeFromLeft(tail.getWidth()/(Lock-j+1)));
    }
};
}
class Editor final:public juce::AudioProcessorEditor,private juce::Timer{
    Processor& p;ui::Look look;
    std::array<std::unique_ptr<ui::SlotPanel>,slots> panels;
    std::array<std::unique_ptr<ui::Control>,Globals> globals;
    juce::TextButton random{"Cosmic Randomizer"},randomParams{"Parameters"},undo{"Undo"},store{"Store"},clear{"Clear"},rename{"Rename bank"},import{"Import"},exportBank{"Export"};
    juce::ComboBox bank,preset,target;
    juce::TextEditor name,bankName;
    juce::Label status,presetTitle;
    MemoryBank memory;
    std::unique_ptr<juce::FileChooser> chooser;
    juce::Rectangle<int> mast,meter,controlsArea,presetArea;
    int shown=-999;juce::String shownTitle;
public:
    explicit Editor(Processor& ref):juce::AudioProcessorEditor(ref),p(ref){
        setLookAndFeel(&look);
        for(int i=0;i<slots;++i){panels[i]=std::make_unique<ui::SlotPanel>(p,i);addAndMakeVisible(*panels[i]);}
        const char* labels[]{"Master mix","Output dB","Ceiling dB","Intensity","MIDI channel","Limiter","Global bypass","MIDI thru","Animation"};
        for(int i=0;i<Globals;++i){globals[i]=std::make_unique<ui::Control>(p,definitions()[slots*Fields+i],labels[i]);addAndMakeVisible(*globals[i]);}
        for(auto* c:std::array<juce::Component*,15>{&random,&randomParams,&undo,&store,&clear,&rename,&import,&exportBank,&bank,&preset,&target,&name,&bankName,&status,&presetTitle})addAndMakeVisible(c);
        random.setColour(juce::TextButton::buttonColourId,ui::teal);randomParams.setColour(juce::TextButton::buttonColourId,juce::Colour(0xffd5b9ff));undo.setEnabled(false);
        for(auto* e:{&name,&bankName}){e->setInputRestrictions(40);e->setFont(ui::font(12));e->setColour(juce::TextEditor::textColourId,juce::Colours::black);}
        name.setTextToShowWhenEmpty("Preset name",ui::ink);bankName.setTextToShowWhenEmpty("Bank name",ui::ink);
        status.setColour(juce::Label::textColourId,juce::Colour(0xffe6dcfc));status.setFont(ui::font(12));status.setJustificationType(juce::Justification::centredLeft);
        presetTitle.setColour(juce::Label::textColourId,ui::ink);presetTitle.setFont(ui::font(13,true));
        bank.addItem("Factory - 32",1);for(int i=0;i<bankCount;++i){MemoryBank b;auto e=p.banks.load(i,b);bank.addItem(e.isEmpty()?b.name:"Bank "+juce::String(i+1),i+2);}bank.setSelectedId(1,juce::dontSendNotification);
        bank.onChange=[this]{refresh();};preset.onChange=[this]{int i=preset.getSelectedId()-1;if(i<0)return;int b=bank.getSelectedId()-2;if(b<0)p.loadFactory(i);else{auto e=p.recall(b,i);if(e.isNotEmpty()){message(e);return;}}sync();name.setText(p.selectionName(),false);message("Loaded "+p.selectionName());};
        random.onClick=[this]{runRandom(false);};randomParams.onClick=[this]{runRandom(true);};undo.onClick=[this]{p.undo();sync();message("Previous patch restored");};
        store.onClick=[this]{int b=bank.getSelectedId()-2,i=target.getSelectedId()-1;if(b<0||i<0)return;auto n=cleanName(name.getText(),p.selectionName());auto save=[this,b,i,n]{auto e=p.store(b,i,n);refresh();message(e.isEmpty()?"Preset stored":e);};if(memory.slots[i].used())confirm("Replace preset?","Overwrite this user slot?",save);else save();};
        clear.onClick=[this]{int b=bank.getSelectedId()-2,i=target.getSelectedId()-1;if(b>=0&&i>=0&&memory.slots[i].used())confirm("Clear slot?","Delete the stored preset?",[this,b,i]{auto e=p.banks.erase(b,i);refresh();message(e.isEmpty()?"Slot cleared":e);});};
        rename.onClick=[this]{int b=bank.getSelectedId()-2;if(b>=0){auto e=p.banks.renameBank(b,bankName.getText());refresh();message(e.isEmpty()?"Bank renamed":e);}};
        import.onClick=[this]{if(bank.getSelectedId()>1)confirm("Import bank?","Replace all 32 user slots in this bank?",[this]{choose(false);});};exportBank.onClick=[this]{choose(true);};
        setResizable(true,true);setResizeLimits(1110,730,1800,1000);setSize(1350,780);refresh();startTimerHz(20);
    }
    ~Editor()override{stopTimer();chooser.reset();setLookAndFeel(nullptr);}
    void paint(juce::Graphics& g)override{
        g.setGradientFill(juce::ColourGradient(juce::Colour(0xff291346),0,0,juce::Colour(0xff071d31),float(getWidth()),float(getHeight()),false));g.fillRect(getLocalBounds());
        for(int i=0;i<11;++i){juce::Path path;path.addEllipse(90-i*40.f,15-i*25.f,getWidth()*.77f+i*65.f,150+i*54.f);g.setColour(ui::accents[i%slots].withAlpha(.085f));g.strokePath(path,juce::PathStrokeType(1.f));}
        for(int i=0;i<75;++i){g.setColour(ui::gold.withAlpha(i%5==0?.52f:.17f));g.fillEllipse(float((i*137+29)%getWidth()),float((i*97+11)%getHeight()),i%5==0?2.f:1.f,i%5==0?2.f:1.f);}
        meister_brand::paintWindSpirit(g,{14.f,10.f,83.f,69.f});g.setColour(ui::gold);g.setFont(ui::font(27,true));g.drawText(productName,108,11,410,37,juce::Justification::centredLeft);g.setColour(ui::teal);g.setFont(ui::font(13));g.drawText("Five expressive effects  /  Meister Wind",108,49,390,19,juce::Justification::centredLeft);
        g.setColour(ui::face);g.fillRoundedRectangle(mast.toFloat(),8);g.fillRoundedRectangle(controlsArea.toFloat(),8);g.fillRoundedRectangle(presetArea.toFloat(),8);
        auto m=meter.toFloat();g.setColour(juce::Colour(0xff292143));g.fillRoundedRectangle(m,7);
        g.setColour(juce::Colours::white);g.setFont(ui::font(11,true));g.drawText("BREATH CC2",m.withTrimmedBottom(m.getHeight()-18).toNearestInt(),juce::Justification::centred);
        auto bar=m.reduced(9,3).withTrimmedTop(19).withHeight(9);g.setColour(ui::line.darker(.4f));g.fillRoundedRectangle(bar,4);g.setColour(ui::teal);g.fillRoundedRectangle(bar.withWidth(bar.getWidth()*unit(p.breathMeter.load())),4);
        float peak=p.peakMeter.load();auto bar2=bar.translated(0,20);g.setColour(ui::line.darker(.4f));g.fillRoundedRectangle(bar2,4);g.setColour(p.limitMeter.load()>.003f?ui::gold:ui::accents[3]);g.fillRoundedRectangle(bar2.withWidth(bar2.getWidth()*unit(peak)),4);
        g.setColour(juce::Colours::white);g.setFont(ui::font(10));g.drawText(p.limitMeter.load()>.003f?"LIMITER":"OUTPUT",int(m.getX()+9),int(bar2.getY()-10),100,12,juce::Justification::centredLeft);g.drawText("0 samples",int(m.getRight()-66),int(m.getBottom()-14),60,12,juce::Justification::centredRight);
        g.setColour(ui::gold);g.setFont(ui::font(11));g.drawText("v"+juce::String(JucePlugin_VersionString),getWidth()-72,getHeight()-26,60,18,juce::Justification::centredRight);
    }
    void resized()override{
        auto a=getLocalBounds().reduced(12,9);auto head=a.removeFromTop(73);meter=head.removeFromRight(215).reduced(2,1);mast=head.removeFromRight(367).reduced(2,1);auto mr=mast.reduced(7,7);
        random.setBounds(mr.removeFromLeft(142).reduced(3,10));randomParams.setBounds(mr.removeFromLeft(92).reduced(3,10));undo.setBounds(mr.removeFromLeft(65).reduced(3,10));
        a.removeFromTop(5);controlsArea=a.removeFromTop(52);auto row=controlsArea.reduced(4,3);
        for(int i=0;i<Globals;++i)globals[i]->setBounds(row.removeFromLeft(row.getWidth()/(Globals-i)).reduced(3,0));
        a.removeFromTop(4);presetArea=a.removeFromTop(72);auto top=presetArea.reduced(6,5);auto r=top.removeFromTop(29);bank.setBounds(r.removeFromLeft(145));r.removeFromLeft(5);preset.setBounds(r.removeFromLeft(202));r.removeFromLeft(6);presetTitle.setBounds(r.removeFromLeft(215));r.removeFromLeft(6);target.setBounds(r.removeFromLeft(130));r.removeFromLeft(5);name.setBounds(r.removeFromLeft(155));r.removeFromLeft(5);store.setBounds(r.removeFromLeft(65));r.removeFromLeft(4);clear.setBounds(r.removeFromLeft(65));
        top.removeFromTop(5);bankName.setBounds(top.removeFromLeft(175));top.removeFromLeft(5);rename.setBounds(top.removeFromLeft(110));top.removeFromLeft(5);import.setBounds(top.removeFromLeft(94));top.removeFromLeft(5);exportBank.setBounds(top.removeFromLeft(94));
        a.removeFromTop(7);status.setBounds(a.removeFromBottom(24).withTrimmedRight(70));a.removeFromBottom(5);
        for(int i=0;i<slots;++i){auto w=a.getWidth()/(slots-i);panels[i]->setBounds(a.removeFromLeft(w).reduced(3,0));}
    }
#ifdef BREATH_UI_SMOKE
    void testBank(int b){bank.setSelectedId(b+2,juce::dontSendNotification);refresh();}
    void testRandom(bool only){runRandom(only);}void testUndo(){p.undo();sync();}
#endif
private:
    void message(const juce::String& s){status.setText(s,juce::dontSendNotification);}
    void timerCallback()override{sync();if(p.snapshot().animate)repaint(meter);for(auto& x:panels)x->tick();}
    void sync(){
        auto t=p.selectionName();int i=p.selectionIndex();if(i!=shown||t!=shownTitle){shown=i;shownTitle=t;presetTitle.setText(t,juce::dontSendNotification);int b=bank.getSelectedId()-2,off=b<0?0:32+b*32;int s=i-off;
            if(s>=0&&s<32&&(b<0||memory.slots[s].used()))preset.setSelectedId(s+1,juce::dontSendNotification);else{preset.setSelectedId(0,juce::dontSendNotification);preset.setTextWhenNothingSelected(t);}}
        undo.setEnabled(p.canUndo());}
    void refresh(){
        int b=bank.getSelectedId()-2;memory=MemoryBank{};preset.clear(juce::dontSendNotification);target.clear(juce::dontSendNotification);
        if(b>=0){auto e=p.banks.load(b,memory);if(e.isNotEmpty())message(e);else bank.changeItemText(b+2,memory.name);}
        for(int i=0;i<32;++i){auto n=b<0?juce::String(presetNames[i]):memory.slots[i].used()?memory.slots[i].name:juce::String("(empty)");
            if(b<0||memory.slots[i].used())preset.addItem(n,i+1);if(b>=0)target.addItem(juce::String(i+1)+" "+n,i+1);}
        target.setSelectedId(1,juce::dontSendNotification);if(b>=0)bankName.setText(memory.name,false);else bankName.clear();name.setText(p.selectionName(),false);
        for(auto* c:std::array<juce::Component*,8>{&target,&name,&bankName,&store,&clear,&rename,&import,&exportBank})c->setEnabled(b>=0);
        shown=-999;sync();}
    void runRandom(bool only){if(p.random(only)){sync();message("Random patch ready");}else message("Randomizer: unlock slots / check duplicates and 2 active effects.");}
    void confirm(juce::String title,juce::String msg,std::function<void()> action){juce::Component::SafePointer<Editor> safe(this);juce::AlertWindow::showOkCancelBox(juce::MessageBoxIconType::QuestionIcon,title,msg,"OK","Cancel",this,juce::ModalCallbackFunction::create([safe,action=std::move(action)](int yes){if(safe&&yes)action();}));}
    void choose(bool writing){
        int b=bank.getSelectedId()-2;if(b<0||chooser)return;auto docs=juce::File::getSpecialLocation(juce::File::userDocumentsDirectory);
        auto from=writing?docs.getChildFile(juce::File::createLegalFileName(memory.name)+"."+bankExtension):docs;
        chooser=std::make_unique<juce::FileChooser>(writing?"Export bank":"Import bank",from,juce::String("*.")+bankExtension);
        int flags=writing?(juce::FileBrowserComponent::saveMode|juce::FileBrowserComponent::canSelectFiles|juce::FileBrowserComponent::warnAboutOverwriting):(juce::FileBrowserComponent::openMode|juce::FileBrowserComponent::canSelectFiles);
        juce::Component::SafePointer<Editor> safe(this);chooser->launchAsync(flags,[safe,b,writing](const juce::FileChooser& f){if(!safe)return;auto file=f.getResult();if(file!=juce::File()){
            if(writing&&!file.hasFileExtension(bankExtension))file=file.withFileExtension(bankExtension);auto e=writing?safe->p.banks.exportBank(b,file):safe->p.banks.importBank(b,file);safe->refresh();safe->message(e.isEmpty()?(writing?"Bank exported":"Bank imported"):e);}
            juce::MessageManager::callAsync([safe]{if(safe)safe->chooser.reset();});});
    }
};
