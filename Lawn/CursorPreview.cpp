#include "Precompile.h"  // 空行照测试版 0.9.9.1029 的行号表排：机器码与测试版相同的函数（构造函数）每一句都在测试版的行上；Draw 的机器码与测试版不同（第 100 行直接取 mPottedPlant，测试版第 101 行呼叫 GetPottedPlantByIndex），句子也不在测试版的行上。增删行不影响 1051
// 上游写在 CursorObject.cpp 里。原版有 CursorPreview.cpp：测试版 PDB 的 CursorPreview.obj（437DB0～437F00）；1051 的 438D50～438EB0 在 CursorObject（438640～438820）与 CutScene（4390E0）之间，符合档名的字母序；下面的 #include 都在测试版 CursorPreview.obj 的来源档清单里
#include "Board.h"
#include "Plant.h"
#include "ZenGarden.h"
#include "../LawnApp.h"
#include "CursorObject.h"
#include "../Resources.h"
#include "../SexyAppFramework/WidgetManager.h"
#include "../SexyAppFramework/memmgr.h"  // 测试版这个单元的来源档清单有 memmgr.h；位置是推测的（放在引入区最后）








//0x438D50
CursorPreview::CursorPreview()
{
    mX = 0;  // [1051] 原为 mGridX、mGridY、mVisible 写在 mWidth、mHeight 之前。原版 438D86～438D98 依次写 mX、mY、mWidth、mHeight、mGridX、mGridY、mVisible
    mY = 0;
    mWidth = 80;
    mHeight = 80;
    mGridX = 0;
    mGridY = 0;
    mVisible = false;
}

void CursorPreview::Update()  //0x438DA0
{
    if (mApp->mGameScene != GameScenes::SCENE_PLAYING)
    {
        mVisible = false;
        return;
    }
    if (!mApp->mWidgetManager->mMouseIn)  // [1051] 原为 && !mBoard->mCutScene->IsInShovelTutorial()；原版看的是鼠标是否在视窗内
    {
        mVisible = false;
        return;
    }

    SeedType aSeedType = mBoard->GetSeedTypeInCursor();
    int aMouseX = mApp->mWidgetManager->mLastMouseX;
    int aMouseY = mApp->mWidgetManager->mLastMouseY;
    mGridX = mBoard->PlantingPixelToGridX(aMouseX, aMouseY, aSeedType);
    mGridY = mBoard->PlantingPixelToGridY(aMouseX, aMouseY, aSeedType);
    if (mGridX >= 0 && mGridX < GRIDSIZEX && mGridY >= 0 && mGridY < MAX_GRIDSIZEY)  // [1051] 原为 <=
    {
        bool aShow = false;
        if (mBoard->IsPlantInCursor() && mBoard->CanPlantAt(mGridX, mGridY, aSeedType) == PlantingReason::PLANTING_OK)
        {
            aShow = true;
        }
        else if (mBoard->mCursorObject->mCursorType == CursorType::CURSOR_TYPE_WHEEELBARROW)
        {
            if (mApp->mZenGarden->GetPottedPlantInWheelbarrow() && mBoard->CanPlantAt(mGridX, mGridY, aSeedType) == PlantingReason::PLANTING_OK)
            {
                aShow = true;
            }
        }

        if (aShow)
        {
            mX = mBoard->GridToPixelX(mGridX, mGridY);
            mY = mBoard->GridToPixelY(mGridX, mGridY);
            mVisible = true;
            return;
        }
    }

    mVisible = false;
}



