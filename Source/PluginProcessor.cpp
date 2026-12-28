#include "PluginProcessor.h"
static const char* kArt[NUM_ART] = { "base", "apoyo", "staccato", "arpeggio" };
// IDs literales: así el hilo de audio no crea cadenas (sin reservar memoria).
static const char* kOn[NUM_ART]  = { "base_on", "apoyo_on", "staccato_on", "arpeggio_on" };
static const char* kFx[NUM_ART]  = { "base_fx", "apoyo_fx", "staccato_fx", "arpeggio_fx" };
static const char* kVol[NUM_ART] = { "base_vol", "apoyo_vol", "staccato_vol", "arpeggio_vol" };

juce::AudioProcessorValueTreeState::ParameterLayout GsfProcessor::layout()
{
    using namespace juce;
    AudioProcessorValueTreeState::ParameterLayout l;
    auto fl = [&](const String& id, float lo, float hi, float def)
    { l.add(std::make_unique<AudioParameterFloat>(ParameterID{id,1}, id, lo, hi, def)); };
    auto bo = [&](const String& id, bool def)
    { l.add(std::make_unique<AudioParameterBool>(ParameterID{id,1}, id, def)); };
    l.add(std::make_unique<AudioParameterChoice>(ParameterID{"patron",1}, "patron",
          StringArray{"Surena","Tradicional","Moderna"}, 0));
    for (int a = 0; a < NUM_ART; ++a) {
        const String n = kArt[a];
        bo(n + "_on", a == BASE); bo(n + "_fx", false); fl(n + "_vol", 0, 1, 0.8f);
    }
    bo("modo_velocity", false);
    fl("vel_baja", 1, 126, 60); fl("vel_alta", 2, 127, 105);
    fl("general", 0, 1, 0.8f); fl("swing", 0, 0.6f, 0); fl("brillo", 0.1f, 1, 0.6f);
    fl("sustain", 0.3f, 4, 1.8f); fl("afinacion", -2, 2, 0);
    fl("reverb", 0, 1, 0.35f); fl("delay", 0, 1, 0.25f); fl("chorus", 0, 1, 0.3f);
    return l;
}

GsfProcessor::GsfProcessor()
  : AudioProcessor(BusesProperties().withOutput("Salida", juce::AudioChannelSet::stereo(), true)),
    apvts(*this, nullptr, "GSF", layout())
{}

void GsfProcessor::prepareToPlay(double rate, int block)
{
    sr = rate; guitar.prepare(rate); held.fill(false); chord = {}; lastStep = -1; ppq = 0;
    juce::dsp::ProcessSpec spec { rate, (juce::uint32)block, 2 };
    chorus.prepare(spec); reverb.prepare(spec); delay.prepare(spec);
    fxBus.setSize(2, block);
}

void GsfProcessor::handle(const juce::MidiMessage& m)
{
    if (m.isNoteOn())  { held[(size_t)m.getNoteNumber()] = true;  velocity = m.getVelocity(); }
    if (m.isNoteOff()) held[(size_t)m.getNoteNumber()] = false;
    if (m.isAllNotesOff() || m.isAllSoundOff()) held.fill(false);
    const Chord c = recognise(held);
    if (!c.valid) { if (chord.valid) guitar.damp(-1); }
    else if (!chord.valid) { ppq = 0; lastStep = -1; arpIndex = 0; }
    chord = c;
}

void GsfProcessor::trigger(int a, char dir)
{
    const int third = chord.minor ? 3 : 4;
    const int shape[6] = { 0, 7, 12, 12 + third, 19, 24 };
    const float root = (float)(40 + (chord.root + 8) % 12) + p("afinacion");
    const float gain = p(kVol[a]) * (0.35f + 0.65f * (float)velocity / 127.0f) * 0.3f;
    const float bright = p("brillo"), sus = p("sustain");
    const bool fx = p(kFx[a]) > 0.5f;
    guitar.damp(a);
    if (a == ARPEGGIO) {
        static const int order[8] = { 0, 2, 3, 4, 5, 4, 3, 2 };
        guitar.pluck(root + (float)shape[order[arpIndex++ % 8]], gain, sus, bright, 0, a, fx);
        return;
    }
    const int first = a == APOYO ? 3 : (a == STACCATO ? 2 : 0);
    const float t60 = a == STACCATO ? 0.12f : (a == APOYO ? sus * 0.4f : sus);
    for (int s = first; s < 6; ++s) {
        const int order = dir == 'U' ? 5 - s : s - first;
        guitar.pluck(root + (float)shape[s], gain * (dir == 'U' ? 0.75f : 1.0f),
                     t60, bright, (int)(order * 0.009 * sr), a, fx);
    }
}

