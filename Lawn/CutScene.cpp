#include "Precompile.h"   
#include "Board.h"
#include "Plant.h"
#include "Zombie.h"
#include "GridItem.h"
#include "Cutscene.h"
#include "Challenge.h"
#include "LawnMower.h"
#include "SeedPacket.h"
#include "../LawnApp.h"
#include "System/Music.h"
#include "../Resources.h"
#include "MessageWidget.h"
#include "../GameConstants.h"
#include "Widget/LawnDialog.h"
#include "Widget/GameButton.h"
#include "System/PlayerInfo.h"
#include "Widget/StoreScreen.h"
#include "Widget/ChallengeScreen.h"
#include "../Sexy.TodLib/TodFoley.h"
#include "Widget/SeedChooserScreen.h"
#include "../Sexy.TodLib/TodCommon.h"
#include "../Sexy.TodLib/Attachment.h"
#include "../Sexy.TodLib/Reanimator.h"
#include "../Sexy.TodLib/TodParticle.h"
#include "../Sexy.TodLib/TodStringFile.h"
#include "../SexyAppFramework/PerfTimer.h"
#include "../SexyAppFramework/WidgetManager.h"
static int SEED_BANK_OFFSET_X = 0;  // 原为 GameConstants.h 里的 const int（值相同）。原版 43A938、43BB2A、43BB55 从记忆体读 6A9EAC（没有写入），测试版 PDB 也是 CutScene.obj 自己的 static int（6B0464）。写明 = 0：6A9EAC 在 Board.obj 的 gShownMoreSunTutorial（6A9EA8）与 Definition.obj 的 gPakFileMapping（6A9EB0）之间。写在这一行是选的
static int			TimePanRightStart				= 1500;  // 说明见档尾（TimePanRightStart）
static int			TimePanRightEnd					= TimePanRightStart + 2000;			//[0x6A4FFC] 3500
static int			TimeEarlyDaveEnterStart			= TimePanRightStart + 500;			//[0x6A5000] 2000
static int			TimeEarlyDaveEnterEnd			= TimeEarlyDaveEnterStart + 750;		//[0x6AA220]
static int			TimeEarlyDaveLeaveStart			= TimeEarlyDaveEnterEnd + 500;			//[0x6AA224]
static int			TimeEarlyDaveLeaveEnd			= TimeEarlyDaveLeaveStart + 750;		//[0x6AA228]
static int			TimeSeedChoserSlideOnStart		= TimePanRightEnd + 500;				//[0x6AA22C]
static int			TimeSeedChoserSlideOnEnd		= TimeSeedChoserSlideOnStart + 250;		//[0x6AA230]
static int			TimeSeedChoserSlideOffStart		= TimeSeedChoserSlideOnEnd + 250;		//[0x6AA234]
static int			TimeSeedChoserSlideOffEnd		= TimeSeedChoserSlideOffStart + 250;	//[0x6AA238]
static int			TimeSeedBankOnStart				= TimeSeedChoserSlideOnStart;			//[0x6AA23C]
static int			TimeSeedBankOnEnd				= TimeSeedChoserSlideOnEnd;				//[0x6AA240]
static int			TimePanLeftStart				= TimeSeedChoserSlideOffStart;			//[0x6AA244]
static int			TimePanLeftEnd					= TimePanLeftStart + 1500;				//[0x6AA248]
static int			TimeSeedBankRightStart			= TimeSeedChoserSlideOffEnd;			//[0x6AA24C]
static int			TimeSeedBankRightEnd			= TimePanLeftEnd;						//[0x6AA250]
static int			TimeRollSodStart				= TimePanLeftEnd;						//[0x6AA254]
static int			TimeRollSodEnd					= TimeRollSodStart + 2000;				//[0x6AA258]
static int			TimeGraveStoneStart				= TimePanLeftEnd;						//[0x6AA25C]
static int			TimeGraveStoneEnd				= TimeRollSodStart + 1000;				//[0x6AA260]
static int			TimeLawnMowerDuration			= 250; static int SEED_BANK_OFFSET_X_END = 10;  // 测试版 PDB：两个都是 .data 的 static int（6A6530、6A6534）；1051 的 69FA7C＝0FAh、6A19FC＝0Ah，没有指令用到这两个变数（422AB9 读 69FA7C 是 gPlantDefs[55].mSeedCost 越界）
static int			TimeLawnMowerStart[6]			= { TimePanLeftEnd + 300, TimePanLeftEnd + 250, TimePanLeftEnd + 200, TimePanLeftEnd + 150, TimePanLeftEnd + 100, TimePanLeftEnd + 50 };	//[0x6AA2AC]
static int			TimeReadySetPlantStart			= TimePanLeftEnd;						//[0x6AA264]
static int			TimeReadySetPlantEnd			= TimeReadySetPlantStart + 1830;		//[0x6AA268]
static int			TimeFogRollIn					= TimePanLeftEnd - 50;					//[0x6AA26C]
static int			TimeCrazyDaveEnterStart			= TimePanLeftEnd + 500;					//[0x6AA270]
static int			TimeCrazyDaveEnterEnd			= TimeCrazyDaveEnterStart + 750;		//[0x6AA274]
static int			TimeCrazyDaveLeaveStart			= TimeCrazyDaveEnterEnd + 500;			//[0x6AA278]
static int			TimeCrazyDaveLeaveEnd			= TimeCrazyDaveLeaveStart + 750;		//[0x6AA27C]
static int			TimeIntroEnd					= TimeReadySetPlantStart;				//[0x6AA280]
static int			LostTimePanRightStart			= 1500;
static int			LostTimePanRightEnd				= LostTimePanRightStart + 2000;		//[0x6A5004] 3500
static int			LostTimeBrainGraphicStart		= LostTimePanRightEnd + 2500;			//[0x6AA284]
static int			LostTimeBrainGraphicShake		= LostTimeBrainGraphicStart + 1000;		//[0x6AA288]
static int			LostTimeBrainGraphicCancelShake	= LostTimeBrainGraphicShake + 1000;		//[0x6AA28C]
static int			LostTimeBrainGraphicEnd			= LostTimeBrainGraphicCancelShake + 3000;	//[0x6AA290]
static int			LostTimeEnd						= LostTimeBrainGraphicEnd;				//[0x6AA294]
static int			TimeIntro_PresentsFadeIn		= 1000;
static int			TimeIntro_LogoStart				= TimeIntro_PresentsFadeIn + 4500;	//[0x6A5008] 5500
static int			TimeIntro_LogoEnd				= TimeIntro_LogoStart + 400;			//[0x6AA298]
static int			TimeIntro_PanRightStart			= TimeIntro_PresentsFadeIn + 4890;	//[0x6A500C] 5890
static int			TimeIntro_PanRightEnd			= TimeIntro_PanRightStart + 6000;		//[0x6AA29C]
static int			TimeIntro_FadeOut				= TimeIntro_PanRightStart + 5000;		//[0x6AA2A0]
static int			TimeIntro_FadeOutEnd			= TimeIntro_FadeOut + 1000;				//[0x6AA2A4]
static int			TimeIntro_End					= TimeIntro_FadeOutEnd + 2000;			//[0x6AA2A8]
CutScene::CutScene()  //0x4390E0
{
	mApp = (LawnApp*)gSexyAppBase;
	mBoard = mApp->mBoard;
	mCutsceneTime = 0;
	mSodTime = 0;
	mFogTime = 0;
	mBossTime = 0;
	mCrazyDaveTime = 0;
	mGraveStoneTime = 0;
	mReadySetPlantTime = 0;
	mLawnMowerTime = 0;
	mCrazyDaveDialogStart = -1;
	mSeedChoosing = false;
	mZombiesWonReanimID = REANIMATIONID_NULL;
	mPreloaded = false;
	mPlacedZombies = false;
	mPlacedLawnItems = false;
	mCrazyDaveCountDown = 0;
	mCrazyDaveLastTalkIndex = -1;
	mUpsellHideBoard = false;
	mUpsellChallengeScreen = NULL;
	mPreUpdatingBoard = false;
}
void CutScene::PlaceAZombie(ZombieType theZombieType, int theGridX, int theGridY)  //0x439140
{
	bool aPutOnDuckyTube = false;
	if (theZombieType == ZombieType::ZOMBIE_DUCKY_TUBE && mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_WAR_AND_PEAS_2)
	{
		theZombieType = ZombieType::ZOMBIE_PEA_HEAD;
		aPutOnDuckyTube = true;
	}

	Zombie* aZombie = mBoard->AddZombieInRow(theZombieType, 0, -2);  // 说明见档尾（CutScene::PlaceAZombie）
	TOD_ASSERT(aZombie);
	aZombie->mPosX = theGridX * 56 + 830;
	aZombie->mPosY = theGridY * 90 + 70;
	if (theGridX % 2 == 1)
	{
		aZombie->mPosY += 30.0f;
	}

	if (aPutOnDuckyTube)
	{
		Reanimation* aBodyReanim = mApp->ReanimationGet(aZombie->mBodyReanimID);  //aZombie->ReanimShowTrack("Zombie_duckytube", 0);
		aBodyReanim->AssignRenderGroupToPrefix("Zombie_duckytube", RENDER_GROUP_NORMAL);  // [1051] 原为 AssignRenderGroupToTrack
	}

	if (mBoard->StageHasRoof())
	{
		aZombie->mPosY -= theGridY * 2 - theGridX * 7 + 30;  //7 * (5 - theGridX) - 2 * (5 - theGridY) + 5;
		aZombie->mPosX -= 5.0f;
	}

	if (theZombieType == ZombieType::ZOMBIE_ZAMBONI)
	{

		aZombie->mPosY -= 10.0f;
		aZombie->mPosX -= 30.0f;
	}
	else if (mApp->IsLittleTroubleLevel())
	{
		aZombie->mPosY += Rand(50) - 25;  //RandRangeInt(-25, 24);
		aZombie->mPosX += Rand(50) - 25;  //RandRangeInt(-25, 24);
	}
	else if (Is2x2Zombie(theZombieType))
	{
		aZombie->mPosX += Rand(15) - 20;  //RandRangeInt(-20, -6);
	}
	else if (theGridY == 4 && (mApp->CanShowAlmanac() || mApp->CanShowStore()))
	{
		aZombie->mPosX += Rand(15);  //RandRangeInt(0, 14);
	}
	else
	{
		aZombie->mPosY += Rand(15);  //RandRangeInt(0, 14);
		aZombie->mPosX += Rand(15);  //RandRangeInt(0, 14);
	}


	aZombie->mRenderOrder = Board::MakeRenderOrder(RenderLayer::RENDER_LAYER_LAWN, 0, (theGridX % 2) * 2 + theGridY * 4);

	if (theZombieType == ZombieType::ZOMBIE_BUNGEE)
	{
		aZombie->mRenderOrder = Board::MakeRenderOrder(RenderLayer::RENDER_LAYER_GROUND, 0, 0); aZombie->mRow = 0;  // 测试版 438550：这一句在第 148 行、mPosX 在第 149 行，中间没有空行；mRow 那一句在哪一行看不出来，并在这里是选的
		aZombie->mPosX = theGridX * 50.0f + 950.0f;
		aZombie->mPosY = 50.0f;
	}


	else if (theZombieType == ZombieType::ZOMBIE_BOBSLED)
	{

		aZombie->mPosX = 1105.0f;
		aZombie->mPosY = 480.0f;
		aZombie->mRow = 0;
		aZombie->mRenderOrder = Board::MakeRenderOrder(RenderLayer::RENDER_LAYER_LAWN, 0, 1000);
	}






}

bool CutScene::CanZombieGoInGridSpot(ZombieType theZombieType, int theGridX, int theGridY, bool theZombieGrid[5][5])  //0x4393D0
{
	if (theZombieGrid[theGridX][theGridY])
	{
		return false;
	}

	if (Is2x2Zombie(theZombieType))
	{

		if (theGridX == 0 || theGridY == 0)
		{
			return false;
		}



		if (theZombieGrid[theGridX - 1][theGridY] || theZombieGrid[theGridX][theGridY - 1] || theZombieGrid[theGridX - 1][theGridY - 1])
		{
			return false;
		}
	}

	if (theGridX == 4)
	{
		if (theGridY == 0)
		{

			return false;
		}
	}
	else
	{
		if (theZombieType == ZombieType::ZOMBIE_ZAMBONI)
		{

			return false;
		}
	}
	if (theGridX == 0 && mBoard->StageHasPool())  // [1051] 43941B 内联 StageHasPool；theGridX == 4 的一支直接跳过（43940B jne 43942E）。测试版 4387F0：ZAMBONI 在第 207 行，这一句在第 213 行
	{
		return false;
	}

	if (mBoard->StageHasRoof())
	{
		if (theGridX == 0 && theGridY == 0)
		{

			return false;
		}
	}

	if (theGridX == 4 && mBoard->StageHasFog())
	{

		if (theZombieType == ZombieType::ZOMBIE_BALLOON)
		{
			return false;
		}
	}












	if (Is2x2Zombie(theZombieType) || 
		theZombieType == ZombieType::ZOMBIE_ZAMBONI || 
		theZombieType == ZombieType::ZOMBIE_BOBSLED || 
		theZombieType == ZombieType::ZOMBIE_POLEVAULTER)
	{
		if (theGridX == 0)
		{
			return false;
		}
		if (theGridX == 1 && (mBoard->StageHasPool() || theGridY == 0))
		{





			return false;
		}
	}

	return true;
}
// 空行照测试版 0.9.9.1029 的行号表排（断言的行号在测试版的机器码里），删掉不影响 1051。不在测试版行上的：档首的常数、PlaceAZombie～FindAndPlaceZombie、PlaceStreetZombies、StartSeedChooser～CancelIntro、ShowZombieWalking 的结尾，以及机器码不同的函数（StartLevelIntro、Update 等）的一部分句子；三个断言也是（测试版第 98、505、536 行，这里第 109、532、559 行）
void CutScene::FindPlaceForStreetZombies(ZombieType theZombieType, bool theZombieGrid[5][5], int& thePosX, int& thePosY)  //0x4394A0
{

	if (theZombieType == ZOMBIE_BUNGEE)
	{
		thePosX = 0;
		thePosY = 0;
		return;
	}


	int aPicksCount = 0; TodWeightedGridArray aPicks[25];  // 测试版 4388E0：aPicksCount 在第 281 行，for 在第 282 行，中间没有空行
	for (int aGridX = 0; aGridX < STREET_GRID_SIZE_X; aGridX++)
	{
		for (int aGridY = 0; aGridY < STREET_GRID_SIZE_Y; aGridY++)
		{
			if (CanZombieGoInGridSpot(theZombieType, aGridX, aGridY, theZombieGrid))
			{
				aPicks[aPicksCount].mX = aGridX;
				aPicks[aPicksCount].mY = aGridY;
				aPicks[aPicksCount].mWeight = 1;
				aPicksCount++;
			}
		}
	}
	if (aPicksCount == 0)
	{
		TodTrace("No place for street zombie!!");
		thePosX = 2;
		thePosY = 2;
		return;
	}

	TodWeightedGridArray* aGrid = TodPickFromWeightedGridArray(aPicks, aPicksCount);
	thePosX = aGrid->mX;
	thePosY = aGrid->mY;
}

void CutScene::FindAndPlaceZombie(ZombieType theZombieType, bool theZombieGrid[5][5])  //0x439590
{
	int aGridX, aGridY;
	FindPlaceForStreetZombies(theZombieType, theZombieGrid, aGridX, aGridY);

	if (theZombieType != ZombieType::ZOMBIE_BUNGEE)
	{
		theZombieGrid[aGridX][aGridY] = true;
	}
	if (Is2x2Zombie(theZombieType))
	{
		TOD_ASSERT(aGridX > 0 && aGridY > 0);
		theZombieGrid[aGridX - 1][aGridY] = true;
		theZombieGrid[aGridX][aGridY - 1] = true;
		theZombieGrid[aGridX - 1][aGridY - 1] = true;
	}

	PlaceAZombie(theZombieType, aGridX, aGridY);

	if (theZombieType == ZombieType::ZOMBIE_BUNGEE && mApp->IsBungeeBlitzLevel())
	{
		PlaceAZombie(ZombieType::ZOMBIE_BUNGEE, 1, aGridY);
		PlaceAZombie(ZombieType::ZOMBIE_BUNGEE, 2, aGridY);
	}
}

bool CutScene::Is2x2Zombie(ZombieType theZombieType)
{
	if (theZombieType == ZombieType::ZOMBIE_GARGANTUAR || theZombieType == ZombieType::ZOMBIE_REDEYE_GARGANTUAR)
		return true;
	return false;
}






