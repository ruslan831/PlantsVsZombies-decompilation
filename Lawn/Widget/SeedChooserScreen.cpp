#include "Precompile.h"   
#include "../Board.h"
#include "../Zombie.h"
#include "GameButton.h"
#include "StoreScreen.h"
#include "../Cutscene.h"
#include "../SeedPacket.h"
#include "../../LawnApp.h"
#include "AlmanacDialog.h"
#include "ImitaterDialog.h"
#include "../System/Music.h"
#include "../../Resources.h"
#include "../../Lawn/Plant.h"
#include "../ToolTipWidget.h"
#include "SeedChooserScreen.h"
#include "../../GameConstants.h"
#include "../System/PlayerInfo.h"
#include "../System/PopDRMComm.h"
#include "../../SexyAppFramework/Dialog.h"
#include "../../SexyAppFramework/MTRand.h"
#include "../../Sexy.TodLib/TodStringFile.h"
#include "../../SexyAppFramework/WidgetManager.h"
#include "../../SexyAppFramework/memmgr.h"  // 测试版这个单元的来源档清单有 memmgr.h；位置是推测的（放在引入区最后）















































// 以下 ImitaterDialog 的函数上游写在 ImitaterDialog.cpp（测试版没有这个档，标头留着）：测试版 map 在 SeedChooserScreen.obj（47F6F0～4833E0）；1051 的 482B00～483372 紧接在 SeedChooserScreen 的第一个函数（483380）之前
//0x482B00
ImitaterDialog::ImitaterDialog() : 
	LawnDialog(gLawnApp, NULL, Dialogs::DIALOG_IMITATER, true, _S("[CHOOSE_SEED_TO_COPY]"), _S(""), _S("[DIALOG_BUTTON_OK]"), Dialog::BUTTONS_YES_NO)
{
	CalcSize(IMITATER_DIALOG_WIDTH - mWidth, IMITATER_DIALOG_HEIGHT - mHeight);
	mToolTip = new ToolTipWidget();
	mClip = false;
	mToolTipSeed = SeedType::SEED_NONE;
	mLawnYesButton->mBtnNoDraw = true;
	mLawnYesButton->mMouseVisible = false;
	mLawnNoButton->mBtnNoDraw = true;
	mLawnNoButton->mMouseVisible = false;
}
//0x482CE0
ImitaterDialog::~ImitaterDialog()
{
	delete mToolTip;
}
// 成段的空行是为了让断言和各句落在测试版 0.9.9.1029 的行号上（TOD_ASSERT 把 __LINE__ 压成 TodAssertFailed 的参数）。例外：ImitaterDialog 建构函数的开头三句、SeedNotRecommendedToPick 的结尾、SeedNotAllowedToPick（低 3 行）、UpdateAfterPurchase 的 EnableStartButton；机器码不同的十五个函数只对上一部分。增删行数不影响 1051。
//0x482D30
SeedType ImitaterDialog::SeedHitTest(int x, int y)
{
	for (SeedType aSeedType = (SeedType)0; aSeedType < SeedType::SEED_GATLINGPEA; aSeedType = (SeedType)(aSeedType + 1))
	{
		if (mApp->SeedTypeAvailable(aSeedType))
		{
			int aSeedX, aSeedY;
			GetSeedPosition(aSeedType, aSeedX, aSeedY);
			// [1051] 原为 if (Rect(aSeedX, aSeedY, SEED_PACKET_WIDTH, SEED_PACKET_HEIGHT).Contains(x, y))。原版没有 Rect，四个比较的次序是
			//        x >= X、y >= Y、x < X + 50、y < Y + 70（482D98 cmp ebp,ecx / jl；482DA0 cmp edx,eax / jl；482DA4 add ecx,32h / cmp ebp,ecx / jge；482DAB add eax,46h / cmp edx,eax / jl），
			//        而且原版这个函数没有 and esp,-8（用 Rect 时编出来有）。
			if (x >= aSeedX && y >= aSeedY && x < aSeedX + SEED_PACKET_WIDTH && y < aSeedY + SEED_PACKET_HEIGHT)
			{
				return aSeedType;
			}
		}
	}
	return SeedType::SEED_NONE;
}







//0x482DD0
void ImitaterDialog::UpdateCursor()
{
	int aMouseX = mApp->mWidgetManager->mLastMouseX - mX;  // [1051] 原为把两个 mLastMouse… 直接写在引数里。原版 482DDF 先读 mLastMouseX、482DE5 再读 mLastMouseY，之后才相减。减 mX／mY 也写在这两句里：测试版 4801A0 两个减法（+001B、+001E）都在第 122 行，呼叫（+0021）在第 124 行
	int aMouseY = mApp->mWidgetManager->mLastMouseY - mY;

	SeedType aSeedType = SeedHitTest(aMouseX, aMouseY);



	if (aSeedType != SeedType::SEED_NONE)
	{
		if (!mApp->mSeedChooserScreen->SeedNotAllowedToPick(aSeedType))
		{














			mApp->SetCursor(CURSOR_HAND);
			return;
		}
	}
	mApp->SetCursor(CURSOR_POINTER);

}

void ImitaterDialog::Update()  //0x482E50
{
	LawnDialog::Update();


	ShowToolTip();
	UpdateCursor();
}

void ImitaterDialog::GetSeedPosition(int theIndex, int& x, int& y)  //0x482E70
{

	int aCol = theIndex % 8;
	int aRow = theIndex / 8;
	x = aCol * (SEED_PACKET_WIDTH + 1) + mWidth / 2 - 210;
	y = aRow * (SEED_PACKET_HEIGHT + 1) + 114;  // [1051] 原为 112
}

void ImitaterDialog::Draw(Graphics* g)  //0x482EC0  // 名字照测试版 PDB：aSeedY→aPacketY、aSeedX→aPacketX
{
	LawnDialog::Draw(g);
	g->SetLinearBlend(true);
	for (SeedType aSeedType = (SeedType)0; aSeedType < SeedType::SEED_GATLINGPEA; aSeedType = (SeedType)(aSeedType + 1))
	{
		if (mApp->SeedTypeAvailable(aSeedType))
		{
			int aPacketX, aPacketY;
			GetSeedPosition(aSeedType, aPacketX, aPacketY);  // 原版 482F16～482F1F xor edx,edx / mov ecx,8 / mov eax,esi / div ecx（无号、商与余一次算出；测试版 480914 同）：回圈变数的范围让 /、% 变成无号。内联的 SeedNotRecommendedToPick 写成 SetBit(aRecFlags, …, false)（uint& 参数）时编成有号的 and／sar，写成 aRecFlags &= ~(1 << …) 时才是这样
			bool aGrayed = mApp->mSeedChooserScreen->SeedNotAllowedToPick(aSeedType) || mApp->mSeedChooserScreen->SeedNotRecommendedToPick(aSeedType);
			// [1051] 原为 aGrayed ? 115 : 255（neg／sbb）。原版 482FA8、482FD2 两支各自压参数（ecx = 73h／0FFh），再共用呼叫
			if (aGrayed)
				DrawSeedPacket(g, aPacketX, aPacketY, SeedType::SEED_IMITATER, aSeedType, 0, 115, true, false);
			else
				DrawSeedPacket(g, aPacketX, aPacketY, SeedType::SEED_IMITATER, aSeedType, 0, 255, true, false);
		}
	}
	mToolTip->Draw(g);
}

void ImitaterDialog::RemoveToolTip()
{
	mToolTip->mVisible = false;
	mToolTipSeed = SeedType::SEED_NONE;
}






















//0x483030
void ImitaterDialog::ShowToolTip()  // 名字照测试版 PDB：aSeedY→aToolY、aSeedX→aToolX
{

	if (!mApp->mWidgetManager->mMouseIn || !mApp->mActive)
	{
		RemoveToolTip();
		return;
	}

	int aMouseX = mApp->mWidgetManager->mLastMouseX - mX;  // [1051] 原为把两个 mLastMouse… 直接写在引数里。原版 48306E 先读 mLastMouseX、483074 再读 mLastMouseY。减 mX／mY 也写在这两句里（同 UpdateCursor：测试版 231、233）
	int aMouseY = mApp->mWidgetManager->mLastMouseY - mY;

	SeedType aSeedType = SeedHitTest(aMouseX, aMouseY);

	if (aSeedType == SeedType::SEED_NONE)
	{
		RemoveToolTip();
		return;
	}

	if (aSeedType == mToolTipSeed)
		return;



	RemoveToolTip();

	uint aRecFlags = mApp->mSeedChooserScreen->SeedNotRecommendedToPick(aSeedType);

	if (mApp->mSeedChooserScreen->SeedNotAllowedToPick(aSeedType))  // 如果不能携带
	{
		mToolTip->SetWarningText(_S("[NOT_ALLOWED_ON_THIS_LEVEL]"));
	}
	else if (aRecFlags)  // 如果不推荐携带
	{
		if (TestBit(aRecFlags, NotRecommend::NOT_RECOMMENDED_NOCTURNAL))
		{
			mToolTip->SetWarningText(_S("[NOCTURNAL_WARNING]"));
		}
		else
		{
			mToolTip->SetWarningText(_S("[NOT_RECOMMENDED_FOR_LEVEL]"));  // [1051] 原为 [NOT_RECOMMEND_FOR_LEVEL]
		}
	}
	else
	{
		mToolTip->SetWarningText(_S(""));
	}

	mToolTip->SetTitle(Plant::GetNameString(SeedType::SEED_IMITATER, aSeedType));
	mToolTip->SetLabel(Plant::GetToolTip(aSeedType));



	int aToolX, aToolY;
	GetSeedPosition(aSeedType, aToolX, aToolY);

	int aToolTipX = (SEED_PACKET_WIDTH - mToolTip->mWidth) / 2 + aToolX;

	mToolTip->mX = aToolTipX;
	mToolTip->mY = SEED_PACKET_HEIGHT + aToolY;
	mToolTip->mVisible = true;

	mToolTipSeed = aSeedType;
}

void ImitaterDialog::MouseDown(int x, int y, int theClickCount)  //0x483270
{
	SeedType aSeedType = SeedHitTest(x, y);

	if (aSeedType != SeedType::SEED_NONE)
	{
		if (!mApp->mSeedChooserScreen->SeedNotAllowedToPick(aSeedType))  // [1051] 原为先存 aSeedChooser。原版 4832D5、4832F1、48331A、48332C 每句都重读 [esi+150h]→[+774h]：每句写 mApp->mSeedChooserScreen
		{
			ChosenSeed& aImitater = mApp->mSeedChooserScreen->mChosenSeeds[SeedType::SEED_IMITATER];
			aImitater.mSeedState = ChosenSeedState::SEED_IN_CHOOSER;
			aImitater.mImitaterType = aSeedType;

			mApp->mSeedChooserScreen->GetSeedPositionInChooser(SeedType::SEED_IMITATER, aImitater.mX, aImitater.mY);

			mApp->mSeedChooserScreen->ClickedSeedInChooser(aImitater);

			mApp->mSeedChooserScreen->UpdateImitaterButton();

			mApp->KillDialog(mId);
		}
	}
	else
	{




		Widget::MouseDown(x, y, theClickCount);
	}
}

