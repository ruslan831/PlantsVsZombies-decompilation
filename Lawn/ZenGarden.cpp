#include "Precompile.h"   
#include <time.h>
#include "Plant.h"
#include "Board.h"
#include "Zombie.h"  // 见 Board.h：测试版 ZenGarden.obj 有 Zombie.h 的记录
#include "Challenge.h"
#include "ZenGarden.h"
#include "../LawnApp.h"
#include "CursorObject.h"
#include "System/Music.h"
#include "Widget/GameButton.h"
#include "System/PlayerInfo.h"
#include "Widget/LawnDialog.h"
#include "Widget/StoreScreen.h"
#include "System/ReanimationLawn.h"
#include "../Sexy.TodLib/TodFoley.h"
#include "../Sexy.TodLib/Reanimator.h"
#include "../Sexy.TodLib/Attachment.h"
#include "../Sexy.TodLib/TodParticle.h"
#include "../Sexy.TodLib/EffectSystem.h"
#include "../SexyAppFramework/Graphics.h"
#include "../Sexy.TodLib/TodStringFile.h"
const float STINKY_COIN_OFFSET_Y = 30.0f;  // 上游没有这个常数：名字依测试版 PDB（ZenGarden.obj 的 S_LDATA32，667164，值 30.0）；1051 的 .rdata 66541C。史汀奇走向金币的四处（StinkyPickGoal 三处、StinkyUpdate 一处）原为 mPosY + 30.0f，机器码相同。
SpecialGridPlacement gGreenhouseGridPlacement[] =  //0x69DE50  // 说明见档尾（三个 …GridPlacement 阵列）
{
    {  73,  73, 0, 0 },
    { 155,  71, 1, 0 },
    { 239,  68, 2, 0 },
    { 321,  73, 3, 0 },
    { 406,  71, 4, 0 },
    { 484,  67, 5, 0 },
    { 566,  70, 6, 0 },
    { 648,  72, 7, 0 },
    {  67, 168, 0, 1 },
    { 150, 165, 1, 1 },
    { 232, 170, 2, 1 },
    { 314, 175, 3, 1 },
    { 416, 173, 4, 1 },
    { 497, 170, 5, 1 },
    { 578, 164, 6, 1 },
    { 660, 168, 7, 1 },
    {  41, 268, 0, 2 },
    { 130, 266, 1, 2 },
    { 219, 260, 2, 2 },
    { 310, 266, 3, 2 },
    { 416, 267, 4, 2 },
    { 504, 261, 5, 2 },
    { 594, 265, 6, 2 },
    { 684, 269, 7, 2 },
    {  37, 371, 0, 3 },
    { 124, 369, 1, 3 },
    { 211, 368, 2, 3 },
    { 302, 369, 3, 3 },
    { 425, 375, 4, 3 },
    { 512, 368, 5, 3 },
    { 602, 365, 6, 3 },
    { 691, 368, 7, 3 }
};
SpecialGridPlacement gMushroomGridPlacement[] = {  //0x69E050
    { 110, 441, 0, 0 },
    { 237, 360, 1, 0 },
    { 298, 458, 2, 0 },
    { 355, 296, 3, 0 },
    { 387, 203, 4, 0 },
    { 460, 385, 5, 0 },
    { 486, 478, 6, 0 },
    { 552, 283, 7, 0 }
};
SpecialGridPlacement gAquariumGridPlacement[] = {  //0x69E0D0
    { 113, 185, 0, 0 },
    { 306, 85, 1, 0 },  // [1051] 原为 (306, 120)
    { 356, 213, 2, 0 },  // [1051] 原为 (356, 270)
    { 522, 105, 3, 0 },  // [1051] 原为 (622, 120)
    { 669, 270, 4, 0 },
    { 122, 355, 5, 0 },
    { 365, 458, 6, 0 },
    { 504, 417, 7, 0 }
};
ZenGarden::ZenGarden()
{
    mApp = (LawnApp*)gSexyAppBase;
    mBoard = NULL;
    mGardenType = GardenType::GARDEN_MAIN;
}
void ZenGarden::DrawPottedPlantIcon(Graphics* g, float x, float y, PottedPlant* thePottedPlant)  //0x51D0E0
{
    DrawPottedPlant(g, x, y, thePottedPlant, 0.7f, true);
}
void ZenGarden::DrawPottedPlant(Graphics* g, float x, float y, PottedPlant* thePottedPlant, float theScale, bool theDrawPot)  //0x51D110
{
    Graphics aPottedPlantG(*g);
    aPottedPlantG.mScaleX = theScale;
    aPottedPlantG.mScaleY = theScale;

    DrawVariation aPlantVariation = DrawVariation::VARIATION_NORMAL;
    SeedType aSeedType = thePottedPlant->mSeedType;
    if (thePottedPlant->mPlantAge == PottedPlantAge::PLANTAGE_SPROUT)
    {
        aSeedType = SeedType::SEED_SPROUT;
        if (thePottedPlant->mSeedType != SeedType::SEED_MARIGOLD)
        {
            aPlantVariation = DrawVariation::VARIATION_SPROUT_NO_FLOWER;
        }
    }
    else if (aSeedType == SeedType::SEED_TANGLEKELP && thePottedPlant->mWhichZenGarden == GardenType::GARDEN_AQUARIUM)  // 原为一个分支 ((TANGLEKELP || SEASHROOM) && 水族馆)。原版 51D185 水族馆判断不成立时直接 jne 51D1A0，越过 51D191 的阳光菇判断：两支各自判断（各自知道 aSeedType 的值、跳过阳光菇的比较），再合并成一份。条件没有副作用，结果相同
    {
        aPlantVariation = DrawVariation::VARIATION_AQUARIUM;
    } else if (aSeedType == SeedType::SEED_SEASHROOM && thePottedPlant->mWhichZenGarden == GardenType::GARDEN_AQUARIUM) { aPlantVariation = DrawVariation::VARIATION_AQUARIUM; }  // 见上一支的说明（写在同一行以对齐行号）
    else if (aSeedType == SeedType::SEED_SUNSHROOM)  // [1051] 上游和测试版都没有这一支；原版 51D191～51D196：阳光菇用绘制变体 18（VARIATION_BIGIDLE）
    {
        aPlantVariation = DrawVariation::VARIATION_BIGIDLE;
    }
    else
    {
        aPlantVariation = thePottedPlant->mDrawVariation;
    }

    float aOffsetX = 0.0f;
    float aOffsetY = PlantDrawHeightOffset(mBoard, NULL, aSeedType, -1, -1);
    if (theDrawPot)
    {
        float aPotHeight = PlantDrawHeightOffset(mBoard, NULL, SeedType::SEED_FLOWERPOT, -1, -1);  // [1051] 原为直接写在 += 的右边。原版 51D1E0 call 在 51D1EB 算 theScale 那一式之前
        float aPotOffsetY = theScale * 0.0f - 0.0f + 0.0f;
        aPotOffsetY += aPotHeight;

        DrawVariation aPotVariation2 = DrawVariation::VARIATION_ZEN_GARDEN;
        if (Plant::IsAquatic(aSeedType))
        {
            aPotVariation2 = DrawVariation::VARIATION_ZEN_GARDEN_WATER;
        }

        Plant::DrawSeedType(&aPottedPlantG, SeedType::SEED_FLOWERPOT, SeedType::SEED_NONE, aPotVariation2, x, y + aPotOffsetY * theScale);
    }

    if (thePottedPlant->mFacing == PottedPlant::FacingDirection::FACING_LEFT)
    {
        aPottedPlantG.mScaleX = -theScale;
        aOffsetX += 80.0f * theScale;
    }

    if (thePottedPlant->mPlantAge == PottedPlantAge::PLANTAGE_SMALL)
    {
        aOffsetX += 20.0f * aPottedPlantG.mScaleX;
        aOffsetY += 40.0f * aPottedPlantG.mScaleY;
        aPottedPlantG.mScaleX *= 0.5f;
        aPottedPlantG.mScaleY *= 0.5f;
    }
    else if (thePottedPlant->mPlantAge == PottedPlantAge::PLANTAGE_MEDIUM)
    {
        aOffsetX += 10.0f * aPottedPlantG.mScaleX;
        aOffsetY += 20.0f * aPottedPlantG.mScaleY;
        aPottedPlantG.mScaleX *= 0.75f;
        aPottedPlantG.mScaleY *= 0.75f;
    }

    if (theDrawPot)
    {
        aOffsetY += PlantFlowerPotHeightOffset(aSeedType, theScale);
    }
    aOffsetY += PlantPottedDrawHeightOffset(aSeedType, aPottedPlantG.mScaleY);

    Plant::DrawSeedType(&aPottedPlantG, aSeedType, SeedType::SEED_NONE, aPlantVariation, x + aOffsetX, y + aOffsetY);
}
Plant* ZenGarden::PlacePottedPlant(int thePottedPlantIndex)  //0x51D3A0  // 名字照测试版 PDB：aPlantReanim→aBodyReanim
{
    PottedPlant* aPottedPlant = PottedPlantFromIndex(thePottedPlantIndex);
    SeedType aSeedType = aPottedPlant->mSeedType;
    if (aPottedPlant->mPlantAge == PottedPlantAge::PLANTAGE_SPROUT)
    {
        aSeedType = SeedType::SEED_SPROUT;
    }

    bool needPot = true;
    if (mGardenType == GardenType::GARDEN_MUSHROOM && !Plant::IsAquatic(aSeedType))
    {
        needPot = false;
    }
    else if (mGardenType == GardenType::GARDEN_AQUARIUM)
    {
        needPot = false;
    }

    if (needPot)
    {
        Plant* aPot = mBoard->NewPlant(aPottedPlant->mX, aPottedPlant->mY, SeedType::SEED_FLOWERPOT, SeedType::SEED_NONE);
        aPot->mRenderOrder = Board::MakeRenderOrder(RenderLayer::RENDER_LAYER_PLANT, 0, aPot->mY);
        aPot->mStateCountdown = 0;

        Reanimation* aPotReanim = mApp->ReanimationGet(aPot->mBodyReanimID);
        if (Plant::IsAquatic(aSeedType))
        {
            aPotReanim->SetFramesForLayer("anim_waterplants");
        }
        else
        {
            aPotReanim->SetFramesForLayer("anim_zengarden");
        }
    }

    Plant* aPlant = mBoard->NewPlant(aPottedPlant->mX, aPottedPlant->mY, aSeedType, SeedType::SEED_NONE);
    aPlant->mPottedPlantIndex = thePottedPlantIndex;
    aPlant->mRenderOrder = Board::MakeRenderOrder(RenderLayer::RENDER_LAYER_PLANT, 0, aPlant->mY + 1);
    aPlant->mStateCountdown = 0;

    Reanimation* aBodyReanim = mApp->ReanimationTryToGet(aPlant->mBodyReanimID);
    if (aBodyReanim)
    {
        if (aSeedType == SeedType::SEED_SPROUT)
        {
            if (aPottedPlant->mSeedType != SeedType::SEED_MARIGOLD)
            {
                aBodyReanim->SetFramesForLayer("anim_idle_noflower");
            }
        }
        else if ((aSeedType == SeedType::SEED_TANGLEKELP || aSeedType == SeedType::SEED_SEASHROOM) && mGardenType == GardenType::GARDEN_AQUARIUM)
        {
            aBodyReanim->SetFramesForLayer("anim_idle_aquarium");
        }
        // 原为 else if (aPottedPlant->mDrawVariation != VARIATION_NORMAL)。测试版 51B086 是无条件的 else；1051 51D556 test edi,edi / je
        //        是 LTCG 把 UpdateReanimationForVariation 开头的判断搬到了呼叫点
        else
        {
            mApp->mReanimatorCache->UpdateReanimationForVariation(aBodyReanim, aPottedPlant->mDrawVariation);
        }

        aPlant->UpdateReanim();
        aBodyReanim->Update();
    }

    PlantSetLaunchCounter(aPlant);
    UpdatePlantEffectState(aPlant);
    return aPlant;
}

//0x51D5C0
void ZenGarden::RemovePottedPlant(Plant* thePlant)
{
    thePlant->Die();
    Plant* aPot = mBoard->GetTopPlantAt(thePlant->mPlantCol, thePlant->mRow, PlantPriority::TOPPLANT_ONLY_UNDER_PLANT);
    if (aPot)
    {
        aPot->Die();
    }
}

void ZenGarden::ZenGardenInitLevel(bool theJustSwitchingGardens)  //0x51D630
{
    mBoard = mApp->mBoard;

    for (int i = 0; i < mApp->mPlayerInfo->mNumPottedPlants; i++)
    {
        PottedPlant* aPottedPlant = PottedPlantFromIndex(i);

        if (aPottedPlant->mWhichZenGarden == mGardenType)
        {
            PlacePottedPlant(i);
        }
    }


    mBoard->mChallenge->mChallengeStateCounter = ZEN_GARDEN_FADE_DELAY;

    AddStinky();

    mApp->mMusic->StartGameMusic();
}

void ZenGarden::ZenGardenStart()
{
}

bool ZenGarden::PlantCanHaveChocolate(Plant* thePlant)  //0x51D6B0
{
    PottedPlant* aPottedPlant = PottedPlantFromIndex(thePlant->mPottedPlantIndex);
    if (aPottedPlant->mPlantAge != PottedPlantAge::PLANTAGE_FULL)  // 说明见档尾（ZenGarden::PlantCanHaveChocolate）
    {
        return false;
    }
    if (!WasPlantNeedFulfilledToday(aPottedPlant))
    {
        return false;
    }
    if (PlantHighOnChocolate(aPottedPlant))
    {
        return false;
    }
    return true;
}

bool ZenGarden::CanDropChocolate()  //0x51D710
{
    if (!HasPurchasedStinky())  // [1051] 原为 return A && B; 一句。原版两个条件各自返回（51D71F jne / 51D721 xor al,al / ret；51D730 cmp edx,0Ah / setl al / ret）
    {
        return false;
    }
    if (mApp->mPlayerInfo->mPurchases[(int)StoreItem::STORE_ITEM_CHOCOLATE] - PURCHASE_COUNT_OFFSET < 10)
        return true;
    return false;


}

bool ZenGarden::IsZenGardenFull(bool theIncludeDroppedPresents)  //0x51D740
{
    int aNumDroppedPresents = 0;

    if (mBoard && theIncludeDroppedPresents)
    {
        aNumDroppedPresents += mBoard->CountCoinByType(CoinType::COIN_AWARD_PRESENT);
        aNumDroppedPresents += mBoard->CountCoinByType(CoinType::COIN_PRESENT_PLANT);
    }

    int aNumPottedPlantsInGarden = 0;

    for (int i = 0; i < mApp->mPlayerInfo->mNumPottedPlants; i++)
    {
        PottedPlant* aPottedPlant = PottedPlantFromIndex(i);

        if (aPottedPlant->mWhichZenGarden == GardenType::GARDEN_MAIN)
        {


            aNumPottedPlantsInGarden++;
        }
    }
    if (aNumDroppedPresents + aNumPottedPlantsInGarden >= ZEN_MAX_GRIDSIZE_X * ZEN_MAX_GRIDSIZE_Y)
        return true;
    return false;


}

