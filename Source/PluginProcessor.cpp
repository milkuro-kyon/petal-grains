#include "PluginProcessor.h"
#include "PluginEditor.h"

#include <cmath>

//==============================================================================
namespace
{
    // Semitone offsets from the root for each scale, in the same order as
    // PetalSketchProcessor::getScaleNames(). An empty list means "no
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
const juce::StringArray& PetalSketchProcessor::getScaleNames()
{
    static const juce::StringArray names {
        "Major", "Natural Minor", "Major Pentatonic", "Minor Pentatonic",
        "Dorian", "Lydian", "Mixolydian", "Harmonic Minor", "Chromatic (off)"
    };
    return names;
}

const juce::StringArray& PetalSketchProcessor::getKeyNames()
{
    static const juce::StringArray names {
        "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"
    };
    return names;
}

//==============================================================================
juce::AudioProcessorValueTreeState::ParameterLayout
PetalSketchProcessor::createParameterLayout()
{
    using namespace juce;
    AudioProcessorValueTreeState::ParameterLayout layout;

    // Vine-style simple set: randomise the combination, shape the sound.
    layout.add (std::make_unique<AudioParameterFloat> ("mutate", "Mutate (start random)",
                    NormalisableRange<float> (0.0f, 1.0f, 0.001f), 0.35f));
    layout.add (std::make_unique<AudioParameterInt>   ("bloom", "Bloom (layers per note)",
                    1, 4, 2));
    layout.add (std::make_unique<AudioParameterFloat> ("spread", "Spread (pan random)",
                    NormalisableRange<float> (0.0f, 1.0f, 0.001f), 0.7f));
    layout.add (std::make_unique<AudioParameterFloat> ("color", "Color (saturation)",
                    NormalisableRange<float> (0.0f, 1.0f, 0.001f), 0.15f));
    layout.add (std::make_unique<AudioParameterFloat> ("attack", "Attack (s)",
                    NormalisableRange<float> (0.001f, 2.0f, 0.001f, 0.35f), 0.01f));
    layout.add (std::make_unique<AudioParameterFloat> ("tail", "Tail (release + reverb, s)",
                    NormalisableRange<float> (0.05f, 5.0f, 0.01f, 0.4f), 1.2f));
    layout.add (std::make_unique<AudioParameterFloat> ("pitch", "Pitch (semitones)",
                    NormalisableRange<float> (-12.0f, 12.0f, 0.01f), 0.0f));
    layout.add (std::make_unique<AudioParameterFloat> ("pitchRandom", "Pitch Random (semitones)",
                    NormalisableRange<float> (0.0f, 12.0f, 0.01f), 0.0f));
    layout.add (std::make_unique<AudioParameterFloat> ("reverseProb", "Reverse Probability",
                    NormalisableRange<float> (0.0f, 1.0f, 0.001f), 0.0f));
    layout.add (std::make_unique<AudioParameterFloat> ("gain", "Output Gain (dB)",
                    NormalisableRange<float> (-24.0f, 6.0f, 0.1f), -6.0f));

    layout.add (std::make_unique<AudioParameterBool>   ("loop", "Loop while held", false));
    layout.add (std::make_unique<AudioParameterBool>   ("sprout", "Sprout (random FX per note)", false));
    layout.add (std::make_unique<AudioParameterBool>   ("keepPitch", "Keep Original Pitch", false));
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
PetalSketchProcessor::PetalSketchProcessor()
    : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "Parameters", createParameterLayout())
{
    formatManager.registerBasicFormats();
    for (auto& p : recentPositions)
        p.store (-1.0f);
}

PetalSketchProcessor::~PetalSketchProcessor() = default;

//==============================================================================
bool PetalSketchProcessor::loadFile (const juce::File& file)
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

void PetalSketchProcessor::clearSamples()
{
    {
        const std::lock_guard<std::mutex> lock (sampleMutex);
        samplePool.clear();
        loadedFileName.clear();
        numSamplesInPool.store (0);
        for (auto& voice : voices)
            voice.active = false;
    }
    sampleLoaded.store (false);
    sendChangeMessage();
}

void PetalSketchProcessor::getWaveformPeaks (std::vector<float>& peaks, int numPeaks) const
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

std::vector<float> PetalSketchProcessor::getRecentTriggerPositions() const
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
float PetalSketchProcessor::quantisePitch (float semitoneShift) const
{
    if (param (apvts, "quantize") < 0.5f)
        return semitoneShift;

    const auto scaleIndex = (int) param (apvts, "scale");
    const auto& intervals = scaleIntervals()[(size_t) juce::jlimit (0, (int) scaleIntervals().size() - 1, scaleIndex)];
    if (intervals.empty())
        return semitoneShift;

    const int targetRoot = (int) param (apvts, "rootKey");
    const int sourceRoot = (int) param (apvts, "sourceRoot");

    // Pitch class the voice would land on, then snap it to the nearest note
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

float PetalSketchProcessor::readSample (int sampleIndex, int channel, double position) const
{
    if (sampleIndex < 0 || sampleIndex >= (int) samplePool.size())
        return 0.0f;
    const auto& sampleBuffer = samplePool[(size_t) sampleIndex].buffer;
    const int length = sampleBuffer.getNumSamples();
    if (length == 0 || position < 0.0 || position >= (double) length)
        return 0.0f;

    const int index0 = (int) position;
    const int index1 = juce::jmin (index0 + 1, length - 1);
    const float frac = (float) (position - (double) index0);

    const int ch = juce::jmin (channel, sampleBuffer.getNumChannels() - 1);
    const auto* data = sampleBuffer.getReadPointer (ch);
    return data[index0] + frac * (data[index1] - data[index0]);
}

//==============================================================================
void PetalSketchProcessor::noteOn (int note, float velocity)
{
    if (samplePool.empty())
        return;

    const int layers = juce::jlimit (1, 4, (int) param (apvts, "bloom"));
    const float mutate = param (apvts, "mutate");
    const float spread = param (apvts, "spread");
    const bool loop = param (apvts, "loop") > 0.5f;
    const bool sprout = param (apvts, "sprout") > 0.5f;

    // Sprout: every note gets a fresh random FX combination.
    sproutReverbOffset.store (sprout ? (random.nextFloat() * 2.0f - 1.0f) * 0.3f : 0.0f);
    const float sproutSpread = sprout ? 0.3f + random.nextFloat() * 1.2f : 1.0f;

    // Pick distinct samples for the layers when the pool is big enough, so
    // a note really is a combination of different samples.
    std::array<int, 4> picks {};
    for (int layer = 0; layer < layers; ++layer)
    {
        int pick = random.nextInt ((int) samplePool.size());
        for (int tries = 0; tries < 8 && (int) samplePool.size() > layers; ++tries)
        {
            bool duplicate = false;
            for (int i = 0; i < layer; ++i)
                duplicate = duplicate || picks[(size_t) i] == pick;
            if (! duplicate)
                break;
            pick = random.nextInt ((int) samplePool.size());
        }
        picks[(size_t) layer] = pick;
    }

    for (int layer = 0; layer < layers; ++layer)
    {
        Voice* slot = nullptr;
        for (auto& voice : voices)
            if (! voice.active) { slot = &voice; break; }
        if (slot == nullptr)
        {
            // Steal the quietest releasing voice, else the first voice.
            slot = &voices[0];
            for (auto& voice : voices)
                if (voice.releasing && voice.releaseGain < slot->releaseGain)
                    slot = &voice;
        }

        const int sampleIndex = picks[(size_t) layer];
        const auto& poolSample = samplePool[(size_t) sampleIndex];
        const int length = poolSample.buffer.getNumSamples();
        if (length == 0)
            continue;

        const bool reverse = random.nextFloat() < param (apvts, "reverseProb");

        // Mutate: random start point, up to `mutate` of the way through
        // the file (from the end when reversed).
        const float startNorm = mutate * random.nextFloat() * 0.95f;
        const double startPos = reverse ? (1.0 - (double) startNorm) * (double) (length - 1)
                                        : (double) startNorm * (double) length;

        // Pitch: MIDI note (relative to middle C) + base + random,
        // quantised to the key unless Keep Pitch is on.
        float semitones = (float) (note - 60) + param (apvts, "pitch")
                        + (random.nextFloat() * 2.0f - 1.0f) * param (apvts, "pitchRandom");
        semitones = param (apvts, "keepPitch") > 0.5f ? 0.0f : quantisePitch (semitones);
        const double ratio = std::pow (2.0, (double) semitones / 12.0);

        // Pan: equal-power, randomised by Spread.
        const float pan = juce::jlimit (-1.0f, 1.0f,
                            (random.nextFloat() * 2.0f - 1.0f) * spread * sproutSpread);
        const float panAngle = (pan + 1.0f) * juce::MathConstants<float>::pi * 0.25f;

        // Normalise by layer count so stacked samples don't clip.
        const float layerNorm = 1.0f / std::sqrt ((float) layers);

        slot->active = true;
        slot->releasing = false;
        slot->loop = loop;
        slot->reverse = reverse;
        slot->note = note;
        slot->sampleIndex = sampleIndex;
        slot->position = startPos;
        slot->increment = ratio * (poolSample.sourceRate / currentSampleRate)
                        * (reverse ? -1.0 : 1.0);
        slot->velocity = velocity;
        slot->envGain = 0.0f;
        slot->releaseGain = 1.0f;
        slot->gainL = std::cos (panAngle) * layerNorm;
        slot->gainR = std::sin (panAngle) * layerNorm;
        slot->colorAmount = sprout ? random.nextFloat() : param (apvts, "color");

        const int idx = recentPositionIndex.fetch_add (1) % numRecentPositions;
        recentPositions[(size_t) idx].store (reverse ? 1.0f - startNorm : startNorm);
    }
}

void PetalSketchProcessor::noteOff (int note)
{
    for (auto& voice : voices)
        if (voice.active && voice.note == note)
            voice.releasing = true;
}

//==============================================================================
void PetalSketchProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    currentSampleRate = sampleRate;
    for (auto& voice : voices)
        voice.active = false;

    juce::dsp::ProcessSpec spec { sampleRate, (juce::uint32) samplesPerBlock, 2 };
    reverb.prepare (spec);
    reverb.reset();
}

void PetalSketchProcessor::releaseResources() {}

bool PetalSketchProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    return layouts.getMainOutputChannelSet() == juce::AudioChannelSet::stereo()
        || layouts.getMainOutputChannelSet() == juce::AudioChannelSet::mono();
}

