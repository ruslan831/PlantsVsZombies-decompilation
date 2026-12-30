#include "Precompile.h"  //  成段的空行、行尾的说明和档尾的附录是为了让语句大多落在测试版 0.9.9.1029 行号表的行上（SetUnlockChallengeIndex、UpdateButtons、Update 等例外）。增删行数不影响 1051。
#include "GameButton.h"
#include "../../LawnApp.h"
#include "../System/Music.h"
#include "ChallengeScreen.h"
#include "../../Resources.h"
#include "../ToolTipWidget.h"
#include "../System/PlayerInfo.h"
#include "../../Sexy.TodLib/TodDebug.h"
#include "../../Sexy.TodLib/TodFoley.h"
#include "../../Sexy.TodLib/TodCommon.h"
#include "../../SexyAppFramework/Debug.h"
#include "../../Sexy.TodLib/TodStringFile.h"
#include "../../SexyAppFramework/WidgetManager.h"

ChallengeDefinition gChallengeDefs[NUM_CHALLENGE_MODES] = {
	{ GameMode::GAMEMODE_SURVIVAL_NORMAL_STAGE_1,              0,   ChallengePage::CHALLENGE_PAGE_SURVIVAL,    0,  0,  _S("[SURVIVAL_DAY_NORMAL]") },
	{ GameMode::GAMEMODE_SURVIVAL_NORMAL_STAGE_2,              1,   ChallengePage::CHALLENGE_PAGE_SURVIVAL,    0,  1,  _S("[SURVIVAL_NIGHT_NORMAL]") },
	{ GameMode::GAMEMODE_SURVIVAL_NORMAL_STAGE_3,              2,   ChallengePage::CHALLENGE_PAGE_SURVIVAL,    0,  2,  _S("[SURVIVAL_POOL_NORMAL]") },
	{ GameMode::GAMEMODE_SURVIVAL_NORMAL_STAGE_4,              3,   ChallengePage::CHALLENGE_PAGE_SURVIVAL,    0,  3,  _S("[SURVIVAL_FOG_NORMAL]") },
	{ GameMode::GAMEMODE_SURVIVAL_NORMAL_STAGE_5,              4,   ChallengePage::CHALLENGE_PAGE_SURVIVAL,    0,  4,  _S("[SURVIVAL_ROOF_NORMAL]") },
	{ GameMode::GAMEMODE_SURVIVAL_HARD_STAGE_1,                5,   ChallengePage::CHALLENGE_PAGE_SURVIVAL,    1,  0,  _S("[SURVIVAL_DAY_HARD]") },
	{ GameMode::GAMEMODE_SURVIVAL_HARD_STAGE_2,                6,   ChallengePage::CHALLENGE_PAGE_SURVIVAL,    1,  1,  _S("[SURVIVAL_NIGHT_HARD]") },
	{ GameMode::GAMEMODE_SURVIVAL_HARD_STAGE_3,                7,   ChallengePage::CHALLENGE_PAGE_SURVIVAL,    1,  2,  _S("[SURVIVAL_POOL_HARD]") },
	{ GameMode::GAMEMODE_SURVIVAL_HARD_STAGE_4,                8,   ChallengePage::CHALLENGE_PAGE_SURVIVAL,    1,  3,  _S("[SURVIVAL_FOG_HARD]") },
	{ GameMode::GAMEMODE_SURVIVAL_HARD_STAGE_5,                9,   ChallengePage::CHALLENGE_PAGE_SURVIVAL,    1,  4,  _S("[SURVIVAL_ROOF_HARD]") },
	{ GameMode::GAMEMODE_SURVIVAL_ENDLESS_STAGE_1,             10,  ChallengePage::CHALLENGE_PAGE_LIMBO,       3,  0,  _S("[SURVIVAL_DAY_ENDLESS]") },
	{ GameMode::GAMEMODE_SURVIVAL_ENDLESS_STAGE_2,             10,  ChallengePage::CHALLENGE_PAGE_LIMBO,       3,  1,  _S("[SURVIVAL_NIGHT_ENDLESS]") },
	{ GameMode::GAMEMODE_SURVIVAL_ENDLESS_STAGE_3,             10,  ChallengePage::CHALLENGE_PAGE_SURVIVAL,    2,  2,  _S("[SURVIVAL_POOL_ENDLESS]") },
	{ GameMode::GAMEMODE_SURVIVAL_ENDLESS_STAGE_4,             10,  ChallengePage::CHALLENGE_PAGE_LIMBO,       3,  2,  _S("[SURVIVAL_FOG_ENDLESS]") },
	{ GameMode::GAMEMODE_SURVIVAL_ENDLESS_STAGE_5,             10,  ChallengePage::CHALLENGE_PAGE_LIMBO,       3,  3,  _S("[SURVIVAL_ROOF_ENDLESS]") },
	{ GameMode::GAMEMODE_CHALLENGE_WAR_AND_PEAS,               0,   ChallengePage::CHALLENGE_PAGE_CHALLENGE,   0,  0,  _S("[WAR_AND_PEAS]") },
	{ GameMode::GAMEMODE_CHALLENGE_WALLNUT_BOWLING,            6,   ChallengePage::CHALLENGE_PAGE_CHALLENGE,   0,  1,  _S("[WALL_NUT_BOWLING]") },
	{ GameMode::GAMEMODE_CHALLENGE_SLOT_MACHINE,               2,   ChallengePage::CHALLENGE_PAGE_CHALLENGE,   0,  2,  _S("[SLOT_MACHINE]") },
	{ GameMode::GAMEMODE_CHALLENGE_RAINING_SEEDS,              3,   ChallengePage::CHALLENGE_PAGE_CHALLENGE,   0,  3,  _S("[ITS_RAINING_SEEDS]") },
	{ GameMode::GAMEMODE_CHALLENGE_BEGHOULED,                  1,   ChallengePage::CHALLENGE_PAGE_CHALLENGE,   0,  4,  _S("[BEGHOULED]") },
	{ GameMode::GAMEMODE_CHALLENGE_INVISIGHOUL,                8,   ChallengePage::CHALLENGE_PAGE_CHALLENGE,   1,  0,  _S("[INVISIGHOUL]") },
	{ GameMode::GAMEMODE_CHALLENGE_SEEING_STARS,               5,   ChallengePage::CHALLENGE_PAGE_CHALLENGE,   1,  1,  _S("[SEEING_STARS]") },
	{ GameMode::GAMEMODE_CHALLENGE_ZOMBIQUARIUM,               7,   ChallengePage::CHALLENGE_PAGE_CHALLENGE,   1,  2,  _S("[ZOMBIQUARIUM]") },
	{ GameMode::GAMEMODE_CHALLENGE_BEGHOULED_TWIST,            20,  ChallengePage::CHALLENGE_PAGE_CHALLENGE,   1,  3,  _S("[BEGHOULED_TWIST]") },
	{ GameMode::GAMEMODE_CHALLENGE_LITTLE_TROUBLE,             12,  ChallengePage::CHALLENGE_PAGE_CHALLENGE,   1,  4,  _S("[LITTLE_TROUBLE]") },
	{ GameMode::GAMEMODE_CHALLENGE_PORTAL_COMBAT,              15,  ChallengePage::CHALLENGE_PAGE_CHALLENGE,   2,  0,  _S("[PORTAL_COMBAT]") },
	{ GameMode::GAMEMODE_CHALLENGE_COLUMN,                     4,   ChallengePage::CHALLENGE_PAGE_CHALLENGE,   2,  1,  _S("[COLUMN_AS_YOU_SEE_EM]") },
	{ GameMode::GAMEMODE_CHALLENGE_BOBSLED_BONANZA,            17,  ChallengePage::CHALLENGE_PAGE_CHALLENGE,   2,  2,  _S("[BOBSLED_BONANZA]") },
	{ GameMode::GAMEMODE_CHALLENGE_SPEED,                      18,  ChallengePage::CHALLENGE_PAGE_CHALLENGE,   2,  3,  _S("[ZOMBIES_ON_SPEED]") },
	{ GameMode::GAMEMODE_CHALLENGE_WHACK_A_ZOMBIE,             16,  ChallengePage::CHALLENGE_PAGE_CHALLENGE,   2,  4,  _S("[WHACK_A_ZOMBIE]") },
	{ GameMode::GAMEMODE_CHALLENGE_LAST_STAND,                 21,  ChallengePage::CHALLENGE_PAGE_CHALLENGE,   3,  0,  _S("[LAST_STAND]") },
	{ GameMode::GAMEMODE_CHALLENGE_WAR_AND_PEAS_2,             0,   ChallengePage::CHALLENGE_PAGE_CHALLENGE,   3,  1,  _S("[WAR_AND_PEAS_2]") },
	{ GameMode::GAMEMODE_CHALLENGE_WALLNUT_BOWLING_2,          6,   ChallengePage::CHALLENGE_PAGE_CHALLENGE,   3,  2,  _S("[WALL_NUT_BOWLING_EXTREME]") },
	{ GameMode::GAMEMODE_CHALLENGE_POGO_PARTY,                 14,  ChallengePage::CHALLENGE_PAGE_CHALLENGE,   3,  3,  _S("[POGO_PARTY]") },
	{ GameMode::GAMEMODE_CHALLENGE_FINAL_BOSS,                 19,  ChallengePage::CHALLENGE_PAGE_CHALLENGE,   3,  4,  _S("[FINAL_BOSS]") },
	{ GameMode::GAMEMODE_CHALLENGE_ART_CHALLENGE_1,      0,   ChallengePage::CHALLENGE_PAGE_LIMBO,       0,  0,  _S("[ART_CHALLENGE_WALL_NUT]") },
	{ GameMode::GAMEMODE_CHALLENGE_SUNNY_DAY,                  1,   ChallengePage::CHALLENGE_PAGE_LIMBO,       0,  1,  _S("[SUNNY_DAY]") },
	{ GameMode::GAMEMODE_CHALLENGE_RESODDED,                   2,   ChallengePage::CHALLENGE_PAGE_LIMBO,       0,  2,  _S("[UNSODDED]") },
	{ GameMode::GAMEMODE_CHALLENGE_BIG_TIME,                   3,   ChallengePage::CHALLENGE_PAGE_LIMBO,       0,  3,  _S("[BIG_TIME]") },
	{ GameMode::GAMEMODE_CHALLENGE_ART_CHALLENGE_2,    4,   ChallengePage::CHALLENGE_PAGE_LIMBO,       0,  4,  _S("[ART_CHALLENGE_SUNFLOWER]") },
	{ GameMode::GAMEMODE_CHALLENGE_AIR_RAID,                   5,   ChallengePage::CHALLENGE_PAGE_LIMBO,       1,  0,  _S("[AIR_RAID]") },
	{ GameMode::GAMEMODE_CHALLENGE_ICE,                        6,   ChallengePage::CHALLENGE_PAGE_LIMBO,       1,  1,  _S("[ICE_LEVEL]") },
	{ GameMode::GAMEMODE_CHALLENGE_ZEN_GARDEN,                 7,   ChallengePage::CHALLENGE_PAGE_LIMBO,       1,  2,  _S("[ZEN_GARDEN]") },
	{ GameMode::GAMEMODE_CHALLENGE_HIGH_GRAVITY,               8,   ChallengePage::CHALLENGE_PAGE_LIMBO,       1,  3,  _S("[HIGH_GRAVITY]") },
	{ GameMode::GAMEMODE_CHALLENGE_GRAVE_DANGER,               11,  ChallengePage::CHALLENGE_PAGE_LIMBO,       1,  4,  _S("[GRAVE_DANGER]") },
	{ GameMode::GAMEMODE_CHALLENGE_SHOVEL,                     10,  ChallengePage::CHALLENGE_PAGE_LIMBO,       2,  0,  _S("[CAN_YOU_DIG_IT]") },
	{ GameMode::GAMEMODE_CHALLENGE_STORMY_NIGHT,               13,  ChallengePage::CHALLENGE_PAGE_LIMBO,       2,  1,  _S("[DARK_STORMY_NIGHT]") },
	{ GameMode::GAMEMODE_CHALLENGE_BUNGEE_BLITZ,               9,   ChallengePage::CHALLENGE_PAGE_LIMBO,       2,  2,  _S("[BUNGEE_BLITZ]") },
	{ GameMode::GAMEMODE_CHALLENGE_SQUIRREL,                   10,  ChallengePage::CHALLENGE_PAGE_LIMBO,       2,  3,  _S("Squirrel") },
	{ GameMode::GAMEMODE_TREE_OF_WISDOM,                       10,  ChallengePage::CHALLENGE_PAGE_LIMBO,       2,  4,  _S("Tree of Wisdom") },  // 【会改变行为】原为 "Tree Of Wisdom"：1051 的字符串是小写的 of（.rdata 657504，由这张表的 6A304C 指到），整个 exe 里没有大写 Of 的那一个
	{ GameMode::GAMEMODE_SCARY_POTTER_1,                       10,  ChallengePage::CHALLENGE_PAGE_PUZZLE,      0,  0,  _S("[SCARY_POTTER_1]") },
	{ GameMode::GAMEMODE_SCARY_POTTER_2,                       10,  ChallengePage::CHALLENGE_PAGE_PUZZLE,      0,  1,  _S("[SCARY_POTTER_2]") },
	{ GameMode::GAMEMODE_SCARY_POTTER_3,                       10,  ChallengePage::CHALLENGE_PAGE_PUZZLE,      0,  2,  _S("[SCARY_POTTER_3]") },
	{ GameMode::GAMEMODE_SCARY_POTTER_4,                       10,  ChallengePage::CHALLENGE_PAGE_PUZZLE,      0,  3,  _S("[SCARY_POTTER_4]") },
	{ GameMode::GAMEMODE_SCARY_POTTER_5,                       10,  ChallengePage::CHALLENGE_PAGE_PUZZLE,      0,  4,  _S("[SCARY_POTTER_5]") },
	{ GameMode::GAMEMODE_SCARY_POTTER_6,                       10,  ChallengePage::CHALLENGE_PAGE_PUZZLE,      1,  0,  _S("[SCARY_POTTER_6]") },
	{ GameMode::GAMEMODE_SCARY_POTTER_7,                       10,  ChallengePage::CHALLENGE_PAGE_PUZZLE,      1,  1,  _S("[SCARY_POTTER_7]") },
	{ GameMode::GAMEMODE_SCARY_POTTER_8,                       10,  ChallengePage::CHALLENGE_PAGE_PUZZLE,      1,  2,  _S("[SCARY_POTTER_8]") },
	{ GameMode::GAMEMODE_SCARY_POTTER_9,                       10,  ChallengePage::CHALLENGE_PAGE_PUZZLE,      1,  3,  _S("[SCARY_POTTER_9]") },
	{ GameMode::GAMEMODE_SCARY_POTTER_ENDLESS,                 10,  ChallengePage::CHALLENGE_PAGE_PUZZLE,      1,  4,  _S("[SCARY_POTTER_ENDLESS]") },
	{ GameMode::GAMEMODE_PUZZLE_I_ZOMBIE_1,                    11,  ChallengePage::CHALLENGE_PAGE_PUZZLE,      2,  0,  _S("[I_ZOMBIE_1]") },
	{ GameMode::GAMEMODE_PUZZLE_I_ZOMBIE_2,                    11,  ChallengePage::CHALLENGE_PAGE_PUZZLE,      2,  1,  _S("[I_ZOMBIE_2]") },
	{ GameMode::GAMEMODE_PUZZLE_I_ZOMBIE_3,                    11,  ChallengePage::CHALLENGE_PAGE_PUZZLE,      2,  2,  _S("[I_ZOMBIE_3]") },
	{ GameMode::GAMEMODE_PUZZLE_I_ZOMBIE_4,                    11,  ChallengePage::CHALLENGE_PAGE_PUZZLE,      2,  3,  _S("[I_ZOMBIE_4]") },
	{ GameMode::GAMEMODE_PUZZLE_I_ZOMBIE_5,                    11,  ChallengePage::CHALLENGE_PAGE_PUZZLE,      2,  4,  _S("[I_ZOMBIE_5]") },
	{ GameMode::GAMEMODE_PUZZLE_I_ZOMBIE_6,                    11,  ChallengePage::CHALLENGE_PAGE_PUZZLE,      3,  0,  _S("[I_ZOMBIE_6]") },
	{ GameMode::GAMEMODE_PUZZLE_I_ZOMBIE_7,                    11,  ChallengePage::CHALLENGE_PAGE_PUZZLE,      3,  1,  _S("[I_ZOMBIE_7]") },
	{ GameMode::GAMEMODE_PUZZLE_I_ZOMBIE_8,                    11,  ChallengePage::CHALLENGE_PAGE_PUZZLE,      3,  2,  _S("[I_ZOMBIE_8]") },
	{ GameMode::GAMEMODE_PUZZLE_I_ZOMBIE_9,                    11,  ChallengePage::CHALLENGE_PAGE_PUZZLE,      3,  3,  _S("[I_ZOMBIE_9]") },
	{ GameMode::GAMEMODE_PUZZLE_I_ZOMBIE_ENDLESS,              11,  ChallengePage::CHALLENGE_PAGE_PUZZLE,      3,  4,  _S("[I_ZOMBIE_ENDLESS]") },
	{ GameMode::GAMEMODE_UPSELL,                               10,  ChallengePage::CHALLENGE_PAGE_LIMBO,       3,  4,  _S("Upsell") },
	{ GameMode::GAMEMODE_INTRO,                                10,  ChallengePage::CHALLENGE_PAGE_LIMBO,       2,  3,  _S("Intro") }
};

























