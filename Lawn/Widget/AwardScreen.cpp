#include "Precompile.h"  //  成段的空行和行尾的说明是为了让语句大多落在测试版 0.9.9.1029 行号表的行上。增删行数不影响 1051。
#include "../Plant.h"
#include "../Board.h"
#include "../Zombie.h"  // 见 Board.h：测试版 AwardScreen.obj 有 Zombie.h 的记录
#include "GameButton.h"
#include "StoreScreen.h"
#include "AwardScreen.h"
#include "../ZenGarden.h"
#include "../SeedPacket.h"
#include "../../LawnApp.h"
#include "AlmanacDialog.h"
#include "../System/Music.h"
#include "../../Resources.h"
#include "../../GameConstants.h"
#include "../System/PlayerInfo.h"
#include "../../Sexy.TodLib/TodFoley.h"
#include "../../Sexy.TodLib/TodCommon.h"
#include "../../Sexy.TodLib/TodStringFile.h"
#include "../../SexyAppFramework/memmgr.h"  // 测试版这个单元的来源档清单有 memmgr.h；位置是推测的（放在引入区最后）















//0x405780
AwardScreen::AwardScreen(LawnApp* theApp, AwardType theAwardType)
{
    mApp = theApp;
    mClip = false;
    mFadeInCounter = 180;
    mAwardType = theAwardType;
    // [1051] 原为 TodLoadResources 之后才取 aLevel。原版 4057D1 在 TodLoadResources（405813）之前就读 mPlayerInfo->mLevel（存进 theAwardType 的参数格）
    int aLevel = mApp->mPlayerInfo->GetLevel();
    TodLoadResources("DelayLoad_AwardScreen");

    if (mAwardType == AWARD_CREDITS_ZOMBIE_NOTE)
    {
        TodLoadResources("DelayLoad_Background6");
        TodLoadResources("DelayLoad_ZombieNote");
        TodLoadResources("DelayLoad_Credits");
    }
    else if (mAwardType == AWARD_HELP_ZOMBIENOTE)
    {
        TodLoadResources("DelayLoad_Background1");
        TodLoadResources("DelayLoad_ZombieNote");
        TodLoadResources("DelayLoad_ZombieNoteHelp");
    }
    else if (mApp->IsAdventureMode())
    {
        if (aLevel == 10)
        {
            TodLoadResources("DelayLoad_Background1");
            TodLoadResources("DelayLoad_ZombieNote");
            TodLoadResources("DelayLoad_ZombieNote1");
        }
        else if (aLevel == 20)
        {
            TodLoadResources("DelayLoad_Background2");
            TodLoadResources("DelayLoad_ZombieNote");
            TodLoadResources("DelayLoad_ZombieNote2");
        }
        else if (aLevel == 30)
        {
            TodLoadResources("DelayLoad_Background1");
            TodLoadResources("DelayLoad_ZombieNote");
            TodLoadResources("DelayLoad_ZombieNote3");
        }
        else if (aLevel == 40)
        {
            TodLoadResources("DelayLoad_Background2");
            TodLoadResources("DelayLoad_ZombieNote");
            TodLoadResources("DelayLoad_ZombieNote4");
        }
        else if (aLevel == 50)
        {
            TodLoadResources("DelayLoad_Background1");
            TodLoadResources("DelayLoad_ZombieNote");
            TodLoadResources("DelayLoad_ZombieFinalNote");
        }
    }

    mStartButton = new GameButton(AwardScreen::AwardScreen_Start);
    mStartButton->mButtonImage = Sexy::IMAGE_SEEDCHOOSER_BUTTON;
    mStartButton->mOverImage = NULL;
    mStartButton->mDownImage = NULL;
    mStartButton->mDisabledImage = Sexy::IMAGE_SEEDCHOOSER_BUTTON_DISABLED;
    mStartButton->mOverOverlayImage = Sexy::IMAGE_SEEDCHOOSER_BUTTON_GLOW;
    mStartButton->SetFont(Sexy::FONT_DWARVENTODCRAFT15);
    mStartButton->mColors[ButtonWidget::COLOR_LABEL] = Color(213, 159, 43);
    mStartButton->mColors[ButtonWidget::COLOR_LABEL_HILITE] = Color(213, 159, 43);
    mStartButton->Resize(324, 500, 156, 42);
    mStartButton->mTextOffsetY = -1;
    mStartButton->mParentWidget = this;  // [1051] 原版所有奖励类型都设（405DD3／405DDE）；上游只在下面制作人员名单的分支设

    mMenuButton = new GameButton(AwardScreen::AwardScreen_Menu);
    mMenuButton->SetLabel("[AWARD_MAIN_MENU_BUTTON]");
    mMenuButton->mButtonImage = Sexy::IMAGE_SEEDCHOOSER_BUTTON2;
    mMenuButton->mOverImage = Sexy::IMAGE_SEEDCHOOSER_BUTTON2_GLOW;
    mMenuButton->mDownImage = NULL;
    mMenuButton->SetFont(Sexy::FONT_BRIANNETOD12);
    mMenuButton->mColors[ButtonWidget::COLOR_LABEL] = Color(42, 42, 90);
    mMenuButton->mColors[ButtonWidget::COLOR_LABEL_HILITE] = Color(42, 42, 90);
    // [1051] 原为先设 mParentWidget 再 Resize。原版 405F0D～405F36 先存 Resize 的四个值、之后才 mov [ecx+4],edi
    mMenuButton->Resize(677, 16, 111, 26);
    mMenuButton->mParentWidget = this;
    mMenuButton->mTextOffsetY = 1;
    if (mApp->IsFirstTimeAdventureMode() && aLevel <= 3)  // [1051] 原为 !mApp->HasFinishedAdventure()（少了 mGameMode == GAMEMODE_ADVENTURE）
    {
        mMenuButton->mBtnNoDraw = true;
        mMenuButton->mDisabled = true;
    }

    if (mAwardType == AWARD_CREDITS_ZOMBIE_NOTE)
    {
        mStartButton->SetLabel("[ROLL_CREDITS]");
        mStartButton->mButtonImage = Sexy::IMAGE_CREDITS_PLAYBUTTON;
        mStartButton->mOverImage = NULL;
        mStartButton->mDownImage = NULL;
        mStartButton->mDisabledImage = NULL;
        mStartButton->mOverOverlayImage = NULL;
        mStartButton->SetFont(Sexy::FONT_HOUSEOFTERROR20);
        mStartButton->mColors[ButtonWidget::COLOR_LABEL] = Color(255, 255, 255);
        mStartButton->mColors[ButtonWidget::COLOR_LABEL_HILITE] = Color(213, 159, 43);
        mStartButton->Resize(325, 505, 190, 73);
        mStartButton->mTextOffsetX = 33;
        mStartButton->mTextOffsetY = -2;
        mStartButton->mButtonOffsetX = -2;
        mStartButton->mButtonOffsetY = 8;
        mStartButton->mParentWidget = this;
    }
    else if (mAwardType == AWARD_HELP_ZOMBIENOTE)
    {
        mStartButton->SetLabel("[MAIN_MENU_BUTTON]");
        mMenuButton->mBtnNoDraw = true;
        mMenuButton->mDisabled = true;
    }
    else if (!mApp->IsAdventureMode())
    {
        mStartButton->SetLabel("[MAIN_MENU_BUTTON]");
        mMenuButton->mBtnNoDraw = true;
        mMenuButton->mDisabled = true;
    }
    else if (aLevel == 1 && mApp->HasFinishedAdventure())  // [1051] 原为只判断 aLevel == 1；原版 4061E6 之后还判断 HasFinishedAdventure（4061F5）
    {
        mStartButton->SetLabel("[CONTINUE_BUTTON]");
        mMenuButton->mBtnNoDraw = true;
        mMenuButton->mDisabled = true;
    }
    else if (aLevel == 15)
        mStartButton->SetLabel("[VIEW_ALMANAC_BUTTON]");
    else if (aLevel == 25 || aLevel == 35 || aLevel == 45)
        mStartButton->SetLabel("[CONTINUE_BUTTON]");
    else
        mStartButton->SetLabel("[NEXT_LEVEL_BUTTON]");

    if (mApp->IsFirstTimeAdventureMode() && aLevel == 25 && mApp->IsTrialStageLocked() && !mApp->mPlayerInfo->mHasSeenUpsell)
    {
        mMenuButton->mBtnNoDraw = true;
        mMenuButton->mDisabled = true;
    }

    if (IsPaperNote())
    {
        mApp->mMusic->StopAllMusic();
        mStartButton->mY += 20;
        mApp->PlayFoley(FOLEY_PAPER);
    }
    else
        mApp->mMusic->MakeSureMusicIsPlaying(MUSIC_TUNE_ZEN_GARDEN);
}
AwardScreen::~AwardScreen()  //0x406420 & 0x406440
{
    if (mStartButton) delete mStartButton;
    if (mMenuButton) delete mMenuButton;
}

