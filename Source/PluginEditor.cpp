#include "PluginEditor.h"
#include "BinaryData.h"

namespace
{
    const juce::Colour ink        { 0xff5a4a52 };  // soft cocoa text
    const juce::Colour accent     { 0xfff2a7bb };  // sakura pink
    const juce::Colour accentBlue { 0xff8ec9e8 };  // pale sky blue
    const juce::Colour accentMint { 0xff9fd8c0 };  // mint
    const juce::Colour panelWhite { 0xc4ffffff };  // translucent white panels
}

// Kawaii look: pastel colours, big rounded shapes, bubbly knobs.
struct PetalGrainsEditor::KawaiiLookAndFeel final : public juce::LookAndFeel_V4
{
    KawaiiLookAndFeel()
    {
        setColour (juce::TextButton::buttonColourId, juce::Colours::white.withAlpha (0.85f));
        setColour (juce::TextButton::buttonOnColourId, accent);
        setColour (juce::TextButton::textColourOffId, ink);
        setColour (juce::TextButton::textColourOnId, juce::Colours::white);
        setColour (juce::ComboBox::backgroundColourId, juce::Colours::white.withAlpha (0.85f));
        setColour (juce::ComboBox::textColourId, ink);
        setColour (juce::ComboBox::outlineColourId, accent.withAlpha (0.6f));
        setColour (juce::ComboBox::arrowColourId, accent);
        setColour (juce::PopupMenu::backgroundColourId, juce::Colour (0xfffff7fa));
        setColour (juce::PopupMenu::textColourId, ink);
        setColour (juce::PopupMenu::highlightedBackgroundColourId, accent.withAlpha (0.35f));
        setColour (juce::ToggleButton::tickColourId, accent);
        setColour (juce::ToggleButton::tickDisabledColourId, ink.withAlpha (0.3f));
    }

    void drawButtonBackground (juce::Graphics& g, juce::Button& button,
                               const juce::Colour&, bool isHighlighted, bool isDown) override
    {
        auto bounds = button.getLocalBounds().toFloat().reduced (1.5f);
        const float corner = bounds.getHeight() * 0.5f; // pill shape
        auto colour = button.getToggleState() ? accent
                                              : juce::Colours::white.withAlpha (0.88f);
        if (isDown)        colour = colour.darker (0.08f);
        else if (isHighlighted) colour = colour.brighter (0.05f);
        g.setColour (juce::Colours::black.withAlpha (0.10f));
        g.fillRoundedRectangle (bounds.translated (0.0f, 2.0f), corner);
        g.setColour (colour);
        g.fillRoundedRectangle (bounds, corner);
        g.setColour (accent.withAlpha (0.55f));
        g.drawRoundedRectangle (bounds, corner, 1.6f);
    }

    void drawButtonText (juce::Graphics& g, juce::TextButton& button,
                         bool, bool) override
    {
        g.setColour (button.getToggleState() ? juce::Colours::white : ink);
        g.setFont (juce::FontOptions (13.0f, juce::Font::bold));
        g.drawFittedText (button.getButtonText(), button.getLocalBounds(),
                          juce::Justification::centred, 1);
    }

    void drawToggleButton (juce::Graphics& g, juce::ToggleButton& button,
                           bool isHighlighted, bool) override
    {
        auto bounds = button.getLocalBounds().toFloat();
        const float pillW = 34.0f, pillH = 19.0f;
        auto pill = juce::Rectangle<float> (bounds.getX(), bounds.getCentreY() - pillH * 0.5f,
                                            pillW, pillH);
        g.setColour (button.getToggleState() ? accent
                                             : ink.withAlpha (isHighlighted ? 0.30f : 0.20f));
        g.fillRoundedRectangle (pill, pillH * 0.5f);
        const float knobX = button.getToggleState() ? pill.getRight() - pillH + 2.0f
                                                    : pill.getX() + 2.0f;
        g.setColour (juce::Colours::white);
        g.fillEllipse (knobX, pill.getY() + 2.0f, pillH - 4.0f, pillH - 4.0f);

        g.setColour (ink);
        g.setFont (juce::FontOptions (13.0f, juce::Font::bold));
        g.drawText (button.getButtonText(),
                    bounds.withTrimmedLeft (pillW + 7.0f).toNearestInt(),
                    juce::Justification::centredLeft);
    }

