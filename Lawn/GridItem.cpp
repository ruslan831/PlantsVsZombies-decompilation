#include "Precompile.h"   
#include "Board.h"
#include "Zombie.h"  // 见 Board.h：测试版 GridItem.obj 有 Zombie.h 的记录
#include "GridItem.h"
#include "Challenge.h"
#include "ZenGarden.h"
#include "../LawnApp.h"
#include "SeedPacket.h"
#include "CursorObject.h"
#include "../Resources.h"
#include "MessageWidget.h"
#include "System/ReanimationLawn.h"
#include "../Sexy.TodLib/TodFoley.h"
#include "../Sexy.TodLib/Reanimator.h"
#include "../Sexy.TodLib/TodParticle.h"
#include "../SexyAppFramework/WidgetManager.h"

using namespace Sexy;

GridItem::GridItem()  //0x44CFA0
{
    mApp = (LawnApp*)gSexyAppBase;  // [1051] 照成员声明的顺序赋值（原为 mApp、mPosX、mPosY、mBoard、mGoalX、mGoalY、mGridItemType…）：原版 0x44CFA0 先取 gSexyAppBase 再 fldz
    mBoard = mApp->mBoard;
    mGridItemType = GridItemType::GRIDITEM_NONE;
    mGridX = 0;
    mGridY = 0;
    mGridItemCounter = 0;
    mRenderOrder = 0;
    mDead = false;
    mPosX = 0.0f;
    mPosY = 0.0f;
    mGoalX = 0.0f;
    mGoalY = 0.0f;
    mGridItemReanimID = ReanimationID::REANIMATIONID_NULL;
    mGridItemParticleID = ParticleSystemID::PARTICLESYSTEMID_NULL;
    mZombieType = ZombieType::ZOMBIE_INVALID;
    mSeedType = SeedType::SEED_NONE;
    mScaryPotType = ScaryPotType::SCARYPOT_NONE;
    mHighlighted = false;
    mTransparentCounter = 0;
    mSunCount = 0;
    mMotionTrailCount = 0;
}

void GridItem::GridItemDie()  //0x44D000
{
    mDead = true;
    
    Reanimation* aGridItemReanim = mApp->ReanimationTryToGet(mGridItemReanimID);

    if (aGridItemReanim)
    {
        aGridItemReanim->ReanimationDie();
        mGridItemReanimID = ReanimationID::REANIMATIONID_NULL;
    }

    TodParticleSystem* aGridItemParticle = mApp->ParticleTryToGet(mGridItemParticleID);

    if (aGridItemParticle)
    {
        aGridItemParticle->ParticleSystemDie();
        mGridItemParticleID = ParticleSystemID::PARTICLESYSTEMID_NULL;  // [1051] 44D063 把编号清零（测试版 4486DA 也是）
    }
}

void GridItem::DrawGridItemOverlay(Graphics* g)  //0x44D070
{
    if (mGridItemType == GridItemType::GRIDITEM_STINKY)
    {


        if (mBoard->mCursorObject->mCursorType == CursorType::CURSOR_TYPE_CHOCOLATE && !mApp->mZenGarden->IsStinkyHighOnChocolate())
        {
            g->DrawImage(IMAGE_PLANTSPEECHBUBBLE, mPosX + 50.0f, mPosY - 36.0f);
            TodDrawImageScaledF(g, IMAGE_CHOCOLATE, mPosX + 63.0f, mPosY - 28.0f, 0.44f, 0.44f);
        }
    }

}

// 空行和行尾的说明是为了让语句落在测试版行号表的行上；断言把 __LINE__ 推进 TodAssertFailed 的参数，所以行号也是测试版机器码的一部分。增删行数不影响 1051。





























