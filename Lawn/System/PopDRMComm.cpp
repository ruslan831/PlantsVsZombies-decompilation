#include "PopDRMComm.h"
#include <stdio.h>
#include <string.h>

// [1051] 上游的这个档把各函数的内容包在 #ifdef _ENABLE_DRM_FOR_DEBUGGING 里，预设编出来是空壳；
// 1051 的 exe 里是完整的 PopCap DRM 通讯，这里照二进制（5D5AC0～5D5F19）写。
// 与上游 #ifdef 里的写法不同的地方：注册讯息用 RegisterWindowMessageA（原为 RegisterClipboardFormat）、
// 第 4~7 个讯息名称是小写的 "PopCapDrm_"、Start() 的内容、BuyGame() 写共享内存、DoIPC() 结尾把 mEventHwnd 清空；
// 另有三个上游没有的函数：CreateSharedMemory、EventThreadProc、EventWndProc（名字是选的，原名不详）。

//0x5D5AC0
PopDRMComm::PopDRMComm()
{
    mEventThreadHwnd = NULL;
    mEventThreadID = 0;
    mEventHwnd = NULL;
    mDrmGameWnd = NULL;
    mHWnd = NULL;
    mUNKNOWN__FileMapping = NULL;
    mUNKNOWN__MapViewPtr = NULL;
    mCurrentThreadID = GetCurrentThreadId();

    mWindowMessage[PopDRMComm::PopCapDRM_EnableLocking] = RegisterWindowMessageA("PopCapDRM_EnableLocking");
    mWindowMessage[PopDRMComm::PopCapDRM_EnableTiming] = RegisterWindowMessageA("PopCapDRM_EnableTiming");
    mWindowMessage[PopDRMComm::PopCapDRM_QueryData] = RegisterWindowMessageA("PopCapDRM_QueryData");
    mWindowMessage[PopDRMComm::PopCapDRM_IPC] = RegisterWindowMessageA("PopCapDrm_IPC");
    mWindowMessage[PopDRMComm::PopCapDRM_IPC_Response] = RegisterWindowMessageA("PopCapDrm_IPC_Response");
    mWindowMessage[PopDRMComm::PopCapDRM_ForceLock] = RegisterWindowMessageA("PopCapDrm_ForceLock");
    mWindowMessage[PopDRMComm::PopCapDRM_BuyGame] = RegisterWindowMessageA("PopCapDrm_BuyGame");
    mWindowMessage[PopDRMComm::PopCapDRM_ShowScreen] = RegisterWindowMessageA("PopCapDRM_ShowScreen");
    mWindowMessage[PopDRMComm::PopCapDRM_WaitUI] = RegisterWindowMessageA("PopCapDRM_WaitUI");
    mIsWindow = false;

    InitializeCriticalSection(&mCritSect);
    Start();
}

//0x5D5B60
PopDRMComm::~PopDRMComm()
{
    if (mEventThreadHwnd)
    {
        PostThreadMessageA(mEventThreadID, WM_QUIT, 0, 0);
        WaitForSingleObject(mEventThreadHwnd, INFINITE);
        CloseHandle(mEventThreadHwnd);
    }

    if (mUNKNOWN__MapViewPtr)
    {
        UnmapViewOfFile(mUNKNOWN__MapViewPtr);
    }

    if (mUNKNOWN__FileMapping)
    {
        CloseHandle(mUNKNOWN__FileMapping);
    }

    DeleteCriticalSection(&mCritSect);
}

//0x5D5BC0
void PopDRMComm::Start()
{
    // 建立事件与讯息执行绪，等执行绪把隐藏视窗建好（EventThreadProc 里 SetEvent）再继续
    mEventHwnd = CreateEventA(NULL, FALSE, FALSE, NULL);
    // [1051] EventThreadProc 在原版是 __cdecl 的 void 函数（5D5EBB ret），这里转型交给 CreateThread（5D5BD8 push 5D5DC0）
    mEventThreadHwnd = CreateThread(NULL, 0, (LPTHREAD_START_ROUTINE)PopDRMComm::EventThreadProc, this, 0, &mEventThreadID);
    WaitForSingleObject(mEventHwnd, INFINITE);
    CloseHandle(mEventHwnd);
    mEventHwnd = NULL;
}

//0x5D5C10
void PopDRMComm::CreateSharedMemory()
{
    // 建立与 DRM 外壳程式共用的内存（名称是 "HWND" 加上对方视窗句柄的 8 位十六进制），只建立一次
    if (mUNKNOWN__FileMapping == NULL)
    {
        char aName[16];
        sprintf(aName, "HWND%08.8X", mHWnd);
        mUNKNOWN__FileMapping = CreateFileMappingA(INVALID_HANDLE_VALUE, NULL, PAGE_READWRITE, 0, 0x10000, aName);
        if (mUNKNOWN__FileMapping != NULL)
        {
            mUNKNOWN__MapViewPtr = MapViewOfFile(mUNKNOWN__FileMapping, FILE_MAP_ALL_ACCESS, 0, 0, 0);
        }
    }
}

//0x5D5C80
void PopDRMComm::EnableLocking()
{
    if (IsWindow(mHWnd))
    {
        SendMessageA(mHWnd, mWindowMessage[PopDRMComm::PopCapDRM_EnableLocking], 0, 0);
    }
    else
    {
        mIsWindow = false;
    }
}

