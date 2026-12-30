#include "Precompile.h"  //  机器码与测试版 0.9.9.1029 相同的函数，多数语句照测试版行号表的行号排（Update、ClearPlantsAndZombies、ZombieHasDescription、DrawIndex 有出入）；成段的空行、行尾的说明、档尾的附录都是为此。增删行数不影响 1051。
#include "../Board.h"
#include "../Plant.h"
#include "../Zombie.h"
#include "GameButton.h"
#include "../SeedPacket.h"
#include "../../LawnApp.h"
#include "AlmanacDialog.h"
#include "../../Resources.h"
#include "../System/Music.h"
#include "../../GameConstants.h"
#include "../System/PlayerInfo.h"
#include "../System/PoolEffect.h"
#include "../System/ReanimationLawn.h"
#include "../../Sexy.TodLib/TodStringFile.h"
#include "../../SexyAppFramework/WidgetManager.h"

bool gZombieDefeated[NUM_ZOMBIE_TYPES];  //[0x6A7178]  原为 = { false }（值相同：静态储存期本来就是零）。1051 的 6A7178 在没写初值的区段（Resources 的指针 6A71A0 起之前），写了零初值的变数在 6A9EA8 起另一个区段。测试版 6B0440（Almanac.obj，紧接在 Board 的 gShownMoreSunTutorial 之前，看不出区段）















//0x401010
AlmanacDialog::AlmanacDialog(LawnApp* theApp) : LawnDialog(theApp, NULL, DIALOG_ALMANAC, true, _S("Almanac"), _S(""), _S(""), BUTTONS_NONE)
{
	mApp = (LawnApp*)gSexyAppBase;
	mOpenPage = ALMANAC_PAGE_INDEX;
	mSelectedSeed = SEED_PEASHOOTER;
	mSelectedZombie = ZOMBIE_NORMAL;
	mZombie = NULL;
	mPlant = NULL;
	mDrawStandardBack = false;

	TodLoadResources("DelayLoad_Almanac");
	for (int i = 0; i < LENGTH(mZombiePerfTest); i++) mZombiePerfTest[i] = NULL;










	LawnDialog::Resize(0, 0, BOARD_WIDTH, BOARD_HEIGHT);

	mCloseButton = new GameButton(AlmanacDialog::ALMANAC_BUTTON_CLOSE);
	mCloseButton->SetLabel(_S("[CLOSE_BUTTON]"));
	mCloseButton->mButtonImage = Sexy::IMAGE_ALMANAC_CLOSEBUTTON;
	mCloseButton->mOverImage = Sexy::IMAGE_ALMANAC_CLOSEBUTTONHIGHLIGHT;
	mCloseButton->mDownImage = NULL;
	mCloseButton->SetFont(Sexy::FONT_BRIANNETOD12);
	mCloseButton->mColors[ButtonWidget::COLOR_LABEL] = Color(42, 42, 90);  // [1051] 原为 Color aColor = Color(42, 42, 90); 再指定四次。原版 401326、401358 等四处各自 call 5643D0 建一个暂时的 Color， 经由回传的 eax 复制（mov edx,[eax] …）：每次另建
	mCloseButton->mColors[ButtonWidget::COLOR_LABEL_HILITE] = Color(42, 42, 90);
	mCloseButton->Resize(676, 567, 89, 26);
	mCloseButton->mParentWidget = this;
	mCloseButton->mTextOffsetX = -8;
	mCloseButton->mTextOffsetY = 1;

	mIndexButton = new GameButton(AlmanacDialog::ALMANAC_BUTTON_INDEX);
	mIndexButton->SetLabel(_S("[ALMANAC_INDEX]"));
	mIndexButton->mButtonImage = Sexy::IMAGE_ALMANAC_INDEXBUTTON;
	mIndexButton->mOverImage = Sexy::IMAGE_ALMANAC_INDEXBUTTONHIGHLIGHT;
	mIndexButton->mDownImage = NULL;
	mIndexButton->SetFont(Sexy::FONT_BRIANNETOD12);
	mIndexButton->mColors[ButtonWidget::COLOR_LABEL] = Color(42, 42, 90);
	mIndexButton->mColors[ButtonWidget::COLOR_LABEL_HILITE] = Color(42, 42, 90);
	mIndexButton->Resize(32, 567, 164, 26);
	mIndexButton->mParentWidget = this;
	mIndexButton->mTextOffsetX = 8;
	mIndexButton->mTextOffsetY = 1;

	mPlantButton = new GameButton(AlmanacDialog::ALMANAC_BUTTON_PLANT);
	mPlantButton->SetLabel(_S("[VIEW_PLANTS]"));
	mPlantButton->mButtonImage = Sexy::IMAGE_SEEDCHOOSER_BUTTON;
	mPlantButton->mOverImage = NULL;
	mPlantButton->mDownImage = NULL;
	mPlantButton->mDisabledImage = Sexy::IMAGE_SEEDCHOOSER_BUTTON_DISABLED;
	mPlantButton->mOverOverlayImage = Sexy::IMAGE_SEEDCHOOSER_BUTTON_GLOW;
	mPlantButton->SetFont(Sexy::FONT_DWARVENTODCRAFT18YELLOW);
	mPlantButton->mColors[ButtonWidget::COLOR_LABEL] = Color::White;
	mPlantButton->mColors[ButtonWidget::COLOR_LABEL_HILITE] = Color::White;

	mPlantButton->Resize(130, 345, 156, 42);
	mPlantButton->mTextOffsetY = -1;
	mPlantButton->mParentWidget = this;

	mZombieButton = new GameButton(AlmanacDialog::ALMANAC_BUTTON_ZOMBIE);
	mZombieButton->SetLabel(_S("[VIEW_ZOMBIES]"));
	mZombieButton->Resize(487, 345, 210, 48);
	mZombieButton->mDrawStoneButton = true;
	mZombieButton->mParentWidget = this;

	SetPage(ALMANAC_PAGE_INDEX);


	if (!mApp->mBoard || !mApp->mBoard->mPaused)
	{
		mApp->mMusic->MakeSureMusicIsPlaying(MUSIC_TUNE_CHOOSE_YOUR_SEEDS);
	}
}

AlmanacDialog::~AlmanacDialog()  //0x401880 & 0x4018A0
{
	if (mCloseButton)	delete mCloseButton;
	if (mIndexButton)	delete mIndexButton;
	if (mPlantButton)	delete mPlantButton;
	if (mZombieButton)	delete mZombieButton;

	ClearPlantsAndZombies();
}

void AlmanacDialog::ClearPlantsAndZombies()  //0x401970
{
	if (mPlant)
	{
		mPlant->Die();
		delete mPlant;
		mPlant = NULL;
	}

	if (mZombie)
	{
		mZombie->DieNoLoot();
		delete mZombie;
		mZombie = NULL;
	}

	for (int i = 0; i < (int)LENGTH(mZombiePerfTest); i++)  // [1051] 原版是有号比较（cmp ebx,0x190; jl）
	{
		if (mZombiePerfTest[i] == NULL) break;  // [1051] 原版遇到第一个空指针就停（4019DB je 401A0A）；上游是跳过空指针、跑满 400 个
		if (mZombiePerfTest[i])
		{


			mZombiePerfTest[i]->DieNoLoot();
			delete mZombiePerfTest[i];
		}
		mZombiePerfTest[i] = NULL;
	}
}
void AlmanacDialog::RemovedFromManager(WidgetManager* theWidgetManager)  //0x401A10
{
	LawnDialog::RemovedFromManager(theWidgetManager);

	ClearPlantsAndZombies();












}