//0x44D140
void GridItem::DrawGridItem(Graphics* g)
{
    switch (mGridItemType)
    {
    case GridItemType::GRIDITEM_GRAVESTONE:         DrawGraveStone(g);                              break;
    case GridItemType::GRIDITEM_CRATER:             DrawCrater(g);                                  break;
    case GridItemType::GRIDITEM_LADDER:             DrawLadder(g);                                  break;
    case GridItemType::GRIDITEM_BRAIN:              g->DrawImageF(IMAGE_BRAIN, mPosX, mPosY);       break;
    case GridItemType::GRIDITEM_IZOMBIE_BRAIN:      DrawIZombieBrain(g);                            break;  // [1051] 上游写在蜗牛之后。原版函数体的次序：脑子之后、恐怖罐之前（44D1F4），蜗牛（return）排在最后
    case GridItemType::GRIDITEM_SCARY_POT:          DrawScaryPot(g);                                break;
    case GridItemType::GRIDITEM_SQUIRREL:           DrawSquirrel(g);                                break;  // 测试版 4499D0 也呼叫（griditem.cpp:110 call DrawSquirrel）；DrawSquirrel 不画图（见下），原版跳转表 44D218 第 8 项直接到共用结尾（[1051]）
    // 空的 case 至少要有一个排在蜗牛之后，测试版模式才与 4499D0 逐指令相同；像这里四个都在蜗牛之前时 77 条里差 46 条。编 1051 时两种排法机器码相同（对照建置）
    case GridItemType::GRIDITEM_PORTAL_CIRCLE:                                                      break;
    case GridItemType::GRIDITEM_PORTAL_SQUARE:                                                      break;
    case GridItemType::GRIDITEM_ZEN_TOOL:                                                           break;
    case GridItemType::GRIDITEM_RAKE:                                                               break;
    case GridItemType::GRIDITEM_STINKY:             DrawStinky(g);                                  return;  // [1051] 原版画完蜗牛直接返回（原为 break）
    default:                                        TOD_ASSERT();                                   break;
    }

    Reanimation* aGridItemReanim = mApp->ReanimationTryToGet(mGridItemReanimID);
    if (aGridItemReanim)
    {
        aGridItemReanim->Draw(g);
    }

    TodParticleSystem* aGridItemParticle = mApp->ParticleTryToGet(mGridItemParticleID);
    if (aGridItemParticle)
    {
        aGridItemParticle->Draw(g);
    }
}

void GridItem::UpdateBrain()
{
    if (mGridItemState == GridItemState::GRIDITEM_STATE_BRAIN_SQUISHED)
    {
        mGridItemCounter--;
        if (mGridItemCounter <= 0)
        {
            GridItemDie();
        }
    }

    if (mTransparentCounter > 0)
    {
        mTransparentCounter--;
    }
}



//0x44D250
void GridItem::DrawIZombieBrain(Graphics* g)
{
    if (mGridItemState == GridItemState::GRIDITEM_STATE_BRAIN_SQUISHED)
    {
        TodDrawImageScaledF(g, IMAGE_BRAIN, mPosX, mPosY + 20.0f, 1.0f, 0.25f);
        return;
    }

    if (mBoard->mAdvice->mDuration > 0 && mBoard->mHelpIndex == AdviceType::ADVICE_I_ZOMBIE_EAT_ALL_BRAINS)
    {
        Color aFlashingColor = GetFlashingColor(mBoard->mMainCounter, 75);
        g->SetColorizeImages(true);
        g->SetColor(aFlashingColor);
    }

    g->DrawImageF(IMAGE_BRAIN, mPosX, mPosY);

    if (mTransparentCounter > 0)
    {
        g->SetDrawMode(Graphics::DRAWMODE_ADDITIVE);
        g->SetColorizeImages(true);
        int aAlpha = ClampInt(mTransparentCounter * 3, 0, 255);
        g->SetColor(Color(255, 255, 255, aAlpha));

        g->DrawImageF(IMAGE_BRAIN, mPosX, mPosY);

        g->SetDrawMode(Graphics::DRAWMODE_NORMAL);
        g->SetColorizeImages(false);
    }

    g->SetColorizeImages(false);
}

