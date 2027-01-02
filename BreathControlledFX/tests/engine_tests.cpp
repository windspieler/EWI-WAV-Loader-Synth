#include "Engine.h"
#include <iostream>
#include <stdexcept>
#include <memory>
using namespace breath;
void check(bool b,const char* s){if(!b)throw std::runtime_error(s);}
int main(){try{
    auto e=std::make_unique<Engine>();
    check(Engine::latencySamples==0,"Host latency");
    Slot s;s.minimum=.1f;s.maximum=.9f;check(std::abs(mapCurve(0,s)-.1f)<.001f&&std::abs(mapCurve(1,s)-.9f)<.001f,"Curve endpoints");
    s.invert=true;check(mapCurve(0,s)>mapCurve(1,s),"Inversion");s.invert=false;s.curve=1;check(mapCurve(.5f,s)<.3f,"Exponential");
    s.curve=-1;check(mapCurve(.5f,s)>.7f,"Log curve");
    e->prepare(48000);Patch p;p.limiter=false;p.outputDb=0;p.mix=0;p.fx[0].type=Hall;e->update(p);auto out=e->render({.42f,-.27f});check(std::abs(out.l-.42f)<1e-6&&std::abs(out.r+.27f)<1e-6,"Dry identity / immediate signal");
    p.mix=1;p.bypass=true;e->update(p);out=e->render({.42f,-.27f});check(out.l==.42f&&out.r==-.27f,"Bypass identity");
    p.bypass=false;p.channel=2;e->update(p);e->control(1,2,127);check(e->raw(2)==0,"MIDI channel");e->control(2,2,127);e->pressure(2,65);check(e->raw(2)==1&&e->raw(ccAftertouch)>.5f,"CC/AT");
    for(double rate:{44100.,48000.,96000.}){
        e->prepare(float(rate));
        for(int t=1;t<Count;++t){
            Patch test;test.limiter=false;test.fx[0].type=t;test.fx[0].source=fixed;test.fx[0].amount=.75f;test.fx[0].character=.55f;test.fx[0].mix=.8f;e->update(test);e->reset();
            double change=0,energy=0;for(int i=0;i<int(rate*.75);++i){float x=.42f*std::sin(float(2*pi*220*i/rate))+.12f*std::sin(float(2*pi*660*i/rate));float y=.29f*std::sin(float(2*pi*277*i/rate));
                auto z=e->render({x,y});check(std::isfinite(z.l)&&std::isfinite(z.r),"Nonfinite effect");change+=std::abs(z.l-x)+std::abs(z.r-y);energy+=z.l*z.l+z.r*z.r;}
            if(change<.01){std::cerr<<"No audible change: "<<fxInfo[t].name<<"\n";return 2;}check(energy>1.,"Unexpected silence");
        }
    }
    for(unsigned seed=0;seed<1500;++seed){
        Patch patch=factory(int(seed%32));patch.intensity=.7f;patch.outputDb=-3;patch.ceiling=-4;patch.channel=4;
        check(randomize(patch,seed),"Randomize all failed");check(unique(patch)&&active(patch)>=2&&active(patch)<=5,"Random slots/uniqueness");
        for(auto& sl:patch.fx)if(sl.type!=Off){check(sl.source==(isStatic(sl.type)?fixed:2),"Random source policy");}
        check(patch.outputDb==-3&&patch.ceiling==-4&&patch.channel==4,"Master settings changed");
        auto original=patch;patch.fx[0].locked=true;check(randomize(patch,seed+7,true),"Parameter randomize failed");
        check(patch.fx[0].type==original.fx[0].type&&patch.fx[0].amount==original.fx[0].amount,"Lock failure");
        for(int i=0;i<slots;++i)check(patch.fx[i].type==original.fx[i].type,"Parameter mode changed effect ID");
        if(seed<60){e->prepare(48000);patch.outputDb=12;patch.limiter=true;patch.ceiling=-1;e->update(patch);for(int i=0;i<2000;++i){e->control(4,2,i%128);auto z=e->render({float(std::sin(i*.1)*3),float(std::cos(i*.1)*3)});check(std::abs(z.l)<=db(-1)+1e-6&&std::abs(z.r)<=db(-1)+1e-6,"Limiter ceiling");}}
    }
    Patch dupe;dupe.fx[0].type=Lowpass;dupe.fx[1].type=Lowpass;dupe.fx[0].locked=dupe.fx[1].locked=true;check(!randomize(dupe,2),"Locked duplicate not rejected");
    Patch bad;bad.fx[0].type=Room;bad.fx[0].locked=true;check(!randomize(bad,2),"Locked unsafe source not rejected");
    for(int i=0;i<32;++i){
        auto q=factory(i);check(unique(q)&&active(q)>=2,"Factory recipe");
        for(auto& sl:q.fx)if(sl.type!=Off){
            check(sl.mix>=.85f&&sl.amount>=.9f,"Factory intensity");
            check(sl.source==(isStatic(sl.type)?fixed:2)&&sl.target==0&&!sl.invert,"Factory source");
            check(mapCurve(0,sl)<.001f&&mapCurve(1,sl)>=.95f,"Factory curve range");
        }
        e->prepare(48000);e->update(q);e->reset();e->control(1,2,127);
        double energy=0,change=0;
        for(int j=0;j<96000;++j){
            float x=.25f*std::sin(float(2*pi*220*j/48000.));
            auto z=e->render({x,x});check(std::isfinite(z.l)&&std::isfinite(z.r),"Factory finite");
            if(j>48000){energy+=z.l*z.l+z.r*z.r;change+=std::abs(z.l-x)+std::abs(z.r-x);}
        }
        if(energy<=1.||change<=10.){std::cerr<<"Factory audible failure: "<<presetNames[i]<<" "<<energy<<" "<<change<<"\n";return 3;}
    }
    check(std::isfinite(Engine::softLimit(std::numeric_limits<float>::quiet_NaN(),.8f)),"NaN protection");
    std::cout<<Count-1<<" effects x 3 sample rates; 1500 random chains + parameter/lock tests; 32 presets; MIDI, zero-latency dry/bypass, peak limiter passed.\n";return 0;
}catch(std::exception& e){std::cerr<<e.what()<<"\n";return 1;}}
