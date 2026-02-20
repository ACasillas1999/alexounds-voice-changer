#include "PluginProcessor.h"
#include "PluginEditor.h"

#include <algorithm>
#include <cmath>
#include <limits>
#include <memory>

//==============================================================================
AudioPluginAudioProcessor::AudioPluginAudioProcessor()
     : AudioProcessor (BusesProperties()
                    #if ! JucePlugin_IsMidiEffect
                     #if ! JucePlugin_IsSynth
                      .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                     #endif
                      .withOutput ("Output", juce::AudioChannelSet::stereo(), true)
                    #endif
                      ),
       apvts (*this, nullptr, "VoiceChangerParameters", createParameterLayout())
{
    resetVoiceState();
}

AudioPluginAudioProcessor::~AudioPluginAudioProcessor()
{
}

//==============================================================================
const juce::String AudioPluginAudioProcessor::getName() const
{
    return JucePlugin_Name;
}

bool AudioPluginAudioProcessor::acceptsMidi() const
{
   #if JucePlugin_WantsMidiInput
    return true;
   #else
    return false;
   #endif
}

bool AudioPluginAudioProcessor::producesMidi() const
{
   #if JucePlugin_ProducesMidiOutput
    return true;
   #else
    return false;
   #endif
}

bool AudioPluginAudioProcessor::isMidiEffect() const
{
   #if JucePlugin_IsMidiEffect
    return true;
   #else
    return false;
   #endif
}

double AudioPluginAudioProcessor::getTailLengthSeconds() const
{
    return 0.0;
}

int AudioPluginAudioProcessor::getNumPrograms()
{
    return 1;   // NB: some hosts don't cope very well if you tell them there are 0 programs,
                // so this should be at least 1, even if you're not really implementing programs.
}

int AudioPluginAudioProcessor::getCurrentProgram()
{
    return 0;
}

void AudioPluginAudioProcessor::setCurrentProgram (int index)
{
    juce::ignoreUnused (index);
}

const juce::String AudioPluginAudioProcessor::getProgramName (int index)
{
    juce::ignoreUnused (index);
    return {};
}

void AudioPluginAudioProcessor::changeProgramName (int index, const juce::String& newName)
{
    juce::ignoreUnused (index, newName);
}

//==============================================================================
void AudioPluginAudioProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    currentSampleRate = sampleRate;
    minDelaySamples = static_cast<float> (sampleRate * 0.006);  // 6 ms
    maxDelaySamples = static_cast<float> (sampleRate * 0.040);  // 40 ms
    delayLineLength = juce::jmax (64, static_cast<int> (std::ceil (maxDelaySamples)) + 4);
    maxEchoDelaySamples = static_cast<float> (sampleRate * 2.5); // 2500 ms
    echoDelayLineLength = juce::jmax (512, static_cast<int> (std::ceil (maxEchoDelaySamples)) + 4);

    juce::dsp::ProcessSpec spec;
    spec.sampleRate = sampleRate;
    spec.maximumBlockSize = static_cast<juce::uint32> (juce::jmax (1, samplesPerBlock));
    spec.numChannels = 1;

    for (auto& filter : highPassFilters)
    {
        filter.prepare (spec);
        filter.setType (juce::dsp::StateVariableTPTFilterType::highpass);
        filter.reset();
    }

    for (auto& filter : lowPassFilters)
    {
        filter.prepare (spec);
        filter.setType (juce::dsp::StateVariableTPTFilterType::lowpass);
        filter.reset();
    }

    for (auto& filter : bandPassFilters)
    {
        filter.prepare (spec);
        filter.setType (juce::dsp::StateVariableTPTFilterType::bandpass);
        filter.reset();
    }

    for (auto& delayLine : delayLines)
        delayLine.assign (static_cast<size_t> (delayLineLength), 0.0f);

    for (auto& selfMonitorBuffer : selfMonitorBuffers)
        selfMonitorBuffer.assign (static_cast<size_t> (juce::jmax (1, samplesPerBlock)), 0.0f);

    for (auto& recordingTakeBuffer : recordingTakeBuffers)
        recordingTakeBuffer.assign (static_cast<size_t> (juce::jmax (1, samplesPerBlock)), 0.0f);

    for (auto& echoDelayLine : echoDelayLines)
        echoDelayLine.assign (static_cast<size_t> (echoDelayLineLength), 0.0f);

    roomReverb.setSampleRate (sampleRate);
    roomReverb.reset();
    playbackTakeBuffer.setSize (maxSupportedChannels, juce::jmax (1, samplesPerBlock), false, false, true);
    playbackTakePosition = 0;
    playbackTakeActive.store (false);
    recordingTakeActive.store (false);
    recordingTakeSamples.store (0);

    resetVoiceState();
}

void AudioPluginAudioProcessor::releaseResources()
{
}

bool AudioPluginAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
  #if JucePlugin_IsMidiEffect
    juce::ignoreUnused (layouts);
    return true;
  #else
    // This is the place where you check if the layout is supported.
    // In this template code we only support mono or stereo.
    // Some plugin hosts, such as certain GarageBand versions, will only
    // load plugins that support stereo bus layouts.
    if (layouts.getMainOutputChannelSet() != juce::AudioChannelSet::mono()
     && layouts.getMainOutputChannelSet() != juce::AudioChannelSet::stereo())
        return false;

    // This checks if the input layout matches the output layout
   #if ! JucePlugin_IsSynth
    if (layouts.getMainOutputChannelSet() != layouts.getMainInputChannelSet())
        return false;
   #endif

    return true;
  #endif
}

void AudioPluginAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer,
                                              juce::MidiBuffer& midiMessages)
{
    juce::ignoreUnused (midiMessages);

    juce::ScopedNoDenormals noDenormals;
    const auto totalNumInputChannels = getTotalNumInputChannels();
    const auto totalNumOutputChannels = getTotalNumOutputChannels();
    const auto numSamples = buffer.getNumSamples();
    const auto availableChannels = juce::jmin (totalNumOutputChannels, buffer.getNumChannels());

    if (availableChannels <= 0 || numSamples <= 0)
        return;

    if (totalNumInputChannels <= 0)
    {
        buffer.clear();
        return;
    }

    for (int channel = totalNumInputChannels; channel < availableChannels; ++channel)
        buffer.copyFrom (channel, 0, buffer, 0, 0, numSamples);

    if (availableChannels > 1)
    {
        const auto leftRms = buffer.getRMSLevel (0, 0, numSamples);
        const auto rightRms = buffer.getRMSLevel (1, 0, numSamples);

        if (leftRms > 1.0e-5f && rightRms < 1.0e-6f)
            buffer.copyFrom (1, 0, buffer, 0, 0, numSamples);
    }

    const int voiceIndex = juce::jlimit (0, 21, static_cast<int> (std::lround (apvts.getRawParameterValue ("voice")->load())));
    const auto voiceMode = static_cast<VoiceMode> (voiceIndex);
    const float inputGain = juce::Decibels::decibelsToGain (apvts.getRawParameterValue ("inputGainDb")->load());
    const float outputGain = juce::Decibels::decibelsToGain (apvts.getRawParameterValue ("outputGainDb")->load());
    const float volumeGain = apvts.getRawParameterValue ("volumePercent")->load() * 0.01f;
    const float gateThresholdGain = juce::Decibels::decibelsToGain (apvts.getRawParameterValue ("gateThresholdDb")->load());
    const float driveAmount = juce::jlimit (0.0f, 1.0f, apvts.getRawParameterValue ("drivePercent")->load() * 0.01f);
    const float stereoWidth = juce::jlimit (0.0f, 2.0f, apvts.getRawParameterValue ("stereoWidthPercent")->load() * 0.01f);
    const bool softLimiterEnabled = apvts.getRawParameterValue ("softLimiter")->load() > 0.5f;
    const bool selfMonitorEnabled = apvts.getRawParameterValue ("selfMonitorEnabled")->load() > 0.5f;
    const float selfMonitorGain = juce::jlimit (0.0f, 2.0f, apvts.getRawParameterValue ("selfMonitorLevelPercent")->load() * 0.01f);
    const float wetMix = apvts.getRawParameterValue ("mixPercent")->load() * 0.01f;
    const float dryMix = 1.0f - wetMix;
    const float robotFrequency = apvts.getRawParameterValue ("robotFreqHz")->load();
    const float customPitchSemitones = apvts.getRawParameterValue ("customPitchSemitones")->load();

    updateFilterSettings (voiceMode);

    const auto processedChannels = juce::jmin (availableChannels, maxSupportedChannels);
    const bool useSelfMonitor = selfMonitorEnabled && selfMonitorGain > 0.0001f;

    if (useSelfMonitor)
    {
        for (int channel = 0; channel < processedChannels; ++channel)
        {
            auto& selfMonitorBuffer = selfMonitorBuffers[static_cast<size_t> (channel)];
            if (static_cast<int> (selfMonitorBuffer.size()) < numSamples)
                selfMonitorBuffer.resize (static_cast<size_t> (numSamples), 0.0f);

            const auto* inputData = buffer.getReadPointer (channel);
            std::copy_n (inputData, numSamples, selfMonitorBuffer.begin());
        }
    }

    float inputRms = 0.0f;
    for (int channel = 0; channel < processedChannels; ++channel)
        inputRms = juce::jmax (inputRms, buffer.getRMSLevel (channel, 0, numSamples));

    for (int channel = 0; channel < processedChannels; ++channel)
    {
        auto* channelData = buffer.getWritePointer (channel);
        auto& highPass = highPassFilters[juce::jmin (channel, maxSupportedChannels - 1)];
        auto& lowPass = lowPassFilters[juce::jmin (channel, maxSupportedChannels - 1)];
        auto& bandPass = bandPassFilters[juce::jmin (channel, maxSupportedChannels - 1)];

        for (int sample = 0; sample < numSamples; ++sample)
        {
            auto dryInput = channelData[sample] * inputGain;
            if (std::abs (dryInput) < gateThresholdGain)
                dryInput = 0.0f;

            auto wetValue = processVoiceSample (dryInput, channel, voiceMode, robotFrequency, customPitchSemitones);

            if (driveAmount > 0.0001f)
            {
                const auto driveScale = 1.0f + (driveAmount * 8.0f);
                wetValue = std::tanh (wetValue * driveScale) / std::tanh (driveScale);
            }

            switch (voiceMode)
            {
                case VoiceMode::natural:
                    wetValue = highPass.processSample (0, wetValue);
                    break;

                case VoiceMode::deep:
                    wetValue = lowPass.processSample (0, highPass.processSample (0, wetValue));
                    break;

                case VoiceMode::bright:
                    wetValue = lowPass.processSample (0, highPass.processSample (0, wetValue));
                    break;

                case VoiceMode::giant:
                case VoiceMode::child:
                case VoiceMode::chipmunk:
                case VoiceMode::whisper:
                case VoiceMode::male1:
                case VoiceMode::male2:
                case VoiceMode::male3:
                case VoiceMode::male4:
                case VoiceMode::female1:
                case VoiceMode::female2:
                case VoiceMode::female3:
                case VoiceMode::female4:
                    wetValue = lowPass.processSample (0, highPass.processSample (0, wetValue));
                    break;

                case VoiceMode::robot:
                    wetValue = bandPass.processSample (0, wetValue);
                    break;

                case VoiceMode::radio:
                case VoiceMode::telephone:
                    wetValue = bandPass.processSample (0, wetValue);
                    break;

                case VoiceMode::metallic:
                    wetValue = bandPass.processSample (0, std::tanh (3.0f * wetValue));
                    break;

                case VoiceMode::demon:
                    wetValue = lowPass.processSample (0, highPass.processSample (0, std::tanh (2.2f * wetValue)));
                    break;

                case VoiceMode::alien:
                    wetValue = bandPass.processSample (0, std::tanh (2.5f * wetValue));
                    break;

                case VoiceMode::custom:
                    wetValue = lowPass.processSample (0, highPass.processSample (0, wetValue));
                    break;
            }

            channelData[sample] = ((dryInput * dryMix) + (wetValue * wetMix)) * outputGain * volumeGain;
        }
    }

    processEcho (buffer, processedChannels, numSamples);
    processSpace (buffer, processedChannels, numSamples);

    if (useSelfMonitor)
    {
        for (int channel = 0; channel < processedChannels; ++channel)
        {
            auto* outputData = buffer.getWritePointer (channel);
            auto& selfMonitorBuffer = selfMonitorBuffers[static_cast<size_t> (channel)];

            for (int sample = 0; sample < numSamples; ++sample)
                outputData[sample] += selfMonitorBuffer[static_cast<size_t> (sample)] * selfMonitorGain;
        }
    }

    for (int channel = processedChannels; channel < availableChannels; ++channel)
        buffer.copyFrom (channel, 0, buffer, 0, 0, numSamples);

    if (availableChannels > 1 && std::abs (stereoWidth - 1.0f) > 0.001f)
    {
        auto* left = buffer.getWritePointer (0);
        auto* right = buffer.getWritePointer (1);

        for (int sample = 0; sample < numSamples; ++sample)
        {
            const auto mid = 0.5f * (left[sample] + right[sample]);
            const auto side = 0.5f * (left[sample] - right[sample]) * stereoWidth;
            left[sample] = mid + side;
            right[sample] = mid - side;
        }
    }

    if (softLimiterEnabled)
    {
        const float limitDrive = 1.35f;
        const float limitNorm = 1.0f / std::tanh (limitDrive);

        for (int channel = 0; channel < availableChannels; ++channel)
        {
            auto* data = buffer.getWritePointer (channel);
            for (int sample = 0; sample < numSamples; ++sample)
                data[sample] = std::tanh (data[sample] * limitDrive) * limitNorm;
        }
    }

    appendRecordingBlock (buffer, availableChannels, numSamples);
    mixPlaybackTake (buffer, availableChannels, numSamples);

    float outputRms = 0.0f;
    float outputPeak = 0.0f;
    for (int channel = 0; channel < availableChannels; ++channel)
    {
        outputRms = juce::jmax (outputRms, buffer.getRMSLevel (channel, 0, numSamples));
        outputPeak = juce::jmax (outputPeak, buffer.getMagnitude (channel, 0, numSamples));
    }

    updateMeters (inputRms, outputRms, outputPeak);
}

