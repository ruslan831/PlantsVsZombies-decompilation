#include "Precompile.h"   
#include "Trail.h"
#include "Attachment.h"
#include "Reanimator.h"
#include "TodParticle.h"
#include "EffectSystem.h"

// 成段的空行和行尾的说明是为了让语句落在测试版行号表的行上（例外：AttachmentHolder::DisposeHolder）：TOD_ASSERT 把 __LINE__ 推进 TodAssertFailed 的参数，行号是测试版机器码的一部分。增删行数不影响 1051。





Attachment::Attachment()
{
	mNumEffects = 0;
	mDead = false;
}

Attachment::~Attachment()
{
	AttachmentDie();
}

void Attachment::Update()  //0x404490
{
	TOD_ASSERT(gEffectSystem);

	for (int i = 0; i < mNumEffects; i++)
	{
		AttachEffect* aAttachEffect = &mEffectArray[i];
		bool isEmpty = true;

		switch (aAttachEffect->mEffectType)
		{
		case EffectType::EFFECT_PARTICLE:
		{

			TodParticleSystem* aParticleSystem = gEffectSystem->mParticleHolder->mParticleSystems.DataArrayTryToGet(aAttachEffect->mEffectID);
			if (aParticleSystem && !aParticleSystem->mDead)
			{
				aParticleSystem->Update();
				isEmpty = false;
			}
			break;
		}

		case EffectType::EFFECT_TRAIL:
		{
			TrailHolder* aTrailHolder = gEffectSystem->mTrailHolder;  // 说明见档尾（Attachment::Update）
			Trail* aTrail = aTrailHolder->mTrails.DataArrayTryToGet(aAttachEffect->mEffectID);
			if (aTrail && !aTrail->mDead)
			{
				aTrail->Update();
				isEmpty = false;
			}
			break;
		}

		case EffectType::EFFECT_REANIM:
		{
			ReanimationHolder* aReanimationHolder = gEffectSystem->mReanimationHolder;
			Reanimation* aReanimation = aReanimationHolder->mReanimations.DataArrayTryToGet(aAttachEffect->mEffectID);
			if (aReanimation && !aReanimation->mDead)
			{
				aReanimation->Update();
				isEmpty = false;
			}
			break;
		}


		case EffectType::EFFECT_ATTACHMENT:
		{
			Attachment* aAttachment = gEffectSystem->mAttachmentHolder->mAttachments.DataArrayTryToGet(aAttachEffect->mEffectID);
			if (aAttachment)
			{
				aAttachment->Update();
				isEmpty = false;
			}
			break;
		}

		default:
			TOD_ASSERT();
			break;
		}
		if (isEmpty)
		{
			int aNumEffectsRemaining = mNumEffects - i - 1;
			if (aNumEffectsRemaining > 0)
			{
				memmove(aAttachEffect, aAttachEffect + 1, aNumEffectsRemaining * sizeof(AttachEffect));
				--i;
			}
			mNumEffects--;
		}
	}

	if (mNumEffects == 0)
	{
		mDead = true;
	}
}

void Attachment::SetPosition(const SexyVector2& thePosition)  //0x404610
{
	TOD_ASSERT(gEffectSystem);

	for (int i = 0; i < mNumEffects; i++)
	{
		AttachEffect* aAttachEffect = &mEffectArray[i];

		SexyVector2 aNewPos = aAttachEffect->mOffset * thePosition;

		switch (aAttachEffect->mEffectType)
		{
		case EffectType::EFFECT_PARTICLE:
		{
			TodParticleHolder* aParticleHolder = gEffectSystem->mParticleHolder;
			TodParticleSystem* aParticleSystem = aParticleHolder->mParticleSystems.DataArrayTryToGet(aAttachEffect->mEffectID);
			if (aParticleSystem)
			{
				aParticleSystem->SystemMove(aNewPos.x, aNewPos.y);
			}
			break;
		}


		case EffectType::EFFECT_TRAIL:
		{
			Trail* aTrail = gEffectSystem->mTrailHolder->mTrails.DataArrayTryToGet(aAttachEffect->mEffectID);
			if (aTrail)
			{
				aTrail->AddPoint(aNewPos.x, aNewPos.y);
			}

			break;
		}


		case EffectType::EFFECT_REANIM:
		{
			Reanimation* aReanimation = gEffectSystem->mReanimationHolder->mReanimations.DataArrayTryToGet(aAttachEffect->mEffectID);
			if (aReanimation)
			{
				aReanimation->SetPosition(aNewPos.x, aNewPos.y);
			}
			break;
		}

		case EffectType::EFFECT_ATTACHMENT:
		{
			AttachmentHolder* aAttachmentHolder = gEffectSystem->mAttachmentHolder;
			Attachment* aAttachment = aAttachmentHolder->mAttachments.DataArrayTryToGet(aAttachEffect->mEffectID);
			if (aAttachment)
			{
				aAttachment->SetPosition(aNewPos);
			}
			break;
		}
		}
	}



}

