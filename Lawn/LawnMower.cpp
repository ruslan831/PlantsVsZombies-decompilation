#include "Precompile.h"  //  这个档里机器码与测试版 0.9.9.1029 相同的函数照测试版行号表排行（例外：LawnMowerInitialize 从 OverrideScale 起低一行；EnableSuperMower 结尾的 ret 多一笔第 525 行，测试版到第 523 行为止）。增删行数不影响 1051。
#include "Board.h"
#include "Zombie.h"  // 见 Board.h：测试版 LawnMower.obj 有 Zombie.h 的记录
#include "Cutscene.h"
#include "LawnMower.h"
#include "../LawnApp.h"
#include "System/ReanimationLawn.h"
#include "../Sexy.TodLib/TodFoley.h"
#include "../Sexy.TodLib/Reanimator.h"

#define CHOMP_TIME 50













//0x458000
void LawnMower::LawnMowerInitialize(int theRow)
{
    // 原为 mApp、mRow、mPosX、mBoard、mRenderOrder。照测试版 4554F0 的次序：mApp、mBoard、mRow、mRenderOrder、mPosX（mPosX 在 MakeRenderOrder 之后写，下一句的 mPosX + 40.0f 折成常数 -120.0f）
    mApp = (LawnApp*)gSexyAppBase;
    mBoard = mApp->mBoard;
    mRow = theRow;
    mRenderOrder = Board::MakeRenderOrder(RenderLayer::RENDER_LAYER_LAWN_MOWER, theRow, 0);
    mPosX = -160.0f;
    mPosY = mBoard->GetPosYBasedOnRow(mPosX + 40.0f, theRow) + 23.0f;
    mDead = false;
    mMowerState = LawnMowerState::MOWER_READY;
    mVisible = true;
    mChompCounter = 0;
    mRollingInCounter = 0;
    mSquishedCounter = 0;
    mLastPortalX = -1;


    ReanimationType aReanimType;
    if (mBoard->StageHasRoof())
    {
        mMowerType = LawnMowerType::LAWNMOWER_ROOF;
        aReanimType = ReanimationType::REANIM_ROOF_CLEANER;
    }
    else if (mBoard->mPlantRow[mRow] == PlantRowType::PLANTROW_POOL &&
             mApp->mPlayerInfo->mPurchases[(int)StoreItem::STORE_ITEM_POOL_CLEANER])
    {
        mMowerType = LawnMowerType::LAWNMOWER_POOL;
        aReanimType = ReanimationType::REANIM_POOL_CLEANER;
    }
    else
    {
        mMowerType = LawnMowerType::LAWNMOWER_LAWN;
        aReanimType = ReanimationType::REANIM_LAWNMOWER;
    }

    Reanimation* aMowerReanim = mApp->AddReanimation(0.0f, 18.0f, mRenderOrder, aReanimType);

    aMowerReanim->mAnimRate = 0.0f;
    aMowerReanim->mLoopType = ReanimLoopType::REANIM_LOOP;
    aMowerReanim->mIsAttachment = true;
    aMowerReanim->OverrideScale(0.85f, 0.85f);
    mReanimID = mApp->ReanimationGetID(aMowerReanim);

    if (mMowerType == LawnMowerType::LAWNMOWER_LAWN)
    {
        aMowerReanim->SetFramesForLayer("anim_normal");
    }
    else if (mMowerType == LawnMowerType::LAWNMOWER_POOL)
    {
        aMowerReanim->OverrideScale(0.8f, 0.8f);
        aMowerReanim->SetFramesForLayer("anim_land");
        aMowerReanim->SetTruncateDisappearingFrames(NULL, false);
    }

    if (mBoard->mSuperMowerMode)
    {
        if (mMowerType == LawnMowerType::LAWNMOWER_LAWN) EnableSuperMower(true);  // 由测试版看不出这一层 if：内联的 EnableSuperMower 开头就有这个比较（第 517 行）。1051 的比较在呼叫之前（4581C2），458F60 里没有。整个建置里有没有这一层 if 都编成一样（对照建置）
    }
}
void LawnMower::UpdatePool()  //0x4581E0
{
    bool isPoolRange = false;

    if (mPosX > 26.0f && mPosX < 660.0f)
    {
        isPoolRange = true;
    }

    Reanimation* aMowerReanim = mApp->ReanimationGet(mReanimID);





    if (isPoolRange && mMowerHeight == MowerHeight::MOWER_HEIGHT_LAND)
    {
        Reanimation* aSplashReanim = mApp->AddReanimation(mPosX + 0.0f, mPosY + 25.0f, mRenderOrder + 1, ReanimationType::REANIM_SPLASH);
        aSplashReanim->OverrideScale(1.2f, 0.8f);
        mApp->AddTodParticle(mPosX + 0.0f + 50.0f, mPosY + 0.0f + 42.0f, mRenderOrder + 1, ParticleEffect::PARTICLE_PLANTING_POOL);
        mApp->PlayFoley(FoleyType::FOLEY_ZOMBIESPLASH);
        mMowerHeight = MowerHeight::MOWER_HEIGHT_DOWN_TO_POOL;
    }
    else if (mMowerHeight == MowerHeight::MOWER_HEIGHT_DOWN_TO_POOL)
    {
        mAltitude -= 2.0f;

        if (mAltitude <= -28.0f)
        {
            mAltitude = 0.0f;
            mMowerHeight = MowerHeight::MOWER_HEIGHT_IN_POOL;

            aMowerReanim->PlayReanim("anim_water", ReanimLoopType::REANIM_LOOP, 0, 0.0f);
        }
    }
    else if (mMowerHeight == MowerHeight::MOWER_HEIGHT_IN_POOL)
    {
        if (!isPoolRange)
        {
            mAltitude = -28.0f;
            mMowerHeight = MowerHeight::MOWER_HEIGHT_UP_TO_LAND;

            Reanimation* aSplashReanim = mApp->AddReanimation(mPosX + 0.0f, mPosY + 25.0f, mRenderOrder + 1, ReanimationType::REANIM_SPLASH);
            aSplashReanim->OverrideScale(1.2f, 0.8f);
            mApp->AddTodParticle(mPosX + 0.0f + 50.0f, mPosY + 0.0f + 42.0f, mRenderOrder + 1, ParticleEffect::PARTICLE_PLANTING_POOL);
            mApp->PlayFoley(FoleyType::FOLEY_PLANT_WATER);

            aMowerReanim->PlayReanim("anim_land", ReanimLoopType::REANIM_LOOP, 0, 0.0f);
        }
    }
    else if (mMowerHeight == MowerHeight::MOWER_HEIGHT_UP_TO_LAND)
    {
        mAltitude += 2.0f;

        if (mAltitude >= 0.0f)
        {
            mAltitude = 0.0f;
            mMowerHeight = MowerHeight::MOWER_HEIGHT_LAND;
        }
    }

    if (mMowerHeight == MowerHeight::MOWER_HEIGHT_IN_POOL)
    {
        if (aMowerReanim->mLoopType == ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD && aMowerReanim->mLoopCount > 0)
        {

            aMowerReanim->PlayReanim("anim_water", ReanimLoopType::REANIM_LOOP, 10, 35.0f);
        }
    }
}

