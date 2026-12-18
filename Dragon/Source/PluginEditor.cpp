#include "PluginEditor.h"

using namespace juce;
using namespace DragonColours;

//==============================================================================
// Arte central: anillos dorados + violin estilizado
void ArtView::paint (Graphics& g)
{
    const auto b = getLocalBounds().toFloat();
    const float cx = b.getCentreX();
    const float ringY = 300.0f;

    Path clip;
    clip.addRoundedRectangle (b, 6.0f);
    g.saveState();
    g.reduceClipRegion (clip);

    g.setGradientFill (ColourGradient (Colour (0xff8a5410), cx, ringY, Colour (0xff0b0b0c), cx, ringY + 320.0f, true));
    g.fillRect (b);

    for (int i = 0; i < 9; ++i)
    {
        const float rad = 50.0f + 30.0f * (float) i;
        g.setColour (Colour (0xff1a1209).withAlpha (0.55f));
        g.fillEllipse (cx - rad, ringY - rad, rad * 2.0f, rad * 2.0f);
        g.setColour (gold.withAlpha (0.28f - 0.025f * (float) i));
        g.drawEllipse (cx - rad, ringY - rad, rad * 2.0f, rad * 2.0f, 1.4f);
    }

    // titulo
    g.setColour (Colours::white.withAlpha (0.92f));
    g.setFont (Font (FontOptions (46.0f)).withExtraKerningFactor (0.28f));
    g.drawText ("DRAGON", Rectangle<float> (0.0f, 22.0f, b.getWidth(), 56.0f), Justification::centred);
    g.setColour (gold.withAlpha (0.8f));
    g.setFont (Font (FontOptions (10.5f)).withExtraKerningFactor (0.45f));
    g.drawText ("ORCHESTRAL STRINGS", Rectangle<float> (0.0f, 78.0f, b.getWidth(), 16.0f), Justification::centred);

    // violin
    const float hw = 62.0f, Hb = 150.0f, y0 = 254.0f;
    g.saveState();
    g.addTransform (AffineTransform::translation (cx, y0));

    g.setColour (gold.withAlpha (0.10f));
    g.fillEllipse (-hw * 1.9f, -Hb * 0.4f, hw * 3.8f, Hb * 1.9f);

    Path body;
    body.startNewSubPath (0, 0);
    body.cubicTo (0.45f * hw, 0, 0.78f * hw, 0.06f * Hb, 0.76f * hw, 0.22f * Hb);
    body.cubicTo (0.74f * hw, 0.34f * Hb, 0.52f * hw, 0.36f * Hb, 0.52f * hw, 0.47f * Hb);
    body.cubicTo (0.52f * hw, 0.56f * Hb, 1.0f * hw, 0.55f * Hb, 1.0f * hw, 0.76f * Hb);
    body.cubicTo (1.0f * hw, 0.94f * Hb, 0.5f * hw, Hb, 0, Hb);
    body.cubicTo (-0.5f * hw, Hb, -1.0f * hw, 0.94f * Hb, -1.0f * hw, 0.76f * Hb);
    body.cubicTo (-1.0f * hw, 0.55f * Hb, -0.52f * hw, 0.56f * Hb, -0.52f * hw, 0.47f * Hb);
    body.cubicTo (-0.52f * hw, 0.36f * Hb, -0.74f * hw, 0.34f * Hb, -0.76f * hw, 0.22f * Hb);
    body.cubicTo (-0.78f * hw, 0.06f * Hb, -0.45f * hw, 0, 0, 0);
    body.closeSubPath();

    ColourGradient bodyGrad (Colour (0xff7a3f08), -hw, 0, Colour (0xff7a3f08), hw, 0, false);
    bodyGrad.addColour (0.5, Colour (0xffffc45c));
    bodyGrad.addColour (0.2, Colour (0xffc9791a));
    bodyGrad.addColour (0.8, Colour (0xffc9791a));
    g.setGradientFill (bodyGrad);
    g.fillPath (body);
    g.setColour (Colour (0xff3a1d04));
    g.strokePath (body, PathStrokeType (2.0f));

    // mastil, diapason y voluta
    g.setColour (Colour (0xff6a3a0c));
    g.fillRoundedRectangle (-9.0f, -0.82f * Hb, 18.0f, 0.2f * Hb, 4.0f);
    g.fillEllipse (-11.0f, -0.97f * Hb, 22.0f, 22.0f);
    g.setColour (Colour (0xffd89a30));
    g.fillRect (-14.0f, -0.78f * Hb, 5.0f, 5.0f);
    g.fillRect (9.0f, -0.70f * Hb, 5.0f, 5.0f);

    Path fb;
    fb.startNewSubPath (-7.0f, -0.62f * Hb);
    fb.lineTo (7.0f, -0.62f * Hb);
    fb.lineTo (13.0f, 0.5f * Hb);
    fb.lineTo (-13.0f, 0.5f * Hb);
    fb.closeSubPath();
    g.setColour (Colour (0xff0e0b08));
    g.fillPath (fb);

    // cuerdas
    g.setColour (Colour (0xffe7d6a8).withAlpha (0.85f));
    const float sx[4] = { -5.0f, -1.7f, 1.7f, 5.0f }, sb[4] = { -9.0f, -3.0f, 3.0f, 9.0f };
    for (int i = 0; i < 4; ++i)
        g.drawLine (sx[i], -0.62f * Hb, sb[i], 0.68f * Hb, 0.8f);

    // puente, cordal, efes
    g.setColour (Colour (0xff2a1404));
    g.fillRoundedRectangle (-0.24f * hw, 0.66f * Hb, 0.48f * hw, 5.0f, 1.5f);

    Path tail;
    tail.startNewSubPath (-0.2f * hw, 0.78f * Hb);
    tail.lineTo (0.2f * hw, 0.78f * Hb);
    tail.lineTo (0.12f * hw, 0.95f * Hb);
    tail.lineTo (-0.12f * hw, 0.95f * Hb);
    tail.closeSubPath();
    g.setColour (Colour (0xff120a03));
    g.fillPath (tail);

    for (int side = -1; side <= 1; side += 2)
    {
        Path f;
        const float fx = (float) side * 0.34f * hw;
        f.startNewSubPath (fx + (float) side * 3.0f, 0.55f * Hb);
        f.quadraticTo (fx - (float) side * 5.0f, 0.62f * Hb, fx + (float) side * 1.0f, 0.70f * Hb);
        f.quadraticTo (fx + (float) side * 5.0f, 0.74f * Hb, fx + (float) side * 2.0f, 0.78f * Hb);
        g.setColour (Colour (0xff1a0d03));
        g.strokePath (f, PathStrokeType (2.2f, PathStrokeType::curved, PathStrokeType::rounded));
    }
    g.restoreState();

    // estado de los samples
    g.setColour (text.withAlpha (0.75f));
    g.setFont (Font (FontOptions (10.5f)).withExtraKerningFactor (0.08f));
    g.drawFittedText (info, Rectangle<int> (10, (int) b.getHeight() - 40, (int) b.getWidth() - 20, 30),
                      Justification::centred, 2);

    g.restoreState();
}

