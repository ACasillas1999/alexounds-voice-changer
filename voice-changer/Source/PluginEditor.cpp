#include "PluginProcessor.h"
#include "PluginEditor.h"

#include <cmath>

//==============================================================================
AudioPluginAudioProcessorEditor::AudioPluginAudioProcessorEditor (AudioPluginAudioProcessor& p)
    : AudioProcessorEditor (&p), processorRef (p)
{
    auto styleSlider = [] (juce::Slider& slider, const juce::String& suffix)
    {
        slider.setSliderStyle (juce::Slider::LinearHorizontal);
        slider.setTextBoxStyle (juce::Slider::TextBoxRight, false, 92, 24);
        slider.setTextValueSuffix (" " + suffix);
    };

    auto styleResetButton = [] (juce::TextButton& button)
    {
        button.setClickingTogglesState (false);
        button.setColour (juce::TextButton::buttonColourId, juce::Colour::fromRGB (48, 64, 86));
        button.setColour (juce::TextButton::buttonOnColourId, juce::Colour::fromRGB (62, 81, 108));
        button.setColour (juce::TextButton::textColourOffId, juce::Colour::fromRGB (222, 232, 245));
    };

    configurePanel (voicePanel, "Voces");
    configurePanel (echoPanel, "Eco");
    configurePanel (spacePanel, "Espacio");
    configurePanel (proPanel, "Pro FX");
    configurePanel (monitorPanel, "Monitor");
    configurePanel (recordingPanel, "Grabacion y Edicion");
    configurePanel (sidebarPanel, "Dock");
    appIconPath = createAppIcon();
    voiceIconPath = createMicrophoneIcon();
    echoIconPath = createEchoIcon();
    spaceIconPath = createSpaceIcon();
    proIconPath = createProIcon();
    monitorIconPath = createMonitorIcon();

    addAndMakeVisible (voicePanel);
    addAndMakeVisible (echoPanel);
    addAndMakeVisible (spacePanel);
    addAndMakeVisible (proPanel);
    addAndMakeVisible (monitorPanel);
    addAndMakeVisible (recordingPanel);
    addAndMakeVisible (sidebarPanel);

    titleLabel.setText ("Alexounds Voice Changer", juce::dontSendNotification);
    titleLabel.setFont (juce::FontOptions (24.0f, juce::Font::bold));
    titleLabel.setJustificationType (juce::Justification::centredLeft);
    addAndMakeVisible (titleLabel);

    styleResetButton (resetAllButton);
    resetAllButton.onClick = [this] { resetAllSections(); };
    addAndMakeVisible (resetAllButton);

    styleResetButton (maximizeWindowButton);
    maximizeWindowButton.onClick = [this] { toggleWindowMaximize(); };
    addAndMakeVisible (maximizeWindowButton);

    voiceLabel.setText ("Voz", juce::dontSendNotification);
    addAndMakeVisible (voiceLabel);

    voiceSelector.addItemList (juce::StringArray { "Natural", "Grave", "Aguda", "Robot", "Radio",
                                                   "Gigante", "Nino", "Ardilla", "Demonio",
                                                   "Susurro", "Telefono", "Metalica", "Alien",
                                                   "Masculina 1", "Masculina 2", "Masculina 3", "Masculina 4",
                                                   "Femenina 1", "Femenina 2", "Femenina 3", "Femenina 4",
                                                   "Personalizada" }, 1);
    addAndMakeVisible (voiceSelector);
    styleResetButton (resetVoiceButton);
    resetVoiceButton.onClick = [this] { resetVoiceSection(); };
    addAndMakeVisible (resetVoiceButton);

    inputLabel.setText ("Input Gain", juce::dontSendNotification);
    addAndMakeVisible (inputLabel);
    styleSlider (inputGainSlider, "dB");
    addAndMakeVisible (inputGainSlider);

    mixLabel.setText ("Mix Voz", juce::dontSendNotification);
    addAndMakeVisible (mixLabel);
    styleSlider (mixSlider, "%");
    addAndMakeVisible (mixSlider);

    volumeLabel.setText ("Volume", juce::dontSendNotification);
    addAndMakeVisible (volumeLabel);
    styleSlider (volumeSlider, "%");
    addAndMakeVisible (volumeSlider);

    outputLabel.setText ("Output Gain", juce::dontSendNotification);
    addAndMakeVisible (outputLabel);
    styleSlider (outputGainSlider, "dB");
    addAndMakeVisible (outputGainSlider);

    robotLabel.setText ("Robot Freq", juce::dontSendNotification);
    addAndMakeVisible (robotLabel);
    styleSlider (robotFreqSlider, "Hz");
    addAndMakeVisible (robotFreqSlider);

    customPitchLabel.setText ("Pitch Custom", juce::dontSendNotification);
    addAndMakeVisible (customPitchLabel);
    styleSlider (customPitchSlider, "st");
    addAndMakeVisible (customPitchSlider);

    selfMonitorLabel.setText ("Autoescucha", juce::dontSendNotification);
    addAndMakeVisible (selfMonitorLabel);
    addAndMakeVisible (selfMonitorToggle);

    selfMonitorLevelLabel.setText ("Nivel Monitor", juce::dontSendNotification);
    addAndMakeVisible (selfMonitorLevelLabel);
    styleSlider (selfMonitorLevelSlider, "%");
    addAndMakeVisible (selfMonitorLevelSlider);

    echoTimeLabel.setText ("Echo Time", juce::dontSendNotification);
    addAndMakeVisible (echoTimeLabel);
    styleSlider (echoTimeSlider, "ms");
    addAndMakeVisible (echoTimeSlider);

    echoMixLabel.setText ("Echo Mix", juce::dontSendNotification);
    addAndMakeVisible (echoMixLabel);
    styleSlider (echoMixSlider, "%");
    addAndMakeVisible (echoMixSlider);

    echoFeedbackLabel.setText ("Echo Fdbk", juce::dontSendNotification);
    addAndMakeVisible (echoFeedbackLabel);
    styleSlider (echoFeedbackSlider, "%");
    addAndMakeVisible (echoFeedbackSlider);

    echoToneLabel.setText ("Echo Tone", juce::dontSendNotification);
    addAndMakeVisible (echoToneLabel);
    styleSlider (echoToneSlider, "%");
    addAndMakeVisible (echoToneSlider);

    echoPingPongLabel.setText ("PingPong", juce::dontSendNotification);
    addAndMakeVisible (echoPingPongLabel);
    addAndMakeVisible (echoPingPongToggle);
    styleResetButton (resetEchoButton);
    resetEchoButton.onClick = [this] { resetEchoSection(); };
    addAndMakeVisible (resetEchoButton);

    spaceTypeLabel.setText ("Tipo", juce::dontSendNotification);
    addAndMakeVisible (spaceTypeLabel);
    spaceTypeSelector.addItemList (juce::StringArray { "Off", "Espacio pequeno", "Salon", "Catedral" }, 1);
    addAndMakeVisible (spaceTypeSelector);
    styleResetButton (resetSpaceButton);
    resetSpaceButton.onClick = [this] { resetSpaceSection(); };
    addAndMakeVisible (resetSpaceButton);

    spaceMixLabel.setText ("Space Mix", juce::dontSendNotification);
    addAndMakeVisible (spaceMixLabel);
    styleSlider (spaceMixSlider, "%");
    addAndMakeVisible (spaceMixSlider);

    spaceDampingLabel.setText ("Damping", juce::dontSendNotification);
    addAndMakeVisible (spaceDampingLabel);
    styleSlider (spaceDampingSlider, "%");
    addAndMakeVisible (spaceDampingSlider);

    gateLabel.setText ("Gate Thresh", juce::dontSendNotification);
    addAndMakeVisible (gateLabel);
    styleSlider (gateSlider, "dB");
    addAndMakeVisible (gateSlider);

    driveLabel.setText ("Drive", juce::dontSendNotification);
    addAndMakeVisible (driveLabel);
    styleSlider (driveSlider, "%");
    addAndMakeVisible (driveSlider);

    stereoWidthLabel.setText ("Stereo Width", juce::dontSendNotification);
    addAndMakeVisible (stereoWidthLabel);
    styleSlider (stereoWidthSlider, "%");
    addAndMakeVisible (stereoWidthSlider);

    softLimiterLabel.setText ("Soft Limiter", juce::dontSendNotification);
    addAndMakeVisible (softLimiterLabel);
    addAndMakeVisible (softLimiterToggle);
    styleResetButton (resetProButton);
    resetProButton.onClick = [this] { resetProSection(); };
    addAndMakeVisible (resetProButton);

    monitorInputLabel.setText ("Entrada", juce::dontSendNotification);
    addAndMakeVisible (monitorInputLabel);
    monitorOutputLabel.setText ("Salida", juce::dontSendNotification);
    addAndMakeVisible (monitorOutputLabel);
    monitorClipLabel.setText ("OK", juce::dontSendNotification);
    monitorClipLabel.setJustificationType (juce::Justification::centred);
    addAndMakeVisible (monitorClipLabel);

    recordingStatusLabel.setText ("Estado: listo", juce::dontSendNotification);
    addAndMakeVisible (recordingStatusLabel);

    takeSelectorLabel.setText ("Toma", juce::dontSendNotification);
    addAndMakeVisible (takeSelectorLabel);
    addAndMakeVisible (takeSelector);
    takeSelector.onChange = [this] { refreshWaveformCache(); };

    takeLengthLabel.setText ("Duracion: 00:00", juce::dontSendNotification);
    takeLengthLabel.setJustificationType (juce::Justification::centredRight);
    addAndMakeVisible (takeLengthLabel);

    waveformZoomLabel.setText ("Zoom", juce::dontSendNotification);
    addAndMakeVisible (waveformZoomLabel);
    styleSlider (waveformZoomSlider, "x");
    waveformZoomSlider.setRange (1.0, 16.0, 0.1);
    waveformZoomSlider.setValue (1.0);
    waveformZoomSlider.onValueChange = [this] { repaint (waveformBounds); };
    addAndMakeVisible (waveformZoomSlider);

    waveformScrollLabel.setText ("Desplazar", juce::dontSendNotification);
    addAndMakeVisible (waveformScrollLabel);
    styleSlider (waveformScrollSlider, "%");
    waveformScrollSlider.setRange (0.0, 100.0, 0.1);
    waveformScrollSlider.setValue (0.0);
    waveformScrollSlider.onValueChange = [this] { repaint (waveformBounds); };
    addAndMakeVisible (waveformScrollSlider);

    trimStartLabel.setText ("Trim Inicio", juce::dontSendNotification);
    addAndMakeVisible (trimStartLabel);
    styleSlider (trimStartSlider, "ms");
    trimStartSlider.setRange (0.0, 5000.0, 1.0);
    addAndMakeVisible (trimStartSlider);

    trimEndLabel.setText ("Trim Final", juce::dontSendNotification);
    addAndMakeVisible (trimEndLabel);
    styleSlider (trimEndSlider, "ms");
    trimEndSlider.setRange (0.0, 5000.0, 1.0);
    addAndMakeVisible (trimEndSlider);

    normalizeLabel.setText ("Normalize", juce::dontSendNotification);
    addAndMakeVisible (normalizeLabel);
    styleSlider (normalizeSlider, "dBFS");
    normalizeSlider.setRange (-24.0, -0.1, 0.1);
    normalizeSlider.setValue (-1.0);
    addAndMakeVisible (normalizeSlider);

    fadeInLabel.setText ("Fade In", juce::dontSendNotification);
    addAndMakeVisible (fadeInLabel);
    styleSlider (fadeInSlider, "ms");
    fadeInSlider.setRange (0.0, 3000.0, 1.0);
    addAndMakeVisible (fadeInSlider);

    fadeOutLabel.setText ("Fade Out", juce::dontSendNotification);
    addAndMakeVisible (fadeOutLabel);
    styleSlider (fadeOutSlider, "ms");
    fadeOutSlider.setRange (0.0, 3000.0, 1.0);
    addAndMakeVisible (fadeOutSlider);

    styleResetButton (recordStartButton);
    styleResetButton (recordStopButton);
    styleResetButton (playTakeButton);
    styleResetButton (stopTakeButton);
    styleResetButton (saveTakeButton);
    styleResetButton (deleteTakeButton);
    styleResetButton (applyTakeEditsButton);

    recordStartButton.setColour (juce::TextButton::buttonColourId, juce::Colour::fromRGB (122, 28, 36));
    recordStartButton.setColour (juce::TextButton::buttonOnColourId, juce::Colour::fromRGB (162, 40, 52));
    recordStartButton.setColour (juce::TextButton::textColourOffId, juce::Colour::fromRGB (244, 226, 228));

    addAndMakeVisible (recordStartButton);
    addAndMakeVisible (recordStopButton);
    addAndMakeVisible (playTakeButton);
    addAndMakeVisible (stopTakeButton);
    addAndMakeVisible (saveTakeButton);
    addAndMakeVisible (deleteTakeButton);
    addAndMakeVisible (applyTakeEditsButton);

    recordStartButton.onClick = [this]
    {
        if (processorRef.startRecordingTake())
            recordingStatusLabel.setText ("Estado: grabando...", juce::dontSendNotification);
    };

    recordStopButton.onClick = [this]
    {
        if (processorRef.stopRecordingTake())
        {
            refreshTakeSelector();
            takeSelector.setSelectedItemIndex (juce::jmax (0, takeSelector.getNumItems() - 1), juce::dontSendNotification);
            refreshWaveformCache();
            recordingStatusLabel.setText ("Estado: toma guardada", juce::dontSendNotification);
        }
    };

    playTakeButton.onClick = [this]
    {
        if (processorRef.startTakePlayback (getSelectedTakeIndex()))
            recordingStatusLabel.setText ("Estado: reproduciendo toma", juce::dontSendNotification);
    };

    stopTakeButton.onClick = [this]
    {
        processorRef.stopTakePlayback();
        recordingStatusLabel.setText ("Estado: reproduccion detenida", juce::dontSendNotification);
    };

    saveTakeButton.onClick = [this]
    {
        const auto takeIndex = getSelectedTakeIndex();
        if (takeIndex < 0)
            return;

        const auto defaultFile = juce::File::getSpecialLocation (juce::File::userDocumentsDirectory)
                                     .getNonexistentChildFile ("voice-take", ".wav", false);
        saveFileChooser = std::make_unique<juce::FileChooser> ("Exportar toma como WAV", defaultFile, "*.wav");

        constexpr int chooserFlags = juce::FileBrowserComponent::saveMode
                                   | juce::FileBrowserComponent::canSelectFiles
                                   | juce::FileBrowserComponent::warnAboutOverwriting;

        saveFileChooser->launchAsync (chooserFlags, [this, takeIndex] (const juce::FileChooser& chooser)
        {
            const auto selected = chooser.getResult();
            if (selected == juce::File())
            {
                saveFileChooser.reset();
                return;
            }

            const auto target = selected.withFileExtension (".wav");
            const auto exported = processorRef.exportTakeToWav (takeIndex, target);
            recordingStatusLabel.setText (exported ? "Estado: WAV exportado" : "Estado: error al exportar",
                                          juce::dontSendNotification);
            saveFileChooser.reset();
        });
    };

    deleteTakeButton.onClick = [this]
    {
        if (processorRef.deleteTake (getSelectedTakeIndex()))
        {
            refreshTakeSelector();
            refreshWaveformCache();
            recordingStatusLabel.setText ("Estado: toma eliminada", juce::dontSendNotification);
        }
    };

    applyTakeEditsButton.onClick = [this]
    {
        const auto edited = processorRef.applyEditsToTake (getSelectedTakeIndex(),
                                                           trimStartSlider.getValue(),
                                                           trimEndSlider.getValue(),
                                                           static_cast<float> (normalizeSlider.getValue()),
                                                           fadeInSlider.getValue(),
                                                           fadeOutSlider.getValue());

        if (edited)
        {
            refreshTakeSelector();
            refreshWaveformCache();
            recordingStatusLabel.setText ("Estado: edicion aplicada", juce::dontSendNotification);
        }
        else
        {
            recordingStatusLabel.setText ("Estado: edicion invalida", juce::dontSendNotification);
        }
    };

    infoLabel.setText ("Layout con Dock lateral tipo OBS: transporte, edicion y monitor dedicados.",
                       juce::dontSendNotification);
    infoLabel.setJustificationType (juce::Justification::centredLeft);
    addAndMakeVisible (infoLabel);

    auto& state = processorRef.getValueTreeState();
    voiceAttachment = std::make_unique<ComboBoxAttachment> (state, "voice", voiceSelector);
    spaceTypeAttachment = std::make_unique<ComboBoxAttachment> (state, "spaceType", spaceTypeSelector);
    inputGainAttachment = std::make_unique<SliderAttachment> (state, "inputGainDb", inputGainSlider);
    mixAttachment = std::make_unique<SliderAttachment> (state, "mixPercent", mixSlider);
    volumeAttachment = std::make_unique<SliderAttachment> (state, "volumePercent", volumeSlider);
    outputGainAttachment = std::make_unique<SliderAttachment> (state, "outputGainDb", outputGainSlider);
    robotFreqAttachment = std::make_unique<SliderAttachment> (state, "robotFreqHz", robotFreqSlider);
    customPitchAttachment = std::make_unique<SliderAttachment> (state, "customPitchSemitones", customPitchSlider);
    selfMonitorLevelAttachment = std::make_unique<SliderAttachment> (state, "selfMonitorLevelPercent", selfMonitorLevelSlider);
    echoTimeAttachment = std::make_unique<SliderAttachment> (state, "echoTimeMs", echoTimeSlider);
    echoMixAttachment = std::make_unique<SliderAttachment> (state, "echoMixPercent", echoMixSlider);
    echoFeedbackAttachment = std::make_unique<SliderAttachment> (state, "echoFeedbackPercent", echoFeedbackSlider);
    echoToneAttachment = std::make_unique<SliderAttachment> (state, "echoTonePercent", echoToneSlider);
    spaceMixAttachment = std::make_unique<SliderAttachment> (state, "spaceMixPercent", spaceMixSlider);
    spaceDampingAttachment = std::make_unique<SliderAttachment> (state, "spaceDampingPercent", spaceDampingSlider);
    gateAttachment = std::make_unique<SliderAttachment> (state, "gateThresholdDb", gateSlider);
    driveAttachment = std::make_unique<SliderAttachment> (state, "drivePercent", driveSlider);
    stereoWidthAttachment = std::make_unique<SliderAttachment> (state, "stereoWidthPercent", stereoWidthSlider);
    softLimiterAttachment = std::make_unique<ButtonAttachment> (state, "softLimiter", softLimiterToggle);
    echoPingPongAttachment = std::make_unique<ButtonAttachment> (state, "echoPingPong", echoPingPongToggle);
    selfMonitorAttachment = std::make_unique<ButtonAttachment> (state, "selfMonitorEnabled", selfMonitorToggle);

    refreshTakeSelector();
    refreshWaveformCache();

    setSize (1280, 900);
    setResizable (true, true);
    setResizeLimits (1120, 720, 2200, 1400);
    startTimerHz (30);
}

