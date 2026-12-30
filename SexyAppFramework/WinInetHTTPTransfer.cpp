// [1051] 这个档是从 1.0.0.1051 的机器码写出来的（公开的 PopCap 框架没有这个类别）。原版的函数在 5AD110～5AE17D，
//        次序和这个档相同；5AD210（删除式析构）是编译器产生的。函数名、成员名与结果码的名字和测试版 1029 的 PDB 相同，参数名与区域变量名是推测的。
#include "WinInetHTTPTransfer.h"
#include "AutoCrit.h"
#include <wininet.h>

using namespace Sexy;

// [1051] 5AD1E0～5AD203：13 个字串建构之后才设这几个成员，最后才 InitializeCriticalSection
//0x5AD110
WinInetHTTPTransfer::WinInetHTTPTransfer()
{
	mThreadRunning = false;
	mFP = NULL;
	mUsingFile = false;
	mResult = RESULT_NOT_STARTED;
	InitializeCriticalSection(&mFileCritSection);
}

//0x5AD230
WinInetHTTPTransfer::~WinInetHTTPTransfer()
{
	Abort();
	while (mThreadRunning)
		Sleep(1);
	DeleteCriticalSection(&mFileCritSection);
}

// 这里没有写 SetOutputFile 两个多载的本体：测试版的类别记录有这两个宣告，但 1051 与测试版都没有它们的机器码，没有人调用，内容无从得知。
//        线索：1051 与测试版的 CRT 次序里 wfopen.obj 都在 MiscBuild 那一段载入，1051 的 L"w+b"（6733D0）排在这个档的字串里；mFP／mUsingFile 没有别的地方打开。
//        只有要重现这个次序时才需要写


















//0x5AD450
void WinInetHTTPTransfer::Get(const std::string& theURL)
{
	mSpecifiedBaseURL = "";
	mSpecifiedRelURL = theURL;
	GetHelper(theURL);
}

// 照测试版 5B0E20 的机器码写（90 字节，不用整体最佳化编译时相同）；1051 没有人呼叫它，所以没有机器码。
//        位置照测试版 PDB 里这个类别的声明次序：Get、Post、PostMultiPart、Reset…（1051 里有机器码的 13 个函数，次序和那份声明完全一样）。参数名是推测的
void WinInetHTTPTransfer::PostMultiPart(const std::string& theURL, const std::string& theParams, const std::string& theBoundary)
{
	mSpecifiedBaseURL = "";
	mSpecifiedRelURL = theURL;
	PostHelper(theURL, theParams, theBoundary.c_str());
}

// [1051] 5AD49A～5AD529：mContent 用 clear（呼叫 456130），其余八个字串用 erase；mPostContentType、mPostData 不清
//0x5AD480
void WinInetHTTPTransfer::Reset()
{
	if (mThreadRunning)
	{
		Abort();
		WaitFor();
	}

	mResult = RESULT_NOT_STARTED;
	mContent.clear();
	mExiting = false;
	mAborted = false;
	mURL.erase();
	mProto.erase();
	mUserName.erase();
	mUserPass.erase();
	mHost.erase();
	mPath.erase();
	mAction.erase();
	mUserAgent.erase();
	mContentLength = 0;
	mCurContentLength = 0;
}

//0x5AD540
void WinInetHTTPTransfer::Abort()
{
	mAborted = true;
	mExiting = true;
}

//0x5AD550
void WinInetHTTPTransfer::WaitFor()
{
	while (mTransferPending)
		Sleep(1);
}

// [1051] 5AD5E6～5AD69D：mUsingFile 时在临界区里从 mFP 读回整个档（ftell／fseek／fread），回传值也在临界区里建构
//0x5AD570
std::string WinInetHTTPTransfer::GetContent()
{
	if (mResult == RESULT_NOT_COMPLETED)
		return "";

	std::string aContent;
	if (mUsingFile)
	{
		AutoCrit anAutoCrit(&mFileCritSection);
		int aSize = ftell(mFP);
		aContent.resize(aSize);
		fseek(mFP, 0, SEEK_SET);
		fread((void*) aContent.c_str(), 1, aSize, mFP);
		return aContent;
	}

	aContent = mContent;
	return aContent;
}

// [1051] CreateThread 的执行绪入口：原版是 __cdecl、没有回传值（5AD729 是 ret），转型成 LPTHREAD_START_ROUTINE 交给 CreateThread
//0x5AD710
void WinInetHTTPTransfer::TransferThreadProcStub(void* theArg)
{
	WinInetHTTPTransfer* aTransfer = (WinInetHTTPTransfer*) theArg;
	aTransfer->TransferThreadProc();
	aTransfer->mTransferPending = false;
	aTransfer->mThreadRunning = false;
}

