#include "SexyApp.h"

#include "..\Crypt\RegKey.h"
#include "SEHCatcher.h"
#include "Debug.h"
#include "..\ImageLib\ImageLib.h"
#include "InternetManager.h"
#include <time.h>
#include <fstream>
#include <direct.h>
#include "BetaSupport.h"

#ifdef ZYLOM
#include "zylomso.h"
using namespace zylom::zylomso;
#endif

using namespace Sexy;

SexyApp* Sexy::gSexyApp = NULL;

// Groups of 80-byte data
const char DYNAMIC_DATA_BLOCK[400] = 
	"DYN00000PACPOPPOPCAPPACPOPPOPCAPBUILDINFOMARKERPACPOPPOPCAPPACPOPPOPCAPXXXXXXXXX"
	"00000000PACPOPPOPCAPPACPOPPOPCAPBUILDINFOMARKERPACPOPPOPCAPPACPOPPOPCAPXXXXXXXXX"
	// [1051] 原版 664F10（这个块的第 160 字节，也就是 SIGNATURE_CODE_MARKER 指的地方）是 "58785497"，后面到 400 字节都是 0。
	//        原版的原始码里大概没有这一行（多半是建置之后由工具写进 exe 的）；写在这里是为了让这一块资料和原版逐字节相同，
	//        CheckSignature（5D3ED0）取到的签章码才和原版一样
	"58785497";

const char* BUILD_INFO_MARKER		= DYNAMIC_DATA_BLOCK + 80;
const char* SIGNATURE_CODE_MARKER	= DYNAMIC_DATA_BLOCK + 80*2;
const char* BETA_ID_MARKER			= DYNAMIC_DATA_BLOCK + 80*3;

//0x5D0EF0
SexyApp::SexyApp()
{
	gSexyApp = this;

	mTimesPlayed = 0;
	mTimesExecuted = 0;
	mTimedOut = false;

	mIsRegistered = false;
	mBuildUnlocked = false;
	mDownloadId = 0;
	mRegSource = "ingame";
	mSkipAd = false;
	mDontUpdate = false;
	mLastVerCheckQueryTime = 0;

	mDemoPrefix = "popcap";
	mDemoFileName = mDemoPrefix + ".dmo";	
	mCompanyName = "PopCap";
	// [1051] 5D1097：原版多一个 mFullCompanyName 的指派
	mFullCompanyName = "PopCap Games";

	// [1051] 5D10A6～5D10D1：原版在这里 new 一个 InternetManager（54Ch 字节）
	mInternetManager = new InternetManager();
	mBetaSupport = NULL;
	mBetaValidate = false;

	// [1051] 原版这里没有 SetString("UPDATE_CHECK_BODY", ...)（5D10CF 之后直接是 strncpy；exe 里只有基类构造函数那一个 "UPDATE_CHECK_BODY"）

	char aStr[9] = {0};
	strncpy(aStr, BUILD_INFO_MARKER, 8);
	mBuildNum = atoi(aStr);

	if (mBuildNum != 0)
		mBuildDate = BUILD_INFO_MARKER + 8;
}

SexyApp::~SexyApp()
{
	delete mBetaSupport;
	delete mInternetManager;
}

