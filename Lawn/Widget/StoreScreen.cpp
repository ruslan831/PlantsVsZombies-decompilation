#include "Precompile.h"  //  这个档里机器码与测试版 0.9.9.1029 相同的函数，大多照测试版行号表的行号排过（KeyChar 没有；~StoreScreen、IsPottedPlant、AddedToManager～ButtonPress 整体差 3～9 行）：成段的空行、并到行尾的说明、档尾的附录都是为此。增删行数只影响测试版模式的比对，不影响 1051。
#include <time.h>
#include "../Coin.h"
#include "../Board.h"
#include "../Plant.h"
#include "LawnDialog.h"
#include "GameButton.h"
#include "StoreScreen.h"
#include "../ZenGarden.h"
#include "../SeedPacket.h"
#include "../../LawnApp.h"
#include "../../Resources.h"
#include "../System/Music.h"
#include "SeedChooserScreen.h"
#include "../../GameConstants.h"
#include "../System/PopDRMComm.h"
#include "../../Sexy.TodLib/TodFoley.h"
#include "../../Sexy.TodLib/TodCommon.h"
#include "../../Sexy.TodLib/Reanimator.h"
#include "../../Sexy.TodLib/TodStringFile.h"
#include "../../SexyAppFramework/ImageFont.h"
#include "../../SexyAppFramework/WidgetManager.h"

// static StoreItem gStoreItemSpots[NUM_STORE_PAGES][MAX_PAGE_SPOTS] =  // 上游的商品对照表，这里没有用：GetStoreItemType 照原版逐个判断（见该函数）。1051 与测试版的 exe 里都没有这样的表，测试版的 map／PDB 也没有这个名字
// {
//     { STORE_ITEM_PACKET_UPGRADE,    STORE_ITEM_POOL_CLEANER,        STORE_ITEM_RAKE,                STORE_ITEM_ROOF_CLEANER,
//       STORE_ITEM_PLANT_GATLINGPEA,  STORE_ITEM_PLANT_TWINSUNFLOWER, STORE_ITEM_PLANT_GLOOMSHROOM,   STORE_ITEM_PLANT_CATTAIL },
//     { STORE_ITEM_PLANT_SPIKEROCK,   STORE_ITEM_PLANT_GOLD_MAGNET,   STORE_ITEM_PLANT_WINTERMELON,   STORE_ITEM_PLANT_COBCANNON, STORE_ITEM_PLANT_IMITATER,    STORE_ITEM_FIRSTAID,            STORE_ITEM_INVALID,             STORE_ITEM_INVALID }, { STORE_ITEM_POTTED_MARIGOLD_1, STORE_ITEM_POTTED_MARIGOLD_2,   STORE_ITEM_POTTED_MARIGOLD_3,   STORE_ITEM_GOLD_WATERINGCAN, STORE_ITEM_FERTILIZER,        STORE_ITEM_BUG_SPRAY,           STORE_ITEM_PHONOGRAPH,          STORE_ITEM_GARDENING_GLOVE }, { STORE_ITEM_MUSHROOM_GARDEN,   STORE_ITEM_AQUARIUM_GARDEN,     STORE_ITEM_WHEEL_BARROW,        STORE_ITEM_STINKY_THE_SNAIL, STORE_ITEM_TREE_OF_WISDOM,    STORE_ITEM_TREE_FOOD,           STORE_ITEM_INVALID,             STORE_ITEM_INVALID } };

class StoreScreenOverlay : public Widget  // 说明见档尾（StoreScreenOverlay）
{
public:
    StoreScreen*                mParent;

public:
    StoreScreenOverlay(StoreScreen* theParent)
    {
        mParent = theParent;
        mMouseVisible = false;
        mHasAlpha = true;
    }
    virtual void Draw(Graphics* g) { mParent->DrawOverlay(g); }
};

//0x489DA0
StoreScreen::StoreScreen(LawnApp* theApp) : Dialog(NULL, NULL, DIALOG_STORE, true, _S("Store"), _S(""), _S(""), BUTTONS_NONE)
{
	mApp = theApp;
    mClip = false;
    mStoreTime = 0;
    mBubbleCountDown = 0;
    mBubbleClickToContinue = false;
    mAmbientSpeechCountDown = 200;
    mPreviousAmbientSpeechIndex = -1;
    mPage = STORE_PAGE_SLOT_UPGRADES;
    mMouseOverItem = STORE_ITEM_INVALID;
    mHatchTimer = 0;
    mShakeX = 0;
    mShakeY = 0;
    mStartDialog = -1;
    mHatchOpen = true;
    mEasyBuyingCheat = false;
    mWaitForDialog = false;
    mCoins.DataArrayInitialize(1024U, "coins");
    TodLoadResources("DelayLoad_Store");
    Resize(0, 0, BOARD_WIDTH, BOARD_HEIGHT);
    mPottedPlantSpecs.InitializePottedPlant(SEED_MARIGOLD);
    mPottedPlantSpecs.mDrawVariation = (DrawVariation)RandRangeInt(VARIATION_MARIGOLD_WHITE, VARIATION_MARIGOLD_LIGHT_GREEN);

    mBackButton = new NewLawnButton(NULL, StoreScreen::StoreScreen_Back, this);
    mBackButton->mDoFinger = true;
    // [1051] 原为 mBackButton->SetLabel(_S("[STORE_MAIN_MENU_BUTTON]"))。原版 48A070 call 5195D0（TodStringTranslate(const SexyChar*)），
    // 接着 48A07E 取 [edi+154h]（mBackButton）、add ecx,8Ch（mLabel）、call 403E20 赋值；内联 SetLabel 会是 call 519520
    mBackButton->mLabel = TodStringTranslate(_S("[STORE_MAIN_MENU_BUTTON]"));
    // [1051] 原为先存 Image* aMenuImage = Sexy::IMAGE_STORE_MAINMENUBUTTON;（上一键、下一键同样先存 aPrevImage／aNextImage）。
    //        原版 48A19A、48A32C、48A483 在 Resize 之前重读全局的图片指针（mov eax,[6A7B04] 再取 +28h／+24h），推测直接写全局变量。结果相同
    mBackButton->mButtonImage = Sexy::IMAGE_STORE_MAINMENUBUTTON;
    mBackButton->mOverImage = Sexy::IMAGE_STORE_MAINMENUBUTTONHIGHLIGHT;
    mBackButton->mDownImage = Sexy::IMAGE_STORE_MAINMENUBUTTONDOWN;
    mBackButton->SetFont(Sexy::FONT_HOUSEOFTERROR20);
    mBackButton->mColors[ButtonWidget::COLOR_LABEL] = Color(98, 153, 235);
    mBackButton->mColors[ButtonWidget::COLOR_LABEL_HILITE] = Color(167, 192, 235);
    mBackButton->Resize(366, 512, Sexy::IMAGE_STORE_MAINMENUBUTTON->mWidth, Sexy::IMAGE_STORE_MAINMENUBUTTON->mHeight);
    mBackButton->mTextOffsetX = -7;
    mBackButton->mTextOffsetY = 1;
    mBackButton->mTextDownOffsetX = 2;
    mBackButton->mTextDownOffsetY = 1;

    mPrevButton = new NewLawnButton(NULL, StoreScreen::StoreScreen_Prev, this);
    mPrevButton->mDoFinger = true;
    // [1051] 原为 SetLabel(_S(""))。原版没有 TodStringTranslate，直接给 mLabel（+8Ch）赋空字串：48A24A push ebx / 48A24B add ecx,8Ch / push 65540Ch / 48A256 call 404330；
    //        下一键 48A3AD 同样。TodStringTranslate 对空字串原样返回，结果相同
    mPrevButton->mLabel = _S("");
    mPrevButton->mButtonImage = Sexy::IMAGE_STORE_PREVBUTTON;
    mPrevButton->mOverImage = Sexy::IMAGE_STORE_PREVBUTTONHIGHLIGHT;
    mPrevButton->mDownImage = Sexy::IMAGE_STORE_PREVBUTTONHIGHLIGHT;
    mPrevButton->mColors[ButtonWidget::COLOR_LABEL] = Color(255, 240, 0);
    mPrevButton->mColors[ButtonWidget::COLOR_LABEL_HILITE] = Color(200, 200, 255);
    mPrevButton->Resize(252, 402, Sexy::IMAGE_STORE_PREVBUTTON->mWidth, Sexy::IMAGE_STORE_PREVBUTTON->mHeight);

    mNextButton = new NewLawnButton(NULL, StoreScreen::StoreScreen_Next, this);
    mNextButton->mDoFinger = true;
    mNextButton->mLabel = _S("");
    mNextButton->mButtonImage = Sexy::IMAGE_STORE_NEXTBUTTON;
    mNextButton->mOverImage = Sexy::IMAGE_STORE_NEXTBUTTONHIGHLIGHT;
    mNextButton->mDownImage = Sexy::IMAGE_STORE_NEXTBUTTONHIGHLIGHT;
    mNextButton->mColors[ButtonWidget::COLOR_LABEL] = Color(255, 240, 0);
    mNextButton->mColors[ButtonWidget::COLOR_LABEL_HILITE] = Color(200, 200, 255);
    mNextButton->Resize(596, 402, Sexy::IMAGE_STORE_NEXTBUTTON->mWidth, Sexy::IMAGE_STORE_NEXTBUTTON->mHeight);

    mOverlayWidget = new StoreScreenOverlay(this);
    mOverlayWidget->Resize(0, 0, BOARD_WIDTH, BOARD_HEIGHT);

    if (!IsPageShown(STORE_PAGE_PLANT_UPGRADES))
    {
        mPrevButton->mDisabledImage = Sexy::IMAGE_STORE_PREVBUTTONDISABLED;
        mPrevButton->SetDisabled(true);
        mNextButton->mDisabledImage = Sexy::IMAGE_STORE_NEXTBUTTONDISABLED;
        mNextButton->SetDisabled(true);
    }
    mDrawnOnce = false;
    mGoToTreeNow = false;
    mPurchasedFullVersion = false;
    mTrialLockedWhenStoreOpened = mApp->IsTrialStageLocked();
}
StoreScreen::~StoreScreen()  //0x48A610、0x48A630
{
    mCoins.DataArrayDispose();
    if (mBackButton) delete mBackButton;
    if (mPrevButton) delete mPrevButton;
    if (mNextButton) delete mNextButton;
    if (mOverlayWidget) delete mOverlayWidget;
}

