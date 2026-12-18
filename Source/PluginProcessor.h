#pragma once

#include <juce_audio_utils/juce_audio_utils.h>
#include <juce_dsp/juce_dsp.h>
#include <array>
#include <atomic>
#include <mutex>

//==============================================================================
/** Petal Sketch - a randomised sampler (no granular engine).

    Load several WAV (or AIFF/FLAC/MP3) files into a pool. Every MIDI note
    triggers a small stack of voices ("Bloom" layers); each layer picks a
    random sample from the pool, starts at a randomised point ("Mutate"),
    is panned at random ("Spread") and can be pitch-quantised to a chosen
    key / scale, so the same MIDI pattern sounds different every pass
    while staying in key. In the spirit of Dowfi's "Vine".
*/
class PetalSketchProcessor final : public juce::AudioProcessor,
                                   public juce::ChangeBroadcaster
{
public:
    PetalSketchProcessor();
    ~PetalSketchProcessor() override;

    //==========================================================================
    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    //==========================================================================
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 5.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    //==========================================================================
    /** Add an audio file to the sample pool. Message thread only. */
    bool loadFile (const juce::File& file);
    void clearSamples();
    int getNumSamplesInPool() const { return numSamplesInPool.load(); }
    juce::MidiKeyboardState keyboardState;
    juce::String getLoadedFileName() const { return loadedFileName; }
    bool hasSample() const { return sampleLoaded.load(); }

    /** Down-sampled peaks of the most recently added sample (message thread). */
    void getWaveformPeaks (std::vector<float>& peaks, int numPeaks) const;

    /** Recent voice start positions (0..1) for the GUI dots. */
    std::vector<float> getRecentTriggerPositions() const;

    juce::AudioProcessorValueTreeState apvts;

    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

    // Scale definitions shared with the editor.
    static const juce::StringArray& getScaleNames();
    static const juce::StringArray& getKeyNames();

private:
    struct Voice
    {
        bool   active = false;
        bool   releasing = false;
        bool   loop = false;
        bool   reverse = false;
        int    note = -1;
        int    sampleIndex = 0;
        double position = 0.0;     // in source samples
        double increment = 1.0;    // source samples per output sample (signed)
        float  gainL = 0.0f;
        float  gainR = 0.0f;
        float  velocity = 0.9f;
        float  envGain = 0.0f;     // attack ramp 0..1
        float  releaseGain = 1.0f; // release ramp 1..0
        float  colorAmount = 0.0f; // per-voice saturation (Sprout)
    };

    void noteOn (int note, float velocity);
    void noteOff (int note);
    float quantisePitch (float semitoneShift) const;
    float readSample (int sampleIndex, int channel, double position) const;

    // Sample pool: every layer of every note picks a random sample from
    // here. Guarded by sampleMutex; the audio thread only try-locks.
    struct PoolSample
    {
        juce::AudioBuffer<float> buffer;
        double sourceRate = 44100.0;
        juce::String name;
        juce::File file;
    };
    std::vector<PoolSample> samplePool;
    juce::String loadedFileName;
    std::atomic<int> numSamplesInPool { 0 };
    std::atomic<bool> sampleLoaded { false };
    mutable std::mutex sampleMutex;

    juce::AudioFormatManager formatManager;

    static constexpr int maxVoices = 64;
    std::array<Voice, maxVoices> voices;
    juce::Random random;

    juce::dsp::Reverb reverb;
    juce::dsp::Reverb::Parameters reverbParams;

    // Ring buffer of recent trigger start positions for display.
    static constexpr int numRecentPositions = 64;
    std::array<std::atomic<float>, numRecentPositions> recentPositions;
    std::atomic<int> recentPositionIndex { 0 };

    double currentSampleRate = 44100.0;
    std::atomic<float> sproutReverbOffset { 0.0f };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PetalSketchProcessor)
};
