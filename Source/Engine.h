#pragma once
#include "Effects.h"
#include "MasterReverb.h"
#include "BuiltInWaves.h"
#include <memory>
#include <algorithm>
#include <array>
#include <cmath>
#include <complex>
#include <cstdint>
#include <vector>

namespace ewi {
inline constexpr double pi=3.14159265358979323846;
inline constexpr int N=2048, NL=10, HC=160, NV=6;
inline double clamp(double x,double lo,double hi){ return std::clamp(x,lo,hi); }
inline double sat(double x){x=clamp(x,-3,3);return x*(27+x*x)/(27+9*x*x);}
inline double blep(double t,double d){
    if(d<=0) return 0;
    if(t<d){t/=d;return 2*t-t*t-1;}
    if(t>1-d){t=(t-1)/d;return t*t+2*t+1;}
    return 0;
}
using Cycle=std::array<float,N>;
struct Wave {
    bool loaded=false;
    Cycle cycle{};
    std::array<std::array<float,N>,NL> tables{};
    // FFT, performed only when importing/restoring a wave (not in audio callback).
    static void fft(std::array<std::complex<double>,N>& a,bool inv){
        for(int i=1,j=0;i<N;i++){int bit=N>>1;for(;j&bit;bit>>=1)j^=bit;j^=bit;if(i<j)std::swap(a[i],a[j]);}
        for(int len=2;len<=N;len*=2){
            auto wlen=std::polar(1.0,(inv?2:-2)*pi/len);
            for(int i=0;i<N;i+=len){std::complex<double> w=1;
                for(int j=0;j<len/2;j++){auto u=a[i+j],v=a[i+j+len/2]*w;a[i+j]=u+v;a[i+j+len/2]=u-v;w*=wlen;}
            }
        }
        if(inv)for(auto& x:a)x/=N;
    }
    static Wave fromCycle(const Cycle& c){
        Wave wave; wave.cycle=c;
        std::array<std::complex<double>,N> spectrum{};
        for(int i=0;i<N;i++)spectrum[i]=std::isfinite(c[i])?c[i]:0;
        fft(spectrum,false);
        for(int l=0;l<NL;l++){
            auto a=spectrum;int h=std::max(1,HC>>l);
            a[0]=0;for(int k=h+1;k<N-h;k++)a[k]=0;
            fft(a,true);for(int i=0;i<N;i++)wave.tables[l][i]=float(a[i].real());
        }
        double peak=0;for(auto x:wave.tables[0])peak=std::max(peak,std::abs(double(x)));
        if(peak>1e-6&&std::isfinite(peak)){
            for(auto& t:wave.tables)for(auto& x:t)x=float(x*0.9/peak);
            wave.loaded=true;
        }
        return wave;
    }
    static Wave fromSamples(const float* samples,int frames){
        if(frames<16||!samples)return {};
        Cycle c{};
        for(int i=0;i<N;i++){double pos=double(i)*frames/N;int a=int(pos),b=std::min(a+1,frames-1);double frac=pos-a;
            c[i]=float(samples[a]*(1-frac)+samples[b]*frac);}
        return fromCycle(c);
    }
    double read(double ph,double dt)const{
        if(!loaded)return std::sin(2*pi*ph);
        int l=int(clamp(std::ceil(std::log2(std::max(dt*2*HC,1.0))),0,NL-1));
        auto& t=tables[l];double pos=ph*N;int i=int(std::floor(pos));double f=pos-i;
        double a=t[(i-1)&(N-1)],b=t[i&(N-1)],c=t[(i+1)&(N-1)],d=t[(i+2)&(N-1)];
        return b+0.5*f*(c-a+f*(2*a-5*b+4*c-d+f*(3*(b-c)+d-a)));
    }
};

// The standard waves share one immutable set of band-limited tables across instances.
inline const std::array<Wave,12>& standardWaves(){
    static const auto waves=[] {
        auto a=std::make_unique<std::array<Wave,12>>();
        for(int i=0;i<12;i++){Cycle c{};for(int j=0;j<N;j++)c[j]=waveData[i][j]/32768.f;(*a)[i]=Wave::fromCycle(c);}
        return a;
    }();
    return *waves;
}

struct Voice{
    double pe=0,pamt=0,fe=0,pitch=60,env=0,syncJ=0,dr1=0,dr2=0,vel=0;
    int fst=0,cb=0,note=60,heldNote=60;uint64_t age=0;
    bool syncPending=false,trig=false,ftrig=false,gate=false,active=false;
    std::array<double,3> o1{0,.33,.66},o2{.1,.2,.55},o3{};
    std::array<double,5> ladder{};
    std::array<double,2> svf{},svfb{};
    std::array<std::array<double,2>,3> form{};
    std::array<double,4096> comb{};
    void clearFilter(){ladder={};svf={};svfb={};form={};comb={};cb=0;}
};
class Engine{
public:
    Engine(){ (void)standardWaves(); }
    Values p=defaults();
    std::array<Wave,2> waves{};
    double breath=0,bite=0,bend=0,meter=0;
    void prepare(double rate){
        sr=std::max(1000.0,rate);voices={};voices[0].active=true;
        nn=0;lastPoly=60;age=0;breath=bite=bend=breathSmooth=lfo=peMax=meter=0;vsc=1;seed=0x9e3779b9;
        poly=false;cc={};channelPressure=0;for(auto& f:fx)f.prepare(sr);hall.prepare(sr);setParameters(p);
    }
    void setParameters(const Values& vals){
        p=vals; for(auto d:parameters){auto& x=p[d.id]; x=std::isfinite(x)?clamp(x,d.min,d.max):d.initial;}
        bool next=p[50]>=.5;
        if(next!=poly){allOff();for(auto& v:voices)v=Voice{};voices[0].active=!next;poly=next;}
        pw=p[2]/100;cent2=std::exp(p[4]*cent);semi2=std::exp(p[6]*semi);lvl2=p[5]/100;sub=p[7]/100;spread=p[8]*cent;
        res=p[11]/100;resl=std::min(res,.98);noise=p[25]/100;atk=1/(p[17]*.001*sr);rel=1/(p[18]*.001*sr);
        pk=p[19]<.5?1:1-std::exp(-1/(p[19]*.001*sr));gain=std::exp(p[24]*.11512925464970229);
        pstrength=p[26]/100;pdec=std::exp(-1/(p[28]*.001*sr));
        bcc=p[14]==1?2:11;bitecc=p[33]==0?1:p[33]==1?11:74;
        fatk=1/(p[37]*.001*sr);fdk=1-std::exp(-1/(p[38]*.001*sr));frl=1-std::exp(-1/(p[40]*.001*sr));
        fsus=p[39]/100;drive=1+p[41]*.06;
        bk=1-std::exp(-1/(.005*sr));bkf=1-std::exp(-1/(.001*sr));vsk=1-std::exp(-1/(.01*sr));
        meterDecay=std::exp(std::log(.001)/(.4*sr));
        int t1=int(p[63]),t2=int(p[64]);if(t1==t2)t2=0;
        fx[0].configure(t1,p[56]);fx[1].configure(t2,p[60]);
    }
    void midi(int status,int a,int b){
        status&=240;
        if(status==144&&b>0)noteOn(a,b);
        if(status==128||(status==144&&b==0))noteOff(a);
        if(status==176){
            if(a>=0&&a<120)cc[size_t(a)]=b/127.;
            if(a==121){cc={};channelPressure=0;}
            if(a==bitecc)bite=b/127.;
            if((p[14]==1||p[14]==2)&&a==bcc)breath=b/127.;
            if(a==120||a==123)allOff();
        }
        if(status==224)bend=(b*128+a-8192)/8192.;
        if(status==208){channelPressure=a/127.;if(p[14]==3)breath=channelPressure;}
        if(status==160&&p[14]==3)breath=b/127.;
    }
    void allOff(){nn=0;for(auto& v:voices)v.gate=false;}
    double modInput(int source)const{
        if(source>=0&&source<120)return cc[size_t(source)];
        return source==120?channelPressure:source==121?1.:0.;
    }
    Stereo sampleStereo(){
        lfo+=p[21]/sr;if(lfo>=1)lfo-=1;
        double vib=std::sin(2*pi*lfo)*p[20]*(p[23]==1?bite:1)*.01;
        breathSmooth+=(breath-breathSmooth)*(peMax>.02?bkf:bk);
        double bamp=p[14]==0?1:std::pow(clamp(breathSmooth,0,1),p[16]);
        double bfil=p[14]==0?1:breathSmooth;
        double sum=0,pem=0;int active=0;
        for(auto& v:voices)if(v.active){
            sum+=run(v,vib,bamp,bfil);active++;pem=std::max(pem,v.pe);
            if(poly&&!v.gate&&v.env<=0)v.active=false;
        }
        peMax=pem;vsc+=((active>1?1/std::sqrt(double(active)):1)-vsc)*vsk;
        double out=sat(sum*vsc);
        if(!std::isfinite(out)){for(auto& v:voices)v.clearFilter();return {};}
        Stereo signal{out,out};
        for(int s=0;s<2;s++)if(fx[s].selected()){
            double target=fxMap(modInput(int(p[fxSourceIds[s]])),p[fxCurveIds[s]],p[fxMaxIds[s]],p[fxDepthIds[s]]);
            signal=fx[s].process(signal,target,p[fxCharacterIds[s]]);
        }
        signal=hall.process(signal,p[15]*.01);
        if(!std::isfinite(signal.l)||!std::isfinite(signal.r)){for(auto& f:fx)f.prepare(sr);hall.prepare(sr);return {};}
        signal={clamp(signal.l,-1,1),clamp(signal.r,-1,1)};
        meter=std::max(std::max(std::abs(signal.l),std::abs(signal.r)),meter*meterDecay);
        return signal;
    }
    float sample(){auto x=sampleStereo();return float((x.l+x.r)*.5);}
private:
    std::array<FxSlot,2> fx{};
    MasterReverb hall;
    std::array<double,120> cc{};
    double channelPressure=0;
    static constexpr double cent=.000577622650466621,semi=.057762265046662;
    std::array<Voice,NV> voices{};std::array<int,128> notes{};
    int nn=0,lastPoly=60,bcc=2,bitecc=1;uint64_t age=0;uint32_t seed=1;
    bool poly=false;
    double sr=48000,breathSmooth=0,lfo=0,peMax=0,vsc=1,bk=0,bkf=0,vsk=0,meterDecay=0;
    double pw=0,cent2=1,semi2=1,lvl2=0,sub=0,spread=0,res=0,resl=0,noise=0,atk=0,rel=0,pk=0,gain=0,pstrength=0,pdec=0,fatk=0,fdk=0,frl=0,fsus=0,drive=1;
    double randBipolar(){seed^=seed<<13;seed^=seed>>17;seed^=seed<<5;return double(seed)/4294967296.*2-1;}
    void remove(int n){for(int i=0;i<nn;)if(notes[i]==n){for(int j=i;j<nn-1;j++)notes[j]=notes[j+1];nn--;}else i++;}
    void noteOn(int n,int vel){
        if(!poly){
            remove(n);bool first=nn==0;if(nn<127)notes[nn++]=n;auto& v=voices[0];v.gate=v.active=true;v.note=n;
            if(first)v.pitch=n;
            if(first||p[32]==1){v.trig=v.ftrig=true;v.vel=vel/127.;}
            return;
        }
        bool held=false;int best=-1;
        for(int i=0;i<NV;i++){auto& v=voices[i];if(v.active&&v.gate){held=true;if(best<0&&v.heldNote==n)best=i;}}
        if(best<0)for(int i=0;i<NV;i++)if(!voices[i].active){best=i;break;}
        if(best<0){best=0;for(int i=1;i<NV;i++)if(voices[i].age<voices[best].age)best=i;}
        auto& v=voices[best];bool was=v.active;
        if(!was){v.fst=0;v.fe=v.env=0;v.syncPending=false;v.clearFilter();}
        v.note=v.heldNote=n;v.gate=v.active=true;v.pitch=p[19]>.5&&held?lastPoly:n;v.trig=v.ftrig=true;v.vel=vel/127.;v.age=++age;lastPoly=n;
    }
    void noteOff(int n){
        if(!poly){remove(n);auto& v=voices[0];v.gate=nn>0;if(nn>0)v.note=notes[nn-1];}
        else for(auto& v:voices)if(v.active&&v.gate&&v.heldNote==n)v.gate=false;
    }
    double naive(int type,double ph,double dt)const{
        switch(type){
            case 0:return 2*ph-1;case 1:return ph<pw?1:-1;case 2:return 4*std::abs(ph-.5)-1;
            case 3:return std::sin(2*pi*ph);case 4:return (2*ph-1)*1.35;
            case 5:return (std::sin(2*pi*ph)+.5*std::sin(4*pi*ph)+.25*std::sin(8*pi*ph))*.6;
            case 7:case 8:return waves[type-7].read(ph,dt);
            default:return type>=9&&type<=20?standardWaves()[type-9].read(ph,dt):0;
        }
    }
    static double step(int type){return type==0?-2:type==1?2:type==4?-2.7:0;}
    double osc(std::array<double,3>& s,double dt,int type,double width,double detune){
        dt=std::min(dt,.45);double v=0;
        if(type==4){for(int i=0;i<3;i++){double d=std::min(dt*(1+(i-1)*detune),.49),ph=s[i];v+=2*ph-1-blep(ph,d);s[i]=ph+d;if(s[i]>=1)s[i]-=1;}return v*.45;}
        double ph=s[0];
        if(type==0)v=2*ph-1-blep(ph,dt);
        else if(type==1){v=(ph<width?1:-1)+blep(ph,dt);double p2=ph+1-width;if(p2>=1)p2-=1;v-=blep(p2,dt);}
        else if(type==6)v=randBipolar();
        else v=naive(type,ph,dt);
        s[0]=ph+dt;if(s[0]>=1)s[0]-=1;return v;
    }
    static std::array<double,2> svf(double x,double f,double k,double sr,std::array<double,2>& s){
        double g=std::tan(pi*f/sr),a1=1/(1+g*(g+k)),a2=g*a1,a3=g*a2,z=x-s[1],v1=a1*s[0]+a2*z,v2=s[1]+a2*s[0]+a3*z;
        s[0]=2*v1-s[0];s[1]=2*v2-s[1];return {v1,v2};
    }
    double run(Voice& v,double vib,double bampBase,double bfil){
        if(v.trig){v.pe=1;double src=p[27]==0?v.vel:p[27]==1?breath:std::max(v.vel,breath);v.pamt=src*pstrength;v.trig=false;}
        v.pe*=pdec;if(v.pe<.0005)v.pe=0;double pa=v.pe*v.pamt;
        if(v.ftrig){v.fst=1;v.ftrig=false;}if(!v.gate&&v.fst&&v.fst!=4)v.fst=4;
        switch(v.fst){case 1:v.fe+=fatk;if(v.fe>=1){v.fe=1;v.fst=2;}break;case 2:v.fe+=(fsus-v.fe)*fdk;if(std::abs(v.fe-fsus)<.001){v.fe=fsus;v.fst=3;}break;case 3:v.fe=fsus;break;case 4:v.fe-=v.fe*frl;if(v.fe<.0005){v.fe=0;v.fst=0;}break;}
        v.pitch+=(v.note-v.pitch)*pk;
        double semis=v.pitch+p[9]*12+bend*p[22]+vib+p[30]*pa;
        double dtb=std::min(440*std::exp((semis-69)*semi)/sr,.45);
        v.dr1+=randBipolar()*.0055-v.dr1*.000005;v.dr2+=randBipolar()*.0055-v.dr2*.000005;
        double dt=std::min(dtb*std::exp(v.dr1*p[51]*cent),.45),dd2=std::exp(v.dr2*p[51]*cent);
        v.env=v.gate?std::min(1.,v.env+atk):std::max(0.,v.env-rel);
        double bamp=std::max(bampBase,pa*.8),amp=v.env*bamp*(1+pa*.6);
        bool sync=p[42]==1;double sw=sync?std::exp(p[43]*bfil*semi):1,dt2=std::min(dtb*cent2*semi2*sw*dd2,.45);
        int t1=int(p[1]),t2=int(p[3]);double mp=v.o1[t1==4?1:0],sp=v.o2[t2==4?1:0];
        double s1=osc(v.o1,dt,t1,pw,spread),s2=osc(v.o2,dt2,t2,pw,spread);
        if(sync){
            if(v.syncPending){s2+=(v.syncJ-step(t2))*.5*blep(mp,dt);v.syncPending=false;}
            if(mp+dt>=1){double u=(1-mp)/dt,spb=sp+u*dt2;spb-=std::floor(spb);
                v.syncJ=naive(t2,0,dt2)-naive(t2,spb,dt2);s2+=v.syncJ*.5*blep(mp,dt);
                if(sp+dt2>=1&&(1-sp)/dt2>=u)s2-=step(t2)*.5*blep(sp,dt2);
                v.syncPending=true;double snp=(1-u)*dt2;v.o2[0]=snp;if(t2==4)v.o2[1]=v.o2[2]=snp;
            }
        }else v.syncPending=false;
        double s3=osc(v.o3,dt*.5,1,.5,0),mm=clamp(p[45]/100+p[46]/100*bfil+p[47]/100*bite,0,1);
        double mix=p[44]==1?(s1*(1-mm)+s2*mm)*.75+s3*sub*.5:(s1+s2*lvl2+s3*sub)*.5;
        double xin=sat((mix+randBipolar()*(noise*bamp+p[31]/100*pa))*drive);
        int ft=int(p[12]);double fc=p[10]*std::exp(.693147*(p[13]*bfil+p[29]*pa+p[36]*v.fe+p[52]*.01*((semis-60)/12)));
        fc=clamp(fc,20,sr*(ft<=2?.25:.45));
        double fo=0;
        if(ft<=2){
            double fqn=2*fc/sr,lq=1-fqn,lpp=fqn+.8*fqn*lq,lff=2*lpp-1,rq=resl*(1+.5*lq*(1-lq+5.6*lq*lq));
            auto& l=v.ladder;double lx=xin-rq*l[4],a=l[1];l[1]=(lx+l[0])*lpp-l[1]*lff;
            double b=l[2];l[2]=(l[1]+a)*lpp-l[2]*lff;a=l[3];l[3]=(l[2]+b)*lpp-l[3]*lff;l[4]=sat((l[3]+a)*lpp-l[4]*lff);l[0]=lx;
            fo=l[ft==0?4:ft==1?3:2]*(1+.6*resl);
        }else if(ft==8){
            double cd=clamp(sr/fc,2,4000),pos=v.cb+8192-cd;int i=int(pos);double fr=pos-i;
            double a=v.comb[i&4095],d=a+(v.comb[(i+1)&4095]-a)*fr,cy=sat(xin+resl*.97*d);
            v.comb[v.cb]=cy;v.cb=(v.cb+1)&4095;fo=cy*(1-.6*resl);
        }else if(ft==9){
            static constexpr double freqs[5][3]={{800,1150,2900},{400,1600,2700},{350,1700,2700},{450,800,2830},{325,700,2530}};
            static constexpr double gains[3]={1,.6,.3};
            double vp=clamp(p[48]+p[49]*bfil,0,4);int vi=std::min(int(vp),3);double fr=vp-vi,k=.5-.42*res;
            for(int i=0;i<3;i++){double f=clamp((freqs[vi][i]*(1-fr)+freqs[vi+1][i]*fr)*fc/800,20,sr*.45);fo+=svf(xin,f,k,sr,v.form[i])[0]*k*gains[i];}fo*=3;
        }else{
            double k=2*std::exp(-res*3.7);auto a=svf(xin,fc,k,sr,v.svf);double h=xin-k*a[0]-a[1];
            switch(ft){case 3:fo=a[1];break;case 4:fo=a[0]*k;break;case 5:fo=h;break;case 6:{auto b=svf(h,fc,k,sr,v.svfb);fo=h-k*b[0]-b[1];break;}case 7:fo=xin-k*a[0];break;}
        }
        return fo*amp*gain;
    }
};
}
