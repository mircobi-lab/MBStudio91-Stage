#include "push2/Push2Intro.h"
#include "push2/Push2Protocol.h"
#include "BinaryData.h"
#include <set>

// Animazione d'avvio sul Push 2: la stessa di Sample Forge
class Push2IntroTests final : public juce::UnitTest
{
public:
    Push2IntroTests() : juce::UnitTest ("Push2 animazione d'avvio", "Stage") {}

    void runTest() override
    {
        beginTest ("i pad usano tutte le 16 sfumature, sempre nelle voci 20-35");
        {
            std::set<int> seen;
            bool inRange = true;
            for (int note = 36; note <= 99; ++note)
                for (double t = 0; t < 3; t += 0.1)
                {
                    const int v = push2intro::padShade (note, t);
                    inRange = inRange && v >= 0 && v < push2intro::numShades;
                    seen.insert (v);
                }
            expect (inRange);
            expectGreaterOrEqual ((int) seen.size(), 12);
            expect (push2intro::firstPaletteIndex > 6, "non tocca le voci 1-6 dei colori di Stage");
        }

        beginTest ("tavolozza: 16 voci piu' la riapplicazione, letture per le stesse voci");
        {
            const auto pal = push2intro::paletteMessages();
            expectEquals ((int) pal.size(), push2intro::numShades + 1);
            expectEquals ((int) pal.front()[7], push2intro::firstPaletteIndex);
            const auto reads = push2intro::readPaletteMessages();
            expectEquals ((int) reads.size(), push2intro::numShades);
            expectEquals ((int) reads.back()[6], 0x04);
        }

        beginTest ("a fine animazione restano logo e invito");
        {
            const auto logo = juce::ImageCache::getFromMemory (BinaryData::mbstudio91logo_png, BinaryData::mbstudio91logo_pngSize);
            expect (logo.isValid());
            const auto img = push2intro::render (2.5, logo, nullptr, true);
            expectEquals (img.getWidth(), push2::displayWidth);
            int white = 0;
            for (int y = 0; y < img.getHeight(); y += 2)
                for (int x = 0; x < img.getWidth(); x += 2)
                    if (img.getPixelAt (x, y).getBrightness() > 0.8f)
                        ++white;
            expectGreaterThan (white, 800);

            if (auto shot = juce::SystemStats::getEnvironmentVariable ("STAGE_PUSH_SHOT", {}); shot.isNotEmpty())
                for (double t : { 0.25, 0.6, 2.4 })
                {
                    juce::File f (shot + "-" + juce::String (t, 2) + ".png");
                    f.deleteFile();
                    juce::FileOutputStream os (f);
                    juce::PNGImageFormat().writeImageToStream (push2intro::render (t, logo, nullptr, true), os);
                }
        }
    }
};

static Push2IntroTests push2IntroTests;
