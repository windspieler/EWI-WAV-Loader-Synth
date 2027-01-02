#include "PluginEditor.h"
#include "BuiltInWaves.h"
#include "Presets.h"
#include "WindSpirit.h"

using namespace juce;
namespace {
constexpr int W=1130,H=820, headerExtra=70;
const Colour ink=Colour::fromRGB(22,27,36), muted=Colour::fromRGB(88,97,111);
const Colour colours[]={Colour(0xffc46513),Colour(0xff2278ac),Colour(0xff278354),Colour(0xff7853b8),Colour(0xffb53866),Colour(0xff435fae)};
struct Panel { int x,y,w,h,colour; const char* text; };
constexpr Panel panels[]={
 {10,56,216,160,2,"USER WAVES"},{234,56,216,160,0,"OSCILLATOR 1"},{458,56,216,160,1,"OSCILLATOR 2"},
 {682,56,216,160,3,"OSC MIX / MORPH"},{906,56,216,160,4,"SYNC / SUB / NOISE"},
 {10,224,440,160,5,"FILTER"},{458,224,440,160,1,"FILTER ENVELOPE"},{906,224,216,160,4,"BREATH / BITE"},
 {10,392,440,160,0,"PUNCH"},{458,392,216,160,5,"AMP ENVELOPE / GLIDE"},
 {682,392,216,160,3,"VIBRATO / BEND"},{906,392,216,160,2,"ANALOG / OUTPUT"},
 {10,560,552,154,4,"FX SLOT 1"},{570,560,552,154,3,"FX SLOT 2"}
};
class KnobLook : public LookAndFeel_V4 {
public:
    KnobLook(){
        setColour(Slider::textBoxTextColourId,Colours::black);
        setColour(Slider::textBoxOutlineColourId,Colours::transparentBlack);
        setColour(Slider::textBoxBackgroundColourId,Colours::transparentBlack);
        setColour(ComboBox::backgroundColourId,Colours::white);
        setColour(ComboBox::textColourId,ink);
        setColour(ComboBox::arrowColourId,muted);
        setColour(ComboBox::outlineColourId,Colour(0xffaeb7c3));
        setColour(PopupMenu::backgroundColourId,Colours::white);
        setColour(PopupMenu::textColourId,ink);
        setColour(PopupMenu::highlightedBackgroundColourId,Colour(0xffdce9f5));
        setColour(PopupMenu::highlightedTextColourId,ink);
        setColour(TextButton::buttonColourId,Colour(0xffe7edf4));
        setColour(TextButton::textColourOffId,ink);
        setColour(TextButton::buttonOnColourId,Colour(0xffd7e5f7));
        setColour(TextButton::textColourOnId,ink);
    }
    Label* createSliderTextBox(Slider& slider) override {
        auto* box=LookAndFeel_V4::createSliderTextBox(slider);
        box->setColour(Label::textColourId,Colours::black);
        box->setColour(Label::textWhenEditingColourId,Colours::black);
        box->setColour(Label::backgroundWhenEditingColourId,Colours::white);
        box->setColour(TextEditor::textColourId,Colours::black);
        return box;
    }
    void drawRotarySlider(Graphics& g,int x,int y,int width,int height,float pos,float start,float end,Slider& s)override{
        const float cx=x+width*.5f,cy=y+height*.5f,r=std::min(width,height)*.5f-3;
        if(r<=0)return;
        auto accent=s.findColour(Slider::rotarySliderFillColourId);
        auto drawArc=[&](float a,float b,Colour c){Path p;p.addCentredArc(cx,cy,r,r,0,a,b,true);g.setColour(c);g.strokePath(p,PathStrokeType(3.0f,PathStrokeType::curved,PathStrokeType::rounded));};
        drawArc(start,end,Colour(0xffced6e0));drawArc(start,start+pos*(end-start),accent);
        Rectangle<float> dial(cx-r+5,cy-r+5,(r-5)*2,(r-5)*2);
        g.setColour(Colour(0xff69747f));g.fillEllipse(dial.translated(0,1.3f));
        g.setGradientFill(ColourGradient(Colours::white,cx,cy-r,Colour(0xffd6dfe8),cx,cy+r,false));g.fillEllipse(dial);
        float a=start+pos*(end-start);g.setColour(ink);g.fillEllipse(cx+std::sin(a)*(r-10)-2,cy-std::cos(a)*(r-10)-2,4,4);
    }
};
}
class EwiEditor::Surface final: public Component,private Timer {
public:
    explicit Surface(EwiProcessor& x):proc(x){
        setLookAndFeel(&look);setSize(W,H);
        auto k=[&](int p,int cx,int cy,int c,const char* s){knob(p,cx,cy,c,s);};
        auto d=[&](int p,int x0,int y,int w,const char* s){dropdown(p,x0,y,w,s);};
        d(1,326,104,114,"WAVEFORM"); k(2,272,164,0,"WIDTH");k(9,342,164,0,"OCTAVE");k(8,412,164,0,"SPREAD");
        d(3,550,104,114,"WAVEFORM"); k(4,496,164,1,"DETUNE");k(5,566,164,1,"LEVEL");k(6,636,164,1,"INTERVAL");
        d(44,692,104,196,"MIX MODE");k(45,720,164,3,"MORPH");k(46,790,164,3,"BR>MORPH");k(47,860,164,3,"BITE>MORPH");
        d(42,916,104,196,"HARD SYNC");k(43,944,164,4,"SWEEP");k(7,1014,164,4,"SUB");k(25,1084,164,4,"NOISE");
        d(12,20,272,190,"TYPE");k(10,50,332,5,"CUTOFF");k(11,122,332,5,"RESO");k(41,194,332,5,"DRIVE");k(13,266,332,5,"BR>CUTOFF");k(48,338,332,5,"VOWEL");k(49,410,332,5,"BR>VOWEL");
        k(36,502,332,1,"AMOUNT");k(37,590,332,1,"ATTACK");k(38,678,332,1,"DECAY");k(39,766,332,1,"SUSTAIN");k(40,854,332,1,"RELEASE");
        d(14,916,270,119,"BREATH SOURCE");d(33,916,320,119,"BITE SOURCE");k(16,1074,301,4,"CURVE");
        d(27,20,440,180,"PUNCH SOURCE");d(32,210,440,140,"RETRIGGER ON LEGATO");
        k(26,54,500,0,"AMOUNT");k(28,142,500,0,"TIME");k(29,230,500,0,">CUTOFF");k(30,318,500,0,">PITCH");k(31,406,500,0,">NOISE");
        d(50,468,440,196,"VOICE MODE");k(17,496,500,5,"ATTACK");k(18,566,500,5,"RELEASE");k(19,636,500,5,"GLIDE");
        d(23,692,440,196,"VIBRATO CONTROL");k(20,720,500,3,"DEPTH");k(21,790,500,3,"RATE");k(22,860,500,3,"BEND");
        k(51,944,500,2,"DRIFT");k(52,1014,500,2,"KEY FOLLOW");k(24,1084,500,2,"VOLUME");
        for(int i=0;i<2;i++){
            int ox=560*i,c=i==0?4:3;
            d(ewi::fxTypeIds[i],20+ox,604,162,"EFFECT TYPE");
            combos[ewi::fxTypeIds[i]]->onChange=[this,i]{
                int t=combos[ewi::fxTypeIds[i]]->getSelectedId()-1;
                if(t>0&&t==int(proc.get(ewi::fxTypeIds[1-i])))proc.set(ewi::fxTypeIds[1-i],0);
                refresh();
            };
            addAndMakeVisible(fxSource[i]);fxSource[i].setBounds(192+ox,604,82,24);
            fxSource[i].setTooltip("MIDI CC 0-119, Channel Aftertouch, Off, or Fixed (no MIDI)");
            fxSource[i].onClick=[this,i]{sourceMenu(i);};label("SOURCE",{192+ox,588,82,16},Justification::centredLeft);
            k(ewi::fxCurveIds[i],302+ox,647,c,"CURVE");
            k(ewi::fxMaxIds[i],372+ox,647,c,"MAX IN");
            k(ewi::fxDepthIds[i],442+ox,647,c,"DEPTH");
            fxCharacterLabels[i]=knob(ewi::fxCharacterIds[i],512+ox,647,c,"CHARACTER");
            auto* charSlider=sliders[ewi::fxCharacterIds[i]].get();
            charSlider->setTextValueSuffix(String());
            charSlider->textFromValueFunction=[this,i](double value){return characterText(int(proc.get(ewi::fxTypeIds[i])),value);};
            charSlider->valueFromTextFunction=[this,i](const String& text){
                int type=int(proc.get(ewi::fxTypeIds[i]));if(type==0)return 50.;
                double value=text.trimStart().startsWith("Q")?text.substring(1).getDoubleValue():text.getDoubleValue(),lo=0,hi=100;
                if(type==12)value*=.01;
                for(int j=0;j<20;j++){double mid=(lo+hi)*.5;if(ewi::fxCharacter(type,mid)<value)lo=mid;else hi=mid;}return (lo+hi)*.5;
            };
        }
        for(int i=0;i<2;i++){
            int y=93+i*55;
            addAndMakeVisible(load[i]);load[i].setButtonText("Load WAV "+String(i+1));load[i].setBounds(20,y,151,23);
            load[i].onClick=[this,i]{PopupMenu m;m.addItem(1,"Import WAV file...");m.addSeparator();for(int j=0;j<12;j++)m.addItem(j+2,ewi::waveNames[j]);
                auto safe=Component::SafePointer<Surface>(this);m.showMenuAsync(PopupMenu::Options().withTargetComponent(&load[i]),[safe,i](int n){if(safe==nullptr)return;if(n==1)safe->choose(i);else if(n>=2){safe->proc.loadBuiltIn(i,n-2);safe->errors[i]=String();safe->refresh();}});};
            addAndMakeVisible(clear[i]);clear[i].setButtonText("Clear");clear[i].setBounds(176,y,40,23);clear[i].onClick=[this,i]{proc.clearWave(i);errors[i]=String();refresh();};
        }
        addAndMakeVisible(random);random.setButtonText("RANDOMIZE");random.setBounds(532,11,147,29);random.onClick=[this]{proc.randomize();refresh();};
        addAndMakeVisible(undo);undo.setButtonText("UNDO");undo.setBounds(687,11,79,29);undo.onClick=[this]{proc.undoRandom();refresh();};
        addAndMakeVisible(reset);reset.setButtonText("RESET");reset.setBounds(774,11,69,29);
        reset.onClick=[this]{
            proc.selectPreset(0);refresh();
        };
        addAndMakeVisible(prev);prev.setButtonText("<");prev.setBounds(14,750,35,28);prev.onClick=[this]{memoryNotice(proc.refreshUserBanks());proc.stepPreset(-1);refresh();};
        addAndMakeVisible(pick);pick.setBounds(54,750,320,28);pick.onClick=[this]{presetMenu(false);};
        addAndMakeVisible(next);next.setButtonText(">");next.setBounds(379,750,35,28);next.onClick=[this]{memoryNotice(proc.refreshUserBanks());proc.stepPreset(1);refresh();};
        addAndMakeVisible(store);store.setButtonText("STORE");store.setBounds(424,750,90,28);store.onClick=[this]{presetMenu(true);};
        addAndMakeVisible(rename);rename.setButtonText("NAME");rename.setBounds(524,750,90,28);rename.onClick=[this]{
            editingBank=-1;nameEdit.setText(proc.presetName(proc.currentPreset()),false);nameEdit.setVisible(true);nameEdit.grabKeyboardFocus();nameEdit.selectAll();};
        addAndMakeVisible(bankRename);bankRename.setButtonText("BANK NAME");bankRename.setBounds(624,750,105,28);bankRename.onClick=[this]{
            memoryNotice(proc.refreshUserBanks());PopupMenu m;for(int b=0;b<8;b++)m.addItem(b+1,proc.bankName(b));
            auto safe=Component::SafePointer<Surface>(this);m.showMenuAsync(PopupMenu::Options().withTargetComponent(&bankRename),[safe](int n){if(safe==nullptr||n==0)return;safe->editingBank=n-1;safe->nameEdit.setText(safe->proc.bankName(n-1),false);safe->nameEdit.setVisible(true);safe->nameEdit.grabKeyboardFocus();safe->nameEdit.selectAll();});};
        addAndMakeVisible(banks);banks.setButtonText("BANKS");banks.setBounds(739,750,105,28);banks.onClick=[this]{bankMenu();};
        addAndMakeVisible(nameEdit);nameEdit.setBounds(854,750,264,28);nameEdit.setInputRestrictions(24);nameEdit.setVisible(false);
        nameEdit.onReturnKey=[this]{if(editingBank>=0)memoryNotice(proc.renameBank(editingBank,nameEdit.getText()));else memoryNotice(proc.renamePreset(nameEdit.getText()));editingBank=-1;nameEdit.setVisible(false);refresh();};
        nameEdit.onEscapeKey=[this]{nameEdit.setVisible(false);};
        // Make room for the global reverb directly beneath the level meter.
        for(int i=0;i<getNumChildComponents();i++){auto* child=getChildComponent(i);if(child->getY()>=56)child->setTopLeftPosition(child->getX(),child->getY()+headerExtra);}
        for(Component* c:std::array<Component*,8>{&prev,&pick,&next,&store,&rename,&bankRename,&banks,&nameEdit})c->setTopLeftPosition(c->getX(),87);
        auto* reverbLabel=knob(15,1086,51,2,"REVERB");
        sliders[15]->setBounds(1050,29,72,48);
        reverbLabel->setBounds(966,43,82,18);
        sliders[15]->setTooltip("Master hall reverb - 0% = off; independent of presets and Randomize.");
        memoryNotice(proc.refreshUserBanks());startTimerHz(30);refresh();
    }
    ~Surface()override{
        stopTimer();chooser.reset();
        setLookAndFeel(nullptr);
    }
    void paint(Graphics& g)override{
        g.fillAll(Colour(0xfff8fafc));
        meister_brand::paintWindSpirit(g,{10.f,1.f,59.f,52.f},colours[0]);
        g.setFont(Font(25.f,Font::bold));g.setColour(ink);g.drawText("EWI WAV LOADER SYNTH",72,3,452,35,Justification::centredLeft);
        g.setFont(Font(11.5f));g.setColour(muted);g.drawText("(Meister Wind) | MONO / POLY | BREATH + BITE",74,36,450,17,Justification::centredLeft);
        g.drawText("Randomize keeps MIDI and reverb; volume resets.",532,40,340,15,Justification::centredLeft);
        g.drawText("LEVEL",876,1,80,13,Justification::centredLeft);
        Rectangle<float> meter(876,15,246,11);g.setColour(Colour(0xffd9e1e9));g.fillRoundedRectangle(meter,3);
        float lv=std::sqrt(jlimit(0.f,1.f,proc.level.load()));g.setColour(lv>.9f?Colour(0xffc46513):colours[2]);g.fillRoundedRectangle(meter.withWidth(meter.getWidth()*lv),3);
        g.setColour(Colour(0xffeaf0f5));g.fillRoundedRectangle(Rectangle<float>(10,82,1112,38),4);
        g.addTransform(AffineTransform::translation(0.f,float(headerExtra)));
        for(auto p:panels){
            Rectangle<float> r(float(p.x),float(p.y),float(p.w),float(p.h));g.setColour(Colour(0xffeaf0f5));g.fillRoundedRectangle(r,4);
            g.setColour(Colour(0xffcad3df));g.drawRoundedRectangle(r,4,1);
            g.setFont(Font(13.5f,Font::bold));g.setColour(colours[p.colour]);g.drawText(p.text,p.x+10,p.y+5,p.w-20,20,Justification::centredLeft);
            g.setColour(colours[p.colour].withAlpha(.45f));g.fillRect(p.x+10,p.y+27,p.w-20,1);
        }
        for(int i=0;i<2;i++){
            String s=errors[i].isNotEmpty()?errors[i]:(proc.waveLoaded(i)?proc.waveName(i):"empty");
            g.setColour(errors[i].isNotEmpty()?Colour(0xffb43838):muted);g.setFont(Font(11.5f));g.drawFittedText(s,20,118+i*55,196,25,Justification::centredLeft,2);
        }
        wavePlot(g,{244,88,74,47},int(proc.get(1)),colours[0]);
        wavePlot(g,{468,88,74,47},int(proc.get(3)),colours[1]);
        graphBox(g,{468,256,420,43});
        Rectangle<float> e(473,260,410,35);
        double a=std::log1p(proc.get(37)),d=std::log1p(proc.get(38)),r=std::log1p(proc.get(40)),h=2.2,s=a+d+r+h;
        float xx=e.getX(), y=e.getBottom(), x1=xx+float(a/s)*e.getWidth(),x2=x1+float(d/s)*e.getWidth(),x3=x2+float(h/s)*e.getWidth();
        float ys=y-e.getHeight()*float(proc.get(39)/100);
        Path ep;ep.startNewSubPath(xx,y);ep.lineTo(x1,e.getY());ep.lineTo(x2,ys);ep.lineTo(x3,ys);ep.lineTo(e.getRight(),y);
        g.setColour(colours[1]);g.strokePath(ep,PathStrokeType(1.7f));
        Rectangle<int> scopeRect(916,424,196,40);graphBox(g,scopeRect);
        Path scopePath;int st=(proc.scopePos.load()-900)&1023;float pre=proc.scope[st].load();
        for(int i=1;i<400;i++){int j=(st+i)&1023;float q=proc.scope[j].load();if(pre<0&&q>=0){st=j;break;}pre=q;}
        for(int i=0;i<scopeRect.getWidth()-2;i++){
            float v=jlimit(-1.f,1.f,proc.scope[(st+2*i)&1023].load()*1.5f),y0=scopeRect.getCentreY()-v*scopeRect.getHeight()*.45f,x0=float(scopeRect.getX()+1+i);
            if(i==0)scopePath.startNewSubPath(x0,y0);else scopePath.lineTo(x0,y0);
        }
        g.setColour(colours[2]);g.strokePath(scopePath,PathStrokeType(1.3f));
        for(int i=0;i<2;i++)modPlot(g,{20+560*i,640,162,48},i,colours[i==0?4:3]);
        g.setColour(muted);g.setFont(Font(11.5f));
        g.drawText("Standard WAVs are in both oscillator menus. Load WAV assigns a custom single-cycle waveform to User 1 / User 2.",14,720,1104,23,Justification::centredLeft);
    }
private:
    EwiProcessor& proc;
    KnobLook look;
    std::array<std::unique_ptr<Slider>,ewi::parameterSlots> sliders;
    std::array<std::unique_ptr<ComboBox>,ewi::parameterSlots> combos;
    std::vector<std::unique_ptr<Label>> labels;
    std::array<std::unique_ptr<AudioProcessorValueTreeState::SliderAttachment>,ewi::parameterSlots> sliderAttachments;
    std::array<std::unique_ptr<AudioProcessorValueTreeState::ComboBoxAttachment>,ewi::parameterSlots> comboAttachments;
    TextButton load[2],clear[2],random,undo,reset,prev,pick,next,store,rename,bankRename,banks;
    int editingBank=-1;
    TextEditor nameEdit;
    TextButton fxSource[2];
    Label* fxCharacterLabels[2]{};
    int lastFxType[2]{-1,-1};
    static String characterText(int type,double p){
        double v=ewi::fxCharacter(type,p);
        switch(type){
            case 1:case 5:case 6:case 8:case 10:return String(v,2)+" Hz";
            case 2:case 4:case 9:return String(v,0)+" Hz";
            case 3:return String(v,1)+"x";
            case 7:return "Q "+String(v,1);
            case 11:return String(v,2)+"x";
            case 12:return String(100*v,0)+"%";
            default:return "-";
        }
    }
    static String sourceText(int source){
        if(source<0)return "Off";
        if(source==120)return "Aftertouch";
        if(source==121)return "Fixed";
        return "CC "+String(source);
    }
    void sourceMenu(int slot){
        PopupMenu m;int current=int(proc.get(ewi::fxSourceIds[slot]));
        m.addItem(1,"Off",true,current==-1);m.addItem(2,"Channel Aftertouch",true,current==120);
        m.addItem(3,"Fixed (no MIDI)",true,current==121);m.addSeparator();
        for(int base=0;base<120;base+=20){
            PopupMenu sub;for(int cc=base;cc<base+20;cc++)sub.addItem(100+cc,"CC "+String(cc),true,current==cc);
            m.addSubMenu("CC "+String(base)+"-"+String(base+19),sub);
        }
        auto safe=Component::SafePointer<Surface>(this);
        m.showMenuAsync(PopupMenu::Options().withTargetComponent(&fxSource[slot]),[safe,slot](int n){
            if(safe==nullptr||n==0)return;
            int value=n==1?-1:n==2?120:n==3?121:n-100;
            safe->proc.set(ewi::fxSourceIds[slot],value);safe->refresh();
        });
    }
    void memoryNotice(const String& error){if(error.isNotEmpty())AlertWindow::showMessageBoxAsync(MessageBoxIconType::WarningIcon,"User preset memory",error);}
    void presetMenu(bool storing){
        memoryNotice(proc.refreshUserBanks());PopupMenu m,f,mw,u;
        if(!storing){
            for(int i=0;i<ewi::factoryCount;i++)f.addItem(i+1,proc.presetName(i));
            for(int i=0;i<ewi::meisterCount;i++)mw.addItem(ewi::factoryCount+i+1,String(i+1)+"  "+proc.presetName(ewi::factoryCount+i));
        }
        for(int b=0;b<8;b++){PopupMenu group;for(int j=0;j<32;j++){int i=b*32+j;auto n=proc.presetName(i+ewi::fixedPresetCount);group.addItem(i+ewi::fixedPresetCount+1,String(j+1)+"  "+n,storing||n!="(empty)");}u.addSubMenu(proc.bankName(b),group);}
        if(!storing){m.addSubMenu("Factory presets",f);m.addSubMenu(ewi::meisterBankName,mw);}m.addSubMenu("User presets",u);
        auto safe=Component::SafePointer<Surface>(this);m.showMenuAsync(PopupMenu::Options().withTargetComponent(storing?&store:&pick),[safe,storing](int n){if(safe==nullptr||n==0)return;if(storing)safe->memoryNotice(safe->proc.storePreset(n-ewi::fixedPresetCount-1));else safe->proc.selectPreset(n-1);safe->refresh();});
    }
    void bankMenu(){
        memoryNotice(proc.refreshUserBanks());PopupMenu m,exp,imp,native;
        for(int b=0;b<8;b++){exp.addItem(1+b,proc.bankName(b));imp.addItem(101+b,proc.bankName(b));native.addItem(201+b,proc.bankName(b));}
        m.addSubMenu("Export bank (JSFX / VST3)...",exp);m.addSubMenu("Export bank + custom WAVs (VST3 only)...",native);m.addSubMenu("Import bank...",imp);
        auto safe=Component::SafePointer<Surface>(this);
        m.showMenuAsync(PopupMenu::Options().withTargetComponent(&banks),[safe](int n){
            if(safe==nullptr||n==0)return;
            if(n<100)safe->chooseBank(n-1,true);
            else if(n>=200)safe->chooseBank(n-201,true,true);
            else{
                int b=n-101;
                AlertWindow::showOkCancelBox(MessageBoxIconType::QuestionIcon,"Import EWI bank",
                    String("Replace all 32 slots in '")+safe->proc.bankName(b)+"'? Other banks are preserved.\n\nA native VST3 bank also replaces the two shared User WAV slots, including empty slots. This can change sounds using User 1 / User 2. Export a backup first if needed.",
                    "Import","Cancel",safe.getComponent(),ModalCallbackFunction::create([safe,b](int ok){if(safe!=nullptr&&ok)safe->chooseBank(b,false);}));
            }
        });
    }
    void chooseBank(int b,bool exporting,bool includeWaves=false){
        if(chooser)return;
        auto initial=File::getSpecialLocation(File::userDocumentsDirectory);
        if(exporting)initial=initial.getChildFile(File::createLegalFileName(proc.bankName(b))+".ewibank");
        chooser=std::make_unique<FileChooser>(exporting?"Export EWI user bank":"Import EWI user bank",initial,"*.ewibank");
        auto safe=Component::SafePointer<Surface>(this);
        int flags=FileBrowserComponent::canSelectFiles|(exporting?(FileBrowserComponent::saveMode|FileBrowserComponent::warnAboutOverwriting):FileBrowserComponent::openMode);
        chooser->launchAsync(flags,[safe,b,exporting,includeWaves](const FileChooser& fc){
            if(safe==nullptr)return;
            auto file=fc.getResult();String msg;
            if(file!=File()){
                if(exporting&&!file.hasFileExtension("ewibank"))file=file.withFileExtension("ewibank");
                msg=exporting?safe->proc.exportBank(b,file,includeWaves):safe->proc.importBank(b,file);
                if(msg.isEmpty()){if(!exporting){safe->errors[0]=safe->errors[1]=String();safe->refresh();}msg=exporting?"Bank exported successfully.":"Bank imported successfully. Select a preset to hear it.";}
                AlertWindow::showMessageBoxAsync(MessageBoxIconType::InfoIcon,"EWI user bank",msg);
            }
            MessageManager::callAsync([safe]{if(safe!=nullptr)safe->chooser.reset();});
        });
    }
    String errors[2];
    std::unique_ptr<FileChooser> chooser;
    Label* label(String s,Rectangle<int> r,Justification j){
        auto l=std::make_unique<Label>();l->setText(s,dontSendNotification);l->setFont(Font(10.5f,Font::bold));l->setColour(Label::textColourId,ink);
        l->setJustificationType(j);l->setInterceptsMouseClicks(false,false);l->setBounds(r);addAndMakeVisible(*l);auto* ptr=l.get();labels.push_back(std::move(l));return ptr;
    }
    Label* knob(int id,int cx,int cy,int c,const char* caption){
        auto s=std::make_unique<Slider>();auto* p=ewi::definition(id);
        s->setColour(Slider::textBoxTextColourId,Colours::black);
        s->setSliderStyle(Slider::RotaryHorizontalVerticalDrag);s->setTextBoxStyle(Slider::TextBoxBelow,false,66,15);
        s->setDoubleClickReturnValue(true,p->initial);s->setRotaryParameters(MathConstants<float>::pi*1.25f,MathConstants<float>::pi*2.75f,true);
        s->setColour(Slider::rotarySliderFillColourId,colours[c]);s->setTooltip(p->name);
        String name(p->name);if(name.contains("(Hz)"))s->setTextValueSuffix(" Hz");else if(name.contains("(ms"))s->setTextValueSuffix(" ms");
        else if(name.contains("(%)"))s->setTextValueSuffix("%");else if(name.contains("(cent)"))s->setTextValueSuffix(" ct");else if(name.contains("(dB)"))s->setTextValueSuffix(" dB");
        
        s->setBounds(cx-34,cy-24,68,61);addAndMakeVisible(*s);
        auto* captionLabel=label(caption,{cx-35,cy+35,70,15},Justification::centred);
        sliders[id]=std::move(s);sliderAttachments[id]=std::make_unique<AudioProcessorValueTreeState::SliderAttachment>(proc.state,EwiProcessor::id(id),*sliders[id]);
        return captionLabel;
    }
    void dropdown(int id,int x,int y,int w,const char* caption){
        auto box=std::make_unique<ComboBox>();auto p=ewi::definition(id);
        auto options=StringArray::fromTokens(p->choices,"|","");
        const bool waveform=id==1||id==3;
        if(waveform){
            // Display User 1 / User 2 first without changing existing parameter indices.
            box->addItem(options[7],8);box->addItem(options[8],9);box->addSeparator();
            for(int i=0;i<options.size();i++)if(i!=7&&i!=8)box->addItem(options[i],i+1);
        }else for(int i=0;i<options.size();i++)box->addItem(options[i],i+1);
        box->setBounds(x,y,w,24);box->setTooltip(p->name);addAndMakeVisible(*box);
        label(caption,{x,y-16,w,16},Justification::centredLeft);combos[id]=std::move(box);
        if(waveform){
            combos[id]->setSelectedId(int(proc.get(id))+1,dontSendNotification);
            combos[id]->onChange=[this,id]{int chosen=combos[id]->getSelectedId();if(chosen>0)proc.set(id,chosen-1);};
        }else comboAttachments[id]=std::make_unique<AudioProcessorValueTreeState::ComboBoxAttachment>(proc.state,EwiProcessor::id(id),*combos[id]);
    }
    void choose(int i){
        if(chooser)return;
        chooser=std::make_unique<FileChooser>("Choose a single-cycle WAV file",File::getSpecialLocation(File::userDocumentsDirectory),"*.wav");
        auto safe=Component::SafePointer<Surface>(this);
        chooser->launchAsync(FileBrowserComponent::openMode|FileBrowserComponent::canSelectFiles,[safe,i](const FileChooser& fc){
            if(safe==nullptr)return;
            auto file=fc.getResult();if(file.existsAsFile()){safe->errors[i]=safe->proc.loadWave(i,file);safe->refresh();}
            // Defer deleting the chooser until its completion callback returns.
            MessageManager::callAsync([safe]{if(safe!=nullptr)safe->chooser.reset();});
        });
    }
    void refresh(){
        for(int id:{1,3})if(combos[id]->getSelectedId()!=int(proc.get(id))+1)combos[id]->setSelectedId(int(proc.get(id))+1,dontSendNotification);
        undo.setEnabled(proc.canUndo());pick.setButtonText(proc.presetName(proc.currentPreset()));rename.setEnabled(proc.currentPreset()>=ewi::fixedPresetCount);
        for(int i=0;i<2;i++){
            clear[i].setEnabled(proc.waveLoaded(i));
            fxSource[i].setButtonText(sourceText(int(proc.get(ewi::fxSourceIds[i]))));
            int type=int(proc.get(ewi::fxTypeIds[i]));
            if(type!=lastFxType[i]){
                lastFxType[i]=type;
                if(fxCharacterLabels[i])fxCharacterLabels[i]->setText(ewi::fxCharacterName(type),dontSendNotification);
                if(auto* slider=sliders[ewi::fxCharacterIds[i]].get())slider->updateText();
            }
        }
        repaint();
    }
    void timerCallback()override{refresh();}
    static void graphBox(Graphics& g,Rectangle<int> a){
        g.setColour(Colours::white);g.fillRect(a);g.setColour(Colour(0xffb9c5d0));g.drawRect(a,1);
        g.setColour(Colour(0xffdce3eb));g.drawHorizontalLine(a.getCentreY(),float(a.getX()+1),float(a.getRight()-1));
    }
    void modPlot(Graphics& g,Rectangle<int> box,int slot,Colour colour){
        graphBox(g,box);auto b=box.toFloat().reduced(4);
        double curve=proc.get(ewi::fxCurveIds[slot]),maximum=proc.get(ewi::fxMaxIds[slot]),depth=proc.get(ewi::fxDepthIds[slot]);
        auto map=[&](double raw){return ewi::fxMap(raw,curve,maximum,depth);};
        g.setColour(colour.withAlpha(.35f));float cap=b.getX()+b.getWidth()*float(maximum/127.);
        g.drawLine(cap,b.getY(),cap,b.getBottom(),1.f);
        Path path;path.startNewSubPath(b.getX(),b.getBottom());
        for(int i=1;i<=127;i++){double raw=i/127.;path.lineTo(b.getX()+float(raw)*b.getWidth(),b.getBottom()-float(map(raw))*b.getHeight());}
        g.setColour(colour);g.strokePath(path,PathStrokeType(1.7f));
        int source=int(proc.get(ewi::fxSourceIds[slot]));float raw=source==121?1.f:source<0?0.f:proc.fxInput[slot].load();
        raw=jlimit(0.f,1.f,raw);float y=b.getBottom()-float(map(raw))*b.getHeight(),x=b.getX()+raw*b.getWidth();
        if(source>=0)g.fillEllipse(x-3,y-3,6,6);
        g.setColour(ink);g.setFont(Font(10.5f));g.drawText("IN "+String(raw*127.f,0)+" / OUT "+String(map(raw)*100,0)+"%",box.getX(),box.getBottom()+2,box.getWidth(),16,Justification::centred);
    }
    void wavePlot(Graphics& g,Rectangle<int> a,int type,Colour c){
        graphBox(g,a);Path p;
        for(int i=0;i<a.getWidth()-2;i++){
            float x=float(a.getX()+1+i),y=a.getCentreY()-float(proc.preview(type,double(i)*2/(a.getWidth()-3)))*a.getHeight()*.39f;
            if(i==0)p.startNewSubPath(x,y);else p.lineTo(x,y);
        }
        g.setColour(c);g.strokePath(p,PathStrokeType(1.5f));
    }
};
EwiEditor::EwiEditor(EwiProcessor& p):AudioProcessorEditor(p),surface(std::make_unique<Surface>(p)){
    addAndMakeVisible(*surface);setResizable(true,true);setResizeLimits(565,410,1695,1230);
    if(auto* c=getConstrainer())c->setFixedAspectRatio(double(W)/H);
    double scale=1.;
    if(auto* display=Desktop::getInstance().getDisplays().getPrimaryDisplay())
        scale=std::clamp(std::min(double(display->userArea.getWidth())/W,double(display->userArea.getHeight()-100)/H),.5,1.);
    setSize(int(W*scale),int(H*scale));
}
EwiEditor::~EwiEditor()=default;
void EwiEditor::resized(){
    float scale=std::min(getWidth()/float(W),getHeight()/float(H));
    surface->setTransform(AffineTransform::scale(scale).translated((getWidth()-W*scale)*.5f,0.f));
}

