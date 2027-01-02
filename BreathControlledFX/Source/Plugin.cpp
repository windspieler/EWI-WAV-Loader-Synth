#include <juce_audio_utils/juce_audio_utils.h>
#include "Engine.h"
#include "WindSpirit.h"
#include <atomic>
#include <memory>
#include <mutex>
#include <optional>
#include <iostream>
namespace breath {
using APVTS=juce::AudioProcessorValueTreeState;
inline constexpr const char* stateTag="BreathControlledFXState";
inline constexpr const char* productName="Breath Controlled FX";
}
#include "BankMemory.h"
namespace breath {
struct ParamDef {juce::String id,name;float min,max,step,initial;int choice=0;};
enum SlotField {Type,Source,Target,Amount,Character,Mix,Curve,Minimum,Maximum,Smooth,Invert,Bypass,Lock,Fields};
enum GlobalField {GlobalMix,Output,Ceiling,Intensity,Channel,Limiter,GlobalBypass,Thru,Animate,Globals};
inline juce::String sid(int i,int p){
    static const char* names[]{"type","source","target","amount","character","mix","curve","minimum","maximum","smooth","invert","bypass","lock"};
    return "s"+juce::String(i+1)+"_"+names[p];
}
inline juce::String gid(int p){static const char* names[]{"globalMix","output","ceiling","intensity","channel","limiter","bypass","midiThru","animate"};return names[p];}
inline juce::StringArray choices(int c){
    juce::StringArray a;
    if(c==1){for(auto& x:fxInfo)a.add(x.name);}
    else if(c==2){for(int i=0;i<128;++i)a.add("CC "+juce::String(i));a.add("Aftertouch");a.add("Fixed");}
    else if(c==3){a.add("Amount");a.add("Character");a.add("Mix");}
    else if(c==4){a.add("Off");a.add("On");}
    else if(c==5){a.add("Omni");for(int i=1;i<=16;++i)a.add(juce::String(i));}
    return a;
}
inline const std::vector<ParamDef>& definitions(){
    static const auto ds=[]{
        std::vector<ParamDef> d;
        const ParamDef fields[]={
            {"","Effect",0,Count-1,1,Off,1},{"","Source",0,fixed,1,2,2},{"","Target",0,2,1,0,3},
            {"","Amount",0,1,.01f,.6f},{"","Character",0,1,.01f,.5f},{"","Dry / Wet",0,1,.01f,.65f},
            {"","Curve",-1,1,.01f,0},{"","Minimum",0,1,.01f,0},{"","Maximum",0,1,.01f,1},{"","Smooth ms",0,200,1,12},
            {"","Invert",0,1,1,0,4},{"","Bypass",0,1,1,0,4},{"","Lock",0,1,1,0,4}};
        for(int i=0;i<slots;++i)for(int j=0;j<Fields;++j){auto a=fields[j];a.id=sid(i,j);a.name="FX "+juce::String(i+1)+" "+a.name;d.push_back(a);}
        const ParamDef globals[]={
            {"","Master mix",0,1,.01f,1},{"","Output dB",-40,12,.1f,0},{"","Ceiling dB",-24,0,.1f,-1},
            {"","Random intensity",0,1,.01f,.65f},{"","MIDI channel",0,16,1,0,5},{"","Limiter",0,1,1,1,4},
            {"","Bypass",0,1,1,0,4},{"","MIDI Thru",0,1,1,1,4},{"","Animate",0,1,1,1,4}};
        for(int j=0;j<Globals;++j){auto a=globals[j];a.id=gid(j);d.push_back(a);}return d;}();
    return ds;
}
inline APVTS::ParameterLayout layout(){
    APVTS::ParameterLayout l;for(auto& d:definitions()){
        juce::ParameterID id{d.id,1};
        if(d.choice)l.add(std::make_unique<juce::AudioParameterChoice>(id,d.name,choices(d.choice),int(d.initial)));
        else l.add(std::make_unique<juce::AudioParameterFloat>(id,d.name,juce::NormalisableRange<float>(d.min,d.max,d.step),d.initial));
    }return l;
}
inline float getField(const Slot& s,int j){
    switch(j){case Type:return float(s.type);case Source:return float(s.source);case Target:return float(s.target);
    case Amount:return s.amount;case Character:return s.character;case Mix:return s.mix;case Curve:return s.curve;case Minimum:return s.minimum;
    case Maximum:return s.maximum;case Smooth:return s.smooth;case Invert:return s.invert?1.f:0.f;case Bypass:return s.bypass?1.f:0.f;case Lock:return s.locked?1.f:0.f;}return 0;
}
inline void setField(Slot& s,int j,float v){
    switch(j){case Type:s.type=int(v);break;case Source:s.source=int(v);break;case Target:s.target=int(v);break;
    case Amount:s.amount=v;break;case Character:s.character=v;break;case Mix:s.mix=v;break;case Curve:s.curve=v;break;case Minimum:s.minimum=v;break;
    case Maximum:s.maximum=v;break;case Smooth:s.smooth=v;break;case Invert:s.invert=v>.5f;break;case Bypass:s.bypass=v>.5f;break;case Lock:s.locked=v>.5f;break;}
}
inline float getGlobal(const Patch& p,int j){switch(j){case GlobalMix:return p.mix;case Output:return p.outputDb;case Ceiling:return p.ceiling;case Intensity:return p.intensity;case Channel:return float(p.channel);case Limiter:return p.limiter?1.f:0.f;case GlobalBypass:return p.bypass?1.f:0.f;case Thru:return p.midiThru?1.f:0.f;case Animate:return p.animate?1.f:0.f;}return 0;}
inline void setGlobal(Patch& p,int j,float v){switch(j){case GlobalMix:p.mix=v;break;case Output:p.outputDb=v;break;case Ceiling:p.ceiling=v;break;case Intensity:p.intensity=v;break;case Channel:p.channel=int(v);break;case Limiter:p.limiter=v>.5f;break;case GlobalBypass:p.bypass=v>.5f;break;case Thru:p.midiThru=v>.5f;break;case Animate:p.animate=v>.5f;break;}}
class Processor final:public juce::AudioProcessor {
    Engine engine;
    std::array<std::atomic<float>*,slots*Fields+Globals> values{};
    std::mutex nameMutex;
    juce::String title="Init";
    int selection=-1;
    mutable std::mutex undoMutex;
    std::optional<Patch> undoPatch;
    juce::String undoTitle;
    int undoIndex=-1;
public:
    APVTS params;
    BankMemory banks;
    std::atomic<float> breathMeter{0},peakMeter{0},limitMeter{0};
    std::array<std::atomic<float>,slots> mods{};
    Processor():juce::AudioProcessor(BusesProperties().withInput("Input",juce::AudioChannelSet::stereo(),true).withOutput("Output",juce::AudioChannelSet::stereo(),true)),
        params(*this,nullptr,stateTag,layout()){
        const auto& d=definitions();for(size_t i=0;i<values.size();++i)values[i]=params.getRawParameterValue(d[i].id);setLatencySamples(Engine::latencySamples);
    }
    const juce::String getName()const override{return productName;}
    bool acceptsMidi()const override{return true;}bool producesMidi()const override{return true;}bool isMidiEffect()const override{return false;}
    double getTailLengthSeconds()const override{return 12.;}
    int getNumPrograms()override{return 1;}int getCurrentProgram()override{return 0;}void setCurrentProgram(int)override{}
    const juce::String getProgramName(int)override{return "Current";}void changeProgramName(int,const juce::String&)override{}
    bool hasEditor()const override{return true;}juce::AudioProcessorEditor* createEditor()override;
    bool isBusesLayoutSupported(const BusesLayout& l)const override{
        auto a=l.getMainInputChannelSet(),b=l.getMainOutputChannelSet();return a==b&&(b==juce::AudioChannelSet::mono()||b==juce::AudioChannelSet::stereo());}
    void prepareToPlay(double sr,int)override{engine.p=snapshot();engine.prepare(float(sr));}
    void releaseResources()override{engine.reset();}void reset()override{engine.reset();}
    void processBlock(juce::AudioBuffer<float>& b,juce::MidiBuffer& midi)override{
        juce::ScopedNoDenormals noDenormals;auto p=snapshot();engine.update(p);engine.peak=engine.limiting=0;
        int n=b.getNumSamples(),at=0;float* l=b.getNumChannels()>0?b.getWritePointer(0):nullptr;float* r=b.getNumChannels()>1?b.getWritePointer(1):nullptr;
        auto fill=[&](int end){while(at<end){if(l){auto y=engine.render({l[at],r?r[at]:l[at]});l[at]=r?y.l:.5f*(y.l+y.r);if(r)r[at]=y.r;}++at;}};
        for(const auto item:midi){fill(juce::jlimit(at,n,item.samplePosition));auto m=item.getMessage();if(m.isController())engine.control(m.getChannel(),m.getControllerNumber(),m.getControllerValue());else if(m.isChannelPressure())engine.pressure(m.getChannel(),m.getChannelPressureValue());}
        fill(n);if(!p.midiThru)midi.clear();breathMeter.store(engine.raw(2),std::memory_order_relaxed);peakMeter.store(engine.peak,std::memory_order_relaxed);limitMeter.store(engine.limiting,std::memory_order_relaxed);
        for(int i=0;i<slots;++i)mods[i].store(engine.raw(p.fx[i].source),std::memory_order_relaxed);
    }
    Patch snapshot()const{
        Patch p;const auto& d=definitions();for(size_t i=0;i<values.size();++i){float v=values[i]?values[i]->load(std::memory_order_relaxed):d[i].initial;if(!std::isfinite(v))v=d[i].initial;v=std::clamp(v,d[i].min,d[i].max);
            if(i<slots*Fields)setField(p.fx[i/Fields],int(i%Fields),v);else setGlobal(p,int(i-slots*Fields),v);}
        return p;
    }
    void apply(const Patch& p,bool preserveMaster=false){
        const auto old=snapshot();const auto& d=definitions();for(size_t i=0;i<d.size();++i){
            if(preserveMaster&&i>=slots*Fields)continue;
            const auto v=i<slots*Fields?getField(p.fx[i/Fields],int(i%Fields)):getGlobal(p,int(i-slots*Fields));
            const auto before=i<slots*Fields?getField(old.fx[i/Fields],int(i%Fields)):getGlobal(old,int(i-slots*Fields));
            if(std::abs(v-before)<.000001f)continue;
            if(auto* par=params.getParameter(d[i].id)){par->beginChangeGesture();par->setValueNotifyingHost(par->convertTo0to1(v));par->endChangeGesture();}
        }
    }
    void select(int i,juce::String s){const std::lock_guard<std::mutex> l(nameMutex);selection=i;title=cleanName(s,"User patch");}
    juce::String selectionName(){const std::lock_guard<std::mutex> l(nameMutex);return title;}
    int selectionIndex(){const std::lock_guard<std::mutex> l(nameMutex);return selection;}
    bool canUndo()const{const std::lock_guard<std::mutex> l(undoMutex);return undoPatch.has_value();}
    void clearUndo(){const std::lock_guard<std::mutex> l(undoMutex);undoPatch.reset();}
    bool random(bool only){
        auto old=snapshot(),next=old;if(!randomize(next,std::uint32_t(juce::Random::getSystemRandom().nextInt()),only))return false;
        {const std::lock_guard<std::mutex> l(undoMutex);undoPatch=old;undoTitle=selectionName();undoIndex=selectionIndex();}apply(next,true);select(-1,only?"Random parameters":"Cosmic random");return true;
    }
    void undo(){std::optional<Patch> old;juce::String t;int i=-1;{const std::lock_guard<std::mutex> l(undoMutex);old=undoPatch;t=undoTitle;i=undoIndex;undoPatch.reset();}if(old){apply(*old,true);select(i,t);}}
    void move(int i,int delta){int j=i+delta;if(j<0||j>=slots)return;auto p=snapshot();std::swap(p.fx[i],p.fx[j]);apply(p,true);select(-1,"Edited patch");}
    void loadFactory(int i){if(i<0||i>=32)return;auto p=factory(i);apply(p,true);select(i,presetNames[i]);clearUndo();}
    std::unique_ptr<juce::XmlElement> saveXml(){auto t=params.copyState();t.setProperty("selection",selectionIndex(),nullptr);t.setProperty("title",selectionName(),nullptr);return t.createXml();}
    bool loadXml(const juce::XmlElement& xml,bool preserveMaster){
        if(!xml.hasTagName(stateTag))return false;auto t=juce::ValueTree::fromXml(xml);if(!t.isValid())return false;
        auto p=snapshot();for(size_t i=0;i<definitions().size();++i){auto& d=definitions()[i];auto child=t.getChildWithProperty("id",d.id);
            float v=child.isValid()?float(child.getProperty("value",d.initial)):d.initial;
            v=std::isfinite(v)?std::clamp(v,d.min,d.max):d.initial;if(d.step>0)v=d.min+std::round((v-d.min)/d.step)*d.step;
            if(i<slots*Fields)setField(p.fx[i/Fields],int(i%Fields),v);else if(!preserveMaster)setGlobal(p,int(i-slots*Fields),v);
        }
        apply(p,preserveMaster);int id=int(t.getProperty("selection",-1));select(id>=-1&&id<32+bankCount*slotsPerBank?id:-1,t.getProperty("title","User patch").toString());clearUndo();return true;
    }
    void getStateInformation(juce::MemoryBlock& b)override{if(auto xml=saveXml())copyXmlToBinary(*xml,b);}
    void setStateInformation(const void* data,int n)override{if(n>0&&n<1024*1024)if(auto xml=getXmlFromBinary(data,n))loadXml(*xml,false);}
    juce::String store(int b,int i,juce::String title){auto xml=saveXml();title=cleanName(title,selectionName());xml->setAttribute("title",title);xml->setAttribute("selection",32+b*32+i);auto e=banks.store(b,i,title,xml->toString());if(e.isEmpty())select(32+b*32+i,title);return e;}
    juce::String recall(int b,int i){MemoryBank bank;auto e=banks.load(b,bank);if(e.isNotEmpty())return e;if(i<0||i>=32||!bank.slots[i].used())return "Empty slot";
        auto xml=juce::XmlDocument::parse(bank.slots[i].patch);if(!xml||!loadXml(*xml,true))return "Invalid patch";select(32+b*32+i,bank.slots[i].name);return {};}
};
#include "Editor.h"
juce::AudioProcessorEditor* Processor::createEditor(){return new Editor(*this);}
}
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter(){return new breath::Processor();}
#ifdef BREATH_UI_SMOKE
int breathUiSmoke(const char* directory){
    juce::ScopedJuceInitialiser_GUI gui;
    auto p=std::make_unique<breath::Processor>();using namespace breath;
    auto folder=juce::File::getCurrentWorkingDirectory().getChildFile(juce::String::fromUTF8(directory));
    if(!folder.createDirectory().wasOk())return 1;
    auto bankDir=folder.getChildFile("test-memory");bankDir.deleteRecursively();p->banks=BankMemory(bankDir);
    auto ed=std::unique_ptr<Editor>(static_cast<Editor*>(p->createEditor()));
    auto verify=[&](auto&& self,juce::Component& parent)->bool{
        for(int i=0;i<parent.getNumChildComponents();++i){auto* c=parent.getChildComponent(i);if(!c->isVisible())continue;
            auto id=c->getComponentID();
            if(id.isNotEmpty()){
                auto& d=definitions();auto it=std::find_if(d.begin(),d.end(),[&](const ParamDef& a){return a.id==id;});
                if(it!=d.end()&&(!parent.getLocalBounds().contains(c->getBounds())||c->getWidth()<42||c->getHeight()<30)){std::cerr<<"Clipped control: "<<id.toStdString()<<"\n";return false;}}
            if(auto* s=dynamic_cast<juce::Slider*>(c)){if(s->findColour(juce::Slider::textBoxTextColourId)!=juce::Colours::black){std::cerr<<"Slider text color incorrect\n";return false;}}
            if(!self(self,*c))return false;
        }return true;
    };
    for(auto z:{juce::Point<int>{1110,730},{1350,780},{1800,1000}}){ed->setSize(z.x,z.y);if(!verify(verify,*ed))return 2;}
    p->loadFactory(30);ed->setSize(1350,780);
    {auto image=ed->createComponentSnapshot(ed->getLocalBounds(),true,1.f);juce::FileOutputStream stream(folder.getChildFile("Breath-Controlled-FX.png"));juce::PNGImageFormat png;if(!stream.openedOk()||!png.writeImageToStream(image,stream))return 3;}
    if(p->getLatencySamples()!=0)return 4;
    p->prepareToPlay(48000,64);Patch q;q.limiter=false;p->apply(q);
    juce::AudioBuffer<float> data(2,64);data.clear();data.setSample(0,0,.33f);data.setSample(1,0,-.21f);juce::MidiBuffer midi;
    p->processBlock(data,midi);if(std::abs(data.getSample(0,0)-.33f)>1.e-6f||std::abs(data.getSample(1,0)+.21f)>1.e-6f)return 5;
    q.fx[0].type=Lowpass;q.fx[0].source=2;q.fx[1].type=Phaser;q.fx[1].source=ccAftertouch;q.midiThru=true;
    p->apply(q);midi.addEvent(juce::MidiMessage::controllerEvent(1,2,91),2);midi.addEvent(juce::MidiMessage::channelPressureChange(1,113),20);
    p->processBlock(data,midi);if(midi.getNumEvents()!=2||p->mods[0].load()<.7f||p->mods[1].load()<.88f)return 6;
    q.midiThru=false;p->apply(q);p->processBlock(data,midi);if(!midi.isEmpty())return 7;
    p->loadFactory(13);q=p->snapshot();q.fx[0].locked=true;p->apply(q);
    auto old=p->snapshot();ed->testRandom(false);auto next=p->snapshot();
    if(next.fx[0].type!=old.fx[0].type||next.fx[0].amount!=old.fx[0].amount||!unique(next)||active(next)<2)return 8;
    ed->testUndo();auto restored=p->snapshot();for(int i=0;i<slots;++i)for(int j=0;j<Fields;++j)if(std::abs(getField(old.fx[i],j)-getField(restored.fx[i],j))>1.e-5)return 9;
    if(p->store(0,0,"Nebula custom").isNotEmpty())return 10;p->loadFactory(21);if(p->store(0,1,"Old speaker custom").isNotEmpty())return 11;
    auto other=std::make_unique<Processor>();other->banks=BankMemory(bankDir);
    if(other->recall(0,0).isNotEmpty()||other->snapshot().fx[0].type!=old.fx[0].type||other->selectionName()!="Nebula custom")return 12;
    auto bankFile=folder.getChildFile("test.breathfxbank");if(other->banks.exportBank(0,bankFile).isNotEmpty()||other->banks.importBank(1,bankFile).isNotEmpty()||other->recall(1,1).isNotEmpty()||other->selectionName()!="Old speaker custom")return 13;
    juce::MemoryBlock state;other->getStateInformation(state);other->loadFactory(0);other->setStateInformation(state.getData(),int(state.getSize()));if(other->selectionName()!="Old speaker custom")return 14;
    auto bad=folder.getChildFile("bad.breathfxbank");bad.replaceWithText("<invalid/>");if(other->banks.importBank(1,bad).isEmpty())return 15;
    ed->testBank(0);{auto image=ed->createComponentSnapshot(ed->getLocalBounds(),true,1.f);juce::FileOutputStream stream(folder.getChildFile("Breath-FX-User-Bank.png"));juce::PNGImageFormat png;if(!stream.openedOk()||!png.writeImageToStream(image,stream))return 16;}
    bankDir.deleteRecursively();bankFile.deleteFile();bad.deleteFile();
    std::cout<<"GUI size/black-value tests, host MIDI & 0 samples, randomizer/undo, persistent user banks and project state passed.\n";return 0;
}
#endif