//==============================================================================
bool AudioPluginAudioProcessor::hasEditor() const
{
    return true; // (change this to false if you choose to not supply an editor)
}

juce::AudioProcessorEditor* AudioPluginAudioProcessor::createEditor()
{
    return new AudioPluginAudioProcessorEditor (*this);
}

//==============================================================================
void AudioPluginAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    if (auto xml = apvts.copyState().createXml())
        copyXmlToBinary (*xml, destData);
}

void AudioPluginAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
        if (xml->hasTagName (apvts.state.getType()))
            apvts.replaceState (juce::ValueTree::fromXml (*xml));
}

bool AudioPluginAudioProcessor::startRecordingTake()
{
    if (recordingTakeActive.load())
        return false;

    stopTakePlayback();

    {
        const juce::SpinLock::ScopedLockType lock (recordingTakeLock);
        recordingTakeChannels = juce::jlimit (1, maxSupportedChannels, getTotalNumOutputChannels());
        const auto reserveSamples = juce::jmax (1, static_cast<int> (currentSampleRate * 60.0));

        for (auto& channelBuffer : recordingTakeBuffers)
        {
            channelBuffer.clear();
            channelBuffer.reserve (static_cast<size_t> (reserveSamples));
        }
    }

    recordingTakeSamples.store (0);
    recordingTakeActive.store (true);
    return true;
}

bool AudioPluginAudioProcessor::stopRecordingTake()
{
    if (! recordingTakeActive.exchange (false))
        return false;

    RecordedTake newTake;
    {
        const juce::SpinLock::ScopedLockType lock (recordingTakeLock);
        const auto safeChannels = juce::jlimit (1, maxSupportedChannels, recordingTakeChannels);
        auto sampleCount = std::numeric_limits<int>::max();

        for (int channel = 0; channel < safeChannels; ++channel)
            sampleCount = juce::jmin (sampleCount, static_cast<int> (recordingTakeBuffers[(size_t) channel].size()));

        if (sampleCount <= 0 || sampleCount == std::numeric_limits<int>::max())
        {
            recordingTakeSamples.store (0);
            return false;
        }

        newTake.sampleRate = currentSampleRate;
        newTake.name = makeTakeName (sampleCount, currentSampleRate);
        newTake.data.setSize (safeChannels, sampleCount, false, false, true);

        for (int channel = 0; channel < safeChannels; ++channel)
            std::copy_n (recordingTakeBuffers[(size_t) channel].begin(), sampleCount, newTake.data.getWritePointer (channel));

        recordingTakeSamples.store (sampleCount);
    }

    {
        const juce::ScopedLock lock (takesLock);
        takes.push_back (std::move (newTake));
    }

    return true;
}

bool AudioPluginAudioProcessor::startTakePlayback (int takeIndex)
{
    juce::AudioBuffer<float> takeCopy;

    {
        const juce::ScopedLock lock (takesLock);
        if (! juce::isPositiveAndBelow (takeIndex, static_cast<int> (takes.size())))
            return false;

        takeCopy.makeCopyOf (takes[(size_t) takeIndex].data, true);
    }

    if (takeCopy.getNumChannels() <= 0 || takeCopy.getNumSamples() <= 0)
        return false;

    {
        const juce::SpinLock::ScopedLockType lock (playbackTakeLock);
        playbackTakeBuffer.makeCopyOf (takeCopy, true);
        playbackTakePosition = 0;
    }

    playbackTakeActive.store (true);
    return true;
}

void AudioPluginAudioProcessor::stopTakePlayback()
{
    playbackTakeActive.store (false);
    const juce::SpinLock::ScopedLockType lock (playbackTakeLock);
    playbackTakePosition = 0;
}

int AudioPluginAudioProcessor::getTakeCount() const
{
    const juce::ScopedLock lock (takesLock);
    return static_cast<int> (takes.size());
}

juce::StringArray AudioPluginAudioProcessor::getTakeNames() const
{
    juce::StringArray names;
    const juce::ScopedLock lock (takesLock);

    for (const auto& take : takes)
        names.add (take.name);

    return names;
}

double AudioPluginAudioProcessor::getTakeLengthSeconds (int takeIndex) const
{
    const juce::ScopedLock lock (takesLock);
    if (! juce::isPositiveAndBelow (takeIndex, static_cast<int> (takes.size())))
        return 0.0;

    const auto& take = takes[(size_t) takeIndex];
    if (take.sampleRate <= 0.0)
        return 0.0;

    return static_cast<double> (take.data.getNumSamples()) / take.sampleRate;
}

bool AudioPluginAudioProcessor::getTakeCopy (int takeIndex, juce::AudioBuffer<float>& destination, double& takeSampleRate) const
{
    const juce::ScopedLock lock (takesLock);
    if (! juce::isPositiveAndBelow (takeIndex, static_cast<int> (takes.size())))
    {
        destination.setSize (0, 0);
        takeSampleRate = 0.0;
        return false;
    }

    destination.makeCopyOf (takes[(size_t) takeIndex].data, true);
    takeSampleRate = takes[(size_t) takeIndex].sampleRate;
    return destination.getNumChannels() > 0 && destination.getNumSamples() > 0;
}

bool AudioPluginAudioProcessor::deleteTake (int takeIndex)
{
    stopTakePlayback();

    const juce::ScopedLock lock (takesLock);
    if (! juce::isPositiveAndBelow (takeIndex, static_cast<int> (takes.size())))
        return false;

    takes.erase (takes.begin() + takeIndex);
    return true;
}

bool AudioPluginAudioProcessor::exportTakeToWav (int takeIndex, const juce::File& destinationFile) const
{
    RecordedTake takeCopy;

    {
        const juce::ScopedLock lock (takesLock);
        if (! juce::isPositiveAndBelow (takeIndex, static_cast<int> (takes.size())))
            return false;

        takeCopy.name = takes[(size_t) takeIndex].name;
        takeCopy.sampleRate = takes[(size_t) takeIndex].sampleRate;
        takeCopy.data.makeCopyOf (takes[(size_t) takeIndex].data, true);
    }

    if (takeCopy.data.getNumChannels() <= 0 || takeCopy.data.getNumSamples() <= 0)
        return false;

    destinationFile.getParentDirectory().createDirectory();
    if (destinationFile.existsAsFile() && ! destinationFile.deleteFile())
        return false;

    auto outputStream = destinationFile.createOutputStream();
    if (outputStream == nullptr)
        return false;

    juce::WavAudioFormat wav;
    auto* rawStream = outputStream.release();
    std::unique_ptr<juce::AudioFormatWriter> writer (wav.createWriterFor (rawStream,
                                                                           takeCopy.sampleRate,
                                                                           static_cast<unsigned int> (takeCopy.data.getNumChannels()),
                                                                           24,
                                                                           {},
                                                                           0));

    if (writer == nullptr)
    {
        delete rawStream;
        return false;
    }

    return writer->writeFromAudioSampleBuffer (takeCopy.data, 0, takeCopy.data.getNumSamples());
}