    void drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height,
                           float sliderPos, float rotaryStartAngle,
                           float rotaryEndAngle, juce::Slider&) override
    {
        auto bounds = juce::Rectangle<float> ((float) x, (float) y,
                                              (float) width, (float) height).reduced (4.0f);
        const float radius = juce::jmin (bounds.getWidth(), bounds.getHeight()) * 0.5f;
        const auto centre = bounds.getCentre();
        const float angle = rotaryStartAngle + sliderPos * (rotaryEndAngle - rotaryStartAngle);

        // Soft shadow + white bubbly body.
        g.setColour (juce::Colours::black.withAlpha (0.10f));
        g.fillEllipse (centre.x - radius, centre.y - radius + 3.0f, radius * 2.0f, radius * 2.0f);
        g.setColour (juce::Colours::white.withAlpha (0.92f));
        g.fillEllipse (centre.x - radius, centre.y - radius, radius * 2.0f, radius * 2.0f);

        // Pastel value arc.
        juce::Path arc;
        arc.addCentredArc (centre.x, centre.y, radius - 3.0f, radius - 3.0f, 0.0f,
                           rotaryStartAngle, angle, true);
        g.setColour (accent);
        g.strokePath (arc, juce::PathStrokeType (5.0f, juce::PathStrokeType::curved,
                                                 juce::PathStrokeType::rounded));
        juce::Path rest;
        rest.addCentredArc (centre.x, centre.y, radius - 3.0f, radius - 3.0f, 0.0f,
                            angle, rotaryEndAngle, true);
        g.setColour (accentBlue.withAlpha (0.35f));
        g.strokePath (rest, juce::PathStrokeType (5.0f, juce::PathStrokeType::curved,
                                                  juce::PathStrokeType::rounded));

        // Pointer dot.
        const float dotR = juce::jmax (3.5f, radius * 0.16f);
        const auto dot = centre.getPointOnCircumference (radius * 0.62f, angle);
        g.setColour (accent.darker (0.15f));
        g.fillEllipse (dot.x - dotR, dot.y - dotR, dotR * 2.0f, dotR * 2.0f);
        // Highlight for a glossy bubble feel.
        g.setColour (juce::Colours::white.withAlpha (0.75f));
        g.fillEllipse (centre.x - radius * 0.45f, centre.y - radius * 0.62f,
                       radius * 0.5f, radius * 0.28f);
    }
};

void PetalGrainsEditor::Knob::setup (PetalGrainsProcessor& processor,
                                     const juce::String& paramId,
                                     const juce::String& text,
                                     juce::Component& parent)
{
    slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 72, 16);
    slider.setColour (juce::Slider::rotarySliderFillColourId, accent);
    slider.setColour (juce::Slider::rotarySliderOutlineColourId, ink.withAlpha (0.35f));
    slider.setColour (juce::Slider::thumbColourId, ink);
    slider.setColour (juce::Slider::textBoxTextColourId, ink);
    slider.setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    parent.addAndMakeVisible (slider);

    label.setText (text, juce::dontSendNotification);
    label.setJustificationType (juce::Justification::centred);
    label.setColour (juce::Label::textColourId, ink);
    label.setFont (juce::FontOptions (12.0f, juce::Font::bold));
    parent.addAndMakeVisible (label);

    attachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (
        processor.apvts, paramId, slider);
}

