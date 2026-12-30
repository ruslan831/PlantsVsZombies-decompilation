// [1051] 公开的 PopCap 框架没有这个模块，这个档照 1051 的机器码写成：原版的函数在 5B18B0～5B386B，次序和这个档相同；5B1A50（删除式析构）是编译器产生的。
//        1051 里没有的七个函数照测试版 0.9.9.1029 的机器码写。类别、函数与成员的名字见 BetaSupport.h 开头；参数与区域变数的名字是推测的。
#include "BetaSupport.h"
#include "SexyApp.h"
#include "..\Crypt\md5.h"
#include <process.h>

using namespace Sexy;

// [1051] 6A9EA9：游戏的 LawnApp.cpp 定义的全域变数（原版 44AFCC、44B5E8、44C213 与这里的 5B1FA0、5B236B 都读它）
extern bool gIsPartnerBuild;

// [1051] 5B1972～5B1987：成员的建构之后才设这几个成员；字型的高度是 -MulDiv(点数, 96, 72)（原版没有用 GetDC 取到的 DC）。
//        原版每次都先呼叫 MulDiv、再推 CreateFontA 的参数（5B199F、5B19C9、5B19F2），所以高度先存进区域变数
//0x5B18B0
BetaSupport::BetaSupport(SexyApp* theApp)
{
	mApp = theApp;
	mPeriodCount = 0;
	mTextHWnd = NULL;
	mAborted = false;
	mDialogClosed = true;
	mHWnd = NULL;

	HWND aDesktopWnd = GetDesktopWindow();
	HDC aDC = GetDC(aDesktopWnd);
	int aHeight = -MulDiv(8, 96, 72);
	mDialogFont = CreateFontA(aHeight, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE, ANSI_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, DEFAULT_QUALITY, DEFAULT_PITCH | FF_DONTCARE, "Tahoma");
	aHeight = -MulDiv(8, 96, 72);
	mItalicsFont = CreateFontA(aHeight, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE, ANSI_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, DEFAULT_QUALITY, DEFAULT_PITCH | FF_DONTCARE, "Arial");
	aHeight = -MulDiv(10, 96, 72);
	mBoldFont = CreateFontA(aHeight, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE, ANSI_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, DEFAULT_QUALITY, DEFAULT_PITCH | FF_DONTCARE, "Tahoma");
	ReleaseDC(aDesktopWnd, aDC);

	mValidated = false;
}

//0x5B1A70
BetaSupport::~BetaSupport()
{
	if (mHWnd != NULL)
	{
		WaitForDialogClose();
		DestroyWindow(mHWnd);
		mHWnd = NULL;
	}

	DeleteObject(mDialogFont);
	DeleteObject(mItalicsFont);
	DeleteObject(mBoldFont);
	WaitForDialogClose();
}

// [1051] 把视窗放到工作区：水平置中，垂直方向原版乘的常数是 -0.382（6792D8），再从 top 减掉（5B1C02～5B1C19）
//0x5B1BC0
void BetaSupport::PositionDialog(HWND theWindow)
{
	RECT aWorkArea;
	SystemParametersInfoA(SPI_GETWORKAREA, 0, &aWorkArea, 0);

	RECT aRect;
	GetWindowRect(theWindow, &aRect);
	int aWidth = aRect.right - aRect.left;
	int aHeight = aRect.bottom - aRect.top;

	MoveWindow(theWindow, aWorkArea.left + (aWorkArea.right - aWorkArea.left - aWidth) / 2,
		aWorkArea.top - (int) ((aWorkArea.bottom - aWorkArea.top - aHeight) * -0.382), aWidth, aHeight, FALSE);
}

//0x5B1C40
void BetaSupport::WaitForDialogClose()
{
	MSG aMsg;
	while (!mDialogClosed)
	{
		if (GetMessageA(&aMsg, NULL, 0, 0) <= 0)
			break;

		if (!IsDialogMessageA(mHWnd, &aMsg))
		{
			TranslateMessage(&aMsg);
			DispatchMessageA(&aMsg);
		}
	}
}

