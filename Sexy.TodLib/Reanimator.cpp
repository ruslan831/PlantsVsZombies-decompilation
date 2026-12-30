#include "Precompile.h"   
#include "TodCommon.h"
#include "Definition.h"
#include "Reanimator.h"
#include "Attachment.h"  // 上游还引入 ../LawnApp.h；测试版 Reanimator.obj 的源文件清单里没有它，所以这里不引入。用到的三个函数指针（gAppCloseRequest、gAppHasUsedCheatKeys、gGetCurrentLevelName）宣告在 TodCommon.h
#include "ReanimAtlas.h"
#include "EffectSystem.h"
#include "../GameConstants.h"
#include "../SexyAppFramework/Font.h"
#include "../SexyAppFramework/MemoryImage.h"
#include "../SexyAppFramework/SexyAppBase.h"  // 上游经由 TodCommon.h → ResourceManager.h 引入（测试版 Reanimator.obj 列出 sexyappbase.h）；位置是推测的
const float DEFAULT_FIELD_PLACEHOLDER = -10000.0f;  // 上游写在 Reanimator.h：测试版 PDB 只有 Reanimator.obj 有它（S_LDATA32），别的模组没有 S_CONSTANT——定义在本档，不在标头档。1051 的 .rdata 665420。
int gReanimatorDefCount = 0;                     //[0x6A9EE4]  上游这四个没写初值；这里写零初值（值相同）：1051 的 6A9EE4～F0 在写了零初值的区段（6A9EA8 起，照连结次序、档内照定义次序），紧接 Music 的 gMusicFileData（6A9ED0～E3）之后；测试版 6B0A68～74（Reanimator.obj，照定义次序，也紧接 gMusicFileData 之后）
ReanimatorDefinition* gReanimatorDefArray = NULL;   //[0x6A9EE8]
int gReanimationParamArraySize = 0;              //[0x6A9EEC]
ReanimationParams* gReanimationParamArray = NULL;   //[0x6A9EF0]
DefField gReanimatorTransformDefFields[] = {  //0x69F088  // 说明见档尾（gReanimatorTransformDefFields）
	{ "x",                  0x0,        DefFieldType::DT_FLOAT,         NULL },
	{ "y",                  0x4,        DefFieldType::DT_FLOAT,         NULL },
	{ "kx",                 0x8,        DefFieldType::DT_FLOAT,         NULL },
	{ "ky",                 0xC,        DefFieldType::DT_FLOAT,         NULL },  // 【会改变行为】原为 "kx"（和上一栏重复）。原版的表 69F0B8 的名字指针是 6691D4，那里的字串是 "ky"
	{ "sx",                 0x10,       DefFieldType::DT_FLOAT,         NULL },
	{ "sy",                 0x14,       DefFieldType::DT_FLOAT,         NULL },  // 【会改变行为】原为 "sx"（和上一栏重复）。原版的表 69F0D8 的名字指针是 6691CC，那里的字串是 "sy"
	{ "f",                  0x18,       DefFieldType::DT_FLOAT,         NULL },
	{ "a",                  0x1C,       DefFieldType::DT_FLOAT,         NULL },
	{ "i",                  0x20,       DefFieldType::DT_IMAGE,         NULL },
	{ "font",               0x24,       DefFieldType::DT_FONT,          NULL },
	{ "text",               0x28,       DefFieldType::DT_STRING,        NULL },
	{ "",                   0x0,        DefFieldType::DT_INVALID,       NULL }
};
DefMap gReanimatorTransformDefMap = { gReanimatorTransformDefFields, sizeof(ReanimatorTransform), ReanimatorTransformConstructor };  //0x69F07C  // 上游第三栏（建构函数）是空的。原版的资料 69F084 = 00471570（ReanimatorTransformConstructor），别的 DefMap 也都有建构函数。【会改变行为】（照原版改）：从 XML 载入动画时，每个变换先由建构函数填预设值（省略的栏位之后沿用前一格）
DefField gReanimatorTrackDefFields[] = {  //0x69F148
	{ "name",               0x0,        DefFieldType::DT_STRING,        NULL },
	{ "t",                  0x4,        DefFieldType::DT_ARRAY,         &gReanimatorTransformDefMap },
	{ "",                   0x0,        DefFieldType::DT_INVALID,       NULL }
};
DefMap gReanimatorTrackDefMap = { gReanimatorTrackDefFields, sizeof(ReanimatorTrack), ReanimatorTrackConstructor };  //0x69F178
DefField gReanimatorDefFields[] = {
	{ "track",              0x0,        DefFieldType::DT_ARRAY,         &gReanimatorTrackDefMap },
	{ "fps",                0x8,        DefFieldType::DT_FLOAT,         NULL },
	{ "",                   0x0,        DefFieldType::DT_INVALID,       NULL }
};  //0x69F184
DefMap gReanimatorDefMap = { gReanimatorDefFields, sizeof(ReanimatorDefinition), ReanimatorDefinitionConstructor };  //0x69F1B4
ReanimatorTransform::ReanimatorTransform()  //0x471540
{
	mTransX = DEFAULT_FIELD_PLACEHOLDER;  // [1051] 原为成员初始化列表。原版先写 mFont 再写 mImage（0x47154A、0x471550），初始化列表做不到这个顺序，所以是函数体里的赋值
	mTransY = DEFAULT_FIELD_PLACEHOLDER;
	mSkewX = DEFAULT_FIELD_PLACEHOLDER;
	mSkewY = DEFAULT_FIELD_PLACEHOLDER;
	mScaleX = DEFAULT_FIELD_PLACEHOLDER;
	mScaleY = DEFAULT_FIELD_PLACEHOLDER;
	mFrame = DEFAULT_FIELD_PLACEHOLDER;
	mAlpha = DEFAULT_FIELD_PLACEHOLDER;
	mFont = NULL;
	mImage = NULL;
	mText = "";
}

// 上游写在 Reanimator.h 的类别里。写在这里的证据＝测试版 PDB：Reanimator.obj 的符号串里
//        ReanimatorDefinition::ReanimatorDefinition（46BAD0）行号 60～65（61 mFPS、62 mTracks、63 mTrackCount、64 mReanimAtlas），
//        前一个是 ReanimatorTransform::ReanimatorTransform（38～50）、后一个是 ReanimatorTransformConstructor（85～87）。
//        原版里它被全部内联，没有本体
ReanimatorDefinition::ReanimatorDefinition()
{
	mFPS = 12.0f;
	mTracks = NULL;
	mTrackCount = 0;
	mReanimAtlas = NULL;
}







//0x471570
// 上游写在 Definition.cpp，函数体是逐个成员赋值（先 mImage 再 mFont、最后 return thePointer;）。
//        测试版 46BAF0 在 Reanimator.obj（行号 85～87 只有一句），1051 的 471570 与它逐指令相同：xor ecx,ecx / cmp eax,ecx / je 4715A5，
//        内联的建构式先写 +24h（mFont）再写 +20h（mImage），空指针时 4715A5 xor eax,eax / ret——placement new 加上 ReanimatorTransform()。
//        1051 的 gReanimatorTransformDefMap 第三栏（69F084）存的就是 00471570。
 
 
void* ReanimatorTransformConstructor(void* pointer)  // 名字照测试版 PDB：thePointer→pointer
{
	return new (pointer) ReanimatorTransform();
}

// 空行让语句落在测试版的行号上（断言的行号在测试版的机器码里）。例外：ReanimatorTransform、ReanimatorDefinition、Reanimation 的建构函数，两个 …Constructor（测试版各一句），ReanimationLoadDefinition、…FreeDefinition，ReanimationInitialize 第 342 行，DisposeHolder；机器码不同的 ReanimationCreateAtlas、DrawTrack、ReanimatorLoadDefinitions 只对上一部分（末者的断言：测试版第 1351 行，这里第 1347 行）。增删空行不影响 1051。
// 以下 2 个建构函数上游写在 Definition.cpp；测试版在 Reanimator.obj（46BB30、46BB50）；1051 的 4715B0、4715D0 紧接在 ReanimatorTransformConstructor（471570）之后
//0x4715B0
void* ReanimatorTrackConstructor(void* thePointer)
{
	if (thePointer)
	{
		((ReanimatorTrack*)thePointer)->mName = "";
		((ReanimatorTrack*)thePointer)->mTransforms = NULL;
		((ReanimatorTrack*)thePointer)->mTransformCount = 0;
		return thePointer;
		}
		return NULL;
}


//0x4715D0
void* ReanimatorDefinitionConstructor(void* thePointer)
{
	if (thePointer)
	{
		((ReanimatorDefinition*)thePointer)->mTracks = NULL;
		((ReanimatorDefinition*)thePointer)->mTrackCount = 0;
		((ReanimatorDefinition*)thePointer)->mFPS = 12.0f;
		((ReanimatorDefinition*)thePointer)->mReanimAtlas = NULL;
		return thePointer;
		}
		return NULL;
}

void ReanimationFillInMissingData(float& thePrev, float& theValue)
{
	if (theValue == DEFAULT_FIELD_PLACEHOLDER)
		theValue = thePrev;  // 若当前帧上的值未设定，则以前一帧的数值赋值当前帧
	else
		thePrev = theValue;  // 否则，将当前帧的数据记录为“前一帧的数据”
}
void ReanimationFillInMissingData(void*& thePrev, void*& theValue)
{
	if (theValue == NULL)
		theValue = thePrev;
	else
		thePrev = theValue;
}
bool ReanimationLoadDefinition(const SexyString& theFilename, ReanimatorDefinition* theDefinition)  //0x4715F0：eax = theFilename，theDefinition 在堆叠上（4736CF add esp,4）  // 名字照测试版：theFileName→theFilename
{
	if (!DefinitionLoadXML(theFilename, &gReanimatorDefMap, theDefinition))
		return false;




	for (int aTrackIndex = 0; aTrackIndex < theDefinition->mTrackCount; aTrackIndex++)
	{
		ReanimatorTrack* aTrack = &theDefinition->mTracks[aTrackIndex];

		float aPrevTransX = 0.0f;
		float aPrevTransY = 0.0f;
		float aPrevSkewX = 0.0f;
		float aPrevSkewY = 0.0f;
		float aPrevScaleX = 1.0f;
		float aPrevScaleY = 1.0f;
		float aPrevFrame = 0.0f;
		float aPrevAlpha = 1.0f;
		Image* aPrevImage = NULL;
		Font* aPrevFont = NULL;
		char* aPrevText = "";  // 原为 const char*：mText 在这里是 char*（Reanimator.h），下面 aTransform.mText = aPrevText; 要同型。机器码相同

		for (int i = 0; i < aTrack->mTransformCount; i++)  // 遍历每一帧，依次用前一帧的数据填充后一帧的未定义数据，并重新记录前一帧的数据
		{
			ReanimatorTransform& aTransform = aTrack->mTransforms[i];

			ReanimationFillInMissingData(aPrevTransX, aTransform.mTransX);
			ReanimationFillInMissingData(aPrevTransY, aTransform.mTransY);
			ReanimationFillInMissingData(aPrevSkewX, aTransform.mSkewX);
			ReanimationFillInMissingData(aPrevSkewY, aTransform.mSkewY);
			ReanimationFillInMissingData(aPrevScaleX, aTransform.mScaleX);
			ReanimationFillInMissingData(aPrevScaleY, aTransform.mScaleY);
			ReanimationFillInMissingData(aPrevFrame, aTransform.mFrame);
			ReanimationFillInMissingData(aPrevAlpha, aTransform.mAlpha);

			ReanimationFillInMissingData((void*&)aPrevImage, (void*&)aTransform.mImage);








			ReanimationFillInMissingData((void*&)aPrevFont, (void*&)aTransform.mFont);








			if (*aTransform.mText == '\0')
			{
				aTransform.mText = aPrevText;
			}
			else

				aPrevText = aTransform.mText;
		}
	}
	return true;
}



