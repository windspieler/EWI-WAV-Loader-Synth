#pragma once
#include "AeroFXPatch.h"
#include <vector>
#include <limits>
namespace aero_fx {
constexpr float pi=3.14159265358979323846f;
struct Stereo{float l=0,r=0;};
inline Stereo blend(Stereo x,Stereo y,float d){return {x.l+(y.l-x.l)*d,x.r+(y.r-x.r)*d};}
inline float sane(float x){return std::isfinite(x)?std::clamp(x,-16.f,16.f):0.f;}
inline float sat(float x){return std::tanh(sane(x));}
inline float db(float x){return std::pow(10.f,x*.05f);}
struct SVF {
    float z1=0,z2=0;
    std::array<float,3> run(float x,float freq,float q,float sr){
        float g=std::tan(pi*std::clamp(freq,15.f,sr*.42f)/sr),k=1.f/std::clamp(q,.55f,5.f);
        float a1=1.f/(1.f+g*(g+k)),a2=g*a1,a3=g*a2,z=x-z2;
        float v1=a1*z1+a2*z,v2=z2+a2*z1+a3*z;
        z1=sane(2*v1-z1);z2=sane(2*v2-z2);
        return {v2,v1*k,x-k*v1-v2};
    }
};
class FxSlot{
    float shimmerLfo=0,delayCurrent=0;
    float sr=48000,phase=0,mod=0,env=0,heldL=0,heldR=0,noiseLp=0,dcL=0,dcR=0;
    int type=Off,pos=0,age=0,n=0,holdCounter=0,loopCount=0,loopPos=0,loopLength=0;
    uint32_t seed=0x9e3779b9;
    std::array<SVF,8> f{};
    std::array<float,12> ap{};
    std::array<float,2> lp{},hp{},damp{};
    std::vector<float> lineL,lineR,loopL,loopR;
    float noise(){seed^=seed<<13;seed^=seed>>17;seed^=seed<<5;return float(seed)*(2.f/4294967296.f)-1.f;}
    float coef(float hz)const{return 1.f-std::exp(-2.f*pi*std::clamp(hz,10.f,sr*.42f)/sr);}
    float read(const std::vector<float>& b,float delay)const{
        if(age<1)return 0.f;
        delay=std::clamp(delay,1.f,float(n-2));
        const int d=int(delay);const float t=delay-d;
        const int i=(pos-d+n)%n,older=(i+n-1)%n;
        const float newerSample=age>=d?b[i]:0.f,olderSample=age>=d+1?b[older]:0.f;
        return newerSample+t*(olderSample-newerSample);
    }
    void write(Stereo x){lineL[pos]=sane(x.l);lineR[pos]=sane(x.r);if(++pos==n)pos=0;age=std::min(age+1,n-1);}
    float roll(float hz){phase+=hz/sr;if(phase>=1.f)phase-=1.f;return phase*2*pi;}
    float low(float x,int c,float hz){lp[c]+=coef(hz)*(x-lp[c]);return lp[c];}
    float high(float x,int c,float hz){hp[c]+=coef(hz)*(x-hp[c]);return x-hp[c];}
    float allpass(float x,float k,int offset,int stages){for(int i=offset;i<offset+stages;++i){float y=ap[i]-k*x;ap[i]=sane(x+k*y);x=y;}return x;}
    float dc(float x,int c){auto& a=c?dcR:dcL;a+=coef(18)*(x-a);return x-a;}
    Stereo tone(Stereo x,float lo,float hi){return {low(high(x.l,0,lo),0,hi),low(high(x.r,1,lo),1,hi)};}
    Stereo delayed(Stereo x,float dl,float dr,float fb,bool cross=false,float color=9000){
        Stereo y{read(lineL,dl),read(lineR,dr)};
        damp[0]+=coef(color)*(y.l-damp[0]);damp[1]+=coef(color)*(y.r-damp[1]);
        write({x.l+fb*(cross?damp[1]:damp[0]),x.r+fb*(cross?damp[0]:damp[1])});return y;
    }
    Stereo reverb(Stereo x,int t,float a,float c){
        // Causal four-tap stereo feedback diffuser, no latency on dry path.
        float scale=(t==Room?.55f:t==Plate?.8f:t==Hall?1.2f:1.55f)*(.65f+c*.8f);
        const float ms[]{.0297f,.0371f,.0411f,.0533f};
        Stereo y{};
        for(int i=0;i<4;++i){float d=ms[i]*scale*sr;
            y.l+=read(lineL,d)*(i%2?.22f:.28f);y.r+=read(lineR,d*1.117f)*(i%2?.28f:.22f);}
        float color=t==Plate?6500.f:t==Ambient?3800.f:4900.f;
        damp[0]+=coef(color)*(y.l-damp[0]);damp[1]+=coef(color)*(y.r-damp[1]);
        const float fb=.46f+.32f*c;
        float dl=allpass(damp[0],.57f,0,3),dr=allpass(damp[1],-.49f,6,3);
        write({x.l+fb*(.72f*dl+.28f*dr),x.r+fb*(.72f*dr-.28f*dl)});
        return {x.l*(1.f-.18f*a)+a*dl,x.r*(1.f-.18f*a)+a*dr};
    }
    Stereo grain(Stereo x,float a,float c){
        const float duration=(.035f+.15f*c)*sr;
        float angle=roll(sr/duration),q=angle/(2*pi);
        float q2=q+.5f;if(q2>=1)q2-=1;
        float w=.5f-.5f*std::cos(angle),w2=1-w;
        Stereo y{read(lineL,1+duration*q)*w+read(lineL,1+duration*q2)*w2,
                 read(lineR,1+duration*q)*w+read(lineR,1+duration*q2)*w2};
        write(x);return blend(x,y,a);
    }
    Stereo stutter(Stereo x,float a,float c){
        if(a<.025f){loopCount=loopPos=loopLength=0;return x;}
        if(!loopLength){loopLength=std::min(int(loopL.size()),std::max(16,int(sr*(.035f+.46f*c))));loopCount=loopPos=0;}
        if(loopCount<loopLength){loopL[loopCount]=x.l;loopR[loopCount]=x.r;++loopCount;return x;}
        int fade=std::max(1,std::min(loopLength/6,int(.008f*sr)));
        float w=std::min(1.f,std::min(float(loopPos+1)/fade,float(loopLength-loopPos)/fade));
        Stereo loop{loopL[loopPos]*w,loopR[loopPos]*w};if(++loopPos==loopLength)loopPos=0;
        return blend(x,loop,a);
    }
public:
    void prepare(float rate,float seconds=2.1f){
        sr=std::clamp(rate,8000.f,384000.f);n=int(sr*seconds)+8;
        lineL.assign(n,0);lineR.assign(n,0);loopL.assign(int(sr*.51f)+8,0);loopR=loopL;reset();
    }
    void reset(){type=Off;pos=age=holdCounter=loopCount=loopPos=loopLength=0;shimmerLfo=delayCurrent=0;phase=mod=env=heldL=heldR=noiseLp=dcL=dcR=0;f={};ap={};lp={};hp={};damp={};}
    void select(int t){if(t!=type){reset();type=t;}}
    Stereo process(Stereo x,const Slot& s,float raw){
        const int t=s.type;if(t<=Off||t>=Count||s.bypass){select(Off);return x;}select(t);
        float a=unit(s.amount),c=unit(s.character),mix=unit(s.mix);
        float aim=s.source==fixed?1.f:mapCurve(raw,s);
        mod+= (aim-mod)*(s.smooth<=.05f?1.f:1.f-std::exp(-1000.f/(sr*std::clamp(s.smooth,.1f,200.f))));
        if(s.source!=fixed){if(s.target==0)a*=mod;else if(s.target==1)c*=mod;else mix*=mod;}
        if(a<.00001f&&!isTime(t)&&t!=Stutter&&t!=Granular&&t!=Vibrato&&t!=Chorus&&t!=Flanger&&t!=Comb)return x;
        Stereo y=x;
        auto pair=[&](auto fn){return Stereo{fn(x.l,0),fn(x.r,1)};};
        auto hz=[&](float lo,float hi){return lo*std::pow(hi/lo,c);};
        switch(t){
            case Lowpass:case Highpass:case Bandpass:case Notch:case Resonant:{
                float cut=hz(100,12000);float q=t==Resonant?1.2f+3.1f*a:.8f+1.4f*a;
                if(t==Lowpass||t==Resonant)cut*=.35f+.65f*a;
                y=pair([&](float v,int ch){auto h=f[ch].run(v,cut,q,sr);return t==Highpass?h[2]:t==Bandpass?h[1]:t==Notch?h[0]+h[2]:h[0];});
                y=blend(x,y,a);break;}
            case Comb:{float d=sr/hz(100,2600);auto z=delayed(x,d,d*1.07f,.45f*a,false,7000);y={x.l+.48f*a*z.l,x.r+.48f*a*z.r};break;}
            case Wah:{float freq=280.f*std::pow(13.f,a);y=pair([&](float v,int ch){auto z=f[ch].run(v,freq,1.5f+3.f*c,sr);return 1.3f*z[1]+.3f*z[0];});y=blend(x,y,std::min(.95f,a*1.4f));break;}
            case Formant:case AyeAye:{
                float morph=t==AyeAye?a:c,ff1=850*std::pow(320.f/850,morph),ff2=1200*std::pow(2250.f/1200,morph);
                y=pair([&](float v,int ch){return .85f*f[ch].run(v,ff1,3.8f,sr)[1]+.8f*f[ch+2].run(v,ff2,4.3f,sr)[1]+.35f*f[ch+4].run(v,2900,3.5f,sr)[1];});
                y=blend(x,y,a);break;}
            case Exciter:{y=pair([&](float v,int ch){float h=high(v,ch,hz(600,4000));return v+.32f*a*dc(sat(h*4.f+.15f)-sat(.15f),ch);});break;}
            case EvenHarmonics:case Octaver:{
                y=pair([&](float v,int ch){float h=t==Octaver?std::abs(v):v*v;return v+a*(t==Octaver?.7f:.48f)*dc(h,ch)*(1.f+c*.5f);});break;}
            case OddHarmonics:y=pair([&](float v,int ch){return v+.35f*a*dc(sat(2.2f*v)-v,ch)*(1+c);});break;
            case Tube:y=pair([&](float v,int){float drive=1+3.5f*c;return (sat(v*drive+.12f)-sat(.12f))/std::sqrt(drive);});y=blend(x,y,a);break;
            case Overdrive:y=pair([&](float v,int){float drive=1.f+5.f*c;return sat(v*drive)/std::sqrt(drive);});y=blend(x,y,a);break;
            case Waveshaper:y=pair([&](float v,int){return std::sin(v*(1.2f+3.2f*c))*.64f;});y=blend(x,y,a);break;
            case Wavefolder:y=pair([&](float v,int){float k=v*(1.5f+4.f*c);float z=std::fmod(k+1.f,4.f);if(z<0)z+=4;return .75f*(1.f-std::abs(z-2.f));});y=blend(x,y,a);break;
            case CupMute:y=pair([&](float v,int ch){auto b=f[ch].run(v,hz(650,1700),1.9f,sr);return .65f*b[1]+.33f*b[0];});y=blend(x,y,a);break;
            case FlutterTongue:{float w=.5f-.5f*std::cos(roll(14+36*c));y=pair([&](float v,int ch){return v*(1.f-.7f*a*w)+.15f*a*w*(low(v,ch,1700)-v);});break;}
            case AirNoise:{env+=(std::max(std::abs(x.l),std::abs(x.r))-env)*.008f;float n1=noise();noiseLp+=coef(hz(1500,6500))*(n1-noiseLp);
                float nn=(n1-noiseLp)*env*.18f*a;y={x.l+nn,x.r+nn};break;}
            case Tremolo:case AutoPan:{float p=roll(.2f+11*c);float w=.5f+.5f*std::sin(p);y=t==AutoPan?Stereo{x.l*(1-a*w),x.r*(1-a*(1-w))}:Stereo{x.l*(1-a*w),x.r*(1-a*w)};break;}
            case Vibrato:case Chorus:case Flanger:{
                float p=roll(t==Vibrato?1.f+9*c:.08f+2.4f*c);
                float base=t==Chorus?.018f:t==Vibrato?.006f:.003f,depth=t==Chorus?.004f:t==Vibrato?.003f:.0025f;
                Stereo z=delayed(x,sr*(base+depth*a*std::sin(p)),sr*(base+depth*a*std::sin(p+1.4f)),t==Flanger?.55f*a:0.f,false,8000);
                y=blend(x,z,a*(t==Vibrato?1.f:.65f));break;}
            case Phaser:case Rotary:case Space:{
                float p=roll(t==Space?.04f+.75f*c:t==Rotary?.3f+6*c:.10f+2*c);
                float k=.3f+.55f*std::sin(p);float k2=.3f+.55f*std::cos(p);
                Stereo z{allpass(x.l,k,0,4),allpass(x.r,k2,6,4)};
                if(t==Rotary){z.l*=.7f+.3f*std::sin(p);z.r*=.7f+.3f*std::cos(p);}
                if(t==Space){z.l+=.17f*dc(sat(3*x.l)-x.l,0);z.r+=.17f*dc(sat(3*x.r)-x.r,1);}
                y=blend(x,z,a*(t==Space?.78f:.60f));break;}
            case Shimmer:{
                // Two crossfaded, descending delay taps per channel resample at 2x.
                // The direct tone is untouched. No reverb or delay feedback is used.
                constexpr float seconds=.046f;
                const float window=sr*seconds;
                const float q=roll(1.f/seconds)/(2*pi);
                shimmerLfo+= (.07f+1.05f*c*c)/sr;if(shimmerLfo>=1.f)shimmerLfo-=1.f;
                const float lfo=std::sin(2*pi*shimmerLfo),movement=.10f+.37f*c;
                auto tap=[&](const std::vector<float>& line,float pos){
                    pos-=std::floor(pos);float other=pos+.5f;if(other>=1.f)other-=1.f;
                    float w=.5f-.5f*std::cos(2*pi*pos);
                    return w*read(line,2.f+window*(1.f-pos))+(1.f-w)*read(line,2.f+window*(1.f-other));
                };
                float l=high(tap(lineL,q),0,100.f),r=high(tap(lineR,q+.23f),1,100.f);
                write({low(x.l,0,sr*.19f),low(x.r,1,sr*.19f)});
                // Crossmix keeps the octave present in mono; the slow LFO moves its stereo field.
                float mid=.5f*(l+r);
                y={x.l+1.4f*a*(.35f*mid+.65f*l)*(1.f+movement*lfo),
                   x.r+1.4f*a*(.35f*mid+.65f*r)*(1.f-movement*lfo)};
                break;}
            case StereoSpread:{float mid=.5f*(x.l+x.r),side=.5f*(x.l-x.r)*(1.f+1.2f*a*c);side+=.24f*a*c*(allpass(mid,.57f,0,3)-mid);y={mid+side,mid-side};break;}
            case Granular:y=grain(x,a,c);break;
            case Stutter:y=stutter(x,a,c);break;
            // All Lo-Fi algorithms have static time bases: no wow, pitch drift or flutter.
            case Tape:case Mellotron:case Cassette:{
                float hi=t==Tape?9000.f:t==Mellotron?4200.f:6500.f;hi*=1.f-.65f*c;
                auto z=tone(x,t==Mellotron?150.f:65.f,hi);
                env+=(std::max(std::abs(x.l),std::abs(x.r))-env)*.007f;
                float hiss=noise()*env*.009f*c;float drive=1.5f+1.4f*c;
                z={sat(z.l*drive)/std::sqrt(drive)+hiss,sat(z.r*drive)/std::sqrt(drive)+hiss};
                y=blend(x,z,a);break;}
            case Vinyl:{
                auto z=tone(x,110,6500.f-3000.f*c);env+=(std::max(std::abs(x.l),std::abs(x.r))-env)*.006f;
                float n1=noise(),crackle=std::abs(n1)>.998f-c*.002f?n1*.09f*env:0.f;
                z.l=sat(z.l*1.4f)/1.18f+crackle;z.r=sat(z.r*1.4f)/1.18f+crackle;y=blend(x,z,a);break;}
            case Sampler:case Bitcrusher:{
                int steps=t==Sampler?int(std::pow(2.f,8.f+4.f*(1-c))):int(std::pow(2.f,4.f+10.f*(1-c)));
                int every=t==Sampler?std::max(1,int(1+c*7)):1;
                if(holdCounter<=0){heldL=std::round(x.l*steps)/steps;heldR=std::round(x.r*steps)/steps;holdCounter=every;}--holdCounter;
                y=blend(x,{heldL,heldR},a);break;}
            case Radio:{auto z=tone(x,180+480*c,4200-2200*c);y=blend(x,{sat(z.l*2)*.7f,sat(z.r*2)*.7f},a);break;}
            case OldSpeaker:{auto z=tone(x,120+200*c,5600-2500*c);z.l+=.35f*f[0].run(x.l,550+700*c,1.5f,sr)[1];z.r+=.35f*f[1].run(x.r,550+700*c,1.5f,sr)[1];y=blend(x,{sat(z.l*1.7f)*.8f,sat(z.r*1.7f)*.8f},a);break;}
            case Room:case Plate:case Hall:case Ambient:y=reverb(x,t,a,c);break;
            case SoftDrive:case HardDrive:case AmpDrive:{
                // Tone-adjustable wet saturation. Keep the dry path and scale the drive output.
                float gain=1.f+(t==SoftDrive?5.f:t==HardDrive?18.f:11.f)*a;
                float cutoff=900.f+10500.f*c;
                y=pair([&](float v,int ch){
                    float z=high(v,ch,t==AmpDrive?95.f:35.f);
                    if(t==HardDrive)z=std::clamp(z*gain,-.82f,.82f);
                    else if(t==AmpDrive)z=sat(gain*z+.16f)-sat(.16f);
                    else z=sat(gain*z);
                    float tone=low(z,ch,t==AmpDrive?(.48f*cutoff+550.f):cutoff);
                    return dc(tone,ch)*(.88f/std::sqrt(gain));
                });
                break;}
            case TapeDelay:case StereoDelay:case PingPong:{
                const bool sync=s.delaySeconds>0.f;
                const float target=sr*(sync?s.delaySeconds:(.055f+.82f*c));
                if(delayCurrent==0.f)delayCurrent=target;
                else delayCurrent+=(target-delayCurrent)*coef(12.f);
                const float d=delayCurrent;
                const float right=sync?(t==StereoDelay?d*.75f:d):(t==TapeDelay?d:d*.79f);
                auto z=delayed(x,d,right,.25f+.42f*a,t==PingPong,t==TapeDelay?3200.f:8000.f);
                y={x.l+.85f*a*z.l,x.r+.85f*a*z.r};break;}
            default:break;
        }
        y={sane(y.l),sane(y.r)};return blend(x,y,mix);
    }
};
class Engine{
    std::array<FxSlot,slots> fx;
    std::array<float,129> midi{};
    int previousChannel=0;
public:
    Patch p;
    float peak=0.f,limiting=0.f;
    static constexpr int latencySamples=0;
    void prepare(float sr){for(int i=0;i<slots;++i)fx[i].prepare(sr,(i==1||i==3)?12.1f:2.1f);reset();}
    void reset(){midi={};for(auto& f:fx)f.reset();peak=limiting=0;previousChannel=p.channel;}
    void update(Patch next){if(next.channel!=previousChannel){midi={};previousChannel=next.channel;}if(next.bypass!=p.bypass)for(auto& f:fx)f.reset();p=next;}
    void control(int ch,int cc,int value){if((p.channel==0||p.channel==ch)&&cc>=0&&cc<128)midi[cc]=unit(value/127.f);}
    void pressure(int ch,int value){if(p.channel==0||p.channel==ch)midi[ccAftertouch]=unit(value/127.f);}
    float raw(int source)const{return source>=0&&source<=ccAftertouch?midi[source]:1.f;}
    static float softLimit(float x,float ceiling){
        // Linear through 90% of ceiling; continuous knee to a hard ceiling.
        x=sane(x);float sign=x<0?-1.f:1.f,a=std::abs(x),knee=ceiling*.9f;
        if(a<=knee)return x;
        return sign*std::min(ceiling,knee+(ceiling-knee)*std::tanh((a-knee)/(ceiling-knee)));
    }
    Stereo render(Stereo dry){
        dry={sane(dry.l),sane(dry.r)};if(p.bypass)return dry;
        Stereo wet=dry;
        for(int i=0;i<slots;++i)wet=fx[i].process(wet,p.fx[i],raw(p.fx[i].source));
        auto y=blend(dry,wet,unit(p.mix));float gain=db(std::clamp(p.outputDb,-40.f,12.f));
        y={sane(y.l*gain),sane(y.r*gain)};float pre=std::max(std::abs(y.l),std::abs(y.r));
        if(p.limiter){float ceiling=db(std::clamp(p.ceiling,-24.f,0.f));y={softLimit(y.l,ceiling),softLimit(y.r,ceiling)};}
        float out=std::max(std::abs(y.l),std::abs(y.r));peak=std::max(peak,out);limiting=std::max(limiting,std::max(0.f,pre-out));
        return y;
    }
};
}