//0x439640
void CutScene::PreloadResources()
{
	//TodHesitationTrace("pre-CutScene::PreloadResources()");  // [1051] 原版没有这个调用（字串不在 exe 里）

	if (mPreloaded)
	{
		return;
	}
	mPreloaded = true;

	PerfTimer aTimer;
	aTimer.Start();

	for (int aWave = 0; aWave < mBoard->mNumWaves; aWave++)
	{
		for (int aZombieIndex = 0; aZombieIndex < MAX_ZOMBIES_IN_WAVE; aZombieIndex++)
		{
			ZombieType aZombieType = mBoard->mZombiesInWave[aWave][aZombieIndex];
			if (aZombieType == ZombieType::ZOMBIE_INVALID)
			{
				break;
			}
			Zombie::PreloadZombieResources(aZombieType);
		}
	}

	for (SeedType aSeedType = SeedType::SEED_PEASHOOTER; aSeedType < SeedType::NUM_SEED_TYPES; aSeedType = (SeedType)((int)aSeedType + 1))
	{
		if (mApp->SeedTypeAvailable(aSeedType))
		{
			Plant::PreloadPlantResources(aSeedType);
		}
	}

	if (mApp->IsFirstTimeAdventureMode() && mBoard->mLevel <= 50)
	{
		Plant::PreloadPlantResources(mApp->GetAwardSeedForLevel(mBoard->mLevel));
	}

	if (mCrazyDaveDialogStart != -1)
	{
		ReanimatorEnsureDefinitionLoaded(ReanimationType::REANIM_CRAZY_DAVE, true);
	}
	if (mApp->mPlayerInfo->mPurchases[(int)StoreItem::STORE_ITEM_RAKE])
	{
		ReanimatorEnsureDefinitionLoaded(ReanimationType::REANIM_RAKE, true);
	}
	if (mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_ZEN_GARDEN)
	{
		Plant::PreloadPlantResources(SeedType::SEED_SPROUT);
		Plant::PreloadPlantResources(SeedType::SEED_MARIGOLD);
	}

	if (mBoard->StageHasRoof())
	{
		ReanimatorEnsureDefinitionLoaded(ReanimationType::REANIM_ROOF_CLEANER, true);
	}
	else
	{
		ReanimatorEnsureDefinitionLoaded(ReanimationType::REANIM_LAWNMOWER, true);
	}
	if (mBoard->StageHasPool())
	{
		ReanimatorEnsureDefinitionLoaded(ReanimationType::REANIM_SPLASH, true);
		ReanimatorEnsureDefinitionLoaded(ReanimationType::REANIM_POOL_CLEANER, true);
	}

	if (mBoard->CanDropLoot())
	{
		ReanimatorEnsureDefinitionLoaded(ReanimationType::REANIM_COIN_SILVER, true);
		ReanimatorEnsureDefinitionLoaded(ReanimationType::REANIM_COIN_GOLD, true);
		ReanimatorEnsureDefinitionLoaded(ReanimationType::REANIM_DIAMOND, true);
	}

	if (mSodTime > 0)
	{
		ReanimatorEnsureDefinitionLoaded(ReanimationType::REANIM_SODROLL, true);
	}
	if (mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_PORTAL_COMBAT)
	{
		ReanimatorEnsureDefinitionLoaded(ReanimationType::REANIM_PORTAL_CIRCLE, true);
		ReanimatorEnsureDefinitionLoaded(ReanimationType::REANIM_PORTAL_SQUARE, true);
	}
	if (mApp->IsWhackAZombieLevel() || mApp->IsScaryPotterLevel())
	{
		ReanimatorEnsureDefinitionLoaded(ReanimationType::REANIM_HAMMER, true);
	}
	if (mApp->IsStormyNightLevel() || mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_RAINING_SEEDS)
	{
		ReanimatorEnsureDefinitionLoaded(ReanimationType::REANIM_RAIN_CIRCLE, true);
		ReanimatorEnsureDefinitionLoaded(ReanimationType::REANIM_RAIN_SPLASH, true);
	}

	if (mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_ZEN_GARDEN)
	{
		ReanimatorEnsureDefinitionLoaded(ReanimationType::REANIM_ZENGARDEN_WATERINGCAN, true);
		ReanimatorEnsureDefinitionLoaded(ReanimationType::REANIM_ZENGARDEN_FERTILIZER, true);
		ReanimatorEnsureDefinitionLoaded(ReanimationType::REANIM_ZENGARDEN_BUGSPRAY, true);
		ReanimatorEnsureDefinitionLoaded(ReanimationType::REANIM_ZENGARDEN_PHONOGRAPH, true);
		ReanimatorEnsureDefinitionLoaded(ReanimationType::REANIM_STINKY, true);
	}
	if (mApp->mGameMode == GameMode::GAMEMODE_TREE_OF_WISDOM)
	{
		ReanimatorEnsureDefinitionLoaded(ReanimationType::REANIM_ZENGARDEN_FERTILIZER, true);
	}
	if (mApp->mGameMode == GameMode::GAMEMODE_UPSELL)
	{
		TodLoadResources("DelayLoad_Background3");
		TodLoadResources("DelayLoad_Background4");
		TodLoadResources("DelayLoad_Background5");
		TodLoadResources("DelayLoad_ChallengeScreen");
		Zombie::PreloadZombieResources(ZombieType::ZOMBIE_NORMAL);
		Zombie::PreloadZombieResources(ZombieType::ZOMBIE_TRAFFIC_CONE);
		Zombie::PreloadZombieResources(ZombieType::ZOMBIE_PAIL);
		Zombie::PreloadZombieResources(ZombieType::ZOMBIE_ZAMBONI);
		Zombie::PreloadZombieResources(ZombieType::ZOMBIE_POGO);
		Zombie::PreloadZombieResources(ZombieType::ZOMBIE_BALLOON);
		Zombie::PreloadZombieResources(ZombieType::ZOMBIE_CATAPULT);
		Plant::PreloadPlantResources(SeedType::SEED_SQUASH);
		Plant::PreloadPlantResources(SeedType::SEED_THREEPEATER);
		Plant::PreloadPlantResources(SeedType::SEED_MAGNETSHROOM);
		Plant::PreloadPlantResources(SeedType::SEED_LILYPAD);
		Plant::PreloadPlantResources(SeedType::SEED_TORCHWOOD);
		Plant::PreloadPlantResources(SeedType::SEED_SPIKEWEED);
		Plant::PreloadPlantResources(SeedType::SEED_TANGLEKELP);
		Plant::PreloadPlantResources(SeedType::SEED_SUNFLOWER);
		Plant::PreloadPlantResources(SeedType::SEED_PEASHOOTER);
		Plant::PreloadPlantResources(SeedType::SEED_SUNSHROOM);
		Plant::PreloadPlantResources(SeedType::SEED_SUNSHROOM);  // 这里不知为何原版把阳光菇预加载了两次
		Plant::PreloadPlantResources(SeedType::SEED_FLOWERPOT);
		Plant::PreloadPlantResources(SeedType::SEED_PLANTERN);
		Plant::PreloadPlantResources(SeedType::SEED_FUMESHROOM);
		Plant::PreloadPlantResources(SeedType::SEED_CACTUS);
		Plant::PreloadPlantResources(SeedType::SEED_PUFFSHROOM);
		Plant::PreloadPlantResources(SeedType::SEED_SEASHROOM);
		Plant::PreloadPlantResources(SeedType::SEED_CABBAGEPULT);
		Plant::PreloadPlantResources(SeedType::SEED_WALLNUT);
		Plant::PreloadPlantResources(SeedType::SEED_CHOMPER);
	}
	if (mApp->mGameMode == GameMode::GAMEMODE_INTRO)
	{
		TodLoadResources("DelayLoad_Background3");
		TodLoadResources("DelayLoad_Credits");
		Zombie::PreloadZombieResources(ZombieType::ZOMBIE_NORMAL);
		Zombie::PreloadZombieResources(ZombieType::ZOMBIE_TRAFFIC_CONE);
		Zombie::PreloadZombieResources(ZombieType::ZOMBIE_PAIL);
		Zombie::PreloadZombieResources(ZombieType::ZOMBIE_ZAMBONI);
		Plant::PreloadPlantResources(SeedType::SEED_SUNFLOWER);
		Plant::PreloadPlantResources(SeedType::SEED_PEASHOOTER);
		Plant::PreloadPlantResources(SeedType::SEED_SQUASH);
		Plant::PreloadPlantResources(SeedType::SEED_THREEPEATER);
		Plant::PreloadPlantResources(SeedType::SEED_LILYPAD);
		Plant::PreloadPlantResources(SeedType::SEED_TORCHWOOD);
		Plant::PreloadPlantResources(SeedType::SEED_SPIKEWEED);
		Plant::PreloadPlantResources(SeedType::SEED_TANGLEKELP);
	}

	PlaceStreetZombies();

	mBoard->mPreloadTime = max((int)aTimer.GetDuration(), 0);  // [1051] 先转 int 再比较（43A0F6 call GetDuration / 43A0FB call __ftol2_sse / test eax,eax / jle）
	TodTrace("preloading: %d ms", mBoard->mPreloadTime);
	//TodHesitationTrace("CutScene::PreloadResources");  // [1051] 原版没有这个调用（字串不在 exe 里）
}
void CutScene::PlaceStreetZombies()  //0x43A140  // 名字照测试版 PDB：aWave→aWaveIndex
{
	if (mPlacedZombies)
		return;

	mPlacedZombies = true;
	if (mApp->IsFinalBossLevel())
		return;

	// 以下统计出怪列表中各种可预览的僵尸的数量
	int aZombieValueTotal = 0;
	int aTotalZombieCount = 0;
	int aZombieTypeCount[(int)ZombieType::NUM_ZOMBIE_TYPES];
	for (int i = 0; i < (int)ZombieType::NUM_ZOMBIE_TYPES; i++)
		aZombieTypeCount[i] = 0;
	TOD_ASSERT(mBoard->mNumWaves <= MAX_ZOMBIE_WAVES);

	for (int aWaveIndex = 0; aWaveIndex < mBoard->mNumWaves; aWaveIndex++)
	{
		for (int aZombieIndex = 0; aZombieIndex < MAX_ZOMBIES_IN_WAVE; aZombieIndex++)
		{
			ZombieType aZombieType = mBoard->mZombiesInWave[aWaveIndex][aZombieIndex];
			if (aZombieType == ZombieType::ZOMBIE_INVALID)
			{
				break;
			}

			aZombieValueTotal += GetZombieDefinition(aZombieType).mZombieValue;

			if (aZombieType == ZombieType::ZOMBIE_FLAG)
			{
				continue;
			}
			if (aZombieType == ZombieType::ZOMBIE_YETI && !mApp->IsStormyNightLevel())
			{
				continue;
			}
			if (aZombieType == ZombieType::ZOMBIE_BOBSLED && mApp->mGameMode != GameMode::GAMEMODE_CHALLENGE_BOBSLED_BONANZA)
			{
				continue;
			}

			TOD_ASSERT(aZombieType >= 0 && aZombieType < NUM_ZOMBIE_TYPES);  // 断言原文照测试版 438AA0（本函数）第 536 行

			++aZombieTypeCount[aZombieType];
			++aTotalZombieCount;
			if (aZombieType == ZombieType::ZOMBIE_BUNGEE || aZombieType == ZombieType::ZOMBIE_BOBSLED)
			{
				aZombieTypeCount[aZombieType] = 1;  // 蹦极僵尸和雪橇僵尸至多仅允许有 1 只预览僵尸
			}
		}
	}

	// 谁笑到最后关卡，除雪人僵尸外，所有允许出怪的僵尸类型至少计入 1 只僵尸
	if (mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_LAST_STAND)
	{
		for (int aZombieType = 0; aZombieType < (int)ZombieType::NUM_ZOMBIE_TYPES; aZombieType++)
		{
			if (aZombieType != ZombieType::ZOMBIE_YETI && mBoard->mZombieAllowed[aZombieType])
			{
				aZombieTypeCount[aZombieType] = max(aZombieTypeCount[aZombieType], 1);
			}
		}
	}
	if (mBoard->StageHasPool())
	{
		aZombieTypeCount[(int)ZombieType::ZOMBIE_DUCKY_TUBE] = 1;  // 泳池关卡，必定出现鸭子僵尸预览
	}

	// [1051] 原为 bool aZombieGrid[5][5] = { false };（先写第一个字节 0，再从 +1 起 mov dword 清零）。原版 43A558～43A570 由 [esp+1Ch] 起
	//        六个 mov dword 再一个 mov byte（整块 25 个字节一起清零），是 memset。结果相同
	bool aZombieGrid[STREET_GRID_SIZE_X][STREET_GRID_SIZE_Y];
	memset(aZombieGrid, 0, sizeof(aZombieGrid));
	int aPreviewCapacity = 10;
	if (mApp->IsLittleTroubleLevel())
	{
		aPreviewCapacity = 15;
	}
	else if ((mApp->IsStormyNightLevel() && mApp->IsAdventureMode()) || mApp->IsMiniBossLevel())
	{
		aPreviewCapacity = 18;
	}

	// 优先放置较大体型的僵尸，然后再放置较小体型的僵尸
	for (ZombieType aZombieType = ZombieType::ZOMBIE_NORMAL; aZombieType < ZombieType::NUM_ZOMBIE_TYPES; aZombieType = (ZombieType)((int)aZombieType + 1))
	{
		if (aZombieTypeCount[(int)aZombieType] && (Is2x2Zombie(aZombieType) || aZombieType == ZombieType::ZOMBIE_ZAMBONI))
		{
			FindAndPlaceZombie(aZombieType, aZombieGrid);
		}
	}
	for (ZombieType aZombieType = ZombieType::ZOMBIE_NORMAL; aZombieType < ZombieType::NUM_ZOMBIE_TYPES; aZombieType = (ZombieType)((int)aZombieType + 1))
	{
		if (aZombieTypeCount[(int)aZombieType] && !Is2x2Zombie(aZombieType) && aZombieType != ZombieType::ZOMBIE_ZAMBONI)
		{
			int aZombieNumInWave = aZombieTypeCount[(int)aZombieType];
			int aZombiePreviewNum = aZombieNumInWave * aPreviewCapacity / aTotalZombieCount;
			aZombiePreviewNum = ClampInt(aZombiePreviewNum, 1, aZombieNumInWave);
			for (int i = 0; i < aZombiePreviewNum; i++)
			{
				FindAndPlaceZombie(aZombieType, aZombieGrid);
			}
		}
	}
}


































//0x43A690
void CutScene::PlaceLawnItems()
{
	if (mPlacedLawnItems)
	{
		return;
	}
	mPlacedLawnItems = true;




	if (!IsSurvivalRepick())
	{
		mBoard->InitLawnMowers();
		AddFlowerPots();
	}


	if (!IsSurvivalRepick())
	{
		mBoard->PlaceRake();
	}
}

bool CutScene::IsSurvivalRepick()  //0x43A710
{
	if ((mApp->IsSurvivalMode() && mBoard->mChallenge->mSurvivalStage > 0 && mApp->mGameScene == GameScenes::SCENE_LEVEL_INTRO))
	{
		return true;
	}

	return false;
}

bool CutScene::IsNonScrollingCutscene()  //0x43A740
{
	if (
		mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_ICE || 
		mApp->mGameMode == GameMode::GAMEMODE_UPSELL || 
		mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_ZEN_GARDEN ||
		mApp->mGameMode == GameMode::GAMEMODE_TREE_OF_WISDOM || 
		mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_ZOMBIQUARIUM || 
		mApp->IsScaryPotterLevel() || 
		mApp->IsIZombieLevel() || 
		mApp->IsWhackAZombieLevel() ||
		mApp->IsShovelLevel() || 
		mApp->IsSquirrelLevel() || 
		mApp->IsWallnutBowlingLevel())
		return true;
	return false;
}



//0x43A7B0
bool CutScene::IsScrolledLeftAtStart()
{
	if (mBoard->mChallenge->mSurvivalStage > 0 && mApp->IsSurvivalMode())
	{
		return false;  // 非首轮的生存模式的过场，屏幕滚动从屏幕中央开始
	}
	// [1051] 原为只有 IsNonScrollingCutscene() 一个条件。
	//        原版 43A7D3～43A7F5 是内联的 IsShovelLevel、IsSquirrelLevel，43A7F7 呼叫 IsWallnutBowlingLevel，43A802 呼叫 IsNonScrollingCutscene；
	//        测试版 438220 第 722 行同样是这四个条件。
	//        这三种关卡 IsNonScrollingCutscene 里本来就有，所以结果不变
	if (mApp->IsShovelLevel() || mApp->IsSquirrelLevel() || mApp->IsWallnutBowlingLevel() || IsNonScrollingCutscene())
	{
		return false;
	}

	return true;
}

bool CutScene::CanGetPacketUpgrade()  //0x43A820
{
	int aCost = StoreScreen::GetItemCost(StoreItem::STORE_ITEM_PACKET_UPGRADE);
	if (mApp->mPlayerInfo->mPurchases[StoreItem::STORE_ITEM_PACKET_UPGRADE] == PacketUpgrade::PACKET_UPGRADE_6_MAX &&
		mApp->mPlayerInfo->mCoins >= aCost &&
		mApp->mPlayerInfo->mDidntPurchasePacketUpgrade < 2)
	{
		return true;
	}


	return false;

}

bool CutScene::CanGetSecondPacketUpgrade()  //0x43A890
{
	int aCost = StoreScreen::GetItemCost(StoreItem::STORE_ITEM_PACKET_UPGRADE);
	if (mApp->mPlayerInfo->mPurchases[StoreItem::STORE_ITEM_PACKET_UPGRADE] == PacketUpgrade::PACKET_UPGRADE_7_MAX &&
		mApp->mPlayerInfo->mCoins >= aCost &&
		mApp->mPlayerInfo->mDidntPurchasePacketUpgrade < 2)
	{
		return true;
	}


	return false;

}