//==============================================================================
void EnvelopeView::paint (Graphics& g)
{
    auto b = getLocalBounds().toFloat();
    g.setColour (Colour (0xff0e0e0f));
    g.fillRoundedRectangle (b, 4.0f);
    g.setColour (Colour (0xff2a2a2c));
    g.drawRoundedRectangle (b.reduced (0.5f), 4.0f, 1.0f);

    auto area = b.reduced (8.0f, 10.0f);
    auto val = [this] (const char* id) { return apvts.getRawParameterValue (id)->load(); };
    auto seg = [] (float ms) { return std::pow (ms / 3000.0f, 0.35f); };

    const float wa = seg (val ("attack")) + 0.04f;
    const float wh = seg (val ("hold")) + 0.02f;
    const float wd = seg (val ("decay")) + 0.04f;
    const float wr = seg (val ("release")) + 0.04f;
    const float ws = 0.25f;
    const float sdb = val ("sustain");
    const float sus = sdb <= -59.9f ? 0.0f : Decibels::decibelsToGain (sdb);

    const float sc = area.getWidth() / (wa + wh + wd + ws + wr);
    const float yTop = area.getY(), yBot = area.getBottom();
    const float ySus = yBot - (yBot - yTop) * sus;

    float x = area.getX();
    Path p;
    p.startNewSubPath (x, yBot);
    x += wa * sc; p.lineTo (x, yTop);
    x += wh * sc; p.lineTo (x, yTop);
    x += wd * sc; p.lineTo (x, ySus);
    x += ws * sc; p.lineTo (x, ySus);
    x += wr * sc; p.lineTo (x, yBot);

    Path fill (p);
    fill.closeSubPath();
    g.setColour (gold.withAlpha (0.22f));
    g.fillPath (fill);
    g.setColour (gold);
    g.strokePath (p, PathStrokeType (1.6f, PathStrokeType::curved, PathStrokeType::rounded));
}