void AlmanacDialog::SetupPlant()  //0x401A30
{
	ClearPlantsAndZombies();

	float aPosX = ALMANAC_PLANT_POSITION_X;
	float aPosY = ALMANAC_PLANT_POSITION_Y;
	// [1051] 原为 else if 连成一串。原版 401A30：每一支做完都接着下一个比较（401A63、401A72、401A87、401A98），不跳到 401AAB——
	// 是五个各自独立的 if（和 Zombie::DoDaisies 5335A0 相同）；前两支被摺成常数、后三支是 fsub / fadd
	if (mSelectedSeed == SEED_TALLNUT)				aPosY += 18;
	if (mSelectedSeed == SEED_COBCANNON)			aPosX -= 40;
	if (mSelectedSeed == SEED_FLOWERPOT)			aPosY -= 20;
	if (mSelectedSeed == SEED_INSTANT_COFFEE)		aPosY += 20;
	if (mSelectedSeed == SEED_GRAVEBUSTER)			aPosY += 55;

	mPlant = new Plant();
	mPlant->mBoard = NULL;
	mPlant->mIsOnBoard = false;
	mPlant->PlantInitialize(0, 0, mSelectedSeed, SEED_NONE);
	mPlant->mX = aPosX;
	mPlant->mY = aPosY;
}

















//0x401B70
void AlmanacDialog::SetupZombie()
{
	ClearPlantsAndZombies();

	mZombie = new Zombie();
	mZombie->mBoard = NULL;
	mZombie->ZombieInitialize(0, mSelectedZombie, false, NULL, Zombie::ZOMBIE_WAVE_UI);
	mZombie->mPosX = ALMANAC_ZOMBIE_POSITION_X;
	mZombie->mPosY = ALMANAC_ZOMBIE_POSITION_Y;
}
















































//0x401BE0
void AlmanacDialog::SetPage(AlmanacPage thePage)
{
	mOpenPage = thePage;
	ClearPlantsAndZombies();

	if (mOpenPage == AlmanacPage::ALMANAC_PAGE_INDEX)
	{
		mPlant = new Plant();
		mPlant->mBoard = NULL;
		mPlant->mIsOnBoard = false;
		mPlant->PlantInitialize(0, 0, SeedType::SEED_SUNFLOWER, SeedType::SEED_NONE);
		mPlant->mX = ALMANAC_INDEXPLANT_POSITION_X;
		mPlant->mY = ALMANAC_INDEXPLANT_POSITION_Y;

		mZombie = new Zombie();
		mZombie->mBoard = NULL;
		mZombie->ZombieInitialize(0, ZombieType::ZOMBIE_NORMAL, false, NULL, Zombie::ZOMBIE_WAVE_UI);
		mZombie->mPosX = ALMANAC_INDEXZOMBIE_POSITION_X;
		mZombie->mPosY = ALMANAC_INDEXZOMBIE_POSITION_Y;

		mIndexButton->mBtnNoDraw = true;
		mPlantButton->mBtnNoDraw = false;
		mZombieButton->mBtnNoDraw = false;
	}
	else
	{
		if (mOpenPage == AlmanacPage::ALMANAC_PAGE_PLANTS)
			SetupPlant();
		else if (mOpenPage == AlmanacPage::ALMANAC_PAGE_ZOMBIES)
			SetupZombie();
		else { TOD_ASSERT(); return; }  // 原为 else return;。测试版 401ADE 在这里有空条件的断言（第 302 行），之后没有程序（noreturn）；1051 是直接返回

		mIndexButton->mBtnNoDraw = false;
		mPlantButton->mBtnNoDraw = true;
		mZombieButton->mBtnNoDraw = true;
	}
}
void AlmanacDialog::Update()  //0x401D30
{
	mCloseButton->Update();
	mIndexButton->Update();
	mPlantButton->Update();
	mZombieButton->Update();

	if (mPlant)
	{
		mPlant->Update();
	}

	if (mZombie)
	{
		mZombie->Update();
	}

	for (int i = 0; i < (int)LENGTH(mZombiePerfTest); i++)  // [1051] 原版是有号比较（401D99 cmp esi,190h / jl）
	{
		if (mZombiePerfTest[i] == NULL) break;  // [1051] 原版遇到第一个空格就停
		if (mZombiePerfTest[i])
		{


			mZombiePerfTest[i]->Update();
		}
	}


	int aMouseX = mApp->mWidgetManager->mLastMouseX;
	int aMouseY = mApp->mWidgetManager->mLastMouseY;
	// [1051] 原为 if (SeedHitTest(aMouseX, aMouseY) != SEED_NONE || ZombieHitTest(aMouseX, aMouseY) != ZOMBIE_INVALID || …)。
	SeedType aSeedType = SeedHitTest(aMouseX, aMouseY);  // 说明见档尾（AlmanacDialog::Update）
	ZombieType aZombieType = ZombieHitTest(aMouseX, aMouseY);
	bool aShowHand = aSeedType != SeedType::SEED_NONE || aZombieType != ZombieType::ZOMBIE_INVALID ||  // [1051] 条件先存进 bool 再 if／else：原版 401E3F jne 401E48（xor eax,eax）、直落 401E41 mov eax,1（条件直接写在 if 里时 1 那一支被排到后面）
		mCloseButton->IsMouseOver() || mIndexButton->IsMouseOver() || mPlantButton->IsMouseOver() || mZombieButton->IsMouseOver();
	if (aShowHand)
	{



















		mApp->SetCursor(CURSOR_HAND);
	}
	else
	{
		mApp->SetCursor(CURSOR_POINTER);
	}

	mApp->mPoolEffect->PoolEffectUpdate();

	MarkDirty();
}
void AlmanacDialog::DrawIndex(Graphics* g)  //0x401E70
{
	g->DrawImage(Sexy::IMAGE_ALMANAC_INDEXBACK, 0, 0);

	TodDrawString(g, _S("[SUBURBAN_ALMANAC_INDEX]"), BOARD_WIDTH / 2, 60, Sexy::FONT_HOUSEOFTERROR28, Color(220, 220, 220), DrawStringJustification::DS_ALIGN_CENTER);
	
	if (mPlant)
	{
		Graphics aPlantGraphics = Graphics(*g);
		// [1051] 原为 mPlant->BeginDraw(&aPlantGraphics);（内联后先 cmp byte [eax+18h]〔mVisible〕）。原版 401FAB mov eax,[esi+19Ch] 之后
		aPlantGraphics.mTransX += mPlant->mX;  //        401FB1 直接 fild [eax+8]（mX）加到 mTransX、401FC0 fild [eax+0Ch]（mY）加到 mTransY，没有判断 mVisible。 会改变行为：mVisible 为 false 时也平移（图鉴里的植物／僵尸本来就是可见的）
		aPlantGraphics.mTransY += mPlant->mY;

		mPlant->Draw(&aPlantGraphics);
	}

	if (mZombie)
	{
		Graphics aZombieGraphics = Graphics(*g);
		// [1051] 同上：原版 402002 mov ebx,[esi+1A0h] / 402008 fild [ebx+8]，没有判断 mVisible
		aZombieGraphics.mTransX += mZombie->mX;
		aZombieGraphics.mTransY += mZombie->mY;

		mZombie->Draw(&aZombieGraphics);
	}
}

