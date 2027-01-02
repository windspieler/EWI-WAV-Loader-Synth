#pragma once
#include "Effects.h"
#include "MeisterWindPresets.h"
namespace ewi {
inline constexpr const char* factoryNames[]={"Init","Classic Lead","Sync Lead","Soft Flute","Vowel Sweep","Comb Sweep","Fat Brass","Reed Solo","Clarinet","Oboe Nasal","Sub Bass","Synth Bass","Pluck Lead","Morph Dream","Accordion Musette","Velvet Brass","Round Horn","Electric Buzz","Hollow Pipe","Metallic Edge","Wooden Oboe","Soft Reed","Warm Sax","Soft Square Lead","Human Voice","Talking Vowels","Glass Harmonics","Dark Baritone","Resonant Buzz","Vintage Strings","Plucked Mallet","Chamber Organ"};
inline constexpr int factoryCount=32, fixedPresetCount=factoryCount+meisterCount, userPresetCount=256, totalPresets=fixedPresetCount+userPresetCount;
inline bool presetSkip(int k){return k==14||k==15||k==22||k==33||k==53||k==57;}
inline bool factorySkip(int k){return presetSkip(k)||k==54||k==58||k==61||k==62;}
// v0.2 used 20 factory indices. Old factory sounds removed from the list remain playable as custom states.
inline int migratePresetIndex(int i){
    constexpr int map[]={0,1,2,3,4,5,-1,6,-1,-1,7,-1,8,9,10,11,12,13,-1,14};
    int old=i<0?-1:i<20?map[i]:i<52?i-5:0;
    return old<0?-1:old<4?old:old==4?-1:old<15?old-1:old-15+fixedPresetCount;
}
inline int migrateV4PresetIndex(int i){return i<0?-1:i<4?i:i==4?-1:i<15?i-1:i-15+fixedPresetCount;}
// v0.9.0 (schema 5) kept user slots after the 32 standard factories.
inline int migrateV5PresetIndex(int i){return i<factoryCount?i:i+meisterCount;}
inline void migrateLegacyWah(Values& v){
    if(v[12]>=9.5){v[12]=3;v[10]=3500;v[63]=7;v[55]=72;v[56]=50;}
}
inline Values factory(int i){auto v=defaults();switch(i){
case 1: v[4]=7;v[7]=30;v[41]=20;v[36]=2.5;v[38]=350;v[39]=25;v[13]=2.5;v[19]=60;break; // Classic Lead
case 2: v[42]=1;v[43]=14;v[6]=5;v[5]=100;v[10]=1800;v[11]=25;v[41]=15;v[36]=1.5;v[13]=1.5;v[7]=0;break; // Sync Lead
case 3: v[1]=3;v[3]=2;v[5]=20;v[7]=0;v[25]=10;v[12]=3;v[10]=3500;v[11]=10;v[13]=1.2;v[36]=0;v[41]=0;v[26]=25;v[17]=25;v[18]=160;v[20]=25;v[23]=0;break; // Soft Flute
case 4: v[3]=4;v[12]=9;v[49]=3;v[11]=55;v[5]=40;v[7]=20;v[13]=0;v[36]=0;v[41]=15;break; // Vowel Sweep
case 5: v[5]=40;v[12]=8;v[10]=400;v[11]=70;v[13]=1.5;v[36]=0;v[41]=10;break; // Comb Sweep
case 6: v[1]=4;v[4]=12;v[5]=60;v[7]=20;v[10]=500;v[13]=3;v[36]=3;v[37]=20;v[38]=400;v[39]=60;v[26]=70;v[41]=20;break; // Fat Brass
case 7: v[1]=5;v[3]=2;v[44]=1;v[46]=70;v[12]=1;v[10]=1500;v[11]=25;v[13]=1.5;v[36]=1;v[41]=10;v[26]=55;v[17]=8;break; // Reed Solo
case 8: v[1]=1;v[2]=30;v[3]=2;v[5]=35;v[7]=10;v[12]=3;v[10]=2500;v[11]=15;v[13]=1.5;v[36]=0.5;v[41]=5;v[26]=45;v[17]=10;break; // Clarinet
case 9: v[1]=1;v[2]=20;v[5]=40;v[7]=0;v[12]=2;v[10]=1500;v[11]=45;v[13]=2;v[36]=1.5;v[37]=5;v[38]=250;v[39]=35;v[26]=50;v[41]=10;break; // Oboe Nasal
case 10: v[1]=3;v[6]=-12;v[5]=60;v[7]=60;v[9]=-1;v[10]=300;v[11]=30;v[13]=1;v[36]=1.5;v[41]=15;v[52]=20;v[17]=2;break; // Sub Bass
case 11: v[3]=1;v[2]=40;v[6]=-12;v[5]=60;v[7]=40;v[10]=500;v[11]=40;v[13]=1;v[36]=3;v[38]=200;v[39]=10;v[41]=25;v[9]=-1;v[17]=2;v[18]=100;v[52]=25;break; // Synth Bass
case 12: v[17]=1;v[18]=90;v[36]=4;v[37]=1;v[38]=150;v[39]=0;v[40]=100;v[10]=700;v[11]=35;v[26]=80;v[28]=50;v[41]=15;v[13]=1;break; // Pluck Lead
case 13: v[1]=3;v[3]=4;v[44]=1;v[46]=80;v[47]=20;v[12]=1;v[10]=1200;v[11]=20;v[13]=1;v[36]=1;v[17]=15;v[18]=300;v[41]=10;v[7]=10;break; // Morph Dream
case 14: v[1]=9;v[3]=9;v[4]=11;v[5]=52;v[7]=0;v[12]=3;v[10]=2400;v[11]=8;v[13]=1.6;v[36]=0.7;v[17]=12;v[18]=170;v[41]=8;v[26]=28;v[51]=3;break; // Accordion Musette
case 15: v[1]=10;v[3]=18;v[5]=25;v[7]=0;v[12]=1;v[10]=620;v[11]=22;v[13]=3;v[36]=1.7;v[37]=35;v[38]=240;v[39]=45;v[41]=13;v[17]=9;v[26]=54;v[24]=-9;break; // Velvet Brass
case 16: v[1]=10;v[3]=12;v[5]=28;v[7]=12;v[12]=0;v[10]=460;v[11]=12;v[13]=2.2;v[36]=0.9;v[37]=70;v[17]=45;v[18]=280;v[26]=18;v[41]=5;break; // Round Horn
case 17: v[1]=11;v[3]=0;v[5]=35;v[4]=6;v[7]=0;v[12]=2;v[10]=1100;v[11]=35;v[13]=2.5;v[36]=1.3;v[41]=25;v[26]=62;v[19]=30;break; // Electric Buzz
case 18: v[1]=13;v[3]=3;v[5]=22;v[7]=0;v[12]=3;v[10]=2700;v[11]=15;v[13]=0.8;v[36]=0;v[25]=6;v[17]=16;v[18]=190;v[26]=20;v[41]=0;v[20]=14;break; // Hollow Pipe
case 19: v[1]=14;v[3]=18;v[5]=33;v[7]=0;v[12]=4;v[10]=1550;v[11]=26;v[13]=0.9;v[36]=0.7;v[37]=4;v[39]=20;v[41]=8;v[26]=50;v[17]=4;break; // Metallic Edge
case 20: v[1]=15;v[3]=16;v[5]=30;v[7]=0;v[12]=3;v[10]=1700;v[11]=25;v[13]=1.3;v[36]=0.4;v[41]=8;v[26]=55;v[28]=50;v[17]=5;v[52]=50;break; // Wooden Oboe
case 21: v[1]=16;v[3]=13;v[5]=35;v[7]=0;v[12]=1;v[10]=1450;v[11]=18;v[13]=1.6;v[36]=0.6;v[41]=6;v[26]=31;v[17]=11;v[18]=160;v[20]=18;break; // Soft Reed
case 22: v[1]=17;v[3]=10;v[5]=22;v[7]=0;v[12]=2;v[10]=950;v[11]=23;v[13]=2;v[36]=1.4;v[25]=5;v[41]=22;v[26]=62;v[28]=65;v[17]=8;v[18]=140;break; // Warm Sax
case 23: v[1]=18;v[3]=2;v[5]=35;v[7]=15;v[12]=0;v[10]=1100;v[11]=18;v[13]=1.8;v[36]=1;v[41]=8;v[26]=44;v[17]=8;v[19]=48;break; // Soft Square Lead
case 24: v[1]=19;v[3]=3;v[5]=15;v[7]=0;v[12]=3;v[10]=3000;v[11]=10;v[13]=0.7;v[36]=0;v[41]=0;v[17]=42;v[18]=380;v[26]=12;v[25]=3;v[20]=28;break; // Human Voice
case 25: v[1]=20;v[3]=19;v[44]=1;v[45]=12;v[46]=75;v[47]=10;v[7]=0;v[12]=9;v[10]=670;v[11]=32;v[13]=0.35;v[48]=0.8;v[49]=2.4;v[36]=0.1;v[41]=4;v[26]=25;v[17]=18;break; // Talking Vowels
case 26: v[1]=12;v[3]=14;v[44]=1;v[45]=5;v[46]=58;v[47]=20;v[7]=0;v[12]=4;v[10]=1550;v[11]=38;v[13]=0.45;v[36]=0.2;v[41]=0;v[17]=33;v[18]=420;v[26]=15;v[25]=2;break; // Glass Harmonics
case 27: v[1]=17;v[3]=16;v[5]=45;v[7]=22;v[9]=-1;v[12]=0;v[10]=530;v[11]=28;v[13]=2.1;v[36]=1;v[41]=16;v[26]=46;v[17]=14;v[18]=180;break; // Dark Baritone
case 28: v[1]=11;v[3]=13;v[5]=32;v[7]=0;v[12]=8;v[10]=470;v[11]=60;v[13]=0.8;v[36]=0.3;v[41]=8;v[26]=25;v[18]=220;v[52]=75;break; // Resonant Buzz
case 29: v[1]=18;v[3]=9;v[4]=12;v[5]=55;v[7]=0;v[12]=1;v[10]=950;v[11]=8;v[13]=1.8;v[36]=0.1;v[41]=5;v[26]=0;v[17]=90;v[18]=480;v[51]=7;v[20]=18;break; // Vintage Strings
case 30: v[1]=14;v[3]=2;v[5]=42;v[7]=0;v[12]=3;v[10]=750;v[11]=24;v[13]=1.2;v[36]=3.5;v[37]=1;v[38]=95;v[39]=0;v[40]=75;v[26]=65;v[28]=35;v[17]=2;v[18]=95;v[41]=4;break; // Plucked Mallet
case 31: v[1]=5;v[3]=19;v[5]=42;v[7]=0;v[12]=3;v[10]=2500;v[11]=5;v[13]=0.8;v[36]=0;v[41]=0;v[26]=0;v[17]=12;v[18]=150;v[20]=12;v[25]=0;break; // Chamber Organ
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
