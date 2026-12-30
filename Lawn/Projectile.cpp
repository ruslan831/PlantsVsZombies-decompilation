#include "Precompile.h"   
#include "Board.h"
#include "Plant.h"
#include "Zombie.h"
#include "Cutscene.h"
#include "Projectile.h"
#include "../LawnApp.h"
#include "../Resources.h"
#include "../GameConstants.h"
#include "../Sexy.TodLib/TodFoley.h"
#include "../Sexy.TodLib/TodDebug.h"
#include "../Sexy.TodLib/Reanimator.h"
#include "../Sexy.TodLib/Attachment.h"
#include "../SexyAppFramework/memmgr.h"  // 测试版这个单元的来源档清单有 memmgr.h；位置是推测的（放在引入区最后）

ProjectileDefinition gProjectileDefinition[] = {  //0x69F1C0
	{ ProjectileType::PROJECTILE_PEA,           0,  20  },
	{ ProjectileType::PROJECTILE_SNOWPEA,       0,  20  },
	{ ProjectileType::PROJECTILE_CABBAGE,       0,  40  },
	{ ProjectileType::PROJECTILE_MELON,         0,  80  },
	{ ProjectileType::PROJECTILE_PUFF,          0,  20  },
	{ ProjectileType::PROJECTILE_WINTERMELON,   0,  80  },
	{ ProjectileType::PROJECTILE_FIREBALL,      0,  40  },
	{ ProjectileType::PROJECTILE_STAR,          0,  20  },
	{ ProjectileType::PROJECTILE_SPIKE,         0,  20  },
	{ ProjectileType::PROJECTILE_BASKETBALL,    0,  75  },
	{ ProjectileType::PROJECTILE_KERNEL,        0,  20  },
	{ ProjectileType::PROJECTILE_COBBIG,        0,  300 },
	{ ProjectileType::PROJECTILE_BUTTER,        0,  40  },
	{ ProjectileType::PROJECTILE_ZOMBIE_PEA,    0,  20  }
};

// 原为空的 Projectile::Projectile() { }，这里不写（隐含的建构函数）：测试版 PDB 的类别记录里 Projectile() 带“编译器产生”的标记；测试版 map 有 ??1Projectile（4679C0）没有 ??0Projectile，
//        DataArray<Projectile>::DataArrayAlloc（40CF50）memset 之后直接 call ??0GameObject；1051 没有独立的函数体（都内联）。VC8 的 new (p) T() 不因此把成员清零
//        （小型 LTCG 实验里两种写法的 DataArrayAlloc 逐条相同），而且 DataArrayAlloc 先 memset 过，行为不变

// 成段的空行让断言落在测试版的行号上：TOD_ASSERT 把 __LINE__ 推进 TodAssertFailed 的参数，所以断言的行号是测试版机器码的一部分。其余的句子只有一部分落在测试版行号表的行上。空行不影响 1051。






















































//0x46C730
void Projectile::ProjectileInitialize(int theX, int theY, int theRenderOrder, int theRow, ProjectileType theProjectileType)
{
	int aGridX = mBoard->PixelToGridXKeepOnBoard(theX, theY);
	mProjectileType = theProjectileType;
	mPosX = theX;
	mPosY = theY;
	mPosZ = 0.0f;
	mVelX = 0.0f;
	mVelY = 0.0f;
	mVelZ = 0.0f;
	mAccZ = 0.0f;
	mShadowY = mBoard->GridToPixelY(aGridX, theRow) + 67.0f;
	mHitTorchwoodGridX = -1;
	mLastPortalX = -1;  // [1051] 原版有这行（0x46C7B6）
	mMotionType = ProjectileMotion::MOTION_STRAIGHT;
	mFrame = 0;
	mNumFrames = 1;
	mRow = theRow;
	mCobTargetX = 0.0f;
	mDamageRangeFlags = 0;
	mDead = false;
	mAttachmentID = AttachmentID::ATTACHMENTID_NULL;
	mCobTargetRow = 0;
	mTargetZombieID = ZombieID::ZOMBIEID_NULL;
	mOnHighGround = mBoard->mGridSquareType[aGridX][theRow] == GridSquareType::GRIDSQUARE_HIGH_GROUND;
	// Corrected against PvZ 1.0.0.1051 binary: roof shadow offset only applies before x = 480.
	// [1051] 原为 theX < 480（整数比较）。原版 46C815 fld dword ptr [esp+18h]（存成 float 的 mPosX）/ fcom qword ptr [480.0]
	// 不写成 mPosX < 480.0f：测试版 4672D0 把 (float)theX 先存进参数的栈位（fstp [esp+14h]）、再读出来写 mPosX，留给后面的比较用：
	//        比较的是 theX 本身（转成 float 之后和 480.0 比，与 mPosX = theX 共用一次转换）。mPosX 就是 (float)theX，结果相同。
	 
	if (mBoard->StageHasRoof() && theX < 480.0f)
	{
		mShadowY -= 12.0f;
	}
	mRenderOrder = theRenderOrder;
	mRotation = 0.0f;
	mRotationSpeed = 0.0f;
	mProjectileAge = 0;  // 1051 内联在 Zombie::UpdateZombieGatlingHead 的那一份先存这两个成员（527A6B、527A6E）再存 mWidth、mHeight（527A71、527A74），所以排在这里（推测）。独立的函数体 46C853～46C863 次序相反，单档编译两种写法相同；测试版行号表在 mRotation（第 100 行）与 mWidth（第 103 行）之间只有两行，放不下这里的三句
	mClickBackoffCounter = 0;
	mWidth = 40;
	mHeight = 40;
	mAnimTicksPerFrame = 0;
	bool aRandomFrame = false;  // 没有任何地方把它设成 true，说明见这一串分支的结尾

	if (mProjectileType == ProjectileType::PROJECTILE_CABBAGE || mProjectileType == ProjectileType::PROJECTILE_BUTTER)
	{
		mRotation = DEG_TO_RAD(-50.4f);  // 原为 -7 * PI / 25：上游的 PI 是 double，算出来也是 0xBF61307A；这里的 PI 是 float 的宏（GameConstants.h），照写会编成 0xBF61307B。原版 46CA64 fld [67992C]＝0xBF61307A＝-50.4f 乘 0.017453292f（TodCommon.h 的 DEG_TO_RAD，折成常数），测试版同
		mRotationSpeed = RandRangeFloat(-0.08f, -0.02f);
	}
	else if (mProjectileType == ProjectileType::PROJECTILE_MELON || mProjectileType == ProjectileType::PROJECTILE_WINTERMELON)
	{
		mRotation = -2 * PI / 5;  // DEG_TO_RAD(-72.0f);
		mRotationSpeed = RandRangeFloat(-0.08f, -0.02f);
	}
	else if (mProjectileType == ProjectileType::PROJECTILE_KERNEL)
	{
		mRotation = 0.0f;
		mRotationSpeed = RandRangeFloat(-0.2f, -0.08f);
	}
	else if (mProjectileType == ProjectileType::PROJECTILE_SNOWPEA)
	{
		TodParticleSystem* aParticle = mApp->AddTodParticle(mPosX + 8.0f, mPosY + 13.0f, 400000, ParticleEffect::PARTICLE_SNOWPEA_TRAIL);
		AttachParticle(mAttachmentID, aParticle, 8.0f, 13.0f);
	}
	else if (mProjectileType == ProjectileType::PROJECTILE_FIREBALL)
	{
		TOD_ASSERT();
	}
	else if (mProjectileType == ProjectileType::PROJECTILE_COBBIG)
	{
		mWidth = IMAGE_REANIM_COBCANNON_COB->GetWidth();
		mHeight = IMAGE_REANIM_COBCANNON_COB->GetHeight();
		mRotation = PI / 2;
	}
	else if (mProjectileType == ProjectileType::PROJECTILE_PUFF)
	{
		TodParticleSystem* aParticle = mApp->AddTodParticle(mPosX + 13.0f, mPosY + 13.0f, 400000, ParticleEffect::PARTICLE_PUFFSHROOM_TRAIL);
		AttachParticle(mAttachmentID, aParticle, 13.0f, 13.0f);
	}
	else if (mProjectileType == ProjectileType::PROJECTILE_BASKETBALL)
	{
		mRotation = Rand(2 * PI);  // [1051] 原为 RandRangeFloat(0.0f, 2 * PI)。原版 46C9C1 直接 call 5AF410（Rand(float)），结果直接存进 mRotation，没有 fadd
		mRotationSpeed = RandRangeFloat(0.05f, 0.1f);
	}
	else if (mProjectileType == ProjectileType::PROJECTILE_STAR)
	{
		mShadowY += 15.0f;
		mRotationSpeed = RandRangeFloat(0.05f, 0.1f);
		if (Rand(2) == 0)
		{
			mRotationSpeed = -mRotationSpeed;
		}
	}
	// aRandomFrame 一直是 false，所以下面的结果总是 0。有这个判断时，SNOWPEA 与 PUFF 两个分支共用的机器码尾段才会像 1051（46C910）和测试版（46746B）那样留在 SNOWPEA 分支。线索：测试版 1029 的行号表在这一串分支之后有 12 行空位，正好放得下；一个公开的 C# 版（从手机版移植而来）在同样的位置也有这样的旗标和判断。名字是选择的

	if (aRandomFrame)
	{
		mAnimCounter = RandRangeInt(0, mNumFrames * mAnimTicksPerFrame);
	}
	else
	{
		mAnimCounter = 0;
	}

	mX = (int)mPosX;
	mY = (int)mPosY;
}






























