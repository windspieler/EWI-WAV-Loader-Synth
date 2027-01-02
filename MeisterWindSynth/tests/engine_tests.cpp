#include "Engine.h"
#include <iostream>
#include <limits>
#include <cstdlib>
#include <string>

void require(bool ok,const std::string& msg){
    if(!ok){std::cerr<<"FAIL: "<<msg<<"\n";std::exit(1);}
}
template<class E> double rms(E& e,int count){
    double sum=0;
    for(int i=0;i<count;++i){
        double x=e.render();
        require(std::isfinite(x)&&std::abs(x)<=.951,"finite and bounded samples");
        sum+=x*x;
    }
    return std::sqrt(sum/count);
}
template<class E> double spectral(E& e,double freq,int n,double sr){
    double re=0.,im=0.;
    for(int i=0;i<n;++i){
        const double x=e.render(),a=2*aero::pi*freq*i/sr;
        re+=x*std::cos(a);im+=x*std::sin(a);
    }
    return std::hypot(re,im)*2./n;
}
template<class E> void basic(double rate,const std::string& name){
    E e;e.prepare(rate);
    require(rms(e,256)<1e-10,name+" initial silence");
    e.noteOn(1,69,100);
    require(rms(e,int(rate*.1))<1e-8,name+" no CC2 = no note");
    e.control(1,2,35);rms(e,int(rate*.4));
    auto quiet=rms(e,int(rate*.1));
    e.control(1,2,112);rms(e,int(rate*.4));
    auto loud=rms(e,int(rate*.1));
    require(quiet>1e-5&&loud>quiet*1.35,name+" breath dynamics");
    e.noteOn(1,72,100);require(e.note()==72,name+" last-note priority");
    e.noteOff(1,72);require(e.note()==69,name+" held note fallback");
    e.control(1,2,0);rms(e,int(rate*1.6));
    require(rms(e,2048)<1e-5,name+" breath-zero silence with note held");
    e.control(1,2,110);rms(e,int(rate*.3));e.noteOff(1,69);rms(e,int(rate*1.6));
    require(e.note()==-1&&rms(e,2048)<1e-5,name+" note-off release");
    e.control(1,2,110);e.noteOn(1,69,100);rms(e,2048);e.control(1,123,0);
    require(e.note()==-1&&rms(e,2048)<1e-8,name+" MIDI all-notes-off");
    e.p.breathMode=4;e.p.channel=2;e.prepare(rate);e.noteOn(1,69,100);
    require(rms(e,2048)<1e-8,name+" MIDI channel filter");
    e.noteOn(2,69,90);rms(e,int(rate*.6));require(rms(e,2048)>.005,name+" velocity mode");
    e.p.channel=0;e.p.breathMode=2;e.p.breathCc=21;e.prepare(rate);
    e.control(1,2,127);e.noteOn(1,69,100);require(rms(e,2048)<1e-8,name+" custom breath ignores CC2");
    e.control(1,21,100);rms(e,int(rate*.4));require(rms(e,2048)>.005,name+" custom breath CC21");
    e.p.breathMode=3;e.prepare(rate);e.aftertouch(1,100);e.noteOn(1,69,100);rms(e,int(rate*.4));
    require(rms(e,2048)>.005,name+" channel pressure");
    // Tuning and pitch bend: measure the fundamental before/after +2 semitones.
    e.p.breathMode=0;e.p.lipMode=0;e.p.lipRange=2.;e.prepare(rate);
    e.control(1,2,100);e.noteOn(1,69,100);rms(e,int(rate*.6));
    double base=spectral(e,440.,int(rate*.25),rate);
    require(base>.003,name+" MIDI A4 fundamental");
    e.bend(1,16383);rms(e,int(rate*.6));
    double up=spectral(e,440.*std::exp2(2./12.),int(rate*.25),rate);
    require(up>.003,name+" pitch bend +2 st");
    std::cout<<name<<" @ "<<rate<<": quiet RMS "<<quiet<<", loud RMS "<<loud<<", pitch OK\n";
}
void testWindHarmonics(){
    aero::Engine e;e.p.mix=1.;e.p.wind={0.,1.,0.,0.};e.p.edge=0.;e.p.windGain=.35;
    e.p.timbre=0.;e.p.loudness=.2;e.prepare(48000);
    e.noteOn(1,57,100);e.control(1,2,35);rms(e,24000);
    auto weak=spectral(e,440.,12000,48000);
    e.control(1,2,85);rms(e,24000);
    auto strong=spectral(e,440.,12000,48000);
    require(weak>1e-5&&strong>weak*2.7,"quadratic wind overtone response");
    e.p.basicOn=0;e.p.mix=0.;rms(e,24000);
    require(rms(e,4096)<1e-5,"BOT mute with mix at BOT");
    e.p.mix=1.;rms(e,24000);require(rms(e,4096)>.005,"WOT independent of BOT switch");
    std::cout<<"AeroHarmonic W2: soft "<<weak<<", strong "<<strong<<"\n";
}
void stress(){
    aero::Engine a;a.p.resonance.fill(1.);a.p.level.fill(1.);a.p.wind.fill(1.);a.p.windGain=1.;a.p.edge=1.;a.p.loudness=1.;a.p.outputDb=0.;
    a.prepare(44100);a.control(1,2,127);
    for(int n=12;n<128;n+=4){a.noteOn(1,n,127);rms(a,1024);a.noteOff(1,n);}
    a.panic();
    std::cout<<"Extreme settings and low/high notes: finite and bounded\n";
}
int main(){
    for(double sr:{44100.,48000.,96000.}){basic<aero::Engine>(sr,"AeroHarmonic");}
    testWindHarmonics();stress();
    std::cout<<"All engine tests passed.\n";
}
