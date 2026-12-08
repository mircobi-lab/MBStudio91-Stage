#pragma once

// Animazione d'avvio sul Push 2, la stessa di Sample Forge: triangoli bianchi e azzurri
// che esplodono e zoomano fuori dal display, il logo MBStudio91 che resta,
// "PREMI UN PAD PER CONTINUARE"; sui pad un'onda in 16 sfumature di blu.

#include <juce_graphics/juce_graphics.h>
#include <cstdint>
#include <vector>

namespace push2intro
{
// Voci della tavolozza usate per i blu (Stage usa 1-6 per i suoi colori)
constexpr int firstPaletteIndex = 20;
constexpr int numShades = 16;

// Immagine 960x160 al tempo t (secondi dall'inizio). logo: bianco su trasparente.
juce::Image render (double t, const juce::Image& logo, juce::Typeface::Ptr face, bool reduceMotion);

// Sfumatura 0..15 del pad (nota 36..99) al tempo t: un'onda che parte dal centro
int padShade (int note, double t);

// Messaggi SysEx completi (F0 ... F7): scrivono le 16 sfumature e riapplicano la tavolozza
std::vector<std::vector<std::uint8_t>> paletteMessages();
// Richieste "Get LED Color Palette Entry" per le stesse voci, da rimettere all'uscita
std::vector<std::vector<std::uint8_t>> readPaletteMessages();
} // namespace push2intro