void Attachment::OverrideColor(const Color& theColor)  //0x404780
{
	TOD_ASSERT(gEffectSystem);

	for (int i = 0; i < mNumEffects; i++)
	{
		AttachEffect* aAttachEffect = &mEffectArray[i];

		switch (aAttachEffect->mEffectType)
		{
		case EffectType::EFFECT_PARTICLE:
		{

			TodParticleSystem* aParticleSystem = gEffectSystem->mParticleHolder->mParticleSystems.DataArrayTryToGet(aAttachEffect->mEffectID);
			if (aParticleSystem)
			{
				aParticleSystem->OverrideColor("", theColor);
			}
			break;
		}




		case EffectType::EFFECT_REANIM:
		{
			ReanimationHolder* aReanimationHolder = gEffectSystem->mReanimationHolder;
			Reanimation* aReanimation = aReanimationHolder->mReanimations.DataArrayTryToGet(aAttachEffect->mEffectID);
			if (aReanimation)
			{
				aReanimation->mColorOverride = theColor;
			}
			break;
		}


		case EffectType::EFFECT_ATTACHMENT:
		{
			Attachment* aAttachment = gEffectSystem->mAttachmentHolder->mAttachments.DataArrayTryToGet(aAttachEffect->mEffectID);
			if (aAttachment)
			{
				aAttachment->OverrideColor(theColor);
			}
			break;
		}
		}
	}



}

void Attachment::PropogateColor(const Color& theColor, bool theEnableAdditiveColor, const Color& theAdditiveColor, bool theEnableOverlayColor, const Color& theOverlayColor)  //0x404890
{
	TOD_ASSERT(gEffectSystem);

	for (int i = 0; i < mNumEffects; i++)
	{
		AttachEffect* aAttachEffect = &mEffectArray[i];

		if (aAttachEffect->mDontPropogateColor)
		{
			continue;
		}

		switch (aAttachEffect->mEffectType)
		{
		case EffectType::EFFECT_PARTICLE:
		{
			TodParticleHolder* aParticleHolder = gEffectSystem->mParticleHolder;  // 说明见档尾（Attachment::PropogateColor）
			TodParticleSystem* aParticleSystem = aParticleHolder->mParticleSystems.DataArrayTryToGet(aAttachEffect->mEffectID);
			if (aParticleSystem)
			{
				aParticleSystem->OverrideColor(NULL, theColor);
				aParticleSystem->OverrideExtraAdditiveDraw(NULL, theEnableAdditiveColor);
			}
			break;
		}





		case EffectType::EFFECT_REANIM:
		{
			Reanimation* aReanimation = gEffectSystem->mReanimationHolder->mReanimations.DataArrayTryToGet(aAttachEffect->mEffectID);
			if (aReanimation)
			{
				aReanimation->mColorOverride = theColor;
				aReanimation->mExtraAdditiveColor = theAdditiveColor;
				aReanimation->mEnableExtraAdditiveDraw = theEnableAdditiveColor;
				aReanimation->mExtraOverlayColor = theOverlayColor;
				aReanimation->mEnableExtraOverlayDraw = theEnableOverlayColor;
				aReanimation->PropogateColorToAttachments();
			}
			break;
		}

		case EffectType::EFFECT_ATTACHMENT:
		{
			AttachmentHolder* aAttachmentHolder = gEffectSystem->mAttachmentHolder;
			Attachment* aAttachment = aAttachmentHolder->mAttachments.DataArrayTryToGet(aAttachEffect->mEffectID);
			if (aAttachment)
			{
				aAttachment->PropogateColor(theColor, theEnableAdditiveColor, theAdditiveColor, theEnableOverlayColor, theOverlayColor);
			}
			break;
		}
		}
	}



}