void AwardScreen::Resize(int theX, int theY, int theWidth, int theHeight)  // 原为 AwardScreen.h 类别里的内联定义：测试版 AwardScreen.cpp 第 176～177 行（406040），紧接在解构式之后；1051 的 4064C0 也排在解构式（406440）之后、DrawBottom（4064D0）之前
{
    Widget::Resize(theX, theY, theWidth, theHeight);
}

bool AwardScreen::IsPaperNote()
{
    if (mAwardType == AWARD_CREDITS_ZOMBIE_NOTE || mAwardType == AWARD_HELP_ZOMBIENOTE)
        return true;

    // [1051] 原为先取 aLevel 再判断 IsAdventureMode()。原版（内联在 AwardScreen::AwardScreen）406346 先比较 mGameMode，40634C jne 之后才读 mLevel（406358）
    if (mApp->IsAdventureMode())
    {
        int aLevel = mApp->mPlayerInfo->GetLevel();
        if (aLevel == 10 || aLevel == 20 || aLevel == 30 || aLevel == 40 || aLevel == 50)
            return true;
    }
    return false;
}












//0x4064D0
// [1051] 标头里原为 static（cdecl：函数结尾 ret，调用端 add esp,10h）。原版 40668E ret 10h——堆叠由被调用函数清，是非静态成员函数
// （this 没有用到，LTCG 不传它，但清堆叠的方式不变）；十个调用点都在 AwardScreen 的成员函数里。结果相同
void AwardScreen::DrawBottom(Graphics* g, const SexyString& theTitle, const SexyString& theAward, const SexyString& theMessage)
{
    g->DrawImage(Sexy::IMAGE_AWARDSCREEN_BACK, 0, 0);

    TodDrawString(g, theTitle, BOARD_WIDTH / 2, 58, Sexy::FONT_DWARVENTODCRAFT24, Color(213, 159, 43), DS_ALIGN_CENTER);

    TodDrawString(g, theAward, BOARD_WIDTH / 2, 326, Sexy::FONT_DWARVENTODCRAFT18YELLOW, Color::White, DS_ALIGN_CENTER);


    TodDrawStringWrapped(g, theMessage, Rect(285, 361, 230, 90), Sexy::FONT_BRIANNETOD16, Color(40, 50, 90), DS_ALIGN_CENTER_VERTICAL_MIDDLE);  // [1051] Y 原为 360
}