//0x483370
// 上游写在 ImitaterDialog.h 的类别里（{ ; }）。写在这里的证据：① 原版 483370 是一个只有 ret 0Ch 的函数，
//        位置紧跟在 ImitaterDialog::MouseDown（483270～48336E）之后、SeedChooserScreen::SeedChooserScreen（483380）之前；写在类别里的话
//        它会排在 ImitaterDialog 建构函数的前面（关掉相同函数的合并、实际连结时看到的）。
void ImitaterDialog::MouseUp(int x, int y, int theClickCount)  //        ② 测试版 PDB：SeedChooserScreen.obj 的符号串里 ImitaterDialog::MouseUp 行号 319～324，前一个是 ImitaterDialog::MouseDown（288～316）、 后一个是 SeedChooserScreen::SeedChooserScreen（327～517）
{
}

SeedChooserScreen::SeedChooserScreen()  //0x483380
{
	mApp = (LawnApp*)gSexyAppBase;
	mBoard = mApp->mBoard;
	mClip = false;
	mSeedsInFlight = 0;  // mSeedChooserAge = 0;  原版并没有初始化 mSeedChooserAge
	mSeedsInBank = 0;
	mLastMouseX = -1;
	mLastMouseY = -1;
	mChooseState = CHOOSE_NORMAL;
	mViewLawnTime = 0;
	mToolTip = new ToolTipWidget();
	mToolTipSeed = -1;

	mStartButton = new GameButton(SeedChooserScreen::SeedChooserScreen_Start);
	mStartButton->SetLabel(_S("[LETS_ROCK_BUTTON]"));  // [1051] 原为 [PLAY_BUTTON]
	mStartButton->mButtonImage = Sexy::IMAGE_SEEDCHOOSER_BUTTON;
	mStartButton->mOverImage = NULL;
	mStartButton->mDownImage = NULL;
	mStartButton->mDisabledImage = Sexy::IMAGE_SEEDCHOOSER_BUTTON_DISABLED;
	mStartButton->mOverOverlayImage = Sexy::IMAGE_SEEDCHOOSER_BUTTON_GLOW;
	mStartButton->SetFont(Sexy::FONT_DWARVENTODCRAFT18YELLOW);  // [1051] 原为 FONT_DWARVENTODCRAFT15
	mStartButton->mColors[ButtonWidget::COLOR_LABEL_HILITE] = Color::White;  // [1051] 上游没有这一句（原版 48353B～483567）
	mStartButton->Resize(154, 545, 156, 42);
	mStartButton->mTextOffsetY = -1;
	EnableStartButton(false);

	mMenuButton = new GameButton(SeedChooserScreen::SeedChooserScreen_Menu);
	mMenuButton->SetLabel(_S("[MENU_BUTTON]"));
	mMenuButton->Resize(681, -10, 117, 46);
	mMenuButton->mDrawStoneButton = true;

	mRandomButton = new GameButton(SeedChooserScreen::SeedChooserScreen_Random);
	mRandomButton->SetLabel(_S("(Debug Play)"));
	mRandomButton->mButtonImage = Sexy::IMAGE_BLANK;
	mRandomButton->mOverImage = Sexy::IMAGE_BLANK;
	mRandomButton->mDownImage = Sexy::IMAGE_BLANK;
	mRandomButton->SetFont(Sexy::FONT_BRIANNETOD12);
	mRandomButton->mColors[0] = Color(255, 240, 0);
	mRandomButton->mColors[1] = Color(200, 200, 255);
	mRandomButton->Resize(332, 546, 100, 30);

	if (!mApp->mTodCheatKeys)
	{
		mRandomButton->mBtnNoDraw = true;
		mRandomButton->mDisabled = true;
	}
	// [1051] 原为先存 aBtnColor／aBtnImage／aOverImage 三个区域变数、三颗按钮都用它们。原版每颗按钮都重读两个全局图片 （48386A／48387C、483A22／483A33、483B8E／483B9F 读 [6A75E4]／[6A7780]），中间的呼叫不改这两个指针； 颜色每次赋值都另建一个 Color(42, 42, 90) 暂存物件（4838BA mov edx,2Ah / push 5Ah / call 5643D0）
	mViewLawnButton = new GameButton(SeedChooserScreen::SeedChooserScreen_ViewLawn);
	mViewLawnButton->SetLabel(_S("[VIEW_LAWN]"));
	mViewLawnButton->mButtonImage = Sexy::IMAGE_SEEDCHOOSER_BUTTON2;
	mViewLawnButton->mOverImage = Sexy::IMAGE_SEEDCHOOSER_BUTTON2_GLOW;
	mViewLawnButton->mDownImage = NULL;
	mViewLawnButton->SetFont(Sexy::FONT_BRIANNETOD12);
	mViewLawnButton->mColors[0] = Color(42, 42, 90);
	mViewLawnButton->mColors[1] = Color(42, 42, 90);
	mViewLawnButton->Resize(22, 561, 111, 26);  // [1051] 原为 aImageWidth, aImageHeight（读图片的宽高）；原版三颗小按钮的大小写死 111×26
	mViewLawnButton->mParentWidget = this;
	mViewLawnButton->mTextOffsetY = 1;

	if (!mBoard->mCutScene->IsSurvivalRepick())
	{
		mViewLawnButton->mBtnNoDraw = true;
		mViewLawnButton->mDisabled = true;
	}

	mAlmanacButton = new GameButton(SeedChooserScreen::SeedChooserScreen_Almanac);
	mAlmanacButton->SetLabel(_S("[ALMANAC_BUTTON]"));
	mAlmanacButton->mButtonImage = Sexy::IMAGE_SEEDCHOOSER_BUTTON2;
	mAlmanacButton->mOverImage = Sexy::IMAGE_SEEDCHOOSER_BUTTON2_GLOW;
	mAlmanacButton->mDownImage = NULL;
	mAlmanacButton->SetFont(Sexy::FONT_BRIANNETOD12);
	mAlmanacButton->mColors[0] = Color(42, 42, 90);
	mAlmanacButton->mColors[1] = Color(42, 42, 90);
	mAlmanacButton->Resize(560, 572, 111, 26);  // [1051] 原为 aImageWidth, aImageHeight
	mAlmanacButton->mParentWidget = this;
	mAlmanacButton->mTextOffsetY = 1;

	mStoreButton = new GameButton(SeedChooserScreen::SeedChooserScreen_Store);
	mStoreButton->SetLabel(_S("[SHOP_BUTTON]"));
	mStoreButton->mButtonImage = Sexy::IMAGE_SEEDCHOOSER_BUTTON2;
	mStoreButton->mOverImage = Sexy::IMAGE_SEEDCHOOSER_BUTTON2_GLOW;
	mStoreButton->mDownImage = NULL;
	mStoreButton->SetFont(Sexy::FONT_BRIANNETOD12);
	mStoreButton->mColors[0] = Color(42, 42, 90);
	mStoreButton->mColors[1] = Color(42, 42, 90);
	mStoreButton->Resize(680, 572, 111, 26);  // [1051] 原为 aImageWidth, aImageHeight
	mStoreButton->mParentWidget = this;
	mStoreButton->mTextOffsetY = 1;

	mImitaterButton = new GameButton(SeedChooserScreen::SeedChooserScreen_Imitater);
	mImitaterButton->mButtonImage = Sexy::IMAGE_IMITATERSEED;
	mImitaterButton->mOverImage = Sexy::IMAGE_IMITATERSEED;
	mImitaterButton->mDownImage = Sexy::IMAGE_IMITATERSEED;
	mImitaterButton->mDisabledImage = Sexy::IMAGE_IMITATERSEEDDISABLED;
	mImitaterButton->Resize(464, 515, Sexy::IMAGE_IMITATERSEED->mWidth, Sexy::IMAGE_IMITATERSEED->mHeight);
	mImitaterButton->mParentWidget = this;

	if (!mApp->CanShowAlmanac())
	{
		mAlmanacButton->mBtnNoDraw = true;
		mAlmanacButton->mDisabled = true;
	}

	if (!mApp->CanShowStore())
	{
		mStoreButton->mBtnNoDraw = true;
		mStoreButton->mDisabled = true;
	}
	DBG_ASSERT(mApp->GetSeedsAvailable() < NUM_SEED_TYPES);
	memset(mChosenSeeds, 0, sizeof(mChosenSeeds));

	for (SeedType aSeedType = SEED_PEASHOOTER; aSeedType < NUM_SEEDS_IN_CHOOSER; aSeedType = (SeedType)(aSeedType + 1))
	{


		ChosenSeed& aChosenSeed = mChosenSeeds[aSeedType];
		aChosenSeed.mSeedType = aSeedType;

		GetSeedPositionInChooser(aSeedType, aChosenSeed.mX, aChosenSeed.mY);
		aChosenSeed.mTimeStartMotion = 0;
		aChosenSeed.mTimeEndMotion = 0;
		aChosenSeed.mStartX = aChosenSeed.mX;
		aChosenSeed.mStartY = aChosenSeed.mY;
		aChosenSeed.mEndX = aChosenSeed.mX;
		aChosenSeed.mEndY = aChosenSeed.mY;
		// [1051] 原为 ?:（sete）。原版 483DDA 先存 3，其余成员都写完之后 483DF4 jne 才改写成 4：先设再改写
		aChosenSeed.mSeedState = SEED_IN_CHOOSER;
		aChosenSeed.mSeedIndexInBank = 0;
		aChosenSeed.mRefreshCounter = 0;
		aChosenSeed.mRefreshing = false;
		aChosenSeed.mImitaterType = SEED_NONE;
		aChosenSeed.mCrazyDavePicked = false;

		if (aSeedType == SEED_IMITATER)

			aChosenSeed.mSeedState = SEED_PACKET_HIDDEN;
	}


	if (mBoard->mCutScene->IsSurvivalRepick())
	{
		for (int anIdx = 0; anIdx < mBoard->mSeedBank->mNumPackets; anIdx++)
		{
			SeedPacket* aSeedPacket = &mBoard->mSeedBank->mSeedPackets[anIdx];

			ChosenSeed& aChosenSeed = mChosenSeeds[aSeedPacket->mPacketType];














			aChosenSeed.mRefreshing = aSeedPacket->mRefreshing;
			aChosenSeed.mRefreshCounter = aSeedPacket->mRefreshCounter;
		}



		mBoard->mSeedBank->mNumPackets = 0;
	}

	if (mApp->mGameMode == GAMEMODE_CHALLENGE_SEEING_STARS)
	{
		ChosenSeed& aStarFruit = mChosenSeeds[SEED_STARFRUIT];

		int aX = mBoard->GetSeedPacketPositionX(0); aStarFruit.mX = aX;
		aStarFruit.mY = 8;  // 原为一句 aStarFruit.mX = aX, aStarFruit.mY = 8;（写在 aX 的下一行）。测试版 481250：mX 的存入（+0A2F）与 GetSeedPacketPositionX 同在第 500 行，mY 的常数 8（+0A35）在第 501 行
		aStarFruit.mEndX = aX, aStarFruit.mEndY = 8;  // [1051] 原为 mStartX／mStartY 在 mEndX／mEndY 之前。原版 483EE3 先存 mEndX／mEndY（+788h／+78Ch），483EEF 才存 mStartX／mStartY

		aStarFruit.mStartX = aX, aStarFruit.mStartY = 8;

		aStarFruit.mSeedState = SEED_IN_BANK;
		aStarFruit.mSeedIndexInBank = 0;
		mSeedsInBank++;
	}

	if (mApp->IsAdventureMode() && !mApp->IsFirstTimeAdventureMode())
	{
		CrazyDavePickSeeds();
	}

	UpdateImitaterButton();
}

