#include "Precompile.h"   
#include <time.h>
#include "ZenGarden.h"
#include "BoardInclude.h"
#include "System/Music.h"
#include "System/SaveGame.h"
#include "Widget/LawnDialog.h"
#include "System/PlayerInfo.h"
#include "System/PoolEffect.h"
#include "System/PopDRMComm.h"
#include "System/TypingCheck.h"
#include "Widget/StoreScreen.h"
#include "Widget/AwardScreen.h"
#include "../Sexy.TodLib/Trail.h"
#include "Widget/ChallengeScreen.h"
#include "../Sexy.TodLib/TodFoley.h"
#include "Widget/SeedChooserScreen.h"
#include "../Sexy.TodLib/Attachment.h"
#include "../Sexy.TodLib/Reanimator.h"
#include "../SexyAppFramework/Dialog.h"
#include "../SexyAppFramework/MTRand.h"
#include "../Sexy.TodLib/TodParticle.h"
#include "../SexyAppFramework/SysFont.h"
#include "../Sexy.TodLib/EffectSystem.h"
#include "../Sexy.TodLib/TodStringFile.h"
#include "../SexyAppFramework/ImageFont.h"
#include "../SexyAppFramework/BassLoader.h"
#include "../SexyAppFramework/SoundManager.h"
#include "../SexyAppFramework/ButtonWidget.h"
#include "../SexyAppFramework/WidgetManager.h"
#include "../SexyAppFramework/SoundInstance.h"
#define SEXY_PERF_ENABLED
#include "../SexyAppFramework/PerfTimer.h"
#include "../SexyAppFramework/memmgr.h"  // 测试版这个单元的来源档清单有 memmgr.h；位置是推测的（放在引入区最后）
const int ROOF_SLOPE_PER_ROW = 20;
const int LAWN_MOWER_COIN_START = 200;
const int LAWN_MOWER_COIN_DELAY = 40;
const int LAWN_MOWER_COIN_END = 150;
const int BOARD_SHAKE_TIME = 12;
const int STORE_BUTTON_LEFT = 678;
bool gShownMoreSunTutorial = false;  //#define SEXY_MEMTRACE #include "../SexyAppFramework/memmgr.h"
int gZombieWaves[NUM_LEVELS] = {  //0x6A34E8  // 说明见档尾（gZombieWaves）
	4,  6,  8,  10, 8,  10, 20, 10, 20, 20,
	10, 20, 10, 20, 10, 10, 20, 10, 20, 20,
	10, 20, 20, 30, 20, 20, 30, 20, 30, 30,
	10, 20, 10, 20, 20, 10, 20, 10, 20, 20,
	10, 20, 20, 30, 20, 20, 30, 20, 30, 30,
};
ZombieAllowedLevels gZombieAllowedLevels[NUM_ZOMBIE_TYPES] = {  //0x6A35B0  // 每项排成五行（排法是选的）：测试版 Board::Board 从第 170 行开始，每项七行以上时光是这张表就放不下
	{ ZOMBIE_NORMAL, { 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
		1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
		1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
		1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
		1, 1, 1, 1, 1, 1, 1, 1, 1, 1, } },
	{ ZOMBIE_FLAG, { 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
		1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
		1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
		1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
		1, 1, 1, 1, 1, 1, 1, 1, 1, 1, } },
	{ ZOMBIE_TRAFFIC_CONE, { 0, 0, 1, 1, 1, 1, 1, 1, 1, 1,
		0, 1, 1, 1, 1, 1, 1, 1, 1, 1,
		1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
		1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
		1, 1, 1, 1, 1, 1, 1, 1, 1, 1, } },
	{ ZOMBIE_POLEVAULTER, { 0, 0, 0, 0, 0, 1, 1, 0, 1, 1,
		0, 0, 0, 1, 1, 0, 0, 0, 0, 0,
		0, 0, 0, 1, 0, 0, 0, 0, 1, 0,
		0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
		0, 1, 0, 0, 0, 0, 0, 0, 0, 0, } },
	{ ZOMBIE_PAIL, { 0, 0, 0, 0, 0, 0, 0, 1, 1, 1,
		0, 1, 0, 0, 1, 0, 0, 0, 0, 0,
		0, 1, 0, 1, 0, 0, 1, 0, 1, 1,
		0, 0, 0, 0, 0, 0, 1, 0, 1, 1,
		0, 1, 0, 0, 1, 0, 0, 0, 1, 1, } },
	{ ZOMBIE_NEWSPAPER, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
		1, 1, 0, 0, 1, 0, 0, 0, 0, 0,
		0, 1, 0, 1, 0, 0, 0, 0, 0, 0,
		0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
		0, 0, 0, 0, 0, 0, 0, 0, 0, 0, } },
	{ ZOMBIE_DOOR, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
		0, 0, 1, 1, 0, 0, 1, 0, 1, 1,
		0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
		0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
		0, 0, 0, 0, 0, 0, 0, 0, 0, 0, } },
	{ ZOMBIE_FOOTBALL, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
		0, 0, 0, 0, 0, 1, 1, 0, 0, 1,
		0, 1, 0, 0, 1, 0, 0, 0, 0, 0,
		0, 1, 0, 0, 0, 0, 0, 0, 0, 0,
		0, 0, 0, 1, 0, 0, 0, 0, 0, 0, } },
	{ ZOMBIE_DANCER, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
		0, 0, 0, 0, 0, 0, 0, 1, 1, 1,
		0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
		0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
		0, 0, 0, 0, 0, 0, 0, 0, 0, 0, } },
	{ ZOMBIE_BACKUP_DANCER, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
		0, 0, 0, 0, 0, 0, 0, 1, 1, 1,
		0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
		0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
		0, 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
	{ ZOMBIE_DUCKY_TUBE, { 0 } },
	{ ZOMBIE_SNORKEL, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
		0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
		0, 0, 1, 1, 1, 0, 1, 0, 0, 1,
		0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
		0, 0, 0, 0, 0, 0, 0, 0, 0, 0, } },
	{ ZOMBIE_ZAMBONI, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
		0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
		0, 0, 0, 0, 0, 1, 1, 0, 1, 1,
		0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
		0, 0, 0, 0, 0, 0, 0, 0, 0, 0, } },
	{ ZOMBIE_BOBSLED, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
		0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
		0, 0, 0, 0, 0, 1, 1, 0, 1, 1,
		0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
		0, 0, 0, 0, 0, 0, 0, 0, 0, 0, } },
	{ ZOMBIE_DOLPHIN_RIDER, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
		0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
		0, 0, 0, 0, 0, 0, 0, 1, 1, 1,
		0, 0, 0, 1, 0, 0, 0, 0, 0, 0,
		0, 0, 0, 0, 0, 0, 0, 0, 0, 0, } },
	{ ZOMBIE_JACK_IN_THE_BOX, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
		0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
		0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
		1, 1, 0, 0, 0, 0, 1, 0, 0, 1,
		0, 0, 0, 0, 0, 0, 0, 0, 1, 1, } },
	{ ZOMBIE_BALLOON, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
		0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
		0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
		0, 0, 1, 1, 0, 0, 0, 0, 1, 1,
		0, 0, 0, 0, 0, 0, 0, 0, 0, 0, } },
	{ ZOMBIE_DIGGER, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
		0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
		0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
		0, 0, 0, 0, 0, 1, 1, 0, 0, 1,
		0, 0, 0, 0, 0, 0, 0, 0, 0, 0, } },
	{ ZOMBIE_POGO, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
		0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
		0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
		0, 0, 0, 0, 0, 0, 0, 1, 1, 1,
		0, 0, 0, 1, 0, 0, 0, 0, 0, 0, } },
	{ ZOMBIE_YETI, {0} },
	{ ZOMBIE_BUNGEE, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
		0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
		0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
		0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
		1, 1, 0, 0, 0, 0, 1, 0, 1, 1, } },
	{ ZOMBIE_LADDER, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
		0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
		0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
		0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
		0, 0, 1, 1, 1, 0, 1, 0, 1, 1, } },
	{ ZOMBIE_CATAPULT, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
		0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
		0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
		0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
		0, 0, 0, 0, 0, 1, 1, 0, 1, 1, } },
	{ ZOMBIE_GARGANTUAR, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
		0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
		0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
		0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
		0, 0, 0, 0, 0, 0, 0, 1, 1, 1, } },
	{ ZOMBIE_IMP, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
		0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
		0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
		0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
		0, 0, 0, 0, 0, 0, 0, 1, 1, 1, } },
	{ ZOMBIE_BOSS, {0} }, { ZOMBIE_PEA_HEAD, {0} }, { ZOMBIE_WALLNUT_HEAD, {0} }, { ZOMBIE_JALAPENO_HEAD, {0} },
	{ ZOMBIE_GATLING_HEAD, {0} }, { ZOMBIE_SQUASH_HEAD, {0} }, { ZOMBIE_TALLNUT_HEAD, {0} }, { ZOMBIE_REDEYE_GARGANTUAR, {0} },
};
Board::Board(LawnApp* theApp)  //0x407B50
{
	mApp = theApp;
	mApp->mBoard = this;
	//TodHesitationTrace("preboard");  // [1051] 原版没有这个调用（字串不在 exe 里）

	mZombies.DataArrayInitialize(1024U, "zombies");
	mPlants.DataArrayInitialize(1024U, "plants");
	mProjectiles.DataArrayInitialize(1024U, "projectiles");
	mCoins.DataArrayInitialize(1024U, "coins");
	mLawnMowers.DataArrayInitialize(32U, "lawnmowers");
	mGridItems.DataArrayInitialize(128U, "griditems");
	//TodHesitationTrace("board dataarrays");  // [1051] 原版没有这个调用（字串不在 exe 里）

	mApp->mEffectSystem->EffectSystemFreeAll();
	mBoardRandSeed = mApp->mAppRandSeed;
	if (mApp->IsSurvivalMode())
	{
		mBoardRandSeed = Rand();
	}
	mCoinBankFadeCount = 0;
	mLevel = 0;
	mCursorObject = new CursorObject();
	mCursorPreview = new CursorPreview();
	mSeedBank = new SeedBank();
	mCutScene = new CutScene();
	mSpecialGraveStoneX = -1;
	mSpecialGraveStoneY = -1;
	for (int i = 0; i < GRIDSIZEX; i++)
	{
		for (int j = 0; j < MAX_GRIDSIZEY; j++)
		{
			mGridSquareType[i][j] = GridSquareType::GRIDSQUARE_GRASS;
			mGridCelLook[i][j] = Rand(20);
			mGridCelOffset[i][j][0] = Rand(10) - 5;
			mGridCelOffset[i][j][1] = Rand(10) - 5;
		}

		for (int k = 0; k < MAX_GRIDSIZEY + 1; k++)
		{
			mGridCelFog[i][k] = 0;
		}
	}
	mFogOffset = 0.0f;
	mSunCountDown = 0;
	mShakeCounter = 0;
	mShakeAmountX = 0;
	mShakeAmountY = 0;
	mPaused = false;
	mLevelAwardSpawned = false;
	mFlagRaiseCounter = 0;
	mIceTrapCounter = 0;
	mLevelComplete = false;
	mBoardFadeOutCounter = -1;
	mNextSurvivalStageCounter = 0;
	mScoreNextMowerCounter = 0;
	mProgressMeterWidth = 0;
	mPoolSparklyParticleID = ParticleSystemID::PARTICLESYSTEMID_NULL;
	mFogBlownCountDown = 0;
	mFwooshCountDown = 0;
	mTimeStopCounter = 0;
	mCobCannonCursorDelayCounter = 0;
	mCobCannonMouseX = 0;
	mCobCannonMouseY = 0;
	mDroppedFirstCoin = false;
	mBonusLawnMowersRemaining = 0;
	mEnableGraveStones = false;
	mHelpIndex = AdviceType::ADVICE_NONE;
	mEffectCounter = 0;
	mDrawCount = 0;
	mRiseFromGraveCounter = 0;
	mFinalWaveSoundCounter = 0;
	mKilledYeti = false;
	mTriggeredLawnMowers = 0;
	mPlayTimeActiveLevel = 0;
	mPlayTimeInactiveLevel = 0;
	mMaxSunPlants = 0;
	mStartDrawTime = 0;
	mIntervalDrawTime = 0;
	mIntervalDrawCountStart = 0;
	mPreloadTime = 0;
	mGameID = _time32(NULL);
	mMinFPS = 1000.0f;
	mGravesCleared = 0;
	mPlantsEaten = 0;
	mPlantsShoveled = 0;
	mCoinsCollected = 0;
	mDiamondsCollected = 0;
	mPottedPlantsCollected = 0;
	mChocolateCollected = 0;
	for (int y = 0; y < MAX_GRIDSIZEY; y++)
	{
		for (int x = 0; x < NUM_FLAMES_IN_FWOOSH; x++)
		{
			mFwooshID[y][x] = ReanimationID::REANIMATIONID_NULL;
		}
	}
	mPrevMouseX = -1;
	mPrevMouseY = -1;
	mFinalBossKilled = false;
	mMustacheMode = mApp->mMustacheMode;
	mSuperMowerMode = mApp->mSuperMowerMode;
	mFutureMode = mApp->mFutureMode;
	mPinataMode = mApp->mPinataMode;
	mDanceMode = mApp->mDanceMode;
	mDaisyMode = mApp->mDaisyMode;
	mSukhbirMode = mApp->mSukhbirMode;
	mShowShovel = false;
	mToolTip = new ToolTipWidget();
	mDebugFont = new SysFont("Arial Unicode MS", 10, true, false, false);
	mAdvice = new MessageWidget(mApp);
	mBackground = BackgroundType::BACKGROUND_1_DAY;
	mMainCounter = 0;
	mTutorialState = TutorialState::TUTORIAL_OFF;
	mTutorialTimer = -1;
	mTutorialParticleID = ParticleSystemID::PARTICLESYSTEMID_NULL;
	mChallenge = new Challenge();
	mClip = false;
	mDebugTextMode = DebugTextMode::DEBUG_TEXT_NONE;
	mMenuButton = new GameButton(0);
	mMenuButton->mDrawStoneButton = true;
	mStoreButton = NULL;
	mIgnoreMouseUp = false;

	if (mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_ZEN_GARDEN || mApp->mGameMode == GameMode::GAMEMODE_TREE_OF_WISDOM)
	{
		mMenuButton->SetLabel(_S("[MAIN_MENU_BUTTON]"));
		mMenuButton->Resize(628, MENU_BUTTON_TOP_OFFSET, 163, 46);

		mStoreButton = new GameButton(1);
		mStoreButton->mButtonImage = IMAGE_ZENSHOPBUTTON;
		mStoreButton->mOverImage = IMAGE_ZENSHOPBUTTON_HIGHLIGHT;
		mStoreButton->mDownImage = IMAGE_ZENSHOPBUTTON_HIGHLIGHT;
		mStoreButton->mParentWidget = this;
		mStoreButton->Resize(STORE_BUTTON_LEFT, 33, IMAGE_SELECTORSCREEN_STORE->mWidth, 40);  // [1051] 宽度原为 IMAGE_ZENSHOPBUTTON->mWidth（0x40847F）
	}
	else
	{
		mMenuButton->SetLabel(_S("[MENU_BUTTON]"));
		mMenuButton->Resize(681, MENU_BUTTON_TOP_OFFSET, 117, 46);
	}

	if (mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_LAST_STAND)
	{
		mStoreButton = new GameButton(1);
		mStoreButton->mDrawStoneButton = true;
		mStoreButton->mBtnNoDraw = true;
		mStoreButton->mDisabled = true;
	}

	if (mApp->mGameMode == GameMode::GAMEMODE_UPSELL)
	{
		mMenuButton->SetLabel(_S("[MAIN_MENU_BUTTON]"));
		mMenuButton->Resize(628, MENU_BUTTON_TOP_OFFSET, 163, 46);

		mStoreButton = new GameButton(1);
		mStoreButton->mDrawStoneButton = true;
		mStoreButton->mBtnNoDraw = true;
		mStoreButton->SetLabel(_S("[GET_FULL_VERSION_BUTTON]"));
	}
}

const int LAWN_XMAX = 760;
const int LAWN_YMAX = 620;
















//0x408670��0x408690
Board::~Board()
{
	delete mAdvice;
	delete mCursorObject;
	delete mCursorPreview;
	delete mSeedBank;
	if (mMenuButton)
	{
		delete mMenuButton;
	}
	if (mStoreButton)
	{
		delete mStoreButton;
	}
	mZombies.DataArrayDispose();
	mPlants.DataArrayDispose();
	mProjectiles.DataArrayDispose();
	mCoins.DataArrayDispose();
	mLawnMowers.DataArrayDispose();
	mGridItems.DataArrayDispose();
	if (mToolTip)
	{
		delete mToolTip;
	}
	if (mDebugFont)
	{
		delete mDebugFont;
	}
	delete mCutScene;
	delete mChallenge;
	RemoveAllWidgets(false, false);  // [1051] 上游没有这个调用（0x4088C2～0x4088C6）；测试版也有（第 379 行）
	}
void Board::DisposeBoard()  //0x408A70
{
	if (mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_ZEN_GARDEN)
	{
		mApp->mZenGarden->LeaveGarden();
	}

	if (mApp->mGameMode == GameMode::GAMEMODE_TREE_OF_WISDOM)
	{
		mChallenge->TreeOfWisdomLeave();
	}

	mApp->mSoundSystem->StopFoley(FoleyType::FOLEY_RAIN);
	mApp->mZenGarden->mBoard = NULL;
	mApp->CrazyDaveDie();
	mApp->mEffectSystem->EffectSystemFreeAll();
}
bool Board::AreEnemyZombiesOnScreen()  //0x408B00
{
	for (Zombie* aZombie = NULL; IterateZombies(aZombie); )
	{
		if (!aZombie->mHasHead)  // [1051] 原为 if (A && !B && !C) { return true; }。原版每个条件不成立就回到循环开头（408B28 je 408B10、408B31 jne 408B10 … 408B4C jne 408B10）， 循环体最后直接 return true，循环没有被转成“条件在底部”的形式
			continue;


		if (aZombie->IsDeadOrDying())
			continue;


		if (aZombie->mMindControlled)
			continue;


		return true;
	}
	return false;
}

int Board::CountZombiesOnScreen()  //0x408B60
{
	int aCount = 0;
	for (Zombie* aZombie = NULL; mApp->mBoard->IterateZombies(aZombie); )  // [1051] 原为 IterateZombies(aZombie)。原版经 mApp->mBoard 调用（408B61 mov eax,[ebx+8Ch]; mov edx,[eax+768h]）
	{
		if (!aZombie->mHasHead)
		{
			continue;
		}
		if (aZombie->IsDeadOrDying())
		{
			continue;
		}
		if (aZombie->mMindControlled)
		{
			continue;
		}
		if (!aZombie->IsOnBoard())
		{
			continue;
		}

		aCount++;
	}

	return aCount;
}

LawnMower* Board::FindLawnMowerInRow(int theRow)
{
	for (LawnMower* aLawnMower = NULL; IterateLawnMowers(aLawnMower); )
	{
		if (aLawnMower->mRow == theRow)
		{
			return aLawnMower;
		}
	}

	return NULL;
}

int Board::CountUntriggerLawnMowers()  //0x408BF0
{
	int aCount = 0;

	for (LawnMower* aLawnMower = NULL; IterateLawnMowers(aLawnMower); )
	{

		if (aLawnMower->mMowerState != LawnMowerState::MOWER_TRIGGERED && aLawnMower->mMowerState != LawnMowerState::MOWER_SQUISHED)
		{


			aCount++;
		}
	}
	return aCount;
}














//0x408C30
void Board::TryToSaveGame()
{
	std::string aFileName = GetSavedGameName(mApp->mGameMode, mApp->mPlayerInfo->mId);

	if (NeedSaveGame())
	{
		// [1051] 原为这一支自己 return;。原版 408CCD jmp 408D73：和另一支共用结尾的那一份 aFileName 解构＝if／else
		if (mBoardFadeOutCounter >= 0)  // [1051] 原为 > 0
		{
			CompleteEndLevelSequenceForSaving();
		}
		else
		{
			MkDir(GetAppDataFolder() + "userdata");
			mApp->mMusic->GameMusicPause(true);
			LawnSaveGame(this, aFileName);
			mApp->ClearUpdateBacklog();
			SurvivalSaveScore();
		}
	}
}
bool Board::NeedSaveGame()  //0x408DA0
{
	// [1051] 上游是一个 return，六个条件用 && 相连。原版前五个模式跳到共用的 return false（408DAF je 408DD0 …），最后一个比较直接 sete（408DC5 cmp [ecx+7FCh],3 / sete al / ret）
	if (
		mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_ICE ||
		mApp->mGameMode == GameMode::GAMEMODE_UPSELL ||
		mApp->mGameMode == GameMode::GAMEMODE_INTRO ||
		mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_ZEN_GARDEN ||
		mApp->mGameMode == GameMode::GAMEMODE_TREE_OF_WISDOM)
		return false;

	if (mApp->mGameScene == GameScenes::SCENE_PLAYING)
		return true;
	return false;
}
void Board::SaveGame(const string& theFileName)
{ 
	LawnSaveGame(this, theFileName);
}
//0x408DE0
bool Board::LoadGame(const string& theFilePath)  // 名字照测试版 PDB：theFileName→theFilePath
{
	if (!LawnLoadGame(this, theFilePath))
		return false;



	LoadBackgroundImages();
	mApp->ClearUpdateBacklog();
	ResetFPSStats();
	UpdateLayers();

	return true;
}
GridItem* Board::GetGridItemAt(GridItemType theGridItemType, int theGridX, int theGridY)  //0x408E40
{
	for (GridItem* aGridItem = NULL; IterateGridItems(aGridItem); )
	{
		if (aGridItem->mGridX != theGridX || aGridItem->mGridY != theGridY)
		{
			continue;
		}

		if (aGridItem->mGridItemType == theGridItemType)
		{
			return aGridItem;
		}
	}

	return NULL;
}
GridItem* Board::GetGraveStoneAt(int theGridX, int theGridY)
{
	return GetGridItemAt(GridItemType::GRIDITEM_GRAVESTONE, theGridX, theGridY);
}
GridItem* Board::GetCraterAt(int theGridX, int theGridY)  // 说明见档尾（Board::GetCraterAt）
{
	return GetGridItemAt(GridItemType::GRIDITEM_CRATER, theGridX, theGridY);
}

GridItem* Board::GetScaryPotAt(int theGridX, int theGridY)
{
	return GetGridItemAt(GridItemType::GRIDITEM_SCARY_POT, theGridX, theGridY);
}

GridItem* Board::GetSquirrelAt(int theGridX, int theGridY)
{
	return GetGridItemAt(GridItemType::GRIDITEM_SQUIRREL, theGridX, theGridY);
}

GridItem* Board::GetRake()  //0x408E90  // 说明见档尾（Board::GetRake）
{
	for (GridItem* aGridItem = NULL; IterateGridItems(aGridItem); )
	{
		if (aGridItem->mGridItemType == GridItemType::GRIDITEM_RAKE)
		{
			return aGridItem;
		}
	}

	return NULL;
}

GridItem* Board::GetZenToolAt(int theGridX, int theGridY)
{
	return GetGridItemAt(GridItemType::GRIDITEM_ZEN_TOOL, theGridX, theGridY);
}

GridItem* Board::GetLadderAt(int theGridX, int theGridY)
{
	return GetGridItemAt(GridItemType::GRIDITEM_LADDER, theGridX, theGridY);
}

bool Board::CanAddGraveStoneAt(int theGridX, int theGridY)  //0x408ED0
{

	if (mGridSquareType[theGridX][theGridY] != GridSquareType::GRIDSQUARE_GRASS && mGridSquareType[theGridX][theGridY] != GridSquareType::GRIDSQUARE_HIGH_GROUND)
	{
		return false;
	}

	for (GridItem* aGridItem = NULL; IterateGridItems(aGridItem); )
	{
		if (aGridItem->mGridX == theGridX && aGridItem->mGridY == theGridY)
		{
			if (aGridItem->mGridItemType == GridItemType::GRIDITEM_GRAVESTONE || 
				aGridItem->mGridItemType == GridItemType::GRIDITEM_CRATER || 
				aGridItem->mGridItemType == GridItemType::GRIDITEM_LADDER)
				return false;
		}
	}
	return true;
}






GridItem* Board::AddALadder(int theGridX, int theGridY)  //0x408F40
{
	GridItem* aLadder = mGridItems.DataArrayAlloc();
	aLadder->mGridItemType = GridItemType::GRIDITEM_LADDER;
	aLadder->mRenderOrder = MakeRenderOrder(RenderLayer::RENDER_LAYER_PLANT, theGridY, 800);
	aLadder->mGridX = theGridX;
	aLadder->mGridY = theGridY;
	return aLadder;
}

GridItem* Board::AddACrater(int theGridX, int theGridY)  //0x408F80
{
	GridItem* aCrater = mGridItems.DataArrayAlloc();
	aCrater->mGridItemType = GridItemType::GRIDITEM_CRATER;
	aCrater->mRenderOrder = MakeRenderOrder(RenderLayer::RENDER_LAYER_GROUND, theGridY, 1);
	aCrater->mGridX = theGridX;
	aCrater->mGridY = theGridY;
	return aCrater;
}

GridItem* Board::AddAGraveStone(int theGridX, int theGridY)
{
	GridItem* aGraveStone = mGridItems.DataArrayAlloc();
	aGraveStone->mGridItemType = GridItemType::GRIDITEM_GRAVESTONE;
	aGraveStone->mGridItemCounter = -Rand(50);
	aGraveStone->mRenderOrder = MakeRenderOrder(RenderLayer::RENDER_LAYER_GRAVE_STONE, theGridY, 3);
	aGraveStone->mGridX = theGridX;
	aGraveStone->mGridY = theGridY;
	return aGraveStone;
}

void Board::AddGraveStones(int theGridX, int theCount, MTRand& theLevelRNG)  //0x408FC0
{
	TOD_ASSERT(theCount <= MAX_GRIDSIZEY);
	int i = 0;  // [1051] 原版没有“先数可放的格数”这段保护，直接进循环（格子不够时会卡死）
	while (i < theCount)
	{
		int aGridY = theLevelRNG.Next((unsigned long)MAX_GRIDSIZEY);
		//if (aAllowGraveStone[aGridY])
		if (!CanAddGraveStoneAt(theGridX, aGridY))  // 说明见档尾（Board::AddGraveStones）
		{
			continue;
		}

		GridItem* aGraveStone = AddAGraveStone(theGridX, aGridY);
		++i;
	}
}

int Board::GetNumWavesPerFlag()  //0x409050
{
	if (mApp->IsFirstTimeAdventureMode() && mNumWaves < 10)
	{
		return mNumWaves;
	}

	return 10;
}

bool Board::IsFlagWave(int theWaveNumber)  //0x409080
{
	if (mApp->IsFirstTimeAdventureMode() && mLevel == 1)
	{
		return false;
	}

	int aWavesPerFlag = GetNumWavesPerFlag();
	return theWaveNumber % aWavesPerFlag == aWavesPerFlag - 1;
}









//0x4090F0
void ZombiePickerInitForWave(ZombiePicker* theZombiePicker)
{
	theZombiePicker->mZombieCount = 0;
	theZombiePicker->mZombiePoints = 0;
	for (int i = 0; i < (int)ZombieType::NUM_ZOMBIE_TYPES; i++)


		theZombiePicker->mZombieTypeCount[i] = 0;

}

void ZombiePickerInit(ZombiePicker* theZombiePicker)  //0x409170
{
	ZombiePickerInitForWave(theZombiePicker);
	for (int i = 0; i < (int)ZombieType::NUM_ZOMBIE_TYPES; i++)


		theZombiePicker->mAllWavesZombieTypeCount[i] = 0;

}

void Board::PutZombieInWave(ZombieType theZombieType, int theWaveNumber, ZombiePicker* theZombiePicker)  //0x409240
{
	TOD_ASSERT(theWaveNumber < MAX_ZOMBIE_WAVES && theZombiePicker->mZombieCount < MAX_ZOMBIES_IN_WAVE);

	mZombiesInWave[theWaveNumber][theZombiePicker->mZombieCount] = theZombieType;
	theZombiePicker->mZombieCount++;

	if (theZombiePicker->mZombieCount < MAX_ZOMBIES_IN_WAVE)
	{
		mZombiesInWave[theWaveNumber][theZombiePicker->mZombieCount] = ZombieType::ZOMBIE_INVALID;
	}

	const ZombieDefinition& aZombieDef = GetZombieDefinition(theZombieType);
	theZombiePicker->mZombiePoints -= aZombieDef.mZombieValue;

	theZombiePicker->mZombieTypeCount[theZombieType]++;
	theZombiePicker->mAllWavesZombieTypeCount[theZombieType]++;
}

void Board::PutInMissingZombies(int theWaveNumber, ZombiePicker* theZombiePicker)  //0x409290
{
	for (ZombieType aZombieType = ZombieType::ZOMBIE_NORMAL; aZombieType < ZombieType::NUM_ZOMBIE_TYPES; aZombieType = (ZombieType)((int)aZombieType + 1))
	{


		if (theZombiePicker->mZombieTypeCount[(int)aZombieType] > 0)
		{
			continue;
		}

		if (aZombieType == ZombieType::ZOMBIE_YETI)
		{
			continue;
		}

		if (!CanZombieSpawnOnLevel(aZombieType, mLevel))
		{
			continue;
		}

		PutZombieInWave(aZombieType, theWaveNumber, theZombiePicker);
	}
}




















//0x4092E0
void Board::PickZombieWaves()
{
	// ====================================================================================================
	// �� �趨�ؿ��ܲ���
	// ====================================================================================================
	// [1051] 原为 if (IsAdventureMode()) { if (IsWhackAZombieLevel()) … else … }。原版 409335 在打地鼠关卡的判断之后再 test edx,edx 判断一次冒险模式
	if (mApp->IsAdventureMode() && mApp->IsWhackAZombieLevel())
	{
		mNumWaves = 8;
	}
	else if (mApp->IsAdventureMode())
	{
		mNumWaves = gZombieWaves[ClampInt(mLevel - 1, 0, 49)];
		if (!mApp->IsFirstTimeAdventureMode() && !mApp->IsMiniBossLevel())
		{
			// [1051] 原为 ?:。原版 40938F～4093A2 两支各自存 mNumWaves（20 用 ebx 存、另一支 add esi,0Ah 再存）
			if (mNumWaves < 10)
				mNumWaves = 20;
			else
				mNumWaves += 10;
		}
	}
	else
	{
		if (mApp->IsSurvivalMode() || mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_LAST_STAND)
			mNumWaves = GetNumWavesPerSurvivalStage();
		else if (mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_ZEN_GARDEN || mApp->mGameMode == GameMode::GAMEMODE_TREE_OF_WISDOM || mApp->IsSquirrelLevel())
			mNumWaves = 0;
		else if (mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_WHACK_A_ZOMBIE)
			mNumWaves = 12;
		else if (mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_WALLNUT_BOWLING || mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_AIR_RAID ||
				 mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_GRAVE_DANGER || mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_HIGH_GRAVITY ||
				 mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_PORTAL_COMBAT || mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_WAR_AND_PEAS ||
				 mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_INVISIGHOUL)
			mNumWaves = 20;
		else if (mApp->IsStormyNightLevel() || mApp->IsLittleTroubleLevel() || mApp->IsBungeeBlitzLevel() ||
				 mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_COLUMN || mApp->IsShovelLevel() || mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_WAR_AND_PEAS_2 ||
				 mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_WALLNUT_BOWLING_2 || mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_POGO_PARTY)
			mNumWaves = 30;
		else
			mNumWaves = 40;
	}

	// ====================================================================================================
	// �� һЩ׼������
	// ====================================================================================================
	ZombiePicker aZombiePicker;
	ZombiePickerInit(&aZombiePicker);
	ZombieType aIntroZombieType = GetIntroducedZombieType();
	TOD_ASSERT(mNumWaves <= MAX_ZOMBIE_WAVES);

	// ====================================================================================================
	// �� ����ÿһ�������ÿ���ĳ����б�
	// ====================================================================================================
	for (int aWave = 0; aWave < mNumWaves; aWave++)
	{
		ZombiePickerInitForWave(&aZombiePicker);
		mZombiesInWave[aWave][0] = ZombieType::ZOMBIE_INVALID;

		bool aIsFlagWave = IsFlagWave(aWave);
		bool aIsFinalWave = aWave == mNumWaves - 1;

		if (mApp->IsBungeeBlitzLevel() && aIsFlagWave)
		{
			// �ļ�����ս�ؿ���ÿ�󲨹̶�ˢ�� 5 ֻ�ļ���ʬ
			for (int _i = 0; _i < 5; _i++)
				PutZombieInWave(ZombieType::ZOMBIE_BUNGEE, aWave, &aZombiePicker);

			if (!aIsFinalWave)
			{
				// 测试版 4110E0 第 866 行在这里调用 mApp->IsAdventureMode() 而不用结果；1051 没有留下这个调用，所以不写


				continue;
			}
		}

		// ------------------------------------------------------------------------------------------------
		// �� ����ò��Ľ�ʬ�ܵ���
		// ------------------------------------------------------------------------------------------------
		int& aZombiePoints = aZombiePicker.mZombiePoints;
		// ���ݹؿ����㱾���Ļ�����ʬ����
		if (mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_LAST_STAND)
		{
			aZombiePoints = (mChallenge->mSurvivalStage * GetNumWavesPerSurvivalStage() + aWave + 10) * 2 / 5 + 1;
		}
		else if (mApp->IsSurvivalMode() && mChallenge->mSurvivalStage > 0)
		{
			aZombiePoints = (mChallenge->mSurvivalStage * GetNumWavesPerSurvivalStage() + aWave) * 2 / 5 + 1;
		}
		else if (mApp->IsAdventureMode() && mApp->HasFinishedAdventure() && mLevel != 5)
		{
			aZombiePoints = aWave * 2 / 5 + 1;
		}
		else
		{
			aZombiePoints = aWave / 3 + 1;
		}

		// ���Ĳ����������
		if (aIsFlagWave)
		{
			int aPlainZombiesNum = min(aZombiePoints, 8);
			// [1051] 原为 aZombiePoints *= 2.5f;（整数变量的复合赋值，编出来是 fild / fmul dword ptr [2.5f]）。
			//        原版乘的是 double 常数：409778 fild [esp+24h] / 40977C fmul qword ptr [6797E0]——一般的运算式写法（单档实验如此）。结果相同。
			aZombiePoints = aZombiePoints * 2.5f;

			if (mApp->mGameMode != GameMode::GAMEMODE_CHALLENGE_WAR_AND_PEAS && mApp->mGameMode != GameMode::GAMEMODE_CHALLENGE_WAR_AND_PEAS_2)
			{
				for (int _i = 0; _i < aPlainZombiesNum; _i++)
				{
					PutZombieInWave(ZombieType::ZOMBIE_NORMAL, aWave, &aZombiePicker);
				}
				PutZombieInWave(ZombieType::ZOMBIE_FLAG, aWave, &aZombiePicker);
			}
		}

		// ���ֹؿ��Ķ౶����
		if (mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_COLUMN)
		{
			aZombiePoints *= 6;
		}
		else  // 测试版 4110E0 在第 920 行有上一支结尾的跳转（+043A），下一次比较在第 921 行（+043F），据此推测 else 单独一行、if 另起一行
		if (mApp->IsLittleTroubleLevel() || mApp->IsWallnutBowlingLevel())
		{
			aZombiePoints *= 4;
		}
		else if (mApp->IsMiniBossLevel())
		{
			aZombiePoints *= 3;
		}
		else if (mApp->IsStormyNightLevel() && mApp->IsAdventureMode())
		{
			aZombiePoints *= 3;
		}
		else  // 测试版 4110E0 在第 933 行有上一支结尾的跳转（+048E），下一次比较在第 936 行（+0490），据此推测 else 单独一行；中间的两行空行是选的


		if (mApp->IsShovelLevel() || mApp->IsBungeeBlitzLevel() || mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_PORTAL_COMBAT || mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_INVISIGHOUL)
		{
			aZombiePoints *= 2;
		}
		
		// ------------------------------------------------------------------------------------------------
		// �� ������б��м���̶�ˢ���Ľ�ʬ
		// ------------------------------------------------------------------------------------------------
		// �����³��ֵĽ�ʬ�����ض����̶�ˢ��
		if (aIntroZombieType != ZombieType::ZOMBIE_INVALID && aIntroZombieType != ZombieType::ZOMBIE_DUCKY_TUBE)
		{
			bool aSpawnIntro = false;
			if ((aIntroZombieType == ZombieType::ZOMBIE_DIGGER || aIntroZombieType == ZombieType::ZOMBIE_BALLOON))
			{
				if (aWave + 1== 7 || aIsFinalWave)
				{
					aSpawnIntro = true;
				}
			}
			else if (aIntroZombieType == ZombieType::ZOMBIE_YETI)
			{
				if (aWave == mNumWaves / 2 && !mApp->mKilledYetiAndRestarted)
				{
					aSpawnIntro = true;
				}
			}
			else if (aWave == mNumWaves / 2 || aIsFinalWave)
			{
				aSpawnIntro = true;
			}

			if (aSpawnIntro)
			{
				PutZombieInWave(aIntroZombieType, aWave, &aZombiePicker);
			}
		}
		// 5-10 �ؿ������һ������һֻ٤���ض�
		if (mLevel == 50 && aIsFinalWave)
		{
			PutZombieInWave(ZombieType::ZOMBIE_GARGANTUAR, aWave, &aZombiePicker);
		}
		// ð��ģʽ�ؿ������һ������ֱ��ؿ����ܳ��ֵ����н�ʬ
		if (mApp->IsAdventureMode() && aIsFinalWave)
		{
			PutInMissingZombies(aWave, &aZombiePicker);
		}
		// ���ӹؿ����������
		if (mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_COLUMN)
		{
			// ÿ�󲨵ĵ� 5 С�����̶����� 10 ֻ���ݽ�ʬ
			if (aWave % 10 == 5)
			{
				for (int _i = 0; _i < 10; _i++)
				{
					PutZombieInWave(ZombieType::ZOMBIE_LADDER, aWave, &aZombiePicker);
				}
			}
			// ÿ�󲨵ĵ� 8 С�����̶����� 10 ֻ��żϻ��ʬ
			if (aWave % 10 == 8)
			{
				for (int _i = 0; _i < 10; _i++)
				{
					PutZombieInWave(ZombieType::ZOMBIE_JACK_IN_THE_BOX, aWave, &aZombiePicker);
				}
			}
			// �� 19/29 С�����̶����� 3/5 ֻ٤���ض�
			if (aWave == 19)
			{
				for (int _i = 0; _i < 3; _i++)
				{
					PutZombieInWave(ZombieType::ZOMBIE_GARGANTUAR, aWave, &aZombiePicker);
				}
			}
			if (aWave == 29)
			{
				for (int _i = 0; _i < 5; _i++)
				{
					PutZombieInWave(ZombieType::ZOMBIE_GARGANTUAR, aWave, &aZombiePicker);
				}
			}
		}
		// ------------------------------------------------------------------------------------------------
		// �� ʣ��Ľ�ʬ�����������б��в��������ʬ
		// ------------------------------------------------------------------------------------------------
		while (aZombiePoints > 0 && aZombiePicker.mZombieCount < MAX_ZOMBIES_IN_WAVE)
		{
			ZombieType aZombieType = PickZombieType(aZombiePoints, aWave, &aZombiePicker);
			PutZombieInWave(aZombieType, aWave, &aZombiePicker);
		}

		if (aZombiePoints > 0)
		{
			TodTrace("Didn't use zombie points: %d extra points on level %d wave %d", aZombiePoints, mLevel, aWave + 1);
		}
	}
}  // 这个档里成段的空行、行尾的说明和档尾的附录，是为了让断言和语句落在测试版 0.9.9.1029 行号表的行号上：TOD_ASSERT 把 __LINE__ 推进 TodAssertFailed 的参数，所以断言的行号是测试版机器码的一部分。没有对上的：PickBackground 的一个断言、InitLevel 的四个断言（测试版第 1373、1764、1771、1879、1886 行，这里是第 1380、1763、1770、1881、1888 行），GetZenButtonRect 的断言（测试版第 1631 行）这里没有写；机器码相同的函数里 PickZombieWaves、InitLawnMowers、NextWaveComing 等二十几个（有的整个平移，有的里面的间隔也不同）；机器码不同的函数（UpdateCursor、ProcessDeleteQueue 等）大多只对上一部分。增删行数不影响 1051，只会让测试版模式的比对多出行号的差别。
//0x40A110
int Board::GetLevelRandSeed()
{
	int aRndSeed = mApp->mPlayerInfo->mId + mBoardRandSeed;
	if (mApp->IsAdventureMode())
	{
		aRndSeed += mApp->mPlayerInfo->mFinishedAdventure * 101 + mLevel;
	}
	else
	{
		aRndSeed += mChallenge->mSurvivalStage * 101 + mApp->mGameMode;
	}
	return aRndSeed;
}



bool Board::IsZombieWaveDistributionOk()
{
	if (!mApp->IsAdventureMode())
	{
		return true;
	}

	// 测试版 40A850 是 xor eax,eax 之后 33 个 mov [esp+N],eax：用回圈清零才是这个样子（单档实验：= { 0 } 编成存第一格＋call memset，
	//        写成 memset 也是 call，回圈是 33 个存储）。这个函数只有断言用到，1051 没有它的机器码。区域变数 i 是选的。
	int aZombieTypeCount[(int)ZombieType::NUM_ZOMBIE_TYPES];
	for (int i = 0; i < (int)ZombieType::NUM_ZOMBIE_TYPES; i++)
		aZombieTypeCount[i] = 0;


	for (int aWave = 0; aWave < mNumWaves; aWave++)
	{
		for (int aIndex = 0; aIndex < MAX_ZOMBIES_IN_WAVE; aIndex++)
		{
			ZombieType aZombieType = mZombiesInWave[aWave][aIndex];
			if (aZombieType == ZombieType::ZOMBIE_INVALID)
			{
				break;
			}

			TOD_ASSERT(aZombieType >= 0 && aZombieType < NUM_ZOMBIE_TYPES);  // 断言原文照测试版 40A850
			aZombieTypeCount[(int)aZombieType]++;
		}
	}

	for (ZombieType aZombieType = ZombieType::ZOMBIE_NORMAL; aZombieType < ZombieType::NUM_ZOMBIE_TYPES; aZombieType = (ZombieType)((int)aZombieType + 1))
	{
		if (aZombieType == ZombieType::ZOMBIE_YETI)
		{
			continue;
		}

		if (!CanZombieSpawnOnLevel(aZombieType, mLevel))
		{
			continue;
		}

		if (aZombieTypeCount[(int)aZombieType] == 0)
		{

			TodTraceAndLog("Didn't spawn required zombie %s, level %d", SexyStringToStringFast(GetZombieDefinition(aZombieType).mZombieName), mLevel);
			return false;
		}
	}

	return true;
}

void Board::LoadBackgroundImages()  //0x40A160
{
	if (mBackground == BackgroundType::BACKGROUND_1_DAY)  // [1051] 原为 switch；原版的 Board::LoadBackgroundImages（40A160）里没有跳转表，是照源码顺序逐个比较的 if 链
	{
		TodLoadResources("DelayLoad_Background1");
		// [1051] 原为 if ((IsAdventureMode() && mLevel <= 4) || mGameMode == RESODDED) 一个 if。原版 40A1DD 先 cmp [esi+5550h],4 / jg，之后才比 mGameMode、mPlayerInfo（40A1EC～40A201，IsFirstTimeAdventureMode 的内联）
		if (mLevel <= 4 && mApp->IsFirstTimeAdventureMode())  // [1051] 原版两处各自载入：40A229（载入完直接收尾）；条件不成立时 40A25C cmp [ecx+7F8h],26h，之后是 40A28F（else if）
		{
			TodLoadResources("DelayLoad_BackgroundUnsodded");
		}
		else if (mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_RESODDED)
		{
			TodLoadResources("DelayLoad_BackgroundUnsodded");
		}
	}
	else if (mBackground == BackgroundType::BACKGROUND_2_NIGHT)
	{
		TodLoadResources("DelayLoad_Background2");
	}
	else if (mBackground == BackgroundType::BACKGROUND_3_POOL)
	{
		TodLoadResources("DelayLoad_Background3");
	}
	else if (mBackground == BackgroundType::BACKGROUND_4_FOG)
	{
		TodLoadResources("DelayLoad_Background4");
	}
	else if (mBackground == BackgroundType::BACKGROUND_5_ROOF)
	{
		TodLoadResources("DelayLoad_Background5");
	}
	else if (mBackground == BackgroundType::BACKGROUND_6_BOSS)
	{
		TodLoadResources("DelayLoad_Background6");
	}
	else if (mBackground == BackgroundType::BACKGROUND_GREENHOUSE)
	{
		TodLoadResources("DelayLoad_GreenHouseGarden");
		TodLoadResources("DelayLoad_GreenHouseOverlay");
	}
	else if (mBackground == BackgroundType::BACKGROUND_TREE_OF_WISDOM)
	{

		ReanimatorEnsureDefinitionLoaded(ReanimationType::REANIM_TREE_OF_WISDOM, true);
	}
	else if (mBackground == BackgroundType::BACKGROUND_ZOMBIQUARIUM)
	{
		TodLoadResources("DelayLoad_Zombiquarium");
		TodLoadResources("DelayLoad_GreenHouseOverlay");
	}
	else if (mBackground == BackgroundType::BACKGROUND_MUSHROOM_GARDEN)
	{
		TodLoadResources("DelayLoad_MushroomGarden");
	}
	else
	{
		TOD_ASSERT();
	}
}

void Board::PickBackground()  //0x40A550
{
	switch (mApp->mGameMode)
	{
	case GameMode::GAMEMODE_ADVENTURE:
		if (mLevel <= 1 * LEVELS_PER_AREA)
		{
			mBackground = BackgroundType::BACKGROUND_1_DAY;
		}
		else if (mLevel <= 2 * LEVELS_PER_AREA)
		{
			mBackground = BackgroundType::BACKGROUND_2_NIGHT;
		}
		else if (mLevel <= 3 * LEVELS_PER_AREA)
		{
			mBackground = BackgroundType::BACKGROUND_3_POOL;
		}
		else if (mApp->IsScaryPotterLevel())
		{
			mBackground = BackgroundType::BACKGROUND_2_NIGHT;
		}
		else if (mLevel <= 4 * LEVELS_PER_AREA)
		{
			mBackground = BackgroundType::BACKGROUND_4_FOG;
		}
		else if (mLevel <= FINAL_LEVEL - 1)  // [1051] 原为 mLevel < FINAL_LEVEL；原版比的是 49（40A5E1 cmp edx,31h / jg），和前面几个 <= 的写法一致
		{
			mBackground = BackgroundType::BACKGROUND_5_ROOF;
		}
		else if (mLevel == FINAL_LEVEL)
		{
			mBackground = BackgroundType::BACKGROUND_6_BOSS;
		}
		else
		{
			mBackground = BackgroundType::BACKGROUND_1_DAY;
		}
		break;
	case GameMode::GAMEMODE_SURVIVAL_NORMAL_STAGE_1:
	case GameMode::GAMEMODE_SURVIVAL_HARD_STAGE_1:
	case GameMode::GAMEMODE_SURVIVAL_ENDLESS_STAGE_1:
	case GameMode::GAMEMODE_CHALLENGE_WAR_AND_PEAS:
	case GameMode::GAMEMODE_CHALLENGE_WALLNUT_BOWLING:
	case GameMode::GAMEMODE_CHALLENGE_SLOT_MACHINE:
	case GameMode::GAMEMODE_CHALLENGE_SEEING_STARS:
	case GameMode::GAMEMODE_CHALLENGE_WALLNUT_BOWLING_2:
	case GameMode::GAMEMODE_CHALLENGE_ART_CHALLENGE_1:
	case GameMode::GAMEMODE_CHALLENGE_SUNNY_DAY:
	case GameMode::GAMEMODE_CHALLENGE_RESODDED:
	case GameMode::GAMEMODE_CHALLENGE_BIG_TIME:
	case GameMode::GAMEMODE_CHALLENGE_ART_CHALLENGE_2:
	case GameMode::GAMEMODE_CHALLENGE_ICE:
	case GameMode::GAMEMODE_CHALLENGE_SHOVEL:
	case GameMode::GAMEMODE_CHALLENGE_SQUIRREL:
		mBackground = BackgroundType::BACKGROUND_1_DAY;
		break;
	case GameMode::GAMEMODE_SURVIVAL_NORMAL_STAGE_2:
	case GameMode::GAMEMODE_SURVIVAL_HARD_STAGE_2:
	case GameMode::GAMEMODE_SURVIVAL_ENDLESS_STAGE_2:
	case GameMode::GAMEMODE_CHALLENGE_BEGHOULED:
	case GameMode::GAMEMODE_CHALLENGE_BEGHOULED_TWIST:
	case GameMode::GAMEMODE_CHALLENGE_PORTAL_COMBAT:
	case GameMode::GAMEMODE_CHALLENGE_WHACK_A_ZOMBIE:
	case GameMode::GAMEMODE_CHALLENGE_GRAVE_DANGER:
	case GameMode::GAMEMODE_SCARY_POTTER_1:
	case GameMode::GAMEMODE_SCARY_POTTER_2:
	case GameMode::GAMEMODE_SCARY_POTTER_3:
	case GameMode::GAMEMODE_SCARY_POTTER_4:
	case GameMode::GAMEMODE_SCARY_POTTER_5:
	case GameMode::GAMEMODE_SCARY_POTTER_6:
	case GameMode::GAMEMODE_SCARY_POTTER_7:
	case GameMode::GAMEMODE_SCARY_POTTER_8:
	case GameMode::GAMEMODE_SCARY_POTTER_9:
	case GameMode::GAMEMODE_SCARY_POTTER_ENDLESS:
	case GameMode::GAMEMODE_PUZZLE_I_ZOMBIE_1:
	case GameMode::GAMEMODE_PUZZLE_I_ZOMBIE_2:
	case GameMode::GAMEMODE_PUZZLE_I_ZOMBIE_3:
	case GameMode::GAMEMODE_PUZZLE_I_ZOMBIE_4:
	case GameMode::GAMEMODE_PUZZLE_I_ZOMBIE_5:
	case GameMode::GAMEMODE_PUZZLE_I_ZOMBIE_6:
	case GameMode::GAMEMODE_PUZZLE_I_ZOMBIE_7:
	case GameMode::GAMEMODE_PUZZLE_I_ZOMBIE_8:
	case GameMode::GAMEMODE_PUZZLE_I_ZOMBIE_9:
	case GameMode::GAMEMODE_PUZZLE_I_ZOMBIE_ENDLESS:
		mBackground = BackgroundType::BACKGROUND_2_NIGHT;
		break;

	case GameMode::GAMEMODE_SURVIVAL_NORMAL_STAGE_3:
	case GameMode::GAMEMODE_SURVIVAL_HARD_STAGE_3:
	case GameMode::GAMEMODE_SURVIVAL_ENDLESS_STAGE_3:
	case GameMode::GAMEMODE_CHALLENGE_LITTLE_TROUBLE:
	case GameMode::GAMEMODE_CHALLENGE_BOBSLED_BONANZA:
	case GameMode::GAMEMODE_CHALLENGE_SPEED:
	case GameMode::GAMEMODE_CHALLENGE_LAST_STAND:
	case GameMode::GAMEMODE_CHALLENGE_WAR_AND_PEAS_2:
	case GameMode::GAMEMODE_UPSELL:
	case GameMode::GAMEMODE_INTRO:
		mBackground = BackgroundType::BACKGROUND_3_POOL;
		break;

	case GameMode::GAMEMODE_SURVIVAL_NORMAL_STAGE_4:
	case GameMode::GAMEMODE_SURVIVAL_HARD_STAGE_4:
	case GameMode::GAMEMODE_SURVIVAL_ENDLESS_STAGE_4:
	case GameMode::GAMEMODE_CHALLENGE_RAINING_SEEDS:
	case GameMode::GAMEMODE_CHALLENGE_INVISIGHOUL:
	case GameMode::GAMEMODE_CHALLENGE_AIR_RAID:
	case GameMode::GAMEMODE_CHALLENGE_STORMY_NIGHT:
		mBackground = BackgroundType::BACKGROUND_4_FOG;
		break;

	case GameMode::GAMEMODE_SURVIVAL_NORMAL_STAGE_5:
	case GameMode::GAMEMODE_SURVIVAL_HARD_STAGE_5:
	case GameMode::GAMEMODE_SURVIVAL_ENDLESS_STAGE_5:
	case GameMode::GAMEMODE_CHALLENGE_COLUMN:
	case GameMode::GAMEMODE_CHALLENGE_POGO_PARTY:
	case GameMode::GAMEMODE_CHALLENGE_HIGH_GRAVITY:
	case GameMode::GAMEMODE_CHALLENGE_BUNGEE_BLITZ:
		mBackground = BackgroundType::BACKGROUND_5_ROOF;
		break;

	case GameMode::GAMEMODE_CHALLENGE_FINAL_BOSS:
		mBackground = BackgroundType::BACKGROUND_6_BOSS;
		break;

	case GameMode::GAMEMODE_CHALLENGE_ZOMBIQUARIUM:
		mBackground = BackgroundType::BACKGROUND_ZOMBIQUARIUM;
		break;

	case GameMode::GAMEMODE_CHALLENGE_ZEN_GARDEN:
		mBackground = BackgroundType::BACKGROUND_GREENHOUSE;
		break;

	case GameMode::GAMEMODE_TREE_OF_WISDOM:
		mBackground = BackgroundType::BACKGROUND_TREE_OF_WISDOM;
		break;

	default:
		TOD_ASSERT();
		break;
	}
	LoadBackgroundImages();

	if (mBackground == BackgroundType::BACKGROUND_1_DAY || mBackground == BackgroundType::BACKGROUND_GREENHOUSE || mBackground == BackgroundType::BACKGROUND_TREE_OF_WISDOM)
	{
		mPlantRow[0] = PlantRowType::PLANTROW_NORMAL;
		mPlantRow[1] = PlantRowType::PLANTROW_NORMAL;
		mPlantRow[2] = PlantRowType::PLANTROW_NORMAL;
		mPlantRow[3] = PlantRowType::PLANTROW_NORMAL;
		mPlantRow[4] = PlantRowType::PLANTROW_NORMAL;
		mPlantRow[5] = PlantRowType::PLANTROW_DIRT;

		if (mApp->IsAdventureMode() && mApp->IsFirstTimeAdventureMode())
		{
			if (mLevel == 1)
			{
				mPlantRow[0] = PlantRowType::PLANTROW_DIRT;
				mPlantRow[1] = PlantRowType::PLANTROW_DIRT;
				mPlantRow[3] = PlantRowType::PLANTROW_DIRT;
				mPlantRow[4] = PlantRowType::PLANTROW_DIRT;
			}
			else if (mLevel == 2 || mLevel == 3)
			{
				mPlantRow[0] = PlantRowType::PLANTROW_DIRT;
				mPlantRow[4] = PlantRowType::PLANTROW_DIRT;
			}
		}
		else if (mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_RESODDED)
		{
			mPlantRow[0] = PlantRowType::PLANTROW_DIRT;
			mPlantRow[4] = PlantRowType::PLANTROW_DIRT;
		}
	}
	else if (mBackground == BackgroundType::BACKGROUND_2_NIGHT)
	{
		mPlantRow[0] = PlantRowType::PLANTROW_NORMAL;
		mPlantRow[1] = PlantRowType::PLANTROW_NORMAL;
		mPlantRow[2] = PlantRowType::PLANTROW_NORMAL;
		mPlantRow[3] = PlantRowType::PLANTROW_NORMAL;
		mPlantRow[4] = PlantRowType::PLANTROW_NORMAL;
		mPlantRow[5] = PlantRowType::PLANTROW_DIRT;
	}
	// [1051] 原为一个 || 的 else if。原版 40A65B je 40A667 / 40A660 je 40A667 / 40A665 jne 之后紧接水池的区块（相同的区块合并后留在最后一份的位置）
	else if (mBackground == BackgroundType::BACKGROUND_3_POOL)
	{
		mPlantRow[0] = PlantRowType::PLANTROW_NORMAL;
		mPlantRow[1] = PlantRowType::PLANTROW_NORMAL;
		mPlantRow[2] = PlantRowType::PLANTROW_POOL;
		mPlantRow[3] = PlantRowType::PLANTROW_POOL;
		mPlantRow[4] = PlantRowType::PLANTROW_NORMAL;
		mPlantRow[5] = PlantRowType::PLANTROW_NORMAL;
	}
	else if (mBackground == BackgroundType::BACKGROUND_ZOMBIQUARIUM)
	{
		mPlantRow[0] = PlantRowType::PLANTROW_NORMAL;
		mPlantRow[1] = PlantRowType::PLANTROW_NORMAL;
		mPlantRow[2] = PlantRowType::PLANTROW_POOL;
		mPlantRow[3] = PlantRowType::PLANTROW_POOL;
		mPlantRow[4] = PlantRowType::PLANTROW_NORMAL;
		mPlantRow[5] = PlantRowType::PLANTROW_NORMAL;
	}
	else if (mBackground == BackgroundType::BACKGROUND_4_FOG)
	{
		mPlantRow[0] = PlantRowType::PLANTROW_NORMAL;
		mPlantRow[1] = PlantRowType::PLANTROW_NORMAL;
		mPlantRow[2] = PlantRowType::PLANTROW_POOL;
		mPlantRow[3] = PlantRowType::PLANTROW_POOL;
		mPlantRow[4] = PlantRowType::PLANTROW_NORMAL;
		mPlantRow[5] = PlantRowType::PLANTROW_NORMAL;
	}
	else if (mBackground == BackgroundType::BACKGROUND_5_ROOF || mBackground == BackgroundType::BACKGROUND_6_BOSS)
	{
		mPlantRow[0] = PlantRowType::PLANTROW_NORMAL;
		mPlantRow[1] = PlantRowType::PLANTROW_NORMAL;
		mPlantRow[2] = PlantRowType::PLANTROW_NORMAL;
		mPlantRow[3] = PlantRowType::PLANTROW_NORMAL;
		mPlantRow[4] = PlantRowType::PLANTROW_NORMAL;
		mPlantRow[5] = PlantRowType::PLANTROW_DIRT;
	}
	else
	{
		TOD_ASSERT();
	}

	for (int x = 0; x < GRIDSIZEX; x++)
	{
		for (int y = 0; y < MAX_GRIDSIZEY; y++)
		{
			if (mPlantRow[y] == PlantRowType::PLANTROW_DIRT)
			{
				mGridSquareType[x][y] = GridSquareType::GRIDSQUARE_DIRT;
			}
			else if (mPlantRow[y] == PlantRowType::PLANTROW_POOL && x >= 0 && x <= 8)
			{
				mGridSquareType[x][y] = GridSquareType::GRIDSQUARE_POOL;
			}
			else if (mPlantRow[y] == PlantRowType::PLANTROW_HIGH_GROUND && x >= 4 && x <= 8)
			{
				mGridSquareType[x][y] = GridSquareType::GRIDSQUARE_HIGH_GROUND;
			}
		}
	}

	MTRand aLevelRNG(GetLevelRandSeed());
	if (StageHasGraveStones())
	{
		if (mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_GRAVE_DANGER)
		{
			AddGraveStones(6, RandRangeInt(1, 2), aLevelRNG);
			AddGraveStones(7, RandRangeInt(1, 3), aLevelRNG);
			AddGraveStones(8, RandRangeInt(2, 3), aLevelRNG);
		}
		else if (mApp->IsWhackAZombieLevel())
		{
			mChallenge->WhackAZombiePlaceGraves(9);
		}
		else if (mBackground == BackgroundType::BACKGROUND_2_NIGHT)
		{
			if (mApp->IsSurvivalNormal(mApp->mGameMode))
			{
				AddGraveStones(5, 1, aLevelRNG);
				AddGraveStones(6, 1, aLevelRNG);
				AddGraveStones(7, 1, aLevelRNG);
				AddGraveStones(8, 2, aLevelRNG);
			}
			else if (!mApp->IsAdventureMode())
			{
				AddGraveStones(4, 1, aLevelRNG);
				AddGraveStones(5, 1, aLevelRNG);
				AddGraveStones(6, 2, aLevelRNG);
				AddGraveStones(7, 2, aLevelRNG);
				AddGraveStones(8, 3, aLevelRNG);
			}
			else if (mLevel == 11 || mLevel == 12 || mLevel == 13)
			{
				AddGraveStones(6, 1, aLevelRNG);
				AddGraveStones(7, 1, aLevelRNG);
				AddGraveStones(8, 2, aLevelRNG);
			}
			else if (mLevel == 14 || mLevel == 16 || mLevel == 18)  // [1051] 原版 2-8 在这一组（7 个墓碑）
			{
				AddGraveStones(5, 1, aLevelRNG);
				AddGraveStones(6, 1, aLevelRNG);
				AddGraveStones(7, 2, aLevelRNG);
				AddGraveStones(8, 3, aLevelRNG);
			}
			else if (mLevel == 17 || mLevel == 19)  // [1051]
			{
				AddGraveStones(4, 1, aLevelRNG);
				AddGraveStones(5, 2, aLevelRNG);
				AddGraveStones(6, 2, aLevelRNG);
				AddGraveStones(7, 3, aLevelRNG);
				AddGraveStones(8, 3, aLevelRNG);
			}
			else if (mLevel >= 20)
			{
				AddGraveStones(3, 1, aLevelRNG);
				AddGraveStones(4, 2, aLevelRNG);
				AddGraveStones(5, 2, aLevelRNG);
				AddGraveStones(6, 2, aLevelRNG);
				AddGraveStones(7, 3, aLevelRNG);
				AddGraveStones(8, 3, aLevelRNG);
			}
			else
			{
				TOD_ASSERT();
			}
		}
	}
	PickSpecialGraveStone();
}

void Board::InitZombieWavesForLevel(int aForLevel)  //0x40AB10  // 名字照测试版 PDB：theForLevel→aForLevel
{
	if (mApp->IsWhackAZombieLevel())  // [1051] 原为一个 if (A || (B && !C))。原版 40AB2D、40AB39 之后直落到 40AB3B 的 InitZombieWaves，后半的条件（40AB48 起）再跳回 40AB3B：两个 if 各写一次（合并后留第一份）
	{
		mChallenge->InitZombieWaves();
		return;
	}

	if (mApp->IsWallnutBowlingLevel() && !mApp->IsFirstTimeAdventureMode())
	{
		mChallenge->InitZombieWaves();
		return;
	}

	for (int aZombieType = ZombieType::ZOMBIE_NORMAL; aZombieType < ZombieType::NUM_ZOMBIE_TYPES; aZombieType++)
	{
		mZombieAllowed[aZombieType] = CanZombieSpawnOnLevel((ZombieType)aZombieType, aForLevel);
	}
}

void Board::InitZombieWaves()  //0x40ABB0
{

	memset(mZombieAllowed, false, sizeof(mZombieAllowed));

	if (mApp->IsAdventureMode())
	{
		InitZombieWavesForLevel(mLevel);
	}
	else
	{
		mChallenge->InitZombieWaves();
	}

	PickZombieWaves();
	TOD_ASSERT(IsZombieWaveDistributionOk());

	mCurrentWave = 0;
	mTotalSpawnedWaves = 0;
	mApp->mKilledYetiAndRestarted = false;

	if (mApp->IsFirstTimeAdventureMode() && mLevel == 2)
	{

		mZombieCountDown = ZOMBIE_COUNTDOWN * 2;
	}
	else if (mApp->IsSurvivalMode() && mChallenge->mSurvivalStage > 0)
	{
		mZombieCountDown = ZOMBIE_COUNTDOWN_RANGE;
	}
	else
	{
		mZombieCountDown = ZOMBIE_COUNTDOWN_FIRST_WAVE;
	}

	mZombieCountDownStart = mZombieCountDown;
	mZombieHealthToNextWave = -1;
	mZombieHealthWaveStart = 0;
	mLastBungeeWave = 0;
	mProgressMeterWidth = 0;
	mHugeWaveCountDown = 0;
	mLevelAwardSpawned = false;
}

void Board::FreezeEffectsForCutscene(bool theFreeze)  //0x40ACB0  // 名字照测试版 PDB：aReanim→aReanimation
{
	for (TodParticleSystem* aParticle = NULL; IterateParticles(aParticle); )
	{
		if (aParticle->mEffectType == ParticleEffect::PARTICLE_GRAVE_BUSTER)  // [1051] 上游把两个判断写成巢状（内层永远不成立）；原版是并列的
		{
			aParticle->mDontUpdate = theFreeze;
		}

		if (aParticle->mEffectType == ParticleEffect::PARTICLE_POOL_SPARKLY && mIceTrapCounter == 0)
		{
			aParticle->mDontUpdate = theFreeze;
		}
	}

	for (Reanimation* aReanimation = NULL; IterateReanimations(aReanimation); )
	{
		if (aReanimation->mReanimationType == ReanimationType::REANIM_SLEEPING)
		{
			if (theFreeze)  // 说明见档尾（Board::FreezeEffectsForCutscene）
			{
				aReanimation->mAnimRate = 0.0f;
			}
			else
			{
				aReanimation->mAnimRate = RandRangeFloat(6, 8);
			}
		}
	}
}

void Board::InitSurvivalStage()  //0x40AD60
{
	RefreshSeedPacketFromCursor();


	mApp->mSoundSystem->GamePause(true);

	FreezeEffectsForCutscene(true);
	mLevelComplete = false;

	InitZombieWaves();
	mApp->mGameScene = GameScenes::SCENE_LEVEL_INTRO;
	mApp->ShowSeedChooserScreen();
	mCutScene->StartLevelIntro();


	mSeedBank->UpdateWidth();

	for (int i = 0; i < SEEDBANK_MAX; i++)
	{
		SeedPacket* aPacket = &mSeedBank->mSeedPackets[i];
		aPacket->mX = GetSeedPacketPositionX(i);
		aPacket->mPacketType = SeedType::SEED_NONE;
	}

	if (StageHasFog())
	{
		mFogBlownCountDown = FOG_BLOW_RETURN_TIME;
	}
	for (int j = 0; j < MAX_GRIDSIZEY; j++)
	{
		mWaveRowGotLawnMowered[j] = -100;
	}
}

Rect Board::GetShovelButtonRect()  //0x40AE70
{
	Rect aRect(GetSeedBankExtraWidth() + 456, 0, 70, 72);  // [1051] 原为 IMAGE_SHOVELBANK->GetWidth(), IMAGE_SEEDBANK->GetHeight()；原版是常数 70、72
	if (mApp->IsSlotMachineLevel() || mApp->IsSquirrelLevel())
	{
		aRect.mX = 600;
	}
	return aRect;
}
Rect Board::GetZenButtonRect(GameObjectType theObjectType)  //0x40AF00
{
	// 上游是 void GetZenButtonRect(GameObjectType theObjectType, Rect& theRect)，呼叫端先自己取 GetShovelButtonRect()、
	//        下一个花园的按钮（mX = 564）也写在呼叫端——那是上游照 1051 的机器码手写的样子。测试版 40AAF0 是
	//        ?GetZenButtonRect@Board@@QAE?AV?$TRect@H@Sexy@@W4GameObjectType@@@Z：传值回传、一个参数，开头自己呼叫 GetShovelButtonRect（40AAFE）。
	//        1051 的 40AF00 是这个函数被部分内联之后剩下的后半：开头的“取铲子矩形＋下一个花园的判断”被拆到每个呼叫端
	//        （所以呼叫端都是先 call 40AE70、再 call 40AF00；UpdateToolTip 的 599＝564＋35 是常数折叠出来的），
	//        引数是常数、热度够的两处（DrawZenWheelBarrowButton 4182D0、ShowTutorialArrowOnWateringCan 521660）整个内联。
	//
	//        下一个花园的 564 是 1051 才有的（测试版在智慧树模式里给 100），写在最前面是照呼叫端的机器码（41858B、411A85）。逻辑不变
	//
	//
	//
	// �˺������ڲ��Ĳ������ڣ��ڲ���ڴ˺�����ͨ�����������ȡ���˲��Ӱ�ť���Σ�
	// Rect aRect = GetShovelButtonRect();
	// ��ԭ����Ҫ�ں�������ǰ������ȡ�ò��Ӱ�ť���Σ������þ�����Ϊ�������ݸ��˺�����
	// ԭ���д˺����н� theRect ��������Ϊ����ֵ��������ֱ��ʹ�÷���ֵ�������
	// �˴�Ϊ�˷�ֹ���÷���ֵ���������⣬��ɾ���䷵��ֵ��������ÿɰ������·�ʽ��
	// Rect aButtonRect = GetShovelButtonRect();
	// GetZenButtonRect(xxx, aButtonRect);

	Rect aRect = GetShovelButtonRect();
	if (theObjectType == GameObjectType::OBJECT_TYPE_NEXT_GARDEN)
	{
		aRect.mX = 564;
		return aRect;
	}

	if (mApp->mGameMode == GameMode::GAMEMODE_TREE_OF_WISDOM)
	{
		if (theObjectType == GameObjectType::OBJECT_TYPE_TREE_FOOD)  // [1051] 原为 NEXT_GARDEN
		{
			aRect.mX = 30;
		}
		return aRect;  // [1051] 原版在这里返回（40AF21～40AF24；不是树肥时 40AF19 jne 40AF89）
		}

	aRect.mX = 30;
	bool usable = true;
	for (int anObject = GameObjectType::OBJECT_TYPE_WATERING_CAN; anObject <= GameObjectType::OBJECT_TYPE_NEXT_GARDEN; anObject++)
	{
		// ֻҪ��һ����ť�����ã������п��ð�ť���е���ʼ������Ϊ 30
		if (anObject != GameObjectType::OBJECT_TYPE_TREE_FOOD && !CanUseGameObject((GameObjectType)anObject))  // [1051] 原版跳过树肥
		{
			usable = false;
		}
	}
	if (usable)
	{
		aRect.mX = 0;
	}

	for (int anObject = GameObjectType::OBJECT_TYPE_WATERING_CAN; anObject < theObjectType; anObject++)
	{
		// ÿ����һ�����С��Ŀ��Ŀ��ð�ť����Ŀ�갴ť�ĺ��������� 70
		if (CanUseGameObject((GameObjectType)anObject))
		{
			aRect.mX += 70;//Sexy::IMAGE_SHOVELBANK->GetWidth();
		}
	}
	return aRect;  // [1051] 原为注解掉的 //return theRect;（40AF89 mov eax,edi）
}
void Board::InitLevel()  //0x40AF90
{
	mMainCounter = 0;
	mEnableGraveStones = false;
	mSodPosition = 0;
	mPrevBoardResult = mApp->mBoardResult;

	// [1051] 原版 40AFBC 在这里直接读 mGameMode（ecx）；40AFDF（内联的 IsAdventureMode）和 InitZombieWaves() 之后的 40B018 都重新读
	if (mApp->mGameMode != GameMode::GAMEMODE_TREE_OF_WISDOM && mApp->mGameMode != GameMode::GAMEMODE_CHALLENGE_ZEN_GARDEN)
	{
		mApp->mMusic->StopAllMusic();
	}
	// ��ֵ��ǰ�ؿ�
	// [1051] 原为 mLevel = mApp->IsAdventureMode() ? mApp->mPlayerInfo->mLevel : 0;。原版 40AFE5～40AFF8 两支各自存 mLevel
	//        （另一支 mov [ebp+5550h],ebx），推测为 if／else。结果相同
	if (mApp->IsAdventureMode())
	{
		mLevel = mApp->mPlayerInfo->GetLevel();
	}
	else
	{
		mLevel = 0;
	}
	// �趨�ؿ�����
	PickBackground();
	// �趨�ؿ�����
	mCurrentWave = 0;  // [1051] 原版在 PickBackground() 与 InitZombieWaves() 之间把波数归零（0x40B007）
	InitZombieWaves();
	// [1051] 原为 GameMode aGameMode = mApp->mGameMode;，以下各处比较 aGameMode。原版 40B27D mov edx,[ecx+7F8h] 在冰道那一支之前重读 mGameMode
	//        （写成区域变量时读的是堆栈上的 [esp+14h]）：推测没有这个区域变量、每处都读 mApp->mGameMode（中间的呼叫都不改 mGameMode）。结果相同
	// �趨�ؿ���ʼ��������
	if (mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_BEGHOULED || mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_BEGHOULED_TWIST ||
		mApp->IsScaryPotterLevel() || mApp->IsWhackAZombieLevel())
	{
		mSunMoney = 0;
	}
	else if (mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_LAST_STAND)
	{
		mSunMoney = 5000;
	}
	else if (mApp->IsIZombieLevel())
	{
		mSunMoney = 150;
	}
	else if (mApp->IsFirstTimeAdventureMode() && mLevel == 1)
	{
		mSunMoney = 150;
	}
	else
	{
		mSunMoney = 50;
	}

	// ��ʼ����ѡ������
	memset(mRowPickingArray, 0, sizeof(mRowPickingArray));
	// ��ʼ��ÿ�еĻ�������
	for (int aRow = 0; aRow < MAX_GRIDSIZEY; aRow++)
	{
		mWaveRowGotLawnMowered[aRow] = -100;
		mIceMinX[aRow] = BOARD_ICE_START;
		mIceTimer[aRow] = 0;
		mIceParticleID[aRow] = ParticleSystemID::PARTICLESYSTEMID_NULL;
		mRowPickingArray[aRow].mItem = aRow;
	}
	// ��ʼ���������
	mNumSunsFallen = 0;
	if (!StageIsNight())
	{
		mSunCountDown = RandRangeInt(425, 700);
	}
	// ��ʼ����Ļ���ż�¼
	// [1051] 原为 memset(mHelpDisplayed, 0, sizeof(mHelpDisplayed))。原版 40B1C3 lea eax,[ebp+55A8h]（写成 memset 时编出来是 ecx），之后的暂存器
	//        （40B1DA ecx、40B1F0 edx）也比写成 memset 时（edx、eax）少推进一格：这里编出来，清零的回圈变成的 memset 不推进暂存器的轮替，明写的会。结果相同
	for (int i = 0; i < NUM_ADVICE_TYPES; i++)
	{
		mHelpDisplayed[i] = false;
	}
	// ��ʼ�����ۼ�����
	mSeedBank->mNumPackets = GetNumSeedsInBank();
	mSeedBank->UpdateWidth();
	for (int i = 0; i < SEEDBANK_MAX; i++)
	{
		SeedPacket* aPacket = &mSeedBank->mSeedPackets[i];
		aPacket->mIndex = i;
		aPacket->mX = GetSeedPacketPositionX(i);
		aPacket->mY = 8;
		aPacket->mPacketType = SeedType::SEED_NONE;
	}
	// �趨�̶�����
	if (mApp->IsSlotMachineLevel())
	{
		TOD_ASSERT(mSeedBank->mNumPackets == 3);
		mSeedBank->mSeedPackets[0].SetPacketType(SeedType::SEED_SUNFLOWER);
		mSeedBank->mSeedPackets[1].SetPacketType(SeedType::SEED_PEASHOOTER);
		mSeedBank->mSeedPackets[2].SetPacketType(SeedType::SEED_SNOWPEA);
	}
	else if (mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_ICE)
	{
		TOD_ASSERT(mSeedBank->mNumPackets == 6);
		mSeedBank->mSeedPackets[0].SetPacketType(SeedType::SEED_PEASHOOTER);
		mSeedBank->mSeedPackets[1].SetPacketType(SeedType::SEED_CHERRYBOMB);
		mSeedBank->mSeedPackets[2].SetPacketType(SeedType::SEED_WALLNUT);
		mSeedBank->mSeedPackets[3].SetPacketType(SeedType::SEED_REPEATER);
		mSeedBank->mSeedPackets[4].SetPacketType(SeedType::SEED_SNOWPEA);
		mSeedBank->mSeedPackets[5].SetPacketType(SeedType::SEED_CHOMPER);
	}
	// [1051] 上游的水族馆这一支排在打地鼠之后。原版 40B317 cmp edx,17h 紧接在冰道（2Ah）之后、I, Zombie 1（3Dh）之前
	else if (mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_ZOMBIQUARIUM)
	{
		TOD_ASSERT(mSeedBank->mNumPackets == 2);  // 上游没有这个断言；测试版 Board::InitLevel 第 1781 行有（在冰道 1771 与 I, Zombie 1 的 1787 之间）
		mSeedBank->mSeedPackets[0].SetPacketType(SeedType::SEED_ZOMBIQUARIUM_SNORKLE);
		mSeedBank->mSeedPackets[1].SetPacketType(SeedType::SEED_ZOMBIQUARIUM_TROPHY);
	}
	else if (mApp->mGameMode == GameMode::GAMEMODE_PUZZLE_I_ZOMBIE_1)
	{
		TOD_ASSERT(mSeedBank->mNumPackets == 3);
		mSeedBank->mSeedPackets[0].SetPacketType(SeedType::SEED_ZOMBIE_NORMAL);
		mSeedBank->mSeedPackets[1].SetPacketType(SeedType::SEED_ZOMBIE_PAIL);
		mSeedBank->mSeedPackets[2].SetPacketType(SeedType::SEED_ZOMBIE_FOOTBALL);
	}
	else if (mApp->mGameMode == GameMode::GAMEMODE_PUZZLE_I_ZOMBIE_2)
	{
		TOD_ASSERT(mSeedBank->mNumPackets == 3);
		mSeedBank->mSeedPackets[0].SetPacketType(SeedType::SEED_ZOMBIE_NORMAL);
		mSeedBank->mSeedPackets[1].SetPacketType(SeedType::SEED_ZOMBIE_SCREEN_DOOR);
		mSeedBank->mSeedPackets[2].SetPacketType(SeedType::SEED_ZOMBIE_PAIL);
	}
	else if (mApp->mGameMode == GameMode::GAMEMODE_PUZZLE_I_ZOMBIE_3)
	{
		TOD_ASSERT(mSeedBank->mNumPackets == 3);
		mSeedBank->mSeedPackets[0].SetPacketType(SeedType::SEED_ZOMBIE_NORMAL);
		mSeedBank->mSeedPackets[1].SetPacketType(SeedType::SEED_ZOMBIE_PAIL);
		mSeedBank->mSeedPackets[2].SetPacketType(SeedType::SEED_ZOMBIE_DIGGER);
	}
	else if (mApp->mGameMode == GameMode::GAMEMODE_PUZZLE_I_ZOMBIE_4)
	{
		TOD_ASSERT(mSeedBank->mNumPackets == 3);
		mSeedBank->mSeedPackets[0].SetPacketType(SeedType::SEED_ZOMBIE_NORMAL);
		mSeedBank->mSeedPackets[1].SetPacketType(SeedType::SEED_ZOMBIE_PAIL);
		mSeedBank->mSeedPackets[2].SetPacketType(SeedType::SEED_ZOMBIE_LADDER);
	}
	else if (mApp->mGameMode == GameMode::GAMEMODE_PUZZLE_I_ZOMBIE_5)
	{
		TOD_ASSERT(mSeedBank->mNumPackets == 4);
		mSeedBank->mSeedPackets[0].SetPacketType(SeedType::SEED_ZOMBIE_NORMAL);
		mSeedBank->mSeedPackets[1].SetPacketType(SeedType::SEED_ZOMBIE_PAIL);
		mSeedBank->mSeedPackets[2].SetPacketType(SeedType::SEED_ZOMBIE_BUNGEE);
		mSeedBank->mSeedPackets[3].SetPacketType(SeedType::SEED_ZOMBIE_BALLOON);
	}
	else if (mApp->mGameMode == GameMode::GAMEMODE_PUZZLE_I_ZOMBIE_6)
	{
		TOD_ASSERT(mSeedBank->mNumPackets == 4);
		mSeedBank->mSeedPackets[0].SetPacketType(SeedType::SEED_ZOMBIE_NORMAL);
		mSeedBank->mSeedPackets[1].SetPacketType(SeedType::SEED_ZOMBIE_POLEVAULTER);
		mSeedBank->mSeedPackets[2].SetPacketType(SeedType::SEED_ZOMBIE_PAIL);
		mSeedBank->mSeedPackets[3].SetPacketType(SeedType::SEED_ZOMBIE_GARGANTUAR);
	}
	else if (mApp->mGameMode == GameMode::GAMEMODE_PUZZLE_I_ZOMBIE_7)
	{
		TOD_ASSERT(mSeedBank->mNumPackets == 4);
		mSeedBank->mSeedPackets[0].SetPacketType(SeedType::SEED_ZOMBIE_NORMAL);
		mSeedBank->mSeedPackets[1].SetPacketType(SeedType::SEED_ZOMBIE_POLEVAULTER);
		mSeedBank->mSeedPackets[2].SetPacketType(SeedType::SEED_ZOMBIE_PAIL);
		mSeedBank->mSeedPackets[3].SetPacketType(SeedType::SEED_ZOMBIE_DANCER);
	}
	else if (mApp->mGameMode == GameMode::GAMEMODE_PUZZLE_I_ZOMBIE_8)
	{
		TOD_ASSERT(mSeedBank->mNumPackets == 6);
		mSeedBank->mSeedPackets[0].SetPacketType(SeedType::SEED_ZOMBIE_IMP);
		mSeedBank->mSeedPackets[1].SetPacketType(SeedType::SEED_ZOMBIE_TRAFFIC_CONE);
		mSeedBank->mSeedPackets[2].SetPacketType(SeedType::SEED_ZOMBIE_PAIL);
		mSeedBank->mSeedPackets[3].SetPacketType(SeedType::SEED_ZOMBIE_BUNGEE);
		mSeedBank->mSeedPackets[4].SetPacketType(SeedType::SEED_ZOMBIE_DIGGER);
		mSeedBank->mSeedPackets[5].SetPacketType(SeedType::SEED_ZOMBIE_LADDER);
	}
	else if (mApp->mGameMode == GameMode::GAMEMODE_PUZZLE_I_ZOMBIE_9)
	{
		TOD_ASSERT(mSeedBank->mNumPackets == 8);
		mSeedBank->mSeedPackets[0].SetPacketType(SeedType::SEED_ZOMBIE_IMP);
		mSeedBank->mSeedPackets[1].SetPacketType(SeedType::SEED_ZOMBIE_TRAFFIC_CONE);
		mSeedBank->mSeedPackets[2].SetPacketType(SeedType::SEED_ZOMBIE_POLEVAULTER);
		mSeedBank->mSeedPackets[3].SetPacketType(SeedType::SEED_ZOMBIE_PAIL);
		mSeedBank->mSeedPackets[4].SetPacketType(SeedType::SEED_ZOMBIE_BUNGEE);
		mSeedBank->mSeedPackets[5].SetPacketType(SeedType::SEED_ZOMBIE_DIGGER);
		mSeedBank->mSeedPackets[6].SetPacketType(SeedType::SEED_ZOMBIE_LADDER);
		mSeedBank->mSeedPackets[7].SetPacketType(SeedType::SEED_ZOMBIE_FOOTBALL);
	}
	else if (mApp->mGameMode == GameMode::GAMEMODE_PUZZLE_I_ZOMBIE_ENDLESS)
	{
		TOD_ASSERT(mSeedBank->mNumPackets == 9);
		mSeedBank->mSeedPackets[0].SetPacketType(SeedType::SEED_ZOMBIE_IMP);
		mSeedBank->mSeedPackets[1].SetPacketType(SeedType::SEED_ZOMBIE_TRAFFIC_CONE);
		mSeedBank->mSeedPackets[2].SetPacketType(SeedType::SEED_ZOMBIE_POLEVAULTER);
		mSeedBank->mSeedPackets[3].SetPacketType(SeedType::SEED_ZOMBIE_PAIL);
		mSeedBank->mSeedPackets[4].SetPacketType(SeedType::SEED_ZOMBIE_BUNGEE);
		mSeedBank->mSeedPackets[5].SetPacketType(SeedType::SEED_ZOMBIE_DIGGER);
		mSeedBank->mSeedPackets[6].SetPacketType(SeedType::SEED_ZOMBIE_LADDER);
		mSeedBank->mSeedPackets[7].SetPacketType(SeedType::SEED_ZOMBIE_FOOTBALL);
		mSeedBank->mSeedPackets[8].SetPacketType(SeedType::SEED_ZOMBIE_DANCER);
	}
	else if (mApp->IsScaryPotterLevel())
	{
		TOD_ASSERT(mSeedBank->mNumPackets == 1);
		mSeedBank->mSeedPackets[0].SetPacketType(SeedType::SEED_CHERRYBOMB);
	}
	// [1051] 原为一支 IsWhackAZombieLevel()、第三格写 IsAdventureMode() ? CHERRYBOMB : ICESHROOM。原版两支：40B7EE call IsWhackAZombieLevel /
	//        test edx,edx（mGameMode）/ jne，三个 SetPacketType（4、0Bh、2）；40B840 再 call 一次 / test edx,edx / je，三个（4、0Bh、0Eh）
	else if (mApp->IsWhackAZombieLevel() && mApp->IsAdventureMode())
	{
		TOD_ASSERT(mSeedBank->mNumPackets == 3);
		mSeedBank->mSeedPackets[0].SetPacketType(SeedType::SEED_POTATOMINE);
		mSeedBank->mSeedPackets[1].SetPacketType(SeedType::SEED_GRAVEBUSTER);
		mSeedBank->mSeedPackets[2].SetPacketType(SeedType::SEED_CHERRYBOMB);
	}
	else if (mApp->IsWhackAZombieLevel() && !mApp->IsAdventureMode())
	{
		TOD_ASSERT(mSeedBank->mNumPackets == 3);
		mSeedBank->mSeedPackets[0].SetPacketType(SeedType::SEED_POTATOMINE);
		mSeedBank->mSeedPackets[1].SetPacketType(SeedType::SEED_GRAVEBUSTER);
		mSeedBank->mSeedPackets[2].SetPacketType(SeedType::SEED_ICESHROOM);
	}
	else if (!ChooseSeedsOnCurrentLevel() && !HasConveyorBeltSeedBank())
	{
		mSeedBank->mNumPackets = GetNumSeedsInBank();
		// ���۴���Ĺؿ�������������п���
		for (int i = 0; i < mSeedBank->mNumPackets; i++)
		{
			mSeedBank->mSeedPackets[i].SetPacketType((SeedType)i);
		}
	}
	// �������ӿؼ����Ϊ�ѱ䶯
	// [1051] 原版 40B8E5 mov ecx,[ebp+10h] / call [edx+28h]：对 mWidgetManager（WidgetContainer +10h）调用 MarkAllDirty
	mWidgetManager->MarkAllDirty();

	mPaused = false;
	mOutOfMoneyCounter = 0;
	if (StageHasFog())
	{
		// [1051] 原为 1065 - LeftFogColumn() * 80（整数）。原版 40B98A fild / 40B998 fmul qword [80.0] / 40B99E fsubr qword [1065.0]
		mFogOffset = 1065 - LeftFogColumn() * 80.0f;
		// [1051] 原为写在 mFogOffset 之前。原版 40B98E 才存 mFogBlownCountDown，内联的 LeftFogColumn 沿用 StageHasFog 读进 eax 的 mGameMode
		//        （40B946 cmp eax,29h）；先存的话 mGameMode 要重读。LeftFogColumn 不读 mFogBlownCountDown，结果相同
		mFogBlownCountDown = 200;
	}
	// �ؿ��淨��صĳ�ʼ��
	mChallenge->InitLevel();
}
void Board::PlaceRake()  //0x40B9C0
{
	if (!mApp->mPlayerInfo->mPurchases[(int)StoreItem::STORE_ITEM_RAKE])
		return;



	// [1051] 原为 int aGridX = 7; 写在判断之前。原版 40BA08 mov edi,7 在砸罐子那一支里、40BA8E mov [esp+10h],7 在另一支判断完之后：两支各自赋值
	int aGridX;
	if (mApp->IsScaryPotterLevel())
	{
		aGridX = 7;

		for (GridItem* aGridItem = NULL; IterateGridItems(aGridItem); )
		{
			if (aGridItem->mGridItemType == GridItemType::GRIDITEM_SCARY_POT)
			{
				if (aGridItem->mGridX <= aGridX && aGridItem->mGridX > 0)  // 测试版 40D810 的行号表在第 1933 行另有一笔（+0059，两个 mGridX 的比较；类型的比较在第 1931 行），据此推测为两层 if
				{
					aGridX = aGridItem->mGridX - 1;
				}
			}
		}
	}
	else
	{
		if (!StageHasZombieWalkInFromRight() || mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_BEGHOULED ||
			mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_BEGHOULED_TWIST || mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_BOBSLED_BONANZA)
			return;




		aGridX = 7;
	}






	int aPickCount = 0;
	TodWeightedArray aPickArray[MAX_GRIDSIZEY];
	for (int aRow = 0; aRow < MAX_GRIDSIZEY; aRow++)
	{
		if (aRow != 5 && mPlantRow[aRow] == PlantRowType::PLANTROW_NORMAL)
		{


			aPickArray[aPickCount].mWeight = 1;
			aPickArray[aPickCount].mItem = aRow;
			aPickCount++;
		}
	}
	if (aPickCount == 0)
		return;



	int aGridY = TodPickFromWeightedArray(aPickArray, aPickCount);
	mApp->mPlayerInfo->mPurchases[(int)StoreItem::STORE_ITEM_RAKE]--;

	GridItem* aRake = mGridItems.DataArrayAlloc();
	aRake->mGridItemType = GridItemType::GRIDITEM_RAKE;
	aRake->mGridX = aGridX;
	aRake->mGridY = aGridY;
	aRake->mPosX = GridToPixelX(aRake->mGridX, aRake->mGridY);
	aRake->mPosY = GridToPixelY(aRake->mGridX, aRake->mGridY);
	aRake->mRenderOrder = MakeRenderOrder(RenderLayer::RENDER_LAYER_GRAVE_STONE, aRake->mGridY, 9);
	// [1051] 原为 CreateRakeReanim(aGridX, aGridY, 0)（把格子座标当成像素）
	Reanimation* aReanim = mApp->AddReanimation(aRake->mPosX + 20, aRake->mPosY, 0, REANIM_RAKE);  // 说明见档尾（Board::PlaceRake）
	aReanim->mAnimRate = 0;
	aReanim->mLoopType = ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD;
	aReanim->mIsAttachment = true;
	aRake->mGridItemReanimID = mApp->ReanimationGetID(aReanim);
	aRake->mGridItemState = GridItemState::GRIDITEM_STATE_RAKE_ATTRACTING;
}

void Board::InitLawnMowers()  //0x40BC70
{
	for (int aRow = 0; aRow < MAX_GRIDSIZEY; aRow++)  // 说明见档尾（Board::InitLawnMowers）
	{
		if ((mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_RESODDED && aRow <= 4) ||
			(mApp->IsAdventureMode() && mLevel == 35) ||   // ����ԭ��û�ж����е��жϣ���ð��ģʽ 4-5 �ؿ��� 6 ��С�Ƴ�
			(mApp->mGameMode != GameMode::GAMEMODE_CHALLENGE_BEGHOULED && mApp->mGameMode != GameMode::GAMEMODE_CHALLENGE_BEGHOULED_TWIST &&
			mApp->mGameMode != GameMode::GAMEMODE_CHALLENGE_ZEN_GARDEN && mApp->mGameMode != GameMode::GAMEMODE_TREE_OF_WISDOM &&
			mApp->mGameMode != GameMode::GAMEMODE_CHALLENGE_LAST_STAND && !mApp->IsScaryPotterLevel() && !mApp->IsSquirrelLevel() &&
			!mApp->IsIZombieLevel() && mApp->mGameMode != GameMode::GAMEMODE_CHALLENGE_ZOMBIQUARIUM &&
			(!StageHasRoof() || mApp->mPlayerInfo->mPurchases[StoreItem::STORE_ITEM_ROOF_CLEANER]) &&
			mPlantRow[aRow] != PlantRowType::PLANTROW_DIRT))  // ��ð��ģʽ 4-5 �ؿ�����ƹ���ģʽ�ؿ���С�Ƴ�
		{









































			LawnMower* aLawnMower = mLawnMowers.DataArrayAlloc();
			aLawnMower->LawnMowerInitialize(aRow);
			aLawnMower->mVisible = false;
		}
	}
}

bool Board::ChooseSeedsOnCurrentLevel()  //0x40BD30
{
	if (mApp->IsChallengeWithoutSeedBank() || HasConveyorBeltSeedBank())
	{
		return false;
	}
	// [1051] 原为四个模式、IsIZombieLevel() || IsSlotMachineLevel()、!IsFirstTimeAdventureMode() || mLevel > 7。原版多出几个重复的判断
	// （前面的 IsChallengeWithoutSeedBank 已经包含，结果相同）：40BD93 mov ecx,[esi+7F8h] 之后比较 2Ah、2Bh（禅境花园）、32h（智慧树）、
	// 14h、18h、17h 六个；40BDB9 call 4537D0、40BDC4 call 4537B0（IsSquirrelLevel）、40BDCF call 453870 三个；
	if (mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_ICE ||  // 40BDD8 test ecx,ecx / je 40BDE0（不是冒险模式直接 return true），冒险模式才 40BDE2 call 454190
		mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_ZEN_GARDEN ||
		mApp->mGameMode == GameMode::GAMEMODE_TREE_OF_WISDOM ||
		mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_BEGHOULED ||
		mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_BEGHOULED_TWIST ||
		mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_ZOMBIQUARIUM)
		return false;
	if (mApp->IsIZombieLevel() || mApp->IsSquirrelLevel() || mApp->IsSlotMachineLevel())
		return false;


	if (!mApp->IsAdventureMode())  // [1051] 不是冒险模式的 return true 自己一句：原版 40BDDA je 40BDE0 之后紧接 40BDDC mov al,1 / ret，后面两个条件 40BDE9 je、40BDF2 jg 跳回 40BDDC
	{
		return true;
	}

	if ((!mApp->IsFirstTimeAdventureMode() || mLevel > 7))





		return true;
	return false;
}

void Board::StartLevel()  //0x40BE00  // 名字照测试版 PDB：aFileName
{
	mCoinBankFadeCount = 0;
	mApp->mLastLevelStats->Reset();
	mChallenge->StartLevel();

	// [1051] 原为一个 if 包住三句。原版 40BE00：40BE34～40BE4E 判断一次、删存档，40BE90～40BEB0
	// 解构字串之后重读 mGameMode / mSurvivalStage 再判断一次——是两个条件相同的 if；
	// 40BE73 lea eax,[esp+4] 重新取字串位址交给 EraseFile（具名的区域变数；暂存物件会直接沿用回传的 eax）
	if (mApp->IsSurvivalMode() && mChallenge->mSurvivalStage > 0)
	{
		std::string aFileName = GetSavedGameName(mApp->mGameMode, mApp->mPlayerInfo->mId);
		mApp->EraseFile(aFileName);
	}
	if (mApp->IsSurvivalMode() && mChallenge->mSurvivalStage > 0)
	{
		FreezeEffectsForCutscene(false);
		mApp->mSoundSystem->GamePause(false);
	}

	if (mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_ICE || 
		mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_ZEN_GARDEN || 
		mApp->mGameMode == GameMode::GAMEMODE_TREE_OF_WISDOM ||
		mApp->mGameMode == GameMode::GAMEMODE_UPSELL || 
		mApp->mGameMode == GameMode::GAMEMODE_INTRO || 
		mApp->IsFinalBossLevel())
		return;

	mApp->mMusic->StartGameMusic();
}


//0x40BF10
LawnMower* Board::GetBottomLawnMower()
{
	LawnMower* aBottomMower = NULL;  // [1051] 上游先宣告 aLawnMower。原版 40BF13 xor edi,edi（aBottomMower）在前，40BF19 mov [esp+8],edi 拿它给 aLawnMower 清零
	for (LawnMower* aLawnMower = NULL; IterateLawnMowers(aLawnMower); )
	{

		if (aLawnMower->mMowerState == LawnMowerState::MOWER_TRIGGERED || aLawnMower->mMowerState == LawnMowerState::MOWER_SQUISHED)
			continue;



		if (aBottomMower == NULL || aBottomMower->mRow < aLawnMower->mRow)
		{
			aBottomMower = aLawnMower;
		}
	}

	return aBottomMower;
}




//0x40BF60
void Board::UpdateLevelEndSequence()
{
	if (mNextSurvivalStageCounter > 0)
	{
		if (!IsScaryPotterDaveTalking())
		{
			mNextSurvivalStageCounter--;
			if (mApp->IsAdventureMode() && mApp->IsScaryPotterLevel() && mNextSurvivalStageCounter == 300)
			{
				mApp->CrazyDaveEnter();
				// [1051] 原为引数里写 ?:（neg / sbb / and / add）。原版 40BFE6 jne / 40BFE8 push 0A8Ch / jmp / 40BFEF push 0AF0h / 40BFF4 call（两支各自呼叫、尾巴合并）。结果相同
				if (mChallenge->mSurvivalStage == 0)
					mApp->CrazyDaveTalkIndex(2700);
				else
					mApp->CrazyDaveTalkIndex(2800);
				mChallenge->PuzzleNextStageClear();
				mNextSurvivalStageCounter = 100;
			}
		}

		if (mNextSurvivalStageCounter == 1 && mApp->IsSurvivalMode())
		{
			if (mApp->IsSurvivalMode())  // [1051] 原为没有这一层。原版 40C032～40C03C 再判断一次生存模式（结果相同）
				TryToSaveGame();
		}

		if (!mNextSurvivalStageCounter)
		{
			// [1051] 原版是平铺的判断：砸罐子的最终阶段会落到后面的分支（0x40C051）
			if (mApp->IsScaryPotterLevel() && mApp->IsAdventureMode())
				return;

			if (mApp->IsScaryPotterLevel() && !IsFinalScaryPotterStage())
			{
				mChallenge->PuzzleNextStageClear();
				mChallenge->ScaryPotterPopulate();
			}
			else if (mApp->IsEndlessIZombie(mApp->mGameMode))  // 原为 LawnApp::IsEndlessIZombie(…)（那时是 static）
			{
				mChallenge->PuzzleNextStageClear();
				mChallenge->IZombieInitLevel();
			}
			else if (mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_LAST_STAND)
			{
				ClearAdvice(AdviceType::ADVICE_NONE);
			}
			else
			{
				mLevelComplete = true;
				RemoveZombiesForRepick();
			}
			return;
		}
	}

	if (mBoardFadeOutCounter < 0)
		return;

	mBoardFadeOutCounter--;
	if (mBoardFadeOutCounter == 0)
	{
		mLevelComplete = true;
		return;
	}
	if (mBoardFadeOutCounter == 300)
	{
		// [1051] 原为两项直接写在 if 的 && 里。原版 40C15E call 之后 40C163～40C186 先算出 cl，再 40C188 test al
		bool aRepick = IsSurvivalStageWithRepick();
		bool aFlagLevel = mLevel == 9 || mLevel == 19 || mLevel == 29 || mLevel == 39 || mLevel == 49;
		if (!aRepick && !aFlagLevel)
		{
			mApp->PlaySample(Sexy::SOUND_LIGHTFILL);
		}
	}

	if (mScoreNextMowerCounter > 0)
	{
		mScoreNextMowerCounter--;
		if (mScoreNextMowerCounter)
		{
			return;
		}
	}

	if (CanDropLoot() && !IsSurvivalStageWithRepick())
	{
		mScoreNextMowerCounter = LAWN_MOWER_COIN_DELAY;
		LawnMower* aLawnMower = GetBottomLawnMower();
		if (aLawnMower)
		{
			AddCoin(aLawnMower->mPosX + 40, aLawnMower->mPosY + 40, CoinType::COIN_GOLD, CoinMotion::COIN_MOTION_LAWNMOWER_COIN);
			SoundInstance* aSoundInstance = mApp->mSoundManager->GetSoundInstance(Sexy::SOUND_POINTS);
			if (aSoundInstance)
			{
				aSoundInstance->Play(false, true);
				// [1051] 原为 6 - CountUntriggerLawnMowers()（整数）。原版 40C256 fild / 40C25A fsubr qword [6.0]
				float aPitch = ClampFloat(6.0f - CountUntriggerLawnMowers(), 0.0f, 6.0f);
				aSoundInstance->AdjustPitch(aPitch);
			}
			aLawnMower->Die();
		}
	}
}

//0x40C2C0
void Board::CompleteEndLevelSequenceForSaving()
{
	if (CanDropLoot())
	{
		for (LawnMower* aLawnMower = NULL; IterateLawnMowers(aLawnMower); )
		{
			if (aLawnMower->mMowerState != LawnMowerState::MOWER_TRIGGERED && aLawnMower->mMowerState != LawnMowerState::MOWER_SQUISHED)
			{
				int aCoinValue = Coin::GetCoinValue(CoinType::COIN_GOLD);
				mApp->mPlayerInfo->AddCoins(aCoinValue);
				mCoinsCollected += aCoinValue;
			}
		}
	}

	for (Coin* aCoin = NULL; IterateCoins(aCoin); )
	{
		if (aCoin->mIsBeingCollected)
		{
			aCoin->ScoreCoin();
		}
		else
		{
			aCoin->Die();
		}
	}
	
	mApp->UpdatePlayerProfileForFinishingLevel();
}




































//0x40C3E0
void Board::FadeOutLevel()
{
	if (mApp->mGameScene != GameScenes::SCENE_PLAYING)
	{
		RefreshSeedPacketFromCursor();
		mApp->mLastLevelStats->mUnusedLawnMowers = 0;
		mLevelComplete = true;
		return;  // [1051] 原版在这里返回
		}

		bool aNeedSoundEffect = true;
	if (mApp->IsScaryPotterLevel() && !IsFinalScaryPotterStage())
	{
		aNeedSoundEffect = false;
	}
	else if (IsSurvivalStageWithRepick() || IsLastStandStageWithRepick() || mApp->IsEndlessIZombie(mApp->mGameMode))
	{
		aNeedSoundEffect = false;
	}
	if (aNeedSoundEffect)
	{
		mApp->mMusic->StopAllMusic();
		if (mApp->IsAdventureMode() && mLevel == 50)
		{
			mApp->PlayFoley(FoleyType::FOLEY_FINALFANFARE);
		}
		else if (mApp->TrophiesNeedForGoldSunflower() == 1)
		{
			mApp->PlayFoley(FoleyType::FOLEY_FINALFANFARE);
		}
		else
		{
			mApp->PlayFoley(FoleyType::FOLEY_WINMUSIC);
		}
	}

	// [1051] 原为一个 if (IsScaryPotterLevel() && !IsFinalScaryPotterStage())，里面再分冒险模式／?: 选字串。原版是三段：
	//        40C5A1 cmp ebp,3Ch（无尽，没有再判断 IsFinalScaryPotterStage）；40C6BA test ebp,ebp / 40C6C0 call IsScaryPotterLevel / 40C6CB call IsFinalScaryPotterStage（冒险模式）；
	//        40C6FB 起内联的 IsScaryPotterLevel / 40C721 call IsFinalScaryPotterStage（其余，字串只有 [ADVICE_3_IN_A_ROW]）。无尽模式 IsFinalScaryPotterStage 一定是 false：结果相同
	if (mApp->IsEndlessScaryPotter(mApp->mGameMode))
	{
		mLevelAwardSpawned = true;
		mNextSurvivalStageCounter = 500;
		SexyString aMessage = TodReplaceNumberString(_S("[ADVICE_MORE_SCARY_POTS]"), _S("{STREAK}"), mChallenge->mSurvivalStage + 1);
		PuzzleSaveStreak();
		ClearAdvice(AdviceType::ADVICE_NONE);
		DisplayAdvice(aMessage, MessageStyle::MESSAGE_STYLE_BIG_MIDDLE, AdviceType::ADVICE_NONE);
		return;
	}

	if (mApp->IsAdventureMode() && mApp->IsScaryPotterLevel() && !IsFinalScaryPotterStage())
	{
		mNextSurvivalStageCounter = 500;
		ClearAdvice(AdviceType::ADVICE_NONE);
		return;
	}

	if (mApp->IsScaryPotterLevel() && !IsFinalScaryPotterStage())
	{
		mLevelAwardSpawned = true;
		mNextSurvivalStageCounter = 500;
		SexyString aMessage = TodReplaceNumberString(_S("[ADVICE_3_IN_A_ROW]"), _S("{STREAK}"), mChallenge->mSurvivalStage + 1);
		PuzzleSaveStreak();
		ClearAdvice(AdviceType::ADVICE_NONE);
		DisplayAdvice(aMessage, MessageStyle::MESSAGE_STYLE_BIG_MIDDLE, AdviceType::ADVICE_NONE);
		return;
	}

	if (mApp->IsEndlessIZombie(mApp->mGameMode))
	{
		mNextSurvivalStageCounter = 500;
		SexyString aMessage = TodReplaceNumberString(_S("[ADVICE_MORE_IZOMBIE]"), _S("{STREAK}"), mChallenge->mSurvivalStage + 1);
		PuzzleSaveStreak();
		ClearAdvice(AdviceType::ADVICE_NONE);
		DisplayAdvice(aMessage, MessageStyle::MESSAGE_STYLE_BIG_MIDDLE, AdviceType::ADVICE_NONE);
		return;
	}

	if (IsLastStandStageWithRepick())
	{
		mNextSurvivalStageCounter = 500;
		mChallenge->LastStandCompletedStage();
		return;
	}

	if (!IsSurvivalStageWithRepick())
	{
		RefreshSeedPacketFromCursor();
		mApp->mLastLevelStats->mUnusedLawnMowers = CountUntriggerLawnMowers();

		mBoardFadeOutCounter = 600;
		if (mLevel == 9 || mLevel == 19 || mLevel == 29 || mLevel == 39 || mLevel == 49)
		{
			mBoardFadeOutCounter = 500;
		}

		if (CanDropLoot())
		{
			mScoreNextMowerCounter = LAWN_MOWER_COIN_START;
		}

		for (Coin* aCoin = NULL; IterateCoins(aCoin); )
		{
			aCoin->TryAutoCollectAfterLevelAward();
		}
	}
	else
	{
		TOD_ASSERT(mApp->IsSurvivalMode());
		mNextSurvivalStageCounter = 500;
		DisplayAdvice(_S("[ADVICE_MORE_ZOMBIES]"), MessageStyle::MESSAGE_STYLE_BIG_MIDDLE, AdviceType::ADVICE_NONE);
		mApp->mMusic->FadeOut(500);
		mApp->PlaySample(Sexy::SOUND_HUGE_WAVE);
		for (int aRow = 0; aRow < MAX_GRIDSIZEY; aRow++)
		{
			// [1051] 原为直接指定 mIceTimer[aRow] = mNextSurvivalStageCounter;。原版 40C9D0～40C9DA：mov ecx,[edi+5604h] / cmp [eax],ecx / jle / mov [eax],ecx
			//        ——只在比 mNextSurvivalStageCounter 大时才写（写入后的值和 min 相同）
			if (mIceTimer[aRow] > mNextSurvivalStageCounter)
				mIceTimer[aRow] = mNextSurvivalStageCounter;
		}
	}

	mApp->SetCursor(CURSOR_POINTER);
}




//0x40CA10
void Board::DisplayAdviceAgain(const SexyString& theAdvice, MessageStyle theMessageStyle, AdviceType theHelpIndex)
{
	if (theHelpIndex != AdviceType::ADVICE_NONE && mHelpDisplayed[theHelpIndex])  // [1051] 原为成立就直接写 false。原版 40CA10 cmp byte ptr [ebx+edi+55A8h],0 / je 40CA2D 之后才写 0、40CA23 再比一次（内联处 SeedChooserScreen::UpdateViewLawn 484CA3～484CBE 同）：已经是 true 时才写
	{
		mHelpDisplayed[theHelpIndex] = false;
	}

	DisplayAdvice(theAdvice, theMessageStyle, theHelpIndex);
}

void Board::DisplayAdvice(const SexyString& theAdvice, MessageStyle theMessageStyle, AdviceType theHelpIndex)  // 说明见档尾（Board::DisplayAdvice）
{
	if (theHelpIndex != AdviceType::ADVICE_NONE)
	{
		if (mHelpDisplayed[theHelpIndex])
			return;




		mHelpDisplayed[theHelpIndex] = true;
	}

	mAdvice->SetLabel(theAdvice, theMessageStyle);
	mHelpIndex = theHelpIndex;
}

void Board::ClearAdviceImmediately()  //0x40CA50
{
	ClearAdvice(AdviceType::ADVICE_NONE);
	mAdvice->mDuration = 0;
}

void Board::ClearAdvice(AdviceType theHelpIndex)  //0x40CAB0
{
	if (theHelpIndex != AdviceType::ADVICE_NONE && theHelpIndex != mHelpIndex)
	{
		return;
	}


	mAdvice->ClearLabel();
	mHelpIndex = AdviceType::ADVICE_NONE;
}

Coin* Board::AddCoin(int theX, int theY, CoinType theCoinType, CoinMotion theCoinMotion)  //0x40CB10
{
	Coin* aCoin = mCoins.DataArrayAlloc();
	aCoin->CoinInitialize(theX, theY, theCoinType, theCoinMotion);

	if (mApp->IsFirstTimeAdventureMode() && mLevel == 1)
	{
		DisplayAdvice(_S("[ADVICE_CLICK_ON_SUN]"), MessageStyle::MESSAGE_STYLE_TUTORIAL_LEVEL1_STAY, AdviceType::ADVICE_CLICK_ON_SUN);
	}
	return aCoin;

}
bool Board::IsPlantInCursor()  //0x40CCE0
{
	if (
		mCursorObject->mCursorType == CursorType::CURSOR_TYPE_PLANT_FROM_BANK || 
		mCursorObject->mCursorType == CursorType::CURSOR_TYPE_PLANT_FROM_USABLE_COIN || 
		mCursorObject->mCursorType == CursorType::CURSOR_TYPE_PLANT_FROM_GLOVE || 
		mCursorObject->mCursorType == CursorType::CURSOR_TYPE_PLANT_FROM_DUPLICATOR || 
		mCursorObject->mCursorType == CursorType::CURSOR_TYPE_PLANT_FROM_WHEEL_BARROW)
	{
		return true;
	}


	return false;

}

SeedType Board::GetSeedTypeInCursor()  //0x40CD10
{

	if (mCursorObject->mCursorType == CursorType::CURSOR_TYPE_WHEEELBARROW && mApp->mZenGarden->GetPottedPlantInWheelbarrow())  // [1051] 原为先存进 aPottedPlant 再判断。原版调用了两次 GetPottedPlantInWheelbarrow（40CD2F 判断、40CD3A 取 mSeedType）
	{

		return mApp->mZenGarden->GetPottedPlantInWheelbarrow()->mSeedType;
	}

	if (!IsPlantInCursor())
	{
		return SeedType::SEED_NONE;
	}
	// 原为 return mCursorObject->mType == SEED_IMITATER ? mCursorObject->mImitaterType : mCursorObject->mType;。
	if (mCursorObject->mType == SeedType::SEED_IMITATER)  //        测试版 408659 mov esi,[esi+138h]；写成 ?: 时放进 ecx（4 条指令不同），写成 if／return 与测试版逐条相同

		return mCursorObject->mImitaterType;
	return mCursorObject->mType;


}

void Board::RefreshSeedPacketFromCursor()  //0x40CD80
{
	if (mCursorObject->mCursorType == CursorType::CURSOR_TYPE_PLANT_FROM_USABLE_COIN)
	{
		Coin* aCoin = mCoins.DataArrayGet(mCursorObject->mCoinID);  // [1051] 原为 DataArrayTryToGet；原版不检查（40CD94 and eax,0FFFFh）
		aCoin->DroppedUsableSeed();
	}








	else if (mCursorObject->mCursorType == CursorType::CURSOR_TYPE_PLANT_FROM_BANK)
	{
		TOD_ASSERT(mCursorObject->mSeedBankIndex >= 0 && mCursorObject->mSeedBankIndex < mSeedBank->mNumPackets);
		SeedPacket* aPacket = &mSeedBank->mSeedPackets[mCursorObject->mSeedBankIndex];
		aPacket->Activate();
	}

	ClearCursor();
}

bool Board::IsPoolSquare(int theGridX, int theGridY)  //0x40CE00
{
	if (theGridX < 0 || theGridY < 0)
	{
		return false;
	}

	if (mGridSquareType[theGridX][theGridY] == GridSquareType::GRIDSQUARE_POOL)  // 测试版的这个函数没有这一句断言：TOD_ASSERT(theGridX < GRIDSIZEX && theGridY < MAX_GRIDSIZEY);（测试版 Board::IsPoolSquare 没有 TodAssertFailed 呼叫）
		return true;
	return false;





}

Plant* Board::NewPlant(int theGridX, int theGridY, SeedType theSeedType, SeedType theImitaterType)  //0x40CE20
{
	Plant* aPlant = mPlants.DataArrayAlloc();
	aPlant->mIsOnBoard = true;
	aPlant->PlantInitialize(theGridX, theGridY, theSeedType, theImitaterType);
	return aPlant;
}

void Board::DoPlantingEffects(int theGridX, int theGridY, Plant* thePlant)  //0x40CE60
{
	int aXPos = GridToPixelX(theGridX, theGridY) + 41;
	int aYPos = GridToPixelY(theGridX, theGridY) + 74;

	if (thePlant)
	{
		if (thePlant->mSeedType == SeedType::SEED_LILYPAD)
		{
			aYPos += 15;
		}
		else if (thePlant->mSeedType == SeedType::SEED_FLOWERPOT)
		{
			aYPos += 30;
		}
	}
	
	if (mBackground == BackgroundType::BACKGROUND_GREENHOUSE)
	{
		mApp->PlayFoley(FoleyType::FOLEY_CERAMIC);
	}
	else if (mBackground == BackgroundType::BACKGROUND_ZOMBIQUARIUM)
	{
		mApp->PlayFoley(FoleyType::FOLEY_PLANT_WATER);
	}
	else if (Plant::IsFlying(thePlant->mSeedType))
	{
		mApp->PlayFoley(FoleyType::FOLEY_PLANT);
	}
	else if (IsPoolSquare(theGridX, theGridY))
	{
		mApp->PlayFoley(FoleyType::FOLEY_PLANT_WATER);
		mApp->AddTodParticle(aXPos, aYPos, RenderLayer::RENDER_LAYER_TOP, ParticleEffect::PARTICLE_PLANTING_POOL);
	}
	else
	{
		mApp->PlayFoley(FoleyType::FOLEY_PLANT);
		mApp->AddTodParticle(aXPos, aYPos, RenderLayer::RENDER_LAYER_TOP, ParticleEffect::PARTICLE_PLANTING);
	}
}

Plant* Board::AddPlant(int theGridX, int theGridY, SeedType theSeedType, SeedType theImitaterType)  //0x40D120
{
	Plant* aPlant = NewPlant(theGridX, theGridY, theSeedType, theImitaterType);

	DoPlantingEffects(theGridX, theGridY, aPlant);

	mChallenge->PlantAdded(aPlant);

	int aSunPlantsCount = CountPlantByType(SeedType::SEED_SUNSHROOM) + CountPlantByType(SeedType::SEED_SUNFLOWER);
	if (aSunPlantsCount > mMaxSunPlants)
	{
		mMaxSunPlants = aSunPlantsCount;  //mMaxSunPlants = max(aSunPlantsCount, mMaxSunPlants);
	}

	return aPlant;
}

Plant* Board::GetPumpkinAt(int theGridX, int theGridY)  //0x40D1A0
{
	for (Plant* aPlant = NULL; IteratePlants(aPlant); )
	{

		if (aPlant->mPlantCol != theGridX || aPlant->mRow != theGridY)
		{
			continue;
		}

		if (aPlant->NotOnGround())
		{
			continue;
		}

		if (aPlant->mSeedType == SeedType::SEED_PUMPKINSHELL)
		{
			return aPlant;
		}
	}

	return NULL;
}

Plant* Board::GetFlowerPotAt(int theGridX, int theGridY)  //0x40D220
{
	for (Plant* aPlant = NULL; IteratePlants(aPlant); )
	{

		if (aPlant->mPlantCol != theGridX || aPlant->mRow != theGridY)
		{
			continue;
		}

		if (aPlant->NotOnGround())
		{
			continue;
		}

		if (aPlant->mSeedType == SeedType::SEED_FLOWERPOT)
		{
			return aPlant;
		}
	}

	return NULL;
}

void Board::GetPlantsOnLawn(int theGridX, int theGridY, PlantsOnLawn* thePlantOnLawn)  //0x40D2A0
{
	thePlantOnLawn->mUnderPlant = NULL;
	thePlantOnLawn->mPumpkinPlant = NULL;
	thePlantOnLawn->mFlyingPlant = NULL;
	thePlantOnLawn->mNormalPlant = NULL;


	if (theGridX < 0 || theGridX >= GRIDSIZEX || theGridY < 0 || theGridY >= MAX_GRIDSIZEY)
		return;



	if (mApp->IsWallnutBowlingLevel() && !mCutScene->IsInShovelTutorial())
		return;



	for (Plant* aPlant = NULL; IteratePlants(aPlant); )
	{
		SeedType aSeedType = aPlant->mSeedType;

		if (aPlant->mSeedType == SeedType::SEED_IMITATER && aPlant->mImitaterType != SeedType::SEED_NONE)  // [1051] 原为 aSeedType == …。原版没有把这个比较和后面对 aSeedType 的比较串起来（0x40D315 je 0x40D319）
		{
			aSeedType = aPlant->mImitaterType;
		}

		if (aSeedType == SeedType::SEED_COBCANNON)  // ���ֲ���Ƿ�λ��Ŀ������� [1051] 原为先单独判断 mRow。原版把行的比较放在各自的列比较之后（0x40D32C、0x40D33C）
		{


			if (aPlant->mPlantCol < theGridX - 1 || aPlant->mPlantCol > theGridX || aPlant->mRow != theGridY)
			{
				continue;
			}
		}
		else if (aPlant->mPlantCol != theGridX ||
			aPlant->mRow != theGridY)
		{
			continue;
		}

		if (aPlant->NotOnGround())
		{
			continue;
		}

		if (Plant::IsFlying(aSeedType))  // ��ֲ��д�� thePlantOnLawn �ļ�¼
		{
			TOD_ASSERT(thePlantOnLawn->mFlyingPlant == NULL);  // 断言原文照测试版 40DB80
			thePlantOnLawn->mFlyingPlant = aPlant;
		}
		else if (aSeedType == SeedType::SEED_FLOWERPOT)  // [1051] 原为和睡莲的条件写在同一个 if 里。原版两处各有自己的 mov [ebx],esi（0x40D35F、0x40D377）
		{
			TOD_ASSERT(thePlantOnLawn->mUnderPlant == NULL);  // 断言原文照测试版 40DB80
			thePlantOnLawn->mUnderPlant = aPlant;
		}
		else if (aSeedType == SeedType::SEED_LILYPAD)
		{
			if (mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_ZEN_GARDEN)
			{

				TOD_ASSERT(thePlantOnLawn->mNormalPlant == NULL);
				thePlantOnLawn->mNormalPlant = aPlant;
			}
			else
			{
				TOD_ASSERT(thePlantOnLawn->mUnderPlant == NULL);  // 断言原文照测试版 40DB80
				thePlantOnLawn->mUnderPlant = aPlant;
			}
		}
		else if (aSeedType == SeedType::SEED_PUMPKINSHELL)
		{
			TOD_ASSERT(thePlantOnLawn->mPumpkinPlant == NULL);  // 断言原文照测试版 40DB80
			thePlantOnLawn->mPumpkinPlant = aPlant;
		}
		else
		{
			TOD_ASSERT(thePlantOnLawn->mNormalPlant == NULL);  // 断言原文照测试版 40DB80
			thePlantOnLawn->mNormalPlant = aPlant;
		}
	}
}



















































































Plant* Board::GetTopPlantAt(int theGridX, int theGridY, PlantPriority thePriority)
{
	if (theGridX < 0 || theGridX >= GRIDSIZEX || theGridY < 0 || theGridY >= MAX_GRIDSIZEY)
		return NULL;

	if (mApp->IsWallnutBowlingLevel() && !mCutScene->IsInShovelTutorial())
		return NULL;

	PlantsOnLawn aPlantOnLawn;
	GetPlantsOnLawn(theGridX, theGridY, &aPlantOnLawn);

	// 原为 switch（跳跃表 cmp eax,9 / ja / jmp [4*eax+TABLE]）。测试版 40DE00（board.cpp 2802～2940）是一串 if，
	//        判断的次序 7、9、8、6、0、1、2、3 或 5、4、其余断言（行号 0B7Ch）
	if (thePriority == PlantPriority::TOPPLANT_ONLY_FLYING)
	{
		return aPlantOnLawn.mFlyingPlant;
	}
	else if (thePriority == PlantPriority::TOPPLANT_ONLY_UNDER_PLANT)
	{
		return aPlantOnLawn.mUnderPlant;
	}
	else if (thePriority == PlantPriority::TOPPLANT_ONLY_PUMPKIN)
	{
		return aPlantOnLawn.mPumpkinPlant;
	}
	else if (thePriority == PlantPriority::TOPPLANT_ONLY_NORMAL_POSITION)
	{
		return aPlantOnLawn.mNormalPlant;
	}
	else if (thePriority == PlantPriority::TOPPLANT_EATING_ORDER)
	{
		if (aPlantOnLawn.mPumpkinPlant)							return aPlantOnLawn.mPumpkinPlant;
		else if (aPlantOnLawn.mNormalPlant)						return aPlantOnLawn.mNormalPlant;
		else													if (aPlantOnLawn.mUnderPlant)	return aPlantOnLawn.mUnderPlant;
		// [1051] 原为 else return aPlantOnLawn.mUnderPlant;（下面四支同样）。原版内联处 MouseHitTestPlant 41167D、SquirrelChew 42BD2B：
		//        最后一株先 test / je 到为空的那一支，其余在汇合处再 test＝最后一株为空时回传 NULL 常数（结果相同）
		return NULL;
	}
	else if (thePriority == PlantPriority::TOPPLANT_DIGGING_ORDER)
	{
		if (aPlantOnLawn.mNormalPlant)							return aPlantOnLawn.mNormalPlant;
		else													if (aPlantOnLawn.mUnderPlant)	return aPlantOnLawn.mUnderPlant;
		return NULL;
	}
	else if (thePriority == PlantPriority::TOPPLANT_BUNGEE_ORDER)
	{
		// 测试版 40DEA3～40DEB7（2866～2869）这里先有一句：南瓜与一般植物都在、一般植物是香蒲（mSeedType == 2Bh）时回传南瓜。
		//        1051 没有：用 BUNGEE_ORDER 的 Plant::Die、CountBungeesTargetingSunFlowers、PickBungeeZombieTarget、BungeeStealTarget
		//        照这里的写法都和原版逐字节相同＝版本差异，照 1051
		if (aPlantOnLawn.mFlyingPlant)							return aPlantOnLawn.mFlyingPlant;
		else if (aPlantOnLawn.mNormalPlant)						return aPlantOnLawn.mNormalPlant;
		else if (aPlantOnLawn.mPumpkinPlant)					return aPlantOnLawn.mPumpkinPlant;
		else													if (aPlantOnLawn.mUnderPlant)	return aPlantOnLawn.mUnderPlant;
		return NULL;
	}
	else if (thePriority == PlantPriority::TOPPLANT_CATAPULT_ORDER || thePriority == PlantPriority::TOPPLANT_ANY)
	{
		if (aPlantOnLawn.mFlyingPlant)							return aPlantOnLawn.mFlyingPlant;
		else if (aPlantOnLawn.mNormalPlant)						return aPlantOnLawn.mNormalPlant;
		else if (aPlantOnLawn.mPumpkinPlant)					return aPlantOnLawn.mPumpkinPlant;
		else													if (aPlantOnLawn.mUnderPlant)	return aPlantOnLawn.mUnderPlant;
		return NULL;
	}
	else if (thePriority == PlantPriority::TOPPLANT_ZEN_TOOL_ORDER)
	{
		if (aPlantOnLawn.mFlyingPlant)							return aPlantOnLawn.mFlyingPlant;
		else if (aPlantOnLawn.mPumpkinPlant)					return aPlantOnLawn.mPumpkinPlant;
		else if (aPlantOnLawn.mNormalPlant)						return aPlantOnLawn.mNormalPlant;
		else													if (aPlantOnLawn.mUnderPlant)	return aPlantOnLawn.mUnderPlant;
		return NULL;
	}

	TOD_ASSERT();
}

//0x40D3A0
int Board::CountSunFlowers()
{
	int aCount = 0;

	for (Plant* aPlant = NULL; IteratePlants(aPlant); )
	{
		if (aPlant->MakesSun())
		{



			aCount++;
		}
	}
	return aCount;
}

int Board::CountPlantByType(SeedType theSeedType)  //0x40D3F0
{
	int aCount = 0;

	for (Plant* aPlant = NULL; IteratePlants(aPlant); )
	{
		if (aPlant->mSeedType == theSeedType)
		{



			aCount++;
		}
	}
	return aCount;
}

int Board::CountEmptyPotsOrLilies(SeedType theSeedType)  //0x40D430
{
	int aCount = 0;

	for (Plant* aPlant = NULL; IteratePlants(aPlant); )
	{
		if (aPlant->mSeedType != theSeedType)
		{
			continue;
		}

		if (GetTopPlantAt(aPlant->mPlantCol, aPlant->mRow, PlantPriority::TOPPLANT_ONLY_NORMAL_POSITION))
		{
			continue;
		}

		aCount++;
	}

	return aCount;
}

bool Board::IsValidCobCannonSpotHelper(int theGridX, int theGridY)  //0x40D4F0
{
	PlantsOnLawn aPlantOnLawn;
	GetPlantsOnLawn(theGridX, theGridY, &aPlantOnLawn);

	if (aPlantOnLawn.mPumpkinPlant)
	{
		return false;
	}
	// [1051] 原为先判断玉米投手，再 return mEasyPlantingCheat && CanPlantAt(…) == PLANTING_OK;。原版先判断 mEasyPlantingCheat（40D513），两支各自判断玉米投手（40D524、40D535）
	if (!mApp->mEasyPlantingCheat)  // 说明见档尾（Board::IsValidCobCannonSpotHelper）
	{
		if (aPlantOnLawn.mNormalPlant && aPlantOnLawn.mNormalPlant->mSeedType == SeedType::SEED_KERNELPULT)




			return true;
		return false;
	}

	if (aPlantOnLawn.mNormalPlant && aPlantOnLawn.mNormalPlant->mSeedType == SeedType::SEED_KERNELPULT)
	{
		return true;
	}

	if (CanPlantAt(theGridX, theGridY, SeedType::SEED_KERNELPULT) == PlantingReason::PLANTING_OK)
		return true;
	return false;




}

bool Board::IsValidCobCannonSpot(int theGridX, int theGridY)  //0x40D550
{

	if (!IsValidCobCannonSpotHelper(theGridX, theGridY) || !IsValidCobCannonSpotHelper(theGridX + 1, theGridY))
	{
		return false;
	}
	// [1051] 原为 return !GetFlowerPotAt(x, y) == !GetFlowerPotAt(x + 1, y); 一句。原版 40D587 push ebx（x）先调用、40D592 setne byte ptr [esp+17h]
	bool aHasPotLeft = GetFlowerPotAt(theGridX, theGridY) != NULL;  // 存进 bool，再调用 x + 1（40D591 push edi）、setne al / cmp：左边先存进 bool 局部变量
	bool aHasPotRight = GetFlowerPotAt(theGridX + 1, theGridY) != NULL;

	if (aHasPotLeft == aHasPotRight)
		return true;
	return false;




}

bool Board::HasValidCobCannonSpot()  //0x40D5C0
{
	for (Plant* aPlant = NULL; IteratePlants(aPlant); )
	{
		if (aPlant->mSeedType != SeedType::SEED_KERNELPULT)
		{
			continue;
		}

		if (IsValidCobCannonSpot(aPlant->mPlantCol, aPlant->mRow))
		{
			return true;
		}
	}

	return false;
}

Projectile* Board::AddProjectile(int theX, int theY, int aRenderOrder, int theRow, ProjectileType projectileType)  //0x40D620  // 名字照测试版 PDB：theRenderOrder→aRenderOrder、theProjectileType→projectileType
{
	Projectile* aProjectile = mProjectiles.DataArrayAlloc();
	aProjectile->ProjectileInitialize(theX, theY, aRenderOrder, theRow, projectileType);

	return aProjectile;
}

bool Board::CanZombieSpawnOnLevel(ZombieType theZombieType, int theLevel)  //0x40D660
{
	const ZombieDefinition& aZombieDef = GetZombieDefinition(theZombieType);
	// [1051] 下面 mStartingLevel 与 mPickWeight 两个 if 原为一个 ||。原版 40D6A3 jge 之后紧接 xor al,al / ret（第一个条件自己的出口）
	if (theZombieType == ZombieType::ZOMBIE_YETI)
	{
		return gLawnApp->CanSpawnYetis();  // [1051] 内联 CanSpawnYetis（40D675～40D69F）。合并后的 xor al,al / ret 留在函数自己的 return false 语句（40D6A5）； 内联进来的 return false 没有自己的位置，雪人这一支的两个失败往后跳（40D682 je、40D689 jle）
	}

	if (theLevel < aZombieDef.mStartingLevel)
	{
		return false;
	}

	if (aZombieDef.mPickWeight == 0)
	{
		return false;
	}














	TOD_ASSERT(gZombieAllowedLevels[theZombieType].mZombieType == theZombieType);

	int aLevelIndex = ClampInt(theLevel - 1, 0, 49);

	return gZombieAllowedLevels[theZombieType].mAllowedOnLevel[aLevelIndex];





}

ZombieType Board::GetIntroducedZombieType()  //0x40D6F0
{
	if (!mApp->IsAdventureMode() || mLevel == 1)
	{
		return ZombieType::ZOMBIE_INVALID;
	}

	for (ZombieType aZombieType = ZombieType::ZOMBIE_NORMAL; aZombieType < ZombieType::NUM_ZOMBIE_TYPES; aZombieType = (ZombieType)((int)aZombieType + 1))
	{


		const ZombieDefinition& aZombieDef = GetZombieDefinition(aZombieType);

		if (aZombieType == ZombieType::ZOMBIE_YETI && !mApp->CanSpawnYetis())
		{
			continue;
		}

		if (aZombieDef.mStartingLevel == mLevel)
		{
			return aZombieType;
		}
	}

	return ZombieType::ZOMBIE_INVALID;
}

ZombieType Board::PickGraveRisingZombieType(int theZombiePoints)  // 依 0.9.9.1029 有这个参数（函数里没有用到）  //0x40D770
{
	TodWeightedArray aZombieWeightArray[(int)ZombieType::NUM_ZOMBIE_TYPES];
	aZombieWeightArray[0].mItem = ZombieType::ZOMBIE_NORMAL;
	aZombieWeightArray[0].mWeight = GetZombieDefinition(ZombieType::ZOMBIE_NORMAL).mPickWeight;
	aZombieWeightArray[1].mItem = ZombieType::ZOMBIE_TRAFFIC_CONE;
	aZombieWeightArray[1].mWeight = GetZombieDefinition(ZombieType::ZOMBIE_TRAFFIC_CONE).mPickWeight;
	int aCount = 2;  // [1051] 上游写在最前面。原版先 xor ebx,ebx（[0].mItem = 0）再 mov edi,2（40D785、40D787）
	if (!StageHasGraveStones())
	{
		aZombieWeightArray[2].mItem = ZombieType::ZOMBIE_PAIL;
		aZombieWeightArray[2].mWeight = GetZombieDefinition(ZombieType::ZOMBIE_PAIL).mPickWeight;
		aCount++;
	}

	for (int i = 0; i < aCount; i++)
	{
		ZombieType aZombieType = (ZombieType)aZombieWeightArray[i].mItem;
		const ZombieDefinition& aZombieDef = GetZombieDefinition(aZombieType);
		// [1051] 原为 if (A || B) mWeight = 0;。原版是三岔：两种情况各写一次 0，否则把 mPickWeight 再写一次（40D80B、40D81E、40D824）
		if (mApp->IsFirstTimeAdventureMode() && mLevel < aZombieDef.mStartingLevel)
		{
			aZombieWeightArray[i].mWeight = 0;
		}
		else if (!mZombieAllowed[aZombieType] && aZombieType != ZombieType::ZOMBIE_NORMAL)
		{
			aZombieWeightArray[i].mWeight = 0;
		}
		else
		{
			aZombieWeightArray[i].mWeight = aZombieDef.mPickWeight;
		}
	}

	return (ZombieType)TodPickFromWeightedArray(aZombieWeightArray, aCount);
}











//0x40D8A0
ZombieType Board::PickZombieType(int theZombiePoints, int theWaveIndex, ZombiePicker* theZombiePicker)
{

	int aPickCount = 0;
	TodWeightedArray aZombieWeightArray[ZombieType::NUM_ZOMBIE_TYPES];
	for (int aZombieType = ZombieType::ZOMBIE_NORMAL; aZombieType < ZombieType::NUM_ZOMBIE_TYPES; aZombieType++)
	{

		// [1051] 原为先判断 mZombieAllowed 再取定义。原版 40D8B7 lea edi,[8*ebp] 先算定义的位址，40D8C0 才 cmp [esi+ebp+54D4h]
		const ZombieDefinition& aZombieDef = GetZombieDefinition((ZombieType)aZombieType);

		if (!mZombieAllowed[aZombieType])
			continue;

		// ================================================================================================
		// �� �������ϳ������ƻ򳬳�ʣ������Ľ�ʬ�����ų�
		if (aZombieType == ZombieType::ZOMBIE_BUNGEE && mApp->IsSurvivalEndless(mApp->mGameMode))  // 说明见档尾（Board::PickZombieType）
		{
			if (!IsFlagWave(theWaveIndex))
			{
				continue;
			}


		}
		// ��ʬ������ֵĲ��������ƣ��������ƣ�
		else if (mApp->mGameMode != GameMode::GAMEMODE_CHALLENGE_POGO_PARTY && mApp->mGameMode != GameMode::GAMEMODE_CHALLENGE_BOBSLED_BONANZA && mApp->mGameMode != GameMode::GAMEMODE_CHALLENGE_AIR_RAID)
		{
			int aFirstAllowedWave = aZombieDef.mFirstAllowedWave;
			// �޾�ģʽ�У���ʬ����ɳ��ֵĲ�����ǰ��
			if (mApp->IsSurvivalEndless(mApp->mGameMode))
			{
				int aFlags = GetSurvivalFlagsCompleted();
				int aWavesEarly = TodAnimateCurve(18, 50, aFlags, 0, 15, TodCurves::CURVE_LINEAR);  // 说明见档尾（Board::PickZombieType #2）
				TodTrace("Waves early %d", aWavesEarly);
				aFirstAllowedWave = max(aFirstAllowedWave - aWavesEarly, 1);
			}

			if (theWaveIndex + 1 < aFirstAllowedWave)
				continue;



			if (theZombiePoints < aZombieDef.mZombieValue)  // 测试版 40E0E0 的行号表在第 3243 行另有一笔（+00ED，第二个比较；第一个在第 3238 行），据此推测为两句带 continue 的 if
				continue;
		}

		// ================================================================================================
		// �� ����ģʽ�У����ݵ�ǰ�����������¼��㽩ʬ��Ȩ��
		// ================================================================================================
		int aPickWeight = aZombieDef.mPickWeight;
		if (mApp->IsSurvivalMode())
		{
			int aFlags = GetSurvivalFlagsCompleted();
			// ٤���ض���ѩ������ʬ��ÿ����������
			if ((aZombieType == ZombieType::ZOMBIE_GARGANTUAR || aZombieType == ZombieType::ZOMBIE_ZAMBONI) &&  // [1051] 原版 40D9A4 cmp ebp,17h / je / cmp ebp,0Ch / jne 下一支（区块在原位），数量不够时 40D9D9 jmp 40D9E2。测试版第 3256、3258、3259、3265 行：先算上限、再一个 if，红眼巨人另起一个 if（产生的代码与这里的 && 相同）
				theZombiePicker->mZombieTypeCount[aZombieType] >= TodAnimateCurve(10, 50, aFlags, 2, 50, TodCurves::CURVE_LINEAR))
			{
				continue;
			}




			// ���۵����Ĳ��������޺ͷ����Ĳ������ܺ�����
			else if (aZombieType == ZombieType::ZOMBIE_REDEYE_GARGANTUAR)
			{
				if (IsFlagWave(theWaveIndex))
				{
					if (theZombiePicker->mZombieTypeCount[aZombieType] >= TodAnimateCurve(14, 100, aFlags, 1, 50, TodCurves::CURVE_LINEAR))
					{
						continue;
					}
				}

				else
				{

					if (theZombiePicker->mAllWavesZombieTypeCount[aZombieType] >= TodAnimateCurve(10, 110, aFlags, 1, 50, TodCurves::CURVE_LINEAR))
					{
						continue;
					}


					aPickWeight = 1000;




				}
			}
			else if (aZombieType == ZombieType::ZOMBIE_NORMAL)  // ��ͨ��ʬ��·�Ͻ�ʬ��Ȩ��˥��
			{
				aPickWeight = TodAnimateCurve(10, 50, aFlags, aZombieDef.mPickWeight, aZombieDef.mPickWeight / 10, TodCurves::CURVE_LINEAR);
			}

			else if (aZombieType == ZombieType::ZOMBIE_TRAFFIC_CONE)
			{
				aPickWeight = TodAnimateCurve(10, 50, aFlags, aZombieDef.mPickWeight, aZombieDef.mPickWeight / 4, TodCurves::CURVE_LINEAR);
			}
		}
		aZombieWeightArray[aPickCount].mItem = aZombieType;
		aZombieWeightArray[aPickCount].mWeight = aPickWeight;
		aPickCount++;
	}

	return (ZombieType)TodPickFromWeightedArray(aZombieWeightArray, aPickCount);  // ��Ȩ�����ȡ��һ�ֿ��ܵĽ�ʬ���Ͳ�����
}

bool Board::IsZombieTypePoolOnly(ZombieType theZombieType)
{
	if ((theZombieType == ZombieType::ZOMBIE_SNORKEL || theZombieType == ZombieType::ZOMBIE_DOLPHIN_RIDER))
	{
		return true;
	}


	return false;

}

bool Board::RowCanHaveZombieType(int theRow, ZombieType theZombieType)  //0x40DB20
{
	if (!RowCanHaveZombies(theRow))
	{
		return false;
	}

	if (mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_RESODDED && mPlantRow[theRow] == PlantRowType::PLANTROW_DIRT && mCurrentWave < 5)
	{
		return false;  // �޲�Ƥ֮�عؿ����޲�Ƥ������ǰ 5 ����ˢ����ʬ
	}

	if (mPlantRow[theRow] == PlantRowType::PLANTROW_POOL && !ZombieTypeCanGoInPool(theZombieType))
	{
		return false;  // ˮ·����ˢ�����ܽ���Ӿ�صĽ�ʬ
	}

	if (mPlantRow[theRow] == PlantRowType::PLANTROW_HIGH_GROUND && !ZombieTypeCanGoOnHighGround(theZombieType))
	{
		return false;  // �ߵز���ˢ���������ϸߵصĽ�ʬ
	}



	int aCurrentWave = mCurrentWave;
	if (mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_LAST_STAND)
	{
		aCurrentWave += mChallenge->mSurvivalStage * GetNumWavesPerSurvivalStage();
	}
	// ��ˮ·����ˢ��ˮ·��ʬ��ǰ 5 С����ˮ���ˢ��Ǳˮ��ʬ������ʿ��ʬ
	if (mPlantRow[theRow] == PlantRowType::PLANTROW_POOL && aCurrentWave < 5 && !IsZombieTypePoolOnly(theZombieType))  // [1051]原为 if (水路) { if (…) return false; } else if (IsZombieTypePoolOnly(…)) return false;。原版 40DBD9 内层的判断通过之后 再 cmp edi,2 / je 一次（两个各自独立的 if）
	{
		return false;
	}

	if (mPlantRow[theRow] != PlantRowType::PLANTROW_POOL && IsZombieTypePoolOnly(theZombieType))
	{
		return false;
	}
	// ѩ����ʬС�ӽ������б�������ˢ��
	if (theZombieType == ZOMBIE_BOBSLED && !mIceTimer[theRow])
	{
		return false;
	}
	// ���Թ�һ·�޾��ˡ�������ģʽ���⣩
	if (theRow == 0 && !mApp->IsSurvivalEndless(mApp->mGameMode))  // [1051] 原为 !IsSurvivalMode()
	{
		if (theZombieType == ZombieType::ZOMBIE_GARGANTUAR || theZombieType == ZombieType::ZOMBIE_REDEYE_GARGANTUAR)
		{

			return false;
		}
	}
	// ��������ʬ��ǰΪӾ�عؿ��������ˢ���ý�ʬ
	if (theZombieType == ZombieType::ZOMBIE_DANCER && !StageHasPool())
	{

		if (!RowCanHaveZombies(theRow - 1) || !RowCanHaveZombies(theRow + 1))  // ������ʬ�ڷ�Ӿ�عؿ��У�Ϊ��֤���ٻ����轩ʬ�������м�����ˢ�� [1051] 原为 return A && B; 一句。原版 40DC35 jne 跳到 mov al,1、xor al,al 落下来
		{
			return false;
		}
	}

	return true;
}

int Board::PickRowForNewZombie(ZombieType theZombieType)  //0x40DC50
{
	if (theZombieType == ZombieType::ZOMBIE_BOSS)  // 上游没有这个判断；测试版 40E310 第 3389～3391 行 cmp ebp,19h / jne、xor eax,eax（僵王回传第 0 行）。1051 40DC50 没有这个比较：比较在各呼叫点（种类是变量的五处 cmp 19h：412BEB、412DA6、412F6F、413044、4263AF；传常数的五处比较消失）
	{
		return 0;
	}

	GridItem* aRake = GetRake();  // 说明见档尾（Board::PickRowForNewZombie）

	if (aRake && aRake->mGridItemState == GridItemState::GRIDITEM_STATE_RAKE_ATTRACTING)
	{
		if (RowCanHaveZombieType(aRake->mGridY, theZombieType))
		{
			aRake->mGridItemState = GridItemState::GRIDITEM_STATE_RAKE_WAITING;


			TodUpdateSmoothArrayPick(mRowPickingArray, MAX_GRIDSIZEY, aRake->mGridY);

			return aRake->mGridY;
		}
	}

	for (int aRow = 0; aRow < MAX_GRIDSIZEY; aRow++)  // �� ����ÿһ�У��������������ý�ʬ���ֵ��м����ӦȨ��д����ѡ������ ====================================================================================================  // ====================================================================================================
	{
		if (!RowCanHaveZombieType(aRow, theZombieType))  // ������в��ܳ���Ŀ�꽩ʬ���򽫱���Ȩ�����㣬��������һ��
		{
			mRowPickingArray[aRow].mWeight = 0;
			continue;
		}
		// ���������Źؿ��У�ÿ�еĳ��ָ����ܴ�����λ��Ӱ��
		if (mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_PORTAL_COMBAT)
		{
			mRowPickingArray[aRow].mWeight = mChallenge->PortalCombatRowSpawnWeight(aRow);
			continue;
		}
		// ����ʳ���߹ؿ��У�ǰ 3 ������·������
		if (mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_INVISIGHOUL && mCurrentWave <= 3 && aRow == 5)
		{

			mRowPickingArray[aRow].mWeight = 0;
			continue;
		}
		// ��������
		int aWavesMowered = mCurrentWave - mWaveRowGotLawnMowered[aRow];

		if (mApp->IsContinuousChallenge() && mCurrentWave == mNumWaves - 1)
		{
			aWavesMowered = 100;
		}


		if (aWavesMowered <= 1)
		{
			mRowPickingArray[aRow].mWeight = 0.01f;
		}

		else if (aWavesMowered <= 2)
		{
			mRowPickingArray[aRow].mWeight = 0.5f;
		} else {


			mRowPickingArray[aRow].mWeight = 1.0f;
		}
	}
	return TodPickFromSmoothArray(mRowPickingArray, MAX_GRIDSIZEY);
}

bool Board::CanAddBobSled()  //0x40DD90
{
	for (int aRow = 0; aRow < MAX_GRIDSIZEY; aRow++)
	{
		if (mIceTimer[aRow] > 0 && mIceMinX[aRow] < 700)
		{
			return true;
		}
	}

	return false;
}

Zombie* Board::AddZombie(ZombieType theZombieType, int theFromWave)  // 说明见档尾（Board::AddZombie）
{
	int aRow = PickRowForNewZombie(theZombieType);  // 说明见档尾（Board::AddZombie #2）

	return AddZombieInRow(theZombieType, aRow, theFromWave);
}

Zombie* Board::AddZombieInRow(ZombieType theZombieType, int theRow, int theFromWave)  //0x40DDC0  // 名字照测试版 PDB：aZombieBobsledRider2、aZombieBobsledRider3
{
	if (mZombies.mSize >= mZombies.mMaxSize - 1)
	{
		TodTrace("Too many zombies!!");
		return NULL;
	}

	bool aVariant = false;  // [1051] 原为 bool aVariant = !Rand(5);。原版先存 false，Rand(5) 为 0 时再存 true（40DDED mov byte [esp+0Ch],0; …; 40DDFB mov byte [esp+0Ch],1）
	if (Rand(5) == 0)
	{
		aVariant = true;
	}

	Zombie* aZombie = mZombies.DataArrayAlloc();
	aZombie->ZombieInitialize(theRow, theZombieType, aVariant, NULL, theFromWave);
	if (theZombieType == ZombieType::ZOMBIE_BOBSLED && aZombie->IsOnBoard())
	{
		Zombie* aZombieBobsledRider2 = mZombies.DataArrayAlloc();  // [1051] 原为循环三次、每次配置完马上初始化。原版先连续配置三只（40DE35、40DE3E、40DE47），再依次初始化（40DE60、40DE72、40DE84）
		Zombie* aZombieBobsledRider3 = mZombies.DataArrayAlloc();
		Zombie* aBobsledZombie3 = mZombies.DataArrayAlloc();
		aZombieBobsledRider2->ZombieInitialize(theRow, ZombieType::ZOMBIE_BOBSLED, false, aZombie, theFromWave);
		aZombieBobsledRider3->ZombieInitialize(theRow, ZombieType::ZOMBIE_BOBSLED, false, aZombie, theFromWave);
		aBobsledZombie3->ZombieInitialize(theRow, ZombieType::ZOMBIE_BOBSLED, false, aZombie, theFromWave);
	}
	return aZombie;
}
void Board::RemoveAllZombies()  //0x40DEA0
{
	for (Zombie* aZombie = NULL; IterateZombies(aZombie); )
	{
		if (!aZombie->IsDeadOrDying())
		{
			aZombie->DieNoLoot();
		}
	}
}
void Board::RemoveZombiesForRepick()  //0x40DF00
{
	for (Zombie* aZombie = NULL; IterateZombies(aZombie); )
	{
		if (!aZombie->IsDeadOrDying() && aZombie->mMindControlled && aZombie->mPosX > 720)
		{
			aZombie->DieNoLoot();
		}
	}
}
void Board::RemoveCutsceneZombies()  //0x40DF70
{
	for (Zombie* aZombie = NULL; IterateZombies(aZombie); )
	{
		if (aZombie->mFromWave == Zombie::ZOMBIE_WAVE_CUTSCENE)
		{
			aZombie->DieNoLoot();
		}
	}
}

bool Board::IsIceAt(int theGridX, int theGridY)  //0x40DFC0
{
	TOD_ASSERT(theGridY >= 0 && theGridY < MAX_GRIDSIZEY);
	// [1051] 原为 if (mIceTimer[theGridY] == 0 || mIceMinX[theGridY] > 750) return false;。原版回传 false 的那一块紧接在第一个比较后面，
	if (mIceTimer[theGridY] == 0)  //        第二个比较往回跳进它：40DFC8 jne 40DFCF / 40DFCA xor al,al / ret 4 / … / 40DFDB jg 40DFCA（|| 的写法这一块被排到函数最后）。结果相同。
	{
		return false;
	}

	if (mIceMinX[theGridY] > 750)


		return false;


	int aIceGridX = PixelToGridXKeepOnBoard(mIceMinX[theGridY] + 12, 0);

	if (theGridX >= aIceGridX)
		return true;
	return false;





}

PlantingReason Board::CanPlantAt(int theGridX, int theGridY, SeedType theType)  //0x40E020  // 名字照测试版 PDB：theSeedType→theType
{
	// Ŀ��λ�ò��ڳ����ڣ��򷵻ء������������
	if (theGridX < 0 || theGridX >= GRIDSIZEX || theGridY < 0 || theGridY >= MAX_GRIDSIZEY)
	{
		return PlantingReason::PLANTING_NOT_HERE;
	}

	// �ӹؿ��淨�ϣ��ж��ܷ���ֲ
	PlantingReason aReason = mChallenge->CanPlantAt(theGridX, theGridY, theType);
	if (aReason != PlantingReason::PLANTING_OK || Challenge::IsZombieSeedType(theType))
	{
		return aReason;
	}

	PlantsOnLawn aPlantOnLawn;
	GetPlantsOnLawn(theGridX, theGridY, &aPlantOnLawn);
	if (mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_ZEN_GARDEN)
	{
		// [1051] 原为 mUnderPlant || mPumpkinPlant || mFlyingPlant || mNormalPlant。原版的顺序是 底层、普通、飞行、南瓜
		//        （40E08C cmp [esp+18h],0 / 40E097 cmp [esp+24h],0 / 40E0A2 cmp [esp+20h],0 / 40E0AD cmp [esp+1Ch],0）
		if (aPlantOnLawn.mUnderPlant || aPlantOnLawn.mNormalPlant || aPlantOnLawn.mFlyingPlant || aPlantOnLawn.mPumpkinPlant)
		{
			return PlantingReason::PLANTING_NOT_HERE;
		}
		if (mApp->mZenGarden->mGardenType == GARDEN_AQUARIUM && !Plant::IsAquatic(theType))
		{
			return PlantingReason::PLANTING_NOT_ON_WATER;
		}

		return PlantingReason::PLANTING_OK;
	}

	// Ĺ��������ֻ����ֲ��Ĺ����
	bool aHasGrave = GetGraveStoneAt(theGridX, theGridY);
	if (theType == SeedType::SEED_GRAVEBUSTER)
	{
		if (aPlantOnLawn.mNormalPlant)
		{
			return PlantingReason::PLANTING_NOT_HERE;
		}

		return aHasGrave ? PlantingReason::PLANTING_OK : PlantingReason::PLANTING_ONLY_ON_GRAVES;
	}
	if (theType == SeedType::SEED_INSTANT_COFFEE)
	{
		if (aPlantOnLawn.mFlyingPlant)
		{
			return PlantingReason::PLANTING_NOT_HERE;
		}

		if (!aPlantOnLawn.mNormalPlant || !aPlantOnLawn.mNormalPlant->mIsAsleep || aPlantOnLawn.mNormalPlant->mWakeUpCounter > 0 ||
			aPlantOnLawn.mNormalPlant->mOnBungeeState == PlantOnBungeeState::GETTING_GRABBED_BY_BUNGEE)
		{
			return PlantingReason::PLANTING_NEEDS_SLEEPING;
		}

		return PlantingReason::PLANTING_OK;
	}
	// ��Ĺ���������ҷǷ���ֲ���������Ĺ����
	if (aHasGrave)
	{
		return Plant::IsFlying(theType) ? PlantingReason::PLANTING_OK : PlantingReason::PLANTING_NOT_ON_GRAVE;
	}

	// [1051] 原为先判断“没有底层植物或正被蹦极抓走”再分别比较种类。原版是两条各自独立的 && 链，先比种类、再比蹦极状态：
	//        40E171 mov eax,[esp+18h] / cmp eax,edx / je / 40E179 cmp [eax+24h],10h / jne / 40E184 cmp [eax+134h],ecx / je / mov [aHasLilypad],cl
	//        40E19B cmp eax,edx / je / 40E19F cmp [eax+24h],21h / jne / 40E1A5 cmp [eax+134h],ecx / mov [aHasFlowerPot],cl / jne / mov [aHasFlowerPot],dl
	Plant* aUnderPlant = aPlantOnLawn.mUnderPlant;
	bool aHasLilypad = aUnderPlant && aUnderPlant->mSeedType == SeedType::SEED_LILYPAD && aUnderPlant->mOnBungeeState != PlantOnBungeeState::GETTING_GRABBED_BY_BUNGEE;
	bool aHasFlowerPot = aUnderPlant && aUnderPlant->mSeedType == SeedType::SEED_FLOWERPOT && aUnderPlant->mOnBungeeState != PlantOnBungeeState::GETTING_GRABBED_BY_BUNGEE;
	// ��������µĸ����в�����ֲֲ��
	if (GetCraterAt(theGridX, theGridY))
	{
		return PlantingReason::PLANTING_NOT_ON_CRATER;
	}
	if (GetScaryPotAt(theGridX, theGridY) || IsIceAt(theGridX, theGridY))
	{
		return PlantingReason::PLANTING_NOT_HERE;
	}
	GridSquareType aGridSquare = mGridSquareType[theGridX][theGridY];
	if (aGridSquare == GridSquareType::GRIDSQUARE_DIRT || aGridSquare == GridSquareType::GRIDSQUARE_NONE)
	{
		return PlantingReason::PLANTING_NOT_HERE;
	}
	// ˮ��ֲ��ֻ������ˮ��
	Plant* aNormalPlant = aPlantOnLawn.mNormalPlant;
	if (theType == SeedType::SEED_LILYPAD || theType == SeedType::SEED_TANGLEKELP || theType == SeedType::SEED_SEASHROOM)
	{
		if (!IsPoolSquare(theGridX, theGridY))
		{
			return PlantingReason::PLANTING_ONLY_IN_POOL;
		}

		return (aNormalPlant || aUnderPlant) ? PlantingReason::PLANTING_NOT_HERE : PlantingReason::PLANTING_OK;
	}
	if (Plant::IsFlying(theType))
	{
		return aPlantOnLawn.mFlyingPlant ? PlantingReason::PLANTING_NOT_HERE : PlantingReason::PLANTING_OK;
	}
	// �ش�/�ش���ֻ�����ڼ�̵ĵ���
	if (theType == SeedType::SEED_SPIKEWEED || theType == SeedType::SEED_SPIKEROCK)
	{
		if (aGridSquare == GridSquareType::GRIDSQUARE_POOL || StageHasRoof() || aUnderPlant)
		{
			return PlantingReason::PLANTING_NEEDS_GROUND;
		}
	}
	// ��ˮ��ֲ�ﲻ������ˮ���ϣ��Ϲ�ͷ�������������ϣ�
	Plant* aPumpkinPlant = aPlantOnLawn.mPumpkinPlant;
	if (aGridSquare == GridSquareType::GRIDSQUARE_POOL && !aHasLilypad && theType != SeedType::SEED_CATTAIL)
	{
		if (!aNormalPlant || aNormalPlant->mSeedType != SeedType::SEED_CATTAIL || theType != SeedType::SEED_PUMPKINSHELL)
		{
			return PlantingReason::PLANTING_NOT_ON_WATER;
		}
	}
	// �������ֲ����
	if (theType == SeedType::SEED_FLOWERPOT)
	{
		return (aNormalPlant || aUnderPlant || aPumpkinPlant) ? PlantingReason::PLANTING_NOT_HERE : PlantingReason::PLANTING_OK;
	}
	// �ݶ���ֲ��Ҫ����
	if (StageHasRoof() && !aHasFlowerPot)
	{
		return PlantingReason::PLANTING_NEEDS_POT;
	}
	// �Ϲ�ͷ����ֲ����
	// [1051] 原为先算 bool aAidPurchased = mPurchases[STORE_ITEM_FIRSTAID] > 0 再在两处使用。原版两处各自从 this 重新读取，而且比的是“不等于 0”：
	//        40E302 mov edx,[ecx+8Ch] / mov eax,[edx+82Ch] / cmp [eax+234h],0 / je（南瓜头）；40E404 mov ecx,[esp+2Ch] / … / cmp [eax+234h],0 / je（坚果）
	if (theType == SeedType::SEED_PUMPKINSHELL)
	{
		// ������ֲ�����׼�ũ����
		if (aNormalPlant && aNormalPlant->mSeedType == SeedType::SEED_COBCANNON)
		{
			return PlantingReason::PLANTING_NOT_HERE;
		}
		// ���Ϲ�ͷʱ��������ֲ�Ϲ�ͷ
		if (!aPumpkinPlant)
		{
			return PlantingReason::PLANTING_OK;
		}
		// �Ϲ�ͷ�ļ��������
		if (mApp->mPlayerInfo->mPurchases[StoreItem::STORE_ITEM_FIRSTAID] && aPumpkinPlant->mPlantHealth < aPumpkinPlant->mPlantMaxHealth * 2 / 3 &&
			aPumpkinPlant->mSeedType == SeedType::SEED_PUMPKINSHELL && aPumpkinPlant->mOnBungeeState != PlantOnBungeeState::GETTING_GRABBED_BY_BUNGEE)
		{
			return PlantingReason::PLANTING_OK;
		}

		return PlantingReason::PLANTING_NOT_HERE;
	}
	// ��������ֻ������½����
	if (aHasLilypad && theType == SeedType::SEED_POTATOMINE)
	{
		return PlantingReason::PLANTING_ONLY_ON_GROUND;
	}

	if (aUnderPlant)
	{
		// ���ѶԵ׶�ֲ����Ͽ�����
		if (theType == SeedType::SEED_CATTAIL)
		{
			if (aNormalPlant)
			{
				return PlantingReason::PLANTING_NOT_HERE;
			}
			if (aUnderPlant->IsUpgradableTo(theType) && aUnderPlant->mOnBungeeState != PlantOnBungeeState::GETTING_GRABBED_BY_BUNGEE)
			{
				return PlantingReason::PLANTING_OK;
			}
			if (Plant::IsUpgrade(theType))
			{
				return PlantingReason::PLANTING_NEEDS_UPGRADE;
			}
		}
		// [1051] 上游把下面这个判断写在 else 里。原版没有 else：香蒲那一支走完（40E3AE jne 40E479 不成立）直接落到 40E3B4 mov eax,[esp+18h]，随后是 40E3B8 cmp [eax+24h],30h
		{
			// ģ���е�ģ���߲�����Ϊ�����˯��
			if (aUnderPlant->mSeedType == SeedType::SEED_IMITATER)
			{
				return PlantingReason::PLANTING_NOT_HERE;
			}
		}
	}

	// һ���Ͽ�ֲ��ĸ����ж�
	if (aNormalPlant)
	{
		// �Ͽ�ֲ�������
		if (aNormalPlant->IsUpgradableTo(theType) && aNormalPlant->mOnBungeeState != PlantOnBungeeState::GETTING_GRABBED_BY_BUNGEE)
		{
			return PlantingReason::PLANTING_OK;
		}
		if (Plant::IsUpgrade(theType))
		{
			return PlantingReason::PLANTING_NEEDS_UPGRADE;
		}

		// ���������
		if ((theType == SeedType::SEED_WALLNUT || theType == SeedType::SEED_TALLNUT) && mApp->mPlayerInfo->mPurchases[StoreItem::STORE_ITEM_FIRSTAID])
		{
			// [1051] 原为 aNormalPlant->mSeedType == theSeedType；原版是 40E43D cmp esi,[ebx+24h]（theType 在左）
			if (aNormalPlant->mPlantHealth < aNormalPlant->mPlantMaxHealth * 2 / 3 &&
				theType == aNormalPlant->mSeedType && aNormalPlant->mOnBungeeState != PlantOnBungeeState::GETTING_GRABBED_BY_BUNGEE)
			{
				return PlantingReason::PLANTING_OK;
			}
		}

		return PlantingReason::PLANTING_NOT_HERE;
	}

	// �����ֲģʽ���Ͽ��Ķ����ж�
	// [1051] 原为 if (!mEasyPlantingCheat && IsUpgrade(…)) return NEEDS_UPGRADE; 之后不论作弊与否都接着判断玉米加农炮与香蒲，香蒲比的是 aGridSquare。
	//        原版：没开作弊时到这里就返回（40E465 cmp byte [edx+814h],0 / jne 40E488 / 40E470 call IsUpgrade / test al,al / je 40E4BF（返回 OK）/ 40E479 mov eax,8），
	//        开了作弊才看后面两种（40E488 cmp esi,2Fh … call IsValidCobCannonSpot / jne 40E4BF / lea eax,[esi-27h]；
	//        40E4A9 cmp esi,2Bh … 40E4B6 call Board::IsPoolSquare / test al,al / je 40E511）
	//        各支都没有自己的 return PLANTING_OK，落到函数最后共用的那一个（40E4BF xor eax,eax）
	if (!mApp->mEasyPlantingCheat)
	{
		if (Plant::IsUpgrade(theType))
		{
			return PlantingReason::PLANTING_NEEDS_UPGRADE;
		}
	}
	else if (theType == SeedType::SEED_COBCANNON)
	{
		if (!IsValidCobCannonSpot(theGridX, theGridY))
		{
			return PlantingReason::PLANTING_NEEDS_UPGRADE;
		}
	}
	else if (theType == SeedType::SEED_CATTAIL)
	{
		if (!IsPoolSquare(theGridX, theGridY))
		{
			return PlantingReason::PLANTING_NOT_HERE;
		}
	}

	return PlantingReason::PLANTING_OK;
}














































































//0x40E520
void Board::UpdateCursor()
{
	int aMouseX = mApp->mWidgetManager->mLastMouseX - mX;
	int aMouseY = mApp->mWidgetManager->mLastMouseY - mY;
	bool aShowFinger = false;
	bool aShowDrag = false;
	bool aHideCursor = false;

	if (mApp->mSeedChooserScreen && mApp->mSeedChooserScreen->Contains(aMouseX + mX, aMouseY + mY))
		return;

	if (mApp->GetDialogCount() > 0)
		return;

	if (mPaused || mBoardFadeOutCounter >= 0 || mTimeStopCounter > 0 || mApp->mGameScene == GameScenes::SCENE_ZOMBIES_WON)  // 原为 { mApp->SetCursor(Sexy::CURSOR_POINTER); return; }
	{
		// 原版这四个判断（40E5AA～40E5D7）都跳到 40E745＝最后一支 POINTER 那一份（40E72D je 40E745），没有另一份呼叫（测试版 411B60～411B8D 同样跳到 411CFB，第 3999 行）。三个旗标都还是 false，走到最后一支 CURSOR_POINTER，结果相同
	}
	else
	{
		HitResult aHitResult;
		MouseHitTest(aMouseX, aMouseY, &aHitResult);
		// [1051] 原为 switch；原版的 Board::UpdateCursor（40E520）里没有跳转表，是照源码顺序逐个比较的 if 链
		if (aHitResult.mObjectType == GameObjectType::OBJECT_TYPE_MENU_BUTTON || aHitResult.mObjectType == GameObjectType::OBJECT_TYPE_STORE_BUTTON || aHitResult.mObjectType == GameObjectType::OBJECT_TYPE_SHOVEL || aHitResult.mObjectType == GameObjectType::OBJECT_TYPE_WATERING_CAN || aHitResult.mObjectType == GameObjectType::OBJECT_TYPE_FERTILIZER || aHitResult.mObjectType == GameObjectType::OBJECT_TYPE_BUG_SPRAY || aHitResult.mObjectType == GameObjectType::OBJECT_TYPE_PHONOGRAPH || aHitResult.mObjectType == GameObjectType::OBJECT_TYPE_CHOCOLATE || aHitResult.mObjectType == GameObjectType::OBJECT_TYPE_GLOVE || aHitResult.mObjectType == GameObjectType::OBJECT_TYPE_MONEY_SIGN || aHitResult.mObjectType == GameObjectType::OBJECT_TYPE_NEXT_GARDEN || aHitResult.mObjectType == GameObjectType::OBJECT_TYPE_WHEELBARROW || aHitResult.mObjectType == GameObjectType::OBJECT_TYPE_SLOT_MACHINE_HANDLE || aHitResult.mObjectType == GameObjectType::OBJECT_TYPE_TREE_FOOD)
		{
			aShowFinger = true;
		}
		// [1051] 原为一个十八种类型的 ||、种子包一支 aShowFinger = CanPickUp()。原版 40E5EE～40E637 只比前十四种，40E639 种子包
		// （40E647 test al,al / je：成立才写 true）、40E67C 恐怖罐子，40E69F～40E6AE 才比 STINKY、TREE_OF_WISDOM、COIN、PROJECTILE
		else if (aHitResult.mObjectType == GameObjectType::OBJECT_TYPE_SEEDPACKET)
		{
			if (((SeedPacket*)aHitResult.mObject)->CanPickUp())
			{
				aShowFinger = true;
			}
		}
		// 原为罐子那一支里 if (NORMAL) aShowFinger … else if (HAMMER) aHideCursor，最后一支 else { if (HAMMER) … }。测试版 411AE0：3939 罐子与 NORMAL
		//        同一行判断、3974 才判断 HAMMER（罐子那一支不成立时接到 3974，3956 植物以外的种类也接到 3974）；原版 40E681、40E68D 两次读
		//        mCursorObject->mCursorType：罐子的条件里带 NORMAL，HAMMER 是整条链的最后一支 else if（结果相同）
		else if (aHitResult.mObjectType == GameObjectType::OBJECT_TYPE_SCARY_POT && mCursorObject->mCursorType == CursorType::CURSOR_TYPE_NORMAL)
		{
			aShowFinger = true;
		}
		else if (aHitResult.mObjectType == GameObjectType::OBJECT_TYPE_STINKY || aHitResult.mObjectType == GameObjectType::OBJECT_TYPE_TREE_OF_WISDOM ||
			aHitResult.mObjectType == GameObjectType::OBJECT_TYPE_COIN || aHitResult.mObjectType == GameObjectType::OBJECT_TYPE_PROJECTILE)
		{
			aShowFinger = true;
		}
		else if (aHitResult.mObjectType == GameObjectType::OBJECT_TYPE_PLANT)
		{
			// [1051] 原为 if ((BEGHOULED || BEGHOULED_TWIST) && !HasLevelAwardDropped()) 一个 if。原版 40E6BD 游戏模式只读一次进 ecx，
			// 40E6C3 cmp ecx,14h / jne / call HasLevelAwardDropped / mov [esp+0Eh],bl，40E6D7 cmp ecx,18h 再一次呼叫与写入：两个各自独立的 if
			// [1051] 不先存区域变数：两句都读 mApp->mGameMode（存进区域变数时两句被合并成一个 call，原版 40E6CA、40E6DE 各一个）
			if (mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_BEGHOULED && !HasLevelAwardDropped())
			{
				aShowDrag = true;  // [1051] 原为 aShowFinger = true
			}
			if (mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_BEGHOULED_TWIST && !HasLevelAwardDropped())
			{
				aShowDrag = true;
			}
			if (((Plant*)aHitResult.mObject)->mState == PlantState::STATE_COBCANNON_READY && mCursorObject->mCursorType == CursorType::CURSOR_TYPE_NORMAL)  // [1051] 原版多一个光标条件
			{
				aShowFinger = true;
			}
		}
		else if (mCursorObject->mCursorType == CursorType::CURSOR_TYPE_HAMMER)
		{
			aHideCursor = true;
		}
		// [1051] 原版 40E655 cmp byte [ecx+8],0 / 40E659 jne 直接跳到 DRAGGING 那一份（40E666～40E671），为 0 才 40E65B 看 aShowDrag / 40E660 je
		if (mChallenge->mBeghouledMouseCapture) aShowDrag = true;  // 上游在暂停判断之外写 if (mChallenge->mBeghouledMouseCapture || aShowDrag)。这里放进 else：暂停时不看它（和上游提早 return 的结果相同）；测试版第 3979／3981 行
	}
	if (aShowDrag)
	{
		mApp->SetCursor(Sexy::CURSOR_DRAGGING);
	}
	else if (aShowFinger)
	{
		mApp->SetCursor(Sexy::CURSOR_HAND);
	}
	else if (aHideCursor)
	{
		mApp->SetCursor(Sexy::CURSOR_NONE);
	}
	else
	{
		mApp->SetCursor(Sexy::CURSOR_POINTER);
	}
}































//0x40E760
void Board::MouseMove(int x, int y)
{
	Widget::MouseMove(x, y);

	mChallenge->MouseMove(x, y);
}

Zombie* Board::ZombieHitTest(int theMouseX, int theMouseY)  //0x40E780  // 名字照测试版 PDB：aRect
{
	// [1051] 原为先宣告 aZombie、再宣告 aRecord。原版先写 aRecord（40E795 mov [esp+14h],edi）、再写 aZombie（40E799 mov [esp+10h],edi）。结果相同。
	Zombie* aRecord = NULL;
	for (Zombie* aZombie = NULL; IterateZombies(aZombie); )
	{
		// �ų��������Ľ�ʬ
		if (aZombie->mDead || aZombie->IsDeadOrDying())
			continue;

		// �ų��ؿ�����׶μ�ѡ�������ֲ�ｩʬ
		// 原为 Zombie::IsZombotany(aZombie->mZombieType)；测试版 40EA59 判断场景，40EA62～40EA81 是六个比较，没有呼叫
		if (mApp->mGameScene == GameScenes::SCENE_LEVEL_INTRO && (aZombie->mZombieType == ZombieType::ZOMBIE_PEA_HEAD ||
			aZombie->mZombieType == ZombieType::ZOMBIE_WALLNUT_HEAD || aZombie->mZombieType == ZombieType::ZOMBIE_TALLNUT_HEAD ||
			aZombie->mZombieType == ZombieType::ZOMBIE_JALAPENO_HEAD || aZombie->mZombieType == ZombieType::ZOMBIE_GATLING_HEAD ||
			aZombie->mZombieType == ZombieType::ZOMBIE_SQUASH_HEAD))
			continue;

		// ��Χ�ж�
		// [1051] 原为 if (aZombie->GetZombieRect().Contains(theMouseX, theMouseY))。原版由回传的 Rect 所在的堆叠位置直接读四个栏位：
		//        40E80B lea edi,[esp+18h] / call GetZombieRect / 40E814 mov eax,[esp+18h] / … / 40E81F mov edx,[esp+20h] / 40E829 mov eax,[esp+1Ch] / 40E834 mov edx,[esp+24h]；
		//        暂时物件的写法是经由回传的指标 eax 读（mov ecx,[eax] / mov esi,[eax+8] …）。先存进具名的区域变数（同 GameButton::GameButton 的 Color）。结果相同。
		Rect aRect = aZombie->GetZombieRect();
		if (aRect.Contains(theMouseX, theMouseY))
		{
			if (aRecord == NULL || aZombie->mY > aRecord->mY)
			{
				aRecord = aZombie;
			}
		}
	}

	return aRecord;
}




//0x40E880
bool Board::IsPlantInGoldWateringCanRange(int theMouseX, int theMouseY, Plant* thePlant)
{
	/*
	Rect aRect = Rect(theMouseX - 70, theMouseY - 80, 160, 160);
	if (GetTopPlantAt(thePlant->mPlantCol, thePlant->mRow, PlantPriority::TOPPLANT_ZEN_TOOL_ORDER) == thePlant)
	{
		return aRect.Contains(thePlant->mX + 40, thePlant->mY + 40);
	}
	return false;
	*/

	int aMinX = theMouseX - 70;
	int aMaxX = theMouseX + 90;
	int aMinY = theMouseY - 80;
	int aMaxY = theMouseY + 80;

	if (GetTopPlantAt(thePlant->mPlantCol, thePlant->mRow, PlantPriority::TOPPLANT_ZEN_TOOL_ORDER) == thePlant)
	{
		if (thePlant->mX + 40 >= aMinX && thePlant->mX + 40 < aMaxX && thePlant->mY + 40 >= aMinY && thePlant->mY + 40 < aMaxY)
			return true;
		return false;
	}
	return false;
}
void Board::HighlightPlantsForMouse(int theMouseX, int theMouseY)  //0x40E940
{
	if (mCursorObject->mCursorType == CursorType::CURSOR_TYPE_WATERING_CAN && mApp->mPlayerInfo->mPurchases[(int)StoreItem::STORE_ITEM_GOLD_WATERINGCAN])
	{
		for (Plant* aPlant = NULL; IteratePlants(aPlant); )
		{
			if (IsPlantInGoldWateringCanRange(theMouseX, theMouseY, aPlant))
			{
				aPlant->mHighlighted = true;
				Plant* aFlowerPot = GetTopPlantAt(aPlant->mPlantCol, aPlant->mRow, PlantPriority::TOPPLANT_ONLY_UNDER_PLANT);
				if (aFlowerPot)
				{
					aFlowerPot->mHighlighted = true;
				}
			}
		}
	}
	else
	{
		Plant* aPlant = ToolHitTest(theMouseX, theMouseY);
		if (aPlant)
		{
			aPlant->mHighlighted = true;
			if (mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_ZEN_GARDEN)
			{
				Plant* aFlowerPot = GetTopPlantAt(aPlant->mPlantCol, aPlant->mRow, PlantPriority::TOPPLANT_ONLY_UNDER_PLANT);
				if (aFlowerPot)
				{
					aFlowerPot->mHighlighted = true;
				}
			}
		}
	}
}
void Board::UpdateMousePosition()  //0x40EAB0
{
	UpdateCursor();
	UpdateToolTip();
	for (Plant* aPlant = NULL; IteratePlants(aPlant); )
	{
		aPlant->mHighlighted = false;
	}

	SeedType aCursorSeedType = GetSeedTypeInCursor();
	int aMouseX = mApp->mWidgetManager->mLastMouseX - mX;
	int aMouseY = mApp->mWidgetManager->mLastMouseY - mY;

	// �ƹ��߹ؿ��У���Ⲣ������������Ĺ���
	if (mApp->IsScaryPotterLevel())
	{
		for (GridItem* aGridItem = NULL; IterateGridItems(aGridItem); )
		{
			if (aGridItem->mGridItemType == GridItemType::GRIDITEM_SCARY_POT)
			{
				aGridItem->mHighlighted = false;
			}
		}

		HitResult aHitResult;
		MouseHitTest(aMouseX, aMouseY, &aHitResult);
		if (aHitResult.mObjectType == GameObjectType::OBJECT_TYPE_SCARY_POT)
		{
			GridItem* aScaryPot = (GridItem*)aHitResult.mObject;
			aScaryPot->mHighlighted = true;
			return;
		}
	}

	// ������԰���趨��ţ�ĸ������
	if (mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_ZEN_GARDEN)
	{
		GridItem* aStinky = mApp->mZenGarden->GetStinky();
		if (aStinky)
		{
			HitResult aHitResult;
			MouseHitTest(aMouseX, aMouseY, &aHitResult);
			aStinky->mHighlighted = aHitResult.mObjectType == GameObjectType::OBJECT_TYPE_STINKY;
		}
	}

	// �ֲֳ��ӻ�԰����ʱ�������õ�ֲ�����
	if (mCursorObject->mCursorType == CursorType::CURSOR_TYPE_SHOVEL || 
		mCursorObject->mCursorType == CursorType::CURSOR_TYPE_WATERING_CAN || 
		mCursorObject->mCursorType == CursorType::CURSOR_TYPE_FERTILIZER ||
		mCursorObject->mCursorType == CursorType::CURSOR_TYPE_BUG_SPRAY || 
		mCursorObject->mCursorType == CursorType::CURSOR_TYPE_PHONOGRAPH || 
		mCursorObject->mCursorType == CursorType::CURSOR_TYPE_CHOCOLATE ||
		mCursorObject->mCursorType == CursorType::CURSOR_TYPE_GLOVE || 
		mCursorObject->mCursorType == CursorType::CURSOR_TYPE_MONEY_SIGN)
	{
		HighlightPlantsForMouse(aMouseX, aMouseY);
	}
	// 推车原为上面 || 的最后一项（同一个 HighlightPlantsForMouse）。测试版 41ACB0 行号表：第 4183 行（41AE11）是推车的条件，
	//        第 4185 行只有 6 字节的 je 41AEF8＝自己的 HighlightPlantsForMouse 被交叉跳跃并进第 4181 行那一个；每个大括号两行＝else if 串。
	//        推测暂存器分配在合并之前做，两个呼叫各用一份 aMouseX／aMouseY：aMouseY 留在 esi、aCursorSeedType 放进记忆体（1051 40EB01
	//        mov edx,eax、40EB15 mov esi,[ecx+0E4h]，咖啡与南瓜两支传常数 23h／1Eh）。上面几支之后上游是 return，这里接成 else if，结果相同
	else if (mCursorObject->mCursorType == CursorType::CURSOR_TYPE_WHEEELBARROW && !mApp->mZenGarden->GetPottedPlantInWheelbarrow())
	{
		HighlightPlantsForMouse(aMouseX, aMouseY);
	}

	// ���ȶ������������
	else if (aCursorSeedType == SeedType::SEED_INSTANT_COFFEE)
	{
		int aGridX = PlantingPixelToGridX(mApp->mWidgetManager->mLastMouseX, mApp->mWidgetManager->mLastMouseY, aCursorSeedType);
		int aGridY = PlantingPixelToGridY(mApp->mWidgetManager->mLastMouseX, mApp->mWidgetManager->mLastMouseY, aCursorSeedType);

		Plant* aPlant = GetTopPlantAt(aGridX, aGridY, PlantPriority::TOPPLANT_ONLY_NORMAL_POSITION);
		if (aPlant && aPlant->mIsAsleep && CanPlantAt(aGridX, aGridY, SeedType::SEED_INSTANT_COFFEE) == PlantingReason::PLANTING_OK)
		{
			aPlant->mHighlighted = true;
		}
	}
	else if (aCursorSeedType == SeedType::SEED_WALLNUT || aCursorSeedType == SeedType::SEED_TALLNUT)
	{
		int aGridX = PlantingPixelToGridX(mApp->mWidgetManager->mLastMouseX, mApp->mWidgetManager->mLastMouseY, aCursorSeedType);
		int aGridY = PlantingPixelToGridY(mApp->mWidgetManager->mLastMouseX, mApp->mWidgetManager->mLastMouseY, aCursorSeedType);

		Plant* aPlant = GetTopPlantAt(aGridX, aGridY, PlantPriority::TOPPLANT_ONLY_NORMAL_POSITION);  // [1051] 坚果／高坚果与南瓜两支的优先序，上游正好相反：上游这里是 TOPPLANT_ONLY_PUMPKIN
		if (aPlant && aPlant->mSeedType == aCursorSeedType && CanPlantAt(aGridX, aGridY, aCursorSeedType) == PlantingReason::PLANTING_OK)
		{
			aPlant->mHighlighted = true;
		}
	}
	else if (aCursorSeedType == SeedType::SEED_PUMPKINSHELL)
	{
		int aGridX = PlantingPixelToGridX(mApp->mWidgetManager->mLastMouseX, mApp->mWidgetManager->mLastMouseY, aCursorSeedType);
		int aGridY = PlantingPixelToGridY(mApp->mWidgetManager->mLastMouseX, mApp->mWidgetManager->mLastMouseY, aCursorSeedType);

		Plant* aPlant = GetTopPlantAt(aGridX, aGridY, PlantPriority::TOPPLANT_ONLY_PUMPKIN);  // [1051] 原为 TOPPLANT_ONLY_NORMAL_POSITION
		if (aPlant && aPlant->mSeedType == SeedType::SEED_PUMPKINSHELL && CanPlantAt(aGridX, aGridY, SeedType::SEED_PUMPKINSHELL) == PlantingReason::PLANTING_OK)
		{
			aPlant->mHighlighted = true;
		}
	}
}
void Board::UpdateToolTip()  //0x40EF00
{
	if (!mApp->mWidgetManager->mMouseIn || !mApp->mActive || mTimeStopCounter > 0 || mApp->GetDialogCount() > 0 || mApp->mGameScene == GameScenes::SCENE_ZOMBIES_WON)
	{
		mToolTip->mVisible = false;
		return;
	}

	// [1051] 原为 mWidgetManager->…（Widget 自己的 +10h）。原版 40EF7A mov ecx,[eax+320h]：经 mApp 取 mWidgetManager
	int aMouseX = mApp->mWidgetManager->mLastMouseX - mX;
	int aMouseY = mApp->mWidgetManager->mLastMouseY - mY;

	if (mApp->mGameScene == GameScenes::SCENE_LEVEL_INTRO)
	{
		if (!mCutScene->mSeedChoosing)
		{
			mToolTip->mVisible = false;
			return;
		}

		// [1051] 原为 ContainsPoint(mWidgetManager->mLastMouseX, mWidgetManager->mLastMouseY)。原版 40EFD8 add esi,edi / 40EFDA add edx,ebx：用 aMouseX/Y 加回 mX/mY
		if (mSeedBank->ContainsPoint(aMouseX + mX, aMouseY + mY) ||
			mApp->mSeedChooserScreen->mAlmanacButton->IsMouseOver() ||
			mApp->mSeedChooserScreen->mStoreButton->IsMouseOver() ||
			mApp->mSeedChooserScreen->mImitaterButton->IsMouseOver())
		{
			mToolTip->mVisible = false;
			return;
		}

		Zombie* aZombie = ZombieHitTest(aMouseX, aMouseY);
		if (aZombie == NULL || aZombie->mFromWave != Zombie::ZOMBIE_WAVE_CUTSCENE)
		{
			mToolTip->mVisible = false;
			return;
		}

		SexyString aZombieName = StrFormat(_S("[%s]"), GetZombieDefinition(aZombie->mZombieType).mZombieName);
		mToolTip->SetTitle(aZombieName);
		if (mApp->CanShowAlmanac() && aZombie->mZombieType != ZombieType::ZOMBIE_REDEYE_GARGANTUAR)  // [1051] 原为 ZOMBIE_GARGANTUAR
		{
			mToolTip->SetLabel(_S("[CLICK_TO_VIEW]"));
		}
		else
		{
			mToolTip->SetLabel(_S(""));
		}
		mToolTip->SetWarningText(_S(""));

		Rect aRect = aZombie->GetZombieRect();
		mToolTip->mX = aRect.mWidth / 2 + aRect.mX + 5;
		mToolTip->mY = aRect.mY + aRect.mHeight - 10;  // 原为 aRect.mHeight + aRect.mY - 10。1051 40F135 先取 mY 进 ecx、40F140 lea eax,[edx+ecx-0Ah]（edx＝mHeight）
		if (aZombie->mZombieType == ZombieType::ZOMBIE_BUNGEE)
		{
			mToolTip->mY = aZombie->mY;
		}

		mToolTip->mVisible = true;
		mToolTip->mCenter = true;

		mToolTip->mMinLeft = IMAGE_SEEDCHOOSER_BACKGROUND->GetWidth();
		if (mApp->mSeedChooserScreen->mAlmanacButton->mBtnNoDraw && mApp->mSeedChooserScreen->mStoreButton->mBtnNoDraw)
		{
			mToolTip->mMaxBottom = 600;
		}
		else
		{
			mToolTip->mMaxBottom = 570;
		}
		if (!mApp->mSeedChooserScreen->mImitaterButton->mBtnNoDraw)
		{
			mToolTip->CalculateSize();
			if (mX + mToolTip->mX - mToolTip->mWidth / 2 < 524)
			{
				mToolTip->mMaxBottom = 503;
			}
		}

		return;
	}

	if (!CanInteractWithBoardButtons())
	{
		mToolTip->mVisible = false;
		return;
	}

	mToolTip->mMinLeft = 0;
	mToolTip->mMaxBottom = BOARD_HEIGHT;
	// [1051] 原为先 SetTitle 再 SetLabel。原版 40F2A4 SetLabel、40F2D9 SetTitle、40F30B SetWarningText
	mToolTip->SetLabel(_S(""));
	mToolTip->SetTitle(_S(""));
	mToolTip->SetWarningText(_S(""));
	mToolTip->mCenter = false;
	if (mChallenge->UpdateToolTip(aMouseX, aMouseY))
	{
		return;
	}

	HitResult aHitResult;
	MouseHitTest(aMouseX, aMouseY, &aHitResult);

	if (aHitResult.mObjectType == GameObjectType::OBJECT_TYPE_SHOVEL)
	{
		mToolTip->SetLabel(_S("[SHOVEL_TOOLTIP]"));
		Rect aShovelButtonRect = GetShovelButtonRect();
		mToolTip->mX = aShovelButtonRect.mX + 35;
		mToolTip->mY = aShovelButtonRect.mY + 72;
		mToolTip->mCenter = true;
		mToolTip->mVisible = true;
	}
	// 以下三支原为各自 return; 之后另起 if（结果相同）。测试版行号表第 4389 行（mVisible = true）之后就是第 4391 行种子卡片的判断，中间只放得下 }：各支以 else if 相连、没有 return。
	//        1051 40F393 铲子那一支 jmp 40FC00，和园艺工具那一支共用尾段（写成各自 return 时方向相反）
	else if (aHitResult.mObjectType == GameObjectType::OBJECT_TYPE_NEXT_GARDEN)
	{
		mToolTip->SetLabel(_S("[NEXT_GARDEN_TOOLTIP]"));
		Rect aButtonRect = GetZenButtonRect(GameObjectType::OBJECT_TYPE_NEXT_GARDEN);  // 原为 GetShovelButtonRect()、下一句 mX = 599（＝564＋35，见 GetZenButtonRect）
		mToolTip->mX = aButtonRect.mX + 35;
		mToolTip->mY = aButtonRect.mY + 52;
		mToolTip->mCenter = true;
		mToolTip->mVisible = true;
	}
	else if (aHitResult.mObjectType == GameObjectType::OBJECT_TYPE_WATERING_CAN ||
		aHitResult.mObjectType == GameObjectType::OBJECT_TYPE_FERTILIZER ||
		aHitResult.mObjectType == GameObjectType::OBJECT_TYPE_BUG_SPRAY ||
		aHitResult.mObjectType == GameObjectType::OBJECT_TYPE_PHONOGRAPH ||
		aHitResult.mObjectType == GameObjectType::OBJECT_TYPE_CHOCOLATE ||
		aHitResult.mObjectType == GameObjectType::OBJECT_TYPE_GLOVE ||
		aHitResult.mObjectType == GameObjectType::OBJECT_TYPE_MONEY_SIGN ||
		aHitResult.mObjectType == GameObjectType::OBJECT_TYPE_WHEELBARROW ||
		aHitResult.mObjectType == GameObjectType::OBJECT_TYPE_TREE_FOOD)
	{
		if (aHitResult.mObjectType == GameObjectType::OBJECT_TYPE_WATERING_CAN)
		{
			mToolTip->SetLabel(_S("[WATERING_CAN_TOOLTIP]"));
		}
		else if (aHitResult.mObjectType == GameObjectType::OBJECT_TYPE_FERTILIZER)
		{
			mToolTip->SetLabel(_S("[FERTILIZER_TOOLTIP]"));
		}
		else if (aHitResult.mObjectType == GameObjectType::OBJECT_TYPE_BUG_SPRAY)
		{
			mToolTip->SetLabel(_S("[BUG_SPRAY_TOOLTIP]"));
		}
		else if (aHitResult.mObjectType == GameObjectType::OBJECT_TYPE_PHONOGRAPH)
		{
			mToolTip->SetLabel(_S("[PHONOGRAPH_TOOLTIP]"));
		}
		else if (aHitResult.mObjectType == GameObjectType::OBJECT_TYPE_CHOCOLATE)
		{
			mToolTip->SetLabel(_S("[CHOCOLATE_TOOLTIP]"));
		}
		else if (aHitResult.mObjectType == GameObjectType::OBJECT_TYPE_GLOVE)
		{
			mToolTip->SetLabel(_S("[GLOVE_TOOLTIP]"));
		}
		else if (aHitResult.mObjectType == GameObjectType::OBJECT_TYPE_MONEY_SIGN)
		{
			mToolTip->SetLabel(_S("[MONEY_SIGN_TOOLTIP]"));
		}
		else if (aHitResult.mObjectType == GameObjectType::OBJECT_TYPE_WHEELBARROW)
		{
			mToolTip->SetLabel(_S("[WHEELBARROW_TOOLTIP]"));
		}
		else if (aHitResult.mObjectType == GameObjectType::OBJECT_TYPE_TREE_FOOD)
		{
			mToolTip->SetLabel(_S("[TREE_FERTILIZER_TOOLTIP]"));
		}

		Rect aButtonRect = GetZenButtonRect(aHitResult.mObjectType);
		this->mToolTip->mX = aButtonRect.mX + 35;
		this->mToolTip->mY = aButtonRect.mY + 72;
		this->mToolTip->mCenter = true;
		this->mToolTip->mVisible = true;
	}
	// 原为 if (aHitResult.mObjectType != OBJECT_TYPE_SEEDPACKET) { mToolTip->mVisible = false; return; }，下面整段写在函数这一层（结果相同）。
	//        测试版行号表：第 4391 行是这个判断、隐藏写在第 4570 行（函数结尾 4572 之前）；测试版 PDB 里 aSeedPacket 排在各内层变量之后，不紧跟函数层的 aHitResult。
	//        这样写时六处隐藏的合并方式和 1051 相同（例：1051 40F264 CanInteract 那一处跳到 40EFB3、40F470 这一处跳到 40F23C）
	else if (aHitResult.mObjectType == GameObjectType::OBJECT_TYPE_SEEDPACKET)
	{
		SeedPacket* aSeedPacket = (SeedPacket*)aHitResult.mObject;
		SeedType aUseSeedType = aSeedPacket->mPacketType;
		// 原为 aSeedPacket->mPacketType == SEED_IMITATER（值相同）。1051 40F47D mov ebx,eax / cmp ebx,30h：比较的是复制出来的 aUseSeedType
		if (aUseSeedType == SeedType::SEED_IMITATER && aSeedPacket->mImitaterType != SeedType::SEED_NONE)
		{
			aUseSeedType = aSeedPacket->mImitaterType;
		}

		// 【会改变行为】下面整串标签判断与 GetNameString 的第一个参数原为 aUseSeedType。1051 40F4AC 起每一个比较都是 cmp eax,…（eax＝40F47A 读出的
		//        mPacketType，ebx 才是 aUseSeedType；测试版 41878F 同），40F710 push eax：GetNameString 收到 mPacketType，模仿者卡片显示“模仿者＋植物名”
		if (gLawnApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_BEGHOULED || gLawnApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_BEGHOULED_TWIST)
		{
			if (aSeedPacket->mPacketType == SeedType::SEED_REPEATER)
			{
				mToolTip->SetLabel(_S("[BEGHOULED_REPEATER_UPGRADE_TOOLTIP]"));
			}
			else if (aSeedPacket->mPacketType == SeedType::SEED_FUMESHROOM)
			{
				mToolTip->SetLabel(_S("[BEGHOULED_FUMESHROOM_UPGRADE_TOOLTIP]"));
			}
			else if (aSeedPacket->mPacketType == SeedType::SEED_TALLNUT)
			{
				mToolTip->SetLabel(_S("[BEGHOULED_TALLNUT_UPGRADE_TOOLTIP]"));
			}
			else if (aSeedPacket->mPacketType == SeedType::SEED_BEGHOULED_BUTTON_SHUFFLE)
			{
				mToolTip->SetLabel(_S("[BEGHOULED_SHUFFLE_TOOLTIP]"));
			}
			else if (aSeedPacket->mPacketType == SeedType::SEED_BEGHOULED_BUTTON_CRATER)
			{
				mToolTip->SetLabel(_S("[BEGHOULED_CRATER_TOOLTIP]"));
			}
		}
		else if (aSeedPacket->mPacketType == SeedType::SEED_SLOT_MACHINE_SUN)
		{
			mToolTip->SetLabel(_S("[SLOT_MACHINE_SUN_TOOLTIP]"));
		}
		else if (aSeedPacket->mPacketType == SeedType::SEED_SLOT_MACHINE_DIAMOND)
		{
			mToolTip->SetLabel(_S("[SLOT_MACHINE_DIAMOND_TOOLTIP]"));
		}
		else if (aSeedPacket->mPacketType == SeedType::SEED_ZOMBIQUARIUM_SNORKLE)
		{
			mToolTip->SetLabel(_S("[ZOMBIQUARIUM_SNORKEL_TOOLTIP]"));  // [1051] 原为 SNORKLE
		}
		else if (aSeedPacket->mPacketType == SeedType::SEED_ZOMBIQUARIUM_TROPHY)
		{
			mToolTip->SetLabel(_S("[ZOMBIQUARIUM_TROPHY_TOOLTIP]"));
		}
		else if (aSeedPacket->mPacketType == SeedType::SEED_ZOMBIE_NORMAL)
		{
			mToolTip->SetLabel(_S("[ZOMBIE]"));
		}
		else if (aSeedPacket->mPacketType == SeedType::SEED_ZOMBIE_TRAFFIC_CONE)
		{
			mToolTip->SetLabel(_S("[CONEHEAD_ZOMBIE]"));
		}
		else if (aSeedPacket->mPacketType == SeedType::SEED_ZOMBIE_POLEVAULTER)
		{
			mToolTip->SetLabel(_S("[POLE_VAULTING_ZOMBIE]"));
		}
		else if (aSeedPacket->mPacketType == SeedType::SEED_ZOMBIE_PAIL)
		{
			mToolTip->SetLabel(_S("[BUCKETHEAD_ZOMBIE]"));
		}
		else if (aSeedPacket->mPacketType == SeedType::SEED_ZOMBIE_LADDER)
		{
			mToolTip->SetLabel(_S("[LADDER_ZOMBIE]"));
		}
		else if (aSeedPacket->mPacketType == SeedType::SEED_ZOMBIE_DIGGER)
		{
			mToolTip->SetLabel(_S("[DIGGER_ZOMBIE]"));
		}
		else if (aSeedPacket->mPacketType == SeedType::SEED_ZOMBIE_BUNGEE)
		{
			mToolTip->SetLabel(_S("[BUNGEE_ZOMBIE]"));
		}
		else if (aSeedPacket->mPacketType == SeedType::SEED_ZOMBIE_FOOTBALL)
		{
			mToolTip->SetLabel(_S("[FOOTBALL_ZOMBIE]"));
		}
		else if (aSeedPacket->mPacketType == SeedType::SEED_ZOMBIE_BALLOON)
		{
			mToolTip->SetLabel(_S("[BALLOON_ZOMBIE]"));
		}
		else if (aSeedPacket->mPacketType == SeedType::SEED_ZOMBIE_SCREEN_DOOR)
		{
			mToolTip->SetLabel(_S("[SCREEN_DOOR_ZOMBIE]"));
		}
		else if (aSeedPacket->mPacketType == SeedType::SEED_ZOMBONI)
		{
			mToolTip->SetLabel(_S("[ZOMBONI]"));
		}
		else if (aSeedPacket->mPacketType == SeedType::SEED_ZOMBIE_POGO)
		{
			mToolTip->SetLabel(_S("[POGO_ZOMBIE]"));
		}
		else if (aSeedPacket->mPacketType == SeedType::SEED_ZOMBIE_DANCER)
		{
			mToolTip->SetLabel(_S("[DANCING_ZOMBIE]"));
		}
		else if (aSeedPacket->mPacketType == SeedType::SEED_ZOMBIE_GARGANTUAR)
		{
			mToolTip->SetLabel(_S("[GARGANTUAR]"));
		}
		else if (aSeedPacket->mPacketType == SeedType::SEED_ZOMBIE_IMP)
		{
			mToolTip->SetLabel(_S("[IMP]"));
		}
		else
		{
			mToolTip->SetLabel(Plant::GetNameString(aSeedPacket->mPacketType, aSeedPacket->mImitaterType));  // [1051] 原为 GetPlantDefinition().mPlantName
		}

		int aPlantCost = GetCurrentPlantCost(aSeedPacket->mPacketType, aSeedPacket->mImitaterType);
		if (mApp->mEasyPlantingCheat)
		{
			mToolTip->SetWarningText(_S("FREE_PLANTING_CHEAT"));
		}
		else if (!aSeedPacket->mActive && (gLawnApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_BEGHOULED || gLawnApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_BEGHOULED_TWIST))
		{
			if (aSeedPacket->mPacketType == SeedType::SEED_BEGHOULED_BUTTON_CRATER)
			{
				mToolTip->SetWarningText(_S("[BEGHOULED_NO_CRATERS]"));
			}
			else
			{
				mToolTip->SetWarningText(_S("[BEGHOULED_SEED_ALREADY_PURCHASED]"));
			}
		}
		else if (!aSeedPacket->mActive)
		{
			mToolTip->SetWarningText(_S("[WAITING_FOR_SEED]"));
		}
		else if (!CanTakeSunMoney(aPlantCost) && !HasConveyorBeltSeedBank() && !mApp->IsSlotMachineLevel())
		{
			mToolTip->SetWarningText(_S("[NOT_ENOUGH_SUN]"));
		}
		else if (aUseSeedType == SeedType::SEED_GATLINGPEA)
		{
			if (!PlantingRequirementsMet(aUseSeedType))
			{
				mToolTip->SetWarningText(_S("[REQUIRES_REPEATER]"));
			}
		}
		else if (aUseSeedType == SeedType::SEED_WINTERMELON)
		{
			if (!PlantingRequirementsMet(aUseSeedType))
			{
				mToolTip->SetWarningText(_S("[REQUIRES_MELONPULT]"));
			}
		}
		else if (aUseSeedType == SeedType::SEED_TWINSUNFLOWER)
		{
			if (!PlantingRequirementsMet(aUseSeedType))
			{
				mToolTip->SetWarningText(_S("[REQUIRES_SUNFLOWER]"));
			}
		}
		else if (aUseSeedType == SeedType::SEED_SPIKEROCK)
		{
			if (!PlantingRequirementsMet(aUseSeedType))
			{
				mToolTip->SetWarningText(_S("[REQUIRES_SPIKEWEED]"));
			}
		}
		else if (aUseSeedType == SeedType::SEED_COBCANNON)
		{
			if (!PlantingRequirementsMet(aUseSeedType))
			{
				mToolTip->SetWarningText(_S("[REQUIRES_KERNELPULTS]"));
			}
		}
		else if (aUseSeedType == SeedType::SEED_GOLD_MAGNET)
		{
			if (!PlantingRequirementsMet(aUseSeedType))
			{
				mToolTip->SetWarningText(_S("[REQUIRES_MAGNETSHROOM]"));
			}
		}
		else if (aUseSeedType == SeedType::SEED_GLOOMSHROOM)
		{
			if (!PlantingRequirementsMet(aUseSeedType))
			{
				mToolTip->SetWarningText(_S("[REQUIRES_FUMESHROOM]"));
			}
		}
		else if (aUseSeedType == SeedType::SEED_CATTAIL)
		{
			if (!PlantingRequirementsMet(aUseSeedType))
			{
				mToolTip->SetWarningText(_S("[REQUIRES_LILY_PAD]"));
			}
		}

		mToolTip->mX = (SEED_PACKET_WIDTH - mToolTip->mWidth) / 2 + mSeedBank->mX + aSeedPacket->mOffsetX + aSeedPacket->mX;
		mToolTip->mY = mSeedBank->mY + aSeedPacket->mY + 70;
		mToolTip->mVisible = true;
	}
	else
	{
		mToolTip->mVisible = false;
	}
}
void Board::MouseDownCobcannonFire(int x, int y, int theClickCount)  //0x40FC70
{
	if (theClickCount >= 0 && y >= 80)
	{
		// [1051] 原为 if (mCobCannonCursorDelayCounter > 0 && Distance2D(x, y, mCobCannonMouseX, mCobCannonMouseY) < 100.0f)。
		//        原版四个整数转 float 的指令在判断 mCobCannonCursorDelayCounter 的跳转之前（40FC93 cmp [edi+5754h],0 / 40FC9A fild [ebp+8] / fstp [esp+0Ch] /
		//        fild [ebp+0Ch] / fstp … / 40FCA8 fild [edi+5758h] … / 40FCBC jle 40FCF8），开根号那一段在跳转之后（40FCBE～40FCF6）：
		//        距离是先存进局部变量的——内联进来的四个参数在 if 之前赋值，只用一次的 aDistance 被编译器挪到用它的地方。
		//        原版没有 call 407B10：Distance2D 在这里被内联。结果相同（Distance2D 没有副作用）。
		float aDistance = Distance2D(x, y, mCobCannonMouseX, mCobCannonMouseY);
		if (mCobCannonCursorDelayCounter > 0 && aDistance < 100.0f)
		{
			return;  // ����⣺�����ũ�ں�� 30cs �ڣ������λ�ú�׼��λ��֮��ľ���С�� 100 ʱ�������ж�Ϊ���
		}

		if (mCursorObject->mCursorType != CursorType::CURSOR_TYPE_PLANT_FROM_DUPLICATOR)
		{
			Plant* aCobcannon = mPlants.DataArrayTryToGet(mCursorObject->mCobCannonPlantID);
			if (aCobcannon)
			{
				aCobcannon->CobCannonFire(x, y);
			}
		}
	}
	ClearCursor();
}

//0x40FD30
void Board::MouseDownWithPlant(int x, int y, int theClickCount)
{
	// �һ���꣺���¿���
	if (theClickCount < 0)
	{
		RefreshSeedPacketFromCursor();
		mApp->PlayFoley(FoleyType::FOLEY_DROP);
		return;
	}

	// ���ǽ�ʬģʽ�У����� Challenge ����
	if (mApp->IsIZombieLevel())
	{
		mChallenge->IZombieMouseDownWithZombie(x, y, theClickCount);
		return;
	}

	SeedType aPlantingSeedType = GetSeedTypeInCursor();
	int aGridX = PlantingPixelToGridX(x, y, aPlantingSeedType);
	int aGridY = PlantingPixelToGridY(x, y, aPlantingSeedType);

	// ���ڳ����ڵĵ�������¿���
	if (aGridX < 0 || aGridX >= GRIDSIZEX || aGridY < 0 || aGridY >= MAX_GRIDSIZEY)  // [1051] 原为 >
	{
		RefreshSeedPacketFromCursor();
		mApp->PlayFoley(FoleyType::FOLEY_DROP);
		return;
	}

	PlantingReason aReason = CanPlantAt(aGridX, aGridY, aPlantingSeedType);
	if (aReason != PlantingReason::PLANTING_OK)
	{
		// ���ݲ�ͬ����ֲԭ�򲥷���Ӧ����ʾ��Ļ
		if (aReason == PlantingReason::PLANTING_ONLY_ON_GRAVES)
		{
			DisplayAdvice(_S("[ADVICE_GRAVEBUSTERS_ON_GRAVES]"), MessageStyle::MESSAGE_STYLE_HINT_FAST, AdviceType::ADVICE_PLANT_GRAVEBUSTERS_ON_GRAVES);
		}
		else if (aPlantingSeedType == SeedType::SEED_LILYPAD && aReason == PlantingReason::PLANTING_ONLY_IN_POOL)  // [1051] 这三段原为 else if (种类) { if (原因) ... }；原版两个条件写在一起，原因不符时会继续比对后面的原因
		{
			DisplayAdvice(_S("[ADVICE_LILYPAD_ON_WATER]"), MessageStyle::MESSAGE_STYLE_HINT_FAST, AdviceType::ADVICE_PLANT_LILYPAD_ON_WATER);
		}
		else if (aPlantingSeedType == SeedType::SEED_TANGLEKELP && aReason == PlantingReason::PLANTING_ONLY_IN_POOL)  // [1051]
		{
			DisplayAdvice(_S("[ADVICE_TANGLEKELP_ON_WATER]"), MessageStyle::MESSAGE_STYLE_HINT_FAST, AdviceType::ADVICE_PLANT_TANGLEKELP_ON_WATER);
		}
		else if (aPlantingSeedType == SeedType::SEED_SEASHROOM && aReason == PlantingReason::PLANTING_ONLY_IN_POOL)  // [1051]
		{
			DisplayAdvice(_S("[ADVICE_SEASHROOM_ON_WATER]"), MessageStyle::MESSAGE_STYLE_HINT_FAST, AdviceType::ADVICE_PLANT_SEASHROOM_ON_WATER);
		}
		else if (aReason == PlantingReason::PLANTING_ONLY_ON_GROUND)
		{
			DisplayAdvice(_S("[ADVICE_POTATO_MINE_ON_LILY]"), MessageStyle::MESSAGE_STYLE_HINT_FAST, AdviceType::ADVICE_PLANT_POTATOE_MINE_ON_LILY);
		}
		else if (aReason == PlantingReason::PLANTING_NOT_PASSED_LINE)
		{
			DisplayAdvice(_S("[ADVICE_NOT_PASSED_LINE]"), MessageStyle::MESSAGE_STYLE_HINT_FAST, AdviceType::ADVICE_PLANT_NOT_PASSED_LINE);
		}
		else if (aReason == PlantingReason::PLANTING_NEEDS_UPGRADE)
		{
			// [1051] 原为 switch；原版的 Board::MouseDownWithPlant（40FD30）里没有跳转表，是照源码顺序逐个比较的 if 链
			if (aPlantingSeedType == SeedType::SEED_GATLINGPEA)
			{
				DisplayAdvice(_S("[ADVICE_ONLY_ON_REPEATERS]"), MessageStyle::MESSAGE_STYLE_HINT_FAST, AdviceType::ADVICE_PLANT_ONLY_ON_REPEATERS);
			}
			// [1051] 以下原为 SeedType 的次序（双子向日葵、忧郁菇、香蒲、冰瓜、吸金磁、地刺王、玉米加农炮）。原版 4100A0～410290 依次比较
			//        2Ch、29h、2Eh、2Fh、2Dh、2Ah、2Bh（＝AdviceType 25～31 的次序），各支内容相同；种类互不相同，结果相同
			else if (aPlantingSeedType == SeedType::SEED_WINTERMELON)
			{
				DisplayAdvice(_S("[ADVICE_ONLY_ON_MELONPULT]"), MessageStyle::MESSAGE_STYLE_HINT_FAST, AdviceType::ADVICE_PLANT_ONLY_ON_MELONPULT);
			}
			else if (aPlantingSeedType == SeedType::SEED_TWINSUNFLOWER)
			{
				DisplayAdvice(_S("[ADVICE_ONLY_ON_SUNFLOWER]"), MessageStyle::MESSAGE_STYLE_HINT_FAST, AdviceType::ADVICE_PLANT_ONLY_ON_SUNFLOWER);
			}
			else if (aPlantingSeedType == SeedType::SEED_SPIKEROCK)
			{
				DisplayAdvice(_S("[ADVICE_ONLY_ON_SPIKEWEED]"), MessageStyle::MESSAGE_STYLE_HINT_FAST, AdviceType::ADVICE_PLANT_ONLY_ON_SPIKEWEED);
			}
			else if (aPlantingSeedType == SeedType::SEED_COBCANNON)
			{
				DisplayAdvice(_S("[ADVICE_ONLY_ON_KERNELPULT]"), MessageStyle::MESSAGE_STYLE_HINT_FAST, AdviceType::ADVICE_PLANT_ONLY_ON_KERNELPULT);
			}
			else if (aPlantingSeedType == SeedType::SEED_GOLD_MAGNET)
			{
				DisplayAdvice(_S("[ADVICE_ONLY_ON_MAGNETSHROOM]"), MessageStyle::MESSAGE_STYLE_HINT_FAST, AdviceType::ADVICE_PLANT_ONLY_ON_MAGNETSHROOM);
			}
			else if (aPlantingSeedType == SeedType::SEED_GLOOMSHROOM)
			{
				DisplayAdvice(_S("[ADVICE_ONLY_ON_FUMESHROOM]"), MessageStyle::MESSAGE_STYLE_HINT_FAST, AdviceType::ADVICE_PLANT_ONLY_ON_FUMESHROOM);
			}
			else if (aPlantingSeedType == SeedType::SEED_CATTAIL)
			{
				DisplayAdvice(_S("[ADVICE_ONLY_ON_LILYPAD]"), MessageStyle::MESSAGE_STYLE_HINT_FAST, AdviceType::ADVICE_PLANT_ONLY_ON_LILYPAD);
			}
		}
		else if (aReason == PlantingReason::PLANTING_NOT_ON_ART)
		{
			// 测试版 41AFE0 第 4700 行 GetArtChallengeSeed、第 4701 行 GetNameString 是两个语句：种子先存进局部变量
			SeedType aArtSeed = mChallenge->GetArtChallengeSeed(aGridX, aGridY);
			SexyString aSeedName = Plant::GetNameString(aArtSeed, SeedType::SEED_NONE);
			SexyString aMessage = TodReplaceString(_S("[ADVICE_WRONG_ART_TYPE]"), _S("{SEED}"), aSeedName);  // [1051] 65648C 的字串带方括号，上游少了
			DisplayAdvice(aMessage, MessageStyle::MESSAGE_STYLE_HINT_FAST, AdviceType::ADVICE_PLANT_WRONG_ART_TYPE);
		}
		else if (aReason == PlantingReason::PLANTING_NEEDS_POT)
		{
			if (mApp->IsFirstTimeAdventureMode() && mLevel == 41)
			{
				DisplayAdvice(_S("[ADVICE_PLANT_NEED_POT1]"), MessageStyle::MESSAGE_STYLE_HINT_FAST, AdviceType::ADVICE_PLANT_NEED_POT);
			}
			else
			{
				DisplayAdvice(_S("[ADVICE_PLANT_NEED_POT2]"), MessageStyle::MESSAGE_STYLE_HINT_FAST, AdviceType::ADVICE_PLANT_NEED_POT);
			}
		}
		else if (aReason == PlantingReason::PLANTING_NOT_ON_GRAVE)
		{
			DisplayAdvice(_S("[ADVICE_PLANT_NOT_ON_GRAVE]"), MessageStyle::MESSAGE_STYLE_HINT_FAST, AdviceType::ADVICE_PLANT_NOT_ON_GRAVE);
		}
		else if (aReason == PlantingReason::PLANTING_NOT_ON_CRATER)
		{
			if (IsPoolSquare(aGridX, aGridY))
			{
				DisplayAdvice(_S("[ADVICE_CANT_PLANT_THERE]"), MessageStyle::MESSAGE_STYLE_HINT_FAST, AdviceType::ADVICE_CANT_PLANT_THERE);
			}
			else
			{
				DisplayAdvice(_S("[ADVICE_PLANT_NOT_ON_CRATER]"), MessageStyle::MESSAGE_STYLE_HINT_FAST, AdviceType::ADVICE_PLANT_NOT_ON_CRATER);
			}
		}
		else if (aReason == PlantingReason::PLANTING_NOT_ON_WATER)
		{
			if (mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_ZEN_GARDEN && mApp->mZenGarden->mGardenType == GardenType::GARDEN_AQUARIUM)
			{
				DisplayAdvice(_S("[ZEN_ONLY_AQUATIC_PLANTS]"), MessageStyle::MESSAGE_STYLE_HINT_TALL_FAST, AdviceType::ADVICE_NONE);  // [1051] 原为 MESSAGE_STYLE_HINT_FAST
			}
			else if (aPlantingSeedType == SeedType::SEED_POTATOMINE)
			{
				DisplayAdvice(_S("[ADVICE_CANT_PLANT_THERE]"), MessageStyle::MESSAGE_STYLE_HINT_FAST, AdviceType::ADVICE_CANT_PLANT_THERE);  // [1051] 原为 [ADVICE_POTATO_MINE_ON_LILY]、ADVICE_PLANT_POTATOE_MINE_ON_LILY
			}
			else
			{
				DisplayAdvice(_S("[ADVICE_PLANT_NOT_ON_WATER]"), MessageStyle::MESSAGE_STYLE_HINT_FAST, AdviceType::ADVICE_PLANT_NOT_ON_WATER);
			}
		}
		else if (aReason == PlantingReason::PLANTING_NEEDS_GROUND)
		{
			DisplayAdvice(_S("[ADVICE_PLANTING_NEEDS_GROUND]"), MessageStyle::MESSAGE_STYLE_HINT_FAST, AdviceType::ADVICE_PLANTING_NEEDS_GROUND);
		}
		else if (aReason == PlantingReason::PLANTING_NEEDS_SLEEPING)
		{
			DisplayAdvice(_S("[ADVICE_PLANTING_NEED_SLEEPING]"), MessageStyle::MESSAGE_STYLE_HINT_FAST, AdviceType::ADVICE_PLANTING_NEED_SLEEPING);
		}

		// �ض�����£�����ԭ���ֳֵ�ֲ��
		if (mCursorObject->mCursorType == CursorType::CURSOR_TYPE_PLANT_FROM_GLOVE || mApp->IsWhackAZombieLevel())
		{
			RefreshSeedPacketFromCursor();
			mApp->PlayFoley(FoleyType::FOLEY_DROP);
		}
		// ������ֲ��������˽�����ֱ����ת������
		return;
	}
	
	/* ����Ϊֲ�����Ϳ�����ֲ����� */
	// �����ֲ��ص���ʾ��Ļ
	ClearAdvice(AdviceType::ADVICE_PLANTING_NEED_SLEEPING);
	ClearAdvice(AdviceType::ADVICE_CANT_PLANT_THERE);
	ClearAdvice(AdviceType::ADVICE_PLANTING_NEEDS_GROUND);
	ClearAdvice(AdviceType::ADVICE_PLANT_NOT_ON_WATER);
	ClearAdvice(AdviceType::ADVICE_PLANT_NOT_ON_CRATER);
	ClearAdvice(AdviceType::ADVICE_PLANT_NOT_ON_GRAVE);
	ClearAdvice(AdviceType::ADVICE_PLANT_NEED_POT);
	ClearAdvice(AdviceType::ADVICE_PLANT_WRONG_ART_TYPE);
	ClearAdvice(AdviceType::ADVICE_PLANT_ONLY_ON_LILYPAD);
	ClearAdvice(AdviceType::ADVICE_PLANT_ONLY_ON_MAGNETSHROOM);
	ClearAdvice(AdviceType::ADVICE_PLANT_ONLY_ON_FUMESHROOM);
	ClearAdvice(AdviceType::ADVICE_PLANT_ONLY_ON_KERNELPULT);
	ClearAdvice(AdviceType::ADVICE_PLANT_ONLY_ON_SUNFLOWER);
	ClearAdvice(AdviceType::ADVICE_PLANT_ONLY_ON_SPIKEWEED);
	ClearAdvice(AdviceType::ADVICE_PLANT_ONLY_ON_MELONPULT);
	ClearAdvice(AdviceType::ADVICE_PLANT_ONLY_ON_REPEATERS);
	ClearAdvice(AdviceType::ADVICE_PLANT_NOT_PASSED_LINE);
	ClearAdvice(AdviceType::ADVICE_PLANT_GRAVEBUSTERS_ON_GRAVES);
	ClearAdvice(AdviceType::ADVICE_PLANT_LILYPAD_ON_WATER);
	ClearAdvice(AdviceType::ADVICE_PLANT_TANGLEKELP_ON_WATER);
	ClearAdvice(AdviceType::ADVICE_PLANT_SEASHROOM_ON_WATER);
	ClearAdvice(AdviceType::ADVICE_PLANT_POTATOE_MINE_ON_LILY);
	ClearAdvice(AdviceType::ADVICE_SURVIVE_FLAGS);

	// �������ֲ���Ǵ��ʹ��ؿ��Ŀ���ֲ��ж������Ƿ���㣺������۳����⣬�������˳�
	if (!mApp->mEasyPlantingCheat && mCursorObject->mCursorType == CursorType::CURSOR_TYPE_PLANT_FROM_BANK && !HasConveyorBeltSeedBank())
	{
		// 测试版 41AFE0 第 4796 行 GetCurrentPlantCost、第 4797 行 TakeSunMoney 是两个语句：价钱先存进局部变量
		int aCost = GetCurrentPlantCost(mCursorObject->mType, mCursorObject->mImitaterType);  // 原为 (aPlantingSeedType, SEED_NONE)。原版 41084B mov esi,[ebp+138h] 留过 HasConveyorBeltSeedBank、410862 mov edx,[esi+2Ch] / 410865 mov eax,[esi+28h]（测试版 41BC0A～41BC17 同）：传光标的 mType、mImitaterType。模仿者只能选 SEED_GATLINGPEA 之前的种子（ImitaterDialog::SeedHitTest），两种写法的价钱相同
		if (!TakeSunMoney(aCost))
		{
			return;
		}
	}

	// ������ֲ���������������ʱ���Ƚ�ԭֲ������
	// [1051] 原为先宣告 aIsAwake／aWakeUpCounter，再 GetPlantsOnLawn(…, &aPlantOnLawn) 取 mNormalPlant、mPumpkinPlant。原版这里是内联的
	//        GetTopPlantAt(…, TOPPLANT_ONLY_NORMAL_POSITION)：410884 call IsWallnutBowlingLevel / 410893 call IsInShovelTutorial / 4108A0 xor esi,esi /
	//        4108B4 call GetPlantsOnLawn / 4108B9 mov esi,[esp+30h]，之后才写 aIsAwake（4108C3）、aWakeUpCounter（4108C8）。
	//        GetPlantsOnLawn 本身做同样的边界与保龄球判断；mPumpkinPlant 在用到之前都会重新取。结果相同
	Plant* aNormalPlant = GetTopPlantAt(aGridX, aGridY, PlantPriority::TOPPLANT_ONLY_NORMAL_POSITION);
	bool aIsAwake = false;
	int aWakeUpCounter = 0;
	PlantsOnLawn aPlantOnLawn;
	if (aNormalPlant && aNormalPlant->IsUpgradableTo(aPlantingSeedType))
	{
		if (aPlantingSeedType == SeedType::SEED_GLOOMSHROOM)
		{
			// [1051] 原为 aIsAwake = !mIsAsleep; 并总是复制 mWakeUpCounter（sete）。原版 4108E3 醒着时写 1、睡着时才读 mWakeUpCounter（4108F3）
			if (!aNormalPlant->mIsAsleep)
				aIsAwake = true;
			else
				aWakeUpCounter = aNormalPlant->mWakeUpCounter;
		}
		aNormalPlant->Die();
	}
	if ((aPlantingSeedType == SeedType::SEED_WALLNUT || aPlantingSeedType == SeedType::SEED_TALLNUT) && aNormalPlant)
	{
		if (aNormalPlant->mSeedType == aPlantingSeedType)
		{
			aNormalPlant->Die();
		}
	}
	// [1051] 南瓜原为沿用开头取得的 aPlantOnLawn.mPumpkinPlant。原版在这里重新取（内联的 GetTopPlantAt(…, TOPPLANT_ONLY_PUMPKIN)）：
	//        41091C cmp ebx,1Eh / 410927 call IsWallnutBowlingLevel / 410936 call IsInShovelTutorial / 41094F call GetPlantsOnLawn /
	//        410954 mov eax,[esp+28h]（mPumpkinPlant）/ 41095C cmp [eax+24h],1Eh / 4109CF call Plant::Die
	if (aPlantingSeedType == SeedType::SEED_PUMPKINSHELL)
	{
		Plant* aPumpkinPlant = GetTopPlantAt(aGridX, aGridY, PlantPriority::TOPPLANT_ONLY_PUMPKIN);
		if (aPumpkinPlant && aPumpkinPlant->mSeedType == SeedType::SEED_PUMPKINSHELL)
		{
			aPumpkinPlant->Die();
		}
	}
	if (aPlantingSeedType == SeedType::SEED_COBCANNON)
	{
		Plant* aRightPlant = GetTopPlantAt(aGridX + 1, aGridY, PlantPriority::TOPPLANT_ONLY_NORMAL_POSITION);
		if (aRightPlant)
		{
			aRightPlant->Die();
		}
	}
	if (aPlantingSeedType == SeedType::SEED_CATTAIL)
	{
		// [1051] 原为沿用开头取得的 aPlantOnLawn。原版先重新调用一次 GetPlantsOnLawn：4109A2 cmp ebx,2Bh / 4109B3 call GetPlantsOnLawn /
		//        4109B8 mov eax,[esp+24h]（mUnderPlant）/ 4109C1 call Die / 4109C6 mov eax,[esp+30h]（mNormalPlant）/ 4109CF call Die
		GetPlantsOnLawn(aGridX, aGridY, &aPlantOnLawn);
		if (aPlantOnLawn.mUnderPlant)
		{
			aPlantOnLawn.mUnderPlant->Die();
		}
		if (aPlantOnLawn.mNormalPlant)
		{
			aPlantOnLawn.mNormalPlant->Die();
		}
	}

	if (mCursorObject->mCursorType == CursorType::CURSOR_TYPE_PLANT_FROM_GLOVE)
	{
		// [1051] 原为 DataArrayTryToGet。原版是内联的 DataArrayGet：4109EF and eax,0FFFFh / 4109F4 imul eax,eax,14Ch / 4109FA add eax,[ebp+0ACh]（没有 call DataArrayTryToGet）。手套拿着的植物一定存在，结果相同。
		Plant* aPlant = mPlants.DataArrayGet(mCursorObject->mGlovePlantID);  // 原为写在 MovePlant 的引数里。测试版 41BD99 第 4879 行 DataArrayGet、4880 行 MovePlant：先存区域变数
		mApp->mZenGarden->MovePlant(aPlant, aGridX, aGridY);
	}
	else if (mCursorObject->mCursorType == CursorType::CURSOR_TYPE_PLANT_FROM_WHEEL_BARROW)
	{
		mApp->mZenGarden->MouseDownWithFullWheelBarrow(x, y);
	}
	else if (mCursorObject->mCursorType == CursorType::CURSOR_TYPE_PLANT_FROM_USABLE_COIN)
	{
		AddPlant(aGridX, aGridY, mCursorObject->mType, mCursorObject->mImitaterType);
		// [1051] 原为 DataArrayTryToGet。原版是内联的 DataArrayGet：410A65 and esi,0FFFFh / 410A6B imul esi,esi,0D8h / 410A71 add esi,[ebp+0E4h]（没有三项检查）。
		//        之后直接 aCoin->Die()，这个硬币一定存在，结果相同。
		Coin* aCoin = mCoins.DataArrayGet(mCursorObject->mCoinID);
		mCursorObject->mCoinID = CoinID::COINID_NULL;
		aCoin->Die();
	}
	else if (mCursorObject->mCursorType == CursorType::CURSOR_TYPE_PLANT_FROM_BANK)
	{
		Plant* aPlant = AddPlant(aGridX, aGridY, mCursorObject->mType, mCursorObject->mImitaterType);
		if (aIsAwake)
		{
			aPlant->SetSleeping(false);
		}
		// 原为 else { aPlant->mWakeUpCounter = aWakeUpCounter; }。原版 410AAC call SetSleeping 之后直落到 410AB1 mov ecx,[esp+40h] / 410AB5 mov [esi+130h],ecx
		//        （测试版 41BE69 之后第 4912 行同样直落）：没有 else。醒着时 aWakeUpCounter 一定是 0（只在睡着那一支写它），新种的植物 mWakeUpCounter
		//        也是 0（PlantInitialize 写 0，SetSleeping 不写它），所以多写这一次值不变，结果相同
		aPlant->mWakeUpCounter = aWakeUpCounter;

		TOD_ASSERT(mCursorObject->mSeedBankIndex >= 0 && mCursorObject->mSeedBankIndex < mSeedBank->mNumPackets);  // 上游没有这个断言；测试版 Board::MouseDownWithPlant 第 4914 行有（下面的空断言是第 4920 行）
		mSeedBank->mSeedPackets[mCursorObject->mSeedBankIndex].WasPlanted();
	}
	else
	{

		TOD_ASSERT();
	}
	
	// ���ӹؿ��У�һ����ֲ
	if (mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_COLUMN)
	{
		for (int aRow = 0; aRow < MAX_GRIDSIZEY; aRow++)
		{
			if (aRow == aGridY || CanPlantAt(aGridX, aRow, aPlantingSeedType) != PlantingReason::PLANTING_OK)
				continue;

			if (aPlantingSeedType == SeedType::SEED_WALLNUT || aPlantingSeedType == SeedType::SEED_TALLNUT)
			{
				aNormalPlant = GetTopPlantAt(aGridX, aRow, PlantPriority::TOPPLANT_ONLY_NORMAL_POSITION);
				if (aNormalPlant && aNormalPlant->mSeedType == aPlantingSeedType)
				{
					aNormalPlant->Die();
				}
			}
			if (aPlantingSeedType == SeedType::SEED_PUMPKINSHELL)
			{
				Plant* aPumpkinPlant = GetTopPlantAt(aGridX, aRow, PlantPriority::TOPPLANT_ONLY_PUMPKIN);
				if (aPumpkinPlant && aPumpkinPlant->mSeedType == SeedType::SEED_PUMPKINSHELL)
				{
					aPumpkinPlant->Die();
				}
			}
			AddPlant(aGridX, aRow, mCursorObject->mType, mCursorObject->mImitaterType);
		}
	}

	// ���ý̳�״̬���
	if (mTutorialState == TutorialState::TUTORIAL_LEVEL_1_PLANT_PEASHOOTER)
	{
		// [1051] 原为 ?:（sbb）。原版 410BDE 两支各自 push 4／push 3 再共用呼叫
		// [1051] 原版 410BDE cmp [ebp+0BCh],esi / jl：有号比较（DataArray::mSize 是 unsigned int，所以转成 int）
		if ((int)mPlants.mSize >= 2)
			SetTutorialState(TutorialState::TUTORIAL_LEVEL_1_COMPLETED);
		else
			SetTutorialState(TutorialState::TUTORIAL_LEVEL_1_REFRESH_PEASHOOTER);
	}
	if (mTutorialState == TutorialState::TUTORIAL_LEVEL_2_PLANT_SUNFLOWER)  // 原为 else if。原版 410BED call SetTutorialState 之后直落 410BF5 cmp [ebp+5584h],6 重读状态（测试版 41BFD7 同）＝三个独立的 if。行为不变：上一支只经由 SetTutorialState 设成 3 或 4，不是 6、10；SetTutorialState 只在最后写一次 mTutorialState = theTutorialState，其间呼叫的函数都不写它
	{
		int aSunFlowersCount = CountSunFlowers();
		// 原为第一支里自己再写一次 if (!CanPickUp()) 两个 SetTutorialState，后面接 else if (aSunFlowersCount >= 3) 链。
		//        原版 410D20 DisplayAdvice 的字串解构之后直落 410D23 那唯一一份 CanPickUp 判断，410D39 cmp eax,3 / 410D3C jl 410D23 也跳回它；
		//        测试版 41AFE0 的行号：第 4959 行 DisplayAdvice、第 4962 行 >= 3、第 4964 行 COMPLETED、第 4966 行 CanPickUp、第 4968／4972 行两个状态
		//        （>= 3 写在 CanPickUp 之前）：第一支只有 DisplayAdvice，下面是独立的一串 if。结果相同：第一支 aSunFlowersCount == 2，
		//        不会进 >= 3 那一支，接着做的就是上游第一支里的那个 CanPickUp 判断
		if (aPlantingSeedType == SeedType::SEED_SUNFLOWER && aSunFlowersCount == 2)
		{
			DisplayAdvice(_S("[ADVICE_MORE_SUNFLOWERS]"), MessageStyle::MESSAGE_STYLE_TUTORIAL_LEVEL2, AdviceType::ADVICE_NONE);
		}

		if (aSunFlowersCount >= 3)
		{
			SetTutorialState(TutorialState::TUTORIAL_LEVEL_2_COMPLETED);
		}
		else if (!mSeedBank->mSeedPackets[1].CanPickUp())
		{
			SetTutorialState(TutorialState::TUTORIAL_LEVEL_2_REFRESH_SUNFLOWER);
		}
		else
		{
			SetTutorialState(TutorialState::TUTORIAL_LEVEL_2_PICK_UP_SUNFLOWER);
		}
	}
	if (mTutorialState == TutorialState::TUTORIAL_MORESUN_PLANT_SUNFLOWER)  // 原为 else if。原版 410D45 call SetTutorialState 之后直落 410D4A cmp [ebp+5584h],0Ah（测试版 41C08E 同）。行为不变：前两支只设 3、4、5、7、8，都不是 10
	{
		if (CountSunFlowers() >= 3)
		{
			SetTutorialState(TutorialState::TUTORIAL_MORESUN_COMPLETED);
			DisplayAdvice(_S("[ADVICE_PLANT_SUNFLOWER5]"), MessageStyle::MESSAGE_STYLE_TUTORIAL_LATER, AdviceType::ADVICE_PLANT_SUNFLOWER5);
			mTutorialTimer = -1;
		}
		else if (!mSeedBank->mSeedPackets[1].CanPickUp())
		{
			SetTutorialState(TutorialState::TUTORIAL_MORESUN_REFRESH_SUNFLOWER);
		}
		else
		{
			SetTutorialState(TutorialState::TUTORIAL_MORESUN_PICK_UP_SUNFLOWER);
		}
	}

	// ������ؿ������ű������������Ч
	if (mApp->IsWallnutBowlingLevel())
	{
		mApp->PlaySample(Sexy::SOUND_BOWLING);
	}

	// �������
	ClearCursor();
}
Plant* Board::ToolHitTestHelper(HitResult* theHitResult)
{
	theHitResult->mObjectType = GameObjectType::OBJECT_TYPE_PLANT;
	Plant* aPlant = (Plant*)theHitResult->mObject;
	return (aPlant->mSeedType != SeedType::SEED_GRAVEBUSTER || mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_ZEN_GARDEN) ? aPlant : NULL;
}
Plant* Board::ToolHitTest(int x, int y)  //0x410F70  // 说明见档尾（Board::ToolHitTest）  // 名字照测试版 PDB：theX→x、theY→y
{
	HitResult aHitResult;
	MouseHitTest(x, y, &aHitResult);
	if (aHitResult.mObjectType == GameObjectType::OBJECT_TYPE_PLANT)
	{
		return ToolHitTestHelper(&aHitResult);
	}
	return NULL;
}


//0x410FA0
void Board::TutorialArrowShow(int x, int y)  // 名字照测试版 PDB：theX→x、theY→y
{
	TutorialArrowRemove();
	TodParticleSystem* aParticle = mApp->AddTodParticle(x, y, MakeRenderOrder(RenderLayer::RENDER_LAYER_TOP, 0, 0), ParticleEffect::PARTICLE_SEED_PACKET_PICK);
	mTutorialParticleID = mApp->ParticleGetID(aParticle);
}

void Board::TutorialArrowRemove()  //0x411020
{
	TodParticleSystem* aParticle = mApp->ParticleTryToGet(mTutorialParticleID);  // 原为 mApp->RemoveParticle(mTutorialParticleID);。测试版 408830 第 5042 行 ParticleTryToGet、5043 行判断、5045 行 ParticleSystemDie、 5048 行清成 NULL（测试版不能跨档内联 RemoveParticle，这几行是写在这里的；逻辑与 RemoveParticle 相同）
	if (aParticle)
	{
		aParticle->ParticleSystemDie();
	}

	mTutorialParticleID = ParticleSystemID::PARTICLESYSTEMID_NULL;
}

void Board::MouseDownWithTool(int x, int y, int theClickCount, CursorType theCursorType)  //0x411060
{
	if (theClickCount < 0)
	{
		ClearCursor();
		mApp->PlayFoley(FoleyType::FOLEY_DROP);
		return;
	}

	if (mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_ZEN_GARDEN)
	{
		mApp->mZenGarden->MouseDownWithTool(x, y, theCursorType);
		return;
	}
	if (mApp->mGameMode == GameMode::GAMEMODE_TREE_OF_WISDOM)
	{
		mChallenge->TreeOfWisdomTool(x, y);
		return;
	}

	Plant* aPlant = ToolHitTest(x, y);
	if (aPlant == NULL)
	{
		mApp->PlayFoley(FoleyType::FOLEY_DROP);
	}
	else if (theCursorType == CursorType::CURSOR_TYPE_SHOVEL)
	{
		mApp->PlayFoley(FoleyType::FOLEY_USE_SHOVEL);
		mPlantsShoveled++;
		aPlant->Die();

		if (aPlant->mSeedType == SeedType::SEED_CATTAIL && GetTopPlantAt(aPlant->mPlantCol, aPlant->mRow, PlantPriority::TOPPLANT_ONLY_PUMPKIN))
		{
			NewPlant(aPlant->mPlantCol, aPlant->mRow, SeedType::SEED_LILYPAD, SeedType::SEED_NONE);
		}
		if (mTutorialState == TutorialState::TUTORIAL_SHOVEL_DIG || mTutorialState == TutorialState::TUTORIAL_SHOVEL_KEEP_DIGGING)
		{
			// [1051] 原为 SetTutorialState(… == 0 ? COMPLETED : KEEP_DIGGING)。原版 411258～411260 test / jne / push 12h / jmp / push 11h（两支各自调用、尾巴合并）
			if (CountPlantByType(SeedType::SEED_PEASHOOTER) == 0)
			{
				SetTutorialState(TutorialState::TUTORIAL_SHOVEL_COMPLETED);
			}
			else
			{
				SetTutorialState(TutorialState::TUTORIAL_SHOVEL_KEEP_DIGGING);
			}
		}
	}

	ClearCursor();
}

//0x411280
Plant* Board::SpecialPlantHitTest(int x, int y)  // 名字照测试版 PDB：aDistance→distance
{
	for (Plant* aPlant = NULL; IteratePlants(aPlant); )
	{
		if (aPlant->mSeedType == SeedType::SEED_PUMPKINSHELL)
		{
			// [1051] 原为 aMinDist = … ? 25 : 0、mX + 40。原版 4112BD fld [6795F0] / 4112C6 fstp 先设 25，找不到植物时 411335 fldz 改写；
			float aMinDist = 25.0f;  // 4112A6 fld qword [6794C8] 之后 411351 fild [esi+8] / fadd st,st(1)：浮点常数相加
			if (!GetTopPlantAt(aPlant->mPlantCol, aPlant->mRow, PlantPriority::TOPPLANT_ONLY_NORMAL_POSITION))
			{
				aMinDist = 0.0f;
			}

			float distance = Distance2D(x, y, aPlant->mX + 40.0f, aPlant->mY + 40.0f);
			if (distance >= aMinDist && distance <= 50 && y > aPlant->mY + 25.0f)  // [1051] 原为 y > aPlant->mY + 25（整数）。原版 4113B8 fld [esp+10h]（y 的 float）/ fld [esp+14h]（mY 的 float）/ fadd qword [6794E0] / fcompp
			{
				return aPlant;
			}
		}
		// [1051] 原为 else if。原版南瓜那一支没有返回时也落到 4113E1 cmp dword ptr [esi+24h],23h（重新读 mSeedType）：两个独立的 if。结果相同
		if (Plant::IsFlying(aPlant->mSeedType))
		{
			if (Distance2D(x, y, aPlant->mX + 40.0f, aPlant->mY) < 15)  // [1051] 原为 aPlant->mX + 40（整数）。原版 4113F5 fiadd dword ptr [esi+8]（加到循环外载入的 40.0）
			{
				return aPlant;
			}
		}
	}


	return NULL;
}

bool Board::MouseHitTestPlant(int x, int y, HitResult* theHitResult)  //0x411470
{
	if (mCursorObject->mCursorType == CursorType::CURSOR_TYPE_COBCANNON_TARGET || mCursorObject->mCursorType == CursorType::CURSOR_TYPE_HAMMER)
		return false;

	Plant* aPlant;
	aPlant = SpecialPlantHitTest(x, y);
	if (aPlant)
	{
		theHitResult->mObject = aPlant;
		theHitResult->mObjectType = GameObjectType::OBJECT_TYPE_PLANT;
		return true;
	}

	int aGridX = PixelToGridX(x, y);
	int aGridY = PixelToGridY(x, y);
	if (mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_ZEN_GARDEN)
	{
		aPlant = GetTopPlantAt(aGridX, aGridY, PlantPriority::TOPPLANT_ZEN_TOOL_ORDER);
		if (mCursorObject->mCursorType == CursorType::CURSOR_TYPE_WATERING_CAN && (!aPlant || !mApp->mZenGarden->PlantCanBeWatered(aPlant)))
		{
			// [1051] 原为两个 PixelToGrid 直接写在 GetTopPlantAt 的引数里（由右到左，先算 Y）。原版 411599 先 call PixelToGridX，4115A6 才 PixelToGridY
			int aTopGridX = PixelToGridX(x - 30, y - 20);
			int aTopGridY = PixelToGridY(x - 30, y - 20);
			Plant* aTopPlant = GetTopPlantAt(aTopGridX, aTopGridY, PlantPriority::TOPPLANT_ZEN_TOOL_ORDER);
			if (aTopPlant && mApp->mZenGarden->PlantCanBeWatered(aTopPlant))
			{
				aPlant = aTopPlant;
			}
		}
	}
	else
	{
		aPlant = GetTopPlantAt(aGridX, aGridY, PlantPriority::TOPPLANT_DIGGING_ORDER);
		if (aPlant && (aPlant->mSeedType == SeedType::SEED_LILYPAD || aPlant->mSeedType == SeedType::SEED_FLOWERPOT))
		{
			if (GetTopPlantAt(aGridX, aGridY, PlantPriority::TOPPLANT_ONLY_PUMPKIN))
			{
				return false;
			}
		}
	}

	// ֲ�ﲻ���ڣ������ֳ��ɿ�����ֲ�ﲻ��Ҫ�ɿ���ʱ�����ء���
	if (aPlant == NULL)
	{
		return false;
	}
	if (mCursorObject->mCursorType == CursorType::CURSOR_TYPE_CHOCOLATE && !mApp->mZenGarden->PlantCanHaveChocolate(aPlant))
	{
		theHitResult->mObject = NULL;
		theHitResult->mObjectType = GameObjectType::OBJECT_TYPE_NONE;
		return false;
	}

	theHitResult->mObject = aPlant;
	theHitResult->mObjectType = GameObjectType::OBJECT_TYPE_PLANT;
	return true;
}





//0x411730
bool Board::MouseHitTest(int x, int y, HitResult* theHitResult)
{
	if (mBoardFadeOutCounter >= 0)  // 说明见档尾（Board::MouseHitTest）
	{

		theHitResult->mObject = NULL;
		theHitResult->mObjectType = GameObjectType::OBJECT_TYPE_NONE;
		return false;
	}

	if (IsScaryPotterDaveTalking())
	{
		theHitResult->mObject = NULL;
		theHitResult->mObjectType = GameObjectType::OBJECT_TYPE_NONE;
		return false;
	}

	if (mMenuButton->IsMouseOver() && CanInteractWithBoardButtons())
	{
		theHitResult->mObjectType = GameObjectType::OBJECT_TYPE_MENU_BUTTON;
		return true;
	}

	else if (mStoreButton && mStoreButton->IsMouseOver() && CanInteractWithBoardButtons())
	{
		theHitResult->mObjectType = GameObjectType::OBJECT_TYPE_STORE_BUTTON;
		return true;
	}

	Rect aShovelButtonRect = GetShovelButtonRect();


	if (mSeedBank->MouseHitTest(x, y, theHitResult))
	{
		if (mCursorObject->mCursorType == CursorType::CURSOR_TYPE_NORMAL || 
			mCursorObject->mCursorType == CursorType::CURSOR_TYPE_COBCANNON_TARGET || 
			mCursorObject->mCursorType == CursorType::CURSOR_TYPE_HAMMER)
		{
			return true;
		}
	}

	if (mShowShovel && aShovelButtonRect.Contains(x, y) && CanInteractWithBoardButtons())
	{
		theHitResult->mObjectType = GameObjectType::OBJECT_TYPE_SHOVEL;
		return true;
	}




	if (mCursorObject->mCursorType == CursorType::CURSOR_TYPE_NORMAL || mCursorObject->mCursorType == CursorType::CURSOR_TYPE_HAMMER)
	{
		Coin* aTopCoin = NULL;

		for (Coin* aCoin = NULL; IterateCoins(aCoin); )
		{
			HitResult aHitResultCoin;
			if (aCoin->MouseHitTest(x, y, &aHitResultCoin))
			{
				Coin* aHitCoin = (Coin*)aHitResultCoin.mObject;  // 说明见档尾（Board::MouseHitTest #2）
				if (aTopCoin == NULL || aHitCoin->mRenderOrder >= aTopCoin->mRenderOrder)
				{
					theHitResult->mObject = aHitCoin; theHitResult->mObjectType = aHitResultCoin.mObjectType;
					aTopCoin = aHitCoin;
				}
			}
		}

		if (aTopCoin)
		{
			return true;
		}
	}



















	if (mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_ZEN_GARDEN)
	{
		bool canClick = false;


		if (mCursorObject->mCursorType == CursorType::CURSOR_TYPE_CHOCOLATE && !mApp->mZenGarden->IsStinkyHighOnChocolate())
		{
			canClick = true;
		}
		else if (mCursorObject->mCursorType == CursorType::CURSOR_TYPE_NORMAL && mApp->mZenGarden->IsStinkySleeping())
		{
			canClick = true;
		}

		GridItem* aStinky = mApp->mZenGarden->GetStinky();

		if (canClick && aStinky)
		{
			Rect aStinkyRect(aStinky->mPosX - 6, aStinky->mPosY - 10, 84, 90);
			if (aStinkyRect.Contains(x, y))
			{
				theHitResult->mObjectType = GameObjectType::OBJECT_TYPE_STINKY;
				return true;
			}
		}
	}

	if (mApp->mGameMode == GameMode::GAMEMODE_TREE_OF_WISDOM && mCursorObject->mCursorType == CursorType::CURSOR_TYPE_TREE_FOOD)
	{
		if (mChallenge->TreeOfWisdomHitTest(x, y, theHitResult))
		{
			return true;
		}
	}


	if (mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_ZEN_GARDEN || mApp->mGameMode == GameMode::GAMEMODE_TREE_OF_WISDOM)
	{
		if (CanInteractWithBoardButtons())
		{
			for (int i = (int)GameObjectType::OBJECT_TYPE_WATERING_CAN; i <= (int)GameObjectType::OBJECT_TYPE_NEXT_GARDEN; i++)
			{
				GameObjectType aTool = (GameObjectType)i;

				if (!CanUseGameObject(aTool))
				{
					continue;
				}

				if (aTool == GameObjectType::OBJECT_TYPE_TREE_FOOD && !mChallenge->TreeOfWisdomCanFeed())
				{
					continue;
				}

				Rect aButtonRect = GetZenButtonRect(aTool);  // 下一个花园（mX = 564）那一支在 GetZenButtonRect 里
				if (aButtonRect.Contains(x, y))
				{
					theHitResult->mObjectType = (GameObjectType)aTool;
					return true;
				}
			}
		}
	}

	if (MouseHitTestPlant(x, y, theHitResult))
	{
		return true;
	}


















	if (mApp->IsScaryPotterLevel())
	{
		if (mCursorObject->mCursorType == CursorType::CURSOR_TYPE_NORMAL &&
			mChallenge->mChallengeState != ChallengeState::STATECHALLENGE_SCARY_POTTER_MALLETING &&
			mApp->mGameScene == GameScenes::SCENE_PLAYING &&
			mApp->GetDialog(Dialogs::DIALOG_GAME_OVER) == NULL &&

			mApp->GetDialog(Dialogs::DIALOG_CONTINUE) == NULL)
		{
			int aGridX = PixelToGridX(x, y);  // 说明见档尾（Board::MouseHitTest #3）
			int aGridY = PixelToGridY(x, y);

			GridItem* aScaryPot = GetGridItemAt(GridItemType::GRIDITEM_SCARY_POT, aGridX, aGridY);
			if (aScaryPot)
			{
				theHitResult->mObject = aScaryPot;
				theHitResult->mObjectType = GameObjectType::OBJECT_TYPE_SCARY_POT;
				return true;
			}
		}
	}

	if (mApp->IsSlotMachineLevel())
	{
		Rect aSlotMachineHandleRect = mChallenge->ShotMachineGetHandleRect();


		if (aSlotMachineHandleRect.Contains(x, y) && mChallenge->mChallengeState == ChallengeState::STATECHALLENGE_NORMAL && !HasLevelAwardDropped())
		{
			theHitResult->mObjectType = GameObjectType::OBJECT_TYPE_SLOT_MACHINE_HANDLE;
			return true;
		}
	}

	theHitResult->mObject = NULL;
	theHitResult->mObjectType = GameObjectType::OBJECT_TYPE_NONE;
	return false;
}















//0x411C10
void Board::PickUpTool(GameObjectType theObjectType)
{
	if (mPaused || (mApp->mGameScene != GameScenes::SCENE_PLAYING && !mCutScene->IsInShovelTutorial()))
		return;

	// [1051] 原为 switch；原版的 Board::PickUpTool（411C10）里没有跳转表，是照源码顺序逐个比较的 if 链
	if (theObjectType == GameObjectType::OBJECT_TYPE_SHOVEL)
	{
		if (mTutorialState == TutorialState::TUTORIAL_SHOVEL_PICKUP)
		{
			SetTutorialState(TutorialState::TUTORIAL_SHOVEL_DIG);
		}
		mCursorObject->mCursorType = CursorType::CURSOR_TYPE_SHOVEL;
		mApp->PlayFoley(FoleyType::FOLEY_SHOVEL);
	}
	else if (theObjectType == GameObjectType::OBJECT_TYPE_WATERING_CAN)
	{
		if (mTutorialState == TutorialState::TUTORIAL_ZEN_GARDEN_PICKUP_WATER)
		{
			mTutorialState = TutorialState::TUTORIAL_ZEN_GARDEN_WATER_PLANT;
			DisplayAdvice(_S("[ADVICE_ZEN_GARDEN_WATER_PLANT]"), MessageStyle::MESSAGE_STYLE_ZEN_GARDEN_LONG, AdviceType::ADVICE_NONE);
			TutorialArrowRemove();
		}
		mCursorObject->mCursorType = CursorType::CURSOR_TYPE_WATERING_CAN;
		mApp->PlayFoley(FoleyType::FOLEY_DROP);
	}
	else if (theObjectType == GameObjectType::OBJECT_TYPE_FERTILIZER)
	{
		if (mApp->mPlayerInfo->mPurchases[(int)StoreItem::STORE_ITEM_FERTILIZER] > PURCHASE_COUNT_OFFSET)
		{
			mCursorObject->mCursorType = CursorType::CURSOR_TYPE_FERTILIZER;
			mApp->PlayFoley(FoleyType::FOLEY_DROP);  // [1051] 原版拿起成功时也播音效
		}
		else
		{
			mApp->PlaySample(Sexy::SOUND_BUZZER);
		}
	}
	else if (theObjectType == GameObjectType::OBJECT_TYPE_BUG_SPRAY)
	{
		if (mApp->mPlayerInfo->mPurchases[(int)StoreItem::STORE_ITEM_BUG_SPRAY] > PURCHASE_COUNT_OFFSET)
		{
			mCursorObject->mCursorType = CursorType::CURSOR_TYPE_BUG_SPRAY;
			mApp->PlayFoley(FoleyType::FOLEY_DROP);  // [1051]
		}
		else
		{
			mApp->PlaySample(Sexy::SOUND_BUZZER);
		}
	}
	else if (theObjectType == GameObjectType::OBJECT_TYPE_PHONOGRAPH)
	{
		mCursorObject->mCursorType = CursorType::CURSOR_TYPE_PHONOGRAPH;
		mApp->PlayFoley(FoleyType::FOLEY_DROP);
	}
	else if (theObjectType == GameObjectType::OBJECT_TYPE_CHOCOLATE)
	{
		if (mApp->mPlayerInfo->mPurchases[(int)StoreItem::STORE_ITEM_CHOCOLATE] > PURCHASE_COUNT_OFFSET)
		{
			mCursorObject->mCursorType = CursorType::CURSOR_TYPE_CHOCOLATE;
			mApp->PlayFoley(FoleyType::FOLEY_DROP);  // [1051]
		}
		else
		{
			mApp->PlaySample(Sexy::SOUND_BUZZER);
		}
	}
	else if (theObjectType == GameObjectType::OBJECT_TYPE_GLOVE)
	{
		mCursorObject->mCursorType = CursorType::CURSOR_TYPE_GLOVE;
		mApp->PlayFoley(FoleyType::FOLEY_DROP);
	}
	else if (theObjectType == GameObjectType::OBJECT_TYPE_MONEY_SIGN)
	{
		mCursorObject->mCursorType = CursorType::CURSOR_TYPE_MONEY_SIGN;
		mApp->PlayFoley(FoleyType::FOLEY_DROP);
	}
	else if (theObjectType == GameObjectType::OBJECT_TYPE_WHEELBARROW)
	{
		mCursorObject->mCursorType = CursorType::CURSOR_TYPE_WHEEELBARROW;
		mApp->PlayFoley(FoleyType::FOLEY_DROP);
	}
	else if (theObjectType == GameObjectType::OBJECT_TYPE_TREE_FOOD)
	{
		if (mChallenge->TreeOfWisdomCanFeed())
		{
			if (mApp->mPlayerInfo->mPurchases[(int)StoreItem::STORE_ITEM_TREE_FOOD] > PURCHASE_COUNT_OFFSET)
			{
				mCursorObject->mCursorType = CursorType::CURSOR_TYPE_TREE_FOOD;
				mApp->PlayFoley(FoleyType::FOLEY_DROP);  // [1051]
			}
			else
			{
				mApp->PlaySample(Sexy::SOUND_BUZZER);
			}
		}
	}
	else
	{
		TOD_ASSERT();
	}

	mCursorObject->mType = SeedType::SEED_NONE;
}

void Board::MouseDown(int x, int y, int theClickCount)  //0x411F20
{
	Widget::MouseDown(x, y, theClickCount);
	mIgnoreMouseUp = !CanInteractWithBoardButtons();
	if (mTimeStopCounter > 0)
		return;

	HitResult aHitResult;
	MouseHitTest(x, y, &aHitResult);
	if (mChallenge->MouseDown(x, y, theClickCount, &aHitResult))
		return;

	if (mMenuButton->IsMouseOver() && CanInteractWithBoardButtons() && theClickCount > 0)
	{
		mApp->PlaySample(Sexy::SOUND_GRAVEBUTTON);
	}
	else if (mStoreButton && mStoreButton->IsMouseOver() && CanInteractWithBoardButtons() && theClickCount > 0)
	{
		if (mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_ZEN_GARDEN || mApp->mGameMode == GameMode::GAMEMODE_TREE_OF_WISDOM)
		{
			mApp->PlaySample(Sexy::SOUND_TAP);
		}
		else if (mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_LAST_STAND || mApp->mGameMode == GameMode::GAMEMODE_UPSELL)
		{
			mApp->PlaySample(Sexy::SOUND_GRAVEBUTTON);
		}
	}

	if (mApp->mGameScene == GameScenes::SCENE_LEVEL_INTRO && mApp->mSeedChooserScreen)
	{
		mApp->mSeedChooserScreen->CancelLawnView();
	}
	if (mApp->mGameScene == GameScenes::SCENE_ZOMBIES_WON)
	{
		mCutScene->ZombieWonClick();
		return;
	}
	if (mApp->mGameScene == GameScenes::SCENE_LEVEL_INTRO)
	{
		mCutScene->MouseDown(x, y);
	}
	
	if (mApp->mTodCheatKeys && !mApp->IsScaryPotterLevel() && mNextSurvivalStageCounter > 0)
	{
		mNextSurvivalStageCounter = 2;
		for (int i = 0; i < MAX_GRIDSIZEY; i++)
		{
			if (mIceTimer[i] > mNextSurvivalStageCounter)  // [1051] 原为 > 2 与 = 2。原版 4120CF～41212D 每次重读 mNextSurvivalStageCounter 比较并写入
			{
				mIceTimer[i] = mNextSurvivalStageCounter;
			}
		}
	}

	// [1051] 原为在这里先存 aCursor。原版 41213B 在 OBJECT_TYPE_NONE 这一支里才读 mCursorObject->mCursorType
	if (aHitResult.mObjectType == GameObjectType::OBJECT_TYPE_NONE)
	{
		if (mCursorObject->mCursorType == CURSOR_TYPE_COBCANNON_TARGET)
		{
			MouseDownCobcannonFire(x, y, theClickCount);
			UpdateCursor();
			return;
		}
	}
	else if (aHitResult.mObjectType == GameObjectType::OBJECT_TYPE_COIN && theClickCount >= 0)
	{
		Coin* aCoin = (Coin*)aHitResult.mObject;
		if (aCoin->mBoard)
		{
			aCoin->MouseDown(x, y, theClickCount);
		}
		UpdateCursor();
		return;
	}

	CursorType aCursor = mCursorObject->mCursorType;
	if (aCursor == CursorType::CURSOR_TYPE_SHOVEL ||
		aCursor == CursorType::CURSOR_TYPE_WATERING_CAN ||
		aCursor == CursorType::CURSOR_TYPE_FERTILIZER ||
		aCursor == CursorType::CURSOR_TYPE_BUG_SPRAY ||
		aCursor == CursorType::CURSOR_TYPE_PHONOGRAPH ||
		aCursor == CursorType::CURSOR_TYPE_CHOCOLATE ||
		aCursor == CursorType::CURSOR_TYPE_GLOVE ||
		aCursor == CursorType::CURSOR_TYPE_MONEY_SIGN ||
		aCursor == CursorType::CURSOR_TYPE_WHEEELBARROW ||
		aCursor == CursorType::CURSOR_TYPE_TREE_FOOD)
	{
		MouseDownWithTool(x, y, theClickCount, aCursor);
	}
	else if (IsPlantInCursor())
	{
		MouseDownWithPlant(x, y, theClickCount);
	}
	else if (aHitResult.mObjectType == GameObjectType::OBJECT_TYPE_SEEDPACKET)
	{
		// [1051] 原为 if (!mPaused) 包住这一句。原版 412221 mov eax,[esp+10h] / mov ecx,[eax+4] / cmp byte ptr [ecx+164h],0：
		//        判断的是种子包的 mBoard->mPaused（SeedPacket::MouseDown 开头的第一个条件被部分内联到这里），没有本身的 mPaused。
		((SeedPacket*)aHitResult.mObject)->MouseDown(x, y, theClickCount);
	}
	else if (aHitResult.mObjectType == GameObjectType::OBJECT_TYPE_NEXT_GARDEN)
	{
		if (mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_ZEN_GARDEN)
		{
			mApp->mZenGarden->GotoNextGarden();
		}
		else if (mApp->mGameMode == GameMode::GAMEMODE_TREE_OF_WISDOM)
		{
			mChallenge->TreeOfWisdomNextGarden();
		}
		mApp->PlaySample(Sexy::SOUND_TAP);
	}
	else if (aHitResult.mObjectType == GameObjectType::OBJECT_TYPE_SHOVEL ||
		aHitResult.mObjectType == GameObjectType::OBJECT_TYPE_WATERING_CAN ||
		aHitResult.mObjectType == GameObjectType::OBJECT_TYPE_FERTILIZER ||
		aHitResult.mObjectType == GameObjectType::OBJECT_TYPE_BUG_SPRAY ||
		aHitResult.mObjectType == GameObjectType::OBJECT_TYPE_PHONOGRAPH ||
		aHitResult.mObjectType == GameObjectType::OBJECT_TYPE_CHOCOLATE ||
		aHitResult.mObjectType == GameObjectType::OBJECT_TYPE_GLOVE ||
		aHitResult.mObjectType == GameObjectType::OBJECT_TYPE_MONEY_SIGN ||
		aHitResult.mObjectType == GameObjectType::OBJECT_TYPE_WHEELBARROW ||
		aHitResult.mObjectType == GameObjectType::OBJECT_TYPE_TREE_FOOD)
	{
		PickUpTool(aHitResult.mObjectType);
	}
	else if (aHitResult.mObjectType == GameObjectType::OBJECT_TYPE_PLANT)
	{
		((Plant*)aHitResult.mObject)->MouseDown(x, y, theClickCount);
	}

	UpdateCursor();
}











//0x412330
void Board::ClearCursor()
{
	if (mAdvice->mDuration > 0)
	{
		if (mHelpIndex == AdviceType::ADVICE_PLANT_GRAVEBUSTERS_ON_GRAVES ||
			mHelpIndex == AdviceType::ADVICE_PLANT_LILYPAD_ON_WATER ||
			mHelpIndex == AdviceType::ADVICE_PLANT_TANGLEKELP_ON_WATER ||
			mHelpIndex == AdviceType::ADVICE_PLANT_SEASHROOM_ON_WATER ||
			mHelpIndex == AdviceType::ADVICE_PLANT_POTATOE_MINE_ON_LILY ||
			mHelpIndex == AdviceType::ADVICE_PLANT_WRONG_ART_TYPE ||
			mHelpIndex == AdviceType::ADVICE_PLANT_NEED_POT ||
			mHelpIndex == AdviceType::ADVICE_PLANT_NOT_PASSED_LINE ||
			mHelpIndex == AdviceType::ADVICE_PLANT_ONLY_ON_REPEATERS ||
			mHelpIndex == AdviceType::ADVICE_PLANT_ONLY_ON_MELONPULT ||
			mHelpIndex == AdviceType::ADVICE_PLANT_ONLY_ON_SUNFLOWER ||
			mHelpIndex == AdviceType::ADVICE_PLANT_ONLY_ON_KERNELPULT)  // [1051] 原版清单没有 ONLY_ON_SPIKEWEED（27）
		{
			ClearAdvice(mHelpIndex);
		}
	}

	mCursorObject->mType = SeedType::SEED_NONE;
	mCursorObject->mCursorType = CursorType::CURSOR_TYPE_NORMAL;
	mCursorObject->mSeedBankIndex = -1;
	mCursorObject->mCoinID = CoinID::COINID_NULL;
	mCursorObject->mDuplicatorPlantID = PlantID::PLANTID_NULL;
	mCursorObject->mCobCannonPlantID = PlantID::PLANTID_NULL;
	mCursorObject->mGlovePlantID = PlantID::PLANTID_NULL;

	mApp->SetCursor(CURSOR_POINTER);

	mChallenge->ClearCursor();

	if (mTutorialState == TutorialState::TUTORIAL_LEVEL_1_PLANT_PEASHOOTER)
	{
		SetTutorialState(TutorialState::TUTORIAL_LEVEL_1_PICK_UP_PEASHOOTER);
	}

	else if (mTutorialState == TutorialState::TUTORIAL_LEVEL_2_PLANT_SUNFLOWER || mTutorialState == TutorialState::TUTORIAL_LEVEL_2_REFRESH_SUNFLOWER)
	{
		if (!mSeedBank->mSeedPackets[1].CanPickUp())
		{
			SetTutorialState(TutorialState::TUTORIAL_LEVEL_2_REFRESH_SUNFLOWER);
		}
		else
		{
			SetTutorialState(TutorialState::TUTORIAL_LEVEL_2_PICK_UP_SUNFLOWER);
		}
	}

	else if (mTutorialState == TutorialState::TUTORIAL_MORESUN_PLANT_SUNFLOWER || mTutorialState == TutorialState::TUTORIAL_MORESUN_REFRESH_SUNFLOWER)
	{
		if (!mSeedBank->mSeedPackets[1].CanPickUp())
		{
			SetTutorialState(TutorialState::TUTORIAL_MORESUN_REFRESH_SUNFLOWER);
		}
		else
		{
			SetTutorialState(TutorialState::TUTORIAL_MORESUN_PICK_UP_SUNFLOWER);
		}
	}
	else if (mTutorialState == TutorialState::TUTORIAL_SHOVEL_DIG)
	{
		SetTutorialState(TutorialState::TUTORIAL_SHOVEL_PICKUP);
	}
}

bool Board::CanInteractWithBoardButtons()  //0x412490
{
	if (mPaused || mApp->GetDialogCount() > 0)
		return false;

	// [1051] 原为“不是 NORMAL、HAMMER、COBCANNON_TARGET 就返回 false”，而且排在 mBoardFadeOutCounter 的判断之后。
	//        原版把其余 15 种光标逐个列出来（4124BE cmp eax,1 / 2 / 3 / 4 / 5 / 6 / 9 / 0Ah … 412504 cmp eax,11h，都跳到 return false），
	//        之后才是 412509 cmp [esi+5600h],0 / jge
	if (mCursorObject->mCursorType == CursorType::CURSOR_TYPE_PLANT_FROM_BANK ||
		mCursorObject->mCursorType == CursorType::CURSOR_TYPE_PLANT_FROM_USABLE_COIN ||
		mCursorObject->mCursorType == CursorType::CURSOR_TYPE_PLANT_FROM_GLOVE ||
		mCursorObject->mCursorType == CursorType::CURSOR_TYPE_PLANT_FROM_DUPLICATOR ||
		mCursorObject->mCursorType == CursorType::CURSOR_TYPE_PLANT_FROM_WHEEL_BARROW ||
		mCursorObject->mCursorType == CursorType::CURSOR_TYPE_SHOVEL ||
		mCursorObject->mCursorType == CursorType::CURSOR_TYPE_WATERING_CAN ||
		mCursorObject->mCursorType == CursorType::CURSOR_TYPE_FERTILIZER ||
		mCursorObject->mCursorType == CursorType::CURSOR_TYPE_BUG_SPRAY ||
		mCursorObject->mCursorType == CursorType::CURSOR_TYPE_PHONOGRAPH ||
		mCursorObject->mCursorType == CursorType::CURSOR_TYPE_CHOCOLATE ||
		mCursorObject->mCursorType == CursorType::CURSOR_TYPE_GLOVE ||
		mCursorObject->mCursorType == CursorType::CURSOR_TYPE_MONEY_SIGN ||
		mCursorObject->mCursorType == CursorType::CURSOR_TYPE_WHEEELBARROW ||
		mCursorObject->mCursorType == CursorType::CURSOR_TYPE_TREE_FOOD)
		return false;

	if (mBoardFadeOutCounter >= 0)
		return false;

	if (mChallenge->mChallengeState == ChallengeState::STATECHALLENGE_ZEN_FADING)
		return false;

	// [1051] 原为 return mApp->mGameMode == GAMEMODE_UPSELL || mApp->mCrazyDaveState == CRAZY_DAVE_OFF;。原版两个条件各自返回（41252B jne / 41252D mov al,1 / ret；412530 cmp [eax+844h],0 / sete al / ret）
	if (mApp->mGameMode == GameMode::GAMEMODE_UPSELL)
		return true;
	if (mApp->mCrazyDaveState == CrazyDaveState::CRAZY_DAVE_OFF)
		return true;
	return false;
}

void Board::MouseUp(int x, int y, int theClickCount)  //0x412540
{
	Widget::MouseUp(x, y, theClickCount);
	if (mIgnoreMouseUp)
	{
		mIgnoreMouseUp = false;
		return;
	}

	// [1051] 原为 if (mApp->mGameMode == BEGHOULED && mChallenge->MouseUp(x, y) && theClickCount > 0)。原版 412570 先取 mChallenge，
	//        412578 比的是 [mChallenge->mApp + 7F8h]（Challenge::MouseUp 开头的判断被拆到呼叫端），只比一次；412586 test al / 41258A test ebp
	if (mChallenge->MouseUp(x, y) && theClickCount > 0)
		return;

	// [1051] 原为外层 if (CanInteractWithBoardButtons() && theClickCount > 0) 包着两个按钮。原版 412592 先看菜单按钮的 IsMouseOver、
	//        4125B9 才 call CanInteractWithBoardButtons；4125E2／4125FC 有对话框时直接跳到 412799 返回；商店按钮 4126E4 再 call 一次
	if (mMenuButton->IsMouseOver() && CanInteractWithBoardButtons() && theClickCount > 0)
	{
		if (!mApp->GetDialog(Dialogs::DIALOG_GAME_OVER) && !mApp->GetDialog(Dialogs::DIALOG_LEVEL_COMPLETE))
		{
			mMenuButton->mIsOver = false;
			mMenuButton->mIsDown = false;
			UpdateCursor();
			ClearCursor();
			if (mTutorialState == TutorialState::TUTORIAL_ZEN_GARDEN_COMPLETED)
			{
				// [1051] 原为 mApp->FinishZenGardenToturial();。原版 412631 mov [edx+888h],1、41263B mov edi,[esi+8Ch] call KillBoard、
				//        412646 mov esi,[esi+8Ch] push 0 / push 0 call PreNewGame——每一句都重新读 mApp（内联的成员函数不会在 call 之后重读）
				mApp->mBoardResult = BoardResult::BOARDRESULT_WON;
				mApp->KillBoard();
				mApp->PreNewGame(GameMode::GAMEMODE_ADVENTURE, false);
			}
			else if (mApp->mGameMode != GAMEMODE_CHALLENGE_ZEN_GARDEN && mApp->mGameMode != GAMEMODE_TREE_OF_WISDOM && mApp->mGameMode != GAMEMODE_UPSELL)
			{
				mApp->PlaySample(Sexy::SOUND_PAUSE);
				mApp->DoNewOptions(false);
			}
			else
			{
				mApp->mBoardResult = BoardResult::BOARDRESULT_QUIT;
				mApp->DoBackToMain();
			}
		}
	}
	else if (mStoreButton && mStoreButton->IsMouseOver() && CanInteractWithBoardButtons() && theClickCount > 0)
	{
		if (mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_ZEN_GARDEN)
		{
			ClearAdviceImmediately();
			mApp->mZenGarden->OpenStore();
		}
		else if (mApp->mGameMode == GameMode::GAMEMODE_TREE_OF_WISDOM)
		{
			mChallenge->TreeOfWisdomOpenStore();
		}
		else if (mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_LAST_STAND)
		{
			mChallenge->mChallengeState = ChallengeState::STATECHALLENGE_LAST_STAND_ONSLAUGHT;
			mStoreButton->mBtnNoDraw = true;
			mStoreButton->mDisabled = true;
			mZombieCountDown = 10;
			mZombieCountDownStart = 10;
		}
		else if (mApp->mGameMode == GameMode::GAMEMODE_UPSELL)
		{
			mApp->BuyGame();  // 原为 if (mApp->mDRM) { mApp->mDRM->BuyGame(); }（原版 41277F；见 LawnApp::BuyGame 的说明）
			mApp->DoBackToMain();
		}
	}
}







// 测试版 PDB 里 MouseMove 与 MouseDrag 折叠在同一个 408910（1051 是 0x40E760，虚表 656D78、656D90 两格都指向它），但各有自己的函数纪录与行号表：
//        MouseMove 是第 4004～4008 行，MouseDrag 是第 5869～5876 行（纪录排在 CanInteractWithBoardButtons 与 ShowCoinBank 之间）＝定义在 MouseUp 之后
void Board::MouseDrag(int x, int y)
{
	Widget::MouseDrag(x, y);

	mChallenge->MouseMove(x, y);



}

void Board::ShowCoinBank()  // 原为 ShowCoinBank(int theDuration = 1000) { mCoinBankFadeCount = theDuration; }。测试版 408940 没有参数： mov [ecx+55F4h],3E8h / ret；唯一传 100 的 CutScene 那一处在测试版是直接写 mCoinBankFadeCount（439F8C 等）
{
	mCoinBankFadeCount = 1000;
}

void Board::Pause(bool thePause)  //0x4127A0
{
	if (mPaused == thePause)
		return;

	// [1051] 原为 mPaused = thePause; if (thePause && mCoins > 0) ShowCoinBank();
	//        if (!thePause || mGameScene != SCENE_LEVEL_INTRO) { GamePause(thePause); GameMusicPause(thePause); }
	if (thePause)  // 说明见档尾（Board::Pause）
	{
		mPaused = true;

		if (mApp->mPlayerInfo->mCoins > 0)
		{
			ShowCoinBank();
		}


		if (mApp->mGameScene != GameScenes::SCENE_LEVEL_INTRO)
		{
			mApp->mSoundSystem->GamePause(true);
			mApp->mMusic->GameMusicPause(true);
		}
	}
	else
	{
		mPaused = false;
		mApp->mSoundSystem->GamePause(false);
		mApp->mMusic->GameMusicPause(false);
	}
}



















//0x412850
int Board::GetGraveStoneCount()
{
	int aCount = 0;

	for (GridItem* aGridItem = NULL; IterateGridItems(aGridItem); )
	{
		if (aGridItem->mGridItemType == GridItemType::GRIDITEM_GRAVESTONE)
		{
			aCount++;
		}
	}

	return aCount;
}

void Board::PickSpecialGraveStone()  //0x412890
{
	// [1051] 上游把 aGridItem 宣告在 aPickCount 之前。原版 412898 xor edi,edi（aPickCount）在前，41289E mov [esp+8],edi 拿它给 aGridItem 清零
	int aPickCount = 0;
	GridItem* aPicks[MAX_GRAVE_STONES];

	for (GridItem* aGridItem = NULL; IterateGridItems(aGridItem); )
	{
		if (aGridItem->mGridItemType == GridItemType::GRIDITEM_GRAVESTONE)
		{



			TOD_ASSERT(aPickCount < MAX_GRAVE_STONES);
			aPicks[aPickCount] = aGridItem;
			aPickCount++;
		}
	}
	if (aPickCount == 0)  // [1051] 原为 if (aPickCount > 0)。原版 4128CE test edi,edi / je（不是 jle）
	{
		return;
	}

	GridItem* aGraveStone = (GridItem*)TodPickFromArray((int*)aPicks, aPickCount);
	aGraveStone->mGridItemState = GridItemState::GRIDITEM_STATE_GRAVESTONE_SPECIAL;
}

void Board::SpawnZombiesFromPool()  //0x4128F0
{
	if (mIceTrapCounter > 0)
		return;





	
	int aCount, aZombiePoints;
	if (mLevel == 21 || mLevel == 22 || mLevel == 31 || mLevel == 32)
	{
		aCount = 2;
		aZombiePoints = 3;
	}
	else if (mLevel == 23 || mLevel == 24 || mLevel == 25 || mLevel == 33 || mLevel == 34 || mLevel == 35)
	{
		aCount = 3;
		aZombiePoints = 5;
	}
	else
	{
		aCount = 3;
		aZombiePoints = 7;
	}


	
	int aGridArrayCount = 0;
	TodWeightedGridArray aGridArray[MAX_POOL_GRID_SIZE];
	for (int aGridX = 5; aGridX < GRIDSIZEX; aGridX++)
	{
		for (int aGridY = 2; aGridY <= 3; aGridY++)
		{
			aGridArray[aGridArrayCount].mX = aGridX;
			aGridArray[aGridArrayCount].mY = aGridY;
			aGridArray[aGridArrayCount].mWeight = 10000;
			aGridArrayCount++;
			TOD_ASSERT(aGridArrayCount <= MAX_POOL_GRID_SIZE);
		}
	}

	if (aCount > aGridArrayCount)  // [1051] 原为 if (aGridArrayCount < 0) aGridArrayCount = 0;。原版是把数量限制在格子数以内（4129AB mov eax,8; cmp [aCount],eax; jle; mov [aCount],eax）
	{

		aCount = aGridArrayCount;
	}

	if (aGridArrayCount == 0)
	{
		return;
	}

	for (int i = 0; i < aCount; i++)
	{
		TodWeightedGridArray* aGrid = TodPickFromWeightedGridArray(aGridArray, aGridArrayCount);
		aGrid->mWeight = 0;



		ZombieType aZombieType = PickGraveRisingZombieType(aZombiePoints);

		const ZombieDefinition& aZombieDef = GetZombieDefinition(aZombieType);

		Zombie* aZombie = AddZombieInRow(aZombieType, aGrid->mY, mCurrentWave);

		if (aZombie == NULL)
		{
			return;
		}

		aZombie->RiseFromGrave(aGrid->mX, aGrid->mY);

		aZombiePoints -= aZombieDef.mZombieValue;
		if (aZombiePoints < 1) aZombiePoints = 1;
	}
}







//0x412A90
void Board::SetupBungeeDrop(BungeeDropGrid* theBungeeDropGrid)
{
	theBungeeDropGrid->mGridArrayCount = 0;

	for (int aGridX = 4; aGridX < GRIDSIZEX; aGridX++)
	{
		for (int aGridY = 0; aGridY <= 4; aGridY++)
		{
			int aCount = theBungeeDropGrid->mGridArrayCount;
			theBungeeDropGrid->mGridArray[aCount].mX = aGridX;
			theBungeeDropGrid->mGridArray[aCount].mY = aGridY;
			theBungeeDropGrid->mGridArray[aCount].mWeight = 10000;
			theBungeeDropGrid->mGridArrayCount++;
			TOD_ASSERT(theBungeeDropGrid->mGridArrayCount <= LENGTH(theBungeeDropGrid->mGridArray));
		}
	}
}

void Board::BungeeDropZombie(BungeeDropGrid* theBungeeDropGrid, ZombieType theZombieType)  //0x412B60  // 名字照测试版 PDB：aGrid→aResult
{
	TodWeightedGridArray* aResult = TodPickFromWeightedGridArray(theBungeeDropGrid->mGridArray, theBungeeDropGrid->mGridArrayCount);


	aResult->mWeight = 1;

	Zombie* aBungeeZombie = AddZombie(ZombieType::ZOMBIE_BUNGEE, mCurrentWave);
	Zombie* aZombie = AddZombie(theZombieType, mCurrentWave);
	TOD_ASSERT(aBungeeZombie && aZombie);

	aBungeeZombie->BungeeDropZombie(aZombie, aResult->mX, aResult->mY);
}

void Board::SpawnZombiesFromSky()  //0x412C30
{
	if (mIceTrapCounter > 0)
		return;






	int aCount, aZombiePoints;
	if (mLevel == 41 || mLevel == 42)
	{
		aCount = 2;
		aZombiePoints = 3;
	}
	else if (mLevel == 43 || mLevel == 44 || mLevel == 45)
	{
		aCount = 3;
		aZombiePoints = 5;
	}
	else
	{
		aCount = 3;
		aZombiePoints = 7;
	}
	
	BungeeDropGrid aBungeeDropGrid;
	SetupBungeeDrop(&aBungeeDropGrid);

	if (aCount > aBungeeDropGrid.mGridArrayCount)
	{

		aCount = aBungeeDropGrid.mGridArrayCount;
	}

	if (aBungeeDropGrid.mGridArrayCount == 0 || aCount <= 0)
		return;



	for (int i = 0; i < aCount; i++)
	{
		ZombieType aZombieType = PickGraveRisingZombieType(aZombiePoints);
		BungeeDropZombie(&aBungeeDropGrid, aZombieType);

		const ZombieDefinition& aZombieDef = GetZombieDefinition(aZombieType);
		aZombiePoints -= aZombieDef.mZombieValue;
		if (aZombiePoints < 1) aZombiePoints = 1;
	}
}

void Board::SpawnZombiesFromGraves()  //0x412CE0
{
	if (mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_WAR_AND_PEAS || mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_WAR_AND_PEAS_2)
		return;

	if (StageHasRoof())
	{
		SpawnZombiesFromSky();
	}
	else if (StageHasPool())
	{
		SpawnZombiesFromPool();
		return;
	}
	
	int aZombiePoints = GetGraveStoneCount();
	for (GridItem* aGridItem = NULL; IterateGridItems(aGridItem); )
	{
		if (aGridItem->mGridItemType != GridItemType::GRIDITEM_GRAVESTONE || aGridItem->mGridItemCounter < 100)
		{
			continue;
		}
		if (mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_GRAVE_DANGER && Rand(mNumWaves) > mCurrentWave)
		{
			continue;
		}

		ZombieType aZombieType = PickGraveRisingZombieType(aZombiePoints);
		// [1051] 原为在 RiseFromGrave 之后才写 GetZombieDefinition(aZombieType).mZombieValue。原版 412D9D～412DB0 在 AddZombie 之前
		//        就算出 &gZombieDefs[aZombieType] 存进 [esp+14h]，412DFF 才读 mZombieValue：定义先存成参考
		const ZombieDefinition& aZombieDef = GetZombieDefinition(aZombieType);  // 加 const：GetZombieDefinition 传回 const&（测试版）
		Zombie* aZombie = AddZombie(aZombieType, mCurrentWave);
		if (aZombie == NULL)
		{
			return;
		}

		aZombie->RiseFromGrave(aGridItem->mGridX, aGridItem->mGridY);
		aZombiePoints -= aZombieDef.mZombieValue;
		if (aZombiePoints < 1)
		{
			aZombiePoints = 1;
		}
	}
}









int Board::NumberZombiesInWave(int theWaveIndex)  // 没有呼叫端，测试版与 1051 都没有函数体，内容照上游，无从核对。位置照测试版：行号表在 SpawnZombiesFromGraves（到第 6197 行）与 TotalZombiesHealthInWave（从第 6216 行）之间空 18 行，PDB 的 Board 类别纪录也把它宣告在后者前面
{
	TOD_ASSERT(theWaveIndex >= 0 && theWaveIndex < MAX_ZOMBIE_WAVES && theWaveIndex < mNumWaves);

	for (int i = 0; i < MAX_ZOMBIES_IN_WAVE; i++)
	{
		if (mZombiesInWave[theWaveIndex][i] == ZombieType::ZOMBIE_INVALID)
		{
			return i;
		}
	}

	TOD_ASSERT();
	return 0;
}
//0x412E30
int Board::TotalZombiesHealthInWave(int theWaveIndex)
{
	int aTotalHealth = 0;

	for (Zombie* aZombie = NULL; IterateZombies(aZombie); )
	{
		if (aZombie->mFromWave != theWaveIndex)
		{
			continue;
		}

		if (aZombie->mMindControlled || aZombie->IsDeadOrDying())
		{
			continue;
		}

		if (aZombie->mZombieType == ZombieType::ZOMBIE_BUNGEE || aZombie->mRelatedZombieID != ZombieID::ZOMBIEID_NULL)
		{
			continue;
		}

		aTotalHealth += aZombie->mBodyHealth + aZombie->mHelmHealth;  // [1051] 原为一个式子 += 体 + 头盔 + 盾 * 0.2f + 飞行。原版 412E93～412EBE：整数 头盔 + 体 + 总和 先加、fild、加 盾 * 0.2 后 __ftol2，再整数加飞行
		aTotalHealth += aZombie->mShieldHealth * 0.2f;

		aTotalHealth += aZombie->mFlyingHealth;
	}

	return aTotalHealth;
}

void Board::SpawnZombieWave()  //0x412EE0
{
	mChallenge->SpawnZombieWave();

	if (mApp->IsBungeeBlitzLevel())
	{
		BungeeDropGrid aBungeeDropGrid;
		SetupBungeeDrop(&aBungeeDropGrid);

		for (int i = 0; i < MAX_ZOMBIES_IN_WAVE; i++)
		{
			ZombieType aZombieType = mZombiesInWave[mCurrentWave][i];
			if (aZombieType == ZombieType::ZOMBIE_INVALID)
				break;




			if (aZombieType == ZombieType::ZOMBIE_BUNGEE || aZombieType == ZombieType::ZOMBIE_ZAMBONI)
			{
				AddZombie(aZombieType, mCurrentWave);
			}
			else
			{
				BungeeDropZombie(&aBungeeDropGrid, aZombieType);
			}
		}
	}
	else
	{
		TOD_ASSERT(mCurrentWave >= 0 && mCurrentWave < MAX_ZOMBIE_WAVES && mCurrentWave < mNumWaves);

		for (int i = 0; i < MAX_ZOMBIES_IN_WAVE; i++)
		{
			ZombieType aZombieType = mZombiesInWave[mCurrentWave][i];
			if (aZombieType == ZombieType::ZOMBIE_INVALID)
				break;


			if (aZombieType == ZombieType::ZOMBIE_BOBSLED && !CanAddBobSled())
			{

				for (int i = 0; i < MAX_ZOMBIE_FOLLOWERS; i++)
				{
					AddZombie(ZombieType::ZOMBIE_NORMAL, mCurrentWave);  // ���� 4 ֻ��ͨ��ʬ�Դ���ѩ����ʬС��

				}
			} else {

				AddZombie(aZombieType, mCurrentWave);
			}
		}
	}
	if (mCurrentWave == mNumWaves - 1 && !mApp->IsContinuousChallenge())
	{
		mRiseFromGraveCounter = 200;
	}

	if (IsFlagWave(mCurrentWave))
	{
		mFlagRaiseCounter = FLAG_RAISE_TIME;
	}

	mCurrentWave++;
	mTotalSpawnedWaves++;
}

void Board::UpdateGameObjects()  //0x4130D0
{
	for (Plant* aPlant = NULL; IteratePlants(aPlant); )
	{
		aPlant->Update();
	}

	for (Zombie* aZombie = NULL; IterateZombies(aZombie); )
	{
		aZombie->Update();
	}

	for (Projectile* aProjectile = NULL; IterateProjectiles(aProjectile); )
	{
		aProjectile->Update();
	}

	for (Coin* aCoin = NULL; IterateCoins(aCoin); )
	{
		aCoin->Update();
	}

	for (LawnMower* aLawnMower = NULL; IterateLawnMowers(aLawnMower); )
	{
		aLawnMower->Update();
	}

	mCursorPreview->Update();
	mCursorObject->Update();

	for (int i = 0; i < mSeedBank->mNumPackets; i++)
	{

		mSeedBank->mSeedPackets[i].Update();
	}
}

void Board::StopAllZombieSounds()  //0x413220
{
	for (Zombie* aZombie = NULL; IterateZombies(aZombie); )
	{
		aZombie->StopZombieSound();
	}
}

int Board::GetSurvivalFlagsCompleted()  //0x413260
{
	int aWavesPerFlag = GetNumWavesPerFlag();
	int aFlagsCompleted = mChallenge->mSurvivalStage * GetNumWavesPerSurvivalStage() / aWavesPerFlag;

	// [1051] 原为 if (…) aCurrentWave -= 1; 之后一个 return。原版 413306 mov eax,ebx（波数 - 1）放在最后一个判断的 je 之前、
	//        不成立的路径到 41330A mov eax,edi，推测是两个 return 的尾巴被合并。结果相同。测试版 40B4B0 在 IsFlagWave 之后重读 mCurrentWave（6367、6371）：没有区域变数 aCurrentWave
	if (IsFlagWave(mCurrentWave - 1) && mBoardFadeOutCounter < 0 && !mNextSurvivalStageCounter)
	{

		return (mCurrentWave - 1) / aWavesPerFlag + aFlagsCompleted;
	}


	return mCurrentWave / aWavesPerFlag + aFlagsCompleted;

}

void Board::SurvivalSaveScore()  //0x413320
{
	if (!mApp->IsSurvivalMode())
		return;

	int aFlagsCompleted = GetSurvivalFlagsCompleted();
	// [1051] 原为 int& aFlagsRecord = mChallengeRecords[…]。原版 413350 sub ecx,1 之后比较 [edx+4*ecx+30h]，
	// 413359 重读 mApp->mPlayerInfo 再写 [edx+4*ecx+30h]：下标存在局部变量，取元素的式子写了两遍（不是引用）
	int aChallengeIndex = mApp->GetCurrentChallengeIndex();
	if (aFlagsCompleted > mApp->mPlayerInfo->mChallengeRecords[aChallengeIndex])
	{
		mApp->mPlayerInfo->mChallengeRecords[aChallengeIndex] = aFlagsCompleted;
		mApp->WriteCurrentUserConfig();
	}
}

//0x413390
void Board::PuzzleSaveStreak()
{
	// [1051] 原为先判断 IsEndlessIZombie。原版 41339C cmp eax,3Ch（GAMEMODE_SCARY_POTTER_ENDLESS）在前、4133A2 cmp eax,46h 在后
	if (!mApp->IsEndlessScaryPotter(mApp->mGameMode) && !mApp->IsEndlessIZombie(mApp->mGameMode))
		return;



	int aStreak = mChallenge->mSurvivalStage + 1;
	// [1051] 原为 int& aRecord。原版 4133C5 sub ecx,1、4133CE 重读 mApp->mPlayerInfo 再写（同 SurvivalSaveScore）
	int aChallengeIndex = mApp->GetCurrentChallengeIndex();
	if (aStreak > mApp->mPlayerInfo->mChallengeRecords[aChallengeIndex])
	{
		mApp->mPlayerInfo->mChallengeRecords[aChallengeIndex] = aStreak;
		mApp->WriteCurrentUserConfig();
	}
}

void Board::ZombiesWon(Zombie* aZombie)  //0x413400  // 名字照测试版 PDB：theZombie→aZombie、aZombie→aOtherZombie、aRect
{
	if (mApp->mGameScene == GameScenes::SCENE_ZOMBIES_WON)
		return;

	ClearAdvice(AdviceType::ADVICE_NONE);
	// [1051] 原版开头会取消换轮倒数（0x41346F；排在内联的 ClearAdvice 之后）
	if (mNextSurvivalStageCounter > 0)
		mNextSurvivalStageCounter = 0;
	mApp->mBoardResult = BoardResult::BOARDRESULT_LOST;

	for (Zombie* aOtherZombie = NULL; IterateZombies(aOtherZombie); )
	{
		if (aOtherZombie == aZombie)
			continue;

		// [1051] 4134BF～4134D3：GetZombieRect 之后 fild [esp+10h] / fcomp qword [-50.0]——具名局部变量，与浮点常数比较
		Rect aRect = aOtherZombie->GetZombieRect();
		if (aRect.mX < -50.0f ||
			aOtherZombie->mZombiePhase == ZombiePhase::PHASE_RISING_FROM_GRAVE ||
			aOtherZombie->mZombiePhase == ZombiePhase::PHASE_DANCER_RISING)
		{
			aOtherZombie->DieNoLoot();  // [1051] 上游的两个条件写成巢状、只有一个 DieNoLoot()；原版是两个独立的清场（0x4134BF–0x413528）
		}
		if ((aOtherZombie->mZombieType == ZombieType::ZOMBIE_GARGANTUAR || aOtherZombie->mZombieType == ZombieType::ZOMBIE_REDEYE_GARGANTUAR) &&
			aOtherZombie->IsDeadOrDying() && aOtherZombie->mPosX < 140)
		{
			aOtherZombie->DieNoLoot();
		}
	}
	// 原为 SurvivalSaveScore();。原版 41353E～413587 是写在这里的一段（41354A 内联的 ChallengeModeRecordsTime、413554 call GetSurvivalFlagsCompleted、
	//        413569 lea 纪录的位址之后 41356F 直接写入，没有像 SurvivalSaveScore 413359 那样重读 mPlayerInfo），没有呼叫 413320；
	//        测试版 4144B5～414505 也是（行号 6446～6453 在 ZombiesWon 里，4144C2 call ChallengeModeRecordsTime）。判断的范围与写入的条件同 SurvivalSaveScore，逻辑不变。
	 
	if (ChallengeModeRecordsTime(mApp->mGameMode))
	{
		int aFlags = GetSurvivalFlagsCompleted();
		int& aRecord = mApp->mPlayerInfo->mChallengeRecords[mApp->GetCurrentChallengeIndex()];
		if (aFlags > aRecord)
		{
			aRecord = aFlags;
			mApp->WriteCurrentUserConfig();
		}
	}

	SexyString aGameOverMsg;
	// 原为最后一个 else 支里直接 return、对话框那一段接在整个 if 链之后。原版 413400 与测试版 4143D0 的版面是：
	//        new GameOverDialog 那一段紧接在第一支之后（4135C2；测试版 414541），别的支 jmp 过去；走进屋那一段的结尾 4137CC jmp 到
	//        函数尾端共用的出口（字符串析构内联、和尾端合并成一份）；那一段里的 ClearAdvice 内联，尾端的 AddReanimation（41384D）、
	//        SetFramesForLayer（41389C）却是 call——推测两段的热度相同（if／else 各一半），不是其中一支特别冷。
	//        用一个旗标、之后 if／else 两支（没有 return）才是这个样子；旗标被跳转串接消掉，机器码里看不到，名字是推测的。
	//        逻辑不变
	bool aShowGameOverDialog = true;
	if (mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_ZOMBIQUARIUM)
	{
		aGameOverMsg = _S("[ZOMBIQUARIUM_DEATH_MESSAGE]");
	}
	else if (mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_LAST_STAND)
	{
		// 原为 GetSurvivalFlagsCompleted 写在 Pluralize 的引数里。测试版 4143D0 第 6467 行 GetSurvivalFlagsCompleted、6468 行 Pluralize：先存区域变数
		int aFlagsCompleted = GetSurvivalFlagsCompleted();
		SexyString aFlagStr = mApp->Pluralize(aFlagsCompleted, _S("[ONE_FLAG]"), _S("[COUNT_FLAGS]"));
		aGameOverMsg = TodReplaceString(_S("[LAST_STAND_DEATH_MESSAGE]"), _S("{FLAGS}"), aFlagStr);
	}
	// 原为 IsEndlessIZombie(…) || IsEndlessScaryPotter(…)。测试版 414648 先 call IsEndlessScaryPotter（第 6473 行）再 41465E call IsEndlessIZombie；1051 4136CD 先 cmp eax,3Ch（陶罐无尽）再 4136D2 cmp eax,46h（我是僵尸无尽）。
	 
	else if (mApp->IsEndlessScaryPotter(mApp->mGameMode) || mApp->IsEndlessIZombie(mApp->mGameMode))
	{
		// [1051] 原为把 mChallenge->mSurvivalStage 直接写在引数里。原版 4136F5 / 4136FB 先读进 esi，之后才 413707 建构字符串暂时物件：先存局部变量
		int aStreak = mChallenge->mSurvivalStage;
		aGameOverMsg = TodReplaceNumberString(_S("[ENDLESS_PUZZLE_DEATH_MESSAGE]"), _S("{STREAK}"), aStreak);
	}
	else if (mApp->IsIZombieLevel())
	{
		aGameOverMsg = _S("[I_ZOMBIE_DEATH_MESSAGE]");
	}
	else
	{
		aShowGameOverDialog = false;
	}

	if (!aShowGameOverDialog)
	{
		mApp->mGameScene = GameScenes::SCENE_ZOMBIES_WON;
		// 原为 if (theZombie) { theZombie->WalkIntoHouse(); }（上游为了不让空指针当掉而加的判断）。原版 41375F mov eax,[ebp+0Ch] /
		//        413762 mov dword ptr [ecx+7FCh],4 / 41376C call 534780 没有判断，测试版 414705～414716（第 6491、6492 行）也没有：照原版直接呼叫。
		//        【会改变行为】传空指针进到这一支时原版会当掉；会传空指针的两个呼叫端（ZombiquariumUpdate、IZombieUpdate）
		//        的游戏模式都走前面的讯息分支，到不了这里
		aZombie->WalkIntoHouse();

		ClearAdvice(AdviceType::ADVICE_NONE);
		mCutScene->StartZombiesWon();
		FreezeEffectsForCutscene(true);
		TutorialArrowRemove();
		UpdateCursor();
	}
	else
	{
		GameOverDialog* aGameOverDialog = new GameOverDialog(aGameOverMsg, true);
		mApp->AddDialog(Dialogs::DIALOG_GAME_OVER, aGameOverDialog);

		mApp->mMusic->StopAllMusic();
		StopAllZombieSounds();
		mApp->PlaySample(Sexy::SOUND_LOSEMUSIC);

		ReanimatorEnsureDefinitionLoaded(ReanimationType::REANIM_ZOMBIES_WON, true);
		Reanimation* aReanim = mApp->AddReanimation(-BOARD_OFFSET, 0, MakeRenderOrder(RenderLayer::RENDER_LAYER_SCREEN_FADE, 0, 0), ReanimationType::REANIM_ZOMBIES_WON);
		aReanim->mLoopType = ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD;
		// 原为一句 aReanim->GetTrackInstanceByName("fullscreen")->mTrackColor = Color::Black;。测试版 4143D0：6511 call GetTrackInstanceByName、
		//        6512 才存四个分量（[eax+4Ch]…）：先存区域变数
		ReanimatorTrackInstance* aTrackInstance = aReanim->GetTrackInstanceByName("fullscreen");
		aTrackInstance->mTrackColor = Color::Black;
		aReanim->SetFramesForLayer("anim_screen");
	}
}
bool Board::IsFinalScaryPotterStage()  //0x4138D0
{
	if (!mApp->IsScaryPotterLevel())
		return false;



	if (mApp->IsAdventureMode())
	{
		if (mChallenge->mSurvivalStage == 2)
			return true;
		return false;
	}

















	
	if (!mApp->IsEndlessScaryPotter(mApp->mGameMode))
		return true;
	return false;



}

bool Board::IsLastStandFinalStage()
{
	if (mApp->mGameMode != GameMode::GAMEMODE_CHALLENGE_LAST_STAND)  // 原为 return A && B; 一句（A、B 就是下面两个条件）。测试版 408B40：第 6558 行 je 跳过第 6560 行的 xor al,al / ret（先 return false），第 6563 行 cmp / sete al（前面没有 xor：if／else 各自 return）。这个写法单档编译与测试版逐指令相同
	{
		return false;
	}

	if (mChallenge->mSurvivalStage == LAST_STAND_FLAGS - 1)
	{
		return true;
	}
	else
	{
		return false;
	}
}

bool Board::IsFinalSurvivalStage()  //0x413920
{
	if (!mApp->IsSurvivalMode())
		return false;

	// [1051] 原为一个运算式（先内联 GetNumWavesPerSurvivalStage）。原版先内联 GetNumWavesPerFlag（41393F～413961，结果在 esi），
	//        之后才是 GetNumWavesPerSurvivalStage（413966～41399A，结果在 edx），推测先存进区域变数。结果相同
	int aWavesPerFlag = GetNumWavesPerFlag();
	int aFlags = GetNumWavesPerSurvivalStage() * (mChallenge->mSurvivalStage + 1) / aWavesPerFlag;

	if (mApp->IsSurvivalNormal(mApp->mGameMode))
	{
		if (aFlags >= 5)
			return true;
		return false;
	}





	if (mApp->IsSurvivalHard(mApp->mGameMode))
	{
		if (aFlags >= 10)
			return true;
		return false;
	}







	return false;

}
bool Board::IsSurvivalStageWithRepick()  //0x4139E0
{
	if (mApp->IsSurvivalMode() && !IsFinalSurvivalStage())
		return true;
	return false;
}
bool Board::IsLastStandStageWithRepick()  //0x413A10
{
	if (mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_LAST_STAND && !IsLastStandFinalStage())
		return true;
	return false;
}
bool Board::HasLevelAwardDropped()  //0x413A40
{
	if (mLevelAwardSpawned)  // 两个 if、各有大括号：测试版 408B60 的行号是 6613、6615、6618、6621、6624（return false）。[1051] 413A5B xor al,al / 413A5E mov al,1：不是一句 return A || B || C（那样是 xor eax,eax / mov eax,1）
	{
		return true;
	}

	if (mNextSurvivalStageCounter > 0 || mBoardFadeOutCounter >= 0)
	{

		return true;
	}

	return false;
}

void Board::UpdateSunSpawning()  //0x413A70
{
	if (StageIsNight() || 
		HasLevelAwardDropped() || 
		mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_RAINING_SEEDS || 
		mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_ICE || 
		mApp->mGameMode == GameMode::GAMEMODE_UPSELL ||
		mApp->mGameMode == GameMode::GAMEMODE_INTRO || 
		mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_ZOMBIQUARIUM || 
		mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_ZEN_GARDEN ||
		mApp->mGameMode == GameMode::GAMEMODE_TREE_OF_WISDOM || 
		mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_LAST_STAND || 
		mApp->IsIZombieLevel() ||
		mApp->IsScaryPotterLevel() || 
		mApp->IsSquirrelLevel() || 
		HasConveyorBeltSeedBank() || 
		mTutorialState == TutorialState::TUTORIAL_SLOT_MACHINE_PULL)
		return;

	if (mTutorialState == TutorialState::TUTORIAL_LEVEL_1_PICK_UP_PEASHOOTER || mTutorialState == TutorialState::TUTORIAL_LEVEL_1_PLANT_PEASHOOTER)
	{
		if (mPlants.mSize == 0)
		{
			return;
		}
	}

	mSunCountDown--;
	if (mSunCountDown != 0)
		return;

	// [1051] 原版先取阳光的 X（Rand(550) + 100），再算下一次倒数（Rand(275)），最后才 AddCoin
	int aSunX = Rand(550) + 100;
	mNumSunsFallen++;
	mSunCountDown = min(SUN_COUNTDOWN_MAX, SUN_COUNTDOWN + mNumSunsFallen * 10) + Rand(SUN_COUNTDOWN_RANGE);
	// [1051] 原为 ?:（sete / lea）。原版 413BD8 mov eax,4 / jne / 413BDF mov eax,6，先设再改写。结果相同
	CoinType aSunType = CoinType::COIN_SUN;
	if (mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_SUNNY_DAY)
		aSunType = CoinType::COIN_LARGESUN;
	AddCoin(aSunX, 60, aSunType, CoinMotion::COIN_MOTION_FROM_SKY);
}


//0x413C00
void Board::NextWaveComing()
{
	if (mCurrentWave + 1 == mNumWaves)
	{

		if (!IsSurvivalStageWithRepick() && mApp->mGameMode != GameMode::GAMEMODE_CHALLENGE_LAST_STAND && !mApp->IsContinuousChallenge())
		{













			mApp->AddReanimation(0, 30, MakeRenderOrder(RenderLayer::RENDER_LAYER_ABOVE_UI, 0, 0), ReanimationType::REANIM_FINAL_WAVE);
			mFinalWaveSoundCounter = 60;
		}
	}

	if (mCurrentWave == 0)
	{
		mApp->PlaySample(Sexy::SOUND_AWOOGA);
	}
	else if (mApp->IsWhackAZombieLevel())  // 说明见档尾（Board::NextWaveComing）
	{
		if (mCurrentWave == mNumWaves - 1)
		{
			mApp->PlaySample(Sexy::SOUND_SIREN);
		}
	}
	else if (IsFlagWave(mCurrentWave))
	{
		mApp->PlaySample(Sexy::SOUND_SIREN);
	}







}

void Board::UpdateZombieSpawning()  //0x413D00
{
	if (mApp->mGameMode == GameMode::GAMEMODE_UPSELL || mApp->mGameMode == GameMode::GAMEMODE_INTRO)
		return;

	if (mFinalWaveSoundCounter > 0)
	{
		mFinalWaveSoundCounter--;
		if (mFinalWaveSoundCounter == 0)
		{
			mApp->PlaySample(Sexy::SOUND_FINALWAVE);
		}
	}

	if (mTutorialState == TutorialState::TUTORIAL_LEVEL_1_PICK_UP_PEASHOOTER || 
		mTutorialState == TutorialState::TUTORIAL_LEVEL_1_PLANT_PEASHOOTER ||
		mTutorialState == TutorialState::TUTORIAL_LEVEL_1_REFRESH_PEASHOOTER || 
		mTutorialState == TutorialState::TUTORIAL_SLOT_MACHINE_PULL)
		return;

	if (HasLevelAwardDropped())
		return;

	if (mRiseFromGraveCounter > 0)
	{
		mRiseFromGraveCounter--;
		if (mRiseFromGraveCounter == 0)
		{
			SpawnZombiesFromGraves();
		}
	}

	// [1051] 原为 mHugeWaveCountDown > 0。原版 413DBA test eax,eax / 413DBC je（不是 jle）
	if (mHugeWaveCountDown != 0)
	{
		mHugeWaveCountDown--;
		if (mHugeWaveCountDown == 0)
		{
			ClearAdvice(AdviceType::ADVICE_HUGE_WAVE);
			NextWaveComing();
			mZombieCountDown = 1;
		}
		else
		{
			if (mHugeWaveCountDown == 725)
			{
				mApp->PlaySample(Sexy::SOUND_HUGE_WAVE);
			}
			else
			{
				if (mApp->mMusic->mCurMusicTune == MusicTune::MUSIC_TUNE_DAY_GRASSWALK || 
					mApp->mMusic->mCurMusicTune == MusicTune::MUSIC_TUNE_POOL_WATERYGRAVES || 
					mApp->mMusic->mCurMusicTune == MusicTune::MUSIC_TUNE_FOG_RIGORMORMIST ||
					mApp->mMusic->mCurMusicTune == MusicTune::MUSIC_TUNE_ROOF_GRAZETHEROOF)
				{
					if (mHugeWaveCountDown == 400)
					{
						mApp->mMusic->StartBurst();
					}
				}
				else if (mApp->mMusic->mCurMusicTune == MusicTune::MUSIC_TUNE_NIGHT_MOONGRAINS)
				{
					if (mHugeWaveCountDown == 700)
					{
						mApp->mMusic->StartBurst();
					}
				}
				return;
			}
		}
	}

	if (mChallenge->UpdateZombieSpawning())
		return;

	 
	 
	// 测试版 41DE80 第 6818 行：41DF78 先读 mCurrentWave、41DF7E 再比 mNumWaves（第 6846 行同）；原版 413DFD 起也是 esi 放 mCurrentWave、ebx 放 mNumWaves，
	//        413E09 与 413E4C 都是 cmp esi,ebx
	if (mCurrentWave == mNumWaves)
	{
		if (IsFinalSurvivalStage())
		{
			return;
		}
		if (mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_LAST_STAND)
		{
			return;
		}
		if (!mApp->IsSurvivalMode() && !mApp->IsContinuousChallenge())
		{
			return;
		}
	}

	mZombieCountDown--;
	if (mCurrentWave == mNumWaves && mApp->IsSurvivalMode())
	{
		if (mZombieCountDown == 0)
		{
			FadeOutLevel();
		}
		return;
	}

	// [1051] 原为第一个条件写 mZombieCountDown > 200。原版 413F2B cmp ecx,5 / jle、413F30 cmp eax,190h / jle、call TotalZombiesHealthInWave 之后
	//        413F4A mov eax,0C8h / cmp [edi+559Ch],eax / jle 才写 200：先比 5，最后才比 200
	// [1051] 原版 413F23 mov eax,[edi+55A0h] / sub eax,ecx 在 cmp ecx,5 之前：差先存区域变量
	int aTimeSinceWaveStart = mZombieCountDownStart - mZombieCountDown;
	// 测试版 41DE80 的行号：第 6858 行先算差（41E0A7）、
	//        第 6860 行两个比较、6863 行呼叫 TotalZombiesHealthInWave（41E0CC）、6865 行血量与 200 两个比较、6868 行改成 200：血量先存区域变数
	if (mZombieCountDown > 5 && aTimeSinceWaveStart > 400)
	{
		int aTotalHealth = TotalZombiesHealthInWave(mCurrentWave - 1);
		if (aTotalHealth <= mZombieHealthToNextWave && mZombieCountDown > 200)
		{
			mZombieCountDown = 200;
		}
	}
	if (mZombieCountDown == 5)
	{
		if (IsFlagWave(mCurrentWave))
		{
			ClearAdviceImmediately();
			DisplayAdviceAgain(_S("[ADVICE_HUGE_WAVE]"), MessageStyle::MESSAGE_STYLE_HUGE_WAVE, AdviceType::ADVICE_HUGE_WAVE);
			mHugeWaveCountDown = 750;
			return;
		}
		NextWaveComing();
	}
	// 原为 if (mZombieCountDown == 0) { … } 包住最后一段。测试版 41DE80 的行号：6886 判断、6891 SpawnZombieWave（中间是
	//        {／return;／}／空行），最后一句 6924 紧接着函数的右大括号 6925——提早 return。逻辑相同
	if (mZombieCountDown != 0)
	{
		return;
	}

	SpawnZombieWave();
	mZombieHealthWaveStart = TotalZombiesHealthInWave(mCurrentWave - 1);
	// [1051] 原为写在 else if 的条件里。原版 414001 call IsWallnutBowlingLevel、41400A cmp [ecx+7F8h],1Fh、414013 xor bl,bl／414017 mov bl,1
	//        在判断 mCurrentWave == mNumWaves（41401F）之前，之后 414057 test bl,bl：先算进 bool 区域变数
	bool aIsBowlingOrLastStand = mApp->IsWallnutBowlingLevel() || mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_LAST_STAND;

	if (mCurrentWave == mNumWaves && mApp->IsSurvivalMode())
	{
		mZombieHealthToNextWave = 0;
		mZombieCountDown = ZOMBIE_COUNTDOWN_BEFORE_REPICK;  // 原为 ZOMBIE_COUNTDOWN_BEFORE_REPICK + 1（常数原为 5499）；值同为 5500
	}
	else if (IsFlagWave(mCurrentWave) && !aIsBowlingOrLastStand)
	{
		mZombieHealthToNextWave = 0;
		mZombieCountDown = ZOMBIE_COUNTDOWN_BEFORE_FLAG;
	}
	else
	{
		mZombieHealthToNextWave = RandRangeFloat(0.5f, 0.65f) * mZombieHealthWaveStart;
		if (mApp->IsLittleTroubleLevel() || mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_COLUMN || mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_LAST_STAND)
		{
			mZombieCountDown = 750;
		}
		else
		{
			mZombieCountDown = ZOMBIE_COUNTDOWN + Rand(ZOMBIE_COUNTDOWN_RANGE);
		}
	}
	mZombieCountDownStart = mZombieCountDown;
}




















//0x414100
void Board::UpdateIce()  // 名字照测试版 PDB：aRow→y
{
	for (int y = 0; y < MAX_GRIDSIZEY; y++)
	{
		if (!mIceTimer[y])
		{
			continue;
		}

		mIceTimer[y]--;

		TodParticleSystem* aParticleIce = mApp->ParticleTryToGet(mIceParticleID[y]);

		if (mIceTimer[y] == 0)
		{
			mIceMinX[y] = BOARD_ICE_START;

			if (aParticleIce)
			{
				aParticleIce->ParticleSystemDie();
			}
		}
		else
		{
			int aPosX = mIceMinX[y];  // [1051] 原为 float aPosX、float aPosY。原版 414189 把 mIceMinX[y] 复制成整数局部变量，每个调用处才 fild（4141CA、4141E9）；GridToPixelY 的结果 4141A4 fild 之后直接存成 float 参数，中间没有存回局部变量
			int aPosY = GridToPixelY(8, y);
			if (aParticleIce == NULL)  // [1051] 原为 if (aParticleIce) { SystemMove } else { 新建 }。原版 4141A8 jne 4141E0，新建的那一支排在前面
			{
				int aRenderPosition = MakeRenderOrder(RenderLayer::RENDER_LAYER_GROUND, y, 3);
				aParticleIce = mApp->AddTodParticle(aPosX, aPosY, aRenderPosition, ParticleEffect::PARTICLE_ICE_SPARKLE);
				mIceParticleID[y] = mApp->ParticleGetID(aParticleIce);
			}
			else
			{
				aParticleIce->SystemMove(aPosX, aPosY);
			}

			int anAlpha = ClampInt(255 * mIceTimer[y] / 10, 0, 255);  // [1051] 原为写在 if／else 之后、算式是 mIceTimer[aRow] / 10。原版两行都在 else 里（414184 jmp 414246 跳过），多乘 255（4141F8 imul ecx,ecx,0FFh）。【会改变行为】
			aParticleIce->OverrideColor(NULL, Color(255, 255, 255, anAlpha));
		}
	}
}

void Board::UpdateProgressMeter()  //0x414270  // 名字照测试版 PDB：aWaveLength→aWaveWidth、aDamageTarget→aHealthRange
{
	if (mApp->IsFinalBossLevel())
	{
		Zombie* aBoss = GetBossZombie();
		if (aBoss && !aBoss->IsDeadOrDying())
		{
			mProgressMeterWidth = 150 * (aBoss->mBodyMaxHealth - aBoss->mBodyHealth) / aBoss->mBodyMaxHealth;
		}
		else
		{
			mProgressMeterWidth = 150;
		}
		return;
	}


	if (mCurrentWave == 0)
	{
		return;
	}

	if (mFlagRaiseCounter > 0)  // �����������𵹼�ʱ
	{
		mFlagRaiseCounter--;
	}



	int aTotalWidth = 150;  // ������ƽ�������ÿһС���Ľ������ܳ���
	int aNumWavesPerFlag = GetNumWavesPerFlag();  // ���ؿ���ÿ�����������Ĳ�֮ǰ��С������
	// [1051] 原为 bool aHasFlags = ProgressMeterHasFlags(); 两处 if (aHasFlags)。原版 414355、4143A0 各调用一次 ProgressMeterHasFlags
	if (ProgressMeterHasFlags())  // ��������ע����ʱ�����Ĳ�ռ�ø����Ľ�����
	{

		int aNumFlags = mNumWaves / aNumWavesPerFlag;
		aTotalWidth -= aNumFlags * 12;  // [1051] 原为 12 * mNumWaves / aNumWavesPerFlag；原版先除后乘（每面旗帜留 12 单位）
	}

	int aWaveWidth = aTotalWidth / (mNumWaves - 1);  // ÿһС��ռ�õĽ���������
	int aCurrentWaveLength = (mCurrentWave - 1) * aTotalWidth / (mNumWaves - 1);  // ��ǰ����ʼʱ�Ľ���������
	int aNextWaveLength = mCurrentWave * aTotalWidth / (mNumWaves - 1);  // ��һ����ʼʱ�Ľ���������

	if (ProgressMeterHasFlags())
	{
		int aNumFlagsPassed = mCurrentWave / aNumWavesPerFlag;  // �黹��ˢ�µ����Ĳ��ָ�ĳ���
		aCurrentWaveLength += aNumFlagsPassed * 12;
		aNextWaveLength += aNumFlagsPassed * 12;
	}

	float aFraction = (mZombieCountDownStart - mZombieCountDown) / (float)mZombieCountDownStart;  // ���ݵ���ʱ�������㵱ǰ���Ѿ����ı���

	if (mZombieHealthToNextWave != -1)
	{
		int aHealthCurrent = TotalZombiesHealthInWave(mCurrentWave - 1);  // ȡ�ñ�����ʬ�ĵ�ǰѪ��
		int aHealthRange = max(mZombieHealthWaveStart - mZombieHealthToNextWave, 1);  //��ʼʱ��Ѫ�� - ˢ��ʱ��Ѫ��  // ȡ�ã�������ʼʱ�Ľ�ʬ��Ѫ�� - ��һ��ˢ��ʱ�Ľ�ʬ��Ѫ��������������ˢ����Ҫ�Խ�ʬ��ɵ��˺�
		float aHealthFraction = (aHealthRange - aHealthCurrent + mZombieHealthToNextWave) / (float)aHealthRange;  // 说明见档尾（Board::UpdateProgressMeter）
		// ���ձ���ȡ�������ߵĽϴ�ֵ
		aFraction = max(aHealthFraction, aFraction);
	}



	// ���㵱ǰӦ���Ľ��������ȣ��������ȵķ�Χ�޶��� [1, 150] ֮��
	int aRawLength = aCurrentWaveLength + FloatRoundToInt((aNextWaveLength - aCurrentWaveLength) * aFraction);

	int aLength = ClampInt(aRawLength, 1, 150);

	int aDelta = aLength - mProgressMeterWidth;  // ȡ�õ�ǰʵ�������۵Ľ���������֮��
	// ����ֵ������һ���ĳ���ʱ��ÿ 20cs ����һ�γ��ȣ�����ÿ 5cs ����һ�γ���
	if (aDelta > aWaveWidth && (mMainCounter % 5 == 0))  // [1051] 原为 if ((… && …) || (… && …)) 一句，编出来两个暂存器对调（对照建置）。原版 41448D mov ecx,[ebx+5610h] / sub eax,ecx / mov esi,eax（aDelta 在 esi）
	{

		mProgressMeterWidth++;
	}
	else if (aDelta > 0 && (mMainCounter % 20 == 0))
	{
		mProgressMeterWidth++;
	}
}

// 位置照测试版 Board.cpp 的行号表（上游在 Board::~Board 之后）：UpdateProgressMeter
//        第 6971～7049 行、BoardInitForPlayer 第 7054～7056 行、UpdateTutorial 第 7059～7119 行。原版没有 BoardInitForPlayer 的本体（全部内联）
void BoardInitForPlayer()
{
	gShownMoreSunTutorial = false;
}

void Board::UpdateTutorial()  //0x4144E0
{
	if (mTutorialTimer > 0)
	{
		mTutorialTimer--;
	}

	if (mTutorialState == TutorialState::TUTORIAL_LEVEL_1_PICK_UP_PEASHOOTER)
	{
		if (mTutorialTimer == 0)
		{
			DisplayAdvice(_S("[ADVICE_CLICK_PEASHOOTER]"), MessageStyle::MESSAGE_STYLE_TUTORIAL_LEVEL1_STAY, AdviceType::ADVICE_NONE);
			float aPosX = mSeedBank->mX + mSeedBank->mSeedPackets[0].mX;  // [1051] 原为 mSeedPackets[1]  // [1051] 原为直接把两个 int 和传给 TutorialArrowShow。原版 414667～41469F 两个和各自 fild／fstp 成 float 存进堆叠 （[esp+14h]、[esp+10h]），再各 fld、call __ftol2_sse 转回 int 才 push——和 SetTutorialState（414CB0）一样先存两个 float
			float aPosY = mSeedBank->mY + mSeedBank->mSeedPackets[0].mY;
			TutorialArrowShow(aPosX, aPosY);
			mTutorialTimer = -1;
		}
	}
	// [1051] 下面两个 if 原为 else if。原版 4146B3、41493D 各重读一次 mTutorialState（mov eax,[esi+5584h]），前一支做完之后也再判断：
	if (mTutorialState == TutorialState::TUTORIAL_LEVEL_2_PICK_UP_SUNFLOWER ||  //        是独立的 if（前一支的 DisplayAdvice／TutorialArrowShow 不改 mTutorialState，结果相同）
		mTutorialState == TutorialState::TUTORIAL_LEVEL_2_PLANT_SUNFLOWER ||
		mTutorialState == TutorialState::TUTORIAL_LEVEL_2_REFRESH_SUNFLOWER)
	{
		if (mTutorialTimer == 0)
		{
			DisplayAdvice(_S("[ADVICE_PLANT_SUNFLOWER2]"), MessageStyle::MESSAGE_STYLE_TUTORIAL_LEVEL2, AdviceType::ADVICE_NONE);
			mTutorialTimer = -1;
		}
		else if (mZombieCountDown == 750 && mCurrentWave == 0)
		{
			DisplayAdvice(_S("[ADVICE_PLANT_SUNFLOWER3]"), MessageStyle::MESSAGE_STYLE_TUTORIAL_LEVEL2, AdviceType::ADVICE_NONE);
		}
	}
	if (mTutorialState == TutorialState::TUTORIAL_MORESUN_PICK_UP_SUNFLOWER ||
		mTutorialState == TutorialState::TUTORIAL_MORESUN_PLANT_SUNFLOWER ||

		mTutorialState == TutorialState::TUTORIAL_MORESUN_REFRESH_SUNFLOWER)
	{
		if (mTutorialTimer == 0)
		{
			DisplayAdvice(_S("[ADVICE_PLANT_SUNFLOWER5]"), MessageStyle::MESSAGE_STYLE_TUTORIAL_LATER, AdviceType::ADVICE_PLANT_SUNFLOWER5);
			mTutorialTimer = -1;
		}
	}





	// ð��ģʽ���ڹؿ�����⵽���տ�����С�� 3 ʱ�����롰�������տ����Ľ̳�
	if (mApp->IsFirstTimeAdventureMode() && mLevel >= 3 && mLevel != 5 && mLevel <= 7 && mTutorialState == TutorialState::TUTORIAL_OFF &&
		mCurrentWave >= 5 && !gShownMoreSunTutorial && mSeedBank->mSeedPackets[1].CanPickUp() && CountPlantByType(SeedType::SEED_SUNFLOWER) < 3)
	{

		TOD_ASSERT(!ChooseSeedsOnCurrentLevel());

		DisplayAdvice(_S("[ADVICE_PLANT_SUNFLOWER4]"), MessageStyle::MESSAGE_STYLE_TUTORIAL_LATER_STAY, AdviceType::ADVICE_NONE);
		gShownMoreSunTutorial = true;
		SetTutorialState(TutorialState::TUTORIAL_MORESUN_PICK_UP_SUNFLOWER);
		mTutorialTimer = 500;
	}
}

void Board::SetTutorialState(TutorialState theTutorialState)  //0x414CB0
{
	// [1051] 原为 switch；原版的 Board::SetTutorialState（414CB0）里没有跳转表，是照源码顺序逐个比较的 if 链
	if (theTutorialState == TutorialState::TUTORIAL_LEVEL_1_PICK_UP_PEASHOOTER)
	{
		if (mPlants.mSize == 0)
		{
			float aPosX = mSeedBank->mX + mSeedBank->mSeedPackets[0].mX;
			float aPosY = mSeedBank->mY + mSeedBank->mSeedPackets[0].mY;
			TutorialArrowShow(aPosX, aPosY);
			DisplayAdvice(_S("[ADVICE_CLICK_SEED_PACKET]"), MessageStyle::MESSAGE_STYLE_TUTORIAL_LEVEL1_STAY, AdviceType::ADVICE_NONE);
		}
		else
		{
			DisplayAdvice(_S("[ADVICE_ENOUGH_SUN]"), MessageStyle::MESSAGE_STYLE_TUTORIAL_LEVEL1_STAY, AdviceType::ADVICE_NONE);
			mTutorialTimer = 400;
		}
	}
	else if (theTutorialState == TutorialState::TUTORIAL_LEVEL_1_PLANT_PEASHOOTER)
	{
		mTutorialTimer = -1;
		TutorialArrowRemove();
		if (mPlants.mSize == 0)
		{
			DisplayAdvice(_S("[ADVICE_CLICK_ON_GRASS]"), MessageStyle::MESSAGE_STYLE_TUTORIAL_LEVEL1_STAY, AdviceType::ADVICE_NONE);
		}
		else
		{
			ClearAdvice(AdviceType::ADVICE_NONE);
		}
	}
	else if (theTutorialState == TutorialState::TUTORIAL_LEVEL_1_REFRESH_PEASHOOTER)
	{
		DisplayAdvice(_S("[ADVICE_PLANTED_PEASHOOTER]"), MessageStyle::MESSAGE_STYLE_TUTORIAL_LEVEL1, AdviceType::ADVICE_NONE);  // [1051] 原为 MESSAGE_STYLE_TUTORIAL_LEVEL1_STAY
		mSunCountDown = 200;  // [1051] 原为 400
	}
	else if (theTutorialState == TutorialState::TUTORIAL_LEVEL_1_COMPLETED)
	{
		DisplayAdvice(_S("[ADVICE_ZOMBIE_ONSLAUGHT]"), MessageStyle::MESSAGE_STYLE_TUTORIAL_LEVEL1, AdviceType::ADVICE_NONE);
		mZombieCountDown = 100;  // [1051] 原为 99
		mZombieCountDownStart = mZombieCountDown;
	}
	else if (theTutorialState == TutorialState::TUTORIAL_LEVEL_2_PICK_UP_SUNFLOWER || theTutorialState == TutorialState::TUTORIAL_MORESUN_PICK_UP_SUNFLOWER)
	{
		// [1051] 上游的第二个参数把 X 写了两次
		// [1051] 4158BA～4158E8：两个和各自 fild 再 call 6397D0（__ftol2_sse）——先存进 float 局部变量（同 TUTORIAL_LEVEL_1_PICK_UP_PEASHOOTER 那一支）
		float aPosX = mSeedBank->mX + mSeedBank->mSeedPackets[1].mX;
		float aPosY = mSeedBank->mY + mSeedBank->mSeedPackets[1].mY;
		TutorialArrowShow(aPosX, aPosY);
	}
	else if (theTutorialState == TutorialState::TUTORIAL_LEVEL_2_PLANT_SUNFLOWER || theTutorialState == TutorialState::TUTORIAL_LEVEL_2_REFRESH_SUNFLOWER || theTutorialState == TutorialState::TUTORIAL_MORESUN_PLANT_SUNFLOWER || theTutorialState == TutorialState::TUTORIAL_MORESUN_REFRESH_SUNFLOWER)
	{
		TutorialArrowRemove();
	}
	else if (theTutorialState == TutorialState::TUTORIAL_LEVEL_2_COMPLETED)
	{
		if (mCurrentWave == 0)
		{
			mZombieCountDown = 1000;  // [1051] 原为 999
			mZombieCountDownStart = mZombieCountDown;
		}
	}
	else if (theTutorialState == TutorialState::TUTORIAL_SLOT_MACHINE_PULL)
	{
		DisplayAdvice(_S("[ADVICE_SLOT_MACHINE_PULL]"), MessageStyle::MESSAGE_STYLE_SLOT_MACHINE, AdviceType::ADVICE_SLOT_MACHINE_PULL);
	}
	else if (theTutorialState == TutorialState::TUTORIAL_SLOT_MACHINE_COMPLETED)
	{
		ClearAdvice(AdviceType::ADVICE_SLOT_MACHINE_PULL);
	}
	else if (theTutorialState == TutorialState::TUTORIAL_SHOVEL_PICKUP)
	{
		DisplayAdvice(_S("[ADVICE_CLICK_SHOVEL]"), MessageStyle::MESSAGE_STYLE_HINT_STAY, AdviceType::ADVICE_NONE);
		Rect aShovelButtonRect = GetShovelButtonRect();
		int aPosX = aShovelButtonRect.mX + aShovelButtonRect.mWidth / 2 - 25;
		int aPosY = aShovelButtonRect.mY + aShovelButtonRect.mHeight - 65;
		TutorialArrowShow(aPosX, aPosY);
	}
	else if (theTutorialState == TutorialState::TUTORIAL_SHOVEL_DIG)
	{
		DisplayAdvice(_S("[ADVICE_CLICK_PLANT]"), MessageStyle::MESSAGE_STYLE_HINT_STAY, AdviceType::ADVICE_NONE);
		TutorialArrowRemove();
	}
	else if (theTutorialState == TutorialState::TUTORIAL_SHOVEL_KEEP_DIGGING)
	{
		DisplayAdvice(_S("[ADVICE_KEEP_DIGGING]"), MessageStyle::MESSAGE_STYLE_HINT_STAY, AdviceType::ADVICE_NONE);
	}
	else if (theTutorialState == TutorialState::TUTORIAL_SHOVEL_COMPLETED)
	{
		ClearAdvice(AdviceType::ADVICE_NONE);
		mCutScene->mCutsceneTime = 1500;
		mCutScene->mCrazyDaveDialogStart = 2410;
	}

	mTutorialState = theTutorialState;
}


//0x415920
void Board::UpdateGame()
{
	UpdateGameObjects();
	if (StageHasFog() && mFogBlownCountDown > 0)
	{
		float aMaxFogOffset = 1065.0f - LeftFogColumn() * 80.0f;
		if (mApp->mGameScene == GameScenes::SCENE_LEVEL_INTRO)
		{
			mFogOffset = TodAnimateCurveFloat(200, 0, mFogBlownCountDown, aMaxFogOffset, 0, TodCurves::CURVE_EASE_OUT);
		}
		else if (mFogBlownCountDown < 2000)
		{
			mFogOffset = TodAnimateCurveFloat(2000, 0, mFogBlownCountDown, aMaxFogOffset, 0, TodCurves::CURVE_EASE_OUT);
		}
		else if (mFogOffset < aMaxFogOffset)
		{
			mFogOffset = TodAnimateCurveFloat(-5, aMaxFogOffset, mFogOffset * 1.1f, 0, aMaxFogOffset, TodCurves::CURVE_LINEAR);
		}
	}

	if (mApp->mGameScene != GameScenes::SCENE_PLAYING && !mCutScene->ShouldRunUpsellBoard())
		return;

	mMainCounter++;
	UpdateSunSpawning();
	UpdateZombieSpawning();
	UpdateIce();
	if (mIceTrapCounter > 0)
	{
		mIceTrapCounter--;
		if (mIceTrapCounter == 0)
		{
			TodParticleSystem* aPoolSparklyParticle = mApp->ParticleTryToGet(mPoolSparklyParticleID);
			if (aPoolSparklyParticle)
			{
				aPoolSparklyParticle->mDontUpdate = false;
			}
		}
	}

	if (mFogBlownCountDown > 0)
	{
		mFogBlownCountDown--;
	}

	// [1051] 原为 if (mMainCounter == 1 && IsFirstTimeAdventureMode()) { if (mLevel == 1) … else if (mLevel == 2) … }。
	//        原版 415BC6 cmp [esi+5550h],edi / jne 415BDA，415BDA 再比一次内联的 IsFirstTimeAdventureMode、415BFB 才比 mLevel == 2
	if (mMainCounter == 1)
	{
		if (mApp->IsFirstTimeAdventureMode() && mLevel == 1)
		{
			SetTutorialState(TutorialState::TUTORIAL_LEVEL_1_PICK_UP_PEASHOOTER);
		}
		else if (mApp->IsFirstTimeAdventureMode() && mLevel == 2)
		{
			SetTutorialState(TutorialState::TUTORIAL_LEVEL_2_PICK_UP_SUNFLOWER);
			DisplayAdvice(_S("[ADVICE_PLANT_SUNFLOWER1]"), MessageStyle::MESSAGE_STYLE_TUTORIAL_LEVEL2, AdviceType::ADVICE_NONE);
			mTutorialTimer = 500;
		}
	}

	UpdateProgressMeter();
}









//0x415D40
void Board::Update()
{
	TodHesitationBracket aHesitation("Board::Update");
	Widget::Update();

	MarkDirty();

	mCutScene->Update();

	UpdateMousePosition();

	if (mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_ZEN_GARDEN)
	{
		mApp->mZenGarden->ZenGardenUpdate();
	}

	if (IsScaryPotterDaveTalking())
	{
		mApp->UpdateCrazyDave();
	}

	if (mPaused)
	{
		mChallenge->Update();
		mCursorPreview->mVisible = false;
		mCursorObject->mVisible = false;
		return;
	}

	bool aDisabled = !CanInteractWithBoardButtons() || mIgnoreMouseUp;

	if (!mMenuButton->mBtnNoDraw)
	{
		mMenuButton->mDisabled = aDisabled;
	}

	mMenuButton->Update();

	if (mStoreButton)
	{
		mStoreButton->mDisabled = aDisabled;
		mStoreButton->Update();
	}

	mApp->mEffectSystem->Update();

	mAdvice->Update();
	UpdateTutorial();



	if (mCobCannonCursorDelayCounter > 0)
	{
		mCobCannonCursorDelayCounter--;
	}

	if (mOutOfMoneyCounter > 0)
	{
		mOutOfMoneyCounter--;
	}

	if (mShakeCounter > 0)
	{
		mShakeCounter--;

		if (mShakeCounter == 0)
		{
			mX = 0;
			mY = 0;
		}
		else
		{
			if (!Rand(2))  // [1051] 原为 Rand(3)
			{
				mShakeAmountX = -mShakeAmountX;
			}
			mX = TodAnimateCurve(BOARD_SHAKE_TIME, 0, mShakeCounter, 0, mShakeAmountX, TodCurves::CURVE_BOUNCE);
			mY = TodAnimateCurve(BOARD_SHAKE_TIME, 0, mShakeCounter, 0, mShakeAmountY, TodCurves::CURVE_BOUNCE);
		}
	}

	if (mCoinBankFadeCount > 0 && mApp->GetDialog(Dialogs::DIALOG_PURCHASE_PACKET_SLOT) == NULL)
	{
		mCoinBankFadeCount--;
	}






	UpdateLayers();

	if (mTimeStopCounter > 0)

		return;






	mEffectCounter++;
	if (StageHasPool() && !mIceTrapCounter && mApp->mGameScene != GameScenes::SCENE_ZOMBIES_WON && !mCutScene->IsSurvivalRepick())
	{
		mApp->mPoolEffect->PoolEffectUpdate();
	}

	if (mBackground == BackgroundType::BACKGROUND_3_POOL && mPoolSparklyParticleID == ParticleSystemID::PARTICLESYSTEMID_NULL && mDrawCount > 0)
	{
		int aRenderPosition = MakeRenderOrder(RenderLayer::RENDER_LAYER_GROUND, 2, 0);

		TodParticleSystem* aPoolParticle = mApp->AddTodParticle(450, 295, aRenderPosition, ParticleEffect::PARTICLE_POOL_SPARKLY);
		mPoolSparklyParticleID = mApp->ParticleGetID(aPoolParticle);
	}

	UpdateGridItems();

	UpdateFwoosh();

	UpdateGame();

	UpdateFog();

	mChallenge->Update();

	UpdateLevelEndSequence();

	mPrevMouseX = mApp->mWidgetManager->mLastMouseX;
	mPrevMouseY = mApp->mWidgetManager->mLastMouseY;
}

void Board::UpdateLayers()  //0x416080
{
	// 原为对话框的回圈也包在 if (mWidgetManager) 里。原版 41608C cmp dword ptr [esi+10h],0 / 416091 je 41609D 只跳过 MarkAllDirty 的呼叫，
	//        41609D 起的回圈不论有没有 mWidgetManager 都执行；测试版 413CF0 相同（第 7429 行 if、7431 行 MarkAllDirty、7434 行 for）。
	if (mWidgetManager)  //        【会改变行为】（照原版改）：mWidgetManager 是 NULL 而又有对话框开着时，原版会对 NULL 呼叫 BringToFront
	{
		mWidgetManager->MarkAllDirty();
	}

	for (DialogList::iterator anIter = mApp->mDialogList.begin(); anIter != mApp->mDialogList.end(); ++anIter)
	{
		Dialog* aDialog = *anIter;
		mWidgetManager->BringToFront(aDialog);
		aDialog->MarkDirty();
	}
}

bool Board::RowCanHaveZombies(int theRow)  //0x416110
{
	if (theRow < 0 || theRow >= MAX_GRIDSIZEY)
	{
		return false;
	}
	// [1051] 原为一句 return (RESODDED 且 theRow <= 4) || mPlantRow[theRow] != PLANTROW_DIRT;。原版各自返回（416127 jg / 416129 mov al,1 / ret；41612C cmp [ecx+4*eax+5D8h],0 / setne al / ret）
	if (mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_RESODDED && theRow <= 4)
	{
		return true;
	}

	if (mPlantRow[theRow] != PlantRowType::PLANTROW_DIRT)
		return true;
	return false;





}

int Board::GetIceZPos(int theRow)
{
	return MakeRenderOrder(RenderLayer::RENDER_LAYER_GROUND, theRow, 2);
}

//0x416140
void Board::DrawIce(Graphics* g, int y)  // 名字照测试版 PDB：theGridY→y
{
	int aPosY = GridToPixelY(8, y) + 20;
	int aHeight = Sexy::IMAGE_ICE->GetHeight();

	int anAlpha = ClampInt(255 * mIceTimer[y] / 10, 0, 255);
	if (anAlpha < 255)
	{

		g->SetColorizeImages(true);
		g->SetColor(Color(255, 255, 255, anAlpha));
	}

	int aIceMinX = mIceMinX[y];  // [1051]原为 aWidth 紧接 aHeight 取、结尾再读 mIceMinX[theGridY]。原版 4161C3 先读 mIceMinX（存 [esp+1Ch]、416263 画冰帽时用它）， 4161D6 才 call GetWidth（588A10）
	int aBeginningX = aIceMinX + 13, aDeltaX;

	int aWidth = Sexy::IMAGE_ICE->GetWidth();




	for (int aPosX = aBeginningX; aPosX < BOARD_WIDTH; )
	{


		if (aPosX == aBeginningX)
		{

			aDeltaX = (BOARD_WIDTH - aBeginningX) % aWidth;

			if (!aDeltaX) aDeltaX = aWidth;
		}





		else aDeltaX = aWidth;



		Rect aRepeatSrcRect(aWidth - aDeltaX, 0, aDeltaX, aHeight);
		Rect aRepeatDstRect(aPosX, aPosY, aDeltaX, aHeight);
		g->DrawImage(Sexy::IMAGE_ICE, aRepeatDstRect, aRepeatSrcRect);

		aPosX += aDeltaX;
	}

	g->DrawImage(Sexy::IMAGE_ICE_CAP, aIceMinX, aPosY);

	g->SetColorizeImages(false);
}

void Board::DrawBackdrop(Graphics* g)  //0x416290
{
	// 原为 Image* aBgImage = nullptr;。原版 416290 在 switch 之前没有清零，default 那条路 4162D2 ja 41631F
	Image* aBgImage;  // 说明见档尾（Board::DrawBackdrop）
	switch (mBackground)
	{
	case BackgroundType::BACKGROUND_1_DAY:				aBgImage = Sexy::IMAGE_BACKGROUND1;						break;
	case BackgroundType::BACKGROUND_2_NIGHT:			aBgImage = Sexy::IMAGE_BACKGROUND2;						break;
	case BackgroundType::BACKGROUND_3_POOL:				aBgImage = Sexy::IMAGE_BACKGROUND3;						break;
	case BackgroundType::BACKGROUND_4_FOG:				aBgImage = Sexy::IMAGE_BACKGROUND4;						break;
	case BackgroundType::BACKGROUND_5_ROOF:				aBgImage = Sexy::IMAGE_BACKGROUND5;						break;
	case BackgroundType::BACKGROUND_6_BOSS:				aBgImage = Sexy::IMAGE_BACKGROUND6BOSS;					break;
	case BackgroundType::BACKGROUND_MUSHROOM_GARDEN:	aBgImage = Sexy::IMAGE_BACKGROUND_MUSHROOMGARDEN;		break;
	case BackgroundType::BACKGROUND_GREENHOUSE:			aBgImage = Sexy::IMAGE_BACKGROUND_GREENHOUSE;			break;
	case BackgroundType::BACKGROUND_ZOMBIQUARIUM:		aBgImage = Sexy::IMAGE_AQUARIUM1;						break;
	case BackgroundType::BACKGROUND_TREE_OF_WISDOM:		aBgImage = NULL;										break;
	default:											TOD_ASSERT();											break;
	}






	if (mLevel == 1 && mApp->IsFirstTimeAdventureMode())
	{
		g->DrawImage(Sexy::IMAGE_BACKGROUND1UNSODDED, -BOARD_OFFSET, 0);


		int aWidth = TodAnimateCurve(0, 1000, mSodPosition, 0, Sexy::IMAGE_SOD1ROW->GetWidth(), TodCurves::CURVE_LINEAR);
		Rect aSrcRect(0, 0, aWidth, Sexy::IMAGE_SOD1ROW->GetHeight());
		g->DrawImage(Sexy::IMAGE_SOD1ROW, 239 - BOARD_OFFSET, 265, aSrcRect);
	}
	else if (((mLevel == 2 || mLevel == 3) && mApp->IsFirstTimeAdventureMode()) ||
		mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_RESODDED)
	{
		g->DrawImage(Sexy::IMAGE_BACKGROUND1UNSODDED, -BOARD_OFFSET, 0);


		g->DrawImage(Sexy::IMAGE_SOD1ROW, 239 - BOARD_OFFSET, 265);


		int aWidth = TodAnimateCurve(0, 1000, mSodPosition, 0, Sexy::IMAGE_SOD3ROW->GetWidth(), TodCurves::CURVE_LINEAR);
		Rect aSrcRect(0, 0, aWidth, Sexy::IMAGE_SOD3ROW->GetHeight());
		g->DrawImage(Sexy::IMAGE_SOD3ROW, 235 - BOARD_OFFSET, 149, aSrcRect);
	}
	else if (mLevel == 4 && mApp->IsFirstTimeAdventureMode())
	{
		g->DrawImage(Sexy::IMAGE_BACKGROUND1UNSODDED, -BOARD_OFFSET, 0);


		g->DrawImage(Sexy::IMAGE_SOD3ROW, 235 - BOARD_OFFSET, 149);


		int aWidth = TodAnimateCurve(0, 1000, mSodPosition, 0, 773, TodCurves::CURVE_LINEAR);
		Rect aSrcRect(232, 0, aWidth, Sexy::IMAGE_BACKGROUND1->GetHeight());
		g->DrawImage(Sexy::IMAGE_BACKGROUND1, 232 - BOARD_OFFSET, 0, aSrcRect);
	}
	else if (aBgImage)
	{



		if (aBgImage == Sexy::IMAGE_BACKGROUND_MUSHROOMGARDEN || aBgImage == Sexy::IMAGE_BACKGROUND_GREENHOUSE || aBgImage == Sexy::IMAGE_AQUARIUM1)
		{
			g->DrawImage(aBgImage, 0, 0);
		}
		else
		{
			g->DrawImage(aBgImage, -BOARD_OFFSET, 0);
		}
	}
	if (mApp->mGameScene == GameScenes::SCENE_ZOMBIES_WON)
	{
		DrawHouseDoorBottom(g);
	}

	if (StageHasPool())
	{
		mApp->mPoolEffect->PoolEffectDraw(g, StageIsNight());
	}


	if (mTutorialState == TutorialState::TUTORIAL_LEVEL_1_PLANT_PEASHOOTER)
	{
		Graphics aClipG(*g);
		// [1051] 原为先 SetColorizeImages(true) 再 SetColor(GetFlashingColor(…))。原版 4165B8 call GetFlashingColor 之后才 4165C6 call 586D10（同 DrawTopRightUI）。结果相同
		Color aFlashingColor = GetFlashingColor(mMainCounter, 75);
		aClipG.SetColorizeImages(true);
		aClipG.SetColor(aFlashingColor);
		aClipG.DrawImage(Sexy::IMAGE_SOD1ROW, 239 - BOARD_OFFSET, 265);
		aClipG.SetColorizeImages(false);
	}

	mChallenge->DrawBackdrop(g);

	if (mApp->mGameScene == GameScenes::SCENE_LEVEL_INTRO && StageHasGraveStones())
	{
		g->DrawImage(Sexy::IMAGE_NIGHT_GRAVE_GRAPHIC, 1092, 40);
	}






}







//0x416690
bool RenderItemSortFunc(RenderItem& theItem1, RenderItem& theItem2)
{
	if (theItem1.mZPos == theItem2.mZPos)
	{
		return theItem1.mGameObject < theItem2.mGameObject;
	}
	return theItem1.mZPos < theItem2.mZPos;
}
static inline void AddGameObjectRenderItem(RenderItem* theRenderList, int& theCurRenderItem, RenderObjectType theRenderObjectType, GameObject* theGameObject)
{
	TOD_ASSERT(theCurRenderItem < MAX_RENDER_ITEMS);
	RenderItem& aRenderItem = theRenderList[theCurRenderItem];
	aRenderItem.mRenderObjectType = theRenderObjectType;
	aRenderItem.mZPos = theGameObject->mRenderOrder;
	aRenderItem.mGameObject = theGameObject;
	theCurRenderItem++;
}
static inline void AddGameObjectRenderItemCursorPreview(RenderItem* theRenderList, int& theCurRenderItem, RenderObjectType theRenderObjectType, GameObject* theGameObject)
{
	TOD_ASSERT(theCurRenderItem < MAX_RENDER_ITEMS);
	RenderItem& aRenderItem = theRenderList[theCurRenderItem];
	aRenderItem.mRenderObjectType = theRenderObjectType;
	aRenderItem.mZPos = theGameObject->mRenderOrder;
	aRenderItem.mGameObject = theGameObject;
	aRenderItem.mCursorPreview = (CursorPreview*)theGameObject;

	theCurRenderItem++;
}
static inline void AddGameObjectRenderItemPlant(RenderItem* theRenderList, int& theCurRenderItem, RenderObjectType theRenderObjectType, GameObject* theGameObject)
{
	TOD_ASSERT(theCurRenderItem < MAX_RENDER_ITEMS);
	RenderItem& aRenderItem = theRenderList[theCurRenderItem];
	aRenderItem.mRenderObjectType = theRenderObjectType;
	aRenderItem.mZPos = theGameObject->mRenderOrder;
	aRenderItem.mGameObject = theGameObject;
	aRenderItem.mPlant = (Plant*)theGameObject;

	theCurRenderItem++;
}
static inline void AddGameObjectRenderItemZombie(RenderItem* theRenderList, int& theCurRenderItem, RenderObjectType theRenderObjectType, GameObject* theGameObject)
{
	TOD_ASSERT(theCurRenderItem < MAX_RENDER_ITEMS);
	RenderItem& aRenderItem = theRenderList[theCurRenderItem];
	aRenderItem.mRenderObjectType = theRenderObjectType;
	aRenderItem.mZPos = theGameObject->mRenderOrder;
	aRenderItem.mGameObject = theGameObject;
	aRenderItem.mZombie = (Zombie*)theGameObject;
	theCurRenderItem++;
}
static inline void AddGameObjectRenderItemProjectile(RenderItem* theRenderList, int& theCurRenderItem, RenderObjectType theRenderObjectType, GameObject* theGameObject)
{
	TOD_ASSERT(theCurRenderItem < MAX_RENDER_ITEMS);
	RenderItem& aRenderItem = theRenderList[theCurRenderItem];
	aRenderItem.mRenderObjectType = theRenderObjectType;
	aRenderItem.mZPos = theGameObject->mRenderOrder;
	aRenderItem.mGameObject = theGameObject;
	aRenderItem.mProjectile = (Projectile*)theGameObject;
	theCurRenderItem++;
}
static inline void AddGameObjectRenderItemCoin(RenderItem* theRenderList, int& theCurRenderItem, RenderObjectType theRenderObjectType, GameObject* theGameObject)  // 测试版在这里只有两个这样的小函数：一个的断言在 7699 行（DrawGameObjects 里游戏物件的五处），一个在 7711 行（界面项目的八处）。下面的 Coin 那一个与 AddUIRenderItem 排在这两行上；上面五个在测试版没有对应的行
{
	TOD_ASSERT(theCurRenderItem < MAX_RENDER_ITEMS);
	RenderItem& aRenderItem = theRenderList[theCurRenderItem];
	aRenderItem.mRenderObjectType = theRenderObjectType;
	aRenderItem.mZPos = theGameObject->mRenderOrder;
	aRenderItem.mGameObject = theGameObject;
	aRenderItem.mCoin = (Coin*)theGameObject;
	theCurRenderItem++;
}


static inline void AddUIRenderItem(RenderItem* theRenderList, int& theCurRenderItem, RenderObjectType theRenderObjectType, int thePosZ)
{
	TOD_ASSERT(theCurRenderItem < MAX_RENDER_ITEMS);
	RenderItem& aRenderItem = theRenderList[theCurRenderItem];
	aRenderItem.mRenderObjectType = theRenderObjectType;
	aRenderItem.mZPos = thePosZ;
	aRenderItem.mGameObject = NULL;
	theCurRenderItem++;
}

// 位置照测试版的行号表：AddBossRenderItem 在两个小函数之后（7722～7785 行、断言 7723 行）；上游写在 RenderItemSortFunc 之后、那些小函数之前
//0x4166C0
void Board::AddBossRenderItem(RenderItem* theRenderList, int& theCurRenderItem, Zombie* theBossZombie)
{
	TOD_ASSERT(theCurRenderItem < MAX_RENDER_ITEMS);
	int aBackLegRow = 1;
	int aFrontLegRow = 3;
	int aBackArmRow = 4;


	if (theBossZombie->IsDeadOrDying())
	{
		aBackArmRow = 1;
	}
	else if (theBossZombie->mZombiePhase == ZombiePhase::PHASE_BOSS_STOMPING)
	{
		Reanimation* aBossReanim = mApp->ReanimationTryToGet(theBossZombie->mBodyReanimID);

		if (aBossReanim->mAnimTime > 0.25f && aBossReanim->mAnimTime < 0.75f)
		{
			if (theBossZombie->mTargetRow == 1)
			{
				aBackLegRow = 2;
			}

			else if (theBossZombie->mTargetRow == 3)
			{
				aFrontLegRow = 4;
			}
		}
	}

	RenderItem* aItem = &theRenderList[theCurRenderItem];
	aItem->mRenderObjectType = RenderObjectType::RENDER_ITEM_BOSS_PART;
	aItem->mZPos = MakeRenderOrder(RenderLayer::RENDER_LAYER_PARTICLE, aBackLegRow, 2);  // [1051] 原版用 307000 这一层（原为 RENDER_LAYER_BOSS = 304000）
	aItem->mBossPart = BossPart::BOSS_PART_BACK_LEG;
	theCurRenderItem++;
	aItem = &theRenderList[theCurRenderItem];
	aItem->mRenderObjectType = RenderObjectType::RENDER_ITEM_BOSS_PART;

	aItem->mZPos = MakeRenderOrder(RenderLayer::RENDER_LAYER_PARTICLE, aFrontLegRow, 2);  // [1051]
	aItem->mBossPart = BossPart::BOSS_PART_FRONT_LEG;
	theCurRenderItem++;

	aItem = &theRenderList[theCurRenderItem];
	aItem->mRenderObjectType = RenderObjectType::RENDER_ITEM_BOSS_PART;
	aItem->mZPos = MakeRenderOrder(RenderLayer::RENDER_LAYER_PARTICLE, 4, 2);  // [1051] 原版是 347002
	aItem->mBossPart = BossPart::BOSS_PART_MAIN;
	theCurRenderItem++;
	aItem = &theRenderList[theCurRenderItem];
	aItem->mRenderObjectType = RenderObjectType::RENDER_ITEM_BOSS_PART;

	aItem->mZPos = MakeRenderOrder(RenderLayer::RENDER_LAYER_PARTICLE, aBackArmRow, 3);  // [1051]
	aItem->mBossPart = BossPart::BOSS_PART_BACK_ARM;
	theCurRenderItem++;

	Reanimation* aBallReanim = mApp->ReanimationTryToGet(theBossZombie->mBossFireBallReanimID);

	if (aBallReanim)
	{
		RenderItem* aItem = &theRenderList[theCurRenderItem];
		aItem->mRenderObjectType = RenderObjectType::RENDER_ITEM_BOSS_PART;
		aItem->mZPos = aBallReanim->mRenderOrder;
		aItem->mBossPart = BossPart::BOSS_PART_FIREBALL;
		theCurRenderItem++;
	}
}




























//0x416880
void Board::DrawGameObjects(Graphics* g)
{
	// [1051] 原为先 TodHesitationTrace 再宣告。原版 416893 xor edi,edi、41689A mov [esp+18h],edi（aRenderItemCount = 0）在 41689E call 44F400（TodHesitationTrace，空函数）之前
	RenderItem aRenderList[MAX_RENDER_ITEMS];
	int aRenderItemCount = 0;
	TodHesitationTrace("creating render list");

	for (Plant* aPlant = NULL; IteratePlants(aPlant); )
	{
		if (aPlant->mOnBungeeState == PlantOnBungeeState::NOT_ON_BUNGEE)
		{
			AddGameObjectRenderItemPlant(aRenderList, aRenderItemCount, RenderObjectType::RENDER_ITEM_PLANT, aPlant);

			if (mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_ZEN_GARDEN && aPlant->mPottedPlantIndex != -1)
			{
				RenderItem& aRenderItem = aRenderList[aRenderItemCount];
				aRenderItem.mRenderObjectType = RenderObjectType::RENDER_ITEM_PLANT_OVERLAY;
				aRenderItem.mZPos = MakeRenderOrder(RenderLayer::RENDER_LAYER_PARTICLE, 0, aPlant->mY);  // [1051] 原为 Board 自己的 mY
				aRenderItem.mPlant = aPlant;
				aRenderItemCount++;
			}

			if ((aPlant->mSeedType == SeedType::SEED_MAGNETSHROOM || aPlant->mSeedType == SeedType::SEED_GOLD_MAGNET) && aPlant->DrawMagnetItemsOnTop())
			{
				RenderItem& aRenderItem = aRenderList[aRenderItemCount];
				aRenderItem.mRenderObjectType = RenderObjectType::RENDER_ITEM_PLANT_MAGNET_ITEMS;
				aRenderItem.mZPos = MakeRenderOrder(RenderLayer::RENDER_LAYER_TOP, 0, -1);
				aRenderItem.mPlant = aPlant;
				aRenderItemCount++;
			}
		}
	}
	for (Coin* aCoin = NULL; IterateCoins(aCoin); )  // 上游的回圈体带大括号。测试版 41C750 的 7829 行是回圈里的这一句（41C860 cmp esi,800h），7832 行是下一个回圈（41C895）：前后的空行放得下大括号
		AddGameObjectRenderItemCoin(aRenderList, aRenderItemCount, RenderObjectType::RENDER_ITEM_COIN, aCoin);

	for (Zombie* aZombie = NULL; IterateZombies(aZombie); )
	{
		if (aZombie->mZombieType == ZombieType::ZOMBIE_BOSS)
		{
			AddBossRenderItem(aRenderList, aRenderItemCount, aZombie);
		}
		else
		{
			AddGameObjectRenderItemZombie(aRenderList, aRenderItemCount, RenderObjectType::RENDER_ITEM_ZOMBIE, aZombie);

			if (aZombie->HasShadow())
			{
				RenderItem& aRenderItem = aRenderList[aRenderItemCount];
				aRenderItem.mRenderObjectType = RenderObjectType::RENDER_ITEM_ZOMBIE_SHADOW;
				aRenderItem.mZPos = MakeRenderOrder(RenderLayer::RENDER_LAYER_GROUND, aZombie->mRow, 3);
				aRenderItem.mZombie = aZombie;
				aRenderItemCount++;
			}

			if (aZombie->mZombieType == ZombieType::ZOMBIE_BUNGEE)
			{
				RenderItem& aRenderItem = aRenderList[aRenderItemCount];
				aRenderItem.mRenderObjectType = RenderObjectType::RENDER_ITEM_ZOMBIE_BUNGEE_TARGET;
				aRenderItem.mZPos = MakeRenderOrder(RenderLayer::RENDER_LAYER_PROJECTILE, aZombie->mRow, 1);
				aRenderItem.mZombie = aZombie;
				aRenderItemCount++;
			}
		}
	}
	for (Projectile* aProjectile = NULL; IterateProjectiles(aProjectile); )
	{
		AddGameObjectRenderItemProjectile(aRenderList, aRenderItemCount, RenderObjectType::RENDER_ITEM_PROJECTILE, aProjectile);

		RenderItem& aRenderItem = aRenderList[aRenderItemCount];
		aRenderItem.mRenderObjectType = RenderObjectType::RENDER_ITEM_PROJECTILE_SHADOW;
		aRenderItem.mZPos = MakeRenderOrder(RenderLayer::RENDER_LAYER_GROUND, aProjectile->mRow, 3);
		aRenderItem.mProjectile = aProjectile;
		aRenderItemCount++;
	}
	for (LawnMower* aLawnMower = NULL; IterateLawnMowers(aLawnMower); )
	{
		RenderItem& aRenderItem = aRenderList[aRenderItemCount];
		aRenderItem.mRenderObjectType = RenderObjectType::RENDER_ITEM_MOWER;
		aRenderItem.mZPos = aLawnMower->mRenderOrder;
		aRenderItem.mMower = aLawnMower;
		aRenderItemCount++;
	}
	for (TodParticleSystem* aParticle = NULL; IterateParticles(aParticle); )
	{
		if (!aParticle->mIsAttachment)
		{
			RenderItem& aRenderItem = aRenderList[aRenderItemCount];
			aRenderItem.mRenderObjectType = RenderObjectType::RENDER_ITEM_PARTICLE;
			aRenderItem.mZPos = aParticle->mRenderOrder;
			aRenderItem.mParticleSytem = aParticle;
			aRenderItemCount++;
		}
	}
	for (Reanimation* aReanimation = NULL; IterateReanimations(aReanimation); )
	{
		if (!aReanimation->mIsAttachment)
		{
			RenderItem& aRenderItem = aRenderList[aRenderItemCount];
			aRenderItem.mRenderObjectType = RenderObjectType::RENDER_ITEM_REANIMATION;
			aRenderItem.mZPos = aReanimation->mRenderOrder;
			aRenderItem.mReanimation = aReanimation;
			aRenderItemCount++;
		}
	}
	for (GridItem* aGridItem = NULL; IterateGridItems(aGridItem); )
	{
		RenderItem& aRenderItem = aRenderList[aRenderItemCount];
		aRenderItem.mRenderObjectType = RenderObjectType::RENDER_ITEM_GRID_ITEM;
		aRenderItem.mZPos = aGridItem->mRenderOrder;
		aRenderItem.mGridItem = aGridItem;
		aRenderItemCount++;

		if (mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_ZEN_GARDEN && aGridItem->mGridItemType == GridItemType::GRIDITEM_STINKY)
		{
			RenderItem& aRenderItem = aRenderList[aRenderItemCount];
			aRenderItem.mRenderObjectType = RenderObjectType::RENDER_ITEM_GRID_ITEM_OVERLAY;
			aRenderItem.mZPos = MakeRenderOrder(RenderLayer::RENDER_LAYER_PARTICLE, 0, aGridItem->mPosY - 30.0f);
			aRenderItem.mGridItem = aGridItem;
			aRenderItemCount++;
		}
	}
	for (int i = 0; i < MAX_GRIDSIZEY; i++)
	{
		if (mIceTimer[i])
		{
			RenderItem& aRenderItem = aRenderList[aRenderItemCount];
			aRenderItem.mRenderObjectType = RenderObjectType::RENDER_ITEM_ICE;
			aRenderItem.mBoardGridY = i;
			aRenderItem.mZPos = GetIceZPos(i);
			aRenderItemCount++;
		}
	}
	{
		int aZPos;
		if (mTimeStopCounter > 0)
		{
			aZPos = MakeRenderOrder(RenderLayer::RENDER_LAYER_ABOVE_UI, 0, 0);
		}
		else if (mApp->mGameScene == GameScenes::SCENE_PLAYING || mApp->mGameScene == GameScenes::SCENE_ZOMBIES_WON)
		{
			aZPos = MakeRenderOrder(RenderLayer::RENDER_LAYER_UI_BOTTOM, 0, 1);
		}
		else if (mCutScene->IsAfterSeedChooser() || mCutScene->IsInShovelTutorial() || mHelpIndex == AdviceType::ADVICE_CLICK_TO_CONTINUE)
		{
			aZPos = MakeRenderOrder(RenderLayer::RENDER_LAYER_UI_BOTTOM, 0, 1);
		}
		else
		{
			aZPos = MakeRenderOrder(RenderLayer::RENDER_LAYER_ABOVE_UI, 0, 0);
		}

		AddUIRenderItem(aRenderList, aRenderItemCount, RenderObjectType::RENDER_ITEM_BACKDROP, MakeRenderOrder(RenderLayer::RENDER_LAYER_UI_BOTTOM, 0, 0));
		AddUIRenderItem(aRenderList, aRenderItemCount, RenderObjectType::RENDER_ITEM_BOTTOM_UI, aZPos);
		AddUIRenderItem(aRenderList, aRenderItemCount, RenderObjectType::RENDER_ITEM_COIN_BANK, MakeRenderOrder(RenderLayer::RENDER_LAYER_COIN_BANK, 0, 0));
		AddUIRenderItem(aRenderList, aRenderItemCount, RenderObjectType::RENDER_ITEM_TOP_UI, MakeRenderOrder(RenderLayer::RENDER_LAYER_UI_TOP, 0, 0));
		AddUIRenderItem(aRenderList, aRenderItemCount, RenderObjectType::RENDER_ITEM_SCREEN_FADE, MakeRenderOrder(RenderLayer::RENDER_LAYER_SCREEN_FADE, 0, 0));
	}
	if (mApp->mGameScene == GameScenes::SCENE_ZOMBIES_WON)
	{
		// [1051] 原为 if (StageHasRoof())。原版 416E61 cmp ecx,4 / je / cmp ecx,5 / mov esi,50CFAh（非屋顶）/ jne / mov esi,497CCh（屋顶）。
		//        测试版同形，行号是条件 7973、屋顶 7975、非屋顶 7980：屋顶那一支在前。直接比较 mBackground 的两个值、屋顶在前，编译结果也相同
		int aZPos;
		if (!StageHasRoof())
		{
			aZPos = MakeRenderOrder(RenderLayer::RENDER_LAYER_GRAVE_STONE, 3, 2);
		}
		else
		{
			aZPos = MakeRenderOrder(RenderLayer::RENDER_LAYER_GRAVE_STONE, 0, 4);
		}
		AddUIRenderItem(aRenderList, aRenderItemCount, RenderObjectType::RENDER_ITEM_DOOR_MASK, aZPos);
	}
	if (StageHasFog())
	{
		AddUIRenderItem(aRenderList, aRenderItemCount, RenderObjectType::RENDER_ITEM_FOG, MakeRenderOrder(RenderLayer::RENDER_LAYER_FOG, 0, 0));
	}
	if (mApp->IsStormyNightLevel() || mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_RAINING_SEEDS)
	{
		AddUIRenderItem(aRenderList, aRenderItemCount, RenderObjectType::RENDER_ITEM_STORM, MakeRenderOrder(RenderLayer::RENDER_LAYER_FOG, 0, 3));
	}
	AddGameObjectRenderItemCursorPreview(aRenderList, aRenderItemCount, RenderObjectType::RENDER_ITEM_CURSOR_PREVIEW, mCursorPreview);

	TodHesitationTrace("start sort");
	std::sort(aRenderList, aRenderList + aRenderItemCount, RenderItemSortFunc);

	TodHesitationTrace("end sort, start draw");
	for (int i = 0; i < aRenderItemCount; i++)
	{
		RenderItem& aRenderItem = aRenderList[i];
		// 上游的每一支都包一层大括号，割草机、蹦极目标、两个格子物件、粒子、动画那几支先存区域变数。测试版 41C750：EndDraw（8014）→
		//        下一支的 BeginDraw（8019）只有 }、break;、空行、case 的位置；8034 case、8035 割草机的 Draw（case 的下一行就是呼叫）。只有 BOSS_PART 有自己的宣告
		switch (aRenderItem.mRenderObjectType)
		{
		case RenderObjectType::RENDER_ITEM_PLANT:
			// [1051] 以下各支原为先存 Plant* aPlant = aRenderItem.mPlant 等区域变量。原版 416FB3 mov eax,[ebx] 读出，
			//        Draw 之后 416FDB 再 mov eax,[ebx] 重读（EndDraw 那一句）：每句经由 aRenderItem 读
			if (aRenderItem.mPlant->BeginDraw(g))
			{
				aRenderItem.mPlant->Draw(g);
				aRenderItem.mPlant->EndDraw(g);
			}
			break;

		case RenderObjectType::RENDER_ITEM_PLANT_OVERLAY:
			if (aRenderItem.mPlant->BeginDraw(g))
			{
				mApp->mZenGarden->DrawPlantOverlay(g, aRenderItem.mPlant);
				aRenderItem.mPlant->EndDraw(g);
			}
			break;

		case RenderObjectType::RENDER_ITEM_PLANT_MAGNET_ITEMS:
			if (aRenderItem.mPlant->BeginDraw(g))
			{
				aRenderItem.mPlant->DrawMagnetItems(g);
				aRenderItem.mPlant->EndDraw(g);
			}
			break;

		case RenderObjectType::RENDER_ITEM_MOWER:
			aRenderItem.mMower->Draw(g);
			break;

		case RenderObjectType::RENDER_ITEM_ZOMBIE:
			if (aRenderItem.mZombie->BeginDraw(g))
			{
				aRenderItem.mZombie->Draw(g);
				aRenderItem.mZombie->EndDraw(g);
			}
			break;

		case RenderObjectType::RENDER_ITEM_ZOMBIE_SHADOW:
			if (aRenderItem.mZombie->BeginDraw(g))
			{
				aRenderItem.mZombie->DrawShadow(g);
				aRenderItem.mZombie->EndDraw(g);
			}
			break;

		case RenderObjectType::RENDER_ITEM_ZOMBIE_BUNGEE_TARGET:
			aRenderItem.mZombie->DrawBungeeTarget(g);
			break;

		case RenderObjectType::RENDER_ITEM_BOSS_PART:
		{
			Zombie* aBossZombie = GetBossZombie();
			if (aBossZombie && aBossZombie->BeginDraw(g))
			{
				aBossZombie->DrawBossPart(g, aRenderItem.mBossPart);
				aBossZombie->EndDraw(g);
			}
			break;
		}

		case RenderObjectType::RENDER_ITEM_COIN:
			if (aRenderItem.mCoin->BeginDraw(g))
			{
				aRenderItem.mCoin->Draw(g);
				aRenderItem.mCoin->EndDraw(g);
			}
			break;

		case RenderObjectType::RENDER_ITEM_PROJECTILE:
			if (aRenderItem.mProjectile->BeginDraw(g))
			{
				aRenderItem.mProjectile->Draw(g);
				aRenderItem.mProjectile->EndDraw(g);
			}
			break;

		case RenderObjectType::RENDER_ITEM_PROJECTILE_SHADOW:
			if (aRenderItem.mProjectile->BeginDraw(g))
			{
				aRenderItem.mProjectile->DrawShadow(g);
				aRenderItem.mProjectile->EndDraw(g);
			}
			break;

		case RenderObjectType::RENDER_ITEM_CURSOR_PREVIEW:
			if (aRenderItem.mCursorPreview->BeginDraw(g))
			{
				aRenderItem.mCursorPreview->Draw(g);
				aRenderItem.mCursorPreview->EndDraw(g);
			}
			break;

		case RenderObjectType::RENDER_ITEM_GRID_ITEM:
			aRenderItem.mGridItem->DrawGridItem(g);
			break;

		case RenderObjectType::RENDER_ITEM_GRID_ITEM_OVERLAY:
			aRenderItem.mGridItem->DrawGridItemOverlay(g);
			break;

		case RenderObjectType::RENDER_ITEM_ICE:
			DrawIce(g, aRenderItem.mBoardGridY);
			break;

		case RenderObjectType::RENDER_ITEM_PARTICLE:
			aRenderItem.mParticleSytem->Draw(g);
			break;

		case RenderObjectType::RENDER_ITEM_REANIMATION:
			aRenderItem.mReanimation->Draw(g);
			break;

		case RenderObjectType::RENDER_ITEM_COIN_BANK:
			DrawUICoinBank(g);
			break;

		case RenderObjectType::RENDER_ITEM_BACKDROP:
			DrawBackdrop(g);
			break;

		case RenderObjectType::RENDER_ITEM_DOOR_MASK:
			DrawHouseDoorTop(g);
			break;

		case RenderObjectType::RENDER_ITEM_BOTTOM_UI:
			DrawUIBottom(g);
			break;
		
		case RenderObjectType::RENDER_ITEM_TOP_UI:
			DrawUITop(g);
			break;
			
		case RenderObjectType::RENDER_ITEM_FOG:
			DrawFog(g);
			break;

		case RenderObjectType::RENDER_ITEM_STORM:
			mChallenge->DrawWeather(g);
			break;
		
		case RenderObjectType::RENDER_ITEM_SCREEN_FADE:
			DrawFadeOut(g);
			break;

		default:
			TOD_ASSERT();
			break;
		}
	}

	TodHesitationTrace("end draw");
}
bool Board::HasProgressMeter()  //0x4173C0
{
	if (mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_BEGHOULED || 
		mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_BEGHOULED_TWIST || 
		mApp->IsFinalBossLevel() || 
		mApp->IsSlotMachineLevel() || 
		mApp->IsSquirrelLevel() ||
		mApp->IsIZombieLevel())
	{
		return true;
	}

	if (mProgressMeterWidth == 0)
	{
		return false;
	}

	if (mApp->IsContinuousChallenge())
	{
		return false;
	}

	if (mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_ZEN_GARDEN ||
		mApp->mGameMode == GameMode::GAMEMODE_TREE_OF_WISDOM ||
		mApp->IsScaryPotterLevel())
	{
		return false;
	}

	return true;
}

bool Board::ProgressMeterHasFlags()  //0x417450
{
	if (mApp->IsFirstTimeAdventureMode() && mLevel == 1)
	{
		return false;
	}

	if (mApp->IsWhackAZombieLevel() ||
		mApp->IsFinalBossLevel() ||
		mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_BEGHOULED ||
		mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_BEGHOULED_TWIST ||
		mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_ZOMBIQUARIUM ||  // [1051]
		mApp->IsSlotMachineLevel() ||
		mApp->IsSquirrelLevel() ||
		mApp->IsIZombieLevel())
	{
		return false;
	}

	return true;
}

void Board::DrawProgressMeter(Graphics* g)  //0x417500  // 名字照测试版 PDB：aDstRect→aDestRect、aFlagWave→i
{
	if (!HasProgressMeter())
		return;



	// ====================================================================================================
	// �� ���ƽ��������Ȳ��ֵ���ͼ
	// ====================================================================================================
	g->DrawImageCel(Sexy::IMAGE_FLAGMETER, 600, 575, 0);

	int aCelWidth = Sexy::IMAGE_FLAGMETER->GetCelWidth();
	int aCelHeight = Sexy::IMAGE_FLAGMETER->GetCelHeight();

	int aClipWidth = TodAnimateCurve(0, PROGRESS_METER_COUNTER, mProgressMeterWidth, 0, 143, TodCurves::CURVE_LINEAR);

	Rect aSrcRect(aCelWidth - aClipWidth - 7, aCelHeight, aClipWidth, aCelHeight);
	Rect aDestRect(aCelWidth - aClipWidth + 593, 575, aClipWidth, aCelHeight);
	g->DrawImage(Sexy::IMAGE_FLAGMETER, aDestRect, aSrcRect);
	
	if (mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_BEGHOULED || mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_BEGHOULED_TWIST)  // 说明见档尾（Board::DrawProgressMeter）
	{
		SexyString aMatchStr = StrFormat(_S("%d/%d %s"), mChallenge->mChallengeScore, 75, TodStringTranslate(_S("[MATCHES]")).c_str());  // [1051] 格式原为 "%d / %d %s"
		TodDrawString(g, aMatchStr, aCelWidth / 2 + 600, 589, Sexy::FONT_DWARVENTODCRAFT12, Color(224, 187, 98), DrawStringJustification::DS_ALIGN_CENTER);
	}
	else if (mApp->IsSquirrelLevel())
	{
		SexyString aMatchStr = StrFormat(_S("%d/%d %s"), mChallenge->mChallengeScore, 7, TodStringTranslate(_S("[SQUIRRELS]")).c_str());  // [1051] 格式原为 "%d / %d %s"
		TodDrawString(g, aMatchStr, aCelWidth / 2 + 600, 589, Sexy::FONT_DWARVENTODCRAFT12, Color(224, 187, 98), DrawStringJustification::DS_ALIGN_CENTER);
	}
	else if (mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_SLOT_MACHINE)
	{
		int aSunMoney = ClampInt(mSunMoney, 0, 2000);
		SexyString aMatchStr = StrFormat(_S("%d/%d %s"), aSunMoney, 2000, TodStringTranslate(_S("[SUN]")).c_str());  // [1051] 原为 "%d / %d %s"、[PROGRESS_METER_SUN_SLOT_MACHINE]
		TodDrawString(g, aMatchStr, aCelWidth / 2 + 600, 589, Sexy::FONT_DWARVENTODCRAFT12, Color(224, 187, 98), DrawStringJustification::DS_ALIGN_CENTER);
	}
	else if (mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_ZOMBIQUARIUM)
	{
		int aSunMoney = ClampInt(mSunMoney, 0, 1000);
		SexyString aMatchStr = StrFormat(_S("%d/%d %s"), aSunMoney, 1000, TodStringTranslate(_S("[SUN]")).c_str());  // [1051] 格式原为 "%d / %d %s"
		TodDrawString(g, aMatchStr, aCelWidth / 2 + 600, 589, Sexy::FONT_DWARVENTODCRAFT12, Color(224, 187, 98), DrawStringJustification::DS_ALIGN_CENTER);
	}
	else if (mApp->IsIZombieLevel())
	{
		SexyString aMatchStr = StrFormat(_S("%d/%d %s"), mChallenge->mChallengeScore, 5, TodStringTranslate(_S("[BRAINS]")).c_str());  // [1051] 原为 "%d / %d %s"、[PROGRESS_METER_BRAINS]
		TodDrawString(g, aMatchStr, aCelWidth / 2 + 600, 589, Sexy::FONT_DWARVENTODCRAFT12, Color(224, 187, 98), DrawStringJustification::DS_ALIGN_CENTER);
	}
	else if (ProgressMeterHasFlags())
	{
		int aNumWavesPerFlag = GetNumWavesPerFlag();
		for (int i = 1; i <= mNumWaves / aNumWavesPerFlag; i++)  // 说明见档尾（Board::DrawProgressMeter #2）
		{
			// ȡ����������ʱ�ĸ߶�ƫ��
			int aHeight = 0;
			int aTotalWavesAtFlag = i * aNumWavesPerFlag;

			if (aTotalWavesAtFlag < mCurrentWave)
			{
				aHeight = 14;
			}
			else if (aTotalWavesAtFlag == mCurrentWave)
			{
				aHeight = TodAnimateCurve(100, 0, mFlagRaiseCounter, 0, 14, TodCurves::CURVE_LINEAR);
			}


			// �������ĵĺ�����
			int aPosX = TodAnimateCurve(0, mNumWaves, aTotalWavesAtFlag, 590 + aCelWidth, 606, TodCurves::CURVE_LINEAR);

			// �������
			g->DrawImageCel(Sexy::IMAGE_FLAGMETERPARTS, aPosX, 571, 1, 0);
			g->DrawImageCel(Sexy::IMAGE_FLAGMETERPARTS, aPosX, 572 - aHeight, 2, 0);  // ��������
		}
	}

	g->DrawImage(Sexy::IMAGE_FLAGMETERLEVELPROGRESS, 638, 589);  // 说明见档尾（Board::DrawProgressMeter #3）
	// �ж��Ƿ���Ҫ���ƽ�������ǰλ�ô���С��ʬͷ������Ҫ��ֱ�ӷ���
	if (mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_BEGHOULED || 
		mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_BEGHOULED_TWIST ||
		mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_ZOMBIQUARIUM || 
		mApp->IsSquirrelLevel() || 
		mApp->IsSlotMachineLevel() ||
		mApp->IsIZombieLevel() || 
		mApp->IsFinalBossLevel())
		return;
	int aHeadProgress = TodAnimateCurve(0, 150, mProgressMeterWidth, 0, 135, CURVE_LINEAR);  // ���ƽ�ʬͷ
	g->DrawImageCel(Sexy::IMAGE_FLAGMETERPARTS, aCelWidth - aHeadProgress + 580, 572, 0, 0);

}

void Board::DrawHouseDoorBottom(Graphics* g)  //0x417C80
{
	if (mBackground == BackgroundType::BACKGROUND_1_DAY)  // [1051] 原为 switch；原版的 Board::DrawHouseDoorBottom（417C80）里没有跳转表，是照源码顺序逐个比较的 if 链
	{
		g->DrawImage(Sexy::IMAGE_BACKGROUND1_GAMEOVER_INTERIOR_OVERLAY, -126, 225);
	}
	else if (mBackground == BackgroundType::BACKGROUND_2_NIGHT)
	{
		g->DrawImage(Sexy::IMAGE_BACKGROUND2_GAMEOVER_INTERIOR_OVERLAY, -125, 196);
	}
	else if (mBackground == BackgroundType::BACKGROUND_3_POOL)
	{
		g->DrawImage(Sexy::IMAGE_BACKGROUND3_GAMEOVER_INTERIOR_OVERLAY, -171, 241);
	}
	else if (mBackground == BackgroundType::BACKGROUND_4_FOG)
	{
		g->DrawImage(Sexy::IMAGE_BACKGROUND4_GAMEOVER_INTERIOR_OVERLAY, -172, 246);
	}
}

void Board::DrawHouseDoorTop(Graphics* g)  //0x417CF0
{
	if (mBackground == BackgroundType::BACKGROUND_1_DAY)  // [1051] 原为 switch；原版的 Board::DrawHouseDoorTop（417CF0）里没有跳转表，是照源码顺序逐个比较的 if 链
	{
		g->DrawImage(Sexy::IMAGE_BACKGROUND1_GAMEOVER_MASK, -130, 202);
	}
	else if (mBackground == BackgroundType::BACKGROUND_2_NIGHT)
	{
		g->DrawImage(Sexy::IMAGE_BACKGROUND2_GAMEOVER_MASK, -128, 207);
	}
	else if (mBackground == BackgroundType::BACKGROUND_3_POOL)
	{
		g->DrawImage(Sexy::IMAGE_BACKGROUND3_GAMEOVER_MASK, -172, 234);
	}
	else if (mBackground == BackgroundType::BACKGROUND_4_FOG)
	{
		g->DrawImage(Sexy::IMAGE_BACKGROUND4_GAMEOVER_MASK, -173, 133);
	}
	else if (mBackground == BackgroundType::BACKGROUND_5_ROOF)
	{
		g->DrawImage(Sexy::IMAGE_BACKGROUND5_GAMEOVER_MASK, -220, 81);
	}
	else if (mBackground == BackgroundType::BACKGROUND_6_BOSS)
	{
		g->DrawImage(Sexy::IMAGE_BACKGROUND6_GAMEOVER_MASK, -220, 81);
	}
}

void Board::DrawLevel(Graphics* g)  //0x417DA0  // 名字照测试版 PDB：aStreakStr→aStr
{
	SexyString aLevelStr;  // 说明见档尾（Board::DrawLevel）

	if (mApp->IsAdventureMode())
	{
		aLevelStr = TodStringTranslate(_S("[LEVEL]")) + _S(" ") + mApp->GetStageString(mLevel);  // [1051] 中间原为空字串；原版是一个空格
	}
	else if (mApp->IsSurvivalMode() || mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_LAST_STAND)  // 说明见档尾（Board::DrawLevel #2）
	{
		const ChallengeDefinition& aDef = mApp->GetCurrentChallengeDef();  // 加 const：GetCurrentChallengeDef 传回 const&（测试版）

		int aFlags = GetSurvivalFlagsCompleted();

		if (aFlags > 0)
		{
			SexyString aFlagStr = mApp->Pluralize(aFlags, _S("[ONE_FLAG]"), _S("[COUNT_FLAGS]"));
			SexyString aCompletedStr = TodReplaceString(_S("[FLAGS_COMPLETED]"), _S("{FLAGS}"), aFlagStr);
			aLevelStr = StrFormat(_S("%s - %s"), TodStringTranslate(aDef.mChallengeName).c_str(), aCompletedStr.c_str());
		}
		else
		{
			aLevelStr = aDef.mChallengeName;
		}
	}

	else if (mApp->IsEndlessScaryPotter(mApp->mGameMode) || mApp->IsEndlessIZombie(mApp->mGameMode))
	{
		const ChallengeDefinition& aDef = mApp->GetCurrentChallengeDef();  // 加 const：GetCurrentChallengeDef 传回 const&（测试版）
		int aStreak = mChallenge->mSurvivalStage;


		if (mNextSurvivalStageCounter > 0)
		{
			aStreak++;
		}

		if (aStreak > 0)
		{
			SexyString aStr = TodReplaceNumberString(_S("[ENDLESS_STREAK]"), _S("{STREAK}"), aStreak);
			aLevelStr = StrFormat(_S("%s - %s"), TodStringTranslate(aDef.mChallengeName).c_str(), aStr.c_str());
		}
		else
		{
			aLevelStr = aDef.mChallengeName;
		}
	}
	else
	{
		const ChallengeDefinition& aDef = mApp->GetCurrentChallengeDef();  // 加 const：GetCurrentChallengeDef 传回 const&（测试版）
		aLevelStr = aDef.mChallengeName;
	}

	// ====================================================================================================
	int aPosX = 780;  // �� ��ʽ��ʼ���ƹؿ������ַ��� ====================================================================================================
	int aPosY = 595;
	if (HasProgressMeter())
	{
		aPosX = 593;
	}

	if (mChallenge->mChallengeState == ChallengeState::STATECHALLENGE_ZEN_FADING)
	{
		aPosY += TodAnimateCurve(50, 0, mChallenge->mChallengeStateCounter, 0, 50, TodCurves::CURVE_EASE_IN_OUT);
	}

	TodDrawString(g, aLevelStr, aPosX, aPosY, Sexy::FONT_HOUSEOFTERROR16, Color(224, 187, 98), DrawStringJustification::DS_ALIGN_RIGHT);
}

void Board::DrawZenWheelBarrowButton(Graphics* g, int theOffsetY)  //0x4182D0
{
	Rect aButtonRect = GetZenButtonRect(GameObjectType::OBJECT_TYPE_WHEELBARROW);
	PottedPlant* aPlant = mApp->mZenGarden->GetPottedPlantInWheelbarrow();
	if (aPlant && mCursorObject->mCursorType != CursorType::CURSOR_TYPE_PLANT_FROM_WHEEL_BARROW)
	{
		if (mChallenge->mChallengeState == ChallengeState::STATECHALLENGE_ZEN_FADING)
		{
			g->DrawImage(Sexy::IMAGE_ZEN_WHEELBARROW, aButtonRect.mX - 7, aButtonRect.mY + theOffsetY - 3);
		}
		else
		{
			g->DrawImage(Sexy::IMAGE_ZEN_WHEELBARROW, aButtonRect.mX - 7, aButtonRect.mY + theOffsetY + 4);
		}

		if (aPlant->mPlantAge == PottedPlantAge::PLANTAGE_SMALL)
		{
			mApp->mZenGarden->DrawPottedPlant(g, aButtonRect.mX + 23, aButtonRect.mY + theOffsetY - 8, aPlant, 0.6f, true);
		}
		else if (aPlant->mPlantAge == PottedPlantAge::PLANTAGE_MEDIUM)
		{
			mApp->mZenGarden->DrawPottedPlant(g, aButtonRect.mX + 28, aButtonRect.mY + theOffsetY + 2, aPlant, 0.5f, true);
		}
		else
		{
			mApp->mZenGarden->DrawPottedPlant(g, aButtonRect.mX + 34, aButtonRect.mY + theOffsetY + 12, aPlant, 0.4f, true);
		}
	}
	else
	{
		g->DrawImage(Sexy::IMAGE_ZEN_WHEELBARROW, aButtonRect.mX - 7, aButtonRect.mY + theOffsetY - 3);
	}
}






//0x418500
void Board::DrawZenButtons(Graphics* g)  // 名字照测试版 PDB：aChargeString→aChargesString
{
	int aOffsetY = 0;
	if (mChallenge->mChallengeState == ChallengeState::STATECHALLENGE_ZEN_FADING)
	{
		aOffsetY = TodAnimateCurve(50, 0, mChallenge->mChallengeStateCounter, 0, -72, TodCurves::CURVE_EASE_IN_OUT);
	}

	for (GameObjectType aTool = GameObjectType::OBJECT_TYPE_WATERING_CAN; aTool <= GameObjectType::OBJECT_TYPE_NEXT_GARDEN; aTool = (GameObjectType)(aTool + 1))
	{
		if (!CanUseGameObject(aTool))
			continue;

		// 原为 if (下一个花园) { 画下一个花园 } else { 画底板……整条 if 链 }。测试版 4124F0 是：先取矩形，
		//        if (aTool != NEXT_GARDEN) { 画底板；拿在手上的工具 continue }，之后才是 if 链，下一个花园是链里的一支
		//        （测试版 8579～8581 行，排在手推车之后、树肥之前）。1051 的肥料、杀虫剂两支把字符串的析构内联
		//        （418773～418793、418872～418892），与这个结构相符。逻辑不变
		Rect aButtonRect = GetZenButtonRect(aTool);
		if (aTool != GameObjectType::OBJECT_TYPE_NEXT_GARDEN)
		{
			g->DrawImage(Sexy::IMAGE_SHOVELBANK, aButtonRect.mX, aButtonRect.mY + aOffsetY);
			if ((int)mCursorObject->mCursorType == (int)CursorType::CURSOR_TYPE_WATERING_CAN + (int)aTool - 6)
			{
				continue;  // ����������ڱ��ֳ֣�����������
			}
		}

		if (aTool == GameObjectType::OBJECT_TYPE_WATERING_CAN)
		{
			if (mApp->mPlayerInfo->mPurchases[(int)StoreItem::STORE_ITEM_GOLD_WATERINGCAN])
			{
				g->DrawImage(Sexy::IMAGE_WATERINGCANGOLD, aButtonRect.mX - 2, aButtonRect.mY + aOffsetY - 6);
			}
			else
			{
				g->DrawImage(Sexy::IMAGE_WATERINGCAN, aButtonRect.mX - 2, aButtonRect.mY + aOffsetY - 6);
			}
		}
		else if (aTool == GameObjectType::OBJECT_TYPE_FERTILIZER)
		{
			int aCharges = mApp->mPlayerInfo->mPurchases[(int)StoreItem::STORE_ITEM_FERTILIZER] - PURCHASE_COUNT_OFFSET;
			if (aCharges == 0)
			{
				g->SetColorizeImages(true);
				g->SetColor(Color(96, 96, 96));
			}
			else if (mTutorialState == TutorialState::TUTORIAL_ZEN_GARDEN_FERTILIZE_PLANTS)
			{
				// [1051] 原为先 SetColorizeImages(true) 再 SetColor(GetFlashingColor(…))。原版 4186C5 call GetFlashingColor 之后才 4186D1 call 586D10（同 DrawTopRightUI）。结果相同
				Color aFlashingColor = GetFlashingColor(mMainCounter, 75);
				g->SetColorizeImages(true);
				g->SetColor(aFlashingColor);
			}
			g->DrawImage(Sexy::IMAGE_FERTILIZER, aButtonRect.mX - 6, aButtonRect.mY + aOffsetY - 7);
			g->SetColorizeImages(false);

			SexyString aChargesString = StrFormat(_S("x%d"), aCharges);
			TodDrawString(g, aChargesString, aButtonRect.mX + 64, aButtonRect.mY + aOffsetY + 65, Sexy::FONT_HOUSEOFTERROR16, Color::White, DS_ALIGN_RIGHT);
		}
		else if (aTool == GameObjectType::OBJECT_TYPE_BUG_SPRAY)
		{
			int aCharges = mApp->mPlayerInfo->mPurchases[(int)StoreItem::STORE_ITEM_BUG_SPRAY] - PURCHASE_COUNT_OFFSET;
			if (aCharges == 0)
			{
				g->SetColorizeImages(true);
				g->SetColor(Color(128, 128, 128));
			}
			g->DrawImage(Sexy::IMAGE_BUG_SPRAY, aButtonRect.mX, aButtonRect.mY + aOffsetY - 1);  // [1051] 原为 IMAGE_REANIM_ZENGARDEN_BUGSPRAY_BOTTLE
			g->SetColorizeImages(false);

			SexyString aChargesString = StrFormat(_S("x%d"), aCharges);
			TodDrawString(g, aChargesString, aButtonRect.mX + 64, aButtonRect.mY + aOffsetY + 65, Sexy::FONT_HOUSEOFTERROR16, Color::White, DS_ALIGN_RIGHT);
		}
		else if (aTool == GameObjectType::OBJECT_TYPE_PHONOGRAPH)
		{
			g->DrawImage(Sexy::IMAGE_PHONOGRAPH, aButtonRect.mX + 2, aButtonRect.mY + aOffsetY + 2);
		}
		else if (aTool == GameObjectType::OBJECT_TYPE_CHOCOLATE)
		{
			int aCharges = mApp->mPlayerInfo->mPurchases[(int)StoreItem::STORE_ITEM_CHOCOLATE] - PURCHASE_COUNT_OFFSET;
			if (aCharges == 0)
			{
				g->SetColorizeImages(true);
				g->SetColor(Color(128, 128, 128));
			}
			g->DrawImage(Sexy::IMAGE_CHOCOLATE, aButtonRect.mX + 6, aButtonRect.mY + aOffsetY + 4);
			g->SetColorizeImages(false);

			SexyString aChargesString = StrFormat(_S("x%d"), aCharges);
			TodDrawString(g, aChargesString, aButtonRect.mX + 64, aButtonRect.mY + aOffsetY + 65, Sexy::FONT_HOUSEOFTERROR16, Color::White, DS_ALIGN_RIGHT);
		}
		else if (aTool == GameObjectType::OBJECT_TYPE_GLOVE)
		{
			if (mCursorObject->mCursorType != CursorType::CURSOR_TYPE_PLANT_FROM_GLOVE && 
				mCursorObject->mCursorType != CursorType::CURSOR_TYPE_PLANT_FROM_WHEEL_BARROW)
			{
				g->DrawImage(Sexy::IMAGE_ZEN_GARDENGLOVE, aButtonRect.mX - 6, aButtonRect.mY + aOffsetY - 4);
			}
		}
		else if (aTool == GameObjectType::OBJECT_TYPE_MONEY_SIGN)
		{
			g->DrawImage(Sexy::IMAGE_ZEN_MONEYSIGN, aButtonRect.mX - 5, aButtonRect.mY + aOffsetY - 4);
		}
		else if (aTool == GameObjectType::OBJECT_TYPE_WHEELBARROW)
		{
			DrawZenWheelBarrowButton(g, aOffsetY);
		}
		else if (aTool == GameObjectType::OBJECT_TYPE_NEXT_GARDEN)
		{
			if (!mMenuButton->mBtnNoDraw)
			{
				g->DrawImage(Sexy::IMAGE_ZEN_NEXTGARDEN, aButtonRect.mX + 2, aButtonRect.mY + aOffsetY);
			}
		}
		else if (aTool == GameObjectType::OBJECT_TYPE_TREE_FOOD)
		{
			int aCharges = mApp->mPlayerInfo->mPurchases[(int)StoreItem::STORE_ITEM_TREE_FOOD] - PURCHASE_COUNT_OFFSET;
			if (aCharges <= 0)
			{
				g->SetColorizeImages(true);
				g->SetColor(Color(96, 96, 96));  // [1051] 原为 Color(128, 128, 128)
				aCharges = 0;
			}
			if (!mChallenge->TreeOfWisdomCanFeed())
			{
				g->SetColorizeImages(true);
				g->SetColor(Color(96, 96, 96));  // [1051] 原为 Color(128, 128, 128)
			}
			g->DrawImage(Sexy::IMAGE_TREEFOOD, aButtonRect.mX - 6, aButtonRect.mY + aOffsetY - 7);  // [1051] 原为 IMAGE_CHOCOLATE（智慧树肥料按钮）
			g->SetColorizeImages(false);

			SexyString aChargesString = StrFormat(_S("x%d"), aCharges);
			TodDrawString(g, aChargesString, aButtonRect.mX + 64, aButtonRect.mY + aOffsetY + 65, Sexy::FONT_HOUSEOFTERROR16, Color::White, DS_ALIGN_RIGHT);
		}
	}
}










//0x418B70
void Board::DrawShovel(Graphics* g)  // 名字照测试版 PDB：aShovelRect→aShovelButtonRect
{
	if (mApp->mGameMode != GameMode::GAMEMODE_CHALLENGE_ZEN_GARDEN && mApp->mGameMode != GameMode::GAMEMODE_TREE_OF_WISDOM)
	{
		if (mShowShovel)
		{
			Rect aShovelButtonRect = GetShovelButtonRect();
			g->DrawImage(Sexy::IMAGE_SHOVELBANK, aShovelButtonRect.mX, aShovelButtonRect.mY);

			if (mCursorObject->mCursorType != CursorType::CURSOR_TYPE_SHOVEL)
			{
				if (mChallenge->mChallengeState == (ChallengeState)15)
				{
					// [1051] 原为先 SetColorizeImages(true) 再 SetColor(GetFlashingColor(…))。原版 418BF2 call GetFlashingColor 之后才 418C02 call 586D10（同 DrawTopRightUI）。结果相同
					Color aFlashingColor = GetFlashingColor(mMainCounter, 75);
					g->SetColorizeImages(true);
					g->SetColor(aFlashingColor);
				}
				g->DrawImage(Sexy::IMAGE_SHOVEL, aShovelButtonRect.mX - 7, aShovelButtonRect.mY - 3);
				g->SetColorizeImages(false);
			}
		}
	}

	if (mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_ZEN_GARDEN || mApp->mGameMode == GameMode::GAMEMODE_TREE_OF_WISDOM)
	{
		DrawZenButtons(g);
	}
}



//0x418C70
void Board::DrawDebugText(Graphics* g)
{
	SexyString aText;

	switch (mDebugTextMode)
	{
	case DebugTextMode::DEBUG_TEXT_NONE:
		return;  // [1051] 原为 break;。原版 418CB0 跳转表含 0（cmp eax,4），418CBD～418CC6 这一支自己解构字串、jmp 到函数出口，不画字

	case DebugTextMode::DEBUG_TEXT_ZOMBIE_SPAWN:
	{
		int aTime = mZombieCountDownStart - mZombieCountDown;
		// [1051] 原为 (float)aTime。原版 418CCB 起始值直接读进 ebp、在 ebp 里减（不另 mov）：推测分数用同一个减式（结果相同）
		float aCountDownFraction = (float)(mZombieCountDownStart - mZombieCountDown) / (float)mZombieCountDownStart;

		aText += StrFormat(_S("ZOMBIE SPAWNING DEBUG\n"));
		aText += StrFormat(_S("CurrentWave: %d of %d\n"), mCurrentWave, mNumWaves);
		aText += StrFormat(_S("TimeSinseLastSpawn: %d %s\n"), aTime, aTime > 400 ? _S("") : _S("(too soon)"));
		aText += StrFormat(_S("ZombieCountDown: %d/%d (%.0f%%)\n"), mZombieCountDown, mZombieCountDownStart, aCountDownFraction * 100);  // [1051] 上游没有 * 100（原版 418DB3 fmul qword [100.0]）

		if (mZombieHealthToNextWave != -1)
		{
			int aTotalHealth = TotalZombiesHealthInWave(mCurrentWave - 1);
			int aHealthRange = max(mZombieHealthWaveStart - mZombieHealthToNextWave, 1);
			float aHealthFraction = (float)(mZombieHealthToNextWave - aTotalHealth + aHealthRange) / (float)aHealthRange;
			aText += StrFormat(_S("ZombieHealth: CurZombieHealth %d trigger %d (%.0f%%)\n"), aTotalHealth, mZombieHealthToNextWave, aHealthFraction * 100);
		}
		else
		{
			aText += StrFormat(_S("ZombieHealth: before first wave\n"));
		}

		if (mHugeWaveCountDown > 0)
		{
			aText += StrFormat(_S("HugeWaveCountDown: %d\n"), mHugeWaveCountDown);
		}

		Zombie* aBossZombie = GetBossZombie();
		if (aBossZombie)
		{
			aText += StrFormat(_S("\nSpawn: %d\n"), aBossZombie->mSummonCounter);
			aText += StrFormat(_S("Stomp: %d\n"), aBossZombie->mBossStompCounter);
			aText += StrFormat(_S("Bungee: %d\n"), aBossZombie->mBossBungeeCounter);
			aText += StrFormat(_S("Head: %d\n"), aBossZombie->mBossHeadCounter);
			aText += StrFormat(_S("Health: %d of %d\n"), aBossZombie->mBodyHealth, aBossZombie->mBodyMaxHealth);
		}

		break;
	}

	case DebugTextMode::DEBUG_TEXT_MUSIC:
	{
		aText += StrFormat(_S("MUSIC DEBUG\n"));
		aText += StrFormat(_S("CurrentWave: %d of %d\n"), mCurrentWave, mNumWaves);

		if (mApp->mMusic->mCurMusicFileMain == MusicFile::MUSIC_FILE_NONE)
		{
			aText += StrFormat(_S("No music"));
		}
		else
		{
			aText += StrFormat(_S("Music Burst: "));

			if (mApp->mMusic->mMusicBurstState == MusicBurstState::MUSIC_BURST_OFF)
			{
				aText += StrFormat(_S("Off"));
			}
			else if (mApp->mMusic->mMusicBurstState == MusicBurstState::MUSIC_BURST_STARTING)
			{
				aText += StrFormat(_S("Starting %d/%d"), mApp->mMusic->mBurstStateCounter, 400);
			}
			// [1051] 原为 else if 链。原版 4191DD 字串解构之后落到 4191E9 重读 mMusicBurstState 再比 2、41923B 再比 3：后两个是各自独立的 if；
			//        FINISHING 那一支原为 400，原版 419250 push 320h（800）
			if (mApp->mMusic->mMusicBurstState == MusicBurstState::MUSIC_BURST_ON)
			{
				aText += StrFormat(_S("On at least until %d/%d"), mApp->mMusic->mBurstStateCounter, 800);
			}
			if (mApp->mMusic->mMusicBurstState == MusicBurstState::MUSIC_BURST_FINISHING)
			{
				aText += StrFormat(_S("Finishing %d/%d"), mApp->mMusic->mBurstStateCounter, 800);
			}

			if (mApp->mMusic->mMusicDrumsState == MusicDrumsState::MUSIC_DRUMS_OFF)
			{
				aText += StrFormat(_S(", Drums off"));
			}
			else if (mApp->mMusic->mMusicDrumsState == MusicDrumsState::MUSIC_DRUMS_ON_QUEUED)
			{
				aText += StrFormat(_S(", Drums queued on"));
			}
			else if (mApp->mMusic->mMusicDrumsState == MusicDrumsState::MUSIC_DRUMS_ON)
			{
				aText += StrFormat(_S(", Drums on"));
			}
			else if (mApp->mMusic->mMusicDrumsState == MusicDrumsState::MUSIC_DRUMS_OFF_QUEUED)
			{
				aText += StrFormat(_S(", Drums queued off"));
			}
			else if (mApp->mMusic->mMusicDrumsState == MusicDrumsState::MUSIC_DRUMS_FADING)
			{
				aText += StrFormat(_S(", Drums fading off %d/%d"), mApp->mMusic->mDrumsStateCounter, 50);
			}
			aText += StrFormat(_S("\n"));

			int aPackedOrderMain = mApp->mMusic->GetMusicOrder(mApp->mMusic->mCurMusicFileMain);
			int aCurrentOrder = LOWORD(aPackedOrderMain);
			// [1051] 原为 HIWORD(aPackedOrderMain) 每次直接写。原版 4193FC shr eax,10h / 419403 cdq / sar eax,2（有号除法），
			//        存在 [esp+30h] 供后面相减（41957A）：高位字先存 int 区域变数
			int aCurrentRow = HIWORD(aPackedOrderMain);
			aText += StrFormat(_S("Music order %02d row %02d\n"), LOWORD(aPackedOrderMain), aCurrentRow / 4);
			if (mApp->mMusic->mCurMusicTune == MusicTune::MUSIC_TUNE_DAY_GRASSWALK ||
				mApp->mMusic->mCurMusicTune == MusicTune::MUSIC_TUNE_POOL_WATERYGRAVES ||
				mApp->mMusic->mCurMusicTune == MusicTune::MUSIC_TUNE_FOG_RIGORMORMIST ||
				mApp->mMusic->mCurMusicTune == MusicTune::MUSIC_TUNE_ROOF_GRAZETHEROOF)
			{
				int aPackedOrderHihats = mApp->mMusic->GetMusicOrder(mApp->mMusic->mCurMusicFileHihats);
				int aPackedOrderDrums = mApp->mMusic->GetMusicOrder(mApp->mMusic->mCurMusicFileDrums);
				// [1051] 原为 if (aCurrentOrder == LOWORD(aPackedOrderHihats) && aCurrentOrder == LOWORD(aPackedOrderDrums))。原版 419571 movzx edx,ax
				//        在第一个 jne 之前（鼓的低位字在 && 之前就算好）：两个低位字先存 int 局部变量
				int aHihatsOrder = LOWORD(aPackedOrderHihats);
				int aDrumsOrder = LOWORD(aPackedOrderDrums);
				if (aCurrentOrder == aHihatsOrder && aCurrentOrder == aDrumsOrder)
				{
					int aDiffHihats = HIWORD(aPackedOrderHihats) - aCurrentRow;
					int aDiffDrums = HIWORD(aPackedOrderDrums) - aCurrentRow;
					if (abs(aDiffHihats) > 1 || abs(aDiffDrums) > 1)
					{
						aText += StrFormat(_S("Music unsynced hihats %d drums %d\n"), aDiffHihats, aDiffDrums);
					}
				}

				HMUSIC aMusicHandle1 = mApp->mMusic->GetBassMusicHandle(mApp->mMusic->mCurMusicFileMain);
				HMUSIC aMusicHandle2 = mApp->mMusic->GetBassMusicHandle(mApp->mMusic->mCurMusicFileHihats);
				HMUSIC aMusicHandle3 = mApp->mMusic->GetBassMusicHandle(mApp->mMusic->mCurMusicFileDrums);
				int bpm1 = gBass->BASS_MusicGetAttribute(aMusicHandle1, BASS_MUSIC_ATTRIB_BPM);
				int bpm2 = gBass->BASS_MusicGetAttribute(aMusicHandle2, BASS_MUSIC_ATTRIB_BPM);
				int bpm3 = gBass->BASS_MusicGetAttribute(aMusicHandle3, BASS_MUSIC_ATTRIB_BPM);
				aText += StrFormat(_S("bpm1 %d bpm1 %d bpm1 %d\n"), bpm1, bpm2, bpm3);  // [1051] 原为 "bpm1 %d bmp2 %d bpm3 %d\n"（原版三个都写 bpm1）
			}
			else if (mApp->mMusic->mCurMusicTune == MusicTune::MUSIC_TUNE_NIGHT_MOONGRAINS)
			{
				int aPackedOrderDrums = mApp->mMusic->GetMusicOrder(mApp->mMusic->mCurMusicFileDrums);
				// [1051] 原版 41949D shr eax,10h / 4194A0 mov ebp,eax / cdq / sar eax,2：同上，鼓的高位字先存 int 区域变数
				// [1051] 原为参数里直接写 LOWORD。原版 41949A movzx ecx,ax 在取高位字之前：低位字也先存 int 区域变数
				int aDrumOrder = LOWORD(aPackedOrderDrums);
				int aDrumRow = HIWORD(aPackedOrderDrums);
				aText += StrFormat(_S("Drum order %02d row %02d\n"), aDrumOrder, aDrumRow / 4);
				int aDiffDrums = aDrumRow - aCurrentRow;
				// [1051] 原版 4194EF cmp eax,1 / jle：写成 > 1（整数时同 >= 2）
				if (abs(aDiffDrums) > 1 && abs(aDiffDrums) <= 128)  // [1051] 原为 > 0
				{
					aText += StrFormat(_S("Drums unsynced %d\n"), aDiffDrums);  // [1051] 上游的字串结尾没有换行（原版 656B80 有）
				}
			}
		}

		break;
	}

	case DebugTextMode::DEBUG_TEXT_MEMORY:
		aText += StrFormat(_S("MEMORY DEBUG\n"));
		aText += StrFormat(_S("attachments %d\n"), mApp->mEffectSystem->mAttachmentHolder->mAttachments.mSize);
		aText += StrFormat(_S("emitters %d\n"), mApp->mEffectSystem->mParticleHolder->mEmitters.mSize);
		aText += StrFormat(_S("particles %d\n"), mApp->mEffectSystem->mParticleHolder->mParticles.mSize);
		aText += StrFormat(_S("particle systems %d\n"), mApp->mEffectSystem->mParticleHolder->mParticleSystems.mSize);
		aText += StrFormat(_S("trails %d\n"), mApp->mEffectSystem->mTrailHolder->mTrails.mSize);
		aText += StrFormat(_S("reanimation %d\n"), mApp->mEffectSystem->mReanimationHolder->mReanimations.mSize);
		aText += StrFormat(_S("zombies %d\n"), mZombies.mSize);
		aText += StrFormat(_S("plants %d\n"), mPlants.mSize);
		aText += StrFormat(_S("projectiles %d\n"), mProjectiles.mSize);
		aText += StrFormat(_S("coins %d\n"), mCoins.mSize);
		aText += StrFormat(_S("lawn mowers %d\n"), mLawnMowers.mSize);
		aText += StrFormat(_S("grid items %d\n"), mGridItems.mSize);
		break;

	case DebugTextMode::DEBUG_TEXT_COLLISION:
		aText += StrFormat(_S("COLLISION DEBUG\n"));
		break;

	default:
		TOD_ASSERT();
		break;
	}

	g->SetFont(mDebugFont);
	g->SetColor(Color::Black);
	g->DrawStringWordWrapped(aText, 10, 89);
	g->DrawStringWordWrapped(aText, 10, 91);  // [1051] 原为 11, 91。原版 419A4D push 5Bh / 419A4F mov eax,0Ah：x 是 10（上下左右各偏 1 的描边）
	g->DrawStringWordWrapped(aText, 9, 90);
	g->DrawStringWordWrapped(aText, 11, 90);
	g->SetColor(Color(255, 255, 255));
	g->DrawStringWordWrapped(aText, 10, 90);
}



//0x419AE0
void Board::DrawDebugObjectRects(Graphics* g)
{
	if (mDebugTextMode != DebugTextMode::DEBUG_TEXT_COLLISION)
		return;



	for (Plant* aPlant = NULL; IteratePlants(aPlant); )
	{
		Rect aRect = aPlant->GetPlantRect();
		g->SetColor(Color(0, 255, 0));
		g->DrawRect(aRect);

		Rect aAttackRect = aPlant->GetPlantAttackRect(PlantWeapon::WEAPON_PRIMARY);


		if (aAttackRect.mWidth < BOARD_WIDTH)
		{
			g->SetColor(Color(255, 0, 0));
			g->DrawRect(aAttackRect);
		}

		Rect aSecondaryRect = aPlant->GetPlantAttackRect(PlantWeapon::WEAPON_SECONDARY);

		if (aSecondaryRect.mWidth < BOARD_WIDTH)
		{
			g->SetColor(Color(255, 0, 128));
			g->DrawRect(aSecondaryRect);
		}
	}

	for (Zombie* aZombie = NULL; IterateZombies(aZombie); )
	{
		if (!aZombie->IsDeadOrDying())
		{



			Rect aRect = aZombie->GetZombieRect();
			g->SetColor(Color(0, 255, 0));
			g->DrawRect(aRect);

			Rect aAttackRect = aZombie->GetZombieAttackRect();
			g->SetColor(Color(255, 0, 0));
			g->DrawRect(aAttackRect);
		}
	}
	for (LawnMower* aLawnMower = NULL; IterateLawnMowers(aLawnMower); )
	{
		Rect aAttackRect = aLawnMower->GetLawnMowerAttackRect();
		g->SetColor(Color(255, 0, 0));
		g->DrawRect(aAttackRect);
	}

	for (Projectile* aProjectile = NULL; IterateProjectiles(aProjectile); )
	{
		if (aProjectile->mProjectileType != ProjectileType::PROJECTILE_COBBIG)  // [1051] 原版只画玉米加农炮子弹的矩形（原为所有子弹）
		{
			continue;
		}
		g->SetColor(Color(255, 0, 0));
		Rect aDamageRect = aProjectile->GetProjectileRect();
		g->DrawRect(aDamageRect);
	}
}

void Board::DrawFadeOut(Graphics* g)  //0x419EB0
{
	if (mBoardFadeOutCounter < 0)
	{
		return;
	}

	if (IsSurvivalStageWithRepick())
	{
		return;
	}


	int anAlpha = TodAnimateCurve(200, 0, mBoardFadeOutCounter, 0, 255, TodCurves::CURVE_LINEAR);

	if (mLevel == 9 || mLevel == 19 || mLevel == 29 || mLevel == 39 || mLevel == 49)
	{
		g->SetColor(Color(0, 0, 0, anAlpha));
	}
	else
	{
		g->SetColor(Color(255, 255, 255, anAlpha));
	}
	// [1051] 原为 g->FillRect(0, 0, mWidth, mHeight)。原版是常数：419F43 push 258h（600）/ 419F48 push 320h（800）/ push 0 / push 0 / call 586D50，
	g->FillRect(0, 0, BOARD_WIDTH, BOARD_HEIGHT);  //        不读 [edi+38h] / [edi+3Ch]。Board 的大小固定是 800×600，结果相同。
}

void Board::DrawTopRightUI(Graphics* g)  //0x419F60
{







	if (mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_ZEN_GARDEN)
	{
		if (mChallenge->mChallengeState == STATECHALLENGE_ZEN_FADING)
		{
			mMenuButton->mY = TodAnimateCurve(50, 0, mChallenge->mChallengeStateCounter, MENU_BUTTON_TOP_OFFSET, -50, TodCurves::CURVE_EASE_IN_OUT);
			mStoreButton->mX = TodAnimateCurve(50, 0, mChallenge->mChallengeStateCounter, STORE_BUTTON_LEFT, 800, TodCurves::CURVE_EASE_IN_OUT);
		}
		else
		{
			mMenuButton->mY = MENU_BUTTON_TOP_OFFSET;
			mStoreButton->mX = STORE_BUTTON_LEFT;
		}
	}

	if (mTutorialState == TutorialState::TUTORIAL_ZEN_GARDEN_COMPLETED)  // [1051] 原为先 SetColorizeImages(true) 再 SetColor(GetFlashingColor(…))。原版两处都是先 call GetFlashingColor（41A004、41A064）， 之后才 call 586D10（SetColorizeImages）、586CC0（SetColor），所以颜色先存进区域变数。结果相同
	{
		Color aFlashingColor = GetFlashingColor(mMainCounter, 75);
		g->SetColorizeImages(true);
		g->SetColor(aFlashingColor);
	}

	mMenuButton->Draw(g);

	g->SetColorizeImages(false);

	if (mStoreButton && mApp->mGameMode != GameMode::GAMEMODE_CHALLENGE_LAST_STAND)
	{
		if (mTutorialState == TutorialState::TUTORIAL_ZEN_GARDEN_VISIT_STORE)
		{
			Color aFlashingColor = GetFlashingColor(mMainCounter, 75);
			g->SetColorizeImages(true);
			g->SetColor(aFlashingColor);
		}

		mStoreButton->Draw(g);

		g->SetColorizeImages(false);
	}
}

void Board::DrawUIBottom(Graphics* g)  //0x41A0A0
{
	if (mBackground == BackgroundType::BACKGROUND_ZOMBIQUARIUM)
	{
		// [1051] 原为一句 abs(mMainCounter / 8 % 22 - 11)（编译成 idiv）。原版 41A0CA mov eax,2E8BA2E9h / imul、41A0DB imul edx,edx,16h / sub，没有 idiv：
		int aCounter = mMainCounter / 8;  //        先把 mMainCounter / 8 存进变量就是这样（测试版也分在 8987、8988 两行）；余数写成 aCounter % 22 编译结果相同
		int aWaveTime = abs(aCounter - aCounter / 22 * 22 - 11);
		g->SetDrawMode(Graphics::DRAWMODE_ADDITIVE);
		g->DrawImageCel(Sexy::IMAGE_WAVESIDE, 0, 40, aWaveTime);
		g->DrawImageCel(Sexy::IMAGE_WAVECENTER, 160, 40, aWaveTime);
		g->DrawImageCel(Sexy::IMAGE_WAVECENTER, 320, 40, aWaveTime);
		g->DrawImageCel(Sexy::IMAGE_WAVECENTER, 480, 40, aWaveTime);
		TodDrawImageCelScaled(g, Sexy::IMAGE_WAVESIDE, 800, 40, 0, aWaveTime, -1.0f, 1.0f);
		g->SetDrawMode(Graphics::DRAWMODE_NORMAL);
	}


	if (mBackground == BackgroundType::BACKGROUND_GREENHOUSE || mBackground == BackgroundType::BACKGROUND_ZOMBIQUARIUM)
	{
		g->SetDrawMode(Graphics::DRAWMODE_ADDITIVE);
		g->DrawImage(IMAGE_BACKGROUND_GREENHOUSE_OVERLAY, Rect(0, 0, BOARD_WIDTH, BOARD_HEIGHT), Rect(0, 0, IMAGE_BACKGROUND_GREENHOUSE_OVERLAY->mWidth, IMAGE_BACKGROUND_GREENHOUSE_OVERLAY->mHeight));
		g->SetDrawMode(Graphics::DRAWMODE_NORMAL);
	}

	if (mApp->mGameScene != GameScenes::SCENE_ZOMBIES_WON)
	{
		if (mSeedBank->BeginDraw(g))
		{
			mSeedBank->Draw(g);
			mSeedBank->EndDraw(g);
		}

		if (mAdvice->mMessageStyle == MessageStyle::MESSAGE_STYLE_SLOT_MACHINE)
		{
			mAdvice->Draw(g);
		}
	}

	DrawShovel(g);

	if (!StageHasFog())
	{
		DrawTopRightUI(g);
	}
}

void Board::DrawUICoinBank(Graphics* g)  //0x41A2A0
{
	if (mApp->mGameScene != GameScenes::SCENE_PLAYING && mApp->mCrazyDaveState == CrazyDaveState::CRAZY_DAVE_OFF)
		return;



	if (mCoinBankFadeCount <= 0)
		return;


	int aPosX = 57;
	// [1051] 原为 IMAGE_COINBANK->GetHeight()。原版 41A2F3 sub ebx,[ecx+28h]（直接读 mHeight，没有 call 588A20）。结果相同
	int aPosY = 599 - Sexy::IMAGE_COINBANK->mHeight;
	// [1051] 原为一个 || 条件。测试版行号表里两支各有一次相同的赋值（412E55 je 属于第 9045 行、412E60 属于第 9049 行），编译器合并成一份；
	if (mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_ZEN_GARDEN)  // 原版同形（41A306 je 41A311、41A30F je 41A319），aPosX 在 esi、g 在 edi（写成 || 时编出来两者对调）
	{
		aPosX = 450 - mX;
	}
	else if (mApp->mCrazyDaveState != CrazyDaveState::CRAZY_DAVE_OFF)
	{
		aPosX = 450 - mX;
	}

	g->SetColorizeImages(true);

	int anAlpha = ClampInt(255 * mCoinBankFadeCount / 15, 0, 255);
	g->SetColor(Color(255, 255, 255, anAlpha));

	g->DrawImage(Sexy::IMAGE_COINBANK, aPosX, aPosY);

	g->SetColor(Color(180, 255, 90, anAlpha));
	g->SetFont(Sexy::FONT_CONTINUUMBOLD14);

	SexyString aCoinLabel = mApp->GetMoneyString(mApp->mPlayerInfo->mCoins);
	int aLabelX = aPosX + 116 - Sexy::FONT_CONTINUUMBOLD14->StringWidth(aCoinLabel);  // [1051] 原为直接写在 DrawString 的参数里。原版 41A3DF 先 call StringWidth，之后才算 aPosY + 24（41A3E3）
	g->DrawString(aCoinLabel, aLabelX, aPosY + 24);

	g->SetColorizeImages(false);
}

void Board::ClearFogAroundPlant(Plant* thePlant, int theSize)  //0x41A430
{
	//int aFogFadeOutSpeed = mFogBlownCountDown >= 2000 ? 40 : mFogBlownCountDown > 0 ? 2 : 6;
	int aFogFadeOutSpeed = 6;
	if (mFogBlownCountDown > 0 && mFogBlownCountDown < 2000)
	{

		aFogFadeOutSpeed = 2;
	}
	else if (mFogBlownCountDown > 0)
	{

		aFogFadeOutSpeed = 40;
	}

	int aLeft = LeftFogColumn();
	// [1051] 原为先算 aFogOffsetX = (mFogOffset + 50) / 100（浮点）并把起止列、行夹在范围内。原版 41A4C4 起：x 从 mPlantCol - theSize 到
	for (int x = thePlant->mPlantCol - theSize; x <= thePlant->mPlantCol + theSize; x++)  //        mPlantCol + theSize（41A5B0 每次重读），41A4E8 每列 ftol(mFogOffset) / add 32h / 除以 100（整数）；41A521 起在内层判断范围
	{
		int aGridX = x - ((int)mFogOffset + 50) / 100;

		for (int y = thePlant->mRow - theSize; y <= thePlant->mRow + theSize; y++)
		{
			if (aGridX < aLeft || aGridX >= GRIDSIZEX || y < 0 || y > MAX_GRIDSIZEY)
				continue;



			int aDistX = abs(x - thePlant->mPlantCol);
			int aDistY = abs(y - thePlant->mRow);

			if (theSize == 4)
			{
				if (aDistX > 3 || aDistY > 2 || aDistX + aDistY == 5)  // [1051] 原为两个 if 各自 continue。原版 41A55B cmp eax,5 / jne（落入本体）/ jmp（continue）：三个条件写在同一个 if 里
				{
					continue;
				}
			}


			else if (aDistX + aDistY > theSize)
			{
				continue;
			}


			mGridCelFog[aGridX][y] = max(mGridCelFog[aGridX][y] - aFogFadeOutSpeed, 0);
		}
	}
















}

void Board::UpdateFog()  //0x41A5D0
{
	if (!StageHasFog())
		return;


	//int aFogFadeInSpeed = mFogBlownCountDown >= 2000 ? 20 : mFogBlownCountDown > 0 ? 1 : 3;
	int aFogFadeInSpeed = 3;
	if (mFogBlownCountDown > 0 && mFogBlownCountDown < 2000)
	{

		aFogFadeInSpeed = 1;
	}
	else if (mFogBlownCountDown > 0)
	{

		aFogFadeInSpeed = 20;
	}

	int aLeft = LeftFogColumn();
	for (int x = aLeft; x < GRIDSIZEX; x++)
	{
		for (int y = 0; y < MAX_GRIDSIZEY + 1; y++)
		{
			// [1051] 原为 int aFogMax = x == aLeft ? 200 : 255;。原版 41A679 mov edx,0FFh / 41A67E jne / 41A680 mov edx,0C8h（先设常数再改写）
			int aFogMax = 255;
			if (x == aLeft)
			{
				aFogMax = 200;
			}

			mGridCelFog[x][y] = min(mGridCelFog[x][y] + aFogFadeInSpeed, aFogMax);
		}
	}

	for (Plant* aPlant = NULL; IteratePlants(aPlant); )
	{
		if (aPlant->NotOnGround())
			continue;



		if (aPlant->mSeedType == SeedType::SEED_PLANTERN)
		{
			ClearFogAroundPlant(aPlant, 4);
		}
		else if (aPlant->mSeedType == SeedType::SEED_TORCHWOOD)
		{
			ClearFogAroundPlant(aPlant, 1);
		}
	}

















}

void Board::DrawFog(Graphics* g)  //0x41A730  // 名字照测试版 PDB：aImageFog→aFogImage、aCelLook→aCellLook
{
	Image* aFogImage = Sexy::IMAGE_FOG;  // [1051] 原为 ?:。原版 41A739 在呼叫 Is3DAccelerated 之前就读 [6A7514h] 存进 [esp+18h]，41A755 jne 跳过 41A757 的改写：先设再改写

	if (!mApp->Is3DAccelerated())
	{
		aFogImage = Sexy::IMAGE_FOG_SOFTWARE;
	}

	for (int x = 0; x < GRIDSIZEX; x++)
	{
		for (int y = 0; y < MAX_GRIDSIZEY + 1; y++)
		{
			int aFadeAmount = mGridCelFog[x][y];
			if (aFadeAmount == 0)
				continue;

			// ȡ�ø����ڵ�������״���� 6 �е�������״������� 0 ����ͬ��
			// { sub eax,edx } ��ǰ [y / 6] �У��� y �������� y - 5 �У����൱���в��䣬�� = y % 6��
			int aCellLook = mGridCelLook[x][y % MAX_GRIDSIZEY];

			int aCelCol = aCellLook % 8;
			float aPosX = x * 80 + mFogOffset - 15;  // ����Ũ�������� = �� * 80 + Ũ��ƫ�� - 15�������� = �� * 85 + 20
			float aPosY = y * 85 + 20.0f;  // [1051] 原为 + 20（整数相加）。原版 41A7E6 fild [esp+24h]（y * 85）/ fadd qword [20.0]，循环上限 41A9D2 cmp eax,253h
			// ��ʼ�������ڱ仯����ɫ��aTime Ϊ��������ʱ�����ʱ��
			// [1051] 原为 float aTime = mMainCounter * PI * 2;、6 * PI * x / …、aTime / 900 + aPhaseY（不舍入）。
			//        原版 41A761 fld qword [2π]（折好的常数）/ 41A7F4 fild mMainCounter / fmul / 41A7FC fst qword（aTime 不舍入成 float）；
			double aTime = mMainCounter * (PI * 2);  //        41A800 fild y / fmul qword [3.0] / fmulp（再乘 2π）/ fdiv；41A81E fdiv [900] / 41A824 fstp dword（商先舍入）/ 41A828 fadd
			// ���С����йصĳ�ʼ��λ
			float aPhaseX = x * 3.0 * (PI * 2) / GRIDSIZEX;
			float aPhaseY = y * 3.0 * (PI * 2) / (MAX_GRIDSIZEY + 1);
			// ���ݳ����ʱ����㵱ǰ��λ
			float aMotion = 13 + 4 * sin((float)(aTime / 900) + aPhaseY) + 8 * sin((float)(aTime / 500) + aPhaseX);
			int aColorVariant = (int)(255 - aCellLook * 1.5) - aMotion * 1.5;  // [1051] 原为 255 - aCelLook * 1.5 - aMotion * 1.5（一次截断）。原版 41A8BA 先 ftol(255 - aCellLook * 1.5)，41A8C3 fild 之后再减、41A8D5 再 ftol
			int aLightnessVariant = 255 - aCellLook - aMotion;


			if (!mApp->Is3DAccelerated())
			{
				aColorVariant = 255;
				aLightnessVariant = 255;



				aCelCol = aCellLook % Sexy::IMAGE_FOG_SOFTWARE->mNumCols;
				aPosX += 10;
				aPosY += 23;  // [1051] 原为 3
			}

			g->SetColorizeImages(true);
			g->SetColor(Color(aColorVariant, aColorVariant, aLightnessVariant, aFadeAmount));

			g->DrawImageCel(aFogImage, aPosX, aPosY, aCelCol, 0);

			if (x == GRIDSIZEX - 1)
			{
				g->DrawImageCel(aFogImage, (int)aPosX + 80, aPosY, aCelCol, 0);  // [1051] 原为 aPosX + 80（浮点相加）。原版 41A995 读第一次绘制时截断好的整数 X，41A99E add eax,50h
			}

			g->SetColorizeImages(false);
		}
	}
}

















//0x41AA00
bool Board::IsScaryPotterDaveTalking()
{
	if (mApp->IsScaryPotterLevel() && mNextSurvivalStageCounter > 0 && mApp->mCrazyDaveState != CrazyDaveState::CRAZY_DAVE_OFF)
		return true;
	return false;
}

void Board::DrawUITop(Graphics* g)  //0x41AA40  // 名字照测试版 PDB：aScreenSpace→gScreenSpace
{
	if (StageHasFog())
	{
		DrawTopRightUI(g);
	}

	if (mTimeStopCounter > 0)
	{
		g->SetColor(Color(200, 200, 200, 210));
		g->FillRect(0, 0, BOARD_WIDTH, BOARD_HEIGHT);
	}

	if (mApp->mGameScene == GameScenes::SCENE_PLAYING || mApp->mGameMode == GameMode::GAMEMODE_TREE_OF_WISDOM)
	{
		DrawProgressMeter(g);
		DrawLevel(g);
	}
	if (mStoreButton && mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_LAST_STAND)
	{
		mStoreButton->Draw(g);
	}

	if ((mApp->mGameMode == GameMode::GAMEMODE_UPSELL || mApp->mGameMode == GameMode::GAMEMODE_INTRO) && mCutScene->mUpsellHideBoard)
	{
		g->SetColor(Color(0, 0, 0));
		g->FillRect(0, 0, BOARD_WIDTH, BOARD_HEIGHT);
	}

	if (mApp->mGameMode == GameMode::GAMEMODE_UPSELL)
	{
		mCutScene->DrawUpsell(g);
	}
	if (mApp->mGameMode == GameMode::GAMEMODE_INTRO)
	{
		mCutScene->DrawIntro(g);
	}

	if (mApp->mGameScene == GameScenes::SCENE_LEVEL_INTRO || 
		mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_ZEN_GARDEN ||
		mApp->mGameMode == GameMode::GAMEMODE_TREE_OF_WISDOM || 
		IsScaryPotterDaveTalking())
	{
		Graphics gScreenSpace(*g);
		gScreenSpace.mTransX -= mX;
		gScreenSpace.mTransY -= mY;
		mApp->DrawCrazyDave(&gScreenSpace);
	}

	if (mAdvice->mMessageStyle != MessageStyle::MESSAGE_STYLE_SLOT_MACHINE)
	{
		mAdvice->Draw(g);
	}

	if (mTimeStopCounter == 0 && mCursorObject->BeginDraw(g))
	{
		mCursorObject->Draw(g);
		mCursorObject->EndDraw(g);
	}

	mToolTip->Draw(g);
	DrawDebugText(g);
	DrawDebugObjectRects(g);
}
void Board::Draw(Graphics* g)  //0x41ACF0  // 名字照测试版 PDB：aIntervalDraws→aInternalDraws
{
	if (mApp->GetDialog(Dialogs::DIALOG_STORE) || mApp->GetDialog(Dialogs::DIALOG_ALMANAC))
		return;
	g->SetLinearBlend(true);
	if (mDrawCount && mCutScene->mPreloaded)
	{
		int aTickCount = GetTickCount();
		int aInternalDraws = mDrawCount - mIntervalDrawCountStart;
		int aInterval = aTickCount - mIntervalDrawTime;
		if (aInterval > 10000)
		{
			float aIntervalFPS = (aInternalDraws * 1000.0f + 500.0f) / aInterval;  // [1051] 原为整数除法 (aIntervalDraws * 1000 + 500) / aInterval
			if (aIntervalFPS < mMinFPS)  // [1051] 原为 if (mMinFPS > aIntervalFPS)（fld [m] / fld [a] / fcom st(1) / test ah,5 / jp）。原版 41ADB1 fld [a] / 41ADB5 fld [m] / fcomp st(1) / test ah,41h / jne（比较的左右相反）。NaN 时两种都不写入，结果相同
			{
				mMinFPS = aIntervalFPS;
			}
			mIntervalDrawCountStart = mDrawCount;
			mIntervalDrawTime = aTickCount;
		}
	}
	else
	{
		ResetFPSStats();
	}
	mDrawCount++;
	TodHesitationBracket aHesitation("Board::Draw");  // [1051] 上游没有这一行。原版 41AE1E 在这里构造一个 TodHesitationBracket（41AE1A lea eax,[esp+14h] 取 this，再 call 空的构造函数 44F400）
	DrawGameObjects(g);
}
void Board::SetMustacheMode(bool theEnableMustache)  //0x41AE60
{
	mApp->PlayFoley(FoleyType::FOLEY_POLEVAULT);
	mMustacheMode = theEnableMustache;
	mApp->mMustacheMode = theEnableMustache;
	for (Zombie* aZombie = NULL; IterateZombies(aZombie); )
	{
		aZombie->EnableMustache(theEnableMustache);
	}
}
void Board::SetFutureMode(bool theEnableFuture)  //0x41AF00
{
	mApp->PlaySample(Sexy::SOUND_BOING);
	mFutureMode = theEnableFuture;
	mApp->mFutureMode = theEnableFuture;
	for (Zombie* aZombie = NULL; IterateZombies(aZombie); )
	{
		aZombie->EnableFuture(theEnableFuture);
	}
}
void Board::SetPinataMode(bool theEnablePinata)  //0x41AF60
{
	mApp->PlayFoley(FoleyType::FOLEY_JUICY);
	mPinataMode = theEnablePinata;
	mApp->mPinataMode = theEnablePinata;
}
void Board::SetDanceMode(bool theEnableDance)  //0x41AFD0
{
	mApp->PlayFoley(FoleyType::FOLEY_DANCER);
	mDanceMode = theEnableDance;
	mApp->mDanceMode = theEnableDance;

	for (Zombie* aZombie = NULL; IterateZombies(aZombie); )
	{
		// [1051] 上游外面还包了一层 if (!aZombie->mDead)。原版循环里第一个判断就是内联的 EnableDance 比较 mFromWave（41B064 mov eax,[edi+6Ch] /
		// cmp eax,-3 / cmp eax,-2），mDead 只在 IsDeadOrDying 里看一次（41B07C cmp byte [edi+0ECh],al，在 ZombieNotWalking 之后）
		aZombie->EnableDance(theEnableDance);
	}
}
void Board::SetDaisyMode(bool theEnableDaisy)
{
	mApp->PlaySample(SOUND_LOADINGBAR_FLOWER);
	mDaisyMode = theEnableDaisy;
	mApp->mDaisyMode = theEnableDaisy;
}
void Board::SetSuperMowerMode(bool theEnableSuperMower)  //0x41B0D0
{
	mApp->PlayFoley(FoleyType::FOLEY_ZAMBONI);
	mSuperMowerMode = theEnableSuperMower;
	mApp->mSuperMowerMode = theEnableSuperMower;
	for (LawnMower* aLawnMower = NULL; IterateLawnMowers(aLawnMower); )
	{
		aLawnMower->EnableSuperMower(theEnableSuperMower);
	}
}
void Board::SetSukhbirMode(bool theEnableSukhbir)
{
	mApp->PlaySample(Sexy::SOUND_SUKHBIR);
	mSukhbirMode = theEnableSukhbir;
	mApp->mSukhbirMode = theEnableSukhbir;
}
void Board::KeyUp(KeyCode theKey)  // 说明见档尾（Board::KeyUp）
{
}
void Board::DoTypingCheck(KeyCode theKey)  //0x41B1D0
{
	if (mApp->mKonamiCheck->Check(theKey))
	{
		mApp->PlayFoley(FoleyType::FOLEY_DROP);
		return;
	}
	if (mApp->mMustacheCheck->Check(theKey) || mApp->mMoustacheCheck->Check(theKey))
	{
		SetMustacheMode(!mMustacheMode);
		return;
	}
	if (mApp->mSuperMowerCheck->Check(theKey) || mApp->mSuperMowerCheck2->Check(theKey))
	{
		SetSuperMowerMode(!mSuperMowerMode);
		return;
	}
	if (mApp->mFutureCheck->Check(theKey))
	{
		SetFutureMode(!mFutureMode);
		return;
	}
	if (mApp->mPinataCheck->Check(theKey))
	{
		if (mApp->CanDoPinataMode())
		{
			SetPinataMode(!mPinataMode);
			return;
		}
		else
		{
			if (mApp->mGameScene == GameScenes::SCENE_PLAYING)
			{
				DisplayAdvice(_S("[CANT_USE_CODE]"), MessageStyle::MESSAGE_STYLE_BIG_MIDDLE_FAST, AdviceType::ADVICE_NONE);
			}
			mApp->PlaySample(Sexy::SOUND_BUZZER);
			return;
		}
	}
	if (mApp->mDanceCheck->Check(theKey))
	{
		if (mApp->CanDoDanceMode())
		{
			SetDanceMode(!mDanceMode);
			return;
		}
		else
		{
			if (mApp->mGameScene == GameScenes::SCENE_PLAYING)
			{
				DisplayAdvice(_S("[CANT_USE_CODE]"), MessageStyle::MESSAGE_STYLE_BIG_MIDDLE_FAST, AdviceType::ADVICE_NONE);
			}
			mApp->PlaySample(Sexy::SOUND_BUZZER);
			return;
		}
	}
	if (mApp->mDaisyCheck->Check(theKey))
	{
		if (mApp->CanDoDaisyMode())
		{
			SetDaisyMode(!mDaisyMode);
			return;
		}
		else
		{
			if (mApp->mGameScene == GameScenes::SCENE_PLAYING)
			{
				DisplayAdvice(_S("[CANT_USE_CODE]"), MessageStyle::MESSAGE_STYLE_BIG_MIDDLE_FAST, AdviceType::ADVICE_NONE);
			}
			mApp->PlaySample(Sexy::SOUND_BUZZER);
			return;
		}
	}
	if (mApp->mSukhbirCheck->Check(theKey))
	{
		SetSukhbirMode(!mSukhbirMode);
		return;
	}
}
void Board::KeyDown(KeyCode theKey)  //0x41B820
{
	DoTypingCheck(theKey);

	if (mApp->mGameScene == GameScenes::SCENE_LEVEL_INTRO && 
		mApp->mGameMode != GameMode::GAMEMODE_CHALLENGE_ZEN_GARDEN && 
		mApp->mGameMode != GameMode::GAMEMODE_TREE_OF_WISDOM)
	{
		mCutScene->KeyDown(theKey);
	}
	// [1051] 原为 theKey == KEYCODE_RETURN || theKey == KEYCODE_SPACE。原版 41B862 先 cmp edi,20h / je、41B867 才 cmp edi,0Dh。结果相同
	// [1051] 原为 else if (空格或回车) { 三支 }。原版 41B86A 不是空格／回车时 jne 41B8C1，跳到“cmp edi,20h / CanPauseNow”那一支、
	//        41B8C4 不是空格才去比 Esc：暂停那一支和 Esc 同一层
	//        原版 41B88A 等 Scary Potter 那一支不成立时 jne 41B8B7 直接比 mGameMode（不再比按键），
	//        禅境花园那一支不成立才落到 41B8C1 的暂停判断：按键只比一次，两支包在同一个 if 里、各自 return
	else
	{
		if (theKey == KeyCode::KEYCODE_SPACE || theKey == KeyCode::KEYCODE_RETURN)
		{
			if (IsScaryPotterDaveTalking() && mApp->mCrazyDaveMessageIndex != -1)
			{
				mChallenge->AdvanceCrazyDaveDialog();
				return;
			}
			if (mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_ZEN_GARDEN || mApp->mGameMode == GameMode::GAMEMODE_TREE_OF_WISDOM)
			{
				mApp->mZenGarden->AdvanceCrazyDaveDialog();
				return;
			}
		}

		if (theKey == KeyCode::KEYCODE_SPACE && mApp->CanPauseNow())
		{
			mApp->PlaySample(Sexy::SOUND_PAUSE);
			mApp->DoPauseDialog();
		}
		else if (theKey == KeyCode::KEYCODE_ESCAPE)
		{
			if (mCursorObject->mCursorType != CursorType::CURSOR_TYPE_NORMAL)
			{
				RefreshSeedPacketFromCursor();
			}
			else if (CanInteractWithBoardButtons() && mApp->mGameScene != GameScenes::SCENE_ZOMBIES_WON)
			{
				mApp->DoNewOptions(false);
			}
		}
	}
}
void TodCrash()  // 原为 static。测试版 4093A0 是外部的（?TodCrash@@YAXXZ）
{
	TOD_ASSERT(false, "Crash%s", "!!!!");
}
//0x41B950��ԭ���з�����
void Board::KeyChar(SexyChar theChar)
{  // 各句照测试版 41E8B0 的行号表排列（空行占位）；#if 三行使第一句晚三行
#if !defined(_DEBUG) && !defined(BETA_BUILD)  // 上游没有这个条件；测试版 41E8B0 有下面这一大段除错键  // 说明见档尾（Board::KeyChar）
	return;
#endif
	if (!mApp->mDebugKeysEnabled)
		return;
	TodTraceAndLog("Board cheat key '%c'", theChar);

	if (mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_ZEN_GARDEN)
	{
		if (theChar == _S('m'))
		{
			if (mApp->mZenGarden->IsZenGardenFull(true))  // 原为 if (!IsZenGardenFull(true)) { …; AddPottedPlant } return;（下面 '+'、'a' 同）。测试版：合并的 AddPottedPlant 和 return 只剩一个 jmp，行号紧跟上一句
				return;

			PottedPlant aPottedPlant;


			aPottedPlant.InitializePottedPlant(SeedType::SEED_MARIGOLD);
			aPottedPlant.mDrawVariation = (DrawVariation)RandRangeInt((int)DrawVariation::VARIATION_MARIGOLD_WHITE, (int)DrawVariation::VARIATION_MARIGOLD_LIGHT_GREEN);
			mApp->mZenGarden->AddPottedPlant(&aPottedPlant); return;
		}

		if (theChar == _S('+'))
		{
			if (mApp->mZenGarden->IsZenGardenFull(true))
				return;

			PottedPlant aPottedPlant;

			SeedType aSeedType = mApp->mZenGarden->PickRandomSeedType();  // 原为 InitializePottedPlant(PickRandomSeedType())。测试版 9615／9617 两行（下面 'a' 同）

			aPottedPlant.InitializePottedPlant(aSeedType);
			mApp->mZenGarden->AddPottedPlant(&aPottedPlant); return;
		}

		if (theChar == _S('a'))
		{
			if (mApp->mZenGarden->IsZenGardenFull(true))
				return;

			PottedPlant aPottedPlant;

			SeedType aSeedType = mApp->mZenGarden->PickRandomSeedType();

			aPottedPlant.InitializePottedPlant(aSeedType);
			aPottedPlant.mPlantAge = PottedPlantAge::PLANTAGE_FULL;
			mApp->mZenGarden->AddPottedPlant(&aPottedPlant); return;
		}

		if (theChar == _S('f'))
		{
			for (Plant* aPlant = NULL; IteratePlants(aPlant); )
			{
				if (GetZenToolAt(aPlant->mPlantCol, aPlant->mRow) != NULL)  // 原为 if (GetZenToolAt(…) == NULL && mPottedPlantIndex >= 0) { … }。测试版 9639、9644 两句各有行号
					continue;



				if (aPlant->mPottedPlantIndex < 0)
					continue;
				PottedPlant* aPottedPlant = mApp->mZenGarden->PottedPlantFromIndex(aPlant->mPottedPlantIndex);
				PottedPlantNeed aNeed = mApp->mZenGarden->GetPlantsNeed(aPottedPlant);

				if (aNeed == PottedPlantNeed::PLANTNEED_WATER)
				{
					aPlant->mHighlighted = true;
					mApp->mZenGarden->MouseDownWithFeedingTool(aPlant->mX, aPlant->mY, CursorType::CURSOR_TYPE_WATERING_CAN);
					return;
				}
				else if (aNeed == PottedPlantNeed::PLANTNEED_FERTILIZER)
				{
					aPlant->mHighlighted = true;
					if (mApp->mPlayerInfo->mPurchases[(int)StoreItem::STORE_ITEM_FERTILIZER] <= PURCHASE_COUNT_OFFSET)
					{
						mApp->mPlayerInfo->mPurchases[(int)StoreItem::STORE_ITEM_FERTILIZER] = PURCHASE_COUNT_OFFSET + 1;
					}
					mApp->mZenGarden->MouseDownWithFeedingTool(aPlant->mX, aPlant->mY, CursorType::CURSOR_TYPE_FERTILIZER);
					return;
				}
				else if (aNeed == PottedPlantNeed::PLANTNEED_BUGSPRAY)
				{
					aPlant->mHighlighted = true;
					if (mApp->mPlayerInfo->mPurchases[(int)StoreItem::STORE_ITEM_BUG_SPRAY] <= PURCHASE_COUNT_OFFSET)
					{
						mApp->mPlayerInfo->mPurchases[(int)StoreItem::STORE_ITEM_BUG_SPRAY] = PURCHASE_COUNT_OFFSET + 1;
					}
					mApp->mZenGarden->MouseDownWithFeedingTool(aPlant->mX, aPlant->mY, CursorType::CURSOR_TYPE_BUG_SPRAY);
					return;
				}
				else if (aNeed == PottedPlantNeed::PLANTNEED_PHONOGRAPH)
				{
					aPlant->mHighlighted = true;
					mApp->mZenGarden->MouseDownWithFeedingTool(aPlant->mX, aPlant->mY, CursorType::CURSOR_TYPE_PHONOGRAPH);
					return;
				}
			}
			return;
		}

		if (theChar == _S('r'))
		{
			for (Plant* aPlant = NULL; IteratePlants(aPlant); )
			{
				if (aPlant->mPottedPlantIndex >= 0)
				{
					TOD_ASSERT(aPlant->mPottedPlantIndex < mApp->mPlayerInfo->mNumPottedPlants);
					PottedPlant* aPottedPlant = &mApp->mPlayerInfo->mPottedPlant[aPlant->mPottedPlantIndex];
					mApp->mZenGarden->ResetPlantTimers(aPottedPlant);
				}
			}
			return;
		}
		if (theChar == _S('s'))
		{
			if (mApp->mZenGarden->IsStinkySleeping())
			{
				mApp->mZenGarden->WakeStinky();
			}
			else
			{
				mApp->mZenGarden->ResetStinkyTimers();
			}
			return;
		}
		if (theChar == _S('c'))
		{
			if (mApp->mPlayerInfo->mPurchases[(int)StoreItem::STORE_ITEM_CHOCOLATE] < PURCHASE_COUNT_OFFSET)
			{
				mApp->mPlayerInfo->mPurchases[(int)StoreItem::STORE_ITEM_CHOCOLATE] = PURCHASE_COUNT_OFFSET + 1;
			}
			else
			{
				mApp->mPlayerInfo->mPurchases[(int)StoreItem::STORE_ITEM_CHOCOLATE]++;
			}
			return;
		}
		if (theChar == _S(']'))
		{
			PottedPlant* aPottedPlant = mApp->mZenGarden->GetPottedPlantInWheelbarrow();

			if (aPottedPlant)
			{
				aPottedPlant->mSeedType = (SeedType)((int)aPottedPlant->mSeedType + 1);
				if (aPottedPlant->mSeedType == SeedType::SEED_GATLINGPEA)
				{
					aPottedPlant->mSeedType = SeedType::SEED_PEASHOOTER;
				}
				if (aPottedPlant->mSeedType == SeedType::SEED_FLOWERPOT)
				{
					aPottedPlant->mSeedType = SeedType::SEED_KERNELPULT;
				}
			}
			return;
		}
	}

	if (mApp->mGameMode == GameMode::GAMEMODE_TREE_OF_WISDOM)
	{
		if (theChar == _S('f'))
		{
			if (mApp->mPlayerInfo->mPurchases[(int)StoreItem::STORE_ITEM_TREE_FOOD] <= PURCHASE_COUNT_OFFSET)
			{
				mApp->mPlayerInfo->mPurchases[(int)StoreItem::STORE_ITEM_TREE_FOOD] = PURCHASE_COUNT_OFFSET + 1;
			}

			mChallenge->TreeOfWisdomFertilize();
		}
		else if (theChar == _S('g'))
		{
			mChallenge->TreeOfWisdomGrow();
		}
		else if (theChar == _S('b'))
		{
			mChallenge->mChallengeStateCounter = 1;
		}
		else if (theChar == _S('0'))
		{
			int aChallengeIndex = mApp->GetCurrentChallengeIndex();  // 原为 mChallengeRecords[mApp->GetCurrentChallengeIndex()] = …（'0'～'8' 同）。测试版每个键 9763／9764 这样两行
			mApp->mPlayerInfo->mChallengeRecords[aChallengeIndex] = 0;
			mChallenge->TreeOfWisdomGrow();
		}
		else if (theChar == _S('1'))
		{
			int aChallengeIndex = mApp->GetCurrentChallengeIndex();
			mApp->mPlayerInfo->mChallengeRecords[aChallengeIndex] = 9;
			mChallenge->TreeOfWisdomGrow();
		}
		else if (theChar == _S('2'))
		{
			int aChallengeIndex = mApp->GetCurrentChallengeIndex();
			mApp->mPlayerInfo->mChallengeRecords[aChallengeIndex] = 19;
			mChallenge->TreeOfWisdomGrow();
		}
		else if (theChar == _S('3'))
		{
			int aChallengeIndex = mApp->GetCurrentChallengeIndex();
			mApp->mPlayerInfo->mChallengeRecords[aChallengeIndex] = 29;
			mChallenge->TreeOfWisdomGrow();
		}
		else if (theChar == _S('4'))
		{
			int aChallengeIndex = mApp->GetCurrentChallengeIndex();
			mApp->mPlayerInfo->mChallengeRecords[aChallengeIndex] = 39;
			mChallenge->TreeOfWisdomGrow();
		}
		else if (theChar == _S('5'))
		{
			int aChallengeIndex = mApp->GetCurrentChallengeIndex();
			mApp->mPlayerInfo->mChallengeRecords[aChallengeIndex] = 49;
			mChallenge->TreeOfWisdomGrow();
		}
		else if (theChar == _S('6'))
		{
			int aChallengeIndex = mApp->GetCurrentChallengeIndex();
			mApp->mPlayerInfo->mChallengeRecords[aChallengeIndex] = 98;
			mChallenge->TreeOfWisdomGrow();
		}
		else if (theChar == _S('7'))
		{
			int aChallengeIndex = mApp->GetCurrentChallengeIndex();
			mApp->mPlayerInfo->mChallengeRecords[aChallengeIndex] = 498;
			mChallenge->TreeOfWisdomGrow();
		}
		else if (theChar == _S('8'))
		{
			int aChallengeIndex = mApp->GetCurrentChallengeIndex();
			mApp->mPlayerInfo->mChallengeRecords[aChallengeIndex] = 998;
			mChallenge->TreeOfWisdomGrow();
		}

		return;
	}

	if (theChar == _S('<'))
	{
		mApp->DoNewOptions(false);
	}
	else if (theChar == _S('l'))
	{
		mApp->DoCheatDialog();
	}
	else if (theChar == _S('#'))
	{
		if (mApp->IsSurvivalMode())
		{
			if (mApp->mGameScene == GameScenes::SCENE_LEVEL_INTRO)
			{
				return;
			}


			mCurrentWave = mNumWaves;
			mChallenge->mSurvivalStage += 5;
			RemoveAllZombies();
			FadeOutLevel();
		}
	}
	else if (theChar == _S('!'))
	{
		mApp->mBoardResult = BoardResult::BOARDRESULT_CHEAT;
		if (mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_LAST_STAND && !IsLastStandFinalStage())  // 原为 IsLastStandStageWithRepick()。测试版 41E8B0 在这里直接比 mGameMode 再调用 IsLastStandFinalStage
		{
			if (mNextSurvivalStageCounter == 0)
			{
				mCurrentWave = mNumWaves;
				RemoveAllZombies();
				FadeOutLevel();
			}

		}
		else if ((mApp->IsScaryPotterLevel() && !IsFinalScaryPotterStage()) || mApp->IsEndlessIZombie(mApp->mGameMode))
		{
			if (mNextSurvivalStageCounter == 0)
			{
				RemoveAllZombies();
				FadeOutLevel();
			}
		}
		else if (mApp->IsSurvivalMode())
		{
			if (mApp->mGameScene == GameScenes::SCENE_LEVEL_INTRO)
			{
				return;
			}


			mCurrentWave = mNumWaves;
			RemoveAllZombies();  //if (!IsSurvivalStageWithRepick()) //{
			FadeOutLevel();  //}
		}
		else
		{
			RemoveAllZombies();
			FadeOutLevel();
			mBoardFadeOutCounter = 200;
		}
	}
	else if (theChar == _S('+'))
	{
		mApp->mBoardResult = BoardResult::BOARDRESULT_CHEAT;
		if (mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_LAST_STAND && !IsLastStandFinalStage())  // 原为 IsLastStandStageWithRepick()（同上）
		{
			if (mNextSurvivalStageCounter == 0)
			{
				mCurrentWave = mNumWaves;
				RemoveAllZombies();
				FadeOutLevel();
			}

		}
		else if ((mApp->IsScaryPotterLevel() && !IsFinalScaryPotterStage()) || mApp->IsEndlessIZombie(mApp->mGameMode))
		{
			if (mNextSurvivalStageCounter == 0)
			{
				RemoveAllZombies();
				FadeOutLevel();
			}
		}
		else if (mApp->IsSurvivalEndless(mApp->mGameMode))
		{
			if (mApp->mGameScene == GameScenes::SCENE_LEVEL_INTRO)
			{
				return;
			}


			mCurrentWave = mNumWaves;
			RemoveAllZombies();
			FadeOutLevel();
		}
		else if (mApp->IsSurvivalMode())
		{
			mChallenge->mSurvivalStage = 5;
			RemoveAllZombies();
			FadeOutLevel();
			mBoardFadeOutCounter = 200;
		}
		else
		{
			RemoveAllZombies();
			FadeOutLevel();
			mBoardFadeOutCounter = 200;
		}
	}
	else if (theChar == _S('8'))
	{
		mApp->mEasyPlantingCheat = !mApp->mEasyPlantingCheat;
	}
	else if (theChar == _S('7'))
	{
		mApp->ToggleSlowMo();
	}
	else if (theChar == _S('6'))
	{
		mApp->ToggleFastMo();
	}
	else if (theChar == _S('z'))
	{
		mDebugTextMode = (DebugTextMode)((int)mDebugTextMode + 1);
		if (mDebugTextMode > DebugTextMode::DEBUG_TEXT_COLLISION)
		{
			mDebugTextMode = DebugTextMode::DEBUG_TEXT_NONE;
		}
	}


	if (mApp->mGameScene != GameScenes::SCENE_PLAYING)
	{
		return;
	}

	Zombie* aBossZombie = GetBossZombie();
	if (aBossZombie && !aBossZombie->IsDeadOrDying())
	{

		if (theChar == _S('b'))
		{
			aBossZombie->mBossBungeeCounter = 0;
			return;
		}
		if (theChar == _S('u'))
		{
			aBossZombie->mSummonCounter = 0;
			return;
		}
		if (theChar == _S('s'))
		{
			aBossZombie->mBossStompCounter = 0;
			return;
		}
		if (theChar == _S('r'))
		{
			aBossZombie->BossRVAttack();
			return;
		}
		if (theChar == _S('h'))
		{
			aBossZombie->mBossHeadCounter = 0;
			return;
		}
		if (theChar == _S('d'))
		{
			aBossZombie->TakeDamage(10000, 0U);
			return;
		}
	}


	if (mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_WAR_AND_PEAS || mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_WAR_AND_PEAS_2)
	{
		if (theChar == _S('w'))
		{
			AddZombie(ZombieType::ZOMBIE_WALLNUT_HEAD, Zombie::ZOMBIE_WAVE_DEBUG);
			return;
		}
		if (theChar == _S('t'))
		{
			AddZombie(ZombieType::ZOMBIE_TALLNUT_HEAD, Zombie::ZOMBIE_WAVE_DEBUG);
			return;
		}
		if (theChar == _S('j'))
		{
			AddZombie(ZombieType::ZOMBIE_JALAPENO_HEAD, Zombie::ZOMBIE_WAVE_DEBUG);
			return;
		}
		if (theChar == _S('g'))
		{
			AddZombie(ZombieType::ZOMBIE_GATLING_HEAD, Zombie::ZOMBIE_WAVE_DEBUG);
			return;
		}
		if (theChar == _S('s'))
		{
			AddZombie(ZombieType::ZOMBIE_SQUASH_HEAD, Zombie::ZOMBIE_WAVE_DEBUG);
			return;
		}
	}

	if (theChar == _S('q') && mApp->IsSurvivalEndless(mApp->mGameMode))  // 原为 if (theChar == 'q') { if (IsSurvivalEndless) … else if (IsIZombieLevel()) … else … return; }。测试版：比 'q' 和调用 IsSurvivalEndless 同一行；三支都没有 return（后面只比 theChar，编译器直接跳到函数尾，下面各键同）
	{
		mApp->mEasyPlantingCheat = true;
		for (int y = 0; y < MAX_GRIDSIZEY; y++)  // 原为 y < MAX_GRID_SIZE_X、x < MAX_GRID_SIZE_Y（上下界对调）。测试版 41E8B0：内层 cmp ebp,9、外层 cmp edi,6
		{
			for (int x = 0; x < GRIDSIZEX; x++)
			{
				if (CanPlantAt(x, y, SeedType::SEED_LILYPAD) == PlantingReason::PLANTING_OK)
				{
					AddPlant(x, y, SeedType::SEED_LILYPAD, SeedType::SEED_NONE);
				}

				if (CanPlantAt(x, y, SeedType::SEED_PUMPKINSHELL) == PlantingReason::PLANTING_OK)
				{
					if (x <= 6 || IsPoolSquare(x, y))
						AddPlant(x, y, SeedType::SEED_PUMPKINSHELL, SeedType::SEED_NONE);
				}

				if (CanPlantAt(x, y, SeedType::SEED_GATLINGPEA) != PlantingReason::PLANTING_OK)  // 原为 == PLANTING_OK 包住下面整段。测试版行号（10041→10046、10064→10070）少一层大括号
					continue;



				if (x < 5)
				{
					AddPlant(x, y, SeedType::SEED_GATLINGPEA, SeedType::SEED_NONE);
				}
				else if (x == 5)
				{
					AddPlant(x, y, SeedType::SEED_TORCHWOOD, SeedType::SEED_NONE);
				}
				else if (x == 6)
				{
					AddPlant(x, y, SeedType::SEED_SPLITPEA, SeedType::SEED_NONE);
				}
				else if (y == 2 || y == 3)
				{
					AddPlant(x, y, SeedType::SEED_GLOOMSHROOM, SeedType::SEED_NONE);

					if (CanPlantAt(x, y, SeedType::SEED_INSTANT_COFFEE) == PlantingReason::PLANTING_OK)
					{
						AddPlant(x, y, SeedType::SEED_INSTANT_COFFEE, SeedType::SEED_NONE);
					}
				}
			}
		}
	}
	else if (theChar == _S('q') && mApp->IsIZombieLevel())
	{
		mApp->mEasyPlantingCheat = true;
		if (mApp->IsIZombieLevel())  // 测试版 41E8B0 在这里再调用一次 IsIZombieLevel（不成立就结束）
		{
			for (int i = 0; i < 5; i++)
			{
				mChallenge->IZombiePlaceZombie(ZombieType::ZOMBIE_FOOTBALL, 6, i);
			}
		}
	}
	else if (theChar == _S('q'))
	{

		mApp->mEasyPlantingCheat = true;

		for (int y = 0; y < MAX_GRIDSIZEY; ++y)
		{
			for (int x = 0; x < GRIDSIZEX; ++x)
			{
				if (StageHasRoof() && CanPlantAt(x, y, SeedType::SEED_FLOWERPOT) == PlantingReason::PLANTING_OK)
				{
					AddPlant(x, y, SeedType::SEED_FLOWERPOT, SeedType::SEED_NONE);
				}
				if (CanPlantAt(x, y, SeedType::SEED_LILYPAD) == PlantingReason::PLANTING_OK)
				{
					AddPlant(x, y, SeedType::SEED_LILYPAD, SeedType::SEED_NONE);
				}
				if (CanPlantAt(x, y, SeedType::SEED_THREEPEATER) == PlantingReason::PLANTING_OK)
				{
					AddPlant(x, y, SeedType::SEED_THREEPEATER, SeedType::SEED_NONE);
				}
			}
		}

		if (!mChallenge->UpdateZombieSpawning())
		{
			int aWavesRemaining = min(mNumWaves - mCurrentWave, 20);
			for (int i = 0; i < aWavesRemaining; i++)  // 原为 while (aWavesRemaining) { SpawnZombieWave(); aWavesRemaining--; }。测试版 41E8B0：test eax,eax / jle，递减没有行号
			{
				SpawnZombieWave();
			}
		}

		if (mApp->IsScaryPotterLevel())
		{
			for (GridItem* aGridItem = NULL; IterateGridItems(aGridItem); )
			{
				if (aGridItem->mGridItemType == GridItemType::GRIDITEM_SCARY_POT)
				{
					mChallenge->ScaryPotterOpenPot(aGridItem);
				}
			}
		}
	}
	if (theChar == _S('O'))
	{
		mApp->mEasyPlantingCheat = true;
		for (int y = 0; y < MAX_GRIDSIZEY; y++)
		{
			for (int x = 0; x < 3; x++)
			{
				if (CanPlantAt(x, y, SeedType::SEED_FLOWERPOT) == PlantingReason::PLANTING_OK)
				{
					AddPlant(x, y, SeedType::SEED_FLOWERPOT, SeedType::SEED_NONE);
				}
			}
		}
	}
	if (theChar == _S('?') || theChar == _S('/'))
	{
		if (mHugeWaveCountDown > 0)
		{

			mHugeWaveCountDown = 1;
		}
		else
		{

			mZombieCountDown = 6;
		}
		return;
	}



	if (theChar == _S('b'))  // 原为一串各自以 return; 结尾的 if。测试版每键只占 4 行（if、{、一句、}）：else if 串、没有 return（'R' 之后的 else if 是原有的）；机器码相同
	{
		AddZombie(ZombieType::ZOMBIE_BUNGEE, Zombie::ZOMBIE_WAVE_DEBUG);
	}
	else if (theChar == _S('o'))
	{
		AddZombie(ZombieType::ZOMBIE_FOOTBALL, Zombie::ZOMBIE_WAVE_DEBUG);
	}
	else if (theChar == _S('s'))
	{
		AddZombie(ZombieType::ZOMBIE_DOOR, Zombie::ZOMBIE_WAVE_DEBUG);
	}
	else if (theChar == _S('L'))
	{
		AddZombie(ZombieType::ZOMBIE_LADDER, Zombie::ZOMBIE_WAVE_DEBUG);
	}
	else if (theChar == _S('y'))
	{
		AddZombie(ZombieType::ZOMBIE_YETI, Zombie::ZOMBIE_WAVE_DEBUG);
	}
	else if (theChar == _S('a'))
	{
		AddZombie(ZombieType::ZOMBIE_FLAG, Zombie::ZOMBIE_WAVE_DEBUG);
	}
	else if (theChar == _S('w'))
	{
		AddZombie(ZombieType::ZOMBIE_NEWSPAPER, Zombie::ZOMBIE_WAVE_DEBUG);
	}
	else if (theChar == _S('F'))
	{
		AddZombie(ZombieType::ZOMBIE_BALLOON, Zombie::ZOMBIE_WAVE_DEBUG);
	}
	else if (theChar == _S('n'))
	{
		if (StageHasPool())
		{
			AddZombie(ZombieType::ZOMBIE_SNORKEL, Zombie::ZOMBIE_WAVE_DEBUG);
		}
	}
	else if (theChar == _S('c'))
	{
		AddZombie(ZombieType::ZOMBIE_TRAFFIC_CONE, Zombie::ZOMBIE_WAVE_DEBUG);
	}
	else if (theChar == _S('m'))
	{
		AddZombie(ZombieType::ZOMBIE_DANCER, Zombie::ZOMBIE_WAVE_DEBUG);
	}
	else if (theChar == _S('h'))
	{
		AddZombie(ZombieType::ZOMBIE_PAIL, Zombie::ZOMBIE_WAVE_DEBUG);
	}
	else if (theChar == _S('D'))
	{
		AddZombie(ZombieType::ZOMBIE_DIGGER, Zombie::ZOMBIE_WAVE_DEBUG);
	}
	else if (theChar == _S('p'))
	{
		AddZombie(ZombieType::ZOMBIE_POLEVAULTER, Zombie::ZOMBIE_WAVE_DEBUG);
	}
	else if (theChar == _S('P'))
	{
		AddZombie(ZombieType::ZOMBIE_POGO, Zombie::ZOMBIE_WAVE_DEBUG);
	}
	else if (theChar == _S('R'))
	{
		if (StageHasPool())
		{
			AddZombie(ZombieType::ZOMBIE_DOLPHIN_RIDER, Zombie::ZOMBIE_WAVE_DEBUG);
		}
	}
	else if(theChar == _S('j'))
	{
		AddZombie(ZombieType::ZOMBIE_JACK_IN_THE_BOX, Zombie::ZOMBIE_WAVE_DEBUG);
	}




	if (theChar == _S('g'))
	{
		AddZombie(ZombieType::ZOMBIE_GARGANTUAR, Zombie::ZOMBIE_WAVE_DEBUG);
	}
	else if (theChar == _S('G'))
	{
		AddZombie(ZombieType::ZOMBIE_REDEYE_GARGANTUAR, Zombie::ZOMBIE_WAVE_DEBUG);
	}
	else if (theChar == _S('i'))
	{
		AddZombie(ZombieType::ZOMBIE_ZAMBONI, Zombie::ZOMBIE_WAVE_DEBUG);
	}
	else if (theChar == _S('C'))
	{
		AddZombie(ZombieType::ZOMBIE_CATAPULT, Zombie::ZOMBIE_WAVE_DEBUG);
	}
	else if (theChar == _S('1'))
	{
		Plant* aPlant = GetTopPlantAt(0, 0, PlantPriority::TOPPLANT_ANY);
		if (aPlant)
		{
			aPlant->Die();
			mChallenge->ZombieAtePlant(NULL, aPlant);
			return;
		}
	}
	//if (theChar == _S('H')  // 上游把这段注释写在 'h' 和 'D' 之间；测试版那里没有空行，这里（10260～10274）有
	//{
	//	AddZombie(ZombieType::ZOMBIE_PAIL, Zombie::ZOMBIE_WAVE_DEBUG);
	//	AddZombie(ZombieType::ZOMBIE_PAIL, Zombie::ZOMBIE_WAVE_DEBUG);
	//	AddZombie(ZombieType::ZOMBIE_PAIL, Zombie::ZOMBIE_WAVE_DEBUG);
	//	AddZombie(ZombieType::ZOMBIE_PAIL, Zombie::ZOMBIE_WAVE_DEBUG);
	//	AddZombie(ZombieType::ZOMBIE_PAIL, Zombie::ZOMBIE_WAVE_DEBUG);
	//	return;
	//}






	if (theChar == _S('B'))  // 'B'～'M' 同上（上游的各键以 return; 结尾）
	{
		mFogBlownCountDown = 2200;
	}
	else if (theChar == _S('t'))
	{
		if (!CanAddBobSled())
		{
			int aRow = Rand(5);
			int aPos = 400;

			if (StageHasPool())
			{

				aRow = Rand(2);
			}
			else if (StageHasRoof())
			{
				aPos = 500;
			}

			mIceTimer[aRow] = 3000;
			mIceMinX[aRow] = aPos;
		}

		AddZombie(ZombieType::ZOMBIE_BOBSLED, Zombie::ZOMBIE_WAVE_DEBUG);
	}
	else if (theChar == _S('r'))
	{
		SpawnZombiesFromGraves();
	}
	else if (theChar == _S('0'))
	{
		AddSunMoney(100);
		mApp->PlaySample(SOUND_BUTTONCLICK);
	}
	else if (theChar == _S('9'))
	{
		AddSunMoney(999999);
		mApp->PlaySample(SOUND_BUTTONCLICK);
	}
	else if (theChar == _S('$'))
	{
		mApp->mPlayerInfo->AddCoins(100);
		mApp->PlaySample(SOUND_BUTTONCLICK);
		ShowCoinBank();
	}
	else if (theChar == _S('-'))
	{
		mSunMoney -= 100;

		if (mSunMoney < 0)  // 原为 { mSunMoney = 0; }（测试版 10326、10327 两句相连）
			mSunMoney = 0;
	}
	else if (theChar == _S('%'))
	{
		mApp->SwitchScreenMode(mApp->mIsWindowed, !mApp->Is3DAccelerated(), false);
	}
	else if (theChar == _S('M'))
	{
		mApp->mMusic->mBurstOverride = mApp->mMusic->mBurstOverride == 1 ? 2 : 1;  // 原为 mBurstOverride -= 2 - (mBurstOverride != 1)。测试版 41E8B0：sub 1 / neg / sbb / add 2（1 和 2 之间切换）
	}















	if (theChar == _S('\3') && mApp->mCtrlDown && mApp->mTodCheatKeys)
	{

		TodCrash();  // 后面原有 if (mHugeWaveCountDown > 0) … else …（和 '?' 键同一段）。TodCrash 不会返回，测试版在 10355 行之后只到 10357 行的 }，机器码相同
	}
}





// 以下三个函数上游写在 Board.h 的类别里（{ ; }）。证据＝测试版 PDB：Board.obj 的符号串里依次有
//        Board::ButtonMouseEnter（行号 10360～10369）、ButtonMouseLeave（10372～10380）、ButtonPress（10383～10391）、AddSunMoney（10394～10401），
//        照行号接在 KeyChar（9585～10357）之后＝定义写在 Board.cpp。测试版这三个函数的大括号之间
//        各有 7～8 行没有产生指令的内容（看不出是什么）；原版和测试版都把它们和别的 ret 4 空函数合并成一份
void Board::ButtonMouseEnter(int theId)
{
}








void Board::ButtonMouseLeave(int theId)
{
}








void Board::ButtonPress(int theId)
{
}

void Board::AddSunMoney(int theAmount)  //0x41B960
{
	mSunMoney += theAmount;

	if (mSunMoney > 9990)
	{
		mSunMoney = 9990;
	}
}

int Board::CountSunBeingCollected()  //0x41B980
{
	int aCount = 0;
	for (Coin* aCoin = NULL; IterateCoins(aCoin); )
	{
		if (aCoin->mIsBeingCollected && aCoin->IsSun())
		{
			aCount += aCoin->GetSunValue();
		}
	}

	return aCount;
}

int Board::CountCoinsBeingCollected()  //0x41B9F0
{
	int aCount = 0;
	for (Coin* aCoin = NULL; IterateCoins(aCoin); )
	{
		if (aCoin->mIsBeingCollected && aCoin->IsMoney())
		{
			aCount += aCoin->GetCoinValue(aCoin->mType);
		}
	}

	return aCount;
}

bool Board::TakeSunMoney(int theAmount)  //0x41BA60
{
	if (CanTakeSunMoney(theAmount))
	{
		mSunMoney -= theAmount;
		return true;
	}


	mApp->PlaySample(Sexy::SOUND_BUZZER);
	mOutOfMoneyCounter = 70;
	return false;

}

bool Board::CanTakeSunMoney(int theAmount)  //0x41BAB0
{
	if (theAmount <= mSunMoney + CountSunBeingCollected())
		return true;
	return false;





}

void Board::ProcessDeleteQueue()  //0x41BAD0
{
	for (Plant* aPlant = NULL; mPlants.IterateNext(aPlant); )
	{
		if (aPlant->mDead)
		{
			mPlants.DataArrayFree(aPlant);
		}
	}
	for (Zombie* aZombie = NULL; mZombies.IterateNext(aZombie); )
	{
		if (aZombie->mDead)
		{
			mZombies.DataArrayFree(aZombie);
		}
	}
	for (Projectile* aProjectile = NULL; mProjectiles.IterateNext(aProjectile); )
	{
		if (aProjectile->mDead)
		{
			mProjectiles.DataArrayFree(aProjectile);
		}
	}
	for (Coin* aCoin = NULL; mCoins.IterateNext(aCoin); )
	{
		if (aCoin->mDead)
		{
			mCoins.DataArrayFree(aCoin);
		}
	}
	for (LawnMower* aLawnMower = NULL; mLawnMowers.IterateNext(aLawnMower); )
	{
		if (aLawnMower->mDead)
		{
			mLawnMowers.DataArrayFree(aLawnMower);
		}
	}
	for (GridItem* aGridItem = NULL; mGridItems.IterateNext(aGridItem); )
	{
		if (aGridItem->mDead)
		{
			mGridItems.DataArrayFree(aGridItem);
		}
	}
}

















//0x41BE50
bool Board::HasConveyorBeltSeedBank()
{
	if (mApp->IsFinalBossLevel() ||
		mApp->IsMiniBossLevel() ||
		mApp->IsShovelLevel() || 
		mApp->IsWallnutBowlingLevel() ||
		mApp->IsLittleTroubleLevel() || 
		mApp->IsStormyNightLevel() || 
		mApp->IsBungeeBlitzLevel() || 
		mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_PORTAL_COMBAT || 
		mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_COLUMN || 
		mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_INVISIGHOUL)
	{
		return true;
	}

	return false;
}

int Board::GetNumSeedsInBank()  //0x41BEE0
{
	if (mApp->IsScaryPotterLevel())
	{
		return 1;
	}

	if (mApp->IsWhackAZombieLevel())
	{
		return 3;
	}

	if (mApp->IsChallengeWithoutSeedBank())
	{
		return 0;
	}

	if (HasConveyorBeltSeedBank())
	{
		return 10;
	}

	if (mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_ICE)
	{
		return 6;
	}


	if (mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_BEGHOULED || mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_BEGHOULED_TWIST)
	{
		return 0;
	}

	if (mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_ZOMBIQUARIUM)
	{
		return 2;
	}
	if (mApp->mGameMode == GameMode::GAMEMODE_PUZZLE_I_ZOMBIE_1 || mApp->mGameMode == GameMode::GAMEMODE_PUZZLE_I_ZOMBIE_2 ||



		mApp->mGameMode == GameMode::GAMEMODE_PUZZLE_I_ZOMBIE_3 || mApp->mGameMode == GameMode::GAMEMODE_PUZZLE_I_ZOMBIE_4)
	{
		return 3;
	}
	if (mApp->mGameMode == GameMode::GAMEMODE_PUZZLE_I_ZOMBIE_5 || mApp->mGameMode == GameMode::GAMEMODE_PUZZLE_I_ZOMBIE_6 ||


		mApp->mGameMode == GameMode::GAMEMODE_PUZZLE_I_ZOMBIE_7)
	{
		return 4;
	}

	if (mApp->mGameMode == GameMode::GAMEMODE_PUZZLE_I_ZOMBIE_8)
	{
		return 6;
	}

	if (mApp->mGameMode == GameMode::GAMEMODE_PUZZLE_I_ZOMBIE_9)
	{
		return 8;
	}

	if (mApp->mGameMode == GameMode::GAMEMODE_PUZZLE_I_ZOMBIE_ENDLESS)
	{
		return 9;
	}
	// [1051] 上游排在传送带判断之后、冰关判断之前。原版在 I, Zombie 无尽之后才判断：41BFBE cmp eax,46h / 41BFCC call IsSlotMachineLevel / jne 41BF32（返回 3）。
	if (mApp->IsSlotMachineLevel())  //        老虎机关卡与上面各个模式互不重叠，次序不影响结果
	{
		return 3;
	}

	int aNumSeeds = mApp->mPlayerInfo->mPurchases[(int)StoreItem::STORE_ITEM_PACKET_UPGRADE] + 6;
	int aSeedsAvailable = mApp->GetSeedsAvailable();
	// [1051] 原为 return min(aNumSeeds, aSeedsAvailable);。原版 41BFEF cmp eax,esi / jge / mov esi,eax / 41BFF5 mov eax,esi：
	if (aSeedsAvailable < aNumSeeds)  //        可用的卡片数比较少时才改写 aNumSeeds，最后回传 aNumSeeds（两个都是 int，结果相同）
	{

		aNumSeeds = aSeedsAvailable;
	}

	return aNumSeeds;
}
bool Board::StageIsNight()  //0x41C010
{
	if (
		mBackground == BackgroundType::BACKGROUND_2_NIGHT || 
		mBackground == BackgroundType::BACKGROUND_4_FOG || 
		mBackground == BackgroundType::BACKGROUND_6_BOSS ||
		mBackground == BackgroundType::BACKGROUND_MUSHROOM_GARDEN || 
		mBackground == BackgroundType::BACKGROUND_ZOMBIQUARIUM)
	{
		return true;
	}


	return false;

}

bool Board::StageHasGraveStones()  //0x41C040
{
	if (mApp->IsWallnutBowlingLevel() ||
		mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_POGO_PARTY ||
		mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_BEGHOULED ||
		mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_BEGHOULED_TWIST ||
		mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_PORTAL_COMBAT ||
		mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_LAST_STAND ||
		mApp->IsIZombieLevel() ||
		mApp->IsScaryPotterLevel())
	{
		return false;
	}

	if (mBackground == BackgroundType::BACKGROUND_2_NIGHT)
		return true;
	return false;





}

// 次序照测试版 Board.cpp 的行号表与符号次序：StageHasPool、StageHasRoof、StageHas6Rows（上游是 StageHasRoof、StageHasPool、StageHas6Rows）
bool Board::StageHasPool()  // 说明见档尾（Board::StageHasPool）
{
	if ((mBackground == BackgroundType::BACKGROUND_3_POOL || mBackground == BackgroundType::BACKGROUND_4_FOG))
	{
		return true;
	}


	return false;

}

//0x41C0B0
bool Board::StageHasRoof()
{
	if ((mBackground == BackgroundType::BACKGROUND_5_ROOF || mBackground == BackgroundType::BACKGROUND_6_BOSS))
	{
		return true;
	}


	return false;

}

//0x41C0D0
bool Board::StageHas6Rows()
{
	if ((mBackground == BackgroundType::BACKGROUND_3_POOL || mBackground == BackgroundType::BACKGROUND_4_FOG))
	{
		return true;
	}


	return false;

}

bool Board::StageHasZombieWalkInFromRight()  //0x41C0F0
{
	if (mApp->IsWhackAZombieLevel() ||
		mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_ICE ||
		mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_ZEN_GARDEN ||
		mApp->mGameMode == GameMode::GAMEMODE_TREE_OF_WISDOM ||
		mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_ZOMBIQUARIUM ||
		mApp->IsFinalBossLevel() ||
		mApp->IsIZombieLevel() ||
		mApp->IsSquirrelLevel() ||
		mApp->IsScaryPotterLevel())
	{
		return false;
	}


	return true;

}

bool Board::StageHasFog()  //0x41C170
{
	// [1051] 原为一句 return !A && !B && C;。原版最后一个比较是 cmp; sete al; ret（0x41C1A3），前两个条件另外跳到共用的 xor al,al; ret
	if (mApp->IsStormyNightLevel() || mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_INVISIGHOUL)
	{
		return false;
	}
	if (mBackground == BackgroundType::BACKGROUND_4_FOG)
		return true;
	return false;





}

int Board::LeftFogColumn()  //0x41C1C0
{
	if (mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_AIR_RAID)
	{
		return 6;
	}
	if (!mApp->IsAdventureMode())
	{
		return 5;
	}
	if (mLevel == 31)
	{
		return 6;
	}
	if (mLevel >= 32 && mLevel <= 36)
	{
		return 5;
	}
	if (mLevel >= 37 && mLevel <= 40)
	{
		return 4;
	}


	TOD_ASSERT();

}

int Board::GetSeedPacketPositionX(int theIndex)  //0x41C210
{
	int aNumPackets = mSeedBank->mNumPackets;  // 说明见档尾（Board::GetSeedPacketPositionX）

	if (mApp->IsSlotMachineLevel())
	{
		return theIndex * 59 + 247;
	}
	if (HasConveyorBeltSeedBank())
	{
		return theIndex * 50 + 91;
	}
	if (aNumPackets <= 6)
	{
		return theIndex * 59 + 85;
	}
	else if (aNumPackets == 7)
	{
		return theIndex * 59 + 85;
	}
	else if (aNumPackets == 8)
	{
		return theIndex * 54 + 81;
	}
	else if (aNumPackets == 9)
	{
		return theIndex * 52 + 80;
	}
	else
	{
		return theIndex * 51 + 79;
	}
}

int Board::GetSeedBankExtraWidth()  //0x41C290
{
	int aNumPackets = mSeedBank->mNumPackets;

	if (aNumPackets <= 6)
	{
		return 0;
	}
	else if (aNumPackets == 7)
	{
		return 60;
	}
	else if (aNumPackets == 8)
	{
		return 76;
	}
	else if (aNumPackets == 9)
	{
		return 112;
	}
	else
	{
		return 153;
	}
}

int Board::PlantingPixelToGridX(int theX, int theY, SeedType theSeedType)  //0x41C2D0
{
	int aY = theY;

	OffsetYForPlanting(aY, theSeedType);

	return PixelToGridX(theX, aY);
}

int Board::PlantingPixelToGridY(int theX, int theY, SeedType theSeedType)  //0x41C320
{
	int aY = theY;

	OffsetYForPlanting(aY, theSeedType);

	if (theSeedType == SeedType::SEED_INSTANT_COFFEE)  // [1051] 原为先算 aGridY 再判断咖啡豆。原版 41C35F cmp eax,23h / jne 41C499：判断在前；咖啡豆那一支 41C372 PixelToGridX、 41C37F PixelToGridY 依序调用；其余情况在 41C4A3 另外 call PixelToGridY 再回传
	{
		int aGridX = PixelToGridX(theX, aY);
		int aGridY = PixelToGridY(theX, aY);

		Plant* aPlant = GetTopPlantAt(aGridX, aGridY, PlantPriority::TOPPLANT_ONLY_NORMAL_POSITION);

		if (aPlant && aPlant->mIsAsleep)
		{
			return aGridY;
		}

		// [1051] 原为 aGridYDown／aGridYUp 两个变量，各自先判断和 aGridY 不同才找植物。原版没有这两个判断（41C3ED、41C449 算完直接比格子范围），
		aGridY = PixelToGridY(theX, aY + 30);  // 三处 return 共用 41C3D0 mov eax,[esp+2Ch]：同一个变量。格子相同时找到的是刚才那株（没有睡），结果不变
		aPlant = GetTopPlantAt(aGridX, aGridY, PlantPriority::TOPPLANT_ONLY_NORMAL_POSITION);

		if (aPlant && aPlant->mIsAsleep)
		{
			return aGridY;
		}


		aGridY = PixelToGridY(theX, aY - 50);
		aPlant = GetTopPlantAt(aGridX, aGridY, PlantPriority::TOPPLANT_ONLY_NORMAL_POSITION);

		if (aPlant && aPlant->mIsAsleep)
		{
			return aGridY;
		}
	}

	return PixelToGridY(theX, aY);
}

void Board::OffsetYForPlanting(int& theY, SeedType theSeedType)  // 上游在 GetSeedBankExtraWidth 与 PlantingPixelToGridX 之间；测试版行号表在那里只空 2 行，放不下这 15 行。依据：测试版在 PlantingPixelToGridY 之后空 24 行，前面的 PlantingPixelToGridX、PlantingPixelToGridY 正是它仅有的两个呼叫端
{
	if (Plant::IsFlying(theSeedType) || theSeedType == SeedType::SEED_GRAVEBUSTER)
	{
		theY += 15;
	}
	if (theSeedType == SeedType::SEED_SPIKEWEED || theSeedType == SeedType::SEED_SPIKEROCK)
	{
		theY -= 15;
	}
	if (mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_ZEN_GARDEN && mBackground == BackgroundType::BACKGROUND_GREENHOUSE)
	{
		theY -= 25;
	}
}






//0x41C4C0
int Board::PixelToGridX(int theX, int theY)
{
	if (mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_ZEN_GARDEN)
	{
		if (mBackground == BackgroundType::BACKGROUND_MUSHROOM_GARDEN ||
			mBackground == BackgroundType::BACKGROUND_ZOMBIQUARIUM ||
			mBackground == BackgroundType::BACKGROUND_GREENHOUSE)
		{
			return mApp->mZenGarden->PixelToGridX(theX, theY);
		}
	}

	if (theX < LAWN_XMIN)
	{
		return -1;
	}

	return ClampInt((theX - LAWN_XMIN) / 80, 0, GRIDSIZEX - 1);
}

int Board::PixelToGridXKeepOnBoard(int theX, int theY)  //0x41C530
{
	return max(PixelToGridX(theX, theY), 0);  // [1051] 原为先存进 aGridX。原版调用了两次 PixelToGridX（0x41C537、0x41C544）：max 宏把参数求值两次
}


//0x41C550
int Board::PixelToGridY(int theX, int theY)
{
	if (mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_ZEN_GARDEN)
	{
		if (mBackground == BackgroundType::BACKGROUND_MUSHROOM_GARDEN ||  // [1051] 原为 GREENHOUSE || MUSHROOM_GARDEN || ZOMBIQUARIUM。原版 41C56B cmp edx,6 / je / cmp edx,8 / je / cmp edx,7 / jne（同 GridToPixelX 的次序）
			mBackground == BackgroundType::BACKGROUND_ZOMBIQUARIUM ||
			mBackground == BackgroundType::BACKGROUND_GREENHOUSE)
		{
			return mApp->mZenGarden->PixelToGridY(theX, theY);
		}
	}

	int aGridX = PixelToGridX(theX, theY);
	if (aGridX == -1 || theY < LAWN_YMIN)
	{
		return -1;
	}

	if (StageHasRoof())
	{
		int aRoofOffset = 0;  // 说明见档尾（Board::PixelToGridY）

		if (aGridX < 5)
		{
			aRoofOffset = (4 - aGridX) * ROOF_SLOPE_PER_ROW;
		}

		return ClampInt((theY - aRoofOffset - LAWN_YMIN) / 85, 0, MAX_GRIDSIZEY - 2);
	}
	else if (StageHasPool())
	{
		return ClampInt((theY - LAWN_YMIN) / 85, 0, MAX_GRIDSIZEY - 1);
	}
	else
	{
		return ClampInt((theY - LAWN_YMIN) / 100, 0, MAX_GRIDSIZEY - 2);
	}
}

int Board::PixelToGridYKeepOnBoard(int theX, int theY)  //0x41C650
{
	int aX = max(theX, 40);  // [1051] 下限原为 80。[1051] 原为先存进 aGridY；原版调用了两次 PixelToGridY（41C663 call、41C673 jmp）：max 宏把参数求值两次。 [1051] X 的下限只算一次、先存起来（41C653 cmp esi,28h / jg / mov esi,28h，两次调用都用 esi）；写在同一个运算式里时会算两遍
	return max(PixelToGridY(aX, theY), 0);
}

int Board::GridToPixelX(int theGridX, int theGridY)  //0x41C680
{
	TOD_ASSERT(theGridX >= 0 && theGridX < GRIDSIZEX);
	TOD_ASSERT(theGridY >= 0 && theGridY < MAX_GRIDSIZEY);

	if (mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_ZEN_GARDEN)
	{
		if (mBackground == BackgroundType::BACKGROUND_MUSHROOM_GARDEN ||
			mBackground == BackgroundType::BACKGROUND_ZOMBIQUARIUM ||
			mBackground == BackgroundType::BACKGROUND_GREENHOUSE)
		{
			return mApp->mZenGarden->GridToPixelX(theGridX, theGridY);
		}
	}

	return theGridX * 80 + LAWN_XMIN;
}

float Board::GetPosYBasedOnRow(float thePosX, int theRow)  //0x41C6C0
{
	if (StageHasRoof())
	{
		float aSlopeOffset = 0.0f;

		if (thePosX < 440.0f)
		{
			aSlopeOffset = (440.0f - thePosX) * 0.25f;
		}

		return GridToPixelY(8, theRow) + aSlopeOffset;
	}

	
	return GridToPixelY(0, theRow);

}

int Board::GridToPixelY(int theGridX, int theGridY)  //0x41C740
{
	TOD_ASSERT(theGridX >= 0 && theGridX < GRIDSIZEX);
	TOD_ASSERT(theGridY >= 0 && theGridY < MAX_GRIDSIZEY);

	if (mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_ZEN_GARDEN)
	{
		if (mBackground == BackgroundType::BACKGROUND_MUSHROOM_GARDEN ||
			mBackground == BackgroundType::BACKGROUND_ZOMBIQUARIUM ||
			mBackground == BackgroundType::BACKGROUND_GREENHOUSE)
		{
			return mApp->mZenGarden->GridToPixelY(theGridX, theGridY);
		}
	}


	int aY;
	if (StageHasRoof())
	{
		int aSlopeOffset = 0;  // [1051] 原版先把 aSlopeOffset 清零（0x41C78A xor eax,eax）再判断；最后减的 10 是浮点运算（0x41C7AC fild; fsub qword [10.0]; call __ftol2_sse）

		if (theGridX < 5)
		{
			aSlopeOffset = (5 - theGridX) * ROOF_SLOPE_PER_ROW;
		}

		aY = theGridY * 85 + aSlopeOffset + LAWN_YMIN - 10.0f;
	}
	else if (StageHasPool())
	{
		aY = theGridY * 85 + LAWN_YMIN;
	}
	else
	{
		aY = theGridY * 100 + LAWN_YMIN;
	}

	if (theGridX != -1)
	{
		if (mGridSquareType[theGridX][theGridY] == GridSquareType::GRIDSQUARE_HIGH_GROUND)
		{
			aY -= HIGH_GROUND_HEIGHT;
		}
	}

	return aY;
}

ZombieID Board::ZombieGetID(Zombie* theZombie)
{
	return (ZombieID)mZombies.DataArrayGetID(theZombie);
}

Zombie* Board::ZombieGet(ZombieID theZombieID)
{
	return mZombies.DataArrayGet((unsigned int)theZombieID);
}

Zombie* Board::ZombieTryToGet(ZombieID theZombieID)  //0x41C7F0
{
	return mZombies.DataArrayTryToGet((unsigned int)theZombieID);
}


//0x41C820
int GetRectOverlap(const Rect& rect1, const Rect& rect2)
{
	int xmax, rmin, rmax;

	if (rect1.mX < rect2.mX)
	{
		// [1051] 两支的顺序原为 rmin、rmax、xmax。原版第一支是 rmin、xmax、rmax（0x41C82F add eax,edx; mov edx,esi; add ecx,esi）
		rmin = rect1.mX + rect1.mWidth;
		xmax = rect2.mX;
		rmax = rect2.mX + rect2.mWidth;
	}
	else
	{

		rmin = rect2.mX + rect2.mWidth;
		xmax = rect1.mX;
		rmax = rect1.mX + rect1.mWidth;
	}

	if (rmin <= xmax)  // 说明见档尾（GetRectOverlap）


		return rmin - xmax;

	if (rmin <= rmax)


		return rmin - xmax;




	return rmax - xmax;

}

bool GetCircleRectOverlap(int theCircleX, int theCircleY, int theRadius, const Rect& theRect)  //0x41C850
{
	bool xOut = false;  // [1051] 上游在 dx、dy 之后宣告。原版 41C85E xor bl,bl 在 dx 归零之前
	int dx = 0;  // Բ������νϽ�һ���ݱߵĺ������
	int dy = 0;  // Բ������νϽ�һ����ߵ��������
	bool yOut = false;  // yOut 宣告在这里同上游（理由见档尾 GetCircleRectOverlap 的说明）；xOut 的宣告在 dx、dy 之前。（上游注释有乱码。按下面的判断，yOut、xOut 分别表示圆心的纵、横坐标是否超出矩形相应的范围，落在边界上不算超出。）

	if (theCircleX < theRect.mX)
	{
		xOut = true;
		dx = theRect.mX - theCircleX;
	}
	else if (theCircleX > theRect.mX + theRect.mWidth)
	{
		xOut = true;
		dx = theCircleX - theRect.mX - theRect.mWidth;
	}
	// [1051] 四种情况照上游。原版的机器码里只有 xOut 占暂存器（41C85E xor bl,bl），yOut 被编译器消掉（说明接档尾）。
	if (theCircleY < theRect.mY)  // 说明见档尾（GetCircleRectOverlap）
	{
		yOut = true;
		dy = theRect.mY - theCircleY;
	}
	else if (theCircleY > theRect.mY + theRect.mHeight)
	{
		yOut = true;
		dy = theCircleY - theRect.mY - theRect.mHeight;
	}

	if (!yOut && !xOut)  // [1051] 原为 if (!xOut && !yOut)（见档尾）。原版 41C8CA、41C8A2 xor eax,eax / cmp / setle al，41C8D6 xor ecx,ecx / setle cl / mov al,cl：三处都是 return 比较式（同上游）
	{

		return true;
	}
	else if (xOut && yOut)
	{
		//���Բ���ھ�����
		int aDistSquared = dx * dx + dy * dy;
		return aDistSquared <= theRadius * theRadius;
	}
	else if (xOut)
	{

		return dx <= theRadius;
	}
	else
	{

		return dy <= theRadius;
	}
}

void Board::ShakeBoard(int theShakeAmountX, int theShakeAmountY)
{
	mShakeCounter = BOARD_SHAKE_TIME;
	mShakeAmountX = theShakeAmountX;
	mShakeAmountY = theShakeAmountY;
}

bool Board::IterateZombies(Zombie*& theZombie)  //0x41C8F0
{
	while (mZombies.IterateNext(theZombie))
	{
		if (!theZombie->mDead)
		{
			return true;
		}
	}

	return false;
}

bool Board::IteratePlants(Plant*& thePlant)  //0x41C950
{
	while (mPlants.IterateNext(thePlant))
	{
		if (!thePlant->mDead)
		{
			return true;
		}
	}

	return false;
}

bool Board::IterateProjectiles(Projectile*& theProjectile)  //0x41C9B0
{
	while (mProjectiles.IterateNext(theProjectile))
	{
		if (!theProjectile->mDead)
		{
			return true;
		}
	}

	return false;
}

bool Board::IterateCoins(Coin*& theCoin)  //0x41CA10
{
	while (mCoins.IterateNext(theCoin))
	{
		if (!theCoin->mDead)
		{
			return true;
		}
	}

	return false;
}

bool Board::IterateLawnMowers(LawnMower*& theLawnMower)  //0x41CA70
{
	while (mLawnMowers.IterateNext(theLawnMower))
	{
		if (!theLawnMower->mDead)
		{
			return true;
		}
	}

	return false;
}

bool Board::IterateGridItems(GridItem*& theGridItem)  //0x41CAD0
{
	while (mGridItems.IterateNext(theGridItem))
	{
		if (!theGridItem->mDead)
		{
			return true;
		}
	}

	return false;
}

bool Board::IterateParticles(TodParticleSystem*& theParticle)  //0x41CB30
{
	while (mApp->mEffectSystem->mParticleHolder->mParticleSystems.IterateNext(theParticle))
	{
		if (!theParticle->mDead)
		{
			return true;
		}
	}

	return false;
}

bool Board::IterateReanimations(Reanimation*& theReanimation)
{
	while (mApp->mEffectSystem->mReanimationHolder->mReanimations.IterateNext(theReanimation))
	{
		if (!theReanimation->mDead)
		{
			return true;
		}
	}

	return false;
}

void Board::KillAllPlantsInRadius(int theX, int theY, int theRadius)  //0x41CBF0
{
	for (Plant* aPlant = NULL; IteratePlants(aPlant); )
	{
		Rect aPlantRect = aPlant->GetPlantRect();

		if (GetCircleRectOverlap(theX, theY, theRadius, aPlantRect))
		{
			mPlantsEaten++;
			aPlant->Die();
		}
	}
}

int Board::MakeRenderOrder(RenderLayer theRenderLayer, int theRow, int theLayerOffset)
{
	return theRow * (int)RenderLayer::RENDER_LAYER_ROW_OFFSET + theRenderLayer + theLayerOffset;
}

unsigned int Board::SeedNotRecommendedForLevel(SeedType theSeedType)  //0x41CC60
{
	unsigned int aNotRec = 0;

	if (Plant::IsNocturnal(theSeedType) && !StageIsNight())
	{
		SetBit(aNotRec, NotRecommend::NOT_RECOMMENDED_NOCTURNAL, true);
	}

	if (theSeedType == SeedType::SEED_INSTANT_COFFEE && StageIsNight())
	{
		SetBit(aNotRec, NotRecommend::NOT_RECOMMENDED_AT_NIGHT, true);
	}

	if (theSeedType == SeedType::SEED_GRAVEBUSTER && !StageHasGraveStones())
	{
		SetBit(aNotRec, NotRecommend::NOT_RECOMMENDED_NEEDS_GRAVES, true);
	}

	if (theSeedType == SeedType::SEED_PLANTERN && !StageHasFog())
	{
		SetBit(aNotRec, NotRecommend::NOT_RECOMMENDED_NEEDS_FOG, true);
	}

	if (theSeedType == SeedType::SEED_FLOWERPOT && !StageHasRoof())
	{
		SetBit(aNotRec, NotRecommend::NOT_RECOMMENDED_NEEDS_ROOF, true);
	}

	if (StageHasRoof())
	{
		if (theSeedType == SeedType::SEED_SPIKEWEED || theSeedType == SeedType::SEED_SPIKEROCK)
		{
			SetBit(aNotRec, NotRecommend::NOT_RECOMMENDED_ON_ROOF, true);
		}
	}

	if (!StageHasPool())
	{
		if (theSeedType == SeedType::SEED_LILYPAD || theSeedType == SeedType::SEED_TANGLEKELP || theSeedType == SeedType::SEED_SEASHROOM || theSeedType == SeedType::SEED_CATTAIL)
		{
			SetBit(aNotRec, NotRecommend::NOT_RECOMMENDED_NEEDS_POOL, true);
		}
	}















	return aNotRec;
}

int Board::CountCoinByType(CoinType theCoinType)  //0x41CD70
{
	int aCount = 0;

	for (Coin* aCoin = NULL; IterateCoins(aCoin); )
	{
		if (aCoin->mType == theCoinType)
		{
			aCount++;
		}
	}

	return aCount;
}

void Board::DropLootPiece(int thePosX, int thePosY, int theDropFactor)  //0x41CDB0
{
	// [1051] 原版第二个判断之前再算一次 IsFirstTimeAdventureMode（41CE30～41CE4D），两个 if 各自判断
	if (mApp->IsFirstTimeAdventureMode() && mLevel == 22 && mCurrentWave > 5 && !mApp->mPlayerInfo->mHasUnlockedMinigames && CountCoinByType(CoinType::COIN_PRESENT_MINIGAMES) == 0)
	{
		mApp->PlayFoley(FoleyType::FOLEY_SPAWN_SUN);  // [1051] 原为 FOLEY_ART_CHALLENGE、thePosX
		AddCoin(thePosX - 40, thePosY, CoinType::COIN_PRESENT_MINIGAMES, CoinMotion::COIN_MOTION_COIN);
		return;
	}
	if (mApp->IsFirstTimeAdventureMode() && mLevel == 36 && mCurrentWave > 5 && !mApp->mPlayerInfo->mHasUnlockedPuzzleMode && CountCoinByType(CoinType::COIN_PRESENT_PUZZLE_MODE) == 0)
	{
		mApp->PlayFoley(FoleyType::FOLEY_SPAWN_SUN);  // [1051]
		AddCoin(thePosX - 40, thePosY, CoinType::COIN_PRESENT_PUZZLE_MODE, CoinMotion::COIN_MOTION_COIN);
		return;
	}

	int aDropHit = Rand(30000);
	if (mApp->IsFirstTimeAdventureMode() && mLevel == 11 && !mDroppedFirstCoin && mCurrentWave > 5)
	{
		aDropHit = 1000;
	}
	if (mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_COLUMN)
	{
		aDropHit *= 5;
	}

	if (mApp->IsWhackAZombieLevel())
	{
		int aSunChanceMin = 2500;
		int aSunChanceMax = mSunMoney > 500 ? 2800 : mSunMoney > 350 ? 3100 : mSunMoney > 200 ? 3700 : 5000;
		if (aDropHit >= aSunChanceMin * theDropFactor && aDropHit < aSunChanceMax * theDropFactor)  // [1051] 上界原为 <=
		{
			mApp->PlayFoley(FoleyType::FOLEY_SPAWN_SUN);
			AddCoin(thePosX - 20, thePosY, CoinType::COIN_SUN, CoinMotion::COIN_MOTION_COIN);
			AddCoin(thePosX - 40, thePosY, CoinType::COIN_SUN, CoinMotion::COIN_MOTION_COIN);
			AddCoin(thePosX - 60, thePosY, CoinType::COIN_SUN, CoinMotion::COIN_MOTION_COIN);
			return;
		}
	}

	if (mTotalSpawnedWaves > 70)
		return;

	int aPottedPlantChance;
	if (!mApp->mZenGarden->CanDropPottedPlantLoot())
	{
		aPottedPlantChance = 0;
	}
	else if (mApp->IsAdventureMode() && !mApp->IsFirstTimeAdventureMode())
	{
		aPottedPlantChance = 24;
	}
	// [1051] 原为 aPottedPlantChance = IsSurvivalEndless(…) ? 3 : 12;（setbe / neg / sbb / and -9 / add 12）。
	//        原版 41D07C～41D08B add ecx,-0Bh / mov edx,4 / cmp edx,ecx / sbb / and 9 / add 3（if/else 各自赋值的形状）。结果相同
	// 测试版 41A4D0：11434（24 那一句）→ 11436 IsSurvivalEndless，中间只放得下一个 }：
	//        一条 else if 链，没有另外包一层 else { … }（逻辑相同）
	else if (mApp->IsSurvivalEndless(mApp->mGameMode))
	{
		aPottedPlantChance = 3;
	}
	else
	{
		aPottedPlantChance = 12;
	}

	int aChocolateChance = aPottedPlantChance;
	if (mApp->mZenGarden->CanDropChocolate())
	{
		if (mApp->IsAdventureMode() && !mApp->IsFirstTimeAdventureMode())
		{
			aChocolateChance = aPottedPlantChance + 72;
		}
		// [1051] 原为 aPottedPlantChance + (IsSurvivalEndless(…) ? 9 : 36)（setbe / sbb / and / add）。原版 41D0DC～41D0E7
		//        add edx,-0Bh / cmp edx,4 / lea ecx,[eax+9] / jbe / lea ecx,[eax+24h]（先设一个值再视条件改写）。结果相同
		// 测试版 41A4D0：11454（+72）→ 11456 IsSurvivalEndless、
		//        11458 lea ebx,[edi+9]、11462 lea ebx,[edi+24h]：else if 链的两支各自赋值（逻辑相同）
		else if (mApp->IsSurvivalEndless(mApp->mGameMode))
		{
			aChocolateChance = aPottedPlantChance + 9;
		}
		else
		{
			aChocolateChance = aPottedPlantChance + 36;
		}
	}

	int aDiamondChance = aChocolateChance + 14;
	int aGoldChance = aChocolateChance + 250;
	int aSilverChance = aChocolateChance + 2500;

	CoinType aCoinType;
	if (aDropHit < aPottedPlantChance * theDropFactor)
	{
		aCoinType = CoinType::COIN_PRESENT_PLANT;
	}
	else if (aDropHit < aChocolateChance * theDropFactor)
	{
		aCoinType = CoinType::COIN_CHOCOLATE;
	}
	else if (aDropHit < aDiamondChance * theDropFactor)
	{
		aCoinType = CoinType::COIN_DIAMOND;
	}
	else if (aDropHit < aGoldChance * theDropFactor)
	{
		aCoinType = CoinType::COIN_GOLD;
	}
	else if (aDropHit < aSilverChance * theDropFactor)
	{
		aCoinType = CoinType::COIN_SILVER;
	}
	else return;

	// [1051] 原为 aCoinType = mPurchases[…] < 1 ? COIN_GOLD : COIN_DIAMOND;（xor / setge / add 2）。
	//        原版 41D11C～41D12E cmp [ecx+214h],1 / mov ebx,3 / … / jge / mov ebx,2（先设 DIAMOND 再视条件改写）。结果相同
	// 原为写在钻石那一支里。原版 41D1D0～41D1F7 金币、银币两个判断排在函数后面，金币那一支 41D1DB jl 41D12E 跳进这里的 mov ebx,2
	//        （和这一句共用）；测试版 41A4D0 同（第 11480 行钻石的判断、11490 行银币、11497 行才是购买数、11500 行 COIN_GOLD）：
	//        判断写在整串 if 之后。结果相同（只有钻石那一支会是 COIN_DIAMOND）
	if (aCoinType == CoinType::COIN_DIAMOND && mApp->mPlayerInfo->mPurchases[StoreItem::STORE_ITEM_PACKET_UPGRADE] < 1)
	{
		aCoinType = CoinType::COIN_GOLD;
	}

	if (mApp->IsWallnutBowlingLevel() && Coin::IsMoney(aCoinType))
		return;

	if (mApp->IsFirstTimeAdventureMode() && mLevel == 11)
	{
		int aMoney = Coin::GetCoinValue(CoinType::COIN_GOLD) * mLawnMowers.mSize;
		int aCost = StoreScreen::GetItemCost(StoreItem::STORE_ITEM_PACKET_UPGRADE);
		aMoney += mApp->mPlayerInfo->mCoins + CountCoinsBeingCollected();
		if (Coin::GetCoinValue(aCoinType) + aMoney >= aCost)
		{
			return;
		}
	}

	mApp->PlayFoley(FoleyType::FOLEY_SPAWN_SUN);
	AddCoin(thePosX - 40, thePosY, aCoinType, CoinMotion::COIN_MOTION_COIN);
	mDroppedFirstCoin = true;
}



















//0x41D2C0
bool Board::CanDropLoot()
{
	// [1051] 原为 return !A && (!B || C); 一句。原版三个条件各自返回：
	//        41D2E1 je 41D2E6 / 41D2E3 xor al,al / ret（促销关或开场动画，棋盘没有隐藏时不掉东西）；41D2F3 jne 41D310、41D303 jg 41D310（不是第一轮冒险 -> mov al,1）；
	//        41D305 cmp [edx+5550h],0Bh / setge al / ret
	if (mCutScene->ShouldRunUpsellBoard())
		return false;

	if (mApp->IsFirstTimeAdventureMode())
	{
		if (mLevel >= 11)
			return true;
		return false;
	}
	return true;
}


//0x41D320
bool Board::BungeeIsTargetingCell(int theCol, int theRow)  // 名字照测试版 PDB：theGridX→theCol、theGridY→theRow
{
	for (Zombie* aZombie = NULL; IterateZombies(aZombie); )
	{
		if (aZombie->IsDeadOrDying())
		{
			continue;
		}

		if (aZombie->mZombieType != ZombieType::ZOMBIE_BUNGEE)
		{
			continue;
		}

		if (aZombie->mRow == theRow && aZombie->mTargetCol == theCol)
		{
			return true;
		}
	}

	return false;
}

Zombie* Board::GetBossZombie()  //0x41D390
{
	for (Zombie* aZombie = NULL; IterateZombies(aZombie); )
	{
		if (aZombie->mZombieType == ZombieType::ZOMBIE_BOSS)
		{
			return aZombie;
		}
	}

	return NULL;
}

Plant* Board::FindUmbrellaPlant(int theGridX, int theGridY)  //0x41D3D0
{
	for (Plant* aPlant = NULL; IteratePlants(aPlant); )
	{
		if (aPlant->mSeedType != SeedType::SEED_UMBRELLA)  // [1051] 原为 GridInRange(theGridX, theGridY, aPlant->mPlantCol, aPlant->mRow, 1, 1)；原版 41D415～41D435 是前一个范围通过了才读下一个值，内联的函数会先把引数求值、做不出来，所以写成四个比较（与 GridInRange 的函数体逐项等价）
		{
			continue;
		}

		if (aPlant->NotOnGround())
		{
			continue;
		}











		if (theGridX < aPlant->mPlantCol - 1 || theGridX > aPlant->mPlantCol + 1)
		{
			continue;
		}



		if (theGridY < aPlant->mRow - 1 || theGridY > aPlant->mRow + 1)
		{
			continue;
		}

		return aPlant;
	}

	return NULL;
}

void Board::DoFwoosh(int theRow)  //0x41D450
{
	for (int i = 0; i < NUM_FLAMES_IN_FWOOSH; i++)
	{
		Reanimation* aOriReanim = mApp->ReanimationTryToGet(mFwooshID[theRow][i]);
		if (aOriReanim)
		{
			aOriReanim->ReanimationDie();
		}

		float aPosX = 750.0f * i / 11.0f + 10.0f;
		float aPosY = GetPosYBasedOnRow(aPosX + 10.0f, theRow) - 10.0f;
		// 原为回圈之前的 int aRenderOrder = MakeRenderOrder(…);。测试版 40CA10 的 PDB 没有这个区域变量，值却放在堆叠上（40CA39 mov [esp+18h],eax，
		//        编译器从回圈里提出来的暂时值），mFwooshID 的指标留在暂存器（40CA3D lea ebx,…）；原版 41D475 mov [esp+1Ch],eax / 41D479 lea ebp,… 同：
		//        MakeRenderOrder 写在引数里。值相同
		Reanimation* aFwoosh = mApp->AddReanimation(aPosX, aPosY, MakeRenderOrder(RenderLayer::RENDER_LAYER_PARTICLE, theRow, 1), ReanimationType::REANIM_JALAPENO_FIRE);
		aFwoosh->SetFramesForLayer("anim_flame");
		aFwoosh->mLoopType = ReanimLoopType::REANIM_LOOP_FULL_LAST_FRAME;
		aFwoosh->mAnimRate *= RandRangeFloat(0.7f, 1.3f);  // 说明见档尾（Board::DoFwoosh）

		float aScale = RandRangeFloat(0.9f, 1.1f);
		float aFlip = 1.0f;  // [1051] 原为 ?:。原版 41D5C9 fld1 / fst [esp+14h] 在 call Rand 之前，41D5D6 jne / 41D5D8 才载入 -1.0，先设再改写。结果相同
		if (Rand(2) == 0)
		{
			aFlip = -1.0f;
		}

		aFwoosh->OverrideScale(aScale * aFlip, 1);

		mFwooshID[theRow][i] = mApp->ReanimationGetID(aFwoosh);
	}

	mFwooshCountDown = 100;
}

void Board::UpdateFwoosh()  //0x41D630
{
	if (mFwooshCountDown == 0)
		return;





	int aFwooshRemaining = TodAnimateCurve(50, 0, --mFwooshCountDown, 12, 0, TodCurves::CURVE_LINEAR);

	for (int aRow = 0; aRow < MAX_GRIDSIZEY; aRow++)
	{
		for (int i = 0; i < NUM_FLAMES_IN_FWOOSH - aFwooshRemaining; i++)
		{
			Reanimation* aFwoosh = mApp->ReanimationTryToGet(mFwooshID[aRow][i]);
			if (aFwoosh)
			{
				aFwoosh->SetFramesForLayer("anim_done");
				aFwoosh->mLoopType = ReanimLoopType::REANIM_PLAY_ONCE_FULL_LAST_FRAME;
				aFwoosh->mAnimRate = 15;
			}
			mFwooshID[aRow][i] = ReanimationID::REANIMATIONID_NULL;
		}
	}
}



























//0x41D730
void Board::UpdateGridItems()
{
	for (GridItem* aGridItem = NULL; IterateGridItems(aGridItem); )
	{
		if (mEnableGraveStones && aGridItem->mGridItemType == GridItemType::GRIDITEM_GRAVESTONE)
		{
			if (aGridItem->mGridItemCounter < 100)
			{
				aGridItem->mGridItemCounter++;
			}
		}

		if (aGridItem->mGridItemType == GridItemType::GRIDITEM_CRATER && mApp->mGameScene == GameScenes::SCENE_PLAYING)
		{
			if (aGridItem->mGridItemCounter > 0)
			{
				aGridItem->mGridItemCounter--;
			}

			if (aGridItem->mGridItemCounter == 0)
			{
				aGridItem->GridItemDie();
			}
		}

		aGridItem->Update();
	}
}

bool Board::PlantingRequirementsMet(SeedType theSeedType)  //0x41D7D0
{
	if (theSeedType == SeedType::SEED_GATLINGPEA && CountPlantByType(SeedType::SEED_REPEATER) == 0)  // 说明见档尾（Board::PlantingRequirementsMet）
	{
		return false;
	}
	else if (theSeedType == SeedType::SEED_WINTERMELON && CountPlantByType(SeedType::SEED_MELONPULT) == 0)
	{
		return false;
	}
	else if (theSeedType == SeedType::SEED_TWINSUNFLOWER && CountPlantByType(SeedType::SEED_SUNFLOWER) == 0)
	{
		return false;
	}
	else if (theSeedType == SeedType::SEED_SPIKEROCK && CountPlantByType(SeedType::SEED_SPIKEWEED) == 0)
	{
		return false;
	}
	else if (theSeedType == SeedType::SEED_COBCANNON && !HasValidCobCannonSpot())
	{
		return false;
	}
	else if (theSeedType == SeedType::SEED_GOLD_MAGNET && CountPlantByType(SeedType::SEED_MAGNETSHROOM) == 0)
	{
		return false;
	}
	else if (theSeedType == SeedType::SEED_GLOOMSHROOM && CountPlantByType(SeedType::SEED_FUMESHROOM) == 0)
	{
		return false;
	}
	else if (theSeedType == SeedType::SEED_CATTAIL && CountEmptyPotsOrLilies(SeedType::SEED_LILYPAD) == 0)
	{
		return false;
	}

	return true;
}

void Board::KillAllZombiesInRadius(int theRow, int theX, int theY, int theRadius, int theRowRange, bool theBurn, int theDamageRangeFlags)  //0x41D8A0
{
	for (Zombie* aZombie = NULL; IterateZombies(aZombie); )
	{
		if (!aZombie->EffectedByDamage(theDamageRangeFlags))
		{
			continue;
		}

		Rect aZombieRect = aZombie->GetZombieRect();

		int aRowDist = aZombie->mRow - theRow;

		if (aZombie->mZombieType == ZombieType::ZOMBIE_BOSS)
		{
			aRowDist = 0;
		}

		if (aRowDist > theRowRange || aRowDist < -theRowRange)
		{
			continue;
		}

		if (GetCircleRectOverlap(theX, theY, theRadius, aZombieRect))
		{
			if (theBurn)
			{
				aZombie->ApplyBurn();
			}
			else
			{
				aZombie->TakeDamage(1800, 18U);
			}
		}
	}

	int aGridX = PixelToGridXKeepOnBoard(theX, theY);
	int aGridY = PixelToGridYKeepOnBoard(theX, theY);

	for (GridItem* aGridItem = NULL; IterateGridItems(aGridItem); )
	{
		if (aGridItem->mGridItemType != GridItemType::GRIDITEM_LADDER)
		{
			continue;
		}

		int aDiffX = aGridItem->mGridX - aGridX;  // [1051] 原为 GridInRange(…, theRowRange, theRowRange)。原版 41D9CB～41D9EC 先算两个差（sub eax,[esp+14h]、sub ecx,ebx）， 再和 theRowRange、-theRowRange（41D9E0 neg edi）比较：和上面僵尸那一段同样的写法，不是内联的 GridInRange
		int aDiffY = aGridItem->mGridY - aGridY;

		if (aDiffX > theRowRange || aDiffX < -theRowRange || aDiffY > theRowRange || aDiffY < -theRowRange)
		{
			continue;
		}

		aGridItem->GridItemDie();
	}
}

int Board::GetNumWavesPerSurvivalStage()  //0x41DA10
{
	if (mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_LAST_STAND)  // [1051] 上游把前两个条件用 || 连在一个 if 里、后面是 else if。原版前两个条件各自返回 10：41DA1F jne 41DA27 / 41DA21 mov eax,0Ah / ret；41DA27 lea edx,[eax-1] / cmp edx,4 / 41DA2D jbe 41DA21
	{
		return 10;
	}
	if (mApp->IsSurvivalNormal(mApp->mGameMode))
	{
		return 10;
	}
	if (mApp->IsSurvivalHard(mApp->mGameMode))  // 说明见档尾（Board::GetNumWavesPerSurvivalStage）
	{
		return 20;
	}
	if (mApp->IsSurvivalEndless(mApp->mGameMode))
	{
		return 20;
	}


	TOD_ASSERT();

}

void Board::RemoveParticleByType(ParticleEffect theEffectType)  //0x41DA50
{
	for (TodParticleSystem* aParticle = NULL; IterateParticles(aParticle); )
	{
		if (aParticle->mEffectType != theEffectType)
		{
			continue;
		}

		aParticle->ParticleSystemDie();
	}
}

Zombie* Board::GetWinningZombie()
{
	for (Zombie* aZombie = NULL; IterateZombies(aZombie); )
	{
		if (aZombie->mFromWave == Zombie::ZOMBIE_WAVE_WINNER)
		{
			return aZombie;
		}
	}

	return NULL;
}

void Board::ResetFPSStats()
{
	DWORD aTickCount = GetTickCount();
	mStartDrawTime = aTickCount;
	mIntervalDrawTime = aTickCount;
	mDrawCount = 1;
	mIntervalDrawCountStart = 1;
}

bool Board::PlantUsesAcceleratedPricing(SeedType theSeedType)  //0x41DA90
{
	if (!Plant::IsUpgrade(theSeedType))  // [1051] 原为 return A && B; 一句。原版两个条件各自返回（41DAB6 je 41DABD / 41DAB8 xor al,al / ret 4；41DACD add eax,-0Bh / cmp eax,4 / setbe al / ret 4）
		return false;


	if (mApp->IsSurvivalEndless(mApp->mGameMode))
		return true;
	return false;


}

int Board::GetCurrentPlantCost(SeedType theSeedType, SeedType theImitaterType)  //0x41DAE0
{
	int aCost = Plant::GetCost(theSeedType, theImitaterType);

	if (PlantUsesAcceleratedPricing(theSeedType))
	{
		int aCount = CountPlantByType(theSeedType);
		aCost += aCount * 50;
	}

	return aCost;
}

bool Board::CanUseGameObject(GameObjectType theGameObject)  //0x41DB40
{
	if (mApp->mGameMode == GameMode::GAMEMODE_TREE_OF_WISDOM)
	{

		if (theGameObject == GameObjectType::OBJECT_TYPE_TREE_FOOD || theGameObject == GameObjectType::OBJECT_TYPE_NEXT_GARDEN)
		{
			return true;
		}


		return false;
	}


	if (mApp->mGameMode != GameMode::GAMEMODE_CHALLENGE_ZEN_GARDEN)
	{
		return false;
	}

	if (theGameObject == GameObjectType::OBJECT_TYPE_WATERING_CAN)
	{
		return true;
	}
	if (theGameObject == GameObjectType::OBJECT_TYPE_NEXT_GARDEN)
	{
		if (mApp->mPlayerInfo->mPurchases[(int)StoreItem::STORE_ITEM_MUSHROOM_GARDEN] ||
			mApp->mPlayerInfo->mPurchases[(int)StoreItem::STORE_ITEM_AQUARIUM_GARDEN] ||
			mApp->mPlayerInfo->mPurchases[(int)StoreItem::STORE_ITEM_TREE_OF_WISDOM])
			return true;




		return false;
	}

	if (theGameObject == GameObjectType::OBJECT_TYPE_FERTILIZER)
	{
		return mApp->mPlayerInfo->mPurchases[(int)StoreItem::STORE_ITEM_FERTILIZER] > 0;
	}
	if (theGameObject == GameObjectType::OBJECT_TYPE_BUG_SPRAY)
	{
		return mApp->mPlayerInfo->mPurchases[(int)StoreItem::STORE_ITEM_BUG_SPRAY] > 0;
	}
	if (theGameObject == GameObjectType::OBJECT_TYPE_PHONOGRAPH)
	{
		return  mApp->mPlayerInfo->mPurchases[(int)StoreItem::STORE_ITEM_PHONOGRAPH] > 0;
	}
	if (theGameObject == GameObjectType::OBJECT_TYPE_CHOCOLATE)
	{
		return mApp->mPlayerInfo->mPurchases[(int)StoreItem::STORE_ITEM_CHOCOLATE] > 0;
	}
	if (theGameObject == GameObjectType::OBJECT_TYPE_WHEELBARROW)
	{
		return mApp->mPlayerInfo->mPurchases[(int)StoreItem::STORE_ITEM_WHEEL_BARROW] > 0;
	}
	if (theGameObject == GameObjectType::OBJECT_TYPE_GLOVE)
	{
		return mApp->mPlayerInfo->mPurchases[(int)StoreItem::STORE_ITEM_GARDENING_GLOVE] > 0;
	}
	if (theGameObject == GameObjectType::OBJECT_TYPE_MONEY_SIGN)
	{
		return mApp->HasFinishedAdventure();
	}
	if (theGameObject == GameObjectType::OBJECT_TYPE_TREE_FOOD)
	{
		return false;
	}

	
	TOD_ASSERT();

}

bool Board::IsZombieTypeSpawnedOnly(ZombieType theZombieType)
{
	// [1051] 上游的 BOBSLED 与 BACKUP_DANCER 顺序相反；原版先比 0Dh 再比 9（Challenge::InitZombieWavesSurvival 4257DF、4257E4）
	if ((theZombieType == ZombieType::ZOMBIE_BOBSLED || theZombieType == ZombieType::ZOMBIE_BACKUP_DANCER || theZombieType == ZombieType::ZOMBIE_IMP))
		return true;
	return false;
}

// ======== 档尾的说明 ========
// 正文的行大多照测试版的行号表排，有些地方没有空行可放说明：那些说明写在这里，按函数分段，
// 正文原处的行尾有记号；说明里的“上面”“下面”指正文那一处。Board::Pause、Board::DrawBackdrop、Board::StageHasPool、GetCircleRectOverlap 的说明接着正文那一处的说明读。
//
// ---- gZombieWaves ----
// 上游把 gZombieWaves、gZombieAllowedLevels 定义在 Challenge.cpp；测试版 map 在 Board.obj（6A3038、6A3100）；1051 的 6A34E8、6A35B0 紧接在 Challenge.cpp 的最后一个表 gArtChallengeStarfruit（6A3410～6A34E7）之后（1051 各档 .data 的先后与测试版相反，Board 在 Challenge 之后）
//
// ---- Board::GetCraterAt ----
// 上游的这个定义在 GetGraveStoneAt 之前。位置的证据：测试版 Board.cpp 的行号表里 GetGridItemAt（到第 562 行）和 GetGraveStoneAt
//        （第 565 行起）之间只有空行和函数头，放不下别的定义；GetGraveStoneAt（到第 567 行）和 GetScaryPotAt（第 575 行起）之间有 7 行＝正好一个 4 行的定义。
//        测试版与原版都没有 GetCraterAt 的本体，所以这个位置是照空行数推测的；GetRake 和 GetLadderAt 之间还有一个 7 行的空档（这里放的是 GetZenToolAt），
//        两个定义谁在哪一个空档没有记录，这个先后是选的
//
// ---- Board::GetRake ----
// 上游的这个定义在 GetGridItemAt 之后。位置照测试版 Board.cpp 的行号表：GetGridItemAt 第 547～562 行、
//        GetGraveStoneAt 第 565～567 行、GetScaryPotAt 第 575～577 行、GetSquirrelAt 第 580～582 行、GetRake 第 585～595 行、GetLadderAt 第 603～605 行。
//        原版没有那三个 Get…At 的本体（全部内联），它们和 GetRake 谁先谁后在映像里看不出来。
//
//
// ---- Board::AddGraveStones ----
//{
//	aAllowGraveStone[aGridY] = false;
//	GridItem* aGraveStone = AddAGraveStone(theGridX, aGridY);
//	++i;
//}
// ����д����ȻЧ�ʸ��ߣ����� AddAGraveStone() �������޸ĺ󣬲��ܱ�֤ aAllowGraveStone ��Ȼ��Ч
// ��������Ȼ�������µ�ԭ���д������������� theCount ��������
//
// ---- Board::FreezeEffectsForCutscene ----
// [1051] 原为 aReanim->mAnimRate = theFreeze ? 0.0f : RandRangeFloat(6, 8);（?: 的结果先 fstp / fld 舍入成 float 才写入，堆叠多一格）。
//        原版乱数那一支算完直接写：40AD2E call Rand / 40AD33 fadd qword ptr [6.0] / 40AD39 add esp,4 / 40AD3C fstp dword ptr [esi+8]（fldz 那一支跳到同一条 fstp）。
//        写成两个分支各自赋值。写入的值相同，结果相同。
//
// ---- Board::InitLawnMowers ----
// [1051] 原为开头先存 aGameMode，六个模式／松鼠／我是僵尸／屋顶没买清扫车时直接 return，回圈里只剩三个条件。原版 40BC80～40BCFD 全部在回圈里：
// 每一行重读 mApp->mGameMode，先判断复苏草地前五行、冒险模式第 35 关（成立就放推车），其余依次比 14h、18h、2Bh、32h、1Fh、
// call IsScaryPotterLevel／IsSquirrelLevel／IsIZombieLevel、17h、屋顶与清扫车、mPlantRow（都不成立才放推车）
// �����Ż�һ��ԭ��Ĵ��룬�����о�һЩ������С�Ƴ��Ĺؿ�
//
// ---- Board::DisplayAdvice ----
// 上游的这个定义在 DisplayAdviceAgain 之前。位置的证据：(1) 测试版 Board.cpp 的行号表里 DisplayAdviceAgain 在第 2451～2458 行、
//        DisplayAdvice 在第 2461～2475 行；(2) 原版没有 DisplayAdvice 的本体（全部内联），但例外处理表在映像里的先后看来就是 LTCG 产生函数的次序
//        （每一趟由最后一个函数往前扫，被调用者都编好了的才编）：原版的 SeedChooserScreen::UpdateViewLawn、Challenge::BeghouledCheckStuckState、
//        Challenge::ZombieAtePlant 都比 DisplayAdvice 写在前面时早一趟，和 DisplayAdvice 排在 DisplayAdviceAgain 之后相合
//
// ---- Board::IsValidCobCannonSpotHelper ----
// 原版 40D4F0：40D513 cmp byte ptr [eax+814h],0 / jne 先分两支（没有作弊的那一支紧接在后），
// 两支各自判断玉米投手；作弊那一支最后 40D541 call CanPlantAt / test eax,eax / sete al
// （if (… == PLANTING_OK) return true; return false; 的形状；直接 return … == PLANTING_OK 是 neg / sbb / add，单档实验如此）
//
// ---- Board::PickRowForNewZombie ----
// ====================================================================================================
// �� ����������Ѱ��Ŀ�꽩ʬ�Ķ��ң��ҽ�ʬ���Գ����ڶ���������ʱ�����ȳ����ڶ���������
// ====================================================================================================
//
// ---- Board::AddZombie ----
// 上游的 AddZombie 在 AddZombieInRow 之后。位置照测试版 Board.obj 的行号表：AddZombie 在第 3469～3473 行、
//        AddZombieInRow 在第 3476～3509 行。1051 没有 AddZombie 的独立函式体（全部内联），位址次序看不出位置；
//        它排在 AddZombieInRow 之前时，编出来的浮点常数池次序更接近 1051（推测 LTCG 早一轮编它）。
//
// ---- Board::AddZombie #2 ----
//
// 上游是一句 return AddZombieInRow(theZombieType, PickRowForNewZombie(theZombieType), theFromWave);。测试版 40E470 第 3470 行直接呼叫 PickRowForNewZombie、第 3472 行 AddZombieInRow；
//        1051 各内联处的 cmp 19h 是 LTCG 把 PickRowForNewZombie 开头的僵王判断（第 3389 行）搬到了呼叫点
//
// ---- Board::ToolHitTest ----
// [1051] 原版 410F70 是 ToolHitTest 被部分内联之后剩下的函数体（开头的 MouseHitTest 与类型判断拆到了调用端，
//        剩下 ToolHitTestHelper 的内容，33 字节）。唯一的呼叫在 ZenGarden::MouseDownWithTool（51F60F）；
//        Board::HighlightPlantsForMouse（40EA1B 起）与 Board::MouseDownWithTool（411129 起）里整个内联
//
// ---- Board::MouseHitTest ----
// [1051] 原为 if (mBoardFadeOutCounter >= 0 || IsScaryPotterDaveTalking()) { … return false; }。原版这一块紧接在第一个比较后面，
//        内联的 IsScaryPotterDaveTalking 判断成立时往回跳进它：411743 jl 41175A / 411745 mov eax,[esp+34h] / mov [eax],edx / … / ret 10h / … / 41178E jne 411745。
//        || 的写法这一块被排到函数最后。拆成两个各自 return 的 if（判断的先后不变）。结果相同。
//
// ---- Board::MouseHitTest #2 ----
// [1051] 原为 aCoin = (Coin*)aHitResultCoin.mObject; …（把走访用的 aCoin 改掉），并先写 mObjectType、再写 mObject。原版不写回走访变数
//        （4118DA mov eax,[esp+10h] 之后没有 mov [esp+28h],eax），先写 mObject（4118F0 mov [ecx],eax）、再写 mObjectType（4118F2 mov [ecx+4],edx）。
//        Coin::MouseHitTest 成立时 mObject 就是这个硬币本身，结果相同。
//
// ---- Board::Pause ----
//        原版两个分支各写一遍、用的是常数（4127B6 test al,al / mov eax,[esi+8Ch] / je 41280C；4127C0 mov byte ptr [esi+164h],1 …
//        4127EC push 1 / call 5152D0 … 4127FF push 1 / call 45B930；41280C mov byte ptr [esi+164h],0 / 412819 push 0 / call 5152D0）。
//        函数体因此比较大，LawnApp::KillDialog 里那一处（三个条件之下）原版没有内联（451854 call 4127A0）。结果相同。
//
// ---- Board::UpdateProgressMeter ----
// [1051] 原为 if (aDamageTarget < 1) { aDamageTarget = 1; }。原版 414402 cmp edx,1 / jg / mov edx,1（max 的形状，值一直在暂存器）；
//        414418 的存入在汇合之后：max 写在初值里  // ��Ҫ���˺�����Ϊ 1
// �ٴ���ˢ��Ѫ������һ�ε�ǰ���Ѿ����ı���
// Ѫ������ = [Ŀ���˺� - (��ǰѪ�� - ˢ��Ѫ��)] / Ŀ���˺� = (Ŀ���˺� - ������ɵ��˺�) / Ŀ���˺� = ��ǰ�˺� / Ŀ���˺�
//
// ---- Board::DrawBackdrop ----
//        从没有写过的栈位 [esp+10h] 读 aBgImage（41631F mov ebx,[esp+10h]）：1051 的变量没有初值，default（TOD_ASSERT，1051 里是空的）
//        就带着未定的值往下走。mBackground 只有 0～9，十个 case 都会设定它，正常流程的结果相同。测试版 40B9C0 的 default 是断言、之后不返回，看不出初值。
//
//
// ---- Board::DrawProgressMeter ----
// ====================================================================================================
// �� ���ݲ�ͬ�ؿ������ƽ������ϵ����ֻ�����
// ====================================================================================================
// [1051] 原为先算 int aPosX = aCelWidth / 2 + 600 再在五支里传 aPosX。原版 417695～4176A7（另三支 417779、41785D、417934 同样）
//        每一支都由堆栈上的 aCelWidth 重算 cdq / sub / sar / add 258h：写在引数里（g 因此留在 ebp）
// [1051] 原为先宣告 Color aColor(224, 187, 98)。原版 41766F、417753、417837、41790E 每一支在 TodDrawString 之前各自 call 5643D0（Color 建构）：各支写暂时物件
//
// ---- Board::DrawProgressMeter #2 ----
// [1051] 原为 int aFlagsPosEnd = 590 + aCelWidth;（在循环之前算）。原版 4179A6～4179B0 在循环的第一次判断（41799D cmp eax,1 / jl）之后才算：写在循环里的引数（循环不变量外提）  // ����������ҽ������
// [1051] 原为先算 int aNumFlagWaves = mNumWaves / aNumWavesPerFlag 再比较。原版每一圈都重读 mNumWaves 再除一次：
//        41798F idiv edi（进入循环前）、417A4A mov esi,[ebx+5564h] / 417A57 idiv edi / 417A68 cmp ecx,eax / jle（每圈结尾），
//        所以除法写在循环条件里。循环里没有人写 mNumWaves，结果相同
//
// ---- Board::DrawProgressMeter #3 ----
// ====================================================================================================
// �� ���ƽ������Ķ��ⲿ��
// ====================================================================================================
// ���ơ��ؿ����̡���С����
//
// ---- Board::DrawLevel ----
// ====================================================================================================
// �� ��ȡ�����Ĺؿ����Ƶ��ַ���
// ====================================================================================================
//
// ---- Board::DrawLevel #2 ----
// 原为 else { if … else if … else … } 包一层。测试版 419DE0：8360 这一支的赋值、8362 就是 IsSurvivalMode 的判断，中间只放得下一个 }：
//        原版是一条 if／else if 链（逻辑相同）
// [1051] 下面两处原为 StrFormat(_S("%s - %s"), TodStringTranslate(aLevelStr), 字串物件)。原版 4180B2／417F90 mov ecx,[ebp+14h]
//        （ChallengeDefinition 的 mChallengeName）/ call 5195D0（TodStringTranslate(const SexyChar*)），两个引数都传 c_str()
// [1051] 原为 if 链之前取一次 aDef、先 aLevelStr = aDef.mChallengeName。原版三条没有 StrFormat 的路各自赋值（417F03 其余、
//        418015 无尽且 aStreak <= 0、41819E 生存且 aFlags <= 0），aDef 的位址也在各支里算（418027、417F32、417F0D）；无尽先比 3Ch（417EF9）
//
// ---- Board::KeyUp ----
// 上游把它写在 Board.h 的类别里（{ ; }）。位置的证据＝测试版 PDB：Board.obj 的符号串里有 Board::KeyUp，
//        行号 9494～9497，前一个是 SetSukhbirMode（9487～9491）、后一个是 KeyDown（9500～9576）＝定义写在 Board.cpp。
//        原版把它和别的 ret 4 空函数合并成一份，看不出位置。测试版没有 DoTypingCheck 这个函数（那一段在 KeyDown 里），
//        KeyUp 放在它的前面（紧跟测试版的前一个函数 SetSukhbirMode）是选的
//
// ---- Board::StageHasPool ----
//        测试版的行号表（StageHasPool 与 StageHas6Rows 内容相同，被合并成一份，照模组符号的次序分辨）：StageHasGraveStones 第 10642～10663 行、StageHasPool 第 10666～10676 行、StageHasRoof
//        第 10679～10689 行、StageHas6Rows 第 10692～10702 行。原版也把这两个合并成一份，留下来的那一份（41C0D0）排在 StageHasRoof（41C0B0）之后
//        ＝照这个次序是 StageHas6Rows 那一份；合并时留哪一份不是原始码能决定的
//
// ---- Board::GetSeedPacketPositionX ----
// [1051] 原为每一支各读一次 mSeedBank->mNumPackets、第一支写成 <= 7。原版 41C210 mov ecx,[eax+144h] / 41C217 mov esi,[ecx+24h]：
// 一进来就把卡槽数读进区域变量（esi，跨过 41C23E 的 HasConveyorBeltSeedBank 调用）；41C251 cmp esi,6 / jg、41C260 cmp esi,7 / je 41C256
// ——“<= 6”与“== 7”是两个判断、回传同一个式子。GetSeedBankExtraWidth 的写法相同。结果相同
//
// ---- Board::PixelToGridY ----
// [1051] 原为 if (aGridX < 5) theY -= (4 - aGridX) * 20;。原版 41C5B5 xor ecx,ecx / cmp eax,5 / jge / mov ecx,4 / sub ecx,eax / ×20，
// 41C5CA sub edi,ecx / sub edi,50h：偏移先放进初值为 0 的变数，再从 theY 减掉；屋顶这一支有自己的一份除法与 ClampInt（41C5CF～41C5F5）
//
// ---- GetRectOverlap ----
// [1051] 原为 if (rmin > xmax && rmin > rmax) rmin = rmax; return rmin - xmax;（单独的函数体两种写法相同）。
// 原版内联处是三个出口：0x460692 cmp eax,ecx / jg / sub eax,ecx / jmp；cmp eax,edx / jg / sub eax,ecx / jmp；
// sub edx,ecx / mov eax,edx（Plant::UpdateTorchwood），即三个各自独立的 return（小型 LTCG 实验如此）
//
// ---- GetCircleRectOverlap ----
// 纵坐标在矩形范围内的那一支直接判断 xOut（41C8BE test bl,bl：mov al,1 或 cmp edx,ebp / setle），其余两支汇合到 41C88B test bl,bl
// xOut、yOut 两个旗标和四种情况照上游的写法，只把第一个条件写成
//        (!yOut && !xOut)（先判断 yOut）。编译器在纵向的两支知道 yOut 是 true、在范围内的那一支知道是 false，yOut 整个被消掉（不占暂存器），
//        区块就是原版的排法：纵向第二支 41C8AC 排在 return 之后、jmp 41C88B，return dy <= theRadius 的 41C8D5 在函数最后。
//        测试版 409C90 的行号 11139～11158 正是四种情况（11139 判断、11142 return true、11144／11147／11148、11153、11158）。
//        条件写成 (!xOut && !yOut) 时多一个 push ecx，xOut 留在栈上（单档实验），和原版不同
//
// ---- Board::DoFwoosh ----
// 原版 41D59F fld [edi+8] / 41D5A2 fmul 暂存值 / 41D5A6 fstp [edi+8]，测试版 40CAEC call RandRangeFloat / 40CAF1 fmul [esi+8] / 40CAF4 fstp [esi+8]：直接写 *=
//        写成经由引用（float&）读写时，这里编出来是 fld 暂存 / fmul [edi+8]，和原版不同
//
//
// ---- Board::PlantingRequirementsMet ----
// [1051] 原为 switch (theSeedType) { case …: return CountPlantByType(…); … default: return true; }。
// 原版是 if 链，顺序是 GATLINGPEA、WINTERMELON、TWINSUNFLOWER、SPIKEROCK、COBCANNON、GOLD_MAGNET、GLOOMSHROOM、CATTAIL（41D7D1 起），
// 每一支条件不成立就 return false（COBCANNON 是 41D83E call HasValidCobCannonSpot，其余是数量为 0），其余落到最后共用的 return true
//
// ---- Board::GetNumWavesPerSurvivalStage ----
// [1051] 原为 if (IsSurvivalHard(…) || IsSurvivalEndless(…)) return 20;。单独的函数体两种写法相同；原版内联处
//        （Board::GetSurvivalFlagsCompleted 4132B4～4132C9）是 mov ecx,14h / jbe / add eax,-0Bh / cmp eax,4 / jbe，各自返回
//
// ---- Board::MouseHitTest #3 ----
// [1051] 原为 GetGridItemAt(GRIDITEM_SCARY_POT, PixelToGridX(x, y), PixelToGridY(x, y))（引数由右往左求值：先 Y 后 X）。
//        原版先算 X：411B45 call PixelToGridX / 411B4E mov ebx,eax / 411B54 call PixelToGridY / 411B5B mov edi,eax / 411B5F call GetGridItemAt。两个函数都没有副作用，结果相同。
//
// ---- Board::NextWaveComing ----
// [1051] 原为 else if (mApp->IsWhackAZombieLevel() ? (mCurrentWave == mNumWaves - 1) : IsFlagWave(mCurrentWave))（?: 的结果先做成 0/1：
// sete cl / movzx / test）。原版 413CCD cmp eax,edx / jne 413CF2（返回）/ jmp 413CDF（播放），另一支 call IsFlagWave / test al,al /
// je 413CF2，两支共用 413CDF 那一次 PlaySample。测试版 40B650 两支各有一次 PlaySample（编译器合并成一处），照此写法测试版逐指令相同
//
// ---- Board::KeyChar ----
// [1051] 原版 0x41B950 里没有下面这一大段除错作弊键的任何指令（上游没有条件编译，照样编译这一段）。
// [1051] 但原版这个函数不是空的：它只剩对齐序言（41B950 push ebp / mov ebp,esp / and esp,-8 / mov esp,ebp / pop ebp / ret 4）——
//        推测下面那一段在原版是“编译了、但走不到”的程式码：里面的 PottedPlant 局部变量（含 __time64_t）让函数带上“需要 8 字节对齐”的标记，
//        指令则全部被消掉。正式版一进来就 return、后面照常编译时，这个函数和原版逐字节相同；而且那一段里的调用仍然算在 LTCG 的调用图里，
//        别的函数也受影响：拿掉那一段时，Challenge::BeghouledCheckStuckState、GraveDangerSpawnRandomGrave、ZenGarden::GetPlantsNeed 没有 and esp,-8，Challenge::UpdateZombieSpawning 开头多一条 push ecx，都和原版不同（对照建置）。
//        正式版按键没有作用，除错建置有。原版用的是哪一种“恒不成立”的写法无从得知，这里用最直接的一种。
//
// ---- Board::PlaceRake ----
// [1051] 原为 mApp->ReanimationGetID(CreateRakeReanim(aGridX, aGridY, 0))。原版没有 CreateRakeReanim 的呼叫：
//        40BBDD fadd qword [679338]（+20）、40BC02 call 474680、40BC3C call ReanimationInitialize 都在这个函数里，之后 40BC41～40BC53 写三个成员
//
// ---- Board::PickZombieType ----
// ================================================================================================
// �ļ���ʬ���޾�ģʽ�н������Ĳ�����
// [1051] 原为先存进区域变数 aGameMode、三处都用它。原版 40D8D9 cmp ebp,14h 之后才 40D8DE mov ebx,[esi+8Ch] /
// 40D8E4 mov eax,[ebx+7F8h]，另一支 40D90B 再读一次：每个判断都写 mApp->mGameMode
//
// ---- Board::PickZombieType #2 ----
// 原为 int aAllowedWave = aFirstAllowedWave - TodAnimateCurve(…); aFirstAllowedWave = max(aAllowedWave, 1);。测试版 40E0E0：
//        3233 TodAnimateCurve 的结果存进 esi、3234 TodTrace("Waves early %d", …)、3235 mov eax,edi / sub eax,esi / cmp eax,1 / mov edi,eax
//        （原版 40D949 mov ecx,edi / sub ecx,eax / cmp ecx,1 / mov edi,ecx 同形）。TodTrace 在发行版是空宏