void Attachment::OverrideScale(float theScale)  //0x404A40
{
	TOD_ASSERT(gEffectSystem);

	for (int i = 0; i < mNumEffects; i++)
	{
		AttachEffect* aAttachEffect = &mEffectArray[i];

		switch (aAttachEffect->mEffectType)
		{
		case EffectType::EFFECT_PARTICLE:
		{

			TodParticleSystem* aParticleSystem = gEffectSystem->mParticleHolder->mParticleSystems.DataArrayTryToGet(aAttachEffect->mEffectID);
			if (aParticleSystem)
			{
				aParticleSystem->OverrideScale(NULL, theScale);
			}
			break;
		}





		case EffectType::EFFECT_REANIM:
		{
			Reanimation* aReanimation = gEffectSystem->mReanimationHolder->mReanimations.DataArrayTryToGet(aAttachEffect->mEffectID);
			if (aReanimation)
			{
				aReanimation->OverrideScale(theScale, theScale);
			}
			break;
		}


		case EffectType::EFFECT_ATTACHMENT:
		{
			Attachment* aAttachment = gEffectSystem->mAttachmentHolder->mAttachments.DataArrayTryToGet(aAttachEffect->mEffectID);
			if (aAttachment)
			{
				aAttachment->OverrideScale(theScale);
			}
			break;
		}
		}
	}



}

void Attachment::CrossFade(const char* theCrossFadeName)  //0x404B20
{
	TOD_ASSERT(gEffectSystem);

	for (int i = 0; i < mNumEffects; i++)
	{
		AttachEffect* aAttachEffect = &mEffectArray[i];

		if (aAttachEffect->mEffectType == EffectType::EFFECT_PARTICLE)
		{



			TodParticleSystem* aParticleSystem = gEffectSystem->mParticleHolder->mParticleSystems.DataArrayTryToGet(aAttachEffect->mEffectID);
			if (aParticleSystem)
			{
				aParticleSystem->CrossFade(theCrossFadeName);
			}
		}
	}



}

void Attachment::SetMatrix(const SexyTransform2D& theMatrix)  //0x404B80
{
	TOD_ASSERT(gEffectSystem);

	for (int i = 0; i < mNumEffects; i++)
	{
		AttachEffect* aAttachEffect = &mEffectArray[i];

		SexyTransform2D aPosition = theMatrix * aAttachEffect->mOffset;

		switch (aAttachEffect->mEffectType)
		{
		case EffectType::EFFECT_PARTICLE:
		{
			TodParticleHolder* aParticleHolder = gEffectSystem->mParticleHolder;
			TodParticleSystem* aParticleSystem = aParticleHolder->mParticleSystems.DataArrayTryToGet(aAttachEffect->mEffectID);
			if (aParticleSystem)
			{

				aParticleSystem->SystemMove(aPosition.m02, aPosition.m12);
			}
			break;
		}


		case EffectType::EFFECT_TRAIL:
		{
			Trail* aTrail = gEffectSystem->mTrailHolder->mTrails.DataArrayTryToGet(aAttachEffect->mEffectID);
			if (aTrail)
			{

				aTrail->mTrailCenter = SexyVector2(aPosition.m02, aPosition.m12);
			}
			break;
		}


		case EffectType::EFFECT_REANIM:
		{
			Reanimation* aReanimation = gEffectSystem->mReanimationHolder->mReanimations.DataArrayTryToGet(aAttachEffect->mEffectID);
			if (aReanimation)
			{
				aReanimation->mOverlayMatrix = aPosition;
			}
			break;
		}


		case EffectType::EFFECT_ATTACHMENT:
		{
			Attachment* aAttachment = gEffectSystem->mAttachmentHolder->mAttachments.DataArrayTryToGet(aAttachEffect->mEffectID);
			if (aAttachment)
			{
				aAttachment->SetMatrix(aPosition);
			}
			break;
		}
		}
	}



}

void Attachment::Draw(Graphics* g, bool theParentHidden)  //0x404D10
{
	TOD_ASSERT(gEffectSystem);

	DataArray<TodParticleSystem>& aParticleSystems = gEffectSystem->mParticleHolder->mParticleSystems;
	DataArray<Trail>& aTrails = gEffectSystem->mTrailHolder->mTrails;
	DataArray<Reanimation>& aReanimations = gEffectSystem->mReanimationHolder->mReanimations;
	DataArray<Attachment>& aAttachments = gEffectSystem->mAttachmentHolder->mAttachments;

	for (int i = 0; i < mNumEffects; i++)
	{
		AttachEffect* aAttachEffect = &mEffectArray[i];

		if (theParentHidden && aAttachEffect->mDontDrawIfParentHidden)
		{
			continue;
		}

		switch (aAttachEffect->mEffectType)
		{
		case EffectType::EFFECT_PARTICLE:
		{
			TodParticleSystem* aParticleSystem = aParticleSystems.DataArrayTryToGet(aAttachEffect->mEffectID);
			if (aParticleSystem)
			{
				aParticleSystem->Draw(g);
			}
			break;
		}

		case EffectType::EFFECT_TRAIL:
		{
			Trail* aTrail = aTrails.DataArrayTryToGet(aAttachEffect->mEffectID);
			if (aTrail)
			{
				aTrail->Draw(g);
			}
			break;
		}

		case EffectType::EFFECT_REANIM:
		{
			Reanimation* aReanimation = aReanimations.DataArrayTryToGet(aAttachEffect->mEffectID);
			if (aReanimation)
			{
				aReanimation->Draw(g);
			}
			break;
		}

		case EffectType::EFFECT_ATTACHMENT:
		{
			Attachment* aAttachment = aAttachments.DataArrayTryToGet(aAttachEffect->mEffectID);
			if (aAttachment)
			{
				aAttachment->Draw(g, theParentHidden);
			}
			break;
		}
		}
	}



}

