#include "PluginEditor.h"
#include "BuiltInWaves.h"

using namespace juce;
namespace {
constexpr int W=1130,H=630;
const Colour ink=Colour::fromRGB(22,27,36), muted=Colour::fromRGB(88,97,111);
const Colour colours[]={Colour(0xffc46513),Colour(0xff2278ac),Colour(0xff278354),Colour(0xff7853b8),Colour(0xffb53866),Colour(0xff435fae)};
struct Panel { int x,y,w,h,colour; const char* text; };
constexpr Panel panels[]={
 {10,56,216,160,2,"USER WAVES"},{234,56,216,160,0,"OSCILLATOR 1"},{458,56,216,160,1,"OSCILLATOR 2"},
 {682,56,216,160,3,"OSC MIX / MORPH"},{906,56,216,160,4,"SYNC / SUB / NOISE"},
 {10,224,440,160,5,"FILTER"},{458,224,440,160,1,"FILTER ENVELOPE"},{906,224,216,160,4,"BREATH / BITE"},
 {10,392,440,160,0,"PUNCH"},{458,392,216,160,5,"AMP ENVELOPE / GLIDE"},
 {682,392,216,160,3,"VIBRATO / BEND"},{906,392,216,160,2,"ANALOG / OUTPUT"}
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
        addAndMakeVisible(prev);prev.setButtonText("<");prev.setBounds(14,590,35,28);prev.onClick=[this]{proc.stepPreset(-1);refresh();};
        addAndMakeVisible(pick);pick.setBounds(54,590,320,28);pick.onClick=[this]{presetMenu(false);};
        addAndMakeVisible(next);next.setButtonText(">");next.setBounds(379,590,35,28);next.onClick=[this]{proc.stepPreset(1);refresh();};
        addAndMakeVisible(store);store.setButtonText("STORE");store.setBounds(424,590,90,28);store.onClick=[this]{presetMenu(true);};
        addAndMakeVisible(rename);rename.setButtonText("NAME");rename.setBounds(524,590,90,28);rename.onClick=[this]{
            nameEdit.setText(proc.presetName(proc.currentPreset()),false);nameEdit.setVisible(true);nameEdit.grabKeyboardFocus();nameEdit.selectAll();};
        addAndMakeVisible(nameEdit);nameEdit.setBounds(624,590,300,28);nameEdit.setInputRestrictions(24);nameEdit.setVisible(false);
        nameEdit.onReturnKey=[this]{proc.renamePreset(nameEdit.getText());nameEdit.setVisible(false);refresh();};
        nameEdit.onEscapeKey=[this]{nameEdit.setVisible(false);};
        startTimerHz(30);refresh();
    }
    ~Surface()override{
        stopTimer();chooser.reset();
        setLookAndFeel(nullptr);
    }
    void paint(Graphics& g)override{
        g.fillAll(Colour(0xfff8fafc));
        g.setFont(Font(27.f,Font::bold));g.setColour(colours[0]);g.drawText("EWI",14,3,68,35,Justification::centredLeft);
        g.setColour(ink);g.drawText("WAV LOADER SYNTH",82,3,430,35,Justification::centredLeft);
        g.setFont(Font(11.5f));g.setColour(muted);g.drawText("MONO / POLY   |   BREATH + BITE   |   VST3",16,36,480,17,Justification::centredLeft);
        g.drawText("Randomize preserves controller settings and volume.",532,40,325,15,Justification::centredLeft);
        g.drawText("LEVEL",876,5,80,13,Justification::centredLeft);
        Rectangle<float> meter(876,23,246,12);g.setColour(Colour(0xffd9e1e9));g.fillRoundedRectangle(meter,3);
        float lv=std::sqrt(jlimit(0.f,1.f,proc.level.load()));g.setColour(lv>.9f?Colour(0xffc46513):colours[2]);g.fillRoundedRectangle(meter.withWidth(meter.getWidth()*lv),3);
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
        g.setColour(muted);g.setFont(Font(11.5f));
        g.drawText("WAV: select a single-cycle waveform, then choose User 1 / User 2 in either oscillator. Imported waves are embedded in project state.",14,558,1104,23,Justification::centredLeft);
    }
private:
    EwiProcessor& proc;
    KnobLook look;
    std::array<std::unique_ptr<Slider>,53> sliders;
    std::array<std::unique_ptr<ComboBox>,53> combos;
    std::vector<std::unique_ptr<Label>> labels;
    std::array<std::unique_ptr<AudioProcessorValueTreeState::SliderAttachment>,53> sliderAttachments;
    std::array<std::unique_ptr<AudioProcessorValueTreeState::ComboBoxAttachment>,53> comboAttachments;
    TextButton load[2],clear[2],random,undo,reset,prev,pick,next,store,rename;
    TextEditor nameEdit;
    void presetMenu(bool storing){
        PopupMenu m,f,u;
        if(!storing)for(int i=0;i<20;i++)f.addItem(i+1,proc.presetName(i));
        for(int i=0;i<32;i++){auto n=proc.presetName(i+20);u.addItem(i+21,String(i+1)+"  "+n,storing||n!="(empty)");}
        if(!storing)m.addSubMenu("Factory presets",f);m.addSubMenu("User presets",u);
        auto safe=Component::SafePointer<Surface>(this);m.showMenuAsync(PopupMenu::Options().withTargetComponent(storing?&store:&pick),[safe,storing](int n){if(safe==nullptr||n==0)return;if(storing)safe->proc.storePreset(n-21);else safe->proc.selectPreset(n-1);safe->refresh();});
    }
    String errors[2];
    std::unique_ptr<FileChooser> chooser;
    void label(String s,Rectangle<int> r,Justification j){
        auto l=std::make_unique<Label>();l->setText(s,dontSendNotification);l->setFont(Font(10.5f,Font::bold));l->setColour(Label::textColourId,ink);
        l->setJustificationType(j);l->setInterceptsMouseClicks(false,false);l->setBounds(r);addAndMakeVisible(*l);labels.push_back(std::move(l));
    }
    void knob(int id,int cx,int cy,int c,const char* caption){
        auto s=std::make_unique<Slider>();auto* p=ewi::definition(id);
        s->setColour(Slider::textBoxTextColourId,Colours::black);
        s->setSliderStyle(Slider::RotaryHorizontalVerticalDrag);s->setTextBoxStyle(Slider::TextBoxBelow,false,66,15);
        s->setDoubleClickReturnValue(true,p->initial);s->setRotaryParameters(MathConstants<float>::pi*1.25f,MathConstants<float>::pi*2.75f,true);
        s->setColour(Slider::rotarySliderFillColourId,colours[c]);s->setTooltip(p->name);
        String name(p->name);if(name.contains("(Hz)"))s->setTextValueSuffix(" Hz");else if(name.contains("(ms"))s->setTextValueSuffix(" ms");
        else if(name.contains("(%)"))s->setTextValueSuffix("%");else if(name.contains("(cent)"))s->setTextValueSuffix(" ct");else if(name.contains("(dB)"))s->setTextValueSuffix(" dB");
        
        s->setBounds(cx-34,cy-24,68,61);addAndMakeVisible(*s);
        label(caption,{cx-35,cy+35,70,15},Justification::centred);
        sliders[id]=std::move(s);sliderAttachments[id]=std::make_unique<AudioProcessorValueTreeState::SliderAttachment>(proc.state,EwiProcessor::id(id),*sliders[id]);

    }
    void dropdown(int id,int x,int y,int w,const char* caption){
        auto box=std::make_unique<ComboBox>();auto p=ewi::definition(id);
        auto options=StringArray::fromTokens(p->choices,"|","");
        for(int i=0;i<options.size();i++)box->addItem(options[i],i+1);
        box->setBounds(x,y,w,24);box->setTooltip(p->name);addAndMakeVisible(*box);
        label(caption,{x,y-16,w,16},Justification::centredLeft);combos[id]=std::move(box);
        comboAttachments[id]=std::make_unique<AudioProcessorValueTreeState::ComboBoxAttachment>(proc.state,EwiProcessor::id(id),*combos[id]);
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
        undo.setEnabled(proc.canUndo());pick.setButtonText(proc.presetName(proc.currentPreset()));rename.setEnabled(proc.currentPreset()>=20);
        for(int i=0;i<2;i++){
            clear[i].setEnabled(proc.waveLoaded(i));

        }
        repaint();
    }
    void timerCallback()override{refresh();}
    static void graphBox(Graphics& g,Rectangle<int> a){
        g.setColour(Colours::white);g.fillRect(a);g.setColour(Colour(0xffb9c5d0));g.drawRect(a,1);
        g.setColour(Colour(0xffdce3eb));g.drawHorizontalLine(a.getCentreY(),float(a.getX()+1),float(a.getRight()-1));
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
    addAndMakeVisible(*surface);setResizable(true,true);setResizeLimits(850,474,1695,945);
    if(auto* c=getConstrainer())c->setFixedAspectRatio(double(W)/H);
    setSize(W,H);
}
EwiEditor::~EwiEditor()=default;
void EwiEditor::resized(){
    float scale=std::min(getWidth()/float(W),getHeight()/float(H));
    surface->setTransform(AffineTransform::scale(scale).translated((getWidth()-W*scale)*.5f,(getHeight()-H*scale)*.5f));
}