AudioPluginAudioProcessorEditor::~AudioPluginAudioProcessorEditor()
{
    stopTimer();
}

//==============================================================================
void AudioPluginAudioProcessorEditor::paint (juce::Graphics& g)
{
    auto area = getLocalBounds().toFloat();
    juce::ColourGradient gradient (juce::Colour::fromRGB (21, 27, 36),
                                   area.getTopLeft(),
                                   juce::Colour::fromRGB (8, 12, 18),
                                   area.getBottomRight(),
                                   false);
    g.setGradientFill (gradient);
    g.fillAll();

    g.setColour (juce::Colour::fromRGB (90, 105, 125));
    g.drawRoundedRectangle (getLocalBounds().toFloat().reduced (8.0f), 10.0f, 1.0f);

    const auto iconColour = juce::Colour::fromRGB (214, 224, 236).withAlpha (0.92f);
    if (! appIconBounds.isEmpty())
        drawIcon (g, appIconPath, appIconBounds.toFloat(), iconColour);

    auto iconFromResetButton = [] (const juce::TextButton& button)
    {
        auto iconBounds = button.getBounds().translated (-26, 0);
        iconBounds.setWidth (16);
        return iconBounds.toFloat();
    };

    drawIcon (g, voiceIconPath, iconFromResetButton (resetVoiceButton), iconColour.withAlpha (0.9f));
    drawIcon (g, echoIconPath, iconFromResetButton (resetEchoButton), iconColour.withAlpha (0.9f));
    drawIcon (g, spaceIconPath, iconFromResetButton (resetSpaceButton), iconColour.withAlpha (0.9f));
    drawIcon (g, proIconPath, iconFromResetButton (resetProButton), iconColour.withAlpha (0.9f));

    auto monitorIconArea = monitorPanel.getBounds().reduced (14).removeFromTop (18).removeFromRight (18).toFloat();
    drawIcon (g, monitorIconPath, monitorIconArea, iconColour.withAlpha (0.86f));

    auto drawWaveform = [this, &g]
    {
        if (waveformBounds.isEmpty())
            return;

        auto waveformArea = waveformBounds;

        g.setColour (juce::Colour::fromRGB (16, 22, 32));
        g.fillRoundedRectangle (waveformArea.toFloat(), 6.0f);
        g.setColour (juce::Colour::fromRGB (82, 96, 118));
        g.drawRoundedRectangle (waveformArea.toFloat(), 6.0f, 1.0f);

        if (waveformBuffer.getNumChannels() <= 0 || waveformBuffer.getNumSamples() <= 0)
        {
            g.setColour (juce::Colour::fromRGB (160, 176, 198));
            g.drawFittedText ("Graba una toma para ver la forma de onda", waveformArea, juce::Justification::centred, 1);
            return;
        }

        const auto totalSamples = waveformBuffer.getNumSamples();
        const auto zoom = juce::jmax (1.0, waveformZoomSlider.getValue());
        auto visibleSamples = juce::jmax (256, static_cast<int> (std::lround (static_cast<double> (totalSamples) / zoom)));
        visibleSamples = juce::jmin (visibleSamples, totalSamples);
        const auto maxStart = juce::jmax (0, totalSamples - visibleSamples);
        const auto scrollPercent = juce::jlimit (0.0, 100.0, waveformScrollSlider.getValue()) * 0.01;
        const auto startSample = static_cast<int> (std::lround (static_cast<double> (maxStart) * scrollPercent));

        const auto channelsToDraw = juce::jmin (2, waveformBuffer.getNumChannels());
        const auto laneGap = 4;
        const auto laneHeight = (waveformArea.getHeight() - ((channelsToDraw - 1) * laneGap)) / juce::jmax (1, channelsToDraw);

        for (int channel = 0; channel < channelsToDraw; ++channel)
        {
            auto lane = waveformArea.removeFromTop (laneHeight);
            if (channel < channelsToDraw - 1)
                waveformArea.removeFromTop (laneGap);

            const auto* src = waveformBuffer.getReadPointer (channel);
            const auto centerY = lane.getCentreY();
            g.setColour (juce::Colour::fromRGB (56, 79, 108));
            g.drawHorizontalLine (centerY, static_cast<float> (lane.getX()), static_cast<float> (lane.getRight()));
            g.setColour (juce::Colour::fromRGB (72, 158, 248));

            for (int x = lane.getX(); x < lane.getRight(); ++x)
            {
                const auto normA = static_cast<double> (x - lane.getX()) / static_cast<double> (juce::jmax (1, lane.getWidth()));
                const auto normB = static_cast<double> (x - lane.getX() + 1) / static_cast<double> (juce::jmax (1, lane.getWidth()));
                auto i0 = startSample + static_cast<int> (std::floor (normA * static_cast<double> (visibleSamples)));
                auto i1 = startSample + static_cast<int> (std::ceil (normB * static_cast<double> (visibleSamples)));
                i0 = juce::jlimit (0, totalSamples - 1, i0);
                i1 = juce::jlimit (i0 + 1, totalSamples, i1);

                auto minValue = 1.0f;
                auto maxValue = -1.0f;
                for (int i = i0; i < i1; ++i)
                {
                    minValue = juce::jmin (minValue, src[i]);
                    maxValue = juce::jmax (maxValue, src[i]);
                }

                const auto topY = juce::jmap (juce::jlimit (-1.0f, 1.0f, maxValue), -1.0f, 1.0f,
                                              static_cast<float> (lane.getBottom()), static_cast<float> (lane.getY()));
                const auto bottomY = juce::jmap (juce::jlimit (-1.0f, 1.0f, minValue), -1.0f, 1.0f,
                                                 static_cast<float> (lane.getBottom()), static_cast<float> (lane.getY()));
                g.drawVerticalLine (x, topY, bottomY);
            }
        }
    };

    drawWaveform();

    auto drawMeter = [&g] (juce::Rectangle<int> bounds, float value, juce::Colour colour)
    {
        g.setColour (juce::Colour::fromRGB (24, 30, 40));
        g.fillRoundedRectangle (bounds.toFloat(), 4.0f);

        auto fill = bounds;
        fill.setWidth (static_cast<int> (static_cast<float> (bounds.getWidth()) * juce::jlimit (0.0f, 1.0f, value)));
        g.setColour (colour);
        g.fillRoundedRectangle (fill.toFloat(), 4.0f);

        g.setColour (juce::Colour::fromRGB (82, 96, 118));
        g.drawRoundedRectangle (bounds.toFloat(), 4.0f, 1.0f);
    };

    drawMeter (inputMeterBounds, displayInputMeter, juce::Colour::fromRGB (55, 180, 250));
    drawMeter (outputMeterBounds, displayOutputMeter, displayClipState ? juce::Colour::fromRGB (242, 85, 75)
                                                                       : juce::Colour::fromRGB (80, 224, 140));
}

