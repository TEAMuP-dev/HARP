/**
 * @file MainComponent.h
 * @brief Top-level component containing all HARP GUI elements and state.
 * @author TEAMuP
 */

#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

#include "ModelTab.h"
#include "ModelTabContainer.h"

#include "clients/Client.h"

#include "widgets/MediaClipboardWidget.h"
#include "widgets/StatusAreaWidget.h"

#include "windows/tutorial/TutorialWindow.h"

#include "windows/AboutWindow.h"
#include "windows/settings/SettingsWindow.h"

#include "utils/Interface.h"
#include "utils/Logging.h"
#include "utils/Settings.h"

using namespace juce;

class MainComponent : public Component,
                      public MenuBarModel,
                      public ApplicationCommandTarget,
                      public DragAndDropContainer,
                      private ChangeListener,
                      private TutorialHost
{
public:
    MainComponent();
    ~MainComponent() override;

    /* File Menu */

    StringArray getMenuBarNames() override;

    std::unique_ptr<PopupMenu> getMacExtraMenu();

    PopupMenu getMenuForIndex([[maybe_unused]] int menuIndex, const String& menuName) override;

    void menuItemSelected(int menuItemID, int topLevelMenuIndex) override;

    /* Application */

    ApplicationCommandTarget* getNextCommandTarget() override { return nullptr; }

    void getAllCommands(Array<CommandID>& commands) override;

    void getCommandInfo(CommandID commandID, ApplicationCommandInfo& result) override;

    bool perform(const InvocationInfo& info) override;

    /* Callbacks */

    // File
    void importNewFile(File mediaFile, bool fromDAW = false);
    // Opens on a provider's API key when a failure points at one
    void openSettingsWindow(std::optional<Provider> focusProvider = {});

    // View
    void viewStatusAreaCallback();
    void viewMediaClipboardCallback();
    void saveClipboardLayout();
    void viewPreviewPaneCallback();
    void restoreViewDefaults();

    // Help
    void openAboutWindow();
    void openTutorial();

    /* Component */

    void paint(Graphics& g) override;
    void resized() override;

    void updateWindowConstraints();
    // Grows or shrinks the window by the size of a panel that was just shown or hidden
    void resizeWindowForPanel(int deltaWidth, int deltaHeight);
    int getRequiredMainPanelWidth() const { return requiredMainPanelWidth; }
    int getVisibleClipboardWidth();

private:
    /* File Menu */

    void initializeMenuBar();
    void deinitializeMenuBar();

    std::unique_ptr<MenuBarComponent> menuBar;
    std::unique_ptr<PopupMenu> macExtraMenu;

    /* Application */

    ApplicationCommandManager commandManager;

    // Required for component tooltips to be displayed
    TooltipWindow tooltipWindow { this, 700 };

    /* Callbacks */

    // Miscellaneous
    void changeListenerCallback(ChangeBroadcaster* source) override;

    /* Tutorial */

    Component& getTutorialArea() override { return *this; }
    ModelTabContainer& getModelTabs() override { return modelTabs; }
    void showPanel(Panel panel) override;

    /* Interface */

    const int statusAreaHeight = 100;
    // Width chosen for the media clipboard by dragging its edge, which the settings keep
    int clipboardWidth = 0;

    // Minimum size to ensure all controls remain visible and functional:
    // - Tutorial window is 500x420, needs padding
    // - Dropdown labels need adequate width
    // - Control Area needs space for sliders/toggles/textboxes
    const int minimumWindowWidth = 700;
    const int minimumWindowHeight = 500;
    const int minimumMainPanelWidth = 320;
    const int minimumMainPanelHorPadding = 32;
    const int minimumMainPanelVertPadding = 32;

    int requiredWindowWidth;
    int requiredWindowHeight;

    // Width the main panel needs for the current tab's controls, plus padding
    int measureRequiredMainPanelWidth();
    int requiredMainPanelWidth = minimumMainPanelWidth;

    bool showStatusArea;
    bool showMediaClipboard;

    // Home tab plus one tab per opened model, each of which scrolls on its own
    ModelTabContainer modelTabs;

    StatusAreaWidget statusAreaWidget;
    DragOverlayComponent dragOverlay;
    MediaClipboardWidget mediaClipboardWidget { &dragOverlay };

    std::unique_ptr<TutorialWindow> tutorialWindow;

    SharedResourcePointer<StatusMessage> statusMessage;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(MainComponent)
};
