#include "Precompile.h"   
#include "Coin.h"
#include "Board.h"
#include "Cutscene.h"
#include "ZenGarden.h"
#include "Challenge.h"
#include "../LawnApp.h"
#include "SeedPacket.h"
#include "CursorObject.h"
#include "../Resources.h"
#include "MessageWidget.h"
#include "../GameConstants.h"
#include "System/PlayerInfo.h"
#include "../Sexy.TodLib/TodFoley.h"
#include "../Sexy.TodLib/TodDebug.h"
#include "../Sexy.TodLib/Reanimator.h"
#include "../Sexy.TodLib/Attachment.h"
#include "../SexyAppFramework/memmgr.h"  // 测试版这个单元的来源档清单有 memmgr.h；位置是推测的（放在引入区最后）

// 上游有空的 Coin::Coin() { }；这里用隐含的建构函数（Coin.h 也没有声明）：测试版 map 有 ??1Coin（4302C0，Coin.obj）没有 ??0Coin，
//        DataArray<Coin>::DataArrayAlloc（40D070）memset 之后直接 call ??0GameObject；1051 没有独立的函数体（都内联）。VC8 的 new (p) T() 不因此把成员清零
//        （小型 LTCG 实验里两种写法的 DataArrayAlloc 逐条相同），而且 DataArrayAlloc 先 memset 过，行为不变

// 这个档里成段的空行是为了照测试版的行号表排行。TOD_ASSERT 把 __LINE__ 推进 TodAssertFailed 的参数，所以断言的行号是测试版机器码的一部分（CoinInitialize 的一个、Collect 的四个断言没有对上：测试版第 346、1100、1110、1120、1213 行）；没有断言的函数只有一部分照测试版行号表的起始行排。机器码与测试版 0.9.9.1029 相同的函数，函数里各句的间隔也照测试版的行号表（GetColor、Die、UpdateFade 除外；行号本身不一定相同，IsMoney、IsSun、ScoreCoin 等七个函数整个平移）。增删行数只会让测试版模式的比对多出行号的差别，不影响 1051。

const int PRESENT_OFFSET_Y = 20;


