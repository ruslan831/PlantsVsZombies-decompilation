#include "Precompile.h"   
#include "Board.h"
#include "Cutscene.h"
#include "Challenge.h"
#include "SeedPacket.h"
#include "../LawnApp.h"
#include "CursorObject.h"
#include "../Resources.h"
#include "MessageWidget.h"
#include "../SexyAppFramework/Font.h"
#include "../Sexy.TodLib/FilterEffect.h"
#include "../SexyAppFramework/memmgr.h"  // 测试版这个单元的来源档清单有 memmgr.h；位置是推测的（放在引入区最后）

SeedPacket::SeedPacket()
{
	mPacketType = SeedType::SEED_NONE;
	mImitaterType = SeedType::SEED_NONE;
	mIndex = -1;
	mSlotMachiningNextSeed = SeedType::SEED_NONE;
	mWidth = 50;
	mHeight = 70;
	mRefreshCounter = 0;
	mRefreshTime = 0;
	mRefreshing = false;
	mActive = true;
	mOffsetX = 0;
	mSlotMachiningPosition = 0.0f;  // [1051] 原为第一句。原版把这个建构函数内联在 SeedBank::SeedBank：489355 fst [ecx+1FCh] 在 mHeight＝46h（48934B）之后，489542 fst [ecx+2ECh] 紧接在 mOffsetX（48953C）之后，所以排在这里（推测）；单档编译时各种次序的机器码相同，测试版定不出次序
	mSlotMachineCountDown = 0;
	mSlotMachiningNextSeed = SeedType::SEED_NONE;
	mTimesUsed = 0;
}

const int CONVEYOR_PACKET_OFFSET_X = 51;
const int CONVEYOR_PACKET_MIN_OFFSET = 40;








//0x487070
void SeedPacket::PickNextSlotMachineSeed()
{
	int aPeasCount = mBoard->CountPlantByType(SeedType::SEED_PEASHOOTER);





	SeedType SLOT_SEED_TYPES[] = { SeedType::SEED_SUNFLOWER, SeedType::SEED_PEASHOOTER, SeedType::SEED_SNOWPEA, SeedType::SEED_WALLNUT, SeedType::SEED_SLOT_MACHINE_SUN, SeedType::SEED_SLOT_MACHINE_DIAMOND };
	int aSeedsCount = 0;
	TodWeightedArray aSeedWeightArray[(int)SeedType::NUM_SEED_TYPES];
	for (int i = 0; i < (int)LENGTH(SLOT_SEED_TYPES); i++)  // [1051] 加 (int)：原版是有号比较（487123 jl）
	{
		SeedType aSeedType = SLOT_SEED_TYPES[i];


		int aWeight = 100;
		if (aSeedType == SeedType::SEED_PEASHOOTER)
		{
			aWeight = TodAnimateCurve(0, 5, aPeasCount, 200, 100, TodCurves::CURVE_LINEAR);
		}

		else if (aSeedType == SeedType::SEED_SLOT_MACHINE_DIAMOND)
		{
			aWeight = 30;
		}

		if (mIndex == 2 && aSeedType != SeedType::SEED_SLOT_MACHINE_DIAMOND)
		{


			if (aSeedType == mBoard->mSeedBank->mSeedPackets[0].mSlotMachiningNextSeed || aSeedType == mBoard->mSeedBank->mSeedPackets[1].mSlotMachiningNextSeed)
			{
				aWeight += aWeight / 2;
			}
		}

		aSeedWeightArray[aSeedsCount].mItem = (int)aSeedType;
		aSeedWeightArray[aSeedsCount].mWeight = aWeight;
		aSeedsCount++;
	}

	mSlotMachiningNextSeed = (SeedType)TodPickFromWeightedArray(aSeedWeightArray, aSeedsCount);
}

void SeedPacket::FlashIfReady()  //0x487190
{
	if (!CanPickUp() || mApp->mEasyPlantingCheat)
		return;

	if (!mBoard->HasConveyorBeltSeedBank())
	{
		int aRenderPosition = RenderLayer::RENDER_LAYER_UI_BOTTOM + 2;
		mApp->AddTodParticle(mX + mBoard->mSeedBank->mX, mY + mBoard->mSeedBank->mY, aRenderPosition, ParticleEffect::PARTICLE_SEED_PACKET_FLASH);
	}
	
	if (mBoard->mTutorialState == TutorialState::TUTORIAL_LEVEL_1_REFRESH_PEASHOOTER)
	{
		mBoard->SetTutorialState(TutorialState::TUTORIAL_LEVEL_1_PICK_UP_PEASHOOTER);
	}
	else if (mBoard->mTutorialState == TutorialState::TUTORIAL_LEVEL_2_REFRESH_SUNFLOWER && mPacketType == SeedType::SEED_SUNFLOWER)
	{
		mBoard->SetTutorialState(TutorialState::TUTORIAL_LEVEL_2_PICK_UP_SUNFLOWER);
	}
	else if (mBoard->mTutorialState == TutorialState::TUTORIAL_MORESUN_REFRESH_SUNFLOWER && mPacketType == SeedType::SEED_SUNFLOWER)
	{
		mBoard->SetTutorialState(TutorialState::TUTORIAL_MORESUN_PICK_UP_SUNFLOWER);
	}
}