void ZenGarden::FindOpenZenGardenSpot(int& theSpotX, int& theSpotY)  //0x51D7B0
{
    TodWeightedGridArray aPicks[ZEN_MAX_GRIDSIZE_X * ZEN_MAX_GRIDSIZE_Y];
    int aPickCount = 0;
    for (int x = 0; x < ZEN_MAX_GRIDSIZE_X; x++)
    {
        for (int y = 0; y < ZEN_MAX_GRIDSIZE_Y; y++)
        {
            if (mApp->mCrazyDaveMessageIndex != -1)
            {
                if (x < 2 || y < 1)
                {
                    continue;  // 忽略被戴夫遮挡住的部分
                }
            }

            // [1051] 原为找到时 goto nextSpot（跳过加入 aPicks 的几句）。原版 51D81D je 51D83B 直接到 y++、mApp 每次由 [esp+10h] 重读（51D7F1）：
            bool aOccupied = false;  //        所以用旗标加 break
            for (int i = 0; i < mApp->mPlayerInfo->mNumPottedPlants; i++)
            {
                PottedPlant* aPottedPlant = PottedPlantFromIndex(i);
                if (aPottedPlant->mWhichZenGarden == GardenType::GARDEN_MAIN)
                {
                    if (aPottedPlant->mX == x && aPottedPlant->mY == y)
                    {
                        aOccupied = true;
                        break;
                    }
                }
            }

            if (!aOccupied)
            {
                aPicks[aPickCount].mX = x;
                aPicks[aPickCount].mY = y;
                aPicks[aPickCount].mWeight = 1;
                aPickCount++;
            }
        }
    }
    TodWeightedGridArray* aSpot = TodPickFromWeightedGridArray(aPicks, aPickCount);
    theSpotX = aSpot->mX;
    theSpotY = aSpot->mY;
}

void ZenGarden::AddPottedPlant(PottedPlant* thePottedPlant)  //0x51D8C0  // 名字照测试版 PDB：aPottedPlantIndex→aNewIndex
{
    TOD_ASSERT(mApp->mPlayerInfo->mNumPottedPlants < MAX_POTTED_PLANTS);

    int aNewIndex = mApp->mPlayerInfo->mNumPottedPlants;
    PottedPlant* aPottedPlant = &mApp->mPlayerInfo->mPottedPlant[aNewIndex];

    *aPottedPlant = *thePottedPlant;

    aPottedPlant->mWhichZenGarden = GardenType::GARDEN_MAIN;
    aPottedPlant->mLastWateredTime = 0i64;
    FindOpenZenGardenSpot(aPottedPlant->mX, aPottedPlant->mY);


    mApp->mPlayerInfo->mNumPottedPlants++;

    if (mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_ZEN_GARDEN && mBoard && aPottedPlant->mWhichZenGarden == mGardenType)
    {
        Plant* aPlant = PlacePottedPlant(aNewIndex);

        if (mApp->GetDialog(Dialogs::DIALOG_STORE) == NULL)
        {
            mBoard->DoPlantingEffects(aPottedPlant->mX, aPottedPlant->mY, aPlant);
        }
    }
}
// 成段的空行、并到行尾的说明、档尾的附录，都是为了让断言（测试版的 TOD_ASSERT 用 __LINE__）和各句落在测试版 0.9.9.1029 行号表的行上。没有对上的：MouseDownWithFeedingTool、GotoNextGarden 各一个断言（测试版第 1051、2139 行，这里是第 1050、2132 行）；机器码相同的函数里 GetPlantsNeed、FindOpenZenGardenSpot、IsZenGardenFull 等十个（有的整个平移）；机器码不同的函数大多只对上一部分。增删行数只影响测试版模式的比对，不影响 1051。
int ZenGarden::GetPlantSellPrice(Plant* thePlant)  //0x51D970
{
    PottedPlant* aPottedPlant = PottedPlantFromIndex(thePlant->mPottedPlantIndex);

    if (aPottedPlant->mSeedType == SeedType::SEED_MARIGOLD)
    {
        if (aPottedPlant->mPlantAge == PottedPlantAge::PLANTAGE_SPROUT)
        {
            return 150;
        }
        if (aPottedPlant->mPlantAge == PottedPlantAge::PLANTAGE_SMALL)
        {
            return 200;
        }
        if (aPottedPlant->mPlantAge == PottedPlantAge::PLANTAGE_MEDIUM)
        {
            return 250;
        }
        if (aPottedPlant->mPlantAge == PottedPlantAge::PLANTAGE_FULL)
        {
            return 300;
        }


        TOD_ASSERT();
    }


    if (aPottedPlant->mPlantAge == PottedPlantAge::PLANTAGE_SPROUT)
    {
        return 150;
    }
    if (aPottedPlant->mPlantAge == PottedPlantAge::PLANTAGE_SMALL)
    {
        return 300;
    }
    if (aPottedPlant->mPlantAge == PottedPlantAge::PLANTAGE_MEDIUM)
    {
        return 500;
    }
    if (aPottedPlant->mPlantAge == PottedPlantAge::PLANTAGE_FULL)
    {

        if (Plant::IsNocturnal(aPottedPlant->mSeedType) || Plant::IsAquatic(aPottedPlant->mSeedType))
        {
            return 1000;
        }


        return 800;
    }



    TOD_ASSERT();

}

void ZenGarden::MouseDownWithMoneySign(Plant* thePlant)  //0x51DA00
{
    mBoard->ClearCursor();

    SexyString aHeader = TodStringTranslate(_S("[ZEN_SELL_HEADER]"));
    SexyString aLines = TodStringTranslate(_S("[ZEN_SELL_LINES]"));
    int aPrice = GetPlantSellPrice(thePlant);
    if (mApp->mCrazyDaveState == CrazyDaveState::CRAZY_DAVE_OFF)
    {
        mApp->CrazyDaveEnter();
    }

    PottedPlant* aPottedPlant = PottedPlantFromIndex(thePlant->mPottedPlantIndex);
    SexyString aMessageText = mApp->GetCrazyDaveText(1700);
    aMessageText = TodReplaceNumberString(aMessageText, _S("{SELL_PRICE}"), aPrice);

    SexyString aPlantName;
    if (thePlant->mSeedType == SeedType::SEED_SPROUT && aPottedPlant->mSeedType == SeedType::SEED_MARIGOLD)
    {
        aPlantName = TodStringTranslate(_S("[MARIGOLD_SPROUT]"));
    }
    else
    {
        aPlantName = Plant::GetNameString(thePlant->mSeedType, thePlant->mImitaterType);
    }
    aMessageText = TodReplaceString(aMessageText, _S("{PLANT_TYPE}"), aPlantName);

    mApp->CrazyDaveTalkMessage(aMessageText);
    Reanimation* aCrazyDaveReanim = mApp->ReanimationGet(mApp->mCrazyDaveReanimID);
    aCrazyDaveReanim->PlayReanim("anim_blahblah", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 20, 12.0f);

    Dialog* aDialog = mApp->DoDialog(Dialogs::DIALOG_ZEN_SELL, true, aHeader, aLines, _S(""), Dialog::BUTTONS_YES_NO);
    aDialog->mX += 120;
    aDialog->mY += 60;
    mBoard->ShowCoinBank();
    int aResult = aDialog->WaitForResult(true);
    mApp->CrazyDaveLeave();

    // [1051] 原为 if (aResult == ID_YES) { … }。原版 51DCEA je 51DD7A 不成立时 51DCF0～51DD75 自己解构四个字符串再返回：先 return
    if (aResult != Dialog::ID_YES)
        return;

    mApp->mPlayerInfo->AddCoins(aPrice);
    mBoard->mCoinsCollected += aPrice;

    int aNumPlantsAfterThis = mApp->mPlayerInfo->mNumPottedPlants - thePlant->mPottedPlantIndex - 1;
    if (aNumPlantsAfterThis > 0)
    {
        memcpy(aPottedPlant, aPottedPlant + 1, aNumPlantsAfterThis * sizeof(PottedPlant));

        for (Plant* aUpdatePlant = NULL; mBoard->IteratePlants(aUpdatePlant); )
        {
            if (aUpdatePlant->mPottedPlantIndex > thePlant->mPottedPlantIndex)
            {
                aUpdatePlant->mPottedPlantIndex--;
            }
        }
    }

    mApp->mPlayerInfo->mNumPottedPlants--;
    mApp->PlayFoley(FoleyType::FOLEY_USE_SHOVEL);
    //mApp->PlaySample(SOUND_PLANT2);
    RemovePottedPlant(thePlant);
}











//0x51DF40
void ZenGarden::PlantFertilized(Plant* thePlant)
{
    PottedPlant* aPottedPlant = PottedPlantFromIndex(thePlant->mPottedPlantIndex);
    aPottedPlant->mLastFertilizedTime = _time64(NULL);
    // 原为 mPlantAge 那一句在 mPlantNeed、mTimesFed 之前。测试版 51B1E0 的 mPlantAge 在第 547 行（时间在 544），
    // 写在两句清零之后时，常数 1 放进 eax，add／cmp 都用它：测试版 51B201～51B20C、1051 51DF6E～51DF79 都是这样
    aPottedPlant->mPlantNeed = PottedPlantNeed::PLANTNEED_NONE;
    aPottedPlant->mTimesFed = 0;
    aPottedPlant->mPlantAge = (PottedPlantAge)((int)aPottedPlant->mPlantAge + 1);

    if (aPottedPlant->mPlantAge == PottedPlantAge::PLANTAGE_SMALL)
    {
        RemovePottedPlant(thePlant);
        PlacePottedPlant(thePlant->mPottedPlantIndex);
        mApp->PlaySample(SOUND_LOADINGBAR_FLOWER);
    }
    else
    {
        thePlant->mStateCountdown = 100;
        mApp->PlayFoley(FoleyType::FOLEY_PLANTGROW);
    }

    mApp->PlayFoley(FoleyType::FOLEY_SPAWN_SUN);
    if (aPottedPlant->mPlantAge == PottedPlantAge::PLANTAGE_SMALL)
    {
        mBoard->AddCoin(thePlant->mX + 40, thePlant->mY, CoinType::COIN_GOLD, CoinMotion::COIN_MOTION_COIN);
    }
    else if (aPottedPlant->mPlantAge == PottedPlantAge::PLANTAGE_MEDIUM)
    {
        mBoard->AddCoin(thePlant->mX + 30, thePlant->mY, CoinType::COIN_GOLD, CoinMotion::COIN_MOTION_COIN);
        mBoard->AddCoin(thePlant->mX + 50, thePlant->mY, CoinType::COIN_GOLD, CoinMotion::COIN_MOTION_COIN);
    }
    else if (aPottedPlant->mPlantAge == PottedPlantAge::PLANTAGE_FULL)
    {
        if (aPottedPlant->mSeedType == SeedType::SEED_MARIGOLD)
        {
            mBoard->AddCoin(thePlant->mX + 40, thePlant->mY, CoinType::COIN_DIAMOND, CoinMotion::COIN_MOTION_COIN);
        }
        else
        {
            mBoard->AddCoin(thePlant->mX + 10, thePlant->mY, CoinType::COIN_DIAMOND, CoinMotion::COIN_MOTION_COIN);
            mBoard->AddCoin(thePlant->mX + 70, thePlant->mY, CoinType::COIN_DIAMOND, CoinMotion::COIN_MOTION_COIN);
        }
    }
}



//0x51E110
void ZenGarden::PlantFulfillNeed(Plant* thePlant)
{
    PottedPlant* aPottedPlant = PottedPlantFromIndex(thePlant->mPottedPlantIndex);
    aPottedPlant->mLastNeedFulfilledTime = _time64(NULL);
    aPottedPlant->mPlantNeed = PottedPlantNeed::PLANTNEED_NONE;
    aPottedPlant->mTimesFed = 0;

    mApp->PlayFoley(FoleyType::FOLEY_PRIZE);
    mApp->PlayFoley(FoleyType::FOLEY_SPAWN_SUN);
    mBoard->AddCoin(thePlant->mX + 40, thePlant->mY, CoinType::COIN_GOLD, CoinMotion::COIN_MOTION_COIN);
    if (Plant::IsNocturnal(thePlant->mSeedType) || Plant::IsAquatic(thePlant->mSeedType))
    {
        mBoard->AddCoin(thePlant->mX + 10, thePlant->mY, CoinType::COIN_GOLD, CoinMotion::COIN_MOTION_COIN);
        mBoard->AddCoin(thePlant->mX + 70, thePlant->mY, CoinType::COIN_GOLD, CoinMotion::COIN_MOTION_COIN);
    }
}



//0x51E290
bool ZenGarden::PlantsNeedWater()
{
    for (int i = 0; i < mApp->mPlayerInfo->mNumPottedPlants; i++)
    {
        PottedPlant* aPottedPlant = PottedPlantFromIndex(i);
        PottedPlantNeed aNeed = mApp->mZenGarden->GetPlantsNeed(aPottedPlant);

        if (aNeed == PottedPlantNeed::PLANTNEED_WATER)
        {
            return true;
        }
    }

    return false;
}

bool ZenGarden::PlantCanBeWatered(Plant* thePlant)  //0x51E2F0
{
    if (thePlant->mPottedPlantIndex == -1)
    {
        return false;
    }

    PottedPlant* aPottedPlant = PottedPlantFromIndex(thePlant->mPottedPlantIndex);
    if (mApp->mZenGarden->GetPlantsNeed(aPottedPlant) == PottedPlantNeed::PLANTNEED_WATER)
        return true;
    return false;
}





//0x51E320
int ZenGarden::CountPlantsNeedingFertilizer()
{
    int aCount = 0;

    for (int i = 0; i < mApp->mPlayerInfo->mNumPottedPlants; i++)
    {
        PottedPlant* aPottedPlant = PottedPlantFromIndex(i);
        PottedPlantNeed aNeed = mApp->mZenGarden->GetPlantsNeed(aPottedPlant);

        if (aNeed == PottedPlantNeed::PLANTNEED_FERTILIZER)
        {
            aCount++;
        }
    }

    return aCount;
}

bool ZenGarden::AllPlantsHaveBeenFertilized()  //0x51E390
{
    for (int i = 0; i < mApp->mPlayerInfo->mNumPottedPlants; i++)
    {
        PottedPlant* aPottedPlant = PottedPlantFromIndex(i);

        if (aPottedPlant->mPlantAge == PottedPlantAge::PLANTAGE_SPROUT)
        {
            return false;
        }
    }

    return true;
}

void ZenGarden::PlantWatered(Plant* thePlant)  //0x51E3D0
{
    PottedPlant* aPottedPlant = PottedPlantFromIndex(thePlant->mPottedPlantIndex);
    aPottedPlant->mTimesFed++;
    // [1051] 原为先 RandRangeInt、最后才 _time64(NULL)。原版 51E414 先 call 61E0A9（_time64）、51E419 mov ebp,eax，51E425 才 call 5AF400（Rand）
    __time64_t aNow = _time64(NULL);
    int aTimeSpan = RandRangeInt(0, 8);
    if (mBoard->mTutorialState == TutorialState::TUTORIAL_ZEN_GARDEN_WATER_PLANT || mBoard->mTutorialState == TutorialState::TUTORIAL_ZEN_GARDEN_KEEP_WATERING)
    {
        aTimeSpan = 9;
    }
    aPottedPlant->mLastWateredTime = aNow - (__time64_t)aTimeSpan;

    mApp->PlayFoley(FoleyType::FOLEY_SPAWN_SUN);
    mBoard->AddCoin(thePlant->mX + 40, thePlant->mY, CoinType::COIN_SILVER, CoinMotion::COIN_MOTION_COIN);
    if (aPottedPlant->mPlantAge == PottedPlantAge::PLANTAGE_FULL && aPottedPlant->mPlantNeed == PottedPlantNeed::PLANTNEED_NONE)
    {
        aPottedPlant->mPlantNeed = (PottedPlantNeed)RandRangeInt((int)PottedPlantNeed::PLANTNEED_BUGSPRAY, (int)PottedPlantNeed::PLANTNEED_PHONOGRAPH);
    }

    if (mBoard->mTutorialState == TutorialState::TUTORIAL_ZEN_GARDEN_WATER_PLANT)
    {
        mBoard->mTutorialState = TutorialState::TUTORIAL_ZEN_GARDEN_KEEP_WATERING;
        mBoard->DisplayAdvice(_S("[ADVICE_ZEN_GARDEN_KEEP_WATERING]"), MessageStyle::MESSAGE_STYLE_ZEN_GARDEN_LONG, AdviceType::ADVICE_NONE);
    }
}









