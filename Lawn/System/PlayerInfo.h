#ifndef __PLAYERINFO_H__
#define __PLAYERINFO_H__

// both are macros in the upstream; 'const int' of the same names and values in the beta's PDB (globals stream)
const int MAX_POTTED_PLANTS = 200;
const int PURCHASE_COUNT_OFFSET = 1000;
const int MAX_CHALLENGE_MODES = 100;

#include "../../ConstEnums.h"

class PottedPlant
{
public:
    enum FacingDirection
    {
        FACING_RIGHT,
        FACING_LEFT
    };

public:
    SeedType            mSeedType;                  //+0x0
    GardenType          mWhichZenGarden;            //+0x4
    int                 mX;                         //+0x8
    int                 mY;                         //+0xC
    int                 mFacing;                    //+0x10; type after the beta PDB: int (upstream: FacingDirection)

    __time64_t          mLastWateredTime;           //+0x18
    DrawVariation       mDrawVariation;             //+0x20
    PottedPlantAge      mPlantAge;                  //+0x24
    int                 mTimesFed;                  //+0x28
    int                 mFeedingsPerGrow;           //+0x2C
    PottedPlantNeed     mPlantNeed;                 //+0x30

    __time64_t          mLastNeedFulfilledTime;     //+0x38
    __time64_t          mLastFertilizedTime;        //+0x40
    __time64_t          mLastChocolateTime;         //+0x48
    int                 mFutureAttribute[1];        //+0x50; type after the beta PDB: int[1] (upstream: __time64_t[1]; the size of the struct is the same)

public:
    void                InitializePottedPlant(SeedType theSeedType);
};

class DataSync;
class PlayerInfo
{
public:
    SexyString          mName;                              //+0x0
    ulong               mUseSeq;                            //+0x1C
    ulong               mId;                                //+0x20
    int                 mLevel;                             //+0x24
    int                 mCoins;                             //+0x28
    int                 mFinishedAdventure;                 //+0x2C
    int                 mChallengeRecords[MAX_CHALLENGE_MODES];             //+0x30
    int                 mPurchases[80];                     //+0x1C0
    int                 mPlayTimeActivePlayer;              //+0x300
    int                 mPlayTimeInactivePlayer;            //+0x304
    int                 mHasUsedCheatKeys;                  //+0x308
    int                 mHasWokenStinky;                    //+0x30C
    int                 mDidntPurchasePacketUpgrade;        //+0x310
    long                mLastStinkyChocolateTime;           //+0x314
    int                 mStinkyPosX;                        //+0x318
    int                 mStinkyPosY;                        //+0x31C
    int                 mHasUnlockedMinigames;              //+0x320
    int                 mHasUnlockedPuzzleMode;             //+0x324
    int                 mHasNewMiniGame;                    //+0x328
    int                 mHasNewVasebreaker;                 //+0x32C
    int                 mHasNewIZombie;                     //+0x330
    int                 mHasNewSurvival;                    //+0x334
    int                 mHasUnlockedSurvivalMode;           //+0x338
    int                 mNeedsMessageOnGameSelector;        //+0x33C
    int                 mNeedsMagicTacoReward;              //+0x340
    int                 mHasSeenStinky;                     //+0x344
    int                 mHasSeenUpsell;                     //+0x348
    int                 mPlaceHolderPlayerStats[1];         //+0x34C  int in the upstream. Beta PDB: int[6] at +0x338 (type 1C97); in 1051 the five members from +0x338 take five of its slots, one is left (Reset 4699E8/4699E9)
    int                 mNumPottedPlants;                   //+0x350
    PottedPlant         mPottedPlant[MAX_POTTED_PLANTS];    //+0x358

public:
    PlayerInfo();
    ~PlayerInfo();  // defined in PlayerInfo.cpp (beta PDB: PlayerInfo::~PlayerInfo, lines 31-32)

    void                Reset();
    /*inline*/ void     AddCoins(int theAmount);
    void                SyncSummary(DataSync& theSync);
    void                SyncDetails(DataSync& theSync);
    void                DeleteUserFiles();
    void                LoadDetails();
    void                SaveDetails();
    int                 GetLevel();  // inline and const here in the upstream; the beta has ?GetLevel@PlayerInfo@@QAEHXZ in PlayerInfo.cpp (565660)
    void                SetLevel(int theLevel);  // inline here in the upstream; the beta defines it in PlayerInfo.cpp (464030)
    /*inline*/ void     ResetChallengeRecord(GameMode theGameMode);
};

#endif