void LawnMower::MowZombie(Zombie* theZombie)  //0x458540
{
    if (mMowerState == LawnMowerState::MOWER_READY)
    {
        StartMower();
        mChompCounter = 25;
    }
    else if (mMowerState == LawnMowerState::MOWER_TRIGGERED)
    {
        mChompCounter = CHOMP_TIME;
    }

    if (mMowerType == LawnMowerType::LAWNMOWER_POOL)
    {
        mApp->PlayFoley(FoleyType::FOLEY_SHOOP);
        if (mMowerHeight == MowerHeight::MOWER_HEIGHT_IN_POOL)
        {
            Reanimation* aMowerReanim = mApp->ReanimationGet(mReanimID);
            aMowerReanim->PlayReanim("anim_suck", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 10, 35.0f);
        }
        else
        {
            Reanimation* aMowerReanim = mApp->ReanimationGet(mReanimID);
            aMowerReanim->PlayReanim("anim_landsuck", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 10, 35.0f);
        }

        theZombie->DieWithLoot();
    }
    else
    {
        mApp->PlayFoley(FoleyType::FOLEY_SPLAT);
        theZombie->MowDown();
    }
}


void LawnMower::Update()  //0x4586E0
{
    if (mMowerState == LawnMowerState::MOWER_SQUISHED)
    {
        mSquishedCounter--;
        if (mSquishedCounter <= 0)
        {
            Die();
        }
        return;
    }

    if (mMowerState == LawnMowerState::MOWER_ROLLING_IN)
    {
        mRollingInCounter++;
        mPosX = TodAnimateCurveFloat(0, 100, mRollingInCounter, -160.0f, -21.0f, TodCurves::CURVE_EASE_IN_OUT);
        if (mRollingInCounter == 100)
        {
            mMowerState = LawnMowerState::MOWER_READY;
        }
        return;
    }

    if (mApp->mGameScene != GameScenes::SCENE_PLAYING && !mBoard->mCutScene->ShouldRunUpsellBoard())
    {
        return;
    }

    Rect aAttackRect = GetLawnMowerAttackRect();
    for (Zombie* aZombie = NULL; mBoard->IterateZombies(aZombie); )
    {
        if (aZombie->mZombieType == ZombieType::ZOMBIE_BOSS)
            continue;

        if (aZombie->mRow - mRow)
            continue;

        if (aZombie->mZombieType != ZombieType::ZOMBIE_BOSS && 
            aZombie->mRow - mRow == 0 && 
            aZombie->mZombiePhase != ZombiePhase::PHASE_ZOMBIE_MOWERED && 
            !aZombie->IsTangleKelpTarget() && 
            aZombie->EffectedByDamage(127U))
        {
            Rect aZombieRect = aZombie->GetZombieRect();
            int aOverlap = GetRectOverlap(aAttackRect, aZombieRect);
            // [1051] 原为比较式里写 ?:（setne / sub / and）。原版 458875 xor edx,edx / cmp ecx,10h / jne / 45887C mov edx,14h，先设再改写。结果相同
            int aMinOverlap = 0;
            if (aZombie->mZombieType == ZombieType::ZOMBIE_BALLOON)
                aMinOverlap = 20;
            if (aOverlap > aMinOverlap)
            {
                // 蹦极僵尸或已死亡的僵尸不能主动触发小推车
                if (mMowerState != LawnMowerState::MOWER_READY || (aZombie->mZombieType != ZombieType::ZOMBIE_BUNGEE && aZombie->mHasHead))
                {
                    MowZombie(aZombie);
                }
            }
        }
    }

    if (mMowerState != LawnMowerState::MOWER_TRIGGERED && mMowerState != LawnMowerState::MOWER_SQUISHED)
    {
        return;
    }

    float aSpeed = 3.33f;
    if (mMowerType == LawnMowerType::LAWNMOWER_POOL)
    {
        aSpeed = 2.5f;
    }
    if (mChompCounter > 0)
    {
        mChompCounter--;
        aSpeed = TodAnimateCurveFloat(CHOMP_TIME, 0, mChompCounter, aSpeed, 1.0f, TodCurves::CURVE_BOUNCE_SLOW_MIDDLE);
    }
    mPosX += aSpeed;
    mPosY = mBoard->GetPosYBasedOnRow(mPosX + 40.0f, mRow) + 23.0f;

    if (mMowerType == LawnMowerType::LAWNMOWER_POOL)
    {
        UpdatePool();
    }
    if (mMowerType == LawnMowerType::LAWNMOWER_LAWN && mBoard->mPlantRow[mRow] == PlantRowType::PLANTROW_POOL && mPosX > 50.0f)
    {
        Reanimation* aSplashReanim = mApp->AddReanimation(mPosX, mPosY + 25.0f, mRenderOrder + 1, ReanimationType::REANIM_SPLASH);
        aSplashReanim->OverrideScale(1.2f, 0.8f);
        mApp->AddTodParticle(mPosX + 50.0f, mPosY + 67.0f, mRenderOrder + 1, ParticleEffect::PARTICLE_PLANTING_POOL);
        mApp->PlaySample(SOUND_ZOMBIE_ENTERING_WATER);
        mApp->mSoundSystem->StopFoley(FoleyType::FOLEY_LAWNMOWER);
        Die();
    }
    if (mPosX > WIDE_BOARD_WIDTH)
    {
        Die();
    }

    mApp->ReanimationGet(mReanimID)->Update();
}








































