#include "Precompile.h"   
#include "TodFoley.h"
#include "TodCommon.h"
#include "../SexyAppFramework/SoundManager.h"
#include "../SexyAppFramework/SexyAppBase.h"  // 上游经由 TodCommon.h → ResourceManager.h 引入（测试版 TodFoley.obj 列出 sexyappbase.h）；位置是推测的
FoleyParams* gFoleyParamArray = NULL;   //[0x6A9F00]  次序与零初值照 1051：6A9F00（Array）＜6A9F04（Size），在写了零初值的区段，紧接在 TodCommon 的 gNumGobalAllocators（6A9EFC，原文就这样拼）之后；测试版 72A7E0（Array）＜72A7E4（Size）
int gFoleyParamArraySize = 0;        //[0x6A9F04]
FoleyInstance::FoleyInstance()
{
	mInstance = NULL;
	mRefCount = 0;
	mPaused = false;
	mStartTime = 0;
	mPauseOffset = 0;
}

void TodFoleyInitialize(FoleyParams* theFoleyParamArray, int theFoleyParamArraySize)
{
	TOD_ASSERT(gFoleyParamArray == NULL && gFoleyParamArraySize == 0);

	gFoleyParamArray = theFoleyParamArray;
	gFoleyParamArraySize = theFoleyParamArraySize;
}

void TodFoleyDispose()  // 上游写在 FoleyTypeData::FoleyTypeData 与 LookupFoley 之间（测试版那里只空 2 行）；这里放在 TodFoleyInitialize 之后（测试版空 17 行）：TodFoley.h 的声明紧接在 TodFoleyInitialize 之后，两者成对
{
	gFoleyParamArray = NULL;
	gFoleyParamArraySize = 0;
}










FoleyTypeData::FoleyTypeData()  //0x514ED0
{
	mLastVariationPlayed = -1;
}

FoleyParams* LookupFoley(FoleyType theFoleyType)
{
	TOD_ASSERT(theFoleyType >= 0 && theFoleyType < gFoleyParamArraySize);
	TOD_ASSERT(gFoleyParamArraySize < MAX_FOLEY_TYPES);
	FoleyParams* aFoleyParams = &gFoleyParamArray[(int)theFoleyType];


	TOD_ASSERT(aFoleyParams->mFoleyType == theFoleyType);
	return aFoleyParams;

}

void SoundSystemReleaseFinishedInstances(TodFoley* theSoundSystem)  //0x514F70
{
	for (int aFoleyType = 0; aFoleyType < gFoleyParamArraySize; aFoleyType++)



		for (int i = 0; i < MAX_FOLEY_INSTANCES; i++)
		{
			FoleyInstance* aFoleyInstance = &theSoundSystem->mFoleyTypeData[aFoleyType].mFoleyInstances[i];
			if (aFoleyInstance->mRefCount == 0)
			{
				TOD_ASSERT(aFoleyInstance->mInstance == NULL);
			}


			else if (!aFoleyInstance->mPaused)
			{



				TOD_ASSERT(aFoleyInstance->mInstance);
				if (!aFoleyInstance->mInstance->IsPlaying())
				{
					aFoleyInstance->mInstance->Release();
					aFoleyInstance->mInstance = NULL;
					aFoleyInstance->mRefCount = 0;
				}
			}
		}
}

// 成段的空行是为了让断言落在测试版的行号上：TOD_ASSERT 把 __LINE__ 推进 TodAssertFailed 的参数，行号是测试版机器码的一部分。其余的句子大多也照测试版的行号表排（PlayFoleyPitch、ApplyMusicVolume 没有全部对上）。增删空行只影响测试版模式的比对，不影响 1051。