void GridItem::DrawGraveStone(Graphics* g)  //0x44D3A0
{
    if (mGridItemCounter <= 0)
        return;



    int aHeightPosition = TodAnimateCurve(0, 100, mGridItemCounter, 1000, 0, TodCurves::CURVE_EASE_IN_OUT);

    int aGridCelLook = mBoard->mGridCelLook[mGridX][mGridY];
    int aGridCelOffsetX = mBoard->mGridCelOffset[mGridX][mGridY][0];
    int aGridCelOffsetY = mBoard->mGridCelOffset[mGridX][mGridY][1];

    int aCelWidth = IMAGE_TOMBSTONES->GetCelWidth();
    int aCelHeight = IMAGE_TOMBSTONES->GetCelHeight();
    int aGraveCol = aGridCelLook % 5;
    int aGraveRow;
    if (mGridY == 0)
    {
        aGraveRow = 1;
    }
    else if (mGridItemState == GridItemState::GRIDITEM_STATE_GRAVESTONE_SPECIAL)
    {
        aGraveRow = 0;
    }
    else
    {
        aGraveRow = 2 + aGridCelLook % 2;
    }

    int aVisibleHeight = TodAnimateCurve(0, 1000, aHeightPosition, aCelHeight, 0, TodCurves::CURVE_EASE_IN_OUT);
    int aExtraBottomClip = TodAnimateCurve(0, 50, aHeightPosition, 0, 14, TodCurves::CURVE_EASE_IN_OUT);
    int aVisibleHeightDirt = TodAnimateCurve(500, 1000, aHeightPosition, aCelHeight, 0, TodCurves::CURVE_EASE_IN_OUT);
    int aExtraTopClip = 0;


    Plant* aPlant = mBoard->GetTopPlantAt(mGridX, mGridY, PlantPriority::TOPPLANT_ONLY_NORMAL_POSITION);


    if (aPlant && aPlant->mState == PlantState::STATE_GRAVEBUSTER_EATING)
    {
        aExtraTopClip = TodAnimateCurveFloat(400, 0, aPlant->mStateCountdown, 10.0f, 40.0f, TodCurves::CURVE_LINEAR);
    }

    Rect aSrcRect(aCelWidth * aGraveCol, aCelHeight * aGraveRow + aExtraTopClip, aCelWidth, aVisibleHeight - aExtraBottomClip - aExtraTopClip);
    Rect aSrcRectDirt(aCelWidth * aGraveCol, aCelHeight * aGraveRow, aCelWidth, aVisibleHeightDirt);

    int x = mBoard->GridToPixelX(mGridX, mGridY) + aGridCelOffsetX - 4;
    int y = mBoard->GridToPixelY(mGridX, mGridY) + aCelHeight + aGridCelOffsetY - 9;

    g->DrawImage(IMAGE_TOMBSTONES, x, y - aVisibleHeight + aExtraTopClip, aSrcRect);

    g->DrawImage(IMAGE_TOMBSTONE_MOUNDS, x, y - aVisibleHeightDirt, aSrcRectDirt);
}

void GridItem::DrawStinky(Graphics* g)  //0x44D690
{
    Reanimation* aStinkyReanim = mApp->ReanimationGet(mGridItemReanimID);
    float aOriginalTime = aStinkyReanim->mAnimTime;


    TOD_ASSERT(mMotionTrailCount <= NUM_MOTION_TRAIL_FRAMES);  // 原为 <。测试版 GridItem::DrawStinky 的条件字串是 mMotionTrailCount <= NUM_MOTION_TRAIL_FRAMES
    for (int i = mMotionTrailCount - 1; i >= 0; i--)
    {
        if (i % 2)
        {
            MotionTrailFrame& aFrame = mMotionTrailFrames[i];




            float aDiffX = aFrame.mPosX - mPosX;
            float aDiffY = aFrame.mPosY - mPosY;

            int anAlpha = TodAnimateCurve(0, 11, i, 64, 16, TodCurves::CURVE_LINEAR);

            g->SetColor(Color(255, 255, 255, anAlpha));
            g->SetColorizeImages(true);
            aStinkyReanim->mAnimTime = aFrame.mAnimTime;

            g->mTransX += aDiffX;
            g->mTransY += aDiffY;
            aStinkyReanim->Draw(g);

            g->SetColorizeImages(false);
            g->mTransX -= aDiffX;
            g->mTransY -= aDiffY;
        }
    }
    aStinkyReanim->mAnimTime = aOriginalTime;

    if (mGridItemType == GridItemType::GRIDITEM_STINKY && mHighlighted)
    {
        aStinkyReanim->mEnableExtraAdditiveDraw = true;
        aStinkyReanim->mExtraAdditiveColor = Color(255, 255, 255, 196);
    }

    aStinkyReanim->Draw(g);

    aStinkyReanim->mEnableExtraAdditiveDraw = false;
}

