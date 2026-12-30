#include "Precompile.h"   
#include "Music.h"
#include "SaveGame.h"
#include "../Board.h"
#include "../Zombie.h"  // 见 Board.h：测试版 SaveGame.obj 有 Zombie.h 的记录
#include "../Challenge.h"
#include "../SeedPacket.h"
#include "../../LawnApp.h"
#include "../CursorObject.h"
#include "../../Resources.h"
#include "../../ConstEnums.h"
#include "../MessageWidget.h"
#include "../../Sexy.TodLib/Trail.h"
#include "../../ImageLib/zlib/zlib.h"
#include "../../Sexy.TodLib/Attachment.h"
#include "../../Sexy.TodLib/Reanimator.h"
#include "../../Sexy.TodLib/TodParticle.h"
#include "../../Sexy.TodLib/EffectSystem.h"

// [1051] 原为 static、字符串是 "Feb 16 200923:03:38"（别的版本的编译时间）。原版 650185 取的字符串 66D23C 是
//        "Apr 20 200915:20:20"（1051 里没有 Feb 16 那一个），而且 .data 的 69E6A8 留着指到它的指针（没有代码读它）
const char* FILE_COMPILE_TIME_STRING = "Apr 20 200915:20:20";  //[0x69E6A8]
// 名字 SAVE_FILE_COOKIE 照测试版（上游叫 SAVE_FILE_MAGIC_NUMBER）：测试版全域符号流有 SAVE_FILE_COOKIE 0xFEEDDEAD、SAVE_FILE_VERSION 2，都是 const unsigned
static const unsigned int SAVE_FILE_COOKIE = 0xFEEDDEAD;
static const unsigned int SAVE_FILE_VERSION = 2U;
static unsigned int SAVE_FILE_DATE = crc32(0, (Bytef*)FILE_COMPILE_TIME_STRING, strlen(FILE_COMPILE_TIME_STRING));  //[0x6AA7EC]

// 成段的空行是为了让断言与各句落在测试版 0.9.9.1029 的行号上（TOD_ASSERT 把 __LINE__ 推进 TodAssertFailed 的参数）；增删行不影响 1051。行号没有对齐的：SyncDataIDList、SyncParticleEmitter、SyncParticleSystem、SyncReanimation（断言对齐了）、SyncBoard 的第 440 行、SAVE_FILE_DATE 的初始化（测试版第 37 行）。







































//0x4813D0
void SaveGameContext::SyncBytes(void* theDest, int theReadSize)
{
	int aReadSize = theReadSize;
	SyncInt(aReadSize);  // 原为 SyncInt 的内容写开（if (mReading) { 不足 4 个位元组就 mFailed = true; aReadSize = mFailed ? 0 : mBuffer.ReadLong(); } else mBuffer.WriteLong(theReadSize);）。测试版 47E7B0 这一整段（+0009～+0045）都在第 72 行：内联的一次呼叫

	if (mReading)
	{

		if (aReadSize != theReadSize || theReadSize > ByteLeftToRead())
		{
			mFailed = true;
		}

		if (mFailed)
		{
			memset(theDest, 0, theReadSize);
		}
		else
		{
			mBuffer.ReadBytes((uchar*)theDest, theReadSize);
		}
	}
	else
		mBuffer.WriteBytes((uchar*)theDest, theReadSize);

}

void SaveGameContext::SyncInt(int& theInt)  //0x481470
{
	if (mReading)
	{
		if ((unsigned long)ByteLeftToRead() < 4)
		{
			mFailed = true;
		}

		if (mFailed)  // [1051] 原为 theInt = mFailed ? 0 : mBuffer.ReadLong();。原版 48149A mov dword ptr [esi],0 直接写常数、 4814A2 起 call ReadLong 再 mov [esi],eax（两句赋值）
		{
			theInt = 0;
		}
		else
		{
			theInt = mBuffer.ReadLong();
		}
	}
	else
		mBuffer.WriteLong(theInt);

}






