#pragma once
#include "PluginProcessor.h"

class EwiEditor final : public juce::AudioProcessorEditor {
public:
    explicit EwiEditor(EwiProcessor&);
    ~EwiEditor() override;
    void resized() override;
private:
    class Surface;
    std::unique_ptr<Surface> surface;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(EwiEditor)
};