bool AudioPluginAudioProcessor::applyEditsToTake (int takeIndex,
                                                   double trimStartMs,
                                                   double trimEndMs,
                                                   float normalizeTargetDb,
                                                   double fadeInMs,
                                                   double fadeOutMs)
{
    stopTakePlayback();

    const juce::ScopedLock lock (takesLock);
    if (! juce::isPositiveAndBelow (takeIndex, static_cast<int> (takes.size())))
        return false;

    auto& take = takes[(size_t) takeIndex];
    auto& source = take.data;
    const auto channelCount = source.getNumChannels();
    const auto sourceSamples = source.getNumSamples();

    if (channelCount <= 0 || sourceSamples <= 0)
        return false;

    const auto trimStartSamples = juce::jlimit (0, sourceSamples - 1, static_cast<int> (std::lround ((trimStartMs * 0.001) * take.sampleRate)));
    const auto trimEndSamples = juce::jlimit (0, sourceSamples - 1, static_cast<int> (std::lround ((trimEndMs * 0.001) * take.sampleRate)));

    if (trimStartSamples + trimEndSamples >= sourceSamples - 1)
        return false;

    const auto targetSamples = sourceSamples - trimStartSamples - trimEndSamples;
    juce::AudioBuffer<float> edited;
    edited.setSize (channelCount, targetSamples, false, false, true);

    for (int channel = 0; channel < channelCount; ++channel)
        edited.copyFrom (channel, 0, source, channel, trimStartSamples, targetSamples);

    const auto normalizedDb = juce::jlimit (-24.0f, 0.0f, normalizeTargetDb);
    const auto targetPeak = juce::Decibels::decibelsToGain (normalizedDb);
    auto currentPeak = 0.0f;
    for (int channel = 0; channel < channelCount; ++channel)
        currentPeak = juce::jmax (currentPeak, edited.getMagnitude (channel, 0, targetSamples));

    if (currentPeak > 1.0e-6f)
        edited.applyGain (targetPeak / currentPeak);

    const auto fadeInSamples = juce::jlimit (0, targetSamples, static_cast<int> (std::lround ((fadeInMs * 0.001) * take.sampleRate)));
    const auto fadeOutSamples = juce::jlimit (0, targetSamples, static_cast<int> (std::lround ((fadeOutMs * 0.001) * take.sampleRate)));

    if (fadeInSamples > 1)
    {
        for (int sample = 0; sample < fadeInSamples; ++sample)
        {
            const auto gain = static_cast<float> (sample) / static_cast<float> (fadeInSamples - 1);
            for (int channel = 0; channel < channelCount; ++channel)
                edited.getWritePointer (channel)[sample] *= gain;
        }
    }

    if (fadeOutSamples > 1)
    {
        for (int i = 0; i < fadeOutSamples; ++i)
        {
            const auto gain = static_cast<float> (fadeOutSamples - 1 - i) / static_cast<float> (fadeOutSamples - 1);
            const auto sample = targetSamples - fadeOutSamples + i;
            for (int channel = 0; channel < channelCount; ++channel)
                edited.getWritePointer (channel)[sample] *= gain;
        }
    }

    take.data = std::move (edited);
    take.name = makeTakeName (take.data.getNumSamples(), take.sampleRate) + " (editada)";
    return true;
}

juce::AudioProcessorValueTreeState::ParameterLayout AudioPluginAudioProcessor::createParameterLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;

    layout.add (std::make_unique<juce::AudioParameterChoice> ("voice",
                                                               "Voice",
                                                               juce::StringArray { "Natural", "Grave", "Aguda", "Robot", "Radio",
                                                                                   "Gigante", "Nino", "Ardilla", "Demonio",
                                                                                   "Susurro", "Telefono", "Metalica", "Alien",
                                                                                   "Masculina 1", "Masculina 2", "Masculina 3", "Masculina 4",
                                                                                   "Femenina 1", "Femenina 2", "Femenina 3", "Femenina 4",
                                                                                   "Personalizada" },
                                                               0));

    layout.add (std::make_unique<juce::AudioParameterFloat> ("inputGainDb",
                                                              "Input Gain",
                                                              juce::NormalisableRange<float> (-24.0f, 24.0f, 0.1f),
                                                              0.0f,
                                                              "dB"));

    layout.add (std::make_unique<juce::AudioParameterFloat> ("mixPercent",
                                                              "Mix",
                                                              juce::NormalisableRange<float> (0.0f, 100.0f, 0.1f),
                                                              100.0f,
                                                              "%"));

    layout.add (std::make_unique<juce::AudioParameterFloat> ("volumePercent",
                                                              "Volume",
                                                              juce::NormalisableRange<float> (0.0f, 200.0f, 0.1f),
                                                              100.0f,
                                                              "%"));

    layout.add (std::make_unique<juce::AudioParameterFloat> ("outputGainDb",
                                                              "Output Gain",
                                                              juce::NormalisableRange<float> (-24.0f, 24.0f, 0.1f),
                                                              0.0f,
                                                              "dB"));

    layout.add (std::make_unique<juce::AudioParameterFloat> ("gateThresholdDb",
                                                              "Gate Threshold",
                                                              juce::NormalisableRange<float> (-80.0f, -20.0f, 0.1f),
                                                              -62.0f,
                                                              "dB"));

    layout.add (std::make_unique<juce::AudioParameterFloat> ("drivePercent",
                                                              "Drive",
                                                              juce::NormalisableRange<float> (0.0f, 100.0f, 0.1f),
                                                              0.0f,
                                                              "%"));

    layout.add (std::make_unique<juce::AudioParameterFloat> ("stereoWidthPercent",
                                                              "Stereo Width",
                                                              juce::NormalisableRange<float> (0.0f, 200.0f, 0.1f),
                                                              100.0f,
                                                              "%"));

    layout.add (std::make_unique<juce::AudioParameterBool> ("softLimiter",
                                                             "Soft Limiter",
                                                             true));

    layout.add (std::make_unique<juce::AudioParameterFloat> ("robotFreqHz",
                                                              "Robot Frequency",
                                                              juce::NormalisableRange<float> (30.0f, 220.0f, 0.1f),
                                                              80.0f,
                                                              "Hz"));

    layout.add (std::make_unique<juce::AudioParameterFloat> ("customPitchSemitones",
                                                              "Custom Pitch",
                                                              juce::NormalisableRange<float> (-12.0f, 12.0f, 0.01f),
                                                              0.0f,
                                                              "st"));

    layout.add (std::make_unique<juce::AudioParameterBool> ("selfMonitorEnabled",
                                                             "Self Monitor",
                                                             false));

    layout.add (std::make_unique<juce::AudioParameterFloat> ("selfMonitorLevelPercent",
                                                              "Self Monitor Level",
                                                              juce::NormalisableRange<float> (0.0f, 150.0f, 0.1f),
                                                              60.0f,
                                                              "%"));

    layout.add (std::make_unique<juce::AudioParameterFloat> ("echoTimeMs",
                                                              "Echo Time",
                                                              juce::NormalisableRange<float> (20.0f, 2500.0f, 1.0f),
                                                              280.0f,
                                                              "ms"));

    layout.add (std::make_unique<juce::AudioParameterFloat> ("echoMixPercent",
                                                              "Echo Mix",
                                                              juce::NormalisableRange<float> (0.0f, 100.0f, 0.1f),
                                                              18.0f,
                                                              "%"));

    layout.add (std::make_unique<juce::AudioParameterFloat> ("echoFeedbackPercent",
                                                              "Echo Feedback",
                                                              juce::NormalisableRange<float> (0.0f, 97.0f, 0.1f),
                                                              35.0f,
                                                              "%"));

    layout.add (std::make_unique<juce::AudioParameterFloat> ("echoTonePercent",
                                                              "Echo Tone",
                                                              juce::NormalisableRange<float> (0.0f, 100.0f, 0.1f),
                                                              60.0f,
                                                              "%"));

    layout.add (std::make_unique<juce::AudioParameterBool> ("echoPingPong",
                                                             "Echo PingPong",
                                                             false));

    layout.add (std::make_unique<juce::AudioParameterChoice> ("spaceType",
                                                               "Space Type",
                                                               juce::StringArray { "Off", "Espacio pequeno", "Salon", "Catedral" },
                                                               0));

    layout.add (std::make_unique<juce::AudioParameterFloat> ("spaceMixPercent",
                                                              "Space Mix",
                                                              juce::NormalisableRange<float> (0.0f, 100.0f, 0.1f),
                                                              25.0f,
                                                              "%"));

    layout.add (std::make_unique<juce::AudioParameterFloat> ("spaceDampingPercent",
                                                              "Space Damping",
                                                              juce::NormalisableRange<float> (0.0f, 100.0f, 0.1f),
                                                              45.0f,
                                                              "%"));

    return layout;
}