void GridItem::DrawCrater(Graphics* g)  //0x44D860
{
    float aXPos = mBoard->GridToPixelX(mGridX, mGridY) - 8.0f;
    float aYPos = mBoard->GridToPixelY(mGridX, mGridY) + 40.0f;


    if (mGridItemCounter < 25)
    {
        int anAlpha = TodAnimateCurve(25, 0, mGridItemCounter, 255, 0, TodCurves::CURVE_LINEAR);
        g->SetColor(Color(255, 255, 255, anAlpha));
        g->SetColorizeImages(true);
    }


    bool fading = mGridItemCounter < 9000;
    Image* aImage = IMAGE_CRATER;
    int aCelCol = 0;

    if (mBoard->IsPoolSquare(mGridX, mGridY))
    {
        if (mBoard->StageIsNight())
        {
            aImage = IMAGE_CRATER_WATER_NIGHT;
        }
        else
        {
            aImage = IMAGE_CRATER_WATER_DAY;
        }

        if (fading)
        {
            aCelCol = 1;
        }

        float aPos = mGridY * PI + PI * 0.25f * mGridX;  // 说明见档尾（GridItem::DrawCrater）
        float aTime = PI * 2.0f * mBoard->mMainCounter / 200.0f;
        float aWaveOffset = sin(aPos + aTime) * 2.0f;  // [1051] 44DA04 fadd st,st、44DA06 fstp dword [esp+24h]：乘积先存成 float 再加到 aYPos（44DA0E）。sin 的结果已是 float，乘 2 是精确的，数值不变
        aYPos += aWaveOffset;
    }

    else if (mBoard->StageHasRoof())
    {
        if (mGridX < 5)
        {
            aImage = IMAGE_CRATER_ROOF_LEFT;
            aXPos += 16.0f;
            aYPos += -16.0f;
        }
        else
        {
            aImage = IMAGE_CRATER_ROOF_CENTER;
            aXPos += 18.0f;
            aYPos += -9.0f;
        }

        if (fading)
        {
            aCelCol = 1;
        }
    }
    else if (mBoard->StageIsNight())
    {
        aCelCol = 1;

        if (fading)
        {
            aImage = IMAGE_CRATER_FADING;
        }

    }

    else if (fading)
    {
        aImage = IMAGE_CRATER_FADING;
    }


    TodDrawImageCelF(g, aImage, aXPos, aYPos, aCelCol, 0);

    g->SetColorizeImages(false);
}

