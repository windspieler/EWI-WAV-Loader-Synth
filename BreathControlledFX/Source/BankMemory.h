#pragma once
// Shared, persistent preset banks. One bank file contains all 32 named patches,
// including each patch's own User WAV cycles. No file IO on the audio thread.
namespace breath {
inline constexpr int bankCount=8, slotsPerBank=32;
inline constexpr const char* bankExtension="breathfxbank";
inline constexpr const char* bankTag="BREATH_FX_BANK_V1";
inline juce::String cleanName(juce::String name,juce::String fallback){
    name=name.replaceCharacters("\r\n\t","   ").trim().substring(0,40);
    return name.isEmpty()?fallback:name;
}
struct MemorySlot { juce::String name,patch; bool used()const{return patch.isNotEmpty();} };
struct MemoryBank { juce::String name;std::array<MemorySlot,slotsPerBank> slots; };
class BankMemory {
    juce::File directory;
    static constexpr juce::int64 limit=4*1024*1024;
    static juce::String write(const MemoryBank& bank,const juce::File& file){
        juce::XmlElement xml(bankTag);xml.setAttribute("name",bank.name);
        for(int i=0;i<slotsPerBank;++i)if(bank.slots[size_t(i)].used()){
            auto patch=juce::XmlDocument::parse(bank.slots[size_t(i)].patch);
            if(!patch||!patch->hasTagName(stateTag))return "Invalid patch in bank";
            auto* slot=xml.createNewChildElement("SLOT");slot->setAttribute("index",i);
            slot->setAttribute("name",bank.slots[size_t(i)].name);slot->addChildElement(patch.release());
        }
        auto data=xml.toString();
        if(data.getNumBytesAsUTF8()>size_t(limit))return "Bank exceeds size limit";
        auto result=file.getParentDirectory().createDirectory();if(result.failed())return result.getErrorMessage();
        return file.replaceWithText(data)?juce::String():juce::String("Cannot save bank");
    }
    static juce::String read(const juce::File& file,MemoryBank& dest){
        if(!file.existsAsFile()||file.getSize()<=0||file.getSize()>limit)return "Cannot read bank file";
        auto xml=juce::XmlDocument::parse(file);
        if(!xml||!xml->hasTagName(bankTag))return "Unsupported or invalid Breath FX bank";
        MemoryBank b;b.name=cleanName(xml->getStringAttribute("name"),"User Bank");
        std::array<bool,slotsPerBank> seen{};
        for(auto* child=xml->getFirstChildElement();child!=nullptr;child=child->getNextElement()){
            int i=child->getIntAttribute("index",-1);
            if(!child->hasTagName("SLOT")||i<0||i>=slotsPerBank||seen[size_t(i)]||child->getNumChildElements()!=1)return "Invalid bank slot";
            auto* patch=child->getChildElement(0);
            if(!patch||!patch->hasTagName(stateTag))return "Invalid patch in bank";
            auto text=patch->toString();if(text.getNumBytesAsUTF8()>128*1024)return "Patch exceeds size limit";
            seen[size_t(i)]=true;b.slots[size_t(i)]={cleanName(child->getStringAttribute("name"),"User patch"),text};
        }
        dest=std::move(b);return {};
    }
public:
    explicit BankMemory(juce::File dir=juce::File::getSpecialLocation(juce::File::userApplicationDataDirectory)
                  .getChildFile("Meister Wind").getChildFile("Breath Controlled FX").getChildFile("User Banks")):directory(std::move(dir)){}
    juce::File file(int b)const{return directory.getChildFile("Bank"+juce::String(b+1)+"."+bankExtension);}
    juce::String load(int b,MemoryBank& result)const{
        if(b<0||b>=bankCount)return "Invalid user bank";
        if(!file(b).exists()){result=MemoryBank{};result.name="User Bank "+juce::String(b+1);return {};}
        return read(file(b),result);
    }
    template<class Change>juce::String mutate(int b,Change change){
        // Re-read under a cross-instance/process lock; one edit cannot silently
        // discard changes made to other slots by another plugin instance.
        juce::InterProcessLock lock("MeisterWind_BreathControlledFX_UserBanks");
        if(!lock.enter(1500))return "User banks busy; try again";
        struct Release {juce::InterProcessLock& lock;~Release(){lock.exit();}} release{lock};
        MemoryBank bank;auto error=load(b,bank);if(error.isNotEmpty())return error;
        error=change(bank);if(error.isNotEmpty())return error;
        return write(bank,file(b));
    }
    juce::String store(int b,int slot,juce::String name,juce::String patch){
        if(slot<0||slot>=slotsPerBank||patch.isEmpty())return "Invalid preset slot";
        return mutate(b,[&](MemoryBank& bank)->juce::String{bank.slots[size_t(slot)]={cleanName(name,"User patch"),patch};return {};});
    }
    juce::String renameBank(int b,const juce::String& name){return mutate(b,[&](MemoryBank& x)->juce::String{x.name=cleanName(name,"User Bank "+juce::String(b+1));return {};});}
    juce::String erase(int b,int slot){if(slot<0||slot>=slotsPerBank)return "Invalid preset slot";return mutate(b,[&](MemoryBank& x)->juce::String{x.slots[size_t(slot)]={};return {};});}
    juce::String exportBank(int b,const juce::File& target)const{
        MemoryBank bank;auto error=load(b,bank);return error.isNotEmpty()?error:write(bank,target);
    }
    juce::String importBank(int b,const juce::File& source){
        MemoryBank bank;auto error=read(source,bank);if(error.isNotEmpty())return error;
        return mutate(b,[&](MemoryBank& x)->juce::String{x=std::move(bank);return {};});
    }
};
}
