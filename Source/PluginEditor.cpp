#include "PluginEditor.h"
#include <cmath>
#include <array>
#include <thread>

SampleGrabberAudioProcessorEditor::SampleGrabberAudioProcessorEditor (SampleGrabberAudioProcessor& p)
    : AudioProcessorEditor (&p), audioProcessor (p)
{
    setSize (820, 620);
    setResizable (true, true);
    setResizeLimits (620, 580, 1600, 1100);

    for (auto* button : { &loadButton, &fetchUrlButton, &previewButton, &stopButton, &exportButton })
        addAndMakeVisible (*button);

    addAndMakeVisible (fileLabel);
    addAndMakeVisible (urlInput);
    urlInput.setTextToShowWhenEmpty ("Paste a direct audio file URL (WAV / AIFF / FLAC / OGG)", juce::Colours::grey);
    urlInput.setColour (juce::TextEditor::backgroundColourId, juce::Colour::fromRGB (10, 13, 17));
    urlInput.setColour (juce::TextEditor::textColourId, juce::Colours::white);
    urlInput.setColour (juce::TextEditor::outlineColourId, juce::Colour::fromRGB (55, 65, 72));
    fileLabel.setText ("No audio loaded", juce::dontSendNotification);
    fileLabel.setColour (juce::Label::textColourId, juce::Colours::white);
    fileLabel.setJustificationType (juce::Justification::centredLeft);

    for (auto* slider : { &startSlider, &endSlider })
    {
        addAndMakeVisible (*slider);
        slider->setSliderStyle (juce::Slider::LinearHorizontal);
        slider->setTextBoxStyle (juce::Slider::TextBoxRight, false, 78, 24);
        slider->setNumDecimalPlacesToDisplay (4);
    }

    startSlider.setRange (0.0, 0.99999, 0.00001);
    endSlider.setRange (0.00001, 1.0, 0.00001);
    startSlider.setValue (audioProcessor.getSelectionStart());
    endSlider.setValue (audioProcessor.getSelectionEnd());

    for (auto* label : { &startLabel, &endLabel, &selectionInfo })
    {
        addAndMakeVisible (*label);
        label->setColour (juce::Label::textColourId, juce::Colours::silver);
    }
    startLabel.setText ("START", juce::dontSendNotification);
    endLabel.setText ("END", juce::dontSendNotification);
    selectionInfo.setJustificationType (juce::Justification::centredRight);

    addAndMakeVisible (snapButton);
    addAndMakeVisible (monoButton);
    snapButton.setToggleState (true, juce::dontSendNotification);

    addAndMakeVisible (bitDepthBox);
    bitDepthBox.addItem ("16-bit WAV", 16);
    bitDepthBox.addItem ("24-bit WAV", 24);
    bitDepthBox.addItem ("32-bit WAV", 32);
    bitDepthBox.setSelectedId (24);

    startSlider.onValueChange = [this]
    {
        if (startSlider.getValue() >= endSlider.getValue())
            endSlider.setValue (juce::jmin (1.0, startSlider.getValue() + 0.00001), juce::dontSendNotification);
        audioProcessor.setSelection (startSlider.getValue(), endSlider.getValue());
        updateSelectionReadout();
        repaint();
    };
    endSlider.onValueChange = [this]
    {
        if (endSlider.getValue() <= startSlider.getValue())
            startSlider.setValue (juce::jmax (0.0, endSlider.getValue() - 0.00001), juce::dontSendNotification);
        audioProcessor.setSelection (startSlider.getValue(), endSlider.getValue());
        updateSelectionReadout();
        repaint();
    };

    loadButton.onClick = [this] { chooseAudioFile(); };
    fetchUrlButton.onClick = [this] { fetchDirectAudioUrl(); };
    previewButton.onClick = [this]
    {
        audioProcessor.startPreview (startSlider.getValue(), endSlider.getValue());
    };
    stopButton.onClick = [this] { audioProcessor.stopPreview(); };
    exportButton.onClick = [this] { exportAndDrag(); };

    updateSelectionReadout();
    startTimerHz (12);
}