//0x514FE0
bool SoundSystemHasFoleyPlayedTooRecently(TodFoley* theSoundSystem, FoleyType theFoleyType)
{
	FoleyTypeData* aFoleyData = &theSoundSystem->mFoleyTypeData[(int)theFoleyType];

	for (int i = 0; i < MAX_FOLEY_INSTANCES; i++)
	{
		FoleyInstance* aFoleyInstance = &aFoleyData->mFoleyInstances[i];
		if (aFoleyInstance->mRefCount != 0)  // 若同种音效存在近 10 cs 内播放的实例
		{




			int aTimeSinceStart = gSexyAppBase->mUpdateCount - aFoleyInstance->mStartTime;

			if (aTimeSinceStart < 10)
			{
				return true;
			}
		}
	}
	return false;
}
FoleyInstance* SoundSystemFindInstance(TodFoley* theSoundSystem, FoleyType theFoleyType)
{
	FoleyTypeData* aFoleyData = &theSoundSystem->mFoleyTypeData[(int)theFoleyType];
	for (int i = 0; i < MAX_FOLEY_INSTANCES; i++)
	{
		FoleyInstance* aFoleyInstance = &aFoleyData->mFoleyInstances[i];
		if (aFoleyInstance->mRefCount > 0)
		{
			return aFoleyInstance;  // 这一句前面原有 TOD_ASSERT(aFoleyInstance->mInstance);，说明在档尾
		}
	}
	return NULL;
}
FoleyInstance* SoundSystemGetFreeInstanceIndex(TodFoley* theSoundSystem, FoleyType theFoleyType)
{
	FoleyTypeData* aFoleyData = &theSoundSystem->mFoleyTypeData[(int)theFoleyType];
	for (int i = 0; i < MAX_FOLEY_INSTANCES; i++)
	{
		FoleyInstance* aFoleyInstance = &aFoleyData->mFoleyInstances[i];
		if (aFoleyInstance->mRefCount == 0)
		{
			return aFoleyInstance;  // 这一句前面原有 TOD_ASSERT(aFoleyInstance->mInstance == nullptr);，说明在档尾
		}
	}
	return NULL;
}
void TodFoley::PlayFoleyPitch(FoleyType theFoleyType, float aPitch)  //0x515020  // 名字照测试版 PDB：thePitch→aPitch
{
	FoleyParams* aFoleyParams = LookupFoley(theFoleyType);

	SoundSystemReleaseFinishedInstances(this);  // 释放已播放完成的音效实例


	if (SoundSystemHasFoleyPlayedTooRecently(this, theFoleyType) && !TestBit(aFoleyParams->mFoleyFlags, FoleyFlags::FOLEYFLAGS_LOOP))
		return;  // 非循环音效不可重叠播放




	if (TestBit(aFoleyParams->mFoleyFlags, FoleyFlags::FOLEYFLAGS_ONE_AT_A_TIME))  // 如果定义了不可叠加播放
	{
		FoleyInstance* aFoleyInstance = SoundSystemFindInstance(this, theFoleyType);
		if (aFoleyInstance != NULL)
		{


			aFoleyInstance->mRefCount++;  // 增加 1 次引用计数
			aFoleyInstance->mStartTime = gSexyAppBase->mUpdateCount;  // 刷新开始的时间
			return;
		}
	}

	FoleyInstance* aFoleyInstance = SoundSystemGetFreeInstanceIndex(this, theFoleyType);
	if (aFoleyInstance == NULL)  // 如果已经存在 8 个音效实例
		return;





	int aVariations = 0;
	int aVariationsArray[MAX_FOLEY_VARIATIONS];
	FoleyTypeData* aFoleyData = &mFoleyTypeData[(int)theFoleyType];
	for (int i = 0; i < MAX_FOLEY_VARIATIONS; i++)
	{
		if (!TestBit(aFoleyParams->mFoleyFlags, FoleyFlags::FOLEYFLAGS_DONT_REPEAT) || aFoleyData->mLastVariationPlayed != i)  // 如果未重复或不禁止重复
		{
			if (aFoleyParams->mSfxID[i] == NULL)
				break;
			aVariationsArray[aVariations] = i;
			aVariations++;
		}
	}
	TOD_ASSERT(aVariations > 0);
	int aVariation = TodPickFromArray(aVariationsArray, aVariations);
	aFoleyData->mLastVariationPlayed = aVariation;

	int aSoundID = *aFoleyParams->mSfxID[aVariation];  // [1051] 原版先取出音效编号（0x5151A1～0x5151A5）再取 mSoundManager（0x5151A7）

	SoundInstance* aSoundInstance = gSexyAppBase->mSoundManager->GetSoundInstance(aSoundID);

	if (aSoundInstance == NULL)
		return;



	aFoleyInstance->mInstance = aSoundInstance;
	aFoleyInstance->mRefCount = 1;
	aFoleyInstance->mStartTime = gSexyAppBase->mUpdateCount;
	aFoleyData->mLastVariationPlayed = aVariation;


	if (aPitch != 0.0f)  // 如果参数指定了音高

		aSoundInstance->AdjustPitch(aPitch);  // 调整音高


	if (TestBit(aFoleyParams->mFoleyFlags, FoleyFlags::FOLEYFLAGS_USES_MUSIC_VOLUME))  // 如果定义了使用音乐音量

		ApplyMusicVolume(aFoleyInstance);  // 将音效的音量调整为与音乐一致


	bool aIsLooping = TestBit(aFoleyParams->mFoleyFlags, FoleyFlags::FOLEYFLAGS_LOOP);

	aSoundInstance->Play(aIsLooping, false);  // 正式开始播放音效
}