void AwardScreen::DrawAwardSeed(Graphics* g)  //0x4066A0  // 名字照测试版 PDB：aAward→seedName、aMessage→seedToolTip
{
    SeedType aSeedType = mApp->GetAwardSeedForLevel(mApp->mPlayerInfo->GetLevel() - 1);
    SexyString seedName = Plant::GetNameString(aSeedType, SEED_NONE);
    SexyString seedToolTip;
    if (mApp->IsTrialStageLocked() && aSeedType >= SEED_SQUASH && aSeedType != SEED_TANGLEKELP)
        seedToolTip = _S("[AVAILABLE_IN_FULL_VERSION]");
    else
        seedToolTip = Plant::GetToolTip(aSeedType);
    DrawBottom(g, _S("[NEW_PLANT]"), seedName, seedToolTip);

    g->SetScale(2, 2, 350, 129);
    DrawSeedPacket(g, 350, 129, aSeedType, SEED_NONE, 0, 255, true, false);
    g->SetScale(1, 1, 0, 0);
}


//0x4068D0
void AwardScreen::Draw(Graphics* g)
{
    g->SetLinearBlend(true);

    int aLevel = mApp->mPlayerInfo->GetLevel();
    if (mAwardType == AWARD_CREDITS_ZOMBIE_NOTE)
    {
        g->SetColor(Color(125, 200, 255, 255));
        g->SetColorizeImages(true);
        g->DrawImage(Sexy::IMAGE_BACKGROUND6BOSS, -900, -400, 2800, 1200);
        g->SetColorizeImages(false);
        g->SetColor(Color(0, 0, 0, 100));  // [1051] 原为 64
        g->FillRect(0, 525, BOARD_WIDTH, BOARD_HEIGHT);
        g->DrawImage(Sexy::IMAGE_ZOMBIE_NOTE, 75, 60);
        g->DrawImage(Sexy::IMAGE_CREDITS_ZOMBIENOTE, 149, 103, 475, 325);
    }
    else if (mAwardType == AWARD_HELP_ZOMBIENOTE)
    {
        g->DrawImage(Sexy::IMAGE_BACKGROUND1, -700, -300, 2800, 1200);
        g->DrawImage(Sexy::IMAGE_ZOMBIE_NOTE, 80, 80);
        g->DrawImage(Sexy::IMAGE_ZOMBIE_NOTE_HELP, 131, 132);
    }
    // 原为 else { if (!IsAdventureMode()) { if (金奖杯) {…} else { if 链; 画奖杯 } } else if (aLevel == 5) … }。测试版 4071D0：
    //        264（上一支的最后一句）→ 266 IsAdventureMode、271（金奖杯那一支的最后一句）→ 273 IsSurvivalMode，中间都只放得下一个 }；
    //        生存那一支的三个叶子各自画奖杯（284/285、289/290）。原版 406BA5、406D72 两份 DrawBottom 的尾巴之后各载入一次 IMAGE_TROPHY_HI_RES：
    //        一条 else if 链，每个叶子各写 DrawBottom 与 DrawImage（逻辑相同）
    else if (!mApp->IsAdventureMode())
    {
        if (mApp->EarnedGoldTrophy())
        {
            DrawBottom(g, _S("[BEAT_GAME_MESSAGE1]"), _S("[GOLD_SUNFLOWER_TROPHY]"), _S("[BEAT_GAME_MESSAGE2]"));
            // Corrected against PvZ 1.0.0.1051 binary: gold trophy uses (325, 65) at 0.6 scale.
            TodDrawImageCelCenterScaledF(g, Sexy::IMAGE_SUNFLOWER_TROPHY, 325, 65, 1, 0.6f, 0.6f);
        }
        // [1051] 原为先选 const char* aMsgChar，最后只写一次 DrawBottom(g, "[GOT_TROPHY]", "[TROPHY]", aMsgChar)。原版 406B06～406D65：
        // 七支各自 push 讯息字串 / call 404450 构造三个暂时字串（例外状态 3～17h 各不相同），相同的尾巴合并到 406BA5／406D72 的 call 4064D0——每支各写一次 DrawBottom
        else if (mApp->IsSurvivalMode())
        {
            int aNumTrophies = mApp->GetNumTrophies(CHALLENGE_PAGE_SURVIVAL);
            if (aNumTrophies <= 7)
            {
                DrawBottom(g, _S("[GOT_TROPHY]"), _S("[TROPHY]"), _S("[YOU_UNLOCKED_A_SURVIVAL]"));
                g->DrawImage(Sexy::IMAGE_TROPHY_HI_RES, BOARD_WIDTH / 2 - Sexy::IMAGE_TROPHY_HI_RES->mWidth / 2, 137);
            }
            else if (aNumTrophies == 10)
            {
                DrawBottom(g, _S("[GOT_TROPHY]"), _S("[TROPHY]"), _S("[YOU_UNLOCKED_ENDLESS_SURVIVAL]"));
                g->DrawImage(Sexy::IMAGE_TROPHY_HI_RES, BOARD_WIDTH / 2 - Sexy::IMAGE_TROPHY_HI_RES->mWidth / 2, 137);
            }
            else
            {
                DrawBottom(g, _S("[GOT_TROPHY]"), _S("[TROPHY]"), _S("[EARN_MORE_TROPHIES_FOR_ENDLESS_SURVIVAL]"));
                g->DrawImage(Sexy::IMAGE_TROPHY_HI_RES, BOARD_WIDTH / 2 - Sexy::IMAGE_TROPHY_HI_RES->mWidth / 2, 137);
            }
        }
        else if (mApp->IsScaryPotterLevel())
        {
            DrawBottom(g, _S("[GOT_TROPHY]"), _S("[TROPHY]"), _S("[UNLOCKED_VASEBREAKER_LEVEL]"));
            g->DrawImage(Sexy::IMAGE_TROPHY_HI_RES, BOARD_WIDTH / 2 - Sexy::IMAGE_TROPHY_HI_RES->mWidth / 2, 137);
        }
        else if (mApp->IsPuzzleMode())
        {
            DrawBottom(g, _S("[GOT_TROPHY]"), _S("[TROPHY]"), _S("[UNLOCKED_I_ZOMBIE_LEVEL]"));
            g->DrawImage(Sexy::IMAGE_TROPHY_HI_RES, BOARD_WIDTH / 2 - Sexy::IMAGE_TROPHY_HI_RES->mWidth / 2, 137);
        }
        else if (mApp->GetNumTrophies(CHALLENGE_PAGE_CHALLENGE) <= 17)
        {
            DrawBottom(g, _S("[GOT_TROPHY]"), _S("[TROPHY]"), _S("[CHALLENGE_UNLOCKED]"));
            g->DrawImage(Sexy::IMAGE_TROPHY_HI_RES, BOARD_WIDTH / 2 - Sexy::IMAGE_TROPHY_HI_RES->mWidth / 2, 137);
        }
        else
        {
            DrawBottom(g, _S("[GOT_TROPHY]"), _S("[TROPHY]"), _S("[GET_MORE_TROPHIES]"));
            g->DrawImage(Sexy::IMAGE_TROPHY_HI_RES, BOARD_WIDTH / 2 - Sexy::IMAGE_TROPHY_HI_RES->mWidth / 2, 137);
        }
    }
    else if (aLevel == 5)
    {
        DrawBottom(g, _S("[GOT_SHOVEL]"), _S("[SHOVEL]"), _S("[SHOVEL_DESCRIPTION]"));
        g->DrawImage(Sexy::IMAGE_SHOVEL_HI_RES, BOARD_WIDTH / 2 - Sexy::IMAGE_SHOVEL_HI_RES->mWidth / 2, 137);
    }
    else if (aLevel == 10)
    {
        g->DrawImage(Sexy::IMAGE_BACKGROUND1, -700, -300, 2800, 1200);
        g->DrawImage(Sexy::IMAGE_ZOMBIE_NOTE, 80, 80);
        g->DrawImage(Sexy::IMAGE_ZOMBIE_NOTE1, 131, 132);
        TodDrawString(g, _S("[FOUND_NOTE]"), BOARD_WIDTH / 2, 70, Sexy::FONT_DWARVENTODCRAFT24, Color(255, 200, 0, 255), DS_ALIGN_CENTER);
    }
    else if (aLevel == 15)
    {
        DrawBottom(g, _S("[FOUND_SUBURBAN_ALMANAC]"), _S("[SUBURBAN_ALMANAC]"), _S("[SUBURBAN_ALMANAC_DESCRIPTION]"));
        g->DrawImage(Sexy::IMAGE_ALMANAC, BOARD_WIDTH / 2 - Sexy::IMAGE_ALMANAC->mWidth / 2, 160);
    }
    else if (aLevel == 20)
    {
        g->DrawImage(Sexy::IMAGE_BACKGROUND2, -700, -300, 2800, 1200);
        g->DrawImage(Sexy::IMAGE_ZOMBIE_NOTE, 80, 80);
        g->DrawImage(Sexy::IMAGE_ZOMBIE_NOTE2, 133, 127);
        TodDrawString(g, _S("[FOUND_NOTE]"), BOARD_WIDTH / 2, 70, Sexy::FONT_DWARVENTODCRAFT24, Color(255, 200, 0, 255), DS_ALIGN_CENTER);
    }
    else if (aLevel == 25)
    {
        DrawBottom(g, _S("[FOUND_KEYS]"), _S("[KEYS]"), _S("[KEYS_DESCRIPTION]"));
        g->DrawImage(Sexy::IMAGE_CARKEYS, BOARD_WIDTH / 2 - Sexy::IMAGE_CARKEYS->mWidth / 2, 160);
    }
    else if (aLevel == 30)
    {
        g->DrawImage(Sexy::IMAGE_BACKGROUND1, -700, -300, 2800, 1200);
        g->DrawImage(Sexy::IMAGE_ZOMBIE_NOTE, 80, 80);
        g->DrawImage(Sexy::IMAGE_ZOMBIE_NOTE3, 120, 117);
        TodDrawString(g, _S("[FOUND_NOTE]"), BOARD_WIDTH / 2, 70, Sexy::FONT_DWARVENTODCRAFT24, Color(255, 200, 0, 255), DS_ALIGN_CENTER);
    }
    else if (aLevel == 35)
    {
        DrawBottom(g, _S("[FOUND_TACO]"), _S("[TACO]"), _S("[TACO_DESCRIPTION]"));
        g->DrawImage(Sexy::IMAGE_TACO, BOARD_WIDTH / 2 - Sexy::IMAGE_TACO->mWidth / 2, 160);
    }
    else if (aLevel == 40)
    {
        g->DrawImage(Sexy::IMAGE_BACKGROUND2, -700, -300, 2800, 1200);
        g->DrawImage(Sexy::IMAGE_ZOMBIE_NOTE, 80, 80);
        g->DrawImage(Sexy::IMAGE_ZOMBIE_NOTE4, 102, 117);
        TodDrawString(g, _S("[FOUND_NOTE]"), BOARD_WIDTH / 2, 70, Sexy::FONT_DWARVENTODCRAFT24, Color(255, 200, 0, 255), DS_ALIGN_CENTER);
    }
    else if (aLevel == 45)
    {
        DrawBottom(g, _S("[FOUND_WATERING_CAN]"), _S("[WATERING_CAN]"), _S("[WATERING_CAN_DESCRIPTION]"));
        g->DrawImage(Sexy::IMAGE_WATERINGCAN, BOARD_WIDTH / 2 - Sexy::IMAGE_WATERINGCAN->mWidth / 2, 160);
    }
    else if (aLevel == 50)
    {
        g->DrawImage(Sexy::IMAGE_BACKGROUND1, -700, -300, 2800, 1200);
        g->DrawImage(Sexy::IMAGE_ZOMBIE_NOTE, 80, 80);
        g->DrawImage(Sexy::IMAGE_ZOMBIE_FINAL_NOTE, 114, 138);
        TodDrawString(g, _S("[FOUND_NOTE]"), BOARD_WIDTH / 2, 70, Sexy::FONT_DWARVENTODCRAFT24, Color(255, 200, 0, 255), DS_ALIGN_CENTER);
    }
    else if (aLevel == 1 && mApp->HasFinishedAdventure())
    {
        DrawBottom(g, _S("[WIN_MESSAGE1]"), _S("[SILVER_SUNFLOWER_TROPHY]"), _S("[WIN_MESSAGE2]"));
        TodDrawImageCelCenterScaledF(g, Sexy::IMAGE_SUNFLOWER_TROPHY, 325, 65, 0, 0.7f, 0.7f);
    }
    else
    {
        DrawAwardSeed(g);
    }

    mStartButton->Draw(g);
    mMenuButton->Draw(g);

    int aFadeInAlpha = TodAnimateCurve(180, 0, mFadeInCounter, 255, 0, CURVE_LINEAR);
    // 原为一句 g->SetColor(IsPaperNote() ? Color(…) : Color(…))。测试版 4071D0：404 判断、406 与 410 两支各自 push、共用 406 的 call Color／SetColor；
    //        原版 407649 lea eax,[esp+1Ch]、40765C lea eax,[esp+38h] 两个不同的暂时物件，再共用 407660 的 call：if／else 各写一句（结果相同）
    if (IsPaperNote())
    {
        g->SetColor(Color(0, 0, 0, aFadeInAlpha));
    }
    else
    {
        g->SetColor(Color(255, 255, 255, aFadeInAlpha));
    }
    g->FillRect(0, 0, BOARD_WIDTH, BOARD_HEIGHT);
}