juce::Rectangle<int> SampleGrabberAudioProcessorEditor::getWaveformBounds() const
{
    return { 24, 142, getWidth() - 48, 166 };
}

void SampleGrabberAudioProcessorEditor::paint (juce::Graphics& g)
{
    g.fillAll (juce::Colour::fromRGB (15, 18, 22));

    g.setColour (juce::Colour::fromRGB (25, 30, 36));
    g.fillRoundedRectangle (getLocalBounds().toFloat().reduced (8.0f), 12.0f);

    g.setColour (juce::Colours::white);
    g.setFont (juce::FontOptions (25.0f, juce::Font::bold));
    g.drawText ("CRAY LDR", 24, 18, 250, 32, juce::Justification::left);

    g.setColour (juce::Colour::fromRGB (0, 210, 180));
    g.setFont (juce::FontOptions (13.0f, juce::Font::bold));
    g.drawText ("SAMPLE GRABBER  /  AUDIO REGION WORKSTATION", 26, 52, 460, 20,
                juce::Justification::left);

    const auto wave = getWaveformBounds();
    g.setColour (juce::Colour::fromRGB (9, 12, 16));
    g.fillRoundedRectangle (wave.toFloat(), 7.0f);

    for (int division = 1; division < 8; ++division)
    {
        const auto x = wave.getX() + wave.getWidth() * division / 8;
        g.setColour (juce::Colours::white.withAlpha (0.07f));
        g.drawVerticalLine (x, static_cast<float> (wave.getY()), static_cast<float> (wave.getBottom()));
    }

    if (audioProcessor.hasSourceAudio())
    {
        const auto startX = wave.getX() + juce::roundToInt (startSlider.getValue() * wave.getWidth());
        const auto endX = wave.getX() + juce::roundToInt (endSlider.getValue() * wave.getWidth());

        g.setColour (juce::Colour (0x5530d8c0));
        g.fillRect (juce::Rectangle<int> (startX, wave.getY(), juce::jmax (1, endX - startX), wave.getHeight()));

        const auto peaks = audioProcessor.getWaveformPeaks (wave.getWidth());
        const auto mid = wave.getCentreY();
        for (int x = 0; x < peaks.size(); ++x)
        {
            const auto peak = juce::jlimit (0.0f, 1.0f, peaks.getReference (x));
            const auto height = juce::jmax (1.0f, peak * static_cast<float> (wave.getHeight()) * 0.44f);
            g.setColour (juce::Colour::fromRGB (0, 210, 180).withAlpha (0.9f));
            g.drawVerticalLine (wave.getX() + x, static_cast<float> (mid) - height,
                                static_cast<float> (mid) + height);
        }

        g.setColour (juce::Colours::white.withAlpha (0.95f));
        g.drawLine (static_cast<float> (startX), static_cast<float> (wave.getY()),
                    static_cast<float> (startX), static_cast<float> (wave.getBottom()), 2.0f);
        g.drawLine (static_cast<float> (endX), static_cast<float> (wave.getY()),
                    static_cast<float> (endX), static_cast<float> (wave.getBottom()), 2.0f);

        g.setColour (juce::Colour::fromRGB (0, 210, 180));
        g.fillRoundedRectangle (juce::Rectangle<float> (static_cast<float> (startX - 4),
            static_cast<float> (wave.getY() + 5), 8.0f, 16.0f), 3.0f);
        g.fillRoundedRectangle (juce::Rectangle<float> (static_cast<float> (endX - 4),
            static_cast<float> (wave.getY() + 5), 8.0f, 16.0f), 3.0f);
    }
    else
    {
        g.setColour (juce::Colours::grey);
        g.setFont (juce::FontOptions (14.0f));
        g.drawText ("LOAD AUDIO  •  WAV / AIFF / FLAC / OGG",
                    wave, juce::Justification::centred);
    }

    g.setColour (juce::Colours::grey);
    g.setFont (juce::FontOptions (11.0f));
    g.drawText ("DRAG THE WHITE MARKERS TO SET THE REGION",
                wave.getX(), wave.getBottom() + 7, wave.getWidth(), 16,
                juce::Justification::centred);

    g.setColour (juce::Colours::grey);
    g.drawText ("LOCAL FILES  •  SAMPLE-RATE CONVERSION  •  WAV EXPORT  •  DRAG TO DAW",
                24, getHeight() - 24, getWidth() - 48, 16, juce::Justification::centred);
}

