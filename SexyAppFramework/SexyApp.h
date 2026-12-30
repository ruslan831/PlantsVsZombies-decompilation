#ifndef __SEXYAPP_H__
#define __SEXYAPP_H__

#include "SexyAppBase.h"

namespace Sexy
{

class InternetManager;
class BetaSupport;

class SexyApp : public SexyAppBase
{
public:	
	InternetManager*		mInternetManager;
	BetaSupport*			mBetaSupport;

	std::string				mBetaSupportSiteOverride;
	std::string				mBetaSupportProdNameOverride;
	std::string				mReferId;
	std::string				mVariation;
	ulong					mDownloadId;
	std::string				mRegSource;
	ulong					mLastVerCheckQueryTime;
	bool					mSkipAd;
	bool					mDontUpdate;	

	int						mBuildNum;
	std::string				mBuildDate;

	std::string				mUserName;	
	std::string				mRegUserName;
	std::string				mRegCode;
	bool					mIsRegistered;	
	bool					mBuildUnlocked;

	int						mTimesPlayed;
	int						mTimesExecuted;
	bool					mTimedOut;

#ifdef ZYLOM
	uint					mZylomGameId;
#endif

public:
	virtual void			UpdateFrames();

	virtual void			WriteToRegistry();
	virtual void			ReadFromRegistry();	

	virtual bool			CheckSignature(const Buffer& theBuffer, const std::string& theFileName);
	
	virtual bool			ShouldCheckForUpdate();
	virtual void			UpdateCheckQueried();

	virtual void			URLOpenSucceeded(const std::string& theURL);

public:
	SexyApp();
	virtual ~SexyApp();

	bool					Validate(const std::string& theUserName, const std::string& theRegCode);
	// [1051] 原版独有的两个非虚成员函数（原版地址 5D17D0、5D1790）；名字有测试版的公开符号 ?ReadRegistrationInfo@SexyApp@Sexy@@、?WriteRegistrationInfo@SexyApp@Sexy@@ 为证
	void					ReadRegistrationInfo(std::string* theRegName, std::string* theRegCode, int* theTimesPlayed, int* theTimesExecuted);
	void					WriteRegistrationInfo(std::string theRegName, std::string theRegCode, int theTimesPlayed, int theTimesExecuted);

	virtual bool			OpenRegisterPage(DefinesMap theDefinesMap);
	virtual bool			OpenRegisterPage();

	virtual void			PreDisplayHook();
	virtual void			InitPropertiesHook();
	virtual void			Init();
	virtual void			PreTerminate();

	virtual bool			OpenHTMLTemplate(const std::string& theTemplateFile, const DefinesMap& theDefinesMap);
	virtual void			OpenUpdateURL();
	// [1051] 原版框架的基类虚表在 +188 多一个虚函数（OverrideWindowProc），所以 OpenUpdateURL 在 +1A0（原版 5D42D0）；
	// 它之后还有一个虚函数（+1A4，原版 539D90：空函数 ret 4），OverrideWindowProc 把 WM_COPYDATA 带来的宽字符串交给它。
	// 公开的框架没有这个函数；名字有测试版的公开符号 ?HandleNotifyGameMessageCommandLine@SexyApp@Sexy@@ 为证，参数名是推测的。
	virtual void			HandleNotifyGameMessageCommandLine(const std::wstring& theUnknown);   
	// [1051] 基类虚表 +188 的覆写（原版 5D59C0）；名字有测试版的公开符号 ?OverrideWindowProc@SexyApp@Sexy@@ 为证
	virtual bool			OverrideWindowProc(HWND hWnd, UINT uMsg, WPARAM wParam, LPARAM lParam, LRESULT* theResult);

	virtual void			HandleCmdLineParam(const std::string& theParamName, const std::string& theParamValue);
	virtual std::string		GetGameSEHInfo();
	virtual void			GetSEHWebParams(DefinesMap* theDefinesMap);

#ifdef ZYLOM
	bool					ZylomUpdateCheckNeeded();	
	void					ZylomShowAd();
#endif		
};

extern SexyApp* gSexyApp;

};

#endif //__SEXYAPP_H__