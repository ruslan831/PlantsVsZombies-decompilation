#include "Precompile.h"  // 空行与行尾的说明照测试版 0.9.9.1029 的行号表排：机器码相同的函数，每一句都在测试版的行上。增删行不影响 1051
#include "Board.h"
#include "Zombie.h"  // 见 Board.h：测试版 CursorObject.obj 有 Zombie.h 的记录
#include "Cutscene.h"
#include "ZenGarden.h"
#include "../LawnApp.h"
#include "CursorObject.h"
#include "../Resources.h"
#include "../Sexy.TodLib/Reanimator.h"
#include "../SexyAppFramework/WidgetManager.h"
#include "../SexyAppFramework/memmgr.h"  // 测试版这个单元的来源档清单有 memmgr.h；位置是推测的（放在引入区最后）











//0x438640
CursorObject::CursorObject()
{
    mType = SeedType::SEED_NONE;
    mImitaterType = SeedType::SEED_NONE;
    mSeedBankIndex = -1;
    mX = 0;
    mY = 0;
    mCursorType = CursorType::CURSOR_TYPE_NORMAL;
    mCoinID = CoinID::COINID_NULL;
    mDuplicatorPlantID = PlantID::PLANTID_NULL;
    mCobCannonPlantID = PlantID::PLANTID_NULL;
    mGlovePlantID = PlantID::PLANTID_NULL;
    mReanimCursorID = ReanimationID::REANIMATIONID_NULL;
    
    if (mApp->IsWhackAZombieLevel())
    {
        ReanimatorEnsureDefinitionLoaded(ReanimationType::REANIM_HAMMER, true);

        Reanimation* aHammerReanim = mApp->AddReanimation(-25.0f, 16.0f, 0, ReanimationType::REANIM_HAMMER);
        aHammerReanim->mIsAttachment = true;
        aHammerReanim->PlayReanim("anim_whack_zombie", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 0, 24.0f);
        aHammerReanim->mAnimTime = 1.0f;
        mReanimCursorID = mApp->ReanimationGetID(aHammerReanim);
    }

    mWidth = 80;
    mHeight = 80;
}

void CursorObject::Update()  //0x438780
{
    if (mApp->mGameScene != GameScenes::SCENE_PLAYING && !mBoard->mCutScene->IsInShovelTutorial())
    {
        mVisible = false;
        return;
    }

    if (!mApp->mWidgetManager->mMouseIn)
    {
        mVisible = false;
        return;
    }

    Reanimation* aCursorReanim = mApp->ReanimationTryToGet(mReanimCursorID);
    if (aCursorReanim)
    {
        aCursorReanim->Update();
    }


    mVisible = true;
    mX = mApp->mWidgetManager->mLastMouseX - 25;
    mY = mApp->mWidgetManager->mLastMouseY - 35;
}

