#pragma once
#include <JuceHeader.h>
#include "Engine.h"
#include "BankFile.h"
#include <mutex>
#include <atomic>

class EwiProcessor final : public juce::AudioProcessor {
public:
    EwiProcessor();
    ~EwiProcessor() override = default;
    void prepareToPlay(double,int) override;
    void releaseResources() override { engine.allOff(); }
    void processBlock(juce::AudioBuffer<float>&,juce::MidiBuffer&) override;
    bool isBusesLayoutSupported(const BusesLayout&) const override;
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 5.0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return {}; }
    void changeProgramName(int,const juce::String&) override {}
    void getStateInformation(juce::MemoryBlock&) override;
    void setStateInformation(const void*,int) override;

    juce::AudioProcessorValueTreeState state;
    static juce::String id(int k){ return "p"+juce::String(k); }
    double get(int k) const;
    void set(int k,double value);
    juce::String loadWave(int slot,const juce::File&);
    void clearWave(int slot);
    juce::String waveName(int slot) const;
    bool waveLoaded(int slot) const;
    double preview(int type,double phase) const;
    void randomize();
    void loadBuiltIn(int slot,int index);
    juce::String presetName(int index) const;
    int currentPreset() const { return presetIndex.load(); }
    void selectPreset(int index);
    void stepPreset(int delta);
    juce::String storePreset(int slot);
    juce::String renamePreset(juce::String name);
    juce::String bankName(int bank) const;
    juce::String renameBank(int bank,juce::String name);
    juce::String exportBank(int bank,const juce::File&,bool includeWaves=false) const;
    juce::String refreshUserBanks();
    juce::String importBank(int bank,const juce::File&);
    void undoRandom();
    bool canUndo() const { return undoValid; }
    std::array<std::atomic<float>,2> fxInput{}; // actual live MIDI input per slot, 0..1
    std::atomic<float> level{0};
    std::array<std::atomic<float>,1024> scope{};
    std::atomic<int> scopePos{0};
private:
    static juce::AudioProcessorValueTreeState::ParameterLayout layout();
    ewi::Engine engine;
    std::array<std::atomic<float>*,ewi::parameterSlots> raw{};
    mutable std::mutex waveMutex;
    std::array<ewi::Wave,2> storedWaves{};
    std::array<juce::String,2> names{};
    bool changed=true;
    int scopeWrite=0;
    bool undoValid=false;
    ewi::Values undoValues{};
    juce::Random rng;
    struct UserPreset { juce::String name; ewi::Values values{}; bool used=false; };
    mutable std::mutex presetMutex;
    std::array<UserPreset,256> presets{};
    std::array<juce::String,8> bankNames{};
    std::atomic<int> presetIndex{0};
    std::atomic<bool> memoryNeedsMerge{true};
    ewi::BankFile snapshotBank(int,bool) const;
    juce::String saveMemoryBank(int);
    static juce::File memoryFile(int);
    int undoIndex=0;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(EwiProcessor)
};
