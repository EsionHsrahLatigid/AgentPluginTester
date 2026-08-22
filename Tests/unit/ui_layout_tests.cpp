#include "../../Source/ui/AgentPluginHostUI.h"

#include <juce_gui_basics/juce_gui_basics.h>

#include <array>
#include <vector>

namespace agentpluginhost::ui::tests
{
class HostUiLayoutTests final : public juce::UnitTest
{
public:
    HostUiLayoutTests() : juce::UnitTest ("HostUiLayout", "ui") {}

    void runTest() override
    {
        beginTest ("large test-console defaults remain explicit");
        expectEquals (HostMainComponent::defaultWidth, 1080);
        expectEquals (HostMainComponent::defaultHeight, 720);
        expectGreaterOrEqual (HostMainComponent::minimumWidth, 900);
        expectGreaterOrEqual (HostMainComponent::minimumHeight, 600);

        beginTest ("computer keyboard maps C4 through E5 like a DAW piano row");
        constexpr std::array<int, HostMainComponent::computerMidiKeyCount> computerKeys {
            'a', 'w', 's', 'e', 'd', 'f', 't', 'g', 'y', 'h', 'u', 'j', 'k', 'o', 'l', 'p', ';'
        };
        for (std::size_t index = 0; index < computerKeys.size(); ++index)
            expectEquals (HostMainComponent::midiNoteForComputerKey (computerKeys[index]),
                          HostMainComponent::computerMidiFirstNote + static_cast<int> (index));
        expectEquals (HostMainComponent::midiNoteForComputerKey ('A'), HostMainComponent::computerMidiFirstNote);
        expectEquals (HostMainComponent::midiNoteForComputerKey ('z'), -1);

        beginTest ("computer key repeats do not retrigger held MIDI notes");
        HostMainComponent keyboardComponent;
        std::vector<int> noteOns;
        HostUiActions keyboardActions;
        keyboardActions.noteOn = [&noteOns] (int note, float) { noteOns.push_back (note); };
        keyboardComponent.setActions (std::move (keyboardActions));
        expect (keyboardComponent.keyPressed ({ 'a', juce::ModifierKeys::noModifiers, 'a' }));
        expect (keyboardComponent.keyPressed ({ 'a', juce::ModifierKeys::noModifiers, 'a' }));
        expect (keyboardComponent.keyPressed ({ ';', juce::ModifierKeys::noModifiers, ';' }));
        expect (! keyboardComponent.keyPressed ({ 'z', juce::ModifierKeys::noModifiers, 'z' }));
        expectEquals (static_cast<int> (noteOns.size()), 2);
        if (noteOns.size() == 2)
        {
            expectEquals (noteOns[0], 60);
            expectEquals (noteOns[1], 76);
        }

        beginTest ("plugin test controls remain visible and clickable at minimum size");
        HostMainComponent component;
        component.setBounds (0, 0, HostMainComponent::minimumWidth, HostMainComponent::minimumHeight);

        HostUiActions actions;
        actions.toggleBypass = [] (int) {};
        actions.showNativeEditor = [] (int) {};
        actions.showGenericEditor = [] (int) {};
        actions.movePlugin = [] (int, int) {};
        component.setActions (std::move (actions));

        HostUiState state;
        for (int index = 0; index < 8; ++index)
        {
            PluginSlotState plugin;
            plugin.index = index;
            plugin.name = "Test Plugin " + juce::String (index);
            plugin.vendor = "EsionHsrahLatigid";
            plugin.version = "1.0";
            state.plugins.push_back (std::move (plugin));
        }
        component.setState (std::move (state));

        for (int row = 0; row < 8; ++row)
        {
            for (const auto& suffix : { "bypass", "editor.native", "editor.generic", "move.up", "move.down" })
            {
                const auto id = "plugin." + juce::String (row) + "." + suffix;
                auto* child = component.findChildWithID (id);
                expect (child != nullptr, "Missing automation target " + id);
                if (child == nullptr) continue;
                expect (child->isVisible(), "Hidden automation target " + id);
                expectGreaterOrEqual (child->getWidth(), 32, "Control too narrow: " + id);
                expectGreaterOrEqual (child->getHeight(), 28, "Control too short: " + id);
                expect (component.getLocalBounds().contains (child->getBounds()), "Control outside host: " + id);
            }
        }

        beginTest ("native and generic editor actions use discoverable labels");
        auto* native = dynamic_cast<juce::Button*> (component.findChildWithID ("plugin.0.editor.native"));
        auto* generic = dynamic_cast<juce::Button*> (component.findChildWithID ("plugin.0.editor.generic"));
        expect (native != nullptr && native->getButtonText().containsIgnoreCase ("GUI"));
        expect (generic != nullptr && generic->getButtonText().containsIgnoreCase ("PARAM"));

        beginTest ("drag and drop forwards only unique supported plug-in paths");
        juce::StringArray receivedPaths;
        HostUiActions dropActions;
        dropActions.addPlugins = [&receivedPaths] (const juce::StringArray& paths) { receivedPaths = paths; };
        component.setActions (std::move (dropActions));

        const juce::StringArray offeredPaths {
            "/tmp/First.vst3",
            "/tmp/readme.txt",
            "/tmp/First.vst3",
            "/tmp/Second.VST3",
           #if JUCE_MAC
            "/tmp/Third.component"
           #endif
        };
        expect (component.isInterestedInFileDrag (offeredPaths));
        expect (! component.isInterestedInFileDrag ({ "/tmp/readme.txt" }));
        component.filesDropped (offeredPaths, 10, 10);
       #if JUCE_MAC
        expectEquals (receivedPaths.size(), 3);
        expect (receivedPaths[2].endsWithIgnoreCase ("Third.component"));
       #else
        expectEquals (receivedPaths.size(), 2);
       #endif
        expect (receivedPaths[0].endsWithIgnoreCase ("First.vst3"));
        expect (receivedPaths[1].endsWithIgnoreCase ("Second.VST3"));

        beginTest ("plugin menu command remains stable for automation");
        expectEquals (HostMainWindow::addVst3MenuItemId, 1);
        expectEquals (HostMainWindow::addAudioUnitMenuItemId, 2);
    }
};

static HostUiLayoutTests hostUiLayoutTests;
} // namespace agentpluginhost::ui::tests
