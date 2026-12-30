#include "Precompile.h"   
#include "TodCommon.h"
#include "Reanimator.h"
#include "ReanimAtlas.h"
#include "../SexyAppFramework/PerfTimer.h"
#include "../SexyAppFramework/MemoryImage.h"

// 成段的空行和行尾的说明是为了让语句落在测试版 0.9.9.1029 行号表的行上；TOD_ASSERT 把 __LINE__ 推进 TodAssertFailed 的参数，所以行号也是测试版机器码的一部分。两处例外：sSortByNonIncreasingHeight（测试版 73、74、76、78、83 行）与 ImageFits 里建 Rect 和比较的那一句（测试版分在 132、134、135、137 行）。1051 没有断言，增删空行不影响它。

#define ATLAS_PADDING 1









ReanimAtlas::ReanimAtlas()  //0x470250
{
	mImageCount = 0;
	mMemoryImage = NULL;
}

MemoryImage* ReanimAtlasMakeBlankMemoryImage(int theWidth, int theHeight)  //0x470290
{
	MemoryImage* aImage = new MemoryImage();
	aImage->mWidth = theWidth;  // [1051] 原为先配置 mBits 再写 mWidth / mHeight。原版 4702DA mov [esi+24h],edi / 4702EF mov [esi+28h],ebx 都在 4702F7 call operator new[] 之前
	aImage->mHeight = theHeight;
	aImage->mBits = new unsigned long[theWidth * theHeight + 1];  // 原为先算 int aBitsCount = theWidth * theHeight; 再用三次。测试版的行号表里乘法与 new[] 记在同一行，整个函数只有九句；不用变量时编出来和测试版逐字节相同（用变量时多两个字节）
	aImage->mHasTrans = true;
	aImage->mHasAlpha = true;
	memset(aImage->mBits, 0, theWidth * theHeight * 4);
	aImage->mBits[theWidth * theHeight] = Sexy::MEMORYCHECK_ID;
	return aImage;
}

int ReanimAtlas::FindImage(Image* theImage)  // 位置是推测的：测试版没有它的本体；PDB 的宣告次序是 AddImage、FindImage、ImageFits…，行号表里 AddImage 之前空 16 行（38～53），ArrangeImages 与 ReanimAtlasCreate 之间只空 2 行；184～223 之间也还有空位
{
	for (int i = 0; i < mImageCount; i++)
		if (mImageArray[i].mOriginalImage == theImage)
			return i;

	return -1;
}






void ReanimAtlas::AddImage(Image* theImage)
{
	if (theImage->mNumCols != 1 || theImage->mNumRows != 1)
	{
		return;
	}


	TOD_ASSERT(mImageCount < MAX_REANIM_IMAGES);
	ReanimAtlasImage* aImage = &mImageArray[mImageCount];  // 原为 &mImageArray[mImageCount++] 一句。测试版 46A7A0 的行号：62 算 &mImageArray[mImageCount]、63 mImageCount 加 1 并存回＝两句
	mImageCount++;

	aImage->mHeight = theImage->mHeight;
	aImage->mWidth = theImage->mWidth;
	aImage->mOriginalImage = theImage;
}

//0x470340
static bool sSortByNonIncreasingHeight(const ReanimAtlasImage& image1, const ReanimAtlasImage& image2)  // 加 static：测试版 46A810 是 ReanimAtlas.obj 的 static 函数
{
	//if (image1->mHeight != image2->mHeight)
	//	return image1->mHeight > image2->mHeight;
	//else if (image1->mWidth != image2->mWidth)
	//	return image1->mWidth > image2->mWidth;
	//else
	//	return (unsigned int)image1 > (unsigned int)image2;

	if (image1.mHeight != image2.mHeight)
		return image1.mHeight > image2.mHeight;
	else if (image1.mWidth != image2.mWidth)
		return image1.mWidth > image2.mWidth;
	else
		return (unsigned int)&image1 > (unsigned int)&image2;
}