float AudioPluginAudioProcessor::processVoiceSample (float inputSample,
                                                     int channel,
                                                     VoiceMode mode,
                                                     float robotFrequencyHz,
                                                     float customPitchSemitones) noexcept
{
    auto shiftedSample = processPitchDelaySample (inputSample, channel, getPitchRatioForMode (mode, customPitchSemitones));

    const auto safeChannel = juce::jlimit (0, maxSupportedChannels - 1, channel);
    switch (mode)
    {
        case VoiceMode::natural:
        case VoiceMode::deep:
        case VoiceMode::bright:
        case VoiceMode::radio:
        case VoiceMode::giant:
        case VoiceMode::child:
        case VoiceMode::chipmunk:
        case VoiceMode::demon:
        case VoiceMode::whisper:
        case VoiceMode::telephone:
        case VoiceMode::metallic:
        case VoiceMode::alien:
        case VoiceMode::male1:
        case VoiceMode::male2:
        case VoiceMode::male3:
        case VoiceMode::male4:
        case VoiceMode::female1:
        case VoiceMode::female2:
        case VoiceMode::female3:
        case VoiceMode::female4:
        case VoiceMode::custom:
            return shiftedSample;

        case VoiceMode::robot:
        {
            auto phase = robotPhase[safeChannel];
            const auto modulation = 0.55f + (0.45f * std::sin (phase));
            phase += juce::MathConstants<float>::twoPi * robotFrequencyHz / static_cast<float> (currentSampleRate);

            if (phase >= juce::MathConstants<float>::twoPi)
                phase -= juce::MathConstants<float>::twoPi;

            robotPhase[safeChannel] = phase;
            return shiftedSample * modulation;
        }
    }

    return shiftedSample;
}

float AudioPluginAudioProcessor::processPitchDelaySample (float inputSample, int channel, float pitchRatio) noexcept
{
    const auto safeChannel = juce::jlimit (0, maxSupportedChannels - 1, channel);
    auto& delayLine = delayLines[(size_t) safeChannel];

    if (delayLine.empty() || delayLineLength <= 2)
        return inputSample;

    const auto clampedRatio = juce::jlimit (0.5f, 2.0f, pitchRatio);
    if (std::abs (clampedRatio - 1.0f) < 0.001f)
    {
        delayLine[(size_t) delayWritePosition[(size_t) safeChannel]] = inputSample;
        delayWritePosition[(size_t) safeChannel] = (delayWritePosition[(size_t) safeChannel] + 1) % delayLineLength;
        return inputSample;
    }

    auto& writePos = delayWritePosition[(size_t) safeChannel];
    delayLine[(size_t) writePos] = inputSample;

    const auto span = juce::jmax (8.0f, maxDelaySamples - minDelaySamples);
    const auto sweepStep = juce::jmax (1.0e-5f, std::abs (1.0f - clampedRatio) / span);

    auto& phase = pitchSweepPhase[(size_t) safeChannel];
    phase += sweepStep;
    if (phase >= 1.0f)
        phase -= std::floor (phase);

    auto computeDelay = [this, span, clampedRatio] (float localPhase) noexcept
    {
        const auto wrapped = localPhase - std::floor (localPhase);
        return clampedRatio >= 1.0f ? (maxDelaySamples - (wrapped * span))
                                    : (minDelaySamples + (wrapped * span));
    };

    const auto phaseB = phase + 0.5f;
    const auto delayA = computeDelay (phase);
    const auto delayB = computeDelay (phaseB);

    const auto windowA = 1.0f - std::abs ((2.0f * phase) - 1.0f);
    const auto wrappedPhaseB = phaseB - std::floor (phaseB);
    const auto windowB = 1.0f - std::abs ((2.0f * wrappedPhaseB) - 1.0f);

    const auto sampleA = readDelaySample (safeChannel, delayA);
    const auto sampleB = readDelaySample (safeChannel, delayB);

    const auto normalizer = windowA + windowB + 1.0e-6f;
    const auto output = ((sampleA * windowA) + (sampleB * windowB)) / normalizer;

    writePos = (writePos + 1) % delayLineLength;
    return output;
}

float AudioPluginAudioProcessor::readDelaySample (int channel, float delayInSamples) const noexcept
{
    const auto safeChannel = juce::jlimit (0, maxSupportedChannels - 1, channel);
    const auto& delayLine = delayLines[(size_t) safeChannel];

    if (delayLine.empty() || delayLineLength <= 2)
        return 0.0f;

    auto readIndex = static_cast<float> (delayWritePosition[(size_t) safeChannel]) - delayInSamples;
    while (readIndex < 0.0f)
        readIndex += static_cast<float> (delayLineLength);
    while (readIndex >= static_cast<float> (delayLineLength))
        readIndex -= static_cast<float> (delayLineLength);

    const auto indexA = static_cast<int> (readIndex);
    const auto indexB = (indexA + 1) % delayLineLength;
    const auto frac = readIndex - static_cast<float> (indexA);

    const auto sampleA = delayLine[(size_t) indexA];
    const auto sampleB = delayLine[(size_t) indexB];
    return sampleA + ((sampleB - sampleA) * frac);
}

