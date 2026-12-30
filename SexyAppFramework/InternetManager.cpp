// [1051] 这个档是从 1.0.0.1051 的机器码写出来的（公开的 PopCap 框架没有这个模块）。原版的函数在 5A9BD0～5ABA3F，
//        次序和这个档相同；5A9CB0（删除式析构）、5AA770（AdInstance 的析构）、5AAD60（std::set 的析构）是编译器产生的。
//        有依据的名字见 InternetManager.h 开头；其余的名字都是推测。
#include "InternetManager.h"
#include "SexyAppBase.h"
#include "Buffer.h"
#include <direct.h>
// [1051] Common.h 定义了 WIN32_LEAN_AND_MEAN，windows.h 不会带进 ole2.h；这一版 SDK 的 exdisp.h 也不自己 include 它
#include <ole2.h>
#include <exdisp.h>

using namespace Sexy;

//0x5A9BD0
InternetManager::InternetManager()
{
	mAdListDone = false;
	mAdsEnabled = true;
	mDownloadAds = false;
	mMaxMoreAds = 4;
}

// [1051] 析构时先把清单存回 adlist.txt（5A9D08）
//0x5A9CD0
InternetManager::~InternetManager()
{
	SaveAdList();
}

//0x5A9DD0
void InternetManager::Init()
{
	LoadAdList();
}

// [1051] 在 theList 里找第一个档名和 theAd 相同的广告（名字有测试版的公开符号为证）
//0x5A9DE0
AdInstance* InternetManager::FindAdInstanceInList(AdInfoList& theList, const AdInstance& theAd)
{
	if (theAd.mFiles.empty())
		return NULL;

	for (AdInfoList::iterator anItr = theList.begin(); anItr != theList.end(); ++anItr)
	{
		AdInstance* anAd = &*anItr;
		if ((!anAd->mFiles.empty()) && (anAd->mFiles.front() == theAd.mFiles.front()))
			return anAd;
	}

	return NULL;
}

// [1051] 处理 mAdListTransfer 下载到的清单（名字有测试版的公开符号为证）：第一行是 mAdsEnabled、第二行是 mUpdateURL、其余每行交给 ParseAdLine
//0x5A9E80
bool InternetManager::ConfirmParsed()
{
	if (mAdListDone)
		return true;

	if (mAdListTransfer.GetResultCode() != HTTPTransfer::RESULT_DONE)
		return false;

	mDownloadAds = true;
	mOldAdList = mAdList;
	mAdList.clear();
	mFileQueue.clear();

	int aLineNum = 0;
	std::string aContent = mAdListTransfer.GetContent();
	while (aContent.length() > 0)
	{
		int aLineEnd = aContent.find('\n');
		if (aLineEnd == -1)
			aLineEnd = aContent.length();

		std::string aLine = aContent.substr(0, aLineEnd);
		while ((aLine.length() > 0) && ((aLine[aLine.length() - 1] == '\r') || (aLine[aLine.length() - 1] == ' ')))
			aLine.resize(aLine.length() - 1);

		if (aLine.length() > 0)
		{
			switch (aLineNum)
			{
			case 0:
				mAdsEnabled = atoi(aLine.c_str()) != 0;
				break;
			case 1:
				mUpdateURL = aLine;
				break;
			default:
				ParseAdLine(aLine, true);
				break;
			}
			aLineNum++;
		}

		if (aLineEnd + 1 >= (int)aContent.length())
			break;
		aContent = aContent.substr(aLineEnd + 1);
	}

	EnsureSufficientMoreGamesAds();
	return true;
}

