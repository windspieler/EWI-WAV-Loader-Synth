#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <random>
#include <string_view>
namespace aero_fx {
constexpr int slots=5,ccAftertouch=128,fixed=129;
enum Fx { Off,Lowpass,Highpass,Bandpass,Notch,Resonant,Comb,Wah,Formant,
    Exciter,EvenHarmonics,OddHarmonics,Tube,Overdrive,Waveshaper,Octaver,Wavefolder,
    CupMute,FlutterTongue,AyeAye,AirNoise,
    Vibrato,Tremolo,AutoPan,Chorus,Flanger,Phaser,Rotary,
    Space,Shimmer,StereoSpread,Granular,Stutter,
    Tape,Mellotron,Vinyl,Sampler,Bitcrusher,Radio,OldSpeaker,Cassette,
    Room,Plate,Hall,Ambient,TapeDelay,StereoDelay,PingPong,SoftDrive,HardDrive,AmpDrive,Count };
struct FxInfo { const char* name; const char* category; const char* character; };
inline constexpr std::array<FxInfo,Count> fxInfo{{
    {"Off","","Character"},{"Lowpass","Filter","Cutoff"},{"Highpass","Filter","Cutoff"},{"Bandpass","Filter","Frequency"},{"Notch","Filter","Frequency"},{"Resonant Lowpass","Filter","Cutoff"},{"Comb","Filter","Frequency"},{"Wah","Filter","Resonance"},{"Formant","Filter","Vowel"},
    {"Harmonic Exciter","Harmonics","Tone"},{"Even Harmonics","Harmonics","Color"},{"Odd Harmonics","Harmonics","Color"},{"Tube Saturation","Harmonics","Drive"},{"Soft Overdrive","Harmonics","Drive"},{"Waveshaper","Harmonics","Shape"},{"Octaver (up)","Harmonics","Color"},{"Wavefolder","Harmonics","Fold"},
    {"Cup Mute","Wind & Brass","Color"},{"Flutter Tongue","Wind & Brass","Rate"},{"Aye-Aye","Wind & Brass","Sharpness"},{"Air / Breath Noise","Wind & Brass","Tone"},
    {"Vibrato","Modulation","Rate"},{"Tremolo","Modulation","Rate"},{"Auto Pan","Modulation","Rate"},{"Chorus","Modulation","Rate"},{"Flanger","Modulation","Rate"},{"Phaser","Modulation","Rate"},{"Rotary","Modulation","Rate"},
    {"Space","Space & Texture","Motion"},{"Shimmer","Space & Texture","Color"},{"Stereo Spread","Space & Texture","Width"},{"Granular Texture","Space & Texture","Grain Size"},{"Stutter","Space & Texture","Repeat Length"},
    {"Lo-Fi Tape","Lo-Fi","Wear"},{"Mellotron Character","Lo-Fi","Age"},{"Vinyl Dust","Lo-Fi","Dust"},{"Vintage Sampler","Lo-Fi","Rate"},{"Bitcrusher","Lo-Fi","Bit Depth"},{"Radio / Telephone","Lo-Fi","Bandwidth"},{"Old Speaker","Lo-Fi","Size"},{"Cassette","Lo-Fi","Wear"},
    {"Room","Reverb","Size"},{"Plate","Reverb","Size"},{"Hall","Reverb","Size"},{"Ambient","Reverb","Size"},{"Tape Delay","Delay","Time"},{"Stereo Delay","Delay","Time"},{"Ping Pong Delay","Delay","Time"},{"Overdrive","Drive","Tone"},{"Distortion","Drive","Tone"},{"Amp","Drive","Tone"}
}};
inline bool isStatic(int t){return t>=Tape&&t<Count;}
inline bool isTime(int t){return t>=Room&&t<=PingPong;}
inline float unit(float x){return std::isfinite(x)?std::clamp(x,0.f,1.f):0.f;}
struct Slot{
    int type=Off,source=2,target=0; // 0 amount, 1 character, 2 mix
    float amount=.6f,character=.5f,mix=.65f,curve=0.f,minimum=0.f,maximum=1.f,smooth=12.f;
    float delaySeconds=0.f; // nonzero: host-synchronised time in seconds
    bool invert=false,bypass=false,locked=false;
};
struct Patch{
    std::array<Slot,slots> fx{};
    float mix=1.f,outputDb=0.f,ceiling=-1.f,intensity=.65f;
    int channel=0;
    bool limiter=true,bypass=false,midiThru=true,animate=true;
};
inline float mapCurve(float raw,const Slot& s){
    const float x=s.invert?1.f-unit(raw):unit(raw);
    const auto min=std::min(unit(s.minimum),unit(s.maximum)),max=std::max(unit(s.minimum),unit(s.maximum));
    return min+(max-min)*std::pow(x,std::pow(4.f,std::clamp(s.curve,-1.f,1.f)));
}
}