// 原为传回 ChallengeDefinition&。测试版 42D8A0 的修饰名是 ?GetChallengeDefinition@@YAABVChallengeDefinition@@H@Z（const&）
const ChallengeDefinition& GetChallengeDefinition(int theChallengeMode)
{
	TOD_ASSERT(theChallengeMode >= 0 && theChallengeMode < NUM_CHALLENGE_MODES);
	ChallengeDefinition& aDef = gChallengeDefs[theChallengeMode];
	TOD_ASSERT(aDef.mChallengeMode == theChallengeMode + GAMEMODE_SURVIVAL_NORMAL_STAGE_1);
	return aDef;  // [1051] 原为 return gChallengeDefs[theChallengeMode];（发行版里形参用两次）。原版内联 GetCurrentChallengeDef 的 7 处都把“模式 - 1”的 -1 折进位移（如 457D04、43B0E3、417F06、45602B）；前三处还另算 aDef 的位址（457D0B、43B0EA、417F0D）
}

ChallengeScreen::ChallengeScreen(LawnApp* theApp, ChallengePage thePage)  //0x42DAE0  // 名字照测试版 PDB：aChallengeMode→i
{
	mLockShakeX = 0;
	mLockShakeY = 0;
	mApp = theApp;
	mPageIndex = thePage;
	mClip = false;
	mCheatEnableChallenges = false;
	mUnlockState = UNLOCKING_OFF;
	mUnlockChallengeIndex = -1;
	mUnlockStateCounter = 0;
	TodLoadResources("DelayLoad_ChallengeScreen");

	mBackButton = MakeNewButton(ChallengeScreen::ChallengeScreen_Back, this, _S("[BACK_TO_MENU]"), NULL, Sexy::IMAGE_SEEDCHOOSER_BUTTON2, 
		Sexy::IMAGE_SEEDCHOOSER_BUTTON2_GLOW, Sexy::IMAGE_SEEDCHOOSER_BUTTON2_GLOW);
	mBackButton->mTextDownOffsetX = 1;
	mBackButton->mTextDownOffsetY = 1;
	mBackButton->mColors[ButtonWidget::COLOR_LABEL] = Color(42, 42, 90);
	mBackButton->mColors[ButtonWidget::COLOR_LABEL_HILITE] = Color(42, 42, 90);
	mBackButton->Resize(18, 568, 111, 26);

	for (int aPageIdx = CHALLENGE_PAGE_SURVIVAL; aPageIdx < MAX_CHALLANGE_PAGES; aPageIdx++)
	{
		// [1051] 原为先存 ButtonWidget* aPageButton 再经由它设定。原版 42DD4A 先存进 mPageButton[aPageIdx]，除了紧接的一句（42DD51 用 eax）都重读
		//        [ebp+4*edi+90h]（42DDE7、42DE36、42DE49、42DE5B、42DE6E、42DE86、42DED1、42DF21、42DF56；CHALLENGE_PAGE_LIMBO 那一支 42DD6F 读 [ebp+98h]）：经由数组元素设定
		mPageButton[aPageIdx] = new ButtonWidget(ChallengeScreen::ChallengeScreen_Page + aPageIdx, this);
		mPageButton[aPageIdx]->mDoFinger = true;
		if (aPageIdx == CHALLENGE_PAGE_LIMBO)
			mPageButton[aPageIdx]->mLabel = TodStringTranslate(_S("Limbo Page"));
		else
			mPageButton[aPageIdx]->mLabel = TodReplaceNumberString(_S("[PAGE_X]"), _S("{PAGE}"), aPageIdx);
		mPageButton[aPageIdx]->mButtonImage = Sexy::IMAGE_BLANK;
		mPageButton[aPageIdx]->mOverImage = Sexy::IMAGE_BLANK;
		mPageButton[aPageIdx]->mDownImage = Sexy::IMAGE_BLANK;
		mPageButton[aPageIdx]->SetFont(Sexy::FONT_BRIANNETOD12);
		mPageButton[aPageIdx]->mColors[ButtonWidget::COLOR_LABEL] = Color(255, 240, 0);
		mPageButton[aPageIdx]->mColors[ButtonWidget::COLOR_LABEL_HILITE] = Color(220, 220, 0);
		mPageButton[aPageIdx]->Resize(200 + 100 * aPageIdx, 540, 100, 75);
		if (!ShowPageButtons() || aPageIdx == CHALLENGE_PAGE_SURVIVAL || aPageIdx == CHALLENGE_PAGE_PUZZLE)
			mPageButton[aPageIdx]->mVisible = false;
	}

	for (int i = 0; i < NUM_CHALLENGE_MODES; i++)
	{
		const ChallengeDefinition& aChlDef = GetChallengeDefinition(i);   
		// 原为先存 ButtonWidget* aChallengeButton 再经由它设定。原版 42DFC6 mov [edi],eax 先存进数组元素，42DFCC、42DFE9、42E04B、42E050 每句重读 [edi]
		mChallengeButton[i] = new ButtonWidget(ChallengeScreen::ChallengeScreen_Mode + i, this);  // 测试版 42E63E～42E6D5 同样每句重读 [ebp]；mChallengeButton[] 只在这里写，Resize、MoreTrophiesNeeded 不改它，结果相同
		mChallengeButton[i]->mDoFinger = true;
		mChallengeButton[i]->mFrameNoDraw = true;
		if (aChlDef.mPage == CHALLENGE_PAGE_CHALLENGE || aChlDef.mPage == CHALLENGE_PAGE_LIMBO || aChlDef.mPage == CHALLENGE_PAGE_PUZZLE)
			mChallengeButton[i]->Resize(38 + aChlDef.mCol * 155, 93 + aChlDef.mRow * 119, 104, 115);
		else
			mChallengeButton[i]->Resize(38 + aChlDef.mCol * 155, 125 + aChlDef.mRow * 145, 104, 115);
		if (MoreTrophiesNeeded(i))
		{
			mChallengeButton[i]->mDoFinger = false;
			mChallengeButton[i]->mDisabled = true;
		}
	}

	mToolTip = new ToolTipWidget();
	mToolTip->mCenter = true;
	mToolTip->mVisible = false;
	UpdateButtons();
	
	if (mApp->mGameMode != GAMEMODE_UPSELL || mApp->mGameScene != SCENE_LEVEL_INTRO)
		mApp->mMusic->MakeSureMusicIsPlaying(MUSIC_TUNE_CHOOSE_YOUR_SEEDS);

	bool aIsIZombie = false;
	if (mPageIndex == CHALLENGE_PAGE_SURVIVAL && mApp->mPlayerInfo->mHasNewSurvival)
	{
		SetUnlockChallengeIndex(mPageIndex, false);
		mApp->mPlayerInfo->mHasNewSurvival = false;
	}
	else if (mPageIndex == CHALLENGE_PAGE_CHALLENGE && mApp->mPlayerInfo->mHasNewMiniGame)
	{
		SetUnlockChallengeIndex(mPageIndex, false);
		mApp->mPlayerInfo->mHasNewMiniGame = false;
	}
	// 原为 else if (mPageIndex == CHALLENGE_PAGE_PUZZLE) { if (…ScaryPotter) {…} else if (…IZombie) {…} }。测试版 42E130：四个 SetUnlockChallengeIndex
	//        在 206／211／216／221，各隔 5 行（=、}、else if、{），最后一个之后 222 是 =、223 是 }、224 就是函数的 }：两个解谜的判断各自一支 else if
	else if (mPageIndex == CHALLENGE_PAGE_PUZZLE && mApp->mPlayerInfo->mHasNewVasebreaker)
	{
		SetUnlockChallengeIndex(mPageIndex, false);
		mApp->mPlayerInfo->mHasNewVasebreaker = false;
	}
	else if (mPageIndex == CHALLENGE_PAGE_PUZZLE && mApp->mPlayerInfo->mHasNewIZombie)
	{
		SetUnlockChallengeIndex(mPageIndex, true);
		mApp->mPlayerInfo->mHasNewIZombie = false;
	}
}