void AlmanacDialog::GetSeedPosition(SeedType theSeedType, int& x, int& y)  // 上游在 Draw 与 SeedHitTest 之间（测试版那里空 2 行）；这里在呼叫它的 DrawPlants 前面（测试版空 15 行），与 GetZombiePosition 在 DrawZombies 前面对称；测试版 PDB 宣告次序是 GetSeedPosition、GetZombiePosition
{
	if (theSeedType == SeedType::SEED_IMITATER)
		x = 20, y = 23;
	else
	{
		x = theSeedType % 8 * 52 + 26;
		y = theSeedType / 8 * 78 + 92;
	}
}

//0x402060
void AlmanacDialog::DrawPlants(Graphics* g)
{
	g->DrawImage(Sexy::IMAGE_ALMANAC_PLANTBACK, 0, 0);
	TodDrawString(g, _S("[SUBURBAN_ALMANAC_PLANTS]"), BOARD_WIDTH / 2, 48, Sexy::FONT_HOUSEOFTERROR20, Color(213, 159, 43), DrawStringJustification::DS_ALIGN_CENTER);

	// [1051] 原为两个座标直接写在引数里。原版 402186 先读 mLastMouseX、40218C 再读 mLastMouseY
	int aMouseX = mApp->mWidgetManager->mLastMouseX;
	int aMouseY = mApp->mWidgetManager->mLastMouseY;
	SeedType aSeedMouseOn = SeedHitTest(aMouseX, aMouseY);
	for (SeedType aSeedType = SeedType::SEED_PEASHOOTER; aSeedType < NUM_ALMANAC_SEEDS; aSeedType = (SeedType)(aSeedType + 1))
	{
		int aPosX, aPosY;
		GetSeedPosition(aSeedType, aPosX, aPosY);
		if (mApp->SeedTypeAvailable(aSeedType))
		{
			if (aSeedType == SeedType::SEED_IMITATER)
			{
				if (aSeedType == aSeedMouseOn)
					g->DrawImage(Sexy::IMAGE_ALMANAC_IMITATER, aPosX, aPosY);
				g->DrawImage(Sexy::IMAGE_ALMANAC_IMITATER, aPosX, aPosY);
			}
			else
			{
				DrawSeedPacket(g, aPosX, aPosY, aSeedType, SeedType::SEED_NONE, 0, 255, true, false);
				if (aSeedMouseOn == aSeedType)  // [1051] 原为 aSeedType == aSeedMouseOn。原版 402283 cmp dword ptr [esp+44h],edi
					g->DrawImage(Sexy::IMAGE_SEEDPACKETFLASH, aPosX, aPosY);
			}
		}
	}

	// [1051] 原为四个种子一个 if、bool aNight 选图并传参。原版 4022B9 起白天三种 je 4023A0、海蘑菇 4022D4 另一支，
	//        两支各自 DrawImage、各自 mTransY -= 145（402322、4023E5）并 push 1／push 0 给 PoolEffectDraw
	if (mSelectedSeed == SeedType::SEED_LILYPAD || mSelectedSeed == SeedType::SEED_TANGLEKELP || mSelectedSeed == SeedType::SEED_CATTAIL)
	{
		g->DrawImage(Sexy::IMAGE_ALMANAC_GROUNDPOOL, 521, 107);

		if (mApp->Is3DAccelerated())
		{
			g->SetClipRect(475, 0, 397, 500);
			g->mTransY -= 145;
			mApp->mPoolEffect->PoolEffectDraw(g, false);
			g->mTransY += 145;
			g->ClearClipRect();
		}
	}
	else if (mSelectedSeed == SeedType::SEED_SEASHROOM)
	{
		g->DrawImage(Sexy::IMAGE_ALMANAC_GROUNDNIGHTPOOL, 521, 107);

		if (mApp->Is3DAccelerated())
		{
			g->SetClipRect(475, 0, 397, 500);
			g->mTransY -= 145;
			mApp->mPoolEffect->PoolEffectDraw(g, true);
			g->mTransY += 145;
			g->ClearClipRect();
		}
	}
	else
	{
		if (Plant::IsNocturnal(mSelectedSeed) || mSelectedSeed == SeedType::SEED_GRAVEBUSTER || mSelectedSeed == SeedType::SEED_PLANTERN)  // 原为 ?: 选图、画一次。测试版 402E2A～402E86：第 488 行判断、490／494／498 行三支各自 DrawImage
			g->DrawImage(Sexy::IMAGE_ALMANAC_GROUNDNIGHT, 521, 107);
		else if (mSelectedSeed == SeedType::SEED_FLOWERPOT)
			g->DrawImage(Sexy::IMAGE_ALMANAC_GROUNDROOF, 521, 107);
		else g->DrawImage(Sexy::IMAGE_ALMANAC_GROUNDDAY, 521, 107);
	}
	
	if (mPlant)
	{
		Graphics aPlantGraphics = Graphics(*g);
		aPlantGraphics.mTransX += mPlant->mX; aPlantGraphics.mTransY += mPlant->mY;  // 原为 mPlant->BeginDraw(&aPlantGraphics);（内联后先判断 mVisible）。原版 40244C mov eax,[edx+19Ch] 之后 402452 直接 fild [eax+8]、402467 fild [eax+0Ch]，没有判断；测试版 402F13 第 505 行同。会改变行为（mVisible 为 false 时也平移；全程没有任何地方把植物的 mVisible 设成 false）
		mPlant->Draw(&aPlantGraphics);
	}

	g->DrawImage(Sexy::IMAGE_ALMANAC_PLANTCARD, 459, 86);
	const PlantDefinition& aPlantDef = GetPlantDefinition(mSelectedSeed);  // 加 const：GetPlantDefinition 传回 const&（测试版）
	SexyString aName = Plant::GetNameString(mSelectedSeed, SEED_NONE);
	SexyString aDescriptionName = StrFormat(_S("[%s_DESCRIPTION]"), aPlantDef.mPlantName);
	TodDrawString(g, aName, 617, 288, Sexy::FONT_DWARVENTODCRAFT18YELLOW, Color::White, DS_ALIGN_CENTER);
	TodDrawStringWrapped(g, aDescriptionName, Rect(485, 309, 258, 230), Sexy::FONT_BRIANNETOD12, Color(40, 50, 90), DS_ALIGN_LEFT);

	// [1051] 原为 if (mSelectedSeed != SEED_IMITATER) { … }。原版 402647 cmp [eax+194h],30h / jne 40269C：直落的 402650～402697 是模仿者
	//        那一条路自己的一份 aDescriptionName／aName 解构，40269C 起才是费用字符串：当场 return（用 if 包住后面时没有这一份）
	if (mSelectedSeed == SeedType::SEED_IMITATER)
		return;

	// 原为 { … } 包住 aCostStr 与 aRechargeStr（函数层之下多一层区块）。测试版 402BC0 的区域变量 aCostStr、aRechargeStr
	//        和 aName、aDescriptionName 一样在函数层（只有 x、y、aPlantGraphics 在内层区块）。区块里的变量与内联的
	//        TodDrawString／TodDrawStringWrapped 暂存字符串是兄弟范围而共用格子；放在函数层时 aCostStr 自己一格（1051 留下三个重设）、
	//        五个内联暂存字符串共用一格（1051 402060 的格子）。上游的那个区块就在函数最后，解构次序（aRechargeStr、aCostStr、
	//        aDescriptionName、aName）不变
	// [1051] 原为一句 TodReplaceString(StrFormat(…), …)。原版 4026B0 先把 StrFormat 的结果建在 [esp+0BCh]、4026F0 lea edx 传它自己的位址，
	//        40271A call 403E20 再把结果指定回同一个字符串：同下面 aRechargeStr 的写法
	SexyString aCostStr = StrFormat(_S("{KEYWORD}{COST}:{STAT} %d"), aPlantDef.mSeedCost);
	aCostStr = TodReplaceString(aCostStr, _S("{COST}"), _S("[COST]"));
	TodDrawStringWrapped(g, aCostStr, Rect(485, 520, 134, 50), Sexy::FONT_BRIANNETOD12, Color::White, DS_ALIGN_LEFT);

	// [1051] 原为一句 TodReplaceString，第三个引数用 ?: 选。原版 402815 cmp eax,2EEh / 4028C8 cmp eax,0BB8h：三支各自 call TodReplaceString（40286D、402911、4029AB）再指定给 aRechargeStr
	SexyString aRechargeStr;
	// [1051] 原为三支各自 TodReplaceString(_S("{KEYWORD}…"), …)（第一个引数是暂存字符串）。原版 40281A～40282E 先 call 404330 把字面量
	//        直接指定给 aRechargeStr，40285E lea edx 再把 aRechargeStr 自己当第一个引数：每支少一个暂存字符串（例外状态 C/D、E/F、10/11）
	if (aPlantDef.mRefreshTime == 750)
	{
		aRechargeStr = _S("{KEYWORD}{WAIT_TIME}:{STAT} {WAIT_TIME_LENGTH}");  // [1051] 原为 {STAT} 后面没有空格
		aRechargeStr = TodReplaceString(aRechargeStr, _S("{WAIT_TIME_LENGTH}"), _S("[WAIT_TIME_SHORT]"));
	}
	else if (aPlantDef.mRefreshTime == 3000)
	{
		aRechargeStr = _S("{KEYWORD}{WAIT_TIME}:{STAT} {WAIT_TIME_LENGTH}");
		aRechargeStr = TodReplaceString(aRechargeStr, _S("{WAIT_TIME_LENGTH}"), _S("[WAIT_TIME_LONG]"));
	}
	else
	{
		aRechargeStr = _S("{KEYWORD}{WAIT_TIME}:{STAT} {WAIT_TIME_LENGTH}");
		aRechargeStr = TodReplaceString(aRechargeStr, _S("{WAIT_TIME_LENGTH}"), _S("[WAIT_TIME_VERY_LONG]"));  // [1051] 原为 [WAIT_TIME_VERT_LONG]
	}
	aRechargeStr = TodReplaceString(aRechargeStr, _S("{WAIT_TIME}"), _S("[WAIT_TIME]"));
	TodDrawStringWrapped(g, aRechargeStr, Rect(600, 520, 139, 50), Sexy::FONT_BRIANNETOD12, Color::White, DS_ALIGN_RIGHT);  // [1051] 颜色原为 Color(40, 50, 90)
}





























