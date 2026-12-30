// [1051] 这个档是从 1.0.0.1051 的机器码写出来的（公开的 PopCap 框架没有这个模块）。原版的函数在 5B18B0～5B386B。
//        有依据的名字：类别 Sexy::BetaSupport（RTTI .?AVBetaSupport@Sexy@@，没有基底类别，虚表 675378 只有一格：5B1A50 删除式析构函数）、
//        大小 250h（SexyApp::InitPropertiesHook 在 5D5473 push 250h）、档名（公开框架 1.2 的 SexyApp.cpp 与 1.2、1.3 的 MiscBuild.cpp 都有它的 #include）、
//        建构式 BetaSupport(SexyApp*)（公开框架 1.2 的 SexyApp.cpp 有 new BetaSupport(this)）、Validate（同一个档的 SexyApp::PreDisplayHook）。
//        其余的函数名与成员名也都在测试版 PDB 的类别记录 Sexy::BetaSupport 里；参数名是推测的。
#ifndef __BETASUPPORT_H__
#define __BETASUPPORT_H__

#include "Common.h"
#include "Buffer.h"
#include "WinInetHTTPTransfer.h"

namespace Sexy
{

class SexyApp;

class BetaSupport
{
public:
	SexyApp*				mApp;				// +4
	HFONT					mDialogFont;		// +8：Tahoma 8 点；输入框、按钮与 "Email Address"／"Password"（名字照测试版 PDB）
	HFONT					mItalicsFont;			// +0C：Arial 8 点；登入视窗下方的说明文字（名字照测试版 PDB）
	HFONT					mBoldFont;			// +10：Tahoma 10 点粗体；"Please Wait"（名字与测试版 PDB 相同）
	int						mPeriodCount;			// +14：验证视窗的 1 号计时器每次加一，"Please Wait" 后面接 mPeriodCount % 10 个 " ."（名字照测试版 PDB）
	HWND					mHWnd;				// +18：登入视窗或验证视窗（名字与测试版 PDB 相同）
	HWND					mTextHWnd;		// +1C：验证视窗里显示 "Please Wait" 的 EDIT（名字照测试版 PDB）
	HWND					mNameHWnd;			// +20（名字照测试版 PDB）
	HWND					mPasswordHWnd;		// +24（名字照测试版 PDB）
	WinInetHTTPTransfer		mWinInetHTTPTransfer;			// +28（名字照测试版 PDB）
	bool					mAborted;			// +1CC：按了 Cancel／Abort 或关掉登入视窗（名字照测试版 PDB）
	bool					mDialogClosed;				// +1CD：讯息回圈结束的条件；建构式设成 true（名字照测试版 PDB）
	std::string				mBetaCommentURL;		// +1D0：伺服器回应的 ":COMMENTURL" 行（名字照测试版 PDB；原版没有地方读它）
	std::string				mDemoUploadFile;		// +1EC：原版只在建构式与析构式出现（名字照测试版 PDB）
	std::string				mName;			// +208：登录档的 "Name"（名字照测试版 PDB）
	std::string				mPassword;			// +224：登录档的 "Password"（名字与测试版 PDB 相同）
	bool					mValidated;			// +240：Validate 成功时设成 true（名字与测试版 PDB 相同；原版没有地方读它）
	std::map<std::string, Buffer> mDataLogs;	// +244：节点的值是 3Ch 位元组（5C3370 析构节点 +0C 的字串与 +28 的 Buffer）；原版只在建构式与析构式出现（名字照测试版 PDB）

public:
	BetaSupport(SexyApp* theApp);
	virtual ~BetaSupport();

	bool					Validate();
	// 测试版 map：public: bool RequestDemoUpload(const char*)（测试版 5B8B60）；参数名是推测的
	bool					RequestDemoUpload(const char* theFileName);
	// 测试版 PDB 的类别声明次序是 Validate、RequestDemoUpload、RequestComments、StoreDataLog（测试版 map 有它们的机器码：59DC50、5BF540）；参数名是推测的
	bool					RequestComments();
	void					StoreDataLog(const std::string& theName, const Buffer& theBuffer);

protected:
	// [1051] 以下的函数名都在测试版 PDB 的类别记录 Sexy::BetaSupport 里；参数名是推测的
	void					PositionDialog(HWND theWindow);
	void					WaitForDialogClose();
protected:
	// 依 0.9.9.1029 的修饰名，这两个视窗程序是 protected
	static LRESULT CALLBACK	ValidateWindowProc(HWND hWnd, UINT uMsg, WPARAM wParam, LPARAM lParam);
	static LRESULT CALLBACK	LoginWindowProc(HWND hWnd, UINT uMsg, WPARAM wParam, LPARAM lParam);
	// 测试版 map 与 PDB 的类别记录：SubmitWindowProc（protected static，测试版 5B8790）、
	//        SubmitDemoBufferThread（protected，5B2640）、SubmitDemoBufferThreadStub（protected static __cdecl，5B3DB0）、SubmitDemoBuffer（protected，5B8970）
	static LRESULT CALLBACK	SubmitWindowProc(HWND hWnd, UINT uMsg, WPARAM wParam, LPARAM lParam);
	void					SubmitDemoBufferThread();
	static void				SubmitDemoBufferThreadStub(void* theArg);
	bool					SubmitDemoBuffer();

protected:
	void					ReadFromRegistry();
	void					WriteToRegistry();
	std::string				GetBetaSiteDomainName();
	bool					GetLoginInfo();
	bool					ValidateWithServer();
};

};

#endif //__BETASUPPORT_H__