static int GetClosestPowerOf2Above(int theNum)
{
	int aPower2 = 1;
	while (aPower2 < theNum)
		aPower2 <<= 1;

	return aPower2;
}



//0x470370
int ReanimAtlas::PickAtlasWidth()
{


	int totalArea = 0;
	int aMaxWidth = 0;
	for (int i = 0; i < mImageCount; i++)
	{
		ReanimAtlasImage* aImage = &mImageArray[i];
		totalArea += aImage->mWidth * aImage->mHeight;
		if (aMaxWidth <= aImage->mWidth + 2) aMaxWidth = aImage->mWidth + 2;
	}

	int aWidth = FloatRoundToInt(sqrtf(totalArea));  // 假定为正方向区域时，正方向的边长  // 说明见档尾（ReanimAtlas::PickAtlasWidth）

	int aAtlasWidth = min(max(aWidth, aMaxWidth), 2048);
	return GetClosestPowerOf2Above(aAtlasWidth);  // 取“边长”和“最宽贴图的宽度”的较大值（且不超过 2048），并向上取至 2 的整数次幂

}

bool ReanimAtlas::ImageFits(int theImageCount, const Rect& rectTest, int theMaxWidth)  //0x470420
{
	if (rectTest.mX + rectTest.mWidth > theMaxWidth)
	{
		return false;
	}

	for (int i = 0; i < theImageCount; i++)  // 遍历贴图数组的前 theImageCount 个贴图，判断给定矩形是否与某贴图占用的区域有冲突
	{
		ReanimAtlasImage* aImage = &mImageArray[i];
		// [1051] 原为 Rect(…).Inflate(1, 1).Intersects(rectTest)。原版 470479 起先比贴图右缘 <= rectTest.mX、再比下缘 <= mY、470486 贴图 mX >= rectTest 右缘（[esp+10h]）：
		// this 是 rectTest（四个比较对调两边是同一组条件）
		if (rectTest.Intersects(Rect(aImage->mX, aImage->mY, aImage->mWidth, aImage->mHeight).Inflate(1, 1)))  // 贴图占用区域为自身区域及向外延伸 1 像素






			return false;
	}


	return true;
}

bool ReanimAtlas::ImageFindPlaceOnSide(ReanimAtlasImage* theAtlasImageToPlace, int theImageCount, int theMaxWidth, bool theToRight)  //0x4704C0
{
	for (int i = 0; i < theImageCount; i++)  // [1051] 原为 rectTest 宣告在回圈之前（Rect 的建构式先把 mX、mY 清零）。原版 4704C0：没有清零的写入， 宽高的计算与写入（4704CF～4704E7）在 4704CD jle 判断回圈次数之后才做——宣告与宽高写在回圈里（被提到回圈前）
	{
		Rect rectTest;
		ReanimAtlasImage* aImage = &mImageArray[i];

		if (theToRight)  // 如果规定了居右
		{
			rectTest.mX = aImage->mX + aImage->mWidth + 1;
			rectTest.mY = aImage->mY;
		}
		else  // 否则居于下方
		{
			rectTest.mX = aImage->mX;
			rectTest.mY = aImage->mY + aImage->mHeight + 1;
		}
		rectTest.mWidth = theAtlasImageToPlace->mWidth + 2;
		rectTest.mHeight = theAtlasImageToPlace->mHeight + 2;

		if (ImageFits(theImageCount, rectTest, theMaxWidth))  // 如果图片能够放得下
		{
			theAtlasImageToPlace->mX = rectTest.mX;
			theAtlasImageToPlace->mY = rectTest.mY;
			if (theToRight)

				theAtlasImageToPlace->mX += 1;
			else


				theAtlasImageToPlace->mY += 1;

			return true;
		}
	}

	return false;
}

