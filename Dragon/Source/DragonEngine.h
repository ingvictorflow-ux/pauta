#pragma once
#include "Common.h"

//==============================================================================
// Muestras opcionales del usuario (carpeta de WAV nombrados por nota: C3.wav, A#2.wav ...)
struct SampleZone
{
    juce::AudioBuffer<float> data;
    double sampleRate = 44100.0;
    int rootNote = 60;
    int loopStart = -1, loopEnd = -1;
};

struct SampleBank
{
    std::vector<std::unique_ptr<SampleZone>> zones;

    const SampleZone* find (int note) const
    {
        const SampleZone* best = nullptr;
        int bestDist = 100000;
        for (auto& z : zones)
        {
            const int d = std::abs (z->rootNote - note);
            if (d < bestDist) { bestDist = d; best = z.get(); }
        }
        return best;
    }

    bool empty() const { return zones.empty(); }
};

//==============================================================================
struct EngineParams
{
    int mood = 1, section = 0, artic = 0;
    bool porta = false, legato = false, mono = false, sordino = false, trails = true;
    float legatoMs = 220.f, sens = 0.5f, curve = 0.f;
    float attackMs = 60.f, holdMs = 0.f, decayMs = 400.f, sustainGain = 1.f, releaseMs = 700.f;
    float transposeSemis = 0.f, fineCents = 0.f;
};

//==============================================================================
class DragonEngine
{
public:
    static constexpr int maxVoices = 32;

    void prepare (double sr) { sampleRate = sr; allNotesOff (true); }
    void setParams (const EngineParams& p) { params = p; }
    void setBank (std::shared_ptr<const SampleBank> b) { allNotesOff (true); bank = std::move (b); }

    int getActiveVoices() const
    {
        int n = 0;
        for (auto& v : voices) if (v.active) ++n;
        return n;
    }

    //--------------------------------------------------------------------------
    void noteOn (int note, float velocity)
    {
        heldNotes.removeFirstMatchingValue (note);
        heldNotes.add (note);

        const bool line = isLineMode();

        if (line && lineVoice >= 0)
        {
            auto& cur = voices[(size_t) lineVoice];
            if (cur.active && ! cur.releasing && heldNotes.size() > 1)
            {
                glideTo (cur, note);       // legato: no se re-dispara la envolvente
                return;
            }
        }

        const int idx = allocVoice();
        startVoice (voices[(size_t) idx], note, velocity);
        lineVoice = line ? idx : -1;
    }

    void noteOff (int note)
    {
        heldNotes.removeFirstMatchingValue (note);

        if (isLineMode())
        {
            if (lineVoice >= 0)
            {
                auto& cur = voices[(size_t) lineVoice];
                if (cur.active && ! cur.releasing && cur.note == note)
                {
                    if (! heldNotes.isEmpty())
                        glideTo (cur, heldNotes.getLast());   // vuelve a la nota anterior que sigue pulsada
                    else
                        releaseVoice (cur);
                }
            }
            return;
        }

        for (auto& v : voices)
            if (v.active && ! v.releasing && v.note == note)
            {
                if (sustainPedal) v.pedalHold = true;
                else releaseVoice (v);
            }
    }

    void controller (int cc, int value)
    {
        const float n = (float) value / 127.0f;
        switch (cc)
        {
            case 1:  ccMod = n; break;                       // Modulation wheel = dinamica
            case 5:  ccLegato = n; hasLegatoCC = true; break;
            case 7:  ccVol = n; break;
            case 10: ccPan = n * 2.0f - 1.0f; break;
            case 11: ccExpr = n; break;
            case 15: ccSordino = value >= 64; break;
            case 22: ccMono = value >= 64; break;
            case 64:
                sustainPedal = value >= 64;
                if (! sustainPedal)
                    for (auto& v : voices)
                        if (v.active && v.pedalHold) { v.pedalHold = false; releaseVoice (v); }
                break;
            case 120: case 123: allNotesOff (false); break;
            default: break;
        }
    }

    void pitchWheel (int value) { bendSemis = ((float) value - 8192.0f) / 8192.0f * 2.0f; }

    void allNotesOff (bool immediate)
    {
        for (auto& v : voices)
        {
            if (! v.active) continue;
            if (immediate) v.active = false;
            else releaseVoice (v);
        }
        heldNotes.clear();
        lineVoice = -1;
        sustainPedal = false;
    }

