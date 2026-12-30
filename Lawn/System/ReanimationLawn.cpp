#include "Precompile.h"   
#include "../Plant.h"
#include "../Zombie.h"
#include "../../LawnApp.h"
#include "ReanimationLawn.h"
#include "../../SexyAppFramework/Color.h"
#include "../../Sexy.TodLib/Reanimator.h"
#include "../../SexyAppFramework/MemoryImage.h"

//0x46EF00
void ReanimatorCache::UpdateReanimationForVariation(Reanimation* theReanim, DrawVariation theDrawVariation)
{
	if (theDrawVariation == DrawVariation::VARIATION_NORMAL)  // 上游没有这个判断。测试版 469460 第 13 行 test esi,esi / je（普通变体直接返回），第 17 行才是金盏花的范围判断。1051 46EF00 没有这个比较：比较在两个呼叫点（DrawReanimatorFrame 46F1F2、ZenGarden::PlacePottedPlant 51D556 的 test / je）
	{
		return;
	}

	if (theDrawVariation >= DrawVariation::VARIATION_MARIGOLD_WHITE && theDrawVariation <= DrawVariation::VARIATION_MARIGOLD_LIGHT_GREEN)
	{
		int aVariationIndex = (int)theDrawVariation - (int)DrawVariation::VARIATION_MARIGOLD_WHITE;
		ReanimatorTrackInstance* aTrackInstance = theReanim->GetTrackInstanceByName("Marigold_petals");  // [1051] 上游在下面那一句里才调用 GetTrackInstanceByName；原版先找轨道（46EF1B call FindTrackIndex），再建颜色表
		Color MARIGOLD_VARIATIONS[] = {
			Color(255, 255, 255),
			Color(230, 30, 195),
			Color(250, 125, 5),
			Color(255, 145, 215),
			Color(160, 255, 245),
			Color(230, 30, 30),
			Color(5, 130, 255),
			Color(195, 55, 235),
			Color(235, 210, 255),
			Color(255, 245, 55),
			Color(180, 255, 105)
		};

		TOD_ASSERT(aVariationIndex >= 0 && aVariationIndex < LENGTH(MARIGOLD_VARIATIONS));
		aTrackInstance->mTrackColor = MARIGOLD_VARIATIONS[aVariationIndex];
	}
	else if (theDrawVariation == DrawVariation::VARIATION_IMITATER)  // [1051] 原为 else { } 里面的 switch；原版的 ReanimatorCache::UpdateReanimationForVariation（46EF00）里没有跳转表，是照源码顺序逐个比较的 if 链。测试版的行号表（各支的比较在第 39、43、47、51、55、59 行，各支那一句在两行之后，断言在第 65 行）是直接接在上一个 } 后面的 else if 链；1051 比测试版多一支 VARIATION_BIGIDLE
	{
		theReanim->mFilterEffect = FilterEffect::FILTER_EFFECT_WASHED_OUT;
	}
	else if (theDrawVariation == DrawVariation::VARIATION_IMITATER_LESS)
	{
		theReanim->mFilterEffect = FilterEffect::FILTER_EFFECT_LESS_WASHED_OUT;
	}
	else if (theDrawVariation == DrawVariation::VARIATION_ZEN_GARDEN)
	{
		theReanim->SetFramesForLayer("anim_zengarden");
	}
	else if (theDrawVariation == DrawVariation::VARIATION_ZEN_GARDEN_WATER)
	{
		theReanim->SetFramesForLayer("anim_waterplants");
	}
	else if (theDrawVariation == DrawVariation::VARIATION_AQUARIUM)
	{
		theReanim->SetFramesForLayer("anim_idle_aquarium");
	}
	else if (theDrawVariation == DrawVariation::VARIATION_BIGIDLE)
	{
		theReanim->SetFramesForLayer("anim_bigidle");  // [1051] 上游和测试版都没有这个分支（46F0C5～46F0D1）
	}
	else if (theDrawVariation == DrawVariation::VARIATION_SPROUT_NO_FLOWER)
	{
		theReanim->SetFramesForLayer("anim_idle_noflower");
	}
	else
	{
		TOD_ASSERT();  // 原为 TOD_ASSERT(false)。测试版这个断言推入的条件字串是空的
	}
}

