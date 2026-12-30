#ifndef __TODLIST_H__
#define __TODLIST_H__

const int MAX_GLOBAL_ALLOCATORS = 128;  // 原为宏；测试版 PDB 的全域符号流有同名同值的 const int

#include "TodDebug.h"

struct TodAllocator  // 测试版 PDB（TodAllocator 0x18F3，栏位清单 0x18F2）：九个方法在前、五个资料成员在后（原为资料成员在前）
{
    void                Initialize(int theGrowCount, int theItemSize);
    void                Dispose();
    void                FreeAll();
    void*               Alloc(int theItemSize);
    void*               Calloc(int theItemSize);
    void                Free(void* theItem, int theItemSize);
    void                Grow();
    bool                IsPointerFromAllocator(void* theItem);
    bool                IsPointerOnFreeList(void* theItem);

    void*				mFreeList;
    void*				mBlockList;
    int					mGrowCount;
    int					mTotalItems;
    int					mItemSize;
};
extern int gNumGobalAllocators;
extern TodAllocator gGobalAllocators[MAX_GLOBAL_ALLOCATORS];

inline void* TodAllocator::Alloc(int theItemSize)
{
	mTotalItems++;
	if (mFreeList == NULL)
		Grow();

	void* anItem = (void*)mFreeList;
	mFreeList = *(void**)mFreeList;  // [1051] 原为 *(void**)anItem。经由 anItem 取值时编译器认定 anItem 非空，TodList::AddTail／AddHead 里的 if (aNode) 被折掉； 原版留着这个判断（AddTail 445242 test eax,eax / 44524D je，AddHead 4701F7 / 470208）
	return anItem;
}

inline void* TodAllocator::Calloc(int theItemSize)
{
	void* anItem = Alloc(theItemSize);
	memset(anItem, 0, theItemSize);
	return anItem;
}
inline void TodAllocator::Free(void* theItem, int theItemSize)
{
	mTotalItems--;

	TOD_ASSERT(IsPointerFromAllocator(theItem));
	TOD_ASSERT(!IsPointerOnFreeList(theItem));


	*(void**)theItem = mFreeList;  // 将原可用区域头存入 [*theItem] 中
	mFreeList = theItem;  // 将 theItem 设为新的可用区域头
}

inline void TodAllocator::Initialize(int theGrowCount, int theItemSize)
{

	TOD_ASSERT(theItemSize >= sizeof(void*));

	// [1051] 原版写入的顺序是 mFreeList、mBlockList、mTotalItems、mItemSize、mGrowCount（内联在 0x518966～0x518975；原为 …mGrowCount、mTotalItems、mItemSize）
	mFreeList = NULL;
	mBlockList = NULL;
	mTotalItems = 0;
	mItemSize = theItemSize;
	mGrowCount = theGrowCount;
	Grow();  // [1051] 设完栏位就立刻配置第一块（518978 呼叫 Grow；测试版 50C28C 相同）
	}

inline void TodAllocator::Dispose()
{
	FreeAll();
}


inline void TodAllocator::FreeAll()
{

	for (void* aBlock = mBlockList; aBlock != NULL; )
	{
		void* aNext = *(void**)aBlock;
		TodFree(aBlock);
		aBlock = aNext;
	}

	mBlockList = NULL;
	mFreeList = NULL;
	mTotalItems = 0;
}

inline void TodAllocator::Grow()  //0x4438C0
{
	TOD_ASSERT(mGrowCount > 0);
	TOD_ASSERT(mItemSize >= sizeof(void*));

	int aItemSize = mItemSize;  // [1051] 原版先把 mItemSize 读进暂存器（0x4438C4 mov edi,[esi+0x10]），循环里用它递增（0x4438F7 add eax,edi）， 而且 aBlock+4 是过了循环条件才算（0x4438E7）：每一项的位址由索引算出（原为指针逐项往后加 mItemSize）

	void* aBlock = TodMalloc(mGrowCount * aItemSize + 4);




	*(void**)aBlock = mBlockList;
	mBlockList = aBlock;

	void* aFreeList = mFreeList;
	for (int i = 0; i < mGrowCount; i++)
	{
		void* aItem = (void*)((uint)aBlock + 4 + i * aItemSize);
		*(void**)aItem = aFreeList;
		aFreeList = aItem;
	}

	mFreeList = aFreeList;
}