    //--------------------------------------------------------------------------
    // Renderiza (suma) en el buffer estereo
    void render (juce::AudioBuffer<float>& buf, int start, int num)
    {
        float* L = buf.getWritePointer (0, start);
        float* R = buf.getWritePointer (1, start);

        int done = 0;
        while (done < num)
        {
            const int n = juce::jmin (32, num - done);
            updateControl();
            for (auto& v : voices)
                if (v.active)
                    renderVoice (v, L + done, R + done, n);
            done += n;
        }
    }

private:
    struct Voice
    {
        enum Stage { Attack, Hold, Decay, Sustain, Release };

        bool active = false, releasing = false, pedalHold = false;
        int note = -1, artic = 0;
        float vel = 1.0f;
        uint32_t order = 0;

        float freq = 440.f, targetFreq = 440.f, glideCoef = 1.f;
        double ph[3] = { 0, 0, 0 };

        Stage stage = Attack;
        float env = 0.f, relInc = 0.f;
        int holdLeft = 0;

        float lp1[2] = { 0, 0 }, lp2[2] = { 0, 0 };
        double age = 0.0;

        double samplePos = 0.0;
        const SampleZone* zone = nullptr;
    };

    struct Ctl
    {
        float attackInc = 0.01f, decayDec = 0.f, sus = 1.f, curveExp = 1.f;
        int holdSamples = 0;
        bool useCurve = false;
        float ratio = 1.f, dynGain = 1.f, bright = 1.f, vibDepth = 8.f, noiseAmt = 0.004f;
        float panL = 1.f, panR = 1.f;
        double detuneMul[3] = { 1, 1, 1 };
    };

    //--------------------------------------------------------------------------
    static float noteToHz (float n) { return 440.0f * std::pow (2.0f, (n - 69.0f) / 12.0f); }

    static float polyBlep (float t, float dt)
    {
        if (t < dt)         { t /= dt; return t + t - t * t - 1.0f; }
        if (t > 1.0f - dt)  { t = (t - 1.0f) / dt; return t * t + t + t + 1.0f; }
        return 0.0f;
    }

    bool isLineMode() const
    {
        const bool sustained = params.artic == 0 || params.artic == 3;   // staccato/pizz siempre polifonicos
        return sustained && (params.porta || params.legato || params.mono || ccMono);
    }
    bool isSordino() const  { return params.sordino || ccSordino; }

    int allocVoice()
    {
        for (int i = 0; i < maxVoices; ++i)
            if (! voices[(size_t) i].active) return i;

        int best = 0; uint32_t bestOrder = 0xffffffffu; bool bestRel = false;
        for (int i = 0; i < maxVoices; ++i)
        {
            const auto& v = voices[(size_t) i];
            const bool better = (v.releasing && ! bestRel) || (v.releasing == bestRel && v.order < bestOrder);
            if (better) { best = i; bestOrder = v.order; bestRel = v.releasing; }
        }
        return best;
    }

    void startVoice (Voice& v, int note, float vel)
    {
        v = Voice();
        v.active = true;
        v.note = note;
        v.artic = params.artic;
        v.vel = vel;
        v.order = ++orderCounter;
        v.freq = v.targetFreq = noteToHz ((float) note);
        v.zone = bank != nullptr ? bank->find (note) : nullptr;
        for (auto& p : v.ph) p = rng.nextDouble();
        v.stage = Voice::Attack;
    }

    void glideTo (Voice& v, int note)
    {
        v.note = note;
        v.targetFreq = noteToHz ((float) note);

        float ms = params.porta ? params.legatoMs : (params.legato ? 40.0f : 14.0f);
        if (hasLegatoCC) ms *= 0.2f + 1.6f * ccLegato;
        v.glideCoef = 1.0f - std::exp (-4.0f / std::max (1.0f, ms * 0.001f * (float) sampleRate));

        if (v.zone != nullptr && bank != nullptr)
        {
            auto* z = bank->find (note);
            if (z != nullptr && z != v.zone
                && std::abs (z->rootNote - note) + 4 <= std::abs (v.zone->rootNote - note))
            {
                v.samplePos *= (double) z->data.getNumSamples() / (double) juce::jmax (1, v.zone->data.getNumSamples());
                v.zone = z;
            }
        }
    }

    void releaseVoice (Voice& v)
    {
        if (v.env <= 0.0001f) { v.active = false; return; }
        const float relMs = params.trails ? params.releaseMs : juce::jmin (params.releaseMs, 80.0f);
        v.releasing = true;
        v.stage = Voice::Release;
        v.relInc = v.env / std::max (1.0f, relMs * 0.001f * (float) sampleRate);
    }

