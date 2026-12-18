#pragma once
#include "Common.h"

class SimpleDelay
{
public:
    void prepare (int maxSamples)
    {
        int sz = 1;
        while (sz < maxSamples + 4) sz <<= 1;
        buf.assign ((size_t) sz, 0.0f);
        mask = sz - 1;
        w = 0;
    }

    inline void push (float x) { buf[(size_t) w] = x; w = (w + 1) & mask; }

    // d = 0 -> ultima muestra escrita
    inline float read (float d) const
    {
        const int di = (int) d;
        const float fr = d - (float) di;
        const int i0 = (w - 1 - di) & mask;
        const int i1 = (i0 - 1) & mask;
        return buf[(size_t) i0] * (1.0f - fr) + buf[(size_t) i1] * fr;
    }

private:
    std::vector<float> buf;
    int mask = 0, w = 0;
};

//==============================================================================
class DragonFx
{
public:
    static constexpr int chunk = 256;

    struct Params
    {
        float mic[6] = { 0, 0, 0, 0, 0, 0 };
        bool dblOn = true, dblL = true, dblR = true;
        float dblAmt = 0.5f;
        bool revOn = true;
        float revPreMs = 20.f, revWidth = 1.f, revSize = 0.6f, revVol = 0.4f, lcHz = 60.f, hcHz = 12000.f;
        float gain = 1.f, pan = 0.f;
    };

    void prepare (double sr)
    {
        sampleRate = sr;
        const int maxDelay = (int) (sr * 0.3);
        micL.prepare (maxDelay); micR.prepare (maxDelay);
        dblL.prepare (maxDelay); dblR.prepare (maxDelay);
        preL.prepare (maxDelay); preR.prepare (maxDelay);
        reverb.setSampleRate (sr);
        reverb.reset();
        for (auto& s : micLp) s[0] = s[1] = 0.0f;
        hcS[0] = hcS[1] = lcS[0] = lcS[1] = 0.0f;
        lfoL = 0.0f; lfoR = 0.25f;
        for (auto& g : micGainPrev) g = 0.0f;
        gainPrev = 1.0f;
        lastRev = {};
    }