bool ReanimAtlas::ImageFindPlace(ReanimAtlasImage* theAtlasImageToPlace, int theImageCount, int theMaxWidth)
{
	if (
		ImageFindPlaceOnSide(theAtlasImageToPlace, theImageCount, theMaxWidth, true) || 
		ImageFindPlaceOnSide(theAtlasImageToPlace, theImageCount, theMaxWidth, false))  // 分别尝试在居右和居下的位置放置图片
		return true;
	return false;
}

bool ReanimAtlas::PlaceAtlasImage(ReanimAtlasImage* theAtlasImageToPlace, int theImageCount, int theMaxWidth)
{
	if (theImageCount == 0)
	{
		theAtlasImageToPlace->mX = 1;
		theAtlasImageToPlace->mY = 1;
		return true;
	}

	if (ImageFindPlace(theAtlasImageToPlace, theImageCount, theMaxWidth))
		return true;

	// 上游这里有 TOD_ASSERT();，这份源码写在呼叫端 ArrangeImages（见该处的说明）
	return false;
}













//0x470580
void ReanimAtlas::ArrangeImages(int& theAtlasWidth, int& theAtlasHeight)
{




	std::sort(mImageArray, mImageArray + mImageCount, sSortByNonIncreasingHeight);  // 将所有图集图片按高度降序排序


	theAtlasWidth = PickAtlasWidth();
	theAtlasHeight = 0;


	for (int i = 0; i < mImageCount; i++)
	{
		ReanimAtlasImage* aImage = &mImageArray[i];
		if (!PlaceAtlasImage(aImage, i, theAtlasWidth))  // 说明见档尾（ReanimAtlas::ArrangeImages）
		{
			TOD_ASSERT();
		}

		theAtlasHeight = max(GetClosestPowerOf2Above(aImage->mY + aImage->mHeight), theAtlasHeight);  // [1051] 原为先存进 aImageHeight 再 max。原版 470618～47062C 算一次、470634 cmp / 470636 jle 之后 470638～470654 又算一次：max 宏展开、重复计算（纯函数，结果相同）
	}
}

void ReanimAtlas::ReanimAtlasCreate(ReanimatorDefinition* theReanimDef)  //0x470680  // 名字照测试版 PDB：aMemoryGraphis→aMemoryGraphics
{
	PerfTimer aTimer;
	aTimer.Start();



	for (int aTrackIndex = 0; aTrackIndex < theReanimDef->mTrackCount; aTrackIndex++)
	{
		ReanimatorTrack* aTrack = &theReanimDef->mTracks[aTrackIndex];

		for (int aKeyIndex = 0; aKeyIndex < aTrack->mTransformCount; aKeyIndex++)  // 遍历每一帧上的贴图
		{
			ReanimatorTransform& aTransform = aTrack->mTransforms[aKeyIndex];  // [1051] 原为直接读 mTransforms[aKeyIndex].mImage。原版 4706E3 mov eax,[ebx+4] / add eax,ebp / mov eax,[eax+20h]：先取帧变换

			if (aTransform.mImage == NULL)
			{
				continue;
			}


			if (aTransform.mImage->mWidth > 254 || aTransform.mImage->mHeight > 254)
			{
				continue;
			}


			if (FindImage(aTransform.mImage) < 0)  // 如果存在贴图，且贴图的宽、高均不大于 254 像素，且相同的贴图未加入至图集图片数组中
			{
				AddImage(aTransform.mImage);  // 先将其加入数组中，后续再确定其位于图集中的位置
			}
		}
	}


	int aAtlasWidth, aAtlasHeight;
	ArrangeImages(aAtlasWidth, aAtlasHeight);


	for (int aTrackIndex = 0; aTrackIndex < theReanimDef->mTrackCount; aTrackIndex++)
	{
		ReanimatorTrack* aTrack = &theReanimDef->mTracks[aTrackIndex];

		for (int aKeyIndex = 0; aKeyIndex < aTrack->mTransformCount; aKeyIndex++)  // 遍历每一帧上的贴图
		{
			ReanimatorTransform& aTransform = aTrack->mTransforms[aKeyIndex];  // [1051] 原为 Image*& aImage，且没有 >= 1000 的判断。原版 4707CD cmp edx,3E8h / jl 跳过已编码的序号； 470809 mov [edi+20h],eax 经由帧变换写回

			if (aTransform.mImage == NULL || (int)aTransform.mImage < 1000)
			{
				continue;
			}


			if (aTransform.mImage->mWidth > 254 || aTransform.mImage->mHeight > 254)
			{
				continue;
			}


			int aImageIndex = FindImage(aTransform.mImage);
			TOD_ASSERT(aImageIndex >= 0);


			aTransform.mImage = (Image*)(aImageIndex + 1);  // ★ 将图片在数组中的序号作为 Image* 修改动画定义
		}
	}

	mMemoryImage = ReanimAtlasMakeBlankMemoryImage(aAtlasWidth, aAtlasHeight);

	Graphics aMemoryGraphics(mMemoryImage);

	for (int aImageIndex = 0; aImageIndex < mImageCount; aImageIndex++)
	{
		ReanimAtlasImage* aImage = &mImageArray[aImageIndex];
		aMemoryGraphics.DrawImage(aImage->mOriginalImage, aImage->mX, aImage->mY);  // 将原贴图绘制在图集上
	}

	FixPixelsOnAlphaEdgeForBlending(mMemoryImage);  // 将所有透明像素的颜色修正为其周围像素颜色的平均值


}

