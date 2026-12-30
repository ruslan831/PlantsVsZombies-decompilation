#include "Precompile.h"  //  成段的空行、行尾的说明和档尾的附录是为了让语句大多落在测试版 0.9.9.1029 行号表的行上。增删行数不影响 1051。
#include "../Board.h"
#include "../Zombie.h"
#include "GameButton.h"
#include "../../LawnApp.h"
#include "ContinueDialog.h"
#include "../../Resources.h"
#include "../../Sexy.TodLib/TodFoley.h"
#include "../../Sexy.TodLib/TodStringFile.h"
#include "../../SexyAppFramework/memmgr.h"  // 测试版这个单元的来源档清单有 memmgr.h；位置是推测的（放在引入区最后）









//0x4330D0
ContinueDialog::ContinueDialog(LawnApp* theApp) : LawnDialog(
	theApp,
	NULL,
	Dialogs::DIALOG_CONTINUE, 
	true, 
	_S("CONTINUE GAME?"),  // [1051] 原为 [CONTINUE_GAME_HEADER]；原版与测试版的这几句都是写死的英文
	_S(""),
	_S("CANCEL"),  // [1051] 原为 [DIALOG_BUTTON_CANCEL]
	Dialog::BUTTONS_FOOTER)
{
    if (theApp->IsAdventureMode())
    {
        mDialogLines = _S("Do you want to continue your current game or restart the level?");  // [1051] 原为 TodStringTranslate(_S("[CONTINUE_GAME_OR_RESTART]"))
        mContinueButton = MakeButton(ContinueDialog::ContinueDialog_Continue, this, _S("Continue"));  // [1051] 原为 [CONTINUE_BUTTON]
        mNewGameButton = MakeButton(ContinueDialog::ContinueDialog_NewGame, this, _S("Restart Level"));  // [1051] 原为 [RESTART_BUTTON]
    }
    else
    {
        mDialogLines = _S("Do you want to continue your current game or start a new game?");  // [1051] 原为 TodStringTranslate(_S("[CONTINUE_GAME]"))
        mContinueButton = MakeButton(ContinueDialog::ContinueDialog_Continue, this, _S("Continue"));  // [1051] 原为 [CONTINUE_BUTTON]
        mNewGameButton = MakeButton(ContinueDialog::ContinueDialog_NewGame, this, _S("New Game"));  // [1051] 原为 [NEW_GAME_BUTTON]
    }

    mTallBottom = true;
    CalcSize(10, 60);
}

ContinueDialog::~ContinueDialog()  //0x4333D0、0x4333F0
{
    delete mContinueButton;
    delete mNewGameButton;
}

int ContinueDialog::GetPreferredHeight(int theWidth)  //0x433470
{
    int aHeight = LawnDialog::GetPreferredHeight(theWidth);
    return aHeight + 40;


}

void ContinueDialog::Resize(int theX, int theY, int theWidth, int theHeight)  //0x433480
{
    LawnDialog::Resize(theX, theY, theWidth, theHeight);

    int aBtnWidth = IMAGE_BUTTON_LEFT->mWidth + IMAGE_BUTTON_MIDDLE->mWidth * 3 + IMAGE_BUTTON_RIGHT->mWidth;
    int aBtnHeight = mLawnYesButton->mHeight;


    mContinueButton->Resize(mLawnYesButton->mX - 20, mLawnYesButton->mY - aBtnHeight, aBtnWidth, aBtnHeight);  // 说明见档尾（ContinueDialog::Resize）
    mNewGameButton->Resize(mLawnYesButton->mX + mLawnYesButton->mWidth - aBtnWidth + 20, mContinueButton->mY, aBtnWidth, aBtnHeight);
}

void ContinueDialog::AddedToManager(WidgetManager* theWidgetManager)  //0x433520
{
    LawnDialog::AddedToManager(theWidgetManager);
    AddWidget(mContinueButton);
    AddWidget(mNewGameButton);
}

void ContinueDialog::RemovedFromManager(WidgetManager* theWidgetManager)  //0x433590
{
    LawnDialog::RemovedFromManager(theWidgetManager);
    RemoveWidget(mContinueButton);
    RemoveWidget(mNewGameButton);
}

