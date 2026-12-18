#include "PluginProcessor.h"
#include "PluginEditor.h"

using namespace juce;

//==============================================================================
// Presets de fabrica (valores reales de cada parametro)
namespace
{
    struct PresetDef
    {
        const char* name;
        std::vector<std::pair<const char*, float>> values;
    };

    const std::vector<PresetDef>& presets()
    {
        static const std::vector<PresetDef> list = {
            { "Init - Classic Ensemble", {} },
            { "Violins - Soft Legato",
              { { "section", 0 }, { "mood", 0 }, { "legato", 1 }, { "attack", 180 }, { "release", 900 }, { "revVol", 0.45f } } },
            { "Violins - Epic Sustain",
              { { "section", 0 }, { "mood", 2 }, { "attack", 120 }, { "release", 1400 }, { "revVol", 0.5f }, { "dblAmt", 0.7f } } },
            { "Violas - Warm Portamento",
              { { "section", 1 }, { "mood", 1 }, { "porta", 1 }, { "legatoTime", 260 }, { "attack", 90 }, { "release", 800 } } },
            { "Celli - Leg Slur",
              { { "section", 2 }, { "mono", 1 }, { "legato", 1 }, { "attack", 70 }, { "release", 600 } } },
            { "Basses - Deep Pulse",
              { { "section", 3 }, { "mood", 2 }, { "attack", 30 }, { "decay", 250 }, { "sustain", -6 }, { "release", 250 }, { "revVol", 0.25f } } },
            { "Intimate Con Sordino",
              { { "mood", 0 }, { "sordino", 1 }, { "attack", 140 }, { "mic1", 0.9f }, { "mic2", 0.7f }, { "mic5", 0.2f }, { "mic6", 0.0f }, { "revVol", 0.2f } } },
            { "Cinematic Pad",
              { { "mood", 2 }, { "attack", 900 }, { "release", 2500 }, { "revVol", 0.6f }, { "revSize", 0.9f }, { "dblAmt", 0.9f } } },
            { "Short Stabs",
              { { "attack", 5 }, { "decay", 180 }, { "sustain", -18 }, { "release", 120 }, { "revVol", 0.25f } } },
            { "Violins - Staccato",
              { { "artic", 1 }, { "mood", 1 }, { "revVol", 0.3f } } },
            { "Violins - Pizzicato",
              { { "artic", 2 }, { "mood", 1 }, { "revVol", 0.3f }, { "mic1", 0.8f } } },
            { "Violins - Tremolo",
              { { "artic", 3 }, { "mood", 2 }, { "attack", 80 }, { "release", 700 }, { "revVol", 0.45f } } },
            { "Wide Hall Ensemble",
              { { "mood", 1 }, { "attack", 110 }, { "mic1", 0.3f }, { "mic2", 0.2f }, { "mic3", 0.4f },
                { "mic4", 0.6f }, { "mic5", 0.8f }, { "mic6", 0.7f }, { "revVol", 0.55f }, { "revSize", 0.85f } } }
        };
        return list;
    }

    // "Violin_C#3.wav" -> 61, "Cello 48.wav" -> 48
    int parseNoteFromName (const String& name)
    {
        if (name.isNotEmpty() && name.containsOnly ("0123456789"))
        {
            const int v = name.getIntValue();
            return (v >= 0 && v <= 127) ? v : -1;
        }

        static const std::regex re (R"((?:^|[^A-Za-z])([A-Ga-g])([#b]?)(-?\d)(?![0-9]))");
        const std::string s = name.toStdString();
        int found = -1;

        for (std::sregex_iterator it (s.begin(), s.end(), re), end; it != end; ++it)
        {
            static const int semis[7] = { 9, 11, 0, 2, 4, 5, 7 }; // A B C D E F G
            const int letter = std::toupper ((unsigned char) (*it)[1].str()[0]) - 'A';
            int semi = semis[letter];
            const std::string acc = (*it)[2].str();
            if (acc == "#") ++semi;
            if (acc == "b") --semi;
            const int octave = std::stoi ((*it)[3].str());
            found = (octave + 1) * 12 + semi;
        }
        return (found >= 0 && found <= 127) ? found : -1;
    }
}

//==============================================================================
DragonProcessor::DragonProcessor()
    : AudioProcessor (BusesProperties().withOutput ("Output", AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "DRAGON", DragonParams::createLayout())
{
}

DragonProcessor::~DragonProcessor()
{
    loadPool.removeAllJobs (true, 4000);
}

bool DragonProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    return layouts.getMainOutputChannelSet() == AudioChannelSet::stereo();
}