void SampleGrabberAudioProcessorEditor::resized()
{
    auto width = getWidth();
    loadButton.setBounds (24, 68, 132, 28);
    fileLabel.setBounds (168, 68, width - 192, 28);
    urlInput.setBounds (24, 102, width - 210, 28);
    fetchUrlButton.setBounds (width - 176, 102, 152, 28);

    startLabel.setBounds (24, 342, 70, 22);
    startSlider.setBounds (100, 338, width - 124, 30);
    endLabel.setBounds (24, 380, 70, 22);
    endSlider.setBounds (100, 376, width - 124, 30);

    selectionInfo.setBounds (24, 412, width - 48, 22);

    auto row = juce::Rectangle<int> (24, 448, width - 48, 30);
    snapButton.setBounds (row.removeFromLeft (168));
    monoButton.setBounds (row.removeFromLeft (132));
    bitDepthBox.setBounds (row.removeFromLeft (130).reduced (2, 1));

    auto buttons = juce::Rectangle<int> (24, 492, width - 48, 42);
    previewButton.setBounds (buttons.removeFromLeft (130));
    buttons.removeFromLeft (10);
    stopButton.setBounds (buttons.removeFromLeft (82));
    buttons.removeFromLeft (10);
    exportButton.setBounds (buttons.removeFromLeft (176));
}

void SampleGrabberAudioProcessorEditor::updateSelectionReadout()
{
    const auto startSeconds = audioProcessor.getSourceDurationSeconds() * startSlider.getValue();
    const auto endSeconds = audioProcessor.getSourceDurationSeconds() * endSlider.getValue();
    const auto duration = juce::jmax (0.0, endSeconds - startSeconds);
    selectionInfo.setText ("IN  " + juce::String (startSeconds, 3) + " s    OUT  "
        + juce::String (endSeconds, 3) + " s    LENGTH  " + juce::String (duration, 3)
        + " s    SOURCE  " + juce::String (audioProcessor.getSourceSampleRate(), 0) + " Hz",
        juce::dontSendNotification);
}

void SampleGrabberAudioProcessorEditor::setSelectionFromWaveform (int x)
{
    const auto wave = getWaveformBounds();
    auto position = juce::jlimit (0.0, 1.0,
        static_cast<double> (x - wave.getX()) / static_cast<double> (wave.getWidth()));

    if (snapButton.getToggleState())
        position = audioProcessor.snapToNearestZeroCrossing (position);

    if (draggingStart)
        startSlider.setValue (juce::jmin (position, endSlider.getValue() - 0.00001));
    else if (draggingEnd)
        endSlider.setValue (juce::jmax (position, startSlider.getValue() + 0.00001));
}

void SampleGrabberAudioProcessorEditor::mouseDown (const juce::MouseEvent& event)
{
    const auto wave = getWaveformBounds();
    if (! audioProcessor.hasSourceAudio() || ! wave.contains (event.getPosition()))
        return;

    const auto startX = wave.getX() + juce::roundToInt (startSlider.getValue() * wave.getWidth());
    const auto endX = wave.getX() + juce::roundToInt (endSlider.getValue() * wave.getWidth());
    const auto distanceStart = std::abs (event.x - startX);
    const auto distanceEnd = std::abs (event.x - endX);

    draggingStart = distanceStart <= distanceEnd;
    draggingEnd = ! draggingStart;
    setSelectionFromWaveform (event.x);
}