// [1051] "ValidateWindow" 的视窗程序（5B2BBB 取它的位址）。0 号计时器：传输结束就结束讯息回圈；1 号计时器：更新 "Please Wait" 的点
//0x5B1CB0
LRESULT CALLBACK BetaSupport::ValidateWindowProc(HWND hWnd, UINT uMsg, WPARAM wParam, LPARAM lParam)
{
	BetaSupport* aBetaSupport = (BetaSupport*) GetWindowLongA(hWnd, GWL_USERDATA);

	switch (uMsg)
	{
	case WM_CLOSE:
		aBetaSupport->mWinInetHTTPTransfer.Abort();
		return 0;

	case WM_COMMAND:
		if (LOWORD(wParam) == IDCANCEL)
		{
			aBetaSupport->mWinInetHTTPTransfer.Abort();
			aBetaSupport->mAborted = true;
		}
		break;

	case WM_TIMER:
		if (aBetaSupport != NULL)
		{
			if (wParam == 0)
			{
				if ((aBetaSupport->mWinInetHTTPTransfer.GetResultCode() != WinInetHTTPTransfer::RESULT_NOT_COMPLETED) && (aBetaSupport->mWinInetHTTPTransfer.GetResultCode() != WinInetHTTPTransfer::RESULT_NOT_STARTED))
					aBetaSupport->mDialogClosed = true;
			}
			else if (wParam == 1)
			{
				aBetaSupport->mPeriodCount++;

				std::string aText = "Please Wait";
				for (int i = 0; i < aBetaSupport->mPeriodCount % 10; i++)
					aText += " .";
				SetWindowTextA(aBetaSupport->mTextHWnd, aText.c_str());
			}
		}
		break;
	}

	return DefWindowProcA(hWnd, uMsg, wParam, lParam);
}

// [1051] "LoginWindow" 的视窗程序（5B2328 取它的位址）。WM_PAINT 画两个标签、一条分隔线与说明文字（gIsPartnerBuild 决定哪一段）
//0x5B1E20
LRESULT CALLBACK BetaSupport::LoginWindowProc(HWND hWnd, UINT uMsg, WPARAM wParam, LPARAM lParam)
{
	BetaSupport* aBetaSupport = (BetaSupport*) GetWindowLongA(hWnd, GWL_USERDATA);

	switch (uMsg)
	{
	case WM_PAINT:
		{
			RECT aClientRect;
			GetClientRect(hWnd, &aClientRect);

			PAINTSTRUCT aPaintStruct;
			BeginPaint(hWnd, &aPaintStruct);

			HGDIOBJ anOldFont = SelectObject(aPaintStruct.hdc, aBetaSupport->mDialogFont);
			SetBkMode(aPaintStruct.hdc, TRANSPARENT);
			SetTextColor(aPaintStruct.hdc, RGB(0, 0, 0));
			// [1051] 5B1EEF～5B1F28：原版的 strlen 是展开的回圈（没有折成常数），所以字串先放进指标变数
			const char* aLabel = "Email Address";
			TextOutA(aPaintStruct.hdc, 6, 8, aLabel, strlen(aLabel));
			aLabel = "Password";
			TextOutA(aPaintStruct.hdc, 6, 53, aLabel, strlen(aLabel));

			SelectObject(aPaintStruct.hdc, aBetaSupport->mItalicsFont);
			HBRUSH aBrush = CreateSolidBrush(RGB(0x71, 0x73, 0x97));
			RECT aLineRect = { 4, 98, aClientRect.right - 4, 99 };
			FillRect(aPaintStruct.hdc, &aLineRect, aBrush);
			DeleteObject(aBrush);

			SetTextColor(aPaintStruct.hdc, RGB(0x68, 0x1E, 0x1E));
			RECT aTextRect = { 8, 108, 294, 300 };
			if (gIsPartnerBuild)
				DrawTextA(aPaintStruct.hdc, "This product is intended only for authorized members of\nthe PopCap Partner/Press program.\n", -1, &aTextRect, 0);
			else
				DrawTextA(aPaintStruct.hdc, "This product is intended only for authorized members of\nthe PopCap Beta program.  Any unauthorized distribution\nshould be reported to betaprogram@popcap.com.", -1, &aTextRect, 0);

			SelectObject(aPaintStruct.hdc, anOldFont);
			EndPaint(hWnd, &aPaintStruct);
		}
		break;

	case WM_CLOSE:
		aBetaSupport->mAborted = true;
		aBetaSupport->mDialogClosed = true;
		break;

	case WM_COMMAND:
		if (LOWORD(wParam) == IDOK)
		{
			if (GetFocus() == aBetaSupport->mNameHWnd)
				SetFocus(aBetaSupport->mPasswordHWnd);
			else
				aBetaSupport->mDialogClosed = true;
		}
		else if (LOWORD(wParam) == IDCANCEL)
		{
			aBetaSupport->mAborted = true;
			aBetaSupport->mDialogClosed = true;
		}
		break;
	}

	return DefWindowProcA(hWnd, uMsg, wParam, lParam);
}

