#include "PluginEditor.h"
#include "BinaryData.h"

static constexpr int kWidth  = 640;
static constexpr int kHeight = 480;

KumoHallEditor::KumoHallEditor (KumoHallProcessor& p)
    : AudioProcessorEditor (p), processor (p)
{
    light = juce::ImageCache::getFromMemory (BinaryData::cloud_light_jpg, BinaryData::cloud_light_jpgSize);
    dark  = juce::ImageCache::getFromMemory (BinaryData::cloud_dark_jpg,  BinaryData::cloud_dark_jpgSize);
    mask  = juce::ImageCache::getFromMemory (BinaryData::cloud_mask_png,  BinaryData::cloud_mask_pngSize);

    darkness = processor.isBypassed() ? 1.0f : 0.0f;
    setOpaque (true);
    setSize (kWidth, kHeight);
    startTimerHz (60);
}

void KumoHallEditor::paint (juce::Graphics& g)
{
    g.setImageResamplingQuality (juce::Graphics::highResamplingQuality);
    const auto area = getLocalBounds().toFloat();

    if (darkness < 1.0f)
        g.drawImage (light, area);
    if (darkness > 0.0f)
    {
        g.setOpacity (darkness);
        g.drawImage (dark, area);
    }
}

bool KumoHallEditor::isOverCloud (juce::Point<int> p) const
{
    if (! mask.isValid() || ! getLocalBounds().contains (p))
        return false;
    const int x = p.x * mask.getWidth()  / getWidth();
    const int y = p.y * mask.getHeight() / getHeight();
    return mask.getPixelAt (x, y).getAlpha() > 127;
}

void KumoHallEditor::mouseMove (const juce::MouseEvent& e)
{
    setMouseCursor (isOverCloud (e.getPosition()) ? juce::MouseCursor::PointingHandCursor
                                                   : juce::MouseCursor::NormalCursor);
}

void KumoHallEditor::mouseDown (const juce::MouseEvent& e)
{
    if (isOverCloud (e.getPosition()))
        processor.toggleBypass();
}

void KumoHallEditor::timerCallback()
{
    // follows the parameter, so host automation / host bypass also updates the picture
    const float target = processor.isBypassed() ? 1.0f : 0.0f;
    if (std::abs (target - darkness) < 0.001f)
    {
        if (std::abs (darkness - target) > 0.0f) { darkness = target; repaint(); }
        return;
    }
    darkness += (target - darkness) * 0.12f; // ~0.4 s ease
    repaint();
}