//0x51E560
void ZenGarden::UpdatePlantEffectState(Plant* thePlant)
{
    PottedPlant* aPottedPlant = PottedPlantFromIndex(thePlant->mPottedPlantIndex);

    PlantState aOriginalState = thePlant->mState;

    PottedPlantNeed aPlantNeed = GetPlantsNeed(aPottedPlant);

    if (aPlantNeed == PottedPlantNeed::PLANTNEED_WATER)
    {
        thePlant->mState = PlantState::STATE_NOTREADY;
    }
    else if (aPlantNeed == PottedPlantNeed::PLANTNEED_NONE)
    {
        if (WasPlantNeedFulfilledToday(aPottedPlant))
        {
            thePlant->mState = PlantState::STATE_ZEN_GARDEN_HAPPY;
        }
        else if (thePlant->mIsAsleep)
        {
            thePlant->mState = PlantState::STATE_NOTREADY;
        }
        else
        {
            thePlant->mState = PlantState::STATE_ZEN_GARDEN_WATERED;
        }
    }
    else
    {
        thePlant->mState = PlantState::STATE_ZEN_GARDEN_NEEDY;
    }

    if (aOriginalState == thePlant->mState)
    {
        return;
    }

    Plant* aFlowerPot = mBoard->GetTopPlantAt(thePlant->mPlantCol, thePlant->mRow, PlantPriority::TOPPLANT_ONLY_UNDER_PLANT);

    if (aFlowerPot && !Plant::IsAquatic(thePlant->mSeedType))
    {
        Reanimation* aPotReanim = mApp->ReanimationGet(aFlowerPot->mBodyReanimID);
        if (thePlant->mState == PlantState::STATE_ZEN_GARDEN_WATERED || 
            thePlant->mState == PlantState::STATE_ZEN_GARDEN_NEEDY || 

            thePlant->mState == PlantState::STATE_ZEN_GARDEN_HAPPY)
        {
            aPotReanim->SetImageOverride("Pot_top", IMAGE_REANIM_POT_TOP_DARK);
        }
        else
        {
            aPotReanim->SetImageOverride("Pot_top", NULL);
        }
    }

    if (aOriginalState == PlantState::STATE_ZEN_GARDEN_HAPPY)
    {
        RemoveHappyEffect(thePlant);
    }

    if (thePlant->mState == PlantState::STATE_ZEN_GARDEN_HAPPY)
    {
        thePlant->SetSleeping(false);
        AddHappyEffect(thePlant);
    }
    else if (Plant::IsNocturnal(thePlant->mSeedType) && !mBoard->StageIsNight())
    {
        thePlant->SetSleeping(true);
    }
}

void ZenGarden::AddHappyEffect(Plant* thePlant)  //0x51E730
{
    Plant* aFlowerPot = mBoard->GetTopPlantAt(thePlant->mPlantCol, thePlant->mRow, PlantPriority::TOPPLANT_ONLY_UNDER_PLANT);
    // [1051] 原为 if (aFlowerPot == NULL) { … } else if (IsAquatic) … else …。原版 51E77A je 51E7B3（没有花盆的那一支排在最后），
    if (aFlowerPot)  //        有花盆的两支在前（51E77C 起）。结果相同
    {
        if (Plant::IsAquatic(thePlant->mSeedType))
        {
            aFlowerPot->AddAttachedParticle(aFlowerPot->mX + 40, aFlowerPot->mY + 61, aFlowerPot->mRenderOrder - 1, ParticleEffect::PARTICLE_POTTED_WATER_PLANT_GLOW);
        }
        else
        {
            aFlowerPot->AddAttachedParticle(aFlowerPot->mX + 40, aFlowerPot->mY + 63, aFlowerPot->mRenderOrder - 1, ParticleEffect::PARTICLE_POTTED_PLANT_GLOW);  // [1051] 原为 PARTICLE_POTTED_ZEN_GLOW
        }
    }
    else
    {
        thePlant->AddAttachedParticle(thePlant->mX + 40, thePlant->mY + 60, thePlant->mRenderOrder - 1, ParticleEffect::PARTICLE_POTTED_ZEN_GLOW);
    }
}

void ZenGarden::RemoveHappyEffect(Plant* thePlant)  //0x51E7E0
{
    Plant* aFlowerPot = mBoard->GetTopPlantAt(thePlant->mPlantCol, thePlant->mRow, PlantPriority::TOPPLANT_ONLY_UNDER_PLANT);
    TodParticleSystem* aParticleSystem;


    if (aFlowerPot)
    {
        aParticleSystem = mApp->ParticleTryToGet(aFlowerPot->mParticleID);
    }
    else
    {
        aParticleSystem = mApp->ParticleTryToGet(thePlant->mParticleID);
    }

    if (aParticleSystem)
    {
        aParticleSystem->ParticleSystemDie();
    }
}

bool ZenGarden::WasPlantNeedFulfilledToday(PottedPlant* thePottedPlant)  //0x51E890
{
    __time64_t aNow = _time64(NULL);

    __time64_t aTimeSinceFulfilled = aNow - thePottedPlant->mLastNeedFulfilledTime;
    if (aTimeSinceFulfilled < 3600)
    {



        return true;
    }

    tm aNowTM, aLastNeedFulfilledTM;
    _localtime64_s(&aNowTM, &aNow);

    _localtime64_s(&aLastNeedFulfilledTM, &thePottedPlant->mLastNeedFulfilledTime);


    if (aNowTM.tm_year > aLastNeedFulfilledTM.tm_year || aNowTM.tm_yday > aLastNeedFulfilledTM.tm_yday)
    {
        return false;
    }


    return true;

}









//0x51E910
bool ZenGarden::PlantShouldRefreshNeed(PottedPlant* thePottedPlant)
{
    __time64_t aNow = _time64(NULL);

    __time64_t aTimeSinceWatered = aNow - thePottedPlant->mLastWateredTime;

    if (aTimeSinceWatered < 3600)
    {

        return false;
    }
    
    tm aNowTM, aLastWateredTM;
    _localtime64_s(&aNowTM, &aNow);

    _localtime64_s(&aLastWateredTM, &thePottedPlant->mLastWateredTime);


    if (aNowTM.tm_year > aLastWateredTM.tm_year || aNowTM.tm_yday > aLastWateredTM.tm_yday)
    {
        return true;
    }



    return false;

}

void ZenGarden::RefreshPlantNeeds(PottedPlant* thePottedPlant)
{
    if (thePottedPlant->mPlantAge != PottedPlantAge::PLANTAGE_FULL || !PlantShouldRefreshNeed(thePottedPlant))
    {
        return;
    }

    if (Plant::IsAquatic(thePottedPlant->mSeedType))
    {
        thePottedPlant->mLastWateredTime = _time64(NULL);
        thePottedPlant->mPlantNeed = (PottedPlantNeed)RandRangeInt((int)PottedPlantNeed::PLANTNEED_BUGSPRAY, (int)PottedPlantNeed::PLANTNEED_PHONOGRAPH);
    }
    else
    {
        thePottedPlant->mTimesFed = 0;
        thePottedPlant->mPlantNeed = PottedPlantNeed::PLANTNEED_NONE;
    }
}

void ZenGarden::PlantSetLaunchCounter(Plant* thePlant)
{
    int aTime = PlantGetMinutesSinceHappy(thePlant);
    int aCounterMax = TodAnimateCurve(5, 30, aTime, 3000, 15000, TodCurves::CURVE_LINEAR);
    thePlant->mLaunchCounter = RandRangeInt(1800, aCounterMax);
}
void ZenGarden::UpdatePlantNeeds()  //0x51E990
{
    if (mApp->mPlayerInfo == NULL)
    {
        return;
    }

    for (int i = 0; i < mApp->mPlayerInfo->mNumPottedPlants; i++)
    {
        PottedPlant* aPottedPlant = PottedPlantFromIndex(i);
        RefreshPlantNeeds(aPottedPlant);
    }
}

PottedPlantNeed ZenGarden::GetPlantsNeed(PottedPlant* thePottedPlant)  //0x51EA30
{
    bool aIsSleeping = thePottedPlant->mPlantAge != PottedPlantAge::PLANTAGE_SPROUT &&  // [1051] 条件先存进 bool 再判断（指令相同）：原版 51EAE4 call 467EA0（IsAquatic）；直接写在 if 里时后面那一处热度较高、被内联
        Plant::IsNocturnal(thePottedPlant->mSeedType) &&
        thePottedPlant->mWhichZenGarden == GardenType::GARDEN_MAIN;



    if (aIsSleeping)
    {






        return PottedPlantNeed::PLANTNEED_NONE;
    }

    if (thePottedPlant->mWhichZenGarden == GardenType::GARDEN_WHEELBARROW)
    {
        return PottedPlantNeed::PLANTNEED_NONE;
    }

    __time64_t aNow = _time64(NULL);
    __time64_t aTimeSinceWatered = aNow - thePottedPlant->mLastWateredTime;

    bool aTooLongSinceWatering = aTimeSinceWatered > 15;
    bool aTooShortSinceWatering = aTimeSinceWatered < 3;

    if (WasPlantFertilizedInLastHour(thePottedPlant))  // [1051] 原为 if (A || B) 一句。原版合并的 return 0（51EA78）留在第一个 return 的位置；|| 的写法把它拉到函数最后
    {
        return PottedPlantNeed::PLANTNEED_NONE;
    }

    if (WasPlantNeedFulfilledToday(thePottedPlant))
    {
        return PottedPlantNeed::PLANTNEED_NONE;
    }

    if (Plant::IsAquatic(thePottedPlant->mSeedType) && thePottedPlant->mPlantAge != PottedPlantAge::PLANTAGE_SPROUT)
    {
        if (thePottedPlant->mPlantAge == PottedPlantAge::PLANTAGE_FULL)
        {
            if (PlantShouldRefreshNeed(thePottedPlant))
            {
                return PottedPlantNeed::PLANTNEED_NONE;
            }

            return thePottedPlant->mPlantNeed;
        }
        else
        {
            if (thePottedPlant->mWhichZenGarden != GardenType::GARDEN_AQUARIUM)
            {
                return PottedPlantNeed::PLANTNEED_NONE;
            }
            return PottedPlantNeed::PLANTNEED_FERTILIZER;
        }
    }




    if (!aTooLongSinceWatering)
    {
        return PottedPlantNeed::PLANTNEED_NONE;
    }

    if (thePottedPlant->mTimesFed < thePottedPlant->mFeedingsPerGrow)
    {
        return PottedPlantNeed::PLANTNEED_WATER;
    }
    if (aTooShortSinceWatering)
    {
        return PottedPlantNeed::PLANTNEED_NONE;
    }
    if (thePottedPlant->mPlantAge != PottedPlantAge::PLANTAGE_FULL)
    {
        return PottedPlantNeed::PLANTNEED_FERTILIZER;
    }


    if (PlantShouldRefreshNeed(thePottedPlant))
    {
        return PottedPlantNeed::PLANTNEED_NONE;
    }

    if (thePottedPlant->mPlantNeed != PottedPlantNeed::PLANTNEED_NONE)
    {
        return thePottedPlant->mPlantNeed;
    }


    return PottedPlantNeed::PLANTNEED_WATER;


}





//0x51EB70
void ZenGarden::MouseDownWithFeedingTool(int x, int y, CursorType theCursorType)
{
    Plant* aPlantToFeed = NULL;
    for (Plant* aPlant = NULL; mBoard->IteratePlants(aPlant); )
    {
        // [1051] 51EB9B / 51EBA4：两个条件各自 je 回循环开头，只有一份 IteratePlants 调用
        if (!aPlant->mHighlighted)
            continue;
        if (aPlant->mPottedPlantIndex == -1)
            continue;
        aPlantToFeed = aPlant;
        break;
    }

    if (theCursorType == CursorType::CURSOR_TYPE_CHOCOLATE)
    {
        TOD_ASSERT(mApp->mPlayerInfo->mPurchases[STORE_ITEM_CHOCOLATE] > PURCHASE_COUNT_OFFSET);  // 断言原文照测试版 51B320

        GridItem* aStinky = GetStinky();
        if (aStinky && aStinky->mHighlighted)
        {
            WakeStinky();
            mApp->AddTodParticle(aStinky->mPosX + 40.0f, aStinky->mPosY + 40.0f, aStinky->mRenderOrder + 1, ParticleEffect::PARTICLE_PRESENT_PICKUP);
            mApp->mPlayerInfo->mLastStinkyChocolateTime = _time32(NULL);
            mApp->mPlayerInfo->mPurchases[(int)StoreItem::STORE_ITEM_CHOCOLATE]--;

            mApp->PlayFoley(FoleyType::FOLEY_WAKEUP);
            mApp->PlaySample(SOUND_MINDCONTROLLED);
        }

        if (aPlantToFeed)
        {
            mApp->mPlayerInfo->mPurchases[(int)StoreItem::STORE_ITEM_CHOCOLATE]--;
            FeedChocolateToPlant(aPlantToFeed);
            mApp->PlayFoley(FoleyType::FOLEY_WAKEUP);
        }
    }

    if (aPlantToFeed)
    {
        GridItem* aZenTool = mBoard->mGridItems.DataArrayAlloc();
        aZenTool->mGridItemType = GridItemType::GRIDITEM_ZEN_TOOL;
        aZenTool->mGridX = aPlantToFeed->mPlantCol;
        aZenTool->mGridY = aPlantToFeed->mRow;
        aZenTool->mPosX = aPlantToFeed->mX + 40;
        aZenTool->mPosY = aPlantToFeed->mY + 40;
        aZenTool->mRenderOrder = RenderLayer::RENDER_LAYER_ABOVE_UI;

        if (theCursorType == CursorType::CURSOR_TYPE_WATERING_CAN)
        {
            if (mApp->mPlayerInfo->mPurchases[(int)StoreItem::STORE_ITEM_GOLD_WATERINGCAN])
            {
                aZenTool->mPosX = x;
                aZenTool->mPosY = y;
                Reanimation* aWateringCanReanim = mApp->AddReanimation(x, y, 0, ReanimationType::REANIM_ZENGARDEN_WATERINGCAN);
                aWateringCanReanim->PlayReanim("anim_water_area", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 0, 8.0f);
                aZenTool->mGridItemReanimID = mApp->ReanimationGetID(aWateringCanReanim);
                aZenTool->mGridItemState = GridItemState::GRIDITEM_STATE_ZEN_TOOL_GOLD_WATERING_CAN;
                mApp->PlayFoley(FoleyType::FOLEY_WATERING);
            }
            else
            {
                Reanimation* aWateringCanReanim = mApp->AddReanimation(aPlantToFeed->mX + 32, aPlantToFeed->mY, 0, ReanimationType::REANIM_ZENGARDEN_WATERINGCAN);
                aWateringCanReanim->PlayReanim("anim_water", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 0, 0.0f);
                aZenTool->mGridItemReanimID = mApp->ReanimationGetID(aWateringCanReanim);
                aZenTool->mGridItemState = GridItemState::GRIDITEM_STATE_ZEN_TOOL_WATERING_CAN;
                mApp->PlayFoley(FoleyType::FOLEY_WATERING);
            }
        }
        else if (theCursorType == CursorType::CURSOR_TYPE_FERTILIZER)
        {
            Reanimation* aFertilizerReanim = mApp->AddReanimation(aPlantToFeed->mX, aPlantToFeed->mY, 0, ReanimationType::REANIM_ZENGARDEN_FERTILIZER);
            aFertilizerReanim->mLoopType = ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD;
            aZenTool->mGridItemReanimID = mApp->ReanimationGetID(aFertilizerReanim);
            aZenTool->mGridItemState = GridItemState::GRIDITEM_STATE_ZEN_TOOL_FERTILIZER;
            mApp->PlayFoley(FoleyType::FOLEY_FERTILIZER);

            TOD_ASSERT(mApp->mPlayerInfo->mPurchases[STORE_ITEM_FERTILIZER] > PURCHASE_COUNT_OFFSET);  // 断言原文照测试版 51B320
            mApp->mPlayerInfo->mPurchases[(int)StoreItem::STORE_ITEM_FERTILIZER]--;
        }
        else if (theCursorType == CursorType::CURSOR_TYPE_BUG_SPRAY)
        {
            Reanimation* aBugSprayReanim = mApp->AddReanimation(aPlantToFeed->mX + 54, aPlantToFeed->mY, 0, ReanimationType::REANIM_ZENGARDEN_BUGSPRAY);
            aBugSprayReanim->mLoopType = ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD;
            aZenTool->mGridItemReanimID = mApp->ReanimationGetID(aBugSprayReanim);
            aZenTool->mGridItemState = GridItemState::GRIDITEM_STATE_ZEN_TOOL_BUG_SPRAY;
            mApp->PlayFoley(FoleyType::FOLEY_BUGSPRAY);

            TOD_ASSERT(mApp->mPlayerInfo->mPurchases[STORE_ITEM_BUG_SPRAY] > PURCHASE_COUNT_OFFSET);  // 断言原文照测试版 51B320
            mApp->mPlayerInfo->mPurchases[(int)StoreItem::STORE_ITEM_BUG_SPRAY]--;
        }
        else if (theCursorType == CursorType::CURSOR_TYPE_PHONOGRAPH)
        {
            Reanimation* aPhonographReanim = mApp->AddReanimation(aPlantToFeed->mX + 20, aPlantToFeed->mY + 34, 0, ReanimationType::REANIM_ZENGARDEN_PHONOGRAPH);
            aPhonographReanim->mAnimRate = 20.0f;
            aPhonographReanim->mLoopType = ReanimLoopType::REANIM_LOOP;
            aZenTool->mGridItemReanimID = mApp->ReanimationGetID(aPhonographReanim);
            aZenTool->mGridItemState = GridItemState::GRIDITEM_STATE_ZEN_TOOL_PHONOGRAPH;
            mApp->PlayFoley(FoleyType::FOLEY_PHONOGRAPH);
        }
    }

    mBoard->ClearCursor();
}








