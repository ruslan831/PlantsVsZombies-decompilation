#include "SexyCache.h"
#include "AutoCrit.h"

using namespace Sexy;

// [1051] 全局物件在 75B2D4（大小 38h）。动态初始化 650600：push 75B2D4、呼叫构造函数 5BA850、atexit（650F60 跳到 5BA7F0）；
//        5BA7F0 只解构 mAllocDataMap（5BF2C0）与 mCritSect（5AF3E0），也就是隐式的析构函数
SexyCache Sexy::gSexyCache;

// [1051] 原版 5BA850：先把 +28h、+1Ch、+18h 设成 0，打开共享内存 "SexyCacheData"（OpenFileMappingA(F001Fh, FALSE, …)），
//        打开了就映射 10h 字节、整段复制到 mSexyCacheData、解除映射、关闭，再 RegisterWindowMessageA("SexyCacheMessage")
//0x5BA850
SexyCache::SexyCache()
{
	mSexyCacheMessage = 0;
	mSexyCacheData.mHWnd = NULL;
	mSexyCacheData.mVersion = 0;

	HANDLE aMapping = OpenFileMappingA(FILE_MAP_ALL_ACCESS, FALSE, "SexyCacheData");
	if (aMapping != NULL)
	{
		SexyCacheData* anInfo = (SexyCacheData*)MapViewOfFile(aMapping, FILE_MAP_ALL_ACCESS, 0, 0, sizeof(SexyCacheData));
		mSexyCacheData = *anInfo;
		UnmapViewOfFile(anInfo);
		CloseHandle(aMapping);
		mSexyCacheMessage = RegisterWindowMessageA("SexyCacheMessage");
	}
}

//0x5BA920
bool SexyCache::Connected()
{
	return mSexyCacheMessage != 0;
}

//0x5BA930
void SexyCache::Disconnect()
{
	mSexyCacheMessage = 0;
}

// [1051] 原版 5BA940（GetData：名字在测试版 PDB 的类别记录 Sexy::SexyCache 里）：建立请求用的共享内存 "SexyCacheReq#<执行绪代码>"（304h 字节），填路径与类型，
//        SendMessageA(窗口, 消息, 0, 执行绪代码)；回传不是 0 就打开 "SexyCacheData#<回传值>"，映射请求里写回的长度，
//        把位址交给呼叫端并记进 mAllocDataMap（进出临界区）；最后解除并关闭请求用的共享内存。
//        原版自己对齐堆叠（5BA943 and esp,-8）；
//        呼叫端里有没对齐的（586050、5C73B0 的开头没有 and esp）
//0x5BA940
bool SexyCache::GetData(const std::string& thePath, const std::string& theType, void** theData, int* theDataSize)
{
	if (mSexyCacheMessage == 0)
		return false;

	char aReqName[256];
	sprintf(aReqName, "SexyCacheReq#%d", GetCurrentThreadId());
	HANDLE aReqMapping = CreateFileMappingA(INVALID_HANDLE_VALUE, NULL, PAGE_READWRITE, 0, sizeof(SexyCacheReq), aReqName);
	SexyCacheReq* aReq = (SexyCacheReq*)MapViewOfFile(aReqMapping, FILE_MAP_ALL_ACCESS, 0, 0, sizeof(SexyCacheReq));
	strcpy(aReq->mPath, thePath.c_str());
	strcpy(aReq->mType, theType.c_str());
	aReq->mDataSize = 0;

	bool aSuccess = false;
	int aResult = SendMessageA(mSexyCacheData.mHWnd, mSexyCacheMessage, 0, GetCurrentThreadId());
	if (aResult != 0)
	{
		char aDataName[256];
		sprintf(aDataName, "SexyCacheData#%d", aResult);
		HANDLE aDataMapping = OpenFileMappingA(FILE_MAP_ALL_ACCESS, FALSE, aDataName);
		if (aDataMapping != NULL)
		{
			void* aData = MapViewOfFile(aDataMapping, FILE_MAP_ALL_ACCESS, 0, 0, aReq->mDataSize);
			*theData = aData;
			AutoCrit anAutoCrit(mCritSect);
			mAllocDataMap.insert(DataMap::value_type(aData, aDataMapping));
			aSuccess = true;
		}
		*theDataSize = aReq->mDataSize;
	}

	UnmapViewOfFile(aReq);
	CloseHandle(aReqMapping);
	return aSuccess;
}

// [1051] 原版 5BAB50（FreeGetData：名字在测试版 PDB 的类别记录 Sexy::SexyCache 里）：在 mAllocDataMap 里找到就解除映射（就是记下的位址）、关闭、删掉。
//        原版自己对齐堆叠（5BAB53 and esp,-8），和 GetData 一样
//0x5BAB50
void SexyCache::FreeGetData(void* theData)
{
	AutoCrit anAutoCrit(mCritSect);
	DataMap::iterator anItr = mAllocDataMap.find(theData);
	if (anItr != mAllocDataMap.end())
	{
		UnmapViewOfFile(anItr->first);
		CloseHandle(anItr->second);
		mAllocDataMap.erase(anItr);
	}
}

