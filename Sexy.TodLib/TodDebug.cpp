#include "Precompile.h"  //  函数的次序照测试版 0.9.9.1029 排，大部分函数的行号也与测试版的行号表相同（TodReportError、TodUnhandledExceptionFilter、TodLogString 等有出入）：成段的空行、并到行尾的说明、档尾的附录都是为此。增删行数不影响 1051。
#include <time.h>
#include "TodDebug.h"
#include "TodCommon.h"
#include "../SexyAppFramework/SEHCatcher.h"
#include "../SexyAppFramework/SexyAppBase.h"
#include "../SexyAppFramework/PerfTimer.h"  // HesitationBuffer::mTimer
#include "../SexyAppFramework/DDImage.h"  // 上游没有以下三行：TodCrashScreenshot 用 DDImage、DDInterface::mDrawSurface、ImageLib
#include "../SexyAppFramework/DDInterface.h"
#include "../ImageLib/ImageLib.h"

using namespace Sexy;

// 这个文件要定义这些函数本身，先取消 TodDebug.h 里 release 版的空宏
#undef TodTrace
#undef TodLog
#undef TodTraceWithoutSpamming

// 以下两个上游是 static；测试版 PDB 是公开符号 ?gLogFileName@@3PADA、?gDebugDataFolder@@3PADA
// 【条件编译】1051 的映像里没有这两个数组：不定义它们时 .data 和 1051 一样长（C4C1Ch 字节），定义它们就成为 C4E1Ch 字节（对照建置）。
//        测试版有这两个公开符号，gLogFileName 的初值是 "log.txt"（6A9BB0；这里没有写初值）；1051 的映像里找不到这个字串，
//        所以 1051 的发行版没有定义它们（测试版是带调试设施的建置）。没有人引用的全局数组照样会留在映像里（小型 LTCG 实验）。
#if defined(_DEBUG) || defined(BETA_BUILD)
char gLogFileName[MAX_PATH];
char gDebugDataFolder[MAX_PATH];
#endif

#ifdef BETA_BUILD  // 【条件编译】测试版的 TodDebug.cpp 引入 stackwalk.h（测试版 PDB 的档案清单）；这份源码没有那个档，这里只宣告 TodReportError 用到的两个（名字、签名、参数名取自测试版的符号与 PDB：StackWalk.obj 485B20、485B50）。这份源码也没有 StackWalk.cpp（这两个函数的定义），所以条件只有 BETA_BUILD：_DEBUG 的建置用上游的 TodReportError；定义 BETA_BUILD 的只有和测试版比对时的编译（只编译、不连结）
void StackWalkLogExceptionStack(LPEXCEPTION_POINTERS theExceptionInfo);
void MiniDump(LPEXCEPTION_POINTERS pExceptionInfo, const char* theName);
#endif

const bool gMemoryTrack = false;
const bool gMemoryGuards = false;
const int MAX_HESITATION_BUFFER_SIZE = 262144;  // 测试版的 PDB 记录了这个常量（const int，262144），所以写成 const 而不是 #define
const bool gTraceHesitationEnabled = false;  // 测试版的 PDB 记录了这个常量（const bool，false），所以写成 const 而不是 #define

































// 上游没有、这里照测试版写的函数：TodMemoryDetectLeaks、TodGetExeDirectory、TodVsnprintfEnsureNewLine、TodHesitationStartBuffer、TodHesitationEndBuffer（另有 TodCrashScreenshot、DoesntReturnStub，见档尾）。
//        依据是测试版的符号表（都是 TodDebug.obj 的全域函数，位置照测试版的行号）；本体照测试版的机器码写，单独编本档对测试版逐条相同。
//        1051 的建置不产生它们的机器码：除了 TodReportError 用到 TodGetExeDirectory，这里没有人呼叫它们（测试版呼叫空函数的几个地方见 LawnApp.cpp）。1051 本身没有它们存在与否的证据。
// 测试版 TodDebug.cpp 第 47～76 行（发行版是空函数，与别的空函数合并在 50F280）
void TodMemoryDetectLeaks()
{
}






















void* TodMalloc(int theSize)
{
	TOD_ASSERT(theSize < 10000000);  // 【会改变行为，只限 _DEBUG／BETA_BUILD】条件取自测试版 50F950 的断言字串“theSize < 10000000”（cmp eax, 0x989680／jl），上游是 theSize > 0；1051 的发行版断言是空宏，机器码不变。测试版另有“theSize <= 0 时返回 NULL”、用 malloc，1051 都没有（版本差异），这里照 1051
	return operator new[](theSize);  // [1051] 原为 malloc(theSize)。原版是 operator new[]（例：TodAllocator::Grow 的 call 60AE9B）
}





















































