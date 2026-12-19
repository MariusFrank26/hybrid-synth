#pragma once
#include <juce_graphics/juce_graphics.h>
#include "MotifList.h"

// Rodeo backdrop: the tattoo-flash motifs of the Higgsfield sheet (snake, longhorn skull, sheriff star, hat, boots, saloon doors, revolvers, whiskey,
// ace, eagles, dagger, horseshoe, cactus, butterflies, flaming heart, flourishes, stars), cut out of the sheet and drawn as faint white ink behind the controls.
namespace art
{
// rendered once per size and colour (43 scaled bitmaps are too much work for every repaint)
inline void drawBackdrop(juce::Graphics& g, float s, float W, float H, juce::Colour col)
{
    const int pw = juce::jmax(1, juce::roundToInt(W * s)), ph = juce::jmax(1, juce::roundToInt(H * s));
    static juce::Image& cache = *new juce::Image(); static juce::uint32 key = 0; static int cw = 0, ch = 0;
    if (! cache.isValid() || cw != pw || ch != ph || key != col.getARGB())
    {
        static std::vector<juce::Image>& imgs = *new std::vector<juce::Image>();
        if (imgs.empty()) for (auto& m : kMotifs) imgs.push_back(juce::ImageFileFormat::loadFrom(m.data, (size_t) m.size));
        cache = juce::Image(juce::Image::ARGB, pw, ph, true); cw = pw; ch = ph; key = col.getARGB();
        juce::Graphics c(cache);
        c.setImageResamplingQuality(juce::Graphics::highResamplingQuality);
        c.setOpacity(col.getFloatAlpha());
        for (size_t i = 0; i < imgs.size(); ++i)
        {
            const auto& im = imgs[i]; const auto& m = kMotifs[i];
            if (! im.isValid()) continue;
            const float k = m.sz * s / (float) juce::jmax(im.getWidth(), im.getHeight());
            c.drawImageTransformed(im, juce::AffineTransform::translation(-im.getWidth() * 0.5f, -im.getHeight() * 0.5f).scaled(k)
                                           .rotated(m.deg * juce::MathConstants<float>::pi / 180.f).translated(m.fx * W * s, m.fy * H * s));
        }
    }
    g.drawImageAt(cache, 0, 0);
}
} // namespace art