//==============================================================================
PetalGrainsEditor::PetalGrainsEditor (PetalGrainsProcessor& p)
    : AudioProcessorEditor (&p), processor (p),
      keyboard (p.keyboardState, juce::MidiKeyboardComponent::horizontalKeyboard)
{
    lookAndFeel = std::make_unique<KawaiiLookAndFeel>();
    setLookAndFeel (lookAndFeel.get());

    backgroundImage = juce::ImageCache::getFromMemory (BinaryData::background_jpg,
                                                       BinaryData::background_jpgSize);

    addAndMakeVisible (loadButton);
    loadButton.onClick = [this] { openFileChooser(); };
    addAndMakeVisible (clearButton);
    clearButton.onClick = [this] { processor.clearSamples(); };

    addAndMakeVisible (playButton);
    playButton.setColour (juce::ToggleButton::textColourId, ink);
    playAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (
        processor.apvts, "play", playButton);

    fileLabel.setColour (juce::Label::textColourId, ink);
    fileLabel.setFont (juce::FontOptions (13.0f, juce::Font::italic));
    addAndMakeVisible (fileLabel);

    auto setupCombo = [this] (juce::ComboBox& box, juce::Label& label,
                              const juce::StringArray& items, const juce::String& paramId)
    {
        box.addItemList (items, 1);
        addAndMakeVisible (box);
        label.setColour (juce::Label::textColourId, ink);
        label.setFont (juce::FontOptions (12.0f, juce::Font::bold));
        addAndMakeVisible (label);
        return std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (
            processor.apvts, paramId, box);
    };

    rootKeyAttachment    = setupCombo (rootKeyBox,    rootKeyLabel,
                                       PetalGrainsProcessor::getKeyNames(), "rootKey");
    sourceRootAttachment = setupCombo (sourceRootBox, sourceRootLabel,
                                       PetalGrainsProcessor::getKeyNames(), "sourceRoot");
    scaleAttachment      = setupCombo (scaleBox,      scaleLabel,
                                       PetalGrainsProcessor::getScaleNames(), "scale");

    addAndMakeVisible (quantizeButton);
    quantizeButton.setColour (juce::ToggleButton::textColourId, ink);
    quantizeAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (
        processor.apvts, "quantize", quantizeButton);

    for (auto* button : { &sproutButton, &keepPitchButton, &phraseButton })
    {
        addAndMakeVisible (*button);
        button->setColour (juce::ToggleButton::textColourId, ink);
    }
    sproutAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (
        processor.apvts, "sprout", sproutButton);
    keepPitchAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (
        processor.apvts, "keepPitch", keepPitchButton);
    phraseAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (
        processor.apvts, "phrase", phraseButton);

    // Presets. "Petal Phrase" is the phritz-leaning one: sparse, long,
    // overlapping grains walking the pentatonic scale with a long tail.
    addAndMakeVisible (presetPhraseButton);
    addAndMakeVisible (presetCloudButton);
    addAndMakeVisible (presetChopButton);
    presetPhraseButton.onClick = [this] { applyPreset ({
        { "density", 6.0f }, { "grainSize", 520.0f }, { "posRandom", 0.55f },
        { "pitchRandom", 7.0f }, { "sizeRandom", 0.55f }, { "panRandom", 0.9f },
        { "reverseProb", 0.2f }, { "attack", 0.4f }, { "tail", 3.0f },
        { "color", 0.2f }, { "reverbMix", 0.5f }, { "reverbSize", 0.75f },
        { "phrase", 1.0f }, { "quantize", 1.0f } }); };
    presetCloudButton.onClick = [this] { applyPreset ({
        { "density", 22.0f }, { "grainSize", 900.0f }, { "posRandom", 0.8f },
        { "pitchRandom", 12.0f }, { "sizeRandom", 0.7f }, { "panRandom", 1.0f },
        { "reverseProb", 0.35f }, { "attack", 1.2f }, { "tail", 4.0f },
        { "color", 0.3f }, { "reverbMix", 0.65f }, { "reverbSize", 0.9f },
        { "phrase", 1.0f }, { "quantize", 1.0f } }); };
    presetChopButton.onClick = [this] { applyPreset ({
        { "density", 3.0f }, { "grainSize", 140.0f }, { "posRandom", 0.9f },
        { "pitchRandom", 5.0f }, { "sizeRandom", 0.3f }, { "panRandom", 0.5f },
        { "reverseProb", 0.1f }, { "attack", 0.01f }, { "tail", 0.6f },
        { "color", 0.35f }, { "reverbMix", 0.2f }, { "reverbSize", 0.4f },
        { "phrase", 0.0f }, { "quantize", 1.0f } }); };

    densityKnob.setup    (processor, "density",     "Bloom (Density)",      *this);
    grainSizeKnob.setup  (processor, "grainSize",   "Grain Size",   *this);
    positionKnob.setup   (processor, "position",    "Position",     *this);
    posRandomKnob.setup  (processor, "posRandom",   "Mutate (Pos Rnd)",   *this);
    pitchKnob.setup      (processor, "pitch",       "Pitch",        *this);
    pitchRandomKnob.setup(processor, "pitchRandom", "Pitch Random", *this);
    sizeRandomKnob.setup (processor, "sizeRandom",  "Size Random",  *this);
    panRandomKnob.setup  (processor, "panRandom",   "Spread (Pan Rnd)",   *this);
    reverseKnob.setup    (processor, "reverseProb", "Reverse",      *this);
    gainKnob.setup       (processor, "gain",        "Gain",         *this);
    reverbMixKnob.setup  (processor, "reverbMix",   "Reverb Mix",   *this);
    reverbSizeKnob.setup (processor, "reverbSize",  "Reverb Size",  *this);
    attackKnob.setup     (processor, "attack",      "Attack",       *this);
    tailKnob.setup       (processor, "tail",        "Tail",         *this);
    colorKnob.setup      (processor, "color",       "Color",        *this);

    keyboard.setAvailableRange (36, 96);
    keyboard.setColour (juce::MidiKeyboardComponent::whiteNoteColourId,
                        juce::Colours::white.withAlpha (0.85f));
    keyboard.setColour (juce::MidiKeyboardComponent::blackNoteColourId, ink);
    addAndMakeVisible (keyboard);

    processor.addChangeListener (this);
    changeListenerCallback (&processor);

    setSize (920, 680);
    startTimerHz (20); // grain position dots
}