int SeedChooserScreen::PickFromWeightedArrayUsingSpecialRandSeed(const TodWeightedArray* theArray, int theCount, MTRand& theLevelRNG)  // 原为 static、TodWeightedArray*。测试版 47F740 的修饰名是 ?PickFromWeightedArrayUsingSpecialRandSeed@SeedChooserScreen@@QAEHPBVTodWeightedArray@@HAAVMTRand@Sexy@@@Z
{
	int aTotalWeight = 0;

	for (int i = 0; i < theCount; i++)
	{
		aTotalWeight += theArray[i].mWeight;
	}

	TOD_ASSERT(aTotalWeight > 0);  // 原为 DBG_ASSERT（1051 两者都不产生代码）。测试版 47F77A 呼叫 TodAssertFailed（第 528 行）

	int aRndResult = theLevelRNG.Next((unsigned long)aTotalWeight);

	int aWeight = 0;

	for (int j = 0; j < theCount; j++)
	{
		aWeight += theArray[j].mWeight;

		if (aRndResult < aWeight)  // [1051] 原为 aWeight > aRndResult。原版内联处 4841A4 cmp eax(随机数),edx / jl

			return theArray[j].mItem;
	}


	TOD_ASSERT();  // 原为 DBG_ASSERT(false)。测试版 47F7C7 呼叫 TodAssertFailed（第 544 行，条件字串是空的）
}

void SeedChooserScreen::CrazyDavePickSeeds()  //0x483F70
{
	TodWeightedArray aSeedArray[NUM_SEED_TYPES];
	for (SeedType aSeedType = SEED_PEASHOOTER; aSeedType < NUM_SEEDS_IN_CHOOSER; aSeedType = (SeedType)(aSeedType + 1))
	{
		aSeedArray[aSeedType].mItem = aSeedType;
		uint aRecFlags = SeedNotRecommendedToPick(aSeedType);
		// [1051] 原为 aRecFlags || (aSeedType == SEED_GATLINGPEA && !mPurchases[STORE_ITEM_PLANT_GATLINGPEA]) || !SeedTypeAvailable(aSeedType) || …。
		//        原版 483FDC～48400D 先看内联的 SeedTypeAvailable（机枪豌豆看 mPurchases > 0），再 test ebx（aRecFlags）；没有另外的机枪豌豆判断
		if (!mApp->SeedTypeAvailable(aSeedType) || aRecFlags ||
			SeedNotAllowedToPick(aSeedType) || Plant::IsUpgrade(aSeedType) || aSeedType == SEED_IMITATER || aSeedType == SEED_UMBRELLA || aSeedType == SEED_BLOVER)
		{
			aSeedArray[aSeedType].mWeight = 0;
		}
		else
		{
			aSeedArray[aSeedType].mWeight = 1;
		}
	}
	// [1051] 原为先看 ZOMBIE_BUNGEE。原版 484098 先 cmp [eax+54EAh]（投石车，22），4840A1 才 cmp [eax+54E8h]（蹦极，20）
	if (mBoard->mZombieAllowed[ZOMBIE_CATAPULT] || mBoard->mZombieAllowed[ZOMBIE_BUNGEE])
	{
		aSeedArray[SEED_UMBRELLA].mWeight = 1;
	}
	if (mBoard->mZombieAllowed[ZOMBIE_BALLOON] || mBoard->StageHasFog())
	{
		aSeedArray[SEED_BLOVER].mWeight = 1;
	}
	if (mBoard->StageHasRoof())
	{
		aSeedArray[SEED_TORCHWOOD].mWeight = 0;
	}
	
	MTRand aLevelRNG = MTRand(mBoard->GetLevelRandSeed());
	for (int i = 0; i < 3; i++)
	{
		SeedType aPickedSeed = (SeedType)PickFromWeightedArrayUsingSpecialRandSeed(aSeedArray, NUM_SEEDS_IN_CHOOSER, aLevelRNG);
		aSeedArray[aPickedSeed].mWeight = 0;
		ChosenSeed& aChosenSeed = mChosenSeeds[aPickedSeed];

		int aPosX = mBoard->GetSeedPacketPositionX(i);
		aChosenSeed.mX = aPosX;
		aChosenSeed.mY = 8;
		// [1051] 原为 mStartX、mStartY 写在 mEndX、mEndY 之前。原版 4841E2 先写 [esi+1Ch]（mEndY）再写 [esi+14h]（mStartY）、4841EF 先写 mEndX 再写 mStartX
		aChosenSeed.mEndX = aPosX;
		aChosenSeed.mEndY = 8;
		aChosenSeed.mStartX = aPosX;
		aChosenSeed.mStartY = 8;
		aChosenSeed.mSeedState = SEED_IN_BANK;
		aChosenSeed.mSeedIndexInBank = i;
		aChosenSeed.mCrazyDavePicked = true;
		mSeedsInBank++;
	}
}



























//0x484220
bool SeedChooserScreen::Has7Rows()
{
	// 原为第一行先宣告一个没有用到的 PlayerInfo* aPlayer = mApp->mPlayerInfo;（读取没有副作用，有没有它结果相同）。
	//        原版 484226 mov edi,[ebp+0D10h] / 48422C mov eax,[edi+82Ch] 之后，484243（购买数）与 484257（下一个判断）都沿用 eax／edi、
	//        不重读：小型 LTCG 实验里，有这一句时 HasFinishedAdventure 之后重读 mApp 与 mPlayerInfo，没有它就沿用。
	//        判断写成：HasFinishedAdventure 自己 return（原版 48423C pop edi / mov al,1 / ret），其余照测试版 47F7F0 第 643 行
	//        的次序写成一个条件（购买数＝SeedTypeAvailable(SEED_GATLINGPEA)，内联之后就是 [mPlayerInfo+1C0h] > 0；求值的次序不变）。
	// 购买数的判断原为“不等于 0”（没有写比较）。原版 484243 cmp dword ptr [eax+1C0h],0 / 484251 jg 4843ED：是“大于 0”。
	//        【会改变行为】只有购买数是负数时不同。写成 SeedTypeAvailable(SEED_GATLINGPEA)，比较仍是“大于 0”。
	//        测试版 47F7F0 在同一个位置呼叫 HasSeedType(SEED_GATLINGPEA)（47F80E），里面也是购买数“大于 0”（44B602 cmp [eax+1C0h],ecx / 44B609 setg）
	if (mApp->HasFinishedAdventure()) return true;
	// [1051] 原为 SEED_TWINSUNFLOWER～SEED_COBCANNON 之前的回圈并跳过地刺王；原版 0x484220 是逐项判断这七种（含再判断一次机枪豌豆、含玉米加农炮）
	if (mApp->SeedTypeAvailable(SEED_GATLINGPEA) ||
		mApp->HasSeedType(SEED_TWINSUNFLOWER) ||
		mApp->HasSeedType(SEED_GLOOMSHROOM) ||
		mApp->HasSeedType(SEED_CATTAIL) ||
		mApp->HasSeedType(SEED_WINTERMELON) ||
		mApp->SeedTypeAvailable(SEED_GATLINGPEA) ||
		mApp->HasSeedType(SEED_GOLD_MAGNET) ||
		mApp->HasSeedType(SEED_COBCANNON)) return true;
	return false;
}
void SeedChooserScreen::GetSeedPositionInChooser(int theIndex, int& x, int& y)  //0x484400
{
	if (theIndex == SEED_IMITATER)
	{
		x = mImitaterButton->mX;
		y = mImitaterButton->mY;
		return;
	}

	int aRow = theIndex / 8;
	int aCol = theIndex % 8;

	x = aCol * 53 + 22;
	// [1051] 原为 if (Has7Rows()) { 70／123 } else { 73／128 }。原版 484450 jne 484463（7 行那一支排在最后），
	// 484452 imul esi,esi,49h / add esi,80h 紧接在判断之后：条件取反、不成立的那一支在前
	if (!Has7Rows())
	{
		y = aRow * 73 + 128;
	}
	else
	{
		y = aRow * 70 + 123;
	}
}

void SeedChooserScreen::GetSeedPositionInBank(int theIndex, int& x, int& y)  //0x484480
{
	x = mBoard->mSeedBank->mX - mX + mBoard->GetSeedPacketPositionX(theIndex);
	y = mBoard->mSeedBank->mY - mY + 8;
}

SeedChooserScreen::~SeedChooserScreen()  //0x4844D0
{
	if (mStartButton) delete mStartButton;
	if (mRandomButton) delete mRandomButton;
	if (mViewLawnButton) delete mViewLawnButton;
	if (mAlmanacButton) delete mAlmanacButton;
	if (mImitaterButton) delete mImitaterButton;
	if (mStoreButton) delete mStoreButton;
	if (mToolTip) delete mToolTip;
	if (mMenuButton) delete mMenuButton;
}

unsigned int SeedChooserScreen::SeedNotRecommendedToPick(SeedType theSeedType)  //0x4845E0
{
	uint aRecFlags = mBoard->SeedNotRecommendedForLevel(theSeedType);
	// 原为 if (TestBit(…) && PickedPlantType(…)) 一句。测试版 480220 的行号：696 呼叫、698 TestBit、701 PickedPlantType、
	if (TestBit(aRecFlags, NOT_RECOMMENDED_NOCTURNAL))  //        703 SetBit、707 return、708 }＝两个 if 巢状、各有大括号（独立的函数体两种写法相同）
	{

		if (PickedPlantType(SEED_INSTANT_COFFEE))
		{
			aRecFlags &= ~(1 << NOT_RECOMMENDED_NOCTURNAL);  // 原为 SetBit(aRecFlags, NOT_RECOMMENDED_NOCTURNAL, false)（同一个运算）。见 ImitaterDialog::Draw 的说明
		}
	}
	return aRecFlags;




}