void GridItem::DrawScaryPot(Graphics* g)  //0x44DB00
{
    int aImageCol = (int)mGridItemState - (int)GridItemState::GRIDITEM_STATE_SCARY_POT_QUESTION;
    TOD_ASSERT(aImageCol >= 0 && aImageCol < 3);

    int aXPos = mBoard->GridToPixelX(mGridX, mGridY) - 5;
    int aYPos = mBoard->GridToPixelY(mGridX, mGridY) - 15;

    TodDrawImageCelCenterScaledF(g, IMAGE_PLANTSHADOW2, aXPos - 5.0f, aYPos + 72.0f, 0, 1.3f, 1.3f);

    if (mTransparentCounter > 0)
    {
        g->DrawImageCel(IMAGE_SCARY_POT, aXPos, aYPos, aImageCol, 0);

        Graphics aInsideGraphics(*g);

        if (mScaryPotType == ScaryPotType::SCARYPOT_SEED)
        {
            aInsideGraphics.mScaleX = 0.7f;
            aInsideGraphics.mScaleY = 0.7f;
            DrawSeedPacket(&aInsideGraphics, aXPos + 23.0f, aYPos + 33.0f, mSeedType, SeedType::SEED_NONE, 0.0f, 255, false, false);
        }
        else if (mScaryPotType == ScaryPotType::SCARYPOT_ZOMBIE)
        {
            aInsideGraphics.mScaleX = 0.4f;
            aInsideGraphics.mScaleY = 0.4f;
            float aOffsetX = 6.0f;
            float aOffsetY = 19.0f;


            if (mZombieType == ZombieType::ZOMBIE_FOOTBALL)
            {
                aInsideGraphics.mScaleX = 0.4f;
                aInsideGraphics.mScaleY = 0.4f;
                aOffsetX = 1.0f;
                aOffsetY = 16.0f;
            }

            if (mZombieType == ZombieType::ZOMBIE_GARGANTUAR)
            {
                aInsideGraphics.mScaleX = 0.3f;
                aInsideGraphics.mScaleY = 0.3f;
                aOffsetX += 9.0f;
                aOffsetY += 7.0f;
            }

            mApp->mReanimatorCache->DrawCachedZombie(&aInsideGraphics, aXPos + aOffsetX, aYPos + aOffsetY, mZombieType);
        }
        else if (mScaryPotType == ScaryPotType::SCARYPOT_SUN)
        {
            int aSuns = mBoard->mChallenge->ScaryPotterCountSunInPot(this);

            Reanimation aReanim;
            aReanim.ReanimationInitializeType(0.0f, 0.0f, ReanimationType::REANIM_SUN);
            aReanim.OverrideScale(0.5f, 0.5f);

            for (int i = 0; i < aSuns; i++)
            {
                float aOffsetX = 42.0f;
                float aOffsetY = 62.0f;
                switch (i)
                {
                case 1:     aOffsetX += 3.0f;       aOffsetY -= 20.0f;          break;
                case 2:     aOffsetX -= 6.0f;       aOffsetY -= 10.0f;          break;
                case 3:     aOffsetX += 6.0f;       aOffsetY -= 5.0f;           break;
                case 4:     aOffsetX += 5.0f;       aOffsetY -= 15.0f;          break;
                }
                aReanim.SetPosition(aXPos + aOffsetX, aYPos + aOffsetY);
                aReanim.Draw(g);
            }
        }

        int aAlpha = TodAnimateCurve(0, 50, mTransparentCounter, 255, 58, TodCurves::CURVE_LINEAR);

        g->SetColorizeImages(true);
        g->SetColor(Color(255, 255, 255, aAlpha));
    }

    g->DrawImageCel(IMAGE_SCARY_POT, aXPos, aYPos, aImageCol, 1);

    if (mHighlighted)
    {
        g->SetDrawMode(Graphics::DRAWMODE_ADDITIVE);
        g->SetColorizeImages(true);

        if (mTransparentCounter == 0)
        {
            g->SetColor(Color(255, 255, 255, 196));
        }

        g->DrawImageCel(IMAGE_SCARY_POT, aXPos, aYPos, aImageCol, 1);

        g->SetDrawMode(Graphics::DRAWMODE_NORMAL);
    }

    g->SetColorizeImages(false);
}

void GridItem::DrawLadder(Graphics* g)  //0x44DFD0
{
    int aXPos = mBoard->GridToPixelX(mGridX, mGridY);
    int aYPos = mBoard->GridToPixelY(mGridX, mGridY);
    TodDrawImageScaledF(g, IMAGE_REANIM_ZOMBIE_LADDER_5, aXPos + 25.0f, aYPos - 4.0f, 0.8f, 0.8f);
}

