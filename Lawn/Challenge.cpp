#include "Precompile.h"   
#include "Coin.h"
#include "Board.h"
#include "Plant.h"
#include "Zombie.h"
#include "GridItem.h"
#include "Cutscene.h"
#include "ZenGarden.h"
#include "LawnMower.h"
#include "Challenge.h"
#include "SeedPacket.h"
#include "Projectile.h"
#include "../LawnApp.h"
#include "../Resources.h"
#include "CursorObject.h"
#include "System/Music.h"
#include "ToolTipWidget.h"
#include "MessageWidget.h"
#include "../GameConstants.h"
#include "System/PlayerInfo.h"
#include "Widget/GameButton.h"
#include "Widget/StoreScreen.h"
#include "../Sexy.TodLib/TodDebug.h"
#include "../Sexy.TodLib/TodFoley.h"
#include "../Sexy.TodLib/TodCommon.h"
#include "../SexyAppFramework/Font.h"
#include "../Sexy.TodLib/Reanimator.h"
#include "../SexyAppFramework/Debug.h"
#include "../SexyAppFramework/MTRand.h"
#include "../Sexy.TodLib/TodParticle.h"
#include "../Sexy.TodLib/TodStringFile.h"
#include "../SexyAppFramework/WidgetManager.h"
const int RENDER_GROUP_TREE_BACKGROUND = 1;
const int RENDER_GROUP_TREE_TRUNK = 2;
const int RENDER_GROUP_TREE_GRASS = 3;
const int RENDER_GROUP_TREE_TOP = 4;
const int TREE_CLOUD_MOVE_TIME = 6000;
const int TREE_CLOUD_WAIT_TIME = 2000;
const int SLOT_MACHINE_COST = 25;
const int ART_CHALLEGE_SIZE_Y = 6;
const int ICE_CHALLANGE_DELAY = 3000;
#define BEGHOULED_DELAY_BEFORE_HINT_FLASH 1500
#define BEGHOULED_DELAY_BEFORE_HINT_FLASH_AGAIN 1500
SeedType gArtChallengeWallnut[MAX_GRIDSIZEY][GRIDSIZEX] = {  //0x6A3260
	{SEED_NONE,     SEED_NONE,      SEED_NONE,      SEED_NONE,      SEED_WALLNUT,   SEED_WALLNUT,   SEED_WALLNUT,   SEED_NONE,      SEED_NONE},
	{SEED_NONE,     SEED_NONE,      SEED_NONE,      SEED_WALLNUT,   SEED_NONE,      SEED_NONE,      SEED_NONE,      SEED_WALLNUT,   SEED_NONE},
	{SEED_NONE,     SEED_NONE,      SEED_NONE,      SEED_WALLNUT,   SEED_NONE,      SEED_NONE,      SEED_NONE,      SEED_WALLNUT,   SEED_NONE},
	{SEED_NONE,     SEED_NONE,      SEED_NONE,      SEED_WALLNUT,   SEED_NONE,      SEED_NONE,      SEED_NONE,      SEED_WALLNUT,   SEED_NONE},
	{SEED_NONE,     SEED_NONE,      SEED_NONE,      SEED_NONE,      SEED_WALLNUT,   SEED_WALLNUT,   SEED_WALLNUT,   SEED_NONE,      SEED_NONE},
	{SEED_NONE,     SEED_NONE,      SEED_NONE,      SEED_NONE,      SEED_NONE,      SEED_NONE,      SEED_NONE,      SEED_NONE,      SEED_NONE}
};
SeedType gArtChallengeSunFlower[MAX_GRIDSIZEY][GRIDSIZEX] = {  //0x6A3338
	{SEED_NONE,     SEED_NONE,      SEED_STARFRUIT, SEED_STARFRUIT, SEED_STARFRUIT, SEED_NONE,      SEED_NONE,      SEED_NONE,      SEED_NONE},
	{SEED_NONE,     SEED_STARFRUIT, SEED_WALLNUT,   SEED_WALLNUT,   SEED_WALLNUT,   SEED_STARFRUIT, SEED_NONE,      SEED_NONE,      SEED_NONE},
	{SEED_NONE,     SEED_NONE,      SEED_STARFRUIT, SEED_STARFRUIT, SEED_STARFRUIT, SEED_NONE,      SEED_NONE,      SEED_NONE,      SEED_NONE},
	{SEED_NONE,     SEED_NONE,      SEED_NONE,      SEED_UMBRELLA,  SEED_NONE,      SEED_NONE,      SEED_NONE,      SEED_NONE,      SEED_NONE},
	{SEED_NONE,     SEED_NONE,      SEED_UMBRELLA,  SEED_UMBRELLA,  SEED_UMBRELLA,  SEED_NONE,      SEED_NONE,      SEED_NONE,      SEED_NONE},
	{SEED_NONE,     SEED_NONE,      SEED_NONE,      SEED_NONE,      SEED_NONE,      SEED_NONE,      SEED_NONE,      SEED_NONE,      SEED_NONE}
};
SeedType gArtChallengeStarfruit[MAX_GRIDSIZEY][GRIDSIZEX] = {  //0x6A3410
	{SEED_NONE,     SEED_NONE,      SEED_NONE,      SEED_STARFRUIT, SEED_NONE,      SEED_NONE,      SEED_NONE,      SEED_NONE,      SEED_NONE},
	{SEED_NONE,     SEED_NONE,      SEED_NONE,      SEED_STARFRUIT, SEED_STARFRUIT, SEED_NONE,      SEED_NONE,      SEED_NONE,      SEED_NONE},
	{SEED_NONE,     SEED_STARFRUIT, SEED_STARFRUIT, SEED_STARFRUIT, SEED_STARFRUIT, SEED_STARFRUIT, SEED_STARFRUIT, SEED_NONE,      SEED_NONE},
	{SEED_NONE,     SEED_NONE,      SEED_NONE,      SEED_STARFRUIT, SEED_STARFRUIT, SEED_STARFRUIT, SEED_NONE,      SEED_NONE,      SEED_NONE},
	{SEED_NONE,     SEED_NONE,      SEED_NONE,      SEED_STARFRUIT, SEED_NONE,      SEED_NONE,      SEED_STARFRUIT, SEED_NONE,      SEED_NONE},
	{SEED_NONE,     SEED_NONE,      SEED_NONE,      SEED_NONE,      SEED_NONE,      SEED_NONE,      SEED_NONE,      SEED_NONE,      SEED_NONE}
};
Challenge::Challenge()  //0x41F1B0  // 名字照测试版 PDB：aHandleRect→aSlotMachineHandleRect
{
	mApp = (LawnApp*)gSexyAppBase;
	mBoard = mApp->mBoard;
	mBeghouledMouseCapture = false;
	mBeghouledMouseDownX = 0;
	mBeghouledMouseDownY = 0;
	mChallengeStateCounter = 0;
	mConveyorBeltCounter = 0;
	mChallengeScore = 0;
	mChallengeState = STATECHALLENGE_NORMAL;
	mShowBowlingLine = false;
	mLastConveyorSeedType = SEED_NONE;
	mSurvivalStage = 0;
	mSlotMachineRollCount = 0;
	mReanimChallenge = REANIMATIONID_NULL;
	mChallengeGridX = 0;
	mChallengeGridY = 0;
	mScaryPotterPots = 0;
	mBeghouledMatchesThisMove = 0;
	mRainCounter = 0;
	mTreeOfWisdomTalkIndex = 0;
	for (int i = 0; i < NUM_TREE_CLOUDS; i++)
		mReanimCloud[i] = REANIMATIONID_NULL;
	// [1051] 原为 memset(mBeghouledEated, 0, sizeof(mBeghouledEated))。原版 41F218 附近同样是 push 36h／call memset，但之后 41F269 起的
	//        暂存器是“没有推进轮替”的样子（编译器由归零循环做出的 memset 不推进轮替，明写的会推进；单档实验如此）
	for (int aX = 0; aX < 9; aX++)
		for (int aY = 0; aY < 6; aY++)




			mBeghouledEated[aX][aY] = false;
	for (int i = 0; i < (int)BeghouledUpgrade::NUM_BEGHOULED_UPGRADES; i++)




		mBeghouledPurcasedUpgrade[i] = false;


	if (mApp->IsSlotMachineLevel())
	{
		Rect aSlotMachineHandleRect = ShotMachineGetHandleRect();

		ReanimatorEnsureDefinitionLoaded(REANIM_SLOT_MACHINE_HANDLE, true);
		// [1051] 原为整数的 - 377、- 20。原版 41F2BA～41F2E4 fild 之后 fsub qword [20.0]／[377.0]（浮点减法）
		Reanimation* aHandleReanim = mApp->AddReanimation(aSlotMachineHandleRect.mX - 377.0f, aSlotMachineHandleRect.mY - 20.0f, 0, REANIM_SLOT_MACHINE_HANDLE);
		aHandleReanim->mIsAttachment = true;
		aHandleReanim->mAnimRate = 0;
		mReanimChallenge = mApp->ReanimationGetID(aHandleReanim);
	}
}

void Challenge::LoadBeghouledBoardState(BeghouledBoardState* theBoardState)  //0x41F320
{
	for (int i = 0; i < GRIDSIZEX; i++)
		for (int j = 0; j < MAX_GRIDSIZEY; j++)


			theBoardState->mSeedType[i][j] = SEED_NONE;



	for (Plant* aPlant = NULL; mBoard->IteratePlants(aPlant); )
	{
		theBoardState->mSeedType[aPlant->mPlantCol][aPlant->mRow] = aPlant->mSeedType;
	}
}

void Challenge::InitLevel()  //0x41F380
{
	if (mApp->mGameMode == GAMEMODE_CHALLENGE_RAINING_SEEDS)
	{
		mChallengeStateCounter = 100;
		mApp->PlayFoley(FOLEY_RAIN);
	}

	if (mApp->IsStormyNightLevel())
	{
		mChallengeState = STATECHALLENGE_STORM_FLASH_2;
		mChallengeStateCounter = 150;  // [1051] 原为 100
		mApp->PlayFoley(FOLEY_RAIN);
	}

	if (mApp->IsFinalBossLevel())
	{
		mBoard->mSeedBank->AddSeed(SEED_CABBAGEPULT);
		mBoard->mSeedBank->AddSeed(SEED_JALAPENO);
		mBoard->mSeedBank->AddSeed(SEED_CABBAGEPULT);
		mBoard->mSeedBank->AddSeed(SEED_ICESHROOM);
		mConveyorBeltCounter = 1000;
	}

	if (mApp->mGameMode == GAMEMODE_CHALLENGE_ZEN_GARDEN)
	{
		mApp->mZenGarden->mGardenType = GARDEN_MAIN;
		mApp->mZenGarden->ZenGardenInitLevel(false);
	}

	if (mApp->mGameMode == GAMEMODE_CHALLENGE_COLUMN)
	{
		mBoard->mSeedBank->AddSeed(SEED_POTATOMINE);
		mBoard->mSeedBank->AddSeed(SEED_TALLNUT);
		mBoard->mSeedBank->AddSeed(SEED_MELONPULT);
		mBoard->mSeedBank->AddSeed(SEED_MAGNETSHROOM);
		mBoard->mSeedBank->AddSeed(SEED_INSTANT_COFFEE);
		mBoard->mSeedBank->AddSeed(SEED_MELONPULT);
		mConveyorBeltCounter = 1000;
	}

	if (mApp->mGameMode == GAMEMODE_CHALLENGE_INVISIGHOUL)
	{
		mBoard->mSeedBank->AddSeed(SEED_PEASHOOTER);
		mBoard->mSeedBank->AddSeed(SEED_ICESHROOM);
		mConveyorBeltCounter = 1000;
	}

	if (mApp->IsIZombieLevel())
	{
		IZombieInitLevel();
	}

	if (mApp->IsScaryPotterLevel())
	{
		ScaryPotterPopulate();
	}

	if (mApp->IsFirstTimeAdventureMode() && mBoard->mLevel == 5)
	{
		mBoard->NewPlant(5, 1, SEED_PEASHOOTER, SEED_NONE);
		mBoard->NewPlant(7, 2, SEED_PEASHOOTER, SEED_NONE);
		mBoard->NewPlant(6, 3, SEED_PEASHOOTER, SEED_NONE);
	}

	if (mApp->mGameMode == GAMEMODE_CHALLENGE_BEGHOULED_TWIST)
	{
		mChallengeGridX = -1;
		mChallengeGridY = -1;
	}

	if (mApp->mGameMode == GAMEMODE_TREE_OF_WISDOM)
	{
		TreeOfWisdomInit();
	}
}
// 成段的空行让断言落在测试版的行号上（行号是测试版机器码的一部分）。部分函数每一句都照行号表排过；UpdateBeghouled、UpdateSlotMachine、SpawnLevelAward 等只对上一部分；档首到 InitLevel 比测试版晚 24 行、DrawArtChallenge 的 #if 0 之后到 CanPlantAt 晚 7 行、WhackAZombiePlaceGraves 到 PortalStart 晚 53～59 行、TreeOfWisdomLeave 到 TreeOfWisdomCanFeed 晚 10～11 行（这几段没有断言）。增删行数不影响 1051。
void Challenge::StartLevel()  //0x41F6E0
{
	if (mApp->IsWhackAZombieLevel())
	{
		mBoard->mCursorObject->mCursorType = CURSOR_TYPE_HAMMER;
		mBoard->mZombieCountDown = 200;
		mBoard->mZombieCountDownStart = mBoard->mZombieCountDown;
	}
	if (mApp->IsStormyNightLevel())
	{
		mChallengeState = STATECHALLENGE_STORM_FLASH_1;
		mChallengeStateCounter = 400;
	}
	// [1051] 原为先存进区域变量 GameMode aGameMode = mApp->mGameMode;（之后都用 aGameMode）。原版每次都重读：
	// 41F78E cmp dword ptr [eax+7F8h],1Ch、41F84C mov eax,[eax+7F8h] / cmp eax,2Eh、41F918 cmp dword ptr [eax+7F8h],15h ……
	if (mApp->mGameMode == GAMEMODE_CHALLENGE_BOBSLED_BONANZA)
	{
		for (int i = 0; i < MAX_GRIDSIZEY; i++)
		{
			if (mBoard->mPlantRow[i] != PLANTROW_POOL)
			{
				mBoard->mIceMinX[i] = 400;
				mBoard->mIceTimer[i] = 0x7FFFFFFF;
			}
		}
	}
	if (mApp->IsWallnutBowlingLevel())
	{
		mBoard->mZombieCountDown = 200;
		mBoard->mZombieCountDownStart = mBoard->mZombieCountDown;
		mBoard->mSeedBank->AddSeed(SEED_WALLNUT);
		mConveyorBeltCounter = 400;
	}
	// [1051] 上游写在上面那个 if 里。原版 41F81A mov [ebx+5Ch],edi（mConveyorBeltCounter）之后 41F81D 再判断一次
	// IsWallnutBowlingLevel（cmp [eax+768h],0 / cmp ecx,11h / cmp ecx,21h / 第 5 关），成立才 41F848 mov byte [ebx+64h],1
	if (mApp->IsWallnutBowlingLevel())
	{
		mShowBowlingLine = true;
	}
	if (mApp->mGameMode == GAMEMODE_CHALLENGE_SHOVEL || mApp->mGameMode == GAMEMODE_CHALLENGE_SQUIRREL)
	{
		ShovelAddWallnuts();
	}
	if (mApp->IsScaryPotterLevel())
	{
		ScaryPotterStart();
	}
	if (mApp->IsLittleTroubleLevel() || mApp->IsStormyNightLevel() || mApp->IsBungeeBlitzLevel() || mApp->mGameMode == GAMEMODE_CHALLENGE_INVISIGHOUL)
	{
		mBoard->mZombieCountDown = 200;
		mBoard->mZombieCountDownStart = mBoard->mZombieCountDown;
		mConveyorBeltCounter = 200;
	}
	if (mApp->IsSurvivalMode() && mSurvivalStage == 0)
	{
		// [1051] 原为一句 SexyString aMessage = … ? TodReplaceNumberString(…) : … ? TodReplaceNumberString(…) : _S(…);（10 个例外状态）。原版先建空字符串
		//        （状态 0），两支各自建 theText 暂存值、41F9BB／41FA02 call 513720 之后 41FA1B call 403E20 指定给 aMessage（状态 1～4），
		//        无尽那一支 41FA71 call 404330 直接指定：if／else 各自赋值
		SexyString aMessage;
		if (mApp->IsSurvivalNormal(mApp->mGameMode))
			aMessage = TodReplaceNumberString(_S("[ADVICE_SURVIVE_FLAGS]"), _S("{FLAGS}"), SURVIVAL_NORMAL_FLAGS);
		else if (mApp->IsSurvivalHard(mApp->mGameMode))
			aMessage = TodReplaceNumberString(_S("[ADVICE_SURVIVE_FLAGS]"), _S("{FLAGS}"), SURVIVAL_HARD_FLAGS);
		else
			aMessage = _S("[ADVICE_SURVIVE_ENDLESS]");
		mBoard->DisplayAdvice(aMessage, MESSAGE_STYLE_HINT_FAST, ADVICE_SURVIVE_FLAGS);
	}
	if (mApp->mGameMode == GAMEMODE_CHALLENGE_LAST_STAND && mSurvivalStage == 0)
	{
		// [1051] 原为把 TodReplaceNumberString(…) 直接写在 DisplayAdvice 的引数里。原版这一段的例外状态是 5、6（→5），之后另起 7（→-1）、8（→7）：
		//        结果是具名的局部变量（theText 暂存值解构之后它换成状态 7，内联的 SetLabel 的暂存值是 8；41FC5A 才回到 -1）
		SexyString aMessage = TodReplaceNumberString(_S("[ADVICE_SURVIVE_FLAGS]"), _S("{FLAGS}"), LAST_STAND_FLAGS);
		mBoard->DisplayAdvice(aMessage, MESSAGE_STYLE_BIG_MIDDLE_FAST, ADVICE_SURVIVE_FLAGS);
	}
	if (mApp->mGameMode == GAMEMODE_CHALLENGE_ART_CHALLENGE_1)
	{
		mBoard->DisplayAdvice(_S("[ADVICE_FILL_IN_WALLNUTS]"), MESSAGE_STYLE_HINT_FAST, ADVICE_NONE);
	}
	if (mApp->mGameMode == GAMEMODE_CHALLENGE_ART_CHALLENGE_2)
	{
		mBoard->DisplayAdvice(_S("[ADVICE_FILL_IN_SPACES]"), MESSAGE_STYLE_HINT_FAST, ADVICE_NONE);
	}
	if (mApp->mGameMode == GAMEMODE_CHALLENGE_SEEING_STARS)
	{
		mBoard->DisplayAdvice(_S("[ADVICE_FILL_IN_STARFRUIT]"), MESSAGE_STYLE_HINT_FAST, ADVICE_NONE);
	}
	if (mApp->IsSlotMachineLevel())
	{
		mBoard->SetTutorialState(TUTORIAL_SLOT_MACHINE_PULL);
	}
	if (mApp->mGameMode == GAMEMODE_CHALLENGE_BEGHOULED || mApp->mGameMode == GAMEMODE_CHALLENGE_BEGHOULED_TWIST)
	{
		mBoard->mZombieCountDown = 200;
		mBoard->mZombieCountDownStart = mBoard->mZombieCountDown;
		mChallengeStateCounter = 1500;
		BeghouledMakeStartBoard();
		BeghouledUpdateCraters();

		if (mApp->mGameMode == GAMEMODE_CHALLENGE_BEGHOULED)
		{
			mBoard->DisplayAdvice(_S("[ADVICE_BEGHOULED_DRAG_TO_MATCH_3]"), MESSAGE_STYLE_HINT_FAST, ADVICE_NONE);
		}
		else if (mApp->mGameMode == GAMEMODE_CHALLENGE_BEGHOULED_TWIST)
		{
			mBoard->DisplayAdvice(_S("[ADVICE_BEGHOULED_TWIST_TO_MATCH_3]"), MESSAGE_STYLE_HINT_FAST, ADVICE_NONE);
		}
	}
	// 测试版 StartLevel（42B620）第 320 行（42BC01）：call IsFirstTimeAdventureMode / test al,al / je / call IsSquirrelLevel，
	//        结果不用；第 333 行（42BC41）IsFinalBossLevel 为假才 call IsWhackAZombieLevel，结果也不用（两句的本体都没有指令）。
	//        LTCG 把这几个只读的判断内联后整句删掉，1051 没有指令，但推测两句的中间码影响了 41FF5A 的 mov ecx,[eax+7F8h] 排在 je 之前、
	//        PortalStart 之后 eax／ecx／edx 的轮替与字符串暂存的栈格：两句都写上之后 41F6E0 与 1051 逐字节相同。不改变行为
	if (mApp->IsFirstTimeAdventureMode() && mApp->IsSquirrelLevel())
	{
	}
	if (mApp->IsMiniBossLevel())
	{
		mBoard->mZombieCountDown = 100;
		mBoard->mZombieCountDownStart = mBoard->mZombieCountDown;
		mConveyorBeltCounter = 200;
	}
	if (mApp->IsFinalBossLevel() || mApp->IsWhackAZombieLevel())  // 测试版第 333 行，见上
	{
	}
	if (mApp->mGameMode == GAMEMODE_CHALLENGE_PORTAL_COMBAT)
	{
		PortalStart();
	}
	if (mApp->mGameMode == GAMEMODE_CHALLENGE_COLUMN)
	{
		mBoard->mCurrentWave = 9;
		mBoard->mZombieCountDown = 2400;
	}
	if (mApp->mGameMode == GAMEMODE_CHALLENGE_AIR_RAID || mApp->mGameMode == GAMEMODE_CHALLENGE_BOBSLED_BONANZA)
	{
		mBoard->mZombieCountDown = 4500;
	}
	if (mApp->mGameMode == GAMEMODE_CHALLENGE_POGO_PARTY)
	{
		mBoard->mZombieCountDown = 5500;
	}
	if (mApp->mGameMode == GAMEMODE_CHALLENGE_ZOMBIQUARIUM)
	{
		mBoard->DisplayAdvice(_S("[ADVICE_ZOMBIQUARIUM_CLICK_TO_FEED]"), MESSAGE_STYLE_HINT_TALL_FAST, ADVICE_ZOMBIQUARIUM_CLICK_TO_FEED);
		ZombiquariumSpawnSnorkle();
		ZombiquariumSpawnSnorkle();
	}
	if (mApp->IsIZombieLevel())
	{
		IZombieStart();
	}
	if (mApp->IsSquirrelLevel())
	{
		SquirrelStart();
	}
}







//0x420150
bool Challenge::BeghouledTwistValidMove(int theGridX, int theGridY, BeghouledBoardState* theBoardState)
{
	// [1051] 原为 theGridY == -1 || theGridX > 6 || theGridY > 3。1051 的 420190 和 420280 两处都展开了完整检查，先判断 theGridX == -1。
	// 另一处在 UpdateBeghouled（4229F0）内。422B94 先比较 X 和 -1，相等就跳过调用，否则在 422B9D 调用 420150 接着检查。
	// 独立函数只有一个呼叫点（UpdateBeghouled 422B9D），它前面有 422B94 cmp eax,-1 / je：源码的呼叫点没有这个判断，
	//        是 LTCG 把函数开头的 theGridX == -1 搬到了呼叫点；独立函数 420150 里只剩 theGridY == -1、theGridX > 6、theGridY > 3 三项
	if (theGridX == -1 || theGridY == -1 || theGridX > 6 || theGridY > 3)
		return false;
	if (
		theBoardState->mSeedType[theGridX][theGridY] != SEED_NONE && 
		theBoardState->mSeedType[theGridX + 1][theGridY] != SEED_NONE &&
		theBoardState->mSeedType[theGridX][theGridY + 1] != SEED_NONE && 
		theBoardState->mSeedType[theGridX + 1][theGridY + 1] != SEED_NONE)














		return true;
	return false;
}

bool Challenge::BeghouledTwistMoveCausesMatch(int theGridX, int theGridY, BeghouledBoardState* theBoardState)  //0x420190
{
	if (!BeghouledTwistValidMove(theGridX, theGridY, theBoardState))

		return false;

	SeedType aSeed1 = theBoardState->mSeedType[theGridX][theGridY];
	SeedType aSeed2 = theBoardState->mSeedType[theGridX + 1][theGridY];
	SeedType aSeed3 = theBoardState->mSeedType[theGridX][theGridY + 1];
	SeedType aSeed4 = theBoardState->mSeedType[theGridX + 1][theGridY + 1];

	// [1051] 原版的指令次序是 4201E6 [+18h]=aSeed1、4201EC [+0]=aSeed3、4201EF [+4]=aSeed4、4201F3 [+1Ch]=aSeed2；源码的次序照测试版，不照它：
	theBoardState->mSeedType[theGridX][theGridY] = aSeed3;  // 上游是 [+18h]、[+1Ch]、[+4]、[+0]，编出来照那个次序，和原版不同（对照建置）；这里写成 [+0]、[+18h]、[+4]、[+1Ch]（测试版 423D40 的写入次序），编出来和原版相同
	theBoardState->mSeedType[theGridX + 1][theGridY] = aSeed1;
	theBoardState->mSeedType[theGridX][theGridY + 1] = aSeed4;
	theBoardState->mSeedType[theGridX + 1][theGridY + 1] = aSeed2;

	bool aHasMatch = BeghouledBoardHasMatch(theBoardState);  // [1051] 原为 int aHasMatch。原版调用之后直接用 al 返回（没有 movzx / test / setne）


	theBoardState->mSeedType[theGridX][theGridY] = aSeed1;
	theBoardState->mSeedType[theGridX + 1][theGridY] = aSeed2;
	theBoardState->mSeedType[theGridX][theGridY + 1] = aSeed3;
	theBoardState->mSeedType[theGridX + 1][theGridY + 1] = aSeed4;

	return aHasMatch;
}

bool Challenge::BeghouledTwistSquareFromMouse(int theMouseX, int theMouseY, int& theGridX, int& theGridY)  //0x420220  // 名字照测试版 PDB：theX→theMouseX、theY→theMouseY
{
	theGridX = mBoard->PixelToGridX(theMouseX - 40, theMouseY - 40);
	theGridY = mBoard->PixelToGridY(theMouseX - 40, theMouseY - 40);

	if (theGridX == -1 || theGridY == -1 || theGridX > 6 || theGridY > 3)
	{
		theGridX = -1;
		theGridY = -1;
		return false;
	}

	return true;
}

void Challenge::BeghouledTwistMouseDown(int x, int y)  //0x420280
{
	if (mBoard->HasLevelAwardDropped())
		return;



	BeghouledBoardState aBoardState;
	LoadBeghouledBoardState(&aBoardState);



	int aGridX, aGridY;
	if (!BeghouledTwistSquareFromMouse(x, y, aGridX, aGridY) || !BeghouledTwistValidMove(aGridX, aGridY, &aBoardState))
	{
		return;
	}

	Plant* aPlant1 = mBoard->GetTopPlantAt(aGridX, aGridY, TOPPLANT_ANY);
	Plant* aPlant2 = mBoard->GetTopPlantAt(aGridX + 1, aGridY, TOPPLANT_ANY);
	Plant* aPlant3 = mBoard->GetTopPlantAt(aGridX, aGridY + 1, TOPPLANT_ANY);
	Plant* aPlant4 = mBoard->GetTopPlantAt(aGridX + 1, aGridY + 1, TOPPLANT_ANY);

	if (!BeghouledTwistMoveCausesMatch(aGridX, aGridY, &aBoardState))
	{

		aPlant1->mX = mBoard->GridToPixelX(aPlant1->mPlantCol, aPlant1->mRow) + 20;
		aPlant2->mY = mBoard->GridToPixelY(aPlant2->mPlantCol, aPlant2->mRow) + 20;
		aPlant3->mY = mBoard->GridToPixelY(aPlant3->mPlantCol, aPlant3->mRow) - 20;
		aPlant4->mX = mBoard->GridToPixelX(aPlant4->mPlantCol, aPlant4->mRow) - 20;

		mApp->PlayFoley(FOLEY_FLOOP);
		return;
	}

	aPlant1->mPlantCol++;
	aPlant1->mRenderOrder = aPlant1->CalcRenderOrder();

	aPlant2->mRow++;
	aPlant2->mRenderOrder = aPlant2->CalcRenderOrder();

	aPlant3->mRow--;
	aPlant3->mRenderOrder = aPlant3->CalcRenderOrder();

	aPlant4->mPlantCol--;
	aPlant4->mRenderOrder = aPlant4->CalcRenderOrder();

	BeghouledStartFalling(STATECHALLENGE_BEGHOULED_MOVING);
}

void Challenge::BeghouledStartFalling(ChallengeState theChallengeState)  //0x420670  // 名字照测试版 PDB：theState→theChallengeState
{
	mChallengeStateCounter = 100;  // [1051] 上游这两句的次序相反；原版先写计数器再写状态（420673 mov dword ptr [edi+58h],64h / 42067A mov [edi+54h],eax）
	mChallengeState = theChallengeState;

	BeghouledCancelMatchFlashing();  // [1051] 原版有这个呼叫（0x42067D）
	mBoard->ClearAdvice(AdviceType::ADVICE_BEGHOULED_NO_MOVES);
}

void Challenge::BeghouledDragStart(int x, int y)
{
	if (mBoard->HasLevelAwardDropped())
	{
		return;
	}

	mBeghouledMouseCapture = true;
	mBeghouledMouseDownX = x;
	mBeghouledMouseDownY = y;
}

//0x4206E0
bool Challenge::BeghouledIsValidMove(int x1, int y1, int x2, int y2, BeghouledBoardState* theBoardState)  // 名字照测试版 PDB：theFromX→x1、theFromY→y1、theToX→x2、theToY→y2、aSeedTo→aSeedType2
{
	// [1051] 原为一个 if 同时判断范围与 mBeghouledEated。原版 4206E0：范围不符的出口 42074E 和
	if (x1 < 0 || x1 > BEGHOULED_MAX_GRIDSIZEX || x2 < 0 || x2 > BEGHOULED_MAX_GRIDSIZEX ||  // 被吃掉的出口 420746 是两个各自的 return false（420701 push ebx 在范围判断之后）——是两个 if
		y1 < 0 || y1 > BEGHOULED_MAX_GRIDSIZEY || y2 < 0 || y2 > BEGHOULED_MAX_GRIDSIZEY)
	{
		return false;
	}

	if (mBeghouledEated[x1][y1] || mBeghouledEated[x2][y2])
	{
		return false;
	}

	SeedType aSeedFrom = theBoardState->mSeedType[x1][y1];
	SeedType aSeedType2 = theBoardState->mSeedType[x2][y2];

	if (aSeedFrom == SEED_NONE)
	{
		return false;
	}

	theBoardState->mSeedType[x1][y1] = aSeedType2;
	theBoardState->mSeedType[x2][y2] = aSeedFrom;

	bool aValid = BeghouledBoardHasMatch(theBoardState);  // [1051] 原为 int aValid。原版 4206E0：420731 call BeghouledBoardHasMatch 之后直接以 al 回传，没有 movzx / test / setne

	theBoardState->mSeedType[x1][y1] = aSeedFrom;
	theBoardState->mSeedType[x2][y2] = aSeedType2;

	return aValid;
}

void Challenge::BeghouledDragUpdate(int x, int y)  //0x420760  // 名字照测试版 PDB：aGridYFrom→aGridY1、aPlantTo→aPlant2、aPlantFrom→aPlant1
{
	int aDeltaX = x - mBeghouledMouseDownX;
	int aDeltaY = y - mBeghouledMouseDownY;
	// 原为 if (abs(aDeltaX) >= 10 || abs(aDeltaY) >= 10) { … } 包住整个函数体、合法时的一段写在 else 里。测试版 423EA0 的行号：
	if (abs(aDeltaX) < 10 && abs(aDeltaY) < 10)  //        562 判断、567 ClearAdvice，最后一句 652（内联的 BeghouledStartFalling）紧接着函数的右大括号 653——主体不在任何 if 的大括号里；不合法那一支（609～631）之后 636 就是 aPlant2：那一支以 return 结束。逻辑相同（! (a >= 10 || b >= 10) 即 a < 10 && b < 10）
	{
		return;
	}

	mBoard->ClearAdvice(ADVICE_BEGHOULED_DRAG_TO_MATCH_3);
	mBeghouledMouseCapture = false;


	int aGridXFrom = mBoard->PixelToGridX(mBeghouledMouseDownX, mBeghouledMouseDownY);
	int aGridY1 = mBoard->PixelToGridY(mBeghouledMouseDownX, mBeghouledMouseDownY);
	int aGridXTo, aGridYTo;
	// [1051] 原为 aGridXFrom + (aDeltaX > 0 ? 1 : -1) 等。原版 42082A／420844 jle 分两支，各自 add 1／add -1
	// 原为外层两支各自只在内层 if／else 之外写一次另一个坐标（aGridYTo = aGridYFrom; / aGridXTo = aGridXFrom;）。测试版 423F21～423F3D
	//        的行号 579 if、581 X、582 Y、584 else、586 X、590 else、592 if、594 X、595 Y、600 Y：四个叶子各写两个坐标。
	if (abs(aDeltaX) > abs(aDeltaY))  //        1051 420826 mov [esp+14h],edi（aGridYTo）在内层判断之前（两支共同的那一句被提前），上游的写法会在两支后面各存一次
	{
		if (aDeltaX > 0)
		{
			aGridXTo = aGridXFrom + 1;
			aGridYTo = aGridY1;
		}
		else
		{
			aGridXTo = aGridXFrom - 1;
			aGridYTo = aGridY1;
		}
	}
	else
	{
		if (aDeltaY > 0)
		{
			aGridXTo = aGridXFrom;
			aGridYTo = aGridY1 + 1;
		}
		else
		{
			aGridXTo = aGridXFrom;
			aGridYTo = aGridY1 - 1;
		}
	}

	BeghouledBoardState aBoardState;
	LoadBeghouledBoardState(&aBoardState);

	Plant* aPlant1 = mBoard->GetTopPlantAt(aGridXFrom, aGridY1, TOPPLANT_ANY);

	if (!BeghouledIsValidMove(aGridXFrom, aGridY1, aGridXTo, aGridYTo, &aBoardState))
	{
		mBeghouledMouseCapture = false;  // 上游只有上面那一句。1051 420902 mov byte ptr [ecx+8],al（接在 4208FA jne 之后、只在不合法这一支；开头 4207F0 那一句也在）、测试版 423F7C（第 611 行，609 判断的下两行）同样：原版在这一支又写了一次。中间的呼叫都不写这个成员，值本来就是 false，结果相同

		if (aPlant1)
		{
			if (aGridXTo > aGridXFrom)
			{
				aPlant1->mX += 30;
			}
			else if (aGridXTo < aGridXFrom)
			{
				aPlant1->mX -= 30;
			}
			else if (aGridYTo > aGridY1)
			{
				aPlant1->mY += 30;
			}
			else if (aGridYTo < aGridY1)
			{
				aPlant1->mY -= 30;
			}
			mApp->PlayFoley(FOLEY_FLOOP);
		}
		return;
	}

	Plant* aPlant2 = mBoard->GetTopPlantAt(aGridXTo, aGridYTo, TOPPLANT_ANY);

	if (aPlant1)
	{
		aPlant1->mPlantCol = aGridXTo;
		aPlant1->mRow = aGridYTo;
		aPlant1->mRenderOrder = aPlant1->CalcRenderOrder();
	}

	if (aPlant2)
	{
		aPlant2->mPlantCol = aGridXFrom;
		aPlant2->mRow = aGridY1;
		aPlant2->mRenderOrder = aPlant2->CalcRenderOrder();
	}

	BeghouledStartFalling(STATECHALLENGE_BEGHOULED_MOVING);
}

void Challenge::BeghouledRemoveHorizontalMatch(int x, int y, BeghouledBoardState* theBoardState)  //0x420A50  // 名字照测试版 PDB：theGridX→x、theGridY→y
{
	SeedType aSeedType = BeghouledGetPlantAt(x, y, theBoardState);
	do
	{
		Plant* aPlant = mBoard->GetTopPlantAt(x, y, TOPPLANT_ANY);
		if (aPlant)
		{
			aPlant->Die();



		
		}
		x++;
	} while (BeghouledGetPlantAt(x, y, theBoardState) == aSeedType);




}

void Challenge::BeghouledRemoveVerticalMatch(int x, int y, BeghouledBoardState* theBoardState)  //0x420B60  // 名字照测试版 PDB：theGridX→x、theGridY→y
{
	SeedType aSeedType = BeghouledGetPlantAt(x, y, theBoardState);
	do
	{

		Plant* aPlant = mBoard->GetTopPlantAt(x, y, TOPPLANT_ANY);

		if (aPlant)
		{
			aPlant->Die();
		}

		y++;

	} while (BeghouledGetPlantAt(x, y, theBoardState) == aSeedType);



}





void Challenge::BeghouledFallIntoSquare(int x, int y, BeghouledBoardState* theBoardState)  //0x420C60  // 名字照测试版 PDB：theGridX→x、theGridY→y
{
	if (mBeghouledEated[x][y])
		return;

	for (int aGridY = y - 1; aGridY >= 0; aGridY--)
	{
		Plant* aPlant = mBoard->GetTopPlantAt(x, aGridY, TOPPLANT_ANY);
		if (aPlant)
		{
			aPlant->mRow = y;
			aPlant->mRenderOrder = aPlant->CalcRenderOrder();
			theBoardState->mSeedType[x][y] = aPlant->mSeedType;
			theBoardState->mSeedType[x][aGridY] = SEED_NONE;
			BeghouledStartFalling(STATECHALLENGE_BEGHOULED_FALLING);
			break;
		}
	}
}


void Challenge::BeghouledMakePlantsFall(BeghouledBoardState* theBoardState)  //0x420D50
{
	for (int aGridY = BEGHOULED_MAX_GRIDSIZEY - 1; aGridY >= 0; aGridY--)
	{
		for (int aGridX = 0; aGridX < BEGHOULED_MAX_GRIDSIZEX; aGridX++)
		{
			SeedType aSeedType = BeghouledGetPlantAt(aGridX, aGridY, theBoardState);
			if (aSeedType == SEED_NONE)
			{
				BeghouledFallIntoSquare(aGridX, aGridY, theBoardState);
			}
		}
	}
}


void Challenge::BeghouledUpdateCraters()  //0x420DB0
{
	if (mBoard->mSeedBank->mNumPackets != 5)
		return;



	SeedPacket* aSeedPacket = &mBoard->mSeedBank->mSeedPackets[4];
	TOD_ASSERT(aSeedPacket->mPacketType == SEED_BEGHOULED_BUTTON_CRATER);  // 断言原文照测试版 4242A0

	if (BeghouledCanClearCrater())
	{
		aSeedPacket->Activate();  // 原为一句 aSeedPacket->SetActivate(BeghouledCanClearCrater());。测试版 4242A0 第 749／751／755 行：call BeghouledCanClearCrater、jmp SeedPacket::Activate、jmp SeedPacket::Deactivate（测试版 PDB 没有 SetActivate）
	}
	else
	{
		aSeedPacket->Deactivate();
	}
}
//0x420E10
void Challenge::BeghouledClearCrater(int theCount)
{
	mBoard->ClearAdvice(ADVICE_BEGHOULED_USE_CRATER_1);
	mBoard->ClearAdvice(ADVICE_BEGHOULED_USE_CRATER_2);

	for (int aGridX = 0; aGridX < GRIDSIZEX; aGridX++)
	{
		for (int aGridY = 0; aGridY < BEGHOULED_MAX_GRIDSIZEY; aGridY++)
		{
			if (!mBeghouledEated[aGridX][aGridY])  // 原为 if (mBeghouledEated[…]) { … = false; if (--theCount == 0) { … } }；这一段照测试版的行号表排，说明见档尾（Challenge::BeghouledClearCrater）
			{
				continue;
			}
			mBeghouledEated[aGridX][aGridY] = false;
			theCount--;

			if (theCount == 0)
			{
				BeghouledUpdateCraters();
				return;
			}
		}
	}
}
//0x420EF0
void Challenge::BeghouledScore(int x, int y, int theNumPlants, bool theIsHorizontal)  // 名字照测试版 PDB：theGridX→x、theGridY→y
{
	mApp->PlayFoley(FOLEY_ART_CHALLENGE);
	float aPosX = mBoard->GridToPixelX(x, y);
	float aPosY = mBoard->GridToPixelY(x, y);
	// [1051] 原为 aPosX += theNumPlants == 3 ? 80.0f : theNumPlants == 4 ? 120.0f : 160.0f;（aPosY 同）。原版是逐个比较、各加各的。
	if (theIsHorizontal)  // 说明见档尾（Challenge::BeghouledScore）
	{
		if (theNumPlants == 3)
		{
			aPosX += 80.0;
		}
		else if (theNumPlants == 4)
		{
			aPosX += 120.0;
		}
		else
		{
			aPosX += 160.0;
		}
	}
	else
	{
		if (theNumPlants == 3)
		{
			aPosY += 80.0;
		}
		else if (theNumPlants == 4)
		{
			aPosY += 120.0;
		}
		else
		{
			aPosY += 160.0;
		}
	}

	mChallengeScore++;

	if (mBoard->mSeedBank->mNumPackets == 0)
	{
		mBoard->mSeedBank->mSeedPackets[0].SetPacketType(SEED_REPEATER, SEED_NONE);
		mBoard->mSeedBank->mSeedPackets[1].SetPacketType(SEED_FUMESHROOM, SEED_NONE);
		mBoard->mSeedBank->mSeedPackets[2].SetPacketType(SEED_TALLNUT, SEED_NONE);
		mBoard->mSeedBank->mSeedPackets[3].SetPacketType(SEED_BEGHOULED_BUTTON_SHUFFLE, SEED_NONE);
		mBoard->mSeedBank->mNumPackets = 4;
		mBoard->DisplayAdvice(_S("[ADVICE_BEGHOULED_SAVE_SUN]"), MESSAGE_STYLE_HINT_FAST, ADVICE_BEGHOULED_SAVE_SUN);

		if (BeghouledCanClearCrater())
		{

			mBoard->mSeedBank->mSeedPackets[4].SetPacketType(SEED_BEGHOULED_BUTTON_CRATER, SEED_NONE);
			mBoard->mSeedBank->mNumPackets = 5;
		}
	}
	else
	{
		if (!mBoard->mAdvice->IsBeingDisplayed())
		{
			SexyString aMsg = TodReplaceNumberString(_S("[ADVICE_BEGHOULED_MATCH_3]"), _S("{SCORE}"), BEGHOULED_WINNING_SCORE);
			mBoard->DisplayAdvice(aMsg, MESSAGE_STYLE_HINT_FAST, ADVICE_BEGHOULED_MATCH_3);
		}

		if (mChallengeScore >= BEGHOULED_WINNING_SCORE - 5)
		{
			mBoard->DisplayAdvice(_S("[ADVICE_BEGHOULED_ALMOST_THERE]"), MESSAGE_STYLE_HINT_FAST, ADVICE_ALMOST_THERE);
		}
	}

	if (mChallengeScore >= BEGHOULED_WINNING_SCORE)
	{
		mChallengeScore = BEGHOULED_WINNING_SCORE;
		SpawnLevelAward(x, y);
		mBoard->ClearAdvice(ADVICE_NONE);
	}
	else
	{
		int aNumSuns = theNumPlants - 2 + mBeghouledMatchesThisMove;

		if (theNumPlants >= 5)
		{

			aNumSuns += 2;
		}

		aNumSuns = ClampInt(aNumSuns, 1, 5);

		for (int i = 0; i < aNumSuns; i++)
		{
			mBoard->AddCoin(aPosX - 10.0 + i * 20.0, aPosY, COIN_SUN, COIN_MOTION_COIN);  // [1051] 原为 aPosX + 20 * i - 10。原版 4213D1 循环前先算 aPosX - 10.0（fsub qword、fstp qword），循环里 4213E1 fild i / fmul qword ptr [20.0] / fadd 再 ftol
		}
	}

	mBeghouledMatchesThisMove++;
}

void Challenge::BeghouledRemoveMatches(BeghouledBoardState* theBoardState)  //0x421430  // 名字照测试版 PDB：aHorMatchLength→aHorizontalLength、aVerMatchLength→aVerticalLength（横配横、直配直）。这两个变量同为 int、同一栈位置，测试版 PDB 的记录分不出哪个名字属于哪个变量；按记录次序配的话名字与计算方向相反，所以按意思配。这个配法是选的，不是证据证明的
{
	for (int aGridY = 0; aGridY < BEGHOULED_MAX_GRIDSIZEY; aGridY++)
	{
		for (int aGridX = 0; aGridX < BEGHOULED_MAX_GRIDSIZEX; aGridX++)
		{
			int aHorizontalLength = BeghouledHorizontalMatchLength(aGridX, aGridY, theBoardState);
			if (aHorizontalLength >= 3)
			{
				BeghouledRemoveHorizontalMatch(aGridX, aGridY, theBoardState);
				BeghouledScore(aGridX, aGridY, aHorizontalLength, true);
			}

			int aVerticalLength = BeghouledVerticalMatchLength(aGridX, aGridY, theBoardState);
			if (aVerticalLength >= 3)
			{
				BeghouledRemoveVerticalMatch(aGridX, aGridY, theBoardState);
				BeghouledScore(aGridX, aGridY, aVerticalLength, false);
			}
		}
	}
}

SeedType Challenge::BeghouledGetPlantAt(int theGridX, int theGridY, BeghouledBoardState* theBoardState)
{
	if (theGridX < 0 || theGridX > BEGHOULED_MAX_GRIDSIZEX || theGridY < 0 || theGridY > BEGHOULED_MAX_GRIDSIZEY)
		return SEED_NONE;

	return theBoardState->mSeedType[theGridX][theGridY];
}







//0x4214C0
int Challenge::BeghouledHorizontalMatchLength(int x, int y, BeghouledBoardState* theBoardState)  // 名字照测试版 PDB：theGridX→x、theGridY→y
{
	SeedType aSeedType = BeghouledGetPlantAt(x, y, theBoardState);
	// [1051] 原为一个 if 的 ||。原版 4214D8 jne 之后紧接 xor eax,eax / ret：出口排在第一个条件的后面（第二个条件 4214F7 je 也跳回这里；写成 || 时出口排到函数的最后），见 BeghouledVerticalMatchLength 的两个出口
	if (aSeedType == SEED_NONE)
	{
		return 0;
	}

	if (BeghouledGetPlantAt(x - 1, y, theBoardState) == aSeedType)


		return 0;


	int aLength = 1;



	while (BeghouledGetPlantAt(x + aLength, y, theBoardState) == aSeedType)
	{



		aLength++;
	}
	return aLength;

}

int Challenge::BeghouledVerticalMatchLength(int x, int y, BeghouledBoardState* theBoardState)  //0x421520  // 名字照测试版 PDB：theGridX→x、theGridY→y
{
	SeedType aSeedType = BeghouledGetPlantAt(x, y, theBoardState);
	// [1051] 原为一个 if 的 ||。原版 421541 与 42155D 是两份 xor eax,eax / ret：两个各自 return 的 if
	if (aSeedType == SEED_NONE)
	{
		return 0;
	}

	if (BeghouledGetPlantAt(x, y - 1, theBoardState) == aSeedType)


		return 0;





	int aLength = 1;
	while (BeghouledGetPlantAt(x, y + aLength, theBoardState) == aSeedType)
	{



		aLength++;
	}
	return aLength;

}

bool Challenge::BeghouledBoardHasMatch(BeghouledBoardState* theBoardState)  //0x421590
{
	for (int aRow = 0; aRow < 5; aRow++)  // [1051] 原为外层 aCol、内层 aRow。原版 4215C9 外层 cmp ebx,5（行）、4215C1 内层 cmp esi,8（列），4215A2 mov ecx,esi 传列
	{
		for (int aCol = 0; aCol < 8; aCol++)
		{
			if (BeghouledHorizontalMatchLength(aCol, aRow, theBoardState) >= 3)
			{
				return true;
			}
			if (BeghouledVerticalMatchLength(aCol, aRow, theBoardState) >= 3)
			{
				return true;
			}
		}
	}
	return false;
}
SeedType Challenge::BeghouledPickSeed(int theGridX, int theGridY, BeghouledBoardState* theBoardState, bool theAllowMatches)  //0x4215E0  // 名字照测试版 PDB：aPickArray→aPicks、aCount→aPickCount
{
	// [1051] theAllowMatches 原为 int。原版 421679 cmp byte ptr [esp+3Ch],0（按字节判断：bool）
	bool aRepeaterUpgrade = mBeghouledPurcasedUpgrade[(int)BeghouledUpgrade::BEGHOULED_UPGRADE_REPEATER];
	TOD_ASSERT(theBoardState->mSeedType[theGridX][theGridY] == SEED_NONE);  // [1051] 原版 4215E3 mov ecx,[esp+20h] / 4215E7 mov dl,[ecx+4Ah] / 4215EC mov [esp+0Bh],dl：只有双发射手升级的旗标在循环之前 先读进局部变量（另外两个在循环里读）
	SeedType* aSeedState = &theBoardState->mSeedType[theGridX][theGridY];


	int aPickCount = 0;
	int aPicks[6];
	for (int i = 0; i < 6; i++)
	{
		SeedType aSeedType;
		switch (i)
		{
		case 0:		aSeedType = SeedType::SEED_PUFFSHROOM;		break;
		case 1:		aSeedType = SeedType::SEED_STARFRUIT;		break;
		case 2:		aSeedType = SeedType::SEED_MAGNETSHROOM;	break;
		case 3:		aSeedType = SeedType::SEED_SNOWPEA;			break;
		case 4:		aSeedType = SeedType::SEED_WALLNUT;			break;
		case 5:		aSeedType = SeedType::SEED_PEASHOOTER;		break;

		default:	TOD_ASSERT();								break;
		}

		if (aRepeaterUpgrade && aSeedType == SeedType::SEED_PEASHOOTER)  // [1051] 原为三个独立的 if。原版换成双发射手（421650 mov esi,7）、大喷菇（421662 mov esi,0Ah）之后都 jmp 421679， 跳过后面的判断：if … else if … else if（换出来的种类不会再符合后面的条件，结果相同）
		{
			aSeedType = SeedType::SEED_REPEATER;
		}
		else if (mBeghouledPurcasedUpgrade[(int)BeghouledUpgrade::BEGHOULED_UPGRADE_FUMESHROOM] && aSeedType == SeedType::SEED_PUFFSHROOM)
		{
			aSeedType = SeedType::SEED_FUMESHROOM;
		}
		else if (mBeghouledPurcasedUpgrade[(int)BeghouledUpgrade::BEGHOULED_UPGRADE_TALLNUT] && aSeedType == SeedType::SEED_WALLNUT)
		{
			aSeedType = SeedType::SEED_TALLNUT;
		}

		theBoardState->mSeedType[theGridX][theGridY] = aSeedType;

		if (theAllowMatches || !BeghouledBoardHasMatch(theBoardState))
		{



			aPicks[aPickCount] = aSeedType;
			aPickCount++;
		}
	}
	
	theBoardState->mSeedType[theGridX][theGridY] = SEED_NONE;
	return (SeedType)TodPickFromArray(aPicks, aPickCount);
}

void Challenge::BeghouledFillHoles(BeghouledBoardState* theBoardState, bool theAllowMatches)  //0x4216E0  // 名字照测试版 PDB：aCol→x
{
	for (int x = 0; x < BEGHOULED_MAX_GRIDSIZEX; x++)  // [1051] theAllowMatches 原为 int；BeghouledPickSeed 在原版按字节判断它（421679），所以是 bool
	{
		for (int aRow = 0; aRow < BEGHOULED_MAX_GRIDSIZEY; aRow++)
		{
			if (theBoardState->mSeedType[x][aRow] != SeedType::SEED_NONE)
			{
				continue;
			}

			if (mBeghouledEated[x][aRow])
			{
				continue;
			}

			SeedType aSeedType = BeghouledPickSeed(x, aRow, theBoardState, theAllowMatches);
			theBoardState->mSeedType[x][aRow] = aSeedType;
		}
	}
}

void Challenge::BeghouledCreatePlants(BeghouledBoardState* theOldBoardState, BeghouledBoardState* theNewBoardState)  //0x421750  // 名字照测试版 PDB：aCol→x
{
	for (int x = 0; x < BEGHOULED_MAX_GRIDSIZEX; x++)
	{
		// [1051] 原为先 int aFallY = 80; 再在 for 里定义 aRow。原版 421770 mov edi,4 / 421775 lea ebp,[edi+4Ch]：先定义的常数用 mov、
		//        后定义的由它 lea 出来，aRow 在先（单档实验如此）
		for (int aRow = BEGHOULED_MAX_GRIDSIZEY - 1, aFallY = 80; aRow >= 0; aRow--)
		{
			if (theOldBoardState->mSeedType[x][aRow] != SEED_NONE)  // [1051] 原为先 SeedType aSeedType = theNewBoardState->…; 再判断（新状态在旧状态的判断之前读）。原版 421780 cmp [ecx+eax],-1 / jne 先判断旧状态，421786 才 mov ebx,[eax] 读新状态。结果相同
			{
				continue;
			}

			if (theNewBoardState->mSeedType[x][aRow] == SEED_NONE)
			{
				continue;
			}


			aFallY -= 100;
			Plant* aPlant = mBoard->NewPlant(x, aRow, theNewBoardState->mSeedType[x][aRow], SEED_NONE);


			aPlant->mY = aFallY;

			BeghouledStartFalling(STATECHALLENGE_BEGHOULED_FALLING);
		}
	}
}

void Challenge::BeghouledMakeStartBoard()
{
	BeghouledBoardState aEmptyBoardState;
	LoadBeghouledBoardState(&aEmptyBoardState);
	BeghouledBoardState aBoardState;

	LoadBeghouledBoardState(&aBoardState);

	BeghouledFillHoles(&aBoardState, false);


	TOD_ASSERT(!BeghouledBoardHasMatch(&aBoardState));

	BeghouledCreatePlants(&aEmptyBoardState, &aBoardState);  // [1051] 上游多包了一层 if (!BeghouledBoardHasMatch(&aBoardState))
}

void Challenge::BeghouledPopulateBoard()  //0x421810
{
	BeghouledBoardState aEmptyBoardState, aBoardState;
	LoadBeghouledBoardState(&aEmptyBoardState);
	// [1051] 原为 int aAllowGeneratedCascades = BeghouledBoardHasMatch(...);。原版 421828 mov byte [esp+0Ch],0 / call / test al,al / je /
	bool aAllowGeneratedCascades = false;  // 421836 mov byte [esp+0Ch],1，之后 42183B mov ebp,[esp+0Ch] 整个 dword 拿去传参（bool 参数）
	if (BeghouledBoardHasMatch(&aEmptyBoardState))


		aAllowGeneratedCascades = true;




	for (int i = 0; i < 2; i++)
	{
		LoadBeghouledBoardState(&aBoardState);

		BeghouledFillHoles(&aBoardState, aAllowGeneratedCascades);

		// 填充后，若不存在可消除的移动，则重新填充 1 次
		if (BeghouledCheckForPossibleMoves(&aBoardState))
			break;
	}


	// 根据填充的结果开始执行创建植物
	BeghouledCreatePlants(&aEmptyBoardState, &aBoardState);
}

bool Challenge::BeghouledCheckForPossibleMoves(BeghouledBoardState* theBoardState)  //0x421890
{
	for (int aRow = 0; aRow < BEGHOULED_MAX_GRIDSIZEY; aRow++)  // 说明见档尾（Challenge::BeghouledCheckForPossibleMoves）
	{
		for (int aCol = 0; aCol < BEGHOULED_MAX_GRIDSIZEX; aCol++)
		{
			if (mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_BEGHOULED)
			{

				if (BeghouledIsValidMove(aCol, aRow, aCol + 1, aRow, theBoardState))
					return true;
				if (BeghouledIsValidMove(aCol, aRow, aCol, aRow + 1, theBoardState))
					return true;


			}
			else if (mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_BEGHOULED_TWIST)
			{
				if (BeghouledTwistMoveCausesMatch(aCol, aRow, theBoardState))
				{
					return true;
				}
			}
		}
	}

	return false;
}
bool Challenge::MouseMove(int x, int y)  //0x421920
{
	if (mApp->mGameMode == GAMEMODE_CHALLENGE_BEGHOULED && !mBoard->HasLevelAwardDropped())
	{
		if (mBeghouledMouseCapture)
		{
			BeghouledDragUpdate(x, y);
			return true;
		}

		HitResult aHitResult;
		mBoard->MouseHitTest(x, y, &aHitResult);

		if (aHitResult.mObjectType == OBJECT_TYPE_PLANT)
		{
			return true;
		}
	}


	if (mApp->mGameMode == GAMEMODE_CHALLENGE_ZEN_GARDEN && mApp->mActive)
	{
		if (mChallengeState == STATECHALLENGE_ZEN_FADING)
		{
			mChallengeState = STATECHALLENGE_NORMAL;
		}
		mChallengeStateCounter = ZEN_GARDEN_FADE_DELAY;
	}

	return false;
}
bool Challenge::UpdateToolTip(int x, int y)  //0x4219B0  // 名字照测试版 PDB：theX→x、theY→y
{
	if (!mApp->IsSlotMachineLevel()) return false;

	HitResult aHitResult;
	mBoard->MouseHitTest(x, y, &aHitResult);

	if (aHitResult.mObjectType != GameObjectType::OBJECT_TYPE_SLOT_MACHINE_HANDLE ||
		mBoard->mCursorObject->mCursorType != CursorType::CURSOR_TYPE_NORMAL ||
		mChallengeState != ChallengeState::STATECHALLENGE_NORMAL)
		return false;
	if (!mBoard->CanTakeSunMoney(SLOT_MACHINE_COST))
	{
		mBoard->mToolTip->SetWarningText(_S("[NOT_ENOUGH_SUN]"));
	}

	Rect aSlotMachineHandleRect = ShotMachineGetHandleRect();
	mBoard->mToolTip->SetLabel(_S("[SLOT_MACHINE_PULL_TOOLTIP]"));
	mBoard->mToolTip->mX = aSlotMachineHandleRect.mX + 15;  // [1051] 原为 SetPosition(…) 再 mVisible、mCenter。原版写 mX（421AB5 [+54h]）之后重读 mBoard->mToolTip 再写 mY（421AC8 [+58h]）， 接着先写 mCenter（421AD4 [+65h]）、后写 mVisible（421AE1 [+64h]），所以是各自独立的赋值。结果相同
	mBoard->mToolTip->mY = aSlotMachineHandleRect.mY + 65;
	mBoard->mToolTip->mCenter = true;
	mBoard->mToolTip->mVisible = true;

	return true;




}
void Challenge::MouseDownWhackAZombie(int x, int y)  //0x421B10  // 名字照测试版 PDB：theX→x、theY→y
{
	Reanimation* aHammerReanim = mApp->ReanimationGet(mBoard->mCursorObject->mReanimCursorID);  // 说明见档尾（Challenge::MouseDownWhackAZombie）
	aHammerReanim->mAnimTime = 0.2f;

	mApp->PlayFoley(FOLEY_SWING);

	// [1051] 原为 aZombie 写在 aTopZombie 之前。原版 421BAA mov [esp+14h],eax 先、421BAE mov [esp+10h],eax 后；宣告的次序相反时这两句对调（对照建置；单档编译看不出差别）
	Zombie* aTopZombie = NULL;
	for (Zombie* aZombie = NULL; mBoard->IterateZombies(aZombie); )
	{
		if (!aZombie->IsDeadOrDying())
		{



			Rect aZombieRect = aZombie->GetZombieRect();


			aZombieRect.mHeight -= 50;  // [1051] 原版判定前先把高度减 50（0x421BEF）

			if (GetCircleRectOverlap(x, y - 20, 45, aZombieRect))
			{




				if (aTopZombie == NULL || aZombie->mRenderOrder >= aTopZombie->mRenderOrder)
				{
					aTopZombie = aZombie;
				}
			}
		}
	}
	if (aTopZombie)
	{
		if (aTopZombie->mHelmType != HELMTYPE_NONE)
		{
			if (aTopZombie->mHelmType == HELMTYPE_PAIL)
			{
				mApp->PlayFoley(FOLEY_SHIELD_HIT);
			}
			else if (aTopZombie->mHelmType == HELMTYPE_TRAFFIC_CONE)
			{
				mApp->PlayFoley(FOLEY_PLASTIC_HIT);
			}

			aTopZombie->TakeHelmDamage(900, 0U);
		}
		else
		{
			mApp->PlayFoley(FOLEY_BONK);
			mApp->AddTodParticle(x - 3.0f, y + 9.0f, RENDER_LAYER_ABOVE_UI, PARTICLE_POW);  // [1051] 原为 theX - 3, theY + 9（整数相加）。原版 421D96 fild [y] / fadd qword [9.0]、421DBF fild [x] / fsub qword [3.0]：转成 float 之后才加减
			aTopZombie->DieWithLoot();
			mBoard->ClearCursor();
		}
	}
}

void Challenge::AdvanceCrazyDaveDialog()  //0x421E10
{

	if (!mBoard->IsScaryPotterDaveTalking() || mApp->mCrazyDaveMessageIndex == -1)
		return;



	if (!mApp->AdvanceCrazyDaveText())
	{
		mApp->CrazyDaveLeave();
	}
	else if (mApp->mCrazyDaveMessageIndex == 2702 || mApp->mCrazyDaveMessageIndex == 2801)  // “来，我会给你更多花瓶的。” || “这应该他们最后一波了。”
	{
		ScaryPotterPopulate();
		mApp->PlayFoley(FOLEY_PLANT);
		mBoard->PlaceRake();
	}
}




bool Challenge::MouseDown(int x, int y, int theClickCount, HitResult* theHitResult)  //0x421F10
{
	if (mApp->mGameMode == GAMEMODE_CHALLENGE_ZEN_GARDEN)
	{
		return mApp->mZenGarden->MouseDownZenGarden(x, y, theClickCount, theHitResult);
	}

	if (mApp->mGameScene != SCENE_PLAYING)
		return false;

	if (mBoard->IsScaryPotterDaveTalking() && mApp->mCrazyDaveMessageIndex != -1)
	{
		AdvanceCrazyDaveDialog();
		return true;
	}

	if (theHitResult->mObjectType == OBJECT_TYPE_COIN && theClickCount >= 0)
		return false;

	if (mApp->mGameMode == GAMEMODE_CHALLENGE_BEGHOULED)
	{
		if (mChallengeState != STATECHALLENGE_NORMAL)
			return false;

		if (theHitResult->mObjectType == OBJECT_TYPE_PLANT)
		{
			BeghouledDragStart(x, y);
			return true;
		}
	}

	if (mApp->mGameMode == GAMEMODE_CHALLENGE_BEGHOULED_TWIST)
	{
		if (mChallengeState != STATECHALLENGE_NORMAL)
			return false;

		BeghouledTwistMouseDown(x, y);
	}

	if (mApp->IsSlotMachineLevel() && theHitResult->mObjectType == OBJECT_TYPE_SLOT_MACHINE_HANDLE &&
		mBoard->mCursorObject->mCursorType == CURSOR_TYPE_NORMAL && mChallengeState == STATECHALLENGE_NORMAL)
	{
		if (mBoard->TakeSunMoney(SLOT_MACHINE_COST))
		{
			for (int i = 0; i < 3; i++)
			{
				mBoard->mSeedBank->mSeedPackets[i].SlotMachineStart();
			}

			// 原为 mApp->ReanimationGet(mReanimChallenge)->PlayReanim(…) 一句。测试版 4298A0 第 1376 行先呼叫 ReanimationGet（4299C3）、
			//        第 1377 行才推 PlayReanim 的参数：先存区域变数
			Reanimation* aSlotMachineReanim = mApp->ReanimationGet(mReanimChallenge);
			aSlotMachineReanim->PlayReanim("anim_pull", REANIM_PLAY_ONCE_AND_HOLD, 0, 36.0f);
			mChallengeState = STATECHALLENGE_SLOT_MACHINE_ROLLING;
			mBoard->SetTutorialState(TUTORIAL_SLOT_MACHINE_COMPLETED);
			mBoard->ClearAdvice(ADVICE_NONE);

			mSlotMachineRollCount++;
			mApp->PlaySample(Sexy::SOUND_SLOT_MACHINE);
		}

		return true;
	}

	if (mApp->IsWhackAZombieLevel() && theHitResult->mObjectType == OBJECT_TYPE_NONE &&
		mBoard->mCursorObject->mCursorType == CURSOR_TYPE_HAMMER && theClickCount >= 0)
	{
		MouseDownWhackAZombie(x, y);
		return true;
	}

	// [1051] 原版：theClickCount < 0 才敲玻璃；否则没点到东西时呼叫 ZombiquariumMouseDown（0x42213F）
	if (mApp->mGameMode == GAMEMODE_CHALLENGE_ZOMBIQUARIUM)
	{
		if (theClickCount <= -1)  // [1051] 原为 < 0。原版 42213F cmp dword ptr [esp+24h],-1 / jg（与 MouseDownZenGarden 的 <= -1 同形）
		{
			mApp->PlaySample(Sexy::SOUND_TAPGLASS);
			return true;
		}
		if (theHitResult->mObjectType == OBJECT_TYPE_NONE)
		{
			ZombiquariumMouseDown(x, y);
			return true;
		}
	}

	if (mApp->IsScaryPotterLevel() && theHitResult->mObjectType == OBJECT_TYPE_SCARY_POT)
	{
		ScaryPotterMalletPot((GridItem*)theHitResult->mObject);
		mBoard->ClearCursor();  // [1051] 原版会把手上的东西放回（0x422196）
		return true;
	}

	return false;
}




//0x4221B0
Rect Challenge::ShotMachineGetHandleRect()
{
	return Rect(mBoard->mSeedBank->mX + 473, mBoard->mSeedBank->mY, 55, 80);
}

bool Challenge::MouseUp(int x, int y)  //0x4221E0
{
	if (mApp->mGameMode == GAMEMODE_CHALLENGE_BEGHOULED)
	{


		if (mBeghouledMouseCapture && !mBoard->mAdvice->IsBeingDisplayed() && mChallengeScore == 0)
		{
			mBoard->DisplayAdvice(_S("[ADVICE_BEGHOULED_DRAG_TO_MATCH_3]"), MESSAGE_STYLE_HINT_FAST, ADVICE_BEGHOULED_DRAG_TO_MATCH_3);
		}

		BeghouledDragCancel();
	}

	return false;
}

void Challenge::ClearCursor()  //0x422290
{
	if (mApp->mGameMode == GAMEMODE_CHALLENGE_BEGHOULED)
	{
		BeghouledDragCancel();
	}


	if (mApp->IsWhackAZombieLevel() && !mBoard->HasLevelAwardDropped())
	{
		mBoard->mCursorObject->mCursorType = CURSOR_TYPE_HAMMER;
	}
}

bool Challenge::UpdateBeghouledPlant(Plant* thePlant)  //0x4222F0
{
	// [1051] 原为 int aMoving = false;。原版 422312 mov byte ptr [esp+24h],0（一个字节的 bool）。结果相同
	bool aMoving = false;
	int aDiffX =mBoard->GridToPixelX(thePlant->mPlantCol, thePlant->mRow) - thePlant->mX;
	int aDiffY = mBoard->GridToPixelY(thePlant->mPlantCol, thePlant->mRow) - thePlant->mY;
	int aDelta = mChallengeState == STATECHALLENGE_BEGHOULED_MOVING ? 3 : TodAnimateCurve(90, 30, mChallengeStateCounter, 1, 20, CURVE_EASE_IN);
	int aDeltaX = 0, aDeltaY = 0;

	if (aDiffX > 0)
	{
		aDeltaX = min(aDelta, aDiffX);
		thePlant->mX += aDeltaX;
		aMoving = true;
	}
	else if (aDiffX < 0)
	{
		aDeltaX = -min(aDelta, -aDiffX);
		thePlant->mX += aDeltaX;
		aMoving = true;
	}
	if (aDiffY > 0)
	{
		aDeltaY = min(aDelta, aDiffY);
		thePlant->mY += aDeltaY;
		aMoving = true;
	}
	else if (aDiffY < 0)
	{
		aDeltaY = -min(aDelta, -aDiffY);
		thePlant->mY += aDeltaY;
		aMoving = true;
	}

	// [1051] 原无 aMoving 的判断。原版 422439 cmp cl,dl / je 42246A（aDiffY 为 0 时先看 aMoving），其余各支直接跳到 42243D 比较状态
	if (aMoving && (thePlant->mState == STATE_MAGNETSHROOM_CHARGING || thePlant->mState == STATE_MAGNETSHROOM_SUCKING))
	{
		thePlant->mMagnetItems[0].mPosX += aDeltaX;
		thePlant->mMagnetItems[0].mPosY += aDeltaY;
	}

	return aMoving;
}











//0x422480
void Challenge::BeghouledFlashPlant(int x, int y, int theSwap1X, int theSwap1Y, int theSwap2X, int theSwap2Y)  // 名字照测试版 PDB：theFlashX→x、theFlashY→y、theFromX→theSwap1X、theFromY→theSwap1Y、theToX→theSwap2X、theToY→theSwap2Y
{
	if (x == theSwap1X && y == theSwap1Y)
	{
		x = theSwap2X;
		y = theSwap2Y;
	}
	else if (x == theSwap2X && y == theSwap2Y)
	{
		x = theSwap1X;
		y = theSwap1Y;
	}

	Plant* aFlashPlant = mBoard->GetTopPlantAt(x, y, PlantPriority::TOPPLANT_ONLY_NORMAL_POSITION);
	// [1051] 原为 if (aFlashPlant && aFlashPlant->mEatenFlashCountdown <= 300) aFlashPlant->mEatenFlashCountdown = 300;。
	//        原版改的是 +0BCh 的 mBeghouledFlashCountdown（不是 +0B8h 的 mEatenFlashCountdown），而且不论大小都写回去：
	//        4224EE mov eax,[ecx+0BCh] / cmp eax,12Ch / jg / mov eax,12Ch / 422500 mov [ecx+0BCh],eax
	if (aFlashPlant)
		aFlashPlant->mBeghouledFlashCountdown = max(aFlashPlant->mBeghouledFlashCountdown, 300);
}



//0x422510
bool Challenge::BeghouledTwistFlashMatch(BeghouledBoardState* theBoardState, int theGridX, int theGridY)
{
	if (!BeghouledTwistMoveCausesMatch(theGridX, theGridY, theBoardState))
		return false;

	// [1051] 原为 for (i = 0; i < 4; i++) 循环，每次取一棵、马上改。原版是四次 GetTopPlantAt 依序排开（都内联了：
	//        422536 起 (x, y)、4225B3 lea edi,[ebp+1] 起 (x+1, y)、42262F 起 (x, y+1)、42268E 起 (x+1, y+1)），四棵都取完才改（4226F8 起四份）。
	Plant* aPlant1 = mBoard->GetTopPlantAt(theGridX, theGridY, PlantPriority::TOPPLANT_ANY);  // 说明见档尾（Challenge::BeghouledTwistFlashMatch）
	Plant* aPlant2 = mBoard->GetTopPlantAt(theGridX + 1, theGridY, PlantPriority::TOPPLANT_ANY);
	Plant* aPlant3 = mBoard->GetTopPlantAt(theGridX, theGridY + 1, PlantPriority::TOPPLANT_ANY);
	Plant* aPlant4 = mBoard->GetTopPlantAt(theGridX + 1, theGridY + 1, PlantPriority::TOPPLANT_ANY);

	aPlant1->mBeghouledFlashCountdown = max(aPlant1->mBeghouledFlashCountdown, 300);
	aPlant2->mBeghouledFlashCountdown = max(aPlant2->mBeghouledFlashCountdown, 300);
	aPlant3->mBeghouledFlashCountdown = max(aPlant3->mBeghouledFlashCountdown, 300);
	aPlant4->mBeghouledFlashCountdown = max(aPlant4->mBeghouledFlashCountdown, 300);

	return true;
}

bool Challenge::BeghouledFlashFromBoardState(BeghouledBoardState* theBoardState, int theSwap1X, int theSwap1Y, int theSwap2X, int theSwap2Y)  //0x422770  // 参数名照测试版的 PDB 与断言原文（原为 theFromX、theFromY、theToX、theToY）  // 名字照测试版 PDB：aHasMatch→aFlash、aFromSeedType→aSeed1、aToSeedType→aSeed2
{
	TOD_ASSERT(theSwap1X >= 0 && theSwap1X < 8 && theSwap1Y >= 0 && theSwap1Y < 5);  // 断言原文照测试版 4201E0（上限原为 BEGHOULED_MAX_GRIDSIZEX／Y）
	TOD_ASSERT(theSwap2X >= 0 && theSwap2X < 8 && theSwap2Y >= 0 && theSwap2Y < 5);  // 断言原文照测试版 4201E0（上限原为 BEGHOULED_MAX_GRIDSIZEX／Y）

	if (mBeghouledEated[theSwap1X][theSwap1Y] || mBeghouledEated[theSwap2X][theSwap2Y])
	{
		return false;
	}

	SeedType aSeed1 = theBoardState->mSeedType[theSwap1X][theSwap1Y];
	SeedType aSeed2 = theBoardState->mSeedType[theSwap2X][theSwap2Y];
	theBoardState->mSeedType[theSwap1X][theSwap1Y] = aSeed2;
	theBoardState->mSeedType[theSwap2X][theSwap2Y] = aSeed1;

	bool aFlash = false;  // [1051] 原为 int。原版 4227C6 mov byte ptr [esp+13h],0

	for (int aRow = 0; aRow < BEGHOULED_MAX_GRIDSIZEY; aRow++)
	{
		for (int aCol = 0; aCol < BEGHOULED_MAX_GRIDSIZEX; aCol++)
		{
			int aHorMatchLength = BeghouledHorizontalMatchLength(aCol, aRow, theBoardState);  // [1051] 原为两个 for (int i = 0; i < 3; i++) 循环。原版 422805～4228A1 每一支逐句调用三次（aCol / aCol + 1 / aCol + 2）
			if (aHorMatchLength >= 3)
			{
				BeghouledFlashPlant(aCol, aRow, theSwap1X, theSwap1Y, theSwap2X, theSwap2Y);
				BeghouledFlashPlant(aCol + 1, aRow, theSwap1X, theSwap1Y, theSwap2X, theSwap2Y);
				BeghouledFlashPlant(aCol + 2, aRow, theSwap1X, theSwap1Y, theSwap2X, theSwap2Y);
				aFlash = true;
				break;
			}

			int aVerMatchLength = BeghouledVerticalMatchLength(aCol, aRow, theBoardState);
			if (aVerMatchLength >= 3)
			{
				BeghouledFlashPlant(aCol, aRow, theSwap1X, theSwap1Y, theSwap2X, theSwap2Y);
				BeghouledFlashPlant(aCol, aRow + 1, theSwap1X, theSwap1Y, theSwap2X, theSwap2Y);
				BeghouledFlashPlant(aCol, aRow + 2, theSwap1X, theSwap1Y, theSwap2X, theSwap2Y);
				aFlash = true;
				break;
			}
		}
		// [1051] 原为 break（只跳出内层回圈）；原版找到第一组就直接跳到两层回圈之后（0x4228AB）
		// 上游是 else continue; 之后两支共用的 aHasMatch = true; break;。测试版 4201E0 两支各自在第 1580／1590 行左右设旗标并跳出
		// （第三次 FlashPlant 与设旗标被两支合并：420345），外层再判断旗标跳出（跳转串接后直接到第 1602 行）；旗标留在堆叠上。这样写与测试版的机器码相同
		if (aFlash)
			break;
	}


	theBoardState->mSeedType[theSwap1X][theSwap1Y] = aSeed1;
	theBoardState->mSeedType[theSwap2X][theSwap2Y] = aSeed2;

	return aFlash;
}

void Challenge::BeghouledCancelMatchFlashing()  //0x4228E0
{
	for (Plant* aPlant = NULL; mBoard->IteratePlants(aPlant); )
	{
		aPlant->mBeghouledFlashCountdown = min(aPlant->mBeghouledFlashCountdown, 25);  // 说明见档尾（Challenge::BeghouledCancelMatchFlashing）
	}
}

void Challenge::BeghouledFlashAMatch()  //0x422930
{
	BeghouledBoardState aBoardState;
	LoadBeghouledBoardState(&aBoardState);
	
	if (mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_BEGHOULED)
	{
		for (int aRow = 0; aRow <= BEGHOULED_MAX_GRIDSIZEY - 1; aRow++)
		{
			for (int aCol = 0; aCol <= BEGHOULED_MAX_GRIDSIZEX - 1; aCol++)
			{
				if (aCol < BEGHOULED_MAX_GRIDSIZEX - 1 && BeghouledFlashFromBoardState(&aBoardState, aCol, aRow, aCol + 1, aRow))
				{
					return;
				}

				if (aRow < BEGHOULED_MAX_GRIDSIZEY - 1 && BeghouledFlashFromBoardState(&aBoardState, aCol, aRow, aCol, aRow + 1))
				{
					return;
				}
			}
		}
	}

	else if (mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_BEGHOULED_TWIST)
	{
		for (int aRow = 0; aRow < BEGHOULED_MAX_GRIDSIZEY - 1; aRow++)  // [1051] 原为 aRow <= …GRIDSIZEY - 1、aCol <= …GRIDSIZEX - 1。原版 4229D4 cmp esi,7 / jl、4229DC cmp edi,4 / jl：只走到倒数第二列、倒数第二行（2×2 的左上角）。【会改变行为】最后一列／行不再当左上角。
		{
			for (int aCol = 0; aCol < BEGHOULED_MAX_GRIDSIZEX - 1; aCol++)
			{
				if (BeghouledTwistFlashMatch(&aBoardState, aCol, aRow))
					return;
			}
		}
	}


}

void Challenge::UpdateBeghouled()  //0x4229F0
{
	mBoard->mProgressMeterWidth = TodAnimateCurve(0, BEGHOULED_WINNING_SCORE, mChallengeScore, 0, PROGRESS_METER_COUNTER, CURVE_LINEAR);

	// [1051] 原为 int aMovingPlant = false;。原版 422A40 mov byte ptr [esp+0Fh],bl、422A60 mov byte ptr [esp+0Fh],1、422BC4 cmp byte ptr（bool）。结果相同
	bool aMovingPlant = false;
	for (Plant* aPlant = NULL; mBoard->IteratePlants(aPlant); )
	{
		if (UpdateBeghouledPlant(aPlant))
		{
			aMovingPlant = true;
		}
	}

	if (mBoard->mSeedBank->mNumPackets > 4 && !mBoard->mAdvice->IsBeingDisplayed() && !mBoard->mHelpDisplayed[ADVICE_BEGHOULED_USE_CRATER_2])
	{
		int aCost = mBoard->GetCurrentPlantCost(SEED_BEGHOULED_BUTTON_CRATER, SEED_NONE);
		if (mBoard->CanTakeSunMoney(aCost) && BeghouledCanClearCrater() && !mBoard->HasLevelAwardDropped())
		{
			mBoard->DisplayAdvice(_S("[ADVICE_BEGHOULED_USE_CRATER_2]"), MESSAGE_STYLE_HINT_FAST, ADVICE_BEGHOULED_USE_CRATER_2);
		}
	}

	if (mApp->mGameMode == GAMEMODE_CHALLENGE_BEGHOULED_TWIST && mChallengeState == STATECHALLENGE_NORMAL)
	{
		if (BeghouledTwistSquareFromMouse(mApp->mWidgetManager->mLastMouseX, mApp->mWidgetManager->mLastMouseY, mChallengeGridX, mChallengeGridY))
		{
			BeghouledBoardState aBoardState;
			LoadBeghouledBoardState(&aBoardState);
			if (!BeghouledTwistValidMove(mChallengeGridX, mChallengeGridY, &aBoardState))
			{
				mChallengeGridX = -1;
				mChallengeGridY = -1;
			}
		}
	}
	else
	{
		mChallengeGridX = -1;
		mChallengeGridY = -1;
	}

	if (!aMovingPlant && (mChallengeState == STATECHALLENGE_BEGHOULED_FALLING || mChallengeState == STATECHALLENGE_BEGHOULED_MOVING))
	{
		mChallengeState = STATECHALLENGE_NORMAL;
		mChallengeStateCounter = 1500;

		BeghouledBoardState aBoardState;
		LoadBeghouledBoardState(&aBoardState);
		BeghouledRemoveMatches(&aBoardState);
		LoadBeghouledBoardState(&aBoardState);
		BeghouledMakePlantsFall(&aBoardState);
		BeghouledPopulateBoard();

		if (mChallengeState == STATECHALLENGE_BEGHOULED_FALLING)
			return;

		mChallengeStateCounter = 1500;
		mBeghouledMatchesThisMove = 0;
		BeghouledCheckStuckState();
	}

	if (mChallengeStateCounter)
	{
		mChallengeStateCounter--;
		if (mChallengeStateCounter <= 0 && !mBoard->HasLevelAwardDropped())
		{
			if (mChallengeState == STATECHALLENGE_NORMAL)
			{
				BeghouledFlashAMatch();
				mChallengeStateCounter = 1500;
			}
			else if (mChallengeState == STATECHALLENGE_BEGHOULED_NO_MATCHES)
			{
				mApp->AddTodParticle(BOARD_WIDTH / 2, BOARD_HEIGHT / 2, RENDER_LAYER_TOP, PARTICLE_SCREEN_FLASH);
				BeghouledShuffle();
			}
		}
	}
}
























//0x422CD0
void Challenge::UpdateConveyorBelt()
{
	if (mBoard->HasLevelAwardDropped())
	{
		return;
	}

	mBoard->mSeedBank->UpdateConveyorBelt();

	mConveyorBeltCounter--;

	if (mConveyorBeltCounter > 0)
	{
		return;
	}

	float aConveyorSpeedMultiplier = 1;

	if (mApp->IsFinalBossLevel())
	{
		aConveyorSpeedMultiplier = 0.875f;
	}
	else
	if (mApp->IsShovelLevel() || mApp->mGameMode == GAMEMODE_CHALLENGE_PORTAL_COMBAT)
	{
		aConveyorSpeedMultiplier = 1.5f;
	}
	else if (mApp->mGameMode == GAMEMODE_CHALLENGE_INVISIGHOUL)
	{
		aConveyorSpeedMultiplier = 2.0f;
	}
	else if (mApp->mGameMode == GAMEMODE_CHALLENGE_COLUMN)
	{
		aConveyorSpeedMultiplier = 3.0f;
	}

	if (mBoard->mSeedBank->GetNumSeedsOnConveyorBelt() > 8)  // [1051] 原为先取一次 aNumSeedsOnConveyor 再用三层 ?:。原版每一层各自调用一次 GetNumSeedsOnConveyorBelt （第一次内联，后两次是 422DD7、422DEF 的 call 489B20），每一支各乘各的常数（fmul [1000.0] / [500.0] / [425.0] / [400.0]）
	{
		mConveyorBeltCounter = aConveyorSpeedMultiplier * 1000;
	}
	else if (mBoard->mSeedBank->GetNumSeedsOnConveyorBelt() > 6)
	{
		mConveyorBeltCounter = aConveyorSpeedMultiplier * 500;
	}
	else if (mBoard->mSeedBank->GetNumSeedsOnConveyorBelt() > 4)
	{
		mConveyorBeltCounter = aConveyorSpeedMultiplier * 425;
	}
	else
	{
		mConveyorBeltCounter = aConveyorSpeedMultiplier * 400;
	}

	TodWeightedArray aSeedPickArray[20];
	int aSeedPickCount = 0;
	// 这个函数到断言为止照测试版的行号表排：上面第一条 if 链的第一个 else 与 if 分成两行（测试版把跳过 else 的那个 jmp 记在单独的一行；试编过，else 独占一行才会这样）；下面每颗种子的两句写在同一行，各分支的 aSeedPickCount = N; 接在最后一颗种子那一行（测试版每颗种子只占一行、计数没有自己的一行）；最后的 else 断言分成四行
	// [1051] 上游把各分支的 aSeedPickCount = N; 写在分支开头。原版（例如 422ED8 lea edi,[eax-8]）在各分支最后才写入
	if (mBoard->mLevel == 10)
	{
		aSeedPickArray[0].mItem = SEED_PEASHOOTER; aSeedPickArray[0].mWeight = 20;
		aSeedPickArray[1].mItem = SEED_CHERRYBOMB; aSeedPickArray[1].mWeight = 20;
		aSeedPickArray[2].mItem = SEED_WALLNUT; aSeedPickArray[2].mWeight = 15;
		aSeedPickArray[3].mItem = SEED_REPEATER; aSeedPickArray[3].mWeight = 20;
		aSeedPickArray[4].mItem = SEED_SNOWPEA; aSeedPickArray[4].mWeight = 10;
		aSeedPickArray[5].mItem = SEED_CHOMPER; aSeedPickArray[5].mWeight = 5;
		aSeedPickArray[6].mItem = SEED_POTATOMINE; aSeedPickArray[6].mWeight = 10; aSeedPickCount = 7;
	}
	else if (mBoard->mLevel == 20)
	{
		aSeedPickArray[0].mItem = SEED_GRAVEBUSTER; aSeedPickArray[0].mWeight = 20;
		aSeedPickArray[1].mItem = SEED_ICESHROOM; aSeedPickArray[1].mWeight = 15;
		aSeedPickArray[2].mItem = SEED_DOOMSHROOM; aSeedPickArray[2].mWeight = 15;
		aSeedPickArray[3].mItem = SEED_HYPNOSHROOM; aSeedPickArray[3].mWeight = 10;
		aSeedPickArray[4].mItem = SEED_SCAREDYSHROOM; aSeedPickArray[4].mWeight = 15;
		aSeedPickArray[5].mItem = SEED_FUMESHROOM; aSeedPickArray[5].mWeight = 15;
		aSeedPickArray[6].mItem = SEED_PUFFSHROOM; aSeedPickArray[6].mWeight = 10; aSeedPickCount = 7;
	}
	else if (mBoard->mLevel == 30)
	{
		aSeedPickArray[0].mItem = SEED_LILYPAD; aSeedPickArray[0].mWeight = 25;
		aSeedPickArray[1].mItem = SEED_SQUASH; aSeedPickArray[1].mWeight = 5;
		aSeedPickArray[2].mItem = SEED_THREEPEATER; aSeedPickArray[2].mWeight = 25;
		aSeedPickArray[3].mItem = SEED_TANGLEKELP; aSeedPickArray[3].mWeight = 5;
		aSeedPickArray[4].mItem = SEED_JALAPENO; aSeedPickArray[4].mWeight = 10;
		aSeedPickArray[5].mItem = SEED_SPIKEWEED; aSeedPickArray[5].mWeight = 10;
		aSeedPickArray[6].mItem = SEED_TORCHWOOD; aSeedPickArray[6].mWeight = 10;
		aSeedPickArray[7].mItem = SEED_TALLNUT; aSeedPickArray[7].mWeight = 10; aSeedPickCount = 8;
	}
	else if (mBoard->mLevel == 40)
	{
		aSeedPickArray[0].mItem = SEED_LILYPAD; aSeedPickArray[0].mWeight = 25;
		aSeedPickArray[1].mItem = SEED_SEASHROOM; aSeedPickArray[1].mWeight = 10;
		aSeedPickArray[2].mItem = SEED_MAGNETSHROOM; aSeedPickArray[2].mWeight = 5;
		aSeedPickArray[3].mItem = SEED_BLOVER; aSeedPickArray[3].mWeight = 5;
		aSeedPickArray[4].mItem = SEED_CACTUS; aSeedPickArray[4].mWeight = 15;
		aSeedPickArray[5].mItem = SEED_STARFRUIT; aSeedPickArray[5].mWeight = 25;
		aSeedPickArray[6].mItem = SEED_SPLITPEA; aSeedPickArray[6].mWeight = 5;
		aSeedPickArray[7].mItem = SEED_PUMPKINSHELL; aSeedPickArray[7].mWeight = 10; aSeedPickCount = 8;
	}
	else if (mApp->IsFinalBossLevel())
	{
		aSeedPickArray[0].mItem = SEED_FLOWERPOT; aSeedPickArray[0].mWeight = 55;
		aSeedPickArray[1].mItem = SEED_MELONPULT; aSeedPickArray[1].mWeight = 10;
		aSeedPickArray[2].mItem = SEED_JALAPENO; aSeedPickArray[2].mWeight = 12;
		aSeedPickArray[3].mItem = SEED_CABBAGEPULT; aSeedPickArray[3].mWeight = 10;
		aSeedPickArray[4].mItem = SEED_KERNELPULT; aSeedPickArray[4].mWeight = 5;
		aSeedPickArray[5].mItem = SEED_ICESHROOM; aSeedPickArray[5].mWeight = 8; aSeedPickCount = 6;
	}
	else if (mApp->IsShovelLevel())
	{
		aSeedPickArray[0].mItem = SEED_PEASHOOTER; aSeedPickArray[0].mWeight = 100; aSeedPickCount = 1;
	}
	else if (mApp->mGameMode == GAMEMODE_CHALLENGE_WALLNUT_BOWLING_2)
	{
		aSeedPickArray[0].mItem = SEED_WALLNUT; aSeedPickArray[0].mWeight = 85;
		aSeedPickArray[1].mItem = SEED_EXPLODE_O_NUT; aSeedPickArray[1].mWeight = 15;
		aSeedPickArray[2].mItem = SEED_GIANT_WALLNUT; aSeedPickArray[2].mWeight = 15; aSeedPickCount = 3;
	}
	else if (mApp->IsWallnutBowlingLevel())
	{
		aSeedPickArray[0].mItem = SEED_WALLNUT; aSeedPickArray[0].mWeight = 85;
		aSeedPickArray[1].mItem = SEED_EXPLODE_O_NUT; aSeedPickArray[1].mWeight = 15; aSeedPickCount = 2;
	}
	else if (mApp->IsLittleTroubleLevel())
	{
		aSeedPickArray[0].mItem = SEED_LILYPAD; aSeedPickArray[0].mWeight = 25;
		aSeedPickArray[1].mItem = SEED_WALLNUT; aSeedPickArray[1].mWeight = 15;
		aSeedPickArray[2].mItem = SEED_PEASHOOTER; aSeedPickArray[2].mWeight = 25;
		aSeedPickArray[3].mItem = SEED_CHERRYBOMB; aSeedPickArray[3].mWeight = 35; aSeedPickCount = 4;
	}
	else if (mApp->IsStormyNightLevel())
	{
		aSeedPickArray[0].mItem = SEED_LILYPAD; aSeedPickArray[0].mWeight = 30;
		aSeedPickArray[1].mItem = SEED_CACTUS; aSeedPickArray[1].mWeight = 10;
		aSeedPickArray[2].mItem = SEED_PEASHOOTER; aSeedPickArray[2].mWeight = 20;
		aSeedPickArray[3].mItem = SEED_PUFFSHROOM; aSeedPickArray[3].mWeight = 15;
		aSeedPickArray[4].mItem = SEED_CHERRYBOMB; aSeedPickArray[4].mWeight = 25; aSeedPickCount = 5;
	}
	else if (mApp->IsBungeeBlitzLevel())
	{
		aSeedPickArray[0].mItem = SEED_FLOWERPOT; aSeedPickArray[0].mWeight = 50;
		aSeedPickArray[1].mItem = SEED_CHOMPER; aSeedPickArray[1].mWeight = 25;
		aSeedPickArray[2].mItem = SEED_PUMPKINSHELL; aSeedPickArray[2].mWeight = 15;
		aSeedPickArray[3].mItem = SEED_CHERRYBOMB; aSeedPickArray[3].mWeight = 10; aSeedPickCount = 4;
	}
	else if (mApp->mGameMode == GAMEMODE_CHALLENGE_PORTAL_COMBAT)
	{
		aSeedPickArray[0].mItem = SEED_PEASHOOTER; aSeedPickArray[0].mWeight = 25;
		aSeedPickArray[1].mItem = SEED_REPEATER; aSeedPickArray[1].mWeight = 20;
		aSeedPickArray[2].mItem = SEED_TORCHWOOD; aSeedPickArray[2].mWeight = 10;
		aSeedPickArray[3].mItem = SEED_CACTUS; aSeedPickArray[3].mWeight = 15;
		aSeedPickArray[4].mItem = SEED_WALLNUT; aSeedPickArray[4].mWeight = 15;
		aSeedPickArray[5].mItem = SEED_CHERRYBOMB; aSeedPickArray[5].mWeight = 15; aSeedPickCount = 6;
	}

	else if (mApp->mGameMode == GAMEMODE_CHALLENGE_COLUMN)
	{
		aSeedPickArray[0].mItem = SEED_FLOWERPOT; aSeedPickArray[0].mWeight = 155;
		aSeedPickArray[1].mItem = SEED_MELONPULT; aSeedPickArray[1].mWeight = 5;
		aSeedPickArray[2].mItem = SEED_CHOMPER; aSeedPickArray[2].mWeight = 5;
		aSeedPickArray[3].mItem = SEED_PUMPKINSHELL; aSeedPickArray[3].mWeight = 15;
		aSeedPickArray[4].mItem = SEED_JALAPENO; aSeedPickArray[4].mWeight = 10;
		aSeedPickArray[5].mItem = SEED_SQUASH; aSeedPickArray[5].mWeight = 10; aSeedPickCount = 6;
	}
	else if (mApp->mGameMode == GAMEMODE_CHALLENGE_INVISIGHOUL)
	{
		aSeedPickArray[0].mItem = SEED_PEASHOOTER; aSeedPickArray[0].mWeight = 25;
		aSeedPickArray[1].mItem = SEED_WALLNUT; aSeedPickArray[1].mWeight = 15;
		aSeedPickArray[2].mItem = SEED_KERNELPULT; aSeedPickArray[2].mWeight = 5;
		aSeedPickArray[3].mItem = SEED_SQUASH; aSeedPickArray[3].mWeight = 15;
		aSeedPickArray[4].mItem = SEED_LILYPAD; aSeedPickArray[4].mWeight = 30;
		aSeedPickArray[5].mItem = SEED_ICESHROOM; aSeedPickArray[5].mWeight = 10; aSeedPickCount = 6;
	}
	else
	{
		TOD_ASSERT();
	}




	for (int i = 0; i < aSeedPickCount; i++)
	{
		TodWeightedArray& aSeedPick = aSeedPickArray[i];
		SeedType aSeedType = (SeedType)aSeedPick.mItem;

		int aCountInBank = mBoard->mSeedBank->CountOfTypeOnConveyorBelt(aSeedType);
		// [1051] 原为在 if 链之前先算 int aTotalCount = CountPlantByType(…) + aCountInBank;。原版三支各自 call CountPlantByType（42330A、423328、423341）。
		if (aSeedType == SEED_GRAVEBUSTER)  // 说明见档尾（Challenge::UpdateConveyorBelt）
		{
			int aGraveCount = mBoard->GetGraveStoneCount();
			int aPlantCount = mBoard->CountPlantByType(aSeedType);
			if (aGraveCount <= aPlantCount + aCountInBank)
			{

				aSeedPick.mWeight = 0;
				continue;
			}
		}

		else if (aSeedType == SEED_LILYPAD)
		{
			// 原为 int aTotalCount = mBoard->CountPlantByType(aSeedType) + aCountInBank;
			int aPlantCount = mBoard->CountPlantByType(aSeedType);  // 说明见档尾（Challenge::UpdateConveyorBelt #2）

			aSeedPick.mWeight = TodAnimateCurve(0, 18, aPlantCount + aCountInBank, aSeedPick.mWeight, 1, CURVE_LINEAR);
		}

		else if (aSeedType == SEED_FLOWERPOT)
		{

			int aPlantCount = mBoard->CountPlantByType(aSeedType);
			int aFlowerPotMax = 35;  // [1051] 原为引数里写 ?:（sub / neg / sbb / and / add）。原版 423352 lea ecx,[ebx+2]（35）/ jne / 423357 lea ecx,[ebx+0Ch]（45），先设再改写。结果相同
			if (mApp->mGameMode == GAMEMODE_CHALLENGE_COLUMN)
			{
				aFlowerPotMax = 45;
			}
			aSeedPick.mWeight = TodAnimateCurve(0, aFlowerPotMax, aPlantCount + aCountInBank, aSeedPick.mWeight, 1, CURVE_LINEAR);
		}

		if (mApp->IsFinalBossLevel())
		{
			if (aSeedType == SEED_MELONPULT || aSeedType == SEED_KERNELPULT || aSeedType == SEED_CABBAGEPULT)
			{

				int aEmptyPots = mBoard->CountEmptyPotsOrLilies(SEED_FLOWERPOT);
				if (aEmptyPots <= 2)
				{
					aSeedPick.mWeight /= 5;
				}
				else if (aEmptyPots <= 5)
				{
					aSeedPick.mWeight /= 3;
				}
			}
			if (aSeedType == SEED_FLOWERPOT)  // 说明见档尾（Challenge::UpdateConveyorBelt #3）
			{

				Zombie* aBossZombie = mBoard->GetBossZombie();
				if (aBossZombie->mZombiePhase == PHASE_BOSS_DROP_RV)
				{
					aSeedPick.mWeight = 500;
				}
			}
		}


		if (aSeedPickCount > 2)
		{
			if (aCountInBank >= 4)
			{
				aSeedPick.mWeight = 1;
			}
			else if (aCountInBank >= 3)
			{
				aSeedPick.mWeight = 5;
			}
			else if (aSeedType == mLastConveyorSeedType)
			{

				aSeedPick.mWeight /= 2;
			}
		}
	}

	SeedType aSeedType = (SeedType)TodPickFromWeightedArray(aSeedPickArray, aSeedPickCount);
	mBoard->mSeedBank->AddSeed(aSeedType);
	mLastConveyorSeedType = aSeedType;
}

void Challenge::UpdateRainingSeeds()  //0x4234A0
{
	if (mBoard->HasLevelAwardDropped() || --mChallengeStateCounter != 0)
		return;

	mChallengeStateCounter = Rand(500) + 500;

	int aPosX = Rand(550) + 100;
	Coin* aCoin = mBoard->AddCoin(aPosX, 60, COIN_USABLE_SEED_PACKET, COIN_MOTION_FROM_SKY_SLOW);

	// [1051] 原为先算区域变量 aSeedType、最后才写 aCoin->mUsableSeedType。原版 42356B 每圈 Rand 之后就 mov [ebx+68h],esi，
	//        4235A6 由 [ebx+68h] 读回一次，之后的比较都用这个值：直接写、读硬币的成员
	do
		aCoin->mUsableSeedType = (SeedType)Rand(mApp->GetSeedsAvailable());
	while (
		mBoard->SeedNotRecommendedForLevel(aCoin->mUsableSeedType) ||
		!mApp->SeedTypeAvailable(aCoin->mUsableSeedType) ||
		Plant::IsUpgrade(aCoin->mUsableSeedType) ||
		aCoin->mUsableSeedType == SEED_SUNFLOWER ||
		aCoin->mUsableSeedType == SEED_TWINSUNFLOWER ||
		aCoin->mUsableSeedType == SEED_INSTANT_COFFEE ||
		aCoin->mUsableSeedType == SEED_UMBRELLA ||
		aCoin->mUsableSeedType == SEED_SUNSHROOM ||
		aCoin->mUsableSeedType == SEED_IMITATER
		);
	if (Rand(100) < TodAnimateCurve(0, 18, mBoard->CountPlantByType(SEED_LILYPAD), 30, 1, CURVE_LINEAR))
		aCoin->mUsableSeedType = SEED_LILYPAD;
}





































//0x423670
void Challenge::UpdateStormyNight()
{
	if (mBoard->mPaused)
	{

		if (mChallengeStateCounter == 1)
			return;


		if (mChallengeStateCounter == 150 && mChallengeState == ChallengeState::STATECHALLENGE_STORM_FLASH_1)
		{

			mChallengeStateCounter = 1;
			return;
		}
	}

	mChallengeStateCounter--;
	// [1051] 原为 (300 && (闪电 1 || 闪电 2)) || (150 && (闪电 1 || 闪电 3))。原版 4236A6～4236E1 依次比较 300／1、150／1、300／2、150／3
	if ((mChallengeStateCounter == 300 && mChallengeState == STATECHALLENGE_STORM_FLASH_1) ||  //        （每次都由 [edi+54h] 重读状态）：四项 ||，结果相同
		(mChallengeStateCounter == 150 && mChallengeState == STATECHALLENGE_STORM_FLASH_1) ||
		(mChallengeStateCounter == 300 && mChallengeState == STATECHALLENGE_STORM_FLASH_2) ||
		(mChallengeStateCounter == 150 && mChallengeState == STATECHALLENGE_STORM_FLASH_3))
	{
		mApp->PlayFoley(FoleyType::FOLEY_THUNDER);
	}

	if (mChallengeStateCounter > 0)
		return;
	if (mApp->mGameScene == GameScenes::SCENE_ZOMBIES_WON)
	{

		mChallengeStateCounter = STORM_FLASH_TIME + RandRangeInt(-50, 50);
		mChallengeState = ChallengeState::STATECHALLENGE_STORM_FLASH_3;
		return;
	}
	else if (mApp->mGameScene != GameScenes::SCENE_PLAYING)
	{
		// [1051] 两句原为对调。原版 42376A 先存 [edi+58h]（mChallengeStateCounter）、42376D 再存 [edi+54h]
		mChallengeStateCounter = 0;
		mChallengeState = ChallengeState::STATECHALLENGE_NORMAL;
	}
	else
	{
		for (Zombie* aZombie = NULL; mApp->mBoard->IterateZombies(aZombie); )  // 说明见档尾（Challenge::UpdateStormyNight）
		{
			if (aZombie->mZombieType == ZombieType::ZOMBIE_YETI)
			{

				mChallengeStateCounter = STORM_FLASH_TIME + RandRangeInt(200, 300);
				mChallengeState = (ChallengeState)RandRangeInt((int)STATECHALLENGE_STORM_FLASH_1, (int)STATECHALLENGE_STORM_FLASH_3);
				return;
			}
		}

		int aHit = Sexy::Rand(2);


		int aMaxDur = aHit ? 400 : 750;








		mChallengeStateCounter = STORM_FLASH_TIME + RandRangeInt(300, aMaxDur);
		mChallengeState = (ChallengeState)RandRangeInt((int)STATECHALLENGE_STORM_FLASH_1, (int)STATECHALLENGE_STORM_FLASH_3);
	}
}

void Challenge::UpdateSlotMachine()  //0x423800
{
	int aSunMoney = ClampInt(mBoard->mSunMoney, 0, 2000);
	if (aSunMoney >= SLOT_MACHINE_WINNING_SCORE - 100)
	{
		mBoard->DisplayAdvice(_S("[ADVICE_ALMOST_THERE]"), MESSAGE_STYLE_HINT_FAST, ADVICE_ALMOST_THERE);
	}
	if (aSunMoney >= 2000)
	{
		SpawnLevelAward(4, 2);
		mBoard->ClearAdvice(ADVICE_NONE);
	}
	mBoard->mProgressMeterWidth = TodAnimateCurve(0, SLOT_MACHINE_WINNING_SCORE, aSunMoney, 0, PROGRESS_METER_COUNTER, CURVE_LINEAR);

	if (!mBoard->mAdvice->IsBeingDisplayed())
	{
		SexyString aMsg = TodReplaceNumberString(_S("[ADVICE_SLOT_MACHINE_COLLECT_SUN]"), _S("{SCORE}"), SLOT_MACHINE_WINNING_SCORE);
		mBoard->DisplayAdvice(aMsg, MESSAGE_STYLE_SLOT_MACHINE, ADVICE_SLOT_MACHINE_COLLECT_SUN);
	}

	if (mChallengeState != STATECHALLENGE_SLOT_MACHINE_ROLLING)
	{
		if (!mBoard->mAdvice->IsBeingDisplayed() && !mBoard->HasLevelAwardDropped())
		{
			mBoard->DisplayAdviceAgain(_S("[ADVICE_SLOT_MACHINE_SPIN_AGAIN]"), MESSAGE_STYLE_SLOT_MACHINE, ADVICE_SLOT_MACHINE_SPIN_AGAIN);
		}
	}
	else if (mBoard->mSeedBank->mSeedPackets[0].mSlotMachineCountDown <= 0)
	{
		Reanimation* aSlotMachineReanim = mApp->ReanimationGet(mReanimChallenge);
		aSlotMachineReanim->PlayReanim("anim_return", REANIM_PLAY_ONCE_AND_HOLD, 0, 24.0f);
		mChallengeState = STATECHALLENGE_NORMAL;

		SeedType aPacket1 = mBoard->mSeedBank->mSeedPackets[0].mPacketType;
		SeedType aPacket2 = mBoard->mSeedBank->mSeedPackets[1].mPacketType;
		SeedType aPacket3 = mBoard->mSeedBank->mSeedPackets[2].mPacketType;
		// [1051] 原为 if (aPacket1 != aPacket2 || aPacket2 != aPacket3) { if (两个相同) {…} } else {三个相同}。原版 423800 里三个相同的那一段在前（423C16 起），
		//        写的例外状态是 6～B，两个相同的那一段（42405D 起）是 C～11：这里编出来，状态编号照源码先后给，所以三个相同的写在前面（De Morgan，条件等价）
		if (aPacket1 == aPacket2 && aPacket2 == aPacket3)
		{
			mApp->PlayFoley(FOLEY_ART_CHALLENGE);
			if (aPacket1 == SEED_SLOT_MACHINE_DIAMOND)
			{
				mBoard->DisplayAdvice(_S("[ADVICE_SLOT_MACHINE_DIAMOND_JACKPOT]"), MESSAGE_STYLE_SLOT_MACHINE, ADVICE_NONE);
				// [1051] 原为 i * 12（下面两个循环同）。原版 423D83 起 esi 每圈加 3Ch、乘 66666667h 除以 5；423ED0 除以 20、424013 除以 3
				for (int i = 0; i < 5; i++)
				{
					mBoard->AddCoin(320 + i * 60 / 5, 85, COIN_DIAMOND, COIN_MOTION_COIN);
				}
			}
			else if (aPacket1 == SEED_SLOT_MACHINE_SUN)
			{
				mBoard->DisplayAdvice(_S("[ADVICE_SLOT_MACHINE_SUN_JACKPOT]"), MESSAGE_STYLE_SLOT_MACHINE, ADVICE_NONE);
				for (int i = 0; i < 20; i++)
				{
					mBoard->AddCoin(320 + i * 60 / 20, 85, COIN_SUN, COIN_MOTION_COIN);
				}
			}
			else
			{
				mBoard->DisplayAdvice(_S("[ADVICE_SLOT_MACHINE_3_OF_A_KIND]"), MESSAGE_STYLE_SLOT_MACHINE, ADVICE_NONE);
				for (int i = 0; i < 3; i++)
				{
					mBoard->AddCoin(320 + i * 60 / 3, 85, COIN_USABLE_SEED_PACKET, COIN_MOTION_COIN)->mUsableSeedType = aPacket1;
				}
			}
		}
		else if (aPacket1 == aPacket2 || aPacket2 == aPacket3 || aPacket1 == aPacket3)
		{
			mApp->PlayFoley(FOLEY_ART_CHALLENGE);
			SeedType aSeedType = (aPacket1 == aPacket2 || aPacket1 == aPacket3) ? aPacket1 : aPacket2;
			if (aSeedType == SEED_SLOT_MACHINE_DIAMOND)
			{
				mBoard->DisplayAdvice(_S("[ADVICE_SLOT_MACHINE_2_DIAMONDS]"), MESSAGE_STYLE_SLOT_MACHINE, ADVICE_NONE);
				mBoard->AddCoin(360, 85, COIN_DIAMOND, COIN_MOTION_COIN);
			}
			else if (aSeedType == SEED_SLOT_MACHINE_SUN)
			{
				mBoard->DisplayAdvice(_S("[ADVICE_SLOT_MACHINE_2_SUNS]"), MESSAGE_STYLE_SLOT_MACHINE, ADVICE_NONE);
				// [1051] 原为 i * 15。原版 424323 起 esi 每圈加 3Ch、424334 sar eax,2（除以 4）：四个钱币平均分在 60 像素里
				for (int i = 0; i < 4; i++)
				{
					mBoard->AddCoin(320 + i * 60 / 4, 85, COIN_SUN, COIN_MOTION_COIN);
				}
			}
			else
			{
				mBoard->DisplayAdvice(_S("[ADVICE_SLOT_MACHINE_2_OF_A_KIND]"), MESSAGE_STYLE_SLOT_MACHINE, ADVICE_NONE);
				mBoard->AddCoin(360, 85, COIN_USABLE_SEED_PACKET, COIN_MOTION_COIN)->mUsableSeedType = aSeedType;
			}
		}
	}
}





























//0x4244C0
void Challenge::BeghouledCheckStuckState()
{
	if (mChallengeState != STATECHALLENGE_NORMAL)
	{
		return;
	}

	if (mBoard->HasLevelAwardDropped())
	{
		return;
	}

	BeghouledBoardState aBoardState;
	LoadBeghouledBoardState(&aBoardState);

	if (!BeghouledCheckForPossibleMoves(&aBoardState))
	{
		mChallengeState = STATECHALLENGE_BEGHOULED_NO_MATCHES;
		mChallengeStateCounter = 500;
		mBoard->DisplayAdviceAgain("[ADVICE_BEGHOULED_NO_MOVES]", MESSAGE_STYLE_HINT_FAST, ADVICE_BEGHOULED_NO_MOVES);
	}
}

void Challenge::ZombieAtePlant(Zombie* theZombie, Plant* thePlant)  //0x424590
{
	// theZombie 参数在原版中被优化删去，此处参考测试版 0.9.9.1029 将其保留。注意：传入的 theZombie 可能为 NULL
	if (mApp->mGameMode != GAMEMODE_CHALLENGE_BEGHOULED && mApp->mGameMode != GAMEMODE_CHALLENGE_BEGHOULED_TWIST)
		return;
	mBeghouledEated[thePlant->mPlantCol][thePlant->mRow] = true;

	if (mBoard->mSeedBank->mNumPackets == 4)
	{
		mBoard->mSeedBank->mSeedPackets[4].SetPacketType(SEED_BEGHOULED_BUTTON_CRATER);  // [1051] 原为先写 mNumPackets = 5 再 SetPacketType。原版 4245F7 call SetPacketType 之后 424607 mov dword ptr [ecx+24h],5（SetPacketType 不读 mNumPackets，次序对调不改变结果）
		mBoard->mSeedBank->mNumPackets = 5;
		mBoard->DisplayAdvice(_S("[ADVICE_BEGHOULED_USE_CRATER_1]"), MESSAGE_STYLE_HINT_FAST, ADVICE_BEGHOULED_USE_CRATER_1);
	}

	BeghouledCheckStuckState();
	BeghouledUpdateCraters();

}

void Challenge::Update()  //0x4246B0
{
	if (mApp->IsStormyNightLevel())


		UpdateStormyNight();


	if (mBoard->mPaused)
	{
		if (mApp->mGameMode == GAMEMODE_CHALLENGE_BEGHOULED_TWIST)
		{
			mChallengeGridX = -1;
			mChallengeGridY = -1;
		}
		return;
	}


	if (mApp->mGameMode == GAMEMODE_CHALLENGE_RAINING_SEEDS || mApp->IsStormyNightLevel())
	{

		UpdateRain();
	}


	if (mApp->mGameScene != SCENE_PLAYING && mApp->mGameMode != GAMEMODE_TREE_OF_WISDOM)
		return;



	if (mBoard->HasConveyorBeltSeedBank())
	{
		UpdateConveyorBelt();
	}

	if (mApp->mGameMode == GAMEMODE_CHALLENGE_BEGHOULED || mApp->mGameMode == GAMEMODE_CHALLENGE_BEGHOULED_TWIST)
	{
		UpdateBeghouled();
	}
	if (mApp->IsScaryPotterLevel())
	{
		ScaryPotterUpdate();
	}


	if (mApp->IsScaryPotterLevel() || mApp->IsWhackAZombieLevel())
	{
		if (mBoard->mSeedBank->mY < 0)
		{
			int aSunMoney = mBoard->mSunMoney + mBoard->CountSunBeingCollected();


			if (aSunMoney > 0 || mBoard->mSeedBank->mY > -Sexy::IMAGE_SEEDBANK->GetHeight())  // [1051] 原为 > Sexy::IMAGE_SEEDBANK->mWidth
			{
				mBoard->mSeedBank->mY += 2;
				if (mBoard->mSeedBank->mY > 0)
				{
					mBoard->mSeedBank->mY = 0;
				}
			}
		}
	}

	if (mApp->IsWhackAZombieLevel())
	{
		WhackAZombieUpdate();
	}
	if (mApp->IsIZombieLevel())
	{
		IZombieUpdate();
	}
	if (mApp->IsSlotMachineLevel())
	{
		UpdateSlotMachine();
	}
	if (mApp->mGameMode == GAMEMODE_CHALLENGE_SPEED)
	{

		mBoard->UpdateGame();
	}
	if (mApp->mGameMode == GAMEMODE_CHALLENGE_RAINING_SEEDS)
	{
		UpdateRainingSeeds();
	}
	if (mApp->mGameMode == GAMEMODE_CHALLENGE_PORTAL_COMBAT)
	{
		UpdatePortalCombat();
	}
	if (mApp->IsSquirrelLevel())
	{
		SquirrelUpdate();
	}
	if (mApp->mGameMode == GAMEMODE_CHALLENGE_ZOMBIQUARIUM)
	{
		ZombiquariumUpdate();
	}
	if (mApp->mGameMode == GAMEMODE_TREE_OF_WISDOM)
	{
		TreeOfWisdomUpdate();
	}
	if (mApp->mGameMode == GAMEMODE_CHALLENGE_ICE)
	{
		if (mBoard->mMainCounter == ICE_CHALLANGE_DELAY)
		{
			mApp->PlayFoley(FOLEY_FLOOP);
			mApp->PlaySample(Sexy::SOUND_LOSEMUSIC);
		}
	}

	if (mApp->mGameMode == GAMEMODE_CHALLENGE_LAST_STAND)
	{
		LastStandUpate();
	}
	
	Reanimation* aReanim = mApp->ReanimationTryToGet(mReanimChallenge);
	if (aReanim && aReanim->mIsAttachment)
	{
		aReanim->Update();
	}
}






























//0x4249F0
SeedType Challenge::GetArtChallengeSeed(int theGridX, int theGridY)
{
	if (theGridY >= 6)
	{
		return SEED_NONE;
	}

	TOD_ASSERT(theGridX >= 0 && theGridX < ART_CHALLEGE_SIZE_X && theGridY >= 0);  // 上游没有这个断言；测试版 GetArtChallengeSeed 420E20 第 2492 行有

	if (mApp->mGameMode == GAMEMODE_CHALLENGE_ART_CHALLENGE_1)  // 原为先取 GameMode aGameMode = mApp->mGameMode;，再三句一行的 if (aGameMode == …) return …; 与 return SEED_NONE;；照测试版的行号表排，说明见档尾（Challenge::GetArtChallengeSeed）
	{
		return gArtChallengeWallnut[theGridY][theGridX];
	}
	else if (mApp->mGameMode == GAMEMODE_CHALLENGE_ART_CHALLENGE_2)
	{
		return gArtChallengeSunFlower[theGridY][theGridX];
	}
	else if (mApp->mGameMode == GAMEMODE_CHALLENGE_SEEING_STARS)
	{
		return gArtChallengeStarfruit[theGridY][theGridX];
	}
	else
	{
		return SEED_NONE;
	}
}
//0x424A40
void Challenge::SpawnLevelAward(int theGridX, int theGridY)
{
	if (mBoard->HasLevelAwardDropped())
		return;

	float aPosX = mBoard->GridToPixelX(theGridX, theGridY) + 40;
	float aPosY = mBoard->GridToPixelY(theGridX, theGridY) + 40;
	CoinType aCoinType;
	// 原为只判断 IsFirstTimeAdventureMode()。测试版 420EB0 第 2523 行先呼叫 IsAdventureMode（420F01）、再呼叫
	// IsFirstTimeAdventureMode（420F11）：多一个重复的判断（结果相同；1051 两个都内联）。这样写与测试版的机器码相同
	if (mApp->IsAdventureMode() && mApp->IsFirstTimeAdventureMode())
	{
		aCoinType = COIN_FINAL_SEED_PACKET;
	}
	else
	{
		// [1051] 原为一个三层的 ?: 运算式。原版这里内联 TrophiesNeedForGoldSunflower（424B15 起三次 call GetNumTrophies），
		//        钱袋那一支排在最后（424B42 mov esi,12h）。先存 bool、不成立的一支写在前面是推测的写法；测试版 420EB0 的行号表是 2527 判断、2529 钱袋、2531 奖杯，照那样写成一串 else if 编出来也相同（对照建置）
		bool aGetMoneyBag = mApp->IsAdventureMode() || mApp->HasBeatenChallenge(mApp->mGameMode);
		if (!aGetMoneyBag)
		{
			aCoinType = mApp->TrophiesNeedForGoldSunflower() == 1 ? COIN_AWARD_GOLD_SUNFLOWER : COIN_TROPHY;  // [1051] 原版：只差 1 座时给金向日葵奖杯
		}
		else
		{
			aCoinType = COIN_AWARD_MONEY_BAG;
		}
	}

	mBoard->mLevelAwardSpawned = true;
	mApp->mBoardResult = BOARDRESULT_WON;
	mApp->PlayFoley(FOLEY_SPAWN_SUN);
	Coin* aCoin = mBoard->AddCoin(aPosX, aPosY, aCoinType, COIN_MOTION_COIN);
	mApp->AddTodParticle(BOARD_WIDTH / 2, BOARD_HEIGHT / 2, RENDER_LAYER_TOP, PARTICLE_SCREEN_FLASH);

	if (mApp->mGameMode == GAMEMODE_CHALLENGE_ZOMBIQUARIUM)
	{
		aCoin->Collect();
	}
	else if (!mApp->IsIZombieLevel())
	{
		for (Zombie* aZombie = NULL; mBoard->IterateZombies(aZombie); )
		{
			if (!aZombie->IsDeadOrDying())
			{
				aZombie->TakeDamage(1800, 0U);
			}
		}
	}
}

void Challenge::CheckForCompleteArtChallenge(int theGridX, int theGridY)  //0x424C90
{
	if (mBoard->HasLevelAwardDropped())
		return;



	for (int aGridY = 0; aGridY < MAX_GRIDSIZEY; aGridY++)
	{
		for (int aGridX = 0; aGridX < GRIDSIZEX; aGridX++)
		{
			SeedType aSeedType = GetArtChallengeSeed(aGridX, aGridY);
			if (aSeedType != SEED_NONE)
			{



				Plant* aPlant = mBoard->GetTopPlantAt(aGridX, aGridY, TOPPLANT_ONLY_NORMAL_POSITION);
				if (aPlant == NULL || aPlant->mSeedType != aSeedType)
				{
					return;
				}
			}
		}
	}
	SpawnLevelAward(theGridX, theGridY);
}

void Challenge::DrawArtChallenge(Graphics* g)  //0x424DE0  // 名字照测试版 PDB：aPosX、aPosY
{
	g->SetColorizeImages(true);
	g->SetColor(Color(255, 255, 255, 100));

	for (int aRow = 0; aRow < MAX_GRIDSIZEY; aRow++)
	{
		for (int aCol = 0; aCol < GRIDSIZEX; aCol++)
		{
			SeedType aSeedType = GetArtChallengeSeed(aCol, aRow);
			if (aSeedType != SEED_NONE)
			{



				if (mBoard->GetTopPlantAt(aCol, aRow, TOPPLANT_ONLY_NORMAL_POSITION) == NULL)  // 测试版 4210A0 的行号表在第 2606 行另有一笔（+0052，GetTopPlantAt；SEED_NONE 的比较在第 2601 行）。据此推测为两层 if；测试版 2615 与 2619 之间只有三行，这样写多一行
				{  // 内层 { 之后空四行：aPosX、aPosY、DrawSeedType 落在测试版的第 2612、2613、2615 行




					float aPosX = mBoard->GridToPixelX(aCol, aRow);
					float aPosY = mBoard->GridToPixelY(aCol, aRow);

					Plant::DrawSeedType(g, aSeedType, SEED_NONE, VARIATION_NORMAL, aPosX, aPosY);
				}
			}
		}
	}
#if 0  // [1051] 原版 0x424DE0 没有这一段（IMAGE_GOOGLYEYE 据说是 Beta 0.1.1 才有的资源，1051 与测试版的 exe 里都找不到这个资源名）
	if (mApp->mGameMode == GAMEMODE_CHALLENGE_ART_CHALLENGE_1)
	{
		g->DrawImage(Sexy::IMAGE_GOOGLYEYE, 357, 174);
		g->DrawImage(Sexy::IMAGE_GOOGLYEYE, 516, 174);
	}
#endif  // [1051]
	g->SetColorizeImages(false);





}

void Challenge::DrawBeghouled(Graphics* g)  //0x424FB0
{
	for (int aGridY = 0; aGridY < 5; aGridY++)  // [1051] 原版只画 5 行（原为 MAX_GRID_SIZE_Y，6 行）
	{
		for (int aGridX = 0; aGridX < GRIDSIZEX; aGridX++)
		{
			if (mBeghouledEated[aGridX][aGridY])
			{
				int aPosX = mBoard->GridToPixelX(aGridX, aGridY) - 8;
				int aPosY = mBoard->GridToPixelY(aGridX, aGridY) + 40;
				g->DrawImageCel(Sexy::IMAGE_CRATER, aPosX, aPosY, 1, 0);
			}
		}
	}
			
	if (mApp->mGameMode == GAMEMODE_CHALLENGE_BEGHOULED_TWIST)
	{
		int aMouseX = mApp->mWidgetManager->mLastMouseX - mBoard->mX;
		int aMouseY = mApp->mWidgetManager->mLastMouseY - mBoard->mY;
		HitResult aHitResult;
		mBoard->MouseHitTest(aMouseX, aMouseY, &aHitResult);  // [1051] 上游没有减 Board 的位置

		if (mChallengeGridX != -1 && mChallengeGridY != -1 && aHitResult.mObjectType != OBJECT_TYPE_COIN)
		{
			float aPixelX = mBoard->GridToPixelX(mChallengeGridX, mChallengeGridY) + 80.0f;  // 说明见档尾（Challenge::DrawBeghouled）
			float aPixelY = mBoard->GridToPixelY(mChallengeGridX, mChallengeGridY) + 100;
			// [1051] 原为写在 TodScaleRotateTransformMatrix 之后。原版 425112 读 IMAGE_BEGHOULED_TWIST_OVERLAY、42512F～42513B 建 aSrcRect，
			Rect aSrcRect = Rect(0, 0, Sexy::IMAGE_BEGHOULED_TWIST_OVERLAY->mWidth, Sexy::IMAGE_BEGHOULED_TWIST_OVERLAY->mHeight);  //        都在 425163 建 aTransform 之前。结果相同

			float aRotation = -mBoard->mMainCounter * (2 * PI) * 0.001f;  // [1051] 原为 0.01f  // [1051] 角度先存进区域变量：原版 42515F fstp 角度之后 425163 才建 aTransform

			SexyTransform2D aTransform;
			TodScaleRotateTransformMatrix(aTransform, aPixelX, aPixelY, aRotation, 1, 1);
			// [1051] 原为直接传 Color(255, 255, 255, 128)。原版 4251AB 先建构颜色、4251B0 才读 g 与 4251B4 的 mDrawMode（引数由右往左求值，
			Color aColor(255, 255, 255, 128);  //        暂存物件会在 mDrawMode 之后才建构）：颜色是先宣告的区域变量。结果相同

			TodBltMatrix(g, Sexy::IMAGE_BEGHOULED_TWIST_OVERLAY, aTransform, g->mClipRect, aColor, g->mDrawMode, aSrcRect);
		}
	}
}

void Challenge::DrawSlotMachine(Graphics* g)  //0x4251E0
{
	if (mApp->mGameScene == SCENE_ZOMBIES_WON)
		return;



	Graphics gBoardParent = Graphics(*g);
	if (mSlotMachineRollCount < 3 && mBoard->mCursorObject->mCursorType == CURSOR_TYPE_NORMAL &&



		mChallengeState != STATECHALLENGE_SLOT_MACHINE_ROLLING && !mBoard->HasLevelAwardDropped())
	{
		Color aFlashingColor = GetFlashingColor(mBoard->mMainCounter, 75);  // 说明见档尾（Challenge::DrawSlotMachine）
		gBoardParent.SetColorizeImages(true);
		gBoardParent.SetColor(aFlashingColor);
	}

	gBoardParent.mTransX = mBoard->mSeedBank->mX - mBoard->mX;
	gBoardParent.mTransY = mBoard->mSeedBank->mY - mBoard->mY;

	Reanimation* aSlotMachineReanim = mApp->ReanimationGet(mReanimChallenge);
	aSlotMachineReanim->Draw(&gBoardParent);
}

void Challenge::DrawBackdrop(Graphics* g)  //0x425300
{
	if (mApp->IsArtChallenge())
	{
		DrawArtChallenge(g);
	}
	if (mApp->mGameMode == GAMEMODE_TREE_OF_WISDOM)
	{
		TreeOfWisdomDraw(g);
	}

	if (mApp->mGameMode == GAMEMODE_CHALLENGE_BEGHOULED || mApp->mGameMode == GAMEMODE_CHALLENGE_BEGHOULED_TWIST)
	{
		DrawBeghouled(g);
	}
	if (mApp->IsWallnutBowlingLevel())
	{
		if (mShowBowlingLine)
		{
			g->DrawImage(Sexy::IMAGE_WALLNUT_BOWLINGSTRIPE, 268, 77);
		}
	}
	if (mApp->mGameMode == GAMEMODE_PUZZLE_I_ZOMBIE_1 ||
		mApp->mGameMode == GAMEMODE_PUZZLE_I_ZOMBIE_2 ||
		mApp->mGameMode == GAMEMODE_PUZZLE_I_ZOMBIE_3 ||
		mApp->mGameMode == GAMEMODE_PUZZLE_I_ZOMBIE_4 ||
		mApp->mGameMode == GAMEMODE_PUZZLE_I_ZOMBIE_5)
	{
		g->DrawImage(Sexy::IMAGE_WALLNUT_BOWLINGSTRIPE, 352, 73);
	}
	if (mApp->mGameMode == GAMEMODE_PUZZLE_I_ZOMBIE_6 ||
		mApp->mGameMode == GAMEMODE_PUZZLE_I_ZOMBIE_7 ||
		mApp->mGameMode == GAMEMODE_PUZZLE_I_ZOMBIE_8 ||
		mApp->mGameMode == GAMEMODE_PUZZLE_I_ZOMBIE_ENDLESS)
	{
		g->DrawImage(Sexy::IMAGE_WALLNUT_BOWLINGSTRIPE, 432, 73);
	}
	if (mApp->mGameMode == GAMEMODE_PUZZLE_I_ZOMBIE_9)
	{
		g->DrawImage(Sexy::IMAGE_WALLNUT_BOWLINGSTRIPE, 512, 73);
	}
	if (mApp->IsSlotMachineLevel())  // [1051] 原为比较开头存下的 aGameMode。原版 425421 mov eax,[esi] / cmp [eax+768h],0（mApp->mBoard）/ cmp [eax+7F8h],12h： 内联的 IsSlotMachineLevel()；42543E mov esi,[esi] / cmp [esi+7F8h],2Bh：重读 mApp->mGameMode
	{
		DrawSlotMachine(g);
	}







	if (mApp->mGameMode == GAMEMODE_CHALLENGE_ZEN_GARDEN)
	{
		mApp->mZenGarden->DrawBackdrop(g);
	}
}

void Challenge::PlantAdded(Plant* thePlant)  //0x425460
{
	if (mApp->IsArtChallenge())
	{
		SeedType anArtSeed = GetArtChallengeSeed(thePlant->mPlantCol, thePlant->mRow);
		if (anArtSeed != SEED_NONE && anArtSeed == thePlant->mSeedType)
		{
			mApp->PlayFoley(FOLEY_ART_CHALLENGE);
			mApp->AddTodParticle(thePlant->mX + 40, thePlant->mY + 40, RENDER_LAYER_TOP, PARTICLE_PRESENT_PICKUP);
			CheckForCompleteArtChallenge(thePlant->mPlantCol, thePlant->mRow);
		}
	}
}

PlantingReason Challenge::CanPlantAt(int theGridX, int theGridY, SeedType theType)  //0x425550  // 名字照测试版 PDB：theSeedType→theType
{
	if (mApp->IsWallnutBowlingLevel())
	{
		if (theGridX > 2)  // [1051] 原为 return theGridX > 2 ? PLANTING_NOT_PASSED_LINE : PLANTING_OK;。原版是分支（425584 jle 到共用的 xor eax,eax; 42558B mov eax,7）
		{
			return PLANTING_NOT_PASSED_LINE;
		}
	}
	else if (mApp->IsIZombieLevel())
	{
		int aLimit = 6;
		if (mApp->mGameMode == GAMEMODE_PUZZLE_I_ZOMBIE_1 || mApp->mGameMode == GAMEMODE_PUZZLE_I_ZOMBIE_2 || mApp->mGameMode == GAMEMODE_PUZZLE_I_ZOMBIE_3 ||




			mApp->mGameMode == GAMEMODE_PUZZLE_I_ZOMBIE_4 || mApp->mGameMode == GAMEMODE_PUZZLE_I_ZOMBIE_5)
		{
			aLimit = 4;
		}
		if (mApp->mGameMode == GAMEMODE_PUZZLE_I_ZOMBIE_6 || mApp->mGameMode == GAMEMODE_PUZZLE_I_ZOMBIE_7 || mApp->mGameMode == GAMEMODE_PUZZLE_I_ZOMBIE_8 ||



			mApp->mGameMode == GAMEMODE_PUZZLE_I_ZOMBIE_ENDLESS)
		{
			aLimit = 5;
		}

		if (theType == SEED_ZOMBIE_BUNGEE)
		{
			return theGridX < aLimit ? PLANTING_OK : PLANTING_NOT_HERE;
		}







		else if (IsZombieSeedType(theType))
		{
			return theGridX >= aLimit ? PLANTING_OK : PLANTING_NOT_HERE;
		}
	}







	else if (mApp->IsArtChallenge())
	{
		SeedType anArtSeed = GetArtChallengeSeed(theGridX, theGridY);
		if (anArtSeed != SEED_NONE && anArtSeed != theType && theType != SEED_LILYPAD && theType != SEED_PUMPKINSHELL)
		{
			return PLANTING_NOT_ON_ART;
		}
		if (mApp->mGameMode == GAMEMODE_CHALLENGE_ART_CHALLENGE_1)
		{

			if (theGridX == 4 && theGridY == 1)
			{
				return PLANTING_NOT_HERE;
			}
			if (theGridX == 6 && theGridY == 1)
			{
				return PLANTING_NOT_HERE;
			}
		}
	}
	else if (mApp->IsFinalBossLevel())
	{
		if (theGridX >= 8)
		{
			return PLANTING_NOT_HERE;
		}
	}

	return PLANTING_OK;
}

void Challenge::InitZombieWavesSurvival()  //0x425690
{
	mBoard->mZombieAllowed[ZOMBIE_NORMAL] = true;
	MTRand aLevelRNG = MTRand(mBoard->GetLevelRandSeed());

	if (aLevelRNG.Next((unsigned long)5) == 0)
	{
		mBoard->mZombieAllowed[ZOMBIE_NEWSPAPER] = true;
	}
	else
	{
		mBoard->mZombieAllowed[ZOMBIE_TRAFFIC_CONE] = true;
	}

	int aCapacity = min(mSurvivalStage + 1, 9);
	while (aCapacity > 0)
	{
		ZombieType aRandZombie = (ZombieType)aLevelRNG.Next((unsigned long)NUM_ZOMBIE_TYPES);
		if (mBoard->mZombieAllowed[aRandZombie])																	continue;
		if (mBoard->IsZombieTypePoolOnly(aRandZombie) && !mBoard->StageHasPool())									continue;
		if (mBoard->StageHasRoof() && (aRandZombie == ZOMBIE_DIGGER || aRandZombie == ZOMBIE_DANCER))				continue;
		if (mBoard->StageHasGraveStones() && aRandZombie == ZOMBIE_ZAMBONI)											continue;
		if (!mBoard->StageHasRoof() && !mApp->IsSurvivalEndless(mApp->mGameMode) && aRandZombie == ZOMBIE_BUNGEE)	continue;
		// [1051] 原版：完成不到 4 面旗时不选巨人与冰车（0x42579F）
		if (mBoard->GetSurvivalFlagsCompleted() < 4 && (aRandZombie == ZOMBIE_GARGANTUAR || aRandZombie == ZOMBIE_ZAMBONI))    continue;
		if (mBoard->GetSurvivalFlagsCompleted() < 10 && aRandZombie == ZOMBIE_REDEYE_GARGANTUAR)                                continue;
		// [1051] 原版：只限模式 1~3（白天／黑夜／泳池的普通生存），原为 IsSurvivalNormal()
		if ((mApp->mGameMode == GameMode::GAMEMODE_SURVIVAL_NORMAL_STAGE_1 || mApp->mGameMode == GameMode::GAMEMODE_SURVIVAL_NORMAL_STAGE_2 ||
			mApp->mGameMode == GameMode::GAMEMODE_SURVIVAL_NORMAL_STAGE_3) && aRandZombie > ZOMBIE_SNORKEL)                    continue;
		// [1051] DUCKY_TUBE 原排在 IsZombotany 之后；原版在它之前（4257EE cmp edi,0Ah）
		if (mBoard->IsZombieTypeSpawnedOnly(aRandZombie) || aRandZombie == ZOMBIE_DUCKY_TUBE ||
			aRandZombie == ZOMBIE_PEA_HEAD || aRandZombie == ZOMBIE_WALLNUT_HEAD || aRandZombie == ZOMBIE_TALLNUT_HEAD ||
			aRandZombie == ZOMBIE_JALAPENO_HEAD || aRandZombie == ZOMBIE_GATLING_HEAD || aRandZombie == ZOMBIE_SQUASH_HEAD ||  // 原为 Zombie::IsZombotany(aRandZombie)
			aRandZombie == ZOMBIE_YETI)											continue;

		mBoard->mZombieAllowed[aRandZombie] = true;
		aCapacity--;
	}
}

void Challenge::InitZombieWavesFromList(ZombieType* theZombieList, int theListLength)
{
	for (int i = 0; i < theListLength; i++)
	{
		mBoard->mZombieAllowed[(int)theZombieList[i]] = true;
	}
}
















































//0x425840
void Challenge::InitZombieWaves()
{
	// [1051] 原版每一句都重读 mBoard（42588A mov edx,[esi+4] / mov byte ptr [edx+54D4h],bl、425893 mov eax,[esi+4] / …），
	//        即每句写 mBoard->mZombieAllowed[…] = true;，没有先取一次的 aList 指针
	if (mApp->IsSurvivalMode())
	{
		// [1051] 原为 if (mSurvivalStage == 0) { if (IsSurvivalNormal) … else … } else …。原版 42585A test eax,eax / jne 425878（→ InitZombieWavesSurvival）、
		//        42586A jbe 425C04 之后 425870 再 test eax,eax / je 425A6A：mSurvivalStage == 0 判断两次
		if (mSurvivalStage == 0 && mApp->IsSurvivalNormal(mApp->mGameMode))
		{
			mBoard->mZombieAllowed[ZOMBIE_NORMAL] = true;
			mBoard->mZombieAllowed[ZOMBIE_TRAFFIC_CONE] = true;
		}
		else if (mSurvivalStage == 0)
		{
			mBoard->mZombieAllowed[ZOMBIE_NORMAL] = true;
			mBoard->mZombieAllowed[ZOMBIE_TRAFFIC_CONE] = true;
			mBoard->mZombieAllowed[ZOMBIE_PAIL] = true;
		}
		else InitZombieWavesSurvival();
	}
	else
	{
		// [1051] 原为开头先存 aGameMode、整个 if 链平铺。原版 42585E 在生存模式那一支里重读 mov ecx,[ecx+7F8h]（不用存起来的模式），
		//        其他模式由 425883 mov edx,eax 才存进 edx：模式在生存模式那一支之后才存进区域变数。测试版 4214A0 不把模式留在暂存器里，每次比较都由 mApp 重读（共读 7 次）：所以这里不存区域变数，1051 的机器码仍相同
		if (mApp->mGameMode == GAMEMODE_CHALLENGE_SPEED)
		{
			mBoard->mZombieAllowed[ZOMBIE_NORMAL] = true;
			mBoard->mZombieAllowed[ZOMBIE_TRAFFIC_CONE] = true;
			mBoard->mZombieAllowed[ZOMBIE_DOLPHIN_RIDER] = true;
			mBoard->mZombieAllowed[ZOMBIE_POLEVAULTER] = true;
		}
		else if (mApp->mGameMode == GAMEMODE_CHALLENGE_POGO_PARTY)
		{
			mBoard->mZombieAllowed[ZOMBIE_POGO] = true;
		}
		else if (mApp->IsBungeeBlitzLevel())
		{
			// [1051] 原版次序 54D4h、54D8h、54D6h、54E9h（4258D2～4258ED）：PAIL 在 TRAFFIC_CONE 之前
			mBoard->mZombieAllowed[ZOMBIE_NORMAL] = true;
			mBoard->mZombieAllowed[ZOMBIE_PAIL] = true;
			mBoard->mZombieAllowed[ZOMBIE_TRAFFIC_CONE] = true;
			mBoard->mZombieAllowed[ZOMBIE_LADDER] = true;
		}
		else if (mApp->mGameMode == GAMEMODE_CHALLENGE_SUNNY_DAY)
		{
			mBoard->mZombieAllowed[ZOMBIE_NORMAL] = true;
			mBoard->mZombieAllowed[ZOMBIE_PAIL] = true;
			mBoard->mZombieAllowed[ZOMBIE_TRAFFIC_CONE] = true;
			mBoard->mZombieAllowed[ZOMBIE_FOOTBALL] = true;
			mBoard->mZombieAllowed[ZOMBIE_POLEVAULTER] = true;
			mBoard->mZombieAllowed[ZOMBIE_JACK_IN_THE_BOX] = true;
		}
		else if (mApp->mGameMode == GAMEMODE_CHALLENGE_PORTAL_COMBAT)
		{
			mBoard->mZombieAllowed[ZOMBIE_NORMAL] = true;
			mBoard->mZombieAllowed[ZOMBIE_PAIL] = true;
			mBoard->mZombieAllowed[ZOMBIE_FOOTBALL] = true;
			mBoard->mZombieAllowed[ZOMBIE_BALLOON] = true;
		}
		else if (mApp->IsLittleTroubleLevel())
		{
			mBoard->mZombieAllowed[ZOMBIE_NORMAL] = true;
			mBoard->mZombieAllowed[ZOMBIE_TRAFFIC_CONE] = true;
			mBoard->mZombieAllowed[ZOMBIE_FOOTBALL] = true;
			mBoard->mZombieAllowed[ZOMBIE_SNORKEL] = true;
		}
		else if (mApp->mGameMode == GAMEMODE_CHALLENGE_BIG_TIME)
		{
			mBoard->mZombieAllowed[ZOMBIE_NORMAL] = true;
			mBoard->mZombieAllowed[ZOMBIE_TRAFFIC_CONE] = true;
			mBoard->mZombieAllowed[ZOMBIE_PAIL] = true;
			mBoard->mZombieAllowed[ZOMBIE_DOOR] = true;
			mBoard->mZombieAllowed[ZOMBIE_FOOTBALL] = true;
			mBoard->mZombieAllowed[ZOMBIE_JACK_IN_THE_BOX] = true;
		}
		else if (mApp->mGameMode == GAMEMODE_CHALLENGE_RAINING_SEEDS)
		{
			mBoard->mZombieAllowed[ZOMBIE_NORMAL] = true;
			mBoard->mZombieAllowed[ZOMBIE_TRAFFIC_CONE] = true;
			mBoard->mZombieAllowed[ZOMBIE_PAIL] = true;
			mBoard->mZombieAllowed[ZOMBIE_DOOR] = true;
			mBoard->mZombieAllowed[ZOMBIE_FOOTBALL] = true;
			mBoard->mZombieAllowed[ZOMBIE_NEWSPAPER] = true;
			mBoard->mZombieAllowed[ZOMBIE_JACK_IN_THE_BOX] = true;
			mBoard->mZombieAllowed[ZOMBIE_BUNGEE] = true;
		}
		else if (mApp->mGameMode == GAMEMODE_CHALLENGE_HIGH_GRAVITY)
		{
			mBoard->mZombieAllowed[ZOMBIE_NORMAL] = true;
			mBoard->mZombieAllowed[ZOMBIE_TRAFFIC_CONE] = true;
			mBoard->mZombieAllowed[ZOMBIE_PAIL] = true;
			mBoard->mZombieAllowed[ZOMBIE_DOOR] = true;
			mBoard->mZombieAllowed[ZOMBIE_BALLOON] = true;
		}
		else if (mApp->IsWhackAZombieLevel())
		{
			mBoard->mZombieAllowed[ZOMBIE_NORMAL] = true;
			mBoard->mZombieAllowed[ZOMBIE_TRAFFIC_CONE] = true;
			mBoard->mZombieAllowed[ZOMBIE_PAIL] = true;
		}
		else if (mApp->mGameMode == GAMEMODE_CHALLENGE_BOBSLED_BONANZA)
		{
			mBoard->mZombieAllowed[ZOMBIE_BOBSLED] = true;
			mBoard->mZombieAllowed[ZOMBIE_ZAMBONI] = true;
		}
		else if (mApp->mGameMode == GAMEMODE_CHALLENGE_AIR_RAID)
		{
			mBoard->mZombieAllowed[ZOMBIE_BALLOON] = true;
		}
		else if (mApp->mGameMode == GAMEMODE_CHALLENGE_BEGHOULED || mApp->mGameMode == GAMEMODE_CHALLENGE_BEGHOULED_TWIST)
		{
			mBoard->mZombieAllowed[ZOMBIE_NORMAL] = true;
			mBoard->mZombieAllowed[ZOMBIE_TRAFFIC_CONE] = true;
			mBoard->mZombieAllowed[ZOMBIE_PAIL] = true;
			mBoard->mZombieAllowed[ZOMBIE_DOOR] = true;
			mBoard->mZombieAllowed[ZOMBIE_FOOTBALL] = true;
			mBoard->mZombieAllowed[ZOMBIE_NEWSPAPER] = true;
		}
		else if (mApp->mGameMode == GAMEMODE_CHALLENGE_LAST_STAND)
		{
			mBoard->mZombieAllowed[ZOMBIE_NORMAL] = true;
			mBoard->mZombieAllowed[ZOMBIE_TRAFFIC_CONE] = true;
			mBoard->mZombieAllowed[ZOMBIE_PAIL] = true;
			mBoard->mZombieAllowed[ZOMBIE_DOOR] = true;
			mBoard->mZombieAllowed[ZOMBIE_FOOTBALL] = true;
			mBoard->mZombieAllowed[ZOMBIE_NEWSPAPER] = true;
			mBoard->mZombieAllowed[ZOMBIE_JACK_IN_THE_BOX] = true;
			mBoard->mZombieAllowed[ZOMBIE_POLEVAULTER] = true;
			mBoard->mZombieAllowed[ZOMBIE_DOLPHIN_RIDER] = true;
			mBoard->mZombieAllowed[ZOMBIE_LADDER] = true;
		}
		else if (mApp->mGameMode == GAMEMODE_CHALLENGE_COLUMN)
		{
			mBoard->mZombieAllowed[ZOMBIE_NORMAL] = true;
			mBoard->mZombieAllowed[ZOMBIE_TRAFFIC_CONE] = true;
			mBoard->mZombieAllowed[ZOMBIE_PAIL] = true;
			mBoard->mZombieAllowed[ZOMBIE_FOOTBALL] = true;
		}
		else if (mApp->mGameMode == GAMEMODE_CHALLENGE_INVISIGHOUL)
		{
			mBoard->mZombieAllowed[ZOMBIE_NORMAL] = true;
			mBoard->mZombieAllowed[ZOMBIE_TRAFFIC_CONE] = true;
			mBoard->mZombieAllowed[ZOMBIE_PAIL] = true;
			mBoard->mZombieAllowed[ZOMBIE_DOLPHIN_RIDER] = true;
			mBoard->mZombieAllowed[ZOMBIE_ZAMBONI] = true;
			mBoard->mZombieAllowed[ZOMBIE_JACK_IN_THE_BOX] = true;
		}
		else if (mApp->mGameMode == GAMEMODE_CHALLENGE_WAR_AND_PEAS)
		{
			mBoard->mZombieAllowed[ZOMBIE_PEA_HEAD] = true;
			mBoard->mZombieAllowed[ZOMBIE_WALLNUT_HEAD] = true;
		}
		else if (mApp->mGameMode == GAMEMODE_CHALLENGE_WAR_AND_PEAS_2)
		{
			mBoard->mZombieAllowed[ZOMBIE_PEA_HEAD] = true;
			mBoard->mZombieAllowed[ZOMBIE_WALLNUT_HEAD] = true;
			mBoard->mZombieAllowed[ZOMBIE_JALAPENO_HEAD] = true;
			mBoard->mZombieAllowed[ZOMBIE_GATLING_HEAD] = true;
			mBoard->mZombieAllowed[ZOMBIE_SQUASH_HEAD] = true;
			mBoard->mZombieAllowed[ZOMBIE_TALLNUT_HEAD] = true;
		}
		else if (mApp->IsShovelLevel())
		{
			mBoard->mZombieAllowed[ZOMBIE_NORMAL] = true;
			mBoard->mZombieAllowed[ZOMBIE_TRAFFIC_CONE] = true;
		}
		// [1051] 原版这里没有 IsWallnutBowlingLevel() 的外层判断：IsShovelLevel 之后直接 425C1B cmp edx,11h / je 425CC1、
		//        425C24 test edx,edx / je 425CC1、425C2C cmp edx,21h / jne 425C75（→ IsStormyNightLevel），整个函数里没有 call 453840
		else if (mApp->mGameMode == GAMEMODE_CHALLENGE_WALLNUT_BOWLING || mApp->IsAdventureMode())
		{
			mBoard->mZombieAllowed[ZOMBIE_NORMAL] = true;
			mBoard->mZombieAllowed[ZOMBIE_TRAFFIC_CONE] = true;
			mBoard->mZombieAllowed[ZOMBIE_PAIL] = true;
			mBoard->mZombieAllowed[ZOMBIE_POLEVAULTER] = true;
			mBoard->mZombieAllowed[ZOMBIE_NEWSPAPER] = true;
		}
		else if (mApp->mGameMode == GAMEMODE_CHALLENGE_WALLNUT_BOWLING_2)
		{
			mBoard->mZombieAllowed[ZOMBIE_NORMAL] = true;
			mBoard->mZombieAllowed[ZOMBIE_TRAFFIC_CONE] = true;
			mBoard->mZombieAllowed[ZOMBIE_PAIL] = true;
			mBoard->mZombieAllowed[ZOMBIE_POLEVAULTER] = true;
			mBoard->mZombieAllowed[ZOMBIE_NEWSPAPER] = true;
			mBoard->mZombieAllowed[ZOMBIE_DANCER] = true;
			mBoard->mZombieAllowed[ZOMBIE_DOOR] = true;
		}
		else if (mApp->IsStormyNightLevel())
		{
			mBoard->mZombieAllowed[ZOMBIE_NORMAL] = true;
			mBoard->mZombieAllowed[ZOMBIE_TRAFFIC_CONE] = true;
			mBoard->mZombieAllowed[ZOMBIE_DOLPHIN_RIDER] = true;
			mBoard->mZombieAllowed[ZOMBIE_BALLOON] = true;
		}
		else
		{
			mBoard->mZombieAllowed[ZOMBIE_NORMAL] = true;
			mBoard->mZombieAllowed[ZOMBIE_TRAFFIC_CONE] = true;
			mBoard->mZombieAllowed[ZOMBIE_PAIL] = true;
		}
	}

	if (mApp->CanSpawnYetis() && !mApp->IsWhackAZombieLevel() && !mApp->IsLittleTroubleLevel())
		mBoard->mZombieAllowed[ZOMBIE_YETI] = true;
}
void Challenge::WhackAZombiePlaceGraves(int theGraveCount)  //0x425DA0
{
	TodWeightedGridArray aPicks[GRIDSIZEX * MAX_GRIDSIZEY];  // [1051] 原为 aPicks[36]。原版 425DA6 sub esp,2ACh，比 36 个多 0D8h＝18 个（12 位元组一个），即 GRIDSIZEX * MAX_GRIDSIZEY＝54 个
	int aPickCount = 0;
	for (int aCol = 3; aCol < GRIDSIZEX; aCol++)
	{
		for (int aRow = 0; aRow < MAX_GRIDSIZEY; aRow++)
		{
			if (!mBoard->CanAddGraveStoneAt(aCol, aRow))
				continue;

			// [1051] 原为 TodWeightedGridArray* aPick = &aPicks[aPickCount++]; aPick->mWeight = … ? 1 : 100000; aPick->mX = aCol; aPick->mY = aRow;。
			//        原版 425E7B je / 写 1 / jmp / 写 186A0h（两支各自写），425E95 才 aPickCount + 1，接着写 mX、mY
			Plant* aPlant = mBoard->GetTopPlantAt(aCol, aRow, TOPPLANT_ANY);

			if (aPlant)
				aPicks[aPickCount].mWeight = 1;
			else
				aPicks[aPickCount].mWeight = 100000;
			aPicks[aPickCount].mX = aCol;
			aPicks[aPickCount].mY = aRow;





			aPickCount++;
		}
	}

	if (theGraveCount > aPickCount)
	{
		theGraveCount = aPickCount;
	}

	if (aPickCount == 0 || theGraveCount <= 0)
		return;



	for (int i = 0; i < theGraveCount; i++)
	{
		TodWeightedGridArray* aPick = TodPickFromWeightedGridArray(aPicks, aPickCount);

		for (Plant* aPlant = NULL; mBoard->IteratePlants(aPlant); )
		{
			if (aPlant->mPlantCol == aPick->mX && aPlant->mRow == aPick->mY)
			{
				aPlant->Die();
			}
		}

		mBoard->AddAGraveStone(aPick->mX, aPick->mY);






		aPick->mWeight = 0;
	}
}

void Challenge::WhackAZombieSpawning()  //0x425FF0  // 名字照测试版 PDB：aGridPickItemArray、aZombieTypeList
{
	if (mBoard->mCurrentWave == mBoard->mNumWaves && mBoard->mZombieCountDown == 0)
		return;



	mBoard->mZombieCountDown--;



	if (mBoard->mZombieCountDown == 100 && mBoard->mCurrentWave > 0)
	{
		int aGraveCount = mBoard->GetGraveStoneCount();

		int aNumGraves = max(1, 5 - aGraveCount);
		WhackAZombiePlaceGraves(aNumGraves);
	}

	if (mBoard->mZombieCountDown == 5)
	{
		mBoard->NextWaveComing();
	}

	if (mBoard->mZombieCountDown == 0)
	{
		mBoard->mZombieCountDown = 2000;
		mBoard->mZombieCountDownStart = mBoard->mZombieCountDown;

		mBoard->mCurrentWave++;

		if (mBoard->mCurrentWave == mBoard->mNumWaves)
		{
			mChallengeStateCounter = 300;
		}
		else
		{
			mChallengeStateCounter = 1;

		}
	}
	else if (mBoard->mZombieCountDown < 300)
	{
		return;
	}

	mChallengeStateCounter--;

	if (mChallengeStateCounter == 0)
	{
		// 在不同阶段下出现路障、铁桶僵尸及出现二、三只僵尸的权重
		const int aDoubleChance[6] = { 0, 30, 10, 10, 15, 18 };
		const int aTripleChance[6] = { 0, 0, 0, 0, 10, 13 };
		const int aPailChance[6] = { 0, 0, 0, 10, 15, 15 };
		const int aConeChance[6] = { 0, 0, 30, 30, 30, 30 };



		// 根据当前波数计算当前处于的阶段
		// [1051] 四张表声明在 aPhase 之前：次序对调后，编译结果就和测试版不同。机器码里两者交错（24 个存入有 15 个在 426127～42616D，晚于 426123 算出的阶段）
		int aPhase = ClampInt((mBoard->mCurrentWave - 1) * 6 / 12, 0, 5);
		// 默认的僵尸数量为 1 只
		int aZombieCount = 1;
		// 默认的僵尸类型为普通僵尸
		ZombieType aZombieType = ZOMBIE_NORMAL;
		int aNumHit = Rand(100);  // 分别取僵尸类型及僵尸数量的随机值
		int aTypeHit = Rand(100);
		bool aIsFinalWave = mBoard->mCurrentWave == mBoard->mNumWaves;  // [1051] 原版 4261BF sete al / 4261C4 mov byte ptr [esp+1Bh],al  // 判断是否为最后一波

		if (aIsFinalWave)  // 确定僵尸数量
		{

			aZombieCount = 20;
		}
		else if (aNumHit < aTripleChance[aPhase])
		{
			aZombieCount = 3;
		}
		else if (aNumHit < aTripleChance[aPhase] + aDoubleChance[aPhase])
		{
			aZombieCount = 2;
		}

		if (aTypeHit < aPailChance[aPhase] && aZombieCount < 3)  // 确定僵尸类型
		{
			aZombieType = ZOMBIE_PAIL;
		}
		else if (aTypeHit < aPailChance[aPhase] + aConeChance[aPhase])
		{
			aZombieType = ZOMBIE_TRAFFIC_CONE;
		}

		// [1051] 原版是两个各 60 个元素的数组：墓碑指针 [esp+88h]（4262BE）与权重数组 [esp+178h]（4262C5 mItem = 下标、4262CC mWeight = 1）；
		GridItem* aGridPickItemArray[60];  //        选中后以 mItem 为下标取墓碑（426369），再把权重清零（426374）。原为一个 MAX_GRAVE_STONES 的权重数组、mItem 存指针
		TodWeightedArray aGridPicks[60];
		int aGridPicksCount = 0;

		for (GridItem* aGridItem = NULL; mBoard->IterateGridItems(aGridItem); )
		{
			if (aGridItem->mGridItemType == GRIDITEM_GRAVESTONE)
			{



				Plant* aPlant = mBoard->GetTopPlantAt(aGridItem->mGridX, aGridItem->mGridY, TOPPLANT_ONLY_NORMAL_POSITION);

				if (aPlant == NULL || aPlant->mSeedType != SEED_GRAVEBUSTER)
				{



					aGridPickItemArray[aGridPicksCount] = aGridItem;
					aGridPicks[aGridPicksCount].mItem = aGridPicksCount;
					aGridPicks[aGridPicksCount].mWeight = 1;
					aGridPicksCount++;
				}
			}
		}
		float aMaxSpeed = TodAnimateCurve(1, 12, mBoard->mCurrentWave, 1, 3, CURVE_EASE_IN);

		if (aZombieCount > aGridPicksCount)
		{
			aZombieCount = aGridPicksCount;
		}

		for (int i = 0; i < aZombieCount; i++)
		{
			int aGraveIndex = TodPickFromWeightedArray(aGridPicks, aGridPicksCount);
			GridItem* aGraveStone = aGridPickItemArray[aGraveIndex];
			 
			aGridPicks[aGraveIndex].mWeight = 0;


			if (aIsFinalWave)
			{
				ZombieType aZombieTypeList[2] = { ZOMBIE_TRAFFIC_CONE, ZOMBIE_PAIL };  // [1051] 原为 Rand(2) == 0 ? ZOMBIE_TRAFFIC_CONE : ZOMBIE_PAIL（neg／sbb）。原版 426381 把 2、4 存进数组再以 Rand(2) 取下标（42639D）
				aZombieType = (ZombieType)TodPickFromArray((const int*)aZombieTypeList, 2);


				aMaxSpeed = 2;
			}

			Zombie* aZombie = mBoard->AddZombie(aZombieType, mBoard->mCurrentWave);

			if (aZombie == NULL)
				break;



			aZombie->RiseFromGrave(aGraveStone->mGridX, aGraveStone->mGridY);
			aZombie->mPhaseCounter = 50;


			aZombie->mVelX = RandRangeFloat(0.5f, aMaxSpeed);
			aZombie->UpdateAnimSpeed();
		}

		int aStateCounterMin = TodAnimateCurve(1, 12, mBoard->mCurrentWave, 100, 30, CURVE_LINEAR);
		int aStateCounterMax = TodAnimateCurve(1, 12, mBoard->mCurrentWave, 200, 60, CURVE_LINEAR);
		mChallengeStateCounter = RandRangeInt(aStateCounterMin, aStateCounterMax);

		if (aIsFinalWave)
		{
			mBoard->mZombieCountDown = 0;
			mChallengeStateCounter = 0;
		}
	}
}

bool Challenge::UpdateZombieSpawning()  //0x426580
{
	if (mApp->IsWhackAZombieLevel())
	{
		WhackAZombieSpawning();
		return true;
	}

	if (mApp->IsFinalBossLevel() ||
		mApp->mGameMode == GAMEMODE_CHALLENGE_ICE ||
		mApp->mGameMode == GAMEMODE_CHALLENGE_ZEN_GARDEN ||
		mApp->mGameMode == GAMEMODE_TREE_OF_WISDOM ||
		mApp->mGameMode == GAMEMODE_CHALLENGE_ZOMBIQUARIUM ||
		mApp->IsIZombieLevel() ||
		mApp->IsSquirrelLevel() ||
		mApp->IsScaryPotterLevel())
	{

		return true;
	}

	if (mApp->mGameMode == GAMEMODE_CHALLENGE_LAST_STAND)
	{
		if (mChallengeState != STATECHALLENGE_LAST_STAND_ONSLAUGHT)
		{
			return true;
		}
	}

	return false;
}

void Challenge::GraveDangerSpawnGraveAt(int x, int y)  //0x426620  // 名字照测试版 PDB：theGridX→x、theGridY→y
{
	for (Plant* aPlant = NULL; mBoard->IteratePlants(aPlant); )
	{
		if (aPlant->mPlantCol == x && aPlant->mRow == y)
		{
			aPlant->Die();
		}
	}

	mBoard->mEnableGraveStones = true;
	GridItem* aGraveStone = mBoard->AddAGraveStone(x, y);
	aGraveStone->AddGraveStoneParticles();
}
void Challenge::GraveDangerSpawnRandomGrave()  //0x4266C0
{
	TodWeightedGridArray aPicks[GRIDSIZEX * MAX_GRIDSIZEY];  // [1051] 原为 aPicks[30]。原版 4266C6 sub esp,2A4h：比 30 个多 120h 个位元组，是 54 个（9×6）
	int aPickCount = 0;
	for (int aCol = 4; aCol < GRIDSIZEX; aCol++)
	{
		for (int aRow = 0; aRow < MAX_GRIDSIZEY; aRow++)
		{
			if (mBoard->CanAddGraveStoneAt(aCol, aRow))
			{


				// [1051] 原为 mWeight = … ? 1 : 100000;。原版 42679A mov [eax],1 / jmp、4267A6 mov [ecx],186A0h：两支各自赋值
				Plant* aPlant = mBoard->GetTopPlantAt(aCol, aRow, TOPPLANT_ANY);

				if (aPlant)
					aPicks[aPickCount].mWeight = 1;
				else
					aPicks[aPickCount].mWeight = 100000;





				aPicks[aPickCount].mX = aCol;
				aPicks[aPickCount].mY = aRow;
				aPickCount++;
			}
		}
	}
	if (!aPickCount)
	{
		return;
	}

	TodWeightedGridArray* aPick = TodPickFromWeightedGridArray(aPicks, aPickCount);
	GraveDangerSpawnGraveAt(aPick->mX, aPick->mY);
}

void Challenge::SpawnZombieWave()  //0x426850
{
	if (mApp->IsContinuousChallenge() && mBoard->mCurrentWave == mBoard->mNumWaves)
	{

		mBoard->mCurrentWave = mBoard->mNumWaves - 1;


		for (int i = 0; i < MAX_ZOMBIES_IN_WAVE; i++)
		{
			ZombieType aWaveZombie = mBoard->mZombiesInWave[mBoard->mCurrentWave][i];
			if (aWaveZombie == ZOMBIE_INVALID)
			{
				break;
			}
			if (aWaveZombie == ZOMBIE_FLAG)
			{
				mBoard->mZombiesInWave[mBoard->mCurrentWave][i] = ZOMBIE_NORMAL;
			}
		}
	}

	bool aIsFlagWave = mBoard->IsFlagWave(mBoard->mCurrentWave);  // [1051] 原为 int aIsFlagWave。原版 4268F8 mov bl,al、426910／4269A9 test bl,bl：bool 变量

	if (mApp->mGameMode == GAMEMODE_CHALLENGE_GRAVE_DANGER)
	{
		if (mBoard->mCurrentWave != mBoard->mNumWaves - 1)
		{
			if (aIsFlagWave)
			{
				mBoard->SpawnZombiesFromGraves();
			}
			else if (mBoard->mCurrentWave > 5)
			{
				GraveDangerSpawnRandomGrave();
			}
		}
	}

	if (mApp->IsSurvivalMode() && mBoard->mBackground == BACKGROUND_2_NIGHT)
	{
		if (mBoard->mCurrentWave == mBoard->mNumWaves - 1)
		{
			int aNumGraves = mBoard->GetGraveStoneCount();
			// [1051] 原为 int aGraveLimit = IsSurvivalNormal(...) ? 8 : 12; if (aNumGraves < aGraveLimit)。
			if (mApp->IsSurvivalNormal(mApp->mGameMode))  // 原版 42696C～42697C：cmp eax,8 / jmp 与 cmp eax,0Ch / jge，两支各写一次比较与呼叫（相同的尾巴被合并）；测试版 42CCA0 也是第 3466、3471 行各比较一次。写成 ?: 只剩一个比较
			{
				if (aNumGraves < 8)
				{
					GraveDangerSpawnRandomGrave();
				}
			} else {
				if (aNumGraves < 12)
				{
					GraveDangerSpawnRandomGrave();
				}
			}
		}
	}
	if (mApp->IsBungeeBlitzLevel() && aIsFlagWave)
	{
		mBoard->DisplayAdvice("[ADVICE_BUNGEES_INCOMING]", MESSAGE_STYLE_HINT_FAST, ADVICE_NONE);
	}
}

void Challenge::DrawStormFlash(Graphics* g, int theTime, int theMaxAmount)  //0x426A20
{
	MTRand aDrawRand = MTRand(mBoard->mMainCounter / 6);
	int aDarkness = TodAnimateCurve(150, 0, theTime, 255 - theMaxAmount, 255, CURVE_LINEAR);
	aDarkness = ClampInt(aDarkness + aDrawRand.NextNoAssert((unsigned long)64) - 32, 0, 255);
	g->SetColor(Color(0, 0, 0, aDarkness));  // 设置暴风雨阴暗的颜色
	g->FillRect(-1000, -1000, 2800, 2600);  // 绘制暴风雨阴暗的主色

	int aFlashAmount = TodAnimateCurve(150, 75, theTime, theMaxAmount, 0, CURVE_LINEAR);  // 设置闪电亮光的颜色
	g->SetColor(Color(255, 255, 255, aFlashAmount));
	g->FillRect(-1000, -1000, 2800, 2600);  // 绘制闪光
}
void Challenge::DrawWeather(Graphics* g)  //0x426B20
{

	if (mApp->IsStormyNightLevel() || mApp->mGameMode == GAMEMODE_CHALLENGE_RAINING_SEEDS)
	{
		DrawRain(g);
	}

	if (mApp->IsStormyNightLevel())
	{
		DrawStormNight(g);
	}
}

void Challenge::DrawRain(Graphics* g)  //0x426B90  // 名字照测试版 PDB：aTimeOffsetX2、aTimeOffsetY（PDB 里还有 int aTimeOffsetY2、x、y，这里没有用这三个名字）
{
	if (mBoard->mCutScene && mBoard->mCutScene->IsBeforePreloading())  // 说明见档尾（Challenge::DrawRain）
		return;




	if (!mApp->Is3DAccelerated())  // 测试版 4221A0 的行号表在第 3520 行另有一笔（+0024，Is3DAccelerated；第一个条件在第 3514 行），据此推测为两句带 return 的 if
		return;




	int aBoardOffsetX;
	if (mBoard->mX > 0)  // [1051] 原为 if (aBoardOffsetX > 0)（拿还没初始化的变数来判断）
	{
		aBoardOffsetX = (mBoard->mX + 100) / 100 * -100;
	}
	else
	{
		aBoardOffsetX = mBoard->mX / 100 * -100;
	}

	int aTimeOffsetXEst = TodAnimateCurve(0, 100, mBoard->mEffectCounter % 100, 0, -100, CURVE_LINEAR);
	int aTimeOffsetY = TodAnimateCurve(0, 20, mBoard->mEffectCounter % 20, -100, 0, CURVE_LINEAR);  // [1051] 时间原为 aTime（% 100 之后的值）
	// 绘制远景的雨
	for (int aHorCnt = 0; aHorCnt < 9; aHorCnt++)  // [1051] 原为 9…1（+100～+900）；原版是 +0～+800
	{
		for (int aVerCnt = 0; aVerCnt < 7; aVerCnt++)  // [1051] 原为 7…1（+100～+700）；原版是 +0～+600
		{
			int aImageX = aTimeOffsetXEst + 100 * aHorCnt + aBoardOffsetX;
			int aImageY = aTimeOffsetY + 100 * aVerCnt;  // [1051] 原为 aTimeOffsetXEst（误用 X 方向的偏移）
			g->DrawImage(Sexy::IMAGE_RAIN, aImageX, aImageY);
		}
	}

	int aTimeOffsetX2 = TodAnimateCurve(0, 161, mBoard->mEffectCounter % 161, 0, -100, CURVE_LINEAR);  // 说明见档尾（Challenge::DrawRain #2）
	float aTimeOffsetYCls = TodAnimateCurve(0, 33, mBoard->mEffectCounter % 33, -100, 0, CURVE_LINEAR);
	// 绘制近景的雨
	for (int aHorCnt = 0; aHorCnt < 9; aHorCnt++)
	{
		for (int aVerCnt = 0; aVerCnt < 7; aVerCnt++)
		{
			float aRainScaleCls = 1.5f;
			float aImageClsX = (aHorCnt * 100.0f + aTimeOffsetX2) * aRainScaleCls + aBoardOffsetX;
			float aImageClsY = (aVerCnt * 100.0f + aTimeOffsetYCls) * aRainScaleCls;
			TodDrawImageScaledF(g, Sexy::IMAGE_RAIN, aImageClsX, aImageClsY, aRainScaleCls, aRainScaleCls);
		}
	}
}

void Challenge::DrawStormNight(Graphics* g)  //0x426E90
{

	if (mChallengeState == STATECHALLENGE_STORM_FLASH_1 && mChallengeStateCounter < 300)
	{
		if (mChallengeStateCounter > STORM_FLASH_TIME)
		{
			DrawStormFlash(g, mChallengeStateCounter - STORM_FLASH_TIME, 255);
		}
		else
		{
			DrawStormFlash(g, mChallengeStateCounter, 92);
		}
	}
	else
	if (mChallengeState == STATECHALLENGE_STORM_FLASH_2 && mChallengeStateCounter < 300)
	{
		DrawStormFlash(g, mChallengeStateCounter / 2, 255);
	}
	else
	if (mChallengeState == STATECHALLENGE_STORM_FLASH_3 && mChallengeStateCounter < 150)
	{
		DrawStormFlash(g, mChallengeStateCounter, 255);
	}
	else
	{
		g->SetColor(Color(0, 0, 0, 255));  // [1051] 原为 Color::Black。原版 426F0C push 0FFh / push 0 / xor edx,edx / xor ecx,ecx / lea eax,[esp+18h] / call 5643F0：就地建构一个 Color(0, 0, 0, 255)（四个参数的建构式；三个参数的是 5643D0）再交给 SetColor
		g->FillRect(-1000, -1000, BOARD_WIDTH + 2000, BOARD_HEIGHT + 2000);
	}


	mBoard->DrawUIBottom(g);
	mBoard->DrawTopRightUI(g);
}

void Challenge::PlayBossEnter()  //0x426F60
{
	mBoard->AddZombie(ZOMBIE_BOSS, 0);
}

void Challenge::PortalStart()  //0x426FC0
{
	mChallengeStateCounter = 9000;
	GridItem* aPortal;
	aPortal = mBoard->mGridItems.DataArrayAlloc();
	aPortal->mGridItemType = GRIDITEM_PORTAL_SQUARE;
	aPortal->mGridX = 2;
	aPortal->mGridY = 0;
	aPortal->mRenderOrder = mBoard->MakeRenderOrder(RENDER_LAYER_PARTICLE, aPortal->mGridY, 0);
	aPortal->OpenPortal();

	aPortal = mBoard->mGridItems.DataArrayAlloc();
	aPortal->mGridItemType = GRIDITEM_PORTAL_SQUARE;
	aPortal->mGridX = 9;
	aPortal->mGridY = 1;
	aPortal->mRenderOrder = mBoard->MakeRenderOrder(RENDER_LAYER_PARTICLE, aPortal->mGridY, 0);
	aPortal->OpenPortal();

	aPortal = mBoard->mGridItems.DataArrayAlloc();
	aPortal->mGridItemType = GRIDITEM_PORTAL_CIRCLE;
	aPortal->mGridX = 9;
	aPortal->mGridY = 3;
	aPortal->mRenderOrder = mBoard->MakeRenderOrder(RENDER_LAYER_PARTICLE, aPortal->mGridY, 0);
	aPortal->OpenPortal();

	aPortal = mBoard->mGridItems.DataArrayAlloc();
	aPortal->mGridItemType = GRIDITEM_PORTAL_CIRCLE;
	aPortal->mGridX = 2;
	aPortal->mGridY = 4;
	aPortal->mRenderOrder = mBoard->MakeRenderOrder(RENDER_LAYER_PARTICLE, aPortal->mGridY, 0);
	aPortal->OpenPortal();

	mBoard->mZombieCountDown = 200;
	mBoard->mZombieCountDownStart = mBoard->mZombieCountDown;
	mConveyorBeltCounter = 200;
}

void Challenge::UpdatePortal(GridItem* thePortal)  //0x4270A0
{
	// [1051] 原为开头先 GetOtherPortal、找不到就 return。原版开头直接走访僵尸，三个回圈各自在距离判断成立之后才 call GetOtherPortal
	//        （427135、42723F、427338），找不到时 je 回到回圈（42713E、427246、42733F）
	for (Zombie* aZombie = NULL; mBoard->IterateZombies(aZombie); )
	{
		if (aZombie->mRow == thePortal->mGridY && aZombie->mLastPortalX != thePortal->mGridX)
		{
			Rect aZombieRect = aZombie->GetZombieRect();
			int aZombieX = aZombieRect.mX + aZombieRect.mWidth / 2;
			int aPortalX = thePortal->mGridX * 80 + 25;
			if (abs(aZombieX - aPortalX) <= 45)
			{
				GridItem* anOtherPortal = GetOtherPortal(thePortal);
				if (anOtherPortal == NULL)
					continue;

				int aDiffX = aZombieX - aZombie->mX;
				if (aZombie->IsWalkingBackwards()) aDiffX -= 60;
				aZombie->mX = anOtherPortal->mGridX * 80 - aDiffX;
				aZombie->mPosX = aZombie->mX;

				aZombie->SetRow(anOtherPortal->mGridY);
				aZombie->mY = aZombie->GetPosYBasedOnRow(anOtherPortal->mGridY);
				aZombie->mPosY = aZombie->mY;

				aZombie->mLastPortalX = anOtherPortal->mGridX;
			}
		}
	}

	for (Projectile* aProjectile = NULL; mBoard->IterateProjectiles(aProjectile); )
	{
		if (aProjectile->mMotionType == MOTION_STRAIGHT && aProjectile->mRow == thePortal->mGridY && aProjectile->mLastPortalX != thePortal->mGridX)
		{
			Rect aProjectileRect = aProjectile->GetProjectileRect();
			int aProjectileX = aProjectileRect.mX + aProjectileRect.mWidth / 2;
			int aPortalX = thePortal->mGridX * 80 + 45;  // [1051] 原为 + 55
			if (abs(aProjectileX - aPortalX) <= 40)
			{
				GridItem* anOtherPortal = GetOtherPortal(thePortal);
				if (anOtherPortal == NULL)
					continue;

				int aDeltaY = (anOtherPortal->mGridY - thePortal->mGridY) * 100;
				aProjectile->mX += anOtherPortal->mGridX * 80 - aProjectileX + 60;
				aProjectile->mPosX = aProjectile->mX;

				aProjectile->mRow = anOtherPortal->mGridY;
				aProjectile->mY += aDeltaY;
				aProjectile->mPosY = aProjectile->mY;
				aProjectile->mShadowY += aDeltaY;

				aProjectile->mLastPortalX = anOtherPortal->mGridX;
				aProjectile->mRenderOrder = Board::MakeRenderOrder(RENDER_LAYER_PROJECTILE, aProjectile->mRow, 0);
			}
		}
	}

	for (LawnMower* aLawnMower = NULL; mBoard->IterateLawnMowers(aLawnMower); )
	{
		if (aLawnMower->mMowerState == MOWER_TRIGGERED && aLawnMower->mRow == thePortal->mGridY && aLawnMower->mLastPortalX != thePortal->mGridX)
		{
			int aMowerX = aLawnMower->mPosX + 45;
			int aPortalX = thePortal->mGridX * 80 + 25;
			if (abs(aMowerX - aPortalX) <= 20)
			{
				GridItem* anOtherPortal = GetOtherPortal(thePortal);
				if (anOtherPortal == NULL)
					continue;

				// [1051] 原为直接写在 mPosY 的赋值里。原版 427341～42734B 先算 (mGridY 之差) * 100 存起来，之后才算 mPosX
				int aDeltaY = (anOtherPortal->mGridY - thePortal->mGridY) * 100;
				aLawnMower->mPosX = anOtherPortal->mGridX * 80 + 25;
				aLawnMower->mRow = anOtherPortal->mGridY;
				aLawnMower->mPosY = aDeltaY;
				aLawnMower->mLastPortalX = anOtherPortal->mGridX;
				aLawnMower->mRenderOrder = Board::MakeRenderOrder(RENDER_LAYER_LAWN_MOWER, aLawnMower->mRow, 0);
				aLawnMower->Update();
			}
		}
	}
}

//0x4273C0
GridItem* Challenge::GetOtherPortal(GridItem* thePortal)
{
	for (GridItem* aGridItem = NULL; mBoard->IterateGridItems(aGridItem); )
	{
		if (thePortal == aGridItem)  // [1051] 原为 aGridItem != thePortal && aGridItem->mGridItemType == thePortal->mGridItemType；原版两个比较都是 thePortal 在左 （4273E4 cmp edi,eax；4273E8 mov ecx,[edi+8] / cmp ecx,[eax+8]）
		{
			continue;
		}
		if (thePortal->mGridItemType == aGridItem->mGridItemType)
		{
			return aGridItem;
		}
	}

	return NULL;
}

GridItem* Challenge::GetPortalAt(int theGridX, int theGridY)  //0x427410
{
	for (GridItem* aGridItem = NULL; mBoard->IterateGridItems(aGridItem); )
	{
		if (aGridItem->mGridX != theGridX || aGridItem->mGridY != theGridY)
		{
			continue;
		}

		if (aGridItem->mGridItemState == GridItemState::GRIDITEM_STATE_PORTAL_CLOSED)  // 原为 aGridItem->IsOpenPortal()；测试版的 GridItem 类别没有这个成员，测试版这里（4224E0）直接写出条件。以下五处相同
		{
			continue;
		}

		if (aGridItem->mGridItemType == GridItemType::GRIDITEM_PORTAL_CIRCLE ||
			aGridItem->mGridItemType == GridItemType::GRIDITEM_PORTAL_SQUARE)
		{
			return aGridItem;
		}
	}

	return NULL;
}

void Challenge::MoveAPortal()  //0x427470
{
	TodWeightedArray aPickArray[MAX_PORTALS];
	int aNumpicks = 0;


	for (GridItem* aGridItem = NULL; mBoard->IterateGridItems(aGridItem); )
	{
		if (aGridItem->mGridItemState == GridItemState::GRIDITEM_STATE_PORTAL_CLOSED)
		{
			continue;
		}

		if (aGridItem->mGridItemType == GridItemType::GRIDITEM_PORTAL_CIRCLE ||
			aGridItem->mGridItemType == GridItemType::GRIDITEM_PORTAL_SQUARE)
		{
			TOD_ASSERT(aNumpicks < MAX_PORTALS);
			aPickArray[aNumpicks].mWeight = 1;
			aPickArray[aNumpicks].mItem = (int)aGridItem;
			aNumpicks++;
		}
	}

	TOD_ASSERT(aNumpicks);

	GridItem* aPortal = (GridItem*)TodPickFromWeightedArray(aPickArray, aNumpicks);
	GridItem* aOtherPortal = GetOtherPortal(aPortal);

	TOD_ASSERT(aOtherPortal);




	TodWeightedGridArray aGridArray[MAX_PICK_GRID_SIZE];
	int aGridArrayCount = 0;
	for (int aGridX = 0; aGridX < 10; aGridX++)
	{

		for (int aGridY = 0; aGridY < 5; aGridY++)
		{
			if (GetPortalAt(aGridX, aGridY) != NULL)
			{
				continue;
			}

			if (aOtherPortal->mGridY == aGridY ||  // [1051] 原版：不和配对的同行、不和被搬走的同行；不限制栏（0x427511）
				aPortal->mGridY == aGridY)
			{
				continue;
			}

			TOD_ASSERT(aGridArrayCount < MAX_PICK_GRID_SIZE);
			aGridArray[aGridArrayCount].mX = aGridX;
			aGridArray[aGridArrayCount].mY = aGridY;
			aGridArray[aGridArrayCount].mWeight = 1;
			aGridArrayCount++;
		}
	}

	TodWeightedGridArray* aGrid = TodPickFromWeightedGridArray(aGridArray, aGridArrayCount);

	GridItem* aNewPortal = mBoard->mGridItems.DataArrayAlloc();
	aNewPortal->mGridItemType = aPortal->mGridItemType;
	aNewPortal->mGridX = aGrid->mX;
	aNewPortal->mGridY = aGrid->mY;
	aNewPortal->mRenderOrder = Board::MakeRenderOrder(RENDER_LAYER_PARTICLE, aNewPortal->mGridY, 0);
	aNewPortal->OpenPortal();

	aPortal->ClosePortal();
}

void Challenge::UpdatePortalCombat()  //0x4275E0
{
	for (GridItem* aGridItem = NULL; mBoard->IterateGridItems(aGridItem); )
	{
		if (aGridItem->mGridItemState == GridItemState::GRIDITEM_STATE_PORTAL_CLOSED)
		{
			continue;
		}

		if (aGridItem->mGridItemType == GridItemType::GRIDITEM_PORTAL_CIRCLE ||
			aGridItem->mGridItemType == GridItemType::GRIDITEM_PORTAL_SQUARE)
		{
			UpdatePortal(aGridItem);
		}
	}

	if (mBoard->HasLevelAwardDropped())
	{
		mBoard->ClearAdvice(ADVICE_PORTAL_RELOCATING);
		return;
	}

	mChallengeStateCounter--;

	if (mChallengeStateCounter == 500)
	{
		mBoard->DisplayAdviceAgain("[ADVICE_PORTAL_RELOCATING]", MESSAGE_STYLE_HINT_FAST, ADVICE_PORTAL_RELOCATING);
	}
	// [1051] 原为 else if。原版 42776E 字符串解构之后落到 427785 cmp [ebx+58h],edi / jg：两个独立的 if
	if (mChallengeStateCounter <= 0)
	{
		mBoard->ClearAdvice(ADVICE_PORTAL_RELOCATING);
		mChallengeStateCounter = 6000;

		MoveAPortal();
	}
}

float Challenge::PortalCombatRowSpawnWeight(int theGridY)  //0x427800
{
	int aDistance = GetPortalDistanceToMower(theGridY);
	if (aDistance < 5)
	{
		return 0.01f;
	}



	for (GridItem* aGridItem = 0; mBoard->IterateGridItems(aGridItem); )
	{
		if (aGridItem->mGridItemState == GridItemState::GRIDITEM_STATE_PORTAL_CLOSED)
		{
			continue;
		}

		if (aGridItem->mGridItemType != GridItemType::GRIDITEM_PORTAL_CIRCLE &&
			aGridItem->mGridItemType != GridItemType::GRIDITEM_PORTAL_SQUARE)
		{
			continue;
		}

		if (aGridItem->mGridY == theGridY)
		{







			return 1.0f;
		}
	}

	return 0.2f;

}

GridItem* Challenge::GetPortalToLeft(int theGridX, int theGridY)  //0x427870
{
	GridItem* aGridItemRecord = NULL;

	for (GridItem* aGridItem = 0; mBoard->IterateGridItems(aGridItem); )
	{
		if (aGridItem->mGridItemState == GridItemState::GRIDITEM_STATE_PORTAL_CLOSED)
		{
			continue;
		}

		if (aGridItem->mGridItemType != GridItemType::GRIDITEM_PORTAL_CIRCLE &&
			aGridItem->mGridItemType != GridItemType::GRIDITEM_PORTAL_SQUARE)
		{
			continue;
		}

		if (aGridItem->mGridX >= theGridX || aGridItem->mGridY != theGridY)
		{
			continue;
		}

		if (aGridItemRecord == NULL || aGridItemRecord->mGridX <= aGridItem->mGridX)  // [1051] 原为 <
		{



			aGridItemRecord = aGridItem;
		}
	}
	return aGridItemRecord;
}

int Challenge::GetPortalDistanceToMower(int theGridY)  //0x4278E0
{
	int aGridY = theGridY;
	int aGridX = 10;
	int aDistance = 0;


	while (aDistance < 40)
	{
		GridItem* aPortal = GetPortalToLeft(aGridX, aGridY);

		if (aPortal == NULL)
		{
			aDistance += aGridX;
			break;
		}

		GridItem* aOtherPortal = GetOtherPortal(aPortal);
		TOD_ASSERT(aOtherPortal);

		aDistance += aGridX - aPortal->mGridX;
		aGridX = aOtherPortal->mGridX;
		aGridY = aOtherPortal->mGridY;
	}

	return aDistance;
}

GridItem* Challenge::GetPortalToRight(int theGridX, int theGridY)  //0x427970
{
	GridItem* aGridItemRecord = NULL;

	for (GridItem* aGridItem = NULL; mBoard->IterateGridItems(aGridItem); )
	{
		if (aGridItem->mGridItemState == GridItemState::GRIDITEM_STATE_PORTAL_CLOSED)
		{
			continue;
		}

		if (aGridItem->mGridItemType != GridItemType::GRIDITEM_PORTAL_CIRCLE &&
			aGridItem->mGridItemType != GridItemType::GRIDITEM_PORTAL_SQUARE)
		{
			continue;
		}

		if (aGridItem->mGridX <= theGridX || aGridItem->mGridY != theGridY)
		{
			continue;
		}

		if (!aGridItemRecord || aGridItemRecord->mGridX >= aGridItem->mGridX)  // [1051] 原为 >
		{



			aGridItemRecord = aGridItem;
		}
	}
	return aGridItemRecord;
}

bool Challenge::CanTargetZombieWithPortals(Plant* thePlant, Zombie* theZombie)  //0x4279E0
{
	int aGridX = thePlant->mPlantCol;
	int aGridY = thePlant->mRow;


	for (int i = 0; i < 3; i++)
	{
		GridItem* aPortal = GetPortalToRight(aGridX, aGridY);

		if (aGridY == theZombie->mRow)
		{
			int aRangeLeft = aGridX * 80;
			// [1051] 原为 int aRangeRight = aPortal ? aPortal->mGridX * 80 : 800;。原版先放 800、有传送门才改写：427A0A test eax,eax / 427A0C mov edx,320h / je 427A1C /
			int aRangeRight = 800;  //        427A13 mov edx,[eax+10h] / lea / shl（?: 的写法 800 那一支在后面、要多一条 jmp）。结果相同。
			if (aPortal)
			{
				aRangeRight = aPortal->mGridX * 80;
			}

			if (theZombie->mX > aRangeLeft&& theZombie->mX < aRangeRight)
			{
				return true;
			}
		}

		if (!aPortal)
		{
			break;
		}

		GridItem* aOtherPortal = GetOtherPortal(aPortal);
		if (!aOtherPortal)
		{
			break;
		}


		aGridX = aOtherPortal->mGridX;
		aGridY = aOtherPortal->mGridY;
	}

	return false;
}

void Challenge::BeghouledPacketClicked(SeedPacket* theSeedPacket)  //0x427A60  // 名字照测试版 PDB：aPacketCost→aCost
{
	int aCost = mBoard->GetCurrentPlantCost(theSeedPacket->mPacketType, SEED_NONE);   
	if (!mBoard->CanTakeSunMoney(aCost))
		return;




	if (theSeedPacket->mPacketType == SEED_REPEATER && !mBoard->mChallenge->mBeghouledPurcasedUpgrade[(int)BeghouledUpgrade::BEGHOULED_UPGRADE_REPEATER])
	{
		mBoard->mChallenge->mBeghouledPurcasedUpgrade[(int)BeghouledUpgrade::BEGHOULED_UPGRADE_REPEATER] = true;

		for (Plant* aPlant = NULL; mBoard->IteratePlants(aPlant); )
		{
			if (aPlant->mSeedType == SEED_PEASHOOTER)
			{
				aPlant->Die();
				mBoard->AddPlant(aPlant->mPlantCol, aPlant->mRow, SEED_REPEATER, SEED_NONE);
			}
		}

		theSeedPacket->Deactivate();  // 原为 SetActivate(false)（下面两处同）。测试版 429AB0 第 4132／4147／4162 行都是直接 call SeedPacket::Deactivate
	}

	else if (theSeedPacket->mPacketType == SEED_FUMESHROOM && !mBoard->mChallenge->mBeghouledPurcasedUpgrade[(int)BeghouledUpgrade::BEGHOULED_UPGRADE_FUMESHROOM])
	{
		mBoard->mChallenge->mBeghouledPurcasedUpgrade[(int)BeghouledUpgrade::BEGHOULED_UPGRADE_FUMESHROOM] = true;

		for (Plant* aPlant = NULL; mBoard->IteratePlants(aPlant); )
		{
			if (aPlant->mSeedType == SEED_PUFFSHROOM)
			{
				aPlant->Die();
				mBoard->AddPlant(aPlant->mPlantCol, aPlant->mRow, SEED_FUMESHROOM, SEED_NONE);
			}
		}
		theSeedPacket->Deactivate();
	}

	else if (theSeedPacket->mPacketType == SEED_TALLNUT && !mBoard->mChallenge->mBeghouledPurcasedUpgrade[(int)BeghouledUpgrade::BEGHOULED_UPGRADE_TALLNUT])
	{
		mBoard->mChallenge->mBeghouledPurcasedUpgrade[(int)BeghouledUpgrade::BEGHOULED_UPGRADE_TALLNUT] = true;

		for (Plant* aPlant = NULL; mBoard->IteratePlants(aPlant); )
		{
			if (aPlant->mSeedType == SEED_WALLNUT)
			{
				aPlant->Die();
				mBoard->AddPlant(aPlant->mPlantCol, aPlant->mRow, SEED_TALLNUT, SEED_NONE);
			}
		}
		theSeedPacket->Deactivate();
	}
	else if (theSeedPacket->mPacketType == SEED_BEGHOULED_BUTTON_SHUFFLE)
	{

		if (mChallengeState == STATECHALLENGE_BEGHOULED_FALLING || mChallengeState == STATECHALLENGE_BEGHOULED_MOVING)
			return;




		BeghouledShuffle();
	}
	else if (theSeedPacket->mPacketType == SEED_BEGHOULED_BUTTON_CRATER)
	{
		if (!BeghouledCanClearCrater())
		{
			return;
		}

		if (mChallengeState == STATECHALLENGE_BEGHOULED_FALLING || mChallengeState == STATECHALLENGE_BEGHOULED_MOVING)
		{
			return;
		}

		BeghouledClearCrater(1);
		BeghouledStartFalling(STATECHALLENGE_BEGHOULED_FALLING);
	}












	mBoard->TakeSunMoney(aCost);
}

void Challenge::BeghouledShuffle()  //0x427C70
{
	mBoard->ClearAdvice(ADVICE_NONE);
	for (Plant* aPlant = NULL; mBoard->IteratePlants(aPlant); )
	{
		aPlant->Die();
	}
	BeghouledStartFalling(STATECHALLENGE_BEGHOULED_FALLING);
}

bool Challenge::BeghouledCanClearCrater()  //0x427D00
{
	for (int aCol = 0; aCol < 9; aCol++)  // [1051] 原版扫 9 栏（原为 8）。上游的外层是行、内层是栏；原版外层是栏（427D15 add edx,1 / add ecx,6 / cmp edx,9）、内层是行（427D0D add eax,1 / cmp eax,5）
	{
		for (int aRow = 0; aRow < 5; aRow++)
		{
			if (mBeghouledEated[aCol][aRow])
			{
				return true;
			}
		}
	}

	return false;
}

Zombie* Challenge::ZombiquariumSpawnSnorkle()  //0x427D30
{
	Zombie* aZombie = mBoard->AddZombieInRow(ZOMBIE_SNORKEL, 0, 0);
	aZombie->mPosX = RandRangeFloat(50, 650);
	aZombie->mPosY = RandRangeFloat(100, 400);
	return aZombie;
}

void Challenge::ZombiquariumPacketClicked(SeedPacket* theSeedPacket)  //0x427DD0
{
	int aCost = mBoard->GetCurrentPlantCost(theSeedPacket->mPacketType, SEED_NONE);
	if (!mBoard->CanTakeSunMoney(aCost))
	{
		return;
	}

	if (theSeedPacket->mPacketType == SEED_ZOMBIQUARIUM_SNORKLE)
	{
		int aZombiesOnScreen = mBoard->CountZombiesOnScreen();
		if (aZombiesOnScreen > 100)
			return;




		if (mBoard->mTutorialState == TUTORIAL_ZOMBIQUARIUM_BUY_SNORKEL)
		{
			mBoard->ClearAdvice(ADVICE_ZOMBIQUARIUM_BUY_SNORKEL);
			mBoard->TutorialArrowRemove();
			mBoard->mTutorialState = TUTORIAL_ZOMBIQUARIUM_BOUGHT_SNORKEL;
		}

		Zombie* aZombie = ZombiquariumSpawnSnorkle();
		mApp->PlayFoley(FOLEY_ZOMBIESPLASH);
		mApp->AddTodParticle(aZombie->mPosX + 60.0f, aZombie->mPosY + 20.0f, RENDER_LAYER_TOP, PARTICLE_PLANTING_POOL);
	}
	else if (theSeedPacket->mPacketType == SEED_ZOMBIQUARIUM_TROPHY)
	{
		SpawnLevelAward(2, 0);
		mBoard->ClearAdvice(ADVICE_NONE);
	}

	mBoard->TakeSunMoney(aCost);
}

void Challenge::ZombiquariumDropBrain(int x, int y)  //0x427F60
{
	mBoard->ClearAdvice(ADVICE_ZOMBIQUARIUM_CLICK_TO_FEED);

	GridItem* aBrain = mBoard->mGridItems.DataArrayAlloc();
	aBrain->mGridItemType = GRIDITEM_BRAIN;
	aBrain->mRenderOrder = 400000;
	aBrain->mGridX = 0;
	aBrain->mGridY = 0;
	aBrain->mGridItemCounter = 0;
	aBrain->mPosX = x - 15.0f;
	aBrain->mPosY = y - 15.0f;
	mApp->PlaySample(Sexy::SOUND_TAP);
}

void Challenge::ZombiquariumMouseDown(int x, int y)  //0x428010
{
	if (x < 80 || x > 720 || y < 90 || y > 430)
		return;



	
	int aBrainsCount = 0;
	for (GridItem* aGridItem = NULL; mBoard->IterateGridItems(aGridItem); )
	{
		if (aGridItem->mGridItemType == GRIDITEM_BRAIN)
		{
			aBrainsCount++;
		}
	}

	if (aBrainsCount >= 3)
	{
		return;
	}

	if (!mBoard->TakeSunMoney(5))
	{
		return;
	}

	ZombiquariumDropBrain(x, y);
}

void Challenge::ZombiquariumUpdate()  //0x4280A0
{

	int aZombiesCount = mApp->mBoard->mZombies.mSize;  // 说明见档尾（Challenge::ZombiquariumUpdate）

	if (aZombiesCount == 0 && !mBoard->HasLevelAwardDropped())
	{
		mBoard->ZombiesWon(NULL);
		return;
	}

	if (!mBoard->mAdvice->IsBeingDisplayed() && !mBoard->mHelpDisplayed[ADVICE_ZOMBIQUARIUM_COLLECT_SUN])
	{
		SexyString aMsg = TodReplaceNumberString(_S("[ADVICE_ZOMBIQUARIUM_COLLECT_SUN]"), _S("{SCORE}"), ZOMBIQUARIUM_WINNING_SCORE);
		mBoard->DisplayAdvice(aMsg, MESSAGE_STYLE_HINT_TALL_FAST, ADVICE_ZOMBIQUARIUM_COLLECT_SUN);
	}

	int aScore = ClampInt(mBoard->mSunMoney, 0, ZOMBIQUARIUM_WINNING_SCORE);

	mBoard->mProgressMeterWidth = TodAnimateCurve(0, ZOMBIQUARIUM_WINNING_SCORE, aScore, 0, PROGRESS_METER_COUNTER, CURVE_LINEAR);

	if (aScore >= ZOMBIQUARIUM_WINNING_SCORE - 100)
	{
		mBoard->DisplayAdvice("[ADVICE_ALMOST_THERE]", MESSAGE_STYLE_HINT_TALL_FAST, ADVICE_ALMOST_THERE);
	}

	if (aScore >= 110 && mBoard->mTutorialState == TUTORIAL_OFF)
	{
		mBoard->mTutorialState = TUTORIAL_ZOMBIQUARIUM_BUY_SNORKEL;
		float aPosX = mBoard->mSeedBank->mX + mBoard->mSeedBank->mSeedPackets[0].mX;
		float aPosY = mBoard->mSeedBank->mY + mBoard->mSeedBank->mSeedPackets[0].mY;
		mBoard->TutorialArrowShow(aPosX, aPosY);
		mBoard->DisplayAdvice("[ADVICE_ZOMBIQUARIUM_BUY_SNORKEL]", MESSAGE_STYLE_HINT_TALL_FAST, ADVICE_ZOMBIQUARIUM_BUY_SNORKEL);
	}
	else if (aScore < 100 && mBoard->mTutorialState == TUTORIAL_ZOMBIQUARIUM_BUY_SNORKEL)
	{
		mBoard->TutorialArrowRemove();
		mBoard->ClearAdvice(ADVICE_ZOMBIQUARIUM_BUY_SNORKEL);
		mBoard->mTutorialState = TUTORIAL_OFF;
	}

	if (aScore >= ZOMBIQUARIUM_WINNING_SCORE && mBoard->mTutorialState == TUTORIAL_ZOMBIQUARIUM_BOUGHT_SNORKEL)
	{
		mBoard->mTutorialState = TUTORIAL_ZOMBIQUARIUM_CLICK_TROPHY;
		float aPosX = mBoard->mSeedBank->mX + mBoard->mSeedBank->mSeedPackets[1].mX;
		float aPosY = mBoard->mSeedBank->mY + mBoard->mSeedBank->mSeedPackets[1].mY;
		mBoard->TutorialArrowShow(aPosX, aPosY);
		mBoard->DisplayAdvice("[ADVICE_ZOMBIQUARIUM_CLICK_TROPHY]", MESSAGE_STYLE_HINT_TALL_FAST, ADVICE_ZOMBIQUARIUM_CLICK_TROPHY);
	}
	else if (aScore < ZOMBIQUARIUM_WINNING_SCORE && mBoard->mTutorialState == TUTORIAL_ZOMBIQUARIUM_CLICK_TROPHY)  // [1051] 原为 <=
	{
		mBoard->TutorialArrowRemove();
		mBoard->ClearAdvice(ADVICE_ZOMBIQUARIUM_CLICK_TROPHY);
		mBoard->mTutorialState = TUTORIAL_ZOMBIQUARIUM_BOUGHT_SNORKEL;
	}

	for (GridItem* aGridItem = NULL; mBoard->IterateGridItems(aGridItem); )  // [1051] 推测 aGridItem 只在循环这一段的范围里：宣告在函数这一层时，这里编出来 CLICK_TROPHY 的临时字符串自己占一格、析构后还留三个重设（原版它和 aMsg、BUY_SNORKEL 共用一格，42846C 没有重设）
	{
		if (aGridItem->mGridItemType != GRIDITEM_BRAIN)
		{
			continue;
		}

		aGridItem->mGridItemCounter++;
		aGridItem->mPosY += 0.15f;

		if (aGridItem->mPosY >= 500.0f)
		{
			aGridItem->GridItemDie();
		}
	}
}

void Challenge::ShovelAddWallnuts()  //0x428510
{
	for (int aCol = 0; aCol < GRIDSIZEX; aCol++)
	{
		for (int aRow = 0; aRow < MAX_GRIDSIZEY - 1; aRow++)
		{
			mBoard->AddPlant(aCol, aRow, SEED_WALLNUT, SEED_NONE);
		}
	}
}

void Challenge::ScaryPotterPlacePot(ScaryPotType theScaryPotType, ZombieType theZombieType, SeedType theSeedType, int theCount, TodWeightedGridArray* theGridArray, int theGridArrayCount)  //0x428540
{
	TOD_ASSERT(!(theScaryPotType == SCARYPOT_SEED && theSeedType == SEED_NONE));  // 说明见档尾（Challenge::ScaryPotterPlacePot）
	TOD_ASSERT(!(theScaryPotType == SCARYPOT_ZOMBIE && theZombieType == ZOMBIE_INVALID));

	for (int i = 0; i < theCount; i++)
	{
		TodWeightedGridArray* aGrid = TodPickFromWeightedGridArray(theGridArray, theGridArrayCount);
		aGrid->mWeight = 0;



		GridItem* aScaryPot = mBoard->mGridItems.DataArrayAlloc();
		aScaryPot->mGridItemType = GRIDITEM_SCARY_POT;
		aScaryPot->mGridItemState = GRIDITEM_STATE_SCARY_POT_QUESTION;
		aScaryPot->mGridX = aGrid->mX;
		aScaryPot->mGridY = aGrid->mY;
		aScaryPot->mRenderOrder = mBoard->MakeRenderOrder(RENDER_LAYER_PLANT, aScaryPot->mGridY, 0);

		aScaryPot->mSeedType = theSeedType; aScaryPot->mZombieType = theZombieType; aScaryPot->mScaryPotType = theScaryPotType;


		if (theScaryPotType == SCARYPOT_SUN)
		{
			aScaryPot->mSunCount = RandRangeInt(1, 3);
		}
	}
}












//0x428620
void Challenge::ScaryPotterChangePotType(GridItemState thePotType, int theCount)
{
	TodWeightedArray aPotArray[MAX_SCARY_POTS];
	int aPotArrayCount = 0;  // 变量名照测试版 422940 的断言原文（原为 aPotCount）

	for (GridItem* aGridItem = NULL; mBoard->IterateGridItems(aGridItem); )
	{
		// [1051] 原版的条件：还是问号罐、而且里面是植物（0x428654）
		if (aGridItem->mGridItemState == GRIDITEM_STATE_SCARY_POT_QUESTION && aGridItem->mScaryPotType == SCARYPOT_SEED)
		{
			aPotArray[aPotArrayCount].mItem = (int)aGridItem;
			aPotArray[aPotArrayCount].mWeight = 1;
			aPotArrayCount++;
		}
	}
	TOD_ASSERT(aPotArrayCount <= MAX_SCARY_POTS);  // 上游没有这个断言；测试版 ScaryPotterChangePotType 422940 第 4461 行有（测试版的变量名是 aPotArrayCount）
	if (theCount > aPotArrayCount)
	{
		theCount = aPotArrayCount;
	}

	for (int i = 0; i < theCount; i++)
	{
		TodWeightedArray* aScaryPotArray = TodPickArrayItemFromWeightedArray(aPotArray, aPotArrayCount);
		aScaryPotArray->mWeight = 0;
		((GridItem*)(aScaryPotArray->mItem))->mGridItemState = thePotType;
	}
}





void Challenge::ScaryPotterDontPlaceInCol(int theCol, TodWeightedGridArray* theGridArray, int theGridArrayCount)
{
	for (int i = 0; i < theGridArrayCount; i++)
	{
		if (theGridArray[i].mX == theCol)
		{
			theGridArray[i].mWeight = 0;
		}
	}
}

void Challenge::ScaryPotterFillColumnWithPlant(int theCol, SeedType theSeedType, TodWeightedGridArray* theGridArray, int theGridArrayCount)  // 上游在 ScaryPotterDontPlaceInCol 与 ScaryPotterPlacePot 之间。位置的依据：测试版行号表在 ScaryPotterDontPlaceInCol 之后空 18 行（本档函数之间一般只空 2 行），放得下这 13 行；类别里它也宣告在 ScaryPotterDontPlaceInCol 之后，函数里第一句就呼叫 ScaryPotterDontPlaceInCol
{
	ScaryPotterDontPlaceInCol(theCol, theGridArray, theGridArrayCount);

	for (int i = 0; i < MAX_GRIDSIZEY - 1; i++)
	{
		Plant* aPlant = mBoard->NewPlant(theCol, i, theSeedType, SeedType::SEED_NONE);
		if (theSeedType == SeedType::SEED_POTATOMINE)
		{
			aPlant->mStateCountdown = 10;
		}
	}
}


//0x4286F0
void Challenge::ScaryPotterPopulate()
{

	int aGridArrayCount = 0;
	TodWeightedGridArray aGridArray[MAX_SCARY_POTS];
	for (int aGridX = 0; aGridX < GRIDSIZEX; aGridX++)
	{
		for (int aGridY = 0; aGridY < MAX_GRIDSIZEY - 1; aGridY++)
		{
			aGridArray[aGridArrayCount].mX = aGridX;
			aGridArray[aGridArrayCount].mY = aGridY;
			aGridArray[aGridArrayCount].mWeight = 1;
			aGridArrayCount++;
			TOD_ASSERT(aGridArrayCount <= MAX_SCARY_POTS);
		}
	}

	if (mApp->IsAdventureMode() && mBoard->mLevel == 35)
	{
		if (mSurvivalStage == 0)  // [1051] 原为 switch；原版的 Challenge::ScaryPotterPopulate（4286F0）里没有跳转表，是照源码顺序逐个比较的 if 链
		{
			ScaryPotterDontPlaceInCol(0, aGridArray, aGridArrayCount);
			ScaryPotterDontPlaceInCol(1, aGridArray, aGridArrayCount);
			ScaryPotterDontPlaceInCol(2, aGridArray, aGridArrayCount);
			ScaryPotterDontPlaceInCol(3, aGridArray, aGridArrayCount);
			ScaryPotterDontPlaceInCol(4, aGridArray, aGridArrayCount);
			ScaryPotterDontPlaceInCol(5, aGridArray, aGridArrayCount);
			ScaryPotterPlacePot(SCARYPOT_SEED, ZOMBIE_INVALID, SEED_PEASHOOTER, 5, aGridArray, aGridArrayCount);
			ScaryPotterPlacePot(SCARYPOT_SEED, ZOMBIE_INVALID, SEED_SQUASH, 5, aGridArray, aGridArrayCount);
			ScaryPotterPlacePot(SCARYPOT_ZOMBIE, ZOMBIE_NORMAL, SEED_NONE, 4, aGridArray, aGridArrayCount);
			ScaryPotterPlacePot(SCARYPOT_ZOMBIE, ZOMBIE_PAIL, SEED_NONE, 1, aGridArray, aGridArrayCount);
		}
		else if (mSurvivalStage == 1)
		{
			ScaryPotterDontPlaceInCol(0, aGridArray, aGridArrayCount);
			ScaryPotterDontPlaceInCol(1, aGridArray, aGridArrayCount);
			ScaryPotterDontPlaceInCol(2, aGridArray, aGridArrayCount);
			ScaryPotterDontPlaceInCol(3, aGridArray, aGridArrayCount);
			ScaryPotterDontPlaceInCol(4, aGridArray, aGridArrayCount);
			ScaryPotterPlacePot(SCARYPOT_SEED, ZOMBIE_INVALID, SEED_PEASHOOTER, 4, aGridArray, aGridArrayCount);
			ScaryPotterPlacePot(SCARYPOT_SEED, ZOMBIE_INVALID, SEED_SNOWPEA, 5, aGridArray, aGridArrayCount);
			ScaryPotterPlacePot(SCARYPOT_SEED, ZOMBIE_INVALID, SEED_SQUASH, 4, aGridArray, aGridArrayCount);
			ScaryPotterPlacePot(SCARYPOT_ZOMBIE, ZOMBIE_NORMAL, SEED_NONE, 5, aGridArray, aGridArrayCount);
			ScaryPotterPlacePot(SCARYPOT_ZOMBIE, ZOMBIE_PAIL, SEED_NONE, 1, aGridArray, aGridArrayCount);
			ScaryPotterPlacePot(SCARYPOT_ZOMBIE, ZOMBIE_FOOTBALL, SEED_NONE, 1, aGridArray, aGridArrayCount);
			ScaryPotterChangePotType(GRIDITEM_STATE_SCARY_POT_LEAF, 2);
		}
		else if (mSurvivalStage == 2)
		{
			ScaryPotterDontPlaceInCol(0, aGridArray, aGridArrayCount);
			ScaryPotterDontPlaceInCol(1, aGridArray, aGridArrayCount);
			ScaryPotterDontPlaceInCol(2, aGridArray, aGridArrayCount);
			ScaryPotterDontPlaceInCol(3, aGridArray, aGridArrayCount);
			ScaryPotterPlacePot(SCARYPOT_SEED, ZOMBIE_INVALID, SEED_PEASHOOTER, 5, aGridArray, aGridArrayCount);
			ScaryPotterPlacePot(SCARYPOT_SEED, ZOMBIE_INVALID, SEED_SNOWPEA, 5, aGridArray, aGridArrayCount);
			ScaryPotterPlacePot(SCARYPOT_SEED, ZOMBIE_INVALID, SEED_HYPNOSHROOM, 5, aGridArray, aGridArrayCount);
			ScaryPotterPlacePot(SCARYPOT_ZOMBIE, ZOMBIE_NORMAL, SEED_NONE, 6, aGridArray, aGridArrayCount);
			ScaryPotterPlacePot(SCARYPOT_ZOMBIE, ZOMBIE_PAIL, SEED_NONE, 2, aGridArray, aGridArrayCount);
			ScaryPotterPlacePot(SCARYPOT_ZOMBIE, ZOMBIE_DANCER, SEED_NONE, 1, aGridArray, aGridArrayCount);
			ScaryPotterPlacePot(SCARYPOT_ZOMBIE, ZOMBIE_JACK_IN_THE_BOX, SEED_NONE, 1, aGridArray, aGridArrayCount);
			ScaryPotterChangePotType(GRIDITEM_STATE_SCARY_POT_LEAF, 3);
		}
	} else {  // 照测试版 425400 的行号表：外层的 } 与 else 同在一行（else 的跳转在第 4568 行，下一行就是 if）
		if (mApp->mGameMode == GAMEMODE_SCARY_POTTER_1)  // [1051] 原为 switch；原版的 Challenge::ScaryPotterPopulate（4286F0）里没有跳转表，是照源码顺序逐个比较的 if 链
		{

			ScaryPotterDontPlaceInCol(0, aGridArray, aGridArrayCount);
			ScaryPotterDontPlaceInCol(1, aGridArray, aGridArrayCount);
			ScaryPotterDontPlaceInCol(2, aGridArray, aGridArrayCount);
			ScaryPotterDontPlaceInCol(3, aGridArray, aGridArrayCount);
			ScaryPotterPlacePot(SCARYPOT_SEED, ZOMBIE_INVALID, SEED_PEASHOOTER, 5, aGridArray, aGridArrayCount);
			ScaryPotterPlacePot(SCARYPOT_SEED, ZOMBIE_INVALID, SEED_SNOWPEA, 5, aGridArray, aGridArrayCount);
			ScaryPotterPlacePot(SCARYPOT_SEED, ZOMBIE_INVALID, SEED_SQUASH, 5, aGridArray, aGridArrayCount);
			ScaryPotterPlacePot(SCARYPOT_ZOMBIE, ZOMBIE_NORMAL, SEED_NONE, 6, aGridArray, aGridArrayCount);
			ScaryPotterPlacePot(SCARYPOT_ZOMBIE, ZOMBIE_PAIL, SEED_NONE, 3, aGridArray, aGridArrayCount);
			ScaryPotterPlacePot(SCARYPOT_ZOMBIE, ZOMBIE_JACK_IN_THE_BOX, SEED_NONE, 1, aGridArray, aGridArrayCount);
			ScaryPotterChangePotType(GRIDITEM_STATE_SCARY_POT_LEAF, 2);
		}
		else if (mApp->mGameMode == GAMEMODE_SCARY_POTTER_2)
		{

			ScaryPotterDontPlaceInCol(0, aGridArray, aGridArrayCount);
			ScaryPotterDontPlaceInCol(1, aGridArray, aGridArrayCount);
			ScaryPotterDontPlaceInCol(2, aGridArray, aGridArrayCount);
			ScaryPotterDontPlaceInCol(8, aGridArray, aGridArrayCount);
			ScaryPotterPlacePot(SCARYPOT_SEED, ZOMBIE_INVALID, SEED_LEFTPEATER, 7, aGridArray, aGridArrayCount);
			ScaryPotterPlacePot(SCARYPOT_SEED, ZOMBIE_INVALID, SEED_SNOWPEA, 3, aGridArray, aGridArrayCount);
			ScaryPotterPlacePot(SCARYPOT_SEED, ZOMBIE_INVALID, SEED_WALLNUT, 3, aGridArray, aGridArrayCount);
			ScaryPotterPlacePot(SCARYPOT_SEED, ZOMBIE_INVALID, SEED_POTATOMINE, 2, aGridArray, aGridArrayCount);
			ScaryPotterPlacePot(SCARYPOT_ZOMBIE, ZOMBIE_NORMAL, SEED_NONE, 6, aGridArray, aGridArrayCount);
			ScaryPotterPlacePot(SCARYPOT_ZOMBIE, ZOMBIE_PAIL, SEED_NONE, 3, aGridArray, aGridArrayCount);
			ScaryPotterPlacePot(SCARYPOT_ZOMBIE, ZOMBIE_JACK_IN_THE_BOX, SEED_NONE, 1, aGridArray, aGridArrayCount);
			ScaryPotterChangePotType(GRIDITEM_STATE_SCARY_POT_LEAF, 2);
		}
		else if (mApp->mGameMode == GAMEMODE_SCARY_POTTER_3)
		{

			ScaryPotterDontPlaceInCol(0, aGridArray, aGridArrayCount);
			ScaryPotterDontPlaceInCol(1, aGridArray, aGridArrayCount);
			ScaryPotterDontPlaceInCol(2, aGridArray, aGridArrayCount);
			ScaryPotterPlacePot(SCARYPOT_SEED, ZOMBIE_INVALID, SEED_LEFTPEATER, 6, aGridArray, aGridArrayCount);
			ScaryPotterPlacePot(SCARYPOT_SEED, ZOMBIE_INVALID, SEED_SNOWPEA, 4, aGridArray, aGridArrayCount);
			ScaryPotterPlacePot(SCARYPOT_SEED, ZOMBIE_INVALID, SEED_SQUASH, 2, aGridArray, aGridArrayCount);
			ScaryPotterPlacePot(SCARYPOT_SEED, ZOMBIE_INVALID, SEED_HYPNOSHROOM, 3, aGridArray, aGridArrayCount);
			ScaryPotterPlacePot(SCARYPOT_SEED, ZOMBIE_INVALID, SEED_WALLNUT, 3, aGridArray, aGridArrayCount);
			ScaryPotterPlacePot(SCARYPOT_ZOMBIE, ZOMBIE_NORMAL, SEED_NONE, 8, aGridArray, aGridArrayCount);
			ScaryPotterPlacePot(SCARYPOT_ZOMBIE, ZOMBIE_PAIL, SEED_NONE, 2, aGridArray, aGridArrayCount);
			ScaryPotterPlacePot(SCARYPOT_ZOMBIE, ZOMBIE_DANCER, SEED_NONE, 1, aGridArray, aGridArrayCount);
			ScaryPotterPlacePot(SCARYPOT_ZOMBIE, ZOMBIE_JACK_IN_THE_BOX, SEED_NONE, 1, aGridArray, aGridArrayCount);
			ScaryPotterChangePotType(GRIDITEM_STATE_SCARY_POT_LEAF, 2);
		}
		else if (mApp->mGameMode == GAMEMODE_SCARY_POTTER_4)
		{

			ScaryPotterDontPlaceInCol(0, aGridArray, aGridArrayCount);
			ScaryPotterDontPlaceInCol(1, aGridArray, aGridArrayCount);
			ScaryPotterPlacePot(SCARYPOT_SEED, ZOMBIE_INVALID, SEED_PUFFSHROOM, 11, aGridArray, aGridArrayCount);
			ScaryPotterPlacePot(SCARYPOT_SEED, ZOMBIE_INVALID, SEED_HYPNOSHROOM, 4, aGridArray, aGridArrayCount);
			ScaryPotterPlacePot(SCARYPOT_SEED, ZOMBIE_INVALID, SEED_LEFTPEATER, 4, aGridArray, aGridArrayCount);
			ScaryPotterPlacePot(SCARYPOT_ZOMBIE, ZOMBIE_JACK_IN_THE_BOX, SEED_NONE, 8, aGridArray, aGridArrayCount);
			ScaryPotterPlacePot(SCARYPOT_ZOMBIE, ZOMBIE_NORMAL, SEED_NONE, 7, aGridArray, aGridArrayCount);
			ScaryPotterPlacePot(SCARYPOT_ZOMBIE, ZOMBIE_FOOTBALL, SEED_NONE, 1, aGridArray, aGridArrayCount);
			ScaryPotterChangePotType(GRIDITEM_STATE_SCARY_POT_LEAF, 2);
		}
		else if (mApp->mGameMode == GAMEMODE_SCARY_POTTER_5)
		{

			ScaryPotterDontPlaceInCol(0, aGridArray, aGridArrayCount);
			ScaryPotterDontPlaceInCol(1, aGridArray, aGridArrayCount);
			ScaryPotterPlacePot(SCARYPOT_SEED, ZOMBIE_INVALID, SEED_LEFTPEATER, 6, aGridArray, aGridArrayCount);
			ScaryPotterPlacePot(SCARYPOT_SEED, ZOMBIE_INVALID, SEED_PUMPKINSHELL, 3, aGridArray, aGridArrayCount);
			ScaryPotterPlacePot(SCARYPOT_SEED, ZOMBIE_INVALID, SEED_SQUASH, 4, aGridArray, aGridArrayCount);
			ScaryPotterPlacePot(SCARYPOT_SEED, ZOMBIE_INVALID, SEED_HYPNOSHROOM, 2, aGridArray, aGridArrayCount);
			ScaryPotterPlacePot(SCARYPOT_SEED, ZOMBIE_INVALID, SEED_SNOWPEA, 2, aGridArray, aGridArrayCount);
			ScaryPotterPlacePot(SCARYPOT_SEED, ZOMBIE_INVALID, SEED_MAGNETSHROOM, 3, aGridArray, aGridArrayCount);
			ScaryPotterPlacePot(SCARYPOT_ZOMBIE, ZOMBIE_NORMAL, SEED_NONE, 6, aGridArray, aGridArrayCount);
			ScaryPotterPlacePot(SCARYPOT_ZOMBIE, ZOMBIE_PAIL, SEED_NONE, 5, aGridArray, aGridArrayCount);
			ScaryPotterPlacePot(SCARYPOT_ZOMBIE, ZOMBIE_JACK_IN_THE_BOX, SEED_NONE, 1, aGridArray, aGridArrayCount);
			ScaryPotterPlacePot(SCARYPOT_ZOMBIE, ZOMBIE_FOOTBALL, SEED_NONE, 3, aGridArray, aGridArrayCount);
			ScaryPotterChangePotType(GRIDITEM_STATE_SCARY_POT_LEAF, 2);
		}
		else if (mApp->mGameMode == GAMEMODE_SCARY_POTTER_6)
		{

			ScaryPotterDontPlaceInCol(0, aGridArray, aGridArrayCount);
			ScaryPotterDontPlaceInCol(1, aGridArray, aGridArrayCount);
			ScaryPotterPlacePot(SCARYPOT_SEED, ZOMBIE_INVALID, SEED_LEFTPEATER, 7, aGridArray, aGridArrayCount);
			ScaryPotterPlacePot(SCARYPOT_SEED, ZOMBIE_INVALID, SEED_SQUASH, 2, aGridArray, aGridArrayCount);
			ScaryPotterPlacePot(SCARYPOT_SEED, ZOMBIE_INVALID, SEED_TALLNUT, 5, aGridArray, aGridArrayCount);
			ScaryPotterPlacePot(SCARYPOT_SEED, ZOMBIE_INVALID, SEED_THREEPEATER, 2, aGridArray, aGridArrayCount);
			ScaryPotterPlacePot(SCARYPOT_SEED, ZOMBIE_INVALID, SEED_TORCHWOOD, 4, aGridArray, aGridArrayCount);
			ScaryPotterPlacePot(SCARYPOT_ZOMBIE, ZOMBIE_NORMAL, SEED_NONE, 7, aGridArray, aGridArrayCount);
			ScaryPotterPlacePot(SCARYPOT_ZOMBIE, ZOMBIE_POLEVAULTER, SEED_NONE, 5, aGridArray, aGridArrayCount);
			ScaryPotterPlacePot(SCARYPOT_ZOMBIE, ZOMBIE_FOOTBALL, SEED_NONE, 2, aGridArray, aGridArrayCount);
			ScaryPotterPlacePot(SCARYPOT_ZOMBIE, ZOMBIE_JACK_IN_THE_BOX, SEED_NONE, 1, aGridArray, aGridArrayCount);
			ScaryPotterChangePotType(GRIDITEM_STATE_SCARY_POT_LEAF, 2);
		}
		else if (mApp->mGameMode == GAMEMODE_SCARY_POTTER_7)
		{

			ScaryPotterDontPlaceInCol(0, aGridArray, aGridArrayCount);
			ScaryPotterDontPlaceInCol(1, aGridArray, aGridArrayCount);
			ScaryPotterDontPlaceInCol(2, aGridArray, aGridArrayCount);
			ScaryPotterPlacePot(SCARYPOT_SEED, ZOMBIE_INVALID, SEED_SPIKEWEED, 13, aGridArray, aGridArrayCount);
			ScaryPotterPlacePot(SCARYPOT_SEED, ZOMBIE_INVALID, SEED_WALLNUT, 3, aGridArray, aGridArrayCount);
			ScaryPotterPlacePot(SCARYPOT_SEED, ZOMBIE_INVALID, SEED_SQUASH, 3, aGridArray, aGridArrayCount);
			ScaryPotterPlacePot(SCARYPOT_ZOMBIE, ZOMBIE_NORMAL, SEED_NONE, 10, aGridArray, aGridArrayCount);
			ScaryPotterPlacePot(SCARYPOT_ZOMBIE, ZOMBIE_PAIL, SEED_NONE, 1, aGridArray, aGridArrayCount);
			ScaryPotterChangePotType(GRIDITEM_STATE_SCARY_POT_LEAF, 2);
		}
		else if (mApp->mGameMode == GAMEMODE_SCARY_POTTER_8)
		{

			ScaryPotterDontPlaceInCol(0, aGridArray, aGridArrayCount);
			ScaryPotterDontPlaceInCol(1, aGridArray, aGridArrayCount);
			ScaryPotterPlacePot(SCARYPOT_SEED, ZOMBIE_INVALID, SEED_PUFFSHROOM, 7, aGridArray, aGridArrayCount);
			ScaryPotterPlacePot(SCARYPOT_SEED, ZOMBIE_INVALID, SEED_TALLNUT, 3, aGridArray, aGridArrayCount);  // [1051] 原为 SEED_WALLNUT
			ScaryPotterPlacePot(SCARYPOT_SEED, ZOMBIE_INVALID, SEED_SQUASH, 5, aGridArray, aGridArrayCount);
			ScaryPotterPlacePot(SCARYPOT_SEED, ZOMBIE_INVALID, SEED_LEFTPEATER, 4, aGridArray, aGridArrayCount);
			ScaryPotterPlacePot(SCARYPOT_ZOMBIE, ZOMBIE_JACK_IN_THE_BOX, SEED_NONE, 8, aGridArray, aGridArrayCount);
			ScaryPotterPlacePot(SCARYPOT_ZOMBIE, ZOMBIE_NORMAL, SEED_NONE, 4, aGridArray, aGridArrayCount);
			ScaryPotterPlacePot(SCARYPOT_ZOMBIE, ZOMBIE_POGO, SEED_NONE, 4, aGridArray, aGridArrayCount);
			ScaryPotterChangePotType(GRIDITEM_STATE_SCARY_POT_LEAF, 2);
		}
		else if (mApp->mGameMode == GAMEMODE_SCARY_POTTER_9)
		{
			ScaryPotterDontPlaceInCol(0, aGridArray, aGridArrayCount);
			ScaryPotterDontPlaceInCol(1, aGridArray, aGridArrayCount);
			ScaryPotterPlacePot(SCARYPOT_SEED, ZOMBIE_INVALID, SEED_LEFTPEATER, 6, aGridArray, aGridArrayCount);
			ScaryPotterPlacePot(SCARYPOT_SEED, ZOMBIE_INVALID, SEED_SNOWPEA, 2, aGridArray, aGridArrayCount);
			ScaryPotterPlacePot(SCARYPOT_SEED, ZOMBIE_INVALID, SEED_PEASHOOTER, 2, aGridArray, aGridArrayCount);
			ScaryPotterPlacePot(SCARYPOT_SEED, ZOMBIE_INVALID, SEED_THREEPEATER, 2, aGridArray, aGridArrayCount);
			ScaryPotterPlacePot(SCARYPOT_SEED, ZOMBIE_INVALID, SEED_SQUASH, 5, aGridArray, aGridArrayCount);
			ScaryPotterPlacePot(SCARYPOT_SEED, ZOMBIE_INVALID, SEED_POTATOMINE, 1, aGridArray, aGridArrayCount);
			ScaryPotterPlacePot(SCARYPOT_SEED, ZOMBIE_INVALID, SEED_WALLNUT, 1, aGridArray, aGridArrayCount);
			ScaryPotterPlacePot(SCARYPOT_SEED, ZOMBIE_INVALID, SEED_PLANTERN, 1, aGridArray, aGridArrayCount);
			ScaryPotterPlacePot(SCARYPOT_ZOMBIE, ZOMBIE_NORMAL, SEED_NONE, 8, aGridArray, aGridArrayCount);
			ScaryPotterPlacePot(SCARYPOT_ZOMBIE, ZOMBIE_PAIL, SEED_NONE, 5, aGridArray, aGridArrayCount);
			ScaryPotterPlacePot(SCARYPOT_ZOMBIE, ZOMBIE_JACK_IN_THE_BOX, SEED_NONE, 1, aGridArray, aGridArrayCount);
			ScaryPotterPlacePot(SCARYPOT_ZOMBIE, ZOMBIE_GARGANTUAR, SEED_NONE, 1, aGridArray, aGridArrayCount);
			ScaryPotterChangePotType(GRIDITEM_STATE_SCARY_POT_LEAF, 2);
		}
		else if (mApp->mGameMode == GAMEMODE_SCARY_POTTER_ENDLESS)
		{
			int aNumExtraGargantuars = ClampInt(mSurvivalStage / 10, 0, 8);


			ScaryPotterDontPlaceInCol(0, aGridArray, aGridArrayCount);
			ScaryPotterDontPlaceInCol(1, aGridArray, aGridArrayCount);
			ScaryPotterPlacePot(SCARYPOT_SEED, ZOMBIE_INVALID, SEED_LEFTPEATER, 6, aGridArray, aGridArrayCount);
			ScaryPotterPlacePot(SCARYPOT_SEED, ZOMBIE_INVALID, SEED_SNOWPEA, 2, aGridArray, aGridArrayCount);
			ScaryPotterPlacePot(SCARYPOT_SEED, ZOMBIE_INVALID, SEED_PEASHOOTER, 1, aGridArray, aGridArrayCount);
			ScaryPotterPlacePot(SCARYPOT_SEED, ZOMBIE_INVALID, SEED_THREEPEATER, 2, aGridArray, aGridArrayCount);
			ScaryPotterPlacePot(SCARYPOT_SEED, ZOMBIE_INVALID, SEED_SQUASH, 5, aGridArray, aGridArrayCount);
			ScaryPotterPlacePot(SCARYPOT_SEED, ZOMBIE_INVALID, SEED_POTATOMINE, 1, aGridArray, aGridArrayCount);
			ScaryPotterPlacePot(SCARYPOT_SEED, ZOMBIE_INVALID, SEED_WALLNUT, 1, aGridArray, aGridArrayCount);
			ScaryPotterPlacePot(SCARYPOT_SEED, ZOMBIE_INVALID, SEED_PLANTERN, 1, aGridArray, aGridArrayCount);
			ScaryPotterPlacePot(SCARYPOT_SUN, ZOMBIE_INVALID, SEED_NONE, 1, aGridArray, aGridArrayCount);
			ScaryPotterPlacePot(SCARYPOT_ZOMBIE, ZOMBIE_NORMAL, SEED_NONE, 8 - aNumExtraGargantuars, aGridArray, aGridArrayCount);
			ScaryPotterPlacePot(SCARYPOT_ZOMBIE, ZOMBIE_PAIL, SEED_NONE, 5, aGridArray, aGridArrayCount);
			ScaryPotterPlacePot(SCARYPOT_ZOMBIE, ZOMBIE_JACK_IN_THE_BOX, SEED_NONE, 1, aGridArray, aGridArrayCount);
			ScaryPotterPlacePot(SCARYPOT_ZOMBIE, ZOMBIE_GARGANTUAR, SEED_NONE, 1 + aNumExtraGargantuars, aGridArray, aGridArrayCount);
			ScaryPotterChangePotType(GRIDITEM_STATE_SCARY_POT_LEAF, 2);
		}
		else
		{
			TOD_ASSERT();
		}
	}













	mScaryPotterPots = ScaryPotterCountPots();
}

void Challenge::ScaryPotterStart()  //0x429500
{
	if (mApp->IsAdventureMode())
	{
		mBoard->DisplayAdvice("[ADVICE_USE_SHOVEL_ON_POTS]", MESSAGE_STYLE_HINT_STAY, ADVICE_USE_SHOVEL_ON_POTS);
	}
}

bool Challenge::ScaryPotterIsCompleted()  //0x4296A0
{
	for (GridItem* aGridItem = NULL; mBoard->IterateGridItems(aGridItem); )
	{
		if (aGridItem->mGridItemType == GRIDITEM_SCARY_POT)
		{
			return false;
		}
	}

	if (!mBoard->AreEnemyZombiesOnScreen())
		return true;
	return false;



}

void Challenge::ScaryPotterUpdate()  //0x4296F0
{
	if (mChallengeState == STATECHALLENGE_SCARY_POTTER_MALLETING)
	{
		Reanimation* aMalletReanim = mApp->ReanimationGet(mReanimChallenge);
		if (aMalletReanim->mLoopCount > 0)
		{
			GridItem* aScaryPot = mBoard->GetScaryPotAt(mChallengeGridX, mChallengeGridY);
			if (aScaryPot)
			{
				ScaryPotterOpenPot(aScaryPot);
			}
			mChallengeGridX = 0;
			mChallengeGridY = 0;
			aMalletReanim->ReanimationDie();
			mReanimChallenge = REANIMATIONID_NULL;
			mChallengeState = STATECHALLENGE_NORMAL;
		}
	}
}

void Challenge::ScaryPotterMalletPot(GridItem* theScaryPot)  //0x429760
{
	mChallengeGridX = theScaryPot->mGridX;
	mChallengeGridY = theScaryPot->mGridY;
	int aXPos = mBoard->GridToPixelX(theScaryPot->mGridX, theScaryPot->mGridY);
	int aYPos = mBoard->GridToPixelY(theScaryPot->mGridX, theScaryPot->mGridY);
	Reanimation* aMalletReanim = mApp->AddReanimation(aXPos, aYPos, RENDER_LAYER_TOP, REANIM_HAMMER);
	aMalletReanim->PlayReanim("anim_open_pot", REANIM_PLAY_ONCE_AND_HOLD, 0, 40.0f);  // [1051] 原为 "anim_pot_open"
	mReanimChallenge = mApp->ReanimationGetID(aMalletReanim);
	mChallengeState = STATECHALLENGE_SCARY_POTTER_MALLETING;
	mApp->PlayFoley(FOLEY_SWING);
}

int Challenge::ScaryPotterCountPots()  //0x4298E0
{
	int aCount = 0;

	for (GridItem* aGridItem = NULL; mBoard->IterateGridItems(aGridItem); )
	{
		if (aGridItem->mGridItemType == GRIDITEM_SCARY_POT)
		{
			aCount++;
		}
	}

	return aCount;
}
bool Challenge::PuzzleIsAwardStage()  //0x429930
{
	if (mApp->IsAdventureMode())
		return false;

	// [1051] 原为两层 ?:。原版先设 1 再依模式改（429942 mov ecx,1 / 429947 jne / … mov ecx,3；42995D cmp eax,3Ch / jne / mov ecx,0Ah）
	int aGoal = 1;
	if (mApp->mGameMode == GAMEMODE_PUZZLE_I_ZOMBIE_ENDLESS)
		aGoal = 3;
	else if (mApp->mGameMode == GAMEMODE_SCARY_POTTER_ENDLESS)
		aGoal = 10;
	if ((mSurvivalStage + 1) % aGoal == 0)  // [1051] 原为 mSurvivalStage % aGoal
		return true;
	return false;
}
int Challenge::ScaryPotterCountSunInPot(GridItem* theScaryPot)
{
	return theScaryPot->mSunCount;





















}

void Challenge::PuzzlePhaseComplete(int theGridX, int theGridY)  //0x429980
{
	if (PuzzleIsAwardStage())
	{
		CoinType aCoinType;
		int aHit = Rand(100);
		if (aHit < 15)
		{
			// [1051] 原为 aCoinType = CanDropPottedPlantLoot() ? COIN_AWARD_PRESENT : COIN_AWARD_MONEY_BAG;（内联后 setne / add 12h）。
			//        原版 4299FA mov ebp,13h / jmp、429A01 mov ebp,12h / jmp（两支各自赋常数）。结果相同
			if (mApp->mZenGarden->CanDropPottedPlantLoot())
				aCoinType = COIN_AWARD_PRESENT;
			else
				aCoinType = COIN_AWARD_MONEY_BAG;
		}
		else if (aHit < 30)
		{
			aCoinType = mApp->mZenGarden->CanDropChocolate() ? COIN_AWARD_CHOCOLATE : COIN_AWARD_MONEY_BAG;
		}
		else
		{
			aCoinType = COIN_AWARD_BAG_DIAMOND;
		}

		// [1051] 原为 int。原版 429A81～429A9A 两个坐标都是 fild 再 call 6397D0（__ftol2_sse）才 push，测试版 PDB 也是 float aPosX、aPosY。像素坐标在 float 里精确，结果相同
		float aPosX = mBoard->GridToPixelX(theGridX, theGridY) + 40;
		float aPosY = mBoard->GridToPixelY(theGridX, theGridY) + 40;
		mBoard->AddCoin(aPosX, aPosY, aCoinType, COIN_MOTION_COIN);
	}
	else
	{
		mBoard->FadeOutLevel();
	}
}



//0x429AC0
void Challenge::ScaryPotterOpenPot(GridItem* theScaryPot)
{
	int aXPos = mBoard->GridToPixelX(theScaryPot->mGridX, theScaryPot->mGridY);
	int aYPos = mBoard->GridToPixelY(theScaryPot->mGridX, theScaryPot->mGridY);

	switch (theScaryPot->mScaryPotType)
	{
	case SCARYPOT_SEED:  // 说明见档尾（Challenge::ScaryPotterOpenPot）
	{
		Coin* aCoin = mBoard->AddCoin(aXPos + 20, aYPos, COIN_USABLE_SEED_PACKET, COIN_MOTION_FROM_PLANT);
		aCoin->mUsableSeedType = theScaryPot->mSeedType;
		break;
	}
	case SCARYPOT_ZOMBIE:
	{


		Zombie* aZombie = mBoard->AddZombieInRow(theScaryPot->mZombieType, theScaryPot->mGridY, 0);
		aZombie->mPosX = aXPos;
		break;
	}
	case SCARYPOT_SUN:
	{

		int aSunCount = ScaryPotterCountSunInPot(theScaryPot);
		for (int i = 0; i < aSunCount; i++)  // 说明见档尾（Challenge::ScaryPotterOpenPot #2）
		{
			mBoard->AddCoin(aXPos, aYPos, COIN_SUN, COIN_MOTION_FROM_PLANT);
			aXPos += 15;
		}
		break;
	}
	default:

		TOD_ASSERT();
		break;
	}
	theScaryPot->GridItemDie();

	if (mBoard->mHelpIndex == ADVICE_USE_SHOVEL_ON_POTS)
	{
		mBoard->DisplayAdvice("[ADVICE_DESTROY_POTS_TO_FINISH_LEVEL]", MESSAGE_STYLE_HINT_FAST, ADVICE_DESTORY_POTS_TO_FINISIH_LEVEL);
	}

	if (ScaryPotterIsCompleted())
	{
		if (mApp->IsScaryPotterLevel() && !mBoard->IsFinalScaryPotterStage())
		{
			PuzzlePhaseComplete(theScaryPot->mGridX, theScaryPot->mGridY);
		}
		else
		{
			SpawnLevelAward(theScaryPot->mGridX, theScaryPot->mGridY);
		}
	}

	mApp->PlaySample(Sexy::SOUND_BONK);
	mApp->PlayFoley(FOLEY_VASE_BREAKING);
	// [1051] 原为 RENDER_LAYER_TOP（400000）；原版是 200000
	// [1051] 原为 ?: 选特效再呼叫一次。原版 429D20 起三支各自 push 5Ah／5Bh／59h 与 30D40h 再共用呼叫（没有 sete）
	if (theScaryPot->mGridItemState == GRIDITEM_STATE_SCARY_POT_LEAF)
		mApp->AddTodParticle(aXPos + 20, aYPos, RENDER_LAYER_GROUND, PARTICLE_VASE_SHATTER_LEAF);

	else if (theScaryPot->mGridItemState == GRIDITEM_STATE_SCARY_POT_ZOMBIE)
	{
		mApp->AddTodParticle(aXPos + 20, aYPos, RENDER_LAYER_GROUND, PARTICLE_VASE_SHATTER_ZOMBIE);
	}
	else
	{
		mApp->AddTodParticle(aXPos + 20, aYPos, RENDER_LAYER_GROUND, PARTICLE_VASE_SHATTER);
	}
}

void Challenge::ScaryPotterJackExplode(int aPosX, int aPosY)  //0x429DB0  // 名字照测试版 PDB：thePosX→aPosX、thePosY→aPosY
{
	int aGridX = mBoard->PixelToGridX(aPosX, aPosY);
	int aGridY = mBoard->PixelToGridY(aPosX, aPosY);

	for (GridItem* aGridItem = NULL; mBoard->IterateGridItems(aGridItem); )
	{
		if (aGridItem->mGridItemType != GRIDITEM_SCARY_POT)
		{
			continue;
		}

		if (aGridItem->mGridX < aGridX - 1 ||  // [1051] 原为 GridInRange(aGridItem->mGridX, aGridItem->mGridY, aGridX, aGridY, 1, 1)；原版 429E02 起是前一个范围通过了才读下一个值，内联的函数会先把引数求值、做不出来，所以写成四个比较（与 GridInRange 的函数体逐项等价）
			aGridItem->mGridX > aGridX + 1 ||
			aGridItem->mGridY < aGridY - 1 ||
			aGridItem->mGridY > aGridY + 1)
		{
			continue;
		}

		ScaryPotterOpenPot(aGridItem);
	}
}

void Challenge::PuzzleNextStageClear()  //0x429E50
{
	mApp->PlaySample(Sexy::SOUND_HUGE_WAVE);
	mBoard->mNextSurvivalStageCounter = 0;
	mBoard->mProgressMeterWidth = 0;

	for (Zombie* aZombie = NULL; mBoard->IterateZombies(aZombie); )
	{
		if (aZombie->IsOnBoard())
		{
			aZombie->DieNoLoot();
		}
	}
	for (Plant* aPlant = NULL; mBoard->IteratePlants(aPlant); )
	{
		if (aPlant->IsOnBoard())
		{
			aPlant->Die();
		}
	}
	mBoard->RefreshSeedPacketFromCursor();
	for (Coin* aCoin = NULL; mBoard->IterateCoins(aCoin); )
	{
		if (aCoin->mType == COIN_USABLE_SEED_PACKET)
		{
			aCoin->Die();
		}
		else
		{
			aCoin->TryAutoCollectAfterLevelAward();
		}
	}
	for (GridItem* aGridItem = NULL; mBoard->IterateGridItems(aGridItem); )
	{
		aGridItem->GridItemDie();
	}

	mSurvivalStage++;
	mBoard->ClearAdviceImmediately();
	mBoard->mLevelAwardSpawned = false;
	mApp->AddTodParticle(BOARD_WIDTH / 2, BOARD_HEIGHT / 2, RENDER_LAYER_TOP, PARTICLE_SCREEN_FLASH);
}



//0x42A040
ZombieType Challenge::IZombieSeedTypeToZombieType(SeedType theSeedType)
{
	// [1051] 原为 switch；原版的 Challenge::IZombieSeedTypeToZombieType（42A040）里没有跳转表，是照源码顺序逐个比较的 if 链
	if (theSeedType == SEED_ZOMBIE_NORMAL)
	{
		return ZOMBIE_NORMAL;
	}
	else if (theSeedType == SEED_ZOMBIE_TRAFFIC_CONE)
	{
		return ZOMBIE_TRAFFIC_CONE;
	}
	else if (theSeedType == SEED_ZOMBIE_POLEVAULTER)
	{
		return ZOMBIE_POLEVAULTER;
	}
	else if (theSeedType == SEED_ZOMBIE_PAIL)
	{
		return ZOMBIE_PAIL;
	}
	else if (theSeedType == SEED_ZOMBIE_LADDER)
	{
		return ZOMBIE_LADDER;
	}
	else if (theSeedType == SEED_ZOMBIE_DIGGER)
	{
		return ZOMBIE_DIGGER;
	}
	else if (theSeedType == SEED_ZOMBIE_BUNGEE)
	{
		return ZOMBIE_BUNGEE;
	}
	else if (theSeedType == SEED_ZOMBIE_FOOTBALL)
	{
		return ZOMBIE_FOOTBALL;
	}
	else if (theSeedType == SEED_ZOMBIE_BALLOON)
	{
		return ZOMBIE_BALLOON;
	}
	else if (theSeedType == SEED_ZOMBIE_SCREEN_DOOR)
	{
		return ZOMBIE_DOOR;
	}
	else if (theSeedType == SEED_ZOMBONI)
	{
		return ZOMBIE_ZAMBONI;
	}
	else if (theSeedType == SEED_ZOMBIE_POGO)
	{
		return ZOMBIE_POGO;
	}
	else if (theSeedType == SEED_ZOMBIE_DANCER)
	{
		return ZOMBIE_DANCER;
	}
	else if (theSeedType == SEED_ZOMBIE_GARGANTUAR)
	{
		return ZOMBIE_GARGANTUAR;
	}
	else if (theSeedType == SEED_ZOMBIE_IMP)
	{
		return ZOMBIE_IMP;
	}
	else
	{
		TOD_ASSERT();
	}
}

void Challenge::IZombiePlaceZombie(ZombieType theZombieType, int theGridX, int theGridY)  //0x42A0F0
{
	Zombie* aZombie = mBoard->AddZombieInRow(theZombieType, theGridY, 0);
	if (theZombieType == ZOMBIE_BUNGEE)
	{
		aZombie->mTargetCol = theGridX;
		aZombie->SetRow(theGridY);
		aZombie->mPosX = mBoard->GridToPixelX(theGridX, theGridY);
		aZombie->mPosY = aZombie->GetPosYBasedOnRow(theGridY);
		aZombie->mRenderOrder = Board::MakeRenderOrder(RENDER_LAYER_GRAVE_STONE, theGridY, 7);
	}
	else
	{
		aZombie->mPosX = mBoard->GridToPixelX(theGridX, theGridY) - 30.0f;
	}
}

void Challenge::IZombieMouseDownWithZombie(int x, int y, int theClickCount)  //0x42A210  // 名字照测试版 PDB：theX→x、theY→y
{
	if (theClickCount < 0)
	{
		mBoard->RefreshSeedPacketFromCursor();
		mApp->PlayFoley(FOLEY_DROP);
		return;
	}

	int aGridX = mBoard->PlantingPixelToGridX(x, y, mBoard->mCursorObject->mType);  // [1051] 原为先存 SeedType aSeedType = mBoard->mCursorObject->mType。原版 42A244 读进 eax 只当暂存值，42A296 / 42A29C 为 PlantingPixelToGridY 重读：每次都经由 mBoard->mCursorObject 读（中间的呼叫都不改光标）
	int aGridY = mBoard->PlantingPixelToGridY(x, y, mBoard->mCursorObject->mType);

	if (aGridX == -1 || aGridY == -1)  // [1051] 上游多了 && theClickCount；原版 42A2AA、42A2B7 只和 -1 比较
	{
		mBoard->RefreshSeedPacketFromCursor();
		mApp->PlayFoley(FOLEY_DROP);
		return;
	}

	PlantingReason aReason = CanPlantAt(aGridX, aGridY, mBoard->mCursorObject->mType);  // 说明见档尾（Challenge::IZombieMouseDownWithZombie）

	if (aReason != PLANTING_OK)
	{
		mBoard->ClearAdvice(ADVICE_NONE);

		if (mBoard->mCursorObject->mType == SEED_ZOMBIE_BUNGEE)
		{
			mBoard->DisplayAdvice("[ADVICE_I_ZOMBIE_LEFT_OF_LINE]", MESSAGE_STYLE_HINT_LONG, ADVICE_I_ZOMBIE_LEFT_OF_LINE);
		}
		else
		{
			mBoard->DisplayAdvice("[ADVICE_I_ZOMBIE_NOT_PASSED_LINE]", MESSAGE_STYLE_HINT_LONG, ADVICE_I_ZOMBIE_NOT_PASSED_LINE);
		}
		return;
	}


	if (!mApp->mEasyPlantingCheat)
	{

		int aCost = mBoard->GetCurrentPlantCost(mBoard->mCursorObject->mType, mBoard->mCursorObject->mImitaterType);
		if (!mBoard->TakeSunMoney(aCost))
		{
			return;
		}
	}

	mBoard->ClearAdvice(ADVICE_I_ZOMBIE_LEFT_OF_LINE);
	mBoard->ClearAdvice(ADVICE_I_ZOMBIE_NOT_PASSED_LINE);

	ZombieType aZombieType = IZombieSeedTypeToZombieType(mBoard->mCursorObject->mType);
	IZombiePlaceZombie(aZombieType, aGridX, aGridY);

	TOD_ASSERT(mBoard->mCursorObject->mSeedBankIndex >= 0 && mBoard->mCursorObject->mSeedBankIndex < mBoard->mSeedBank->mNumPackets);
	SeedPacket* aSeedPacket = &mBoard->mSeedBank->mSeedPackets[mBoard->mCursorObject->mSeedBankIndex];
	aSeedPacket->WasPlanted();
	mApp->PlayFoley(FOLEY_PLANT);

	mBoard->ClearCursor();
}

void Challenge::IZombieSetupPlant(Plant* thePlant)  //0x42A530
{
	Reanimation* aBodyReanim = mApp->ReanimationTryToGet(thePlant->mBodyReanimID);
	Reanimation* aHeadReanim = mApp->ReanimationTryToGet(thePlant->mHeadReanimID);
	Reanimation* aHeadReanim2 = mApp->ReanimationTryToGet(thePlant->mHeadReanimID2);
	Reanimation* aHeadReanim3 = mApp->ReanimationTryToGet(thePlant->mHeadReanimID3);
	if (aBodyReanim)	aBodyReanim->mAnimRate = 0;
	if (aHeadReanim)	aHeadReanim->mAnimRate = 0;
	if (aHeadReanim2)	aHeadReanim2->mAnimRate = 0;
	if (aHeadReanim3)	aHeadReanim3->mAnimRate = 0;

	if (thePlant->mSeedType == SEED_POTATOMINE)
	{
		thePlant->PlayBodyReanim("anim_armed", REANIM_LOOP, 0, 0);
		thePlant->mState = STATE_POTATO_ARMED;
	}

	thePlant->mBlinkCountdown = 0;
	thePlant->UpdateReanim();
}
















//0x42A660
void Challenge::IZombiePlacePlantInSquare(SeedType theSeedType, int theGridX, int theGridY)
{
	if (mBoard->CanPlantAt(theGridX, theGridY, theSeedType) != PLANTING_OK)
	{
		return;
	}

	Plant* aPlant = mBoard->NewPlant(theGridX, theGridY, theSeedType);
	IZombieSetupPlant(aPlant);
}

void Challenge::IZombiePlacePlants(SeedType theSeedType, int theCount, int theGridY)  //0x42A6C0
{
	// 关卡中植物（或限制红线）的列数
	// [1051] 原为 if (mode >= I_ZOMBIE_1 && mode <= I_ZOMBIE_5) 4; else if (mode != I_ZOMBIE_9) 5;（范围判断 lea edx,[eax-3Dh] / cmp edx,4 / ja）。
	// 原版 42A6DB cmp eax,3Dh / je … 42A700 cmp eax,41h / jne：五个相等判断 → 42A705 mov [esp+18h],ecx（4），没有 jmp，接着
	// 42A709 cmp eax,42h / 43h / 44h / 46h → 42A71D mov [esp+18h],5——两个各自独立的 if。其余模式（原写法是 5）在原版保持 6；
	// 这个函数只在十个 I, Zombie 模式里调用
	int aGridArrayCount = 0;  // [1051] 42A6D9 xor ebp,ebp / 42A6E0 mov [esp+14h],ebp 排在 42A6E4 mov [esp+18h],6 之前：计数先声明
	int aColumns = 6;

	if (mApp->mGameMode == GAMEMODE_PUZZLE_I_ZOMBIE_1 || mApp->mGameMode == GAMEMODE_PUZZLE_I_ZOMBIE_2 || mApp->mGameMode == GAMEMODE_PUZZLE_I_ZOMBIE_3 ||
		mApp->mGameMode == GAMEMODE_PUZZLE_I_ZOMBIE_4 || mApp->mGameMode == GAMEMODE_PUZZLE_I_ZOMBIE_5)
	{
		aColumns = 4;
	}
	if (mApp->mGameMode == GAMEMODE_PUZZLE_I_ZOMBIE_6 ||
		mApp->mGameMode == GAMEMODE_PUZZLE_I_ZOMBIE_7 ||
		mApp->mGameMode == GAMEMODE_PUZZLE_I_ZOMBIE_8 ||
		mApp->mGameMode == GAMEMODE_PUZZLE_I_ZOMBIE_ENDLESS)
	{
		aColumns = 5;
	}


	// 只能生成在 aMinGridY 行与 aMaxGridY 行之间
	int aMinGridY, aMaxGridY;
	if (theGridY == -1)  // 参数 theGridY 使用默认的 -1 时，不限定生成范围
	{
		aMinGridY = 0;  // 从第 0 行开始
		aMaxGridY = 4;  // 至第 4 行结束
	}
	else
	{
		aMinGridY = theGridY;
		aMaxGridY = theGridY;  // 可种植范围从 theGridY 行至 theGridY 行，表示限定种植的行只能为 theGridY
	}
	TodWeightedGridArray aGridArray[GRIDSIZEX * MAX_GRIDSIZEY];
	for (int aRow = aMinGridY; aRow <= aMaxGridY; aRow++)  // 将从 theGridY 行至 aMaxGridY 行的选择数据写入格子数组中
	{
		for (int aCol = 0; aCol < aColumns; aCol++)  // 对于每一行，写入红线左侧每一列的选择数据
		{
			if (mBoard->CanPlantAt(aCol, aRow, theSeedType) == PLANTING_OK)  // 当且仅当格子内可以种植目标植物时
			{


				// 坚果和火炬树桩只会出现在靠右侧的 3 列
				// 上游没有 SEED_TALLNUT 这一项：测试版 423040 第 5290 行依次比 3、17h、16h（坚果、高坚果、火炬树桩）。
				//        1051 42A6C0 只比 3 与 16h：唯一的呼叫端 IZombieInitLevel（89 处）没有一处传 SEED_TALLNUT，LTCG 拿掉了这一比较
				if (theSeedType == SEED_WALLNUT || theSeedType == SEED_TALLNUT || theSeedType == SEED_TORCHWOOD)
				{

					if (aColumns - aCol > 3)
					{
						continue;
					}
				}
				aGridArray[aGridArrayCount].mX = aCol;  // [1051] 源码里计数最后加：测试版 423040 权重那一句在第 5300 行、加 1 在第 5301 行。机器码把加 1（42A787）排到三个存入（42A78B～42A790）之前
				aGridArray[aGridArrayCount].mY = aRow;
				aGridArray[aGridArrayCount].mWeight = 1;
				aGridArrayCount++;
			}
		}
	}
	if (theCount > aGridArrayCount)
	{
		theCount = aGridArrayCount;
	}
	// 依次选择 theCount 个格子并在这些格子中放置植物
	for (int i = 0; i < theCount; i++)
	{
		TodWeightedGridArray* aGrid = TodPickFromWeightedGridArray(aGridArray, aGridArrayCount);
		Plant* aPlant = mBoard->NewPlant(aGrid->mX, aGrid->mY, theSeedType);  // 说明见档尾（Challenge::IZombiePlacePlants）
		aGrid->mWeight = 0;
		IZombieSetupPlant(aPlant);
	}
}

void Challenge::IZombieInitLevel()  //0x42A890
{
	mChallengeScore = 0;
	for (int aRow = 0; aRow < IZOMBIE_WINNING_SCORE; aRow++)
	{
		GridItem* aBrain = mBoard->mGridItems.DataArrayAlloc();
		aBrain->mGridItemType = GRIDITEM_IZOMBIE_BRAIN;
		aBrain->mGridX = 0;
		aBrain->mGridY = aRow;
		aBrain->mRenderOrder = Board::MakeRenderOrder(RENDER_LAYER_PLANT, aRow, 0);
		aBrain->mGridItemCounter = 70;
		aBrain->mPosX = mBoard->GridToPixelX(aBrain->mGridX, aBrain->mGridY) - 40.0f;  // 说明见档尾（Challenge::IZombieInitLevel #2）
		aBrain->mPosY = mBoard->GridToPixelY(aBrain->mGridX, aBrain->mGridY) + 40.0f;
	}

	if (mApp->mGameMode == GAMEMODE_PUZZLE_I_ZOMBIE_1)  // [1051] 原为 switch；原版的 Challenge::IZombieInitLevel（42A890）里没有跳转表也没有 sub 连环，是照源码顺序逐个比较的 if 链
	{
		IZombiePlacePlantInSquare(SEED_SUNFLOWER, 3, 2);
		IZombiePlacePlantInSquare(SEED_SUNFLOWER, 3, 3);

		IZombiePlacePlants(SEED_SUNFLOWER, 7, -1);
		IZombiePlacePlants(SEED_SQUASH, 3, -1);
		IZombiePlacePlants(SEED_PEASHOOTER, 6, -1);
		IZombiePlacePlants(SEED_SNOWPEA, 2, -1);
	}
	else if (mApp->mGameMode == GAMEMODE_PUZZLE_I_ZOMBIE_2)
	{
		IZombiePlacePlantInSquare(SEED_SPIKEWEED, 3, 0);
		IZombiePlacePlantInSquare(SEED_SUNFLOWER, 2, 0);
		IZombiePlacePlantInSquare(SEED_SUNFLOWER, 3, 3);

		IZombiePlacePlants(SEED_SPIKEWEED, 1, 0);
		IZombiePlacePlants(SEED_PEASHOOTER, 1, 0);
		IZombiePlacePlants(SEED_SNOWPEA, 2, 3);
		IZombiePlacePlants(SEED_SUNFLOWER, 1, 3);

		IZombiePlacePlants(SEED_SUNFLOWER, 4, -1);
		IZombiePlacePlants(SEED_SPIKEWEED, 2, -1);
		IZombiePlacePlants(SEED_SNOWPEA, 2, -1);
		IZombiePlacePlants(SEED_PEASHOOTER, 4, -1);
	}
	else if (mApp->mGameMode == GAMEMODE_PUZZLE_I_ZOMBIE_3)
	{
		IZombiePlacePlantInSquare(SEED_POTATOMINE, 3, 0);
		IZombiePlacePlantInSquare(SEED_SUNFLOWER, 2, 0);
		IZombiePlacePlantInSquare(SEED_POTATOMINE, 2, 2);
		IZombiePlacePlantInSquare(SEED_SUNFLOWER, 2, 4);
		IZombiePlacePlantInSquare(SEED_TORCHWOOD, 3, 3);


		IZombiePlacePlants(SEED_TORCHWOOD, 2, -1);
		IZombiePlacePlants(SEED_SUNFLOWER, 5, -1);
		IZombiePlacePlants(SEED_PEASHOOTER, 7, -1);
		IZombiePlacePlants(SEED_SPLITPEA, 1, -1);
	}
	else if (mApp->mGameMode == GAMEMODE_PUZZLE_I_ZOMBIE_4)
	{
		IZombiePlacePlantInSquare(SEED_WALLNUT, 3, 0);
		IZombiePlacePlantInSquare(SEED_SUNFLOWER, 2, 0);
		IZombiePlacePlantInSquare(SEED_WALLNUT, 3, 1);
		IZombiePlacePlantInSquare(SEED_WALLNUT, 3, 2);
		IZombiePlacePlantInSquare(SEED_SUNFLOWER, 2, 2);
		IZombiePlacePlantInSquare(SEED_WALLNUT, 3, 3);
		IZombiePlacePlantInSquare(SEED_WALLNUT, 3, 4);
		IZombiePlacePlantInSquare(SEED_SUNFLOWER, 2, 4);

		IZombiePlacePlants(SEED_PEASHOOTER, 1, 0);
		IZombiePlacePlants(SEED_SNOWPEA, 1, 1);
		IZombiePlacePlants(SEED_FUMESHROOM, 2, 2);
		IZombiePlacePlants(SEED_SNOWPEA, 1, 3);
		IZombiePlacePlants(SEED_PEASHOOTER, 1, 4);

		IZombiePlacePlants(SEED_PEASHOOTER, 2, -1);
		IZombiePlacePlants(SEED_SUNFLOWER, 4, -1);
	}
	else if (mApp->mGameMode == GAMEMODE_PUZZLE_I_ZOMBIE_5)
	{
		IZombiePlacePlantInSquare(SEED_SUNFLOWER, 3, 2);
		IZombiePlacePlantInSquare(SEED_SUNFLOWER, 3, 3);

		IZombiePlacePlants(SEED_CACTUS, 1, 1);
		IZombiePlacePlants(SEED_CACTUS, 1, 4);
		IZombiePlacePlants(SEED_MAGNETSHROOM, 1, -1);
		IZombiePlacePlants(SEED_SUNFLOWER, 5, -1);
		IZombiePlacePlants(SEED_PEASHOOTER, 8, -1);
		IZombiePlacePlants(SEED_SNOWPEA, 2, -1);
	}
	else if (mApp->mGameMode == GAMEMODE_PUZZLE_I_ZOMBIE_6)
	{
		IZombiePlacePlantInSquare(SEED_GARLIC, 4, 1);
		IZombiePlacePlantInSquare(SEED_GARLIC, 4, 3);

		IZombiePlacePlants(SEED_SUNFLOWER, 3, 1);
		IZombiePlacePlants(SEED_SUNFLOWER, 3, 3);


		IZombiePlacePlants(SEED_TORCHWOOD, 2, -1);
		IZombiePlacePlants(SEED_SUNFLOWER, 2, -1);
		IZombiePlacePlants(SEED_SPIKEWEED, 3, -1);
		IZombiePlacePlants(SEED_SNOWPEA, 1, -1);
		IZombiePlacePlants(SEED_PEASHOOTER, 5, -1);
		IZombiePlacePlants(SEED_SQUASH, 2, -1);
		IZombiePlacePlants(SEED_KERNELPULT, 2, -1);
	}
	else if (mApp->mGameMode == GAMEMODE_PUZZLE_I_ZOMBIE_7)
	{
		IZombiePlacePlantInSquare(SEED_SUNFLOWER, 4, 2);
		IZombiePlacePlantInSquare(SEED_SUNFLOWER, 4, 4);
		IZombiePlacePlants(SEED_SUNFLOWER, 6, -1);
		IZombiePlacePlants(SEED_POTATOMINE, 9, -1);
		IZombiePlacePlants(SEED_CHOMPER, 8, -1);
	}
	else if (mApp->mGameMode == GAMEMODE_PUZZLE_I_ZOMBIE_8)
	{

		IZombiePlacePlants(SEED_WALLNUT, 3, -1);
		IZombiePlacePlants(SEED_MAGNETSHROOM, 2, -1);
		IZombiePlacePlants(SEED_PEASHOOTER, 8, -1);
		IZombiePlacePlants(SEED_SQUASH, 2, -1);
		IZombiePlacePlants(SEED_POTATOMINE, 2, -1);
		IZombiePlacePlants(SEED_SUNFLOWER, 8, -1);
	}
	else if (mApp->mGameMode == GAMEMODE_PUZZLE_I_ZOMBIE_9)
	{
		IZombiePlacePlantInSquare(SEED_TALLNUT, 5, 1);
		IZombiePlacePlantInSquare(SEED_TORCHWOOD, 5, 3);

		IZombiePlacePlants(SEED_POTATOMINE, 4, 0);
		IZombiePlacePlants(SEED_SUNFLOWER, 2, 0);
		IZombiePlacePlants(SEED_SUNFLOWER, 2, 1);
		IZombiePlacePlants(SEED_THREEPEATER, 1, 1);
		IZombiePlacePlants(SEED_SNOWPEA, 1, 1);
		IZombiePlacePlants(SEED_SPLITPEA, 1, 1);
		IZombiePlacePlants(SEED_CHOMPER, 3, 2);
		IZombiePlacePlants(SEED_SUNFLOWER, 2, 2);
		IZombiePlacePlants(SEED_SQUASH, 1, 2);
		IZombiePlacePlants(SEED_PEASHOOTER, 3, 3);
		IZombiePlacePlants(SEED_SUNFLOWER, 2, 3);
		IZombiePlacePlants(SEED_SUNFLOWER, 1, 4);
		IZombiePlacePlants(SEED_FUMESHROOM, 1, 4);
		IZombiePlacePlants(SEED_SCAREDYSHROOM, 1, 4);
		IZombiePlacePlants(SEED_STARFRUIT, 1, 4);
		IZombiePlacePlants(SEED_SPLITPEA, 1, 4);
		IZombiePlacePlants(SEED_MAGNETSHROOM, 1, 4);
	}
	else if (mApp->mGameMode == GAMEMODE_PUZZLE_I_ZOMBIE_ENDLESS)
	{
		int aFormationHit = RandRangeInt(0, 4);


		int aMaxPuffshrooms = ClampInt(3 + mSurvivalStage / 2, 2, 6);
		int aMinPuffshrooms = ClampInt(2 + mSurvivalStage / 3, 2, 4);
		int aPuffshroomCount = RandRangeInt(aMinPuffshrooms, aMaxPuffshrooms);
		if (mSurvivalStage == 0)
		{
			aPuffshroomCount = 0;
		}
		else if (mSurvivalStage == 1)
		{
			aPuffshroomCount = 1;
		}
		else if (mSurvivalStage >= 10)
		{
			aMaxPuffshrooms = ClampInt(3 + mSurvivalStage / 2, 2, 7);
			aMinPuffshrooms = ClampInt(2 + mSurvivalStage / 3, 2, 5);
			aPuffshroomCount = RandRangeInt(aMinPuffshrooms, aMaxPuffshrooms);
		}
		int aSunflowerCount = 8 - aPuffshroomCount;

		IZombiePlacePlants(SEED_SUNFLOWER, aSunflowerCount, -1);
		IZombiePlacePlants(SEED_PUFFSHROOM, aPuffshroomCount, -1);

		if (aFormationHit == 0 && mSurvivalStage >= 1)
		{
			int aFormationType = RandRangeInt(0, 4);  // 说明见档尾（Challenge::IZombieInitLevel #3）
			if (aFormationType == 0)  // 输出阵
			{
				IZombiePlacePlants(SEED_SNOWPEA, 9, -1);
				IZombiePlacePlants(SEED_SPLITPEA, 4, -1);
				IZombiePlacePlants(SEED_REPEATER, 4, -1);
			}
			else if (aFormationType == 1)  // 爆炸阵
			{
				IZombiePlacePlants(SEED_POTATOMINE, 9, -1);
				IZombiePlacePlants(SEED_CHOMPER, 8, -1);
			}
			else if (aFormationType == 2)  // 倾斜阵
			{
				IZombiePlacePlants(SEED_SPIKEWEED, 9, -1);
				IZombiePlacePlants(SEED_STARFRUIT, 8, -1);
			}
			else if (aFormationType == 3)  // 穿刺阵
			{
				IZombiePlacePlants(SEED_FUMESHROOM, 9, -1);
				IZombiePlacePlants(SEED_MAGNETSHROOM, 8, -1);
			}
			else  // 回复阵
			{
				IZombiePlacePlants(SEED_SCAREDYSHROOM, 12, -1);
				IZombiePlacePlants(SEED_SUNFLOWER, 5, -1);
			}
		}
		else
		{
			int aFormationType = RandRangeInt(0, 5);  // [1051] 原为 switch (RandRangeInt(0, 5))；原版没有跳转表，是照源码顺序逐个比较的 if 链。随机数只取一次（42B0DC mov eax,6; call 5AF400，之后 test eax,eax / cmp eax,1 / cmp eax,2 / cmp eax,3 / cmp eax,4 比的是同一个 eax）

			if (aFormationType == 0 || aFormationType == 1 || aFormationType == 2)
			{

				// 综合阵
				IZombiePlacePlants(SEED_WALLNUT, 1, -1);
				IZombiePlacePlants(SEED_TORCHWOOD, 1, -1);
				IZombiePlacePlants(SEED_POTATOMINE, 1, -1);
				IZombiePlacePlants(SEED_CHOMPER, 2, -1);
				IZombiePlacePlants(SEED_PEASHOOTER, 1, -1);
				IZombiePlacePlants(SEED_SPLITPEA, 1, -1);
				IZombiePlacePlants(SEED_KERNELPULT, 1, -1);
				IZombiePlacePlants(SEED_THREEPEATER, 1, -1);
				IZombiePlacePlants(SEED_SNOWPEA, 1, -1);
				IZombiePlacePlants(SEED_SQUASH, 1, -1);
				IZombiePlacePlants(SEED_FUMESHROOM, 1, -1);
				IZombiePlacePlants(SEED_UMBRELLA, 1, -1);
				IZombiePlacePlants(SEED_STARFRUIT, 1, -1);
				IZombiePlacePlants(SEED_MAGNETSHROOM, 1, -1);
				IZombiePlacePlants(SEED_SPIKEWEED, 2, -1);
			}
			else if (aFormationType == 3 || aFormationType == 4)
			{

				// 控制阵
				IZombiePlacePlants(SEED_TORCHWOOD, 1, -1);
				IZombiePlacePlants(SEED_SPLITPEA, 3, -1);
				IZombiePlacePlants(SEED_REPEATER, 1, -1);
				IZombiePlacePlants(SEED_KERNELPULT, 3, -1);
				IZombiePlacePlants(SEED_THREEPEATER, 1, -1);
				IZombiePlacePlants(SEED_SNOWPEA, 3, -1);
				IZombiePlacePlants(SEED_UMBRELLA, 1, -1);
				IZombiePlacePlants(SEED_MAGNETSHROOM, 1, -1);
				IZombiePlacePlants(SEED_SPIKEWEED, 3, -1);
			}
			else
			{
				// 即死阵
				IZombiePlacePlants(SEED_POTATOMINE, 4, -1);
				IZombiePlacePlants(SEED_CHOMPER, 3, -1);
				IZombiePlacePlants(SEED_SQUASH, 3, -1);
				IZombiePlacePlants(SEED_FUMESHROOM, 4, -1);
				IZombiePlacePlants(SEED_SPIKEWEED, 3, -1);
			}
		}
	}
	mBoard->mBonusLawnMowersRemaining = 0;  // 上游在这前面有 else { TOD_ASSERT(); }；说明见档尾（Challenge::IZombieInitLevel）
}

void Challenge::IZombieStart()  //0x42B290
{
	mBoard->DisplayAdvice("[ADVICE_I_ZOMBIE_EAT_ALL_BRAINS]", MESSAGE_STYLE_HINT_FAST, ADVICE_I_ZOMBIE_EAT_ALL_BRAINS);
}

void Challenge::IZombieUpdate()  //0x42B340  // 名字照测试版 PDB：aSunMoney→aSunAvailable
{
	// [1051] 原版把场上所有阳光的面额都算进去（不论是否已点击），原为 + CountSunBeingCollected()
	int aSunAvailable = mBoard->mSunMoney;
	for (Coin* aCoin = NULL; mBoard->IterateCoins(aCoin); )
	{
		if (aCoin->IsSun())
		{
			aSunAvailable += aCoin->GetSunValue();
		}
	}

	for (Zombie* aZombie = NULL; mBoard->IterateZombies(aZombie); )
	{
		if (!aZombie->IsDeadOrDying() && aZombie->mZombiePhase != PHASE_POLEVAULTER_IN_VAULT && !aZombie->mIsEating && aZombie->mJustGotShotCounter < -500)
		{
			aZombie->PickRandomSpeed();
		}
	}

	// [1051] 原为 int。原版 42B49F mov bl,1：bool
	bool anActive = false;
	for (Plant* aPlant = NULL; mBoard->IteratePlants(aPlant); )
	{
		PlantState aState = aPlant->mState;
		if (aState == STATE_SQUASH_FALLING || aState == STATE_SQUASH_DONE_FALLING || aState == STATE_CHOMPER_BITING || aState == STATE_CHOMPER_BITING_GOT_ONE)
		{
			anActive = true;
			break;  // [1051] 原版 42B459 je 42B46D：找到就设旗标并离开循环（mov bl,1 在循环外，42B46B jmp 跳过它）
		}
	}
	for (TodParticleSystem* aParticle = NULL; mBoard->IterateParticles(aParticle); )
	{
		if (aParticle->mEffectType == PARTICLE_POTATO_MINE)
		{
			anActive = true;
			break;  // [1051] 原版 42B48C je 42B49F：同上
		}
	}

	// [1051] 原版 42B4A1 mov ecx,[ebp] / 42B4A4 mov edx,[ecx+768h]：这一处经由 mApp->mBoard 读 mZombies.mSize
	if (mApp->mBoard->mZombies.mSize == 0 && aSunAvailable < 50 && !mBoard->HasLevelAwardDropped() && !anActive)
	{
		for (Coin* aCoin = NULL; mBoard->IterateCoins(aCoin); )
		{
			if (aCoin->IsMoney())
			{
				aCoin->Die();
			}
		}

		mBoard->ZombiesWon(NULL);
	}
}




























//0x42B530
bool Challenge::IsZombieSeedType(SeedType theSeedType)
{
	// [1051] 原版只认 60~74，不含水族馆的两种（58、59）
	if (
		theSeedType == SEED_ZOMBIE_NORMAL ||
		theSeedType == SEED_ZOMBIE_TRAFFIC_CONE ||
		theSeedType == SEED_ZOMBIE_POLEVAULTER ||
		theSeedType == SEED_ZOMBIE_PAIL ||
		theSeedType == SEED_ZOMBIE_LADDER ||
		theSeedType == SEED_ZOMBIE_DIGGER ||
		theSeedType == SEED_ZOMBIE_BUNGEE ||
		theSeedType == SEED_ZOMBIE_FOOTBALL ||
		theSeedType == SEED_ZOMBIE_BALLOON ||
		theSeedType == SEED_ZOMBIE_SCREEN_DOOR ||
		theSeedType == SEED_ZOMBONI ||
		theSeedType == SEED_ZOMBIE_POGO ||
		theSeedType == SEED_ZOMBIE_DANCER ||
		theSeedType == SEED_ZOMBIE_GARGANTUAR ||
		theSeedType == SEED_ZOMBIE_IMP)
	{
		return true;
	}


	return false;

}

void Challenge::IZombieSetPlantFilterEffect(Plant* thePlant, FilterEffect theFilterEffect)  //0x42B590
{
	Reanimation* aBodyReanim = mApp->ReanimationTryToGet(thePlant->mBodyReanimID);
	Reanimation* aHeadReanim = mApp->ReanimationTryToGet(thePlant->mHeadReanimID);
	Reanimation* aHeadReanim2 = mApp->ReanimationTryToGet(thePlant->mHeadReanimID2);
	Reanimation* aHeadReanim3 = mApp->ReanimationTryToGet(thePlant->mHeadReanimID3);
	if (aBodyReanim)	aBodyReanim->mFilterEffect = theFilterEffect;
	if (aHeadReanim)	aHeadReanim->mFilterEffect = theFilterEffect;
	if (aHeadReanim2)	aHeadReanim2->mFilterEffect = theFilterEffect;
	if (aHeadReanim3)	aHeadReanim3->mFilterEffect = theFilterEffect;
}













//0x42B690
void Challenge::IZombieDrawPlant(Graphics* g, Plant* thePlant)
{
	Reanimation* aReanim = mApp->ReanimationTryToGet(thePlant->mBodyReanimID);
	if (!aReanim)
	{
		return;
	}

	IZombieSetPlantFilterEffect(thePlant, FILTER_EFFECT_WHITE);
	float aOffsetX = g->mTransX, aOffsetY = g->mTransY;  // [1051] 上游写在 SetColorizeImages 之后。原版 42B6DF、42B6E8 先读 mTransX／mTransY，42B6F1 才 call SetColorizeImages


	g->SetColorizeImages(true);

	g->mTransX = aOffsetX + 4;
	g->mTransY = aOffsetY + 4;
	g->SetColor(Color(122, 86, 58));
	aReanim->DrawRenderGroup(g, 0);

	g->mTransX = aOffsetX + 2;
	g->mTransY = aOffsetY + 2;
	g->SetColor(Color(171, 135, 107));
	aReanim->DrawRenderGroup(g, 0);











	g->mTransX = aOffsetX - 2;
	g->mTransY = aOffsetY - 2;
	g->SetColor(Color(171, 135, 107));
	aReanim->DrawRenderGroup(g, 0);

	g->mTransX = aOffsetX;
	g->mTransY = aOffsetY;
	g->SetColor(Color(255, 201, 160));

	IZombieSetPlantFilterEffect(thePlant, FILTER_EFFECT_NONE);

	aReanim->DrawRenderGroup(g, 0);









	IZombieSetPlantFilterEffect(thePlant, FILTER_EFFECT_NONE);
	g->SetDrawMode(Graphics::DRAWMODE_NORMAL);
	g->SetColorizeImages(false);
}

GridItem* Challenge::IZombieGetBrainTarget(Zombie* theZombie)  //0x42B810
{
	if (theZombie->mZombieType == ZOMBIE_BUNGEE)  // [1051] 原为两个条件用 || 连在一个 if 里。原版各自返回（42B81C jne 42B829 / 42B81E xor eax,eax / … / ret 4；42B832 jne 42B81E）
	{
		return NULL;
	}

	if (theZombie->IsWalkingBackwards())
	{
		return NULL;
	}

	Rect aZombieRect = theZombie->GetZombieAttackRect();

	if (theZombie->mZombiePhase == PHASE_POLEVAULTER_PRE_VAULT)
	{

		aZombieRect = Rect(50 + theZombie->mX, 0, 20, 115);
	}

	if (theZombie->mZombieType == ZOMBIE_BALLOON)
	{
		aZombieRect.mX += 15;  // [1051] 原为 25
	}

	if (aZombieRect.mX > 20)
	{
		return NULL;
	}

	GridItem* aBrain = mBoard->GetGridItemAt(GRIDITEM_IZOMBIE_BRAIN, 0, theZombie->mRow);
	// [1051] 原为 (aBrain && 没被踩扁) ? aBrain : NULL。原版判空自己一个 if（42B88A test ecx,ecx / je 42B81E），
	if (aBrain == NULL)  //        状态那一项是无分支的（42B88E mov eax,[ecx+0Ch] / sub eax,1Dh / neg eax / sbb eax,eax / and eax,ecx）
	{
		return NULL;
	}

	return aBrain->mGridItemState != GRIDITEM_STATE_BRAIN_SQUISHED ? aBrain : NULL;





}

void Challenge::IZombieScoreBrain(GridItem* theBrain)  //0x42B8B0
{
	mBoard->mChallenge->mChallengeScore++;
	mBoard->mProgressMeterWidth = TodAnimateCurve(0, IZOMBIE_WINNING_SCORE, mBoard->mChallenge->mChallengeScore, 0, PROGRESS_METER_COUNTER, CURVE_LINEAR);

	if (mBoard->mChallenge->mChallengeScore == IZOMBIE_WINNING_SCORE)
	{
		if (mApp->IsEndlessIZombie(mApp->mGameMode))
		{
			PuzzlePhaseComplete(0, theBrain->mGridY);
		}
		else
		{
			mBoard->mChallenge->SpawnLevelAward(0, theBrain->mGridY);
		}
	}

	if (mBoard->mChallenge->mChallengeScore != IZOMBIE_WINNING_SCORE || !PuzzleIsAwardStage())
	{
		mBoard->DropLootPiece(theBrain->mPosX + 40, theBrain->mPosY - 50, 12);
	}
}
bool Challenge::IZombieEatBrain(Zombie* theZombie)  //0x42B970
{
	GridItem* aBrain = IZombieGetBrainTarget(theZombie);
	if (aBrain == NULL)
		return false;

	theZombie->StartEating();
	aBrain->mGridItemCounter--;
	if (aBrain->mGridItemCounter <= 0)
	{
		mApp->PlaySample(Sexy::SOUND_GULP);
		aBrain->GridItemDie();
		IZombieScoreBrain(aBrain);
	}
	return true;
}



//0x42B9D0
void Challenge::IZombiePlantDropRemainingSun(Plant* thePlant)
{
	if (thePlant->mSeedType != SEED_SUNFLOWER)
	{
		return;
	}

	int aSunCount = thePlant->mPlantHealth / 40 + 1;
	for (int i = 0; i < aSunCount; i++)
	{
		mBoard->AddCoin(thePlant->mX + 5 * i, thePlant->mY, COIN_SUN, COIN_MOTION_FROM_PLANT);
	}
}

void Challenge::IZombieSquishBrain(GridItem* theBrain)  //0x42BA30
{
	theBrain->mRenderOrder = Board::MakeRenderOrder(RENDER_LAYER_GRAVE_STONE, theBrain->mGridY, 0);
	theBrain->mGridItemState = GRIDITEM_STATE_BRAIN_SQUISHED;
	theBrain->mGridItemCounter = 500;
	theBrain->mApp->PlayFoley(FOLEY_SQUISH);
	IZombieScoreBrain(theBrain);
}

int Challenge::SquirrelCountUncaught()  //0x42BAC0
{
	int aCount = 0;

	for (GridItem* aGridItem = NULL; mBoard->IterateGridItems(aGridItem); )
	{
		if (aGridItem->mGridItemType != GRIDITEM_SQUIRREL)
		{
			continue;
		}

		if (aGridItem->mGridItemState == GRIDITEM_STATE_SQUIRREL_CAUGHT ||
			aGridItem->mGridItemState == GRIDITEM_STATE_SQUIRREL_ZOMBIE)
		{
			continue;
		}

		aCount++;
	}

	return aCount;
}

void Challenge::SquirrelStart()  //0x42BB10
{
	int aPicksCount = 0;
	TodWeightedGridArray aPicks[GRIDSIZEX * MAX_GRIDSIZEY];  // [1051] 原为 aPicks[MAX_GRID_SIZE_X * (MAX_GRID_SIZE_Y - 1)]（45 个）。原版 42BB10 sub esp,28Ch，比 45 个多出 6Ch（9 个元素），是 54 个。只用前 45 个，结果相同
	for (int aCol = 0; aCol < GRIDSIZEX; aCol++)
	{
		for (int aRow = 0; aRow < MAX_GRIDSIZEY - 1; aRow++)
		{
			aPicks[aPicksCount].mX = aCol;
			aPicks[aPicksCount].mY = aRow;
			aPicks[aPicksCount].mWeight = 1;
			aPicksCount++;
		}
	}

	for (int i = 0; i < NUM_SQUIRRELS; i++)  // [1051] 原为 for (int aCount = MAX_SQUIRRELS; aCount > 0; aCount--)（test ebx,ebx / jg）。原版 42BB54 mov ebx,7、42BBF6 sub ebx,1 / jne， 之后 42BC02 lea ecx,[ebx+2Dh]（ebx 已知为 0），是计数向上、编译器倒过来的循环。次数相同
	{
		TodWeightedGridArray* aGrid = TodPickFromWeightedGridArray(aPicks, aPicksCount);  // [1051] 原为 TodPickFromWeightedGridArray(aPicks, 45)（下面最后一只同）。原版 42BB70、42BC30 内联的加总循环没有展开；写常数 45 时编出来展开成 9×5，所以传 aPicksCount（值同为 45）
		aGrid->mWeight = 0;

		GridItem* aSquirrel = mBoard->mGridItems.DataArrayAlloc();
		aSquirrel->mGridItemType = GRIDITEM_SQUIRREL;
		aSquirrel->mGridX = aGrid->mX;
		aSquirrel->mGridY = aGrid->mY;
		aSquirrel->mGridItemState = GRIDITEM_STATE_SQUIRREL_WAITING;  // [1051] 上游写在 mGridX 之前。原版 42BBD6 mov [esi+0Ch],6 在 mGridY（42BBD3）之后
		aSquirrel->mGridItemCounter = RandRangeInt(100, 500);
		aSquirrel->mRenderOrder = mBoard->MakeRenderOrder(RENDER_LAYER_GRAVE_STONE, aSquirrel->mGridY, 1);
	}

	for (int i = 0; i < aPicksCount; i++)
	{
		if (aPicks[i].mX < 4)
		{

			aPicks[i].mWeight = 0;
		}
	}

	TodWeightedGridArray* aGrid = TodPickFromWeightedGridArray(aPicks, aPicksCount);

	GridItem* aSquirrel = mBoard->mGridItems.DataArrayAlloc();
	aSquirrel->mGridItemType = GRIDITEM_SQUIRREL;
	aSquirrel->mGridX = aGrid->mX;
	aSquirrel->mGridY = aGrid->mY;
	aSquirrel->mGridItemState = GRIDITEM_STATE_SQUIRREL_ZOMBIE;  // [1051] 上游写在 mGridX 之前。原版 42BC9B mov [eax+0Ch],0Dh 在 mGridY（42BC98）之后
	aSquirrel->mRenderOrder = Board::MakeRenderOrder(RENDER_LAYER_GRAVE_STONE, aSquirrel->mGridY, 1);  // [1051] 原为 aGrid->mY。原版 42BC89 mov edx,ecx 沿用刚存入 mGridY 的值（不重读 aGrid），和上面循环里一样是 aSquirrel->mGridY
}

void Challenge::SquirrelChew(GridItem* theSquirrel)  //0x42BCB0
{
	theSquirrel->mGridItemCounter = RandRangeInt(100, 500);

	Plant* aPlant = mBoard->GetTopPlantAt(theSquirrel->mGridX, theSquirrel->mGridY, TOPPLANT_EATING_ORDER);
	if (!aPlant)
	{
		return;
	}

	float aPosX = mBoard->GridToPixelX(theSquirrel->mGridX, theSquirrel->mGridY);
	float aPosY = mBoard->GridToPixelY(theSquirrel->mGridX, theSquirrel->mGridY);

	mApp->AddTodParticle(aPosX + 40, aPosY + 40, aPlant->mRenderOrder + 1, PARTICLE_WALLNUT_EAT_SMALL);
	aPlant->mBeghouledFlashCountdown = max(aPlant->mBeghouledFlashCountdown, 25);  // 说明见档尾（Challenge::SquirrelChew）
}
void Challenge::SquirrelPeek(GridItem* theSquirrel)
{
	theSquirrel->mGridItemCounter = 50;
	theSquirrel->mGridItemState = GRIDITEM_STATE_SQUIRREL_PEEKING;
}
void Challenge::SquirrelFound(GridItem* theSquirrel)  //0x42BE10
{
	if (theSquirrel->mGridItemState == GRIDITEM_STATE_SQUIRREL_ZOMBIE)
	{
		Zombie* aZombie = mBoard->AddZombieInRow(ZOMBIE_NORMAL, theSquirrel->mGridY, 0);
		aZombie->mPosX = mBoard->GridToPixelX(theSquirrel->mGridX, theSquirrel->mGridY);
		theSquirrel->GridItemDie();
		mBoard->DisplayAdvice("[ADVICE_SQUIRREL_ZOMBIE]", MESSAGE_STYLE_HINT_FAST, ADVICE_NONE);
	}
	else
	{
		TodWeightedGridArray aPicks[4];

		int aPickCount = 0;

		for (int i = 0; i < 4; i++)
		{
			int aGridX = theSquirrel->mGridX;
			int aGridY = theSquirrel->mGridY;

			switch (i)
			{
			case 0: aGridX--; break;
			case 1: aGridX++; break;
			case 2: aGridY--; break;
			case 3: aGridY++; break;
			}

			GridItem* aSquirrel = mBoard->GetSquirrelAt(aGridX, aGridY);  // 原为 GetGridItemAt(GRIDITEM_SQUIRREL, …)。测试版 42AA60 这里 call Board::GetSquirrelAt

			if (aSquirrel == NULL)
			{



				Plant* aPlant = mBoard->GetTopPlantAt(aGridX, aGridY, TOPPLANT_EATING_ORDER);
				if (aPlant)
				{
					aPicks[aPickCount].mX = aGridX;
					aPicks[aPickCount].mY = aGridY;



					aPicks[aPickCount].mWeight = 1;
					aPickCount++;
				}
			}
		}
		if (aPickCount > 0)
		{
			TodWeightedGridArray* aGrid = TodPickFromWeightedGridArray(aPicks, aPickCount);

			if (aGrid->mX < theSquirrel->mGridX)  // [1051] 原为 if (aGrid->mX != theSquirrel->mGridX) { 状态 = aGrid->mX < mGridX ? LEFT : RIGHT; } else …。 原版 42C04A～42C059 cmp / jge / 写 0Ah / jmp / jle / 写 0Bh（小于、大于各一支，相等才看 Y）
			{
				theSquirrel->mGridItemState = GRIDITEM_STATE_SQUIRREL_RUNNING_LEFT;
			}
			else if (aGrid->mX > theSquirrel->mGridX)
			{
				theSquirrel->mGridItemState = GRIDITEM_STATE_SQUIRREL_RUNNING_RIGHT;
			}
			else
			{
				theSquirrel->mGridItemState = aGrid->mY < theSquirrel->mGridY ?
					GRIDITEM_STATE_SQUIRREL_RUNNING_UP : GRIDITEM_STATE_SQUIRREL_RUNNING_DOWN;
			}







			theSquirrel->mGridItemCounter = 50;
			theSquirrel->mGridX = aGrid->mX;
			theSquirrel->mGridY = aGrid->mY;
			theSquirrel->mRenderOrder = Board::MakeRenderOrder(RENDER_LAYER_GRAVE_STONE, theSquirrel->mGridY, 1);  // [1051] 原为 MakeRenderOrder(…, aGrid->mY, 1)。原版 42C07F 只读一次 aGrid->mY，写进 mGridY 之后直接沿用（读的是刚写的 theSquirrel->mGridY）
		}
		else
		{
			theSquirrel->mGridItemState = GRIDITEM_STATE_SQUIRREL_CAUGHT;
			theSquirrel->mGridItemCounter = 100;


			int aSquirrelsRemaining = SquirrelCountUncaught();
			// [1051] 原为 if (aSquirrelsRemaining) { 提示 } else { ClearAdvice; SpawnLevelAward }。原版 42C0C5 jne 42C12D，等于 0 的那一支排在前面
			if (aSquirrelsRemaining == 0)
			{
				mBoard->ClearAdvice(ADVICE_NONE);
				SpawnLevelAward(theSquirrel->mGridX, theSquirrel->mGridY);
			}
			else
			{
				SexyString aMessage = mApp->Pluralize(aSquirrelsRemaining, _S("[ADVICE_SQUIRRELS_ONE_LEFT]"), _S("[ADVICE_SQUIRRELS_LEFT]"));
				mBoard->DisplayAdvice(aMessage, MESSAGE_STYLE_HINT_FAST, ADVICE_NONE);
			}
		}
	}
}
void Challenge::SquirrelUpdateOne(GridItem* theSquirrel)  //0x42C1B0
{
	if (theSquirrel->mGridItemCounter > 0)
	{
		theSquirrel->mGridItemCounter--;
	}

	GridItemState& aState = theSquirrel->mGridItemState;
	if (aState == GRIDITEM_STATE_SQUIRREL_WAITING || aState == GRIDITEM_STATE_SQUIRREL_ZOMBIE)
	{
		Plant* aPlant = mBoard->GetTopPlantAt(theSquirrel->mGridX, theSquirrel->mGridY, TOPPLANT_EATING_ORDER);
		if (!aPlant)
		{
			SquirrelFound(theSquirrel);
		}

		if (theSquirrel->mGridItemCounter == 0)
		{
			if (RandRangeInt(0, 1) && aState != GRIDITEM_STATE_SQUIRREL_ZOMBIE)
			{






				SquirrelPeek(theSquirrel);
			}
			else
			{
				SquirrelChew(theSquirrel);
			}
		}
	}


	// [1051] 原为 aState >= PEEKING && aState <= RUNNING_RIGHT；原版五个状态逐个比较（42C26A 起）
	if (aState == GRIDITEM_STATE_SQUIRREL_PEEKING || aState == GRIDITEM_STATE_SQUIRREL_RUNNING_UP || aState == GRIDITEM_STATE_SQUIRREL_RUNNING_DOWN || aState == GRIDITEM_STATE_SQUIRREL_RUNNING_LEFT || aState == GRIDITEM_STATE_SQUIRREL_RUNNING_RIGHT)
	{
		if (theSquirrel->mGridItemCounter == 0)
		{
			aState = GRIDITEM_STATE_SQUIRREL_WAITING;
			theSquirrel->mGridItemCounter = RandRangeInt(100, 500);
		}
	}

	if (aState == GRIDITEM_STATE_SQUIRREL_CAUGHT)
	{
		if (theSquirrel->mGridItemCounter == 0)
		{
			theSquirrel->GridItemDie();
		}
	}
}
void Challenge::SquirrelUpdate()  //0x42C2C0  // 名字照测试版 PDB：aGridItem→aSquirrel
{
	for (GridItem* aSquirrel = NULL; mBoard->IterateGridItems(aSquirrel); )  // [1051] 原为 GridItem* aGridItem;（没有初始化）
	{
		if (aSquirrel->mGridItemType == GRIDITEM_SQUIRREL)
		{



			SquirrelUpdateOne(aSquirrel);
		}
	}
	mChallengeScore = NUM_SQUIRRELS - SquirrelCountUncaught();
	mBoard->mProgressMeterWidth = TodAnimateCurve(0, NUM_SQUIRRELS, mChallengeScore, 0, PROGRESS_METER_COUNTER, CURVE_LINEAR);
}
void Challenge::UpdateRain()  //0x42C340
{
	mRainCounter--;

	if (mRainCounter < 0 && !mBoard->mCutScene->IsBeforePreloading())
	{








		float aPosX = RandRangeFloat(40.0f, 740.0f);
		float aPosY = RandRangeFloat(90.0f, 240.0f);
		Reanimation* aSplashReanim = mApp->AddReanimation(aPosX, aPosY, RENDER_LAYER_GROUND, REANIM_RAIN_SPLASH);
		int anAlpha = RandRangeInt(100, 200);  // [1051] 原为 RandRangeInt 写在 Color(…) 的引数里、缩放在设颜色之后。原版 42C3D7 Rand、42C3EB RandRangeFloat、42C40E Color（三组都是）
		float aScale = RandRangeFloat(0.7f, 1.2f);
		aSplashReanim->mColorOverride = Color(255, 255, 255, anAlpha);
		aSplashReanim->OverrideScale(aScale, aScale);


		aPosX = RandRangeFloat(40.0f, 740.0f);
		aPosY = RandRangeFloat(290.0f, 410.0f);
		Reanimation* aCircleReanim = mApp->AddReanimation(aPosX, aPosY, RENDER_LAYER_GROUND, REANIM_RAIN_CIRCLE);  // [1051] 原版设定的是各自新建的动画（原为三次都写 aSplashReanim）
		anAlpha = RandRangeInt(50, 150);
		aScale = RandRangeFloat(0.7f, 1.1f);
		aCircleReanim->mColorOverride = Color(255, 255, 255, anAlpha);
		aCircleReanim->OverrideScale(aScale, aScale);


		aPosX = RandRangeFloat(40.0f, 740.0f);
		aPosY = RandRangeFloat(450.0f, 580.0f);
		Reanimation* aRainReanim = mApp->AddReanimation(aPosX, aPosY, RENDER_LAYER_GROUND, REANIM_RAIN_SPLASH);
		anAlpha = RandRangeInt(100, 200);
		aScale = RandRangeFloat(0.7f, 1.2f);
		aRainReanim->mColorOverride = Color(255, 255, 255, anAlpha);  // [1051]
		aRainReanim->OverrideScale(aScale, aScale);

		mRainCounter = RandRangeInt(10, 20);
	}
}
void Challenge::LastStandUpate()  //0x42C5C0
{


	if (mBoard->mNextSurvivalStageCounter == 0 && mChallengeState == STATECHALLENGE_NORMAL && mBoard->mStoreButton->mBtnNoDraw)
	{
		if (mSurvivalStage == 0)  // 说明见档尾（Challenge::LastStandUpate）
		{
			mBoard->mStoreButton->mBtnNoDraw = false;
			mBoard->mStoreButton->mDisabled = false;
			mBoard->mStoreButton->SetLabel("[START_ONSLAUGHT]");
			mBoard->mStoreButton->Resize(300, 559, 210, 46);
		}
		else
		{
			mBoard->mStoreButton->mBtnNoDraw = false;
			mBoard->mStoreButton->mDisabled = false;
			mBoard->mStoreButton->SetLabel("[CONTINUE_ONSLAUGHT]");
			mBoard->mStoreButton->Resize(270, 559, 257, 46);
		}
	}


	if (mChallengeState == STATECHALLENGE_LAST_STAND_ONSLAUGHT && mApp->mGameScene == SCENE_PLAYING)
	{
		mChallengeStateCounter++;
	}
}
void Challenge::LastStandCompletedStage()  //0x42C6F0
{
	mApp->PlaySample(Sexy::SOUND_HUGE_WAVE);
	mChallengeState = STATECHALLENGE_NORMAL;
	mBoard->mSeedBank->RefreshAllPackets();

	for (Plant* aPlant = NULL; mBoard->IteratePlants(aPlant); )
	{
		// [1051] 上游把四种状态写在同一个 if 里。原版是三个各自独立的 if，每个都有自己的一份 min（42C755 cmp [eax+3Ch],0Dh … 42C76B mov [eax+54h],ecx；
		//        42C76E cmp [eax+3Ch],edi（23h）… 42C783；42C786 mov ecx,[eax+3Ch] / cmp ecx,1Ah / cmp ecx,1Bh … 42C7A3）
		if (aPlant->mState == STATE_CHOMPER_DIGESTING)
		{
			aPlant->mStateCountdown = min(aPlant->mStateCountdown, 200);
		}
		if (aPlant->mState == STATE_COBCANNON_ARMING)
		{
			aPlant->mStateCountdown = min(aPlant->mStateCountdown, 200);
		}
		if (aPlant->mState == STATE_MAGNETSHROOM_SUCKING || aPlant->mState == STATE_MAGNETSHROOM_CHARGING)
		{
			aPlant->mStateCountdown = min(aPlant->mStateCountdown, 200);
		}
	}

	SexyString aFlagStr = mApp->Pluralize(mBoard->GetSurvivalFlagsCompleted(), _S("[ONE_FLAG]"), _S("[COUNT_FLAGS]"));
	SexyString aMsg = TodReplaceString(_S("[SUCCESSFULLY_DEFENDED]"), _S("{FLAGS}"), aFlagStr);
	mBoard->DisplayAdvice(aMsg, MESSAGE_STYLE_BIG_MIDDLE_FAST, ADVICE_NONE);

	mSurvivalStage++;
	mBoard->mLevelComplete = false;
	mBoard->InitZombieWaves();
}
//0x42C9B0
void Challenge::WhackAZombieUpdate()
{
	if (mBoard->mSunMoney > 0 && mBoard->mTutorialState == TUTORIAL_OFF)
	{
		mBoard->SetTutorialState(TUTORIAL_WHACK_A_ZOMBIE_BEFORE_PICK_SEED);
		mBoard->mTutorialTimer = 1500;
	}

	if (mBoard->mTutorialState == TUTORIAL_WHACK_A_ZOMBIE_BEFORE_PICK_SEED && mBoard->mTutorialTimer == 0)
	{
		mBoard->SetTutorialState(TUTORIAL_WHACK_A_ZOMBIE_PICK_SEED);
		mBoard->mTutorialTimer = 400;
	}


	if (mBoard->mTutorialState == TUTORIAL_WHACK_A_ZOMBIE_PICK_SEED && mBoard->mTutorialTimer == 0)
	{
		mBoard->SetTutorialState(TUTORIAL_WHACK_A_ZOMBIE_COMPLETED);
	}
}
bool Challenge::TreeOfWisdomMouseOn(int theX, int theY)
{
	bool aMouseOn = false;  // 说明见档尾（Challenge::TreeOfWisdomMouseOn）
	HitResult aHitResult;
	mBoard->MouseHitTest(theX, theY, &aHitResult);
	if ((aHitResult.mObjectType == OBJECT_TYPE_TREE_OF_WISDOM && mBoard->mCursorObject->mCursorType == CURSOR_TYPE_TREE_FOOD))
		aMouseOn = true;
	return aMouseOn;
}








void Challenge::TreeOfWisdomDraw(Graphics* g)  //0x42CA30  // 名字照测试版 PDB：aMouseOn→aHighlighted、aText→aWisdomText、aStrHeight→aHeight、aStrWidth→aWidth、aSizeStr→aHeightText、aHeight→aTreeSize
{
	bool aHighlighted = false; int aMouseX = mApp->mWidgetManager->mLastMouseX - mBoard->mX; int aMouseY = mApp->mWidgetManager->mLastMouseY - mBoard->mY;  // [1051] 原为 int。原版 42CA7D 存成一个位元组。原为一句（两个引数直接写在呼叫里）。原版 42CA60 先载入 mLastMouseX、42CA69 才载入 mLastMouseY（测试版 42B149 第 6280／6281 行相同）
	HitResult aHitResult;
	mBoard->MouseHitTest(aMouseX, aMouseY, &aHitResult);
	if (aHitResult.mObjectType == OBJECT_TYPE_TREE_OF_WISDOM && mBoard->mCursorObject->mCursorType == CURSOR_TYPE_TREE_FOOD)
	{
		aHighlighted = true;
	}

	Reanimation* aReanimTree = mApp->ReanimationGet(mReanimChallenge);
	aReanimTree->mEnableExtraAdditiveDraw = false;  // [1051] 上游这个函数里写的都是 mExtraOverlayColor／mEnableExtraOverlayDraw；原版写的是 Additive 那一组
	aReanimTree->DrawRenderGroup(g, RENDER_GROUP_TREE_BACKGROUND);  // 绘制背景  [1051] 原为群组 0
	for (int i = 0; i < NUM_TREE_CLOUDS; i++)
	{
		// 原为 ->DrawRenderGroup(g, 0)。测试版 42B120 第 6297 行呼叫 Reanimation::Draw（42B1C5，Draw 就是 DrawRenderGroup(g, RENDER_GROUP_NORMAL)）
		Reanimation* aReanimCloud = mApp->ReanimationGet(mReanimCloud[i]);
		aReanimCloud->Draw(g);
	}

	int aTreeSize = TreeOfWisdomGetSize();
	if (aHighlighted)
	{
		// [1051] 原为 Color(255, 255, 255, aHeight < 18 ? 128 : 48) 一句（上游的 aHeight 在这里叫 aTreeSize）。原版 42CB32～42CB8C 两支各自建颜色（42CB3D push 80h、42CB65 push 30h）、各自写 mEnableExtraAdditiveDraw
		if (aTreeSize < 18)
		{
			aReanimTree->mExtraAdditiveColor = Color(255, 255, 255, 128);  // [1051]
			aReanimTree->mEnableExtraAdditiveDraw = true;  // [1051]
		}
		else
		{
			aReanimTree->mExtraAdditiveColor = Color(255, 255, 255, 48);  // [1051]
			aReanimTree->mEnableExtraAdditiveDraw = true;  // [1051]
		}
	}
	else
	{
		aReanimTree->mEnableExtraAdditiveDraw = false;  // [1051]
	}
	aReanimTree->DrawRenderGroup(g, RENDER_GROUP_TREE_TRUNK);  // 绘制树干

	aReanimTree->mEnableExtraAdditiveDraw = false;  // [1051]
	aReanimTree->DrawRenderGroup(g, RENDER_GROUP_TREE_GRASS);  // 绘制土地

	if (aHighlighted)
	{
		aReanimTree->mExtraAdditiveColor = Color(255, 255, 255, 32);  // [1051]
		aReanimTree->mEnableExtraAdditiveDraw = true;  // [1051]
	}
	else
	{
		aReanimTree->mEnableExtraAdditiveDraw = false;  // [1051]
	}
	aReanimTree->DrawRenderGroup(g, RENDER_GROUP_TREE_TOP);  // 绘制根部

	if (mChallengeState == STATECHALLENGE_TREE_GIVE_WISDOM || mChallengeState == STATECHALLENGE_TREE_BABBLING)
	{
		int aPosX, aPosY;
		if (aTreeSize < 7)
		{
			aPosX = 400;
			aPosY = 152;
		}
		else if (aTreeSize < 12)
		{
			aPosX = 395;
			aPosY = 60;
		}
		else
		{
			aPosX = 390;
			aPosY = 52;
		}

		g->DrawImage(Sexy::IMAGE_STORE_SPEECHBUBBLE2, aPosX, aPosY);
		SexyString aWisdomText = StrFormat(_S("[TREE_OF_WISDOM_%d]"), mTreeOfWisdomTalkIndex);
		TodDrawStringWrapped(g, aWisdomText, Rect(aPosX + 25, aPosY + 6, 233, 144), Sexy::FONT_BRIANNETOD16, Color::Black, DS_ALIGN_CENTER_VERTICAL_MIDDLE);
	}

	int aCurSize = aTreeSize;
	float aScale = 1.0f;
	if (mChallengeState == STATECHALLENGE_TREE_JUST_GREW)
	{
		if (mChallengeStateCounter > 30)
		{
			aCurSize--;
		}
		aScale = TodAnimateCurveFloat(55, 20, mChallengeStateCounter, 1.0f, 1.2f, CURVE_BOUNCE);
	}
	if (aCurSize >= 50)
	{
		SexyString aHeightText = TodReplaceNumberString(_S("[TREE_OF_WISDOM_HIEGHT]"), _S("{HEIGHT}"), aCurSize);
		float aWidth = Sexy::FONT_HOUSEOFTERROR16->StringWidth(aHeightText) * aScale;
		float aHeight = Sexy::FONT_HOUSEOFTERROR16->mAscent * aScale;

		// 原为 SexyTransform2D aMatrix;。测试版 PDB 的 aMatrix 是 Sexy::SexyMatrix3（42B48F call ??0SexyMatrix3），
		//        TodScaleTransformMatrix 会写满九格，所以不先设成单位矩阵结果相同
		SexyMatrix3 aMatrix;
		TodScaleTransformMatrix(aMatrix, 400.0f - aWidth * 0.5f, 20.0f + aHeight * 0.5f, aScale, aScale);
		TodDrawStringMatrix(g, Sexy::FONT_HOUSEOFTERROR16, aMatrix, aHeightText, Color(255, 255, 255));
	}
}






// 位置照测试版 Challenge.cpp 的行号表：WhackAZombieUpdate 第 6248～6266 行、
//        TreeOfWisdomDraw 第 6277～6393 行、TreeOfWisdomGetSize 第 6396～6400 行、TreeOfWisdomInit 第 6403～6458 行（上游把 TreeOfWisdomGetSize 写在 TreeOfWisdomDraw 之前）。
//        原版没有 TreeOfWisdomGetSize 的本体（全部内联）
int Challenge::TreeOfWisdomGetSize()
{
	int aChallengeIndex = mApp->GetCurrentChallengeIndex();  // 说明见档尾（Challenge::TreeOfWisdomGetSize）

	return mApp->mPlayerInfo->mChallengeRecords[aChallengeIndex];
}

void Challenge::TreeOfWisdomInit()  //0x42CEE0  // 名字照测试版 PDB：aTrackName、aAnimName
{
	ReanimatorEnsureDefinitionLoaded(REANIM_TREE_OF_WISDOM, true);
	Reanimation* aReanimTree = mApp->AddReanimation(0.5f, 0.5f, 0, REANIM_TREE_OF_WISDOM);
	aReanimTree->mIsAttachment = true;
	aReanimTree->AssignRenderGroupToPrefix("bg", RENDER_GROUP_TREE_BACKGROUND);
	aReanimTree->AssignRenderGroupToPrefix("tree", RENDER_GROUP_TREE_TRUNK);
	aReanimTree->AssignRenderGroupToPrefix("grass", RENDER_GROUP_TREE_GRASS);
	aReanimTree->AssignRenderGroupToPrefix("overlay", RENDER_GROUP_TREE_TOP);
	aReanimTree->AssignRenderGroupToPrefix("leaf", RENDER_GROUP_TREE_TOP);
	aReanimTree->AssignRenderGroupToPrefix("bunch", RENDER_GROUP_TREE_TOP);
	aReanimTree->SetTruncateDisappearingFrames(NULL, false);
	mReanimChallenge = mApp->ReanimationGetID(aReanimTree);

	// [1051] 原为 ClampInt(TreeOfWisdomGetSize(), 1, 50) 一句。原版 42CFDE mov ebp,[ecx+4*eax+2Ch] 直接读进变数、42CFE5～42CFF6 就地夹住：先存变数，ClampInt 的结果写回同一个变数
	int aTreeSize = TreeOfWisdomGetSize();
	aTreeSize = ClampInt(aTreeSize, 1, 50);
	// [1051] 原为 StrFormat(…).c_str() 直接写在引数里。原版这个字符串占自己的一格（42D001 lea esi,[esp+38h]），
	//        到函数结尾才析构（42D1BF cmp [esp+48h],10h）：具名区域变数
	std::string aTrackName = StrFormat("anim_grow%d", aTreeSize);
	aReanimTree->PlayReanim(aTrackName.c_str(), REANIM_PLAY_ONCE_AND_HOLD, 0, 18.0f);
	if (aTreeSize == 1 && mApp->mPlayerInfo->mPurchases[STORE_ITEM_TREE_FOOD] < PURCHASE_COUNT_OFFSET)  // [1051] 原为 aTreeSize == 0（已被夹在 1 以上，永不成立）
	{
		aReanimTree->mFrameCount += aReanimTree->mFrameStart;
		aReanimTree->mFrameStart = 0;
	}
	else
	{
		aReanimTree->mAnimTime = 0.99f;
	}

	for (int i = 0; i < NUM_TREE_CLOUDS; i++)
	{
		Reanimation* aReanimCloud = mApp->AddReanimation(0, 0, 0, REANIM_TREE_OF_WISDOM_CLOUDS);
		// [1051] 原为 StrFormat(…).c_str() 直接写在引数里。原版这个字符串到这一圈的最后才析构（42D186 cmp [esp+2Ch],esi / 42D191 call operator delete，在计数器那几句之后）：循环里的具名区域变数
		std::string aAnimName = StrFormat("Cloud%d", i + 1);
		aReanimCloud->PlayReanim(aAnimName.c_str(), REANIM_PLAY_ONCE_AND_HOLD, 0, 0);
		mReanimCloud[i] = mApp->ReanimationGetID(aReanimCloud);

		// [1051] 上游先存 int aCloudCounter、之后读它，整个建置里编成 sub eax,1770h（对照建置）。原版 42D154 add eax,0FFFFE890h / 42D159 mov [ebx],eax（GameSelector 449A2C 同）：直接存进成员、之后读成员。测试版 429CF0 的 if 在呼叫之后隔一行（6442、6444）
		mCloudCounter[i] = RandRangeInt(-6000, 2000);
		if (mCloudCounter[i] < 0)
		{
			aReanimCloud->mAnimTime = -mCloudCounter[i] / 6000.0f;
			aReanimCloud->mAnimRate = 0.2f;
			mCloudCounter[i] = 0;
		}
		else
		{
			aReanimCloud->mAnimRate = 0;
		}
	}

	mChallengeState = STATECHALLENGE_TREE_WAITING_TO_BABBLE;
	mChallengeStateCounter = RandRangeInt(700, 1500);
}

//0x42D1F0
void Challenge::TreeOfWisdomGrow()  // 名字照测试版 PDB：aTrackName
{
	int aChallengeIndex = mApp->GetCurrentChallengeIndex();  // [1051] 原为 …[mApp->GetCurrentChallengeIndex()]++; int aTreeSize = TreeOfWisdomGetSize();。原版 42D213 sub eax,1 之后 42D216 与 42D22B 都用同一个 eax 当下标（mGameMode 只读一次）：下标先存区域变数
	mApp->mPlayerInfo->mChallengeRecords[aChallengeIndex]++;

	int aTreeSize = mApp->mPlayerInfo->mChallengeRecords[aChallengeIndex];
	// [1051] 原为 StrFormat(…).c_str() 直接写在引数里。原版到函数结尾才析构（42D331～42D342，在 PlayFoley 与改状态之后），测试版 StrFormat 也自成一行（第 6468 行）：具名区域变数
	int aGrowSize = ClampInt(aTreeSize, 1, 51);
	std::string aTrackName = StrFormat("anim_grow%d", aGrowSize);
	Reanimation* aReanim = mApp->ReanimationGet(mReanimChallenge);  // [1051] 动画先存区域变数：测试版 429F30 的 ReanimationGet 在第 6469 行、PlayReanim 在第 6470 行，是两句
	aReanim->PlayReanim(aTrackName.c_str(), REANIM_PLAY_ONCE_AND_HOLD, 0, 8.0f);

	mApp->PlayFoley(FOLEY_PLANTGROW);

	if (aTreeSize > 1)
	{
		mChallengeState = STATECHALLENGE_TREE_JUST_GREW;
		mChallengeStateCounter = 120;
	}
	else
	{
		mChallengeState = STATECHALLENGE_NORMAL;
	}
}

void Challenge::TreeOfWisdomFertilize()  //0x42D360
{
	GridItem* aTreeFood = mBoard->mGridItems.DataArrayAlloc();



	aTreeFood->mPosX = 340.0f; aTreeFood->mPosY = 300.0f;  // 测试版 4292F0 的行号表：mPosX 在第 6491 行（+0012），AddReanimation 到 PlayFoley 在第 6495～6499 行（+001D～+0070）；哪几句并成一行是选的
	aTreeFood->mGridItemType = GRIDITEM_ZEN_TOOL;
	aTreeFood->mGridX = 0; aTreeFood->mGridY = 0;
	aTreeFood->mRenderOrder = RENDER_LAYER_ABOVE_UI;
	Reanimation* aReanim = mApp->AddReanimation(340.0f, 300.0f, 0, REANIM_TREE_FOOD);
	aReanim->mLoopType = REANIM_PLAY_ONCE_AND_HOLD;
	aTreeFood->mGridItemReanimID = mApp->ReanimationGetID(aReanim);
	aTreeFood->mGridItemState = GRIDITEM_STATE_ZEN_TOOL_FERTILIZER;
	mApp->PlayFoley(FOLEY_FERTILIZER);

	TOD_ASSERT(mApp->mPlayerInfo->mPurchases[STORE_ITEM_TREE_FOOD] > PURCHASE_COUNT_OFFSET);  // 上游没有这个断言；测试版 TreeOfWisdomFertilize 4292F0 第 6501 行有（在 PlayFoley 之后）
	mApp->mPlayerInfo->mPurchases[STORE_ITEM_TREE_FOOD]--;
	mChallengeState = STATECHALLENGE_NORMAL;


	mBoard->ClearCursor();
}
















//0x42D480
void Challenge::TreeOfWisdomBabble()
{
	mChallengeState = STATECHALLENGE_TREE_BABBLING;
	mChallengeStateCounter = 400;

	int aTreeSize = TreeOfWisdomGetSize();
	int aBabbleHit = RandRangeInt(0, 2);

	if (aTreeSize <= 1)
	{
		mTreeOfWisdomTalkIndex = 600;
	}
	else if (aBabbleHit == 0 && aTreeSize >= 5)
	{
		mTreeOfWisdomTalkIndex = 500;
	}
	else if (aBabbleHit == 1)
	{
		mTreeOfWisdomTalkIndex = RandRangeInt(101, 110);
	}
	else
	{
		if (aTreeSize < 12)  // 说明见档尾（Challenge::TreeOfWisdomBabble）

			mTreeOfWisdomTalkIndex = RandRangeInt(201, 205);

		else if (aTreeSize < 50)

			mTreeOfWisdomTalkIndex = RandRangeInt(301, 305);
		else


			mTreeOfWisdomTalkIndex = RandRangeInt(401, 405);
	}

}

void Challenge::TreeOfWisdomGiveWisdom()  //0x42D530
{
	mChallengeState = STATECHALLENGE_TREE_GIVE_WISDOM;
	mChallengeStateCounter = 1000;

	int aTreeSize = TreeOfWisdomGetSize();

	if (aTreeSize == 100)
	{
		mTreeOfWisdomTalkIndex = 800;
	}
	else if (aTreeSize == 500)
	{
		mTreeOfWisdomTalkIndex = 900;
	}
	else if (aTreeSize == 1000)
	{
		mTreeOfWisdomTalkIndex = 1000;
	}
	else if (aTreeSize > 1000)
	{
		mTreeOfWisdomTalkIndex = 1100;
	}
	else
	{
		mTreeOfWisdomTalkIndex = ClampInt(aTreeSize - 1, 1, 49);
	}
}
void Challenge::TreeOfWisdomSayRepeat()  //0x42D5C0
{
	int aTreeSize = TreeOfWisdomGetSize();
	if (aTreeSize >= 100 && Rand(47) == 0)
	{
		mTreeOfWisdomTalkIndex = 800;
	}
	else if (aTreeSize >= 500 && Rand(47) == 0)
	{
		mTreeOfWisdomTalkIndex = 900;
	}
	else if (aTreeSize >= 1000 && Rand(47) == 0)
	{
		mTreeOfWisdomTalkIndex = 1000;
	}
	else
	{
		mTreeOfWisdomTalkIndex = Rand(ClampInt(aTreeSize, 3, 49) - 2) + 2;  // [1051] 原版抽 2~M-1（原为 RandRangeInt(2, M)）
	}

	mChallengeStateCounter = 600;
}
void Challenge::TreeOfWisdomUpdate()  //0x42D680
{
	for (GridItem* aGridItem = NULL; mBoard->IterateGridItems(aGridItem); )
	{
		if (aGridItem->mGridItemType == GRIDITEM_ZEN_TOOL)  // [1051] 上游没有这个类型判断；原版 42D6A8 比较 mGridItemType 与 9
		{
			TreeOfWisdomToolUpdate(aGridItem);
		}
	}

	if (mApp->mGameScene == SCENE_PLAYING && mChallengeStateCounter > 0)
	{
		mChallengeStateCounter--;
	}
	if (mChallengeStateCounter == 0)
	{
		if (mChallengeState == STATECHALLENGE_TREE_JUST_GREW)
		{
			TreeOfWisdomGiveWisdom();
		}
		else if (mChallengeState == STATECHALLENGE_TREE_WAITING_TO_BABBLE)
		{
			TreeOfWisdomBabble();
		}
		else if (mChallengeState == STATECHALLENGE_TREE_BABBLING || mChallengeState == STATECHALLENGE_TREE_GIVE_WISDOM)
		{
			if (mTreeOfWisdomTalkIndex == 500)
			{
				TreeOfWisdomSayRepeat();
			}
			else
			{
				mChallengeState = STATECHALLENGE_TREE_WAITING_TO_BABBLE;
				mChallengeStateCounter = RandRangeInt(700, 1000);
			}
		}
	}

	for (int i = 0; i < NUM_TREE_CLOUDS; i++)  // [1051] 原为 for (int i = 6; i > 0; i--)（第一朵云不更新，还读到阵列外）
	{
		Reanimation* aReanimCloud = mApp->ReanimationGet(mReanimCloud[i]);
		if (mCloudCounter[i] > 0)
		{
			mCloudCounter[i]--;
			if (mCloudCounter[i] == 0)
			{
				aReanimCloud->mLoopCount = 0;
				aReanimCloud->mAnimTime = 0.0f;
				aReanimCloud->mAnimRate = 0.2f;
			}
		}
		else if (aReanimCloud->mLoopCount > 0)
		{
			mCloudCounter[i] = RandRangeInt(2000, 4000);
		}

		aReanimCloud->Update();
	}
}

//0x42D7E0
void Challenge::TreeOfWisdomLeave()
{
	for (GridItem* aGridItem = NULL; mBoard->IterateGridItems(aGridItem); )
	{
		if (aGridItem->mGridItemType == GRIDITEM_ZEN_TOOL)
		{
			TreeOfWisdomGrow();
			aGridItem->GridItemDie();
		}
	}
}

void Challenge::TreeOfWisdomNextGarden()  //0x42D830
{
	TreeOfWisdomLeave();

	mApp->KillBoard();
	mApp->PreNewGame(GAMEMODE_CHALLENGE_ZEN_GARDEN, false);
}

void Challenge::TreeOfWisdomOpenStore()  //0x42D8C0
{
	TreeOfWisdomLeave();

	StoreScreen* aStore = mApp->ShowStoreScreen();

	aStore->mBackButton->SetLabel(_S("[STORE_BACK_TO_GAME]"));
	aStore->mPage = STORE_PAGE_ZEN2;

	aStore->WaitForResult(true);

	mApp->mMusic->MakeSureMusicIsPlaying(MUSIC_TUNE_ZEN_GARDEN);
}

//0x42D9A0
void Challenge::TreeOfWisdomTool(int aMouseX, int aMouseY)  // 名字照测试版 PDB：theMouseX→aMouseX、theMouseY→aMouseY
{
	if (TreeOfWisdomMouseOn(aMouseX, aMouseY))
	{

		TreeOfWisdomFertilize();
	}

	mBoard->ClearCursor();
}

bool Challenge::TreeOfWisdomHitTest(int theX, int theY, HitResult* theHitResult)  //0x42D9E0
{
	int aTreeSize = TreeOfWisdomGetSize();
	Rect aTreeRect;


	if (aTreeSize <= 1)
	{
		aTreeRect = Rect(310, 275, 175, 175);  // [1051] 原为 (310, 175, 275, 175)
	}
	else if (aTreeSize < 7)
	{
		aTreeRect = Rect(290, 255, 205, 195);
	}
	else if (aTreeSize < 12)
	{
		aTreeRect = Rect(290, 215, 205, 225);
	}
	else
	{
		aTreeRect = Rect(280, 155, 225, 305);
	}

	if (aTreeRect.Contains(theX, theY))
	{
		theHitResult->mObject = NULL;
		theHitResult->mObjectType = OBJECT_TYPE_TREE_OF_WISDOM;
		return true;
	}
	else
	{
		theHitResult->mObject = NULL;
		theHitResult->mObjectType = OBJECT_TYPE_NONE;
		return false;
	}
}

bool Challenge::TreeOfWisdomCanFeed()  //0x42DA90
{


	if (mChallengeState == STATECHALLENGE_TREE_JUST_GREW)
	{
		return false;
	}

	for (GridItem* aGridItem = NULL; mBoard->IterateGridItems(aGridItem); )
	{
		if (aGridItem->mGridItemType == GRIDITEM_ZEN_TOOL)
		{
			return false;
		}
	}

	return true;
}

void Challenge::TreeOfWisdomToolUpdate(GridItem* theZenTool)  // 没有本体（内联进唯一的呼叫端 TreeOfWisdomUpdate）。测试版 TreeOfWisdomUpdate 之前只空 2 行，所以放在档尾；测试版行号表在 TreeOfWisdomFertilize 之后空 19 行（第 6507～6525 行），放得下，也可能在那里
{
	Reanimation* aReanim = mApp->ReanimationTryToGet(theZenTool->mGridItemReanimID);
	if (aReanim && aReanim->mLoopCount > 0)
	{
		TreeOfWisdomGrow();
		theZenTool->GridItemDie();
	}
}

// ======== 档尾的说明 ========
// 正文的行大多照测试版的行号表排，有些地方没有空行可放说明：那些说明写在这里，按函数分段，
// 正文原处的行尾有记号。
//
// ---- Challenge::BeghouledScore ----
//        而且加的是 double 常数（42100B cmp eax,3 / fld [esp+14h] / jne / 421014 fadd qword ptr [80.0] / fstp [esp+14h] / jmp；
//        421020 cmp eax,4 / jne / 421025 fadd qword ptr [120.0] / …；421031 fadd qword ptr [160.0]；aPosY 那一半 42103D 起相同）。
//        80、120、160 加到 float 上，用 double 算再存回 float 与直接用 float 算结果相同。
//
// ---- Challenge::BeghouledCheckForPossibleMoves ----
// [1051] 原为开头先存 aGameMode、两个 BeghouledIsValidMove 用 ||、其他模式 else return false，而且结尾没有 return。原版 4218A2 回圈里每次
// mov eax,[edi] / mov eax,[eax+7F8h] 重读游戏模式；4218DE jne 4218EF（不是两种模式就接着回圈）；4218D9 第二个呼叫 jmp 4218EB 和扭曲那一支共用
// test al,al / jne（各自 return true 的 if）；回圈结束后 421902 xor al,al
//
// ---- Challenge::BeghouledTwistFlashMatch ----
// [1051] 上游多了 aPlant && 的判空；原版 4226F8 不检查就直接读。
// [1051] 上游改的是 mEatenFlashCountdown；原版改的是 +0BCh 的 mBeghouledFlashCountdown，不论大小都写回去
//        （4226F8 mov eax,[edx+0BCh] / cmp eax,12Ch / jg / mov eax,12Ch / 42270A mov [edx+0BCh],eax）
//
// ---- Challenge::BeghouledCancelMatchFlashing ----
// [1051] 原为 if (aPlant->mEatenFlashCountdown >= 25) aPlant->mEatenFlashCountdown = 25;。原版改的是 +0BCh 的 mBeghouledFlashCountdown，
//        不论大小都写回去（422904 mov eax,[ecx+0BCh] / 42290A cmp eax,19h / jl / mov eax,19h / 422914 mov [ecx+0BCh],eax）
//
// ---- Challenge::UpdateConveyorBelt ----
//        墓碑那一支先 call GetGraveStoneCount（4232FD）再算，所以是各支各写一次。CountPlantByType 只读，结果相同
//        墓碑数先存进区域变量（4232FD call GetGraveStoneCount / 423302 mov edi,eax 之后才 42330A call CountPlantByType）；
//        睡莲那一支（423328 call、423335 add eax,edi 在 push 之后）和花盆那一支一样，先存 CountPlantByType 的结果、
//        引数里再加 aCountInBank（423341 call，423366 add 在 push 之后）。结果相同
//
// ---- Challenge::UpdateConveyorBelt #2 ----
//        测试版第 1963 行只有呼叫、第 1965 行才是加法与整串推引数（420A47～420A52）：先存 CountPlantByType 的结果、引数里再加 aCountInBank，
//        和花盆那一支同形（名字是推测的）。
//        1051 也是推了后三个引数之后才加：423328 call、423335 add eax,edi。逻辑不变
//
// ---- Challenge::UpdateConveyorBelt #3 ----
// 原为 if (aSeedType == SEED_FLOWERPOT && mBoard->GetBossZombie()->mZombiePhase == PHASE_BOSS_DROP_RV)。测试版行号 1995（比种子）、
//        1998（call GetBossZombie）、1999（比 phase）、2001（存 500）：巢状的 if 与具名的区域变量（名字是推测的）；
//        有具名变量时，测试版建置的 this 才在 edi、计数才在 ebx（420B17 cmp ebx,2）；1051 的计数在堆栈（423416）。逻辑不变
//
// ---- Challenge::DrawRain ----
// [1051] 原为 if (mBoard->mCutScene->IsBeforePreloading() || …)。原版先判断 mCutScene 不是空指针：
//        426B9D mov eax,[esi+15Ch] / 426BA3 test eax,eax / 426BA6 je 426BC2（空指针时直接去判断 Is3DAccelerated）。
//        呼叫点之前多这一个条件，近景那两个 TodAnimateCurve 才和原版一样被内联（推测是呼叫点的热度）
//
// ---- Challenge::DrawRain #2 ----
// [1051] 原为 aTime = mBoard->mEffectCounter; 再 aTime % 161、aTime % 33。原版这两个取余都是 idiv（426C92 cdq / mov ecx,0A1h / idiv ecx、
//        426D23 cdq / mov ecx,21h / idiv ecx）：直接对成员取余才是 idiv，对区域变量取余会变成乘倒数（小型 LTCG 实验如此）。值相同
// [1051] X 的偏移原为 float、回圈里原为 aHorCnt * 100 与 aVerCnt * 100。原版 X 留在整数里（426D1B mov [esp+14h],eax），进回圈前才和
//        aBoardOffsetX 一起转成 float（426DD6 fild [esp+14h] / fstp [esp+14h]、426DDE fild [esp+18h] / fstp [esp+18h]）；Y 一算出来就转
//        （426DC8 fild / 426DD2 fstp [esp+20h]）。回圈里先转 float 再乘 100.0（426DF8 fild / 426E00 fmul qword、426E3A fild / 426E3E fmul），
//        计数器每次加 1（426E66 add esi,1 / cmp esi,7）。0～8 的整数乘 100 在 float 里是精确的，数值相同
//
// ---- Challenge::ZombiquariumUpdate ----
// [1051] 原为 mBoard->mZombies.mSize == 0。原版这一个是经过 mApp 取的（4280BD mov eax,[ebp] / 4280C0 mov ecx,[eax+768h] / 4280C6 mov eax,[ecx+0A0h] / cmp eax,esi），
//        后面才改用 mBoard（4280D3 mov eax,[ebp+4]）。mApp->mBoard 与 mBoard 平常是同一个对象；【只有两者不同时结果才会不一样】
// [1051] 原版 4280C6 先把 mSize 读进 eax，清零寄存器之后才 cmp eax,esi（读取没有并进 cmp）：先存进局部变量
//
// ---- Challenge::ScaryPotterOpenPot ----
// 上游直接使用返回的指针、写成一句；这里拆成两句。测试版 42A4A0 两支都是两行（第 4913／4914、4921／4922 行）。
// 僵尸分支在调用后才 fild aXPos（测试版 42A563，1051 为 429B95）。阳光分支的 aXPos += 15 见下文。
//
// ---- Challenge::ScaryPotterOpenPot #2 ----
// 原为 mBoard->AddCoin(aXPos + 15 * i, …)，aXPos 本身不动。原版 429B71 call AddCoin 之后 429B76 add edi,0Fh，回圈结束时 429B7E mov [esp+14h],edi
//        把移动过的 aXPos 存回去；测试版 42A540 call AddCoin（第 4931 行）、42A545 add ebp,0Fh（第 4932 行）：两句，aXPos 每次加 15。
//        【会改变行为】（照原版改）：开出阳光之后，后面碎罐特效的位置跟着右移 15 × 阳光数
//
// ---- Challenge::IZombiePlacePlants ----
// [1051] 原为 IZombiePlacePlantInSquare(theSeedType, aGrid->mX, aGrid->mY); aGrid->mWeight = 0;（那个函数先再判断一次 CanPlantAt）。
// 原版 42A83E call 41DE80（DataArrayAlloc）/ 42A854 mov byte ptr [esi+144h],1 / 42A85B call 45DB60：直接是内联的 NewPlant，
// 没有 CanPlantAt；42A868 mov dword ptr [ebx+8],0 夹在 PlantInitialize 与 42A86F call 42A530（IZombieSetupPlant）之间。
// 格子数组里的格子都已经通过 CanPlantAt、选过的权重归零不会再选，实际结果相同
//
// ---- Challenge::SquirrelChew ----
// [1051] 原为 if (aPlant->mEatenFlashCountdown <= 25) aPlant->mEatenFlashCountdown = 25;。原版改的是 +0BCh 的 mBeghouledFlashCountdown，
//        不论大小都写回去（42BDEC mov eax,[ecx+0BCh] / cmp eax,19h / jg / mov eax,19h / 42BDFC mov [ecx+0BCh],eax）
//
// ---- Challenge::LastStandUpate ----
// [1051]原为先存 GameButton* aButton、开头写 mDisabled。原版每句都由 [esi+4] 重读 mBoard->mStoreButton（42C610、42C62E、
// 42C64A、42C663、42C685、42C6A1），mDisabled = false 在两支里各写一次（42C619、42C675）
// [1051] 原为 if 之前先写 mBtnNoDraw = false。原版 42C605 cmp [esi+6Ch],ebx（mSurvivalStage）在 42C608 mov [eax+0F9h],bl 之前：两支各写一次
//
// ---- Challenge::TreeOfWisdomGetSize ----
// [1051] 原为 return …[mApp->GetCurrentChallengeIndex()]; 一句。原版内联在 TreeOfWisdomDraw 里 42CB1E sub eax,1 之后 42CB23 读 [ecx+4*eax+30h]
// 测试版 423B70 也是两句（第 6397 行取下标、第 6399 行读值）：下标先存区域变数。另外五处（Init、Babble、GiveWisdom、SayRepeat、HitTest）折成 +2Ch
//
// ---- Challenge::MouseDownWhackAZombie ----
// [1051] 原为 ReanimationTryToGet。原版是内联的 ReanimationGet：421B2E mov eax,[edx+48h] / … / 421B3E and eax,0FFFFh（没有三项检查）。
//        结果直接取栏位，槌子的动画在这里一定存在，结果相同。
// 测试版 41FEC0 取动画（第 1239 行）与写 mAnimTime（第 1240 行）是两句：动画先存进 aHammerReanim。PlayFoley（第 1242 行）在测试版重读 mApp，1051 只在 421B31 读一次（421B4D 用同一个 ecx）
//
// ---- Challenge::UpdateStormyNight ----
//判断是否存在雪人僵尸，存在则状态倒计时从 350~450 随机
// [1051] 原为 if (mBoard->CountZombieByType(ZOMBIE_YETI))。原版没有调用 CountZombieByType，是一个找到雪人就跳出的循环：
//        423781 call IterateZombies / 423794 cmp [ecx+24h],13h / 423798 je 4237E7（雪人那一支）/ 4237A6 call IterateZombies / jne 423790。
//        “有雪人”与“雪人数大于 0”结果相同
// [1051] 原版 423777 mov edx,[ecx+768h]、42379C mov edx,[edx+768h]：每次都经由 mApp->mBoard 调用 IterateZombies
//
// ---- Challenge::DrawBeghouled ----
// [1051] 原为 GridToPixelX(…) + 80（整数相加）。原版 4250FB fild 之后 425103 fadd qword [80.0]；
//        角度原为 -mMainCounter * 2 * PI * 0.01f（先整数乘 2；0.01f 改成 0.001f 见该句的注释），原版 425145 neg / 42514B fild / 425153 fmul qword [6794F0h]（6.28318548＝2 * PI 折好）。
//        整数在 float 里精确，结果相同（角度的常数结合次序最多差 float 的最后一位）
//
// ---- Challenge::DrawSlotMachine ----
// [1051] 原为先 SetColor(GetFlashingColor(…)) 再 SetColorizeImages(true)。原版 42525D call GetFlashingColor 之后
//        42526B call 586D10（SetColorizeImages）、425276 call 586CC0（SetColor），同 Board::DrawTopRightUI。两个设定互不相关，结果相同
//
// ---- Challenge::ScaryPotterPlacePot ----
// [1051] 原为 while (theCount > 0) { …; --theCount; }、aGrid->mWeight = 0 写在 mGridY 之后、渲染次序用 aGrid->mY、先 mZombieType 后 mSeedType。
// 原版 428540 test eax,eax / jle（theCount 用 eax 传）、428605 sub dword ptr [esp+14h],1 / jne 428557：往下数到 0 的计数循环（for i < theCount）；
// 4285A4 mov dword ptr [edi+8],0 在 4285B4 call 41E1C0（DataArrayAlloc）之前；4285D6 mov eax,[edi+4] / mov [esi+14h],eax / imul eax,eax,2710h
// （行只读一次＝读回刚写的 mGridY）；4285ED mov [esi+40h],ecx（mSeedType）在 4285F0 mov [esi+3Ch],edx（mZombieType）之前。结果相同
// 上游没有开头的两句断言：测试版 ScaryPotterPlacePot 4252E0 第 4407、4408 行有
//
// ---- Challenge::IZombieMouseDownWithZombie ----
// [1051] 原版 42A2C3 / 42A2C9 重读 mBoard->mCursorObject->mType 传给 CanPlantAt；
//        42A3CB / 42A3D1 / 42A3D4：GetCurrentPlantCost 的两个参数是光标的 mType 与 mImitaterType（原为 aSeedType、SEED_NONE）
// [1051] 原为 == PLANTING_OK 在前、提示在 else。原版 42A2D8 je 42A3BD：直落的是“不能放”那一支（42A2E1 call ClearAdvice、DisplayAdvice），
//        放置那一支排在后面：条件取反、两支对调（CanPlantAt 照样只呼叫一次）
//
// ---- Challenge::TreeOfWisdomBabble ----
// [1051] 原为 Rand(4) + (aTreeSize < 12 ? 201 : aTreeSize < 50 ? 301 : 401)。【会改变行为】
// 原版 42D4EB mov eax,5 / call Rand：先取 Rand(5)，
// 再依 aTreeSize 分三支各自 add eax,0C9h / 12Dh / 191h 并写回。测试版 423B90 三支各自 call RandRangeInt（第 6549、6553、6557 行），照它写
//
// ======== 照测试版改的几处的说明 ========
// ---- Challenge::IZombieInitLevel ----
// 上游最后有 else { TOD_ASSERT(); }（关卡不是任何一种“我是僵尸”时触发）。测试版 4285F0 没有这个断言（测试版的断言清单里没有这个函数）；
// 没有它时测试版模式逐字节相同。1051 的建置里 TOD_ASSERT 是空的，机器码不变。
//
// ---- Challenge::BeghouledClearCrater ----
// 原为 if (mBeghouledEated[aGridX][aGridY]) { mBeghouledEated[aGridX][aGridY] = false; if (--theCount == 0) { BeghouledUpdateCraters(); return; } }。
// 测试版 424310 的行号表：递减在第 773 行、和 0 比较在第 775 行（两句），BeghouledUpdateCraters() 在第 777 行，函数的 } 在第 782 行。
// 递减与比较分成两句是行号表直接看得出来的。呼叫（777）到函数结尾（782）之间只有 4 行，上游的写法要 5 行（return; 与四层大括号），少一层大括号：
// 【推测】这里用“不成立就 continue”少掉那一层，每一句都落在测试版的行上。测试版当时究竟怎么写查不到；两种写法的机器码相同。
//
// ---- Challenge::GetArtChallengeSeed ----
// 原为 GameMode aGameMode = mApp->mGameMode; 之后三句一行的 if (aGameMode == …) return …;，最后 return SEED_NONE;。
// 测试版 420E20 的行号表：读 mGameMode 与第一个比较同在第 2494 行（没有单独取值的那一行），三个 return 在第 2496、2500、2504 行，函数的 } 在第 2510 行，
// 正好是 if／else if／else if／else 四段各四行（判断、{、return、}）。机器码不变。
//
// ======== 档尾的说明（Challenge::IZombieInitLevel） ========
// ---- Challenge::IZombieInitLevel #2 ----
// [1051] 原为 GridToPixelX(0, aRow) - 40 与 GridToPixelY(0, aRow) + 40。原版：
//        (1) 减 / 加 40 是浮点运算（42A938 fild; 42A940 fsub qword [40.0]；42A95A fild; 42A96C fadd qword [40.0]）；
//        (2) 这里保留了 call Board::GridToPixelY（42A94C），没有内联——参数写成字面常数 0 时，这里编出来会把它内联进来
//            （全程序 38 个呼叫点里只有这一个会因此和原版不同）；写成刚存进去的成员则不会，而编出来的参数仍是 xor ecx,ecx / mov eax,ebx
//
// ---- Challenge::IZombieInitLevel #3 ----
// [1051] 原为 switch (RandRangeInt(0, 4))；原版的 Challenge::IZombieInitLevel（42A890）里没有跳转表，是照源码顺序逐个比较的 if 链。
//        随机数只取一次（42B056 mov eax,5; call 5AF400，之后 test eax,eax / cmp eax,1 / cmp eax,2 / cmp eax,3 比的是同一个 eax），
//        所以先存进变量（把 RandRangeInt 照抄进每个条件的话，每比较一次就取一次随机数）
//
 
 
	 


































//
// ======== 档尾的说明（测试版在 WhackAZombieUpdate 与 TreeOfWisdomDraw 之间只空 10 行，放得下 9 行的函数） ========
// ---- Challenge::TreeOfWisdomMouseOn ----
	// 测试版的 Challenge 没有这个成员；TreeOfWisdomTool（4293D0）第 6699 行自己呼叫 MouseHitTest、第 6700 行判断。
	//        1051 的 42D9A0 也是这两个比较：42D9B7 cmp [esp+0Ch],15h / 42D9C7 cmp [edx+30h],11h