void DragonProcessor::prepareToPlay (double sr, int)
{
    currentSampleRate = sr;
    engine.prepare (sr);
    fx.prepare (sr);
}

//==============================================================================
EngineParams DragonProcessor::readEngineParams() const
{
    auto g = [this] (const char* id) { return apvts.getRawParameterValue (id)->load(); };

    EngineParams p;
    p.mood    = (int) g ("mood");
    p.section = (int) g ("section");
    p.artic   = (int) g ("artic");
    p.porta   = g ("porta")   > 0.5f;
    p.legato  = g ("legato")  > 0.5f;
    p.mono    = g ("mono")    > 0.5f;
    p.sordino = g ("sordino") > 0.5f;
    p.trails  = g ("trails")  > 0.5f;
    p.legatoMs = g ("legatoTime");
    p.sens     = g ("sens");
    p.curve    = g ("curve");
    p.attackMs = g ("attack");
    p.holdMs   = g ("hold");
    p.decayMs  = g ("decay");
    const float sdb = g ("sustain");
    p.sustainGain = sdb <= -59.9f ? 0.0f : Decibels::decibelsToGain (sdb);
    p.releaseMs = g ("release");
    p.transposeSemis = g ("transpose");
    p.fineCents = g ("fine");
    return p;
}

DragonFx::Params DragonProcessor::readFxParams() const
{
    auto g = [this] (const char* id) { return apvts.getRawParameterValue (id)->load(); };

    DragonFx::Params p;
    p.mic[0] = g ("mic1"); p.mic[1] = g ("mic2"); p.mic[2] = g ("mic3");
    p.mic[3] = g ("mic4"); p.mic[4] = g ("mic5"); p.mic[5] = g ("mic6");
    p.dblOn = g ("dblOn") > 0.5f;
    p.dblL = g ("dblL") > 0.5f;
    p.dblR = g ("dblR") > 0.5f;
    p.dblAmt = g ("dblAmt");
    p.revOn = g ("revOn") > 0.5f;
    p.revPreMs = g ("revPre");
    p.revWidth = g ("revWidth");
    p.revSize = g ("revSize");
    p.revVol = g ("revVol");
    p.lcHz = g ("revLC");
    p.hcHz = g ("revHC");
    const float gdb = g ("gain");
    p.gain = gdb <= -59.9f ? 0.0f : Decibels::decibelsToGain (gdb);
    p.pan = g ("pan");
    return p;
}

//==============================================================================
void DragonProcessor::processBlock (AudioBuffer<float>& buffer, MidiBuffer& midi)
{
    ScopedNoDenormals noDenormals;
    const auto t0 = Time::getHighResolutionTicks();

    const int n = buffer.getNumSamples();
    buffer.clear();
    if (buffer.getNumChannels() < 2) return;

    // Teclado en pantalla -> MIDI
    keyboardState.processNextMidiBuffer (midi, 0, n, true);

    if (bankChanged.exchange (false))
    {
        const SpinLock::ScopedLockType sl (bankLock);
        engine.setBank (pendingBank);
    }

    engine.setParams (readEngineParams());

    int pos = 0;
    for (const auto metadata : midi)
    {
        const auto msg = metadata.getMessage();
        const int sp = jlimit (0, n, metadata.samplePosition);

        if (sp > pos)
        {
            engine.render (buffer, pos, sp - pos);
            pos = sp;
        }

        if (msg.isNoteOn())               engine.noteOn (msg.getNoteNumber(), msg.getFloatVelocity());
        else if (msg.isNoteOff())         engine.noteOff (msg.getNoteNumber());
        else if (msg.isController())      engine.controller (msg.getControllerNumber(), msg.getControllerValue());
        else if (msg.isPitchWheel())      engine.pitchWheel (msg.getPitchWheelValue());
        else if (msg.isAllNotesOff() || msg.isAllSoundOff()) engine.allNotesOff (false);
    }
    if (pos < n)
        engine.render (buffer, pos, n - pos);

    // Microfonos + stereo double + reverb + master
    const auto fxParams = readFxParams();
    float pkL = 0.0f, pkR = 0.0f;
    for (int s = 0; s < n; s += DragonFx::chunk)
        fx.process (buffer, s, jmin (DragonFx::chunk, n - s), fxParams, pkL, pkR);

    peakL.store (jmax (peakL.load(), pkL));
    peakR.store (jmax (peakR.load(), pkR));
    voiceCount.store (engine.getActiveVoices());

    const double sec = Time::highResolutionTicksToSeconds (Time::getHighResolutionTicks() - t0);
    const float load = (float) (sec / ((double) n / currentSampleRate));
    cpuLoad.store (cpuLoad.load() * 0.9f + load * 0.1f);
}