void SaveGameContext::SyncReanimationDef(ReanimatorDefinition*& theDefinition)  //0x4814C0
{
	if (mReading)
	{
		int aReanimType;
		SyncInt(aReanimType);

		if (aReanimType == (int)ReanimationType::REANIM_NONE)
		{
			theDefinition = NULL;
			return;  // 上游是 if／else if／else 一串。测试版 47E540 的行号 133→137、139→143 之间各有三行（return;、}、空行），144→148 之间是 }、else、{；各支都直接到函数的 }（160）
		}

		if (aReanimType < 0 || aReanimType >= (int)ReanimationType::NUM_REANIMS)
		{
			mFailed = true;
			return;
		}

		ReanimatorEnsureDefinitionLoaded((ReanimationType)aReanimType, true);
		theDefinition = &gReanimatorDefArray[aReanimType];
	}
	else
	{
		int aReanimType = (int)ReanimationType::REANIM_NONE;
		for (int i = 0; i < (int)ReanimationType::NUM_REANIMS; i++)
		{
			if (&gReanimatorDefArray[i] == theDefinition)  // 原为先存区域变数 ReanimatorDefinition* aDef = &gReanimatorDefArray[i]; 再比：测试版 for（149）与这一句（151）之间只有一行 [1051] 原为 theDefinition == aDef。原版 481530 cmp edx,ebx（edx＝aDef、ebx＝theDefinition）
			{
				aReanimType = i;
				break;
			}
		}

		SyncInt(aReanimType);
	}
}

void SaveGameContext::SyncParticleDef(TodParticleDefinition*& theDefinition)  //0x481560
{
	if (mReading)
	{
		int aParticleType;
		SyncInt(aParticleType);

		if (aParticleType == (int)ParticleEffect::PARTICLE_NONE)
		{
			theDefinition = NULL;
			return;  // 原为 if／else if／else 一串（同 SyncReanimationDef）：测试版 47E5E0 第 181 行之后只剩三行就是第 185 行
		}

		if (aParticleType < 0 || aParticleType >= (int)ParticleEffect::NUM_PARTICLES)
		{
			mFailed = true;
			return;
		}

		theDefinition = &gParticleDefArray[aParticleType];
	}
	else
	{
		int aParticleType = (int)ParticleEffect::PARTICLE_NONE;
		for (int i = 0; i < (int)ParticleEffect::NUM_PARTICLES; i++)
		{
			if (&gParticleDefArray[i] == theDefinition)  // 原为先存区域变数 TodParticleDefinition* aDef = &gParticleDefArray[i]; 再比（同 SyncReanimationDef：测试版 186、188） [1051] 原为 theDefinition == aDef。原版 4815C0 cmp edx,ebx（edx＝aDef、ebx＝theDefinition）
			{
				aParticleType = i;
				break;
			}
		}

		SyncInt(aParticleType);
	}
}

void SaveGameContext::SyncTrailDef(TrailDefinition*& theDefinition)  //0x4815F0
{
	if (mReading)
	{
		int aTrailType;
		SyncInt(aTrailType);

		if (aTrailType == TrailType::TRAIL_NONE)
		{
			theDefinition = NULL;
			return;  // 原为 if／else if／else 一串（同 SyncReanimationDef）：测试版 47E670 第 218 行之后只剩三行就是第 222 行
		}

		if (aTrailType < 0 || aTrailType >= TrailType::NUM_TRAILS)
		{
			mFailed = true;
			return;
		}

		theDefinition = &gTrailDefArray[aTrailType];
	}
	else
	{
		int aTrailType = TrailType::TRAIL_NONE;
		for (int i = 0; i < TrailType::NUM_TRAILS; i++)
		{
			if (&gTrailDefArray[i] == theDefinition)  // 原为先存区域变数 TrailDefinition* aDef = &gTrailDefArray[i]; 再比（同 SyncReanimationDef：测试版 223、225） [1051] 原为 theDefinition == aDef。原版 481658 cmp edx,ebx（edx＝aDef、ebx＝theDefinition）
			{
				aTrailType = i;
				break;
			}
		}

		SyncInt(aTrailType);
	}
}

void SaveGameContext::SyncImage(Image*& theImage)  //0x481690
{
	if (mReading)
	{
		ResourceId aResID;
		SyncInt((int&)aResID);

		if (aResID == Sexy::ResourceId::RESOURCE_ID_MAX)
		{
			theImage = NULL;
		}
		else
		{
			theImage = GetImageById(aResID);
		}
	}
	else
	{
		ResourceId aResID;

		if (theImage != NULL)
		{

			aResID = GetIdByImage(theImage);
		}
		else
		{
			aResID = Sexy::ResourceId::RESOURCE_ID_MAX;
		}

		SyncInt((int&)aResID);
	}
}

