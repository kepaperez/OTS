#include <juce_audio_utils/juce_audio_utils.h>
#include <juce_dsp/juce_dsp.h>
#include <juce_gui_extra/juce_gui_extra.h>
#include "BinaryData.h"

class Processor : public juce::AudioProcessor
{
public:
    Processor() : AudioProcessor (BusesProperties()
                      .withInput ("In", juce::AudioChannelSet::stereo())
                      .withOutput ("Out", juce::AudioChannelSet::stereo())) {}

    juce::AudioProcessorValueTreeState params { *this, nullptr, "state", {
        std::make_unique<juce::AudioParameterFloat> (
            juce::ParameterID { "drive", 1 }, "Drive",
            juce::NormalisableRange<float> (0.0f, 1.0f), 0.25f),
        std::make_unique<juce::AudioParameterChoice> (
            juce::ParameterID { "type", 1 }, "Type",
            juce::StringArray { "Clean", "Crunchy", "Distorted" }, 0),
        std::make_unique<juce::AudioParameterFloat> (
            juce::ParameterID { "input", 1 }, "Input",
            juce::NormalisableRange<float> (-24.0f, 24.0f), 0.0f),
        std::make_unique<juce::AudioParameterFloat> (
            juce::ParameterID { "output", 1 }, "Output",
            juce::NormalisableRange<float> (-24.0f, 24.0f), 0.0f),
        std::make_unique<juce::AudioParameterBool> (
            juce::ParameterID { "bypass", 1 }, "Bypass", false) } };

    void prepareToPlay (double rate, int block) override
    {
        oversampling.initProcessing ((size_t) block);
        oversampling.reset();
        setLatencySamples ((int) oversampling.getLatencyInSamples());
        drive.reset (rate * 4.0, 0.02);
        drive.setCurrentAndTargetValue (*params.getRawParameterValue ("drive"));

        lastInput = gainOf ("input");
        lastOutput = gainOf ("output");

        for (auto& f : dcBlock)
        {
            f.setCoefficients (juce::IIRCoefficients::makeHighPass (rate, 20.0));
            f.reset();
        }
        wasBypassed = false;
    }
    void releaseResources() override {}

    bool isBusesLayoutSupported (const BusesLayout& l) const override
    {
        return l.getMainInputChannelSet() == juce::AudioChannelSet::stereo()
            && l.getMainOutputChannelSet() == juce::AudioChannelSet::stereo();
    }

    void processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&) override
    {
        juce::ScopedNoDenormals noDenormals;
        if (params.getRawParameterValue ("bypass")->load() >= 0.5f)
        {
            if (! wasBypassed)
            {
                oversampling.reset();
                for (auto& f : dcBlock)
                    f.reset();
            }

            lastInput = gainOf ("input");
            lastOutput = gainOf ("output");
            drive.setCurrentAndTargetValue (*params.getRawParameterValue ("drive"));
            wasBypassed = true;
            return;
        }

        wasBypassed = false;
        drive.setTargetValue (*params.getRawParameterValue ("drive"));

        // A mic is mono: copy left to right, in the standalone app only
        if (wrapperType == wrapperType_Standalone)
            buffer.copyFrom (1, 0, buffer, 0, 0, buffer.getNumSamples());

        const int type = (int) params.getRawParameterValue ("type")->load();
        const float maxDb = type == 0 ? 12.0f : type == 1 ? 24.0f : 36.0f;

        const float inputGain = gainOf ("input");
        buffer.applyGainRamp (0, buffer.getNumSamples(), lastInput, inputGain);
        lastInput = inputGain;

        juce::dsp::AudioBlock<float> block (buffer);
        auto up = oversampling.processSamplesUp (block);

        for (size_t i = 0; i < up.getNumSamples(); ++i)
        {
            const float amount = drive.getNextValue();
            const float gain = juce::Decibels::decibelsToGain (amount * maxDb);
            const float makeup = 1.0f / std::sqrt (gain);

            for (size_t ch = 0; ch < up.getNumChannels(); ++ch)
            {
                auto* data = up.getChannelPointer (ch);
                const float dry = data[i];
                const float x = dry * gain;
                const float shaped = type == 0 ? std::tanh (x)                           // smooth
                                   : type == 1 ? std::tanh (x + 0.3f) - std::tanh (0.3f) // asymmetric
                                               : juce::jlimit (-0.7f, 0.7f, x);          // hard clip
                const float wet = shaped * makeup;
                data[i] = dry + amount * (wet - dry); // 0% is clean
            }
        }
        oversampling.processSamplesDown (block);

        for (int ch = 0; ch < 2; ++ch)
            dcBlock[ch].processSamples (buffer.getWritePointer (ch), buffer.getNumSamples());

        const float outputGain = gainOf ("output");
        buffer.applyGainRamp (0, buffer.getNumSamples(), lastOutput, outputGain);
        lastOutput = outputGain;
    }

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    juce::AudioProcessorParameter* getBypassParameter() const override
    {
        return params.getParameter ("bypass");
    }
    const juce::String getName() const override { return "OTS-Saturation"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& dest) override
    {
        if (auto xml = params.copyState().createXml())
            copyXmlToBinary (*xml, dest);
    }
    void setStateInformation (const void* data, int size) override
    {
        if (auto xml = getXmlFromBinary (data, size))
            params.replaceState (juce::ValueTree::fromXml (*xml));
    }