void TodFree(void* theBlock)
{
	if (theBlock != NULL)
	{
		operator delete[](theBlock);  // [1051] 原为 free(theBlock)。原版是 operator delete[]（例：TodParticleHolder::DisposeHolder 的 call 61C19F）
	}
}

































// 测试版 TodDebug.cpp 第 199～211 行（50F0B0；区域变数的名字取自测试版的 PDB）
void TodGetExeDirectory(char* theExePath)
{
	char aDrive[_MAX_DRIVE], aDir[_MAX_DIR], aFilepath[MAX_PATH], aExt[_MAX_EXT], aName[_MAX_FNAME];
	GetModuleFileNameA(NULL, aFilepath, MAX_PATH);






	_splitpath(aFilepath, aDrive, aDir, aName, aExt);

	_makepath(theExePath, aDrive, aDir, NULL, NULL);
}
void TodCrashScreenshot(const char* theName)  // 说明见档尾（TodCrashScreenshot）
{
#if defined(_DEBUG) || defined(BETA_BUILD)  // 本体用到 gDebugDataFolder，1051 的发行版没有那个数组（说明在本档开头）。1051 里究竟哪几行在条件里不知道（这个函数在 1051 没有机器码）
	if (gSexyAppBase->mDDInterface == NULL || gSexyAppBase->mDDInterface->mDrawSurface == NULL)
	{
		TodTraceAndLog("DirectX not loaded for crash screen shot");
		return;
	}

	std::string anImageName = StrFormat("%sCrashScreenShot_%s.jpg", gDebugDataFolder, theName);


	LPDIRECTDRAWSURFACE aSurface = gSexyAppBase->mDDInterface->mDrawSurface;



	gSexyAppBase->mDDInterface->mDrawSurface = NULL;

	DDImage anImage(gSexyAppBase->mDDInterface);
	anImage.SetSurface(aSurface);
	anImage.GetBits();
	anImage.DeleteDDSurface();
	gSexyAppBase->mDDInterface->mDrawSurface = aSurface;

	if (anImage.mBits == NULL)
	{
		TodTraceAndLog("Failed to capture crash screen shot");
		return;
	}


	ImageLib::Image aSaveImage;
	aSaveImage.mBits = anImage.mBits;
	aSaveImage.mWidth = anImage.mWidth;
	aSaveImage.mHeight = anImage.mHeight;



	ImageLib::WriteJPEGImage(anImageName, &aSaveImage, 40);
	aSaveImage.mBits = NULL;


	TodTraceAndLog("Saved crash screen shot '%s'.", anImageName.c_str());
#endif
}
void TodReportError(LPEXCEPTION_POINTERS exceptionInfo, const char* theMessage)  // 名字照测试版 PDB：exceptioninfo→exceptionInfo
{
#ifdef BETA_BUILD  // 【条件编译】测试版 TodReportError（50F600，400 字节，测试版 TodDebug.cpp 第 258～317 行）。局部变量 oldPath、exePath、aUniqueCrashName 的名字取自测试版的 PDB，aTime 与它的型别是选的。1051 没有这个函数的机器码（只有 TodUnhandledExceptionFilter 与 TodAssertFailed 呼叫它，发行版用不到）；#else 是上游的写法（_DEBUG 的建置也用它：这份源码没有 StackWalk.cpp）。【会改变行为，只限测试版】写记录、小倾印与截图，最后呼叫 gBetaSubmitFunc
	char oldPath[MAX_PATH];
	GetCurrentDirectoryA(MAX_PATH, oldPath);
	char exePath[MAX_PATH];

	TodGetExeDirectory(exePath);
	SetCurrentDirectoryA(exePath);

	TodTraceAndLog("\n**************************************************************\n");
	TodLog("\nStack:\n");
	StackWalkLogExceptionStack(exceptionInfo);

	__time32_t aTime = _time32(NULL);
	char aUniqueCrashName[MAX_PATH];
	sprintf(aUniqueCrashName, "%u", aTime);

	MiniDump(exceptionInfo, aUniqueCrashName);

	TodCrashScreenshot(aUniqueCrashName);

	SetCurrentDirectoryA(gDebugDataFolder);

	__try
	{
		Sexy::SEHCatcher::UnhandledExceptionFilter(exceptionInfo);
	}
	__except (EXCEPTION_EXECUTE_HANDLER)
	{
		TodTraceAndLog("\ncaught exception in SEHCatcher::UnhandledExceptionFilter\n\n");
	}

	SetCurrentDirectoryA(oldPath);

	TodTraceAndLog("Error Message:\n%s\n\n", theMessage);
	TodTraceAndLog("User Text:\n%s\n\n", SEHCatcher::mUserText.c_str());
	TodTraceAndLog("Error Title:\n%s\n\n", SEHCatcher::mErrorTitle.c_str());
	TodTraceAndLog("Error Text:\n%s\n\n", SEHCatcher::mErrorText.c_str());
	TodTraceAndLog("**************************************************************\n\n");


	if (gBetaSubmitFunc)
	{
		gBetaSubmitFunc();
	}
#else
	Sexy::SEHCatcher::UnhandledExceptionFilter(exceptionInfo);
#endif












}