void CursorObject::Draw(Graphics* g)  //0x438820
{
    // [1051] 原为 switch；原版的 CursorObject::Draw（438820）里没有跳转表，是照源码顺序逐个比较的 if 链
    if (mCursorType == CursorType::CURSOR_TYPE_SHOVEL)
    {
        g->DrawImage(IMAGE_SHOVEL, 10, -30);
    }
    else if (mCursorType == CursorType::CURSOR_TYPE_WATERING_CAN)
    {
        if (mApp->mPlayerInfo->mPurchases[(int)StoreItem::STORE_ITEM_GOLD_WATERINGCAN])
        {
            g->DrawImage(IMAGE_ZEN_GOLDTOOLRETICLE, -62, -37);
            g->DrawImage(IMAGE_WATERINGCANGOLD, -3, 12);
        }
        else
        {
            g->DrawImage(IMAGE_WATERINGCAN, -3, 12);
        }
    }
    else if (mCursorType == CursorType::CURSOR_TYPE_FERTILIZER)
    {
        g->DrawImage(IMAGE_FERTILIZER, -15, 0);
    }
    else if (mCursorType == CursorType::CURSOR_TYPE_BUG_SPRAY)
    {
        g->DrawImage(IMAGE_BUG_SPRAY, -9, -1);
    }
    else if (mCursorType == CursorType::CURSOR_TYPE_PHONOGRAPH)
    {
        g->DrawImage(IMAGE_PHONOGRAPH, -17, 10);
    }
    else if (mCursorType == CursorType::CURSOR_TYPE_CHOCOLATE)
    {
        g->DrawImage(IMAGE_CHOCOLATE, -2, -8);
    }
    else if (mCursorType == CursorType::CURSOR_TYPE_GLOVE)
    {
        g->DrawImage(IMAGE_ZEN_GARDENGLOVE, -17, 15);
    }
    else if (mCursorType == CursorType::CURSOR_TYPE_MONEY_SIGN)
    {
        g->DrawImage(IMAGE_ZEN_MONEYSIGN, -17, -10);
    }
    else if (mCursorType == CursorType::CURSOR_TYPE_TREE_FOOD)
    {
        g->DrawImage(IMAGE_TREEFOOD, -15, 0);
    }
    else if (mCursorType == CursorType::CURSOR_TYPE_WHEEELBARROW)
    {
        PottedPlant* aPottedPlant = mApp->mZenGarden->GetPottedPlantInWheelbarrow();
        if (aPottedPlant)
        {
        g->DrawImage(IMAGE_ZEN_WHEELBARROW, -20, -23);
        if (aPottedPlant->mPlantAge == PottedPlantAge::PLANTAGE_SMALL)
        {
            mApp->mZenGarden->DrawPottedPlant(g, 10.0f, -35.0f, aPottedPlant, 0.6f, true);
        }
        else if (aPottedPlant->mPlantAge == PottedPlantAge::PLANTAGE_MEDIUM)
        {
            mApp->mZenGarden->DrawPottedPlant(g, 15.0f, -25.0f, aPottedPlant, 0.5f, true);
        }
        else
        {
            mApp->mZenGarden->DrawPottedPlant(g, 21.0f, -15.0f, aPottedPlant, 0.4f, true);
        }
        }
        else
        {
        g->DrawImage(IMAGE_ZEN_WHEELBARROW, -20, -30);
        }
    }
    else if (mCursorType == CursorType::CURSOR_TYPE_PLANT_FROM_GLOVE)
    {
        Plant* aPlant = mBoard->mPlants.DataArrayGet((unsigned int)mGlovePlantID);
        PottedPlant* aPottedPlant = &mApp->mPlayerInfo->mPottedPlant[aPlant->mPottedPlantIndex];
        if (mBoard->mBackground == BackgroundType::BACKGROUND_MUSHROOM_GARDEN || mBoard->mBackground == BackgroundType::BACKGROUND_ZOMBIQUARIUM)
        {
        mApp->mZenGarden->DrawPottedPlant(g, -10.0f, -10.0f, aPottedPlant, 1.0f, false);
        }
        else
        {
        mApp->mZenGarden->DrawPottedPlant(g, -22.0f, -38.0f, aPottedPlant, 1.0f, true);
        }
    }
    else if (mCursorType == CursorType::CURSOR_TYPE_PLANT_FROM_WHEEL_BARROW)
    {
        PottedPlant* aPottedPlant = mApp->mZenGarden->GetPottedPlantInWheelbarrow();
        if (mBoard->mBackground == BackgroundType::BACKGROUND_MUSHROOM_GARDEN || mBoard->mBackground == BackgroundType::BACKGROUND_ZOMBIQUARIUM)
        {
        mApp->mZenGarden->DrawPottedPlant(g, -10.0f, -10.0f, aPottedPlant, 1.0f, false);
        }
        else
        {
        mApp->mZenGarden->DrawPottedPlant(g, -22.0f, -38.0f, aPottedPlant, 1.0f, true);
        }
    }
    else if (mCursorType == CursorType::CURSOR_TYPE_PLANT_FROM_BANK || mCursorType == CursorType::CURSOR_TYPE_PLANT_FROM_USABLE_COIN || mCursorType == CursorType::CURSOR_TYPE_PLANT_FROM_DUPLICATOR)
    {
        float aOffsetX = -10.0f;
        float aOffsetY = PlantDrawHeightOffset(mBoard, NULL, mType, -1, -1) - 10.0f;
        if (Plant::IsFlying(mType) || mType == SeedType::SEED_GRAVEBUSTER)
        {
        aOffsetY += 30.0f;
        }
        aOffsetY -= 15.0f;
        if (mApp->IsIZombieLevel())
        {
        aOffsetX -= 55.0f;
        aOffsetY -= 70.0f;
        }
        Plant::DrawSeedType(g, mType, mImitaterType, DrawVariation::VARIATION_NORMAL, aOffsetX, aOffsetY);
    }
    else if (mCursorType == CursorType::CURSOR_TYPE_HAMMER)
    {
        Reanimation* aCursorReanim = mApp->ReanimationGet(mReanimCursorID);
        aCursorReanim->Draw(g);
    }
    else if (mCursorType == CursorType::CURSOR_TYPE_COBCANNON_TARGET)
    {
        HitResult aHitResult;
        mBoard->MouseHitTest(mBoard->mPrevMouseX, mBoard->mPrevMouseY, &aHitResult);
        if (aHitResult.mObjectType == GameObjectType::OBJECT_TYPE_NONE && mBoard->mPrevMouseY >= 80)
        {
        g->DrawImageCel(IMAGE_COBCANNON_TARGET, -11, 7, 0);
        }
    }
}

void CursorObject::Die()  // 没有程序呼叫它，测试版与 1051 的执行档里都没有它的函数体；测试版 Update（第 54～77 行）与 Draw（第 80 行起）之间放不下，位置是选的
{
    mApp->RemoveReanimation(mReanimCursorID);
}