void ReanimationFreeDefinition(ReanimatorDefinition* theDefinition)  //0x4717D0
{
	if (theDefinition->mReanimAtlas != NULL)  // 释放 Atlas
	{
		theDefinition->mReanimAtlas->ReanimAtlasDispose();
		delete theDefinition->mReanimAtlas;
		theDefinition->mReanimAtlas = NULL;
	}

	for (int aTrackIndex = 0; aTrackIndex < theDefinition->mTrackCount; aTrackIndex++)  // 恢复定义数据
	{
		ReanimatorTrack* aTrack = &theDefinition->mTracks[aTrackIndex];
		const char* aPrevText = NULL;
		for (int i = 0; i < aTrack->mTransformCount; i++)
		{
			ReanimatorTransform& aTransform = aTrack->mTransforms[i];
			if (*aTransform.mText != '\0' && aTransform.mText == aPrevText)
				aTransform.mText = "";
			else
				aPrevText = aTransform.mText;
		}
	}

	// 释放定义
	DefinitionFreeMap(&gReanimatorDefMap, theDefinition);
}







ReanimatorTrackInstance::ReanimatorTrackInstance()  //0x471890
{
	mBlendCounter = 0;
	mBlendTime = 0;
	mShakeOverride = 0.0f;
	mShakeX = 0.0f;
	mShakeY = 0.0f;
	mAttachmentID = AttachmentID::ATTACHMENTID_NULL;
	mRenderGroup = RENDER_GROUP_NORMAL;
	mIgnoreClipRect = false;
	mImageOverride = NULL;
	mTruncateDisappearingFrames = true;
	mTrackColor = Color::White;
	mIgnoreColorOverride = false;
	mIgnoreExtraAdditiveColor = false;
}
Reanimation::Reanimation()  //0x471920
{
	mAnimTime = 0;
	mAnimRate = 12.0f;
	mDefinition = NULL;
	mLoopType = ReanimLoopType::REANIM_PLAY_ONCE;
	mLastFrameTime = -1.0f;
	mDead = false;
	mFrameStart = 0;
	mFrameCount = 0;
	mFrameBasePose = -1;
	mOverlayMatrix.LoadIdentity();
	mColorOverride = Color::White;
	mExtraAdditiveColor = Color::White;
	mEnableExtraAdditiveDraw = false;
	mExtraOverlayColor = Color::White;
	mEnableExtraOverlayDraw = false;
	mLoopCount = 0;
	mIsAttachment = false;
	mRenderOrder = 0;
	mReanimationHolder = NULL;
	mTrackInstances = NULL;
	mFilterEffect = FilterEffect::FILTER_EFFECT_NONE;
	mReanimationType = ReanimationType::REANIM_NONE;
}
Reanimation::~Reanimation()  //0x471A20
{
	ReanimationDie();
	ReanimationDelete();
}

void Reanimation::ReanimationInitializeType(float theX, float theY, ReanimationType theReanimType)  //0x471A60
{
	TOD_ASSERT(theReanimType >=0 && theReanimType < gReanimatorDefCount);  // 断言原文照测试版 46EC60
	ReanimatorEnsureDefinitionLoaded(theReanimType, false);
	mReanimationType = theReanimType;
	ReanimationInitialize(theX, theY, &gReanimatorDefArray[(int)theReanimType]);
}

void ReanimationCreateAtlas(ReanimatorDefinition* theDefinition, ReanimationType theReanimationType)  //0x471A90
{
	ReanimationParams& aParam = gReanimationParamArray[(int)theReanimationType];
	if (theDefinition->mReanimAtlas != NULL || TestBit(aParam.mReanimParamFlags, ReanimFlags::PARAMREANIMFLAG_NO_ATLAS))
		return;  // 当动画已存在 Atlas 或无需 Atlas 时，直接退出

	PerfTimer aTimer;
	aTimer.Start();
	//TodHesitationTrace("preatlas");  // [1051] 原版没有这个调用（字串不在 exe 里）
	ReanimAtlas* aAtlas = new ReanimAtlas();
	theDefinition->mReanimAtlas = aAtlas;  // 赋值动画 Atlas 指针
	aAtlas->ReanimAtlasCreate(theDefinition);

	//TodHesitationTrace("atlas '%s'", aParam.mReanimFileName);  // [1051] 原版没有这个调用（字串不在 exe 里）
	int aDuration = max((int)aTimer.GetDuration(), 0);  // [1051] 先转 int 再比较（0x471AE4）
	if (aDuration > 20 && theReanimationType != ReanimationType::REANIM_NONE)  //（仅测试版）创建时间过长的报告
		TodTraceAndLog("LOADING:Long atlas '%s' %d ms on %s", aParam.mReanimFileName, aDuration, gGetCurrentLevelName().c_str());
}






void ReanimationPreload(ReanimationType theReanimationType)
{
	TOD_ASSERT(theReanimationType >= 0 && theReanimationType < gReanimatorDefCount);
	ReanimatorDefinition* aReanimDef = &gReanimatorDefArray[(int)theReanimationType];
	ReanimationCreateAtlas(aReanimDef, theReanimationType);
	if (aReanimDef->mReanimAtlas)
	{
		TodSandImageIfNeeded(aReanimDef->mReanimAtlas->mMemoryImage);
	}
}

void Reanimation::ReanimationInitialize(float theX, float theY, ReanimatorDefinition* theDefinition)  //0x471B00  // 名字照测试版 PDB：aTrackIndex→i
{
	TOD_ASSERT(mTrackInstances == NULL);

	ReanimationCreateAtlas(theDefinition, mReanimationType);
	mDefinition = theDefinition;  // [1051] 原为 mDead、SetPosition、mDefinition 的顺序。原版 mDefinition 的写入（0x471B19）在 mDead（0x471B20）之前


	SetPosition(theX, theY); mDead = false;  // 测试版 46DAF0 的行号表：SetPosition 在第 333 行（+005D），mAnimRate 在第 334 行（+0075）；mDead 的写入没有自己的记录，在哪一行不能确定（单独放在第 331 或 332 行，机器码和行号表也相同）
	mAnimRate = theDefinition->mFPS;
	mLastFrameTime = -1.0f;
	if (theDefinition->mTrackCount != 0)
	{
		mFrameCount = mDefinition->mTracks[0].mTransformCount;

		int aItemSize = theDefinition->mTrackCount * sizeof(ReanimatorTrackInstance);
		mTrackInstances = (ReanimatorTrackInstance*)FindGlobalAllocator(aItemSize)->Calloc(aItemSize);  // 申请动画轨道实例数组所需的内存


		for (int i = 0; i < mDefinition->mTrackCount; i++)  // 遍历初始化数组中每个轨道实例
		{

			new (&mTrackInstances[i])ReanimatorTrackInstance();
		}
	}
	else
		mFrameCount = 0;



}

void Reanimation::Update()  //0x471BC0
{
	if (mFrameCount == 0)
	{
		return;
	}

	if (mDead)
	{
		return;
	}

	TOD_ASSERT(_finite(mAnimRate));

	mLastFrameTime = mAnimTime;  // 更新上一帧的循环率
	mAnimTime += SECONDS_PER_UPDATE * mAnimRate / mFrameCount;  // 更新当前循环率

	if (mAnimRate > 0)
	{
		if (mLoopType == ReanimLoopType::REANIM_LOOP || mLoopType == ReanimLoopType::REANIM_LOOP_FULL_LAST_FRAME)  // [1051] 原为 switch；原版的 Reanimation::Update（471BC0）里没有跳转表，是照源码顺序逐个比较的 if 链
		{
			while (mAnimTime >= 1.0f)
			{
				mLoopCount++;
				mAnimTime -= 1.0f;
			}
		}
		else if (mLoopType == ReanimLoopType::REANIM_PLAY_ONCE || mLoopType == ReanimLoopType::REANIM_PLAY_ONCE_FULL_LAST_FRAME)
		{
			if (mAnimTime >= 1.0f)
			{
				mAnimTime = 1.0f;
				mLoopCount = 1;
				mDead = true;
			}
		}
		else if (mLoopType == ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD || mLoopType == ReanimLoopType::REANIM_PLAY_ONCE_FULL_LAST_FRAME_AND_HOLD)
		{
			if (mAnimTime >= 1.0f)
			{
				mLoopCount = 1;
				mAnimTime = 1.0f;
			}
		}
		else
		{
			TOD_ASSERT();  // 原为 TOD_ASSERT(false)。测试版这个断言推入的条件字串是空的
		}
	}
	else
	{
		if (mLoopType == ReanimLoopType::REANIM_LOOP || mLoopType == ReanimLoopType::REANIM_LOOP_FULL_LAST_FRAME)  // [1051] 原为 switch；原版 471CB8～471CD3 也是照源码顺序逐个比较的 if 链
		{
			while (mAnimTime < 0.0f)
			{
				mLoopCount++;
				mAnimTime += 1.0f;
			}
		}
		else if (mLoopType == ReanimLoopType::REANIM_PLAY_ONCE || mLoopType == ReanimLoopType::REANIM_PLAY_ONCE_FULL_LAST_FRAME)
		{
			if (mAnimTime < 0.0f)
			{
				mAnimTime = 0.0f;
				mLoopCount = 1;
				mDead = true;
			}
		}
		else if (mLoopType == ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD || mLoopType == ReanimLoopType::REANIM_PLAY_ONCE_FULL_LAST_FRAME_AND_HOLD)
		{
			if (mAnimTime < 0.0f)
			{
				mLoopCount = 1;
				mAnimTime = 0.0f;
			}
		}
		else
		{
			TOD_ASSERT();  // 原为 TOD_ASSERT(false)。测试版这个断言推入的条件字串是空的
		}
	}

	for (int aTrackIndex = 0; aTrackIndex < mDefinition->mTrackCount; aTrackIndex++)
	{
		ReanimatorTrackInstance* aTrack = &mTrackInstances[aTrackIndex];

		if (aTrack->mBlendCounter > 0)
		{
			aTrack->mBlendCounter--;  // 更新轨道的混合倒计时
		}

		if (aTrack->mShakeOverride != 0.0f)  // 更新轨道震动
		{
			aTrack->mShakeX = RandRangeFloat(-aTrack->mShakeOverride, aTrack->mShakeOverride);
			aTrack->mShakeY = RandRangeFloat(-aTrack->mShakeOverride, aTrack->mShakeOverride);
		}

		ReanimatorTrack* aTrackDef = &mDefinition->mTracks[aTrackIndex];  // [1051] 原为 strnicmp(mDefinition->mTracks[aTrackIndex].mName, …)。原版 471DD2 mov eax,[ecx] / 471DD4 add eax,[esp+10h] / 471DDA mov edx,[eax]： 先算出轨道的位址再取 mName
		if (strnicmp(aTrackDef->mName, "attacher__", 10) == 0)  // IsAttacher
		{
			UpdateAttacherTrack(aTrackIndex);
		}

		if (aTrack->mAttachmentID != AttachmentID::ATTACHMENTID_NULL)
		{
			SexyTransform2D aOverlayMatrix;
			GetAttachmentOverlayMatrix(aTrackIndex, aOverlayMatrix);
			AttachmentUpdateAndSetMatrix(aTrack->mAttachmentID, aOverlayMatrix);
		}
	}

}