PetalGrainsEditor::~PetalGrainsEditor()
{
    setLookAndFeel (nullptr);
    processor.removeChangeListener (this);
}

void PetalGrainsEditor::applyPreset (
    const std::vector<std::pair<const char*, float>>& values)
{
    for (const auto& [id, value] : values)
        if (auto* parameter = processor.apvts.getParameter (id))
            parameter->setValueNotifyingHost (
                parameter->convertTo0to1 (value));
}

//==============================================================================
void PetalGrainsEditor::openFileChooser()
{
    fileChooser = std::make_unique<juce::FileChooser> (
        "Select an audio file", juce::File{},
        "*.wav;*.aif;*.aiff;*.flac;*.mp3;*.ogg");

    fileChooser->launchAsync (juce::FileBrowserComponent::openMode
                                  | juce::FileBrowserComponent::canSelectFiles
                                  | juce::FileBrowserComponent::canSelectMultipleItems,
        [this] (const juce::FileChooser& chooser)
        {
            for (const auto& file : chooser.getResults())
                if (file.existsAsFile())
                    processor.loadFile (file);
        });
}

bool PetalGrainsEditor::isInterestedInFileDrag (const juce::StringArray& files)
{
    for (const auto& f : files)
        if (f.endsWithIgnoreCase (".wav") || f.endsWithIgnoreCase (".aif")
            || f.endsWithIgnoreCase (".aiff") || f.endsWithIgnoreCase (".flac")
            || f.endsWithIgnoreCase (".mp3") || f.endsWithIgnoreCase (".ogg"))
            return true;
    return false;
}

void PetalGrainsEditor::filesDropped (const juce::StringArray& files, int, int)
{
    for (const auto& f : files)
        processor.loadFile (juce::File (f));
}

void PetalGrainsEditor::changeListenerCallback (juce::ChangeBroadcaster*)
{
    fileLabel.setText (processor.hasSample()
                           ? processor.getLoadedFileName()
                           : "Drop WAV files here (multiple OK - each grain picks one at random)",
                       juce::dontSendNotification);
    processor.getWaveformPeaks (waveformPeaks, 460);
    repaint();
}

void PetalGrainsEditor::timerCallback()
{
    if (! waveformArea.isEmpty())
        repaint (waveformArea);
}

//==============================================================================
void PetalGrainsEditor::paint (juce::Graphics& g)
{
    // Background image (bubbles / clouds), cover-fitted, softened with a
    // pale overlay so controls stay readable.
    if (backgroundImage.isValid())
    {
        const auto bounds = getLocalBounds().toFloat();
        const float scale = juce::jmax (bounds.getWidth()  / (float) backgroundImage.getWidth(),
                                        bounds.getHeight() / (float) backgroundImage.getHeight());
        const float w = (float) backgroundImage.getWidth() * scale;
        const float h = (float) backgroundImage.getHeight() * scale;
        g.setImageResamplingQuality (juce::Graphics::highResamplingQuality);
        g.drawImage (backgroundImage,
                     (bounds.getWidth() - w) * 0.5f, (bounds.getHeight() - h) * 0.5f, w, h,
                     0, 0, backgroundImage.getWidth(), backgroundImage.getHeight());
    }
    else
    {
        g.fillAll (juce::Colour (0xffdcebf4));
    }
    g.fillAll (juce::Colour (0xfffff2f6).withAlpha (0.38f));

    g.setColour (ink);
    g.setFont (juce::FontOptions (30.0f, juce::Font::bold));
    g.drawText ("Petal Grains", 24, 14, 400, 38, juce::Justification::centredLeft);
    g.setFont (juce::FontOptions (13.0f));
    g.drawText ("randomised granular sampler - play it from MIDI, quantised to your key",
                24, 50, 520, 18, juce::Justification::centredLeft);

    // Waveform panel.
    auto panel = waveformArea.toFloat();
    g.setColour (panelWhite);
    g.fillRoundedRectangle (panel, 22.0f);
    g.setColour (ink.withAlpha (0.25f));
    g.drawRoundedRectangle (panel, 22.0f, 1.6f);

    if (! waveformPeaks.empty())
    {
        g.setColour (accentBlue.withAlpha (0.9f));
        const float midY = panel.getCentreY();
        const float maxH = panel.getHeight() * 0.46f;
        const float step = panel.getWidth() / (float) waveformPeaks.size();
        for (size_t i = 0; i < waveformPeaks.size(); ++i)
        {
            const float x = panel.getX() + step * (float) i;
            const float h = juce::jmax (1.0f, waveformPeaks[i] * maxH);
            g.drawLine (x, midY - h, x, midY + h, juce::jmax (1.0f, step * 0.7f));
        }

        // Recent grain positions as dots.
        g.setColour (accent.withAlpha (0.95f));
        for (float pos : processor.getRecentGrainPositions())
        {
            const float x = panel.getX() + pos * panel.getWidth();
            g.fillEllipse (x - 4.5f, panel.getY() + 9.0f, 9.0f, 9.0f);
            g.setColour (juce::Colours::white.withAlpha (0.8f));
            g.fillEllipse (x - 2.5f, panel.getY() + 11.0f, 3.5f, 3.5f);
            g.setColour (accent.withAlpha (0.95f));
        }
    }
    else
    {
        g.setColour (ink.withAlpha (0.6f));
        g.setFont (juce::FontOptions (15.0f));
        g.drawText ("Drop WAV files anywhere in this window, then play MIDI notes",
                    waveformArea, juce::Justification::centred);
    }
}

