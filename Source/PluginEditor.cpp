#include "PluginEditor.h"

void StudioMasterEditor::Canvas::paint (juce::Graphics& g)
{
    using namespace theme;
    g.fillAll (bg);
    juce::Rectangle<float> r (16, 10, 400, 30);
    const std::pair<const char*, juce::Colour> words[] { { "THE ", red }, { "MANAGER ", white }, { "FACTORY", red } };
    for (auto& w : words)
    {
        const auto f = font (25, true);
        const float width = juce::GlyphArrangement::getStringWidth (f, w.first);
        text (g, w.first, r.withWidth (width + 4), 25, w.second, juce::Justification::centredLeft, true);
        r.removeFromLeft (width);
    }
    text (g, "STUDIO MASTER", { 17, 40, 300, 18 }, 14, white, juce::Justification::centredLeft, true);
    g.setColour (red); g.fillRect (0.0f, 64.0f, (float) getWidth(), 2.0f);
}

StudioMasterEditor::StudioMasterEditor (StudioMasterProcessor& p) : AudioProcessorEditor (p), proc (p), view (p)
{
    setLookAndFeel (&look);
    addAndMakeVisible (canvas);
    for (auto* c : std::initializer_list<juce::Component*> { &levels, &loudness, &spectrum, &stereo, &tonal, &es, &en, &config, &reset,
             &lr, &ms, &lows, &historyButton, &prev, &next, &save, &remove, &minimal, &standard, &precision, &presetBox, &presetName,
             &target, &tolerance, &limit })
        canvas.addAndMakeVisible (c);

    for (auto* s : { &target, &tolerance, &limit })
    {
        s->setSliderStyle (juce::Slider::LinearBar);
        s->setSliderSnapsToMousePosition (false);
    }
    using A = juce::AudioProcessorValueTreeState::SliderAttachment;
    targetA = std::make_unique<A> (proc.apvts, "target", target);
    toleranceA = std::make_unique<A> (proc.apvts, "tolerance", tolerance);
    limitA = std::make_unique<A> (proc.apvts, "tplimit", limit);

    const auto& state = proc.apvts.state;
    view.english = state.getProperty ("english", false);
    view.midSide = state.getProperty ("midSide", false);
    view.mode = juce::jlimit (0, 2, (int) state.getProperty ("mode", 2));
    scale = juce::jlimit (0.6f, 2.0f, (float) state.getProperty ("scale", 1.0f));

    auto language = [this] (bool english) { view.english = english; proc.apvts.state.setProperty ("english", english, nullptr); refreshTexts(); };
    es.onClick = [language] { language (false); };
    en.onClick = [language] { language (true); };
    auto channels = [this] (bool m) { view.midSide = m; proc.apvts.state.setProperty ("midSide", m, nullptr); refreshTexts(); };
    lr.onClick = [channels] { channels (false); };
    ms.onClick = [channels] { channels (true); };
    minimal.onClick = [this] { setMode (0); };
    standard.onClick = [this] { setMode (1); };
    precision.onClick = [this] { setMode (2); };
    lows.onClick = [this] { view.lowZoom = ! view.lowZoom; refreshTexts(); };
    reset.onClick = [this] { proc.resetMeters(); view.spectrum.clear(); view.timeline.fill (-100.0f); view.scope.fill ({}); };
    config.onClick = [this] { showSettings(); };
    historyButton.onClick = [this] { showHistory(); };
    prev.onClick = [this] { step (-1); };
    next.onClick = [this] { step (1); };
    presetBox.onChange = [this] { proc.presets.load (presetBox.getText()); shownPreset = proc.presets.current(); confirmDelete = false; refreshTexts(); };
    save.onClick = [this]
    {
        if (proc.presets.save (presetName.getText())) { presetName.clear(); refreshPresets(); }
        else presetName.setText ({}), presetName.grabKeyboardFocus();
    };
    remove.onClick = [this]
    {
        if (PresetManager::isFactory (proc.presets.current())) return;
        if (confirmDelete) { proc.presets.remove (proc.presets.current()); refreshPresets(); }
        confirmDelete = ! confirmDelete;
        refreshTexts();
    };

    refreshPresets();
    refreshTexts();
    setResizable (true, true);
    setMode (view.mode);
    startTimerHz (30);
}

