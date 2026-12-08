#include "Push2Controller.h"
#include "push2/Push2Protocol.h"
#include "push2/Push2SurfaceScreen.h"
#include "push2/Push2Intro.h"
#include "BinaryData.h"

Push2Controller::Push2Controller (juce::Typeface::Ptr displayFont, bool openDevices)
    : font (std::move (displayFont)),
      logo (juce::ImageCache::getFromMemory (BinaryData::mbstudio91logo_png, BinaryData::mbstudio91logo_pngSize))
{
    if (! openDevices)
        return;

    reconnect();
    devicesChanged = juce::MidiDeviceListConnection::make ([this] { reconnect(); });
    startTimerHz (20);
}

Push2Controller::~Push2Controller()
{
    stopTimer();

    if (output != nullptr)
    {
        send (Push2Mapping::allOffMessages());
        restorePalette();
        send ({ sysexFor (push2::setMidiMode (push2::midiModeLive)) });
    }

    if (input != nullptr)
        input->stop();
}

bool Push2Controller::isConnected() const
{
    return input != nullptr && output != nullptr;
}

void Push2Controller::showState (const SurfaceState& s)
{
    wanted = s;
}

void Push2Controller::send (const std::vector<juce::MidiMessage>& msgs)
{
    if (output == nullptr)
        return;
    for (const auto& m : msgs)
        output->sendMessageNow (m);
}

juce::MidiMessage Push2Controller::sysexFor (const std::vector<std::uint8_t>& b)
{
    return juce::MidiMessage::createSysExMessage (b.data() + 1, (int) b.size() - 2);
}

void Push2Controller::restorePalette()
{
    if (originalPalette.empty())
        return;
    send (originalPalette);
    send ({ juce::MidiMessage::createSysExMessage (push2::reapplyPalette().data() + 1,
                                                   (int) push2::reapplyPalette().size() - 2) });
    originalPalette.clear();
}

std::optional<juce::MidiDeviceInfo> Push2Controller::choosePort (const juce::Array<juce::MidiDeviceInfo>& list,
                                                                 bool preferUserPort)
{
    const char* wanted = preferUserPort ? "User" : "Live";
    std::optional<juce::MidiDeviceInfo> fallback;

    for (const auto& d : list)
    {
        if (! d.name.containsIgnoreCase ("Push 2"))
            continue;
        if (d.name.containsIgnoreCase (wanted))
            return d;
        if (! fallback.has_value())
            fallback = d;
    }
    return fallback;
}

void Push2Controller::setUseUserPort (bool user)
{
    if (useUserPort == user)
        return;
    useUserPort = user;
    reconnect();
}

void Push2Controller::reconnect()
{
    const auto in = choosePort (juce::MidiInput::getAvailableDevices(), useUserPort);
    const auto out = choosePort (juce::MidiOutput::getAvailableDevices(), useUserPort);
    const auto inId = in.has_value() ? in->identifier : juce::String();
    const auto outId = out.has_value() ? out->identifier : juce::String();

    const bool inChanged = input == nullptr || input->getIdentifier() != inId;
    const bool outChanged = output == nullptr || output->getIdentifier() != outId;
    if (! inChanged && ! outChanged)
        return;

    if (output != nullptr)
        restorePalette();
    if (input != nullptr)
        input->stop();
    input = nullptr;
    output = nullptr;

    portName.clear();

    if (inId.isEmpty() || outId.isEmpty())
        return;   // Push non collegato: si riprova al prossimo cambio dei dispositivi

    input = juce::MidiInput::openDevice (inId, this);
    output = juce::MidiOutput::openDevice (outId);

    if (output != nullptr)
    {
        portName = out->name.contains ("User") ? "PORTA USER" : "PORTA LIVE";

        // Senza questo, in Live mode il Push butta via quello che gli mandiamo
        send ({ sysexFor (push2::setMidiMode (useUserPort ? push2::midiModeUser
                                                          : push2::midiModeLive)) });
        // Prima si chiedono le voci di palette che useremo, per poterle rimettere
        // a posto all'uscita, poi si impostano le nostre.
        send (Push2Mapping::readPaletteMessages());
        send (Push2Mapping::paletteMessages());
        startIntro();
    }

    needsFullRefresh = true;
    screenDirty = true;
    if (input != nullptr)
        input->start();
}