//0x4076A0
void AwardScreen::Update()
{
    Widget::Update();

    if (mApp->GetDialogCount() > 0) return;





    mStartButton->Update();
    mMenuButton->Update();

    // [1051] 原为 mApp->SetCursor(… || … ? CURSOR_HAND : CURSOR_POINTER);。原版选单按钮的三个判断都跳到 407711 xor eax,eax、最后一个判断之后直落 40770A mov eax,1
    //        （开始按钮通过时 4076ED je 40770A）：先记进 bool 再 if／else（|| 直接写在条件或 ?: 里时 1 那一支在后）。测试版两个判断各占一行（431、435）：if／else if 各自赋值也编成相同的机器码
    bool aShowHand = mStartButton->IsMouseOver() || mMenuButton->IsMouseOver();
    if (aShowHand)









        mApp->SetCursor(CURSOR_HAND);

    else
    {
        mApp->SetCursor(CURSOR_POINTER);
    }

    MarkDirty();

    if (mFadeInCounter > 0)
    {
        mFadeInCounter--;
    }
























}

void AwardScreen::AddedToManager(WidgetManager* theWidgetManager)  // 下面两个原为 AwardScreen.h 类别里的内联定义：测试版 AwardScreen.cpp 第 482～483、487～488 行（4060D0、4060E0），在 Update 之后；1051 的 407740、407750 也排在 Update（4076A0）之后、KeyChar（407760）之前
{
    Widget::AddedToManager(theWidgetManager);
}