// [1051] 原版 5D13A0 有完整的验证，和公开的 1.2 版框架相同：注册名整理后接上大写的 mProdName 取 94 位的 MD5，
//        和注册码 KeyToInt 之后的 ModPow(11h, n) 比较。原版的传参：this 与 theUserName 在堆叠（ret 8）、theRegCode 由 ecx 传入
//0x5D13A0
bool SexyApp::Validate(const std::string& theUserName, const std::string& theRegCode)
{
	BigInt n("42BF94023BBA6D040C8B81D9");
	BigInt e("11");

	ulong i;
	std::string aDataString;
	bool space = false;	
	for (i = 0; i < theUserName.size(); i++)
	{
		if (theUserName[i] == ' ')
		{
			if (aDataString.length() > 0)
				space = true;
		}
		else
		{
			if (space)
			{
				aDataString += " ";
				space = false;
			}

			char aChar = theUserName[i];
			for (int j = 0; gRegKeyTranslationTable[j][0] != 0; j++)
				if (gRegKeyTranslationTable[j][0] == aChar)
					aChar = gRegKeyTranslationTable[j][1];

			aDataString += toupper(aChar);
		}
	}

	std::string aProduct;
	aProduct = mProdName;
	for (i = 0; i < aProduct.length(); i++)
		aProduct[i] = toupper(aProduct[i]);

	aDataString += "\n";
	aDataString += aProduct;
	BigInt aHash = HashString(aDataString, 94);

	BigInt aSignature = KeyToInt(theRegCode);
	BigInt aHashTest = aSignature.ModPow(e, n);

	return aHashTest == aHash;
}

// 定义放在这里是照 1051 的次序：5D1790 排在 Validate（5D13A0）之后、
//        ReadRegistrationInfo（5D17D0）之前（ReadFromRegistry 5D1D90 后面直接是 WriteToRegistry 5D2940）。整体最佳化照定义的先后排函数。
// [1051] 5D1790（原版独有；名字有测试版的公开符号 ?WriteRegistrationInfo@SexyApp@Sexy@@ 为证）：两个 std::string 传值、函数体是空的（ret 38h，只释放两个参数）；
//        WriteToRegistry（5D2A4F）呼叫它，传 mRegUserName、mRegCode 的副本。
//0x5D1790
void SexyApp::WriteRegistrationInfo(std::string theRegName, std::string theRegCode, int theTimesPlayed, int theTimesExecuted)
{
}

// [1051] 5D17D0（原版独有；名字有测试版的公开符号 ?ReadRegistrationInfo@SexyApp@Sexy@@ 为证）：先读 popcreg.dat（Vista 起是 GetAppDataFolder() 的上一层，但这时 SetAppDataFolder 还没执行、它是空字串，实际打开 "..\popcreg.dat"；之前是 Windows 目录），
//        找到 mProdName 那一笔就回传注册名、注册码、游玩与执行次数；找不到才读 HKEY_LOCAL_MACHINE 的
//        "SOFTWARE\"+mRegKey（RegOpenKeyExA 的权限是 KEY_WRITE）。由 ReadFromRegistry（5D25B0）呼叫一次。
//        档案格式（按 fread 的次序）：ushort 长度＋产品名、ushort 长度＋注册名、ushort 长度＋注册码、short 游玩次数、short 执行次数。
//0x5D17D0
void SexyApp::ReadRegistrationInfo(std::string* theRegName, std::string* theRegCode, int* theTimesPlayed, int* theTimesExecuted)
{
	char aFileName[MAX_PATH];
	if (CheckForVista())
		strcpy(aFileName, GetPathFrom("..", GetAppDataFolder()).c_str());
	else
		GetWindowsDirectoryA(aFileName, MAX_PATH);
	if (aFileName[strlen(aFileName) - 1] != '\\')
		strcat(aFileName, "\\");
	strcat(aFileName, "popcreg.dat");

	FILE* fp = fopen(aFileName, "rb");
	if (fp != NULL)
	{
		ushort aLen;
		while (fread(&aLen, sizeof(ushort), 1, fp) == 1)
		{
			char aProdName[0x10000];
			char aRegName[0x10000];
			char aRegCode[0x10000];
			short aTimesPlayed;
			short aTimesExecuted;

			aProdName[aLen] = 0;
			fread(aProdName, 1, aLen, fp);
			if (fread(&aLen, sizeof(ushort), 1, fp) != 1)
				break;
			aRegName[aLen] = 0;
			fread(aRegName, 1, aLen, fp);
			if (fread(&aLen, sizeof(ushort), 1, fp) != 1)
				break;
			aRegCode[aLen] = 0;
			fread(aRegCode, 1, aLen, fp);
			if (fread(&aTimesPlayed, sizeof(short), 1, fp) != 1)
				break;
			if (fread(&aTimesExecuted, sizeof(short), 1, fp) != 1)
				break;

			if (mProdName == aProdName)
			{
				*theRegName = aRegName;
				*theRegCode = aRegCode;
				*theTimesPlayed = aTimesPlayed;
				*theTimesExecuted = aTimesExecuted;
				fclose(fp);
				return;
			}
		}
		fclose(fp);
	}

	HKEY aKey;
	std::string aKeyName = RemoveTrailingSlash("SOFTWARE\\" + mRegKey);
	if (RegOpenKeyExA(HKEY_LOCAL_MACHINE, aKeyName.c_str(), 0, KEY_WRITE, &aKey) == ERROR_SUCCESS)
	{
		ulong aType;
		ulong aSize;
		ulong aValue;
		char aRegName[256];
		char aRegCode[256];

		aType = REG_SZ;
		aSize = sizeof(aRegName);
		if (RegQueryValueExA(aKey, "RegName", 0, &aType, (uchar*) aRegName, &aSize) == ERROR_SUCCESS)
		{
			aRegName[aSize] = 0;
			*theRegName = aRegName;
		}

		aType = REG_SZ;
		aSize = sizeof(aRegCode);
		if (RegQueryValueExA(aKey, "RegCode", 0, &aType, (uchar*) aRegCode, &aSize) == ERROR_SUCCESS)
		{
			aRegCode[aSize] = 0;
			*theRegCode = aRegCode;
		}

		aType = REG_DWORD;
		aSize = sizeof(ulong);
		if (RegQueryValueExA(aKey, "TimesPlayed", 0, &aType, (uchar*) &aValue, &aSize) == ERROR_SUCCESS)
			*theTimesPlayed = aValue;

		aType = REG_DWORD;
		aSize = sizeof(ulong);
		if (RegQueryValueExA(aKey, "TimesExecuted", 0, &aType, (uchar*) &aValue, &aSize) == ERROR_SUCCESS)
			*theTimesExecuted = aValue;

		RegCloseKey(aKey);
	}
}