bool CutScene::CanGetPacketUpgrade(int theUpgradeIndex)
{
	int aCost = StoreScreen::GetItemCost(StoreItem::STORE_ITEM_PACKET_UPGRADE);

	if (
		mApp->mPlayerInfo->mPurchases[StoreItem::STORE_ITEM_PACKET_UPGRADE] == theUpgradeIndex &&  // theUpgradeIndex 从首次为 0 开始计算
		mApp->mPlayerInfo->mCoins >= aCost && 
		mApp->mPlayerInfo->mDidntPurchasePacketUpgrade < 2)
		return true;
	return false;
}


































//0x43A900
void CutScene::StartLevelIntro()
{
	mCutsceneTime = 0;
	mBoard->mSeedBank->Move(SEED_BANK_OFFSET_X, -IMAGE_SEEDBANK->GetHeight());
	mBoard->mMenuButton->mBtnNoDraw = true;
	mApp->mSeedChooserScreen->mMouseVisible = false;
	mApp->mSeedChooserScreen->Move(0, SEED_CHOOSER_OFFSETSCREEN_OFFSET);
	mApp->mSeedChooserScreen->mMenuButton->mBtnNoDraw = true;
	mBoard->mShowShovel = false;
	mBoard->mSeedBank->mCutSceneDarken = 255;
	mPlacedZombies = false;
	mPreloaded = false;
	mPlacedLawnItems = false;
	mApp->mWidgetManager->SetFocus(mBoard);

	bool aRollSod = false;
	if (mApp->IsFirstTimeAdventureMode())
	{
		// 原为 if (IsFirstTimeAdventureMode() && (…)) 一句。测试版行号表：呼叫与 je 在第 780 行、三个比较在第 784 行、之后 6 行没有程式才到 mSodTime（791）＝这个旗标写法（写成一句时 mFogTime = … 的减数次序和 1051 43AFA8 不同：对照建置）。旗标名 aRollSod 是选的（测试版 PDB 不记只在暂存器里的 bool）
		// [1051] 原为先存 int aLevel = mBoard->mLevel。原版 43AABB、43AB96、43ABC8、43AD0B 每次直接比 [edi+5550h]：每句重读成员。结果相同（其间的呼叫都不改 mLevel）
		if (mBoard->mLevel == 1 || mBoard->mLevel == 2 || mBoard->mLevel == 4)
		{
			aRollSod = true;
		}
	}
	if (aRollSod)
	{
		mSodTime = TimeRollSodEnd - TimeRollSodStart;
		mBoard->mSodPosition = 0;
	}
	else
	{
		mSodTime = 0;
		mBoard->mSodPosition = 1000;
	}

	mGraveStoneTime = 0;
	mBoard->mEnableGraveStones = false;
	if (mBoard->StageHasGraveStones())
	{
		if (mApp->IsAdventureMode() && mApp->IsWhackAZombieLevel())
		{
			mGraveStoneTime = 0;
		}
		else if (!IsSurvivalRepick())
		{
			mGraveStoneTime = TimeGraveStoneEnd - TimeGraveStoneStart;
		}
	}

	if (mApp->IsFirstTimeAdventureMode() && mBoard->mLevel <= 2)
	{
		mReadySetPlantTime = 0;
	}
	else if (mApp->IsShovelLevel() ||
		mApp->IsSquirrelLevel() ||
		mApp->IsWallnutBowlingLevel() ||
		mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_ZOMBIQUARIUM ||
		mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_LAST_STAND ||
		mApp->mGameMode == GameMode::GAMEMODE_TREE_OF_WISDOM ||
		mApp->IsIZombieLevel() ||
		mApp->IsWhackAZombieLevel() ||
		mApp->IsScaryPotterLevel())
	{
		mReadySetPlantTime = 0;
	}
	else
	{
		mReadySetPlantTime = TimeReadySetPlantEnd - TimeReadySetPlantStart;
	}

	mLawnMowerTime = 0;
	if (!IsSurvivalRepick())
	{
		mLawnMowerTime = 550;
	}

	bool isRestart = false;
	// [1051] 原为先比 LOST 再比 RESTART。原版 43AB6D 先 cmp eax,3、43AB72 才 cmp eax,2。结果相同
	if (mBoard->mPrevBoardResult == BoardResult::BOARDRESULT_RESTART || mBoard->mPrevBoardResult == BoardResult::BOARDRESULT_LOST)
	{
		isRestart = true;
	}

	if (mApp->IsFirstTimeAdventureMode() && mBoard->mLevel == 11)
	{
		mCrazyDaveDialogStart = 201;
	}
	else if (mApp->IsFirstTimeAdventureMode() && mBoard->mLevel == 12)
	{
		mCrazyDaveDialogStart = 1401;
	}
	else if (mApp->IsFirstTimeAdventureMode() && mBoard->mLevel >= 13 && mBoard->mLevel <= 24 && mBoard->mLevel != 15 && mBoard->mLevel != 20 && mBoard->mLevel != 21 && CanGetPacketUpgrade())
	{
		mCrazyDaveDialogStart = 1501;
	}
	else if (mApp->IsFirstTimeAdventureMode() && mBoard->mLevel >= 16 && mBoard->mLevel <= 24 && mBoard->mLevel != 20 && mBoard->mLevel != 21 && CanGetSecondPacketUpgrade())
	{
		mCrazyDaveDialogStart = 1551;
	}
	else if (mApp->IsWallnutBowlingLevel() && mApp->IsAdventureMode())
	{
		if (mApp->IsFirstTimeAdventureMode())
		{
			mCrazyDaveDialogStart = 2400;
		}
		else
		{
			mCrazyDaveDialogStart = 2411;
			mBoard->mChallenge->mShowBowlingLine = true;
		}
		mBoard->mShowShovel = true;
	}
	else if (mApp->IsFirstTimeAdventureMode() && mBoard->mLevel == 21)
	{
		mCrazyDaveDialogStart = 501;
	}
	else if (mApp->IsWhackAZombieLevel() && mApp->IsAdventureMode())
	{
		mCrazyDaveDialogStart = 401;
	}
	else if (mApp->IsLittleTroubleLevel() && mApp->IsAdventureMode())
	{
		mCrazyDaveDialogStart = 701;
	}
	else if (mApp->IsFirstTimeAdventureMode() && mBoard->mLevel == 31)
	{
		mCrazyDaveDialogStart = 801;
	}
	else if (mApp->IsScaryPotterLevel() && mApp->IsAdventureMode())
	{
		mCrazyDaveDialogStart = 2500;
	}
	else if (mApp->IsStormyNightLevel() && mApp->IsAdventureMode())
	{
		mCrazyDaveDialogStart = 1101;
	}
	else if (mApp->IsFirstTimeAdventureMode() && mBoard->mLevel == 41)
	{
		mCrazyDaveDialogStart = 1201;
	}
	else if (mApp->IsBungeeBlitzLevel() && mApp->IsAdventureMode())
	{
		mCrazyDaveDialogStart = mApp->IsFirstTimeAdventureMode() ? 1301 : 1304;
	}
	else if (!mApp->IsFirstTimeAdventureMode() && mBoard->mLevel == 1)
	{
		mCrazyDaveDialogStart = 1601;
	}
	else if (mApp->mGameMode == GameMode::GAMEMODE_PUZZLE_I_ZOMBIE_1)
	{
		mCrazyDaveDialogStart = 2200;
	}
	else if (mApp->mGameMode == GameMode::GAMEMODE_UPSELL)
	{
		mCrazyDaveDialogStart = 3300;
		mUpsellHideBoard = true;
		mBoard->mMenuButton->mBtnNoDraw = false;
	}
	else if (mApp->mGameMode == GameMode::GAMEMODE_SCARY_POTTER_1 && !mApp->HasBeatenChallenge(GameMode::GAMEMODE_SCARY_POTTER_1))
	{
		mCrazyDaveDialogStart = 3000;
	}
	else if (mApp->IsFinalBossLevel() && mApp->IsAdventureMode() && !isRestart)
	{
		mCrazyDaveDialogStart = 2300;
	}
	else if (mApp->mGameMode == GameMode::GAMEMODE_TREE_OF_WISDOM)
	{
		if (mApp->mPlayerInfo->mPurchases[(int)StoreItem::STORE_ITEM_TREE_FOOD] < PURCHASE_COUNT_OFFSET)
		{
			mCrazyDaveDialogStart = 3200;
			mBoard->mStoreButton->mBtnNoDraw = true;
		}
	}
	if (mCrazyDaveDialogStart != -1)
	{
		mCrazyDaveTime = TimeEarlyDaveLeaveEnd - TimePanRightStart;
		if (mApp->IsFinalBossLevel() && mApp->IsAdventureMode())
		{
			mCrazyDaveTime += 4000;
		}
	}

	if (mBoard->StageHasFog())
	{
		mFogTime = TimeFogRollIn - mSodTime - mLawnMowerTime - TimeReadySetPlantStart + 2000;
	}
	else
	{
		mFogTime = 0;
	}

	if (mApp->IsFinalBossLevel())
	{
		mBossTime = 4000;
	}
	else
	{
		mBossTime = 0;
	}

	if (IsScrolledLeftAtStart())
	{
		mBoard->Move(220, 0);
	}
	if (IsNonScrollingCutscene() && mCrazyDaveTime == 0)
	{
		CancelIntro();
		return;
	}

	if (mApp->IsFinalBossLevel() || mApp->IsScaryPotterLevel() || mApp->IsWallnutBowlingLevel())
	{
		PreloadResources();
		PlaceLawnItems();
	}

	SexyString aHouseMessage;
	if (mCrazyDaveTime <= 0 && mApp->mGameMode != GameMode::GAMEMODE_INTRO)
	{
		if (mApp->IsSurvivalMode())
		{
			aHouseMessage = mApp->GetCurrentChallengeDef().mChallengeName;
		}
		else if (mApp->IsAdventureMode())
		{
			if (mBoard->mBackground == BackgroundType::BACKGROUND_1_DAY || mBoard->mBackground == BackgroundType::BACKGROUND_2_NIGHT)
			{
				aHouseMessage = TodStringTranslate(_S("[PLAYERS_HOUSE]"));
			}
			else if (mBoard->mBackground == BackgroundType::BACKGROUND_3_POOL || mBoard->mBackground == BackgroundType::BACKGROUND_4_FOG)
			{
				aHouseMessage = TodStringTranslate(_S("[PLAYERS_BACKYARD]"));
			}
			else if (mBoard->mBackground == BackgroundType::BACKGROUND_5_ROOF || mBoard->mBackground == BackgroundType::BACKGROUND_6_BOSS)
			{
				aHouseMessage = TodStringTranslate(_S("[PLAYERS_ROOF]"));
			}
			else
			{
				TOD_ASSERT();
			}
		}
		else
		{
			aHouseMessage = mApp->GetCurrentChallengeDef().mChallengeName;
		}
	}

	aHouseMessage = TodReplaceString(aHouseMessage, _S("{PLAYER}"), mApp->mPlayerInfo->mName);
	if (!aHouseMessage.empty())
	{
		mBoard->DisplayAdvice(aHouseMessage, MessageStyle::MESSAGE_STYLE_HOUSE_NAME, AdviceType::ADVICE_NONE);
	}

	if (mApp->mGameMode == GameMode::GAMEMODE_TREE_OF_WISDOM)
	{
		mApp->mMusic->MakeSureMusicIsPlaying(MusicTune::MUSIC_TUNE_ZEN_GARDEN);
	}
	else if (mApp->mGameMode == GameMode::GAMEMODE_UPSELL)
	{
		mApp->mMusic->StopAllMusic();
	}
	else if (mApp->mGameMode == GameMode::GAMEMODE_INTRO)
	{
		mApp->mMusic->MakeSureMusicIsPlaying(MusicTune::MUSIC_TUNE_POOL_WATERYGRAVES);
	}
	else if (mCrazyDaveTime > 0)
	{
		mApp->mMusic->MakeSureMusicIsPlaying(MusicTune::MUSIC_TUNE_TITLE_CRAZY_DAVE_MAIN_THEME);
	}
	else if (mApp->IsFinalBossLevel())
	{
		mApp->mMusic->StopAllMusic();
	}
	else
	{
		mApp->mMusic->MakeSureMusicIsPlaying(MusicTune::MUSIC_TUNE_CHOOSE_YOUR_SEEDS);
	}
}
void CutScene::StartSeedChooser()
{
	mApp->mSeedChooserScreen->mMouseVisible = true;
	mSeedChoosing = true;
	mApp->mWidgetManager->SetFocus(mApp->mSeedChooserScreen);
}
void CutScene::EndSeedChooser()
{
	mApp->mSeedChooserScreen->mMouseVisible = false;
	mSeedChoosing = false;
	mCutsceneTime = mCrazyDaveTime + TimeSeedChoserSlideOnEnd + 10;
	mApp->mWidgetManager->SetFocus(mBoard);
}
bool CutScene::IsAfterSeedChooser()
{
	return mCutsceneTime > TimeSeedChoserSlideOffStart + mCrazyDaveTime;  // 测试版 438370 只有一句（第 1099 行）：xor edx,edx / cmp / setg dl / mov al,dl
}
bool CutScene::IsBeforePreloading()  //0x43B3A0
{
	if (mApp->mGameScene != GameScenes::SCENE_LEVEL_INTRO)  // 说明见档尾（CutScene::IsBeforePreloading）
	{
		return false;
	}

	return !mPreloaded;
}
void CutScene::CancelIntro()  //0x43B3C0
{
	PreloadResources();
	PlaceStreetZombies();

	if (mCutsceneTime < mCrazyDaveTime + TimePanRightEnd)
	{
		mCutsceneTime = TimeSeedChoserSlideOnEnd + mCrazyDaveTime - 20;

		if (!IsNonScrollingCutscene())
		{

			mBoard->Move(mApp->mWidth - BOARD_IMAGE_WIDTH_OFFSET, 0);
		}

		if (mBoard->mAdvice->mMessageStyle == MessageStyle::MESSAGE_STYLE_HOUSE_NAME)
		{
			mBoard->ClearAdvice(AdviceType::ADVICE_NONE);
		}

		if (mCrazyDaveDialogStart != -1)
		{
			if (mApp->mCrazyDaveState == CrazyDaveState::CRAZY_DAVE_OFF)
			{
				mApp->CrazyDaveEnter();
			}


			mApp->mCrazyDaveMessageIndex = mCrazyDaveDialogStart;
		}

		while (mApp->mCrazyDaveMessageIndex != -1)
		{
			AdvanceCrazyDaveDialog(true);
		}

		if (mBoard->mLevel == 5)
		{

			for (Plant* aPlant = NULL; mBoard->IteratePlants(aPlant); )
			{
				aPlant->Die();
			}

			mBoard->mChallenge->mShowBowlingLine = true;
		}
	}

	mApp->CrazyDaveDie();

	if (mCutsceneTime > mCrazyDaveTime + TimePanLeftStart || !mBoard->ChooseSeedsOnCurrentLevel())
	{
		mCutsceneTime = TimeIntroEnd + mLawnMowerTime + mSodTime + mGraveStoneTime + mCrazyDaveTime + mFogTime + mBossTime + mReadySetPlantTime - 20;  // 将过场时间快进至关卡引入结束时
		PlaceLawnItems();

		if (mApp->IsStormyNightLevel())
		{
			mBoard->mChallenge->mChallengeStateCounter = 0;
		}

		if (mApp->IsFinalBossLevel())
		{
			mBoard->mChallenge->PlayBossEnter();
		}

		if (!mApp->IsChallengeWithoutSeedBank())
		{
			mBoard->mSeedBank->Move(SEED_BANK_OFFSET_X_END, 0);
		}

		mBoard->mEnableGraveStones = true;

		ShowShovel();

		if (mApp->IsFinalBossLevel())
		{
			mApp->mMusic->StartGameMusic();
		}

		if (mBoard->mFogBlownCountDown > 0)
		{
			mBoard->mFogBlownCountDown = 0;
			mBoard->mFogOffset = 0;
		}

		if (mBoard->mTutorialState != TutorialState::TUTORIAL_ZEN_GARDEN_PICKUP_WATER)
		{
			mBoard->mMenuButton->mBtnNoDraw = false;
		}

		mApp->mSoundSystem->StopFoley(FoleyType::FOLEY_DIGGER);
	}
}
int CutScene::CalcPosition(int theTimeStart, int theTimeEnd, int thePositionStart, int thePositionEnd)  // 测试版没有它的函数体；行号表在 CancelIntro（到第 1204 行）与 AddGraveStoneParticles（第 1212 行起）之间空 7 行（含后者的标头一行），位置是推测的
{
	return TodAnimateCurve(theTimeStart, theTimeEnd, mCutsceneTime, thePositionStart, thePositionEnd, TodCurves::CURVE_EASE_IN_OUT);
}
//0x43B6A0
void CutScene::AddGraveStoneParticles()
{
	for (GridItem* aGridItem = NULL; mBoard->IterateGridItems(aGridItem); )
	{
		if (aGridItem->mGridItemType == GridItemType::GRIDITEM_GRAVESTONE)
		{
			aGridItem->AddGraveStoneParticles();
		}
	}
}

