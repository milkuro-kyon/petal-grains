#pragma once

#include <juce_audio_utils/juce_audio_utils.h>
#include <juce_dsp/juce_dsp.h>
#include <array>
#include <atomic>
#include <mutex>

//==============================================================================
/** Petal Grains - a granular sampler.

    Load a WAV (or AIFF/FLAC/MP3) file and it is played back as a cloud of
    short grains. Grain position, pitch, length and pan are randomised, with
    the amount of randomisation controlled per-parameter. Grain pitch can be
    quantised to a chosen key / scale so random pitches always land on notes
    that belong to the key.
*/
class PetalGrainsProcessor final : public juce::AudioProcessor,
                                   public juce::ChangeBroadcaster
{
public:
    PetalGrainsProcessor();
    ~PetalGrainsProcessor() override;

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
    double getTailLengthSeconds() const override { return 2.0; }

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

    /** Down-sampled min/max peaks for the waveform display (message thread). */
    void getWaveformPeaks (std::vector<float>& peaks, int numPeaks) const;

    /** Recent grain start positions (0..1) for the GUI. */
    std::vector<float> getRecentGrainPositions() const;

    juce::AudioProcessorValueTreeState apvts;

    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

    // Scale definitions shared with the editor.
    static const juce::StringArray& getScaleNames();
    static const juce::StringArray& getKeyNames();

private:
    struct Grain
    {
        bool   active = false;
        double position = 0.0;     // in source samples
        double increment = 1.0;    // source samples per output sample (signed)
        int    length = 0;         // in output samples
        int    age = 0;
        float  gainL = 0.0f;
        float  gainR = 0.0f;
        int    sampleIndex = 0;
    };

    void spawnGrain (float midiTransposeSemitones, float velocity);
    float quantisePitch (float semitoneShift) const;
    float readSample (int sampleIndex, int channel, double position) const;

    // Sample pool (Vine-style: each grain picks a random sample from the
    // pool). Guarded by sampleMutex; the audio thread only try-locks.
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

    static constexpr int maxGrains = 160;
    std::array<Grain, maxGrains> grains;
    double samplesUntilNextGrain = 0.0;
    juce::Random random;

    // Held MIDI notes: note number -> velocity. Empty = use the Play switch.
    std::array<float, 128> heldNotes {};
    int numHeldNotes = 0;

    juce::dsp::Reverb reverb;
    juce::dsp::Reverb::Parameters reverbParams;

    // Ring buffer of recent grain positions for display.
    static constexpr int numRecentPositions = 64;
    std::array<std::atomic<float>, numRecentPositions> recentPositions;
    std::atomic<int> recentPositionIndex { 0 };

    double currentSampleRate = 44100.0;
    double tailSamplesRemaining = 0.0;
    float lastTranspose = 0.0f;
    float lastVelocity = 0.9f;
    float envelopeGain = 0.0f;
    std::atomic<float> sproutReverbOffset { 0.0f };
    std::atomic<float> sproutPanScale { 1.0f };
    int phraseDegree = 0;      // random-walk position in the scale (Auto Phrase)
    int phraseOctave = 0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PetalGrainsProcessor)
};
