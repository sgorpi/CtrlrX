#ifndef CTRLR_PROPERTIES
#define CTRLR_PROPERTIES

#include "CtrlrMacros.h"

class CtrlrManager;

class CtrlrProperties
{
	public:
		CtrlrProperties(CtrlrManager &_owner);
		~CtrlrProperties();
		ApplicationProperties &getProperties();
		bool saveIfNeeded(const bool force=true);

	   #if JUCE_LINUX
		/** The folder for the settings, the panels' resources and their scripts: $XDG_CONFIG_HOME/<name>
			(or ~/.config/<name>), or ~/<name> if an older version made that one and the new one is not
			in use. Nothing is moved. For an exported instance, ~/<name> counts only with a file of ours
			in it: the user can have a folder of their own with the panel's name. */
		static File getLinuxSettingsFolder (const PropertiesFile::Options &options, const bool isExportedInstance);
	   #endif

		JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (CtrlrProperties);

	private:
		CtrlrManager &owner;
		ApplicationProperties applicationProperties;
};

#endif
