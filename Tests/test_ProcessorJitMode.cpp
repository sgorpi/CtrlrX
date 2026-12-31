#include "test_ProcessorLuaFixture.h"

#include "CtrlrInlineUtilitiesGUI.h"
#include "CtrlrPanel/CtrlrPanelEditor.h"

// LuaJIT's compiler and the panel property uiPanelJitMode. A macOS program without the entitlement
// for executable memory can crash when the compiler runs. The tests set the answer of
// CtrlrLuaManager::isJitAllowed(), so every OS runs both cases.
class JitMode : public LuaPanel
{
protected:
    juce::StringArray messages;

    void SetUp() override
    {
        ProcessorInstance::SetUp();
        AW::testAnswer() = [this] (const AW::Request &request) {
            messages.add (request.title);
            return 0;
        };
    }

    void TearDown() override
    {
        LuaPanel::TearDown();
        AW::testAnswer() = nullptr;
        CtrlrLuaManager::jitAllowedForTests().reset();
    }

    // A panel saved with this value of the property. Its Lua notes whether the compiler is on: when
    // the script is compiled and run, and in the "before load" method.
    void load (bool allowed, bool savedMode)
    {
        CtrlrLuaManager::jitAllowedForTests() = allowed;
        allowAndRecordDeviceSends();
        juce::ValueTree tree = CtrlrPanel::openXmlPanel (juce::File::getCurrentWorkingDirectory().getChildFile ("fixtures/fixture_lua_values.panel"));
        ASSERT_TRUE(tree.isValid());
        auto methods = tree.getChildWithName (Ids::luaManager).getChildWithName (Ids::luaManagerMethods);
        auto method = methods.getChildWithName (Ids::luaMethod).createCopy();
        ASSERT_TRUE(method.isValid());
        method.setProperty (Ids::luaMethodName, "beforeLoad", nullptr);
        method.setProperty (Ids::luaMethodCode, "_atScript = jit.status() and 1 or 0\n"
                                                "beforeLoad = function() _atBeforeLoad = jit.status() and 1 or 0 end", nullptr);
        method.setProperty (Ids::uuid, juce::Uuid().toString(), nullptr);
        methods.appendChild (method, nullptr);
        tree.setProperty (Ids::luaPanelBeforeLoad, "beforeLoad", nullptr);
        tree.getChildWithName (Ids::uiPanelEditor).setProperty (Ids::uiPanelJitMode, savedMode, nullptr);

        panel = processor->getManager().addPanel (tree, true);
        ASSERT_NE(panel, nullptr);
        pumpInputThreads (100);
    }

    bool jitIsOn()
    {
        EXPECT_TRUE(runLua ("_now = jit.status() and 1 or 0"));
        return luaNumber ("_now") == 1.0;
    }

    bool savedMode() { return (bool) panel->getEditor (true)->getProperty (Ids::uiPanelJitMode); }
    void setMode (bool on) { panel->getEditor (true)->setProperty (Ids::uiPanelJitMode, on); pumpInputThreads (50); }
};

TEST_F(JitMode, without_the_entitlement_no_script_runs_with_the_compiler_on)
{
    load (false, true);
    EXPECT_EQ(luaNumber ("_atScript"), 0.0);
    EXPECT_EQ(luaNumber ("_atBeforeLoad"), 0.0);
    EXPECT_FALSE(jitIsOn());
}

TEST_F(JitMode, without_the_entitlement_a_panel_loads_silently_and_keeps_its_value)
{
    load (false, true);
    EXPECT_EQ(messages, juce::StringArray());
    EXPECT_TRUE(savedMode());
    EXPECT_FALSE(jitIsOn());
}

TEST_F(JitMode, without_the_entitlement_turning_it_on_explains_and_goes_back)
{
    load (false, false);
    EXPECT_EQ(messages, juce::StringArray());
    setMode (true);
    EXPECT_EQ(messages, juce::StringArray ("LuaJIT Warning"));
    EXPECT_FALSE(savedMode());
    EXPECT_FALSE(jitIsOn());
}

TEST_F(JitMode, with_the_entitlement_the_compiler_follows_the_property)
{
    load (true, true);
    EXPECT_EQ(luaNumber ("_atScript"), 1.0);
    EXPECT_EQ(luaNumber ("_atBeforeLoad"), 1.0);
    EXPECT_TRUE(jitIsOn());
    setMode (false);
    EXPECT_FALSE(jitIsOn());
    setMode (true);
    EXPECT_TRUE(jitIsOn());
    EXPECT_TRUE(savedMode());
    EXPECT_EQ(messages, juce::StringArray());
}