//0x42E280 & 0x42E2A0
ChallengeScreen::~ChallengeScreen()
{
	delete mBackButton;
	for (int i = 0; i < NUM_CHALLENGE_MODES; i++) delete mChallengeButton[i];  // [1051] 原版先处理 72 个挑战按钮（42E2EF）、再处理 4 个页签（42E310）；上游的次序相反
	for (int i = 0; i < MAX_CHALLANGE_PAGES; i++) delete mPageButton[i];
	delete mToolTip;
}
bool ChallengeScreen::IsScaryPotterLevel(GameMode theGameMode)
{
	if (theGameMode >= GAMEMODE_SCARY_POTTER_1 && theGameMode <= GAMEMODE_SCARY_POTTER_ENDLESS)
		return true;
	return false;
}
bool ChallengeScreen::IsIZombieLevel(GameMode theGameMode)
{
	if (theGameMode >= GAMEMODE_PUZZLE_I_ZOMBIE_1 && theGameMode <= GAMEMODE_PUZZLE_I_ZOMBIE_ENDLESS)
		return true;
	return false;
}
void ChallengeScreen::SetUnlockChallengeIndex(ChallengePage thePage, bool aIsIZombie)  //0x42E3C0  // 名字照测试版 PDB：theIsIZombie→aIsIZombie
{
	mUnlockState = UNLOCKING_SHAKING;
	mUnlockStateCounter = 100;
	mUnlockChallengeIndex = 0;
	for (int aChallengeMode = 0; aChallengeMode < NUM_CHALLENGE_MODES; aChallengeMode++)
	{
		const ChallengeDefinition& aDef = GetChallengeDefinition(aChallengeMode);   
		if (aDef.mPage == thePage)
		{
			if (thePage != CHALLENGE_PAGE_PUZZLE || (!aIsIZombie && IsScaryPotterLevel(aDef.mChallengeMode)) || (aIsIZombie && IsIZombieLevel(aDef.mChallengeMode)))
			{
				if (AccomplishmentsNeeded(aChallengeMode) <= 0)
				{
					mUnlockChallengeIndex = aChallengeMode;
				}
			}
		}
	}
}







