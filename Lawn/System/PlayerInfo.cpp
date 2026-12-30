#include "Precompile.h"  //  成段的空行让这个档里机器码与测试版 0.9.9.1029 相同的函数落在测试版行号表的行号上。增删行数不影响 1051，只会让测试版模式的比对多出行号的差别。
#include "DataSync.h"
#include "PlayerInfo.h"
#include "../../LawnApp.h"  // 测试版 PlayerInfo.obj 有 LawnApp.h 的 SOUND_EFFECT_VOLUME_FACTOR 记录（S_CONSTANT）＝原版这个档看得到 LawnApp.h
#include "../LawnCommon.h"
#include "../Widget/ChallengeScreen.h"
#include "../../Sexy.TodLib/TodCommon.h"
#include "../../SexyAppFramework/Buffer.h"
#include "../../SexyAppFramework/SexyAppBase.h"
#include "../../SexyAppFramework/memmgr.h"  // 测试版这个单元的来源档清单有 memmgr.h；位置是推测的（放在引入区最后）

int gUserVersion = 12;  // 上游是 static；测试版 PDB 是公开符号 ?gUserVersion@@3HA












PlayerInfo::PlayerInfo()
{
	Reset();
}

PlayerInfo::~PlayerInfo()  // 上游没有写解构函数（用隐含的）。测试版 PDB：PlayerInfo.obj 的符号串里有 PlayerInfo::~PlayerInfo（4642A0），行号 31～32（{ 和 } 各一行），接在 PlayerInfo::PlayerInfo（26～28）之后、SyncSummary（35～40）之前＝写在这个档里的空解构函数
{
}

void PlayerInfo::SyncSummary(DataSync& theSync)  //0x468310
{

	theSync.SyncString(mName);
	theSync.SyncLong(mUseSeq);
	theSync.SyncLong(mId);
}






















//0x468390
void PlayerInfo::SyncDetails(DataSync& theSync)
{
	if (theSync.GetReader())
	{
		Reset();
	}

	int aVersion = gUserVersion;
	theSync.SyncLong(aVersion);
	theSync.SetVersion(aVersion);
	if (aVersion != gUserVersion)
	{
		return;
	}

	theSync.SyncLong(mLevel);
	theSync.SyncLong(mCoins);
	theSync.SyncLong(mFinishedAdventure);
	for (int i = 0; i < MAX_CHALLENGE_MODES; i++)
	{
		theSync.SyncLong(mChallengeRecords[i]);
	}
	for (int i = 0; i < 80; i++)
	{
		theSync.SyncLong(mPurchases[i]);
	}
	theSync.SyncLong(mPlayTimeActivePlayer);
	theSync.SyncLong(mPlayTimeInactivePlayer);
	theSync.SyncLong(mHasUsedCheatKeys);
	theSync.SyncLong(mHasWokenStinky);
	theSync.SyncLong(mDidntPurchasePacketUpgrade);
	theSync.SyncLong(mLastStinkyChocolateTime);
	theSync.SyncLong(mStinkyPosX);
	theSync.SyncLong(mStinkyPosY);
	theSync.SyncLong(mHasUnlockedMinigames);
	theSync.SyncLong(mHasUnlockedPuzzleMode);
	theSync.SyncLong(mHasNewMiniGame);
	theSync.SyncLong(mHasNewVasebreaker);
	theSync.SyncLong(mHasNewIZombie);
	theSync.SyncLong(mHasNewSurvival);
	theSync.SyncLong(mHasUnlockedSurvivalMode);
	theSync.SyncLong(mNeedsMessageOnGameSelector);
	theSync.SyncLong(mNeedsMagicTacoReward);
	theSync.SyncLong(mHasSeenStinky);
	theSync.SyncLong(mHasSeenUpsell);
	for (int i = 0; i < LENGTH(mPlaceHolderPlayerStats); i++) theSync.SyncLong(mPlaceHolderPlayerStats[i]);  // 原为 theSync.SyncLong(mPlaceHolderPlayerStats);。成员是数组（见 PlayerInfo.h），测试版 4641FB～46420E 是 6 次的循环；1051 只剩 1 格，这个循环和单独一句编出相同的程序（468390 仍逐条相同），结果相同
	theSync.SyncLong(mNumPottedPlants);
	
	TOD_ASSERT(mNumPottedPlants <= MAX_POTTED_PLANTS);
	for (int i = 0; i < mNumPottedPlants; i++)
	{
		theSync.SyncBytes(&mPottedPlant[i], sizeof(PottedPlant));
	}
}

//0x469400
void PlayerInfo::LoadDetails()  // 名字照测试版 PDB：aFileName→aFilename
{
	Buffer aBuffer;  // [1051] 原为 Buffer、aFileName 与读档的判断都写在 try 里。原版 46942A 建构 Buffer 之后才进入例外状态 0（Buffer 自己的状态）， aFileName 是状态 5；try 区块只包住 DataReader／DataSync（状态 6～8、catch 9，都回到 5），所以这几句写在 try 之前

	std::string aFilename = GetAppDataFolder() + StrFormat("userdata/user%d.dat", mId);
	if (!gSexyAppBase->ReadBufferFromFile(aFilename, &aBuffer, false))
	{
		return;
	}

	try
	{
		DataReader aReader;
		aReader.OpenMemory(aBuffer.GetDataPtr(), aBuffer.GetDataLen(), false);
		DataSync aSync(aReader);
		SyncDetails(aSync);
	}
	catch (DataReaderException&)
	{
		TodTrace("Failed to player data, resetting it\n");
		Reset();
	}
}

