#include "PluginEditor.h"
#include "Export/AudioExporter.h"

using namespace vfcs;

VFCSCanvas::VFCSCanvas (VFCSProcessor& p) : processor (p), waveform (p.capture)
{
    addAndMakeVisible (waveform);
    waveform.setBounds (72, 204, 1133, 187);
    auto& s = p.apvts;
    auto add = [this] (juce::Component* c, int x, int y, int w, int h)
    { controls.add (c); addAndMakeVisible (c); c->setBounds (x, y, w, h); };
    auto knob = [&] (const char* id, const char* title, int cx, int y)
    { add (new Knob (s, id, title), cx - 57, y, 114, 134); };

    knob ("stutterRepeats", "REPEATS", 153, 541); knob ("stutterRate", "RATE", 276, 541);
    knob ("stutterFade", "FADE IN", 399, 541);    knob ("stutterPan", "PAN", 509, 541);
    knob ("stutterOutput", "OUTPUT", 617, 541);
    add (new Toggle (s, "stutterOn"), 616, 506, 52, 26);

    knob ("tapeTime", "TIME", 778, 541); knob ("tapeSpeed", "SPEED", 901, 541);
    knob ("tapeMix", "MIX", 1154, 541);
    add (new Knob (s, "tapeCurve", "CURVE", false), 968, 541, 114, 134);
    add (new Selector (s, "tapeCurve"), 966, 651, 130, 30);
    add (new Toggle (s, "tapeOn"), 1155, 506, 52, 26);

    knob ("distDrive", "DRIVE", 146, 750); knob ("distTone", "TONE", 283, 750);
    knob ("distMix", "MIX", 419, 750);
    add (new Selector (s, "distMode"), 503, 809, 132, 40);
    add (new Toggle (s, "distOn"), 580, 719, 52, 26);

    knob ("phoneLowCut", "LOW CUT", 756, 750); knob ("phoneHighCut", "HIGH CUT", 890, 750);
    knob ("phoneReso", "RESONANCE", 1017, 750); knob ("phoneMix", "MIX", 1152, 750);
    add (new Toggle (s, "phoneOn"), 1154, 718, 52, 26);

    add (new AlgorithmBar (s, "modAlgo"), 97, 950, 548, 36);
    knob ("modRate", "RATE", 154, 985); knob ("modDepth", "DEPTH", 291, 985);
    knob ("modWidth", "WIDTH", 435, 985); knob ("modMix", "MIX", 576, 985);
    add (new Toggle (s, "modOn"), 588, 920, 52, 26);

    knob ("verbSize", "SIZE", 760, 962); knob ("verbDecay", "DECAY", 893, 962);
    knob ("verbTone", "TONE", 1024, 962); knob ("verbMix", "MIX", 1153, 962);
    add (new Toggle (s, "verbOn"), 1154, 920, 52, 26);

    juce::TextButton* buttons[] = { &capture, &playWord, &preview, &drag };
    const int xs[] = { 60, 362, 650, 938 }, ws[] = { 278, 266, 265, 275 };
    for (int i = 0; i < 4; ++i)
    {
        buttons[i]->setBounds (xs[i], 417, ws[i], 60);
        addAndMakeVisible (buttons[i]);
    }
    drag.setTooltip (juce::String::fromUTF8 ("Arrastra a la playlist de FL, o haz clic para guardar el WAV"));
    preview.onClick = [this] { auto& e = processor.capture;
                               if (e.isPlaying() && e.playingKind() == 2) e.stop(); else processor.preview(); };
    drag.onDragOut = [this]
    {
        const auto file = processor.exportToFile();
        if (file.existsAsFile())
            juce::DragAndDropContainer::performExternalDragDropOfFiles ({ file.getFullPathName() }, false, &drag);
    };
    drag.onClick = [this] { if (! drag.dragged) exportAs(); };

    juce::Path cog;
    cog.addStar ({ 0.0f, 0.0f }, 8, 18.0f, 24.0f, 0.2f);
    cog.addEllipse (-9.0f, -9.0f, 18.0f, 18.0f);
    cog.setUsingNonZeroWinding (false);
    gear.setShape (cog, false, true, false);
    gear.setBounds (1154, 66, 48, 48);
    gear.onClick = [this] { showSettings(); };
    addAndMakeVisible (gear);
    capture.getProperties().set ("primary", true);
    capture.onClick = [this] { processor.capture.toggleCapture(); };
    playWord.onClick = [this] { auto& e = processor.capture;
                               if (e.isPlaying() && e.playingKind() == 1) e.stop(); else processor.playWord(); };
    setSize (width, height);
    startTimerHz (30);
    timerCallback();
}