#if defined(EWI_UI_SMOKE)
int ewiUiSmoke(const char* directory){
    juce::ScopedJuceInitialiser_GUI gui;
    auto p=std::make_unique<EwiProcessor>();
    p->selectPreset(33);const auto preset=p->currentPreset();auto name=p->presetName(preset);
    juce::MemoryBlock state;p->getStateInformation(state);p->selectPreset(0);p->setStateInformation(state.getData(),int(state.getSize()));
    if(preset!=33||p->currentPreset()!=preset||p->presetName(preset)!=name||name.isEmpty())return 2;
    std::unique_ptr<juce::AudioProcessorEditor> editor(p->createEditor());
    if(!editor)return 3;
    auto dir=juce::File::getCurrentWorkingDirectory().getChildFile(juce::String::fromUTF8(directory));
    if(dir.createDirectory().failed())return 4;
    for(int width:{565,1130}){
        editor->setSize(width,width*820/1130);
        auto image=editor->createComponentSnapshot(editor->getLocalBounds(),true,1.f);
        if(!image.isValid()||image.getWidth()!=width)return 5;
        auto file=dir.getChildFile("EWI-WAV-Loader-"+juce::String(width)+".png");
        juce::FileOutputStream stream(file);juce::PNGImageFormat png;
        if(!stream.openedOk()||!png.writeImageToStream(image,stream))return 6;
    }
    return 0;
}
#endif
