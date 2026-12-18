#pragma once

#include "PluginProcessor.h"

//==============================================================================
class PetalSketchEditor final : public juce::AudioProcessorEditor,
                                public juce::FileDragAndDropTarget,
                                public juce::ChangeListener,
                                private juce::Timer
{
public:
    explicit PetalSketchEditor (PetalSketchProcessor&);
    ~PetalSketchEditor() override;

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

        void setup (PetalSketchProcessor& processor, const juce::String& paramId,
                    const juce::String& text, juce::Component& parent);
    };

    PetalSketchProcessor& processor;
    juce::Image backgroundImage;
    juce::Image scaledBackground; // pre-scaled to window size x2 for crisp HiDPI
    void updateScaledBackground();

    juce::TextButton loadButton { "Add WAV..." };
    juce::TextButton clearButton { "Clear" };
    juce::Label fileLabel { {}, "Drop WAV files here" };

    juce::ComboBox rootKeyBox, sourceRootBox, scaleBox;
    juce::ToggleButton quantizeButton { "Quantise to Key" };
    juce::ToggleButton sproutButton { "Sprout" };
    juce::ToggleButton loopButton { "Loop" };
    juce::ToggleButton keepPitchButton { "Keep Pitch" };
    juce::Label rootKeyLabel { {}, "Key" };
    juce::Label sourceRootLabel { {}, "Sample Root" };
    juce::Label scaleLabel { {}, "Scale" };

    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> quantizeAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> sproutAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> loopAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> keepPitchAttachment;
    juce::TextButton presetLayersButton { "Soft Layers" };
    juce::TextButton presetChopButton { "Chop" };
    juce::TextButton presetDreamButton { "Dream Pad" };
    void applyPreset (const std::vector<std::pair<const char*, float>>& values);
    struct KawaiiLookAndFeel;
    std::unique_ptr<juce::LookAndFeel> lookAndFeel;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> rootKeyAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> sourceRootAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> scaleAttachment;

    Knob mutateKnob, bloomKnob, spreadKnob, colorKnob, tailKnob;
    Knob attackKnob, pitchKnob, pitchRandomKnob, reverseKnob, gainKnob;
    juce::MidiKeyboardComponent keyboard;

    std::unique_ptr<juce::FileChooser> fileChooser;
    std::vector<float> waveformPeaks;
    juce::Rectangle<int> waveformArea;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PetalSketchEditor)
};