void ReanimatorCache::DrawReanimatorFrame(Graphics* g, float thePosX, float thePosY, ReanimationType theReanimationType, const char* theTrackName, DrawVariation theDrawVariation)  //0x46F100
{
	Reanimation aReanim;
	aReanim.ReanimationInitializeType(thePosX, thePosY, theReanimationType);
	if (theTrackName != NULL && aReanim.TrackExists(theTrackName))
	{
		aReanim.SetFramesForLayer(theTrackName);
	}
	if (theReanimationType == ReanimationType::REANIM_KERNELPULT)
	{
		aReanim.AssignRenderGroupToTrack("Cornpult_butter", RENDER_GROUP_HIDDEN);
	}
	else if (theReanimationType == ReanimationType::REANIM_SUNFLOWER)
	{
		aReanim.mAnimTime = 0.15f;
	}
	aReanim.AssignRenderGroupToTrack("anim_waterline", RENDER_GROUP_HIDDEN);
	if (g->mColorizeImages)  // [1051] 原为 g->GetColorizeImages()／g->GetColor()（框架函数，编成 call）。原版 46F1C6 cmp byte ptr [ebp+48h],0、 46F1CC～46F1E4 直接读 [ebp+30h]～[ebp+3Ch]：直接读成员
	{
		aReanim.mColorOverride = g->mColor;
	}
	aReanim.OverrideScale(g->mScaleX, g->mScaleY);

	UpdateReanimationForVariation(&aReanim, theDrawVariation);  // 原为 if (theDrawVariation != VARIATION_NORMAL) 包住这一句。测试版 4697D6（第 92 行）直接呼叫；1051 46F1F2 test edi,edi / 46F20F je 是 LTCG 把 UpdateReanimationForVariation 开头的判断（见上面那个函数）搬到了呼叫点

	aReanim.Draw(g);
}

void ReanimatorCache::GetPlantImageSize(SeedType theSeedType, int& theOffsetX, int& theOffsetY, int& theWidth, int& theHeight)  // 上游写在 MakeBlankMemoryImage 之后；照测试版的行号表：第 98～118 行（MakeBlankMemoryImage 第 121～131 行）
{
	theOffsetX = -20;
	theOffsetY = -20;
	theWidth = 120;
	theHeight = 120;

	if (theSeedType == SeedType::SEED_TALLNUT)
	{
		theOffsetY = -40;
		theHeight += 40;
	}
	else if (theSeedType == SeedType::SEED_MELONPULT || theSeedType == SeedType::SEED_WINTERMELON)
	{
		theOffsetX = -40;
		theWidth += 40;
	}
	else if (theSeedType == SeedType::SEED_COBCANNON)
	{
		theWidth += 80;
	}
}

MemoryImage* ReanimatorCache::MakeBlankMemoryImage(int theWidth, int theHeight)  //0x46F280
{
	MemoryImage* aImage = new MemoryImage();
	aImage->mWidth = theWidth;  // [1051] 原为先配置 mBits 再写 mWidth / mHeight。原版 46F2CA mov [esi+24h],edi / 46F2DF mov [esi+28h],ebx 都在 46F2E7 call operator new[] 之前（和 ReanimAtlasMakeBlankMemoryImage 470290 相同）
	aImage->mHeight = theHeight;
	aImage->mBits = new unsigned long[theWidth * theHeight + 1];  // 原为先算 int aBitsCount = theWidth * theHeight; 再用三次。测试版的行号表里乘法与 new[] 记在同一行，整个函数只有九句；不用变量时测试版模式的机器码逐字节相同（用变量时多两个字节）
	aImage->mHasTrans = true;
	aImage->mHasAlpha = true;
	memset(aImage->mBits, 0, theWidth * theHeight * 4);
	aImage->mBits[theWidth * theHeight] = Sexy::MEMORYCHECK_ID;
	return aImage;
}

