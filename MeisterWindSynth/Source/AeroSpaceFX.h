#pragma once
#include "Engine.h"
#include "AeroFXEngine.h"
namespace aero {
// Quarter-note units. T = triplet, D = dotted. Free mode retains the old time range.
inline constexpr std::array<double,15> delayBeats{0.,.125,1./6,.25,.375,1./3,.5,.75,2./3,1.,1.5,4./3,2.,3.,4.};
inline double syncedDelaySeconds(int division,double bpm){
    if(division<=0||division>=int(delayBeats.size()))return 0.;
    if(!std::isfinite(bpm)||bpm<20.||bpm>400.)bpm=120.;
    return 60.*delayBeats[size_t(division)]/bpm;
}
class SpaceFX {
    aero_fx::Engine engine;
    bool enabled=false,compress=false;
    float sr=48000,detector=0.f,gain=1.f,threshold=.125f,ratio=3.f,attack=.01f,release=.001f,makeup=1.f,mix=0.f;
public:
    void prepare(double rate){sr=float(std::clamp(rate,8000.,384000.));engine.prepare(sr);reset();}
    void reset(){engine.reset();detector=0.f;gain=1.f;}
    void update(const Patch& p,double bpm=120.){
        using namespace aero_fx;
        constexpr int space[]={Off,Space,Shimmer,StereoSpread,Granular,Chorus,Phaser};
        constexpr int delay[]={Off,TapeDelay,StereoDelay,PingPong};
        constexpr int verb[]={Off,Room,Plate,Hall,Ambient};
        constexpr int drive[]={Off,SoftDrive,HardDrive,AmpDrive};
        aero_fx::Patch q;
        auto set=[&](int i,int type,double amount,double character,double wet){
            auto& sl=q.fx[i];sl.type=wet>0&&amount>0?type:Off;sl.source=fixed;sl.amount=float(amount);sl.character=float(character);sl.mix=float(wet);
        };
        set(0,space[std::clamp(p.spaceType,0,6)],p.spaceAmount,p.spaceCharacter,p.spaceWet);
        const int d=p.fxOrder==0?1:3,v=p.fxOrder==0?3:1;
        set(d,delay[std::clamp(p.delayType,0,3)],p.delayFeedback,p.delayTime,p.delayWet);
        q.fx[d].delaySeconds=float(syncedDelaySeconds(p.delaySync,bpm));
        set(v,verb[std::clamp(p.reverbType,0,4)],p.reverbAmount,p.reverbSize,p.reverbWet);
        set(2,drive[std::clamp(p.driveType,0,3)],p.driveAmount,p.driveTone,p.driveWet);
        compress=p.compMix>0.;
        bool next=compress||q.fx[0].type||q.fx[1].type||q.fx[2].type||q.fx[3].type;
        if(enabled!=next)reset();enabled=next;
        // Final limiter comes AFTER the compressor, including makeup gain.
        q.limiter=false;engine.update(q);
        threshold=db(float(p.compThreshold));ratio=float(std::clamp(p.compRatio,1.,10.));
        attack=1.f-std::exp(-1000.f/(sr*float(std::max(1.,p.compAttack))));
        release=1.f-std::exp(-1000.f/(sr*float(std::max(20.,p.compRelease))));
        makeup=db(float(p.compMakeup));mix=unit(float(p.compMix));
        if(!compress){detector=0.f;gain=1.f;}
    }
    aero_fx::Stereo render(float x){
        if(!enabled)return {x,x};
        auto y=engine.render({x,x});
        if(compress){
            // Stereo-linked peak envelope, soft gain recovery and parallel wet/dry control.
            const float peak=std::max(std::abs(y.l),std::abs(y.r));
            detector+=(peak-detector)*(peak>detector?attack:release);
            const float target=detector>threshold?std::pow(threshold/std::max(detector,1.e-9f),1.f-1.f/ratio):1.f;
            gain+=(target-gain)*(target<gain?attack:release);
            const float g=1.f-mix+mix*gain*makeup;
            y.l*=g;y.r*=g;
        }
        const float ceiling=aero_fx::db(-1.f);
        return {aero_fx::Engine::softLimit(y.l,ceiling),aero_fx::Engine::softLimit(y.r,ceiling)};
    }
};
}
