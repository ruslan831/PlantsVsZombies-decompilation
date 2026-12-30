// [1051] 这个档是从 1.0.0.1051 的机器码写出来的（公开的 PopCap 框架没有这个类别）。原版的函数在 5AD110～5AE17D，
//        紧接在 HTTPTransfer（5ABA40～5AD10F）之后、DirectXErrorString（5AE180 起）之前；只有 BetaSupport 用它。
//        有依据的名字：类别 Sexy::WinInetHTTPTransfer（RTTI .?AVWinInetHTTPTransfer@Sexy@@，没有基底类别，虚表 675380 只有一格：
//        5AD210 删除式析构函数）。档名 wininethttptransfer.h 在测试版 1014 与 1029 的 PDB 里（LawnApp.obj 的来源档清单）；.cpp 的档名是照它推测的（上游的 MiscBuild.cpp 没有列它）。
//        其余的函数名、成员名与结果码的名字都和测试版 PDB 的类别记录 Sexy::WinInetHTTPTransfer 相同；参数名是推测的。
#ifndef __WININETHTTPTRANSFER_H__
#define __WININETHTTPTRANSFER_H__

#include "Common.h"

namespace Sexy
{

// 这个前置宣告是推测的：1051 的 BetaSupport 虚表（675378）在 WinInetHTTPTransfer 的（675380）之前，整体最佳化照类别第一次宣告的
//        先后排同一个目的档的虚表（小型实验）；MiscBuild 里 WinInetHTTPTransfer 的函数（5AD110 起）排在 BetaSupport 的
//        （5B18B0 起）之前，所以 BetaSupport 在 WinInetHTTPTransfer 定义之前就已经被宣告过。原版是在哪里宣告的不知道
class BetaSupport;

class WinInetHTTPTransfer
{
public:
	// [1051] 结果码：0～4 和 HTTPTransfer 相同，其余的值和 HTTPTransfer 不同（6 是中止，见 5AE0F0；8 是网址拆不开，见 5ADA8A；
	//        10 是 InternetReadFile 失败，见 5ADD78；11 是 CreateThread 或 fwrite 失败，见 5ADCAE、5ADDD9）。名字与值都和测试版 PDB 的列举 Sexy::WinInetHTTPTransfer::EResult 相同；
	//        其中 5、7、9 这三个值，1051 的这个类别没有写进 mResult
	enum EResult
	{
		RESULT_DONE = 0,
		RESULT_NOT_STARTED = 1,
		RESULT_NOT_COMPLETED = 2,
		RESULT_NOT_FOUND = 3,
		RESULT_HTTP_ERROR = 4,
		RESULT_HTTP_REDIRECT = 5,
		RESULT_ABORTED = 6,
		RESULT_SOCKET_ERROR = 7,
		RESULT_INVALID_ADDR = 8,
		RESULT_CONNECT_FAIL = 9,
		RESULT_DISCONNECTED = 10,
		RESULT_INTERNAL_ERROR = 11
	};