//0x42FF60
void Coin::CoinInitialize(int theX, int theY, CoinType theCoinType, CoinMotion theCoinMotion)
{
	mPosX = theX;
	mPosY = theY;
	mType = theCoinType;
	mCollectionDistance = 0.0f;
	mDead = false;
	mWidth = 60;
	mHeight = 60;
	mDisappearCounter = 0;
	mIsBeingCollected = false;
	mFadeCount = 0;
	mCoinMotion = theCoinMotion;
	mCoinAge = 0;
	mAttachmentID = AttachmentID::ATTACHMENTID_NULL;
	mRenderOrder = Board::MakeRenderOrder(RenderLayer::RENDER_LAYER_COIN_BANK, 0, 1);
    mScale = 1.0f;
	mUsableSeedType = SeedType::SEED_NONE;
	mNeedsBouncyArrow = false;
	mHasBouncyArrow = false;
	mHitGround = false;
	mTimesDropped = 0;
	mPottedPlantSpec.InitializePottedPlant(SeedType::SEED_NONE);

    if (IsSun())
    {
        float aPosX = mWidth * 0.5f;
        float aPosY = mHeight * 0.5f;
        Reanimation* aSunReanim = mApp->AddReanimation(0.0f, 0.0f, 0, ReanimationType::REANIM_SUN);
        aSunReanim->SetPosition(mPosX + aPosX, mPosY + aPosY);
        aSunReanim->mLoopType = ReanimLoopType::REANIM_LOOP;
        aSunReanim->mAnimRate = 6.0f;
        AttachReanim(mAttachmentID, aSunReanim, aPosX, aPosY);
    }
    else if (mType == CoinType::COIN_SILVER)
    {
        mPosX -= 10.0f;
        mPosY -= 8.0f;

        float aPosX = 9.0f;
        float aPosY = 9.0f;
        Reanimation* aCoinReanim = mApp->AddReanimation(0.0f, 0.0f, 0, ReanimationType::REANIM_COIN_SILVER);
        aCoinReanim->SetPosition(mPosX + aPosX, mPosY + aPosY);
        aCoinReanim->mLoopType = ReanimLoopType::REANIM_LOOP;
        // [1051] 原为 RandRangeFloat(0.0f, 0.99f)（内联之后多出 fld qword ptr [0.99] / fsub qword ptr [0.0] / fstp / fld … fadd qword ptr [0.0]）。
        //        原版直接把 0.99f 传给 Rand(float)：430111 fld dword ptr [679B1C] / fstp [esp] / call 5AF410（金币 4301C0 相同；整个函数没有加减 0.0 的指令）。
        //        与 Zombie::LoadReanim是同一种写法。结果相同（只差 +0.0 的那一步）。这个函数里三处相同。
        aCoinReanim->mAnimTime = Rand(0.99f);
        aCoinReanim->mAnimRate *= RandRangeFloat(0.6f, 1.0f);
        AttachReanim(mAttachmentID, aCoinReanim, aPosX, aPosY);
    }
    else if (mType == CoinType::COIN_GOLD)
    {
        mPosX -= 10.0f;
        mPosY -= 8.0f;

        float aPosX = 9.0f;
        float aPosY = 9.0f;
        Reanimation* aCoinReanim = mApp->AddReanimation(0.0f, 0.0f, 0, ReanimationType::REANIM_COIN_GOLD);
        aCoinReanim->SetPosition(mPosX + aPosX, mPosY + aPosY);
        aCoinReanim->mLoopType = ReanimLoopType::REANIM_LOOP;
        aCoinReanim->mAnimTime = Rand(0.99f);
        aCoinReanim->mAnimRate *= RandRangeFloat(0.6f, 1.0f);
        AttachReanim(mAttachmentID, aCoinReanim, aPosX, aPosY);
    }
    else if (mType == CoinType::COIN_DIAMOND)
    {
        mPosX -= 15.0f;
        mPosY -= 15.0f;

        float aPosX = -3.0f;
        float aPosY = 4.0f;
        Reanimation* aCoinReanim = mApp->AddReanimation(0.0f, 0.0f, 0, ReanimationType::REANIM_DIAMOND);
        aCoinReanim->SetPosition(mPosX + aPosX, mPosY + aPosY);
        aCoinReanim->mLoopType = ReanimLoopType::REANIM_LOOP;
        aCoinReanim->mAnimTime = Rand(0.99f);
        aCoinReanim->mAnimRate = RandRangeFloat(50.0f, 80.0f);
        AttachReanim(mAttachmentID, aCoinReanim, aPosX, aPosY);
    }

    if (mApp->IsStormyNightLevel())
    {
        mRenderOrder = Board::MakeRenderOrder(RenderLayer::RENDER_LAYER_ABOVE_UI, 0, 0);
    }

    if (mType == CoinType::COIN_FINAL_SEED_PACKET)
    {
        mWidth = IMAGE_SEEDS->GetCelWidth();
        mHeight = IMAGE_SEEDS->GetCelHeight();
        mRenderOrder = Board::MakeRenderOrder(RenderLayer::RENDER_LAYER_ABOVE_UI, 0, 0);
    }
    else if (mType == CoinType::COIN_TROPHY)
    {
        mWidth = IMAGE_TROPHY->GetCelWidth();
        mHeight = IMAGE_TROPHY->GetCelHeight();
        mRenderOrder = Board::MakeRenderOrder(RenderLayer::RENDER_LAYER_ABOVE_UI, 0, 0);
    }
    else if (mType == CoinType::COIN_AWARD_SILVER_SUNFLOWER || mType == CoinType::COIN_AWARD_GOLD_SUNFLOWER)
    {
        mWidth = IMAGE_SUNFLOWER_TROPHY->GetCelWidth();
        mHeight = IMAGE_SUNFLOWER_TROPHY->GetCelHeight();
        mRenderOrder = Board::MakeRenderOrder(RenderLayer::RENDER_LAYER_ABOVE_UI, 0, 0);
    }
    else if (mType == CoinType::COIN_SHOVEL)
    {
        mWidth = IMAGE_SHOVEL->GetCelWidth();
        mHeight = IMAGE_SHOVEL->GetCelHeight();
        mRenderOrder = Board::MakeRenderOrder(RenderLayer::RENDER_LAYER_ABOVE_UI, 0, 0);
    }
    else if (mType == CoinType::COIN_CARKEYS)
    {
        mWidth = IMAGE_CARKEYS->GetCelWidth();
        mHeight = IMAGE_CARKEYS->GetCelHeight();
        mRenderOrder = Board::MakeRenderOrder(RenderLayer::RENDER_LAYER_ABOVE_UI, 0, 0);
    }
    else if (mType == CoinType::COIN_ALMANAC)
    {
        mWidth = IMAGE_ALMANAC->GetCelWidth();
        mHeight = IMAGE_ALMANAC->GetCelHeight();
        mRenderOrder = Board::MakeRenderOrder(RenderLayer::RENDER_LAYER_ABOVE_UI, 0, 0);
    }
    else if (mType == CoinType::COIN_VASE)
    {
        mWidth = IMAGE_SCARY_POT->GetCelWidth();
        mHeight = IMAGE_SCARY_POT->GetCelHeight();
        mRenderOrder = Board::MakeRenderOrder(RenderLayer::RENDER_LAYER_ABOVE_UI, 0, 0);
    }
    else if (mType == CoinType::COIN_WATERING_CAN)
    {
        mWidth = IMAGE_WATERINGCAN->GetCelWidth();
        mHeight = IMAGE_WATERINGCAN->GetCelHeight();
        mRenderOrder = Board::MakeRenderOrder(RenderLayer::RENDER_LAYER_ABOVE_UI, 0, 0);
    }
    else if (mType == CoinType::COIN_TACO)
    {
        mWidth = IMAGE_TACO->GetCelWidth();
        mHeight = IMAGE_TACO->GetCelHeight();
        mRenderOrder = Board::MakeRenderOrder(RenderLayer::RENDER_LAYER_ABOVE_UI, 0, 0);
    }
    else if (mType == CoinType::COIN_NOTE)
    {
        mWidth = IMAGE_ZOMBIE_NOTE_SMALL->GetCelWidth();
        mHeight = IMAGE_ZOMBIE_NOTE_SMALL->GetCelHeight();
        mRenderOrder = Board::MakeRenderOrder(RenderLayer::RENDER_LAYER_ABOVE_UI, 0, 0);
    }
    else if (mType == CoinType::COIN_USABLE_SEED_PACKET)
    {
        mWidth = IMAGE_SEEDS->GetCelWidth();
        mHeight = IMAGE_SEEDS->GetCelHeight();
        mRenderOrder = RenderLayer::RENDER_LAYER_FOG + 2;
    }
    else if (mType == CoinType::COIN_PRESENT_PLANT || mType == CoinType::COIN_AWARD_PRESENT)
    {
        TOD_ASSERT(mBoard);

        mWidth = IMAGE_PRESENT->GetCelWidth();
        mHeight = IMAGE_PRESENT->GetCelHeight();
        if (mApp->IsSurvivalEndless(mApp->mGameMode) || mApp->IsEndlessIZombie(mApp->mGameMode) || mApp->IsEndlessScaryPotter(mApp->mGameMode))
        {
            SeedType aSeedType = mApp->mZenGarden->PickRandomSeedType();
            mPottedPlantSpec.InitializePottedPlant(aSeedType);
        }
        else if (mBoard->mBackground == BackgroundType::BACKGROUND_1_DAY)
        {
            SeedType aSeedList[] = {
                SeedType::SEED_PEASHOOTER,
                SeedType::SEED_SUNFLOWER,
                SeedType::SEED_CHERRYBOMB,
                SeedType::SEED_WALLNUT,
                SeedType::SEED_REPEATER,
                SeedType::SEED_POTATOMINE,
                SeedType::SEED_SNOWPEA,
                SeedType::SEED_CHOMPER
            };

            SeedType aSeedType = (SeedType)TodPickFromArray((int*)aSeedList, LENGTH(aSeedList));
            mPottedPlantSpec.InitializePottedPlant(aSeedType);
        }
        else if (mBoard->mBackground == BackgroundType::BACKGROUND_2_NIGHT)
        {
            SeedType aSeedList[] = {
                SeedType::SEED_PUFFSHROOM,
                SeedType::SEED_SUNSHROOM,
                SeedType::SEED_FUMESHROOM,
                SeedType::SEED_GRAVEBUSTER,
                SeedType::SEED_HYPNOSHROOM,
                SeedType::SEED_SCAREDYSHROOM,
                SeedType::SEED_ICESHROOM,
                SeedType::SEED_DOOMSHROOM
            };

            SeedType aSeedType = (SeedType)TodPickFromArray((int*)aSeedList, LENGTH(aSeedList));
            mPottedPlantSpec.InitializePottedPlant(aSeedType);
        }
        else if (mBoard->mBackground == BackgroundType::BACKGROUND_3_POOL)
        {
            SeedType aSeedList[] = {
                SeedType::SEED_LILYPAD,
                SeedType::SEED_SQUASH,
                SeedType::SEED_THREEPEATER,
                SeedType::SEED_TANGLEKELP,
                SeedType::SEED_JALAPENO,
                SeedType::SEED_SPIKEWEED,
                SeedType::SEED_TORCHWOOD,
                SeedType::SEED_TALLNUT
            };

            SeedType aSeedType = (SeedType)TodPickFromArray((int*)aSeedList, LENGTH(aSeedList));
            mPottedPlantSpec.InitializePottedPlant(aSeedType);
        }
        else if (mBoard->mBackground == BackgroundType::BACKGROUND_4_FOG)
        {
            SeedType aSeedList[] = {
                SeedType::SEED_SEASHROOM,
                SeedType::SEED_PLANTERN,
                SeedType::SEED_CACTUS,
                SeedType::SEED_BLOVER,
                SeedType::SEED_SPLITPEA,
                SeedType::SEED_STARFRUIT,
                SeedType::SEED_PUMPKINSHELL,
                SeedType::SEED_MAGNETSHROOM
            };

            SeedType aSeedType = (SeedType)TodPickFromArray((int*)aSeedList, LENGTH(aSeedList));
            mPottedPlantSpec.InitializePottedPlant(aSeedType);
        }
        else if (mBoard->mBackground == BackgroundType::BACKGROUND_5_ROOF)
        {
            SeedType aSeedList[] = {
                SeedType::SEED_CABBAGEPULT,
                SeedType::SEED_KERNELPULT,
                SeedType::SEED_INSTANT_COFFEE,
                SeedType::SEED_GARLIC,
                SeedType::SEED_UMBRELLA,
                SeedType::SEED_MELONPULT
            };

            SeedType aSeedType = (SeedType)TodPickFromArray((int*)aSeedList, LENGTH(aSeedList));
            mPottedPlantSpec.InitializePottedPlant(aSeedType);
        }
        else
        {
            SeedType aSeedType = mApp->mZenGarden->PickRandomSeedType();
            mPottedPlantSpec.InitializePottedPlant(aSeedType);
        }
    }
    else if (mType == CoinType::COIN_AWARD_MONEY_BAG || mType == CoinType::COIN_AWARD_BAG_DIAMOND)
    {
        mWidth = IMAGE_MONEYBAG->GetCelWidth();
        mHeight = IMAGE_MONEYBAG->GetCelHeight();
        mRenderOrder = Board::MakeRenderOrder(RenderLayer::RENDER_LAYER_ABOVE_UI, 0, 0);
    }
    else if (mType == CoinType::COIN_CHOCOLATE || mType == CoinType::COIN_AWARD_CHOCOLATE)
    {
        mWidth = IMAGE_CHOCOLATE->GetCelWidth();
        mHeight = IMAGE_CHOCOLATE->GetCelHeight();
        mRenderOrder = Board::MakeRenderOrder(RenderLayer::RENDER_LAYER_ABOVE_UI, 0, 0);
    }
    else if (IsPresentWithAdvice())
    {
        mWidth = IMAGE_PRESENT->GetCelWidth();
        mHeight = IMAGE_PRESENT->GetCelHeight();
        mRenderOrder = Board::MakeRenderOrder(RenderLayer::RENDER_LAYER_ABOVE_UI, 0, 0);
    }

    switch (mCoinMotion)
    {
    case CoinMotion::COIN_MOTION_FROM_SKY:
        mVelY = 0.67f;
        mVelX = 0.0f;
        mGroundY = Rand(250) + 300;
        break;

    case CoinMotion::COIN_MOTION_FROM_SKY_SLOW:
        mVelY = 0.33f;
        mVelX = 0.0f;
        mGroundY = Rand(250) + 300;
        break;

    case CoinMotion::COIN_MOTION_FROM_PLANT:
        mVelY = -1.7f - Rand(1.7f);  // [1051] 这一段与下一段的四处原为 RandRangeFloat(0.0f, x)（没有内联，call RandRangeFloat 511CB0、两个参数）。原版 430733 fld dword ptr [1.7f] / push ecx / fstp [esp] / call 5AF410（Rand(float)，一个参数）
        mVelX = -0.4f + Rand(0.8f);
        mGroundY = mPosY + 15 + Rand(20);
        mScale = 0.4f;
        break;

    case CoinMotion::COIN_MOTION_COIN:
        mVelY = -3.0f - Rand(2.0f);
        mVelX = -0.5f + Rand(1.0f);
        mGroundY = mPosY + 45 + Rand(20);
        if (mGroundY > 521)
        {
            mGroundY = 521;
        }
        if (mGroundY < 80)
        {
            mGroundY = 80;
        }
        if (mType == CoinType::COIN_AWARD_SILVER_SUNFLOWER || mType == CoinType::COIN_AWARD_GOLD_SUNFLOWER)
        {
            mPosY -= 100.0f;
            mGroundY = mPosY + 45.0f;
            if (mGroundY > 400)
            {
                mGroundY = 400;
            }
        }
        if (mType == CoinType::COIN_FINAL_SEED_PACKET || 
            mType == CoinType::COIN_USABLE_SEED_PACKET || 
            mType == CoinType::COIN_TROPHY || 
            mType == CoinType::COIN_SHOVEL || 
            mType == CoinType::COIN_CARKEYS || 
            mType == CoinType::COIN_ALMANAC || 
            mType == CoinType::COIN_VASE || 
            mType == CoinType::COIN_WATERING_CAN || 
            mType == CoinType::COIN_TACO || 
            mType == CoinType::COIN_NOTE)
        {
            mGroundY -= 30;
        }
        break;

    case CoinMotion::COIN_MOTION_FROM_BOSS:  // [1051] 上游写在 FROM_PRESENT 之后。原版各 case 的函数体依次是 COIN、FROM_BOSS（43087F）、LAWNMOWER_COIN（4308C4）、FROM_PRESENT（4308DC，直落到 switch 之后），照这个次序写（写在最后时它的 mov [ebp+48h],eax 和 FROM_SKY 两支的合并）。结果相同
        mVelY = -5.0f;
        mVelX = -3.0f;
        mPosX = 750.0f;
        if (mType == CoinType::COIN_AWARD_SILVER_SUNFLOWER)  // [1051] 原为 mPosY = … ? 130.0f : 245.0f。原版 4308A0／4308A8 两支各 fld 常数、4308AE fstp [ebp+28h] 直接存进 mPosY，再 fld 读回来算 mGroundY； ?: 的写法多经一次堆栈暂存值（fstp [esp+34h] / fld [esp+34h] / fst）。两个常数都能用 float 精确表示，结果相同
        {
            mPosY = 130.0f;
        }
        else
        {
            mPosY = 245.0f;
        }
        mGroundY = mPosY + 40;
        break;

    case CoinMotion::COIN_MOTION_LAWNMOWER_COIN:
        mVelY = 0.0f;
        mVelX = 0.0f;
        mGroundY = 600;
        Collect();
        break;

    case CoinMotion::COIN_MOTION_FROM_PRESENT:
        mVelY = 0.0f;
        mVelX = 0.0f;
        mGroundY = 600;
        mRenderOrder = Board::MakeRenderOrder(RenderLayer::RENDER_LAYER_ABOVE_UI, 0, 1);
        break;

    default:
        TOD_ASSERT();
        break;
    }
    float aScale;
    if (mType == CoinType::COIN_SMALLSUN)
    {
        aScale = 0.5f;
    }
    else if (mType == CoinType::COIN_LARGESUN)
    {
        aScale = 2.0f;
    }
    else
    {
        aScale = 1.0f;
    }
    mScale *= aScale;
    if (CoinGetsBouncyArrow())
    {
        mNeedsBouncyArrow = true;
    }
    if (mCoinMotion != CoinMotion::COIN_MOTION_FROM_PRESENT)
    {
        PlayLaunchSound();
    }
}
bool Coin::IsMoney(CoinType theType)
{
    if (theType == CoinType::COIN_SILVER || theType == CoinType::COIN_GOLD || theType == CoinType::COIN_DIAMOND)  // 这个函数原本是完全没有的，但是由于在 Board 中涉及到，并且感觉能在需要添加新钱币种类的时候提供方便，所以就留下来了
        return true;
    return false;
}
bool Coin::IsMoney()  //0x430970
{
    if (mType == CoinType::COIN_SILVER || mType == CoinType::COIN_GOLD || mType == CoinType::COIN_DIAMOND)  // 原为 return IsMoney(mType);（呼叫上面那个原版没有的静态函数）。测试版 430050 的行号：364 三个比较、366 return true、 370 return false、372 }＝函数体自己写判断，if／else 各有大括号（独立的函数体两种写法相同）
    {
        return true;
    }
    else
    {
        return false;
    }
}
bool Coin::IsSun()  //0x430990
{
    if (mType == CoinType::COIN_SUN || mType == CoinType::COIN_SMALLSUN || mType == CoinType::COIN_LARGESUN)
    {
        return true;
    }


    return false;

}
bool Coin::IsPresentWithAdvice()  //0x4309B0
{
    if (mType == CoinType::COIN_PRESENT_MINIGAMES || mType == CoinType::COIN_PRESENT_PUZZLE_MODE || mType == CoinType::COIN_PRESENT_SURVIVAL_MODE)
        return true;
    return false;
}
void Coin::ScoreCoin()  //0x4309D0
{
    Die();

    if (IsSun())
    {
        int aSunValue = GetSunValue();
        mBoard->AddSunMoney(aSunValue);
    }
    else if (IsMoney())
    {
        int aCoinValue = Coin::GetCoinValue(mType);
        mApp->mPlayerInfo->AddCoins(aCoinValue);

        if (mBoard)
        {
            mBoard->mCoinsCollected += aCoinValue;
        }
    }

    if (mType == CoinType::COIN_DIAMOND && mBoard)
    {
        mBoard->mDiamondsCollected++;
    }
}
void Coin::UpdateFade()
{


    if (!mApp->IsEndlessIZombie(mApp->mGameMode) && !mApp->IsEndlessScaryPotter(mApp->mGameMode) && mType != CoinType::COIN_NOTE)
    {

        if (IsLevelAward())
        {
            return;
        }
    }
    mFadeCount--;
    if (mFadeCount == 0)
    {
        Die();
    }
}
void Coin::UpdateFall()  //0x430AC0
{
    if (mCoinMotion == CoinMotion::COIN_MOTION_FROM_PRESENT)
    {
        mPosX += mVelX;
        mPosY += mVelY;
        mVelX *= 0.95f;
        mVelY *= 0.95f;
        if (mCoinAge >= 80)
        {
            Collect();
        }
    }
    else if (mPosY + mVelY < mGroundY)
    {
        mPosY += mVelY;
        if (mCoinMotion == CoinMotion::COIN_MOTION_FROM_PLANT)
        {
            mVelY += 0.09f;
        }
        else if (mCoinMotion == CoinMotion::COIN_MOTION_COIN || mCoinMotion == CoinMotion::COIN_MOTION_FROM_BOSS)
        {
            mVelY += 0.15f;
        }

        mPosX += mVelX;
        if (mPosX > BOARD_WIDTH - mWidth && mCoinMotion != CoinMotion::COIN_MOTION_FROM_BOSS)
        {
            mPosX = BOARD_WIDTH - mWidth;
            mVelX = -0.4f - Rand(0.4f);  // [1051] 这里与下面那一句原为 RandRangeFloat(0.0f, 0.4f)。原版 430B88 push ecx / fstp [esp] / call 5AF410（Rand(float)）
        }
        else if (mPosX < 0.0f)
        {
            mPosX = 0.0f;
            mVelX = 0.4f + Rand(0.4f);
        }
    }
    else
    {
        if (mNeedsBouncyArrow && !mHasBouncyArrow)
        {
            float aParticleOffsetX = mWidth / 2;
            float aParticleOffsetY = mHeight / 2 - 60;
            if (mType == CoinType::COIN_TROPHY)
            {
                aParticleOffsetX += 2.0f;
            }
            else if (mType == CoinType::COIN_AWARD_MONEY_BAG || mType == CoinType::COIN_AWARD_BAG_DIAMOND)
            {
                aParticleOffsetX += 2.0f;
                aParticleOffsetY -= 2.0f;
            }
            else if (mType == CoinType::COIN_AWARD_PRESENT || IsPresentWithAdvice())
            {
                aParticleOffsetY -= 20.0f;
            }
            else if (mType == CoinType::COIN_AWARD_SILVER_SUNFLOWER || mType == CoinType::COIN_AWARD_GOLD_SUNFLOWER)
            {
                aParticleOffsetX -= 6.0f;
                aParticleOffsetY -= 40.0f;
            }
            else if (IsMoney())
            {
                aParticleOffsetX += 12.0f;
                aParticleOffsetY += 21.0f;
            }

            ParticleEffect aEffect;
            if (mType == CoinType::COIN_FINAL_SEED_PACKET)
            {
                aEffect = ParticleEffect::PARTICLE_SEED_PACKET;
            }
            else if (IsMoney())
            {
                aEffect = ParticleEffect::PARTICLE_COIN_PICKUP_ARROW;
            }
            else
            {
                aEffect = ParticleEffect::PARTICLE_AWARD_PICKUP_ARROW;
            }

            TodParticleSystem* aParticle = mApp->AddTodParticle(mPosX + aParticleOffsetX, mPosY + aParticleOffsetY, 0, aEffect);
            AttachParticle(mAttachmentID, aParticle, aParticleOffsetX, aParticleOffsetY);
            mHasBouncyArrow = true;
        }

        if (!mHitGround)
        {
            mHitGround = true;
            PlayGroundSound();
        }

        mPosY = mGroundY;
        mPosX = FloatRoundToInt(mPosX);


        if (mApp->mGameMode != GameMode::GAMEMODE_CHALLENGE_LAST_STAND || mBoard == NULL || 
            mBoard->mChallenge->mChallengeState == ChallengeState::STATECHALLENGE_LAST_STAND_ONSLAUGHT)
        {
            if (!IsLevelAward() && !IsPresentWithAdvice())
            {
                mDisappearCounter++;
                if (mDisappearCounter >= GetDisappearTime())
                {
                    StartFade();
                }
            }
        }
    }

    if (mCoinMotion == CoinMotion::COIN_MOTION_FROM_PLANT)
    {
        float aFinalScale = GetSunScale();
        if (mScale < aFinalScale)
        {
            mScale += 0.02f;
        }
        else
        {
            mScale = aFinalScale;
        }
    }
}