bool SeedChooserScreen::SeedNotAllowedToPick(SeedType theSeedType)  //0x484620
{
	if (mApp->mGameMode == GAMEMODE_CHALLENGE_LAST_STAND)  // 原为 return 模式 && (五种植物); 一句，那样编出来是 mov eax,1，1051 48463C 是 mov al,1。测试版 47F980：712 比模式、718 比植物（五种各一行，记在末行）、720 return true、724 false、725 }＝两层 if、各有大括号
	{
		if (theSeedType == SEED_SUNFLOWER ||
			theSeedType == SEED_SUNSHROOM ||
			theSeedType == SEED_TWINSUNFLOWER ||
			theSeedType == SEED_SEASHROOM ||
			theSeedType == SEED_PUFFSHROOM)
		{
			return true;
		}
	}

	return false;
}
bool SeedChooserScreen::SeedNotAllowedDuringTrial(SeedType theSeedType)  //0x484640
{
	if (mApp->IsTrialStageLocked() && (theSeedType == SEED_SQUASH || theSeedType == SEED_THREEPEATER))
		return true;
	return false;
}
void SeedChooserScreen::Draw(Graphics* g)  //0x484690  // 名字照测试版 PDB：aPosX→x、aPosY→y
{
	if (mApp->GetDialog(DIALOG_STORE) || mApp->GetDialog(DIALOG_ALMANAC))
		return;

	g->SetLinearBlend(true);
	// 原为 if (!ChooseSeedsOnCurrentLevel() || (mCutScene && IsBeforePreloading())) return; 一句。测试版 481D70 第 737 行
	//        ChooseSeedsOnCurrentLevel、第 742 行 IsBeforePreloading（隔 5 行）：两个条件各自 return
	if (!mBoard->ChooseSeedsOnCurrentLevel())
	{
		return;
	}

	if (mBoard->mCutScene && mBoard->mCutScene->IsBeforePreloading())
	{
		return;
	}

	g->DrawImage(Sexy::IMAGE_SEEDCHOOSER_BACKGROUND, 0, 87);
	if (mApp->HasSeedType(SEED_IMITATER))
	{
		g->DrawImage(Sexy::IMAGE_SEEDCHOOSER_IMITATERADDON, 459, 503);
	}
	TodDrawString(g, _S("[CHOOSE_YOUR_PLANTS]"), 229, 110, Sexy::FONT_DWARVENTODCRAFT18YELLOW, Color::White, DS_ALIGN_CENTER);  // [1051] 原为 [CHOOSE_YOUR_SEEDS]

	// [1051] 原为 Has7Rows() ? 48 : 40（neg／sbb）。原版 484806 呼叫之前先存 28h，484815 je 跳过 484817 的改写：先设再改写
	int aNumSeeds = 40;
	if (Has7Rows())
		aNumSeeds = 48;
	for (SeedType aSeedShadow = SEED_PEASHOOTER; aSeedShadow < aNumSeeds; aSeedShadow = (SeedType)(aSeedShadow + 1))
	{
		int x, y;
		GetSeedPositionInChooser(aSeedShadow, x, y);
		if (aSeedShadow == SEED_IMITATER)
		{
			continue;
		}

		if (mApp->SeedTypeAvailable(aSeedShadow))
		{
			ChosenSeed& aChosenSeed = mChosenSeeds[aSeedShadow];
			if (aChosenSeed.mSeedState != SEED_IN_CHOOSER)
			{
				DrawSeedPacket(g, x, y, aSeedShadow, SEED_NONE, 0, 55, true, false);
			}
		}
		else  // 上游这一支带大括号。测试版 481D70：798 的 jmp（}）、800 DrawImage，中间只有 else 一行
			g->DrawImage(Sexy::IMAGE_SEEDPACKETSILHOUETTE, x, y);
	}

	int aNumSeedsInBank = mBoard->mSeedBank->mNumPackets;
	for (int anIndex = 0; anIndex < aNumSeedsInBank; anIndex++)
	{
		if (FindSeedInBank(anIndex) == SEED_NONE)
		{
			int x, y;
			GetSeedPositionInBank(anIndex, x, y);
			g->DrawImage(Sexy::IMAGE_SEEDPACKETSILHOUETTE, x, y);
		}
	}

	for (SeedType aSeedType = SEED_PEASHOOTER; aSeedType < NUM_SEEDS_IN_CHOOSER; aSeedType = (SeedType)(aSeedType + 1))
	{
		// [1051] 原为先存 ChosenSeedState aSeedState（在 SeedTypeAvailable 之前读）。原版在呼叫之后才读 mSeedState（48499E）、先比 2（4849A5）再比 0，
		//        484A22、484A54、484A6E 每次重读 [ebx+24h]：直接读成员；ChosenSeed 的位址（4849A8）也在呼叫之后才算。结果相同（其间的呼叫都不写 mChosenSeeds）
		if (mApp->SeedTypeAvailable(aSeedType))  // 上游是一个 if，和下面的状态条件用 && 连起来；不带 LTCG 编译时两种写法相同，整个建置里写成一个 if 时和 1051 不同，分成两层时相同（对照建置）
		{
			ChosenSeed& aChosenSeed = mChosenSeeds[aSeedType];
			if (aChosenSeed.mSeedState != SEED_FLYING_TO_CHOOSER && aChosenSeed.mSeedState != SEED_FLYING_TO_BANK &&
				aChosenSeed.mSeedState != SEED_PACKET_HIDDEN && (aChosenSeed.mSeedState == SEED_IN_CHOOSER || mBoard->mCutScene->mSeedChoosing))
			{
				bool aGrayed = false;
				// [1051] 原为 if (((A || B) && mSeedState == SEED_IN_CHOOSER) || C) aGrayed = true;。原版 484A22、484A54 在 A、B 之后各比一次 [ebx+24h]
				//        （B 只读成员，A 成立而状态不同时多算一次 B，结果相同）
				// 三个呼叫上游传 aSeedType。原版 4849E9 mov esi,[ebx+20h]（aChosenSeed.mSeedType）、484A3B～484A4F 比 esi、484A5A mov ebx,esi 再 call 484640，
				//        aSeedType 存在 [esp+20h]（48495F、484AD1）：传的是 aChosenSeed.mSeedType。结果相同：mSeedType 只在构造函数（第 443 行）写成下标本身
				if (SeedNotRecommendedToPick(aChosenSeed.mSeedType) && aChosenSeed.mSeedState == SEED_IN_CHOOSER)
					aGrayed = true;
				else if (SeedNotAllowedToPick(aChosenSeed.mSeedType) && aChosenSeed.mSeedState == SEED_IN_CHOOSER)
					aGrayed = true;
				else if (SeedNotAllowedDuringTrial(aChosenSeed.mSeedType))
					aGrayed = true;

				int x = aChosenSeed.mX;
				int y = aChosenSeed.mY;
				if (aChosenSeed.mSeedState == SEED_IN_BANK)
				{
					x -= mX;
					y -= mY;
				}
				// [1051] 原为 aGrayed ? 115 : 255（neg／sbb）。原版 484AC0 mov ecx,73h / jne / 484AC7 mov ecx,0FFh，其余参数只压一次（484A9B～484ABF）；写成两支照测试版（第 881、885 行各一句，各自压 115、255）
				if (aGrayed)
					DrawSeedPacket(g, x, y, aChosenSeed.mSeedType, aChosenSeed.mImitaterType, 0, 115, true, false);
				else
					DrawSeedPacket(g, x, y, aChosenSeed.mSeedType, aChosenSeed.mImitaterType, 0, 255, true, false);
			}
		}
	}

	mImitaterButton->Draw(g);
	for (SeedType aSeedType = SEED_PEASHOOTER; aSeedType < NUM_SEEDS_IN_CHOOSER; aSeedType = (SeedType)(aSeedType + 1))
	{
		// [1051] 同上：原版 484B31 在呼叫之后才读 mSeedState、先比 2（484B38），484B3B 才算 ChosenSeed 的位址。结果相同
		if (mApp->SeedTypeAvailable(aSeedType))   
		{
			ChosenSeed& aChosenSeed = mChosenSeeds[aSeedType];
			if (aChosenSeed.mSeedState == SEED_FLYING_TO_CHOOSER || aChosenSeed.mSeedState == SEED_FLYING_TO_BANK)
			{
				DrawSeedPacket(g, aChosenSeed.mX, aChosenSeed.mY, aChosenSeed.mSeedType, aChosenSeed.mImitaterType, 0, 255, true, false);
			}
		}
	}

	mStartButton->Draw(g);
	mRandomButton->Draw(g);
	mViewLawnButton->Draw(g);
	mAlmanacButton->Draw(g);
	mStoreButton->Draw(g);
	Graphics aBoardFrameG = Graphics(*g);
	aBoardFrameG.mTransX -= mX;
	aBoardFrameG.mTransY -= mY;
	mMenuButton->Draw(&aBoardFrameG);
	mToolTip->Draw(g);
}


































































//0x484C30
void SeedChooserScreen::UpdateViewLawn()
{
	if (mChooseState != CHOOSE_VIEW_LAWN) return;




	mViewLawnTime++;

	if (mViewLawnTime == 100)
	{
		mBoard->DisplayAdviceAgain("[CLICK_TO_CONTINUE]", MESSAGE_STYLE_HINT_STAY, ADVICE_CLICK_TO_CONTINUE);
	}
	else if (mViewLawnTime == 251)
	{

		mViewLawnTime = 250;
	}

	if (mViewLawnTime <= 100)  // 说明见档尾（SeedChooserScreen::UpdateViewLawn）
	{
		int aBoardX = BOARD_IMAGE_WIDTH_OFFSET - mApp->mWidth;


		int anOffsetX = TodAnimateCurve(0, 100, mViewLawnTime, aBoardX, 0, CURVE_EASE_IN_OUT);
		mBoard->Move(-anOffsetX, 0);

		int aSeedChooserY = SEED_CHOOSER_OFFSETSCREEN_OFFSET - Sexy::IMAGE_SEEDCHOOSER_BACKGROUND->mHeight;


		int anOffsetY = TodAnimateCurve(0, 40, mViewLawnTime, aSeedChooserY, SEED_CHOOSER_OFFSETSCREEN_OFFSET, CURVE_EASE_IN_OUT);
		Move(0, anOffsetY);
	}

	else if (mViewLawnTime <= 250)
	{
		mBoard->Move(0, 0);
		Move(0, SEED_CHOOSER_OFFSETSCREEN_OFFSET);
	}
	else if (mViewLawnTime <= 350)
	{
		mBoard->ClearAdvice(ADVICE_CLICK_TO_CONTINUE);

		int aBoardX = BOARD_IMAGE_WIDTH_OFFSET - mApp->mWidth;

		int anOffsetX = TodAnimateCurve(250, 350, mViewLawnTime, 0, aBoardX, CURVE_EASE_IN_OUT);
		mBoard->Move(-anOffsetX, 0);


		int aSeedChooserY = SEED_CHOOSER_OFFSETSCREEN_OFFSET - Sexy::IMAGE_SEEDCHOOSER_BACKGROUND->mHeight;

		int anOffsetY = TodAnimateCurve(310, 350, mViewLawnTime, SEED_CHOOSER_OFFSETSCREEN_OFFSET, aSeedChooserY, CURVE_EASE_IN_OUT);
		Move(0, anOffsetY);
	}
	else
	{
		mChooseState = CHOOSE_NORMAL;
		mViewLawnTime = 0;
		mMenuButton->mDisabled = false;
	}
}