//0x46CAA0
Plant* Projectile::FindCollisionTargetPlant()
{
	Rect aProjectileRect = GetProjectileRect();

	for (Plant* aPlant = NULL; mBoard->IteratePlants(aPlant); )
	{
		if (mRow != aPlant->mRow)  // [1051] 原为 aPlant->mRow != mRow。原版 46CAE4 mov eax,[ebp+1Ch] / cmp eax,[esi+1Ch]（左边是自己的成员）。结果相同
			continue;



		if (mProjectileType == ProjectileType::PROJECTILE_ZOMBIE_PEA)
		{
			if (aPlant->mSeedType == SeedType::SEED_PUFFSHROOM ||
				aPlant->mSeedType == SeedType::SEED_SUNSHROOM ||
				aPlant->mSeedType == SeedType::SEED_POTATOMINE ||
				aPlant->mSeedType == SeedType::SEED_SPIKEWEED ||
				aPlant->mSeedType == SeedType::SEED_SPIKEROCK ||
				aPlant->mSeedType == SeedType::SEED_LILYPAD)  // 僵尸豌豆不能击中低矮植物

				continue;
		}


		Rect aPlantRect = aPlant->GetPlantRect();
		int aOverlap = GetRectOverlap(aProjectileRect, aPlantRect);  // 说明见档尾（Projectile::FindCollisionTargetPlant）

		if (aOverlap <= 8)
			continue;



		if (mProjectileType == ProjectileType::PROJECTILE_ZOMBIE_PEA)
		{
			return mBoard->GetTopPlantAt(aPlant->mPlantCol, aPlant->mRow, PlantPriority::TOPPLANT_EATING_ORDER);
		}
		else
		{
			return mBoard->GetTopPlantAt(aPlant->mPlantCol, aPlant->mRow, PlantPriority::TOPPLANT_CATAPULT_ORDER);
		}
	}

	return NULL;
}
bool Projectile::PeaAboutToHitTorchwood()  //0x46CC30
{
	if (mMotionType != ProjectileMotion::MOTION_STRAIGHT)
		return false;

	if (mProjectileType != ProjectileType::PROJECTILE_PEA && mProjectileType != ProjectileType::PROJECTILE_SNOWPEA)
		return false;

	for (Plant* aPlant = NULL; mBoard->IteratePlants(aPlant); )
	{
		if (aPlant->mSeedType == SeedType::SEED_TORCHWOOD && aPlant->mRow == mRow && !aPlant->NotOnGround() && mHitTorchwoodGridX != aPlant->mPlantCol)
		{
			Rect aPlantAttackRect = aPlant->GetPlantAttackRect(PlantWeapon::WEAPON_PRIMARY);
			Rect aProjectileRect = GetProjectileRect();
			// [1051] 原为 += 40；原版经过浮点（46CCC3 fild; fadd; call __ftol2_sse）。常数是 double：46CC6A fld qword ptr [40.0]
			// （写成 40.0f 时编出来是 fld dword）
			aProjectileRect.mX += 40.0;

			if (GetRectOverlap(aPlantAttackRect, aProjectileRect) > 10)
			{
				return true;
			}
		}
	}

	return false;
}
Zombie* Projectile::FindCollisionTarget()  //0x46CD40
{
	if (PeaAboutToHitTorchwood())  // “卡火炬”的原理，这段代码在两版测试版中均不存在
		return NULL;

	Rect aProjectileRect = GetProjectileRect();
	Zombie* aBestZombie = NULL;
	int aMinX = 0;

	for (Zombie* aZombie = NULL; mBoard->IterateZombies(aZombie); )
	{
		// [1051] 原为条件里直接比 aZombie->mRow == mRow（cmp eax,[edi+1Ch] / jne）。原版 46CD95 mov eax,[esi+1Ch] / sub eax,[edi+1Ch]
		//        在判断僵尸类型之前就算好差值，之后 test eax,eax / jne——和 Plant::DoRowAreaDamage 相同的“先算差值、僵王改成 0”（推测）。结果相同
		int aDiffY = aZombie->mRow - mRow;
		if (aZombie->mZombieType == ZombieType::ZOMBIE_BOSS)
			aDiffY = 0;
		if (aDiffY == 0 && aZombie->EffectedByDamage((unsigned int)mDamageRangeFlags))
		{
			// Corrected against PvZ 1.0.0.1051 binary: snorkels are hittable only above 45.0f.
			if (aZombie->mZombiePhase == ZombiePhase::PHASE_SNORKEL_WALKING_IN_POOL && mPosZ <= 45.0f)
			{
				continue;
			}

			if (mProjectileType == ProjectileType::PROJECTILE_STAR && mProjectileAge < 25 && mVelX >= 0.0f && aZombie->mZombieType == ZombieType::ZOMBIE_DIGGER)
			{
				continue;
			}

			Rect aZombieRect = aZombie->GetZombieRect();
			// Corrected against PvZ 1.0.0.1051 binary: edge-touching hitboxes are valid.
			if (GetRectOverlap(aProjectileRect, aZombieRect) >= 0)
			{
				if (aBestZombie == NULL || aZombie->mX < aMinX)
				{
					aBestZombie = aZombie;
					aMinX = aZombie->mX;
				}
			}
		}
	}

	return aBestZombie;
}

