#pragma once
#include <array>
#include <algorithm>
#include <cmath>
#include <cstdint>

namespace aero {
constexpr double pi = 3.14159265358979323846;
inline double clamp(double x, double lo, double hi) { return std::clamp(x, lo, hi); }
inline double smooth(double a, double b, double x) {
    auto t = clamp((x-a)/(b-a), 0., 1.); return t*t*(3.-2.*t);
}
struct Patch {
    std::array<double,5> level { .85,.35,.15,.06,.02 };
    std::array<double,5> resonance { .42,.35,.30,.25,.20 };
    std::array<double,4> wind { .8,.65,.48,.32 };
    double mix=.28, windGain=.60, timbre=.36, edge=.12, edgeThreshold=.58;
    double threshold=.025, sensitivity=1., curve=1.1, maximum=1.;
    double attackMs=8., releaseMs=25., filterAttack=.30, timbreAttack=.23;
    double glideMs=8., lipRange=2., lipColour=.30, filterOct=0., octave=0., tune=0., transpose=0.;
    double loudness=.55, outputDb=-12.;
    int breathMode=0, breathCc=2, lipMode=0, lipCc=3, invertLip=0, channel=0;
    int basicOn=1;
    int spaceType=0,delayType=0,reverbType=0;
    int delaySync=0,fxOrder=0,driveType=0;
    double driveAmount=.45,driveTone=.5,driveWet=0;
    double compThreshold=-18,compRatio=3,compAttack=12,compRelease=160,compMakeup=0,compMix=0;
    double spaceAmount=.5,spaceCharacter=.5,spaceWet=0,delayFeedback=.35,delayTime=.35,delayWet=0,reverbAmount=.45,reverbSize=.5,reverbWet=0;
};
struct SVF {
    double z1=0., z2=0., a1=1.,a2=0.,a3=0.,q=1.;
    void set(double f,double res,double sr) {
        f=clamp(f,12.,sr*.43);
        q=clamp(res,.5,8.);
        const auto g=std::tan(pi*f/sr), k=1./q;
        a1=1./(1.+g*(g+k)); a2=g*a1; a3=g*a2;
    }
    double tick(double x) {
        const auto v3=x-z2, v1=a1*z1+a2*v3, v2=z2+a2*z1+a3*v3;
        z1=2.*v1-z1; z2=2.*v2-z2; return v2;
    }
    void reset(){z1=z2=0.;}
};
struct DC {
    double last=0.,out=0.;
    double tick(double x,double r){out=x-last+r*out;last=x;return out;}
    void reset(){last=out=0.;}
};
class Engine {
public:
    Patch p;
    void prepare(double sampleRate) {
        sr=sampleRate>1000.?sampleRate:44100.; isr=sr*2.;
        dcR=std::exp(-2.*pi*12./isr);
        fast=coef(5.); lag=coef(60.); paramLag=coef(18.);
        // 31-tap windowed sinc anti-alias low-pass before 2:1 decimation.
        double sum=0.;
        for(int i=0;i<31;++i) {
            double n=i-15., fc=.215;
            fir[i]=(n==0.?2.*fc:std::sin(2.*pi*fc*n)/(pi*n))
                *(.42-.5*std::cos(2.*pi*i/30.)+.08*std::cos(4.*pi*i/30.));
            sum+=fir[i];
        }
        for(auto& c:fir)c/=sum;
        reset();
    }
    void reset() {
        held.fill(0); serial=0; current=-1; velocity=0.;
        breath=0.; wheel=0.; lip=0.; pressure=0.;
        amp=slowBreath=breathSmooth=0.; lipSmooth=0.; bendSmooth=0.;
        phase=0.; pitch=60.; filterHz=261.6256;
        counter=0; index=0; history.fill(0.);
        for(auto& f:filters)f.reset();
        for(auto& d:dc)d.reset();
        sm=p; active=false; gain=std::pow(10.,p.outputDb/20.);
    }
    void panic(){reset();}
    void noteOn(int ch,int n,int v){
        if(!accept(ch)||n<0||n>127)return;
        if(v==0){noteOff(ch,n);return;}
        const int idx=(ch-1)*128+n;
        bool wasHeld=current>=0;
        held[idx]=++serial; velocities[idx]=clamp(v/127.,0.,1.); current=idx;
        velocity=velocities[idx]; active=true;
        if(!wasHeld && amp<.002) {
            pitch=targetPitch(); filterHz=midiHz(pitch-p.octave*12.+p.filterOct*12.);
        }
    }
    void noteOff(int ch,int n){
        if(!accept(ch)||n<0||n>127)return;
        const int idx=(ch-1)*128+n; held[idx]=0;
        if(idx!=current)return;
        current=-1; std::uint64_t best=0;
        for(int i=0;i<2048;++i)if(held[i]>best){best=held[i];current=i;}
        if(current>=0){velocity=velocities[current];}
    }
    void control(int ch,int cc,int val) {
        if(!accept(ch))return;
        if(cc==120||cc==123){panic();return;}
        if(cc==121){breath=wheel=lip=pressure=0.;return;}
        double x=clamp(val/127.,0.,1.);
        if((p.breathMode==0&&cc==2)||(p.breathMode==1&&cc==11)||(p.breathMode==2&&cc==p.breathCc))breath=x;
        if(cc==p.lipCc)lip=x;
    }
    void bend(int ch,int value){
        if(accept(ch))wheel=clamp((value-8192.)/(value>=8192?8191.:8192.),-1.,1.);
    }
    void aftertouch(int ch,int v){
        if(accept(ch)){pressure=clamp(v/127.,0.,1.);if(p.breathMode==3)breath=pressure;}
    }
    float render() {
        tick(); tick();
        double out=0.;
        for(int k=0;k<31;++k)out+=fir[k]*history[(index+30-k)%31];
        return static_cast<float>(clamp(out,-.95,.95));
    }
    double meter()const{return amp;}
    int note()const{return current<0?-1:current%128;}
private:
    double sr=44100.,isr=88200.,dcR=.999,fast=.01,lag=.001,paramLag=.001;
    Patch sm;
    std::array<SVF,5> filters{};
    std::array<DC,4> dc{};
    std::array<double,31> fir{},history{};
    std::array<std::uint64_t,2048> held{};
    std::array<double,2048> velocities{};
    std::uint64_t serial=0;
    int current=-1,index=0; unsigned counter=0;
    double velocity=0.,breath=0.,wheel=0.,lip=0.,pressure=0.;
    double amp=0.,slowBreath=0.,breathSmooth=0.,lipSmooth=0.,bendSmooth=0.,phase=0.,pitch=60.,filterHz=261.6256,gain=.25;
    double attackCoeff=.001,releaseCoeff=.001,glideCoeff=1.;
    bool active=false;
    bool accept(int ch)const{return ch>=1&&ch<=16&&(p.channel==0||p.channel==ch);}
    double coef(double ms)const{return ms<=.01?1.:1.-std::exp(-1000./(isr*ms));}
    static double midiHz(double n){return 440.*std::exp2((n-69.)/12.);}
    double targetPitch()const{
        return (current<0?pitch-p.octave*12.-p.transpose-p.tune:current%128)+p.octave*12.+p.transpose+p.tune;
    }
    static double blep(double t,double d) {
        if(t<d){t/=d;return t+t-t*t-1.;}
        if(t>1.-d){t=(t-1.)/d;return t*t+t+t+1.;}
        return 0.;
    }
    void update() {
        double a=1.-std::pow(1.-paramLag,8.);
        auto s=[a](double& x,double y){x+=a*(y-x);};
        for(int i=0;i<5;++i){s(sm.level[i],p.level[i]);s(sm.resonance[i],p.resonance[i]);}
        for(int i=0;i<4;++i)s(sm.wind[i],p.wind[i]);
        s(sm.mix,p.mix);s(sm.windGain,p.windGain);s(sm.timbre,p.timbre);
        s(sm.edge,p.edge);s(sm.edgeThreshold,p.edgeThreshold);
        s(sm.loudness,p.loudness);s(sm.filterAttack,p.filterAttack);s(sm.timbreAttack,p.timbreAttack);
        s(sm.lipColour,p.lipColour);s(sm.outputDb,p.outputDb);
        s(sm.filterOct,p.filterOct);s(sm.octave,p.octave); // basic switch handled below
        attackCoeff=coef(p.attackMs);releaseCoeff=coef(p.releaseMs);glideCoeff=coef(p.glideMs);
        gain=std::pow(10.,sm.outputDb/20.);
        for(int i=0;i<5;++i) {
            double q=.68+7.0*sm.resonance[i]*sm.resonance[i]/(1.+.32*i);
            filters[i].set(filterHz*(i+1),q,isr);
        }
    }
    void tick() {
        const double raw=current<0?0.:(p.breathMode==4?velocity:breath);
        const double scaled=clamp((raw-p.threshold)/std::max(.01,1.-p.threshold)*p.sensitivity,0.,1.);
        const double wanted=std::pow(scaled,clamp(p.curve,.35,3.))*p.maximum;
        amp+=(wanted-amp)*(wanted>amp?attackCoeff:releaseCoeff);
        breathSmooth+=fast*(wanted-breathSmooth);slowBreath+=lag*(wanted-slowBreath);
        const double transient=clamp((breathSmooth-slowBreath)*1.6,-1.,1.);
        double l=0.,b=0.;
        if(p.lipMode==0){b=wheel;l=std::max(0.,-wheel);}
        else if(p.lipMode==1||p.lipMode==2){l=p.lipMode==1?lip:pressure;if(p.invertLip)l=1.-l;b=-l;}
        lipSmooth+=fast*(l-lipSmooth);bendSmooth+=fast*(b-bendSmooth);
        if(current>=0)pitch+=glideCoeff*(targetPitch()-pitch);
        const double freq=clamp(midiHz(pitch+bendSmooth*p.lipRange),12.,sr*.42);
        // Oscillator range and optical filter register are independently adjustable.
        const double baseFilter=freq*std::exp2(sm.filterOct-sm.octave)
            *(1.+1.6*sm.lipColour*lipSmooth+1.4*sm.filterAttack*std::max(0.,transient));
        filterHz+=(baseFilter-filterHz)*(baseFilter>filterHz?fast:lag);
        if((counter++ & 7)==0)update();
        const double dt=freq/isr;
        const double duty=clamp(.5-.40*sm.timbre-.12*sm.timbreAttack*transient,.07,.5);
        double pulse=(phase<duty?1.:-1.)-(2.*duty-1.);
        pulse+=blep(phase,dt);
        double shifted=phase-duty;if(shifted<0.)shifted+=1.;
        pulse-=blep(shifted,dt);
        auto narrow=[dt](double t){
            if(t<0.)t+=1.;
            double shift=t-.065;if(shift<0.)shift+=1.;
            return (t<.065?1.:0.)+.5*(blep(t,dt)-blep(shift,dt));
        };
        double edgePulse=narrow(phase)-narrow(phase-.5);
        phase+=dt;if(phase>=1.)phase-=1.;
        const double bright=sm.edge*smooth(sm.edgeThreshold,std::min(1.05,sm.edgeThreshold+.25),amp);
        const double x=amp*pulse*.42;
        double bot=0.,f1=0.;
        for(int i=0;i<5;++i){
            double f=filters[i].tick(x);
            if(i==0)f1=f;
            bot+=f*sm.level[i];
        }
        // Each multiplication is AC coupled. W2 ~ A^2, W3 ~ A^3, W4 ~ A^4.
        const double driven=std::tanh(f1*(.30+2.6*sm.windGain));
        const double w2=dc[0].tick(driven*driven,dcR);
        const double w3=dc[1].tick(driven*w2,dcR);
        const double w4=dc[2].tick(w2*w2,dcR);
        const double wot=sm.wind[0]*f1*.8+2.*sm.wind[1]*w2+3.5*sm.wind[2]*w3+6.*sm.wind[3]*w4;
        const double baseGate=p.basicOn?1.:0.;
        const double tone=(1.-sm.mix)*bot*baseGate+sm.mix*wot;
        // Breath-threshold edge circuit: additional narrow-pulse signal. No sample tables.
        double mixed=tone+bright*amp*edgePulse*.40;
        if(current<0 && amp<.00005) { amp=0.; if(active){for(auto& f:filters)f.reset();for(auto& d:dc)d.reset();active=false;} mixed=0.; }
        const double y=dc[3].tick(std::tanh(mixed*(.65+3.4*sm.loudness)),dcR);
        history[index]=gain*y; index=(index+1)%31;
    }
};
}
