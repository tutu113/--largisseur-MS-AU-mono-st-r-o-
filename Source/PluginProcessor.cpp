#include <juce_audio_utils/juce_audio_utils.h>
#include "Dsp.h"

class ElargisseurMS : public juce::AudioProcessor
{
public:
    ElargisseurMS()
        : AudioProcessor (BusesProperties()
              .withInput  ("Input",  juce::AudioChannelSet::mono(),   true)
              .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
          state (*this, nullptr, "PARAMS", createLayout())
    {}

    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout()
    {
        using P = juce::AudioParameterFloat;
        return {
            std::make_unique<P> (juce::ParameterID { "width", 1 }, "Largeur",
                                 juce::NormalisableRange<float> (0.0f, 1.5f, 0.01f), 0.8f),
            std::make_unique<P> (juce::ParameterID { "cutoff", 1 }, "Graves au centre (Hz)",
                                 juce::NormalisableRange<float> (50.0f, 500.0f, 1.0f), 250.0f),
            std::make_unique<P> (juce::ParameterID { "gain", 1 }, "Gain de sortie (dB)",
                                 juce::NormalisableRange<float> (-12.0f, 6.0f, 0.1f), 0.0f)
        };
    }

    bool isBusesLayoutSupported (const BusesLayout& l) const override
    {
        const auto in = l.getMainInputChannelSet();
        return (in == juce::AudioChannelSet::mono() || in == juce::AudioChannelSet::stereo())
            && l.getMainOutputChannelSet() == juce::AudioChannelSet::stereo();
    }

    void prepareToPlay (double sampleRate, int) override
    {
        side.prepare (sampleRate);
        width.reset (sampleRate, 0.02);
        gain.reset (sampleRate, 0.02);
        width.setCurrentAndTargetValue (value ("width"));
        gain.setCurrentAndTargetValue (juce::Decibels::decibelsToGain (value ("gain")));
    }

    void releaseResources() override {}

    void processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&) override
    {
        juce::ScopedNoDenormals noDenormals;
        side.setCutoff (value ("cutoff"));
        width.setTargetValue (value ("width"));
        gain.setTargetValue (juce::Decibels::decibelsToGain (value ("gain")));

        if (buffer.getNumChannels() < 2)
            return;   // sécurité : le son passe sans traitement

        const bool stereoIn = getTotalNumInputChannels() > 1;
        auto* left  = buffer.getWritePointer (0);
        auto* right = buffer.getWritePointer (1);

        for (int i = 0; i < buffer.getNumSamples(); ++i)
        {
            const float x = stereoIn ? 0.5f * (left[i] + right[i]) : left[i];
            const float s = width.getNextValue() * side.process (x);
            const float g = gain.getNextValue();
            left[i]  = g * (x + s);
            right[i] = g * (x - s);
        }
    }

    juce::AudioProcessorEditor* createEditor() override { return new Editor (*this, state); }
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "Elargisseur MS"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 0.2; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& data) override
    {
        if (auto xml = state.copyState().createXml())
            copyXmlToBinary (*xml, data);
    }

    void setStateInformation (const void* data, int size) override
    {
        if (auto xml = getXmlFromBinary (data, size))
            state.replaceState (juce::ValueTree::fromXml (*xml));
    }

private:
    class Editor : public juce::AudioProcessorEditor
    {
    public:
        Editor (juce::AudioProcessor& p, juce::AudioProcessorValueTreeState& st)
            : juce::AudioProcessorEditor (p)
        {
            const char* ids[3]   = { "width", "cutoff", "gain" };
            const char* names[3] = { "Largeur", "Graves au centre (Hz)", "Gain de sortie (dB)" };

            for (int i = 0; i < 3; ++i)
            {
                label[i].setText (names[i], juce::dontSendNotification);
                slider[i].setSliderStyle (juce::Slider::LinearHorizontal);
                slider[i].setTextBoxStyle (juce::Slider::TextBoxRight, false, 70, 24);
                addAndMakeVisible (label[i]);
                addAndMakeVisible (slider[i]);
                link[i] = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (st, ids[i], slider[i]);
            }

            setSize (460, 160);
        }

        void paint (juce::Graphics& g) override { g.fillAll (juce::Colour (0xff222222)); }

        void resized() override
        {
            auto area = getLocalBounds().reduced (12);
            for (int i = 0; i < 3; ++i)
            {
                auto row = area.removeFromTop (45);
                label[i].setBounds (row.removeFromLeft (170));
                slider[i].setBounds (row);
            }
        }

    private:
        juce::Label label[3];
        juce::Slider slider[3];
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> link[3];
    };

    float value (const char* id) const { return state.getRawParameterValue (id)->load(); }

    juce::AudioProcessorValueTreeState state;
    SideGenerator side;
    juce::SmoothedValue<float> width, gain;
};

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new ElargisseurMS(); }