void StoreScreen::GetStorePosition(int theSpotIndex, int& thePosX, int& thePosY)
{
    if (theSpotIndex <= 3)
    {
        thePosX = STORESCREEN_ITEMOFFSET_1_X + STORESCREEN_ITEMSIZE * theSpotIndex;
        thePosY = STORESCREEN_ITEMOFFSET_1_Y;
    }
    else
    {
        thePosX = STORESCREEN_ITEMOFFSET_2_X + STORESCREEN_ITEMSIZE * (theSpotIndex - 4);
        thePosY = STORESCREEN_ITEMOFFSET_2_Y;
    }
}



























































































//0x48A760
StoreItem StoreScreen::GetStoreItemType(int theSpotIndex)
{
    // [1051] 上游查 gStoreItemSpots 表（注解说“这个函数原版是穷举判断的，这里优化一下”）。原版 48A760～48A8C7 是逐个判断：
    // 每一页各自比较 theSpotIndex、各自 return 常数；每页最后一格是 sete／sbb 的二选一（不是这一格就是 STORE_ITEM_INVALID）；
    // 第 0 页第 6 格 48A7B4 call IsTrialStageLocked / neg / sbb / and 1Ch / add 2；四页都不是时 48A882 jne 48A8C7 直接 ret（eax 仍是 theSpotIndex）
    if (mPage == STORE_PAGE_SLOT_UPGRADES)
    {
        if (theSpotIndex == 0) return STORE_ITEM_PACKET_UPGRADE;
        if (theSpotIndex == 1) return STORE_ITEM_POOL_CLEANER;
        if (theSpotIndex == 2) return STORE_ITEM_RAKE;
        if (theSpotIndex == 3) return STORE_ITEM_ROOF_CLEANER;
        if (theSpotIndex == 4) return STORE_ITEM_PLANT_GATLINGPEA;
        if (theSpotIndex == 5) return STORE_ITEM_PLANT_TWINSUNFLOWER;
        if (theSpotIndex == 6) return mApp->IsTrialStageLocked() ? STORE_ITEM_PVZ : STORE_ITEM_PLANT_GLOOMSHROOM;
        if (theSpotIndex == 7) return STORE_ITEM_PLANT_CATTAIL;
        return STORE_ITEM_INVALID;
    }
    if (mPage == STORE_PAGE_PLANT_UPGRADES)
    {
        if (theSpotIndex == 0) return STORE_ITEM_PLANT_SPIKEROCK;
        if (theSpotIndex == 1) return STORE_ITEM_PLANT_GOLD_MAGNET;
        if (theSpotIndex == 2) return STORE_ITEM_PLANT_WINTERMELON;
        if (theSpotIndex == 3) return STORE_ITEM_PLANT_COBCANNON;
        if (theSpotIndex == 4) return STORE_ITEM_PLANT_IMITATER;
        if (theSpotIndex == 5) return STORE_ITEM_FIRSTAID;
        return STORE_ITEM_INVALID;
    }
    if (mPage == STORE_PAGE_ZEN1)
    {
        if (theSpotIndex == 0) return STORE_ITEM_POTTED_MARIGOLD_1;
        if (theSpotIndex == 1) return STORE_ITEM_POTTED_MARIGOLD_2;
        if (theSpotIndex == 2) return STORE_ITEM_POTTED_MARIGOLD_3;
        if (theSpotIndex == 3) return STORE_ITEM_GOLD_WATERINGCAN;
        if (theSpotIndex == 4) return STORE_ITEM_FERTILIZER;
        if (theSpotIndex == 5) return STORE_ITEM_BUG_SPRAY;
        if (theSpotIndex == 6) return STORE_ITEM_PHONOGRAPH;
        if (theSpotIndex == 7) return STORE_ITEM_GARDENING_GLOVE;
        return STORE_ITEM_INVALID;
    }
    if (mPage == STORE_PAGE_ZEN2)
    {
        if (theSpotIndex == 0) return STORE_ITEM_MUSHROOM_GARDEN;
        if (theSpotIndex == 1) return STORE_ITEM_AQUARIUM_GARDEN;
        if (theSpotIndex == 2) return STORE_ITEM_WHEEL_BARROW;
        if (theSpotIndex == 3) return STORE_ITEM_STINKY_THE_SNAIL;
        if (theSpotIndex == 4) return STORE_ITEM_TREE_OF_WISDOM;
        if (theSpotIndex == 5) return STORE_ITEM_TREE_FOOD;
        return STORE_ITEM_INVALID;
    }
    // [1051] 原版这里没有 return（不是四页之一时回传的是 eax 里的 theSpotIndex）；写成 return (StoreItem)theSpotIndex 是推测，结果和原版相同
    TOD_ASSERT();  // 测试版 GetStoreItemType 485E22 在四页都不是时有空条件的断言（第 290 行）
    return (StoreItem)theSpotIndex;
}
bool StoreScreen::IsFullVersionOnly(StoreItem theStoreItem)  //0x48A8D0
{
    if (!mApp->IsTrialStageLocked())
        return false;

    if (theStoreItem == STORE_ITEM_PACKET_UPGRADE && mApp->mPlayerInfo->mPurchases[STORE_ITEM_PACKET_UPGRADE] >= 2)
        return true;
    
    if (theStoreItem == STORE_ITEM_PLANT_TWINSUNFLOWER)
        return true;
    return false;
}
__forceinline bool StoreScreen::IsPottedPlant(StoreItem theStoreItem)  // 1051 没有独立的函数体，呼叫处都内联；测试版有函数体（485E40，PDB 没有标成 inline）和三处 call（485F4F、4880E6、489008）。不写 __forceinline 时照样都内联、机器码相同（对照建置），所以只是推测
{
    if (theStoreItem == STORE_ITEM_POTTED_MARIGOLD_1 || theStoreItem == STORE_ITEM_POTTED_MARIGOLD_2 || theStoreItem == STORE_ITEM_POTTED_MARIGOLD_3)
    {
        return true;
    }


    return false;

}

bool StoreScreen::IsComingSoon(StoreItem theStoreItem)  //0x48A940
{
    if (IsFullVersionOnly(theStoreItem))
        return true;
    else if (theStoreItem == STORE_ITEM_WHEEL_BARROW)
    {
        if (!mApp->mPlayerInfo->mPurchases[STORE_ITEM_MUSHROOM_GARDEN] && !mApp->mPlayerInfo->mPurchases[STORE_ITEM_AQUARIUM_GARDEN])
            return true;
        return false;
    }
    // [1051] 原为 else if (IsPottedPlant(…)) return !HasFinishedAdventure();。原版 48A997 jle 共用的 mov al,1，
    //        已通关时落到下一个判断（48A999 cmp esi,1Ch），所以两个条件写在同一个 else if 里。盆栽不是树肥，结果相同
    else if (IsPottedPlant(theStoreItem) && !mApp->HasFinishedAdventure())
        return true;
    else if (theStoreItem == STORE_ITEM_TREE_FOOD)
    {
        // [1051] 原为 return !… || mPurchases[STORE_ITEM_TREE_FOOD] < PURCHASE_COUNT_OFFSET; 一句。原版 48A9B1 je 共用的 mov al,1（48A970），
        //        48A9B3 cmp [eax+230h],3E8h / 48A9BE setl al / ret（if (比较) return true; 落到 return false 是 setl al）。结果相同
        if (!mApp->mPlayerInfo->mPurchases[STORE_ITEM_TREE_OF_WISDOM])
            return true;
        if (mApp->mPlayerInfo->mPurchases[STORE_ITEM_TREE_FOOD] < PURCHASE_COUNT_OFFSET)
            return true;
        return false;
    }
    return false;
}



























//0x48A9D0
bool StoreScreen::IsItemSoldOut(StoreItem theStoreItem)
{
    // [1051] 原为开头先存 PlayerInfo* aPlayer、盆栽那一支 IsZenGardenFull(true) || … == GetCurrentDaysSince2000()。原版每一支都由 [ebx+150h] 重读
    // mApp->mPlayerInfo（48A9DD、48AA0B、48AA2F、48AA7A、48AA93、48AAAB）；48AA57 先 call GetCurrentDaysSince2000（mov ebp,eax），
    // 48AA6C 才 call IsZenGardenFull，48AA86 比较 ebp
    if (theStoreItem == STORE_ITEM_INVALID)
        return false;
    else if (theStoreItem == STORE_ITEM_PACKET_UPGRADE)
    {
        if (mApp->mPlayerInfo->mPurchases[STORE_ITEM_PACKET_UPGRADE] >= PACKET_UPGRADE_10_MAX)
            return true;
        return false;
    }
    else if (theStoreItem == STORE_ITEM_FERTILIZER || theStoreItem == STORE_ITEM_BUG_SPRAY)
    {
        if (mApp->mPlayerInfo->mPurchases[theStoreItem] - PURCHASE_COUNT_OFFSET > 15)
            return true;
        return false;
    }
    else if (theStoreItem == STORE_ITEM_TREE_FOOD)
    {
        if (mApp->mPlayerInfo->mPurchases[STORE_ITEM_TREE_FOOD] - PURCHASE_COUNT_OFFSET >= 10)
            return true;
        return false;
    }
    else if (theStoreItem == STORE_ITEM_BONUS_LAWN_MOWER)
    {
        if (mApp->mPlayerInfo->mPurchases[STORE_ITEM_BONUS_LAWN_MOWER] >= 2)
            return true;
        return false;
    }
    else if (IsPottedPlant(theStoreItem))
    {
        int aCurrentDay = GetCurrentDaysSince2000();
        if (mApp->mZenGarden->IsZenGardenFull(true))
            return true;
        if (mApp->mPlayerInfo->mPurchases[theStoreItem] == aCurrentDay)
            return true;
        return false;
    }
    else
    {
        TOD_ASSERT(theStoreItem >= 0 && theStoreItem < MAX_PURCHASES);  // 测试版 IsItemSoldOut 485FD0 第 413 行（最后一支：cmp esi,4Fh / ja 断言）
        return mApp->mPlayerInfo->mPurchases[theStoreItem];
    }
}







