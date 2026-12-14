#include "Plugin.h"
#include "Editor.h"

juce::AudioProcessorValueTreeState::ParameterLayout ShellProcessor::layout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout result;

    for (int i = 0; i < nm::kNumParams; ++i)
    {
        const auto& p = nm::kParams[i];
        const juce::ParameterID id { p.id, 1 };

        if (const char* names = nm::choiceNames(i))
        {
            result.add(std::make_unique<juce::AudioParameterChoice>(id, p.name, juce::StringArray::fromTokens(names, "|", ""), (int) p.def));
            continue;
        }

        juce::NormalisableRange<float> range(p.min, p.max, i == nm::p_smpTune ? 1.f : 0.f);
        if (p.centre != 0.f)
            range.setSkewForCentre(p.centre);

        auto text = [i](float v, int)
        {
            if (i == nm::p_cutoff)  return juce::String(juce::roundToInt(v)) + " Hz";
            if (i == nm::p_attack || i == nm::p_decay || i == nm::p_release)
                return juce::String(v, v < 1.f ? 2 : 1) + " s";
            if (i == nm::p_volume)  return juce::String(v, 1) + " dB";
            if (i == nm::p_smpTune) return juce::String(juce::roundToInt(v)) + " st";
            if (i == nm::p_lfo1Rate || i == nm::p_lfo2Rate) return juce::String(v, 2) + " Hz";
            return juce::String(juce::roundToInt(100.f * v / nm::kParams[i].max)) + " %";
        };
        result.add(std::make_unique<juce::AudioParameterFloat>(id, p.name, range, p.def,
                   juce::AudioParameterFloatAttributes().withStringFromValueFunction(text)));
    }
    return result;
}

ShellProcessor::ShellProcessor()
    : AudioProcessor(BusesProperties().withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      apvts(*this, nullptr, "LUCIDSHELL", layout())
{
    for (int i = 0; i < nm::kNumParams; ++i)
        raw[(size_t) i] = apvts.getRawParameterValue(nm::kParams[i].id);
    engine.setBuiltIn(nm::builtInSound());
}

void ShellProcessor::install(std::shared_ptr<const nm::SampleData> data, const juce::String& name, juce::MemoryBlock flac)
{
    current = data;
    sampleName = name;
    sampleFlac = std::move(flac);
    {
        const juce::ScopedLock lock(getCallbackLock());
        engine.setSample(data);
    }
    ++version;          // "data" now holds the previous recording and frees it here
}

bool ShellProcessor::decode(std::unique_ptr<juce::AudioFormatReader> reader, const juce::String& name)
{
    if (reader == nullptr || reader->sampleRate <= 0 || reader->lengthInSamples < 2048)
        return false;

    const int length = (int) juce::jmin<juce::int64>(reader->lengthInSamples, (juce::int64) (30.0 * reader->sampleRate));
    juce::AudioBuffer<float> audio(2, length);
    if (! reader->read(&audio, 0, length, 0, true, true))
        return false;

    auto data = nm::analyse({ audio.getReadPointer(0), audio.getReadPointer(0) + length },
                            { audio.getReadPointer(1), audio.getReadPointer(1) + length }, reader->sampleRate);
    if (data == nullptr)
        return false;

    juce::MemoryBlock flac;
    {
        std::unique_ptr<juce::OutputStream> stream = std::make_unique<juce::MemoryOutputStream>(flac, false);
        juce::FlacAudioFormat format;
        auto writer = format.createWriterFor(stream, juce::AudioFormatWriterOptions{}
                                                         .withSampleRate(reader->sampleRate)
                                                         .withNumChannels(2)
                                                         .withBitsPerSample(16));
        if (writer != nullptr)
            writer->writeFromAudioSampleBuffer(audio, 0, length);
    }
    install(std::move(data), name, std::move(flac));
    return true;
}

bool ShellProcessor::loadSample(const juce::File& file)
{
    juce::AudioFormatManager formats;
    formats.registerBasicFormats();
    if (! decode(std::unique_ptr<juce::AudioFormatReader>(formats.createReaderFor(file)), file.getFileName()))
        return false;

    if (auto* level = apvts.getParameter("smpLevel"))        // make the recording audible right away
        if (level->getValue() < 0.01f)
            level->setValueNotifyingHost(0.8f);
    return true;
}

void ShellProcessor::clearSample() { install(nullptr, {}, {}); }

void ShellProcessor::handle(const juce::MidiMessage& m)
{
    if (m.isNoteOn())                  engine.noteOn(m.getNoteNumber(), m.getFloatVelocity());
    else if (m.isNoteOff())            engine.noteOff(m.getNoteNumber());
    else if (m.isAllSoundOff())        engine.reset();
    else if (m.isAllNotesOff())        engine.allNotesOff();
    else if (m.isSustainPedalOn())     engine.setSustainPedal(true);
    else if (m.isSustainPedalOff())    engine.setSustainPedal(false);
    else if (m.isPitchWheel())         engine.setPitchBend(2.f * (float) (m.getPitchWheelValue() - 8192) / 8192.f);
    else if (m.isController() && m.getControllerNumber() == 1) engine.setModWheel((float) m.getControllerValue() / 127.f);
}

void ShellProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    const int length = buffer.getNumSamples();
    buffer.clear();
    if (buffer.getNumChannels() < 2)
        return;

    keyboard.processNextMidiBuffer(midi, 0, length, true);

    for (int i = 0; i < nm::kNumParams; ++i)
        engine.setParam(i, raw[(size_t) i]->load());

    if (auto* head = getPlayHead())
        if (auto pos = head->getPosition())
            engine.setTransport(pos->getBpm().orFallback(0.0),
                                pos->getIsPlaying() ? pos->getPpqPosition().orFallback(-1.0) : -1.0);

    auto* left = buffer.getWritePointer(0);
    auto* right = buffer.getWritePointer(1);
    int done = 0;

    for (const auto metadata : midi)
    {
        const int at = juce::jlimit(done, length, metadata.samplePosition);
        engine.process(left + done, right + done, at - done);
        done = at;
        handle(metadata.getMessage());
    }
    engine.process(left + done, right + done, length - done);
    level.store(juce::jmax(buffer.getMagnitude(0, 0, length), buffer.getMagnitude(1, 0, length)));
}