void SeedChooserScreen::LandFlyingSeed(ChosenSeed& theChosenSeed)  //0x484FD0
{
	if (theChosenSeed.mSeedState == SEED_FLYING_TO_BANK)
	{
		theChosenSeed.mTimeStartMotion = 0;  // [1051] 原为 mX、mY 在前、mSeedState 在最后。原版 mSeedState 的写入（484FE8）在 mY（484FEF）之前；次序照测试版：mX、mY 在第 995、996 行（480260），前三句见 PickRandomSeeds 内联的这一支（480500～480505）
		theChosenSeed.mTimeEndMotion = 0;
		theChosenSeed.mSeedState = SEED_IN_BANK;
		theChosenSeed.mX = theChosenSeed.mEndX;
		theChosenSeed.mY = theChosenSeed.mEndY;
		mSeedsInFlight--;
	}





	else if (theChosenSeed.mSeedState == SEED_FLYING_TO_CHOOSER)
	{
		theChosenSeed.mTimeStartMotion = 0;  // 原为 mX、mY 在前。测试版 PickRandomSeeds（4803E0）内联的这一支与上一支同样先存两个时间、mSeedState，最后 mX、mY
		theChosenSeed.mTimeEndMotion = 0;
		theChosenSeed.mSeedState = SEED_IN_CHOOSER;
		theChosenSeed.mX = theChosenSeed.mEndX;
		theChosenSeed.mY = theChosenSeed.mEndY;
		mSeedsInFlight--;






		if (theChosenSeed.mSeedType == SEED_IMITATER)
		{
			theChosenSeed.mSeedState = SEED_PACKET_HIDDEN;
			theChosenSeed.mImitaterType = SEED_NONE;
			UpdateImitaterButton();
		}
	}
}

void SeedChooserScreen::UpdateCursor()  //0x485040
{
	if (mApp->GetDialogCount() || mBoard->mCutScene->IsInShovelTutorial() || mApp->mGameMode == GAMEMODE_UPSELL) return;
	SeedType aMouseSeedType = SeedHitTest(mLastMouseX, mLastMouseY);
	if (aMouseSeedType != SEED_NONE)
	{
		ChosenSeed& aMouseChosenSeed = mChosenSeeds[aMouseSeedType];
		if (aMouseChosenSeed.mSeedState == SEED_IN_BANK && aMouseChosenSeed.mCrazyDavePicked)
			aMouseSeedType = SEED_NONE;
	}

	// [1051] 原为 … && ((aMouseSeedType != SEED_NONE && !SeedNotAllowedToPick(aMouseSeedType)) || mRandomButton->IsMouseOver() || …)。
	//        【照原版改，极端情况下行为不同】原版只有在鼠标不在任何卡片上时才去问那七个按钮；鼠标在一张“不许选”的卡片上时直接是普通指针，不再看按钮：
	//        4850E9 cmp eax,-1 / je 485118（按钮那一串）；4850FB jne 485181（手形）；485101 call SeedNotAllowedToPick / test al,al / je 485181；
	//        紧接着 48510A 就是普通指针（xor eax,eax / jmp SetCursor）；按钮那一串最后是 48517F je 48510A。
	//        小型 LTCG 实验（四种写法）：这个写法的区块次序和原版相同；?: 的写法会多出 sete。卡片和按钮在画面上不重叠，平常看不出差别。
	if (mMouseVisible && mChooseState != CHOOSE_VIEW_LAWN && ((aMouseSeedType != SEED_NONE && !SeedNotAllowedToPick(aMouseSeedType)) ||
		(aMouseSeedType == SEED_NONE && (mRandomButton->IsMouseOver() || mViewLawnButton->IsMouseOver() || mAlmanacButton->IsMouseOver() || mImitaterButton->IsMouseOver() ||
		mStoreButton->IsMouseOver() || mMenuButton->IsMouseOver() || mStartButton->IsMouseOver()))))
		mApp->SetCursor(CURSOR_HAND);
	else
		mApp->SetCursor(CURSOR_POINTER);
}












































































//0x4851A0
void SeedChooserScreen::Update()
{
	Widget::Update();

	mLastMouseX = mApp->mWidgetManager->mLastMouseX;
	mLastMouseY = mApp->mWidgetManager->mLastMouseY;

	mSeedChooserAge++;
	mToolTip->Update();

	for (SeedType aSeedType = SEED_PEASHOOTER; aSeedType < NUM_SEEDS_IN_CHOOSER; aSeedType = (SeedType)(aSeedType + 1))
	{
		if (mApp->SeedTypeAvailable(aSeedType))
		{
			ChosenSeed& aChosenSeed = mChosenSeeds[aSeedType];
			if (aChosenSeed.mSeedState == SEED_FLYING_TO_BANK || aChosenSeed.mSeedState == SEED_FLYING_TO_CHOOSER)
			{
				// 原为先把 mTimeStartMotion、mTimeEndMotion 存进区域变量。测试版 483400 每次呼叫之前都重读 [esi-4]／[esi-8]（第 1158、1166 行）：两次呼叫都直接写成员；
				//        原版只读一次（48524A mov edi,[esi+0Ch]、48524D mov ebx,[esi+8]），两次呼叫共用。结果相同
				aChosenSeed.mX = TodAnimateCurve(aChosenSeed.mTimeStartMotion, aChosenSeed.mTimeEndMotion, mSeedChooserAge, aChosenSeed.mStartX, aChosenSeed.mEndX, CURVE_EASE_IN_OUT);
				aChosenSeed.mY = TodAnimateCurve(aChosenSeed.mTimeStartMotion, aChosenSeed.mTimeEndMotion, mSeedChooserAge, aChosenSeed.mStartY, aChosenSeed.mEndY, CURVE_EASE_IN_OUT);
			}
			// [1051] 原为在上面那一支里 if (mSeedChooserAge >= mTimeEndMotion) LandFlyingSeed(…);。原版 485284 cmp [esi+24h],0、
			//        48529E cmp [esi+24h],2 各自判断一次状态与时间、各自 call 484FD0：两个独立的 if
			if (aChosenSeed.mSeedState == SEED_FLYING_TO_BANK && mSeedChooserAge >= aChosenSeed.mTimeEndMotion)
			{
				LandFlyingSeed(aChosenSeed);
			}
			if (aChosenSeed.mSeedState == SEED_FLYING_TO_CHOOSER && mSeedChooserAge >= aChosenSeed.mTimeEndMotion)
			{
				LandFlyingSeed(aChosenSeed);
			}
		}
	}

	ShowToolTip();
	mStartButton->Update();
	mRandomButton->Update();
	mViewLawnButton->Update();
	mAlmanacButton->Update();
	mImitaterButton->Update();
	mStoreButton->Update();
	mMenuButton->Update();
	UpdateViewLawn();
	UpdateCursor();
	MarkDirty();
}



















// 上游没有这个函数。证据＝测试版 PDB：SeedChooserScreen.obj 的符号串里
//        SeedChooserScreen::ButtonPress 行号 1197～1198（{ 和 } 各一行），前一个是 Update（1128～1193）、后一个是
//        DisplayRepickWarningDialog（1201～1210）＝定义写在这个档。原版把它和别的 ret 4 空函数合并成一份，看不出位置
void SeedChooserScreen::ButtonPress(int theId)
{
}

bool SeedChooserScreen::DisplayRepickWarningDialog(const SexyChar* theMessage)  //0x485340
{
	int aResult = mApp->LawnMessageBox(Dialogs::DIALOG_CHOOSER_WARNING, _S("[DIALOG_WARNING]"), theMessage, _S("[DIALOG_BUTTON_YES]"), _S("[REPICK_BUTTON]"), Dialog::BUTTONS_YES_NO);

	if (aResult == Dialog::ID_YES)
		return true;
	return false;



}

bool SeedChooserScreen::FlyersAreComing()  //0x485370
{
	for (int aWave = 0; aWave < mBoard->mNumWaves; aWave++)
	{
		for (int anIndex = 0; anIndex < MAX_ZOMBIES_IN_WAVE; anIndex++)
		{
			ZombieType aZombieType = mBoard->mZombiesInWave[aWave][anIndex];
			if (aZombieType == ZOMBIE_INVALID)
				break;




			if (aZombieType == ZOMBIE_BALLOON)

				return true;
		}
	}


	return false;
}

bool SeedChooserScreen::FlyProtectionCurrentlyPlanted()  //0x4853D0
{
	for (Plant* aPlant = NULL; mBoard->IteratePlants(aPlant); )
	{

		if (aPlant->mSeedType == SEED_CATTAIL || aPlant->mSeedType == SEED_CACTUS)
		{
			return true;
		}
	}

	return false;
}

bool SeedChooserScreen::CheckSeedUpgrade(SeedType theSeedTypeTo, SeedType theSeedTypeFrom)  //0x485420  // 名字照测试版 PDB：aSeedFromName、aSeedToName
{
	if (mApp->IsSurvivalMode())  // 说明见档尾（SeedChooserScreen::CheckSeedUpgrade）
	{
		return true;
	}

	if (!PickedPlantType(theSeedTypeTo) || PickedPlantType(theSeedTypeFrom))
		return true;
	SexyString aWarning = TodStringTranslate(_S("[SEED_CHOOSER_UPGRADE_WARNING]"));
	SexyString aSeedToName = Plant::GetNameString(theSeedTypeTo);
	SexyString aSeedFromName = Plant::GetNameString(theSeedTypeFrom);
	aWarning = TodReplaceString(aWarning, _S("{UPGRADE_TO}"), aSeedToName);
	aWarning = TodReplaceString(aWarning, _S("{UPGRADE_FROM}"), aSeedFromName);
	// [1051] 上游是 return DisplayRepickWarningDialog(…);。原版 485598 jne 4855C8（成立的一支跳到后面、和 PickedPlantType 那一句的 return true 共用 4855DF；IsSurvivalMode 那一句自己有一份，485463），
	if (!DisplayRepickWarningDialog(aWarning.c_str()))  // 不成立的一支落下来 xor al,al
	{
		return false;
	}
	return true;


}

