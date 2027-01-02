#include "Engine.h"
#include "Presets.h"
#include "BuiltInWaves.h"
#include "BankFile.h"
#include <iostream>
#include <fstream>
#include <stdexcept>
#include <string>
#include <random>
#include <memory>
using namespace ewi;
void check(bool good,const char* why){if(!good)throw std::runtime_error(why);}
double rms(Engine& e,int count){
    double sum=0;
    for(int i=0;i<count;i++){float v=e.sample();check(std::isfinite(v),"non-finite sample");check(std::abs(v)<=1.00001,"output outside saturation bounds");sum+=v*v;}
    return std::sqrt(sum/count);
}
Values clean(){auto p=defaults();p[1]=3;p[5]=p[7]=p[25]=p[26]=p[31]=p[36]=p[41]=p[51]=p[52]=0;p[10]=12000;p[11]=0;p[13]=0;p[17]=1;p[18]=10;return p;}
double frequency(Engine& e,int count,double sr){
    int crossings=0;float prev=e.sample();
    for(int i=1;i<count;i++){auto next=e.sample();if(prev<=0&&next>0)crossings++;prev=next;}
    return crossings*sr/count;
}
int main(int argc,char** argv){
    try{
        check(parameterCount==62,"parameter count");
        Cycle cycle{};for(int i=0;i<N;i++)cycle[i]=float(.5*std::sin(2*pi*i/N)+.15*std::sin(2*pi*7*i/N)+.1);
        auto wave=Wave::fromCycle(cycle);check(wave.loaded,"valid wave rejected");
        double mean=0,peak=0;for(auto v:wave.tables[0]){mean+=v;peak=std::max(peak,std::abs(double(v)));}
        check(std::abs(mean/N)<1e-6&&std::abs(peak-.9)<1e-6,"DC removal/normalization");
        check(!Wave::fromCycle({}).loaded,"silent wave accepted");check(!Wave::fromSamples(cycle.data(),15).loaded,"short WAV accepted");
        double high=0;for(int i=0;i<N;i++)high+=wave.tables[9][i]*std::sin(2*pi*7*i/N);check(std::abs(high/N)<1e-6,"mip harmonic removal");
        Engine e;e.waves[0]=wave;e.waves[1]=wave;
        for(int i=0;i<12;i++){
            std::array<float,2048> samples{};for(int j=0;j<2048;j++)samples[j]=waveData[i][j]/32768.f;
            check(Wave::fromSamples(samples.data(),2048).loaded,"embedded wave rejected");
        }
        bool factoryWaves[21]{};
        check(factoryCount==32,"32 factory presets expected");
        for(int i=0;i<factoryCount;i++){
            for(int j=0;j<i;j++)check(std::string(factoryNames[j])!=factoryNames[i],"duplicate factory name");
            auto q=factory(i);check(q[24]==-9&&q[15]==0&&q[50]==0&&q[63]==0&&q[64]==0&&q[55]==0&&q[59]==0,"factory preset must be mono and FX off");for(auto d:parameters)check(q[d.id]>=d.min&&q[d.id]<=d.max,"factory preset out of range");
            factoryWaves[int(q[1])]=true;factoryWaves[int(q[3])]=true;
            e.prepare(48000);q[14]=0;e.setParameters(q);e.midi(0x90,60,100);check(rms(e,24000)>1e-5,"silent factory preset");
        }
        for(int i=9;i<=20;i++)check(factoryWaves[i],"factory banks omit a standard wave");
        check(migrateV4PresetIndex(4)==-1&&migrateV4PresetIndex(5)==4&&migrateV4PresetIndex(15)==64&&migrateV4PresetIndex(270)==319,"0.8 factory index migration");
        check(meisterCount==32&&fixedPresetCount==64&&totalPresets==320,"32+32+256 bank structure");
        check(migrateV5PresetIndex(-1)==-1&&migrateV5PresetIndex(0)==0&&migrateV5PresetIndex(31)==31,"v0.9.0 factory selection migration");
        for(int i=0;i<256;i++)check(migrateV5PresetIndex(32+i)==64+i,"v0.9.0 user slot migration");
        // Compare actual supplied bank file with the exact embedded values. User WAV
        // slots have already been replaced with their equivalent Sine fallback.
        BankFile meisterFile;
        bool checkFile=argc>1;
        if(checkFile){
            std::ifstream in(argv[1],std::ios::binary);
            check(bool(in),"cannot open packaged Meister Wind 1 bank");
            std::ostringstream bytes;bytes<<in.rdbuf();
            check(decodeBank(bytes.str(),meisterFile)&&!meisterFile.hasWaveData&&meisterFile.name==meisterBankName,"invalid Meister Wind 1 bank");
        }
        for(int i=0;i<meisterCount;i++){
            const auto& q=meisterValues[i];
            if(checkFile)check(meisterFile.entries[i].used&&meisterFile.entries[i].name==meisterNames[i]&&meisterFile.entries[i].values==q,"embedded Meister Wind 1 differs from packaged bank");
            for(auto d:parameters)check(q[d.id]>=d.min&&q[d.id]<=d.max,"Meister Wind 1 value out of range");
            for(int id:{1,3})check(q[id]!=7&&q[id]!=8,"Meister Wind 1 depends on a custom WAV");
            check(q[63]==0||q[64]==0||q[63]!=q[64],"duplicate Meister Wind effect");
            check(!presetSkip(54)&&!presetSkip(58)&&!presetSkip(61)&&!presetSkip(62),"Meister Wind effect curves/caps must load");
            for(int breath:{45,100,127}){
                e.prepare(48000);
                e.setParameters(q);e.midi(0xb0,2,breath);e.midi(0x90,60,100);
                check(rms(e,24000)>1e-6,"silent Meister Wind 1 preset");
            }
        }
        check(meisterValues[15][1]==3&&meisterValues[19][1]==3&&meisterValues[20][3]==3,"empty WAV fallback");
        for(double sr:{44100.,48000.,96000.}){
            e.prepare(sr);
            auto p=clean();e.setParameters(p);e.midi(0x90,69,100);check(rms(e,2000)<1e-7,"no-breath note audible");
            e.midi(0xb0,2,127);check(rms(e,int(sr*.12))>.05,"CC2 breath missing");rms(e,int(sr*.1));
            check(std::abs(frequency(e,int(sr*.25),sr)-440)<6,"A4 pitch incorrect");
            e.midi(0xe0,0,96);check(std::abs(frequency(e,int(sr*.25),sr)-440*std::pow(2,1./12))<6,"pitch bend incorrect");
            e.midi(0xe0,0,64);e.midi(0x90,72,100);check(std::abs(frequency(e,int(sr*.25),sr)-523.25)<6,"mono legato note priority");
            e.midi(0x80,72,0);check(std::abs(frequency(e,int(sr*.25),sr)-440)<6,"mono note stack return");
            e.midi(0x80,69,0);rms(e,int(sr*.1));check(rms(e,500)<1e-7,"note release not silent");
            p[14]=2;e.prepare(sr);e.setParameters(p);e.midi(0x90,60,90);e.midi(0xb0,11,127);check(rms(e,int(sr*.1))>.05,"CC11 missing");
            p[14]=3;e.prepare(sr);e.setParameters(p);e.midi(0x90,60,90);e.midi(0xd0,127,0);check(rms(e,int(sr*.1))>.05,"channel pressure missing");
            e.midi(0xa0,60,0);rms(e,int(sr*.15));check(rms(e,500)<1e-5,"poly pressure zero not silent");
            p[14]=0;p[50]=1;e.prepare(sr);e.setParameters(p);for(int i=0;i<6;i++)e.midi(0x90,48+i*3,90);
            check(rms(e,int(sr*.08))>.03,"polyphonic output missing");e.midi(0xb0,123,0);rms(e,int(sr*.1));check(rms(e,500)<1e-7,"poly all notes off failed");
            // Stress every waveform combination (paired cyclically), every filter, poly/mono, sync & morph.
            for(int ft=0;ft<10;ft++)for(int w=0;w<21;w++)for(int mode=0;mode<2;mode++){
                e.prepare(sr);auto q=defaults();q[1]=w;q[3]=(w+3)%21;q[12]=ft;q[14]=0;q[42]=mode;q[44]=mode;q[50]=mode;q[11]=80;q[41]=50;q[48]=2.4;e.setParameters(q);
                e.midi(0x90,36,110);if(mode)e.midi(0x90,61,100);
                check(rms(e,4000)>1e-5,"silent filter/wave case");e.midi(0xb0,123,0);rms(e,int(sr*.15));check(rms(e,200)<1e-7,"stress release not silent");
            }
        }
        // Test actual FX implementations, mapping and chain, not just configuration.
        for(double shape:{.25,1.,4.})for(double limit:{1.,64.,127.})for(double depth:{0.,35.,100.}){
            check(fxMap(0,shape,limit,depth)==0,"curve zero");
            check(std::abs(fxMap(limit/127.,shape,limit,depth)-depth*.01)<1e-12,"MAX IN threshold");
            check(std::abs(fxMap(1,shape,limit,depth)-depth*.01)<1e-12,"MAX IN saturation");
        }
        check(fxMap(.5,2,127,100)<fxMap(.5,1,127,100),"curve shape");
        std::mt19937 gen(37);std::uniform_real_distribution<double> distrib(0.,1.);auto rand=[&]{return distrib(gen);};
        auto q=defaults();q[53]=120;q[57]=74;int counts[3]{};bool saw127=false,saw100=false;bool seen[fxCount+1]{};
        for(int i=0;i<100000;i++){
            randomFx(q,rand);int a=int(q[63]),b=int(q[64]);check(a>=0&&a<=fxCount&&b>=0&&b<=fxCount&&(a==0||a!=b),"duplicate/random FX type");
            counts[(a>0)+(b>0)]++;seen[a]=seen[b]=true;
            check(q[53]==120&&q[57]==74,"randomize changes source");
            for(int j=0;j<2;j++)if(q[fxTypeIds[j]]){
                double d=q[fxDepthIds[j]],m=q[fxMaxIds[j]],c=q[fxCurveIds[j]];
                check(d>=5&&d<=100&&m>=40&&m<=127&&c>=.25&&c<=4,"random parameter bounds");
                saw127|=m==127;saw100|=d>99.9;
            }else check(q[fxDepthIds[j]]==0,"Off effect has depth");
        }
        for(bool n:seen)check(n,"random FX type unreachable");
        check(counts[2]>59000&&counts[2]<63000&&counts[0]>4000&&counts[0]<6000&&saw127&&saw100,"random distribution");
        check(migratePresetIndex(7)==5&&migratePresetIndex(8)==-1&&migratePresetIndex(20)==64&&migratePresetIndex(51)==95,"legacy preset mapping");
        q=defaults();q[12]=10;migrateLegacyWah(q);check(q[12]==3&&q[63]==7&&q[55]>0,"legacy Wah migration");
        for(double sr:{44100.,48000.,96000.,192000.}){
            for(int type=1;type<=fxCount;type++){
                FxSlot fx;fx.prepare(sr);fx.configure(type,50);
                // Zero depth on a fresh FX must be sample-exact dry, including reverb.
                for(int n=0;n<2000;n++){
                    double x=.2*std::sin(2*pi*440*n/sr);auto y=fx.process({x,x},0,50);
                    check(y.l==x&&y.r==x,"zero-depth FX not transparent");
                }
                fx.prepare(sr);fx.configure(type,50);double diff=0,stereoDiff=0;
                for(int n=0;n<int(sr*.25);n++){
                    double x=.23*std::sin(2*pi*440*n/sr)+.12*std::sin(2*pi*1760*n/sr);
                    auto y=fx.process({x,x},1,50);
                    check(std::isfinite(y.l)&&std::isfinite(y.r)&&std::abs(y.l)<4&&std::abs(y.r)<4,"unstable FX");
                    diff+=std::abs(y.l-x)+std::abs(y.r-x);stereoDiff+=std::abs(y.l-y.r);
                }
                check(diff>1e-2,"selected effect makes no difference");
                if(type==1||type==5||type==8)check(stereoDiff>.01,"stereo effect is mono");
            }
        }
        // Verify channel pressure is separate from poly pressure for FX; CC2/other CC mapping and reset.
        e.prepare(48000);q=clean();q[14]=0;q[53]=120;q[63]=6;q[55]=100;q[57]=74;q[64]=3;q[59]=100;e.setParameters(q);
        e.midi(0xd0,96,0);check(std::abs(e.modInput(120)-96./127)<1e-12,"FX channel pressure missing");
        e.midi(0xa0,60,10);check(std::abs(e.modInput(120)-96./127)<1e-12,"poly pressure mistakenly controls FX");
        e.midi(0xb0,74,80);check(std::abs(e.modInput(74)-80./127)<1e-12,"FX CC74 missing");
        e.midi(0xb0,2,127);check(e.modInput(2)==1&&e.modInput(121)==1&&e.modInput(-1)==0,"source selection");
        e.midi(0xb0,121,0);check(e.modInput(2)==0&&e.modInput(74)==0&&e.modInput(120)==0,"reset controllers");
        e.midi(0xd0,127,0);e.midi(0xb0,74,127);e.midi(0x90,69,100);check(rms(e,24000)>.001,"two FX engine silent");
        // Compare duplicate types against a single slot: slot two must bypass, sample for sample.
        {
            auto a=std::make_unique<Engine>(),b=std::make_unique<Engine>();auto v=clean();v[14]=0;v[53]=121;v[57]=121;v[55]=95;v[59]=100;v[63]=v[64]=6;
            a->prepare(48000);b->prepare(48000);a->setParameters(v);v[64]=0;b->setParameters(v);
            a->midi(0x90,60,90);b->midi(0x90,60,90);
            for(int i=0;i<10000;i++){auto x=a->sampleStereo(),y=b->sampleStereo();check(x.l==y.l&&x.r==y.r,"duplicate slot processed twice");}
        }
        // Master reverb is a separate hall; 0% is exactly dry, tails decay when left on.
        for(double sr:{44100.,48000.,96000.,192000.}){
            MasterReverb f;f.prepare(sr);
            for(int i=0;i<1000;i++){auto y=f.process({.25,-.2},0);check(y.l==.25&&y.r==-.2,"master hall not dry at zero");}
            for(int i=0;i<int(sr*.1);i++)f.process({},1);
            f.process({.5,.5},1);
            double early=0,late=0,stereo=0;
            for(int i=0;i<int(sr*5);i++){auto y=f.process({},1);double a=std::max(std::abs(y.l),std::abs(y.r));check(std::isfinite(a)&&a<4,"hall unstable");if(i<sr)early=std::max(early,a);if(i>=sr*4)late=std::max(late,a);stereo+=std::abs(y.l-y.r);}
            check(early>1e-4&&late<early*.02&&stereo>1e-3,"hall tail not stereo/decaying");
            for(int i=0;i<int(sr*.25);i++)f.process({},0);
            auto dry=f.process({.25,-.2},0);check(dry.l==.25&&dry.r==-.2,"hall zero bypass after fade");
        }
        // Randomize never selects unavailable User WAVs, resets volume and removes interval/sub,
        // leaves independent reverb and controllers unchanged, reaches all standard waves.
        bool wavesSeen[21]{};
        for(int i=0;i<5000;i++){
            auto v=defaults();v[15]=73;v[24]=6;v[6]=12;v[7]=85;v[53]=120;v[57]=1;v[9]=-1;v[50]=1;
            randomSound(v,rand,[](int){return false;});
            check(v[15]==73&&v[24]==-9&&v[6]==0&&v[7]==0&&v[53]==120&&v[57]==1&&v[9]==-1&&v[50]==1,"sound randomizer changed global/failed pitch or volume reset");
            for(int id:{1,3}){int w=int(v[id]);check(w>=0&&w<=20&&w!=6&&w!=7&&w!=8,"random invalid waveform");wavesSeen[w]=true;}
        }
        for(int w=9;w<=20;w++)check(wavesSeen[w],"standard wave unreachable");
        // Native portable bank, including names with spaces/UTF8, max effect, custom cycle and volume.
        {
            BankFile a,b;a.name="My Winds";a.entries[31].used=true;a.entries[31].name="Reed \"Solo\"";
            a.entries[31].values[1]=20;a.entries[31].values[24]=-1.5;a.entries[31].values[63]=12;a.entries[31].values[64]=11;a.entries[31].values[61]=127;
            a.waves[0].loaded=true;a.waves[0].name="My waveform";a.waves[0].cycle=cycle;
            auto shared=encodeCommonBank(a);
            check(decodeBank(shared,b)&&!b.hasWaveData&&b.entries[31].used&&!b.entries[0].used&&b.name==a.name&&b.entries[31].name==a.entries[31].name&&b.entries[31].values==a.entries[31].values,"shared bank round trip");
            auto serialized=encodeBank(a);
            check(decodeBank(serialized,b),"native bank decode failed");
            check(b.name==a.name&&b.entries[31].name==a.entries[31].name&&b.entries[31].values==a.entries[31].values&&!b.entries[0].used&&b.hasWaveData&&b.waves[0].cycle==cycle&&!b.waves[1].loaded,"native bank round trip");
            check(!decodeBank(serialized+"extra",b)&&!decodeBank("EWI_VST3_BANK_V1\n",b)&&!decodeBank(std::string(1048577,'x'),b),"malformed bank accepted");
            std::array<double,25+32*96> old{};old[0]=4;old[1]=84;old[2]=101;old[3]=115;old[4]=116;
            for(int i=0;i<32;i++)old[25+i*96]=-1;
            old[25]=1;old[26]=65;for(auto d:parameters)old[25+25+d.id]=d.initial;old[25+25+1]=20;old[25+25+24]=-2;
            std::ostringstream o;o<<"EWI_WAV_LOADER_BANK_V1\n";for(double x:old)o<<x<<'\n';
            check(decodeBank(o.str(),b)&&!b.hasWaveData&&b.name=="Test"&&b.entries[0].used&&b.entries[0].values[1]==20&&b.entries[0].values[24]==-2,"legacy JSFX bank import failed");
        }
        std::cout<<"PASS: 62 parameters; 32 mono/FX-off factories; 32 Meister Wind 1 presets tested at three breath levels; 12 embedded waves; 1260 oscillator/filter/mode cases; CC2/CC11/AT, MIDI routing, legato/poly, WAV mipmaps.\n"
                 <<"PASS: 12 stereo FX at 44.1/48/96/192 kHz; zero-depth exact dry; stereo FX; MIDI curves/caps/CC/AT; duplicate slot guard; legacy Wah/preset index migration; independent hall; random pitch/volume invariants; native/shared bank codec; 100000 randomizations ("<<counts[2]<<" dual, "<<counts[1]<<" single, "<<counts[0]<<" off).\n";
        return 0;
    }catch(const std::exception& ex){std::cerr<<"FAIL: "<<ex.what()<<"\n";return 1;}
}
