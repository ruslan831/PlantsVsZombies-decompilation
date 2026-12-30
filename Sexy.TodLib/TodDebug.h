#ifndef __TODDEBUG_H__
#define __TODDEBUG_H__

#include "../SexyAppFramework/Common.h"
#define MAX_HESITATION_MESSAGE_SIZE 256
class TodHesitationBracket
{
public:
	char			mMessage[MAX_HESITATION_MESSAGE_SIZE];
	int				mBracketStartTime;

public:
	TodHesitationBracket(const char* theFormat, ...);  // [1051] 定义在 TodDebug.cpp：原版里是独立的函数，每个使用处都有 call（例：0x415D67）
	~TodHesitationBracket();  // [1051] 定义在 TodDebug.cpp：函数体是走不到的代码（见该处的说明），使用处因此登记异常状态

	void			EndBracket();  // 原为 inline { ; }：测试版定义在 TodDebug.cpp
};

void				TodLog(const char* theFormat, ...);
void				TodLogString(const char* theMsg);
void				TodTrace(const char* theFormat, ...);
void				TodTraceMemory(const char* theFormat, ...);
void				TodTraceAndLog(const char* theFormat, ...);
void				TodTraceWithoutSpamming(const char* theFormat, ...);
void				TodHesitationTrace(const char* theFormat, ...);
void				TodReportError(LPEXCEPTION_POINTERS exceptionInfo, const char* theMessage);
void				TodAssertFailed(const char* theCondition, const char* theFile, int theLine, const char* theMsg = "", ...);
/*inline*/ void		TodErrorMessageBox(const char* theMessage, const char* theTitle);
long __stdcall		TodUnhandledExceptionFilter(LPEXCEPTION_POINTERS exceptionInfo);

/*inline*/ void*	TodMalloc(int theSize);
/*inline*/ void		TodFree(void* theBlock);
void				TodAssertInitForApp();

extern void (*gBetaSubmitFunc)();
extern char gDebugDataFolder[MAX_PATH];  // 上游没有这个宣告（定义在 TodDebug.cpp）：LawnApp::BetaRecordLevelStats 用它（测试版 44DD44 push 6EA680）

// [1051] release 版里这些追踪／日志调用不产生任何代码，也不留中间码，参数也不求值（DefinitionReadCompiledFile 4446A1 替 DefinitionUncompressCompiledBuffer 做开头的 < 8 检查，那一段留 if (0) 调用就做不到；TitleScreen::Draw 48D78F 没有 GetTickCount；__noop 与空宏编出来完全相同）
// 0.9.9.1029 测试版（-DBETA_BUILD）把它们编进去了：整个程序里 TodTrace（50F160）59 处、TodTraceAndLog（50F370）35 处（17 处在 TodDebug、StackWalk 里）、
//        TodLog（50F300）6 处（5 处在 TodDebug 里）、TodTraceWithoutSpamming（50F1D0）4 处，所以测试版模式不定义成空的
#if !defined(_DEBUG) && !defined(BETA_BUILD)
#define TodTrace(...)
#define TodTraceAndLog(...)
#define TodLog(...)
#define TodTraceWithoutSpamming(...)
#endif
// [1051] 发行版保留 TodHesitationTrace 的调用。这份源码有 8 处发行版调用，对应原版 9 条 call（TodCommon.cpp 的一处对应两条）。目标 44F400 与其他空函数共用，只有一条 ret。
// 例：0x41689E "creating render list"、0x452A65 "started loading"、0x443EC2 "Load Image '%s'"

