#pragma once
#include "Presets.h"
#include <random>
namespace aero {
inline ActivePatch randomPatch(std::uint32_t seed){
    std::mt19937 rng(seed);
    auto r=[&](double lo,double hi){return std::uniform_real_distribution<double>(lo,hi)(rng);};
    auto chance=[&](double p){return r(0.,1.)<p;};
    auto pick=[&](int n){return std::uniform_int_distribution<int>(0,n-1)(rng);};
    ActivePatch x=preset(pick(8));
    x.level[0]=r(.55,.95);
    for(int i=1;i<5;++i)x.level[i]=r(.02,.50)/(1.+.25*i);
    for(auto& q:x.resonance)q=r(.20,.64);
    x.wind={r(.6,.95),r(.3,.88),r(.2,.8),r(.1,.65)};
    x.mix=r(.04,.77);x.windGain=r(.25,.68);x.timbre=r(.03,.72);
    x.filterOct=chance(.18)?1.:0.;x.basicOn=1;
    x.edge=r(.0,.28);x.edgeThreshold=r(.42,.85);x.filterAttack=r(.05,.60);
    x.timbreAttack=r(.04,.6);x.lipColour=r(.04,.48);x.loudness=.53;
    x.spaceType=chance(.82)?1+pick(6):0;x.spaceWet=x.spaceType?r(.18,.62):0.;x.spaceAmount=r(.28,.8);x.spaceCharacter=r(.15,.85);
    x.delayType=chance(.45)?1+pick(3):0;x.delayWet=x.delayType?r(.10,.43):0.;x.delayFeedback=r(.18,.58);x.delayTime=r(.18,.75);
    x.reverbType=chance(.66)?1+pick(4):0;x.reverbWet=x.reverbType?r(.14,.46):0.;x.reverbAmount=r(.32,.68);x.reverbSize=r(.25,.78);
    x.delaySync=x.delayType&&chance(.58)?1+pick(14):0;
    x.fxOrder=pick(2);x.driveType=chance(.44)?1+pick(3):0;
    x.driveAmount=r(.28,.82);x.driveTone=r(.25,.85);x.driveWet=x.driveType?r(.25,.73):0.;
    x.compMix=chance(.60)?r(.25,.75):0.;x.compThreshold=r(-26.,-14.);x.compRatio=r(2.,5.);
    x.compAttack=r(5.,30.);x.compRelease=r(100.,300.);x.compMakeup=r(0.,3.);
    return x;
}
}