void ShellProcessor::setCurrentProgram(int index)
{
    if (! juce::isPositiveAndBelow(index, getNumPrograms()))
        return;

    program = index;
    const auto values = nm::presetValues(index);
    for (int i = 0; i < nm::kNumParams; ++i)
        if (auto* p = apvts.getParameter(nm::kParams[i].id))
            p->setValueNotifyingHost(p->convertTo0to1(values[(size_t) i]));
}

void ShellProcessor::getStateInformation(juce::MemoryBlock& data)
{
    auto state = apvts.copyState();
    state.setProperty("program", program, nullptr);
    if (sampleFlac.getSize() > 0)
    {
        state.setProperty("sampleName", sampleName, nullptr);
        state.setProperty("sampleData", sampleFlac.toBase64Encoding(), nullptr);
    }
    if (auto xml = state.createXml())
        copyXmlToBinary(*xml, data);
}

void ShellProcessor::setStateInformation(const void* data, int size)
{
    if (auto xml = getXmlFromBinary(data, size))
        if (xml->hasTagName(apvts.state.getType()))
        {
            const auto state = juce::ValueTree::fromXml(*xml);
            program = juce::jlimit(0, getNumPrograms() - 1, (int) state.getProperty("program", 0));
            juce::MemoryBlock flac;
            const bool hasSample = flac.fromBase64Encoding(state.getProperty("sampleData").toString()) && flac.getSize() > 0;
            const juce::String name = state.getProperty("sampleName").toString();
            auto parameters = state.createCopy();
            parameters.removeProperty("sampleData", nullptr);
            parameters.removeProperty("sampleName", nullptr);
            apvts.replaceState(parameters);

            juce::FlacAudioFormat format;
            if (! hasSample || ! decode(std::unique_ptr<juce::AudioFormatReader>(
                                   format.createReaderFor(new juce::MemoryInputStream(flac, true), true)), name))
                clearSample();
        }
}

juce::AudioProcessorEditor* ShellProcessor::createEditor() { return new ShellEditor(*this); }

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new ShellProcessor(); }
