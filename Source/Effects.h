#pragma once
#include "Parameters.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <vector>

namespace ewi {
inline constexpr int fxCount=12;
inline constexpr int fxTypeIds[2]={63,64}, fxSourceIds[2]={53,57},
    fxCurveIds[2]={54,58}, fxDepthIds[2]={55,59}, fxCharacterIds[2]={56,60}, fxMaxIds[2]={61,62};
inline constexpr double fxPi=3.14159265358979323846;
inline double fxMap(double raw,double shape,double maxIn,double depth){
    return std::pow(std::clamp(raw*127.0/std::clamp(maxIn,1.,127.),0.,1.),std::clamp(shape,.25,4.0))*std::clamp(depth,0.,100.)*.01;
}
inline double fxCharacter(int type,double p){
    double n=std::clamp(p*.01,0.,1.);
    switch(type){
        case 1:return .15+1.85*n;
        case 2:return 1000*std::pow(5.,n);
        case 3:return 1+4*n;
        case 4:return 1500*std::pow(4.,n);
        case 5:return .1+2.9*n;
        case 6:return 1+11*n;
        case 7:return 1.2+3.8*n;
        case 8:return .06+.94*n;
        case 9:return 700+900*n;
        case 10:return 15+35*n;
        case 11:return .65+.85*n;
        case 12:return n;
        default:return 0;
    }
}
inline const char* fxCharacterName(int t){
    switch(t){case 1:case 5:case 6:case 10:return "RATE";case 2:case 4:return "TONE";case 3:return "DRIVE";case 7:return "RESONANCE";case 8:return "RATE";case 11:return "SHARPNESS";case 12:return "AGE";case 9:return "COLOR";default:return "CHARACTER";}
}
template<class Random> void randomFx(Values& p, Random&& r){
    auto range=[&](double a,double b){return a+r()*(b-a);};
    int a=r()<.78?1+int(r()*fxCount):0;
    int b=r()<.78?1+int(r()*(fxCount-(a>0))):0;
    if(a>0&&b>=a)++b;
    p[63]=a;p[64]=b;
    for(int s=0;s<2;s++){
        const int t=int(p[fxTypeIds[s]]);
        p[fxDepthIds[s]]=t?range(5,100):0;
        if(t){
            p[fxCharacterIds[s]]=range(0,100);
            p[fxCurveIds[s]]=r()<.20?range(.25,4):range(.5,2.5);
            p[fxMaxIds[s]]=r()<.25?127:range(40,127);
        }
    }
}
struct Stereo { double l=0,r=0; };
class FxSlot {
    static constexpr int size=32768,mask=size-1;
    // Heap allocation at construction; no allocation in process/reset.
    std::vector<double> buf=std::vector<double>(4*size,0.);
    std::array<double,48> st{};
    int type=0,pos=0;
    double sr=48000,smooth=0,airEnv=0,airHp=0,flDamp=0;
    uint32_t seed=0x6d2b79f5;
    static double sat(double x){x=std::clamp(x,-3.,3.);return x*(27+x*x)/(27+9*x*x);}
    double noise(){seed^=seed<<13;seed^=seed>>17;seed^=seed<<5;return double(seed)/4294967296.*2-1;}
    double read(int line,double delay)const{
        double r=pos+size-std::clamp(delay,1.,double(size-2));
        int i=int(r);double f=r-i;const auto base=line*size;
        return buf[base+(i&mask)]+f*(buf[base+((i+1)&mask)]-buf[base+(i&mask)]);
    }
    void reset(int t,double p){
        type=t;pos=0;st={};st[2]=p;std::fill(buf.begin(),buf.end(),0.);
    }
    double phase(double rate){st[4]+=rate/sr;st[4]-=std::floor(st[4]);return st[4];}
    double wah(double x,double g,double k,int i){
        double a1=1/(1+g*(g+k)),a2=g*a1,a3=g*a2,z=x-st[i+1];
        double v1=a1*st[i]+a2*z,v2=st[i+1]+a2*st[i]+a3*z;
        st[i]=2*v1-st[i];st[i+1]=2*v2-st[i+1];return 1.35*k*v1+.20*v2;
    }
public:
    void prepare(double rate){
        sr=std::max(1000.,rate);smooth=1-std::exp(-1/(.008*sr));
        airEnv=1-std::exp(-1/(sr*.012));airHp=1-std::exp(-2*fxPi*700/sr);
        flDamp=1-std::exp(-2*fxPi*std::min(6500.,sr*.4)/sr);
        seed=0x6d2b79f5;reset(0,50);
    }
    void configure(int t,double p){t=std::clamp(t,0,fxCount);if(t!=type)reset(t,p);}
    int selected()const{return type;}
    Stereo process(Stereo x,double target,double param){
        if(!type)return x;
        st[1]+=(target-st[1])*smooth;
        double d=std::clamp(st[1],0.,1.);
        if(d<1e-6&&target==0){st[1]=0;d=0;}
        st[2]+=(param-st[2])*smooth;
        double c=fxCharacter(type,st[2]);Stereo y=x;
        switch(type){
            case 1:{
                double ph=phase(c),dl=sr*(.016+.003*std::sin(2*fxPi*ph)),dr=sr*(.021+.003*std::sin(2*fxPi*ph+fxPi*.5));
                double wl=read(0,dl),wr=read(1,dr);
                buf[pos]=x.l;buf[size+pos]=x.r;
                y={x.l*(1-.28*d)+.40*d*wl,x.r*(1-.28*d)+.40*d*wr};break;
            }
            case 2:{
                double a=1-std::exp(-2*fxPi*std::min(c,sr*.42)/sr);
                st[5]+=a*(x.l-st[5]);st[6]+=a*(x.r-st[6]);
                double l=sat(3*(x.l-st[5])+.15)-sat(.15),r=sat(3*(x.r-st[6])+.15)-sat(.15);
                st[7]+=a*(l-st[7]);st[8]+=a*(r-st[8]);
                y={x.l+.23*d*(l-st[7]),x.r+.23*d*(r-st[8])};break;
            }
            case 3:{
                double g=std::sqrt(c);
                y={x.l+d*(sat(x.l*c)/g-x.l),x.r+d*(sat(x.r*c)/g-x.r)};break;
            }
            case 4:{
                st[9]+=(std::max(std::abs(x.l),std::abs(x.r))-st[9])*airEnv;
                double a=1-std::exp(-2*fxPi*std::min(c,sr*.42)/sr);
                st[10]+=a*(noise()-st[10]);st[11]+=airHp*(st[10]-st[11]);
                double q=.55*d*std::min(1.,st[9]*2.2)*(st[10]-st[11]);
                y={x.l+q,x.r+q};break;
            }
            case 5:{
                double ph=phase(c);
                auto coeff=[&](double offset){double f=std::min(sr*.4,220*std::pow(12.,.5+.5*std::sin(2*fxPi*ph+offset)));double g=std::tan(fxPi*f/sr);return (1-g)/(1+g);};
                double al=coeff(0),ar=coeff(fxPi*.5),wl=x.l,wr=x.r;
                for(int j=0;j<4;j++){double q=-al*wl+st[12+j];st[12+j]=wl+al*q;wl=q;q=-ar*wr+st[16+j];st[16+j]=wr+ar*q;wr=q;}
                y={x.l+.5*d*(wl-x.l),x.r+.5*d*(wr-x.r)};break;
            }
            case 6:{
                double q=1-d*(.5-.5*std::cos(2*fxPi*phase(c)));
                y={x.l*q,x.r*q};break;
            }
            case 7:{
                double f=std::min(sr*.42,280*std::pow(9.,d)),g=std::tan(fxPi*f/sr),k=1/std::max(1.,c);
                double l=wah(x.l,g,k,20),r=wah(x.r,g,k,22);
                y={x.l+.85*d*(l-x.l),x.r+.85*d*(r-x.r)};break;
            }
            case 9:{
                double g=std::tan(fxPi*std::min(c,sr*.4)/sr),k=1.1;
                double a=1-std::exp(-2*fxPi*std::min(2.2*c,sr*.42)/sr);
                st[28]+=a*(x.l-st[28]);st[29]+=a*(x.r-st[29]);
                double l=.28*st[28]+.72*wah(x.l,g,k,20),r=.28*st[29]+.72*wah(x.r,g,k,22);
                y={x.l+d*(l-x.l),x.r+d*(r-x.r)};break;
            }
            case 10:{
                double ph=phase(c),w=.5-.5*std::cos(2*fxPi*ph+.35*std::sin(2*fxPi*st[5]));
                st[5]+=2.7/sr;st[5]-=std::floor(st[5]);
                double a=1-std::exp(-2*fxPi*std::min(1800.,sr*.42)/sr);
                st[6]+=a*(x.l-st[6]);st[7]+=a*(x.r-st[7]);
                double n=.07*d*w*noise();
                y={x.l*(1-.65*d*w)+.22*d*w*(st[6]-x.l)+n*std::abs(x.l),x.r*(1-.65*d*w)+.22*d*w*(st[7]-x.r)+n*std::abs(x.r)};break;
            }
            case 8:{
                double ph=phase(c),dl=sr*(.0028+.0023*std::sin(2*fxPi*ph)),dr=sr*(.0028+.0023*std::sin(2*fxPi*ph+fxPi*.5));
                double wl=read(0,dl),wr=read(1,dr);
                st[24]+=flDamp*(wl-st[24]);st[25]+=flDamp*(wr-st[25]);
                buf[pos]=x.l+.62*d*sat(st[24]);buf[size+pos]=x.r+.62*d*sat(st[25]);
                y={x.l+.48*d*(wl-x.l),x.r+.48*d*(wr-x.r)};break;
            }
            case 11:{
                // Aye-Aye formant morph; three parallel band-pass filters per channel.
                double m=std::clamp((d-.12)/.88,0.,1.),mix=.94*std::min(1.,3.5*d);
                double freq[]={850*std::pow(320./850,m),1200*std::pow(2250./1200,m),2850+250*m};
                const double bw[]={145,200,290},gain[]={1.15,1.,.55};
                double l=0,r=0;
                for(int j=0;j<3;j++){
                    double f=std::min(freq[j],sr*.40),k=std::clamp(bw[j]/(f*c),.06,1.5),g=std::tan(fxPi*f/sr);
                    auto band=[&](double v,int i){double a1=1/(1+g*(g+k)),a2=g*a1,a3=g*a2,z=v-st[i+1];
                        double v1=a1*st[i]+a2*z,v2=st[i+1]+a2*st[i]+a3*z;
                        st[i]=2*v1-st[i];st[i+1]=2*v2-st[i+1];return k*v1;};
                    l+=gain[j]*band(x.l,30+4*j);r+=gain[j]*band(x.r,32+4*j);
                }
                y={x.l+mix*(l-x.l),x.r+mix*(r-x.r)};break;
            }
            case 12:{
                // Tape wear: slow wow, faster flutter, softened highs, saturation and gated hiss.
                double wear=d*(.20+.80*c);
                phase(.61);st[5]+=5.7/sr;st[5]-=std::floor(st[5]);st[6]+=.23/sr;st[6]-=std::floor(st[6]);
                double del=sr*(.0022+wear*(.00072*std::sin(2*fxPi*st[4])+.00012*std::sin(2*fxPi*st[5]+.4*std::sin(2*fxPi*st[6]))));
                double wl=read(0,del),wr=read(1,del);buf[pos]=x.l;buf[size+pos]=x.r;
                double a=1-std::exp(-2*fxPi*std::min(sr*.42,14000*std::pow(.25,wear))/sr);
                double h=1-std::exp(-2*fxPi*(18+105*wear)/sr);
                st[12]+=a*(wl-st[12]);st[13]+=a*(st[12]-st[13]);st[14]+=a*(wr-st[14]);st[15]+=a*(st[14]-st[15]);
                st[16]+=h*(st[13]-st[16]);st[17]+=h*(st[15]-st[17]);
                double drive=1+1.6*wear,div=1+.65*(drive-1);
                wl=sat(drive*(st[13]-st[16]))/div;wr=sat(drive*(st[15]-st[17]))/div;
                st[9]+=airEnv*(std::max(std::abs(wl),std::abs(wr))-st[9]);double nz=noise();st[10]+=airHp*(nz-st[10]);
                double hiss=.012*wear*std::min(1.,st[9]*2)*(nz-st[10]),mix=std::min(1.,5*d);
                y={x.l+mix*(wl+hiss-x.l),x.r+mix*(wr+hiss-x.r)};break;
            }
        }
        pos=(pos+1)&mask;
        return y;
    }
};
}