void CutScene::AddFlowerPots()  //0x43B6F0
{
	int aPotColumns = 0;

	if (mBoard->mLevel == 41)
	{
		aPotColumns = 5;
	}
	else if (mBoard->mLevel == 42)
	{
		aPotColumns = 4;
	}
	else if (mBoard->mLevel >= 43 && mBoard->mLevel <= 50)
	{
		aPotColumns = 3;
	}
	else if (mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_COLUMN)
	{
		aPotColumns = 8;
	}
	else if (mBoard->StageHasRoof())
	{
		aPotColumns = 3;
	}

	for (int x = 0; x < aPotColumns; x++)
	{
		for (int y = 0; y < MAX_GRIDSIZEY; y++)
		{
			if (mBoard->CanPlantAt(x, y, SeedType::SEED_FLOWERPOT) == PlantingReason::PLANTING_OK)
			{
				Plant* aPlant = mBoard->mPlants.DataArrayAlloc();  // 原为 mBoard->NewPlant(…)。测试版 439070 第 1253 行呼叫 DataArrayAlloc、第 1255 行呼叫 PlantInitialize，中间存 mIsOnBoard：NewPlant 的内容直接写在这里（测试版不跨档内联）；1051 43B78B／43B7A0 同样两个呼叫
				aPlant->mIsOnBoard = true;
				aPlant->PlantInitialize(x, y, SeedType::SEED_FLOWERPOT, SeedType::SEED_NONE);
			}
		}
	}
}





void CutScene::AnimateBoard()  //0x43B7D0
{
	int aTimeEarlyDaveLeaveEnd = TimeEarlyDaveLeaveEnd;  // 写在最前面：原版 43B7D3 第一个载入就是 [6AA228]（存进堆叠）
	int aTimePanRightStart = TimePanRightStart + mCrazyDaveTime;
	int aTimePanRightEnd = TimePanRightEnd + mCrazyDaveTime;
	int aTimePanLeftStart = TimePanLeftStart + mCrazyDaveTime;
	int aTimePanLeftEnd = TimePanLeftEnd + mCrazyDaveTime;
	// [1051] 原为在下面的判断里直接读 TimeEarlyDaveEnterEnd／TimeEarlyDaveLeaveEnd。原版 43B80F、43B7D3 一开始就读 [6AA220]／[6AA228]
	//        （edi 与堆叠），43B89B、43B8B8 才比较（中间隔着 CrazyDaveEnter 等呼叫）
	int aTimeEarlyDaveEnterEnd = TimeEarlyDaveEnterEnd;

	// ====================================================================================================
	// ▲ 疯狂戴夫动态的更新
	// ====================================================================================================
	if (mCrazyDaveTime > 0)
	{
		if (mCutsceneTime == TimeEarlyDaveEnterStart)
		{
			mApp->CrazyDaveEnter();
			if (mApp->mGameMode == GameMode::GAMEMODE_UPSELL)
			{
				Reanimation* aDaveReanim = mApp->ReanimationTryToGet(mApp->mCrazyDaveReanimID);
				aDaveReanim->PlayReanim("anim_enterup", REANIM_PLAY_ONCE_AND_HOLD, 0, 12);
				aDaveReanim->SetPosition(150, 70);
			}
		}

		if (mCutsceneTime == aTimeEarlyDaveEnterEnd && mCrazyDaveDialogStart != -1)
		{
			mApp->CrazyDaveTalkIndex(mCrazyDaveDialogStart);
			mCrazyDaveDialogStart = -1;
		}

		if (mCutsceneTime == aTimeEarlyDaveLeaveEnd && IsNonScrollingCutscene())
		{
			mCutsceneTime = aTimePanLeftEnd;
		}
	}

	// ====================================================================================================
	// ▲ 关卡界面右移的更新
	// ====================================================================================================
	// [1051] 原为 ?:（neg / sbb / and）。原版 43B8D5 mov esi,0DCh 在 call IsScrolledLeftAtStart 之前，43B8E1 jne / 43B8E3 xor esi,esi，先设再改写。结果相同
	int aBoardOffset = BOARD_OFFSET;
	if (!IsScrolledLeftAtStart())
		aBoardOffset = 0;
	if (mCutsceneTime <= aTimePanRightStart)
	{
		mBoard->Move(aBoardOffset, 0);
	}
	if (mCutsceneTime > aTimePanRightStart && mCutsceneTime <= aTimePanRightEnd)
	{
		int aPanOffset = CalcPosition(aTimePanRightStart, aTimePanRightEnd, -aBoardOffset, BOARD_IMAGE_WIDTH_OFFSET - mApp->mWidth);
		mBoard->Move(-aPanOffset, 0);
	}
	
	// ====================================================================================================
	// ▲ 选卡界面动态的更新
	// ====================================================================================================
	if (mBoard->ChooseSeedsOnCurrentLevel())
	{
		int aTimeSeedChoserSlideOnStart = TimeSeedChoserSlideOnStart + mCrazyDaveTime;
		int aTimeSeedChoserSlideOnEnd = TimeSeedChoserSlideOnEnd + mCrazyDaveTime;
		// [1051] 原为先存 SeedChooserScreen* aSeedChoser = mApp->mSeedChooserScreen;。原版 43B977、43B9B6、43B9C8、43B9FF、43BA28
		//        每一句都由 [ebp]（mApp）重读 [+774h]，推测没有这个区域变量（中间的呼叫不改 mSeedChooserScreen，结果相同）
		// ====================================================================================================
		// △ 选卡界面滑出
		// ====================================================================================================
		if (mCutsceneTime > aTimeSeedChoserSlideOnStart && mCutsceneTime <= aTimeSeedChoserSlideOnEnd)
		{
			mApp->mSeedChooserScreen->Move(0, CalcPosition(aTimeSeedChoserSlideOnStart, aTimeSeedChoserSlideOnEnd, SEED_CHOOSER_OFFSETSCREEN_OFFSET, 0));
			mApp->mSeedChooserScreen->mMenuButton->mY = CalcPosition(aTimeSeedChoserSlideOnStart, aTimeSeedChoserSlideOnEnd, -50, MENU_BUTTON_TOP_OFFSET);
			mApp->mSeedChooserScreen->mMenuButton->mBtnNoDraw = false;
		}
		// ====================================================================================================
		// △ 选卡界面滑落
		// ====================================================================================================
		int aTimeSeedChoserSlideOffStart = TimeSeedChoserSlideOffStart + mCrazyDaveTime;
		int aTimeSeedChoserSlideOffEnd = TimeSeedChoserSlideOffEnd + mCrazyDaveTime;
		if (mCutsceneTime > aTimeSeedChoserSlideOffStart && mCutsceneTime <= aTimeSeedChoserSlideOffEnd)
		{
			mApp->mSeedChooserScreen->Move(0, CalcPosition(aTimeSeedChoserSlideOffStart, aTimeSeedChoserSlideOffEnd, 0, SEED_CHOOSER_OFFSETSCREEN_OFFSET));
			mApp->mSeedChooserScreen->mMenuButton->mDisabled = true;
		}
	}

	// ====================================================================================================
	// ▲ 关卡界面左移的更新
	// ====================================================================================================
	if (mCutsceneTime > aTimePanLeftStart)
	{
		int aPanOffset = CalcPosition(aTimePanLeftStart, aTimePanLeftEnd, BOARD_IMAGE_WIDTH_OFFSET - mApp->mWidth, 0);
		mBoard->Move(-aPanOffset, 0);
	}

	// ====================================================================================================
	// ▲ 卡槽动态的更新
	// ====================================================================================================
	int aTimePrepareEnd = 0;
	if (!mBoard->ChooseSeedsOnCurrentLevel())
	{
		aTimePrepareEnd = mBossTime + mFogTime + mGraveStoneTime + mSodTime - TimeSeedChoserSlideOnStart + TimePanLeftEnd;
	}
	int aTimeSeedBankOnStart = TimeSeedBankOnStart + aTimePrepareEnd + mCrazyDaveTime;
	int aTimeSeedBankOnEnd = TimeSeedBankOnEnd + aTimePrepareEnd + mCrazyDaveTime;
	if (!mApp->IsChallengeWithoutSeedBank() && mCutsceneTime > aTimeSeedBankOnStart && mCutsceneTime <= aTimeSeedBankOnEnd)
	{
		int aSeedBankY = CalcPosition(aTimeSeedBankOnStart, aTimeSeedBankOnEnd, -IMAGE_SEEDBANK->GetHeight(), 0);
		mBoard->mSeedBank->Move(SEED_BANK_OFFSET_X, aSeedBankY);
	}
	int aTimeSeedBankRightStart = TimeSeedBankRightStart + mCrazyDaveTime;
	int aTimeSeedBankRightEnd = TimeSeedBankRightEnd + mCrazyDaveTime;
	if (mCutsceneTime > aTimeSeedBankRightStart)
	{
		int aSeedBankX = CalcPosition(aTimeSeedBankRightStart, aTimeSeedBankRightEnd, SEED_BANK_OFFSET_X, SEED_BANK_OFFSET_X_END);
		// 原为先存 int aDarken 再写进 mCutSceneDarken。测试版 4391B0 第 1391 行 TodAnimateCurve（4394A6）与存入（4394B4）同一行、1392 行 Move：一句
		mBoard->mSeedBank->mCutSceneDarken = TodAnimateCurve(aTimeSeedBankRightStart, aTimeSeedBankRightEnd, mCutsceneTime, 255, 128, TodCurves::CURVE_EASE_OUT);
		mBoard->mSeedBank->Move(aSeedBankX, mBoard->mSeedBank->mY);
	}

	// ====================================================================================================
	// ▲ 冒险模式初期关卡铺草皮的更新
	// ====================================================================================================
	if (mSodTime > 0)
	{
		int aTimeRollSodStart = TimeRollSodStart + mCrazyDaveTime;
		int aTimeRollSodEnd = TimeRollSodEnd + mCrazyDaveTime;
		mBoard->mSodPosition = TodAnimateCurve(aTimeRollSodStart, aTimeRollSodEnd, mCutsceneTime, 0, 1000, TodCurves::CURVE_LINEAR);

		if (mCutsceneTime == aTimeRollSodStart)
		{
			mApp->PlayFoley(FoleyType::FOLEY_DIGGER);
			// 以下十处直接写图层的常数：测试版 4391B0 第 1409～1424 行都是推常数
			//        （439539 push 61A80h〔400000〕、4395BE push 61A81h），CutScene.obj 只有 PlaceAZombie 呼叫 Board::MakeRenderOrder（409D60，在 Board.obj）
			if (mBoard->mLevel == 1)
			{
				mApp->AddReanimation(0, 0, RenderLayer::RENDER_LAYER_TOP, ReanimationType::REANIM_SODROLL);
				mApp->AddTodParticle(35, 348, RenderLayer::RENDER_LAYER_TOP + 1, ParticleEffect::PARTICLE_SOD_ROLL);
			}
			else if (mBoard->mLevel == 2)
			{
				mApp->AddReanimation(0, -102, RenderLayer::RENDER_LAYER_TOP, ReanimationType::REANIM_SODROLL);
				mApp->AddReanimation(0, 111, RenderLayer::RENDER_LAYER_TOP, ReanimationType::REANIM_SODROLL);
				mApp->AddTodParticle(35, 246, RenderLayer::RENDER_LAYER_TOP + 1, ParticleEffect::PARTICLE_SOD_ROLL);
				mApp->AddTodParticle(35, 459, RenderLayer::RENDER_LAYER_TOP + 1, ParticleEffect::PARTICLE_SOD_ROLL);
			}
			else if (mBoard->mLevel == 4)
			{
				mApp->AddReanimation(-3, -198, RenderLayer::RENDER_LAYER_TOP, ReanimationType::REANIM_SODROLL);
				mApp->AddReanimation(-3, 203, RenderLayer::RENDER_LAYER_TOP, ReanimationType::REANIM_SODROLL);
				mApp->AddTodParticle(32, 150, RenderLayer::RENDER_LAYER_TOP + 1, ParticleEffect::PARTICLE_SOD_ROLL);
				mApp->AddTodParticle(32, 551, RenderLayer::RENDER_LAYER_TOP + 1, ParticleEffect::PARTICLE_SOD_ROLL);  // [1051] 原为 511
			}
		}

		if (mCutsceneTime == aTimeRollSodEnd)
		{
			mApp->mSoundSystem->StopFoley(FoleyType::FOLEY_DIGGER);
		}
	}

	// ====================================================================================================
	// ▲ 黑夜关卡出现墓碑的特效的更新
	// ====================================================================================================
	if (mGraveStoneTime > 0)
	{
		int aTimeGraveStoneStart = mSodTime + TimeGraveStoneStart + mCrazyDaveTime;
		if (mCutsceneTime == aTimeGraveStoneStart)
		{
			mBoard->mEnableGraveStones = true;
			AddGraveStoneParticles();
		}
	}

	// ====================================================================================================
	// ▲ 画面开始向左滚动时，创建战场物品
	// ====================================================================================================
	if (mCutsceneTime == aTimePanLeftStart)
	{
		PlaceLawnItems();
	}

	// ====================================================================================================
	// ▲ 每一行小推车的启动的更新
	// ====================================================================================================
	if (!IsSurvivalRepick())
	{
		for (int aGridY = 0; aGridY < MAX_GRIDSIZEY; aGridY++)
		{
			int aTimeLawnMowerStart = TimeLawnMowerStart[aGridY] + mSodTime + mGraveStoneTime + mCrazyDaveTime;
			if (mCutsceneTime > aTimeLawnMowerStart)
			{
				LawnMower* aLawnMower = mBoard->FindLawnMowerInRow(aGridY);
				if (aLawnMower)
				{
					aLawnMower->mVisible = true;
					aLawnMower->mPosX = CalcPosition(aTimeLawnMowerStart, aTimeLawnMowerStart + TimeLawnMowerDuration, -80, -21);
				}
			}
		}
	}

	// ====================================================================================================
	// ▲ 浓雾的更新
	// ====================================================================================================
	if (mBoard->mFogBlownCountDown > 0)
	{
		int aTimeFogRollIn = TimeFogRollIn + mSodTime + mGraveStoneTime + mCrazyDaveTime;
		if (mCutsceneTime > aTimeFogRollIn)
		{
			if (mBoard->mFogBlownCountDown > FOG_CUTSCENE_TIME)
			{
				mBoard->mFogBlownCountDown = FOG_CUTSCENE_TIME;
			}
			mBoard->mFogBlownCountDown--;
		}
	}

	// ====================================================================================================
	// ▲ 暴风雨的更新
	// ====================================================================================================
	// [1051] 原为一个 if 里用 || 合并两个时间点。原版 43BF5A 两支各写一次 STORM_FLASH_2 与 310（43BF65／43BF75、43BF8D／43BF9D）
	if (mApp->IsStormyNightLevel())
	{
		if (mCutsceneTime == aTimePanRightEnd - 1000)
		{
			mBoard->mChallenge->mChallengeState = ChallengeState::STATECHALLENGE_STORM_FLASH_2;
			mBoard->mChallenge->mChallengeStateCounter = 310;
		}
		else if (mCutsceneTime == aTimePanLeftEnd)
		{
			mBoard->mChallenge->mChallengeState = ChallengeState::STATECHALLENGE_STORM_FLASH_2;
			mBoard->mChallenge->mChallengeStateCounter = 310;
		}
	}

	// ====================================================================================================
	// ▲ 僵王博士的入场
	// ====================================================================================================
	if (mBossTime > 0)
	{
		int aTimeBossEnter = TimeReadySetPlantStart + mLawnMowerTime + mCrazyDaveTime;
		if (mCutsceneTime == aTimeBossEnter)
		{
			mBoard->mChallenge->PlayBossEnter();
		}
	}

	// ====================================================================================================
	// ▲ 僵王博士关卡背景音乐的播放
	// ====================================================================================================
	if (mApp->IsFinalBossLevel() && mCutsceneTime == aTimeSeedBankOnStart)
	{
		mApp->mMusic->StartGameMusic();
	}

	// ====================================================================================================
	// ▲ Ready Set Plant 动画的播放
	// ====================================================================================================
	int aTimeReadySetPlant = TimeReadySetPlantStart + mLawnMowerTime + mSodTime + mGraveStoneTime + mCrazyDaveTime + mFogTime + mBossTime;
	if (mReadySetPlantTime > 0 && mCutsceneTime == aTimeReadySetPlant)
	{
		mApp->AddReanimation(400, 324, RenderLayer::RENDER_LAYER_SCREEN_FADE, ReanimationType::REANIM_READYSETPLANT);  // 原为 Board::MakeRenderOrder(RENDER_LAYER_SCREEN_FADE, 0, 0)：测试版 AnimateBoard 直接推常数，没有呼叫 409D60
		mApp->PlaySample(SOUND_READYSETPLANT);
		if (!mApp->IsFinalBossLevel())
		{
			mApp->mMusic->FadeOut(150);
		}
	}
	if (mReadySetPlantTime == 0 && mCutsceneTime == aTimeReadySetPlant - 2000)
	{
		if (!mApp->IsFinalBossLevel())
		{
			mApp->mMusic->FadeOut(200);
		}
	}

	// ====================================================================================================
	// ▲ 将选卡界面移动至顶层显示
	// ====================================================================================================
	mApp->mSeedChooserScreen->mParent->BringToFront(mApp->mSeedChooserScreen);
}
