// 位置照测试版 PDB 的行号表（模组 59 Almanac.obj，almanac.cpp）：
//        DrawPlants 416～568、GetZombiePosition 571～581、DrawZombies 594～868。
//        上游写在 ZombieHasDescription 与 ZombieHitTest 之间。
//        原版里它没有本体（全部内联）。
void AlmanacDialog::GetZombiePosition(ZombieType theZombieType, int& x, int& y)
{
	// 原为 if (BOSS) x = 192, y = 486; else { … }。测试版 401040 的行号：572 if、574 x、575 y、（576 没有指令＝提早 return，
	//        收尾记在 581）、579 x、580 y、581 }＝两个各自的赋值、提早 return、后面两句不包在 else 里（独立的函数体两种写法相同）
	if (theZombieType == ZombieType::ZOMBIE_BOSS)
	{
		x = 192;
		y = 486;
		return;
	}

	x = theZombieType % 5 * 85 + 22;
	y = theZombieType / 5 * 80 + 86;
}

ZombieType AlmanacDialog::GetZombieType(int theIndex)  // 上游写在 Update 与 DrawIndex 之间（测试版那里只空 3 行）；这里放在呼叫它的 DrawZombies 前面（测试版 GetZombiePosition 与 DrawZombies 之间空 12 行）
{
	return theIndex >= NUM_ZOMBIE_TYPES ? ZOMBIE_INVALID : (ZombieType)theIndex;  // 原为 theIndex < NUM_ZOMBIE_TYPES ? (ZombieType)theIndex : ZOMBIE_INVALID（两支对调）。1051 402D60 cmp …,21h / jl 402DCF：直落的是 ZOMBIE_INVALID（or ebp,-1）；测试版看不出次序（单档编译时两种写法机器码相同）
}