void SeedChooserScreen::OnStartButton()  //0x485600
{
	if (mApp->mGameMode == GAMEMODE_CHALLENGE_SEEING_STARS && !PickedPlantType(SEED_STARFRUIT))
	{
		if (!DisplayRepickWarningDialog(_S("[SEED_CHOOSER_SEEING_STARS_WARNING]")))  // [1051] 上游没有方括号（原版 66D398）
		{
			return;
		}
	}

	if (mApp->IsFirstTimeAdventureMode() && mBoard->mLevel == 11 && !PickedPlantType(SEED_PUFFSHROOM))
	{
		if (!DisplayRepickWarningDialog(_S("[SEED_CHOOSER_PUFFSHROOM_WARNING]")))  // [1051] 上游没有方括号（原版 66D3BC）
		{
			return;
		}
	}
	if (!PickedPlantType(SEED_SUNFLOWER) && !PickedPlantType(SEED_TWINSUNFLOWER) && !PickedPlantType(SEED_SUNSHROOM) &&
		!mBoard->mCutScene->IsSurvivalRepick() && mApp->mGameMode != GAMEMODE_CHALLENGE_LAST_STAND)
	{
		if (mApp->IsFirstTimeAdventureMode() && mBoard->mLevel == 11)
		{
			if (!DisplayRepickWarningDialog(_S("[SEED_CHOOSER_NIGHT_SUN_WARNING]")))
			{
				return;
			}
		}
		else if (!DisplayRepickWarningDialog(_S("[SEED_CHOOSER_SUN_WARNING]")))
		{
			return;
		}
	}
	else if (mBoard->StageHasPool() && !PickedPlantType(SEED_LILYPAD) && !PickedPlantType(SEED_SEASHROOM) && !PickedPlantType(SEED_TANGLEKELP) && !mBoard->mCutScene->IsSurvivalRepick())  // [1051] 原为独立的 if；原版是上面“没带产阳光植物”警告的 else if
	{
		if (mApp->IsFirstTimeAdventureMode() && mBoard->mLevel == 21)
		{
			if (!DisplayRepickWarningDialog(_S("[SEED_CHOOSER_LILY_WARNING]")))
			{
				return;
			}
		}
		else if (!DisplayRepickWarningDialog(_S("[SEED_CHOOSER_POOL_WARNING]")))
		{
			return;
		}
	}
	if (mBoard->StageHasRoof() && !PickedPlantType(SEED_FLOWERPOT) && mApp->SeedTypeAvailable(SEED_FLOWERPOT))
	{
		if (!DisplayRepickWarningDialog(_S("[SEED_CHOOSER_ROOF_WARNING]")))
		{
			return;
		}
	}

	if (mApp->mGameMode == GAMEMODE_CHALLENGE_ART_CHALLENGE_1 && !PickedPlantType(SEED_WALLNUT))
	{
		if (!DisplayRepickWarningDialog(_S("[SEED_CHOOSER_ART_WALLNUT_WARNING]")))
		{
			return;
		}
	}
	if (mApp->mGameMode == GAMEMODE_CHALLENGE_ART_CHALLENGE_2 && 
		(!PickedPlantType(SEED_STARFRUIT) || !PickedPlantType(SEED_UMBRELLA) || !PickedPlantType(SEED_WALLNUT)))
	{
		if (!DisplayRepickWarningDialog(_S("[SEED_CHOOSER_ART_2_WARNING]")))
		{
			return;
		}
	}

	if (FlyersAreComing() && !FlyProtectionCurrentlyPlanted() && !PickedPlantType(SEED_CATTAIL) && !PickedPlantType(SEED_CACTUS) && !PickedPlantType(SEED_BLOVER))
	{
		if (!DisplayRepickWarningDialog(_S("[SEED_CHOOSER_FLYER_WARNING]")))
		{
			return;
		}
	}

	if (!CheckSeedUpgrade(SEED_GATLINGPEA, SEED_REPEATER) || 
		!CheckSeedUpgrade(SEED_WINTERMELON, SEED_MELONPULT) || 
		!CheckSeedUpgrade(SEED_TWINSUNFLOWER, SEED_SUNFLOWER) || 
		!CheckSeedUpgrade(SEED_SPIKEROCK, SEED_SPIKEWEED) || 
		!CheckSeedUpgrade(SEED_COBCANNON, SEED_KERNELPULT) || 
		!CheckSeedUpgrade(SEED_GOLD_MAGNET, SEED_MAGNETSHROOM) || 
		!CheckSeedUpgrade(SEED_GLOOMSHROOM, SEED_FUMESHROOM) || 
		!CheckSeedUpgrade(SEED_CATTAIL, SEED_LILYPAD))
		return;

	CloseSeedChooser();
}

















//0x4859B0
void SeedChooserScreen::PickRandomSeeds()
{
	for (int anIndex = mSeedsInBank; anIndex < mBoard->mSeedBank->mNumPackets; anIndex++)
	{
		SeedType aSeedType;
		do aSeedType = (SeedType)Rand(mApp->GetSeedsAvailable());
		while (!mApp->SeedTypeAvailable(aSeedType) || aSeedType == SEED_IMITATER || mChosenSeeds[aSeedType].mSeedState != SEED_IN_CHOOSER);
		ChosenSeed& aChosenSeed = mChosenSeeds[aSeedType];
		aChosenSeed.mTimeStartMotion = 0;
		aChosenSeed.mTimeEndMotion = 0;
		aChosenSeed.mStartX = aChosenSeed.mX;
		aChosenSeed.mStartY = aChosenSeed.mY;
		GetSeedPositionInBank(anIndex, aChosenSeed.mEndX, aChosenSeed.mEndY);
		aChosenSeed.mSeedState = SEED_IN_BANK;
		aChosenSeed.mSeedIndexInBank = anIndex;
		mSeedsInBank++;
	}
	for (SeedType aSeedFlying = SEED_PEASHOOTER; aSeedFlying < NUM_SEEDS_IN_CHOOSER; aSeedFlying = (SeedType)(aSeedFlying + 1))
		LandFlyingSeed(mChosenSeeds[aSeedFlying]);
	CloseSeedChooser();
}





























//0x485BB0
void SeedChooserScreen::ButtonDepress(int theId)
{
	if (mSeedsInFlight > 0 || mChooseState == CHOOSE_VIEW_LAWN)
	{
		return;
	}

	if (!mMouseVisible)
	{
		return;
	}


	if (theId == SeedChooserScreen::SeedChooserScreen_ViewLawn)
	{
		mChooseState = CHOOSE_VIEW_LAWN;
		mMenuButton->mDisabled = true;
		mViewLawnTime = 0;
	}
	else if (theId == SeedChooserScreen::SeedChooserScreen_Almanac)
	{
		AlmanacDialog* aDialog = mApp->DoAlmanacDialog();
		aDialog->WaitForResult(true);
		mApp->mMusic->MakeSureMusicIsPlaying(MUSIC_TUNE_CHOOSE_YOUR_SEEDS);
	}
	else if (theId == SeedChooserScreen::SeedChooserScreen_Store)
	{
		StoreScreen* aStore = mApp->ShowStoreScreen();
		aStore->mBackButton->SetLabel("[STORE_BACK_TO_GAME]");

		aStore->WaitForResult();

		if (aStore->mGoToTreeNow)
		{
			mApp->KillBoard();
			mApp->PreNewGame(GAMEMODE_TREE_OF_WISDOM, false);
			return;  // [1051] 原版 485CDC 在这里返回（棋盘已经销毁，不再检查种子数）
		}
		else
		{
			mApp->mMusic->MakeSureMusicIsPlaying(MUSIC_TUNE_CHOOSE_YOUR_SEEDS);
		}
	}
	else if (theId == SeedChooserScreen::SeedChooserScreen_Menu)
	{
		mMenuButton->mIsOver = false;
		mMenuButton->mIsDown = false;
		UpdateCursor();
		mApp->DoNewOptions(false);
	}
	// [1051] 原为接在上面的 else if 链里。原版每一支做完都跳到 485D21／485D25（重读 theId 后 call GetSeedsAvailable），
	if (mApp->GetSeedsAvailable() >= mBoard->mSeedBank->mNumPackets)  // 不是 66h～69h 的也落到这里（485CFA jne 485D25）：是链之后另起的一个 if
	{





		if (theId == SeedChooserScreen::SeedChooserScreen_Start)
		{
			OnStartButton();
		}
		else if (theId == SeedChooserScreen::SeedChooserScreen_Random)

			PickRandomSeeds();
	}
}

SeedType SeedChooserScreen::SeedHitTest(int x, int y)  //0x485D80
{
	// [1051] 原为 if (mMouseVisible) { for … } return SEED_NONE;，循环里是 if (Rect(aChosenSeed.mX, aChosenSeed.mY, SEED_PACKET_WIDTH, SEED_PACKET_HEIGHT).Contains(x, y))。
	//        原版是提早 return（485D80 cmp byte ptr [esi+55h],0 / push ebp / … / jne 485D92 / 485D8B or eax,-1 / pop ebp / ret 8），
	//        而且没有 Rect，四个比较的次序是 x >= X、y >= Y、x < X + 50、y < Y + 70
	//        （485DE4 cmp edx,ecx / jl；485DEB cmp ebp,eax / jl；485DEF add ecx,32h / cmp edx,ecx / jge；485DF6 add eax,46h / cmp ebp,eax / jl），开头也没有 and esp,-8。
	if (!mMouseVisible)
		return SEED_NONE;

	for (SeedType aSeedType = SEED_PEASHOOTER; aSeedType < NUM_SEEDS_IN_CHOOSER; aSeedType = (SeedType)(aSeedType + 1))
	{
		// [1051] 原为先取 ChosenSeed& aChosenSeed = mChosenSeeds[aSeedType];，再 if (!SeedTypeAvailable || mSeedState == HIDDEN) continue;。
		//        原版先问 SeedTypeAvailable，问完才算这一格的地址（485DC6 mov ecx,ebx / shl ecx,4 / sub ecx,ebx / 485DCD cmp [esi+4*ecx+0C8h],4 / lea eax,[esi+4*ecx+0A4h] / je）
		if (mApp->SeedTypeAvailable(aSeedType))
		{
			ChosenSeed& aChosenSeed = mChosenSeeds[aSeedType];
			if (aChosenSeed.mSeedState != SEED_PACKET_HIDDEN &&
				x >= aChosenSeed.mX && y >= aChosenSeed.mY && x < aChosenSeed.mX + SEED_PACKET_WIDTH && y < aChosenSeed.mY + SEED_PACKET_HEIGHT)
				return aSeedType;
		}
	}
	return SEED_NONE;
}











//0x485E20
SeedType SeedChooserScreen::FindSeedInBank(int theIndexInBank)
{
	for (SeedType aSeedType = SEED_PEASHOOTER; aSeedType < NUM_SEEDS_IN_CHOOSER; aSeedType = (SeedType)(aSeedType + 1))
	{
		if (mApp->SeedTypeAvailable(aSeedType))
		{
			ChosenSeed& aChosenSeed = mChosenSeeds[aSeedType];
			if (aChosenSeed.mSeedState == SEED_IN_BANK && aChosenSeed.mSeedIndexInBank == theIndexInBank) return aSeedType;
		}
	}
	return SEED_NONE;
}










void SeedChooserScreen::ClickedSeedInBank(ChosenSeed& theChosenSeed)  //0x485E90
{
	for (int anIndex = theChosenSeed.mSeedIndexInBank + 1; anIndex < mBoard->mSeedBank->mNumPackets; anIndex++)
	{
		SeedType aSeedType = FindSeedInBank(anIndex);
		if (aSeedType != SEED_NONE)
		{
			ChosenSeed& aChosenSeed = mChosenSeeds[aSeedType];





			aChosenSeed.mTimeStartMotion = mSeedChooserAge;
			aChosenSeed.mTimeEndMotion = mSeedChooserAge + 15;
			aChosenSeed.mStartX = aChosenSeed.mX;
			aChosenSeed.mStartY = aChosenSeed.mY;
			GetSeedPositionInBank(anIndex - 1, aChosenSeed.mEndX, aChosenSeed.mEndY);
			aChosenSeed.mSeedState = SEED_FLYING_TO_BANK;
			aChosenSeed.mSeedIndexInBank = anIndex - 1;
			mSeedsInFlight++;
		}
	}
	theChosenSeed.mTimeStartMotion = mSeedChooserAge;
	theChosenSeed.mTimeEndMotion = mSeedChooserAge + 25;
	theChosenSeed.mStartX = theChosenSeed.mX;
	theChosenSeed.mStartY = theChosenSeed.mY;
	GetSeedPositionInChooser(theChosenSeed.mSeedType, theChosenSeed.mEndX, theChosenSeed.mEndY);
	theChosenSeed.mSeedState = SEED_FLYING_TO_CHOOSER;
	theChosenSeed.mSeedIndexInBank = 0;
	mSeedsInBank--;
	mSeedsInFlight++;
	RemoveToolTip();

	EnableStartButton(false);
	mApp->PlaySample(Sexy::SOUND_TAP);
}