void Coin::UpdateCollected()  //0x430E40
{
    int aDestX, aDestY;
    if (IsSun())
    {
        aDestX = 15;
        aDestY = 0;
    }
    else if (IsMoney())
    {
        aDestX = 39;
        aDestY = 558;

        if (mApp->GetDialog((int)Dialogs::DIALOG_STORE))
        {
            aDestX = 662;
            aDestY = 546;
        }
        else if (mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_ZEN_GARDEN || mApp->mCrazyDaveState != CrazyDaveState::CRAZY_DAVE_OFF)
        {
            aDestX = 442;
        }
    }
    else if (IsPresentWithAdvice())
    {
        aDestX = 35;
        aDestY = 487;
    }
    else if(mType == CoinType::COIN_PRESENT_PLANT || mType == CoinType::COIN_AWARD_PRESENT)  // [1051] 原版 430F13 先比 11h（PRESENT_PLANT）再比 13h
    {
        mDisappearCounter++;
        if (mDisappearCounter >= 200)
        {
            StartFade();
        }

        return;
    }
    else if (IsLevelAward())  // [1051] 原为 !IsLevelAward() 且两支对调。原版 430F2E je 4314BB：不是关卡奖励的那一支排在函数后面
    {
        aDestX = 400 - mWidth / 2;
        aDestY = 200 - mHeight / 2;
        mDisappearCounter++;
    }
    else
    {
        if (mType == CoinType::COIN_USABLE_SEED_PACKET)
        {
            mDisappearCounter++;
        }

        return;
    }

    if (IsLevelAward())
    {
        mScale = TodAnimateCurveFloat(0, 400, mDisappearCounter, 1.01f, 2.0f, TodCurves::CURVE_EASE_IN_OUT);
        mPosX = TodAnimateCurveFloat(0, 350, mDisappearCounter, mCollectX, aDestX, TodCurves::CURVE_EASE_OUT);
        mPosY = TodAnimateCurveFloat(0, 350, mDisappearCounter, mCollectY, aDestY, TodCurves::CURVE_EASE_OUT);
        return;
    }

    float aDeltaX = abs(mPosX - aDestX);
    float aDeltaY = abs(mPosY - aDestY);
    if (mPosX > aDestX)
    {
        mPosX -= aDeltaX / 21.0f;
    }
    else if (mPosX < aDestX)
    {
        mPosX += aDeltaX / 21.0f;
    }
    if (mPosY > aDestY)
    {
        mPosY -= aDeltaY / 21.0f;
    }
    else if (mPosY < aDestY)
    {
        mPosY += aDeltaY / 21.0f;
    }

    mCollectionDistance = sqrt(aDeltaY * aDeltaY + aDeltaX * aDeltaX);

    if (IsPresentWithAdvice())
    {
        if (mCollectionDistance < 15.0f)
        {
            if (!mBoard->mHelpDisplayed[(int)AdviceType::ADVICE_UNLOCKED_MODE])
            {
                if (mType == CoinType::COIN_PRESENT_MINIGAMES)
                {
                    mBoard->DisplayAdvice(_S("[UNLOCKED_MINIGAMES]"), MessageStyle::MESSAGE_STYLE_HINT_TALL_UNLOCKMESSAGE, AdviceType::ADVICE_UNLOCKED_MODE);  // [1051] 43128F 传 10（持续 500，见 45910C）；测试版 43120A 传 11＝MESSAGE_STYLE_HINT_TALL_8SECONDS（持续 800）
                }
                else if (mType == CoinType::COIN_PRESENT_PUZZLE_MODE)
                {
                    mBoard->DisplayAdvice(_S("[UNLOCKED_PUZZLE_MODE]"), MessageStyle::MESSAGE_STYLE_HINT_TALL_UNLOCKMESSAGE, AdviceType::ADVICE_UNLOCKED_MODE);
                }
                else if (mType == CoinType::COIN_PRESENT_SURVIVAL_MODE)  // [1051] 上游没有这一支；原版有（43132A cmp ecx,1Bh），测试版 430F20 只有前两支
                {
                    mBoard->DisplayAdvice(_S("[UNLOCKED_SURVIVAL_MODE]"), MessageStyle::MESSAGE_STYLE_HINT_TALL_UNLOCKMESSAGE, AdviceType::ADVICE_UNLOCKED_MODE);
                }
            }
            else if (mBoard->mHelpIndex != AdviceType::ADVICE_UNLOCKED_MODE || !mBoard->mAdvice->IsBeingDisplayed())
            {
                Die();
            }
        }
    }
    else
    {
        float aScoringDistance = 8.0f;
        if (IsMoney())
        {
            aScoringDistance = 12.0f;
        }

        if (mCollectionDistance < aScoringDistance)
        {
            ScoreCoin();
        }

        mScale = ClampFloat(mCollectionDistance * 0.05f, 0.5f, 1.0f);
        mScale *= GetSunScale();
    }
}