// [1051] 5D1D90：原版的 ReferId、RegisterLink、Variation、PartnerName、DontUpdate、DownloadId 直接以 HKEY_LOCAL_MACHINE
//        呼叫 RegistryReadKey（549F70，共七处，条件是“读到 && 型别对”），不读 popcinfo.dat、不看 mPlayingDemoBuffer；
//        LastVerCheckQueryTime 先读 HKEY_CURRENT_USER（RegistryReadInteger），读不到再读 HKEY_LOCAL_MACHINE（这一次原版没有重设 aLen），
//        都读不到才取现在的时间；注册名、注册码、两个次数由 ReadRegistrationInfo（5D17D0）取得，注册名放进 mUserName。
//0x5D1D90
void SexyApp::ReadFromRegistry()
{
	SexyAppBase::ReadFromRegistry();

	char aStr[1024];
	ulong aType;
	ulong aLen;
	int anInt;

	aLen = sizeof(aStr) - 1;
	if (RegistryReadKey("ReferId", &aType, (uchar*) aStr, &aLen, HKEY_LOCAL_MACHINE) && aType == REG_SZ)
	{
		aStr[aLen] = 0;
		mReferId = aStr;
	}
	mReferId = SexyStringToString(GetString("ReferId", StringToSexyString(mReferId)));

	aLen = sizeof(aStr) - 1;
	if (RegistryReadKey("RegisterLink", &aType, (uchar*) aStr, &aLen, HKEY_LOCAL_MACHINE) && aType == REG_SZ)
	{
		aStr[aLen] = 0;
		mRegisterLink = aStr;
	}
	else
		mRegisterLink = "http://www.popcap.com/register.php?theGame=" + mProdName + "&referid=" + mReferId;

	aLen = sizeof(aStr) - 1;
	if (RegistryReadKey("Variation", &aType, (uchar*) aStr, &aLen, HKEY_LOCAL_MACHINE) && aType == REG_SZ)
	{
		aStr[aLen] = 0;
		mVariation = aStr;
	}

	aLen = sizeof(aStr) - 1;
	if (RegistryReadKey("PartnerName", &aType, (uchar*) aStr, &aLen, HKEY_LOCAL_MACHINE) && aType == REG_SZ)
	{
		aStr[aLen] = 0;
		mFullCompanyName = aStr;
	}

	aLen = sizeof(int);
	if (RegistryReadKey("DontUpdate", &aType, (uchar*) &anInt, &aLen, HKEY_LOCAL_MACHINE) && aType == REG_DWORD)
		mDontUpdate = anInt != 0;

	aLen = sizeof(int);
	if (RegistryReadKey("DownloadId", &aType, (uchar*) &anInt, &aLen, HKEY_LOCAL_MACHINE) && aType == REG_DWORD)
		mDownloadId = anInt;

	if (RegistryReadInteger("LastVerCheckQueryTime", &anInt))
		mLastVerCheckQueryTime = anInt;
	else if (RegistryReadKey("LastVerCheckQueryTime", &aType, (uchar*) &anInt, &aLen, HKEY_LOCAL_MACHINE) && aType == REG_DWORD)
		mLastVerCheckQueryTime = anInt;
	else
	{
		time_t aTimeNow;
		time(&aTimeNow);

		mLastVerCheckQueryTime = aTimeNow;
	}

	std::string aRegName;
	std::string aRegCode;
	int aTimesPlayed = 0;
	int aTimesExecuted = 0;
	ReadRegistrationInfo(&aRegName, &aRegCode, &aTimesPlayed, &aTimesExecuted);
	mTimesPlayed = aTimesPlayed;
	mTimesExecuted = aTimesExecuted;
	mUserName = aRegName;
	mRegCode = aRegCode;

	mIsRegistered |= Validate(mRegUserName, mRegCode);

	// Override registry values with partner.xml values
	mRegisterLink = SexyStringToString(GetString("RegisterLink", StringToSexyString(mRegisterLink)));
	mDontUpdate = GetBoolean("DontUpdate", mDontUpdate);
	mFullCompanyName = SexyStringToString(GetString("PartnerName", StringToSexyString(mFullCompanyName)));
}