void AudioPluginAudioProcessorEditor::resized()
{
    auto full = getLocalBounds().reduced (14);
    auto titleRow = full.removeFromTop (32);
    resetAllButton.setBounds (titleRow.removeFromRight (124));
    titleRow.removeFromRight (8);
    maximizeWindowButton.setBounds (titleRow.removeFromRight (124));
    auto titleIconRow = titleRow.removeFromLeft (30);
    appIconBounds = titleIconRow.reduced (5);
    titleLabel.setBounds (titleRow);
    full.removeFromTop (6);

    const auto panelGap = 10;

    auto infoRow = full.removeFromBottom (30);
    infoLabel.setBounds (infoRow);
    full.removeFromBottom (4);

    const auto sidebarWidth = juce::jlimit (300, 430, static_cast<int> (static_cast<float> (getWidth()) * 0.26f));
    auto sidebarBounds = full.removeFromLeft (sidebarWidth);
    full.removeFromLeft (panelGap);
    auto mainBounds = full;

    sidebarPanel.setBounds (sidebarBounds);

    const auto recordingHeight = juce::jmax (280, static_cast<int> (mainBounds.getHeight() * 0.42f));
    auto recordingRow = mainBounds.removeFromTop (recordingHeight);
    recordingPanel.setBounds (recordingRow);
    mainBounds.removeFromTop (panelGap);

    auto upperRow = mainBounds.removeFromTop ((mainBounds.getHeight() - panelGap) / 2);
    mainBounds.removeFromTop (panelGap);
    auto lowerRow = mainBounds;

    auto upperLeft = upperRow.removeFromLeft ((upperRow.getWidth() - panelGap) / 2);
    upperRow.removeFromLeft (panelGap);
    auto upperRight = upperRow;

    auto lowerLeft = lowerRow.removeFromLeft ((lowerRow.getWidth() - panelGap) / 2);
    lowerRow.removeFromLeft (panelGap);
    auto lowerRight = lowerRow;

    voicePanel.setBounds (upperLeft);
    echoPanel.setBounds (upperRight);
    spacePanel.setBounds (lowerLeft);
    proPanel.setBounds (lowerRight);

    auto dockArea = sidebarPanel.getBounds().reduced (12);
    dockArea.removeFromTop (2);

    auto statusRow = dockArea.removeFromTop (22);
    recordingStatusLabel.setBounds (statusRow.removeFromLeft (juce::jmax (140, statusRow.getWidth() * 2 / 3)));
    takeLengthLabel.setBounds (statusRow);
    dockArea.removeFromTop (8);

    auto transportTop = dockArea.removeFromTop (30);
    const auto dockGap = 6;
    auto dockButtonWidth = juce::jmax (76, (transportTop.getWidth() - (dockGap * 2)) / 3);
    recordStartButton.setBounds (transportTop.removeFromLeft (dockButtonWidth));
    transportTop.removeFromLeft (dockGap);
    recordStopButton.setBounds (transportTop.removeFromLeft (dockButtonWidth));
    transportTop.removeFromLeft (dockGap);
    playTakeButton.setBounds (transportTop);

    dockArea.removeFromTop (6);
    auto transportBottom = dockArea.removeFromTop (30);
    stopTakeButton.setBounds (transportBottom.removeFromLeft (dockButtonWidth));
    transportBottom.removeFromLeft (dockGap);
    saveTakeButton.setBounds (transportBottom.removeFromLeft (dockButtonWidth));
    transportBottom.removeFromLeft (dockGap);
    deleteTakeButton.setBounds (transportBottom);

    dockArea.removeFromTop (8);
    auto takeRow = dockArea.removeFromTop (30);
    takeSelectorLabel.setBounds (takeRow.removeFromLeft (52));
    takeSelector.setBounds (takeRow);

    auto placeDockRow = [] (juce::Rectangle<int>& area, juce::Label& label, juce::Slider& slider)
    {
        auto row = area.removeFromTop (28);
        label.setBounds (row.removeFromLeft (86));
        slider.setBounds (row);
        area.removeFromTop (4);
    };

    placeDockRow (dockArea, waveformZoomLabel, waveformZoomSlider);
    placeDockRow (dockArea, waveformScrollLabel, waveformScrollSlider);
    placeDockRow (dockArea, trimStartLabel, trimStartSlider);
    placeDockRow (dockArea, trimEndLabel, trimEndSlider);
    placeDockRow (dockArea, normalizeLabel, normalizeSlider);
    placeDockRow (dockArea, fadeInLabel, fadeInSlider);
    placeDockRow (dockArea, fadeOutLabel, fadeOutSlider);

    dockArea.removeFromTop (4);
    applyTakeEditsButton.setBounds (dockArea.removeFromTop (30));
    dockArea.removeFromTop (8);

    auto monitorHeight = juce::jmax (120, dockArea.getHeight());
    monitorPanel.setBounds (sidebarPanel.getBounds().withTrimmedTop (sidebarPanel.getHeight() - monitorHeight - 8).reduced (8));

    auto recArea = recordingPanel.getBounds().reduced (14);
    recArea.removeFromTop (16);
    waveformBounds = recArea;

    auto monitorArea = monitorPanel.getBounds().reduced (14);
    monitorArea.removeFromTop (20);
    auto meterRow1 = monitorArea.removeFromTop (36);
    monitorInputLabel.setBounds (meterRow1.removeFromLeft (110));
    inputMeterBounds = meterRow1;

    monitorArea.removeFromTop (8);
    auto meterRow2 = monitorArea.removeFromTop (36);
    monitorOutputLabel.setBounds (meterRow2.removeFromLeft (110));
    auto clipBounds = meterRow2.removeFromRight (56).reduced (2);
    outputMeterBounds = meterRow2;
    monitorClipLabel.setBounds (clipBounds);

    // Legacy panel layout below (voice/echo/space/pro) remains unchanged.
    auto voiceArea = voicePanel.getBounds().reduced (14);
    auto voiceHeader = voiceArea.removeFromTop (26);
    resetVoiceButton.setBounds (voiceHeader.removeFromRight (96));
    voiceArea.removeFromTop (2);
    auto voiceTop = voiceArea.removeFromTop (32);
    voiceLabel.setBounds (voiceTop.removeFromLeft (110));
    voiceSelector.setBounds (voiceTop);
    voiceArea.removeFromTop (8);

    auto placeRow = [] (juce::Rectangle<int>& area, juce::Label& label, juce::Slider& slider)
    {
        auto row = area.removeFromTop (30);
        label.setBounds (row.removeFromLeft (110));
        slider.setBounds (row);
        area.removeFromTop (4);
    };

    placeRow (voiceArea, inputLabel, inputGainSlider);
    placeRow (voiceArea, mixLabel, mixSlider);
    placeRow (voiceArea, volumeLabel, volumeSlider);
    placeRow (voiceArea, outputLabel, outputGainSlider);
    placeRow (voiceArea, robotLabel, robotFreqSlider);
    placeRow (voiceArea, customPitchLabel, customPitchSlider);
    auto selfMonitorRow = voiceArea.removeFromTop (30);
    selfMonitorLabel.setBounds (selfMonitorRow.removeFromLeft (110));
    selfMonitorToggle.setBounds (selfMonitorRow.removeFromLeft (150));
    voiceArea.removeFromTop (4);
    placeRow (voiceArea, selfMonitorLevelLabel, selfMonitorLevelSlider);

    auto echoArea = echoPanel.getBounds().reduced (14);
    auto echoHeader = echoArea.removeFromTop (26);
    resetEchoButton.setBounds (echoHeader.removeFromRight (96));
    echoArea.removeFromTop (2);
    placeRow (echoArea, echoTimeLabel, echoTimeSlider);
    placeRow (echoArea, echoMixLabel, echoMixSlider);
    placeRow (echoArea, echoFeedbackLabel, echoFeedbackSlider);
    placeRow (echoArea, echoToneLabel, echoToneSlider);

    auto pingRow = echoArea.removeFromTop (30);
    echoPingPongLabel.setBounds (pingRow.removeFromLeft (110));
    echoPingPongToggle.setBounds (pingRow.removeFromLeft (150));

    auto spaceArea = spacePanel.getBounds().reduced (14);
    auto spaceHeader = spaceArea.removeFromTop (26);
    resetSpaceButton.setBounds (spaceHeader.removeFromRight (106));
    spaceArea.removeFromTop (2);
    auto typeRow = spaceArea.removeFromTop (32);
    spaceTypeLabel.setBounds (typeRow.removeFromLeft (110));
    spaceTypeSelector.setBounds (typeRow);
    spaceArea.removeFromTop (6);
    placeRow (spaceArea, spaceMixLabel, spaceMixSlider);
    placeRow (spaceArea, spaceDampingLabel, spaceDampingSlider);

    auto proArea = proPanel.getBounds().reduced (14);
    auto proHeader = proArea.removeFromTop (26);
    resetProButton.setBounds (proHeader.removeFromRight (96));
    proArea.removeFromTop (2);
    placeRow (proArea, gateLabel, gateSlider);
    placeRow (proArea, driveLabel, driveSlider);
    placeRow (proArea, stereoWidthLabel, stereoWidthSlider);
    auto limiterRow = proArea.removeFromTop (30);
    softLimiterLabel.setBounds (limiterRow.removeFromLeft (110));
    softLimiterToggle.setBounds (limiterRow.removeFromLeft (130));
}