//0x48AAD0
bool StoreScreen::IsItemUnavailable(StoreItem theStoreItem)
{
    if (mEasyBuyingCheat)
        return false;

    /*
    if (mApp->HasFinishedAdventure())
        return true;

    bool aTrialStageLocked = mApp->IsTrialStageLocked();
    int aCurrentLevel = mApp->mPlayerInfo->mLevel;
    if (theStoreItem == STORE_ITEM_ROOF_CLEANER)
    {
        if (aTrialStageLocked || aCurrentLevel < 42)
            return true;
        return false;
    }
    else if (theStoreItem == STORE_ITEM_PLANT_GLOOMSHROOM || theStoreItem == STORE_ITEM_PLANT_CATTAIL)
    {
        if (aTrialStageLocked || aCurrentLevel < 35)
            return true;
        return false;
    }
    else if (theStoreItem == STORE_ITEM_PLANT_SPIKEROCK || theStoreItem == STORE_ITEM_PLANT_GOLD_MAGNET)
    {
        if (aCurrentLevel < 41)
            return true;
        return false;
    }

    if (
        theStoreItem != STORE_ITEM_PLANT_WINTERMELON && 
        theStoreItem != STORE_ITEM_PLANT_COBCANNON &&
        theStoreItem != STORE_ITEM_PLANT_IMITATER && 
        theStoreItem != STORE_ITEM_FIRSTAID)
        return true;
    return false;
    */

    // [1051] 原为每一支一句 return（return mApp->IsTrialStageLocked() || (…);），各支同样是分开的 if。
    //        原版每一支各自 mov al,1 / ret（48AB40、48AB84、48ABC4、48ABEB、48AC14），条件不成立都跳到函数最后共用的出口（48AC42，xor al,al），
    //        也就是各支没有自己的 return false，落到最后的 return false。结果相同
    if (theStoreItem == STORE_ITEM_ROOF_CLEANER)
    {
        if (mApp->IsTrialStageLocked())
            return true;
        if (!mApp->HasFinishedAdventure() && mApp->mPlayerInfo->GetLevel() < 42)
            return true;
    }
    // [1051] 原版每一支的 HasFinishedAdventure 都内联（48AB6C、48ABAC、48ABDD、48AC04、48AC3C）；测试版各支的判断相隔 8 行（456、464、472、480、488），一支 7 行之外多一行，应是空行后各自独立的 if；
    //        各支判断的是参数 theStoreItem 的不同值，至多一支成立，结果相同。
    //        上游前三支的 IsTrialStageLocked() 与后半以 || 合写；原版这三处成立时都跳到 48AC12 共用的 mov al,1（48AAF4、48AB56、48AB9A，
    //        与最后一支 48AC3A 相同），分成两句 if … return true。短路次序不变，结果相同
    if (theStoreItem == STORE_ITEM_PLANT_GLOOMSHROOM)
    {
        if (mApp->IsTrialStageLocked())
            return true;
        if (!mApp->HasFinishedAdventure() && mApp->mPlayerInfo->GetLevel() < 35)
            return true;
    }
    if (theStoreItem == STORE_ITEM_PLANT_CATTAIL)
    {
        if (mApp->IsTrialStageLocked())
            return true;
        if (!mApp->HasFinishedAdventure() && mApp->mPlayerInfo->GetLevel() < 35)
            return true;
    }
    if (theStoreItem == STORE_ITEM_PLANT_SPIKEROCK)
    {
        if (!mApp->HasFinishedAdventure() && mApp->mPlayerInfo->GetLevel() < 41)
            return true;
    }
    if (theStoreItem == STORE_ITEM_PLANT_GOLD_MAGNET)
    {
        if (!mApp->HasFinishedAdventure() && mApp->mPlayerInfo->GetLevel() < 41)
            return true;
    }
    if (theStoreItem == STORE_ITEM_PLANT_WINTERMELON || theStoreItem == STORE_ITEM_PLANT_COBCANNON ||
        theStoreItem == STORE_ITEM_PLANT_IMITATER || theStoreItem == STORE_ITEM_FIRSTAID)
    {
        if (!mApp->HasFinishedAdventure())
            return true;
    }
    return false;
}
void StoreScreen::DrawItemIcon(Graphics* g, int theItemPosition, StoreItem theItemType, bool theIsForHighlight)  //0x48AC50
{
    if (theIsForHighlight)
    {
        g->SetDrawMode(Graphics::DRAWMODE_ADDITIVE);
        g->SetColor(Color(255, 255, 255, 96));
        g->SetColorizeImages(true);
    }

    int aPosX, aPosY;
    GetStorePosition(theItemPosition, aPosX, aPosY);
    if (theItemType == STORE_ITEM_PACKET_UPGRADE)
    {
        if (theIsForHighlight)  // [1051] 原为无条件设色；原版只在画高亮时才设
        {
            g->SetColor(Color(255, 255, 255, 32));
        }
        g->DrawImage(Sexy::IMAGE_STORE_PACKETUPGRADE, aPosX - 7, aPosY + 7);
        if (theIsForHighlight)
        {
            g->SetDrawMode(Graphics::DRAWMODE_NORMAL);
            g->SetColorizeImages(false);
        }

        // [1051] 原为把槽数直接写在引数里。原版 48AD2B～48AD3B 先读进 ebx（48AD4C add ebx,7），之后才 48AD64 建构字符串暂时物件：先存局部变量
        int aNumSlots = mApp->mPlayerInfo->mPurchases[STORE_ITEM_PACKET_UPGRADE] + 7;
        SexyString aSlotText = TodReplaceNumberString(_S("[STORE_UPGRADE_SLOTS]"), _S("{SLOTS}"), aNumSlots);
        Rect aRect(aPosX, aPosY + 6, 55, 70);
        TodDrawStringWrapped(g, aSlotText, aRect, Sexy::FONT_HOUSEOFTERROR16, Color::White, DS_ALIGN_CENTER_VERTICAL_MIDDLE);
    }
    else if (theItemType == STORE_ITEM_BONUS_LAWN_MOWER)
    {
        // [1051] 原版类型 9 什么都不画（上游的写法会落到下面的 DrawSeedPacket；GetStoreItemType 不会回传 9）
        // [1051] 原版 48AE0D cmp ebx,9 / je 48B14C 排在 PACKET_UPGRADE 之后、POOL_CLEANER（48AE16）之前；类型互不相同，放在哪里结果都相同
    }
    else if (theItemType == STORE_ITEM_POOL_CLEANER)
    {
        g->DrawImage(Sexy::IMAGE_ICON_POOLCLEANER, aPosX + 1, aPosY + 7);
    }
    else if (theItemType == STORE_ITEM_RAKE)
    {
        g->DrawImage(Sexy::IMAGE_ICON_RAKE, aPosX - 5, aPosY + 10);
    }
    else if (theItemType == STORE_ITEM_ROOF_CLEANER)
    {
        g->DrawImage(Sexy::IMAGE_ICON_ROOFCLEANER, aPosX, aPosY + 28);
    }
    else if (theItemType == STORE_ITEM_PLANT_IMITATER)
    {
        g->DrawImage(Sexy::IMAGE_IMITATERSEED, aPosX, aPosY);
    }
    else if (theItemType == STORE_ITEM_MUSHROOM_GARDEN)
    {
        g->DrawImage(Sexy::IMAGE_STORE_MUSHROOMGARDENICON, aPosX - 8, aPosY + 2);
    }
    else if (theItemType == STORE_ITEM_AQUARIUM_GARDEN)
    {
        g->DrawImage(Sexy::IMAGE_STORE_AQUARIUMGARDENICON, aPosX - 8, aPosY + 2);
    }
    else if (theItemType == STORE_ITEM_TREE_OF_WISDOM)
    {
        g->DrawImage(Sexy::IMAGE_STORE_TREEOFWISDOMICON, aPosX - 8, aPosY + 2);
    }
    else if (theItemType == STORE_ITEM_FIRSTAID)
    {
        g->DrawImage(Sexy::IMAGE_STORE_FIRSTAIDWALLNUTICON, aPosX - 1, aPosY + 13);
    }
    else if (theItemType == STORE_ITEM_PVZ)
    {
        g->DrawImage(Sexy::IMAGE_STORE_PVZICON, aPosX, aPosY - 9);
    }
    else if (theItemType == STORE_ITEM_TREE_FOOD)
    {
        g->DrawImage(Sexy::IMAGE_TREEFOOD, aPosX - 11, aPosY - 2);  // [1051] 原为 aPosX - 8
    }
    else if (theItemType == STORE_ITEM_STINKY_THE_SNAIL)
    {
        g->DrawImage(Sexy::IMAGE_REANIM_STINKY_TURN3, aPosX - 24, aPosY + 14);
    }
    else if (theItemType == STORE_ITEM_GOLD_WATERINGCAN)
    {
        g->DrawImage(Sexy::IMAGE_WATERINGCANGOLD, aPosX - 14, aPosY - 4);
    }
    else if (theItemType == STORE_ITEM_FERTILIZER)
    {
        g->DrawImage(Sexy::IMAGE_FERTILIZER, aPosX - 11, aPosY - 2);
        TodDrawString(g, _S("x5"), aPosX + 54, aPosY + 62, Sexy::FONT_HOUSEOFTERROR16, Color::White, DS_ALIGN_RIGHT);  // [1051] 原为 aPosX + 56
    }
    else if (theItemType == STORE_ITEM_PHONOGRAPH)
    {
        g->DrawImage(Sexy::IMAGE_PHONOGRAPH, aPosX - 12, aPosY + 3);
    }
    else if (theItemType == STORE_ITEM_BUG_SPRAY)
    {
        g->DrawImage(Sexy::IMAGE_BUG_SPRAY, aPosX - 12, aPosY + 3);
        TodDrawString(g, _S("x5"), aPosX + 54, aPosY + 62, Sexy::FONT_HOUSEOFTERROR16, Color::White, DS_ALIGN_RIGHT);  // [1051] 原为 aPosX + 56
    }
    else if (theItemType == STORE_ITEM_GARDENING_GLOVE)
    {
        g->DrawImage(Sexy::IMAGE_ZEN_GARDENGLOVE, aPosX - 12, aPosY + 3);
    }
    else if (theItemType == STORE_ITEM_WHEEL_BARROW)
    {
        g->DrawImage(Sexy::IMAGE_ZEN_WHEELBARROW, aPosX - 12, aPosY + 3);
    }
    else if (IsPottedPlant(theItemType))
    {
        mApp->mZenGarden->DrawPottedPlantIcon(g, aPosX, aPosY, &mPottedPlantSpecs);
    }
    else
    {
        DrawSeedPacket(g, aPosX, aPosY, (SeedType)(theItemType + 40), SEED_NONE, 0, 255, false, false);
    }

    // [1051] 原为先 SetDrawMode 再 SetColorizeImages。原版 48B14C～48B157 先 call 586D10（SetColorizeImages）再 call 586CF0（SetDrawMode）
    g->SetColorizeImages(false);
    g->SetDrawMode(Graphics::DRAWMODE_NORMAL);
}