template <typename T> inline static void SyncDataArray(SaveGameContext& theContext, DataArray<T>& theDataArray)  // 上游写在 SyncTrail 之后、SyncBoard 之前；测试版行号表在 SyncReanimation 与 SyncBoard 之间只空 2 行，放不下。没有宣告的样板只能放在第一个使用处（SyncBoard）之前：放进 SyncImage 与 SyncDataIDList 之间测试版空着的 13 行（位置是选的）
{
	theContext.SyncUint(theDataArray.mFreeListHead);
	theContext.SyncUint(theDataArray.mMaxUsedCount);
	theContext.SyncUint(theDataArray.mSize);
	theContext.SyncBytes(theDataArray.mBlock, theDataArray.mMaxUsedCount * sizeof(DataArray<T>::DataArrayItem));
}


//0x481710
// 参数照测试版 0.9.9.1029：TodList<unsigned int>&（区域变数 aDataID 的型别也照测试版 PDB，是 unsigned int）
void SyncDataIDList(TodList<unsigned int>& theDataIDList, SaveGameContext& theContext, TodAllocator* theAllocator)
{
	// [1051]原为整段包在 try { … } catch (std::exception&) { return; } 里。原版 481710 sub esp,8 起没有例外框架
	// （没有 push -1 / fs:[0]），481739、481788 直接 call SyncInt（481470）
	// 参数原为 TodList<unsigned int>*。原版 481767 call 445210（AddTail）与粒子系统的两处（516EDF、518848）
	//        是同一个函数：几个型别的 AddTail 函数体相同，合并成一份
	if (theContext.mReading)
	{
		new (&theDataIDList)TodList<unsigned int>(theAllocator);  // 原为 if (theDataIDList) { theDataIDList->mHead = nullptr; 其余两个成员同; theDataIDList->SetAllocator(theAllocator); }（上游的参数是指针）
		// 测试版 47ED30 +0012 cmp esi,ebx／je 是 placement new 自己的空指针检查，之后直接写四个成员、没有调用 SetAllocator（用的是 TodList.h 的
		//        TodList(TodAllocator*)，上游没有这个构造函数）。





		int aCount;
		theContext.SyncInt(aCount);
		for (int i = 0; i < aCount; i++)
		{
			unsigned int aDataID;
			theContext.SyncBytes(&aDataID, sizeof(aDataID));
			theDataIDList.AddTail(aDataID);
		}
	}
	else
	{
		int aCount = theDataIDList.mSize;
		theContext.SyncInt(aCount);
		// [1051] 原为 for (aNode = mHead; aNode != NULL; aNode = aNode->mNext) { aDataID = aNode->mValue; … }。
		//        原版 481793 mov eax,edi / mov eax,[eax] / mov edi,[edi+4] 在 call SyncBytes 之前就取下一个节点（GetNext 内联的形状）
		void* anItr = theDataIDList.mHead;  // 测试版的介面是 void* 迭代器；起点取 mHead，见 TodList.h 档尾
		while (anItr != NULL)
		{
			unsigned int aDataID = theDataIDList.GetNextIter(anItr);
			theContext.SyncBytes(&aDataID, sizeof(aDataID));
		}
	}
}
void SyncParticleEmitter(TodParticleSystem* theParticleSystem, TodParticleEmitter* theParticleEmitter, SaveGameContext& theContext)  //0x4817C0
{
	int aEmitterDefIndex = 0;
	if (theContext.mReading)
	{
		theContext.SyncInt(aEmitterDefIndex);
		theParticleEmitter->mParticleSystem = theParticleSystem;
		theParticleEmitter->mEmitterDef = &theParticleSystem->mParticleDef->mEmitterDefs[aEmitterDefIndex];
	}
	else
	{
		aEmitterDefIndex = theParticleEmitter->mEmitterDef - theParticleSystem->mParticleDef->mEmitterDefs;  // [1051] 原为 ((int)mEmitterDef - (int)mEmitterDefs) / sizeof(TodEmitterDefinition)（无符号除法 mul / shr）。 原版 481809 mov eax,0B81702E1h / imul ecx / sar edx,8 / shr ecx,1Fh 是有符号除法＝指针相减
		theContext.SyncInt(aEmitterDefIndex);
	}

	theContext.SyncImage(theParticleEmitter->mImageOverride);

	SyncDataIDList((TodList<unsigned int>&)theParticleEmitter->mParticleList, theContext, &theParticleSystem->mParticleHolder->mParticleListNodeAllocator);

	for (void* anItr = theParticleEmitter->mParticleList.mHead; anItr != NULL; )  // 原为 for (TodListNode<ParticleID>* aNode = …mHead; aNode != NULL; aNode = aNode->mNext)。测试版的介面是 void* 迭代器；起点取 mHead，见 TodList.h 档尾
	{
		TodParticle* aParticle = theParticleSystem->mParticleHolder->mParticles.DataArrayGet((unsigned int)theParticleEmitter->mParticleList.GetNextIter(anItr));


		if (theContext.mReading)
		{
			aParticle->mParticleEmitter = theParticleEmitter;
		}
	}
}