//0x51F220
void ZenGarden::FeedChocolateToPlant(Plant* thePlant)
{
    PottedPlant* aPottedPlant = PottedPlantFromIndex(thePlant->mPottedPlantIndex);
    aPottedPlant->mLastChocolateTime = _time64(NULL);
    thePlant->mLaunchCounter = 200;  // [1051] 原为 60



    mApp->AddTodParticle(thePlant->mX + 40.0f, thePlant->mY + 40.0f, thePlant->mRenderOrder + 1, ParticleEffect::PARTICLE_PRESENT_PICKUP);
}

void ZenGarden::DoFeedingTool(int x, int y, GridItemState theToolType)  //0x51F2A0
{
    if (theToolType == GridItemState::GRIDITEM_STATE_ZEN_TOOL_GOLD_WATERING_CAN)
    {
        for (Plant* aPlant = NULL; mBoard->IteratePlants(aPlant); )
        {
            if (mBoard->IsPlantInGoldWateringCanRange(x, y, aPlant))
            {
                PottedPlant* aPottedPlant = PottedPlantFromIndex(aPlant->mPottedPlantIndex);
                if (GetPlantsNeed(aPottedPlant) == PottedPlantNeed::PLANTNEED_WATER)
                {
                    PlantWatered(aPlant);
                }
            }
        }
        return;
    }

    int aGridX = PixelToGridX(x, y);
    int aGridY = PixelToGridY(x, y);
    Plant* aPlant = mBoard->GetTopPlantAt(aGridX, aGridY, PlantPriority::TOPPLANT_ZEN_TOOL_ORDER);
    if (aPlant)
    {
        PottedPlant* aPottedPlant = PottedPlantFromIndex(aPlant->mPottedPlantIndex);
        PottedPlantNeed aNeed = GetPlantsNeed(aPottedPlant);
        if (aNeed == PottedPlantNeed::PLANTNEED_WATER && theToolType == GridItemState::GRIDITEM_STATE_ZEN_TOOL_WATERING_CAN)
        {
            PlantWatered(aPlant);
        }
        else if (aNeed == PottedPlantNeed::PLANTNEED_FERTILIZER && theToolType == GridItemState::GRIDITEM_STATE_ZEN_TOOL_FERTILIZER)
        {
            PlantFertilized(aPlant);
        }
        else if (aNeed == PottedPlantNeed::PLANTNEED_BUGSPRAY && theToolType == GridItemState::GRIDITEM_STATE_ZEN_TOOL_BUG_SPRAY)
        {
            PlantFulfillNeed(aPlant);
        }
        else if (aNeed == PottedPlantNeed::PLANTNEED_PHONOGRAPH && theToolType == GridItemState::GRIDITEM_STATE_ZEN_TOOL_PHONOGRAPH)
        {
            PlantFulfillNeed(aPlant);
        }

        if (mBoard->mTutorialState == TutorialState::TUTORIAL_ZEN_GARDEN_FERTILIZE_PLANTS && theToolType == GridItemState::GRIDITEM_STATE_ZEN_TOOL_FERTILIZER)
        {
            if (AllPlantsHaveBeenFertilized())
            {
                mApp->mBoard->mTutorialState = TutorialState::TUTORIAL_ZEN_GARDEN_COMPLETED;
                mApp->mBoard->DisplayAdvice(_S("[ADVICE_ZEN_GARDEN_CONTINUE_ADVENTURE]"), MessageStyle::MESSAGE_STYLE_HINT_TALL_FAST, AdviceType::ADVICE_NONE);
                mBoard->mMenuButton->mDisabled = false;
                mBoard->mMenuButton->mBtnNoDraw = false;
            }
            else if (mApp->mPlayerInfo->mPurchases[(int)StoreItem::STORE_ITEM_FERTILIZER] == PURCHASE_COUNT_OFFSET)
            {
                mApp->mPlayerInfo->mPurchases[(int)StoreItem::STORE_ITEM_FERTILIZER] = PURCHASE_COUNT_OFFSET + 5;
                mApp->mBoard->DisplayAdvice(_S("[ADVICE_ZEN_GARDEN_NEED_MORE_FERTILIZER]"), MessageStyle::MESSAGE_STYLE_HINT_TALL_FAST, AdviceType::ADVICE_NONE);
            }
        }
    }
}










//0x51F580
void ZenGarden::MouseDownWithTool(int x, int y, CursorType theCursorType)
{
    if (theCursorType == CursorType::CURSOR_TYPE_WHEEELBARROW && GetPottedPlantInWheelbarrow())
    {
        MouseDownWithFullWheelBarrow(x, y);
        mBoard->ClearCursor();
        return;
    }

    if (theCursorType == CursorType::CURSOR_TYPE_WATERING_CAN || 
        theCursorType == CursorType::CURSOR_TYPE_FERTILIZER || 
        theCursorType == CursorType::CURSOR_TYPE_BUG_SPRAY || 
        theCursorType == CursorType::CURSOR_TYPE_PHONOGRAPH || 
        theCursorType == CursorType::CURSOR_TYPE_CHOCOLATE)
    {
        MouseDownWithFeedingTool(x, y, theCursorType);
        return;
    }

    Plant* aPlant = mBoard->ToolHitTest(x, y);


    if (aPlant == NULL || aPlant->mPottedPlantIndex == -1)
    {
        mApp->PlayFoley(FoleyType::FOLEY_DROP);
        mBoard->ClearCursor();
        return;
    }

    if (theCursorType == CursorType::CURSOR_TYPE_MONEY_SIGN)
    {
        MouseDownWithMoneySign(aPlant);
    }
    else if (theCursorType == CursorType::CURSOR_TYPE_WHEEELBARROW)
    {
        MouseDownWithEmptyWheelBarrow(aPlant);
        mBoard->ClearCursor();
    }
    else if (theCursorType == CursorType::CURSOR_TYPE_GLOVE)
    {
        mBoard->mCursorObject->mType = aPlant->mSeedType;
        mBoard->mCursorObject->mImitaterType = aPlant->mImitaterType;
        mBoard->mCursorObject->mCursorType = CursorType::CURSOR_TYPE_PLANT_FROM_GLOVE;
        mBoard->mCursorObject->mGlovePlantID = (PlantID)mBoard->mPlants.DataArrayGetID(aPlant);
        mApp->PlaySample(SOUND_TAP);  //mBoard->mIgnoreMouseUp = true;
    }
}

void ZenGarden::MovePlant(Plant* thePlant, int theGridX, int theGridY)  //0x51F700
{
    if (mApp->mGameMode != GameMode::GAMEMODE_CHALLENGE_ZEN_GARDEN)
    {
        return;
    }

    int aPosX = mBoard->GridToPixelX(theGridX, theGridY);
    int aPosY = mBoard->GridToPixelY(theGridX, theGridY);

    TOD_ASSERT(mBoard->GetTopPlantAt(theGridX, theGridY, TOPPLANT_ANY) == NULL);  // 断言原文照测试版 51B740

    bool aIsSleeping = thePlant->mIsAsleep;
    thePlant->SetSleeping(false);

    Plant* aTopPlantAtGrid = mBoard->GetTopPlantAt(thePlant->mPlantCol, thePlant->mRow, PlantPriority::TOPPLANT_ONLY_UNDER_PLANT);

    if (aTopPlantAtGrid)
    {
        aTopPlantAtGrid->mX = aPosX;
        aTopPlantAtGrid->mY = aPosY;
        aTopPlantAtGrid->mPlantCol = theGridX;
        aTopPlantAtGrid->mRow = theGridY;
        aTopPlantAtGrid->mRenderOrder = Board::MakeRenderOrder(RenderLayer::RENDER_LAYER_PLANT, 0, aPosY);
    }

    float aDeltaX = aPosX - thePlant->mX;
    float aDeltaY = aPosY - thePlant->mY;
    thePlant->mX = aPosX;
    thePlant->mY = aPosY;
    thePlant->mPlantCol = theGridX;

    thePlant->mRow = theGridY;
    thePlant->mRenderOrder = Board::MakeRenderOrder(RenderLayer::RENDER_LAYER_PLANT, 0, aPosY + 1);


    thePlant->SetSleeping(aIsSleeping);  // [1051] 原版搬完后还原睡眠状态（0x51F81F）

    TodParticleSystem* aParticle = mApp->ParticleTryToGet(thePlant->mParticleID);
    if (aParticle && aParticle->mEmitterList.mSize)
    {
        unsigned int aEmitterID = aParticle->mEmitterList.GetHead();  // 原为 GetHead()->mValue（这里的 TodList::GetHead 照测试版传回 T&）
        TodParticleEmitter* aEmitter = aParticle->mParticleHolder->mEmitters.DataArrayGet(aEmitterID);
        aParticle->SystemMove(aEmitter->mSystemCenter.x + aDeltaX, aEmitter->mSystemCenter.y + aDeltaY);
    }

    PottedPlant* aPottedPlant = PottedPlantFromIndex(thePlant->mPottedPlantIndex);

    aPottedPlant->mX = theGridX;
    aPottedPlant->mY = theGridY;

    if (thePlant->mState == PlantState::STATE_ZEN_GARDEN_HAPPY)
    {

        RemoveHappyEffect(thePlant);
        AddHappyEffect(thePlant);
    }

    if (aTopPlantAtGrid)
    {
        mBoard->DoPlantingEffects(theGridX, theGridY, aTopPlantAtGrid);
    }
    else
    {
        mBoard->DoPlantingEffects(theGridX, theGridY, thePlant);
    }
}

float ZenGarden::PlantPottedDrawHeightOffset(SeedType theSeedType, float theScale)  //0x51F950
{
    float aScaleOffsetFix = 0.0f;
    float aHeightOffset = 0.0f;
    if (theSeedType == SeedType::SEED_GRAVEBUSTER)
    {
        aHeightOffset += 50.0f;
        aScaleOffsetFix += 15.0f;
    }
    else if (theSeedType == SeedType::SEED_PUFFSHROOM)
    {
        aHeightOffset += 10.0f;
        aScaleOffsetFix += 24.0f;
    }
    else if (theSeedType == SeedType::SEED_SUNSHROOM)
    {
        aHeightOffset += 10.0f;
        aScaleOffsetFix += 17.0f;
    }
    else if (theSeedType == SeedType::SEED_SCAREDYSHROOM)
    {
        aHeightOffset += 5.0f;
        aScaleOffsetFix += 5.0f;
    }
    else if (theSeedType == SeedType::SEED_TANGLEKELP)
    {
        aHeightOffset -= 18.0f;
        aScaleOffsetFix += 20.0f;
    }
    else if (theSeedType == SeedType::SEED_SEASHROOM)
    {
        aHeightOffset -= 20.0f;
        aScaleOffsetFix += 15.0f;
    }
    else if (theSeedType == SeedType::SEED_LILYPAD)
    {
        aHeightOffset -= 10.0f;
        aScaleOffsetFix += 30.0f;
    }
    else if (theSeedType == SeedType::SEED_CHOMPER)
    {
        aScaleOffsetFix += 0.0f;
    }
    else if (theSeedType == SeedType::SEED_HYPNOSHROOM || theSeedType == SeedType::SEED_MAGNETSHROOM || theSeedType == SeedType::SEED_PEASHOOTER ||  // [1051] 第二项原为 SEED_MARIGOLD（金盏花因此出现两次）
        theSeedType == SeedType::SEED_REPEATER || theSeedType == SeedType::SEED_LEFTPEATER || theSeedType == SeedType::SEED_SNOWPEA || 
        theSeedType == SeedType::SEED_THREEPEATER || theSeedType == SeedType::SEED_SUNFLOWER || theSeedType == SeedType::SEED_MARIGOLD)
    {
        aScaleOffsetFix += 10.0f;
    }
    else if (theSeedType == SeedType::SEED_STARFRUIT)
    {
        aHeightOffset += 10.0f;
        aScaleOffsetFix += 24.0f;
    }
    else if (theSeedType == SeedType::SEED_CABBAGEPULT || theSeedType == SeedType::SEED_MELONPULT)
    {
        aScaleOffsetFix += 10.0f;
        aHeightOffset += 3.0f;
    }
    else if (theSeedType == SeedType::SEED_POTATOMINE)
    {
        aScaleOffsetFix += 5.0f;
    }
    else if (theSeedType == SeedType::SEED_TORCHWOOD)
    {
        aScaleOffsetFix += 3.0f;
    }
    else if (theSeedType == SeedType::SEED_SPIKEWEED)
    {
        aScaleOffsetFix += 10.0f;
        aHeightOffset -= 13.0f;
    }
    else if (theSeedType == SeedType::SEED_BLOVER)
    {
        aScaleOffsetFix += 10.0f;
    }
    else if (theSeedType == SeedType::SEED_PUMPKINSHELL)
    {
        aScaleOffsetFix += 20.0f;
    }
    else if (theSeedType == SeedType::SEED_PLANTERN)
    {
        aScaleOffsetFix -= 1.0f;
    }

    return aHeightOffset + (aScaleOffsetFix * theScale - aScaleOffsetFix);
}