// [1051] 一行的格式："popup 宽 高 | 档名… | 旗标 旗标" 或 "more 字串 字串 | 档名… | 旗标 旗标"；开头是数字时当成省略了 "popup"
//0x5AA100
void InternetManager::ParseAdLine(const std::string& theLine, bool theIsNew)
{
	if (theLine.length() == 0)
		return;

	std::string aLine = theLine;
	AdInstance anAd;
	int aTokenNum = 0;
	int aSectionNum = 0;
	std::string aToken;

	int aStartPos = aLine.find_first_not_of(' ');
	int aSpacePos = aLine.find(' ', aStartPos + 1);
	if ((aSpacePos == -1) || (aStartPos == -1))
		return;

	aToken = StringToLower(aLine.substr(aStartPos, aSpacePos - aStartPos));
	if ((aToken == "popup") || (isdigit(aToken[0])))
		anAd.mType = 1;
	else if (aToken == "more")
		anAd.mType = 2;
	else
		return;

	if (!isdigit(aToken[0]))
		aLine = aLine.substr(aSpacePos + 1);

	while (aLine.length() > 0)
	{
		int aPos = aLine.find(' ');
		if (aPos == -1)
			aPos = aLine.length();

		aToken = aLine.substr(0, aPos);
		if (aToken == "|")
		{
			aSectionNum++;
			aTokenNum = 0;
		}
		else
		{
			switch (aSectionNum)
			{
			case 0:
				if (anAd.mType == 1)
				{
					switch (aTokenNum)
					{
					case 0:
						anAd.mWidth = atoi(aToken.c_str());
						break;
					case 1:
						anAd.mHeight = atoi(aToken.c_str());
						break;
					}
				}
				else if (anAd.mType == 2)
				{
					switch (aTokenNum)
					{
					case 0:
						anAd.mMoreArg1 = aToken;
						break;
					case 1:
						anAd.mMoreArg2 = aToken;
						break;
					}
				}
				break;
			case 1:
				anAd.mFiles.push_back(aToken);
				{
					// [1051] 5AA51E：原版直接从堆叠上的结果比较（不经由回传的指标），所以 std::find 的结果是具名变数
					std::list<std::string>::iterator aQueueItr = std::find(mFileQueue.begin(), mFileQueue.end(), aToken);
					if (aQueueItr == mFileQueue.end())
						mFileQueue.push_back(aToken);
				}

				if (anAd.mFiles.size() == 1)
				{
					anAd.mNotShown = true;
					AdInstance* anOldAd = FindAdInstanceInList(mOldAdList, anAd);
					if (anOldAd != NULL)
					{
						anAd.mNotShown = anOldAd->mNotShown;
						anAd.mInUse = anOldAd->mInUse;
						anAd.mIsNew = anOldAd->mIsNew;
					}
					else
						anAd.mIsNew = theIsNew;
				}
				break;
			case 2:
				switch (aTokenNum)
				{
				case 0:
					anAd.mNotShown = atoi(aToken.c_str()) != 0;
					break;
				case 1:
					anAd.mInUse = atoi(aToken.c_str()) != 0;
					break;
				}
				break;
			}
			aTokenNum++;
		}

		if (aPos + 1 >= (int)aLine.length())
			break;
		aLine = aLine.substr(aPos + 1);
	}

	mAdList.push_back(anAd);
}

