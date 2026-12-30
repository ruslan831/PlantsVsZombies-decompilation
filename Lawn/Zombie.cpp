#include "Precompile.h"   
#include "Plant.h"
#include "Board.h"
#include "Zombie.h"
#include "Cutscene.h"
#include "GridItem.h"
#include "LawnMower.h"
#include "Challenge.h"
#include "Projectile.h"
#include "../LawnApp.h"
#include "../Resources.h"
#include "System/Music.h"
#include "Widget/AlmanacDialog.h"
#include "../Sexy.TodLib/TodFoley.h"
#include "../Sexy.TodLib/TodCommon.h"
#include "../Sexy.TodLib/Reanimator.h"
#include "../Sexy.TodLib/Attachment.h"
#include "../Sexy.TodLib/TodParticle.h"
#include "../SexyAppFramework/memmgr.h"  // 测试版这个单元的来源档清单有 memmgr.h；位置是推测的（放在引入区最后）

// [1051] 上游写在 Zombie.h，是 Color(128, 0, 192, 255)：每个包含 Zombie.h 的文件各有一份、各有一个初始化函数（26 个）。
//        原版只有一份（722820）、一个初始化函数 650260：mov edx,40h / push 0C0h / lea ecx,[edx+40h] / mov eax,722820 /
//        call 5643D0——三个参数的 Color(128, 64, 192)，绿色是 64 不是 0。它在初始化表里排在 TodStringFile 的后面、
//        框架的前面；三处使用（529824、52C19D、52D2C8）都在这个文件。
// 前三个上游写在 Zombie.h；上游没有 BOSS_BALL_OFFSET_Y（名字与顺序依测试版 PDB：Zombie.obj 的 S_LDATA32，位址 667700、667704、667708、66770C）。
//        1051 的 .rdata：665410 = -200、665414 = -100、665418 = -90（THOWN_ZOMBIE_GRAVITY 的用处都被折叠，没有留下）。
//        1051 里读 665418 的只有 UpdateZombieSnorkel（526969、52698C）；两处火球座标（535A90、535CE8）编出来是减 679B48 的 90.0，和写 - 90.0f 一样，在那里用这个名字是推测。
const float THOWN_ZOMBIE_GRAVITY = 0.05f;
const float CLIP_HEIGHT_OFF = -200.0f;
const float CLIP_HEIGHT_LIMIT = -100.0f;
const float BOSS_BALL_OFFSET_Y = -90.0f;
const Color ZOMBIE_MINDCONTROLLED_COLOR = Color(128, 64, 192);  //[0x722820]

ZombieDefinition gZombieDefs[NUM_ZOMBIE_TYPES] = {  //0x69DA80
    { ZOMBIE_NORMAL,            REANIM_ZOMBIE,              1,      1,      1,      4000,   _S("ZOMBIE") },
    { ZOMBIE_FLAG,              REANIM_ZOMBIE,              1,      1,      1,      0,      _S("FLAG_ZOMBIE") },
    { ZOMBIE_TRAFFIC_CONE,      REANIM_ZOMBIE,              2,      3,      1,      4000,   _S("CONEHEAD_ZOMBIE") },
    { ZOMBIE_POLEVAULTER,       REANIM_POLEVAULTER,         2,      6,      5,      2000,   _S("POLE_VAULTING_ZOMBIE") },
    { ZOMBIE_PAIL,              REANIM_ZOMBIE,              4,      8,      1,      3000,   _S("BUCKETHEAD_ZOMBIE") },
    { ZOMBIE_NEWSPAPER,         REANIM_ZOMBIE_NEWSPAPER,    2,      11,     1,      1000,   _S("NEWSPAPER_ZOMBIE") },
    { ZOMBIE_DOOR,              REANIM_ZOMBIE,              4,      13,     5,      3500,   _S("SCREEN_DOOR_ZOMBIE") },
    { ZOMBIE_FOOTBALL,          REANIM_ZOMBIE_FOOTBALL,     7,      16,     5,      2000,   _S("FOOTBALL_ZOMBIE") },
    { ZOMBIE_DANCER,            REANIM_DANCER,              5,      18,     5,      1000,   _S("DANCING_ZOMBIE") },
    { ZOMBIE_BACKUP_DANCER,     REANIM_BACKUP_DANCER,       1,      18,     1,      0,      _S("BACKUP_DANCER") },
    { ZOMBIE_DUCKY_TUBE,        REANIM_ZOMBIE,              1,      21,     5,      0,      _S("DUCKY_TUBE_ZOMBIE") },
    { ZOMBIE_SNORKEL,           REANIM_SNORKEL,             3,      23,     10,     2000,   _S("SNORKEL_ZOMBIE") },
    { ZOMBIE_ZAMBONI,           REANIM_ZOMBIE_ZAMBONI,      7,      26,     10,     2000,   _S("ZOMBONI") },
    { ZOMBIE_BOBSLED,           REANIM_BOBSLED,             3,      26,     10,     2000,   _S("ZOMBIE_BOBSLED_TEAM") },
    { ZOMBIE_DOLPHIN_RIDER,     REANIM_ZOMBIE_DOLPHINRIDER, 3,      28,     10,     1500,   _S("DOLPHIN_RIDER_ZOMBIE") },
    { ZOMBIE_JACK_IN_THE_BOX,   REANIM_JACKINTHEBOX,        3,      31,     10,     1000,   _S("JACK_IN_THE_BOX_ZOMBIE") },
    { ZOMBIE_BALLOON,           REANIM_BALLOON,             2,      33,     10,     2000,   _S("BALLOON_ZOMBIE") },
    { ZOMBIE_DIGGER,            REANIM_DIGGER,              4,      36,     10,     1000,   _S("DIGGER_ZOMBIE") },
    { ZOMBIE_POGO,              REANIM_POGO,                4,      38,     10,     1000,   _S("POGO_ZOMBIE") },
    { ZOMBIE_YETI,              REANIM_YETI,                4,      40,     1,      1,      _S("ZOMBIE_YETI") },
    { ZOMBIE_BUNGEE,            REANIM_BUNGEE,              3,      41,     10,     1000,   _S("BUNGEE_ZOMBIE") },
    { ZOMBIE_LADDER,            REANIM_LADDER,              4,      43,     10,     1000,   _S("LADDER_ZOMBIE") },
    { ZOMBIE_CATAPULT,          REANIM_CATAPULT,            5,      46,     10,     1500,   _S("CATAPULT_ZOMBIE") },
    { ZOMBIE_GARGANTUAR,        REANIM_GARGANTUAR,          10,     48,     15,     1500,   _S("GARGANTUAR") },
    { ZOMBIE_IMP,               REANIM_IMP,                 10,     48,     1,      0,      _S("IMP") },
    { ZOMBIE_BOSS,              REANIM_BOSS,                10,     50,     1,      0,      _S("BOSS") },
    { ZOMBIE_PEA_HEAD,          REANIM_ZOMBIE,              1,      99,     1,      4000,   _S("ZOMBIE") },
    { ZOMBIE_WALLNUT_HEAD,      REANIM_ZOMBIE,              4,      99,     1,      3000,   _S("ZOMBIE") },
    { ZOMBIE_JALAPENO_HEAD,     REANIM_ZOMBIE,              3,      99,     10,     1000,   _S("ZOMBIE") },
    { ZOMBIE_GATLING_HEAD,      REANIM_ZOMBIE,              3,      99,     10,     2000,   _S("ZOMBIE") },
    { ZOMBIE_SQUASH_HEAD,       REANIM_ZOMBIE,              3,      99,     10,     2000,   _S("ZOMBIE") },
    { ZOMBIE_TALLNUT_HEAD,      REANIM_ZOMBIE,              4,      99,     10,     2000,   _S("ZOMBIE") },
    { ZOMBIE_REDEYE_GARGANTUAR, REANIM_GARGANTUAR,          10,     48,     15,     6000,   _S("REDEYED_GARGANTUAR") },
};

// 原为 static：测试版 map 的 ?gBossZombieList@@3PAW4ZombieType@@A 是 Zombie.obj 的外部符号（6AA8FC）；1051 的 69DE1C 在 Zombie 的资料范围
ZombieType gBossZombieList[] = {  //0x69DE1C
    ZombieType::ZOMBIE_TRAFFIC_CONE,
    ZombieType::ZOMBIE_PAIL,
    ZombieType::ZOMBIE_FOOTBALL,
    ZombieType::ZOMBIE_POLEVAULTER,
    ZombieType::ZOMBIE_JACK_IN_THE_BOX,
    ZombieType::ZOMBIE_LADDER,
    ZombieType::ZOMBIE_ZAMBONI,
    ZombieType::ZOMBIE_CATAPULT,
    ZombieType::ZOMBIE_POGO,
    ZombieType::ZOMBIE_NEWSPAPER,
    ZombieType::ZOMBIE_DOOR,
    ZombieType::ZOMBIE_GARGANTUAR
};

// 这个档里成段的空行是为了让各个断言落在测试版的行号上（Update、DetachShield 的两个断言没有对上：测试版第 4841、10613 行，这里是第 4848、10617 行）：TOD_ASSERT 把 __LINE__ 推进 TodAssertFailed 的参数，所以行号是测试版机器码的一部分。其余的句子只有一部分在测试版的行号上：有些函数整个平移，有些函数里面的距离也不同。增删行数不影响 1051，只会让测试版模式的比对多出行号的差别。







// 原为传回 ZombieDefinition&。测试版 51D910 的修饰名是 ?GetZombieDefinition@@YAABVZombieDefinition@@W4ZombieType@@@Z（const&）
const ZombieDefinition& GetZombieDefinition(ZombieType theZombieType)
{
    TOD_ASSERT(theZombieType >= 0 && theZombieType < NUM_ZOMBIE_TYPES);
    TOD_ASSERT(gZombieDefs[theZombieType].mZombieType == theZombieType);
    return gZombieDefs[theZombieType];
}

Zombie::Zombie()  //0x522510
{
}















//0x522580
void Zombie::ZombieInitialize(int theRow, ZombieType theType, bool theVariant, Zombie* theParentZombie, int theFromWave)
{
    TOD_ASSERT(theType >= 0 && theType < NUM_ZOMBIE_TYPES);  // 断言原文照测试版 52A7F0（原为 <=）

    mFromWave = theFromWave;
    mRow = theRow;
    mPosX = 780 + Rand(ZOMBIE_START_RANDOM_OFFSET);
    mPosY = GetPosYBasedOnRow(theRow);
    mVelX = 0.0f;
    mVelZ = 0.0f;
    mWidth = 120;
    mHeight = 120;
    mFrame = 0;
    mPrevFrame = 0;
    mZombieType = theType;
    mVariant = theVariant;
    mIsEating = false;
    mJustGotShotCounter = 0;
    mShieldJustGotShotCounter = 0;
    mShieldRecoilCounter = 0;
    mChilledCounter = 0;
    mIceTrapCounter = 0;
    mButteredCounter = 0;
    mMindControlled = false;
    mBlowingAway = false;
    mHasHead = true;
    mHasArm = true;
    mHasObject = false;
    mInPool = false;
    mOnHighGround = false;
    mHelmType = HelmType::HELMTYPE_NONE;
    mShieldType = ShieldType::SHIELDTYPE_NONE;
    mYuckyFace = false;
    mYuckyFaceCounter = 0;
    mAnimCounter = 0;
    mGroanCounter = RandRangeInt(400, 500);  // [1051] 原为 (300, 400)
    mAnimTicksPerFrame = 12;
    mAnimFrames = 12;
    mZombieAge = 0;
    mTargetCol = -1;
    mZombiePhase = ZombiePhase::PHASE_ZOMBIE_NORMAL;
    mZombieHeight = ZombieHeight::HEIGHT_ZOMBIE_NORMAL;
    mPhaseCounter = 0;
    mHitUmbrella = false;
    mDroppedLoot = false;
    mRelatedZombieID = ZombieID::ZOMBIEID_NULL;
    mZombieRect = Rect(36, 0, 42, 115);
    mZombieAttackRect = Rect(50, 0, 20, 115);
    mPlayingSong = false;
    mZombieFade = -1;
    mFlatTires = false;
    mScaleZombie = 1.0f;
    mUseLadderCol = -1;
    mShieldHealth = 0;
    mHelmHealth = 0;
    mAltitude = 0.0f;
    mFlyingHealth = 0;
    mOrginalAnimRate = 0.0f;
    mAttachmentID = AttachmentID::ATTACHMENTID_NULL;
    mSummonCounter = 0;
    mBossStompCounter = -1;
    mBossBungeeCounter = -1;
    mBossHeadCounter = -1;
    mBodyReanimID = ReanimationID::REANIMATIONID_NULL;
    mTargetPlantID = PlantID::PLANTID_NULL;
    mBossMode = 0;
    mBossFireBallReanimID = ReanimationID::REANIMATIONID_NULL;
    mSpecialHeadReanimID = ReanimationID::REANIMATIONID_NULL;
    mTargetRow = -1;
    mFireballRow = -1;
    mIsFireBall = false;
    mMoweredReanimID = ReanimationID::REANIMATIONID_NULL;
    mLastPortalX = -1;
    for (int i = 0; i < MAX_ZOMBIE_FOLLOWERS; i++)
    {
        mFollowerZombieID[i] = ZombieID::ZOMBIEID_NULL;
    }
    if (mBoard && mBoard->IsFlagWave(mFromWave))
    {
        mPosX += 40.0f;
    }
    PickRandomSpeed();
    mBodyHealth = 270;

    const ZombieDefinition& aZombieDef = GetZombieDefinition(mZombieType);
    RenderLayer aRenderLayer = RenderLayer::RENDER_LAYER_ZOMBIE;
    int aRenderOffset = 4;
    if (aZombieDef.mReanimationType != ReanimationType::REANIM_NONE)
    {
        LoadReanim(aZombieDef.mReanimationType);
    }

    // [1051] 原为 switch；原版的 Zombie::ZombieInitialize（522580）里没有跳转表，是照源码顺序逐个比较的 if 链
    // [1051] 上游的 switch 只看参数 theType。下面这一长串判断里，原版有的比的是参数（5227E2 mov ecx,[ebp+0Ch]，之后 cmp ecx,N），
    //        有的比的是成员 mZombieType（522A04 mov eax,[edi+24h]，之后 cmp eax,N）；两个寄存器在整串判断里都没有被改写，所以每个判断用的是哪一个看得出来：
    //        用 eax（成员）的：BUNGEE 522A07、FOOTBALL 522B69、DIGGER 522BC3、POLEVAULTER 522CAB、DOLPHIN_RIDER 522D57、GARGANTUAR 522DB8 / REDEYE 522DC1、
    //        ZAMBONI 522DCA、CATAPULT 522E79、SNORKEL 522F3E、JACK_IN_THE_BOX 522FB3、BOBSLED 523068、POGO 52329D、IMP 523571、BOSS 5235B5、JALAPENO_HEAD 52396E；
    //        其余（NORMAL 5227E5 … LADDER 522996、FLAG 5231DF、NEWSPAPER 523338、BALLOON 52338E、DANCER 5234DA、BACKUP_DANCER 52353C、
    //        PEA_HEAD 523696、WALLNUT_HEAD 523710、TALLNUT_HEAD 523839、GATLING_HEAD 523AB1、SQUASH_HEAD 523BDE）用 ecx（参数）。
    //        两者的值相同（mZombieType = theType 之后到这里没有人改它），行为不变；差别推测是参数用得少了以后不再占用寄存器，
    //        改留在堆叠上传进来——原版只有 theRow 用 eax 传，型别放堆叠。
    if (theType == ZombieType::ZOMBIE_NORMAL)  //0x5227E9
    {
        LoadPlainZombieReanim();
    }
    else if (theType == ZombieType::ZOMBIE_DUCKY_TUBE)  //0x5227F8
    {
        LoadPlainZombieReanim();
    }
    else if (theType == ZombieType::ZOMBIE_TRAFFIC_CONE)  //0x52280B
    {
        LoadPlainZombieReanim();
        ReanimShowPrefix("anim_cone", RENDER_GROUP_NORMAL);
        ReanimShowPrefix("anim_hair", RENDER_GROUP_HIDDEN);
        mHelmType = HelmType::HELMTYPE_TRAFFIC_CONE;
        mHelmHealth = 370;
    }
    else if (theType == ZombieType::ZOMBIE_PAIL)  //0x5228A4
    {
        LoadPlainZombieReanim();
        ReanimShowPrefix("anim_bucket", RENDER_GROUP_NORMAL);
        ReanimShowPrefix("anim_hair", RENDER_GROUP_HIDDEN);
        mHelmType = HelmType::HELMTYPE_PAIL;
        mHelmHealth = 1100;
    }
    else if (theType == ZombieType::ZOMBIE_DOOR)  //0x522939
    {
        mShieldType = ShieldType::SHIELDTYPE_DOOR;
        mShieldHealth = 1100;
        LoadPlainZombieReanim();
        AttachShield();
    }
    else if (theType == ZombieType::ZOMBIE_YETI)  //0x522963
    {
        mBodyHealth = 1350;
        mPhaseCounter = RandRangeInt(1500, 2000);
        mHasObject = true;
        mZombieAttackRect = Rect(20, 0, 50, 115);
    }
    else if (theType == ZombieType::ZOMBIE_LADDER)  //0x52299B
    {
        mBodyHealth = 500;
        mShieldHealth = 500;
        mShieldType = ShieldType::SHIELDTYPE_LADDER;
        mZombieAttackRect = Rect(10, 0, 50, 115);
        if (IsOnBoard())
        {
            mZombiePhase = ZombiePhase::PHASE_LADDER_CARRYING;
            StartWalkAnim(0);
        }
        AttachShield();
    }
    else if (mZombieType == ZombieType::ZOMBIE_BUNGEE)  //0x522A10
    {
        mBodyHealth = 450;
        mAnimFrames = 4;
        mAltitude = BUNGEE_ZOMBIE_HEIGHT + RandRangeInt(0, 150);
        mVelX = 0.0f;
        if (IsOnBoard())
        {
        PickBungeeZombieTarget(-1);
        if (mDead)
        {
            return;
        }
        mZombiePhase = ZombiePhase::PHASE_BUNGEE_DIVING;
        }
        else
        {
        mZombiePhase = ZombiePhase::PHASE_BUNGEE_CUTSCENE;
        mPhaseCounter = RandRangeInt(0, 200);
        }
        PlayZombieReanim("anim_drop", ReanimLoopType::REANIM_LOOP, 0, 24.0f);
        Reanimation* aBodyReanim = mApp->ReanimationGet(mBodyReanimID);
        aBodyReanim->AssignRenderGroupToPrefix("Zombie_bungi_rightarm_lower2", RENDER_GROUP_ARMS);
        aBodyReanim->AssignRenderGroupToPrefix("Zombie_bungi_rightarm_hand2", RENDER_GROUP_ARMS);
        aBodyReanim->AssignRenderGroupToPrefix("Zombie_bungi_leftarm_lower2", RENDER_GROUP_ARMS);
        aBodyReanim->AssignRenderGroupToPrefix("Zombie_bungi_leftarm_hand2", RENDER_GROUP_ARMS);
        aBodyReanim->SetTruncateDisappearingFrames(NULL, false);
        aRenderLayer = RenderLayer::RENDER_LAYER_GRAVE_STONE;
        aRenderOffset = 7;
        mZombieRect = Rect(-20, 22, 110, 94);
        mZombieAttackRect = Rect(0, 0, 0, 0);
        mVariant = false;
    }
    else if (mZombieType == ZombieType::ZOMBIE_FOOTBALL)  //0x522B6E
    {
        mZombieRect = Rect(50, 0, 57, 115);
        ReanimShowPrefix("anim_hair", RENDER_GROUP_HIDDEN);
        mHelmType = HelmType::HELMTYPE_FOOTBALL;
        mHelmHealth = 1400;
        mAnimTicksPerFrame = 6;
        mVariant = false;
    }
    else if (mZombieType == ZombieType::ZOMBIE_DIGGER)  //0x522BCC
    {
        mHelmType = HelmType::HELMTYPE_DIGGER;
        mHelmHealth = 100;
        mVariant = false;
        mHasObject = true;
        mZombieRect = Rect(50, 0, 28, 115);
        Reanimation* aBodyReanim = mApp->ReanimationGet(mBodyReanimID);
        aBodyReanim->SetTruncateDisappearingFrames(NULL, false);
        if (!IsOnBoard())
        {
        mZombiePhase = ZombiePhase::PHASE_DIGGER_CUTSCENE;
        }
        else
        {
        mZombiePhase = ZombiePhase::PHASE_DIGGER_TUNNELING;
        AddAttachedParticle(60, 100, ParticleEffect::PARTICLE_DIGGER_TUNNEL);
        aRenderOffset = 7;
        PlayZombieReanim("anim_dig", ReanimLoopType::REANIM_LOOP_FULL_LAST_FRAME, 0, 12.0f);
        PickRandomSpeed();
        }
    }
    else if (mZombieType == ZombieType::ZOMBIE_POLEVAULTER)  //0x522CB4
    {
        mBodyHealth = 500;
        mAnimTicksPerFrame = 6;
        mZombiePhase = ZombiePhase::PHASE_POLEVAULTER_PRE_VAULT;
        mHasObject = true;
        mVariant = false;
        mPosX = WIDE_BOARD_WIDTH + 70 + Rand(10);
        if (IsOnBoard())
        {
            PlayZombieReanim("anim_run", ReanimLoopType::REANIM_LOOP, 0, 0.0f);
            PickRandomSpeed();
        }
        if (mApp->IsWallnutBowlingLevel())
        {
            mZombieAttackRect = Rect(-229, 0, 270, 115);
        }
        else
        {
            mZombieAttackRect = Rect(-29, 0, 70, 115);
        }
    }
    else if (mZombieType == ZombieType::ZOMBIE_DOLPHIN_RIDER)  //0x522D5C
    {
        mBodyHealth = 500;
        mAnimTicksPerFrame = 6;
        mZombiePhase = ZombiePhase::PHASE_DOLPHIN_WALKING;
        mVariant = false;
        if (IsOnBoard())
        {
            PlayZombieReanim("anim_walkdolphin", ReanimLoopType::REANIM_LOOP, 0, 0.0f);
            PickRandomSpeed();
        }
        SetupWaterTrack("Zombie_dolphinrider_whitewater");  // [1051] 原为小写的 zombie_
        SetupWaterTrack("Zombie_dolphinrider_dolphininwater");  // [1051] 原为小写的 zombie_
    }
    else if (mZombieType == ZombieType::ZOMBIE_GARGANTUAR || mZombieType == ZombieType::ZOMBIE_REDEYE_GARGANTUAR)  //0x523D10
    {
        mWidth = 180;
        mHeight = 180;
        mBodyHealth = 3000;
        mAnimFrames = 24;
        mAnimTicksPerFrame = 8;
        mPosX = WIDE_BOARD_WIDTH + 45 + Rand(10);
        mZombieRect = Rect(-17, -38, 125, 154);
        mZombieAttackRect = Rect(-30, -38, 89, 154);
        mVariant = false;
        aRenderOffset = 8;
        mHasObject = true;
        int aPoleHit = Rand(100);
        int aPoleVariant;
        if (!IsOnBoard() || mBoard->mLevel == 48)
        {
        aPoleVariant = 0;
        }
        else
        {
        aPoleVariant = aPoleHit < 10 ? 2 : aPoleHit < 35 ? 1 : 0;
        }
        Reanimation* aBodyReanim = mApp->ReanimationGet(mBodyReanimID);
        if (aPoleVariant == 2)
        {
        aBodyReanim->SetImageOverride("Zombie_gargantuar_telephonepole", IMAGE_REANIM_ZOMBIE_GARGANTUAR_ZOMBIE);
        }
        else if (aPoleVariant == 1)
        {
        aBodyReanim->SetImageOverride("Zombie_gargantuar_telephonepole", IMAGE_REANIM_ZOMBIE_GARGANTUAR_DUCKXING);
        }
        if (mZombieType == ZombieType::ZOMBIE_REDEYE_GARGANTUAR)
        {
        aBodyReanim->SetImageOverride("anim_head1", IMAGE_REANIM_ZOMBIE_GARGANTUAR_HEAD_REDEYE);
        mBodyHealth = 6000;
        }
    }
    else if (mZombieType == ZombieType::ZOMBIE_ZAMBONI)  //0x522DD3
    {
        mBodyHealth = 1350;
        mAnimFrames = 2;
        mAnimTicksPerFrame = 8;
        mPosX = WIDE_BOARD_WIDTH + Rand(10);
        aRenderOffset = 8;
        PlayZombieReanim("anim_drive", ReanimLoopType::REANIM_LOOP, 0, 12.0f);
        mZombieRect = Rect(0, -13, 153, 140);
        mZombieAttackRect = Rect(10, -13, 133, 140);
        mVariant = false;
    }
    else if (mZombieType == ZombieType::ZOMBIE_CATAPULT)  //0x522E82
    {
        mBodyHealth = 850;
        mPosX = WIDE_BOARD_WIDTH + 25 + Rand(10);
        mSummonCounter = 20;
        if (IsOnBoard())
        {
            PlayZombieReanim("anim_walk", ReanimLoopType::REANIM_LOOP, 0, 5.5f);
        }
        else
        {
            PlayZombieReanim("anim_idle", ReanimLoopType::REANIM_LOOP, 0, 8.0f);
        }
        mZombieRect = Rect(0, -13, 153, 140);
        mZombieAttackRect = Rect(10, -13, 133, 140);
        mVariant = false;
    }
    else if (mZombieType == ZombieType::ZOMBIE_SNORKEL)  //0x522F43
    {
        mZombieRect = Rect(12, 0, 62, 115);
        mZombieAttackRect = Rect(-5, 0, 55, 115);
        SetupWaterTrack("Zombie_snorkle_whitewater");
        SetupWaterTrack("Zombie_snorkle_whitewater2");
        mVariant = false;
        mZombiePhase = ZombiePhase::PHASE_SNORKEL_WALKING;
    }
    else if (mZombieType == ZombieType::ZOMBIE_JACK_IN_THE_BOX)  //0x522FBC
    {
        mBodyHealth = 500;
        mAnimTicksPerFrame = 6;
        int aDistance = 450 + Rand(300);
        if (Rand(20) == 0)  // 早爆的概率
        {
        aDistance /= 3;
        }
        mPhaseCounter = (int)(aDistance / mVelX) * ZOMBIE_LIMP_SPEED_FACTOR;
        mZombieAttackRect = Rect(20, 0, 50, 115);
        if (mApp->IsScaryPotterLevel())
        {
        mPhaseCounter = 10;
        }
        if (IsOnBoard())
        {
        mZombiePhase = ZombiePhase::PHASE_JACK_IN_THE_BOX_RUNNING;
        }
    }
    else if (mZombieType == ZombieType::ZOMBIE_BOBSLED)  //0x523071
    {
        aRenderOffset = 3;
        if (theParentZombie)
        {
        int aPosition = 0;
        while (aPosition < NUM_BOBSLED_FOLLOWERS && theParentZombie->mFollowerZombieID[aPosition] != ZombieID::ZOMBIEID_NULL)
        {
            aPosition++;
        }




























































































        TOD_ASSERT(aPosition < 3);
        theParentZombie->mFollowerZombieID[aPosition] = mBoard->ZombieGetID(this);
        mRelatedZombieID = mBoard->ZombieGetID(theParentZombie);
        mPosX = theParentZombie->mPosX + (aPosition + 1) * 50;
        if (aPosition == 0)
        {
            aRenderOffset = 1;
            mAltitude = 9.0f;
        }
        else if (aPosition == 1)
        {
            aRenderOffset = 2;
            mAltitude = -7.0f;
        }
        else
        {
            aRenderOffset = 0;
            mAltitude = 9.0f;
        }
        }
        else
        {
        mPosX = WIDE_BOARD_WIDTH + 80;
        // [1051] 原为 mZombieRect 写在 mHelmType、mHelmHealth 之前。原版 523129、523133 先写 [edi+0C4h]、[edi+0D0h]，52313D 才写 mZombieRect 的第四个成员
        mHelmType = HelmType::HELMTYPE_BOBSLED;
        mHelmHealth = 300;
        mZombieRect = Rect(-50, 0, 275, 115);
        mAltitude = -10.0f;
        }
        mVelX = 0.6f;
        mZombiePhase = ZombiePhase::PHASE_BOBSLED_SLIDING;
        mPhaseCounter = 500;
        mVariant = false;
        if (theFromWave == Zombie::ZOMBIE_WAVE_CUTSCENE)  // [1051] 原为 mFromWave；原版这里比的是参数（523143 cmp dword ptr [ebp+18h],-2）。mFromWave 在函数开头就等于它，结果相同
        {
        PlayZombieReanim("anim_jump", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 0, 20.0f);
        mApp->ReanimationGet(mBodyReanimID)->mAnimTime = 1.0f;
        mAltitude = 18.0f;
        }
        else if (IsOnBoard())
        {
        PlayZombieReanim("anim_push", ReanimLoopType::REANIM_LOOP, 0, 30.0f);
        }
    }
    else if (theType == ZombieType::ZOMBIE_FLAG)  //0x5231E8
    {
        mHasObject = true;
        LoadPlainZombieReanim();
        Reanimation* aBodyReanim = mApp->ReanimationGet(mBodyReanimID);
        Reanimation* aFlagReanim = mApp->AddReanimation(0.0f, 0.0f, 0, ReanimationType::REANIM_FLAG);
        aFlagReanim->PlayReanim("Zombie_flag", ReanimLoopType::REANIM_LOOP, 0, 15.0f);
        mSpecialHeadReanimID = mApp->ReanimationGetID(aFlagReanim);
        // [1051] 原为 ReanimatorTrackInstance* aTrackInstance = aBodyReanim->GetTrackInstanceByName("Zombie_flaghand"); AttachReanim(aTrackInstance->mAttachmentID, …);
        //        原版先找下标（523259 call 472F30，在压两个 0.0f 之前），没有中间的指针变量，栏位的地址一次算出来：
        //        523260 lea edx,[eax+2*eax] / mov eax,[edi+58h] / shl edx,5 / 523270 lea edi,[edx+eax+40h]。结果相同。
        int aFlagHandTrackIndex = aBodyReanim->FindTrackIndex("Zombie_flaghand");
        AttachReanim(aBodyReanim->mTrackInstances[aFlagHandTrackIndex].mAttachmentID, aFlagReanim, 0.0f, 0.0f);
        aBodyReanim->mFrameBasePose = 0;
        mPosX = WIDE_BOARD_WIDTH;
    }
    else if (mZombieType == ZombieType::ZOMBIE_POGO)  //0x5232A6
    {
        mVariant = false;
        mZombiePhase = ZombiePhase::PHASE_POGO_BOUNCING;
        mPhaseCounter = Rand(POGO_BOUNCE_TIME) + 1;
        mHasObject = true;
        mBodyHealth = 500;
        mZombieAttackRect = Rect(10, 0, 30, 115);
        PlayZombieReanim("anim_pogo", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 0, 40.0f);
        mApp->ReanimationGet(mBodyReanimID)->mAnimTime = 1.0f;
    }
    else if (theType == ZombieType::ZOMBIE_NEWSPAPER)  //0x52333D
    {
        mZombieAttackRect = Rect(20, 0, 50, 115);
        mZombiePhase = ZombiePhase::PHASE_NEWSPAPER_READING;
        mShieldType = ShieldType::SHIELDTYPE_NEWSPAPER;
        mShieldHealth = 150;
        mVariant = false;
        AttachShield();
    }
    else if (theType == ZombieType::ZOMBIE_BALLOON)  //0x523397
    {
        Reanimation* aBodyReanim = mApp->ReanimationGet(mBodyReanimID);
        aBodyReanim->SetTruncateDisappearingFrames(NULL, false);
        if (IsOnBoard())
        {
        mAltitude = 25.0f;
        mZombiePhase = ZombiePhase::PHASE_BALLOON_FLYING;
        PlayZombieReanim("anim_idle", ReanimLoopType::REANIM_LOOP, 0, aBodyReanim->mAnimRate);
        }
        else
        {
        float aAnimRate = RandRangeFloat(8.0f, 10.0f);
        SetAnimRate(aAnimRate);
        }
        Reanimation* aPropellerReanim = mApp->AddReanimation(0.0f, 0.0f, 0, aZombieDef.mReanimationType);
        aPropellerReanim->SetFramesForLayer("Propeller");
        aPropellerReanim->mLoopType = ReanimLoopType::REANIM_LOOP_FULL_LAST_FRAME;
        aPropellerReanim->AttachToAnotherReanimation(aBodyReanim, "hat");
        mFlyingHealth = 20;
        mZombieRect = Rect(36, 30, 42, 115);
        mZombieAttackRect = Rect(20, 30, 50, 115);
        mVariant = false;
    }
    else if (theType == ZombieType::ZOMBIE_DANCER)  //0x5234DF
    {
        if (!IsOnBoard())
        {
            PlayZombieReanim("anim_moonwalk", ReanimLoopType::REANIM_LOOP, 0, 12.0f);
        }
        else
        {
            // [1051] 原为 mVelX = 0.5f 写在 mPhaseCounter 之前；原版这个浮点写入在 Rand 的调用之后（52350E fstp dword ptr [edi+34h]，紧接着是 PlayZombieReanim 的 fld 24.0）
            mZombiePhase = ZombiePhase::PHASE_DANCER_DANCING_IN;
            mPhaseCounter = 300 + Rand(12);
            mVelX = 0.5f;
            PlayZombieReanim("anim_moonwalk", ReanimLoopType::REANIM_LOOP, 0, 24.0f);
        }
        mBodyHealth = 500;
        mVariant = false;
    }
    else if (theType == ZombieType::ZOMBIE_BACKUP_DANCER)  //0x523541
    {
        if (!IsOnBoard())
        {
            PlayZombieReanim("anim_armraise", ReanimLoopType::REANIM_LOOP, 0, 12.0f);
        }
        mZombiePhase = ZombiePhase::PHASE_DANCER_DANCING_LEFT;
        mVariant = false;
    }
    else if (mZombieType == ZombieType::ZOMBIE_IMP)  //0x523576
    {
        if (!IsOnBoard())
        {
            PlayZombieReanim("anim_walk", ReanimLoopType::REANIM_LOOP, 0, 12.0f);
        }
        if (mApp->IsIZombieLevel())
        {
            mBodyHealth = 70;
        }
    }
    else if (mZombieType == ZombieType::ZOMBIE_BOSS)  //0x5235BE
    {
        mPosX = 0.0f;
        mPosY = 0.0f;
        mZombieRect = Rect(700, 80, 90, 430);
        mZombieAttackRect = Rect(0, 0, 0, 0);
        aRenderLayer = RenderLayer::RENDER_LAYER_TOP;
        // 原为 mBodyHealth = mApp->IsAdventureMode() ? 40000 : 60000;。IsAdventureMode 是 if／else 时（LawnApp.cpp），这一句也要写成
        //        if／else 两句才是原版的 523612 mov edx,[ecx+7F8h] / neg edx / sbb edx,edx / and edx,4E20h / add edx,9C40h（?: 的写法是 cmp / sete al / neg al / sbb / and -20000 / add 60000）
        if (mApp->IsAdventureMode())
        {
            mBodyHealth = 40000;
        }
        else
        {
            mBodyHealth = 60000;
        }
        if (IsOnBoard())
        {
            PlayZombieReanim("anim_enter", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 0, 12.0f);
            mSummonCounter = 500;
            mBossHeadCounter = 5000;
            mZombiePhase = ZombiePhase::PHASE_BOSS_ENTER;
        }
        else
        {
            PlayZombieReanim("anim_head_idle", ReanimLoopType::REANIM_LOOP, 0, 12.0f);
        }
        BossSetupReanim();
    }
    else if (theType == ZombieType::ZOMBIE_PEA_HEAD)  //0x52369B
    {
        LoadPlainZombieReanim();
        ReanimShowPrefix("anim_hair", RENDER_GROUP_HIDDEN);
        ReanimShowPrefix("anim_head2", RENDER_GROUP_HIDDEN);
        Reanimation* aBodyReanim = mApp->ReanimationGet(mBodyReanimID);
        if (IsOnBoard())
        {
        aBodyReanim->SetFramesForLayer("anim_walk2");
        }
        ReanimatorTrackInstance* aTrackInstance = aBodyReanim->GetTrackInstanceByName("anim_head1");
        aTrackInstance->mImageOverride = IMAGE_BLANK;
        Reanimation* aHeadReanim = mApp->AddReanimation(0.0f, 0.0f, 0, ReanimationType::REANIM_PEASHOOTER);
        aHeadReanim->PlayReanim("anim_head_idle", ReanimLoopType::REANIM_LOOP, 0, 15.0f);
        mSpecialHeadReanimID = mApp->ReanimationGetID(aHeadReanim);
        AttachEffect* aAttachEffect = AttachReanim(aTrackInstance->mAttachmentID, aHeadReanim, 0.0f, 0.0f);
        aBodyReanim->mFrameBasePose = 0;
        TodScaleRotateTransformMatrix(aAttachEffect->mOffset, 65.0f, -5.0f, 0.2f, -1.0f, 1.0f);
        mPhaseCounter = 150;
        mVariant = false;
    }
    else if (theType == ZombieType::ZOMBIE_WALLNUT_HEAD)  //0x523719
    {
        LoadPlainZombieReanim();
        ReanimShowPrefix("anim_hair", RENDER_GROUP_HIDDEN);
        ReanimShowPrefix("anim_head", RENDER_GROUP_HIDDEN);
        ReanimShowPrefix("Zombie_tie", RENDER_GROUP_HIDDEN);
        Reanimation* aBodyReanim = mApp->ReanimationGet(mBodyReanimID);
        ReanimatorTrackInstance* aTrackInstance = aBodyReanim->GetTrackInstanceByName("Zombie_body");
        Reanimation* aHeadReanim = mApp->AddReanimation(0.0f, 0.0f, 0, ReanimationType::REANIM_WALLNUT);
        aHeadReanim->PlayReanim("anim_idle", ReanimLoopType::REANIM_LOOP, 0, 15.0f);
        mSpecialHeadReanimID = mApp->ReanimationGetID(aHeadReanim);
        AttachEffect* aAttachEffect = AttachReanim(aTrackInstance->mAttachmentID, aHeadReanim, 0.0f, 0.0f);
        aBodyReanim->mFrameBasePose = 0;
        TodScaleRotateTransformMatrix(aAttachEffect->mOffset, 50.0f, 0.0f, 0.2f, -0.8f, 0.8f);
        mHelmType = HelmType::HELMTYPE_WALLNUT;
        mHelmHealth = 1100;
        mVariant = false;
    }
    else if (theType == ZombieType::ZOMBIE_TALLNUT_HEAD)  //0x523842
    {
        LoadPlainZombieReanim();
        ReanimShowPrefix("anim_hair", RENDER_GROUP_HIDDEN);
        ReanimShowPrefix("anim_head", RENDER_GROUP_HIDDEN);
        ReanimShowPrefix("Zombie_tie", RENDER_GROUP_HIDDEN);
        Reanimation* aBodyReanim = mApp->ReanimationGet(mBodyReanimID);
        ReanimatorTrackInstance* aTrackInstance = aBodyReanim->GetTrackInstanceByName("Zombie_body");
        Reanimation* aHeadReanim = mApp->AddReanimation(0.0f, 0.0f, 0, ReanimationType::REANIM_TALLNUT);
        aHeadReanim->PlayReanim("anim_idle", ReanimLoopType::REANIM_LOOP, 0, 15.0f);
        mSpecialHeadReanimID = mApp->ReanimationGetID(aHeadReanim);
        AttachEffect* aAttachEffect = AttachReanim(aTrackInstance->mAttachmentID, aHeadReanim, 0.0f, 0.0f);
        aBodyReanim->mFrameBasePose = 0;
        TodScaleRotateTransformMatrix(aAttachEffect->mOffset, 37.0f, 0.0f, 0.2f, -0.8f, 0.8f);
        mHelmType = HelmType::HELMTYPE_TALLNUT;
        mHelmHealth = 2200;
        mVariant = false;
        mPosX += 30.0f;
    }
    else if (mZombieType == ZombieType::ZOMBIE_JALAPENO_HEAD)  //0x523977
    {
        LoadPlainZombieReanim();
        ReanimShowPrefix("anim_hair", RENDER_GROUP_HIDDEN);
        ReanimShowPrefix("anim_head", RENDER_GROUP_HIDDEN);
        ReanimShowPrefix("Zombie_tie", RENDER_GROUP_HIDDEN);
        Reanimation* aBodyReanim = mApp->ReanimationGet(mBodyReanimID);
        ReanimatorTrackInstance* aTrackInstance = aBodyReanim->GetTrackInstanceByName("Zombie_body");
        Reanimation* aHeadReanim = mApp->AddReanimation(0.0f, 0.0f, 0, ReanimationType::REANIM_JALAPENO);
        aHeadReanim->PlayReanim("anim_idle", ReanimLoopType::REANIM_LOOP, 0, 15.0f);
        mSpecialHeadReanimID = mApp->ReanimationGetID(aHeadReanim);
        AttachEffect* aAttachEffect = AttachReanim(aTrackInstance->mAttachmentID, aHeadReanim, 0.0f, 0.0f);
        aBodyReanim->mFrameBasePose = 0;
        TodScaleRotateTransformMatrix(aAttachEffect->mOffset, 55.0f, -5.0f, 0.2f, -1.0f, 1.0f);
        mVariant = false;
        mBodyHealth = 500;
        int aDistance = 275 + Rand(175);
        mPhaseCounter = (int)(aDistance / mVelX) * ZOMBIE_LIMP_SPEED_FACTOR;
    }
    else if (theType == ZombieType::ZOMBIE_GATLING_HEAD)  //0x523ABA
    {
        LoadPlainZombieReanim();
        ReanimShowPrefix("anim_hair", RENDER_GROUP_HIDDEN);
        ReanimShowPrefix("anim_head2", RENDER_GROUP_HIDDEN);
        Reanimation* aBodyReanim = mApp->ReanimationGet(mBodyReanimID);
        if (IsOnBoard())
        {
        aBodyReanim->SetFramesForLayer("anim_walk2");
        }
        ReanimatorTrackInstance* aTrackInstance = aBodyReanim->GetTrackInstanceByName("anim_head1");
        aTrackInstance->mImageOverride = IMAGE_BLANK;
        Reanimation* aHeadReanim = mApp->AddReanimation(0.0f, 0.0f, 0, ReanimationType::REANIM_GATLINGPEA);
        aHeadReanim->PlayReanim("anim_head_idle", ReanimLoopType::REANIM_LOOP, 0, 15.0f);
        mSpecialHeadReanimID = mApp->ReanimationGetID(aHeadReanim);
        AttachEffect* aAttachEffect = AttachReanim(aTrackInstance->mAttachmentID, aHeadReanim, 0.0f, 0.0f);
        aBodyReanim->mFrameBasePose = 0;
        TodScaleRotateTransformMatrix(aAttachEffect->mOffset, 65.0f, -5.0f, 0.2f, -1.0f, 1.0f);
        mPhaseCounter = 150;
        mVariant = false;
    }
    else if (theType == ZombieType::ZOMBIE_SQUASH_HEAD)  //0x523BE7
    {
        LoadPlainZombieReanim();
        ReanimShowPrefix("anim_hair", RENDER_GROUP_HIDDEN);
        ReanimShowPrefix("anim_head2", RENDER_GROUP_HIDDEN);
        Reanimation* aBodyReanim = mApp->ReanimationGet(mBodyReanimID);
        if (IsOnBoard())
        {
        aBodyReanim->SetFramesForLayer("anim_walk2");
        }
        ReanimatorTrackInstance* aTrackInstance = aBodyReanim->GetTrackInstanceByName("anim_head1");
        aTrackInstance->mImageOverride = IMAGE_BLANK;
        Reanimation* aHeadReanim = mApp->AddReanimation(0.0f, 0.0f, 0, ReanimationType::REANIM_SQUASH);
        aHeadReanim->PlayReanim("anim_idle", ReanimLoopType::REANIM_LOOP, 0, 15.0f);
        mSpecialHeadReanimID = mApp->ReanimationGetID(aHeadReanim);
        AttachEffect* aAttachEffect = AttachReanim(aTrackInstance->mAttachmentID, aHeadReanim, 0.0f, 0.0f);
        aBodyReanim->mFrameBasePose = 0;
        TodScaleRotateTransformMatrix(aAttachEffect->mOffset, 55.0f, -15.0f, 0.2f, -0.75f, 0.75f);
        mZombiePhase = ZombiePhase::PHASE_SQUASH_PRE_LAUNCH;
        mVariant = false;
    }

    if (IsOnBoard() && mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_ZOMBIQUARIUM)
    {
        float aAnimRate = RandRangeFloat(8.0f, 10.0f);
        PlayZombieReanim("anim_aquarium_swim", ReanimLoopType::REANIM_LOOP, 0, aAnimRate);

        mZombieHeight = ZombieHeight::HEIGHT_ZOMBIQUARIUM;
        mZombiePhase = ZombiePhase::PHASE_ZOMBIQUARIUM_DRIFT;
        mPhaseCounter = 200;
        mBodyHealth = 200;
        mSummonCounter = RandRangeInt(200, 400);
    }

    if (mApp->IsLittleTroubleLevel() && (IsOnBoard() || theFromWave == Zombie::ZOMBIE_WAVE_CUTSCENE))
    {
        mScaleZombie = 0.5f;
        mBodyHealth /= 4;
        mHelmHealth /= 4;
        mShieldHealth /= 4;
        mFlyingHealth /= 4;
    }

    UpdateAnimSpeed();
    if (mVariant)
    {
        ReanimShowPrefix("anim_tongue", RENDER_GROUP_NORMAL);
    }

    mBodyMaxHealth = mBodyHealth;
    mHelmMaxHealth = mHelmHealth;
    mShieldMaxHealth = mShieldHealth;
    mFlyingMaxHealth = mFlyingHealth;
    mDead = false;
    mX = (int)mPosX;
    mY = (int)mPosY;
    mRenderOrder = Board::MakeRenderOrder(aRenderLayer, mRow, aRenderOffset);
    if (mZombieHeight == ZombieHeight::HEIGHT_ZOMBIQUARIUM)
    {
        mBodyMaxHealth = 300;
    }

    if (IsOnBoard())
    {
        PlayZombieAppearSound();
        StartZombieSound();
    }

    UpdateReanim();
}
















































//0x524040
void Zombie::SetupDoorArms(Reanimation* aReanim, bool theShow)
{
    int aArmGroup = RENDER_GROUP_NORMAL;
    int aDoorGroup = RENDER_GROUP_HIDDEN;
    if (theShow)
    {
        aArmGroup = RENDER_GROUP_HIDDEN;
        aDoorGroup = RENDER_GROUP_NORMAL;
    }

    aReanim->AssignRenderGroupToPrefix("Zombie_outerarm_hand", aArmGroup);
    aReanim->AssignRenderGroupToPrefix("Zombie_outerarm_lower", aArmGroup);
    aReanim->AssignRenderGroupToPrefix("Zombie_outerarm_upper", aArmGroup);
    aReanim->AssignRenderGroupToPrefix("anim_innerarm", aArmGroup);

    aReanim->AssignRenderGroupToPrefix("Zombie_outerarm_screendoor", aDoorGroup);
    aReanim->AssignRenderGroupToPrefix("Zombie_innerarm_screendoor", aDoorGroup);
    aReanim->AssignRenderGroupToPrefix("Zombie_innerarm_screendoor_hand", aDoorGroup);
}

void Zombie::SetupReanimLayers(Reanimation* aReanim, ZombieType theZombieType)  //0x5240B0
{
    aReanim->AssignRenderGroupToPrefix("anim_cone", RENDER_GROUP_HIDDEN);
    aReanim->AssignRenderGroupToPrefix("anim_bucket", RENDER_GROUP_HIDDEN);
    aReanim->AssignRenderGroupToPrefix("anim_screendoor", RENDER_GROUP_HIDDEN);
    aReanim->AssignRenderGroupToPrefix("Zombie_flaghand", RENDER_GROUP_HIDDEN);
    aReanim->AssignRenderGroupToPrefix("Zombie_duckytube", RENDER_GROUP_HIDDEN);
    aReanim->AssignRenderGroupToPrefix("anim_tongue", RENDER_GROUP_HIDDEN);
    aReanim->AssignRenderGroupToPrefix("Zombie_mustache", RENDER_GROUP_HIDDEN);
    SetupDoorArms(aReanim, false);

    if (theZombieType == ZombieType::ZOMBIE_TRAFFIC_CONE)
    {
        aReanim->AssignRenderGroupToPrefix("anim_cone", RENDER_GROUP_NORMAL);
        aReanim->AssignRenderGroupToPrefix("anim_hair", RENDER_GROUP_HIDDEN);
    }
    else if (theZombieType == ZombieType::ZOMBIE_PAIL)
    {
        aReanim->AssignRenderGroupToPrefix("anim_bucket", RENDER_GROUP_NORMAL);
        aReanim->AssignRenderGroupToPrefix("anim_hair", RENDER_GROUP_HIDDEN);
    }
    else if (theZombieType == ZombieType::ZOMBIE_DOOR)
    {
        SetupDoorArms(aReanim, true);
    }
    else if (theZombieType == ZombieType::ZOMBIE_NEWSPAPER)
    {
        aReanim->AssignRenderGroupToPrefix("Zombie_paper_paper", RENDER_GROUP_HIDDEN);
    }
    else if (theZombieType == ZombieType::ZOMBIE_FLAG)
    {
        aReanim->AssignRenderGroupToPrefix("anim_innerarm", RENDER_GROUP_HIDDEN);
        aReanim->AssignRenderGroupToTrack("Zombie_flaghand", RENDER_GROUP_NORMAL);
        aReanim->AssignRenderGroupToTrack("Zombie_innerarm_screendoor", RENDER_GROUP_NORMAL);
    }
    else if (theZombieType == ZombieType::ZOMBIE_DUCKY_TUBE)
    {
        aReanim->AssignRenderGroupToPrefix("Zombie_duckytube", RENDER_GROUP_NORMAL);
    }
}

//0x524210
void Zombie::ShowDoorArms(bool theShow)
{
    Reanimation* aBodyReanim = mApp->ReanimationTryToGet(mBodyReanimID);  // [1051] 原为 ReanimationGet

    if (aBodyReanim)
    {
        SetupDoorArms(aBodyReanim, theShow);

        if (!mHasArm)
        {

            ReanimShowPrefix("Zombie_outerarm_lower", RENDER_GROUP_HIDDEN);
            ReanimShowPrefix("Zombie_outerarm_hand", RENDER_GROUP_HIDDEN);
        }
    }
}

void Zombie::ReanimIgnoreClipRect(const char* theTrackName, bool theIgnoreClipRect)  //0x524280
{
    Reanimation* aBodyReanim = mApp->ReanimationTryToGet(mBodyReanimID);  // [1051] 原为 ReanimationGet

    if (aBodyReanim == NULL)
        return;



    for (int i = 0; i < aBodyReanim->mDefinition->mTrackCount; i++)
    {
        ReanimatorTrack* aTrack = &aBodyReanim->mDefinition->mTracks[i];  // [1051] 原为直接写 mTracks[i].mName 与 mTrackInstances[i].mIgnoreClipRect；原版先取两个元素的位址
        ReanimatorTrackInstance* aTrackInstance = &aBodyReanim->mTrackInstances[i];

        if (stricmp(aTrack->mName, theTrackName) == 0)
        {
            aTrackInstance->mIgnoreClipRect = theIgnoreClipRect;
        }
    }
}

//0x524310
void Zombie::ReanimReenableClipping()
{
    Reanimation* aBodyReanim = mApp->ReanimationTryToGet(mBodyReanimID);  // [1051] 原为 ReanimationGet
    if (aBodyReanim == NULL)
        return;

    for (int i = 0; i < aBodyReanim->mDefinition->mTrackCount; i++)
    {
        aBodyReanim->mTrackInstances[i].mIgnoreClipRect = false;
    }
}




//0x524370
void Zombie::LoadPlainZombieReanim()
{
    mZombieAttackRect = Rect(20, 0, 50, 115);
    Reanimation* aBodyReanim = mApp->ReanimationTryToGet(mBodyReanimID);  // [1051] 原为 ReanimationGet
    if (aBodyReanim == NULL)
        return;

    SetupReanimLayers(aBodyReanim, mZombieType);
    if (mBoard)
    {
        EnableMustache(mBoard->mMustacheMode);
        EnableFuture(mBoard->mFutureMode);
    }

    // [1051] 条件先存进 bool 再判断（编出来的指令与直接写在 if 里相同）：原版 52441D 起 call 5331C0（ReanimShowPrefix）；
    //        直接写在 if 里时，这里编出来 ReanimShowPrefix 会被内联进来（推测这一处的热度较高）。
    bool aInPool = (mBoard && mBoard->mPlantRow[mRow] == PlantRowType::PLANTROW_POOL) || mZombieType == ZombieType::ZOMBIE_DUCKY_TUBE;
    if (aInPool)
    {
        ReanimShowPrefix("zombie_duckytube", RENDER_GROUP_NORMAL);
        ReanimIgnoreClipRect("Zombie_duckytube", true);
        ReanimIgnoreClipRect("Zombie_outerarm_hand", true);
        ReanimIgnoreClipRect("Zombie_innerarm3", true);
        SetupWaterTrack("Zombie_whitewater");
        SetupWaterTrack("Zombie_whitewater2");
    }
}














//0x524470
Reanimation* Zombie::LoadReanim(ReanimationType theReanimationType)
{
    Reanimation* aBodyReanim = mApp->AddReanimation(0.0f, 0.0f, 0, theReanimationType);
    mBodyReanimID = mApp->ReanimationGetID(aBodyReanim);

    aBodyReanim->mLoopType = ReanimLoopType::REANIM_LOOP;
    aBodyReanim->mIsAttachment = true;

    if (!IsOnBoard())
    {
        int aIdleHit = Rand(4);

        if (aIdleHit > 0 && aBodyReanim->TrackExists("anim_idle2"))
        {
            float aRanimRate = RandRangeFloat(12.0f, 24.0f);
            PlayZombieReanim("anim_idle2", ReanimLoopType::REANIM_LOOP, 0, aRanimRate);
        }
        else if (aBodyReanim->TrackExists("anim_idle"))
        {
            float aRanimRate = RandRangeFloat(12.0f, 18.0f);
            PlayZombieReanim("anim_idle", ReanimLoopType::REANIM_LOOP, 0, aRanimRate);
        }

        // [1051] 原为 RandRangeFloat(0.0f, 0.99f)（内联之后多出 fsub qword ptr [0.0] / fstp / fld / fadd qword ptr [0.0]）。原版直接传 0.99f：
        aBodyReanim->mAnimTime = Rand(0.99f);  //        52455A fld dword ptr [679B1Ch]（0.99f）/ push ecx / fstp [esp] / call 5AF410（Rand(float)）/ 524569 fstp dword ptr [ebx+4]。加减 0 不改变数值，结果相同。
    }
    else
    {
        StartWalkAnim(0);
    }

    return aBodyReanim;
}

int Zombie::CountBungeesTargetingSunFlowers()  //0x524590
{
    int aCount = 0;

    for (Zombie* aZombie = NULL; mBoard->IterateZombies(aZombie); )
    {
        if (aZombie->IsDeadOrDying())
        {
            continue;
        }

        if (aZombie->mZombieType != ZombieType::ZOMBIE_BUNGEE)
        {
            continue;
        }

        if (aZombie->mTargetCol == -1)
        {
            continue;
        }

        Plant* aPlant = mBoard->GetTopPlantAt(aZombie->mTargetCol, aZombie->mRow, PlantPriority::TOPPLANT_BUNGEE_ORDER);

        if (aPlant == NULL || !aPlant->MakesSun())
        {
            continue;
        }

        aCount++;
    }

    return aCount;
}













































//0x5246A0
void Zombie::PickBungeeZombieTarget(int theColumn)  // 名字照测试版 PDB：aAllowSunFlowerTarget→aAllowSunflowerTarget
{
    int aBungeeCount = CountBungeesTargetingSunFlowers();  // 说明见档尾（Zombie::PickBungeeZombieTarget）
    bool aAllowSunflowerTarget = true;
    if (aBungeeCount == mBoard->CountSunFlowers() - 1)
    {




        aAllowSunflowerTarget = false;
    }

    TodWeightedGridArray aPicks[GRIDSIZEX * MAX_GRIDSIZEY];
    int aPickCount = 0;

    for (int x = 0; x < GRIDSIZEX; x++)
    {
        if (theColumn != -1 && theColumn != x)  // 限制仅能在 theColumn 列寻找目标，除非 theColumn 为 -1
        {
            continue;
        }

        for (int y = 0; y < MAX_GRIDSIZEY; y++)
        {
            int aWeight = 1;

            if (mBoard->GetGraveStoneAt(x, y))
            {
                continue;
            }

            if (mBoard->mGridSquareType[x][y] == GridSquareType::GRIDSQUARE_DIRT)
            {
                continue;
            }

            Plant* aPlant = mBoard->GetTopPlantAt(x, y, PlantPriority::TOPPLANT_BUNGEE_ORDER);

            if (aPlant)
            {
                if (!aAllowSunflowerTarget && aPlant->MakesSun())
                {
                    continue;
                }


                if (aPlant->mSeedType == SeedType::SEED_GRAVEBUSTER || aPlant->mSeedType == SeedType::SEED_COBCANNON)
                {
                    continue;
                }



                aWeight = 10000;
            }

            if (!mBoard->BungeeIsTargetingCell(x, y))
            {
                aPicks[aPickCount].mX = x;
                aPicks[aPickCount].mY = y;
                aPicks[aPickCount].mWeight = aWeight;




                aPickCount++;
            }
        }
    }
    if (aPickCount == 0)
    {

        DieNoLoot();
        return;
    }

    TodWeightedGridArray* aGrid = TodPickFromWeightedGridArray(aPicks, aPickCount);
    mTargetCol = aGrid->mX;
    SetRow(aGrid->mY);

    mPosX = mBoard->GridToPixelX(mTargetCol, mRow);
    mPosY = GetPosYBasedOnRow(mRow);
}

void Zombie::BungeeDropZombie(Zombie* theDroppedZombie, int theGridX, int theGridY)  //0x524970
{
    mTargetCol = theGridX;
    SetRow(theGridY);
    mPosX = mBoard->GridToPixelX(mTargetCol, mRow);
    mPosY = GetPosYBasedOnRow(mRow);
    PlayZombieReanim("anim_raise", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 0, 36.0f);

    mRelatedZombieID = mBoard->ZombieGetID(theDroppedZombie);
    theDroppedZombie->mPosX = mPosX - 15.0f;
    theDroppedZombie->SetRow(theGridY);
    theDroppedZombie->mPosY = GetPosYBasedOnRow(theGridY);
    theDroppedZombie->mZombieHeight = ZombieHeight::HEIGHT_GETTING_BUNGEE_DROPPED;
    theDroppedZombie->PlayZombieReanim("anim_idle", ReanimLoopType::REANIM_LOOP, 0, 0.0f);
    theDroppedZombie->mRenderOrder = mRenderOrder + 1;
}

void Zombie::PickRandomSpeed()  //0x524A70
{
    if (mZombiePhase == ZombiePhase::PHASE_SNORKEL_WALKING_IN_POOL)  // Corrected against PvZ 1.0.0.1051 binary: phase 0x3B is snorkel walking in pool.
    {
        mVelX = 0.3f;
    }
    else if (mZombiePhase == ZombiePhase::PHASE_DIGGER_WALKING)
    {
        if (mApp->IsIZombieLevel())
        {
            mVelX = 0.23f;
        }
        else
        {
            mVelX = 0.12f;
        }
    }
    else if (mZombieType == ZombieType::ZOMBIE_IMP && mApp->IsIZombieLevel())
    {
        mVelX = 0.9f;
    }
    else if (mZombiePhase == ZombiePhase::PHASE_YETI_RUNNING)
    {
        mVelX = 0.8f;
    }
    else if (mZombieType == ZombieType::ZOMBIE_YETI)
    {
        mVelX = 0.4f;
    }
    else if (mZombieType == ZombieType::ZOMBIE_DANCER ||
        mZombieType == ZombieType::ZOMBIE_BACKUP_DANCER ||
        mZombieType == ZombieType::ZOMBIE_POGO ||
        mZombieType == ZombieType::ZOMBIE_FLAG)
    {
        mVelX = 0.45f;
    }
    else if (mZombiePhase == ZombiePhase::PHASE_DIGGER_TUNNELING ||
        mZombiePhase == ZombiePhase::PHASE_POLEVAULTER_PRE_VAULT ||
        mZombieType == ZombieType::ZOMBIE_FOOTBALL ||
        mZombieType == ZombieType::ZOMBIE_SNORKEL ||
        mZombieType == ZombieType::ZOMBIE_JACK_IN_THE_BOX)
    {
        mVelX = RandRangeFloat(0.66f, 0.68f);
    }

    else if (mZombiePhase == ZombiePhase::PHASE_LADDER_CARRYING || mZombieType == ZombieType::ZOMBIE_SQUASH_HEAD)
    {
        mVelX = RandRangeFloat(0.79f, 0.81f);
    }
    else if (mZombiePhase == ZombiePhase::PHASE_NEWSPAPER_MAD ||
        mZombiePhase == ZombiePhase::PHASE_DOLPHIN_WALKING ||
        mZombiePhase == ZombiePhase::PHASE_DOLPHIN_WALKING_WITHOUT_DOLPHIN)
    {
        mVelX = RandRangeFloat(0.89f, 0.91f);
    }
    else
    {




        // Corrected against PvZ 1.0.0.1051 binary: default upper bound is 0.37f.
        mVelX = RandRangeFloat(0.23f, 0.37f);

        if (mVelX < 0.3)  // [1051] 原为 0.3f。原版和 double 的 0.3 比较（0x524BAA fcomp qword [0x679658]）
        {
            mAnimTicksPerFrame = 12;
        }
        else
        {
            mAnimTicksPerFrame = 15;
        }
    }

    UpdateAnimSpeed();
}


//0x524C70
void Zombie::BungeeStealTarget()
{
    PlayZombieReanim("anim_grab", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 20, 24.0f);

    Plant* aPlant = mBoard->GetTopPlantAt(mTargetCol, mRow, PlantPriority::TOPPLANT_BUNGEE_ORDER);
    if (aPlant && !aPlant->NotOnGround())
    {
        TOD_ASSERT(aPlant->mSeedType != SEED_GRAVEBUSTER);  // 断言原文照测试版 526880

        if (aPlant->mSeedType != SeedType::SEED_COBCANNON)  // [1051] 原版只排除玉米加农炮
        {
            mTargetPlantID = (PlantID)mBoard->mPlants.DataArrayGetID(aPlant);
            aPlant->mOnBungeeState = PlantOnBungeeState::GETTING_GRABBED_BY_BUNGEE;
            mRenderOrder = Board::MakeRenderOrder(RenderLayer::RENDER_LAYER_PROJECTILE, mRow, 0);
        }
    }
}
void Zombie::BungeeLiftTarget()  //0x524D70
{
    PlayZombieReanim("anim_raise", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 0, 36.0f);
    
    Plant* aPlant = mBoard->mPlants.DataArrayTryToGet((unsigned int)mTargetPlantID);
    if (aPlant == NULL)
        return;

#ifdef DO_FIX_BUGS
    for (Zombie* aZombie = NULL; mBoard->IterateZombies(aZombie); )
    {
        if (aZombie->mZombieType == ZombieType::ZOMBIE_BUNGEE && aZombie != this && aZombie->mTargetPlantID == mTargetPlantID)
        {
            aZombie->mTargetPlantID = PlantID::PLANTID_NULL;  // 修复类似于 IZ 蹦极刷阳光的 Bug
        }
    }
#endif

    aPlant->mOnBungeeState = PlantOnBungeeState::RISING_WITH_BUNGEE;
    mApp->PlayFoley(FoleyType::FOLEY_FLOOP);
    
    Reanimation* aPlantReanim = mApp->ReanimationTryToGet(aPlant->mBodyReanimID);
    if (aPlantReanim)
    {
        aPlantReanim->mAnimRate = 0.1f;
    }

    if (aPlant->mSeedType == SeedType::SEED_CATTAIL && mBoard->GetTopPlantAt(mTargetCol, mRow, PlantPriority::TOPPLANT_ONLY_PUMPKIN))
    {
        mBoard->NewPlant(mTargetCol, mRow, SeedType::SEED_LILYPAD, SeedType::SEED_NONE);
    }

    if (mApp->IsIZombieLevel())
    {
        mBoard->mChallenge->IZombiePlantDropRemainingSun(aPlant);
    }
}
void Zombie::BungeeLanding()  //0x524EF0
{
    if (mZombiePhase == ZombiePhase::PHASE_BUNGEE_DIVING && mAltitude < 1500.0f && !mApp->IsFinalBossLevel())
    {
        mApp->PlayFoley(FoleyType::FOLEY_BUNGEE_SCREAM);
        mZombiePhase = ZombiePhase::PHASE_BUNGEE_DIVING_SCREAMING;
    }

    if (mAltitude > 40.0f)
        return;


    
    Plant* aPlant = mBoard->FindUmbrellaPlant(mTargetCol, mRow);

    if (aPlant)
    {
        mApp->PlaySample(SOUND_BOING);
        mApp->PlayFoley(FoleyType::FOLEY_UMBRELLA);
        aPlant->DoSpecial();

        mZombiePhase = ZombiePhase::PHASE_BUNGEE_RISING;
        mRenderOrder = Board::MakeRenderOrder(RenderLayer::RENDER_LAYER_TOP, 0, 1);
        mHitUmbrella = true;

        return;
    }



    // [1051] 原无这一句。原版 52505F～525099 是内联的 GetTopPlantAt（cmp esi,8 / ja、cmp edi,5 / ja、IsWallnutBowlingLevel、
    //        IsInShovelTutorial、lea ebx,[esp+18h] / call 40D2A0 GetPlantsOnLawn），结果没有用到（框架多 10h）；测试版第 1479 行是同一个呼叫（push 2 = TOPPLANT_BUNGEE_ORDER）
    mBoard->GetTopPlantAt(mTargetCol, mRow, PlantPriority::TOPPLANT_BUNGEE_ORDER);


























    if (mAltitude > 0.0f)
        return;


    mAltitude = 0.0f;
    // [1051] 原为 mBoard->ZombieTryToGet(mRelatedZombieID)。原版这里直接呼叫 DataArray<Zombie>::DataArrayTryToGet：
    //        5250BE add edx,90h（&mBoard->mZombies）/ 5250C4 call 41DE20，不经过 Board::ZombieTryToGet（41C7F0）。结果相同
    Zombie* aZombie = mBoard->mZombies.DataArrayTryToGet((unsigned int)mRelatedZombieID);

    if (aZombie)  // 存在关联的僵尸时，释放空投的僵尸
    {
        aZombie->mZombieHeight = ZombieHeight::HEIGHT_ZOMBIE_NORMAL;
        aZombie->StartWalkAnim(0);

        mRelatedZombieID = ZombieID::ZOMBIEID_NULL;
        mZombiePhase = ZombiePhase::PHASE_BUNGEE_RISING;
        PlayZombieReanim("anim_raise", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 0, 36.0f);
        return;
    }

    mZombiePhase = ZombiePhase::PHASE_BUNGEE_AT_BOTTOM;  // 不存在关联的僵尸时，开始偷取植物
    mPhaseCounter = 300;

    PlayZombieReanim("anim_idle", ReanimLoopType::REANIM_LOOP, 5, 24.0f);


    Reanimation* aBodyReanim = mApp->ReanimationGet(mBodyReanimID);
    aBodyReanim->mAnimTime = 0.5f;
}

void Zombie::UpdateZombieBungee()  //0x525180
{
    if (IsDeadOrDying() || IsImmobilizied())
        return;

    if (mZombiePhase == ZombiePhase::PHASE_BUNGEE_DIVING || mZombiePhase == ZombiePhase::PHASE_BUNGEE_DIVING_SCREAMING)
    {
        float aOldAltitude = mAltitude;
        mAltitude -= 8.0f;
        if (mAltitude <= BUNGEE_ZOMBIE_HEIGHT - 404.0f && aOldAltitude > BUNGEE_ZOMBIE_HEIGHT - 404.0f && mRelatedZombieID == ZombieID::ZOMBIEID_NULL)
        {
            mApp->PlayFoley(FoleyType::FOLEY_GRASSSTEP);  // 靶子扎地的音效
        }

        BungeeLanding();
    }
    else if (mZombiePhase == ZombiePhase::PHASE_BUNGEE_AT_BOTTOM)
    {
        if (mPhaseCounter <= 0)
        {
            BungeeStealTarget();
            mZombiePhase = ZombiePhase::PHASE_BUNGEE_GRABBING;
        }
    }
    else if (mZombiePhase == ZombiePhase::PHASE_BUNGEE_GRABBING)
    {
        Reanimation* aBodyReanim = mApp->ReanimationGet(mBodyReanimID);
        if (aBodyReanim->mLoopCount > 0)
        {
            BungeeLiftTarget();
            mZombiePhase = ZombiePhase::PHASE_BUNGEE_RISING;
        }
    }
    else if (mZombiePhase == ZombiePhase::PHASE_BUNGEE_HIT_OUCHY)
    {
        if (mPhaseCounter <= 0)
        {
            DieWithLoot();
        }
    }
    else if (mZombiePhase == ZombiePhase::PHASE_BUNGEE_RISING)
    {
        mAltitude += 8.0f;
        if (mAltitude >= 600.0f)
        {
            DieNoLoot();
        }
    }
    else if (mZombiePhase == ZombiePhase::PHASE_BUNGEE_CUTSCENE)
    {
        mAltitude = TodAnimateCurve(200, 0, mPhaseCounter, 40, 0, TodCurves::CURVE_SIN_WAVE);
        if (mPhaseCounter <= 0)
        {
            mPhaseCounter = 200;
        }
    }

    mX = (int)mPosX;
    mY = (int)mPosY;
}






//0x525350
void Zombie::PogoBreak(unsigned int theDamageFlags)
{
    if (!mHasObject)
        return;

    if (!TestBit(theDamageFlags, (int)DamageFlags::DAMAGE_DOESNT_LEAVE_BODY))
    {
        //ZombieDrawPosition aDrawPos;
        //GetDrawPos(aDrawPos);

        // [1051] 原为在 AddTodParticle 的参数里写 mRenderOrder + 1。原版 52536D mov ebx,[ebp+20h] / 525380 add ebx,1 在 GetTrackPosition 之前
        int aRenderOrder = mRenderOrder + 1;
        float aPosX, aPosY;
        GetTrackPosition("Zombie_pogo_stick", aPosX, aPosY);
        TodParticleSystem* aParticle = mApp->AddTodParticle(aPosX, aPosY + 30.0f, aRenderOrder, ParticleEffect::PARTICLE_ZOMBIE_POGO);
        OverrideParticleScale(aParticle);
    }

    TOD_ASSERT(mZombiePhase != PHASE_ZOMBIE_DYING && mZombiePhase != PHASE_ZOMBIE_BURNED && !mDead);  // 断言原文照测试版 526AD0

    mZombieHeight = ZombieHeight::HEIGHT_FALLING;
    mZombiePhase = ZombiePhase::PHASE_ZOMBIE_NORMAL;
    StartWalkAnim(0);
    mZombieRect = Rect(36, 17, 42, 115);
    mZombieAttackRect = Rect(20, 17, 50, 115);
    mShieldHealth = 0;
    mShieldType = ShieldType::SHIELDTYPE_NONE;
    mHasObject = false;
}

//0x525460
bool Zombie::IsBouncingPogo()
{
    if (mZombiePhase >= ZombiePhase::PHASE_POGO_BOUNCING && mZombiePhase <= ZombiePhase::PHASE_POGO_FORWARD_BOUNCE_7)
    {
        return true;
    }


    return false;

}

void Zombie::UpdateZombiePogo()  //0x525480
{
    if (IsDeadOrDying())
    {
        return;
    }

    if (IsImmobilizied())
    {
        return;
    }

    if (!IsBouncingPogo())
    {
        return;
    }

    if (mZombieHeight == ZombieHeight::HEIGHT_IN_TO_CHIMNEY)
    {
        return;
    }



    float aHeight = 40.0f;
    if (mZombiePhase >= ZombiePhase::PHASE_POGO_HIGH_BOUNCE_1 && mZombiePhase <= ZombiePhase::PHASE_POGO_HIGH_BOUNCE_6)
    {
        aHeight = 50.0f + 20.0f * (mZombiePhase - ZombiePhase::PHASE_POGO_HIGH_BOUNCE_1);
    }
    else if (mZombiePhase == ZombiePhase::PHASE_POGO_FORWARD_BOUNCE_2)
    {
        aHeight = 90.0f;
    }
    else if (mZombiePhase == ZombiePhase::PHASE_POGO_FORWARD_BOUNCE_7)
    {
        aHeight = 170.0f;
    }


    mAltitude = TodAnimateCurveFloat(POGO_BOUNCE_TIME, 0, mPhaseCounter, 9.0f, aHeight + 9.0f, TodCurves::CURVE_BOUNCE_SLOW_MIDDLE);
    mFrame = ClampInt(3 - mAltitude / 3, 0, 3);

    if (mPhaseCounter == 7)
    {
        Reanimation* aBodyReanim = mApp->ReanimationGet(mBodyReanimID);
        aBodyReanim->mAnimTime = 0.0f;
        aBodyReanim->mLoopType = ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD;
    }

    if (IsOnBoard() && mPhaseCounter == 5)
    {
        mApp->PlayFoley(FoleyType::FOLEY_POGO_ZOMBIE);
    }

    if (mZombieHeight == ZombieHeight::HEIGHT_UP_TO_HIGH_GROUND)
    {
        mAltitude += HIGH_GROUND_HEIGHT;

        mZombieHeight = ZombieHeight::HEIGHT_ZOMBIE_NORMAL;
    }
    else if (mZombieHeight == ZombieHeight::HEIGHT_DOWN_OFF_HIGH_GROUND)
    {

        mOnHighGround = false;
        mZombieHeight = ZombieHeight::HEIGHT_ZOMBIE_NORMAL;
    }
    else if (mOnHighGround)
    {
        mAltitude += HIGH_GROUND_HEIGHT;
    }

    if (mZombiePhase == ZombiePhase::PHASE_POGO_FORWARD_BOUNCE_2 && mPhaseCounter == 70)
    {
        Plant* aPlant = FindPlantTarget(ZombieAttackType::ATTACKTYPE_VAULT);

        if (aPlant && aPlant->mSeedType == SeedType::SEED_TALLNUT)
        {
            mApp->PlayFoley(FoleyType::FOLEY_BONK);
            mApp->AddTodParticle(aPlant->mX + 60, aPlant->mY - 20, mRenderOrder + 1, ParticleEffect::PARTICLE_TALL_NUT_BLOCK);
            mShieldType = ShieldType::SHIELDTYPE_NONE;
            PogoBreak(0U);
            return;
        }
    }

    if (mPhaseCounter != 0)
        return;




    Plant* aPlant = NULL;
    if (IsOnBoard())
    {
        aPlant = FindPlantTarget(ZombieAttackType::ATTACKTYPE_VAULT);
    }

    if (aPlant == NULL)
    {
        mZombiePhase = ZombiePhase::PHASE_POGO_BOUNCING;
        PickRandomSpeed();
        mPhaseCounter = POGO_BOUNCE_TIME;
        return;
    }



























    if (mZombiePhase == ZombiePhase::PHASE_POGO_HIGH_BOUNCE_1)
    {
        mZombiePhase = ZombiePhase::PHASE_POGO_FORWARD_BOUNCE_2;


        mVelX = (mX - aPlant->mX + 60) / (float)POGO_BOUNCE_TIME;  // 速度 = 跳跃距离 / 跳跃时间
        mPhaseCounter = POGO_BOUNCE_TIME;
    }
    else
    {
        mZombiePhase = ZombiePhase::PHASE_POGO_HIGH_BOUNCE_1;

        mVelX = 0.0f;
        mPhaseCounter = POGO_BOUNCE_TIME;
    }

}

void Zombie::ZombieCatapultFire(Plant* thePlant)  //0x525730
{
    float aOriginX = mPosX + 113.0f;
    float aOriginY = mPosY - 44.0f;
    int aTargetX, aTargetY;



    if (thePlant)
    {
        aTargetX = thePlant->mX;
        aTargetY = thePlant->mY;
    }
    else
    {
        aTargetX = mPosX - 300.0f;
        aTargetY = 0.0f;
    }

    mApp->PlayFoley(FoleyType::FOLEY_BASKETBALL);
    Projectile* aProjectile = mBoard->AddProjectile(aOriginX, aOriginY, mRenderOrder, mRow, ProjectileType::PROJECTILE_BASKETBALL);
    float aRangeX = aOriginX - aTargetX - 20.0f;
    float aRangeY = aTargetY - aOriginY;

    if (aRangeX < 40.0f)
    {

        aRangeX = 40.0f;
    }
    aProjectile->mMotionType = ProjectileMotion::MOTION_LOBBED;


    aProjectile->mVelX = -aRangeX / 120.0f;


    aProjectile->mVelY = 0.0f;
    aProjectile->mVelZ = aRangeY / 120.0f - 7.0f;
    aProjectile->mAccZ = 0.115f;
}

Plant* Zombie::FindCatapultTarget()  //0x525890
{
    Plant* aTarget = NULL;
    for (Plant* aPlant = NULL; mBoard->IteratePlants(aPlant); )
    {
        if (mRow != aPlant->mRow)  // [1051] 原为 aPlant->mRow == mRow。原版左边是自己的 mRow：5258C7 mov ecx,[ebp+8] / 5258CA cmp [ecx+1Ch],edi（edi = aPlant->mRow）
        {
            continue;
        }

        if (mX < aPlant->mX + 100)
        {
            continue;
        }


        if (aPlant->NotOnGround())
        {
            continue;
        }

        if (aPlant->IsSpiky())
        {
            continue;
        }


        if (aTarget == NULL || aPlant->mPlantCol < aTarget->mPlantCol)
        {
            aTarget = mBoard->GetTopPlantAt(aPlant->mPlantCol, aPlant->mRow, PlantPriority::TOPPLANT_CATAPULT_ORDER);
        }
    }

    return aTarget;
}

void Zombie::UpdateZombieCatapult()  //0x5259D0
{
    if (mZombiePhase == ZombiePhase::PHASE_ZOMBIE_NORMAL)
    {
        if (mPosX <= 650 && FindCatapultTarget() && mSummonCounter > 0)
        {
            mZombiePhase = ZombiePhase::PHASE_CATAPULT_LAUNCHING;
            mPhaseCounter = 300;

            PlayZombieReanim("anim_shoot", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 0, 24.0f);
        }
    }
    else if (mZombiePhase == ZombiePhase::PHASE_CATAPULT_LAUNCHING)
    {
        Reanimation* aBodyReanim = mApp->ReanimationGet(mBodyReanimID);
        if (aBodyReanim->ShouldTriggerTimedEvent(0.545f))
        {
            Plant* aPlant = FindCatapultTarget();
            ZombieCatapultFire(aPlant);
        }

        if (aBodyReanim->mLoopCount > 0)
        {

            mSummonCounter--;

            if (mSummonCounter == 4)
            {
                ReanimShowTrack("Zombie_catapult_basketball", RENDER_GROUP_HIDDEN);
            }
            else if (mSummonCounter == 3)
            {
                ReanimShowTrack("Zombie_catapult_basketball2", RENDER_GROUP_HIDDEN);
            }
            else if (mSummonCounter == 2)
            {
                ReanimShowTrack("Zombie_catapult_basketball3", RENDER_GROUP_HIDDEN);
            }
            else if (mSummonCounter == 1)
            {
                ReanimShowTrack("Zombie_catapult_basketball4", RENDER_GROUP_HIDDEN);
            }

            if (mSummonCounter == 0)
            {
                PlayZombieReanim("anim_walk", ReanimLoopType::REANIM_LOOP, 20, 6.0f);
                mZombiePhase = ZombiePhase::PHASE_ZOMBIE_NORMAL;
            }
            else
            {

                PlayZombieReanim("anim_idle", ReanimLoopType::REANIM_LOOP, 20, 12.0f);
                mZombiePhase = ZombiePhase::PHASE_CATAPULT_RELOADING;
            }
        }
    }
    else if (mZombiePhase == ZombiePhase::PHASE_CATAPULT_RELOADING)
    {
        if (mPhaseCounter == 0)
        {
            Plant* aPlant = FindCatapultTarget();
            if (aPlant)
            {
                mZombiePhase = ZombiePhase::PHASE_CATAPULT_LAUNCHING;
                mPhaseCounter = 300;
                PlayZombieReanim("anim_shoot", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 20, 24.0f);
            }
            else
            {
                PlayZombieReanim("anim_walk", ReanimLoopType::REANIM_LOOP, 20, 6.0f);
                mZombiePhase = ZombiePhase::PHASE_ZOMBIE_NORMAL;
            }
        }
    }
}

void Zombie::LandFlyer(unsigned int theDamageFlags)  //0x525B60
{
    if (!TestBit(theDamageFlags, (int)DamageFlags::DAMAGE_DOESNT_LEAVE_BODY))
    {
        if (mZombiePhase == ZombiePhase::PHASE_BALLOON_FLYING)
        {
            mApp->PlaySample(SOUND_BALLOON_POP);
            mZombiePhase = ZombiePhase::PHASE_BALLOON_POPPING;
            PlayZombieReanim("anim_pop", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 20, 24.0f);
        }
    }

    if (mBoard->mPlantRow[mRow] == PlantRowType::PLANTROW_POOL)
    {


        DieWithLoot();
        return;  // 原为 else { mZombieHeight = …; }：测试版 52C430 在 mZombieHeight（1992）之后就是函数的 }（1993），没有 else 区块的 } 那一行
    }







    mZombieHeight = ZombieHeight::HEIGHT_FALLING;
}

void Zombie::UpdateZombieFlyer()  //0x525BE0
{
    if (mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_HIGH_GRAVITY)
    {
        if (mPosX < 720.0f)
        {
            mAltitude -= 0.1f;

            if (mAltitude < -35.0f)
            {
                LandFlyer(0U);
            }
        }
    }

    if (mZombiePhase == ZombiePhase::PHASE_BALLOON_POPPING)
    {
        Reanimation* aBodyReanim = mApp->ReanimationGet(mBodyReanimID);
        if (aBodyReanim->mLoopCount > 0)
        {
            mZombiePhase = ZombiePhase::PHASE_BALLOON_WALKING;

            StartWalkAnim(0);
        }
    }

    if (mApp->IsIZombieLevel() && mZombiePhase == ZombiePhase::PHASE_BALLOON_FLYING)
    {
        if (mBoard->mChallenge->IZombieGetBrainTarget(this))
        {
            LandFlyer(0U);
        }
    }












}

void Zombie::UpdateZombieNewspaper()  //0x525CE0
{
    if (mZombiePhase == ZombiePhase::PHASE_NEWSPAPER_MADDENING)
    {
        Reanimation* aBodyReanim = mApp->ReanimationGet(mBodyReanimID);
        if (aBodyReanim->mLoopCount > 0)
        {
            mZombiePhase = ZombiePhase::PHASE_NEWSPAPER_MAD;

            if (mBoard->CountZombiesOnScreen() <= 10 && mHasHead)
            {

                mApp->PlayFoley(FoleyType::FOLEY_NEWSPAPER_RARRGH);
            }

            StartWalkAnim(20);

            aBodyReanim->SetImageOverride("anim_head1", IMAGE_REANIM_ZOMBIE_PAPER_MADHEAD);
        }
    }
}

void Zombie::UpdateZombiePolevaulter()  //0x525DC0
{
    if (mZombiePhase == ZombiePhase::PHASE_POLEVAULTER_PRE_VAULT && mHasHead && mZombieHeight == ZombieHeight::HEIGHT_ZOMBIE_NORMAL)
    {
        Plant* aPlant = FindPlantTarget(ZombieAttackType::ATTACKTYPE_VAULT);
        if (aPlant)
        {
            if (mBoard->GetLadderAt(aPlant->mPlantCol, aPlant->mRow))
            {
                if (mBoard->GridToPixelX(aPlant->mPlantCol, aPlant->mRow) + 40 > mPosX)
                {
                    if (mZombieHeight == ZombieHeight::HEIGHT_ZOMBIE_NORMAL && mUseLadderCol != aPlant->mPlantCol)
                    {
                        mZombieHeight = ZombieHeight::HEIGHT_UP_LADDER;
                        mUseLadderCol = aPlant->mPlantCol;
                    }
                }
                return;
            }

            mZombiePhase = ZombiePhase::PHASE_POLEVAULTER_IN_VAULT;
            PlayZombieReanim("anim_jump", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 20, 24.0f);

            Reanimation* aBodyReanim = mApp->ReanimationGet(mBodyReanimID);
            float aAnimDuration = aBodyReanim->mFrameCount / aBodyReanim->mAnimRate * 100.0f;
            int aJumpDistance = mX - aPlant->mX - 80;
            if (mApp->IsWallnutBowlingLevel())
            {
                aJumpDistance = 0;
            }
            mVelX = aJumpDistance / aAnimDuration;
            mHasObject = false;
        }

        if (mApp->IsIZombieLevel())
        {
            if (mBoard->mChallenge->IZombieGetBrainTarget(this))
            {
                mZombiePhase = ZombiePhase::PHASE_POLEVAULTER_POST_VAULT;

                StartWalkAnim(0);
            }
        }
    }
    else if (mZombiePhase == ZombiePhase::PHASE_POLEVAULTER_IN_VAULT)
    {
        Reanimation* aBodyReanim = mApp->ReanimationGet(mBodyReanimID);


        bool aJumpEnds = false;
        if (aBodyReanim->mAnimTime > 0.6f && aBodyReanim->mAnimTime <= 0.7f)
        {
            Plant* aPlant = FindPlantTarget(ZombieAttackType::ATTACKTYPE_VAULT);
            if (aPlant && aPlant->mSeedType == SeedType::SEED_TALLNUT)
            {
                mApp->PlayFoley(FoleyType::FOLEY_BONK);
                aJumpEnds = true;
                mApp->AddTodParticle(aPlant->mX + 60, aPlant->mY - 20, mRenderOrder + 1, ParticleEffect::PARTICLE_TALL_NUT_BLOCK);

                // [1051] 原为先 mZombieHeight = HEIGHT_FALLING; 再 mPosX = aPlant->mX;。原版先取 aPlant->mX（525FFA fild [esi+8]）才写 mZombieHeight（525FFD mov [edi+64h],7）
                mPosX = aPlant->mX;

                mZombieHeight = ZombieHeight::HEIGHT_FALLING; mPosY -= 30.0f;
            }
        }

        if (aBodyReanim->mLoopCount > 0)
        {
            aJumpEnds = true;


            mPosX -= 150.0f;
        }

        if (aBodyReanim->ShouldTriggerTimedEvent(0.2f))
        {
            mApp->PlayFoley(FoleyType::FOLEY_GRASSSTEP);
        }

        if (aBodyReanim->ShouldTriggerTimedEvent(0.4f))
        {
            mApp->PlayFoley(FoleyType::FOLEY_POLEVAULT);
        }




        if (aJumpEnds)
        {
            mX = (int)mPosX;
            mZombiePhase = ZombiePhase::PHASE_POLEVAULTER_POST_VAULT;
            mZombieAttackRect = Rect(50, 0, 20, 115);
            StartWalkAnim(0);
        }
        else
        {
            float aOldPosX = mPosX;
            mPosX -= 150.0f * aBodyReanim->mAnimTime;
            mPosY = GetPosYBasedOnRow(mRow);
            mPosX = aOldPosX;
        }
    }
}
bool Zombie::IsTanglekelpTarget()  //0x526190
{
    for (Plant* aPlant = NULL; mBoard->IteratePlants(aPlant); )
    {
        if (aPlant->mState != PlantState::STATE_TANGLEKELP_GRABBING)  // [1051] 原版判断的是植物状态（34），原为 mSeedType == SEED_TANGLEKELP；又原为 if (A && B) { return true; }。原版每个条件不成立就回到循环开头（5261B8 jne 5261A0、5261C6 jne 5261A0），循环体最后直接 return true
            continue;
        if (aPlant->mTargetZombieID != mBoard->ZombieGetID(this))
            continue;
        return true;
    }
    return false;
}
void Zombie::UpdateZombieDolphinRider()  //0x5261E0
{
    if (IsTangleKelpTarget())
        return;

    bool aBackwards = IsWalkingBackwards();
    if (mZombiePhase == ZombiePhase::PHASE_DOLPHIN_WALKING && !aBackwards)
    {
        if (mX > 700 && mX <= 720)
        {
            mZombiePhase = ZombiePhase::PHASE_DOLPHIN_INTO_POOL;
            PlayZombieReanim("anim_jumpinpool", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 20, 16.0f);
        }
    }
    else if (mZombiePhase == ZombiePhase::PHASE_DOLPHIN_INTO_POOL)
    {
        Reanimation* aBodyReanim = mApp->ReanimationGet(mBodyReanimID);
        if (aBodyReanim->ShouldTriggerTimedEvent(0.56f))
        {
            Reanimation* aSplashReanim = mApp->AddReanimation(mX - 83, mY + 73, mRenderOrder + 1, ReanimationType::REANIM_SPLASH);
            aSplashReanim->OverrideScale(1.2f, 0.8f);
            mApp->AddTodParticle(mX - 46, mY + 115, mRenderOrder + 1, ParticleEffect::PARTICLE_PLANTING_POOL);
            mApp->PlayFoley(FoleyType::FOLEY_ZOMBIE_ENTERING_WATER);
        }

        if (aBodyReanim->mLoopCount > 0)
        {
            mPosX -= 70.0f;
            mZombiePhase = ZombiePhase::PHASE_DOLPHIN_RIDING;
            mInPool = true;
            mZombieAttackRect = Rect(-29, 0, 70, 115);
            PlayZombieReanim("anim_ride", ReanimLoopType::REANIM_LOOP_FULL_LAST_FRAME, 0, 12.0f);
        }
    }
    else if (mZombiePhase == ZombiePhase::PHASE_DOLPHIN_RIDING)
    {
        if (mX <= 10)
        {
            mAltitude = -40.0f;
            mZombieHeight = ZombieHeight::HEIGHT_OUT_OF_POOL;
            mZombiePhase = ZombiePhase::PHASE_DOLPHIN_WALKING;
            
            PoolSplash(false);
            PlayZombieReanim("anim_walkdolphin", ReanimLoopType::REANIM_LOOP, 0, 0.0f);
            PickRandomSpeed();
            return;
        }

        if (mHasHead && !IsTanglekelpTarget())
        {
            Plant* aPlant = FindPlantTarget(ZombieAttackType::ATTACKTYPE_VAULT);
            if (aPlant)
            {
                mApp->PlayFoley(FoleyType::FOLEY_DOLPHIN_BEFORE_JUMPING);
                mApp->PlayFoley(FoleyType::FOLEY_PLANT_WATER);

                mVelX = 0.5f;
                mZombiePhase = ZombiePhase::PHASE_DOLPHIN_IN_JUMP;
                mPhaseCounter = DOLPHIN_JUMP_TIME;
                PlayZombieReanim("anim_dolphinjump", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 0, 10.0f);
            }
        }
    }
    else if (mZombiePhase == ZombiePhase::PHASE_DOLPHIN_IN_JUMP)
    {
        Reanimation* aBodyReanim = mApp->ReanimationGet(mBodyReanimID);
        mAltitude = TodAnimateCurveFloat(DOLPHIN_JUMP_TIME, 0, mPhaseCounter, 0.0f, 10.0f, TodCurves::CURVE_LINEAR);
        
        bool aJumpEnds = false;
        if (aBodyReanim->ShouldTriggerTimedEvent(0.3f))
        {
            Plant* aPlant = FindPlantTarget(ZombieAttackType::ATTACKTYPE_VAULT);
            if (aPlant && aPlant->mSeedType == SeedType::SEED_TALLNUT)
            {
                mApp->PlayFoley(FoleyType::FOLEY_BONK);
                aJumpEnds = true;
                mApp->AddTodParticle(aPlant->mX + 60, aPlant->mY - 20, mRenderOrder + 1, ParticleEffect::PARTICLE_TALL_NUT_BLOCK);

                // [1051] 原为先 mZombieHeight = HEIGHT_FALLING; 再 mPosX = …;。原版先取 aPlant->mX（52656B fild [ebx+8]）才写 mZombieHeight（52656E mov [edi+64h],7）
                mPosX = aPlant->mX + 25.0f;
                mZombieHeight = ZombieHeight::HEIGHT_FALLING;
                mAltitude = 30.0f;
            }
        }
        else if (aBodyReanim->ShouldTriggerTimedEvent(0.49f))
        {
            Reanimation* aSplashReanim = mApp->AddReanimation(mX - 63, mY + 73, mRenderOrder + 1, ReanimationType::REANIM_SPLASH);
            aSplashReanim->OverrideScale(1.2f, 0.8f);
            mApp->AddTodParticle(mX - 26, mY + 115, mRenderOrder + 1, ParticleEffect::PARTICLE_PLANTING_POOL);
            mApp->PlayFoley(FoleyType::FOLEY_ZOMBIE_ENTERING_WATER);
            mVelX = 0.0f;
        }
        else if (aBodyReanim->mLoopCount > 0)
        {
            aJumpEnds = true;
            mPosX -= 94.0f;
            mAltitude = 0.0f;
        }

        if (aJumpEnds)
        {
            mZombiePhase = ZombiePhase::PHASE_DOLPHIN_WALKING_IN_POOL;
            mZombieAttackRect = Rect(30, 0, 30, 115);
            mZombieRect = Rect(20, 0, 42, 115);
            StartWalkAnim(0);
        }
    }
    else if (mZombiePhase == ZombiePhase::PHASE_DOLPHIN_WALKING_IN_POOL)
    {
        if ((mX <= 10 && !aBackwards) || (mX > 680 && aBackwards))
        {
            mAltitude = -40.0f;
            mZombieHeight = ZombieHeight::HEIGHT_OUT_OF_POOL;
            mZombiePhase = ZombiePhase::PHASE_DOLPHIN_WALKING_WITHOUT_DOLPHIN;
            
            PoolSplash(false);
            PlayZombieReanim("anim_walk", ReanimLoopType::REANIM_LOOP, 0, 0.0f);
            PickRandomSpeed();
        }
    }
}
void Zombie::UpdateZombieSnorkel()  //0x526720
{
    bool aBackwards = IsWalkingBackwards();
    if (mZombiePhase == ZombiePhase::PHASE_SNORKEL_WALKING && !aBackwards)
    {
        if (mX > 700 && mX <= 720)
        {
            mVelX = 0.2f;
            mZombiePhase = ZombiePhase::PHASE_SNORKEL_INTO_POOL;
            PlayZombieReanim("anim_jumpinpool", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 20, 16.0f);
        }
    }
    else if (mZombiePhase == ZombiePhase::PHASE_SNORKEL_INTO_POOL)
    {
        Reanimation* aBodyReanim = mApp->ReanimationGet(mBodyReanimID);
        mAltitude = TodAnimateCurveFloat(0, 1000, aBodyReanim->mAnimTime * 1000, 0.0f, 10.0f, TodCurves::CURVE_LINEAR);

        if (aBodyReanim->ShouldTriggerTimedEvent(0.83f))
        {
            Reanimation* aSplashReanim = mApp->AddReanimation(mX - 47, mY + 73, mRenderOrder + 1, ReanimationType::REANIM_SPLASH);
            aSplashReanim->OverrideScale(1.2f, 0.8f);
            mApp->AddTodParticle(mX - 10, mY + 115, mRenderOrder + 1, ParticleEffect::PARTICLE_PLANTING_POOL);
            mApp->PlayFoley(FoleyType::FOLEY_ZOMBIE_ENTERING_WATER);
        }

        if (aBodyReanim->mLoopCount > 0)
        {
            mZombiePhase = ZombiePhase::PHASE_SNORKEL_WALKING_IN_POOL;
            mInPool = true;
            PlayZombieReanim("anim_swim", ReanimLoopType::REANIM_LOOP_FULL_LAST_FRAME, 0, 12.0f);
        }
    }
    else if (mZombiePhase == ZombiePhase::PHASE_SNORKEL_WALKING_IN_POOL)
    {
        if (!mHasHead)
        {
            TakeDamage(1800, 9U);
        }
        else if (mX <= 25 && !aBackwards)
        {
            mAltitude = -90.0f;
            mPosX -= 15.0f;
            mZombiePhase = ZombiePhase::PHASE_SNORKEL_WALKING;
            mZombieHeight = ZombieHeight::HEIGHT_OUT_OF_POOL;
            
            PoolSplash(false);
            StartWalkAnim(0);
        }
        else if (mX > 640 && aBackwards)
        {
            mAltitude = -90.0f;
            mPosX += 15.0f;
            mZombiePhase = ZombiePhase::PHASE_SNORKEL_WALKING;
            mZombieHeight = ZombieHeight::HEIGHT_OUT_OF_POOL;

            PoolSplash(false);
            StartWalkAnim(0);
        }
        else if (mIsEating)
        {
            mZombiePhase = ZombiePhase::PHASE_SNORKEL_UP_TO_EAT;
            PlayZombieReanim("anim_uptoeat", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 0, 24.0f);
        }
    }
    else if (mZombiePhase == ZombiePhase::PHASE_SNORKEL_UP_TO_EAT)
    {
        Reanimation* aBodyReanim = mApp->ReanimationGet(mBodyReanimID);
        if (!mIsEating)
        {
            mZombiePhase = ZombiePhase::PHASE_SNORKEL_DOWN_FROM_EAT;
            PlayZombieReanim("anim_uptoeat", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 0, -24.0f);
        }
        else if (aBodyReanim->mLoopCount > 0)
        {
            mZombiePhase = ZombiePhase::PHASE_SNORKEL_EATING_IN_POOL;
            PlayZombieReanim("anim_eat", ReanimLoopType::REANIM_LOOP, 0, 0.0f);
        }
    }
    else if (mZombiePhase == ZombiePhase::PHASE_SNORKEL_EATING_IN_POOL)
    {
        if (!mIsEating)
        {
            mZombiePhase = ZombiePhase::PHASE_SNORKEL_DOWN_FROM_EAT;
            PlayZombieReanim("anim_uptoeat", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 0, -24.0f);
        }
    }
    else if (mZombiePhase == ZombiePhase::PHASE_SNORKEL_DOWN_FROM_EAT)
    {
        Reanimation* aBodyReanim = mApp->ReanimationGet(mBodyReanimID);
        if (aBodyReanim->mLoopCount > 0)
        {
            mZombiePhase = ZombiePhase::PHASE_SNORKEL_WALKING_IN_POOL;
            PlayZombieReanim("anim_swim", ReanimLoopType::REANIM_LOOP_FULL_LAST_FRAME, 0, 0.0f);
            PickRandomSpeed();
        }
    }
}
void Zombie::UpdateZombieJackInTheBox()  //0x526AE0
{
    if (mZombiePhase == ZombiePhase::PHASE_JACK_IN_THE_BOX_RUNNING)
    {
        if (mPhaseCounter <= 0 && mHasHead)
        {
            mPhaseCounter = 110;
            mZombiePhase = ZombiePhase::PHASE_JACK_IN_THE_BOX_POPPING;

            StopZombieSound();
            mApp->PlaySample(SOUND_BOING);
            PlayZombieReanim("anim_pop", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 20, 28.0f);
        }
    }
    else if (mZombiePhase == ZombiePhase::PHASE_JACK_IN_THE_BOX_POPPING)
    {
        if (mPhaseCounter == 80)
        {
            mApp->PlayFoley(FoleyType::FOLEY_JACK_SURPRISE);
        }

        if (mPhaseCounter <= 0)
        {
            mApp->PlayFoley(FoleyType::FOLEY_EXPLOSION);

            int aPosX = mX + mWidth / 2;
            int aPosY = mY + mHeight / 2;
            if (mMindControlled)
            {
                mBoard->KillAllZombiesInRadius(mRow, aPosX, aPosY, JackInTheBoxZombieRadius, 1, true, 127);
            }
            else
            {
                mBoard->KillAllZombiesInRadius(mRow, aPosX, aPosY, JackInTheBoxZombieRadius, 1, true, 255);
                mBoard->KillAllPlantsInRadius(aPosX, aPosY, JackInTheBoxPlantRadius);
            }

            mApp->AddTodParticle(aPosX, aPosY, RenderLayer::RENDER_LAYER_TOP, ParticleEffect::PARTICLE_JACKEXPLODE);
            mBoard->ShakeBoard(4, -6);
            DieNoLoot();

            if (mApp->IsScaryPotterLevel())
            {
                mBoard->mChallenge->ScaryPotterJackExplode(aPosX, aPosY);
            }
        }
    }
}
void Zombie::UpdateZombieGargantuar()  //0x526D10
{
    if (mZombiePhase == ZombiePhase::PHASE_GARGANTUAR_SMASHING)
    {
        Reanimation* aBodyReanim = mApp->ReanimationGet(mBodyReanimID);
        if (aBodyReanim->ShouldTriggerTimedEvent(0.64f))
        {
#ifdef DO_FIX_BUGS
            if (mMindControlled)  // 魅惑巨人砸僵尸
            {
                Zombie* aZombie = FindZombieTarget();
                if (aZombie)
                {
                    int aDamage = mZombieType == ZombieType::ZOMBIE_REDEYE_GARGANTUAR ? 1000 : 500;
                    aZombie->TakeDamage(aDamage, 0U);
                }
            }
            else
            {
                Plant* aPlant = FindPlantTarget(ZombieAttackType::ATTACKTYPE_CHEW);
                if (aPlant)
                {
                    if (aPlant->mSeedType == SeedType::SEED_SPIKEROCK)
                    {
                        TakeDamage(20, 32U);
                        aPlant->SpikeRockTakeDamage();
                        if (aPlant->mPlantHealth <= 0)
                        {
                            SquishAllInSquare(aPlant->mPlantCol, aPlant->mRow, ZombieAttackType::ATTACKTYPE_CHEW);
                        }
                    }
                    else
                    {
                        SquishAllInSquare(aPlant->mPlantCol, aPlant->mRow, ZombieAttackType::ATTACKTYPE_CHEW);
                    }
                }

                if (mApp->IsScaryPotterLevel())
                {
                    int aGridX = mBoard->PixelToGridX(mPosX, mPosY);
                    GridItem* aScaryPot = mBoard->GetScaryPotAt(aGridX, mRow);
                    if (aScaryPot)
                    {
                        mBoard->mChallenge->ScaryPotterOpenPot(aScaryPot);
                    }
                }

                if (mApp->IsIZombieLevel())
                {
                    GridItem* aBrain = mBoard->mChallenge->IZombieGetBrainTarget(this);
                    if (aBrain)
                    {
                        mBoard->mChallenge->IZombieSquishBrain(aBrain);
                    }
                }
            }
#else
            Plant* aPlant = FindPlantTarget(ZombieAttackType::ATTACKTYPE_CHEW);
            if (aPlant)
            {
                if (aPlant->mSeedType == SeedType::SEED_SPIKEROCK)
                {
                    TakeDamage(20, 32U);
                    aPlant->SpikeRockTakeDamage();
                    if (aPlant->mPlantHealth <= 0)
                    {
                        SquishAllInSquare(aPlant->mPlantCol, aPlant->mRow, ZombieAttackType::ATTACKTYPE_CHEW);
                    }
                }
                else
                {
                    SquishAllInSquare(aPlant->mPlantCol, aPlant->mRow, ZombieAttackType::ATTACKTYPE_CHEW);
                }
            }

            if (mApp->IsScaryPotterLevel())
            {
                int aGridX = mBoard->PixelToGridX(mPosX, mPosY);
                GridItem* aScaryPot = mBoard->GetScaryPotAt(aGridX, mRow);
                if (aScaryPot)
                {
                    mBoard->mChallenge->ScaryPotterOpenPot(aScaryPot);
                }
            }

            if (mApp->IsIZombieLevel())
            {
                GridItem* aBrain = mBoard->mChallenge->IZombieGetBrainTarget(this);
                if (aBrain)
                {
                    mBoard->mChallenge->IZombieSquishBrain(aBrain);
                }
            }
#endif

            mApp->PlayFoley(FoleyType::FOLEY_THUMP);
            mBoard->ShakeBoard(0, 3);
        }

        if (aBodyReanim->mLoopCount > 0)
        {
            mZombiePhase = ZombiePhase::PHASE_ZOMBIE_NORMAL;
            StartWalkAnim(20);
        }

        return;
    }
    
    float aThrowingDistance = mPosX - 360.0f;
    if (mZombiePhase == ZombiePhase::PHASE_GARGANTUAR_THROWING)
    {
        Reanimation* aBodyReanim = mApp->ReanimationGet(mBodyReanimID);
        if (aBodyReanim->ShouldTriggerTimedEvent(0.74f))
        {
            mHasObject = false;
            ReanimShowPrefix("Zombie_imp", RENDER_GROUP_HIDDEN);
            ReanimShowTrack("Zombie_gargantuar_whiterope", RENDER_GROUP_HIDDEN);
            mApp->PlayFoley(FoleyType::FOLEY_SWING);

            Zombie* aZombieImp = mBoard->AddZombie(ZombieType::ZOMBIE_IMP, mFromWave);
            if (aZombieImp == NULL)
                return;
            
            float aMinThrowDistance = 40.0f;
            if (mBoard->StageHasRoof())
            {
                aThrowingDistance -= 180.0f;
                aMinThrowDistance = -140.0f;
            }
            if (aThrowingDistance < aMinThrowDistance)
            {
                aThrowingDistance = aMinThrowDistance;
            }
            else if (aThrowingDistance > 140.0f)
            {
                aThrowingDistance -= RandRangeFloat(0.0f, 100.0f);
            }

            aZombieImp->mPosX = mPosX - 133.0f;
            aZombieImp->mPosY = GetPosYBasedOnRow(mRow);
            aZombieImp->SetRow(mRow);
            aZombieImp->mVariant = false;
            // [1051] 原为 mAltitude 写在 mRenderOrder 之前。原版 5270D6 先读 mRenderOrder、5270DC 才 fstp [esi+84h]（mAltitude）
            aZombieImp->mRenderOrder = mRenderOrder + 1;
            aZombieImp->mAltitude = 88.0f;
            aZombieImp->mZombiePhase = ZombiePhase::PHASE_IMP_GETTING_THROWN;
#ifdef DO_FIX_BUGS
            aZombieImp->mScaleZombie = mScaleZombie;
            aZombieImp->mBodyHealth *= mScaleZombie * mScaleZombie;
            aZombieImp->mBodyMaxHealth *= mScaleZombie * mScaleZombie;

            if (mMindControlled)
            {
                aZombieImp->mPosX = mPosX + mWidth;
                aZombieImp->StartMindControlled();
                aZombieImp->mVelX = -3.0f;
            }
            else
            {
                aZombieImp->mVelX = 3.0f;
            }
#else
            aZombieImp->mVelX = 3.0f;
#endif
            aZombieImp->mChilledCounter = mChilledCounter;
            // [1051] 原为 0.5f * (aThrowingDistance / aZombieImp->mVelX) * THOWN_ZOMBIE_GRAVITY 一个运算式。原版 527100 fdiv [3.0] 之后
            //        52710E fstp dword [esp+1Ch] / 527112 fld（商先舍入到 float 局部变量）再 fmul 0.5、fmul 重力。会改变行为：商多一次舍入到 float（只可能差最后一位）
            float aThrowTime = aThrowingDistance / aZombieImp->mVelX;
            aZombieImp->mVelZ = 0.5f * aThrowTime * THOWN_ZOMBIE_GRAVITY;
            aZombieImp->PlayZombieReanim("anim_thrown", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 0, 18.0f);
            aZombieImp->UpdateReanim();
            mApp->PlayFoley(FoleyType::FOLEY_IMP);
        }

        if (aBodyReanim->mLoopCount > 0)
        {
            mZombiePhase = ZombiePhase::PHASE_ZOMBIE_NORMAL;
            StartWalkAnim(20);
        }

        return;
    }

    if (IsImmobilizied() || !mHasHead)
        return;
    
    if (mHasObject && mBodyHealth < mBodyMaxHealth / 2 && aThrowingDistance > 40.0f)
    {
        mZombiePhase = ZombiePhase::PHASE_GARGANTUAR_THROWING;
        PlayZombieReanim("anim_throw", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 20, 24.0f);
        return;
    }

#ifdef DO_FIX_BUGS
    bool doSmash = FindZombieTarget();
#else
    bool doSmash = false;
    if (FindPlantTarget(ZombieAttackType::ATTACKTYPE_CHEW))
    {
        doSmash = true;
    }
    else if (mApp->IsScaryPotterLevel())
    {
        int aGridX = mBoard->PixelToGridX(mPosX, mPosY);
        if (mBoard->GetScaryPotAt(aGridX, mRow))
        {
            doSmash = true;
        }
    }
    else if (mApp->IsIZombieLevel())
    {
        if (mBoard->mChallenge->IZombieGetBrainTarget(this))
        {
            doSmash = true;
        }
    }
#endif

    if (doSmash)
    {
        mZombiePhase = ZombiePhase::PHASE_GARGANTUAR_SMASHING;
        mApp->PlayFoley(FoleyType::FOLEY_LOWGROAN);
        PlayZombieReanim("anim_smash", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 20, 16.0f);
    }
}
void Zombie::UpdateZombieImp()  //0x5272E0
{
    if (mZombiePhase == ZombiePhase::PHASE_IMP_GETTING_THROWN)
    {
        mVelZ -= THOWN_ZOMBIE_GRAVITY;
        mAltitude += mVelZ;
        mPosX -= mVelX;
        float aDiffY = GetPosYBasedOnRow(mRow) - mPosY;
        mPosY += aDiffY;
        mAltitude += aDiffY;
        if (mAltitude <= 0.0f)
        {
            mAltitude = 0.0f;
            mZombiePhase = ZombiePhase::PHASE_IMP_LANDING;
            PlayZombieReanim("anim_land", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 0, 24.0f);
        }
    }
    else if (mZombiePhase == ZombiePhase::PHASE_IMP_LANDING)
    {
        Reanimation* aBodyReanim = mApp->ReanimationGet(mBodyReanimID);
        if (aBodyReanim->mLoopCount > 0)
        {
            mZombiePhase = ZombiePhase::PHASE_ZOMBIE_NORMAL;
            StartWalkAnim(0);
        }
    }
}

void Zombie::UpdateZombiePeaHead()  //0x5273D0
{
    if (!mHasHead)
        return;
    if (mPhaseCounter == 35)
    {
        Reanimation* aHeadReanim = mApp->ReanimationGet(mSpecialHeadReanimID);
        aHeadReanim->PlayReanim("anim_shooting", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 20, 35.0f);
    }
    else if (mPhaseCounter == 0)
    {
        Reanimation* aHeadReanim = mApp->ReanimationGet(mSpecialHeadReanimID);
        aHeadReanim->PlayReanim("anim_head_idle", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 20, 15.0f);
        mApp->PlayFoley(FoleyType::FOLEY_THROW);
        Reanimation* aBodyReanim = mApp->ReanimationGet(mBodyReanimID);
        int aTrackIndex = aBodyReanim->FindTrackIndex("anim_head1");
        ReanimatorTransform aTransform;
        aBodyReanim->GetCurrentTransform(aTrackIndex, &aTransform);
        float aOriginX = mPosX + aTransform.mTransX - 9.0f;
        float aOriginY = mPosY + aTransform.mTransY + 6.0f - mAltitude;
#ifdef DO_FIX_BUGS
        if (mMindControlled)  // 魅惑修复
        {
            aOriginX += 90.0f * mScaleZombie;
            Projectile* aProjectile = mBoard->AddProjectile(aOriginX, aOriginY, mRenderOrder, mRow, ProjectileType::PROJECTILE_PEA);
            aProjectile->mDamageRangeFlags = 1;
        }
        else
        {
            Projectile* aProjectile = mBoard->AddProjectile(aOriginX, aOriginY, mRenderOrder, mRow, ProjectileType::PROJECTILE_ZOMBIE_PEA);
            aProjectile->mMotionType = ProjectileMotion::MOTION_BACKWARDS;
        }
#else
        Projectile* aProjectile = mBoard->AddProjectile(aOriginX, aOriginY, mRenderOrder, mRow, ProjectileType::PROJECTILE_ZOMBIE_PEA);
        aProjectile->mMotionType = ProjectileMotion::MOTION_BACKWARDS;
#endif
        mPhaseCounter = 150;
    }
}
void Zombie::BurnRow(int theRow)  // 此函数专用于在定义了 DO_FIX_BUGS 时修复火爆辣椒僵尸的 Bug
{
    for (Zombie* aZombie = NULL; mBoard->IterateZombies(aZombie); )
    {
        if ((aZombie->mZombieType == ZombieType::ZOMBIE_BOSS || aZombie->mRow == theRow) && aZombie->EffectedByDamage(127))
        {
            aZombie->RemoveColdEffects();
            aZombie->ApplyBurn();
        }
    }
    for (GridItem* aGridItem = NULL; mBoard->IterateGridItems(aGridItem); )
    {
        if (aGridItem->mGridY == theRow && aGridItem->mGridItemType == GridItemType::GRIDITEM_LADDER)
        {
            aGridItem->GridItemDie();
        }
    }

    Zombie* aBossZombie = mBoard->GetBossZombie();
    if (aBossZombie && aBossZombie->mFireballRow == theRow)
    {
        aBossZombie->BossDestroyIceballInRow(theRow);
    }
}
void Zombie::UpdateZombieJalapenoHead()  //0x5275C0
{
    if (!mHasHead)
        return;
    if (mPhaseCounter == 0)
    {
        mApp->PlayFoley(FoleyType::FOLEY_JALAPENO_IGNITE);
        mApp->PlayFoley(FoleyType::FOLEY_JUICY);
        mBoard->DoFwoosh(mRow);
        mBoard->ShakeBoard(3, -4);
#ifdef DO_FIX_BUGS
        if (mMindControlled)
        {
            BurnRow(mRow);
        }
        else
        {
            for (Plant* aPlant = NULL; mBoard->IteratePlants(aPlant); )
            {
                if (aPlant->mRow == mRow && !aPlant->NotOnGround())  //Rect aPlantRect = aPlant->GetPlantRect();
                {
                    mBoard->mPlantsEaten++;
                    aPlant->Die();
                }
            }
        }
#else
        for (Plant* aPlant = NULL; mBoard->IteratePlants(aPlant); )
        {
            Rect aPlantRect = aPlant->GetPlantRect();  // 说明见档尾（Zombie::UpdateZombieJalapenoHead）
            if (mRow == aPlant->mRow && !aPlant->NotOnGround())  // [1051] 原为 aPlant->mRow == mRow；原版左边是自己的成员（5276E0 mov ecx,[edi+1Ch] / 5276E7 cmp ecx,[eax+1Ch]）
            {
                mBoard->mPlantsEaten++;
                aPlant->Die();
            }
        }
#endif
        DieNoLoot();
    }
}
void Zombie::UpdateZombieGatlingHead()  //0x527750
{
    if (!mHasHead)
        return;
    if (mPhaseCounter == 100)
    {
        Reanimation* aHeadReanim = mApp->ReanimationGet(mSpecialHeadReanimID);
        aHeadReanim->PlayReanim("anim_shooting", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 20, 38.0f);
    }
    else if (mPhaseCounter == 18 || mPhaseCounter == 35 || mPhaseCounter == 51 || mPhaseCounter == 68)
    {
        mApp->PlayFoley(FoleyType::FOLEY_THROW);
        Reanimation* aBodyReanim = mApp->ReanimationGet(mBodyReanimID);
        int aTrackIndex = aBodyReanim->FindTrackIndex("anim_head1");
        ReanimatorTransform aTransform;
        aBodyReanim->GetCurrentTransform(aTrackIndex, &aTransform);
        float aOriginX = mPosX + aTransform.mTransX - 9.0f;
        float aOriginY = mPosY + aTransform.mTransY + 6.0f;
#ifdef DO_FIX_BUGS
        if (mMindControlled)  // 魅惑修复
        {
            aOriginX += 90.0f * mScaleZombie;
            Projectile* aProjectile = mBoard->AddProjectile(aOriginX, aOriginY, mRenderOrder, mRow, ProjectileType::PROJECTILE_PEA);
            aProjectile->mDamageRangeFlags = 1;
        }
        else
        {
            Projectile* aProjectile = mBoard->AddProjectile(aOriginX, aOriginY, mRenderOrder, mRow, ProjectileType::PROJECTILE_ZOMBIE_PEA);
            aProjectile->mMotionType = ProjectileMotion::MOTION_BACKWARDS;
        }
#else
        Projectile* aProjectile = mBoard->AddProjectile(aOriginX, aOriginY, mRenderOrder, mRow, ProjectileType::PROJECTILE_ZOMBIE_PEA);
        aProjectile->mMotionType = ProjectileMotion::MOTION_BACKWARDS;
#endif
    }
    else if (mPhaseCounter == 0)
    {
        Reanimation* aHeadReanim = mApp->ReanimationGet(mSpecialHeadReanimID);
        aHeadReanim->PlayReanim("anim_head_idle", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 20, 15.0f);
        mPhaseCounter = 150;
    }
}
void Zombie::UpdateZombieSquashHead()  //0x527AA0
{
    if (mHasHead && mIsEating && mZombiePhase == ZombiePhase::PHASE_SQUASH_PRE_LAUNCH)
    {
        StopEating();
        PlayZombieReanim("anim_idle", ReanimLoopType::REANIM_LOOP, 20, 12.0f);
        mHasHead = false;
        Reanimation* aHeadReanim = mApp->ReanimationGet(mSpecialHeadReanimID);
        aHeadReanim->PlayReanim("anim_jumpup", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 20, 24.0f);
        aHeadReanim->mRenderOrder = mRenderOrder + 1;
        aHeadReanim->SetPosition(mPosX + 6.0f, mPosY - 21.0f);
        Reanimation* aBodyReanim = mApp->ReanimationGet(mBodyReanimID);
        ReanimatorTrackInstance* aTrackInstance = aBodyReanim->GetTrackInstanceByName("anim_head1");
        AttachmentDetach(aTrackInstance->mAttachmentID);
        aHeadReanim->mOverlayMatrix.m00 = 0.75f;
        aHeadReanim->mOverlayMatrix.m11 = 0.75f;
        aHeadReanim->mOverlayMatrix.m10 = 0.0f;
        mZombiePhase = ZombiePhase::PHASE_SQUASH_RISING;
        mPhaseCounter = 95;
    }
    if (mZombiePhase == ZombiePhase::PHASE_SQUASH_RISING)
    {
        int aGridX = mBoard->PixelToGridXKeepOnBoard(mX, mY);
        int aDestX = mBoard->GridToPixelX(aGridX, mRow);
#ifdef DO_FIX_BUGS
        if (mMindControlled)
        {
            Zombie* aZombie = FindZombieTarget();
            if (aZombie)
            {
                aDestX = aZombie->ZombieTargetLeadX(0.0f);
            }
            else
            {
                aDestX += 90.0f * mScaleZombie;
            }
        }
#endif
        int aPosX = TodAnimateCurve(50, 20, mPhaseCounter, 0, aDestX - mPosX, TodCurves::CURVE_EASE_IN_OUT);
        int aPosY = TodAnimateCurve(50, 20, mPhaseCounter, 0, -20, TodCurves::CURVE_EASE_IN_OUT);
        Reanimation* aHeadReanim = mApp->ReanimationGet(mSpecialHeadReanimID);
        aHeadReanim->SetPosition(mPosX + 6.0f + aPosX, mPosY - 21.0f + aPosY);  // [1051] 原为 mPosX + aPosX + 6.0f、mPosY + aPosY - 21.0f。原版 527C68 fld [mPosY] / fsub [21.0] / faddp（先减 21），527CA2 fld [mPosX] / fadd [6.0] / faddp 同样。FPU 精度 53 位时结果相同；24 位时可能差一次舍入
        if (mPhaseCounter == 0)
        {
            aHeadReanim = mApp->ReanimationGet(mSpecialHeadReanimID);
            aHeadReanim->PlayReanim("anim_jumpdown", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 0, 60.0f);
            mZombiePhase = ZombiePhase::PHASE_SQUASH_FALLING;
            mPhaseCounter = 10;
        }
    }
    if (mZombiePhase == ZombiePhase::PHASE_SQUASH_FALLING)
    {
        int aPosY = TodAnimateCurve(10, 0, mPhaseCounter, -20, 74, TodCurves::CURVE_LINEAR);
        int aGridX = mBoard->PixelToGridXKeepOnBoard(mX, mY);
        int aDestX = mBoard->GridToPixelX(aGridX, mRow);
#ifdef DO_FIX_BUGS
        if (mMindControlled)
        {
            Zombie* aZombie = FindZombieTarget();
            if (aZombie)
            {
                aDestX = aZombie->ZombieTargetLeadX(0.0f);
            }
            else
            {
                aDestX += 90.0f * mScaleZombie;
            }
        }
#endif
        Reanimation* aHeadReanim = mApp->ReanimationGet(mSpecialHeadReanimID);
        aHeadReanim->SetPosition(mPosX + 6.0f + aDestX - mPosX, mPosY - 21.0f + aPosY);
        if (mPhaseCounter == 2)
        {
#ifdef DO_FIX_BUGS
            if (mMindControlled)  // 魅惑修复
            {
                Rect aAttackRect(aDestX - 73, mPosY + 4, 65, 90);  // 具体数值未实测，待定
                for (Zombie* aZombie = NULL; mBoard->IterateZombies(aZombie); )
                {
                    if ((aZombie->mRow == mRow || aZombie->mZombieType == ZombieType::ZOMBIE_BOSS) && aZombie->EffectedByDamage(13U))
                    {
                        Rect aZombieRect = aZombie->GetZombieRect();
                        if (GetRectOverlap(aAttackRect, aZombieRect) > (aZombie->mZombieType == ZombieType::ZOMBIE_FOOTBALL ? -20 : 0))
                        {
                            aZombie->TakeDamage(1800, 18U);
                        }
                    }
                }
            }
            else
            {
                SquishAllInSquare(mBoard->PixelToGridXKeepOnBoard(mX, mY), mRow, ZombieAttackType::ATTACKTYPE_CHEW);
            }
#else
            aGridX = mBoard->PixelToGridXKeepOnBoard(mX, mY);
            SquishAllInSquare(aGridX, mRow, ZombieAttackType::ATTACKTYPE_CHEW);
#endif
        }
        if (mPhaseCounter == 0)
        {
            mZombiePhase = ZombiePhase::PHASE_SQUASH_DONE_FALLING;
            mPhaseCounter = 100;
            mBoard->ShakeBoard(1, 4);
            mApp->PlayFoley(FoleyType::FOLEY_THUMP);
        }
    }
    if (mZombiePhase == ZombiePhase::PHASE_SQUASH_DONE_FALLING)
    {
        if (mPhaseCounter == 0)
        {
            Reanimation* aHeadReanim = mApp->ReanimationGet(mSpecialHeadReanimID);
            aHeadReanim->ReanimationDie();
            mSpecialHeadReanimID = ReanimationID::REANIMATIONID_NULL;
            TakeDamage(1800, 9U);
        }
    }
}
void Zombie::BobsledCrash()  //0x527F20  // 名字照测试版 PDB：aLeaderReanim→aFirstRiderReanim
{
    mZombiePhase = ZombiePhase::PHASE_BOBSLED_CRASHING;
    mPhaseCounter = BOBSLED_CRASH_TIME;
    mAltitude = 0.0f;
    mZombieRect = Rect(36, 0, 42, 115);
    StartWalkAnim(0);
    Reanimation* aFirstRiderReanim = mApp->ReanimationGet(mBodyReanimID);
    for (int i = 0; i < NUM_BOBSLED_FOLLOWERS; i++)
    {
        Zombie* aFollowerZombie = mBoard->ZombieGet(mFollowerZombieID[i]);
        aFollowerZombie->mZombiePhase = ZombiePhase::PHASE_BOBSLED_CRASHING;
        aFollowerZombie->mPhaseCounter = BOBSLED_CRASH_TIME;
        aFollowerZombie->mPosY = GetPosYBasedOnRow(mRow);
        aFollowerZombie->mAltitude = 0.0f;
        aFollowerZombie->StartWalkAnim(0);
        Reanimation* aFollowerReanim = mApp->ReanimationGet(aFollowerZombie->mBodyReanimID);  // [1051] 原为这三句包在 if (aFollowerReanim) 里，随机数写的是 RandRangeFloat(0.0f, 1.0f)。原版没有判空（528010 之前没有跳转），而且是直接调用 Rand(1.0f)（528013 fld1; push ecx; fstp [esp]; call 5AF410）
        aFollowerZombie->mVelX = mVelX;
        aFollowerReanim->mAnimTime = Rand(1.0f);
        aFollowerReanim->mAnimRate = aFirstRiderReanim->mAnimRate;
    }
}
void Zombie::UpdateZombieBobsled()  //0x528050
{
    if (mZombiePhase == ZombiePhase::PHASE_BOBSLED_CRASHING)
    {
        if (mPhaseCounter == 0)
        {
            mZombiePhase = ZombiePhase::PHASE_ZOMBIE_NORMAL;
            if (GetBobsledPosition() == 0)
            {
                for (int i = 0; i < NUM_BOBSLED_FOLLOWERS; i++)
                {
                    Zombie* aZombie = mBoard->ZombieGet(mFollowerZombieID[i]);
                    aZombie->mRelatedZombieID = ZombieID::ZOMBIEID_NULL;
                    mFollowerZombieID[i] = ZombieID::ZOMBIEID_NULL;
                    aZombie->PickRandomSpeed();
                }
                PickRandomSpeed();
            }
        }
        return;
    }
    if (mZombiePhase == ZombiePhase::PHASE_BOBSLED_SLIDING)
    {
        if (mPhaseCounter == 0)
        {
            mZombiePhase = ZombiePhase::PHASE_BOBSLED_BOARDING;
            PlayZombieReanim("anim_jump", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 0, 20.0f);
        }
    } else {
        if (mZombiePhase != ZombiePhase::PHASE_BOBSLED_BOARDING)
            return;
        Reanimation* aBodyReanim = mApp->ReanimationGet(mBodyReanimID);
        int aCounter = aBodyReanim->mAnimTime * 50.0f;
        int aPosition = GetBobsledPosition();
        if (aPosition == 1 || aPosition == 3)
        {
            mAltitude = TodAnimateCurveFloat(0, 50, aCounter, 8.0f, 18.0f, TodCurves::CURVE_LINEAR);
        }
        else
        {
            mAltitude = TodAnimateCurveFloat(0, 50, aCounter, -9.0f, 18.0f, TodCurves::CURVE_LINEAR);
        }
    }
    mBoard->mIceTimer[mRow] = max(500, mBoard->mIceTimer[mRow]);
    if (mPosX + 10.0f < mBoard->mIceMinX[mRow] && GetBobsledPosition() == 0)
    {
        TakeDamage(6, 8U);
    }
}
void Zombie::DiggerLoseAxe()  //0x528240
{
    if (mZombiePhase == ZombiePhase::PHASE_DIGGER_TUNNELING)
    {
        mZombiePhase = ZombiePhase::PHASE_DIGGER_TUNNELING_PAUSE_WITHOUT_AXE;
        mPhaseCounter = 200;
        SetAnimRate(0.0f);
        UpdateAnimSpeed();
        AttachmentDetachCrossFadeParticleType(mAttachmentID, ParticleEffect::PARTICLE_DIGGER_TUNNEL, NULL);
        StopZombieSound();
    }
    mHasObject = false;
    ReanimShowTrack("Zombie_digger_pickaxe", RENDER_GROUP_HIDDEN);
    ReanimShowTrack("Zombie_digger_dirt", RENDER_GROUP_HIDDEN);
}
void Zombie::UpdateZombieDigger()  //0x528310
{
    if (mZombiePhase == ZombiePhase::PHASE_DIGGER_TUNNELING)
    {
        if (mPosX < 10.0f)
        {
            mZombiePhase = ZombiePhase::PHASE_DIGGER_RISING;
            mPhaseCounter = 130;
            mAltitude = -120.0f;
            PlayZombieReanim("anim_drill", ReanimLoopType::REANIM_LOOP, 0, 20.0f);
            mApp->PlayFoley(FoleyType::FOLEY_DIRT_RISE);
            mApp->PlayFoley(FoleyType::FOLEY_WAKEUP);
            AttachmentDetachCrossFadeParticleType(mAttachmentID, ParticleEffect::PARTICLE_DIGGER_TUNNEL, NULL);
            StopZombieSound();
            mApp->AddTodParticle(mPosX + 60.0f, mPosY + 118.0f, mRenderOrder + 1, ParticleEffect::PARTICLE_DIGGER_RISE);
            Reanimation* aDirtReanim = mApp->AddReanimation(mPosX + 13.0f, mPosY + 97.0f, mRenderOrder + 1, ReanimationType::REANIM_DIGGER_DIRT);
            aDirtReanim->mAnimRate = 24.0f;
        }
    }
    else if (mZombiePhase == ZombiePhase::PHASE_DIGGER_RISING)
    {
        if (mPhaseCounter > 40)
        {
            mAltitude = TodAnimateCurve(130, 40, mPhaseCounter, -120, 20, TodCurves::CURVE_EASE_OUT);
        }
        else
        {
            mAltitude = TodAnimateCurve(30, 0, mPhaseCounter, 20, 0, TodCurves::CURVE_EASE_IN);
        }
        if (mPhaseCounter == 30)
        {
            PlayZombieReanim("anim_landing", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 0, 12.0f);
        }
        if (mPhaseCounter == 0)
        {
            mZombiePhase = ZombiePhase::PHASE_DIGGER_STUNNED;
            mAltitude = 0.0f;
            PlayZombieReanim("anim_dizzy", ReanimLoopType::REANIM_LOOP, 10, 12.0f);
        }
    }
    else if (mZombiePhase == ZombiePhase::PHASE_DIGGER_TUNNELING_PAUSE_WITHOUT_AXE)
    {
        if (mPhaseCounter == 150)
        {
            AddAttachedReanim(23, 93, ReanimationType::REANIM_ZOMBIE_SURPRISE);
        }
        if (mPhaseCounter == 0)
        {
            mZombiePhase = ZombiePhase::PHASE_DIGGER_RISE_WITHOUT_AXE;
            mAltitude = -120.f;
            mPhaseCounter = 130;
            PlayZombieReanim("anim_landing", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 0, 0.0f);
            mApp->PlayFoley(FoleyType::FOLEY_DIRT_RISE);
            mApp->AddTodParticle(mPosX + 60.0f, mPosY + 118.0f, mRenderOrder + 1, ParticleEffect::PARTICLE_DIGGER_RISE);
            Reanimation* aDirtReanim = mApp->AddReanimation(mPosX + 13.0f, mPosY + 97.0f, mRenderOrder + 1, ReanimationType::REANIM_DIGGER_DIRT);
            aDirtReanim->mAnimRate = 24.0f;
        }
    }
    else if (mZombiePhase == ZombiePhase::PHASE_DIGGER_RISE_WITHOUT_AXE)
    {
        if (mPhaseCounter > 40)
        {
            mAltitude = TodAnimateCurve(130, 40, mPhaseCounter, -120, 20, TodCurves::CURVE_EASE_OUT);
        }
        else
        {
            mAltitude = TodAnimateCurve(30, 0, mPhaseCounter, 20, 0, TodCurves::CURVE_EASE_IN);
        }
        if (mPhaseCounter == 30)
        {
            PlayZombieReanim("anim_landing", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 20, 12.0f);
        }
        if (mPhaseCounter == 0)
        {
            mZombiePhase = ZombiePhase::PHASE_DIGGER_WALKING_WITHOUT_AXE;
            mAltitude = 0.0f;
            StartWalkAnim(20);
        }
    }
    else if (mZombiePhase == ZombiePhase::PHASE_DIGGER_STUNNED)
    {
        Reanimation* aBodyReanim = mApp->ReanimationGet(mBodyReanimID);
        if (aBodyReanim->mLoopCount > 1)
        {
            mZombiePhase = ZombiePhase::PHASE_DIGGER_WALKING;
            StartWalkAnim(20);
        }
    }
}
ZombieID Zombie::SummonBackupDancer(int theRow, int thePosX)  //0x528760
{
    if (!mBoard->RowCanHaveZombieType(theRow, ZombieType::ZOMBIE_BACKUP_DANCER))
        return ZombieID::ZOMBIEID_NULL;
    Zombie* aZombie = mBoard->AddZombie(ZombieType::ZOMBIE_BACKUP_DANCER, mFromWave);
    if (aZombie == NULL)
        return ZombieID::ZOMBIEID_NULL;
    aZombie->mPosX = thePosX;
    aZombie->mPosY = GetPosYBasedOnRow(theRow);
    aZombie->SetRow(theRow);
    aZombie->mX = (int)aZombie->mPosX;
    aZombie->mY = (int)aZombie->mPosY;
    aZombie->mZombiePhase = ZombiePhase::PHASE_DANCER_RISING;
    aZombie->mPhaseCounter = 150;
    aZombie->mAltitude = ZOMBIE_BACKUP_DANCER_RISE_HEIGHT;
    aZombie->mRelatedZombieID = mBoard->ZombieGetID(this);
    aZombie->SetAnimRate(0.0f);
    aZombie->mMindControlled = mMindControlled;
    int aParticleX = (int)aZombie->mPosX + 60;
    int aParticleY = (int)aZombie->mPosY + 110;
    if (aZombie->IsOnHighGround())
    {
        aParticleY -= HIGH_GROUND_HEIGHT;
    }
    int aRenderOrder = Board::MakeRenderOrder(RenderLayer::RENDER_LAYER_PARTICLE, theRow, 0);
    mApp->AddTodParticle(aParticleX, aParticleY, aRenderOrder, ParticleEffect::PARTICLE_DANCER_RISE);
    mApp->PlayFoley(FoleyType::FOLEY_GRAVESTONE_RUMBLE);
    return mBoard->ZombieGetID(aZombie);
}
void Zombie::SummonBackupDancers()  //0x528970
{
    if (!mHasHead)
        return;
    for (int i = 0; i < NUM_BACKUP_DANCERS; i++)
    {
        if (mBoard->ZombieTryToGet(mFollowerZombieID[i]) != NULL)
        {
            continue;
        }
        int aRow, aPosX;
        switch (i)
        {
        case 0:     aRow = mRow - 1;    aPosX = mPosX;          break;
        case 1:     aRow = mRow + 1;    aPosX = mPosX;          break;
        case 2:     aRow = mRow;        aPosX = mPosX - 100;    break;
        case 3:     aRow = mRow;        aPosX = mPosX + 100;    break;
        default:    TOD_ASSERT();                               break;
        }

        mFollowerZombieID[i] = SummonBackupDancer(aRow, aPosX);
    }
}

bool Zombie::NeedsMoreBackupDancers()  //0x528A50
{
    for (int i = 0; i < NUM_BACKUP_DANCERS; i++)
    {
        if (mBoard->ZombieTryToGet(mFollowerZombieID[i]) == NULL)
        {



            if (i == 0 && !mBoard->RowCanHaveZombieType(mRow - 1, ZombieType::ZOMBIE_BACKUP_DANCER))
            {
                continue;
            }

            if (i == 1 && !mBoard->RowCanHaveZombieType(mRow + 1, ZombieType::ZOMBIE_BACKUP_DANCER))
            {
                continue;
            }

            return true;
        }
    }
    return false;
}

void Zombie::PlayZombieReanim(const char* theTrackName, ReanimLoopType theLoopType, int theBlendTime, float theAnimRate)  //0x528B00
{
    Reanimation* aBodyReanim = mApp->ReanimationTryToGet(mBodyReanimID);

    if (aBodyReanim)  // [1051] 原为 if (aBodyReanim == NULL) return;。原版找不到动画时跳到函数最后的 pop esi / ret 10h（528B74）；另一个出口在 528B67
    {



        aBodyReanim->PlayReanim(theTrackName, theLoopType, theBlendTime, theAnimRate);

        if (theAnimRate != 0.0f)
        {
            mOrginalAnimRate = theAnimRate;
        }

        UpdateAnimSpeed();
    }
}
void Zombie::UpdateZombieBackupDancer()  //0x528B80
{
    if (mIsEating)
        return;



    if (mZombiePhase == ZombiePhase::PHASE_DANCER_RISING)
    {
        mAltitude = TodAnimateCurve(150, 0, mPhaseCounter, ZOMBIE_BACKUP_DANCER_RISE_HEIGHT, 0, TodCurves::CURVE_LINEAR);

        if (mPhaseCounter != 0)
            return;



        if (IsOnHighGround())
        {
            mAltitude = HIGH_GROUND_HEIGHT;
        }
    }

    ZombiePhase aDancerPhase = GetDancerPhase();
    if (aDancerPhase != mZombiePhase)
    {
        if (aDancerPhase == ZombiePhase::PHASE_DANCER_DANCING_LEFT)  // [1051] 原为 switch；原版的 UpdateZombieBackupDancer（528B80）与 UpdateZombieDancer（528CA0）里没有跳转表，是照源码顺序逐个比较的 if 链
        {
            mZombiePhase = aDancerPhase;
            PlayZombieReanim("anim_walk", ReanimLoopType::REANIM_LOOP, 10, 0.0f);
        }

        else if (aDancerPhase == ZombiePhase::PHASE_DANCER_WALK_TO_RAISE)
        {
            mZombiePhase = aDancerPhase;
            PlayZombieReanim("anim_armraise", ReanimLoopType::REANIM_LOOP, 10, 18.0f);
            Reanimation* aBodyReanim = mApp->ReanimationGet(mBodyReanimID);  // [1051] 原为 mApp->ReanimationTryToGet(mBodyReanimID)。原版是内联的 ReanimationGet（不检查编号是否有效）： 528C4C and edi,0FFFFh / 528C52 lea eax,[edi+4*edi] / shl eax,5 / 528C58 fstp [ecx+eax+4]，没有 call 453CB0
            aBodyReanim->mAnimTime = 0.6f;
        }



        else if (aDancerPhase == ZombiePhase::PHASE_DANCER_RAISE_LEFT_1 || aDancerPhase == ZombiePhase::PHASE_DANCER_RAISE_RIGHT_1 || aDancerPhase == ZombiePhase::PHASE_DANCER_RAISE_LEFT_2 || aDancerPhase == ZombiePhase::PHASE_DANCER_RAISE_RIGHT_2)
        {
            mZombiePhase = aDancerPhase;
            PlayZombieReanim("anim_armraise", ReanimLoopType::REANIM_LOOP, 10, 18.0f);
        }
    }
}


void Zombie::UpdateZombieDancer()  //0x528CA0
{
    if (mIsEating)
        return;

    if (mSummonCounter > 0)
    {
        mSummonCounter--;
        if (mSummonCounter == 0)
        {
            if (GetDancerFrame() == 12 && mHasHead && mPosX < 700.0f)
            {
                mZombiePhase = ZombiePhase::PHASE_DANCER_SNAPPING_FINGERS_WITH_LIGHT;
                PlayZombieReanim("anim_point", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 20, 24.0f);
            }
            else
            {
                mSummonCounter = 1;
            }
        }
    }

    if (mZombiePhase == ZombiePhase::PHASE_DANCER_DANCING_IN)
    {
        if (mHasHead && mPhaseCounter == 0)
        {
            mZombiePhase = ZombiePhase::PHASE_DANCER_SNAPPING_FINGERS;
            PlayZombieReanim("anim_point", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 20, 24.0f);
            PickRandomSpeed();
        }
    }
    else if (mZombiePhase == ZombiePhase::PHASE_DANCER_SNAPPING_FINGERS || mZombiePhase == ZombiePhase::PHASE_DANCER_SNAPPING_FINGERS_WITH_LIGHT)
    {
        // [1051] 原为 ReanimationTryToGet。原版是内联的 ReanimationGet（不检查编号是否有效）：
        //        528E6E mov eax,[edi+118h] / 528E76 and eax,0FFFFh / lea eax,[eax+4*eax] / shl eax,5 / 528E81 cmp [edx+eax+5Ch],0，没有 call 453CB0
        Reanimation* aBodyReanim = mApp->ReanimationGet(mBodyReanimID);
        if (aBodyReanim->mLoopCount > 0)
        {
            if (mZombiePhase == ZombiePhase::PHASE_DANCER_SNAPPING_FINGERS && mBoard->CountZombiesOnScreen() <= 15)
            {
                mApp->PlayFoley(FoleyType::FOLEY_DANCER);
            }

            SummonBackupDancers();
            mZombiePhase = ZombiePhase::PHASE_DANCER_SNAPPING_FINGERS_HOLD;
            mPhaseCounter = 200;
        }
    }
    else
    {
        if (mZombiePhase == ZombiePhase::PHASE_DANCER_SNAPPING_FINGERS_HOLD)
        {
            if (mPhaseCounter != 0)
                return;

            mZombiePhase = ZombiePhase::PHASE_DANCER_DANCING_LEFT;
            PlayZombieReanim("anim_walk", ReanimLoopType::REANIM_LOOP, 20, 0.0f);
        }

        ZombiePhase aDancerPhase = GetDancerPhase();
        if (aDancerPhase != mZombiePhase)
        {
            // [1051] 原为 switch；原版的 UpdateZombieBackupDancer（528B80）与 UpdateZombieDancer（528CA0）里没有跳转表，是照源码顺序逐个比较的 if 链
            if (aDancerPhase == ZombiePhase::PHASE_DANCER_DANCING_LEFT)
            {
                mZombiePhase = aDancerPhase;
                PlayZombieReanim("anim_walk", ReanimLoopType::REANIM_LOOP, 10, 0.0f);
            }
            else if (aDancerPhase == ZombiePhase::PHASE_DANCER_WALK_TO_RAISE)
            {
                mZombiePhase = aDancerPhase;
                PlayZombieReanim("anim_armraise", ReanimLoopType::REANIM_LOOP, 10, 18.0f);
                // [1051] 原为 ReanimationTryToGet。原版是内联的 ReanimationGet：528DEF mov eax,[edi+118h] / 528DFA and eax,0FFFFh / lea / shl eax,5 / 528E05 fstp [ecx+eax+4]
                mApp->ReanimationGet(mBodyReanimID)->mAnimTime = 0.6f;
            }
            else if (aDancerPhase == ZombiePhase::PHASE_DANCER_RAISE_LEFT_1 || aDancerPhase == ZombiePhase::PHASE_DANCER_RAISE_RIGHT_1 || aDancerPhase == ZombiePhase::PHASE_DANCER_RAISE_LEFT_2 || aDancerPhase == ZombiePhase::PHASE_DANCER_RAISE_RIGHT_2)
            {
                mZombiePhase = aDancerPhase;
                PlayZombieReanim("anim_armraise", ReanimLoopType::REANIM_LOOP, 10, 18.0f);
            }
        }

        if (mHasHead && mSummonCounter == 0 && NeedsMoreBackupDancers())
        {
            mSummonCounter = 100;
        }
    }
}


















//0x528EC0
void Zombie::UpdateZombieRiseFromGrave()
{
    if (mInPool)
    {
        mAltitude = TodAnimateCurve(50, 0, mPhaseCounter, -150, -40, TodCurves::CURVE_LINEAR) * mScaleZombie;
    }
    else
    {
        mAltitude = TodAnimateCurve(50, 0, mPhaseCounter, -200, 0, TodCurves::CURVE_LINEAR);
    }

    if (mPhaseCounter == 0)
    {
        mZombiePhase = ZombiePhase::PHASE_ZOMBIE_NORMAL;

        if (IsOnHighGround())
        {
            mAltitude = HIGH_GROUND_HEIGHT;
        }

        if (mInPool)
        {

            ReanimIgnoreClipRect("Zombie_duckytube", true);
            ReanimIgnoreClipRect("Zombie_whitewater", true);
            ReanimIgnoreClipRect("Zombie_outerarm_hand", true);
            ReanimIgnoreClipRect("Zombie_innerarm3", true);
        }
    }
}

bool Zombie::ZombiquariumFindClosestBrain()  //0x528F70
{
    if (mBoard->HasLevelAwardDropped())
        return false;

    if (mBodyHealth > 150)
        return false;

    GridItem* aBrainClosest = NULL;
    float aDistanceClosest = 0.0f;
    for (GridItem* aGridItem = NULL; mBoard->IterateGridItems(aGridItem); )
    {
        if (aGridItem->mGridItemType == GridItemType::GRIDITEM_BRAIN && aGridItem->mGridItemCounter >= 15)
        {
            float aDistance = Distance2D(aGridItem->mPosX + 15.0f, aGridItem->mPosY + 15.0f, mPosX + 50.0f, mPosY + 40.0f);
            if (aBrainClosest == NULL || aDistance < aDistanceClosest)
            {
                aDistanceClosest = aDistance;
                aBrainClosest = aGridItem;
            }
        }
    }

    if (aBrainClosest)
    {
        if (aDistanceClosest < 50.0f)
        {
            aBrainClosest->GridItemDie();
            mApp->PlayFoley(FoleyType::FOLEY_SLURP);

            // [1051] 原为 mBodyHealth += 200; if (mBodyHealth > mBodyMaxHealth) mBodyHealth = mBodyMaxHealth;。原版在寄存器里算完才写回一次：
            //        529105 mov eax,[edi+0C8h] / mov ecx,[edi+0CCh] / add eax,0C8h / 529116 cmp ecx,eax / jge / mov eax,ecx … 52912F mov [edi+0C8h],eax。结果相同。
            mBodyHealth = min(mBodyMaxHealth, mBodyHealth + 200);

            PlayZombieReanim("anim_aquarium_bite", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 10, 24.0f);
            mZombiePhase = ZombiePhase::PHASE_ZOMBIQUARIUM_BITE;
            mPhaseCounter = 200;
            return false;
        }

        float aRangeY = aBrainClosest->mPosY + 15.0f - (mPosY + 40.0f);
        float aRangeX = aBrainClosest->mPosX + 15.0f - (mPosX + 50.0f);
        // [1051] 原为直接读写 mVelZ。原版 5291AB mov al,1 / 5291AD fstp [edi+120h] / 5291B3 mov [edi+28h],3Fh（mZombiePhase 最后写）；
        //        经由引用读写 mVelZ 时编出来是这个次序。指向同一个成员，结果相同
        float& aVelZ = mVelZ;
        aVelZ = atan2(aRangeY, aRangeX);
        if (aVelZ < 0.0f)
        {
            aVelZ += PI * 2;
        }

        mZombiePhase = ZombiePhase::PHASE_ZOMBIQUARIUM_ACCEL;
        return true;
    }

    return false;
}













//0x5291E0
void Zombie::UpdateZombiquarium()
{
    if (IsDeadOrDying())
        return;

    float& num2 = mVelX;
    // [1051] 原为 ReanimationTryToGet。原版是内联的 ReanimationGet：529220 mov eax,[esi+118h] / 529229 and eax,0FFFFh / lea edi,[eax+4*eax] / shl edi,5 / add edi,[edx]
    //        （没有 movzx / cmp [edx+8] / cmp [+9Ch] 三项检查）。之后直接用这个指标，身体动画在这里一定存在，结果相同。
    Reanimation* aBodyReanim = mApp->ReanimationGet(mBodyReanimID);
    if (mZombiePhase == ZombiePhase::PHASE_ZOMBIQUARIUM_BITE)
    {
        if (aBodyReanim->mLoopCount > 0)
        {
            float aAnimRate = RandRangeFloat(8.0f, 10.0f);
            PlayZombieReanim("anim_aquarium_swim", ReanimLoopType::REANIM_LOOP, 20, aAnimRate);

            mZombiePhase = ZombiePhase::PHASE_ZOMBIQUARIUM_DRIFT;
            mPhaseCounter = 100;
        }
    }
    // 原为 else if (!ZombiquariumFindClosestBrain() && mPhaseCounter == 0)。测试版 52E660 第 3514 行 FindClosestBrain、
    //        第 3517 行 mPhaseCounter、第 3519 行 Rand(7)：两个条件各自一句，中间正好放得下一个空的分支（3515 { 3516 }）
    else if (ZombiquariumFindClosestBrain())
    {
    }
    else if (mPhaseCounter == 0)
    {
        int aPhaseHit = Rand(7);
        if (aPhaseHit <= 4)
        {
            mZombiePhase = ZombiePhase::PHASE_ZOMBIQUARIUM_ACCEL;
            mVelZ = RandRangeFloat(0.0f, PI * 2);
            mPhaseCounter = RandRangeInt(300, 1000);
            aBodyReanim->mAnimRate = RandRangeFloat(15.0f, 20.0f);
        }
        //else if (aPhaseHit == 4)
        //{
        //    mZombiePhase = ZombiePhase::PHASE_ZOMBIQUARIUM_DRIFT;
        //    mVelZ = PI * 1.5f;
        //    mPhaseCounter = RandRangeInt(300, 1000);
        //    aBodyReanim->mAnimRate = RandRangeFloat(8.0f, 10.0f);
        //}
        else if (aPhaseHit == 5)
        {
            mZombiePhase = ZombiePhase::PHASE_ZOMBIQUARIUM_BACK_AND_FORTH;
            mVelZ = 0.0f;
            mPhaseCounter = RandRangeInt(300, 1000);
            aBodyReanim->mAnimRate = RandRangeFloat(15.0f, 20.0f);
        }
        else
        {
            mZombiePhase = ZombiePhase::PHASE_ZOMBIQUARIUM_BACK_AND_FORTH;
            mVelZ = PI;
            mPhaseCounter = RandRangeInt(300, 1000);
            aBodyReanim->mAnimRate = RandRangeFloat(15.0f, 20.0f);
        }
    }

    float aVelX = cos(mVelZ);
    float aVelY = sin(mVelZ);
    bool aIsOutOfBounds = false;
    if (mPosX < 0.0f && aVelX < 0.0f)
    {
        aIsOutOfBounds = true;
    }
    else if (mPosX > 680.0f && aVelX > 0.0f)
    {
        aIsOutOfBounds = true;
    }
    else if (mPosY < 100.0f && aVelY < 0.0f)
    {
        aIsOutOfBounds = true;
    }
    else if (mPosY > 400.0f && aVelY > 0.0f)
    {
        aIsOutOfBounds = true;
    }

    float aMaxSpeed = 0.5f;
    if (aIsOutOfBounds)
    {
        aMaxSpeed = mVelX * 0.3f;
        mPhaseCounter = min(100, mPhaseCounter);
    }
    else if (mZombiePhase == ZombiePhase::PHASE_ZOMBIQUARIUM_ACCEL)
    {
        aMaxSpeed = 0.5f;
    }
    else if (mZombiePhase == ZombiePhase::PHASE_ZOMBIQUARIUM_BACK_AND_FORTH)
    {
        if (mPosX < 200.0f && aVelX < 0.0f)
        {
            mVelZ = 0.0f;
        }

        if (mPosX > 550.0f && aVelX > 0.0f)  // [1051] 原为 ||
        {
            mVelZ = PI;
        }

        aMaxSpeed = 0.3f;
    }
    else if (mZombiePhase == ZombiePhase::PHASE_ZOMBIQUARIUM_DRIFT || mZombiePhase == ZombiePhase::PHASE_ZOMBIQUARIUM_BITE)
    {
        aMaxSpeed = 0.05f;
    }

    num2 = min(aMaxSpeed, num2 + 0.01f);  // 原为 mVelX = min(aMaxSpeed, mVelX + 0.01f); 与 aVelX *= mVelX; aVelY *= mVelX;（经由开头的引用 num2 读写同一个成员，结果相同）。原版 52949F fst [esi+34h] 之后 5294A2 才载入 mBoard：经由引用的写入挡住载入上移
    aVelX *= num2;
    aVelY *= num2; Board* aBoard = mBoard;  // 原版 5294A2 mov eax,[esi+4] 在位置的两个存入 5294BC、5294C6 之前：下面经由引用写位置时，mBoard 要先存成区域变数才编成这样；直接写 mPosX += aVelX; mPosY += aVelY; 时不用区域变数也在这里载入
    // [1051] 原为 mPosX += aVelX; mPosY += aVelY;。原版 5294AB fstp [esp+8]（aVelY 单独存一格）、5294BF fld [esi+30h] / 5294C2 fadd [esp+8]（先载入 mPosY）；
    //        num2 是引用时，直接写 mPosX += aVelX; mPosY += aVelY; 不带 LTCG 编译也是这个次序，整个建置里 mPosY 的两个加数对调（对照建置）；num2 的三句也照上游写时别的次序也不同
    float& aPosX = mPosX;
    aPosX += aVelX;
    float& aPosY = mPosY;
    aPosY += aVelY;

    if (!aBoard->HasLevelAwardDropped())  // 原为 mBoard->HasLevelAwardDropped()（见上面 aBoard 那一句）
    {
        if (mSummonCounter > 0)
        {
            mSummonCounter--;
            if (mSummonCounter == 0)
            {
                mApp->PlayFoley(FoleyType::FOLEY_SPAWN_SUN);
                mBoard->AddCoin(mX + 50, mY + 40, CoinType::COIN_SUN, CoinMotion::COIN_MOTION_FROM_PLANT);
                mSummonCounter = RandRangeInt(1000, 1500);
            }
        }

        if (mZombieAge % 100 == 0)
        {
            TakeDamage(10, 8U);
            if (IsDeadOrDying())
            {
                mApp->PlaySample(SOUND_ZOMBAQUARIUM_DIE);
            }
        }
    }
}



//0x5295F0
void Zombie::UpdateZombiePool()
{
    if (mZombieHeight == ZombieHeight::HEIGHT_OUT_OF_POOL)
    {
        mAltitude++;

        if (mZombieType == ZombieType::ZOMBIE_SNORKEL)
        {

            mAltitude++;
        }

        if (mAltitude >= 0.0f)
        {
            mAltitude = 0.0f;
            mZombieHeight = ZombieHeight::HEIGHT_ZOMBIE_NORMAL;
            mInPool = false;
        }
    }
    else if (mZombieHeight == ZombieHeight::HEIGHT_IN_TO_POOL)
    {
        mAltitude--;
        // [1051] 原为 int aDepth = -40 * mScaleZombie;（编出来是 fmul qword ptr [-40.0]）。原版乘的是 float 常数：52967C fmul dword ptr [6796D0]（6796D0 = C2200000h = -40.0f）。
        //        单档实验：-40 * f、-40.0f * f、f * -40.0f、(int)(f * -40.0f)、const float 变量……全是 qword；
        //        只有“整数变量的复合赋值”int d = -40; d *= f;（整数常数先转成 float）是 fmul dword ptr。-40 在两种型别下都能精确表示，结果相同。
        int aDepth = -40;




        aDepth *= mScaleZombie;

        if (mAltitude <= aDepth)
        {
            mAltitude = aDepth;
            mZombieHeight = ZombieHeight::HEIGHT_ZOMBIE_NORMAL;
            StartWalkAnim(0);
        }
    }









    else if (mZombieHeight == ZombieHeight::HEIGHT_DRAGGED_UNDER)
    {
        mAltitude--;
    }
}

void Zombie::UpdateZombieHighGround()  //0x5296E0
{
    if (mZombieType == ZombieType::ZOMBIE_POGO)
        return;



    if (mZombieHeight == ZombieHeight::HEIGHT_UP_TO_HIGH_GROUND)
    {
        mAltitude++;

        if (mAltitude >= HIGH_GROUND_HEIGHT)
        {
            mAltitude = HIGH_GROUND_HEIGHT;
            mZombieHeight = ZombieHeight::HEIGHT_ZOMBIE_NORMAL;
        }
    }
    else if (mZombieHeight == ZombieHeight::HEIGHT_DOWN_OFF_HIGH_GROUND)
    {
        mAltitude--;

        if (mAltitude <= 0.0f)
        {
            mAltitude = 0.0f;
            mZombieHeight = ZombieHeight::HEIGHT_ZOMBIE_NORMAL;
            mOnHighGround = false;
        }
    }
}

void Zombie::UpdateZombieFalling()  //0x529770
{
    mAltitude--;

    if (mZombiePhase == ZombiePhase::PHASE_POLEVAULTER_PRE_VAULT)
    {

        mAltitude--;
    }

    int aGroundHeight = 0;

    if (IsOnHighGround())
    {
        aGroundHeight = HIGH_GROUND_HEIGHT;
    }

    if (mAltitude <= aGroundHeight)
    {
        mAltitude = aGroundHeight;
        mZombieHeight = ZombieHeight::HEIGHT_ZOMBIE_NORMAL;
    }
}

void Zombie::OverrideParticleScale(TodParticleSystem* aParticle)  //0x5297F0
{
    if (aParticle == NULL)
    {
        return;
    }

    aParticle->OverrideScale(NULL, mScaleZombie);
}

void Zombie::OverrideParticleColor(TodParticleSystem* aParticle)  //0x529810
{
    if (aParticle == NULL)
    {
        return;
    }

    if (mMindControlled)
    {
        aParticle->OverrideColor(NULL, ZOMBIE_MINDCONTROLLED_COLOR);
        aParticle->OverrideExtraAdditiveDraw(NULL, true);
    }
    else if (mChilledCounter > 0 || mIceTrapCounter > 0)
    {
        aParticle->OverrideColor(NULL, Color(75, 75, 255, 255));
        aParticle->OverrideExtraAdditiveDraw(NULL, true);
    }
}

void Zombie::DropFlag()  //0x529870
{
    if (mZombieType != ZombieType::ZOMBIE_FLAG || !mHasObject)
        return;

    mApp->RemoveReanimation(mSpecialHeadReanimID);
    ReanimShowPrefix("anim_innerarm", RENDER_GROUP_NORMAL);
    ReanimShowTrack("Zombie_flaghand", RENDER_GROUP_HIDDEN);
    ReanimShowTrack("Zombie_innerarm_screendoor", RENDER_GROUP_HIDDEN);
    mHasObject = false;

    float aFlagPosX, aFlagPosY;
    GetTrackPosition("Zombie_flaghand", aFlagPosX, aFlagPosY);
    TodParticleSystem* aParticle = mApp->AddTodParticle(aFlagPosX + 6.0f, aFlagPosY - 45.0f, mRenderOrder + 1, ParticleEffect::PARTICLE_ZOMBIE_FLAG);
    OverrideParticleColor(aParticle);
    OverrideParticleScale(aParticle);
}



//0x529970
void Zombie::DropPole()
{
    if (mZombieType != ZombieType::ZOMBIE_POLEVAULTER)
        return;



    ReanimShowPrefix("Zombie_polevaulter_innerarm", RENDER_GROUP_HIDDEN);
    ReanimShowPrefix("Zombie_polevaulter_innerhand", RENDER_GROUP_HIDDEN);
    ReanimShowPrefix("Zombie_polevaulter_pole", RENDER_GROUP_HIDDEN);
}

void Zombie::DropHead(unsigned int theDamageFlags)  //0x529A30
{
    if (!CanLoseBodyParts() || !mHasHead)
        return;

    if (mButteredCounter > 0)
    {
        mButteredCounter = 0;
        UpdateAnimSpeed();
    }

    mHasHead = false;
    // [1051] 原为这三句包在辅助函数 SetupReanimForLostHead() 里；原版直接写在这里（DropHead 里有 7 处 call ReanimShowPrefix）
    ReanimShowPrefix("anim_head", RENDER_GROUP_HIDDEN);
    ReanimShowPrefix("anim_hair", RENDER_GROUP_HIDDEN);
    ReanimShowPrefix("anim_tongue", RENDER_GROUP_HIDDEN);
    if (TestBit(theDamageFlags, DamageFlags::DAMAGE_DOESNT_LEAVE_BODY))
    {
        return;
    }

    // [1051] 原为 if (Zombie::IsZombotany(mZombieType))。原版六个比较全是 je 跳到函数最后的那一块（529B06…529B33 je 529EB3），
    //        那一块做完接到提早返回共用的 529EDC pop / ret 8；经过内联的 IsZombotany 时，最后一个比较是 jne、这一块紧接在后面并有自己的 ret 8。
    //        直接写出比较（顺序与上游的 IsZombotany 相同）才是原版的排法（单档实验：和两种经过内联函数的写法比过）。结果相同。
    if (mZombieType == ZombieType::ZOMBIE_PEA_HEAD ||
        mZombieType == ZombieType::ZOMBIE_WALLNUT_HEAD ||
        mZombieType == ZombieType::ZOMBIE_TALLNUT_HEAD ||
        mZombieType == ZombieType::ZOMBIE_JALAPENO_HEAD ||
        mZombieType == ZombieType::ZOMBIE_GATLING_HEAD ||
        mZombieType == ZombieType::ZOMBIE_SQUASH_HEAD)
    {
        mApp->ReanimationGet(mSpecialHeadReanimID)->ReanimationDie();
        mSpecialHeadReanimID = ReanimationID::REANIMATIONID_NULL;
        return;
    }

    int aRenderOrder = mRenderOrder + 1;
    ZombieDrawPosition aDrawPos;
    GetDrawPos(aDrawPos);
    float aPosX = mPosX + aDrawPos.mImageOffsetX + aDrawPos.mHeadX + 11.0f;
    float aPosY = mPosY + aDrawPos.mImageOffsetY + aDrawPos.mHeadY + aDrawPos.mBodyY + 21.0f;
    if (mBodyReanimID != ReanimationID::REANIMATIONID_NULL)
    {
        GetTrackPosition("anim_head1", aPosX, aPosY);
    }

    ParticleEffect aEffect = ParticleEffect::PARTICLE_ZOMBIE_HEAD;
    if (mZombiePhase == ZombiePhase::PHASE_ZOMBIE_MOWERED)
    {
        aEffect = ParticleEffect::PARTICLE_MOWERED_ZOMBIE_HEAD;
    }
    else if (mInPool)
    {
        aEffect = ParticleEffect::PARTICLE_ZOMBIE_HEAD_POOL;
    }
    if (mZombieType == ZombieType::ZOMBIE_DANCER)
    {
        aRenderOrder = mRenderOrder - 1;
    }
    if (mZombieType == ZombieType::ZOMBIE_NEWSPAPER)
    {
        aEffect = ParticleEffect::PARTICLE_ZOMBIE_NEWSPAPER_HEAD;
    }
    else if (mZombieType == ZombieType::ZOMBIE_POGO)
    {
        PogoBreak(theDamageFlags);
        aEffect = ParticleEffect::PARTICLE_ZOMBIE_POGO_HEAD;
    }
    else if (mZombieType == ZombieType::ZOMBIE_BALLOON)
    {
        ReanimShowPrefix("anim_hat", RENDER_GROUP_HIDDEN);
        ReanimShowPrefix("hat", RENDER_GROUP_HIDDEN);
        aEffect = ParticleEffect::PARTICLE_ZOMBIE_BALLOON_HEAD;
    }
    else if (mZombieType == ZombieType::ZOMBIE_POLEVAULTER)
    {
        DropPole();
    }
    else if (mZombieType == ZombieType::ZOMBIE_FLAG)
    {
        DropFlag();
    }

    TodParticleSystem* aParticle = mApp->AddTodParticle(aPosX, aPosY, aRenderOrder, aEffect);
    OverrideParticleColor(aParticle);
    OverrideParticleScale(aParticle);
    if (aParticle)
    {
        if (mZombieType == ZombieType::ZOMBIE_DANCER)
        {
            aParticle->OverrideImage(NULL, IMAGE_ZOMBIEDANCERHEAD);
        }
        else if (mZombieType == ZombieType::ZOMBIE_BACKUP_DANCER)
        {
            ReanimShowPrefix("anim_earing", RENDER_GROUP_HIDDEN);
            aParticle->OverrideImage(NULL, IMAGE_ZOMBIEBACKUPDANCERHEAD);
        }
        else if (mZombieType == ZombieType::ZOMBIE_BOBSLED)
        {
            aParticle->OverrideImage(NULL, IMAGE_ZOMBIEBOBSLEDHEAD);
        }
        else if (mZombieType == ZombieType::ZOMBIE_LADDER)
        {
            aParticle->OverrideImage(NULL, IMAGE_ZOMBIELADDERHEAD);
        }
        else if (mZombieType == ZombieType::ZOMBIE_IMP)
        {
            aParticle->OverrideImage(NULL, IMAGE_ZOMBIEIMPHEAD);
        }
        else if (mZombieType == ZombieType::ZOMBIE_FOOTBALL)
        {
            aParticle->OverrideImage(NULL, IMAGE_ZOMBIEFOOTBALLHEAD);
        }
        else if (mZombieType == ZombieType::ZOMBIE_POLEVAULTER)
        {
            aParticle->OverrideImage(NULL, IMAGE_ZOMBIEPOLEVAULTERHEAD);
        }
        else if (mZombieType == ZombieType::ZOMBIE_SNORKEL)
        {
            aParticle->OverrideImage(NULL, IMAGE_REANIM_ZOMBIE_SNORKLE_HEAD);
        }
        else if (mZombieType == ZombieType::ZOMBIE_DIGGER)
        {
            aParticle->OverrideImage(NULL, IMAGE_ZOMBIEDIGGERHEAD);
        }
        else if (mZombieType == ZombieType::ZOMBIE_DOLPHIN_RIDER)
        {
            aParticle->OverrideImage(NULL, IMAGE_ZOMBIEDOLPHINRIDERHEAD);
        }
        else if (mZombieType == ZombieType::ZOMBIE_YETI)
        {
            aParticle->OverrideImage(NULL, IMAGE_ZOMBIEYETIHEAD);
        }
    }

    Reanimation* aBodyReanim = mApp->ReanimationTryToGet(mBodyReanimID);
    if (mBoard->mMustacheMode && aBodyReanim->TrackExists("Zombie_mustache"))
    {
        ReanimShowPrefix("Zombie_mustache", RENDER_GROUP_HIDDEN);

        TodParticleSystem* aMustacheParticle = mApp->AddTodParticle(aPosX, aPosY, aRenderOrder, ParticleEffect::PARTICLE_ZOMBIE_MUSTACHE);
        OverrideParticleColor(aMustacheParticle);
        OverrideParticleScale(aMustacheParticle);

        Image* aMustacheImage = aBodyReanim->GetImageOverride("Zombie_mustache");
        if (aMustacheParticle && aMustacheImage)
        {
            aMustacheParticle->OverrideImage(NULL, aMustacheImage);
        }
    }
    if (mBoard->mFutureMode)
    {
        Image* aHeadImage = aBodyReanim->GetImageOverride("anim_head1");
        int aFrame = -1;
        if (aHeadImage)
        {
            if (aHeadImage == IMAGE_REANIM_ZOMBIE_HEAD_SUNGLASSES1)
            {
                aFrame = 0;
            }
            else if (aHeadImage == IMAGE_REANIM_ZOMBIE_HEAD_SUNGLASSES2)
            {
                aFrame = 1;
            }
            else if (aHeadImage == IMAGE_REANIM_ZOMBIE_HEAD_SUNGLASSES3)
            {
                aFrame = 2;
            }
            else if (aHeadImage == IMAGE_REANIM_ZOMBIE_HEAD_SUNGLASSES4)
            {
                aFrame = 3;
            }
        }

        if (aFrame != -1)
        {
            TodParticleSystem* aSunglassParticle = mApp->AddTodParticle(aPosX, aPosY, aRenderOrder, ParticleEffect::PARTICLE_ZOMBIE_FUTURE_GLASSES);
            OverrideParticleColor(aSunglassParticle);
            OverrideParticleScale(aSunglassParticle);
            if (aSunglassParticle)
            {
                aSunglassParticle->OverrideFrame(NULL, aFrame);
            }
        }
    }
    if (mBoard->mPinataMode && mZombiePhase != ZombiePhase::PHASE_ZOMBIE_MOWERED)
    {
        TodParticleSystem* aPinataParticle = mApp->AddTodParticle(aPosX, aPosY, aRenderOrder, ParticleEffect::PARTICLE_PINATA);
        OverrideParticleScale(aPinataParticle);  // [1051] 原为 OverrideParticleScale(aParticle)
    }

    mApp->PlayFoley(FoleyType::FOLEY_LIMBS_POP);
}








// [1051] 上游分成 SetupReanimForLostArm（下面“mHasArm = false;”之后到 PlayFoley 之前的全部内容）与 DropArm 两个；
//        原版只有 DropArm 一个函数（1399 字节），测试版的 PDB 里也没有 SetupReanimForLostArm
//0x529EF0
void Zombie::DropArm(unsigned int theDamageFlags)
{
    if (!CanLoseBodyParts())
    {
        return;
    }
    if (mShieldType == ShieldType::SHIELDTYPE_DOOR || mShieldType == ShieldType::SHIELDTYPE_NEWSPAPER)
    {
        return;
    }
    if (mZombiePhase == ZombiePhase::PHASE_SNORKEL_INTO_POOL || mZombiePhase == ZombiePhase::PHASE_DOLPHIN_WALKING ||
        mZombiePhase == ZombiePhase::PHASE_DOLPHIN_INTO_POOL || mZombiePhase == ZombiePhase::PHASE_DOLPHIN_RIDING ||
        mZombiePhase == ZombiePhase::PHASE_DOLPHIN_IN_JUMP || mZombiePhase == ZombiePhase::PHASE_NEWSPAPER_READING)
    {
        return;
    }
    if (!mHasArm)
    {
        return;
    }

    mHasArm = false;
    // [1051] 这一段原为 switch (mZombieType)；原版依 FOOTBALL、NEWSPAPER、POLEVAULTER 的顺序逐个比较（529FB6 cmp esi,7 / 529FD9 cmp esi,5 / 529FF8 cmp esi,3）
    if (mZombieType == ZombieType::ZOMBIE_FOOTBALL)
    {
        ReanimShowPrefix("Zombie_football_leftarm_lower", RENDER_GROUP_HIDDEN);
        ReanimShowPrefix("Zombie_football_leftarm_hand", RENDER_GROUP_HIDDEN);
    }
    else if (mZombieType == ZombieType::ZOMBIE_NEWSPAPER)
    {
        ReanimShowTrack("Zombie_paper_hands", RENDER_GROUP_HIDDEN);
        ReanimShowTrack("Zombie_paper_leftarm_lower", RENDER_GROUP_HIDDEN);
    }
    else if (mZombieType == ZombieType::ZOMBIE_POLEVAULTER)
    {
        ReanimShowTrack("Zombie_polevaulter_outerarm_lower", RENDER_GROUP_HIDDEN);
        ReanimShowTrack("Zombie_outerarm_hand", RENDER_GROUP_HIDDEN);
    }
    else
    {
        ReanimShowPrefix("Zombie_outerarm_lower", RENDER_GROUP_HIDDEN);
        ReanimShowPrefix("Zombie_outerarm_hand", RENDER_GROUP_HIDDEN);
    }

    ZombieDrawPosition aDrawPos;
    GetDrawPos(aDrawPos);
    float aPosX = mPosX + aDrawPos.mImageOffsetX + 45.0f;
    float aPosY = mPosY + aDrawPos.mImageOffsetY + aDrawPos.mBodyY + 78.0f;
    if (IsWalkingBackwards())
    {
        aPosX += 36.0f;
    }

    Reanimation* aBodyReanim = mApp->ReanimationTryToGet(mBodyReanimID);
    if (aBodyReanim)
    {
        // [1051] 原为 switch (mZombieType)；原版是照这个顺序逐个比较的 if 链（52A097 起 cmp eax,7 / 5 / 3 / 10h …）
        if (mZombieType == ZombieType::ZOMBIE_FOOTBALL)
        {
            GetTrackPosition("zombie_football_leftarm_hand", aPosX, aPosY);  // [1051] 这个函数里有 12 处轨道名开头原为大写的 Zombie_；原版是小写（比对不分大小写，结果相同）
            aBodyReanim->SetImageOverride("zombie_football_leftarm_upper", IMAGE_REANIM_ZOMBIE_FOOTBALL_LEFTARM_UPPER2);  // [1051]
        }
        else if (mZombieType == ZombieType::ZOMBIE_NEWSPAPER)
        {
            GetTrackPosition("Zombie_paper_leftarm_lower", aPosX, aPosY);
            aBodyReanim->SetImageOverride("Zombie_paper_leftarm_upper", IMAGE_REANIM_ZOMBIE_PAPER_LEFTARM_UPPER2);
        }
        else if (mZombieType == ZombieType::ZOMBIE_POLEVAULTER)
        {
            GetTrackPosition("Zombie_polevaulter_outerarm_lower", aPosX, aPosY);
            aBodyReanim->SetImageOverride("Zombie_polevaulter_outerarm_upper", IMAGE_REANIM_ZOMBIE_POLEVAULTER_OUTERARM_UPPER2);
        }
        else if (mZombieType == ZombieType::ZOMBIE_BALLOON)
        {
            GetTrackPosition("zombie_outerarm_lower", aPosX, aPosY);  // [1051]
            aBodyReanim->SetImageOverride("Zombie_outerarm_upper", IMAGE_REANIM_ZOMBIE_BALLOON_OUTERARM_UPPER2);
        }
        else if (mZombieType == ZombieType::ZOMBIE_IMP)
        {
            GetTrackPosition("zombie_outerarm_lower", aPosX, aPosY);  // [1051]
            aBodyReanim->SetImageOverride("Zombie_imp_outerarm_upper", IMAGE_REANIM_ZOMBIE_IMP_ARM1_BONE);
        }
        else if (mZombieType == ZombieType::ZOMBIE_DIGGER)
        {
            GetTrackPosition("zombie_outerarm_lower", aPosX, aPosY);  // [1051]
            aBodyReanim->SetImageOverride("Zombie_digger_outerarm_upper", IMAGE_REANIM_ZOMBIE_DIGGER_OUTERARM_UPPER2);
        }
        else if (mZombieType == ZombieType::ZOMBIE_BOBSLED)
        {
            GetTrackPosition("zombie_outerarm_lower", aPosX, aPosY);  // [1051]
            aBodyReanim->SetImageOverride("Zombie_dolphinrider_outerarm_upper", IMAGE_REANIM_ZOMBIE_BOBSLED_OUTERARM_UPPER2);
        }
        else if (mZombieType == ZombieType::ZOMBIE_JACK_IN_THE_BOX)
        {
            GetTrackPosition("Zombie_jackbox_outerarm_lower", aPosX, aPosY);
            aBodyReanim->SetImageOverride("Zombie_jackbox_outerarm_lower", IMAGE_REANIM_ZOMBIE_JACKBOX_OUTERARM_LOWER2);
        }
        else if (mZombieType == ZombieType::ZOMBIE_SNORKEL)
        {
            GetTrackPosition("Zombie_outerarm_lower", aPosX, aPosY);
            aBodyReanim->SetImageOverride("Zombie_snorkle_outerarm_upper", IMAGE_REANIM_ZOMBIE_SNORKLE_OUTERARM_UPPER2);
        }
        else if (mZombieType == ZombieType::ZOMBIE_DOLPHIN_RIDER)
        {
            GetTrackPosition("zombie_outerarm_lower", aPosX, aPosY);  // [1051]
            aBodyReanim->SetImageOverride("Zombie_dolphinrider_outerarm_upper", IMAGE_REANIM_ZOMBIE_DOLPHINRIDER_OUTERARM_UPPER2);
        }
        else if (mZombieType == ZombieType::ZOMBIE_POGO)
        {
            GetTrackPosition("zombie_outerarm_lower", aPosX, aPosY);  // [1051]
            aBodyReanim->SetImageOverride("Zombie_outerarm_upper", IMAGE_REANIM_ZOMBIE_POGO_OUTERARM_UPPER2);
            aBodyReanim->SetImageOverride("Zombie_pogo_stickhands", IMAGE_REANIM_ZOMBIE_POGO_STICKHANDS2);
            aBodyReanim->SetImageOverride("Zombie_pogo_stick", IMAGE_REANIM_ZOMBIE_POGO_STICKDAMAGE2);
            aBodyReanim->SetImageOverride("Zombie_pogo_stick2", IMAGE_REANIM_ZOMBIE_POGO_STICK2DAMAGE2);
        }
        else if (mZombieType == ZombieType::ZOMBIE_FLAG)
        {
            GetTrackPosition("zombie_outerarm_lower", aPosX, aPosY);  // [1051]
            aBodyReanim->SetImageOverride("Zombie_outerarm_upper", IMAGE_REANIM_ZOMBIE_OUTERARM_UPPER2);
            Reanimation* aHeadReanim = mApp->ReanimationTryToGet(mSpecialHeadReanimID);
            if (aHeadReanim)
            {
            aHeadReanim->SetImageOverride("Zombie_flag", IMAGE_REANIM_ZOMBIE_FLAG3);
            }
        }
        else if (mZombieType == ZombieType::ZOMBIE_DANCER)
        {
            GetTrackPosition("zombie_outerarm_lower", aPosX, aPosY);  // [1051]
            aBodyReanim->SetImageOverride("Zombie_Jackson_outerarm_upper", IMAGE_REANIM_ZOMBIE_JACKSON_OUTERARM_UPPER2);
        }
        else if (mZombieType == ZombieType::ZOMBIE_BACKUP_DANCER)
        {
            GetTrackPosition("zombie_outerarm_lower", aPosX, aPosY);  // [1051]
        }
        else if (mZombieType == ZombieType::ZOMBIE_LADDER)
        {
            GetTrackPosition("Zombie_outerarm_hand", aPosX, aPosY);
            aBodyReanim->SetImageOverride("Zombie_ladder_outerarm_upper", IMAGE_REANIM_ZOMBIE_LADDER_OUTERARM_UPPER2);
        }
        else if (mZombieType == ZombieType::ZOMBIE_YETI)
        {
            GetTrackPosition("Zombie_outerarm_hand", aPosX, aPosY);
            aBodyReanim->SetImageOverride("Zombie_yeti_outerarm_upper", IMAGE_REANIM_ZOMBIE_YETI_OUTERARM_UPPER2);
        }
        else
        {
            GetTrackPosition("zombie_outerarm_lower", aPosX, aPosY);  // [1051]
            aBodyReanim->SetImageOverride("Zombie_outerarm_upper", IMAGE_REANIM_ZOMBIE_OUTERARM_UPPER2);
        }
    }

    if (!mInPool && !TestBit(theDamageFlags, DamageFlags::DAMAGE_DOESNT_LEAVE_BODY))
    {
        ParticleEffect aEffect = ParticleEffect::PARTICLE_ZOMBIE_ARM;
        if (mZombiePhase == ZombiePhase::PHASE_ZOMBIE_MOWERED)
        {
            aEffect = ParticleEffect::PARTICLE_MOWERED_ZOMBIE_ARM;
        }

        TodParticleSystem* aParticle = mApp->AddTodParticle(aPosX, aPosY, mRenderOrder + 1, aEffect);
        OverrideParticleColor(aParticle);
        OverrideParticleScale(aParticle);

        if (aParticle)
        {
            // [1051] 原为 switch (mZombieType)；原版是 if 链（52A3B4 起 cmp eax,7 / 5 / 8 / 9 …）
            if (mZombieType == ZombieType::ZOMBIE_FOOTBALL)
            {
                aParticle->OverrideImage(NULL, IMAGE_REANIM_ZOMBIE_FOOTBALL_LEFTARM_HAND);
            }
            else if (mZombieType == ZombieType::ZOMBIE_NEWSPAPER)
            {
                aParticle->OverrideImage(NULL, IMAGE_REANIM_ZOMBIE_PAPER_LEFTARM_LOWER);
            }
            else if (mZombieType == ZombieType::ZOMBIE_DANCER)
            {
                aParticle->OverrideImage(NULL, IMAGE_REANIM_ZOMBIE_JACKSON_OUTERARM_HAND);
            }
            else if (mZombieType == ZombieType::ZOMBIE_BACKUP_DANCER)
            {
                aParticle->OverrideImage(NULL, IMAGE_REANIM_ZOMBIE_DANCER_INNERARM_HAND);
            }
            else if (mZombieType == ZombieType::ZOMBIE_BOBSLED)
            {
                aParticle->OverrideImage(NULL, IMAGE_REANIM_ZOMBIE_BOBSLED_OUTERARM_HAND);
            }
            else if (mZombieType == ZombieType::ZOMBIE_IMP)
            {
                aParticle->OverrideImage(NULL, IMAGE_REANIM_ZOMBIE_IMP_ARM2);
            }
            else if (mZombieType == ZombieType::ZOMBIE_YETI)
            {
                aParticle->OverrideImage(NULL, IMAGE_REANIM_ZOMBIE_YETI_OUTERARM_HAND);
            }
            else if (mZombieType == ZombieType::ZOMBIE_JACK_IN_THE_BOX)
            {
                aParticle->OverrideImage(NULL, IMAGE_ZOMBIEJACKBOXARM);
            }
            else if (mZombieType == ZombieType::ZOMBIE_DIGGER)
            {
                aParticle->OverrideImage(NULL, IMAGE_ZOMBIEDIGGERARM);
            }
            else if (mZombieType == ZombieType::ZOMBIE_POLEVAULTER || mZombieType == ZombieType::ZOMBIE_BALLOON || mZombieType == ZombieType::ZOMBIE_DOLPHIN_RIDER || mZombieType == ZombieType::ZOMBIE_POGO || mZombieType == ZombieType::ZOMBIE_LADDER)
            {
                aParticle->OverrideImage(NULL, IMAGE_REANIM_ZOMBIE_OUTERARM_HAND);
            }
        }
    }
    mApp->PlayFoley(FoleyType::FOLEY_LIMBS_POP);
}

bool Zombie::CanLoseBodyParts()
{
    if (
        mZombieType != ZombieType::ZOMBIE_ZAMBONI && 
        mZombieType != ZombieType::ZOMBIE_BUNGEE && 
        mZombieType != ZombieType::ZOMBIE_CATAPULT && 
        mZombieType != ZombieType::ZOMBIE_GARGANTUAR && 
        mZombieType != ZombieType::ZOMBIE_REDEYE_GARGANTUAR && 
        mZombieType != ZombieType::ZOMBIE_BOSS && 
        mZombieHeight != ZombieHeight::HEIGHT_ZOMBIQUARIUM && 
        !IsFlying() && 
        !IsBobsledTeamWithSled())
        return true;
    return false;
}
































//0x52A470
void Zombie::UpdateDamageStates(unsigned int theDamageFlags)
{
    if (!CanLoseBodyParts())
        return;



    if (mHasArm && mBodyHealth < 2 * mBodyMaxHealth / 3 && mBodyHealth > 0)
    {
        DropArm(theDamageFlags);
    }

    if (mHasHead && mBodyHealth < mBodyMaxHealth / 3)
    {
        DropHead(theDamageFlags);

        DropLoot();
        StopZombieSound();

        if (mBoard->HasLevelAwardDropped())
        {

            PlayDeathAnim(theDamageFlags);
        }

        if (mZombiePhase == ZombiePhase::PHASE_SNORKEL_WALKING_IN_POOL)
        {

            DieNoLoot();
        }
    }
}

































































//0x52A580
float Zombie::ZombieTargetLeadX(float theTime)
{
    float aSpeed = mVelX;

    if (mChilledCounter > 0)
    {
        aSpeed *= CHILLED_SPEED_FACTOR;
    }

    if (IsWalkingBackwards())
    {
        aSpeed = -aSpeed;
    }

    if (ZombieNotWalking())
    {
        aSpeed = 0.0f;
    }



    Rect aZombieRect = GetZombieRect();
    float aCurrentPosX = aZombieRect.mX + aZombieRect.mWidth / 2;
    float aDisplacementX = aSpeed * theTime;
    return aCurrentPosX - aDisplacementX;
}

bool Zombie::ZombieNotWalking()  //0x52A610
{
    if (mIsEating || IsImmobilizied())
    {
        return true;
    }

    if (mZombiePhase == ZombiePhase::PHASE_JACK_IN_THE_BOX_POPPING ||
        mZombiePhase == ZombiePhase::PHASE_NEWSPAPER_MADDENING ||
        mZombiePhase == ZombiePhase::PHASE_GARGANTUAR_THROWING || 
        mZombiePhase == ZombiePhase::PHASE_GARGANTUAR_SMASHING ||
        mZombiePhase == ZombiePhase::PHASE_CATAPULT_LAUNCHING || 
        mZombiePhase == ZombiePhase::PHASE_CATAPULT_RELOADING ||
        mZombiePhase == ZombiePhase::PHASE_DIGGER_RISING || 
        mZombiePhase == ZombiePhase::PHASE_DIGGER_TUNNELING_PAUSE_WITHOUT_AXE ||
        mZombiePhase == ZombiePhase::PHASE_DIGGER_RISE_WITHOUT_AXE || 
        mZombiePhase == ZombiePhase::PHASE_DIGGER_STUNNED ||
        mZombiePhase == ZombiePhase::PHASE_DANCER_SNAPPING_FINGERS || 
        mZombiePhase == ZombiePhase::PHASE_DANCER_SNAPPING_FINGERS_WITH_LIGHT ||
        mZombiePhase == ZombiePhase::PHASE_DANCER_SNAPPING_FINGERS_HOLD || 
        mZombiePhase == ZombiePhase::PHASE_DANCER_RISING ||
        mZombiePhase == ZombiePhase::PHASE_IMP_GETTING_THROWN || 
        mZombiePhase == ZombiePhase::PHASE_IMP_LANDING ||
        mZombiePhase == ZombiePhase::PHASE_LADDER_PLACING || 
        mZombieHeight == ZombieHeight::HEIGHT_IN_TO_CHIMNEY ||
        mZombieHeight == ZombieHeight::HEIGHT_GETTING_BUNGEE_DROPPED || 
        mZombieHeight == ZombieHeight::HEIGHT_ZOMBIQUARIUM ||
        mZombieType == ZombieType::ZOMBIE_BUNGEE ||
        mZombieType == ZombieType::ZOMBIE_BOSS)
    {
        return true;
    }

    if (mZombiePhase == ZombiePhase::PHASE_DANCER_RAISE_LEFT_1 ||
        mZombiePhase == ZombiePhase::PHASE_DANCER_WALK_TO_RAISE ||
        mZombiePhase == ZombiePhase::PHASE_DANCER_RAISE_RIGHT_1 ||
        mZombiePhase == ZombiePhase::PHASE_DANCER_RAISE_LEFT_2 ||
        mZombiePhase == ZombiePhase::PHASE_DANCER_RAISE_RIGHT_2)
    {
        return true;
    }











    if (mZombieType == ZombieType::ZOMBIE_DANCER || mZombieType == ZombieType::ZOMBIE_BACKUP_DANCER)
    {
        Zombie* aLeader = NULL;

        if (mZombieType == ZombieType::ZOMBIE_DANCER)
        {
            aLeader = this;
        }
        else
        {
            aLeader = mBoard->ZombieTryToGet(mRelatedZombieID);
        }

        if (aLeader == NULL)
        {
            return false;
        }


        if (aLeader->IsImmobilizied() || aLeader->mIsEating)
        {
            return true;
        }

        for (int i = 0; i < NUM_BACKUP_DANCERS; i++)
        {
            Zombie* aDancer = mBoard->ZombieTryToGet(aLeader->mFollowerZombieID[i]);
            if (aDancer == NULL)
            {
                continue;
            }


            if (aDancer->IsImmobilizied() || aDancer->mIsEating)
            {
                return true;
            }
        }
    }

    return false;
}

void Zombie::UpdateZamboni()  //0x52A7B0
{
    if (mPosX > 400.0f && !mFlatTires)
    {

        mVelX = TodAnimateCurveFloat(700, 300, mPosX, 0.25f, 0.05f, TodCurves::CURVE_LINEAR);
    }
    else if (mFlatTires && mVelX > 0.0005f)
    {
        mVelX -= 0.0005f;
    }

    int anIceX = mPosX + 118;

    if (mBoard->StageHasRoof())
    {

        anIceX = max(anIceX, 500);
    }
    else
    {

        anIceX = max(anIceX, 25);
    }

    if (anIceX < mBoard->mIceMinX[mRow])
    {
        mBoard->mIceMinX[mRow] = anIceX;
    }


    if (anIceX < 800)
    {
        mBoard->mIceTimer[mRow] = 3000;

        if (mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_BOBSLED_BONANZA)
        {
            mBoard->mIceTimer[mRow] = INT_MAX;
        }
    }
}

void Zombie::UpdateYeti()  //0x52A8E0
{
    if (mMindControlled || !mHasHead || IsDeadOrDying())
        return;



    if (mZombiePhase == ZombiePhase::PHASE_ZOMBIE_NORMAL)
    {
        if (mPhaseCounter == 0)
        {
            mZombiePhase = ZombiePhase::PHASE_YETI_RUNNING;
            mHasObject = false;
            PickRandomSpeed();
        }
    }
}

void Zombie::UpdateLadder()  //0x52A930
{
    if (mMindControlled || !mHasHead || IsDeadOrDying())
        return;



    if (mZombiePhase == ZombiePhase::PHASE_LADDER_CARRYING && mZombieHeight == ZombieHeight::HEIGHT_ZOMBIE_NORMAL)
    {
        Plant* aPlant = FindPlantTarget(ZombieAttackType::ATTACKTYPE_LADDER);
        if (aPlant)
        {
            StopEating();
            mZombiePhase = ZombiePhase::PHASE_LADDER_PLACING;
            PlayZombieReanim("anim_placeladder", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 10, 24.0f);
        }
    }
    else if (mZombiePhase == ZombiePhase::PHASE_LADDER_PLACING)
    {
        Reanimation* aBodyReanim = mApp->ReanimationTryToGet(mBodyReanimID);
        if (aBodyReanim->mLoopCount > 0)
        {
            Plant* aPlant = FindPlantTarget(ZombieAttackType::ATTACKTYPE_LADDER);
            if (aPlant)
            {
                mBoard->AddALadder(aPlant->mPlantCol, aPlant->mRow);
                mApp->PlaySample(SOUND_LADDER_ZOMBIE);
                mZombieHeight = ZombieHeight::HEIGHT_UP_LADDER;
                mUseLadderCol = aPlant->mPlantCol;
                DetachShield();
            }
            else
            {
                mZombiePhase = ZombiePhase::PHASE_LADDER_CARRYING;
                StartWalkAnim(0);
            }
        }
    }
}

void Zombie::UpdateZombieWalking()  //0x52AA40
{
    if (ZombieNotWalking())
        return;

    Reanimation* aBodyReanim = mApp->ReanimationTryToGet(mBodyReanimID);
    if (aBodyReanim)
    {
        float aSpeed;
        if (IsBouncingPogo() || mZombiePhase == ZombiePhase::PHASE_BALLOON_FLYING || mZombiePhase == ZombiePhase::PHASE_DOLPHIN_RIDING || 
            mZombiePhase == ZombiePhase::PHASE_SNORKEL_WALKING_IN_POOL || mZombieType == ZombieType::ZOMBIE_CATAPULT)
        {
            aSpeed = mVelX;
            if (IsMovingAtChilledSpeed())
            {
                aSpeed *= CHILLED_SPEED_FACTOR;
            }
        }
        else if (mZombieType == ZombieType::ZOMBIE_ZAMBONI || mZombiePhase == ZombiePhase::PHASE_DIGGER_TUNNELING || mZombiePhase == ZombiePhase::PHASE_DOLPHIN_IN_JUMP || 
            IsBobsledTeamWithSled() || mZombiePhase == ZombiePhase::PHASE_POLEVAULTER_IN_VAULT || mZombiePhase == ZombiePhase::PHASE_SNORKEL_INTO_POOL)
        {
            aSpeed = mVelX;
        }
        else if (aBodyReanim->TrackExists("_ground"))
        {
            aSpeed = aBodyReanim->GetTrackVelocity("_ground") * mScaleZombie;
        }
        else
        {
            aSpeed = mVelX;
            if (IsMovingAtChilledSpeed())
            {
                aSpeed *= CHILLED_SPEED_FACTOR;
            }
        }

        if (IsWalkingBackwards() || mZombiePhase == ZombiePhase::PHASE_DANCER_DANCING_IN)
        {
            mPosX += aSpeed;
        }
        else
        {
            mPosX -= aSpeed;
        }

        if (mZombieType == ZombieType::ZOMBIE_FOOTBALL && mFromWave != Zombie::ZOMBIE_WAVE_WINNER)
        {
            if (aBodyReanim->ShouldTriggerTimedEvent(0.03f))
            {
                mApp->AddTodParticle(mX + 81, mY + 106, mRenderOrder - 1, ParticleEffect::PARTICLE_DUST_FOOT);
            }
            if (aBodyReanim->ShouldTriggerTimedEvent(0.61f))
            {
                mApp->AddTodParticle(mX + 87, mY + 110, mRenderOrder - 1, ParticleEffect::PARTICLE_DUST_FOOT);
            }
        }
        if (mZombiePhase == ZombiePhase::PHASE_POLEVAULTER_PRE_VAULT)
        {
            if (aBodyReanim->ShouldTriggerTimedEvent(0.16f))
            {
                mApp->AddTodParticle(mX + 81, mY + 106, mRenderOrder - 1, ParticleEffect::PARTICLE_DUST_FOOT);
            }
            if (aBodyReanim->ShouldTriggerTimedEvent(0.67f))
            {
                mApp->AddTodParticle(mX + 87, mY + 110, mRenderOrder - 1, ParticleEffect::PARTICLE_DUST_FOOT);
            }
        }
    }
    else
    {
        bool doWalk = false;
        if (mZombiePhase == ZombiePhase::PHASE_POLEVAULTER_IN_VAULT || 
            mZombiePhase == ZombiePhase::PHASE_DIGGER_TUNNELING || 
            mZombieType == ZombieType::ZOMBIE_DANCER || 
            mZombieType == ZombieType::ZOMBIE_BACKUP_DANCER || 
            mZombieType == ZombieType::ZOMBIE_BOBSLED || 
            mZombieType == ZombieType::ZOMBIE_POGO || 
            mZombieType == ZombieType::ZOMBIE_DOLPHIN_RIDER || 
            mZombieType == ZombieType::ZOMBIE_BALLOON)
        {
            doWalk = true;
        }
        else if (mZombieType == ZombieType::ZOMBIE_SNORKEL && mInPool)
        {
            doWalk = true;
        }
        else if (mFrame >= 0 && mFrame <= 2)
        {
            doWalk = true;
        }
        else if (mFrame >= 6 && mFrame <= 8)
        {
            doWalk = true;
        }

        if (doWalk)
        {
            float aSpeed = mVelX;
            if (IsMovingAtChilledSpeed())
            {
                aSpeed *= CHILLED_SPEED_FACTOR;
            }

            if (IsWalkingBackwards())
            {
                mPosX += aSpeed;
            }
            else
            {
                mPosX -= aSpeed;
            }
        }
    }
}

Plant* Zombie::IsStandingOnSpikeweed()
{
    if (mZombieType == ZombieType::ZOMBIE_ZAMBONI || mZombieType == ZombieType::ZOMBIE_CATAPULT)
        return NULL;

    Rect aZombieRect = GetZombieRect();

    for (Plant* aPlant = NULL; mBoard->IteratePlants(aPlant); )
    {
        if (aPlant->mRow == mRow && aPlant->IsSpiky() && !aPlant->NotOnGround() && (!mOnHighGround || aPlant->IsOnHighGround()))
        {
            Rect aPlantAttackRect = aPlant->GetPlantAttackRect(PlantWeapon::WEAPON_PRIMARY);
            if (GetRectOverlap(aPlantAttackRect, aZombieRect) > 0)
            {
                return aPlant;
            }
        }
    }

    return NULL;
}
















































void Zombie::CheckForZombieStep()
{
    if (mZombieType == ZombieType::ZOMBIE_ZAMBONI || mZombieType == ZombieType::ZOMBIE_CATAPULT)
    {
        if (mFlatTires)
        {
            return;
        }

        CheckSquish(ZombieAttackType::ATTACKTYPE_DRIVE_OVER);
    }
}

void Zombie::UpdateZombiePosition()  //0x52AD30
{
    if (mZombieType == ZombieType::ZOMBIE_BUNGEE ||
        mZombieType == ZombieType::ZOMBIE_BOSS ||
        mZombiePhase == ZombiePhase::PHASE_RISING_FROM_GRAVE ||
        mZombieHeight == ZombieHeight::HEIGHT_ZOMBIQUARIUM)
        return;



    UpdateZombieWalking();

    CheckForZombieStep();

    if (mBlowingAway)
    {
        mPosX += 10.0f;
        if (mX > 850)
        {
            DieWithLoot();
            return;
        }
    }

    if (mZombieHeight == ZombieHeight::HEIGHT_ZOMBIE_NORMAL)
    {
        float aDesiredY = GetPosYBasedOnRow(mRow);
        // [1051] 两处原为 min(差, 1.0f)。原版比较的方向相反（min 是巨集 (a) < (b) ? (a) : (b)）：52ADD4 fld qword ptr [1.0] / fcom st(1) / 52ADDE test ah,5 / jp 52ADF0
        //        （1.0 < 差 时取 1.0），min(差, 1.0f) 编出来是 test ah,41h / jne。写成 min(1.0f, 差)（52AE16 那一处相同）。
        if (mPosY < aDesiredY)  //        结果相同：走进这一支时差不会是 NaN（52ADCC test ah,41h / jne 已经排除），差等于 1.0 时两种写法的值也一样。
        {
            mPosY += min(1.0f, aDesiredY - mPosY);
        }

        else if (mPosY > aDesiredY)
        {
            mPosY -= min(1.0f, mPosY - aDesiredY);
        }
    }

}

//0x52AE40
bool Zombie::IsOnBoard()
{
    if (mFromWave == Zombie::ZOMBIE_WAVE_CUTSCENE || mFromWave == Zombie::ZOMBIE_WAVE_UI)
    {
        return false;
    }

    TOD_ASSERT(mBoard);
    return true;
}
void Zombie::UpdateBurn()
{
    mPhaseCounter--;
    if (mPhaseCounter == 0)
    {
        DieWithLoot();
    }
}
void Zombie::Update()  //0x52AE60
{
    TOD_ASSERT(!mDead);

    mZombieAge++;
    // [1051] 原为 bool doUpdate = false 加三支 if／else if 各设 true，再 if (doUpdate)；逻辑相同（判断的次序与短路都一样）。
    //        1051 52AF56 把下面 UpdatePlaying 之前那个 IsOnBoard 内联了（独立的 IsOnBoard 52AE40 有 20 个呼叫点，都不在本函数）。
    //        用旗标时，连结之后这一处留着呼叫（推测：旗标让后面整段的热度只算一半）。
    // 测试版的行号说明主体不在 if 的大括号里：
    //        最后一句 UpdateReanim 在 zombie.cpp 第 4929 行，函数的右大括号就在 4930（中间没有别的右大括号）；两个条件在 4845、4849，主体第一句在 4855。
    //        所以写成“不必返回的那两支是空的、最后一支 return”。
    //        旗标加 if (!doUpdate) return; 的写法也留着呼叫（推测：提早 return 之后的热度只有一半）。
    if (mApp->mGameScene == GameScenes::SCENE_LEVEL_INTRO && mZombieType == ZombieType::ZOMBIE_BOSS)
    {
        // 僵王在关卡开场时照常更新（空的分支）
    }
    else if (IsOnBoard() && mBoard->mCutScene->ShouldRunUpsellBoard())
    {
    }
    else if (mApp->mGameScene != GameScenes::SCENE_PLAYING && IsOnBoard() && mFromWave != Zombie::ZOMBIE_WAVE_WINNER)
    {
        return;
    }

    if (mZombiePhase == ZombiePhase::PHASE_ZOMBIE_BURNED)
    {
        UpdateBurn();
    }
    else if (mZombiePhase == ZombiePhase::PHASE_ZOMBIE_MOWERED)
    {
        UpdateMowered();
    }
    else if (mZombiePhase == ZombiePhase::PHASE_ZOMBIE_DYING)
    {
        UpdateDeath();
        UpdateZombieWalking();
    }
    else
    {
        if (mPhaseCounter > 0 && !IsImmobilizied())
        {
            mPhaseCounter--;
        }

        if (mApp->mGameScene == GameScenes::SCENE_ZOMBIES_WON)
        {
            if (mBoard->mCutScene->ShowZombieWalking())
            {
                UpdateZombieChimney();
                UpdateZombieWalking();

            }
        }
        else if (IsOnBoard())
        {
            UpdatePlaying();
        }

        if (mZombieType == ZombieType::ZOMBIE_BUNGEE)
        {
            UpdateZombieBungee();
        }
        if (mZombieType == ZombieType::ZOMBIE_POGO)
        {
            UpdateZombiePogo();
        }

        Animate();
    }

    mJustGotShotCounter--;
    if (mShieldJustGotShotCounter > 0)
    {
        mShieldJustGotShotCounter--;
    }
    if (mShieldRecoilCounter > 0)
    {
        mShieldRecoilCounter--;
    }
    if (mZombieFade > 0)
    {
        mZombieFade--;
        if (mZombieFade == 0)
        {
            DieNoLoot();
        }
    }

    mX = (int)mPosX;
    mY = (int)mPosY;

    AttachmentUpdateAndMove(mAttachmentID, mPosX, mPosY);
    UpdateReanim();
}
void Zombie::UpdateClimbingLadder()  //0x52B010
{
    float aDistOffGround = mAltitude;
    if (mOnHighGround)
    {
        aDistOffGround -= HIGH_GROUND_HEIGHT;
    }

    int aLadderOriginX = mBoard->PixelToGridXKeepOnBoard(mX + 5 + aDistOffGround * 0.5f, mY);

    GridItem* aLadder = mBoard->GetLadderAt(aLadderOriginX, mRow);
    if (aLadder == NULL)
    {
        mZombieHeight = ZombieHeight::HEIGHT_FALLING;

        return;
    }

    mAltitude += 0.8f;


    if (mVelX < 0.5f)
    {

        mPosX -= 0.5f;
    }


    float aTargetHeight = 90.0f;
    if (mOnHighGround)
    {
        aTargetHeight += HIGH_GROUND_HEIGHT;
    }

    if (mAltitude >= aTargetHeight)
    {
        mZombieHeight = ZombieHeight::HEIGHT_FALLING;
    }
}
void Zombie::UpdateActions()  //0x52B110
{
    if (mZombieHeight == ZombieHeight::HEIGHT_UP_LADDER)
    {
        UpdateClimbingLadder();
    }

    if (mZombieHeight == ZombieHeight::HEIGHT_ZOMBIQUARIUM)
    {
        UpdateZombiquarium();
    }

    if (mZombieHeight == ZombieHeight::HEIGHT_OUT_OF_POOL || mZombieHeight == ZombieHeight::HEIGHT_IN_TO_POOL || mInPool)
    {
        UpdateZombiePool();
    }

    if (mZombieHeight == ZombieHeight::HEIGHT_UP_TO_HIGH_GROUND || mZombieHeight == ZombieHeight::HEIGHT_DOWN_OFF_HIGH_GROUND)
    {
        UpdateZombieHighGround();
    }

    if (mZombieHeight == ZombieHeight::HEIGHT_FALLING)
    {
        UpdateZombieFalling();
    }

    if (mZombieHeight == ZombieHeight::HEIGHT_IN_TO_CHIMNEY)
    {
        UpdateZombieChimney();
    }

    if (mZombieType == ZombieType::ZOMBIE_POLEVAULTER)
    {
        UpdateZombiePolevaulter();
    }

    if (mZombieType == ZombieType::ZOMBIE_CATAPULT)
    {
        UpdateZombieCatapult();
    }

    if (mZombieType == ZombieType::ZOMBIE_DOLPHIN_RIDER)
    {
        UpdateZombieDolphinRider();
    }

    if (mZombieType == ZombieType::ZOMBIE_SNORKEL)
    {
        UpdateZombieSnorkel();
    }

    if (mZombieType == ZombieType::ZOMBIE_BALLOON)
    {
        UpdateZombieFlyer();
    }

    if (mZombieType == ZombieType::ZOMBIE_NEWSPAPER)
    {
        UpdateZombieNewspaper();
    }

    if (mZombieType == ZombieType::ZOMBIE_DIGGER)
    {
        UpdateZombieDigger();
    }

    if (mZombieType == ZombieType::ZOMBIE_JACK_IN_THE_BOX)
    {
        UpdateZombieJackInTheBox();
    }


    if (mZombieType == ZombieType::ZOMBIE_GARGANTUAR || mZombieType == ZombieType::ZOMBIE_REDEYE_GARGANTUAR)
    {
        UpdateZombieGargantuar();
    }











    if (mZombieType == ZombieType::ZOMBIE_BOBSLED)
    {
        UpdateZombieBobsled();
    }

    if (mZombieType == ZombieType::ZOMBIE_ZAMBONI)
    {
        UpdateZamboni();
    }

    if (mZombieType == ZombieType::ZOMBIE_LADDER)
    {
        UpdateLadder();
    }

    if (mZombieType == ZombieType::ZOMBIE_YETI)
    {
        UpdateYeti();
    }

    if (mZombieType == ZombieType::ZOMBIE_DANCER)
    {
        UpdateZombieDancer();
    }

    if (mZombieType == ZombieType::ZOMBIE_BACKUP_DANCER)
    {
        UpdateZombieBackupDancer();
    }

    if (mZombieType == ZombieType::ZOMBIE_IMP)
    {
        UpdateZombieImp();
    }

    if (mZombieType == ZombieType::ZOMBIE_PEA_HEAD)
    {
        UpdateZombiePeaHead();
    }

    if (mZombieType == ZombieType::ZOMBIE_JALAPENO_HEAD)
    {
        UpdateZombieJalapenoHead();
    }

    if (mZombieType == ZombieType::ZOMBIE_GATLING_HEAD)
    {
        UpdateZombieGatlingHead();
    }

    if (mZombieType == ZombieType::ZOMBIE_SQUASH_HEAD)
    {
        UpdateZombieSquashHead();
    }
}
void Zombie::CheckForBoardEdge()  //0x52B280
{
    if (IsWalkingBackwards() && mPosX > 850.0f)
    {
        DieNoLoot();
        return;
    }




    int aEdgeX = BOARD_EDGE;
    if (mZombieType == ZombieType::ZOMBIE_GARGANTUAR || mZombieType == ZombieType::ZOMBIE_REDEYE_GARGANTUAR || mZombieType == ZombieType::ZOMBIE_POLEVAULTER)
    {
        aEdgeX = -150;
    }


    else if (mZombieType == ZombieType::ZOMBIE_CATAPULT || mZombieType == ZombieType::ZOMBIE_FOOTBALL || mZombieType == ZombieType::ZOMBIE_ZAMBONI)
    {
        aEdgeX = -175;
    }
    else if (mZombieType == ZombieType::ZOMBIE_BACKUP_DANCER || mZombieType == ZombieType::ZOMBIE_DANCER || mZombieType == ZombieType::ZOMBIE_SNORKEL)
    {
        aEdgeX = -130;
    }

    if (mX <= aEdgeX && mHasHead)
    {
        if (mApp->IsIZombieLevel())
        {
            DieNoLoot();
        }
        else
        {
            mBoard->ZombiesWon(this);
        }
    }
    if (mX <= aEdgeX + 70 && !mHasHead)
    {
        TakeDamage(1800, 9U);
    }
}



void Zombie::UpdatePlaying()  //0x52B340
{
    TOD_ASSERT(mBodyHealth > 0 || mZombiePhase == PHASE_BOBSLED_CRASHING);  // 断言原文照测试版 52F170

    mGroanCounter--;
    int aZombiesCount = mBoard->mZombies.mSize;
    if (mGroanCounter == 0 && Rand(aZombiesCount) == 0 && mHasHead && mZombieType != ZombieType::ZOMBIE_BOSS && !mBoard->HasLevelAwardDropped())
    {
        float aPitch = 0.0f;
        if (mApp->IsLittleTroubleLevel())
        {
            aPitch = RandRangeFloat(40.0f, 50.0f);
        }

        if (mZombieType == ZombieType::ZOMBIE_GARGANTUAR)
        {
            mApp->PlayFoley(FoleyType::FOLEY_LOWGROAN);
        }
        else if (mVariant)
        {
            mApp->PlayFoleyPitch(FoleyType::FOLEY_BRAINS, aPitch);
        }
        else if (mApp->mSukhbirMode)
        {
            mApp->PlayFoleyPitch(FoleyType::FOLEY_SUKHBIR, aPitch);
        }
        else
        {
            mApp->PlayFoleyPitch(FoleyType::FOLEY_GROAN, aPitch);
        }

        mGroanCounter = Rand(1000) + 500;
    }

    if (mIceTrapCounter > 0)
    {
        mIceTrapCounter--;
        if (mIceTrapCounter == 0)
        {
            RemoveIceTrap();
            AddAttachedParticle(75, 106, ParticleEffect::PARTICLE_ICE_TRAP_RELEASE);
        }
    }
    if (mChilledCounter > 0)
    {
        mChilledCounter--;
        if (mChilledCounter == 0)
        {
            UpdateAnimSpeed();
        }
    }
    if (mButteredCounter > 0)
    {
        mButteredCounter--;
        if (mButteredCounter == 0)
        {
            RemoveButter();
        }
    }

    if (mZombiePhase == ZombiePhase::PHASE_RISING_FROM_GRAVE)
    {
        UpdateZombieRiseFromGrave();
        return;
    }

    if (!IsImmobilizied())
    {
        UpdateActions();
        UpdateZombiePosition();
        CheckIfPreyCaught();
        CheckForPool();
        CheckForHighGround();
        CheckForBoardEdge();
    }

    if (mZombieType == ZombieType::ZOMBIE_BOSS)
    {
        UpdateBoss();
    }

    if (!IsDeadOrDying() && mFromWave != Zombie::ZOMBIE_WAVE_WINNER)
    {
        bool isDying = !mHasHead;
        if (mZombieType == ZombieType::ZOMBIE_ZAMBONI || mZombieType == ZombieType::ZOMBIE_CATAPULT)
        {
            if (mBodyHealth < 200)
            {
                isDying = true;
            }
        }

        if (isDying)
        {
            int aDamage = 1;
            if (mZombieType == ZombieType::ZOMBIE_YETI)
            {
                aDamage = 10;
            }
            if (mBodyMaxHealth >= 500)
            {
                aDamage = 3;
            }

            if (Rand(5) == 0)
            {
                TakeDamage(aDamage, 9U);
            }
        }
    }
}
































//0x52B560
bool Zombie::HasYuckyFaceImage()
{
    if (mBoard->mFutureMode)


        return false;

    if (
        mZombieType == ZombieType::ZOMBIE_NORMAL || 
        mZombieType == ZombieType::ZOMBIE_TRAFFIC_CONE || 
        mZombieType == ZombieType::ZOMBIE_PAIL || 
        mZombieType == ZombieType::ZOMBIE_FLAG || 
        mZombieType == ZombieType::ZOMBIE_DOOR || 
        mZombieType == ZombieType::ZOMBIE_DUCKY_TUBE || 
        mZombieType == ZombieType::ZOMBIE_DANCER || 
        mZombieType == ZombieType::ZOMBIE_BACKUP_DANCER || 
        mZombieType == ZombieType::ZOMBIE_NEWSPAPER || 
        mZombieType == ZombieType::ZOMBIE_POLEVAULTER)

        return true;



    return false;

}

void Zombie::ShowYuckyFace(bool theShow)  //0x52B5B0
{
    Reanimation* aBodyReanim = mApp->ReanimationTryToGet(mBodyReanimID);  // [1051] 原为 ReanimationGet

    if (aBodyReanim == NULL)
        return;



    if (HasYuckyFaceImage())
    {
        if (theShow)
        {
            aBodyReanim->SetImageOverride("anim_head1", IMAGE_REANIM_ZOMBIE_HEAD_GROSSOUT);
            aBodyReanim->AssignRenderGroupToTrack("anim_head2", RENDER_GROUP_HIDDEN);
            aBodyReanim->AssignRenderGroupToTrack("anim_head_jaw", RENDER_GROUP_HIDDEN);
            aBodyReanim->AssignRenderGroupToTrack("anim_tongue", RENDER_GROUP_HIDDEN);
        }
        else if (mHasHead)
        {
            aBodyReanim->SetImageOverride("anim_head1", NULL);
            aBodyReanim->AssignRenderGroupToTrack("anim_head2", RENDER_GROUP_NORMAL);
            aBodyReanim->AssignRenderGroupToTrack("anim_head_jaw", RENDER_GROUP_NORMAL);

            if (mVariant)
            {
                aBodyReanim->AssignRenderGroupToTrack("anim_tongue", RENDER_GROUP_NORMAL);
            }
        }
    }
}





//0x52B6A0
void Zombie::UpdateYuckyFace()
{
    mYuckyFaceCounter++;

    if (mYuckyFaceCounter > 20 && mYuckyFaceCounter < 170 && !HasYuckyFaceImage())
    {

        StopEating();
        mYuckyFaceCounter = 170;
        if (mBoard->CountZombiesOnScreen() <= 5 && mHasHead)
        {

            mApp->PlayFoley(FoleyType::FOLEY_YUCK);
        }
        else if (mBoard->CountZombiesOnScreen() <= 10 && mHasHead && Rand(2) == 0)
        {
            mApp->PlayFoley(FoleyType::FOLEY_YUCK);
        }
    }

    if (mYuckyFaceCounter > 270)
    {
        ShowYuckyFace(false);
        mYuckyFace = false;
        mYuckyFaceCounter = 0;
        return;
    }

    if (mYuckyFaceCounter == 70)
    {
        StopEating();
        ShowYuckyFace(true);
        if (mBoard->CountZombiesOnScreen() <= 5 && mHasHead)
        {

            mApp->PlayFoley(FoleyType::FOLEY_YUCK);
        }
        else if (mBoard->CountZombiesOnScreen() <= 10 && mHasHead && Rand(2) == 0)
        {
            mApp->PlayFoley(FoleyType::FOLEY_YUCK);
        }
    }

    if (mYuckyFaceCounter == 170)
    {
        StartWalkAnim(20);


        bool aCanGoUp = true;
        bool aCanGoDown = true;
        bool aIsPool = mBoard->mPlantRow[mRow] == PlantRowType::PLANTROW_POOL;

        if (!mBoard->RowCanHaveZombies(mRow - 1))
        {
            aCanGoUp = false;
        }
        else if (mBoard->mPlantRow[mRow - 1] == PlantRowType::PLANTROW_POOL && !aIsPool)
        {

            aCanGoUp = false;
        }
        else if (mBoard->mPlantRow[mRow - 1] != PlantRowType::PLANTROW_POOL && aIsPool)
        {

            aCanGoUp = false;
        }

        if (!mBoard->RowCanHaveZombies(mRow + 1))
        {
            aCanGoDown = false;
        }
        else if (mBoard->mPlantRow[mRow + 1] == PlantRowType::PLANTROW_POOL && !aIsPool)
        {

            aCanGoDown = false;
        }
        else if (mBoard->mPlantRow[mRow + 1] != PlantRowType::PLANTROW_POOL && aIsPool)
        {

            aCanGoDown = false;
        }

        if (aCanGoUp && !aCanGoDown)  // [1051] 原为先判断 aCanGoDown && !aCanGoUp（mRow + 1）、再判断 !aCanGoDown && aCanGoUp（mRow - 1）。原版 52B8B9 先比 aCanGoUp（[esp+17h]）、直落是 mRow - 1 那一支（52B8C7），推测两支的次序与条件的写法相反。条件互斥，结果相同
        {
            SetRow(mRow - 1);
        }
        else if (aCanGoDown && !aCanGoUp)
        {
            SetRow(mRow + 1);
        }
        else if (aCanGoDown && aCanGoUp)
        {
            if (Rand(2) == 0)  // [1051] 原为 SetRow(Rand(2) == 0 ? mRow + 1 : mRow - 1)。原版 52B90E～52B916 两支各自 add dword ptr [edi+1Ch],1／-1，再共用 mRenderOrder 的计算
            {
                SetRow(mRow + 1);
            }
            else
            {
                SetRow(mRow - 1);
            }
        }
        else
        {

            TOD_ASSERT();
        }
    }
}

void Zombie::AnimateChewSound()  //0x52B940
{
    if (mZombiePhase == ZombiePhase::PHASE_SNORKEL_UP_TO_EAT)
        return;



    Plant* aPlant = FindPlantTarget(ZombieAttackType::ATTACKTYPE_CHEW);

    if (aPlant)
    {
        if (aPlant->mSeedType == SeedType::SEED_HYPNOSHROOM && !aPlant->mIsAsleep)
        {
            mApp->PlayFoley(FoleyType::FOLEY_FLOOP);
            aPlant->Die();
            StartMindControlled();
            mApp->AddTodParticle(mPosX + 60.0f, mPosY + 40.0f, mRenderOrder + 1, ParticleEffect::PARTICLE_MIND_CONTROL);

            TrySpawnLevelAward();

            mVelX = 0.17f;
            mAnimTicksPerFrame = 18;
            UpdateAnimSpeed();
        }

        else if (aPlant->mSeedType == SeedType::SEED_GARLIC)
        {
            if (!mYuckyFace)
            {
                mYuckyFace = true;
                mYuckyFaceCounter = 0;
                UpdateAnimSpeed();
                mApp->PlayFoley(FoleyType::FOLEY_CHOMP);
            }
        }
        else
        {

            if (aPlant->mSeedType == SeedType::SEED_WALLNUT || aPlant->mSeedType == SeedType::SEED_TALLNUT || aPlant->mSeedType == SeedType::SEED_PUMPKINSHELL)
            {
                mApp->PlayFoley(FoleyType::FOLEY_CHOMP_SOFT);
            }
            else
            {
                mApp->PlayFoley(FoleyType::FOLEY_CHOMP);
            }
        }
    }
    else
    {
        if (mMindControlled)
        {
            mApp->PlayFoley(FoleyType::FOLEY_CHOMP_SOFT);
        }

        else
        {
            mApp->PlayFoley(FoleyType::FOLEY_CHOMP);
        }
    }
}

void Zombie::AnimateChewEffect()  //0x52BB40
{
    if (mZombiePhase == ZombiePhase::PHASE_SNORKEL_UP_TO_EAT)
        return;



    if (mApp->IsIZombieLevel())
    {
        GridItem* aBrain = mBoard->mChallenge->IZombieGetBrainTarget(this);
        if (aBrain)
        {
            aBrain->mTransparentCounter = max(aBrain->mTransparentCounter, 25);
            return;
        }
    }

    Plant* aPlant = FindPlantTarget(ZombieAttackType::ATTACKTYPE_CHEW);
    if (aPlant == NULL)
    {
        return;
    }


    if (aPlant->mSeedType == SeedType::SEED_WALLNUT || aPlant->mSeedType == SeedType::SEED_TALLNUT)
    {
        int aRenderOrder = Board::MakeRenderOrder(RenderLayer::RENDER_LAYER_PROJECTILE, mRow, 0);
        ZombieDrawPosition aDrawPos;
        GetDrawPos(aDrawPos);
        float aPosX = mPosX + 37.0f;
        float aPosY = mPosY + 40.0f + aDrawPos.mBodyY;


        if (mZombieType == ZombieType::ZOMBIE_SNORKEL || mZombieType == ZombieType::ZOMBIE_DOLPHIN_RIDER)
        {
            aPosX -= 7.0f;
            aPosY += 70.0f;
        }
        else if (IsWalkingBackwards())
        {
            aPosX += 47.0f;
        }
        else if (mZombieType == ZombieType::ZOMBIE_BALLOON)
        {
            aPosY += 47.0f;
        }
        else if (mZombieType == ZombieType::ZOMBIE_IMP)
        {
            aPosX += 24.0f;
            aPosY += 40.0f;
        }

        mApp->AddTodParticle(aPosX, aPosY, aRenderOrder, ParticleEffect::PARTICLE_WALLNUT_EAT_SMALL);
    }

    aPlant->mEatenFlashCountdown = max(aPlant->mEatenFlashCountdown, 25);
}




































//0x52BCA0
void Zombie::Animate()
{
    mPrevFrame = mFrame;










    if (mZombiePhase == ZombiePhase::PHASE_JACK_IN_THE_BOX_POPPING ||
        mZombiePhase == ZombiePhase::PHASE_NEWSPAPER_MADDENING ||
        mZombiePhase == ZombiePhase::PHASE_DIGGER_RISING ||
        mZombiePhase == ZombiePhase::PHASE_DIGGER_TUNNELING_PAUSE_WITHOUT_AXE ||
        mZombiePhase == ZombiePhase::PHASE_DIGGER_RISE_WITHOUT_AXE ||
        mZombiePhase == ZombiePhase::PHASE_DIGGER_STUNNED)
    {
        return;
    }

    if (IsImmobilizied())
    {
        return;
    }








    mAnimCounter++;

    if (mYuckyFace)
    {
        UpdateYuckyFace();
    }

    if (mIsEating && mHasHead)
    {
        int aFrameLength = 6;

        if (mChilledCounter > 0)
        {
            aFrameLength = 12;
        }

        if (mAnimCounter >= mAnimFrames * aFrameLength)
        {
            mAnimCounter = aFrameLength;
        }

        mFrame = mAnimCounter / aFrameLength;

        Reanimation* aBodyReanim = mApp->ReanimationTryToGet(mBodyReanimID);  // [1051] 原为 ReanimationGet

        if (aBodyReanim)
        {
            float aLeftHandTime = 0.14f;
            float aRightHandTime = 0.68f;

            if (mZombieType == ZombieType::ZOMBIE_POLEVAULTER)
            {
                aLeftHandTime = 0.38f;
                aRightHandTime = 0.8f;
            }
            else if (mZombieType == ZombieType::ZOMBIE_NEWSPAPER ||
                mZombieType == ZombieType::ZOMBIE_LADDER)
            {
                aLeftHandTime = 0.42f;
                aRightHandTime = 0.42f;
            }
            else if (mZombieType == ZombieType::ZOMBIE_JACK_IN_THE_BOX)
            {
                aLeftHandTime = 0.53f;
                aRightHandTime = 0.53f;
            }
            else if (mZombieType == ZombieType::ZOMBIE_BOBSLED)
            {
                aLeftHandTime = 0.33f;
                aRightHandTime = 0.83f;
            }
            else if (mZombieType == ZombieType::ZOMBIE_IMP)
            {
                aLeftHandTime = 0.33f;
                aRightHandTime = 0.79f;
            }


            if (aBodyReanim->ShouldTriggerTimedEvent(aLeftHandTime) || aBodyReanim->ShouldTriggerTimedEvent(aRightHandTime))
            {
                AnimateChewSound();
                AnimateChewEffect();
            }
        }
        else
        {
            if (mAnimCounter == 4 * aFrameLength)
            {
                AnimateChewSound();
            }

            if (mAnimCounter == 7 * aFrameLength && !mMindControlled)
            {
                AnimateChewEffect();
            }
        }
        return;
    }


    if (mAnimCounter >= mAnimFrames * mAnimTicksPerFrame)
    {
        mAnimCounter = 0;
    }

    mFrame = mAnimCounter / mAnimTicksPerFrame;
}

































































































































//0x52BE80
void Zombie::DrawZombie(Graphics* g, ZombieDrawPosition& theDrawPos)
{
    // 此函数仅 0.1.1 测试版有效，0.9.9 测试版及正式版中正常不会调用

    // 上游的 default 只有 TOD_ASSERT()（见档尾）。原版 52BE97 cmp byte ptr [esp+0Ch],0 / 52BE9C jne（跳过呼叫）：default 那条路
    //        读了一个没有设过值的位元组（位置和第 2 个引数重叠）再决定画不画；九种僵尸直接到函数结尾。测试版 528EF0 的 default 是不返回的断言
    //        （第 5918 行），函数的 } 在第 5929 行，中间有十行＝switch 之后还有一段程式。写成“九种设成 true、default 不设值、switch 之后才判断”
    //        的旗标。【会改变行为】（照原版改）：其余种类画不画由一个不定值决定（和原版一样）；正式版里所有僵尸都有
    //        mBodyReanimID，这个函数不会被呼叫
    bool aDrawnWithParts;
    switch (mZombieType)
    {
    case ZombieType::ZOMBIE_NORMAL:
    case ZombieType::ZOMBIE_FLAG:
    case ZombieType::ZOMBIE_TRAFFIC_CONE:
    case ZombieType::ZOMBIE_PAIL:
    case ZombieType::ZOMBIE_NEWSPAPER:
    case ZombieType::ZOMBIE_DOOR:
    case ZombieType::ZOMBIE_FOOTBALL:
    case ZombieType::ZOMBIE_DOLPHIN_RIDER:
    case ZombieType::ZOMBIE_LADDER:
        aDrawnWithParts = true;  // 说明见档尾（Zombie::DrawZombie）
        break;
    //case ZombieType::ZOMBIE_DOG: DrawZombiePart(g, IMAGE_ZOMBIEDOG, mIsEating ? ZombieParts::PART_HEAD : ZombieParts::PARTS_BODY, mFrame, theDrawPos); break;
    default:  // 说明见档尾（Zombie::DrawZombie #3）
        TOD_ASSERT();  // 测试版 DrawZombie 528F1A 的 default 是空条件的断言（第 5918 行，之后 noreturn）；1051 在这里呼叫 DrawZombiePart  // 说明见档尾（Zombie::DrawZombie #2）
        break;
    }




    if (!aDrawnWithParts)
    {
        DrawZombiePart(g, NULL, mFrame, 0, theDrawPos);
    }
}

bool Zombie::IsWalkingBackwards()  //0x52BEE0
{
    if (mMindControlled)
    {
        return true;
    }

    if (mZombieHeight == ZombieHeight::HEIGHT_ZOMBIQUARIUM)
    {

        if (mVelZ < 1.5707964f || mVelZ > 4.712389f)
        {
            return true;
        }
    }

    if (mZombieType == ZombieType::ZOMBIE_DIGGER)
    {


        if (mZombiePhase == ZombiePhase::PHASE_DIGGER_RISING || mZombiePhase == ZombiePhase::PHASE_DIGGER_STUNNED || mZombiePhase == ZombiePhase::PHASE_DIGGER_WALKING)
        {
            return true;
        }


        else if (mZombiePhase == ZombiePhase::PHASE_ZOMBIE_DYING || mZombiePhase == ZombiePhase::PHASE_ZOMBIE_BURNED || mZombiePhase == ZombiePhase::PHASE_ZOMBIE_MOWERED)
        {
            if (mHasObject)  // [1051] 原为 return mHasObject;。原版是 cmp byte [ecx+0xbc],0; setne al（0x52BF41）
                return true;
            return false;
        }







        return false;
    }


    if (mZombieType == ZombieType::ZOMBIE_YETI && !mHasObject)
    {
        return true;
    }

    return false;
}
void Zombie::DrawZombiePart(Graphics* g, Image* theImage, int theFrame, int theRow, ZombieDrawPosition& theDrawPos)  //0x52BF60
{
    // 此函数仅 0.1.1 测试版有效，0.9.9 测试版及正式版中正常不会调用

    int aCelWidth = theImage->GetCelWidth();
    int aCelHeight = theImage->GetCelHeight();
    float anOffsetX = theDrawPos.mImageOffsetX;
    float anOffsetY = theDrawPos.mImageOffsetY + theDrawPos.mBodyY;
    if (mZombiePhase == ZombiePhase::PHASE_POLEVAULTER_IN_VAULT)
    {
        anOffsetX -= 120.0f;
        anOffsetY -= 120.0f;
    }
    if (mZombiePhase == ZombiePhase::PHASE_DIGGER_TUNNELING)
    {
        anOffsetY += 50.0f;
    }
    if (mZombieType == ZombieType::ZOMBIE_ZAMBONI)
    {
        anOffsetY -= 19.0f;
    }

    float aDrawHeight = aCelHeight;
    if (theDrawPos.mClipHeight > CLIP_HEIGHT_LIMIT)
    {
        aDrawHeight = ClampFloat(aCelHeight - theDrawPos.mClipHeight, 0.0f, aCelHeight);
    }

    int anAlpha = 255;
    if (mZombieFade >= 0)
    {
        anAlpha = ClampInt(255 * mZombieFade / 10, 0, 255);
        g->SetColorizeImages(true);
        g->SetColor(Color(255, 255, 255, anAlpha));
    }

    bool aMirror = false;
    if (mZombiePhase == ZombiePhase::PHASE_DANCER_DANCING_IN || mZombiePhase == ZombiePhase::PHASE_DANCER_DANCING_LEFT)
    {
        int aFrame = GetDancerFrame();
        if (!mIsEating && (aFrame == 12 || aFrame == 13 || aFrame == 14 || aFrame == 18 || aFrame == 19 || aFrame == 20))
        {
            aMirror = true;
            anOffsetX -= 30.0f;
        }
    }
    if (aMirror)
    {
        anOffsetX = -anOffsetX;
    }

    Rect aSrcRect(theFrame * aCelWidth, theRow * aCelHeight, aCelWidth, aDrawHeight);
    Rect aDestRect(anOffsetX, anOffsetY, aCelWidth, aDrawHeight);
    if (mZombiePhase == ZombiePhase::PHASE_ZOMBIE_BURNED)
    {
        if (mMindControlled)
        {
            aMirror = true;
        }

        g->SetColorizeImages(true);
        g->SetColor(Color::Black);
        g->DrawImageMirror(theImage, aDestRect, aSrcRect, aMirror);
    }
    else if (mMindControlled)
    {
        aMirror = true;
        g->SetColorizeImages(true);
        Color aMincontrolledColor = ZOMBIE_MINDCONTROLLED_COLOR;
        aMincontrolledColor.mAlpha = anAlpha;
        g->SetColor(aMincontrolledColor);
        g->DrawImageMirror(theImage, aDestRect, aSrcRect, aMirror);

        g->SetDrawMode(Graphics::DRAWMODE_ADDITIVE);
        g->DrawImageMirror(theImage, aDestRect, aSrcRect, aMirror);
        g->SetDrawMode(Graphics::DRAWMODE_NORMAL);
    }
    else if (mChilledCounter > 0 || mIceTrapCounter > 0)
    {
        g->SetColorizeImages(true);
        g->SetColor(Color(75, 75, 255, anAlpha));
        g->DrawImageMirror(theImage, aDestRect, aSrcRect, aMirror);

        g->SetDrawMode(Graphics::DRAWMODE_ADDITIVE);
        g->DrawImageMirror(theImage, aDestRect, aSrcRect, aMirror);
        g->SetDrawMode(Graphics::DRAWMODE_NORMAL);
    }
    else
    {
        g->DrawImageMirror(theImage, aDestRect, aSrcRect, aMirror);
    }

    if (mJustGotShotCounter > 0)
    {
        g->SetDrawMode(Graphics::DRAWMODE_ADDITIVE);
        g->SetColorizeImages(true);
        int aGrayness = mJustGotShotCounter * 10;
        g->SetColor(Color(aGrayness, aGrayness, aGrayness, 255));
        g->DrawImageMirror(theImage, aDestRect, aSrcRect, aMirror);
        g->SetDrawMode(Graphics::DRAWMODE_NORMAL);
    }

    g->SetColorizeImages(false);
}
void Zombie::DrawZombieHead(Graphics* g, ZombieDrawPosition& theDrawPos, int theFrame)
{
    // 此函数仅 0.1.1 测试版有效，0.9.9 测试版及正式版中正常不会调用

    /*
    if (mYuckyFace)
    {
        DrawZombiePart(g, IMAGE_ZOMBIE, mFrame, ZombieParts::PART_HEAD_YUCKY, theDrawPos);
        return;
    }

    if (mIsEating)
    {
        DrawZombiePart(g, IMAGE_ZOMBIE, mFrame, ZombieParts::PART_HEAD_EATING, theDrawPos);

        if (mHelmHealth == 0)
        {
            DrawZombiePart(g, IMAGE_ZOMBIE, 5, ZombieParts::PART_HAIR, theDrawPos);
        }
    }
    else
    {
        DrawZombiePart(g, IMAGE_ZOMBIE, mFrame, ZombieParts::PART_HEAD, theDrawPos);

        if (mVariant)
        {
            DrawZombiePart(g, IMAGE_ZOMBIE, theFrame, ZombieParts::PART_TONGUE, theDrawPos);
        }

        if (mHelmHealth == 0)
        {
            DrawZombiePart(g, IMAGE_ZOMBIE, theFrame, ZombieParts::PART_HAIR, theDrawPos);
        }
    }
    */
}
void Zombie::DrawZombieWithParts(Graphics* g, ZombieDrawPosition& theDrawPos)
{
    // 此函数仅 0.1.1 测试版有效，0.9.9 测试版及正式版中正常不会调用

    /*
    int aFrame = mIsEating ? 0 : mFrame;
    DrawZombiePart(g, IMAGE_ZOMBIE, aFrame, ZombieParts::PARTS_BODY, theDrawPos);

    if (mHasArm && mBodyReanimID == ReanimationID::REANIMATIONID_NULL)
    {
        if (mZombiePhase == ZombiePhase::PHASE_WALKING_DOG && mHasHead)
        {
            ZombieDrawPosition theDrawPosLeash = theDrawPos;
            theDrawPosLeash.mImageOffsetX -= 14.0f;
            theDrawPosLeash.mImageOffsetY += 10.0f;
            DrawZombiePart(g, IMAGE_ZOMBIE, aFrame, ZombieParts::PART_ARM_LEASH, theDrawPosLeash);
        }
        else
        {
            DrawZombiePart(g, IMAGE_ZOMBIE, aFrame, ZombieParts::PART_ARM, theDrawPos);
        }
    }

    if (mHasHead && mBodyReanimID == ReanimationID::REANIMATIONID_NULL)
    {
        DrawZombieHead(g, theDrawPos, aFrame);
    }
    */
}
void Zombie::UpdateReanim()  //0x52C310
{
    Reanimation* aBodyReanim = mApp->ReanimationTryToGet(mBodyReanimID);

    if (aBodyReanim == NULL || aBodyReanim->mDead)
        return;



    if (mZombieType == ZombieType::ZOMBIE_CATAPULT)
    {

        // [1051] 原为两处各读 mSummonCounter。原版 52C367 一进来就 cmp [edi+114h],0 / sete [esp+17h]，52C385、52C3BC 两处都测这个布尔
        bool aOutOfBalls = mSummonCounter == 0;
        if (GetBodyDamageIndex() == 2 || mZombiePhase == ZombiePhase::PHASE_ZOMBIE_DYING)
        {


            Reanimation* aReanim = mApp->ReanimationGet(mBodyReanimID);
            Image* aPoleImage = aReanim->GetCurrentTrackImage("Zombie_catapult_pole");
            if (aPoleImage == IMAGE_REANIM_ZOMBIE_CATAPULT_POLE_WITHBALL && !aOutOfBalls)
            {
                aReanim->SetImageOverride("Zombie_catapult_pole", IMAGE_REANIM_ZOMBIE_CATAPULT_POLE_DAMAGE_WITHBALL);
            }
            else
            {
                aReanim->SetImageOverride("Zombie_catapult_pole", IMAGE_REANIM_ZOMBIE_CATAPULT_POLE_DAMAGE);
            }
        }
        else if (aOutOfBalls)
        {
            aBodyReanim->SetImageOverride("Zombie_catapult_pole", IMAGE_REANIM_ZOMBIE_CATAPULT_POLE);
        }
    }

    ZombieDrawPosition aDrawPos;
    GetDrawPos(aDrawPos);
    // 原为 float anOffsetX = aDrawPos.mImageOffsetX + 15.0f;（值与舍入相同）；分成两句时编出来和测试版 523EE0 的指令相同
    float anOffsetX = aDrawPos.mImageOffsetX;


    anOffsetX += 15.0f;
    float anOffsetY = aDrawPos.mImageOffsetY + aDrawPos.mBodyY - 28.0f;  // [1051] 原版 52C42B fstp / 52C42F fld：减 28 之后先舍入成 float，再加 20
    anOffsetY += 20.0f;
    if (mZombieType == ZombieType::ZOMBIE_ZAMBONI || mZombieType == ZombieType::ZOMBIE_CATAPULT)
    {
        if (mZombiePhase != ZombiePhase::PHASE_ZOMBIE_BURNED)
        {


            if (mZombiePhase == ZombiePhase::PHASE_ZOMBIE_DYING)
            {
                float aShakeRange = TodAnimateCurveFloatTime(0.7f, 1.0f, aBodyReanim->mAnimTime, 0.0f, 1.0f, TodCurves::CURVE_EASE_OUT);
                anOffsetX += RandRangeFloat(-aShakeRange, aShakeRange);
                anOffsetY += RandRangeFloat(-aShakeRange, aShakeRange);
            }
            else if (mBodyHealth < 200)
            {
                anOffsetX += RandRangeFloat(-1.0f, 1.0f);
                anOffsetY += RandRangeFloat(-1.0f, 1.0f);
            }
        }
    }
    if (mZombieType == ZombieType::ZOMBIE_FOOTBALL && mScaleZombie < 1.0f)
    {
        anOffsetY += 20.0f - mScaleZombie * 20.0f;
    }


    bool anOpposite = false;
    if (IsWalkingBackwards())
    {
        anOpposite = true;
    }

    if (mZombieType == ZombieType::ZOMBIE_DANCER || mZombieType == ZombieType::ZOMBIE_BACKUP_DANCER)
    {
        anOpposite = false;


        if (mZombiePhase == ZombiePhase::PHASE_DANCER_DANCING_IN || mZombiePhase == ZombiePhase::PHASE_DANCER_RAISE_RIGHT_1 || 
            mZombiePhase == ZombiePhase::PHASE_DANCER_RAISE_RIGHT_2)
        {
            if (!mIsEating)
            {
                anOpposite = true;
            }
        }

        if (mMindControlled)
        {
            anOpposite = !anOpposite;
        }
    }



    if (anOpposite)
    {
        anOffsetX += 90.0f * mScaleZombie;
    }

    // 原为四句清零之后 aBodyReanim->OverrideScale(mScaleZombie, mScaleZombie); aBodyReanim->SetPosition(…, …);。测试版 523EE0 第 6212 行没有呼叫
    //        Reanimation::OverrideScale／SetPosition（46C660／46C640，在 Reanimator.obj），先存 m00（524117 fld [esi+11Ch] / fstp [ebp+24h]）再清零、
    //        再存 m11、m02、m12；1051 52C595～52C5E6 次序相同（呼叫 OverrideScale 时，这里编出来 LTCG 内联它、把参数先存进暂存格 [esp+24h]）
    aBodyReanim->mOverlayMatrix.m00 = mScaleZombie;
    aBodyReanim->mOverlayMatrix.m10 = 0.0f;
    aBodyReanim->mOverlayMatrix.m20 = 0.0f;
    aBodyReanim->mOverlayMatrix.m11 = 0.0f;
    aBodyReanim->mOverlayMatrix.m11 = mScaleZombie;
    aBodyReanim->mOverlayMatrix.m21 = 0.0f;
    aBodyReanim->mOverlayMatrix.m02 = anOffsetX + 30.0f - mScaleZombie * 30.0f;
    aBodyReanim->mOverlayMatrix.m12 = anOffsetY + 120.0f - mScaleZombie * 120.0f;
    aBodyReanim->mOverlayMatrix.m22 = 1.0f;  // [1051] 原版在这里多写一次 m22 = 1.0（0x52C5E6）
    if (anOpposite)
    {
        aBodyReanim->mOverlayMatrix.m00 = -mScaleZombie;
    }

    Reanimation* aMoweredReanim = mApp->ReanimationTryToGet(mMoweredReanimID);
    if (aMoweredReanim)
    {
        aMoweredReanim->Update();

        SexyTransform2D aOverlayMatrix;
        aMoweredReanim->GetAttachmentOverlayMatrix(0, aOverlayMatrix);

        aOverlayMatrix.m00 *= aBodyReanim->mOverlayMatrix.m00;
        aOverlayMatrix.m10 *= aBodyReanim->mOverlayMatrix.m00;
        aOverlayMatrix.m01 *= aBodyReanim->mOverlayMatrix.m11;
        aOverlayMatrix.m11 *= aBodyReanim->mOverlayMatrix.m11;
        aOverlayMatrix.m02 *= aBodyReanim->mOverlayMatrix.m00;
        aOverlayMatrix.m12 *= aBodyReanim->mOverlayMatrix.m11;
        aOverlayMatrix.m02 += aBodyReanim->mOverlayMatrix.m11;
        aOverlayMatrix.m12 += aBodyReanim->mOverlayMatrix.m12;


        aBodyReanim->mOverlayMatrix = aOverlayMatrix;
    }

    aBodyReanim->Update();

    aBodyReanim->PropogateColorToAttachments();
}

void Zombie::DrawBobsledReanim(Graphics* g, ZombieDrawPosition& theDrawPos, bool theBeforeZombie)  //0x52C6D0
{
    int aPosition = GetBobsledPosition();
    bool aDrawFront = false;
    bool aDrawBack = false;
    Zombie* aZombieLeader;


    if (mFromWave == Zombie::ZOMBIE_WAVE_CUTSCENE)
    {
        aZombieLeader = this;
    }
    else if (aPosition == -1)
    {
        return;
    }
    else if (aPosition == 0)
    {
        aZombieLeader = this;
    }
    else
    {
        aZombieLeader = mBoard->ZombieGet(mRelatedZombieID);
    }

    if (mFromWave == Zombie::ZOMBIE_WAVE_CUTSCENE)
    {
        if (theBeforeZombie)  // 选卡界面中，依次绘制雪橇背面、僵尸本体和雪橇正面
        {
            aDrawBack = true;
        }
        else
        {
            aDrawFront = true;
        }
    }
    else if (mZombiePhase == ZombiePhase::PHASE_BOBSLED_CRASHING)
    {
        if (aPosition == 0 && !theBeforeZombie)  // 雪橇损坏后，在绘制领头僵尸结束后绘制雪橇背面和雪橇正面
        {
            aDrawFront = true;
            aDrawBack = true;
        }

    }
    else if (mZombiePhase == ZombiePhase::PHASE_BOBSLED_SLIDING || mZombiePhase == ZombiePhase::PHASE_ZOMBIE_BURNED)
    {
        if (aPosition == 2 && theBeforeZombie)  // 推行雪橇时或雪橇化为灰烬后，在绘制第 2 只僵尸之前绘制雪橇背面和雪橇正面
        {
            aDrawFront = true;
            aDrawBack = true;
        }
    }
    else if (mZombiePhase == ZombiePhase::PHASE_BOBSLED_BOARDING)
    {
        Reanimation* aBodyReanim = mApp->ReanimationGet(mBodyReanimID);

        if (aBodyReanim->mAnimTime < 0.5f)  // 起跳在空中时，绘制第 2 只僵尸之前绘制雪橇背面和雪橇正面
        {
            if (aPosition == 2 && theBeforeZombie)
            {
                aDrawFront = true;
                aDrawBack = true;
            }

        }

        else if (aPosition == 0 && !theBeforeZombie)  // 进入雪橇后，绘制领头僵尸之后绘制雪橇正面
        {
            aDrawFront = true;
        }
        else if (aPosition == 3 && theBeforeZombie)  // 进入雪橇后，绘制末尾僵尸之前绘制雪橇背面
        {
            aDrawBack = true;
        }
    }

    float aOffsetX = aZombieLeader->mPosX + theDrawPos.mImageOffsetX - mPosX - 76.0f;
    float aOffsetY = 15.0f;
    int aBobsledDamageStatus;
    // 原为 aAlpha 宣告在坠毁那一支里、透明度的判断也在那一支里。测试版 520E50 的行号：6329～6332 坠毁那一支、
    //        6336 GetHelmDamageIndex（else 那一支）、6339～6342 透明度的判断——判断在 if／else 之后，aAlpha 宣告在外面、
    int aAlpha = 255;  //        另一支是 255（编译器把 else 那一支直接接到判断之后；逻辑相同）
    if (mZombiePhase == ZombiePhase::PHASE_BOBSLED_CRASHING)
    {
        aBobsledDamageStatus = 3;
        aAlpha = TodAnimateCurve(30, 0, mPhaseCounter, 255, 0, TodCurves::CURVE_LINEAR);
        aOffsetX += (BOBSLED_CRASH_TIME - mPhaseCounter) * mVelX / ZOMBIE_LIMP_SPEED_FACTOR;  // 还原至雪橇损坏时的位置
        aOffsetX -= TodAnimateCurveFloat(BOBSLED_CRASH_TIME, 0, mPhaseCounter, 0.0f, 50.0f, TodCurves::CURVE_EASE_OUT);  // 计算雪橇惯性产生的横向位移
        aOffsetY += TodAnimateCurveFloat(BOBSLED_CRASH_TIME, 75, mPhaseCounter, 5.0f, 10.0f, TodCurves::CURVE_LINEAR);
    }
    else
    {
        aBobsledDamageStatus = aZombieLeader->GetHelmDamageIndex();
    }

    if (aAlpha != 255)
    {
        g->SetColorizeImages(true);
        g->SetColor(Color(255, 255, 255, aAlpha));
    }


    Image* aImage;
    if (aBobsledDamageStatus == 0)
    {
        aImage = IMAGE_ZOMBIE_BOBSLED1;
    }
    else if (aBobsledDamageStatus == 1)
    {
        aImage = IMAGE_ZOMBIE_BOBSLED2;
    }
    else if (aBobsledDamageStatus == 2)
    {
        aImage = IMAGE_ZOMBIE_BOBSLED3;
    }
    else
    {
        aImage = IMAGE_ZOMBIE_BOBSLED4;
    }

    if (mZombiePhase == ZombiePhase::PHASE_ZOMBIE_BURNED)
    {
        g->SetColorizeImages(true);
        g->SetColor(Color::Black);
    }

    if (aDrawBack && aBobsledDamageStatus != 3)
    {
        g->DrawImageF(IMAGE_ZOMBIE_BOBSLED_INSIDE, aOffsetX, aOffsetY);
    }

    if (aDrawFront)
    {
        g->DrawImageF(aImage, aOffsetX, aOffsetY);
    }

    if (aZombieLeader->mJustGotShotCounter > 0)
    {
        g->SetDrawMode(Graphics::DRAWMODE_ADDITIVE);
        g->SetColorizeImages(true);
        int aGrayness = aZombieLeader->mJustGotShotCounter * 10;
        g->SetColor(Color(aGrayness, aGrayness, aGrayness, 255));

        if (aDrawBack && aBobsledDamageStatus != 3)
        {
            g->DrawImageF(IMAGE_ZOMBIE_BOBSLED_INSIDE, aOffsetX, aOffsetY);
        }

        if (aDrawFront)
        {
            g->DrawImageF(aImage, aOffsetX, aOffsetY);
        }

        g->SetDrawMode(Graphics::DRAWMODE_NORMAL);
    }

    g->SetColorizeImages(false);
}
static int BungeeCordOffsetX()  // [1051] 推测的小函数，名字是选的。原版 52CAF7 push -16h、52D946 fild [esp+44h]：-22 仍当参数传。直接写 -22 时 LTCG 把它传播进 DrawBungeeCord，这个参数就没有了（对照建置）；单档编译两种写法相同
{
    return -22;
}
void Zombie::DrawBungeeReanim(Graphics* g, ZombieDrawPosition& theDrawPos)  //0x52CA90
{
    Reanimation* aBodyReanim = mApp->ReanimationTryToGet(mBodyReanimID);  // [1051] 原为 ReanimationGet


    float anOffsetY = theDrawPos.mBodyY + 14.0f + theDrawPos.mImageOffsetY;









    DrawBungeeCord(g, BungeeCordOffsetX(), anOffsetY);  // [1051] 原为 DrawBungeeCord(g, -22, anOffsetY)（见上面的 BungeeCordOffsetX）

    aBodyReanim->DrawRenderGroup(g, RENDER_GROUP_NORMAL);

    Zombie* aDroppedZombie = mBoard->mZombies.DataArrayTryToGet((unsigned int)mRelatedZombieID);
    if (aDroppedZombie)
    {

        Graphics aDropGraphics(*g);
        aDropGraphics.mTransY -= mAltitude;
        aDropGraphics.mTransX += aDroppedZombie->mPosX - mPosX;
        ZombieDrawPosition aDroppedDrawPos;  //aDropGraphics.Translate(aDroppedZombie->mPosX - mPosX, -mAltitude);
        aDroppedZombie->GetDrawPos(aDroppedDrawPos);
        aDroppedZombie->DrawReanim(&aDropGraphics, aDroppedDrawPos, RENDER_GROUP_NORMAL);
    }
    else
    {
        Plant* aPlant = mBoard->mPlants.DataArrayTryToGet((unsigned int)mTargetPlantID);
        if (aPlant)
        {

            Graphics aPlantGraphics(*g);
            aPlantGraphics.mTransY += 30.0f - mAltitude;

            if (mZombiePhase == ZombiePhase::PHASE_BUNGEE_RISING)
            {
                if (aPlant->mSeedType == SeedType::SEED_SPIKEWEED || aPlant->mSeedType == SeedType::SEED_SPIKEROCK)
                {

                    aPlantGraphics.mTransY -= 34.0f;
                }
            }

            if (aPlant->mPlantCol <= 4 && mBoard->StageHasRoof())
            {

                aPlantGraphics.mTransY += 10;
            }

            aPlant->Draw(&aPlantGraphics);
        }
    }

    aBodyReanim->DrawRenderGroup(g, RENDER_GROUP_ARMS);
}

void Zombie::DrawBungeeTarget(Graphics* g)  //0x52CCA0
{
    if (!IsOnBoard())
    {
        return;
    }

    if (mApp->IsFinalBossLevel())
    {
        return;
    }

    if (mZombiePhase == ZombiePhase::PHASE_BUNGEE_HIT_OUCHY)
    {
        return;
    }


    if (mZombiePhase == ZombiePhase::PHASE_BUNGEE_RISING)
    {
        return;
    }

    if (mRelatedZombieID != ReanimationID::REANIMATIONID_NULL)
        return;


    
    ZombieDrawPosition aDrawPos;
    GetDrawPos(aDrawPos);

    float aTargetX = mX + 10.0f;
    float aTargetY = mY + 60.0f + aDrawPos.mBodyY + aDrawPos.mImageOffsetY;

    if (mZombiePhase == ZombiePhase::PHASE_BUNGEE_DIVING || mZombiePhase == ZombiePhase::PHASE_BUNGEE_DIVING_SCREAMING)
    {

        aTargetX += TodAnimateCurveFloat(BUNGEE_ZOMBIE_HEIGHT, BUNGEE_ZOMBIE_HEIGHT - 400, (int)mAltitude, 30.0f, 0.0f, TodCurves::CURVE_LINEAR);
        aTargetY += TodAnimateCurveFloat(BUNGEE_ZOMBIE_HEIGHT, BUNGEE_ZOMBIE_HEIGHT - 400, (int)mAltitude, -600.0f, 0.0f, TodCurves::CURVE_LINEAR);
    }



    g->DrawImageF(IMAGE_BUNGEETARGET, aTargetX, aTargetY + mAltitude);
}

void Zombie::DrawDancerReanim(Graphics* g, ZombieDrawPosition& theDrawPos)  //0x52CDF0
{
    bool aDrawSpotLight = false;  // [1051] 原为先声明 Color、后声明 bool；原版先清 aDrawSpotLight 再调 Color 的构造函数（52CDFA lea ecx,[esp+10h] / 52CDFE xor bl,bl / 52CE00 call 564370）。
    Color aSpotLightColor;

    if (mZombiePhase != ZombiePhase::PHASE_DANCER_DANCING_IN &&
        mZombiePhase != ZombiePhase::PHASE_DANCER_SNAPPING_FINGERS &&
        mZombiePhase != ZombiePhase::PHASE_ZOMBIE_NORMAL &&
        mZombiePhase != ZombiePhase::PHASE_ZOMBIE_DYING &&
        mApp->mGameScene != GameScenes::SCENE_ZOMBIES_WON)
    {
        aDrawSpotLight = true;

        // [1051] 原为 switch (mZombieAge >= 700 ? mZombieAge / 100 * 7 % 5 : 0)。原版先把式子算完，年龄不到 700 再改成 0：
        //        52CE40 mov esi,[edi+60h] / 52CE43 mov eax,51EB851Fh / imul esi / sar edx,5 … 52CE5E mov ecx,5 / idiv ecx；
        int aSpotLightIndex = mZombieAge / 100 * 7 % 5;  //        52CE65 cmp esi,2BCh / mov bl,1 / jge 52CE73 / 52CE6F xor edx,edx / jmp 52CE7C；52CE73 cmp edx,4 / ja；52CE7C jmp [4*edx+52D000h]。结果相同。

        if (mZombieAge < 700)
        {

            aSpotLightIndex = 0;
        }

        switch (aSpotLightIndex)
        {
        case 0:     aSpotLightColor = Color(250, 250, 160);     break;
        case 1:     aSpotLightColor = Color(114, 234, 170);     break;
        case 2:     aSpotLightColor = Color(216, 126, 202);     break;
        case 3:     aSpotLightColor = Color(90, 110, 140);      break;
        case 4:     aSpotLightColor = Color(240, 90, 130);      break;
        }

        g->SetColorizeImages(true);
        g->SetColor(aSpotLightColor);
        TodDrawImageScaledF(g, IMAGE_SPOTLIGHT2, -30.0f, 60.0f, 4.0f, 4.0f);
        g->SetColorizeImages(false);
        }

        Reanimation* aBodyReanim = mApp->ReanimationTryToGet(mBodyReanimID);  // [1051] 原为 ReanimationGet
        aBodyReanim->DrawRenderGroup(g, RENDER_GROUP_NORMAL);  // 说明见档尾（Zombie::DrawDancerReanim）

    if (aDrawSpotLight)
    {
        g->SetColorizeImages(true);
        g->SetColor(aSpotLightColor);
        TodDrawImageScaledF(g, IMAGE_SPOTLIGHT, -30.0f, -480.0f, 4.0f, 4.0f);
        g->SetColorizeImages(false);
    }
}

void Zombie::DrawReanim(Graphics* g, ZombieDrawPosition& theDrawPos, int theBaseRenderGroup)  //0x52D020  // 名字照测试版 PDB：aHighlightColor→aFadeColor
{
    Reanimation* aBodyReanim = mApp->ReanimationTryToGet(mBodyReanimID);  // [1051] 原为 ReanimationGet

    if (aBodyReanim == NULL)
    {
        TodTrace("Missing zombie reanimation");
        return;
    }




    if (theDrawPos.mClipHeight > CLIP_HEIGHT_LIMIT)
    {
        float aDrawHeight = 120.0f - theDrawPos.mClipHeight + 71.0f;
        // [1051] 原为第二个引数没有 (float)。原版这个值先舍入成 float 才转整数，第一个引数没有：
        g->SetClipRect(theDrawPos.mImageOffsetX - 200.0f, (float)(theDrawPos.mImageOffsetY + theDrawPos.mBodyY - 78.0f), 520, aDrawHeight);  // 说明见档尾（Zombie::DrawReanim）
    }


    int aFadeAlpha = 255;
    if (mZombieFade >= 0)
    {
        aFadeAlpha = ClampInt(255 * mZombieFade / 10, 0, 255);
    }

    Color aColorOverride(255, 255, 255, aFadeAlpha);
    Color aExtraAdditiveColor = Color::Black;
    bool aEnableExtraAdditiveDraw = false;

    if (mZombiePhase == ZombiePhase::PHASE_ZOMBIE_BURNED)
    {
        aColorOverride = Color(0, 0, 0, aFadeAlpha);
        aExtraAdditiveColor = Color::Black;
        aEnableExtraAdditiveDraw = false;
    }
    else if (mZombieType == ZombieType::ZOMBIE_BOSS && mZombiePhase != ZombiePhase::PHASE_ZOMBIE_DYING && mBodyHealth < mBodyMaxHealth / BOSS_FLASH_HEALTH_FRACTION)
    {
        int aGrayness = TodAnimateCurve(0, 39, mBoard->mMainCounter % 40, 155, 255, TodCurves::CURVE_BOUNCE);

        if (mChilledCounter > 0 || mIceTrapCounter > 0)
        {
            int aColdColor = TodAnimateCurve(0, 39, mBoard->mMainCounter % 40, 65, 75, TodCurves::CURVE_BOUNCE);
            aColorOverride = Color(aColdColor, aColdColor, aGrayness, aFadeAlpha);
        }
        else
        {
            aColorOverride = Color(aGrayness, aGrayness, aGrayness, aFadeAlpha);
        }
        aExtraAdditiveColor = Color::Black;
        aEnableExtraAdditiveDraw = false;
    }
    else if (mMindControlled)
    {
        aColorOverride = ZOMBIE_MINDCONTROLLED_COLOR;
        aColorOverride.mAlpha = aFadeAlpha;
        aExtraAdditiveColor = aColorOverride;
        aEnableExtraAdditiveDraw = true;
    }
    else if (mChilledCounter > 0 || mIceTrapCounter > 0)
    {
        aColorOverride = Color(75, 75, 255, aFadeAlpha);
        aExtraAdditiveColor = aColorOverride;
        aEnableExtraAdditiveDraw = true;
    }
    else if (mZombieHeight == ZombieHeight::HEIGHT_ZOMBIQUARIUM && mBodyHealth < 100)
    {
        aColorOverride = Color(100, 150, 25, aFadeAlpha);
        aExtraAdditiveColor = aColorOverride;
        aEnableExtraAdditiveDraw = true;
    }



    if (mJustGotShotCounter > 0 && !IsBobsledTeamWithSled())
    {
        int aGrayness = mJustGotShotCounter * 10;
        Color aFadeColor(aGrayness, aGrayness, aGrayness, 255);
        aExtraAdditiveColor = ColorAdd(aFadeColor, aExtraAdditiveColor);
        aEnableExtraAdditiveDraw = true;
    }

    aBodyReanim->mColorOverride = aColorOverride;
    aBodyReanim->mExtraAdditiveColor = aExtraAdditiveColor;
    aBodyReanim->mEnableExtraAdditiveDraw = aEnableExtraAdditiveDraw;

    if (mZombieType == ZombieType::ZOMBIE_BOBSLED)
    {
        DrawBobsledReanim(g, theDrawPos, true);
        aBodyReanim->DrawRenderGroup(g, theBaseRenderGroup);
        DrawBobsledReanim(g, theDrawPos, false);
    }
    else if (mZombieType == ZombieType::ZOMBIE_BUNGEE)
    {
        DrawBungeeReanim(g, theDrawPos);
    }
    else if (mZombieType == ZombieType::ZOMBIE_DANCER)
    {
        DrawDancerReanim(g, theDrawPos);
    }
    else
    {
        aBodyReanim->DrawRenderGroup(g, theBaseRenderGroup);
    }

    if (mShieldType != ShieldType::SHIELDTYPE_NONE)
    {
        if (mZombiePhase == ZombiePhase::PHASE_ZOMBIE_BURNED)
        {
            aBodyReanim->mColorOverride = Color(0, 0, 0, aFadeAlpha);
            aBodyReanim->mExtraAdditiveColor = Color::Black;
            aBodyReanim->mEnableExtraAdditiveDraw = false;
        }
        else if (mShieldJustGotShotCounter > 0)
        {
            int aGrayness = mShieldJustGotShotCounter * 10;
            aBodyReanim->mColorOverride = Color(255, 255, 255, aFadeAlpha);  // [1051] 原为 Color(aGrayness, aGrayness, aGrayness, aFadeAlpha)
            aBodyReanim->mExtraAdditiveColor = Color(aGrayness, aGrayness, aGrayness, 255);  // [1051] 原为 Color::White
            aBodyReanim->mEnableExtraAdditiveDraw = true;
        }
        else
        {
            aBodyReanim->mColorOverride = Color(255, 255, 255, aFadeAlpha);
            aBodyReanim->mExtraAdditiveColor = Color::Black;
            aBodyReanim->mEnableExtraAdditiveDraw = false;
        }

        float aShieldHitOffset = 0.0f;

        if (mShieldRecoilCounter > 0)
        {
            aShieldHitOffset = TodAnimateCurveFloat(12, 0, mShieldRecoilCounter, 3.0f, 0.0f, TodCurves::CURVE_LINEAR);
        }

        g->mTransX += aShieldHitOffset;

        aBodyReanim->DrawRenderGroup(g, RENDER_GROUP_SHIELD);

        g->mTransX -= aShieldHitOffset;
    }



    if (mShieldType == ShieldType::SHIELDTYPE_NEWSPAPER || mShieldType == ShieldType::SHIELDTYPE_DOOR || mShieldType == ShieldType::SHIELDTYPE_LADDER)
    {
        aBodyReanim->mColorOverride = aColorOverride;
        aBodyReanim->mExtraAdditiveColor = aExtraAdditiveColor;
        aBodyReanim->mEnableExtraAdditiveDraw = aEnableExtraAdditiveDraw;
        aBodyReanim->DrawRenderGroup(g, RENDER_GROUP_OVER_SHIELD);
    }

    g->ClearClipRect();
}

int Zombie::GetHelmDamageIndex()  //0x52D6D0
{
    if (mHelmHealth < mHelmMaxHealth / 3)
    {
        return 2;
    }
    if (mHelmHealth < mHelmMaxHealth * 2 / 3)
    {
        return 1;
    }



    return 0;
}

int Zombie::GetBodyDamageIndex()  //0x52D710
{
    if (mZombieType == ZombieType::ZOMBIE_BOSS)
    {
        if (mBodyHealth < mBodyMaxHealth / 2)
        {
            return 2;
        }
        if (mBodyHealth < mBodyMaxHealth * 4 / 5)
        {
            return 1;
        }


        return 0;
    }
    else
    {
        if (mBodyHealth < mBodyMaxHealth / 3)
        {
            return 2;
        }
        if (mBodyHealth < mBodyMaxHealth * 2 / 3)
        {
            return 1;
        }


        return 0;
    }
}

//0x52D780
int Zombie::GetShieldDamageIndex()
{
    if (mShieldHealth < mShieldMaxHealth / 3)
    {
        return 2;
    }
    if (mShieldHealth < mShieldMaxHealth * 2 / 3)
    {
        return 1;
    }



    return 0;
}























































//0x52D7C0
void Zombie::DrawBungeeCord(Graphics* g, int theOffsetX, int theOffsetY)
{
    int aCordCelHeight = IMAGE_BUNGEECORD->GetCelHeight() * mScaleZombie;
    float aPosX, aPosY;


    GetTrackPosition("Zombie_bungi_body", aPosX, aPosY);



    bool aSetClip = false;
    if (IsOnBoard() && mApp->IsFinalBossLevel())
    {
        Zombie* aBoss = mBoard->GetBossZombie();


        int aClipAmount = 55;
        if (aBoss->mZombiePhase == ZombiePhase::PHASE_BOSS_BUNGEES_LEAVE)
        {
            Reanimation* aBossReanim = mApp->ReanimationGet(aBoss->mBodyReanimID);
            aClipAmount = TodAnimateCurveFloatTime(0.0f, 0.2f, aBossReanim->mAnimTime, 55.0f, 0.0f, TodCurves::CURVE_LINEAR);
        }

        if (mTargetCol > aBoss->mTargetCol)
        {
        g->SetClipRect(Rect(0 - g->mTransX, aClipAmount - g->mTransY, BOARD_WIDTH, BOARD_HEIGHT));  // [1051] 原为 -g->mTransX（fchs）。原版 52D8D4 fldz / fsubrp：0 - mTransX（转成 int 之后相同）
            aSetClip = true;
        }
    }

    for (float y = aPosY - aCordCelHeight; y > -aCordCelHeight; y -= aCordCelHeight)
    {


        TodDrawImageScaledF(g, IMAGE_BUNGEECORD, theOffsetX + 61.0f - 4.0f / mScaleZombie, y - mPosY, mScaleZombie, mScaleZombie);
    }

    if (aSetClip)
    {
        g->ClearClipRect();
    }
}

void Zombie::GetDrawPos(ZombieDrawPosition& theDrawPos)  //0x52D9E0
{
    theDrawPos.mImageOffsetX = mPosX - mX;
    theDrawPos.mImageOffsetY = mPosY - mY;

    if (mIsEating)
    {
        theDrawPos.mHeadX = 47;
        theDrawPos.mHeadY = 4;
    }
    else
    {
        // [1051] 原为 switch；原版的 Zombie::GetDrawPos（52D9E0）里没有跳转表，是照源码顺序逐个比较的 if 链
        if (mFrame == 0)
        {
            theDrawPos.mHeadX = 50;
            theDrawPos.mHeadY = 2;
        }
        else if (mFrame == 1)
        {
            theDrawPos.mHeadX = 49;
            theDrawPos.mHeadY = 1;
        }
        else if (mFrame == 2)
        {
            theDrawPos.mHeadX = 49;
            theDrawPos.mHeadY = 2;
        }
        else if (mFrame == 3)
        {
            theDrawPos.mHeadX = 48;
            theDrawPos.mHeadY = 4;
        }
        else if (mFrame == 4)
        {
            theDrawPos.mHeadX = 48;
            theDrawPos.mHeadY = 5;
        }
        else if (mFrame == 5)
        {
            theDrawPos.mHeadX = 48;
            theDrawPos.mHeadY = 4;
        }
        else if (mFrame == 6)
        {
            theDrawPos.mHeadX = 48;
            theDrawPos.mHeadY = 2;
        }
        else if (mFrame == 7)
        {
            theDrawPos.mHeadX = 49;
            theDrawPos.mHeadY = 1;
        }
        else if (mFrame == 8)
        {
            theDrawPos.mHeadX = 49;
            theDrawPos.mHeadY = 2;
        }
        else if (mFrame == 9)
        {
            theDrawPos.mHeadX = 50;
            theDrawPos.mHeadY = 4;
        }
        else if (mFrame == 10)
        {
            theDrawPos.mHeadX = 50;
            theDrawPos.mHeadY = 5;
        }
        else
        {
            theDrawPos.mHeadX = 50;
            theDrawPos.mHeadY = 4;
        }
    }

    theDrawPos.mArmY = theDrawPos.mHeadY / 2;

    // [1051] 原为 switch；原版的 Zombie::GetDrawPos（52D9E0）里没有跳转表，是照源码顺序逐个比较的 if 链
    // [1051] 原版 52DAEB cmp eax,0Eh / je 52DBAC：链的最前面先判断海豚骑士、什么都不做就跳过整条链（空的分支是推测）。结果相同
    if (mZombieType == ZombieType::ZOMBIE_DOLPHIN_RIDER)
    {
    }
    else if (mZombieType == ZombieType::ZOMBIE_FOOTBALL)
    {
        theDrawPos.mImageOffsetY -= 16.0f;
    }
    else if (mZombieType == ZombieType::ZOMBIE_YETI)
    {
        theDrawPos.mImageOffsetY -= 20.0f;
    }
    else if (mZombieType == ZombieType::ZOMBIE_CATAPULT)
    {
        theDrawPos.mImageOffsetX -= 25.0f;
        theDrawPos.mImageOffsetY -= 18.0f;
    }
    else if (mZombieType == ZombieType::ZOMBIE_POGO)
    {
        theDrawPos.mImageOffsetY += 16.0f;
    }
    else if (mZombieType == ZombieType::ZOMBIE_BALLOON)
    {
        theDrawPos.mImageOffsetY += 17.0f;
    }
    else if (mZombieType == ZombieType::ZOMBIE_POLEVAULTER)
    {
        theDrawPos.mImageOffsetX -= 6.0f;
        theDrawPos.mImageOffsetY -= 11.0f;
    }
    else if (mZombieType == ZombieType::ZOMBIE_ZAMBONI)
    {
        theDrawPos.mImageOffsetX += 68.0f;
        theDrawPos.mImageOffsetY -= 23.0f;
    }
    else if (mZombieType == ZombieType::ZOMBIE_GARGANTUAR || mZombieType == ZombieType::ZOMBIE_REDEYE_GARGANTUAR)
    {
        theDrawPos.mImageOffsetY -= 8.0f;
    }
    else if (mZombieType == ZombieType::ZOMBIE_BOBSLED)
    {
        theDrawPos.mImageOffsetY -= 12.0f;
    }

    if (mZombiePhase == ZombiePhase::PHASE_RISING_FROM_GRAVE)
    {
        theDrawPos.mBodyY = -mAltitude;

        if (mInPool)
        {
            theDrawPos.mClipHeight = theDrawPos.mBodyY;
        }
        else
        {
            float aHeightLimit = min(mPhaseCounter, 40.0f);
            theDrawPos.mClipHeight = theDrawPos.mBodyY + aHeightLimit;
        }

        if (IsOnHighGround())
        {
            theDrawPos.mBodyY -= HIGH_GROUND_HEIGHT;
        }

        return;
    }
    
    if (mZombieType == ZombieType::ZOMBIE_DOLPHIN_RIDER)
    {
        theDrawPos.mBodyY = -mAltitude;
        theDrawPos.mClipHeight = CLIP_HEIGHT_OFF;

        if (mZombiePhase == ZombiePhase::PHASE_DOLPHIN_INTO_POOL)
        {
            Reanimation* aBodyReanim = mApp->ReanimationGet(mBodyReanimID);

            if (aBodyReanim->mAnimTime >= 0.56f && aBodyReanim->mAnimTime <= 0.65f)  // 跳上海豚的起跳过程
            {
                theDrawPos.mClipHeight = 0.0f;
            }
            else if (aBodyReanim->mAnimTime >= 0.75f)  // 跳上海豚的下落过程
            {
                theDrawPos.mClipHeight = -mAltitude - 10.0f;
            }
        }
        else if (mZombiePhase == ZombiePhase::PHASE_DOLPHIN_RIDING)
        {
            theDrawPos.mImageOffsetX += 70.0f;  // 额外 70 像素的横坐标偏移用于弥补跳上海豚后的 mPosX -= 70.0f

            if (mZombieHeight == ZombieHeight::HEIGHT_DRAGGED_UNDER)
            {
                theDrawPos.mClipHeight = -mAltitude - 15.0f;
            }
            else
            {
                theDrawPos.mClipHeight = -mAltitude - 10.0f;
            }
        }
        else if (mZombiePhase == ZombiePhase::PHASE_DOLPHIN_IN_JUMP)
        {
            theDrawPos.mImageOffsetX += 70.0f + mAltitude;

            Reanimation* aBodyReanim = mApp->ReanimationGet(mBodyReanimID);
            if (aBodyReanim->mAnimTime <= 0.06f)  // 起跳出水之前
            {
                theDrawPos.mClipHeight = -mAltitude - 10.0f;
            }
            else if (aBodyReanim->mAnimTime >= 0.5f && aBodyReanim->mAnimTime <= 0.76f) // 起跳过程中（脱离水面后至重新入水前）
            {
                theDrawPos.mClipHeight = -13.0f;
            }
        }
        else if (mZombiePhase == ZombiePhase::PHASE_DOLPHIN_WALKING_IN_POOL || mZombiePhase == ZombiePhase::PHASE_ZOMBIE_DYING)
        {
            theDrawPos.mImageOffsetY += 50.0f;  // 额外 50 像素的横坐标偏移用于弥补跳跃过程中前进的距离

            if (mZombiePhase == ZombiePhase::PHASE_ZOMBIE_DYING)
            {
                theDrawPos.mClipHeight = -mAltitude + 44.0f;
            }
            else if (mZombieHeight == ZombieHeight::HEIGHT_DRAGGED_UNDER)
            {
                theDrawPos.mClipHeight = -mAltitude + 36.0f;
            }
        }
        else if (mZombiePhase == ZombiePhase::PHASE_DOLPHIN_WALKING && mZombieHeight == ZombieHeight::HEIGHT_OUT_OF_POOL)
        {
            theDrawPos.mClipHeight = -mAltitude;
        }
        else if (mZombiePhase == ZombiePhase::PHASE_DOLPHIN_WALKING_WITHOUT_DOLPHIN && mZombieHeight == ZombieHeight::HEIGHT_OUT_OF_POOL)
        {
            theDrawPos.mClipHeight = -mAltitude;
        }
    }
    else if (mZombieType == ZombieType::ZOMBIE_SNORKEL)
    {
        theDrawPos.mBodyY = -mAltitude;
        theDrawPos.mClipHeight = CLIP_HEIGHT_OFF;

        if (mZombiePhase == ZombiePhase::PHASE_SNORKEL_INTO_POOL)
        {
            Reanimation* aBodyReanim = mApp->ReanimationGet(mBodyReanimID);
            if (aBodyReanim->mAnimTime >= 0.8f)  // 入水后
            {
                theDrawPos.mClipHeight = -10.0f;
            }
        }
        else if (mInPool)
        {
            theDrawPos.mClipHeight = -mAltitude - 5.0f;
            theDrawPos.mClipHeight += 20.0f - 20.0f * mScaleZombie;
        }
    }
    else if (mInPool)
    {
        theDrawPos.mBodyY = -mAltitude;
        theDrawPos.mClipHeight = -mAltitude - 7.0f;
        theDrawPos.mClipHeight += 10.0f - 10.0f * mScaleZombie;

        if (mIsEating)
        {
            theDrawPos.mClipHeight += 7.0f;
        }
    }
    else if (mZombiePhase == ZombiePhase::PHASE_DANCER_RISING)
    {
        theDrawPos.mBodyY = -mAltitude;
        theDrawPos.mClipHeight = -mAltitude;

        if (IsOnHighGround())
        {
            theDrawPos.mBodyY -= HIGH_GROUND_HEIGHT;
        }
    }
    else if (mZombiePhase == ZombiePhase::PHASE_DIGGER_RISING || mZombiePhase == ZombiePhase::PHASE_DIGGER_RISE_WITHOUT_AXE)
    {
        theDrawPos.mBodyY = -mAltitude;

        if (mPhaseCounter > 20)
        {
            theDrawPos.mClipHeight = -mAltitude;
        }
        else
        {
            theDrawPos.mClipHeight = CLIP_HEIGHT_OFF;
        }
    }
    else if (mZombieType == ZombieType::ZOMBIE_BUNGEE)
    {
        theDrawPos.mBodyY = -mAltitude;
        theDrawPos.mImageOffsetX -= 18.0f;

        if (IsOnHighGround())
        {
            theDrawPos.mBodyY -= HIGH_GROUND_HEIGHT;
        }

        theDrawPos.mClipHeight = CLIP_HEIGHT_OFF;
    }
    else
    {
        theDrawPos.mBodyY = -mAltitude;
        theDrawPos.mClipHeight = CLIP_HEIGHT_OFF;
    }
}
int Zombie::GetDancerFrame()  //0x52DF90
{
    if (mFromWave == Zombie::ZOMBIE_WAVE_UI)  // 说明见档尾（Zombie::GetDancerFrame）
    {
        return 0;
    }

    if (IsImmobilizied())
    {
        return 0;
    }



    int aFrameLength = 20;
    int aFramesCount = 23;
    if (mZombiePhase == ZombiePhase::PHASE_DANCER_DANCING_IN)
    {
        aFramesCount = 11;
        aFrameLength = 10;
    }
#ifdef DO_FIX_BUGS
    if (mBoard)
    {
        return (mBoard->mMainCounter % (aFrameLength * aFramesCount)) / aFrameLength;  // 修复“女仆秘籍”
    }
    else
    {
        return (mApp->mAppCounter % (aFrameLength * aFramesCount)) / aFrameLength;
    }
#else
    return (mApp->mAppCounter % (aFrameLength * aFramesCount)) / aFrameLength;
#endif
}

ZombiePhase Zombie::GetDancerPhase()  //0x52DFE0
{
    int aFrame = GetDancerFrame();

    if (aFrame <= 11)
    {
        return ZombiePhase::PHASE_DANCER_DANCING_LEFT;
    }
    else if (aFrame <= 12)
    {
        return ZombiePhase::PHASE_DANCER_WALK_TO_RAISE;
    }
    else if (aFrame <= 15)
    {
        return ZombiePhase::PHASE_DANCER_RAISE_RIGHT_1;
    }
    else if (aFrame <= 18)
    {
        return ZombiePhase::PHASE_DANCER_RAISE_LEFT_1;
    }
    else if (aFrame <= 21)
    {
        return ZombiePhase::PHASE_DANCER_RAISE_RIGHT_2;
    }
    else
    {
        return ZombiePhase::PHASE_DANCER_RAISE_LEFT_2;
    }
}

void Zombie::DrawIceTrap(Graphics* g, ZombieDrawPosition& theDrawPos, bool theFront)  //0x52E020
{
    if (mInPool)
    {
        return;
    }

    if (mZombieType == ZombieType::ZOMBIE_BOSS)
    {
        return;
    }


    float aOffsetX = 46.0f;
    float aOffsetY = theDrawPos.mBodyY + 92.0f;
    float aScale = 1.0f;
    if (mZombieType == ZombieType::ZOMBIE_POGO)  // [1051] 原为 switch；原版的 Zombie::DrawIceTrap（52E020）里没有跳转表，是照源码顺序逐个比较的 if 链
    {
        aOffsetX -= 10.0f;
        aOffsetY += 20.0f;
    }
    else if (mZombieType == ZombieType::ZOMBIE_GARGANTUAR ||
        mZombieType == ZombieType::ZOMBIE_REDEYE_GARGANTUAR)
    {
        aOffsetX -= 20.0f;
        aOffsetY -= 7.0f;
        aScale = 1.6f;
    }
    else if (mZombieType == ZombieType::ZOMBIE_BUNGEE)
    {
        aOffsetX -= 45.0f;
        aOffsetY -= 23.0f;
        aScale = 1.2f;
    }
    else if (mZombieType == ZombieType::ZOMBIE_DIGGER)
    {
        aOffsetX -= 27.0f;
    }
    else if (mZombieType == ZombieType::ZOMBIE_CATAPULT)
    {
        aOffsetX += 32.0f;
    }
    else if (mZombieType == ZombieType::ZOMBIE_BALLOON)
    {
        aOffsetX -= 9.0f;
        aOffsetY += 27.0f;
    }

    // 原为 TodDrawImageScaledF(g, theFront ? IMAGE_ICETRAP : IMAGE_ICETRAP2, …) 一句。测试版 51E8D0 有两个 TodDrawImageScaledF 呼叫
    if (theFront)  //        （51E9EB、51EA05，第 7250 行先推共用的四个浮点引数、再依 theFront 分两支）：if／else 各自呼叫
        TodDrawImageScaledF(g, IMAGE_ICETRAP, aOffsetX, aOffsetY, aScale, aScale);
    else


        TodDrawImageScaledF(g, IMAGE_ICETRAP2, aOffsetX, aOffsetY, aScale, aScale);

}

void Zombie::DrawButter(Graphics* g, ZombieDrawPosition& theDrawPos)  //0x52E150
{
    float aOffsetX = mPosX + theDrawPos.mImageOffsetX + theDrawPos.mHeadX + 11.0f;
    float aOffsetY = mPosY + theDrawPos.mImageOffsetY + theDrawPos.mHeadY + theDrawPos.mBodyY + 21.0f;
    float aScale = 1.0f;
    if (mZombiePhase == ZombiePhase::PHASE_NEWSPAPER_MADDENING)
    {
        GetTrackPosition("anim_head_look", aOffsetX, aOffsetY);
    }
    else if (mZombieType == ZombieType::ZOMBIE_CATAPULT)
    {
        GetTrackPosition("Zombie_catapult_driver_head", aOffsetX, aOffsetY);
    }
    else if (mBodyReanimID != ReanimationID::REANIMATIONID_NULL)
    {
        GetTrackPosition("anim_head1", aOffsetX, aOffsetY);
    }
    aOffsetX -= mPosX + 29.0f;
    aOffsetY -= mPosY + 36.0f;

    // [1051] 原为 switch；原版的 Zombie::DrawButter（52E150）里没有跳转表，是照源码顺序逐个比较的 if 链
    if (mZombieType == ZombieType::ZOMBIE_POGO)
    {
        aOffsetY -= 5.0f;
    }
    else if (mZombieType == ZombieType::ZOMBIE_GARGANTUAR || mZombieType == ZombieType::ZOMBIE_REDEYE_GARGANTUAR)
    {
        aOffsetX -= 5.0f;
        aOffsetY -= 15.0f;
        aScale = 1.2f;
    }
    // [1051] 蹦极僵尸这一支的位置：原版 52E210 cmp esi,14h / je 紧接在巨人的两个比较之后、
    // 窝瓜头（52E219 cmp esi,1Eh）之前——if 链的次序是这样（两支共用 aScale = 1.2f 那一段，52E29E）
    else if (mZombieType == ZombieType::ZOMBIE_BUNGEE)
    {
        // 测试版（521A6D，第 7291 行）与 1051（52E210）都有这一支：蹦极僵尸的奶油放大成 1.2 倍，位移不变
        aScale = 1.2f;
    }
    else if (mZombieType == ZombieType::ZOMBIE_SQUASH_HEAD)
    {
        aOffsetX += 6.0f;
        aOffsetY -= 9.0f;
    }
    else if (mZombieType == ZombieType::ZOMBIE_WALLNUT_HEAD)
    {
        aOffsetX -= 6.0f;
        aOffsetY -= 1.0f;
    }
    else if (mZombieType == ZombieType::ZOMBIE_TALLNUT_HEAD)
    {
        aOffsetX -= 24.0f;
        aOffsetY -= 39.0f;
    }

    TodDrawImageScaledF(g, IMAGE_REANIM_CORNPULT_BUTTER_SPLAT, aOffsetX, aOffsetY, aScale, aScale);
}
void Zombie::Draw(Graphics* g)  //0x52E2E0  // 名字照测试版 PDB：anOffsetY
{
    if (mZombieHeight == ZombieHeight::HEIGHT_GETTING_BUNGEE_DROPPED)
        return;



    ZombieDrawPosition aDrawPos;
    GetDrawPos(aDrawPos);

    if (mApp->mGameScene == GameScenes::SCENE_ZOMBIES_WON)
    {
        if (!SetupDrawZombieWon(g))
            return;
    }



    if (mIceTrapCounter > 0)
    {
        DrawIceTrap(g, aDrawPos, false);
    }

    if (mApp->mGameMode != GameMode::GAMEMODE_CHALLENGE_INVISIGHOUL || mFromWave == Zombie::ZOMBIE_WAVE_UI)
    {
        if (mBodyReanimID != ReanimationID::REANIMATIONID_NULL)
        {
            DrawReanim(g, aDrawPos, RENDER_GROUP_NORMAL);
        }
        else
        {
            DrawZombie(g, aDrawPos);
        }
    }

    if (mIceTrapCounter > 0)
    {
        DrawIceTrap(g, aDrawPos, true);
    }

    if (mButteredCounter > 0)
    {
        DrawButter(g, aDrawPos);
    }

    if (mAttachmentID != AttachmentID::ATTACHMENTID_NULL)
    {
        Graphics theParticleGraphics(*g);
        MakeParentGraphicsFrame(&theParticleGraphics);
        theParticleGraphics.mTransY += aDrawPos.mBodyY;

        if (aDrawPos.mClipHeight > CLIP_HEIGHT_LIMIT)
        {
            float aDrawHeight = 120.0f - aDrawPos.mClipHeight + 21.0f;
            // [1051] 原为 mY + aDrawPos.mImageOffsetY - 28.0f。原版 52E43D fld offY / fsub 28.0 / … / 52E44D fstp tmp / 52E451 fadd tmp（差先舍入成 float 再加）
            float anOffsetY = aDrawPos.mImageOffsetY - 28.0f;
            theParticleGraphics.ClipRect(mX + aDrawPos.mImageOffsetX - 400.0f, mY + anOffsetY, 920, aDrawHeight);
        }

        AttachmentDraw(mAttachmentID, &theParticleGraphics, false);
    }

    g->ClearClipRect();
}

bool Zombie::CanTargetPlant(Plant* thePlant, ZombieAttackType theAttackType)  //0x52E4C0
{
    if (mApp->IsWallnutBowlingLevel() && theAttackType != ZombieAttackType::ATTACKTYPE_VAULT)
        return false;

    // 原为 if (NotOnGround() || 缠绕水草) return false; 一句。测试版 51EA20：7371 NotOnGround、7373 jne（return）、7376 缠绕水草的比较、7378 je（return）：两句
    if (thePlant->NotOnGround())
        return false;

    if (thePlant->mSeedType == SeedType::SEED_TANGLEKELP)
        return false;

    if (!mInPool && mBoard->IsPoolSquare(thePlant->mPlantCol, thePlant->mRow))
        return false;

    if (mZombiePhase == ZombiePhase::PHASE_DIGGER_TUNNELING)
    {
        if (thePlant->mSeedType == SeedType::SEED_POTATOMINE && thePlant->mState == PlantState::STATE_NOTREADY)
            return true;
        return false;
    }

    if (thePlant->IsSpiky())
    {
        // 原为五个条件一句 ||。测试版 51EA20：7402 三个种类的比较、7409 IsPoolSquare 与 GetFlowerPotAt（两句，各自 return true）
        if (
            mZombieType == ZombieType::ZOMBIE_GARGANTUAR ||
            mZombieType == ZombieType::ZOMBIE_REDEYE_GARGANTUAR ||
            mZombieType == ZombieType::ZOMBIE_ZAMBONI)
            return true;
        if (
            mBoard->IsPoolSquare(thePlant->mPlantCol, thePlant->mRow) ||
            mBoard->GetFlowerPotAt(thePlant->mPlantCol, thePlant->mRow))  // 扶梯僵尸给花盆上的地刺/地刺王搭梯的原理
            return true;
        return false;
    }

    if (theAttackType == ZombieAttackType::ATTACKTYPE_DRIVE_OVER)
    {
        if (thePlant->mSeedType == SeedType::SEED_CHERRYBOMB || thePlant->mSeedType == SeedType::SEED_JALAPENO || 
            thePlant->mSeedType == SeedType::SEED_BLOVER || thePlant->mSeedType == SeedType::SEED_SQUASH)
        {
            return false;
        }
        if (thePlant->mSeedType == SeedType::SEED_DOOMSHROOM || thePlant->mSeedType == SeedType::SEED_ICESHROOM)
        {
            // 原版 52E609 cmp byte ptr [esi+143h],0 / setne al，测试版 51EB02（第 7466 行）cmp byte ptr [esi+13Ch],0 / setne al：if／return true／return false
            // 才编成这样（直接回传是 mov al；写 != false 是 xor eax,eax / cmp [esi+143h],al / setne al）。
            // 1051 的 Plant::NotOnGround（463F1D）、IsWalkingBackwards（52BF41）也是同一种
            if (thePlant->mIsAsleep)
                return true;
            return false;
        }
    }

    if (mZombiePhase == ZombiePhase::PHASE_LADDER_CARRYING || mZombiePhase == ZombiePhase::PHASE_LADDER_PLACING)
    {
        bool aPlaceLadder = false;
        if (thePlant->mSeedType == SeedType::SEED_WALLNUT || thePlant->mSeedType == SeedType::SEED_TALLNUT || thePlant->mSeedType == SeedType::SEED_PUMPKINSHELL)
        {
            aPlaceLadder = true;
        }

        if (mBoard->GetLadderAt(thePlant->mPlantCol, thePlant->mRow))
        {
            aPlaceLadder = false;
        }

        // 原为 if ((CHEW && aPlaceLadder) || (LADDER && !aPlaceLadder)) 一句。测试版 51EA20：7493 与 7497 两个判断、各自 return false（7495、7499）
        if (theAttackType == ZombieAttackType::ATTACKTYPE_CHEW && aPlaceLadder)
        {
            return false;
        }
        if (theAttackType == ZombieAttackType::ATTACKTYPE_LADDER && !aPlaceLadder)
        {
            return false;
        }
    }

    if (theAttackType == ZombieAttackType::ATTACKTYPE_CHEW)
    {
        Plant* aTopPlant = mBoard->GetTopPlantAt(thePlant->mPlantCol, thePlant->mRow, PlantPriority::TOPPLANT_EATING_ORDER);
        if (aTopPlant != thePlant && aTopPlant && CanTargetPlant(aTopPlant, theAttackType))
        {
            return false;
        }
    }

    if (theAttackType == ZombieAttackType::ATTACKTYPE_VAULT)
    {
        Plant* aTopPlant = mBoard->GetTopPlantAt(thePlant->mPlantCol, thePlant->mRow, PlantPriority::TOPPLANT_ONLY_NORMAL_POSITION);
        if (aTopPlant != thePlant && aTopPlant && CanTargetPlant(aTopPlant, theAttackType))
        {
            return false;
        }
    }

    return true;
}

//0x52E780
Plant* Zombie::FindPlantTarget(ZombieAttackType theAttackType)
{
    Rect aAttackRect = GetZombieAttackRect();

    for (Plant* aPlant = NULL; mBoard->IteratePlants(aPlant); )
    {





        // [1051] 原为 aPlant->mRow == mRow。原版 52E7C6 mov edx,[ecx+1Ch] / cmp edx,[esi+1Ch]（左边是自己的成员，同 CheckSquish）。结果相同
        // [1051] 原为 if (aPlant->mRow == mRow) { …; if (重叠 >= 20 && CanTargetPlant(…)) return aPlant; }（IteratePlants 调用两份）。
        // 原版 52E7B0～52E825 只有一份 call 41C950：52E7D0 jne 52E7B0、52E812 jl 52E7B0、52E823 je 52E7B0 都直接跳回循环开头，
        // 52E825 mov eax,esi（return aPlant）紧接在后——每个条件各写一个 continue、循环体最后一句是无条件的 return
        if (mRow != aPlant->mRow)
            continue;



        Rect aPlantRect = aPlant->GetPlantRect();
        int aOverlap = GetRectOverlap(aAttackRect, aPlantRect);
        if (aOverlap < 20)
            continue;



        if (!CanTargetPlant(aPlant, theAttackType))
            continue;



        return aPlant;
    }

    return NULL;
}

Zombie* Zombie::FindZombieTarget()  //0x52E840
{
    if (mZombiePhase == ZombiePhase::PHASE_DIGGER_TUNNELING)
    {
        return NULL;
    }

    Rect aAttackRect = GetZombieAttackRect();

    for (Zombie* aZombie = NULL; mBoard->IterateZombies(aZombie); )
    {

        if (mMindControlled == aZombie->mMindControlled)
        {
            continue;
        }

        if (aZombie->IsFlying() ||
            aZombie->mZombiePhase == ZombiePhase::PHASE_DIGGER_TUNNELING ||
            aZombie->mZombiePhase == ZombiePhase::PHASE_BUNGEE_DIVING ||
            aZombie->mZombiePhase == ZombiePhase::PHASE_BUNGEE_DIVING_SCREAMING ||
            aZombie->mZombiePhase == ZombiePhase::PHASE_BUNGEE_RISING ||
            aZombie->mZombieHeight == ZombieHeight::HEIGHT_GETTING_BUNGEE_DROPPED)
        {
            continue;
        }

        if (aZombie->IsDeadOrDying())
        {
            continue;
        }

        if (aZombie->mRow != mRow)
        {
            continue;
        }

        Rect aZombieRect = aZombie->GetZombieRect();
        int aOverlap = GetRectOverlap(aAttackRect, aZombieRect);
        if (aOverlap >= 20 || (aOverlap >= 0 && aZombie->mIsEating))  // Corrected against PvZ 1.0.0.1051 binary: eating targets also match at edge overlap 0.
        {
            return aZombie;
        }
    }

    return NULL;
}

void Zombie::SquishAllInSquare(int theX, int theY, ZombieAttackType theAttackType)  //0x52E920
{
    for (Plant* aPlant = NULL; mBoard->IteratePlants(aPlant); )
    {

        if (theY != aPlant->mRow || theX != aPlant->mPlantCol)  // [1051] 原为 aPlant->mRow == theY && …。原版参数在比较的左边（0x52E94A cmp eax,[ecx+0x1c]）
        {
            continue;
        }

        if (theAttackType == ZombieAttackType::ATTACKTYPE_DRIVE_OVER && aPlant->IsSpiky())
        {
            continue;
        }


        if (aPlant->mSeedType == SeedType::SEED_SPIKEROCK)
        {
            continue;
        }


        mBoard->mPlantsEaten++;
        aPlant->Squish();
    }
}

void Zombie::ZamboniDeath(unsigned int theDamageFlags)  //0x52E9A0
{
    if (TestBit(theDamageFlags, DamageFlags::DAMAGE_SPIKE))
    {
        mFlatTires = true;
        mApp->PlayFoley(FoleyType::FOLEY_TIRE_POP);
        mZombiePhase = ZombiePhase::PHASE_ZOMBIE_DYING;
        mApp->AddTodParticle(mPosX + 29.0f, mPosY + 114.0f, mRenderOrder + 1, ParticleEffect::PARTICLE_ZAMBONI_TIRE);
        mVelX = 0.0f;

        if (Rand(4) == 0 && mPosX < 600.0f)
        {
            PlayZombieReanim("anim_wheelie2", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 10, 10.0f);
            mPhaseCounter = 280;
        }
        else
        {
            Reanimation* aBodyReanim = mApp->ReanimationTryToGet(mBodyReanimID);
            TodParticleSystem* aParticle = mApp->AddTodParticle(0.0f, 0.0f, 0, ParticleEffect::PARTICLE_ZAMBONI_SMOKE);
            if (aParticle)
            {
                aBodyReanim->AttachParticleToTrack("Zombie_zamboni_1", aParticle, 35.0f, 85.0f);  // [1051] 原为 "zombie_zamboni_1"
            }

            mPhaseCounter = 280;
            PlayZombieReanim("anim_wheelie1", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 10, 12.0f);
        }
    }
    else
    {
        mApp->AddTodParticle(mPosX + 80.0f, mPosY + 60.0f, mRenderOrder + 1, ParticleEffect::PARTICLE_ZAMBONI_EXPLOSION);
        DieWithLoot();
        mApp->PlayFoley(FoleyType::FOLEY_EXPLOSION);
    }
}

//0x52EC00
void Zombie::CatapultDeath(unsigned int theDamageFlags)
{
    if (TestBit(theDamageFlags, DamageFlags::DAMAGE_SPIKE))
    {
        mApp->PlayFoley(FoleyType::FOLEY_TIRE_POP);
        mZombiePhase = ZombiePhase::PHASE_ZOMBIE_DYING;
        mApp->AddTodParticle(mPosX + 29.0f, mPosY + 114.0f, mRenderOrder + 1, ParticleEffect::PARTICLE_ZAMBONI_TIRE);
        mVelX = 0.0f;

        AddAttachedParticle(47, 77, ParticleEffect::PARTICLE_ZAMBONI_SMOKE);
        mPhaseCounter = 280;










        PlayZombieReanim("anim_bounce", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 10, 12.0f);
    }
    else
    {
        mApp->AddTodParticle(mPosX + 80.0f, mPosY + 60.0f, mRenderOrder + 1, ParticleEffect::PARTICLE_CATAPULT_EXPLOSION);
        DieWithLoot();
        mApp->PlayFoley(FoleyType::FOLEY_EXPLOSION);
    }
}

void Zombie::CheckSquish(ZombieAttackType theAttackType)  //0x52EDB0
{
    Rect aAttackRect = GetZombieAttackRect();

    for (Plant* aPlant = NULL; mBoard->IteratePlants(aPlant); )
    {
        if (mRow != aPlant->mRow)  // 说明见档尾（Zombie::CheckSquish）
            continue;



        Rect aPlantRect = aPlant->GetPlantRect();
        int aOverlap = GetRectOverlap(aAttackRect, aPlantRect);
        if (aOverlap < 20)
            continue;



        if (!CanTargetPlant(aPlant, theAttackType))
            continue;



        if (aPlant->IsSpiky())
            continue;




        SquishAllInSquare(aPlant->mPlantCol, aPlant->mRow, theAttackType);
        break;
    }

    if (mApp->IsIZombieLevel())
    {
        GridItem* aBrain = mBoard->mChallenge->IZombieGetBrainTarget(this);
        if (aBrain)
        {
            mBoard->mChallenge->IZombieSquishBrain(aBrain);
        }
    }
}

bool Zombie::IsImmobilizied()  //0x52EEF0
{
    if (mIceTrapCounter > 0 || mButteredCounter > 0)
    {
        return true;
    }

    return false;
}

//0x52EF10
bool Zombie::IsMovingAtChilledSpeed()
{
    if (mChilledCounter > 0)
    {
        return true;
    }


    if (mZombieType == ZombieType::ZOMBIE_DANCER || mZombieType == ZombieType::ZOMBIE_BACKUP_DANCER)
    {
        Zombie* aLeader;

        if (mZombieType == ZombieType::ZOMBIE_DANCER)
        {
            aLeader = this;
        }
        else
        {
            aLeader = mBoard->ZombieTryToGet(mRelatedZombieID);
        }

        if (aLeader == NULL)
        {
            return false;
        }

        if (aLeader->mChilledCounter > 0)
        {
            return true;
        }

        for (int i = 0; i < NUM_BACKUP_DANCERS; i++)
        {
            Zombie* aDancer = mBoard->ZombieTryToGet(aLeader->mFollowerZombieID[i]);
            if (aDancer == NULL)
            {
                continue;
            }

            if (aDancer->mChilledCounter > 0)
            {
                return true;
            }
        }
    }

    return false;
}

void Zombie::SetAnimRate(float theAnimRate)  //0x52EFD0
{
    mOrginalAnimRate = theAnimRate;
    ApplyAnimRate(theAnimRate);
}

void Zombie::ApplyAnimRate(float theAnimRate)  //0x52EFF0
{
    Reanimation* aBodyReanim = mApp->ReanimationTryToGet(mBodyReanimID);

    if (aBodyReanim == NULL)
        return;

    // [1051] 原为 aBodyReanim->mAnimRate = IsMovingAtChilledSpeed() ? theAnimRate * 0.5f : theAnimRate;。原版先照原值写一次，变慢时再写一次减半的：
    //        52F01F fld [esp+0Ch] / 52F023 fst dword ptr [esi+8] / 52F026 call 52EF10 / test al,al / je 52F03D / 52F02F fmul qword ptr [0.5] / 52F035 fstp dword ptr [esi+8]。
    aBodyReanim->mAnimRate = theAnimRate;  //        结果相同（IsMovingAtChilledSpeed 不读 mAnimRate）。

    if (IsMovingAtChilledSpeed())
    {
        aBodyReanim->mAnimRate *= 0.5f;
    }
}

void Zombie::UpdateAnimSpeed()  //0x52F050
{
    if (!IsOnBoard())
        return;

    Reanimation* aBodyReanim = mApp->ReanimationTryToGet(mBodyReanimID);
    if (aBodyReanim == NULL)
        return;

    // [1051] 原为 if (IsImmobilizied() || (mYuckyFace && mYuckyFaceCounter < 170)) { ApplyAnimRate(0.0f); return; }。
    //        原版这个 return 的区块紧接在条件后面（52F0A2 cmp [esi+0B4h],0 / jg 52F0C9 / cmp [esi+0B0h],0 / jg 52F0C9 / 52F0B4 cmp byte ptr [esi+0BFh],0 / je 52F0DB /
    //        cmp [esi+0C0h],0AAh / jge 52F0DB / 52F0C9 fldz … call 52EFF0）：两个条件各自一个 if。结果相同。
    if (IsImmobilizied())
    {
        ApplyAnimRate(0.0f);
        return;
    }
    if (mYuckyFace && mYuckyFaceCounter < 170)
    {
        ApplyAnimRate(0.0f);
        return;
    }

    if (mZombiePhase == ZombiePhase::PHASE_SNORKEL_UP_TO_EAT || mZombiePhase == ZombiePhase::PHASE_SNORKEL_DOWN_FROM_EAT || IsDeadOrDying())
    {
        ApplyAnimRate(mOrginalAnimRate);
        return;
    }

    if (mIsEating)
    {
        if (mZombieType == ZombieType::ZOMBIE_POLEVAULTER || mZombieType == ZombieType::ZOMBIE_BALLOON || mZombieType == ZombieType::ZOMBIE_IMP || 
            mZombieType == ZombieType::ZOMBIE_DIGGER || mZombieType == ZombieType::ZOMBIE_JACK_IN_THE_BOX || mZombieType == ZombieType::ZOMBIE_SNORKEL || 
            mZombieType == ZombieType::ZOMBIE_YETI)
        {
            ApplyAnimRate(20.0f);
        }
        else
        {
            ApplyAnimRate(36.0f);
        }
    }
    else 
    {
        if (ZombieNotWalking() || IsBobsledTeamWithSled() || mZombieType == ZombieType::ZOMBIE_CATAPULT || 
            mZombiePhase == ZombiePhase::PHASE_DOLPHIN_RIDING || mZombiePhase == ZombiePhase::PHASE_SNORKEL_WALKING_IN_POOL)
        {
            ApplyAnimRate(mOrginalAnimRate);
        }
        else if (aBodyReanim->TrackExists("_ground"))
        {
            // [1051] 原为 &aBodyReanim->mDefinition->mTracks[aBodyReanim->FindTrackIndex("_ground")]（下标直接写在方括号里）与 if (aDistance >= 1e-6f) { … }。
            //        原版先把下标乘好再读 mTracks（52F1AB call 472F30 / mov ecx,[ebx+0Ch] / 52F1B3 lea edx,[eax+2*eax] / mov eax,[ecx] … 52F1CA lea eax,[eax+4*edx]），
            //        距离的判断是“小于就不做”（52F1E5 fcom st(1) / fnstsw ax / fstp st(1) / 52F1EB test ah,5 / jnp 52F23B）。
            //        【极端情况下会改变行为】aDistance 是 NaN 时原版照样往下算（上游的写法会跳过）。
            int aTrackIndex = aBodyReanim->FindTrackIndex("_ground");
            ReanimatorTrack* aTrack = &aBodyReanim->mDefinition->mTracks[aTrackIndex];
            float aDistance = aTrack->mTransforms[aBodyReanim->mFrameStart + aBodyReanim->mFrameCount - 1].mTransX - aTrack->mTransforms[aBodyReanim->mFrameStart].mTransX;
            if (!(aDistance < 1e-6f))
            {
                float aOneOverSpeed = aBodyReanim->mFrameCount / aDistance;
                float aAnimRate = mVelX * aOneOverSpeed * 47.0f / mScaleZombie;
                ApplyAnimRate(aAnimRate);
            }
        }
    }
}











//0x52F250
void Zombie::StartEating()
{
    if (mIsEating)
        return;

    mIsEating = true;



    if (mZombiePhase == ZombiePhase::PHASE_DIGGER_TUNNELING)
        return;




    if (mZombiePhase == ZombiePhase::PHASE_LADDER_CARRYING)
    {
        PlayZombieReanim("anim_laddereat", ReanimLoopType::REANIM_LOOP, 20, 0.0f);
        return;
    }

    if (mZombiePhase == ZombiePhase::PHASE_NEWSPAPER_MAD)
    {
        PlayZombieReanim("anim_eat_nopaper", ReanimLoopType::REANIM_LOOP, 20, 0.0f);
        return;
    }

    if (mZombieType != ZombieType::ZOMBIE_SNORKEL)
    {
        PlayZombieReanim("anim_eat", ReanimLoopType::REANIM_LOOP, 20, 0.0f);
    }

    if (mShieldType == ShieldType::SHIELDTYPE_DOOR)
    {
        ShowDoorArms(false);
    }
}

void Zombie::StartWalkAnim(int theBlendTime)  //0x52F2E0
{
    Reanimation* aBodyReanim = mApp->ReanimationTryToGet(mBodyReanimID);
    if (aBodyReanim == NULL)
        return;

    PickRandomSpeed();
    if (mZombiePhase == ZombiePhase::PHASE_LADDER_CARRYING)
    {
        PlayZombieReanim("anim_ladderwalk", ReanimLoopType::REANIM_LOOP, theBlendTime, 0.0f);
    }
    else if (mZombiePhase == ZombiePhase::PHASE_NEWSPAPER_MAD)
    {
        PlayZombieReanim("anim_walk_nopaper", ReanimLoopType::REANIM_LOOP, theBlendTime, 0.0f);
    }
    else if (mInPool && mZombieHeight != ZombieHeight::HEIGHT_IN_TO_POOL && mZombieHeight != ZombieHeight::HEIGHT_OUT_OF_POOL && aBodyReanim->TrackExists("anim_swim"))
    {
        PlayZombieReanim("anim_swim", ReanimLoopType::REANIM_LOOP, theBlendTime, 0.0f);
    }
    else if ((mZombieType == ZombieType::ZOMBIE_NORMAL || mZombieType == ZombieType::ZOMBIE_TRAFFIC_CONE || mZombieType == ZombieType::ZOMBIE_PAIL) && mBoard->mDanceMode)
    {
        PlayZombieReanim("anim_dance", ReanimLoopType::REANIM_LOOP, theBlendTime, 0.0f);
    }
    else
    {
        int aWalkAnimVariant = Rand(2);
        if (mZombieType == ZombieType::ZOMBIE_PEA_HEAD)
        {
            aWalkAnimVariant = 0;
        }
        if (mZombieType == ZombieType::ZOMBIE_FLAG)
        {
            aWalkAnimVariant = 0;
        }

        if (aWalkAnimVariant == 0 && aBodyReanim->TrackExists("anim_walk2"))
        {
            PlayZombieReanim("anim_walk2", ReanimLoopType::REANIM_LOOP, theBlendTime, 0.0f);
        }
        else if (aBodyReanim->TrackExists("anim_walk"))
        {
            PlayZombieReanim("anim_walk", ReanimLoopType::REANIM_LOOP, theBlendTime, 0.0f);
        }
    }
}




//0x52F440
void Zombie::StopEating()
{
    if (!mIsEating)
        return;




    mIsEating = false;
    Reanimation* aBodyReanim = mApp->ReanimationTryToGet(mBodyReanimID);

    if (mZombiePhase == ZombiePhase::PHASE_DIGGER_TUNNELING)
        return;




    if (aBodyReanim)
    {
        if (mZombieType != ZombieType::ZOMBIE_SNORKEL)
        {
            StartWalkAnim(20);
        }
    }

    if (mShieldType == ShieldType::SHIELDTYPE_DOOR)
    {
        ShowDoorArms(true);
    }

    UpdateAnimSpeed();
}

void Zombie::CheckIfPreyCaught()  //0x52F4C0
{
    if (mZombieType == ZombieType::ZOMBIE_BUNGEE ||
        mZombieType == ZombieType::ZOMBIE_GARGANTUAR ||
        mZombieType == ZombieType::ZOMBIE_REDEYE_GARGANTUAR ||
        mZombieType == ZombieType::ZOMBIE_ZAMBONI ||
        mZombieType == ZombieType::ZOMBIE_CATAPULT ||
        mZombieType == ZombieType::ZOMBIE_BOSS || 
        IsBouncingPogo() || 
        IsBobsledTeamWithSled() ||
        mZombiePhase == ZombiePhase::PHASE_POLEVAULTER_IN_VAULT ||
        mZombiePhase == ZombiePhase::PHASE_POLEVAULTER_PRE_VAULT || 
        mZombiePhase == ZombiePhase::PHASE_NEWSPAPER_MADDENING || 
        mZombiePhase == ZombiePhase::PHASE_DIGGER_RISING || 
        mZombiePhase == ZombiePhase::PHASE_DIGGER_TUNNELING_PAUSE_WITHOUT_AXE || 
        mZombiePhase == ZombiePhase::PHASE_DIGGER_RISE_WITHOUT_AXE || 
        mZombiePhase == ZombiePhase::PHASE_DIGGER_STUNNED || 
        mZombiePhase == ZombiePhase::PHASE_RISING_FROM_GRAVE || 
        mZombiePhase == ZombiePhase::PHASE_IMP_GETTING_THROWN || 
        mZombiePhase == ZombiePhase::PHASE_IMP_LANDING || 
        mZombiePhase == ZombiePhase::PHASE_DANCER_RISING || 
        mZombiePhase == ZombiePhase::PHASE_DANCER_SNAPPING_FINGERS || 
        mZombiePhase == ZombiePhase::PHASE_DANCER_SNAPPING_FINGERS_WITH_LIGHT || 
        mZombiePhase == ZombiePhase::PHASE_DANCER_SNAPPING_FINGERS_HOLD || 
        mZombiePhase == ZombiePhase::PHASE_DOLPHIN_WALKING || 
        mZombiePhase == ZombiePhase::PHASE_DOLPHIN_WALKING_WITHOUT_DOLPHIN || 
        mZombiePhase == ZombiePhase::PHASE_DOLPHIN_INTO_POOL || 
        mZombiePhase == ZombiePhase::PHASE_DOLPHIN_RIDING || 
        mZombiePhase == ZombiePhase::PHASE_DOLPHIN_IN_JUMP || 
        mZombiePhase == ZombiePhase::PHASE_SNORKEL_INTO_POOL || 
        mZombiePhase == ZombiePhase::PHASE_SNORKEL_WALKING || 
        mZombiePhase == ZombiePhase::PHASE_LADDER_PLACING || 
        mZombieHeight == ZombieHeight::HEIGHT_GETTING_BUNGEE_DROPPED || 
        mZombieHeight == ZombieHeight::HEIGHT_UP_LADDER || 
        mZombieHeight == ZombieHeight::HEIGHT_IN_TO_POOL || 
        mZombieHeight == ZombieHeight::HEIGHT_OUT_OF_POOL || 
        IsTangleKelpTarget() || 
        mZombieHeight == ZombieHeight::HEIGHT_FALLING || 
        !mHasHead || 
        IsFlying())
        return;
    
    int aTicksBetweenEats = TICKS_BETWEEN_EATS;
    if (mChilledCounter > 0)
    {
        aTicksBetweenEats *= 2;
    }
    if (mZombieAge % aTicksBetweenEats != 0)
    {
        return;
    }

    Zombie* aZombie = FindZombieTarget();
    if (aZombie)
    {
        EatZombie(aZombie);
        return;
    }

    if (!mMindControlled)
    {
        Plant* aPlant = FindPlantTarget(ZombieAttackType::ATTACKTYPE_CHEW);
        if (aPlant)
        {
            EatPlant(aPlant);
            return;
        }
    }
    
    if (mApp->IsIZombieLevel() && mBoard->mChallenge->IZombieEatBrain(this))
    {
        return;
    }

    if (mIsEating)
    {
        StopEating();
    }
}
























//0x52F6D0
void Zombie::PoolSplash(bool theInToPoolSound)
{


    float aOffsetX = 23.0f;
    float aOffsetY = 78.0f;

    if (mZombiePhase == ZombiePhase::PHASE_SNORKEL_WALKING_IN_POOL)
    {
        aOffsetX -= 37.0f;
        aOffsetY -= 8.0f;  // [1051] 原版是 70（78 - 8），原为 -= -8.0f
    }

    Reanimation* aSplashReanim = mApp->AddReanimation(mX + aOffsetX, mY + aOffsetY, mRenderOrder + 1, ReanimationType::REANIM_SPLASH);
    aSplashReanim->OverrideScale(0.8f, 0.8f);

    mApp->AddTodParticle(mX + aOffsetX + 37.0f, mY + aOffsetY + 42.0f, mRenderOrder + 1, ParticleEffect::PARTICLE_PLANTING_POOL);

    if (theInToPoolSound)
    {
        mApp->PlayFoley(FoleyType::FOLEY_ZOMBIESPLASH);
    }
    else
    {
        mApp->PlayFoley(FoleyType::FOLEY_PLANT_WATER);
    }
}

void Zombie::CheckForPool()  //0x52F870
{
    if (!ZombieTypeCanGoInPool(mZombieType))
    {
        return;
    }

    if (IsFlying())
    {
        return;
    }



    if (mZombieType == ZombieType::ZOMBIE_DOLPHIN_RIDER || mZombieType == ZombieType::ZOMBIE_SNORKEL)
    {
        return;
    }


    if (mZombieHeight == ZombieHeight::HEIGHT_IN_TO_POOL || mZombieHeight == ZombieHeight::HEIGHT_OUT_OF_POOL)
    {
        return;
    }

    int aGridX1 = mBoard->PixelToGridX(mX + 75, mY);  // [1051] 原版 52F904 mov byte ptr [esp+14h],0 先存 false；前两个条件成立就 52F93A mov cl,1，第三个（52F934 cmp ebx,2A8h）不成立时 52F93E mov cl,[esp+14h] 取回 false：先设 false 再改写。测试版第 8231、8233 行也是这样
    int aGridX2 = mBoard->PixelToGridX(mX + 45, mY);
    bool aIsPoolSquare = false;
    if (mBoard->IsPoolSquare(aGridX1, mRow) &&
        mBoard->IsPoolSquare(aGridX2, mRow) &&


        mX < 680)

        aIsPoolSquare = true;


    if (!mInPool && aIsPoolSquare)
    {
        if (mBoard->mIceTrapCounter > 0)
        {
            mIceTrapCounter = mBoard->mIceTrapCounter;

            ApplyChill(true);
        }
        else
        {
            mZombieHeight = ZombieHeight::HEIGHT_IN_TO_POOL;
            mInPool = true;
            PoolSplash(true);
        }
    }










    else if (mInPool && !aIsPoolSquare)
    {
        mZombieHeight = ZombieHeight::HEIGHT_OUT_OF_POOL;
        StartWalkAnim(0);


        PoolSplash(false);
    }





















}

bool Zombie::IsOnHighGround()  //0x52F9C0
{
    if (!IsOnBoard())  // [1051] 原为 return A && B; 一句。原版不在场上时独立返回（0x52F9D2 xor al,al; pop ebp; ret 4），最后一个比较是 cmp; sete al（0x52FA0C）

        return false;


    int aGridX = mBoard->PixelToGridXKeepOnBoard(mX + 75, mY);




    if (mBoard->mGridSquareType[aGridX][mRow] == GridSquareType::GRIDSQUARE_HIGH_GROUND)
        return true;
    return false;



}

void Zombie::CheckForHighGround()  //0x52FA20
{
    if (mZombieHeight != ZombieHeight::HEIGHT_ZOMBIE_NORMAL)
    {
        return;
    }

    if (mZombieType == ZombieType::ZOMBIE_BUNGEE)
    {
        return;
    }

    bool aIsHighGround = IsOnHighGround();

    if (!mOnHighGround && aIsHighGround)
    {
        mZombieHeight = ZombieHeight::HEIGHT_UP_TO_HIGH_GROUND;
        mOnHighGround = true;
    }
    else if (mOnHighGround && !aIsHighGround)
    {
        mZombieHeight = ZombieHeight::HEIGHT_DOWN_OFF_HIGH_GROUND;
    }

}

void Zombie::StartMindControlled()  //0x52FA60
{
    mApp->PlaySample(SOUND_MINDCONTROLLED);
    mMindControlled = true;
    mLastPortalX = -1;

    if (mZombieType == ZombieType::ZOMBIE_DANCER)
    {
        for (int i = 0; i < NUM_BACKUP_DANCERS; i++)
        {
            mFollowerZombieID[i] = ZombieID::ZOMBIEID_NULL;
        }
        return;  // 原为 if／else if／else 一串、前两支没有 return：测试版 51EEE0 最后一句（8387）之后只有一行就是函数的 }（8389），没有 else 区块的 } 那一行
    }





    if (mZombieType == ZombieType::ZOMBIE_BACKUP_DANCER)
    {
        Zombie* aLeader = mBoard->ZombieTryToGet(mRelatedZombieID);

        if (aLeader)
        {
            ZombieID aId = mBoard->ZombieGetID(this);
            for (int i = 0; i < NUM_BACKUP_DANCERS; i++)
            {
                if (aLeader->mFollowerZombieID[i] == aId)
                {
                    aLeader->mFollowerZombieID[i] = ZombieID::ZOMBIEID_NULL;
                    break;
                }
            }
        }




        mRelatedZombieID = ZombieID::ZOMBIEID_NULL;
        return;
    }

    Zombie* aZombie = mBoard->ZombieTryToGet(mRelatedZombieID);

    if (aZombie)
    {

        aZombie->mRelatedZombieID = ZombieID::ZOMBIEID_NULL;
        mRelatedZombieID = ZombieID::ZOMBIEID_NULL;
    }
}

void Zombie::EatPlant(Plant* thePlant)  //0x52FB40
{
    if (mZombiePhase == ZombiePhase::PHASE_DANCER_DANCING_IN)
    {
        mPhaseCounter = 1;
        return;
    }

    if (mYuckyFace)
        return;

    if (mBoard->GetLadderAt(thePlant->mPlantCol, thePlant->mRow) && mZombieType != ZombieType::ZOMBIE_DIGGER)  // 矿工僵尸无视梯子
    {
        StopEating();

        if (mZombieHeight == ZombieHeight::HEIGHT_ZOMBIE_NORMAL && mUseLadderCol != thePlant->mPlantCol)
        {
            mZombieHeight = ZombieHeight::HEIGHT_UP_LADDER;
            mUseLadderCol = thePlant->mPlantCol;
        }

        return;
    }

    StartEating();
    if (thePlant->mSeedType == SeedType::SEED_JALAPENO || 
        thePlant->mSeedType == SeedType::SEED_CHERRYBOMB || 
        thePlant->mSeedType == SeedType::SEED_DOOMSHROOM ||
        thePlant->mSeedType == SeedType::SEED_ICESHROOM || 
        thePlant->mSeedType == SeedType::SEED_HYPNOSHROOM || 
        thePlant->mState == PlantState::STATE_FLOWERPOT_INVULNERABLE ||
        thePlant->mState == PlantState::STATE_LILYPAD_INVULNERABLE || 
        thePlant->mState == PlantState::STATE_SQUASH_LOOK || 
        thePlant->mState == PlantState::STATE_SQUASH_PRE_LAUNCH)
    {
        if (!thePlant->mIsAsleep)
        {
            return;
        }
    }
    if (thePlant->mSeedType == SeedType::SEED_POTATOMINE && thePlant->mState != PlantState::STATE_NOTREADY)
    {
        return;
    }

    bool triggered = false;
    if (thePlant->mSeedType == SeedType::SEED_BLOVER)
    {
        triggered = true;
    }
    if (thePlant->mSeedType == SeedType::SEED_ICESHROOM  && !thePlant->mIsAsleep)
    {
        triggered = true;
    }
    if (triggered)
    {
        thePlant->DoSpecial();
        return;
    }

    if (mChilledCounter > 0 && mZombieAge % 2 == 1)
        return;

    if (mApp->IsIZombieLevel() && thePlant->mSeedType == SeedType::SEED_SUNFLOWER)
    {
        int aStageBeforeChew = thePlant->mPlantHealth / 40;
        int aStageAfterChew = (thePlant->mPlantHealth - DAMAGE_PER_EAT) / 40;
        if (aStageAfterChew < aStageBeforeChew || thePlant->mPlantHealth - DAMAGE_PER_EAT <= 0)  // 若本次啃食令植物血量下降了至少 1 个阶段
        {
            mBoard->AddCoin(thePlant->mX, thePlant->mY, CoinType::COIN_SUN, CoinMotion::COIN_MOTION_FROM_PLANT);
        }
    }

    thePlant->mPlantHealth -= DAMAGE_PER_EAT;
    thePlant->mRecentlyEatenCountdown = 50;
    if (mApp->IsIZombieLevel() && mJustGotShotCounter < -500)
    {
        if (thePlant->mSeedType == SeedType::SEED_WALLNUT || thePlant->mSeedType == SeedType::SEED_TALLNUT || thePlant->mSeedType == SeedType::SEED_PUMPKINSHELL)
        {
            thePlant->mPlantHealth -= DAMAGE_PER_EAT;
        }
    }

    if (thePlant->mPlantHealth <= 0)
    {
        mApp->PlaySample(SOUND_GULP);

        mBoard->mPlantsEaten++;
        thePlant->Die();
        mBoard->mChallenge->ZombieAtePlant(this, thePlant);

        if (mBoard->mLevel >= 2 && mBoard->mLevel <= 4 && mApp->IsFirstTimeAdventureMode())
        {
            if (thePlant->mPlantCol > 4 && mBoard->mPlants.mSize < 15 && thePlant->mSeedType == SeedType::SEED_PEASHOOTER)
            {
                mBoard->DisplayAdvice(_S("[ADVICE_PEASHOOTER_DIED]"), MessageStyle::MESSAGE_STYLE_HINT_TALL_FAST, AdviceType::ADVICE_PEASHOOTER_DIED);
            }
        }
    }
}































//0x52FE10
void Zombie::EatZombie(Zombie* theZombie)
{
    theZombie->TakeDamage(DAMAGE_PER_EAT, 9U);

    StartEating();

    if (theZombie->mBodyHealth <= 0)
    {
        mApp->PlaySample(SOUND_GULP);
    }
}

bool Zombie::TrySpawnLevelAward()  //0x52FE50
{
    // 原为一句 if (!IsOnBoard() || HasLevelAwardDropped() || mLevelComplete || mDroppedLoot)，下面的 else if 也是一句 ||。
    //        测试版 525040：8537 IsOnBoard、8542 HasLevelAwardDropped、8547 mDroppedLoot 各隔 5 行、jne 记在 8544／8549（各自的 return false）；
    //        8566 IsContinuousChallenge、8570 波数、8574 AreEnemyZombiesOnScreen 各隔 4 行（else if、{、return、}）。mLevelComplete 是 1051 才有的一句（测试版没有）
    if (!IsOnBoard())
    {
        return false;
    }

    if (mBoard->HasLevelAwardDropped())
    {
        return false;
    }

    if (mBoard->mLevelComplete)
    {
        return false;
    }

    if (mDroppedLoot)
    {
        return false;
    }

    if (mApp->IsFinalBossLevel())
    {
        if (mZombieType != ZombieType::ZOMBIE_BOSS)
        {
            return false;
        }
    }
    else if (mApp->IsScaryPotterLevel())
    {
        if (!mBoard->mChallenge->ScaryPotterIsCompleted())
        {
            return false;
        }
    }
    else if (mApp->IsContinuousChallenge())
    {
        return false;
    }
    else if (mBoard->mCurrentWave < mBoard->mNumWaves)
    {
        return false;
    }
    else if (mBoard->AreEnemyZombiesOnScreen())
    {
        return false;
    }

    if (mApp->IsWhackAZombieLevel() && mBoard->mZombieCountDown > 0)
    {
        return false;
    }

    mBoard->mLevelAwardSpawned = true;
    mApp->mBoardResult = BoardResult::BOARDRESULT_WON;

    Rect aZombieRect = GetZombieRect();
    int aCenterX = aZombieRect.mX + aZombieRect.mWidth / 2;
    int aCenterY = aZombieRect.mY + aZombieRect.mHeight / 2;

    if (!mBoard->IsSurvivalStageWithRepick())
    {
        mBoard->RemoveAllZombies();
    }

    CoinType aCoinType;
    if (mApp->IsScaryPotterLevel() && !mBoard->IsFinalScaryPotterStage())
    {
        aCoinType = CoinType::COIN_NONE;
        mBoard->mChallenge->PuzzlePhaseComplete(mBoard->PixelToGridXKeepOnBoard(mPosX + 75, mPosY), mRow);
    }
    else if (mApp->IsAdventureMode() && mBoard->mLevel <= 50)
    {
        if (mBoard->mLevel == 9 || mBoard->mLevel == 19 || mBoard->mLevel == 29 || mBoard->mLevel == 39 || mBoard->mLevel == 49)
        {
            aCoinType = CoinType::COIN_NOTE;
        }
        else if (mBoard->mLevel == 50)
        {
            aCoinType = mApp->HasFinishedAdventure() ? CoinType::COIN_AWARD_MONEY_BAG : CoinType::COIN_AWARD_SILVER_SUNFLOWER;
        }
        else if (mApp->HasFinishedAdventure())
        {
            aCoinType = CoinType::COIN_AWARD_MONEY_BAG;
        }
        else if (mBoard->mLevel == 4)
        {
            aCoinType = CoinType::COIN_SHOVEL;
        }
        else if (mBoard->mLevel == 14)
        {
            aCoinType = CoinType::COIN_ALMANAC;
        }
        else if (mBoard->mLevel == 24)
        {
            aCoinType = CoinType::COIN_CARKEYS;
        }
        else if (mBoard->mLevel == 34)
        {
            aCoinType = CoinType::COIN_TACO;
        }
        else if (mBoard->mLevel == 44)
        {
            aCoinType = CoinType::COIN_WATERING_CAN;
        }
        else
        {
            aCoinType = CoinType::COIN_FINAL_SEED_PACKET;
        }
    }
    else if (mBoard->IsSurvivalStageWithRepick())
    {
        aCoinType = CoinType::COIN_NONE;
        mBoard->FadeOutLevel();
    }
    else if (mBoard->IsLastStandStageWithRepick())
    {
        aCoinType = CoinType::COIN_NONE;

        mBoard->FadeOutLevel();
        mApp->PlayFoley(FoleyType::FOLEY_SPAWN_SUN);
        for (int i = 0; i < 10; i++)
        {
            mBoard->AddCoin(aCenterX + i * 5, aCenterY, CoinType::COIN_SUN, CoinMotion::COIN_MOTION_COIN);
        }
    }
    else if (!mApp->IsAdventureMode())
    {
        if (mApp->HasBeatenChallenge(mApp->mGameMode))
        {
            aCoinType = CoinType::COIN_AWARD_MONEY_BAG;
        }
        else if (mApp->TrophiesNeedForGoldSunflower() == 1)
        {
            aCoinType = CoinType::COIN_AWARD_GOLD_SUNFLOWER;
        }
        else
        {
            aCoinType = CoinType::COIN_TROPHY;
        }
    }
    else
    {
        aCoinType = CoinType::COIN_AWARD_MONEY_BAG;
    }

    CoinMotion aCoinMotion = CoinMotion::COIN_MOTION_COIN;
    if (mZombieType == ZombieType::ZOMBIE_BOSS)
    {
        aCoinMotion = CoinMotion::COIN_MOTION_FROM_BOSS;
    }

    if (aCoinType != CoinType::COIN_NONE)
    {
        mApp->PlayFoley(FoleyType::FOLEY_SPAWN_SUN);
        mBoard->AddCoin(aCenterX, aCenterY, aCoinType, aCoinMotion);
    }

    mDroppedLoot = true;
    return true;
}


//0x530170
void Zombie::DropLoot()
{
    if (!IsOnBoard())
        return;




    AlmanacPlayerDefeatedZombie(mZombieType);

    if (mZombieType == ZombieType::ZOMBIE_YETI)
    {
        mBoard->mKilledYeti = true;
    }

    TrySpawnLevelAward();

    if (mDroppedLoot)
    {
        return;
    }

    if (mBoard->HasLevelAwardDropped())
    {
        return;
    }


    if (!mBoard->CanDropLoot())
    {
        return;
    }


    mDroppedLoot = true;
    int aZombieValue = GetZombieDefinition(mZombieType).mZombieValue;


    if (mApp->IsLittleTroubleLevel())
    {
        if (Rand(4) != 0)
        {
            return;
        }
    }



    if (mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_ZOMBIQUARIUM || mApp->IsIZombieLevel())
    {
        return;
    }

    Rect aZombieRect = GetZombieRect();
    int aCenterX = aZombieRect.mX + aZombieRect.mWidth / 2;
    int aCenterY = aZombieRect.mY + aZombieRect.mHeight / 4;

    if (mZombieType == ZombieType::ZOMBIE_YETI)
    {
        mApp->PlayFoley(FoleyType::FOLEY_SPAWN_SUN);
        mBoard->AddCoin(aCenterX - 20, aCenterY, CoinType::COIN_DIAMOND, CoinMotion::COIN_MOTION_COIN);
        mBoard->AddCoin(aCenterX - 30, aCenterY, CoinType::COIN_DIAMOND, CoinMotion::COIN_MOTION_COIN);
        mBoard->AddCoin(aCenterX - 40, aCenterY, CoinType::COIN_DIAMOND, CoinMotion::COIN_MOTION_COIN);
        mBoard->AddCoin(aCenterX - 50, aCenterY, CoinType::COIN_DIAMOND, CoinMotion::COIN_MOTION_COIN);
    }
    else
    {
        mBoard->DropLootPiece(aCenterX, aCenterY, aZombieValue);
    }
}

void Zombie::DieWithLoot()  //0x5302F0
{
    DieNoLoot();
    DropLoot();
}

void Zombie::BobsledDie()  //0x530310
{
    if (!IsBobsledTeamWithSled())
    {
        return;
    }

    if (!IsOnBoard())
    {
        return;
    }


    Zombie* aLeaderZombie;
    if (mRelatedZombieID == ZombieID::ZOMBIEID_NULL)
    {
        aLeaderZombie = this;
    }
    else
    {
        aLeaderZombie = mBoard->ZombieGet(mRelatedZombieID);
    }

    if (!aLeaderZombie->mDead)
    {
        aLeaderZombie->DieNoLoot();
    }

    for (int i = 0; i < NUM_BOBSLED_FOLLOWERS; i++)
    {
        Zombie* aZombie = mBoard->ZombieGet(aLeaderZombie->mFollowerZombieID[i]);

        if (!aZombie->mDead)
        {
            aZombie->DieNoLoot();
        }
    }
}

void Zombie::BobsledBurn()  //0x5303A0
{
    if (!IsBobsledTeamWithSled())
        return;




    Zombie* aLeaderZombie;
    if (mRelatedZombieID == ZombieID::ZOMBIEID_NULL)
    {
        aLeaderZombie = this;
    }
    else
    {
        aLeaderZombie = mBoard->ZombieGet(mRelatedZombieID);
    }

    aLeaderZombie->ApplyBurn();
    for (int i = 0; i < NUM_BOBSLED_FOLLOWERS; i++)
    {

        Zombie* aZombie = mBoard->ZombieGet(aLeaderZombie->mFollowerZombieID[i]);
        aZombie->ApplyBurn();  // [1051] 原为 DieNoLoot()
    }
}

void Zombie::BungeeDropPlant()  //0x530410
{
    if (mZombiePhase == ZombiePhase::PHASE_BUNGEE_GRABBING)
    {
        Plant* aPlant = mBoard->mPlants.DataArrayTryToGet(mTargetPlantID);
        if (aPlant)
        {
            if (aPlant->mOnBungeeState == PlantOnBungeeState::GETTING_GRABBED_BY_BUNGEE)
            {
                aPlant->mOnBungeeState = PlantOnBungeeState::NOT_ON_BUNGEE;
            }
            else if (aPlant->mOnBungeeState == PlantOnBungeeState::RISING_WITH_BUNGEE)
            {
                aPlant->Die();
            }

            mTargetPlantID = PlantID::PLANTID_NULL;
        }
    }
}
void Zombie::BungeeDie()  //0x530480
{
    BungeeDropPlant();

    // [1051] 上游多一个 if (mBoard) 的判断。原版 530488～5304A1 直接取 mBoard+0ACh、只判断 mTargetPlantID
    Plant* aPlant = mBoard->mPlants.DataArrayTryToGet((unsigned int)mTargetPlantID);
    if (aPlant)
    {
        mBoard->mPlantsEaten++;
        aPlant->Die();
    }

    Zombie* aZombie = mBoard->ZombieTryToGet(mRelatedZombieID);
    if (aZombie && !aZombie->mDead)
    {
        aZombie->DieNoLoot();
    }
}

//0x530510
void Zombie::DieNoLoot()
{
    StopZombieSound();
    AttachmentDie(mAttachmentID);
    mApp->RemoveReanimation(mBodyReanimID);
    mApp->RemoveReanimation(mMoweredReanimID);
    mApp->RemoveReanimation(mSpecialHeadReanimID);
    mDead = true;
    TrySpawnLevelAward();

    if (mZombieType == ZombieType::ZOMBIE_BOBSLED)
    {
        BobsledDie();
    }

    if (mZombieType == ZombieType::ZOMBIE_BUNGEE)
    {
        BungeeDie();
    }

    if (mZombieType == ZombieType::ZOMBIE_BOSS)
    {
        BossDie();
    }
}

//0x530640
void Zombie::PlayZombieAppearSound()
{
    if (mZombieType == ZombieType::ZOMBIE_DOLPHIN_RIDER)
    {
        mApp->PlayFoley(FoleyType::FOLEY_DOLPHIN_APPEARS);
    }
    else if (mZombieType == ZombieType::ZOMBIE_BALLOON)
    {
        mApp->PlayFoley(FoleyType::FOLEY_BALLOONINFLATE);
    }
    else if (mZombieType == ZombieType::ZOMBIE_ZAMBONI)
    {
        mApp->PlayFoley(FoleyType::FOLEY_ZAMBONI);
    }
}



//0x530770
void Zombie::StartZombieSound()
{
    if (mPlayingSong)
        return;



    if (mZombiePhase == ZombiePhase::PHASE_JACK_IN_THE_BOX_RUNNING && mHasHead)
    {
        mApp->PlayFoley(FoleyType::FOLEY_JACKINTHEBOX);
        mPlayingSong = true;
    }
    else if (mZombiePhase == ZombiePhase::PHASE_DIGGER_TUNNELING)
    {
        mApp->PlayFoley(FoleyType::FOLEY_DIGGER);
        mPlayingSong = true;
    }
}

void Zombie::StopZombieSound()  //0x530850
{
    if (mZombieType == ZombieType::ZOMBIE_DANCER || mZombieType == ZombieType::ZOMBIE_BACKUP_DANCER)
    {
        if (mApp->mBoard)  // 说明见档尾（Zombie::StopZombieSound）
        {
            bool aStopSound = true;
            for (Zombie* aZombie = NULL; mApp->mBoard->IterateZombies(aZombie); )  // 原为一句 if (头 && !死 && 在场上 && (种类)) { … }。测试版 521F10：前三个条件记在 8962、种类的判断另记在 8967（两句；多行的条件，编译器记在最后一行），中间 8963～8966 正好放 {、continue;、}、空行；for 在 8958、{ 在 8959
            {
                if (!aZombie->mHasHead ||
                    aZombie->IsDeadOrDying() ||
                    !aZombie->IsOnBoard())
                {
                    continue;
                }

                if (aZombie->mZombieType == ZombieType::ZOMBIE_DANCER || aZombie->mZombieType == ZombieType::ZOMBIE_BACKUP_DANCER)
                {
                    aStopSound = false;
                    break;
                }
            }



            if (aStopSound)
            {
                mApp->mSoundSystem->StopFoley(FoleyType::FOLEY_DANCER);
            }
        }
        else
        {
            mApp->mSoundSystem->StopFoley(FoleyType::FOLEY_DANCER);
        }
    }

    // 原为 if (mPlayingSong) { mPlayingSong = false; if … else if … } 包一层。测试版 521F10：8988 判断（je 到 ret）、8995 种类、
    if (!mPlayingSong)  //        9001 最后一个 StopFoley 之后只有一个 }（9002）就是函数的 }（9003）：提早 return，后面在函数层级
    {
        return;
    }

    mPlayingSong = false;

    if (mZombieType == ZombieType::ZOMBIE_JACK_IN_THE_BOX)
    {
        mApp->mSoundSystem->StopFoley(FoleyType::FOLEY_JACKINTHEBOX);
    }
    else if (mZombieType == ZombieType::ZOMBIE_DIGGER)
    {
        mApp->mSoundSystem->StopFoley(FoleyType::FOLEY_DIGGER);
    }
}

void Zombie::ApplyChill(bool theIsIceTrap)  //0x530950
{
    if (!CanBeChilled())
        return;



    if (mChilledCounter == 0)
    {
        mApp->PlayFoley(FoleyType::FOLEY_FROZEN);
    }


    int aChillTime = 1000;
    if (theIsIceTrap)
    {
        aChillTime = 2000;
    }


    mChilledCounter = max(aChillTime, mChilledCounter);

    UpdateAnimSpeed();
}

int Zombie::TakeFlyingDamage(int theDamage, unsigned int theDamageFlags)
{
    if (!TestBit(theDamageFlags, (int)DamageFlags::DAMAGE_DOESNT_CAUSE_FLASH))
    {
        mJustGotShotCounter = 25;
    }

    int aDamageActual = min(mFlyingHealth, theDamage);
    int aDamageRemaining = theDamage - aDamageActual;
    mFlyingHealth -= aDamageActual;

    if (mFlyingHealth == 0)
    {
        LandFlyer(theDamageFlags);
    }

    return aDamageRemaining;
}

void Zombie::DropShield(unsigned int theDamageFlags)  //0x530A00
{
    if (mShieldType == ShieldType::SHIELDTYPE_NONE)
        return;

    //ZombieDrawPosition aDrawPos;
    //GetDrawPos(aDrawPos);
    // [1051] 原为各支各写 mRenderOrder + 1。原版 530A1B mov ebx,[ebp+20h] / 530A1E add ebx,1 在判断类型之前
    //        aPosX／aPosY 各支各自宣告：原版门那一支在 [esp+20h]、[esp+24h]（530A3C、530A46），报纸那一支在 [esp+14h]、[esp+20h]（530ADC、530AE6），不是同一组变量
    // [1051] 原为各支各写 TodParticleSystem* aParticle = …; OverrideParticleScale(aParticle);。原版 530A24 mov [esp+20h],esi（esi＝0）先设 NULL，
    //        各支 530A76 jmp 530B8E、530B12 mov [esp+20h],eax 之后都到 530B92 共用的一份 OverrideScale（报纸那一支在 PlayFoley／AddAttachedReanim 之后）
    int aRenderOrder = mRenderOrder + 1;
    TodParticleSystem* aParticle = NULL;
    if (mShieldType == ShieldType::SHIELDTYPE_DOOR)
    {
        DetachShield();
        if (!TestBit(theDamageFlags, (int)DamageFlags::DAMAGE_DOESNT_LEAVE_BODY))
        {
            float aPosX, aPosY;
            GetTrackPosition("anim_screendoor", aPosX, aPosY);
            aParticle = mApp->AddTodParticle(aPosX, aPosY, aRenderOrder, ParticleEffect::PARTICLE_ZOMBIE_DOOR);
        }
    }
    else if (mShieldType == ShieldType::SHIELDTYPE_NEWSPAPER)
    {
        StopEating();
        if (mYuckyFace)
        {
            ShowYuckyFace(false);
            mYuckyFace = false;
            mYuckyFaceCounter = 0;
        }

        mZombiePhase = ZombiePhase::PHASE_NEWSPAPER_MADDENING;
        PlayZombieReanim("anim_gasp", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 10, 8.0f);
        DetachShield();

        if (!TestBit(theDamageFlags, (int)DamageFlags::DAMAGE_DOESNT_LEAVE_BODY))
        {
            float aPosX, aPosY;
            GetTrackPosition("Zombie_paper_paper", aPosX, aPosY);
            aParticle = mApp->AddTodParticle(aPosX, aPosY, aRenderOrder, ParticleEffect::PARTICLE_ZOMBIE_NEWSPAPER);
        }

        if (!TestBit(theDamageFlags, (int)DamageFlags::DAMAGE_DOESNT_LEAVE_BODY) && !TestBit(theDamageFlags, (int)DamageFlags::DAMAGE_BYPASSES_SHIELD))
        {
            mApp->PlayFoley(FoleyType::FOLEY_NEWSPAPER_RIP);
            AddAttachedReanim(-11, 0, ReanimationType::REANIM_ZOMBIE_SURPRISE);
        }
    }
    else if (mShieldType == ShieldType::SHIELDTYPE_LADDER)
    {
        DetachShield();
        if (!TestBit(theDamageFlags, (int)DamageFlags::DAMAGE_DOESNT_LEAVE_BODY))
        {
            float aPosX = mPosX + 31.0f;
            float aPosY = mPosY + 80.0f;
            aParticle = mApp->AddTodParticle(aPosX, aPosY, aRenderOrder, ParticleEffect::PARTICLE_ZOMBIE_LADDER);
        }
    }

    OverrideParticleScale(aParticle);
    mShieldType = ShieldType::SHIELDTYPE_NONE;
}





















//0x530BC0
int Zombie::TakeShieldDamage(int theDamage, unsigned int theDamageFlags)
{
    if (!TestBit(theDamageFlags, (int)DamageFlags::DAMAGE_DOESNT_CAUSE_FLASH))
    {
        mShieldJustGotShotCounter = 25;

        if (mJustGotShotCounter < 0)
        {

            mJustGotShotCounter = 0;
        }
    }


    if (!TestBit(theDamageFlags, (int)DamageFlags::DAMAGE_DOESNT_CAUSE_FLASH) && !TestBit(theDamageFlags, (int)DamageFlags::DAMAGE_HITS_SHIELD_AND_BODY))
    {
        mShieldRecoilCounter = 12;


        if (mShieldType == ShieldType::SHIELDTYPE_DOOR || mShieldType == ShieldType::SHIELDTYPE_LADDER)
        {
            mApp->PlayFoley(FoleyType::FOLEY_SHIELD_HIT);
        }
    }

    int aDamageIndexBeforeDamage = GetShieldDamageIndex();

    int aDamageActual = min(mShieldHealth, theDamage);
    int aDamageRemaining = theDamage - aDamageActual;
    mShieldHealth -= aDamageActual;












    if (mShieldHealth == 0)
    {
        DropShield(theDamageFlags);
        return aDamageRemaining;
    }

    int aDamageIndexAfterDamage = GetShieldDamageIndex();

    if (aDamageIndexBeforeDamage != aDamageIndexAfterDamage)  // [1051] 原为 aDamageIndexAfterDamage != aDamageIndexBeforeDamage；原版 530CEE cmp ebx,ebp（ebx 是受伤前的）
    {
        Reanimation* aBodyReanim = mApp->ReanimationTryToGet(mBodyReanimID);

        if (mShieldType == ShieldType::SHIELDTYPE_DOOR && aDamageIndexAfterDamage == 1)
        {
            TOD_ASSERT(aBodyReanim);
            aBodyReanim->SetImageOverride("anim_screendoor", IMAGE_REANIM_ZOMBIE_SCREENDOOR2);
        }
        else if (mShieldType == ShieldType::SHIELDTYPE_DOOR && aDamageIndexAfterDamage == 2)
        {
            TOD_ASSERT(aBodyReanim);
            aBodyReanim->SetImageOverride("anim_screendoor", IMAGE_REANIM_ZOMBIE_SCREENDOOR3);
        }












        else if (mShieldType == ShieldType::SHIELDTYPE_NEWSPAPER && aDamageIndexAfterDamage == 1)
        {
            TOD_ASSERT(aBodyReanim);
            aBodyReanim->SetImageOverride("Zombie_paper_paper", IMAGE_REANIM_ZOMBIE_PAPER_PAPER2);
        }
        else if (mShieldType == ShieldType::SHIELDTYPE_NEWSPAPER && aDamageIndexAfterDamage == 2)
        {
            TOD_ASSERT(aBodyReanim);
            aBodyReanim->SetImageOverride("Zombie_paper_paper", IMAGE_REANIM_ZOMBIE_PAPER_PAPER3);
        }
        else if (mShieldType == ShieldType::SHIELDTYPE_LADDER && aDamageIndexAfterDamage == 1)
        {
            TOD_ASSERT(aBodyReanim);
            aBodyReanim->SetImageOverride("Zombie_ladder_1", IMAGE_REANIM_ZOMBIE_LADDER_1_DAMAGE1);
        }
        else if (mShieldType == ShieldType::SHIELDTYPE_LADDER && aDamageIndexAfterDamage == 2)
        {
            TOD_ASSERT(aBodyReanim);
            aBodyReanim->SetImageOverride("Zombie_ladder_1", IMAGE_REANIM_ZOMBIE_LADDER_1_DAMAGE2);
        }
    }















    return aDamageRemaining;
}

void Zombie::DropHelm(unsigned int theDamageFlags)  //0x530E30
{
    if (mHelmType == HelmType::HELMTYPE_NONE)
        return;



    ZombieDrawPosition aDrawPos;
    GetDrawPos(aDrawPos);
    float aPosX = mPosX + aDrawPos.mImageOffsetX + aDrawPos.mHeadX + 14.0f;
    float aPosY = mPosY + aDrawPos.mImageOffsetY + aDrawPos.mHeadY + aDrawPos.mBodyY + 18.0f;
    ParticleEffect aEffect = ParticleEffect::PARTICLE_NONE;


    if (mHelmType == HelmType::HELMTYPE_TRAFFIC_CONE)
    {
        GetTrackPosition("anim_cone", aPosX, aPosY);
        ReanimShowPrefix("anim_cone", RENDER_GROUP_HIDDEN);
        ReanimShowPrefix("anim_hair", RENDER_GROUP_NORMAL);
        aEffect = ParticleEffect::PARTICLE_ZOMBIE_TRAFFIC_CONE;
    }
    else if (mHelmType == HelmType::HELMTYPE_PAIL)
    {
        GetTrackPosition("anim_bucket", aPosX, aPosY);
        ReanimShowPrefix("anim_bucket", RENDER_GROUP_HIDDEN);
        ReanimShowPrefix("anim_hair", RENDER_GROUP_NORMAL);
        aEffect = ParticleEffect::PARTICLE_ZOMBIE_PAIL;
    }
    else if (mHelmType == HelmType::HELMTYPE_FOOTBALL)
    {
        GetTrackPosition("zombie_football_helmet", aPosX, aPosY);
        ReanimShowPrefix("zombie_football_helmet", RENDER_GROUP_HIDDEN);
        ReanimShowPrefix("anim_hair", RENDER_GROUP_NORMAL);
        aEffect = ParticleEffect::PARTICLE_ZOMBIE_HELMET;
    }
    else if (mHelmType == HelmType::HELMTYPE_DIGGER)
    {
        GetTrackPosition("Zombie_digger_hardhat", aPosX, aPosY);
        ReanimShowTrack("Zombie_digger_hardhat", RENDER_GROUP_HIDDEN);
        aEffect = ParticleEffect::PARTICLE_ZOMBIE_HEADLIGHT;
    }
    else if (mHelmType == HelmType::HELMTYPE_BOBSLED && !TestBit(theDamageFlags, (int)DamageFlags::DAMAGE_DOESNT_LEAVE_BODY))
    {
        BobsledCrash();
    }

    if (!TestBit(theDamageFlags, (int)DamageFlags::DAMAGE_DOESNT_LEAVE_BODY) && aEffect != ParticleEffect::PARTICLE_NONE)
    {
        TodParticleSystem* aParticle = mApp->AddTodParticle(aPosX, aPosY, mRenderOrder + 1, aEffect);
        OverrideParticleScale(aParticle);
    }

    mHelmType = HelmType::HELMTYPE_NONE;
}

int Zombie::TakeHelmDamage(int theDamage, unsigned int theDamageFlags)  //0x530FE0
{
    if (!TestBit(theDamageFlags, (int)DamageFlags::DAMAGE_DOESNT_CAUSE_FLASH))
    {
        mJustGotShotCounter = 25;
    }

    int aDamageIndexBeforeDamage = GetHelmDamageIndex();

    int aDamageActual = min(mHelmHealth, theDamage);
    int aDamageRemaining = theDamage - aDamageActual;
    mHelmHealth -= aDamageActual;

    if (TestBit(theDamageFlags, (int)DamageFlags::DAMAGE_FREEZE))
    {
        ApplyChill(false);
    }

    if (mHelmHealth == 0)
    {
        DropHelm(theDamageFlags);
        return aDamageRemaining;
    }

    int aDamageIndexAfterDamage = GetHelmDamageIndex();

    if (aDamageIndexBeforeDamage != aDamageIndexAfterDamage)
    {
        Reanimation* aBodyReanim = mApp->ReanimationTryToGet(mBodyReanimID);

        if (mHelmType == HelmType::HELMTYPE_TRAFFIC_CONE && aDamageIndexAfterDamage == 1 && aBodyReanim)
        {
            aBodyReanim->SetImageOverride("anim_cone", IMAGE_REANIM_ZOMBIE_CONE2);
        }
        else if (mHelmType == HelmType::HELMTYPE_TRAFFIC_CONE && aDamageIndexAfterDamage == 2 && aBodyReanim)
        {
            aBodyReanim->SetImageOverride("anim_cone", IMAGE_REANIM_ZOMBIE_CONE3);
        }
        else if (mHelmType == HelmType::HELMTYPE_PAIL && aDamageIndexAfterDamage == 1)
        {
            aBodyReanim->SetImageOverride("anim_bucket", IMAGE_REANIM_ZOMBIE_BUCKET2);
        }
        else if (mHelmType == HelmType::HELMTYPE_PAIL && aDamageIndexAfterDamage == 2)
        {
            TOD_ASSERT(aBodyReanim);
            aBodyReanim->SetImageOverride("anim_bucket", IMAGE_REANIM_ZOMBIE_BUCKET3);
        }
        else if (mHelmType == HelmType::HELMTYPE_DIGGER && aDamageIndexAfterDamage == 1)
        {
            TOD_ASSERT(aBodyReanim);
            aBodyReanim->SetImageOverride("Zombie_digger_hardhat", IMAGE_REANIM_ZOMBIE_DIGGER_HARDHAT2);
        }
        else if (mHelmType == HelmType::HELMTYPE_DIGGER && aDamageIndexAfterDamage == 2)
        {
            TOD_ASSERT(aBodyReanim);
            aBodyReanim->SetImageOverride("Zombie_digger_hardhat", IMAGE_REANIM_ZOMBIE_DIGGER_HARDHAT3);
        }
        else if (mHelmType == HelmType::HELMTYPE_FOOTBALL && aDamageIndexAfterDamage == 1)
        {
            TOD_ASSERT(aBodyReanim);
            aBodyReanim->SetImageOverride("zombie_football_helmet", IMAGE_REANIM_ZOMBIE_FOOTBALL_HELMET2);
        }
        else if (mHelmType == HelmType::HELMTYPE_FOOTBALL && aDamageIndexAfterDamage == 2)
        {
            TOD_ASSERT(aBodyReanim);
            aBodyReanim->SetImageOverride("zombie_football_helmet", IMAGE_REANIM_ZOMBIE_FOOTBALL_HELMET3);
        }
        else if (mHelmType == HelmType::HELMTYPE_WALLNUT && aDamageIndexAfterDamage == 1)
        {
            Reanimation* aHeadReanim = mApp->ReanimationGet(mSpecialHeadReanimID);
            aHeadReanim->SetImageOverride("anim_face", IMAGE_REANIM_WALLNUT_CRACKED1);
        }
        else if (mHelmType == HelmType::HELMTYPE_WALLNUT && aDamageIndexAfterDamage == 2)
        {
            Reanimation* aHeadReanim = mApp->ReanimationGet(mSpecialHeadReanimID);
            aHeadReanim->SetImageOverride("anim_face", IMAGE_REANIM_WALLNUT_CRACKED2);
        }
        else if (mHelmType == HelmType::HELMTYPE_TALLNUT && aDamageIndexAfterDamage == 1)
        {
            Reanimation* aHeadReanim = mApp->ReanimationGet(mSpecialHeadReanimID);
            aHeadReanim->SetImageOverride("anim_idle", IMAGE_REANIM_TALLNUT_CRACKED1);
        }
        else if (mHelmType == HelmType::HELMTYPE_TALLNUT && aDamageIndexAfterDamage == 2)
        {
            Reanimation* aHeadReanim = mApp->ReanimationGet(mSpecialHeadReanimID);
            aHeadReanim->SetImageOverride("anim_idle", IMAGE_REANIM_TALLNUT_CRACKED2);
        }
    }

    return aDamageRemaining;
}

void Zombie::TakeBodyDamage(int theDamage, unsigned int theDamageFlags)  //0x5312D0
{
    if (!TestBit(theDamageFlags, (int)DamageFlags::DAMAGE_DOESNT_CAUSE_FLASH))
    {
        mJustGotShotCounter = 25;
    }

    if (TestBit(theDamageFlags, (int)DamageFlags::DAMAGE_FREEZE))
    {
        ApplyChill(false);
    }

    int aBodyHealthOrigin = mBodyHealth;
    int aDamageIndexBeforeDamage = GetBodyDamageIndex();
    mBodyHealth -= theDamage;
    int aDamageIndexAfterDamage = GetBodyDamageIndex();
    if (mZombieType == ZombieType::ZOMBIE_ZAMBONI)
    {
        Reanimation* aBodyReanim = mApp->ReanimationGet(mBodyReanimID);
        if (!TestBit(theDamageFlags, (int)DamageFlags::DAMAGE_DOESNT_CAUSE_FLASH))
        {
            mApp->PlayFoley(FoleyType::FOLEY_SHIELD_HIT);
        }

        if (TestBit(theDamageFlags, (int)DamageFlags::DAMAGE_SPIKE))
        {
            aBodyReanim->SetImageOverride("Zombie_zamboni_1", IMAGE_REANIM_ZOMBIE_ZAMBONI_1_DAMAGE2);
            aBodyReanim->SetImageOverride("Zombie_zamboni_2", IMAGE_REANIM_ZOMBIE_ZAMBONI_2_DAMAGE2);
            ZamboniDeath(theDamageFlags);
        }
        else if (mBodyHealth <= 0)
        {
            ZamboniDeath(theDamageFlags);
        }
        else if (aDamageIndexBeforeDamage != aDamageIndexAfterDamage)
        {
            if (aDamageIndexAfterDamage == 1)
            {
                aBodyReanim->SetImageOverride("Zombie_zamboni_1", IMAGE_REANIM_ZOMBIE_ZAMBONI_1_DAMAGE1);
                aBodyReanim->SetImageOverride("Zombie_zamboni_2", IMAGE_REANIM_ZOMBIE_ZAMBONI_2_DAMAGE1);
            }
            else if (aDamageIndexAfterDamage == 2)
            {
                aBodyReanim->SetImageOverride("Zombie_zamboni_1", IMAGE_REANIM_ZOMBIE_ZAMBONI_1_DAMAGE2);
                aBodyReanim->SetImageOverride("Zombie_zamboni_2", IMAGE_REANIM_ZOMBIE_ZAMBONI_2_DAMAGE2);
                AddAttachedParticle(27, 72, ParticleEffect::PARTICLE_ZAMBONI_SMOKE);
            }
        }
    }
    else if (mZombieType == ZombieType::ZOMBIE_CATAPULT)
    {
        Reanimation* aBodyReanim = mApp->ReanimationGet(mBodyReanimID);
        if (TestBit(theDamageFlags, (int)DamageFlags::DAMAGE_SPIKE) || mBodyHealth <= 0)
        {
            aBodyReanim->SetImageOverride("Zombie_catapult_siding", IMAGE_REANIM_ZOMBIE_CATAPULT_SIDING_DAMAGE);
            CatapultDeath(theDamageFlags);
        }
        else if (aDamageIndexBeforeDamage != aDamageIndexAfterDamage)
        {
            if (aDamageIndexAfterDamage == 1)
            {
                aBodyReanim->SetImageOverride("Zombie_catapult_siding", IMAGE_REANIM_ZOMBIE_CATAPULT_SIDING_DAMAGE);
            }
            else if (aDamageIndexAfterDamage == 2)
            {
                AddAttachedParticle(47, 77, ParticleEffect::PARTICLE_ZAMBONI_SMOKE);
            }
        }
    }
    else if (mZombieType == ZombieType::ZOMBIE_GARGANTUAR || mZombieType == ZombieType::ZOMBIE_REDEYE_GARGANTUAR)
    {
        Reanimation* aBodyReanim = mApp->ReanimationGet(mBodyReanimID);
        if (aDamageIndexBeforeDamage != aDamageIndexAfterDamage)
        {
            if (aDamageIndexAfterDamage == 1)
            {
                aBodyReanim->SetImageOverride("Zombie_gargantua_body1", IMAGE_REANIM_ZOMBIE_GARGANTUAR_BODY1_2);
                aBodyReanim->SetImageOverride("Zombie_gargantuar_outerarm_lower", IMAGE_REANIM_ZOMBIE_GARGANTUAR_OUTERARM_LOWER2);
            }
            else if (aDamageIndexAfterDamage == 2)
            {
                aBodyReanim->SetImageOverride("Zombie_gargantua_body1", IMAGE_REANIM_ZOMBIE_GARGANTUAR_BODY1_3);
                aBodyReanim->SetImageOverride("Zombie_gargantuar_outerleg_foot", IMAGE_REANIM_ZOMBIE_GARGANTUAR_FOOT2);
                aBodyReanim->SetImageOverride("Zombie_gargantuar_outerarm_lower", IMAGE_REANIM_ZOMBIE_GARGANTUAR_OUTERARM_LOWER2);
                if (mZombieType == ZombieType::ZOMBIE_REDEYE_GARGANTUAR)
                {
                    aBodyReanim->SetImageOverride("anim_head1", IMAGE_REANIM_ZOMBIE_GARGANTUAR_HEAD2_REDEYE);
                }
                else
                {
                    aBodyReanim->SetImageOverride("anim_head1", IMAGE_REANIM_ZOMBIE_GARGANTUAR_HEAD2);
                }
            }
        }
    }
    else if (mZombieType == ZombieType::ZOMBIE_BOSS)
    {
        if (!TestBit(theDamageFlags, (int)DamageFlags::DAMAGE_DOESNT_CAUSE_FLASH))
        {
            mApp->PlayFoley(FoleyType::FOLEY_SHIELD_HIT);
        }

        Reanimation* aBodyReanim = mApp->ReanimationGet(mBodyReanimID);
        if (aDamageIndexBeforeDamage != aDamageIndexAfterDamage)
        {
            if (aDamageIndexAfterDamage == 1)
            {
                aBodyReanim->SetImageOverride("Boss_head", IMAGE_REANIM_ZOMBIE_BOSS_HEAD_DAMAGE1);
                aBodyReanim->SetImageOverride("Boss_jaw", IMAGE_REANIM_ZOMBIE_BOSS_JAW_DAMAGE1);
                aBodyReanim->SetImageOverride("Boss_outerarm_hand", IMAGE_REANIM_ZOMBIE_BOSS_OUTERARM_HAND_DAMAGE1);
                aBodyReanim->SetImageOverride("Boss_outerarm_thumb2", IMAGE_REANIM_ZOMBIE_BOSS_OUTERARM_THUMB_DAMAGE1);
                aBodyReanim->SetImageOverride("Boss_innerleg_foot", IMAGE_REANIM_ZOMBIE_BOSS_FOOT_DAMAGE1);
            }
            else if (aDamageIndexAfterDamage == 2)
            {
                aBodyReanim->SetImageOverride("Boss_head", IMAGE_REANIM_ZOMBIE_BOSS_HEAD_DAMAGE2);
                aBodyReanim->SetImageOverride("Boss_jaw", IMAGE_REANIM_ZOMBIE_BOSS_JAW_DAMAGE2);
                aBodyReanim->SetImageOverride("Boss_outerarm_hand", IMAGE_REANIM_ZOMBIE_BOSS_OUTERARM_HAND_DAMAGE2);
                aBodyReanim->SetImageOverride("Boss_outerarm_thumb2", IMAGE_REANIM_ZOMBIE_BOSS_OUTERARM_THUMB_DAMAGE2);
                aBodyReanim->SetImageOverride("Boss_outerleg_foot", IMAGE_REANIM_ZOMBIE_BOSS_FOOT_DAMAGE2);
                ApplyBossSmokeParticles(true);
            }
        }

        if (aBodyHealthOrigin >= mBodyMaxHealth / BOSS_FLASH_HEALTH_FRACTION && mBodyHealth < mBodyMaxHealth / BOSS_FLASH_HEALTH_FRACTION)
        {
            mApp->AddTodParticle(770.0f, 260.0f, RenderLayer::RENDER_LAYER_TOP, ParticleEffect::PARTICLE_BOSS_EXPLOSION);
            mApp->PlayFoley(FoleyType::FOLEY_BOSS_EXPLOSION_SMALL);
            ApplyBossSmokeParticles(true);
        }

        if (mBodyHealth <= 0)
        {
            mBodyHealth = 1;
        }
    }
    else
    {
        UpdateDamageStates(theDamageFlags);
    }

    if (mBodyHealth <= 0)
    {
        mBodyHealth = 0;
        PlayDeathAnim(theDamageFlags);
        DropLoot();
    }
}


//0x5317C0
void Zombie::TakeDamage(int theDamage, unsigned int theDamageFlags)
{

    if (mZombiePhase == ZombiePhase::PHASE_JACK_IN_THE_BOX_POPPING)
    {
        return;
    }

    if (IsDeadOrDying())
    {
        return;
    }

    int aDamageRemaining = theDamage;

    if (IsFlying())
    {
        aDamageRemaining = TakeFlyingDamage(aDamageRemaining, theDamageFlags);
    }



    if (aDamageRemaining > 0 && mShieldType != ShieldType::SHIELDTYPE_NONE && !TestBit(theDamageFlags, (int)DamageFlags::DAMAGE_BYPASSES_SHIELD))
    {
        aDamageRemaining = TakeShieldDamage(theDamage, theDamageFlags);  // [1051] 原版传进函数时的 theDamage

        if (TestBit(theDamageFlags, (int)DamageFlags::DAMAGE_HITS_SHIELD_AND_BODY))
        {
            aDamageRemaining = theDamage;
        }
    }

    if (aDamageRemaining > 0 && mHelmType != HelmType::HELMTYPE_NONE)
    {
        aDamageRemaining = TakeHelmDamage(theDamage, theDamageFlags);  // [1051]
    }

    if (aDamageRemaining > 0)
    {
        TakeBodyDamage(aDamageRemaining, theDamageFlags);
    }
}

void Zombie::SetRow(int theRow)
{
    TOD_ASSERT(theRow >= 0 && theRow < MAX_GRIDSIZEY);  // 原为 <=。测试版 Zombie::SetRow（与内联它的 PickBungeeZombieTarget）的条件字串是 theRow < MAX_GRIDSIZEY
    mRow = theRow;
    mRenderOrder = Board::MakeRenderOrder(RenderLayer::RENDER_LAYER_ZOMBIE, mRow, 4);
}

float Zombie::GetPosYBasedOnRow(int theRow)  //0x531880
{
    if (!IsOnBoard())
    {
        return 0.0f;
    }

    if (IsOnHighGround())
    {
        if (mAltitude < HIGH_GROUND_HEIGHT)
        {
            mZombieHeight = ZombieHeight::HEIGHT_UP_TO_HIGH_GROUND;
        }
        mOnHighGround = true;
    }

    float aPosY = mBoard->GetPosYBasedOnRow(mPosX + 40.0f, theRow) - 30.0f;

    if (mZombieType == ZombieType::ZOMBIE_BALLOON)
    {
        aPosY -= 30.0f;
    }

    if (mZombieType == ZombieType::ZOMBIE_POGO)  // [1051] 原为 else if。原版气球僵尸减完之后仍然接着比较 ZOMBIE_POGO（0x531902 jmp 0x531906; cmp esi,0x12）
    {
        aPosY -= 16.0f;
    }

    return aPosY;
}

Zombie::~Zombie()  //0x531930
{

    AttachmentDie(mAttachmentID);
    StopZombieSound();
}

bool Zombie::CanBeChilled()  //0x531990
{









    if (mZombieType == ZombieType::ZOMBIE_ZAMBONI || IsBobsledTeamWithSled())
        return false;
    if (IsDeadOrDying())
        return false;
    if (mZombiePhase == ZombiePhase::PHASE_DIGGER_TUNNELING ||
        mZombiePhase == ZombiePhase::PHASE_DIGGER_RISING ||
        mZombiePhase == ZombiePhase::PHASE_DIGGER_TUNNELING_PAUSE_WITHOUT_AXE ||
        mZombiePhase == ZombiePhase::PHASE_DIGGER_RISE_WITHOUT_AXE ||
        mZombiePhase == ZombiePhase::PHASE_RISING_FROM_GRAVE ||
        mZombiePhase == ZombiePhase::PHASE_DANCER_RISING)
        return false;
    if (mMindControlled)
        return false;
    if (
        mZombieType != ZombieType::ZOMBIE_BOSS ||
        mZombiePhase == ZombiePhase::PHASE_BOSS_HEAD_IDLE_BEFORE_SPIT ||
        mZombiePhase == ZombiePhase::PHASE_BOSS_HEAD_IDLE_AFTER_SPIT ||
        mZombiePhase == ZombiePhase::PHASE_BOSS_HEAD_SPIT)
        return true;




    return false;




}

bool Zombie::CanBeFrozen()  //0x531A10
{
    if (!CanBeChilled())
        return false;

    if (mZombiePhase == ZombiePhase::PHASE_POLEVAULTER_IN_VAULT ||
        mZombiePhase == ZombiePhase::PHASE_DOLPHIN_INTO_POOL ||
        mZombiePhase == ZombiePhase::PHASE_DOLPHIN_IN_JUMP ||
        mZombiePhase == ZombiePhase::PHASE_SNORKEL_INTO_POOL ||
        IsFlying() ||
        mZombiePhase == ZombiePhase::PHASE_IMP_GETTING_THROWN ||
        mZombiePhase == ZombiePhase::PHASE_IMP_LANDING ||
        mZombiePhase == ZombiePhase::PHASE_BOBSLED_CRASHING ||
        mZombiePhase == ZombiePhase::PHASE_JACK_IN_THE_BOX_POPPING ||
        mZombiePhase == ZombiePhase::PHASE_SQUASH_RISING ||
        mZombiePhase == ZombiePhase::PHASE_SQUASH_FALLING ||
        mZombiePhase == ZombiePhase::PHASE_SQUASH_DONE_FALLING ||
        IsBouncingPogo())
        return false;
        
    if (mZombieType != ZombieType::ZOMBIE_BUNGEE || mZombiePhase == ZombiePhase::PHASE_BUNGEE_AT_BOTTOM)
        return true;
    return false;
}

//0x531A80
bool Zombie::EffectedByDamage(unsigned int theDamageRangeFlags)
{
    if (!TestBit(theDamageRangeFlags, (int)DamageRangeFlags::DAMAGES_DYING) && IsDeadOrDying())
    {
        return false;
    }

    if (TestBit(theDamageRangeFlags, (int)DamageRangeFlags::DAMAGES_ONLY_MINDCONTROLLED))
    {
        if (!mMindControlled)
        {
            return false;
        }
    }
    else if (mMindControlled)
    {
        return false;
    }

    if (mZombieType == ZombieType::ZOMBIE_BUNGEE && mZombiePhase != ZombiePhase::PHASE_BUNGEE_AT_BOTTOM && mZombiePhase != ZombiePhase::PHASE_BUNGEE_GRABBING)
    {
        return false;  // 蹦极僵尸只有在停留时才会受到攻击
    }

    if (mZombieHeight == ZombieHeight::HEIGHT_GETTING_BUNGEE_DROPPED)
    {
        return false;  // 被空投的过程中不会受到攻击
    }

    if (mZombieType == ZombieType::ZOMBIE_BOSS)
    {
        Reanimation* aBodyReanim = mApp->ReanimationGet(mBodyReanimID);
        if (mZombiePhase == ZombiePhase::PHASE_BOSS_HEAD_ENTER && aBodyReanim->mAnimTime < 0.5f)
        {
            return false;
        }
        if (mZombiePhase == ZombiePhase::PHASE_BOSS_HEAD_LEAVE && aBodyReanim->mAnimTime > 0.5f)
        {
            return false;
        }

        if (mZombiePhase != ZombiePhase::PHASE_BOSS_HEAD_IDLE_BEFORE_SPIT && 
            mZombiePhase != ZombiePhase::PHASE_BOSS_HEAD_IDLE_AFTER_SPIT && 
            mZombiePhase != ZombiePhase::PHASE_BOSS_HEAD_SPIT)
        {
            return false;  // 僵王博士只有在低头状态下才会受到攻击
        }
    }

    if (mZombieType == ZombieType::ZOMBIE_BOBSLED && GetBobsledPosition() > 0)
    {
        return false;  // 存在雪橇时，只有领头僵尸会受到攻击
    }

    if (mZombiePhase == ZombiePhase::PHASE_POLEVAULTER_IN_VAULT || 
        mZombiePhase == ZombiePhase::PHASE_IMP_GETTING_THROWN || 
        mZombiePhase == ZombiePhase::PHASE_DIGGER_RISING || 
        mZombiePhase == ZombiePhase::PHASE_DIGGER_TUNNELING_PAUSE_WITHOUT_AXE || 
        mZombiePhase == ZombiePhase::PHASE_DIGGER_RISE_WITHOUT_AXE || 
        mZombiePhase == ZombiePhase::PHASE_DOLPHIN_INTO_POOL || 
        mZombiePhase == ZombiePhase::PHASE_DOLPHIN_IN_JUMP || 
        mZombiePhase == ZombiePhase::PHASE_SNORKEL_INTO_POOL || 
        mZombiePhase == ZombiePhase::PHASE_BALLOON_POPPING || 
        mZombiePhase == ZombiePhase::PHASE_RISING_FROM_GRAVE || 
        mZombiePhase == ZombiePhase::PHASE_BOBSLED_CRASHING || 
        mZombiePhase == ZombiePhase::PHASE_DANCER_RISING)
    {
        // [1051] 原为 return TestBit(…);。原版 531C74 mov al,bl / shr al,4 / and al,1（先抄到 al 再取位元）：if 形式
        if (TestBit(theDamageRangeFlags, (int)DamageRangeFlags::DAMAGES_OFF_GROUND))
            return true;
        return false;
    }

    // [1051] 原为 if (mZombieType != ZOMBIE_BOBSLED && GetZombieRect().mX > WIDE_BOARD_WIDTH)（暂时物件：cmp dword ptr [eax],320h，用回传的位址）。
    // 原版 531BE7 call 5320B0 之后 531BEC cmp dword ptr [esp+8],320h 直接读堆叠上的 Rect——具名区域变量。结果相同
    if (mZombieType != ZombieType::ZOMBIE_BOBSLED)
    {
        Rect aZombieRect = GetZombieRect();
        if (aZombieRect.mX > WIDE_BOARD_WIDTH)
        {
            return false;  // 除雪橇僵尸小队外，场外的僵尸不会受到攻击
        }
    }

    bool submerged = mZombieType == ZombieType::ZOMBIE_SNORKEL && mInPool && !mIsEating;
    if (TestBit(theDamageRangeFlags, (int)DamageRangeFlags::DAMAGES_SUBMERGED) && submerged)
    {
        return true;
    }

    bool underground = mZombiePhase == ZombiePhase::PHASE_DIGGER_TUNNELING;
    if (TestBit(theDamageRangeFlags, (int)DamageRangeFlags::DAMAGES_UNDERGROUND) && underground)
    {
        return true;
    }

    if (TestBit(theDamageRangeFlags, (int)DamageRangeFlags::DAMAGES_FLYING) && IsFlying())
    {
        return true;
    }

    if (TestBit(theDamageRangeFlags, (int)DamageRangeFlags::DAMAGES_GROUND) && !IsFlying() && !submerged && !underground)
        return true;
    return false;
}

































//0x531C90
void Zombie::RiseFromGrave(int theCol, int theRow)
{
    TOD_ASSERT(mZombiePhase == PHASE_ZOMBIE_NORMAL);  // 断言原文照测试版 5257C0

    mPosX = mBoard->GridToPixelX(theCol, mRow) - 25;
    mPosY = GetPosYBasedOnRow(theRow);
    SetRow(theRow);
    mX = (int)mPosX;
    mY = (int)mPosY;
    mAltitude = CLIP_HEIGHT_OFF;
    mZombiePhase = ZombiePhase::PHASE_RISING_FROM_GRAVE;
    mPhaseCounter = 150;
    
    if (mBoard->StageHasPool())
    {
        mAltitude = -150.0f;
        mInPool = true;
        mPhaseCounter = 50;
        mZombieHeight = ZombieHeight::HEIGHT_ZOMBIE_NORMAL;

        StartWalkAnim(0);
        ReanimIgnoreClipRect("Zombie_duckytube", false);
        ReanimIgnoreClipRect("Zombie_whitewater", false);
        ReanimIgnoreClipRect("Zombie_outerarm_hand", false);
        ReanimIgnoreClipRect("Zombie_innerarm3", false);

        Reanimation* aBodyReanim = mApp->ReanimationGet(mBodyReanimID);
        TodParticleSystem* aParticle = mApp->AddTodParticle(0.0f, 0.0f, 0, ParticleEffect::PARTICLE_ZOMBIE_SEAWEED);
        OverrideParticleScale(aParticle);

        if (mZombieType == ZombieType::ZOMBIE_TRAFFIC_CONE && aParticle)
        {
            aBodyReanim->AttachParticleToTrack("anim_cone", aParticle, 37.0f, 20.0f);
        }
        else if (mZombieType == ZombieType::ZOMBIE_PAIL && aParticle)
        {
            aBodyReanim->AttachParticleToTrack("anim_bucket", aParticle, 37.0f, 20.0f);
        }
        else if (aParticle)
        {
            aBodyReanim->AttachParticleToTrack("anim_head1", aParticle, 30.0f, 20.0f);
        }

        TodParticleSystem* aParticle2 = mApp->AddTodParticle(0.0f, 0.0f, 0, ParticleEffect::PARTICLE_ZOMBIE_SEAWEED);
        if (aParticle2)
        {
            OverrideParticleScale(aParticle2);
            aBodyReanim->AttachParticleToTrack("Zombie_outerarm_upper", aParticle2, 5.0f, 5.0f);
        }

        TodParticleSystem* aParticle3 = mApp->AddTodParticle(0.0f, 0.0f, 0, ParticleEffect::PARTICLE_ZOMBIE_SEAWEED);
        if (aParticle3)
        {
            OverrideParticleScale(aParticle3);
            aBodyReanim->AttachParticleToTrack("Zombie_duckytube", aParticle3, 77.0f, 20.0f);
        }

        PoolSplash(false);
    }
    else
    {
        // [1051] 原版 531F3F add eax,6Eh / 531F42 add edi,3Ch：整数相加，寄存器里是前面两次 __ftol2 的结果（也就是 mX／mY 的值）。测试版第 9900、9901 行是 (int)mPosX + 60、(int)mPosY + 110，那样写编出来也相同（对照建置）
        int aParticleX = mX + 60;
        int aParticleY = mY + 110;
        if (IsOnHighGround())
        {
            aParticleY -= HIGH_GROUND_HEIGHT;
        }

        int aRenderOrder = Board::MakeRenderOrder(RenderLayer::RENDER_LAYER_PARTICLE, theRow, 0);
        // [1051] 原为两支各自 AddTodParticle。原版 531F6B 判断之前 mov edi,17h（PARTICLE_ZOMBIE_RISE）、531F94 那一支 mov edi,35h，
        //        最后只有一个 AddTodParticle（53203B push edi）：先设粒子类型再改写
        ParticleEffect aEffect = ParticleEffect::PARTICLE_ZOMBIE_RISE;
        if (mApp->IsWhackAZombieLevel())
        {
            aEffect = ParticleEffect::PARTICLE_WHACK_A_ZOMBIE_RISE;
            mApp->PlayFoley(FoleyType::FOLEY_DIRT_RISE);
        }
        else
        {
            mApp->PlayFoley(FoleyType::FOLEY_GRAVESTONE_RUMBLE);
        }
        mApp->AddTodParticle(aParticleX, aParticleY, aRenderOrder, aEffect);
    }
}
bool ZombieTypeCanGoInPool(ZombieType theZombieType)  //0x532060
{
    if (
        theZombieType == ZombieType::ZOMBIE_NORMAL || 
        theZombieType == ZombieType::ZOMBIE_TRAFFIC_CONE || 
        theZombieType == ZombieType::ZOMBIE_PAIL || 
        theZombieType == ZombieType::ZOMBIE_FLAG || 
        theZombieType == ZombieType::ZOMBIE_BALLOON ||
        theZombieType == ZombieType::ZOMBIE_SNORKEL || 
        theZombieType == ZombieType::ZOMBIE_DOLPHIN_RIDER || 
        theZombieType == ZombieType::ZOMBIE_PEA_HEAD || 
        theZombieType == ZombieType::ZOMBIE_WALLNUT_HEAD || 
        theZombieType == ZombieType::ZOMBIE_JALAPENO_HEAD || 
        theZombieType == ZombieType::ZOMBIE_GATLING_HEAD || 
        theZombieType == ZombieType::ZOMBIE_TALLNUT_HEAD)

        return true;



    return false;

}
bool ZombieTypeCanGoOnHighGround(ZombieType theZombieType)
{
    if (theZombieType != ZombieType::ZOMBIE_ZAMBONI && theZombieType != ZombieType::ZOMBIE_BOBSLED)
        return true;
    return false;





}

Rect Zombie::GetZombieRect()  //0x5320B0
{
    Rect aZombieRect = mZombieRect;

    if (IsWalkingBackwards())
    {
        aZombieRect.mX = mWidth - aZombieRect.mX - aZombieRect.mWidth;
    }

    ZombieDrawPosition aDrawPos;
    GetDrawPos(aDrawPos);

    aZombieRect.Offset(mX, mY + aDrawPos.mBodyY);

    if (aDrawPos.mClipHeight > CLIP_HEIGHT_LIMIT)
    {
        aZombieRect.mHeight -= aDrawPos.mClipHeight;
    }

    return aZombieRect;
}

Rect Zombie::GetZombieAttackRect()  //0x532140
{
    Rect aAttackRect = mZombieAttackRect;


    if (mZombiePhase == ZombiePhase::PHASE_POLEVAULTER_IN_VAULT || mZombiePhase == ZombiePhase::PHASE_DOLPHIN_IN_JUMP)
    {

        aAttackRect = Rect(-40, 0, 100, 115);
    }

    if (IsWalkingBackwards())
    {
        aAttackRect.mX = mWidth - aAttackRect.mX - aAttackRect.mWidth;
    }

    ZombieDrawPosition aDrawPos;
    GetDrawPos(aDrawPos);

    aAttackRect.Offset(mX, mY + aDrawPos.mBodyY);

    if (aDrawPos.mClipHeight > CLIP_HEIGHT_LIMIT)
    {
        aAttackRect.mHeight -= aDrawPos.mClipHeight;
    }

    return aAttackRect;
}

TodParticleSystem* Zombie::AddAttachedParticle(int thePosX, int thePosY, ParticleEffect theEffect)  //0x5321F0
{
    if (mDead)
        return NULL;

    if (IsFullOfAttachments(mAttachmentID))
        return NULL;

    TodParticleSystem* aParticle = mApp->AddTodParticle(mX + thePosX, mY + thePosY, 0, theEffect);
    if (aParticle)
    {
        AttachParticle(mAttachmentID, aParticle, thePosX, thePosY);
    }

    return aParticle;
}
Reanimation* Zombie::AddAttachedReanim(int thePosX, int thePosY, ReanimationType theReanimType)  //0x5322C0
{
    if (mDead)


        return NULL;


    Reanimation* aReanim = mApp->AddReanimation(mX + thePosX, mY + thePosY, 0, theReanimType);
    if (aReanim)
    {
        AttachReanim(mAttachmentID, aReanim, thePosX, thePosY);
    }
    return aReanim;
}

void Zombie::RemoveIceTrap()  //0x532350
{
    mIceTrapCounter = 0;

    if (mZombieType == ZombieType::ZOMBIE_BALLOON)
    {
        BalloonPropellerHatSpin(true);
    }

    UpdateAnimSpeed();


    StartZombieSound();
}


void Zombie::HitIceTrap()  //0x5323C0
{
    bool cold = false;
    if (mChilledCounter > 0 || mIceTrapCounter != 0)
    {
        cold = true;
    }

    ApplyChill(true);
    if (!CanBeFrozen())
        return;
    
    if (mInPool)
    {
        mIceTrapCounter = 300;
    }
    else if (cold)
    {
        mIceTrapCounter = RandRangeInt(300, 400);
    }
    else
    {
        mIceTrapCounter = RandRangeInt(400, 600);
    }

    StopZombieSound();
    if (mZombieType == ZombieType::ZOMBIE_BALLOON)
    {
        BalloonPropellerHatSpin(false);
    }
    if (mZombiePhase == ZombiePhase::PHASE_BOSS_HEAD_SPIT)
    {
        mBoard->RemoveParticleByType(ParticleEffect::PARTICLE_ZOMBIE_BOSS_FIREBALL);
    }

    TakeDamage(20, 1U);
    UpdateAnimSpeed();
}



























//0x5324B0
bool Zombie::IsTangleKelpTarget()
{
    if (mZombieHeight == ZombieHeight::HEIGHT_DRAGGED_UNDER)
        return true;

    for (Plant* aPlant = NULL; mBoard->IteratePlants(aPlant); )
    {
        if (aPlant->mSeedType == SeedType::SEED_TANGLEKELP && aPlant->mTargetZombieID == mBoard->ZombieGetID(this))
        {
            return true;
        }
    }

    return false;
}







//0x532510
void Zombie::BalloonPropellerHatSpin(bool theSpinning)
{
    Reanimation* aBodyReanim = mApp->ReanimationGet(mBodyReanimID);
    ReanimatorTrackInstance* aHatTrackInstance = aBodyReanim->GetTrackInstanceByName("hat");
    Reanimation* aPropellerReanim = FindReanimAttachment(aHatTrackInstance->mAttachmentID);
    if (aPropellerReanim == NULL)
    {
        return;
    }

    if (theSpinning)
    {
        aPropellerReanim->mAnimRate = aPropellerReanim->mDefinition->mFPS;
    }
    else
    {
        aPropellerReanim->mAnimRate = 0.0f;
    }
}

void Zombie::RemoveButter()  //0x532570
{
    if (mZombieType == ZombieType::ZOMBIE_BALLOON)
    {
        BalloonPropellerHatSpin(true);
    }

    if (mZombieType == ZombieType::ZOMBIE_PEA_HEAD || mZombieType == ZombieType::ZOMBIE_WALLNUT_HEAD || mZombieType == ZombieType::ZOMBIE_TALLNUT_HEAD ||
        mZombieType == ZombieType::ZOMBIE_JALAPENO_HEAD || mZombieType == ZombieType::ZOMBIE_GATLING_HEAD || mZombieType == ZombieType::ZOMBIE_SQUASH_HEAD)  // 原为 Zombie::IsZombotany(mZombieType)
    {
        Reanimation* aHeadReanim = mApp->ReanimationTryToGet(mSpecialHeadReanimID);
        if (aHeadReanim)
        {
            // 原为两处 aHeadReanim->IsAnimPlaying("anim_shooting")。1051 这里没有呼叫 IsAnimPlaying 4745B0（全程序 5 处，都不在本函数）：
            //        532628～53264E、532670～532696 两处都是 GetFramesForLayer 4731D0 加两个比较，两处的两个格子次序相反（两组变量）。逻辑与 IsAnimPlaying 相同。
            //        测试版的 RemoveButter（522330）没有这一段；植物僵尸测试版已经有（例如 UpdateZombieJalapenoHead 527CF0）
             
            int aFrameStart, aFrameCount, aFrameStart2, aFrameCount2;
            if (mZombieType == ZombieType::ZOMBIE_PEA_HEAD &&
                (aHeadReanim->GetFramesForLayer("anim_shooting", aFrameStart, aFrameCount), aHeadReanim->mFrameStart == aFrameStart && aHeadReanim->mFrameCount == aFrameCount))
            {
                aHeadReanim->mAnimRate = 35.0f;
            }
            else if (mZombieType == ZombieType::ZOMBIE_GATLING_HEAD &&
                (aHeadReanim->GetFramesForLayer("anim_shooting", aFrameStart2, aFrameCount2), aHeadReanim->mFrameStart == aFrameStart2 && aHeadReanim->mFrameCount == aFrameCount2))
            {
                aHeadReanim->mAnimRate = 38.0f;
            }
            else
            {
                aHeadReanim->mAnimRate = 15.0f;
            }
        }
    }

    UpdateAnimSpeed();
    StartZombieSound();
}
void Zombie::ApplyButter()  //0x5326D0
{
    if (!mHasHead || !CanBeFrozen())
        return;

    if (mZombieType == ZombieType::ZOMBIE_ZAMBONI || mZombieType == ZombieType::ZOMBIE_BOSS || IsTangleKelpTarget() || IsBobsledTeamWithSled() || IsFlying())
        return;

    mButteredCounter = 400;
    Zombie* aZombie = mBoard->ZombieTryToGet(mRelatedZombieID);
    if (aZombie)
    {
        aZombie->mRelatedZombieID = ZombieID::ZOMBIEID_NULL;
        mRelatedZombieID = ZombieID::ZOMBIEID_NULL;
    }

    if (mZombieType == ZombieType::ZOMBIE_POGO)
    {
        mAltitude = 0.0f;
        if (mOnHighGround)
        {
            mAltitude += HIGH_GROUND_HEIGHT;
        }
    }
    // [1051] 原为 else if。原版是三个各自独立的 if：跳跳那一段走完直接落到 532789 cmp eax,10h（没有跳过去），
    //        BalloonPropellerHatSpin 回来之后重新读 mZombieType 再比植物僵尸（532797 mov eax,[esi+24h] / 53279A cmp eax,1Ah …）。
    //        植物僵尸的判断因此在最外层（53279A 起比较 1Ah、1Bh、1Fh、1Ch、1Dh、1Eh，次序和 RemoveButter 相同）
    if (mZombieType == ZombieType::ZOMBIE_BALLOON)
    {
        BalloonPropellerHatSpin(false);
    }
    if (mZombieType == ZombieType::ZOMBIE_PEA_HEAD || mZombieType == ZombieType::ZOMBIE_WALLNUT_HEAD || mZombieType == ZombieType::ZOMBIE_TALLNUT_HEAD ||
        mZombieType == ZombieType::ZOMBIE_JALAPENO_HEAD || mZombieType == ZombieType::ZOMBIE_GATLING_HEAD || mZombieType == ZombieType::ZOMBIE_SQUASH_HEAD)  // 原为 Zombie::IsZombotany(mZombieType)
    {
        Reanimation* aHeadReanim = mApp->ReanimationTryToGet(mSpecialHeadReanimID);
        if (aHeadReanim)
        {
            aHeadReanim->mAnimRate = 0.0f;
        }
    }

    UpdateAnimSpeed();
    StopZombieSound();
}

//0x5327E0
void Zombie::MowDown()
{
    if (mDead || mZombiePhase == ZombiePhase::PHASE_ZOMBIE_MOWERED || mZombieType == ZombieType::ZOMBIE_BOSS)
        return;

    if (mZombieType == ZombieType::ZOMBIE_CATAPULT)
    {
        mApp->AddTodParticle(mPosX + 80.0f, mPosY + 60.0f, mRenderOrder + 1, ParticleEffect::PARTICLE_CATAPULT_EXPLOSION);
        mApp->PlayFoley(FoleyType::FOLEY_EXPLOSION);
        DieWithLoot();
        return;
    }

    if (mZombieType == ZombieType::ZOMBIE_ZAMBONI)
    {
        mApp->AddTodParticle(mPosX + 80.0f, mPosY + 60.0f, mRenderOrder + 1, ParticleEffect::PARTICLE_ZAMBONI_EXPLOSION);
        mApp->PlayFoley(FoleyType::FOLEY_EXPLOSION);
        DieWithLoot();
        return;
    }

    if (mZombiePhase == ZombiePhase::PHASE_ZOMBIE_DYING || 
        mZombiePhase == ZombiePhase::PHASE_POLEVAULTER_IN_VAULT || 
        mZombiePhase == ZombiePhase::PHASE_RISING_FROM_GRAVE || 
        mZombiePhase == ZombiePhase::PHASE_DANCER_RISING || 
        mZombiePhase == ZombiePhase::PHASE_SNORKEL_INTO_POOL || 
        mZombiePhase == ZombiePhase::PHASE_ZOMBIE_BURNED || 
        mZombieType == ZombieType::ZOMBIE_GARGANTUAR || 
        mZombieType == ZombieType::ZOMBIE_REDEYE_GARGANTUAR || 
        mZombieType == ZombieType::ZOMBIE_BUNGEE || 
        mZombieType == ZombieType::ZOMBIE_DIGGER || 
        mZombieType == ZombieType::ZOMBIE_IMP || 
        mZombieType == ZombieType::ZOMBIE_YETI || 
        mZombieType == ZombieType::ZOMBIE_DOLPHIN_RIDER || 
        IsBobsledTeamWithSled() || 
        IsFlying() || 
        mInPool)
    {
        Reanimation* aPuffReanim = mApp->AddReanimation(mPosX - 73.0f, mPosY - 56.0f, mRenderOrder + 2, ReanimationType::REANIM_PUFF);
        aPuffReanim->SetFramesForLayer("anim_puff");
        mApp->AddTodParticle(mPosX + 110.0f, mPosY + 0.0f, mRenderOrder + 1, ParticleEffect::PARTICLE_MOWER_CLOUD);

        if (mBoard->mPlantRow[mRow] != PlantRowType::PLANTROW_POOL)
        {
            DropHead(0U);
            DropArm(0U);
            DropHelm(0U);
            DropShield(0U);
        }

        DieWithLoot();
        return;
    }

    if (mIceTrapCounter > 0)
    {
        RemoveIceTrap();
    }
    if (mButteredCounter > 0)
    {
        mButteredCounter = 0;
    }

    DropShield(0U);
    DropHelm(0U);
    if (mZombieType == ZombieType::ZOMBIE_FLAG)
    {
        DropFlag();
    }
    else if (mZombieType == ZombieType::ZOMBIE_POLEVAULTER)
    {
        DropPole();
    }
    else if (mZombieType == ZombieType::ZOMBIE_NEWSPAPER || mZombieType == ZombieType::ZOMBIE_BALLOON)
    {
        DropHead(0U);
    }
    else if (mZombieType == ZombieType::ZOMBIE_POGO)
    {
        DropHead(0U);
        mAltitude = 0.0f;
    }

    Reanimation* aMoweredReanim = mApp->AddReanimation(0.0f, 0.0f, mRenderOrder, ReanimationType::REANIM_LAWN_MOWERED_ZOMBIE);
    aMoweredReanim->mAnimRate = 8.0f;
    aMoweredReanim->mIsAttachment = false;
    aMoweredReanim->mLoopType = ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD;
    mMoweredReanimID = mApp->ReanimationGetID(aMoweredReanim);
    mZombiePhase = ZombiePhase::PHASE_ZOMBIE_MOWERED;
    DropLoot();
}

//0x532B40
void Zombie::RemoveColdEffects()
{
    if (mIceTrapCounter > 0)
    {
        RemoveIceTrap();
    }
    if (mChilledCounter > 0)
    {
        mChilledCounter = 0;
        UpdateAnimSpeed();
    }
}

void Zombie::ApplyBurn()  //0x532B70
{
    if (mDead || mZombiePhase == ZombiePhase::PHASE_ZOMBIE_BURNED)
        return;

    if (mBodyHealth >= 1800 || mZombieType == ZombieType::ZOMBIE_BOSS)
    {
        TakeDamage(1800, 18U);
        return;
    }

    if (mZombieType == ZombieType::ZOMBIE_SQUASH_HEAD && !mHasHead)
    {
        mApp->RemoveReanimation(mSpecialHeadReanimID);
        mSpecialHeadReanimID = ReanimationID::REANIMATIONID_NULL;
    }

    if (mIceTrapCounter > 0)
    {
        RemoveIceTrap();
    }
    if (mButteredCounter > 0)
    {
        mButteredCounter = 0;
    }

    AttachmentDetachCrossFadeParticleType(mAttachmentID, ParticleEffect::PARTICLE_ZAMBONI_SMOKE, NULL);
    BungeeDropPlant();

    if (mZombiePhase == ZombiePhase::PHASE_ZOMBIE_DYING || 
        mZombiePhase == ZombiePhase::PHASE_POLEVAULTER_IN_VAULT || 
        mZombiePhase == ZombiePhase::PHASE_IMP_GETTING_THROWN || 
        mZombiePhase == ZombiePhase::PHASE_RISING_FROM_GRAVE || 
        mZombiePhase == ZombiePhase::PHASE_DANCER_RISING || 
        mZombiePhase == ZombiePhase::PHASE_DOLPHIN_INTO_POOL || 
        mZombiePhase == ZombiePhase::PHASE_DOLPHIN_IN_JUMP || 
        mZombiePhase == ZombiePhase::PHASE_DOLPHIN_RIDING || 
        mZombiePhase == ZombiePhase::PHASE_SNORKEL_INTO_POOL || 
        mZombiePhase == ZombiePhase::PHASE_DIGGER_TUNNELING || 
        mZombiePhase == ZombiePhase::PHASE_DIGGER_TUNNELING_PAUSE_WITHOUT_AXE || 
        mZombiePhase == ZombiePhase::PHASE_DIGGER_RISING || 
        mZombiePhase == ZombiePhase::PHASE_DIGGER_RISE_WITHOUT_AXE || 
        mZombiePhase == ZombiePhase::PHASE_ZOMBIE_MOWERED || 
        mInPool)
    {
        DieWithLoot();
    }
    // [1051] 原为 Zombie::IsZombotany(mZombieType)。原版这里的六个比较依枚举值顺序（532CA6 起 1Ah…1Fh）
    else if (mZombieType == ZOMBIE_BUNGEE || mZombieType == ZOMBIE_YETI ||
        mZombieType == ZOMBIE_PEA_HEAD || mZombieType == ZOMBIE_WALLNUT_HEAD || mZombieType == ZOMBIE_JALAPENO_HEAD ||
        mZombieType == ZOMBIE_GATLING_HEAD || mZombieType == ZOMBIE_SQUASH_HEAD || mZombieType == ZOMBIE_TALLNUT_HEAD ||
        IsBobsledTeamWithSled() || IsFlying() || !mHasHead)
    {
        SetAnimRate(0.0f);
        Reanimation* aHeadReanim = mApp->ReanimationTryToGet(mSpecialHeadReanimID);
        if (aHeadReanim)
        {
            aHeadReanim->mAnimRate = 0.0f;
        }

        mZombiePhase = ZombiePhase::PHASE_ZOMBIE_BURNED;
        mPhaseCounter = 300;
        mJustGotShotCounter = 0;
        DropLoot();

        if (mZombieType == ZombieType::ZOMBIE_BALLOON)
        {
            // 原为 BalloonPropellerHatSpin(false);。测试版 52DD84～52DDB4 是写在这里的三句（行号 10426、10427、10428、10429、10431 都在 ApplyBurn 里，
            //        不是 BalloonPropellerHatSpin 51F320 的行号 10151～10168）；1051 532F9E 起也没有呼叫 532510（它只有 ApplyButter 一个呼叫点）。
             
            Reanimation* aBodyReanim = mApp->ReanimationGet(mBodyReanimID);
            ReanimatorTrackInstance* aHatTrackInstance = aBodyReanim->GetTrackInstanceByName("hat");
            Reanimation* aPropellerReanim = FindReanimAttachment(aHatTrackInstance->mAttachmentID);
            if (aPropellerReanim)
            {
                aPropellerReanim->mAnimRate = 0.0f;
            }
        }
    }
    else
    {
        ReanimationType aReanimType = ReanimationType::REANIM_ZOMBIE_CHARRED;
        float aCharredPosX = mPosX + 22.0f;
        float aCharredPosY = mPosY - 10.0f;
        if (mZombieType == ZombieType::ZOMBIE_BALLOON)
        {
            aCharredPosY += 31.0f;
        }
        if (mZombieType == ZombieType::ZOMBIE_IMP)
        {
            aCharredPosX -= 6.0f;
            aReanimType = ReanimationType::REANIM_ZOMBIE_CHARRED_IMP;
        }
        if (mZombieType == ZombieType::ZOMBIE_DIGGER)
        {
            if (IsWalkingBackwards())
            {
                aCharredPosX += 14.0f;
            }
            aReanimType = ReanimationType::REANIM_ZOMBIE_CHARRED_DIGGER;
        }
        if (mZombieType == ZombieType::ZOMBIE_ZAMBONI)
        {
            aReanimType = ReanimationType::REANIM_ZOMBIE_CHARRED_ZAMBONI;
            aCharredPosX += 61.0f;
            aCharredPosY -= 16.0f;
        }
        if (mZombieType == ZombieType::ZOMBIE_CATAPULT)
        {
            aReanimType = ReanimationType::REANIM_ZOMBIE_CHARRED_CATAPULT;
            aCharredPosX -= 36.0f;
            aCharredPosY -= 20.0f;
        }
        if (mZombieType == ZombieType::ZOMBIE_GARGANTUAR || mZombieType == ZombieType::ZOMBIE_REDEYE_GARGANTUAR)
        {
            aReanimType = ReanimationType::REANIM_ZOMBIE_CHARRED_GARGANTUAR;
            aCharredPosX -= 15.0f;
            aCharredPosY -= 10.0f;
        }

        Reanimation* aCharredReanim = mApp->AddReanimation(aCharredPosX, aCharredPosY, mRenderOrder, aReanimType);
        aCharredReanim->mAnimRate *= RandRangeFloat(0.9f, 1.1f);
        if (mZombiePhase == ZombiePhase::PHASE_DIGGER_WALKING_WITHOUT_AXE)
        {
            aCharredReanim->SetFramesForLayer("anim_crumble_noaxe");
        }
        else if (mZombieType == ZombieType::ZOMBIE_DIGGER)
        {
            aCharredReanim->SetFramesForLayer("anim_crumble");
        }
        else if ((mZombieType == ZombieType::ZOMBIE_GARGANTUAR || mZombieType == ZombieType::ZOMBIE_REDEYE_GARGANTUAR) && !mHasObject)
        {
            aCharredReanim->SetImageOverride("impblink", IMAGE_BLANK);
            aCharredReanim->SetImageOverride("imphead", IMAGE_BLANK);
        }

        if (mScaleZombie != 1.0f)
        {
            aCharredReanim->mOverlayMatrix.m00 = mScaleZombie;
            aCharredReanim->mOverlayMatrix.m11 = mScaleZombie;
            aCharredReanim->mOverlayMatrix.m02 += 20.0f - mScaleZombie * 20.0f;
            aCharredReanim->mOverlayMatrix.m12 += 120.0f - mScaleZombie * 120.0f;
            aCharredReanim->OverrideScale(mScaleZombie, mScaleZombie);
        }

        if (IsWalkingBackwards())
        {
            aCharredReanim->OverrideScale(-mScaleZombie, mScaleZombie);
            aCharredReanim->mOverlayMatrix.m02 += 60.0f * mScaleZombie;
        }

        DieWithLoot();
    }

    if (mZombieType == ZombieType::ZOMBIE_BOBSLED)
    {
        BobsledBurn();
    }
}







//0x533000
void Zombie::AttachShield()
{
    Reanimation* aBodyReanim = mApp->ReanimationGet(mBodyReanimID);
    const char* aTrackName;

    if (mShieldType == ShieldType::SHIELDTYPE_DOOR)
    {
        ShowDoorArms(true);
        ReanimShowPrefix("Zombie_outerarm_screendoor", RENDER_GROUP_OVER_SHIELD);
        aTrackName = "anim_screendoor";
    }
    else if (mShieldType == ShieldType::SHIELDTYPE_NEWSPAPER)
    {
        ReanimShowPrefix("Zombie_paper_hands", RENDER_GROUP_OVER_SHIELD);
        aTrackName = "Zombie_paper_paper";
    }
    else if (mShieldType == ShieldType::SHIELDTYPE_LADDER)
    {
        ReanimShowPrefix("Zombie_outerarm", RENDER_GROUP_OVER_SHIELD);
        aTrackName = "Zombie_ladder_1";
    }
    else
    {
















        TOD_ASSERT();
    }
    aBodyReanim->AssignRenderGroupToTrack(aTrackName, RENDER_GROUP_SHIELD);
}
void Zombie::DetachShield()  //0x5330E0
{
    Reanimation* aBodyReanim = mApp->ReanimationTryToGet(mBodyReanimID);
    if (aBodyReanim)
    {
        // [1051] 原为三支执行完后都落到函数末尾的那一份清除（测试版也只有末尾那一份：第 10616、10617 行）。1051 有四份“清除＋返回”（533133、533155、533192，末尾 5331AB），
        // 用零寄存器 ebx（5330F6 xor ebx,ebx），出口只有 16 字节；这么短的返回块，这里编出来会被复制到每个 jmp 前驱，所以四份不表示源码写了四份。
        // 这里各支各写一份：这样写，编出来才有零寄存器（单档编译也是这样）
        if (mShieldType == ShieldType::SHIELDTYPE_DOOR)
        {
            ShowDoorArms(false);
            mShieldType = ShieldType::SHIELDTYPE_NONE;
            mShieldHealth = 0;
            return;
        }
        else if (mShieldType == ShieldType::SHIELDTYPE_NEWSPAPER)
        {
            ReanimShowPrefix("Zombie_paper_hands", RENDER_GROUP_NORMAL);
            mShieldType = ShieldType::SHIELDTYPE_NONE;
            mShieldHealth = 0;
            return;
        }
        else if (mShieldType == ShieldType::SHIELDTYPE_LADDER)
        {
#ifdef DO_FIX_BUGS
            if (mHasArm)  // 修复扶梯僵尸搭梯后断臂重生的 Bug
            {
                ReanimShowPrefix("Zombie_outerarm", RENDER_GROUP_NORMAL);
            }
#else
            ReanimShowPrefix("Zombie_outerarm", RENDER_GROUP_NORMAL);
#endif
            mZombiePhase = ZombiePhase::PHASE_ZOMBIE_NORMAL;
            if (mIsEating)
            {
                PlayZombieReanim("anim_eat", ReanimLoopType::REANIM_LOOP, 20, 0.0f);
            }
            else
            {
                StartWalkAnim(0);
            }
            mShieldType = ShieldType::SHIELDTYPE_NONE;
            mShieldHealth = 0;
            return;
        }
        else
        {
            TOD_ASSERT();
        }
    }

    // [1051] 原版 5331AB mov [edi+0DCh],ebx（mShieldHealth）在 5331B1 mov [edi+0D8h],ebx（mShieldType）之前；源码先写 mShieldType，这里编出来才是这个次序
    mShieldType = ShieldType::SHIELDTYPE_NONE;
    mShieldHealth = 0;
}
void Zombie::ReanimShowPrefix(const char* theTrackPrefix, int theRenderGroup)  //0x5331C0
{
    Reanimation* aBodyReanim = mApp->ReanimationTryToGet(mBodyReanimID);

    if (aBodyReanim == NULL)
    {
        return;
    }

    aBodyReanim->AssignRenderGroupToPrefix(theTrackPrefix, theRenderGroup);
}

void Zombie::ReanimShowTrack(const char* theTrackName, int theRenderGroup)  //0x533200
{
    Reanimation* aBodyReanim = mApp->ReanimationTryToGet(mBodyReanimID);

    if (aBodyReanim == NULL)
    {
        return;
    }

    aBodyReanim->AssignRenderGroupToTrack(theTrackName, theRenderGroup);
}

void Zombie::PlayDeathAnim(unsigned int theDamageFlags)  //0x533240
{
    if (mZombiePhase == ZombiePhase::PHASE_ZOMBIE_DYING || mZombiePhase == ZombiePhase::PHASE_ZOMBIE_BURNED || mZombiePhase == ZombiePhase::PHASE_ZOMBIE_MOWERED)
        return;

    Reanimation* aBodyReanim = mApp->ReanimationTryToGet(mBodyReanimID);
    if (aBodyReanim == NULL || !aBodyReanim->TrackExists("anim_death"))
    {
        DieNoLoot();
        return;
    }
    if (mZombieType == ZombieType::ZOMBIE_DOLPHIN_RIDER && mZombiePhase != ZombiePhase::PHASE_DOLPHIN_WALKING_IN_POOL)
    {
        DieNoLoot();
        return;
    }
    if (mZombiePhase == ZombiePhase::PHASE_SNORKEL_INTO_POOL || mZombiePhase == ZombiePhase::PHASE_SNORKEL_WALKING)
    {
        DieNoLoot();
        return;
    }

    if (mIceTrapCounter > 0)
    {
        AddAttachedParticle(75, 106, ParticleEffect::PARTICLE_ICE_TRAP_RELEASE);
        mIceTrapCounter = 0;
    }
    if (mButteredCounter > 0)
    {
        mButteredCounter = 0;
    }
    if (mYuckyFace)
    {
        ShowYuckyFace(false);
        mYuckyFace = false;
        mYuckyFaceCounter = 0;
    }

    if (TestBit(theDamageFlags, (int)DamageFlags::DAMAGE_DOESNT_LEAVE_BODY))
    {
        if (mZombieType != ZombieType::ZOMBIE_BOSS && mZombieType != ZombieType::ZOMBIE_GARGANTUAR && mZombieType != ZombieType::ZOMBIE_REDEYE_GARGANTUAR)
        {
            DieNoLoot();
            return;
        }
    }

    if (mZombieType == ZombieType::ZOMBIE_POGO)
    {
        mAltitude = 0.0f;
    }

    AttachmentReanimTypeDie(mAttachmentID, ReanimationType::REANIM_ZOMBIE_SURPRISE);
    StopEating();

    if (mShieldType != ShieldType::SHIELDTYPE_NONE)
    {
        DropShield(1U);
    }
    if (mZombieType == ZombieType::ZOMBIE_SQUASH_HEAD && !mHasHead)
    {
        mApp->RemoveReanimation(mSpecialHeadReanimID);
        mSpecialHeadReanimID = ReanimationID::REANIMATIONID_NULL;
    }

    mVelX = 0.0f;
    mZombiePhase = ZombiePhase::PHASE_ZOMBIE_DYING;
    if (mZombieHeight == ZombieHeight::HEIGHT_ZOMBIQUARIUM)
    {
        PlayZombieReanim("anim_aquarium_death", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 20, 14.0f);
        return;
    }
    if (mZombieHeight == ZombieHeight::HEIGHT_UP_LADDER)
    {
        mZombieHeight = ZombieHeight::HEIGHT_FALLING;
    }

    float aDeathAnimRate;
    if (mZombieType == ZombieType::ZOMBIE_FOOTBALL)
    {
        aDeathAnimRate = 24.0f;
    }
    else if (mZombieType == ZombieType::ZOMBIE_GARGANTUAR || mZombieType == ZombieType::ZOMBIE_REDEYE_GARGANTUAR)
    {
        aDeathAnimRate = 14.0f;
        mApp->PlayFoley(FoleyType::FOLEY_GARGANTUDEATH);
    }
    else if (mZombieType == ZombieType::ZOMBIE_SNORKEL)
    {
        aDeathAnimRate = 14.0f;
    }
    else if (mZombieType == ZombieType::ZOMBIE_DIGGER)
    {
        aDeathAnimRate = 18.0f;
    }
    else if (mZombieType == ZombieType::ZOMBIE_YETI)
    {
        aDeathAnimRate = 14.0f;
    }
    else if (mZombieType == ZombieType::ZOMBIE_BOSS)
    {
        aDeathAnimRate = 18.0f;

        BossDie();
        Reanimation* aHeadReanim = mApp->ReanimationGet(mSpecialHeadReanimID);
        aHeadReanim->PlayReanim("anim_death", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 20, aDeathAnimRate);
    }
    else
    {
        aDeathAnimRate = RandRangeFloat(24.0f, 30.0f);
    }

    const char* aDeathTrackName = "anim_death";
    int aDeathAnimHit = Rand(100);
    bool aCanDoSuperLongDeath = mApp->HasFinishedAdventure() || mBoard->mLevel > 5;
    if (mInPool && aBodyReanim->TrackExists("anim_waterdeath"))
    {
        aDeathTrackName = "anim_waterdeath";
        ReanimIgnoreClipRect("Zombie_duckytube", false);
    }
    else if (aDeathAnimHit == 99 && aBodyReanim->TrackExists("anim_superlongdeath") && aCanDoSuperLongDeath && mChilledCounter == 0 && mBoard->CountZombiesOnScreen() <= 5)
    {
        aDeathAnimRate = 14.0f;
        aDeathTrackName = "anim_superlongdeath";
    }
    else if (aDeathAnimHit > 50 && aBodyReanim->TrackExists("anim_death2"))
    {
        aDeathTrackName = "anim_death2";
    }

    PlayZombieReanim(aDeathTrackName, ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 20, aDeathAnimRate);
    ReanimShowPrefix("anim_tongue", RENDER_GROUP_HIDDEN);
}




















//0x5335A0
void Zombie::DoDaisies()
{
    if (IsWalkingBackwards())
        return;

    if (mBoard->mPlantRow[mRow] == PlantRowType::PLANTROW_POOL)
        return;

    if (mZombieType == ZombieType::ZOMBIE_BOBSLED || mZombieType == ZombieType::ZOMBIE_ZAMBONI || mZombieType == ZombieType::ZOMBIE_CATAPULT)
        return;

    if (mBoard->StageHasRoof())
        return;

    float aOffsetX = 20.0f;
    float aOffsetY = 100.0f;
    if (mZombieType == ZombieType::ZOMBIE_FOOTBALL || mZombieType == ZombieType::ZOMBIE_DANCER || mZombieType == ZombieType::ZOMBIE_BACKUP_DANCER)
    {
        aOffsetX += 160.0f;
    }
    // [1051] 原为 else if 连成一串。原版 5335A0：533615 jne / 533624 jne / 533633 jne 各自跳到下一个判断，
    // 气球那一支 533635～53364D 是 fadd（前两支被摺成常数 533617 / 533626）——是三个各自独立的 if
    if (mZombieType == ZombieType::ZOMBIE_POGO)
    {
        aOffsetY += 20.0f;  // [1051] 原为 += 120.0f（原版合计是 120）
    }
    if (mZombieType == ZombieType::ZOMBIE_BALLOON)
    {
        aOffsetY += 30.0f;
        aOffsetX += 110.0f;
    }
    if (mBoard->StageHasGraveStones())
    {
        aOffsetY += 15.0f;
    }

    int aRenderPosition = Board::MakeRenderOrder(RenderLayer::RENDER_LAYER_GRAVE_STONE, mRow, 5);
    mApp->AddTodParticle(mX + aOffsetX, mY + aOffsetY, aRenderPosition, ParticleEffect::PARTICLE_DAISY);
}










//0x5336B0
void Zombie::UpdateDeath()
{
    Reanimation* aBodyReanim = mApp->ReanimationTryToGet(mBodyReanimID);
    if (aBodyReanim == NULL)
    {
        DieNoLoot();
        return;
    }

    if (mZombieHeight == ZombieHeight::HEIGHT_FALLING)
    {
        UpdateZombieFalling();
    }
    if (mZombieType == ZombieType::ZOMBIE_GARGANTUAR || mZombieType == ZombieType::ZOMBIE_REDEYE_GARGANTUAR)
    {
        if (aBodyReanim->ShouldTriggerTimedEvent(0.89f))
        {
            mBoard->ShakeBoard(0, 3);
        }
        else if (aBodyReanim->ShouldTriggerTimedEvent(0.98f))
        {
            mBoard->ShakeBoard(0, 1);
        }
    }

    if (!mInPool)
    {
        float aFallTime;
        // [1051] 原为 switch；原版的 Zombie::UpdateDeath（5336B0）里没有跳转表，是照源码顺序逐个比较的 if 链
        if (mZombieType == ZombieType::ZOMBIE_SNORKEL || mZombieType == ZombieType::ZOMBIE_ZAMBONI || mZombieType == ZombieType::ZOMBIE_DOLPHIN_RIDER || mZombieType == ZombieType::ZOMBIE_BUNGEE || mZombieType == ZombieType::ZOMBIE_CATAPULT || mZombieType == ZombieType::ZOMBIE_IMP || mZombieType == ZombieType::ZOMBIE_BOSS)
        {
            aFallTime = -1.0f;
        }
        else if (mZombieType == ZombieType::ZOMBIE_NORMAL || mZombieType == ZombieType::ZOMBIE_FLAG || mZombieType == ZombieType::ZOMBIE_TRAFFIC_CONE || mZombieType == ZombieType::ZOMBIE_PAIL || mZombieType == ZombieType::ZOMBIE_DOOR || mZombieType == ZombieType::ZOMBIE_PEA_HEAD || mZombieType == ZombieType::ZOMBIE_WALLNUT_HEAD || mZombieType == ZombieType::ZOMBIE_TALLNUT_HEAD || mZombieType == ZombieType::ZOMBIE_JALAPENO_HEAD || mZombieType == ZombieType::ZOMBIE_GATLING_HEAD || mZombieType == ZombieType::ZOMBIE_SQUASH_HEAD || mZombieType == ZombieType::ZOMBIE_DUCKY_TUBE)
        {
            if (aBodyReanim->IsAnimPlaying("anim_superlongdeath"))
            {
                aFallTime = 0.788f;
            }
            else if (aBodyReanim->IsAnimPlaying("anim_death2"))
            {
                aFallTime = 0.71f;
            }
            else
            {
                aFallTime = 0.77f;
            }
        }
        else if (mZombieType == ZombieType::ZOMBIE_POLEVAULTER)
        {
            aFallTime = 0.68f;
        }
        else if (mZombieType == ZombieType::ZOMBIE_FOOTBALL)
        {
            aFallTime = 0.52f;
        }
        else if (mZombieType == ZombieType::ZOMBIE_NEWSPAPER)
        {
            aFallTime = 0.63f;
        }
        else if (mZombieType == ZombieType::ZOMBIE_DANCER || mZombieType == ZombieType::ZOMBIE_BACKUP_DANCER)
        {
            aFallTime = 0.83f;
        }
        else if (mZombieType == ZombieType::ZOMBIE_BOBSLED)
        {
            aFallTime = 0.81f;
        }
        else if (mZombieType == ZombieType::ZOMBIE_JACK_IN_THE_BOX)
        {
            aFallTime = 0.64f;
        }
        else if (mZombieType == ZombieType::ZOMBIE_BALLOON)
        {
            aFallTime = 0.68f;
        }
        else if (mZombieType == ZombieType::ZOMBIE_DIGGER)
        {
            aFallTime = 0.85f;
        }
        else if (mZombieType == ZombieType::ZOMBIE_POGO)
        {
            aFallTime = 0.84f;
        }
        else if (mZombieType == ZombieType::ZOMBIE_YETI)
        {
            aFallTime = 0.68f;
        }
        else if (mZombieType == ZombieType::ZOMBIE_LADDER)
        {
            aFallTime = 0.62f;
        }
        else if (mZombieType == ZombieType::ZOMBIE_GARGANTUAR || mZombieType == ZombieType::ZOMBIE_REDEYE_GARGANTUAR)
        {
            aFallTime = 0.86f;
        }
        else
        {
            aFallTime = -1.0f;
        }

        if (aFallTime > 0 && aBodyReanim->ShouldTriggerTimedEvent(aFallTime))
        {
            mApp->PlayFoley(FoleyType::FOLEY_ZOMBIE_FALLING);
            if (mZombieType == ZombieType::ZOMBIE_GARGANTUAR || mZombieType == ZombieType::ZOMBIE_REDEYE_GARGANTUAR)
            {
                mApp->PlayFoley(FoleyType::FOLEY_THUMP);
            }

            if (mBoard->mDaisyMode)
            {
                DoDaisies();
            }
        }
    }
    
    if (mZombieType == ZombieType::ZOMBIE_BOSS)
    {
        if (aBodyReanim->ShouldTriggerTimedEvent(0.1f) || 
            aBodyReanim->ShouldTriggerTimedEvent(0.12f) || 
            aBodyReanim->ShouldTriggerTimedEvent(0.15f) || 
            aBodyReanim->ShouldTriggerTimedEvent(0.19f) || 
            aBodyReanim->ShouldTriggerTimedEvent(0.2f) || 
            aBodyReanim->ShouldTriggerTimedEvent(0.26f) || 
            aBodyReanim->ShouldTriggerTimedEvent(0.3f) || 
            aBodyReanim->ShouldTriggerTimedEvent(0.4f) || 
            aBodyReanim->ShouldTriggerTimedEvent(0.42f) || 
            aBodyReanim->ShouldTriggerTimedEvent(0.5f) || 
            aBodyReanim->ShouldTriggerTimedEvent(0.58f) || 
            aBodyReanim->ShouldTriggerTimedEvent(0.61f) || 
            aBodyReanim->ShouldTriggerTimedEvent(0.71f))
        {
            float aExplosionPosX = RandRangeFloat(600.0f, 750.0f);
            float aExplosionPosY = RandRangeFloat(50.0f, 300.0f);
            mApp->AddTodParticle(aExplosionPosX, aExplosionPosY, (int)RenderLayer::RENDER_LAYER_TOP, ParticleEffect::PARTICLE_BOSS_EXPLOSION);
            mApp->PlayFoley(FoleyType::FOLEY_BOSS_EXPLOSION_SMALL);
        }

        Reanimation* aHeadReanim = mApp->ReanimationTryToGet(mSpecialHeadReanimID);
        if (aBodyReanim->ShouldTriggerTimedEvent(0.93f))
        {
            mBoard->ShakeBoard(1, 2);
            mApp->PlayFoley(FoleyType::FOLEY_BOSS_EXPLOSION_SMALL);
            mApp->PlayFoley(FoleyType::FOLEY_THUMP);
        }

        if (aBodyReanim->ShouldTriggerTimedEvent(0.99f))
        {
            aHeadReanim->PlayReanim("anim_flag", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 20, 30.0f);
        }

        if (aHeadReanim->IsAnimPlaying("anim_flag") && aHeadReanim->mLoopCount > 0)
        {
            aHeadReanim->PlayReanim("anim_flag_loop", ReanimLoopType::REANIM_LOOP, 20, 17.0f);
        }

        if (aBodyReanim->mLoopCount > 0)
        {
            DropLoot();
        }
    }

    if (mZombieType == ZombieType::ZOMBIE_ZAMBONI && mPhaseCounter > 0)
    {
        mPhaseCounter--;
        if (mPhaseCounter == 0)
        {
            aBodyReanim = mApp->ReanimationTryToGet(mBodyReanimID);
            if (aBodyReanim->IsTrackShowing("anim_wheelie2"))
            {
                mApp->AddTodParticle(mPosX + 80.0f, mPosY + 60.0f, mRenderOrder + 1, ParticleEffect::PARTICLE_ZAMBONI_EXPLOSION2);
            }
            else
            {
                mApp->AddTodParticle(mPosX + 80.0f, mPosY + 60.0f, mRenderOrder + 1, ParticleEffect::PARTICLE_ZAMBONI_EXPLOSION);
            }

            DieWithLoot();
            mApp->PlayFoley(FoleyType::FOLEY_EXPLOSION);
        }
        // 原为 else if 链、两支都没有 return。测试版 52A040 的行号表在冰车（第 11050 → 11055 行）与投石车（第 11060 → 11067 行，
        //        跳跃记在第 11064 行）两段之后各多 2 行＝return; 与空行，下一支是独立的 if。原版投石车那一支 533ED8 jmp 533E1C 跳进冰车那一份
        //        内联的 PlayFoley（测试版 52A5FD 同方向）。
        //        这一串是函数的最后一句，return 与直落到函数结尾相同；独立的 if 只在前一支不成立时才走到，结果相同
        return;
    }

    if (mZombieType == ZombieType::ZOMBIE_CATAPULT)
    {
        mPhaseCounter--;
        if (mPhaseCounter == 0)
        {
            mApp->AddTodParticle(mPosX + 80.0f, mPosY + 60.0f, mRenderOrder + 1, ParticleEffect::PARTICLE_CATAPULT_EXPLOSION);
            DieWithLoot();
            mApp->PlayFoley(FoleyType::FOLEY_EXPLOSION);
        }
        return;
    }

    if (mZombieFade == -1 && aBodyReanim->mLoopCount > 0 && mZombieType != ZombieType::ZOMBIE_BOSS)
    {
        mZombieFade = mInPool ? 10 : 100;
    }
}
































//0x533F10
void Zombie::UpdateMowered()
{
    Reanimation* aMoweredReanim = mApp->ReanimationTryToGet(mMoweredReanimID);

    if (aMoweredReanim == NULL || aMoweredReanim->mLoopCount > 0)
    {
        DropHead(0U);
        DropArm(0U);
        DieWithLoot();
    }
}

bool Zombie::HasShadow()  //0x533F70
{
    if (mZombiePhase == ZombiePhase::PHASE_ZOMBIE_DYING ||
        mZombiePhase == ZombiePhase::PHASE_DIGGER_RISING ||
        mZombiePhase == ZombiePhase::PHASE_DIGGER_TUNNELING_PAUSE_WITHOUT_AXE ||
        mZombiePhase == ZombiePhase::PHASE_DIGGER_RISE_WITHOUT_AXE ||
        mZombiePhase == ZombiePhase::PHASE_DIGGER_TUNNELING ||
        mZombiePhase == ZombiePhase::PHASE_RISING_FROM_GRAVE ||
        mZombiePhase == ZombiePhase::PHASE_DANCER_RISING ||
        mZombiePhase == ZombiePhase::PHASE_BOBSLED_BOARDING ||
        mZombiePhase == ZombiePhase::PHASE_POLEVAULTER_IN_VAULT ||
        mZombiePhase == ZombiePhase::PHASE_DOLPHIN_INTO_POOL ||
        mZombiePhase == ZombiePhase::PHASE_SNORKEL_INTO_POOL)

        return false;


    if (mZombieType == ZombieType::ZOMBIE_ZAMBONI ||
        mZombieType == ZombieType::ZOMBIE_CATAPULT ||
        mZombieType == ZombieType::ZOMBIE_BOSS)
        return false;



    if (mZombieType == ZombieType::ZOMBIE_BUNGEE)
    {
        if (!IsOnBoard() || mHitUmbrella)
        {
            return false;
        }
    }

    if (mZombieHeight == ZombieHeight::HEIGHT_DRAGGED_UNDER ||
        mZombieHeight == ZombieHeight::HEIGHT_IN_TO_CHIMNEY ||
        mZombieHeight == ZombieHeight::HEIGHT_GETTING_BUNGEE_DROPPED)
        return false;



    if (mInPool)
    {
        return false;
    }
    // [1051] 原版：僵尸水族馆里的僵尸没有影子（0x534019）
    if (IsOnBoard() && mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_ZOMBIQUARIUM)
    {
        return false;
    }

    if (mApp->mGameMode != GameMode::GAMEMODE_CHALLENGE_INVISIGHOUL || mFromWave == Zombie::ZOMBIE_WAVE_UI)
        return true;
    return false;



}

bool Zombie::SetupDrawZombieWon(Graphics* g)  //0x534040
{
    if (mFromWave != Zombie::ZOMBIE_WAVE_WINNER)
    {
        return true;
    }

    if (!mBoard->mCutScene->ShowZombieWalking())
        return false;




    // [1051] 原为 switch；原版的 Zombie::SetupDrawZombieWon（534040）里没有跳转表，是照源码顺序逐个比较的 if 链
    if (mBoard->mBackground == BackgroundType::BACKGROUND_1_DAY || mBoard->mBackground == BackgroundType::BACKGROUND_2_NIGHT)
    {
        g->ClipRect(-123 - mX, -mY, BOARD_WIDTH, BOARD_HEIGHT);
    }

    else if (mBoard->mBackground == BackgroundType::BACKGROUND_3_POOL || mBoard->mBackground == BackgroundType::BACKGROUND_4_FOG)
    {
        g->ClipRect(-172 - mX, -mY, BOARD_WIDTH, BOARD_HEIGHT);
    }

    else if (mBoard->mBackground == BackgroundType::BACKGROUND_5_ROOF || mBoard->mBackground == BackgroundType::BACKGROUND_6_BOSS)
    {
        g->ClipRect(-220 - mX, -mY, BOARD_WIDTH, 187);
    }

    return true;
}

void Zombie::DrawShadow(Graphics* g)  //0x5340C0
{
    ZombieDrawPosition aDrawPos;
    GetDrawPos(aDrawPos);
    if (mApp->mGameScene == GameScenes::SCENE_ZOMBIES_WON && !SetupDrawZombieWon(g))
        return;

    int aShadowType = 0;
    float aShadowOffsetX = aDrawPos.mImageOffsetX;
    float aShadowOffsetY = aDrawPos.mImageOffsetY + aDrawPos.mBodyY;
    float aScale = mScaleZombie;
    aShadowOffsetX += mScaleZombie * 20.0f - 20.0f;
    if (IsOnBoard() && mBoard->StageIsNight())
    {
        aShadowType = 1;
    }

    if (mZombieType == ZombieType::ZOMBIE_FOOTBALL)
    {
        if (IsWalkingBackwards())
        {
            aShadowOffsetX -= 11.0f * mScaleZombie;
        }
        else
        {
            aShadowOffsetX += 20.0f + 21.0f * mScaleZombie;
        }
        aShadowOffsetY += 16.0f;
    }
    else if (mZombieType == ZombieType::ZOMBIE_NEWSPAPER)
    {
        if (IsWalkingBackwards())
        {
            aShadowOffsetX += 5.0f;
        }
        else
        {
            aShadowOffsetX += 29.0f;
        }
    }
    else if (mZombieType == ZombieType::ZOMBIE_POLEVAULTER)
    {
        if (IsWalkingBackwards())
        {
            aShadowOffsetX += -5.0f;
        }
        else
        {
            aShadowOffsetX += 36.0f;
        }
        aShadowOffsetY += 11.0f;
    }
    else if (mZombieType == ZombieType::ZOMBIE_BOBSLED)
    {
        if (IsWalkingBackwards())
        {
            aShadowOffsetX += 13.0f;
        }
        else
        {
            aShadowOffsetX += 20.0f;
        }
        aShadowOffsetY += 13.0f;
    }
    else if (mZombieType == ZombieType::ZOMBIE_IMP)
    {
        aScale *= 0.6f;
        aShadowOffsetY += 7.0f;
        if (IsWalkingBackwards())
        {
            aShadowOffsetX += 13.0f;
        }
        else
        {
            aShadowOffsetX += 25.0f;
        }
    }
    else if (mZombieType == ZombieType::ZOMBIE_DIGGER)
    {
        aShadowOffsetY += 5.0f;
        if (IsWalkingBackwards())
        {
            aShadowOffsetX += 14.0f;
        }
        else
        {
            aShadowOffsetX += 17.0f;
        }
    }
    else if (mZombieType == ZombieType::ZOMBIE_SNORKEL)
    {
        aShadowOffsetY += 5.0f;
        if (IsWalkingBackwards())
        {
            aShadowOffsetX -= 2.0f;
        }
        else
        {
            aShadowOffsetX += 35.0f;
        }
    }
    else if (mZombieType == ZombieType::ZOMBIE_DOLPHIN_RIDER)
    {
        aShadowOffsetY += 11.0f;
        if (IsWalkingBackwards())
        {
            aShadowOffsetX += 15.0f;
        }
        else
        {
            aShadowOffsetX += 19.0f;
        }
    }
    else if (mZombieType == ZombieType::ZOMBIE_YETI)
    {
        aShadowOffsetY += 20.0f;
        if (IsWalkingBackwards())
        {
            aShadowOffsetX += 20.0f;
        }
        else
        {
            aShadowOffsetX += 3.0f;
        }
    }
    else if (mZombieType == ZombieType::ZOMBIE_GARGANTUAR || mZombieType == ZombieType::ZOMBIE_REDEYE_GARGANTUAR)
    {
        aScale *= 1.5f;
        aShadowOffsetX += 27.0f;
        aShadowOffsetY += 7.0f;
    }
    else if (mApp->ReanimationTryToGet(mBodyReanimID) != NULL)
    {
        if (IsWalkingBackwards())
        {
            aShadowOffsetX += 11.0f;
        }
        else
        {
            aShadowOffsetX += 23.0f;
        }
    }
    else
    {
        if (IsWalkingBackwards())
        {
            aShadowOffsetX -= 2.0f;
        }
        else
        {
            aShadowOffsetX += 35.f;
        }
    }

    if (mZombieType == ZombieType::ZOMBIE_NEWSPAPER)
    {
        aShadowOffsetY += 4.0f;
    }
    else if (mZombieType == ZombieType::ZOMBIE_BALLOON)
    {
        aShadowOffsetY += 13.0f;
    }
    else if (mZombieType == ZombieType::ZOMBIE_BUNGEE)
    {
        aShadowOffsetX -= 12.0f;
        aScale = TodAnimateCurveFloat(BUNGEE_ZOMBIE_HEIGHT - 1000, 100, mAltitude, 0.1f, 1.5f, TodCurves::CURVE_LINEAR);
    }

    if (mZombieHeight == ZombieHeight::HEIGHT_UP_LADDER || mZombieHeight == ZombieHeight::HEIGHT_FALLING || 
        mZombiePhase == ZombiePhase::PHASE_IMP_GETTING_THROWN || mZombieType == ZombieType::ZOMBIE_BUNGEE || IsBouncingPogo() || IsFlying())
    {
        aShadowOffsetY += mAltitude;
        if (mOnHighGround)
        {
            aShadowOffsetY -= HIGH_GROUND_HEIGHT;
        }
    }

    if (mInPool)
    {
        TodDrawImageCenterScaledF(g, IMAGE_WHITEWATER_SHADOW, aShadowOffsetX, aShadowOffsetY + 67.0f, aScale, aScale);
    }
    else
    {
        // [1051] 原为 TodDrawImageCenterScaledF(g, …, aShadowOffsetX, aShadowOffsetY + 92.0f, aScale, aScale);。原版 5345B2 push 0（第 0 格）/ 5345D0 call TodDrawImageCelCenterScaledF（5127C0）；
        //        图像 6A78DC 是 IMAGE_PLANTSHADOW、6A7358 是 IMAGE_PLANTSHADOW2（479737、479779 载入时存入），5345BB test ebx,ebx 为 0 时用前者。
        //        会改变行为：只画图像的第 0 格（影子图只有一格时结果相同）
        // [1051] 原为 aShadowOffsetY + 92.0f 直接写在引数里。原版 53458E fld / 534598 fadd / 5345A3 fstp 在所有引数之前先算好
        float aShadowPosY = aShadowOffsetY + 92.0f;
        // 原为 TodDrawImageCenterScaledF(g, aShadowType == 0 ? IMAGE_PLANTSHADOW : IMAGE_PLANTSHADOW2, …) 一句。测试版 5225D0 第 11407 行
        //        先推共用的引数、test edi,edi，11407／11411 两支各自 push 图像（522A54、522A5D）再共用呼叫：if／else 两句
        if (aShadowType == 0)
            TodDrawImageCelCenterScaledF(g, IMAGE_PLANTSHADOW, aShadowOffsetX, aShadowPosY, 0, aScale, aScale);
        else
            TodDrawImageCelCenterScaledF(g, IMAGE_PLANTSHADOW2, aShadowOffsetX, aShadowPosY, 0, aScale, aScale);
    }

    g->ClearClipRect();
}



























//0x5345F0
void Zombie::GetTrackPosition(const char* theTrackName, float& thePosX, float& thePosY)
{
    Reanimation* aBodyReanim = mApp->ReanimationTryToGet(mBodyReanimID);

    if (aBodyReanim == NULL)
    {
        thePosX = mPosX;
        thePosY = mPosY;
        return;
    }

    int aTrackIndex = aBodyReanim->FindTrackIndex(theTrackName);

    SexyTransform2D aMatrix;
    aBodyReanim->GetTrackMatrix(aTrackIndex, aMatrix);
    thePosX = aMatrix.m02 + mPosX;
    thePosY = aMatrix.m12 + mPosY;
}


//0x534680
bool Zombie::IsFlying()
{
    if (mZombiePhase == ZombiePhase::PHASE_BALLOON_FLYING || mZombiePhase == ZombiePhase::PHASE_BALLOON_POPPING)
    {
        return true;
    }


    return false;

}

void Zombie::DragUnder()
{
    mZombieHeight = ZombieHeight::HEIGHT_DRAGGED_UNDER;
    StopEating();
    ReanimReenableClipping();
}

//0x5346A0
int Zombie::GetBobsledPosition()
{
    if (mZombieType != ZombieType::ZOMBIE_BOBSLED)
    {
        return -1;
    }


    if (mRelatedZombieID == ZombieID::ZOMBIEID_NULL && mFollowerZombieID[0] == ZombieID::ZOMBIEID_NULL)
    {
        return -1;
    }

    if (mRelatedZombieID == ZombieID::ZOMBIEID_NULL)
    {
        return 0;
    }

    ZombieID anId = mBoard->ZombieGetID(this);

    Zombie* aLeaderZombie = mBoard->ZombieGet(mRelatedZombieID);


    for (int i = 0; i < NUM_BOBSLED_FOLLOWERS; i++)
    {
        if (aLeaderZombie->mFollowerZombieID[i] == anId)
        {
            return i + 1;
        }
    }

    TOD_ASSERT();
}

bool Zombie::IsBobsledTeamWithSled()
{
    if (GetBobsledPosition() != -1)
        return true;
    return false;





}
bool Zombie::IsDeadOrDying()  //0x534700
{
    if (
        mDead || 
        mZombiePhase == ZombiePhase::PHASE_ZOMBIE_DYING || 
        mZombiePhase == ZombiePhase::PHASE_ZOMBIE_BURNED || 
        mZombiePhase == ZombiePhase::PHASE_ZOMBIE_MOWERED)

        return true;



    return false;

}

void Zombie::UpdateZombieChimney()  //0x534730
{

    if (mBoard->mBackground == BackgroundType::BACKGROUND_5_ROOF || mBoard->mBackground == BackgroundType::BACKGROUND_6_BOSS)
    {
        mAltitude = TodAnimateCurve(4000, 5000, mBoard->mCutScene->mCutsceneTime, 200, 0, TodCurves::CURVE_EASE_IN);
    }
}

void Zombie::WalkIntoHouse()  //0x534780
{
    AttachmentDetachCrossFadeParticleType(mAttachmentID, ParticleEffect::PARTICLE_ZAMBONI_SMOKE, NULL);
    mFromWave = Zombie::ZOMBIE_WAVE_WINNER;

    ReanimReenableClipping();

    if (mZombiePhase == ZombiePhase::PHASE_POLEVAULTER_PRE_VAULT)
    {
        mZombiePhase = ZombiePhase::PHASE_POLEVAULTER_POST_VAULT;

        StartWalkAnim(0);
    }



    if (mBoard->mBackground == BackgroundType::BACKGROUND_1_DAY || mBoard->mBackground == BackgroundType::BACKGROUND_2_NIGHT ||
        mBoard->mBackground == BackgroundType::BACKGROUND_3_POOL || mBoard->mBackground == BackgroundType::BACKGROUND_4_FOG)
    {
        mPosY = 290.0f;
        mRenderOrder = Board::MakeRenderOrder(RenderLayer::RENDER_LAYER_ZOMBIE, 2, 100);  // [1051] 原版是 323100


        if (mZombieType == ZombieType::ZOMBIE_GARGANTUAR || mZombieType == ZombieType::ZOMBIE_REDEYE_GARGANTUAR)
        {
            mPosY += 30.0f;
        }
        else if (mZombiePhase == ZombiePhase::PHASE_POLEVAULTER_PRE_VAULT)
        {
            mPosX += 35.0f;
        }
        else if (mZombieType == ZombieType::ZOMBIE_ZAMBONI)
        {
            mPosY += 15.0f;
        }


        if (mBoard->mBackground == BackgroundType::BACKGROUND_3_POOL || mBoard->mBackground == BackgroundType::BACKGROUND_4_FOG)
        {

            if (mZombieType == ZombieType::ZOMBIE_FOOTBALL)
            {
                mPosX -= 10.0f;
            }
            else
            {
                mPosX -= 80.0f;
            }
        }
    }

    else if (mBoard->mBackground == BackgroundType::BACKGROUND_5_ROOF || mBoard->mBackground == BackgroundType::BACKGROUND_6_BOSS)
    {
        mPosX = -180.0f;
        mPosY = 250.0f;
        mZombieHeight = ZombieHeight::HEIGHT_IN_TO_CHIMNEY;
        mRenderOrder = Board::MakeRenderOrder(RenderLayer::RENDER_LAYER_GRAVE_STONE, 0, 2);


        if (mZombieType == ZombieType::ZOMBIE_GARGANTUAR || mZombieType == ZombieType::ZOMBIE_REDEYE_GARGANTUAR)
        {
            mPosY += 5.0f;
        }
        else if (mZombieType == ZombieType::ZOMBIE_FOOTBALL)
        {
            mPosX -= 14.0f;
        }
        else if (mZombieType == ZombieType::ZOMBIE_ZAMBONI)
        {
            mPosX -= 28.0f;
        }

        Reanimation* aBodyReanim = mApp->ReanimationTryToGet(mBodyReanimID);


        if (aBodyReanim && aBodyReanim->TrackExists("anim_idle") && mZombieType != ZombieType::ZOMBIE_POLEVAULTER)
        {
            PlayZombieReanim("anim_idle", ReanimLoopType::REANIM_LOOP, 0, 15.0f);
        }
    }
}

void Zombie::BossPlayIdle()  //0x534920
{
    mZombiePhase = ZombiePhase::PHASE_BOSS_IDLE;
    mPhaseCounter = RandRangeInt(100, 200);
    PlayZombieReanim("anim_idle", ReanimLoopType::REANIM_LOOP, 0, 6.0f);
}

void Zombie::DrawBossFireBall(Graphics* g, ZombieDrawPosition& theDrawPos)  //0x534960
{
    MakeParentGraphicsFrame(g);
    Reanimation* aFireBallReanim = mApp->ReanimationTryToGet(mBossFireBallReanimID);

    if (aFireBallReanim)
    {





        aFireBallReanim->DrawRenderGroup(g, RENDER_GROUP_NORMAL);
        g->SetDrawMode(Graphics::DRAWMODE_ADDITIVE);
        aFireBallReanim->DrawRenderGroup(g, RENDER_GROUP_BOSS_FIREBALL_ADDITIVE);
        g->SetDrawMode(Graphics::DRAWMODE_NORMAL);
        aFireBallReanim->DrawRenderGroup(g, RENDER_GROUP_BOSS_FIREBALL_TOP);
    }




}

void Zombie::DrawBossBackArm(Graphics* g, ZombieDrawPosition& theDrawPos)  //0x5349E0  // 名字照测试版 PDB：aImageOffsetY→mImageOffsetY、aImageOffsetX→mImageOffsetX
{
    float mImageOffsetX = 0.0f;
    float mImageOffsetY = 0.0f;

    if (mZombiePhase == PHASE_BOSS_DROP_RV)
    {
        mImageOffsetY = (mTargetRow - 1) * 85.0f - mTargetCol * 20.0f;
        mImageOffsetX = mTargetCol * 80.0f;
    }
    else if (mZombiePhase == PHASE_BOSS_BUNGEES_ENTER ||
        mZombiePhase == PHASE_BOSS_BUNGEES_DROP ||
        mZombiePhase == PHASE_BOSS_BUNGEES_LEAVE)
    {
        mImageOffsetX = mTargetCol * 80.0f - 23.0f;
    }

    Reanimation* aBodyReanim = mApp->ReanimationGet(mBodyReanimID);

    aBodyReanim->mOverlayMatrix.m02 += mImageOffsetX;
    aBodyReanim->mOverlayMatrix.m12 += mImageOffsetY;

    DrawReanim(g, theDrawPos, RENDER_GROUP_BOSS_BACK_ARM);

    aBodyReanim->mOverlayMatrix.m02 -= mImageOffsetX;
    aBodyReanim->mOverlayMatrix.m12 -= mImageOffsetY;
}

void Zombie::BossRVAttack()  //0x534AC0
{
    RemoveColdEffects();
    mZombiePhase = ZombiePhase::PHASE_BOSS_DROP_RV;
#ifdef DO_FIX_BUGS
    mTargetRow = RandRangeInt(0, mBoard->StageHas6Rows() ? 4 : 3);  // 泳池僵王兼容
#else
    mTargetRow = RandRangeInt(0, 3);
#endif
    mTargetCol = RandRangeInt(0, 2);

    PlayZombieReanim("anim_RV_1", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 20, 16.0f);

    mApp->PlayFoley(FoleyType::FOLEY_HYDRAULIC_SHORT);
}

void Zombie::BossRVLanding()  //0x534B90
{
    for (Plant* aPlant = NULL; mBoard->IteratePlants(aPlant); )
    {



        if (aPlant->mRow >= mTargetRow && aPlant->mRow <= mTargetRow + 1 && aPlant->mPlantCol >= mTargetCol && aPlant->mPlantCol <= mTargetCol + 2)
        {



            aPlant->Squish();
        }
    }
    mBoard->ShakeBoard(1, 2);
    mApp->PlaySample(SOUND_RVTHROW);












    mSummonCounter = 500;
    mBossHeadCounter = 5000;
    if (mBossMode >= 1)
    {
        mBossStompCounter = 4000;
    }
    if (mBossMode >= 2)
    {
        mBossBungeeCounter = 6500;
    }
}

void Zombie::BossSpawnAttack()  //0x534C70
{
    RemoveColdEffects();
    mZombiePhase = ZombiePhase::PHASE_BOSS_SPAWNING;
    if (mBossMode == 0)
    {
        mSummonCounter = RandRangeInt(450, 550);
    }
    else if (mBossMode == 1)
    {
        mSummonCounter = RandRangeInt(350, 450);
    }
    else if (mBossMode == 2)
    {
        mSummonCounter = RandRangeInt(150, 250);
    }

    mTargetRow = mBoard->PickRowForNewZombie(ZombieType::ZOMBIE_NORMAL);
    const char* aTrackName;
    switch (mTargetRow)
    {
    case 0:     aTrackName = "anim_spawn_1";    break;
    case 1:     aTrackName = "anim_spawn_2";    break;
    case 2:     aTrackName = "anim_spawn_3";    break;
    case 3:     aTrackName = "anim_spawn_4";    break;
    case 4:     aTrackName = "anim_spawn_5";    break;
#ifdef DO_FIX_BUGS
    default:    aTrackName = "anim_spawn_5";    break;  // 泳池场景放僵尸崩溃的一种妥协的修复方式（不修改动画时）
#else
    default:    TOD_ASSERT();                   break;
#endif
    }
    PlayZombieReanim(aTrackName, ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 20, 12.0f);

    mApp->PlayFoley(FoleyType::FOLEY_HYDRAULIC_SHORT);
}








//0x534DC0
void Zombie::BossSpawnContact()
{
    ZombieType aZombieType;

    if (mZombieAge < 3500)
    {
        aZombieType = ZombieType::ZOMBIE_NORMAL;
    }
    else if (mZombieAge < 8000)
    {
        aZombieType = ZombieType::ZOMBIE_TRAFFIC_CONE;
    }
    else if (mZombieAge < 12500)
    {
        aZombieType = ZombieType::ZOMBIE_PAIL;
    }
    else
    {
        int aZombieTypeCount = LENGTH(gBossZombieList);

        if (mTargetRow == 0)
        {

            TOD_ASSERT(gBossZombieList[aZombieTypeCount - 1] == ZOMBIE_GARGANTUAR);  // 断言原文照测试版 51F940
            aZombieTypeCount--;
        }

        aZombieType = (ZombieType)TodPickFromArray((int*)gBossZombieList, aZombieTypeCount);
    }

    Zombie* aZombie = mBoard->AddZombieInRow(aZombieType, mTargetRow, 0);
    aZombie->mPosX = 600.0f;
}






//0x534E30
void Zombie::BossStompAttack()
{
    RemoveColdEffects();
    mZombiePhase = ZombiePhase::PHASE_BOSS_STOMPING;
    mBossStompCounter = RandRangeInt(5500, 6500);

    int aRowsCount = 0;
    int aRowArray[4];
    for (int i = 0; i < 4; i++)
    {
        if (BossCanStompRow(i))
        {
            aRowArray[aRowsCount] = i;
            aRowsCount++;
        }
    }

    if (aRowsCount == 0)
        return;

    mTargetRow = TodPickFromArray(aRowArray, aRowsCount);

    const char* aTrackName;
    switch (mTargetRow)
    {
    case 0:     aTrackName = "anim_stomp_1";    break;
    case 1:     aTrackName = "anim_stomp_2";    break;
    case 2:     aTrackName = "anim_stomp_3";    break;
    case 3:     aTrackName = "anim_stomp_4";    break;
    default:    TOD_ASSERT();                   break;
    }
    PlayZombieReanim(aTrackName, ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 20, 12.0f);
    mApp->PlayFoley(FoleyType::FOLEY_HYDRAULIC_SHORT);
}


//0x534F60
bool Zombie::BossCanStompRow(int theRow)
{
    for (Plant* aPlant = NULL; mBoard->IteratePlants(aPlant); )
    {
        if (aPlant->NotOnGround())
        {
            continue;
        }

        if (aPlant->mRow < theRow ||
            aPlant->mRow > theRow + 1 ||
            aPlant->mPlantCol < 5)
        {
            continue;
        }

        return true;
    }

    return false;
}

void Zombie::BossStompContact()  //0x534FF0
{
    for (Plant* aPlant = NULL; mBoard->IteratePlants(aPlant); )
    {


        if (aPlant->mRow >= mTargetRow && aPlant->mRow <= mTargetRow + 1 && aPlant->mPlantCol >= 5)
        {



            aPlant->Squish();
        }
    }
    mBoard->ShakeBoard(1, 4);
    mApp->PlayFoley(FoleyType::FOLEY_THUMP);
}

void Zombie::BossBungeeAttack()  //0x5350C0
{
    RemoveColdEffects();
    mZombiePhase = ZombiePhase::PHASE_BOSS_BUNGEES_ENTER;

    mBossBungeeCounter = RandRangeInt(4000, 5000);

    mTargetCol = RandRangeInt(0, 2);











    PlayZombieReanim("anim_bungee_1_enter", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 20, 12.0f);
    mApp->PlayFoley(FoleyType::FOLEY_HYDRAULIC_SHORT);
    mApp->PlayFoley(FoleyType::FOLEY_BUNGEE_SCREAM);
}

void Zombie::BossBungeeSpawn()  //0x5351F0
{
    mZombiePhase = ZombiePhase::PHASE_BOSS_BUNGEES_DROP;

    for (int i = 0; i < NUM_BOSS_BUNGEES; i++)
    {
        Zombie* aZombie = mBoard->AddZombieInRow(ZombieType::ZOMBIE_BUNGEE, 0, 0);
        aZombie->PickBungeeZombieTarget(mTargetCol + i);
        aZombie->mAltitude = aZombie->mPosY - 50.0f;  // [1051] 原为 30
        mFollowerZombieID[i] = mBoard->ZombieGetID(aZombie);
    }
}

void Zombie::BossBungeeLeave()  //0x5352B0
{
    mZombiePhase = ZombiePhase::PHASE_BOSS_BUNGEES_LEAVE;

    for (int i = 0; i < NUM_BOSS_BUNGEES; i++)
    {
        Zombie* aZombie = mBoard->ZombieTryToGet(mFollowerZombieID[i]);
        if (aZombie && aZombie->mButteredCounter > 0)
        {
            aZombie->DieWithLoot();
        }
    }

    PlayZombieReanim("anim_bungee_1_leave", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 20, 18.0f);
}


//0x535340
bool Zombie::BossAreBungeesDone()
{
    int aBungeesRemaining = 0;

    for (int i = 0; i < NUM_BOSS_BUNGEES; i++)
    {
        Zombie* aZombie = mBoard->ZombieTryToGet(mFollowerZombieID[i]);
        if (aZombie)
        {
            if (aZombie->mZombiePhase == ZombiePhase::PHASE_BUNGEE_RISING)
            {
                return true;
            }


            aBungeesRemaining++;
        }
    }


    if (aBungeesRemaining == 0)
        return true;
    return false;


}

void Zombie::BossHeadAttack()  //0x5353A0
{
    mZombiePhase = ZombiePhase::PHASE_BOSS_HEAD_ENTER;
    mBossHeadCounter = RandRangeInt(4000, 5000);
    PlayZombieReanim("anim_head_enter", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 20, 12.0f);
    mApp->PlayFoley(FoleyType::FOLEY_HYDRAULIC_SHORT);
}
void Zombie::BossHeadSpit()  //0x535440
{
    Reanimation* aFireBallReanim = mApp->ReanimationTryToGet(mBossFireBallReanimID);
    if (aFireBallReanim)
    {
        aFireBallReanim->ReanimationDie();
        mBossFireBallReanimID = ReanimationID::REANIMATIONID_NULL;
    }
    mZombiePhase = ZombiePhase::PHASE_BOSS_HEAD_SPIT;
#ifdef DO_FIX_BUGS
    mFireballRow = RandRangeInt(0, mBoard->StageHas6Rows() ? 5 : 4);  // 泳池僵王兼容
#else
    mFireballRow = RandRangeInt(0, 4);
#endif
    mIsFireBall = RandRangeInt(0, 1) == 0;
    const char* aTrackName;
    switch (mFireballRow)
    {
    case 0:     aTrackName = "anim_head_attack_1";      break;
    case 1:     aTrackName = "anim_head_attack_2";      break;
    case 2:     aTrackName = "anim_head_attack_3";      break;
    case 3:     aTrackName = "anim_head_attack_4";      break;
    case 4:     aTrackName = "anim_head_attack_5";      break;
#ifdef DO_FIX_BUGS
    default:    aTrackName = "anim_head_attack_5";      break;  // 泳池场景吐球的一种妥协的修复方式（不修改动画时）
#else
    default:    TOD_ASSERT();                           break;
#endif
    }
    PlayZombieReanim(aTrackName, ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 20, 12.0f);
    
    Reanimation* aBodyReanim = mApp->ReanimationGet(mBodyReanimID);
    if (mIsFireBall)
    {
        aBodyReanim->SetImageOverride("Boss_eyeglow_red", NULL);
        aBodyReanim->SetImageOverride("Boss_mouthglow_red", NULL);
    }
    else
    {
        aBodyReanim->SetImageOverride("Boss_eyeglow_red", IMAGE_REANIM_ZOMBIE_BOSS_EYEGLOW_BLUE);
        aBodyReanim->SetImageOverride("Boss_mouthglow_red", IMAGE_REANIM_ZOMBIE_BOSS_MOUTHGLOW_BLUE);
    }

    Reanimation* aHeadReanim = mApp->ReanimationTryToGet(mSpecialHeadReanimID);
    aHeadReanim->PlayReanim("anim_drive", ReanimLoopType::REANIM_LOOP, 20, 36.0f);
}

void Zombie::BossDestroyIceballInRow(int theRow)  //0x535630
{
    // 原为注解掉的这两行。测试版 51FB10 第 12027 行 cmp eax,[esi+148h] / jne（返回）。1051 535630 没有这个比较、也不读 theRow：
    //        LTCG 把这个判断搬到了呼叫点（Plant::BurnRow 466597 cmp ecx,[eax+148h]），BossDie 传的就是 mFireballRow（测试版 52A734）
    if (theRow != mFireballRow)
        return;

    Reanimation* aFireBallReanim = mApp->ReanimationTryToGet(mBossFireBallReanimID);
    if (aFireBallReanim && !mIsFireBall)
    {
        float aPosX = aFireBallReanim->mOverlayMatrix.m02 + 80.0f;
        float aPosY = aFireBallReanim->mOverlayMatrix.m12 + 80.0f;
        mApp->AddTodParticle(aPosX, aPosY, 400000, ParticleEffect::PARTICLE_ICEBALL_DEATH);

        aFireBallReanim->ReanimationDie();
        mBossFireBallReanimID = ReanimationID::REANIMATIONID_NULL;
        mBoard->RemoveParticleByType(ParticleEffect::PARTICLE_ICEBALL_TRAIL);
    }
}









//0x5356D0
void Zombie::BossDestroyFireball()
{
    Reanimation* aFireBallReanim = mApp->ReanimationTryToGet(mBossFireBallReanimID);
    if (aFireBallReanim && mIsFireBall)
    {
        float aPosX = aFireBallReanim->mOverlayMatrix.m02 + 80.0f;
        float aPosY = aFireBallReanim->mOverlayMatrix.m12 + 40.0f;
        for (int i = 0; i < 6; i++)
        {
            float aAngle = 2 * PI * i / 6 + PI / 2;
            Reanimation* aReanim = mApp->AddReanimation(aPosX + 60.0f * sin(aAngle), aPosY + 60.0f * cos(aAngle), 400000, ReanimationType::REANIM_JALAPENO_FIRE);
            aReanim->mAnimTime = 0.2f;
            aReanim->mLoopType = ReanimLoopType::REANIM_PLAY_ONCE_FULL_LAST_FRAME;
            aReanim->mAnimRate = RandRangeFloat(20.0f, 25.0f);
        }

        aFireBallReanim->ReanimationDie();
        mBossFireBallReanimID = ReanimationID::REANIMATIONID_NULL;
        mBoard->RemoveParticleByType(ParticleEffect::PARTICLE_FIREBALL_TRAIL);
    }
}
















//0x535870
void Zombie::BossHeadSpitEffect()
{
    // [1051] 原为两个分支里各写 mRenderOrder + 2。原版在判断 mIsFireBall 之前就算好、放在 ebp，两个分支共用：
    int aRenderOrder = mRenderOrder + 2;  //        535879 mov ebp,[edi+20h] / 53587C add ebp,2 / 53587F cmp byte ptr [edi+14Ch],0 / … / 535913 push ebp、5359C7 push ebp。结果相同。
    if (mIsFireBall)
    {
        Reanimation* aBodyReanim = mApp->ReanimationGet(mBodyReanimID);
        int aTrackIndex = aBodyReanim->FindTrackIndex("Boss_jaw");
        ReanimatorTransform aTransform;
        aBodyReanim->GetCurrentTransform(aTrackIndex, &aTransform);
        float aFlamePosX = mPosX + aTransform.mTransX + 100.0f;
        float aFlamePosY = mPosY + aTransform.mTransY + 50.0f;


        mApp->AddTodParticle(aFlamePosX, aFlamePosY, aRenderOrder, ParticleEffect::PARTICLE_ZOMBIE_BOSS_FIREBALL);
    }
    else
    {
        Reanimation* aBodyReanim = mApp->ReanimationGet(mBodyReanimID);
        int aTrackIndex = aBodyReanim->FindTrackIndex("Boss_jaw");
        ReanimatorTransform aTransform;
        aBodyReanim->GetCurrentTransform(aTrackIndex, &aTransform);

        float aFlamePosX = mPosX + aTransform.mTransX + 100.0f;
        float aFlamePosY = mPosY + aTransform.mTransY + 50.0f;

        TodParticleSystem* aParticle = mApp->AddTodParticle(aFlamePosX, aFlamePosY, aRenderOrder, ParticleEffect::PARTICLE_ZOMBIE_BOSS_FIREBALL);
        if (aParticle)
        {
            aParticle->OverrideImage(NULL, IMAGE_ZOMBIE_BOSS_ICEBALL_PARTICLES);
        }
    }

    mApp->PlayFoley(FoleyType::FOLEY_BOSSBOULDERATTACK);
}

void Zombie::BossHeadSpitContact()  //0x535A70
{
    TOD_ASSERT(!mApp->ReanimationTryToGet(mBossFireBallReanimID));

    float aPosX = 455.0f;  // 说明见档尾（Zombie::BossHeadSpitContact）
    float aPosY = mBoard->GetPosYBasedOnRow(550.0f, mFireballRow) + BOSS_BALL_OFFSET_Y;
    // 原为两支各写 mRenderOrder + 1。测试版 51FE10 第 12135 行（在 if 第 12142 行之前）就读 mRenderOrder（51FE72）：先存区域变量
    int aRenderOrder = mRenderOrder + 1;
    Reanimation* aFireBallReanim;
    if (mIsFireBall)
    {



        aFireBallReanim = mApp->AddReanimation(aPosX, aPosY, aRenderOrder, ReanimationType::REANIM_BOSS_FIREBALL);
        aFireBallReanim->PlayReanim("anim_form", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 0, 16.0f);
        aFireBallReanim->mIsAttachment = true;

        aFireBallReanim->AssignRenderGroupToTrack("additive", RENDER_GROUP_BOSS_FIREBALL_ADDITIVE);
        aFireBallReanim->AssignRenderGroupToTrack("superglow", RENDER_GROUP_BOSS_FIREBALL_ADDITIVE);
    }


    else
    {

        aFireBallReanim = mApp->AddReanimation(aPosX, aPosY, aRenderOrder, ReanimationType::REANIM_BOSS_ICEBALL);
        aFireBallReanim->PlayReanim("anim_form", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 0, 16.0f);
        aFireBallReanim->mIsAttachment = true;


        aFireBallReanim->AssignRenderGroupToTrack("ice_highlight", RENDER_GROUP_BOSS_FIREBALL_ADDITIVE);
    }


    mBossFireBallReanimID = mApp->ReanimationGetID(aFireBallReanim);
    // 原为 ReanimationTryToGet(…)->PlayReanim(…) 一句（那样先推 PlayReanim 的引数）。测试版 51FF37 先呼叫 ReanimationTryToGet（第 12165 行）、之后才推引数（第 12166 行）：具名的指标
    Reanimation* aHeadReanim = mApp->ReanimationTryToGet(mSpecialHeadReanimID);
    aHeadReanim->PlayReanim("anim_laugh", ReanimLoopType::REANIM_LOOP, 20, 18.0f);

    mApp->PlayFoley(FoleyType::FOLEY_HYDRAULIC_SHORT);
}

void Zombie::UpdateBossFireball()  //0x535C60
{
    Reanimation* aFireballReanim = mApp->ReanimationTryToGet(mBossFireBallReanimID);
    if (aFireballReanim == NULL)
        return;

    float aSpeed = aFireballReanim->GetTrackVelocity("_ground");
    aFireballReanim->mOverlayMatrix.m02 -= aSpeed;
    float aPosX = aFireballReanim->mOverlayMatrix.m02;
    float aPosY = mBoard->GetPosYBasedOnRow(aPosX + 75.0f, mFireballRow) + BOSS_BALL_OFFSET_Y;
    aFireballReanim->mOverlayMatrix.m12 = aPosY;

    if (aPosX < -180.0f)
    {
        aFireballReanim->ReanimationDie();
        mBossFireBallReanimID = ReanimationID::REANIMATIONID_NULL;
    }

    int aGridX = mBoard->PixelToGridX(aPosX + 75, aPosY);
    SquishAllInSquare(aGridX, mFireballRow, ZombieAttackType::ATTACKTYPE_DRIVE_OVER);

    // [1051] 原为 while (mBoard->IterateLawnMowers(aLawnMower))。原版这里把走访整个展开（别的 9 个调用端都是 call 41CA70）：
    //        535D53 mov eax,[ebx+4] / add eax,100h / test edi,edi / … / 535D75 test [ecx+44h],ebp（ebp = 0FFFF0000h）/ 535D7F cmp byte ptr [ecx+30h],0（mDead）/
    //        535D87 cmp dword ptr [ecx+2Ch],3。测试版 522B4E～522BC3 也是展开的，而 IterateLawnMowers 是 Board.cpp 的函数（40C640），测试版没有跨档内联：直接走访 mLawnMowers。结果相同。
    for (LawnMower* aLawnMower = NULL; mBoard->mLawnMowers.IterateNext(aLawnMower); )
    {
        if (!aLawnMower->mDead && aLawnMower->mMowerState != LawnMowerState::MOWER_SQUISHED && aLawnMower->mRow == mFireballRow && 
            aLawnMower->mPosX > aPosX && aLawnMower->mPosX < aPosX + 50.0f)
        {
            aLawnMower->SquishMower();
        }
    }

    if (mIsFireBall)
    {
        if (aFireballReanim->mLoopType == ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD && aFireballReanim->mLoopCount > 0)
        {
            aFireballReanim->PlayReanim("anim_role", ReanimLoopType::REANIM_LOOP, 0, 2.0f);
            aFireballReanim->mRenderOrder = Board::MakeRenderOrder(RenderLayer::RENDER_LAYER_PARTICLE, mFireballRow, 0);
        }

        if (aFireballReanim->mLoopType == ReanimLoopType::REANIM_LOOP && Rand(10) == 0)
        {
            float aBallPosX = aPosX + 100.0f + RandRangeFloat(0.0f, 20.0f);
            float aBallPosY = mBoard->GetPosYBasedOnRow(aBallPosX - 40.0f, mFireballRow) + 90.0f + RandRangeFloat(-50.0f, 0.0f);
            int aRenderPosition = Board::MakeRenderOrder(RenderLayer::RENDER_LAYER_GRAVE_STONE, mFireballRow, 6);
            mApp->AddTodParticle(aBallPosX, aBallPosY, aRenderPosition, ParticleEffect::PARTICLE_FIREBALL_TRAIL);
        }
    }
    else
    {
        if (aFireballReanim->mLoopType == ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD && aFireballReanim->mLoopCount > 0)
        {
            aFireballReanim->PlayReanim("anim_role", ReanimLoopType::REANIM_LOOP, 0, 2.0f);
            aFireballReanim->mRenderOrder = Board::MakeRenderOrder(RenderLayer::RENDER_LAYER_PARTICLE, mFireballRow, 0);
        }

        if (aFireballReanim->mLoopType == ReanimLoopType::REANIM_LOOP && Rand(10) == 0)
        {
            float aBallPosX = aPosX + 100.0f + RandRangeFloat(0.0f, 20.0f);
            float aBallPosY = mBoard->GetPosYBasedOnRow(aBallPosX - 40.0f, mFireballRow) + 90.0f + RandRangeFloat(-50.0f, 0.0f);
            int aRenderPosition = Board::MakeRenderOrder(RenderLayer::RENDER_LAYER_GRAVE_STONE, mFireballRow, 6);
            mApp->AddTodParticle(aBallPosX, aBallPosY, aRenderPosition, ParticleEffect::PARTICLE_ICEBALL_TRAIL);
        }
    }

    aFireballReanim->Update();
}




































































//0x535FB0
void Zombie::BossStartDeath()
{
    mZombiePhase = ZombiePhase::PHASE_BOSS_HEAD_LEAVE;
    PlayZombieReanim("anim_head_leave", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 0, 24.0f);

    mApp->AddTodParticle(700.0f, 150.0f, 400000, ParticleEffect::PARTICLE_BOSS_EXPLOSION);
    mApp->PlaySample(SOUND_BOSSEXPLOSION);
    mApp->PlayFoley(FoleyType::FOLEY_GARGANTUDEATH);
    BossDie();
}




















//0x536080
void Zombie::UpdateBoss()
{
    Reanimation* aBodyReanim = mApp->ReanimationTryToGet(mBodyReanimID);
    if (mApp->mGameScene == GameScenes::SCENE_LEVEL_INTRO)
    {
        if (aBodyReanim->ShouldTriggerTimedEvent(0.24f) || aBodyReanim->ShouldTriggerTimedEvent(0.79f))
        {
            mApp->PlayFoley(FoleyType::FOLEY_THUMP);
            mBoard->ShakeBoard(1, 4);
        }
        return;
    }

    Reanimation* aHeadReanim = mApp->ReanimationGet(mSpecialHeadReanimID);
    UpdateBossFireball();
    if (mIceTrapCounter == 0)
    {
        if (mSummonCounter > 0)
        {
            mSummonCounter--;
        }
        if (mBossBungeeCounter > 0)
        {
            mBossBungeeCounter--;
        }
        if (mBossStompCounter > 0)
        {
            mBossStompCounter--;
        }
        if (mBossHeadCounter > 0)
        {
            mBossHeadCounter--;
        }

        if (mChilledCounter > 0)
        {
            aHeadReanim->mAnimRate = 6.0f;
        }
        else if (aHeadReanim->mAnimRate == 0.0f)
        {
            aHeadReanim->mAnimRate = 12.0f;
        }
    }
    else
    {
        aHeadReanim->mAnimRate = 0.0f;
    }

    if (mZombiePhase == ZombiePhase::PHASE_BOSS_ENTER)
    {
        BossPlayIdle();
    }
    else if (mZombiePhase == ZombiePhase::PHASE_BOSS_IDLE)
    {
        if (mBodyHealth == 1)
        {
            PlayDeathAnim(0U);
            return;
        }

        if (mPhaseCounter > 0)
            return;

        int aDamageIndex = GetBodyDamageIndex();
        if (aDamageIndex != mBossMode)
        {
            mBossMode = aDamageIndex;
            if (mBossMode == 1)  // 进入一级损伤后，立即释放一次蹦极僵尸
            {
                BossBungeeAttack();
            }
            else  // 进入二级损伤后，立即进行一次砸车
            {
                BossRVAttack();
            }
        }
        else if (mBossStompCounter == 0)
        {
            BossStompAttack();
        }
        else if (mBossBungeeCounter == 0)
        {
#if defined(_DEBUG) || defined(BETA_BUILD)  // 测试版 52CC90 第 12411 行 call LawnApp::IsAdventureMode（别的档的函数，测试版不内联）并算出 4 或 2，第 12419 行才是 Rand，中间七行没有程序码：原文多半先用 if／else 设区域变量（这样写时测试版模式的机器码不变），不是下面这样的一句
            if (Rand(mApp->IsAdventureMode() ? 4 : 2) == 0)  // 1/2 概率砸车（冒险模式为 1/4 概率），否则释放蹦极僵尸
#else
            if (Rand(mApp->mGameMode == GameMode::GAMEMODE_ADVENTURE ? 4 : 2) == 0)  // 1/2 概率砸车（冒险模式为 1/4 概率），否则释放蹦极僵尸  [1051] 原为 Rand(mApp->IsAdventureMode() ? 4 : 2)。原版 5362B0 mov ecx,[edi] / 5362B2 xor eax,eax / 5362B4 cmp [ecx+7F8h],eax / sete al / 5362BD lea eax,[eax+eax+2]。IsAdventureMode 内联在引数的 ?: 里会多出 test al,al / setne（单档实验），所以这里直接比较 mGameMode；写成 if／else、条件用 IsAdventureMode() 时编出来相同（对照建置）。结果相同。
#endif
            {
                mBossBungeeCounter = RandRangeInt(4000, 5000);
                BossRVAttack();
            }
            else
            {
                BossBungeeAttack();
            }
        }
        else if (mBossHeadCounter == 0)
        {
            BossHeadAttack();
        }
        else if (mSummonCounter == 0)
        {
            BossSpawnAttack();
        }
        else
        {
            mPhaseCounter = RandRangeInt(100, 200);
        }
    }
    else if (mZombiePhase == ZombiePhase::PHASE_BOSS_SPAWNING)
    {
        if (aBodyReanim->ShouldTriggerTimedEvent(0.6f))
        {
            BossSpawnContact();
        }

        if (aBodyReanim->mLoopCount > 0)
        {
            BossPlayIdle();
        }
    }
    else if (mZombiePhase == ZombiePhase::PHASE_BOSS_STOMPING)
    {
        float aTrigger = 0.5f;
        if (mTargetRow >= 2)
        {
            aTrigger = 0.55f;
        }
        if (aBodyReanim->ShouldTriggerTimedEvent(aTrigger))
        {
            BossStompContact();
        }

        if (aBodyReanim->mLoopCount > 0)
        {
            BossPlayIdle();
        }
    }
    else if (mZombiePhase == ZombiePhase::PHASE_BOSS_BUNGEES_ENTER)
    {
        if (aBodyReanim->ShouldTriggerTimedEvent(0.4f))
        {
            BossBungeeSpawn();
        }
    }
    else if (mZombiePhase == ZombiePhase::PHASE_BOSS_BUNGEES_DROP)
    {
        if (BossAreBungeesDone())
        {
            BossBungeeLeave();
        }
    }
    else if (mZombiePhase == ZombiePhase::PHASE_BOSS_BUNGEES_LEAVE)
    {
        if (aBodyReanim->mLoopCount > 0)
        {
            BossPlayIdle();
        }
    }
    else if (mZombiePhase == ZombiePhase::PHASE_BOSS_DROP_RV)
    {
        if (aBodyReanim->ShouldTriggerTimedEvent(0.65f))
        {
            BossRVLanding();
        }

        if (aBodyReanim->mLoopCount > 0)
        {
            BossPlayIdle();
        }
    }
    else if (mZombiePhase == ZombiePhase::PHASE_BOSS_HEAD_ENTER)
    {
        if (GetBodyDamageIndex() == 2 && aBodyReanim->ShouldTriggerTimedEvent(0.37f))
        {
            ApplyBossSmokeParticles(true);
        }

        if (aBodyReanim->ShouldTriggerTimedEvent(0.55f))
        {
            mApp->PlayFoley(FoleyType::FOLEY_HYDRAULIC);
        }

        if (aBodyReanim->mLoopCount > 0)
        {
            mZombiePhase = ZombiePhase::PHASE_BOSS_HEAD_IDLE_BEFORE_SPIT;
            PlayZombieReanim("anim_head_idle", ReanimLoopType::REANIM_LOOP, 0, 12.0f);
            mPhaseCounter = 500;
        }
    }
    else if (mZombiePhase == ZombiePhase::PHASE_BOSS_HEAD_IDLE_BEFORE_SPIT)
    {
        if (mBodyHealth == 1)
        {
            BossStartDeath();
        }
        else if (mPhaseCounter == 0)
        {
            BossHeadSpit();
        }
    }
    else if (mZombiePhase == ZombiePhase::PHASE_BOSS_HEAD_SPIT)
    {
        if (aBodyReanim->ShouldTriggerTimedEvent(0.37f))
        {
            BossHeadSpitEffect();
        }

        if (aBodyReanim->ShouldTriggerTimedEvent(0.42f))
        {
            BossHeadSpitContact();
        }

        if (aBodyReanim->mLoopCount > 0)
        {
            aHeadReanim = mApp->ReanimationTryToGet(mSpecialHeadReanimID);
            aHeadReanim->PlayReanim("anim_idle", ReanimLoopType::REANIM_LOOP, 20, 18.0f);
            mZombiePhase = ZombiePhase::PHASE_BOSS_HEAD_IDLE_AFTER_SPIT;
            PlayZombieReanim("anim_head_idle", ReanimLoopType::REANIM_LOOP, 0, 12.0f);
            mPhaseCounter = 300;
        }
    }
    else if (mZombiePhase == ZombiePhase::PHASE_BOSS_HEAD_IDLE_AFTER_SPIT)
    {
        if (mBodyHealth == 1)
        {
            BossStartDeath();
        }
        else if (mPhaseCounter == 0)
        {
            mZombiePhase = ZombiePhase::PHASE_BOSS_HEAD_LEAVE;
            PlayZombieReanim("anim_head_leave", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 0, 12.0f);
        }
    }
    else if (mZombiePhase == ZombiePhase::PHASE_BOSS_HEAD_LEAVE)
    {
        if (aBodyReanim->ShouldTriggerTimedEvent(0.23f))
        {
            mChilledCounter = 0;
            UpdateAnimSpeed();
        }

        if (aBodyReanim->ShouldTriggerTimedEvent(0.48f) || aBodyReanim->ShouldTriggerTimedEvent(0.8f))
        {
            mApp->PlayFoley(FoleyType::FOLEY_THUMP);
        }

        if (aBodyReanim->mLoopCount > 0)
        {
            ApplyBossSmokeParticles(false);
            BossPlayIdle();
        }
    }
    else
    {
        TOD_ASSERT();
    }
}

void Zombie::BossDie()  //0x5366D0
{
    if (!IsOnBoard())
        return;



    Reanimation* aFireBallReanim = mApp->ReanimationTryToGet(mBossFireBallReanimID);

    if (aFireBallReanim)
    {
        aFireBallReanim->ReanimationDie();
        mBossFireBallReanimID = ReanimationID::REANIMATIONID_NULL;
        BossDestroyIceballInRow(mFireballRow);  // 原为 mTargetRow。测试版 52A734 mov ecx,[esi+148h]（mFireballRow）/ push ecx
        BossDestroyFireball();
    }

    mApp->mMusic->FadeOut(200);

    for (Zombie* aZombie = NULL; mBoard->IterateZombies(aZombie); )
    {
        if (aZombie == this)
        {
            continue;
        }

        if (aZombie->IsDeadOrDying())
        {
            continue;
        }

        aZombie->DieWithLoot();
    }

    RemoveColdEffects();
}

void Zombie::BossSetupReanim()  //0x5367F0
{
    Reanimation* aBodyReanim = mApp->ReanimationGet(mBodyReanimID);
    aBodyReanim->AssignRenderGroupToPrefix("Boss_innerleg", RENDER_GROUP_BOSS_BACK_LEG);
    aBodyReanim->AssignRenderGroupToPrefix("Boss_outerleg", RENDER_GROUP_BOSS_FRONT_LEG);
    aBodyReanim->AssignRenderGroupToPrefix("Boss_body2", RENDER_GROUP_BOSS_FRONT_LEG);

    aBodyReanim->AssignRenderGroupToPrefix("Boss_innerarm", RENDER_GROUP_BOSS_BACK_ARM);
    aBodyReanim->AssignRenderGroupToPrefix("Boss_RV", RENDER_GROUP_BOSS_BACK_ARM);

    Reanimation* aHeadReanim = mApp->AddReanimation(0.0f, 0.0f, 0, ReanimationType::REANIM_BOSS_DRIVER);
    aHeadReanim->PlayReanim("anim_idle", ReanimLoopType::REANIM_LOOP, 0, 18.0f);
    mSpecialHeadReanimID = mApp->ReanimationGetID(aHeadReanim);

    ReanimatorTrackInstance* aTrackInstance = aBodyReanim->GetTrackInstanceByName("Boss_head2");
    AttachEffect* aAttachEffect = AttachReanim(aTrackInstance->mAttachmentID, aHeadReanim, 28.0f, -84.0f);
    aBodyReanim->mFrameBasePose = 0;
    aAttachEffect->mDontDrawIfParentHidden = true;
    aAttachEffect->mOffset.m00 = 1.2f;
    aAttachEffect->mOffset.m11 = 1.2f;
}

void Zombie::DrawBossPart(Graphics* g, BossPart theBossPart)  //0x536940
{
    ZombieDrawPosition aDrawPos;
    GetDrawPos(aDrawPos);

    switch (theBossPart)
    {

    case BossPart::BOSS_PART_BACK_LEG:      DrawReanim(g, aDrawPos, RENDER_GROUP_BOSS_BACK_LEG);    break;



    case BossPart::BOSS_PART_FRONT_LEG:     DrawReanim(g, aDrawPos, RENDER_GROUP_BOSS_FRONT_LEG);   break;



    case BossPart::BOSS_PART_MAIN:          DrawReanim(g, aDrawPos, 0);                             break;



    case BossPart::BOSS_PART_BACK_ARM:      DrawBossBackArm(g, aDrawPos);                           break;



    case BossPart::BOSS_PART_FIREBALL:      DrawBossFireBall(g, aDrawPos);                          break;
    default:                                                                                        break;
    }
}

void Zombie::PreloadZombieResources(ZombieType theZombieType)  //0x5369E0
{
    const ZombieDefinition& aZombieDef = GetZombieDefinition(theZombieType);
    if (aZombieDef.mReanimationType != ReanimationType::REANIM_NONE)
    {
        ReanimatorEnsureDefinitionLoaded(aZombieDef.mReanimationType, true);
    }

    if (theZombieType == ZombieType::ZOMBIE_DIGGER)
    {
        ReanimatorEnsureDefinitionLoaded(ReanimationType::REANIM_DIGGER_DIRT, true);
        ReanimatorEnsureDefinitionLoaded(ReanimationType::REANIM_ZOMBIE_CHARRED_DIGGER, true);
    }

    else if (theZombieType == ZombieType::ZOMBIE_BOSS)
    {
        ReanimatorEnsureDefinitionLoaded(ReanimationType::REANIM_BOSS_DRIVER, true);
        ReanimatorEnsureDefinitionLoaded(ReanimationType::REANIM_BOSS_FIREBALL, true);
        ReanimatorEnsureDefinitionLoaded(ReanimationType::REANIM_BOSS_ICEBALL, true);

        for (int i = 0; i < LENGTH(gBossZombieList); i++)
        {
            const ZombieDefinition& aDef = GetZombieDefinition(gBossZombieList[i]);
            ReanimatorEnsureDefinitionLoaded(aDef.mReanimationType, true);
        }
    }
    else if (theZombieType == ZombieType::ZOMBIE_DANCER)
    {




        ReanimatorEnsureDefinitionLoaded(ReanimationType::REANIM_BACKUP_DANCER, true);
    }
    // [1051] 原为 else if (巨人) {…} else if (冰车) {…} else if (投石车) {…} 一条链。原版巨人那一段做完接着判断冰车（536A8B cmp esi,20h / jne 536AAE / … / 536AAE cmp esi,0Ch / jne 536ACA / … / 536ACA cmp esi,16h），
    //        前面三支（挖地、僵王、舞王）直接跳到最后（536A20、536A79 jmp 536ADB）。测试版的行号表里六个判断在第 12694、12700、12713、12719、12726、12732 行（每段之后空一行）。
    else  //        六个都写成并列的 if 时，测试版模式、不带 LTCG 的 1051 与整个建置（对照建置）的机器码都和这里的写法相同（类型值已知时编译器自己跳到最后），所以前三个有没有 else、这里要不要 else，由机器码分不出来。类型互斥，结果相同。
    {
        if (theZombieType == ZombieType::ZOMBIE_GARGANTUAR || theZombieType == ZombieType::ZOMBIE_REDEYE_GARGANTUAR)
        {
            ReanimatorEnsureDefinitionLoaded(ReanimationType::REANIM_IMP, true);
            ReanimatorEnsureDefinitionLoaded(ReanimationType::REANIM_ZOMBIE_CHARRED_IMP, true);
            ReanimatorEnsureDefinitionLoaded(ReanimationType::REANIM_ZOMBIE_CHARRED_GARGANTUAR, true);
        }

        if (theZombieType == ZombieType::ZOMBIE_ZAMBONI)
        {
            ReanimatorEnsureDefinitionLoaded(ReanimationType::REANIM_IMP, true);
            ReanimatorEnsureDefinitionLoaded(ReanimationType::REANIM_ZOMBIE_CHARRED_ZAMBONI, true);
        }

        else if (theZombieType == ZombieType::ZOMBIE_CATAPULT)
        {
            ReanimatorEnsureDefinitionLoaded(ReanimationType::REANIM_ZOMBIE_CHARRED_CATAPULT, true);
        }
    }
    ReanimatorEnsureDefinitionLoaded(ReanimationType::REANIM_PUFF, true);
    ReanimatorEnsureDefinitionLoaded(ReanimationType::REANIM_ZOMBIE_CHARRED, true);
    ReanimatorEnsureDefinitionLoaded(ReanimationType::REANIM_LAWN_MOWERED_ZOMBIE, true);
}
void Zombie::ApplyBossSmokeParticles(bool theEnable)  //0x536B00
{
    Reanimation* aBodyReanim = mApp->ReanimationTryToGet(mBodyReanimID);
    ReanimatorTrackInstance* aTrackInstance = aBodyReanim->GetTrackInstanceByName("Boss_head");
    AttachmentDetachCrossFadeParticleType(aTrackInstance->mAttachmentID, ParticleEffect::PARTICLE_ZAMBONI_SMOKE, NULL);

    if (theEnable)
    {

        TodParticleSystem* aParticle1 = mApp->AddTodParticle(0.0f, 0.0f, 0, ParticleEffect::PARTICLE_ZAMBONI_SMOKE);
        TodParticleSystem* aParticle2 = mApp->AddTodParticle(0.0f, 0.0f, 0, ParticleEffect::PARTICLE_ZAMBONI_SMOKE);
        if (aParticle1)
        {
            AttachEffect* aAttachEffect = aBodyReanim->AttachParticleToTrack("Boss_head", aParticle1, 120.0f, 30.0f);
            aAttachEffect->mDontDrawIfParentHidden = true;
            aAttachEffect->mDontPropogateColor = true;
        }
        if (aParticle2)
        {
            AttachEffect* aAttachEffect = aBodyReanim->AttachParticleToTrack("Boss_head", aParticle2, 205.0f, 58.0f);
            aAttachEffect->mDontDrawIfParentHidden = true;
            aAttachEffect->mDontPropogateColor = true;
        }

        if (mBodyHealth < mBodyMaxHealth / BOSS_FLASH_HEALTH_FRACTION)
        {
            TodParticleSystem* aParticle3 = mApp->AddTodParticle(0.0f, 0.0f, 0, ParticleEffect::PARTICLE_ZAMBONI_SMOKE);
            if (aParticle3)
            {
                AttachEffect* aAttachEffect = aBodyReanim->AttachParticleToTrack("Boss_head", aParticle3, 193.0f, 27.0f);
                aAttachEffect->mDontDrawIfParentHidden = true;
                aAttachEffect->mDontPropogateColor = true;
            }
        }
    }
}
bool Zombie::IsFireResistant()
{
    if (mZombieType == ZombieType::ZOMBIE_CATAPULT || mZombieType == ZombieType::ZOMBIE_ZAMBONI)  // 原为一句 return，四个条件用 || 连起来。测试版 5202C0 是两句（第 12782、12788 行），第二句的 mShieldType 读进 eax；四个条件写在一句里（return 或 if）时读进 ecx
    {
        return true;
    }


    if (mShieldType == ShieldType::SHIELDTYPE_DOOR || mShieldType == ShieldType::SHIELDTYPE_LADDER)
    {
        return true;
    }

    return false;
}

void Zombie::EnableMustache(bool theEnableMustache)  //0x536C90
{
    if (mFromWave == Zombie::ZOMBIE_WAVE_UI)
        return;

    if (!mHasHead)
    {
        return;
    }

    if (mZombieType == ZombieType::ZOMBIE_PEA_HEAD ||
        mZombieType == ZombieType::ZOMBIE_WALLNUT_HEAD ||
        mZombieType == ZombieType::ZOMBIE_TALLNUT_HEAD ||
        mZombieType == ZombieType::ZOMBIE_JALAPENO_HEAD ||
        mZombieType == ZombieType::ZOMBIE_GATLING_HEAD ||
        mZombieType == ZombieType::ZOMBIE_SQUASH_HEAD)  // 原为 Zombie::IsZombotany(mZombieType)
    {
        return;
    }

    Reanimation* aBodyReanim = mApp->ReanimationTryToGet(mBodyReanimID);

    if (aBodyReanim == NULL)
    {
        return;
    }

    if (!aBodyReanim->TrackExists("Zombie_mustache"))
    {
        return;
    }

    if (!theEnableMustache)  // [1051] 原为 if (theEnableMustache) { … switch (RandRangeInt(1, 3)) … } else { 隐藏 }。 原版“不启用”的那一支排在前面（536D06），随机数用 if / else if 逐个比较（536D38 cmp eax,1；536D4F cmp eax,2；536D6A cmp eax,3）
    {
        aBodyReanim->AssignRenderGroupToPrefix("Zombie_mustache", RENDER_GROUP_HIDDEN);
    }
    else
    {
        aBodyReanim->AssignRenderGroupToPrefix("Zombie_mustache", RENDER_GROUP_NORMAL);

        int aMustache = RandRangeInt(1, 3);
        if (aMustache == 1)
        {
            aBodyReanim->SetImageOverride("Zombie_mustache", NULL);
        }
        else if (aMustache == 2)
        {
            aBodyReanim->SetImageOverride("Zombie_mustache", IMAGE_REANIM_ZOMBIE_MUSTACHE2);
        }
        else if (aMustache == 3)
        {
            aBodyReanim->SetImageOverride("Zombie_mustache", IMAGE_REANIM_ZOMBIE_MUSTACHE3);
        }
    }
}

void Zombie::EnableFuture(bool theEnableFuture)  //0x536D90
{
    if (mFromWave == Zombie::ZOMBIE_WAVE_UI)
    {
        return;
    }

    if (mZombieType == ZombieType::ZOMBIE_PEA_HEAD ||  // [1051] 原为 Zombie::IsZombotany(mZombieType)（上游的函数，次序是 1Ah、1Bh、1Fh、1Ch、1Dh、1Eh，和 EnableMustache 536CAA 起相同）。原版这里的六个比较依枚举值顺序（536D9D 起 1Ah…1Fh）
        mZombieType == ZombieType::ZOMBIE_WALLNUT_HEAD ||
        mZombieType == ZombieType::ZOMBIE_JALAPENO_HEAD ||
        mZombieType == ZombieType::ZOMBIE_GATLING_HEAD ||
        mZombieType == ZombieType::ZOMBIE_SQUASH_HEAD ||
        mZombieType == ZombieType::ZOMBIE_TALLNUT_HEAD)
    {
        return;
    }

    Reanimation* aBodyReanim = mApp->ReanimationTryToGet(mBodyReanimID);

    if (aBodyReanim == NULL)
    {
        return;
    }

    if (aBodyReanim->mReanimationType != ReanimationType::REANIM_ZOMBIE)
    {
        return;
    }

    if (!theEnableFuture)  // [1051] 原为 if (theEnableFuture) { … } else { … }；原版“不启用”的那一支排在前面（536DF3 cmp; jne 之后紧接 SetImageOverride(…, NULL)）
    {
        aBodyReanim->SetImageOverride("anim_head1", NULL);
    }
    else
    {
        int aSunglassesIndex = (unsigned int)mBoard->ZombieGetID(this) % 4;
        Image* aImage;

        switch (aSunglassesIndex)
        {
        case 0:     aImage = IMAGE_REANIM_ZOMBIE_HEAD_SUNGLASSES1;      break;
        case 1:     aImage = IMAGE_REANIM_ZOMBIE_HEAD_SUNGLASSES2;      break;
        case 2:     aImage = IMAGE_REANIM_ZOMBIE_HEAD_SUNGLASSES3;      break;
        case 3:     aImage = IMAGE_REANIM_ZOMBIE_HEAD_SUNGLASSES4;      break;
        default:    TOD_ASSERT();                                       break;
        }

        aBodyReanim->SetImageOverride("anim_head1", aImage);
    }
}

void Zombie::EnableDance(bool theEnableDance)
{
    // [1051] 原为只有 if (!IsOnBoard()) return;。原版内联在 SetDanceMode 里先比 -3（ZOMBIE_WAVE_UI，41B067）再比 -2（41B06C），
    // 其余内联的 IsOnBoard 都是先比 -2；同 EnableMustache，先单独判断 ZOMBIE_WAVE_UI（IsOnBoard 对它本来也是 false）
    if (mFromWave == Zombie::ZOMBIE_WAVE_UI)
        return;

    if (!IsOnBoard())
        return;

    if (ZombieNotWalking() || IsDeadOrDying())
        return;

    if (mZombieType == ZombieType::ZOMBIE_NORMAL || mZombieType == ZombieType::ZOMBIE_TRAFFIC_CONE || mZombieType == ZombieType::ZOMBIE_PAIL)
    {
        StartWalkAnim(0);
    }
}

//0x536EA0
void Zombie::SetupWaterTrack(const char* theTrackName)
{
    Reanimation* aBodyReanim = mApp->ReanimationGet(mBodyReanimID);
    ReanimatorTrackInstance* aTrackInstance = aBodyReanim->GetTrackInstanceByName(theTrackName);
    aTrackInstance->mIgnoreExtraAdditiveColor = true;
    aTrackInstance->mIgnoreColorOverride = true;
    aTrackInstance->mIgnoreClipRect = true;
}

void Zombie::ConvertToNormalZombie()  // 测试版 1014 的 515180（第 2131～2143 行），1029 的行号表在同一处空着第 2186～2202 行；1029 与 1051 的 exe 里没有这个函数
{
    StopZombieSound();
    mPosY = GetPosYBasedOnRow(mRow);
    mX = (int)mPosX;
    mY = (int)mPosY;

    mZombieType = ZombieType::ZOMBIE_NORMAL;
    mZombiePhase = ZombiePhase::PHASE_ZOMBIE_NORMAL;
    mZombieAttackRect = Rect(50, 0, 20, 115);

    mAnimFrames = 12;
    mAnimTicksPerFrame = 12;
    mPhaseCounter = 0;

    PickRandomSpeed();
}

// ======== 档尾的说明 ========
// 正文的行大多照测试版的行号表排，有些地方没有空行可放说明：那些说明写在这里，按函数分段，
// 正文原处的行尾有记号。
//
// ---- Zombie::PickBungeeZombieTarget ----
// [1051] 原为 if (CountBungeesTargetingSunFlowers() == mBoard->CountSunFlowers() - 1)。原版 5246B2 先 call CountBungeesTargetingSunFlowers、
//        5246BA mov esi,eax，之后才数向日葵（5246C6 sub eax,1 / cmp esi,eax），所以先存进区域变量。两者都只读，结果相同
// [1051] 原为 aAllowSunFlowerTarget 宣告在最前面。原版 5246BC mov byte ptr [esp+13h],1 在第一个 call 与 mov esi,eax 之后：宣告在 aBungeeCount 之后
//
// ---- Zombie::UpdateZombieJalapenoHead ----
// [1051] 原为注解：//Rect aPlantRect = aPlant->GetPlantRect();。变量没有人用，GetPlantRect 没有副作用，
//        原版也没有留下任何指令（5276E0 起直接比 mRow）；但循环里的 Rect 局部变量会让函数“需要 8 字节对齐”，
//        原版这个函数带 and esp,-8 / sub esp,8（5275C0～5275C6）；没有这一行时编不出来。行为不变。
//
// ---- Zombie::DrawZombie ----
//case ZombieType::ZOMBIE_DOG_WALKER:
// [1051] 原为 DrawZombieWithParts(g, theDrawPos); 原版 0x52BE80 对这 9 种僵尸什么都不做
// （跳转表直接跳到函数结尾；上游的 DrawZombieWithParts、DrawZombieHead 两个函数不在 1051 的 exe 里）
//
// ---- Zombie::DrawZombie #2 ----
// [1051] 原为 TOD_ASSERT()（DrawZombiePart 的调用被注解掉）。原版其余种类仍然调用 DrawZombiePart：
// 0x52BEAB call 0x52BF60，传入 this、mFrame、g、theDrawPos；图片（被调用端 xor ecx,ecx）与行（来源矩形 Y = 0）是固定的空指针与 0。
// 调用前还有一个判断：52BE97 cmp byte ptr [esp+0Ch],0（第 2 个参数所在栈位置的最低字节，不为 0 就跳过调用），
// 这里写成 default 那一支不设值的旗标 aDrawnWithParts（见函数开头的说明）。这个函数在正式版里不会被调用（所有僵尸都有 mBodyReanimID）。
//
// ---- Zombie::DrawDancerReanim ----
// [1051] 原为 aBodyReanim->Draw(g);（Reanimation::Draw 只是转调 DrawRenderGroup(g, RENDER_GROUP_NORMAL)）。测试版第 6549 行（51E729 push 0 / 51E72E call 46E410）直接呼叫 DrawRenderGroup；
//        Reanimation::Draw 在测试版是 Reanimator.cpp 的另一个函数（46ECE0），单档编译不能内联它。1051 的 52CF9F call 472E40（push 0 / push g）两种写法编出来相同。
//        写成 Draw(g) 并连结整个程式时，别的函数不同：ReanimationWidget::Draw、LawnMower::Draw、CursorObject::Draw 等多出 and esp,-8，DrawRenderGroup 自己反而没有；
//        原版 472E40 有 push ebp / mov ebp,esp / and esp,-8，ReanimationWidget::Draw 457B80 没有。推测和连结时的编译次序有关。行为不变。
//
//
//
// ---- Zombie::DrawReanim ----
//        52D098 fld [esi+14h] / fadd [esi+0Ch] / … / 52D0A4 fsub qword ptr [78.0] / 52D0AA fstp dword ptr [esp+18h] / fld dword ptr [esp+18h] / call __ftol2；
//        52D0B7 fld [esi+10h] / fsub qword ptr [200.0] / push eax / call __ftol2。
//        【极端情况下会改变行为】先把结果舍入到单精度再取整，与保留额外精度直接取整相比，在整数边界附近可能相差 1（不限于座标很大的时候）；尚未确认游戏中能否遇到这样的输入。
//
// ---- Zombie::GetDancerFrame ----
// [1051] 原为 if (mFromWave == Zombie::ZOMBIE_WAVE_UI || IsImmobilizied()) return 0;。原版回传 0 的那一块紧接在第一个比较后面，
//        内联的 IsImmobilizied 两个比较往回跳进它：52DF94 jne 52DF99 / 52DF96 xor eax,eax / ret / 52DFA0 jg 52DF96 / 52DFA9 jg 52DF96。结果相同。
//
// ---- Zombie::CheckSquish ----
// [1051] 原为 aPlant->mRow == mRow（mov eax,[esi+1Ch] / cmp eax,[ecx+1Ch]）。原版 52EDFA mov edx,[ecx+1Ch] / cmp edx,[esi+1Ch]（左边是自己的成员）。结果相同
// [1051] 原为 if (aPlant->mRow == mRow) { …; if (重叠 >= 20 && CanTargetPlant(…) && !IsSpiky()) { SquishAllInSquare(…); break; } }
// （IteratePlants 调用两份）。原版 52EDE0～52EE7A 只有一份 call 41C950：52EE04 jne 52EDE0、52EE46 jl、52EE55 je、
// 52EE5D je、52EE62 je 都直接跳回循环开头，52EE75 call 52E920 之后 52EE7A jmp 52EE7F 离开——每个条件各写一个 continue、
// 循环体最后一句是无条件的 break
//
// ---- Zombie::StopZombieSound ----
// [1051] 原为 mBoard（僵尸自己的成员）。原版 530868 mov ecx,[ebp] / mov edx,[ecx+768h] 与
// 5308D2 mov eax,[ebp] / mov edx,[eax+768h]：两处都是 mApp->mBoard。
// 【会改变行为】僵尸的 mBoard 为 NULL（图鉴等）而 mApp->mBoard 存在时，原版仍会走访场上的僵尸。
// 原为 aStopSound 宣告在 if 之前、StopFoley 只写一次在两支之后。测试版 521F10：8953 判断种类、8955 判断 mApp->mBoard，中间没有宣告的位置；
//        StopFoley 有两份（8978 走访之后、8983 没有 mBoard 的那一支，共用 push／call）。原版 5308E8 走访之后重读 mApp（mov ecx,[ebp]），
//        没有 mBoard 的那一支直接接到 5308EB：if 里与 else 里各写一次（结果相同）
//
// ---- Zombie::BossHeadSpitContact ----
// 原版两处 AddReanimation 都是 call（535AC5、535B26 call 453C30），引数在 535ABE 分支之前就放好。直接写 455.0f 时 LTCG 会内联它们，
// 经过具名的区域变量就不会（编译器的内联取舍，规则没有证明）。测试版 51FE10 的行号表在第 12130 行与 aPosY（第 12133 行）
// 之间有两行没有程序码：空行与常数的区域变量正好放得下
//
// ---- Zombie::DrawZombie #3 ----
//case ZombieType::ZOMBIE_PROPELLER: DrawZombiePart(g, IMAGE_PROPELLERZOMBIE, ZombieParts::PARTS_BODY, mFrame, theDrawPos); break;
//case ZombieType::ZOMBIE_POLEVAULTER: case ZombieType::ZOMBIE_DANCER: case ZombieType::ZOMBIE_BACKUP_DANCER: case ZombieType::ZOMBIE_DUCKY_TUBE: case ZombieType::ZOMBIE_SNORKEL: case ZombieType::ZOMBIE_ZAMBONI: case ZombieType::ZOMBIE_BOBSLED: case ZombieType::ZOMBIE_JACK_IN_THE_BOX: case ZombieType::ZOMBIE_BALLOON: case ZombieType::ZOMBIE_DIGGER: case ZombieType::ZOMBIE_POGO: case ZombieType::ZOMBIE_YETI: case ZombieType::ZOMBIE_BUNGEE: case ZombieType::ZOMBIE_CATAPULT: case ZombieType::ZOMBIE_GARGANTUAR: case ZombieType::ZOMBIE_IMP: case ZombieType::ZOMBIE_BOSS: TOD_ASSERT(); break;
//
// ---- 植物僵尸的六个比较（上游的 Zombie::IsZombotany） ----
// [1051] 上游有 Zombie::IsZombotany（六个比较），这里没有：测试版的 Zombie 类别没有这个成员，测试版 ZombieHitTest（40EA10）直接有这六个比较；原版的使用处也都是展开的比较（例：ApplyButter 53279A、InitZombieWavesSurvival 4257F3）。源码写成条件还是宏，看不出来
