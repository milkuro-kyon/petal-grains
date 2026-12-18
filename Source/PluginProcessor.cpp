#include "PluginProcessor.h"
#include "PluginEditor.h"

#include <cmath>

//==============================================================================
namespace
{
    // Semitone offsets from the root for each scale, in the same order as
    // PetalGrainsProcessor::getScaleNames(). An empty list means "no
    // quantisation" (chromatic).
    const std::vector<std::vector<int>>& scaleIntervals()
    {
        static const std::vector<std::vector<int>> scales =
        {
            { 0, 2, 4, 5, 7, 9, 11 },   // Major
            { 0, 2, 3, 5, 7, 8, 10 },   // Natural Minor
            { 0, 2, 4, 7, 9 },          // Major Pentatonic
            { 0, 3, 5, 7, 10 },         // Minor Pentatonic
            { 0, 2, 3, 5, 7, 9, 10 },   // Dorian
            { 0, 2, 4, 6, 7, 9, 11 },   // Lydian
            { 0, 2, 4, 5, 7, 9, 10 },   // Mixolydian
            { 0, 2, 3, 5, 7, 8, 11 },   // Harmonic Minor
            {}                          // Chromatic (off)
        };
        return scales;
    }

    float param (const juce::AudioProcessorValueTreeState& state, const char* id)
    {
        return state.getRawParameterValue (id)->load();
    }
}

//==============================================================================
const juce::StringArray& PetalGrainsProcessor::getScaleNames()
{
    static const juce::StringArray names {
        "Major", "Natural Minor", "Major Pentatonic", "Minor Pentatonic",
        "Dorian", "Lydian", "Mixolydian", "Harmonic Minor", "Chromatic (off)"
    };
    return names;
}

const juce::StringArray& PetalGrainsProcessor::getKeyNames()
{
    static const juce::StringArray names {
        "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"
    };
    return names;
}