float ZenGarden::ZenPlantOffsetX(PottedPlant* thePottedPlant)
{
    int aOffsetX = 0;
    if (thePottedPlant->mFacing == PottedPlant::FacingDirection::FACING_LEFT && thePottedPlant->mSeedType == SeedType::SEED_POTATOMINE)
    {
        aOffsetX -= 6.0f;  // [1051] 原版内联处（Plant::UpdateReanim）463DD6 fsub dword [6.0f]、463DDC call __ftol2_sse；写成 -= 6 是整数减法
    }
    return aOffsetX;
}







void ZenGarden::AddStinky()  //0x51FB40
{
    if (!HasPurchasedStinky() || mGardenType != GardenType::GARDEN_MAIN)
    {
        return;
    }

    if (!mApp->mPlayerInfo->mHasSeenStinky)
    {
        mApp->mPlayerInfo->mHasSeenStinky = 1;
        mApp->mPlayerInfo->mPurchases[(int)StoreItem::STORE_ITEM_STINKY_THE_SNAIL] = _time32(NULL);
    }

    GridItem* aStinky = mBoard->mGridItems.DataArrayAlloc();
    aStinky->mGridItemType = GridItemType::GRIDITEM_STINKY;
    aStinky->mPosX = mApp->mPlayerInfo->mStinkyPosX;
    aStinky->mPosY = mApp->mPlayerInfo->mStinkyPosY;
    aStinky->mGoalX = aStinky->mPosX;
    aStinky->mGoalY = aStinky->mPosY;
    Reanimation* aReanimStinky = mApp->AddReanimation(aStinky->mPosX, aStinky->mPosY, 0, ReanimationType::REANIM_STINKY);
    aReanimStinky->OverrideScale(0.8f, 0.8f);
    aStinky->mGridItemReanimID = mApp->ReanimationGetID(aReanimStinky);

    if (mApp->mPlayerInfo->mStinkyPosX == 0)
    {
        StinkyPickGoal(aStinky);
        aStinky->mPosX = aStinky->mGoalX;
        aStinky->mPosY = aStinky->mGoalY;
    }

    if (ShouldStinkyBeAwake())
    {
        aReanimStinky->PlayReanim("anim_crawl", ReanimLoopType::REANIM_LOOP, 0, 6.0f);
        aStinky->mGridItemState = GridItemState::GRIDITEM_STINKY_WALKING_LEFT;
    }
    else
    {
        aStinky->mPosY = STINKY_SLEEP_POS_Y;
        StinkyFinishFallingAsleep(aStinky, 0);
    }

    aStinky->mRenderOrder = Board::MakeRenderOrder(RenderLayer::RENDER_LAYER_PLANT, 0, aStinky->mPosY - STINKY_RENDER_ORDER_OFFSET);
    aReanimStinky->SetPosition(aStinky->mPosX, aStinky->mPosY);
}


//0x51FCD0
void ZenGarden::StinkyPickGoal(GridItem* theStinky)
{
    float aCurDistToGoal = Distance2D(theStinky->mGoalX, theStinky->mGoalY, theStinky->mPosX, theStinky->mPosY);


    Coin* aBestCoin = NULL;
    float aCurWeight = 0.0f;
    for (Coin* aCoin = NULL; mBoard->IterateCoins(aCoin); )
    {
        if (aCoin->mIsBeingCollected)  // 原为 if (!mIsBeingCollected && mPosY == mGroundY) { … } 包住整个回圈体。测试版 51A960 第 1504 行 mIsBeingCollected、 第 1509 行 mPosY（隔 5 行）、第 1515 行才是 Distance2D：两个条件各自 continue
        {
            continue;
        }

        if (aCoin->mPosY != aCoin->mGroundY)
        {
            continue;
        }


        float aWeight = Distance2D(aCoin->mPosX, aCoin->mPosY + STINKY_COIN_OFFSET_Y, theStinky->mPosX, theStinky->mPosY);




        if (aCoin->mType == CoinType::COIN_GOLD)
        {
            aWeight -= 40.0f;
        }
        else if (aCoin->mType == CoinType::COIN_DIAMOND)
        {
            aWeight -= 80.0f;
        }

        float aDistFromLastGoal = Distance2D(aCoin->mPosX, aCoin->mPosY + STINKY_COIN_OFFSET_Y, theStinky->mGoalX, theStinky->mGoalY);
        // 原为同一个 if 里两句。测试版 51AAD9～51AB06 与原版 51FE43～51FE70：距离先存回变量再比较（fld dword [5.0f] / fcomp 变量），
        //        减 20 在呼叫 TodAnimateCurve 之前就存回 aWeight——推测原文是两个区块（第二个判断被编译器合并掉）。
        if (aDistFromLastGoal < 5.0f)  //        逻辑不变：两个判断之间 aDistFromLastGoal 没有被改
        {
            aWeight -= 20.0f;
        }
        if (aDistFromLastGoal < 5.0f)
        {


            aWeight += TodAnimateCurve(3000, 6000, aCoin->mDisappearCounter, 0, -40, TodCurves::CURVE_LINEAR);
        }

        if (aBestCoin == NULL || aWeight < aCurWeight)
        {
            aBestCoin = aCoin;
            aCurWeight = aWeight;
        }
    }

    if (aBestCoin)
    {
        theStinky->mGoalX = aBestCoin->mPosX;
        theStinky->mGoalY = aBestCoin->mPosY + STINKY_COIN_OFFSET_Y;
    }
    else if (aCurDistToGoal > 10.0f)
    {
        return;
    }
    else
    {
        TodWeightedGridArray aPicks[GRIDSIZEX * MAX_GRIDSIZEY];
        int aPickCount = 0;


        int aCount;
        SpecialGridPlacement* aSpecialGrids = GetSpecialGridPlacements(aCount);
        TOD_ASSERT(aCount < GRIDSIZEX * MAX_GRIDSIZEY);

        for (int i = 0; i < aCount; i++)
        {
            SpecialGridPlacement& aGrid = aSpecialGrids[i];

            Plant* aPlant = mBoard->GetTopPlantAt(aGrid.mGridX, aGrid.mGridY, PlantPriority::TOPPLANT_ANY);

            aPicks[aPickCount].mX = aGrid.mPixelX + 15;
            aPicks[aPickCount].mY = aGrid.mPixelY + 80;

            if (aPlant)
            {
                // [1051] 51FF44 是 fld dword ptr [2000.0f]：写成 2000 - abs(…) 一个式子会变成 qword 常数（单档编译验证）；
                // 先赋值 2000 再用 -=，写在局部变量上或直接写在成员上，生成的代码相同
                int aWeight = 2000;
                aWeight -= abs(aPicks[aPickCount].mY - theStinky->mPosY);
                aPicks[aPickCount].mWeight = aWeight;
            }
            else
            {
                aPicks[aPickCount].mWeight = 1;
            }

            aPickCount++;
        }

        TodWeightedGridArray* aTarget = TodPickFromWeightedGridArray(aPicks, aPickCount);
        theStinky->mGoalX = aTarget->mX;
        theStinky->mGoalY = aTarget->mY;
    }

    theStinky->mGridItemCounter = 100;

    if (theStinky->mGoalX < theStinky->mPosX && theStinky->mGridItemState == GridItemState::GRIDITEM_STINKY_WALKING_RIGHT)
    {
        Reanimation* aStinyReanim = mApp->ReanimationGet(theStinky->mGridItemReanimID);
        theStinky->mGridItemState = GridItemState::GRIDITEM_STINKY_TURNING_LEFT;
        aStinyReanim->PlayReanim("turn", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 10, 6.0f);


        theStinky->mMotionTrailCount = 0;
    }
    else if (theStinky->mGoalX > theStinky->mPosX && theStinky->mGridItemState == GridItemState::GRIDITEM_STINKY_WALKING_LEFT)
    {
        Reanimation* aStinyReanim = mApp->ReanimationGet(theStinky->mGridItemReanimID);
        theStinky->mGridItemState = GridItemState::GRIDITEM_STINKY_TURNING_RIGHT;
        aStinyReanim->PlayReanim("turn", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 10, 6.0f);


        theStinky->mMotionTrailCount = 0;
    }
}

void ZenGarden::StinkyWakeUp(GridItem* theStinky)  //0x520120
{
    Reanimation* aStinkyReanim = mApp->ReanimationGet(theStinky->mGridItemReanimID);
    aStinkyReanim->PlayReanim("anim_out", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 20, 6.0f);
    theStinky->mGridItemState = GridItemState::GRIDITEM_STINKY_WAKING_UP;

    ReanimatorTrackInstance* aTrackInstance = aStinkyReanim->GetTrackInstanceByName("shell");
    Reanimation* aSleepingReanim = FindReanimAttachment(aTrackInstance->mAttachmentID);
    aSleepingReanim->ReanimationDie();

    gLawnApp->mPlayerInfo->mHasWokenStinky = TRUE;
}

void ZenGarden::StinkyStartFallingAsleep(GridItem* theStinky)  //0x5201D0
{
    Reanimation* aStinkyReanim = mApp->ReanimationGet(theStinky->mGridItemReanimID);
    aStinkyReanim->PlayReanim("anim_in", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 20, 6.0f);
    theStinky->mGridItemState = GridItemState::GRIDITEM_STINKY_FALLING_ASLEEP;
}

void ZenGarden::StinkyFinishFallingAsleep(GridItem* theStinky, int theBlendTime)  //0x520240
{
    Reanimation* aStinkyReanim = mApp->ReanimationGet(theStinky->mGridItemReanimID);

    aStinkyReanim->PlayReanim("anim_out", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, theBlendTime, 0.0f);
    aStinkyReanim->mAnimRate = 0.0f;

    Reanimation* aSleepingReanim = mApp->AddReanimation(0.0f, 0.0f, 0, ReanimationType::REANIM_SLEEPING);

    aSleepingReanim->mAnimRate = 3.0f;
    aSleepingReanim->mLoopType = ReanimLoopType::REANIM_LOOP;
    int aTrackIndex = aStinkyReanim->FindTrackIndex("shell");  // 说明见档尾（ZenGarden::StinkyFinishFallingAsleep）
    ReanimatorTrackInstance* aTrackInstance = &aStinkyReanim->mTrackInstances[aTrackIndex];
    AttachReanim(aTrackInstance->mAttachmentID, aSleepingReanim, 34.0f, 39.0f);

    theStinky->mGridItemState = GridItemState::GRIDITEM_STINKY_SLEEPING;

    if (!gLawnApp->mPlayerInfo->mHasWokenStinky)
    {
        mApp->mBoard->DisplayAdvice(_S("[ADVICE_STINKY_SLEEPING]"), MessageStyle::MESSAGE_STYLE_HINT_LONG, AdviceType::ADVICE_STINKY_SLEEPING);
    }
}
void ZenGarden::UpdateStinkyMotionTrail(GridItem* theStinky, bool theStinkyHighOnChocolate)  //0x5203E0
{
    Reanimation* aStinkyReanim = mApp->ReanimationGet(theStinky->mGridItemReanimID);

    if (!theStinkyHighOnChocolate)
    {
        theStinky->mMotionTrailCount = 0;
        return;
    }


    if (theStinky->mGridItemState != GridItemState::GRIDITEM_STINKY_WALKING_RIGHT && theStinky->mGridItemState != GridItemState::GRIDITEM_STINKY_WALKING_LEFT)
    {
        theStinky->mMotionTrailCount = 0;

        return;
    }








    if (theStinky->mMotionTrailCount == NUM_MOTION_TRAIL_FRAMES)
    {
        theStinky->mMotionTrailCount--;
    }

    if (theStinky->mMotionTrailCount > 0)
    {

        memcpy(theStinky->mMotionTrailFrames + 1, theStinky->mMotionTrailFrames, theStinky->mMotionTrailCount * sizeof(MotionTrailFrame));
    }

    theStinky->mMotionTrailFrames[0].mPosX = theStinky->mPosX;
    theStinky->mMotionTrailFrames[0].mPosY = theStinky->mPosY;
    theStinky->mMotionTrailFrames[0].mAnimTime = aStinkyReanim->mAnimTime;

    theStinky->mMotionTrailCount++;
}

void ZenGarden::StinkyAnimRateUpdate(GridItem* theStinky)  //0x520470
{
    Reanimation* aStinkyReanim = mApp->ReanimationGet(theStinky->mGridItemReanimID);  // 说明见档尾（ZenGarden::StinkyAnimRateUpdate）

    if (IsStinkyHighOnChocolate())
    {
        if (theStinky->mGridItemState == GridItemState::GRIDITEM_STINKY_WALKING_LEFT ||
            theStinky->mGridItemState == GridItemState::GRIDITEM_STINKY_WALKING_RIGHT)
        {
            aStinkyReanim->mAnimRate = 12.0f;
        }
        else if (theStinky->mGridItemState == GridItemState::GRIDITEM_STINKY_TURNING_RIGHT ||
            theStinky->mGridItemState == GridItemState::GRIDITEM_STINKY_TURNING_LEFT)
        {
            aStinkyReanim->mAnimRate = 12.0f;
        }
    }
    else
    {
        if (theStinky->mGridItemState == GridItemState::GRIDITEM_STINKY_WALKING_LEFT ||
            theStinky->mGridItemState == GridItemState::GRIDITEM_STINKY_WALKING_RIGHT)
        {
            aStinkyReanim->mAnimRate = 6.0f;
        }
        else if (theStinky->mGridItemState == GridItemState::GRIDITEM_STINKY_TURNING_RIGHT ||
            theStinky->mGridItemState == GridItemState::GRIDITEM_STINKY_TURNING_LEFT)
        {
            aStinkyReanim->mAnimRate = 6.0f;
        }
    }
}