long __stdcall TodUnhandledExceptionFilter(LPEXCEPTION_POINTERS exceptionInfo)  // 名字照测试版 PDB：exceptioninfo→exceptionInfo
{
	if (gInAssert)
	{
		TodLog("Exception during exception processing.\n");  // 【会改变行为，只限 _DEBUG／BETA_BUILD】字串照测试版（TodUnhandledExceptionFilter 50F790 的第一个 TodLog，位于 50F799），结尾的“.”与换行上游没有。TodLog 自己会补换行，所以记录档里只多一个“.”。发行版没有人引用这个函数（唯一的引用在 TodAssertInitForApp 的 #if 里）
	}
	else
	{
		gInAssert = true;
		TodLog("\nUnhandled Exception\n");  // 字串照测试版（位于 50F7AE），结尾的换行上游没有。写进记录档的内容不变（TodLog 自己会补换行）
		TodReportError(exceptionInfo, "Unhandled Exception");
		gInAssert = false;
	}
	return EXCEPTION_EXECUTE_HANDLER;
}
#if defined(_DEBUG) || defined(BETA_BUILD)  // 1051 的导入表：TodDebug.obj 没有引用 SetUnhandledExceptionFilter（这个函数里有）；唯一的调用在 LawnApp::Init 的 _DEBUG／BETA_BUILD 区块里
void TodAssertInitForApp()
{
	MkDir(GetAppDataFolder() + "userdata");

	std::string aRelativeUserPath = GetAppDataFolder() + "userdata\\";
	strcpy(gDebugDataFolder, GetFullPath(aRelativeUserPath).c_str());

	strcpy(gLogFileName, gDebugDataFolder);
	strcat(gLogFileName, "log.txt");
	TOD_ASSERT(strlen(gLogFileName) < MAX_PATH);






	__time64_t aclock;
	_time64(&aclock);
	tm* aLocalTime = _localtime64(&aclock);
	char* aTimeString = asctime(aLocalTime);

	TodLog("Started %s\n", aTimeString);

	SetUnhandledExceptionFilter(TodUnhandledExceptionFilter);
}
#endif
void TodVsnprintfEnsureNewLine(char* aBuffer, int size, const char* theFormat, va_list theArgList)  // 测试版 TodDebug.cpp 第 365～381 行（50F120；参数的名字取自测试版的 PDB）；这份源码没有人呼叫它，五个可能的使用处都照上游写开，见各处的说明
{
	int aCount = TodVsnprintf(aBuffer, size, theFormat, theArgList);
	if (aBuffer[aCount - 1] != '\n')
	{
		if (aCount + 1 < size)
		{

			aBuffer[aCount] = '\n';
			aBuffer[aCount + 1] = '\0';
		}
		else
		{

			aBuffer[aCount - 1] = '\n';
		}
	}
}
#if defined(_DEBUG) || defined(BETA_BUILD)  // 1051 的导入表：TodDebug.obj 没有引用 IsDebuggerPresent／RaiseException（这个函数里有）；发行版没有人调用它（TOD_ASSERT 是空的）
void TodAssertFailed(const char* theCondition, const char* theFile, int theLine, const char* theMsg, ...)
{
	char aFormattedMsg[1024];
	va_list argList;
	va_start(argList, theMsg);

	int aCount = TodVsnprintf(aFormattedMsg, sizeof(aFormattedMsg), theMsg, argList); if (aFormattedMsg[aCount - 1] != '\n') { if (aCount + 1 < 1024) { aFormattedMsg[aCount] = '\n'; aFormattedMsg[aCount + 1] = '\0'; } else { aFormattedMsg[aCount - 1] = '\n'; } }  // 照上游写开（内容和上面的 TodVsnprintfEnsureNewLine 相同，挤在一行里是为了不动行号）。测试版的行号表这里只有一行（第 389 行：50F7E0 +0029～+006C，下一笔 +006D 是第 394 行的 if），所以原文多半是呼叫 TodVsnprintfEnsureNewLine；1051 没有这个函数的机器码
	va_end(argList);


	char aBuffer[1024];
	if (*theCondition != '\0')
	{
		TodSnprintf(aBuffer, sizeof(aBuffer), "\n%s(%d)\nassertion failed: '%s'\n%s\n", theFile, theLine, theCondition, aFormattedMsg);
	}
	else
	{
		TodSnprintf(aBuffer, sizeof(aBuffer), "\n%s(%d)\nassertion failed: %s\n", theFile, theLine, aFormattedMsg);
	}

	TodTrace("%s", aBuffer);

	if (!IsDebuggerPresent())
	{
		if (gInAssert)
		{
			TodLog("Assert during exception processing.\n");  // 【会改变行为，只限 _DEBUG／BETA_BUILD】字串照测试版（TodAssertFailed 50F7E0 唯一的 TodLog，位于 50F8CE），结尾的“.”与换行上游没有。记录档里这一则讯息多一个“.”
			exit(0);
		}


		gInAssert = true;
		LPEXCEPTION_POINTERS exp;

		__try
		{
			RaiseException(EXCEPTION_NONCONTINUABLE_EXCEPTION, NULL, NULL, NULL);
		}
		__except (exp = GetExceptionInformation(), TodReportError(exp, aBuffer), EXCEPTION_CONTINUE_EXECUTION)
		{
		}  // 说明见档尾（TodAssertFailed）

		gInAssert = false;

		exit(0);
	}
}
#endif
void TodErrorMessageBox(const char* theMessage, const char* theTitle)  //0x514EA0  // 说明见档尾（TodErrorMessageBox）
{
	HWND hWnd;
	if (gSexyAppBase && gSexyAppBase->mHWnd)
	{
		hWnd = gSexyAppBase->mHWnd;
	}
	else
	{
		hWnd = GetActiveWindow();
	}
	// [1051] 原版 0x514EA0～0x514ECC 里没有 TodTraceAndLog 的调用（只有 GetActiveWindow 与 MessageBoxA，theMessage 留在栈上）：
	TodTraceAndLog("%s\n%s", theTitle, theMessage);  // 这一行在 release 版仍是 TodDebug.h 的空宏，所以 #undef TodTraceAndLog 写在这个函数之后
	MessageBoxA(hWnd, theMessage, theTitle, MB_ICONEXCLAMATION);
}