void PetalSketchProcessor::processBlock (juce::AudioBuffer<float>& buffer,
                                         juce::MidiBuffer& midiMessages)
{
    juce::ScopedNoDenormals noDenormals;
    buffer.clear();
    keyboardState.processNextMidiBuffer (midiMessages, 0, buffer.getNumSamples(), true);

    std::unique_lock<std::mutex> lock (sampleMutex, std::try_to_lock);
    if (! lock.owns_lock() || samplePool.empty())
        return;

    // MIDI is handled at block start (sample-accurate timing is not needed
    // for this kind of randomised sampler).
    for (const auto metadata : midiMessages)
    {
        const auto msg = metadata.getMessage();
        if (msg.isNoteOn())
            noteOn (msg.getNoteNumber(), msg.getFloatVelocity());
        else if (msg.isNoteOff())
            noteOff (msg.getNoteNumber());
        else if (msg.isAllNotesOff() || msg.isAllSoundOff())
            for (auto& voice : voices)
                voice.releasing = true;
    }

    const int numSamples = buffer.getNumSamples();
    auto* outL = buffer.getWritePointer (0);
    auto* outR = buffer.getNumChannels() > 1 ? buffer.getWritePointer (1) : outL;

    const float attackCoeff = 1.0f - std::exp (-1.0f / (param (apvts, "attack")
                                                         * (float) currentSampleRate));
    const float tailSeconds = juce::jmax (0.05f, param (apvts, "tail"));
    const float releaseCoeff = 1.0f - std::exp (-1.0f / (tailSeconds * 0.35f
                                                          * (float) currentSampleRate));

    for (int i = 0; i < numSamples; ++i)
    {
        float left = 0.0f, right = 0.0f;

        for (auto& voice : voices)
        {
            if (! voice.active)
                continue;

            const int length = samplePool[(size_t) voice.sampleIndex].buffer.getNumSamples();

            // End of sample: loop (with a tiny crossfade-free wrap) or stop.
            if (voice.position >= (double) length || voice.position < 0.0)
            {
                if (voice.loop && ! voice.releasing)
                {
                    voice.position = voice.reverse ? (double) (length - 1) : 0.0;
                }
                else
                {
                    voice.active = false;
                    continue;
                }
            }

            voice.envGain += attackCoeff * (1.0f - voice.envGain);
            if (voice.releasing)
            {
                voice.releaseGain += releaseCoeff * (0.0f - voice.releaseGain);
                if (voice.releaseGain < 0.001f)
                {
                    voice.active = false;
                    continue;
                }
            }

            float sampleL = readSample (voice.sampleIndex, 0, voice.position);
            float sampleR = readSample (voice.sampleIndex, 1, voice.position);

            // Color: gentle per-voice saturation.
            if (voice.colorAmount > 0.001f)
            {
                const float drive = 1.0f + voice.colorAmount * 4.0f;
                const float makeup = 0.85f / std::tanh (drive * 0.6f);
                sampleL = std::tanh (sampleL * drive * 0.6f) * makeup;
                sampleR = std::tanh (sampleR * drive * 0.6f) * makeup;
            }

            const float gain = voice.envGain * voice.releaseGain * voice.velocity;
            left  += sampleL * gain * voice.gainL;
            right += sampleR * gain * voice.gainR;

            voice.position += voice.increment;
        }

        outL[i] = left;
        outR[i] = right;
    }

    lock.unlock();

    buffer.applyGain (juce::Decibels::decibelsToGain (param (apvts, "gain")));

    // Tail also opens up the reverb: longer tail, wetter and bigger room.
    const float tailNorm = juce::jlimit (0.0f, 1.0f, (tailSeconds - 0.05f) / 4.95f);
    reverbParams.roomSize = 0.35f + tailNorm * 0.6f;
    reverbParams.damping = 0.5f;
    const float mix = juce::jlimit (0.0f, 1.0f,
        0.12f + tailNorm * 0.5f + sproutReverbOffset.load());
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
juce::AudioProcessorEditor* PetalSketchProcessor::createEditor()
{
    return new PetalSketchEditor (*this);
}

void PetalSketchProcessor::getStateInformation (juce::MemoryBlock& destData)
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

void PetalSketchProcessor::setStateInformation (const void* data, int sizeInBytes)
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
    return new PetalSketchProcessor();
}
