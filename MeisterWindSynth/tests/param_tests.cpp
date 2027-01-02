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
