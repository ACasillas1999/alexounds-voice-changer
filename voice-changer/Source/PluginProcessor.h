#pragma once

#include <array>
#include <atomic>
#include <cstdint>
#include <vector>

#include <juce_audio_formats/juce_audio_formats.h>
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_dsp/juce_dsp.h>

//==============================================================================
class AudioPluginAudioProcessor final : public juce::AudioProcessor
{
public:
    //==============================================================================
    AudioPluginAudioProcessor();
    ~AudioPluginAudioProcessor() override;

    //==============================================================================
    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;

    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;

    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using AudioProcessor::processBlock;

    //==============================================================================
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override;

    //==============================================================================
    const juce::String getName() const override;

    bool acceptsMidi() const override;
    bool producesMidi() const override;
    bool isMidiEffect() const override;
    double getTailLengthSeconds() const override;

    //==============================================================================
    int getNumPrograms() override;
    int getCurrentProgram() override;
    void setCurrentProgram (int index) override;
    const juce::String getProgramName (int index) override;
    void changeProgramName (int index, const juce::String& newName) override;

    juce::AudioProcessorValueTreeState& getValueTreeState() noexcept { return apvts; }
    float getInputMeterLevel() const noexcept  { return inputMeterLevel.load(); }
    float getOutputMeterLevel() const noexcept { return outputMeterLevel.load(); }
    bool getOutputClipping() const noexcept    { return clippingHoldFrames.load() > 0; }
    bool isRecordingTake() const noexcept      { return recordingTakeActive.load(); }
    bool isTakePlaybackActive() const noexcept { return playbackTakeActive.load(); }
    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

    bool startRecordingTake();
    bool stopRecordingTake();
    bool startTakePlayback (int takeIndex);
    void stopTakePlayback();
    int getTakeCount() const;
    juce::StringArray getTakeNames() const;
    double getTakeLengthSeconds (int takeIndex) const;
    bool getTakeCopy (int takeIndex, juce::AudioBuffer<float>& destination, double& takeSampleRate) const;
    bool deleteTake (int takeIndex);
    bool exportTakeToWav (int takeIndex, const juce::File& destinationFile) const;
    bool applyEditsToTake (int takeIndex, double trimStartMs, double trimEndMs, float normalizeTargetDb,
                           double fadeInMs, double fadeOutMs);

    //==============================================================================
    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

private:
    struct RecordedTake
    {
        juce::String name;
        double sampleRate = 44100.0;
        juce::AudioBuffer<float> data;
    };

    enum class VoiceMode
    {
        natural = 0,
        deep,
        bright,
        robot,
        radio,
        giant,
        child,
        chipmunk,
        demon,
        whisper,
        telephone,
        metallic,
        alien,
        male1,
        male2,
        male3,
        male4,
        female1,
        female2,
        female3,
        female4,
        custom
    };

    static constexpr int maxSupportedChannels = 2;

    float processVoiceSample (float inputSample, int channel, VoiceMode mode, float robotFrequencyHz, float customPitchSemitones) noexcept;
    float processPitchDelaySample (float inputSample, int channel, float pitchRatio) noexcept;
    float readDelaySample (int channel, float delayInSamples) const noexcept;
    void processEcho (juce::AudioBuffer<float>& buffer, int channelCount, int sampleCount) noexcept;
    float readEchoSample (int channel, float delayInSamples) const noexcept;
    void processSpace (juce::AudioBuffer<float>& buffer, int channelCount, int sampleCount);
    void updateFilterSettings (VoiceMode mode);
    void resetVoiceState() noexcept;
    float getPitchRatioForMode (VoiceMode mode, float customPitchSemitones) const noexcept;
    void updateMeters (float inputRms, float outputRms, float outputPeak) noexcept;
    void appendRecordingBlock (const juce::AudioBuffer<float>& buffer, int channelCount, int sampleCount) noexcept;
    void mixPlaybackTake (juce::AudioBuffer<float>& buffer, int channelCount, int sampleCount) noexcept;
    juce::String makeTakeName (int sampleCount, double sampleRate);

    juce::AudioProcessorValueTreeState apvts;

    std::array<juce::dsp::StateVariableTPTFilter<float>, maxSupportedChannels> highPassFilters {};
    std::array<juce::dsp::StateVariableTPTFilter<float>, maxSupportedChannels> lowPassFilters {};
    std::array<juce::dsp::StateVariableTPTFilter<float>, maxSupportedChannels> bandPassFilters {};

    std::array<std::vector<float>, maxSupportedChannels> delayLines {};
    std::array<int, maxSupportedChannels> delayWritePosition {};
    std::array<float, maxSupportedChannels> pitchSweepPhase {};
    std::array<std::vector<float>, maxSupportedChannels> selfMonitorBuffers {};
    std::array<std::vector<float>, maxSupportedChannels> echoDelayLines {};
    std::array<int, maxSupportedChannels> echoWritePosition {};
    std::array<float, maxSupportedChannels> echoToneState {};
    std::array<float, maxSupportedChannels> robotPhase {};
    std::array<std::vector<float>, maxSupportedChannels> recordingTakeBuffers {};
    std::atomic<bool> recordingTakeActive { false };
    std::atomic<std::int64_t> recordingTakeSamples { 0 };
    int recordingTakeChannels = 2;
    juce::SpinLock recordingTakeLock;
    juce::SpinLock playbackTakeLock;
    juce::AudioBuffer<float> playbackTakeBuffer;
    std::atomic<bool> playbackTakeActive { false };
    int playbackTakePosition = 0;
    int nextTakeNumber = 1;
    mutable juce::CriticalSection takesLock;
    std::vector<RecordedTake> takes;
    juce::Reverb roomReverb;
    juce::Reverb::Parameters roomReverbParameters;
    double currentSampleRate = 44100.0;
    int delayLineLength = 0;
    int echoDelayLineLength = 0;
    float minDelaySamples = 0.0f;
    float maxDelaySamples = 0.0f;
    float maxEchoDelaySamples = 0.0f;
    std::atomic<float> inputMeterLevel { 0.0f };
    std::atomic<float> outputMeterLevel { 0.0f };
    std::atomic<int> clippingHoldFrames { 0 };

    //==============================================================================
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (AudioPluginAudioProcessor)
};