// [1051] 5D2940：原版不写 popcinfo.dat，也不写 TimesPlayed／TimesExecuted／RegName／RegCode，
//        只写 LastVerCheckQueryTime，做完 mRegUserName 的兼容处理后交给 WriteRegistrationInfo（5D1790）。
//0x5D2940
void SexyApp::WriteToRegistry()
{
	SexyAppBase::WriteToRegistry();

	RegistryWriteInteger("LastVerCheckQueryTime", mLastVerCheckQueryTime);

	// This is for "compatibility"
	if ((mRegUserName.length() == 0) &&
		(mUserName.length() > 0) &&
		(mRegCode.length() > 0))
		mRegUserName = mUserName;

	WriteRegistrationInfo(mRegUserName, mRegCode, mTimesPlayed, mTimesExecuted);
}

bool SexyApp::OpenHTMLTemplate(const std::string& theTemplateFile, const DefinesMap& theDefinesMap)
{
	std::fstream anInStream(theTemplateFile.c_str(), std::ios::in);

	if (!anInStream.is_open())
		return false;

	WIN32_FIND_DATA aFindData;
	HANDLE aHandle = FindFirstFile("temp\\tpl*.html", &aFindData);
	if (aHandle != NULL)
	{
		do
		{
			std::string aFilePath = std::string("temp\\") + aFindData.cFileName;
			DeleteFile(aFilePath.c_str());
		}
		while (FindNextFile(aHandle, &aFindData));
		
		FindClose(aHandle);
	}

	mkdir("temp");

	std::string anOutFilename = StrFormat("temp\\tpl%04d.html", rand()%10000);

	//TODO: A better failover case?
	std::fstream anOutStream(anOutFilename.c_str(), std::ios::out);
	if (!anOutStream.is_open())
		return false;

	char aStr[4096];
	while (!anInStream.eof())
	{
		anInStream.getline(aStr, 4096);
		
		std::string aNewString = Evaluate(aStr, theDefinesMap);

		anOutStream << aNewString.c_str() << std::endl;
	}
	
	return OpenURL(GetFullPath(anOutFilename));
}