private:
    float gainOf (const char* id)
    {
        return juce::Decibels::decibelsToGain (params.getRawParameterValue (id)->load());
    }
    float lastInput = 1.0f, lastOutput = 1.0f;
    bool wasBypassed = false;

    juce::dsp::Oversampling<float> oversampling {
        2, 2, juce::dsp::Oversampling<float>::filterHalfBandPolyphaseIIR, true, true };
    juce::SmoothedValue<float> drive;
    juce::IIRFilter dcBlock[2];
};

class Editor : public juce::AudioProcessorEditor
{
public:
    explicit Editor (Processor& p)
        : AudioProcessorEditor (p),
          attachment (*p.params.getParameter ("drive"), relay, nullptr),
          typeAttachment (*p.params.getParameter ("type"), typeRelay, nullptr),
          inputAttachment (*p.params.getParameter ("input"), inputRelay, nullptr),
          outputAttachment (*p.params.getParameter ("output"), outputRelay, nullptr),
          bypassAttachment (*p.params.getParameter ("bypass"), bypassRelay, nullptr)
    {
        addAndMakeVisible (web);
#if DEV_UI
        web.goToURL ("http://localhost:5173");
#else
        web.goToURL (juce::WebBrowserComponent::getResourceProviderRoot());
#endif
        setSize (320, 480);
    }
    void resized() override { web.setBounds (getLocalBounds()); }

private:
    static std::optional<juce::WebBrowserComponent::Resource> getResource (const juce::String& url)
    {
        if (url != "/" && url != "/index.html")
            return std::nullopt;

        auto* bytes = reinterpret_cast<const std::byte*> (BinaryData::index_html);
        return juce::WebBrowserComponent::Resource {
            { bytes, bytes + BinaryData::index_htmlSize }, "text/html" };
    }

    // Order matters: relay, then web view, then attachment
    juce::WebSliderRelay relay { "drive" };
    juce::WebComboBoxRelay typeRelay { "type" };
    juce::WebSliderRelay inputRelay { "input" };
    juce::WebSliderRelay outputRelay { "output" };
    juce::WebToggleButtonRelay bypassRelay { "bypass" };
    juce::WebBrowserComponent web { juce::WebBrowserComponent::Options{}
        .withBackend (juce::WebBrowserComponent::Options::Backend::webview2)
        .withWinWebView2Options (juce::WebBrowserComponent::Options::WinWebView2{}
            .withUserDataFolder (juce::File::getSpecialLocation (juce::File::tempDirectory)))
        .withNativeIntegrationEnabled()
        .withResourceProvider ([] (const auto& url) { return getResource (url); })
        .withOptionsFrom (relay)
        .withOptionsFrom (typeRelay)
        .withOptionsFrom (inputRelay)
        .withOptionsFrom (outputRelay)
        .withOptionsFrom (bypassRelay) };
    juce::WebSliderParameterAttachment attachment;
    juce::WebComboBoxParameterAttachment typeAttachment;
    juce::WebSliderParameterAttachment inputAttachment, outputAttachment;
    juce::WebToggleButtonParameterAttachment bypassAttachment;
};

juce::AudioProcessorEditor* Processor::createEditor() { return new Editor (*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new Processor(); }