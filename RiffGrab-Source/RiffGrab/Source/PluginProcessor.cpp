#include "PluginProcessor.h"
#include "PluginEditor.h"

RiffGrabProcessor::RiffGrabProcessor()
    : juce::AudioProcessor (BusesProperties()
                                .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                                .withOutput ("Output", juce::AudioChannelSet::stereo(), true))
{
    outputDir = juce::File::getSpecialLocation (juce::File::userDocumentsDirectory).getChildFile ("RiffGrab");

    // Create the tools folder up front so it's easy to find and drop yt-dlp / ffmpeg into.
    Converter::toolsDir().createDirectory();
}

bool RiffGrabProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    return layouts.getMainOutputChannelSet() == layouts.getMainInputChannelSet()
        && ! layouts.getMainOutputChannelSet().isDisabled();
}

juce::AudioProcessorEditor* RiffGrabProcessor::createEditor()
{
    return new RiffGrabEditor (*this);
}

void RiffGrabProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    juce::XmlElement xml ("RIFFGRAB");
    xml.setAttribute ("format", format);
    xml.setAttribute ("outDir", outputDir.getFullPathName());
    copyXmlToBinary (xml, destData);
}

void RiffGrabProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
    {
        if (xml->hasTagName ("RIFFGRAB"))
        {
            format = xml->getStringAttribute ("format", "wav") == "mp3" ? "mp3" : "wav";

            const auto dir = xml->getStringAttribute ("outDir");
            if (dir.isNotEmpty())
                outputDir = juce::File (dir);
        }
    }
}

// This creates new instances of the plugin.
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new RiffGrabProcessor();
}