// 照测试版 5B8790 的机器码写（单独编 MiscBuild 对测试版逐条相同）；1051 没有人呼叫它，所以没有机器码。
//        1051 的证据：只有它与 SexyApp.cpp 用的长字串 "Failed to connect to PopCap servers. ... ISP."，1051 把这个字串排在
//        LoginWindowProc 的字串（"This product is intended ..."）之后、ReadFromRegistry 的 "Software\\PopCap\\Beta" 之前（6748E0），也就是这个档的这个位置；
//        没有这个函数时，这个字串会排在 SexyApp.cpp 那一段。"SubmitDemoBufferWindow" 的视窗程序：0 号计时器在传输失败时问要不要重试
LRESULT CALLBACK BetaSupport::SubmitWindowProc(HWND hWnd, UINT uMsg, WPARAM wParam, LPARAM lParam)
{
	BetaSupport* aBetaSupport = (BetaSupport*) GetWindowLongA(hWnd, GWL_USERDATA);

	switch (uMsg)
	{
	case WM_CLOSE:
		aBetaSupport->mWinInetHTTPTransfer.Abort();
		return 0;

	case WM_COMMAND:
		if (LOWORD(wParam) == IDCANCEL)
			aBetaSupport->mWinInetHTTPTransfer.Abort();
		break;

	case WM_TIMER:
		if (wParam == 0)
		{
			if ((aBetaSupport->mWinInetHTTPTransfer.GetResultCode() != WinInetHTTPTransfer::RESULT_NOT_COMPLETED) && (aBetaSupport->mWinInetHTTPTransfer.GetResultCode() != WinInetHTTPTransfer::RESULT_NOT_STARTED))
			{
				if ((aBetaSupport->mWinInetHTTPTransfer.GetResultCode() != WinInetHTTPTransfer::RESULT_DONE) && (aBetaSupport->mWinInetHTTPTransfer.GetResultCode() != WinInetHTTPTransfer::RESULT_ABORTED))
				{
					aBetaSupport->mWinInetHTTPTransfer.Reset();

					int aResult = 0;
					if (!aBetaSupport->mApp->mPlayingDemoBuffer)
						aResult = MessageBoxA(hWnd, "Failed to connect to PopCap servers.  Please check your Internet connection.\nIf you are on a dial-up connection, you may have to manually connect to your ISP.", "Connection Failed", MB_RETRYCANCEL);
					aBetaSupport->mApp->DemoSyncInt(&aResult);

					if (aResult == IDRETRY)
					{
						_beginthread(SubmitDemoBufferThreadStub, 0, aBetaSupport);
						return 0;
					}
				}

				aBetaSupport->mDialogClosed = true;
				ShowWindow(hWnd, SW_HIDE);
			}
		}
		else if (wParam == 1)
		{
			aBetaSupport->mPeriodCount++;

			std::string aText = "Please Wait";
			for (int i = 0; i < aBetaSupport->mPeriodCount % 10; i++)
				aText += " .";
			SetWindowTextA(aBetaSupport->mTextHWnd, aText.c_str());
		}
		break;
	}

	return DefWindowProcA(hWnd, uMsg, wParam, lParam);
}

// [1051] 从 HKEY_CURRENT_USER\Software\PopCap\Beta 读 "Name"、"Password"；播放示范档时不读
//0x5B2040
void BetaSupport::ReadFromRegistry()
{
	if (mApp->mPlayingDemoBuffer)
		return;

	HKEY aKey;
	if (RegOpenKeyExA(HKEY_CURRENT_USER, "Software\\PopCap\\Beta", 0, KEY_READ, &aKey) == ERROR_SUCCESS)
	{
		char aBuffer[256] = { 0 };
		DWORD aType;
		DWORD aSize = 256;
		if (RegQueryValueExA(aKey, "Name", NULL, &aType, (BYTE*) aBuffer, &aSize) == ERROR_SUCCESS)
		{
			aBuffer[aSize] = 0;
			mName = aBuffer;
		}

		aSize = 256;
		if (RegQueryValueExA(aKey, "Password", NULL, &aType, (BYTE*) aBuffer, &aSize) == ERROR_SUCCESS)
		{
			aBuffer[aSize] = 0;
			mPassword = aBuffer;
		}

		RegCloseKey(aKey);
	}
}

// [1051] 写回同一个机码（类别字串 "Key"，5B2199）；值的长度不含结尾的 0
//0x5B2170
void BetaSupport::WriteToRegistry()
{
	if (mApp->mPlayingDemoBuffer)
		return;

	HKEY aKey;
	DWORD aDisposition;
	if (RegCreateKeyExA(HKEY_CURRENT_USER, "Software\\PopCap\\Beta", 0, "Key", REG_OPTION_NON_VOLATILE, KEY_ALL_ACCESS, NULL, &aKey, &aDisposition) == ERROR_SUCCESS)
	{
		RegSetValueExA(aKey, "Name", 0, REG_SZ, (const BYTE*) mName.c_str(), mName.length());
		RegSetValueExA(aKey, "Password", 0, REG_SZ, (const BYTE*) mPassword.c_str(), mPassword.length());
		RegCloseKey(aKey);
	}
}