// [1051] 原版 5BAC30：把 theDeps 连同结尾的 0 当成数据送出（SendMessageA 的 wParam 是 2）。
//        参数的次序照测试版 1029 的 5AEC70（路径、类型、依赖）：AllocSetData 用第 2 个，长度与 memcpy 用第 3 个。
//        1051 的 7 个呼叫端（54AC15、54AF84、54B113、586431、5865A3、5900B5、5C7359）和这个次序相合：
//        字面字串转成的暂存先建，其余的引数由右到左建——
//        例如 54ABC4 先建 "Buffer" 的暂存，然后 54ABE5 建第 3 个引数、54ABFC 建第 1 个；
//        DDImage::WriteToCache（586230）在 5864A1～58656B 先建依赖字串，
//        58658E 才建类型字串
//0x5BAC30
void SexyCache::SetFileDeps(const std::string& thePath, const std::string& theType, const std::string& theDeps)
{
	void* aData = AllocSetData(thePath, theType, theDeps.length() + 1);
	if (aData != NULL)
	{
		memcpy(aData, theDeps.c_str(), theDeps.length() + 1);
		SendMessageA(mSexyCacheData.mHWnd, mSexyCacheMessage, 2, GetCurrentThreadId());
		FreeSetData(aData);
	}
}

// [1051] 原版 5BACA0：建立 "SexyCacheReq#<执行绪代码>"（304h＋数据长度），填路径、类型与长度，
//        把数据的位址（映射的开头＋304h）记进 mAllocDataMap 并回传；没有连上就回传 NULL
//0x5BACA0
void* SexyCache::AllocSetData(const std::string& thePath, const std::string& theType, int theDataSize)
{
	if (mSexyCacheMessage == 0)
		return NULL;

	char aReqName[256];
	sprintf(aReqName, "SexyCacheReq#%d", GetCurrentThreadId());
	HANDLE aMapping = CreateFileMappingA(INVALID_HANDLE_VALUE, NULL, PAGE_READWRITE, 0, sizeof(SexyCacheReq) + theDataSize, aReqName);
	SexyCacheReq* aReq = (SexyCacheReq*)MapViewOfFile(aMapping, FILE_MAP_ALL_ACCESS, 0, 0, sizeof(SexyCacheReq) + theDataSize);
	strcpy(aReq->mPath, thePath.c_str());
	strcpy(aReq->mType, theType.c_str());
	aReq->mDataSize = theDataSize;

	AutoCrit anAutoCrit(mCritSect);
	void* aData = aReq + 1;
	mAllocDataMap.insert(DataMap::value_type(aData, aMapping));
	return aData;
}

// [1051] 原版 5BAE00：和 FreeGetData 一样，只是解除映射的位址要减回 304h
//0x5BAE00
void SexyCache::FreeSetData(void* theData)
{
	AutoCrit anAutoCrit(mCritSect);
	DataMap::iterator anItr = mAllocDataMap.find(theData);
	if (anItr != mAllocDataMap.end())
	{
		UnmapViewOfFile((SexyCacheReq*)anItr->first - 1);
		CloseHandle(anItr->second);
		mAllocDataMap.erase(anItr);
	}
}

// [1051] 原版 5BAEF0：在 mAllocDataMap 里找得到才 SendMessageA(窗口, 消息, 1, 执行绪代码)；回传 -1 就当成断线（消息设成 0）。
//        原版在 LeaveCriticalSection 之前读 end()、做迭代器的检查，之后才比指针（cmp [esp+0C],esi），没有例外框架（find 不会丢例外）。
//        用具名的迭代器，并在区块里算 aFound；直接比 find 的暂存结果时，单独编译的本函数在离开之前就 setne，和测试版 5A1020 不同
//0x5BAEF0
bool SexyCache::SetData(void* theData)
{
	bool aFound;
	{
		AutoCrit anAutoCrit(mCritSect);
		DataMap::iterator anItr = mAllocDataMap.find(theData);
		aFound = anItr != mAllocDataMap.end();
	}
	if (!aFound)
		return false;

	if (SendMessageA(mSexyCacheData.mHWnd, mSexyCacheMessage, 1, GetCurrentThreadId()) == -1)
	{
		mSexyCacheMessage = 0;
		return false;
	}
	return true;
}

// [1051] 原版这四个函数排在缓存模块之后、EncodingParser 之前，次序是 SMemW（5BAF90）、SMemWStr（5BAFA0）、SMemR（5BAFE0）、SMemRStr（5BAFF0）；
//        上游写在 Common.cpp 的最后（声明在 Common.h）；参数的类型照测试版 1029 的修饰名：游标 void**、长度 int、
//        SMemRStr 的字符串是指针（上游是 void*&、size_t、std::string&）。
//        SMemWStr／SMemRStr 只有字型的缓存读写（ImageFont::WriteToCache 58F730、ReadFromCache 58EE30）用到
void Sexy::SMemW(void** _Dst, const void* _Src, int _Size)
{
	memcpy(*_Dst, _Src, _Size);
	*_Dst = (void*)((unsigned int)*_Dst + _Size);
}

//0x5BAFA0
void Sexy::SMemWStr(void** _Dst, const std::string& theString)
{
	size_t aStrLen = theString.size();
	SMemW(_Dst, &aStrLen, sizeof(aStrLen));
	SMemW(_Dst, theString.c_str(), aStrLen);
}

//0x5BAFE0
void Sexy::SMemR(void** _Src, void* _Dst, int _Size)
{
	memcpy(_Dst, *_Src, _Size);
	*_Src = (void*)((unsigned int)*_Src + _Size);
}

//0x5BAFF0
void Sexy::SMemRStr(void** _Src, std::string* theString)
{
	size_t aStrLen;
	SMemR(_Src, &aStrLen, sizeof(aStrLen));
	theString->resize(aStrLen);
	SMemR(_Src, (void*)theString->c_str(), aStrLen);
}