void StudioMasterEditor::setMode (int mode)
{
    view.mode = mode;
    proc.apvts.state.setProperty ("mode", mode, nullptr);
    const float s = scale;
    const int w = designWidth();
    setResizeLimits (juce::roundToInt (w * 0.6f), 492, w * 2, designHeight * 2);
    getConstrainer()->setFixedAspectRatio (w / (double) designHeight);
    setSize (juce::roundToInt (w * s), juce::roundToInt (designHeight * s));
    layout();
    refreshTexts();
}

void StudioMasterEditor::resized()
{
    scale = getWidth() / (float) designWidth();
    proc.apvts.state.setProperty ("scale", scale, nullptr);
    canvas.setTransform (juce::AffineTransform::scale (scale));
    canvas.setBounds (0, 0, designWidth(), designHeight);
}

void StudioMasterEditor::layout()
{
    const bool full = view.mode > 0;
    const int w = designWidth();
    canvas.setBounds (0, 0, w, designHeight);
    reset.setBounds (w - 100, 18, 88, 30);
    config.setBounds (w - 144, 18, 38, 30);
    en.setBounds (w - 186, 18, 36, 30);
    es.setBounds (w - 224, 18, 36, 30);

    levels.setBounds (12, 76, 200, 678);
    limit.setBounds (26, 264, 172, 28);
    spectrum.setBounds (224, 76, 684, 400);
    stereo.setBounds (224, 488, 340, 266);
    tonal.setBounds (576, 488, 332, 266);
    lr.setBounds (794, 84, 48, 24);
    ms.setBounds (846, 84, 48, 24);
    lows.setBounds (590, 714, 304, 28);
    for (auto* c : std::initializer_list<juce::Component*> { &spectrum, &stereo, &tonal, &lr, &ms, &lows })
        c->setVisible (full);

    const int x = full ? 920 : 224;
    loudness.setBounds (x, 76, w - 12 - x, 678);
    const int inner = loudness.getWidth() - 30, half = inner / 2;
    target.setBounds (x + 15, 376, half - 6, 28);
    tolerance.setBounds (x + 15 + half, 376, half - 6, 28);
    historyButton.setBounds (x + 15, 712, inner, 30);

    prev.setBounds (12, 772, 30, 32);
    presetBox.setBounds (46, 772, full ? 260 : 170, 32);
    next.setBounds (presetBox.getRight() + 4, 772, 30, 32);
    presetName.setBounds (next.getRight() + 12, 772, 180, 32);
    save.setBounds (presetName.getRight() + 4, 772, 80, 32);
    remove.setBounds (save.getRight() + 4, 772, 90, 32);
    presetName.setVisible (full); save.setVisible (full); remove.setVisible (full);
    const int mw = full ? 100 : 78, mx = w - 12 - 3 * mw;
    minimal.setBounds (mx, 772, mw - 4, 32);
    standard.setBounds (mx + mw, 772, mw - 4, 32);
    precision.setBounds (mx + 2 * mw, 772, mw, 32);
}

void StudioMasterEditor::refreshTexts()
{
    config.setButtonText ("...");
    reset.setButtonText (view.tr ("REINICIAR", "RESET"));
    standard.setButtonText (view.tr ("ESTÁNDAR", "STANDARD"));
    precision.setButtonText (view.tr ("PRECISIÓN", "PRECISION"));
    lows.setButtonText (view.lowZoom ? view.tr ("VER ESPECTRO COMPLETO", "SHOW FULL SPECTRUM") : view.tr ("REVISAR GRAVES", "CHECK LOW END"));
    historyButton.setButtonText (view.tr ("HISTORIAL", "HISTORY"));
    save.setButtonText (view.tr ("GUARDAR", "SAVE"));
    remove.setButtonText (confirmDelete ? view.tr ("¿SEGURO?", "SURE?") : view.tr ("ELIMINAR", "DELETE"));
    remove.setEnabled (! PresetManager::isFactory (proc.presets.current()));
    presetName.setTextToShowWhenEmpty (view.tr ("Nombre del preset", "Preset name"), theme::grey);
    es.setToggleState (! view.english, juce::dontSendNotification);
    en.setToggleState (view.english, juce::dontSendNotification);
    lr.setToggleState (! view.midSide, juce::dontSendNotification);
    ms.setToggleState (view.midSide, juce::dontSendNotification);
    minimal.setToggleState (view.mode == 0, juce::dontSendNotification);
    standard.setToggleState (view.mode == 1, juce::dontSendNotification);
    precision.setToggleState (view.mode == 2, juce::dontSendNotification);
    canvas.repaint();
}