//0x46CE80
void Projectile::CheckForCollision()
{
	if (mMotionType == ProjectileMotion::MOTION_PUFF && mProjectileAge >= 75)
	{
		Die();
		return;
	}

	if (mPosX > WIDE_BOARD_WIDTH || mPosX + mWidth < 0.0f)
	{
		Die();
		return;
	}

	if (mMotionType == ProjectileMotion::MOTION_HOMING)
	{
		Zombie* aZombie = mBoard->ZombieTryToGet(mTargetZombieID);
		if (aZombie && aZombie->EffectedByDamage((unsigned int)mDamageRangeFlags))
		{
			Rect aProjectileRect = GetProjectileRect();
			Rect aZombieRect = aZombie->GetZombieRect();
			if (GetRectOverlap(aProjectileRect, aZombieRect) >= 0 && mPosY > aZombieRect.mY&& mPosY < aZombieRect.mY + aZombieRect.mHeight)
			{
				DoImpact(aZombie);
			}
		}
		return;
	}

	// Corrected against PvZ 1.0.0.1051 binary: star projectiles die above the top edge at y < 40.
	if (mProjectileType == ProjectileType::PROJECTILE_STAR && (mPosY > 600.0f || mPosY < 40.0f))
	{
		Die();
		return;
	}

	if ((mProjectileType == ProjectileType::PROJECTILE_PEA || mProjectileType == ProjectileType::PROJECTILE_STAR) && mShadowY - mPosY > 90.0f)
	{
		return;
	}

	if (mMotionType == ProjectileMotion::MOTION_FLOAT_OVER)
	{
		return;
	}

	if (mProjectileType == ProjectileType::PROJECTILE_ZOMBIE_PEA)
	{
		Plant* aPlant = FindCollisionTargetPlant();
		if (aPlant)
		{
			const ProjectileDefinition& aProjectileDef = GetProjectileDef();
			aPlant->mPlantHealth -= aProjectileDef.mDamage;
			aPlant->mEatenFlashCountdown = max(aPlant->mEatenFlashCountdown, 25);

			mApp->PlayFoley(FoleyType::FOLEY_SPLAT);
			mApp->AddTodParticle(mPosX - 3.0f, mPosY + 17.0f, mRenderOrder + 1, ParticleEffect::PARTICLE_PEA_SPLAT);
			Die();
		}
		return;
	}

	Zombie* aZombie = FindCollisionTarget();
	if (aZombie)
	{
		if (aZombie->mOnHighGround && CantHitHighGround())
		{
			return;
		}

		DoImpact(aZombie);
	}
}





//0x46D090
bool Projectile::CantHitHighGround()
{
	// [1051] 原为两个条件用 || 连在一个 if 里。原版各自返回（46D096 jne 46D09B / 46D098 xor al,al / ret；46D09E je 46D098）
	if (mMotionType == ProjectileMotion::MOTION_BACKWARDS)
	{
		return false;
	}

	if (mMotionType == ProjectileMotion::MOTION_HOMING)
	{
		return false;
	}
	if (  // [1051] 原为 return (五种子弹) && !mOnHighGround; 一句。原版五个比较成立时跳到 46D0BB，那里是 cmp byte [ecx+70h],0 / sete al / ret——“是否在高地”自己一个 if，各自返回
		mProjectileType == ProjectileType::PROJECTILE_PEA ||
		mProjectileType == ProjectileType::PROJECTILE_SNOWPEA ||
		mProjectileType == ProjectileType::PROJECTILE_STAR ||
		mProjectileType == ProjectileType::PROJECTILE_PUFF ||
		mProjectileType == ProjectileType::PROJECTILE_FIREBALL)
	{
		if (!mOnHighGround)
			return true;
		return false;
	}
	return false;








}
void Projectile::CheckForHighGround()  //0x46D0D0
{
	float aShadowDelta = mShadowY - mPosY;



	if (mProjectileType == ProjectileType::PROJECTILE_PEA ||
		mProjectileType == ProjectileType::PROJECTILE_SNOWPEA ||
		mProjectileType == ProjectileType::PROJECTILE_FIREBALL ||
		mProjectileType == ProjectileType::PROJECTILE_SPIKE ||
		mProjectileType == ProjectileType::PROJECTILE_COBBIG)
	{
		if (aShadowDelta < 28.0f)
		{
			DoImpact(NULL);
			return;
		}
	}


	if (mProjectileType == ProjectileType::PROJECTILE_PUFF)
	{
		if (aShadowDelta < 0.0f)
		{
			DoImpact(NULL);

			return;
		}
	}

	if (mProjectileType == ProjectileType::PROJECTILE_STAR)
	{
		if (aShadowDelta < 23.0f)
		{
			DoImpact(NULL);
			return;
		}
	}


	if (CantHitHighGround())
	{

		// [1051] 原为 PixelToGridXKeepOnBoard(mPosX + 30, mPosY)（浮点相加：fadd qword ptr [30.0] 再转整数）。
		// 原版 46D194 fld [esi+30h] / 46D199 call __ftol2_sse 之后 46D1A1 mov ebx,eax / add ebx,1Eh：先转整数再加 30
		int aGridX = mBoard->PixelToGridXKeepOnBoard((int)mPosX + 30, mPosY);

		if (mBoard->mGridSquareType[aGridX][mRow] == GridSquareType::GRIDSQUARE_HIGH_GROUND)
		{

			DoImpact(NULL);
		}
	}
}
bool Projectile::IsSplashDamage(Zombie* theZombie)  //0x46D1F0
{
	if (mProjectileType == ProjectileType::PROJECTILE_FIREBALL && theZombie && theZombie->IsFireResistant())  // Corrected against PvZ 1.0.0.1051 binary: fire resistance only cancels fireball splash.
	{
		return false;
	}

	if (
		mProjectileType == ProjectileType::PROJECTILE_MELON ||
		mProjectileType == ProjectileType::PROJECTILE_WINTERMELON ||
		mProjectileType == ProjectileType::PROJECTILE_FIREBALL)
	{
		return true;
	}


	return false;

}
unsigned int Projectile::GetDamageFlags(Zombie* theZombie)  //0x46D230
{
	unsigned int aDamageFlags = 0U;

	if (IsSplashDamage(theZombie))
	{
		SetBit(aDamageFlags, (int)DamageFlags::DAMAGE_HITS_SHIELD_AND_BODY, true);
	}
	else if (mMotionType == ProjectileMotion::MOTION_LOBBED ||
		mMotionType == ProjectileMotion::MOTION_BACKWARDS)
	{
		SetBit(aDamageFlags, (int)DamageFlags::DAMAGE_BYPASSES_SHIELD, true);
	}
	else if (mMotionType == ProjectileMotion::MOTION_STAR && mVelX < 0.0f)
	{
		SetBit(aDamageFlags, (int)DamageFlags::DAMAGE_BYPASSES_SHIELD, true);
	}



	if (mProjectileType == ProjectileType::PROJECTILE_SNOWPEA || mProjectileType == ProjectileType::PROJECTILE_WINTERMELON)
	{
		SetBit(aDamageFlags, (int)DamageFlags::DAMAGE_FREEZE, true);
	}

	return aDamageFlags;
}
bool Projectile::IsZombieHitBySplash(Zombie* theZombie)  //0x46D2B0
{
	Rect aProjectileRect = GetProjectileRect();

	if (mProjectileType == ProjectileType::PROJECTILE_FIREBALL)
	{

		aProjectileRect.mWidth = 100;
	}

	int aRowDeviation = theZombie->mRow - mRow;

	Rect aZombieRect = theZombie->GetZombieRect();

	if (theZombie->IsFireResistant() && mProjectileType == ProjectileType::PROJECTILE_FIREBALL)
	{
		return false;
	}

	if (theZombie->mZombieType == ZombieType::ZOMBIE_BOSS)
	{
		aRowDeviation = 0;
	}

	if (mProjectileType == ProjectileType::PROJECTILE_FIREBALL)
	{
		if (aRowDeviation != 0)
		{
			return false;
		}
	}


	else if (aRowDeviation > 1 || aRowDeviation < -1)
	{
		return false;
	}

	// [1051] 原为 return EffectedByDamage(…) && GetRectOverlap(…) >= 0; 一句。原版不受伤害时 46D33A je 直接回 false：两个条件分开写
	if (!theZombie->EffectedByDamage((unsigned int)mDamageRangeFlags))  // 说明见档尾（Projectile::IsZombieHitBySplash）
	{
		return false;
	}

	int aOverlap = GetRectOverlap(aProjectileRect, aZombieRect);

	if (aOverlap >= 0)
		return true;
	return false;



}