//==============================================================================
const StringArray& DragonProcessor::getPresetNames()
{
    static const StringArray names = []
    {
        StringArray s;
        for (auto& p : presets()) s.add (p.name);
        return s;
    }();
    return names;
}

void DragonProcessor::applyPreset (int index)
{
    const auto& list = presets();
    if (index < 0 || index >= (int) list.size()) return;

    for (auto* p : getParameters())
        if (auto* rp = dynamic_cast<RangedAudioParameter*> (p))
            rp->setValueNotifyingHost (rp->getDefaultValue());

    for (auto& kv : list[(size_t) index].values)
        if (auto* rp = apvts.getParameter (kv.first))
            rp->setValueNotifyingHost (rp->convertTo0to1 (kv.second));

    currentPreset.store (index);
}

//==============================================================================
void DragonProcessor::publishBank (std::shared_ptr<const SampleBank> bank, const String& info)
{
    {
        const SpinLock::ScopedLockType sl (bankLock);
        pendingBank = std::move (bank);
    }
    bankChanged.store (true);

    const ScopedLock sl (infoLock);
    sampleInfo = info;
}

void DragonProcessor::loadSampleFolder (const File& folder)
{
    {
        const ScopedLock sl (infoLock);
        samplePath = folder.getFullPathName();
        sampleInfo = "Loading samples...";
    }
    loadPool.addJob ([this, folder] { loadSampleFolderBlocking (folder); });
}

void DragonProcessor::clearSamples()
{
    {
        const ScopedLock sl (infoLock);
        samplePath = {};
    }
    publishBank (nullptr, "Built-in strings engine");
}

void DragonProcessor::loadSampleFolderBlocking (const File& folder)
{
    AudioFormatManager fm;
    fm.registerBasicFormats();

    auto bank = std::make_shared<SampleBank>();

    for (auto& f : folder.findChildFiles (File::findFiles, true, "*.wav;*.aif;*.aiff;*.flac"))
    {
        const int note = parseNoteFromName (f.getFileNameWithoutExtension());
        if (note < 0) continue;

        std::unique_ptr<AudioFormatReader> reader (fm.createReaderFor (f));
        if (reader == nullptr || reader->lengthInSamples <= 0 || reader->lengthInSamples > (int64) (90.0 * reader->sampleRate))
            continue;

        auto z = std::make_unique<SampleZone>();
        const int len = (int) reader->lengthInSamples;
        z->data.setSize ((int) jmin (2u, reader->numChannels), len);
        reader->read (&z->data, 0, len, 0, true, true);
        z->sampleRate = reader->sampleRate;
        z->rootNote = note;

        if ((double) len > 1.5 * reader->sampleRate)   // sostenidos: loop en la parte central
        {
            z->loopStart = (int) (len * 0.35);
            z->loopEnd   = (int) (len * 0.92);
        }
        bank->zones.push_back (std::move (z));
    }

    if (bank->empty())
        publishBank (nullptr, "No valid samples found (name files like C3.wav, A#2.wav or 60.wav)");
    else
    {
        const int count = (int) bank->zones.size();
        publishBank (std::move (bank), "Samples: " + String (count) + " zones loaded");
    }
}

String DragonProcessor::getSampleInfo() const
{
    const ScopedLock sl (infoLock);
    return sampleInfo;
}

//==============================================================================
void DragonProcessor::getStateInformation (MemoryBlock& dest)
{
    auto state = apvts.copyState();
    state.setProperty ("preset", currentPreset.load(), nullptr);
    {
        const ScopedLock sl (infoLock);
        state.setProperty ("samplePath", samplePath, nullptr);
    }
    if (auto xml = state.createXml())
        copyXmlToBinary (*xml, dest);
}

void DragonProcessor::setStateInformation (const void* data, int size)
{
    if (auto xml = getXmlFromBinary (data, size))
    {
        if (xml->hasTagName (apvts.state.getType()))
        {
            auto tree = ValueTree::fromXml (*xml);
            currentPreset.store ((int) tree.getProperty ("preset", 0));
            const String path = tree.getProperty ("samplePath", "").toString();
            apvts.replaceState (tree);

            if (path.isNotEmpty() && File (path).isDirectory())
                loadSampleFolder (File (path));
        }
    }
}

AudioProcessorEditor* DragonProcessor::createEditor() { return new DragonEditor (*this); }

AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new DragonProcessor(); }