//==============================================================================
juce::AudioProcessorValueTreeState::ParameterLayout
PetalGrainsProcessor::createParameterLayout()
{
    using namespace juce;
    AudioProcessorValueTreeState::ParameterLayout layout;

    layout.add (std::make_unique<AudioParameterBool>  ("play", "Drone (always play)", false));
    layout.add (std::make_unique<AudioParameterFloat> ("density", "Density (grains/sec)",
                    NormalisableRange<float> (0.5f, 80.0f, 0.1f, 0.35f), 8.0f));
    layout.add (std::make_unique<AudioParameterFloat> ("grainSize", "Grain Size (ms)",
                    NormalisableRange<float> (10.0f, 2000.0f, 1.0f, 0.35f), 380.0f));
    layout.add (std::make_unique<AudioParameterFloat> ("position", "Position",
                    NormalisableRange<float> (0.0f, 1.0f, 0.001f), 0.5f));
    layout.add (std::make_unique<AudioParameterFloat> ("posRandom", "Position Random",
                    NormalisableRange<float> (0.0f, 1.0f, 0.001f), 0.5f));
    layout.add (std::make_unique<AudioParameterFloat> ("pitch", "Pitch (semitones)",
                    NormalisableRange<float> (-12.0f, 12.0f, 0.01f), 0.0f));
    layout.add (std::make_unique<AudioParameterFloat> ("pitchRandom", "Pitch Random (semitones)",
                    NormalisableRange<float> (0.0f, 12.0f, 0.01f), 7.0f));
    layout.add (std::make_unique<AudioParameterFloat> ("sizeRandom", "Size Random",
                    NormalisableRange<float> (0.0f, 1.0f, 0.001f), 0.4f));
    layout.add (std::make_unique<AudioParameterFloat> ("panRandom", "Pan Random",
                    NormalisableRange<float> (0.0f, 1.0f, 0.001f), 0.85f));
    layout.add (std::make_unique<AudioParameterFloat> ("reverseProb", "Reverse Probability",
                    NormalisableRange<float> (0.0f, 1.0f, 0.001f), 0.15f));
    layout.add (std::make_unique<AudioParameterFloat> ("gain", "Output Gain (dB)",
                    NormalisableRange<float> (-24.0f, 6.0f, 0.1f), -6.0f));
    layout.add (std::make_unique<AudioParameterFloat> ("reverbMix", "Reverb Mix",
                    NormalisableRange<float> (0.0f, 1.0f, 0.001f), 0.45f));
    layout.add (std::make_unique<AudioParameterFloat> ("reverbSize", "Reverb Size",
                    NormalisableRange<float> (0.0f, 1.0f, 0.001f), 0.6f));

    layout.add (std::make_unique<AudioParameterFloat> ("attack", "Attack (s)",
                    NormalisableRange<float> (0.001f, 2.0f, 0.001f, 0.35f), 0.35f));
    layout.add (std::make_unique<AudioParameterFloat> ("tail", "Tail (s)",
                    NormalisableRange<float> (0.0f, 5.0f, 0.01f), 2.5f));
    layout.add (std::make_unique<AudioParameterFloat> ("color", "Color (saturation)",
                    NormalisableRange<float> (0.0f, 1.0f, 0.001f), 0.15f));
    layout.add (std::make_unique<AudioParameterBool>   ("sprout", "Sprout (random FX per note)", false));
    layout.add (std::make_unique<AudioParameterBool>   ("keepPitch", "Keep Original Pitch", false));
    layout.add (std::make_unique<AudioParameterBool>   ("phrase", "Auto Phrase (melodic random walk)", true));
    layout.add (std::make_unique<AudioParameterBool>   ("quantize", "Quantise to Key", true));
    layout.add (std::make_unique<AudioParameterChoice> ("rootKey", "Key (target)",
                    getKeyNames(), 0));
    layout.add (std::make_unique<AudioParameterChoice> ("sourceRoot", "Sample Root Note",
                    getKeyNames(), 0));
    layout.add (std::make_unique<AudioParameterChoice> ("scale", "Scale",
                    getScaleNames(), 2)); // Major Pentatonic by default

    return layout;
}

//==============================================================================
PetalGrainsProcessor::PetalGrainsProcessor()
    : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "Parameters", createParameterLayout())
{
    formatManager.registerBasicFormats();
    heldNotes.fill (0.0f);
    for (auto& p : recentPositions)
        p.store (-1.0f);
}

PetalGrainsProcessor::~PetalGrainsProcessor() = default;

//==============================================================================
bool PetalGrainsProcessor::loadFile (const juce::File& file)
{
    std::unique_ptr<juce::AudioFormatReader> reader (formatManager.createReaderFor (file));
    if (reader == nullptr)
        return false;

    const auto numSamples = (int) reader->lengthInSamples;
    if (numSamples <= 0)
        return false;

    PoolSample sample;
    sample.buffer.setSize ((int) reader->numChannels, numSamples);
    reader->read (&sample.buffer, 0, numSamples, 0, true, true);
    sample.sourceRate = reader->sampleRate;
    sample.name = file.getFileName();
    sample.file = file;

    {
        const std::lock_guard<std::mutex> lock (sampleMutex);
        samplePool.push_back (std::move (sample));
        juce::StringArray names;
        for (const auto& entry : samplePool)
            names.add (entry.name);
        loadedFileName = juce::String (samplePool.size()) + " sample(s): "
                       + names.joinIntoString (", ");
        numSamplesInPool.store ((int) samplePool.size());
    }
    sampleLoaded.store (true);
    sendChangeMessage();
    return true;
}

void PetalGrainsProcessor::clearSamples()
{
    {
        const std::lock_guard<std::mutex> lock (sampleMutex);
        samplePool.clear();
        loadedFileName.clear();
        numSamplesInPool.store (0);
        for (auto& grain : grains)
            grain.active = false;
    }
    sampleLoaded.store (false);
    sendChangeMessage();
}

