#pragma once

#include "PluginProcessor.h"

//==============================================================================
class AudioPluginAudioProcessorEditor final : public juce::AudioProcessorEditor,
                                              private juce::Timer
{
public:
    explicit AudioPluginAudioProcessorEditor (AudioPluginAudioProcessor&);
    ~AudioPluginAudioProcessorEditor() override;

    //==============================================================================
    void paint (juce::Graphics&) override;
    void resized() override;

private:
    using SliderAttachment = juce::AudioProcessorValueTreeState::SliderAttachment;
    using ComboBoxAttachment = juce::AudioProcessorValueTreeState::ComboBoxAttachment;
    using ButtonAttachment = juce::AudioProcessorValueTreeState::ButtonAttachment;
    void timerCallback() override;
    static void configurePanel (juce::GroupComponent& panel, const juce::String& title);
    static juce::Path createMicrophoneIcon();
    static juce::Path createEchoIcon();
    static juce::Path createSpaceIcon();
    static juce::Path createProIcon();
    static juce::Path createMonitorIcon();
    static juce::Path createAppIcon();
    static void drawIcon (juce::Graphics& g, const juce::Path& iconPath, juce::Rectangle<float> area, juce::Colour colour);
    void toggleWindowMaximize();
    void refreshTakeSelector();
    void refreshWaveformCache();
    int getSelectedTakeIndex() const;
    void setParameterValue (const juce::String& paramId, float plainValue);
    void resetVoiceSection();
    void resetEchoSection();
    void resetSpaceSection();
    void resetProSection();
    void resetAllSections();

    // This reference is provided as a quick way for your editor to
    // access the processor object that created it.
    AudioPluginAudioProcessor& processorRef;

    juce::GroupComponent voicePanel;
    juce::GroupComponent echoPanel;
    juce::GroupComponent spacePanel;
    juce::GroupComponent proPanel;
    juce::GroupComponent monitorPanel;
    juce::GroupComponent recordingPanel;
    juce::GroupComponent sidebarPanel;

    juce::Label titleLabel;
    juce::Label voiceLabel;
    juce::Label inputLabel;
    juce::Label mixLabel;
    juce::Label volumeLabel;
    juce::Label outputLabel;
    juce::Label robotLabel;
    juce::Label customPitchLabel;
    juce::Label selfMonitorLabel;
    juce::Label selfMonitorLevelLabel;
    juce::Label echoTimeLabel;
    juce::Label echoMixLabel;
    juce::Label echoFeedbackLabel;
    juce::Label echoToneLabel;
    juce::Label echoPingPongLabel;
    juce::Label spaceTypeLabel;
    juce::Label spaceMixLabel;
    juce::Label spaceDampingLabel;
    juce::Label gateLabel;
    juce::Label driveLabel;
    juce::Label stereoWidthLabel;
    juce::Label softLimiterLabel;
    juce::Label monitorInputLabel;
    juce::Label monitorOutputLabel;
    juce::Label monitorClipLabel;
    juce::Label recordingStatusLabel;
    juce::Label takeSelectorLabel;
    juce::Label takeLengthLabel;
    juce::Label waveformZoomLabel;
    juce::Label waveformScrollLabel;
    juce::Label trimStartLabel;
    juce::Label trimEndLabel;
    juce::Label normalizeLabel;
    juce::Label fadeInLabel;
    juce::Label fadeOutLabel;
    juce::Label infoLabel;

    juce::ComboBox voiceSelector;
    juce::Slider inputGainSlider;
    juce::Slider mixSlider;
    juce::Slider volumeSlider;
    juce::Slider outputGainSlider;
    juce::Slider robotFreqSlider;
    juce::Slider customPitchSlider;
    juce::ToggleButton selfMonitorToggle { "Activado" };
    juce::Slider selfMonitorLevelSlider;
    juce::Slider echoTimeSlider;
    juce::Slider echoMixSlider;
    juce::Slider echoFeedbackSlider;
    juce::Slider echoToneSlider;
    juce::ToggleButton echoPingPongToggle { "Activado" };
    juce::ComboBox spaceTypeSelector;
    juce::Slider spaceMixSlider;
    juce::Slider spaceDampingSlider;
    juce::Slider gateSlider;
    juce::Slider driveSlider;
    juce::Slider stereoWidthSlider;
    juce::ToggleButton softLimiterToggle { "Activado" };
    juce::TextButton recordStartButton { "REC" };
    juce::TextButton recordStopButton { "Stop" };
    juce::TextButton playTakeButton { "Play" };
    juce::TextButton stopTakeButton { "Stop Play" };
    juce::TextButton saveTakeButton { "Export WAV" };
    juce::TextButton deleteTakeButton { "Borrar" };
    juce::TextButton applyTakeEditsButton { "Aplicar Edicion" };
    juce::ComboBox takeSelector;
    juce::Slider waveformZoomSlider;
    juce::Slider waveformScrollSlider;
    juce::Slider trimStartSlider;
    juce::Slider trimEndSlider;
    juce::Slider normalizeSlider;
    juce::Slider fadeInSlider;
    juce::Slider fadeOutSlider;
    juce::TextButton resetAllButton { "Reset Todo" };
    juce::TextButton maximizeWindowButton { "Maximizar" };
    juce::TextButton resetVoiceButton { "Reset Voz" };
    juce::TextButton resetEchoButton { "Reset Eco" };
    juce::TextButton resetSpaceButton { "Reset Espacio" };
    juce::TextButton resetProButton { "Reset Pro" };

    std::unique_ptr<ComboBoxAttachment> voiceAttachment;
    std::unique_ptr<ComboBoxAttachment> spaceTypeAttachment;
    std::unique_ptr<SliderAttachment> inputGainAttachment;
    std::unique_ptr<SliderAttachment> mixAttachment;
    std::unique_ptr<SliderAttachment> volumeAttachment;
    std::unique_ptr<SliderAttachment> outputGainAttachment;
    std::unique_ptr<SliderAttachment> robotFreqAttachment;
    std::unique_ptr<SliderAttachment> customPitchAttachment;
    std::unique_ptr<SliderAttachment> selfMonitorLevelAttachment;
    std::unique_ptr<SliderAttachment> echoTimeAttachment;
    std::unique_ptr<SliderAttachment> echoMixAttachment;
    std::unique_ptr<SliderAttachment> echoFeedbackAttachment;
    std::unique_ptr<SliderAttachment> echoToneAttachment;
    std::unique_ptr<SliderAttachment> spaceMixAttachment;
    std::unique_ptr<SliderAttachment> spaceDampingAttachment;
    std::unique_ptr<SliderAttachment> gateAttachment;
    std::unique_ptr<SliderAttachment> driveAttachment;
    std::unique_ptr<SliderAttachment> stereoWidthAttachment;
    std::unique_ptr<ButtonAttachment> softLimiterAttachment;
    std::unique_ptr<ButtonAttachment> echoPingPongAttachment;
    std::unique_ptr<ButtonAttachment> selfMonitorAttachment;

    juce::Rectangle<int> inputMeterBounds;
    juce::Rectangle<int> outputMeterBounds;
    juce::Rectangle<int> waveformBounds;
    float displayInputMeter = 0.0f;
    float displayOutputMeter = 0.0f;
    bool displayClipState = false;
    bool maximizeApplied = false;
    bool topLevelTitleApplied = false;
    bool windowIsMaximized = false;
    juce::Rectangle<int> restoredWindowBounds;
    juce::Rectangle<int> appIconBounds;
    juce::Path appIconPath;
    juce::Path voiceIconPath;
    juce::Path echoIconPath;
    juce::Path spaceIconPath;
    juce::Path proIconPath;
    juce::Path monitorIconPath;
    std::unique_ptr<juce::FileChooser> saveFileChooser;
    juce::AudioBuffer<float> waveformBuffer;
    double waveformSampleRate = 0.0;
    int waveformTakeIndex = -1;
    int cachedTakeCount = -1;
    bool cachedRecordingState = false;
    bool cachedPlaybackState = false;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (AudioPluginAudioProcessorEditor)
};