//0x5D5CB0
bool PopDRMComm::QueryData()
{
    // [1051] 预设的这一段是原版的写法，已用未修改的原版逐位元组确认
    // （DRM 外壳发行版执行时产生的 popcapgame1.exe，SHA-256 F9669AF3…736A1322）：
    //   0x5D5CBC  74 19（je 0x5D5CD7）；0x5D5CD0  F7 D8 1B C0 F7 D8 C3（neg eax; sbb eax,eax; neg eax; ret，即 return 结果 != 0）
    // 网路上另有一份流传的 1051 exe，在这里被人直接改过机器码（去除 DRM 的破解）：
    //   0x5D5CBC → EB 00（jmp 到下一条指令，等于不跳）；0x5D5CD0 → B8 01 00 00 00 C3（mov eax,1; ret）
    // 效果是不论有没有 DRM 外壳程式都回传 true。

    if (IsWindow(mHWnd))
    {
        return SendMessageA(mHWnd, mWindowMessage[PopDRMComm::PopCapDRM_QueryData], 4, 0) != 0;  // 5D5CD0 neg／sbb／neg eax 就是运算式 != 0（上游也是运算式）；这里编出来，写成 if … return true; return false; 是 test / setne
    }
    else
    {
        mIsWindow = false;
        return false;
    }





}

//0x5D5CE0
void PopDRMComm::BuyGame(const char* theParam)  // 上游没有参数，也没有 "_ingame"；见 LawnApp::BuyGame 的说明。参数名是选的
{
    // [1051] 原为 if (!IsWindow(mHWnd)) { mIsWindow = false; return; } 在前。原版 5D5CEF je 5D5D51，
    // mIsWindow = false 那一支（5D5D51 mov byte [esi+10h],0 / pop esi / ret）排在函数最后：主体包在 if 里、else 放后面
    if (IsWindow(mHWnd))
    {
        CreateSharedMemory();
        EnterCriticalSection(&mCritSect);

        // 把参数字串以“长度（4 bytes）+ 内容”的形式写进共享内存，再通知 DRM 外壳程式
        int aParamLen = (int)strlen(theParam);
        *(int*)mUNKNOWN__MapViewPtr = aParamLen;
        memcpy((char*)mUNKNOWN__MapViewPtr + 4, theParam, aParamLen);

        SendMessageA(mHWnd, mWindowMessage[PopDRMComm::PopCapDRM_BuyGame], 0, 1);
        LeaveCriticalSection(&mCritSect);
    }
    else
    {
        mIsWindow = false;
    }
}

//0x5D5D60
bool PopDRMComm::DoIPC()
{
    if (!mIsWindow)
    {
        mEventHwnd = CreateEventA(NULL, FALSE, FALSE, NULL);
        PostMessageA(HWND_BROADCAST, mWindowMessage[PopDRMComm::PopCapDRM_IPC], GetCurrentProcessId(), (LPARAM)mDrmGameWnd);
        WaitForSingleObject(mEventHwnd, 100);
        CloseHandle(mEventHwnd);
        mEventHwnd = NULL;
    }
    return mIsWindow;
}

//0x5D5DC0
void PopDRMComm::EventThreadProc(LPVOID theParam)
{
    // [1051] 5D5EBB ret（__cdecl，不清参数），返回前没有设 eax：没有返回值（执行绪的结束码是 eax 里剩下的值）
    PopDRMComm* aDRM = (PopDRMComm*)theParam;

    // 注册视窗类别 "PopDRMComm_Game" 并建立一个看不见的视窗，用来接收 DRM 外壳程式的回应
    // 1051 5D5DDD mov dword ptr [esp+2Ch],0：第一个成员 style 是立即数写入、其余九个由 5D5DC9 清零的 eax 写＝结构初值 = { 0 }（memset 时十个都由 eax 写；小型 LTCG 实验如此）
    WNDCLASSA aWndClass = { 0 };
    aWndClass.lpfnWndProc = PopDRMComm::EventWndProc;
    aWndClass.lpszClassName = "PopDRMComm_Game";
    aWndClass.hInstance = GetModuleHandleA(NULL);
    RegisterClassA(&aWndClass);

    aDRM->mDrmGameWnd = CreateWindowExA(0, "PopDRMComm_Game", NULL, 0, 0, 0, 0, 0, NULL, NULL, GetModuleHandleA(NULL), NULL);
    if (IsWindow(aDRM->mDrmGameWnd))
    {
        SetWindowLongA(aDRM->mDrmGameWnd, GWL_USERDATA, (LONG)aDRM);
        SetEvent(aDRM->mEventHwnd);

        MSG aMsg;
        BOOL aResult;
        do
        {
            aResult = GetMessageA(&aMsg, NULL, 0, 0);
            if (aResult > 0)
            {
                TranslateMessage(&aMsg);
                DispatchMessageA(&aMsg);
            }
        } while (aResult != 0);
    }

    if (IsWindow(aDRM->mDrmGameWnd))
    {
        DestroyWindow(aDRM->mDrmGameWnd);
    }
}

//0x5D5EC0
LRESULT CALLBACK PopDRMComm::EventWndProc(HWND theHwnd, UINT theMsg, WPARAM theWParam, LPARAM theLParam)
{
    PopDRMComm* aDRM = (PopDRMComm*)GetWindowLongA(theHwnd, GWL_USERDATA);
    if (aDRM != NULL && theMsg == aDRM->mWindowMessage[PopDRMComm::PopCapDRM_IPC_Response])
    {
        // DRM 外壳程式回应了本行程的 IPC 请求：记下对方的视窗句柄
        if (theWParam == GetCurrentProcessId())
        {
            aDRM->mHWnd = (HWND)theLParam;
            aDRM->mIsWindow = true;
            if (aDRM->mEventHwnd != NULL)
            {
                SetEvent(aDRM->mEventHwnd);
            }
        }
    }
    return DefWindowProcA(theHwnd, theMsg, theWParam, theLParam);
}