MemoryImage* ReanimatorCache::MakeCachedMowerFrame(LawnMowerType theMowerType)  //0x46F330
{
	MemoryImage* aImage;

	switch (theMowerType)
	{
	case LawnMowerType::LAWNMOWER_LAWN:
	{
		aImage = MakeBlankMemoryImage(90, 100);
		Graphics aMemoryGraphics(aImage);
		aMemoryGraphics.SetLinearBlend(true);
		aMemoryGraphics.mScaleX = 0.85f;
		aMemoryGraphics.mScaleY = 0.85f;
		DrawReanimatorFrame(&aMemoryGraphics, 10.0f, 0.0f, ReanimationType::REANIM_LAWNMOWER, "anim_normal", DrawVariation::VARIATION_NORMAL);
		break;
	}
	case LawnMowerType::LAWNMOWER_POOL:
	{
		aImage = MakeBlankMemoryImage(90, 100);
		Graphics aMemoryGraphics(aImage);
		aMemoryGraphics.SetLinearBlend(true);
		aMemoryGraphics.mScaleX = 0.8f;
		aMemoryGraphics.mScaleY = 0.8f;
		DrawReanimatorFrame(&aMemoryGraphics, 10.0f, 25.0f, ReanimationType::REANIM_POOL_CLEANER, NULL, DrawVariation::VARIATION_NORMAL);
		break;
	}
	case LawnMowerType::LAWNMOWER_ROOF:
	{
		aImage = MakeBlankMemoryImage(90, 100);
		Graphics aMemoryGraphics(aImage);
		aMemoryGraphics.SetLinearBlend(true);
		aMemoryGraphics.mScaleX = 0.85f;
		aMemoryGraphics.mScaleY = 0.85f;
		DrawReanimatorFrame(&aMemoryGraphics, 10.0f, 0.0f, ReanimationType::REANIM_ROOF_CLEANER, NULL, DrawVariation::VARIATION_NORMAL);
		break;
	}
	case LawnMowerType::LAWNMOWER_SUPER_MOWER:
	{
		aImage = MakeBlankMemoryImage(90, 100);
		Graphics aMemoryGraphics(aImage);
		aMemoryGraphics.SetLinearBlend(true);
		aMemoryGraphics.mScaleX = 0.85f;
		aMemoryGraphics.mScaleY = 0.85f;
		DrawReanimatorFrame(&aMemoryGraphics, 10.0f, 0.0f, ReanimationType::REANIM_LAWNMOWER, "anim_tricked", DrawVariation::VARIATION_NORMAL);
		break;
	}
	default:
		TOD_ASSERT();  // 原为 TOD_ASSERT(false)。测试版这个断言推入的条件字串是空的
		break;
	}
	return aImage;
}