void Coin::Update()  //0x431500
{
    mCoinAge++;
    if (mApp->mGameScene != GameScenes::SCENE_PLAYING && mApp->mGameScene != GameScenes::SCENE_AWARD && mBoard && !mBoard->mCutScene->ShouldRunUpsellBoard())
    {
        return;
    }

    if (mFadeCount != 0)
    {
        UpdateFade();
    }
    else if (!mIsBeingCollected)
    {
        UpdateFall();
    }
    else
    {
        UpdateCollected();
    }

    if (mAttachmentID != AttachmentID::ATTACHMENTID_NULL)
    {
        float aOffsetX = 0.0f;
        float aOffsetY = 0.0f;
        if (mType == CoinType::COIN_DIAMOND)
        {
            aOffsetX = 18.0f - 18.0f * mScale;
            aOffsetY = 13.0f - 13.0f * mScale;
        }

        AttachmentUpdateAndMove(mAttachmentID, mPosX + aOffsetX, mPosY + aOffsetY);
        AttachmentOverrideColor(mAttachmentID, GetColor());
        AttachmentOverrideScale(mAttachmentID, mScale);

        if ((!mHitGround || mIsBeingCollected) && (mType == CoinType::COIN_SILVER || mType == CoinType::COIN_GOLD))
        {
            AttachmentOverrideColor(mAttachmentID, Color(0, 0, 0, 0));  // 运动中的金币和银币使用贴图，故以此法隐藏附件的动画
        }
    }
}