//0x520500
void ZenGarden::StinkyUpdate(GridItem* theStinky)
{
    Reanimation* aStinkyReanim = mApp->ReanimationGet(theStinky->mGridItemReanimID);

    __time32_t aNow = _time32(NULL);
    if (mApp->mPlayerInfo->mLastStinkyChocolateTime > aNow || 
        mApp->mPlayerInfo->mPurchases[(int)StoreItem::STORE_ITEM_STINKY_THE_SNAIL] > aNow)
    {
        ResetStinkyTimers();
    }

    bool aStinkyHighOnChocolate = IsStinkyHighOnChocolate();
    UpdateStinkyMotionTrail(theStinky, aStinkyHighOnChocolate);

    if (theStinky->mGridItemState == GridItemState::GRIDITEM_STINKY_FALLING_ASLEEP)
    {
        if (aStinkyReanim->mLoopCount > 0)
        {
            StinkyFinishFallingAsleep(theStinky, 20);
        }
        return;
    }

    if (theStinky->mGridItemState == GridItemState::GRIDITEM_STINKY_SLEEPING)
    {
        Reanimation* aSleepingReanim = FindReanimAttachment(aStinkyReanim->GetTrackInstanceByName("shell")->mAttachmentID);
        TOD_ASSERT(aSleepingReanim);

        if (mBoard->mCursorObject->mCursorType == CursorType::CURSOR_TYPE_CHOCOLATE)
        {
            aSleepingReanim->AssignRenderGroupToPrefix("z", RENDER_GROUP_HIDDEN);
        }
        else
        {
            aSleepingReanim->AssignRenderGroupToPrefix("z", RENDER_GROUP_NORMAL);
        }

        if (ShouldStinkyBeAwake())
        {
            StinkyWakeUp(theStinky);
        }
        return;
    }

    if (theStinky->mGridItemState == GridItemState::GRIDITEM_STINKY_WAKING_UP)
    {
        if (aStinkyReanim->mLoopCount > 0)
        {
            theStinky->mGridItemState = GridItemState::GRIDITEM_STINKY_WALKING_LEFT;
            aStinkyReanim->PlayReanim("anim_crawl", ReanimLoopType::REANIM_LOOP, 10, 6.0f);
            StinkyPickGoal(theStinky);
        }
        return;
    }

    if (!ShouldStinkyBeAwake())
    {
        if (theStinky->mPosY < STINKY_SLEEP_POS_Y)
        {
            if (theStinky->mGoalY != STINKY_SLEEP_POS_Y)
            {
                theStinky->mGoalY = STINKY_SLEEP_POS_Y + 10.0f;
            }
        }
        else
        {
            if (theStinky->mGridItemState == GridItemState::GRIDITEM_STINKY_WALKING_LEFT)
            {
                StinkyStartFallingAsleep(theStinky);
                return;
            }
            else if (theStinky->mGridItemState == GridItemState::GRIDITEM_STINKY_WALKING_RIGHT)
            {
                Reanimation* aReanim = mApp->ReanimationGet(theStinky->mGridItemReanimID);
                theStinky->mGridItemState = GridItemState::GRIDITEM_STINKY_TURNING_LEFT;
                aReanim->PlayReanim("turn", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 10, 6.0f);
                theStinky->mMotionTrailCount = 0;
                theStinky->mGoalX = theStinky->mPosX;
                theStinky->mGoalY = theStinky->mPosY;
                return;
            }
        }
    }

    if (theStinky->mGridItemCounter > 0)
    {
        theStinky->mGridItemCounter--;
    }

    for (Coin* aCoin = NULL; mBoard->IterateCoins(aCoin); )
    {
        if (!aCoin->mIsBeingCollected && Distance2D(aCoin->mPosX, aCoin->mPosY + STINKY_COIN_OFFSET_Y, theStinky->mPosX, theStinky->mPosY) < 20.0f)
        {
            aCoin->PlayCollectSound();
            aCoin->Collect();
        }
    }

    if (theStinky->mGridItemState == GridItemState::GRIDITEM_STINKY_WALKING_LEFT || theStinky->mGridItemState == GridItemState::GRIDITEM_STINKY_WALKING_RIGHT)
    {
        if (mBoard->mCursorObject->mCursorType == CursorType::CURSOR_TYPE_CHOCOLATE && !IsStinkyHighOnChocolate())
        {
            if (!aStinkyReanim->IsAnimPlaying("anim_idle"))
            {
                aStinkyReanim->PlayReanim("anim_idle", ReanimLoopType::REANIM_LOOP, 10, 6.0f);
            }
        }
        else if (!aStinkyReanim->IsAnimPlaying("anim_crawl"))
        {
            aStinkyReanim->PlayReanim("anim_crawl", ReanimLoopType::REANIM_LOOP, 10, 6.0f);
        }
    }

    float aDeltaX = theStinky->mPosX - theStinky->mGoalX;
    float aDeltaY = theStinky->mPosY - theStinky->mGoalY;
    float aSpeedY = 0.5f;
    float aSpeedX = aStinkyReanim->GetTrackVelocity("_ground") * 15.0f;
    if (aStinkyHighOnChocolate)
    {
        aSpeedY = 1.0f;
        aSpeedX = max(aSpeedX, 0.5f);
    }
    else if (mBoard->mCursorObject->mCursorType == CursorType::CURSOR_TYPE_CHOCOLATE)
    {
        aSpeedY = 0.0f;
        aSpeedX = 0.0f;
    }
    aSpeedY *= TodAnimateCurveFloatTime(20.0f, 5.0f, fabs(aDeltaY), 1.0f, 0.2f, TodCurves::CURVE_LINEAR);
    if (theStinky->mGridItemState == GridItemState::GRIDITEM_STINKY_WALKING_LEFT)
    {
        theStinky->mPosX -= aSpeedX;
        if (theStinky->mPosX < theStinky->mGoalX)
        {
            theStinky->mPosX = theStinky->mGoalX;
        }
    }
    else if (theStinky->mGridItemState == GridItemState::GRIDITEM_STINKY_WALKING_RIGHT)
    {
        theStinky->mPosX += aSpeedX;
        if (theStinky->mPosX > theStinky->mGoalX)
        {
            theStinky->mPosX = theStinky->mGoalX;
        }
    }

    if (theStinky->mGridItemState == GridItemState::GRIDITEM_STINKY_WALKING_LEFT || theStinky->mGridItemState == GridItemState::GRIDITEM_STINKY_WALKING_RIGHT)
    {
        if (fabs(aDeltaY) < aSpeedY)
        {
            theStinky->mPosY = theStinky->mGoalY;
        }
        else if (aDeltaY > 0.0f)
        {
            theStinky->mPosY -= aSpeedY;
        }
        else
        {
            theStinky->mPosY += aSpeedY;
        }

        if (fabs(aDeltaX) < 5.0f && fabs(aDeltaY) < 5.0f)
        {
            StinkyPickGoal(theStinky);
        }
        else if (theStinky->mGridItemCounter == 0)
        {
            StinkyPickGoal(theStinky);
        }
    }

    if (theStinky->mGridItemState == GridItemState::GRIDITEM_STINKY_TURNING_LEFT)
    {
        if (aStinkyReanim->mLoopCount > 0)
        {
            theStinky->mGridItemState = GridItemState::GRIDITEM_STINKY_WALKING_LEFT;
            aStinkyReanim->PlayReanim("anim_crawl", ReanimLoopType::REANIM_LOOP, 10, 6.0f);
        }
    }
    else if (theStinky->mGridItemState == GridItemState::GRIDITEM_STINKY_TURNING_RIGHT)
    {
        if (aStinkyReanim->mLoopCount > 0)
        {
            theStinky->mGridItemState = GridItemState::GRIDITEM_STINKY_WALKING_RIGHT;
            aStinkyReanim->PlayReanim("anim_crawl", ReanimLoopType::REANIM_LOOP, 10, 6.0f);
        }
    }

    StinkyAnimRateUpdate(theStinky);   
    if (theStinky->mGridItemState == GridItemState::GRIDITEM_STINKY_WALKING_RIGHT || theStinky->mGridItemState == GridItemState::GRIDITEM_STINKY_TURNING_LEFT)
    {
        aStinkyReanim->OverrideScale(-0.8f, 0.8f);
        aStinkyReanim->SetPosition(theStinky->mPosX + 69.0f, theStinky->mPosY);
    }
    else
    {
        aStinkyReanim->OverrideScale(0.8f, 0.8f);
        aStinkyReanim->SetPosition(theStinky->mPosX, theStinky->mPosY);
    }

    theStinky->mRenderOrder = Board::MakeRenderOrder(RenderLayer::RENDER_LAYER_PLANT, 0, theStinky->mPosY - STINKY_RENDER_ORDER_OFFSET);
}

//0x520AC0
void ZenGarden::ZenToolUpdate(GridItem* theZenTool)
{
    Reanimation* aToolReanim = mApp->ReanimationTryToGet(theZenTool->mGridItemReanimID);
    if (aToolReanim == NULL)
    {
        return;
    }

    int aPlayTime = 1;
    if (theZenTool->mGridItemState == GridItemState::GRIDITEM_STATE_ZEN_TOOL_PHONOGRAPH)
    {
        aPlayTime = 2;
    }
    if (aToolReanim->mLoopCount >= aPlayTime)
    {
        DoFeedingTool(theZenTool->mPosX, theZenTool->mPosY, theZenTool->mGridItemState);
        theZenTool->GridItemDie();
    }
}













//0x520B30
void ZenGarden::ZenGardenUpdate()
{
    if (mApp->GetDialog(Dialogs::DIALOG_STORE))
    {
        return;
    }

    mApp->UpdateCrazyDave();
    // [1051] 原为每句写 mBoard->mChallenge。原版 520B73 在判断光标之前只读一次 [ecx+160h]，之后都用 eax
    Challenge* aChallenge = mBoard->mChallenge;
    if (mBoard->mCursorObject->mCursorType != CursorType::CURSOR_TYPE_NORMAL)
    {
        aChallenge->mChallengeState = ChallengeState::STATECHALLENGE_NORMAL;
        aChallenge->mChallengeStateCounter = ZEN_GARDEN_FADE_DELAY;
    }
    else if (mApp->mBoard->mTutorialState == TutorialState::TUTORIAL_OFF)
    {
        if (aChallenge->mChallengeStateCounter > 0)
        {
            aChallenge->mChallengeStateCounter--;
        }
        if (aChallenge->mChallengeState == ChallengeState::STATECHALLENGE_NORMAL && aChallenge->mChallengeStateCounter == 0)
        {
            aChallenge->mChallengeState = ChallengeState::STATECHALLENGE_ZEN_FADING;
            aChallenge->mChallengeStateCounter = 50;
        }
    }

    UpdatePlantNeeds();
    for (Plant* aPlant = NULL; mBoard->IteratePlants(aPlant); )
    {
        if (aPlant->mPottedPlantIndex != -1)
        {
            PottedPlantUpdate(aPlant);
        }
    }
    for (GridItem* aGridItem = NULL; mBoard->IterateGridItems(aGridItem); )
    {
        if (aGridItem->mGridItemType == GridItemType::GRIDITEM_ZEN_TOOL)
        {
            ZenToolUpdate(aGridItem);
        }
        // [1051] 原为 else if。原版 520C2C call ZenToolUpdate 之后 520C31 再比一次 cmp [esi+8],ebx（0Ah）：两个独立的 if
        if (aGridItem->mGridItemType == GridItemType::GRIDITEM_STINKY)
        {
            StinkyUpdate(aGridItem);
        }
    }

    if (mBoard->mTutorialState == TutorialState::TUTORIAL_ZEN_GARDEN_KEEP_WATERING && CountPlantsNeedingFertilizer() > 0)
    {
        mBoard->DisplayAdvice(_S("[ADVICE_ZEN_GARDEN_VISIT_STORE]"), MessageStyle::MESSAGE_STYLE_HINT_TALL_LONG, AdviceType::ADVICE_NONE);
        mBoard->mTutorialState = TutorialState::TUTORIAL_ZEN_GARDEN_VISIT_STORE;
        mBoard->mStoreButton->mDisabled = false;
        mBoard->mStoreButton->mBtnNoDraw = false;
    }
}









//0x520CF0
GridItem* ZenGarden::GetStinky()
{
    for (GridItem* aGridItem = NULL; mBoard->IterateGridItems(aGridItem); )
    {
        if (aGridItem->mGridItemType == GridItemType::GRIDITEM_STINKY)
        {
            return aGridItem;
        }
    }
    return NULL;
}
void ZenGarden::GotoNextGarden()  //0x520D30
{
    LeaveGarden();
    mBoard->ClearAdvice(AdviceType::ADVICE_NONE);
    mBoard->mPlants.DataArrayFreeAll();
    mBoard->mCoins.DataArrayFreeAll();
    mApp->mEffectSystem->EffectSystemFreeAll();

    bool aGoToTree = false;
    if (mGardenType == GardenType::GARDEN_MAIN)
    {
        if (mApp->mPlayerInfo->mPurchases[(int)StoreItem::STORE_ITEM_MUSHROOM_GARDEN])
        {
            mGardenType = GardenType::GARDEN_MUSHROOM;
            mBoard->mBackground = BackgroundType::BACKGROUND_MUSHROOM_GARDEN;
        }
        else if (mApp->mPlayerInfo->mPurchases[(int)StoreItem::STORE_ITEM_AQUARIUM_GARDEN])
        {
            mGardenType = GardenType::GARDEN_AQUARIUM;
            mBoard->mBackground = BackgroundType::BACKGROUND_ZOMBIQUARIUM;
        }
        else if (mApp->mPlayerInfo->mPurchases[(int)StoreItem::STORE_ITEM_TREE_OF_WISDOM])
        {
            aGoToTree = true;
        }
    }
    else if (mGardenType == GardenType::GARDEN_MUSHROOM)
    {
        if (mApp->mPlayerInfo->mPurchases[(int)StoreItem::STORE_ITEM_AQUARIUM_GARDEN])
        {
            mGardenType = GardenType::GARDEN_AQUARIUM;
            mBoard->mBackground = BackgroundType::BACKGROUND_ZOMBIQUARIUM;
        }
        else if (mApp->mPlayerInfo->mPurchases[(int)StoreItem::STORE_ITEM_TREE_OF_WISDOM])
        {
            aGoToTree = true;
        }
        else
        {
            mGardenType = GardenType::GARDEN_MAIN;
            mBoard->mBackground = BackgroundType::BACKGROUND_GREENHOUSE;
        }
    }
    else if (mGardenType == GardenType::GARDEN_AQUARIUM)
    {
        if (mApp->mPlayerInfo->mPurchases[(int)StoreItem::STORE_ITEM_TREE_OF_WISDOM])
        {
            aGoToTree = true;
        }
        else
        {
            mGardenType = GardenType::GARDEN_MAIN;
            mBoard->mBackground = BackgroundType::BACKGROUND_GREENHOUSE;
        }
    }
    if (aGoToTree)
    {
        mApp->KillBoard();
        mApp->PreNewGame(GameMode::GAMEMODE_TREE_OF_WISDOM, false);
        return;
    }

    if (mBoard->mBackground == BackgroundType::BACKGROUND_MUSHROOM_GARDEN)
    {
        TodLoadResources("DelayLoad_MushroomGarden");
    }
    else if (mBoard->mBackground == BackgroundType::BACKGROUND_GREENHOUSE)
    {
        TodLoadResources("DelayLoad_GreenHouseGarden");
        TodLoadResources("DelayLoad_GreenHouseOverlay");
    }
    else if (mBoard->mBackground == BackgroundType::BACKGROUND_ZOMBIQUARIUM)
    {
        TodLoadResources("DelayLoad_Zombiquarium");
        TodLoadResources("DelayLoad_GreenHouseOverlay");
    }
    else
    {
        TOD_ASSERT();
    }

    if ((mBoard->mBackground == BackgroundType::BACKGROUND_MUSHROOM_GARDEN || mBoard->mBackground == BackgroundType::BACKGROUND_ZOMBIQUARIUM))
    {
        if (!mApp->mPlayerInfo->mPurchases[(int)StoreItem::STORE_ITEM_WHEEL_BARROW])
        {
            mBoard->DisplayAdvice(_S("[ADVICE_NEED_WHEELBARROW]"), MessageStyle::MESSAGE_STYLE_HINT_TALL_FAST, AdviceType::ADVICE_NEED_WHEELBARROW);
        }
    }

    ZenGardenInitLevel(true);
}
void ZenGarden::MouseDownWithFullWheelBarrow(int x, int y)  //0x5210F0
{
    PottedPlant* aPottedPlant = GetPottedPlantInWheelbarrow();
    TOD_ASSERT(aPottedPlant);

    if (mApp->mZenGarden->mGardenType == GardenType::GARDEN_AQUARIUM && !Plant::IsAquatic(aPottedPlant->mSeedType))
    {
        mBoard->DisplayAdvice(_S("[ZEN_ONLY_AQUATIC_PLANTS]"), MessageStyle::MESSAGE_STYLE_HINT_TALL_FAST, AdviceType::ADVICE_NONE);
        return;
    }

    int aGridX = mBoard->PixelToGridX(x, y);
    int aGridY = mBoard->PixelToGridY(x, y);

    if (aGridX == -1 || aGridY == -1)
    {
        return;
    }

    PlantingReason aReason = mBoard->CanPlantAt(aGridX, aGridY, aPottedPlant->mSeedType);

    if (aReason != PlantingReason::PLANTING_OK)
    {
        return;
    }

    aPottedPlant->mWhichZenGarden = mGardenType;
    aPottedPlant->mX = aGridX;
    aPottedPlant->mY = aGridY;

    int aPottedPlantIndex = ((int)aPottedPlant - (int)mApp->mPlayerInfo->mPottedPlant) / (int)sizeof(PottedPlant);
    Plant* aPlant = PlacePottedPlant(aPottedPlantIndex);
    mBoard->DoPlantingEffects(aPottedPlant->mX, aPottedPlant->mY, aPlant);
}