//0x48B170
void StoreScreen::DrawItem(Graphics* g, int theItemPosition, StoreItem theItemType)
{
    if (IsItemUnavailable(theItemType))
        return;

    DrawItemIcon(g, theItemPosition, theItemType, false);

    int aPosX, aPosY;
    GetStorePosition(theItemPosition, aPosX, aPosY);
    if (theItemType != STORE_ITEM_PVZ)
    {
        g->DrawImage(Sexy::IMAGE_STORE_PRICETAG, aPosX - 3, aPosY + 70);
        SexyString aCostString = mApp->GetMoneyString(GetItemCost(theItemType));
        // [1051] 颜色原为 Color::Black。原版 48B226 push 0 / xor edx,edx / xor ecx,ecx / call 5643D0（Color(int,int,int) 建构暂存物件），没有读 Color::Black；值相同
        TodDrawString(g, aCostString, aPosX + 23, aPosY + 85, Sexy::FONT_BRIANNETOD12, Color(0, 0, 0), DS_ALIGN_CENTER);
    }
    if (IsComingSoon(theItemType))
    {
        Rect aRect(aPosX, aPosY, 60, 70);
        if (theItemType == STORE_ITEM_PLANT_TWINSUNFLOWER || theItemType == STORE_ITEM_PACKET_UPGRADE)
        {
            aRect.mX -= 4;
        }
        TodDrawStringWrapped(g, _S("[COMING_SOON]"), aRect, Sexy::FONT_HOUSEOFTERROR16, Color(255, 0, 0), DS_ALIGN_CENTER_VERTICAL_MIDDLE);
    }
    else if (IsItemSoldOut(theItemType))
    {
        Rect aRect(aPosX, aPosY, 50, 70);
        TodDrawStringWrapped(g, _S("[SOLD_OUT]"), aRect, Sexy::FONT_HOUSEOFTERROR16, Color(255, 0, 0), DS_ALIGN_CENTER_VERTICAL_MIDDLE);
    }
    else if (mMouseOverItem == theItemType)
    {
        if (theItemType >= 0 && theItemType <= 8)
        {
            g->DrawImage(Sexy::IMAGE_SEEDPACKETFLASH, aPosX, aPosY);
        }
        else
        {
            DrawItemIcon(g, theItemPosition, theItemType, true);
        }
    }
}
void StoreScreen::Draw(Graphics* g)  //0x48B4C0
{
    g->SetLinearBlend(true);
    mDrawnOnce = true;

    int aStoreSignPosY = TodAnimateCurve(50, 110, mStoreTime, -150, 0, CURVE_EASE_IN_OUT);
    if (mApp->IsNight())
    {
        g->DrawImage(Sexy::IMAGE_STORE_BACKGROUNDNIGHT, 0, 0);
    }
    else
    {
        g->DrawImage(Sexy::IMAGE_STORE_BACKGROUND, 0, 0);
    }

    if (!mHatchTimer && mHatchOpen)
    {
        g->DrawImage(Sexy::IMAGE_STORE_CAR, mShakeX + 196, mShakeY + 138);
        g->DrawImage(Sexy::IMAGE_STORE_HATCHBACKOPEN, mShakeX + 299, mShakeY);
        if (mApp->IsNight())
        {
            g->DrawImage(Sexy::IMAGE_STORE_CAR_NIGHT, mShakeX + 668, mShakeY + 193);  // [1051] 原为 688
        }
    }
    else
    {
        g->DrawImage(Sexy::IMAGE_STORE_CARCLOSED, mShakeX + 196, mShakeY + 138);
        if (mApp->IsNight())
        {
            g->DrawImage(Sexy::IMAGE_STORE_CAR_NIGHT, mShakeX + 668, mShakeY + 193);  // [1051] 原为 688
            g->DrawImage(Sexy::IMAGE_STORE_CARCLOSED_NIGHT, mShakeX + 337, mShakeY + 187);
        }
    }
    g->DrawImage(Sexy::IMAGE_STORE_SIGN, 285, aStoreSignPosY);

    Graphics gCrazyDave = Graphics(*g);
    gCrazyDave.mTransX -= 42.0f;
    gCrazyDave.mTransY += 68.0f;
    mApp->DrawCrazyDave(&gCrazyDave);

    if (!mHatchTimer && mHatchOpen)
    {
        for (int i = 0; i < MAX_PAGE_SPOTS; i++)
        {
            StoreItem aStoreItem = GetStoreItemType(i);
            if (aStoreItem != STORE_ITEM_INVALID)
            {
                DrawItem(g, i, aStoreItem);
            }
        }
    }

    g->DrawImage(Sexy::IMAGE_COINBANK, STORESCREEN_COINBANK_X, STORESCREEN_COINBANK_Y);
    g->SetColor(Color(180, 255, 90));
    g->SetFont(Sexy::FONT_CONTINUUMBOLD14);
    SexyString aCoinLabel = mApp->GetMoneyString(mApp->mPlayerInfo->mCoins);
    // [1051] 原为 STORESCREEN_COINBANK_X + 111，直接写在引数里。原版 48B7C5 mov ecx,2FEh（766 = 650 + 116），
    //        而且 StringWidth 的 call 在 push 247h（y）之前：x 先算进区域变数
    int aCoinLabelX = STORESCREEN_COINBANK_X + 116 - Sexy::FONT_CONTINUUMBOLD14->StringWidth(aCoinLabel);
    g->DrawString(aCoinLabel, aCoinLabelX, STORESCREEN_COINBANK_Y + 24);

    if (!mPrevButton->mDisabled)
    {
        int aNumPages = 0;
        for (StorePage aPage = STORE_PAGE_SLOT_UPGRADES; aPage < NUM_STORE_PAGES; aPage = (StorePage)(aPage + 1))
        {
            if (IsPageShown(aPage))
            {
                aNumPages++;
            }
        }

        // [1051] 原为一句嵌套的 TodReplaceNumberString。原版 48B813～48B820 先预设建构 aPageString（例外状态 2），
        //        48B88F、48B904 两次 call 403E20（assign）把结果写回：两句各自赋值
        SexyString aPageString;
        aPageString = TodReplaceNumberString(_S("[STORE_PAGE]"), _S("{PAGE}"), mPage + 1);  // [1051] 原为 mPage
        aPageString = TodReplaceNumberString(aPageString, _S("{NUM_PAGES}"), aNumPages);
        TodDrawString(g, aPageString, STORESCREEN_PAGESTRING_X, STORESCREEN_PAGESTRING_Y, Sexy::FONT_BRIANNETOD12, Color(128, 128, 128), DS_ALIGN_CENTER);  // [1051] 颜色原为 Color(80, 80, 80)  [1051] Y 原为 STORESCREEN_COINBANK_Y
    }
}












//0x48BA30
void StoreScreen::DrawOverlay(Graphics* g)
{
    for (Coin* aCoin = NULL; mCoins.IterateNext(aCoin); )
    {
        if (!aCoin->mDead)
        {
            aCoin->Draw(g);
        }
    }
}

void StoreScreen::SetBubbleText(int theCrazyDaveMessage, int theTime, bool theClickToContinue)  //0x48BAA0
{
    mApp->CrazyDaveTalkIndex(theCrazyDaveMessage);

    mBubbleCountDown = theTime;
    mBubbleClickToContinue = theClickToContinue;
}
