void SampleGrabberAudioProcessorEditor::mouseDrag (const juce::MouseEvent& event)
{
    if (draggingStart || draggingEnd)
        setSelectionFromWaveform (event.x);
}

void SampleGrabberAudioProcessorEditor::mouseUp (const juce::MouseEvent&)
{
    draggingStart = false;
    draggingEnd = false;
}

void SampleGrabberAudioProcessorEditor::timerCallback()
{
    const auto path = audioProcessor.getLoadedFilePath();
    const auto name = audioProcessor.getLoadedFileName();
    if (name.isNotEmpty() && ! juce::File (path).existsAsFile())
        fileLabel.setText ("MISSING: " + name + "  —  LOAD AUDIO TO RELINK", juce::dontSendNotification);
    else
        fileLabel.setText (name.isNotEmpty() ? name : "No audio loaded", juce::dontSendNotification);

    previewButton.setButtonText (audioProcessor.isPreviewing() ? "PLAYING..." : "PREVIEW");
    previewButton.setEnabled (audioProcessor.hasSourceAudio());
    stopButton.setEnabled (audioProcessor.isPreviewing());
    exportButton.setEnabled (audioProcessor.hasSourceAudio());
    updateSelectionReadout();
}

void SampleGrabberAudioProcessorEditor::chooseAudioFile()
{
    auto chooser = std::make_shared<juce::FileChooser> (
        "Load or relink audio", juce::File{}, "*.wav;*.aif;*.aiff;*.flac;*.ogg");
    juce::Component::SafePointer<SampleGrabberAudioProcessorEditor> safeThis (this);
    chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
        [safeThis, chooser] (const juce::FileChooser& fc)
        {
            if (safeThis == nullptr)
                return;

            const auto file = fc.getResult();
            if (! file.existsAsFile())
                return;

            safeThis->audioProcessor.stopPreview();
            if (! safeThis->audioProcessor.loadAudioFile (file))
            {
                juce::AlertWindow::showMessageBoxAsync (juce::AlertWindow::WarningIcon,
                    "Sample Grabber", "The file could not be decoded or exceeds the 1 GB decoded-memory safety limit.");
                return;
            }

            safeThis->startSlider.setValue (0.0, juce::dontSendNotification);
            safeThis->endSlider.setValue (1.0, juce::dontSendNotification);
            safeThis->audioProcessor.setSelection (0.0, 1.0);
            safeThis->updateSelectionReadout();
            safeThis->repaint();
        });
}