void AudioPluginAudioProcessor::processEcho (juce::AudioBuffer<float>& buffer, int channelCount, int sampleCount) noexcept
{
    if (channelCount <= 0 || sampleCount <= 0 || echoDelayLineLength <= 2)
        return;

    const auto safeChannelCount = juce::jlimit (1, maxSupportedChannels, channelCount);
    const float echoMix = juce::jlimit (0.0f, 1.0f, apvts.getRawParameterValue ("echoMixPercent")->load() * 0.01f);

    if (echoMix <= 0.0001f)
        return;

    const float echoFeedback = juce::jlimit (0.0f, 0.97f, apvts.getRawParameterValue ("echoFeedbackPercent")->load() * 0.01f);
    const float echoTimeMs = juce::jlimit (20.0f, 2500.0f, apvts.getRawParameterValue ("echoTimeMs")->load());
    const float echoTone = juce::jlimit (0.0f, 1.0f, apvts.getRawParameterValue ("echoTonePercent")->load() * 0.01f);
    const bool pingPong = apvts.getRawParameterValue ("echoPingPong")->load() > 0.5f;

    const auto delaySamples = juce::jlimit (1.0f, static_cast<float> (echoDelayLineLength - 2), (echoTimeMs * 0.001f) * static_cast<float> (currentSampleRate));
    const float toneSmoothing = 0.03f + (echoTone * 0.94f);

    auto* leftChannel = buffer.getWritePointer (0);
    auto* rightChannel = safeChannelCount > 1 ? buffer.getWritePointer (1) : nullptr;

    for (int sample = 0; sample < sampleCount; ++sample)
    {
        const float inputL = leftChannel[sample];
        const float inputR = rightChannel != nullptr ? rightChannel[sample] : inputL;

        const float delayedL = readEchoSample (0, delaySamples);
        const float delayedR = readEchoSample (1, delaySamples);

        const float tapL = pingPong ? delayedR : delayedL;
        const float tapR = rightChannel != nullptr ? (pingPong ? delayedL : delayedR) : tapL;

        const float outputL = inputL + (tapL * echoMix);
        const float outputR = inputR + (tapR * echoMix);

        float feedbackInputL = inputL + ((pingPong ? delayedR : delayedL) * echoFeedback);
        float feedbackInputR = inputR + ((pingPong ? delayedL : delayedR) * echoFeedback);

        echoToneState[0] += toneSmoothing * (feedbackInputL - echoToneState[0]);
        echoToneState[1] += toneSmoothing * (feedbackInputR - echoToneState[1]);

        auto& writePosL = echoWritePosition[0];
        auto& writePosR = echoWritePosition[1];
        echoDelayLines[0][(size_t) writePosL] = echoToneState[0];
        echoDelayLines[1][(size_t) writePosR] = (rightChannel != nullptr ? echoToneState[1] : echoToneState[0]);

        writePosL = (writePosL + 1) % echoDelayLineLength;
        writePosR = (writePosR + 1) % echoDelayLineLength;

        leftChannel[sample] = outputL;
        if (rightChannel != nullptr)
            rightChannel[sample] = outputR;
    }
}

float AudioPluginAudioProcessor::readEchoSample (int channel, float delayInSamples) const noexcept
{
    const auto safeChannel = juce::jlimit (0, maxSupportedChannels - 1, channel);
    const auto& delayLine = echoDelayLines[(size_t) safeChannel];

    if (delayLine.empty() || echoDelayLineLength <= 2)
        return 0.0f;

    auto readIndex = static_cast<float> (echoWritePosition[(size_t) safeChannel]) - delayInSamples;
    while (readIndex < 0.0f)
        readIndex += static_cast<float> (echoDelayLineLength);
    while (readIndex >= static_cast<float> (echoDelayLineLength))
        readIndex -= static_cast<float> (echoDelayLineLength);

    const auto indexA = static_cast<int> (readIndex);
    const auto indexB = (indexA + 1) % echoDelayLineLength;
    const auto frac = readIndex - static_cast<float> (indexA);

    const auto sampleA = delayLine[(size_t) indexA];
    const auto sampleB = delayLine[(size_t) indexB];
    return sampleA + ((sampleB - sampleA) * frac);
}

void AudioPluginAudioProcessor::processSpace (juce::AudioBuffer<float>& buffer, int channelCount, int sampleCount)
{
    if (channelCount <= 0 || sampleCount <= 0)
        return;

    const auto spaceTypeIndex = juce::jlimit (0, 3, static_cast<int> (std::lround (apvts.getRawParameterValue ("spaceType")->load())));
    const auto spaceMix = juce::jlimit (0.0f, 1.0f, apvts.getRawParameterValue ("spaceMixPercent")->load() * 0.01f);
    const auto spaceDamping = juce::jlimit (0.0f, 1.0f, apvts.getRawParameterValue ("spaceDampingPercent")->load() * 0.01f);

    if (spaceTypeIndex == 0 || spaceMix <= 0.0001f)
        return;

    auto params = roomReverbParameters;
    params.freezeMode = 0.0f;
    params.width = 1.0f;
    params.wetLevel = 0.33f;
    params.dryLevel = 0.0f;

    switch (spaceTypeIndex)
    {
        case 1: // Espacio pequeno
            params.roomSize = 0.24f;
            params.width = 0.75f;
            params.damping = 0.72f;
            break;

        case 2: // Salon
            params.roomSize = 0.58f;
            params.width = 0.92f;
            params.damping = 0.50f;
            break;

        case 3: // Catedral
            params.roomSize = 0.93f;
            params.width = 1.00f;
            params.damping = 0.28f;
            break;

        default:
            break;
    }

    params.damping = juce::jlimit (0.0f, 1.0f, (0.45f * params.damping) + (0.55f * spaceDamping));
    roomReverbParameters = params;
    roomReverb.setParameters (roomReverbParameters);

    juce::AudioBuffer<float> wetBuffer;
    wetBuffer.makeCopyOf (buffer, true);

    if (channelCount > 1)
        roomReverb.processStereo (wetBuffer.getWritePointer (0), wetBuffer.getWritePointer (1), sampleCount);
    else
        roomReverb.processMono (wetBuffer.getWritePointer (0), sampleCount);

    const auto dryMix = 1.0f - spaceMix;
    for (int channel = 0; channel < channelCount; ++channel)
    {
        auto* out = buffer.getWritePointer (channel);
        auto* wet = wetBuffer.getReadPointer (channel);

        for (int sample = 0; sample < sampleCount; ++sample)
            out[sample] = (out[sample] * dryMix) + (wet[sample] * spaceMix);
    }
}

