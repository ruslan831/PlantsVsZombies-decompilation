#ifndef __SEXYCACHE_H__
#define __SEXYCACHE_H__

#include "Common.h"
#include "CritSect.h"

namespace Sexy
{

// [1051] 原版有、公开的 1.30 没有的模块：通过共享内存与窗口消息和外部工具 SexyCache.exe 沟通的缓存。
//        没有现成的原始码，照原版机器码写（函数 5BA7F0～5BAF7E、全局物件 75B2D4、动态初始化 650600）。
//        类名、函数名和四个成员名都在测试版 1029 的 PDB 类别记录 Sexy::SexyCache 里，SexyCacheData 的四个成员名在型别记录 Sexy::SexyCacheData 里；
//        结构 SexyCacheReq（连同它的成员名）与函数参数的名字是推测的。
//        大小 38h：mCritSect（+0，18h）、mSexyCacheData（+18h，10h）、mSexyCacheMessage（+28h）、mAllocDataMap（+2Ch，头节点 +30h、个数 +34h）

// [1051] 构造函数 5BA850 从共享内存 "SexyCacheData" 整段复制的 10h 字节（MapViewOfFile 的大小 10h，四个 dword 依序复制）；
//        1051 只用到 +4 的窗口（SendMessageA 的第一个引数 [75B2F0]），其余三格没有别的地方读
struct SexyCacheData
{
	int						mVersion;
	HWND					mHWnd;
	int						mCachedItemCount;
	int						mCacheSize;
};

// [1051] 请求用的共享内存开头的结构，大小 304h（AllocSetData 5BACA0、GetData 5BA940）：
//        +0 路径（strcpy）、+100h 类型（strcpy，例如 "Buffer"）、+300h 数据的长度，数据接在 +304h；+100h 那一格是否真的是 512 字节看不出来
struct SexyCacheReq
{
	char					mPath[256];
	char					mType[512];
	int						mDataSize;
};

class SexyCache
{
public:
	// [1051] 键是映射出来的位址（AllocSetData 记的是数据的位址＝映射的开头＋304h），值是档案映射的句柄（HANDLE）；find 5BD2F0 用无号数比较（5BD305 jae、5BD32A jb）
	typedef std::map<void*, HANDLE> DataMap;

	CritSect				mCritSect;
	SexyCacheData			mSexyCacheData;
	UINT					mSexyCacheMessage;
	DataMap					mAllocDataMap;

public:
	SexyCache();

	bool					Connected();
	void					Disconnect();
	bool					HadCachedObjects();  // 照测试版 PDB 的声明（SexyCache 0x6D62 第 8 项，public）：测试版与 1051 都没有本体
	void					CheckFileChanges();  // 同上（第 9 项）
	bool					GetData(const std::string& thePath, const std::string& theType, void** theData, int* theDataSize);
	void					FreeGetData(void* theData);
	void					SetFileDeps(const std::string& thePath, const std::string& theType, const std::string& theDeps);  // 参数次序照测试版 1029 的 5AEC70（路径、类型、依赖）
	void*					AllocSetData(const std::string& thePath, const std::string& theType, int theDataSize);
	void					FreeSetData(void* theData);
	bool					SetData(void* theData);
};

extern SexyCache gSexyCache;

}

#endif