void BlendTransform(ReanimatorTransform* theResult, ReanimatorTransform* theTransform1, ReanimatorTransform* theTransform2, float theBlendFactor)  // 两个来源参数是指针：依 0.9.9.1029  //0x471E50
{
	theResult->mTransX = FloatLerp(theTransform1->mTransX, theTransform2->mTransX, theBlendFactor);   
	theResult->mTransY = FloatLerp(theTransform1->mTransY, theTransform2->mTransY, theBlendFactor);
	theResult->mScaleX = FloatLerp(theTransform1->mScaleX, theTransform2->mScaleX, theBlendFactor);
	theResult->mScaleY = FloatLerp(theTransform1->mScaleY, theTransform2->mScaleY, theBlendFactor);
	theResult->mAlpha = FloatLerp(theTransform1->mAlpha, theTransform2->mAlpha, theBlendFactor);


	float aSkewX2 = theTransform2->mSkewX;
	float aSkewY2 = theTransform2->mSkewY;
	// 推测这里原意是为了确保从两个变换之间的倾斜角度不超过 π（WP 版）。
	while (aSkewX2 > theTransform1->mSkewX + 180.0)  // [1051] 原版相加之后不舍入成 float 就比较（0x471EB3 fadd st(1),st；0x471EB9 fcom st(2)）；上游写 180.0f，单独编译时指令相同。相差超过 180° 时倾斜值直接取 theTransform1 的（测试版相同），不是加减 360°


		aSkewX2 = theTransform1->mSkewX;  // （aSkewX2 -= 360.0f）

	while (aSkewX2 < theTransform1->mSkewX - 180.0)


		aSkewX2 = theTransform1->mSkewX;  // （aSkewX2 += 360.0f）

	while (aSkewY2 > theTransform1->mSkewY + 180.0)


		aSkewY2 = theTransform1->mSkewY;  // （aSkewY2 -= 360.0f）

	while (aSkewY2 < theTransform1->mSkewY - 180.0)


		aSkewY2 = theTransform1->mSkewY;  // （aSkewY2 += 360.0f）


	theResult->mSkewX = FloatLerp(theTransform1->mSkewX, aSkewX2, theBlendFactor);
	theResult->mSkewY = FloatLerp(theTransform1->mSkewY, aSkewY2, theBlendFactor);


	theResult->mFrame = theTransform1->mFrame;
	theResult->mFont = theTransform1->mFont;
	theResult->mText = theTransform1->mText;
	theResult->mImage = theTransform1->mImage;
}

void Reanimation::GetCurrentTransform(int theTrackIndex, ReanimatorTransform* aTransformCurrent)  //0x471F90  // 名字照测试版 PDB：theTransformCurrent→aTransformCurrent
{
	ReanimatorFrameTime aFrameTime;
	GetFrameTime(&aFrameTime);

	GetTransformAtTime(theTrackIndex, aTransformCurrent, &aFrameTime);  // 结合两帧之间的自然补间取得基础变换
	
	ReanimatorTrackInstance* aTrack = &mTrackInstances[theTrackIndex];
	int aImageFrame = FloatRoundToInt(aTransformCurrent->mFrame);

	if (aImageFrame >= 0 && aTrack->mBlendCounter > 0)  // 若当前不为空白帧且轨道处于变换混合过程中
	{
		float aBlendFactor = aTrack->mBlendCounter / (float)aTrack->mBlendTime;
		BlendTransform(aTransformCurrent, aTransformCurrent, &aTrack->mBlendTransform, aBlendFactor);  // 结合覆写变换计算混合后的实际变换
	}
}

void Reanimation::GetTransformAtTime(int theTrackIndex, ReanimatorTransform* aTransform, ReanimatorFrameTime* theFrameTime)  //0x472020  // 名字照测试版 PDB：theTransform→aTransform
{
	TOD_ASSERT(theTrackIndex >= 0 && theTrackIndex < mDefinition->mTrackCount);
	ReanimatorTrack* aTrack = &mDefinition->mTracks[theTrackIndex];
	ReanimatorTrackInstance* aTrackInstance = &mTrackInstances[theTrackIndex];  // [1051] 原版在函数开头就算出轨道实例的位址（0x47202C～0x47203E），最后的判断直接用它


	TOD_ASSERT(aTrack->mTransformCount == mDefinition->mTracks[0].mTransformCount);

	ReanimatorTransform& aTransBefore = aTrack->mTransforms[theFrameTime->mAnimFrameBeforeInt];  // 前一帧的变换定义
	ReanimatorTransform& aTransAfter = aTrack->mTransforms[theFrameTime->mAnimFrameAfterInt];  // 后一帧的变换定义

	aTransform->mTransX = FloatLerp(aTransBefore.mTransX, aTransAfter.mTransX, theFrameTime->mFraction);
	aTransform->mTransY = FloatLerp(aTransBefore.mTransY, aTransAfter.mTransY, theFrameTime->mFraction);
	aTransform->mSkewX = FloatLerp(aTransBefore.mSkewX, aTransAfter.mSkewX, theFrameTime->mFraction);
	aTransform->mSkewY = FloatLerp(aTransBefore.mSkewY, aTransAfter.mSkewY, theFrameTime->mFraction);
	aTransform->mScaleX = FloatLerp(aTransBefore.mScaleX, aTransAfter.mScaleX, theFrameTime->mFraction);
	aTransform->mScaleY = FloatLerp(aTransBefore.mScaleY, aTransAfter.mScaleY, theFrameTime->mFraction);
	aTransform->mAlpha = FloatLerp(aTransBefore.mAlpha, aTransAfter.mAlpha, theFrameTime->mFraction);


	aTransform->mImage = aTransBefore.mImage;
	aTransform->mFont = aTransBefore.mFont;
	aTransform->mText = aTransBefore.mText;




	if (aTransBefore.mFrame != -1.0f && aTransAfter.mFrame == -1.0f && theFrameTime->mFraction > 0.0f && aTrackInstance->mTruncateDisappearingFrames)
		aTransform->mFrame = -1.0f;  // 当从一个非空白帧过渡至空白帧时，若轨道设置了截断消失帧，则删去过渡的过程




	else

		aTransform->mFrame = aTransBefore.mFrame;

}

void Reanimation::MatrixFromTransform(ReanimatorTransform& theTransform, SexyMatrix3& theMatrix)  //0x4720F0
{
	float aSkewX = theTransform.mSkewX * -0.017453292f;  // 将倾斜的角度转化为弧度
	float aSkewY = theTransform.mSkewY * -0.017453292f;

	theMatrix.m00 = cos(aSkewX) * theTransform.mScaleX;
	theMatrix.m10 = -sin(aSkewX) * theTransform.mScaleX;
	theMatrix.m20 = 0.0f;
	theMatrix.m01 = sin(aSkewY) * theTransform.mScaleY;
	theMatrix.m11 = cos(aSkewY) * theTransform.mScaleY;
	theMatrix.m21 = 0.0f;
	theMatrix.m02 = theTransform.mTransX;
	theMatrix.m12 = theTransform.mTransY;
	theMatrix.m22 = 1.0f;


}

void Reanimation::ReanimBltMatrix(Graphics* g, Image* theImage, const SexyMatrix3& theTransform, const Rect& theClipRect, const Color& theColor, int theDrawMode, const Rect& theSrcRect)  //0x472190
{
	ReanimationParams* aReanimParams = &gReanimationParamArray[(int)mReanimationType];
	if (!gSexyAppBase->Is3DAccelerated() &&  // 未开启 3D 硬件加速
		TestBit(aReanimParams->mReanimParamFlags, (int)ReanimFlags::PARAMREANIMFLAG_FAST_DRAW_IN_SW_MODE) &&  // 动画允许使用软件渲染
		FloatApproxEqual(theTransform.m01, 0.0f) && FloatApproxEqual(theTransform.m10, 0.0f) &&  // 横向和纵向的倾斜值均为 0
		theTransform.m00 > 0.0f && theTransform.m11 > 0.0f &&  // 横向和纵向的拉伸值均大于 0



		theColor == Color::White)
	{
		float aScaleX = theTransform.m00;
		float aScaleY = theTransform.m11;


		int aPosX = FloatRoundToInt(theTransform.m02 - aScaleX * theSrcRect.mWidth * 0.5f);
		int aPosY = FloatRoundToInt(theTransform.m12 - aScaleY * theSrcRect.mHeight * 0.5f);

		int aOldMode = g->GetDrawMode();  // 备份原绘制模式
		g->SetDrawMode(theDrawMode);
		Rect aOldClipRect = g->mClipRect;  // 备份原裁剪矩形
		g->SetClipRect(theClipRect);


		if (FloatApproxEqual(aScaleX, 1.0f) && FloatApproxEqual(aScaleY, 1.0f))  // 如果无拉伸

			g->DrawImage(theImage, aPosX, aPosY, theSrcRect);

		else
		{
			int aWidth = FloatRoundToInt(aScaleX * theSrcRect.mWidth);
			int aHeight = FloatRoundToInt(aScaleY * theSrcRect.mHeight);
			Rect aDestRect(aPosX, aPosY, aWidth, aHeight);

			g->DrawImage(theImage, aDestRect, theSrcRect);
		}

		g->SetDrawMode(aOldMode);  // 还原绘制模式
		g->SetClipRect(aOldClipRect);  // 还原裁剪矩形
	}
	else

		TodBltMatrix(g, theImage, theTransform, theClipRect, theColor, theDrawMode, theSrcRect);
}