void VFCSCanvas::timerCallback()
{
    auto& engine = processor.capture;
    const double rate = engine.sampleRate();
    const bool recording = engine.isRecording(), hasTake = engine.length() > 0 && ! recording;

    capture.setButtonText (recording ? "STOP" : "CAPTURE");
    const bool word = engine.isPlaying() && engine.playingKind() == 1, fx = engine.isPlaying() && engine.playingKind() == 2;
    playWord.setButtonText (word ? "STOP" : "PLAY WORD");
    preview.setButtonText (fx ? "STOP" : "PREVIEW");
    const bool usable = hasTake && engine.selectionEnd() > engine.selectionStart();
    for (auto* button : { &playWord, &preview, static_cast<juce::TextButton*> (&drag) })
    {
        button->setEnabled (usable);
        button->setAlpha (usable ? 1.0f : 0.55f);
    }

    juce::String t = "Sin captura";
    if (rate > 0.0 && recording)
        t = "GRABANDO  " + juce::String (engine.length() / rate, 1) + " / " + juce::String (engine.maxSeconds.load(), 1) + " s";
    else if (rate > 0.0 && hasTake)
        t = juce::String (engine.length() / rate, 1) + " s TAKE  |  WORD "
            + juce::String (juce::roundToInt ((engine.selectionEnd() - engine.selectionStart()) * 1000.0 / rate)) + " ms";
    if (t != sourceText) { sourceText = t; repaint (200, 145, 360, 44); }
    waveform.refresh();

    if (! juce::approximatelyEqual (processor.hostBpm.load(), shownBpm)
        || processor.sigNum.load() != shownNum || processor.sigDen.load() != shownDen)
        repaint (800, 40, 320, 100);
}

void VFCSCanvas::paint (juce::Graphics& g)
{
    g.fillAll (colours::background);
    drawGlowPanel (g, { 24.0f, 18.0f, 1228.0f, 1184.0f }, 46.0f, 0.8f);

    auto text = [&g] (const juce::String& t, int x, int y, int w, int h, float size,
                      juce::Justification j = juce::Justification::centred)
    { g.setFont (font (size)); g.drawText (t, x, y, w, h, j); };

    // Logo
    g.setColour (colours::cyan);
    const float bars[] = { 28, 56, 92, 66, 42, 18 };
    for (int i = 0; i < 6; ++i)
        g.fillRoundedRectangle (108.0f + 17.0f * (float) i, 94.0f - bars[i] * 0.5f, 10.0f, bars[i], 5.0f);
    g.setFont (font (82.0f).italicised());
    g.drawText ("VFCS", 246, 40, 300, 80, juce::Justification::centredLeft);
    g.setColour (colours::text);
    g.setFont (font (22.0f, false).italicised());
    g.drawText ("by Prod Gebe", 340, 108, 170, 26, juce::Justification::centredRight);

    // BPM y compás leídos del host
    shownBpm = processor.hostBpm.load(); shownNum = processor.sigNum.load(); shownDen = processor.sigDen.load();
    drawGlowPanel (g, { 806.0f, 68.0f, 130.0f, 44.0f }, 9.0f);
    drawGlowPanel (g, { 975.0f, 68.0f, 132.0f, 44.0f }, 9.0f);
    g.setColour (colours::text);
    text ("BPM", 806, 42, 130, 24, 17.0f);       text (juce::String (juce::roundToInt (shownBpm)), 806, 68, 130, 44, 28.0f);
    text ("HOST SYNC", 806, 114, 130, 20, 13.0f);
    text ("TIME SIG", 975, 42, 132, 24, 17.0f);  text (juce::String (shownNum) + "/" + juce::String (shownDen), 975, 68, 132, 44, 28.0f);
    text ("QUANTIZE", 975, 114, 132, 20, 13.0f);

    // Origen y forma de onda (vacía hasta la captura)
    g.setColour (colours::text);
    text ("SOURCE", 86, 152, 100, 30, 20.0f, juce::Justification::centredLeft);
    drawGlowPanel (g, { 202.0f, 147.0f, 354.0f, 38.0f }, 19.0f);
    g.setColour (colours::text);
    text (sourceText, 222, 147, 300, 38, 17.0f, juce::Justification::centredLeft);
    drawGlowPanel (g, { 61.0f, 196.0f, 1155.0f, 203.0f }, 22.0f, 0.35f);

    const juce::Rectangle<float> panels[] = { { 61, 494, 627, 196 }, { 706, 495, 517, 196 },
        { 62, 707, 595, 185 }, { 678, 709, 545, 183 }, { 63, 911, 596, 210 }, { 679, 911, 546, 210 } };
    const char* names[] = { "STUTTER", "TAPE STOP", "DISTORTION", "PHONE", "MODULATION", "BACKVERB" };
    for (int i = 0; i < 6; ++i)
    {
        drawGlowPanel (g, panels[i], 20.0f);
        g.setColour (colours::text);
        text (names[i], (int) panels[i].getX() + 25, (int) panels[i].getY() + 7, 220, 28, 24.0f, juce::Justification::centredLeft);
    }
    text ("MODE", 503, 778, 132, 24, 17.0f);

    text ("v1.0.0", 64, 1160, 100, 26, 16.0f, juce::Justification::centredLeft);
    text (juce::String::fromUTF8 ("WINDOWS \xe2\x80\xa2 VST3"), 1010, 1160, 200, 26, 16.0f, juce::Justification::centredRight);
}