//0x42E440
int ChallengeScreen::MoreTrophiesNeeded(int aChallengeIndex)  // 名字照测试版 PDB：theChallengeIndex→aChallengeIndex
{
	const ChallengeDefinition& aDef = GetChallengeDefinition(aChallengeIndex);   
	if (mApp->mGameMode == GAMEMODE_UPSELL && mApp->mGameScene == SCENE_LEVEL_INTRO)
	{
		return aDef.mChallengeMode == GAMEMODE_CHALLENGE_FINAL_BOSS ? 1 : 0;
	}
	
	if (mApp->IsTrialStageLocked())
	{
		if (aDef.mPage == CHALLENGE_PAGE_PUZZLE && aDef.mChallengeMode >= GAMEMODE_SCARY_POTTER_4)  // [1051] 这三个条件原为 mPageIndex（目前页）；原版看的是该挑战所属的页
		{
			return aDef.mChallengeMode == GAMEMODE_SCARY_POTTER_4 ? 1 : 2;
		}
		else if (aDef.mPage == CHALLENGE_PAGE_CHALLENGE && aDef.mChallengeMode >= GAMEMODE_CHALLENGE_RAINING_SEEDS)  // [1051]
		{
			return aDef.mChallengeMode == GAMEMODE_CHALLENGE_RAINING_SEEDS ? 1 : 2;
		}
		else if (aDef.mPage == CHALLENGE_PAGE_SURVIVAL && aDef.mChallengeMode >= GAMEMODE_SURVIVAL_NORMAL_STAGE_4)  // [1051]
		{
			return aDef.mChallengeMode == GAMEMODE_SURVIVAL_NORMAL_STAGE_4 ? 1 : 2;
		}
	}

	// 原为 if (aDef.mPage == CHALLENGE_PAGE_PUZZLE) { if (IsScaryPotterLevel(…)) {…} else if (IsIZombieLevel(…)) {…} } else {…} 两层。
	//        原版 42E58F cmp esi,3 / jne 42E62B：解谜页但不是砸罐子时再比一次页数；42E5A1 ja 42E62B：两种都不是的解谜页走到最后那一段
	//        （上游在这里走到函数结尾、没有回传值）。测试版 42DB00 同；测试版第 283、318 行各一行，两个条件都在那一行里
	if (aDef.mPage == CHALLENGE_PAGE_PUZZLE && IsScaryPotterLevel(aDef.mChallengeMode))
	{
		int aLevelsCompleted = 0;
		for (int i = 0; i < NUM_CHALLENGE_MODES; i++)
		{
			// 原为 for (ChallengeDefinition& aSPDef : gChallengeDefs) 直接走访这张表。测试版 42DA50 第 289 行 call GetChallengeDefinition（另一个回圈 324 行同；1051 内联它，没有断言时就是取第 i 项）
			const ChallengeDefinition& aSPDef = GetChallengeDefinition(i);
			// 原为 if (IsScaryPotterLevel(…) && HasBeatenChallenge(…)) 一句。测试版 42DA50：291 种类的判断、296 HasBeatenChallenge、298 加一
			//        （中间 292～295 正好是 {、continue;、}、空行；另一个回圈 326／331／333 同）
			if (!IsScaryPotterLevel(aSPDef.mChallengeMode))
			{
				continue;
			}

			if (mApp->HasBeatenChallenge(aSPDef.mChallengeMode))
			{
				aLevelsCompleted++;
			}
		}

		if (aDef.mChallengeMode < GAMEMODE_SCARY_POTTER_4 || mApp->HasFinishedAdventure() || aLevelsCompleted < 3)
		{
			return ClampInt(aDef.mChallengeMode - GAMEMODE_SCARY_POTTER_1 - aLevelsCompleted, 0, 9);
		}
		else
		{
			return aDef.mChallengeMode == GAMEMODE_SCARY_POTTER_4 ? 1 : 2;
		}
	}
	else if (aDef.mPage == CHALLENGE_PAGE_PUZZLE && IsIZombieLevel(aDef.mChallengeMode))
	{
		int aLevelsCompleted = 0;
		for (int i = 0; i < NUM_CHALLENGE_MODES; i++)
		{
			const ChallengeDefinition& aIZDef = GetChallengeDefinition(i);  // 原为直接走访 gChallengeDefs（测试版 324 行 call GetChallengeDefinition）
			if (!IsIZombieLevel(aIZDef.mChallengeMode))
			{
				continue;
			}

			if (mApp->HasBeatenChallenge(aIZDef.mChallengeMode))
			{
				aLevelsCompleted++;
			}
		}

		if (aDef.mChallengeMode < GAMEMODE_PUZZLE_I_ZOMBIE_4 || mApp->HasFinishedAdventure() || aLevelsCompleted < 3)
		{
			return ClampInt(aDef.mChallengeMode - GAMEMODE_PUZZLE_I_ZOMBIE_1 - aLevelsCompleted, 0, 9);
		}
		else
		{
			return aDef.mChallengeMode == GAMEMODE_PUZZLE_I_ZOMBIE_4 ? 1 : 2;
		}
	}
	else
	{
		int aIdxInPage = aDef.mRow * 5 + aDef.mCol;
		// [1051] 原为 if ((挑战页 || 生存页) && !HasFinishedAdventure())。原版 42E634 cmp esi,1 / jne、42E64F test esi,esi / jne，
		//        两处各内联一次 HasFinishedAdventure（42E639、42E653），共用 42E668 的回传：两个 else if
		if (aDef.mPage == CHALLENGE_PAGE_CHALLENGE && !mApp->HasFinishedAdventure())
		{
			return aIdxInPage < 3 ? 0 : aIdxInPage == 3 ? 1 : 2;
		}
		else if (aDef.mPage == CHALLENGE_PAGE_SURVIVAL && !mApp->HasFinishedAdventure())
		{
			return aIdxInPage < 3 ? 0 : aIdxInPage == 3 ? 1 : 2;
		}
		else
		{
			int aNumTrophies = mApp->GetNumTrophies(aDef.mPage);
			if (aDef.mPage == CHALLENGE_PAGE_LIMBO)
			{
				return 0;
			}
			if (mApp->IsSurvivalEndless(aDef.mChallengeMode))
			{
				return 10 - aNumTrophies;
			}
			// [1051] 原为两页时 aNumTrophies += 3。原版 42E6AE～42E6C2：两页时 eax = 3，其他页 42E6BE 读没有写过的 [esp+10h]
			//        （入口 push ecx 留的格子），再 add ecx,eax：其他页加的是未初始化的区域变数（实际走不到）
			int aTrophiesOffset;
			if (aDef.mPage == CHALLENGE_PAGE_SURVIVAL || aDef.mPage == CHALLENGE_PAGE_CHALLENGE)
			{
				aTrophiesOffset = 3;
			}
			else
			{
				TOD_ASSERT();
			}
			aNumTrophies += aTrophiesOffset;

			// 原为 return aIdxInPage >= aNumTrophies ? aIdxInPage - aNumTrophies + 1 : 0;。原版 42E6C4 cmp edi,ecx / jl 42E587：
			//        不够时跳到和 LIMBO、ClampInt 共用的那一份 return 0；测试版第 393、395 行，函数最后第 399 行是 return 0（42DB7F）
			if (aIdxInPage >= aNumTrophies)
			{
				return aIdxInPage - aNumTrophies + 1;
			}
		}
	}

	return 0;
}
bool ChallengeScreen::ShowPageButtons()  //0x42E6E0
{
	if (mApp->mTodCheatKeys && mPageIndex != CHALLENGE_PAGE_SURVIVAL && mPageIndex != CHALLENGE_PAGE_PUZZLE)
	{
		return true;
	}


	return false;

}