MemoryImage* ReanimatorCache::MakeCachedPlantFrame(SeedType theSeedType, DrawVariation theDrawVariation)  //0x46F550
{
	int aOffsetX;  // 原为一行 int aOffsetX, aOffsetY, aWidth, aHeight;。测试版的行号表里 { 在第 191 行、下一句在第 196 行，中间是四行（DrawCachedPlant 里同一组宣告与呼叫之间也是这个间隔）；分成四行是选的写法，行数是量出来的
	int aOffsetY;
	int aWidth;
	int aHeight;
	GetPlantImageSize(theSeedType, aOffsetX, aOffsetY, aWidth, aHeight);

	MemoryImage* aMemoryImage = MakeBlankMemoryImage(aWidth, aHeight);

	Graphics aMemoryGraphics(aMemoryImage);
	aMemoryGraphics.SetLinearBlend(true);

	const PlantDefinition& aPlantDef = GetPlantDefinition(theSeedType);  // 上游没有 const；这里的 GetPlantDefinition 照测试版传回 const&

	TOD_ASSERT(aPlantDef.mReanimationType != REANIM_NONE);  // 上游把这一句写成注解。测试版 MakeCachedPlantFrame 469B80 有这一句（第 205 行），断言原文也照它

	if (theSeedType == SeedType::SEED_POTATOMINE)
	{
		aMemoryGraphics.mScaleX = 0.8f;  // [1051] 原为 0.85f
		aMemoryGraphics.mScaleY = 0.8f;  // [1051] 原为 0.85f
		aOffsetX -= 12.0f;  // [1051] 上游把 -(int)(aOffsetX - 12.0f) 写在引数里（编成 fld qword）。测试版第 211、212 行各是一句；原版 46F60A fld dword ptr [12.0f]、46F614 / 46F61F 两次 __ftol2_sse 相连，之后才 neg：整数变量的复合赋值
		aOffsetY -= 12.0f;
		DrawReanimatorFrame(&aMemoryGraphics, -aOffsetX, -aOffsetY, aPlantDef.mReanimationType, theSeedType == SeedType::SEED_POTATOMINE ? "anim_armed" : "anim_idle", theDrawVariation);  // 原为 "anim_armed"。土豆雷与咖啡豆两支的轨道名写成同一个条件运算式（两支的值都不变）：两句 -= 12.0f 与呼叫之间有 ?: 时，LTCG 不把两次转换并进引数求值，就是 1051 的次序（46F606～46F61F 两次 __ftol2_sse 相连、theSeedType 由 ecx 进来）。 确切写法没有证据（任何 ?: 都给同样的映像）
	}
	else if (theSeedType == SeedType::SEED_INSTANT_COFFEE)
	{
		aMemoryGraphics.mScaleX = 0.8f;
		aMemoryGraphics.mScaleY = 0.8f;
		aOffsetX -= 12.0f;  // [1051] 同上（原版 46F670 fld dword ptr [12.0f]、46F67A / 46F685 两次 __ftol2_sse 相连）
		aOffsetY -= 12.0f;
		DrawReanimatorFrame(&aMemoryGraphics, -aOffsetX, -aOffsetY, aPlantDef.mReanimationType, theSeedType == SeedType::SEED_POTATOMINE ? "anim_armed" : "anim_idle", theDrawVariation);  // 原为 "anim_idle"。同上（1051 46F66C～46F685）
	}
	else if (theSeedType == SeedType::SEED_EXPLODE_O_NUT)
	{
		aMemoryGraphics.SetColorizeImages(true);
		aMemoryGraphics.SetColor(Color(255, 64, 64));
		DrawReanimatorFrame(&aMemoryGraphics, -aOffsetX, -aOffsetY, aPlantDef.mReanimationType, "anim_idle", theDrawVariation);
	}
	else
	{
		DrawReanimatorFrame(&aMemoryGraphics, -aOffsetX, -aOffsetY, aPlantDef.mReanimationType, "anim_idle", theDrawVariation);





		if (theSeedType == SeedType::SEED_PEASHOOTER || theSeedType == SeedType::SEED_SNOWPEA || theSeedType == SeedType::SEED_REPEATER ||  // 测试版第 231 行与第 238 行之间比上游多四行，内容不知道（条件每行写一个比较，机器码与行号纪录也一样）
			theSeedType == SeedType::SEED_LEFTPEATER || theSeedType == SeedType::SEED_GATLINGPEA)
		{
			DrawReanimatorFrame(&aMemoryGraphics, -aOffsetX, -aOffsetY, aPlantDef.mReanimationType, "anim_head_idle", theDrawVariation);
		}
		else if (theSeedType == SeedType::SEED_SPLITPEA)
		{
			DrawReanimatorFrame(&aMemoryGraphics, -aOffsetX, -aOffsetY, aPlantDef.mReanimationType, "anim_head_idle", theDrawVariation);
			DrawReanimatorFrame(&aMemoryGraphics, -aOffsetX, -aOffsetY, aPlantDef.mReanimationType, "anim_splitpea_idle", theDrawVariation);
		}
		else if (theSeedType == SeedType::SEED_THREEPEATER)
		{

			DrawReanimatorFrame(&aMemoryGraphics, -aOffsetX, -aOffsetY, aPlantDef.mReanimationType, "anim_head_idle1", theDrawVariation);  // 上面那一行空行同上：测试版的 { 与这一句之间多一行
			DrawReanimatorFrame(&aMemoryGraphics, -aOffsetX, -aOffsetY, aPlantDef.mReanimationType, "anim_head_idle3", theDrawVariation);
			DrawReanimatorFrame(&aMemoryGraphics, -aOffsetX, -aOffsetY, aPlantDef.mReanimationType, "anim_head_idle2", theDrawVariation);
		}
	}
	return aMemoryImage;
}
MemoryImage* ReanimatorCache::MakeCachedZombieFrame(ZombieType theZombieType)  //0x46F8A0
{
	MemoryImage* aMemoryImage = MakeBlankMemoryImage(200, 210);
	Graphics aMemoryGraphics(aMemoryImage);
	aMemoryGraphics.SetLinearBlend(true);

	ZombieType aUseZombieType = theZombieType;
	if (theZombieType == ZombieType::ZOMBIE_CACHED_POLEVAULTER_WITH_POLE)
	{
		aUseZombieType = ZombieType::ZOMBIE_POLEVAULTER;
	}
	const ZombieDefinition& aZombieDef = GetZombieDefinition(aUseZombieType);  // 加 const：GetZombieDefinition 传回 const&（测试版）
	TOD_ASSERT(aZombieDef.mReanimationType != REANIM_NONE);  // 断言原文照测试版 469F40

	float aPosX = 40.0f, aPosY = 40.0f;
	if (aZombieDef.mReanimationType == ReanimationType::REANIM_ZOMBIE)
	{
		Reanimation aReanim;
		aReanim.ReanimationInitializeType(aPosX, aPosY, aZombieDef.mReanimationType);
		aReanim.SetFramesForLayer("anim_idle");
		Zombie::SetupReanimLayers(&aReanim, aUseZombieType);

		if (theZombieType == ZombieType::ZOMBIE_DOOR)
			aReanim.AssignRenderGroupToTrack("anim_screendoor", RENDER_GROUP_NORMAL);
		// [1051] 原为 else if。原版这一支的 SetFramesForLayer 与 Reanimation 解构都内联（写成独立的 if 时才会内联，推测是呼叫点的热度）；铁门僵尸必不是旗帜僵尸，结果相同
		if (theZombieType == ZombieType::ZOMBIE_FLAG)
		{
			Reanimation aReanimFlag;
			aReanimFlag.ReanimationInitializeType(aPosX, aPosY, ReanimationType::REANIM_FLAG);
			aReanimFlag.SetFramesForLayer("Zombie_flag");
			aReanimFlag.Draw(&aMemoryGraphics);
		}
		aReanim.Draw(&aMemoryGraphics);
	}
	else if (aZombieDef.mReanimationType == ReanimationType::REANIM_BOSS)
	{
		Reanimation aReanim;
		aReanim.ReanimationInitializeType(-524.0f, -88.0f, aZombieDef.mReanimationType);
		aReanim.SetFramesForLayer("anim_head_idle");
		Reanimation aReanimDriver;
		aReanimDriver.ReanimationInitializeType(46.0f, 22.0f, ReanimationType::REANIM_BOSS_DRIVER);
		aReanimDriver.SetFramesForLayer("anim_idle");

		aReanim.Draw(&aMemoryGraphics);
		aReanimDriver.Draw(&aMemoryGraphics);
		aReanim.AssignRenderGroupToTrack("boss_body1", RENDER_GROUP_HIDDEN);
		aReanim.AssignRenderGroupToTrack("Boss_neck", RENDER_GROUP_HIDDEN);  // [1051] 原为 "boss_neck"
		aReanim.AssignRenderGroupToTrack("Boss_head2", RENDER_GROUP_HIDDEN);  // [1051] 原为 "boss_head2"
		aReanim.Draw(&aMemoryGraphics);
	}
	else
	{
		const char* aTrackName = "anim_idle";
		if (theZombieType == ZombieType::ZOMBIE_POGO)
		{
			aTrackName = "anim_pogo";
		}
		else if (theZombieType == ZombieType::ZOMBIE_CACHED_POLEVAULTER_WITH_POLE)
		{
			aTrackName = "anim_idle";
		}
		else if (theZombieType == ZombieType::ZOMBIE_POLEVAULTER)
		{
			aTrackName = "anim_walk";
		}
		else if (theZombieType == ZombieType::ZOMBIE_GARGANTUAR)
		{
			aPosY = 60.0f;
		}

		DrawReanimatorFrame(&aMemoryGraphics, aPosX, aPosY, aZombieDef.mReanimationType, aTrackName, DrawVariation::VARIATION_NORMAL);
	}
	return aMemoryImage;
}
void ReanimatorCache::ReanimatorCacheInitialize()  //0x46FDC0
{
	mApp = (LawnApp*)gSexyAppBase;
	for (int i = 0; i < SeedType::NUM_SEED_TYPES; i++)
		mPlantImages[i] = NULL;
	for (int i = 0; i < LawnMowerType::NUM_MOWER_TYPES; i++)
		mLawnMowers[i] = NULL;
	for (int i = 0; i < ZombieType::NUM_CACHED_ZOMBIE_TYPES; i++)  // [1051] 原为 NUM_ZOMBIE_TYPES（33）；原版是 35 格
		mZombieImages[i] = NULL;
}