//0x43C140
void CutScene::ShowShovel()
{
	if (mApp->IsWhackAZombieLevel() || 
		mApp->IsWallnutBowlingLevel() || 
		mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_BEGHOULED || 
		mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_BEGHOULED_TWIST ||
		mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_ZEN_GARDEN ||
		mApp->mGameMode == GameMode::GAMEMODE_TREE_OF_WISDOM ||  // [1051] 上游这两行的顺序相反；原版先比 32h 再比 17h（43C1A8、43C1AD）
		mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_ZOMBIQUARIUM ||
		mApp->IsIZombieLevel())
		return;




	if (!mApp->IsFirstTimeAdventureMode() || mBoard->mLevel > 4)
	{
		mBoard->mShowShovel = true;
	}
}
bool CutScene::IsInShovelTutorial()  //0x43C1E0
{
	if (
		mBoard->mTutorialState == TutorialState::TUTORIAL_SHOVEL_PICKUP || 
		mBoard->mTutorialState == TutorialState::TUTORIAL_SHOVEL_DIG || 
		mBoard->mTutorialState == TutorialState::TUTORIAL_SHOVEL_KEEP_DIGGING)
	{
		return true;
	}


	return false;

}

void CutScene::Update()  //0x43C200
{
	if (mPreUpdatingBoard)
		return;

	// 更新疯狂戴夫
	if (IsShowingCrazyDave() && (!mBoard->mPaused || mApp->mGameMode != GameMode::GAMEMODE_UPSELL))
	{
		mApp->UpdateCrazyDave();
	}

	if (mBoard->mPaused)
		return;

	// 僵尸进家过场的更新
	if (mApp->mGameScene == GameScenes::SCENE_ZOMBIES_WON)
	{
		mCutsceneTime += 10;
		UpdateZombiesWon();
		return;
	}

	if (mApp->mGameScene != GameScenes::SCENE_LEVEL_INTRO || mBoard->mDrawCount == 0)
		return;

	// 进行预加载
	if (!mPreloaded)
	{
		PreloadResources();
	}
	// 放置预览僵尸
	if (!mPlacedZombies)
	{
		PlaceStreetZombies();
	}
	// 放置战场物品
	if (IsNonScrollingCutscene() || !mBoard->ChooseSeedsOnCurrentLevel())
	{
		PlaceLawnItems();
	}

	// 选卡之前的更新
	bool aCutsceneTimeStop = false;
	if (mSeedChoosing || mApp->mCrazyDaveMessageIndex != -1 || IsInShovelTutorial())
	{
		aCutsceneTimeStop = true;
	}
	if (mApp->mGameMode == GameMode::GAMEMODE_UPSELL)
	{
		UpdateUpsell();
		if (mApp->mCrazyDaveState != CrazyDaveState::CRAZY_DAVE_OFF && mApp->mCrazyDaveState != CrazyDaveState::CRAZY_DAVE_ENTERING)
		{
			aCutsceneTimeStop = true;
		}
	}
	if (mApp->mGameMode == GameMode::GAMEMODE_INTRO)
	{
		mCutsceneTime += 10;
		UpdateIntro();
		return;
	}
	if (!aCutsceneTimeStop)
	{
		mCutsceneTime += 10;
		if (mCutsceneTime == TimeSeedChoserSlideOnEnd + mCrazyDaveTime && mBoard->ChooseSeedsOnCurrentLevel())
		{
			StartSeedChooser();
		}
	}

	// 过场结束的判定
	int aTimeStart = TimeIntroEnd + mLawnMowerTime + mSodTime + mGraveStoneTime + mCrazyDaveTime + mFogTime + mBossTime + mReadySetPlantTime;
	if (mCutsceneTime >= aTimeStart)
	{
		mBoard->RemoveCutsceneZombies();
		if (mBoard->mTutorialState != TutorialState::TUTORIAL_ZEN_GARDEN_PICKUP_WATER)
		{
			mBoard->mMenuButton->mBtnNoDraw = false;
		}

		ShowShovel();
		mApp->StartPlaying();
		return;
	}

	AnimateBoard();
}











//0x43C3C0
void CutScene::StartZombiesWon()
{
	mCutsceneTime = 0;
	mBoard->mMenuButton->mBtnNoDraw = true;
	mBoard->mShowShovel = false;
	mApp->mMusic->StopAllMusic();
	mBoard->StopAllZombieSounds();
	mApp->PlaySample(SOUND_LOSEMUSIC);
}

bool CutScene::ShowZombieWalking()
{
	if (mCutsceneTime > LostTimePanRightStart)
		return true;
	return false;
}
void CutScene::UpdateZombiesWon()  //0x43C410  // 名字照测试版 PDB：aFlagsStr→aFlagStr
{
	// 画面滚动
	if (mCutsceneTime > LostTimePanRightStart && mCutsceneTime <= LostTimePanRightEnd)
	{
		// [1051] 终点原为 LostTimePanRightEnd。原版 43C442 比较读 [6A5004]（LostTimePanRightEnd），43C44A 引数另读 [6A4FFC]（TimePanRightEnd），两个都是 3500
		mBoard->Move(CalcPosition(LostTimePanRightStart, TimePanRightEnd, 0, BOARD_OFFSET), 0);
	}

	// 啃食脑子的音效
	if (mCutsceneTime == LostTimeBrainGraphicStart - 400 || mCutsceneTime == LostTimeBrainGraphicStart - 900)
	{
		mApp->PlayFoley(FoleyType::FOLEY_CHOMP);
	}

	// 食脑的动画及惨叫的音效
	if (mCutsceneTime == LostTimeBrainGraphicStart)
	{
		ReanimatorEnsureDefinitionLoaded(ReanimationType::REANIM_ZOMBIES_WON, true);
		int aRenderPosition = RenderLayer::RENDER_LAYER_SCREEN_FADE;  // 原为 Board::MakeRenderOrder(RENDER_LAYER_SCREEN_FADE, 0, 0)。测试版 439920 第 1753 行 4399C8 直接 push 0DBBA0h，没有呼叫 409D60
		Reanimation* aReanimation = mApp->AddReanimation(-BOARD_OFFSET, 0, aRenderPosition, ReanimationType::REANIM_ZOMBIES_WON);
		aReanimation->mAnimRate = 12.0f;
		aReanimation->mLoopType = ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD;
		// 原为一句 aReanimation->GetTrackInstanceByName("fullscreen")->mTrackColor = Color::Black;。测试版 439920：1756 call GetTrackInstanceByName、
		//        1757 才存四个分量；原版 43C576～43C57F 由轨道的起点加 4Ch 存：先存区域变数
		ReanimatorTrackInstance* aTrackInstance = aReanimation->GetTrackInstanceByName("fullscreen");
		aTrackInstance->mTrackColor = Color::Black;
		mZombiesWonReanimID = mApp->ReanimationGetID(aReanimation);
		aReanimation->SetFramesForLayer("ZombiesWon");
		mApp->PlayFoley(FoleyType::FOLEY_SCREAM);
	}

	// 食脑动画开始抖动
	// 下面三处原为一句 mApp->ReanimationGet(mZombiesWonReanimID)->…(…);。测试版 439920：1765／1766、1771／1772、1777／1778，
	//        ReanimationGet 与后面的呼叫各在一行：先存区域变数
	if (mCutsceneTime == LostTimeBrainGraphicShake)
	{
		Reanimation* aReanim = mApp->ReanimationGet(mZombiesWonReanimID);
		aReanim->SetShakeOverride("ZombiesWon", 1.0f);
	}
	// 食脑动画结束抖动
	if (mCutsceneTime == LostTimeBrainGraphicCancelShake)
	{
		Reanimation* aReanim = mApp->ReanimationGet(mZombiesWonReanimID);
		aReanim->SetShakeOverride("ZombiesWon", 0.0f);
	}
	// 食脑动画结束
	if (mCutsceneTime == LostTimeBrainGraphicEnd)
	{
		Reanimation* aReanim = mApp->ReanimationGet(mZombiesWonReanimID);
		aReanim->SetFramesForLayer("anim_screen");
	}

	// 过场结束，游戏失败
	if (mCutsceneTime == LostTimeEnd)
	{
		if (mApp->IsSurvivalMode())
		{
			int aFlagsCompleted = mBoard->GetSurvivalFlagsCompleted();
			SexyString aFlagStr = mApp->Pluralize(aFlagsCompleted, _S("[ONE_FLAG]"), _S("[COUNT_FLAGS]"));
			SexyString aStr = TodReplaceString(_S("[SURVIVAL_DEATH_MESSAGE]"), _S("{FLAGS}"), aFlagStr);
			GameOverDialog* aDialog = new GameOverDialog(aStr, true);
			mApp->AddDialog(Dialogs::DIALOG_GAME_OVER, aDialog);
		}
		else
		{
			GameOverDialog* aDialog = new GameOverDialog(_S(""), false);
			mApp->AddDialog(Dialogs::DIALOG_GAME_OVER, aDialog);
		}
	}
}
bool CutScene::IsCutSceneOver()
{
	TOD_ASSERT(mApp->mGameScene == SCENE_ZOMBIES_WON);  // 断言原文照测试版 4384F0
	if (mCutsceneTime >= LostTimeEnd)
		return true;
	return false;
}




//0x43C910
void CutScene::ZombieWonClick()
{
	if (IsCutSceneOver() || mApp->mTodCheatKeys)
	{
		mApp->EndLevel();
	}
}

void CutScene::AdvanceCrazyDaveDialog(bool theJustSkipping)  //0x43C950
{
	if (mApp->mGameMode == GameMode::GAMEMODE_UPSELL || mApp->mCrazyDaveMessageIndex == -1)
		return;

	// “拿起铲子开始挖吧”
	if (mApp->mCrazyDaveMessageIndex == 2406 && !theJustSkipping)
	{
		mBoard->SetTutorialState(TutorialState::TUTORIAL_SHOVEL_PICKUP);
		mApp->CrazyDaveLeave();
		return;
	}
	// “这是你的智慧树，我会给你一些肥料让你开始的”
	if (mApp->mCrazyDaveMessageIndex == 3200)
	{
		mApp->mPlayerInfo->mPurchases[(int)StoreItem::STORE_ITEM_TREE_FOOD] = PURCHASE_COUNT_OFFSET + 5;
		mBoard->mMenuButton->mBtnNoDraw = false;
		mBoard->mStoreButton->mBtnNoDraw = false;
	}

	// 推进戴夫对话，若不存在下一句则令戴夫退出
	if (!mApp->AdvanceCrazyDaveText())
	{
		mApp->CrazyDaveLeave();
		if (mApp->IsFinalBossLevel() && mApp->IsAdventureMode())
		{
			// [1051] 原为 ReanimationTryToGet。原版是内联的 ReanimationGet（不检查编号是否有效）：AdvanceCrazyDaveDialog 43CA3E～43CA64、
			//        内联进 MouseDown 的 43CF1E～43CF44、内联进 KeyDown 的 43D46B～43D491 都是 and eax,0FFFFh / lea / shl 5 / add [..]，没有 call 453CB0
			Reanimation* aCrazyDaveReanim = mApp->ReanimationGet(mApp->mCrazyDaveReanimID);
			aCrazyDaveReanim->PlayReanim("anim_grab", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 0, 18.0f);

			mApp->mMusic->FadeOut(50);
			if (!theJustSkipping)
			{
				mApp->PlaySample(SOUND_BUNGEE_SCREAM);
			}
		}
		else if (mApp->mGameMode == GameMode::GAMEMODE_TREE_OF_WISDOM)
		{
			mApp->mMusic->MakeSureMusicIsPlaying(MusicTune::MUSIC_TUNE_ZEN_GARDEN);
		}
		// 原为 else { if (ChooseSeedsOnCurrentLevel()) … else if (IsNonScrollingCutscene()) … }。测试版 439CA0：1861 MakeSureMusicIsPlaying、
		//        1863 ChooseSeedsOnCurrentLevel、1867 IsNonScrollingCutscene 各隔 2／4 行（}、else if），中间没有 else 与 { 的位置
		else if (mBoard->ChooseSeedsOnCurrentLevel())
		{
			mApp->mMusic->MakeSureMusicIsPlaying(MusicTune::MUSIC_TUNE_CHOOSE_YOUR_SEEDS);
		}
		else if (IsNonScrollingCutscene())
		{
			mApp->mMusic->FadeOut(50);
		}
		return;
	}

	// 更新为最新的一句话的编号
	// [1051] 原为先存到区域变数 int aMessageIndex = mApp->mCrazyDaveMessageIndex;。原版六处比较每次都经 mApp 重读：
	//        mov reg,[ebp] / mov eax,[reg+850h]（43CB6C、43CB8F、43CBB3、43CD4D、43CD78，43CDBD 直接 cmp），
	//        所以每处直接写 mApp->mCrazyDaveMessageIndex
	// Now_Unused
	if (mApp->mCrazyDaveMessageIndex == 107 || mApp->mCrazyDaveMessageIndex == 2407)
	{
		mBoard->mChallenge->ShovelAddWallnuts();
	}
	// “并且不是铁锹，是短槌” || “我们去玩保龄球！”
	if (mApp->mCrazyDaveMessageIndex == 405 || mApp->mCrazyDaveMessageIndex == 2411)
	{
		mBoard->mChallenge->mShowBowlingLine = true;
	}
	// （推销卡槽）“听起来怎么样”
	if ((mApp->mCrazyDaveMessageIndex == 1503 || mApp->mCrazyDaveMessageIndex == 1553) && !theJustSkipping)
	{
		int aCost = StoreScreen::GetItemCost(StoreItem::STORE_ITEM_PACKET_UPGRADE);
		// [1051] 原为 int aNumPackets = …mPurchases[…]; 与 aNumPackets + 7。原版（内联在 KeyDown）43D63C add esi,6 在建构字串之前、
		//        43D644 add esi,1 在之后（43CC2F、43D0A8 同样）：先加 6，引数再加 1
		int aNumPackets = mApp->mPlayerInfo->mPurchases[(int)StoreItem::STORE_ITEM_PACKET_UPGRADE] + 6;
		SexyString aBodyString = TodReplaceNumberString(_S("[UPGRADE_DIALOG_BODY]"), _S("{SLOTS}"), aNumPackets + 1);
		SexyString aAmountString = mApp->GetMoneyString(aCost);
		// 创建询问是否升级卡槽格数的对话
		Dialog* aDialog = mApp->DoDialog(Dialogs::DIALOG_PURCHASE_PACKET_SLOT, true, aAmountString, aBodyString, _S(""), Dialog::BUTTONS_YES_NO);
		aDialog->mX += 120;
		aDialog->mY += 130;
		mBoard->mCoinBankFadeCount = 100;  // 原为 mBoard->ShowCoinBank(100)。测试版没有带参数的 ShowCoinBank，这里直接写（439F8C mov [eax+55F4h],64h）
		// 等待返回选择的选项
		int aResult = aDialog->WaitForResult();
		if (aResult == Dialog::ID_YES)
		{
			mApp->mPlayerInfo->AddCoins(-aCost);
			mApp->mPlayerInfo->mPurchases[(int)StoreItem::STORE_ITEM_PACKET_UPGRADE]++;
			mApp->WriteCurrentUserConfig();
			mBoard->mSeedBank->UpdateWidth();

			if (mApp->mCrazyDaveMessageIndex == 1503)
			{
				mApp->CrazyDaveTalkIndex(1510);
			}
			else if (mApp->mCrazyDaveMessageIndex == 1553)
			{
				mApp->CrazyDaveTalkIndex(1560);
			}
		}
		else
		{
			mApp->mPlayerInfo->mDidntPurchasePacketUpgrade++;
			if (mApp->mCrazyDaveMessageIndex == 1503)
			{
				mApp->CrazyDaveTalkIndex(1520);
			}
			else if (mApp->mCrazyDaveMessageIndex == 1553)
			{
				mApp->CrazyDaveTalkIndex(1570);
			}
		}
	}
	// “当然不是我，是你！”
	if (mApp->mCrazyDaveMessageIndex == 406)
	{
		mBoard->mEnableGraveStones = true;
		AddGraveStoneParticles();
	}
}















bool CutScene::IsShowingCrazyDave()  // 上游写在 IsInShovelTutorial 与 Update 之间，测试版行号表在那里没有空行；测试版在 AdvanceCrazyDaveDialog 与 MouseDown（呼叫它）之间空 20 行：这里放在 MouseDown 前面（另一个呼叫它的是 Update）
{
	if (mApp->mGameScene == GameScenes::SCENE_LEVEL_INTRO && (mCrazyDaveTime > 0 && mCutsceneTime < TimePanRightEnd + mCrazyDaveTime))
		return true;
	return false;
}