void Attachment::Detach()  //0x404E80
{
	TOD_ASSERT(gEffectSystem);

	DataArray<TodParticleSystem>& aParticleSystems = gEffectSystem->mParticleHolder->mParticleSystems;
	DataArray<Trail>& aTrails = gEffectSystem->mTrailHolder->mTrails;
	DataArray<Reanimation>& aReanimations = gEffectSystem->mReanimationHolder->mReanimations;
	DataArray<Attachment>& aAttachments = gEffectSystem->mAttachmentHolder->mAttachments;

	for (int i = 0; i < mNumEffects; i++)
	{
		AttachEffect* aAttachEffect = &mEffectArray[i];

		switch (aAttachEffect->mEffectType)
		{
		case EffectType::EFFECT_PARTICLE:
		{
			TodParticleSystem* aParticleSystem = aParticleSystems.DataArrayTryToGet(aAttachEffect->mEffectID);
			if (aParticleSystem)
			{
				TOD_ASSERT(aParticleSystem->mIsAttachment);
				aParticleSystem->mIsAttachment = false;
			}
			break;
		}

		case EffectType::EFFECT_TRAIL:
		{
			Trail* aTrail = aTrails.DataArrayTryToGet(aAttachEffect->mEffectID);
			if (aTrail)
			{
				TOD_ASSERT(aTrail->mIsAttachment);
				aTrail->mIsAttachment = false;
			}
			break;
		}

		case EffectType::EFFECT_REANIM:
		{
			Reanimation* aReanimation = aReanimations.DataArrayTryToGet(aAttachEffect->mEffectID);
			if (aReanimation)
			{
				TOD_ASSERT(aReanimation->mIsAttachment);
				aReanimation->mIsAttachment = false;
			}
			break;
		}

		case EffectType::EFFECT_ATTACHMENT:
		{
			Attachment* aAttachment = aAttachments.DataArrayTryToGet(aAttachEffect->mEffectID);
			if (aAttachment)
			{
				aAttachment->Detach();
			}
			break;
		}
		}




		aAttachEffect->mEffectID = 0U;
	}

	mNumEffects = 0;
	mDead = true;
}

void Attachment::AttachmentDie()  //0x404FC0
{
	TOD_ASSERT(gEffectSystem);

	DataArray<TodParticleSystem>& aParticleSystems = gEffectSystem->mParticleHolder->mParticleSystems;
	DataArray<Trail>& aTrails = gEffectSystem->mTrailHolder->mTrails;
	DataArray<Reanimation>& aReanimations = gEffectSystem->mReanimationHolder->mReanimations;
	DataArray<Attachment>& aAttachments = gEffectSystem->mAttachmentHolder->mAttachments;

	for (int i = 0; i < mNumEffects; i++)
	{
		AttachEffect* aAttachEffect = &mEffectArray[i];

		switch (aAttachEffect->mEffectType)
		{
		case EffectType::EFFECT_PARTICLE:
		{
			TodParticleSystem* aParticleSystem = aParticleSystems.DataArrayTryToGet(aAttachEffect->mEffectID);
			if (aParticleSystem)
			{
				aParticleSystem->ParticleSystemDie();
			}
			break;
		}

		case EffectType::EFFECT_TRAIL:
		{
			Trail* aTrail = aTrails.DataArrayTryToGet(aAttachEffect->mEffectID);
			if (aTrail)
			{
				aTrail->mDead = true;
			}
			break;
		}

		case EffectType::EFFECT_REANIM:
		{
			Reanimation* aReanimation = aReanimations.DataArrayTryToGet(aAttachEffect->mEffectID);
			if (aReanimation)
			{
				aReanimation->ReanimationDie();
			}
			break;
		}

		case EffectType::EFFECT_ATTACHMENT:
		{
			Attachment* aAttachment = aAttachments.DataArrayTryToGet(aAttachEffect->mEffectID);
			if (aAttachment)
			{
				aAttachment->AttachmentDie();
			}
			break;
		}
		}




		aAttachEffect->mEffectID = 0U;
	}

	mNumEffects = 0;
	mDead = true;
}