//0x458A80
void LawnMower::Draw(Graphics* g)
{
    if (!mVisible)
        return;



    if (mMowerHeight != MowerHeight::MOWER_HEIGHT_UP_TO_LAND && 
        mMowerHeight != MowerHeight::MOWER_HEIGHT_DOWN_TO_POOL && 
        mMowerHeight != MowerHeight::MOWER_HEIGHT_IN_POOL && 
        mMowerState != LawnMowerState::MOWER_SQUISHED)
    {
        int aShadowType = 0;
        float aScaleX = 1.0f;
        float aScaleY = 1.0f;

        if (mBoard->StageIsNight())
        {
            aShadowType = 1;
        }

        float aShadowX = mPosX - 7.0f;
        float aShadowY = mPosY - mAltitude + 47.0f;

        if (mMowerType == LawnMowerType::LAWNMOWER_POOL)
        {
            aShadowX -= 17.0f;
            aShadowY -= 8.0f;
        }

        if (mMowerType == LawnMowerType::LAWNMOWER_ROOF)
        {
            aShadowX -= 9.0f;
            aShadowY -= 36.0f;
            aScaleY = 1.2f;

            if (mMowerState == LawnMowerState::MOWER_TRIGGERED)
            {
                aShadowY += 36.0f;
            }
        }

        if (aShadowType == 0)
        {
            TodDrawImageCelCenterScaledF(g, IMAGE_PLANTSHADOW, aShadowX, aShadowY, 0, aScaleX, aScaleY);
        }
        else
        {
            TodDrawImageCelCenterScaledF(g, IMAGE_PLANTSHADOW2, aShadowX, aShadowY, 0, aScaleX, aScaleY);
        }
    }

    Graphics aMowerGraphics(*g);

    aMowerGraphics.mTransX += mPosX + 6.0f;
    aMowerGraphics.mTransY += mPosY - mAltitude;

    if (mMowerType == LawnMowerType::LAWNMOWER_POOL)
    {
        if (mMowerState == LawnMowerState::MOWER_TRIGGERED)
        {
            aMowerGraphics.mTransY -= 7.0f;
            aMowerGraphics.mTransX -= 10.0f;
        }
        else
        {
            aMowerGraphics.mTransY -= 33.0f;
        }

        if (mMowerHeight == MowerHeight::MOWER_HEIGHT_UP_TO_LAND || mMowerHeight == MowerHeight::MOWER_HEIGHT_DOWN_TO_POOL)
        {
            aMowerGraphics.SetClipRect(-50, -50, 150, 132 + mAltitude);
        }
    }
    else if (mMowerType == LawnMowerType::LAWNMOWER_ROOF)
    {
        if (mMowerState == LawnMowerState::MOWER_TRIGGERED)
        {
            aMowerGraphics.mTransY -= 4.0f;
            aMowerGraphics.mTransX -= 10.0f;
        }
        else
        {
            aMowerGraphics.mTransY -= 40.0f;
        }
    }











    if (mMowerState == LawnMowerState::MOWER_TRIGGERED || mMowerState == LawnMowerState::MOWER_SQUISHED)
    {
        Reanimation* aMowerReanim = mApp->ReanimationGet(mReanimID);
        aMowerReanim->Draw(&aMowerGraphics);
    }
    else
    {
        LawnMowerType aMowerType = mMowerType;

        if (mMowerType == LawnMowerType::LAWNMOWER_LAWN && mBoard->mSuperMowerMode)
        {
            aMowerType = LawnMowerType::LAWNMOWER_SUPER_MOWER;
        }

        mApp->mReanimatorCache->DrawCachedMower(&aMowerGraphics, 0.0f, 19.0f, aMowerType);
    }
}

