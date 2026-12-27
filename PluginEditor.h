#pragma once
#include "PluginProcessor.h"
#include "GUI/VFCSComponents.h"
#include "GUI/VFCSWaveform.h"

// Todo se dibuja en las coordenadas de la imagen aprobada (1274 x 1234) y se escala.
// Arrastrar: WAV a la playlist. Clic: guardar como...
struct DragButton : juce::TextButton
{
    using juce::TextButton::TextButton;
    std::function<void()> onDragOut;
    bool dragged = false;
    void mouseDown (const juce::MouseEvent& e) override { dragged = false; juce::TextButton::mouseDown (e); }
    void mouseDrag (const juce::MouseEvent& e) override
    {
        if (isEnabled() && ! dragged && e.getDistanceFromDragStart() > 8) { dragged = true; onDragOut(); }
    }
};

class VFCSCanvas : public juce::Component, private juce::Timer
{
public:
    static constexpr int width = 1274, height = 1234;
    explicit VFCSCanvas (VFCSProcessor&);
    void paint (juce::Graphics&) override;
private:
    void timerCallback() override;
    VFCSProcessor& processor;
    VFCSWaveform waveform;
    juce::String sourceText;
    juce::OwnedArray<juce::Component> controls;
    juce::TextButton capture { "CAPTURE" }, playWord { "PLAY WORD" }, preview { "PREVIEW" };
    DragButton drag { "DRAG TO DAW" };
    juce::ShapeButton gear { "Ajustes", vfcs::colours::text, vfcs::colours::cyan, vfcs::colours::cyan };
    std::unique_ptr<juce::FileChooser> chooser;
    void showSettings();
    void exportAs();
    double shownBpm = 0.0;
    int shownNum = 0, shownDen = 0;
};

class VFCSEditor : public juce::AudioProcessorEditor
{
public:
    explicit VFCSEditor (VFCSProcessor&);
    ~VFCSEditor() override;
    void resized() override;
private:
    vfcs::LookAndFeel lookAndFeel;
    VFCSCanvas canvas;
    juce::TooltipWindow tooltips { this };
};