void Projectile::DoSplashDamage(Zombie* theZombie)  //0x46D390
{
	const ProjectileDefinition& aProjectileDef = GetProjectileDef();

	int aZombiesGetSplashed = 0;
	for (Zombie* aZombie = NULL; mBoard->IterateZombies(aZombie); )
	{
		if (theZombie != aZombie)  // [1051] 原为 aZombie != theZombie；原版是 46D3C4 cmp [esp+1Ch],eax（theZombie 在左；下面 46D45E cmp [esp+1Ch],esi 同）
		{



			if (IsZombieHitBySplash(aZombie))
			{
				aZombiesGetSplashed++;
			}
		}
	}
	int aOriginalDamage = aProjectileDef.mDamage;

	int aSplashDamage = aProjectileDef.mDamage / 3;

	// Corrected against PvZ 1.0.0.1051 binary: non-fireball cap uses original damage.
	int aMaxSplashDamageAmount = aOriginalDamage * 7;

	if (mProjectileType == ProjectileType::PROJECTILE_FIREBALL)
	{

		aMaxSplashDamageAmount = aOriginalDamage;
	}

	int aSplashDamageAmount = aSplashDamage * aZombiesGetSplashed;

	if (aSplashDamageAmount > aMaxSplashDamageAmount)
	{
		//aSplashDamage *= aMaxSplashDamageAmount / aSplashDamage;
		aSplashDamage = max(1, aProjectileDef.mDamage * aMaxSplashDamageAmount / (aSplashDamageAmount * 3));  // 说明见档尾（Projectile::DoSplashDamage）
	}

	for (Zombie* aZombie = NULL; mBoard->IterateZombies(aZombie); )
	{
		if (!IsZombieHitBySplash(aZombie))
			continue;



		unsigned int aDamageFlags = GetDamageFlags(aZombie);

		if (theZombie == aZombie)
		{
			aZombie->TakeDamage(aOriginalDamage, aDamageFlags);
		}
		else
		{
			aZombie->TakeDamage(aSplashDamage, aDamageFlags);
		}
	}
}





void Projectile::UpdateLobMotion()  //0x46D490
{
	if (mProjectileType == ProjectileType::PROJECTILE_COBBIG && mPosZ < -700.0f)
	{
		mVelZ = 8.0f;
		mRow = mCobTargetRow;
		mPosX = mCobTargetX;
		int aCobTargetCol = mBoard->PixelToGridXKeepOnBoard(mCobTargetX, 0);
		mPosY = mBoard->GridToPixelY(aCobTargetCol, mCobTargetRow);
		mShadowY = mPosY + 67.0f;
		mRotation = -PI / 2;
	}

	mVelZ += mAccZ;
	if (mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_HIGH_GRAVITY)
	{
		mVelZ += mAccZ;
	}
	mPosX += mVelX;
	mPosY += mVelY;
	mPosZ += mVelZ;

	bool isRising = mVelZ < 0.0f;
	if (isRising && (mProjectileType == ProjectileType::PROJECTILE_BASKETBALL || mProjectileType == ProjectileType::PROJECTILE_COBBIG))
	{
		return;
	}
	if (mProjectileAge > 20)
	{
		if (isRising)
		{
			return;
		}

		float aMinCollisionZ = 0.0f;
		if (mProjectileType == ProjectileType::PROJECTILE_BUTTER)
		{
			aMinCollisionZ = -32.0f;
		}
		else if (mProjectileType == ProjectileType::PROJECTILE_BASKETBALL)
		{
			aMinCollisionZ = 60.0f;
		}
		else if (mProjectileType == ProjectileType::PROJECTILE_MELON || mProjectileType == ProjectileType::PROJECTILE_WINTERMELON)
		{
			aMinCollisionZ = -35.0f;
		}
		else if (mProjectileType == ProjectileType::PROJECTILE_CABBAGE || mProjectileType == ProjectileType::PROJECTILE_KERNEL)
		{
			aMinCollisionZ = -30.0f;
		}
		else if (mProjectileType == ProjectileType::PROJECTILE_COBBIG)
		{
			aMinCollisionZ = -60.0f;
		}
		if (mBoard->mPlantRow[mRow] == PlantRowType::PLANTROW_POOL)
		{
			aMinCollisionZ += 40.0f;
		}

		if (mPosZ <= aMinCollisionZ)
		{
			return;
		}
	}

	Plant* aPlant = NULL;
	Zombie* aZombie = NULL;
	if (mProjectileType == ProjectileType::PROJECTILE_BASKETBALL || mProjectileType == ProjectileType::PROJECTILE_ZOMBIE_PEA)
	{
		aPlant = FindCollisionTargetPlant();
	}
	else
	{
		aZombie = FindCollisionTarget();
	}

	float aGroundZ = 80.0f;
	if (mProjectileType == ProjectileType::PROJECTILE_COBBIG)
	{
		aGroundZ = -40.0f;
	}
	bool hitGround = mPosZ > aGroundZ;
	if (aZombie == NULL && aPlant == NULL && !hitGround)
	{
		return;
	}

	if (aPlant)
	{
		Plant* aUmbrellaPlant = mBoard->FindUmbrellaPlant(aPlant->mPlantCol, aPlant->mRow);
		if (aUmbrellaPlant)
		{
			if (aUmbrellaPlant->mState == PlantState::STATE_UMBRELLA_REFLECTING)
			{
				mApp->PlayFoley(FoleyType::FOLEY_SPLAT);
				int aRenderPosition = RenderLayer::RENDER_LAYER_TOP + 1;
				mApp->AddTodParticle(mPosX + 20.0f, mPosY + 20.0f, aRenderPosition, ParticleEffect::PARTICLE_UMBRELLA_REFLECT);
				Die();
			}
			else if (aUmbrellaPlant->mState != PlantState::STATE_UMBRELLA_TRIGGERED)
			{
				mApp->PlayFoley(FoleyType::FOLEY_UMBRELLA);
				aUmbrellaPlant->DoSpecial();
			}
		}
		else
		{
			aPlant->mPlantHealth -= GetProjectileDef().mDamage;
			aPlant->mEatenFlashCountdown = max(aPlant->mEatenFlashCountdown, 25);
			mApp->PlayFoley(FoleyType::FOLEY_SPLAT);
			Die();
		}
	}
	else if (mProjectileType == ProjectileType::PROJECTILE_COBBIG)
	{
		mBoard->KillAllZombiesInRadius(mRow, mPosX + 80, mPosY + 40, 115, 1, true, mDamageRangeFlags);
		DoImpact(NULL);
	}
	else
	{
		DoImpact(aZombie);
	}
}














