void GridItem::AddGraveStoneParticles()  //0x44E090
{
    int aXOffset = mBoard->mGridCelOffset[mGridX][mGridY][0];
    int aYOffset = mBoard->mGridCelOffset[mGridX][mGridY][1];

    int aXPos = mBoard->GridToPixelX(mGridX, mGridY) + 14 + aXOffset;
    int aYPos = mBoard->GridToPixelY(mGridX, mGridY) + 78 + aYOffset;
    mApp->AddTodParticle(aXPos, aYPos, mRenderOrder + 1, ParticleEffect::PARTICLE_GRAVE_STONE_RISE);
    mApp->PlayFoley(FoleyType::FOLEY_DIRT_RISE);
}

void GridItem::OpenPortal()  //0x44E1B0
{
    float aXPos = mGridX * 80.0f - 6.0f;
    float aYPos = mBoard->GridToPixelY(0, mGridY) - 65.0f;

    Reanimation* aPortalReanim = mApp->ReanimationTryToGet(mGridItemReanimID);

    if (aPortalReanim == NULL)
    {
        ReanimationType aReanimType = ReanimationType::REANIM_PORTAL_CIRCLE;

        if (mGridItemType == GridItemType::GRIDITEM_PORTAL_SQUARE)
        {
            aYPos += 25.0f;
            aXPos -= 4.0f;
            aReanimType = ReanimationType::REANIM_PORTAL_SQUARE;
        }

        aPortalReanim = mApp->AddReanimation(aXPos, aYPos, 0, aReanimType);
        aPortalReanim->mIsAttachment = true;
        mGridItemReanimID = mApp->ReanimationGetID(aPortalReanim);
    }
    else
    {
        aPortalReanim->SetPosition(aXPos, aYPos);
    }

    TodParticleSystem* aPortalParticle = mApp->ParticleTryToGet(mGridItemParticleID);

    if (aPortalParticle)
    {
        aPortalParticle->ParticleSystemDie();
        mGridItemParticleID = ParticleSystemID::PARTICLESYSTEMID_NULL;
    }

    aPortalReanim->PlayReanim("anim_appear", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 0, 12.0f);
    mApp->PlayFoley(FoleyType::FOLEY_PORTAL);
}

void GridItem::ClosePortal()  //0x44E360
{
    Reanimation* aPortalReanim = mApp->ReanimationTryToGet(mGridItemReanimID);

    if (aPortalReanim)
    {
        aPortalReanim->PlayReanim("anim_dissapear", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 0, 12.0f);  // [1051] 原为 "anim_disappear"（原版就拼成 dissapear）
    }

    TodParticleSystem* aPortalParticle = mApp->ParticleTryToGet(mGridItemParticleID);

    if (aPortalParticle)
    {
        aPortalParticle->ParticleSystemDie();
        mGridItemParticleID = ParticleSystemID::PARTICLESYSTEMID_NULL;
    }

    mGridItemState = GridItemState::GRIDITEM_STATE_PORTAL_CLOSED;
}
// 上游这里有 GridItem::IsOpenPortal()；测试版的类别没有这个成员，这里把条件直接写在 Challenge.cpp 的使用处
void GridItem::UpdatePortal()  //0x44E400
{
    Reanimation* aPortalReanim = mApp->ReanimationGet(mGridItemReanimID);

    if (mGridItemState == GridItemState::GRIDITEM_STATE_PORTAL_CLOSED)
    {
        if (aPortalReanim->mLoopCount > 0)
        {
            GridItemDie();
        }
    }

    else if (aPortalReanim->mLoopType == ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD && aPortalReanim->mLoopCount > 0)
    {
        aPortalReanim->PlayReanim("anim_pulse", ReanimLoopType::REANIM_LOOP, 0, 12.0f);


        ParticleEffect aEffect = ParticleEffect::PARTICLE_PORTAL_CIRCLE;
        float aXPos = mGridX * 80.0f + 13.0f;
        float aYPos = mBoard->GridToPixelY(0, mGridY) - 39.0f;

        if (mGridItemType == GridItemType::GRIDITEM_PORTAL_SQUARE)
        {
            aEffect = ParticleEffect::PARTICLE_PORTAL_SQUARE;
            aXPos -= 8.0f;
            aYPos += 15.0f;
        }

        TodParticleSystem* aParticle = mApp->AddTodParticle(aXPos, aYPos, 0, aEffect);
        mGridItemParticleID = mApp->ParticleGetID(aParticle);
    }
}