// 这里没有写 GetAbsURL 的本体：测试版的类别成员表有这个宣告，但 1051 与测试版都没有它的机器码，没有人调用。
//        线索：1051 的 "https://"（用到它的只有 BetaSupport::ValidateWithServer 5B25E0）排在 HTTPTransfer 的 "GET " 与本档 GetHelper 的 "GET" 之间，正是这个函数照宣告次序的位置。
//        只有要重现字串的次序时才需要写





































//0x5AD730
void WinInetHTTPTransfer::GetHelper(const std::string& theURL)
{
	PrepareTransfer(theURL);
	mAction = "GET";
	mUserAgent = "Mozilla/4.0 (compatible; Opera 4.0)";
	mPostContentType = "";
	mPostData = "";
	StartTransfer();
}

// 照测试版 5AE910 的机器码写（395 字节，不用整体最佳化编译时相同）；1051 没有人呼叫它，所以没有机器码。
//        位置的证据：1051 的 "POST"（用到它的只有 TransferThreadProc 5ADCD0）排在 GetHelper 的 "Mozilla/4.0 ..." 之后、PrepareTransfer 的 "://" 之前；
//        两个 "Content-Type: ..." 字串只有这个函数用，1051 里没有这两个字串（没人用的字串不留）。参数名是推测的
void WinInetHTTPTransfer::PostHelper(const std::string& theURL, const std::string& theParams, const char* theBoundary)
{
	PrepareTransfer(theURL);
	mAction = "POST";
	mUserAgent = "Mozilla/4.0 (compatible; Opera 4.0)";
	if (theBoundary != NULL)
		mPostContentType = "Content-Type: multipart/form-data; boundary=" + std::string(theBoundary) + "\r\n";
	else
		mPostContentType = "Content-Type: application/x-www-form-urlencoded\r\n";
	mPostData = theParams;
	StartTransfer();
}

// [1051] 拆网址：proto://user:password@host:port/path。"@"、":" 的位置用无号数比较（5ADA09 ja、5ADAA9 jae）
//0x5AD790
void WinInetHTTPTransfer::PrepareTransfer(const std::string& theURL)
{
	Reset();

	mURL = theURL;
	mExiting = false;
	mAborted = false;
	mResult = RESULT_NOT_COMPLETED;
	mContent.clear();

	int aProtoPos = mURL.find("://");
	mProto = mURL.substr(0, aProtoPos);
	if (mProto == "https")
		mPort = 443;
	else
		mPort = 80;

	if (aProtoPos == -1)
		return;

	int aSlashPos = mURL.find("/", aProtoPos + 3);
	mPath = (aSlashPos != -1) ? mURL.substr(aSlashPos) : "";
	if (aSlashPos == -1)
		aSlashPos = mURL.length();

	std::string aHostPort = mURL.substr(aProtoPos + 3, aSlashPos - aProtoPos - 3);
	std::string::size_type aColonPos = aHostPort.find(':');
	std::string::size_type aLastColonPos = aHostPort.rfind(':');
	std::string::size_type anAtPos = aHostPort.find('@');
	if (anAtPos != std::string::npos)
	{
		if ((aColonPos != std::string::npos) && (aColonPos <= anAtPos))
		{
			mUserName = aHostPort.substr(0, aColonPos);
			mUserPass = aHostPort.substr(aColonPos + 1, anAtPos - aColonPos - 1);
		}
		else
			Fail(RESULT_INVALID_ADDR);

		if ((aLastColonPos != std::string::npos) && (aLastColonPos != aColonPos))
		{
			if (aLastColonPos < anAtPos)
				Fail(RESULT_INVALID_ADDR);
			else
			{
				mPort = atoi(aHostPort.substr(aLastColonPos + 1).c_str());
				mHost = aHostPort.substr(anAtPos + 1, aLastColonPos - anAtPos - 1);
			}
		}
		else
			mHost = aHostPort.substr(anAtPos + 1);
	}
	else
	{
		if (aLastColonPos != aColonPos)
			Fail(RESULT_INVALID_ADDR);
		else if (aColonPos != std::string::npos)
		{
			mHost = aHostPort.substr(0, aColonPos);
			mPort = atoi(aHostPort.substr(aColonPos + 1).c_str());
		}
		else
			mHost = aHostPort;
	}
}

//0x5ADC70
void WinInetHTTPTransfer::StartTransfer()
{
	if (mResult == RESULT_NOT_COMPLETED)
	{
		mTransferPending = true;
		mThreadRunning = true;

		DWORD aThreadId;
		HANDLE aThread = CreateThread(NULL, 0, (LPTHREAD_START_ROUTINE) TransferThreadProcStub, this, 0, &aThreadId);
		if (aThread == NULL)
		{
			mTransferPending = false;
			mThreadRunning = false;
			mResult = RESULT_INTERNAL_ERROR;
			return;
		}
		CloseHandle(aThread);
	}
}

