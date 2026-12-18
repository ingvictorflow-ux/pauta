#pragma once
#include "Common.h"
#include "DragonParams.h"
#include "DragonEngine.h"
#include "DragonFx.h"

class DragonProcessor : public juce::AudioProcessor
{
public:
    DragonProcessor();
    ~DragonProcessor() override;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using AudioProcessor::processBlock;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "Dragon"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 6.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    // ---- Presets
    static const juce::StringArray& getPresetNames();
    void applyPreset (int index);
    int getCurrentPreset() const { return currentPreset.load(); }

    // ---- Samples opcionales
    void loadSampleFolder (const juce::File& folder);
    void clearSamples();
    juce::String getSampleInfo() const;

    juce::AudioProcessorValueTreeState apvts;
    juce::MidiKeyboardState keyboardState;

    std::atomic<float> peakL { 0.f }, peakR { 0.f }, cpuLoad { 0.f };
    std::atomic<int> voiceCount { 0 };

private:
    EngineParams readEngineParams() const;
    DragonFx::Params readFxParams() const;
    void loadSampleFolderBlocking (const juce::File& folder);
    void publishBank (std::shared_ptr<const SampleBank> bank, const juce::String& info);

    DragonEngine engine;
    DragonFx fx;
    double currentSampleRate = 44100.0;

    std::atomic<int> currentPreset { 0 };

    juce::SpinLock bankLock;
    std::shared_ptr<const SampleBank> pendingBank;
    std::atomic<bool> bankChanged { false };

    mutable juce::CriticalSection infoLock;
    juce::String sampleInfo { "Built-in strings engine" };
    juce::String samplePath;

    juce::ThreadPool loadPool { 1 };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (DragonProcessor)
};