//0x402C00
void AlmanacDialog::DrawZombies(Graphics* g)  // 名字照测试版 PDB：aZombieMouseOn→aHighlightZombieType
{
	g->DrawImage(Sexy::IMAGE_ALMANAC_ZOMBIEBACK, 0, 0);
	TodDrawString(g, _S("[SUBURBAN_ALMANAC_ZOMBIES]"), BOARD_WIDTH / 2, 54, Sexy::FONT_DWARVENTODCRAFT24, Color(0, 196, 0), DS_ALIGN_CENTER);

	// [1051] 原为两个座标直接写在引数里。原版 402D44 先读 mLastMouseX、402D4A 再读 mLastMouseY
	int aMouseX = mApp->mWidgetManager->mLastMouseX;
	int aMouseY = mApp->mWidgetManager->mLastMouseY;
	ZombieType aHighlightZombieType = ZombieHitTest(aMouseX, aMouseY);
	for (int i = 0; i < NUM_ALMANAC_ZOMBIES; i++)
	{
		ZombieType aZombieType = GetZombieType(i);
		int aPosX, aPosY;
		GetZombiePosition(aZombieType, aPosX, aPosY);
		if (aZombieType != ZombieType::ZOMBIE_INVALID)
		{
			if (!ZombieIsShown(aZombieType))
				g->DrawImage(Sexy::IMAGE_ALMANAC_ZOMBIEBLANK, aPosX, aPosY);
			else
			{
				g->DrawImage(Sexy::IMAGE_ALMANAC_ZOMBIEWINDOW, aPosX, aPosY);
				if (aZombieType == aHighlightZombieType)
				{
					g->SetDrawMode(Graphics::DRAWMODE_ADDITIVE);
					g->SetColor(Color(255, 255, 255, 48));
					g->SetColorizeImages(true);
					g->DrawImage(Sexy::IMAGE_ALMANAC_ZOMBIEWINDOW, aPosX, aPosY);
					g->SetDrawMode(Graphics::DRAWMODE_NORMAL);
					g->SetColorizeImages(false);
				}

				ZombieType aZombieTypeToDraw = aZombieType;
				Graphics aZombieGraphics = Graphics(*g);
				aZombieGraphics.SetClipRect(aPosX + 2, aPosY + 2, 72, 72);
				aZombieGraphics.mTransX += aPosX + 1; aZombieGraphics.mTransY += aPosY - 6;  // 原为 aZombieGraphics.Translate(aPosX + 1, aPosY - 6);（写成 Translate 的函数体，和这个函数里只加一个分量的那 13 处、AlmanacDialog::Draw 里 aTestGraphics 的那两句相同）。内联呼叫的两个引数各占一格暂存、直接写的两句共用一格：写成 Translate 时堆栈格子的排法不同（777 条指令差 149 条；对照建置）
				aZombieGraphics.mScaleX = 0.5f;
				aZombieGraphics.mScaleY = 0.5f;
				// [1051] 原为 switch；原版的 AlmanacDialog::DrawZombies（402C00）里没有跳转表也没有 sub 连环，是照源码顺序逐个比较的 if 链
				if (aZombieType == ZombieType::ZOMBIE_POLEVAULTER)
				{
					aZombieGraphics.TranslateF(2, -3);
					aZombieTypeToDraw = ZombieType::ZOMBIE_CACHED_POLEVAULTER_WITH_POLE;
				}
				else if (aZombieType == ZombieType::ZOMBIE_FLAG)
				{
					aZombieGraphics.TranslateF(2, 10);
				}
				else if (aZombieType == ZombieType::ZOMBIE_TRAFFIC_CONE)
				{
					// [1051] 上游写 TranslateF(0, n) / TranslateF(n, 0) 的地方，这个函数里都只加不是 0 的那一个分量（共 13 处）。
					//        TranslateF 是 mTransX += x; mTransY += y;，内联之后 0 的那一半也会留下一组 fld / fadd qword ptr [0.0] / fstp（/fp:precise 不折 x + 0.0）；
					//        原版这些地方只有非 0 那一半（例：402FC7 fld [esp+40h] / 402FCB fsub qword ptr [3.0] / fstp [esp+40h]），整个函数没有任何加 0.0 的指令。
					//        结果相同（只有该分量本来是 -0.0 时符号不同，看不出来）。测试版里两个分量都动的几支，X 与 Y 各占一行（666／667、688／689、693／694……）＝一个分量一句
					aZombieGraphics.mTransY += 12;
				}
				else if (aZombieType == ZombieType::ZOMBIE_PAIL)
				{
					aZombieGraphics.mTransY += 9;
				}
				else if (aZombieType == ZombieType::ZOMBIE_FOOTBALL)
				{
					aZombieGraphics.TranslateF(-15, -1);
				}
				else if (aZombieType == ZombieType::ZOMBIE_ZAMBONI)
				{
					aZombieGraphics.mTransY += 3;
				}
				else if (aZombieType == ZombieType::ZOMBIE_DOLPHIN_RIDER)
				{
					aZombieGraphics.mTransY += -10; aZombieGraphics.mTransX += -2;  // 原为 aZombieGraphics.TranslateF(-2, -10);（先 X 后 Y）。原版 402F98 先 fld [esp+40h]〔mTransY〕/ fsub 10.0 / fstp，402FA6 才是 mTransX 减 2.0；测试版 4038B8 第 675 行是 Y、4038C6 第 676 行是 X（两句各占一行）。两个成员互不相干，结果相同
				}  else if (aZombieType == ZombieType::ZOMBIE_BALLOON) {}  // 上游没有这一支（空的，对任何种类结果都不变；写在右括号这一行是为了不多占行）。原版 402FB9 cmp ebp,10h / je 4030E2（链的终点），测试版 4038D9 第 678 行同样的位置
				else if (aZombieType == ZombieType::ZOMBIE_POGO)
				{
					aZombieGraphics.mTransY += -3;
				}
				else if (aZombieType == ZombieType::ZOMBIE_GARGANTUAR)
				{
					aZombieGraphics.TranslateF(15, 17);
				}
				else if (aZombieType == ZombieType::ZOMBIE_IMP)
				{
					aZombieGraphics.TranslateF(-8, -7);
				}
				else if (aZombieType == ZombieType::ZOMBIE_BUNGEE)
				{
					aZombieGraphics.TranslateF(-4, 3);
				}
				else if (aZombieType == ZombieType::ZOMBIE_BACKUP_DANCER)
				{
					aZombieGraphics.TranslateF(-8, 5);
				}
				else if (aZombieType == ZombieType::ZOMBIE_SNORKEL)
				{
					aZombieGraphics.mTransX += -10;
				}
				else if (aZombieType == ZombieType::ZOMBIE_YETI)
				{
					aZombieGraphics.mTransY += 4;
				}
				else if (aZombieType == ZombieType::ZOMBIE_CATAPULT)
				{
					aZombieGraphics.TranslateF(-24, -1);
				}  else if (aZombieType == ZombieType::ZOMBIE_BOSS) {}  // 同上：原版 4030B3 cmp ebp,19h / je 4030E2，测试版 4039B5 第 719 行
				else if (aZombieType == ZombieType::ZOMBIE_BOBSLED)
				{
					aZombieGraphics.mTransY += -8;
				}
				else if (aZombieType == ZombieType::ZOMBIE_LADDER)
				{
					aZombieGraphics.mTransY += -3;
				}
				if (ZombieHasSilhouette(aZombieType))
				{
					aZombieGraphics.SetColor(Color(0, 0, 0, 64));  // [1051] 原为 40
					aZombieGraphics.SetColorizeImages(true);
				}
				mApp->mReanimatorCache->DrawCachedZombie(&aZombieGraphics, 0, 0, aZombieTypeToDraw);
				aZombieGraphics.SetColorizeImages(false);

				g->DrawImage(Sexy::IMAGE_ALMANAC_ZOMBIEWINDOW2, aPosX, aPosY);
				if (aZombieType == aHighlightZombieType)
				{
					g->SetDrawMode(Graphics::DRAWMODE_ADDITIVE);
					g->SetColor(Color(255, 255, 255, 48));
					g->SetColorizeImages(true);
					g->DrawImage(Sexy::IMAGE_ALMANAC_ZOMBIEWINDOW2, aPosX, aPosY);
					g->SetDrawMode(Graphics::DRAWMODE_NORMAL);
					g->SetColorizeImages(false);
				}
			}
		}
	}

	g->DrawImage(mZombie->mZombieType == ZombieType::ZOMBIE_ZAMBONI || mZombie->mZombieType == ZombieType::ZOMBIE_BOBSLED ?
		Sexy::IMAGE_ALMANAC_GROUNDICE : Sexy::IMAGE_ALMANAC_GROUNDDAY, 518, 110);
	if (mZombie && !ZombieHasSilhouette(mZombie->mZombieType))
	{
		Graphics aZombieGraphics = Graphics(*g);
		aZombieGraphics.mTransX += mZombie->mX; aZombieGraphics.mTransY += mZombie->mY;  // 原为 mZombie->BeginDraw(&aZombieGraphics);（内联后先判断 mVisible）。原版 40330C mov eax,[ebx+1A0h] 之后 403312 直接 fild [eax+8]、40332D fild [eax+0Ch]，没有判断；测试版 403B80 第 770 行同。会改变行为（同上）
		aZombieGraphics.SetClipRect(-42, -51, 197, 187);
		// [1051] 原为 switch：原版 403346 起照次序逐个比较，没有跳转表（和上面 aZombieType 那一串相同）
		if (mZombie->mZombieType == ZombieType::ZOMBIE_ZAMBONI)
		{
			aZombieGraphics.TranslateF(-30, 5);
		}
		else if (mZombie->mZombieType == ZombieType::ZOMBIE_GARGANTUAR)
		{
			aZombieGraphics.mTransY += 30;  // [1051] 原为 (0, 40)
		}
		else if (mZombie->mZombieType == ZombieType::ZOMBIE_FOOTBALL)
		{
			aZombieGraphics.mTransX += -10;
		}
		else if (mZombie->mZombieType == ZombieType::ZOMBIE_BALLOON)
		{
			aZombieGraphics.mTransY += -20;
		}
		else if (mZombie->mZombieType == ZombieType::ZOMBIE_BUNGEE)
		{
			aZombieGraphics.mTransX += 15;
		}
		else if (mZombie->mZombieType == ZombieType::ZOMBIE_CATAPULT)
		{
			aZombieGraphics.mTransX += -10;
		}
		else if (mZombie->mZombieType == ZombieType::ZOMBIE_BOSS)
		{
			aZombieGraphics.TranslateF(-540, -175);
		}
		if (mZombie->mZombieType != ZombieType::ZOMBIE_BUNGEE && mZombie->mZombieType != ZombieType::ZOMBIE_BOSS &&
			mZombie->mZombieType != ZombieType::ZOMBIE_ZAMBONI && mZombie->mZombieType != ZombieType::ZOMBIE_CATAPULT)
			mZombie->DrawShadow(&aZombieGraphics);
		mZombie->Draw(&aZombieGraphics);
	}
	g->DrawImage(Sexy::IMAGE_ALMANAC_ZOMBIECARD, 455, 78);

	const ZombieDefinition& aZombieDef = GetZombieDefinition(mSelectedZombie);  // 加 const：GetZombieDefinition 传回 const&（测试版）
	// [1051] 原为一句 ?:。原版 403464 先建空字符串（例外状态 4），剪影那一支 4034D1 call 404330 直接指定 "???"，
	//        另一支 StrFormat 的结果（状态 5）403503 call 403E20 再指定给 aName：if／else 各自赋值
	SexyString aName;
	if (ZombieHasSilhouette(mSelectedZombie))
		aName = _S("???");
	else
		aName = StrFormat(_S("[%s]"), aZombieDef.mZombieName);
	TodDrawString(g, aName, 613, 362, Sexy::FONT_DWARVENTODCRAFT18GREENINSET, Color(190, 255, 135, 255), DS_ALIGN_CENTER);  // [1051] 原为 Color(190, 255, 235, 255)

	SexyString aDescription;
	DrawStringJustification aAlign;
	if (ZombieHasDescription(mSelectedZombie))
	{
		// [1051] 原为把 StrFormat(…) 直接写在引数里。原版 40363C / 403651 取 c_str() 用的是固定的堆栈位址 [esp+0A4h]（具名局部变量，同 DrawPlants 的
		//        aDescriptionName），不是 StrFormat 回传的 eax：先存局部变量
		SexyString aDescriptionName = StrFormat(_S("[%s_DESCRIPTION]"), aZombieDef.mZombieName);
		aDescription = TodStringTranslate(aDescriptionName.c_str());  // [1051] 原无 .c_str()。原版 403648 cmp [esp+0B8h],10h / lea ecx,[esp+0A4h] 取 c_str() 后 40365F call 5195D0（const SexyChar* 多载）
		aAlign = DS_ALIGN_LEFT;
	}
	else
	{
		aDescription = _S("[NOT_ENCOUNTERED_YET]");
		aAlign = DS_ALIGN_CENTER_VERTICAL_MIDDLE;
	}
	for (int i = 0; i < gLawnStringFormatCount; i++)  // 原为 for (TodStringListFormat& aFormat : gLawnStringFormats)。测试版 403F15、403F5B（第 847、861 行）读 gLawnStringFormatCount；原版 40373B cmp edi,6A51A4h / jl 是指标比终点
	{
		TodStringListFormat& aFormat = gLawnStringFormats[i];
		if (TestBit(aFormat.mFormatFlags, TodStringFormatFlag::TOD_FORMAT_HIDE_UNTIL_MAGNETSHROOM))
		{
			if (!mApp->HasSeedType(SeedType::SEED_MAGNETSHROOM))  // 原为 if (HasSeedType) { 255; 0 } else { 0; -17 }（两支对调、条件取反，结果相同）。原版 403722 jg 40372F：顺着走的是 0 与 -17 那一支；测试版第 855／856 行是 0、-17，第 860／861 行是 255、0
			{
				aFormat.mNewColor.mAlpha = 0;
				aFormat.mLineSpacingOffset = -17;
			}
			else
			{
				aFormat.mNewColor.mAlpha = 255;
				aFormat.mLineSpacingOffset = 0;
			}
		}
	}
	TodDrawStringWrapped(g, aDescription, Rect(484, 377, 258, 170), Sexy::FONT_BRIANNETOD12, Color(40, 50, 90), aAlign);
}
























