void AudioPluginAudioProcessorEditor::timerCallback()
{
    if (! topLevelTitleApplied)
    {
        if (auto* topComponent = getTopLevelComponent(); topComponent != this)
        {
            topComponent->setName ("Alexounds Voice Changer");
            topLevelTitleApplied = true;
        }
    }

    if (! maximizeApplied)
    {
        if (auto* topComponent = getTopLevelComponent(); topComponent != this)
        {
            if (auto* topLevel = dynamic_cast<juce::ResizableWindow*> (topComponent))
            {
                if (const auto* display = juce::Desktop::getInstance().getDisplays().getDisplayForRect (topLevel->getScreenBounds()))
                {
                    restoredWindowBounds = topLevel->getBounds();
                    topLevel->setBounds (display->userArea);
                    maximizeApplied = true;
                    windowIsMaximized = true;
                    maximizeWindowButton.setButtonText ("Restaurar");
                }
            }
        }
    }

    displayInputMeter = processorRef.getInputMeterLevel();
    displayOutputMeter = processorRef.getOutputMeterLevel();
    displayClipState = processorRef.getOutputClipping();

    monitorClipLabel.setText (displayClipState ? "CLIP" : "OK", juce::dontSendNotification);
    monitorClipLabel.setColour (juce::Label::textColourId,
                                displayClipState ? juce::Colour::fromRGB (255, 110, 95)
                                                 : juce::Colour::fromRGB (120, 240, 160));

    const auto takeCount = processorRef.getTakeCount();
    const auto recordingNow = processorRef.isRecordingTake();
    const auto playbackNow = processorRef.isTakePlaybackActive();

    if (takeCount != cachedTakeCount)
    {
        refreshTakeSelector();
        refreshWaveformCache();
    }

    if (recordingNow != cachedRecordingState || playbackNow != cachedPlaybackState)
    {
        cachedRecordingState = recordingNow;
        cachedPlaybackState = playbackNow;

        if (recordingNow)
            recordingStatusLabel.setText ("Estado: grabando...", juce::dontSendNotification);
        else if (playbackNow)
            recordingStatusLabel.setText ("Estado: reproduciendo toma", juce::dontSendNotification);
        else
            recordingStatusLabel.setText ("Estado: listo", juce::dontSendNotification);
    }

    const auto takeIndex = getSelectedTakeIndex();
    const auto takeSeconds = processorRef.getTakeLengthSeconds (takeIndex);
    const auto totalSeconds = juce::jmax (0, static_cast<int> (std::lround (takeSeconds)));
    takeLengthLabel.setText (juce::String::formatted ("Duracion: %02d:%02d", totalSeconds / 60, totalSeconds % 60),
                             juce::dontSendNotification);

    repaint (monitorPanel.getBounds());
}