void TodFoley::PlayFoley(FoleyType theFoleyType)  //0x515240
{
	FoleyParams* aFoleyParams = LookupFoley(theFoleyType);

	float aPitch = 0.0f;

	if (aFoleyParams->mPitchRange != 0.0f)  // 如果定义了音高范围
	{
		aPitch = Sexy::Rand(aFoleyParams->mPitchRange);  // 在范围内随机选取一个音高
	}

	PlayFoleyPitch(theFoleyType, aPitch);
}

void TodFoley::StopFoley(FoleyType theFoleyType)  //0x515290
{
	SoundSystemReleaseFinishedInstances(this);

	FoleyInstance* aFoleyInstance = SoundSystemFindInstance(this, theFoleyType);
	if (aFoleyInstance == NULL)
		return;




	TOD_ASSERT(aFoleyInstance->mRefCount > 0);
	TOD_ASSERT(aFoleyInstance->mInstance);

	aFoleyInstance->mRefCount--;  // 减少 1 次引用计数
	if (aFoleyInstance->mRefCount == 0)  // 如果减少之后无引用，则直接释放
	{
		aFoleyInstance->mInstance->Release();
		aFoleyInstance->mInstance = NULL;
	}
}

int TodDSoundInstance::GetSoundPosition()  // 上游写在 FoleyTypeData::FoleyTypeData 与 LookupFoley 之间（测试版那里只空 2 行）；这里放在唯一呼叫它的 TodFoley::GamePause 前面（测试版空 30 行）
{
	unsigned long dwCurrentPlayerCursor;
	mSoundBuffer->GetCurrentPosition(&dwCurrentPlayerCursor, NULL);
	return dwCurrentPlayerCursor;
}

void TodDSoundInstance::SetSoundPosition(int thePosition)  // 同上：上游写在 FoleyTypeData::FoleyTypeData 之后，这里放在唯一呼叫它的 TodFoley::GamePause 前面
{
	mSoundBuffer->SetCurrentPosition(thePosition);
}
















//0x5152D0
void TodFoley::GamePause(bool theEnteringPause)
{
	SoundSystemReleaseFinishedInstances(this);

	for (int aFoleyType = 0; aFoleyType < gFoleyParamArraySize; aFoleyType++)
	{
		FoleyParams* aFoleyParams = LookupFoley((FoleyType)aFoleyType);
		if (!TestBit(aFoleyParams->mFoleyFlags, FoleyFlags::FOLEYFLAGS_MUTE_ON_PAUSE))
		{
			continue;
		}

		FoleyTypeData* aFoleyData = &mFoleyTypeData[aFoleyType];  // 如果指定了暂停时静默

		for (int i = 0; i < MAX_FOLEY_INSTANCES; i++)  // 设定每一个音效实例的暂停与否
		{
			FoleyInstance* aFoleyInstance = &aFoleyData->mFoleyInstances[i];
			if (aFoleyInstance->mRefCount == 0)
			{
				continue;
			}

			TodDSoundInstance* aSoundInstance = (TodDSoundInstance*)aFoleyInstance->mInstance;  // 如果音效实例存在引用


			if (theEnteringPause)
			{
				aFoleyInstance->mPaused = true;
				aFoleyInstance->mPauseOffset = aSoundInstance->mSoundBuffer == NULL ? 0 : aSoundInstance->GetSoundPosition();  // 备份暂停时的播放进度  // [1051] 原为 if／else 两支各自赋值、各自 Stop()。原版 515339 xor eax,eax 存 0（?: 的值）， 51535F 取进度之后重读 [esi-8]（mInstance）再 Stop；两支的尾巴是编译器复制出来的
				aFoleyInstance->mInstance->Stop();
			}
			else if (aFoleyInstance->mPaused)
			{
				aFoleyInstance->mPaused = false;
				bool aIsLooping = TestBit(aFoleyParams->mFoleyFlags, FoleyFlags::FOLEYFLAGS_LOOP);
				aSoundInstance->Play(aIsLooping, false);
				if (aSoundInstance->mSoundBuffer != NULL) aSoundInstance->SetSoundPosition(aFoleyInstance->mPauseOffset);  // 还原暂停前的播放进度
			}
		}
	}
}