	// 测试版 PDB 的类别记录 Sexy::WinInetHTTPTransfer 里下面 24 个数据成员都是 private；类外用 GetResultCode() 读 mResult
private:
	// [1051] 大小 1A4h（BetaSupport 的 +28 到 +1CB）。成员的位移与用途见各行；名字、型别与次序和测试版 PDB 的类别记录相同
	std::string				mSpecifiedBaseURL;	// +4：Get 设成 ""
	std::string				mSpecifiedRelURL;	// +20：Get 设成网址
	std::string				mURL;				// +3C
	std::string				mProto;				// +58："://" 前面的部分
	std::string				mUserName;			// +74：网址里 "@" 前面、":" 前面的部分（InternetConnectA 的使用者名称）
	std::string				mUserPass;			// +90：网址里 "@" 前面、":" 后面的部分（InternetConnectA 的密码）
	std::string				mHost;				// +AC
	int						mPort;				// +C8："https" 是 443，其余 80，网址里有埠号就用它
	std::string				mPath;				// +CC
	std::string				mAction;				// +E8：GetHelper 设成 "GET"；TransferThreadProc 比对 "POST"
	std::string				mUserAgent;			// +104
	std::string				mPostContentType;			// +120：POST 时交给 HttpSendRequestA
	std::string				mPostData;			// +13C：POST 时交给 HttpSendRequestA
	FILE*					mFP;				// +158：不是 NULL 而且 mUsingFile 时，内容写进这个档（推测由 SetOutputFile 打开；1051 里没有打开它的代码）
	bool					mUsingFile;			// +15C
	std::string				mContent;			// +160
	int						mContentLength;		// +17C：Reset 与 TransferThreadProc 清成 0，1051 没有地方读它
	int						mCurContentLength;			// +180：同上
	bool					mTransferPending;	// +184
	bool					mThreadRunning;		// +185
	bool					mExiting;			// +186
	bool					mAborted;			// +187
	EResult					mResult;			// +188；型别照测试版 PDB
	CRITICAL_SECTION		mFileCritSection;			// +18C

protected:
	// 测试版 PDB 的类别成员表（0x6DEC）：protected、非 static，排在 protected 段的第一个；1051 与测试版都没有它的机器码。参数名照 HTTPTransfer::GetAbsURL
	std::string				GetAbsURL(const std::string& theBaseURL, const std::string& theRelURL);
	void					PrepareTransfer(const std::string& theURL);
	void					StartTransfer();
	void					GetHelper(const std::string& theURL);
	// 测试版 map：protected: void PostHelper(const std::string&, const std::string&, const char*)（测试版 5AE910）；1051 没有它的机器码。参数名是推测的
	void					PostHelper(const std::string& theURL, const std::string& theParams, const char* theBoundary);
	void					Fail(EResult theResult);
	void					TransferThreadProc();
public:
	static void				TransferThreadProcStub(void* theArg);

public:
	WinInetHTTPTransfer();
	WinInetHTTPTransfer(const WinInetHTTPTransfer&);  // 照测试版 PDB 的声明（类别记录 0x6DED 第 3 项的第一个多载：复制构造函数，public，不是编译器产生的）；测试版与 1051 都没有它的机器码，这里没有写本体
	WinInetHTTPTransfer&	operator=(const WinInetHTTPTransfer&);  // 同上（第 4 项：operator=，public，不是编译器产生的）
	virtual ~WinInetHTTPTransfer();

	// 测试版 PDB 的类别成员表（0x6DEC）有这两个多载，在析构函数之后；测试版与 1051 都没有它们的机器码，这个版本没有写本体，参数名是推测的
	bool					SetOutputFile(const std::string& theFileName);
	bool					SetOutputFile(const std::wstring& theFileName);
	void					Get(const std::string& theURL);
	void					Get(const std::string&, const std::string&);  // 照测试版 PDB 的多载（第 7 项的第一个多载，public）；测试版与 1051 都没有它的机器码，这里没有写本体
	void					Post(const std::string&, const std::string&);  // 同上（第 8 项的第二个多载，public）
	void					Post(const std::string&, const std::string&, const std::string&);  // 同上（第 8 项的第一个多载，public）
	// 测试版 map：public: void PostMultiPart(const std::string&, const std::string&, const std::string&)（测试版 5B0E20）；1051 没有它的机器码。参数名是推测的
	void					PostMultiPart(const std::string& theURL, const std::string& theParams, const std::string& theBoundary);
	void					PostMultiPart(const std::string&, const std::string&, const std::string&, const std::string&);  // 照测试版 PDB 的多载（第 9 项的第一个多载，public）；测试版与 1051 都没有它的机器码，这里没有写本体
	void					Reset();
	void					Abort();
	void					WaitFor();
	// 测试版 PDB 的类别成员表：public EResult GetResultCode()（在 WaitFor 与 GetContent 之间）；测试版 map 没有它的机器码、
	//        LawnApp::BetaSubmit（测试版 452514～45251A）直接读 +1B0（BetaSupport+28 的 mResult）＝它是标头档里的 inline
	EResult					GetResultCode() const { return mResult; }	// const：测试版 PDB 的类别记录是 EResult () const
	std::string				GetContent();
};

};

#endif //__WININETHTTPTRANSFER_H__