void AudioPluginAudioProcessorEditor::toggleWindowMaximize()
{
    if (auto* topComponent = getTopLevelComponent(); topComponent != this)
    {
        if (auto* topLevel = dynamic_cast<juce::ResizableWindow*> (topComponent))
        {
            if (! windowIsMaximized)
            {
                restoredWindowBounds = topLevel->getBounds();
                if (const auto* display = juce::Desktop::getInstance().getDisplays().getDisplayForRect (topLevel->getScreenBounds()))
                    topLevel->setBounds (display->userArea);

                windowIsMaximized = true;
                maximizeApplied = true;
                maximizeWindowButton.setButtonText ("Restaurar");
                return;
            }

            if (! restoredWindowBounds.isEmpty())
                topLevel->setBounds (restoredWindowBounds);

            windowIsMaximized = false;
            maximizeWindowButton.setButtonText ("Maximizar");
        }
    }
}

void AudioPluginAudioProcessorEditor::setParameterValue (const juce::String& paramId, float plainValue)
{
    if (auto* param = processorRef.getValueTreeState().getParameter (paramId))
    {
        param->beginChangeGesture();
        param->setValueNotifyingHost (param->convertTo0to1 (plainValue));
        param->endChangeGesture();
    }
}

void AudioPluginAudioProcessorEditor::refreshTakeSelector()
{
    const auto names = processorRef.getTakeNames();
    const auto previous = takeSelector.getSelectedItemIndex();
    takeSelector.clear (juce::dontSendNotification);

    if (names.isEmpty())
    {
        takeSelector.addItem ("(sin tomas)", 1);
        takeSelector.setSelectedItemIndex (0, juce::dontSendNotification);
    }
    else
    {
        takeSelector.addItemList (names, 1);
        takeSelector.setSelectedItemIndex (juce::jlimit (0, names.size() - 1, previous), juce::dontSendNotification);
    }

    cachedTakeCount = names.size();
}

