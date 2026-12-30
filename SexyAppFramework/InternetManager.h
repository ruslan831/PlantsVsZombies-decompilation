// [1051] 这个档是从 1.0.0.1051 的机器码写出来的（公开的 PopCap 框架没有这个模块）。原版的函数在 5A9BD0～5ABA3F。
//        有依据的名字：类别 Sexy::InternetManager（RTTI .?AVInternetManager@Sexy@@，没有基底类别，虚表 67536C 两格：
//        第 0 格是一个虚拟函数、第 1 格是删除式析构函数）、大小 54Ch（SexyApp::SexyApp 在 5D10A6 push 54Ch）、
//        档名（公开的 1.2 版框架 SexyApp.cpp 与 MiscBuild.cpp 的 #include）、Init／Update／HasNewAds／TryShowAd／GetUpdateURL
//        （同一个 SexyApp.cpp 里的呼叫）。其余的函数名与结构名 AdInstance 有测试版的公开符号为证（?ParseAdLine@InternetManager@Sexy@@ 等）；成员名与参数名是照行为取的推测名。
#ifndef __INTERNETMANAGER_H__
#define __INTERNETMANAGER_H__

#include "Common.h"
#include "HTTPTransfer.h"

namespace Sexy
{

// 列举的名字 AdType 来自 0.9.9.1029 的修饰名（HasNewAds 的参数型别）；值照 AdInstance::mType 的用法，成员名是推测
enum AdType
{
	ADTYPE_POPUP = 1,
	ADTYPE_MORE = 2
};

// [1051] 广告清单（adlist.txt）里的一行。大小 54h（原版 5BC7C0 的回圈与 5AA770 的析构看得出来）；结构名有测试版的公开符号为证（FindAdInstanceInList 等的修饰名），成员名是推测
struct AdInstance
{
	int						mType;				// +0：1 = "popup"、2 = "more"（推测名）
	int						mWidth;				// +4：popup 的第一个数字，TryShowAd 当成视窗的宽（推测名）
	int						mHeight;			// +8：popup 的第二个数字，当成视窗的高（推测名）
	std::list<std::string>	mFiles;				// +0C：第二段（第一个 "|" 之后）的档名（推测名）
	bool					mFilesReady;		// +18：CheckAdResources(AdInstance&) 设定：每个档都在、而且至少有一个（推测名）
	bool					mNotShown;			// +19：popup 还没显示过；TryShowAd 显示后清掉（推测名）
	bool					mInUse;				// +1A：more 广告被选进清单（推测名）
	bool					mIsNew;				// +1B：ParseAdLine 的第二个参数（推测名）
	std::string				mMoreArg1;			// +1C：more 的第一个字串（推测名）
	std::string				mMoreArg2;			// +38：more 的第二个字串，EnsureSufficientMoreGamesAds 用它（不分大小写）去重（推测名）

	// [1051] 5AA17E～5AA1DE：原版只清 mType 与四个 bool，mWidth／mHeight 不设初值。mType 在 mFiles 建构（呼叫 5BE690）之前就清了；
	//        +1A、+1B 在两个字串之前清、+18、+19 在两个字串之后清，所以前两个写在初始化串列、后两个写在函数体
	AdInstance() : mType(0), mInUse(false), mIsNew(false)
	{
		mFilesReady = false;
		mNotShown = false;
	}
};

typedef std::list<AdInstance> AdInfoList;

class InternetManager
{
public:
	int						mMaxMoreAds;		// +4：建构式设成 4；EnsureSufficientMoreGamesAds 选 more 广告的上限（推测名）
	HTTPTransfer			mAdListTransfer;	// +8：ConfirmParsed 读它的结果；Update 拿它的 mURL 当基底网址（推测名；原版没有任何地方对它发出 Get）
	HTTPTransfer			mAdFileTransfers[4];// +108：Update 用来下载广告档（推测名）
	bool					mAdListDone;		// +508：建构式设成 false，ConfirmParsed 开头检查；原版没有地方把它设成 true（推测名）
	bool					mAdsEnabled;		// +509：建构式设成 true；清单第一行 atoi 之后不为 0（推测名）
	bool					mDownloadAds;		// +50A：清单下载好、开始解析之前设成 true（5A9EDF），Update 才开始下载（推测名）
	std::string				mUpdateURL;			// +50C：清单第二行；GetUpdateURL 回传它
	AdInfoList				mAdList;			// +528（推测名）
	AdInfoList				mOldAdList;			// +534：ConfirmParsed 先把 mAdList 抄过来（推测名）
	std::list<std::string>	mFileQueue;			// +540：待下载的档名（推测名）

public:
	InternetManager();
protected:
	// [1051] 虚表 67536C 第 0 格（5AA100）：先宣告这个虚拟函数，再宣告析构函数（第 1 格）。名字有测试版的公开符号 ?ParseAdLine@InternetManager@Sexy@@ 为证，参数名是推测
	//        依 0.9.9.1029 的修饰名是 protected
	virtual void			ParseAdLine(const std::string& theLine, bool theIsNew);
public:
	virtual ~InternetManager();

	void					Init();
	void					Update();
	bool					HasNewAds(AdType theType, bool theIncludeNew);	// 两个参数依 0.9.9.1029（名字是推测；见 InternetManager.cpp）
	void					TryShowAd();
	const std::string		GetUpdateURL();	// 传回 const std::string：依 0.9.9.1029 的修饰名

protected:
	// [1051] 以下的函数名都有测试版的公开符号为证（?ConfirmParsed@InternetManager@Sexy@@ 等）
	bool					ConfirmParsed();
	void					EnsureSufficientMoreGamesAds();
protected:
	// 依 0.9.9.1029 的修饰名，这两个是 protected
	bool					LoadAdList();
	bool					SaveAdList();
protected:
	void					CheckAdResources();

	// [1051] 这三个函数都用不到 this（原版的呼叫端也不传）；FindAdInstanceInList、GenAdLine 在原版由被呼叫端清堆叠（ret 8／ret 4），
	//        CheckAdResources(AdInstance&) 没有堆叠参数。三个名字和一般成员函数的形式（IAE）都有测试版的公开符号为证
	AdInstance*				FindAdInstanceInList(AdInfoList& theList, const AdInstance& theAd);
	void					GenAdLine(AdInstance& theAd, std::string& theString);
	void					CheckAdResources(AdInstance& theAd);
};

};

#endif //__INTERNETMANAGER_H__