AttachmentHolder::AttachmentHolder()
{
}  //InitializeHolder();

AttachmentHolder::~AttachmentHolder()  //0x405120
{
	DisposeHolder();
}

void AttachmentHolder::InitializeHolder()
{
	mAttachments.DataArrayInitialize(1024U, "attachments");
}

void AttachmentHolder::DisposeHolder()
{
	mAttachments.DataArrayDispose();



}

Attachment* AttachmentHolder::AllocAttachment()
{
	return mAttachments.DataArrayAlloc();
}

//0x4051B0
void AttachmentUpdateAndSetMatrix(AttachmentID& theAttachmentID, const SexyTransform2D& theMatrix)
{
	if (theAttachmentID == AttachmentID::ATTACHMENTID_NULL)
		return;



	TOD_ASSERT(gEffectSystem);

	AttachmentHolder* aHolder = gEffectSystem->mAttachmentHolder;
	Attachment* aAttachment = aHolder->mAttachments.DataArrayTryToGet((unsigned int)theAttachmentID);
	if (aAttachment)
	{

		aAttachment->Update();
		aAttachment->SetMatrix(theMatrix);
	}
	else
	{
		theAttachmentID = AttachmentID::ATTACHMENTID_NULL;
	}
}

void AttachmentUpdateAndMove(AttachmentID& theAttachmentID, float theX, float theY)  //0x405200
{
	if (theAttachmentID == AttachmentID::ATTACHMENTID_NULL)
		return;



	TOD_ASSERT(gEffectSystem);

	AttachmentHolder* aHolder = gEffectSystem->mAttachmentHolder;
	Attachment* aAttachment = aHolder->mAttachments.DataArrayTryToGet((unsigned int)theAttachmentID);
	if (aAttachment)
	{

		aAttachment->Update();
		aAttachment->SetPosition(SexyVector2(theX, theY));
	}
	else
	{
		theAttachmentID = AttachmentID::ATTACHMENTID_NULL;
	}
}

void AttachmentOverrideColor(AttachmentID theAttachmentID, const Color& theColor)  // 原为 AttachmentID&；测试版 4053B0 传值
{
	if (theAttachmentID == AttachmentID::ATTACHMENTID_NULL)
		return;



	TOD_ASSERT(gEffectSystem);

	AttachmentHolder* aHolder = gEffectSystem->mAttachmentHolder;
	Attachment* aAttachment = aHolder->mAttachments.DataArrayTryToGet((unsigned int)theAttachmentID);
	if (aAttachment)
	{

		aAttachment->OverrideColor(theColor);
	}
}

void AttachmentPropogateColor(AttachmentID theAttachmentID, const Color& theColor, bool theEnableAdditiveColor, const Color& theAdditiveColor, bool theEnableOverlayColor, const Color& theOverlayColor)
{
	if (theAttachmentID == AttachmentID::ATTACHMENTID_NULL)  // [1051] 第一个参数原为 AttachmentID&（这个函数不写它）。原版没有独立的函数体，内联在 Reanimation::PropogateColorToAttachments 时 473B04 mov edx,[eax+edi+40h] 直接读出 ID；写成引用时，编出来先 lea eax,[eax+edi+40h] 再 mov edx,[eax]
		return;



	TOD_ASSERT(gEffectSystem);

	AttachmentHolder* aHolder = gEffectSystem->mAttachmentHolder;
	Attachment* aAttachment = aHolder->mAttachments.DataArrayTryToGet((unsigned int)theAttachmentID);
	if (aAttachment)
	{

		aAttachment->PropogateColor(theColor, theEnableAdditiveColor, theAdditiveColor, theEnableOverlayColor, theOverlayColor);
	}
}

void AttachmentOverrideScale(AttachmentID theAttachmentID, float theScale)  // 原为 AttachmentID&；测试版 4054A0 传值
{
	if (theAttachmentID == AttachmentID::ATTACHMENTID_NULL)
		return;



	TOD_ASSERT(gEffectSystem);

	AttachmentHolder* aHolder = gEffectSystem->mAttachmentHolder;
	Attachment* aAttachment = aHolder->mAttachments.DataArrayTryToGet((unsigned int)theAttachmentID);
	if (aAttachment)
	{

		aAttachment->OverrideScale(theScale);
	}
}

