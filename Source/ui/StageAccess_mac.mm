// Parte Mac di StageAccess: barra dei menu nell'ordine delle regole Apple.
#include "StageAccess.h"
#import <AppKit/AppKit.h>

namespace stage
{
namespace
{
    NSWindow* frontWindow()
    {
        if (NSWindow* w = [NSApp keyWindow]) return w;
        return [NSApp mainWindow];
    }

    struct MacMenu : juce::MenuBarModel, juce::ApplicationCommandTarget
    {
        enum Cmd { about = 0x535401, settings, minimise, zoom, help };

        MacMenu (std::function<void()> s, juce::String url) : openSettings (std::move (s)), helpUrl (std::move (url))
        {
            commands.registerAllCommandsForTarget (this);
            commands.setFirstCommandTarget (this);
            setApplicationCommandManagerToWatch (&commands);
            appMenu.addCommandItem (&commands, about);
            appMenu.addSeparator();
            appMenu.addCommandItem (&commands, settings);
            juce::MenuBarModel::setMacMainMenu (this, &appMenu);
        }
        ~MacMenu() override { juce::MenuBarModel::setMacMainMenu (nullptr); }

        juce::StringArray getMenuBarNames() override
        {
            juce::StringArray n { "Window" };
            if (helpUrl.isNotEmpty()) n.add ("Help");
            return n;
        }
        juce::PopupMenu getMenuForIndex (int index, const juce::String&) override
        {
            juce::PopupMenu m;
            if (index == 0) { m.addCommandItem (&commands, minimise); m.addCommandItem (&commands, zoom); }
            else            { m.addCommandItem (&commands, help); }
            return m;
        }
        void menuItemSelected (int, int) override {}

        juce::ApplicationCommandTarget* getNextCommandTarget() override { return nullptr; }
        void getAllCommands (juce::Array<juce::CommandID>& c) override { c.addArray ({ about, settings, minimise, zoom, help }); }
        void getCommandInfo (juce::CommandID id, juce::ApplicationCommandInfo& info) override
        {
            const auto cmd = juce::ModifierKeys::commandModifier;
            switch (id)
            {
                case about:    info.setInfo ("About MBStudio91 Stage", {}, "App", 0); break;
                case settings: info.setInfo (juce::String::fromUTF8 ("Settings\xe2\x80\xa6"), "Audio settings", "App", 0);
                               info.addDefaultKeypress (',', cmd); break;
                case minimise: info.setInfo ("Minimize", {}, "Window", 0); info.addDefaultKeypress ('m', cmd);
                               info.setActive (frontWindow() != nil); break;
                case zoom:     info.setInfo ("Zoom", {}, "Window", 0); info.setActive (frontWindow() != nil); break;
                case help:     info.setInfo ("MBStudio91 Stage Help", {}, "Help", 0); break;
                default: break;
            }
        }
        bool perform (const InvocationInfo& i) override
        {
            switch (i.commandID)
            {
                case about:
                {
                    NSString* credits = [NSString stringWithUTF8String: "MBStudio91 \xe2\x80\x94 Piedmont Electronic Sound"];
                    NSAttributedString* c = [[NSAttributedString alloc] initWithString: credits];
                    [NSApp orderFrontStandardAboutPanelWithOptions: @{ NSAboutPanelOptionCredits: c }];
                   #if ! __has_feature (objc_arc)
                    [c release];
                   #endif
                    return true;
                }
                case settings: if (openSettings) openSettings(); return true;
                case minimise: [frontWindow() performMiniaturize: nil]; return true;
                case zoom:     [frontWindow() performZoom: nil]; return true;
                case help:     juce::URL (helpUrl).launchInDefaultBrowser(); return true;
                default:       return false;
            }
        }

        juce::ApplicationCommandManager commands;
        juce::PopupMenu appMenu;
        std::function<void()> openSettings;
        juce::String helpUrl;
    };

    std::unique_ptr<MacMenu>& current() { static std::unique_ptr<MacMenu> m; return m; }
}

void installMacMenu (std::function<void()> openSettings, const juce::String& helpUrl)
{
    current() = std::make_unique<MacMenu> (std::move (openSettings), helpUrl);
}

void removeMacMenu() { current().reset(); }
}