//0x46FED0
void ReanimatorCache::ReanimatorCacheDispose()
{
	for (int i = 0; i < SeedType::NUM_SEED_TYPES; i++)
		delete mPlantImages[i];
	while (mImageVariationList.mSize != 0)
	{
		ReanimCacheImageVariation aImageVariation = mImageVariationList.RemoveHead();
		if (aImageVariation.mImage != NULL)
			delete aImageVariation.mImage;
	}
	for (int i = 0; i < LawnMowerType::NUM_MOWER_TYPES; i++)
		delete mLawnMowers[i];
	for (int i = 0; i < ZombieType::NUM_CACHED_ZOMBIE_TYPES; i++)  // [1051] 原为 NUM_ZOMBIE_TYPES（33）；原版是 35 格
		delete mZombieImages[i];
}


















void ReanimatorCache::DrawCachedPlant(Graphics* g, float thePosX, float thePosY, SeedType theSeedType, DrawVariation theDrawVariation)  //0x46FFB0
{
	TOD_ASSERT(theSeedType >= 0 && theSeedType < NUM_SEED_TYPES);  // 断言原文照测试版 46A5C0

	MemoryImage* aImage = NULL;
	if (theDrawVariation != DrawVariation::VARIATION_NORMAL)
	{
		// [1051] 上游是 for (…; aNode = aNode->mNext)。原版 46FFD5 在 46FFD8 的跳转之前就读 mNext：取值时已经前进到下一个（GetNextIter）
		void* anItr = mImageVariationList.mHead;  // 测试版的介面是 void* 迭代器；起点取 mHead，见 TodList.h 档尾
		while (anItr != NULL)
		{
			ReanimCacheImageVariation& aImageVariation = mImageVariationList.GetNextIter(anItr);
			if (aImageVariation.mSeedType == theSeedType && aImageVariation.mDrawVariation == theDrawVariation)
			{
				aImage = aImageVariation.mImage;
				break;
			}
		}

		if (aImage == NULL)
		{
			// [1051] 原为先 aImage = MakeCachedPlantFrame(…)，再填 aNewImageVariation。原版 470005 调用 AddHead 之后 47000A 由 [esp+20h]（mImage）重读 aImage
			ReanimCacheImageVariation aNewImageVariation;
			aNewImageVariation.mSeedType = theSeedType;
			aNewImageVariation.mDrawVariation = theDrawVariation;
			aNewImageVariation.mImage = MakeCachedPlantFrame(theSeedType, theDrawVariation);
			mImageVariationList.AddHead(aNewImageVariation);
			aImage = aNewImageVariation.mImage;
		}
	}
	else
	{
		// [1051] 原为先读进 aImage 再判断。原版 470010 cmp [ebp+4*esi],0、470024 在 if 之后重读 mPlantImages[theSeedType]
		if (mPlantImages[(int)theSeedType] == NULL)
		{
			mPlantImages[(int)theSeedType] = MakeCachedPlantFrame(theSeedType, DrawVariation::VARIATION_NORMAL);
		}
		aImage = mPlantImages[(int)theSeedType];
	}

	int aOffsetX, aOffsetY, aWidth, aHeight;
	GetPlantImageSize(theSeedType, aOffsetX, aOffsetY, aWidth, aHeight);
	if (!mApp->Is3DAccelerated() && g->mScaleX == 1.0f && g->mScaleY == 1.0f)
		g->DrawImage(aImage, thePosX + aOffsetX, thePosY + aOffsetY);
	else
		TodDrawImageScaledF(g, aImage, thePosX + (aOffsetX * g->mScaleX), thePosY + (aOffsetY * g->mScaleY), g->mScaleX, g->mScaleY);
}

