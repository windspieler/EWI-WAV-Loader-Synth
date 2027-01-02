#pragma once
#include "Parameters.h"
namespace aero {
inline constexpr std::array<const char*,32> names{
    "Clear Wind","Warm Reed","Wooden Flute","Golden Brass","Night Clarinet","Soft Pulse","Low Copper","Silver Pipe",
    "Velvet Chamber","Glass Twin","Air in the Hall","Open Horizon","Echo Reed","Moon Glass","Orbit Flute","Crystal Waves",
    "Solar Horn","Satin Rotor","Violet Radio","Star Trails","Burnished Plate","Dust Echo","Shimmer Choir","Halo Drive",
    "Nebula Glass","Broken Orbit","Black Comet","Electric Cathedral","Gravity Well","Supernova","Slow Collapse","Beyond Saturn"
};
inline ActivePatch preset(int i){
    i=std::clamp(i,0,31);
    ActivePatch x;
    // Individually voiced, from clean fundamentals to resonant experimental tones.
    struct Tone{double f1,f2,f3,f4,f5,timbre,mix,wind,edge,res;int octave;};
    static constexpr Tone tones[32]={
        {.94,.06,.02,.02,.01,.04,.05,.29,.01,.42,0},
        {.89,.29,.08,.04,.02,.22,.28,.48,.06,.51,0},
        {.96,.06,.12,.02,.02,.10,.10,.34,.02,.36,0},
        {.78,.43,.30,.15,.06,.41,.38,.59,.19,.47,0},
        {.86,.03,.35,.01,.06,.13,.09,.38,.03,.56,0},
        {.80,.25,.19,.08,.04,.35,.26,.45,.05,.39,0},
        {.91,.30,.12,.06,.02,.28,.38,.51,.08,.43,-1},
        {.93,.16,.07,.17,.03,.12,.17,.40,.03,.58,0},
        {.88,.22,.09,.03,.02,.18,.21,.42,.04,.44,0},
        {.94,.07,.26,.02,.10,.08,.14,.36,.02,.57,0},
        {.95,.13,.05,.05,.03,.06,.12,.33,.02,.45,0},
        {.83,.36,.20,.12,.05,.28,.42,.52,.11,.41,0},
        {.85,.23,.12,.09,.04,.33,.31,.52,.12,.50,0},
        {.92,.09,.21,.04,.12,.13,.21,.40,.04,.61,0},
        {.90,.11,.09,.03,.05,.08,.17,.37,.03,.39,0},
        {.78,.16,.32,.11,.09,.18,.34,.47,.06,.56,0},
        {.70,.48,.33,.18,.10,.45,.48,.62,.22,.49,0},
        {.83,.32,.17,.14,.09,.27,.25,.48,.12,.51,0},
        {.75,.27,.36,.15,.05,.49,.42,.60,.25,.48,0},
        {.86,.19,.20,.05,.16,.22,.30,.44,.07,.55,0},
        {.76,.39,.22,.18,.09,.36,.49,.60,.17,.47,0},
        {.84,.26,.14,.03,.05,.31,.35,.53,.13,.53,-1},
        {.92,.10,.15,.07,.12,.13,.19,.38,.03,.52,0},
        {.86,.31,.20,.13,.05,.28,.34,.52,.12,.45,0},
        {.81,.22,.10,.28,.14,.16,.32,.44,.06,.57,0},
        {.76,.29,.38,.11,.12,.40,.43,.60,.23,.53,0},
        {.83,.41,.12,.23,.07,.43,.45,.64,.20,.49,-1},
        {.73,.35,.33,.16,.22,.39,.52,.63,.24,.56,0},
        {.85,.25,.10,.16,.12,.30,.40,.56,.14,.53,-1},
        {.72,.40,.31,.21,.18,.52,.58,.68,.27,.50,0},
        {.87,.11,.24,.09,.05,.24,.35,.47,.07,.57,0},
        {.80,.19,.28,.18,.18,.33,.46,.58,.13,.55,0}
    };
    const auto& t=tones[size_t(i)];
    x.level={t.f1,t.f2,t.f3,t.f4,t.f5};x.resonance={t.res,.34,.32,.29,.24};
    x.timbre=t.timbre;x.mix=t.mix;x.windGain=t.wind;x.edge=t.edge;x.octave=t.octave;
    x.wind={.80,.60,.43,.29};x.loudness=.53;x.filterAttack=.30;x.timbreAttack=.22;x.glideMs=8.;
    // Each row is a separately designed chain. First eight are completely clean.
    // sp, amount, motion, wet; delay, sync index, feedback, wet; verb, amount, size, wet;
    // order, drive, amount, tone, wet; compression mix, threshold, ratio.
    struct FX{int sp;double sa,sm,sw;int dl,ds;double df,dw;int rv;double ra,rs,rw;int order,dt;double da,dc,dwet,cm,ct,cr;};
    static constexpr FX fx[32]={
        {},{},{},{},{},{},{},{},
        {0,0,0,0,0,0,0,0,1,.33,.23,.22,0,0,0,0,0,0,0,0},
        {5,.35,.28,.35,0,0,0,0,2,.28,.38,.17,0,0,0,0,0,0,0,0},
        {0,0,0,0,0,0,0,0,3,.44,.62,.32,0,0,0,0,0,.25,-18,2},
        {3,.48,.42,.48,2,6,.22,.17,0,0,0,0,0,0,0,0,0,0,0,0},
        {0,0,0,0,1,7,.38,.28,1,.27,.27,.16,0,0,0,0,0,0,0,0},
        {2,.48,.25,.46,0,0,0,0,2,.34,.41,.21,0,0,0,0,0,0,0,0},
        {1,.42,.36,.48,3,6,.32,.27,0,0,0,0,0,0,0,0,0,0,0,0},
        {2,.65,.43,.59,2,9,.31,.28,3,.36,.52,.24,0,0,0,0,0,.35,-17,2.5},
        {0,0,0,0,1,9,.21,.18,2,.36,.44,.24,0,1,.38,.58,.65,.45,-18,3},
        {6,.51,.45,.55,2,5,.44,.35,1,.25,.24,.19,0,0,0,0,0,0,0,0},
        {0,0,0,0,1,3,.42,.39,1,.4,.32,.29,1,3,.55,.35,.62,.50,-20,3},
        {2,.72,.68,.62,3,7,.46,.48,3,.43,.64,.39,0,0,0,0,0,.38,-19,3},
        {3,.51,.37,.49,2,6,.42,.36,2,.51,.5,.5,1,1,.45,.65,.55,.5,-19,3.5},
        {4,.43,.48,.53,1,0,.53,.42,2,.41,.5,.37,0,3,.57,.45,.48,.58,-23,4},
        {2,.82,.39,.79,2,9,.49,.43,4,.54,.73,.52,0,0,0,0,0,.48,-21,3},
        {1,.62,.50,.66,3,10,.5,.49,3,.54,.65,.54,1,1,.6,.62,.66,.65,-22,4},
        {2,.91,.57,.90,3,7,.61,.66,4,.71,.83,.72,1,1,.65,.67,.67,.70,-25,4},
        {4,.89,.53,.85,2,8,.60,.62,3,.64,.72,.61,1,2,.72,.40,.68,.72,-24,5},
        {6,.84,.72,.81,1,10,.63,.57,2,.60,.68,.63,1,3,.80,.36,.72,.75,-24,5},
        {2,.92,.72,.92,3,9,.66,.74,3,.77,.82,.77,1,2,.80,.65,.76,.80,-26,5},
        {1,.88,.36,.85,2,12,.66,.68,4,.72,.84,.72,1,3,.72,.40,.73,.73,-24,4},
        {2,.98,.90,.96,2,7,.70,.70,4,.74,.87,.82,1,2,.90,.78,.81,.82,-24,6},
        {4,.88,.28,.90,1,13,.64,.63,4,.73,.86,.75,1,1,.62,.44,.65,.75,-25,5},
        {2,.97,.56,.95,3,14,.63,.77,4,.76,.92,.85,1,3,.70,.56,.72,.80,-25,5}
    };
    const auto& f=fx[size_t(i)];
    if(i>=8){
        x.spaceType=f.sp;x.spaceAmount=f.sa;x.spaceCharacter=f.sm;x.spaceWet=f.sw;
        x.delayType=f.dl;x.delaySync=f.ds;x.delayFeedback=f.df;x.delayWet=f.dw;x.delayTime=.36;
        x.reverbType=f.rv;x.reverbAmount=f.ra;x.reverbSize=f.rs;x.reverbWet=f.rw;
        x.fxOrder=f.order;x.driveType=f.dt;x.driveAmount=f.da;x.driveTone=f.dc;x.driveWet=f.dwet;
        if(f.cm>0){x.compMix=f.cm;x.compThreshold=f.ct;x.compRatio=f.cr;x.compAttack=8;x.compRelease=170;x.compMakeup=2.;}
    }
    return x;
}
// Recognise the actual tone, including when a host restores an old project.
inline int matchingFactory(const ActivePatch& current){
    for(size_t i=0;i<names.size();++i){
        auto candidate=preset(int(i));
        bool match=true;
        for(const auto& d:definitions()){
            if(d.preserve)continue; // User MIDI mapping and master output are not part of a factory tone.
            auto actual=d.get(current),expected=d.get(candidate);
            if(!std::isfinite(actual)||std::abs(actual-expected)>std::max(.00001f,d.step*.25f)){match=false;break;}
        }
        if(match)return int(i);
    }
    return -1;
}
}