bool SexyApp::OpenRegisterPage(DefinesMap theStatsMap)
{
#ifdef ZYLOM
	ZylomGS_StandAlone_ShowBuyPage();
	return true;
#endif

	// Insert standard defines 
	DefinesMap aDefinesMap;
	
	aDefinesMap.insert(DefinesMap::value_type("Src", mRegSource));
	aDefinesMap.insert(DefinesMap::value_type("ProdName", mProdName));
	aDefinesMap.insert(DefinesMap::value_type("Version", mProductVersion));
	aDefinesMap.insert(DefinesMap::value_type("Variation", mVariation));
	aDefinesMap.insert(DefinesMap::value_type("ReferId", mReferId));
	aDefinesMap.insert(DefinesMap::value_type("DownloadId", StrFormat("%d", mDownloadId)));
	aDefinesMap.insert(DefinesMap::value_type("TimesPlayed", StrFormat("%d", mTimesPlayed)));
	aDefinesMap.insert(DefinesMap::value_type("TimesExecuted", StrFormat("%d", mTimesExecuted)));
	aDefinesMap.insert(DefinesMap::value_type("TimedOut", mTimedOut ? "Y" : "N"));

	// Insert game specific stats 
	std::string aStatsString;
	DefinesMap::iterator anItr = theStatsMap.begin();
	while (anItr != theStatsMap.end())
	{
		std::string aKeyString = anItr->first;
		std::string aValueString = anItr->second;

		aStatsString += 
			StrFormat("%04X", aKeyString.length()) + aKeyString + 
			"S" +
			StrFormat("%04X", aValueString.length()) + aValueString;

		++anItr;
	}

	aDefinesMap.insert(DefinesMap::value_type("Stats", aStatsString));

	if (FileExists("register.tpl"))
	{
		return OpenHTMLTemplate("register.tpl", aDefinesMap);
	}
	else
	{
		return OpenURL(mRegisterLink);
	}	
}

bool SexyApp::ShouldCheckForUpdate()
{
	if (mDontUpdate)
		return false;

#ifdef ZYLOM
	return ZylomUpdateCheckNeeded();
#else
	time_t aTimeNow;
	time(&aTimeNow);

	// It is set to 0 if we crash, otherwise ask every week
	return ((mLastVerCheckQueryTime == 0) || 
		(!mLastShutdownWasGraceful) ||
		((mLastVerCheckQueryTime != 0) && 
		(aTimeNow - mLastVerCheckQueryTime > 7*24*60*60)));
#endif
}

void SexyApp::UpdateCheckQueried()
{
	time_t aTimeNow;
	time(&aTimeNow);

	mLastVerCheckQueryTime = aTimeNow;
}

void SexyApp::URLOpenSucceeded(const std::string& theURL)
{
	SexyAppBase::URLOpenSucceeded(theURL);

	if (mShutdownOnURLOpen)
		mSkipAd = true;
}

bool SexyApp::OpenRegisterPage()
{
	DefinesMap aStatsMap;
	return OpenRegisterPage(aStatsMap);
}

