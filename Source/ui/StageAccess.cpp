#include "StageAccess.h"

namespace stage
{
namespace
{
    // Ridisegna il controllo che prende o perde il fuoco, cosi' l'anello compare e sparisce subito.
    struct FocusRepainter : juce::DeletedAtShutdown, juce::FocusChangeListener
    {
        FocusRepainter()  { juce::Desktop::getInstance().addFocusChangeListener (this); }
        ~FocusRepainter() override { juce::Desktop::getInstance().removeFocusChangeListener (this); clearSingletonInstance(); }

        void globalFocusChanged (juce::Component* now) override
        {
            if (auto* before = last.getComponent()) before->repaint();
            if (now != nullptr) now->repaint();
            last = now;
        }
        juce::Component::SafePointer<juce::Component> last;
        JUCE_DECLARE_SINGLETON_INLINE (FocusRepainter, false)
    };

    void setTitleIfEmpty (juce::Component& c, const juce::String& text)
    {
        if (c.getTitle().isEmpty() && text.trim().isNotEmpty())
            c.setTitle (text.trim());
    }
}

void paintFocusRing (juce::Graphics& g, juce::Rectangle<float> r, float radius)
{
    const juce::Colour ledBlue { 0xff3d8bff };
    g.setColour (ledBlue.withAlpha (0.35f)); g.drawRoundedRectangle (r.reduced (0.5f), radius + 1.0f, 3.0f);
    g.setColour (ledBlue);                   g.drawRoundedRectangle (r.reduced (1.0f), radius, 2.0f);
}

bool showsFocus (const juce::Component& c) { return c.hasKeyboardFocus (false) && c.isShowing(); }

void makeAccessible (juce::Component& root)
{
    FocusRepainter::getInstance();

    std::function<void (juce::Component&)> visit = [&] (juce::Component& c)
    {
        if (auto* s = dynamic_cast<juce::Slider*> (&c))
        {
            s->setWantsKeyboardFocus (true);
            s->setMouseClickGrabsKeyboardFocus (false);
            setTitleIfEmpty (*s, s->getName());
        }
        else if (auto* b = dynamic_cast<juce::Button*> (&c))
        {
            // i pulsanti dentro i cursori a +/- restano fuori dal Tab: le frecce bastano
            if (dynamic_cast<juce::Slider*> (c.getParentComponent()) == nullptr)
            {
                b->setMouseClickGrabsKeyboardFocus (false);
                setTitleIfEmpty (*b, b->getButtonText());
                setTitleIfEmpty (*b, b->getTooltip());
            }
        }

        for (auto* child : c.getChildren())
            visit (*child);
    };
    visit (root);
}

#if ! JUCE_MAC
void installMacMenu (std::function<void()>, const juce::String&) {}
void removeMacMenu() {}
#endif
}

namespace stage
{
// Maiuscole che funzionano anche con le lettere accentate: towupper della libreria C, che JUCE usa per
// toUpperCase, con la lingua "C" lascia minuscole à è é ì ò ù. I font del kit hanno tutte le maiuscole
// accentate (À È É Ì Ò Ù), quindi si scrive VELOCITÀ e non VELOCITà o VELOCITA'.
juce::String upper (const juce::String& s)
{
    juce::String out;
    out.preallocateBytes (s.getNumBytesAsUTF8() + 4);
    for (auto p = s.getCharPointer(); ! p.isEmpty();)
    {
        const auto c = p.getAndAdvance();
        auto u = juce::CharacterFunctions::toUpperCase (c);
        if (u == c)
        {
            if (c >= 0xe0 && c <= 0xfe && c != 0xf7) u = c - 0x20;   // à..þ -> À..Þ (Latin-1)
            else if (c == 0xff)                       u = 0x178;      // ÿ -> Ÿ
        }
        out << juce::String::charToString (u);
    }
    return out;
}
}
