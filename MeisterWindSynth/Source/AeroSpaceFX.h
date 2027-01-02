#pragma once
#include "Engine.h"
#include "AeroFXEngine.h"
namespace aero {
class SpaceFX {
    aero_fx::Engine engine;
    bool enabled=false;
public:
    void prepare(double sr){engine.prepare(float(sr));}
    void reset(){engine.reset();}
    void update(const Patch& p){
        using namespace aero_fx;
        constexpr int space[]={Off,Space,Shimmer,StereoSpread,Granular,Chorus,Phaser};
        constexpr int delay[]={Off,TapeDelay,StereoDelay,PingPong};
        constexpr int verb[]={Off,Room,Plate,Hall,Ambient};
        aero_fx::Patch q;
        auto set=[&](int i,int type,double amount,double character,double mix){
            auto& sl=q.fx[i];sl.type=mix>0?type:Off;sl.source=fixed;sl.amount=float(amount);sl.character=float(character);sl.mix=float(mix);
        };
        set(0,space[std::clamp(p.spaceType,0,6)],p.spaceAmount,p.spaceCharacter,p.spaceWet);
        set(1,delay[std::clamp(p.delayType,0,3)],p.delayFeedback,p.delayTime,p.delayWet);
        set(2,verb[std::clamp(p.reverbType,0,4)],p.reverbAmount,p.reverbSize,p.reverbWet);
        bool next=q.fx[0].type||q.fx[1].type||q.fx[2].type;
        if(enabled!=next)engine.reset();enabled=next;engine.update(q);
    }
    aero_fx::Stereo render(float x){return enabled?engine.render({x,x}):aero_fx::Stereo{x,x};}
};
}