void SeedPacket::Update()  //0x487250  // 名字照测试版 PDB：aFlipsPerSecont→FlipsPerSecond
{
	if (mApp->mGameScene != GameScenes::SCENE_PLAYING)
	{
		return;
	}

	if (mPacketType == SeedType::SEED_NONE)
	{
		return;
	}

	if (mBoard->mMainCounter == 0)
	{
		FlashIfReady();
	}

	if (!mActive && mRefreshing)
	{
		mRefreshCounter++;
		if (mRefreshCounter > mRefreshTime)
		{
			mRefreshCounter = 0;
			mRefreshing = false;
			Activate();
			FlashIfReady();
		}
	}

	if (mSlotMachineCountDown > 0)
	{
		mSlotMachineCountDown--;
		float FlipsPerSecond = TodAnimateCurveFloat(SLOT_MACHINE_TIME, 0, mSlotMachineCountDown, 6.0f, 2.0f, TodCurves::CURVE_LINEAR);
		mSlotMachiningPosition += FlipsPerSecond * 0.01f;

		if (mSlotMachiningPosition >= 1.0f)
		{
			mPacketType = mSlotMachiningNextSeed;

			if (mSlotMachineCountDown == 0)
			{
				mSlotMachiningPosition = 0.0f;
				Activate();
			}
			else
			{
				mSlotMachiningPosition -= 1.0f;
				PickNextSlotMachineSeed();
			}
		}


		else if (mSlotMachineCountDown == 0)
		{

			mSlotMachineCountDown = 1;
		}
	}
}
void SeedPacketDrawSeed(Graphics* g, float x, float y, SeedType theSeedType, SeedType theImitaterType, float theOffsetX, float theOffsetY, float theScale)  //0x487380
{
	Image* aImage = IMAGE_PACKET_PLANTS;
	SeedType aSeedType = theSeedType;
	if (theSeedType == SeedType::SEED_IMITATER && theImitaterType != SeedType::SEED_NONE)
	{
		aSeedType = theImitaterType;
		FilterEffect aFilterEffect = FilterEffect::FILTER_EFFECT_WASHED_OUT;
		if (theImitaterType == SeedType::SEED_HYPNOSHROOM || theImitaterType == SeedType::SEED_SQUASH || theImitaterType == SeedType::SEED_POTATOMINE ||
			theImitaterType == SeedType::SEED_GARLIC || theImitaterType == SeedType::SEED_LILYPAD)
			aFilterEffect = FilterEffect::FILTER_EFFECT_LESS_WASHED_OUT;
		aImage = FilterEffectGetImage(aImage, aFilterEffect);
	}

	if (aSeedType == SeedType::SEED_POTATOMINE && g->mScaleX <= 1.0f)
	{
		TodDrawImageCelScaledF(g, aImage, x, y, 0, 0, g->mScaleX, g->mScaleY);
	}
	else if (aSeedType == SeedType::SEED_CHOMPER && g->mScaleX <= 1.0f)
	{
		TodDrawImageCelScaledF(g, aImage, x, y, 1, 0, g->mScaleX, g->mScaleY);
	}
	else if (aSeedType == SeedType::SEED_HYPNOSHROOM && g->mScaleX <= 1.0f)
	{
		TodDrawImageCelScaledF(g, aImage, x, y, 2, 0, g->mScaleX, g->mScaleY);
	}
	else if (aSeedType == SeedType::SEED_TALLNUT && g->mScaleX <= 1.0f)
	{
		TodDrawImageCelScaledF(g, aImage, x, y, 3, 0, g->mScaleX, g->mScaleY);
	}
	else if (aSeedType == SeedType::SEED_BLOVER && g->mScaleX <= 1.0f)
	{
		TodDrawImageCelScaledF(g, aImage, x, y, 4, 0, g->mScaleX, g->mScaleY);
	}
	else if (aSeedType == SeedType::SEED_PUMPKINSHELL && g->mScaleX <= 1.0f)
	{
		TodDrawImageCelScaledF(g, aImage, x, y, 5, 0, g->mScaleX, g->mScaleY);
	}
	else if (aSeedType == SeedType::SEED_TWINSUNFLOWER && g->mScaleX <= 1.0f)
	{
		TodDrawImageCelScaledF(g, aImage, x, y, 6, 0, g->mScaleX, g->mScaleY);
	}
	else if (aSeedType == SeedType::SEED_COBCANNON && g->mScaleX <= 1.0f)
	{
		TodDrawImageCelScaledF(g, aImage, x, y, 7, 0, g->mScaleX, g->mScaleY);
	}
	else if (aSeedType == SeedType::SEED_CABBAGEPULT && g->mScaleX <= 1.0f)
	{
		TodDrawImageCelScaledF(g, aImage, x, y, 8, 0, g->mScaleX, g->mScaleY);
	}
	else if (aSeedType == SeedType::SEED_KERNELPULT && g->mScaleX <= 1.0f)
	{
		TodDrawImageCelScaledF(g, aImage, x, y, 9, 0, g->mScaleX, g->mScaleY);
	}
	else if (aSeedType == SeedType::SEED_MELONPULT && g->mScaleX <= 1.0f)
	{
		TodDrawImageCelScaledF(g, aImage, x, y, 10, 0, g->mScaleX, g->mScaleY);
	}
	else if (aSeedType == SeedType::SEED_WINTERMELON && g->mScaleX <= 1.0f)
	{
		TodDrawImageCelScaledF(g, aImage, x, y, 11, 0, g->mScaleX, g->mScaleY);
	}
	else if (aSeedType == SeedType::SEED_SPIKEROCK && g->mScaleX <= 1.0f)
	{
		TodDrawImageCelScaledF(g, aImage, x, y, 12, 0, g->mScaleX, g->mScaleY);
	}
	else
	{
		Graphics aSeedG(*g);
		aSeedG.mScaleX = theScale * g->mScaleX;
		aSeedG.mScaleY = theScale * g->mScaleY;
		Plant::DrawSeedType(&aSeedG, theSeedType, theImitaterType, DrawVariation::VARIATION_NORMAL, x + theOffsetX, y + theOffsetY);
	}
}
void DrawSeedPacket(Graphics* g, float x, float y, SeedType theSeedType, SeedType theImitaterType, float thePercentDark, int theGrayness, bool theDrawCost, bool theUseCurrentCost)  //0x4876F0
{
	SeedType aSeedType = theSeedType;
	if (aSeedType == SeedType::SEED_IMITATER && theImitaterType != SeedType::SEED_NONE)
	{
		aSeedType = theImitaterType;
	}

	if (theGrayness != 255)
	{
		g->SetColor(Color(theGrayness, theGrayness, theGrayness));
		g->SetColorizeImages(true);
	}
	else if (thePercentDark > 0)
	{
		g->SetColor(Color(128, 128, 128, 255));
		g->SetColorizeImages(true);
	}

	// 原为一串 ?: 的初始化。测试版 484040 的行号：202、206、210…230 每隔 4 行一个判断，赋值在中间（204、208…228），
	//        230 之后下一笔是 239＝宣告之后接 if／else if 链、每一支有大括号，最后一支 else（230 那一句被编成 sbb，这里编出来也是）
	int aPacketBackground;
	if (theSeedType == SeedType::SEED_IMITATER)
	{
		aPacketBackground = 0;
	}
	else if (Plant::IsUpgrade(aSeedType))
	{
		aPacketBackground = 1;
	}
	else if (theSeedType == SeedType::SEED_BEGHOULED_BUTTON_CRATER)
	{
		aPacketBackground = 3;
	}
	else if (theSeedType == SeedType::SEED_BEGHOULED_BUTTON_SHUFFLE)
	{
		aPacketBackground = 4;
	}
	else if (theSeedType == SeedType::SEED_SLOT_MACHINE_SUN)
	{
		aPacketBackground = 5;
	}
	else if (theSeedType == SeedType::SEED_SLOT_MACHINE_DIAMOND)
	{
		aPacketBackground = 6;
	}
	else if (theSeedType == SeedType::SEED_ZOMBIQUARIUM_SNORKLE)
	{
		aPacketBackground = 7;
	}
	else if (theSeedType == SeedType::SEED_ZOMBIQUARIUM_TROPHY)
	{
		aPacketBackground = 8;
	}
	else
	{
		aPacketBackground = 2;
	}

	if (g->mScaleX > 1)
	{
		TodDrawImageCelScaledF(g, Sexy::IMAGE_SEEDPACKET_LARGER, x, y, 0, 0, g->mScaleX * 0.5f, g->mScaleY * 0.5f);
	}
	else
	{
		TodDrawImageCelScaledF(g, Sexy::IMAGE_SEEDS, x, y, aPacketBackground, 0, g->mScaleX, g->mScaleY);
	}

	float aScale = 0.5f;
	bool aDrawSeedInMiddle = true;
	float aOffsetX = 5.0f;
	float aOffsetY = 8.0f;
	// [1051] 原为 switch；原版的 DrawSeedPacket（4876F0）里没有跳转表，是照源码顺序逐个比较的 if 链
	if (aSeedType == SeedType::SEED_TALLNUT)
	{
		aScale = 0.3f;
		aOffsetX = 12.0f;
		aOffsetY = 22.0f;
	}
	else if (aSeedType == SeedType::SEED_INSTANT_COFFEE)
	{
		aScale = 0.55f;
		aOffsetX = 0;
		aOffsetY = 9.0f;
	}
	else if (aSeedType == SeedType::SEED_COBCANNON)
	{
		aScale = 0.26f;
		aOffsetX = 6.0f;
		aOffsetY = 22.0f;
	}
	else if (aSeedType == SeedType::SEED_CACTUS)
	{
		aOffsetX = 9.0f;
		aOffsetY = 13.0f;
	}
	else if (aSeedType == SeedType::SEED_POTATOMINE)
	{
		aScale = 0.4f;
		aOffsetX = 8.0f;
		aOffsetY = 12.0f;
	}
	else if (aSeedType == SeedType::SEED_MAGNETSHROOM)
	{
		aOffsetY = 12.0f;
	}
	else if (aSeedType == SeedType::SEED_FUMESHROOM || aSeedType == SeedType::SEED_PUMPKINSHELL || aSeedType == SeedType::SEED_CHOMPER || aSeedType == SeedType::SEED_DOOMSHROOM || aSeedType == SeedType::SEED_SQUASH || aSeedType == SeedType::SEED_HYPNOSHROOM || aSeedType == SeedType::SEED_SPIKEWEED || aSeedType == SeedType::SEED_SPIKEROCK || aSeedType == SeedType::SEED_PLANTERN || aSeedType == SeedType::SEED_TORCHWOOD || aSeedType == SeedType::SEED_TANGLEKELP)
	{
		aScale = 0.4f;
		aOffsetX = 8.0f;
		aOffsetY = 12.0f;
	}
	// [1051] 原为 SEED_TWINSUNFLOWER || SEED_GLOOMSHROOM 一支。原版 4879B5 cmp ebp,29h / jne 4879DF，4879DF cmp ebp,2Ah / je 4879BA（跳回双子向日葵那一支）：
	//        两支内容相同、相同的尾巴被合并
	else if (aSeedType == SeedType::SEED_TWINSUNFLOWER)
	{
		aScale = 0.45f;
		aOffsetX = 7.0f;
		aOffsetY = 14.0f;
	}
	else if (aSeedType == SeedType::SEED_GLOOMSHROOM)
	{
		aScale = 0.45f;
		aOffsetX = 7.0f;
		aOffsetY = 14.0f;
	}
	else if (aSeedType == SeedType::SEED_CATTAIL)
	{
		aScale = 0.45f;
		aOffsetX = 8.0f;
		aOffsetY = 13.0f;
	}
	else if (aSeedType == SeedType::SEED_UMBRELLA)
	{
		aScale = 0.5f;
		aOffsetX = 5.0f;
		aOffsetY = 10.0f;
	}
	else if (aSeedType == SeedType::SEED_KERNELPULT)
	{
		aScale = 0.4f;
		aOffsetX = 13.0f;
		aOffsetY = 14.0f;
	}
	else if (aSeedType == SeedType::SEED_CABBAGEPULT)
	{
		aScale = 0.4f;
		aOffsetX = 15.0f;
		aOffsetY = 14.0f;
	}
	else if (aSeedType == SeedType::SEED_MELONPULT || aSeedType == SeedType::SEED_WINTERMELON)
	{
		aScale = 0.35f;
		aOffsetX = 18.0f;
		aOffsetY = 19.0f;
	}
	else if (aSeedType == SeedType::SEED_GRAVEBUSTER)
	{
		aScale = 0.4f;
		aOffsetX = 10.0f;
		aOffsetY = 15.0f;
	}
	else if (aSeedType == SeedType::SEED_SPLITPEA)
	{
		aScale = 0.45f;
		aOffsetX = 12.0f;
		aOffsetY = 12.0f;
	}
	else if (aSeedType == SeedType::SEED_BLOVER)
	{
		aScale = 0.4f;
		aOffsetX = 8.0f;
		aOffsetY = 17.0f;
	}
	else if (aSeedType == SeedType::SEED_STARFRUIT)
	{
		aScale = 0.5f;
		aOffsetX = 6.0f;
		aOffsetY = 8.0f;
	}
	else if (aSeedType == SeedType::SEED_THREEPEATER)
	{
		aScale = 0.5f;
		aOffsetX = 5.0f;
		aOffsetY = 10.0f;
	}
	else if (aSeedType == SeedType::SEED_GATLINGPEA)
	{
		aScale = 0.5f;
		aOffsetX = 2.0f;
		aOffsetY = 8.0f;
	}
	else if (aSeedType == SeedType::SEED_ZOMBIE_NORMAL || aSeedType == SeedType::SEED_ZOMBIE_TRAFFIC_CONE || aSeedType == SeedType::SEED_ZOMBIE_PAIL || aSeedType == SeedType::SEED_ZOMBIE_DANCER)
	{
		aScale = 0.35f;
		aOffsetX = -3.0f;
		aOffsetY = -7.0f;
	}
	else if (aSeedType == SeedType::SEED_ZOMBIE_POLEVAULTER)
	{
		aScale = 0.35f;
		aOffsetX = -8.0f;
		aOffsetY = -12.0f;
	}
	else if (aSeedType == SeedType::SEED_ZOMBIE_LADDER || aSeedType == SeedType::SEED_ZOMBIE_DIGGER || aSeedType == SeedType::SEED_ZOMBIE_SCREEN_DOOR || aSeedType == SeedType::SEED_ZOMBIE_POGO)
	{
		aScale = 0.35f;
		aOffsetX = -3.0f;
		aOffsetY = -10.0f;
	}
	else if (aSeedType == SeedType::SEED_ZOMBIE_BUNGEE)
	{
		aScale = 0.3f;
		aOffsetX = 1.0f;
		aOffsetY = -1.0f;
	}
	else if (aSeedType == SeedType::SEED_ZOMBIE_FOOTBALL)
	{
		aScale = 0.33f;
		aOffsetX = -7.0f;
		aOffsetY = -9.0f;
	}
	else if (aSeedType == SeedType::SEED_ZOMBIE_BALLOON)
	{
		aScale = 0.35f;
		aOffsetX = -3.0f;
		aOffsetY = -5.0f;
	}
	else if (aSeedType == SeedType::SEED_ZOMBIE_IMP)
	{
		aScale = 0.4f;
		aOffsetX = -12.0f;
		aOffsetY = -17.0f;
	}
	else if (aSeedType == SeedType::SEED_ZOMBONI)
	{
		aScale = 0.23f;
		aOffsetX = 12.0f;
		aOffsetY = 3.0f;
	}
	else if (aSeedType == SeedType::SEED_ZOMBIE_GARGANTUAR)
	{
		aScale = 0.23f;
		aOffsetX = 4.0f;
		aOffsetY = 3.0f;
	}
	else if (aSeedType == SeedType::SEED_BEGHOULED_BUTTON_SHUFFLE || aSeedType == SeedType::SEED_BEGHOULED_BUTTON_CRATER || aSeedType == SeedType::SEED_SLOT_MACHINE_SUN || aSeedType == SeedType::SEED_SLOT_MACHINE_DIAMOND || aSeedType == SeedType::SEED_ZOMBIQUARIUM_SNORKLE || aSeedType == SeedType::SEED_ZOMBIQUARIUM_TROPHY)
	{
		aDrawSeedInMiddle = false;
	}
	if (((LawnApp*)gSexyAppBase)->mGameMode == GameMode::GAMEMODE_CHALLENGE_BIG_TIME)
	{
		if (aSeedType == SeedType::SEED_WALLNUT || aSeedType == SeedType::SEED_SUNFLOWER || aSeedType == SeedType::SEED_MARIGOLD)
		{
			aOffsetX = 16.0f;
			aOffsetY = 34.0f;
		}
	}
	if (aSeedType == SeedType::SEED_GIANT_WALLNUT)
	{
		aScale *= 0.75f;
		aOffsetX = 52.0f;
		aOffsetY = 58.0f;
	}
	// [1051] 原版 487D75 fld [esi+10h] / 487D78 fmul [esp+1Ch]（先载入 g->mScaleX）；经由引用读取时编出来正是这个次序（单档实验如此）。浮点乘法可交换，结果相同
	const float& aScaleX = g->mScaleX;
	aOffsetX = aScaleX * aOffsetX;
	// [1051] 原为 g->mScaleY * (aOffsetY + 1.0f)。原版 487D84 fadd qword [1.0] 之后 fstp / fld [esp+18h]（先存回 aOffsetY 再乘）
	aOffsetY += 1.0f;
	aOffsetY = g->mScaleY * aOffsetY;
	if (aDrawSeedInMiddle)
	{
		SeedPacketDrawSeed(g, x, y, theSeedType, theImitaterType, aOffsetX, aOffsetY, aScale);
	}

	if (thePercentDark > 0.0f)
	{
		int aDarknessHeight = FloatRoundToInt(68.0f * thePercentDark) + 2;
		Graphics aPlantG(*g);
		aPlantG.SetColor(Color(64, 64, 64, 255));
		aPlantG.SetColorizeImages(true);
		aPlantG.ClipRect(x, y, SEED_PACKET_WIDTH, aDarknessHeight);
		// [1051] 原为 aPlantG.mScaleX, aPlantG.mScaleY。原版 487E87 fld [ebx+14h]、487E97 fld [ebx+10h]：读的是 g（ebx）的成员（aPlantG 是 g 的复制，值相同）
		TodDrawImageCelScaledF(&aPlantG, Sexy::IMAGE_SEEDS, x, y, aPacketBackground, 0, g->mScaleX, g->mScaleY);
		if (aDrawSeedInMiddle)
		{
			SeedPacketDrawSeed(&aPlantG, x, y, theSeedType, theImitaterType, aOffsetX, aOffsetY, aScale);
		}
	}

	if (theDrawCost)
	{
		SexyString aCostStr;
		if (gLawnApp->mBoard && gLawnApp->mBoard->PlantUsesAcceleratedPricing(aSeedType))
		{
			if (theUseCurrentCost)
			{
				aCostStr = StrFormat(_S("%d"), gLawnApp->mBoard->GetCurrentPlantCost(theSeedType, theImitaterType));
			}
			else
			{
				aCostStr = StrFormat(_S("%d+"), Plant::GetCost(theSeedType, theImitaterType));
			}
		}
		else
		{
			aCostStr = StrFormat(_S("%d"), Plant::GetCost(theSeedType, theImitaterType));
		}

		// [1051] 原为先存进区域变数 aTextFont。原版每次重读 FONT_PICO129（488060、488072、4880CD mov reg,[6A7498]），
		//        宽度留在 esi、GetAscent 之后才算 32 - 宽度（48808A sub ecx,esi）
		//        aTextOffsetX、aTextOffsetY 原为各一句（32 - StringWidth(…)、GetAscent() + 54）：48807F 调用 GetAscent 之后 48808A 才 sub ecx,esi，再 488096 add eax,36h
		int aTextWidth = Sexy::FONT_PICO129->StringWidth(aCostStr);
		int aTextAscent = Sexy::FONT_PICO129->GetAscent();
		int aTextOffsetX = 32 - aTextWidth;
		int aTextOffsetY = aTextAscent + 54;
		if (g->mScaleX == 1.0f && g->mScaleY == 1.0f)
		{
			TodDrawString(g, aCostStr, x + aTextOffsetX, y + aTextOffsetY, Sexy::FONT_PICO129, Color::Black, DS_ALIGN_LEFT);
		}
		else
		{
			SexyMatrix3 aMatrix;
			TodScaleTransformMatrix(aMatrix, aTextOffsetX * g->mScaleX + x, aTextOffsetY * g->mScaleY + y, g->mScaleX, g->mScaleY);
			if (g->mScaleX > 1.8f)
			{
				g->SetLinearBlend(false);
			}
			TodDrawStringMatrix(g, Sexy::FONT_PICO129, aMatrix, aCostStr, Color::Black);
			g->SetLinearBlend(true);
		}
	}

	g->SetColorizeImages(false);
}
void SeedPacket::Draw(Graphics* g)  //0x488220
{
	float aPercentDark = 0.0f;
	if (!mActive)
	{
		if (mRefreshTime == 0)
		{
			aPercentDark = 1.0f;
		}
		else
		{
			aPercentDark = (float)(mRefreshTime - mRefreshCounter) / (float)mRefreshTime;
		}
	}

	if (mSlotMachineCountDown > 0)
	{
		int aOffsetY = FloatRoundToInt(-mHeight * mSlotMachiningPosition);

		Graphics aClipG(*g);
		aClipG.ClipRect(0, 0, mWidth, mHeight);
		DrawSeedPacket(&aClipG, 0.0f, aOffsetY, mPacketType, SeedType::SEED_NONE, 0.0f, 128, false, false);
		DrawSeedPacket(&aClipG, 0.0f, mHeight + aOffsetY, mSlotMachiningNextSeed, SeedType::SEED_NONE, 0.0f, 128, false, false);
		return;
	}
	SeedType aUseSeedType = mPacketType;
	if (mPacketType == SeedType::SEED_IMITATER && mImitaterType != SeedType::SEED_NONE)
	{
		aUseSeedType = mImitaterType;
	}
	bool aDrawCost = true;
	if (mBoard->HasConveyorBeltSeedBank() || mApp->IsSlotMachineLevel())
	{
		aDrawCost = false;
	}
	int aCost = mBoard->GetCurrentPlantCost(mPacketType, mImitaterType);
	int aGrayness = 255;
	if (mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_BEGHOULED && !mActive)
	{
		aGrayness = 64;
	}
	else if (mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_BEGHOULED_TWIST && !mActive)
	{
		aGrayness = 64;
	}
	else if (mApp->mGameScene != GameScenes::SCENE_PLAYING)
	{
		aGrayness = mBoard->mSeedBank->mCutSceneDarken;
		aPercentDark = 0.0f;
	}
	else if (mBoard->mTutorialState == TutorialState::TUTORIAL_LEVEL_1_PICK_UP_PEASHOOTER && mBoard->mTutorialTimer == -1 && mPacketType == SeedType::SEED_PEASHOOTER)
	{
		aGrayness = GetFlashingColor(mBoard->mMainCounter, 75).mRed;
	}
	else if (mBoard->mTutorialState == TutorialState::TUTORIAL_LEVEL_2_PICK_UP_SUNFLOWER && mPacketType == SeedType::SEED_SUNFLOWER)
	{
		aGrayness = GetFlashingColor(mBoard->mMainCounter, 75).mRed;
	}
	else if (mBoard->mTutorialState == TutorialState::TUTORIAL_MORESUN_PICK_UP_SUNFLOWER && mPacketType == SeedType::SEED_SUNFLOWER)
	{
		aGrayness = GetFlashingColor(mBoard->mMainCounter, 75).mRed;
	}
	else if (mBoard->mTutorialState == TutorialState::TUTORIAL_WHACK_A_ZOMBIE_PICK_SEED)
	{
		aGrayness = GetFlashingColor(mBoard->mMainCounter, 75).mRed;
	}
	else if (mApp->mEasyPlantingCheat)
	{
		aPercentDark = 0.0f;
	}
	else if (!mBoard->CanTakeSunMoney(aCost) && aDrawCost)
	{
		aGrayness = 128;
	}
	else if (aPercentDark > 0.0f)  // 说明见档尾（SeedPacket::Draw）
	{
		aGrayness = 128;
	}
	else if (!mBoard->PlantingRequirementsMet(aUseSeedType))
	{
		aGrayness = 128;
	}
	DrawSeedPacket(g, mOffsetX, 0.0f, mPacketType, mImitaterType, aPercentDark, aGrayness, aDrawCost, true);
}
bool SeedPacket::CanPickUp()  //0x488500
{
	if (mBoard->mPaused || mApp->mGameScene != GameScenes::SCENE_PLAYING)
	{
		return false;
	}
	if (mPacketType == SeedType::SEED_NONE)
	{
		return false;
	}
	SeedType aUseSeedType = mPacketType;
	if (mPacketType == SeedType::SEED_IMITATER && mImitaterType != SeedType::SEED_NONE)
	{
		aUseSeedType = mImitaterType;
	}
	if (mApp->IsSlotMachineLevel())
	{
		return false;
	}
	if (!mApp->mEasyPlantingCheat)
	{
		if (!mActive)
		{
			return false;
		}
		int aCost = mBoard->GetCurrentPlantCost(mPacketType, mImitaterType);
		if (!mBoard->CanTakeSunMoney(aCost) && !mBoard->HasConveyorBeltSeedBank())
		{
			return false;
		}
		if (!mBoard->PlantingRequirementsMet(aUseSeedType))
		{
			return false;
		}
	}
	return true;
}
void SeedPacket::MouseDown(int x, int y, int theClickCount)  //0x488590
{
	if (mBoard->mPaused || mApp->mGameScene != GameScenes::SCENE_PLAYING)  // 原为三个条件同在一个 if。测试版 484F00 第 698 行是这两个、703 行是 mPacketType。原版 488590 开头只有 mGameScene、mPacketType：mPaused 部分内联到 Board::MouseDown（412225 mov ecx,[eax+4] / cmp [ecx+164h],0）
	{
		return;
	}
	if (mPacketType == SeedType::SEED_NONE)
	{
		return;
	}
	if (mApp->IsSlotMachineLevel())
	{
		if (!mBoard->mAdvice->IsBeingDisplayed())
		{
			mBoard->DisplayAdvice(_S("[ADVICE_SLOT_MACHINE_PULL]"), MessageStyle::MESSAGE_STYLE_HINT_TALL_FAST, AdviceType::ADVICE_NONE);
		}
		mBoard->mChallenge->mSlotMachineRollCount = min(mBoard->mChallenge->mSlotMachineRollCount, 2);
		return;
	}
	SeedType aUseSeedType = mPacketType;
	if (aUseSeedType == SeedType::SEED_IMITATER && mImitaterType != SeedType::SEED_NONE)  // [1051] 原为 mPacketType == …。原版 488666 mov esi,eax / cmp esi,30h：比较的是刚存好的 aUseSeedType（此时两者相等）
	{
		aUseSeedType = mImitaterType;
	}
	if (!mApp->mEasyPlantingCheat)
	{
		if (!mActive)
		{
			mApp->PlaySample(SOUND_BUZZER);
			if (mApp->IsFirstTimeAdventureMode() && mBoard->mLevel == 1 && mBoard->mHelpDisplayed[(int)AdviceType::ADVICE_CLICK_ON_SUN])
			{
				mBoard->DisplayAdvice(_S("[ADVICE_SEED_REFRESH]"), MessageStyle::MESSAGE_STYLE_TUTORIAL_LEVEL1, AdviceType::ADVICE_SEED_REFRESH);
			}
			return;
		}
		int aCost = mBoard->GetCurrentPlantCost(mPacketType, mImitaterType);
		if (!mBoard->CanTakeSunMoney(aCost) && !mBoard->HasConveyorBeltSeedBank())
		{
			mApp->PlaySample(SOUND_BUZZER);
			mBoard->mOutOfMoneyCounter = 70;
			if (mApp->IsFirstTimeAdventureMode() && mBoard->mLevel == 1 && mBoard->mHelpDisplayed[(int)AdviceType::ADVICE_CLICK_ON_SUN])
			{
				mBoard->DisplayAdvice(_S("[ADVICE_CANT_AFFORD_PLANT]"), MessageStyle::MESSAGE_STYLE_TUTORIAL_LEVEL1, AdviceType::ADVICE_CANT_AFFORD_PLANT);
			}
			return;
		}
		if (!mBoard->PlantingRequirementsMet(aUseSeedType))
		{
			mApp->PlaySample(SOUND_BUZZER);
			if (aUseSeedType == SeedType::SEED_GATLINGPEA)
			{
				mBoard->DisplayAdvice(_S("[ADVICE_PLANT_NEEDS_REPEATER]"), MessageStyle::MESSAGE_STYLE_HINT_LONG, AdviceType::ADVICE_PLANT_NEEDS_REPEATER);
			}
			else if (aUseSeedType == SeedType::SEED_WINTERMELON)
			{
				mBoard->DisplayAdvice(_S("[ADVICE_PLANT_NEEDS_MELONPULT]"), MessageStyle::MESSAGE_STYLE_HINT_LONG, AdviceType::ADVICE_PLANT_NEEDS_MELONPULT);
			}
			else if (aUseSeedType == SeedType::SEED_TWINSUNFLOWER)
			{
				mBoard->DisplayAdvice(_S("[ADVICE_PLANT_NEEDS_SUNFLOWER]"), MessageStyle::MESSAGE_STYLE_HINT_LONG, AdviceType::ADVICE_PLANT_NEEDS_SUNFLOWER);
			}
			else if (aUseSeedType == SeedType::SEED_SPIKEROCK)
			{
				mBoard->DisplayAdvice(_S("[ADVICE_PLANT_NEEDS_SPIKEWEED]"), MessageStyle::MESSAGE_STYLE_HINT_LONG, AdviceType::ADVICE_PLANT_NEEDS_SPIKEWEED);
			}
			else if (aUseSeedType == SeedType::SEED_COBCANNON)
			{
				mBoard->DisplayAdvice(_S("[ADVICE_PLANT_NEEDS_KERNELPULT]"), MessageStyle::MESSAGE_STYLE_HINT_LONG, AdviceType::ADVICE_PLANT_NEEDS_KERNELPULT);
			}
			else if (aUseSeedType == SeedType::SEED_GOLD_MAGNET)
			{
				mBoard->DisplayAdvice(_S("[ADVICE_PLANT_NEEDS_MAGNETSHROOM]"), MessageStyle::MESSAGE_STYLE_HINT_LONG, AdviceType::ADVICE_PLANT_NEEDS_MAGNETSHROOM);
			}
			else if (aUseSeedType == SeedType::SEED_GLOOMSHROOM)
			{
				mBoard->DisplayAdvice(_S("[ADVICE_PLANT_NEEDS_FUMESHROOM]"), MessageStyle::MESSAGE_STYLE_HINT_LONG, AdviceType::ADVICE_PLANT_NEEDS_FUMESHROOM);
			}
			else if (aUseSeedType == SeedType::SEED_CATTAIL)
			{
				mBoard->DisplayAdvice(_S("[ADVICE_PLANT_NEEDS_LILYPAD]"), MessageStyle::MESSAGE_STYLE_HINT_LONG, AdviceType::ADVICE_PLANT_NEEDS_LILYPAD);
			}
			else
			{
				TOD_ASSERT();
			}

			return;
		}
	}

	mBoard->ClearAdvice(AdviceType::ADVICE_CANT_AFFORD_PLANT);
	mBoard->ClearAdvice(AdviceType::ADVICE_PLANT_NEEDS_REPEATER);
	mBoard->ClearAdvice(AdviceType::ADVICE_PLANT_NEEDS_MELONPULT);
	mBoard->ClearAdvice(AdviceType::ADVICE_PLANT_NEEDS_SUNFLOWER);
	mBoard->ClearAdvice(AdviceType::ADVICE_PLANT_NEEDS_KERNELPULT);
	mBoard->ClearAdvice(AdviceType::ADVICE_PLANT_NEEDS_SPIKEWEED);
	mBoard->ClearAdvice(AdviceType::ADVICE_PLANT_NEEDS_MAGNETSHROOM);
	mBoard->ClearAdvice(AdviceType::ADVICE_PLANT_NEEDS_FUMESHROOM);
	mBoard->ClearAdvice(AdviceType::ADVICE_PLANT_NEEDS_LILYPAD);


	if (mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_BEGHOULED || mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_BEGHOULED_TWIST)
	{
		mBoard->mChallenge->BeghouledPacketClicked(this);
		return;
	}

	if (mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_ZOMBIQUARIUM)
	{
		mBoard->mChallenge->ZombiquariumPacketClicked(this);
		return;
	}

	mBoard->mCursorObject->mType = mPacketType;
	mBoard->mCursorObject->mImitaterType = mImitaterType;
	mBoard->mCursorObject->mCursorType = CursorType::CURSOR_TYPE_PLANT_FROM_BANK;
	mBoard->mCursorObject->mSeedBankIndex = mIndex;

	mApp->PlaySample(SOUND_SEEDLIFT);

	if (mBoard->mTutorialState == TutorialState::TUTORIAL_LEVEL_1_PICK_UP_PEASHOOTER)
	{
		mBoard->SetTutorialState(TutorialState::TUTORIAL_LEVEL_1_PLANT_PEASHOOTER);
	}
	else if (mBoard->mTutorialState == TutorialState::TUTORIAL_LEVEL_2_PICK_UP_SUNFLOWER)
	{
		if (mPacketType == SeedType::SEED_SUNFLOWER)
		{
			mBoard->SetTutorialState(TutorialState::TUTORIAL_LEVEL_2_PLANT_SUNFLOWER);
		}
		else
		{
			mBoard->SetTutorialState(TutorialState::TUTORIAL_LEVEL_2_REFRESH_SUNFLOWER);
		}
	}
	else if (mBoard->mTutorialState == TutorialState::TUTORIAL_MORESUN_PICK_UP_SUNFLOWER)
	{
		if (mPacketType == SeedType::SEED_SUNFLOWER)
		{
			mBoard->SetTutorialState(TutorialState::TUTORIAL_MORESUN_PLANT_SUNFLOWER);
		}
		else
		{
			mBoard->SetTutorialState(TutorialState::TUTORIAL_MORESUN_REFRESH_SUNFLOWER);
		}
	}
	else if (mBoard->mTutorialState == TutorialState::TUTORIAL_WHACK_A_ZOMBIE_PICK_SEED || mBoard->mTutorialState == TutorialState::TUTORIAL_WHACK_A_ZOMBIE_BEFORE_PICK_SEED)
	{
		mBoard->SetTutorialState(TutorialState::TUTORIAL_WHACK_A_ZOMBIE_COMPLETED);
	}

	Deactivate();
}