void GridItem::UpdateScaryPot()  //0x44E520
{
    if (mApp->mTodCheatKeys && mApp->mWidgetManager->mKeyDown[(int)KeyCode::KEYCODE_SHIFT])
    {
        if (mTransparentCounter < 50)
        {
            mTransparentCounter++;
        }
        return;
    }

    for (Plant* aPlant = NULL; mBoard->IteratePlants(aPlant); )
    {
        if (aPlant->mSeedType != SeedType::SEED_PLANTERN)  // [1051] 44E578～44E5B6：每个条件 jne/je/jg 直接回循环开头，只有一份 IteratePlants 调用
            continue;



        if (aPlant->NotOnGround())
            continue;



        int aSquareDistance = max(abs(aPlant->mPlantCol - mGridX), abs(aPlant->mRow - mGridY));
        if (aSquareDistance > 1)
            continue;



        if (mTransparentCounter < 50)
        {
            mTransparentCounter++;
        }
        return;
    }

    if (mTransparentCounter > 0)
    {
        mTransparentCounter--;
    }
}

void GridItem::Update()  //0x44E5E0
{
    Reanimation* aGridItemReanim = mApp->ReanimationTryToGet(mGridItemReanimID);

    if (aGridItemReanim)
    {
        aGridItemReanim->Update();
    }

    TodParticleSystem* aGridItemParticle = mApp->ParticleTryToGet(mGridItemParticleID);

    if (aGridItemParticle)
    {
        aGridItemParticle->Update();
    }

    if (mGridItemType == GridItemType::GRIDITEM_PORTAL_CIRCLE || mGridItemType == GridItemType::GRIDITEM_PORTAL_SQUARE)
    {
        UpdatePortal();
    }

    if (mGridItemType == GridItemType::GRIDITEM_SCARY_POT)
    {
        UpdateScaryPot();
    }

    if (mGridItemType == GridItemType::GRIDITEM_RAKE)
    {
        UpdateRake();
    }

    if (mGridItemType == GridItemType::GRIDITEM_IZOMBIE_BRAIN)
    {
        UpdateBrain();
    }
}

void GridItem::DrawSquirrel(Graphics* g)
{
    int aXPos = mBoard->GridToPixelX(mGridX, mGridY);
    int aYPos = mBoard->GridToPixelY(mGridX, mGridY);

    if (mGridItemState == GridItemState::GRIDITEM_STATE_SQUIRREL_PEEKING)
    {
        aYPos += TodAnimateCurve(50, 0, mGridItemCounter, 0, -40, TodCurves::CURVE_BOUNCE_SLOW_MIDDLE);
    }
    else if (mGridItemState == GridItemState::GRIDITEM_STATE_SQUIRREL_RUNNING_UP)
    {
        aYPos += TodAnimateCurve(50, 0, mGridItemCounter, 100, 0, TodCurves::CURVE_EASE_IN);
    }
    else if (mGridItemState == GridItemState::GRIDITEM_STATE_SQUIRREL_RUNNING_DOWN)
    {
        aYPos += TodAnimateCurve(50, 0, mGridItemCounter, -100, 0, TodCurves::CURVE_EASE_IN);
    }
    else if (mGridItemState == GridItemState::GRIDITEM_STATE_SQUIRREL_RUNNING_LEFT)
    {
        aXPos += TodAnimateCurve(50, 0, mGridItemCounter, 80, 0, TodCurves::CURVE_EASE_IN);
    }
    else if (mGridItemState == GridItemState::GRIDITEM_STATE_SQUIRREL_RUNNING_RIGHT)
    {
        aXPos += TodAnimateCurve(50, 0, mGridItemCounter, -80, 0, TodCurves::CURVE_EASE_IN);
    }

    // 测试版 449370（griditem.cpp:670-696）算完位置就返回，没有 DrawImage；原为 g->DrawImage(IMAGE_SQUIRREL, aXPos, aYPos);
}  //        这个函数没有作用（GridToPixelX/Y、TodAnimateCurve 都没有副作用），有没有呼叫它结果都相同；1051 里 LTCG 把整个呼叫消掉（DrawGridItem 44D140 里没有）