#undef TodTraceAndLog

void TodTrace(const char* theFormat, ...)
{
	char aBuffer[1024];  // 名字取自测试版的 PDB：TodTrace、TodTraceWithoutSpamming、TodLog、TodTraceAndLog 记的参数与区域变量都是 theFormat aBuffer；上游叫 aButter（机器码不变）
	va_list argList;
	va_start(argList, theFormat);
	// 照上游写开（内容和 TodVsnprintfEnsureNewLine 相同，挤在一行里是为了不动行号）。测试版 50F160 的行号表：450 {、455 一行包含序言、va_start、TodVsnprintf 与换行处理、458 OutputDebugStringA、459 }，所以原文多半是呼叫 TodVsnprintfEnsureNewLine（50F120，内联）
	int aCount = TodVsnprintf(aBuffer, sizeof(aBuffer), theFormat, argList); if (aBuffer[aCount - 1] != '\n') { if (aCount + 1 < 1024) { aBuffer[aCount] = '\n'; aBuffer[aCount + 1] = '\0'; } else { aBuffer[aCount - 1] = '\n'; } }
	va_end(argList);

	OutputDebugStringA(aBuffer);
}

void TodTraceWithoutSpamming(const char* theFormat, ...)
{
	static __time64_t gLastTraceTime = 0i64;

	__time64_t aTime = _time64(NULL);
	if (aTime - gLastTraceTime < 10)  // 【会改变行为，只限 _DEBUG／BETA_BUILD】测试版 50F1D0 先算 aTime - gLastTraceTime（sub／sbb），差是负的（js）或不到 10（高位为 0 时 cmp ecx,0Ah／jb）就 return——不分哪一条讯息，10 秒内最多印一次；上游是 aTime < gLastTraceTime（只有时间倒退才成立，等于没有节流）。发行版的呼叫是空宏，1051 没有这个函数
	{
		return;
	}



	gLastTraceTime = aTime;
	char aBuffer[1024];  // 同 TodTrace：名字取自测试版的 PDB，上游叫 aButter
	va_list argList;
	va_start(argList, theFormat);
	int aCount = TodVsnprintf(aBuffer, sizeof(aBuffer), theFormat, argList); if (aBuffer[aCount - 1] != '\n') { if (aCount + 1 < 1024) { aBuffer[aCount] = '\n'; aBuffer[aCount + 1] = '\0'; } else { aBuffer[aCount - 1] = '\n'; } }  // 照上游写开，同 TodTrace。测试版的行号表这里只有一行（第 477 行：50F1D0 +002F～+0075，下一笔 +0076 是第 480 行），原文多半是呼叫 TodVsnprintfEnsureNewLine
	va_end(argList);

	OutputDebugStringA(aBuffer);
}
#ifdef BETA_BUILD  // 说明见档尾（DoesntReturnStub 的位置）