void PetalGrainsProcessor::getWaveformPeaks (std::vector<float>& peaks, int numPeaks) const
{
    peaks.assign ((size_t) numPeaks, 0.0f);
    const std::lock_guard<std::mutex> lock (sampleMutex);
    if (samplePool.empty())
        return;
    const auto& sampleBuffer = samplePool.back().buffer;
    const auto length = sampleBuffer.getNumSamples();
    if (length == 0)
        return;

    const auto block = juce::jmax (1, length / numPeaks);
    for (int i = 0; i < numPeaks; ++i)
    {
        float peak = 0.0f;
        const int start = i * block;
        const int end = juce::jmin (length, start + block);
        for (int ch = 0; ch < sampleBuffer.getNumChannels(); ++ch)
        {
            const auto* data = sampleBuffer.getReadPointer (ch);
            for (int s = start; s < end; ++s)
                peak = juce::jmax (peak, std::abs (data[s]));
        }
        peaks[(size_t) i] = peak;
    }
}

std::vector<float> PetalGrainsProcessor::getRecentGrainPositions() const
{
    std::vector<float> result;
    for (const auto& p : recentPositions)
    {
        const float v = p.load();
        if (v >= 0.0f)
            result.push_back (v);
    }
    return result;
}

//==============================================================================
float PetalGrainsProcessor::quantisePitch (float semitoneShift) const
{
    if (param (apvts, "quantize") < 0.5f)
        return semitoneShift;

    const auto scaleIndex = (int) param (apvts, "scale");
    const auto& intervals = scaleIntervals()[(size_t) juce::jlimit (0, (int) scaleIntervals().size() - 1, scaleIndex)];
    if (intervals.empty())
        return semitoneShift;

    const int targetRoot = (int) param (apvts, "rootKey");
    const int sourceRoot = (int) param (apvts, "sourceRoot");

    // Pitch class the grain would land on, then snap it to the nearest note
    // of the target key/scale (searching a little over an octave each way).
    const float desired = (float) sourceRoot + semitoneShift;
    float best = desired;
    float bestDistance = 1.0e9f;

    for (int octave = -3; octave <= 3; ++octave)
        for (int interval : intervals)
        {
            const float candidate = (float) (targetRoot + interval + octave * 12);
            const float distance = std::abs (candidate - desired);
            if (distance < bestDistance)
            {
                bestDistance = distance;
                best = candidate;
            }
        }

    return best - (float) sourceRoot;
}

float PetalGrainsProcessor::readSample (int sampleIndex, int channel, double position) const
{
    if (sampleIndex < 0 || sampleIndex >= (int) samplePool.size())
        return 0.0f;
    const auto& sampleBuffer = samplePool[(size_t) sampleIndex].buffer;
    const int length = sampleBuffer.getNumSamples();
    if (length == 0)
        return 0.0f;

    // Wrap around the file so grains can run past either end.
    double wrapped = std::fmod (position, (double) length);
    if (wrapped < 0.0)
        wrapped += (double) length;

    const int index0 = (int) wrapped;
    const int index1 = (index0 + 1) % length;
    const float frac = (float) (wrapped - (double) index0);

    const int ch = juce::jmin (channel, sampleBuffer.getNumChannels() - 1);
    const auto* data = sampleBuffer.getReadPointer (ch);
    return data[index0] + frac * (data[index1] - data[index0]);
}

