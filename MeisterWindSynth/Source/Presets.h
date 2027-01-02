#pragma once
#include "Parameters.h"
namespace aero {
inline constexpr std::array<const char*,32> names{
    "Copper Reed","Breath Brass","Dark Wood","Pure Air","Narrow Pulse","Optical String","Wind Growl","Soft Horn",
    "Velvet Reed","Silver Flute","Open Trumpet","Hollow Chalumeau","Rising Harmonics",
    "Amber Oboe","Low Bamboo","Glass Pipe","Brass Whisper","Split Reed","Golden Alto","Dusty Tenor",
    "Soft Clarinet","Overblown Flute","Bronze Trumpet","Quiet Vox","Round Bass","Thin Lead","Bright Reed",
    "Octave Horn","Air Column","Harmonic Bloom","Copper Bell","Night Wind"
};
inline ActivePatch preset(int i){
    ActivePatch x;
    switch(i){
        case 1:x.mix=.77;x.wind={.62,.92,.80,.7};x.windGain=.75;x.timbre=.3;x.edge=.3;break;
        case 2:x.level={.9,.04,.35,.02,.08};x.resonance={.58,.2,.6,.2,.4};x.timbre=.02;x.mix=.08;x.lipColour=.22;break;
        case 3:x.level={1.,0.,0.,0.,0.};x.resonance={.7,0.,0.,0.,0.};x.timbre=0.;x.mix=0.;x.edge=0.;x.filterAttack=.05;break;
        case 4:x.level={.3,.3,.2,.2,.8};x.timbre=.70;x.mix=.18;x.filterOct=1.;x.resonance={.3,.3,.34,.36,.25};break;
        case 5:x.level={.48,.52,.45,.4,.32};x.timbre=.62;x.resonance={.36,.45,.48,.42,.4};x.glideMs=27;x.timbreAttack=.72;x.mix=.12;break;
        case 6:x.level={.65,.35,.2,.2,.6};x.mix=.55;x.windGain=.85;x.wind={.8,.7,.9,.9};x.filterAttack=.8;x.loudness=.78;x.edge=.45;x.edgeThreshold=.35;break;
        case 7:x.level={1.,.2,.12,0.,.04};x.timbre=.20;x.mix=.44;x.wind={.9,.49,.21,.08};x.windGain=.5;x.loudness=.4;x.attackMs=16.;break;
        // New AeroHarmonic factory tones, with deliberately different spectral profiles.
        case 8:x.level={.86,.21,.17,.06,.03};x.resonance={.48,.24,.34,.2,.2};x.timbre=.16;x.mix=.16;x.wind={.85,.32,.18,.06};x.windGain=.42;x.edge=.02;x.filterAttack=.16;x.timbreAttack=.12;x.lipColour=.20;x.loudness=.48;break;
        case 9:x.level={.94,.08,.04,.03,.01};x.resonance={.66,.25,.32,.16,.12};x.timbre=.10;x.mix=.30;x.wind={.95,.32,.15,.04};x.windGain=.36;x.edge=.08;x.edgeThreshold=.72;x.filterAttack=.52;x.timbreAttack=.38;x.lipColour=.54;x.loudness=.46;break;
        case 10:x.level={.75,.48,.30,.24,.12};x.resonance={.50,.52,.45,.42,.35};x.timbre=.42;x.mix=.60;x.wind={.75,.82,.64,.48};x.windGain=.72;x.edge=.36;x.edgeThreshold=.52;x.filterAttack=.67;x.timbreAttack=.46;x.lipColour=.40;x.loudness=.58;break;
        case 11:x.level={.82,.03,.60,.02,.22};x.resonance={.50,.15,.70,.16,.55};x.timbre=.03;x.mix=.10;x.wind={.80,.08,.35,.04};x.windGain=.48;x.edge=.03;x.filterAttack=.25;x.timbreAttack=.16;x.lipColour=.16;x.loudness=.52;break;
        case 12:x.level={.85,.13,.06,.04,.02};x.resonance={.64,.35,.30,.25,.2};x.timbre=.28;x.mix=.86;x.wind={.56,.90,.82,.78};x.windGain=.84;x.edge=.24;x.edgeThreshold=.68;x.filterAttack=.75;x.timbreAttack=.60;x.lipColour=.42;x.loudness=.55;break;
        case 13:x.level={.85,.17,.42,.09,.04};x.resonance={.58,.24,.63,.24,.15};x.timbre=0.16;x.mix=0.22;x.windGain=0.38;x.edge=0.16;break;
        case 14:x.level={.97,.10,.03,.01,.00};x.resonance={.45,.22,.17,.16,.12};x.timbre=0.06;x.mix=0.08;x.windGain=0.28;x.edge=0.02;x.filterOct=-1.;x.octave=-1.;break;
        case 15:x.level={.58,.10,.48,.03,.36};x.resonance={.66,.34,.68,.3,.59};x.timbre=0.48;x.mix=0.24;x.windGain=0.45;x.edge=0.1;break;
        case 16:x.level={.92,.26,.18,.07,.02};x.resonance={.38,.34,.27,.25,.2};x.timbre=0.22;x.mix=0.58;x.windGain=0.52;x.edge=0.06;break;
        case 17:x.level={.65,.23,.70,.08,.20};x.resonance={.52,.22,.56,.25,.38};x.timbre=0.08;x.mix=0.35;x.windGain=0.48;x.edge=0.15;break;
        case 18:x.level={.85,.42,.19,.12,.02};x.resonance={.48,.38,.43,.28,.2};x.timbre=0.32;x.mix=0.38;x.windGain=0.52;x.edge=0.18;break;
        case 19:x.level={.88,.22,.31,.05,.05};x.resonance={.55,.28,.42,.18,.25};x.timbre=0.12;x.mix=0.28;x.windGain=0.65;x.edge=0.14;break;
        case 20:x.level={.99,.02,.56,.01,.08};x.resonance={.52,.18,.53,.2,.29};x.timbre=0.04;x.mix=0.12;x.windGain=0.3;x.edge=0.01;x.timbreAttack=.13;break;
        case 21:x.level={.82,.10,.16,.05,.02};x.resonance={.71,.28,.35,.21,.17};x.timbre=0.12;x.mix=0.48;x.windGain=0.58;x.edge=0.28;x.filterAttack=.75;x.edgeThreshold=.65;break;
        case 22:x.level={.70,.52,.37,.31,.18};x.resonance={.47,.42,.55,.44,.32};x.timbre=0.51;x.mix=0.64;x.windGain=0.73;x.edge=0.32;break;
        case 23:x.level={.78,.28,.47,.02,.06};x.resonance={.42,.34,.5,.18,.3};x.timbre=0.3;x.mix=0.14;x.windGain=0.33;x.edge=0.06;break;
        case 24:x.level={.92,.18,.02,.04,.01};x.resonance={.47,.31,.22,.2,.16};x.timbre=0.23;x.mix=0.17;x.windGain=0.44;x.edge=0.02;x.filterOct=-1.;x.octave=-1.;x.octave=-1.;break;
        case 25:x.level={.48,.24,.17,.17,.42};x.resonance={.52,.38,.35,.44,.62};x.timbre=0.68;x.mix=0.22;x.windGain=0.53;x.edge=0.15;x.filterOct=1.;break;
        case 26:x.level={.72,.46,.39,.22,.16};x.resonance={.58,.5,.49,.39,.34};x.timbre=0.36;x.mix=0.4;x.windGain=0.66;x.edge=0.2;break;
        case 27:x.level={.82,.37,.09,.12,.02};x.resonance={.44,.45,.24,.30,.15};x.timbre=0.23;x.mix=0.49;x.windGain=0.55;x.edge=0.13;x.filterOct=1.;break;
        case 28:x.level={.96,.04,.02,.01,.01};x.resonance={.64,.21,.22,.15,.13};x.timbre=0.02;x.mix=0.04;x.windGain=0.26;x.edge=0.01;break;
        case 29:x.level={.72,.20,.38,.18,.09};x.resonance={.56,.31,.46,.32,.28};x.timbre=0.34;x.mix=0.73;x.windGain=0.77;x.edge=0.19;x.wind={.55,.92,.72,.48};x.filterAttack=.75;break;
        case 30:x.level={.53,.39,.17,.36,.25};x.resonance={.40,.48,.38,.50,.42};x.timbre=0.45;x.mix=0.42;x.windGain=0.63;x.edge=0.22;x.wind={.8,.72,.4,.65};break;
        case 31:x.level={.89,.15,.2,.06,.12};x.resonance={.58,.26,.41,.22,.34};x.timbre=0.18;x.mix=0.27;x.windGain=0.38;x.edge=0.03;x.glideMs=22.;x.filterAttack=.17;break;
        default:break;
    }
    if(i==9||i==11||i==17||i==25||i==29||i==30){
        x.spaceType=1+(i%6);x.spaceAmount=.55;x.spaceCharacter=.48;x.spaceWet=.42;
        x.delayType=1+i%3;x.delayTime=.45;x.delayFeedback=.38;x.delayWet=.23;
        x.reverbType=2+i%3;x.reverbAmount=.52;x.reverbSize=.66;x.reverbWet=.30;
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