void VFCSCanvas::exportAs()
{
    chooser = std::make_unique<juce::FileChooser> ("Exportar WAV", AudioExporter::folder().getChildFile ("VFCS.wav"), "*.wav");
    AudioExporter::folder().createDirectory();
    juce::Component::SafePointer<VFCSCanvas> safe (this);
    chooser->launchAsync (juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles
                              | juce::FileBrowserComponent::warnAboutOverwriting,
                          [safe] (const juce::FileChooser& fc)
                          {
                              if (safe != nullptr && fc.getResult() != juce::File())
                                  safe->processor.exportToFile (fc.getResult().withFileExtension ("wav"));
                          });
}

// Ajustes y presets en un menú: la interfaz aprobada no cambia.
void VFCSCanvas::showSettings()
{
    auto& state = processor.apvts.state;
    juce::Component::SafePointer<VFCSCanvas> safe (this);
    juce::PopupMenu menu, presets, length, format, quality, scale;
    const auto names = VFCSProcessor::presetNames();
    for (int i = 0; i < names.size(); ++i)
        presets.addItem (names[i], [safe, i] { if (safe) safe->processor.applyPreset (i); });
    for (int seconds : { 12, 30, 60 })
        length.addItem (juce::String (seconds) + " s", true, juce::roundToInt (processor.capture.maxSeconds.load()) == seconds,
                        [safe, seconds] { if (safe) { safe->processor.capture.maxSeconds = seconds;
                                                      safe->processor.apvts.state.setProperty ("maxSeconds", seconds, nullptr); } });
    auto option = [&] (juce::PopupMenu& m, const char* key, int value, int fallback, const juce::String& label)
    {
        m.addItem (label, true, (int) state.getProperty (key, fallback) == value,
                   [safe, key, value] { if (safe) safe->processor.apvts.state.setProperty (key, value, nullptr); });
    };
    option (format, "bits", 24, 24, "WAV 24 bits"); option (format, "bits", 32, 24, "WAV 32 bits float");
    option (quality, "oversampling", 1, 2, "2x"); option (quality, "oversampling", 2, 2, "4x");
    option (quality, "oversampling", 3, 2, "8x");
    for (int percent : { 50, 70, 85, 100 })
        scale.addItem (juce::String (percent) + "%", [safe, percent]
        {
            if (safe)
                if (auto* editor = safe->findParentComponentOfClass<juce::AudioProcessorEditor>())
                    editor->setSize (width * percent / 100, height * percent / 100);
        });
    menu.addSubMenu ("Presets", presets);
    menu.addSubMenu (juce::String::fromUTF8 ("Duración máxima de captura"), length);
    menu.addSubMenu ("Formato de export", format);
    menu.addSubMenu ("Oversampling", quality);
    menu.addSubMenu (juce::String::fromUTF8 ("Tamaño de interfaz"), scale);
    menu.addItem ("Abrir carpeta de exports", [] { AudioExporter::folder().createDirectory(); AudioExporter::folder().startAsProcess(); });
    menu.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (gear));
}

VFCSEditor::VFCSEditor (VFCSProcessor& p) : AudioProcessorEditor (p), canvas (p)
{
    setLookAndFeel (&lookAndFeel);
    addAndMakeVisible (canvas);
    canvas.sendLookAndFeelChange();
    setResizable (true, true);
    setResizeLimits (637, 617, VFCSCanvas::width, VFCSCanvas::height);
    getConstrainer()->setFixedAspectRatio ((double) VFCSCanvas::width / VFCSCanvas::height);
    setSize (892, 864);
}

VFCSEditor::~VFCSEditor() { setLookAndFeel (nullptr); }

void VFCSEditor::resized()
{
    canvas.setTransform (juce::AffineTransform::scale ((float) getWidth() / VFCSCanvas::width));
}
