#pragma once
#include "Engine.h"
#include <vector>
namespace aero {
using ActivePatch=Patch;
using ActiveEngine=Engine;
inline constexpr const char* productName="Meister Wind Synth";
inline constexpr const char* stateTag="AeroHarmonicState";
inline constexpr const char* patchExtension="aeroharm";
struct Def {
    const char* id;const char* label;const char* page;const char* group;
    float min,max,step,skewCentre;const char* choices;bool preserve;
    float (*get)(const ActivePatch&);void(*set)(ActivePatch&,float);
};
inline const std::vector<Def>& definitions(){
    static const std::vector<Def> d{
        {"level0","F1 level","Harmonics","Basic overtones",0.0f,1.0f,0.01f,0.0f,"",false,[](const ActivePatch& p){return float(p.level[0]);},[](ActivePatch& p,float v){p.level[0]=v;}},
        {"resonance0","F1 resonance","Harmonics","Resonance",0.0f,1.0f,0.01f,0.0f,"",false,[](const ActivePatch& p){return float(p.resonance[0]);},[](ActivePatch& p,float v){p.resonance[0]=v;}},
        {"level1","F2 level","Harmonics","Basic overtones",0.0f,1.0f,0.01f,0.0f,"",false,[](const ActivePatch& p){return float(p.level[1]);},[](ActivePatch& p,float v){p.level[1]=v;}},
        {"resonance1","F2 resonance","Harmonics","Resonance",0.0f,1.0f,0.01f,0.0f,"",false,[](const ActivePatch& p){return float(p.resonance[1]);},[](ActivePatch& p,float v){p.resonance[1]=v;}},
        {"level2","F3 level","Harmonics","Basic overtones",0.0f,1.0f,0.01f,0.0f,"",false,[](const ActivePatch& p){return float(p.level[2]);},[](ActivePatch& p,float v){p.level[2]=v;}},
        {"resonance2","F3 resonance","Harmonics","Resonance",0.0f,1.0f,0.01f,0.0f,"",false,[](const ActivePatch& p){return float(p.resonance[2]);},[](ActivePatch& p,float v){p.resonance[2]=v;}},
        {"level3","F4 level","Harmonics","Basic overtones",0.0f,1.0f,0.01f,0.0f,"",false,[](const ActivePatch& p){return float(p.level[3]);},[](ActivePatch& p,float v){p.level[3]=v;}},
        {"resonance3","F4 resonance","Harmonics","Resonance",0.0f,1.0f,0.01f,0.0f,"",false,[](const ActivePatch& p){return float(p.resonance[3]);},[](ActivePatch& p,float v){p.resonance[3]=v;}},
        {"level4","F5 level","Harmonics","Basic overtones",0.0f,1.0f,0.01f,0.0f,"",false,[](const ActivePatch& p){return float(p.level[4]);},[](ActivePatch& p,float v){p.level[4]=v;}},
        {"resonance4","F5 resonance","Harmonics","Resonance",0.0f,1.0f,0.01f,0.0f,"",false,[](const ActivePatch& p){return float(p.resonance[4]);},[](ActivePatch& p,float v){p.resonance[4]=v;}},
        {"wind0","W1 level","Wind & colour","Wind overtones",0.0f,1.0f,0.01f,0.0f,"",false,[](const ActivePatch& p){return float(p.wind[0]);},[](ActivePatch& p,float v){p.wind[0]=v;}},
        {"wind1","W2 level","Wind & colour","Wind overtones",0.0f,1.0f,0.01f,0.0f,"",false,[](const ActivePatch& p){return float(p.wind[1]);},[](ActivePatch& p,float v){p.wind[1]=v;}},
        {"wind2","W3 level","Wind & colour","Wind overtones",0.0f,1.0f,0.01f,0.0f,"",false,[](const ActivePatch& p){return float(p.wind[2]);},[](ActivePatch& p,float v){p.wind[2]=v;}},
        {"wind3","W4 level","Wind & colour","Wind overtones",0.0f,1.0f,0.01f,0.0f,"",false,[](const ActivePatch& p){return float(p.wind[3]);},[](ActivePatch& p,float v){p.wind[3]=v;}},
        {"windGain","Multiplier gain","Wind & colour","Wind overtones",0.0f,1.0f,0.01f,0.0f,"",false,[](const ActivePatch& p){return float(p.windGain);},[](ActivePatch& p,float v){p.windGain=v;}},
        {"mix","BOT → WOT","Wind & colour","Wind overtones",0.0f,1.0f,0.01f,0.0f,"",false,[](const ActivePatch& p){return float(p.mix);},[](ActivePatch& p,float v){p.mix=v;}},
        {"timbre","Pulse timbre","Wind & colour","Colour & articulation",0.0f,1.0f,0.01f,0.0f,"",false,[](const ActivePatch& p){return float(p.timbre);},[](ActivePatch& p,float v){p.timbre=v;}},
        {"edge","Tone edge","Wind & colour","Colour & articulation",0.0f,1.0f,0.01f,0.0f,"",false,[](const ActivePatch& p){return float(p.edge);},[](ActivePatch& p,float v){p.edge=v;}},
        {"edgeThreshold","Edge threshold","Wind & colour","Colour & articulation",0.0f,1.0f,0.01f,0.0f,"",false,[](const ActivePatch& p){return float(p.edgeThreshold);},[](ActivePatch& p,float v){p.edgeThreshold=v;}},
        {"filterOct","Filter register","Wind & colour","Colour & articulation",-2.0f,2.0f,1.0f,0.0f,"",false,[](const ActivePatch& p){return float(p.filterOct);},[](ActivePatch& p,float v){p.filterOct=v;}},
        {"filterAttack","Filter attack","Wind & colour","Colour & articulation",0.0f,1.0f,0.01f,0.0f,"",false,[](const ActivePatch& p){return float(p.filterAttack);},[](ActivePatch& p,float v){p.filterAttack=v;}},
        {"timbreAttack","Timbre attack","Wind & colour","Colour & articulation",0.0f,1.0f,0.01f,0.0f,"",false,[](const ActivePatch& p){return float(p.timbreAttack);},[](ActivePatch& p,float v){p.timbreAttack=v;}},
        {"lipColour","Lip brightness","Wind & colour","Colour & articulation",0.0f,1.0f,0.01f,0.0f,"",false,[](const ActivePatch& p){return float(p.lipColour);},[](ActivePatch& p,float v){p.lipColour=v;}},
        {"loudness","Analog loudness","Wind & colour","Colour & articulation",0.0f,1.0f,0.01f,0.0f,"",false,[](const ActivePatch& p){return float(p.loudness);},[](ActivePatch& p,float v){p.loudness=v;}},
        {"basicOn","Basic path","Wind & colour","Colour & articulation",0.0f,1.0f,1.0f,0.0f,"Off|On",false,[](const ActivePatch& p){return float(p.basicOn);},[](ActivePatch& p,float v){p.basicOn=v;}},
        {"breathMode","Breath source","Performance","Input & breath",0.0f,4.0f,1.0f,0.0f,"CC 2|CC 11|Custom CC|Channel pressure|Velocity",true,[](const ActivePatch& p){return float(p.breathMode);},[](ActivePatch& p,float v){p.breathMode=v;}},
        {"breathCc","Custom CC","Performance","Input & breath",0.0f,119.0f,1.0f,0.0f,"",true,[](const ActivePatch& p){return float(p.breathCc);},[](ActivePatch& p,float v){p.breathCc=v;}},
        {"channel","MIDI channel","Performance","Input & breath",0.0f,16.0f,1.0f,0.0f,"Omni|1|2|3|4|5|6|7|8|9|10|11|12|13|14|15|16",true,[](const ActivePatch& p){return float(p.channel);},[](ActivePatch& p,float v){p.channel=v;}},
        {"threshold","Dead zone","Performance","Input & breath",0.0f,0.35f,0.001f,0.0f,"",true,[](const ActivePatch& p){return float(p.threshold);},[](ActivePatch& p,float v){p.threshold=v;}},
        {"sensitivity","Sensitivity","Performance","Input & breath",0.2f,3.0f,0.01f,0.0f,"",true,[](const ActivePatch& p){return float(p.sensitivity);},[](ActivePatch& p,float v){p.sensitivity=v;}},
        {"curve","Breath curve","Performance","Input & breath",0.35f,3.0f,0.01f,0.0f,"",true,[](const ActivePatch& p){return float(p.curve);},[](ActivePatch& p,float v){p.curve=v;}},
        {"maximum","Max breath","Performance","Input & breath",0.1f,1.0f,0.01f,0.0f,"",true,[](const ActivePatch& p){return float(p.maximum);},[](ActivePatch& p,float v){p.maximum=v;}},
        {"attackMs","Breath rise (ms)","Performance","Input & breath",0.0f,100.0f,1.0f,0.0f,"",true,[](const ActivePatch& p){return float(p.attackMs);},[](ActivePatch& p,float v){p.attackMs=v;}},
        {"releaseMs","Breath fall (ms)","Performance","Input & breath",1.0f,150.0f,1.0f,0.0f,"",true,[](const ActivePatch& p){return float(p.releaseMs);},[](ActivePatch& p,float v){p.releaseMs=v;}},
        {"lipMode","Lip source","Performance","Pitch & lip",0.0f,3.0f,1.0f,0.0f,"Pitch bend|Custom CC|Channel pressure|Off",true,[](const ActivePatch& p){return float(p.lipMode);},[](ActivePatch& p,float v){p.lipMode=v;}},
        {"lipCc","Lip CC","Performance","Pitch & lip",0.0f,119.0f,1.0f,0.0f,"",true,[](const ActivePatch& p){return float(p.lipCc);},[](ActivePatch& p,float v){p.lipCc=v;}},
        {"invertLip","CC polarity","Performance","Pitch & lip",0.0f,1.0f,1.0f,0.0f,"0 = neutral|127 = neutral",true,[](const ActivePatch& p){return float(p.invertLip);},[](ActivePatch& p,float v){p.invertLip=v;}},
        {"lipRange","Bend range (st)","Performance","Pitch & lip",0.0f,24.0f,0.1f,0.0f,"",true,[](const ActivePatch& p){return float(p.lipRange);},[](ActivePatch& p,float v){p.lipRange=v;}},
        {"glideMs","Portamento (ms)","Performance","Pitch & lip",0.0f,200.0f,1.0f,0.0f,"",false,[](const ActivePatch& p){return float(p.glideMs);},[](ActivePatch& p,float v){p.glideMs=v;}},
        {"octave","Octave","Performance","Pitch & lip",-2.0f,2.0f,1.0f,0.0f,"",false,[](const ActivePatch& p){return float(p.octave);},[](ActivePatch& p,float v){p.octave=v;}},
        {"transpose","Transpose (st)","Performance","Pitch & lip",-12.0f,12.0f,1.0f,0.0f,"",false,[](const ActivePatch& p){return float(p.transpose);},[](ActivePatch& p,float v){p.transpose=v;}},
        {"tune","Tuning (st)","Performance","Pitch & lip",-2.5f,2.5f,0.01f,0.0f,"",false,[](const ActivePatch& p){return float(p.tune);},[](ActivePatch& p,float v){p.tune=v;}},
        {"outputDb","Output (dB)","Performance","Output",-40.0f,0.0f,0.1f,0.0f,"",true,[](const ActivePatch& p){return float(p.outputDb);},[](ActivePatch& p,float v){p.outputDb=v;}},
        {"spaceType","Type","FX","Space",0.f,6.f,1.f,0.f,"Off|Space|Shimmer|Stereo Spread|Granular|Chorus|Phaser",false,[](const ActivePatch& p){return float(p.spaceType);},[](ActivePatch& p,float v){p.spaceType=v;}},
        {"spaceAmount","Amount","FX","Space",0.f,1.f,.01f,0.f,"",false,[](const ActivePatch& p){return float(p.spaceAmount);},[](ActivePatch& p,float v){p.spaceAmount=v;}},
        {"spaceCharacter","Motion","FX","Space",0.f,1.f,.01f,0.f,"",false,[](const ActivePatch& p){return float(p.spaceCharacter);},[](ActivePatch& p,float v){p.spaceCharacter=v;}},
        {"spaceWet","Mix","FX","Space",0.f,1.f,.01f,0.f,"",false,[](const ActivePatch& p){return float(p.spaceWet);},[](ActivePatch& p,float v){p.spaceWet=v;}},
        {"delayType","Type","FX","Delay",0.f,3.f,1.f,0.f,"Off|Tape|Stereo|Ping Pong",false,[](const ActivePatch& p){return float(p.delayType);},[](ActivePatch& p,float v){p.delayType=v;}},
        {"delayFeedback","Feedback","FX","Delay",0.f,1.f,.01f,0.f,"",false,[](const ActivePatch& p){return float(p.delayFeedback);},[](ActivePatch& p,float v){p.delayFeedback=v;}},
        {"delayTime","Free time","FX","Delay",0.f,1.f,.01f,0.f,"",false,[](const ActivePatch& p){return float(p.delayTime);},[](ActivePatch& p,float v){p.delayTime=v;}},
        {"delayWet","Mix","FX","Delay",0.f,1.f,.01f,0.f,"",false,[](const ActivePatch& p){return float(p.delayWet);},[](ActivePatch& p,float v){p.delayWet=v;}},
        {"reverbType","Type","FX","Reverb",0.f,4.f,1.f,0.f,"Off|Room|Plate|Hall|Ambient",false,[](const ActivePatch& p){return float(p.reverbType);},[](ActivePatch& p,float v){p.reverbType=v;}},
        {"reverbAmount","Amount","FX","Reverb",0.f,1.f,.01f,0.f,"",false,[](const ActivePatch& p){return float(p.reverbAmount);},[](ActivePatch& p,float v){p.reverbAmount=v;}},
        {"reverbSize","Size","FX","Reverb",0.f,1.f,.01f,0.f,"",false,[](const ActivePatch& p){return float(p.reverbSize);},[](ActivePatch& p,float v){p.reverbSize=v;}},
        {"reverbWet","Mix","FX","Reverb",0.f,1.f,.01f,0.f,"",false,[](const ActivePatch& p){return float(p.reverbWet);},[](ActivePatch& p,float v){p.reverbWet=v;}},
        {"delaySync","Sync / division","FX","Delay",0.0f,14.0f,1.0f,0.f,"Free|1/32|1/16T|1/16|1/16D|1/8T|1/8|1/8D|1/4T|1/4|1/4D|1/2T|1/2|1/2D|1/1",false,[](const ActivePatch& p){return float(p.delaySync);},[](ActivePatch& p,float v){p.delaySync=v;}},
        {"fxOrder","Routing","Dynamics","Drive",0.0f,1.0f,1.0f,0.f,"Delay > Drive > Verb|Verb > Drive > Delay",false,[](const ActivePatch& p){return float(p.fxOrder);},[](ActivePatch& p,float v){p.fxOrder=v;}},
        {"driveType","Type","Dynamics","Drive",0.0f,3.0f,1.0f,0.f,"Off|Overdrive|Distortion|Amp",false,[](const ActivePatch& p){return float(p.driveType);},[](ActivePatch& p,float v){p.driveType=v;}},
        {"driveAmount","Drive","Dynamics","Drive",0.0f,1.0f,0.01f,0.f,"",false,[](const ActivePatch& p){return float(p.driveAmount);},[](ActivePatch& p,float v){p.driveAmount=v;}},
        {"driveTone","Tone","Dynamics","Drive",0.0f,1.0f,0.01f,0.f,"",false,[](const ActivePatch& p){return float(p.driveTone);},[](ActivePatch& p,float v){p.driveTone=v;}},
        {"driveWet","Mix","Dynamics","Drive",0.0f,1.0f,0.01f,0.f,"",false,[](const ActivePatch& p){return float(p.driveWet);},[](ActivePatch& p,float v){p.driveWet=v;}},
        {"compThreshold","Threshold (dB)","Dynamics","Compressor",-36.0f,0.0f,0.1f,0.f,"",false,[](const ActivePatch& p){return float(p.compThreshold);},[](ActivePatch& p,float v){p.compThreshold=v;}},
        {"compRatio","Ratio","Dynamics","Compressor",1.0f,10.0f,0.1f,0.f,"",false,[](const ActivePatch& p){return float(p.compRatio);},[](ActivePatch& p,float v){p.compRatio=v;}},
        {"compAttack","Attack (ms)","Dynamics","Compressor",1.0f,100.0f,1.0f,0.f,"",false,[](const ActivePatch& p){return float(p.compAttack);},[](ActivePatch& p,float v){p.compAttack=v;}},
        {"compRelease","Release (ms)","Dynamics","Compressor",20.0f,600.0f,1.0f,0.f,"",false,[](const ActivePatch& p){return float(p.compRelease);},[](ActivePatch& p,float v){p.compRelease=v;}},
        {"compMakeup","Makeup (dB)","Dynamics","Compressor",0.0f,12.0f,0.1f,0.f,"",false,[](const ActivePatch& p){return float(p.compMakeup);},[](ActivePatch& p,float v){p.compMakeup=v;}},
        {"compMix","Mix","Dynamics","Compressor",0.0f,1.0f,0.01f,0.f,"",false,[](const ActivePatch& p){return float(p.compMix);},[](ActivePatch& p,float v){p.compMix=v;}},
    };
    return d;
}
}