void DoesntReturnStub()  // 说明见档尾（DoesntReturnStub）
{
}
#endif
void TodLogString(const char* theMsg)
{
#if defined(_DEBUG) || defined(BETA_BUILD)  // 本体用到 gLogFileName，1051 的发行版没有那个数组（说明在本档开头）。1051 里究竟哪几行在条件里不知道（这个函数在 1051 没有机器码）
	FILE* f = fopen(gLogFileName, "a");
	if (f == NULL)
	{
		OutputDebugString(_S("Failed to open log file\n"));
		return;  // 【会改变行为，只限 _DEBUG／BETA_BUILD】测试版 50F290 打不开记录档时印出讯息就返回（push 讯息／call OutputDebugStringA／pop esi／ret）；上游没有这一句，会用 NULL 的 f 呼叫 fwrite 与 fclose。这个函数体在 #if 里，1051 没有它的机器码
	}

	if (fwrite(theMsg, strlen(theMsg), 1, f) != 1)
	{
		OutputDebugString(_S("Failed to write to log file\n"));
	}

	fclose(f);
#endif
}



void TodLog(const char* theFormat, ...)
{
	char aBuffer[1024];  // 同 TodTrace：名字取自测试版的 PDB，上游叫 aButter
	va_list argList;
	va_start(argList, theFormat);
	// 照上游写开，同 TodTrace。测试版 50F300：510 {、515 一行（换行处理也在这一行）、518 TodLogString、519 }
	int aCount = TodVsnprintf(aBuffer, sizeof(aBuffer), theFormat, argList); if (aBuffer[aCount - 1] != '\n') { if (aCount + 1 < 1024) { aBuffer[aCount] = '\n'; aBuffer[aCount + 1] = '\0'; } else { aBuffer[aCount - 1] = '\n'; } }
	va_end(argList);

	TodLogString(aBuffer);
}

// 位置照测试版第 522～533 行（50F370），在 TodLog 之后、HesitationBuffer 之前
void TodTraceAndLog(const char* theFormat, ...)
{
	char aBuffer[1024];  // 同 TodTrace：名字取自测试版的 PDB，上游叫 aButter
	va_list argList;
	va_start(argList, theFormat);
	int aCount = TodVsnprintf(aBuffer, sizeof(aBuffer), theFormat, argList); if (aBuffer[aCount - 1] != '\n') { if (aCount + 1 < 1024) { aBuffer[aCount] = '\n'; aBuffer[aCount + 1] = '\0'; } else { aBuffer[aCount - 1] = '\n'; } }  // 照上游写开，同 TodTrace。测试版 50F370：522 {、527 一行（换行处理也在这一行）、530 OutputDebugStringA、532 TodLogString、533 }
	va_end(argList);

	OutputDebugStringA(aBuffer);

	TodLogString(aBuffer);
}



















