void PetalGrainsProcessor::spawnGrain (float midiTransposeSemitones, float velocity)
{
    Grain* slot = nullptr;
    for (auto& grain : grains)
        if (! grain.active) { slot = &grain; break; }
    if (slot == nullptr)
        return;

    if (samplePool.empty())
        return;
    const int sampleIndex = random.nextInt ((int) samplePool.size());
    const auto& poolSample = samplePool[(size_t) sampleIndex];
    const int length = poolSample.buffer.getNumSamples();
    if (length == 0)
        return;

    auto rand01 = [this] { return random.nextFloat(); };
    auto randBipolar = [this] { return random.nextFloat() * 2.0f - 1.0f; };

    // Position: centre + random spread over the file.
    const float centre = param (apvts, "position");
    const float spread = param (apvts, "posRandom");
    float posNorm = centre + randBipolar() * spread * 0.5f;
    posNorm -= std::floor (posNorm); // wrap into 0..1

    // Pitch: base + random, then quantised to the key.
    // Auto Phrase: a gentle random walk through the scale degrees, in the
    // spirit of phritz-style floating botanica phrases - mostly stepwise,
    // occasionally leaping an octave, so grains overlap into a melody.
    float phraseOffset = 0.0f;
    if (param (apvts, "phrase") > 0.5f)
    {
        const auto scaleIndex = (int) param (apvts, "scale");
        const auto& intervals = scaleIntervals()[(size_t) juce::jlimit (
            0, (int) scaleIntervals().size() - 1, scaleIndex)];
        if (! intervals.empty())
        {
            if (rand01() < 0.55f)
            {
                const int step = random.nextInt (5) - 2; // -2..+2 degrees
                phraseDegree += step;
                while (phraseDegree >= (int) intervals.size())
                { phraseDegree -= (int) intervals.size(); ++phraseOctave; }
                while (phraseDegree < 0)
                { phraseDegree += (int) intervals.size(); --phraseOctave; }
                phraseOctave = juce::jlimit (-1, 1, phraseOctave);
            }
            phraseOffset = (float) (intervals[(size_t) phraseDegree] + phraseOctave * 12);
        }
    }

    const float pitchRandom = param (apvts, "pitchRandom");
    float semitones = param (apvts, "pitch") + midiTransposeSemitones + phraseOffset
                    + randBipolar() * pitchRandom * (param (apvts, "phrase") > 0.5f ? 0.35f : 1.0f);
    if (param (apvts, "keepPitch") > 0.5f)
        semitones = 0.0f;
    else
        semitones = quantisePitch (semitones);
    const double ratio = std::pow (2.0, (double) semitones / 12.0);

    // Length: base size randomised by up to x2 / x0.5.
    const float sizeMs = param (apvts, "grainSize");
    const float sizeRandom = param (apvts, "sizeRandom");
    const double sizeFactor = std::pow (2.0, (double) (randBipolar() * sizeRandom));
    const int grainLength = juce::jmax (64,
        (int) (sizeMs * 0.001 * sizeFactor * currentSampleRate));

    // Pan: equal-power.
    const float pan = juce::jlimit (-1.0f, 1.0f,
                        randBipolar() * param (apvts, "panRandom") * sproutPanScale.load());
    const float panAngle = (pan + 1.0f) * juce::MathConstants<float>::pi * 0.25f;

    const bool reverse = rand01() < param (apvts, "reverseProb");

    slot->active = true;
    slot->position = (double) posNorm * (double) length;
    slot->sampleIndex = sampleIndex;
    slot->increment = ratio * (poolSample.sourceRate / currentSampleRate) * (reverse ? -1.0 : 1.0);
    slot->length = grainLength;
    slot->age = 0;
    // Normalise roughly by density so dense clouds don't clip.
    const float densityNorm = 1.0f / std::sqrt (juce::jmax (1.0f, param (apvts, "density") * 0.25f));
    slot->gainL = std::cos (panAngle) * velocity * densityNorm;
    slot->gainR = std::sin (panAngle) * velocity * densityNorm;

    const int idx = recentPositionIndex.fetch_add (1) % numRecentPositions;
    recentPositions[(size_t) idx].store (posNorm);
}

//==============================================================================
void PetalGrainsProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    currentSampleRate = sampleRate;
    for (auto& grain : grains)
        grain.active = false;
    samplesUntilNextGrain = 0.0;

    juce::dsp::ProcessSpec spec { sampleRate, (juce::uint32) samplesPerBlock, 2 };
    reverb.prepare (spec);
    reverb.reset();
}