void ContinueDialog::RestartLoopingSounds()  //0x4335D0
{

    if (mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_RAINING_SEEDS || mApp->IsStormyNightLevel())
    {
        mApp->PlayFoley(FoleyType::FOLEY_RAIN);
    }

    for (Zombie* aZombie = NULL; mApp->mBoard->IterateZombies(aZombie); )
    {
        if (aZombie->mPlayingSong)
        {
            aZombie->mPlayingSong = false;  // [1051] 原版先清旗标，StartZombieSound 才会真的重播
            aZombie->StartZombieSound();
        }
    }
}

void ContinueDialog::ButtonDepress(int theId)  //0x4336C0
{
    if (theId == ContinueDialog::ContinueDialog_Continue)
    {

        if (mApp->mBoard->mNextSurvivalStageCounter != 1)
        {
            std::string aFileName = GetSavedGameName(mApp->mGameMode, mApp->mPlayerInfo->mId);
            mApp->EraseFile(aFileName);
        }

        RestartLoopingSounds();

        mApp->KillDialog(mId);
    }
    else if (theId == ContinueDialog::ContinueDialog_NewGame)
    {
        if (mApp->IsAdventureMode())
        {
            LawnDialog* aDialog = (LawnDialog*)mApp->DoDialog(Dialogs::DIALOG_RESTARTCONFIRM, true, _S("Restart Level?"), _S("Are you sure that you want to restart the level?"), _S(""), Dialog::BUTTONS_OK_CANCEL);  // [1051] 原为 [RESTART_LEVEL_HEADER]  // [1051] 原为 [RESTART_LEVEL]
            aDialog->mLawnYesButton->mLabel = TodStringTranslate(_S("[RESTART_BUTTON]"));
        }  //aDialog->CalcSize(0, 0);
        else
        {
            LawnDialog* aDialog = (LawnDialog*)mApp->DoDialog(Dialogs::DIALOG_RESTARTCONFIRM, true, _S("New Game?"), _S("Are you sure that you want to start a new game?"), _S(""), Dialog::BUTTONS_OK_CANCEL);  // [1051] 原为 [NEW_GAME_HEADER]  // [1051] 原为 [NEW_GAME]
            aDialog->mLawnYesButton->mLabel = TodStringTranslate(_S("[NEW_GAME_BUTTON]"));
        }  //aDialog->CalcSize(0, 0);
    }
    else
    {


        mApp->KillDialog(mId);

        if (mApp->IsAdventureMode())
        {
            mApp->ShowGameSelector();
        }
        else if (mApp->IsSurvivalMode())
        {
            mApp->KillBoard();
            mApp->ShowChallengeScreen(ChallengePage::CHALLENGE_PAGE_SURVIVAL);
        }
        else if (mApp->IsPuzzleMode())
        {
            mApp->KillBoard();
            mApp->ShowChallengeScreen(ChallengePage::CHALLENGE_PAGE_PUZZLE);
        }
        else
        {
            mApp->KillBoard();
            mApp->ShowChallengeScreen(ChallengePage::CHALLENGE_PAGE_CHALLENGE);
        }
    }

}

// ======== 档尾的说明 ========
// 正文的行大多照测试版的行号表排，有些地方没有空行可放说明：那些说明写在这里，按函数分段，
// 正文原处的行尾有记号。
//
// ---- ContinueDialog::Resize ----
    /*
    int aContinueX = mLawnYesButton->mX - 20;
    int aNewGameX = mLawnYesButton->mX + mLawnYesButton->mWidth - aBtnWidth + 24;
    while (aContinueX + aBtnWidth > aNewGameX)
    {
        aContinueX -= 20;
        aNewGameX += 20;
    }
    mContinueButton->Resize(aContinueX, mLawnYesButton->mY - aBtnHeight - 2, aBtnWidth, aBtnHeight);
    mNewGameButton->Resize(aNewGameX, mContinueButton->mY, aBtnWidth, aBtnHeight);
    mLawnYesButton->Resize(theWidth / 2 - aBtnWidth / 2, mLawnYesButton->mY, aBtnWidth, aBtnHeight);
    */
