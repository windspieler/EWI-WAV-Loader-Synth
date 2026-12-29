#pragma once
#include "Effects.h"
namespace ewi {
inline constexpr const char* factoryNames[]={"Init","Classic Lead","Sync Lead","Soft Flute","Breathy Flute","Vowel Sweep","Comb Sweep","Fat Brass","Reed Solo","Clarinet","Oboe Nasal","Sub Bass","Synth Bass","Pluck Lead","Morph Dream"};
inline constexpr int factoryCount=15, userPresetCount=256, totalPresets=factoryCount+userPresetCount;
inline bool presetSkip(int k){return k==14||k==15||k==22||k==33||k==53||k==57;}
inline bool factorySkip(int k){return presetSkip(k)||k==54||k==58||k==61||k==62;}
// v0.2 used 20 factory indices. Old factory sounds removed from the list remain playable as custom states.
inline int migratePresetIndex(int i){
    constexpr int map[]={0,1,2,3,4,5,-1,6,-1,-1,7,-1,8,9,10,11,12,13,-1,14};
    return i<0?-1:i<20?map[i]:i<52?i-5:0;
}
inline void migrateLegacyWah(Values& v){
    if(v[12]>=9.5){v[12]=3;v[10]=3500;v[63]=7;v[55]=72;v[56]=50;}
}
inline Values factory(int i){auto v=defaults();switch(i){
case 1: v[4]=7;v[7]=30;v[41]=20;v[36]=2.5;v[38]=350;v[39]=25;v[13]=2.5;v[19]=60;break;
case 2: v[42]=1;v[43]=14;v[6]=5;v[5]=100;v[10]=1800;v[11]=25;v[41]=15;v[36]=1.5;v[13]=1.5;v[7]=0;break;
case 3: v[1]=3;v[3]=2;v[5]=20;v[7]=0;v[25]=10;v[12]=3;v[10]=3500;v[11]=10;v[13]=1.2;v[36]=0;v[41]=0;v[26]=25;v[17]=25;v[18]=160;v[20]=25;v[23]=0;break;
case 4: v[1]=2;v[3]=3;v[5]=15;v[7]=0;v[25]=22;v[31]=25;v[12]=3;v[10]=2800;v[11]=8;v[13]=1.5;v[36]=0;v[41]=0;v[26]=30;v[17]=30;v[18]=200;v[20]=20;v[23]=0;break;
case 5: v[3]=4;v[12]=9;v[49]=3;v[11]=55;v[5]=40;v[7]=20;v[13]=0;v[36]=0;v[41]=15;break;

case 6: v[5]=40;v[12]=8;v[10]=400;v[11]=70;v[13]=1.5;v[36]=0;v[41]=10;break;


case 7: v[1]=4;v[4]=12;v[5]=60;v[7]=20;v[10]=500;v[13]=3;v[36]=3;v[37]=20;v[38]=400;v[39]=60;v[26]=70;v[41]=20;break;

case 8: v[1]=5;v[3]=2;v[44]=1;v[46]=70;v[12]=1;v[10]=1500;v[11]=25;v[13]=1.5;v[36]=1;v[41]=10;v[26]=55;v[17]=8;break;
case 9: v[1]=1;v[2]=30;v[3]=2;v[5]=35;v[7]=10;v[12]=3;v[10]=2500;v[11]=15;v[13]=1.5;v[36]=0.5;v[41]=5;v[26]=45;v[17]=10;break;
case 10: v[1]=1;v[2]=20;v[5]=40;v[7]=0;v[12]=2;v[10]=1500;v[11]=45;v[13]=2;v[36]=1.5;v[37]=5;v[38]=250;v[39]=35;v[26]=50;v[41]=10;break;
case 11: v[1]=3;v[6]=-12;v[5]=60;v[7]=60;v[9]=-1;v[10]=300;v[11]=30;v[13]=1;v[36]=1.5;v[41]=15;v[52]=20;v[17]=2;break;
case 12: v[3]=1;v[2]=40;v[6]=-12;v[5]=60;v[7]=40;v[10]=500;v[11]=40;v[13]=1;v[36]=3;v[38]=200;v[39]=10;v[41]=25;v[9]=-1;v[17]=2;v[18]=100;v[52]=25;break;
case 13: v[17]=1;v[18]=90;v[36]=4;v[37]=1;v[38]=150;v[39]=0;v[40]=100;v[10]=700;v[11]=35;v[26]=80;v[28]=50;v[41]=15;v[13]=1;break;

case 14: v[1]=3;v[3]=4;v[44]=1;v[46]=80;v[47]=20;v[12]=1;v[10]=1200;v[11]=20;v[13]=1;v[36]=1;v[17]=15;v[18]=300;v[41]=10;v[7]=10;break;
}return v;}
// The latest JSFX randomizer: no separate interval or sub-octave; volume returns to center.
template<class Random,class Loaded> void randomSound(Values& v,Random&& r,Loaded&& loaded){
    auto rnd=[&](double a,double b){return a+r()*(b-a);};
    auto rndl=[&](double a,double b){return std::exp(std::log(a)+r()*(std::log(b)-std::log(a)));};
    auto rw=[&](){int w=int(r()*21);if(w==6||((w==7||w==8)&&!loaded(w-7)))w=int(r()*6);return w;};
    int w1=rw(),w2=rw();bool mo=r()<.3,sy=r()<.25;if(mo&&w1==w2)w2=w1==4?0:4;
    v[24]=definition(24)->initial;
    v[1]=w1;v[3]=w2;v[2]=rnd(30,70);v[4]=rnd(0,7);v[5]=rnd(35,80);
    v[6]=0;v[7]=0;v[8]=rnd(6,24);v[25]=rnd(0,7);v[42]=sy;v[43]=rnd(4,16);
    v[44]=mo;v[45]=rnd(0,30);v[46]=rnd(30,80);v[47]=rnd(0,30);
    double t=r();int f=t<.38?0:t<.52?1:t<.62?2:t<.76?3:t<.88?8:9;v[12]=f;
    v[10]=f==8?rndl(250,900):f==9?rndl(600,1100):rndl(400,3500);
    v[11]=f==8?rnd(30,65):f==9?rnd(20,50):rnd(8,55);v[13]=rnd(1.2,3.8);v[41]=rnd(0,40);v[48]=rnd(0,4);v[49]=rnd(-2,2);
    v[36]=rnd(0,3.5);v[37]=rnd(1,30);v[38]=rnd(80,700);v[39]=rnd(10,70);v[40]=rnd(60,400);v[17]=rnd(1,25);v[18]=rnd(60,350);
    v[26]=rnd(30,80);v[28]=rnd(40,120);v[29]=rnd(1,3);v[30]=0;v[31]=rnd(0,12);v[20]=rnd(10,35);v[21]=rnd(4.5,6.5);v[51]=rnd(0,6);v[52]=rnd(0,50);
    randomFx(v,r);
}
}