void SeedPacket::Deactivate()
{
	mActive = false;
	mRefreshCounter = 0;
	mRefreshTime = 0;
	mRefreshing = false;
}

void SeedPacket::Activate()
{
	TOD_ASSERT(mPacketType != SEED_NONE);  // 断言原文照测试版 4836E0
	mActive = true;
}

void SeedPacket::SlotMachineStart()
{
	mSlotMachineCountDown = 400;  // [1051] 原为 300
	mSlotMachiningPosition = 0.0f;
	PickNextSlotMachineSeed();
}

void SeedPacket::WasPlanted()  //0x488EC0
{
	TOD_ASSERT(mPacketType != SEED_NONE);  // 断言原文照测试版 483F80

	if (mBoard->HasConveyorBeltSeedBank())
	{
		mBoard->mSeedBank->RemoveSeed(mIndex);
	}
	else if (mApp->IsSlotMachineLevel())
	{

		Deactivate();
	}
	else if (mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_LAST_STAND && mBoard->mChallenge->mChallengeState != ChallengeState::STATECHALLENGE_LAST_STAND_ONSLAUGHT)
	{
		mTimesUsed++;
		mActive = true;
		FlashIfReady();
	}
	else
	{
		mTimesUsed++;
		mRefreshing = true;
		mRefreshTime = Plant::GetRefreshTime(mPacketType, mImitaterType);
	}
}