//0x403810
void AlmanacDialog::Draw(Graphics* g)
{
	g->SetLinearBlend(true);
	// [1051] 原为 switch；原版的 AlmanacDialog::Draw（403810）里没有跳转表也没有 sub 连环，是照源码顺序逐个比较的 if 链
	if (mOpenPage == AlmanacPage::ALMANAC_PAGE_INDEX)
	{
		DrawIndex(g);
	}
	else if (mOpenPage == AlmanacPage::ALMANAC_PAGE_PLANTS)
	{
		DrawPlants(g);
	}
	else if (mOpenPage == AlmanacPage::ALMANAC_PAGE_ZOMBIES)
	{
		DrawZombies(g);
	}

	for (int i = 0; i < (int)LENGTH(mZombiePerfTest); i++)  // [1051] 原版是有号比较（4038DD cmp eax,190h / jl）
	{
		if (mZombiePerfTest[i] == NULL) break;  // [1051] 原版遇到第一个空格就停



		// [1051] 原为先存 aZombie 再复制 Graphics。原版 403880 cmp [esi],0 判断、40389A 复制 Graphics 之后才读 mZombiePerfTest[i]
		Graphics aTestGraphics = Graphics(*g);

		Zombie* aZombie = mZombiePerfTest[i]; aTestGraphics.mTransX += aZombie->mX;  // [1051] 上游没有这个平移（原版 40389C～4038B1）。两句同一行：测试版 Draw（404040）4040B2 读 mZombiePerfTest[i]、4040B4 fild aZombie->mX 同在第 896 行
		aTestGraphics.mTransY += aZombie->mY;   

		aZombie->Draw(&aTestGraphics);
	}

	mCloseButton->Draw(g);
	mIndexButton->Draw(g);
	mPlantButton->Draw(g);
	mZombieButton->Draw(g);
}

SeedType AlmanacDialog::SeedHitTest(int x, int y)  //0x403940
{
	// [1051] 原为 if (mMouseVisible && mOpenPage == ALMANAC_PAGE_PLANTS) { for … } return SEED_NONE;。原版开头的条件不成立时走一个独立的出口
	//        （403945 cmp byte ptr [ebp+55h],0 / je 403A08；40394F cmp [ebp+180h],1 / jne 403A08；403A08 or eax,-1 / pop ebp / ret 0Ch），
	//        ebx / esi / edi 在这两个判断之后才 push（40395C 起）——是提早 return 的写法。
	if (!mMouseVisible || mOpenPage != AlmanacPage::ALMANAC_PAGE_PLANTS)
		return SeedType::SEED_NONE;

	for (SeedType aSeedType = SeedType::SEED_PEASHOOTER; aSeedType < NUM_ALMANAC_SEEDS; aSeedType = (SeedType)(aSeedType + 1))
	{
		if (mApp->SeedTypeAvailable(aSeedType))
		{
			int aSeedX, aSeedY;
			GetSeedPosition(aSeedType, aSeedX, aSeedY);
			// [1051] 原为 Rect aSeedRect = aSeedType == SEED_IMITATER ? Rect(aSeedX, aSeedY, 34, 46) : Rect(aSeedX, aSeedY, SEED_PACKET_WIDTH, SEED_PACKET_HEIGHT);
			//        if (aSeedRect.Contains(x, y)) return aSeedType;（【会改变行为】模仿者那一格原版宽 36）
			//        原版没有 Rect：宽高先取一般卡片的 50、70，模仿者再改成 36、46（4039BA cmp ebx,30h / mov edx,32h / lea esi,[edx+14h] / jne / lea edx,[esi-22h] / lea esi,[ebx-2]），
			//        四个比较的次序是 x >= X、y >= Y、x < X + 宽、y < Y + 高（4039CD cmp [esp+18h],ecx / jl；4039D7 cmp edi,eax / jl；4039DB add edx,ecx / cmp / jge；4039E3 add esi,eax / cmp edi,esi / jl），
			//        不是 Rect::Contains 的 x、x、y、y。写成 Rect 时这个函数还多出 and esp,-8，调用端的堆叠对齐也跟着变（对照建置）。
			int aSeedWidth = SEED_PACKET_WIDTH;
			int aSeedHeight = SEED_PACKET_HEIGHT;
			if (aSeedType == SeedType::SEED_IMITATER)
			{
				aSeedWidth = 36;
				aSeedHeight = 46;
			}
			if (x >= aSeedX && y >= aSeedY && x < aSeedX + aSeedWidth && y < aSeedY + aSeedHeight)
				return aSeedType;
		}
	}
	return SeedType::SEED_NONE;
}