void AudioPluginAudioProcessorEditor::refreshWaveformCache()
{
    const auto selected = getSelectedTakeIndex();
    if (selected < 0)
    {
        waveformBuffer.setSize (0, 0);
        waveformSampleRate = 0.0;
        waveformTakeIndex = -1;
        repaint (waveformBounds);
        return;
    }

    if (selected != waveformTakeIndex)
        waveformScrollSlider.setValue (0.0, juce::dontSendNotification);

    juce::AudioBuffer<float> copy;
    double sampleRate = 0.0;
    if (processorRef.getTakeCopy (selected, copy, sampleRate))
    {
        waveformBuffer = std::move (copy);
        waveformSampleRate = sampleRate;
        waveformTakeIndex = selected;
    }
    else
    {
        waveformBuffer.setSize (0, 0);
        waveformSampleRate = 0.0;
        waveformTakeIndex = -1;
    }

    repaint (waveformBounds);
}

int AudioPluginAudioProcessorEditor::getSelectedTakeIndex() const
{
    if (cachedTakeCount <= 0)
        return -1;

    const auto selected = takeSelector.getSelectedItemIndex();
    if (! juce::isPositiveAndBelow (selected, cachedTakeCount))
        return -1;

    return selected;
}

void AudioPluginAudioProcessorEditor::resetVoiceSection()
{
    setParameterValue ("voice", 0.0f);
    setParameterValue ("inputGainDb", 0.0f);
    setParameterValue ("mixPercent", 100.0f);
    setParameterValue ("volumePercent", 100.0f);
    setParameterValue ("outputGainDb", 0.0f);
    setParameterValue ("robotFreqHz", 80.0f);
    setParameterValue ("customPitchSemitones", 0.0f);
    setParameterValue ("selfMonitorEnabled", 0.0f);
    setParameterValue ("selfMonitorLevelPercent", 60.0f);
}