inline bool TodAllocator::IsPointerFromAllocator(void* theItem)
{
	size_t aBlockSize = mGrowCount * mItemSize;  // 每次“Grow”的内存大小，即每个区块的内存大小



	for (void* aPtr = mBlockList; aPtr != NULL; )  // 下一个区块在回圈里取、余数是有符号的：照测试版 43D3D0 的机器码写（只有断言用到，1051 没有机器码）
	{
		uint aItemPtr = (uint)theItem;
		// 区块的首个四字节为额外申请的、用于存储指向下一区块的指针的区域
		uint aBlockPtr = (uint)aPtr + sizeof(void*);
		aPtr = *(void**)aPtr;  // 测试版算出第一项的位址之后马上取下一个区块（43D3E7 lea edx,[ecx+4] / 43D3EA cmp esi,edx / 43D3EC mov ecx,[ecx]）

		if (aItemPtr >= aBlockPtr && aItemPtr < aBlockPtr + aBlockSize && (int)(aItemPtr - aBlockPtr) % mItemSize == 0)  // 判断 theItem 是否位于当前区块内且指向某一项的起始地址；测试版是 cdq / idiv











			return true;
	}

	return false;
}

inline bool TodAllocator::IsPointerOnFreeList(void* theItem)
{
	for (void* aPtr = mFreeList; aPtr != NULL; aPtr = *(void**)aPtr)
		if (theItem == aPtr)
			return true;
	return false;
}

// 上面九个函数里 Grow 以外的八个上游写在 TodList.cpp；这里写在标头里、加 inline（原版也在这个标头里）：
//        测试版 PDB 的模组清单没有 TodList.obj；测试版 map 的 IsPointerFromAllocator（43D3D0）、Free（43DF20）、
//        FreeAll（441410）是 f i，PDB 记为 marked inline；Free 的两个断言推入的档名是 c:\popcap\lawn\todlib\TodList.h
//        （65B08C，行号 50、51），TodCommon.obj 的 FindGlobalAllocator（50C1D0）里有一个内联进来的断言也是这个档名
//        （行号 61，Initialize 的断言）；Calloc、Initialize 有别的档呼叫，测试版 map 却没有它们的符号（都被内联了）。
//        Grow 的两个断言在测试版 TodList.h 的第 95、96 行（43D33F push 5Fh、43D371 push 60h）。
// TodAllocator::Grow 上游也写在 TodList.cpp（原版没有 TodList.cpp）：测试版 map 在 Definition.obj（43D330，该档的第一个函数）；1051 的 4438C0 在 DataWriter 的最后一个函数（443810）之后、Definition 的范围开头
// 这里也写成标头里的 inline：测试版 map 的 43D330 是 f i（PDB：has inline asm | marked inline），
//        两个断言推入的档名是 TodList.h、行号 95、96（43D33F、43D371）；标头里的 inline 函数排在第一个用到它的档的所有函数之前
//        （从建置观察到的），1051 的 4438C0 正是 Definition 的范围开头。
// 九个函数的先后与行号照测试版。断言推入的行号是测试版机器码的一部分：Free 第 50、51 行，Initialize 第 61 行（内联在 TodCommon.obj 的 FindGlobalAllocator 里），Grow 第 95、96 行；
//        行号表另有 Free 47～56、FreeAll 79～91、Grow 94～117、IsPointerFromAllocator 120～148。Alloc、Calloc 排在最前面是推测的：Alloc 里的注解写在行尾时，结构的宣告（到第 27 行）、Alloc、Calloc
//        正好填满到 Free 的第 46 行；Dispose、IsPointerOnFreeList 是填空放的。函数里外成段的空行都是为了行号。1051 没有断言，增删行数不影响它。

template <typename T> struct TodListNode
{
	// 原为 class 加 public:。测试版 PDB 的 TodListNode 都是 LF_STRUCTURE（struct），没有方法
	T					mValue;
	TodListNode<T>*		mNext;
	TodListNode<T>*		mPrev;
};

template <typename T> class TodList
{
public:
    typedef TodListNode<T> NodeType;  // 类的宣告照测试版 PDB（TodList<unsigned int> 的栏位清单 0x4EC3，另外四个具现化同样）：NodeType、方法、资料成员的先后相同。operator=、GetSize、IsEmpty、RemoveTail、InsertBefore、InsertList、GetTailIter、GetPrevIter 只有宣告：测试版与 1051 都没有它们的函式或行号纪录，有没有被内联用到看不出来；参数名是选的。GetNextIter 的定义在档尾；GetHeadIter 只有宣告
    TodList();
    TodList(TodAllocator* theAllocator);  // 测试版有的第二个建构函数（定义在第 246～253 行）
    ~TodList();
    void SetAllocator(TodAllocator* theAllocator);
    TodList<T>& operator=(const TodList<T>& theList);
    int GetSize() const;
    bool IsEmpty() const;
    T& GetHead() const;
    TodListNode<T>* GetTail();  // 测试版 PDB 是 T& GetTail() const；没有人呼叫，测试版、1051 都没有它的函式，改签章就得另写本体（没有证据），所以签章与本体（第 280～285 行）都照原样，只照 PDB 的次序放在这里
    void AddHead(const T& theValue);
    void AddTail(const T& theValue);
    T RemoveHead();
    T RemoveTail();
    void* InsertBefore(void* theItr, const T& theValue);
    void InsertList(void* theItr, const TodList<T>& theList);
    void* RemoveAt(void* theItr);
    void RemoveAll();
    void* Find(const T& theItem) const;
    void* GetHeadIter() const;
    void* GetTailIter() const;
    T& GetNextIter(void*& theItr) const;
    T& GetPrevIter(void*& theItr) const;


	TodListNode<T>*		mHead;
	TodListNode<T>*		mTail;
	int					mSize;
	TodAllocator*		mpAllocator;
};

