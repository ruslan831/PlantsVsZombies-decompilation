#ifndef __DATAARRAY_H__
#define __DATAARRAY_H__

#include <new.h>
#include <string.h>
#include "TodDebug.h"
#include "TodCommon.h"

enum 
{
	DATA_ARRAY_INDEX_MASK = 65535,
	DATA_ARRAY_KEY_MASK = -65536,
	DATA_ARRAY_KEY_SHIFT = 16,
	DATA_ARRAY_MAX_SIZE = 65536,
	DATA_ARRAY_KEY_FIRST = 1
};

template <typename T> class DataArray
{
public:
	class DataArrayItem
	{
	public:
		T					mItem;
		unsigned int		mID;
	};
	
public:
	DataArrayItem*			mBlock;
	unsigned int			mMaxUsedCount;
	unsigned int			mMaxSize;
	unsigned int			mFreeListHead;
	unsigned int			mSize;
	unsigned int			mNextKey;
	const char*				mName;

public:
	DataArray();
	~DataArray();
	void DataArrayInitialize(unsigned int theMaxSize, const char* theName);
	void DataArrayDispose();
	// DataArrayFreeAll 的宣告排在 DataArrayFree 之前：1051 的 EffectSystem 末尾 446A80 FreeAll 在 446B30 Free 之前。
	//        连结（LTCG）的结果里，两个宣告对调时 DataArray<Reanimation>::DataArrayFree 就排到 FreeAll 前面；
	//        没有 LTCG 时不是这样：测试版 EffectSystem.obj 的 Free（4427D0、442840）在 FreeAll（442C60、442D60）之前
	void DataArrayFreeAll();
	void DataArrayFree(T* theItem);
	unsigned int DataArrayGetID(T* theItem);
	bool IterateNext(T*& theItem);
	T* DataArrayAlloc();
	T* DataArrayTryToGet(unsigned int theId);
	T* DataArrayGet(unsigned int theId);
};

// 成员函数定义在类的外面（证据在档尾）。有断言的五个函数排在测试版的行号上：断言把行号
//        编进机器码（测试版 DataArray<Zombie>::DataArrayGet 40CE10 里 push 3Bh＝第 59 行）
template <typename T>
T* DataArray<T>::DataArrayGet(unsigned int theId)
{
	TOD_ASSERT(DataArrayTryToGet(theId) != NULL, "Failed: DataArrayGet(0x%x) for %s", theId, mName);
	return &mBlock[theId & DATA_ARRAY_INDEX_MASK].mItem;

}

template <typename T>
T* DataArray<T>::DataArrayTryToGet(unsigned int theId)
{
	if (theId == 0)  // 说明见档尾（DataArrayTryToGet）
	{
		return NULL;
	}

	unsigned int aIndex = theId & DATA_ARRAY_INDEX_MASK;  // 说明见档尾（DataArrayTryToGet）

	if (aIndex >= mMaxSize)
	{
		return NULL;
	}

	DataArrayItem* aBlock = &mBlock[aIndex];

	if (aBlock->mID != theId)
	{
		return NULL;
	}

	return &aBlock->mItem;
}

template <typename T>
unsigned int DataArray<T>::DataArrayGetID(T* theItem)
{
	DataArrayItem* aItem = (DataArrayItem*)theItem;
	TOD_ASSERT(DataArrayGet(aItem->mID) == theItem, "Failed: DataArrayGetID(0x%x) for %s", theItem, mName);
	return aItem->mID;
}

template <typename T>
DataArray<T>::DataArray()
{
	mBlock = NULL;
	mMaxUsedCount = 0U;
	mMaxSize = 0U;
	mFreeListHead = 0U;
	mSize = 0U;
	mNextKey = 1U;
	mName = NULL;
}

template <typename T>
DataArray<T>::~DataArray()
{
	DataArrayDispose();
}

template <typename T>
void DataArray<T>::DataArrayInitialize(unsigned int theMaxSize, const char* theName)
{
	TOD_ASSERT(mBlock == NULL);
	mBlock = (DataArrayItem*)operator new[](sizeof(DataArrayItem) * theMaxSize);  // [1051] 原为 operator new。原版调用的是 operator new[]（内容只有 jmp operator new 的那个函数），和 DataArrayDispose 的 operator delete[] 成对
	mMaxSize = theMaxSize;
	// [1051] 原为 mNextKey = 1001U。原版每个阵列的初值都不一样，而且都等于 0xD000 + (((名称[1] << 8) + 名称[2]) & 0xFFF)：
	// zombies 0xDF6D、plants 0xDC61、projectiles 0xD26F、coins 0xDF69、lawnmowers 0xD177、griditems 0xD269、trails 0xD261、
	// reanims 0xD561、attachments 0xD474、particle systems／particles 0xD172、emitters 0xDD69（13 个阵列全部符合；算式是由这些数值归纳出来的）
	mName = theName;  // [1051] 原版先写 mName 再写 mNextKey（TodParticleHolder::InitializeHolder 的前两个阵列：518921 mov [edi+18h],名称 在 518928 mov [edi+14h],esi 之前；第三个阵列 51894E／51895A 次序相反）
	mNextKey = 0xD000U + ((((unsigned int)(unsigned char)theName[1] << 8) + (unsigned int)(unsigned char)theName[2]) & 0xFFFU);
}

