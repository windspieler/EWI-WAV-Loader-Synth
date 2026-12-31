#pragma once
#include "Engine.h"
#include <iomanip>
#include <locale>
#include <sstream>
#include <string>
namespace ewi {
// Portable bank format, independent of JUCE/host/ReaScript. Native UTF-8 banks
// include the two shared User WAV cycles; legacy JSFX banks contain parameters only.
struct BankEntry { bool used=false; std::string name; Values values=defaults(); };
struct BankWave { bool loaded=false; std::string name; Cycle cycle{}; };
struct BankFile { std::string name; std::array<BankEntry,32> entries{}; std::array<BankWave,2> waves{}; bool hasWaveData=true; };
inline void sanitizeBankValues(Values& v){
    for(auto d:parameters) v[d.id]=std::isfinite(v[d.id])?std::clamp(v[d.id],d.min,d.max):d.initial;
    if(v[63]==v[64])v[64]=0;
}
inline std::string encodeBank(const BankFile& b){
    std::ostringstream o;o.imbue(std::locale::classic());o<<std::setprecision(17);
    o<<"EWI_VST3_BANK_V1\n"<<std::quoted(b.name)<<'\n';
    for(auto& p:b.entries){o<<int(p.used);if(p.used){o<<' '<<std::quoted(p.name);for(auto v:p.values)o<<' '<<v;}o<<'\n';}
    for(auto& w:b.waves){
        o<<int(w.loaded);if(w.loaded){o<<' '<<std::quoted(w.name);for(auto x:w.cycle)o<<' '<<x;}o<<'\n';
    }
    return o.str();
}
// Common JSFX/VST3 bank: ASCII labels, raw parameter IDs, no custom wave data.
inline std::string encodeCommonBank(const BankFile& b){
    std::array<double,25+32*96> a{};
    auto putName=[&](int base,const std::string& n){
        int count=0;
        for(unsigned char c:n){
            if(count==24)break;
            if(c<32||c>126||c=='|'||c=='<'||c=='>'||c=='!'||c=='#')c='_';
            a[base+1+count++]=c;
        }
        a[base]=count;
    };
    putName(0,b.name);
    for(int i=0;i<32;i++){
        int base=25+96*i;const auto& entry=b.entries[i];
        if(!entry.used){a[base]=-1;continue;}
        putName(base,entry.name);auto v=entry.values;sanitizeBankValues(v);
        for(auto d:parameters)if(d.id!=15)a[base+25+d.id]=v[d.id];
    }
    std::ostringstream o;o.imbue(std::locale::classic());o<<std::setprecision(17);
    o<<"EWI_WAV_LOADER_BANK_V1\n";for(double x:a)o<<x<<'\n';return o.str();
}
inline bool decodeBank(const std::string& data,BankFile& dest){
    if(data.empty()||data.size()>1048576)return false;
    std::istringstream in(data);in.imbue(std::locale::classic());
    std::string magic;if(!(in>>magic))return false;
    BankFile b;
    auto readName=[&](std::string& s){return bool(in>>std::quoted(s))&&s.size()<=512&&s.find('\0')==std::string::npos;};
    if(magic=="EWI_VST3_BANK_V1"){
        if(!readName(b.name))return false;
        int n;
        for(auto& p:b.entries){
            if(!(in>>n)||(n!=0&&n!=1))return false;
            p.used=n==1;
            if(p.used){if(!readName(p.name))return false;for(auto& x:p.values)if(!(in>>x)||!std::isfinite(x))return false;sanitizeBankValues(p.values);}
        }
        for(auto& w:b.waves){
            if(!(in>>n)||(n!=0&&n!=1))return false;
            w.loaded=n==1;
            if(w.loaded){if(!readName(w.name))return false;for(auto& x:w.cycle)if(!(in>>x)||!std::isfinite(x)||std::abs(x)>1e6f)return false;}
        }
    }else if(magic=="EWI_WAV_LOADER_BANK_V1"){
        // Import a previously exported JSFX/Lua bank, without requiring Lua.
        std::array<double,25+32*96> a{};
        for(auto& x:a)if(!(in>>x)||!std::isfinite(x)||std::abs(x)>=1e12)return false;
        auto name=[&](int base,std::string& s){
            auto n=a[base];if(n<0||n>24||std::floor(n)!=n)return false;
            for(int j=1;j<=int(n);j++){double c=a[base+j];if(c<32||c>126||std::floor(c)!=c)return false;s.push_back(char(c));}
            return true;
        };
        if(!name(0,b.name))return false;
        for(int i=0;i<32;i++){
            int base=25+96*i;auto& p=b.entries[i];
            if(a[base]==-1)continue;
            if(!name(base,p.name))return false;
            p.used=true;
            for(auto d:parameters)if(d.id!=15)p.values[d.id]=a[base+25+d.id];
            sanitizeBankValues(p.values);
        }
        b.hasWaveData=false;
    }else return false;
    in>>std::ws;if(!in.eof())return false;
    dest=std::move(b);return true;
}
}
