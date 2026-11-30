#include "PluginEditor.h"

//==============================================================================
// The logo: a tilted acoustic guitar with an eighth note, drawn as vector paths
// in a 100 x 100 design space. Tweak the numbers below to restyle it.
static void drawLogo (juce::Graphics& g, juce::Rectangle<float> area, juce::Colour fg, juce::Colour bg)
{
    const auto toArea = juce::AffineTransform::scale (area.getWidth() / 100.0f)
                            .translated (area.getX(), area.getY());

    const auto guitarTilt = juce::AffineTransform::rotation (0.6f, 40.0f, 50.0f).followedBy (toArea);
    const auto headTilt   = juce::AffineTransform::rotation (-0.35f, 78.0f, 80.0f).followedBy (toArea);

    auto shape = [&] (juce::Colour c, const juce::AffineTransform& t, auto&& build)
    {
        juce::Path p;
        build (p);
        g.setColour (c);
        g.fillPath (p, t);
    };

    // guitar body, neck and headstock
    shape (fg, guitarTilt, [] (juce::Path& p) { p.addEllipse (18.0f, 56.0f, 44.0f, 38.0f); });            // lower bout
    shape (fg, guitarTilt, [] (juce::Path& p) { p.addEllipse (23.0f, 40.0f, 34.0f, 28.0f); });            // upper bout
    shape (fg, guitarTilt, [] (juce::Path& p) { p.addRectangle (37.0f, 10.0f, 6.0f, 36.0f); });           // neck
    shape (fg, guitarTilt, [] (juce::Path& p) { p.addRoundedRectangle (35.0f, 2.0f, 10.0f, 12.0f, 2.0f); }); // headstock

    // sound hole and bridge
    shape (bg, guitarTilt, [] (juce::Path& p) { p.addEllipse (34.0f, 64.0f, 12.0f, 12.0f); });
    shape (bg, guitarTilt, [] (juce::Path& p) { p.addRectangle (33.0f, 83.0f, 14.0f, 2.5f); });

    // eighth note
    shape (fg, headTilt, [] (juce::Path& p) { p.addEllipse (70.0f, 74.0f, 16.0f, 12.0f); });              // note head
    shape (fg, toArea,   [] (juce::Path& p) { p.addRectangle (84.0f, 28.0f, 3.0f, 52.0f); });             // stem

    juce::Path flag;
    flag.startNewSubPath (87.0f, 28.0f);
    flag.cubicTo (88.0f, 42.0f, 99.0f, 44.0f, 95.0f, 62.0f);
    g.setColour (fg);
    g.strokePath (flag, juce::PathStrokeType (4.0f), toArea);
}

//==============================================================================
RiffGrabEditor::RiffGrabEditor (RiffGrabProcessor& p)
    : juce::AudioProcessorEditor (&p), proc (p)
{
    setLookAndFeel (&laf);
    setSize (520, 504);

    // Link box
    linkBox.setMultiLine (false);
    linkBox.setReturnKeyStartsNewLine (false);
    linkBox.setFont (juce::Font (juce::FontOptions (16.0f)));
    linkBox.setJustification (juce::Justification::centredLeft);
    linkBox.setIndents (16, 0);
    linkBox.setTextToShowWhenEmpty ("Paste a YouTube link", rg::muted);
    linkBox.onReturnKey = [this] { startConversion(); };
    addAndMakeVisible (linkBox);

    // If you just copied a YouTube link, start with it already filled in.
    const auto clip = juce::SystemClipboard::getTextFromClipboard().trim();
    if (Converter::looksLikeYouTubeUrl (clip))
        linkBox.setText (clip, false);

    // The Paste button reads the clipboard directly, which works even when
    // FL Studio swallows Ctrl+V while a plugin window is focused.
    pasteButton.onClick = [this]
    {
        const auto text = juce::SystemClipboard::getTextFromClipboard().trim();
        if (text.isNotEmpty())
            linkBox.setText (text, false);
    };
    addAndMakeVisible (pasteButton);

    // Format toggle
    for (auto* b : { &mp3Button, &wavButton })
    {
        b->setRadioGroupId (1);
        b->setClickingTogglesState (true);
        addAndMakeVisible (*b);
    }

    mp3Button.setToggleState (proc.format == "mp3", juce::dontSendNotification);
    wavButton.setToggleState (proc.format != "mp3", juce::dontSendNotification);
    mp3Button.onClick = [this] { proc.format = "mp3"; };
    wavButton.onClick = [this] { proc.format = "wav"; };

    // Convert (the one white button)
    convertButton.setColour (juce::TextButton::buttonColourId, rg::white);
    convertButton.setColour (juce::TextButton::textColourOffId, rg::black);
    convertButton.onClick = [this] { startConversion(); };
    addAndMakeVisible (convertButton);

    // Status
    statusLabel.setJustificationType (juce::Justification::centred);
    statusLabel.setFont (juce::Font (juce::FontOptions (13.0f)));
    statusLabel.setText ("Paste a link and press Convert.", juce::dontSendNotification);
    addAndMakeVisible (statusLabel);

    addAndMakeVisible (dragCard);

    // Footer
    openButton.onClick = [this]
    {
        proc.outputDir.createDirectory();
        proc.outputDir.startAsProcess();
    };
    folderButton.onClick = [this] { chooseFolder(); };
    updateButton.onClick = [this] { proc.converter.updateTool(); };

    for (auto* b : { &openButton, &folderButton, &updateButton })
        addAndMakeVisible (*b);

    // Show the last converted file if the window was closed and reopened.
    const auto snap = proc.converter.getSnapshot();
    if (snap.result != juce::File())
        dragCard.setFile (snap.result);

    startTimerHz (30);
}