//0x46D890
void Projectile::UpdateNormalMotion()
{
	if (mMotionType == ProjectileMotion::MOTION_BACKWARDS)
	{
		mPosX -= 3.33f;
	}
	else if (mMotionType == ProjectileMotion::MOTION_HOMING)
	{
		Zombie* aZombie = mBoard->ZombieTryToGet(mTargetZombieID);
		if (aZombie && aZombie->EffectedByDamage((unsigned int)mDamageRangeFlags))
		{
			Rect aZombieRect = aZombie->GetZombieRect();
			SexyVector2 aTargetCenter(aZombie->ZombieTargetLeadX(0.0f), aZombieRect.mY + aZombieRect.mHeight / 2);
			SexyVector2 aProjectileCenter(mPosX + mWidth / 2, mPosY + mHeight / 2);
			SexyVector2 aToTarget = aTargetCenter - aProjectileCenter;  // [1051] 原为 SexyVector2 aToTarget = (aTargetCenter - aProjectileCenter).Normalize();。 原版 46D981／46D98D 差先存进 [esp+18h]／[esp+1Ch]，46D999～46D9AD 再把 Normalize 的结果逐字复制回同一处
			aToTarget = aToTarget.Normalize();
			SexyVector2 aMotion(mVelX, mVelY);
			aMotion += aToTarget * (0.001f * mProjectileAge);
			aMotion = aMotion.Normalize();
			aMotion *= 2.0f;
			mVelX = aMotion.x;
			mVelY = aMotion.y;
			mRotation = -atan2(mVelY, mVelX);
		}

		mPosY += mVelY;
		mPosX += mVelX;
		mShadowY += mVelY;


		mRow = mBoard->PixelToGridYKeepOnBoard(mPosX, mPosY);
	}
	else if (mMotionType == ProjectileMotion::MOTION_STAR)
	{
		mPosY += mVelY;
		mPosX += mVelX;
		mShadowY += mVelY;

		if (mVelY != 0.0f)
		{

			mRow = mBoard->PixelToGridYKeepOnBoard(mPosX, mPosY);
		}
	}
	else if (mMotionType == ProjectileMotion::MOTION_BEE)
	{
		if (mProjectileAge < 60)
		{
			mPosY -= 0.5f;
		}
		mPosX += 3.33f;
	}
	else if (mMotionType == ProjectileMotion::MOTION_FLOAT_OVER)
	{
		if (mVelZ < 0.0f)
		{
			mVelZ += 0.002f;
			mVelZ = min(mVelZ, 0.0f);
			mPosY += mVelZ;
			mRotation = (-0.70000005f * mVelZ) * (PI / 4) + 0.3f;  // [1051] 加括号才保留 fmul [-0.7] / fadd（不加时 VC8 改成 fmul [0.7] / fsubr，单档实验如此）  // 说明见档尾（Projectile::UpdateNormalMotion）
		}
		mPosX += 0.4f;
	}
	else if (mMotionType == ProjectileMotion::MOTION_BEE_BACKWARDS)
	{
		if (mProjectileAge < 60)
		{
			mPosY -= 0.5f;
		}
		mPosX -= 3.33f;
	}
	else if (mMotionType == ProjectileMotion::MOTION_THREEPEATER)
	{
		mPosX += 3.33f;
		mPosY += mVelY;
		mVelY *= 0.97f;
		mShadowY += mVelY;
	}
	else
	{
		mPosX += 3.33f;
	}

	if (mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_HIGH_GRAVITY)
	{

		if (mMotionType == ProjectileMotion::MOTION_FLOAT_OVER)
		{
			mVelZ += 0.004f;
		}
		else
		{
			mVelZ += 0.2f;
		}
		mPosY += mVelZ;
	}

	CheckForCollision();

	CheckForHighGround();
}

void Projectile::UpdateMotion()  //0x46DC70
{
	if (mAnimTicksPerFrame > 0)
	{
		mAnimCounter = (mAnimCounter + 1) % (mNumFrames * mAnimTicksPerFrame);
		mFrame = mAnimCounter / mAnimTicksPerFrame;
	}


	int aOldRow = mRow;
	float aOldY = mBoard->GetPosYBasedOnRow(mPosX, mRow);

	if (mMotionType == ProjectileMotion::MOTION_LOBBED)
	{
		UpdateLobMotion();
	}
	else
	{
		UpdateNormalMotion();
	}

	float aNewY = mBoard->GetPosYBasedOnRow(mPosX, aOldRow);
	float aSlopeHeightChange = aNewY - aOldY;
#ifdef DO_FIX_BUGS
	if (mProjectileType == ProjectileType::PROJECTILE_COBBIG)
	{
		aSlopeHeightChange = 0.0f;  // 修复“上界之风”
	}
#endif
	if (mMotionType == ProjectileMotion::MOTION_FLOAT_OVER)
	{

		mPosY += aSlopeHeightChange;
	}

	if (mMotionType == ProjectileMotion::MOTION_LOBBED)
	{
		mPosY += aSlopeHeightChange;
		mPosZ -= aSlopeHeightChange;
	}


	mShadowY += aSlopeHeightChange;

	mX = (int)mPosX;
	mY = (int)(mPosY + mPosZ);
}

void Projectile::PlayImpactSound(Zombie* theZombie)  //0x46DD30
{
	bool aPlayHelmSound = true;
	bool aPlaySplatSound = true;

	if (mProjectileType == ProjectileType::PROJECTILE_KERNEL)
	{
		mApp->PlayFoley(FoleyType::FOLEY_KERNEL_SPLAT);
		aPlayHelmSound = false;
		aPlaySplatSound = false;
	}
	else if (mProjectileType == ProjectileType::PROJECTILE_BUTTER)
	{
		mApp->PlayFoley(FoleyType::FOLEY_BUTTER);
		aPlaySplatSound = false;
	}
	else if (mProjectileType == ProjectileType::PROJECTILE_FIREBALL && IsSplashDamage(theZombie))
	{
		mApp->PlayFoley(FoleyType::FOLEY_IGNITE);
		aPlayHelmSound = false;
		aPlaySplatSound = false;
	}

	else if (mProjectileType == ProjectileType::PROJECTILE_MELON || mProjectileType == ProjectileType::PROJECTILE_WINTERMELON)
	{
		mApp->PlayFoley(FoleyType::FOLEY_MELONIMPACT);
		aPlaySplatSound = false;
	}



	if (aPlayHelmSound && theZombie)
	{
		if (theZombie->mHelmType == HELMTYPE_PAIL)
		{
			mApp->PlayFoley(FoleyType::FOLEY_SHIELD_HIT);
			aPlaySplatSound = false;
		}
		else if (theZombie->mHelmType == HELMTYPE_TRAFFIC_CONE || theZombie->mHelmType == HELMTYPE_DIGGER || theZombie->mHelmType == HELMTYPE_FOOTBALL)  // 测试版的行号表显示测试版这里是三个 else if（1020、1024、1028 行，各自一句 PlayFoley）；照那样写，测试版模式的机器码不变，但编 1051 时这个函数会多 16 个位元组（三个分支没有并回一份），所以这里写成一个条件
		{








			mApp->PlayFoley(FoleyType::FOLEY_PLASTIC_HIT);
		}
	}

	if (aPlaySplatSound)
	{
		mApp->PlayFoley(FoleyType::FOLEY_SPLAT);
	}
}