#ifdef _DEBUG
#define TOD_ASSERT(condition, ...) { \
if (!bool(condition)) { TodAssertFailed(""#condition, __FILE__, __LINE__, ##__VA_ARGS__); \
if (IsDebuggerPresent()) { __debugbreak(); }\
TodTraceMemory(""); }\
}
#elif defined(BETA_BUILD)
// 测试版模式（只在逐档编译、和测试版比对时用，由编译选项定义 BETA_BUILD；1051 的建置没有定义 BETA_BUILD，走下面的空宏）。
//        形状照测试版的机器码（例：Plant::IsOnBoard 45B270、LawnApp::GetPottedPlantByIndex 44AE40、DataArray<Attachment>::DataArrayAlloc 4059A0）：
//        push 讯息; push 行号; push 档名; push 条件; call TodAssertFailed; add esp,N; call [IsDebuggerPresent]; test; je; int3; call／jmp 50F280
//        - 测试版 PDB 在 50F280 记有 DoesntReturnStub（TodDebug.obj，void ()，flags = noreturn）。同址的 TodTraceMemory 需要格式串，据此推测这里的无参调用对应 DoesntReturnStub。
//          noreturn 是声明属性。测试版 50F280 只有 ret，528F2D 的 call 后面还有 528F32 的 ret 8，不能断定所有断言失败后都不会返回。
//        - 条件直接写在 if (!( … )) 里：写成 !bool(condition) 时 && 条件的失败区块排列和测试版不同（例：LawnApp::GetPottedPlantByIndex 44AE40，20 条指令里有 7 条不同）。
//          这份源码的空条件断言写成 TOD_ASSERT()（TodCommon.cpp 有一处带讯息），直接写 !() 无法编译。下面的 TOD_ASSERT_COND 在预处理时把空条件展开成 false，
//          非空的原样放进 if (!( … ))。这层分辨是为了这份源码的写法加的，原版怎样写不知道。
//        - int3 写成内联汇编：用 __debugbreak() 时编译器会把几个断言相同的尾段合并成一个 call TodAssertFailed，
//          测试版每一句断言都有自己完整的一段（352 个有断言的函数里没有一个合并过）；写成 __asm { int 3 } 时一致。
//        - 有的源文件在 Common.h 定义 _WIN32_WINNT 之前就已经包含了 windows.h，winbase.h 因此没有声明 IsDebuggerPresent；
//          Reanimator.cpp 的断言用到 _finite（<float.h>）。
#include <float.h>
extern "C" WINBASEAPI BOOL WINAPI IsDebuggerPresent(VOID);
__declspec(noreturn) void DoesntReturnStub();  // 空的函数体在 TodDebug.cpp（只在定义了 BETA_BUILD 时）
#define TOD_ASSERT_EXPAND(x) x
#define TOD_ASSERT_CAT_I(a, b) a ## b
#define TOD_ASSERT_CAT(a, b) TOD_ASSERT_CAT_I(a, b)
#define TOD_ASSERT_CAT2_I(a, b) a ## b
#define TOD_ASSERT_CAT2(a, b) TOD_ASSERT_CAT2_I(a, b)
#define TOD_ASSERT_PROBE(...) ~, 1, ~
#define TOD_ASSERT_SECOND_I(a, b, ...) b
#define TOD_ASSERT_SECOND(t) TOD_ASSERT_EXPAND(TOD_ASSERT_SECOND_I t)
#define TOD_ASSERT_PROBE_A(x) TOD_ASSERT_SECOND((TOD_ASSERT_PROBE x (), 0))
#define TOD_ASSERT_PROBE_B(x) TOD_ASSERT_SECOND((TOD_ASSERT_PROBE x, 0))
#define TOD_ASSERT_COND_00(x) x
#define TOD_ASSERT_COND_11(x) x
#define TOD_ASSERT_COND_10(x) false
#define TOD_ASSERT_COND(x) TOD_ASSERT_CAT(TOD_ASSERT_COND_, TOD_ASSERT_CAT2(TOD_ASSERT_PROBE_A(x), TOD_ASSERT_PROBE_B(x)))(x)
#define TOD_ASSERT(condition, ...) { \
if (!(TOD_ASSERT_COND(condition))) { TodAssertFailed(""#condition, __FILE__, __LINE__, ##__VA_ARGS__); \
if (IsDebuggerPresent()) { __asm { int 3 } }\
DoesntReturnStub(); }\
}
#else  // 1051 的发行版断言连条件都不进中间码：“false”（67039C）不归 Board.obj、CRT 数学函数名（655344）的位置看来没人引用 _finite（Reanimator.cpp 的断言）、46C925 的 cmp eax,6 表示 TOD_ASSERT() 不是 __assume(false)
#define TOD_ASSERT(condition, ...)
#endif

#endif
