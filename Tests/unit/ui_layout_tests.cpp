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
        expectEquals (HostMainComponent::minimumWidth, HostMainComponent::defaultWidth);
        expectEquals (HostMainComponent::minimumHeight, 640);
        expectGreaterOrEqual (
            HostMainComponent::pluginMetadataLaneWidthForComponentWidth (HostMainComponent::minimumWidth),
            HostMainComponent::minimumPluginMetadataLaneWidth);

        beginTest ("computer keyboard maps C4 through E5 like a DAW piano row");
        constexpr std::array<int, HostMainComponent::computerMidiKeyCount> computerKeys {
            'a', 'w', 's', 'e', 'd', 'f', 't', 'g', 'y', 'h', 'u', 'j', 'k', 'o', 'l', 'p', ';'
        };
        for (std::size_t index = 0; index < computerKeys.size(); ++index)
            expectEquals (HostMainComponent::midiNoteForComputerKey (computerKeys[index]),
                          HostMainComponent::computerMidiFirstNote + static_cast<int> (index));
        expectEquals (HostMainComponent::midiNoteForComputerKey ('A'), HostMainComponent::computerMidiFirstNote);
        expectEquals (HostMainComponent::midiNoteForComputerKey ('z'), -1);
        expectEquals (HostMainComponent::midiNoteForComputerKey ('a', -1), 48);
        expectEquals (HostMainComponent::midiNoteForComputerKey (';', 1), 88);
        expectEquals (HostMainComponent::midiNoteForComputerKey ('a', -99), 12);
        expectEquals (HostMainComponent::midiNoteForComputerKey (';', 99), 124);

        beginTest ("computer MIDI enable and octave changes release held notes safely");
        HostMainComponent keyboardComponent;
        std::vector<int> noteOns;
        std::vector<int> noteOffs;
        HostUiActions keyboardActions;
        keyboardActions.noteOn = [&noteOns] (int note, float) { noteOns.push_back (note); };
        keyboardActions.noteOff = [&noteOffs] (int note, float) { noteOffs.push_back (note); };
        keyboardComponent.setActions (std::move (keyboardActions));
        expect (keyboardComponent.isMidiKeyboardEnabled());
        expectEquals (keyboardComponent.getMidiKeyboardOctaveOffset(), 0);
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
        keyboardComponent.setMidiKeyboardEnabled (false);
        expect (! keyboardComponent.isMidiKeyboardEnabled());
        expectEquals (static_cast<int> (noteOffs.size()), 2);
        if (noteOffs.size() == 2)
        {
            expectEquals (noteOffs[0], 60);
            expectEquals (noteOffs[1], 76);
        }
        expect (! keyboardComponent.keyPressed ({ 'a', juce::ModifierKeys::noModifiers, 'a' }));
        expectEquals (static_cast<int> (noteOns.size()), 2);

        keyboardComponent.setMidiKeyboardEnabled (true);
        keyboardComponent.setMidiKeyboardOctaveOffset (1);
        expectEquals (keyboardComponent.getMidiKeyboardOctaveOffset(), 1);
        expect (keyboardComponent.keyPressed ({ 'a', juce::ModifierKeys::noModifiers, 'a' }));
        expectEquals (noteOns.back(), 72);
        keyboardComponent.setMidiKeyboardOctaveOffset (-1);
        expectEquals (noteOffs.back(), 72);
        expectEquals (keyboardComponent.getMidiKeyboardOctaveOffset(), -1);
        expect (keyboardComponent.keyPressed ({ 'a', juce::ModifierKeys::noModifiers, 'a' }));
        expectEquals (noteOns.back(), 48);
        keyboardComponent.setMidiKeyboardOctaveOffset (99);
        expectEquals (noteOffs.back(), 48);
        expectEquals (keyboardComponent.getMidiKeyboardOctaveOffset(), HostMainComponent::maximumMidiOctaveOffset);
        keyboardComponent.setMidiKeyboardOctaveOffset (-99);
        expectEquals (keyboardComponent.getMidiKeyboardOctaveOffset(), HostMainComponent::minimumMidiOctaveOffset);

        beginTest ("pointer and computer keys share note ownership without duplicate MIDI events");
        HostMainComponent pointerComponent;
        pointerComponent.setBounds (0, 0, HostMainComponent::minimumWidth, HostMainComponent::minimumHeight);
        std::vector<int> pointerNoteOns;
        std::vector<int> pointerNoteOffs;
        HostUiActions pointerActions;
        pointerActions.noteOn = [&pointerNoteOns] (int note, float) { pointerNoteOns.push_back (note); };
        pointerActions.noteOff = [&pointerNoteOffs] (int note, float) { pointerNoteOffs.push_back (note); };
        pointerComponent.setActions (std::move (pointerActions));

        const auto pointerEventForKey = [&pointerComponent] (int keyIndex)
        {
            const juce::Point<float> position { 43.0f + 50.0f * static_cast<float> (keyIndex), 574.0f };
            const auto eventTime = juce::Time::getCurrentTime();
            return juce::MouseEvent (juce::Desktop::getInstance().getMainMouseSource(), position,
                                     juce::ModifierKeys::leftButtonModifier, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f,
                                     &pointerComponent, &pointerComponent, eventTime, position, eventTime, 1, false);
        };

        expect (pointerComponent.keyPressed ({ 'a', juce::ModifierKeys::noModifiers, 'a' }));
        pointerComponent.mouseDown (pointerEventForKey (0));
        pointerComponent.mouseUp (pointerEventForKey (0));
        expectEquals (static_cast<int> (pointerNoteOns.size()), 1);
        expectEquals (static_cast<int> (pointerNoteOffs.size()), 0);
        pointerComponent.setMidiKeyboardEnabled (false);
        expectEquals (static_cast<int> (pointerNoteOffs.size()), 1);
        if (pointerNoteOffs.size() == 1)
            expectEquals (pointerNoteOffs[0], 60);

        pointerComponent.setMidiKeyboardEnabled (true);
        pointerComponent.mouseDown (pointerEventForKey (0));
        pointerComponent.mouseDown (pointerEventForKey (1));
        expectEquals (static_cast<int> (pointerNoteOns.size()), 3);
        expectEquals (static_cast<int> (pointerNoteOffs.size()), 2);
        if (pointerNoteOns.size() == 3 && pointerNoteOffs.size() == 2)
        {
            expectEquals (pointerNoteOns[1], 60);
            expectEquals (pointerNoteOffs[1], 60);
            expectEquals (pointerNoteOns[2], 61);
        }
        pointerComponent.setMidiKeyboardEnabled (false);
        expectEquals (static_cast<int> (pointerNoteOffs.size()), 3);
        if (pointerNoteOffs.size() == 3)
            expectEquals (pointerNoteOffs[2], 61);

        beginTest ("plugin test controls remain visible and clickable at minimum size");
        HostMainComponent component;
        component.setBounds (0, 0, HostMainComponent::minimumWidth, HostMainComponent::minimumHeight);

        HostUiActions actions;
        actions.toggleBypass = [] (int) {};
        actions.showNativeEditor = [] (int) {};
        actions.showGenericEditor = [] (int) {};
        actions.removePlugin = [] (int) {};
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

        for (const auto& id : { "midi.keyboard.toggle", "midi.octave.down", "midi.octave.up" })
        {
            auto* child = component.findChildWithID (id);
            expect (child != nullptr, "Missing MIDI automation target " + juce::String (id));
            if (child == nullptr) continue;
            expect (child->isVisible(), "Hidden MIDI automation target " + juce::String (id));
            expectGreaterOrEqual (child->getWidth(), 72, "MIDI control too narrow: " + juce::String (id));
            expectGreaterOrEqual (child->getHeight(), 28, "MIDI control too short: " + juce::String (id));
            expect (component.getLocalBounds().contains (child->getBounds()), "MIDI control outside host: " + juce::String (id));
        }

        for (int row = 0; row < 8; ++row)
        {
            for (const auto& suffix : { "bypass", "editor.native", "editor.generic", "move.up", "move.down", "remove" })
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

        beginTest ("visible remove control dispatches the stable plug-in index");
        int removedIndex = -1;
        HostUiActions removeActions;
        removeActions.removePlugin = [&removedIndex] (int index) { removedIndex = index; };
        component.setActions (std::move (removeActions));
        auto* remove = dynamic_cast<juce::Button*> (component.findChildWithID ("plugin.3.remove"));
        expect (remove != nullptr);
        if (remove != nullptr)
        {
            expect (remove->isVisible());
            expect (remove->isEnabled());
            expect (remove->getButtonText().containsIgnoreCase ("DEL"));
            const auto position = remove->getLocalBounds().getCentre().toFloat();
            const auto eventTime = juce::Time::getCurrentTime();
            juce::MouseEvent downEvent (juce::Desktop::getInstance().getMainMouseSource(), position,
                                        juce::ModifierKeys::leftButtonModifier, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f,
                                        remove, remove, eventTime, position, eventTime, 1, false);
            static_cast<juce::Component*> (remove)->mouseDown (downEvent);
            juce::MouseEvent upEvent (juce::Desktop::getInstance().getMainMouseSource(), position,
                                      juce::ModifierKeys::noModifiers, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f,
                                      remove, remove, eventTime, position, eventTime, 1, false);
            static_cast<juce::Component*> (remove)->mouseUp (upEvent);
            expectEquals (removedIndex, 3);
        }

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
        expectEquals (HostMainWindow::removeAllPluginsMenuItemId, 3);
        expectGreaterOrEqual (HostMainWindow::removePluginMenuItemBase, 1000);
    }
};

static HostUiLayoutTests hostUiLayoutTests;
} // namespace agentpluginhost::ui::tests