void Projectile::DoImpact(Zombie* theZombie)  //0x46E000
{
	PlayImpactSound(theZombie);

	if (IsSplashDamage(theZombie))
	{
		if (mProjectileType == ProjectileType::PROJECTILE_FIREBALL && theZombie)
		{
			theZombie->RemoveColdEffects();
		}

		DoSplashDamage(theZombie);
	}
	else if (theZombie)
	{
		const ProjectileDefinition& aProjectileDef = GetProjectileDef();
		unsigned int aDamageFlags = GetDamageFlags(theZombie);
		theZombie->TakeDamage(aProjectileDef.mDamage, aDamageFlags);
	}

	float aLastPosX = mPosX - mVelX;
	// [1051] 原为各支各写 mRenderOrder + 1。原版 46E083 mov ebx,[edi+20h] / 46E08C add ebx,1 在判断类型之前：先存区域变数
	int aRenderPosition = mRenderOrder + 1;
	float aLastPosY = mPosY + mPosZ - mVelY - mVelZ;
	ParticleEffect aEffect = ParticleEffect::PARTICLE_NONE;
	float aSplatPosX = mPosX + 12.0f;
	float aSplatPosY = mPosY + 12.0f;
	if (mProjectileType == ProjectileType::PROJECTILE_MELON)
	{
		mApp->AddTodParticle(aLastPosX + 30.0f, aLastPosY + 30.0f, aRenderPosition, ParticleEffect::PARTICLE_MELONSPLASH);
	}
	else if (mProjectileType == ProjectileType::PROJECTILE_WINTERMELON)
	{
		mApp->AddTodParticle(aLastPosX + 30.0f, aLastPosY + 30.0f, aRenderPosition, ParticleEffect::PARTICLE_WINTERMELON);
	}
	else if (mProjectileType == ProjectileType::PROJECTILE_COBBIG)
	{
		int aRenderOrder = Board::MakeRenderOrder(RenderLayer::RENDER_LAYER_GROUND, mCobTargetRow, 2);
		mApp->AddTodParticle(mPosX + 80.0f, mPosY + 40.0f, aRenderOrder, ParticleEffect::PARTICLE_BLASTMARK);
		mApp->AddTodParticle(mPosX + 80.0f, mPosY + 40.0f, aRenderPosition, ParticleEffect::PARTICLE_POPCORNSPLASH);
		mApp->PlaySample(SOUND_DOOMSHROOM);
		mBoard->ShakeBoard(3, -4);
	}
	else if (mProjectileType == ProjectileType::PROJECTILE_PEA)
	{
		aSplatPosX -= 15.0f;
		aEffect = ParticleEffect::PARTICLE_PEA_SPLAT;
	}
	else if (mProjectileType == ProjectileType::PROJECTILE_SNOWPEA)
	{
		aSplatPosX -= 15.0f;
		aEffect = ParticleEffect::PARTICLE_SNOWPEA_SPLAT;
	}
	else if (mProjectileType == ProjectileType::PROJECTILE_FIREBALL)
	{
		if (IsSplashDamage(theZombie))
		{
			Reanimation* aFireReanim = mApp->AddReanimation(mPosX + 38.0f, mPosY - 20.0f, aRenderPosition, ReanimationType::REANIM_JALAPENO_FIRE);
			aFireReanim->mAnimTime = 0.25f;
			aFireReanim->mAnimRate = 24.0f;
			aFireReanim->OverrideScale(0.7f, 0.4f);
		}
	}
	else if (mProjectileType == ProjectileType::PROJECTILE_STAR)
	{
		aEffect = ParticleEffect::PARTICLE_STAR_SPLAT;
	}
	else if (mProjectileType == ProjectileType::PROJECTILE_PUFF)
	{
		aSplatPosX -= 20.0f;
		aEffect = ParticleEffect::PARTICLE_PUFF_SPLAT;
	}
	else if (mProjectileType == ProjectileType::PROJECTILE_CABBAGE)
	{
		aSplatPosX = aLastPosX - 38.0f;
		aSplatPosY = aLastPosY + 23.0f;
		aEffect = ParticleEffect::PARTICLE_CABBAGE_SPLAT;
	}
	else if (mProjectileType == ProjectileType::PROJECTILE_BUTTER)
	{
		aSplatPosX = aLastPosX - 20.0f;
		aSplatPosY = aLastPosY + 63.0f;
		aEffect = ParticleEffect::PARTICLE_BUTTER_SPLAT;

		if (theZombie)
		{
			theZombie->ApplyButter();
		}
	}

	if (aEffect != ParticleEffect::PARTICLE_NONE)
	{
		if (theZombie)
		{
			float aPosX = aSplatPosX + 52.0f - theZombie->mX;
			float aPosY = aSplatPosY - theZombie->mY;
			if (theZombie->mZombiePhase == ZombiePhase::PHASE_SNORKEL_WALKING_IN_POOL || theZombie->mZombiePhase == ZombiePhase::PHASE_DOLPHIN_WALKING_IN_POOL)
			{
				aPosY += 60.0f;
			}
			if (mMotionType == ProjectileMotion::MOTION_BACKWARDS)
			{
				aPosX -= 80.0f;
			}
			else if (mPosX > theZombie->mX + 40 && mMotionType != ProjectileMotion::MOTION_LOBBED)
			{
				aPosX -= 60.0f;
			}

			aPosY = ClampFloat(aPosY, 20.0f, 100.0f);
			theZombie->AddAttachedParticle(aPosX, aPosY, aEffect);
		}
		else
		{
			mApp->AddTodParticle(aSplatPosX, aSplatPosY, aRenderPosition, aEffect);
		}
	}

	Die();
}
























//0x46E460
void Projectile::Update()
{
	mProjectileAge++;
	if (mApp->mGameScene != GameScenes::SCENE_PLAYING && !mBoard->mCutScene->ShouldRunUpsellBoard())
		return;

	int aTime = 20;
	if (mProjectileType == ProjectileType::PROJECTILE_PEA || 
		mProjectileType == ProjectileType::PROJECTILE_SNOWPEA || 
		mProjectileType == ProjectileType::PROJECTILE_CABBAGE || 
		mProjectileType == ProjectileType::PROJECTILE_MELON || 
		mProjectileType == ProjectileType::PROJECTILE_WINTERMELON || 
		mProjectileType == ProjectileType::PROJECTILE_KERNEL || 
		mProjectileType == ProjectileType::PROJECTILE_BUTTER || 
		mProjectileType == ProjectileType::PROJECTILE_COBBIG || 
		mProjectileType == ProjectileType::PROJECTILE_ZOMBIE_PEA)  // [1051] 原版清单里没有 PROJECTILE_SPIKE
	{
		aTime = 0;
	}
	if (mProjectileAge > aTime)
	{
		mRenderOrder = Board::MakeRenderOrder(RenderLayer::RENDER_LAYER_PROJECTILE, mRow, 0);
	}

	if (mClickBackoffCounter > 0)
	{
		mClickBackoffCounter--;
	}
	mRotation += mRotationSpeed;

	UpdateMotion();
	AttachmentUpdateAndMove(mAttachmentID, mPosX, mPosY + mPosZ);
}