Zombie* GridItem::RakeFindZombie()  //0x44E6A0
{
    Rect aRakeRect(mPosX, mPosY, 63, 80);

    for (Zombie* aZombie = NULL; mBoard->IterateZombies(aZombie); )
    {
        if (aZombie->IsDeadOrDying())  // 说明见档尾（GridItem::RakeFindZombie）
            continue;



        if (aZombie->IsBobsledTeamWithSled())
            continue;




        int aDiffY = aZombie->mRow - mGridY;

        if (aDiffY != 0)
            continue;



        if (!aZombie->EffectedByDamage(1U))
            continue;



        Rect aZombieRect = aZombie->GetZombieRect();
        int aOverlap = GetRectOverlap(aRakeRect, aZombieRect);

        if (aOverlap < 0)
            continue;



        return aZombie;
    }

    return NULL;
}

void GridItem::UpdateRake()  //0x44E780
{

    if (mGridItemState == GridItemState::GRIDITEM_STATE_RAKE_ATTRACTING || mGridItemState == GridItemState::GRIDITEM_STATE_RAKE_WAITING)
    {
        Zombie* aZombie = RakeFindZombie();
        if (aZombie)
        {
            Reanimation* aRakeReanim = mApp->ReanimationGet(mGridItemReanimID);
            aRakeReanim->mAnimRate = 20.0f;
            mGridItemCounter = 200;
            mGridItemState = GridItemState::GRIDITEM_STATE_RAKE_TRIGGERED;
            mApp->PlayFoley(FoleyType::FOLEY_SWING);
        }
    }
    else if (mGridItemState == GridItemState::GRIDITEM_STATE_RAKE_TRIGGERED)
    {
        Reanimation* aRakeReanim = mApp->ReanimationGet(mGridItemReanimID);  // [1051] 原为 if (aRakeReanim && aRakeReanim->ShouldTriggerTimedEvent(0.8f))。原版 44E79B～44E7C0： 内联的 ReanimationGet 算出位址之后直接 call 473B70，没有判断空指针（ReanimationGet 本来就不会回传 NULL）
        if (aRakeReanim->ShouldTriggerTimedEvent(0.8f))
        {
            Zombie* aZombie = RakeFindZombie();
            if (aZombie)
            {
                aZombie->TakeDamage(1800, 0U);
                mApp->PlayFoley(FoleyType::FOLEY_BONK);
            }
        }

        mGridItemCounter--;
        if (mGridItemCounter == 0)
        {
            GridItemDie();
        }
    }
}

// ======== 档尾的说明 ========
// 正文的行大多照测试版的行号表排，有些地方没有空行可放说明：那些说明写在这里，按函数分段，
// 正文原处的行尾有记号。
//
// ---- GridItem::DrawCrater ----
// [1051] 原为 mGridX * PI * 0.25f、mMainCounter * PI * 2.0f / 200.0f。原版 44D9C5 fmul qword [679500h]（＝0.785398185，PI*0.25f 折好的常数）、
//        44D9DB fmul qword [6794F0h]（＝6.28318548，PI*2.0f）再 44D9E1 fdiv [200.0]，所以常数写在前面。乘法结合次序不同，只可能差最后一位
//
// ---- GridItem::RakeFindZombie ----
// [1051] 原为 if (!A && !B && C && D) { …; if (重叠 >= 0) return aZombie; }（循环体结尾走得到，编译器把 while 转成
// “先判断一次、末尾再判断”，IterateZombies 调用两份）。原版 44E6C4～44E75B 只有一份 call 41C8F0：每个不成立的条件
// 直接跳回循环开头（44E6E3 jne 44E6C4、44E701 jne、44E709 jne、44E714 je、44E755 jl 44E6C0），44E75B mov eax,esi
// （return aZombie）紧接在循环体后面，return NULL 在 44E767——即每个条件各写一个 continue、循环体最后一句是无条件的 return