// 位置照测试版第 539～588 行（发行版是空函数，与别的空函数合并在 50F280）；参数照测试版的符号 ?TodTraceMemory@@YAXPBDZZ，上游没有参数
void TodTraceMemory(const char* theFormat, ...)
{
}

// 【新增类与全局对象】照 1051 的动态初始化函数 6501D0（40 字节）：对象在 6E27F0，先对 +8 调用 PerfTimer::PerfTimer（5A9230），
//        再 [+0]=0、[+20h]=0、[+24h]=0、byte [+28h]=1、byte [+29h]=0。类名、成员名、数组大小都取自测试版 0.9.9.1029 的 PDB
//        （HesitationBuffer，sizeof 262192；符号 gHesitation$initializer$ 在 TodDebug.obj）。1051 里除了这个初始化函数没有别处用到它
//        （TodHesitationTrace 等的函数体在 1051 被消成 ret，见下面的说明）。
class HesitationBuffer
{
public:
	int						mCurrentPos;		// +0
	PerfTimer				mTimer;				// +8
	int						mLastTrace;			// +20
	int						mIndent;			// +24
	bool					mRecording;			// +28
	char					mText[MAX_HESITATION_BUFFER_SIZE];		// +29

public:
	HesitationBuffer();
};

HesitationBuffer::HesitationBuffer()
{
	mCurrentPos = 0;
	mLastTrace = 0;
	mIndent = 0;
	mRecording = true;
	mText[0] = 0;
}

HesitationBuffer gHesitation;  // 不写 static：测试版 PDB 是公开符号 ?gHesitation@@3VHesitationBuffer@@A











// 测试版 TodDebug.cpp 第 618～632 行（发行版是空函数，与别的空函数合并在 50F280）
void TodHesitationStartBuffer()
{
}



















void TodHesitationTrace(const char* theFormat, ...)
{
	// [1051] 原版这个函数编出来只有 ret（0x44F400），但每个调用都留着、格式字串照样压栈（例：0x41689E）。
	// 观察到的（小型 LTCG 实验）：函数体是“编译了、但走不到”的带副作用的代码时，LTCG 把函数体消成 ret，
	// 却仍把它当成有副作用的函数——调用端的 call 与实参都保留。
	// 开关是测试版的常量；后面的内容是推测的，只用测试版类型记录里的成员
	if (!gTraceHesitationEnabled)
		return;

	va_list argList;
	va_start(argList, theFormat);
	TodVsnprintf(gHesitation.mText + gHesitation.mCurrentPos, MAX_HESITATION_BUFFER_SIZE - gHesitation.mCurrentPos, theFormat, argList);
	va_end(argList);





}




TodHesitationBracket::TodHesitationBracket(const char* theFormat, ...)
{
	// [1051] 原版里这个构造函数是独立的函数（可变参数，编出来只有 ret，和别的空函数合并在 0x44F400），
	// 每个使用处都是 push 格式字串（有引数的先 push 引数）/ lea eax,[对象] / call 0x44F400 / add esp,4 或 8，之后登记异常状态
	// （例：Board::Update 0x415D5C～0x415D6F：mov dword ptr [esp+110h],0）。
	// 和 TodHesitationTrace 一样：函数体是走不到的带副作用的代码（用到 theFormat，所以格式字串照样压栈）。
	if (!gTraceHesitationEnabled)
		return;
	va_list argList;
	va_start(argList, theFormat);
	TodVsnprintf(mMessage, MAX_HESITATION_MESSAGE_SIZE, theFormat, argList);
	va_end(argList);
	mBracketStartTime = (int)gHesitation.mTimer.GetDuration();
}













// 原为 TodDebug.h 里的 inline { ; }：测试版 TodDebug.cpp 第 691～705 行（发行版是空函数，合并在 50F280）
void TodHesitationBracket::EndBracket()
{
	if (!gTraceHesitationEnabled)
		return;
	TodHesitationTrace(mMessage);
}
TodHesitationBracket::~TodHesitationBracket()
{
	EndBracket();
}
































// 测试版 TodDebug.cpp 第 713～748 行（发行版是空函数，与别的空函数合并在 50F280）
void TodHesitationEndBuffer()
{
}

void (*gBetaSubmitFunc)() = NULL;