bool Reanimation::DrawTrack(Graphics* g, int theTrackIndex, int theRenderGroup, TodTriangleGroup* theTriangleGroup)  //0x4723B0  // 名字照测试版 PDB：aFullScreen→aFullscreen
{
	ReanimatorTrackInstance* aTrackInstance = &mTrackInstances[theTrackIndex];  // 目标轨道的指针（测试版 PDB 记的是引用）。先算它再建构 aTransform：原版 472443 mov [esp+3Ch],edi 在 472447 mText 的存入之前；两句对调时编出来在它之后
	ReanimatorTransform aTransform;
	GetCurrentTransform(theTrackIndex, &aTransform);  // 取得当前动画变换
	int aImageFrame = FloatRoundToInt(aTransform.mFrame);  // 图像在贴图中所处的份数
	if (aImageFrame < 0)  // 不存在图像时，返回
		return false;

	Color aColor = aTrackInstance->mTrackColor;
	if (!aTrackInstance->mIgnoreColorOverride)  // 除非轨道无视动画的覆写颜色
	{
		aColor = ColorsMultiply(mColorOverride, aColor);  // 将轨道颜色与动画的覆写颜色进行正片叠底混合。[1051] 原为 ColorsMultiply(aColor, mColorOverride)：原版 4724C7 lea ebx,[esi+48h]（mColorOverride）/ 4724CA lea edi,[esp+28h]（aColor），第一个参数由 ebx 传；测试版 46DD22～46DD2F 也是 mColorOverride 在前。两个参数对调，结果相同
	}
	// [1051] 原为 g->GetColorizeImages()／g->GetColor()（框架 /Ob1，编成 call）。原版 DrawTrack 里 cmp byte ptr [g+48h],0、lea [g+30h] 直接读成员
	if (g->mColorizeImages)  // 若 Graphics 着色
	{
		aColor = ColorsMultiply(aColor, g->mColor);  // 将颜色再与 Graphics 的颜色进行正片叠底混合
	}
	int aImageAlpha = ClampInt(FloatRoundToInt(aTransform.mAlpha * aColor.mAlpha), 0, 255);
	if (aImageAlpha <= 0)  // 当图像完全透明时，返回
	{
		return false;
	}
	aColor.mAlpha = aImageAlpha;

	Color aExtraAdditiveColor;
	if (mEnableExtraAdditiveDraw)  // 如果动画启用额外叠加颜色（高亮）
	{
		aExtraAdditiveColor = mExtraAdditiveColor;
		aExtraAdditiveColor.mAlpha = ColorComponentMultiply(mExtraAdditiveColor.mAlpha, aImageAlpha);
	}
	Color aExtraOverlayColor;
	if (mEnableExtraOverlayDraw)
	{
		aExtraOverlayColor = mExtraOverlayColor;
		aExtraOverlayColor.mAlpha = ColorComponentMultiply(mExtraOverlayColor.mAlpha, aImageAlpha);
	}

	Rect aClipRect = g->mClipRect;
	if (aTrackInstance->mIgnoreClipRect)  // 如果轨道无视裁剪矩形
	{
		aClipRect = Rect(0, 0, BOARD_WIDTH, BOARD_HEIGHT);  // 裁剪矩形重置为屏幕矩形
	}

	Image* aImage = aTransform.mImage;
	ReanimAtlasImage* aAtlasImage = NULL;
	if (mDefinition->mReanimAtlas != NULL && aImage != NULL)  // 如果 atlas 存在且当前变换存在图像（aTransform.mImage 实际为整数型的图集编号）
	{
		aAtlasImage = mDefinition->mReanimAtlas->GetEncodedReanimAtlas(aImage);  // 取得相应的图集数据
		if (aAtlasImage != NULL)  // 如果是合法的图集编号，成功取得对应指针
		{
			aImage = aAtlasImage->mOriginalImage;  // 将真正的 Sexy::Image* 类型的贴图赋值给 aImage
		}
		if (aTrackInstance->mImageOverride != NULL)  // 如果目标轨道存在覆写贴图
		{
			aAtlasImage = NULL;  // 不使用图集
		}
	}
	SexyMatrix3 aMatrix;
	bool aFullscreen = false;
	if (aImage != NULL)  // 如果存在贴图。此处若上一步中图集编号非法，则可能导致崩溃
	{
		int aCelWidth = aImage->GetCelWidth();
		int aCelHeight = aImage->GetCelHeight();
		aMatrix.LoadIdentity();
		SexyMatrix3Translation(aMatrix, aCelWidth * 0.5f, aCelHeight * 0.5f);  // 将矩阵变换的坐标设定在贴图的中心位置
	}
	else if (aTransform.mFont != NULL && *aTransform.mText != '\0')  // 如果存在字体且文本不为空
	{
		aMatrix.LoadIdentity();
		int aWidth = aTransform.mFont->StringWidth(aTransform.mText);
		SexyMatrix3Translation(aMatrix, -aWidth * 0.5f, aTransform.mFont->mAscent);
	}
	// 原为 else { if (stricmp(…)) return false; aFullScreen = true; }。测试版 46DC60：721 SexyMatrix3Translation 的下一个记录就是 723 的 stricmp
	//        （}、else if），725 mov byte ptr [esp+17h],1（aFullscreen）、return 的 jne 记在 723，733 才是下一句
	else if (stricmp(mDefinition->mTracks[theTrackIndex].mName, "fullscreen") == 0)  // 既没有图像也没有文本、但是全屏轨道
	{
		aFullscreen = true;  // 标记全屏轨道，后续会填充一个屏幕大小的矩形
	}
	else
	{
		return false;  // 无需绘制
	}

	if (mDefinition->mReanimAtlas != NULL && aAtlasImage == NULL)  // 有 atlas 但不用的情况
		theTriangleGroup->DrawGroup(g);  // 先把原有的三角组绘制了

	SexyMatrix3 aTransformMatrix;
	MatrixFromTransform(aTransform, aTransformMatrix);
	SexyMatrix3Multiply(aMatrix, aTransformMatrix, aMatrix);  // 以动画变换矩阵作用 aMatrix
	SexyMatrix3Multiply(aMatrix, mOverlayMatrix, aMatrix);  // 以动画覆写矩阵作用 aMatrix
	SexyMatrix3Translation(aMatrix, aTrackInstance->mShakeX + g->mTransX - 0.5f, aTrackInstance->mShakeY + g->mTransY - 0.5f);  // 轨道震动及 g 的影响

	if (aAtlasImage != NULL)  // 如果存在图集（动画定义存在 atlas，轨道变换存在图像，轨道不存在覆写贴图）
	{
		Rect aSrcRect(aAtlasImage->mX, aAtlasImage->mY, aAtlasImage->mWidth, aAtlasImage->mHeight);
		aImage = mDefinition->mReanimAtlas->mMemoryImage;
		if (mFilterEffect != FilterEffect::FILTER_EFFECT_NONE)  // 如果动画存在滤镜
		{
			aImage = FilterEffectGetImage(aImage, mFilterEffect);  // 取得滤镜后的贴图
		}
		theTriangleGroup->AddTriangle(g, aImage, aMatrix, aClipRect, aColor, g->mDrawMode, aSrcRect);  // 向三角组中添加三角形
		if (mEnableExtraAdditiveDraw && !aTrackInstance->mIgnoreExtraAdditiveColor)  // 如果动画存在额外叠加颜色且轨道不能无视之
		{
			theTriangleGroup->AddTriangle(g, aImage, aMatrix, aClipRect, aExtraAdditiveColor, Graphics::DRAWMODE_ADDITIVE, aSrcRect);
		}
		if (mEnableExtraOverlayDraw)
		{
			Image* aOverlayImage = FilterEffectGetImage(aImage, FilterEffect::FILTER_EFFECT_WHITE);  // 原为写在 AddTriangle 的引数里。原版 47290D call FilterEffectGetImage、472912 add esp,4 之后才推 AddTriangle 的引数：先存区域变量（同下面 aImage 那一支）
			theTriangleGroup->AddTriangle(g, aOverlayImage, aMatrix, aClipRect, aExtraOverlayColor, Graphics::DRAWMODE_NORMAL, aSrcRect);
		}
	}
	else if (aImage != NULL)  // 如果不存在 atlas 但轨道变换存在图像
	{
		if (aTrackInstance->mImageOverride != NULL)  // 如果轨道存在覆写贴图
		{
			aImage = aTrackInstance->mImageOverride;  // 将贴图替换为覆写贴图
		}
		if (mFilterEffect != FilterEffect::FILTER_EFFECT_NONE)  // 如果动画存在滤镜
		{
			aImage = FilterEffectGetImage(aImage, mFilterEffect);  // 将贴图替换为滤镜后的贴图
		}
		while (aImageFrame >= aImage->mNumCols)
		{
			aImageFrame -= aImage->mNumCols;  // 确保绘制的列数不会超过贴图最后一列
		}

		int aCelWidth = aImage->GetCelWidth();
		// 原为 GetCelHeight 写在 Rect 的引数里。测试版 46DC60 第 795 行 GetCelWidth、796 行 GetCelHeight、797 行 Rect、799 行 ReanimBltMatrix：先存区域变数
		int aCelHeight = aImage->GetCelHeight();
		Rect aSrcRect(aImageFrame * aCelWidth, 0, aCelWidth, aCelHeight);
		ReanimBltMatrix(g, aImage, aMatrix, aClipRect, aColor, g->mDrawMode, aSrcRect);  // 带矩阵绘制轨道图像
		if (mEnableExtraAdditiveDraw)
		{
			ReanimBltMatrix(g, aImage, aMatrix, aClipRect, aExtraAdditiveColor, Graphics::DRAWMODE_ADDITIVE, aSrcRect);
		}
		if (mEnableExtraOverlayDraw)
		{
			Image* aOverlayImage = FilterEffectGetImage(aImage, FilterEffect::FILTER_EFFECT_WHITE);
			ReanimBltMatrix(g, aOverlayImage, aMatrix, aClipRect, aExtraOverlayColor, Graphics::DRAWMODE_NORMAL, aSrcRect);
		}
	}
	else if (aTransform.mFont != NULL && *aTransform.mText != '\0')  // 如果不存在图像但存在文本
	{
		TodDrawStringMatrix(g, aTransform.mFont, aMatrix, aTransform.mText, aColor);
		if (mEnableExtraAdditiveDraw)
		{
			int aOldMode = g->mDrawMode;  // 备份绘制模式  [1051] 原为 g->GetDrawMode()。原版直接 mov reg,[g+44h]
			g->SetDrawMode(Graphics::DRAWMODE_ADDITIVE);
			TodDrawStringMatrix(g, aTransform.mFont, aMatrix, aTransform.mText, aExtraAdditiveColor);
			g->SetDrawMode(aOldMode);  // 还原绘制模式
		}
	}
	else if (aFullscreen)  // 不存在图像和文本，但是全屏
	{
		Color aOldColor = g->GetColor();  // 备份颜色
		g->SetColor(aColor);
		g->FillRect(-g->mTransX, -g->mTransY, BOARD_WIDTH, BOARD_HEIGHT);
		g->SetColor(aOldColor);  // 还原颜色
	}
	return true;
}





































//0x472B70
Image* Reanimation::GetCurrentTrackImage(const char* theTrackName)
{
	int aTrackIndex = FindTrackIndex(theTrackName);

	ReanimatorTransform aTransform;
	GetCurrentTransform(aTrackIndex, &aTransform);


	Image* aImage = aTransform.mImage;
	if (mDefinition->mReanimAtlas != NULL && aImage != NULL)  // 如果存在图集且存在图像（否则返回的 aImage 为 NULL）
	{
		ReanimAtlasImage* aAtlasImage = mDefinition->mReanimAtlas->GetEncodedReanimAtlas(aImage);  // 取得相应的图集数据

		if (aAtlasImage != NULL)
			aImage = aAtlasImage->mOriginalImage;  // 返回图集对应的原贴图
	}



	return aImage;
}

void Reanimation::GetTrackMatrix(int theTrackIndex, SexyTransform2D& theMatrix)  //0x472C00
{
	ReanimatorTrackInstance* aTrackInstance = &mTrackInstances[theTrackIndex];

	ReanimatorTransform aTransform;
	GetCurrentTransform(theTrackIndex, &aTransform);

	int aImageFrame = FloatRoundToInt(aTransform.mFrame);
	Image* aImage = aTransform.mImage;

	if (mDefinition->mReanimAtlas != NULL && aImage != NULL)  // 如果存在图集且存在图像（否则返回的 aImage 为 NULL）
	{
		ReanimAtlasImage* aAtlasImage = mDefinition->mReanimAtlas->GetEncodedReanimAtlas(aImage);  // 取得相应的图集数据

		if (aAtlasImage != NULL)

			aImage = aAtlasImage->mOriginalImage;  // 返回图集对应的原贴图
	}


	theMatrix.LoadIdentity();

	if (aImage != NULL && aImageFrame >= 0)
	{
		int aCelWidth = aImage->GetCelWidth();
		int aCelHeight = aImage->GetCelHeight();

		SexyMatrix3Translation(theMatrix, aCelWidth * 0.5f, aCelHeight * 0.5f);  // 将矩阵变换的坐标设定在贴图的中心位置
	}
	else if (aTransform.mFont != NULL && *aTransform.mText != '\0')
	{
		SexyMatrix3Translation(theMatrix, 0.0f, aTransform.mFont->mAscent);
	}

	SexyTransform2D aTransformMatrix;
	MatrixFromTransform(aTransform, aTransformMatrix);


	SexyMatrix3Multiply(theMatrix, aTransformMatrix, theMatrix);  // 以动画变换矩阵作用 theMatrix
	SexyMatrix3Multiply(theMatrix, mOverlayMatrix, theMatrix);  // 以动画覆写矩阵作用 theMatrix

	SexyMatrix3Translation(theMatrix, aTrackInstance->mShakeX - 0.5f, aTrackInstance->mShakeY - 0.5f);  // 轨道震动的影响
}