void SampleGrabberAudioProcessorEditor::fetchDirectAudioUrl()
{
    const auto address = urlInput.getText().trim();
    const juce::URL sourceUrl (address);
    const auto scheme = sourceUrl.getScheme().toLowerCase();

    if (! sourceUrl.isWellFormed() || (scheme != "https" && scheme != "http"))
    {
        juce::AlertWindow::showMessageBoxAsync (juce::AlertWindow::WarningIcon,
            "Sample Grabber", "Enter a valid direct HTTP or HTTPS audio-file URL. Video pages and streaming platforms are not supported.");
        return;
    }

    auto extension = juce::File (sourceUrl.getFileName()).getFileExtension()
                         .toLowerCase().trimCharactersAtStart (".");
    const auto downloads = juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory)
        .getChildFile ("CRAY LDR").getChildFile ("Sample Grabber").getChildFile ("Downloads");

    if (downloads.createDirectory().failed())
    {
        juce::AlertWindow::showMessageBoxAsync (juce::AlertWindow::WarningIcon,
            "Sample Grabber", "The download folder could not be created.");
        return;
    }

    const auto unique = juce::String (juce::Time::getMillisecondCounter())
                      + "_" + juce::String (juce::Random::getSystemRandom().nextInt());
    const juce::File temporaryFile = downloads.getChildFile ("remote_" + unique + ".part");

    fetchUrlButton.setEnabled (false);
    fileLabel.setText ("Downloading direct audio URL...", juce::dontSendNotification);

    juce::Component::SafePointer<SampleGrabberAudioProcessorEditor> safeThis (this);
    std::thread ([safeThis, sourceUrl, temporaryFile, extension, unique]
    {
        juce::String error;
        juce::String contentType;
        juce::String finalExtension = extension;
        juce::StringPairArray responseHeaders;
        int statusCode = 0;

        const auto options = juce::URL::InputStreamOptions (juce::URL::ParameterHandling::inAddress)
            .withConnectionTimeoutMs (15000)
            .withNumRedirectsToFollow (5)
            .withResponseHeaders (&responseHeaders)
            .withStatusCode (&statusCode);

        auto input = sourceUrl.createInputStream (options);
        if (input == nullptr)
        {
            error = "The URL could not be opened. Check the address and server permissions.";
        }
        else if (statusCode != 0 && (statusCode < 200 || statusCode >= 300))
        {
            error = "The server returned HTTP " + juce::String (statusCode) + ".";
        }
        else
        {
            const auto keys = responseHeaders.getAllKeys();
            for (const auto& key : keys)
                if (key.equalsIgnoreCase ("Content-Type"))
                    contentType = responseHeaders.getValue (key, {}).upToFirstOccurrenceOf (";", false, false).trim();

            if (finalExtension.isEmpty())
            {
                if (contentType.containsIgnoreCase ("wav")) finalExtension = "wav";
                else if (contentType.containsIgnoreCase ("aiff")) finalExtension = "aiff";
                else if (contentType.containsIgnoreCase ("flac")) finalExtension = "flac";
                else if (contentType.containsIgnoreCase ("ogg")) finalExtension = "ogg";
            }

            const auto supportedExtension = finalExtension == "wav" || finalExtension == "aif"
                || finalExtension == "aiff" || finalExtension == "flac" || finalExtension == "ogg";
            const auto audioMime = contentType.startsWithIgnoreCase ("audio/")
                || contentType.equalsIgnoreCase ("application/octet-stream")
                || contentType.equalsIgnoreCase ("binary/octet-stream");

            if (! supportedExtension || (! contentType.isEmpty() && ! audioMime))
            {
                error = "The URL does not point to a supported direct audio file (WAV, AIFF, FLAC or OGG).";
            }
            else
            {
                std::unique_ptr<juce::FileOutputStream> output (temporaryFile.createOutputStream());
                if (output == nullptr)
                {
                    error = "The audio could not be written to the download folder.";
                }
                else
                {
                    std::array<char, 65536> buffer {};
                    int64_t totalBytes = 0;
                    bool writeOk = true;
                    constexpr int64_t maxDownloadBytes = 512ll * 1024ll * 1024ll;

                    for (;;)
                    {
                        const auto bytesRead = input->read (buffer.data(), static_cast<int> (buffer.size()));
                        if (bytesRead <= 0)
                            break;

                        totalBytes += bytesRead;
                        if (totalBytes > maxDownloadBytes)
                        {
                            error = "The direct audio file exceeds the 512 MB download limit.";
                            writeOk = false;
                            break;
                        }

                        if (! output->write (buffer.data(), static_cast<size_t> (bytesRead)))
                        {
                            error = "A disk write error interrupted the download.";
                            writeOk = false;
                            break;
                        }
                    }

                    if (writeOk && totalBytes < 44)
                    {
                        error = "The server returned an empty or incomplete audio file.";
                        writeOk = false;
                    }

                    if (writeOk)
                        output->flush();

                    output.reset();

                    if (writeOk && (! temporaryFile.existsAsFile() || temporaryFile.getSize() < 44))
                    {
                        error = "The downloaded audio could not be flushed to disk.";
                        writeOk = false;
                    }
                    input.reset();

                    if (writeOk)
                    {
                        const auto finalFile = temporaryFile.getSiblingFile ("remote_" + unique + "." + finalExtension);
                        if (! temporaryFile.moveFileTo (finalFile))
                            error = "The downloaded audio could not be finalized.";
                        else
                        {
                            juce::MessageManager::callAsync ([safeThis, finalFile]
                            {
                                if (safeThis == nullptr)
                                    return;

                                safeThis->fetchUrlButton.setEnabled (true);
                                if (! safeThis->audioProcessor.loadAudioFile (finalFile))
                                {
                                    juce::AlertWindow::showMessageBoxAsync (juce::AlertWindow::WarningIcon,
                                        "Sample Grabber", "The download is not a valid supported audio file.");
                                    safeThis->fileLabel.setText ("Unsupported or corrupt audio", juce::dontSendNotification);
                                    return;
                                }

                                safeThis->startSlider.setValue (0.0, juce::dontSendNotification);
                                safeThis->endSlider.setValue (1.0, juce::dontSendNotification);
                                safeThis->audioProcessor.setSelection (0.0, 1.0);
                                safeThis->updateSelectionReadout();
                                safeThis->fileLabel.setText (safeThis->audioProcessor.getLoadedFileName(),
                                                              juce::dontSendNotification);
                                safeThis->repaint();
                            });
                            return;
                        }
                    }
                }
            }
        }

        temporaryFile.deleteFile();
        juce::MessageManager::callAsync ([safeThis, error]
        {
            if (safeThis == nullptr)
                return;
            safeThis->fetchUrlButton.setEnabled (true);
            safeThis->fileLabel.setText ("URL import failed", juce::dontSendNotification);
            juce::AlertWindow::showMessageBoxAsync (juce::AlertWindow::WarningIcon,
                "Sample Grabber", error.isNotEmpty() ? error : "The direct audio URL could not be imported.");
        });
    }).detach();
}