void ChallengeScreen::UpdateButtons()  //0x42E710
{
	// [1051] 原为 mVisible = GetChallengeDefinition(…).mPage == mPageIndex;（编出来是 sete dl / mov [esi+54h],dl）。原版 42E73C je 到 42E744，
	//        42E73E 写 0、42E744 写 1：两支各写一次常数，不成立的一支紧接在判断后面，所以先写 != 的一支。结果相同
	for (int aChallengeMode = 0; aChallengeMode < NUM_CHALLENGE_MODES; aChallengeMode++)
	{
		 
		if (GetChallengeDefinition(aChallengeMode).mPage != mPageIndex)
			mChallengeButton[aChallengeMode]->mVisible = false;
		else
			mChallengeButton[aChallengeMode]->mVisible = true;
	}
	for (int aPage = 0; aPage < MAX_CHALLANGE_PAGES; aPage++)
	{
		// [1051] 原为先存进局部变量 aPageButton。原版写完颜色之后重读 mPageButton[aPage]（42E831 mov ecx,[edi]、42E878 mov eax,[edi]）再写 mDisabled。结果相同
		if (aPage == mPageIndex)
		{
			mPageButton[aPage]->mColors[ButtonWidget::COLOR_LABEL] = Color(64, 64, 64);
			mPageButton[aPage]->mDisabled = true;
		}
		else
		{
			mPageButton[aPage]->mColors[ButtonWidget::COLOR_LABEL] = Color(255, 240, 0);
			mPageButton[aPage]->mDisabled = false;
		}
	}
}

// 上游没有这个函数。测试版 42D940（ChallengeScreen.obj，行号 447～456；名字与签名照 PDB：?ChallengeModeRecordsTime@@YA_NW4GameMode@@@Z）。
//        测试版的 call 只在 Board::ZombiesWon 4144C2（DrawButton 42EE75 已内联）；1051 两处都内联：41354A（Board::ZombiesWon）、42EEB0（DrawButton）add reg,-1 / cmp reg,0Eh / ja。
//        判断的范围＝上游经由 SurvivalSaveScore 用的 IsSurvivalMode（1～15），逻辑不变
bool ChallengeModeRecordsTime(GameMode theGameMode)
{
	if (theGameMode >= GameMode::GAMEMODE_SURVIVAL_NORMAL_STAGE_1 && theGameMode <= GameMode::GAMEMODE_SURVIVAL_ENDLESS_STAGE_5)
	{
		return true;
	}
	else
	{
		return false;
	}
}

int ChallengeScreen::AccomplishmentsNeeded(int aChallengeIndex)  //0x42E8A0  // 名字照测试版 PDB：theChallengeIndex→aChallengeIndex
{
	int aTrophiesNeeded = MoreTrophiesNeeded(aChallengeIndex);
	GameMode aGameMode = GetChallengeDefinition(aChallengeIndex).mChallengeMode;
	if (mApp->IsSurvivalEndless(aGameMode) && aTrophiesNeeded <= 3 && mApp->GetNumTrophies(CHALLENGE_PAGE_SURVIVAL) < 10 &&
		mApp->HasFinishedAdventure() && !mApp->IsTrialStageLocked()) aTrophiesNeeded = 1;
	// [1051] 原为 ?: 运算式（编出来是 neg / sbb / not / and）。原版是分支（42E904 cmp byte [ebp+1CCh],0 / je 42E913 / 42E90E xor eax,eax / ret 4 / 42E913 mov eax,[esp+4] / ret 4）
	// [1051] 写成 if (…) return 0; 编出来仍是 neg / sbb；先把 aTrophiesNeeded 设成 0 再统一返回才是分支
	if (mCheatEnableChallenges)
		aTrophiesNeeded = 0;
	return aTrophiesNeeded;
}