void SeedChooserScreen::ClickedSeedInChooser(ChosenSeed& theChosenSeed)  //0x486030
{
	if (mSeedsInBank == mBoard->mSeedBank->mNumPackets)
		return;



	theChosenSeed.mTimeStartMotion = mSeedChooserAge;
	theChosenSeed.mTimeEndMotion = mSeedChooserAge + 25;
	theChosenSeed.mStartX = theChosenSeed.mX;
	theChosenSeed.mStartY = theChosenSeed.mY;
	GetSeedPositionInBank(mSeedsInBank, theChosenSeed.mEndX, theChosenSeed.mEndY);
	theChosenSeed.mSeedState = SEED_FLYING_TO_BANK;
	theChosenSeed.mSeedIndexInBank = mSeedsInBank;
	mSeedsInFlight++;
	mSeedsInBank++;
	RemoveToolTip();
	mApp->PlaySample(Sexy::SOUND_TAP);

	if (mSeedsInBank == mBoard->mSeedBank->mNumPackets)
	{
		EnableStartButton(true);
	}
}

void SeedChooserScreen::ShowToolTip()  //0x486150  // 名字照测试版 PDB：aSeedY→aToolY、aSeedX→aToolX
{
	// [1051] 原为四个条件写在同一个 if 里。原版 4861AB cmp [ebp+0D38h],1 / jne 之后 4861B3～4861D7 自己一份内联的 RemoveToolTip 与 ret，
	//        前三个条件跳到 4865D2 的另一份：CHOOSE_VIEW_LAWN 是另一支
	if (!mApp->mWidgetManager->mMouseIn || !mApp->mActive || mApp->GetDialogCount() > 0)
	{
		RemoveToolTip();
	}
	else if (mChooseState == CHOOSE_VIEW_LAWN)
	{
		RemoveToolTip();
	}
	else if (mSeedsInFlight <= 0)
	{
		if (mImitaterButton->IsMouseOver() && mMouseVisible)
		{
			mToolTip->SetLabel(Plant::GetToolTip(SEED_IMITATER));
			mToolTip->SetTitle(Plant::GetNameString(SEED_IMITATER));
			mToolTip->SetWarningText(_S(""));
			mToolTip->mX = (SEED_PACKET_WIDTH - mToolTip->mWidth) / 2 + mImitaterButton->mX;
			mToolTip->mY = mImitaterButton->mY - mToolTip->mHeight;
			mToolTip->mVisible = true;
		}
		else
		{
			SeedType aSeedType = SeedHitTest(mLastMouseX, mLastMouseY);
			if (aSeedType == SEED_NONE)
			{
				RemoveToolTip();
			}
			else if (aSeedType != mToolTipSeed)
			{
				RemoveToolTip();
				ChosenSeed& aChosenSeed = mChosenSeeds[aSeedType];
				uint aRecFlags = SeedNotRecommendedToPick(aSeedType);
				if (SeedNotAllowedToPick(aSeedType))
				{
					mToolTip->SetWarningText(_S("[NOT_ALLOWED_ON_THIS_LEVEL]"));
				}
				else if (SeedNotAllowedDuringTrial(aSeedType))
				{
					mToolTip->SetWarningText(_S("[FULL_VERSION_ONLY]"));
				}
				else if (aChosenSeed.mSeedState == SEED_IN_BANK && aChosenSeed.mCrazyDavePicked)
				{
					mToolTip->SetWarningText(_S("[CRAZY_DAVE_WANTS]"));
				}
				else if (aRecFlags != 0U)
				{
					if (TestBit(aRecFlags, NOT_RECOMMENDED_NOCTURNAL))
					{
						mToolTip->SetWarningText(_S("[NOCTURNAL_WARNING]"));
					}
					else
					{
						mToolTip->SetWarningText(_S("[NOT_RECOMMENDED_FOR_LEVEL]"));  // [1051] 原为 [NOT_RECOMMEND_FOR_LEVEL]
					}
				}
				else
				{
					mToolTip->SetWarningText(_S(""));
				}

				if (aSeedType == SEED_IMITATER)
				{
					mToolTip->SetTitle(Plant::GetNameString(aSeedType, aChosenSeed.mImitaterType));
					mToolTip->SetLabel(Plant::GetToolTip(aChosenSeed.mImitaterType));
				}
				else
				{
					mToolTip->SetTitle(Plant::GetNameString(aSeedType, SEED_NONE));
					mToolTip->SetLabel(Plant::GetToolTip(aSeedType));
				}

				int aToolX, aToolY;
				if (aChosenSeed.mSeedState == SEED_IN_BANK)
				{
					GetSeedPositionInBank(aChosenSeed.mSeedIndexInBank, aToolX, aToolY);
				}
				else
				{
					GetSeedPositionInChooser(aSeedType, aToolX, aToolY);
				}

				// [1051] 原为整个运算式直接写在 ClampInt 的引数里。原版 486568 起先把 (50 - mWidth) / 2 + aToolX 算完，之后才算 800 - mWidth
				int aToolTipX = (SEED_PACKET_WIDTH - mToolTip->mWidth) / 2 + aToolX;
				mToolTip->mX = ClampInt(aToolTipX, 0, BOARD_WIDTH - mToolTip->mWidth);
				mToolTip->mY = aToolY + 70;
				mToolTip->mVisible = true;
				mToolTipSeed = aSeedType;
			}
		}
	}
}

void SeedChooserScreen::RemoveToolTip()
{
	mToolTip->mVisible = false;
	mToolTipSeed = SEED_NONE;
}













































//0x486600
void SeedChooserScreen::CancelLawnView()
{
	if (mChooseState == CHOOSE_VIEW_LAWN)
	{
		if (mViewLawnTime > 100 && mViewLawnTime <= 250)
		{
			mViewLawnTime = 251;
		}
	}
}

void SeedChooserScreen::MouseUp(int x, int y, int theClickCount)  //0x486630
{
	if (theClickCount == 1)
	{
		if (mMenuButton->IsMouseOver()) ButtonDepress(SeedChooserScreen::SeedChooserScreen_Menu);
		else if (mStartButton->IsMouseOver()) ButtonDepress(SeedChooserScreen::SeedChooserScreen_Start);
		else if (mAlmanacButton->IsMouseOver()) ButtonDepress(SeedChooserScreen::SeedChooserScreen_Almanac);
		else if (mStoreButton->IsMouseOver()) ButtonDepress(SeedChooserScreen::SeedChooserScreen_Store);
	}
}

















//0x4866E0
void SeedChooserScreen::UpdateImitaterButton()
{
	if (!mApp->HasSeedType(SEED_IMITATER))  // 原为 SeedTypeAvailable（对这个常数引数两者相同）。测试版 47FC40 第 1807 行 push 30h / call LawnApp::HasSeedType
	{
		mImitaterButton->mBtnNoDraw = true;
		mImitaterButton->mDisabled = true;
		return;  // 原为 else { … } 包住下面几句：测试版 47FC40 在 SetDisabled（1824）之后就是函数的 }（1825），没有 else 区块的 } 那一行
	}

	mImitaterButton->mBtnNoDraw = false;
	// [1051] 原为 mImitaterButton->mDisabled = mChosenSeeds[SEED_IMITATER].mSeedState != SEED_PACKET_HIDDEN;（setne）。原版先在 al 里放 0、条件成立再放 1，最后写一次：
	//        486750 xor al,al / 486752 cmp dword ptr [ebp+0C08h],4 / je 48675D / 48675B mov al,1 / 48675D mov ecx,[ebp+0A0h] / 486765 mov [ecx+1Ah],al。结果相同。
	bool aDisabled = false;

	if (mChosenSeeds[SEED_IMITATER].mSeedState != SEED_PACKET_HIDDEN)

		aDisabled = true;
	// 原为直接写 mDisabled。测试版 UpdateAfterPurchase（47FF70）内联的这一支在 480100 呼叫 SetDisabled（引数是 aDisabled）；
	// 第一支仍直接写 mDisabled（4800CC）。1051 486765 是 SetDisabled 内联之后的存入
	mImitaterButton->SetDisabled(aDisabled);
}