// 下面十二个成员函数上游定义在类的大括号里面；这里写在类的后面（加 inline）。证据：
//        (1) 1051 的函数次序：Definition.obj 的 ~TodList（445200）、AddTail（445210）排在 std::operator+（445160）之后、
//            std::_Allocate（445290）之前；LawnApp.obj 的 RemoveAll（456530）排在 std::_Allocate（4564E0）之后。写在类里面的
//            成员函数会排在这些函数模板的实例之前，写在类外面的才和函数模板排在一起（对照建置：两处都和 1051 相同）
//        (2) 测试版 PDB 把这些函数都记为 marked inline；行号表里相邻两个函数之间隔三行（同一个档里 TodAllocator 的非模板函数
//            只隔两行），多出来的一行就是 template 那一行（GetHead 275～278、AddHead 289～314、AddTail 318～343）
//        AddHead／AddTail 的参数名 theValue 也依测试版 PDB（原为 theHead／theTail）
// SetAllocator 的定义放在解构函数之后，下面成段的空行是为了行号：测试版断言推入的行号是 SetAllocator 第 242 行（内联在 TodParticleSystem::TodParticleInitializeFromDef 里，51462A）、GetHead 第 276 行；行号表 ~TodList 234～235、GetHead 275～278、AddHead 289 起（GetTail 正好填满 GetHead 与 AddHead 之间）。
template <typename T>
inline TodList<T>::TodList()
{
    mHead = NULL;
    mTail = NULL;
    mSize = 0;
    mpAllocator = NULL;
}


template <typename T>
inline TodList<T>::~TodList()
{
    RemoveAll();
}


template <typename T>
inline void TodList<T>::SetAllocator(TodAllocator* theAllocator)
{
    TOD_ASSERT(mSize == 0);
    mpAllocator = theAllocator;
}

template <typename T>
inline TodList<T>::TodList(TodAllocator* theAllocator)  // 测试版 PDB 的 TodList<unsigned int> 有两个建构函数 TodList()／TodList(TodAllocator*)（LF_METHODLIST 0x4EAA），SyncDataIDList（测试版 47ED30）用的是后者。内容照测试版的机器码：四个成员直接设定（写成调用 SetAllocator 时 SyncDataIDList 会多出例外框架，测试版没有）。位置是推测的（内联的程式没有自己的行号）
{
    mHead = NULL;
    mTail = NULL;
    mSize = 0;
    mpAllocator = theAllocator;
}

















// 原为 TodListNode<T>* GetHead()（传回节点，唯一的呼叫处 ZenGarden::MovePlant 再取 ->mValue）。测试版的修饰名是
//        ?GetHead@?$TodList@W4ParticleEmitterID@@@@QBEAAW4ParticleEmitterID@@XZ：const 成员函数、传回 T&
template <typename T>
inline T& TodList<T>::GetHead() const
{
    TOD_ASSERT(mHead != NULL);
    return mHead->mValue;
}

template <typename T>
inline TodListNode<T>* TodList<T>::GetTail()
{
    TOD_ASSERT(mTail != NULL);
    return mTail;
}

template <typename T>
inline void TodList<T>::AddHead(const T& theValue)
{
    if (mpAllocator == NULL)
    {
        mpAllocator = FindGlobalAllocator(sizeof(TodListNode<T>));
    }

    TodListNode<T>* aNode = (TodListNode<T>*)mpAllocator->Calloc(sizeof(TodListNode<T>));


    if (aNode) aNode->mValue = theValue;
    // 判空与存值写在同一行：测试版的行号表在第 298 行只有一笔纪录，盖住判空与存值；原为两行，记号不变
    aNode->mNext = mHead;  // 新节点的下一个节点指向原节点
    aNode->mPrev = NULL;  // 新节点作为头部，不存在上一个节点

    if (mHead)
    {
        mHead->mPrev = aNode;  // 已存在头部节点时，令原头部节点的上一个节点指向该新节点
    }
    else
    {
        mTail = aNode;  // 不存在头部节点时，尾部节点也为该新节点
    }

    mSize++;
    mHead = aNode;
}

