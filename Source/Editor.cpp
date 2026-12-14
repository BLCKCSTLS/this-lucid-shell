#include "Editor.h"

namespace
{
    const juce::Colour ink   (0xff0b0d18), panel (0xff141829), line (0xff262b45),
                       text  (0xffd9dcf0), dim   (0xff8a8fb3), accent (0xff9d8cff), sea (0xff5fc7c9);
}

NightLook::NightLook()
{
    setColour(juce::ComboBox::backgroundColourId, panel);
    setColour(juce::ComboBox::outlineColourId, line);
    setColour(juce::ComboBox::textColourId, text);
    setColour(juce::ComboBox::arrowColourId, accent);
    setColour(juce::PopupMenu::backgroundColourId, panel);
    setColour(juce::PopupMenu::textColourId, text);
    setColour(juce::PopupMenu::highlightedBackgroundColourId, line);
    setColour(juce::TextButton::buttonColourId, panel);
    setColour(juce::TextButton::textColourOffId, text);
    setColour(juce::Slider::textBoxTextColourId, dim);
    setColour(juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    setColour(juce::Label::textColourId, text);
}

void NightLook::drawRotarySlider(juce::Graphics& g, int x, int y, int w, int h, float pos,
                                 float start, float end, juce::Slider&)
{
    const auto area = juce::Rectangle<int>(x, y, w, h).toFloat().reduced(3.f);
    const float radius = juce::jmin(area.getWidth(), area.getHeight()) * 0.5f;
    const auto c = area.getCentre();
    const float angle = start + pos * (end - start);

    juce::Path track, value;
    track.addCentredArc(c.x, c.y, radius, radius, 0, start, end, true);
    value.addCentredArc(c.x, c.y, radius, radius, 0, start, angle, true);
    const juce::PathStrokeType stroke(2.6f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded);
    g.setColour(line);
    g.strokePath(track, stroke);
    g.setGradientFill({ sea, area.getX(), area.getBottom(), accent, area.getRight(), area.getY(), false });
    g.strokePath(value, stroke);
    g.setColour(juce::Colour(0xff1d2239));
    g.fillEllipse(juce::Rectangle<float>(radius * 1.35f, radius * 1.35f).withCentre(c));
    g.setColour(text);
    g.drawLine({ c.getPointOnCircumference(radius * 0.25f, angle), c.getPointOnCircumference(radius * 0.62f, angle) }, 1.8f);
}

ShellEditor::ShellEditor(ShellProcessor& p)
    : AudioProcessorEditor(p), processor(p),
      keys(p.keyboard, juce::MidiKeyboardComponent::horizontalKeyboard)
{
    setLookAndFeel(&look);
    using namespace nm;
    groups = {
        { "SOURCE",   { 16,  84, 260, 232 }, { p_saw, p_detune, p_pulse, p_sub, p_air, p_choir }, 3 },
        { "SHAPE",    { 284, 84, 176, 232 }, { p_cutoff, p_reso, p_bloom, p_drift }, 2 },
        { "ENVELOPE", { 468, 84, 176, 232 }, { p_attack, p_decay, p_sustain, p_release }, 2 },
        { "MOTION",   { 652, 84, 176, 232 }, { p_tide, p_tideRate, p_glint, p_glintRate }, 2 },
        { "HAZE",     { 836, 84, 108, 232 }, { p_haze, p_chorus }, 1 },
        { "MEMORY",   { 16,  324, 120, 122 }, { p_memory }, 1 },
        { "ECHO",     { 144, 324, 260, 122 }, { p_echoMix, p_echoTime, p_echoFb }, 3 },
        { "SPACE",    { 412, 324, 420, 122 }, { p_space, p_size, p_dark, p_shimmer }, 4 },
        { "OUTPUT",   { 840, 324, 104, 122 }, { p_volume }, 1 },
        { "SAMPLE",   { 16,  454, 420, 214 }, {}, 1 },
        { "LFO 1",    { 444, 454, 246, 214 }, {}, 1 },
        { "LFO 2",    { 698, 454, 246, 214 }, {}, 1 },
    };

    for (const auto& group : groups)
        for (int param : group.params)
            addKnob(param);
    for (int param : { p_smpLevel, p_smpPos, p_smpLen, p_smpTune, p_lfo1Rate, p_lfo1Depth, p_lfo2Rate, p_lfo2Depth })
        addKnob(param);
    addChoice(p_smpMode, "Mode");
    for (int base : { p_lfo1Shape, p_lfo2Shape })
    {
        addChoice(base, "Wave");
        addChoice(base + 1, "Target");
        addChoice(base + 2, "Sync");
    }

    loadButton.onClick = [this]
    {
        chooser = std::make_unique<juce::FileChooser>("Choose a sample", juce::File{}, "*.wav;*.aif;*.aiff;*.mp3;*.m4a;*.flac");
        chooser->launchAsync(juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
                             [this](const juce::FileChooser& fc) { if (fc.getResult().existsAsFile()) load(fc.getResult()); });
    };
    clearButton.onClick = [this] { processor.clearSample(); message.clear(); repaint(); };
    addAndMakeVisible(loadButton);
    addAndMakeVisible(clearButton);

    for (int i = 0; i < processor.getNumPrograms(); ++i)
        presetBox.addItem(processor.getProgramName(i), i + 1);
    presetBox.setSelectedId(processor.getCurrentProgram() + 1, juce::dontSendNotification);
    presetBox.setJustificationType(juce::Justification::centred);
    presetBox.onChange = [this] { processor.setCurrentProgram(presetBox.getSelectedId() - 1); };
    auto step = [this](int delta)
    {
        const int n = processor.getNumPrograms();
        presetBox.setSelectedId((processor.getCurrentProgram() + delta + n) % n + 1);
    };
    previous.onClick = [step] { step(-1); };
    next.onClick = [step] { step(1); };
    addAndMakeVisible(presetBox);
    addAndMakeVisible(previous);
    addAndMakeVisible(next);

    keys.setAvailableRange(36, 96);
    keys.setKeyWidth(26.2f);
    keys.setScrollButtonsVisible(false);
    keys.setColour(juce::MidiKeyboardComponent::whiteNoteColourId, juce::Colour(0xffb9bdd6));
    keys.setColour(juce::MidiKeyboardComponent::blackNoteColourId, ink);
    keys.setColour(juce::MidiKeyboardComponent::keyDownOverlayColourId, accent);
    keys.setColour(juce::MidiKeyboardComponent::mouseOverKeyOverlayColourId, accent.withAlpha(0.35f));
    addAndMakeVisible(keys);

    setSize(960, 746);
    startTimerHz(30);
}

ShellEditor::~ShellEditor() { setLookAndFeel(nullptr); }

void ShellEditor::timerCallback()
{
    phase += 0.025f;
    glow = juce::jmax(glow * 0.93f, processor.level.load());
    if (presetBox.getSelectedId() != processor.getCurrentProgram() + 1)
        presetBox.setSelectedId(processor.getCurrentProgram() + 1, juce::dontSendNotification);
    repaint(0, 0, getWidth(), 80);
    repaint(16, 454, 928, 214);
}

void ShellEditor::paint(juce::Graphics& g)
{
    g.setGradientFill({ juce::Colour(0xff151233), 0, 0, ink, 0, (float) getHeight(), false });
    g.fillAll();

    // slow swell in the header that rises with the sound
    for (int layer = 0; layer < 4; ++layer)
    {
        juce::Path wave;
        for (int x = 310; x <= 660; x += 4)
        {
            const float t = (float) (x - 310) / 350.f;
            const float y = 42.f + std::sin(t * (7.f + (float) layer * 2.3f) + phase * (1.f + (float) layer * 0.4f))
                                   * (3.f + glow * 26.f) * std::sin(t * nm::kPi);
            if (x == 310) wave.startNewSubPath((float) x, y); else wave.lineTo((float) x, y);
        }
        g.setColour((layer % 2 == 0 ? accent : sea).withAlpha(0.55f - 0.1f * (float) layer));
        g.strokePath(wave, juce::PathStrokeType(1.3f));
    }

    g.setColour(text);
    g.setFont(juce::FontOptions(27.f));
    g.drawText("THIS  LUCID  SHELL", 20, 18, 270, 30, juce::Justification::left);
    g.setColour(dim);
    g.setFont(juce::FontOptions(12.f));
    g.drawText("dream pad + sample synthesizer", 21, 49, 220, 16, juce::Justification::left);

    for (const auto& group : groups)
    {
        g.setColour(panel.withAlpha(0.85f));
        g.fillRoundedRectangle(group.area.toFloat(), 10.f);
        g.setColour(line);
        g.drawRoundedRectangle(group.area.toFloat().reduced(0.5f), 10.f, 1.f);
        g.setColour(accent);
        g.setFont(juce::FontOptions(11.f));
        g.drawText(group.title, group.area.getX() + 12, group.area.getY() + 7, group.area.getWidth() - 24, 14, juce::Justification::left);
    }


    // the loaded recording
    g.setColour(ink);
    g.fillRoundedRectangle(waveArea.toFloat(), 6.f);
    const auto data = processor.getSample();
    if (data != nullptr && ! data->l.empty())
    {
        g.setColour(sea.withAlpha(0.8f));
        const size_t size = data->l.size();
        for (int x = 0; x < waveArea.getWidth(); ++x)
        {
            const size_t a = size * (size_t) x / (size_t) waveArea.getWidth(), b = size * (size_t) (x + 1) / (size_t) waveArea.getWidth();
            float peak = 0;
            for (size_t i = a; i < b; i += 8) peak = juce::jmax(peak, std::abs(data->l[i]));
            g.drawVerticalLine(waveArea.getX() + x, (float) waveArea.getCentreY() - peak * 36.f, (float) waveArea.getCentreY() + peak * 36.f + 1.f);
        }
        const float at = processor.apvts.getRawParameterValue("smpPos")->load();
        g.setColour(accent);
        g.fillRect((float) waveArea.getX() + at * (float) (waveArea.getWidth() - 2), (float) waveArea.getY(), 2.f, (float) waveArea.getHeight());
        g.setColour(text);
        g.setFont(juce::FontOptions(11.f));
        g.drawText(processor.getSampleName(), waveArea.reduced(6, 2), juce::Justification::topLeft);
    }
    else
    {
        g.setColour(dim);
        g.setFont(juce::FontOptions(13.f));
        g.drawText(message.isNotEmpty() ? message : "Drop an audio file here  (Dub Chord mode works without one)",
                   waveArea, juce::Justification::centred);
    }

    // the shape of each LFO
    for (int n = 0; n < 2; ++n)
    {
        const auto area = shapeArea[n].toFloat().reduced(2.f, 16.f);
        const int shape = (int) processor.apvts.getRawParameterValue(n == 0 ? "lfo1Shape" : "lfo2Shape")->load();
        juce::Path path;
        for (int x = 0; x <= 60; ++x)
        {
            const float ph = juce::jmin(0.999f, (float) x / 60.f);
            float v = std::sin(ph * juce::MathConstants<float>::twoPi);
            static const float steps[] = { 0.3f, -0.7f, 0.8f, -0.1f, -0.9f, 0.5f };
            if (shape == 1) v = 1.f - 4.f * std::abs(std::fmod(ph + 0.25f, 1.f) - 0.5f);
            if (shape == 2) v = 2.f * ph - 1.f;
            if (shape == 3) v = 1.f - 2.f * ph;
            if (shape == 4) v = ph < 0.5f ? 1.f : -1.f;
            if (shape == 5) v = steps[(int) (ph * 6.f)];
            if (shape == 6) v = std::sin(ph * 11.f) * 0.6f + std::sin(ph * 23.f) * 0.35f;
            if (shape >= 7 && data != nullptr)
                v = (shape == 7 ? data->contour : data->cycle)[(size_t) (ph * (float) nm::kShapePoints)];
            const float px = area.getX() + ph * area.getWidth(), py = area.getCentreY() - v * area.getHeight() * 0.5f;
            if (x == 0) path.startNewSubPath(px, py); else path.lineTo(px, py);
        }
        g.setColour(accent);
        g.strokePath(path, juce::PathStrokeType(1.6f));
    }
}

void ShellEditor::addKnob(int param)
{
    auto knob = std::make_unique<Knob>();
    auto& s = knob->slider;
    s.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
    addAndMakeVisible(s);
    s.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 72, 16);
    knob->attachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(processor.apvts, nm::kParams[param].id, s);
    knob->name.setText(nm::kParams[param].name, juce::dontSendNotification);
    knob->name.setJustificationType(juce::Justification::centred);
    knob->name.setFont(juce::FontOptions(12.5f));
    knob->name.setMinimumHorizontalScale(0.8f);
    addAndMakeVisible(knob->name);
    knobs[(size_t) param] = std::move(knob);
}