//0x48BAD0
void StoreScreen::UpdateMouse()
{
    mMouseOverItem = STORE_ITEM_INVALID;
    // [1051] 原为把四项 || 直接写在 if 里。原版循环里内联 TRect::Contains 与 SetBubbleText（48BCFF call CrazyDaveTalkIndex），
    //        推测条件先存进 bool（指令相同、后面较热）。结果相同
    bool aIgnoreMouse = mStoreTime < 120 || mBubbleClickToContinue || mHatchTimer > 0 || mWaitForDialog;
    if (aIgnoreMouse) return;
    // [1051] 原为 aShowFinger 宣告在 aMouseX／aMouseY 之后。原版 48BB37 mov byte ptr [esp+13h],0 在 48BB3C 存 aMouseY 之前
    bool aShowFinger = false;
    int aMouseX = mApp->mWidgetManager->mLastMouseX - mX, aMouseY = mApp->mWidgetManager->mLastMouseY - mY;
    for (int aItemPos = 0; aItemPos < MAX_PAGE_SPOTS; aItemPos++)
    {
        StoreItem aItemType = GetStoreItemType(aItemPos);
        if (aItemType != STORE_ITEM_INVALID && !IsItemUnavailable(aItemType))
        {
            int aItemX, aItemY;
            GetStorePosition(aItemPos, aItemX, aItemY);
            if (Rect(aItemX, aItemY, 50, 87).Contains(aMouseX, aMouseY))
            {
                mMouseOverItem = aItemType;
                int aMessageIndex = -1;
                switch (aItemType)
                {
                case STORE_ITEM_PLANT_GATLINGPEA:       aMessageIndex = 2000;                           break;
                case STORE_ITEM_PLANT_TWINSUNFLOWER:    aMessageIndex = 2001;                           break;
                case STORE_ITEM_PLANT_GLOOMSHROOM:      aMessageIndex = 2002;                           break;
                case STORE_ITEM_PLANT_CATTAIL:          aMessageIndex = 2003;                           break;
                case STORE_ITEM_PLANT_WINTERMELON:      aMessageIndex = 2004;                           break;
                case STORE_ITEM_PLANT_GOLD_MAGNET:      aMessageIndex = 2005;                           break;
                case STORE_ITEM_PLANT_SPIKEROCK:        aMessageIndex = 2006;                           break;
                case STORE_ITEM_PLANT_COBCANNON:        aMessageIndex = 2007;                           break;
                case STORE_ITEM_PLANT_IMITATER:         aMessageIndex = 2008;                           break;
                case STORE_ITEM_BONUS_LAWN_MOWER:       aMessageIndex = 2009;                           break;
                case STORE_ITEM_POTTED_MARIGOLD_1:
                case STORE_ITEM_POTTED_MARIGOLD_2:
                case STORE_ITEM_POTTED_MARIGOLD_3:      aMessageIndex = 2010;                           break;
                // [1051] 原为 MUSHROOM_GARDEN 写在 GARDENING_GLOVE 之后、BUG_SPRAY 在 PHONOGRAPH 之前、PACKET_UPGRADE 在 STINKY_THE_SNAIL 之后。
                //        原版各 case 的函数体依次是 MUSHROOM_GARDEN（跳转表 48BDA8 第 18 项 → 48BC31）、GOLD_WATERINGCAN、FERTILIZER、PHONOGRAPH（48BC4F）、
                //        BUG_SPRAY（48BC59）、……、PVZ，PACKET_UPGRADE 在最后（48BCB3），照这个次序写。各项的值不变，结果相同
                case STORE_ITEM_MUSHROOM_GARDEN:        aMessageIndex = 2032;                           break;
                case STORE_ITEM_GOLD_WATERINGCAN:       aMessageIndex = 2019;                           break;
                case STORE_ITEM_FERTILIZER:             aMessageIndex = 2020;                           break;
                case STORE_ITEM_PHONOGRAPH:             aMessageIndex = 2021;                           break;
                case STORE_ITEM_BUG_SPRAY:              aMessageIndex = 2022;                           break;
                case STORE_ITEM_GARDENING_GLOVE:        aMessageIndex = 2023;                           break;
                case STORE_ITEM_WHEEL_BARROW:           aMessageIndex = 2024;                           break;
                case STORE_ITEM_STINKY_THE_SNAIL:       aMessageIndex = 2025;                           break;
                case STORE_ITEM_POOL_CLEANER:           aMessageIndex = 2026;                           break;
                case STORE_ITEM_ROOF_CLEANER:           aMessageIndex = 2027;                           break;
                case STORE_ITEM_RAKE:                   aMessageIndex = 2028;                           break;
                case STORE_ITEM_AQUARIUM_GARDEN:        aMessageIndex = 2029;                           break;
                case STORE_ITEM_CHOCOLATE:                                                              break;
                case STORE_ITEM_TREE_OF_WISDOM:         aMessageIndex = 2030;                           break;
                case STORE_ITEM_TREE_FOOD:              aMessageIndex = 2031;                           break;
                case STORE_ITEM_FIRSTAID:               aMessageIndex = 2033;                           break;
                case STORE_ITEM_PVZ:                    aMessageIndex = 2034;                           break;
                case STORE_ITEM_PACKET_UPGRADE:
                {
                    // [1051] 原为 mPurchases[STORE_ITEM_PACKET_UPGRADE] + 2011；原版已买 0／1／2 次是 2011／2012／2013，其余一律 2014
                    // [1051] 原为比较购买次数本身（0／1／2）。原版先加 1 再比较 1／2／3（48BCC5 add eax,1 / 48BCC8 cmp eax,1 / 48BCD4 cmp eax,2 / 48BCE2 cmp eax,3）
                    int aPurchased = mApp->mPlayerInfo->mPurchases[STORE_ITEM_PACKET_UPGRADE] + 1;
                    if (aPurchased == 1)        aMessageIndex = 2011;
                    else if (aPurchased == 2)   aMessageIndex = 2012;
                    else if (aPurchased == 3)   aMessageIndex = 2013;
                    else                        aMessageIndex = 2014;
                    break;
                }
                default:                                TOD_ASSERT();                                   break;
                }
                if (mApp->mCrazyDaveMessageIndex != aMessageIndex)
                    SetBubbleText(aMessageIndex, 100, false);
                else mBubbleCountDown = 100;
                if (IsFullVersionOnly(aItemType) || (!IsItemSoldOut(aItemType) && !IsItemUnavailable(aItemType) && !IsComingSoon(aItemType)))
                    aShowFinger = true;
                break;
            }
        }
    }

    // [1051] 原为 mApp->SetCursor(… || aShowFinger ? CURSOR_HAND : CURSOR_POINTER);。原版 48BD70 je 48BD89（xor eax,eax）、直落 48BD72 mov eax,1：是 if／else。
    //        测试版第 912 行判断三颗按钮、第 917 行才判断 aShowFinger：很可能是先 if (三颗按钮) aShowFinger = true;、再 if (aShowFinger)
    bool aShowHand = mBackButton->mIsOver || mPrevButton->mIsOver || mNextButton->mIsOver || aShowFinger;
    if (aShowHand)
        mApp->SetCursor(CURSOR_HAND);
    else
        mApp->SetCursor(CURSOR_POINTER);
}









































//0x48BE30
void StoreScreen::StorePreLoad()
{
    ReanimatorEnsureDefinitionLoaded(REANIM_CRAZY_DAVE, true);
    ReanimatorEnsureDefinitionLoaded(REANIM_ZENGARDEN_FERTILIZER, true);
    mApp->CrazyDaveEnter();

    Plant::PreloadPlantResources(SeedType::SEED_GATLINGPEA);  // [1051] 原为 SEED_GARLIC
    Plant::PreloadPlantResources(SeedType::SEED_TWINSUNFLOWER);

    if (mApp->HasFinishedAdventure())
    {
        Plant::PreloadPlantResources(SeedType::SEED_TWINSUNFLOWER);  // [1051] 原版通关后在这里再预载一次
        Plant::PreloadPlantResources(SeedType::SEED_GLOOMSHROOM);
        Plant::PreloadPlantResources(SeedType::SEED_CATTAIL);
        Plant::PreloadPlantResources(SeedType::SEED_WINTERMELON);
        Plant::PreloadPlantResources(SeedType::SEED_GOLD_MAGNET);
        Plant::PreloadPlantResources(SeedType::SEED_SPIKEROCK);
        Plant::PreloadPlantResources(SeedType::SEED_COBCANNON);
        Plant::PreloadPlantResources(SeedType::SEED_IMITATER);
    }
}