void AudioPluginAudioProcessor::updateMeters (float inputRms, float outputRms, float outputPeak) noexcept
{
    const auto toMeter = [] (float gain) noexcept
    {
        const auto db = juce::Decibels::gainToDecibels (juce::jmax (gain, 1.0e-6f), -60.0f);
        return juce::jlimit (0.0f, 1.0f, (db + 60.0f) / 60.0f);
    };

    const auto smoothValue = [] (float current, float target) noexcept
    {
        const auto alpha = target > current ? 0.33f : 0.08f;
        return current + ((target - current) * alpha);
    };

    const auto inCurrent = inputMeterLevel.load();
    const auto outCurrent = outputMeterLevel.load();

    inputMeterLevel.store (smoothValue (inCurrent, toMeter (inputRms)));
    outputMeterLevel.store (smoothValue (outCurrent, toMeter (outputRms)));

    auto hold = clippingHoldFrames.load();
    if (outputPeak >= 0.995f)
        hold = 15;
    else if (hold > 0)
        --hold;

    clippingHoldFrames.store (hold);
}

void AudioPluginAudioProcessor::appendRecordingBlock (const juce::AudioBuffer<float>& buffer, int channelCount, int sampleCount) noexcept
{
    if (! recordingTakeActive.load() || channelCount <= 0 || sampleCount <= 0)
        return;

    const juce::SpinLock::ScopedTryLockType lock (recordingTakeLock);
    if (! lock.isLocked())
        return;

    const auto channelsToWrite = juce::jlimit (1, maxSupportedChannels, juce::jmin (recordingTakeChannels, channelCount));
    for (int channel = 0; channel < channelsToWrite; ++channel)
    {
        const auto* input = buffer.getReadPointer (channel);
        auto& dst = recordingTakeBuffers[(size_t) channel];
        dst.insert (dst.end(), input, input + sampleCount);
    }

    recordingTakeSamples.store (static_cast<std::int64_t> (recordingTakeBuffers[0].size()));
}

void AudioPluginAudioProcessor::mixPlaybackTake (juce::AudioBuffer<float>& buffer, int channelCount, int sampleCount) noexcept
{
    if (! playbackTakeActive.load() || channelCount <= 0 || sampleCount <= 0)
        return;

    const juce::SpinLock::ScopedTryLockType lock (playbackTakeLock);
    if (! lock.isLocked())
        return;

    if (playbackTakeBuffer.getNumChannels() <= 0 || playbackTakeBuffer.getNumSamples() <= 0)
    {
        playbackTakeActive.store (false);
        playbackTakePosition = 0;
        return;
    }

    const auto remaining = playbackTakeBuffer.getNumSamples() - playbackTakePosition;
    if (remaining <= 0)
    {
        playbackTakeActive.store (false);
        playbackTakePosition = 0;
        return;
    }

    const auto blockSamples = juce::jmin (sampleCount, remaining);
    for (int channel = 0; channel < channelCount; ++channel)
    {
        const auto sourceChannel = juce::jmin (channel, playbackTakeBuffer.getNumChannels() - 1);
        buffer.addFrom (channel, 0, playbackTakeBuffer, sourceChannel, playbackTakePosition, blockSamples, 1.0f);
    }

    playbackTakePosition += blockSamples;
    if (playbackTakePosition >= playbackTakeBuffer.getNumSamples())
    {
        playbackTakeActive.store (false);
        playbackTakePosition = 0;
    }
}

juce::String AudioPluginAudioProcessor::makeTakeName (int sampleCount, double sampleRate)
{
    const auto safeRate = sampleRate > 1.0 ? sampleRate : 44100.0;
    const auto duration = static_cast<int> (std::lround (static_cast<double> (sampleCount) / safeRate));
    const auto minutes = duration / 60;
    const auto seconds = duration % 60;
    return juce::String::formatted ("Toma %d (%02d:%02d)", nextTakeNumber++, minutes, seconds);
}

float AudioPluginAudioProcessor::getPitchRatioForMode (VoiceMode mode, float customPitchSemitones) const noexcept
{
    switch (mode)
    {
        case VoiceMode::natural:   return 1.00f;
        case VoiceMode::deep:      return 0.72f;
        case VoiceMode::bright:    return 1.30f;
        case VoiceMode::robot:     return 0.92f;
        case VoiceMode::radio:     return 1.08f;
        case VoiceMode::giant:     return 0.58f;
        case VoiceMode::child:     return 1.42f;
        case VoiceMode::chipmunk:  return 1.72f;
        case VoiceMode::demon:     return 0.64f;
        case VoiceMode::whisper:   return 1.16f;
        case VoiceMode::telephone: return 1.10f;
        case VoiceMode::metallic:  return 0.86f;
        case VoiceMode::alien:     return 1.36f;
        case VoiceMode::male1:     return 0.88f;
        case VoiceMode::male2:     return 0.82f;
        case VoiceMode::male3:     return 0.76f;
        case VoiceMode::male4:     return 0.70f;
        case VoiceMode::female1:   return 1.16f;
        case VoiceMode::female2:   return 1.24f;
        case VoiceMode::female3:   return 1.32f;
        case VoiceMode::female4:   return 1.44f;
        case VoiceMode::custom:    return std::pow (2.0f, juce::jlimit (-12.0f, 12.0f, customPitchSemitones) / 12.0f);
    }

    return 1.0f;
}