void Push2Controller::handleIncomingMidiMessage (juce::MidiInput*, const juce::MidiMessage& m)
{
    // Risposta a "Get LED Color Palette Entry": la conserviamo per rimetterla all'uscita
    if (m.isSysEx())
    {
        const auto* d = m.getSysExData();
        const int n = m.getSysExDataSize();
        // dati senza F0/F7: 00 21 1D 01 01 04 indice + 8 byte di colore = 15 (manuale Ableton)
        if (n >= 15 && d[0] == 0x00 && d[1] == 0x21 && d[2] == 0x1D && d[5] == 0x04)
        {
            std::vector<juce::uint8> entry (d, d + n);
            entry[5] = 0x03;   // stessa voce, comando "Set"
            juce::MessageManager::callAsync ([safe = juce::WeakReference<Push2Controller> (this), entry]
            {
                if (auto* self = safe.get())
                    self->originalPalette.push_back (
                        juce::MidiMessage::createSysExMessage (entry.data(), (int) entry.size()));
            });
        }
        return;
    }

    if (introRunning.load())
    {
        // durante l'animazione un pad qualsiasi la chiude, senza suonare; il resto si ignora
        if (m.isNoteOn() && m.getNoteNumber() >= 36 && m.getNoteNumber() <= 99)
            juce::MessageManager::callAsync ([safe = juce::WeakReference<Push2Controller> (this)]
            {
                if (auto* self = safe.get())
                    self->endIntro();
            });
        return;
    }

    const auto action = Push2Mapping::decode (m);
    if (action.type == SurfaceActionType::none)
        return;

    juce::MessageManager::callAsync ([safe = juce::WeakReference<Push2Controller> (this), action]
    {
        if (auto* self = safe.get())
            self->handleAction (action, juce::Time::getMillisecondCounter());
    });
}

void Push2Controller::handleAction (SurfaceAction a, juce::uint32 nowMs)
{
    switch (a.type)
    {
        case SurfaceActionType::panicDown:
            panicPressed = true;
            panicFired = false;
            panicPressedAt = nowMs;
            return;

        case SurfaceActionType::panicUp:
            panicPressed = false;
            return;

        default:
            if (onAction)
                onAction (a);
    }
}

void Push2Controller::tick (juce::uint32 nowMs)
{
    if (panicPressed && ! panicFired && nowMs - panicPressedAt >= panicHoldMs)
    {
        panicFired = true;
        if (onAction)
            onAction ({ SurfaceActionType::panic, 0 });
    }
}

void Push2Controller::startIntro()
{
    if (juce::SystemStats::getEnvironmentVariable ("STAGE_NO_PUSH_INTRO", {}).isNotEmpty())
        return;
    introRunning = true;
    introStart = juce::Time::getMillisecondCounterHiRes() / 1000.0;
    introPaletteSet = false;
    introSent.fill (-1);
    send (Push2Mapping::allOffMessages());
    std::vector<juce::MidiMessage> reads;
    for (const auto& b : push2intro::readPaletteMessages())
        reads.push_back (sysexFor (b));
    send (reads);
}

void Push2Controller::endIntro()
{
    if (! introRunning.exchange (false))
        return;
    needsFullRefresh = true;
    screenDirty = true;
}

void Push2Controller::tickIntro()
{
    const double t = juce::Time::getMillisecondCounterHiRes() / 1000.0 - introStart;

    // le risposte con i colori di fabbrica arrivano in pochi millisecondi: poi si scrivono i blu
    if (! introPaletteSet && t > 0.4 && output != nullptr)
    {
        std::vector<juce::MidiMessage> pal;
        for (const auto& b : push2intro::paletteMessages())
            pal.push_back (sysexFor (b));
        send (pal);
        introPaletteSet = true;
    }

    std::vector<juce::MidiMessage> pads;
    for (int note = 36; note <= 99; ++note)
    {
        const int v = introPaletteSet ? push2intro::firstPaletteIndex + push2intro::padShade (note, t) : 125;   // 125 = blu di fabbrica
        if (introSent[(size_t) note] == v)
            continue;
        introSent[(size_t) note] = v;
        pads.push_back (juce::MidiMessage::noteOn (1, note, (juce::uint8) v));
    }
    send (pads);

    display.setImage (push2intro::render (t, logo, font, false));
}

void Push2Controller::timerCallback()
{
    tick (juce::Time::getMillisecondCounter());

    if (introRunning.load())
    {
        tickIntro();
        return;
    }

    const bool changed = wanted != shown;

    if (output != nullptr && (needsFullRefresh || changed))
    {
        send (Push2Mapping::ledMessages (wanted, needsFullRefresh ? nullptr : &shown));
        needsFullRefresh = false;
    }

    // Il display va per conto suo: funziona anche se il MIDI non e' collegato
    if (changed || screenDirty)
    {
        display.setImage (renderSurfaceScreen (wanted, font));
        screenDirty = false;
    }

    shown = wanted;
}