Color Coin::GetColor()  //0x4316F0
{
    if ((IsSun() || IsMoney()) && mIsBeingCollected)
    {
        int aAlpha = ClampFloat(mCollectionDistance * 0.035f, 0.35f, 1.0f) * 255.0f;  // 测试版 PDB 的 aAlpha 是 float：第 760 行存 ClampFloat 的结果，第 761 行才乘 255（1051 43174F fmul / 431755 call __ftol2_sse）
        return Color(255, 255, 255, aAlpha);
    }
    if (mFadeCount > 0)
    {
        int aAlpha = TodAnimateCurve(15, 0, mFadeCount, 255, 0, TodCurves::CURVE_LINEAR);
        return Color(255, 255, 255, aAlpha);
    }

    return Color::White;
}

SeedType Coin::GetFinalSeedPacketType()  //0x4317D0
{
    if (mApp->IsFirstTimeAdventureMode() && mBoard && mBoard->mLevel <= 50)
    {
        return mApp->GetAwardSeedForLevel(mBoard->mLevel);
    }

    return SeedType::SEED_NONE;
}

void Coin::Draw(Graphics* g)  //0x431810
{
    g->SetColor(GetColor());
    if (mType == CoinType::COIN_DIAMOND)
    {
        g->SetColorizeImages(true);
        g->DrawImage(IMAGE_AWARDPICKUPGLOW, mPosX - 56.0f, mPosY - 66.0f);
        g->SetColorizeImages(false);
    }
    if (mType == CoinType::COIN_PRESENT_PLANT)
    {
        g->SetColorizeImages(true);
        g->DrawImage(IMAGE_AWARDPICKUPGLOW, mPosX - 50.0f, mPosY - 64.0f);
        g->SetColorizeImages(false);
    }
    if (mType == CoinType::COIN_AWARD_PRESENT && mIsBeingCollected)
    {
        g->SetColorizeImages(true);
        g->DrawImage(IMAGE_AWARDPICKUPGLOW, mPosX - 50.0f, mPosY - 64.0f);
        g->SetColorizeImages(false);
    }
    if (mType == CoinType::COIN_CHOCOLATE || mType == CoinType::COIN_AWARD_CHOCOLATE)
    {
        g->SetColorizeImages(true);
        g->DrawImage(IMAGE_AWARDPICKUPGLOW, mPosX - 56.0f, mPosY - 50.0f);
        g->SetColorizeImages(false);
    }

    if (mAttachmentID != AttachmentID::ATTACHMENTID_NULL)
    {
        Graphics theAttachmentGraphics(*g);
        MakeParentGraphicsFrame(&theAttachmentGraphics);
        AttachmentDraw(mAttachmentID, &theAttachmentGraphics, false);
    }

    if ((mType == CoinType::COIN_SILVER || mType == CoinType::COIN_GOLD) && mHitGround && !mIsBeingCollected)
    {
        return;
    }

    if (mType == CoinType::COIN_DIAMOND)
    {
        return;
    }

    if (IsLevelAward() && !mIsBeingCollected)
    {
        Color aFlashingColor = GetFlashingColor(mCoinAge, 75);
        g->SetColor(aFlashingColor);
    }

    if (mType == CoinType::COIN_SILVER || mType == CoinType::COIN_GOLD)
    {
        g->SetColorizeImages(true);
        TodDrawImageCenterScaledF(g, IMAGE_REANIM_COINGLOW, mPosX - 14.0f, mPosY - 12.0f, mScale, mScale);
        g->SetColorizeImages(false);
    }

    Image* aImage = NULL;
    int aImageCelCol = 0;
    float aDrawScale = mScale;
    float aOffsetX = 0.0f;
    float aOffsetY = 0.0f;
    if (mType == CoinType::COIN_SILVER)
    {
        aImage = IMAGE_REANIM_COIN_SILVER_DOLLAR;
        aOffsetX = 8.0f;
        aOffsetY = 10.0f;
    }
    else if (mType == CoinType::COIN_GOLD)
    {
        aImage = IMAGE_REANIM_COIN_GOLD_DOLLAR;
        aOffsetX = 8.0f;
        aOffsetY = 10.0f;
    }
    else if (IsSun())
    {
        return;
    }
    else if (mType == CoinType::COIN_FINAL_SEED_PACKET)
    {
        SeedType aSeedType = GetFinalSeedPacketType();
        g->SetScale(mScale, mScale, 0.0f, 0.0f);
        float aOffsetX = 0.5f * (mWidth - mScale * mWidth);  // [1051] 原版 431B63／431B83 两个 0.5f * (…) 先 fstp / fld 存成 float，再加 mPosY／mPosX
        float aOffsetY = 0.5f * (mHeight - mScale * mHeight);
        DrawSeedPacket(g, aOffsetX + mPosX, aOffsetY + mPosY, aSeedType, SeedType::SEED_NONE, 0.0f, 255, true, false);
        g->SetScale(1.0f, 1.0f, 0.0f, 0.0f);
        return;
    }
    else if (mType == CoinType::COIN_PRESENT_PLANT || mType == CoinType::COIN_AWARD_PRESENT)
    {
        if (mIsBeingCollected)
        {
            mApp->mZenGarden->DrawPottedPlantIcon(g, mPosX + 10.0f, mPosY - 20.0f, &mPottedPlantSpec);
            return;
        }

        aImage = IMAGE_PRESENT;
        aOffsetY = -PRESENT_OFFSET_Y;
    }
    else if (IsPresentWithAdvice())
    {
        aOffsetY = -PRESENT_OFFSET_Y;

        if (mIsBeingCollected)
        {
            aOffsetX = -10.0f;
            aOffsetY -= -10.0f;
            aImage = IMAGE_PRESENTOPEN;
        }
        else
        {
            aImage = IMAGE_PRESENT;
        }
    }
    else if (mType == CoinType::COIN_AWARD_MONEY_BAG || mType == CoinType::COIN_AWARD_BAG_DIAMOND)
    {
        aImage = IMAGE_MONEYBAG_HI_RES;
        aOffsetX -= mWidth / 2;
        aOffsetY -= mHeight / 2;
        aDrawScale *= 0.5f;
    }
    else if (mType == CoinType::COIN_CHOCOLATE || mType == CoinType::COIN_AWARD_CHOCOLATE)
    {
        aImage = IMAGE_CHOCOLATE;
    }
    else if (mType == CoinType::COIN_TROPHY)
    {
        aImage = IMAGE_TROPHY_HI_RES;
        aOffsetX -= mWidth / 2;
        aOffsetY -= mHeight / 2;
        aDrawScale *= 0.5f;
    }
    else if (mType == CoinType::COIN_AWARD_SILVER_SUNFLOWER)
    {
        aImage = IMAGE_SUNFLOWER_TROPHY;
        aOffsetX -= 5.0f;
        aDrawScale *= 0.6f;
    }
    else if (mType == CoinType::COIN_AWARD_GOLD_SUNFLOWER)
    {
        aImage = IMAGE_SUNFLOWER_TROPHY;
        aImageCelCol = 1;
        aOffsetX -= 5.0f;
        aDrawScale *= 0.6f;
    }
    else if (mType == CoinType::COIN_SHOVEL)
    {
        aImage = IMAGE_SHOVEL_HI_RES;
        aOffsetX -= 20.0f;
        aOffsetY -= 20.0f;
        aDrawScale *= 0.5f;
    }
    else if (mType == CoinType::COIN_CARKEYS)
    {
        aImage = IMAGE_CARKEYS;
    }
    else if (mType == CoinType::COIN_ALMANAC)
    {
        aImage = IMAGE_ALMANAC;
    }
    else if (mType == CoinType::COIN_TACO)
    {
        aImage = IMAGE_TACO;
    }
    else if (mType == CoinType::COIN_VASE)
    {
        aImage = IMAGE_SCARY_POT;
    }
    else if (mType == CoinType::COIN_WATERING_CAN)
    {
        aImage = IMAGE_WATERINGCAN;
    }
    else if (mType == CoinType::COIN_NOTE)
    {
        aImage = IMAGE_ZOMBIE_NOTE_SMALL;
    }
    else if (mType == CoinType::COIN_USABLE_SEED_PACKET)
    {
        int aGrayness = 255;
        if (mIsBeingCollected)
        {
            aGrayness = 128;
        }
        else
        {
            int aDisappearTime = GetDisappearTime();
            if (mDisappearCounter > aDisappearTime - 300 && mDisappearCounter % 60 < 30)
            {
                aGrayness = 192;
            }
        }

        g->SetColorizeImages(true);
        DrawSeedPacket(g, (int)mPosX, (int)mPosY, mUsableSeedType, SeedType::SEED_NONE, 0.0f, aGrayness, false, false);
        g->SetColorizeImages(false);

        return;
    }
    else
    {
        TOD_ASSERT();
    }

    g->SetColorizeImages(true);
    TodDrawImageCelCenterScaledF(g, aImage, mPosX + aOffsetX, mPosY + aOffsetY, aImageCelCol, aDrawScale, aDrawScale);
    g->SetColorizeImages(false);
}