void SyncParticleSystem(Board* theBoard, TodParticleSystem* theParticleSystem, SaveGameContext& theContext)  //0x481880
{
	theContext.SyncParticleDef(theParticleSystem->mParticleDef);
	if (theContext.mReading)
	{
		theParticleSystem->mParticleHolder = theBoard->mApp->mEffectSystem->mParticleHolder;
	}

	SyncDataIDList((TodList<unsigned int>&)theParticleSystem->mEmitterList, theContext, &theParticleSystem->mParticleHolder->mEmitterListNodeAllocator);
	for (void* anItr = theParticleSystem->mEmitterList.mHead; anItr != NULL; )  // 原为 for (TodListNode<ParticleEmitterID>* aNode = …mHead; aNode != NULL; aNode = aNode->mNext)。测试版的介面是 void* 迭代器；起点取 mHead，见 TodList.h 档尾
	{
		TodParticleEmitter* aEmitter = theParticleSystem->mParticleHolder->mEmitters.DataArrayGet((unsigned int)theParticleSystem->mEmitterList.GetNextIter(anItr));
		SyncParticleEmitter(theParticleSystem, aEmitter, theContext);
	}
}

void SyncReanimation(Board* theBoard, Reanimation* theReanimation, SaveGameContext& theContext)  //0x4818F0
{
	theContext.SyncReanimationDef(theReanimation->mDefinition);
	if (theContext.mReading)
	{
		theReanimation->mReanimationHolder = theBoard->mApp->mEffectSystem->mReanimationHolder;
	}

	if (theReanimation->mDefinition->mTrackCount == 0)
		return;

	int aSize = theReanimation->mDefinition->mTrackCount * sizeof(ReanimatorTrackInstance);
	if (theContext.mReading)
	{
		TodAllocator* aAllocator = FindGlobalAllocator(aSize);
		theReanimation->mTrackInstances = (ReanimatorTrackInstance*)aAllocator->Calloc(aSize);
	}
	theContext.SyncBytes(theReanimation->mTrackInstances, aSize);

	for (int aTrackIndex = 0; aTrackIndex < theReanimation->mDefinition->mTrackCount; aTrackIndex++)
	{
		ReanimatorTrackInstance& aTrackInstance = theReanimation->mTrackInstances[aTrackIndex];
		theContext.SyncImage(aTrackInstance.mImageOverride);

		if (theContext.mReading)
		{
			aTrackInstance.mBlendTransform.mText = "";
			TOD_ASSERT(aTrackInstance.mBlendTransform.mFont == NULL);
			TOD_ASSERT(aTrackInstance.mBlendTransform.mImage == NULL);
		}
		else
		{
			TOD_ASSERT(aTrackInstance.mBlendTransform.mText[0] == NULL);
			TOD_ASSERT(aTrackInstance.mBlendTransform.mFont == NULL);
			TOD_ASSERT(aTrackInstance.mBlendTransform.mImage == NULL);
		}
	}
}

