#include "PluginProcessor.h"
#include "PluginEditor.h"
#include <cstring>
#include "Presets.h"
#include "BuiltInWaves.h"
#include "BankFile.h"

using namespace juce;
AudioProcessorValueTreeState::ParameterLayout EwiProcessor::layout(){
    AudioProcessorValueTreeState::ParameterLayout l;
    for(auto d:ewi::parameters){
        ParameterID pid{id(d.id),1};
        if(*d.choices){
            auto choices=StringArray::fromTokens(d.choices,"|","");
            l.add(std::make_unique<AudioParameterChoice>(pid,d.name,choices,int(d.initial)));
        }else{
            NormalisableRange<float> r(float(d.min),float(d.max),float(d.step));
            if(d.id==10){
                r=NormalisableRange<float>(float(d.min),float(d.max),
                    [](float a,float b,float n){return a*std::pow(b/a,n);},
                    [](float a,float b,float v){return std::log(v/a)/std::log(b/a);},
                    [](float a,float b,float v){return std::clamp(std::round(v),a,b);});
            }
            l.add(std::make_unique<AudioParameterFloat>(pid,d.name,r,float(d.initial)));
        }
    }
    return l;
}
EwiProcessor::EwiProcessor():AudioProcessor(BusesProperties().withOutput("Output",AudioChannelSet::stereo(),true)),
 state(*this,nullptr,"EWI_PARAMS",layout()){
    for(auto d:ewi::parameters)raw[d.id]=state.getRawParameterValue(id(d.id));
    for(auto& x:scope)x.store(0,std::memory_order_relaxed);
    for(auto& x:fxInput)x.store(0,std::memory_order_relaxed);
}
bool EwiProcessor::isBusesLayoutSupported(const BusesLayout& l)const{
    return l.inputBuses.isEmpty() && (l.getMainOutputChannelSet()==AudioChannelSet::stereo()||l.getMainOutputChannelSet()==AudioChannelSet::mono());
}
double EwiProcessor::get(int k)const{return raw[k]?raw[k]->load():0;}
void EwiProcessor::set(int k,double v){
    if(auto* param=state.getParameter(id(k))){
        param->beginChangeGesture();param->setValueNotifyingHost(param->convertTo0to1(float(v)));param->endChangeGesture();
    }
}
void EwiProcessor::prepareToPlay(double sr,int){
    engine.prepare(sr);scopeWrite=0;scopePos.store(0);level.store(0);
    for(auto& x:scope)x.store(0,std::memory_order_relaxed);
    for(auto& x:fxInput)x.store(0,std::memory_order_relaxed);
    const std::lock_guard<std::mutex> lock(waveMutex);engine.waves=storedWaves;changed=false;
}
void EwiProcessor::processBlock(AudioBuffer<float>& buffer,MidiBuffer& midi){
    ScopedNoDenormals noDenormals;
    buffer.clear();
    {std::unique_lock<std::mutex> lock(waveMutex,std::try_to_lock);if(lock.owns_lock()&&changed){engine.waves=storedWaves;changed=false;}}
    ewi::Values v{};for(auto d:ewi::parameters)v[d.id]=raw[d.id]->load(std::memory_order_relaxed);
    engine.setParameters(v);
    int pos=0,ns=buffer.getNumSamples();auto channels=buffer.getArrayOfWritePointers();int num=buffer.getNumChannels();
    auto render=[&](int end){for(;pos<end;pos++){
        auto stereo=engine.sampleStereo();float s=float((stereo.l+stereo.r)*.5);
        if(num==1)channels[0][pos]=s;
        else if(num>=2){channels[0][pos]=float(stereo.l);channels[1][pos]=float(stereo.r);}
        scope[scopeWrite].store(s,std::memory_order_relaxed);scopeWrite=(scopeWrite+1)&1023;}};

    for(const auto meta:midi){
        render(std::clamp(meta.samplePosition,0,ns));
        const auto* d=meta.data;
        if(meta.numBytes>=2&&d[0]>=0x80&&d[0]<0xf0)engine.midi(int(d[0]),int(d[1])&127,meta.numBytes>2?int(d[2])&127:0);
    }
    render(ns);for(int i=0;i<2;i++)fxInput[i].store(float(engine.modInput(int(v[ewi::fxSourceIds[i]]))),std::memory_order_relaxed);scopePos.store(scopeWrite,std::memory_order_relaxed);level.store(float(engine.meter),std::memory_order_relaxed);midi.clear();
}
String EwiProcessor::loadWave(int slot,const File& file){
    if(slot<0||slot>=2)return "Invalid slot";
    if(!file.hasFileExtension("wav"))return "Please choose a WAV file.";
    WavAudioFormat format;
    auto stream=file.createInputStream();if(!stream)return "Cannot open this WAV file.";
    std::unique_ptr<AudioFormatReader> reader(format.createReaderFor(stream.release(),true));
    if(!reader||reader->numChannels<1)return "Cannot read this WAV file.";
    int n=int(std::min<juce::int64>(reader->lengthInSamples,262144/int(reader->numChannels)));
    if(n<16)return "WAV is too short (minimum 16 frames).";
    AudioBuffer<float> data(1,n);
    if(!reader->read(&data,0,n,0,true,false))return "Could not read the WAV samples.";
    auto w=ewi::Wave::fromSamples(data.getReadPointer(0),n);
    if(!w.loaded)return "WAV is silent or has no usable AC signal.";
    {const std::lock_guard<std::mutex> lock(waveMutex);storedWaves[slot]=std::move(w);names[slot]=file.getFileNameWithoutExtension();changed=true;}
    return {};
}
void EwiProcessor::loadBuiltIn(int slot,int index){
    if(slot<0||slot>=2||index<0||index>=12)return;
    auto w=ewi::standardWaves()[index];
    if(w.loaded){const std::lock_guard<std::mutex> lock(waveMutex);storedWaves[slot]=std::move(w);names[slot]=ewi::waveNames[index];changed=true;}
}
String EwiProcessor::presetName(int i) const {
    if(i<0)return "(random)";
    if(i<ewi::factoryCount)return ewi::factoryNames[i];
    if(i<ewi::fixedPresetCount)return ewi::meisterNames[i-ewi::factoryCount];
    if(i>=ewi::totalPresets)return {};
    const std::lock_guard<std::mutex> lock(presetMutex);
    return presets[i-ewi::fixedPresetCount].used?presets[i-ewi::fixedPresetCount].name:String("(empty)");
}
void EwiProcessor::selectPreset(int i){
    if(i<0||i>=ewi::totalPresets)return;
    ewi::Values v{};
    if(i<ewi::factoryCount)v=ewi::factory(i);
    else if(i<ewi::fixedPresetCount)v=ewi::meisterValues[i-ewi::factoryCount];
    else {const std::lock_guard<std::mutex> lock(presetMutex);if(!presets[i-ewi::fixedPresetCount].used)return;v=presets[i-ewi::fixedPresetCount].values;}
    for(auto d:ewi::parameters)if(!(i<ewi::factoryCount?ewi::factorySkip(d.id):ewi::presetSkip(d.id)))set(d.id,v[d.id]);
    presetIndex.store(i);
}
void EwiProcessor::stepPreset(int delta){
    int i=std::max(0,currentPreset());
    for(int n=0;n<ewi::totalPresets;n++){i=(i+delta+ewi::totalPresets)%ewi::totalPresets;if(i<ewi::fixedPresetCount){selectPreset(i);return;}
        bool used;{const std::lock_guard<std::mutex> lock(presetMutex);used=presets[i-ewi::fixedPresetCount].used;}if(used){selectPreset(i);return;}}
}
String EwiProcessor::storePreset(int slot){
    if(slot<0||slot>=ewi::userPresetCount)return "Invalid user slot.";
    auto warning=refreshUserBanks();if(warning.isNotEmpty())return warning;
    auto name=presetName(currentPreset());
    {const std::lock_guard<std::mutex> lock(presetMutex);auto& p=presets[slot];p.used=true;p.name=name.substring(0,24);
    for(auto d:ewi::parameters)p.values[d.id]=get(d.id);presetIndex.store(slot+ewi::fixedPresetCount);}
    return saveMemoryBank(slot/32);
}
String EwiProcessor::renamePreset(String name){
    auto warning=refreshUserBanks();if(warning.isNotEmpty())return warning;
    int i=currentPreset()-ewi::fixedPresetCount;if(i<0||i>=ewi::userPresetCount||name.trim().isEmpty())return {};
    {const std::lock_guard<std::mutex> lock(presetMutex);if(presets[i].used)presets[i].name=name.trim().substring(0,24);}
    return saveMemoryBank(i/32);
}
String EwiProcessor::bankName(int b) const {
    if(b<0||b>=8)return {};
    const std::lock_guard<std::mutex> lock(presetMutex);
    return bankNames[b].isEmpty()?"User Bank "+String(b+1):bankNames[b];
}
String EwiProcessor::renameBank(int b,String name){
    if(b<0||b>=8)return "Invalid bank";
    auto warning=refreshUserBanks();if(warning.isNotEmpty())return warning;
    {const std::lock_guard<std::mutex> lock(presetMutex);bankNames[b]=name.trim().substring(0,24);}
    return saveMemoryBank(b);
}
ewi::BankFile EwiProcessor::snapshotBank(int b,bool includeWaves) const{
    ewi::BankFile data;
    {
        const std::lock_guard<std::mutex> lock(presetMutex);
        data.name=bankNames[b].toStdString();
        for(int i=0;i<32;i++){
            const auto& p=presets[32*b+i];auto& dest=data.entries[i];
            dest.used=p.used;dest.name=p.name.toStdString();dest.values=p.values;
        }
    }
    if(includeWaves){
        const std::lock_guard<std::mutex> lock(waveMutex);
        for(int i=0;i<2;i++){auto& w=data.waves[i];w.loaded=storedWaves[i].loaded;w.name=names[i].substring(0,128).toStdString();w.cycle=storedWaves[i].cycle;}
    }
    return data;
}
File EwiProcessor::memoryFile(int b){
    return File::getSpecialLocation(File::userApplicationDataDirectory)
      .getChildFile("EWI Instruments").getChildFile("EWI WAV Loader Synth")
      .getChildFile("User Banks").getChildFile("Bank"+String(b+1)+".ewibank");
}
String EwiProcessor::saveMemoryBank(int b){
    auto file=memoryFile(b);
    if(file.existsAsFile()){
        ewi::BankFile existing;
        if(!ewi::decodeBank(file.loadFileAsString().toStdString(),existing))
            return "Cannot overwrite invalid memory bank: "+file.getFullPathName();
    }
    auto result=file.getParentDirectory().createDirectory();
    if(result.failed())return result.getErrorMessage();
    auto encoded=ewi::encodeBank(snapshotBank(b,false));
    return file.replaceWithText(String::fromUTF8(encoded.data(),int(encoded.size())))?String():String("Could not save user memory: ")+file.getFullPathName();
}
String EwiProcessor::refreshUserBanks(){
    // UI thread only. Disk banks are shared by all instances; old project-only slots
    // are recovered into free positions when a project or a host preset is opened.
    const bool merge=memoryNeedsMerge.exchange(false);
    String warning;
    for(int b=0;b<8;b++){
        auto file=memoryFile(b);bool exists=file.existsAsFile(),dirty=false;
        ewi::BankFile disk;
        if(exists&&!ewi::decodeBank(file.loadFileAsString().toStdString(),disk)){
            warning="Invalid memory bank (kept unchanged): "+file.getFullPathName();continue;
        }
        {
            const std::lock_guard<std::mutex> lock(presetMutex);
            if(exists){
                if(merge&&disk.name.empty()&&!bankNames[b].isEmpty())dirty=true;
                else bankNames[b]=String::fromUTF8(disk.name.c_str()).substring(0,24);
                for(int i=0;i<32;i++){
                    auto& local=presets[32*b+i];auto& stored=disk.entries[i];
                    if(merge&&local.used&&!stored.used){dirty=true;continue;}
                    if(presetIndex.load()==ewi::fixedPresetCount+32*b+i&&(!stored.used||
                        (local.used&&(local.values!=stored.values||local.name!=String::fromUTF8(stored.name.c_str())))))
                        presetIndex.store(-1);
                    local.used=stored.used;local.name=String::fromUTF8(stored.name.c_str()).substring(0,24);local.values=stored.values;
                }
            }else{
                dirty=!bankNames[b].isEmpty();
                for(int i=0;i<32;i++)dirty=dirty||presets[32*b+i].used;
            }
        }
        if(dirty){auto error=saveMemoryBank(b);if(error.isNotEmpty())warning=error;}
    }
    if(warning.isNotEmpty()&&merge)memoryNeedsMerge.store(true);
    return warning;
}
String EwiProcessor::exportBank(int b,const File& file,bool includeWaves) const{
    if(b<0||b>=8)return "Invalid bank";
    auto data=snapshotBank(b,includeWaves);
    if(data.name.empty())data.name=bankName(b).toStdString();
    auto encoded=includeWaves?ewi::encodeBank(data):ewi::encodeCommonBank(data);
    return file.replaceWithText(String::fromUTF8(encoded.data(),int(encoded.size())))?String():String("Could not save this bank file.");
}
String EwiProcessor::importBank(int b,const File& file){
    if(b<0||b>=8)return "Invalid bank";
    if(!file.existsAsFile()||file.getSize()>1048576)return "Cannot read this bank file.";
    ewi::BankFile data;
    if(!ewi::decodeBank(file.loadFileAsString().toStdString(),data))return "Invalid or unsupported EWI bank file. Nothing was changed.";
    std::array<ewi::Wave,2> restored{};
    if(data.hasWaveData)for(int i=0;i<2;i++)if(data.waves[i].loaded){
        restored[i]=ewi::Wave::fromCycle(data.waves[i].cycle);
        if(!restored[i].loaded)return "Invalid WAV data in bank. Nothing was changed.";
    }
    auto warning=refreshUserBanks();if(warning.isNotEmpty())return warning;
    auto string=[](const std::string& name){return String::fromUTF8(name.data(),int(name.size()));};
    {
        const std::lock_guard<std::mutex> lock(presetMutex);
        bankNames[b]=string(data.name).substring(0,24);
        for(int i=0;i<32;i++){
            auto& p=presets[32*b+i];const auto& source=data.entries[i];
            p.used=source.used;p.name=string(source.name).substring(0,24);p.values=source.values;
        }
        int cur=currentPreset()-ewi::fixedPresetCount;if(cur>=b*32&&cur<(b+1)*32)presetIndex.store(-1);
        undoValid=false;
    }
    if(data.hasWaveData){
        const std::lock_guard<std::mutex> lock(waveMutex);
        storedWaves=std::move(restored);
        for(int i=0;i<2;i++)names[i]=data.waves[i].loaded?string(data.waves[i].name):String();
        changed=true;
    }
    return saveMemoryBank(b);
}
void EwiProcessor::clearWave(int slot){
    if(slot<0||slot>=2)return;
    const std::lock_guard<std::mutex> lock(waveMutex);storedWaves[slot]={};names[slot]=String();changed=true;
}
String EwiProcessor::waveName(int slot)const{const std::lock_guard<std::mutex> l(waveMutex);return names[slot];}
bool EwiProcessor::waveLoaded(int slot)const{const std::lock_guard<std::mutex> l(waveMutex);return storedWaves[slot].loaded;}
double EwiProcessor::preview(int type,double t)const{
    double ph=t-std::floor(t),pw=get(2)/100;
    switch(type){
        case 0:return 2*ph-1;case 1:return ph<pw?1:-1;case 2:return 4*std::abs(ph-.5)-1;
        case 3:return std::sin(2*ewi::pi*ph);
        case 4:{auto saw=[](double q){return 2*(q-std::floor(q))-1;};return (saw(t*.96)+saw(t)+saw(t*1.04))/3*1.1;}
        case 5:return (std::sin(2*ewi::pi*ph)+.5*std::sin(4*ewi::pi*ph)+.25*std::sin(8*ewi::pi*ph))*.6;
        case 6:return ewi::clamp(std::sin(t*91.7)*std::sin(t*57.3+1.3)*1.3+std::sin(t*213.1)*.35,-1,1);
        case 7:case 8:{const std::lock_guard<std::mutex> lock(waveMutex);return storedWaves[type-7].read(ph,0);}
        default:return type>=9&&type<=20?ewi::standardWaves()[type-9].read(ph,0):0;
    }
}
void EwiProcessor::getStateInformation(MemoryBlock& dest){
    auto tree=state.copyState();tree.setProperty("ewiSchema",6,nullptr);ValueTree waves("USER_WAVES");
    {const std::lock_guard<std::mutex> lock(waveMutex);
        for(int i=0;i<2;i++)if(storedWaves[i].loaded){
            ValueTree t("WAVE");t.setProperty("slot",i,nullptr);t.setProperty("name",names[i],nullptr);
            // Serialize portable text base64 of little-endian 32-bit floats (Windows x64 and common desktop platforms).
            MemoryBlock b(storedWaves[i].cycle.data(),sizeof(ewi::Cycle));
            t.setProperty("data",b.toBase64Encoding(),nullptr);waves.appendChild(t,nullptr);
        }
    }
    tree.appendChild(waves,nullptr);
    ValueTree bank("USER_PRESETS");bank.setProperty("current",currentPreset(),nullptr);
    {const std::lock_guard<std::mutex> lock(presetMutex);for(int b=0;b<8;b++)bank.setProperty(Identifier("bank"+String(b)),bankNames[b],nullptr);for(int i=0;i<ewi::userPresetCount;i++)if(presets[i].used){
        ValueTree p("PRESET");p.setProperty("slot",i,nullptr);p.setProperty("name",presets[i].name,nullptr);
        for(auto d:ewi::parameters)p.setProperty(Identifier(id(d.id)),presets[i].values[d.id],nullptr);
        bank.appendChild(p,nullptr);
    }}tree.appendChild(bank,nullptr);if(auto xml=tree.createXml())copyXmlToBinary(*xml,dest);
}
void EwiProcessor::setStateInformation(const void* data,int bytes){
    if(auto xml=getXmlFromBinary(data,bytes)){
        auto tree=ValueTree::fromXml(*xml);if(!tree.hasType("EWI_PARAMS"))return;
        const int schema=int(tree.getProperty("ewiSchema",0));
        const bool legacy=schema<3;
        const auto migrateFx=[schema](ewi::Values& v){if(schema<4){for(int i=0;i<2;i++)if(v[ewi::fxTypeIds[i]]==8){v[ewi::fxTypeIds[i]]=0;v[ewi::fxDepthIds[i]]=0;}}};
        auto wt=tree.getChildWithName("USER_WAVES");
        std::array<ewi::Wave,2> w{};std::array<String,2> n{};
        if(wt.isValid()){
            for(int j=0;j<wt.getNumChildren();j++){
                auto t=wt.getChild(j);if(!t.hasType("WAVE"))continue;int i=int(t.getProperty("slot",-1));if(i<0||i>1)continue;
                MemoryBlock b;auto encoded=t.getProperty("data").toString();
                if(encoded.length()>20000||!b.fromBase64Encoding(encoded)||b.getSize()!=sizeof(ewi::Cycle))continue;
                ewi::Cycle c{};std::memcpy(c.data(),b.getData(),sizeof(c));w[i]=ewi::Wave::fromCycle(c);if(w[i].loaded)n[i]=t.getProperty("name").toString();
            }
            tree.removeChild(wt,nullptr);
        }
        auto bank=tree.getChildWithName("USER_PRESETS");
        {const std::lock_guard<std::mutex> lock(presetMutex);presets={};bankNames={};presetIndex.store(0);
        if(bank.isValid()){
            for(int b=0;b<8;b++)bankNames[b]=bank.getProperty(Identifier("bank"+String(b))).toString().substring(0,24);
            for(int j=0;j<bank.getNumChildren();j++){auto p=bank.getChild(j);int i=int(p.getProperty("slot",-1));if(!p.hasType("PRESET")||i<0||i>=ewi::userPresetCount)continue;
                auto& dest=presets[i];dest.used=true;dest.name=p.getProperty("name").toString().substring(0,24);
                for(auto d:ewi::parameters){
                    double v=double(p.getProperty(Identifier(id(d.id)),d.initial));
                    dest.values[d.id]=std::isfinite(v)?std::clamp(v,d.min,(legacy&&d.id==12)?10.:d.max):d.initial;
                }
                if(legacy)ewi::migrateLegacyWah(dest.values);
                migrateFx(dest.values);
                if(dest.values[63]==dest.values[64])dest.values[64]=0;
            }
            int i=int(bank.getProperty("current",0));if(legacy)i=ewi::migratePresetIndex(i);else if(schema<5)i=ewi::migrateV4PresetIndex(i);else if(schema==5)i=ewi::migrateV5PresetIndex(i);
            if(i>=-1&&i<ewi::totalPresets&&(i<ewi::fixedPresetCount||presets[i-ewi::fixedPresetCount].used))presetIndex.store(i);
            tree.removeChild(bank,nullptr);
        }}
        // APVTS stores denormalised values in PARAM children; initialise missing parameters
        // explicitly so loading an older project never inherits FX from a preceding project.
        auto values=ewi::defaults();
        for(auto d:ewi::parameters){
            auto child=tree.getChildWithProperty("id",id(d.id));
            if(child.isValid()){
                double v=double(child.getProperty("value",d.initial));
                values[d.id]=std::isfinite(v)?std::clamp(v,d.min,(legacy&&d.id==12)?10.:d.max):d.initial;
            }
        }
        if(legacy)ewi::migrateLegacyWah(values);
        migrateFx(values);
        if(values[63]==values[64])values[64]=0;
        for(auto d:ewi::parameters){
            auto child=tree.getChildWithProperty("id",id(d.id));
            if(!child.isValid()){child=ValueTree("PARAM");child.setProperty("id",id(d.id),nullptr);tree.appendChild(child,nullptr);}
            child.setProperty("value",values[d.id],nullptr);
        }
        tree.setProperty("ewiSchema",6,nullptr);
        state.replaceState(tree);
        memoryNeedsMerge.store(true);
        {const std::lock_guard<std::mutex> lock(waveMutex);storedWaves=std::move(w);names=std::move(n);changed=true;}
    }
}
void EwiProcessor::randomize(){
    for(auto d:ewi::parameters)undoValues[d.id]=get(d.id);
    undoValid=true;undoIndex=currentPreset();presetIndex.store(-1);
    auto v=undoValues;
    ewi::randomSound(v,[&](){return rng.nextDouble();},[&](int slot){return waveLoaded(slot);});
    for(auto d:ewi::parameters)if(v[d.id]!=undoValues[d.id])set(d.id,v[d.id]);
}
void EwiProcessor::undoRandom(){if(undoValid){for(auto d:ewi::parameters)if(d.id!=15)set(d.id,undoValues[d.id]);undoValid=false;presetIndex.store(undoIndex);}}
AudioProcessorEditor* EwiProcessor::createEditor(){return new EwiEditor(*this);}
AudioProcessor* JUCE_CALLTYPE createPluginFilter(){return new EwiProcessor();}