template <typename T>
inline void TodList<T>::AddTail(const T& theValue)
{
    if (mpAllocator == NULL)
    {
        mpAllocator = FindGlobalAllocator(sizeof(TodListNode<T>));
    }

    TodListNode<T>* aNode = (TodListNode<T>*)mpAllocator->Calloc(sizeof(TodListNode<T>));


    if (aNode) aNode->mValue = theValue;
    // 同上（测试版第 327 行）
    aNode->mNext = NULL;
    aNode->mPrev = mTail;

    if (mTail)
    {
        mTail->mNext = aNode;
    }
    else
    {
        mHead = aNode;
    }

    mSize++;
    mTail = aNode;
}

template <typename T>
inline T TodList<T>::RemoveHead()
{
    TodListNode<T>* aHead = mHead;
    TodListNode<T>* aSecNode = aHead->mNext;
    mHead = aSecNode;
    if (aSecNode)
        aSecNode->mPrev = NULL;
    else
        mTail = NULL;

    T aVal = aHead->mValue;
    mSize--;
    mpAllocator->Free(aHead, sizeof(TodListNode<T>));
    return aVal;
}

template <typename T>
inline void* TodList<T>::RemoveAt(void* theItr)  // 原为 TodListNode<T>* RemoveAt(TodListNode<T>* theNode)。测试版 PDB：void* RemoveAt(void*)。各句同上游；传回值也照上游（下一个节点；没有人用，没有证据）；名字 theItr、aNode 是选的
{
    NodeType* aNode = (NodeType*)theItr;
    if (aNode->mPrev != NULL)
        aNode->mPrev->mNext = aNode->mNext;
    else
        mHead = aNode->mNext;

    if (aNode->mNext != NULL)
        aNode->mNext->mPrev = aNode->mPrev;
    else
        mTail = aNode->mPrev;

    mSize--;
    mpAllocator->Free(aNode, sizeof(TodListNode<T>));
    return aNode->mNext;
}

// 测试版 PDB 的 TodList 没有 GetNext 这样的方法；走访用 GetNextIter（定义在档尾）










template <typename T>
inline void* TodList<T>::Find(const T& theItem) const  // 原为传回 TodListNode<T>*。测试版 PDB：void* Find(const T&) const；各句不变
{
    for (TodListNode<T>* aNode = mHead; aNode != NULL; aNode = aNode->mNext)
        if (aNode->mValue == theItem)
            return aNode;
    return NULL;
}



























































































template <typename T>
inline void TodList<T>::RemoveAll()
{
    TodListNode<T>* aNode = mHead;
    while (aNode)
    {
        TodListNode<T>* temp = aNode;
        aNode = aNode->mNext;



        mpAllocator->Free(temp, sizeof(TodListNode<T>));
    }

    mSize = 0;
    mHead = NULL;
    mTail = NULL;
}

// AddHead／AddTail 里 if (mpAllocator == NULL)、if (mHead)／if (mTail) 的单一句写了大括号（else 也写）：测试版行号表
//        290／292、303／305（AddTail 319／321、332／334）之间各空一行＝{ 的位置，305 到 mSize++ 的 312 之间（334 到 341）
//        正好放得下 }、else、{、一句、}、空行。
//        IsPointerFromAllocator 的 if 在测试版跨 132、137、139 三行，写法重建不出来，这里照上游。

// GetNextIter 的定义：测试版 PDB 的介面（T& GetNextIter(void*&) const）；上游走访 TodList 用节点指针（aNode = aNode->mNext）。迭代器就是节点指针。
//        GetNextIter 先把节点复制一份、再前进、传回复制那份的值（TodParticleSystem::Draw：1051 518378
//        mov eax,esi / mov ecx,[eax] / mov esi,[esi+4]；测试版 512850 mov eax,edi / mov esi,[eax] / mov edi,[edi+4]）。只有内联，测试版没有
//        它的行号纪录：本体只看得出机器码的形状（测试版在取值前还有一个断言：47EDCD、46A602 留着 int3，条件字串没有留下），写法与名字（anItr、theItr、aNode）是选的；位置照宣告的先后放在 RemoveAll 之后（推测）。
//        走访的起点直接取 mHead（转成 void*），不呼叫 GetHeadIter：多一个 GetHeadIter 的具现化时，编 1051 的程序库成员载入次序就和原版不同（对照建置），
//        所以 GetHeadIter 只有宣告
template <typename T>
inline T& TodList<T>::GetNextIter(void*& theItr) const
{
    NodeType* aNode = (NodeType*)theItr;
    theItr = aNode->mNext;
    return aNode->mValue;
}

#endif