// AlmanacInitForPlayer、AlmanacPlayerDefeatedZombie 上游写在 MouseDown 之后；这里照测试版行号表：SeedHitTest 909～946、
//        AlmanacInitForPlayer 952～954、AlmanacPlayerDefeatedZombie 957～959、ZombieIsShown 962～1010。原版里这两个没有本体
void AlmanacInitForPlayer()
{
	for (int i = 0; i < ZombieType::NUM_ZOMBIE_TYPES; i++)
		gZombieDefeated[i] = false;
}

void AlmanacPlayerDefeatedZombie(ZombieType theZombieType)
{
	gZombieDefeated[(int)theZombieType] = true;
}

bool AlmanacDialog::ZombieIsShown(ZombieType theZombieType)  //0x403A10
{
	// [1051]原为 aLevel、aStart 在冒险僵尸那一支里才取。原版 403A18～403A42 一进来就读 mPlayerInfo->mLevel（存 [esp+0Ch]）、
	// 取定义的位址（存 [esp+14h]），403AEC 才读 [edx+0Ch]；结尾 403AF9 jg 出口 false、403AFF jne 出口 true，之后是三个种类比较（见下面）
	// 先取 aZombieDef、后取 aLevel：测试版 401500 第 963 行先呼叫 GetZombieDefinition（40150B）、第 965 行才呼叫 GetLevel（401521）；
	//        原版 403A3E 先存定义的位址（[esp+14h]，403A34 算出）、403A42 才存关卡（[esp+0Ch]）
	const ZombieDefinition& aZombieDef = GetZombieDefinition(theZombieType);
	int aLevel = mApp->mPlayerInfo->GetLevel();

	// 试玩模式下，仅展示潜水僵尸及其之前出现的僵尸
	if (mApp->IsTrialStageLocked() && theZombieType > ZombieType::ZOMBIE_SNORKEL)
		return false;

	// 对于雪人僵尸，要求其可以在刷怪中出现（已经到达或完成冒险模式二周目 4-10 关卡），
	// 或已得知其存在但未解锁其形象（已经完成冒险模式一周目 4-10 关卡，但未到达二周目 4-10 关卡）
	if (theZombieType == ZombieType::ZOMBIE_YETI)
	{
		if (mApp->CanSpawnYetis() || ZombieHasSilhouette(ZombieType::ZOMBIE_YETI))
			return true;
		return false;
	}

	// 对于冒险模式中出现的僵尸
	// 原为 if (theZombieType <= ZOMBIE_BOSS) { …; return aStart <= aLevel && (aStart != aLevel || !Board::IsZombieTypeSpawnedOnly(theZombieType) || gZombieDefeated[…]); } return false;。
	//        原版 403B01～403B17 内联的种类判断次序是 18h、0Dh、9（小鬼、雪橇、伴舞），IsZombieTypeSpawnedOnly 在 Challenge::InitZombieWavesSurvival 4257DF～4257E9 是 0Dh、9、18h，
	//        所以这里是直接写的三个比较，不是呼叫那个函数。
	//        测试版 401500 的行号：978 种类大于 BOSS 就到 980 return false，984／986 HasFinishedAdventure，990／992、995 关卡比较，
	//        999 三个比较（cmp 18h／0Dh／9，写在 almanac.cpp 里），1002／1004 未击败过就 return false，1009 return true。
	//        1051 的 403A10 把种类放在 ebx 里传、this 放在堆栈上传（403A12 mov ebp,[esp+0Ch]）。
	//        测试版没有试玩判断（版本差异）。
	if (theZombieType > ZombieType::ZOMBIE_BOSS)
		return false;

	// 冒险模式一周目完成后，图鉴展示所有僵尸
	if (mApp->HasFinishedAdventure())
		return true;

	// 要求已经达到僵尸首次出现的关卡
	// 对于不能通过自然刷怪出现的僵尸（小鬼僵尸、雪橇僵尸小队、伴舞僵尸），额外要求已通过其首次出现的关卡或已击败过该僵尸
	if (aZombieDef.mStartingLevel > aLevel)
		return false;
	if (aZombieDef.mStartingLevel != aLevel)
		return true;
	if (theZombieType == ZombieType::ZOMBIE_IMP || theZombieType == ZombieType::ZOMBIE_BOBSLED || theZombieType == ZombieType::ZOMBIE_BACKUP_DANCER)
	{
		if (!gZombieDefeated[theZombieType])
			return false;
	}
	return true;
}

bool AlmanacDialog::ZombieHasSilhouette(ZombieType theZombieType)  // 上游写在 ZombieIsShown 的前面；这里照测试版行号表：ZombieIsShown 962～1010、ZombieHasSilhouette 1013～1039、ZombieHasDescription 1042～1085。原版里它没有本体
{
	if (theZombieType != ZombieType::ZOMBIE_YETI)  // 说明见档尾（AlmanacDialog::ZombieHasSilhouette）
	{
		return false;
	}

	if (mApp->CanSpawnYetis())
	{
		return false;
	}
	// 排除上述情况后，若已完成雪人僵尸出现的关卡（冒险模式一周目 4-10 关卡），则雪人僵尸显示为剪影
	if (mApp->HasFinishedAdventure())
	{
		return true;
	}

	const ZombieDefinition& aZombieDef = GetZombieDefinition(ZombieType::ZOMBIE_YETI);

	int aLevel = mApp->mPlayerInfo->GetLevel();

	if (aLevel > aZombieDef.mStartingLevel)
		return true;
	return false;



}

bool AlmanacDialog::ZombieHasDescription(ZombieType theZombieType)  //0x403B30
{
	const ZombieDefinition& aZombieDef = GetZombieDefinition(theZombieType);  // 说明见档尾（AlmanacDialog::ZombieHasDescription）

	int aLevel = mApp->mPlayerInfo->GetLevel();

	if (theZombieType == ZombieType::ZOMBIE_YETI)  // 对于雪人僵尸
	{
		if (!mApp->CanSpawnYetis())  // 当雪人僵尸不可在刷怪中出现时（冒险模式二周目 4-10 关卡之前），不显示僵尸描述

			return false;
		// 从第三周目开始，总是显示雪人僵尸的描述
		if (mApp->mPlayerInfo->mFinishedAdventure >= 2)
			return true;
	}



	// 对于雪人僵尸外的其他僵尸，当冒险模式已完成时，总是显示僵尸的描述
	else if (mApp->HasFinishedAdventure())

		return true;

	// 雪人僵尸在二周目 4-10 关卡至三周目之间，或其他僵尸在冒险模式一周目中的情况，
	// 要求已经达到僵尸首次出现的关卡，且已通过其首次出现的关卡或已击败过该僵尸
	if (aZombieDef.mStartingLevel > aLevel)

		return false;
	if (aZombieDef.mStartingLevel != aLevel)
		return true;

	if (gZombieDefeated[theZombieType])
		return true;
	return false;










}