void AudioPluginAudioProcessorEditor::resetEchoSection()
{
    setParameterValue ("echoTimeMs", 280.0f);
    setParameterValue ("echoMixPercent", 18.0f);
    setParameterValue ("echoFeedbackPercent", 35.0f);
    setParameterValue ("echoTonePercent", 60.0f);
    setParameterValue ("echoPingPong", 0.0f);
}

void AudioPluginAudioProcessorEditor::resetSpaceSection()
{
    setParameterValue ("spaceType", 0.0f);
    setParameterValue ("spaceMixPercent", 25.0f);
    setParameterValue ("spaceDampingPercent", 45.0f);
}

void AudioPluginAudioProcessorEditor::resetProSection()
{
    setParameterValue ("gateThresholdDb", -62.0f);
    setParameterValue ("drivePercent", 0.0f);
    setParameterValue ("stereoWidthPercent", 100.0f);
    setParameterValue ("softLimiter", 1.0f);
}

void AudioPluginAudioProcessorEditor::resetAllSections()
{
    resetVoiceSection();
    resetEchoSection();
    resetSpaceSection();
    resetProSection();
}

juce::Path AudioPluginAudioProcessorEditor::createMicrophoneIcon()
{
    juce::Path p;
    p.addRoundedRectangle (7.0f, 2.0f, 10.0f, 11.0f, 4.8f);
    p.startNewSubPath (12.0f, 13.2f);
    p.lineTo (12.0f, 18.2f);
    p.startNewSubPath (8.0f, 20.5f);
    p.lineTo (16.0f, 20.5f);
    p.startNewSubPath (5.6f, 12.2f);
    p.addCentredArc (12.0f, 12.2f, 6.4f, 6.0f, 0.0f, juce::MathConstants<float>::pi * 0.12f, juce::MathConstants<float>::pi * 0.88f, true);
    return p;
}