// 照测试版 5B2640 的机器码写（单独编 MiscBuild 对测试版逐条相同）；1051 没有人呼叫它，所以没有机器码。
//        用分段表单把使用者名称、产品、版本、组建、示范档（mDemoUploadFile）与 StoreDataLog 收集的各个记录送到
//        https://<主机>/beta_demoupload.php（写法和 SEHCatcher::SubmitReportThread 相同）。位置照测试版 PDB 的类别声明次序（WriteToRegistry 之后）
void BetaSupport::SubmitDemoBufferThread()
{
	std::string aSeperator = "---------------------------7d3e1f30eec";
	std::string aProdName = (mApp->mBetaSupportProdNameOverride.length() != 0) ? mApp->mBetaSupportProdNameOverride : mApp->mProdName;

	std::string aContent =
		"--" + aSeperator + "\r\n"
		"Content-Disposition: form-data; name=\"username\"\r\n" +
		"\r\n" +
		mApp->mUserName + "\r\n" +

		"--" + aSeperator + "\r\n"
		"Content-Disposition: form-data; name=\"prod\"\r\n" +
		"\r\n" +
		aProdName + "\r\n" +

		"--" + aSeperator + "\r\n"
		"Content-Disposition: form-data; name=\"version\"\r\n" +
		"\r\n" +
		mApp->mProductVersion + "\r\n" +

		"--" + aSeperator + "\r\n"
		"Content-Disposition: form-data; name=\"buildnum\"\r\n" +
		"\r\n" +
		StrFormat("%d", mApp->mBuildNum) + "\r\n" +

		"--" + aSeperator + "\r\n"
		"Content-Disposition: form-data; name=\"builddate\"\r\n" +
		"\r\n" +
		mApp->mBuildDate + "\r\n" +

		"--" + aSeperator + "\r\n"
		"Content-Disposition: form-data; name=\"timesplayed\"\r\n" +
		"\r\n" +
		StrFormat("%d", mApp->mTimesPlayed) + "\r\n";

	// 测试版 5B31D6～5B31E6：长度是 0 时 je（!= 0；写成 > 0 编出来是 jbe）。两支都读一次档（测试版两支各自 call ReadBufferFromFile）
	Buffer aBuffer;
	if (mDemoUploadFile.length() != 0)
	{
		mApp->ReadBufferFromFile(mDemoUploadFile, &aBuffer, true);

		aContent +=
			"--" + aSeperator + "\r\n"
			"Content-Disposition: form-data; name=\"demofile\"; filename=\"popcap.dmo\"\r\n" +
			"Content-Type: application/octet-stream\r\n" +
			"\r\n";

		aContent.insert(aContent.end(), (char*) aBuffer.GetDataPtr(), (char*) aBuffer.GetDataPtr() + aBuffer.GetDataLen());

		aContent += "\r\n";
	}
	else
	{
		mApp->ReadBufferFromFile(mDemoUploadFile, &aBuffer, true);

		aContent +=
			"--" + aSeperator + "\r\n"
			"Content-Disposition: form-data; name=\"demofile\"; filename=\"popcap.dmo\"\r\n" +
			"Content-Type: application/octet-stream\r\n" +
			"\r\n\r\n";
	}

	int aDataLogNum = 0;
	std::map<std::string, Buffer>::iterator anItr = mDataLogs.begin();
	while (anItr != mDataLogs.end())
	{
		// 缓冲区是 14～27 位元组时和测试版逐条相同（12、13、28、32、256 都不同）；取 16：框架的 ResourceManager、SexyApp 用 "%d" 时也是 char[16]
		char aLogNumStr[16];
		sprintf(aLogNumStr, "%d", aDataLogNum);

		const Buffer& aDataLog = anItr->second;

		aContent +=
			"--" + aSeperator + "\r\n"
			"Content-Disposition: form-data; name=\"datalogname" + std::string(aLogNumStr) + "\"\r\n" +
			"\r\n" +
			anItr->first + "\r\n";

		aContent +=
			"--" + aSeperator + "\r\n"
			"Content-Disposition: form-data; name=\"datalogdata" + std::string(aLogNumStr) + "\"; filename=\"" + anItr->first + "\"\r\n" +
			"Content-Type: application/octet-stream\r\n" +
			"\r\n";

		aContent.insert(aContent.end(), (char*) aDataLog.GetDataPtr(), (char*) aDataLog.GetDataPtr() + aDataLog.GetDataLen());

		aContent += "\r\n";

		aDataLogNum++;
		++anItr;
	}

	aContent += "--" + aSeperator + "--\r\n";

	mWinInetHTTPTransfer.PostMultiPart(std::string("https://") + GetBetaSiteDomainName() + "/beta_demoupload.php", aContent, aSeperator);
}

// 照测试版 5B3DB0 的机器码写（_beginthread 的进入点；单独编 MiscBuild 对测试版逐条相同）；1051 没有人呼叫它，所以没有机器码
void BetaSupport::SubmitDemoBufferThreadStub(void* theArg)
{
	((BetaSupport*) theArg)->SubmitDemoBufferThread();
}