void ShellEditor::addChoice(int param, const juce::String& title)
{
    auto c = std::make_unique<Choice>();
    c->box.addItemList(juce::StringArray::fromTokens(nm::choiceNames(param), "|", ""), 1);
    c->attachment = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(processor.apvts, nm::kParams[param].id, c->box);
    c->name.setText(title, juce::dontSendNotification);
    c->name.setFont(juce::FontOptions(12.f));
    addAndMakeVisible(c->box);
    addAndMakeVisible(c->name);
    choices[(size_t) param] = std::move(c);
}

void ShellEditor::load(const juce::File& file)
{
    message = processor.loadSample(file) ? juce::String() : "Could not read this file";
    repaint();
}

bool ShellEditor::isInterestedInFileDrag(const juce::StringArray& files)
{
    return files.size() > 0 && juce::File(files[0]).hasFileExtension("wav;aif;aiff;mp3;m4a;flac");
}

void ShellEditor::filesDropped(const juce::StringArray& files, int, int) { load(juce::File(files[0])); }

void ShellEditor::resized()
{
    using namespace nm;
    previous.setBounds(682, 26, 30, 30);
    presetBox.setBounds(718, 26, 190, 30);
    next.setBounds(914, 26, 30, 30);

    for (const auto& group : groups)
    {
        const auto inner = group.area.reduced(4).withTrimmedTop(20);
        const int rows = ((int) group.params.size() + group.columns - 1) / group.columns;
        for (int i = 0; i < (int) group.params.size(); ++i)
        {
            const int w = inner.getWidth() / group.columns, h = inner.getHeight() / rows;
            auto cell = juce::Rectangle<int>(inner.getX() + (i % group.columns) * w, inner.getY() + (i / group.columns) * h, w, h)
                            .withSizeKeepingCentre(w, juce::jmin(h, 94));
            auto& knob = *knobs[(size_t) group.params[(size_t) i]];
            knob.name.setBounds(cell.removeFromTop(16));
            knob.slider.setBounds(cell);
        }
    }
    keys.setBounds(16, 676, 928, 62);

    auto knobAt = [this](int param, int x, int y)
    {
        knobs[(size_t) param]->name.setBounds(x, y, 72, 16);
        knobs[(size_t) param]->slider.setBounds(x, y + 16, 72, 66);
    };
    auto choiceAt = [this](int param, juce::Rectangle<int> r)
    {
        choices[(size_t) param]->name.setBounds(r.removeFromLeft(46));
        choices[(size_t) param]->box.setBounds(r);
    };

    loadButton.setBounds(28, 476, 110, 24);
    clearButton.setBounds(144, 476, 70, 24);
    choiceAt(p_smpMode, { 248, 476, 176, 24 });
    waveArea = { 28, 506, 396, 68 };
    knobAt(p_smpLevel, 46, 578); knobAt(p_smpPos, 138, 578); knobAt(p_smpLen, 230, 578); knobAt(p_smpTune, 322, 578);

    for (int n = 0; n < 2; ++n)
    {
        const int x = n == 0 ? 454 : 708, base = n == 0 ? p_lfo1Shape : p_lfo2Shape;
        for (int i = 0; i < 3; ++i)
            choiceAt(base + i, { x, 476 + i * 28, 226, 24 });
        shapeArea[n] = { x, 570, 66, 82 };
        knobAt(base + 3, x + 74, 574);
        knobAt(base + 4, x + 152, 574);
    }
}