//0x43CE00
void CutScene::MouseDown(int x, int y)  // 名字照测试版 PDB：theX→x、theY→y
{
	if (mApp->mTodCheatKeys && mApp->mGameMode == GameMode::GAMEMODE_UPSELL)
	{
		if (mCrazyDaveCountDown > 1)
		{
			mCrazyDaveCountDown = 1;
		}
	}
	else
	{
		if (IsShowingCrazyDave())
		{
			AdvanceCrazyDaveDialog(false);
		}
		else if (mApp->mTodCheatKeys)
		{
			CancelIntro();
		}
	}
}
void CutScene::KeyDown(KeyCode theKey)  //0x43D280
{
	if (mApp->mGameMode == GameMode::GAMEMODE_UPSELL)
	{
		if (mApp->mTodCheatKeys && theKey == KeyCode::KEYCODE_ESCAPE)
		{
			mCrazyDaveLastTalkIndex = 3316; // “这足够把你的脑子吹到火星，再吹回来！”
			mCrazyDaveCountDown = 1;
		}
		else if (theKey == KeyCode::KEYCODE_SPACE || theKey == KeyCode::KEYCODE_RETURN || theKey == KeyCode::KEYCODE_ESCAPE)
		{
			mApp->CrazyDaveStopSound();
			mApp->PlaySample(SOUND_PAUSE);
			mApp->mMusic->GameMusicPause(true);

			int aResult = mApp->LawnMessageBox(
				Dialogs::DIALOG_MESSAGE, 
				_S("[UPSELL_PAUSE_HEADER]"), 
				_S("[UPSELL_PAUSE_BODY]"), 
				_S("[UPSELL_RESUME_BUTTON]"), 
				_S("[MAIN_MENU_BUTTON]"), 
				Dialog::BUTTONS_YES_NO
			);
			if (aResult == Dialog::ID_NO)
			{
				mApp->KillCreditScreen();
				mApp->DoBackToMain();
			}

			mApp->mMusic->GameMusicPause(false);
		}
	}
	else
	{
		if ((theKey == KeyCode::KEYCODE_SPACE || theKey == KeyCode::KEYCODE_RETURN) && mCrazyDaveTime > 0 && mCutsceneTime < TimePanRightEnd + mCrazyDaveTime)  // [1051] 原为 IsShowingCrazyDave()（多一个 mGameScene == SCENE_LEVEL_INTRO 的判断）
		{
			AdvanceCrazyDaveDialog(false);
		}
		else if (mApp->mTodCheatKeys && (theKey == KeyCode::KEYCODE_SPACE || theKey == KeyCode::KEYCODE_RETURN || theKey == KeyCode::KEYCODE_ESCAPE))
		{
			CancelIntro();
		}
	}
}

//0x43D830
int CutScene::ParseDelayTimeFromMessage()
{
	SexyString aCrazyDaveText = mApp->GetCrazyDaveText(mCrazyDaveLastTalkIndex);
	int anIndex = aCrazyDaveText.find(_S("{DELAY_"));
	if (anIndex != SexyString::npos)
	{
		SexyString aDelayTimeStr = aCrazyDaveText.substr(anIndex + 7, aCrazyDaveText.find(_S("}"), anIndex) - anIndex - 7);  // [1051] 原为 find(_S("}"))（从头找）
		mCrazyDaveCountDown = sexyatoi(aDelayTimeStr.c_str());
		return mCrazyDaveCountDown;
	}
	return 100;
}

//0x43D940
int CutScene::ParseTalkTimeFromMessage()
{
	SexyString aCrazyDaveText = mApp->GetCrazyDaveText(mCrazyDaveLastTalkIndex);
	int anIndex = aCrazyDaveText.find(_S("{TIME_"));
	if (anIndex != -1)
	{
		SexyString aTalkTimeStr = aCrazyDaveText.substr(anIndex + 6, aCrazyDaveText.find(_S("}"), anIndex) - anIndex - 6);  // [1051] 原为 find(_S("}"))（从头找）
		mCrazyDaveCountDown = sexyatoi(aTalkTimeStr.c_str());
		return mCrazyDaveCountDown;
	}
	return 100;
}

//0x43DA50
void CutScene::ClearUpsellBoard()
{
	for (int i = 0; i < MAX_GRIDSIZEY; i++)
	{
		mBoard->mIceTimer[i] = 0;
		mBoard->mIceMinX[i] = BOARD_WIDTH;
	}
	
	mBoard->mZombies.DataArrayFreeAll();
	mBoard->mPlants.DataArrayFreeAll();
	mBoard->mCoins.DataArrayFreeAll();
	mBoard->mProjectiles.DataArrayFreeAll();
	mBoard->mGridItems.DataArrayFreeAll();
	mBoard->mLawnMowers.DataArrayFreeAll();

	for (TodParticleSystem* aParticle = NULL; mBoard->IterateParticles(aParticle); )
	{
		aParticle->ParticleSystemDie();
	}
	for (Reanimation* aReanim = NULL; mBoard->IterateReanimations(aReanim); )
	{
		if (aReanim->mReanimationType != ReanimationType::REANIM_CRAZY_DAVE)
		{
			aReanim->ReanimationDie();
		}
	}
	mBoard->mPoolSparklyParticleID = ParticleSystemID::PARTICLESYSTEMID_NULL;

	if (mUpsellChallengeScreen)
	{
		delete mUpsellChallengeScreen;
		mUpsellChallengeScreen = NULL;
	}
}

void CutScene::AddUpsellZombie(ZombieType theZombieType, int thePixelX, int theGridY)
{
	Zombie* aZombie = mBoard->AddZombieInRow(theZombieType, theGridY, 0);
	aZombie->mPosX = thePixelX;
	aZombie->mPosY = aZombie->GetPosYBasedOnRow(theGridY);
	aZombie->SetRow(theGridY);
	aZombie->mX = (int)aZombie->mPosX;
	aZombie->mY = (int)aZombie->mPosY;
}

//0x43DBA0
void CutScene::LoadIntroBoard()
{
	ClearUpsellBoard();
	mApp->mMuteSoundsForCutscene = true;

	mBoard->NewPlant(0, 1, SeedType::SEED_THREEPEATER, SeedType::SEED_NONE);
	mBoard->NewPlant(0, 2, SeedType::SEED_LILYPAD, SeedType::SEED_NONE);
	mBoard->NewPlant(0, 2, SeedType::SEED_PEASHOOTER, SeedType::SEED_NONE);
	mBoard->NewPlant(0, 3, SeedType::SEED_LILYPAD, SeedType::SEED_NONE);
	mBoard->NewPlant(0, 3, SeedType::SEED_PEASHOOTER, SeedType::SEED_NONE);
	mBoard->NewPlant(0, 4, SeedType::SEED_SUNFLOWER, SeedType::SEED_NONE);
	mBoard->NewPlant(1, 0, SeedType::SEED_THREEPEATER, SeedType::SEED_NONE);
	mBoard->NewPlant(1, 1, SeedType::SEED_SUNFLOWER, SeedType::SEED_NONE);
	mBoard->NewPlant(1, 2, SeedType::SEED_LILYPAD, SeedType::SEED_NONE);
	mBoard->NewPlant(1, 2, SeedType::SEED_SUNFLOWER, SeedType::SEED_NONE);
	mBoard->NewPlant(1, 4, SeedType::SEED_THREEPEATER, SeedType::SEED_NONE);
	mBoard->NewPlant(1, 5, SeedType::SEED_THREEPEATER, SeedType::SEED_NONE);
	mBoard->NewPlant(2, 0, SeedType::SEED_SUNFLOWER, SeedType::SEED_NONE);
	mBoard->NewPlant(2, 1, SeedType::SEED_PEASHOOTER, SeedType::SEED_NONE);
	mBoard->NewPlant(2, 3, SeedType::SEED_LILYPAD, SeedType::SEED_NONE);
	mBoard->NewPlant(2, 3, SeedType::SEED_PEASHOOTER, SeedType::SEED_NONE);
	mBoard->NewPlant(2, 4, SeedType::SEED_SUNFLOWER, SeedType::SEED_NONE);
	mBoard->NewPlant(2, 5, SeedType::SEED_SUNFLOWER, SeedType::SEED_NONE);
	mBoard->NewPlant(3, 0, SeedType::SEED_TORCHWOOD, SeedType::SEED_NONE);
	mBoard->NewPlant(3, 4, SeedType::SEED_THREEPEATER, SeedType::SEED_NONE);
	mBoard->NewPlant(4, 2, SeedType::SEED_LILYPAD, SeedType::SEED_NONE);
	mBoard->NewPlant(4, 2, SeedType::SEED_TORCHWOOD, SeedType::SEED_NONE);
	mBoard->NewPlant(5, 1, SeedType::SEED_TORCHWOOD, SeedType::SEED_NONE);
	mBoard->NewPlant(5, 4, SeedType::SEED_TORCHWOOD, SeedType::SEED_NONE);
	mBoard->NewPlant(5, 5, SeedType::SEED_TORCHWOOD, SeedType::SEED_NONE);
	mBoard->NewPlant(6, 0, SeedType::SEED_SPIKEWEED, SeedType::SEED_NONE);
	mBoard->NewPlant(6, 4, SeedType::SEED_SPIKEWEED, SeedType::SEED_NONE);
	mBoard->NewPlant(7, 1, SeedType::SEED_SPIKEWEED, SeedType::SEED_NONE);
	AddUpsellZombie(ZombieType::ZOMBIE_NORMAL, 460, 0);
	AddUpsellZombie(ZombieType::ZOMBIE_FOOTBALL, 680, 0);
	AddUpsellZombie(ZombieType::ZOMBIE_TRAFFIC_CONE, 730, 0);
	AddUpsellZombie(ZombieType::ZOMBIE_NORMAL, 810, 0);
	AddUpsellZombie(ZombieType::ZOMBIE_TRAFFIC_CONE, 670, 1);
	AddUpsellZombie(ZombieType::ZOMBIE_NORMAL, 740, 1);
	AddUpsellZombie(ZombieType::ZOMBIE_NORMAL, 880, 1);
	AddUpsellZombie(ZombieType::ZOMBIE_NORMAL, 500, 2);
	AddUpsellZombie(ZombieType::ZOMBIE_TRAFFIC_CONE, 680, 2);
	AddUpsellZombie(ZombieType::ZOMBIE_PAIL, 604, 3);
	AddUpsellZombie(ZombieType::ZOMBIE_SNORKEL, 880, 3);
	AddUpsellZombie(ZombieType::ZOMBIE_NORMAL, 600, 4);
	AddUpsellZombie(ZombieType::ZOMBIE_PAIL, 690, 4);
	AddUpsellZombie(ZombieType::ZOMBIE_NORMAL, 780, 4);
	AddUpsellZombie(ZombieType::ZOMBIE_CATAPULT, 730, 5);
	AddUpsellZombie(ZombieType::ZOMBIE_NORMAL, 590, 5);

	mPreUpdatingBoard = true;
	for (int i = 0; i < 100; i++)
	{
		mBoard->Update();
	}
	mPreUpdatingBoard = false;
}

//0x43E890
void CutScene::LoadUpsellBoardPool()
{
	ClearUpsellBoard();
	mApp->mMuteSoundsForCutscene = true;

	mBoard->NewPlant(0, 1, SeedType::SEED_THREEPEATER, SeedType::SEED_NONE);
	mBoard->NewPlant(0, 2, SeedType::SEED_LILYPAD, SeedType::SEED_NONE);
	mBoard->NewPlant(0, 2, SeedType::SEED_PEASHOOTER, SeedType::SEED_NONE);
	mBoard->NewPlant(0, 3, SeedType::SEED_LILYPAD, SeedType::SEED_NONE);
	mBoard->NewPlant(0, 3, SeedType::SEED_PEASHOOTER, SeedType::SEED_NONE);
	mBoard->NewPlant(0, 4, SeedType::SEED_SUNFLOWER, SeedType::SEED_NONE);
	mBoard->NewPlant(1, 0, SeedType::SEED_THREEPEATER, SeedType::SEED_NONE);
	mBoard->NewPlant(1, 1, SeedType::SEED_SUNFLOWER, SeedType::SEED_NONE);
	mBoard->NewPlant(1, 2, SeedType::SEED_LILYPAD, SeedType::SEED_NONE);
	mBoard->NewPlant(1, 2, SeedType::SEED_SUNFLOWER, SeedType::SEED_NONE);
	mBoard->NewPlant(1, 4, SeedType::SEED_THREEPEATER, SeedType::SEED_NONE);
	mBoard->NewPlant(1, 5, SeedType::SEED_THREEPEATER, SeedType::SEED_NONE);
	mBoard->NewPlant(2, 0, SeedType::SEED_SUNFLOWER, SeedType::SEED_NONE);
	mBoard->NewPlant(2, 1, SeedType::SEED_PEASHOOTER, SeedType::SEED_NONE);
	mBoard->NewPlant(2, 3, SeedType::SEED_LILYPAD, SeedType::SEED_NONE);
	mBoard->NewPlant(2, 3, SeedType::SEED_PEASHOOTER, SeedType::SEED_NONE);
	mBoard->NewPlant(2, 4, SeedType::SEED_SUNFLOWER, SeedType::SEED_NONE);
	mBoard->NewPlant(2, 5, SeedType::SEED_SUNFLOWER, SeedType::SEED_NONE);
	mBoard->NewPlant(3, 4, SeedType::SEED_THREEPEATER, SeedType::SEED_NONE);
	mBoard->NewPlant(4, 0, SeedType::SEED_TORCHWOOD, SeedType::SEED_NONE);
	mBoard->NewPlant(4, 2, SeedType::SEED_LILYPAD, SeedType::SEED_NONE);
	mBoard->NewPlant(4, 2, SeedType::SEED_TORCHWOOD, SeedType::SEED_NONE);
	mBoard->NewPlant(5, 1, SeedType::SEED_TORCHWOOD, SeedType::SEED_NONE);
	mBoard->NewPlant(5, 4, SeedType::SEED_TORCHWOOD, SeedType::SEED_NONE);
	mBoard->NewPlant(5, 5, SeedType::SEED_TORCHWOOD, SeedType::SEED_NONE);
	mBoard->NewPlant(6, 0, SeedType::SEED_SPIKEWEED, SeedType::SEED_NONE);
	mBoard->NewPlant(6, 3, SeedType::SEED_TANGLEKELP, SeedType::SEED_NONE);
	mBoard->NewPlant(6, 4, SeedType::SEED_SPIKEWEED, SeedType::SEED_NONE);
	mBoard->NewPlant(6, 5, SeedType::SEED_SQUASH, SeedType::SEED_NONE);
	mBoard->NewPlant(7, 1, SeedType::SEED_SPIKEWEED, SeedType::SEED_NONE);
	AddUpsellZombie(ZombieType::ZOMBIE_NORMAL, 460, 0);
	AddUpsellZombie(ZombieType::ZOMBIE_ZAMBONI, 680, 0);
	AddUpsellZombie(ZombieType::ZOMBIE_TRAFFIC_CONE, 670, 1);
	AddUpsellZombie(ZombieType::ZOMBIE_NORMAL, 740, 1);
	AddUpsellZombie(ZombieType::ZOMBIE_NORMAL, 500, 2);
	AddUpsellZombie(ZombieType::ZOMBIE_TRAFFIC_CONE, 680, 2);
	AddUpsellZombie(ZombieType::ZOMBIE_NORMAL, 604, 3);
	AddUpsellZombie(ZombieType::ZOMBIE_NORMAL, 690, 4);
	AddUpsellZombie(ZombieType::ZOMBIE_NORMAL, 740, 4);
	AddUpsellZombie(ZombieType::ZOMBIE_PAIL, 730, 5);
	AddUpsellZombie(ZombieType::ZOMBIE_NORMAL, 590, 5);

	mPreUpdatingBoard = true;
	for (int i = 0; i < 100; i++)
	{
		mBoard->Update();
	}
	mPreUpdatingBoard = false;
	mApp->mMuteSoundsForCutscene = false;
}

