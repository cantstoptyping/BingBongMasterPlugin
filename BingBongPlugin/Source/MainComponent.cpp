#include "MainComponent.h"

//==============================================================================
MainComponent::MainComponent()
{
    // Set up the gain slider
    gainSlider.setSliderStyle(juce::Slider::RotaryVerticalDrag);
    gainSlider.setRange(0.0, 2.0, 0.01);  // 0 to 2x gain
    gainSlider.setValue(1.0);
    gainSlider.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 50, 20);
    addAndMakeVisible(gainSlider);

    gainSlider.onValueChange = [this] { currentGain = (float)gainSlider.getValue(); };

    // Label
    gainLabel.setText("Gain", juce::dontSendNotification);
    gainLabel.attachToComponent(&gainSlider, false);
    addAndMakeVisible(gainLabel);

    setSize(800, 600);
    startTimer(30);

    if (juce::RuntimePermissions::isRequired(juce::RuntimePermissions::recordAudio)
        && !juce::RuntimePermissions::isGranted(juce::RuntimePermissions::recordAudio))
    {
        juce::RuntimePermissions::request(juce::RuntimePermissions::recordAudio,
            [&](bool granted) { setAudioChannels(granted ? 2 : 0, 2); });
    }
    else
    {
        setAudioChannels(2, 2);
    }
}

MainComponent::~MainComponent()
{
    // This shuts down the audio device and clears the audio source.
    stopTimer();
    shutdownAudio();
}

//==============================================================================
void MainComponent::timerCallback()
{
    repaint();  // Redraw the window
}
void MainComponent::prepareToPlay (int samplesPerBlockExpected, double sampleRate)
{
    // This function will be called when the audio device is started, or when
    // its settings (i.e. sample rate, block size, etc) are changed.

    // You can use this function to initialise any resources you might need,
    // but be careful - it will be called on the audio thread, not the GUI thread.

    // For more details, see the help for AudioProcessor::prepareToPlay()
}

void MainComponent::getNextAudioBlock(const juce::AudioSourceChannelInfo& bufferToFill)
{ // I think this is wrong, I only get audio out of the left ear, likely linking mono to each input of the interface
    auto* leftChannel = bufferToFill.buffer->getWritePointer(0, bufferToFill.startSample);
    auto* rightChannel = bufferToFill.buffer->getWritePointer(1, bufferToFill.startSample);

    for (int i = 0; i < bufferToFill.numSamples; ++i)
    {
        leftChannel[i] *= currentGain;
        rightChannel[i] *= currentGain;

        // Store sample for oscilloscope
        scopeData[scopeIndex] = leftChannel[i];
        scopeIndex = (scopeIndex + 1) % scopeSize;
    }
}

void MainComponent::releaseResources()
{
    // This will be called when the audio device stops, or when it is being
    // restarted due to a setting change.

    // For more details, see the help for AudioProcessor::releaseResources()
}

//==============================================================================
void MainComponent::paint(juce::Graphics& g)
{
    auto backgroundImage = juce::ImageCache::getFromMemory(BinaryData::background_jpg, BinaryData::background_jpgSize);
    g.drawImageAt(backgroundImage, 0, 0);

    // Draw oscilloscope in top right
    int scopeWidth = 250;
    int scopeHeight = 150;
    int scopeX = getWidth() - scopeWidth - 10;
    int scopeY = 10;

    // Black background for scope
    g.setColour(juce::Colours::black);
    g.drawRect(scopeX, scopeY, scopeWidth, scopeHeight);
    g.fillRect(scopeX, scopeY, scopeWidth, scopeHeight);

    // Draw waveform
    g.setColour(juce::Colours::lime);
    float centerY = scopeY + scopeHeight / 2.0f;

    for (int i = 0; i < scopeSize - 1; ++i)
    {
        float x1 = scopeX + (i / (float)scopeSize) * scopeWidth;
        float y1 = centerY - scopeData[i] * scopeHeight / 2.0f;

        float x2 = scopeX + ((i + 1) / (float)scopeSize) * scopeWidth;
        float y2 = centerY - scopeData[i + 1] * scopeHeight / 2.0f;

        g.drawLine(x1, y1, x2, y2, 1.0f);
    }
}

void MainComponent::resized()
{
    gainSlider.setBounds(getWidth() / 2 - 50, getHeight() / 2 - 80, 100, 120);
}