void SampleGrabberAudioProcessorEditor::exportAndDrag()
{
    if (! audioProcessor.hasSourceAudio())
        return;

    auto baseName = juce::File (audioProcessor.getLoadedFilePath()).getFileNameWithoutExtension();
    if (baseName.isEmpty())
        baseName = "CRAY_LDR_SAMPLE";

    auto chooser = std::make_shared<juce::FileChooser> (
        "Export selected region",
        juce::File::getSpecialLocation (juce::File::userMusicDirectory)
            .getChildFile (baseName + "_sample.wav"), "*.wav");

    juce::Component::SafePointer<SampleGrabberAudioProcessorEditor> safeThis (this);
    chooser->launchAsync (juce::FileBrowserComponent::saveMode
                              | juce::FileBrowserComponent::canSelectFiles
                              | juce::FileBrowserComponent::warnAboutOverwriting,
        [safeThis, chooser] (const juce::FileChooser& fc)
        {
            if (safeThis == nullptr)
                return;

            auto destination = fc.getResult();
            if (destination == juce::File{})
                return;
            if (! destination.hasFileExtension ("wav"))
                destination = destination.withFileExtension ("wav");

            const auto depth = safeThis->bitDepthBox.getSelectedId();
            const auto mono = safeThis->monoButton.getToggleState();
            if (! safeThis->audioProcessor.exportSelection (destination,
                    safeThis->startSlider.getValue(), safeThis->endSlider.getValue(), depth, mono))
            {
                juce::AlertWindow::showMessageBoxAsync (juce::AlertWindow::WarningIcon,
                    "Sample Grabber", "The selected region could not be exported.");
                return;
            }

            safeThis->lastExportedFile = destination;
            juce::DragAndDropContainer::performExternalDragDropOfFiles (
                juce::StringArray { destination.getFullPathName() }, true, safeThis.getComponent());
        });
}
