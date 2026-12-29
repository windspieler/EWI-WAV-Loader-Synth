#pragma once
#include "Effects.h"
namespace ewi {
// Stereo 8-line feedback-delay hall (from JSFX master reverb); fixed 2.8 s decay.
// Allocations happen at construction; no allocation during audio processing.
class MasterReverb {
    static constexpr int size=16384, mask=size-1, apSize=4096, apMask=apSize-1;
    std::vector<double> buf=std::vector<double>(8*size,0.), ap=std::vector<double>(4*apSize,0.);
    std::array<int,8> lengths{};
    std::array<int,4> apLengths{};
    std::array<double,8> gain{},low{};
    int pos=0,apPos=0;
    double level=0,damp=0,smooth=0;
    bool active=false,dirty=false;
    void clear(){
        std::fill(buf.begin(),buf.end(),0.);std::fill(ap.begin(),ap.end(),0.);
        low={};pos=apPos=0;dirty=false;
    }
    double diffuse(int i,double x){
        auto base=i*apSize;double z=ap[base+((apPos-apLengths[i]+apSize)&apMask)],y=z-.64*x;
        ap[base+apPos]=x+.64*y;return y;
    }
public:
    void prepare(double sr){
        sr=std::max(sr,1000.);
        constexpr double seconds[]={.0297,.0371,.0411,.0533,.0593,.0677,.0719,.0797}, apSeconds[]={.0053,.0117,.0071,.0131};
        for(int i=0;i<8;i++){lengths[i]=std::clamp(int(sr*seconds[i]),1,size-2);gain[i]=std::exp(-6.907755*lengths[i]/(sr*2.8));}
        for(int i=0;i<4;i++)apLengths[i]=std::clamp(int(sr*apSeconds[i]),1,apSize-2);
        damp=1-std::exp(-2*fxPi*std::min(5600.,sr*.4)/sr);smooth=1-std::exp(-1/(.015*sr));
        clear();level=0;active=false;
    }
    Stereo process(Stereo x,double target){
        target=std::clamp(target,0.,1.);level+=(target-level)*smooth;
        if(target==0&&level<1e-5){level=0;if(active){dirty=true;active=false;}return x;}
        if(dirty)clear();
        active=true;
        double send=target>0?.18:0,il=diffuse(1,diffuse(0,send*x.l)),ir=diffuse(3,diffuse(2,send*x.r));
        apPos=(apPos+1)&apMask;
        std::array<double,8> r{},f{};
        for(int i=0;i<8;i++){r[i]=buf[i*size+((pos-lengths[i]+size)&mask)];low[i]+=damp*(r[i]-low[i]);f[i]=gain[i]*low[i];}
        for(int stride=1;stride<8;stride*=2)for(int j=0;j<8;j+=2*stride)for(int k=0;k<stride;k++){auto a=f[j+k],b=f[j+k+stride];f[j+k]=a+b;f[j+k+stride]=a-b;}
        const double inject[]={il,ir,-il,ir,il,-ir,il,ir};
        for(int i=0;i<8;i++)buf[i*size+pos]=inject[i]+.353553390593*f[i];
        pos=(pos+1)&mask;
        double wl=r[0]+r[1]-r[2]+r[3]-r[4]+r[5]-r[6]-r[7];
        double wr=r[0]-r[1]+r[2]+r[3]+r[4]-r[5]-r[6]-r[7];
        return {x.l*(1-.32*level)+.36*level*wl,x.r*(1-.32*level)+.36*level*wr};
    }
};
}