// [1051] 原版 5D3ED0 有完整的验证，和公开的 1.2 版框架相同：读 theFileName+".sig" 的 24 字元签章，
//        把 SIGNATURE_CODE_MARKER 的数字（4 字节）接上 theBuffer 里非空白的字节取 94 位的 MD5，和签章 ModPow(11h, n) 比较。
//        mSkipSignatureChecks 是原版读的 +0F3h（SexyAppBase 的同名成员就在 0F3h）。fclose 之后回圈里还在 fread(aFP)，原版如此
//0x5D3ED0
bool SexyApp::CheckSignature(const Buffer& theBuffer, const std::string& theFileName)
{
#ifdef _DEBUG
	// Don't check signatures on debug version because it's annoying and the build number
	//  will probably be 0 anyway
	return true;
#endif

	if (mSkipSignatureChecks)
		return true;

	char aSigStr[25];

	FILE* aFP = fopen((theFileName + ".sig").c_str(), "rb");
	if (aFP == NULL)
		return false;

	fread(aSigStr, 1, 24, aFP);
	aSigStr[24] = 0;

	fclose(aFP);

	char* aFileData = new char[theBuffer.GetDataLen()+4];
	int aFileDataPos = 0;

	char aStr[9] = {0};
	strncpy(aStr, SIGNATURE_CODE_MARKER, 8);
	int aSignatureCode = atoi(aStr);

	aFileData[aFileDataPos++] = (aSignatureCode & 0xFF);
	aFileData[aFileDataPos++] = ((aSignatureCode >> 8) & 0xFF);
	aFileData[aFileDataPos++] = ((aSignatureCode >> 16) & 0xFF);
	aFileData[aFileDataPos++] = ((aSignatureCode >> 24) & 0xFF);

	theBuffer.SeekFront();
	while (!theBuffer.AtEnd())
	{
		unsigned char c = theBuffer.ReadByte();
		fread(&c, 1, 1, aFP);
		if (!::isspace(c))
			aFileData[aFileDataPos++] = c;
	}	

	// Public RSA stuff
	BigInt n("D99BC76AB7B2578738E606F7");
	BigInt e("11");

	BigInt aHash = HashData(aFileData, aFileDataPos, 94);
	delete aFileData;

	BigInt aSignature(aSigStr);
	BigInt aHashTest = aSignature.ModPow(e, n);

	return aHashTest == aHash;
}

// [1051] 5D428A～5D42C4：原版的条件和公开的 1.2 版框架相同（mSkipAd、mIsRegistered、HasNewAds、Rand()%2；那里的 HasNewAds() 没有参数）
//0x5D4280
void SexyApp::PreTerminate()
{
#ifdef ZYLOM
	ZylomShowAd();
#else
	if ((!mSkipAd) &&
		((((!mIsRegistered) || (mInternetManager->HasNewAds(ADTYPE_POPUP, true))) && ((Rand()%2) == 0))))
	{
		mInternetManager->TryShowAd();
	}
#endif
}

// [1051] 原版虚表 +1A0；5D4301 呼叫 InternetManager::GetUpdateURL（5AB5A0），再以虚表 +94 呼叫 OpenURL(…, true)
//0x5D42D0
void SexyApp::OpenUpdateURL()
{
#ifdef ZYLOM
	ZylomGS_StandAlone_ShowUpdatePage();
#else
	OpenURL(mInternetManager->GetUpdateURL(), true);
#endif
	Shutdown();
}

//0x5D4370
void SexyApp::HandleCmdLineParam(const std::string& theParamName, const std::string& theParamValue)
{
	if (theParamName == "-version")
	{
		// Just print version info and then quit

		std::string aVersionString =
			"Product: " + mProdName + "\r\n" +
			"Version: " + mProductVersion + "\r\n" +
			"Build Num: " + SexyStringToString(StrFormat(_S("%d"), mBuildNum)) + "\r\n" +
			"Build Date: " + mBuildDate;

		MessageBox(NULL, aVersionString.c_str(), "Version Info", MB_ICONINFORMATION | MB_OK);
		DoExit(0);
	}
	// [1051] 5D46FF：原版多一个 "-betasite" 分支，把参数值存进 mBetaSupportSiteOverride（以 c_str() 指派）
	else if (theParamName == "-betasite")
		mBetaSupportSiteOverride = theParamValue.c_str();
	else
		SexyAppBase::HandleCmdLineParam(theParamName, theParamValue);
}