// 照测试版 5B8970 的机器码写（单独编 MiscBuild 对测试版逐条相同）；1051 没有人呼叫它，所以没有机器码。开 "SubmitDemoBufferWindow"、
//        另开执行绪上传（上传的是录制中的示范档时先 WriteDemoBuffer）。视窗与按钮的位置和 ValidateWithServer 的验证视窗几乎相同（文字框 x 是 24、按钮不是预设按钮、没有置中）
bool BetaSupport::SubmitDemoBuffer()
{
	if (mDemoUploadFile == mApp->mDemoFileName)
		mApp->WriteDemoBuffer();

	mDialogClosed = false;
	mAborted = false;
	mPeriodCount = 0;

	WNDCLASSA aWndClass;
	aWndClass.style = 0;
	aWndClass.cbClsExtra = 0;
	aWndClass.cbWndExtra = 0;
	aWndClass.hbrBackground = CreateSolidBrush(GetSysColor(COLOR_BTNFACE));
	aWndClass.hCursor = LoadCursorA(NULL, IDC_ARROW);
	aWndClass.hIcon = LoadIconA(NULL, IDI_HAND);
	aWndClass.hInstance = gHInstance;
	aWndClass.lpfnWndProc = SubmitWindowProc;
	aWndClass.lpszClassName = "SubmitDemoBufferWindow";
	aWndClass.lpszMenuName = NULL;
	RegisterClassA(&aWndClass);

	RECT aRect = { 0, 0, 240, 64 };
	AdjustWindowRect(&aRect, WS_POPUP | WS_CLIPCHILDREN | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX, FALSE);
	mHWnd = CreateWindowExA(0, "SubmitDemoBufferWindow", "Submitting Log",
		WS_POPUP | WS_CLIPCHILDREN | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX, 64, 64, aRect.right - aRect.left, aRect.bottom - aRect.top, NULL, NULL, gHInstance, NULL);
	SetWindowLongA(mHWnd, GWL_USERDATA, (LONG) this);
	SetTimer(mHWnd, 0, 20, NULL);
	SetTimer(mHWnd, 1, 1000, NULL);

	mTextHWnd = CreateWindowExA(0, "EDIT", "Please Wait", WS_CHILD | WS_VISIBLE | ES_READONLY, 24, 10, 224, 24, mHWnd, NULL, gHInstance, NULL);
	SendMessageA(mTextHWnd, WM_SETFONT, (WPARAM) mBoldFont, 0);
	HWND anAbortButton = CreateWindowExA(0, "BUTTON", "Abort", WS_CHILD | WS_VISIBLE, 72, 36, 96, 22, mHWnd, (HMENU) IDCANCEL, gHInstance, NULL);
	SendMessageA(anAbortButton, WM_SETFONT, (WPARAM) mDialogFont, 0);

	ShowWindow(mHWnd, SW_SHOWNORMAL);
	mWinInetHTTPTransfer.Reset();
	_beginthread(SubmitDemoBufferThreadStub, 0, this);

	return !mAborted;
}

// [1051] 验证用的主机：命令列 -betasite 的值（SexyApp 的 +648），没有就用 "beta.popcap.com"
//0x5B2230
std::string BetaSupport::GetBetaSiteDomainName()
{
	if (mApp->mBetaSupportSiteOverride.length() != 0)
		return mApp->mBetaSupportSiteOverride;
	else
		return "beta.popcap.com";
}