    void updateControl()
    {
        dynSm  += (ccMod  - dynSm)  * 0.2f;
        exprSm += (ccExpr - exprSm) * 0.2f;
        volSm  += (ccVol  - volSm)  * 0.2f;
        panSm  += (ccPan  - panSm)  * 0.2f;

        const float sr = (float) sampleRate;

        ctl.attackInc    = 1.0f / std::max (1.0f, params.attackMs * 0.001f * sr);
        ctl.holdSamples  = (int) (params.holdMs * 0.001f * sr);
        ctl.sus          = params.sustainGain;
        ctl.decayDec     = (1.0f - ctl.sus) / std::max (1.0f, params.decayMs * 0.001f * sr);
        ctl.useCurve     = std::abs (params.curve) > 0.01f;
        ctl.curveExp     = std::pow (2.0f, params.curve * 2.0f);
        ctl.ratio        = std::pow (2.0f, (params.transposeSemis + params.fineCents * 0.01f + bendSemis) / 12.0f);
        ctl.dynGain      = std::pow (0.2f + 0.8f * dynSm, 1.5f);

        static const float moodBright[3] = { 0.55f, 1.0f, 1.6f };
        static const float secBright[4]  = { 1.0f, 0.8f, 0.6f, 0.45f };
        static const float secSpread[4]  = { 1.0f, 0.9f, 0.8f, 0.7f };

        const int mood = juce::jlimit (0, 2, params.mood);
        const int sec  = juce::jlimit (0, 3, params.section);

        ctl.bright   = moodBright[mood] * secBright[sec] * (isSordino() ? 0.45f : 1.0f);
        ctl.vibDepth = (mood == 2 ? 14.0f : mood == 0 ? 5.0f : 9.0f) * (isSordino() ? 0.6f : 1.0f);

        const float spread = 10.0f * secSpread[sec] * (mood == 2 ? 1.4f : mood == 0 ? 0.7f : 1.0f);
        ctl.detuneMul[0] = std::pow (2.0, -spread / 1200.0);
        ctl.detuneMul[1] = 1.0;
        ctl.detuneMul[2] = std::pow (2.0, spread / 1200.0);

        const float ang = (panSm + 1.0f) * juce::MathConstants<float>::pi * 0.25f;
        ctl.panL = std::cos (ang) * 1.41421356f;
        ctl.panR = std::sin (ang) * 1.41421356f;
    }