//==============================================================================
void MeterView::tick()
{
    l = jmax (proc.peakL.exchange (0.0f), l * 0.88f);
    r = jmax (proc.peakR.exchange (0.0f), r * 0.88f);
    repaint();
}

void MeterView::paint (Graphics& g)
{
    auto b = getLocalBounds().toFloat();
    g.setColour (Colour (0xff0a0a0b));
    g.fillRoundedRectangle (b, 2.0f);

    auto draw = [&] (Rectangle<float> col, float level)
    {
        const float db = jlimit (-60.0f, 0.0f, Decibels::gainToDecibels (level, -60.0f));
        const float h = jmap (db, -60.0f, 0.0f, 0.0f, col.getHeight());
        g.setColour (level > 0.9f ? Colour (0xffe0533a) : gold);
        g.fillRect (col.withTop (col.getBottom() - h));
    };
    draw (b.reduced (2.0f).removeFromLeft (b.getWidth() * 0.5f - 2.5f), l);
    draw (b.reduced (2.0f).removeFromRight (b.getWidth() * 0.5f - 2.5f), r);
}

//==============================================================================
DragonEditor::DragonEditor (DragonProcessor& p)
    : AudioProcessorEditor (&p), proc (p),
      envView (p.apvts), meter (p),
      keyboard (p.keyboardState, MidiKeyboardComponent::horizontalKeyboard)
{
    setLookAndFeel (&laf);

    // ---- cabecera / presets
    for (auto* b : { &prevBtn, &nextBtn, &saveBtn, &loadBtn, &samplesBtn })
        addAndMakeVisible (*b);

    addAndMakeVisible (presetBox);
    presetBox.addItemList (DragonProcessor::getPresetNames(), 1);
    presetBox.setSelectedItemIndex (jmax (0, proc.getCurrentPreset()), dontSendNotification);
    presetBox.onChange = [this] { proc.applyPreset (presetBox.getSelectedItemIndex()); };

    prevBtn.onClick = [this]
    {
        const int n = presetBox.getNumItems();
        presetBox.setSelectedItemIndex ((presetBox.getSelectedItemIndex() - 1 + n) % n, sendNotification);
    };
    nextBtn.onClick = [this]
    {
        const int n = presetBox.getNumItems();
        presetBox.setSelectedItemIndex ((presetBox.getSelectedItemIndex() + 1) % n, sendNotification);
    };

    saveBtn.onClick = [this]
    {
        chooser = std::make_unique<FileChooser> ("Save Dragon preset",
                      File::getSpecialLocation (File::userDocumentsDirectory), "*.dragonpreset");
        chooser->launchAsync (FileBrowserComponent::saveMode | FileBrowserComponent::canSelectFiles
                                  | FileBrowserComponent::warnAboutOverwriting,
                              [this] (const FileChooser& fc)
                              {
                                  auto f = fc.getResult();
                                  if (f == File()) return;
                                  if (auto xml = proc.apvts.copyState().createXml())
                                      xml->writeTo (f.withFileExtension (".dragonpreset"));
                              });
    };
    loadBtn.onClick = [this]
    {
        chooser = std::make_unique<FileChooser> ("Load Dragon preset",
                      File::getSpecialLocation (File::userDocumentsDirectory), "*.dragonpreset");
        chooser->launchAsync (FileBrowserComponent::openMode | FileBrowserComponent::canSelectFiles,
                              [this] (const FileChooser& fc)
                              {
                                  auto f = fc.getResult();
                                  if (! f.existsAsFile()) return;
                                  if (auto xml = parseXML (f))
                                      if (xml->hasTagName (proc.apvts.state.getType()))
                                          proc.apvts.replaceState (ValueTree::fromXml (*xml));
                              });
    };
    samplesBtn.onClick = [this]
    {
        PopupMenu m;
        m.addItem (1, "Load sample folder (WAV)...");
        m.addItem (2, "Use built-in strings");
        m.showMenuAsync (PopupMenu::Options().withTargetComponent (&samplesBtn), [this] (int r)
        {
            if (r == 2) { proc.clearSamples(); return; }
            if (r != 1) return;
            chooser = std::make_unique<FileChooser> ("Select sample folder",
                          File::getSpecialLocation (File::userDocumentsDirectory));
            chooser->launchAsync (FileBrowserComponent::openMode | FileBrowserComponent::canSelectDirectories,
                                  [this] (const FileChooser& fc)
                                  {
                                      auto f = fc.getResult();
                                      if (f.isDirectory()) proc.loadSampleFolder (f);
                                  });
        });
    };

    // ---- mood (radio sobre un parametro de tipo choice)
    const char* moodNames[3] = { "Soft", "Classic", "Epic" };
    moodAtt = std::make_unique<ParameterAttachment> (*proc.apvts.getParameter ("mood"),
        [this] (float v)
        {
            const int idx = (int) std::round (v);
            for (int i = 0; i < 3; ++i)
                moodBtn[i].setToggleState (i == idx, dontSendNotification);
        });
    for (int i = 0; i < 3; ++i)
    {
        moodBtn[i].setButtonText (moodNames[i]);
        moodBtn[i].setClickingTogglesState (false);
        moodBtn[i].onClick = [this, i] { moodAtt->setValueAsCompleteGesture ((float) i); };
        addAndMakeVisible (moodBtn[i]);
    }
    moodAtt->sendInitialUpdate();

    // ---- performance
    initToggle (portaT,   "porta",   "Portamento");
    initToggle (legatoT,  "legato",  "Legato");
    initToggle (monoT,    "mono",    "Mono True Legato");
    initToggle (sordinoT, "sordino", "Con Sordino");
    initKnob (timeK, "legatoTime", "TIME");
    initKnob (sensK, "sens", "SENS");

    // ---- envelope
    addAndMakeVisible (envView);
    initToggle (trailsT, "trails", "Release Trails");
    initKnob (curveK,   "curve",   "CURVE");
    initKnob (attackK,  "attack",  "ATTACK");
    initKnob (holdK,    "hold",    "HOLD");
    initKnob (decayK,   "decay",   "DECAY");
    initKnob (sustainK, "sustain", "SUSTAIN");
    initKnob (releaseK, "release", "RELEASE");

    // ---- stereo double
    initToggle (dblLT,  "dblL",  "L");
    initToggle (dblOnT, "dblOn", "ON");
    initToggle (dblRT,  "dblR",  "R");
    initKnob (dblAmtK, "dblAmt", "AMOUNT");

    // ---- reverb
    initToggle (revOnT, "revOn", "On");
    initKnob (revPreK,   "revPre",   "PREDELAY");
    initKnob (revWidthK, "revWidth", "WIDTH");
    initKnob (revSizeK,  "revSize",  "SIZE");
    initKnob (revLcK,    "revLC",    "LC");
    initKnob (revHcK,    "revHC",    "HC");
    initKnob (revVolK,   "revVol",   "VOLUME");

    // ---- microfonos
    const char* micIds[6]   = { "mic1", "mic2", "mic3", "mic4", "mic5", "mic6" };
    const char* micNames[6] = { "CLOSE\nPRIN", "CLOSE\nSEC", "CLOSE\nOH", "MID", "MAIN", "SRND" };
    for (int i = 0; i < 6; ++i)
        initFader (mics[i], micIds[i], micNames[i]);

    // ---- tune / master
    initKnob (transposeK, "transpose", "TRANSPOSE");
    initKnob (fineK,      "fine",      "FINE");
    initKnob (panK,       "pan",       "PAN");
    initFader (gainF, "gain", "GAIN");
    addAndMakeVisible (meter);

    // ---- centro
    addAndMakeVisible (art);
    addAndMakeVisible (sectionBox);
    sectionBox.addItemList ({ "Violins", "Violas", "Celli", "Basses" }, 1);
    sectionAtt = std::make_unique<ComboAtt> (proc.apvts, "section", sectionBox);
    addAndMakeVisible (articBox);
    articBox.addItemList ({ "Sustain", "Staccato", "Pizzicato", "Tremolo" }, 1);
    articAtt = std::make_unique<ComboAtt> (proc.apvts, "artic", articBox);

    // ---- teclado
    addAndMakeVisible (keyboard);
    keyboard.setAvailableRange (24, 96);
    keyboard.setKeyWidth (23.4f);
    keyboard.setLowestVisibleKey (24);
    keyboard.setScrollButtonsVisible (false);
    keyboard.setWantsKeyboardFocus (false);
    keyboard.setColour (MidiKeyboardComponent::whiteNoteColourId, Colour (0xffe9e6df));
    keyboard.setColour (MidiKeyboardComponent::blackNoteColourId, Colour (0xff17171a));
    keyboard.setColour (MidiKeyboardComponent::keySeparatorLineColourId, Colour (0xff555555));
    keyboard.setColour (MidiKeyboardComponent::mouseOverKeyOverlayColourId, gold.withAlpha (0.25f));
    keyboard.setColour (MidiKeyboardComponent::keyDownOverlayColourId, gold.withAlpha (0.6f));

    setSize (1040, 720);
    startTimerHz (24);
}