// [1051] 5D4780：原版是一整个运算式（公开版第二行结尾的分号使后两行没有作用）
//0x5D4780
std::string SexyApp::GetGameSEHInfo()
{
	char aGamesPlayedStr[16];
	sprintf(aGamesPlayedStr, "%d", mTimesPlayed);

	std::string anInfoString = SexyAppBase::GetGameSEHInfo() + 
		"Times Played: " + std::string(aGamesPlayedStr) + "\r\n" +
		"Build Num: " + StrFormat("%d", mBuildNum) + "\r\n" +
		"Build Date: " + mBuildDate + "\r\n";

	if (mReferId.length() != 0)
	{
		anInfoString +=
			"ReferId: " + mReferId + "\r\n";
	}

	return anInfoString;
}

void SexyApp::GetSEHWebParams(DefinesMap* theDefinesMap)
{
	theDefinesMap->insert(DefinesMap::value_type("username", mUserName));
	theDefinesMap->insert(DefinesMap::value_type("buildnum", StrFormat("%d", mBuildNum)));
	theDefinesMap->insert(DefinesMap::value_type("builddate", mBuildDate));
	theDefinesMap->insert(DefinesMap::value_type("referid", mReferId));	
}

// [1051] 5D4FD3～5D5000：mBetaValidate（+11Ch）为 true 时才验证（原版只有建构式 5D10E9 把它设成 false，没有地方设成 true）
//0x5D4FD0
void SexyApp::PreDisplayHook()
{
	if (mBetaValidate && !mBetaSupport->Validate())
	{
		Shutdown();
		DoExit(0);
		return;
	}
}

//0x5D5010
void SexyApp::InitPropertiesHook()
{
	// Load properties if we need to
	bool checkSig = !IsScreenSaver();
	LoadProperties("properties\\partner.xml", false, checkSig);

	// Check to see if this build is unlocked.
	if (GetBoolean("NoReg", false))
	{
		mIsRegistered = true;
		mBuildUnlocked = true;
	}

	// [1051] 5D515A～5D5187、5D537E：原版这几处经 StringToSexyString／SexyStringToString（5AFC50）转换
	mProdName = SexyStringToString(GetString("ProdName", StringToSexyString(mProdName)));
	mIsWindowed = GetBoolean("DefaultWindowed", mIsWindowed);	

	SexyString aNewTitle = GetString("Title", _S(""));
	if (aNewTitle.length() > 0)
		mTitle = aNewTitle + _S(" ") + StringToSexyString(mProductVersion);

	// [1051] 5D5468～5D546E：原版在这里呼叫 InternetManager::Init（5A9DD0）
	mInternetManager->Init();
	// [1051] 5D5473～5D549B：原版在这里建立 BetaSupport（大小 250h）
	mBetaSupport = new BetaSupport(this);

#ifdef ZYLOM
	LoadProperties();
	ZylomGS_StandAlone_Init(mZylomGameId, (char*) GetString("BUG_REPORT_TITLE").c_str(), (char*) GetString("BUG_REPORT_BODY").c_str());
#endif
}