void Reanimation::GetFrameTime(ReanimatorFrameTime* theFrameTime)  //0x472D90
{
	TOD_ASSERT(mFrameStart + mFrameCount <= mDefinition->mTracks[0].mTransformCount);
	int aFrameCount;


	if (mLoopType == ReanimLoopType::REANIM_PLAY_ONCE_FULL_LAST_FRAME ||
		mLoopType == ReanimLoopType::REANIM_LOOP_FULL_LAST_FRAME ||
		mLoopType == ReanimLoopType::REANIM_PLAY_ONCE_FULL_LAST_FRAME_AND_HOLD)
		aFrameCount = mFrameCount;
	else




		aFrameCount = mFrameCount - 1;


	float aAnimPosition = mFrameStart + mAnimTime * aFrameCount;
	float aAnimFrameBefore = floorf(aAnimPosition);  // 说明见档尾（Reanimation::GetFrameTime）
	theFrameTime->mFraction = aAnimPosition - aAnimFrameBefore;
	theFrameTime->mAnimFrameBeforeInt = FloatRoundToInt(aAnimFrameBefore);

	if (theFrameTime->mAnimFrameBeforeInt >= mFrameStart + mFrameCount - 1)  // 如果当前处于结束的一帧
	{



		theFrameTime->mAnimFrameBeforeInt = mFrameStart + mFrameCount - 1;
		theFrameTime->mAnimFrameAfterInt = theFrameTime->mAnimFrameBeforeInt;  // 将前、后的整数帧均赋值为最后一帧
	}
	else
	{
		theFrameTime->mAnimFrameAfterInt = theFrameTime->mAnimFrameBeforeInt + 1;  // 后一整数帧等于前一整数帧的后一帧
	}

	TOD_ASSERT(theFrameTime->mAnimFrameBeforeInt >= 0 && theFrameTime->mAnimFrameAfterInt < mDefinition->mTracks[0].mTransformCount);
}

void Reanimation::Draw(Graphics* g)
{ 
	DrawRenderGroup(g, RENDER_GROUP_NORMAL);  // 说明见档尾（Reanimation::Draw）
}

void Reanimation::DrawRenderGroup(Graphics* g, int theRenderGroup)  //0x472E40
{
	if (mDead)
		return;



	TodTriangleGroup aTriangleGroup;

	for (int aTrackIndex = 0; aTrackIndex < mDefinition->mTrackCount; aTrackIndex++)
	{
		ReanimatorTrackInstance* aTrackInstance = &mTrackInstances[aTrackIndex];

		if (aTrackInstance->mRenderGroup == theRenderGroup)
		{



			bool aTrackDrawn = DrawTrack(g, aTrackIndex, theRenderGroup, &aTriangleGroup);

			if (aTrackInstance->mAttachmentID != AttachmentID::ATTACHMENTID_NULL)
			{

				aTriangleGroup.DrawGroup(g);

				AttachmentDraw(aTrackInstance->mAttachmentID, g, !aTrackDrawn);
			}
		}
	}
	aTriangleGroup.DrawGroup(g);
}

int Reanimation::FindTrackIndex(const char* theTrackName)  //0x472F30
{
	for (int aTrackIndex = 0; aTrackIndex < mDefinition->mTrackCount; aTrackIndex++)
	{
		if (stricmp(mDefinition->mTracks[aTrackIndex].mName, theTrackName) == 0)
		{
			return aTrackIndex;
		}
	}

	TodTrace("Can't find track '%s'", theTrackName);

	return 0;
}

void Reanimation::AttachToAnotherReanimation(Reanimation* theAttachReanim, const char* theTrackName)  //0x472F80
{
	if (theAttachReanim->mDefinition->mTrackCount == 0)  // [1051] 原为 mTrackCount <= 0。原版只判断等于 0：472F86 cmp dword ptr [eax+4],0 / 472F8A je 472FCE（<= 编出来是 jle）。【极端情况下会改变行为】轨道数是负数时原版照样往下做（上游直接返回）；正常的动画定义轨道数不会是负数。
		return;




	if (theAttachReanim->mFrameBasePose == -1)


		theAttachReanim->mFrameBasePose = theAttachReanim->mFrameStart;  // 将当前动作的起始帧作为变换基准帧


	ReanimatorTrackInstance* aTrackInstance = theAttachReanim->GetTrackInstanceByName(theTrackName);



	AttachReanim(aTrackInstance->mAttachmentID, this, 0.0f, 0.0f);
}


//0x472FD0
void Reanimation::GetTrackBasePoseMatrix(int theTrackIndex, SexyTransform2D& theBasePoseMatrix)  // 名字照测试版 PDB：theBasePosMatrix→theBasePoseMatrix
{
	if (mFrameBasePose == NO_BASE_POSE)
	{
		theBasePoseMatrix.LoadIdentity();
		return;
	}



	int aBasePos = mFrameBasePose;
	if (aBasePos == -1)
	{
		aBasePos = mFrameStart;
	}


	ReanimatorFrameTime aStartTime = { 0.0f,
		aBasePos,
		aBasePos + 1 };
	ReanimatorTransform aTransformStart;
	GetTransformAtTime(theTrackIndex, &aTransformStart, &aStartTime);

	MatrixFromTransform(aTransformStart, theBasePoseMatrix);
}

AttachEffect* Reanimation::AttachParticleToTrack(const char* theTrackName, TodParticleSystem* theParticleSystem, float thePosX, float thePosY)  //0x473070
{
	int aTrackIndex = FindTrackIndex(theTrackName);

	ReanimatorTrackInstance* aTrackInstance = &mTrackInstances[aTrackIndex];


	SexyTransform2D aBasePoseMatrix;
	GetTrackBasePoseMatrix(aTrackIndex, aBasePoseMatrix);  // 取得轨道基础形态的变换矩阵
	SexyVector2 aPosition = aBasePoseMatrix * SexyVector2(thePosX, thePosY);  // 以基础形态的矩阵变换位置向量

	return AttachParticle(aTrackInstance->mAttachmentID, theParticleSystem, aPosition.x, aPosition.y);
}

void Reanimation::GetAttachmentOverlayMatrix(int theTrackIndex, SexyTransform2D& theOverlayMatrix)  //0x473110
{
	ReanimatorTransform aTransform;
	GetCurrentTransform(theTrackIndex, &aTransform);  // 取得含混合、不含覆写的自然变换

	SexyTransform2D aTransformMatrix;
	MatrixFromTransform(aTransform, aTransformMatrix);


	SexyMatrix3Multiply(aTransformMatrix, mOverlayMatrix, aTransformMatrix);  // 以动画覆写矩阵作用于动画变换矩阵

	SexyTransform2D aBasePoseMatrix;
	GetTrackBasePoseMatrix(theTrackIndex, aBasePoseMatrix);  // 取得轨道基础形态的变换矩阵

	SexyTransform2D aBasePoseMatrixInv;
	SexyMatrix3Inverse(aBasePoseMatrix, aBasePoseMatrixInv);  // 取得基础形态矩阵的逆

	theOverlayMatrix = aTransformMatrix * aBasePoseMatrixInv;
}

void Reanimation::GetFramesForLayer(const char* theTrackName, int& theFrameStart, int& theFrameCount)  //0x4731D0
{
	if (mDefinition->mTrackCount == 0)  // 如果动画没有轨道
	{

		theFrameStart = 0;
		theFrameCount = 0;
		return;
	}

	int aTrackIndex = FindTrackIndex(theTrackName);

	TOD_ASSERT(aTrackIndex >= 0 && aTrackIndex < mDefinition->mTrackCount);
	ReanimatorTrack* aTrack = &mDefinition->mTracks[aTrackIndex];
	theFrameStart = 0;
	theFrameCount = 1;
	// [1051] 第二个循环接着第一个循环停下的位置往后找（原为 for (int j = theFrameStart; …)）：原版 0x473245 直接拿第一个循环的计数器继续，没有重新读 theFrameStart
	int i;

	for (i = 0; i < aTrack->mTransformCount; i++)
	{
		ReanimatorTransform& aTransform = aTrack->mTransforms[i];
		if (aTransform.mFrame >= 0.0f)
		{
			theFrameStart = i;  // 取轨道上的首个非空白帧作为起始帧
			break;
		}
	}

	for (; i < aTrack->mTransformCount; i++)
	{
		ReanimatorTransform& aTransform = aTrack->mTransforms[i];
		if (aTransform.mFrame >= 0.0f)

			theFrameCount = i - theFrameStart + 1;  // 取从起始帧至轨道最后一个非空白帧之间为帧数量
	}

}

void Reanimation::SetFramesForLayer(const char* theTrackName)  //0x473280
{
	if (mAnimRate >= 0)
		mAnimTime = 0.0f;


	else

		mAnimTime = 0.9999999f;
	mLastFrameTime = -1.0f;



	GetFramesForLayer(theTrackName, mFrameStart, mFrameCount);
}

bool Reanimation::TrackExists(const char* theTrackName)  //0x4732C0
{
	for (int aTrackIndex = 0; aTrackIndex < mDefinition->mTrackCount; aTrackIndex++)
	{
		if (stricmp(mDefinition->mTracks[aTrackIndex].mName, theTrackName) == 0)
		{
			return true;
		}
	}

	return false;
}

void Reanimation::StartBlend(int theBlendTime)  //0x473310
{
	for (int aTrackIndex = 0; aTrackIndex < mDefinition->mTrackCount; aTrackIndex++)
	{
		ReanimatorTransform aTransform;
		GetCurrentTransform(aTrackIndex, &aTransform);

		int aImageFrame = FloatRoundToInt(aTransform.mFrame);

		if (aImageFrame < 0)
		{
			continue;
		}

		ReanimatorTrackInstance* aTrackInstance = &mTrackInstances[aTrackIndex];  // 若当前轨道当前不处于空白帧

		aTrackInstance->mBlendTransform = aTransform;  // 记录当前变换为混合的初始（源）变换
		aTrackInstance->mBlendCounter = theBlendTime;  // [1051] 原版先写 mBlendCounter（0x4733B1 mov [eax],ecx）再写 mBlendTime（0x4733B3 mov [eax+4],ecx）
		aTrackInstance->mBlendTime = theBlendTime;


		aTrackInstance->mBlendTransform.mFont = NULL;
		aTrackInstance->mBlendTransform.mText = "";
		aTrackInstance->mBlendTransform.mImage = NULL;
	}
}

void Reanimation::ReanimationDelete()
{
	TOD_ASSERT(mDead);

	if (mTrackInstances != NULL)
	{
		int aItemSize = mDefinition->mTrackCount * sizeof(ReanimatorTrackInstance);
		TodAllocator* aAllocator = FindGlobalAllocator(aItemSize);  // [1051] 原为 FindGlobalAllocator(aItemSize)->Free(mTrackInstances, aItemSize);（mTrackInstances 在呼叫之前就读进 ebx）。原版 471A3A call FindGlobalAllocator 之后 471A3F 才重读 mov ecx,[esi+58h]，推测先把分配器存进区域变数。结果相同
		aAllocator->Free(mTrackInstances, aItemSize);  // 由 TodAllocator 回收动画轨道的内存区域
		mTrackInstances = NULL;
	}
}

void Reanimation::ReanimationDie()  //0x4733F0
{




	if (mDead)
	{
		return;
	}

	mDead = true;

	for (int aTrackIndex = 0; aTrackIndex < mDefinition->mTrackCount; aTrackIndex++)
	{
		TOD_ASSERT(mTrackInstances);

		AttachmentDie(mTrackInstances[aTrackIndex].mAttachmentID);
	}
}

void Reanimation::SetShakeOverride(const char* theTrackName, float theShakeAmount)
{
	int aTrackIndex = FindTrackIndex(theTrackName);  // 说明见档尾（Reanimation::SetShakeOverride）
	ReanimatorTrackInstance* aTrackInstance = &mTrackInstances[aTrackIndex];

	aTrackInstance->mShakeOverride = theShakeAmount;
}

Image* Reanimation::GetImageOverride(const char* theTrackName)  //0x473470
{
	ReanimatorTrackInstance* aTrackInstance = GetTrackInstanceByName(theTrackName);


	return aTrackInstance->mImageOverride;
}