void TodFoley::CancelPausedFoley()  //0x5153F0
{
	SoundSystemReleaseFinishedInstances(this);

	for (int aFoleyType = 0; aFoleyType < gFoleyParamArraySize; aFoleyType++)
	{
		FoleyTypeData* aFoleyData = &mFoleyTypeData[aFoleyType];
		for (int i = 0; i < MAX_FOLEY_INSTANCES; i++)  // 判断每一个音效实例的暂停与否
		{
			FoleyInstance* aFoleyInstance = &aFoleyData->mFoleyInstances[i];

			if (aFoleyInstance->mRefCount == 0)
			{
				continue;
			}

			if (aFoleyInstance->mPaused)  // 如果音效实例存在引用且处于暂停状态
			{
				aFoleyInstance->mRefCount = 0;
				aFoleyInstance->mInstance->Release();
				aFoleyInstance->mInstance = NULL;
			}
		}
	}
}

void TodFoley::ApplyMusicVolume(FoleyInstance* theFoleyInstance)  //0x515460
{
	if (gSexyAppBase->mSfxVolume < 1e-6f)


		theFoleyInstance->mInstance->SetVolume(0.0);
	else


		theFoleyInstance->mInstance->SetVolume(gSexyAppBase->mMusicVolume / gSexyAppBase->mSfxVolume);  // 这样得到的音量在乘以音效音量后就与音乐音量相等


}

void TodFoley::RehookupSoundWithMusicVolume()  //0x5154A0
{
	SoundSystemReleaseFinishedInstances(this);

	for (int aFoleyType = 0; aFoleyType < gFoleyParamArraySize; aFoleyType++)
	{
		FoleyParams* aFoleyParams = LookupFoley((FoleyType)aFoleyType);
		if (!TestBit(aFoleyParams->mFoleyFlags, FoleyFlags::FOLEYFLAGS_USES_MUSIC_VOLUME))
		{
			continue;
		}

		FoleyTypeData* aFoleyData = &mFoleyTypeData[aFoleyType];  // 如果规定了使用音乐音量
		for (int i = 0; i < MAX_FOLEY_INSTANCES; i++)  // 设定每一个音效实例的音量
		{
			FoleyInstance* aFoleyInstance = &aFoleyData->mFoleyInstances[i];

			if (aFoleyInstance->mRefCount == 0)
			{
				continue;
			}

			ApplyMusicVolume(aFoleyInstance);  // 如果音效实例存在引用
		}
	}
}

bool TodFoley::IsFoleyPlaying(FoleyType theFoleyType)  //0x515560
{
	SoundSystemReleaseFinishedInstances(this);

	if (SoundSystemFindInstance(this, theFoleyType) != NULL)



		return true;



	return false;

}
//
// ======== 照测试版写的几处的说明 ========
// ---- SoundSystemFindInstance／SoundSystemGetFreeInstanceIndex ----
// 上游这两个函数里各有一个断言，在 return aFoleyInstance; 的前一行：TOD_ASSERT(aFoleyInstance->mInstance); 与 TOD_ASSERT(aFoleyInstance->mInstance == nullptr);。
// 测试版把这两个函数内联进 TodFoley::IsFoleyPlaying（510100）、StopFoley（50FDD0）、PlayFoleyPitch（5101E0），内联的地方都没有这两个断言；
// 有这两个断言时，测试版模式里它们不内联；没有时这三个函数和测试版逐字节相同。1051 的建置里 TOD_ASSERT 是空的，机器码不变。