//0x488F90
bool SeedPacket::MouseHitTest(int theX, int theY, HitResult* theHitResult)
{
	if (mSlotMachineCountDown > 0 || mPacketType == SeedType::SEED_NONE)
	{
		theHitResult->mObject = NULL;
		theHitResult->mObjectType = GameObjectType::OBJECT_TYPE_NONE;
		return false;
	}


	if (theX >= mX + mOffsetX && theX < mX + mOffsetX + mWidth && theY >= mY && theY < mY + mHeight)
	{
		theHitResult->mObject = this;
		theHitResult->mObjectType = GameObjectType::OBJECT_TYPE_SEEDPACKET;
		return true;
	}


	theHitResult->mObject = NULL;
	theHitResult->mObjectType = GameObjectType::OBJECT_TYPE_NONE;
	return false;

}
// 成段的空行让断言落在测试版的行号上：TOD_ASSERT 把 __LINE__ 推进 TodAssertFailed 的参数，所以断言的行号是测试版机器码的一部分。其余的句子只有一部分落在测试版行号表的行上。空行不影响 1051。
SeedBank::SeedBank()  //0x489000
{
	mWidth = IMAGE_SEEDBANK->GetWidth();
	mHeight = IMAGE_SEEDBANK->GetHeight();
	mNumPackets = 0;
	mCutSceneDarken = 255;  // [1051] 原为先写 mConveyorBeltCounter。原版 48960E mov [ecx+348h],0FFh（mCutSceneDarken）在 489618 mov [ecx+34Ch],edx 之前
	mConveyorBeltCounter = 0;
}


