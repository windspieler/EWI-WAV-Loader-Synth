#pragma once
// AeroHarmonic only. Included inside namespace aero by Plugin.cpp.
// This file is presentation and host parameter attachment code; no synthesis DSP.
namespace aero_ui {
inline const juce::Colour chassis{0xffe6e1d5}, face{0xfff6f2e8}, ink{0xff27332f}, muted{0xff5d6860},
    border{0xffc7c0b1}, teal{0xff3d7265}, copper{0xffab5d36}, dark{0xff263631}, bright{0xfff4eee0};
inline juce::Font font(float size, bool bold=false){return juce::Font(juce::FontOptions(size,bold?juce::Font::bold:juce::Font::plain));}
inline void plate(juce::Graphics& g,juce::Rectangle<float> r,juce::Colour fill=face){
    g.setColour(juce::Colours::black.withAlpha(.09f));g.fillRoundedRectangle(r.translated(0,1.5f),7.f);
    g.setColour(fill);g.fillRoundedRectangle(r,7.f);
    g.setColour(border);g.drawRoundedRectangle(r.reduced(.5f),7.f,1.f);
}
class Look final:public juce::LookAndFeel_V4{
public:
    Look(){
        setColour(juce::Slider::rotarySliderFillColourId,teal);
        setColour(juce::Slider::textBoxTextColourId,juce::Colours::black);
        setColour(juce::Slider::textBoxOutlineColourId,border);
        setColour(juce::Slider::textBoxBackgroundColourId,face);
        setColour(juce::Label::textColourId,ink);
        setColour(juce::ComboBox::backgroundColourId,face);
        setColour(juce::ComboBox::textColourId,ink);
        setColour(juce::ComboBox::outlineColourId,border);
        setColour(juce::ComboBox::arrowColourId,ink);
        setColour(juce::PopupMenu::backgroundColourId,face);
        setColour(juce::PopupMenu::textColourId,ink);
        setColour(juce::PopupMenu::highlightedBackgroundColourId,teal);
        setColour(juce::PopupMenu::highlightedTextColourId,bright);
        setColour(juce::TextButton::buttonColourId,face);
        setColour(juce::TextButton::buttonOnColourId,dark);
        setColour(juce::TextButton::textColourOffId,ink);
        setColour(juce::TextButton::textColourOnId,bright);
        setColour(juce::TextEditor::highlightColourId,teal.withAlpha(.22f));
    }
    juce::Label* createSliderTextBox(juce::Slider& slider)override{
        auto* box=juce::LookAndFeel_V4::createSliderTextBox(slider);
        box->setColour(juce::Label::textColourId,juce::Colours::black);
        box->setColour(juce::Label::textWhenEditingColourId,juce::Colours::black);
        box->setColour(juce::TextEditor::textColourId,juce::Colours::black);
        box->setColour(juce::Label::backgroundWhenEditingColourId,face);
        box->setColour(juce::TextEditor::backgroundColourId,face);
        return box;
    }
    juce::Font getTextButtonFont(juce::TextButton&,int h)override{return font(float(juce::jlimit(11,14,h/2)),true);}
    juce::Font getComboBoxFont(juce::ComboBox&)override{return font(13.f);}
    void drawButtonBackground(juce::Graphics& g,juce::Button& b,const juce::Colour& base,bool hover,bool down)override{
        auto r=b.getLocalBounds().toFloat().reduced(.6f);auto fill=base;
        if(hover&&b.isEnabled())fill=fill.interpolatedWith(ink,.07f);
        if(down)fill=fill.interpolatedWith(ink,.13f);
        if(!b.isEnabled())fill=chassis;
        g.setColour(fill);g.fillRoundedRectangle(r,5.f);
        g.setColour(b.hasKeyboardFocus(false)?teal:border);g.drawRoundedRectangle(r,5.f,1.f);
    }
    void drawRotarySlider(juce::Graphics& g,int x,int y,int width,int height,float pos,float start,float end,juce::Slider& s)override{
        auto area=juce::Rectangle<float>(float(x),float(y),float(width),float(height));
        const auto c=area.getCentre();const auto radius=juce::jlimit(4.f,29.f,std::min(area.getWidth(),area.getHeight())*.35f);
        const auto active=s.findColour(juce::Slider::rotarySliderFillColourId);
        const auto a=start+pos*(end-start);
        for(int i=0;i<=10;++i){
            const float theta=start+(end-start)*float(i)/10.f;
            const float inner=radius+5.0f,outer=radius+(i%5==0?10.f:8.f);
            g.setColour(i%5==0?muted:border.darker(.08f));
            g.drawLine(juce::Line<float>(c.getPointOnCircumference(inner,theta),c.getPointOnCircumference(outer,theta)),i%5==0?1.35f:.9f);
        }
        juce::Path full;full.addCentredArc(c.x,c.y,radius+2.6f,radius+2.6f,0,start,end,true);
        g.setColour(border);g.strokePath(full,juce::PathStrokeType(2.f,juce::PathStrokeType::curved,juce::PathStrokeType::rounded));
        if(pos>.001f){juce::Path value;value.addCentredArc(c.x,c.y,radius+2.6f,radius+2.6f,0,start,a,true);
            g.setColour(active);g.strokePath(value,juce::PathStrokeType(2.8f,juce::PathStrokeType::curved,juce::PathStrokeType::rounded));}
        auto disc=juce::Rectangle<float>(radius*2,radius*2).withCentre(c);
        g.setColour(juce::Colours::black.withAlpha(.16f));g.fillEllipse(disc.translated(0,1.6f));
        g.setGradientFill(juce::ColourGradient(juce::Colour(0xff4c5750),c.x,disc.getY(),juce::Colour(0xff202c28),c.x,disc.getBottom(),false));g.fillEllipse(disc);
        g.setColour(juce::Colour(0xff6a746b));g.drawEllipse(disc.reduced(.6f),1.f);
        g.setColour(juce::Colour(0xff17251f));g.drawEllipse(disc.reduced(radius*.22f),.8f);
        g.setColour(bright);g.drawLine(juce::Line<float>(c.getPointOnCircumference(radius*.40f,a),c.getPointOnCircumference(radius*.79f,a)),2.5f);
    }
};
class Control final:public juce::Component{
    juce::Label label;
    juce::Slider slider;
    juce::ComboBox combo;
    std::unique_ptr<APVTS::SliderAttachment> sa;
    std::unique_ptr<APVTS::ComboBoxAttachment> ca;
    const bool choice;
public:
    Control(Processor& p,const Def& def,juce::Colour colour):choice(*def.choices!=0){
        setName(def.id);setComponentID(def.id);
        label.setText(juce::String::fromUTF8(def.label),juce::dontSendNotification);
        label.setJustificationType(juce::Justification::centred);label.setFont(font(12.5f));
        label.setInterceptsMouseClicks(false,false);addAndMakeVisible(label);
        if(choice){
            combo.addItemList(options(def.choices),1);combo.setName(def.label);
            addAndMakeVisible(combo);ca=std::make_unique<APVTS::ComboBoxAttachment>(p.params,def.id,combo);
        }else{
            slider.setName(def.label);slider.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
            slider.setRotaryParameters(juce::degreesToRadians(225.f),juce::degreesToRadians(495.f),true);
            slider.setColour(juce::Slider::textBoxTextColourId,juce::Colours::black);
            slider.setColour(juce::Slider::textBoxOutlineColourId,border);
            slider.setColour(juce::Slider::textBoxBackgroundColourId,face);
            slider.setTextBoxStyle(juce::Slider::TextBoxBelow,false,64,18);
            slider.setColour(juce::Slider::rotarySliderFillColourId,colour);
            slider.setDoubleClickReturnValue(true,def.get(ActivePatch{}));
            addAndMakeVisible(slider);sa=std::make_unique<APVTS::SliderAttachment>(p.params,def.id,slider);
        }
    }
    void resized()override{
        auto r=getLocalBounds().reduced(3,1);label.setBounds(r.removeFromTop(18));
        if(choice)combo.setBounds(r.withSizeKeepingCentre(juce::jmin(r.getWidth(),172),29));
        else slider.setBounds(r.reduced(2,0));
    }
};
inline const Def& param(const char* id){
    const auto& d=definitions();auto it=std::find_if(d.begin(),d.end(),[&](const Def& v){return std::strcmp(v.id,id)==0;});
    jassert(it!=d.end());return it!=d.end()?*it:d.front();
}
class Panel final:public juce::Component{
    juce::String title,tag;
    juce::Colour tint;
    int columns;
    std::vector<std::unique_ptr<Control>> controls;
public:
    Panel(Processor& p,juce::String name,juce::String abbreviation,juce::Colour c,int cols,std::initializer_list<const char*> ids)
        :title(std::move(name)),tag(std::move(abbreviation)),tint(c),columns(cols){
        for(auto* id:ids){controls.push_back(std::make_unique<Control>(p,param(id),tint));addAndMakeVisible(*controls.back());}
    }
    void paint(juce::Graphics& g)override{
        plate(g,getLocalBounds().toFloat().reduced(1.f));
        g.setColour(tint);g.fillRoundedRectangle(13.f,12.f,4.f,20.f,2.f);
        g.setColour(ink);g.setFont(font(16.f,true));g.drawText(title,25,9,getWidth()-110,26,juce::Justification::centredLeft);
        if(tag.isNotEmpty()){g.setColour(tint);g.setFont(font(12.f,true));g.drawText(tag,getWidth()-79,9,65,26,juce::Justification::centredRight);}
        g.setColour(border);g.drawHorizontalLine(38,13.f,float(getWidth()-13));
    }
    void resized()override{
        auto r=getLocalBounds().reduced(10,6);r.removeFromTop(36);r.removeFromBottom(4);
        const int n=int(controls.size()),rows=(n+columns-1)/columns;
        for(int i=0;i<n;++i){
            int col=i%columns,row=i/columns;
            const int l=r.getX()+col*r.getWidth()/columns,rr=r.getX()+(col+1)*r.getWidth()/columns;
            const int t=r.getY()+row*r.getHeight()/rows,bb=r.getY()+(row+1)*r.getHeight()/rows;
            controls[size_t(i)]->setBounds(l,t,rr-l,bb-t);
        }
    }
};
} // namespace aero_ui