// [1051] 登入对话框：回传 false 表示使用者取消。播放示范档时不开视窗，直接从示范档取结果
//0x5B2280
bool BetaSupport::GetLoginInfo()
{
	mAborted = false;
	mDialogClosed = false;

	if (mApp->mPlayingDemoBuffer)
	{
		bool aCancelled = false;
		mApp->DemoSyncBool(&aCancelled);
		return !aCancelled;
	}

	ReadFromRegistry();

	// [1051] 5B22DD～5B2338：lpfnWndProc、lpszClassName、lpszMenuName 在 hInstance 之后才存
	WNDCLASSA aWndClass;
	aWndClass.style = 0;
	aWndClass.cbClsExtra = 0;
	aWndClass.cbWndExtra = 0;
	aWndClass.hbrBackground = CreateSolidBrush(GetSysColor(COLOR_BTNFACE));
	aWndClass.hCursor = LoadCursorA(NULL, IDC_ARROW);
	aWndClass.hIcon = LoadIconA(NULL, IDI_QUESTION);
	aWndClass.hInstance = gHInstance;
	aWndClass.lpfnWndProc = LoginWindowProc;
	aWndClass.lpszClassName = "LoginWindow";
	aWndClass.lpszMenuName = NULL;
	RegisterClassA(&aWndClass);

	RECT aRect = { 0, 0, 306, 162 };
	AdjustWindowRect(&aRect, WS_POPUP | WS_CLIPCHILDREN | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX, FALSE);
	mHWnd = CreateWindowExA(0, "LoginWindow", gIsPartnerBuild ? "Partner/Press Preview Login" : "PopCap Beta Login...",
		WS_POPUP | WS_CLIPCHILDREN | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX, 64, 64, aRect.right - aRect.left, aRect.bottom - aRect.top, NULL, NULL, gHInstance, NULL);
	SetWindowLongA(mHWnd, GWL_USERDATA, (LONG) this);
	SetTimer(mHWnd, 0, 20, NULL);
	SetTimer(mHWnd, 1, 1000, NULL);

	mNameHWnd = CreateWindowExA(WS_EX_CLIENTEDGE, "EDIT", mName.c_str(), WS_CHILD | WS_VISIBLE | WS_BORDER | WS_TABSTOP, 6, 20, 204, 22, mHWnd, NULL, gHInstance, NULL);
	SendMessageA(mNameHWnd, WM_SETFONT, (WPARAM) mDialogFont, 0);
	mPasswordHWnd = CreateWindowExA(WS_EX_CLIENTEDGE, "EDIT", mPassword.c_str(), WS_CHILD | WS_VISIBLE | WS_BORDER | WS_TABSTOP | ES_PASSWORD, 6, 65, 204, 22, mHWnd, NULL, gHInstance, NULL);
	SendMessageA(mPasswordHWnd, WM_SETFONT, (WPARAM) mDialogFont, 0);
	HWND aLoginButton = CreateWindowExA(0, "BUTTON", "Login", WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_DEFPUSHBUTTON, 222, 6, 72, 20, mHWnd, (HMENU) IDOK, gHInstance, NULL);
	SendMessageA(aLoginButton, WM_SETFONT, (WPARAM) mDialogFont, 0);
	HWND aCancelButton = CreateWindowExA(0, "BUTTON", "Cancel", WS_CHILD | WS_VISIBLE | WS_TABSTOP, 222, 32, 72, 20, mHWnd, (HMENU) IDCANCEL, gHInstance, NULL);
	SendMessageA(aCancelButton, WM_SETFONT, (WPARAM) mDialogFont, 0);

	PositionDialog(mHWnd);
	if (mPassword.length() > 0)
		SetFocus(aLoginButton);
	else
		SetFocus(mNameHWnd);
	ShowWindow(mHWnd, SW_SHOWNORMAL);
	WaitForDialogClose();

	if (!mAborted)
	{
		char aBuffer[256];
		GetWindowTextA(mNameHWnd, aBuffer, 256);
		mName = aBuffer;
		GetWindowTextA(mPasswordHWnd, aBuffer, 256);
		mPassword = aBuffer;
	}

	DestroyWindow(mHWnd);
	mHWnd = NULL;

	mApp->DemoSyncBool(&mAborted);
	return !mAborted;
}