void AttachmentCrossFade(AttachmentID theAttachmentID, const char* theCrossFadeName)  // 原为 AttachmentID&；测试版 405510 传值
{
	if (theAttachmentID == AttachmentID::ATTACHMENTID_NULL)
		return;



	TOD_ASSERT(gEffectSystem);

	AttachmentHolder* aHolder = gEffectSystem->mAttachmentHolder;
	Attachment* aAttachment = aHolder->mAttachments.DataArrayTryToGet((unsigned int)theAttachmentID);
	if (aAttachment)
	{

		aAttachment->CrossFade(theCrossFadeName);
	}
}

//0x405270
void AttachmentReanimTypeDie(AttachmentID& theAttachmentID, ReanimationType theReanimType)
{
	Attachment* aAttachment = gEffectSystem->mAttachmentHolder->mAttachments.DataArrayTryToGet((unsigned int)theAttachmentID);
	if (aAttachment == NULL)
	{
		return;
	}

	// [1051] 原为在回圈里每次写 gEffectSystem->mReanimationHolder。原版 405270：4052A5 mov ebp,[esi+8] 在回圈之前
	ReanimationHolder* aReanimationHolder = gEffectSystem->mReanimationHolder;  // 取一次 mReanimationHolder，回圈里（有 ReanimationDie 的呼叫）只读 [ebp]/[ebp+8]——先存进区域变数（名字是推的）

	for (int i = 0; i < aAttachment->mNumEffects; i++)
	{
		AttachEffect* aAttachEffect = &aAttachment->mEffectArray[i];

		if (aAttachEffect->mEffectType != EffectType::EFFECT_REANIM)
		{
			continue;
		}

		Reanimation* aReanimation = aReanimationHolder->mReanimations.DataArrayTryToGet(aAttachEffect->mEffectID);
		if (aReanimation && aReanimation->mReanimationType == theReanimType)
		{
			aReanimation->ReanimationDie();
		}
	}
}

//0x405300
void AttachmentDetachCrossFadeParticleType(AttachmentID& theAttachmentID, ParticleEffect theParticleEffect, const char* theCrossFadeName)
{
	Attachment* aAttachment = gEffectSystem->mAttachmentHolder->mAttachments.DataArrayTryToGet((unsigned int)theAttachmentID);
	if (aAttachment == NULL)
	{
		return;
	}


	TOD_ASSERT(theParticleEffect >=0 && theParticleEffect < gParticleDefCount);  // 断言原文照测试版 405610
	TodParticleDefinition* aDefinition = &gParticleDefArray[(int)theParticleEffect];

	TodParticleHolder* aParticleHolder = gEffectSystem->mParticleHolder;  // [1051] 原为在回圈里每次写 gEffectSystem->mParticleHolder。原版 405300：40533A mov ebp,[esi] 在回圈之前 取一次 mParticleHolder，回圈里只读 [ebp]/[ebp+8]——先存进区域变数（名字是推的）

	for (int i = 0; i < aAttachment->mNumEffects; i++)
	{
		AttachEffect* aAttachEffect = &aAttachment->mEffectArray[i];

		if (aAttachEffect->mEffectType != EffectType::EFFECT_PARTICLE)
		{
			continue;
		}

		TodParticleSystem* aParticleSystem = aParticleHolder->mParticleSystems.DataArrayTryToGet(aAttachEffect->mEffectID);






		if (aParticleSystem == NULL || aParticleSystem->mParticleDef != aDefinition)
		{
			continue;
		}

		if (theCrossFadeName)
		{
			aParticleSystem->mIsAttachment = false;
			aParticleSystem->CrossFade(theCrossFadeName);
		}
		else
		{
			aParticleSystem->ParticleSystemDie();
		}

		aAttachEffect->mEffectID = 0;  // [1051] 原为 theAttachmentID = AttachmentID::ATTACHMENTID_NULL（把调用端整个附着物 ID 清掉）；原版只清这一个附着项
	}
}

//0x4053A0
void AttachmentDraw(AttachmentID theAttachmentID, Graphics* g, bool theParentHidden)
{
	if (theAttachmentID == AttachmentID::ATTACHMENTID_NULL)  // [1051] theAttachmentID 原为 AttachmentID&（这个函数只读不写）。原版 4053A1 test edx,edx：参数是 ID 的值（edx），不是地址； 4053A5 mov eax,[6A9EB8] / 4053AA mov ecx,[eax+0Ch]：持有者先存进局部变量（同 FindFirstAttachment）
		return;



	TOD_ASSERT(gEffectSystem);

	AttachmentHolder* aHolder = gEffectSystem->mAttachmentHolder;
	Attachment* aAttachment = aHolder->mAttachments.DataArrayTryToGet((unsigned int)theAttachmentID);
	if (aAttachment)
	{

		aAttachment->Draw(g, theParentHidden);
	}
}