class Editor final:public juce::AudioProcessorEditor,private juce::Timer{
    Processor& proc;
    aero_ui::Look look;
    aero_ui::Panel basic,wind,colour,input,pitch,space,delay,reverb,drive,compressor;
    aero_ui::Control output;
    juce::TextButton toneTab{"Sound"},perfTab{"Performance"},fxTab{"FX"},dynTab{"Drive/Dyn"},store{"Store"},banks{"Banks"},prev{"<"},next{">"},panic{"Panic"},random{"Randomize"},undo{"Undo random"};
    juce::ComboBox factory,bankPick;
    MemoryBank bankCache;
    int beforeUser=-1;juce::String beforeTitle;
    juce::Label status;
    std::optional<ActivePatch> beforeRandom;
    std::unique_ptr<juce::FileChooser> chooser;
    int page=0;
    int lastFactoryMatch=-2;juce::String lastTitle;
    juce::Rectangle<int> monitor;
public:
    explicit Editor(Processor& p):juce::AudioProcessorEditor(p),proc(p),
        basic(p,"Basic overtones","BOT",aero_ui::teal,5,{"level0","level1","level2","level3","level4","resonance0","resonance1","resonance2","resonance3","resonance4"}),
        wind(p,"Wind overtones","WOT",aero_ui::copper,3,{"wind0","wind1","wind2","wind3","windGain","mix"}),
        colour(p,"Colour & articulation","",aero_ui::teal,9,{"timbre","edge","edgeThreshold","filterOct","filterAttack","timbreAttack","lipColour","loudness","basicOn"}),
        input(p,"MIDI & breath","",aero_ui::teal,3,{"breathMode","breathCc","channel","threshold","sensitivity","curve","maximum","attackMs","releaseMs"}),
        pitch(p,"Pitch & lip","",aero_ui::copper,3,{"lipMode","lipCc","invertLip","lipRange","glideMs","octave","transpose","tune"}),
        space(p,"Space textures","",aero_ui::teal,2,{"spaceType","spaceAmount","spaceCharacter","spaceWet"}),
        delay(p,"Delay","",aero_ui::copper,2,{"delayType","delayFeedback","delayTime","delayWet","delaySync"}),
        reverb(p,"Reverb","",aero_ui::teal,2,{"reverbType","reverbAmount","reverbSize","reverbWet"}),
        drive(p,"Drive and routing","",aero_ui::copper,2,{"fxOrder","driveType","driveAmount","driveTone","driveWet"}),
        compressor(p,"Compressor (last)","",aero_ui::teal,3,{"compThreshold","compRatio","compAttack","compRelease","compMakeup","compMix"}),
        output(p,aero_ui::param("outputDb"),aero_ui::copper){
        using namespace aero_ui;
        setLookAndFeel(&look);
        for(auto* c:std::array<juce::Component*,25>{&basic,&wind,&colour,&input,&pitch,&space,&delay,&reverb,&drive,&compressor,&output,&toneTab,&perfTab,&fxTab,&dynTab,&store,&banks,&prev,&next,&panic,&random,&undo,&factory,&bankPick,&status})addAndMakeVisible(c);
        toneTab.setClickingTogglesState(false);perfTab.setClickingTogglesState(false);
        toneTab.onClick=[this]{setPage(false);};perfTab.onClick=[this]{setPage(1);};fxTab.onClick=[this]{setPage(2);};dynTab.onClick=[this]{setPage(3);};
        for(auto* b:{&toneTab,&perfTab,&fxTab,&dynTab})b->setColour(juce::TextButton::buttonOnColourId,dark);
        random.setColour(juce::TextButton::buttonColourId,teal);random.setColour(juce::TextButton::textColourOffId,bright);
        panic.setColour(juce::TextButton::textColourOffId,copper.darker(.2f));
        factory.setComponentID("factoryPresets");bankPick.setComponentID("bankPick");
        bankPick.addItem("Factory - 32",1);
        for(int b=0;b<bankCount;++b){MemoryBank bank;auto err=proc.banks.load(b,bank);bankPick.addItem(err.isEmpty()?bank.name:"User Bank "+juce::String(b+1),b+2);}
        bankPick.setSelectedId(proc.selectedUser.load()>=0?2+proc.selectedUser.load()/slotsPerBank:1,juce::dontSendNotification);
        bankPick.onChange=[this]{refreshBank();};
        factory.onChange=[this]{int id=factory.getSelectedId();if(id>0)loadSlot(id-1);};
        prev.onClick=[this]{step(-1);};next.onClick=[this]{step(1);};
        store.onClick=[this]{storeMenu();};banks.onClick=[this]{bankMenu();};
        panic.onClick=[this]{proc.panicRequested.store(true);message("All notes cleared");};
        random.onClick=[this]{beforeRandom=proc.snapshot();beforeUser=proc.selectedUser.load();beforeTitle=proc.userTitle();proc.applyPatch(randomPatch(static_cast<std::uint32_t>(juce::Random::getSystemRandom().nextInt())),true);undo.setEnabled(true);syncFactorySelection(true);message("Random tone loaded - release and play again");};
        undo.setEnabled(false);undo.onClick=[this]{if(beforeRandom){proc.applyPatch(*beforeRandom,true);proc.selectUser(beforeUser,beforeTitle);beforeRandom.reset();undo.setEnabled(false);syncFactorySelection(true);message("Previous tone restored");}};
        refreshBank();
        status.setColour(juce::Label::textColourId,muted);status.setFont(font(12.f));
        message("MIDI breath and lip mapping in Performance | Double-click a knob to reset");
        setResizable(true,true);setResizeLimits(1080,620,1560,860);setSize(1180,650);setPage(false);syncFactorySelection(true);startTimerHz(25);
    }
    ~Editor()override{stopTimer();chooser.reset();setLookAndFeel(nullptr);}
    void setPage(int selected){
        page=selected;for(auto* p:{&basic,&wind,&colour})p->setVisible(page==0);for(auto* p:{&input,&pitch})p->setVisible(page==1);for(auto* p:{&space,&delay,&reverb})p->setVisible(page==2);for(auto* p:{&drive,&compressor})p->setVisible(page==3);
        toneTab.setToggleState(page==0,juce::dontSendNotification);perfTab.setToggleState(page==1,juce::dontSendNotification);fxTab.setToggleState(page==2,juce::dontSendNotification);dynTab.setToggleState(page==3,juce::dontSendNotification);resized();repaint();
    }
    void resized()override{
        auto area=getLocalBounds().reduced(16,10);auto header=area.removeFromTop(94);
        auto out=header.removeFromRight(112);output.setBounds(out.reduced(4,0));header.removeFromRight(10);
        monitor=header.removeFromRight(252).reduced(0,8);
        area.removeFromTop(4);auto toolbar=area.removeFromTop(36);area.removeFromTop(9);
        auto button=[&](juce::Component& c,int w){c.setBounds(toolbar.removeFromLeft(w));toolbar.removeFromLeft(5);};
        button(toneTab,62);button(perfTab,94);button(fxTab,38);button(dynTab,84);toolbar.removeFromLeft(7);
        button(bankPick,110);button(factory,147);button(prev,29);button(next,29);button(store,58);button(banks,58);button(random,87);button(undo,86);button(panic,60);
        status.setBounds(area.removeFromBottom(24).withTrimmedRight(96));area.removeFromBottom(5);
        if(page==0){
            auto bottom=area.removeFromBottom(juce::jmax(135,area.getHeight()/3));area.removeFromBottom(9);
            int left=(area.getWidth()-9)*57/100;basic.setBounds(area.removeFromLeft(left));area.removeFromLeft(9);wind.setBounds(area);colour.setBounds(bottom);
        }else if(page==1){
            int left=(area.getWidth()-9)/2;input.setBounds(area.removeFromLeft(left));area.removeFromLeft(9);pitch.setBounds(area);
        } else if(page==2){
            int w=(area.getWidth()-18)/3;space.setBounds(area.removeFromLeft(w));area.removeFromLeft(9);delay.setBounds(area.removeFromLeft(w));area.removeFromLeft(9);reverb.setBounds(area);
        } else {
            int w=(area.getWidth()-9)*43/100;drive.setBounds(area.removeFromLeft(w));area.removeFromLeft(9);compressor.setBounds(area);
        }
    }
    void paint(juce::Graphics& g)override{
        using namespace aero_ui;
        g.fillAll(chassis);
        // A clean instrument face rather than a copy of the reference application's hardware skin.
        g.setColour(dark);g.fillRoundedRectangle(16.f,18.f,52.f,65.f,7.f);
        meister_brand::paintWindSpirit(g,{18.f,20.f,48.f,61.f},bright);
        g.setColour(ink);g.setFont(font(30.f,true));g.drawText("Meister Wind Synth",82,20,390,40,juce::Justification::centredLeft);
        g.setColour(muted);g.setFont(font(14.f));g.drawText("Wind overtone synthesis + space effects",84,59,345,20,juce::Justification::centredLeft);
        auto m=monitor.toFloat();g.setColour(dark);g.fillRoundedRectangle(m,7.f);
        g.setColour(juce::Colour(0xffc5d0c0));g.setFont(font(11.f,true));g.drawText("BREATH",m.getX()+13,m.getY()+8,100,16,juce::Justification::centredLeft);
        const auto breath=juce::jlimit(0.f,1.f,proc.meter.load(std::memory_order_relaxed));
        const int note=proc.playing.load(std::memory_order_relaxed);
        g.setColour(bright);g.setFont(font(18.f,true));g.drawText(note<0?juce::String("-"):juce::MidiMessage::getMidiNoteName(note,true,true,4),m.getRight()-66,m.getY()+7,52,21,juce::Justification::centredRight);
        auto bars=m.reduced(13.f,0.f);const float gap=3.f,bw=(bars.getWidth()-15*gap)/16.f;
        for(int i=0;i<16;++i){g.setColour(breath>float(i)/16.f?(i>12?juce::Colour(0xffe5a56a):juce::Colour(0xff7dbfa7)):juce::Colour(0xff44554c));g.fillRoundedRectangle(bars.getX()+i*(bw+gap),m.getY()+36,bw,17,2.f);}
        g.setColour(juce::Colour(0xffb3c3b6));g.setFont(font(11.f));g.drawText(juce::String(int(std::round(breath*100.f)))+"%",m.getX()+13,m.getBottom()-21,90,16,juce::Justification::centredLeft);
        g.setColour(muted);g.setFont(font(11.f));g.drawText(juce::String("v")+JucePlugin_VersionString,getWidth()-100,getHeight()-27,82,16,juce::Justification::centredRight);
    }
private:
    int browserBank()const{return bankPick.getSelectedId()-2;}
    void refreshBank(){
        factory.clear(juce::dontSendNotification);bankCache=MemoryBank{};
        const int b=browserBank();if(b>=0){auto err=proc.banks.load(b,bankCache);if(err.isNotEmpty())message(err);else bankPick.changeItemText(b+2,bankCache.name);}
        for(int i=0;i<slotsPerBank;++i){if(b<0)factory.addItem(names[size_t(i)],i+1);else if(bankCache.slots[size_t(i)].used())factory.addItem(bankCache.slots[size_t(i)].name,i+1);}
        syncFactorySelection(true);
    }
    void syncFactorySelection(bool force=false){
        const int user=proc.selectedUser.load(), b=browserBank();
        const int matched=user<0?matchingFactory(proc.snapshot()):-1;
        auto title=user>=0?proc.userTitle():matched>=0?juce::String(names[size_t(matched)]):juce::String("Custom / edited");
        const int slot=user>=0&&b>=0&&user/slotsPerBank==b?user%slotsPerBank:(user<0&&b<0?matched:-1);
        if(force||slot!=lastFactoryMatch||title!=lastTitle){lastFactoryMatch=slot;lastTitle=title;
            if(slot>=0&&(b<0||(bankCache.slots[size_t(slot)].used()&&bankCache.slots[size_t(slot)].name==title)))factory.setSelectedId(slot+1,juce::dontSendNotification);
            else{factory.setSelectedId(0,juce::dontSendNotification);factory.setTextWhenNothingSelected(title);}
        }
    }
    void loadSlot(int i){
        int b=browserBank();juce::String err;if(b<0)proc.factory(i);else err=proc.recall(b,i);
        if(err.isNotEmpty()){message(err);syncFactorySelection(true);return;}
        beforeRandom.reset();undo.setEnabled(false);syncFactorySelection(true);message("Loaded: "+factory.getText());
    }
    void step(int direction){
        int b=browserBank();int i=factory.getSelectedId()-1;if(i<0)i=direction>0?slotsPerBank-1:0;
        for(int n=0;n<slotsPerBank;++n){i=(i+direction+slotsPerBank)%slotsPerBank;if(b<0||bankCache.slots[size_t(i)].used()){loadSlot(i);return;}}
        message("No saved presets in this bank");
    }
    void nameDialog(juce::String title,juce::String initial,std::function<void(juce::String)> action){
        auto* dialog=new juce::AlertWindow(title,"Enter a name and confirm.",juce::MessageBoxIconType::NoIcon,this);
        dialog->addTextEditor("name",initial,"Name");dialog->addButton("OK",1,juce::KeyPress(juce::KeyPress::returnKey));dialog->addButton("Cancel",0,juce::KeyPress(juce::KeyPress::escapeKey));
        juce::Component::SafePointer<Editor> safe(this);juce::Component::SafePointer<juce::AlertWindow> dlg(dialog);
        dialog->enterModalState(true,juce::ModalCallbackFunction::create([safe,dlg,action=std::move(action)](int result){if(safe&&dlg&&result==1)action(dlg->getTextEditorContents("name"));}),true);
    }
    void confirm(juce::String title,juce::String question,std::function<void()> action){
        juce::Component::SafePointer<Editor> safe(this);
        juce::AlertWindow::showOkCancelBox(juce::MessageBoxIconType::QuestionIcon,title,question,"OK","Cancel",this,juce::ModalCallbackFunction::create([safe,action=std::move(action)](int n){if(safe&&n)action();}));
    }
    void storeMenu(){
        juce::PopupMenu menu;
        for(int b=0;b<bankCount;++b){MemoryBank bank;auto err=proc.banks.load(b,bank);if(err.isNotEmpty())continue;juce::PopupMenu slots;
            for(int i=0;i<slotsPerBank;++i){auto& item=bank.slots[size_t(i)];slots.addItem(1+b*slotsPerBank+i,juce::String(i+1).paddedLeft('0',2)+"  "+(item.used()?item.name:juce::String("(empty)")));}
            menu.addSubMenu(bank.name,slots);}
        juce::Component::SafePointer<Editor> safe(this);menu.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(&store),[safe](int id){if(!safe||id<=0)return;int b=(id-1)/slotsPerBank,i=(id-1)%slotsPerBank;MemoryBank bank;auto err=safe->proc.banks.load(b,bank);if(err.isNotEmpty()){safe->message(err);return;}
            auto& item=bank.slots[size_t(i)];auto initial=safe->factory.getText();if(initial.isEmpty()||initial=="Custom / edited")initial="User patch";
            safe->nameDialog(item.used()?"Overwrite "+item.name:"Store preset",initial,[safe,b,i](juce::String title){if(!safe)return;auto error=safe->proc.store(b,i,title);if(error.isEmpty()){safe->bankPick.setSelectedId(b+2,juce::dontSendNotification);safe->refreshBank();safe->beforeRandom.reset();safe->undo.setEnabled(false);}safe->message(error.isEmpty()?"Preset stored":error);});});
    }
    void bankMenu(){
        juce::PopupMenu menu,rename,exportMenus,importMenus;
        for(int b=0;b<bankCount;++b){MemoryBank bank;auto err=proc.banks.load(b,bank);auto title=err.isEmpty()?bank.name:"User Bank "+juce::String(b+1);rename.addItem(100+b,title);exportMenus.addItem(200+b,title);importMenus.addItem(300+b,title);}
        menu.addSubMenu("Rename bank",rename);menu.addSubMenu("Export bank",exportMenus);menu.addSubMenu("Import bank",importMenus);
        menu.addItem(400,"Clear selected user preset",proc.selectedUser.load()>=0);menu.addItem(401,"Refresh banks");menu.addItem(402,"Load old patch");menu.addItem(403,"Export single patch");
        juce::Component::SafePointer<Editor> safe(this);menu.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(&banks),[safe](int id){if(!safe||id==0)return;
            if(id>=100&&id<108){int b=id-100;MemoryBank bank;auto err=safe->proc.banks.load(b,bank);if(err.isNotEmpty()){safe->message(err);return;}safe->nameDialog("Rename bank",bank.name,[safe,b](juce::String n){if(!safe)return;auto error=safe->proc.banks.renameBank(b,n);safe->refreshNames();safe->refreshBank();safe->message(error.isEmpty()?"Bank renamed":error);});}
            else if(id>=200&&id<208)safe->chooseBank(id-200,true);
            else if(id>=300&&id<308){int b=id-300;safe->confirm("Import bank","Replace all 32 slots in this bank?",[safe,b]{if(safe)safe->chooseBank(b,false);});}
            else if(id==400){int u=safe->proc.selectedUser.load();if(u>=0)safe->confirm("Clear preset","Delete this stored preset? Current sound stays loaded.",[safe,u]{if(!safe)return;auto err=safe->proc.banks.erase(u/slotsPerBank,u%slotsPerBank);if(err.isEmpty())safe->proc.selectUser(-1,{});safe->refreshBank();safe->message(err.isEmpty()?"Slot cleared":err);});}
            else if(id==401){safe->refreshNames();safe->refreshBank();}
            else if(id==402)safe->choose(false);else if(id==403)safe->choose(true);});
    }
    void refreshNames(){for(int b=0;b<bankCount;++b){MemoryBank bank;auto err=proc.banks.load(b,bank);if(err.isEmpty())bankPick.changeItemText(b+2,bank.name);}}
    void chooseBank(int b,bool exporting){
        if(chooser)return;MemoryBank bank;auto err=proc.banks.load(b,bank);if(err.isNotEmpty()){message(err);return;}
        auto docs=juce::File::getSpecialLocation(juce::File::userDocumentsDirectory);auto start=exporting?docs.getChildFile(juce::File::createLegalFileName(bank.name)+"."+bankExtension):docs;
        chooser=std::make_unique<juce::FileChooser>(exporting?"Export AeroHarmonic bank":"Import AeroHarmonic bank",start,juce::String("*.")+bankExtension);
        int flags=exporting?(juce::FileBrowserComponent::saveMode|juce::FileBrowserComponent::canSelectFiles|juce::FileBrowserComponent::warnAboutOverwriting):(juce::FileBrowserComponent::openMode|juce::FileBrowserComponent::canSelectFiles);
        juce::Component::SafePointer<Editor> safe(this);chooser->launchAsync(flags,[safe,b,exporting](const juce::FileChooser& f){if(!safe)return;auto file=f.getResult();if(file!=juce::File()){
            if(exporting&&!file.hasFileExtension(bankExtension))file=file.withFileExtension(bankExtension);
            auto error=exporting?safe->proc.banks.exportBank(b,file):safe->proc.banks.importBank(b,file);
            if(!exporting&&error.isEmpty()){int u=safe->proc.selectedUser.load();if(u>=0&&u/slotsPerBank==b)safe->proc.selectUser(-1,{});safe->bankPick.setSelectedId(b+2,juce::dontSendNotification);}
            safe->refreshNames();safe->refreshBank();safe->message(error.isEmpty()?(exporting?"Bank exported":"Bank imported"):error);}
            juce::MessageManager::callAsync([safe]{if(safe)safe->chooser.reset();});});
    }
    void timerCallback()override{
        if(!factory.isPopupActive())syncFactorySelection();
        repaint(monitor.expanded(1));
    }
    void message(const juce::String& s){status.setText(s,juce::dontSendNotification);}
    void choose(bool writing){
        if(chooser)return;
        const auto wildcard=juce::String("*.")+patchExtension;
        const auto start=juce::File::getSpecialLocation(juce::File::userDocumentsDirectory).getChildFile(juce::String("My patch.")+patchExtension);
        chooser=std::make_unique<juce::FileChooser>(writing?"Save instrument patch":"Load instrument patch",start,wildcard);
        auto flags=writing?(juce::FileBrowserComponent::saveMode|juce::FileBrowserComponent::canSelectFiles|juce::FileBrowserComponent::warnAboutOverwriting)
                          :(juce::FileBrowserComponent::openMode|juce::FileBrowserComponent::canSelectFiles);
        juce::Component::SafePointer<Editor> safe(this);
        chooser->launchAsync(flags,[safe,writing](const juce::FileChooser& f){
            if(!safe)return;auto file=f.getResult();
            if(file!=juce::File()){
                bool ok=false;if(writing){if(!file.hasFileExtension(patchExtension))file=file.withFileExtension(patchExtension);auto xml=safe->proc.params.copyState().createXml();ok=xml->writeTo(file);}
                else if(file.getSize()<1024*1024){if(auto xml=juce::XmlDocument::parse(file))ok=safe->proc.loadXml(*xml);}
                if(ok&&!writing){safe->proc.selectUser(-1,{});safe->beforeRandom.reset();safe->undo.setEnabled(false);safe->syncFactorySelection(true);}
                safe->message(ok?(writing?"Patch saved: ":"Patch loaded: ")+file.getFileName():"Patch operation failed - check format and permissions");
            }
            juce::MessageManager::callAsync([safe]{if(safe)safe->chooser.reset();});
        });
    }
};