void StoreScreen::Update()  //0x48BF60
{
    mApp->mMusic->MakeSureMusicIsPlaying(MUSIC_TUNE_TITLE_CRAZY_DAVE_MAIN_THEME);
    mApp->UpdateCrazyDave();

    // 更新 DataArray<Coin> 中的所有 Coin
    for (Coin* aCoin = NULL; mCoins.IterateNext(aCoin); )
    {
        if (!aCoin->mDead)
        {
            aCoin->Update();
        }
    }

    if (mWaitForDialog)
        return;

    if (mApp->mCrazyDaveState == CRAZY_DAVE_OFF)
    {
        if (mDrawnOnce)
        {
            StorePreLoad();
        }
        return;
    }

    mStoreTime++;
    if (mApp->mCrazyDaveState != CRAZY_DAVE_OFF && mApp->mCrazyDaveState != CRAZY_DAVE_ENTERING)
    {
        if (mHatchTimer > 0)
        {
            mHatchTimer--;
            mBackButton->mX -= mShakeX;
            mBackButton->mY -= mShakeY;
            mPrevButton->mX -= mShakeX;
            mPrevButton->mY -= mShakeY;
            mNextButton->mX -= mShakeX;
            mNextButton->mY -= mShakeY;

            /*
            if (mHatchTimer <= 35)
            {
                if (mHatchTimer == 0)
                {
                    EnableButtons(true);
                }
                mShakeY = 0;
            }
            else
            {
                mShakeY = RandRangeInt(1, 3);
            }
            mShakeX = 0;
            */

            if (mHatchTimer == 0)
            {
                if (!mBubbleClickToContinue)  // [1051] 原版多这个条件
                {
                    EnableButtons(true);
                }
                mShakeX = 0;
                mShakeY = 0;
            }
            // 原为 else { mShakeX = 0; if (> 35) …; else mShakeY = 0; }。测试版 4868B0 第 1029 行 cmp eax,23h、第 1031 行 mShakeX = 0（两支共有、提到 jle 之前）、
            //        第 1034 行 else 的 jmp、第 1037 行 mShakeY = 0；1051 48C14F jle 48C0E1 跳进 == 0 那一支的两个清零：三支，各自 mShakeX = 0
            else if (mHatchTimer > 35)
            {
                mShakeX = 0;
                mShakeY = RandRangeInt(-1, 1);  // [1051] 原为 RandRangeInt(1, 3)
            }
            else
            {
                mShakeX = 0;
                mShakeY = 0;
            }
            
            mBackButton->mX += mShakeX;
            mBackButton->mY += mShakeY;
            mPrevButton->mX += mShakeX;
            mPrevButton->mY += mShakeY;
            mNextButton->mX += mShakeX;
            mNextButton->mY += mShakeY;
        }
        else if (mStartDialog != -1)
        {
            SetBubbleText(mStartDialog, 0, true);
            mStartDialog = -1;
        }
        else if (!mBubbleClickToContinue)
        {
            if (mBubbleCountDown > 0)
            {
                mBubbleCountDown--;
                if (mBubbleCountDown == 0)
                {
                    if (mApp->mSoundSystem->IsFoleyPlaying(FOLEY_CRAZYDAVESHORT) || 
                        mApp->mSoundSystem->IsFoleyPlaying(FOLEY_CRAZYDAVELONG) ||
                        mApp->mSoundSystem->IsFoleyPlaying(FOLEY_CRAZYDAVEEXTRALONG))
                    {
                        mBubbleCountDown = 1;
                    }
                    else
                    {
                        mApp->CrazyDaveStopTalking();
                    }
                }
            }
            else
            {
                mAmbientSpeechCountDown--;
                if (mAmbientSpeechCountDown <= 0)
                {
                    TodWeightedArray aPickArray[4];
                    for (int i = 0; i < 4; i++)
                    {
                        int aMessage = 2015 + i;
                        aPickArray[i].mItem = aMessage;
                        if (mPreviousAmbientSpeechIndex == aMessage)
                        {
                            aPickArray[i].mWeight = 0;
                        }
                        else if (i == 3)
                        {
                            aPickArray[i].mWeight = mApp->HasFinishedAdventure() ? 20 : 0;
                        }
                        else
                        {
                            aPickArray[i].mWeight = 100;
                        }
                    }

                    int aDaveMessage = TodPickFromWeightedArray(aPickArray, 4);
                    mPreviousAmbientSpeechIndex = aDaveMessage;
                    SetBubbleText(aDaveMessage, 800, false);
                    mAmbientSpeechCountDown = RandRangeInt(500, 1000);
                }
            }
        }
    }

    UpdateMouse();
    // 如果进入商店时为试玩版，而当前为完整版，且可以与按钮进行交互，则可以判断玩家已购买完整版
    if (CanInteractWithButtons() && mTrialLockedWhenStoreOpened && !mApp->IsTrialStageLocked())
    {
        mPurchasedFullVersion = true;
        mResult = Dialog::ID_OK;
    }
    else
    {
        Widget::Update();
        MarkDirty();
    }
}
void StoreScreen::AddedToManager(WidgetManager* theWidgetManager)  //0x48C350
{
    WidgetContainer::AddedToManager(theWidgetManager);
    AddWidget(mBackButton);
    AddWidget(mPrevButton);
    AddWidget(mNextButton);
    AddWidget(mOverlayWidget);
}

void StoreScreen::RemovedFromManager(WidgetManager* theWidgetManager)  //0x48C3B0
{
    WidgetContainer::RemovedFromManager(theWidgetManager);
    RemoveWidget(mBackButton);
    RemoveWidget(mPrevButton);
    RemoveWidget(mNextButton);
    RemoveWidget(mOverlayWidget);

    mApp->CrazyDaveDie();
}

//0x48C410
void StoreScreen::ButtonPress(int theId)
{
    if (theId != StoreScreen::StoreScreen_Prev && theId != StoreScreen::StoreScreen_Next)
    {
        mApp->PlaySample(Sexy::SOUND_BUTTONCLICK);
    }
}

//0x48C440
bool StoreScreen::IsPageShown(StorePage thePage)
{
    // [1051] 原为 return thePage == …; / return mLevel >= 42; / return mLevel >= 45; / return thePage != STORE_PAGE_ZEN2;。
    // 原版 48C440：试玩那一支 48C473 test ebp,ebp / sete al（前面没有 xor eax,eax）；等级那两支 48C498 cmp [eax+24h],2Ah / jge 48C4C0（mov al,1）、
    // 否则 xor al,al；最后 48C4BB cmp ebp,3 / je 48C49E（false）。内联进 EnableButtons 时也是直接分支（48D32D cmp [eax+24h],2Ah / jge 48D337），
    // 写成 return 比较式则是 setge / test al,al（小型 LTCG 实验）
    // 试玩模式下，仅显示默认页
    if (mApp->IsTrialStageLocked())
    {
        if (thePage == STORE_PAGE_SLOT_UPGRADES)
            return true;
        return false;
    }
    // 一周目完成后，所有页全解锁
    if (mApp->HasFinishedAdventure()) return true;
    // 到达或已通过冒险模式 5-2 关卡时，显示紫卡页
    if (thePage == STORE_PAGE_PLANT_UPGRADES && mApp->mPlayerInfo->mLevel < 42) return false;
    // 到达或已通过冒险模式 5-5 关卡时，显示花园工具页
    if (thePage == STORE_PAGE_ZEN1 && mApp->mPlayerInfo->mLevel < 45) return false;
    // 冒险模式未完成时，不显示智慧树工具页
    if (thePage == STORE_PAGE_ZEN2) return false;
    return true;
}

void StoreScreen::ButtonDepress(int theId)  //0x48C4D0
{
    if (theId == StoreScreen::StoreScreen_Back)
        mResult = 1000;
    // [1051] 原为 Prev / Next 合成一支、回圈里再判断方向。原版 48C4D0：48C4EA cmp eax,65h / jne 48C560 与
    // 48C560 cmp eax,66h 是两支，各自一份 mHatchTimer / PlaySample / CrazyDaveStopTalking / EnableButtons
    // （48C4F7～48C530、48C56B～48C5A4）与各自的 do-while（48C535～48C558、48C5B0～48C5DA）
    else if (theId == StoreScreen::StoreScreen_Prev)
    {
        mHatchTimer = 50;
        mApp->PlaySample(Sexy::SOUND_HATCHBACK_CLOSE);
        mBubbleCountDown = 0;
        mApp->CrazyDaveStopTalking();
        EnableButtons(false);
        do
        {
            mPage = (StorePage)(mPage - 1);
            if (mPage < STORE_PAGE_SLOT_UPGRADES)
            {
                mPage = STORE_PAGE_ZEN2;
            }
        } while (!IsPageShown(mPage));
    }
    else if (theId == StoreScreen::StoreScreen_Next)
    {
        mHatchTimer = 50;
        mApp->PlaySample(Sexy::SOUND_HATCHBACK_CLOSE);
        mBubbleCountDown = 0;
        mApp->CrazyDaveStopTalking();
        EnableButtons(false);
        do
        {
            mPage = (StorePage)(mPage + 1);
            if (mPage >= NUM_STORE_PAGES)
            {
                mPage = STORE_PAGE_SLOT_UPGRADES;
            }
        } while (!IsPageShown(mPage));
    }
}


