// [1051] 重新挑选 more 广告（名字有测试版的公开符号为证）：旧清单里还有效、新清单里没有的先收进 aList；新清单里已选的移进 aList；
//        再挑到 mMaxMoreAds 个为止放回 mAdList：先挑 mMoreArg2（不分大小写）没出现过的，不够再用剩下的补
//0x5AA7D0
void InternetManager::EnsureSufficientMoreGamesAds()
{
	AdInfoList aList;
	std::set<std::string, StringLessNoCase> aSet;

	AdInfoList::iterator anItr;
	for (anItr = mOldAdList.begin(); anItr != mOldAdList.end(); ++anItr)
	{
		AdInstance& anAd = *anItr;
		if ((anAd.mType == 2) && (FindAdInstanceInList(mAdList, anAd) == NULL))
		{
			CheckAdResources(anAd);
			if (anAd.mFilesReady)
				aList.push_back(anAd);
		}
	}

	int aCount = 0;
	for (anItr = mAdList.begin(); anItr != mAdList.end(); )
	{
		AdInstance& anAd = *anItr;
		if (anAd.mType == 2)
		{
			CheckAdResources(anAd);
			if (anAd.mFilesReady)
			{
				if (anAd.mInUse)
					aList.push_back(anAd);
				else if (!anAd.mIsNew)
				{
					aSet.insert(anAd.mMoreArg2);
					aCount++;
				}
			}
		}

		// [1051] 5AA9AD～5AA9E0：原版在这里做两次迭代器的范围检查（后置 ++ 一次、erase 里面一次），所以是 erase(anItr++)
		if (anAd.mInUse)
			mAdList.erase(anItr++);
		else
			++anItr;
	}

	for (anItr = aList.begin(); (anItr != aList.end()) && (aCount < mMaxMoreAds); )
	{
		AdInstance& anAd = *anItr;
		if (aSet.find(anAd.mMoreArg2) == aSet.end())
		{
			aSet.insert(anAd.mMoreArg2);
			anAd.mInUse = true;
			mAdList.push_back(anAd);
			aCount++;
			aList.erase(anItr++);
		}
		else
			++anItr;
	}

	for (anItr = aList.begin(); (anItr != aList.end()) && (aCount < mMaxMoreAds); ++anItr)
	{
		AdInstance& anAd = *anItr;
		anAd.mInUse = true;
		mAdList.push_back(anAd);
		aCount++;
	}
}

// [1051] 启动时读 adlist.txt（名字有测试版的公开符号为证）
//0x5AAD70
bool InternetManager::LoadAdList()
{
	Buffer aBuffer;
	if (!gSexyAppBase->ReadBufferFromFile("adlist.txt", &aBuffer))
		return false;

	// [1051] 原版这个函数有 /GS 的 cookie（5AAD81），所以读出来的一行是具名的区域变数（暂存物件不会让编译器加 cookie）
	while (!aBuffer.AtEnd())
	{
		std::string aLine = aBuffer.ReadLine();
		ParseAdLine(aLine, false);
	}

	EnsureSufficientMoreGamesAds();
	return true;
}

// [1051] 把一个广告写成 adlist.txt 的一行（名字有测试版的公开符号为证）；原版的字串由呼叫端建好、以参照传入（这里不建构 theString）
//0x5AAEB0
void InternetManager::GenAdLine(AdInstance& theAd, std::string& theString)
{
	if (theAd.mType == 1)
		theString = StrFormat("popup %d %d |", theAd.mWidth, theAd.mHeight);
	else if (theAd.mType == 2)
		theString = StrFormat("more %s %s |", theAd.mMoreArg1.c_str(), theAd.mMoreArg2.c_str());

	for (std::list<std::string>::iterator anItr = theAd.mFiles.begin(); anItr != theAd.mFiles.end(); ++anItr)
	{
		theString += " ";
		theString += *anItr;
	}

	theString += " | ";
	theString += theAd.mNotShown ? "1 " : "0 ";
	theString += theAd.mInUse ? "1 " : "0 ";
}

// [1051] 结束时把清单写回 adlist.txt（名字有测试版的公开符号为证）；清单是空的就不写
//0x5AB080
bool InternetManager::SaveAdList()
{
	if (mAdList.size() == 0)
		return true;

	Buffer aBuffer;
	EnsureSufficientMoreGamesAds();
	// [1051] 5AB144～5AB14E：原版在 aLine 析构之前就把迭代器往前移
	AdInfoList::iterator anItr = mAdList.begin();
	while (anItr != mAdList.end())
	{
		AdInstance& anAd = *anItr;
		std::string aLine;
		GenAdLine(anAd, aLine);
		aBuffer.WriteLine(aLine);
		++anItr;
	}

	return gSexyAppBase->WriteBufferToFile("adlist.txt", &aBuffer);
}