void ZenGarden::MouseDownWithEmptyWheelBarrow(Plant* thePlant)  //0x521280
{
    PottedPlant* aPottedPlant = PottedPlantFromIndex(thePlant->mPottedPlantIndex);

    RemovePottedPlant(thePlant);

    aPottedPlant->mWhichZenGarden = GardenType::GARDEN_WHEELBARROW;
    aPottedPlant->mX = 0;
    aPottedPlant->mY = 0;

    mApp->PlayFoley(FoleyType::FOLEY_PLANT);
}

PottedPlant* ZenGarden::GetPottedPlantInWheelbarrow()  //0x521310
{
    for (int i = 0; i < mApp->mPlayerInfo->mNumPottedPlants; i++)
    {
        PottedPlant* aPottedPlant = PottedPlantFromIndex(i);

        if (aPottedPlant->mWhichZenGarden == GardenType::GARDEN_WHEELBARROW)
        {
            return aPottedPlant;
        }
    }


    return NULL;
}
































































SpecialGridPlacement* ZenGarden::GetSpecialGridPlacements(int& theCount)
{
    if (mBoard->mBackground == BackgroundType::BACKGROUND_MUSHROOM_GARDEN)
    {
        theCount = LENGTH(gMushroomGridPlacement);
        return gMushroomGridPlacement;
    }
    if (mBoard->mBackground == BackgroundType::BACKGROUND_ZOMBIQUARIUM)
    {
        theCount = LENGTH(gAquariumGridPlacement);
        return gAquariumGridPlacement;
    }
    if (mBoard->mBackground == BackgroundType::BACKGROUND_GREENHOUSE)
    {
        theCount = LENGTH(gGreenhouseGridPlacement);
        return gGreenhouseGridPlacement;
        }


        TOD_ASSERT();  // [1051] 原为后面还有 return nullptr;。原版这条路径没有回传值（内联处读的是未初始化的堆栈：GridToPixelX 里的 mov eax,[esp]）

}

int ZenGarden::PixelToGridX(int theX, int theY)  //0x521350
{
    int aCount;
    SpecialGridPlacement* aSpecialGrids = GetSpecialGridPlacements(aCount);

    for (int i = 0; i < aCount; i++)
    {
        SpecialGridPlacement& aGrid = aSpecialGrids[i];




        if (theX >= aGrid.mPixelX && theX <= aGrid.mPixelX + 80 && theY >= aGrid.mPixelY && theY <= aGrid.mPixelY + 85)
        {
            return aGrid.mGridX;
        }
    }

    return -1;
}

int ZenGarden::PixelToGridY(int theX, int theY)  //0x5213D0
{
    int aCount;
    SpecialGridPlacement* aSpecialGrids = GetSpecialGridPlacements(aCount);

    for (int i = 0; i < aCount; i++)
    {
        SpecialGridPlacement& aGrid = aSpecialGrids[i];




        if (theX >= aGrid.mPixelX && theX <= aGrid.mPixelX + 80 && theY >= aGrid.mPixelY && theY <= aGrid.mPixelY + 85)
        {
            return aGrid.mGridY;
        }
    }

    return -1;
}

int ZenGarden::GridToPixelX(int theGridX, int theGridY)  //0x521450
{
    int aCount;
    SpecialGridPlacement* aSpecialGrids = GetSpecialGridPlacements(aCount);

    for (int i = 0; i < aCount; i++)
    {
        SpecialGridPlacement& aGrid = aSpecialGrids[i];


        if (theGridX == aGrid.mGridX && theGridY == aGrid.mGridY)
        {
            return aGrid.mPixelX;
        }
    }

    return -1;
}

int ZenGarden::GridToPixelY(int theGridX, int theGridY)  //0x5214C0
{
    int aCount;
    SpecialGridPlacement* aSpecialGrids = GetSpecialGridPlacements(aCount);

    for (int i = 0; i < aCount; i++)
    {
        SpecialGridPlacement& aGrid = aSpecialGrids[i];


        if (theGridX == aGrid.mGridX && theGridY == aGrid.mGridY)
        {
            return aGrid.mPixelY;
        }
    }

    return -1;
}

void ZenGarden::DrawBackdrop(Graphics* g)  //0x521530
{
    if (mGardenType != GardenType::GARDEN_AQUARIUM)
        return;
    if (mBoard->mCursorObject->mCursorType == CursorType::CURSOR_TYPE_PLANT_FROM_WHEEL_BARROW ||
        mBoard->mCursorObject->mCursorType == CursorType::CURSOR_TYPE_WHEEELBARROW || 
        mBoard->mCursorObject->mCursorType == CursorType::CURSOR_TYPE_PLANT_FROM_GLOVE)
    {
        int aCount;
        SpecialGridPlacement* aSpecialGrids = GetSpecialGridPlacements(aCount);

        for (int i = 0; i < aCount; i++)
        {
            SpecialGridPlacement& aGrid = aSpecialGrids[i];

            Plant* aPlant = mBoard->GetTopPlantAt(aGrid.mGridX, aGrid.mGridY, PlantPriority::TOPPLANT_ZEN_TOOL_ORDER);

            if (aPlant == NULL)
            {



                TodDrawImageCelScaled(g, IMAGE_PLANTSHADOW, aGrid.mPixelX - 35, (aGrid.mPixelY + 33), 0, 0, 1.7f, 1.7f);
            }
        }
    }
}

void ZenGarden::ShowTutorialArrowOnWateringCan()  //0x521660
{
    Rect aButtonRect = mBoard->GetZenButtonRect(GameObjectType::OBJECT_TYPE_WATERING_CAN);
    mBoard->TutorialArrowShow(aButtonRect.mX + 10, aButtonRect.mY + 10);
    mBoard->DisplayAdvice(_S("[ADVICE_ZEN_GARDEN_PICK_UP_WATER]"), MessageStyle::MESSAGE_STYLE_ZEN_GARDEN_LONG, AdviceType::ADVICE_NONE);
    mBoard->mTutorialState = TutorialState::TUTORIAL_ZEN_GARDEN_PICKUP_WATER;
}

void ZenGarden::AdvanceCrazyDaveDialog()  //0x5217A0
{


    if (mApp->mCrazyDaveMessageIndex == -1 || mApp->GetDialog(Dialogs::DIALOG_STORE) || mApp->GetDialog(Dialogs::DIALOG_ZEN_SELL))
    {
        return;
    }

    if (mApp->mCrazyDaveMessageIndex == 2104)
    {
        ShowTutorialArrowOnWateringCan();
    }

    if (!mApp->AdvanceCrazyDaveText())
    {
        mApp->CrazyDaveLeave();
        return;
    }


    if (mApp->mCrazyDaveMessageIndex == 2102 && mApp->mPlayerInfo->mNumPottedPlants == 0)
    {
        for (int i = 0; i < 2; i++)
        {
            PottedPlant aPottedPlant;
            aPottedPlant.InitializePottedPlant(SeedType::SEED_MARIGOLD);
            aPottedPlant.mDrawVariation = (DrawVariation)RandRangeInt((int)DrawVariation::VARIATION_MARIGOLD_WHITE, (int)DrawVariation::VARIATION_MARIGOLD_LIGHT_GREEN);
            aPottedPlant.mFeedingsPerGrow = 3;
            mApp->mZenGarden->AddPottedPlant(&aPottedPlant);
        }
    }
}

bool ZenGarden::MouseDownZenGarden(int x, int y, int theClickCount, HitResult* theHitResult)  //0x521880
{
    Challenge* aChallenge = mBoard->mChallenge;  // 说明见档尾（ZenGarden::MouseDownZenGarden）
    if (aChallenge->mChallengeState == ChallengeState::STATECHALLENGE_ZEN_FADING)
    {
        aChallenge->mChallengeState = ChallengeState::STATECHALLENGE_NORMAL;
    }
    aChallenge->mChallengeStateCounter = ZEN_GARDEN_FADE_DELAY;

    if (theHitResult->mObjectType == GameObjectType::OBJECT_TYPE_STINKY && mBoard->mCursorObject->mCursorType == CursorType::CURSOR_TYPE_NORMAL)
    {
        WakeStinky();
    }
    else if (mBoard->mCursorObject->mCursorType == CursorType::CURSOR_TYPE_GLOVE)
    {
        if (mBoard->CanUseGameObject(GameObjectType::OBJECT_TYPE_WHEELBARROW))
        {
            Rect aButtonRect = mBoard->GetZenButtonRect(GameObjectType::OBJECT_TYPE_WHEELBARROW);
            PottedPlant* aPottedPlant = GetPottedPlantInWheelbarrow();
            if (aButtonRect.Contains(x, y) && aPottedPlant)
            {
                mBoard->ClearCursor();
                mBoard->mCursorObject->mType = aPottedPlant->mSeedType;
                mBoard->mCursorObject->mImitaterType = SeedType::SEED_NONE;
                mBoard->mCursorObject->mCursorType = CursorType::CURSOR_TYPE_PLANT_FROM_WHEEL_BARROW;
                return true;
            }
        }
    }
    else if (mBoard->mCursorObject->mCursorType == CursorType::CURSOR_TYPE_PLANT_FROM_GLOVE)
    {
        if (mBoard->CanUseGameObject(GameObjectType::OBJECT_TYPE_WHEELBARROW))
        {
            Rect aButtonRect = mBoard->GetZenButtonRect(GameObjectType::OBJECT_TYPE_WHEELBARROW);
            Plant* aPlant = mBoard->mPlants.DataArrayTryToGet(mBoard->mCursorObject->mGlovePlantID);
            if (aPlant && aButtonRect.Contains(x, y) && GetPottedPlantInWheelbarrow() == NULL)
            {
                MouseDownWithEmptyWheelBarrow(aPlant);
                mBoard->ClearCursor();
                return true;
            }
        }
    }
    else if (theHitResult->mObjectType == GameObjectType::OBJECT_TYPE_NONE && mBoard->mCursorObject->mCursorType == CursorType::CURSOR_TYPE_NORMAL && 


        mGardenType == GardenType::GARDEN_AQUARIUM && theClickCount <= -1)
    {
        mApp->PlaySample(SOUND_TAPGLASS);
    }

    if (mApp->mCrazyDaveMessageIndex != -1)
    {
        AdvanceCrazyDaveDialog();
        return true;
    }

    return false;
}

PottedPlant* ZenGarden::PottedPlantFromIndex(int thePottedPlantIndex)
{
    TOD_ASSERT(thePottedPlantIndex >= 0 && thePottedPlantIndex < mApp->mPlayerInfo->mNumPottedPlants);
    return &mApp->mPlayerInfo->mPottedPlant[thePottedPlantIndex];
}

void ZenGarden::SetPlantAnimSpeed(Plant* thePlant)  //0x521AC0
{
    Reanimation* aBodyReanim = mApp->ReanimationGet(thePlant->mBodyReanimID);
    PottedPlant* aPottedPlant = PottedPlantFromIndex(thePlant->mPottedPlantIndex);

    bool aPlantHighOnChocolate = PlantHighOnChocolate(aPottedPlant);
    bool aPlantAtHighRate = aBodyReanim->mAnimRate >= 25.0f;

    if (aPlantAtHighRate == aPlantHighOnChocolate)
    {
        return;
    }







    float aTargetRate;
    if (thePlant->mSeedType == SeedType::SEED_PEASHOOTER || thePlant->mSeedType == SeedType::SEED_SNOWPEA || thePlant->mSeedType == SeedType::SEED_REPEATER || 
        thePlant->mSeedType == SeedType::SEED_LEFTPEATER || thePlant->mSeedType == SeedType::SEED_GATLINGPEA || thePlant->mSeedType == SeedType::SEED_SPLITPEA || 
        thePlant->mSeedType == SeedType::SEED_THREEPEATER || thePlant->mSeedType == SeedType::SEED_MARIGOLD)
    {
        aTargetRate = RandRangeFloat(15.0f, 20.0f);
    }
    else if (thePlant->mSeedType == SeedType::SEED_POTATOMINE)
    {
        aTargetRate = 12.0f;
    }
    else
    {
        aTargetRate = RandRangeFloat(10.0f, 15.0f);
    }

    if (aPlantHighOnChocolate)
    {
        aTargetRate *= 2.0f;
        aTargetRate = max(25.0f, aTargetRate);
    }

    aBodyReanim->mAnimRate = aTargetRate;

    Reanimation* aHeadReanim = mApp->ReanimationTryToGet(thePlant->mHeadReanimID);
    Reanimation* aHeadReanim2 = mApp->ReanimationTryToGet(thePlant->mHeadReanimID2);
    Reanimation* aHeadReanim3 = mApp->ReanimationTryToGet(thePlant->mHeadReanimID3);

    if (aHeadReanim)
    {
        aHeadReanim->mAnimRate = aBodyReanim->mAnimRate;
        aHeadReanim->mAnimTime = aBodyReanim->mAnimTime;
    }
    if (aHeadReanim2)
    {
        aHeadReanim2->mAnimRate = aBodyReanim->mAnimRate;
        aHeadReanim2->mAnimTime = aBodyReanim->mAnimTime;
    }
    if (aHeadReanim3)
    {
        aHeadReanim3->mAnimRate = aBodyReanim->mAnimRate;
        aHeadReanim3->mAnimTime = aBodyReanim->mAnimTime;
    }
}

int ZenGarden::PlantGetMinutesSinceHappy(Plant* thePlant)  //0x521CC0
{
    PottedPlant* aPottedPlant = PottedPlantFromIndex(thePlant->mPottedPlantIndex);
    // [1051] 原为 64 位元相减、相除后才截断；原版只做低 32 位元的相减与除法
    __time64_t aNow = _time64(NULL);  // 说明见档尾（ZenGarden::PlantGetMinutesSinceHappy）
    __int64 aSecondsSinceHappy = aNow - aPottedPlant->mLastNeedFulfilledTime;
    int aMinutes = (int)aSecondsSinceHappy / 60;

    if (PlantHighOnChocolate(aPottedPlant))
    {
        aMinutes = 0;
    }

    return aMinutes;
}
bool ZenGarden::PlantHighOnChocolate(PottedPlant* thePottedPlant)  // 位置与测试版不同（单档编译量过）：把它放到 ZenGardenInitLevel 之前、WasPlantFertilizedInLastHour 放到 852～860 的空行、PlantSetLaunchCounter 放到这里时，全档函数在目标档里的先后才都相同
{
    // 先存进 64 位元的区域变量 aNow（结果相同）。1051 521AC0（SetPlantAnimSpeed，内联了这个函数）开头 sub esp,8，
    //         多出来的 4 位元组没有人读写：推测被内联的函数里的 64 位元具名变量留在内联它的函数的框架上
    // 名字 aNow 是照测试版 PlantGetMinutesSinceHappy（519A30）记的 aNow 取的：这个函数在测试版到处被内联，没有它自己的记录
    __time64_t aNow = _time64(NULL);
    if (aNow - thePottedPlant->mLastChocolateTime < 300)
        return true;
    return false;
}
void ZenGarden::PlantUpdateProduction(Plant* thePlant)  //0x521D40
{
    thePlant->mLaunchCounter--;

    SetPlantAnimSpeed(thePlant);

    PottedPlant* aPottedPlant = PottedPlantFromIndex(thePlant->mPottedPlantIndex);

    if (PlantHighOnChocolate(aPottedPlant))
    {

        thePlant->mLaunchCounter--;
    }

    if (thePlant->mLaunchCounter <= 0)
    {
        PlantSetLaunchCounter(thePlant);

        mApp->PlayFoley(FoleyType::FOLEY_SPAWN_SUN);

        int aCoinHit = Rand(1000);


        int aMinutesSinceHappy = PlantGetMinutesSinceHappy(thePlant);
        aCoinHit += TodAnimateCurve(5, 30, aMinutesSinceHappy, 0, 80, TodCurves::CURVE_LINEAR);

        CoinType aCoinType = CoinType::COIN_SILVER;





        if (aCoinHit < 100)
        {
            aCoinType = CoinType::COIN_GOLD;
        }

        mBoard->AddCoin(thePlant->mX, thePlant->mY, aCoinType, CoinMotion::COIN_MOTION_COIN);
    }
}