void AwardScreen::RemovedFromManager(WidgetManager* theWidgetManager)
{
    Widget::RemovedFromManager(theWidgetManager);
}

LevelStats::LevelStats()  // 原为 LawnApp.h 里的 inline：测试版 AwardScreen.cpp 第 492～499 行，在 KeyChar 之前
{
    Reset();
}

void LevelStats::Reset()
{
    mUnusedLawnMowers = 0;
}

void AwardScreen::KeyChar(char theChar)  //0x407760
{
    if (theChar == ' ' || theChar == '\r' || theChar == '\u001B')
    {
        StartButtonPressed();
    }
#if defined(_DEBUG) || defined(BETA_BUILD)  // 测试版 406500 的除错键
    if (!mApp->mDebugKeysEnabled)
    {
        return;
    }

    TodTraceAndLog("Award cheat key '%c'", theChar);

    if (theChar == '0')
    {
        mApp->mPlayerInfo->AddCoins(50000);
        mApp->PlaySample(Sexy::SOUND_BUTTONCLICK);
    }

    if (theChar == '$')
    {
        mApp->mPlayerInfo->AddCoins(100);
        mApp->PlaySample(Sexy::SOUND_BUTTONCLICK);
    }
#endif
}
void AwardScreen::StartButtonPressed()  //0x407780
{
    if (mApp->GetDialog(DIALOG_STORE))
        return;
    
    if (mAwardType == AWARD_CREDITS_ZOMBIE_NOTE)
    {
        mApp->KillAwardScreen();
        mApp->ShowCreditScreen();
    }
    else if (mAwardType == AWARD_HELP_ZOMBIENOTE)
    {
        mApp->KillAwardScreen();
        mApp->ShowGameSelector();
    }
    else if (mApp->IsSurvivalMode())
    {
        mApp->KillAwardScreen();
        mApp->ShowChallengeScreen(CHALLENGE_PAGE_SURVIVAL);
    }
    else if (mApp->IsPuzzleMode())
    {
        mApp->KillAwardScreen();
        mApp->ShowChallengeScreen(CHALLENGE_PAGE_PUZZLE);
    }
    else if (mApp->IsChallengeMode())
    {
        mApp->KillAwardScreen();
        mApp->ShowChallengeScreen(CHALLENGE_PAGE_CHALLENGE);
    }
    else
    {
        int aLevel = mApp->mPlayerInfo->GetLevel();
        if (aLevel == 1)
        {
            // [1051] 原为先 KillAwardScreen() 再判断。原版 407863 call HasFinishedAdventure 在前，成立时 407870 call KillAwardScreen、
            //        40787C call ShowAwardScreen；不成立时 40786A je 407998（和函数末尾共用的 KillAwardScreen＋PreNewGame）。
            //        KillAwardScreen 不改 mPlayerInfo，结果相同。不成立时落到下面和其他关卡共用的结尾（原为各自在 else 里写一次）
            if (mApp->HasFinishedAdventure())
            {
                mApp->KillAwardScreen();
                mApp->ShowAwardScreen(AWARD_CREDITS_ZOMBIE_NOTE);
                return;
            }
        }
        else
        {
            if (aLevel == 15)
            {
                mApp->DoAlmanacDialog()->WaitForResult();
            }
            else if (aLevel == 25)
            {
                StoreScreen* aStore = mApp->ShowStoreScreen();
                aStore->SetupForIntro(301);
                aStore->WaitForResult(true);

                if (aStore->mPurchasedFullVersion)
                {
                    mApp->KillAwardScreen();
                    mApp->ShowGameSelector();
                    return;
                }
                if (mApp->IsTrialStageLocked())
                {
                    mApp->KillAwardScreen();
                    mApp->PreNewGame(GAMEMODE_UPSELL, false);
                    if (!mApp->mPlayerInfo->mHasSeenUpsell)
                    {
                        mApp->mBoard->mMenuButton->mBtnNoDraw = true;  // [1051] 原为 mStoreButton
                        mApp->mPlayerInfo->mHasSeenUpsell = true;
                    }
                    return;
                }
            }
            else if (aLevel == 35)
            {
                StoreScreen* aStore = mApp->ShowStoreScreen();
                aStore->SetupForIntro(601);
                aStore->WaitForResult(true);
            }
            else if (aLevel == 42)
            {
                StoreScreen* aStore = mApp->ShowStoreScreen();
                aStore->SetupForIntro(3100);
                aStore->WaitForResult(true);
            }
            else if (aLevel == 45)
            {
                mApp->KillAwardScreen();
                mApp->PreNewGame(GAMEMODE_CHALLENGE_ZEN_GARDEN, false);
                mApp->mZenGarden->SetupForZenTutorial();
                return;
            }
        }

        mApp->KillAwardScreen();
        mApp->PreNewGame(GAMEMODE_ADVENTURE, false);
    }
}
void AwardScreen::MouseDown(int x, int y, int theClickCount)  //0x4079F0
{
    // [1051] 原为 if (theClickCount == 1 && (A || B)) PlaySample;。原版 407A2A 第一个 PlaySample 之后落到 407A2C 再判断 mMenuButton，
    // 407A5B 第二个 PlaySample：两个各自独立的 if
    if (theClickCount == 1)
    {
        if (mStartButton->IsMouseOver())
            mApp->PlaySample(Sexy::SOUND_TAP);
        if (mMenuButton->IsMouseOver())
            mApp->PlaySample(Sexy::SOUND_TAP);
    }
}

void AwardScreen::MouseUp(int x, int y, int theClickCount)  //0x407A70
{
    if (theClickCount == 1)
    {
        if (mStartButton->IsMouseOver())
            StartButtonPressed();
        if (mMenuButton->IsMouseOver())
        {
            mApp->KillAwardScreen();
            mApp->ShowGameSelector();
        }
    }
}