// [1051] 状态机：0 InternetOpenA、1 InternetConnectA、2 HttpOpenRequestA／HttpSendRequestA／HttpQueryInfoA、其余 InternetReadFile。
//        三个句柄放在阵列里，结束时由后往前关（5AE0D3～5AE0E6）。HttpQueryInfoA 取到的内容长度原版没有用
//0x5ADCD0
void WinInetHTTPTransfer::TransferThreadProc()
{
	HINTERNET aHandles[3] = { NULL };
	int aState = 0;
	char aBuffer[1024];

	while ((!mAborted) && (!mExiting))
	{
		switch (aState)
		{
		case 0:
			aHandles[0] = InternetOpenA(mUserAgent.c_str(), INTERNET_OPEN_TYPE_PRECONFIG, NULL, NULL, 0);
			if (aHandles[0] == NULL)
				mAborted = true;
			aState = 1;
			break;

		case 1:
			aHandles[1] = InternetConnectA(aHandles[0], mHost.c_str(), (INTERNET_PORT) mPort, mUserName.c_str(), mUserPass.c_str(), INTERNET_SERVICE_HTTP, INTERNET_FLAG_NO_CACHE_WRITE, 0);
			if (aHandles[1] == NULL)
				mAborted = true;
			aState = 2;
			break;

		case 2:
			{
				DWORD aFlags = INTERNET_FLAG_NO_CACHE_WRITE | INTERNET_FLAG_IGNORE_REDIRECT_TO_HTTP | INTERNET_FLAG_IGNORE_REDIRECT_TO_HTTPS;
				if (mProto == "https")
					aFlags |= INTERNET_FLAG_SECURE;

				aHandles[2] = HttpOpenRequestA(aHandles[1], mAction.c_str(), mPath.c_str(), NULL, NULL, NULL, aFlags, 0);
				if (aHandles[2] == NULL)
				{
					mAborted = true;
					break;
				}

				BOOL aSent;
				if (mAction == "POST")
					aSent = HttpSendRequestA(aHandles[2], mPostContentType.c_str(), mPostContentType.length(), (LPVOID) mPostData.c_str(), mPostData.length());
				else
					aSent = HttpSendRequestA(aHandles[2], NULL, 0, NULL, 0);
				if (!aSent)
				{
					mExiting = true;
					mResult = RESULT_HTTP_ERROR;
					break;
				}

				DWORD aValue = 0;
				DWORD aSize = sizeof(DWORD);
				DWORD anIndex = 0;
				if (!HttpQueryInfoA(aHandles[2], HTTP_QUERY_STATUS_CODE | HTTP_QUERY_FLAG_NUMBER, &aValue, &aSize, &anIndex))
					mAborted = true;

				if (aValue == 404)
					Fail(RESULT_NOT_FOUND);
				else if (aValue != 200)
					Fail(RESULT_HTTP_ERROR);

				if (mExiting)
					break;

				aSize = sizeof(DWORD);
				anIndex = 0;
				HttpQueryInfoA(aHandles[2], HTTP_QUERY_CONTENT_LENGTH | HTTP_QUERY_FLAG_NUMBER, &aValue, &aSize, &anIndex);
				mContentLength = 0;
				mCurContentLength = 0;
				aState = 3;
			}
			break;

		default:
			{
				DWORD aBytesRead = sizeof(aBuffer);
				if (!InternetReadFile(aHandles[2], aBuffer, sizeof(aBuffer), &aBytesRead))
				{
					Fail(RESULT_DISCONNECTED);
					break;
				}

				if (aBytesRead == 0)
				{
					mExiting = true;
					break;
				}

				if ((mFP != NULL) && (mUsingFile))
				{
					EnterCriticalSection(&mFileCritSection);
					if (fwrite(aBuffer, 1, aBytesRead, mFP) != aBytesRead)
					{
						Fail(RESULT_INTERNAL_ERROR);
						LeaveCriticalSection(&mFileCritSection);
					}
					else
					{
						fflush(mFP);
						LeaveCriticalSection(&mFileCritSection);
					}
				}
				else
				{
					mContent += std::string(aBuffer, aBytesRead);
				}
			}
			break;
		}
	}

	for (int i = 2; i >= 0; i--)
	{
		if (aHandles[i] != NULL)
			InternetCloseHandle(aHandles[i]);
	}

	if (mAborted)
		Fail(RESULT_ABORTED);
	else if (mResult == RESULT_NOT_COMPLETED)
		mResult = RESULT_DONE;

	EnterCriticalSection(&mFileCritSection);
	if (mFP != NULL)
		fclose(mFP);
	mFP = NULL;
	mUsingFile = false;
	LeaveCriticalSection(&mFileCritSection);
}

//0x5AE170
void WinInetHTTPTransfer::Fail(EResult theResult)
{
	mResult = theResult;
	mExiting = true;
}