DragonEditor::~DragonEditor()
{
    stopTimer();
    setLookAndFeel (nullptr);
}

//==============================================================================
void DragonEditor::initKnob (KnobBox& k, const char* id, const String& text)
{
    addAndMakeVisible (k.slider);
    addAndMakeVisible (k.label);
    k.slider.setRotaryParameters (MathConstants<float>::pi * 1.2f, MathConstants<float>::pi * 2.8f, true);
    k.slider.setPopupDisplayEnabled (true, true, this);
    k.label.setText (text, dontSendNotification);
    k.label.setJustificationType (Justification::centred);
    k.label.setFont (Font (FontOptions (9.5f)));
    k.label.setInterceptsMouseClicks (false, false);
    k.att = std::make_unique<SliderAtt> (proc.apvts, id, k.slider);
}

void DragonEditor::initFader (FaderBox& f, const char* id, const String& text)
{
    addAndMakeVisible (f.slider);
    addAndMakeVisible (f.label);
    f.slider.setPopupDisplayEnabled (true, true, this);
    f.label.setText (text, dontSendNotification);
    f.label.setJustificationType (Justification::centredTop);
    f.label.setFont (Font (FontOptions (9.5f)));
    f.label.setInterceptsMouseClicks (false, false);
    f.att = std::make_unique<SliderAtt> (proc.apvts, id, f.slider);
}

