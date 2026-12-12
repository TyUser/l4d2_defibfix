#ifndef _INCLUDE_DEFIBFIX_PLUGIN_
#define _INCLUDE_DEFIBFIX_PLUGIN_

#include "smsdk_ext.h"

class DefibFix : public SDKExtension
{
public:
	virtual bool SDK_OnMetamodLoad(ISmmAPI *ismm, char *error, size_t maxlength, bool late);
	virtual bool SDK_OnLoad(char *error, size_t maxlength, bool late);
	virtual void SDK_OnUnload();

	int GetCandidate();
	int iDefib;
	int iIgnored;

private:
	void RemoveHooks();
	bool SetupHooks();
};

#endif