ZombieType AlmanacDialog::ZombieHitTest(int x, int y)  //0x403BB0  // 名字照测试版 PDB：aZombieX→seedX、aZombieY→seedY
{
	if (!mMouseVisible || mOpenPage != AlmanacPage::ALMANAC_PAGE_ZOMBIES)  // 说明见档尾（AlmanacDialog::ZombieHitTest）
	{
		return ZombieType::ZOMBIE_INVALID;
	}

	for (int i = 0; i < NUM_ALMANAC_ZOMBIES; i++)
	{
		ZombieType aZombieType = GetZombieType(i);






		if (aZombieType == ZombieType::ZOMBIE_INVALID)
			continue;



		if (!ZombieIsShown(aZombieType))  // [1051] 原版多检查 ZombieIsShown
			continue;

		int seedX, seedY;



		GetZombiePosition(aZombieType, seedX, seedY);


		// [1051] 原为 if (Rect(aZombieX, aZombieY, 76, 76).Contains(x, y))。原版没有 Rect，四个比较的次序是 x >= X、y >= Y、x < X + 76、y < Y + 76
		//        （403C1D cmp edi,ecx / jl；403C21 cmp esi,eax / jl；403C25 add ecx,4Ch / cmp edi,ecx / jge；403C2C add eax,4Ch / cmp esi,eax / jl）
		if (x >= seedX && y >= seedY && x < seedX + 76 && y < seedY + 76)
		{
			return aZombieType;
		}
	}

	return ZombieType::ZOMBIE_INVALID;
}

void AlmanacDialog::MouseUp(int x, int y, int theClickCount)  //0x403C60
{
	if (mPlantButton->IsMouseOver())
	{
		SetPage(ALMANAC_PAGE_PLANTS);
	}


	else if (mZombieButton->IsMouseOver())
	{
		SetPage(ALMANAC_PAGE_ZOMBIES);
	}


	else if (mCloseButton->IsMouseOver())
	{
		mApp->KillAlmanacDialog();
	}


	else if (mIndexButton->IsMouseOver())
	{
		SetPage(ALMANAC_PAGE_INDEX);
	}

}

void AlmanacDialog::MouseDown(int x, int y, int theClickCount)  //0x403D00
{


	if (mPlantButton->IsMouseOver() || mCloseButton->IsMouseOver() || mIndexButton->IsMouseOver())
	{
		mApp->PlaySample(Sexy::SOUND_TAP);
	}

	if (mZombieButton->IsMouseOver())
	{
		mApp->PlaySample(Sexy::SOUND_GRAVEBUTTON);
	}

	SeedType aSeedType = SeedHitTest(x, y);

	if (aSeedType != SeedType::SEED_NONE)
	{
		if (mSelectedSeed != aSeedType)  // [1051] 原为 aSeedType != mSelectedSeed。原版 403DB4 cmp dword ptr [ebx+194h],eax（成员在左）
		{
			mSelectedSeed = aSeedType;
			SetupPlant();
			mApp->PlaySample(Sexy::SOUND_TAP);
		}
	}

	ZombieType aZombieType = ZombieHitTest(x, y);

	if (aZombieType != ZombieType::ZOMBIE_INVALID)
	{
		if (mSelectedZombie != aZombieType)  // [1051] 原为 aZombieType != mSelectedZombie。原版 403DEF cmp dword ptr [ebx+198h],eax
		{
			mSelectedZombie = aZombieType;
			SetupZombie();
			mApp->PlaySample(Sexy::SOUND_TAP);
		}
	}
}

void AlmanacDialog::KeyChar(char theChar)  // 说明见档尾（AlmanacDialog::KeyChar）
{
}

void AlmanacDialog::ShowZombie(ZombieType theZombieType)
{
	mSelectedZombie = theZombieType;
	SetPage(ALMANAC_PAGE_ZOMBIES);
}

void AlmanacDialog::ShowPlant(SeedType theSeedType)
{
	mSelectedSeed = theSeedType;
	SetPage(ALMANAC_PAGE_PLANTS);
}

// ======== 档尾的说明 ========
// 正文的行大多照测试版的行号表排，有些地方没有空行可放说明：那些说明写在这里，按函数分段，
// 正文原处的行尾有记号。
//
// ---- AlmanacDialog::Update ----
//        原版两个点选测试都先做完、结果各放一个变量，再一起判断（401DBC call SeedHitTest / 401DC2 mov ebp,eax / 401DC4 call ZombieHitTest /
//        401DCA cmp ebp,-1 / jne 401E41 / 401DD0 cmp eax,-1 / jne 401E41）。【求值次数照原版变了】点到卡片时也会再做一次 ZombieHitTest；
//        ZombieHitTest 只读不写（ZombieIsShown 也是），所以看不出差别。
//
// ---- AlmanacDialog::ZombieHasSilhouette ----
// 除雪人僵尸以外的其他僵尸，或者雪人僵尸已经可以刷出（已经到达或完成冒险模式二周目 4-10 关卡），则不会显示为剪影
// 原为 if (theZombieType != ZOMBIE_YETI || CanSpawnYetis()) return false; return HasFinishedAdventure() || GetLevel() > GetZombieDefinition(…).mStartingLevel;。
//        测试版 4011A0 的行号：1014／1016 型别不是雪人就 return false，1019／1021 CanSpawnYetis 再 return false，1024／1026 HasFinishedAdventure 就 return true，
//        1029 先呼叫 GetZombieDefinition（4011D7）存起来，1031 才呼叫 GetLevel（4011ED），1033 cmp / setg：各自一句
//
// ---- AlmanacDialog::ZombieHitTest ----
// [1051] 原为 if (mMouseVisible && mOpenPage == ALMANAC_PAGE_ZOMBIES) { for … } return ZOMBIE_INVALID;。和 SeedHitTest 一样，原版是提早 return
//        （403BB5 cmp byte ptr [ebp+55h],0 / je 403C4A；403BBF cmp [ebp+180h],2 / jne 403C4A；403C4A or eax,-1 / pop ebp / ret 4；ebx 在判断之后才 push）
//
// ---- AlmanacDialog::KeyChar ----
// KeyChar、ShowZombie、ShowPlant 照测试版的行号表排在这个档最后：KeyChar（almanac.cpp 第 1196／1197 行，401290，只有 ret 4，和 ButtonListener::ButtonMouseEnter／
//        ButtonMouseLeave 合并）原为 AlmanacDialog.h 类别里的 virtual void KeyChar(char theChar) {  }；ShowZombie（1200～1202 行）、ShowPlant（1206～1208 行）
//        上游写在 SetPage 与 Update 之间。
//        1051 这三个都没有自己的函数体（KeyChar 的虚函数格子 65567C 指到合并后的 ret 4：42FB50）。
//
// ---- AlmanacDialog::ZombieHasDescription ----
// [1051] 原为 int aStart = GetZombieDefinition(…).mStartingLevel; 与结尾的 return aStart <= aLevel && (…);。
// 原版 403B4E lea ebx,[4*ebx+69DA80h] 只取定义的地址，403B90 才读 [ebx+0Ch]；403B95 jg 出口 false、403B97 jne 出口 true、403B99 cmp byte / 403BA2 setne al