void SyncBoard(SaveGameContext& theContext, Board* mBoard)  //0x4819D0  // 名字照测试版 PDB：theBoard→mBoard
{



	theContext.SyncBytes(&mBoard->mPaused, sizeof(Board) - offsetof(Board, mPaused));

	SyncDataArray(theContext, mBoard->mZombies);													//0x482190
	SyncDataArray(theContext, mBoard->mPlants);													//0x482280
	SyncDataArray(theContext, mBoard->mProjectiles);												//0x482370
	SyncDataArray(theContext, mBoard->mCoins);													//0x482460
	SyncDataArray(theContext, mBoard->mLawnMowers);												//0x482550
	SyncDataArray(theContext, mBoard->mGridItems);												//0x482650
	SyncDataArray(theContext, mBoard->mApp->mEffectSystem->mParticleHolder->mParticleSystems);	//0x482740
	SyncDataArray(theContext, mBoard->mApp->mEffectSystem->mParticleHolder->mEmitters);			//0x482830
	SyncDataArray(theContext, mBoard->mApp->mEffectSystem->mParticleHolder->mParticles);			//0x482920
	SyncDataArray(theContext, mBoard->mApp->mEffectSystem->mReanimationHolder->mReanimations);	//0x482920
	SyncDataArray(theContext, mBoard->mApp->mEffectSystem->mTrailHolder->mTrails);				//0x482650
	SyncDataArray(theContext, mBoard->mApp->mEffectSystem->mAttachmentHolder->mAttachments);		//0x482A10

	for (TodParticleSystem* aParticle = NULL; mBoard->mApp->mEffectSystem->mParticleHolder->mParticleSystems.IterateNext(aParticle); )
	{
		SyncParticleSystem(mBoard, aParticle, theContext);
	}

	for (Reanimation* aReanimation = NULL; mBoard->mApp->mEffectSystem->mReanimationHolder->mReanimations.IterateNext(aReanimation); )
	{
		SyncReanimation(mBoard, aReanimation, theContext);
	}

	for (Trail* aTrail = NULL; mBoard->mApp->mEffectSystem->mTrailHolder->mTrails.IterateNext(aTrail); )
	{
		SyncTrail(mBoard, aTrail, theContext);





	}

	theContext.SyncBytes(mBoard->mCursorObject, sizeof(CursorObject));
	theContext.SyncBytes(mBoard->mCursorPreview, sizeof(CursorPreview));
	theContext.SyncBytes(mBoard->mAdvice, sizeof(MessageWidget));
	theContext.SyncBytes(mBoard->mSeedBank, sizeof(SeedBank));
	theContext.SyncBytes(mBoard->mChallenge, sizeof(Challenge));
	theContext.SyncBytes(mBoard->mApp->mMusic, sizeof(Music));

	int aMagicNumber = SAVE_FILE_COOKIE;  // 说明见档尾（SyncBoard）
	theContext.SyncInt(aMagicNumber);
	if (aMagicNumber != SAVE_FILE_COOKIE)
	{
		theContext.mFailed = true;
	}
}

void FixBoardAfterLoad(Board* mBoard)  //0x481CE0  // 名字照测试版 PDB：theBoard→mBoard
{
	LawnApp* aApp = mBoard->mApp;  // [1051] 原为每处各写 theBoard->mApp。原版 481CE1 一进来 mov ebx,[edi+8Ch]，之后每个物件都 mov [eax],ebx（呼叫 StartZombieSound 之后也不重读）， 481FB7 mov edx,[ebx+83Ch]（mMusic）也由 ebx 取

	for (Plant* aPlant = NULL; mBoard->mPlants.IterateNext(aPlant); )
	{
		aPlant->mApp = aApp;
		aPlant->mBoard = mBoard;
	}

	for (Zombie* aZombie = NULL; mBoard->mZombies.IterateNext(aZombie); )
	{
		aZombie->mApp = aApp;
		aZombie->mBoard = mBoard;
		aZombie->StartZombieSound();  // [1051] 原版读档后重新播放僵尸音效（0x481D97）
	}

	for (Projectile* aProjectile = NULL; mBoard->mProjectiles.IterateNext(aProjectile); )
	{
		aProjectile->mApp = aApp;
		aProjectile->mBoard = mBoard;
	}

	for (Coin* aCoin = NULL; mBoard->mCoins.IterateNext(aCoin); )
	{
		aCoin->mApp = aApp;
		aCoin->mBoard = mBoard;
	}

	for (LawnMower* aLawnMower = NULL; mBoard->mLawnMowers.IterateNext(aLawnMower); )
	{
		aLawnMower->mApp = aApp;
		aLawnMower->mBoard = mBoard;
	}

	for (GridItem* aGridItem = NULL; mBoard->mGridItems.IterateNext(aGridItem); )
	{
		aGridItem->mApp = aApp;
		aGridItem->mBoard = mBoard;
	}

	mBoard->mAdvice->mApp = aApp;

	mBoard->mCursorObject->mApp = aApp;
	mBoard->mCursorObject->mBoard = mBoard;

	mBoard->mCursorPreview->mApp = aApp;
	mBoard->mCursorPreview->mBoard = mBoard;

	mBoard->mSeedBank->mApp = aApp;
	mBoard->mSeedBank->mBoard = mBoard;
	for (int i = 0; i < SEEDBANK_MAX; i++)
	{
		// [1051] 原为两句各写 theBoard->mSeedBank->mSeedPackets[i]。原版每一格只读一次 mSeedBank（481EEE mov eax,[edi+144h] 之后两个写入，再 add eax,0C8h）
		SeedPacket* aSeedPacket = &mBoard->mSeedBank->mSeedPackets[i];
		aSeedPacket->mApp = aApp;
		aSeedPacket->mBoard = mBoard;
	}

	mBoard->mChallenge->mApp = aApp;
	mBoard->mChallenge->mBoard = mBoard;

	aApp->mMusic->mApp = aApp;
	aApp->mMusic->mMusicInterface = aApp->mMusicInterface;
}