//0x42E920
void ChallengeScreen::DrawButton(Graphics* g, int aChallengeIndex)  // 名字照测试版 PDB：theChallengeIndex→aChallengeIndex
{
	const ChallengeDefinition& aDef = GetChallengeDefinition(aChallengeIndex);   
	// [1051] 上游写在 if (mVisible) 里面。原版 42E95F～42E969 在判断 mVisible 的 je（42E971）之前就算好 aDef 并存进 [esp+1Ch]，42E96D 才存按钮；测试版 42E8C9 第 485 行先呼叫 GetChallengeDefinition、486 行才读按钮：所以写在 aChallengeButton 前面
	ButtonWidget* aChallengeButton = mChallengeButton[aChallengeIndex];
	if (aChallengeButton->mVisible)
	{
		int aPosX = aChallengeButton->mX;
		int aPosY = aChallengeButton->mY;
		if (aChallengeButton->mIsDown)
		{
			aPosX++;
			aPosY++;
		}

		if (AccomplishmentsNeeded(aChallengeIndex) <= 1)
		{
			// ============================================================================================
			// ▲ 绘制按钮上的小游戏图标
			// ============================================================================================
			if (aChallengeButton->mDisabled)
			{
				g->SetColor(Color(92, 92, 92));
				g->SetColorizeImages(true);
			}
			if (aChallengeIndex == mUnlockChallengeIndex)
			{
				if (mUnlockState == UNLOCKING_SHAKING)
				{
					g->SetColor(Color(92, 92, 92));
				}
				else if (mUnlockState == UNLOCKING_FADING)
				{
					int aColor = TodAnimateCurve(50, 25, mUnlockStateCounter, 92, 255, CURVE_LINEAR);
					g->SetColor(Color(aColor, aColor, aColor));
				}
				g->SetColorizeImages(true);
			}

			// [1051] 原为四个参数的 DrawImageCel(…, aDef.mChallengeIconIndex)。原版 42EA36～42EA79 两支各自压参数、共用 push ebp / xor edi,edi / call 587E80
			//        （五个参数的多载：theCelCol = 图标序号、theCelRow = 0）。两张缩略图都只有一行（resources.xml cols="22"／"11"），任何序号画的都相同
			if (mPageIndex == CHALLENGE_PAGE_SURVIVAL)
			{
				g->DrawImageCel(Sexy::IMAGE_SURVIVAL_THUMBNAILS, aPosX + 13, aPosY + 4, aDef.mChallengeIconIndex, 0);
			}
			else
			{
				g->DrawImageCel(Sexy::IMAGE_CHALLENGE_THUMBNAILS, aPosX + 13, aPosY + 4, aDef.mChallengeIconIndex, 0);
			}

			// ============================================================================================
			// ▲ 绘制小游戏按钮边框
			// ============================================================================================
			g->SetColorizeImages(false);
			// [1051] 上游把下面的条件先存进 aHighLight、写在 SetColorizeImages(false) 之前。原版 42EA82 call 之后，42EA87 才比 mIsOver、42EA93 再比 mUnlockChallengeIndex
			if (aChallengeButton->mIsOver && aChallengeIndex != mUnlockChallengeIndex) g->DrawImage(Sexy::IMAGE_CHALLENGE_WINDOW_HIGHLIGHT, aPosX - 6, aPosY - 2);  // 原为 bool aHighLight 加 ?: 画一次。测试版 42E9FB～42EA2B：第 537 行判断、539 行 HIGHLIGHT、543 行 WINDOW 与合并后的呼叫＝两支各写一次 DrawImage
			else g->DrawImage(Sexy::IMAGE_CHALLENGE_WINDOW, aPosX - 6, aPosY - 2);  // [1051] 原为两张图相反

			// ============================================================================================
			// ▲ 绘制小游戏的名称
			// ============================================================================================
			// [1051] 原为 aHighLight ? Color(250, 40, 40) : Color(42, 42, 90)。原版 42EAD3 先把 Color(42, 42, 90) 建在 [esp+20h]，
			//        42EADC 重读 mIsOver、42EAEB 再比 mUnlockChallengeIndex，成立才 42EB06 建 Color(250, 40, 40) 抄过去：先设再改写、条件再写一次
			Color aTextColor(42, 42, 90);
			if (aChallengeButton->mIsOver && aChallengeIndex != mUnlockChallengeIndex)
				aTextColor = Color(250, 40, 40);
			SexyString aName = TodStringTranslate(aDef.mChallengeName);
			// [1051] 原为 if (mDisabled || (解锁中 && UNLOCK_SHAKING)) 一句。原版 42EB48 先比 mUnlockChallengeIndex／mUnlockState，成立就 call 404300
			//        （operator=，没有内联）再 jmp 过第二个判断；42EB67 才比 mDisabled、内联的 assign(ptr, 1)：两个判断、各赋值一次
			if (aChallengeIndex == mUnlockChallengeIndex && mUnlockState == UNLOCKING_SHAKING)
			{
				aName = _S("?");
			}
			else if (aChallengeButton->mDisabled)
			{
				aName = _S("?");
			}

			int aNameLen = aName.size();
			if (aNameLen < 13)
			{
				TodDrawString(g, aName, aPosX + 52, aPosY + 96, Sexy::FONT_BRIANNETOD12, aTextColor, DS_ALIGN_CENTER);
			}
			else
			{
				// 先尝试在名称字符串的后半段取空格以将字符串分隔为两行，若后半段中无空格则在整个字符串中寻找空格
				int aHalfPos = aNameLen / 2 - 1; if (mPageIndex == CHALLENGE_PAGE_SURVIVAL && !aChallengeButton->mDisabled) aHalfPos = 7;  // 原为 ?: 一句。原版 42EBD1～42EBE8 先算 aNameLen / 2 - 1、再比 mPageIndex／mDisabled、成立才 mov eax,7（测试版 42EB37～42EB52：第 578 行算、580 行判断、582 行赋 7）
				const SexyChar* aSpacedChar = sexystrchr(aName.c_str() + aHalfPos, _S(' '));
				if (aSpacedChar == NULL)
				{
					aSpacedChar = sexystrchr(aName.c_str(), _S(' '));
				}

				// 分别计算取得两行文本的长度
				int aLine1Len = aNameLen;
				int aLine2Len = 0;
				if (aSpacedChar != NULL)
				{
					aLine1Len = aSpacedChar - aName.c_str();
					aLine2Len = aNameLen - aLine1Len - 1;
				}

				// 分别绘制两行文本字符串
				// [1051] 原为把 aName.substr(…) 直接写在引数里。原版 42ECA6 / 42ED09 mov edx,esi 传的是字符串自己的位址（具名局部变量），
				//        直接写在引数里时传的是 substr 回传的 eax：所以先存局部变量
				SexyString aLine1 = aName.substr(0, aLine1Len);
				TodDrawString(g, aLine1, aPosX + 52, aPosY + 88, Sexy::FONT_BRIANNETOD12, aTextColor, DS_ALIGN_CENTER);
				if (aLine2Len > 0)
				{
					SexyString aLine2 = aName.substr(aLine1Len + 1, aLine2Len);
					TodDrawString(g, aLine2, aPosX + 52, aPosY + 102, Sexy::FONT_BRIANNETOD12, aTextColor, DS_ALIGN_CENTER);
				}
			}

			// ============================================================================================
			// ▲ 绘制关卡锁定或关卡完成的贴图以及关卡最高记录的文本等
			// ============================================================================================
			int aRecord = mApp->mPlayerInfo->mChallengeRecords[aChallengeIndex];
			if (aChallengeIndex == mUnlockChallengeIndex)
			{
				// [1051] 原为 aLockImage 变量、一次绘制、aPosX + 24（整数）。原版 42ED66 两支各自 fld [0.7f] / fild / fadd qword [9.0]、[24.0]
				//        再加抖动（42EDB8 用 IMAGE_LOCK_OPEN、42EE04 用 IMAGE_LOCK），之后共用 SetColorizeImages(false)
				if (mUnlockState == UNLOCKING_FADING)
				{
					g->SetColor(Color(255, 255, 255, TodAnimateCurve(25, 0, mUnlockStateCounter, 255, 0, CURVE_LINEAR)));
					g->SetColorizeImages(true);
					TodDrawImageScaledF(g, Sexy::IMAGE_LOCK_OPEN, aPosX + 24.0f + mLockShakeX, aPosY + 9.0f + mLockShakeY, 0.7f, 0.7f);
				}
				else
				{
					TodDrawImageScaledF(g, Sexy::IMAGE_LOCK, aPosX + 24.0f + mLockShakeX, aPosY + 9.0f + mLockShakeY, 0.7f, 0.7f);
				}
				g->SetColorizeImages(false);
			}
			else if (aRecord > 0)
			{
				if (mApp->HasBeatenChallenge(aDef.mChallengeMode))
				{
					g->DrawImage(Sexy::IMAGE_MINIGAME_TROPHY, aPosX - 6, aPosY - 2);
				}
				else if (mApp->IsEndlessScaryPotter(aDef.mChallengeMode) || mApp->IsEndlessIZombie(aDef.mChallengeMode))  // [1051] 原为两段的内容对调；原版无尽解谜显示最长连胜
				{
					SexyString aAchievement = TodReplaceNumberString(_S("[LONGEST_STREAK]"), _S("{STREAK}"), aRecord);
					Rect aRect(aPosX, aPosY + 15, 96, 200);
					// [1051] 原为 Color::White。原版 42F040～42F080 另建 Color(255, 255, 255)（call 5643D0，中间夹着 aRect 的写入）
					TodDrawStringWrapped(g, aAchievement, aRect, Sexy::FONT_CONTINUUMBOLD14OUTLINE, Color(255, 255, 255), DS_ALIGN_CENTER);
					TodDrawStringWrapped(g, aAchievement, aRect, Sexy::FONT_CONTINUUMBOLD14, Color(255, 0, 0), DS_ALIGN_CENTER);
				}
				else if (ChallengeModeRecordsTime(aDef.mChallengeMode))  // [1051] 原为 IsSurvivalEndless()；原版全部 15 个生存模式都显示旗数。直接写两个比较会编成 cmp 1 / jl / cmp 0Fh / jg；原版 42EEB0 add edi,-1 / cmp edi,0Eh / ja＝内联的 ChallengeModeRecordsTime（同一个 1～15 范围）
				{
					SexyString aAchievement = mApp->Pluralize(aRecord, _S("[ONE_FLAG]"), _S("[COUNT_FLAGS]"));
					// [1051] 原为传 aAchievement、Color::White。原版 42EEED、42EF7B 由 c_str() 另建字符串（call 404450），42EF0D 建 Color(255, 255, 255)
					TodDrawString(g, aAchievement.c_str(), aPosX + 48, aPosY + 48, Sexy::FONT_CONTINUUMBOLD14OUTLINE, Color(255, 255, 255), DS_ALIGN_CENTER);
					TodDrawString(g, aAchievement.c_str(), aPosX + 48, aPosY + 48, Sexy::FONT_CONTINUUMBOLD14, Color(255, 0, 0), DS_ALIGN_CENTER);
				}
			}
			else if (aChallengeButton->mDisabled)
			{
				// [1051] 原为 aPosX + 24（整数）。原版 42F0E2 fild / fadd qword [9.0]、42F0FC fadd qword [24.0]
				TodDrawImageScaledF(g, Sexy::IMAGE_LOCK, aPosX + 24.0f, aPosY + 9.0f, 0.7f, 0.7f);
			}
		}
		else
		{
			g->DrawImage(Sexy::IMAGE_CHALLENGE_BLANK, aPosX, aPosY);
		}
	}
}





