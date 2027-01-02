#include "stdafx.h"
#include "CtrlrManager/CtrlrManager.h"
#include "CtrlrLog.h"
#include "CtrlrProperties.h"
#include "CtrlrMacros.h"
#include "CtrlrIDs.h"


#if JUCE_LINUX
namespace
{
    File getUserConfigDirectory()
    {
        // JUCE's userApplicationDataDirectory doesn't read this variable
        const String fromVariable = SystemStats::getEnvironmentVariable ("XDG_CONFIG_HOME", {});
        // The standard: ignore a path that is not absolute
        if (File::isAbsolutePath (fromVariable))
            return File (fromVariable);
        return File::getSpecialLocation (File::userHomeDirectory).getChildFile (".config");
    }

    File getSettingsFileIn (PropertiesFile::Options options, const File &folder)
    {
        options.folderName = folder.getFullPathName();
        return options.getDefaultFile();
    }

    // The Standalone writes the settings file. An exported plugin doesn't, but it leaves the marker.
    bool hasOurFiles (const PropertiesFile::Options &options, const File &folder)
    {
        return getSettingsFileIn (options, folder).existsAsFile()
            || folder.getChildFile (".delete_me_to_reload_resources").existsAsFile();
    }
}

// Added v8.0.100. ~/.config instead of the home folder, after John Goodland's v8.45, which moved the old folder
File CtrlrProperties::getLinuxSettingsFolder (const PropertiesFile::Options &options, const bool isExportedInstance)
{
    const File newFolder = getUserConfigDirectory().getChildFile (options.folderName);
    const File oldFolder = File::getSpecialLocation (File::userHomeDirectory).getChildFile (options.folderName);
    const bool oldIsUsed = isExportedInstance ? hasOurFiles (options, oldFolder) : oldFolder.isDirectory();

    if (! hasOurFiles (options, newFolder))
        return oldIsUsed ? oldFolder : newFolder;

    if (oldIsUsed && oldFolder.getLinkedTarget() != newFolder)
        _WRN("Settings are in " + newFolder.getFullPathName() + ". The older folder " + oldFolder.getFullPathName() + " is not used.");

    return newFolder;
}
#endif

CtrlrProperties::CtrlrProperties(CtrlrManager &_owner) : owner(_owner)
{
	PropertiesFile::Options options;
	options.applicationName				= owner.getInstanceName();
	options.filenameSuffix				= ".settings";
	options.folderName					= File::createLegalFileName (owner.getInstanceName());
	options.storageFormat				= PropertiesFile::storeAsBinary;
	options.millisecondsBeforeSaving	= 250;
	options.osxLibrarySubFolder			= "Preferences";

   #if JUCE_LINUX
	const File oldFolder = File::getSpecialLocation (File::userHomeDirectory).getChildFile (options.folderName);
	const File folder = getLinuxSettingsFolder (options, owner.isSingleInstance());

	if (folder != oldFolder)
	{
		options.folderName = folder.getFullPathName();

		// A plugin never writes its settings file. With one here, this folder stays the one in use
		// when an older version makes ~/CtrlrX later.
		if (! options.getDefaultFile().existsAsFile())
			PropertiesFile (options).save();
	}
   #endif

	applicationProperties.setStorageParameters (options);
}

CtrlrProperties::~CtrlrProperties()
{
}

bool CtrlrProperties::saveIfNeeded(const bool force)
{
    if (force)
    {
        if (applicationProperties.getUserSettings())
        {
            return (applicationProperties.getUserSettings()->save());
        }

        if (applicationProperties.getCommonSettings(true))
        {
            return (applicationProperties.getCommonSettings(true)->save());
        }
    }
	return (applicationProperties.saveIfNeeded());
}

ApplicationProperties &CtrlrProperties::getProperties()
{
	return (applicationProperties);
}