//0x43F310
void CutScene::LoadUpsellBoardFog()
{
	ClearUpsellBoard();
	mApp->mMuteSoundsForCutscene = true;

	mBoard->mBackground = BackgroundType::BACKGROUND_4_FOG;  // [1051] 原版这里没有接着调用 mBoard->LoadBackgroundImages()

	mBoard->NewPlant(0, 1, SeedType::SEED_SUNSHROOM, SeedType::SEED_NONE);
	mBoard->NewPlant(0, 4, SeedType::SEED_SUNSHROOM, SeedType::SEED_NONE);
	mBoard->NewPlant(1, 0, SeedType::SEED_SUNSHROOM, SeedType::SEED_NONE);
	mBoard->NewPlant(1, 1, SeedType::SEED_SUNSHROOM, SeedType::SEED_NONE);
	mBoard->NewPlant(1, 2, SeedType::SEED_LILYPAD, SeedType::SEED_NONE);
	mBoard->NewPlant(1, 2, SeedType::SEED_CACTUS, SeedType::SEED_NONE);
	mBoard->NewPlant(1, 4, SeedType::SEED_SUNSHROOM, SeedType::SEED_NONE);
	mBoard->NewPlant(1, 5, SeedType::SEED_SUNSHROOM, SeedType::SEED_NONE);
	mBoard->NewPlant(2, 0, SeedType::SEED_CACTUS, SeedType::SEED_NONE);
	mBoard->NewPlant(2, 4, SeedType::SEED_CACTUS, SeedType::SEED_NONE);
	mBoard->NewPlant(2, 5, SeedType::SEED_FUMESHROOM, SeedType::SEED_NONE);
	mBoard->NewPlant(3, 1, SeedType::SEED_FUMESHROOM, SeedType::SEED_NONE);
	mBoard->NewPlant(3, 2, SeedType::SEED_LILYPAD, SeedType::SEED_NONE);
	mBoard->NewPlant(3, 3, SeedType::SEED_LILYPAD, SeedType::SEED_NONE);
	mBoard->NewPlant(3, 3, SeedType::SEED_CACTUS, SeedType::SEED_NONE);
	mBoard->NewPlant(3, 5, SeedType::SEED_PUFFSHROOM, SeedType::SEED_NONE);
	mBoard->NewPlant(4, 0, SeedType::SEED_PUFFSHROOM, SeedType::SEED_NONE);
	mBoard->NewPlant(4, 1, SeedType::SEED_MAGNETSHROOM, SeedType::SEED_NONE);
	mBoard->NewPlant(4, 2, SeedType::SEED_SEASHROOM, SeedType::SEED_NONE);
	mBoard->NewPlant(4, 5, SeedType::SEED_PUFFSHROOM, SeedType::SEED_NONE);
	mBoard->NewPlant(5, 1, SeedType::SEED_PUFFSHROOM, SeedType::SEED_NONE);
	mBoard->NewPlant(5, 2, SeedType::SEED_LILYPAD, SeedType::SEED_NONE);
	mBoard->NewPlant(5, 2, SeedType::SEED_PLANTERN, SeedType::SEED_NONE);
	mBoard->NewPlant(5, 3, SeedType::SEED_SEASHROOM, SeedType::SEED_NONE);
	mBoard->NewPlant(6, 2, SeedType::SEED_SEASHROOM, SeedType::SEED_NONE);
	mBoard->NewPlant(6, 3, SeedType::SEED_SEASHROOM, SeedType::SEED_NONE);
	AddUpsellZombie(ZombieType::ZOMBIE_NORMAL, 460, 0);
	AddUpsellZombie(ZombieType::ZOMBIE_NORMAL, 680, 0);
	AddUpsellZombie(ZombieType::ZOMBIE_BALLOON, 780, 0);
	AddUpsellZombie(ZombieType::ZOMBIE_TRAFFIC_CONE, 670, 1);
	AddUpsellZombie(ZombieType::ZOMBIE_BALLOON, 640, 1);
	AddUpsellZombie(ZombieType::ZOMBIE_PAIL, 640, 2);
	AddUpsellZombie(ZombieType::ZOMBIE_TRAFFIC_CONE, 780, 3);
	AddUpsellZombie(ZombieType::ZOMBIE_BALLOON, 704, 4);
	AddUpsellZombie(ZombieType::ZOMBIE_NORMAL, 690, 4);
	AddUpsellZombie(ZombieType::ZOMBIE_PAIL, 590, 5);
	AddUpsellZombie(ZombieType::ZOMBIE_NORMAL, 740, 5);

	mPreUpdatingBoard = true;
	for (int i = 0; i < 100; i++)
	{
		mBoard->Update();
	}
	mPreUpdatingBoard = false;
	mApp->mMuteSoundsForCutscene = false;
}

//0x43FD20
void CutScene::LoadUpsellChallengeScreen()
{
	ClearUpsellBoard();
	mUpsellChallengeScreen = new ChallengeScreen(mApp, ChallengePage::CHALLENGE_PAGE_CHALLENGE);
}

//0x43FD90
void CutScene::LoadUpsellBoardRoof()
{
	ClearUpsellBoard();
	mApp->mMuteSoundsForCutscene = true;

	mBoard->mBackground = BackgroundType::BACKGROUND_5_ROOF;  // [1051] 原版这里没有接着调用 mBoard->LoadBackgroundImages()
	mBoard->mPlantRow[0] = PlantRowType::PLANTROW_NORMAL;
	mBoard->mPlantRow[1] = PlantRowType::PLANTROW_NORMAL;
	mBoard->mPlantRow[2] = PlantRowType::PLANTROW_NORMAL;
	mBoard->mPlantRow[3] = PlantRowType::PLANTROW_NORMAL;
	mBoard->mPlantRow[4] = PlantRowType::PLANTROW_NORMAL;
	mBoard->mPlantRow[5] = PlantRowType::PLANTROW_DIRT;
	for (int x = 0; x < GRIDSIZEX; x++)
	{
		for (int y = 0; y < MAX_GRIDSIZEY; y++)
		{
			if (mBoard->mPlantRow[y] == PlantRowType::PLANTROW_DIRT)
			{
				mBoard->mGridSquareType[x][y] = GridSquareType::GRIDSQUARE_DIRT;
			}
			else
			{
				mBoard->mGridSquareType[x][y] = GridSquareType::GRIDSQUARE_GRASS;
			}
		}
	}

	mBoard->NewPlant(0, 0, SeedType::SEED_FLOWERPOT, SeedType::SEED_NONE);
	mBoard->NewPlant(0, 0, SeedType::SEED_CABBAGEPULT, SeedType::SEED_NONE);
	mBoard->NewPlant(0, 1, SeedType::SEED_FLOWERPOT, SeedType::SEED_NONE);
	mBoard->NewPlant(0, 1, SeedType::SEED_CABBAGEPULT, SeedType::SEED_NONE);
	mBoard->NewPlant(0, 2, SeedType::SEED_FLOWERPOT, SeedType::SEED_NONE);
	mBoard->NewPlant(0, 2, SeedType::SEED_SUNFLOWER, SeedType::SEED_NONE);
	mBoard->NewPlant(0, 3, SeedType::SEED_FLOWERPOT, SeedType::SEED_NONE);
	mBoard->NewPlant(0, 3, SeedType::SEED_SUNFLOWER, SeedType::SEED_NONE);
	mBoard->NewPlant(0, 4, SeedType::SEED_FLOWERPOT, SeedType::SEED_NONE);
	mBoard->NewPlant(0, 4, SeedType::SEED_CABBAGEPULT, SeedType::SEED_NONE);
	mBoard->NewPlant(1, 0, SeedType::SEED_FLOWERPOT, SeedType::SEED_NONE);
	mBoard->NewPlant(1, 0, SeedType::SEED_CABBAGEPULT, SeedType::SEED_NONE);
	mBoard->NewPlant(1, 1, SeedType::SEED_FLOWERPOT, SeedType::SEED_NONE);
	mBoard->NewPlant(1, 1, SeedType::SEED_SUNFLOWER, SeedType::SEED_NONE);
	mBoard->NewPlant(1, 2, SeedType::SEED_FLOWERPOT, SeedType::SEED_NONE);
	mBoard->NewPlant(1, 2, SeedType::SEED_CABBAGEPULT, SeedType::SEED_NONE);
	mBoard->NewPlant(1, 3, SeedType::SEED_FLOWERPOT, SeedType::SEED_NONE);
	mBoard->NewPlant(1, 3, SeedType::SEED_CABBAGEPULT, SeedType::SEED_NONE);
	mBoard->NewPlant(1, 4, SeedType::SEED_FLOWERPOT, SeedType::SEED_NONE);
	mBoard->NewPlant(1, 4, SeedType::SEED_SUNFLOWER, SeedType::SEED_NONE);
	mBoard->NewPlant(2, 0, SeedType::SEED_FLOWERPOT, SeedType::SEED_NONE);
	mBoard->NewPlant(2, 0, SeedType::SEED_CABBAGEPULT, SeedType::SEED_NONE);
	mBoard->NewPlant(2, 1, SeedType::SEED_FLOWERPOT, SeedType::SEED_NONE);
	mBoard->NewPlant(2, 1, SeedType::SEED_CABBAGEPULT, SeedType::SEED_NONE);
	mBoard->NewPlant(2, 2, SeedType::SEED_FLOWERPOT, SeedType::SEED_NONE);
	mBoard->NewPlant(2, 2, SeedType::SEED_CABBAGEPULT, SeedType::SEED_NONE);
	mBoard->NewPlant(2, 3, SeedType::SEED_FLOWERPOT, SeedType::SEED_NONE);
	mBoard->NewPlant(2, 3, SeedType::SEED_SUNFLOWER, SeedType::SEED_NONE);
	mBoard->NewPlant(2, 4, SeedType::SEED_FLOWERPOT, SeedType::SEED_NONE);
	mBoard->NewPlant(2, 4, SeedType::SEED_CABBAGEPULT, SeedType::SEED_NONE);
	mBoard->NewPlant(3, 1, SeedType::SEED_FLOWERPOT, SeedType::SEED_NONE);
	mBoard->NewPlant(3, 1, SeedType::SEED_CABBAGEPULT, SeedType::SEED_NONE);
	mBoard->NewPlant(3, 2, SeedType::SEED_FLOWERPOT, SeedType::SEED_NONE);
	mBoard->NewPlant(3, 2, SeedType::SEED_CABBAGEPULT, SeedType::SEED_NONE);
	mBoard->NewPlant(3, 3, SeedType::SEED_FLOWERPOT, SeedType::SEED_NONE);
	mBoard->NewPlant(3, 3, SeedType::SEED_SUNFLOWER, SeedType::SEED_NONE);
	mBoard->NewPlant(3, 4, SeedType::SEED_FLOWERPOT, SeedType::SEED_NONE);
	mBoard->NewPlant(3, 4, SeedType::SEED_CABBAGEPULT, SeedType::SEED_NONE);
	mBoard->NewPlant(4, 0, SeedType::SEED_FLOWERPOT, SeedType::SEED_NONE);
	mBoard->NewPlant(4, 0, SeedType::SEED_CHOMPER, SeedType::SEED_NONE);
	mBoard->NewPlant(4, 1, SeedType::SEED_FLOWERPOT, SeedType::SEED_NONE);
	mBoard->NewPlant(4, 1, SeedType::SEED_CHOMPER, SeedType::SEED_NONE);
	mBoard->NewPlant(4, 2, SeedType::SEED_FLOWERPOT, SeedType::SEED_NONE);
	mBoard->NewPlant(4, 2, SeedType::SEED_REPEATER, SeedType::SEED_NONE);
	mBoard->NewPlant(4, 3, SeedType::SEED_FLOWERPOT, SeedType::SEED_NONE);
	mBoard->NewPlant(5, 2, SeedType::SEED_FLOWERPOT, SeedType::SEED_NONE);
	mBoard->NewPlant(5, 2, SeedType::SEED_WALLNUT, SeedType::SEED_NONE);
	mBoard->NewPlant(5, 3, SeedType::SEED_FLOWERPOT, SeedType::SEED_NONE);
	mBoard->NewPlant(5, 3, SeedType::SEED_THREEPEATER, SeedType::SEED_NONE);
	mBoard->NewPlant(5, 4, SeedType::SEED_FLOWERPOT, SeedType::SEED_NONE);
	mBoard->NewPlant(5, 4, SeedType::SEED_WALLNUT, SeedType::SEED_NONE);
	AddUpsellZombie(ZombieType::ZOMBIE_NORMAL, 460, 0);
	AddUpsellZombie(ZombieType::ZOMBIE_NORMAL, 680, 0);
	AddUpsellZombie(ZombieType::ZOMBIE_CATAPULT, 780, 1);
	AddUpsellZombie(ZombieType::ZOMBIE_TRAFFIC_CONE, 670, 1);
	AddUpsellZombie(ZombieType::ZOMBIE_NORMAL, 580, 0);
	AddUpsellZombie(ZombieType::ZOMBIE_NORMAL, 540, 1);
	AddUpsellZombie(ZombieType::ZOMBIE_PAIL, 500, 1);
	AddUpsellZombie(ZombieType::ZOMBIE_PAIL, 640, 2);
	AddUpsellZombie(ZombieType::ZOMBIE_TRAFFIC_CONE, 780, 3);
	AddUpsellZombie(ZombieType::ZOMBIE_NORMAL, 380, 3);
	AddUpsellZombie(ZombieType::ZOMBIE_CATAPULT, 704, 4);
	AddUpsellZombie(ZombieType::ZOMBIE_NORMAL, 690, 4);
	AddUpsellZombie(ZombieType::ZOMBIE_NORMAL, 590, 4);

	mPreUpdatingBoard = true;
	for (int k = 0; k < 100; k++)
	{
		mBoard->Update();
	}
	mPreUpdatingBoard = false;
	mApp->mMuteSoundsForCutscene = false;
}