//0x5D54E0
void SexyApp::Init()
{
	// [1051] 5D5515～5D5864：三段讯息都先以 GetString(键, 预设字串) 取得（键 UNEXPECTED_ERROR、PLEASE_HELP、
	//        FAILED_CONNECT_POPCAP），再经 SexyStringToWString（5AFCA0）指派
	SEHCatcher::mCrashMessage = SexyStringToWString(GetString("UNEXPECTED_ERROR",
		_S("An unexpected error has occured!  Pressing 'Send Report' ")
		_S("will send us helpful debugging information that may help ")
		_S("us resolve this issue in the future.\r\n\r\n")
		_S("You can also contact us directly at feedback@popcap.com.")));

	SEHCatcher::mSubmitMessage = SexyStringToWString(GetString("PLEASE_HELP",
		_S("Please help us out by providing as much information as ")
		_S("you can about this crash. Is this the first time it happened? ")
		_S("Have you used other PopCap Deluxe games successfully before? ")
		_S("Have you upgraded your drivers or any software recently that ")
		_S("may be interfering with this program?")));

	SEHCatcher::mSubmitErrorMessage = SexyStringToWString(GetString("FAILED_CONNECT_POPCAP",
		_S("Failed to connect to PopCap servers.  Please check your Internet connection.\n")
		_S("If you are on a dial-up connection, you may have to manually connect to your ISP.")));

	SEHCatcher::mSubmitHost = "www.popcap.com";

	// [1051] 5D5890～5D58C5：原版直接呼叫 OutputDebug（5AF370）
	OutputDebug(_S("Product: %s\r\n"), mProdName.c_str());
	OutputDebug(_S("BuildNum: %d\r\n"), mBuildNum);
	OutputDebug(_S("BuildDate: %s\r\n"), mBuildDate.c_str());

	// [1051] 5D58CF～5D5907：设定 JPEG2000 解码库的注册码（5D00B0 = ImageLib::SetJ2KCodecKey，全局 gJ2KCodecKey 在 6A5374）
	ImageLib::SetJ2KCodecKey("LU5OkT7!L06fiD9nMbCE9ZoJuXxgx4zcgVDd2!a1tb2uHfhRrLG5wnNySQswXqAt2h");

	SexyAppBase::Init();

	if (IsScreenSaver())	
		mSkipAd = true;	

	mTimesExecuted++;
}

// [1051] 5D59A8～5D59AF：原版以 jmp 尾呼叫 InternetManager::Update（5AB200）
//0x5D59A0
void SexyApp::UpdateFrames()
{
	SexyAppBase::UpdateFrames();

	mInternetManager->Update();
}

// 测试版 map 的 ?HandleNotifyGameMessageCommandLine@SexyApp@Sexy@@ 来自 sexyappframework:SexyApp.obj，所以定义在这个档，不是标头里的行内函数；
//        1051 的 LawnApp 主虚表与 SexyApp 主虚表的这一格都指向框架那一份空函数（539D90）。放在 OverrideWindowProc 前面是选的（照标头的宣告次序；测试版的框架目的档没有行号表，两个执行档里它都被折叠）
void SexyApp::HandleNotifyGameMessageCommandLine(const std::wstring& theUnknown)
{
	;
}

// [1051] 5D59C0（基类虚表 +188 的覆写；名字有测试版的公开符号 ?OverrideWindowProc@SexyApp@Sexy@@ 为证）：WM_COPYDATA 且 dwData 等于 mNotifyGameMessage 时
//        把内容（宽字符）交给虚表 +1A4；只要是 WM_COPYDATA 就把结果设成 1 并回传 true
//0x5D59C0
bool SexyApp::OverrideWindowProc(HWND hWnd, UINT uMsg, WPARAM wParam, LPARAM lParam, LRESULT* theResult)
{
	if (uMsg == WM_COPYDATA)
	{
		COPYDATASTRUCT* aCopyData = (COPYDATASTRUCT*) lParam;
		if (aCopyData->dwData == mNotifyGameMessage)
		{
			std::wstring aString((const wchar_t*) aCopyData->lpData, aCopyData->cbData / 2);
			HandleNotifyGameMessageCommandLine(aString);
		}
		*theResult = 1;
		return true;
	}
	return false;
}

#ifdef ZYLOM

bool SexyApp::ZylomUpdateCheckNeeded()
{
	return ZylomGS_StandAlone_UpdateCheckNeeded();
}

void SexyApp::ZylomShowAd()
{
	ZylomGS_StandAlone_ShowAd(mIsRegistered);
}

#endif