//0x489630
void SeedBank::Draw(Graphics* g)
{
	if (mBoard->mCutScene && mBoard->mCutScene->IsBeforePreloading())
	{
		return;
	}


	if (mApp->mGameScene != GameScenes::SCENE_PLAYING)
	{
		g->mTransX -= mBoard->mX;
		g->mTransY -= mBoard->mY;
	}

	if (mApp->IsSlotMachineLevel())
	{
		g->DrawImage(IMAGE_SUNBANK, 0, 0);
	}
	else if (mBoard->HasConveyorBeltSeedBank())
	{
		g->DrawImage(IMAGE_CONVEYORBELT_BACKDROP, 83, 0);
		// [1051] 原为四个参数的 DrawImageCel(…, mConveyorBeltCounter / 4 % 6)。原版 489704 push 0 / push 3Fh / push 5Ah / push ebp / mov edi,edx / call 587E80：
		int aConveyorBeltFrame = mConveyorBeltCounter / 4 % 6;  //        五个参数的多载，theCelCol = 0、theCelRow = 计数。传送带图只有一列（resources.xml rows="6"），画的相同。原为计数直接写在引数里。测试版 485410 第 969 行算 mConveyorBeltCounter / 4 % 6（4854AE～4854C3）、第 970 行才呼叫：先存区域变数
		g->DrawImageCel(IMAGE_CONVEYORBELT, 90, 63, 0, aConveyorBeltFrame);
		g->SetClipRect(90, 0, 501, BOARD_HEIGHT);
	}
	else
	{
		int aExtraWidth = mBoard->GetSeedBankExtraWidth();

		Rect theSrcRect(IMAGE_SEEDBANK->mWidth - aExtraWidth - 12, 0, aExtraWidth + 12, IMAGE_SEEDBANK->mHeight);
		g->DrawImage(IMAGE_SEEDBANK, 0, 0);
		g->DrawImage(IMAGE_SEEDBANK, IMAGE_SEEDBANK->mWidth - 12, 0, theSrcRect);
	}

	for (int i = 0; i < mNumPackets; i++)
	{
		SeedPacket* aSeedPacket = &mSeedPackets[i];
		// 原为 if (mPacketType != SEED_NONE && BeginDraw(g)) 一句。测试版 485410 第 986 行种类、第 991 行 BeginDraw（隔 5 行）：
		if (aSeedPacket->mPacketType == SeedType::SEED_NONE)  //        if (种类是空的) { continue; }、空行、if (BeginDraw)
		{
			continue;
		}

		if (aSeedPacket->BeginDraw(g))
		{
			aSeedPacket->Draw(g);
			aSeedPacket->EndDraw(g);
		}
	}

	g->ClearClipRect();

	if (mApp->IsSlotMachineLevel() && mY > -IMAGE_SEEDBANK->GetHeight())
	{
		g->DrawImage(IMAGE_SLOTMACHINE_OVERLAY, 189, -2);
	}

	if (!mBoard->HasConveyorBeltSeedBank())
	{
		// 原为 max(…) 写在 StrFormat 的引数里、两个计数条件一句 &&。测试版 485410 第 1008 行 max（4855BD～4855CA）、1010 行 StrFormat、
		int aSunMoney = max(mBoard->mSunMoney, 0);  //        1012 行颜色、1013／1015 行两个条件、1017 行改红色：先存阳光数；两层 if

		SexyString aMoneyLabel = StrFormat(_S("%d"), aSunMoney);

		Color aMoneyColor(0, 0, 0);
		if (mBoard->mOutOfMoneyCounter > 0)
		{
			if (mBoard->mOutOfMoneyCounter % 20 < 10)
			{
				aMoneyColor = Color(255, 0, 0);
			}
		}

		TodDrawString(g, aMoneyLabel, 34, 78, FONT_CONTINUUMBOLD14, aMoneyColor, DrawStringJustification::DS_ALIGN_CENTER);
	}

	if (mApp->mGameScene != GameScenes::SCENE_PLAYING)
	{
		g->mTransX += mBoard->mX;
		g->mTransY += mBoard->mY;
	}
}