// [1051] 向伺服器验证：密码取 MD5（十六进位小写），以 https://<主机>/beta_validate.php?prod=…&version=…&username=…&pass=… 下载，
//        下载时开 "ValidateWindow"。回应的第一行是 "SUCCEEDED" 或 "FAILED"，其后各行是 ":ERROR"、":UPDATEURL"、":COMMENTURL" 加一个空格与值
//0x5B25E0
bool BetaSupport::ValidateWithServer()
{
	mDialogClosed = false;
	mAborted = false;

	MD5Context aContext;
	MD5Init(&aContext);
	MD5Update(&aContext, (unsigned char*) mPassword.c_str(), mPassword.length());
	unsigned char aDigest[16];
	MD5Final(aDigest, &aContext);

	std::string aPasswordHash;
	for (int i = 0; i < 16; i++)
		aPasswordHash += StrFormat("%02x", aDigest[i]);

	std::string aProdName = (mApp->mBetaSupportProdNameOverride.length() != 0) ? mApp->mBetaSupportProdNameOverride : mApp->mProdName;
	std::string aURL = std::string("https://") + GetBetaSiteDomainName() + "/beta_validate.php?prod=" + URLEncode(aProdName) +
		"&version=" + mApp->mProductVersion + "&username=" + URLEncode(mName) + "&pass=" + URLEncode(aPasswordHash);
	mWinInetHTTPTransfer.Get(aURL);

	WNDCLASSA aWndClass;
	aWndClass.style = 0;
	aWndClass.cbClsExtra = 0;
	aWndClass.cbWndExtra = 0;
	aWndClass.hbrBackground = CreateSolidBrush(GetSysColor(COLOR_BTNFACE));
	aWndClass.hCursor = LoadCursorA(NULL, IDC_ARROW);
	aWndClass.hIcon = LoadIconA(NULL, IDI_ASTERISK);
	aWndClass.hInstance = gHInstance;
	aWndClass.lpfnWndProc = ValidateWindowProc;
	aWndClass.lpszClassName = "ValidateWindow";
	aWndClass.lpszMenuName = NULL;
	RegisterClassA(&aWndClass);

	RECT aRect = { 0, 0, 240, 64 };
	AdjustWindowRect(&aRect, WS_POPUP | WS_CLIPCHILDREN | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX, FALSE);
	mHWnd = CreateWindowExA(0, "ValidateWindow", "Validating Beta",
		WS_POPUP | WS_CLIPCHILDREN | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX, 64, 64, aRect.right - aRect.left, aRect.bottom - aRect.top, NULL, NULL, gHInstance, NULL);
	SetWindowLongA(mHWnd, GWL_USERDATA, (LONG) this);
	SetTimer(mHWnd, 0, 20, NULL);
	SetTimer(mHWnd, 1, 1000, NULL);

	mTextHWnd = CreateWindowExA(0, "EDIT", "Please Wait", WS_CHILD | WS_VISIBLE | ES_READONLY, 20, 10, 224, 24, mHWnd, NULL, gHInstance, NULL);
	SendMessageA(mTextHWnd, WM_SETFONT, (WPARAM) mBoldFont, 0);
	HWND anAbortButton = CreateWindowExA(0, "BUTTON", "Abort", WS_CHILD | WS_VISIBLE | BS_DEFPUSHBUTTON, 72, 36, 96, 22, mHWnd, (HMENU) IDCANCEL, gHInstance, NULL);
	SendMessageA(anAbortButton, WM_SETFONT, (WPARAM) mDialogFont, 0);

	PositionDialog(mHWnd);
	ShowWindow(mHWnd, SW_SHOWNORMAL);
	WaitForDialogClose();

	DestroyWindow(mHWnd);
	mHWnd = NULL;

	if (mWinInetHTTPTransfer.GetResultCode() == WinInetHTTPTransfer::RESULT_DONE)
	{
		std::string aContent = mWinInetHTTPTransfer.GetContent();
		Buffer aBuffer;
		aBuffer.SetData((uchar*) aContent.c_str(), aContent.length());

		std::string aResult = aBuffer.ReadLine();
		bool aBadLine = false;
		std::string anError;
		std::string anUpdateURL;
		while (!aBuffer.AtEnd())
		{
			std::string aLine = aBuffer.ReadLine();
			std::string aValue;
			int aSpacePos = aLine.find(' ');
			if (aSpacePos != -1)
			{
				aValue = aLine.substr(aSpacePos + 1);
				aLine = aLine.substr(0, aSpacePos);
			}

			if (aLine == ":ERROR")
				anError = aValue;
			else if (aLine == ":UPDATEURL")
				anUpdateURL = aValue;
			else if (aLine == ":COMMENTURL")
				mBetaCommentURL = aValue;
			else if (aLine.length() > 0)
				aBadLine = true;
		}

		// [1051] 5B3061～5B306D：第一个比较的结果先成为 bool（sete）再测试，所以写成具名的 bool
		bool aSucceeded = aResult == "SUCCEEDED";
		// 整个条件先存成具名的 bool：指令相同（跳转串接），但这样写时（推测后面的程式因此较热），
		//        return true 清理路径最后几个字串解构才会和 1051（5B3701～5B3730）一样内联
		bool aParseFailed = ((!aSucceeded) && (aResult != "FAILED")) || (aBadLine);
		if (aParseFailed)
		{
			MessageBoxA(NULL, "Unable to parse Beta Validation results! Check your internet connection and try again", "Validation Failed!", MB_ICONHAND);
			return false;
		}

		if (aResult == "SUCCEEDED")
			return true;

		if (aResult == "FAILED")
		{
			bool aShowUpdate = (anError == "Update Needed") && ((anUpdateURL.substr(0, 7) == "http://") || (anUpdateURL.substr(0, 8) == "https://"));
			if (aShowUpdate)
			{
				if (MessageBoxA(NULL, "A new version of this product is now available. Click OK to open a page to download it from.", "Update Required!", MB_ICONEXCLAMATION) == IDOK)
				{
					ShellExecuteA(NULL, "open", anUpdateURL.c_str(), NULL, NULL, SW_SHOWNORMAL);
					return false;
				}
			}
			else if (anError == "Server Error")
			{
				MessageBoxA(NULL, "Internal Server Error! Try again later.", "Server Error", MB_ICONASTERISK);
				return false;
			}
			else if (anError == "Beta Discontinued")
			{
				MessageBoxA(NULL, "This product has been removed from the PopCap Beta program.\nThanks for helping us test during the beta period!", "Beta Discontinued", MB_ICONASTERISK);
				return false;
			}
			else if (anError == "Invalid Username")
			{
				MessageBoxA(NULL, "Unable to locate a PopCap Beta account for the supplied user name.", "Invalid User Name!", MB_ICONHAND);
				return false;
			}
			else if (anError == "Account Disabled")
			{
				MessageBoxA(NULL, "This PopCap Beta account has been disabled!", "Account Disabled!", MB_ICONHAND);
				return false;
			}
			else if (anError == "Invalid Password")
			{
				MessageBoxA(NULL, "The password you supplied did not match this account.", "Invalid Password!", MB_ICONHAND);
				return false;
			}
			else
			{
				MessageBoxA(NULL, anError.c_str(), "Error!", MB_ICONHAND);
				return false;
			}
		}
	}
	else
	{
		// [1051] 5B373A～5B37D0 编出来只有一段清理（cmp eax,6 / je 5B3756），但字串的堆叠格子是在两段清理合并之前按引用次数排的：
		//        取消时直接 return false、其余先 MessageBoxA 再 return false，aURL 才排在 aResult 之下（+1F0）、anUpdateURL 在 +228
		if (mWinInetHTTPTransfer.GetResultCode() == WinInetHTTPTransfer::RESULT_ABORTED)
			return false;

		MessageBoxA(NULL, "Beta Validation failed! Check your internet connection and try again.", "Validation Failed!", MB_ICONHAND);
		return false;
	}

	// 照测试版 0.9.9.1029（ValidateWithServer 5B13D0）：RESULT_DONE 那一块的末尾没有 return true（加上去，不用 /GL 编时有 51 条指令和测试版不同）。
	//        更新的对话框没按 OK 时走出那一块（块里的字串与 Buffer 在离开时解构）再回传 true；1051 的第二条 return true 清理路径（5B3604～5B3735，
	//        由 5B3464 与 5B3345 跳来）就是这样来的。5B3345（结果不是 "FAILED"）执行时不会跳：那种结果在 5B3061～5B3093 已经分到解析失败（5B3099 起回传 false）
	//        完整建置里，这一处要和上面具名的 bool aParseFailed 一起才与 1051 逐字节相同
	return true;
}