void Reanimation::SetImageOverride(const char* theTrackName, Image* theImage)  //0x473490
{
	ReanimatorTrackInstance* aTrackInstance = GetTrackInstanceByName(theTrackName);


	aTrackInstance->mImageOverride = theImage;
}

void Reanimation::SetTruncateDisappearingFrames(const char* theTrackName, bool theTruncateDisappearingFrames)  //0x4734B0
{
	if (theTrackName == NULL)  // 若给出的轨道名称为空指针
	{
		for (int aTrackIndex = 0; aTrackIndex < mDefinition->mTrackCount; aTrackIndex++)  // 依次设置每一轨道
		{
			ReanimatorTrackInstance& aTrack = mTrackInstances[aTrackIndex];  // [1051] 原为直接写 mTrackInstances[aTrackIndex].…。原版 4734C9 mov [ecx+esi+5Dh],dl：归纳变数在前、阵列指针在后——经由参考变数写
			aTrack.mTruncateDisappearingFrames = theTruncateDisappearingFrames;
		}
	}
	else
	{
		int aTrackIndex = FindTrackIndex(theTrackName);  // 说明见档尾（Reanimation::SetTruncateDisappearingFrames）
		ReanimatorTrackInstance* aTrackInstance = &mTrackInstances[aTrackIndex];

		aTrackInstance->mTruncateDisappearingFrames = theTruncateDisappearingFrames;
	}
}

ReanimationHolder::ReanimationHolder()  // 原为 Reanimator.h 里的 inline
{
}

ReanimationHolder::~ReanimationHolder()  //0x473500
{
	DisposeHolder();
}

void ReanimationHolder::InitializeHolder()
{
	mReanimations.DataArrayInitialize(1024U, "reanims");
}

void ReanimationHolder::DisposeHolder()  // 上游在 ReanimationHolder::ReanimationHolder 的前面。位置照测试版 Reanimator.cpp 的行号表：建构函数 1248～1249、解构函数 1252～1254、InitializeHolder 1257～1259、DisposeHolder 1262～1267（测试版 46DC30，和 DataArray<Reanimation> 的解构函数合并成同一份）、AllocReanimation 1270～1280。原版没有 DisposeHolder 的本体；例外处理表在映像里的先后（推测＝LTCG 产生函数的次序）也和这个位置相合
{
	mReanimations.DataArrayDispose();



}

Reanimation* ReanimationHolder::AllocReanimation(float theX, float theY, int theRenderOrder, ReanimationType theReanimationType)  //0x473590
{
	TOD_ASSERT(mReanimations.mSize != mReanimations.mMaxSize);

	Reanimation* aReanim = mReanimations.DataArrayAlloc();
	aReanim->mReanimationHolder = this;
	aReanim->mRenderOrder = theRenderOrder;

	aReanim->ReanimationInitializeType(theX, theY, theReanimationType);

	return aReanim;
}

void ReanimatorEnsureDefinitionLoaded(ReanimationType theReanimType, bool theIsPreloading)  //0x4735E0
{
	TOD_ASSERT(theReanimType >= 0 && theReanimType < gReanimatorDefCount);
	ReanimatorDefinition* aReanimDef = &gReanimatorDefArray[(int)theReanimType];

	if (aReanimDef->mTracks != NULL)  // 如果轨道指针不为空指针，说明定义数据已经加载
		return;
	ReanimationParams* aReanimParams = &gReanimationParamArray[(int)theReanimType];




	if (theIsPreloading)
	{
		if (gSexyAppBase->mShutdown || gAppCloseRequest())  // 预加载时若程序退出，则取消加载
			return;
	}
	else  // < 以下部分仅测试版执行 >
	{



		if (gAppHasUsedCheatKeys())

			TodTraceAndLog("Cheater failed to preload '%s' on %s", aReanimParams->mReanimFileName, gGetCurrentLevelName().c_str());

		else

			TodTraceAndLog("Non-cheater failed to preload '%s' on %s", aReanimParams->mReanimFileName, gGetCurrentLevelName().c_str());
	}  // < 以上部分仅测试版执行 >


	PerfTimer aTimer;
	aTimer.Start();


	TodHesitationBracket aHesitation("Load Reanim '%s'", aReanimParams->mReanimFileName);

	if (!ReanimationLoadDefinition(aReanimParams->mReanimFileName, aReanimDef))
	{
		char aBuf[1024];
		sprintf(aBuf, "Failed to load reanim '%s'", aReanimParams->mReanimFileName);  // [1051] 原版 0x473700 call _sprintf（0x61D4E6）
		TodErrorMessageBox(aBuf, "Error");
	}

	int aDuration = max((int)aTimer.GetDuration(), 0);  // [1051] 原为 aTimer.GetDuration()。原版 0x47371C：call GetDuration; call __ftol2; test eax,eax; jle; call GetDuration; fstp st(0)
	if (aDuration > 100)  //（仅测试版）创建时间过长的报告

		TodTraceAndLog("LOADING:Long reanim '%s' %d ms on %s", aReanimParams->mReanimFileName, aDuration, gGetCurrentLevelName().c_str());

}

//0x473750
void ReanimatorLoadDefinitions(ReanimationParams* theReanimationParamArray, int theReanimationParamArraySize)
{
	TodHesitationBracket aHesitation(_S("ReanimatorLoadDefinitions"));
	TOD_ASSERT(!gReanimationParamArray && !gReanimatorDefArray);
	gReanimationParamArraySize = theReanimationParamArraySize;
	gReanimationParamArray = theReanimationParamArray;
	gReanimatorDefCount = theReanimationParamArraySize;
	gReanimatorDefArray = new ReanimatorDefinition[theReanimationParamArraySize];

	for (int i = 0; i < gReanimationParamArraySize; i++)
	{
		ReanimationParams* aReanimationParams = &theReanimationParamArray[i];
		TOD_ASSERT(aReanimationParams->mReanimationType == i);
		// [1051] 原为 if (DefinitionIsCompiled(StringToSexyString(mReanimFileName))) ReanimatorEnsureDefinitionLoaded(mReanimationType, true);
		// 原版回圈里只建立再释放一个字串，不会预先载入动画定义
		// [1051] 这个字串不是凭空多出来的，是下面这个判断被编译器消掉之后剩下的。测试版 46E800 第 1357～1359 行是
		//        if (!DefinitionIsCompiled(档名)) { ReanimatorEnsureDefinitionLoaded(种类, true); }（46E923 call DefinitionIsCompiled / test al,al / sete bl / … / 46E966 call）。
		//        1051 的 release 版 DefinitionIsCompiled 恒为真（见 Definition.cpp），内联之后判断与呼叫整个消失，行为和只写一个字串时相同。
		//        证据：字串解构前的 47382D mov byte ptr [esp+140h],bl（例外状态存回 0）。只建立再释放一个字串时编不出这一句；
		//        字串写成条件里的暂时值（测试版的写法）或先存进具名变数，整个建置编出来都有这一句，和原版相同（对照建置）。
		//        推测的原因：例外状态的存入是在那个呼叫还没被消掉的时候排的，呼叫落在字串的生存期里，离开时才需要把状态存回来。
		//        所以由 1051 的机器码分不出是哪一种（测试版的档名是条件里的暂时字串，先解构再呼叫）；这里写成具名变数是选的
		std::string aReanimFileName = aReanimationParams->mReanimFileName;
		if (!DefinitionIsCompiled(aReanimFileName))
		{
			ReanimatorEnsureDefinitionLoaded(aReanimationParams->mReanimationType, true);
		}
	}
}
void ReanimatorFreeDefinitions()  //0x473870
{
	for (int i = 0; i < gReanimatorDefCount; i++)
	{
		ReanimationFreeDefinition(&gReanimatorDefArray[i]);
	}

	delete[] gReanimatorDefArray;

	gReanimatorDefArray = NULL;
	gReanimatorDefCount = 0;
	gReanimationParamArray = NULL;
	gReanimationParamArraySize = 0;
}

void Reanimation::SetPosition(float theX, float theY) 
{ 
	mOverlayMatrix.m02 = theX;
	mOverlayMatrix.m12 = theY;
}

void Reanimation::OverrideScale(float theScaleX, float theScaleY)
{
	mOverlayMatrix.m00 = theScaleX;
	mOverlayMatrix.m11 = theScaleY;
}

float Reanimation::GetTrackVelocity(const char* theTrackName)  //0x4738D0
{
	ReanimatorFrameTime aFrameTime;
	GetFrameTime(&aFrameTime);

	int aTrackIndex = FindTrackIndex(theTrackName);

	TOD_ASSERT(aTrackIndex >= 0 && aTrackIndex < mDefinition->mTrackCount);
	ReanimatorTrack* aTrack = &mDefinition->mTracks[aTrackIndex];
	// [1051] 原为 float aDis = …mTransX - …mTransX; return aDis * SECONDS_PER_UPDATE * mAnimRate;（差先 fstp / fld 舍入成 float）。 原版相减之后直接相乘：473906 fld [ecx+eax] / 47390A fsub [edx+eax] / 47390D fmul qword ptr [0.01] / 473913 fmul [ebx+8]，只在回传前舍入一次。 【极端情况下会改变行为】中间的差不再先舍入成 float，结果可能差最低一位。
	// [1051] 原版 4738D0 sub esp,14h，最低的那一格没有人读写（推测是为了对齐垫的，见档尾）；回传前舍入用的是 473917 fstp [esp+4] 那一格。
	double aDis = aTrack->mTransforms[aFrameTime.mAnimFrameAfterInt].mTransX - aTrack->mTransforms[aFrameTime.mAnimFrameBeforeInt].mTransX;  // 测试版 46D100 第 1402 行只有两个下标的定址（imul 2Ch），fld／fsub 起在第 1404 行：区域变量的 x87 运算沉到使用它的那一句。double 不舍入（float 会多出 fstp／fld），机器码不变

	return aDis * SECONDS_PER_UPDATE * mAnimRate;  // 瞬时速率 = 两帧间的横坐标之差 * 一帧的时长 * 动画速率  // 说明见档尾（Reanimation::GetTrackVelocity）
}

bool Reanimation::IsTrackShowing(const char* theTrackName)  //0x473930
{
	ReanimatorFrameTime aFrameTime;
	GetFrameTime(&aFrameTime);

	int aTrackIndex = FindTrackIndex(theTrackName);

	TOD_ASSERT(aTrackIndex >= 0 && aTrackIndex < mDefinition->mTrackCount);


	ReanimatorTransform& aTransform = mDefinition->mTracks[aTrackIndex].mTransforms[aFrameTime.mAnimFrameAfterInt];
	if (aTransform.mFrame >= 0.0f)  // 返回下一整数帧是否存在图像
	{
		return true;
	}


	return false;

}

void Reanimation::ShowOnlyTrack(const char* theTrackName)  //0x473980
{
	for (int i = 0; i < mDefinition->mTrackCount; i++)
	{
		ReanimatorTrack* aTrack = &mDefinition->mTracks[i];  // 说明见档尾（Reanimation::ShowOnlyTrack）
		ReanimatorTrackInstance* aTrackInstance = &mTrackInstances[i];

		aTrackInstance->mRenderGroup = stricmp(aTrack->mName, theTrackName) == 0 ? RENDER_GROUP_NORMAL : RENDER_GROUP_HIDDEN;
	}







}

void Reanimation::AssignRenderGroupToTrack(const char* theTrackName, int theRenderGroup)  //0x4739E0
{
	for (int i = 0; i < mDefinition->mTrackCount; i++)
	{
		ReanimatorTrack* aTrack = &mDefinition->mTracks[i];  // [1051] 原版先算出轨道的位址再取 mName（0x4739F5 add eax,edi; mov eax,[eax]）

		if (stricmp(aTrack->mName, theTrackName) != 0)
		{
			continue;
		}


		mTrackInstances[i].mRenderGroup = theRenderGroup;  // 仅设置首个名称恰好为 theTrackName 的轨道
		return;
	}
}