//0x46E540
void Projectile::Draw(Graphics* g)
{
	const ProjectileDefinition& aProjectileDef = GetProjectileDef();







	Image* aImage;
	float aScale = 1.0f;
	if (mProjectileType == ProjectileType::PROJECTILE_COBBIG)
	{
		aImage = IMAGE_REANIM_COBCANNON_COB;
		aScale = 0.9f;
	}
	else if (mProjectileType == ProjectileType::PROJECTILE_PEA ||
		mProjectileType == ProjectileType::PROJECTILE_ZOMBIE_PEA)
	{
		aImage = IMAGE_PROJECTILEPEA;
	}
	else if (mProjectileType == ProjectileType::PROJECTILE_SNOWPEA)
	{
		aImage = IMAGE_PROJECTILESNOWPEA;
	}
	else if (mProjectileType == ProjectileType::PROJECTILE_FIREBALL)
	{

		aImage = NULL;
	}
	else if (mProjectileType == ProjectileType::PROJECTILE_SPIKE)
	{
		aImage = IMAGE_PROJECTILECACTUS;
	}
	else if (mProjectileType == ProjectileType::PROJECTILE_STAR)
	{
		aImage = IMAGE_PROJECTILE_STAR;
	}
	else if (mProjectileType == ProjectileType::PROJECTILE_PUFF)
	{
		aImage = IMAGE_PUFFSHROOM_PUFF1;
		aScale = TodAnimateCurveFloat(0, 30, mProjectileAge, 0.3f, 1.0f, TodCurves::CURVE_LINEAR);
	}
	else if (mProjectileType == ProjectileType::PROJECTILE_BASKETBALL)
	{
		aImage = IMAGE_REANIM_ZOMBIE_CATAPULT_BASKETBALL;
		aScale = 1.1f;
	}
	else if (mProjectileType == ProjectileType::PROJECTILE_CABBAGE)
	{
		aImage = IMAGE_REANIM_CABBAGEPULT_CABBAGE;
		aScale = 1.0f;
	}
	else if (mProjectileType == ProjectileType::PROJECTILE_KERNEL)
	{
		aImage = IMAGE_REANIM_CORNPULT_KERNAL;
		aScale = 0.95f;
	}
	else if (mProjectileType == ProjectileType::PROJECTILE_BUTTER)
	{
		aImage = IMAGE_REANIM_CORNPULT_BUTTER;
		aScale = 0.8f;
	}
	else if (mProjectileType == ProjectileType::PROJECTILE_MELON)
	{
		aImage = IMAGE_REANIM_MELONPULT_MELON;
		aScale = 1.0f;
	}
	else if (mProjectileType == ProjectileType::PROJECTILE_WINTERMELON)
	{
		aImage = IMAGE_REANIM_WINTERMELON_PROJECTILE;
		aScale = 1.0f;
	}
	else
	{
		TOD_ASSERT();
	}


	bool aMirror = false;
	if (mMotionType == ProjectileMotion::MOTION_BEE_BACKWARDS)
	{
		aMirror = true;
	}

	if (aImage)
	{
		TOD_ASSERT(aProjectileDef.mImageRow < aImage->mNumRows);
		TOD_ASSERT(mFrame < aImage->mNumCols);

		int aCelWidth = aImage->GetCelWidth();
		int aCelHeight = aImage->GetCelHeight();
		Rect aSrcRect(aCelWidth * mFrame, aCelHeight * aProjectileDef.mImageRow, aCelWidth, aCelHeight);


		if (FloatApproxEqual(mRotation, 0.0f) && FloatApproxEqual(aScale, 1.0f))
		{
			Rect aDestRect(0, 0, aCelWidth, aCelHeight);
			g->DrawImageMirror(aImage, aDestRect, aSrcRect, aMirror);
		}
		else
		{
			float aOffsetX = mPosX + aCelWidth * 0.5f + mBoard->mX;  // [1051] 原为两个变数不含 mBoard->mX／mY、在引数里才加。原版 46E7A6 fild [eax+30h]（Board::mX）/ faddp 之后才 46E7AD fstp， 46E7BF fiadd [eax+34h]（Board::mY）之后才 46E7C6 fstp，所以变数里已经加上了。x87 上少一次舍入到 float（只可能差最后一位）
			float aOffsetY = mPosZ + mPosY + aCelHeight * 0.5f + mBoard->mY;

			SexyTransform2D aTransform;
			TodScaleRotateTransformMatrix(aTransform, aOffsetX, aOffsetY, mRotation, aScale, aScale);

			TodBltMatrix(g, aImage, aTransform, g->mClipRect, Color::White, g->mDrawMode, aSrcRect);
		}
	}

	if (mAttachmentID != AttachmentID::ATTACHMENTID_NULL)
	{
		Graphics theParticleGraphics(*g);
		MakeParentGraphicsFrame(&theParticleGraphics);
		AttachmentDraw(mAttachmentID, &theParticleGraphics, false);
	}
}

void Projectile::DrawShadow(Graphics* g)  //0x46E8C0
{
	int aCelCol = 0;


	float aScale = 1.0f;
	float aStretch = 1.0f;


	float aOffsetX = mPosX - mX;
	float aOffsetY = mPosY - mY;

	int aGridX = mBoard->PixelToGridXKeepOnBoard(mX, mY);
	bool isHighGround = false;
	if (mBoard->mGridSquareType[aGridX][mRow] == GridSquareType::GRIDSQUARE_HIGH_GROUND)
	{
		isHighGround = true;
	}

	if (mOnHighGround && !isHighGround)
	{
		aOffsetY += HIGH_GROUND_HEIGHT;
	}
	else if (!mOnHighGround && isHighGround)
	{
		aOffsetY -= HIGH_GROUND_HEIGHT;
	}

	if (mBoard->StageIsNight())
	{
		aCelCol = 1;
	}

	// [1051] 原为 switch；原版的 Projectile::DrawShadow（46E8C0）里没有跳转表，是照源码顺序逐个比较的 if 链
	if (mProjectileType == ProjectileType::PROJECTILE_PEA || mProjectileType == ProjectileType::PROJECTILE_ZOMBIE_PEA)
	{
		aOffsetX += 3.0f;
	}
	else if (mProjectileType == ProjectileType::PROJECTILE_SNOWPEA)
	{
		aOffsetX += -1.0f;
		aScale = 1.3f;
	}
	else if (mProjectileType == ProjectileType::PROJECTILE_STAR)
	{
		aOffsetX += 7.0f;
	}
	else if (
		mProjectileType == ProjectileType::PROJECTILE_CABBAGE ||
		mProjectileType == ProjectileType::PROJECTILE_KERNEL ||
		mProjectileType == ProjectileType::PROJECTILE_BUTTER ||
		mProjectileType == ProjectileType::PROJECTILE_MELON ||
		mProjectileType == ProjectileType::PROJECTILE_WINTERMELON)
	{
		aOffsetX += 3.0f;
		aOffsetY += 10.0f;
		aScale = 1.6f;
	}
	else if (mProjectileType == ProjectileType::PROJECTILE_PUFF)
	{
		return;
	}







	else if (mProjectileType == ProjectileType::PROJECTILE_COBBIG)
	{
		aScale = 1.0f;
		aStretch = 3.0f;
		aOffsetX += 57.0f;
	}




	else if (mProjectileType == ProjectileType::PROJECTILE_FIREBALL)
	{
		aScale = 1.4f;
	}

	if (mMotionType == ProjectileMotion::MOTION_LOBBED)
	{
		float aHeight = ClampFloat(-mPosZ, 0.0f, 200.0f);
		float aHeightScale = 200.0f / (aHeight + 200.0f);  // [1051] 原为 aScale *= 200.0f / (aHeight + 200.0f);。原版把商先存成 float 再乘（46EAA9 fstp [esp+24h]; 46EAAD fld [esp+24h]）
		aScale *= aHeightScale;
	}

	TodDrawImageCelScaledF(g, IMAGE_PEA_SHADOWS, aOffsetX, (mShadowY - mPosY + aOffsetY), aCelCol, 0, aScale * aStretch, aScale);
}

