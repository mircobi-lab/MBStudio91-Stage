#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

// Regole Apple (HIG) per Stage, prese dal kit MBStudioUI dei plugin finche' Stage non passa al kit (Fase 4).
namespace stage
{
// Manopole e cursori raggiungibili col Tab (le frecce cambiano il valore); il clic del mouse non sposta
// il fuoco, cosi' l'anello LED blu lo vede solo chi usa la tastiera. Ai controlli senza nome per
// VoiceOver da' il testo del pulsante o il tooltip.
void makeAccessible (juce::Component& root);
// Maiuscole giuste anche per le lettere accentate (usare al posto di String::toUpperCase).
juce::String upper (const juce::String&);

// Anello di fuoco da tastiera: bordo LED blu da 2 px dentro r.
void paintFocusRing (juce::Graphics&, juce::Rectangle<float> r, float radius);
bool showsFocus (const juce::Component&);

// Barra dei menu del Mac nell'ordine Apple: MBStudio91 Stage (About, Settings... con Cmd+virgola),
// Window (Minimize Cmd+M, Zoom), Help. Altrove non fa nulla.
void installMacMenu (std::function<void()> openSettings, const juce::String& helpUrl);
void removeMacMenu();
}