//0x470110
void ReanimatorCache::DrawCachedMower(Graphics* g, float thePosX, float thePosY, LawnMowerType theMowerType)
{
	TOD_ASSERT(theMowerType >= 0 && theMowerType < NUM_MOWER_TYPES);  // 断言原文照测试版 46A320
	
	if (mLawnMowers[(int)theMowerType] == NULL)
	{
		mLawnMowers[(int)theMowerType] = MakeCachedMowerFrame(theMowerType);
	}




	TodDrawImageScaledF(g, mLawnMowers[(int)theMowerType], thePosX - 20.0f, thePosY, g->mScaleX, g->mScaleY);
}
// 成段的空行是为了让断言与各句落在测试版 0.9.9.1029 的行号上（TOD_ASSERT 把 __LINE__ 推进 TodAssertFailed 的参数）；增删行不影响 1051。机器码与测试版相同而行号没有对齐的：GetPlantImageSize、MakeBlankMemoryImage（差 4 行）、MakeCachedMowerFrame（差 1～4 行）。机器码不同的函数只对上一部分，UpdateReanimationForVariation、MakeCachedZombieFrame 各有一个断言没有对上（测试版第 65、267 行，这里是第 69、269 行）。
void ReanimatorCache::DrawCachedZombie(Graphics* g, float thePosX, float thePosY, ZombieType theZombieType)  //0x470170
{
	TOD_ASSERT(theZombieType >= 0 && theZombieType < NUM_ZOMBIE_TYPES);  // 原为 < NUM_CACHED_ZOMBIE_TYPES。测试版 DrawCachedZombie 的条件字串是 theZombieType < NUM_ZOMBIE_TYPES  // 断言原文照测试版 46A3C0

	if (mZombieImages[(int)theZombieType] == NULL)
	{
		mZombieImages[(int)theZombieType] = MakeCachedZombieFrame(theZombieType);
	}

	TodDrawImageScaledF(g, mZombieImages[(int)theZombieType], thePosX, thePosY, g->mScaleX, g->mScaleY);
}