Projectile::~Projectile()
{
	AttachmentDie(mAttachmentID);
}

//0x46EB20
void Projectile::Die()
{
	mDead = true;

	if (mProjectileType == ProjectileType::PROJECTILE_PUFF || mProjectileType == ProjectileType::PROJECTILE_SNOWPEA)
	{
		AttachmentCrossFade(mAttachmentID, "FadeOut");
		AttachmentDetach(mAttachmentID);
	}
	else
	{
		AttachmentDie(mAttachmentID);
	}
}



































// 原为传回 ProjectileDefinition&（区域参考也没有 const）。测试版 467A10 的修饰名是
//        ?GetProjectileDef@Projectile@@QAEABVProjectileDefinition@@XZ（const&）
const ProjectileDefinition& Projectile::GetProjectileDef()
{
	const ProjectileDefinition& aProjectileDef = gProjectileDefinition[(int)mProjectileType];
	TOD_ASSERT(aProjectileDef.mProjectileType == mProjectileType);
	return aProjectileDef;
}

Rect Projectile::GetProjectileRect()  //0x46EBC0
{
	if (mProjectileType == ProjectileType::PROJECTILE_PEA || 
		mProjectileType == ProjectileType::PROJECTILE_SNOWPEA ||
		mProjectileType == ProjectileType::PROJECTILE_ZOMBIE_PEA)
	{
		return Rect(mX - 15, mY, mWidth + 15, mHeight);
	}







	else if (mProjectileType == ProjectileType::PROJECTILE_COBBIG)
	{

		return Rect(mX + mWidth / 2 - 115, mY + mHeight / 2 - 115, 230, 230);
	}


	else if (mProjectileType == ProjectileType::PROJECTILE_MELON || mProjectileType == ProjectileType::PROJECTILE_WINTERMELON)
	{
		return Rect(mX + 20, mY, 60, mHeight);
	}

	else if (mProjectileType == ProjectileType::PROJECTILE_FIREBALL)
	{
		return Rect(mX, mY, mWidth - 10, mHeight);
	}

	else if (mProjectileType == ProjectileType::PROJECTILE_SPIKE)
	{
		return Rect(mX - 25, mY, mWidth + 25, mHeight);
	}

	return Rect(mX, mY, mWidth, mHeight);
}

















//0x46ECB0
void Projectile::ConvertToFireball(int aGridX)  // 名字照测试版 PDB：theGridX→aGridX
{
	if (mHitTorchwoodGridX == aGridX)
		return;





	mProjectileType = ProjectileType::PROJECTILE_FIREBALL;
	mHitTorchwoodGridX = aGridX;
	mApp->PlayFoley(FoleyType::FOLEY_FIREPEA);

	float aOffsetX = -25.0f;
	float aOffsetY = -25.0f;
	Reanimation* aFirePeaReanim = mApp->AddReanimation(0.0f, 0.0f, 0, ReanimationType::REANIM_FIRE_PEA);

	if (mMotionType == ProjectileMotion::MOTION_BACKWARDS)
	{

		aFirePeaReanim->OverrideScale(-1.0f, 1.0f);
		aOffsetX += 80.0f;
	}

	aFirePeaReanim->SetPosition(mPosX + aOffsetX, mPosY + aOffsetY);
	aFirePeaReanim->mLoopType = ReanimLoopType::REANIM_LOOP;
	aFirePeaReanim->mAnimRate = RandRangeFloat(50.0f, 80.0f);
	AttachReanim(mAttachmentID, aFirePeaReanim, aOffsetX, aOffsetY);
}

void Projectile::ConvertToPea(int aGridX)  //0x46EE00  // 名字照测试版 PDB：theGridX→aGridX
{
	if (mHitTorchwoodGridX == aGridX)
		return;




	AttachmentDie(mAttachmentID);
	mProjectileType = ProjectileType::PROJECTILE_PEA;
	mHitTorchwoodGridX = aGridX;

	mApp->PlayFoley(FoleyType::FOLEY_THROW);
}

// ======== 档尾的说明 ========
// 正文的行大多照测试版的行号表排，有些地方没有空行可放说明：那些说明写在这里，按函数分段，
// 正文原处的行尾有记号。
//
// ---- Projectile::FindCollisionTargetPlant ----
// [1051] 原为 if (重叠 > 8) { if (…) return …; else return …; }（循环体结尾走得到，IteratePlants 调用两份）。
// 原版 46CAD0～46CB57 只有一份 call 41C950：46CB57 jle 46CAD0 直接跳回循环开头，之后 46CB6A jne 46CBC9 两支各自 return
// ——不成立时 continue、循环体最后是无条件的 return
//
// ---- Projectile::IsZombieHitBySplash ----
// 内联的 GetRectOverlap 两个出口各自 test eax,eax / setge al（0x46D36C、0x46D386）。写成 return 比较式时是 xor ecx,ecx / setge cl / mov al,cl，
// 写成 if (比较) return true; return false; 才是 setge al（单档实验如此）
//
// ---- Projectile::DoSplashDamage ----
// [1051] 原为先存进 aSplashDamage 再 max(aSplashDamage, 1)。原版是 max(1, 商)：
//        46D421 idiv ecx / 46D423 mov ebx,1 / 46D428 cmp eax,1 / 46D42B jl / 46D42D mov ebx,eax
// [1051] 被乘数原为 aOriginalDamage。原版 46D3FA lea ecx,[8*ebp] / 46D40D mov edx,ebx / 46D418 mov eax,ebp / imul eax,ecx：
//        aMaxSplashDamageAmount 在 ecx、伤害另外复制进 eax，被乘数直接读 aProjectileDef.mDamage（与 aOriginalDamage 同值）
//
// ---- Projectile::UpdateNormalMotion ----
// [1051] 原为 0.3f - 0.7f * mVelZ * PI * 0.25f。原版 46DB8D～46DB99 fmul qword [-0.7] / fmul qword [PI / 4 的 float 值] / fadd qword [0.3]
// [1051] 原版常数 67A2A8 是 qword 000000806666E6BF（-0.70000004768371582，即 float 0xBF333334 展开成 double），
// 不是 -0.7f（0xBF333333）；十进制 -0.70000005f 最接近的 float 正是 0xBF333334。源码里多半是一个算式
// （例：1.0f - 1.7f、-(0.3f + 0.4f) 折出来都是这个值），看不出是哪一个，这里照值写