void ReanimAtlas::ReanimAtlasDispose()
{
	if (mMemoryImage)
	{
		delete mMemoryImage;
		mMemoryImage = NULL;
	}

	mImageCount = 0;
}

ReanimAtlasImage* ReanimAtlas::GetEncodedReanimAtlas(Image* theImage)
{
	if (theImage == NULL)  // [1051] 原为 if (theImage == NULL || (int)theImage > 1000) return NULL;。原版 DrawTrack 47267C cmp ebx,3E8h / jle：> 1000 的 return NULL 直落在比较之后（拆成两个 if）
	{
		return NULL;
	}

	if ((int)theImage > 1000)


		return NULL;



	int aAtlasIndex = (int)theImage - 1;
	TOD_ASSERT(aAtlasIndex >= 0 && aAtlasIndex < mImageCount);
	return &mImageArray[aAtlasIndex];
}

// ======== 档尾的说明 ========
// 正文的行大多照测试版的行号表排，有些地方没有空行可放说明：那些说明写在这里，按函数分段，
// 正文原处的行尾有记号。
//
// ---- ReanimAtlas::PickAtlasWidth ----
// [1051] 上游是 FloatRoundToInt(sqrt(totalArea))。原版开根号的结果先舍入成 float 一次、传给 FloatRoundToInt 时再存一次
//        （4703B3 fild [esp+0Ch] / call __CIsqrt / 4703BC fstp dword ptr [esp+0Ch] / fld / 4703C4 fstp dword ptr [esp+0Ch] / fldz / fld / fcom），
//        而且函数带 and esp,-8（470373）：推测是直接调用 math.h 里带 (double) 转型的内联函数 sqrtf（sqrt(float) 与 sqrtf 编出来相同，单档和整个建置都是：对照建置）。
//
// ---- ReanimAtlas::ArrangeImages ----
// 原为 PlaceAtlasImage(aImage, i, theAtlasWidth);（断言写在 PlaceAtlasImage 里）。测试版 46B710 的断言在 ArrangeImages 里
//        （TodAssertFailed 的行号 241、条件是空的，接在内联的放置之后 test al,al / je）。空的 if 在 1051 的建置里不留指令，
//        但下面 [edi+4]／[edi+0Ch] 三处载入的次序因此和原版 470612、470623、470641 相同。
//        逻辑不变（PlaceAtlasImage 只有这一个呼叫者）
