#ifndef __CHALLENGESCREEN_H__
#define __CHALLENGESCREEN_H__

#include "../../ConstEnums.h"
#include "../../SexyAppFramework/Dialog.h"
using namespace Sexy;

const int NUM_CHALLENGE_MODES = (int)GameMode::NUM_GAME_MODES - 1;  // a macro in the upstream; 'const int' NUM_CHALLENGE_MODES in the beta's PDB. Same expression: the beta's value is 70 because its GameMode enum lacks GAMEMODE_UPSELL and GAMEMODE_INTRO; here it is 72, the row count of 1051's challenge table
const int NUM_TROPHIES_SURVIVAL = 10;
const int NUM_TROPHIES_CHALLENGE = 20;
const int NUM_TROPHIES_PUZZLE = 18;

class LawnApp;
class ToolTipWidget;
class NewLawnButton;
class ChallengeScreen : public Widget, public ButtonListener
{
private:
    enum
    {
        ChallengeScreen_Back = 100,
        ChallengeScreen_Mode = 200,
        ChallengeScreen_Page = 300
    };

public:
    NewLawnButton*              mBackButton;                                //+0x8C
    ButtonWidget*               mPageButton[MAX_CHALLANGE_PAGES];           //+0x90
    ButtonWidget*               mChallengeButton[NUM_CHALLENGE_MODES];     //+0xA0
    LawnApp*                    mApp;                                       //+0x1C0
    ToolTipWidget*              mToolTip;                                   //+0x1C4
    ChallengePage               mPageIndex;                                 //+0x1C8
    bool                        mCheatEnableChallenges;                     //+0x1CC
    UnlockingState              mUnlockState;                               //+0x1D0
    int                         mUnlockStateCounter;                        //+0x1D4
    int                         mUnlockChallengeIndex;                      //+0x1D8
    float                       mLockShakeX;                                //+0x1DC
    float                       mLockShakeY;                                //+0x1E0

public:
    ChallengeScreen(LawnApp* theApp, ChallengePage thePage);
    virtual ~ChallengeScreen();
    void                        SetUnlockChallengeIndex(ChallengePage thePage, bool aIsIZombie = false);
    int                         MoreTrophiesNeeded(int aChallengeIndex);
    /*inline*/ bool             ShowPageButtons();
    void                        UpdateButtons();
    int                         AccomplishmentsNeeded(int aChallengeIndex);
    void                        DrawButton(Graphics* g, int aChallengeIndex);
    virtual void                Draw(Graphics* g);
    virtual void                Update();
    virtual void                AddedToManager(WidgetManager* theWidgetManager);
    virtual void                RemovedFromManager(WidgetManager* theWidgetManager);
    virtual void                ButtonPress(int theId);
    virtual void                ButtonDepress(int theId);
    void                        UpdateToolTip();
    virtual void                KeyChar(char theChar);

    /*inline*/ bool             IsScaryPotterLevel(GameMode theGameMode);
    /*inline*/ bool             IsIZombieLevel(GameMode theGameMode);
};

class ChallengeDefinition
{
public:
    GameMode                    mChallengeMode;
    int                         mChallengeIconIndex;
    ChallengePage               mPage;
    int                         mRow;
    int                         mCol;
    const SexyChar*             mChallengeName;
};
extern ChallengeDefinition gChallengeDefs[NUM_CHALLENGE_MODES];

const ChallengeDefinition& GetChallengeDefinition(int theChallengeMode);  // ChallengeDefinition& in the upstream; beta 42D8A0 returns const& (see ChallengeScreen.cpp)
bool ChallengeModeRecordsTime(GameMode theGameMode);  // not in the upstream: beta 42D940 (ChallengeScreen.obj) has this standalone function (see ChallengeScreen.cpp)

#endif