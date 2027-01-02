#include "RandomPatch.h"
#include <iostream>
#include <set>
#include <string>
#include "AeroSpaceFX.h"
int main(){
    std::set<std::string> ids;
    for(const auto& d:aero::definitions()){
        if(!ids.insert(d.id).second){std::cerr<<"Duplicate ID: "<<d.id;return 1;}
        for(size_t n=0;n<aero::names.size();++n){
            auto p=aero::preset(int(n));float v=d.get(p);
            if(v<d.min||v>d.max){std::cerr<<"Out of range: "<<d.id<<" preset "<<n<<" value "<<v;return 1;}
            d.set(p,v);
            if(std::abs(d.get(p)-v)>.0001){std::cerr<<"Broken setter: "<<d.id;return 1;}
        }
    }
    {
        aero::SpaceFX fx;fx.prepare(48000);
        aero::Patch p;fx.update(p);
        auto dry=fx.render(.23f);if(dry.l!=.23f||dry.r!=.23f)return 7;
        for(int group=0;group<3;++group)for(int t=1;t<=(group==0?6:group==1?3:4);++t){
            p=aero::Patch{};
            if(group==0){p.spaceType=t;p.spaceWet=.8;}
            if(group==1){p.delayType=t;p.delayWet=.8;}
            if(group==2){p.reverbType=t;p.reverbWet=.8;}
            fx.reset();fx.update(p);double change=0,energy=0;
            for(int j=0;j<96000;++j){float x=.2f*std::sin(float(2*aero::pi*220*j/48000.));auto y=fx.render(x);
                if(!std::isfinite(y.l)||!std::isfinite(y.r)||std::abs(y.l)>1.f||std::abs(y.r)>1.f)return 8;
                if(j>48000){change+=std::abs(x-y.l)+std::abs(x-y.r);energy+=y.l*y.l+y.r*y.r;}
            }
            if(change<10||energy<1){std::cerr<<"FX test failed "<<group<<"/"<<t<<"\n";return 9;}
        }
        fx.update(aero::Patch{});auto bypass=fx.render(.23f);if(bypass.l!=.23f||bypass.r!=.23f)return 10;
    }
    {
        aero::SpaceFX fx;fx.prepare(48000);
        for(double hz:{110.,220.,440.,880.}) {
            aero::Patch p;p.spaceType=2;p.spaceAmount=.75;p.spaceCharacter=.65;p.spaceWet=.8;
            fx.reset();fx.update(p);
            double diff=0,power=0,stereo=0,octSin=0,octCos=0;
            for(int j=0;j<96000;++j){
                double a=2*aero::pi*hz*j/48000.;float x=.15f*std::sin(a);
                auto y=fx.render(x);
                if(j>=48000){double l=y.l-x,r=y.r-x;diff+=l*l+r*r;power+=2*x*x;stereo+=(l-r)*(l-r);octSin+=l*std::sin(2*a);octCos+=l*std::cos(2*a);}
            }
            if(diff<power*.08||stereo<power*.005||std::hypot(octSin,octCos)<10.){std::cerr<<"Weak shimmer at "<<hz<<" Hz\n";return 11;}
            p.spaceWet=0;fx.update(p);auto dry=fx.render(.17f);if(dry.l!=.17f||dry.r!=.17f)return 12;
        }
        for(double bpm:{90.,120.,150.}){
            for(int div:{1,3,7,9,10,14}){
                aero::Patch p;p.delayType=1;p.delayWet=1;p.delayFeedback=.6;p.delaySync=div;
                fx.reset();fx.update(p,bpm);
                const int expected=int(std::round(aero::syncedDelaySeconds(div,bpm)*48000.));
                int echo=-1;
                for(int j=0;j<=expected+5;++j){auto y=fx.render(j==0?.25f:0.f);if(j>0&&std::abs(y.l)>.005f){echo=j;break;}}
                if(std::abs(echo-expected)>1){std::cerr<<"Wrong sync time "<<bpm<<"/"<<div<<": "<<echo<<" vs "<<expected<<"\n";return 13;}
            }
        }
        if(aero::syncedDelaySeconds(9,0)!=.5||aero::syncedDelaySeconds(0,120)!=0)return 14;
        aero::Patch p;p.delayType=1;p.delayFeedback=.5;p.delayWet=1;p.delayTime=.5;
        fx.reset();fx.update(p,90);int freeEcho=-1;
        for(int j=0;j<22400;++j){auto y=fx.render(j==0?.25f:0.f);if(j&&std::abs(y.l)>.005f){freeEcho=j;break;}}
        if(std::abs(freeEcho-22320)>1)return 15;
        p=aero::Patch{};p.driveType=2;p.driveAmount=.85;p.driveWet=1;p.reverbType=3;p.reverbAmount=.8;p.reverbWet=.9;p.delayType=3;p.delayWet=.8;p.delayFeedback=.5;
        std::vector<float> route;
        for(int order=0;order<2;++order){
            p.fxOrder=order;fx.reset();fx.update(p);double difference=0;
            for(int j=0;j<96000;++j){float x=j<12000?.3f*std::sin(2*aero::pi*220*j/48000.):0.f;auto y=fx.render(x);if(order==0)route.push_back(y.l);else difference+=std::abs(y.l-route[j]);}
            if(order&&difference<10){std::cerr<<"Routing has no effect\n";return 16;}
        }
        p=aero::Patch{};p.compMix=1;p.compThreshold=-24;p.compRatio=6;p.compAttack=5;p.compRelease=100;
        fx.reset();fx.update(p);double measured=0,uncompressed=0;
        for(int j=0;j<48000;++j){float x=.5f*std::sin(2*aero::pi*220*j/48000.);auto y=fx.render(x);if(j>24000){measured+=y.l*y.l;uncompressed+=x*x;}if(std::abs(y.l)>1.f)return 17;}
        if(measured>uncompressed*.25||measured<uncompressed*.001)return 18;
        std::cout<<"Shimmer octave/stereo, tempo/free delay, routing and linked compressor checks passed\n";
    }
    for(int n=0;n<32;++n){
        aero::SpaceFX fx;fx.prepare(48000);auto p=aero::preset(n);fx.update(p,120);
        aero::Engine e;e.p=p;e.prepare(48000);e.noteOn(1,69,100);e.control(1,2,100);
        double energy=0,change=0;
        for(int j=0;j<72000;++j){if(j==36000)e.noteOff(1,69);auto x=e.render();auto y=fx.render(x);
            if(!std::isfinite(y.l)||!std::isfinite(y.r)||std::abs(y.l)>1.f||std::abs(y.r)>1.f)return 19;
            if(j<36000)energy+=y.l*y.l+y.r*y.r;change+=std::abs(y.l-x)+std::abs(y.r-x);}
        if(energy<1.||(n<8?change!=0:change<1.)){std::cerr<<"Invalid complete factory chain "<<n<<"\n";return 20;}
    }
    static_assert(aero::names.size()==32,"AeroHarmonic has 32 factory sounds");
    for(size_t n=0;n<aero::names.size();++n){
        auto p=aero::preset(int(n));
        if(aero::matchingFactory(p)!=int(n)){std::cerr<<"Factory name mismatch: "<<n<<"\n";return 1;}
        p.outputDb=-20.;p.breathMode=2;p.breathCc=21;p.attackMs=40.;
        if(aero::matchingFactory(p)!=int(n)){std::cerr<<"Preserved controller setting changed factory name\n";return 1;}
        p.level[0]=p.level[0]>.5?p.level[0]-.01:p.level[0]+.01;
        if(aero::matchingFactory(p)>=0){std::cerr<<"Edited tone falsely identified as factory\n";return 1;}
        aero::Engine e;e.p=aero::preset(int(n));e.prepare(48000.);e.noteOn(1,69,100);
        auto measure=[&](int cc){
            e.control(1,2,cc);double sum=0.;
            for(int i=0;i<24000;++i){
                auto v=e.render();
                if(!std::isfinite(v)||std::abs(v)>.951f)return -1.;
                if(i>=16000)sum+=v*v;
            }
            return std::sqrt(sum/8000.);
        };
        auto soft=measure(35),strong=measure(110);
        if(soft<.0005||strong<.005||strong<soft*1.35){std::cerr<<"Factory breath response failed: "<<aero::names[n]<<" "<<soft<<" / "<<strong<<"\n";return 1;}
        std::cout<<aero::names[n]<<": RMS "<<soft<<" -> "<<strong<<"\n";
    }
    for(unsigned seed=0;seed<256;++seed){
        auto p=aero::randomPatch(seed);
        for(const auto& d:aero::definitions()){
            float v=d.get(p);
            if(!std::isfinite(v)||v<d.min||v>d.max){std::cerr<<"Random out of range: "<<d.id<<" / seed "<<seed<<"\n";return 1;}
        }
        if(seed<24){
            aero::ActiveEngine e;e.p=p;e.prepare(48000.);e.noteOn(1,69,100);e.control(1,2,100);
            double sum=0.;
            for(int i=0;i<18000;++i){
                auto v=e.render();
                if(!std::isfinite(v)||std::abs(v)>.951f){std::cerr<<"Random nonfinite sample\n";return 1;}
                if(i>10000)sum+=v*v;
            }
            if(std::sqrt(sum/7999.)<.003){std::cerr<<"Random sound too quiet: "<<seed<<"\n";return 1;}
        }
    }
    std::cout<<aero::productName<<": "<<ids.size()<<" parameter IDs; "<<aero::names.size()<<" factory patches; 256 random parameter sets and 24 random sound checks passed\n";
}