bool SeedBank::MouseHitTest(int x, int y, HitResult* theHitResult)  //0x489970
{
	if (x - mX > mWidth - 5)  // 说明见档尾（SeedBank::MouseHitTest）
	{

		theHitResult->mObject = NULL;
		theHitResult->mObjectType = GameObjectType::OBJECT_TYPE_NONE;
		return false;
	}

	for (int i = 0; i < mNumPackets; i++)
	{
		SeedPacket& aSeedPacket = mSeedPackets[i];
		if (aSeedPacket.MouseHitTest(x - mX, y - mY, theHitResult))
		{
			return true;
		}
	}

	theHitResult->mObject = NULL;
	theHitResult->mObjectType = GameObjectType::OBJECT_TYPE_NONE;
	return false;
}

void SeedBank::Move(int x, int y)  // 原为 SeedPacket.h 里的内联函数。测试版 483850 SeedBank::Move（seedpacket.cpp:1056～1059，在 MouseHitTest 与 ContainsPoint 之间） 是 SeedPacket.obj 里的独立函数，CutScene.obj 有 4 处呼叫（439459、4394CB、43A225、43AC70）
{
	mX = x;
	mY = y;
}


bool SeedBank::ContainsPoint(int theX, int theY)  //0x489A20
{
	return theX >= mX && theX < mX + mWidth && theY >= mY && theY < mY + mHeight;
}