template <typename T>
void DataArray<T>::DataArrayDispose()
{
	if (mBlock != NULL)
	{
		DataArrayFreeAll();
		// [1051] 原为 operator delete(mBlock);。原版内联的释放程序多数是 mov eax,[reg] / push eax
		//        （AttachmentHolder::~AttachmentHolder 40514A、405177；Board::~Board 40874F、408780、4087AF … 共 12 处里 11 处）；TodParticleHolder::~TodParticleHolder（518870）的三处是 eax、ecx、edx。
		//        推测有例外处理框架的函数里，delete 运算式的指针是变量（每次都给 eax），而直接把成员写成 operator delete[] 的引数
		//        是运算式暂存值（整个函数里 eax→ecx→edx 轮流，第二份编出来是 ecx）。
		//        调用的仍是 operator delete[]（61C19F）；转成 char* 所以不会调用元素的析构函数，行为不变
		delete[] (char*)mBlock;
		mBlock = NULL;
		mMaxUsedCount = 0U;
		mMaxSize = 0U;
		mFreeListHead = 0U;
		mSize = 0U;
		mName = NULL;
	}
}

// 这里到 DataArrayAlloc 之间空着：测试版 DataArrayInitialize 的断言在第 118 行、DataArrayAlloc 的 { 在第 158 行，中间写了什么看不出来（没有实例）；
//        IterateNext 在测试版没有自己的实例，它有 23 行、放不进这里，排到最后面





template <typename T>
T* DataArray<T>::DataArrayAlloc()
{
	TOD_ASSERT(mSize < mMaxSize, "Data array full: %s", mName);
	TOD_ASSERT(mFreeListHead <= mMaxUsedCount, "DataArrayAlloc error in %s", mName);
	unsigned int aNext = mMaxUsedCount;


	if (mFreeListHead == mMaxUsedCount)
	{


		mMaxUsedCount++;
		mFreeListHead = mMaxUsedCount;
	}
	else
	{

		aNext = mFreeListHead;
		DataArrayItem* aItem = &mBlock[mFreeListHead];


		mFreeListHead = aItem->mID;
	}

	DataArray<T>::DataArrayItem* aNewItem = &mBlock[aNext];

	memset(aNewItem, 0, sizeof(T));  // [1051] 原为 sizeof(DataArrayItem)。原版清零的大小不含 mID（Plant 的 DataArrayAlloc：push 148h; push 0; push edi; call _memset）

	// 原为 (mNextKey++ << …) | aNext 与一行的 if。测试版 46C9B0（DataArray<Reanimation>）的行号：187 读 mNextKey、189 存 mID、
	//        191 mNextKey 加 1、192 比 10000h、195 设 1＝加 1 是存 mID 之后的另一句，if 有大括号（测试版那边指令次序两种写法相同；先存进 anId 时暂存器才是测试版的 eax，直接写进 mID 时是 ecx。1051 的建置两种写法编出来相同：对照建置）
	unsigned int anId = (mNextKey << DATA_ARRAY_KEY_SHIFT) | aNext;

	aNewItem->mID = anId;

	mNextKey++;
	if (mNextKey == DATA_ARRAY_MAX_SIZE)
	{

		mNextKey = 1;
	}

	mSize++;


	new (aNewItem)T();

	return (T*)aNewItem;
}

template <typename T>
void DataArray<T>::DataArrayFree(T* theItem)
{
	DataArrayItem* aItem = (DataArrayItem*)theItem;
	TOD_ASSERT(DataArrayGet(aItem->mID) == theItem, "Failed: DataArrayFree(0x%x) in %s", theItem, mName);


	theItem->~T();






	// [1051] 原为 aItem->mID = mFreeListHead; mFreeListHead = anId;（编出来先写 mID、再 mSize--，mFreeListHead 最后写）。原版内联处都是先写 mFreeListHead、
	//        再写 mID、最后 mSize--：TodParticleEmitter::DeleteParticle 51752F movzx esi,word ptr [edi+9Ch] / 517536 mov ecx,[eax+44h] / 51753C mov [eax+0Ch],esi /
	//        51753F mov [edi+9Ch],ecx / 517545 add [eax+10h],edx（先取出 mFreeListHead 时编出来是这个次序，上游的写法不是）。结果相同。
	unsigned int anId = aItem->mID & DATA_ARRAY_INDEX_MASK;
	unsigned int aFreeListHead = mFreeListHead;
	mFreeListHead = anId;
	aItem->mID = aFreeListHead;

	mSize--;
}