//0x438EB0
void CursorPreview::Draw(Graphics* g)
{
    SeedType aSeedType = mBoard->GetSeedTypeInCursor();
    if (aSeedType == SeedType::SEED_NONE)
        return;

    g->SetColorizeImages(true);
    g->SetColor(Color(255, 255, 255, 100));

    // [1051] 438EF8 fldz 在判断光标类型之前；画盆栽时两个参数用的就是它（438F91 fst [esp+4] / 438F95 fstp [esp]），
    //        走另一支时先丢掉（438FAA fstp st(0)）。
    //        测试版 PDB 是三个各自宣告的 aOffsetY（两支与回圈里），没有 aOffsetX
    float aOffsetX = 0.0f;
    float aOffsetY = 0.0f;
    PottedPlant* aPottedPlant = NULL;
    if (mBoard->mCursorObject->mCursorType == CursorType::CURSOR_TYPE_WHEEELBARROW || mBoard->mCursorObject->mCursorType == CursorType::CURSOR_TYPE_PLANT_FROM_WHEEL_BARROW)
    {
        aPottedPlant = mApp->mZenGarden->GetPottedPlantInWheelbarrow();
    }
    else if (mBoard->mCursorObject->mCursorType == CursorType::CURSOR_TYPE_PLANT_FROM_GLOVE)
    {
        aPottedPlant = &mApp->mPlayerInfo->mPottedPlant[mBoard->mPlants.DataArrayGet((unsigned int)mBoard->mCursorObject->mGlovePlantID)->mPottedPlantIndex];
    }

    if (aPottedPlant)
    {
        bool aDrawPot = true;
        if (mBoard->mBackground == BackgroundType::BACKGROUND_MUSHROOM_GARDEN || mBoard->mBackground == BackgroundType::BACKGROUND_ZOMBIQUARIUM)
        {
            aDrawPot = false;
        }
        mApp->mZenGarden->DrawPottedPlant(g, aOffsetX, aOffsetY, aPottedPlant, 1.0f, aDrawPot);
    }
    else
    {
        // [1051] 上游两支只算偏移量，画的那一句写在后面共用。原版两支各自把 aOffsetY 压进参数区、各自载入 X（438FE4 sub esp,8 … 438FF5 fstp [esp+4] / 438FF9 fld [-49.0]；
        //        43900C fld [esp+14h] / 439010 fstp [esp+4] / 439014 fldz），到 439016 才合流——是两句调用被合并了尾巴；
        //        没走 IZombie 那一支的 X 是重新载入的常数 0（439014 fldz），不是从栈里读回来
        if (mApp->IsIZombieLevel())
        {
            // [1051] 上游另用一个 aHeight；原版三步都在同一个栈位上（438FC4 fstp [esp+14h] / 438FD6 fsub [30.0] / 438FE7 fsub [78.0]）
            aOffsetY = PlantDrawHeightOffset(mBoard, NULL, aSeedType, mGridX, mGridY);
            if (aSeedType == SeedType::SEED_ZOMBIE_GARGANTUAR)
            {
                aOffsetY -= 30.0f;
            }

            aOffsetY -= 78.0f;
            aOffsetX = -49.0f;
            Plant::DrawSeedType(g, mBoard->mCursorObject->mType, mBoard->mCursorObject->mImitaterType, DrawVariation::VARIATION_NORMAL, aOffsetX, aOffsetY);
        }
        else
        {
            aOffsetY = PlantDrawHeightOffset(mBoard, NULL, aSeedType, mGridX, mGridY);
            Plant::DrawSeedType(g, mBoard->mCursorObject->mType, mBoard->mCursorObject->mImitaterType, DrawVariation::VARIATION_NORMAL, aOffsetX, aOffsetY);
        }
    }

    if (mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_COLUMN)
    {
        for (int y = 0; y < MAX_GRIDSIZEY; y++)
        {
            if (y != mGridY && mBoard->CanPlantAt(mGridX, y, aSeedType) == PlantingReason::PLANTING_OK)
            {
                // [1051] 原为 85.0f * (y - mGridY) + PlantDrawHeightOffset(…) 一个运算式。原版先把高度偏移存进 float（439070 fstp [esp+1Ch]），
                //        再 43908A fild / 439091 fmul [85.0] / 439097 fadd [esp+1Ch] / 43909B fstp [esp+1Ch]
                float aColumnOffsetY = PlantDrawHeightOffset(mBoard, NULL, aSeedType, mGridX, y);
                aColumnOffsetY += 85.0f * (y - mGridY);
                Plant::DrawSeedType(g, mBoard->mCursorObject->mType, mBoard->mCursorObject->mImitaterType, DrawVariation::VARIATION_NORMAL, 0.0f, aColumnOffsetY);
            }
        }
    }

    g->SetColorizeImages(false);
}
