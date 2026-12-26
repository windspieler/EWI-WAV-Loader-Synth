#pragma once
#include <array>
#include <string_view>
namespace ewi {
struct Parameter { int id; const char* name; double min,max,step,initial; const char* choices; };
inline constexpr Parameter parameters[] = {
  {1, "Osc 1 Waveform", 0, 8, 1, 0, "Saw|Pulse|Triangle|Sine|Supersaw|Organ|Noise|User 1|User 2"},
  {2, "Pulse Width (%)", 5, 95, 1, 50, ""},
  {3, "Osc 2 Waveform", 0, 8, 1, 0, "Saw|Pulse|Triangle|Sine|Supersaw|Organ|Noise|User 1|User 2"},
  {4, "Osc 2 Detune (cent)", 0, 50, 0.1, 7, ""},
  {5, "Osc 2 Level (%)", 0, 100, 1, 50, ""},
  {6, "Osc 2 Interval (semitones)", -24, 24, 1, 0, ""},
  {7, "Sub Oscillator (%)", 0, 100, 1, 30, ""},
  {8, "Supersaw Spread (cent)", 0, 40, 0.5, 12, ""},
  {9, "Octave", -2, 2, 1, 0, ""},
  {10, "Filter Cutoff (Hz)", 80, 12000, 1, 800, ""},
  {11, "Filter Resonance (%)", 0, 100, 1, 35, ""},
  {12, "Filter Type", 0, 10, 1, 0, "Ladder 24 dB|Ladder 18 dB|Ladder 12 dB|Low Pass 12 dB|Band Pass|High Pass 12 dB|High Pass 24 dB|Notch|Comb|Formant (Vowel)|Wah"},
  {13, "Breath to Cutoff (octaves)", 0, 6, 0.1, 2.5, ""},
  {14, "Breath Source", 0, 3, 1, 1, "Off (gate only)|CC2 (Breath)|CC11 (Expression)|Aftertouch"},
  {16, "Breath Curve", 0.5, 3, 0.05, 1.5, ""},
  {17, "Attack (ms)", 1, 500, 1, 3, ""},
  {18, "Release (ms)", 5, 2000, 1, 120, ""},
  {19, "Glide (ms, legato)", 0, 500, 1, 0, ""},
  {20, "Vibrato Depth (cent)", 0, 100, 1, 20, ""},
  {21, "Vibrato Rate (Hz)", 1, 10, 0.1, 5.5, ""},
  {22, "Pitch Bend Range (semitones)", 1, 12, 1, 2, ""},
  {23, "Vibrato Control", 0, 1, 1, 1, "Always on|Bite only"},
  {24, "Output Volume (dB)", -24, 6, 0.1, -6, ""},
  {25, "Noise (%)", 0, 50, 0.5, 3, ""},
  {26, "Punch Amount (%)", 0, 100, 1, 60, ""},
  {27, "Punch Source", 0, 2, 1, 2, "Velocity|Breath|Velocity + Breath"},
  {28, "Punch Time (ms)", 10, 300, 1, 70, ""},
  {29, "Punch to Cutoff (octaves)", 0, 5, 0.1, 2, ""},
  {30, "Punch to Pitch (semitones)", 0, 3, 0.05, 0, ""},
  {31, "Punch to Noise (%)", 0, 50, 1, 10, ""},
  {32, "Punch on Legato", 0, 1, 1, 0, "Off|On"},
  {33, "Bite Source", 0, 2, 1, 0, "CC1 (Mod Wheel)|CC11|CC74"},
  {36, "Filter Env Amount (octaves)", -4, 6, 0.1, 2, ""},
  {37, "Filter Env Attack (ms)", 1, 2000, 1, 4, ""},
  {38, "Filter Env Decay (ms)", 5, 4000, 1, 350, ""},
  {39, "Filter Env Sustain (%)", 0, 100, 1, 25, ""},
  {40, "Filter Env Release (ms)", 5, 4000, 1, 200, ""},
  {41, "Drive (%)", 0, 100, 1, 15, ""},
  {42, "Hard Sync", 0, 1, 1, 0, "Off|On"},
  {43, "Sync Sweep by Breath (semitones)", 0, 24, 0.5, 12, ""},
  {44, "Osc Mix Mode", 0, 1, 1, 0, "Add (Level)|Morph"},
  {45, "Morph Position (%)", 0, 100, 1, 0, ""},
  {46, "Breath to Morph (%)", -100, 100, 1, 60, ""},
  {47, "Bite to Morph (%)", -100, 100, 1, 0, ""},
  {48, "Formant Vowel (A E I O U)", 0, 4, 0.01, 0, ""},
  {49, "Breath to Vowel (formant filter)", -4, 4, 0.1, 0, ""},
  {50, "Voice Mode", 0, 1, 1, 0, "Legato Mono|Legato Poly"},
  {51, "Analog Drift (cent)", 0, 20, 0.5, 3, ""},
  {52, "Filter Key Follow (%)", 0, 100, 1, 30, ""},
};
inline constexpr int parameterCount = sizeof(parameters)/sizeof(parameters[0]);
using Values = std::array<double,53>;
inline Values defaults() { Values v{}; for(auto p:parameters) v[p.id]=p.initial; return v; }
inline const Parameter* definition(int id) { for(auto& d:parameters) if(d.id==id) return &d; return nullptr; }
}