    void renderVoice (Voice& v, float* L, float* R, int n)
    {
        const float sr = (float) sampleRate;

        // Articulaciones: staccato y pizzicato son notas cortas con envolvente propia
        const bool shortNote = v.artic == 1 || v.artic == 2;
        float attackInc = ctl.attackInc, decayDec = ctl.decayDec, sus = ctl.sus, curveExp = ctl.curveExp;
        int holdSamples = ctl.holdSamples;
        bool useCurve = ctl.useCurve;
        if (shortNote)
        {
            attackInc = 1.0f / std::max (1.0f, (v.artic == 1 ? 0.006f : 0.001f) * sr);
            holdSamples = 0;
            sus = 0.0f;
            decayDec = 1.0f / (sr * (v.artic == 1 ? 0.18f + 0.12f * v.vel : 0.55f + 0.35f * v.vel));
            useCurve = true;
            curveExp = v.artic == 2 ? 2.2f : 1.4f;
        }
        const double tremBase = v.age;

        const float vibRamp = juce::jlimit (0.0f, 1.0f, ((float) v.age - 0.35f) / 0.9f);
        const float vibCents = (shortNote ? 0.0f : ctl.vibDepth) * vibRamp * std::sin (juce::MathConstants<float>::twoPi * 5.2f * (float) v.age);
        const float vibMul = std::pow (2.0f, vibCents / 1200.0f);

        float cutoff = (450.0f + 7200.0f * dynSm) * ctl.bright * (0.7f + 0.6f * v.vel);
        if (v.zone != nullptr) cutoff *= 4.0f;
        cutoff = juce::jlimit (150.0f, 0.45f * sr, cutoff);
        const float a = 1.0f - std::exp (-juce::MathConstants<float>::twoPi * cutoff / sr);

        const float velGain = juce::jmap (params.sens, 1.0f, v.vel);
        const float g = velGain * ctl.dynGain * exprSm * volSm * 0.30f;

        const SampleZone* z = v.zone;
        const float* d0 = nullptr; const float* d1 = nullptr;
        int len = 0; double zoneHz = 440.0;
        if (z != nullptr)
        {
            len = z->data.getNumSamples();
            d0 = z->data.getReadPointer (0);
            d1 = z->data.getNumChannels() > 1 ? z->data.getReadPointer (1) : d0;
            zoneHz = (double) noteToHz ((float) z->rootNote);
        }

        for (int i = 0; i < n; ++i)
        {
            v.freq += (v.targetFreq - v.freq) * v.glideCoef;

            // ---- envolvente
            switch (v.stage)
            {
                case Voice::Attack:
                    v.env += attackInc;
                    if (v.env >= 1.0f) { v.env = 1.0f; v.stage = Voice::Hold; v.holdLeft = holdSamples; }
                    break;
                case Voice::Hold:
                    if (--v.holdLeft <= 0) v.stage = Voice::Decay;
                    break;
                case Voice::Decay:
                    v.env -= decayDec;
                    if (v.env <= sus)
                    {
                        v.env = sus;
                        v.stage = Voice::Sustain;
                        if (shortNote) v.active = false;
                    }
                    break;
                case Voice::Sustain:
                    v.env = sus;
                    break;
                case Voice::Release:
                    v.env -= v.relInc;
                    if (v.env <= 0.0f) { v.env = 0.0f; v.active = false; }
                    break;
            }
            if (! v.active) break;

            float e = v.env;
            if (useCurve) e = std::pow (e, curveExp);
            if (v.artic == 3)   // tremolo: modulacion rapida de amplitud
                e *= 1.0f - 0.65f * (0.5f + 0.5f * std::sin (juce::MathConstants<float>::twoPi * 9.5f
                                                             * (float) (tremBase + (double) i / (double) sr)));

            // ---- fuente de sonido
            float sL, sR;
            if (z != nullptr)
            {
                const double rate = ((double) (v.freq * ctl.ratio * vibMul) / zoneHz) * (z->sampleRate / (double) sr);
                const int i0 = (int) v.samplePos;
                if (i0 >= len) { v.active = false; break; }
                const float fr = (float) (v.samplePos - (double) i0);
                int i1 = i0 + 1;
                if (z->loopEnd > 0 && i1 >= z->loopEnd) i1 = z->loopStart + (i1 - z->loopEnd);
                if (i1 >= len) i1 = len - 1;
                sL = d0[i0] + fr * (d0[i1] - d0[i0]);
                sR = d1[i0] + fr * (d1[i1] - d1[i0]);
                v.samplePos += rate;
                if (z->loopEnd > z->loopStart && z->loopEnd > 0)
                    while (v.samplePos >= (double) z->loopEnd) v.samplePos -= (double) (z->loopEnd - z->loopStart);
            }
            else
            {
                const double base = (double) (v.freq * ctl.ratio * vibMul) / (double) sr;
                float s[3];
                for (int k = 0; k < 3; ++k)
                {
                    const double inc = base * ctl.detuneMul[k];
                    v.ph[k] += inc;
                    if (v.ph[k] >= 1.0) v.ph[k] -= 1.0;
                    s[k] = 2.0f * (float) v.ph[k] - 1.0f - polyBlep ((float) v.ph[k], (float) inc);
                }
                const float noise = (rng.nextFloat() * 2.0f - 1.0f) * ctl.noiseAmt;
                sL = 0.4f * (s[0] + 0.9f * s[1] + 0.25f * s[2]) + noise;
                sR = 0.4f * (s[0] + 0.25f * s[1] + 0.9f * s[2]) + noise;
            }

            // ---- filtro de 2 polos (brillo segun dinamica / mood / sordino)
            v.lp1[0] += a * (sL - v.lp1[0]);  v.lp2[0] += a * (v.lp1[0] - v.lp2[0]);
            v.lp1[1] += a * (sR - v.lp1[1]);  v.lp2[1] += a * (v.lp1[1] - v.lp2[1]);

            L[i] += v.lp2[0] * e * g * ctl.panL;
            R[i] += v.lp2[1] * e * g * ctl.panR;
        }

        v.age += (double) n / (double) sr;
    }

    //--------------------------------------------------------------------------
    double sampleRate = 44100.0;
    EngineParams params;
    Ctl ctl;
    std::array<Voice, maxVoices> voices;
    std::shared_ptr<const SampleBank> bank;
    juce::Array<int> heldNotes;
    int lineVoice = -1;
    uint32_t orderCounter = 0;
    juce::Random rng { 12345 };

    float ccMod = 0.8f, ccExpr = 1.0f, ccVol = 1.0f, ccPan = 0.0f, ccLegato = 0.5f;
    bool hasLegatoCC = false, ccSordino = false, ccMono = false, sustainPedal = false;
    float dynSm = 0.8f, exprSm = 1.0f, volSm = 1.0f, panSm = 0.0f, bendSemis = 0.0f;
};