RiffGrabEditor::~RiffGrabEditor()
{
    stopTimer();
    setLookAndFeel (nullptr);
}

//==============================================================================
void RiffGrabEditor::paint (juce::Graphics& g)
{
    g.fillAll (rg::black);

    drawLogo (g, { ((float) getWidth() - 64.0f) * 0.5f, 22.0f, 64.0f, 64.0f }, rg::white, rg::black);

    g.setColour (rg::white);
    g.setFont (juce::Font (juce::FontOptions (28.0f, juce::Font::bold)));
    g.drawText ("riffgrab", 0, 92, getWidth(), 34, juce::Justification::centred);

    g.setColour (rg::muted);
    g.setFont (juce::Font (juce::FontOptions (14.0f)));
    g.drawText ("Paste a YouTube link, convert it, drag it into your project.",
                0, 126, getWidth(), 20, juce::Justification::centred);

    // progress bar
    const juce::Rectangle<float> bar (24.0f, 376.0f, (float) getWidth() - 48.0f, 3.0f);
    g.setColour (rg::line);
    g.fillRoundedRectangle (bar, 1.5f);

    if (busy)
    {
        const float w = bar.getWidth() * 0.3f;
        const float x = bar.getX() + (bar.getWidth() - w) * (0.5f + 0.5f * std::sin (phase));
        g.setColour (rg::white);
        g.fillRoundedRectangle (x, bar.getY(), w, bar.getHeight(), 1.5f);
    }
}

void RiffGrabEditor::resized()
{
    const int m = 24;
    const int w = getWidth() - 2 * m;

    linkBox.setBounds      (m, 166, w - 92 - 10, 48);
    pasteButton.setBounds  (getWidth() - m - 92, 166, 92, 48);

    mp3Button.setBounds    (m, 226, 84, 40);
    wavButton.setBounds    (m + 84 + 8, 226, 84, 40);

    convertButton.setBounds (m, 278, w, 48);
    statusLabel.setBounds   (m, 334, w, 36);
    dragCard.setBounds      (m, 388, w, 60);

    const int fw = (w - 16) / 3;
    openButton.setBounds   (m, 460, fw, 30);
    folderButton.setBounds (m + fw + 8, 460, fw, 30);
    updateButton.setBounds (m + 2 * (fw + 8), 460, fw, 30);
}

//==============================================================================
void RiffGrabEditor::timerCallback()
{
    const auto snap = proc.converter.getSnapshot();

    busy = (snap.state == Converter::State::running);
    convertButton.setEnabled (! busy);
    updateButton.setEnabled (! busy);

    if (snap.message != lastMessage)
    {
        statusLabel.setText (snap.message, juce::dontSendNotification);
        lastMessage = snap.message;
    }

    if (snap.result != juce::File())
        dragCard.setFile (snap.result);

    if (busy)
    {
        phase += 0.12f;
        repaint (24, 372, getWidth() - 48, 10);
    }
}

void RiffGrabEditor::startConversion()
{
    proc.converter.convert (linkBox.getText(), proc.format, proc.outputDir);
}

void RiffGrabEditor::chooseFolder()
{
    chooser = std::make_unique<juce::FileChooser> ("Choose where converted files are saved", proc.outputDir);

    juce::Component::SafePointer<RiffGrabEditor> safeThis (this);

    chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectDirectories,
                          [safeThis] (const juce::FileChooser& fc)
                          {
                              const auto dir = fc.getResult();

                              if (safeThis != nullptr && dir.isDirectory())
                                  safeThis->proc.outputDir = dir;
                          });
}