juce::Path AudioPluginAudioProcessorEditor::createEchoIcon()
{
    juce::Path p;
    p.addEllipse (3.0f, 10.0f, 2.6f, 2.6f);
    p.startNewSubPath (6.5f, 11.3f);
    p.addCentredArc (8.3f, 11.3f, 3.0f, 3.0f, 0.0f, -1.05f, 1.05f, true);
    p.startNewSubPath (8.7f, 11.3f);
    p.addCentredArc (10.4f, 11.3f, 4.8f, 4.8f, 0.0f, -1.03f, 1.03f, true);
    p.startNewSubPath (11.6f, 11.3f);
    p.addCentredArc (13.2f, 11.3f, 6.6f, 6.6f, 0.0f, -1.02f, 1.02f, true);
    return p;
}

juce::Path AudioPluginAudioProcessorEditor::createSpaceIcon()
{
    juce::Path p;
    p.addRectangle (4.0f, 6.0f, 12.0f, 12.0f);
    p.startNewSubPath (4.0f, 6.0f);
    p.lineTo (8.2f, 3.0f);
    p.lineTo (20.2f, 3.0f);
    p.lineTo (16.0f, 6.0f);
    p.startNewSubPath (16.0f, 6.0f);
    p.lineTo (20.2f, 3.0f);
    p.lineTo (20.2f, 15.0f);
    p.lineTo (16.0f, 18.0f);
    p.startNewSubPath (16.0f, 18.0f);
    p.lineTo (4.0f, 18.0f);
    return p;
}

juce::Path AudioPluginAudioProcessorEditor::createProIcon()
{
    juce::Path p;
    p.startNewSubPath (6.0f, 4.0f);
    p.lineTo (6.0f, 20.0f);
    p.startNewSubPath (12.0f, 4.0f);
    p.lineTo (12.0f, 20.0f);
    p.startNewSubPath (18.0f, 4.0f);
    p.lineTo (18.0f, 20.0f);
    p.addEllipse (4.2f, 8.4f, 3.6f, 3.6f);
    p.addEllipse (10.2f, 14.2f, 3.6f, 3.6f);
    p.addEllipse (16.2f, 6.0f, 3.6f, 3.6f);
    return p;
}

juce::Path AudioPluginAudioProcessorEditor::createMonitorIcon()
{
    juce::Path p;
    p.addRoundedRectangle (4.0f, 12.0f, 3.4f, 8.0f, 1.0f);
    p.addRoundedRectangle (10.0f, 8.0f, 3.4f, 12.0f, 1.0f);
    p.addRoundedRectangle (16.0f, 5.0f, 3.4f, 15.0f, 1.0f);
    return p;
}

juce::Path AudioPluginAudioProcessorEditor::createAppIcon()
{
    juce::Path p;
    p.addRoundedRectangle (2.0f, 4.0f, 20.0f, 14.0f, 5.0f);
    p.startNewSubPath (8.0f, 18.0f);
    p.lineTo (6.2f, 22.0f);
    p.lineTo (11.2f, 18.0f);
    p.startNewSubPath (7.0f, 11.0f);
    p.lineTo (9.6f, 11.0f);
    p.lineTo (11.6f, 8.6f);
    p.lineTo (13.8f, 13.4f);
    p.lineTo (16.8f, 10.4f);
    return p;
}

void AudioPluginAudioProcessorEditor::drawIcon (juce::Graphics& g,
                                                 const juce::Path& iconPath,
                                                 juce::Rectangle<float> area,
                                                 juce::Colour colour)
{
    if (area.isEmpty() || iconPath.isEmpty())
        return;

    const auto fit = area.reduced (1.0f);
    const auto transform = iconPath.getTransformToScaleToFit (fit, true);
    g.setColour (colour.withAlpha (0.17f));
    g.fillPath (iconPath, transform);

    const auto strokeWidth = juce::jmax (1.2f, fit.getWidth() * 0.10f);
    g.setColour (colour);
    g.strokePath (iconPath,
                  juce::PathStrokeType (strokeWidth, juce::PathStrokeType::curved, juce::PathStrokeType::rounded),
                  transform);
}

void AudioPluginAudioProcessorEditor::configurePanel (juce::GroupComponent& panel, const juce::String& title)
{
    panel.setText (title);
    panel.setTextLabelPosition (juce::Justification::left);
    panel.setColour (juce::GroupComponent::outlineColourId, juce::Colour::fromRGB (90, 104, 126));
    panel.setColour (juce::GroupComponent::textColourId, juce::Colour::fromRGB (202, 214, 230));
}