//0x5B3800
bool BetaSupport::Validate()
{
	if (!GetLoginInfo())
		return false;

	mApp->DemoSyncString(&mName);
	mApp->DemoSyncString(&mPassword);
	mApp->mUserName = mName;

	if (!ValidateWithServer())
		return false;

	WriteToRegistry();
	mValidated = true;
	return true;
}

// 照测试版 5B8B60 的机器码写（单独编 MiscBuild 对测试版逐条相同）；1051 没有人呼叫它，所以没有机器码。mDemoUploadFile（1051 只有建构式与析构式碰到）
//        就是这里设的：没有给档名时上传录制中的示范档。位置照测试版 PDB 的类别声明次序（Validate 之后、RequestComments 之前）。参数名是推测的
bool BetaSupport::RequestDemoUpload(const char* theFileName)
{
	if (!mValidated)
		return false;

	bool aDoUpload = false;
	if (theFileName == NULL)
		mDemoUploadFile = mApp->mDemoFileName;
	else
		mDemoUploadFile = theFileName;

	if ((!mApp->mPlayingDemoBuffer) && ((mApp->mRecordingDemoBuffer) || (theFileName != NULL)))
		aDoUpload = true;

	mApp->DemoSyncBool(&aDoUpload);
	if (aDoUpload)
		return SubmitDemoBuffer();

	return false;
}

// 照测试版 59DC50 的机器码写（单独编 MiscBuild 对测试版逐条相同）；1051 没有人呼叫它，所以没有机器码。
//        1051 的证据是间接的：mBetaCommentURL 在 1051 只有 ValidateWithServer 写（5B2FCD）、没有人读（读它的就是这个函数）；两个对话框字串只有这个函数用，1051 没有（没人用的字串不留）。
//        位置照测试版 PDB 的类别声明次序（Validate 之后）
bool BetaSupport::RequestComments()
{
	if ((mValidated) && (!mApp->mPlayingDemoBuffer) && (mBetaCommentURL.length() > 0))
	{
		if (MessageBoxA(NULL, "The PopCap Beta Board will now be opened so you can comment on your play experience.\r\n", "Opening PopCap Beta Board", MB_OKCANCEL) == IDOK)
		{
			ShellExecuteA(NULL, "open", mBetaCommentURL.c_str(), NULL, NULL, SW_SHOWNORMAL);
			return true;
		}
	}

	return false;
}

// 照测试版 5BF540 的机器码写（单独编 MiscBuild 对测试版逐条相同）；1051 没有人呼叫它，所以没有机器码。
//        1051 的证据：有这个函数时，map<string, Buffer>::erase（5C2610）与 _Max（5C33D0）才和 1051 逐条相同（它让 _Max 的呼叫处变多、不再内联进 erase）；
//        mDataLogs 在 1051 只有建构式与析构式碰到（往里面放东西的就是这个函数；测试版的 LawnApp::BetaAddFile 呼叫它）。参数名是推测的
void BetaSupport::StoreDataLog(const std::string& theName, const Buffer& theBuffer)
{
	std::map<std::string, Buffer>::iterator anItr = mDataLogs.find(theName);
	if (anItr != mDataLogs.end())
		anItr->second = theBuffer;
	else
		mDataLogs.insert(std::map<std::string, Buffer>::value_type(theName, theBuffer));
}