//0x42F160
void ChallengeScreen::Draw(Graphics* g)
{
	g->SetLinearBlend(true);

	g->DrawImage(Sexy::IMAGE_CHALLENGE_BACKGROUND, 0, 0);

	if (mPageIndex == CHALLENGE_PAGE_SURVIVAL)  // 说明见档尾（ChallengeScreen::Draw）
	{
		TodDrawString(g, _S("[PICK_AREA]"), 400, 58, Sexy::FONT_HOUSEOFTERROR28, Color(220, 220, 220), DS_ALIGN_CENTER);
	}
	else if (mPageIndex == CHALLENGE_PAGE_PUZZLE)
	{
		TodDrawString(g, _S("[SCARY_POTTER]"), 400, 58, Sexy::FONT_HOUSEOFTERROR28, Color(220, 220, 220), DS_ALIGN_CENTER);
	}
	else
	{
		TodDrawString(g, _S("[PICK_CHALLENGE]"), 400, 58, Sexy::FONT_HOUSEOFTERROR28, Color(220, 220, 220), DS_ALIGN_CENTER);
	}


	int aTrophiesGot = mApp->GetNumTrophies(mPageIndex);
	int aTrophiesTotal;  // [1051] 原为一串 ?:。原版 42F39A jne 42F49B（不是解谜页就跳过整个绘制）/ 42F3A0 mov ecx,12h，前两支 jmp 42F3A5：if 链各自赋值
	if (mPageIndex == CHALLENGE_PAGE_SURVIVAL)
	{
		aTrophiesTotal = 10;
	}
	else if (mPageIndex == CHALLENGE_PAGE_CHALLENGE)
	{
		aTrophiesTotal = 20;
	}
	else if (mPageIndex == CHALLENGE_PAGE_PUZZLE)

		aTrophiesTotal = 18;
	else
		aTrophiesTotal = 0;
	if (aTrophiesTotal > 0)
	{
		SexyString aTrophyString = StrFormat(_S("%d/%d"), aTrophiesGot, aTrophiesTotal);
		TodDrawString(g, aTrophyString, 739, 73, Sexy::FONT_DWARVENTODCRAFT15, Color(255, 240, 0), DS_ALIGN_CENTER);  // [1051] 原为 FONT_DWARVENTODCRAFT12
	}

	TodDrawImageScaledF(g, Sexy::IMAGE_TROPHY, 718, 26, 0.5f, 0.5f);

	for (int aChallengeMode = 0; aChallengeMode < NUM_CHALLENGE_MODES; aChallengeMode++)
	{
		DrawButton(g, aChallengeMode);
	}

	mToolTip->Draw(g);
}

void ChallengeScreen::Update()  //0x42F510
{
	Widget::Update();
	UpdateToolTip();

	if (mUnlockStateCounter > 0) mUnlockStateCounter--;
	if (mUnlockState == UNLOCKING_SHAKING)
	{
		if (mUnlockStateCounter == 0)
		{
			mApp->PlayFoley(FOLEY_PAPER);
			mUnlockState = UNLOCKING_FADING;
			mUnlockStateCounter = 50;
			mLockShakeX = 0;
			mLockShakeY = 0;
		}
		else
		{
			mLockShakeX = RandRangeFloat(-2, 2);
			mLockShakeY = RandRangeFloat(-2, 2);
		}
	}
	else if (mUnlockState == UNLOCKING_FADING && mUnlockStateCounter == 0)
	{
		mUnlockState = UNLOCKING_OFF;
		mUnlockStateCounter = 0;
		mUnlockChallengeIndex = -1;
	}

	MarkDirty();
}







//0x42F640
void ChallengeScreen::AddedToManager(WidgetManager* theWidgetManager)
{
	Widget::AddedToManager(theWidgetManager);
	AddWidget(mBackButton);
	for (int i = 0; i < NUM_CHALLENGE_MODES; i++) AddWidget(mChallengeButton[i]);  // [1051] 原版先挑战按钮（42F65F）、再页签（42F684）；上游的次序相反
	for (int i = 0; i < MAX_CHALLANGE_PAGES; i++) AddWidget(mPageButton[i]);
}









//0x42F6B0
void ChallengeScreen::RemovedFromManager(WidgetManager* theWidgetManager)
{
	Widget::RemovedFromManager(theWidgetManager);
	RemoveWidget(mBackButton);
	for (int i = 0; i < NUM_CHALLENGE_MODES; i++) RemoveWidget(mChallengeButton[i]);  // [1051] 原版先挑战按钮（42F6CF）、再页签（42F6F4）；上游的次序相反
	for (int i = 0; i < MAX_CHALLANGE_PAGES; i++) RemoveWidget(mPageButton[i]);
}









//0x42F720
void ChallengeScreen::ButtonPress(int theId)
{
	mApp->PlaySample(Sexy::SOUND_BUTTONCLICK);
}