//0x489A50
void SeedBank::AddSeed(SeedType theSeedType, bool thePlaceOnLeft)
{
	TOD_ASSERT(mBoard->HasConveyorBeltSeedBank());
	TOD_ASSERT(theSeedType != SEED_NONE);  // 断言原文照测试版 483D70

	int aNumSeeds = GetNumSeedsOnConveyorBelt();

	if (aNumSeeds == mNumPackets)
	{
		return;
	}


	SeedPacket* aSeedPacket = &mSeedPackets[aNumSeeds];
	aSeedPacket->mPacketType = theSeedType;
	aSeedPacket->mRefreshCounter = 0;
	aSeedPacket->mRefreshTime = 0;
	aSeedPacket->mRefreshing = false;
	aSeedPacket->mActive = true;
	aSeedPacket->mOffsetX = 515 - (SEED_PACKET_WIDTH + 1) * aNumSeeds;

	if (thePlaceOnLeft)
	{
		aSeedPacket->mOffsetX = 0;
	}


	if (aNumSeeds > 0)
	{
		SeedPacket* aPrevPacket = &mSeedPackets[aNumSeeds - 1];
		if (aSeedPacket->mOffsetX < aPrevPacket->mOffsetX)
		{
			aSeedPacket->mOffsetX = aPrevPacket->mOffsetX + CONVEYOR_PACKET_MIN_OFFSET;
		}
	}

}

