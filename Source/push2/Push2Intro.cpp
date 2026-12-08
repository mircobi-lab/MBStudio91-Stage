#include "Push2Intro.h"
#include "Push2Protocol.h"

#include <cmath>

namespace push2intro
{
juce::Image render (double t, const juce::Image& logo, juce::Typeface::Ptr face, bool reduceMotion)
{
    juce::Image img (juce::Image::RGB, push2::displayWidth, push2::displayHeight, true);
    juce::Graphics g (img);
    g.fillAll (juce::Colours::black);
    const float cx = push2::displayWidth * 0.5f, cy = push2::displayHeight * 0.45f;

    // esplosione di triangoli che zoomano uscendo dal display (sempre uguale: seme fisso)
    juce::Random rnd (91);
    const juce::Colour blues[] = { juce::Colours::white, juce::Colour (0xff3d8bff), juce::Colour (110, 210, 255), juce::Colour (0, 90, 230) };
    for (int i = 0; i < 70; ++i)
    {
        const float ang = rnd.nextFloat() * juce::MathConstants<float>::twoPi;
        const float speed = 260.f + rnd.nextFloat() * 520.f;
        const float spin = (rnd.nextFloat() - 0.5f) * 9.f;
        const float size0 = 3.f + rnd.nextFloat() * 6.f;
        const float delay = rnd.nextFloat() * 0.45f;
        const float tau = (float) t - delay;
        if (tau < 0) continue;
        const float r = speed * tau * (0.6f + tau);
        const float size = size0 * (1.f + tau * 9.f);
        const float x = cx + std::cos (ang) * r * 1.6f, y = cy + std::sin (ang) * r * 0.55f;
        if (x < -size * 2 || x > push2::displayWidth + size * 2 || y < -size * 2 || y > push2::displayHeight + size * 2) continue;
        juce::Path tri;
        tri.addTriangle (0, -size, size * 0.87f, size * 0.5f, -size * 0.87f, size * 0.5f);
        tri.applyTransform (juce::AffineTransform::rotation (ang + spin * tau).translated (x, y));
        g.setColour (blues[i % 4].withAlpha (juce::jlimit (0.f, 1.f, 1.2f - tau * 0.6f)));
        if (i % 3 == 0) g.strokePath (tri, juce::PathStrokeType (1.5f + tau * 2.f));
        else g.fillPath (tri);
    }

    // il logo entra rimpicciolendo fino alla sua misura e resta
    if (logo.isValid())
    {
        const float a = (float) juce::jlimit (0.0, 1.0, (t - 0.35) / 0.9);
        const float ease = 1.f - (1.f - a) * (1.f - a);
        const float w = 560.f * (1.35f - 0.35f * ease), h = w * (float) logo.getHeight() / (float) logo.getWidth();
        g.setOpacity (ease);
        g.setImageResamplingQuality (juce::Graphics::highResamplingQuality);
        g.drawImage (logo, juce::Rectangle<float> (cx - w * 0.5f, 66.f - h * 0.5f, w, h));
        g.setOpacity (1.f);
    }

    // poi l'invito, che lampeggia piano (fermo con "Riduci movimento")
    if (t > 1.8)
    {
        const float blink = reduceMotion ? 1.f : (float) (0.55 + 0.45 * std::sin ((t - 1.8) * 4.0));
        g.setColour (juce::Colours::white.withAlpha (juce::jlimit (0.f, 1.f, blink * (float) juce::jmin (1.0, (t - 1.8) / 0.4))));
        g.setFont (juce::Font (juce::FontOptions().withTypeface (face).withHeight (24.f)));
        g.drawText ("PREMI UN PAD PER CONTINUARE", 0, 128, push2::displayWidth, 28, juce::Justification::centred, false);
    }
    return img;
}

int padShade (int note, double t)
{
    const int i = note - 36, row = i / 8, col = i % 8;
    const double dist = std::hypot (col - 3.5, row - 3.5);
    const double v = 0.5 + 0.5 * std::sin (t * 3.2 - dist * 1.1);
    return juce::jlimit (0, numShades - 1, (int) std::lround (v * (numShades - 1)));
}

std::vector<std::vector<std::uint8_t>> paletteMessages()
{
    // blu notte -> blu MBStudio -> azzurro -> ghiaccio
    const juce::Colour stops[] = { juce::Colour (0, 8, 48), juce::Colour (0, 60, 200), juce::Colour (40, 140, 255),
                                   juce::Colour (110, 210, 255), juce::Colour (200, 245, 255) };
    std::vector<std::vector<std::uint8_t>> out;
    for (int i = 0; i < numShades; ++i)
    {
        const float x = (float) i / (numShades - 1) * 4.f;
        const int k = juce::jmin (3, (int) x);
        const auto c = stops[k].interpolatedWith (stops[k + 1], x - (float) k);
        out.push_back (push2::setPaletteEntry (firstPaletteIndex + i, c.getRed(), c.getGreen(), c.getBlue(), 0));
    }
    out.push_back (push2::reapplyPalette());
    return out;
}

std::vector<std::vector<std::uint8_t>> readPaletteMessages()
{
    std::vector<std::vector<std::uint8_t>> out;
    for (int i = 0; i < numShades; ++i)
        out.push_back ({ 0xF0, 0x00, 0x21, 0x1D, 0x01, 0x01, 0x04, (std::uint8_t) (firstPaletteIndex + i), 0xF7 });
    return out;
}
} // namespace push2intro
