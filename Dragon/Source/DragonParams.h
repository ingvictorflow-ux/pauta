#pragma once
#include "Common.h"

// Todos los parametros automatizables de Dragon (FL Studio los muestra en "Browse parameters")
namespace DragonParams
{
    inline juce::AudioProcessorValueTreeState::ParameterLayout createLayout()
    {
        using namespace juce;
        AudioProcessorValueTreeState::ParameterLayout layout;

        auto pid = [] (const char* s) { return ParameterID { s, 1 }; };
        auto range = [] (float lo, float hi, float centre)
        {
            NormalisableRange<float> r (lo, hi);
            r.setSkewForCentre (centre);
            return r;
        };
        auto addFloat = [&] (const char* id, const char* name, NormalisableRange<float> r, float def, const char* unit = "")
        {
            layout.add (std::make_unique<AudioParameterFloat> (pid (id), name, r, def,
                                                               AudioParameterFloatAttributes().withLabel (unit)));
        };
        auto addBool = [&] (const char* id, const char* name, bool def)
        {
            layout.add (std::make_unique<AudioParameterBool> (pid (id), name, def));
        };

        // --- Mood / Section
        layout.add (std::make_unique<AudioParameterChoice> (pid ("mood"), "Mood", StringArray { "Soft", "Classic", "Epic" }, 1));
        layout.add (std::make_unique<AudioParameterChoice> (pid ("section"), "Section",
                                                            StringArray { "Violins", "Violas", "Celli", "Basses" }, 0));

        layout.add (std::make_unique<AudioParameterChoice> (pid ("artic"), "Articulation",
                                                            StringArray { "Sustain", "Staccato", "Pizzicato", "Tremolo" }, 0));

        // --- Performance
        addBool ("porta",   "Portamento",       false);
        addBool ("legato",  "Legato",           false);
        addBool ("mono",    "Mono True Legato", false);
        addBool ("sordino", "Con Sordino",      false);
        addFloat ("legatoTime", "Legato Time", range (20.f, 800.f, 200.f), 220.f, "ms");
        addFloat ("sens",       "Sensitivity", { 0.f, 1.f }, 0.5f);

        // --- Envelope
        addFloat ("curve",   "Env Curve",   { -1.f, 1.f }, 0.f);
        addFloat ("attack",  "Env Attack",  range (1.f, 3000.f, 150.f), 60.f, "ms");
        addFloat ("hold",    "Env Hold",    range (0.f, 1000.f, 120.f), 0.f, "ms");
        addFloat ("decay",   "Env Decay",   range (5.f, 5000.f, 500.f), 400.f, "ms");
        addFloat ("sustain", "Env Sustain", { -60.f, 0.f }, 0.f, "dB");
        addFloat ("release", "Env Release", range (20.f, 6000.f, 600.f), 700.f, "ms");
        addBool ("trails", "Release Trails", true);

        // --- Stereo double
        addBool ("dblOn", "Stereo Double On", true);
        addBool ("dblL",  "Stereo Double L",  true);
        addBool ("dblR",  "Stereo Double R",  true);
        addFloat ("dblAmt", "Stereo Double Amount", { 0.f, 1.f }, 0.5f);

        // --- Reverb
        addBool ("revOn", "Reverb On", true);
        addFloat ("revPre",   "Reverb Predelay", { 0.f, 200.f }, 20.f, "ms");
        addFloat ("revWidth", "Reverb Width",    { 0.f, 1.f }, 1.f);
        addFloat ("revSize",  "Reverb Size",     { 0.f, 1.f }, 0.6f);
        addFloat ("revVol",   "Reverb Volume",   { 0.f, 1.f }, 0.4f);
        addFloat ("revLC",    "Reverb LC",       range (20.f, 600.f, 100.f), 60.f, "Hz");
        addFloat ("revHC",    "Reverb HC",       range (1500.f, 20000.f, 6000.f), 12000.f, "Hz");

        // --- Microfonos
        addFloat ("mic1", "Mic Close Prin", { 0.f, 1.f }, 0.70f);
        addFloat ("mic2", "Mic Close Sec",  { 0.f, 1.f }, 0.50f);
        addFloat ("mic3", "Mic Close OH",   { 0.f, 1.f }, 0.40f);
        addFloat ("mic4", "Mic Mid",        { 0.f, 1.f }, 0.60f);
        addFloat ("mic5", "Mic Main",       { 0.f, 1.f }, 0.50f);
        addFloat ("mic6", "Mic Srnd",       { 0.f, 1.f }, 0.30f);

        // --- Tune / Master
        layout.add (std::make_unique<AudioParameterInt> (pid ("transpose"), "Transpose", -24, 24, 0));
        addFloat ("fine", "Fine Tune",   { -100.f, 100.f }, 0.f, "cents");
        addFloat ("pan",  "Master Pan",  { -1.f, 1.f }, 0.f);
        addFloat ("gain", "Master Gain", { -60.f, 6.f }, 0.f, "dB");

        return layout;
    }
}