void Reanimation::AssignRenderGroupToPrefix(const char* theTrackName, int theRenderGroup)  //0x473A40  // 名字照测试版 PDB：aPrifixLength→aPrefixLength
{
	size_t aPrefixLength = strlen(theTrackName);

	for (int i = 0; i < mDefinition->mTrackCount; i++)
	{
		ReanimatorTrack* aTrack = &mDefinition->mTracks[i];  // [1051] 原为 const char* aTrackName = …mName。原版 0x473A75 留着一条算轨道位址的 add eax,ebx

		if (strlen(aTrack->mName) < aPrefixLength)  // 轨道名称长度必须不小于指定前缀长度
		{
			continue;
		}

		if (strnicmp(aTrack->mName, theTrackName, aPrefixLength))
		{
			continue;
		}


		mTrackInstances[i].mRenderGroup = theRenderGroup;
	}
}

void Reanimation::PropogateColorToAttachments()  //0x473AE0
{
	for (int i = 0; i < mDefinition->mTrackCount; i++)
	{
		ReanimatorTrackInstance* aTrackInstance = &mTrackInstances[i];
		AttachmentPropogateColor(aTrackInstance->mAttachmentID, mColorOverride, mEnableExtraAdditiveDraw, mExtraAdditiveColor, mEnableExtraOverlayDraw, mExtraOverlayColor);
	}
}

bool Reanimation::ShouldTriggerTimedEvent(float theEventTime)  //0x473B70
{
	TOD_ASSERT(theEventTime >= 0.0 && theEventTime <= 1.0f);  // 原为 0.0f。测试版 ShouldTriggerTimedEvent 的条件字串是 theEventTime >= 0.0 && theEventTime <= 1.0f
	// 没有动画或倒放或未播放。[1051] 原版是 mLastFrameTime < 0.0f（原为 <=）
	if (mFrameCount == 0)  // [1051] 三个条件是分开的 if（上游合写成一句）：原版的返回块在 0x473B85，紧接在第二个比较之后；测试版的行号表把它们记在 1499、1504、1509 行
		return false;



	if (mLastFrameTime < 0.0f)
	{
		return false;
	}

	if (mAnimRate <= 0.0f)


		return false;


	if (mAnimTime >= mLastFrameTime)  // 一般情况下，可触发的范围为 [mLastFrameTime, mAnimTime]
	{
		if (theEventTime >= mLastFrameTime && theEventTime < mAnimTime)

			return true;
		return false;
	}
	else  // 若动画正好完成一次循环而重新进入下一次循环，则可触发的范围为 [0, mAnimTime] ∪ [mLastFrameTime, 1]
	{

		if (theEventTime >= mLastFrameTime || theEventTime < mAnimTime)

			return true;
		return false;
	}



}

void Reanimation::PlayReanim(const char* theTrackName, ReanimLoopType theLoopType, int theBlendTime, float theAnimRate)  //0x473BF0
{
	if (theBlendTime > 0)  // 当需要补间过渡时，开始混合
	{
		StartBlend(theBlendTime);
	}

	if (theAnimRate != 0.0f)  // 当指定的速率为 0 时，表示不改变原有动画速率
	{
		mAnimRate = theAnimRate;
	}

	mLoopType = theLoopType;
	mLoopCount = 0;
	SetFramesForLayer(theTrackName);
}

ReanimatorTrackInstance* Reanimation::GetTrackInstanceByName(const char* theTrackName)
{
	int aTrackIndex = FindTrackIndex(theTrackName);  // 说明见档尾（Reanimation::GetTrackInstanceByName）
	return &mTrackInstances[aTrackIndex];
}

void Reanimation::ParseAttacherTrack(const ReanimatorTransform& theTransform, AttacherInfo& theAttacherInfo)  //0x473C60
{
	theAttacherInfo.mReanimName = "";
	theAttacherInfo.mTrackName = "";
	theAttacherInfo.mAnimRate = 12.0f;
	theAttacherInfo.mLoopType = ReanimLoopType::REANIM_LOOP;

	if (theTransform.mFrame == -1.0f)  // 如果是空白帧
		return;

	/* 附属轨道名称格式：attacher__REANIMNAME__TRACKNAME[TAG1][TAG2]…… */


	const char* aReanimName = strstr(theTransform.mText, "__");  // 指向动画名称前的双下划线  mText 是 char*（Reanimator.h），这里调用的是 VC8 <string.h> 第 189 行的 C++ 内联重载 char* strstr(char*, const char*)：原版 473CC5 mov edi,[edi+28h] / 473CCE push edi（文本指针放进先前放 &theTransform 的 edi；原为 const char* 时是 mov eax / push eax）。测试版 46EA10 同样是 mov ecx,[ecx+28h] / push ecx

	if (aReanimName == NULL)  // 如果字符串中不含双下划线
		return;



	const char* aTags = strstr(aReanimName + 2, "[");  // 动画名称之后，指向 TAG 前的中括号
	const char* aTrackName = strstr(aReanimName + 2, "__");  // 动画名称之后，指向轨道名称前的双下划线

	if (aTags && aTrackName && (unsigned int)aTags < (unsigned int)aTrackName)  // 如果“[”之后还有双下划线，则字符串非法
		return;



	if (aTrackName)  // 如果有定义轨道名称
	{
		theAttacherInfo.mReanimName.assign(aReanimName + 2, aTrackName - aReanimName - 2);  // 取两处双下划线之间的部分（REANIMNAME）；长度直接写在引数里（原版 473D1E sub eax,ebx），先存进 int 变量时后面 assign 的寄存器分配和测试版不同

		if (aTags)  // 如果有定义标签

			theAttacherInfo.mTrackName.assign(aTrackName + 2, aTags - aTrackName - 2);  // 取到 TAG 的中括号之前
		else


			theAttacherInfo.mTrackName.assign(aTrackName + 2);  // 取到字符串结尾
	}



	else if (aTags)  // 如果未定义轨道名称但定义了标签
	{
		theAttacherInfo.mReanimName.assign(aReanimName + 2, aTags - aReanimName - 2);  // 取双下划线至中括号之间的部分
	}
	else  // 如果只定义了轨道名称
	{
		theAttacherInfo.mReanimName.assign(aReanimName + 2);  // 从双下划线之后取到字符串结尾
	}


	while (aTags)  // 读取每个 TAG
	{
		const char* aTagEnds = strstr(aTags + 1, "]");

		if (aTagEnds == NULL)  // 如果没有右中括号
			break;


		
		std::string aCode(aTags + 1, aTagEnds - aTags - 1);  // 取中括号内的文本

		if (sscanf(aCode.c_str(), "%f", &theAttacherInfo.mAnimRate) != 1)  // 尝试将文本作为浮点数扫描，如果扫描成功则将结果作为动画速率
		{


			if (aCode.compare("hold") == 0)
			{
				theAttacherInfo.mLoopType = ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD;
			}
			else if (aCode.compare("once") == 0)

				theAttacherInfo.mLoopType = ReanimLoopType::REANIM_PLAY_ONCE;
		}

		aTags = strstr(aTagEnds + 1, "[");  // 继续寻找下一个 TAG 的左中括号
	}
}

void Reanimation::AttacherSynchWalkSpeed(int theTrackIndex, Reanimation* theAttachReanim, const AttacherInfo& theAttacherInfo)  //0x473EB0
{
	ReanimatorTrack* aTrack = &mDefinition->mTracks[theTrackIndex];
	ReanimatorFrameTime aFrameTime;

	GetFrameTime(&aFrameTime);
	int aPlaceHolderFrameStart = aFrameTime.mAnimFrameBeforeInt;

	while (aPlaceHolderFrameStart > mFrameStart)
	{
		if (aTrack->mTransforms[aPlaceHolderFrameStart - 1].mText != aTrack->mTransforms[aPlaceHolderFrameStart].mText)
		{
			break;
		}
		aPlaceHolderFrameStart--;  // 取当前所在区间的第一帧
	}
	int aPlaceHolderFrameEnd = aFrameTime.mAnimFrameBeforeInt;

	while (aPlaceHolderFrameEnd < mFrameStart + mFrameCount - 1)
	{
		if (aTrack->mTransforms[aPlaceHolderFrameEnd + 1].mText != aTrack->mTransforms[aPlaceHolderFrameEnd].mText)
		{
			break;
		}
		aPlaceHolderFrameEnd++;  // 取当前所在区间的最后一帧
	}
	int aPlaceHolderFrameCount = aPlaceHolderFrameEnd - aPlaceHolderFrameStart;
	ReanimatorTransform& aPlaceHolderStartTrans = aTrack->mTransforms[aPlaceHolderFrameStart];
	ReanimatorTransform& aPlaceHolderEndTrans = aTrack->mTransforms[aPlaceHolderFrameStart + aPlaceHolderFrameCount - 1];  // [1051] 原为 mTransforms[aPlaceHolderFrameEnd]；原版 473F3F～473F6D 写成 start + count - 1（= end - 1）



	if (FloatApproxEqual(mAnimRate, 0.0f))  // 如果动画自身的速率为 0
	{
		theAttachReanim->mAnimRate = 0.0f;  // 附属动画的速率也为 0
		return;
	}

	float aPlaceHolderDistance = -(aPlaceHolderEndTrans.mTransX - aPlaceHolderStartTrans.mTransX);  // 占位轨道在当前区间内的位移
	float aPlaceHolderSeconds = aPlaceHolderFrameCount / mAnimRate;  // 占位轨道在当前区间内的时长

	if (FloatApproxEqual(aPlaceHolderSeconds, 0.0f))  // 如果当前所在区间不存在任何帧
	{
		theAttachReanim->mAnimRate = 0.0f;  // 附属动画的速率为 0
		return;
	}

	int aGroundTrackIndex = theAttachReanim->FindTrackIndex("_ground");
	ReanimatorTrack* aGroundTrack = &theAttachReanim->mDefinition->mTracks[aGroundTrackIndex];
	ReanimatorTransform& aTransformGuyStart = aGroundTrack->mTransforms[theAttachReanim->mFrameStart];
	ReanimatorTransform& aTransformGuyEnd = aGroundTrack->mTransforms[theAttachReanim->mFrameStart + theAttachReanim->mFrameCount - 1];

	float aGuyDistance = aTransformGuyEnd.mTransX - aTransformGuyStart.mTransX;  // 实际动画在完整动作周期内的位移

	if (aGuyDistance < 1e-6f || aPlaceHolderDistance < 1e-6f)  // 如果占位位移为 0 或实际动画周期位移为 0，则附属动画无法移动  [1051] 原为 FLT_EPSILON，原版用的同样是 1e-6
	{
		theAttachReanim->mAnimRate = 0.0f;  // 附属动画的速率为 0
		return;
	}

	float aLoops = aPlaceHolderDistance / aGuyDistance;  // 以附属动画目标位移（占位位移）除以其周期位移，得到附属动画需要循环的周期数

	ReanimatorTransform aTransformGuyCurrent;
	theAttachReanim->GetCurrentTransform(aGroundTrackIndex, &aTransformGuyCurrent);
	float aGuyCurrentDistance = aTransformGuyCurrent.mTransX - aTransformGuyStart.mTransX;  // 附属动画在其周期内当前已经过的位移
	float aGuyExpectedDistance = aGuyDistance * theAttachReanim->mAnimTime;  // 以匀速运动的占位轨道计算的、附属动画当前的理论位移

	ReanimatorTrackInstance* aTrackInstance = &mTrackInstances[theTrackIndex];
	AttachEffect* aAttachEffect = FindFirstAttachment(aTrackInstance->mAttachmentID);

	if (aAttachEffect != NULL)
	{
		aAttachEffect->mOffset.m02 = aGuyExpectedDistance - aGuyCurrentDistance;  // 调整附属效果的横向变换以使附属动画的位移保持与占位动画一致
	}

	theAttachReanim->mAnimRate = aLoops * theAttachReanim->mFrameCount / aPlaceHolderSeconds;  // 速率 = 需要播放的帧数 ÷ 可以播放的时长
}

