#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <random>
#include <string_view>
namespace breath {
constexpr int slots=5,ccAftertouch=128,fixed=129;
enum Fx { Off,Lowpass,Highpass,Bandpass,Notch,Resonant,Comb,Wah,Formant,
    Exciter,EvenHarmonics,OddHarmonics,Tube,Overdrive,Waveshaper,Octaver,Wavefolder,
    CupMute,FlutterTongue,AyeAye,AirNoise,
    Vibrato,Tremolo,AutoPan,Chorus,Flanger,Phaser,Rotary,
    Space,Shimmer,StereoSpread,Granular,Stutter,
    Tape,Mellotron,Vinyl,Sampler,Bitcrusher,Radio,OldSpeaker,Cassette,
    Room,Plate,Hall,Ambient,TapeDelay,StereoDelay,PingPong,Count };
struct FxInfo { const char* name; const char* category; const char* character; };
inline constexpr std::array<FxInfo,Count> fxInfo{{
    {"Off","","Character"},{"Lowpass","Filter","Cutoff"},{"Highpass","Filter","Cutoff"},{"Bandpass","Filter","Frequency"},{"Notch","Filter","Frequency"},{"Resonant Lowpass","Filter","Cutoff"},{"Comb","Filter","Frequency"},{"Wah","Filter","Resonance"},{"Formant","Filter","Vowel"},
    {"Harmonic Exciter","Harmonics","Tone"},{"Even Harmonics","Harmonics","Color"},{"Odd Harmonics","Harmonics","Color"},{"Tube Saturation","Harmonics","Drive"},{"Soft Overdrive","Harmonics","Drive"},{"Waveshaper","Harmonics","Shape"},{"Octaver (up)","Harmonics","Color"},{"Wavefolder","Harmonics","Fold"},
    {"Cup Mute","Wind & Brass","Color"},{"Flutter Tongue","Wind & Brass","Rate"},{"Aye-Aye","Wind & Brass","Sharpness"},{"Air / Breath Noise","Wind & Brass","Tone"},
    {"Vibrato","Modulation","Rate"},{"Tremolo","Modulation","Rate"},{"Auto Pan","Modulation","Rate"},{"Chorus","Modulation","Rate"},{"Flanger","Modulation","Rate"},{"Phaser","Modulation","Rate"},{"Rotary","Modulation","Rate"},
    {"Space","Space & Texture","Motion"},{"Shimmer","Space & Texture","Color"},{"Stereo Spread","Space & Texture","Width"},{"Granular Texture","Space & Texture","Grain Size"},{"Stutter","Space & Texture","Repeat Length"},
    {"Lo-Fi Tape","Lo-Fi","Wear"},{"Mellotron Character","Lo-Fi","Age"},{"Vinyl Dust","Lo-Fi","Dust"},{"Vintage Sampler","Lo-Fi","Rate"},{"Bitcrusher","Lo-Fi","Bit Depth"},{"Radio / Telephone","Lo-Fi","Bandwidth"},{"Old Speaker","Lo-Fi","Size"},{"Cassette","Lo-Fi","Wear"},
    {"Room","Reverb","Size"},{"Plate","Reverb","Size"},{"Hall","Reverb","Size"},{"Ambient","Reverb","Size"},{"Tape Delay","Delay","Time"},{"Stereo Delay","Delay","Time"},{"Ping Pong Delay","Delay","Time"}
}};
inline bool isStatic(int t){return t>=Tape&&t<Count;}
inline bool isTime(int t){return t>=Room&&t<Count;}
inline float unit(float x){return std::isfinite(x)?std::clamp(x,0.f,1.f):0.f;}
struct Slot{
    int type=Off,source=2,target=0; // 0 amount, 1 character, 2 mix
    float amount=.6f,character=.5f,mix=.65f,curve=0.f,minimum=0.f,maximum=1.f,smooth=12.f;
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
inline bool unique(const Patch& p){
    std::array<bool,Count> used{};
    for(auto& s:p.fx){if(s.type>Off&&s.type<Count){if(used[s.type])return false;used[s.type]=true;}}
    return true;
}
inline int active(const Patch& p){int n=0;for(auto& s:p.fx)if(s.type!=Off&&!s.bypass)++n;return n;}
inline bool randomize(Patch& p,std::uint32_t seed,bool parametersOnly=false){
    Patch out=p;std::mt19937 gen(seed);
    auto r=[&](float lo,float hi){return std::uniform_real_distribution<float>(lo,hi)(gen);};
    auto pick=[&](int lo,int hi){return std::uniform_int_distribution<int>(lo,hi)(gen);};
    float strength=unit(p.intensity);
    if(strength<=0.f)return false;
    int fixedActive=0,freeSlots=0;std::array<bool,Count> used{};
    for(auto& s:out.fx){
        if(!s.locked){++freeSlots;continue;}
        if(s.type!=Off){if(s.type<0||s.type>=Count||used[s.type])return false;used[s.type]=true;if(!s.bypass)++fixedActive;
            if(isStatic(s.type)&&s.source!=fixed)return false;}
    }
    if(!freeSlots)return false;
    if(parametersOnly){
        // Keep all existing effect identities and bypass states.
        if(!unique(out)||active(out)<2)return false;
    }else{
        const int lo=std::max(2,fixedActive),hi=std::min(slots,fixedActive+freeSlots);
        if(lo>hi)return false;
        int n=pick(lo,hi)-fixedActive;
        std::array<int,slots> free{};int f=0;for(int i=0;i<slots;++i)if(!out.fx[i].locked)free[f++]=i;
        std::shuffle(free.begin(),free.begin()+f,gen);
        std::array<int,slots> types{};
        for(int i=0;i<n;++i){
            int t;do{t=pick(1,Count-1);}while(used[t]);used[t]=true;types[i]=t;
        }
        // Time effects tend to the end of the chain; locks can prevent that.
        std::sort(free.begin(),free.begin()+n);
        std::stable_sort(types.begin(),types.begin()+n,[](int a,int b){return isTime(a)<isTime(b);});
        for(int i=0;i<f;++i){auto& s=out.fx[free[i]];s=Slot{};s.type=i<n?types[i]:Off;}
    }
    for(int i=0;i<slots;++i){
        auto& s=out.fx[i];if(s.locked||s.type==Off)continue;
        if(!parametersOnly){s.source=isStatic(s.type)?fixed:2;s.target=0;}
        else if(isStatic(s.type))s.source=fixed;
        auto move=[&](float a,float b){return a+(b-a)*strength;};
        s.amount=move(s.amount,r(.12f,.72f));s.character=move(s.character,r(.12f,.86f));
        s.mix=move(s.mix,r(.18f,isTime(s.type)?.51f:.76f));
        if(!parametersOnly||s.source!=fixed){
            s.curve=move(s.curve,r(-.55f,.65f));s.minimum=0.f;s.maximum=move(s.maximum,r(.65f,1.f));s.invert=false;
        }
    }
    if(!unique(out)||active(out)<2||active(out)>slots)return false;
    p=out;return true;
}
inline constexpr std::array<const char*,32> presetNames{{
 "Brass Reactor","Vowel Machine","Filter Storm","Comb Crystal","Reed on Fire","Octave Sparks","Folded Copper","Air Blade",
 "Flutter Storm","Pulse Engine","Orbital Spin","Liquid Chorus","Jet Flanger","Phase Tunnel","Spectral Aurora","Shimmer Gate",
 "Grain Cloud","Broken Transmission","Tape Heat","Mellotron Dream","Vinyl Planet","Sampler Fracture","Cassette Radio","Bitstorm",
 "Room Explosion","Plate of Ice","Cathedral Wind","Infinite Nebula","Tape Comet","Stereo Echo Field","Ping Pong Galaxy","Cosmic Metamorphosis"
}};
inline Patch factory(int i){
    Patch p;
    static constexpr int recipes[32][4]={
        {CupMute,EvenHarmonics,Off,Off},{Formant,AyeAye,Off,Off},{Resonant,Wah,Off,Off},{Comb,Exciter,Off,Off},
        {Tube,OddHarmonics,Off,Off},{Octaver,Chorus,Off,Off},{Wavefolder,Overdrive,Off,Off},{Highpass,AirNoise,Off,Off},
        {FlutterTongue,Exciter,Off,Off},{Tremolo,Stutter,Off,Off},{Rotary,AutoPan,Off,Off},{Chorus,StereoSpread,Off,Off},
        {Flanger,EvenHarmonics,Off,Off},{Phaser,Notch,Off,Off},{Space,Exciter,Off,Off},{Shimmer,Tremolo,Off,Off},
        {Granular,StereoSpread,Off,Off},{Bandpass,Radio,Off,Off},{Tube,Tape,Off,Off},{Vibrato,Mellotron,Off,Off},
        {Vinyl,Lowpass,Off,Off},{Waveshaper,Sampler,Off,Off},{Cassette,OldSpeaker,Off,Off},{Bitcrusher,Phaser,Off,Off},
        {Exciter,Room,Off,Off},{Shimmer,Plate,Off,Off},{Chorus,Hall,Off,Off},{Space,Ambient,Off,Off},
        {Wah,TapeDelay,Off,Off},{Flanger,StereoDelay,Off,Off},{Octaver,PingPong,Off,Off},{Space,Granular,Plate,PingPong}
    };
    i=std::clamp(i,0,31);
    for(int j=0;j<4;++j){
        auto& s=p.fx[j];s.type=recipes[i][j];if(s.type==Off)continue;
        s.source=isStatic(s.type)?fixed:2;s.target=0;
        s.amount=.90f+.025f*((i+j)%4);
        s.character=.25f+.10f*((i*3+j)%6);
        s.mix=.86f+.03f*((i+j)%5);
        s.minimum=0.f;s.maximum=.97f+.01f*((i+j)%4);
        s.curve=-.35f+.15f*((i+j)%5);s.invert=false;
    }
    return p;
}
}