bool LawnLoadGame(Board* mBoard, const std::string& theFilePath)  //0x481FE0  // 名字照测试版 PDB：theBoard→mBoard
{
	LawnApp* aApp = mBoard->mApp;  // [1051]原为每处各写 theBoard->mApp。原版 481FFD 在 Buffer 建构（482007 call 5D60A0）之前就 mov ebp,[edi+8Ch]， 48201C push ebp 当 this，48207C 也用 ebp 写 mGameScene（SyncBoard 由 mPaused 起同步，不碰 mApp）

	SaveGameContext aContext;
	aContext.mFailed = false;
	aContext.mReading = true;
	// [1051] 原为 gSexyAppBase->ReadBufferFromFile。原版 48201C push ebp 当 this，ebp 是 mBoard->mApp（481FFD；同一个物件）
	if (!aApp->ReadBufferFromFile(theFilePath, &aContext.mBuffer, false))
	{
		return false;
	}

	SaveFileHeader aHeader;
	aContext.SyncBytes(&aHeader, sizeof(aHeader));



	if (aHeader.mMagicNumber != SAVE_FILE_COOKIE || aHeader.mBuildVersion != SAVE_FILE_VERSION || aHeader.mBuildDate != SAVE_FILE_DATE)
	{
		return false;
	}

	SyncBoard(aContext, mBoard);

	if (aContext.mFailed)
	{
		return false;
	}

	TodTrace("Loaded save game");

	FixBoardAfterLoad(mBoard);
	aApp->mGameScene = GameScenes::SCENE_PLAYING;


	return true;
}

bool LawnSaveGame(Board* mBoard, const std::string& theFilePath)  //0x4820D0  // 名字照测试版 PDB：theBoard→mBoard
{
	LawnApp* aApp = mBoard->mApp;  // [1051] 上游没有这个变数（结尾用 gSexyAppBase）。原版 4820E9 在 Buffer 建构（4820F4）之前就 mov ebx,[edi+8Ch]、48213F push ebx 当 this

	SaveGameContext aContext;
	aContext.mFailed = false;
	aContext.mReading = false;

	SaveFileHeader aHeader;
	aHeader.mMagicNumber = SAVE_FILE_COOKIE;
	aHeader.mBuildVersion = SAVE_FILE_VERSION;
	aHeader.mBuildDate = SAVE_FILE_DATE;

	aContext.SyncBytes(&aHeader, sizeof(aHeader));

	SyncBoard(aContext, mBoard);
	// [1051] 原为 return gSexyAppBase->WriteBufferToFile(…);。原版 4820E9 mov ebx,[edi+8Ch]（theBoard->mApp）、48213F push ebx 当 this；
	if (!aApp->WriteBufferToFile(theFilePath, &aContext.mBuffer))  // 482153 jne 之后两支各有一份 call 5D60C0（Buffer 解构）与 xor al,al／mov al,1：失败的一支自己 return
	{
		return false;
	}

	return true;
}

void SyncTrail(Board* theBoard, Trail* theTrail, SaveGameContext& theContext)  // 上游写在 SyncReanimation 与 SyncBoard 之间；测试版行号表在那里只空 2 行，放不下这 8 行（测试版 SyncBoard 在第 438、440 行各有程式码，是写开的，大概没有这个函数）。SaveGame.h 有宣告，这里放在档尾
{
	theContext.SyncTrailDef(theTrail->mDefinition);
	if (theContext.mReading)
	{
		theTrail->mTrailHolder = theBoard->mApp->mEffectSystem->mTrailHolder;
	}
}

// ======== 档尾的说明 ========
// 正文的行大多照测试版的行号表排，有些地方没有空行可放说明：那些说明写在这里，按函数分段，
// 正文原处的行尾有记号。
//
// ---- SyncBoard ----
// [1051] 原为手写的 SyncInt 函数体（mReading 时检查剩余字节、mFailed || ReadLong() != 魔术数 → mFailed；否则 WriteLong(魔术数)）。
//        原版 481C85 call ReadLong / cmp eax,0FEEDDEADh / je 481C95（就近的收尾）、481CCB mov eax,0FEEDDEADh / call WriteLong
