#pragma once

#include "PluginProcessor.h"

namespace rg
{
    const juce::Colour black { 0xff000000 };
    const juce::Colour panel { 0xff141414 };
    const juce::Colour line  { 0xff2b2b2b };
    const juce::Colour white { 0xffffffff };
    const juce::Colour muted { 0xff8c8c8c };
}

//==============================================================================
// Black and white, rounded, flat: the same feel as cobalt.tools.
class BwLookAndFeel : public juce::LookAndFeel_V4
{
public:
    BwLookAndFeel()
    {
        setColour (juce::TextEditor::backgroundColourId,      rg::panel);
        setColour (juce::TextEditor::textColourId,            rg::white);
        setColour (juce::TextEditor::outlineColourId,         rg::line);
        setColour (juce::TextEditor::focusedOutlineColourId,  rg::white);
        setColour (juce::TextEditor::highlightColourId,       rg::white);
        setColour (juce::TextEditor::highlightedTextColourId, rg::black);
        setColour (juce::CaretComponent::caretColourId,       rg::white);

        setColour (juce::Label::textColourId,                 rg::muted);

        setColour (juce::TextButton::buttonColourId,          rg::panel);
        setColour (juce::TextButton::buttonOnColourId,        rg::white);
        setColour (juce::TextButton::textColourOffId,         rg::white);
        setColour (juce::TextButton::textColourOnId,          rg::black);
    }

    void drawButtonBackground (juce::Graphics& g, juce::Button& b, const juce::Colour& background,
                               bool highlighted, bool down) override
    {
        auto r = b.getLocalBounds().toFloat().reduced (0.5f);
        auto c = background;

        if (down)             c = c.darker (0.25f);
        else if (highlighted) c = c.brighter (0.12f);

        if (! b.isEnabled())
            c = c.withMultipliedAlpha (0.45f);

        g.setColour (c);
        g.fillRoundedRectangle (r, 12.0f);

        g.setColour (rg::line);
        g.drawRoundedRectangle (r, 12.0f, 1.0f);
    }

    juce::Font getTextButtonFont (juce::TextButton&, int buttonHeight) override
    {
        return juce::Font (juce::FontOptions (juce::jmin (15.0f, (float) buttonHeight * 0.42f), juce::Font::bold));
    }

    void fillTextEditorBackground (juce::Graphics& g, int w, int h, juce::TextEditor& te) override
    {
        g.setColour (te.findColour (juce::TextEditor::backgroundColourId));
        g.fillRoundedRectangle (0.0f, 0.0f, (float) w, (float) h, 12.0f);
    }

    void drawTextEditorOutline (juce::Graphics& g, int w, int h, juce::TextEditor& te) override
    {
        g.setColour (te.findColour (te.hasKeyboardFocus (true) ? juce::TextEditor::focusedOutlineColourId
                                                               : juce::TextEditor::outlineColourId));
        g.drawRoundedRectangle (0.5f, 0.5f, (float) w - 1.0f, (float) h - 1.0f, 12.0f, 1.0f);
    }
};

//==============================================================================
// Shows the converted file. Drag it out of the plugin and drop it into FL Studio.
class DragCard : public juce::Component
{
public:
    DragCard() { setMouseCursor (juce::MouseCursor::DraggingHandCursor); }

    void setFile (const juce::File& f)
    {
        if (f == file)
            return;

        file = f;
        repaint();
    }

    void paint (juce::Graphics& g) override
    {
        const bool hasFile = file.existsAsFile();
        auto r = getLocalBounds().toFloat().reduced (0.5f);

        g.setColour (rg::panel);
        g.fillRoundedRectangle (r, 12.0f);

        g.setColour (hasFile ? rg::white.withAlpha (0.4f) : rg::line);
        g.drawRoundedRectangle (r, 12.0f, 1.0f);

        // grip dots
        g.setColour (hasFile ? rg::white : rg::muted);
        for (int row = 0; row < 3; ++row)
            for (int col = 0; col < 2; ++col)
                g.fillEllipse (20.0f + (float) col * 8.0f, (float) getHeight() * 0.5f - 11.0f + (float) row * 9.0f, 3.5f, 3.5f);

        const int textX = 48;
        const int textW = getWidth() - textX - 16;

        g.setColour (hasFile ? rg::white : rg::muted);
        g.setFont (juce::Font (juce::FontOptions (15.0f, juce::Font::bold)));
        g.drawText (hasFile ? file.getFileName() : "No file yet",
                    textX, 10, textW, 22, juce::Justification::centredLeft);

        g.setColour (rg::muted);
        g.setFont (juce::Font (juce::FontOptions (13.0f)));
        g.drawText (hasFile ? "Drag this into the playlist, channel rack or Edison"
                            : "Converted files show up here",
                    textX, 32, textW, 20, juce::Justification::centredLeft);
    }

    void mouseDrag (const juce::MouseEvent& e) override
    {
        if (file.existsAsFile() && e.getDistanceFromDragStart() > 5)
        {
            juce::StringArray files;
            files.add (file.getFullPathName());
            juce::DragAndDropContainer::performExternalDragDropOfFiles (files, false, this);
        }
    }

    void mouseDoubleClick (const juce::MouseEvent&) override
    {
        if (file.existsAsFile())
            file.revealToUser();
    }

private:
    juce::File file;
};

//==============================================================================
class RiffGrabEditor : public juce::AudioProcessorEditor,
                       private juce::Timer
{
public:
    explicit RiffGrabEditor (RiffGrabProcessor&);
    ~RiffGrabEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;
    void startConversion();
    void chooseFolder();

    BwLookAndFeel laf;   // declared first so it is destroyed last
    RiffGrabProcessor& proc;

    juce::TextEditor linkBox;
    juce::TextButton pasteButton   { "Paste" };
    juce::TextButton mp3Button     { "MP3" };
    juce::TextButton wavButton     { "WAV" };
    juce::TextButton convertButton { "Convert" };
    juce::Label statusLabel;
    DragCard dragCard;
    juce::TextButton openButton    { "Open folder" };
    juce::TextButton folderButton  { "Change folder" };
    juce::TextButton updateButton  { "Update yt-dlp" };

    std::unique_ptr<juce::FileChooser> chooser;

    bool busy = false;
    float phase = 0.0f;
    juce::String lastMessage;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (RiffGrabEditor)
};