void SeedBank::RemoveSeed(int theIndex)  //0x489AC0
{
	TOD_ASSERT(mBoard->HasConveyorBeltSeedBank());
	TOD_ASSERT(theIndex >= 0 && theIndex < GetNumSeedsOnConveyorBelt());


	for (int i = theIndex; i < mNumPackets; i++)
	{
		SeedPacket* aSeedPacket = &mSeedPackets[i];
		if (aSeedPacket->mPacketType == SeedType::SEED_NONE)
		{
			break;
		}

		if (i == mNumPackets - 1)
		{
			aSeedPacket->mPacketType = SeedType::SEED_NONE;
			aSeedPacket->mOffsetX = 0;
		}
		else
		{
			SeedPacket* aNextPacket = &mSeedPackets[i + 1];
			aSeedPacket->mPacketType = aNextPacket->mPacketType;
			aSeedPacket->mOffsetX = aNextPacket->mOffsetX + SEED_PACKET_WIDTH + 1;
		}

		aSeedPacket->mRefreshCounter = 0;
		aSeedPacket->mRefreshTime = 0;
		aSeedPacket->mRefreshing = false;
		aSeedPacket->mActive = true;
	}
}

int SeedBank::GetNumSeedsOnConveyorBelt()  //0x489B20
{
	for (int i = 0; i < mNumPackets; i++)
	{

		if (mSeedPackets[i].mPacketType == SeedType::SEED_NONE)
		{
			return i;
		}
	}

	return mNumPackets;
}

int SeedBank::CountOfTypeOnConveyorBelt(SeedType aSeedType)  // 名字照测试版 PDB：theSeedType→aSeedType
{
	int aCount = 0;
	for (int i = 0; i < mNumPackets; i++)
	{

		if (mSeedPackets[i].mPacketType == aSeedType)
		{
			aCount++;
		}
	}
	return aCount;

}

void SeedPacket::SetPacketType(SeedType theSeedType, SeedType theImitaterType)  //0x489B50
{
	mPacketType = theSeedType;
	mImitaterType = theImitaterType;
	mRefreshCounter = 0;
	mRefreshTime = 0;
	mRefreshing = false;
	mActive = true;


	SeedType aUseSeedType = theSeedType;
	if (theSeedType == SeedType::SEED_IMITATER && theImitaterType != SeedType::SEED_NONE)
	{
		aUseSeedType = theImitaterType;
	}





	if (mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_BEGHOULED || mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_BEGHOULED_TWIST || 
		mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_ZOMBIQUARIUM || mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_LAST_STAND || 
		mApp->IsIZombieLevel() || mApp->IsScaryPotterLevel() || mApp->IsWhackAZombieLevel())
		return;


	if (mApp->IsSurvivalMode() && mBoard->mChallenge->mSurvivalStage > 0)
		return;



	if ((Plant::IsUpgrade(aUseSeedType) && !gLawnApp->IsSurvivalMode()) || Plant::GetRefreshTime(mPacketType, mImitaterType) == 5000)
	{
		mRefreshTime = 3500;
		mRefreshing = true;
		mActive = false;
	}

	else if (Plant::IsUpgrade(aUseSeedType) && gLawnApp->IsSurvivalMode())
	{
		mRefreshTime = 8000;
		mRefreshing = true;
		mActive = false;
	}

	else if (Plant::GetRefreshTime(mPacketType, mImitaterType) == 3000)
	{

		mRefreshTime = 2000;
		mRefreshing = true;
		mActive = false;
	}
}

void SeedBank::UpdateConveyorBelt()  //0x489C70
{
	mConveyorBeltCounter++;

	if (mConveyorBeltCounter % CONVEYOR_SPEED == 0)
	{
		for (int i = 0; i < mNumPackets; i++)
		{
			SeedPacket* aSeedPacket = &mSeedPackets[i];
			if (aSeedPacket->mOffsetX > 0)
			{
				aSeedPacket->mOffsetX = max(aSeedPacket->mOffsetX - 1, 0);
			}
		}


		mBoard->UpdateToolTip();
	}
}

void SeedBank::UpdateWidth()  //0x489CD0
{

	mNumPackets = mBoard->GetNumSeedsInBank();
	mWidth = IMAGE_SEEDBANK->GetWidth() + mBoard->GetSeedBankExtraWidth();
	for (int i = 0; i < mNumPackets; i++)
	{

		mSeedPackets[i].mX = mBoard->GetSeedPacketPositionX(i);
	}
}

void SeedBank::RefreshAllPackets()  //0x489D50
{
	for (int i = 0; i < mNumPackets; i++)
	{
		SeedPacket* aSeedPacket = &mSeedPackets[i];
		if (aSeedPacket->mPacketType == SeedType::SEED_NONE)
		{
			break;
		}

		if (aSeedPacket->mRefreshing)
		{
			aSeedPacket->mRefreshCounter = 0;
			aSeedPacket->mRefreshing = false;
			aSeedPacket->mActive = true;
			aSeedPacket->FlashIfReady();
		}
	}
}

void SeedPacket::SetActivate(bool theActive)  // 上游有这个函数；测试版 PDB 的 SeedPacket 里没有它，这里也没有地方呼叫它。放在档尾是选的
{
	if (theActive)
	{
		Activate();
	}
	else
	{
		Deactivate();
	}
}

// ======== 档尾的说明 ========
// 正文的行大多照测试版的行号表排，有些地方没有空行可放说明：那些说明写在这里，按函数分段，
// 正文原处的行尾有记号。
//
// ---- SeedPacket::Draw ----
// 【照原版改，行为不同】原为 aPercentDark > 1.0f（aPercentDark 最大就是 1，永远不成立）。
//        1051 的 488485 fcom dword ptr [esp+14h] 比的是 x87 堆叠顶上的 0.0（48849E 在呼叫之后 fldz 重新载入），测试版 484BD0 同一处也是 fldz：
//        原版是 > 0.0f——冷却中的卡片变灰
//
// ---- SeedBank::MouseHitTest ----
// [1051] 原为 if (x - mX <= mWidth - 5 && mNumPackets > 0) { for (SeedPacket& aSeedPacket : mSeedPackets) … }。原版 489970：
// 489988 jle 之后紧接着一组清空 theHitResult / return false（48998A～48999C，自己的出口）；
// 回圈是 4899E7 cmp eax,[ebp+24h] / jl（i < mNumPackets，4899AD jle 是回圈的进入判断）。
// 【会改变行为】只测前 mNumPackets 个种子包（上游测满 10 个）。
