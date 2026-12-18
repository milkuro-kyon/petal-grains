#pragma once

#include "PluginProcessor.h"

//==============================================================================
class PetalGrainsEditor final : public juce::AudioProcessorEditor,
                                public juce::FileDragAndDropTarget,
                                public juce::ChangeListener,
                                private juce::Timer
{
public:
    explicit PetalGrainsEditor (PetalGrainsProcessor&);
    ~PetalGrainsEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

    // FileDragAndDropTarget
    bool isInterestedInFileDrag (const juce::StringArray& files) override;
    void filesDropped (const juce::StringArray& files, int x, int y) override;

    // ChangeListener (sample loaded)
    void changeListenerCallback (juce::ChangeBroadcaster*) override;

private:
    void timerCallback() override;
    void openFileChooser();

    struct Knob
    {
        juce::Slider slider;
        juce::Label label;
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attachment;

        void setup (PetalGrainsProcessor& processor, const juce::String& paramId,
                    const juce::String& text, juce::Component& parent);
    };

    PetalGrainsProcessor& processor;
    juce::Image backgroundImage;

    juce::TextButton loadButton { "Add WAV..." };
    juce::TextButton clearButton { "Clear" };
    juce::ToggleButton playButton { "Drone" };
    juce::Label fileLabel { {}, "Drop a WAV file here" };

    juce::ComboBox rootKeyBox, sourceRootBox, scaleBox;
    juce::ToggleButton quantizeButton { "Quantise to Key" };
    juce::ToggleButton sproutButton { "Sprout" };
    juce::ToggleButton phraseButton { "Auto Phrase" };
    juce::ToggleButton keepPitchButton { "Keep Pitch" };
    juce::Label rootKeyLabel { {}, "Key" };
    juce::Label sourceRootLabel { {}, "Sample Root" };
    juce::Label scaleLabel { {}, "Scale" };

    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> playAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> quantizeAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> sproutAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> keepPitchAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> phraseAttachment;
    juce::TextButton presetPhraseButton { "Petal Phrase" };
    juce::TextButton presetCloudButton { "Cloud Pad" };
    juce::TextButton presetChopButton { "Chop" };
    void applyPreset (const std::vector<std::pair<const char*, float>>& values);
    struct KawaiiLookAndFeel;
    std::unique_ptr<juce::LookAndFeel> lookAndFeel;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> rootKeyAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> sourceRootAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> scaleAttachment;

    Knob densityKnob, grainSizeKnob, positionKnob, posRandomKnob;
    Knob pitchKnob, pitchRandomKnob, sizeRandomKnob, panRandomKnob;
    Knob reverseKnob, gainKnob, reverbMixKnob, reverbSizeKnob;
    Knob attackKnob, tailKnob, colorKnob;
    juce::MidiKeyboardComponent keyboard;

    std::unique_ptr<juce::FileChooser> fileChooser;
    std::vector<float> waveformPeaks;
    juce::Rectangle<int> waveformArea;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PetalGrainsEditor)
};