void Coin::FanOutCoins(CoinType theCoinType, int theNumCoins)  //0x431F30
{
    TOD_ASSERT(mBoard);

    for (int i = 0; i < theNumCoins; i++)
    {

        float aAngle = PI / 2 + PI * (i + 1) / (theNumCoins + 1);
        float aPosX = mPosX + 20.0f;
        float aPosY = mPosY;
        Coin* aCoin = mBoard->AddCoin((int)aPosX, (int)aPosY, theCoinType, CoinMotion::COIN_MOTION_FROM_PRESENT);
        aCoin->mVelX = 5.0f * sin(aAngle);
        aCoin->mVelY = 5.0f * cos(aAngle);
    }
}

void Coin::TryAutoCollectAfterLevelAward()  //0x432000
{
    // 测试版 432CF0 的行号（1032／1034、1036／1038、1040、1047）是 if／else if 各自设一个 bool 再判断；编译器把它消掉了，1051（432004 起）的机器码看不出来
    if ((IsMoney() && mCoinMotion != CoinMotion::COIN_MOTION_FROM_PRESENT) || IsSun() ||
        mType == CoinType::COIN_PRESENT_PLANT || mType == CoinType::COIN_CHOCOLATE || IsPresentWithAdvice())
    {
        PlayCollectSound();
        Collect();
    }
}


















