#include "PluginProcessor.h"
#include "PluginEditor.h"

namespace {
    // x колонок (левый край) из конфига
    constexpr int gainX = 64;
    constexpr int panX = 128;
    constexpr int inputX = 640;
    constexpr int outputX = 704;

    void setupFader(juce::Slider& slider){
        slider.setSliderStyle(juce::Slider::LinearVertical);
        slider.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 32, 28);
    }

    // подпись по центру колонки
    void drawColumnText(juce::Graphics& g, const juce::String& s, int columnX, float y){
        Theme::drawCentered(g, s, { columnX - 24.0f, y, 80.0f, 20.0f });
    }
}

GainLabAudioProcessorEditor::GainLabAudioProcessorEditor(
    GainLabAudioProcessor& p): AudioProcessorEditor(&p),audioProcessor(p),
    inputMeter(p.getInputLevel()),
    outputMeter(p.getOutputLevel()){
    setLookAndFeel(&lookAndFeel);

    setupFader(gainSlider);
    setupFader(panSlider);
    addAndMakeVisible(gainSlider);
    addAndMakeVisible(panSlider);
    addAndMakeVisible(inputMeter);
    addAndMakeVisible(outputMeter);

    gainAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
            audioProcessor.getParameters(),
            PluginParameters::gainId,
            gainSlider
        );
    panAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
            audioProcessor.getParameters(),
            PluginParameters::panId,
            panSlider
        );

    // в поле 32 px число показываем целым; точное значение можно ввести с клавиатуры (клик по числу)
    gainSlider.textFromValueFunction = [](double v) -> juce::String {
        return Theme::signedText((float) v, PluginParameters::minGainDb, PluginParameters::displayDecimals);
    };
    gainSlider.updateText();

    setBufferedToImage(true); // фон рисуется один раз
    setSize(800, 600);
}

GainLabAudioProcessorEditor::~GainLabAudioProcessorEditor(){
    setLookAndFeel(nullptr);
}

void GainLabAudioProcessorEditor::paint (juce::Graphics& g){
    const auto bounds = getLocalBounds().toFloat();
    g.fillAll(Theme::bgStart); // за скруглёнными углами

    g.setGradientFill(juce::ColourGradient(Theme::bgStart, 96.0f, 560.0f,
                                           Theme::bgEnd, 368.0f, 144.0f, false));
    g.fillRoundedRectangle(bounds, 16.0f);
    g.setColour(Theme::bgStroke);
    g.drawRoundedRectangle(bounds.reduced(1.0f), 15.0f, 2.0f);

    // заголовки
    drawColumnText(g, "Gain", gainX, 32.0f);
    drawColumnText(g, "Pan", panX, 32.0f);
    drawColumnText(g, "In", inputX, 32.0f);
    drawColumnText(g, "Out", outputX, 32.0f);

    // единицы под цифрами (у панорамы их нет)
    drawColumnText(g, "dB", gainX, 570.0f);
    drawColumnText(g, "dB", inputX, 570.0f);
    drawColumnText(g, "dB", outputX, 570.0f);

    // шкала уровней между индикаторами
    for (int db : { -24, -18, -12, -9, -6, -3, -1, 0, 3, 12 }){
        const float y = Theme::colTopY + LevelMeter::dbToY((float) db);
        Theme::drawCentered(g, Theme::signedText((float) db, LevelMeter::floorDb),
                            { inputX + Theme::colWidth, y - 7.0f, Theme::colWidth, 14.0f },
                            Theme::text.withAlpha(0.6f), 10.0f);
    }

    // подсказки панорамы справа от фейдера
    g.setColour(Theme::text);
    g.setFont(Theme::font());
    g.drawText("L", 175, 50, 20, 20, juce::Justification::centredLeft, false);
    g.drawText("C", 175, 290, 20, 20, juce::Justification::centredLeft, false);
    g.drawText("R", 175, 527, 20, 20, juce::Justification::centredLeft, false);
}

void GainLabAudioProcessorEditor::resized(){
    const int top = (int) Theme::colTopY;
    const int w = (int) Theme::colWidth;
    const int h = (int) Theme::columnH;
    const int pad = (int) Theme::pad;
    // у фейдеров запас pad со всех сторон под тень ручки
    gainSlider.setBounds(gainX - pad, top - pad, w + 2 * pad, h + 2 * pad);
    panSlider.setBounds(panX - pad, top - pad, w + 2 * pad, h + 2 * pad);
    inputMeter.setBounds(inputX, top, w, h);
    outputMeter.setBounds(outputX, top, w, h);
}