// [1051] 每一帧由 SexyApp::UpdateFrames 呼叫：检查四个下载，下载完的写成档，空出来的就从 mFileQueue 取下一个档下载
//0x5AB200
void InternetManager::Update()
{
	if (!mDownloadAds)
		return;

	for (int i = 0; i < 4; i++)
	{
		HTTPTransfer* aTransfer = &mAdFileTransfers[i];
		int aResult = aTransfer->GetResultCode();
		if (aResult == HTTPTransfer::RESULT_DONE)
		{
			std::string aFileName = aTransfer->mSpecifiedRelURL;
			// [1051] 5AB2C0～5AB318：下一次的起点（斜线位置 + 1）在 substr 之前就算好（5AB2CB）
			int aCurPos = 0;
			for (;;)
			{
				int aSlashPos = aFileName.find('/', aCurPos);
				if (aSlashPos == -1)
					break;
				aCurPos = aSlashPos + 1;
				std::string aCurPath = aFileName.substr(0, aSlashPos);
				_mkdir(aCurPath.c_str());
			}

			OutputDebugStringA(StrFormat("AdFile: %s\r\n", aFileName.c_str()).c_str());

			FILE* aFP = fopen(aFileName.c_str(), "wb");
			if (aFP != NULL)
			{
				std::string aContent = aTransfer->GetContent();
				fwrite(aContent.c_str(), 1, aContent.length(), aFP);
				fclose(aFP);
			}

			aTransfer->Reset();
		}
		else if (aResult == HTTPTransfer::RESULT_NOT_COMPLETED)
			continue;
		else if (aResult != HTTPTransfer::RESULT_NOT_STARTED)
		{
			OutputDebugStringA(("Error on AdFile: " + aTransfer->mSpecifiedRelURL + "\r\n").c_str());
			aTransfer->Reset();
		}

		if (mFileQueue.size() > 0)
		{
			std::string aFile = mFileQueue.front();
			mFileQueue.erase(mFileQueue.begin());	// 等于 pop_front()（VC8 的 <list>：pop_front() 就是 erase(begin())）；写成 erase 是照 1051 里实体 5BC600 的位置选的：它和本档直接呼叫的 list 函数（5BC690、5BC710）排在一起
			aTransfer->Get(mAdListTransfer.mURL, aFile);
		}
	}
}

//0x5AB5A0
const std::string InternetManager::GetUpdateURL()
{
	if (!ConfirmParsed())
		return "";

	return mUpdateURL;
}

// [1051] 检查一个广告的档是不是都在（名字有测试版的公开符号为证）
//0x5AB600
void InternetManager::CheckAdResources(AdInstance& theAd)
{
	theAd.mFilesReady = true;
	for (std::list<std::string>::iterator anItr = theAd.mFiles.begin(); anItr != theAd.mFiles.end(); ++anItr)
	{
		if (!gSexyAppBase->FileExists(*anItr))
			theAd.mFilesReady = false;
	}

	if (theAd.mFiles.size() == 0)
		theAd.mFilesReady = false;
}

// [1051] 名字有测试版的公开符号 ?CheckAdResources@InternetManager@Sexy@@IAEXXZ 为证
//0x5AB660
void InternetManager::CheckAdResources()
{
	for (AdInfoList::iterator anItr = mAdList.begin(); anItr != mAdList.end(); ++anItr)
		CheckAdResources(*anItr);
}

//0x5AB6B0
// 测试版的函数体（59F060）拿 theType 和 mType 比、theIncludeNew 为假时只算 mIsNew 为假的；1051 的 5AB6B0 比的是常数 1、没有 mIsNew 那一段。
//        测试版唯一的呼叫（PreTerminate）传 1 和 true，LTCG 会代入常数：照测试版的函数体写时编出来也和原版相同（对照建置），所以推测源码就是那样；这里照机器码写，两个参数没有用到
bool InternetManager::HasNewAds(AdType theType, bool theIncludeNew)
{
	CheckAdResources();
	for (AdInfoList::iterator anItr = mAdList.begin(); anItr != mAdList.end(); ++anItr)
	{
		AdInstance& anAd = *anItr;
		if ((anAd.mType == 1) && (anAd.mFilesReady) && (anAd.mNotShown))
			return true;
	}

	return false;
}

