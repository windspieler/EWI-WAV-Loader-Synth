#include <juce_audio_utils/juce_audio_utils.h>
#include "RandomPatch.h"
#include <optional>
#include <atomic>
#include <memory>
#include <cstring>
#include <mutex>
#include "AeroBankMemory.h"
#include "AeroSpaceFX.h"
#include "MeisterWindLogo.h"

namespace aero {
using APVTS=juce::AudioProcessorValueTreeState;
static juce::StringArray options(const char* x) { return juce::StringArray::fromTokens(x,"|",""); }
static APVTS::ParameterLayout layout(){
    APVTS::ParameterLayout l; ActivePatch init=preset(0);
    for(const auto& d:definitions()){
        juce::ParameterID id{d.id,1};
        const auto display=juce::String(d.group)+" "+d.label;
        if(*d.choices)
            l.add(std::make_unique<juce::AudioParameterChoice>(id,display,options(d.choices),int(d.get(init))));
        else {
            juce::NormalisableRange<float> range(d.min,d.max,d.step);
            if(d.skewCentre>d.min&&d.skewCentre<d.max)range.setSkewForCentre(d.skewCentre);
            l.add(std::make_unique<juce::AudioParameterFloat>(id,display,range,d.get(init)));
        }
    }
    return l;
}
class Processor final:public juce::AudioProcessor{
public:
    APVTS params;
    BankMemory banks;
    std::atomic<int> selectedUser{-1};
    juce::String userTitle()const{std::lock_guard<std::mutex> l(titleMutex);return selectedTitle;}
    void selectUser(int i,juce::String title){std::lock_guard<std::mutex> l(titleMutex);selectedTitle=std::move(title);selectedUser.store(i);}
    std::unique_ptr<juce::XmlElement> saveXml(){
        auto state=params.copyState();state.setProperty("userSlot",selectedUser.load(),nullptr);state.setProperty("userName",userTitle(),nullptr);return state.createXml();
    }
    juce::String store(int b,int slot,juce::String title){
        title=cleanName(title,"User patch");auto xml=saveXml();xml->setAttribute("userSlot",b*slotsPerBank+slot);xml->setAttribute("userName",title);
        auto error=banks.store(b,slot,title,xml->toString());if(error.isEmpty())selectUser(b*slotsPerBank+slot,title);return error;
    }
    juce::String recall(int b,int slot){
        if(slot<0||slot>=slotsPerBank)return "Invalid slot";
        MemoryBank bank;auto error=banks.load(b,bank);if(error.isNotEmpty())return error;
        auto& item=bank.slots[size_t(slot)];if(!item.used())return "Empty slot";
        auto xml=juce::XmlDocument::parse(item.patch);if(!xml||!loadXml(*xml,true))return "Invalid patch";
        selectUser(b*slotsPerBank+slot,item.name);return {};
    }
    std::atomic<float> meter{0.f};
    std::atomic<int> playing{-1};
    std::atomic<bool> panicRequested{false};
    Processor():juce::AudioProcessor(BusesProperties().withOutput("Output",juce::AudioChannelSet::stereo(),true)),
        params(*this,nullptr,stateTag,layout()){
        for(auto& d:definitions())values.push_back(params.getRawParameterValue(d.id));
        setLatencySamples(8);
    }
    const juce::String getName()const override{return productName;}
    bool acceptsMidi()const override{return true;}
    bool producesMidi()const override{return false;}
    bool isMidiEffect()const override{return false;}
    double getTailLengthSeconds()const override{
        return 240.;
    }
    int getNumPrograms()override{return 1;}
    int getCurrentProgram()override{return 0;}
    void setCurrentProgram(int)override{}
    const juce::String getProgramName(int)override{return "Current";}
    void changeProgramName(int,const juce::String&)override{}
    bool hasEditor()const override{return true;}
    juce::AudioProcessorEditor* createEditor()override;
    bool isBusesLayoutSupported(const BusesLayout& l)const override{
        return l.getMainOutputChannelSet()==juce::AudioChannelSet::mono()||l.getMainOutputChannelSet()==juce::AudioChannelSet::stereo();
    }
    void prepareToPlay(double sr,int)override{
        readPatch(false);engine.prepare(sr);
        spaceFX->prepare(sr);
        meter.store(0);playing.store(-1);
    }
    void releaseResources()override{engine.panic();
        spaceFX->reset();
    }
    void reset()override{engine.panic();
        spaceFX->reset();
    }
    void processBlock(juce::AudioBuffer<float>& b,juce::MidiBuffer& midi)override{
        juce::ScopedNoDenormals guard;
        readPatch(true);
        if(panicRequested.exchange(false)){engine.panic();
            spaceFX->reset();
        }
        double bpm=120.;
        if(auto* playHead=getPlayHead())if(auto position=playHead->getPosition())if(auto tempo=position->getBpm())bpm=*tempo;
        spaceFX->update(engine.p,bpm);
        b.clear();
        int at=0;
        auto fill=[&](int end){
            auto* left=b.getNumChannels()?b.getWritePointer(0):nullptr;
            auto* right=b.getNumChannels()>1?b.getWritePointer(1):nullptr;
            while(at<end){
                auto out=spaceFX->render(float(engine.render()));
                if(left)left[at]=right?out.l:.5f*(out.l+out.r);
                if(right)right[at]=out.r;
                ++at;
            }
        };
        for(const auto item:midi){
            fill(juce::jlimit(at,b.getNumSamples(),item.samplePosition));
            const auto m=item.getMessage();int ch=m.getChannel();
            if(m.isNoteOn()) engine.noteOn(ch,m.getNoteNumber(),m.getVelocity());
            else if(m.isNoteOff()) engine.noteOff(ch,m.getNoteNumber());
            else if(m.isController()) engine.control(ch,m.getControllerNumber(),m.getControllerValue());
            else if(m.isPitchWheel()) engine.bend(ch,m.getPitchWheelValue());
            else if(m.isChannelPressure())engine.aftertouch(ch,m.getChannelPressureValue());
        }
        fill(b.getNumSamples());
        midi.clear();meter.store(float(engine.meter()),std::memory_order_relaxed);playing.store(engine.note(),std::memory_order_relaxed);
    }
    void getStateInformation(juce::MemoryBlock& dest)override{
        auto xml=saveXml();copyXmlToBinary(*xml,dest);
    }
    void setStateInformation(const void* data,int bytes)override{
        if(auto xml=getXmlFromBinary(data,bytes))loadXml(*xml);
    }
    bool loadXml(const juce::XmlElement& xml,bool preserveGlobal=false){
        if(!xml.hasTagName(stateTag))return false;
        auto state=juce::ValueTree::fromXml(xml);if(!state.isValid())return false;
        int slot=int(state.getProperty("userSlot",-1));auto name=state.getProperty("userName").toString();
        state.removeProperty("userSlot",nullptr);state.removeProperty("userName",nullptr);
        if(slot<0||slot>=bankCount*slotsPerBank||name.isEmpty()){slot=-1;name=juce::String();}
        auto current=snapshot();ActivePatch defaults;
        for(const auto& d:definitions()){auto child=state.getChildWithProperty("id",d.id);
            if(!child.isValid()){child=juce::ValueTree("PARAM");child.setProperty("id",d.id,nullptr);state.appendChild(child,nullptr);}
            double v=preserveGlobal&&d.preserve?d.get(current):double(child.getProperty("value",d.get(defaults)));
            child.setProperty("value",std::isfinite(v)?juce::jlimit(double(d.min),double(d.max),v):double(d.get(defaults)),nullptr);}
        selectUser(slot,name);
        params.replaceState(state);panicRequested.store(true);return true;
    }
    ActivePatch snapshot()const{
        ActivePatch x;
        const auto& defs=definitions();
        for(size_t i=0;i<defs.size();++i)if(values[i])defs[i].set(x,values[i]->load(std::memory_order_relaxed));
        return x;
    }
    void factory(int n){
        if(n<0||n>=int(names.size()))return;
        applyPatch(preset(n),false);
    }
    void applyPatch(const ActivePatch& p,bool toneOnly){
        selectUser(-1,{});
        for(auto& d:definitions()){
            if(d.preserve||(toneOnly&&std::strcmp(d.page,"Performance")==0))continue;
            if(auto* par=params.getParameter(d.id)){
                par->beginChangeGesture();par->setValueNotifyingHost(par->convertTo0to1(d.get(p)));par->endChangeGesture();
            }
        }
        panicRequested.store(true);
    }
private:
    mutable std::mutex titleMutex;juce::String selectedTitle;
    ActiveEngine engine;
    std::unique_ptr<SpaceFX> spaceFX=std::make_unique<SpaceFX>();
    std::vector<std::atomic<float>*> values;
    void readPatch(bool resetSource){
        const auto oldChannel=engine.p.channel,oldMode=engine.p.breathMode,oldCc=engine.p.breathCc;
        const auto& defs=definitions();
        for(size_t i=0;i<defs.size();++i)
            if(values[i]){auto v=values[i]->load(std::memory_order_relaxed);if(std::isfinite(v))defs[i].set(engine.p,juce::jlimit(defs[i].min,defs[i].max,v));}
        if(resetSource&&(oldChannel!=engine.p.channel||oldMode!=engine.p.breathMode||(engine.p.breathMode==2&&oldCc!=engine.p.breathCc)))engine.panic();
    }
};

#include "AeroEditor.h"
juce::AudioProcessorEditor* Processor::createEditor(){return new Editor(*this);}
}
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter(){return new aero::Processor();}

