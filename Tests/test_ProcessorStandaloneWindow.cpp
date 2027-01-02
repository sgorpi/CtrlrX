#include "test_ProcessorFixture.h"
#include "StandaloneWrapper/CtrlrStandaloneWindow.h"
#include "CtrlrPanel/CtrlrPanel.h"
#include "CtrlrPanel/CtrlrPanelEditor.h"

#if JUCE_LINUX
#include <cstdlib>

/**
 * The window of the Standalone on Linux: the keypad minus shortcut, and the icon and name by which
 * the desktop shows the program. The window has a processor and a settings folder of its own.
 */
class StandaloneWindow : public ProcessorInstance
{
protected:
    juce::File home = juce::File::getSpecialLocation (juce::File::tempDirectory)
                          .getChildFile ("ctrlrx_window_" + juce::Uuid().toString());
    std::unique_ptr<CtrlrStandaloneWindow> window;

    void SetUp() override
    {
        home.createDirectory();
        setenv ("HOME", home.getFullPathName().toRawUTF8(), 1);
        unsetenv ("XDG_CONFIG_HOME");
        ProcessorInstance::SetUp();
        allowAndRecordDeviceSends();
        window = std::make_unique<CtrlrStandaloneWindow> ("test", juce::Colours::lightgrey);
    }

    void TearDown() override
    {
        window.reset();
        ProcessorInstance::TearDown();
        home.deleteRecursively();
    }

    CtrlrManager &manager() { return dynamic_cast<CtrlrProcessor*> (window->getFilter())->getManager(); }
};

TEST_F(StandaloneWindow, keypad_minus_zooms_out)
{
    manager().addPanel (juce::ValueTree (Ids::panel));
    juce::MessageManager::getInstance()->runDispatchLoopUntil (200);
    ASSERT_NE(manager().getActivePanel(), nullptr);
    auto *editor = manager().getActivePanel()->getEditor();
    ASSERT_NE(editor, nullptr);
    editor->setProperty (Ids::uiPanelZoom, 1.0);

    // What JUCE sends for Ctrl + keypad minus: the code of XK_hyphen
    const juce::KeyPress fromJuce (0xad, juce::ModifierKeys::commandModifier, '-');
    EXPECT_TRUE(window->keyPressed (fromJuce));
    juce::MessageManager::getInstance()->runDispatchLoopUntil (200);
    EXPECT_NEAR((double) editor->getProperty (Ids::uiPanelZoom), 0.9, 1e-6);
}

TEST_F(StandaloneWindow, the_launcher_names_the_windows_class)
{
    EXPECT_EQ(CtrlrStandaloneWindow::getWindowClass(), "CtrlrX");
    const juce::File launcher (juce::File (CTRLRX_REPO_DIR).getChildFile ("Source/Resources/Linux/com.ctrlrx.CtrlrX.desktop.in"));
    EXPECT_TRUE(juce::StringArray::fromLines (launcher.loadFileAsString()).contains ("StartupWMClass=CtrlrX"));
}
#endif