    void process (juce::AudioBuffer<float>& buf, int start, int num, const Params& p, float& peakL, float& peakR)
    {
        float* L = buf.getWritePointer (0, start);
        float* R = buf.getWritePointer (1, start);
        const float sr = (float) sampleRate;
        const float invN = 1.0f / (float) num;
        const float twoPi = juce::MathConstants<float>::twoPi;

        float micDelay[6], micDelayR[6], micA[6];
        for (int m = 0; m < 6; ++m)
        {
            micDelay[m]  = micDelayMs[m] * 0.001f * sr;
            micDelayR[m] = micDelay[m] + micSpreadMs[m] * 0.001f * sr;
            micA[m] = 1.0f - std::exp (-twoPi * micCut[m] / sr);
        }

        const float dblBase = 0.017f * sr, dblDepth = 0.0025f * sr;
        const float preSamples = juce::jlimit (0.0f, 0.25f * sr, p.revPreMs * 0.001f * sr);

        for (int i = 0; i < num; ++i)
        {
            const float t = (float) (i + 1) * invN;

            micL.push (L[i]);
            micR.push (R[i]);

            float oL = 0.0f, oR = 0.0f;
            for (int m = 0; m < 6; ++m)
            {
                const float g = micGainPrev[m] + (p.mic[m] - micGainPrev[m]) * t;
                float xl = micL.read (micDelay[m]);
                float xr = micR.read (micDelayR[m]);
                const float mid = 0.5f * (xl + xr);
                const float side = 0.5f * (xl - xr) * micWidth[m];
                xl = mid + side;
                xr = mid - side;
                micLp[m][0] += micA[m] * (xl - micLp[m][0]);
                micLp[m][1] += micA[m] * (xr - micLp[m][1]);
                oL += micLp[m][0] * g;
                oR += micLp[m][1] * g;
            }
            oL *= 0.5f; oR *= 0.5f;

            // ---- Stereo double (retardo modulado cruzado)
            dblL.push (oL);
            dblR.push (oR);
            if (p.dblOn)
            {
                lfoL += 0.35f / sr; if (lfoL >= 1.0f) lfoL -= 1.0f;
                lfoR += 0.41f / sr; if (lfoR >= 1.0f) lfoR -= 1.0f;
                const float dl = dblBase + dblDepth * std::sin (twoPi * lfoL);
                const float dr = dblBase + dblDepth * std::sin (twoPi * lfoR + 1.7f);
                const float wl = dblR.read (dl);
                const float wr = dblL.read (dr);
                if (p.dblL) oL += wl * p.dblAmt * 0.8f;
                if (p.dblR) oR += wr * p.dblAmt * 0.8f;
            }

            L[i] = oL;
            R[i] = oR;

            preL.push (oL);
            preR.push (oR);
            wetL[(size_t) i] = preL.read (preSamples);
            wetR[(size_t) i] = preR.read (preSamples);
        }

        for (int m = 0; m < 6; ++m) micGainPrev[m] = p.mic[m];

        // ---- Reverb
        if (p.revOn)
        {
            if (p.revSize != lastRev.roomSize || p.revWidth != lastRev.width)
            {
                lastRev.roomSize = p.revSize;
                lastRev.width = p.revWidth;
                juce::Reverb::Parameters rp;
                rp.roomSize = 0.4f + 0.6f * p.revSize;
                rp.damping = 0.35f;
                rp.wetLevel = 0.33f;
                rp.dryLevel = 0.0f;
                rp.width = p.revWidth;
                rp.freezeMode = 0.0f;
                reverb.setParameters (rp);
            }

            reverb.processStereo (wetL.data(), wetR.data(), num);

            const float hcA = 1.0f - std::exp (-twoPi * juce::jlimit (500.0f, 0.45f * sr, p.hcHz) / sr);
            const float lcA = 1.0f - std::exp (-twoPi * juce::jlimit (10.0f, 2000.0f, p.lcHz) / sr);
            const float level = p.revVol * 0.6f;

            for (int i = 0; i < num; ++i)
            {
                float wl = wetL[(size_t) i], wr = wetR[(size_t) i];
                hcS[0] += hcA * (wl - hcS[0]);  const float xl = hcS[0];
                hcS[1] += hcA * (wr - hcS[1]);  const float xr = hcS[1];
                lcS[0] += lcA * (xl - lcS[0]);
                lcS[1] += lcA * (xr - lcS[1]);
                L[i] += (xl - lcS[0]) * level;
                R[i] += (xr - lcS[1]) * level;
            }
        }

        // ---- Master (ganancia, pan, limitador suave)
        const float ang = (p.pan + 1.0f) * juce::MathConstants<float>::pi * 0.25f;
        const float pL = std::cos (ang) * 1.41421356f;
        const float pR = std::sin (ang) * 1.41421356f;

        for (int i = 0; i < num; ++i)
        {
            const float t = (float) (i + 1) * invN;
            const float gm = gainPrev + (p.gain - gainPrev) * t;
            const float l = softClip (L[i] * gm * pL);
            const float r = softClip (R[i] * gm * pR);
            L[i] = l; R[i] = r;
            peakL = juce::jmax (peakL, std::abs (l));
            peakR = juce::jmax (peakR, std::abs (r));
        }
        gainPrev = p.gain;
    }

private:
    static inline float softClip (float x)
    {
        const float a = std::abs (x);
        if (a < 0.9f) return x;
        const float y = 0.9f + 0.1f * std::tanh ((a - 0.9f) / 0.1f);
        return x < 0.0f ? -y : y;
    }

    double sampleRate = 44100.0;
    SimpleDelay micL, micR, dblL, dblR, preL, preR;
    float micLp[6][2] {};
    float micGainPrev[6] {};
    float gainPrev = 1.0f;
    float lfoL = 0.0f, lfoR = 0.25f;
    float hcS[2] {}, lcS[2] {};
    std::array<float, chunk> wetL {}, wetR {};
    juce::Reverb reverb;
    struct { float roomSize = -1.f, width = -1.f; } lastRev;

    // Posicion de cada microfono: Close Prin, Close Sec, Close OH, Mid, Main, Surround
    const float micDelayMs[6]  = { 0.0f, 1.5f, 3.0f, 8.0f, 15.0f, 26.0f };
    const float micSpreadMs[6] = { 0.15f, 0.25f, 0.45f, 0.7f, 1.0f, 1.5f };
    const float micCut[6]      = { 16000.f, 14000.f, 12000.f, 9500.f, 7500.f, 5500.f };
    const float micWidth[6]    = { 0.7f, 0.8f, 1.0f, 1.1f, 1.3f, 1.6f };
};