#if defined(AERO_UI_SMOKE_TEST)
#include <set>
#include <iostream>
int aeroHarmonicUiSmokeTest(const char* directory){
    juce::ScopedJuceInitialiser_GUI gui;
    aero::Processor processor;
    auto editor=std::unique_ptr<aero::Editor>(static_cast<aero::Editor*>(processor.createEditor()));
    auto* factory=dynamic_cast<juce::ComboBox*>(editor->findChildWithID("factoryPresets"));
    if(!factory||factory->getNumItems()!=int(aero::names.size())||factory->getSelectedId()!=1)return 5;
    for(int id=2;id<=int(aero::names.size());++id){
        factory->setSelectedId(id,juce::sendNotificationSync);
        if(factory->getSelectedId()!=id||factory->getText()!=aero::names[size_t(id-1)]||
            aero::matchingFactory(processor.snapshot())!=id-1){std::cerr<<"Factory selector failed at "<<id<<'\n';return 6;}
    }
    // Reopening the editor (and restoring a host state) must not lose the preset name.
    juce::MemoryBlock state;processor.getStateInformation(state);
    editor.reset();processor.factory(0);processor.setStateInformation(state.getData(),int(state.getSize()));
    editor.reset(static_cast<aero::Editor*>(processor.createEditor()));
    factory=dynamic_cast<juce::ComboBox*>(editor->findChildWithID("factoryPresets"));
    if(!factory||factory->getSelectedId()!=int(aero::names.size()))return 7;
    processor.params.getParameter("level0")->setValueNotifyingHost(.42f);
    editor.reset();editor.reset(static_cast<aero::Editor*>(processor.createEditor()));
    factory=dynamic_cast<juce::ComboBox*>(editor->findChildWithID("factoryPresets"));
    if(!factory||factory->getSelectedId()!=0)return 8;
    factory->setSelectedId(1,juce::sendNotificationSync);
    auto base=juce::File::getCurrentWorkingDirectory().getChildFile(juce::String::fromUTF8(directory));
    if(!base.createDirectory().wasOk())return 1;
    auto bankDir=base.getChildFile("test-banks");bankDir.deleteRecursively();processor.banks=aero::BankMemory(bankDir);
    processor.factory(15);
    if(processor.store(0,0,"Glass test").isNotEmpty()||processor.banks.renameBank(0,"Test Bank").isNotEmpty())return 9;
    processor.factory(28);if(processor.store(0,31,"Air test").isNotEmpty())return 10;
    auto other=std::make_unique<aero::Processor>();other->banks=aero::BankMemory(bankDir);
    auto* out=other->params.getParameter("outputDb");out->setValueNotifyingHost(out->convertTo0to1(-22.f));
    if(other->recall(0,0).isNotEmpty()||other->userTitle()!="Glass test"||aero::matchingFactory(other->snapshot())!=15||std::abs(other->snapshot().outputDb+22.)>.11)return 11;
    auto bankFile=base.getChildFile("test.aerobank");
    if(other->banks.exportBank(0,bankFile).isNotEmpty()||other->banks.importBank(1,bankFile).isNotEmpty()||other->recall(1,31).isNotEmpty()||other->userTitle()!="Air test")return 12;
    other->getStateInformation(state);other->factory(0);other->setStateInformation(state.getData(),int(state.getSize()));
    if(other->selectedUser.load()!=63||other->userTitle()!="Air test")return 13;
    if(aero::matchingFactory(other->snapshot())!=28||other->snapshot().fxOrder!=1||other->snapshot().driveType!=3||other->snapshot().delaySync!=12||other->snapshot().compMix<.7)return 18;
    // Simulate a pre-0.4.0 saved state: keep previous IDs, omit appended FX parameters.
    auto legacy=other->saveXml();auto tree=juce::ValueTree::fromXml(*legacy);
    for(const char* id:{"delaySync","fxOrder","driveType","driveAmount","driveTone","driveWet","compThreshold","compRatio","compAttack","compRelease","compMakeup","compMix"}){
        auto child=tree.getChildWithProperty("id",id);if(child.isValid())tree.removeChild(child,nullptr);
    }
    auto oldXml=tree.createXml();
    if(!other->loadXml(*oldXml))return 19;
    auto migrated=other->snapshot();
    if(migrated.delaySync||migrated.fxOrder||migrated.driveType||migrated.compMix!=0.||
       std::abs(migrated.level[0]-aero::preset(28).level[0])>.001)return 20;
    if(other->banks.erase(1,31).isNotEmpty()||other->recall(1,31).isEmpty())return 14;
    auto bad=base.getChildFile("bad.aerobank");bad.replaceWithText("<bad/>");if(other->banks.importBank(0,bad).isEmpty()||other->recall(0,0).isNotEmpty())return 15;
    processor.recall(0,0);editor.reset();editor.reset(static_cast<aero::Editor*>(processor.createEditor()));
    factory=dynamic_cast<juce::ComboBox*>(editor->findChildWithID("factoryPresets"));
    if(!factory||factory->getText()!="Glass test")return 16;
    factory->setSelectedId(32,juce::sendNotificationSync);if(processor.userTitle()!="Air test")return 17;
    bankFile.deleteFile();bad.deleteFile();bankDir.deleteRecursively();processor.factory(0);editor.reset();editor.reset(static_cast<aero::Editor*>(processor.createEditor()));
    std::cout<<"Persistent banks, host state, name, import/export, invalid bank rejection and global output retention passed\n";
    std::set<std::string> seen;
    auto verify=[&](auto&& self,juce::Component& parent)->bool{
        for(int i=0;i<parent.getNumChildComponents();++i){
            auto* c=parent.getChildComponent(i);if(!c->isVisible())continue;
            const auto id=c->getComponentID();
            if(id.isNotEmpty()){
                auto& defs=aero::definitions();auto it=std::find_if(defs.begin(),defs.end(),[&](const aero::Def& d){return id==d.id;});
                if(it!=defs.end()){
                    if(!parent.getLocalBounds().contains(c->getBounds())||c->getWidth()<80||c->getHeight()<65){std::cerr<<"Clipped control: "<<id.toStdString()<<'\n';return false;}
                    seen.insert(id.toStdString());
                }
            }
            if(auto* slider=dynamic_cast<juce::Slider*>(c)){
                bool blackText=false;
                for(int j=0;j<slider->getNumChildComponents();++j)
                    if(auto* label=dynamic_cast<juce::Label*>(slider->getChildComponent(j)))
                        blackText|=label->findColour(juce::Label::textColourId)==juce::Colours::black;
                if(!blackText){std::cerr<<"Slider value is not black: "<<slider->getName()<<'\n';return false;}
            }
            if(!self(self,*c))return false;
        }return true;
    };
    for(auto sz:{juce::Point<int>{1080,620},{1180,650},{1560,860}}){
        editor->setSize(sz.x,sz.y);seen.clear();
        for(int perf:{0,1,2,3}){
            editor->setPage(perf);if(!verify(verify,*editor))return 2;
            if(sz.x==1180){
                auto image=editor->createComponentSnapshot(editor->getLocalBounds(),true,1.f);
                auto file=base.getChildFile(perf==3?"Meister-Wind-Dynamics.png":perf==2?"Meister-Wind-FX.png":perf?"Meister-Wind-Performance.png":"Meister-Wind-Sound.png");
                juce::FileOutputStream stream(file);juce::PNGImageFormat png;
                if(!stream.openedOk()||!png.writeImageToStream(image,stream))return 3;
            }
        }
        if(seen.size()!=aero::definitions().size()){std::cerr<<"Not all parameters exposed: "<<seen.size()<<'\n';return 4;}
        std::cout<<"AeroHarmonic editor: "<<sz.x<<" x "<<sz.y<<", all "<<seen.size()<<" controls in bounds\n";
    }
    return 0;
}
#endif