//0x440D20
void CutScene::UpdateUpsell()
{
	if (!mBoard->mMenuButton->mIsOver && !mBoard->mStoreButton->mIsOver)
	{
		mApp->SetCursor(CURSOR_POINTER);
	}
	if (mApp->mCrazyDaveState == CrazyDaveState::CRAZY_DAVE_OFF || mApp->mCrazyDaveState == CrazyDaveState::CRAZY_DAVE_ENTERING)
		return;

	if (mCrazyDaveLastTalkIndex == -1)
	{
		mApp->CrazyDaveTalkIndex(mCrazyDaveDialogStart);
		mCrazyDaveLastTalkIndex = mCrazyDaveDialogStart;
		mCrazyDaveCountDown = ParseTalkTimeFromMessage();
		return;
	}

	if (mCrazyDaveCountDown > 0)
	{
		mCrazyDaveCountDown--;
	}

	// “呃，你还等什么呢？”
	if (mCrazyDaveLastTalkIndex == 3317)
	{
		if (!mCrazyDaveCountDown)
		{
			mBoard->mStoreButton->Resize(510, 420, 210, 46);
			mBoard->mMenuButton->Resize(510, 480, 210, 46);
			mBoard->mMenuButton->mBtnNoDraw = false;
			mBoard->mStoreButton->mBtnNoDraw = false;
		}
		return;
	}
	// “你想采取行动？”
	if (mCrazyDaveLastTalkIndex == 3311 && mCrazyDaveCountDown == 90)
	{
		mApp->mMusic->MakeSureMusicIsPlaying(MusicTune::MUSIC_TUNE_MINIGAME_LOONBOON);
	}

	if (mCrazyDaveCountDown != 0)
		return;

	if (mApp->mCrazyDaveMessageIndex != -1)
	{
		mCrazyDaveCountDown = ParseDelayTimeFromMessage();
		mApp->CrazyDaveStopTalking();
		return;
	}

	// [1051] 原为 CrazyDaveTalkIndex(mCrazyDaveLastTalkIndex + 1); ++mCrazyDaveLastTalkIndex;。原版 440E69 add edi,1 / push edi / call 454430，
	//        440E72 mov [ebp+3Ch],edi 写回呼叫前算好的值，没有重读成员
	int aNextTalkIndex = mCrazyDaveLastTalkIndex + 1;
	mApp->CrazyDaveTalkIndex(aNextTalkIndex);
	mCrazyDaveLastTalkIndex = aNextTalkIndex;
	mCrazyDaveCountDown = ParseTalkTimeFromMessage();

	// [1051] 原为 switch，前面一句 ReanimationTryToGet(mApp->mCrazyDaveReanimID)。原版 CutScene::UpdateUpsell（440D20）没有跳转表，
	//        照次序逐个比较，每个分支做完都重读 [ebp+3Ch] 再比下一个编号
	//        （440F26 之后到 440F2A、4410C4 之后到 4410C8、4411A2 jmp 4411A6、4411E9 之后到 4411EE……），是一个个独立的 if；
	//        戴夫的动画在用到它的四个分支里各取一次，都是内联的 ReanimationGet（440E97、440F49、4410DE、4411B8 and reg,0FFFFh，没有 call 453CB0）。
	//        这些分支都不写 mCrazyDaveLastTalkIndex，所以独立的 if 与 else if 结果相同
	if (mCrazyDaveLastTalkIndex == 3305)  // “像这个！”
	{
		Reanimation* aCrazyDaveReanim = mApp->ReanimationGet(mApp->mCrazyDaveReanimID);
		Reanimation* aReanimSquash = mApp->AddReanimation(0, 0, 0, ReanimationType::REANIM_SQUASH);
		aReanimSquash->PlayReanim("anim_idle", ReanimLoopType::REANIM_LOOP, 0, 15.0f);
		AttachEffect* anAttachEffect = AttachReanim(aCrazyDaveReanim->GetTrackInstanceByName("Dave_handinghand")->mAttachmentID, aReanimSquash, 92.0f, 387.0f);
		anAttachEffect->mOffset.m00 = 1.2f;  // [1051] 原为 m11
		anAttachEffect->mOffset.m11 = 1.2f;  // [1051] 原为 m22
		aCrazyDaveReanim->Update();
	}
	if (mCrazyDaveLastTalkIndex == 3306)  // “还有这个！”
	{
		Reanimation* aCrazyDaveReanim = mApp->ReanimationGet(mApp->mCrazyDaveReanimID);
		Reanimation* aReanimThreepeater = mApp->AddReanimation(0, 0, 0, ReanimationType::REANIM_THREEPEATER);
		aReanimThreepeater->PlayReanim("anim_idle", ReanimLoopType::REANIM_LOOP, 0, 15.0f);
		// [1051] 原为 for (i = 1..3) 回圈＋StrFormat("anim_head_idle%d")／StrFormat("anim_head%d")；
		// 原版 0x440FB2–0x441042 是三段展开的写法，轨道名是字面值
		Reanimation* aReanimHead1 = mApp->AddReanimation(0, 0, 0, ReanimationType::REANIM_THREEPEATER);
		aReanimHead1->mLoopType = ReanimLoopType::REANIM_LOOP;
		aReanimHead1->mAnimRate = aReanimThreepeater->mAnimRate;
		aReanimHead1->SetFramesForLayer("anim_head_idle1");
		aReanimHead1->AttachToAnotherReanimation(aReanimThreepeater, "anim_head1");
		Reanimation* aReanimHead2 = mApp->AddReanimation(0, 0, 0, ReanimationType::REANIM_THREEPEATER);
		aReanimHead2->mLoopType = ReanimLoopType::REANIM_LOOP;
		aReanimHead2->mAnimRate = aReanimThreepeater->mAnimRate;
		aReanimHead2->SetFramesForLayer("anim_head_idle2");
		aReanimHead2->AttachToAnotherReanimation(aReanimThreepeater, "anim_head2");
		Reanimation* aReanimHead3 = mApp->AddReanimation(0, 0, 0, ReanimationType::REANIM_THREEPEATER);
		aReanimHead3->mLoopType = ReanimLoopType::REANIM_LOOP;
		aReanimHead3->mAnimRate = aReanimThreepeater->mAnimRate;
		aReanimHead3->SetFramesForLayer("anim_head_idle3");
		aReanimHead3->AttachToAnotherReanimation(aReanimThreepeater, "anim_head3");
		AttachEffect* anAttachEffect = AttachReanim(aCrazyDaveReanim->GetTrackInstanceByName("Dave_body1")->mAttachmentID, aReanimThreepeater, 0.0f, 0.0f);
		TodScaleRotateTransformMatrix(anAttachEffect->mOffset, -70, 260, 0.5f, 1.2f, 1.2f);  // [1051] 原为 -50, 230
		aCrazyDaveReanim->Update();
		aReanimThreepeater->Update();
	}
	if (mCrazyDaveLastTalkIndex == 3307)  // “过会儿，我还会添加这个！”
	{
		Reanimation* aCrazyDaveReanim = mApp->ReanimationGet(mApp->mCrazyDaveReanimID);
		Reanimation* aReanimMagnet = mApp->AddReanimation(0, 0, 0, ReanimationType::REANIM_MAGNETSHROOM);
		aReanimMagnet->PlayReanim("anim_idle", ReanimLoopType::REANIM_LOOP, 0, 15.0f);
		TodScaleRotateTransformMatrix(aReanimMagnet->mOverlayMatrix, 0, 0, 0.3f, 1, 1);
		AttachEffect* anAttachEffect = AttachReanim(aCrazyDaveReanim->GetTrackInstanceByName("Dave_pot")->mAttachmentID, aReanimMagnet, 25.0f, 49.0f);  // [1051] 原为 49.0f, 25.0f
		anAttachEffect->mOffset.m00 = 1.2f;  // [1051] 原为 m11
		anAttachEffect->mOffset.m11 = 1.2f;  // [1051] 原为 m22
		aCrazyDaveReanim->Update();
	}
	if (mCrazyDaveLastTalkIndex == 3309)  // “因为我很疯-狂-！！！！”
	{
		Reanimation* aCrazyDaveReanim = mApp->ReanimationGet(mApp->mCrazyDaveReanimID);
		aCrazyDaveReanim->FindSubReanim(ReanimationType::REANIM_THREEPEATER)->ReanimationDie();
		aCrazyDaveReanim->FindSubReanim(ReanimationType::REANIM_MAGNETSHROOM)->ReanimationDie();
	}
	if (mCrazyDaveLastTalkIndex == 3312)  // “我要给你更多战斗！”
	{
		mApp->mMusic->MakeSureMusicIsPlaying(MusicTune::MUSIC_TUNE_MINIGAME_LOONBOON);
		LoadUpsellBoardPool();
		mApp->PlaySample(SOUND_FINALWAVE);
		mUpsellHideBoard = false;
	}
	if (mCrazyDaveLastTalkIndex == 3313)  // “更多的25级的战斗！”
	{
		LoadUpsellBoardFog();
		mApp->PlaySample(SOUND_HUGE_WAVE);
		mUpsellHideBoard = false;
	}
	if (mCrazyDaveLastTalkIndex == 3314)  // “40个迷你游戏&谜题！”
	{
		LoadUpsellChallengeScreen();
		mApp->PlaySample(SOUND_FINALWAVE);
		mUpsellHideBoard = false;
	}
	if (mCrazyDaveLastTalkIndex == 3315)  // “大地科塔！！！”
	{
		ClearUpsellBoard();
		mApp->PlaySample(SOUND_FINALWAVE);
		mUpsellHideBoard = true;
		mApp->AddTodParticle(592, 240, Board::MakeRenderOrder(RenderLayer::RENDER_LAYER_SCREEN_FADE, 0, 0), ParticleEffect::PARTICLE_PERSENT_PICK_UP_ARROW);
	}
	if (mCrazyDaveLastTalkIndex == 3316)  // “这足够把你的脑子吹到火星，再吹回来！”
	{
		LoadUpsellBoardRoof();
		mApp->PlaySample(SOUND_HUGE_WAVE);
		mUpsellHideBoard = false;
	}
	if (mCrazyDaveLastTalkIndex == 3317)  // “呃，你还等什么呢？”
	{
		ClearUpsellBoard();
		mBoard->mMenuButton->mBtnNoDraw = true;
		mUpsellHideBoard = true;
	}
}

//0x441320
void CutScene::DrawUpsell(Graphics* g)
{
	if (mCrazyDaveLastTalkIndex == 3315)  // “大地科塔！”
	{
		Reanimation aReanim;
		aReanim.ReanimationInitializeType(565, 360, ReanimationType::REANIM_FLOWER_POT);
		aReanim.SetFramesForLayer("anim_zengarden");
		aReanim.OverrideScale(1.3f, 1.3f);
		aReanim.Draw(g);
		mBoard->mMenuButton->Draw(g);
		// [1051] 原有一句 aReanim.ReanimationDie();。原版 441400 call GameButton::Draw 之后直接 or esi,-1 / call 4733F0（解构式里的那一次），
		// 只有一次 ReanimationDie；~Reanimation 本来就先 ReanimationDie（mDead 判断，重复呼叫什么都不做）
	}

	if (mUpsellChallengeScreen)
	{
		mUpsellChallengeScreen->Draw(g);
		mBoard->mMenuButton->Draw(g);
	}
}

//0x441480
void CutScene::UpdateIntro()
{
	mBoard->Move(-TodAnimateCurve(TimeIntro_PanRightStart, TimeIntro_PanRightEnd, mCutsceneTime, -100, 100, TodCurves::CURVE_LINEAR), 0);  // [1051] 原版有负号

	if (mCutsceneTime == 10)
	{
		LoadIntroBoard();
	}
	if (mCutsceneTime == TimeIntro_FadeOut)
	{
		mApp->mMusic->FadeOut(250);
	}
	if (mCutsceneTime == TimeIntro_LogoEnd)
	{
		int aRenderPosition = Board::MakeRenderOrder(RenderLayer::RENDER_LAYER_TOP, 0, 0);
		mApp->AddTodParticle(400, 300, aRenderPosition, ParticleEffect::PARTICLE_SCREEN_FLASH);

		mApp->mMuteSoundsForCutscene = false;
		mApp->PlaySample(SOUND_HUGE_WAVE);
		mApp->mMuteSoundsForCutscene = true;
	}
	if (mCutsceneTime == TimeIntro_FadeOut - 200)
	{
		mApp->mMuteSoundsForCutscene = false;
		mApp->PlaySample(SOUND_SIREN);
		mApp->mMuteSoundsForCutscene = true;
	}
	if (mCutsceneTime == TimeIntro_End)
	{
		mApp->PreNewGame(GameMode::GAMEMODE_ADVENTURE, false);
	}
}

//0x441590
void CutScene::DrawIntro(Graphics* g)
{
	// [1051] 原为 mCutsceneTime <= TimeIntro_PanRightStart || mCutsceneTime > TimeIntro_FadeOutEnd。原版 4415B6 只有一个比较（cmp eax,[6A500Ch] / jg 跳过）
	if (mCutsceneTime <= TimeIntro_PanRightStart)
	{
		g->SetColor(Color::Black);
		g->FillRect(-mBoard->mX, -mBoard->mY, BOARD_WIDTH, BOARD_HEIGHT);
	}

	// 绘制“PopCap Games 出品”字样
	int aTimePanRightStart = TimeIntro_PanRightStart - TimeIntro_PresentsFadeIn;
	if (mCutsceneTime > TimeIntro_PresentsFadeIn && mCutsceneTime <= aTimePanRightStart)
	{
		int anAlpha = mCutsceneTime < aTimePanRightStart - 600 ?
					TodAnimateCurve(TimeIntro_PresentsFadeIn, TimeIntro_PresentsFadeIn + 300, mCutsceneTime, 0, 255, TodCurves::CURVE_LINEAR) :
					TodAnimateCurve(aTimePanRightStart - 600, aTimePanRightStart - 300, mCutsceneTime, 255, 0, TodCurves::CURVE_LINEAR);

		// [1051] 颜色原为直接写在引数里的 Color(255, 255, 255, anAlpha)。原版 441641 算完 anAlpha 就先建构颜色，字符串建构之后才复制到引数
		Color aColor(255, 255, 255, anAlpha);
		TodDrawString(
			g,
			_S("[INTRO_PRESENTS]"),
			BOARD_WIDTH / 2 - mBoard->mX,
			310 - mBoard->mY,
			FONT_BRIANNETOD32,  // [1051] 原为 FONT_BRIANNETOD16
			aColor,
			DrawStringJustification::DS_ALIGN_CENTER
		);
	}

	// 绘制“Plants Vs Zombies”的 Logo
	if (mCutsceneTime > TimeIntro_LogoStart && mCutsceneTime <= TimeIntro_PanRightEnd)
	{
		float aScale = TodAnimateCurveFloat(TimeIntro_LogoStart, TimeIntro_LogoEnd, mCutsceneTime, 5, 1, TodCurves::CURVE_EASE_OUT);
		// [1051] 原为 aCenter = aScale * 0.5、int aOffsetX／aOffsetY。原版 4417C3 fild mX / fld qword [400.0] / fsubrp（浮点 400 - mX）、
		//        同一个 400.0 再乘 aScale；441866 mHeight * 0.5 再乘 aScale；44188B 起重读 mX 再算一次 400 - mX
		Rect aRect(BOARD_WIDTH * 0.5f - mBoard->mX - BOARD_WIDTH * 0.5f * aScale, BOARD_HEIGHT * 0.5f - mBoard->mY - 75 * aScale, BOARD_WIDTH * aScale, 150 * aScale);
		g->SetColor(Color(0, 0, 0, 128));
		g->FillRect(aRect);
		Image* aImage = IMAGE_PVZ_LOGO;
		// [1051] 原为 aImage->GetWidth()／GetHeight()。原版 441896 fild [eax+24h]、441866 fild [eax+28h] 直接读成员、没有 call
		TodDrawImageScaledF(g, aImage, BOARD_WIDTH * 0.5f - mBoard->mX - aImage->mWidth * 0.5f * aScale, BOARD_HEIGHT * 0.5f - mBoard->mY - aImage->mHeight * 0.5f * aScale, aScale, aScale);
	}

	if (mCutsceneTime > TimeIntro_FadeOut && mCutsceneTime <= TimeIntro_FadeOutEnd)
	{
		g->SetColor(Color(0, 0, 0, TodAnimateCurve(TimeIntro_FadeOut, TimeIntro_FadeOutEnd, mCutsceneTime, 0, 255, TodCurves::CURVE_LINEAR)));
		g->FillRect(-mBoard->mX, -mBoard->mY, BOARD_WIDTH, BOARD_HEIGHT);
	}

	// [1051] 原版 441919 在最后另有一段：mCutsceneTime > TimeIntro_FadeOutEnd 时 SetColor(Color::Black)、FillRect（上游写在开头那个判断的 || 里；
	//        TimeIntro_PanRightEnd 等于 TimeIntro_FadeOutEnd，这时其他几段都不画，画面与上游相同）
	if (mCutsceneTime > TimeIntro_FadeOutEnd)
	{
		g->SetColor(Color::Black);
		g->FillRect(-mBoard->mX, -mBoard->mY, BOARD_WIDTH, BOARD_HEIGHT);
	}
}

bool CutScene::ShouldRunUpsellBoard()
{
	// [1051] 原为 return (A || B) && !mUpsellHideBoard; 一句。原版没有这个函数的独立函数体；内联之后是先把结果算成一个值再测试
	//        （Board::CanDropLoot 41D2D8 cmp byte [eax+40h],0 / sete al / test al,al / je），所以最后一项是直接 return 的运算式。
	//        比较过三种写法：if ((A || B) && !mUpsellHideBoard) return true; return false;、里面再分一对 if (…) return true; return false;、return !mUpsellHideBoard;——只有第三种让
	//        Coin::Update、Plant::Update、Projectile::Update（都内联了它）完全一致
	if (mApp->mGameMode == GameMode::GAMEMODE_UPSELL || mApp->mGameMode == GameMode::GAMEMODE_INTRO)
		return !mUpsellHideBoard;
	return false;
}

CutScene::~CutScene()  // 测试版的 CutScene 没有解构式：Board::~Board 第 376 行直接 operator delete(mCutScene)（41424B～414252）；1051 内联在 Board::~Board（40888C～4088A5）。位置是选的
{
	if (mUpsellChallengeScreen)
	{
		delete mUpsellChallengeScreen;
		mUpsellChallengeScreen = NULL;  // [1051] 上游没有这一行；原版 40889F mov [esi+44h],ebx（ebx＝0）
	}
	mApp->mMuteSoundsForCutscene = false;
}

// ======== 档尾的说明 ========
// 正文的行有一部分照测试版的行号表排，有些地方没有空行可放说明：那些说明写在这里，按函数分段，
// 正文原处的行尾有记号。
//
// ---- TimePanRightStart ----
// [1051] 下面这些时间都是 static int（照测试版 PDB；TimeIntro_ 开头的名字测试版没有），用到的地方读记忆体（例：CutScene::ZombieWonClick 43C913 cmp ecx,[6AA294]）；三个起点
//        （TimePanRightStart、LostTimePanRightStart、TimeIntro_PresentsFadeIn）与 TimeLawnMowerDuration 没有人写，1051 在用到的地方折成了立即数。
//        方括号里的位址：6A4FFC～6A500C 在 .data，有初值（3500、2000、3500、5500、5890）；6AA220～6AA2C0 在 .bss，由启动时的初始化函数依序计算，
//        算式照原版那一串初始化函数写（64FC70 起：mov eax,[来源] / add eax,常数 / mov [目标],eax / ret，数值相同的没有 add，如 64FCE0；例：64FC70 [6A5000]+2EEh -> [6AA220]，
//        64FCA0 [6A4FFC]+1F4h -> [6AA22C]，64FD70 [6AA254]+3E8h -> [6AA260]，64FD80 TimeLawnMowerStart[0..5] = [6AA248]+12Ch、+0FAh、+0C8h、+96h、+64h、+32h）。
//        所有数值与上游相同，结果相同。
// [1051] .data 那五个（6A4FFC～6A500C：有初值、没有初始化函数、从来没有被写入，用到的地方却读记忆体，例：UpdateIntro 441486 mov edx,[6A500C]）
//        是只依赖根的第一层变数：三个根（TimePanRightStart、LostTimePanRightStart、TimeIntro_PresentsFadeIn）是非 const 的整数，没有人写它们，用到的地方是立即数，
//        但 .data 里仍有它们的值（69FA24、6A1AD0＝1500，6A1AD4＝1000，没有指令引用）；第一层变数的动态初始化折成了静态初值，
//        但读它的地方不再折叠（小型 LTCG 实验：static int A = 1500; static int B = A + 2000; static int C = B + 500; → A 立即数、B 在 .data 读记忆体、C 留初始化函数）。
//        根若是 const（上游的写法），第一层就成了“字面值初值、没人写”的变数，同样被折成立即数。
//        测试版初始化：654050 TimePanRightEnd = TimePanRightStart + 2000、654060 TimeEarlyDaveEnterStart = TimePanRightStart + 500、654250 LostTimePanRightEnd = TimePanRightStart + 2000；没有 TimeIntro_*，两个照数值写。
//
// ---- CutScene::IsBeforePreloading ----
// [1051] 原为 return … == SCENE_LEVEL_INTRO && !mPreloaded; 一句。原版 43B3A9 je / 43B3AB xor al,al / ret，
//        43B3AE xor edx,edx / cmp [eax+34h],dl / sete dl / mov al,dl（第二个出口回传比较结果；内联处 42C370、489670 是 sete al / test al,al）。结果相同
//
// ---- CutScene::PlaceAZombie ----
// [1051] 原为 AddZombieInRow(theZombieType, theGridY, -2)。原版 439179 push 0 / 43917B push ecx（theZombieType）/ 43917C mov ebx,-2，
//        AddZombieInRow（40DDC0，ret 8：两个堆栈参数 theZombieType、theRow）收到的行是 0；theGridY 只用在之后的坐标（43918A imul …,5Ah）。
//        会改变行为：片头僵尸的 mRow 是 0（坐标与绘制顺序都在之后另外设定）