// [1051] 结束时（SexyApp::PreTerminate）挑一个 popup 广告，用 Internet Explorer（COM：CLSID_InternetExplorer、IID_IWebBrowser2，
//        原版的 GUID 在 6553EC、6553FC）开一个视窗显示本机的广告档（file:// + 目前目录 + "\" + 第一个档名）
//0x5AB710
void InternetManager::TryShowAd()
{
	AdInstance* anAd = NULL;
	int aCount = 0;
	CheckAdResources();

	// [1051] 5AB750 的第一个回圈不检查迭代器的容器指标是不是 NULL，5AB7C0 的第二个回圈检查（迭代器是重新指派的）
	AdInfoList::iterator anItr = mAdList.begin();
	for (; anItr != mAdList.end(); ++anItr)
	{
		AdInstance* aCurAd = &*anItr;
		if ((aCurAd->mFilesReady) && (aCurAd->mType == 1))
		{
			if ((aCurAd->mNotShown) && (anAd == NULL))
				anAd = aCurAd;
			aCount++;
		}
	}

	if ((anAd == NULL) && (aCount > 0))
	{
		int aNum = Rand() % aCount;
		for (anItr = mAdList.begin(); anItr != mAdList.end(); ++anItr)
		{
			anAd = &*anItr;
			if ((anAd->mFilesReady) && (anAd->mType == 1) && (aNum-- == 0))
				break;
		}
	}

	if (anAd == NULL)
		return;

	if (gSexyAppBase->mPlayingDemoBuffer)
		return;

	if (SUCCEEDED(CoInitialize(NULL)))
	{
		IWebBrowser2* aBrowser = NULL;
		// 原版用 SDK 的外部常量 CLSID_InternetExplorer、IID_IWebBrowser2（测试版 map：uuid:exdisp_i.obj），不是 __uuidof；
		//        连结时要有 uuid.lib。两个 GUID 因此排在整体优化那一段数据之前（1051：6553EC、6553FC）
		if (SUCCEEDED(CoCreateInstance(CLSID_InternetExplorer, NULL, CLSCTX_SERVER, IID_IWebBrowser2, (void**)&aBrowser)))
		{
			RECT aRect = {0, 0, anAd->mWidth, anAd->mHeight};
			AdjustWindowRect(&aRect, WS_POPUP | WS_CLIPCHILDREN | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX, FALSE);

			aBrowser->put_AddressBar(VARIANT_FALSE);
			aBrowser->put_MenuBar(VARIANT_FALSE);
			aBrowser->put_StatusBar(VARIANT_FALSE);
			aBrowser->put_ToolBar(VARIANT_FALSE);
			aBrowser->put_Resizable(VARIANT_FALSE);
			aBrowser->put_Width(aRect.right - aRect.left);
			aBrowser->put_Height(aRect.bottom - aRect.top);

			char aURL[4096];
			strcpy(aURL, "file://");
			_getcwd(aURL + strlen(aURL), 4096);
			strcat(aURL, "\\");
			strcat(aURL, anAd->mFiles.front().c_str());

			VARIANT aVar = {0};
			wchar_t aWideURL[4096];
			mbstowcs(aWideURL, aURL, 4096);
			BSTR aBStr = SysAllocString(aWideURL);
			aBrowser->Navigate(aBStr, &aVar, &aVar, &aVar, &aVar);
			SysFreeString(aBStr);

			aBrowser->put_Visible(VARIANT_TRUE);
			aBrowser->Release();
		}
	}

	anAd->mNotShown = false;
}