//0x48C5F0
void StoreScreen::KeyChar(char theChar)
{
    if (mBubbleClickToContinue && (theChar == ' ' || theChar == '\r')) AdvanceCrazyDaveDialog();
#if defined(_DEBUG) || defined(BETA_BUILD)  // 测试版 487160 的除错键：测试版呼叫 AdvanceCrazyDaveDialog 后就返回，这里用 else 接在上一句后面，机器码相同
    else if (mApp->mDebugKeysEnabled)
    {
        TodTraceAndLog("Store cheat key '%c'", theChar);
        if (theChar == 'c' || theChar == 'C')
        {
            mEasyBuyingCheat = true;
            mNextButton->mMouseVisible = true;
            mNextButton->SetDisabled(false);
            mPrevButton->mMouseVisible = true;
            mPrevButton->SetDisabled(false);
        }
        if (theChar == '0')
        {
            mApp->mPlayerInfo->AddCoins(50000);
            mApp->PlaySample(Sexy::SOUND_BUTTONCLICK);
        }
        else if (theChar == '$')
        {
            mApp->mPlayerInfo->AddCoins(100);
            mApp->PlaySample(Sexy::SOUND_BUTTONCLICK);
        }
    }
#endif   
}
//0x48C620
int StoreScreen::GetItemCost(StoreItem theStoreItem)
{
    // [1051] 原为两处各自写 gLawnApp。原版用的是 gSexyAppBase（6A9F38，不是 gLawnApp 的 6A9EC0），而且在函数开头只读一次
    //        （48C623 mov eax,[6A9F38]，夹在 cmp ecx,9 与 jne 之间）：割草机那一段（48C62A）与卡槽那一段（48C699）用的都是它，
    //        default 那条路径回传的也是它。
    // [1051] 割草机那一段原为 if (…) return 购买过 ? 500 : 200; 一句。
    //        原版的判断留在函数里（48C620 cmp ecx,9），只有 3 处 call（48B218 DrawItem，48C789、48CA94 PurchaseItem），
    //        其余 7 处常数参数的全部内联。写成一句时，LTCG 把这个判断拆到了每个呼叫端；
    //        写成里面再分两个 return 就和原版一样
    LawnApp* aApp = (LawnApp*)gSexyAppBase;
    if (theStoreItem == STORE_ITEM_BONUS_LAWN_MOWER)
    {
        if (aApp->mPlayerInfo->mPurchases[STORE_ITEM_BONUS_LAWN_MOWER])
            return 500;
        return 200;
    }
    switch (theStoreItem)
    {
    case STORE_ITEM_PLANT_GATLINGPEA:                   return 500;
    case STORE_ITEM_PLANT_TWINSUNFLOWER:                return 500;
    case STORE_ITEM_PLANT_GLOOMSHROOM:                  return 750;
    case STORE_ITEM_PLANT_CATTAIL:                      return 1000;
    case STORE_ITEM_PLANT_WINTERMELON:                  return 1000;
    case STORE_ITEM_PLANT_GOLD_MAGNET:                  return 300;
    case STORE_ITEM_PLANT_SPIKEROCK:                    return 750;
    case STORE_ITEM_PLANT_COBCANNON:                    return 2000;
    case STORE_ITEM_PLANT_IMITATER:                     return 3000;
    case STORE_ITEM_POTTED_MARIGOLD_1:                  return 250;
    case STORE_ITEM_POTTED_MARIGOLD_2:                  return 250;
    case STORE_ITEM_POTTED_MARIGOLD_3:                  return 250;
    case STORE_ITEM_GOLD_WATERINGCAN:                   return 1000;
    case STORE_ITEM_FERTILIZER:                         return 75;
    // [1051] PHONOGRAPH 原排在 BUG_SPRAY 之后。原版各个 return 区块的排列是 … 75、1500、100、20、200（48C67B、48C681、48C687、48C68D、48C693），
    //        区块依 case 在源码里第一次出现的顺序排，所以 1500 那一项在第一个 100 之前
    case STORE_ITEM_PHONOGRAPH:                         return 1500;
    case STORE_ITEM_BUG_SPRAY:                          return 100;
    case STORE_ITEM_GARDENING_GLOVE:                    return 100;
    case STORE_ITEM_MUSHROOM_GARDEN:                    return 3000;
    case STORE_ITEM_WHEEL_BARROW:                       return 20;
    case STORE_ITEM_STINKY_THE_SNAIL:                   return 300;
    case STORE_ITEM_POOL_CLEANER:                       return 100;
    case STORE_ITEM_ROOF_CLEANER:                       return 300;
    case STORE_ITEM_RAKE:                               return 20;
    case STORE_ITEM_AQUARIUM_GARDEN:                    return 3000;
    case STORE_ITEM_TREE_OF_WISDOM:                     return 1000;
    case STORE_ITEM_TREE_FOOD:                          return 250;
    case STORE_ITEM_FIRSTAID:                           return 200;
    // [1051] PACKET_UPGRADE 原排在 STINKY_THE_SNAIL 之后、写成三层 ?:。原版这一段排在全部 return 区块之后（48C699），
    //        先把购买次数加 1 再逐个比较：48C6A5 add eax,1 / cmp eax,1 / je（75）/ cmp eax,2 / je（500）/ sub eax,3 / neg / sbb / and 1770h / add 7D0h
    case STORE_ITEM_PACKET_UPGRADE:
    {
        // 购买次数的运算式直接写在 if／else if 的条件里，不先存成区域变数。
        //        测试版的行号（storescreen.cpp，函数 486380）：读购买次数、加 1、和 1 比较这三件事记在同一行（1335），之后每隔两行一笔
        //        （1337 je、1339 cmp 2、1341 je、1343 最后一段）＝运算式直接写在 if／else if 的条件里、每一支都有大括号；
        //        编出来的行号间隔相同（各少 1）。重复的运算式编译器只算一次，独立的函数体不变。
        //        这样 aApp 在这一支里用了三次，内联之后仍是变数（每一处都在 eax）、mPlayerInfo 是暂存值（照轮替），和原版七个内联处相同
        //        （41D1B2 DropLootPiece、43A820 CanGetPacketUpgrade、43A890 CanGetSecondPacketUpgrade、43CBD9 AdvanceCrazyDaveDialog、
        //        43D052 MouseDown、43D5EA KeyDown、453F2E GetCrazyDaveText）
        if (aApp->mPlayerInfo->mPurchases[STORE_ITEM_PACKET_UPGRADE] + 1 == PACKET_UPGRADE_7_MAX)
        {
            return 75;
        }
        else if (aApp->mPlayerInfo->mPurchases[STORE_ITEM_PACKET_UPGRADE] + 1 == 2)
        {
            return 500;
        }
        else if (aApp->mPlayerInfo->mPurchases[STORE_ITEM_PACKET_UPGRADE] + 1 == 3)
        {
            return 2000;
        }
        else
        {
            return 8000;
        }
    }
    // [1051] 原为 default: TOD_ASSERT(); return 0;。原版这条路径没有 return（48C648 ja 48C6C3，那里只有 ret，回传的是 eax 里原有的 gSexyAppBase）
    default: TOD_ASSERT();                              break;
    }
}

bool StoreScreen::CanAffordItem(StoreItem theStoreItem)
{
    if (mApp->mPlayerInfo->mCoins >= GetItemCost(theStoreItem))
        return true;
    return false;
}