void StudioMasterEditor::refreshPresets()
{
    presetBox.clear (juce::dontSendNotification);
    const auto names = proc.presets.names();
    presetBox.addItemList (names, 1);
    shownPreset = proc.presets.current();
    presetBox.setSelectedItemIndex (names.indexOf (shownPreset), juce::dontSendNotification);
    refreshTexts();
}

void StudioMasterEditor::step (int delta)
{
    const int n = presetBox.getNumItems();
    presetBox.setSelectedItemIndex ((juce::jmax (0, presetBox.getSelectedItemIndex()) + delta + n) % n);
}

void StudioMasterEditor::showSettings()
{
    juce::PopupMenu m;
    for (int pct : { 60, 75, 100, 125, 150 })
        m.addItem (pct, view.tr ("Tamaño ", "Size ") + juce::String (pct) + " %");
    m.addSeparator();
    m.addItem (1, view.tr ("Restaurar configuración predeterminada", "Restore default settings"));
    juce::Component::SafePointer<StudioMasterEditor> safe (this);
    m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (config), [safe] (int id)
    {
        if (safe == nullptr || id == 0) return;
        if (id == 1) { safe->proc.presets.load ("Predeterminado"); safe->refreshPresets(); return; }
        safe->scale = id / 100.0f;
        safe->setMode (safe->view.mode);
    });
}

void StudioMasterEditor::showHistory()
{
    auto list = std::make_unique<juce::TextEditor>();
    list->setMultiLine (true);
    list->setReadOnly (true);
    juce::String s;
    for (auto& w : proc.history)
        s << w.time.formatted ("%H:%M:%S") << "  " << LoudnessSection::warningName (view, w.type) << "\n";
    list->setText (s.isEmpty() ? view.tr ("Sin avisos", "No alerts") : s);
    list->setSize (340, 260);
    juce::CallOutBox::launchAsynchronously (std::move (list), getLocalArea (&historyButton, historyButton.getLocalBounds()), this);
}

void StudioMasterEditor::tick()
{
    auto& a = proc.analyzer;
    {
        const auto read = a.fifo.read (a.fifo.getNumReady());
        auto take = [&] (int start, int count)
        {
            for (int i = start; i < start + count; ++i)
            {
                const float l = a.fifoL[(size_t) i], r = a.fifoR[(size_t) i];
                view.spectrum.push (l, r);
                view.scope[(size_t) view.scopePos] = { l, r };
                view.scopePos = (view.scopePos + 1) % (int) view.scope.size();
            }
        };
        take (read.startIndex1, read.blockSize1);
        take (read.startIndex2, read.blockSize2);
    }
    const double sr = proc.getSampleRate() > 0 ? proc.getSampleRate() : 48000;
    view.spectrum.update (sr, view.midSide, view.mode == 2 ? 48 : 31, 20.0f, view.lowZoom ? 250.0f : 20000.0f);
    proc.bassExcess = view.spectrum.bandShare[0] > -90 && view.spectrum.bandShare[0] - proc.presets.get ("refLow") > 4;

    if (++ticks % 6 == 0) // 5 puntos por segundo, 60 s
    {
        std::rotate (view.timeline.begin(), view.timeline.begin() + 1, view.timeline.end());
        view.timeline.back() = a.out.shortTerm;
    }
    if (shownPreset != proc.presets.current()) refreshPresets();
    for (auto* c : std::initializer_list<juce::Component*> { &levels, &loudness, &spectrum, &stereo, &tonal })
        c->repaint();
}