void LawnMower::Die()  //0x458D10
{
    mDead = true;
    mApp->RemoveReanimation(mReanimID);

    if (mBoard->mBonusLawnMowersRemaining > 0 && !mBoard->HasLevelAwardDropped())
    {
        LawnMower* aLawnMower = mBoard->mLawnMowers.DataArrayAlloc();
        aLawnMower->LawnMowerInitialize(mRow);
        aLawnMower->mMowerState = LawnMowerState::MOWER_ROLLING_IN;
        mBoard->mBonusLawnMowersRemaining--;
    }
}

void LawnMower::StartMower()  //0x458DA0
{
    if (mMowerState == LawnMowerState::MOWER_TRIGGERED)
    {
        return;
    }

    Reanimation* aMowerReanim = mApp->ReanimationGet(mReanimID);

    if (mMowerType == LawnMowerType::LAWNMOWER_POOL)
    {
        aMowerReanim->mAnimRate = 35.0f;
        mApp->PlayFoley(FoleyType::FOLEY_POOL_CLEANER);
    }
    else
    {
        aMowerReanim->mAnimRate = 70.0f;
        mApp->PlayFoley(FoleyType::FOLEY_LAWNMOWER);
    }

    mBoard->mWaveRowGotLawnMowered[mRow] = mBoard->mCurrentWave;
    mBoard->mTriggeredLawnMowers++;

    mMowerState = LawnMowerState::MOWER_TRIGGERED;













}

Rect LawnMower::GetLawnMowerAttackRect()
{
    return Rect(mPosX, mPosY, 50, 80);
}

void LawnMower::SquishMower()  //0x458EB0
{
    Reanimation* aMowerReanim = mApp->ReanimationGet(mReanimID);
    aMowerReanim->OverrideScale(0.85f, 0.22f);
    aMowerReanim->SetPosition(-11.0f, 65.0f);
    mMowerState = LawnMowerState::MOWER_SQUISHED;
    mSquishedCounter = 500;
    mApp->PlayFoley(FoleyType::FOLEY_SQUISH);
}

void LawnMower::EnableSuperMower(bool theEnable)  //0x458F60
{
    if (mMowerType == LawnMowerType::LAWNMOWER_LAWN)
    {



        Reanimation* aMowerReanim = mApp->ReanimationGet(mReanimID);
        aMowerReanim->SetFramesForLayer("anim_tricked");
    }
}