void ZenGarden::PottedPlantUpdate(Plant* thePlant)  //0x521E70
{
    PottedPlant* aPottedPlant = PottedPlantFromIndex(thePlant->mPottedPlantIndex);
    __time64_t aNow = _time64(NULL);
    if (aPottedPlant->mLastWateredTime > aNow || 
        aPottedPlant->mLastNeedFulfilledTime > aNow || 
        aPottedPlant->mLastFertilizedTime > aNow || 
        aPottedPlant->mLastChocolateTime > aNow)
    {
        ResetPlantTimers(aPottedPlant);
    }

    if (thePlant->mIsAsleep)
    {
        return;
    }
    if (thePlant->mStateCountdown > 0)
    {
        thePlant->mStateCountdown--;
    }
    if (aPottedPlant->mPlantAge == PottedPlantAge::PLANTAGE_FULL && WasPlantNeedFulfilledToday(aPottedPlant))
    {
        PlantUpdateProduction(thePlant);
    }
    UpdatePlantEffectState(thePlant);
}









//0x521F30
void ZenGarden::DrawPlantOverlay(Graphics* g, Plant* thePlant)
{
    if (thePlant->mPottedPlantIndex == -1)
    {
        return;
    }

    PottedPlant* aPottedPlant = PottedPlantFromIndex(thePlant->mPottedPlantIndex);
    PottedPlantNeed aPlantNeed = mApp->mZenGarden->GetPlantsNeed(aPottedPlant);
    if (aPlantNeed == PottedPlantNeed::PLANTNEED_NONE)
    {
        return;
    }

    g->DrawImage(IMAGE_PLANTSPEECHBUBBLE, 50, 0);
    switch (aPlantNeed)
    {
    case PottedPlantNeed::PLANTNEED_FERTILIZER:
        g->DrawImageCel(IMAGE_ZEN_NEED_ICONS, 61, 7, 0, 0);
        break;

    case PottedPlantNeed::PLANTNEED_BUGSPRAY:
        g->DrawImageCel(IMAGE_ZEN_NEED_ICONS, 61, 7, 1, 0);
        break;

    case PottedPlantNeed::PLANTNEED_PHONOGRAPH:
        g->DrawImageCel(IMAGE_ZEN_NEED_ICONS, 60, 7, 2, 0);
        break;

    case PottedPlantNeed::PLANTNEED_WATER:
        g->DrawImage(IMAGE_WATERDROP, 67, 9);
        break;
    }
}



bool ZenGarden::CanDropPottedPlantLoot()
{
    if (!mApp->HasFinishedAdventure())  // 说明见档尾（ZenGarden::CanDropPottedPlantLoot）
    {
        return false;
    }
    if (mApp->mZenGarden->IsZenGardenFull(true))
    {
        return false;
    }
    return true;
}












//0x521FE0
void ZenGarden::WakeStinky()
{
    __time32_t aNow = _time32(NULL);
    mApp->mPlayerInfo->mPurchases[(int)StoreItem::STORE_ITEM_STINKY_THE_SNAIL] = aNow;
    mApp->PlaySample(SOUND_TAP);
    mBoard->ClearAdvice(AdviceType::ADVICE_STINKY_SLEEPING);
    gLawnApp->mPlayerInfo->mHasWokenStinky = TRUE;
}

bool ZenGarden::IsStinkySleeping()  // 测试版 519D10 在 ZenGarden.obj，行号 2749～2765，在 WakeStinky（2740）与 IsStinkyHighOnChocolate（2768）之间。1051 没有独立的函数体（各处内联）
{
    GridItem* aStinky = GetStinky();  // 测试版 519D10：2752 test eax,eax／jne，2754 先 return false，2757 cmp／sete al；写成 return a == b; 会多出 xor ecx,ecx（单档编译验证）。2757 到 }（2765）隔 8 行，照 if／else 排

    if (aStinky == NULL)
    {
        return false;
    }

    if (aStinky->mGridItemState == GridItemState::GRIDITEM_STINKY_SLEEPING)
    {
        return true;
    }
    else
    {
        return false;
    }
}

bool ZenGarden::IsStinkyHighOnChocolate()  //0x522090
{
    __time32_t aNow = _time32(NULL);  // 说明见档尾（ZenGarden::IsStinkyHighOnChocolate）
    if (aNow - mApp->mPlayerInfo->mLastStinkyChocolateTime < 3600)
        return true;
    return false;


}

bool ZenGarden::ShouldStinkyBeAwake()  //0x5220C0
{
    if (IsStinkyHighOnChocolate())
    {
        return true;
    }
    // 原为 return _time32(NULL) - mApp->mPlayerInfo->mPurchases[…] < 180; 一句。测试版 519D60 的行号表：第 2784 行只有 _time32 的呼叫
    __time32_t aNow = _time32(NULL);  //        （7 字节），第 2785 行是减法（17 字节），第 2787 行才是比较＝先存进具名的区域变量
    int aTimeSinceAwake = aNow - mApp->mPlayerInfo->mPurchases[(int)StoreItem::STORE_ITEM_STINKY_THE_SNAIL];

    if (aTimeSinceAwake <= 180)  // [1051] 原为 <
        return true;
    return false;





}

void ZenGarden::OpenStore()  //0x522110
{
    LeaveGarden();

    StoreScreen* aStore = mApp->ShowStoreScreen();

    if (mBoard->mTutorialState == TutorialState::TUTORIAL_ZEN_GARDEN_VISIT_STORE)
    {
        aStore->SetupForIntro(2600);
        mApp->mPlayerInfo->mPurchases[(int)StoreItem::STORE_ITEM_FERTILIZER] = PURCHASE_COUNT_OFFSET + 5;
    }

    aStore->mBackButton->SetLabel(_S("[STORE_BACK_TO_GAME]"));
    aStore->mPage = StorePage::STORE_PAGE_ZEN1;

    aStore->WaitForResult(true);

    if (aStore->mGoToTreeNow)
    {
        mApp->KillBoard();
        mApp->PreNewGame(GameMode::GAMEMODE_TREE_OF_WISDOM, false);
        return;
    }

    mApp->mMusic->MakeSureMusicIsPlaying(MusicTune::MUSIC_TUNE_ZEN_GARDEN);

    if (mBoard->mTutorialState == TutorialState::TUTORIAL_ZEN_GARDEN_VISIT_STORE)
    {
        mBoard->DisplayAdvice(_S("[ADVICE_ZEN_GARDEN_FERTILIZE]"), MessageStyle::MESSAGE_STYLE_ZEN_GARDEN_LONG, AdviceType::ADVICE_NONE);
        mBoard->mTutorialState = TutorialState::TUTORIAL_ZEN_GARDEN_FERTILIZE_PLANTS;
    }

    AddStinky();
}

void ZenGarden::SetupForZenTutorial()  //0x5222D0
{
    mBoard->mMenuButton->SetLabel(_S("[CONTINUE_BUTTON]"));
    mBoard->mStoreButton->mDisabled = true;
    mBoard->mStoreButton->mBtnNoDraw = true;
    mBoard->mMenuButton->mDisabled = true;
    mBoard->mMenuButton->mBtnNoDraw = true;

    mApp->CrazyDaveEnter();
    mApp->CrazyDaveTalkIndex(2100);
}

SeedType ZenGarden::PickRandomSeedType()  //0x5223B0
{
    SeedType aSeedList[40];

    int aSeedCount = 0;

    for (int i = 0; i < 40; i++)
    {
        SeedType aSeedType = (SeedType)i;


        if (aSeedType != SeedType::SEED_MARIGOLD && aSeedType != SeedType::SEED_FLOWERPOT)
        {



            aSeedList[aSeedCount] = aSeedType;
            aSeedCount++;
        }
    }
    return (SeedType)TodPickFromArray((int*)aSeedList, aSeedCount);
}

void ZenGarden::LeaveGarden()  //0x5223F0
{

    for (GridItem* aGridItem = NULL; mBoard->IterateGridItems(aGridItem); )
    {
        if (aGridItem->mGridItemType == GridItemType::GRIDITEM_ZEN_TOOL)
        {
            DoFeedingTool(aGridItem->mPosX, aGridItem->mPosY, aGridItem->mGridItemState);
            aGridItem->GridItemDie();
        }
        // [1051] 原为 else if。原版 522436 GridItemDie 之后接着 52243B cmp [esi+8],edi（edi=10）再判断一次，是各自独立的 if；GridItemDie 不改类型，结果相同
        if (aGridItem->mGridItemType == GridItemType::GRIDITEM_STINKY)
        {
            mApp->mPlayerInfo->mStinkyPosX = aGridItem->mPosX;
            mApp->mPlayerInfo->mStinkyPosY = aGridItem->mPosY;
            aGridItem->GridItemDie();
        }
    }

    for (Coin* aCoin = NULL; mBoard->IterateCoins(aCoin); )
    {
        if (aCoin->mIsBeingCollected)

            aCoin->ScoreCoin();
        else


            aCoin->Die();
    }
}

void ZenGarden::ResetPlantTimers(PottedPlant* thePottedPlant)
{
    thePottedPlant->mLastWateredTime = 0i64;
    thePottedPlant->mLastNeedFulfilledTime = 0i64;
    thePottedPlant->mLastFertilizedTime = 0i64;
    thePottedPlant->mLastChocolateTime = 0i64;
}

void ZenGarden::ResetStinkyTimers()
{
    mApp->mPlayerInfo->mPurchases[(int)StoreItem::STORE_ITEM_STINKY_THE_SNAIL] = 2;
    mApp->mPlayerInfo->mLastStinkyChocolateTime = 0;
}

bool ZenGarden::WasPlantFertilizedInLastHour(PottedPlant* thePottedPlant)  // 位置与测试版不同：放到 PlantShouldRefreshNeed 之前（852～860 的空行）时，GetPlantsNeed 等 6 个函数的先后就和测试版相同（单档编译量过）
{
    if (_time64(NULL) - thePottedPlant->mLastFertilizedTime < 3600)
        return true;
    return false;
}

bool ZenGarden::HasPurchasedStinky()  // 上游写在 PlantPottedDrawHeightOffset 与 AddStinky（呼叫它）之间；测试版行号表在那里没有空行，也没有指向别处的证据：放在这里是选的
{
    if (mApp->mPlayerInfo->mPurchases[(int)StoreItem::STORE_ITEM_STINKY_THE_SNAIL] != 0)
        return true;
    return false;
}

// ======== 档尾的说明 ========
// 正文的行大多照测试版的行号表排，有些地方没有空行可放说明：那些说明写在这里，按函数分段，
// 正文原处的行尾有记号。
//
// ---- 三个 …GridPlacement 阵列 ----
// 下面三个阵列原为 static。测试版是外部的：PDB 的 S_PUB32 ?gGreenhouseGridPlacement@@3PAVSpecialGridPlacement@@A、?gMushroomGridPlacement@@…、
//        ?gAquariumGridPlacement@@…（ZenGarden::GetSpecialGridPlacements 5195C0 引用的就是这三个公开符号）。
//        指令本身两种写法都一样，看得出来的只有这些符号
//
// ---- ZenGarden::PlantCanHaveChocolate ----
// [1051] 原为三个条件用 && 连在一句 return 里。原版各自返回 false：第一个 return false 的区块紧接在第一个比较后面
//        （51D6D1 je 51D6D7 / 51D6D3 xor al,al / pop esi / ret），后面两个条件往回跳进它（51D6DF je 51D6D3、51D6F5 jl / 51D6FC jb 51D6D3），最后 51D6FE mov al,1
//
// ---- ZenGarden::StinkyFinishFallingAsleep ----
// 原为 AttachReanim(aStinkyReanim->GetTrackInstanceByName("shell")->mAttachmentID, …);。测试版 51C1B0 第 1651 行呼叫 Reanimation::FindTrackIndex
//        （51C22D），第 1653 行才算 mTrackInstances + 索引×60h + 40h；没有呼叫 GetTrackInstanceByName（在 Reanimator.obj）
// [1051] 1651 与 1653 之间隔一行＝中间还有一句具名的轨道指针。
//        测试版 51C238 lea eax,[eax+2*eax] / shl eax,5 / add eax,[esi+58h] / add eax,40h，原版 52030A lea eax,[eax+2*eax] / shl eax,5 / add eax,[ebx+58h] / lea edi,[eax+40h]：
//        指针先整个算出来、再加栏位的位移；直接写方括号时是 mov edx,[ebx+58h] / lea ecx,[eax+2*eax] / shl ecx,5 / lea edi,[ecx+edx+40h]。
//        写成具名的指针时，编出来和测试版、原版都一样
//
// ---- ZenGarden::StinkyAnimRateUpdate ----
// 测试版 PDB 里是成员函数（符号 ?StinkyAnimRateUpdate@ZenGarden@@QAEXPAVGridItem@@@Z）。
//        1051 520470：this 在 edi，theStinky 由 eax 传入、放进 ebx。
//        小型 LTCG 实验：IsStinkyHighOnChocolate 先存 aNow 时，成员函数就是这个配置
//
// ---- ZenGarden::MouseDownZenGarden ----
// 原为三处都写 mBoard->mChallenge。测试版 51CD71 与原版 5218A7 存 3000 时直接用前面读出的指针（mov [eax+58h],0BB8h），
//        测试版行号表第 2447 行只有读指针的两条指令：一个区域变量（名字是推测的）。三处都写 mBoard->mChallenge 时机器码不同。逻辑不变
//
//
//
// ---- ZenGarden::PlantGetMinutesSinceHappy ----
// 原为一句 ((int)_time64(NULL) - (int)…) / 60（结果相同）。测试版 519A30 的区域变量有 aNow（__int64，ebp-12），行号表
//        2579 _time64、2580 相减（连同存 aNow 高半部的那一条）、2581 除以 60：三句。相减的结果也存进 64 位元的具名变量时，
//        才有 1051 521CC3 的 and esp,-8（小型 LTCG 实验；只有一个 64 位元的具名变量时没有）
//
//
// ---- ZenGarden::CanDropPottedPlantLoot ----
// [1051] 原为 !IsZenGardenFull(true)。原版两个内联处（Challenge::PuzzlePhaseComplete 4299E9、Board::DropLootPiece 41D043）
//        都是 mov esi,[ecx+81Ch]（ecx＝本对象的 mApp〔+0〕，LawnApp+81Ch＝mZenGarden）再 call IsZenGardenFull，即 mApp->mZenGarden->…。
//        mApp->mZenGarden 就是本对象，结果相同
// 原为一句 return mApp->HasFinishedAdventure() && !IsZenGardenFull(true);。测试版 51AF10：2716 test al,al / jne，
//        不成立直接 pop esi / ret（先 return false），2720 call IsZenGardenFull / test al,al / sete al。编出来与测试版逐指令相同
//
// ---- ZenGarden::IsStinkyHighOnChocolate ----
// 原为 return _time32(NULL) - mApp->mPlayerInfo->mLastStinkyChocolateTime < 3600; 一句。测试版 519D30 的行号表：第 2769 行只有
//        _time32 的呼叫（9 字节），第 2770 行才是减法与比较＝先存进具名的区域变量。小型 LTCG 实验里，内联之后这个变量让 this 的配置优先于
//        同次数的参数（存进具名变量的三种写法都是这样，上游的写法不是）
