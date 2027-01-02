#include "test_ProcessorFixture.h"
#include "CtrlrProperties.h"

#if JUCE_LINUX
#include <cstdlib>

/**
 * Where CtrlrX and exported instances keep their settings, resources and scripts on Linux:
 * $XDG_CONFIG_HOME/<name> or ~/.config/<name>, but an existing ~/<name> of an older version stays
 * in use. Each test has a home folder of its own.
 */
namespace
{
struct TemporaryHome
{
    juce::File home = juce::File::getSpecialLocation (juce::File::tempDirectory)
                          .getChildFile ("ctrlrx_home_" + juce::Uuid().toString());

    TemporaryHome()
    {
        home.createDirectory();
        setenv ("HOME", home.getFullPathName().toRawUTF8(), 1);
        unsetenv ("XDG_CONFIG_HOME");
    }
    ~TemporaryHome() { home.deleteRecursively(); }

    juce::File at (const juce::String &path) const { return home.getChildFile (path); }
};

juce::File folderFor (const juce::String &name, bool isExportedInstance)
{
    juce::PropertiesFile::Options options;
    options.applicationName = name;
    options.filenameSuffix = ".settings";
    options.folderName = juce::File::createLegalFileName (name);
    return CtrlrProperties::getLinuxSettingsFolder (options, isExportedInstance);
}
}

TEST(SettingsFolder, new_user_gets_the_config_folder)
{
    TemporaryHome user;
    EXPECT_EQ(folderFor ("CtrlrX", false), user.at (".config/CtrlrX"));
    EXPECT_EQ(folderFor ("My Panel", true), user.at (".config/My Panel"));
}

TEST(SettingsFolder, follows_the_xdg_variable)
{
    TemporaryHome user;
    setenv ("XDG_CONFIG_HOME", user.at ("elsewhere").getFullPathName().toRawUTF8(), 1);
    EXPECT_EQ(folderFor ("CtrlrX", false), user.at ("elsewhere/CtrlrX"));
    setenv ("XDG_CONFIG_HOME", "relative/path", 1);
    EXPECT_EQ(folderFor ("CtrlrX", false), user.at (".config/CtrlrX"));
}

TEST(SettingsFolder, an_old_folder_stays_in_use)
{
    TemporaryHome user;
    // A plugin writes no settings file: the panels' folders are all there is
    user.at ("CtrlrX/somePanel/scripts").createDirectory();
    EXPECT_EQ(folderFor ("CtrlrX", false), user.at ("CtrlrX"));
    user.at ("My Panel/.delete_me_to_reload_resources").create();
    EXPECT_EQ(folderFor ("My Panel", true), user.at ("My Panel"));
    user.at ("Other/Other.settings").create();
    EXPECT_EQ(folderFor ("Other", true), user.at ("Other"));
}

TEST(SettingsFolder, an_instance_leaves_a_folder_of_the_user_alone)
{
    TemporaryHome user;
    user.at ("Music/song.mid").create();
    EXPECT_EQ(folderFor ("Music", true), user.at (".config/Music"));
}

TEST(SettingsFolder, the_new_folder_wins_when_both_are_in_use)
{
    TemporaryHome user;
    user.at ("CtrlrX/CtrlrX.settings").create();
    user.at (".config/CtrlrX").createDirectory();
    EXPECT_EQ(folderFor ("CtrlrX", false), user.at ("CtrlrX")) << "an empty new folder is not in use";
    user.at (".config/CtrlrX/CtrlrX.settings").create();
    EXPECT_EQ(folderFor ("CtrlrX", false), user.at (".config/CtrlrX"));
    EXPECT_TRUE(user.at ("CtrlrX/CtrlrX.settings").existsAsFile());
}

class SettingsFolderOfCtrlrX : public ProcessorInstance
{
protected:
    TemporaryHome user;
    juce::File folder() { return processor->getManager().getCtrlrPropertiesDirectory(); }

    // A later start of CtrlrX
    void startAgain()
    {
        processor->getManager().setDefaults();
    }
};

TEST_F(SettingsFolderOfCtrlrX, a_new_user_keeps_the_folder_after_an_older_version_ran)
{
    EXPECT_EQ(folder(), user.at (".config/CtrlrX"));
    EXPECT_TRUE(user.at (".config/CtrlrX/CtrlrX.settings").existsAsFile());
    EXPECT_FALSE(user.at ("CtrlrX").exists());

    user.at ("CtrlrX/CtrlrX.settings").create(); // the older version
    startAgain();
    EXPECT_EQ(folder(), user.at (".config/CtrlrX"));
}

class SettingsFolderOfAnOldUser : public SettingsFolderOfCtrlrX
{
protected:
    void SetUp() override
    {
        juce::PropertySet saved;
        saved.setValue ("windowState", "10 20 300 400");
        juce::PropertiesFile::Options options;
        juce::PropertiesFile file (user.at ("CtrlrX/CtrlrX.settings"), options);
        file.addAllPropertiesFrom (saved);
        ASSERT_TRUE(file.save());
        SettingsFolderOfCtrlrX::SetUp();
    }
};

TEST_F(SettingsFolderOfAnOldUser, settings_are_read_and_nothing_is_moved)
{
    EXPECT_EQ(folder(), user.at ("CtrlrX"));
    EXPECT_EQ(processor->getManager().getCtrlrProperties().getProperties().getUserSettings()->getValue ("windowState"),
              "10 20 300 400");
    EXPECT_FALSE(user.at ("CtrlrX").isSymbolicLink());
    EXPECT_FALSE(user.at (".config/CtrlrX").exists());
}
#endif