void DragonEditor::initToggle (ToggleBox& t, const char* id, const String& text)
{
    addAndMakeVisible (t.btn);
    t.btn.setButtonText (text);
    t.btn.setClickingTogglesState (true);
    t.att = std::make_unique<ButtonAtt> (proc.apvts, id, t.btn);
}

void DragonEditor::place (KnobBox& k, Rectangle<int> r)
{
    k.label.setBounds (r.removeFromBottom (14));
    k.slider.setBounds (r);
}

//==============================================================================
void DragonEditor::drawSection (Graphics& g, const String& text, int x, int y, int w)
{
    g.setColour (text.isEmpty() ? Colours::transparentBlack : Colour (0xffa8a8aa));
    g.setFont (Font (FontOptions (10.5f)).withExtraKerningFactor (0.28f));
    g.drawText (text, x, y, w, 14, Justification::left);
    g.setColour (Colour (0xff3a3a3c));
    g.drawHorizontalLine (y + 17, (float) x, (float) (x + w));
}

void DragonEditor::paint (Graphics& g)
{
    g.setGradientFill (ColourGradient (Colour (0xff1e1e20), 0, 0, bg, 0, (float) getHeight(), false));
    g.fillAll();

    // cabecera
    g.setColour (panelDark);
    g.fillRect (0, 0, getWidth(), 52);
    g.setColour (Colour (0xff2c2c2e));
    g.drawHorizontalLine (52, 0.0f, (float) getWidth());

    g.setColour (Colours::white.withAlpha (0.92f));
    g.setFont (Font (FontOptions (28.0f)).withExtraKerningFactor (0.3f));
    g.drawText ("DRAGON", 16, 6, 220, 40, Justification::centredLeft);
    g.setColour (gold);
    g.fillRect (18, 44, 34, 2);

    g.setColour (text);
    g.setFont (Font (FontOptions (10.5f)).withExtraKerningFactor (0.15f));
    g.drawText ("VOICES  " + String (proc.voiceCount.load())
                    + "     CPU  " + String (proc.cpuLoad.load() * 100.0f, 1) + "%",
                852, 12, 180, 28, Justification::centredRight);

    // paneles
    g.setColour (panel);
    g.fillRoundedRectangle (8.0f, 58.0f, 344.0f, 496.0f, 6.0f);
    g.fillRoundedRectangle (676.0f, 58.0f, 356.0f, 496.0f, 6.0f);

    // izquierda
    drawSection (g, "MOOD", 14, 62, 332);
    drawSection (g, "PERFORMANCE", 14, 120, 332);
    drawSection (g, "SENSITIVITY", 14, 216, 100);
    drawSection (g, "MIDI CONTROL #", 120, 216, 226);
    drawSection (g, "ENVELOPE", 14, 344, 216);

    static const char* ccNames[7] = { "Modulation wheel", "Legato Time", "MIDI Volume", "MIDI Pan",
                                      "Expression", "Con Sordino On", "True Legato: Mono" };
    static const int ccNums[7] = { 1, 5, 7, 10, 11, 15, 22 };
    g.setFont (Font (FontOptions (11.0f)));
    for (int i = 0; i < 7; ++i)
    {
        const int yy = 240 + i * 14;
        g.setColour (Colour (0xffd9b660));
        g.drawText (ccNames[i], 124, yy, 160, 14, Justification::left);
        g.drawText (String (ccNums[i]), 290, yy, 50, 14, Justification::right);
    }

    // derecha
    drawSection (g, "STEREO DOUBLE", 680, 62, 346);
    drawSection (g, "REVERB", 680, 150, 200);
    drawSection (g, "MICROPHONES", 680, 262, 222);
    drawSection (g, "TUNE", 910, 262, 116);
    drawSection (g, "MASTER", 910, 366, 116);
}