void SeedChooserScreen::MouseDown(int x, int y, int theClickCount)  //0x486770
{
	Widget::MouseDown(x, y, theClickCount);

	if (mSeedsInFlight > 0)
	{
		for (int i = 0; i < NUM_SEEDS_IN_CHOOSER; i++)
		{
			LandFlyingSeed(mChosenSeeds[i]);
		}
	}

	// [1051] 原为一整串 else if。原版 4868B3～486977：选单／开始／图鉴／商店四颗按钮的点击音效是四个独立的 if，
	// 播完还会继续往下做模仿者／僵尸／卡片的判断；前三种情况（看草坪中、随机、查看草坪）处理完就结束
	if (mChooseState == CHOOSE_VIEW_LAWN)
	{
		CancelLawnView();
		return;
	}
	if (mRandomButton->IsMouseOver())
	{
		mApp->PlaySample(Sexy::SOUND_TAP);
		ButtonDepress(SeedChooserScreen::SeedChooserScreen_Random);
		return;
	}
	if (mViewLawnButton->IsMouseOver())
	{
		mApp->PlaySample(Sexy::SOUND_TAP);
		ButtonDepress(SeedChooserScreen::SeedChooserScreen_ViewLawn);
		return;
	}
	if (mMenuButton->IsMouseOver())
	{
		mApp->PlaySample(Sexy::SOUND_GRAVEBUTTON);
	}
	if (mStartButton->IsMouseOver())
	{
		mApp->PlaySample(Sexy::SOUND_TAP);
	}
	if (mAlmanacButton->IsMouseOver())
	{
		mApp->PlaySample(Sexy::SOUND_TAP);
	}
	if (mStoreButton->IsMouseOver())
	{
		mApp->PlaySample(Sexy::SOUND_TAP);
	}
	if (mImitaterButton->IsMouseOver())
	{
		if (mSeedsInBank != mBoard->mSeedBank->mNumPackets)
		{
			mApp->PlaySample(Sexy::SOUND_TAP);
			ImitaterDialog* aDialog = new ImitaterDialog();
			mApp->AddDialog(aDialog->mId, aDialog);
			aDialog->Resize((BOARD_WIDTH - aDialog->mWidth) / 2, (BOARD_HEIGHT - aDialog->mHeight) / 2, aDialog->mWidth, aDialog->mHeight);  // [1051] 原为 mWidth、mHeight；原版是常数 800、600
			mApp->mWidgetManager->SetFocus(aDialog);
		}
	}
	else
	{
		// [1051] 原为 mAlmanacButton、mStoreButton（this 的成员）。原版 486A9B mov edi,[esi+0D10h] / 486AA1 mov edx,[edi+774h]（mApp->mSeedChooserScreen）/
		//        486AA7 mov eax,[edx+98h]、486AC6 mov eax,[edx+94h]：经由 mApp->mSeedChooserScreen 取两个按钮（指向同一个画面）
		if (!mBoard->mSeedBank->ContainsPoint(x, y) && !mApp->mSeedChooserScreen->mAlmanacButton->IsMouseOver() && !mApp->mSeedChooserScreen->mStoreButton->IsMouseOver() && mApp->CanShowAlmanac())
		{
			Zombie* aZombie = mBoard->ZombieHitTest(x - mBoard->mX, y - mBoard->mY);
			if (aZombie && aZombie->mFromWave == Zombie::ZOMBIE_WAVE_CUTSCENE && aZombie->mZombieType != ZOMBIE_REDEYE_GARGANTUAR)
			{
				mApp->PlaySample(Sexy::SOUND_TAP);  // [1051] 原版先播放点击声
				mApp->DoAlmanacDialog(SEED_NONE, aZombie->mZombieType)->WaitForResult(true);
				mApp->mMusic->MakeSureMusicIsPlaying(MUSIC_TUNE_CHOOSE_YOUR_SEEDS);
				return;
			}
		}
		
		SeedType aSeedType = SeedHitTest(x, y);
		if (aSeedType != SEED_NONE && !SeedNotAllowedToPick(aSeedType))
		{
			if (SeedNotAllowedDuringTrial(aSeedType))
			{
				mApp->PlaySample(Sexy::SOUND_TAP);
				if (mApp->LawnMessageBox(
					DIALOG_MESSAGE, 
					_S("[GET_FULL_VERSION_TITLE]"), 
					_S("[GET_FULL_VERSION_BODY]"), 
					_S("[GET_FULL_VERSION_YES_BUTTON]"),
					_S("[GET_FULL_VERSION_NO_BUTTON]"), 
					Dialog::BUTTONS_YES_NO
				) == Dialog::ID_YES)
				{
					// 原为 if (mApp->mDRM) mApp->mDRM->BuyGame();。原版 486C08 mov eax,[esi+0D10h] / mov eax,[eax+878h]：内联的 LawnApp::BuyGame 的 this
					mApp->BuyGame();
					mApp->DoBackToMain();
				}
			}
			else
			{
				ChosenSeed& aChosenSeed = mChosenSeeds[aSeedType];
				// [1051] 原为 if (IN_BANK) { if (mCrazyDavePicked) … else ClickedSeedInBank } 。原版 486C96 不是 Crazy Dave 选的时候再 cmp ecx,1 一次
				if (aChosenSeed.mSeedState == SEED_IN_BANK && aChosenSeed.mCrazyDavePicked)
				{
					mApp->PlaySample(Sexy::SOUND_BUZZER);
					mToolTip->FlashWarning();
				}
				else if (aChosenSeed.mSeedState == SEED_IN_BANK)
				{
					ClickedSeedInBank(aChosenSeed);
				}
				else if (aChosenSeed.mSeedState == SEED_IN_CHOOSER)
					ClickedSeedInChooser(aChosenSeed);
			}
		}
	}
}









































































//0x486CE0
bool SeedChooserScreen::PickedPlantType(SeedType theSeedType)
{
	for (SeedType aSeedType = SEED_PEASHOOTER; aSeedType < NUM_SEEDS_IN_CHOOSER; aSeedType = (SeedType)(aSeedType + 1))
	{
		ChosenSeed& aChosenSeed = mChosenSeeds[aSeedType];
		if (aChosenSeed.mSeedState == SEED_IN_BANK)
		{



			if (aChosenSeed.mSeedType == theSeedType)
			{
				return true;
			}


			if (aChosenSeed.mSeedType == SEED_IMITATER && aChosenSeed.mImitaterType == theSeedType)
			{
				return true;
			}
		}
	}
	return false;
}

void SeedChooserScreen::CloseSeedChooser()  //0x486D20
{
	TOD_ASSERT(mBoard->mSeedBank->mNumPackets == mBoard->GetNumSeedsInBank());  // 原为 DBG_ASSERT（1051 两者都不产生代码）。测试版 47FD14 呼叫 TodAssertFailed（第 2041 行）

	for (int anIndex = 0; anIndex < mBoard->mSeedBank->mNumPackets; anIndex++)
	{
		SeedType aSeedType = FindSeedInBank(anIndex);
		ChosenSeed& aChosenSeed = mChosenSeeds[aSeedType];  // 说明见档尾（SeedChooserScreen::CloseSeedChooser）
		SeedPacket& aSeedPacket = mBoard->mSeedBank->mSeedPackets[anIndex];
		aSeedPacket.SetPacketType(aSeedType, mChosenSeeds[aSeedType].mImitaterType);

		if (aChosenSeed.mRefreshing)
		{
			aSeedPacket.mRefreshCounter = aChosenSeed.mRefreshCounter;

			aSeedPacket.mRefreshTime = Plant::GetRefreshTime(aSeedPacket.mPacketType, aSeedPacket.mImitaterType);
			aSeedPacket.mRefreshing = true;
			aSeedPacket.mActive = false;
		}
	}

	mBoard->mCutScene->EndSeedChooser();
}

void SeedChooserScreen::KeyDown(KeyCode theKey)  //0x486E80
{
	mBoard->DoTypingCheck(theKey);
}





























//0x486EA0
void SeedChooserScreen::KeyChar(SexyChar theChar)
{
	if (mChooseState == CHOOSE_VIEW_LAWN)
	{
		if (theChar == ' ' || theChar == '\r' || theChar == '\u001B')
		{
			CancelLawnView();
			return;
		}
	}

	if (mApp->mTodCheatKeys && theChar == '\u001B')

		PickRandomSeeds();
	else mBoard->KeyChar(theChar);



}

void SeedChooserScreen::UpdateAfterPurchase()  //0x486F10
{
	for (SeedType aSeedType = SEED_PEASHOOTER; aSeedType < NUM_SEEDS_IN_CHOOSER; aSeedType = (SeedType)(aSeedType + 1))
	{
		ChosenSeed& aChosenSeed = mChosenSeeds[aSeedType];
		// [1051] 原为两支只取位置、四个赋值写在后面共用。原版“卡槽里”那一支自己写 mStartX～mEndY（486F75～486F7E），
		if (aChosenSeed.mSeedState == SEED_IN_BANK)  // 另一支也各写一份（486F9F～486FA8）
		{

			GetSeedPositionInBank(aChosenSeed.mSeedIndexInBank, aChosenSeed.mX, aChosenSeed.mY);
			aChosenSeed.mStartX = aChosenSeed.mX;
			aChosenSeed.mStartY = aChosenSeed.mY;
			aChosenSeed.mEndX = aChosenSeed.mX;
			aChosenSeed.mEndY = aChosenSeed.mY;
		}
		else if (aChosenSeed.mSeedState == SEED_IN_CHOOSER)
		{

			GetSeedPositionInChooser(aSeedType, aChosenSeed.mX, aChosenSeed.mY);
			aChosenSeed.mStartX = aChosenSeed.mX;
			aChosenSeed.mStartY = aChosenSeed.mY;
			aChosenSeed.mEndX = aChosenSeed.mX;
			aChosenSeed.mEndY = aChosenSeed.mY;
		}
	}

	EnableStartButton(mSeedsInBank == mBoard->mSeedBank->mNumPackets);








	UpdateImitaterButton();
}

__forceinline void SeedChooserScreen::EnableStartButton(bool theEnabled)  // 原版没有独立的函数体，呼叫处都是内联的。照这里的写法没有 __forceinline 时 UpdateAfterPurchase 留下呼叫；照测试版写（只呼叫一次 SetDisabled，if／else 放在呼叫端）时不加也全部内联，整个建置的机器码相同（对照建置）。位置是推测：测试版 615～629 行（CrazyDavePickSeeds 与 Has7Rows 之间）没有程序码，放得下那种写法（12 行）
{
	// 原为先 SetDisabled(!theEnabled)、再 if／else 设颜色。测试版 UpdateAfterPurchase（47FF70）的行号表里 if／else 在呼叫端：第 2143 行比较，第 2145、2149 行各有一次内联的本函数（48003D、480072 呼叫 SetDisabled）。
	// 本档的呼叫端把比较式当引数传，所以要在这里两支各呼叫一次，机器码才和测试版相同（只呼叫一次时差 8 条指令）。结果相同
	if (theEnabled)
	{
		mStartButton->SetDisabled(false);
		mStartButton->mColors[GameButton::COLOR_LABEL] = Color::White;
	}
	else
	{
		mStartButton->SetDisabled(true);
		mStartButton->mColors[GameButton::COLOR_LABEL] = Color(64, 64, 64);
	}
}

// ======== 档尾的说明 ========
// 正文的行大多照测试版的行号表排，有些地方没有空行可放说明：那些说明写在这里，按函数分段，
// 正文原处的行尾有记号。
//
// ---- SeedChooserScreen::CheckSeedUpgrade ----
// [1051] 原为一个 if 三个条件、名字直接写在引数里、return DisplayRepickWarningDialog(…)。原版 48545F jg 之后自己 mov al,1 / ret（生存模式一支），
// 两个 PickedPlantType 跳到 4855DF；4854BB、4854D0 两个 GetNameString 先存进具名局部变量（TodReplaceString 传它们的地址）；
// 48558D 之后 jne 4855C8，两支各有一份三个字符串的解构（xor al,al / mov al,1）
//
// ---- SeedChooserScreen::CloseSeedChooser ----
// [1051] 上游三处都经过参考 aChosenSeed，编出来是 lea ebp,[ebx+4*ecx+0A4h]、之后 [ebp+34h] 等；原版 486D5D 是 lea ebp,[ebx+4*ecx]、
//        之后 [ebp+0D8h]（486D6E）、[ebp+0D0h]、[ebp+0D4h]。
// 参考在种子包之前取：测试版 47FD4E～47FD6C 元素的位址先算好（lea ebp,[edi+4*edx]，排在种子包的位址之前），
//        呼叫之后的读取都经由它；原版 486D50～486D6A 的两段计算也是这个先后。
//        只有 SetPacketType 的引数直接写 mChosenSeeds[aSeedType].mImitaterType（也经过参考时就编成上面的 +0A4h）。
//        逻辑不变
//
// ---- SeedChooserScreen::UpdateViewLawn ----
// [1051] 原为开头先算 aBoardX、aSeedChooserY。原版 484E1F jg 之后才 484E36 mov ecx,49Ch / sub ecx,[edx+0C0h]、484E6A mov eax,204h / sub eax,[…+28h]：
//        各支的引数里各写一次。这里在各支里先算 aBoardX／aSeedChooserY 与曲线结果、再呼叫 Move（照测试版 482250 第 950／951、956／957 行）