void AudioPluginAudioProcessor::updateFilterSettings (VoiceMode mode)
{
    switch (mode)
    {
        case VoiceMode::natural:
            for (auto& filter : highPassFilters)
            {
                filter.setCutoffFrequency (90.0f);
                filter.setResonance (0.7f);
            }
            break;

        case VoiceMode::deep:
            for (int i = 0; i < maxSupportedChannels; ++i)
            {
                highPassFilters[(size_t) i].setCutoffFrequency (50.0f);
                highPassFilters[(size_t) i].setResonance (0.65f);
                lowPassFilters[(size_t) i].setCutoffFrequency (1800.0f);
                lowPassFilters[(size_t) i].setResonance (0.85f);
            }
            break;

        case VoiceMode::bright:
            for (int i = 0; i < maxSupportedChannels; ++i)
            {
                highPassFilters[(size_t) i].setCutoffFrequency (220.0f);
                highPassFilters[(size_t) i].setResonance (0.75f);
                lowPassFilters[(size_t) i].setCutoffFrequency (8500.0f);
                lowPassFilters[(size_t) i].setResonance (0.9f);
            }
            break;

        case VoiceMode::giant:
            for (int i = 0; i < maxSupportedChannels; ++i)
            {
                highPassFilters[(size_t) i].setCutoffFrequency (35.0f);
                highPassFilters[(size_t) i].setResonance (0.7f);
                lowPassFilters[(size_t) i].setCutoffFrequency (1200.0f);
                lowPassFilters[(size_t) i].setResonance (1.0f);
            }
            break;

        case VoiceMode::child:
            for (int i = 0; i < maxSupportedChannels; ++i)
            {
                highPassFilters[(size_t) i].setCutoffFrequency (260.0f);
                highPassFilters[(size_t) i].setResonance (0.8f);
                lowPassFilters[(size_t) i].setCutoffFrequency (10000.0f);
                lowPassFilters[(size_t) i].setResonance (0.85f);
            }
            break;

        case VoiceMode::chipmunk:
            for (int i = 0; i < maxSupportedChannels; ++i)
            {
                highPassFilters[(size_t) i].setCutoffFrequency (420.0f);
                highPassFilters[(size_t) i].setResonance (0.9f);
                lowPassFilters[(size_t) i].setCutoffFrequency (11000.0f);
                lowPassFilters[(size_t) i].setResonance (0.85f);
            }
            break;

        case VoiceMode::demon:
            for (int i = 0; i < maxSupportedChannels; ++i)
            {
                highPassFilters[(size_t) i].setCutoffFrequency (45.0f);
                highPassFilters[(size_t) i].setResonance (0.72f);
                lowPassFilters[(size_t) i].setCutoffFrequency (1500.0f);
                lowPassFilters[(size_t) i].setResonance (1.2f);
            }
            break;

        case VoiceMode::whisper:
            for (int i = 0; i < maxSupportedChannels; ++i)
            {
                highPassFilters[(size_t) i].setCutoffFrequency (900.0f);
                highPassFilters[(size_t) i].setResonance (0.75f);
                lowPassFilters[(size_t) i].setCutoffFrequency (9000.0f);
                lowPassFilters[(size_t) i].setResonance (0.6f);
            }
            break;

        case VoiceMode::robot:
            for (auto& filter : bandPassFilters)
            {
                filter.setCutoffFrequency (1200.0f);
                filter.setResonance (2.0f);
            }
            break;

        case VoiceMode::radio:
            for (auto& filter : bandPassFilters)
            {
                filter.setCutoffFrequency (1700.0f);
                filter.setResonance (3.2f);
            }
            break;

        case VoiceMode::telephone:
            for (auto& filter : bandPassFilters)
            {
                filter.setCutoffFrequency (1500.0f);
                filter.setResonance (2.9f);
            }
            break;

        case VoiceMode::metallic:
            for (auto& filter : bandPassFilters)
            {
                filter.setCutoffFrequency (2600.0f);
                filter.setResonance (4.2f);
            }
            break;

        case VoiceMode::alien:
            for (auto& filter : bandPassFilters)
            {
                filter.setCutoffFrequency (950.0f);
                filter.setResonance (1.5f);
            }
            break;

        case VoiceMode::male1:
            for (int i = 0; i < maxSupportedChannels; ++i)
            {
                highPassFilters[(size_t) i].setCutoffFrequency (75.0f);
                highPassFilters[(size_t) i].setResonance (0.72f);
                lowPassFilters[(size_t) i].setCutoffFrequency (3200.0f);
                lowPassFilters[(size_t) i].setResonance (0.82f);
            }
            break;

        case VoiceMode::male2:
            for (int i = 0; i < maxSupportedChannels; ++i)
            {
                highPassFilters[(size_t) i].setCutoffFrequency (68.0f);
                highPassFilters[(size_t) i].setResonance (0.72f);
                lowPassFilters[(size_t) i].setCutoffFrequency (2800.0f);
                lowPassFilters[(size_t) i].setResonance (0.86f);
            }
            break;

        case VoiceMode::male3:
            for (int i = 0; i < maxSupportedChannels; ++i)
            {
                highPassFilters[(size_t) i].setCutoffFrequency (62.0f);
                highPassFilters[(size_t) i].setResonance (0.74f);
                lowPassFilters[(size_t) i].setCutoffFrequency (2400.0f);
                lowPassFilters[(size_t) i].setResonance (0.9f);
            }
            break;

        case VoiceMode::male4:
            for (int i = 0; i < maxSupportedChannels; ++i)
            {
                highPassFilters[(size_t) i].setCutoffFrequency (56.0f);
                highPassFilters[(size_t) i].setResonance (0.76f);
                lowPassFilters[(size_t) i].setCutoffFrequency (2100.0f);
                lowPassFilters[(size_t) i].setResonance (0.94f);
            }
            break;

        case VoiceMode::female1:
            for (int i = 0; i < maxSupportedChannels; ++i)
            {
                highPassFilters[(size_t) i].setCutoffFrequency (170.0f);
                highPassFilters[(size_t) i].setResonance (0.76f);
                lowPassFilters[(size_t) i].setCutoffFrequency (7600.0f);
                lowPassFilters[(size_t) i].setResonance (0.8f);
            }
            break;

        case VoiceMode::female2:
            for (int i = 0; i < maxSupportedChannels; ++i)
            {
                highPassFilters[(size_t) i].setCutoffFrequency (210.0f);
                highPassFilters[(size_t) i].setResonance (0.78f);
                lowPassFilters[(size_t) i].setCutoffFrequency (8600.0f);
                lowPassFilters[(size_t) i].setResonance (0.82f);
            }
            break;

        case VoiceMode::female3:
            for (int i = 0; i < maxSupportedChannels; ++i)
            {
                highPassFilters[(size_t) i].setCutoffFrequency (250.0f);
                highPassFilters[(size_t) i].setResonance (0.82f);
                lowPassFilters[(size_t) i].setCutoffFrequency (9700.0f);
                lowPassFilters[(size_t) i].setResonance (0.84f);
            }
            break;

        case VoiceMode::female4:
            for (int i = 0; i < maxSupportedChannels; ++i)
            {
                highPassFilters[(size_t) i].setCutoffFrequency (300.0f);
                highPassFilters[(size_t) i].setResonance (0.86f);
                lowPassFilters[(size_t) i].setCutoffFrequency (11000.0f);
                lowPassFilters[(size_t) i].setResonance (0.88f);
            }
            break;

        case VoiceMode::custom:
            for (int i = 0; i < maxSupportedChannels; ++i)
            {
                highPassFilters[(size_t) i].setCutoffFrequency (80.0f);
                highPassFilters[(size_t) i].setResonance (0.7f);
                lowPassFilters[(size_t) i].setCutoffFrequency (9000.0f);
                lowPassFilters[(size_t) i].setResonance (0.8f);
            }
            break;
    }
}

void AudioPluginAudioProcessor::resetVoiceState() noexcept
{
    recordingTakeActive.store (false);
    playbackTakeActive.store (false);
    recordingTakeSamples.store (0);
    playbackTakePosition = 0;

    for (auto& delayLine : delayLines)
        std::fill (delayLine.begin(), delayLine.end(), 0.0f);

    for (auto& selfMonitorBuffer : selfMonitorBuffers)
        std::fill (selfMonitorBuffer.begin(), selfMonitorBuffer.end(), 0.0f);

    for (auto& recordingTakeBuffer : recordingTakeBuffers)
        std::fill (recordingTakeBuffer.begin(), recordingTakeBuffer.end(), 0.0f);

    for (auto& echoDelayLine : echoDelayLines)
        std::fill (echoDelayLine.begin(), echoDelayLine.end(), 0.0f);

    delayWritePosition.fill (0);
    echoWritePosition.fill (0);
    pitchSweepPhase.fill (0.0f);
    echoToneState.fill (0.0f);
    robotPhase.fill (0.0f);
    roomReverb.reset();
    inputMeterLevel.store (0.0f);
    outputMeterLevel.store (0.0f);
    clippingHoldFrames.store (0);
}

//==============================================================================
// This creates new instances of the plugin..
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new AudioPluginAudioProcessor();
}