void ChallengeScreen::ButtonDepress(int theId)  //0x42F740
{
	if (theId == ChallengeScreen::ChallengeScreen_Back)
	{
		mApp->KillChallengeScreen();
		mApp->DoBackToMain();
	}

	int aChallengeMode = theId - ChallengeScreen::ChallengeScreen_Mode;
	if (aChallengeMode >= 0 && aChallengeMode < NUM_CHALLENGE_MODES)
	{

		mApp->KillChallengeScreen();
		mApp->PreNewGame((GameMode)(aChallengeMode + 1), true);
	}

	int aPageIndex = theId - ChallengeScreen::ChallengeScreen_Page;
	if (aPageIndex >= 0 && aPageIndex < 4)
	{
		mPageIndex = (ChallengePage)aPageIndex;
		UpdateButtons();
	}
}
























//0x42F7E0
void ChallengeScreen::UpdateToolTip()
{
	if (!mApp->mWidgetManager->mMouseIn || !mApp->mActive)
	{
		mToolTip->mVisible = false;
		return;
	}

	for (int aChallengeMode = 0; aChallengeMode < NUM_CHALLENGE_MODES; aChallengeMode++)
	{
		const ChallengeDefinition& aDef = GetChallengeDefinition(aChallengeMode);   
		ButtonWidget* aChallengeButton = mChallengeButton[aChallengeMode];
		// [1051] 下面的位置判断原为 aChallengeButton->Contains(mLastMouseX, mLastMouseY)（右、下边界不含）；原版 42F877～42F89C 的右、下边界含等号（jg）
		// [1051] 原为条件里每次写 mApp->mWidgetManager->mLastMouse…。原版 42F866 读 mLastMouseX 之后、第一个比较的 jl 之前 42F871 就读了 mLastMouseY
		// [1051] 原为把 mVisible && mDisabled 写在下面条件的最前面。原版 42F846 cmp [edi+54h] / 42F84A je / 42F850 cmp [edi+56h] / je
		//        之后才读 mLastMouseX／Y（42F85A 起）：先判断这两项、不符合就 continue
		if (!aChallengeButton->mVisible || !aChallengeButton->mDisabled)
			continue;
		int aMouseX = mApp->mWidgetManager->mLastMouseX;
		int aMouseY = mApp->mWidgetManager->mLastMouseY;
		if (aMouseX >=aChallengeButton->mX && aMouseX <= aChallengeButton->mX + aChallengeButton->mWidth &&
			aMouseY >= aChallengeButton->mY && aMouseY <= aChallengeButton->mY + aChallengeButton->mHeight &&
			AccomplishmentsNeeded(aChallengeMode) <= 1)
		{
			mToolTip->mX = aChallengeButton->mWidth / 2 + aChallengeButton->mX;
			mToolTip->mY = aChallengeButton->mY;
			if (MoreTrophiesNeeded(aChallengeMode) > 0)
			{
				// [1051] 原为先宣告 SexyString aLabel、各支赋值，最后共用一次 SetLabel／mVisible = true／return。原版八支各自 push 字串 / call 404450
				//        建一个暂时字串（例外状态 0～7，42F9A0～42FAF0）；call SetLabel 有四份（42FA1F、42FA87、42FAD4、42FB02），解构、mov byte ptr [reg+64h],1、ret 4 的结尾有三份；
				//        42F8E8 cmp eax,3 / jne 42F90D 与 42F8FB 第二次比较之后，解谜页两种都不是时落到 42F90D 的 HasFinishedAdventure 判断：
				//        解谜页的两个条件各自写 &&
				if (mPageIndex == CHALLENGE_PAGE_PUZZLE && IsScaryPotterLevel(aDef.mChallengeMode))
				{
					if (!mApp->HasFinishedAdventure() && aDef.mChallengeMode == GAMEMODE_SCARY_POTTER_4)
					{
						mToolTip->SetLabel(_S("[FINISH_ADVENTURE_TOOLTIP]"));
						mToolTip->mVisible = true;
						return;
					}
					else
					{
						mToolTip->SetLabel(_S("[ONE_MORE_SCARY_POTTER_TOOLTIP]"));
						mToolTip->mVisible = true;
						return;
					}
				}
				else if (mPageIndex == CHALLENGE_PAGE_PUZZLE && IsIZombieLevel(aDef.mChallengeMode))
				{
					if (!mApp->HasFinishedAdventure() && aDef.mChallengeMode == GAMEMODE_PUZZLE_I_ZOMBIE_4)
					{
						mToolTip->SetLabel(_S("[FINISH_ADVENTURE_TOOLTIP]"));
						mToolTip->mVisible = true;
						return;
					}
					else
					{
						mToolTip->SetLabel(_S("[ONE_MORE_IZOMBIE_TOOLTIP]"));
						mToolTip->mVisible = true;
						return;
					}
				}
				else if (!mApp->HasFinishedAdventure() || mApp->IsTrialStageLocked())
				{
					mToolTip->SetLabel(_S("[FINISH_ADVENTURE_TOOLTIP]"));
					mToolTip->mVisible = true;
					return;
				}
				else if (mApp->IsSurvivalEndless(aDef.mChallengeMode))
				{
					mToolTip->SetLabel(_S("[10_SURVIVAL_TOOLTIP]"));
					mToolTip->mVisible = true;
					return;
				}
				else if (mPageIndex == CHALLENGE_PAGE_SURVIVAL)
				{
					mToolTip->SetLabel(_S("[ONE_MORE_SURVIVAL_TOOLTIP]"));
					mToolTip->mVisible = true;
					return;
				}
				else if (mPageIndex == CHALLENGE_PAGE_CHALLENGE)
				{
					mToolTip->SetLabel(_S("[ONE_MORE_CHALLENGE_TOOLTIP]"));
					mToolTip->mVisible = true;
					return;
				}
			} // end if (MoreTrophiesNeeded(aChallengeMode) > 0)
		} // end 需要显示标签的条件判断
	}

	mToolTip->mVisible = false;
}

//0x42FB50
// 上游写在 ChallengeScreen.h 的类别里。证据：① 原版 42FB50 是一个只有 ret 4 的函数，
//        位置紧跟在 ChallengeScreen::UpdateToolTip（42F7E0～42FB4A）之后、这个档带出来的 basic_string::substr（42FB60）之前；
//        写在类别里的话，关掉合并来连结时它排在 ChallengeScreen::ChallengeScreen 的前面。
//        ② 测试版行号表：KeyChar 是第 933～964 行，接在 UpdateToolTip（835～930）之后，是这个档的最后一个函数。
void ChallengeScreen::KeyChar(char theChar)  //        测试版这个函数有内容（170 个字节，行号 934～962 有指令），原版只剩 ret 4；测试版的内容写在下面的条件编译里
{
#if defined(_DEBUG) || defined(BETA_BUILD)  // 测试版 42DEF0 的除错键；1051 仍是空函数
	if (!mApp->mDebugKeysEnabled)
	{
		return;
	}
	TodTraceAndLog("Challenge cheat key '%c'", theChar);

	if (theChar == 'c' || theChar == 'C')
	{
		mCheatEnableChallenges = !mCheatEnableChallenges;

		for (int aChallengeMode = 0; aChallengeMode < NUM_CHALLENGE_MODES; aChallengeMode++)
		{
			if (mCheatEnableChallenges || !MoreTrophiesNeeded(aChallengeMode))
			{
				mChallengeButton[aChallengeMode]->mDoFinger = true;
				mChallengeButton[aChallengeMode]->mDisabled = false;
			}
			else
			{
				mChallengeButton[aChallengeMode]->mDoFinger = false;
				mChallengeButton[aChallengeMode]->mDisabled = true;
			}
		}
	}

	if (theChar == 'u')
	{
		SetUnlockChallengeIndex(mPageIndex, false);
	}
#endif
}

// ======== 档尾的说明 ========
// 正文的行大多照测试版的行号表排，有些地方没有空行可放说明：那些说明写在这里，按函数分段，
// 正文原处的行尾有记号。
//
// ---- ChallengeScreen::Draw ----
// [1051] 原为先用 ?: 选出 aTitleString 再画一次。原版三支各自 push 常数长度（0Bh／0Eh／10h）/ push 字串 / call 404330 建字串、
//        call 5643D0 建 Color、call TodStringTranslate（42F1C5、42F235、42F299，例外状态 0～5），之后才跳到共用的尾巴：三支各写一次 TodDrawString