void PetalGrainsEditor::resized()
{
    auto area = getLocalBounds().reduced (20);
    area.removeFromTop (62); // title

    auto topRow = area.removeFromTop (34);
    loadButton.setBounds (topRow.removeFromLeft (130));
    topRow.removeFromLeft (8);
    clearButton.setBounds (topRow.removeFromLeft (70));
    topRow.removeFromLeft (12);
    playButton.setBounds (topRow.removeFromLeft (95));
    topRow.removeFromLeft (10);
    presetPhraseButton.setBounds (topRow.removeFromLeft (118));
    topRow.removeFromLeft (6);
    presetCloudButton.setBounds (topRow.removeFromLeft (104));
    topRow.removeFromLeft (6);
    presetChopButton.setBounds (topRow.removeFromLeft (76));
    topRow.removeFromLeft (10);
    fileLabel.setBounds (topRow);

    area.removeFromTop (10);
    waveformArea = area.removeFromTop (130);

    area.removeFromTop (14);
    auto keyRow = area.removeFromTop (52);
    auto placeCombo = [&keyRow] (juce::ComboBox& box, juce::Label& label, int width)
    {
        auto cell = keyRow.removeFromLeft (width);
        label.setBounds (cell.removeFromTop (18));
        box.setBounds (cell.removeFromTop (28));
        keyRow.removeFromLeft (14);
    };
    placeCombo (rootKeyBox, rootKeyLabel, 90);
    placeCombo (scaleBox, scaleLabel, 200);
    placeCombo (sourceRootBox, sourceRootLabel, 110);
    quantizeButton.setBounds (keyRow.removeFromLeft (160).withTrimmedTop (20));
    sproutButton.setBounds (keyRow.removeFromLeft (90).withTrimmedTop (20));
    keepPitchButton.setBounds (keyRow.removeFromLeft (110).withTrimmedTop (20));
    phraseButton.setBounds (keyRow.removeFromLeft (140).withTrimmedTop (20));

    area.removeFromTop (10);
    auto keyboardArea = area.removeFromBottom (76);
    keyboard.setBounds (keyboardArea);
    area.removeFromBottom (8);

    Knob* knobs[] = { &densityKnob, &grainSizeKnob, &positionKnob, &posRandomKnob,
                      &pitchKnob, &pitchRandomKnob, &sizeRandomKnob, &panRandomKnob,
                      &reverseKnob, &attackKnob, &tailKnob, &colorKnob,
                      &gainKnob, &reverbMixKnob, &reverbSizeKnob };
    const int columns = 8;
    const int rows = 2;
    const int cellW = area.getWidth() / columns;
    const int cellH = area.getHeight() / rows;

    for (int i = 0; i < 15; ++i)
    {
        auto cell = juce::Rectangle<int> (area.getX() + (i % columns) * cellW,
                                          area.getY() + (i / columns) * cellH,
                                          cellW, cellH).reduced (6);
        knobs[i]->label.setBounds (cell.removeFromTop (18));
        knobs[i]->slider.setBounds (cell);
    }
}