//0x48C740
void StoreScreen::PurchaseItem(StoreItem theItemType)  // 参数名照测试版的 PDB 与断言原文（原为 theStoreItem）  // 名字照测试版 PDB：aDialogLines→aMsg
{
    mApp->SetCursor(CURSOR_POINTER);
    mBubbleCountDown = 0;
    mApp->CrazyDaveStopTalking();
    if (!CanAffordItem(theItemType))
    {
        // [1051] 这三个字串原为 [NOT_ENOUGH_MONEY]、[CANNOT_AFFORD_ITEM]、[DIALOG_BUTTON_OK]
        Dialog* aDialog = mApp->DoDialog(DIALOG_NOT_ENOUGH_MONEY, true, _S("Not enough money"), _S("You can't afford this item yet. Earn more coins by killing zombies!"), _S("OK"), BUTTONS_FOOTER);
        mWaitForDialog = true;
        aDialog->WaitForResult(true);
        mWaitForDialog = false;
    }
    else
    {
        LawnDialog* aComfirmDialog = (LawnDialog*)mApp->DoDialog(
            DIALOG_STORE_PURCHASE,
            true,
            _S("Buy this item?"),  // [1051] 上游这两行是中文字面值；1051 是写死的英文
            _S("Are you sure you want to buy this item?"),
            _S(""),
            BUTTONS_YES_NO
        );
        // [1051] 原为两句 SetLabel(_S("[…]"))。原版 48C9CD、48CA1A 都是 call 5195D0（TodStringTranslate(const SexyChar*)），
        // 再取 [ebp+160h]／[ebp+164h]（mLawnYesButton／mLawnNoButton）、add ecx,8Ch（mLabel）、call 403E20 赋值
        aComfirmDialog->mLawnYesButton->mLabel = TodStringTranslate(_S("[DIALOG_BUTTON_YES]"));
        aComfirmDialog->mLawnNoButton->mLabel = TodStringTranslate(_S("[DIALOG_BUTTON_NO]"));

        mWaitForDialog = true;
        int aComfirmResult = aComfirmDialog->WaitForResult(true);
        mWaitForDialog = false;

        if (aComfirmResult == ID_OK)
        {
            // [1051] 原为 AddCoins(-GetItemCost(theStoreItem))。原版 48CAA5 sub [ecx+28h],eax（与 CutScene 里 AddCoins(-aCost) 的 43CD03 相同）：先存区域变数
            int aCost = GetItemCost(theItemType);
            mApp->mPlayerInfo->AddCoins(-aCost);
            if (theItemType == STORE_ITEM_PACKET_UPGRADE)
            {
                ++mApp->mPlayerInfo->mPurchases[theItemType];
                // [1051] 下面两行：上游的内文是中文字面值，标题与页尾是 [MORE_SLOTS]、[DIALOG_BUTTON_OK]
                SexyString aMsg = StrFormat(_S("Now you can choose to take %d seeds with you per level!"), 6 + mApp->mPlayerInfo->mPurchases[theItemType]);
                Dialog* aDialog = mApp->DoDialog(DIALOG_UPGRADED, true, _S("More slots!"), aMsg, _S("OK"), BUTTONS_FOOTER);

                mWaitForDialog = true;
                aDialog->WaitForResult(true);
                mWaitForDialog = false;

                if (mApp->mBoard)
                {
                    mApp->mBoard->mSeedBank->UpdateWidth();
                }
            }
            else if (theItemType == STORE_ITEM_BONUS_LAWN_MOWER)
            {
                mApp->mPlayerInfo->mPurchases[theItemType]++;
            }
            else if (theItemType == STORE_ITEM_RAKE)
            {
                mApp->mPlayerInfo->mPurchases[theItemType] = 3;
            }
            else if (theItemType == STORE_ITEM_STINKY_THE_SNAIL)
            {
                mApp->mPlayerInfo->mPurchases[theItemType] = _time32(NULL);
            }
            else if (theItemType == STORE_ITEM_FERTILIZER || theItemType == STORE_ITEM_BUG_SPRAY)
            {
                if (mApp->mPlayerInfo->mPurchases[theItemType] < PURCHASE_COUNT_OFFSET)
                {
                    mApp->mPlayerInfo->mPurchases[theItemType] = PURCHASE_COUNT_OFFSET;
                }
                mApp->mPlayerInfo->mPurchases[theItemType] += 5;
            }
            else if (theItemType == STORE_ITEM_TREE_FOOD)
            {
                if (mApp->mPlayerInfo->mPurchases[theItemType] < PURCHASE_COUNT_OFFSET)
                {
                    mApp->mPlayerInfo->mPurchases[theItemType] = PURCHASE_COUNT_OFFSET;
                }
                mApp->mPlayerInfo->mPurchases[theItemType]++;
            }
            else if (theItemType == STORE_ITEM_TREE_OF_WISDOM)
            {
                mApp->mPlayerInfo->mPurchases[theItemType] = 1;
                mApp->mPlayerInfo->mChallengeRecords[GAMEMODE_TREE_OF_WISDOM - 1] = 1;  // [1051] 原为 [GAMEMODE_TREE_OF_WISDOM]

                LawnDialog* aDialog = (LawnDialog*)mApp->DoDialog(
                    DIALOG_STORE_PURCHASE, 
                    true, 
                    _S("[VISIT_TREE_HEADER]"), 
                    _S("[VISIT_TREE_BODY]"), 
                    _S(""), 
                    BUTTONS_YES_NO
                );
                // [1051] 同上：原版 48CD7A、48CDBD call 5195D0，再赋给 [ebp+160h]／[ebp+164h] 的 mLabel（+8Ch）
                aDialog->mLawnYesButton->mLabel = TodStringTranslate(_S("[DIALOG_BUTTON_YES]"));
                aDialog->mLawnNoButton->mLabel = TodStringTranslate(_S("[DIALOG_BUTTON_NO]"));

                mWaitForDialog = true;
                int aResult = aDialog->WaitForResult(true);
                mWaitForDialog = false;

                if (aResult == ID_OK)
                {
                    mGoToTreeNow = true;
                    mResult = aResult;
                }
            }
            else if (IsPottedPlant(theItemType))
            {
                mApp->mZenGarden->AddPottedPlant(&mPottedPlantSpecs);
                mPottedPlantSpecs.InitializePottedPlant(SEED_MARIGOLD);
                mPottedPlantSpecs.mDrawVariation = (DrawVariation)RandRangeInt(VARIATION_MARIGOLD_WHITE, VARIATION_MARIGOLD_LIGHT_GREEN);
                mApp->mPlayerInfo->mPurchases[theItemType] = GetCurrentDaysSince2000();
            }
            else
            {
                TOD_ASSERT(theItemType >= 0 && theItemType < MAX_PURCHASES);  // 断言原文照测试版 488910
                mApp->mPlayerInfo->mPurchases[theItemType] = 1;
            }

            if (theItemType == STORE_ITEM_FIRSTAID)
            {
                SetBubbleText(3400, 800, false);
            }

            if (mApp->mSeedChooserScreen)
            {
                mApp->mSeedChooserScreen->UpdateAfterPurchase();
            }

            mApp->WriteCurrentUserConfig();
        }
    }
}
void StoreScreen::AdvanceCrazyDaveDialog()  //0x48CF50
{
    if (!mBubbleClickToContinue)
        return;

    // “嘿，我的邻居！我有一些新东西出售啦！”
    if (mApp->mCrazyDaveMessageIndex == 3100)
    {
        mHatchTimer = 150;
        mHatchOpen = true;
        mApp->PlaySample(Sexy::SOUND_HATCHBACK_OPEN);
    }
    if (!mApp->AdvanceCrazyDaveText())
    {
        mApp->CrazyDaveStopTalking();
        mBubbleClickToContinue = false;
        mAmbientSpeechCountDown = 500;  // [1051] 原为 mBubbleCountDown = 500
        if (mHatchTimer == 0)
        {
            EnableButtons(true);
        }
    }
    else
    {
        SetBubbleText(mApp->mCrazyDaveMessageIndex, 0, true);
    }

    int aMessage = mApp->mCrazyDaveMessageIndex;
    if (aMessage == 303 || aMessage == 606 || aMessage == 2601)
    {
        mHatchTimer = 150;
        mHatchOpen = true;
        mApp->PlaySample(Sexy::SOUND_HATCHBACK_OPEN);
    }
    // [1051] 原为 else if (aMessage == 603) … else if (aMessage == 902 || aMessage == 1002)。原版 48D041、48D0BB、48D0F3
    // 各自重读 mApp->mCrazyDaveMessageIndex（[eax+850h]）：四个各自独立的 if，902 与 1002 各有一份内联的 AddCoins
    if (mApp->mCrazyDaveMessageIndex == 603)
    {
        mApp->mPlayerInfo->mNeedsMagicTacoReward = false;
        mApp->WriteCurrentUserConfig();
        mApp->PlaySample(Sexy::SOUND_DIAMOND);
        Coin* aCoin = mCoins.DataArrayAlloc();
        aCoin->CoinInitialize(80, 520, COIN_DIAMOND, COIN_MOTION_FROM_PRESENT);
        aCoin->mVelX = 0;
        aCoin->mVelY = -5;
    }
    if (mApp->mCrazyDaveMessageIndex == 902)
    {
        mApp->mPlayerInfo->AddCoins(100);
    }
    if (mApp->mCrazyDaveMessageIndex == 1002)
    {
        mApp->mPlayerInfo->AddCoins(100);
    }
}












//0x48D130
void StoreScreen::MouseDown(int x, int y, int theClickCount)
{
    if (mBubbleClickToContinue)
    {
        AdvanceCrazyDaveDialog();
        return;
    }
    if (!CanInteractWithButtons()) return;
    for (int aItemPos = 0; aItemPos < MAX_PAGE_SPOTS; aItemPos++)
    {
        StoreItem aItemType = GetStoreItemType(aItemPos);
        if (aItemType == STORE_ITEM_INVALID) continue;
        int aItemX, aItemY;
        GetStorePosition(aItemPos, aItemX, aItemY);
        if (Rect(aItemX, aItemY, 50, 87).Contains(x, y))
        {
            if (IsFullVersionOnly(aItemType))
            {
                mWaitForDialog = true;
                mApp->LawnMessageBox(DIALOG_MESSAGE, "[GET_FULL_VERSION_TITLE]", "[FULL_VERSION_TO_BUY]", "[DIALOG_BUTTON_OK]", "", BUTTONS_FOOTER);
                mWaitForDialog = false;
            }
            else if (aItemType == STORE_ITEM_PVZ)
            {
                mWaitForDialog = true;
                int aResult = mApp->LawnMessageBox(
                    DIALOG_MESSAGE, "[BUY_PVZ_TITLE]", "[BUY_PVZ_BODY]", "[GET_FULL_VERSION_YES_BUTTON]", "[GET_FULL_VERSION_NO_BUTTON]", BUTTONS_YES_NO);
                mWaitForDialog = false;
                if (aResult == ID_OK)
                {
                    // 原为 if (mApp->mDRM) mApp->mDRM->BuyGame();。原版 48D2BE mov ebx,[ebx+150h] / mov eax,[ebx+878h]：内联的 LawnApp::BuyGame 的 this
                    mApp->BuyGame();
                }
            }
            else if(!IsItemSoldOut(aItemType) && !IsItemUnavailable(aItemType) && !IsComingSoon(aItemType))
            {
                // [1051] 原为买完也 break。原版 48D220 call PurchaseItem 之后 48D225 回到循环继续比后面的格子（会改变行为：格子不重叠时不会再命中）
                PurchaseItem(aItemType);
                continue;
            }
            break;
        }
    }
}

//0x48D2E0
void StoreScreen::EnableButtons(bool theEnable)
{
    if (mEasyBuyingCheat || IsPageShown(STORE_PAGE_PLANT_UPGRADES) || !theEnable)
    {
        mNextButton->mMouseVisible = theEnable;
        mNextButton->SetDisabled(!theEnable);
        mPrevButton->mMouseVisible = theEnable;
        mPrevButton->SetDisabled(!theEnable);
    }
    mBackButton->mMouseVisible = theEnable;
    mBackButton->SetDisabled(!theEnable);
}





//0x48D3A0
void StoreScreen::SetupForIntro(int theDialogIndex)
{
    mStartDialog = theDialogIndex;
    mHatchOpen = false;
    mBackButton->mLabel = TodStringTranslate(_S("[STORE_NEXT_LEVEL_BUTTON]"));
    EnableButtons(false);
}

bool StoreScreen::CanInteractWithButtons()  // 位置是推测：测试版没有独立的函数体；行号表 926～950 行（UpdateMouse 与 StorePreLoad 之间）没有程序码，也可能在那里
{
    if (mStoreTime >= 120 && !mBubbleClickToContinue && mHatchTimer <= 0 && !mWaitForDialog)
        return true;
    return false;
}

// ======== 档尾的说明 ========
// 正文的行有一部分照测试版的行号表排，有些地方没有空行可放说明：那些说明写在这里，按函数分段，
// 正文原处的行尾有记号。
//
// ---- StoreScreenOverlay ----
// StoreScreenOverlay 上游定义在 StoreScreen.h；这里两个函数写在类里面。证据：测试版 PDB 把 StoreScreenOverlay::Draw 标成 inline，它的行号记录只有一行（storescreen.cpp 第 42 行），下一个函数 StoreScreen::StoreScreen 从第 47 行开始：类的后面放不下写在类外的建构函数，所以建构函数也在类里面。