void AttachmentDie(AttachmentID& theAttachmentID)  //0x4053E0
{
	if (theAttachmentID == AttachmentID::ATTACHMENTID_NULL)
		return;



	TOD_ASSERT(gEffectSystem);

	AttachmentHolder* aHolder = gEffectSystem->mAttachmentHolder;
	Attachment* aAttachment = aHolder->mAttachments.DataArrayTryToGet((unsigned int)theAttachmentID);
	theAttachmentID = AttachmentID::ATTACHMENTID_NULL;


	if (aAttachment)
	{
		aAttachment->AttachmentDie();
	}
}

void AttachmentDetach(AttachmentID& theAttachmentID)  //0x405430
{
	if (theAttachmentID == AttachmentID::ATTACHMENTID_NULL)
		return;



	TOD_ASSERT(gEffectSystem);

	AttachmentHolder* aHolder = gEffectSystem->mAttachmentHolder;
	Attachment* aAttachment = aHolder->mAttachments.DataArrayTryToGet((unsigned int)theAttachmentID);
	theAttachmentID = AttachmentID::ATTACHMENTID_NULL;


	if (aAttachment)
	{
		aAttachment->Detach();
	}
}

Reanimation* FindReanimAttachment(const AttachmentID& theAttachmentID)  //0x405480
{
	TOD_ASSERT(gEffectSystem);


	Attachment* aAttachment = gEffectSystem->mAttachmentHolder->mAttachments.DataArrayTryToGet((unsigned int)theAttachmentID);

	if (aAttachment == NULL)
	{
		return NULL;
	}

	for (int i = 0; i < aAttachment->mNumEffects; i++)
	{
		AttachEffect* aAttachEffect = &aAttachment->mEffectArray[i];

		if (aAttachEffect->mEffectType == EffectType::EFFECT_REANIM)
		{




			Reanimation* aReanimation = gEffectSystem->mReanimationHolder->mReanimations.DataArrayTryToGet(aAttachEffect->mEffectID);
			if (aReanimation)
			{
				return aReanimation;
			}
		}
	}
	// [1051] 上游这里没有 return（C4715：找不到时回传 eax 里剩下的值）。原版走完回圈之后回传 NULL：4054EF jl 4054C0 / 4054F1 xor eax,eax / 4054F3 pop edi … ret；
	//        找到时 4054E5 je 4054F3 跳过那一条 xor。【会改变行为】上游找不到时回传不确定的值，原版回传 NULL。
	return NULL;
}

AttachEffect* FindFirstAttachment(const AttachmentID& theAttachmentID)  //0x405500
{
	TOD_ASSERT(gEffectSystem);
	// [1051] 原为 gEffectSystem->mAttachmentHolder->mAttachments.DataArrayTryToGet(…) 一句。原版 405500 mov ecx,[ecx] / 405504 mov eax,[6A9EB8] /
	AttachmentHolder* aHolder = gEffectSystem->mAttachmentHolder;  //        405509 mov edx,[eax+0Ch]：参数用 ecx 传、gEffectSystem 先读进 eax。持有者先存进局部变量（比引数先求值）就是这个样子；写成一句时引数先求值，参数落在 eax、gEffectSystem 直接读进 edx（小型 LTCG 实验）。结果相同
	Attachment* aAttachment = aHolder->mAttachments.DataArrayTryToGet((unsigned int)theAttachmentID);

	if (aAttachment == NULL)
	{
		return NULL;
	}

	return (aAttachment->mNumEffects == 0) ? NULL : &aAttachment->mEffectArray[0];





}

