#include "Engine.h"
#include "Presets.h"
#include "BuiltInWaves.h"
#include <iostream>
#include <stdexcept>
#include <string>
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
int main(){
    try{
        check(parameterCount==49,"parameter count");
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
        for(int i=0;i<20;i++){
            auto q=factory(i);for(auto d:parameters)check(q[d.id]>=d.min&&q[d.id]<=d.max,"factory preset out of range");
            e.prepare(48000);q[14]=0;e.setParameters(q);e.midi(0x90,60,100);check(rms(e,24000)>1e-5,"silent factory preset");
        }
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
            for(int ft=0;ft<11;ft++)for(int w=0;w<9;w++)for(int mode=0;mode<2;mode++){
                e.prepare(sr);auto q=defaults();q[1]=w;q[3]=(w+3)%9;q[12]=ft;q[14]=0;q[42]=mode;q[44]=mode;q[50]=mode;q[11]=80;q[41]=50;q[48]=2.4;e.setParameters(q);
                e.midi(0x90,36,110);if(mode)e.midi(0x90,61,100);
                check(rms(e,4000)>1e-5,"silent filter/wave case");e.midi(0xb0,123,0);rms(e,int(sr*.15));check(rms(e,200)<1e-7,"stress release not silent");
            }
        }
        std::cout<<"PASS: 49 parameters; 3 sample rates; CC2, CC11, channel/poly pressure, pitch bend, mono legato, six voices, all-notes-off, WAV mipmaps, 594 oscillator/filter/mode cases; 20 factory presets; 12 embedded waves.\n";
        return 0;
    }catch(const std::exception& ex){std::cerr<<"FAIL: "<<ex.what()<<"\n";return 1;}
}