//0x432060
void Coin::Collect()
{
    if (mDead)
        return;

    mCollectX = mPosX;
    mCollectY = mPosY;
    mIsBeingCollected = true;

    bool aIsEndlessAward = false;
    if ((mApp->IsEndlessIZombie(mApp->mGameMode) || mApp->IsEndlessScaryPotter(mApp->mGameMode)) && IsLevelAward())
    {
        aIsEndlessAward = true;
    }

    if (mType == CoinType::COIN_PRESENT_PLANT || mType == CoinType::COIN_AWARD_PRESENT)
    {
        TOD_ASSERT(mBoard);

        if (mApp->mZenGarden->IsZenGardenFull(false))
        {
            mBoard->DisplayAdvice(_S("[DIALOG_ZEN_GARDEN_FULL]"), MessageStyle::MESSAGE_STYLE_HINT_FAST, AdviceType::ADVICE_NONE);
        }
        else
        {
            mBoard->mPottedPlantsCollected++;
            mBoard->DisplayAdvice(_S("[ADVICE_FOUND_PLANT]"), MessageStyle::MESSAGE_STYLE_HINT_FAST, AdviceType::ADVICE_NONE);
            mApp->AddTodParticle(mPosX + 30.0f, mPosY + 30.0f, mRenderOrder + 1, ParticleEffect::PARTICLE_PRESENT_PICKUP);
            mApp->mZenGarden->AddPottedPlant(&mPottedPlantSpec);
        }

        mDisappearCounter = 0;
        mFadeCount = 0;
        if (aIsEndlessAward)
        {
            AttachmentDetachCrossFadeParticleType(mAttachmentID, ParticleEffect::PARTICLE_AWARD_PICKUP_ARROW, NULL);
            mBoard->FadeOutLevel();
        }

        return;
    }

    if (mType == CoinType::COIN_PRESENT_MINIGAMES)
    {
        TOD_ASSERT(mBoard);

        mApp->AddTodParticle(mPosX + 30.0f, mPosY + 30.0f, mRenderOrder + 1, ParticleEffect::PARTICLE_PRESENT_PICKUP);

        mDisappearCounter = 0;
        mFadeCount = 0;

        AttachmentDetachCrossFadeParticleType(mAttachmentID, ParticleEffect::PARTICLE_AWARD_PICKUP_ARROW, NULL);
        mApp->mPlayerInfo->mHasUnlockedMinigames = 1;

        return;
    }
    if (mType == CoinType::COIN_PRESENT_PUZZLE_MODE)
    {
        TOD_ASSERT(mBoard);

        mApp->AddTodParticle(mPosX + 30.0f, mPosY + 30.0f, mRenderOrder + 1, ParticleEffect::PARTICLE_PRESENT_PICKUP);

        mDisappearCounter = 0;
        mFadeCount = 0;

        AttachmentDetachCrossFadeParticleType(mAttachmentID, ParticleEffect::PARTICLE_AWARD_PICKUP_ARROW, NULL);
        mApp->mPlayerInfo->mHasUnlockedPuzzleMode = 1;

        return;
    }
    if (mType == CoinType::COIN_PRESENT_SURVIVAL_MODE)
    {
        TOD_ASSERT(mBoard);

        mApp->AddTodParticle(mPosX + 30.0f, mPosY + 30.0f, mRenderOrder + 1, ParticleEffect::PARTICLE_PRESENT_PICKUP);

        mDisappearCounter = 0;
        mFadeCount = 0;

        AttachmentDetachCrossFadeParticleType(mAttachmentID, ParticleEffect::PARTICLE_AWARD_PICKUP_ARROW, NULL);
        mApp->mPlayerInfo->mHasUnlockedSurvivalMode = 1;

        return;
    }

    if (mType == CoinType::COIN_CHOCOLATE || mType == CoinType::COIN_AWARD_CHOCOLATE)
    {
        TOD_ASSERT(mBoard);

        mBoard->mChocolateCollected++;
        mApp->AddTodParticle(mPosX + 30.0f, mPosY + 30.0f, mRenderOrder + 1, ParticleEffect::PARTICLE_PRESENT_PICKUP);

        if (mApp->mPlayerInfo->mPurchases[(int)StoreItem::STORE_ITEM_CHOCOLATE] < PURCHASE_COUNT_OFFSET)
        {
            mBoard->DisplayAdvice(_S("[ADVICE_FOUND_CHOCOLATE]"), MessageStyle::MESSAGE_STYLE_HINT_TALL_FAST, AdviceType::ADVICE_NONE);
            mApp->mPlayerInfo->mPurchases[(int)StoreItem::STORE_ITEM_CHOCOLATE] = PURCHASE_COUNT_OFFSET + 1;
        }
        else
        {
            mApp->mPlayerInfo->mPurchases[(int)StoreItem::STORE_ITEM_CHOCOLATE]++;
        }

        mDisappearCounter = 0;
        StartFade();

        if (aIsEndlessAward)
        {
            AttachmentDetachCrossFadeParticleType(mAttachmentID, ParticleEffect::PARTICLE_AWARD_PICKUP_ARROW, NULL);
            mBoard->FadeOutLevel();
        }

        return;
    }

    if (IsLevelAward())
    {
        if (aIsEndlessAward)
        {
            if (mType == CoinType::COIN_AWARD_BAG_DIAMOND)
            {
                mApp->PlaySample(SOUND_DIAMOND);
                FanOutCoins(CoinType::COIN_DIAMOND, 1);
                StartFade();
            }
            else if (mType == CoinType::COIN_AWARD_MONEY_BAG)
            {
                mApp->PlayFoley(FoleyType::FOLEY_COIN);
                FanOutCoins(CoinType::COIN_GOLD, 5);
                StartFade();
            }
        }
        else if (mApp->IsScaryPotterLevel())
        {
            if (mType == CoinType::COIN_TROPHY)
            {
                mApp->PlayFoley(FoleyType::FOLEY_COIN);
                FanOutCoins(CoinType::COIN_GOLD, 5);
            }
            else if (mType == CoinType::COIN_AWARD_MONEY_BAG)
            {
                mApp->PlayFoley(FoleyType::FOLEY_COIN);
                FanOutCoins(CoinType::COIN_GOLD, 2);
            }
        }
        else if (mApp->IsAdventureMode() && mBoard->mLevel == 50)
        {
            FanOutCoins(CoinType::COIN_DIAMOND, 3);
        }
        else if (mType == CoinType::COIN_AWARD_GOLD_SUNFLOWER)
        {
            FanOutCoins(CoinType::COIN_DIAMOND, 5);
        }
        else if (mApp->IsFirstTimeAdventureMode() && mBoard->mLevel == 4)
        {
            mApp->PlaySample(SOUND_SHOVEL);
        }
        else if (mApp->IsFirstTimeAdventureMode() && (mBoard->mLevel == 24 || mBoard->mLevel == 34 || mBoard->mLevel == 44))
        {
            mApp->PlaySample(SOUND_TAP2);
        }
        else if (mType == CoinType::COIN_TROPHY)
        {
            mApp->PlaySample(SOUND_DIAMOND);
            FanOutCoins(CoinType::COIN_DIAMOND, 1);
        }
        else if (mType == CoinType::COIN_AWARD_MONEY_BAG)
        {
            mApp->PlayFoley(FoleyType::FOLEY_COIN);
            FanOutCoins(CoinType::COIN_GOLD, 5);
        }
        else
        {
            mApp->PlaySample(SOUND_SEEDLIFT);
            mApp->PlaySample(SOUND_TAP2);
        }

        mApp->AddTodParticle(mPosX + 30.0f, mPosY + 30.0f, mRenderOrder + 1, ParticleEffect::PARTICLE_STARBURST);





        TOD_ASSERT(mBoard);

        mBoard->FadeOutLevel();
        AttachmentDetachCrossFadeParticleType(mAttachmentID, ParticleEffect::PARTICLE_SEED_PACKET, NULL);
        AttachmentDetachCrossFadeParticleType(mAttachmentID, ParticleEffect::PARTICLE_AWARD_PICKUP_ARROW, NULL);
        AttachmentDetachCrossFadeParticleType(mAttachmentID, ParticleEffect::PARTICLE_COIN_PICKUP_ARROW, NULL);

        if (mType == CoinType::COIN_NOTE)
        {
            mApp->AddTodParticle(mPosX + 30.0f, mPosY + 30.0f, mRenderOrder + 1, ParticleEffect::PARTICLE_PRESENT_PICKUP);
            StartFade();
        }
        else if (!aIsEndlessAward && mApp->Is3DAccelerated())
        {
            float aParticleOffsetX = mWidth / 2;
            float aParticleOffsetY = mHeight / 2;
            TodParticleSystem* aParticle = mApp->AddTodParticle(mPosX + aParticleOffsetX, mPosY + aParticleOffsetY, mRenderOrder - 1, PARTICLE_SEED_PACKET_PICKUP);
            AttachParticle(mAttachmentID, aParticle, aParticleOffsetX, aParticleOffsetY);
        }

        mDisappearCounter = 0;
        return;
    }

    if (mType == CoinType::COIN_USABLE_SEED_PACKET)
    {
        TOD_ASSERT(mBoard);

        mBoard->mCursorObject->mType = mUsableSeedType;
        mBoard->mCursorObject->mCursorType = CursorType::CURSOR_TYPE_PLANT_FROM_USABLE_COIN;
        mBoard->mCursorObject->mCoinID = (CoinID)mBoard->mCoins.DataArrayGetID(this);

        mGroundY = (int)mPosY;
        mFadeCount = 0;
        return;
    }

    if (IsMoney() && mBoard)
    {
        mBoard->ShowCoinBank();
    }

    mFadeCount = 0;

    if (IsSun() && mBoard && !mBoard->HasConveyorBeltSeedBank())
    {
        for (int i = 0; i < mBoard->mSeedBank->mNumPackets; i++)
        {
            SeedPacket* aSeedPacket = &mBoard->mSeedBank->mSeedPackets[i];
            int aCost = mBoard->GetCurrentPlantCost(aSeedPacket->mPacketType, aSeedPacket->mImitaterType);
            int aSunProfit = mBoard->mSunMoney + mBoard->CountSunBeingCollected() - aCost;
            if (aSunProfit >= 0 && aSunProfit < GetSunValue())
            {
                aSeedPacket->FlashIfReady();
            }
        }

        if (mBoard->StageHasFog())
        {
            mRenderOrder = Board::MakeRenderOrder(RenderLayer::RENDER_LAYER_ABOVE_UI, 0, 2);
        }
    }

    AttachmentDetachCrossFadeParticleType(mAttachmentID, ParticleEffect::PARTICLE_COIN_PICKUP_ARROW, NULL);
    if (mApp->IsFirstTimeAdventureMode() && mBoard && mBoard->mLevel == 11 && (mType == CoinType::COIN_GOLD || mType == CoinType::COIN_SILVER))
    {
        mBoard->DisplayAdvice(_S("[ADVICE_CLICKED_ON_COIN]"), MessageStyle::MESSAGE_STYLE_HINT_FAST, AdviceType::ADVICE_CLICKED_ON_COIN);
    }
}
void Coin::StartFade()  // 上游写在 ScoreCoin 与 UpdateFade 之间，测试版那里只有两行空位（423、424）；Collect（四处呼叫它）与 GetSunValue 之间有 7 行（1292～1298）＝空行、4 行的定义、空行、GetSunValue 的首行。测试版没有它的函数体
{
    mFadeCount = 15;
}
int Coin::GetSunValue()  //0x4329A0
{
    if (mType == CoinType::COIN_SUN)
    {
        return 25;
    }
    else if (mType == CoinType::COIN_SMALLSUN)
    {
        return 15;
    }
    else if (mType == CoinType::COIN_LARGESUN)
    {
        return 50;
    }
    else
    {
        return 0;
    }
}