void GsfProcessor::processBlock(juce::AudioBuffer<float>& out, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    const int len = out.getNumSamples();
    out.clear(); fxBus.clear();
    double bpm = 120.0;
    if (auto* head = getPlayHead())
        if (auto pos = head->getPosition()) {
            if (auto b = pos->getBpm()) bpm = *b;
            if (pos->getIsPlaying()) if (auto q = pos->getPpqPosition()) ppq = *q;
        }
    const double inc = bpm / (60.0 * sr);
    auto it = midi.cbegin();
    for (int i = 0; i < len; ++i, ppq += inc) {
        while (it != midi.cend() && (*it).samplePosition <= i) { handle((*it).getMessage()); ++it; }
        const double s = juce::jmax(0.0, ppq * 4.0);
        const long pair = (long)(s / 2.0);
        const long step = pair * 2 + (s - (double)pair * 2.0 >= 1.0 + p("swing") ? 1 : 0);
        if (chord.valid && step != lastStep) {
            lastStep = step;
            const bool byVel = p("modo_velocity") > 0.5f;
            const int velArt = velocity < p("vel_baja") ? APOYO : (velocity >= p("vel_alta") ? STACCATO : BASE);
            for (int a = 0; a < NUM_ART; ++a) {
                // Pads: notas MIDI 24-27 fuerzan BASE, APOYO, STACCATO, ARPEGGIO
                const bool active = held[(size_t)(24 + a)]
                    || (byVel ? a == velArt : p(kOn[a]) > 0.5f);
                const char c = stepAt((int)p("patron"), a, step);
                if (active && c != '.') trigger(a, c);
            }
        }
        float dry = 0, wet = 0;
        guitar.render(dry, wet);
        for (int ch = 0; ch < 2; ++ch) { out.setSample(ch, i, dry); fxBus.setSample(ch, i, wet); }
    }
    // Efectos solo sobre el bus FX; las colas siguen al cambiar a DRY.
    juce::dsp::AudioBlock<float> block(fxBus.getArrayOfWritePointers(), 2, (size_t)len);
    juce::dsp::ProcessContextReplacing<float> ctx(block);
    chorus.setRate(0.8f); chorus.setDepth(0.25f); chorus.setCentreDelay(8.0f);
    chorus.setFeedback(0.0f); chorus.setMix(p("chorus"));
    chorus.process(ctx);
    const float time = (float)juce::jmin(767000.0, sr * 60.0 / bpm * 0.75), mix = p("delay");
    for (int ch = 0; ch < 2; ++ch)
        for (int i = 0; i < len; ++i) {
            const float in = fxBus.getSample(ch, i), d = delay.popSample(ch, time);
            delay.pushSample(ch, in + d * 0.35f);
            fxBus.setSample(ch, i, in + d * mix);
        }
    juce::dsp::Reverb::Parameters rv;
    rv.wetLevel = p("reverb") * 0.5f; rv.dryLevel = 1.0f - p("reverb") * 0.3f; rv.roomSize = 0.6f;
    reverb.setParameters(rv); reverb.process(ctx);
    for (int ch = 0; ch < 2; ++ch) {
        out.addFrom(ch, 0, fxBus, ch, 0, len);
        out.applyGain(ch, 0, len, p("general"));
    }
}

void GsfProcessor::getStateInformation(juce::MemoryBlock& data)
{ if (auto xml = apvts.copyState().createXml()) copyXmlToBinary(*xml, data); }

void GsfProcessor::setStateInformation(const void* data, int size)
{
    if (auto xml = getXmlFromBinary(data, size))
        if (xml->hasTagName(apvts.state.getType())) apvts.replaceState(juce::ValueTree::fromXml(*xml));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new GsfProcessor(); }