AttachEffect* CreateEffectAttachment(AttachmentID& theAttachmentID, EffectType theEffectType, unsigned int theDataID, float theOffsetX, float theOffsetY)  //0x405540
{
	TOD_ASSERT(gEffectSystem);

	AttachmentHolder* aHolder = gEffectSystem->mAttachmentHolder;
	Attachment* aAttachment = aHolder->mAttachments.DataArrayTryToGet((unsigned int)theAttachmentID);

	if (aAttachment == NULL || aAttachment->mDead)
	{
		aAttachment = gEffectSystem->mAttachmentHolder->AllocAttachment();
		theAttachmentID = (AttachmentID)gEffectSystem->mAttachmentHolder->mAttachments.DataArrayGetID(aAttachment);
	}

	TOD_ASSERT(aAttachment->mNumEffects < MAX_EFFECTS_PER_ATTACHMENT);


	TOD_ASSERT(!aAttachment->mDead);

	AttachEffect* aAttachEffect = &aAttachment->mEffectArray[aAttachment->mNumEffects];
	aAttachEffect->mEffectType = theEffectType;
	aAttachEffect->mEffectID = theDataID;
	aAttachEffect->mDontDrawIfParentHidden = false;

	aAttachEffect->mOffset.LoadIdentity();
	aAttachEffect->mOffset.m02 = theOffsetX;
	aAttachEffect->mOffset.m12 = theOffsetY;
	aAttachment->mNumEffects++;

	return aAttachEffect;
}

AttachEffect* AttachReanim(AttachmentID& theAttachmentID, Reanimation* theReanimation, float theOffsetX, float theOffsetY)  //0x4055D0
{
	unsigned int aReanimId = gEffectSystem->mReanimationHolder->mReanimations.DataArrayGetID(theReanimation);
	AttachEffect* aAttachEffect = CreateEffectAttachment(theAttachmentID, EffectType::EFFECT_REANIM, aReanimId, theOffsetX, theOffsetY);


	TOD_ASSERT(!theReanimation->mIsAttachment);

	theReanimation->mIsAttachment = true;

	return aAttachEffect;
}

AttachEffect* AttachParticle(AttachmentID& theAttachmentID, TodParticleSystem* theParticleSystem, float theOffsetX, float theOffsetY)  //0x405600
{
	if (theParticleSystem == NULL)
	{
		return NULL;
	}

	unsigned int aParticleId = gEffectSystem->mParticleHolder->mParticleSystems.DataArrayGetID(theParticleSystem);
	AttachEffect* aAttachEffect = CreateEffectAttachment(theAttachmentID, EffectType::EFFECT_PARTICLE, aParticleId, theOffsetX, theOffsetY);


	TOD_ASSERT(!theParticleSystem->mIsAttachment);

	theParticleSystem->mIsAttachment = true;

	return aAttachEffect;
}

AttachEffect* AttachTrail(AttachmentID& theAttachmentID, Trail* theTrail, float theOffsetX, float theOffsetY)
{
	unsigned int aTrailId = gEffectSystem->mTrailHolder->mTrails.DataArrayGetID(theTrail);
	AttachEffect* aAttachEffect = CreateEffectAttachment(theAttachmentID, EffectType::EFFECT_TRAIL, aTrailId, theOffsetX, theOffsetY);

	TOD_ASSERT(!theTrail->mIsAttachment);
	theTrail->mIsAttachment = true;

	return aAttachEffect;
}

bool IsFullOfAttachments(AttachmentID& theAttachmentID)
{
	TOD_ASSERT(gEffectSystem);
	Attachment* aAttachment = gEffectSystem->mAttachmentHolder->mAttachments.DataArrayTryToGet((unsigned int)theAttachmentID);
	if (aAttachment && aAttachment->mNumEffects >= MAX_EFFECTS_PER_ATTACHMENT)
		return true;
	return false;
}

// ======== 档尾的说明 ========
// 正文的行大多照测试版的行号表排，有些地方没有空行可放说明：那些说明写在这里，按函数分段，
// 正文原处的行尾有记号。
//
// ---- Attachment::Update ----
// [1051] 原为 gEffectSystem->mTrailHolder->mTrails.DataArrayTryToGet(…) 一句。原版 4044FD mov ecx,[6A9EB8] / 404503 mov edx,[ecx+4]（持有者先取）
//        之后 404506 mov ecx,[esi] 才读 mEffectID；这样写，下一支 404543 的 mReanimationHolder 也和原版一样是
//        mov edx,[6A9EB8] / mov edx,[edx+8]。持有者先存进局部变量（同 FindFirstAttachment）。结果相同
//
// ---- Attachment::PropogateColor ----
// [1051] 原为 gEffectSystem->mParticleHolder->mParticleSystems.DataArrayTryToGet(…) 一句。原版 4049D4 mov ecx,[6A9EB8] / 4049DA mov edx,[ecx]
//        （持有者先取）之后 4049DC mov ecx,[ebx] 才读 mEffectID；写成一句时，这里编出来 mEffectID 先读、持有者直接读进 edx。
//        持有者先存进局部变量（同 FindFirstAttachment）。结果相同