//0x4329D0
int Coin::GetCoinValue(CoinType theType)  // 名字照测试版 PDB：theCoinType→theType
{
    if (theType == CoinType::COIN_SILVER)  // [1051] 原为一串 ?:。原版内联处（UpdateGoldMagnetShroom 462761～46278B）每一种各自 mov ecx,常数 / jmp，最后 xor ecx,ecx：逐个 if 返回常数
        return 1;


    if (theType == CoinType::COIN_GOLD)
    {
        return 5;
    }
    if (theType == CoinType::COIN_DIAMOND)
        return 100;
    return 0;





}
float Coin::GetSunScale()
{
    // [1051] 原为 return mType == COIN_SMALLSUN ? 0.5f : mType == COIN_LARGESUN ? 2.0f : 1.0f;。原版在 Coin::UpdateCollected 里内联
    //        （431449 cmp eax,5 / 431470 cmp eax,6），?: 的写法函数体要经堆栈上的暂存 float 舍入一次（push ecx / fstp / fld / pop ecx），
    //        只在较热的调用点内联；if/return 的写法没有那一次舍入（小型 LTCG 实验如此，同 ClampFloat）。结果相同。
    if (mType == CoinType::COIN_SMALLSUN)
    {
        return 0.5f;
    }
    else if (mType == CoinType::COIN_LARGESUN)
    {
        return 2.0f;
    }
    else
    {
        return 1.0f;
    }
}
void Coin::PlayLaunchSound()  //0x432A00
{
    if (mType == CoinType::COIN_DIAMOND || 
        mType == CoinType::COIN_CHOCOLATE || 
        mType == CoinType::COIN_AWARD_CHOCOLATE || 
        mType == CoinType::COIN_PRESENT_PLANT ||
        mType == CoinType::COIN_AWARD_PRESENT || 
        IsPresentWithAdvice())
    {
        mApp->PlayFoley(FoleyType::FOLEY_CHIME);
    }
}
void Coin::PlayGroundSound()  //0x432A90
{
    if (mType == CoinType::COIN_GOLD)
    {
        mApp->PlayFoley(FoleyType::FOLEY_MONEYFALLS);
        return;
    }
}
void Coin::PlayCollectSound()
{
    if (mType == CoinType::COIN_USABLE_SEED_PACKET)
    {
        mApp->PlaySample(SOUND_SEEDLIFT);
    }
    else if (mType == CoinType::COIN_SILVER || mType == CoinType::COIN_GOLD)
    {
        mApp->PlayFoley(FoleyType::FOLEY_COIN);
    }
    else if (mType == CoinType::COIN_DIAMOND)
    {
        mApp->PlaySample(SOUND_DIAMOND);
    }
    else if (IsSun())
    {
        mApp->PlayFoley(FoleyType::FOLEY_SUN);
    }
    else if (mType == CoinType::COIN_CHOCOLATE ||
        mType == CoinType::COIN_PRESENT_PLANT ||
        IsPresentWithAdvice() ||
        mType == CoinType::COIN_AWARD_PRESENT ||
        mType == CoinType::COIN_AWARD_CHOCOLATE)
    {
        mApp->PlayFoley(FoleyType::FOLEY_PRIZE);
    }
    else if (IsSun())
    {
        mApp->PlayFoley(FoleyType::FOLEY_SUN);
    }
}
void Coin::MouseDown(int x, int y, int theClickCount)  //0x432C00
{
    if (mBoard == NULL || mBoard->mPaused || mApp->mGameScene != GameScenes::SCENE_PLAYING)  // [1051] mBoard == NULL 在这个函数里：测试版 431D6B～431D70（第 1422 行）；1051 的这个比较在呼叫端 412172，这里 432C1D 起从 mBoard->mPaused 开始
    {
        return;
    }

    if (mDead)
    {
        return;
    }

    if (theClickCount >= 0 && !mIsBeingCollected)
    {
        PlayCollectSound();
        Collect();

        if (mApp->IsFirstTimeAdventureMode() && mBoard->mLevel == 1)
        {
            mBoard->DisplayAdvice("[ADVICE_CLICKED_ON_SUN]", MessageStyle::MESSAGE_STYLE_TUTORIAL_LEVEL1_STAY, AdviceType::ADVICE_CLICKED_ON_SUN);
        }
    }
}
Coin::~Coin()
{
    AttachmentDie(mAttachmentID);
}


void Coin::Die()  //0x432DD0
{
    TOD_ASSERT(!mBoard || mBoard->mCursorObject->mCoinID != (CoinID)mBoard->mCoins.DataArrayGetID(this));

    mDead = true;
    AttachmentDie(mAttachmentID);
}

bool Coin::MouseHitTest(int theX, int theY, HitResult* theHitResult)  //0x432E20
{
    int aOffsetY = 0;
    if (mType == CoinType::COIN_PRESENT_PLANT || mType == CoinType::COIN_AWARD_PRESENT || IsPresentWithAdvice())
    {
        aOffsetY = -PRESENT_OFFSET_Y;
    }

    int aExtraClickSize = 0;
    int aExtraClickHeight = 0;
    if (mApp->IsWhackAZombieLevel())
    {
        aExtraClickHeight = 30;
        aExtraClickSize = 15;
    }
    if (mType == CoinType::COIN_SUN)
    {
        aExtraClickSize = 15;
    }

    // 测试版 4302D0 的行号是一个旗标：第 1483／1485、1487／1489、1491 行三个判断，第 1497 行存座标比较，第 1506 行才判断；编译器把它消掉，1051：432E9E cmp [edx+38h],bl / jne 432F6D、
    // 432EA7 cmp [edx+50h],bl / jne 432F6D 直接跳到“没点中”；种子包那一段 432ECE je 432F6D，其余跳到 432ED4 开始比较座标
    // [1051] 原为两个 Y 条件直接读 mPosY。原版 432F25 fld aOffsetY / 432F29 fld st0 / 432F2B fadd [edx+28h]（mPosY 是记忆体运算元）：
    //        不带 LTCG 编译时要经由引用读 mPosY 才是这个次序；整个建置里直接读也编成这样（对照建置）。同一个成员，数值不变
    const float& aPosY = mPosY;
    if (!mDead && !mIsBeingCollected &&
        (mType != CoinType::COIN_USABLE_SEED_PACKET || mBoard == NULL ||
            mBoard->mCursorObject->mCursorType == CursorType::CURSOR_TYPE_NORMAL || mApp->IsWhackAZombieLevel()) &&
        theX >= mPosX - aExtraClickSize &&
        theX < mPosX + mWidth + aExtraClickSize &&
        theY >= aPosY + aOffsetY - aExtraClickSize &&
        theY < aPosY + mHeight + aOffsetY + aExtraClickSize + aExtraClickHeight)
    {
        theHitResult->mObject = this;
        theHitResult->mObjectType = GameObjectType::OBJECT_TYPE_COIN;
        return true;
    }

    theHitResult->mObject = NULL;
    theHitResult->mObjectType = GameObjectType::OBJECT_TYPE_NONE;
    return false;
}

















//0x432F80
bool Coin::IsLevelAward()
{
    if (
        mType == CoinType::COIN_FINAL_SEED_PACKET || 
        mType == CoinType::COIN_TROPHY || 
        mType == CoinType::COIN_AWARD_SILVER_SUNFLOWER || 
        mType == CoinType::COIN_AWARD_GOLD_SUNFLOWER || 
        mType == CoinType::COIN_SHOVEL || 
        mType == CoinType::COIN_CARKEYS || 
        mType == CoinType::COIN_ALMANAC || 
        mType == CoinType::COIN_VASE || 
        mType == CoinType::COIN_WATERING_CAN || 
        mType == CoinType::COIN_TACO || 
        mType == CoinType::COIN_NOTE || 
        mType == CoinType::COIN_AWARD_MONEY_BAG || 
        mType == CoinType::COIN_AWARD_BAG_DIAMOND || 
        mType == CoinType::COIN_AWARD_PRESENT || 
        mType == CoinType::COIN_AWARD_CHOCOLATE)
    {
        return true;
    }

    return false;
}

bool Coin::CoinGetsBouncyArrow()  //0x432FE0
{
    if (IsLevelAward())
        return true;

    // [1051] 原为 if (银币或金币) { if (…) return true; } return IsPresentWithAdvice();。原版 432FE9 je / 432FEB mov al,1 / ret：
    //        测试版第 1551、1553 行是巢状的两个 if，return true 在第 1555 行；后面是第 1559／1561 行的 if 与第 1564 行的 return false
    if ((mType == CoinType::COIN_SILVER || mType == CoinType::COIN_GOLD) && mApp->IsFirstTimeAdventureMode() && mBoard && mBoard->mLevel == 11 && !mBoard->mDroppedFirstCoin)
        return true;

    if (IsPresentWithAdvice())
        return true;
    return false;
}








//0x433050
int Coin::GetDisappearTime()
{
    int aTime = 750;
    if (mType == CoinType::COIN_DIAMOND || mType == CoinType::COIN_PRESENT_PLANT || mType == CoinType::COIN_CHOCOLATE || mHasBouncyArrow)
    {
        aTime = 1500;
    }


    if (mApp->IsScaryPotterLevel() || mApp->IsSlotMachineLevel())
    {
        if (mType == CoinType::COIN_USABLE_SEED_PACKET)
        {
            aTime = 1500;
        }
    }

    if (mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_ZEN_GARDEN)
    {

        aTime = 6000;
    }

    return aTime;
}

void Coin::DroppedUsableSeed()
{
    mIsBeingCollected = false;
    if (mTimesDropped == 0)
    {

        mDisappearCounter = min(mDisappearCounter, 1200);
    }
    mTimesDropped++;
}