template <typename T>
void DataArray<T>::DataArrayFreeAll()
{
	for (T* aItem = NULL; IterateNext(aItem); )
	{
		DataArrayFree(aItem);
	}
	// [1051] 原为先写 mFreeListHead 再写 mMaxUsedCount。原版（DataArray<TodParticle>，0x446A5F）mov [eax+0Ch],ebx 在前、
	// 0x446A62 mov [eax+4],ebx 在后；这两句编出来的次序和源码相反
	mMaxUsedCount = 0U;
	mFreeListHead = 0U;
}

template <typename T>
bool DataArray<T>::IterateNext(T*& theItem)
{
	DataArray<T>::DataArrayItem* aItem = (DataArray<T>::DataArrayItem*)theItem;
	if (aItem == NULL)
		aItem = &mBlock[0];
	else
		aItem++;

	// [1051] 原为先算进局部变量 aLast = &mBlock[mMaxUsedCount] 再比较。界限直接写在循环条件里：单独的函数体
	// 两种写法相同（0x41E240，界限提到循环外），但内联进“外层循环里有写入”的函数之后，原版在内层循环里每圈重算
	// （DataArrayFreeAll 0x446A48～0x446A51：mov edx,[eax+4] / lea edx,[edx+edx*4] / shl edx,5 / add edx,[eax]），
	// 而且 this 因此用 eax 传（0x518883 mov eax,edi / call 0x446A10）
	while ((unsigned int)aItem < (unsigned int)&mBlock[mMaxUsedCount])
	{
		if (aItem->mID & DATA_ARRAY_KEY_MASK)
		{
			theItem = (T*)aItem;
			return true;
		}
		aItem++;
	}
	theItem = (T*)-1;  // [1051] 上游没有这行（只写在 Board::IterateZombies 等包装函数里）；原版 IterateNext 走完时自己就把 theItem 设成 -1（例：0x41E240）
	return false;
}

// 这十一个成员函数上游定义在类的大括号里面；这里写在类的后面（不加 inline），次序照测试版行号表的次序。证据：
//        (1) 测试版 PDB：DataArray 的 61 个函数实例没有一个记为 marked inline（写在类里面的、或者写了 inline 的都会有这个标记：
//            单独编译的小例子、同一批标头里的 TodList 与 TodAllocator 都是这样）
//        (2) 测试版行号表：相邻两个函数之间隔三行（多出来的一行就是 template 那一行）；建构函数的九行正好放进 99～107
//        (3) 1051 的函数次序：Board.obj 的 std::operator+（41E290、41E340）与 basic_string::append（41DC70、41E3E0）的位置：
//            定义写在类里面时排不对，写在类外面时和 1051 相同
// 各函数在测试版 dataarray.h 的行号（函数体的 { 到 }）与断言的行号（测试版机器码里 push 的值）：
//            DataArrayGet          58～62     断言 59（DataArray<Zombie>::DataArrayGet 40CE10：push 3Bh）
//            DataArrayTryToGet     66～87
//            DataArrayGetID        91～95     断言 93（40CE80：push 5Dh）
//            建构函数              99～107（推测：九行正好）
//            解构函数             111～113
//            DataArrayInitialize  117 起（推测） 断言 118（内联在 AttachmentHolder::InitializeHolder 405230：push 76h）
//            DataArrayAlloc       158～204    断言 159、160（40A1F0：push 9Fh、push 0A0h）
//            DataArrayFree        208～229    断言 210（4106E0：push 0D2h）
//            DataArrayFreeAll     233～242
//        各函数的 {、断言和里面各句都排在测试版的行号上（例外见档尾）
//        DataArrayDispose 在测试版没有自己的实例，位置是推测的

// ======== 档尾的说明 ========
// 标头里每一句都照测试版行号表排，已知的例外是 DataArrayFree 的 223、224 两句（这三条指令测试版都记在 225）。
// 行号由测试版各模组里这个标头的行号区块对出来。有些地方没有空行可放说明：
// 短的写在那一句的行尾，成段的写在这里，原处的行尾有记号。
//
// ---- DataArrayTryToGet ----
// [1051] 写法由机器码反推（0x453CB0、0x5331C0、0x4733F0）：theId 为 0 时独立返回；索引取低 16 位（独立的函数体编成 movzx）；
// 最后是 if 形式（内联后紧接着判空时只剩 cmp; jne）
// [1051] 最后一句原为 return aBlock->mID == theId ? &aBlock->mItem : nullptr;。原版内联在 UpdateSpawning 的 51719F je 5171A7：
//        失败（mov [esp+14h],esi / jmp）在前、成功在后 → 先判不相等返回 NULL（其他内联处与独立的 TryToGet 都不变）
// 索引写成 theId & DATA_ARRAY_INDEX_MASK（上游同），不是 (unsigned short)theId（值相同）：测试版 DataArrayGet（40CE10 等）断言里内联的 TryToGet 与
//        return 共用一条 and eax,0FFFFh＝同一个式子
// 三个 if 的单一句加大括号：测试版行号表 67／69、74／76 之间各空一行＝大括号的位置；81 与 } 的 87 之间正好放得下 { return NULL; }、空行、最后的 return
//
//

#endif