void PlayerInfo::SaveDetails()  //0x4695F0  // 名字照测试版 PDB：aFileName→aFilename
{
	DataWriter aWriter;
	aWriter.OpenMemory();
	DataSync aSync(aWriter);
	SyncDetails(aSync);

	MkDir(GetAppDataFolder() + "userdata");
	std::string aFilename = GetAppDataFolder() + StrFormat("userdata/user%d.dat", mId);
	gSexyAppBase->WriteBytesToFile(aFilename, aWriter.GetDataPtr(), aWriter.GetDataLen());
}

void PlayerInfo::AddCoins(int theAmount)
{
	mCoins += theAmount;
	if (mCoins > 99999)
	{
		mCoins = 99999;
	}
	else if (mCoins < 0)
	{
		mCoins = 0;
	}
}

void PlayerInfo::DeleteUserFiles()  //0x469810  // 名字照测试版 PDB：aFileName→aFilename
{
	std::string aFilename = GetAppDataFolder() + StrFormat("userdata/user%d.dat", mId);
	gSexyAppBase->EraseFile(aFilename);
	for (int i = 0; i <= (int)GameMode::NUM_GAME_MODES; i++)  // [1051] 原为 i < NUM_GAME_MODES（73 次）；原版是 74 次。 [1051] 不写 i < NUM_GAME_MODES + 1：原版 469906 cmp esi,49h / jle（i <= NUM_GAME_MODES）
	{
		std::string aFilename = GetSavedGameName((GameMode)i, mId);
		gSexyAppBase->EraseFile(aFilename);
	}
}

void PlayerInfo::Reset()  //0x469940
{
	mLevel = 1;
	mCoins = 0;
	mFinishedAdventure = 0;
	for (int i = 0; i < LENGTH(mChallengeRecords); i++)
		mChallengeRecords[i] = 0;
	for (int i = 0; i < LENGTH(mPurchases); i++)
		mPurchases[i] = 0;
	mPlayTimeActivePlayer = 0;
	mPlayTimeInactivePlayer = 0;
	mHasUsedCheatKeys = 0;
	mHasWokenStinky = 0;
	mDidntPurchasePacketUpgrade = 0;
	mLastStinkyChocolateTime = 0;
	mStinkyPosX = 0;
	mStinkyPosY = 0;
	mHasUnlockedMinigames = 0;
	mHasUnlockedPuzzleMode = 0;
	mHasNewMiniGame = 0;
	mHasNewVasebreaker = 0;
	mHasNewIZombie = 0;
	mHasNewSurvival = 0;
	mHasUnlockedSurvivalMode = 0;
	mNeedsMessageOnGameSelector = 0;
	mNeedsMagicTacoReward = 0;
	mHasSeenStinky = 0;
	mHasSeenUpsell = 0;
	for (int i = 0; i < LENGTH(mPlaceHolderPlayerStats); i++) mPlaceHolderPlayerStats[i] = 0;  // 原为 mPlaceHolderPlayerStats = 0;。测试版 PDB 是 int[6]（+338h），1051 只剩 +34Ch 一格；原版 4699E8 push eax 排在这一格的存入 4699E9 之前＝循环展开的存入（测试版 463FE1～463FED 的三个 push 也在循环的 6 个存入之前）。都写 0，结果相同
	memset(mPottedPlant, 0, sizeof(mPottedPlant));
	mNumPottedPlants = 0;
}







// 原为 PlayerInfo.h 里的 inline：测试版 PlayerInfo.cpp 第 221～228 行，紧接在 Reset 之后
int PlayerInfo::GetLevel()
{
	return mLevel;
}

void PlayerInfo::SetLevel(int theLevel)
{
	mLevel = theLevel;
}

void PlayerInfo::ResetChallengeRecord(GameMode theGameMode)
{
	int aGameMode = (int)theGameMode - (int)GameMode::GAMEMODE_SURVIVAL_NORMAL_STAGE_1;
	TOD_ASSERT(aGameMode >= 0 && aGameMode <= NUM_CHALLENGE_MODES);
	mChallengeRecords[aGameMode] = 0;
}

void PottedPlant::InitializePottedPlant(SeedType theSeedType)  //0x469A00
{
	memset(this, 0, sizeof(PottedPlant));
	mSeedType = theSeedType;
	mDrawVariation = DrawVariation::VARIATION_NORMAL;
	mLastWateredTime = 0i64;
	mFacing = (FacingDirection)RandRangeInt((int)FacingDirection::FACING_RIGHT, (int)FacingDirection::FACING_LEFT);
	mPlantAge = PottedPlantAge::PLANTAGE_SPROUT;
	mTimesFed = 0;
	mWhichZenGarden = GardenType::GARDEN_MAIN;
	mFeedingsPerGrow = RandRangeInt(3, 5);
	mPlantNeed = PottedPlantNeed::PLANTNEED_NONE;
	mLastNeedFulfilledTime = 0i64;
	mLastFertilizedTime = 0i64;
	mLastChocolateTime = 0i64;
}
