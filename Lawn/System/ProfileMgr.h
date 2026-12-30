#ifndef __PROFILEMGR_H__
#define __PROFILEMGR_H__

#include <map>
#include <string>
#include "../../SexyAppFramework/Common.h"

class DataSync;
class PlayerInfo;
typedef std::pair<SexyString, PlayerInfo> ProfilePair;
typedef std::map<SexyString, PlayerInfo, Sexy::StringLessNoCase> ProfileMap;

class ProfileMgr
{
protected:
	ProfileMap			mProfileMap;			//+0x4
	unsigned long		mNextProfileId;			//+0x10
	unsigned long		mNextProfileUseSeq;		//+0x14

protected:
	void				SyncState(DataSync& theSync);
	void				DeleteOldestProfile();
	inline void			DeleteOldProfiles() { while(mProfileMap.size() > 200) DeleteOldestProfile(); }

public:
	bool				DeleteProfile(const SexyString& theName);

protected:
	/*inline*/ void		DeleteProfile(ProfileMap::iterator theProfile);

public:
	ProfileMgr();
	virtual ~ProfileMgr();  // an inline { ; } here in the upstream; defined in ProfileMgr.cpp right after the constructor

	/*inline*/ void		Clear();
	void				Load();
	void				Save();
	inline int			GetNumProfiles() { return mProfileMap.size(); }	// no const, after the beta PDB
	PlayerInfo*			GetProfile(const SexyString& theName);
	PlayerInfo*			AddProfile(const SexyString& theName);
	PlayerInfo*			GetAnyProfile();
	bool				RenameProfile(const SexyString& theOldName, const SexyString& theNewName);
	inline const ProfileMap&	GetProfileMap() { return mProfileMap; }  // returns const: in the beta PDB the method type 303B returns 3018 (a reference to const ProfileMap); the 1051 machine code is the same either way (the only caller is UserDialog::UserDialog 51C760).
};

#endif