// ======== 档尾的说明 ========
// 正文的行大多照测试版的行号表排，有些地方没有空行可放说明：那些说明写在这里，按函数分段，
// 正文原处的行尾有记号。
//
// ---- TodCrashScreenshot ----
// 上游没有这个函数。测试版 TodDebug.cpp 第 214～255 行（50F440，443 字节；在 TodGetExeDirectory 与 TodReportError 之间），
//        机器码照测试版写；区域变数名取自测试版 PDB（theName、anImageName、anImage、aSaveImage），aSurface 只在暂存器里，名字是选的。
//        测试版只有 TodReportError（50F6A3）呼叫它，本档的 TodReportError 在 BETA_BUILD 的区块里也呼叫；1051 没有它的字串
//
// ---- TodErrorMessageBox ----
// TodErrorMessageBox（连同它后面的 #undef TodTraceAndLog）放在 TodAssertFailed 之后、TodTrace 之前（上游在本档开头）。证据：测试版 TodDebug.cpp
//        的行号表：TodAssertFailed 第 384～429 行、TodErrorMessageBox 第 432～445 行、TodTrace 第 450～459 行。#undef 也在这里：它前面用到
//        TodTraceAndLog 的地方都在“#if defined(_DEBUG) || defined(BETA_BUILD)”里，那两种建置 TodDebug.h 不定义空宏，所以每一种建置的结果都不变。
//        本档整份的先后是照测试版排的：测试版 PDB 里一个模组的函数符号和行号区块是同一个次序，逐一配对就知道每一个函数（包括被合并成同一份的
//        空函数）在第几行：TodMemoryDetectLeaks 47、TodMalloc 100、TodFree 158、TodGetExeDirectory 199、TodCrashScreenshot 214、TodReportError 258、
//        TodUnhandledExceptionFilter 320、TodAssertInitForApp 339、TodVsnprintfEnsureNewLine 365、TodAssertFailed 384、TodErrorMessageBox 432、TodTrace 450、
//        TodTraceWithoutSpamming 462、DoesntReturnStub 484、TodLogString 489、TodLog 510、TodTraceAndLog 522、TodTraceMemory 539、gHesitation 615、
//        TodHesitationStartBuffer 618、TodHesitationTrace 635、TodHesitationBracket 的建构 673、EndBracket 691、解构 708、TodHesitationEndBuffer 713
//
// ---- DoesntReturnStub 的位置 ----
// DoesntReturnStub 的位置照测试版第 484～486 行（见上面 TodErrorMessageBox 一节），在 TodTraceWithoutSpamming 之后。
//
//
// ---- DoesntReturnStub ----
// TodDebug.h 将 DoesntReturnStub 声明为 noreturn。本文件在 BETA_BUILD 下定义它，1051 的构建未启用这个宏。
//        空函数体放在 TodTraceWithoutSpamming 之后（测试版第 484～486 行）。
//        测试版 TodMalloc（50F950）在 call [IsDebuggerPresent] 后直接执行 int3。
//
// ---- TodHesitationBracket::~TodHesitationBracket ----
// [1051] 原版的析构函数是独立的函数（只有 ret，不取 this，也并在 0x44F400）：正常路径上没有调用，
// 但每个使用处都登记了异常状态，展开小函数直接 jmp 0x44F400（例：Board::Update 的 0x64FA30）。
// 函数体若真的是空的，LTCG 会连异常状态一起消掉（小型 LTCG 实验）；走不到的带副作用的代码才会留下。
// 开关 gTraceHesitationEnabled 和 EndBracket 的名字取自测试版；开关关着时走不到的内容是推测的。格式化用 TodVsnprintf 而不是 _vsnprintf：推测 1051 有一处走不到的代码引用了用 __try 的函数，libcmt 的 exsup3.obj、eh3valid.obj、calldtor.obj 才会进连结（1051 里有这三个成员的机器码、没有任何引用；见 TodCommon.cpp 的 TodVsnprintf）。
//
// ---- TodAssertFailed ----
// 上游的过滤式只有 exp = GetExceptionInformation()，TodReportError(exp, aFormattedMsg) 写在 __except 的区块里——过滤式回传 EXCEPTION_CONTINUE_EXECUTION，那个区块永远走不到。测试版 50F7E0 在过滤式里呼叫 TodReportError，传的是 aBuffer（lea edx,[ebp-81Ch]，PDB 的 aBuffer 在 ebp-2076），区块是空的。【会改变行为，只限 _DEBUG／BETA_BUILD】断言失败时真的会呼叫 TodReportError（_DEBUG 时等于呼叫 SEHCatcher::UnhandledExceptionFilter）