void DragonEditor::resized()
{
    // cabecera
    prevBtn.setBounds (260, 12, 28, 28);
    presetBox.setBounds (292, 12, 260, 28);
    nextBtn.setBounds (556, 12, 28, 28);
    saveBtn.setBounds (600, 12, 56, 28);
    loadBtn.setBounds (660, 12, 56, 28);
    samplesBtn.setBounds (724, 12, 84, 28);

    // mood
    for (int i = 0; i < 3; ++i)
        moodBtn[i].setBounds (14 + i * 113, 86, 106, 26);

    // performance
    portaT.btn.setBounds (14, 142, 120, 28);
    legatoT.btn.setBounds (14, 178, 120, 28);
    place (timeK, { 140, 138, 70, 76 });
    monoT.btn.setBounds (216, 142, 130, 28);
    sordinoT.btn.setBounds (216, 178, 130, 28);
    place (sensK, { 14, 238, 96, 96 });

    // envelope
    trailsT.btn.setBounds (236, 342, 110, 20);
    envView.setBounds (14, 366, 332, 94);
    KnobBox* envKnobs[6] = { &curveK, &attackK, &holdK, &decayK, &sustainK, &releaseK };
    for (int i = 0; i < 6; ++i)
        place (*envKnobs[i], { 14 + i * 55, 466, 55, 74 });

    // centro
    art.setBounds (356, 58, 312, 452);
    sectionBox.setBounds (366, 516, 142, 28);
    articBox.setBounds (516, 516, 142, 28);

    // stereo double
    dblLT.btn.setBounds (680, 90, 44, 26);
    dblOnT.btn.setBounds (728, 90, 44, 26);
    dblRT.btn.setBounds (776, 90, 44, 26);
    place (dblAmtK, { 860, 76, 76, 70 });

    // reverb
    revOnT.btn.setBounds (944, 150, 82, 20);
    KnobBox* revKnobs[6] = { &revPreK, &revWidthK, &revSizeK, &revLcK, &revHcK, &revVolK };
    for (int i = 0; i < 6; ++i)
        place (*revKnobs[i], { 680 + (int) std::round ((float) i * 57.7f), 174, 58, 74 });

    // microfonos
    for (int i = 0; i < 6; ++i)
    {
        mics[i].slider.setBounds (680 + i * 37, 284, 36, 196);
        mics[i].label.setBounds (680 + i * 37 - 2, 484, 40, 28);
    }

    // tune / master
    place (transposeK, { 906, 282, 62, 76 });
    place (fineK, { 966, 282, 62, 76 });
    place (panK, { 906, 388, 62, 76 });
    gainF.slider.setBounds (972, 388, 26, 100);
    gainF.label.setBounds (962, 492, 46, 14);
    meter.setBounds (1002, 388, 22, 100);

    // teclado
    keyboard.setBounds (14, 572, 1012, 136);
}

void DragonEditor::timerCallback()
{
    meter.tick();
    envView.repaint();
    art.setInfo (proc.getSampleInfo());
    repaint (852, 12, 180, 28);
}