void PetalGrainsProcessor::releaseResources() {}

bool PetalGrainsProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    return layouts.getMainOutputChannelSet() == juce::AudioChannelSet::stereo()
        || layouts.getMainOutputChannelSet() == juce::AudioChannelSet::mono();
}

void PetalGrainsProcessor::processBlock (juce::AudioBuffer<float>& buffer,
                                         juce::MidiBuffer& midiMessages)
{
    juce::ScopedNoDenormals noDenormals;
    buffer.clear();
    keyboardState.processNextMidiBuffer (midiMessages, 0, buffer.getNumSamples(), true);

    // Track held MIDI notes. While notes are held they drive the cloud
    // (transposed relative to middle C); otherwise the Play switch does.
    for (const auto metadata : midiMessages)
    {
        const auto msg = metadata.getMessage();
        if (msg.isNoteOn())
        {
            if (heldNotes[(size_t) msg.getNoteNumber()] == 0.0f)
                ++numHeldNotes;
            heldNotes[(size_t) msg.getNoteNumber()] = msg.getFloatVelocity();
            lastTranspose = (float) (msg.getNoteNumber() - 60);
            lastVelocity = msg.getFloatVelocity();
            if (param (apvts, "sprout") > 0.5f)
            {
                sproutReverbOffset.store ((random.nextFloat() * 2.0f - 1.0f) * 0.35f);
                sproutPanScale.store (0.3f + random.nextFloat() * 1.2f);
            }
            else
            {
                sproutReverbOffset.store (0.0f);
                sproutPanScale.store (1.0f);
            }
        }
        else if (msg.isNoteOff())
        {
            if (heldNotes[(size_t) msg.getNoteNumber()] != 0.0f)
                --numHeldNotes;
            heldNotes[(size_t) msg.getNoteNumber()] = 0.0f;
        }
        else if (msg.isAllNotesOff() || msg.isAllSoundOff())
        {
            heldNotes.fill (0.0f);
            numHeldNotes = 0;
        }
    }

    std::unique_lock<std::mutex> lock (sampleMutex, std::try_to_lock);
    if (! lock.owns_lock() || samplePool.empty())
        return;

    const int numSamples = buffer.getNumSamples();
    const bool playSwitch = param (apvts, "play") > 0.5f;
    const float density = juce::jmax (0.1f, param (apvts, "density"));
    const double samplesPerGrain = currentSampleRate / (double) density;

    auto* outL = buffer.getWritePointer (0);
    auto* outR = buffer.getNumChannels() > 1 ? buffer.getWritePointer (1) : outL;

    for (int i = 0; i < numSamples; ++i)
    {
        // Spawn grains on schedule. After the last note is released the
        // cloud keeps going for the Tail time, fading out.
        const bool active = playSwitch || numHeldNotes > 0;
        if (active)
            tailSamplesRemaining = (double) param (apvts, "tail") * currentSampleRate;
        const bool inTail = ! active && tailSamplesRemaining > 0.0;
        if (inTail)
            tailSamplesRemaining -= 1.0;

        if (active || inTail)
        {
            samplesUntilNextGrain -= 1.0;
            while (samplesUntilNextGrain <= 0.0)
            {
                samplesUntilNextGrain += samplesPerGrain;
                if (numHeldNotes > 0)
                {
                    // Pick a random held note for this grain.
                    int pick = random.nextInt (numHeldNotes);
                    for (int n = 0; n < 128; ++n)
                        if (heldNotes[(size_t) n] > 0.0f && pick-- == 0)
                        {
                            spawnGrain ((float) (n - 60), heldNotes[(size_t) n]);
                            break;
                        }
                }
                else if (inTail)
                {
                    const double tailTotal = juce::jmax (1.0,
                        (double) param (apvts, "tail") * currentSampleRate);
                    spawnGrain (lastTranspose,
                                lastVelocity * (float) (tailSamplesRemaining / tailTotal));
                }
                else
                {
                    spawnGrain (0.0f, 0.9f);
                }
            }
        }

        float left = 0.0f, right = 0.0f;
        for (auto& grain : grains)
        {
            if (! grain.active)
                continue;

            // Hann window over the grain's life.
            const float phase = (float) grain.age / (float) grain.length;
            const float window = 0.5f - 0.5f * std::cos (phase * juce::MathConstants<float>::twoPi);

            left  += readSample (grain.sampleIndex, 0, grain.position) * window * grain.gainL;
            right += readSample (grain.sampleIndex, 1, grain.position) * window * grain.gainR;

            grain.position += grain.increment;
            if (++grain.age >= grain.length)
                grain.active = false;
        }

        // Attack / release smoothing of the whole cloud.
        const float target = (active || inTail) ? 1.0f : 0.0f;
        const float timeConstant = target > envelopeGain
            ? param (apvts, "attack")
            : juce::jmax (0.05f, param (apvts, "tail") * 0.5f);
        const float coeff = 1.0f - std::exp (-1.0f / (timeConstant * (float) currentSampleRate));
        envelopeGain += coeff * (target - envelopeGain);

        outL[i] = left * envelopeGain;
        outR[i] = right * envelopeGain;
    }

    lock.unlock();

    // Output gain, colour (soft saturation) + reverb.
    buffer.applyGain (juce::Decibels::decibelsToGain (param (apvts, "gain")));

    const float color = param (apvts, "color");
    if (color > 0.001f)
    {
        const float drive = 1.0f + color * 5.0f;
        const float makeup = 1.0f / std::tanh (drive * 0.7f);
        for (int ch = 0; ch < buffer.getNumChannels(); ++ch)
        {
            auto* data = buffer.getWritePointer (ch);
            for (int i = 0; i < buffer.getNumSamples(); ++i)
                data[i] = std::tanh (data[i] * drive) * makeup * 0.7f;
        }
    }

    reverbParams.roomSize = param (apvts, "reverbSize");
    reverbParams.damping = 0.5f;
    const float mix = juce::jlimit (0.0f, 1.0f,
        param (apvts, "reverbMix") + sproutReverbOffset.load());
    reverbParams.wetLevel = mix * 0.6f;
    reverbParams.dryLevel = 1.0f - mix * 0.4f;
    reverbParams.width = 1.0f;
    reverbParams.freezeMode = 0.0f;
    reverb.setParameters (reverbParams);

    if (buffer.getNumChannels() >= 2)
    {
        juce::dsp::AudioBlock<float> block (buffer);
        juce::dsp::ProcessContextReplacing<float> context (block);
        reverb.process (context);
    }
}

//==============================================================================
juce::AudioProcessorEditor* PetalGrainsProcessor::createEditor()
{
    return new PetalGrainsEditor (*this);
}

void PetalGrainsProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    juce::StringArray paths;
    {
        const std::lock_guard<std::mutex> lock (sampleMutex);
        for (const auto& entry : samplePool)
            paths.add (entry.file.getFullPathName());
    }
    state.setProperty ("sampleFilePaths", paths.joinIntoString ("\n"), nullptr);
    if (auto xml = state.createXml())
        copyXmlToBinary (*xml, destData);
}

void PetalGrainsProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
    {
        auto state = juce::ValueTree::fromXml (*xml);
        if (state.isValid())
        {
            apvts.replaceState (state);
            clearSamples();
            const auto paths = juce::StringArray::fromLines (
                state.getProperty ("sampleFilePaths").toString());
            for (const auto& path : paths)
            {
                const juce::File file (path);
                if (file.existsAsFile())
                    loadFile (file);
            }
        }
    }
}

//==============================================================================
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new PetalGrainsProcessor();
}