void Reanimation::UpdateAttacherTrack(int theTrackIndex)  //0x4740B0
{
	ReanimatorTrackInstance* aTrackInstance = &mTrackInstances[theTrackIndex];

	ReanimatorTransform aTransform;
	GetCurrentTransform(theTrackIndex, &aTransform);

	AttacherInfo aAttacherInfo;
	ParseAttacherTrack(aTransform, aAttacherInfo);


	ReanimationType aReanimationType = ReanimationType::REANIM_NONE;
	if (aAttacherInfo.mReanimName.size() != 0)  // 如果附属轨道设定了当前的附属动画名称
	{
		std::string aReanimFileName = StrFormat("reanim\\%s.reanim", aAttacherInfo.mReanimName.c_str());

		for (int i = 0; i < gReanimationParamArraySize; i++)  // 在动画参数数组中寻找动画文件名对应的动画类型
		{
			ReanimationParams* aParams = &gReanimationParamArray[i];

			if (stricmp(aReanimFileName.c_str(), aParams->mReanimFileName) == 0)
			{
				aReanimationType = aParams->mReanimationType;
				break;
			}
		}
	}

	if (aReanimationType == ReanimationType::REANIM_NONE)  // 如果没有设定当前附属动画名称，或未找到相应的动画
	{
		AttachmentDie(aTrackInstance->mAttachmentID);  // 清除附件
		return;
	}

	Reanimation* aAttachReanim = FindReanimAttachment(aTrackInstance->mAttachmentID);

	if (aAttachReanim == NULL || aAttachReanim->mReanimationType != aReanimationType)  // 如果原先没有附属动画，或原附属动画不是上述设定的动画
	{
		AttachmentDie(aTrackInstance->mAttachmentID);  // 清除原有附件

		aAttachReanim = gEffectSystem->mReanimationHolder->AllocReanimation(0.0f, 0.0f, 0, aReanimationType);  // 重新创建一个指定的动画
		aAttachReanim->mLoopType = aAttacherInfo.mLoopType;
		aAttachReanim->mAnimRate = aAttacherInfo.mAnimRate;
		AttachReanim(aTrackInstance->mAttachmentID, aAttachReanim, 0.0f, 0.0f);
		mFrameBasePose = NO_BASE_POSE;  // 设定附属动画后，自身不再存在基准帧
	}

	if (aAttacherInfo.mTrackName.size() != 0)  // 如果定义了附属动画的动作轨道
	{
		int aAnimFrameStart, aAnimFrameCount;

		aAttachReanim->GetFramesForLayer(aAttacherInfo.mTrackName.c_str(), aAnimFrameStart, aAnimFrameCount);


		if (aAttachReanim->mFrameStart != aAnimFrameStart || aAttachReanim->mFrameCount != aAnimFrameCount)  // if (!aAttachReanim->IsAnimPlaying(……))
		{
			aAttachReanim->StartBlend(20);
			aAttachReanim->SetFramesForLayer(aAttacherInfo.mTrackName.c_str());  // 播放指定轨道上的动作
		}



		if (aAttacherInfo.mAnimRate == 12.0f && aAttacherInfo.mTrackName.compare("anim_walk") == 0 && aAttachReanim->TrackExists("_ground"))  // [1051] 原为 aAttachReanim->mAnimRate == 12.0f
		{
			AttacherSynchWalkSpeed(theTrackIndex, aAttachReanim, aAttacherInfo);
		}
		else
		{
			aAttachReanim->mAnimRate = aAttacherInfo.mAnimRate;
		}

		aAttachReanim->mLoopType = aAttacherInfo.mLoopType;
	}

	Color aColor = ColorsMultiply(mColorOverride, aTrackInstance->mTrackColor);
	aColor.mAlpha = ClampInt(FloatRoundToInt(aTransform.mAlpha * aColor.mAlpha), 0, 255);

	AttachmentPropogateColor(aTrackInstance->mAttachmentID, aColor, mEnableExtraAdditiveDraw, mExtraAdditiveColor, mEnableExtraOverlayDraw, mExtraOverlayColor);
}

bool Reanimation::IsAnimPlaying(const char* theTrackName)  //0x4745B0
{
	int aFrameStart, aFrameCount;

	GetFramesForLayer(theTrackName, aFrameStart, aFrameCount);

	if (mFrameStart == aFrameStart && mFrameCount == aFrameCount)
	{
		return true;
	}


	return false;

}

void Reanimation::SetBasePoseFromAnim(const char* theTrackName)
{
	int aFrameStart, aFrameCount;

	GetFramesForLayer(theTrackName, aFrameStart, aFrameCount);
	mFrameBasePose = aFrameStart;  // 将当前轨道动画的起始帧作为变换基准帧
}

//0x4745F0
Reanimation* Reanimation::FindSubReanim(ReanimationType theReanimType)
{
	if (mReanimationType == theReanimType)
		return this;

	for (int i = 0; i < mDefinition->mTrackCount; i++)
	{
		Reanimation* aReanimation = FindReanimAttachment(mTrackInstances[i].mAttachmentID);
		if (aReanimation != NULL)
		{
			Reanimation* aSubReanim = aReanimation->FindSubReanim(theReanimType);
			if (aSubReanim != NULL)
				return aSubReanim;
		}
	}

	return NULL;
}

// ======== 档尾的说明 ========
// 正文的行大多照测试版的行号表排，有些地方没有空行可放说明：那些说明写在这里，按函数分段，
// 正文原处的行尾有记号。
//
// ---- gReanimatorTransformDefFields ----
// 以下 6 个动画定义表上游写在 Definition.cpp；测试版 map 在 Reanimator.obj（6A9068～6A91A0），1051 在 69F07C～69F1BF（Reanimator 的资料范围）。次序照测试版（1051 的 gReanimatorTransformDefMap 69F07C 在栏位表 69F088 之前，但把它定义在前时编出来的位置不变，所以不作为定义次序的证据）
//
// ---- Reanimation::GetFrameTime ----
// [1051] 原为 floor(aAnimPosition)（<math.h> 的 C++ 多载 float floor(float)，它再转给 floorf）。两种写法这个函数的指令相同
//        （472DD8 call 46A6B0，46A6B0 就是 CRT 的内联函数 floorf：fld [ebp+8] / fstp qword ptr [esp] / call _floor），差别在调用端：
//        直接调用 floorf（函数体里有 double）的函数带“需要 8 字节对齐”的标记，经过 floor(float) 那一层就不带（sinf / sin(float) 是同一条规则的反面）。
//        带标记而全部调用端都已对齐时，函数不放 and esp,-8，改由调用它的整条链把堆叠垫成它要的奇偶（开头多一条 push ecx、或 sub esp 多 4；小型 LTCG 实验），
//        链上的函数也不再把 push 延到第一个条件跳转之后。原版的 Reanimation::StartBlend（473324 push edi 在 jle 之前）、
//        Plant::PlayBodyReanim / PlayIdleAnim / SpikeweedAttack / CobCannonFire 与 GridItem::ClosePortal（开头 push ecx）、Zombie::PlayZombieReanim（528B13 push esi 在 je 之前）、
//        Zombie::BossHeadSpit（535440 sub esp,8）都是这样；Zombie::BobsledCrash（527F20）原版自己带 and esp,-8。
//        结果相同（floor(float) 的函数体就是 return floorf(x)）。
//
// ---- Reanimation::Draw ----
// [1051] 上游这个定义排在 DrawRenderGroup 之后；测试版 0.9.9.1029 的行号表是 Reanimation::Draw 941～943、DrawRenderGroup 946～975。
//        小型 LTCG 实验里，转调函数定义在“需要 8 字节对齐”的函数之后时，它自己也被标成需要对齐，内联它的函数全都带 and esp,-8
//        （连只有一句的 ReanimationWidget::Draw 也是），DrawRenderGroup 反而把对齐交给调用端；定义在之前或在另一个编译单元时不会。
//        原版是 DrawRenderGroup 自己对齐（472E40 push ebp / mov ebp,esp / and esp,-8），
//        ReanimationWidget::Draw（457B80）等只调用一次的函数没有序言。但整个建置里把这两个定义对调时，上面这几个函数的机器码都不变（对照建置），所以次序只依测试版的行号表。
//
//
// ---- Reanimation::SetShakeOverride ----
// 原为 GetTrackInstanceByName(theTrackName)->mShakeOverride = theShakeAmount;。测试版 46C500 的行号：1206 call FindTrackIndex、
//        1209 存入（没有 GetTrackInstanceByName 内联进来的 1554／1555 行）＝下标先存区域变数
// [1051] 写成具名的指针：直接写 mTrackInstances[aTrackIndex].mShakeOverride、或照上游写成一句时，CutScene::UpdateZombiesWon 内联的两处
//        编成 mov eax,[ebx+58h] … fstp [edx+eax+34h]（对照建置）；原版 43C663 lea eax,[eax+2*eax] / shl eax,5 / add eax,[ebx+58h] / fstp [eax+34h]
//        （43C6A2 相同）先把指针整个算出来，再加成员的位移。Plant::UpdateDoomShroom 的三处（460E57…）几种写法编出来相同。
//        单独编译这个函数时也看不出差别；测试版第 1207、1208 行写了什么不能确定。
//
// ---- Reanimation::SetTruncateDisappearingFrames ----
// 原为 GetTrackInstanceByName(theTrackName)->mTruncateDisappearingFrames = …; 一句（else 没有大括号）。测试版 46C580 的行号：
//        1240 call FindTrackIndex、1243 存入、1245 }＝else 有大括号、下标先存区域变数（同 SetShakeOverride）
// [1051] 1240 与 1243 之间同样隔两行，照 SetShakeOverride 写成具名的轨道指针加一个空行（机器码相同）
//
// ---- Reanimation::GetTrackVelocity ----
//        4738D0 sub esp,14h 最低的那一格推测是为了对齐垫的。GetFrameTime 里的 floorf 换成 floor(float) 时这个函数的机器码不变（对照建置），
//        所以和上面“Reanimation::GetFrameTime”说的不是同一件事。
//
//
// ---- Reanimation::ShowOnlyTrack ----
// 轨道名与指定名称相同时，设置轨道渲染分组为正常显示，否则设置轨道渲染分组为隐藏
// [1051] 原为 mTrackInstances[i].mRenderGroup = stricmp(mDefinition->mTracks[i].mName, …) …。原版 47399F mov esi,[ecx+58h] / 4739AA add esi,ebx：
//        调用 stricmp 之前先算出轨道实例的位址；4739A2 add eax,edi 是轨道的位址
//
// ---- Reanimation::GetTrackInstanceByName ----
// [1051] 原为 return &mTrackInstances[FindTrackIndex(theTrackName)];。这个函数在原版没有独立的函数体，证据在内联它的地方：
//        原版先把下标乘好、再读 mTrackInstances，栏位的地址用一条三项的 lea（或 [基底+下标+位移] 的寻址）算出来——
//        Zombie::BalloonPropellerHatSpin 532534 call FindTrackIndex / 532539 lea edx,[eax+2*eax] / mov eax,[ebx+58h] / shl edx,5 / 532542 lea eax,[edx+eax+40h]；
//        Reanimation::SetTruncateDisappearingFrames 4734ED mov byte ptr [edx+eax+5Dh],0。下标直接写在方括号里时，前一处编出来是 lea / shl / add eax,[ebx+58h] / add eax,40h（对照建置）。
//        下标先存进局部变量才一样（测试版的行号表也是两句：1554、1555）。结果相同。
