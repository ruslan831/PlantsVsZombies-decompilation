#include "Precompile.h"   
#include "TodList.h"
#include "TodDebug.h"
#include "../SexyAppFramework/SexyAppBase.h"  // 上游经由 TodCommon.h → ResourceManager.h 引入；ImageFont.h 要它的 StringStringMap（测试版 TodCommon.obj 列出 sexyappbase.h）；位置是推测的
#include "../SexyAppFramework/ImageFont.h"  // 上游写在 Graphics.h 之后；这里连同上一行排在 TodCommon.h 之前。1051 的 TodCommon 样板实体区里 vector<int>::~vector（5139C0）排在 ImageFont.h 的 map<char,int>、map<char,Rect> 的成员之后＝本档先看到 ImageFont.h 的类、后看到 Image.h 的 AnimInfo（它经由 TodCommon.h → LawnCommon.h → Graphics.h 进来）。这是能对上的最小改动，不是原版的次序（测试版的 TodCommon 单元没有开过 lawncommon.h）
#include "TodCommon.h"
#include "EffectSystem.h"  // 上游还引入 ../LawnApp.h；测试版 TodCommon.obj 的源文件清单里没有它，本档也没有用到它的东西
#include "../Resources.h"
#include "TodStringFile.h"
#include "../GameConstants.h"
#include "../SexyAppFramework/Font.h"
#include "../SexyAppFramework/Debug.h"
#include "../SexyAppFramework/DDImage.h"
#include "../SexyAppFramework/Graphics.h"
#include "../SexyAppFramework/PerfTimer.h"
#include "../SexyAppFramework/SexyMatrix.h"
#include "../SexyAppFramework/DDInterface.h"
#include "../SexyAppFramework/D3DInterface.h"
#include "../SexyAppFramework/ResourceManager.h"  // 上游由 TodCommon.h 引入（测试版 TodCommon.obj 列出 resourcemanager.h）；放在 ImageFont.h 之后：1051 TodCommon.obj 末尾 map<char,…> 的成员（5138B0、513920）在 ResourceManager 的 set／map／list 成员（5139F0 起）之前
SexyString TodGetCurrentLevelName()  //0x5114E0
{ return _S("Unknown Level"); }  // [1051] 原为 "Unknown level"  函数体并成一行：测试版的行号表里这个函数只有一行（17），下面两个也是（20、23）
bool TodAppCloseRequest()
{ return false; }

bool TodAppHasUsedCheatKeys()  //0x511510  // 说明见档尾（TodAppHasUsedCheatKeys）
{ return false; }

SexyString (*gGetCurrentLevelName)() = TodGetCurrentLevelName;	//[0x69E69C]  // 说明见档尾（三个函数指标）
bool (*gAppCloseRequest)() = TodAppCloseRequest;				//[0x69E6A0]
bool (*gAppHasUsedCheatKeys)() = TodAppHasUsedCheatKeys;			//[0x69E6A4]
int TodVsnprintf(char* theBuffer, int theSize, const char* theFormat, va_list theArgList)  // 说明见档尾（TodVsnprintf）
{
	int aCount;
	__try
	{
		aCount = _vsnprintf(theBuffer, theSize, theFormat, theArgList);
	}
	__except (EXCEPTION_EXECUTE_HANDLER)
	{
		TOD_ASSERT(, "bad format string");
	}

	if (aCount == -1)
	{
		theBuffer[theSize - 1] = '\0';
		aCount = theSize - 1;
	}
	return aCount;



}

int TodSnprintf(char* theBuffer, int size, const char* theFormat, ...)  // 名字照测试版 PDB：theSize→size
{
	va_list argList;
	va_start(argList, theFormat);
	int aCount = TodVsnprintf(theBuffer, size, theFormat, argList);
	va_end(argList);

	return aCount;
}

TodWeightedArray* TodPickArrayItemFromWeightedArray(TodWeightedArray* theArray, int theCount)  //0x511520
{
	// [1051] 上游在这里多了 if (theCount <= 0) return NULL; 原版没有
	int aTotalWeight = 0;
	for (int i = 0; i < theCount; i++)
	{
		aTotalWeight += theArray[i].mWeight;
	}

	TOD_ASSERT(aTotalWeight > 0);

	int aRandResult = Sexy::Rand(aTotalWeight);  // [1051] 原为 aTotalWeight = Rand(aTotalWeight) 之后逐项减权重、变负就回传，最后 return NULL。 原版是另用一个累计值和随机数比（511550 add esi,[edx]; cmp eax,esi; jl），走完循环没有 return（511560 pop esi; ret）

	int aWeight = 0;

	for (int i = 0; i < theCount; i++)
	{
		aWeight += theArray[i].mWeight;

		if (aRandResult < aWeight)
		{
			return &theArray[i];
		}
	}

	TOD_ASSERT();
}

// 上游排在 TodPickArrayItemFromWeightedArray 的前面；这里照测试版 TodCommon.cpp 的行号表排在后面
int TodPickFromWeightedArray(TodWeightedArray* theArray, int theCount)  // 说明见档尾（TodPickFromWeightedArray）
{
	TodWeightedArray* aItem = TodPickArrayItemFromWeightedArray(theArray, theCount);  // 原为 return TodPickArrayItemFromWeightedArray(theArray, theCount)->mItem; 一句。测试版 50AE10 的行号：95 call、96 读 mItem＝两句
	return aItem->mItem;
}

TodWeightedGridArray* TodPickFromWeightedGridArray(TodWeightedGridArray* theArray, int theCount)  //0x511570
{
	// [1051] 上游在这里多了 if (theCount <= 0) return NULL; 原版没有
	int aTotalWeight = 0;
	for (int i = 0; i < theCount; i++)
	{
		aTotalWeight += theArray[i].mWeight;
	}

	TOD_ASSERT(aTotalWeight > 0);

	int aRandResult = Sexy::Rand(aTotalWeight);  // [1051] 同上（5115A0 add esi,[edx]; cmp eax,esi; jl；走完循环 5115B0 pop esi; ret）

	int aWeight = 0;

	for (int i = 0; i < theCount; i++)
	{
		aWeight += theArray[i].mWeight;

		if (aRandResult < aWeight)
		{
			return &theArray[i];
		}
	}

	TOD_ASSERT();
}

int TodPickFromArray(const int* theArray, int theCount)
{
	TOD_ASSERT(theCount > 0);
	int aIndex = Sexy::Rand(theCount);  // 说明见档尾（TodPickFromArray）
	return theArray[aIndex];  // [1051] 原为 theCount > 0 ? theArray[Sexy::Rand(theCount)] : 0
}



//0x5115C0
float TodCalcSmoothWeight(float aWeight, float aLastPicked, float aSecondLastPicked)
{
	if (aWeight < 1E-6f)
	{
		return 0.0f;
	}



	float aExpectedLength1 = 1.0f / aWeight;								// aLastPicked 的期望值
	float aExpectedLength2 = aExpectedLength1 * 2.0f;						// aSecondLastPicked 的期望值
	float aAdvancedLength1 = aLastPicked + 1.0f - aExpectedLength1;			// 相较于 aLastPicked 的期望值，提前的轮数
	float aAdvancedLength2 = aSecondLastPicked + 1.0f - aExpectedLength2;	// 相较于 aSecondLastPicked 的期望值，提前的轮数
	float aFactor1 = 1.0f + aAdvancedLength1 / aExpectedLength1 * 2.0f;		// = aWeight * aLastPicked * 2 + aWeight * 2 - 1
	float aFactor2 = 1.0f + aAdvancedLength2 / aExpectedLength2 * 2.0f;		// = aSecondLastPicked * aWeight + aWeight - 1
	float aFactorFinal = ClampFloat(aFactor1 * 0.75f + aFactor2 * 0.25f, 0.01f, 100.0f);
	return aWeight * aFactorFinal;
}

int TodPickFromSmoothArray(TodSmoothArray* theArray, int theCount)  // 名字照测试版 PDB：aAccumulatedWeight→aAcculumatedWeight
{


	float aTotalWeight = 0.0f;
	for (int i = 0; i < theCount; i++)
	{
		aTotalWeight += theArray[i].mWeight;
	}

	TOD_ASSERT(aTotalWeight > 0.0f);




	float aNormalizeFactor = 1.0f / aTotalWeight;
	float aTotalAdjustedWeight = 0.0f;
	for (int j = 0; j < theCount; j++)
	{
		aTotalAdjustedWeight += TodCalcSmoothWeight(theArray[j].mWeight * aNormalizeFactor, theArray[j].mLastPicked, theArray[j].mSecondLastPicked);
	}

	TOD_ASSERT(aTotalAdjustedWeight > 0.0f);



	float aRandWeight = Rand(aTotalAdjustedWeight);
	float aAcculumatedWeight = 0.0f;
	int k;


	for (k = 0; k < theCount - 1; k++)
	{

		aAcculumatedWeight += TodCalcSmoothWeight(theArray[k].mWeight * aNormalizeFactor, theArray[k].mLastPicked, theArray[k].mSecondLastPicked);

		if (aRandWeight <= aAcculumatedWeight)
		{
			break;
		}
	}

	TodUpdateSmoothArrayPick(theArray, theCount, k);

	return theArray[k].mItem;
}

void TodUpdateSmoothArrayPick(TodSmoothArray* theArray, int theCount, int thePickIndex)  //0x5117F0
{
	for (int i = 0; i < theCount; i++)
	{

		if (theArray[i].mWeight > 0.0f)
		{
			theArray[i].mLastPicked += 1.0f;
			theArray[i].mSecondLastPicked += 1.0f;
		}
	}

	theArray[thePickIndex].mSecondLastPicked = theArray[thePickIndex].mLastPicked;
	theArray[thePickIndex].mLastPicked = 0.0f;
}

float TodCurveS(float theTime)  //0x5118C0
{
	return 3 * theTime * theTime - 2 * theTime * theTime * theTime;
}

// 以下三个，上游的 Quad、InvQuad 在 TodCurveS 之前，QuadS 在 TodCurveBounce 之后；测试版行号表在那两处没有空位，TodCurveS 与 TodCurveInvQuadS 之间空 24 行
float TodCurveQuad(float theTime)
{
	return theTime * theTime;
}

float TodCurveInvQuad(float theTime)
{
	return 2 * theTime - theTime * theTime;
}

float TodCurveQuadS(float theTime)
{
	if (theTime <= 0.5f)
	{
		return TodCurveQuad(theTime * 2.0f) * 0.5f;
	}
	return TodCurveInvQuad((theTime - 0.5f) * 2.0f) * 0.5f + 0.5f;
}

//0x5118F0
float TodCurveInvQuadS(float theTime)
{
	//float aVal = 2 * (theTime - theTime * theTime);
	if (theTime <= 0.5f)  //return theTime <= 0.5 ? aVal : 1 - aVal;
	{
		return TodCurveInvQuad(theTime * 2.0f) * 0.5f;
	}


	return TodCurveQuad((theTime - 0.5f) * 2.0f) * 0.5f + 0.5f;

}

// 以下八个上游在 TodCurveBounce 之后；测试版行号表在 TodCurveBounce 与 TodCurveEvaluate 之间没有空位，TodCurveInvQuadS 与 TodCurveBounce 之间空 64 行
float TodCurveCubic(float theTime)
{
	return theTime * theTime * theTime;
}

float TodCurveInvCubic(float theTime)
{
	return (theTime - 1.0f) * (theTime - 1.0f) * (theTime - 1.0f) + 1.0f;
}

float TodCurveCubicS(float theTime)
{
	if (theTime <= 0.5f)
	{
		return TodCurveCubic(theTime * 2.0f) * 0.5f;
	}
	return TodCurveInvCubic((theTime - 0.5f) * 2.0f) * 0.5f + 0.5f;
}

float TodCurvePoly(float theTime, float thePoly)
{
	return (float)pow(theTime, thePoly);
}

float TodCurveInvPoly(float theTime, float thePoly)
{
	return (float)pow(theTime - 1.0f, thePoly) + 1.0f;
}

float TodCurvePolyS(float theTime, float thePoly)
{
	if (theTime <= 0.5f)
	{
		return TodCurvePoly(theTime * 2.0f, thePoly) * 0.5f;
	}
	return TodCurveInvPoly((theTime - 0.5f) * 2.0f, thePoly) * 0.5f + 0.5f;
}

float TodCurveCircle(float theTime)
{
	if (theTime > 1 - 1E-6f)
	{
		return 1.0f;
	}
	return 1.0f - (float)sqrt(1.0f - theTime * theTime);
}

float TodCurveInvCircle(float theTime)
{
	if (theTime < 1E-06f)
	{
		return 0.0f;
	}
	return (float)sqrt(1.0f - (theTime - 1.0f) * (theTime - 1.0f));
}





//0x511970
float TodCurveBounce(float theTime)
{
	return 1 - fabs(1 - 2 * theTime);  // [1051] 原为 fabs(2 * theTime - 1)。原版是反向相减 fsubrp（0x511986），算的是 1 - 2t
}

float TodCurveEvaluate(float theTime, float thePositionStart, float thePositionEnd, TodCurves theCurve)  //0x5119B0
{
	float aWarpedTime;
	switch (theCurve)
	{
	case TodCurves::CURVE_CONSTANT:
		aWarpedTime = 0;
		break;

	case TodCurves::CURVE_LINEAR:
		aWarpedTime = theTime;
		break;

	case TodCurves::CURVE_EASE_IN:
		aWarpedTime = TodCurveQuad(theTime);
		break;

	case TodCurves::CURVE_EASE_OUT:
		aWarpedTime = TodCurveInvQuad(theTime);
		break;

	case TodCurves::CURVE_EASE_IN_OUT:
		aWarpedTime = TodCurveS(TodCurveS(theTime));
		break;

	case TodCurves::CURVE_EASE_IN_OUT_WEAK:
		aWarpedTime = TodCurveS(theTime);
		break;

	case TodCurves::CURVE_FAST_IN_OUT:
		aWarpedTime = TodCurveInvQuadS(TodCurveInvQuadS(theTime));
		break;

	case TodCurves::CURVE_FAST_IN_OUT_WEAK:
		aWarpedTime = TodCurveInvQuadS(theTime);
		break;

	case TodCurves::CURVE_BOUNCE:
		aWarpedTime = TodCurveBounce(theTime);
		break;

	case TodCurves::CURVE_BOUNCE_FAST_MIDDLE:
		aWarpedTime = TodCurveQuad(TodCurveBounce(theTime));
		break;

	case TodCurves::CURVE_BOUNCE_SLOW_MIDDLE:
		aWarpedTime = TodCurveInvQuad(TodCurveBounce(theTime));
		break;

	case TodCurves::CURVE_SIN_WAVE:
		aWarpedTime = sin(2 * PI * theTime);  // [1051] 这两行原为 sinf(...)。直接调用 sinf 时，这里编出来函数多出堆叠对齐（and esp,-8），原版没有
		break;

	case TodCurves::CURVE_EASE_SIN_WAVE:
		aWarpedTime = sin(2 * PI * TodCurveS(theTime));
		break;

	default:
		TOD_ASSERT();
		break;
	}
	return (double)((thePositionEnd - thePositionStart) * aWarpedTime) + thePositionStart;  // [1051] 乘积上的 (double) 是照原版的机器码推出来的：独立编出来和不加时完全相同，但内联进“终点小于起点”的常数调用端时原版是 fmul [-0.2]; fadd [0.25]（Zombie::UpdateZamboni 52A81E），不加转型会变成 fmul [0.2]; fsubr [0.25]
}

float TodCurveEvaluateClamped(float theTime, float thePositionStart, float thePositionEnd, TodCurves theCurve)  //0x511B30
{
	if (theTime <= 0.0f)
	{
		return thePositionStart;
	}
	if (theTime >= 1.0f)
	{
		if (theCurve == TodCurves::CURVE_BOUNCE ||
			theCurve == TodCurves::CURVE_BOUNCE_SLOW_MIDDLE ||
			theCurve == TodCurves::CURVE_BOUNCE_FAST_MIDDLE ||
			theCurve == TodCurves::CURVE_SIN_WAVE ||
			theCurve == TodCurves::CURVE_EASE_SIN_WAVE)
		{
			return thePositionStart;
		}
		else
		{
			return thePositionEnd;
		}
	}


	return TodCurveEvaluate(theTime, thePositionStart, thePositionEnd, theCurve);

}



//0x511BA0
float TodAnimateCurveFloatTime(float theTimeStart, float theTimeEnd, float theTimeAge, float thePositionStart, float thePositionEnd, TodCurves theCurve)
{
	float aWarpedAge = (float)(theTimeAge - theTimeStart) / (float)(theTimeEnd - theTimeStart);  // [1051] 两个 (float) 是新加的：原版两个差各自先舍入成 float（511BC1 fstp/fld、511BD1 fstp）再相除
	return TodCurveEvaluateClamped(aWarpedAge, thePositionStart, thePositionEnd, theCurve);
}

//0x511BF0
float TodAnimateCurveFloat(int theTimeStart, int theTimeEnd, int theTimeAge, float thePositionStart, float thePositionEnd, TodCurves theCurve)
{
	//return TodAnimateCurveFloatTime(theTimeStart, theTimeEnd, theTimeAge, thePositionStart, thePositionEnd, theCurve);

	float aWarpedAge = (theTimeAge - theTimeStart) / (float)(theTimeEnd - theTimeStart);
	return TodCurveEvaluateClamped(aWarpedAge, thePositionStart, thePositionEnd, theCurve);
}

int TodAnimateCurve(int theTimeStart, int theTimeEnd, int theTimeAge, int thePositionStart, int thePositionEnd, TodCurves theCurve)  //0x511C40
{
	return FloatRoundToInt(TodAnimateCurveFloat(theTimeStart, theTimeEnd, theTimeAge, thePositionStart, thePositionEnd, theCurve));
}

float RandRangeFloat(float theMin, float theMax)  //0x511CB0
{
	TOD_ASSERT(theMin <= theMax);
	return Rand(theMax - theMin) + theMin;
}

int RandRangeInt(int theMin, int theMax)  // 上游写在 RandRangeFloat 之前；这里照测试版 TodCommon.cpp 的行号表：TodAnimateCurve 第 435～436 行、RandRangeFloat 第 440～443 行、RandRangeInt 第 446～449 行、TodDrawString 第 452～470 行。原版没有 RandRangeInt 的本体（全部内联）
{
	TOD_ASSERT(theMin <= theMax);
	return Rand(theMax - theMin + 1) + theMin;
}

void TodDrawString(Graphics* g, const SexyString& theText, int thePosX, int thePosY, Font* theFont, Color theColor, DrawStringJustification theJustification)  //0x511CE0  // 名字照测试版 PDB：aFinalString→aFinalText
{
	SexyString aFinalText = TodStringTranslate(theText);  // [1051] theColor 原为 const Color&。原版是传值：511D4C lea ecx,[esp+4Ch]（取参数在堆栈上的位置交给 DrawString）， 呼叫端把 16 字节拷贝到堆栈上（Board::DrawZenButtons 41873A sub esp,8 / mov eax,esp / mov [eax],ecx … mov [eax+0Ch],edx， 来源是 Color::White 72289Ch～7228A8h）


	int aPosX = thePosX;  // 说明见档尾（TodDrawString：由内联处的机器码决定的四点）
	int aPosY = thePosY;
	if (theJustification == DrawStringJustification::DS_ALIGN_RIGHT || theJustification == DrawStringJustification::DS_ALIGN_RIGHT_VERTICAL_MIDDLE)
	{
		int aWidth = theFont->StringWidth(aFinalText);
		aPosX -= aWidth;
	}
	else if (theJustification == DrawStringJustification::DS_ALIGN_CENTER || theJustification == DrawStringJustification::DS_ALIGN_CENTER_VERTICAL_MIDDLE)
	{
		int aWidth = theFont->StringWidth(aFinalText);
		aPosX -= aWidth / 2;
	}

	theFont->DrawString(g, aPosX, aPosY, aFinalText, theColor, g->mClipRect);
}

void TodDrawImageCelScaled(Graphics* g, Image* theImageStrip, int thePosX, int thePosY, int theCelCol, int theCelRow, float theScaleX, float theScaleY)  //0x511D90
{
	TOD_ASSERT(theCelCol >= 0 && theCelCol < theImageStrip->mNumCols);

	TOD_ASSERT(theCelRow >= 0 && theCelRow < theImageStrip->mNumRows);

	int aCelWidth = theImageStrip->GetCelWidth();
	int aCelHeight = theImageStrip->GetCelHeight();
	Rect aSrcRect(aCelWidth * theCelCol, aCelHeight * theCelRow, aCelWidth, aCelHeight);

	Rect aDestRect(thePosX, thePosY, FloatRoundToInt(aCelWidth * theScaleX), FloatRoundToInt(aCelHeight * theScaleY));
	g->DrawImage(theImageStrip, aDestRect, aSrcRect);  // [1051] 原为 (theImageStrip, aSrcRect, aDestRect)，目的／来源矩形写反了
}

// 测试版全域符号流有 POOL_SIZE（const int，4096）
static const int POOL_SIZE = 4096;
static RenderCommand gRenderCommandPool[POOL_SIZE];
static RenderCommand* gRenderTail[256];
static RenderCommand* gRenderHead[256];

//0x511E50
void TodDrawStringMatrix(Graphics* g, Font* theFont, const SexyMatrix3& theMatrix, const SexyString& theString, const Color& theColor)
{
	SexyString aFinalString = TodStringTranslate(theString);

	for (int i = 0; i < LENGTH(gRenderTail); i++)
		gRenderTail[i] = NULL;
	for (int i = 0; i < LENGTH(gRenderHead); i++)
		gRenderHead[i] = NULL;
	ImageFont* aFont = (ImageFont*)theFont;
	if (!aFont->mFontData->mInitialized)
		return;

	aFont->Prepare();
	int aCurXPos = 0;
	int aCurPoolIdx = 0;
	// [1051] 原为 aCharNum < (int)aFinalString.size() 与 aCharNum < (int)aFinalString.size() - 1（有号比较）。原版 511EDE jbe、511F20 jae、51243C jb 是无号比较
	for (int aCharNum = 0; aCharNum < aFinalString.size(); aCharNum++)
	{
		SexyChar aChar = aFont->GetMappedChar(aFinalString[aCharNum]);
		SexyChar aNextChar = '\0';
		if (aCharNum < aFinalString.size() - 1)
		{
			aNextChar = aFont->GetMappedChar(aFinalString[aCharNum + 1]);
		}

		int aMaxXPos = aCurXPos;
		for (ActiveFontLayerList::iterator aKernItr = aFont->mActiveLayerList.begin(); aKernItr != aFont->mActiveLayerList.end(); aKernItr++)
		{
			// [1051] 原为 FontLayer* aLayer = aKernItr->mBaseFontLayer，之后经 aLayer、aKernItr 读取。原版 511F93 只检查一次迭代器，之后经节点指针 ebx 读，[ebx+0Ch] 在 511FAD、51229B、512377 等处重读
			ActiveFontLayer* anActiveFontLayer = &*aKernItr;
			CharData* aCharData = anActiveFontLayer->mBaseFontLayer->GetCharData(aChar);
			double aScale = aFont->mScale;
			int aLayerPointSize = anActiveFontLayer->mBaseFontLayer->mPointSize;
			if (aLayerPointSize)
			{
				aScale *= (float)aFont->mPointSize / aLayerPointSize;  // [1051] 原为两个 int 相除；原版是浮点相除
			}

			int anImageX, anImageY, aCharWidth, aSpacing;
			if (aScale == 1.0f)
			{
				anImageX = aCharData->mOffset.mX + anActiveFontLayer->mBaseFontLayer->mOffset.mX + aCurXPos;
				anImageY = aCharData->mOffset.mY + anActiveFontLayer->mBaseFontLayer->mOffset.mY - anActiveFontLayer->mBaseFontLayer->mAscent;
				aCharWidth = aCharData->mWidth;

				// [1051] 原为 if (aNextChar == '\0') aSpacing = 0; else ...。原版 512018、5120F8 两支都 je 到同一个 aSpacing = 0（51215C）
				if (aNextChar != '\0')
				{
					aSpacing = anActiveFontLayer->mBaseFontLayer->mSpacing;

					//aSpacing += aCharData->mKerningOffsets[aNextChar];
					CharIntMap::iterator anItr = aCharData->mKerningOffsets.find(aNextChar);
					if (anItr != aCharData->mKerningOffsets.end())
					{
						aSpacing += anItr->second;
					}
				}
				else
				{
					aSpacing = 0;
				}
			}
			else
			{
				// [1051] 原为 aCurXPos + floor(...) 与 -floor(...)（浮点相加/取负后再取整）。原版 5120A0～5120AC、5120D0～5120E0 先 floor 再 ftol，之后整数相加/neg
				anImageX = aCurXPos + (int)floor((aCharData->mOffset.mX + anActiveFontLayer->mBaseFontLayer->mOffset.mX) * aScale);
				anImageY = -(int)floor((anActiveFontLayer->mBaseFontLayer->mAscent - anActiveFontLayer->mBaseFontLayer->mOffset.mY - aCharData->mOffset.mY) * aScale);
				aCharWidth = aCharData->mWidth * aScale;

				if (aNextChar != '\0')
				{
					aSpacing = anActiveFontLayer->mBaseFontLayer->mSpacing;

					//aSpacing += aCharData->mKerningOffsets[aNextChar] * aScale;
					CharIntMap::iterator anItr = aCharData->mKerningOffsets.find(aNextChar);
					if (anItr != aCharData->mKerningOffsets.end())
					{
						aSpacing += (int)(anItr->second * aScale);  // [1051] 原为 aSpacing += anItr->second * aScale。原版 51214A～512156 先乘再 ftol，之后整数相加
					}
				}
				else
				{
					aSpacing = 0;
				}
			}

			Color aColor;
			aColor.mRed = min(anActiveFontLayer->mBaseFontLayer->mColorAdd.mRed + theColor.mRed * anActiveFontLayer->mBaseFontLayer->mColorMult.mRed / 255, 255);
			aColor.mGreen = min(anActiveFontLayer->mBaseFontLayer->mColorAdd.mGreen + theColor.mGreen * anActiveFontLayer->mBaseFontLayer->mColorMult.mGreen / 255, 255);
			aColor.mBlue = min(anActiveFontLayer->mBaseFontLayer->mColorAdd.mBlue + theColor.mBlue * anActiveFontLayer->mBaseFontLayer->mColorMult.mBlue / 255, 255);
			aColor.mAlpha = min(anActiveFontLayer->mBaseFontLayer->mColorAdd.mAlpha + theColor.mAlpha * anActiveFontLayer->mBaseFontLayer->mColorMult.mAlpha / 255, 255);
			int anOrder = aCharData->mOrder + anActiveFontLayer->mBaseFontLayer->mBaseOrder;

			if (aCurPoolIdx >= POOL_SIZE)
				break;

			RenderCommand* aRenderCommand = &gRenderCommandPool[aCurPoolIdx++];
			aRenderCommand->mImage = anActiveFontLayer->mScaledImage;
			aRenderCommand->mColor = aColor;
			aRenderCommand->mDest[0] = anImageX;
			aRenderCommand->mDest[1] = anImageY;
			// [1051] 原为 mScaledCharImageRects.find(aChar)->second.mX 等四句。原版 512337、512348、51235A、51236C 连续四次调用 map::operator[]（513920，找不到键时插入默认值）
			aRenderCommand->mSrc[0] = anActiveFontLayer->mScaledCharImageRects[aChar].mX;
			aRenderCommand->mSrc[1] = anActiveFontLayer->mScaledCharImageRects[aChar].mY;
			aRenderCommand->mSrc[2] = anActiveFontLayer->mScaledCharImageRects[aChar].mWidth;
			aRenderCommand->mSrc[3] = anActiveFontLayer->mScaledCharImageRects[aChar].mHeight;
			aRenderCommand->mMode = anActiveFontLayer->mBaseFontLayer->mDrawMode;
			aRenderCommand->mUseAlphaCorrection = anActiveFontLayer->mBaseFontLayer->mUseAlphaCorrection;
			aRenderCommand->mNext = NULL;

			int anOrderIdx = min(max(anOrder + 128, 0), 255);
			// [1051] 原为 if (gRenderTail[anOrderIdx]) { ...->mNext = ... } else { gRenderHead... }。原版 5123CD jne 跳到 mNext 那一支，顺序执行的是 gRenderHead 那一支
			if (gRenderTail[anOrderIdx] == NULL)
			{
				gRenderHead[anOrderIdx] = aRenderCommand;
				gRenderTail[anOrderIdx] = aRenderCommand;
			}
			else
			{
				gRenderTail[anOrderIdx]->mNext = aRenderCommand;
				gRenderTail[anOrderIdx] = aRenderCommand;
			}

			//aCurXPos += aSpacing + aCharWidth;
			//if (aCurXPos > aMaxXPos)
			//{
			//	aMaxXPos = aCurXPos;
			//}
			// [1051] 原为 if (aMaxXPos < aCurXPos + aSpacing + aCharWidth) aMaxXPos = aCurXPos + aSpacing + aCharWidth。原版 5123E5～5123F2 先算 aSpacing + aCharWidth 再加 aCurXPos，与 aMaxXPos 比较（jle）
			int aLayerXPos = aCurXPos;
			aLayerXPos += aSpacing + aCharWidth;
			if (aLayerXPos > aMaxXPos)
			{
				aMaxXPos = aLayerXPos;
			}
		}

		aCurXPos = aMaxXPos;
	}

	for (int aPoolIdx = 0; aPoolIdx < 256; aPoolIdx++)
	{
		RenderCommand* aRenderCommand = gRenderHead[aPoolIdx];

		while (aRenderCommand)
		{
			int aDrawMode = g->mDrawMode;  // [1051] 原为 g->GetDrawMode()（框架 /Ob1，编成 call）。原版 51246D mov ebx,[esi+44h] 直接读成员
			if (aRenderCommand->mMode != -1)
			{
				aDrawMode = aRenderCommand->mMode;
			}

			if (aRenderCommand->mImage)
			{
				float aPosX = aRenderCommand->mDest[0];
				float aPosY = aRenderCommand->mDest[1];
				Rect aSrcRect(aRenderCommand->mSrc[0], aRenderCommand->mSrc[1], aRenderCommand->mSrc[2], aRenderCommand->mSrc[3]);
				SexyMatrix3 aTransform;  // [1051] 原为 SexyTransform2D aTransform（框架 /Ob1，编成调用构造函数）。原版 5124A1 直接调用 LoadIdentity（5A3600）
				aTransform.LoadIdentity();
				// [1051] 原为 float aPosX = aSrcRect.mWidth * 0.5f + mDest[0]（Y 同；运算元对调编出来一样）。原版 5124A6 先 fild [edi+4]（mDest[0]）
				//        再 fild 宽度 / fld 0.5 / fmul / fxch / faddp，5124D8 fild [edi+8] / fild 高度 / fmulp / faddp：先存位置、再加半个宽高
				//        （单档实验与原版逐条相同）。都是同一个加法与乘法，结果相同
				aPosX += aSrcRect.mWidth * 0.5f;
				aPosY += aSrcRect.mHeight * 0.5f;
				SexyMatrix3Translation(aTransform, aPosX, aPosY);
				SexyMatrix3Multiply(aTransform, theMatrix, aTransform);
				TodBltMatrix(g, aRenderCommand->mImage, aTransform, g->mClipRect, aRenderCommand->mColor, aDrawMode, aSrcRect);
			}
			
			aRenderCommand = aRenderCommand->mNext;
		}
	}
}
void TodDrawImageCelF(Graphics* g, Image* theImageStrip, float thePosX, float thePosY, int theCelCol, int theCelRow)  //0x512570  // 名字照测试版 PDB：theSrcRect→aSrcRect
{
	TOD_ASSERT(theCelCol >= 0 && theCelCol < theImageStrip->mNumCols);
	TOD_ASSERT(theCelRow >= 0 && theCelRow < theImageStrip->mNumRows);

	int aCelWidth = theImageStrip->GetCelWidth();
	int aCelHeight = theImageStrip->GetCelHeight();
	Rect aSrcRect(aCelWidth * theCelCol, aCelHeight * theCelRow, aCelWidth, aCelHeight);


	g->DrawImageF(theImageStrip, thePosX, thePosY, aSrcRect);
}

void TodScaleTransformMatrix(SexyMatrix3& m, float x, float y, float theScaleX, float theScaleY)
{
	m.m00 = theScaleX;
	m.m10 = 0.0f;
	m.m20 = 0.0f;
	m.m01 = 0.0f;
	m.m11 = theScaleY;
	m.m21 = 0.0f;
	m.m02 = x;
	m.m12 = y;
	m.m22 = 1.0f;
}

void TodScaleRotateTransformMatrix(SexyMatrix3& m, float x, float y, float rad, float theScaleX, float theScaleY)  //0x5125D0  // 名字照测试版 PDB：cosRot、sinRot
{
	float sinRot = -sin(rad);  // 说明见档尾（TodScaleRotateTransformMatrix）
	float cosRot = cos(rad);

	m.m00 = cosRot * theScaleX;
	m.m10 = sinRot * theScaleX;
	m.m20 = 0.0f;
	m.m01 = -sinRot * theScaleY;
	m.m11 = cosRot * theScaleY;
	m.m21 = 0.0f;
	m.m02 = x;
	m.m12 = y;
	m.m22 = 1.0f;
}



//0x512650
void TodBltMatrix(Graphics* g, Image* theImage, const SexyMatrix3& theTransform, const Rect& theClipRect, const Color& theColor, int theDrawMode, const Rect& theSrcRect)
{
	float aOffsetX = 0.0f;
	float aOffsetY = 0.0f;

	if (gSexyAppBase->Is3DAccelerated())
	{
		// [1051] 原为 aOffsetX -= 0.5f; aOffsetY -= 0.5f;（编出来是执行时算 0 - 0.5：fldz / fsub qword ptr [0.5]）。
		aOffsetX = -0.5f;  //        原版直接存常数 -0.5f：512673 fld dword ptr [6799A8h] / 512679 fst dword ptr [esp+0Ch] / 51267D fstp dword ptr [esp+8]。结果相同。
		aOffsetY = -0.5f;
	}
	else
	{
		if (theDrawMode == Graphics::DRAWMODE_ADDITIVE)
		{
			gTodTriangleDrawAdditive = true;
		}
	}

	TodSandImageIfNeeded(theImage);

	if (theClipRect.mX == 0 && theClipRect.mY == 0 && theClipRect.mWidth == BOARD_WIDTH && theClipRect.mHeight == BOARD_HEIGHT)
	{
		if (DDImage::Check3D(g->mDestImage))
		{
			DDImage* aDDImage = (DDImage*)g->mDestImage;  // [1051] 原为 mDrawn 赋值之后才读 g->mDestImage。原版 5126E5 先读 [esi+4]、5126F5 才存 mDrawn、51270A 再读 mDDInterface：先存局部变量
			theImage->mDrawn = true;
			D3DInterface* aInterface = aDDImage->mDDInterface->mD3DInterface;
			aInterface->BltTransformed(theImage, NULL, theColor, theDrawMode, theSrcRect, theTransform, g->mLinearBlend, aOffsetX, aOffsetY, true);
		}
		else
		{
			Rect aBufFixClipRect(0, 0, BOARD_WIDTH + 1, BOARD_HEIGHT + 1);

			g->mDestImage->BltMatrix(theImage, aOffsetX, aOffsetY, theTransform, aBufFixClipRect, theColor, theDrawMode, theSrcRect, g->mLinearBlend);
		}
	}
	else
	{
		g->mDestImage->BltMatrix(theImage, aOffsetX, aOffsetY, theTransform, theClipRect, theColor, theDrawMode, theSrcRect, g->mLinearBlend);
	}


	gTodTriangleDrawAdditive = false;
}

void TodDrawImageCelCenterScaledF(Graphics* g, Image* theImageStrip, float thePosX, float thePosY, int theCelCol, float theScaleX, float theScaleY)  //0x5127C0
{
	TOD_ASSERT(theCelCol >= 0 && theCelCol < theImageStrip->mNumCols);

	int aCelWidth = theImageStrip->GetCelWidth();
	int aCelHeight = theImageStrip->GetCelHeight();
	Rect aSrcRect(aCelWidth * theCelCol, 0, aCelWidth, aCelHeight);
	// [1051] 上游在这里多了“缩放恰为 1 时改走 g->DrawImageF 并返回”的捷径；原版四个函数都没有，一律组矩阵后走 TodBltMatrix

	float aTransX = aCelWidth * 0.5f + thePosX + g->mTransX;
	float aTransY = aCelHeight * 0.5f + thePosY + g->mTransY;

	SexyMatrix3 aTransform;
	TodScaleTransformMatrix(aTransform, aTransX, aTransY, theScaleX, theScaleY);  // 原为逐句写九个元素（m00 = theScaleX、m10 = m20 = m01 = 0、m11 = theScaleY、m21 = 0、m02 = aTransX、m12 = aTransY、m22 = 1），与 TodScaleTransformMatrix 的九句相同、次序相同；测试版的行号表这里只有三行

	const Color& aColor = g->mColorizeImages ? g->mColor : Color::White;

	TodBltMatrix(g, theImageStrip, aTransform, g->mClipRect, aColor, g->mDrawMode, aSrcRect);
}

void TodDrawImageCelScaledF(Graphics* g, Image* theImageStrip, float thePosX, float thePosY, int theCelCol, int theCelRow, float theScaleX, float theScaleY)  //0x512880
{
	TOD_ASSERT(theCelCol >= 0 && theCelCol < theImageStrip->mNumCols);

	int aCelWidth = theImageStrip->GetCelWidth();
	int aCelHeight = theImageStrip->GetCelHeight();
	Rect aSrcRect(aCelWidth * theCelCol, aCelHeight * theCelRow, aCelWidth, aCelHeight);  // [1051] 来源矩形的 Y 原为固定 0（忽略 theCelRow）
	// [1051] 上游在这里多了“缩放恰为 1 时改走 g->DrawImageF 并返回”的捷径；原版没有

	float aTransX = aCelWidth * 0.5f * theScaleX + thePosX + g->mTransX;
	float aTransY = aCelHeight * 0.5f * theScaleY + thePosY + g->mTransY;

	SexyMatrix3 aTransform;
	TodScaleTransformMatrix(aTransform, aTransX, aTransY, theScaleX, theScaleY);  // 同 TodDrawImageCelCenterScaledF：原为逐句写九个元素

	const Color& aColor = g->mColorizeImages ? g->mColor : Color::White;

	TodBltMatrix(g, theImageStrip, aTransform, g->mClipRect, aColor, g->mDrawMode, aSrcRect);
}

void TodDrawImageScaledF(Graphics* g, Image* theImage, float thePosX, float thePosY, float theScaleX, float theScaleY)  //0x512950
{
	// [1051] 上游在这里多了“缩放恰为 1 时改走 g->DrawImageF 并返回”的捷径；原版没有
	Rect aSrcRect(0, 0, theImage->mWidth, theImage->mHeight);
	float aTransX = theImage->mWidth * 0.5f * theScaleX + thePosX + g->mTransX;
	float aTransY = theImage->mHeight * 0.5f * theScaleY + thePosY + g->mTransY;

	SexyMatrix3 aTransform;
	TodScaleTransformMatrix(aTransform, aTransX, aTransY, theScaleX, theScaleY);  // 同 TodDrawImageCelCenterScaledF：原为逐句写九个元素

	const Color& aColor = g->mColorizeImages ? g->mColor : Color::White;

	TodBltMatrix(g, theImage, aTransform, g->mClipRect, aColor, g->mDrawMode, aSrcRect);
}

void TodDrawImageCenterScaledF(Graphics* g, Image* theImage, float thePosX, float thePosY, float theScaleX, float theScaleY)  //0x512A10
{
	// [1051] 上游在这里多了“缩放恰为 1 时改走 g->DrawImageF 并返回”的捷径；原版没有
	Rect aSrcRect(0, 0, theImage->mWidth, theImage->mHeight);
	float aTransX = theImage->mWidth * 0.5f + thePosX + g->mTransX;
	float aTransY = theImage->mHeight * 0.5f + thePosY + g->mTransY;

	SexyMatrix3 aTransform;
	TodScaleTransformMatrix(aTransform, aTransX, aTransY, theScaleX, theScaleY);  // 同 TodDrawImageCelCenterScaledF：原为逐句写九个元素

	const Color& aColor = g->mColorizeImages ? g->mColor : Color::White;

	TodBltMatrix(g, theImage, aTransform, g->mClipRect, aColor, g->mDrawMode, aSrcRect);
}

//0x512AC0
static unsigned long AverageNearByPixels(MemoryImage* theImage, unsigned long* thePixel, int x, int y)  // 加 static：测试版 50B2D0 是 TodCommon.obj 的 static 函数
{
	int aRed = 0;
	int aGreen = 0;
	int aBlue = 0;
	int aBitsCount = 0;

	for (int i = -1; i <= 1; i++)  // 依次循环上方、当前、下方的一行
	{
		if (i == 0)  // 排除当前行
		{
			continue;
		}

		for (int j = -1; j <= 1; j++)  // 依次循环左方、当前、右方的一列
		{
			if ((x != 0 || j != -1) && (x != theImage->mWidth - 1 || j != 1) && (y != 0 || i != -1) && (y != theImage->mHeight - 1 || i != 1))
			{
				unsigned long aPixel = *(thePixel + i * theImage->mWidth + j);
				if (aPixel & 0xFF000000UL)  // 如果不是透明像素
				{
					aRed += (aPixel >> 16) & 0x000000FFUL;
					aGreen += (aPixel >> 8) & 0x000000FFUL;
					aBlue += aPixel & 0x000000FFUL;
					aBitsCount++;
				}
			}
		}
	}

	if (aBitsCount == 0)
		return 0;

	// [1051] 原为 aRed /= aBitsCount; aRed = min(aRed, 255);（三个分量都是）。原版拿商去比、再存进变量：
	//        512C10 cdq / idiv esi / 512C13 cmp eax,0FFh / mov ebx,eax / jl / mov ebx,0FFh（另外两个分量 512C26、512C3B 相同）。结果相同。
	aRed = min(aRed / aBitsCount, 255);
	aGreen = min(aGreen / aBitsCount, 255);
	aBlue = min(aBlue / aBitsCount, 255);
	return (aRed << 16) | (aGreen << 8) | (aBlue);
}





















//0x512C60
void FixPixelsOnAlphaEdgeForBlending(Image* theImage)
{
	MemoryImage* aImage = (MemoryImage*)theImage;





	if (aImage->mBits == NULL)
		return;





	aImage->CommitBits();  // 分析 mHasTrans 和 mHasAlpha

	if (!aImage->mHasTrans)
		return;




	PerfTimer aTimer;
	aTimer.Start();

	unsigned long* aBitsPtr = aImage->mBits;

	for (int y = 0; y < theImage->mHeight; y++)
	{
		for (int x = 0; x < theImage->mWidth; x++)
		{
			unsigned long* aPixel = aBitsPtr;  // [1051] 原为先判断、调用，循环最后才 aBitsPtr++。原版先取出指针、再前进，然后才测试： 512CA2 mov esi,ebp / 512CA4 add ebp,4 / 512CA7 test dword ptr [esi],0FF000000h / … / 512CB8 mov dword ptr [esi],eax。结果相同。
			aBitsPtr++;

			if ((*aPixel & 0xFF000000UL) == 0)  // 如果像素的不透明度为 0
			{





				*aPixel = AverageNearByPixels(aImage, aPixel, x, y);  // 计算该点周围非透明像素的平均颜色
			}
		}
	}
	aImage->mBitsChangedCount++;

	int aDuration = max((int)aTimer.GetDuration(), 0);  // [1051] 先转 int 再比较（0x512CDD、0x51320A）
	if (aDuration > 20)
	{
		TodTraceAndLog("LOADING:Long sanding '%s' %d ms on %s", theImage->mFilePath.c_str(), aDuration, gGetCurrentLevelName().c_str());
	}
}
void SexyMatrix3Transpose(const SexyMatrix3& m, SexyMatrix3 &r)
{
	SexyMatrix3 temp;
	temp.m00 = m.m00;
	temp.m01 = m.m10;
	temp.m02 = m.m20;
	temp.m10 = m.m01;
	temp.m11 = m.m11;
	temp.m12 = m.m21;
	temp.m20 = m.m02;
	temp.m21 = m.m12;
	temp.m22 = m.m22;
	
	for (int i = 0; i < 3; i++)
	{
		for (int j = 0; j < 3; j++)
		{
			r.m[i][j] = temp.m[i][j];
		}
	}
}
// 成段的空行让程序落在测试版 0.9.9.1029 的行号上（断言的行号是测试版机器码的一部分）。没有对上的有：档头三个小函数与 TodVsnprintf 的“{”（行号大 3～4）、gRenderCommandPool（小 2）、TodDrawImageCelScaled 的最后一句（小 1）、SexyMatrix3Inverse（大 4）、AverageNearByPixels；机器码不同的 TodLoadNextResource、TodDrawStringMatrix 只对上一部分。说明因此写在行尾，长的写在档尾。四个 TodDrawImage…ScaledF 的矩阵上游逐句写成九行，这里呼叫 TodScaleTransformMatrix（测试版这里只有三行）。增删行数不影响 1051。
void SexyMatrix3Inverse(const SexyMatrix3& m, SexyMatrix3 &r)  //0x512D00
{
	float aDet = (m.m22 * m.m11 - m.m21 * m.m12) * m.m00- (m.m22 * m.m10 - m.m20 * m.m12) * m.m01 + (m.m21 * m.m10 - m.m20 * m.m11) * m.m02;
	float aInvDet = 1.0f / aDet;

	SexyMatrix3 temp;

	temp.m00 = (m.m22 * m.m11 - m.m21 * m.m12) * aInvDet;
	temp.m01 = (m.m02 * m.m21 - m.m22 * m.m01) * aInvDet;
	temp.m02 = (m.m12 * m.m01 - m.m02 * m.m11) * aInvDet;
	temp.m10 = (m.m20 * m.m12 - m.m22 * m.m10) * aInvDet;
	temp.m11 = (m.m00 * m.m22 - m.m02 * m.m20) * aInvDet;
	temp.m12 = (m.m02 * m.m10 - m.m12 * m.m00) * aInvDet;
	temp.m20 = (m.m21 * m.m10 - m.m20 * m.m11) * aInvDet;
	temp.m21 = (m.m20 * m.m01 - m.m21 * m.m00) * aInvDet;
	temp.m22 = (m.m00 * m.m11 - m.m10 * m.m01) * aInvDet;

	r = temp;  // [1051] 原为两层循环逐个元素拷贝。原版是整个结构一次拷贝（512E10 rep movsd）
}
void SexyMatrix3ExtractScale(const SexyMatrix3& m, float& theScaleX, float& theScaleY)  // 上游在 TodScaleRotateTransformMatrix 之后（测试版行号表在那里只空 5 行）；测试版 SexyMatrix3Inverse 与 SexyMatrix3Translation 之间空 25 行（981～1005），放得下这个 21 行的定义
{
	float kx = atan2(m.m00, m.m10);
	if (abs(kx) < PI / 4 || abs(kx) > 4 * PI / 3)
	{
		theScaleX = m.m10 / cos(kx);
	}
	else
	{
		theScaleX = m.m00 / sin(kx);
	}
	float ky = atan2(m.m11, m.m01);
	if (abs(ky) < PI / 4 || abs(ky) > 4 * PI / 3)
	{
		theScaleY = m.m01 / cos(ky);
	}
	else
	{
		theScaleY = m.m11 / sin(ky);
	}
}
void SexyMatrix3Translation(SexyMatrix3& m, float x, float y)  // 上游在 TodDrawImageCelF 之后；测试版行号表里它在 SexyMatrix3Inverse（及空出来的 25 行）之后、SexyMatrix3Multiply 之前
{
	m.m02 += x;
	m.m12 += y;
}

void SexyMatrix3Multiply(SexyMatrix3& m, const SexyMatrix3& l, const SexyMatrix3& r)  //0x512E20
{
	SexyMatrix3 temp;  //SexyMatrix3 temp = l * r;

	temp.m00 = l.m00 * r.m00 + l.m01 * r.m10 + l.m02 * r.m20;
	temp.m01 = l.m00 * r.m01 + l.m01 * r.m11 + l.m02 * r.m21;
	temp.m02 = l.m00 * r.m02 + l.m01 * r.m12 + l.m02 * r.m22;
	temp.m10 = l.m10 * r.m00 + l.m11 * r.m10 + l.m12 * r.m20;
	temp.m11 = l.m10 * r.m01 + l.m11 * r.m11 + l.m12 * r.m21;
	temp.m12 = l.m10 * r.m02 + l.m11 * r.m12 + l.m12 * r.m22;
	temp.m20 = l.m20 * r.m00 + l.m21 * r.m10 + l.m22 * r.m20;
	temp.m21 = l.m20 * r.m01 + l.m21 * r.m11 + l.m22 * r.m21;
	temp.m22 = l.m20 * r.m02 + l.m21 * r.m12 + l.m22 * r.m22;

	m = temp;  // [1051] 原为两层循环逐个元素拷贝。原版是整个结构一次拷贝（512F05 mov ecx,9; …; rep movsd）
}

Color GetFlashingColor(int theCounter, int theFlashTime)  //0x512F20
{
	int aTimeAge = theCounter % theFlashTime;
	int aTimeInf = theFlashTime / 2;
	int aGrayness = ClampInt(55 + 200 * abs(aTimeInf - aTimeAge)/ aTimeInf, 0, 255);  //int aTimeDel = abs(aTimeInf - aTimeAge) / aTimeInf;
	return Color(aGrayness, aGrayness, aGrayness, 255);
}

Color ColorAdd(const Color& theColor1, const Color& theColor2)  //0x512F80
{
	Color aColor;  // [1051] 原为四个 int 局部变量、return Color(ClampInt(r, 0, 255), …)。原版 512F82 call 564370（Color 的默认建构式，建在回传位置 edx）， 512F8B～512FA9 四个和直接写进成员，512FA5 起由成员读回来逐个 ClampInt 再写回

	aColor.mRed = theColor1.mRed + theColor2.mRed;
	aColor.mGreen = theColor1.mGreen + theColor2.mGreen;
	aColor.mBlue = theColor1.mBlue + theColor2.mBlue;
	aColor.mAlpha = theColor1.mAlpha + theColor2.mAlpha;

	aColor.mRed = ClampInt(aColor.mRed, 0, 255);
	aColor.mGreen = ClampInt(aColor.mGreen, 0, 255);
	aColor.mBlue = ClampInt(aColor.mBlue, 0, 255);
	aColor.mAlpha = ClampInt(aColor.mAlpha, 0, 255);

	return aColor;  // 线性减淡
}

int ColorComponentMultiply(int theColor1, int theColor2)  //0x513020
{
	int aComponent = theColor1 * theColor2 / 255;
	return ClampInt(aComponent, 0, 255);  // 正片叠底

}

Color ColorsMultiply(const Color& theColor1, const Color& theColor2)  //0x513050
{
	Color aColor;  // [1051] 原为 return Color(ColorComponentMultiply(…), …)。原版 513052 call 564370（默认建构式）之后 513083、5130B3、5130E4 逐个写成员

	aColor.mRed = ColorComponentMultiply(theColor1.mRed, theColor2.mRed);
	aColor.mGreen = ColorComponentMultiply(theColor1.mGreen, theColor2.mGreen);
	aColor.mBlue = ColorComponentMultiply(theColor1.mBlue, theColor2.mBlue);
	aColor.mAlpha = ColorComponentMultiply(theColor1.mAlpha, theColor2.mAlpha);

	return aColor;  // 正片叠底
}

// 上游写在 TodCommon.h；这里放在第一个用到它的函数前面：测试版这个档的开头放不下这个类（第一个函数在第 17 行），而 TodFindImagePath 前面正好有 13 行没有程序码
class TodResourceManager : public ResourceManager
{
public:
	TodResourceManager();  // 上游没有这个声明，照测试版 PDB 写（TodResourceManager 0x4812 第 2 项的第二个多载，public，不是编译器产生的；第一个是编译器产生的复制构造函数）：测试版与 1051 都没有本体。本档的行号对齐测试版，所以 }; 后面少一个空行，TodFindImagePath 仍在第 1085 行
	bool				FindImagePath(Image* theImage, std::string* thePath);
	void				AddImageToMap(SharedImageRef* theImage, const std::string& thePath);
	bool				TodLoadNextResource();
	bool				TodLoadResources(const std::string& theGroup);
};
// thePath 原为 std::string*（直接传下去）。测试版 50D920 的修饰名是 ?TodFindImagePath@@YA_NPAVImage@Sexy@@AAV?$basic_string@…@std@@@Z（参考）
bool TodFindImagePath(Image* theImage, std::string& thePath)
{
	// 原为一句 return ((TodResourceManager*)gSexyAppBase->mResourceManager)->FindImagePath(theImage, &thePath);。测试版 50D920 的
	TodResourceManager* aResourceManager = (TodResourceManager*)gSexyAppBase->mResourceManager;  //        第一条 mov eax,[gSexyAppBase] 是行号 1087、呼叫是 1088：先存进局部变量。
	return aResourceManager->FindImagePath(theImage, &thePath);
}

void TodAddImageToMap(SharedImageRef* theImage, const std::string& thePath)
{ 
	// 原为 ((TodResourceManager*)gSexyAppBase->mResourceManager)->AddImageToMap(theImage, thePath); 一句。原版内联在 DefinitionLoadImage 里。
	TodResourceManager* aResourceManager = (TodResourceManager*)gSexyAppBase->mResourceManager;  // 说明见档尾（TodAddImageToMap）
	aResourceManager->AddImageToMap(theImage, thePath);
}

bool TodLoadNextResource()
{
	TodResourceManager* aResourceManager = (TodResourceManager*)gSexyAppBase->mResourceManager;
	return aResourceManager->TodLoadNextResource();
}

bool TodLoadResources(const string& theGroup)  //0x513120
{
	TodResourceManager* aResourceManager = (TodResourceManager*)gSexyAppBase->mResourceManager;  // 说明见档尾（TodLoadResources）
	return aResourceManager->TodLoadResources(theGroup);
}

bool TodResourceManager::TodLoadResources(const std::string& theGroup)  //0x513140
{
	if (IsGroupLoaded(theGroup))

		return true;


	PerfTimer aTimer;
	aTimer.Start();

	StartLoadResources(theGroup);
	// [1051] 原为 while (!gSexyAppBase->mShutdown && TodLoadNextResource());。原版先判断一次（51317C cmp byte [ecx+341h],0 / jne）。
	while (!gSexyAppBase->mShutdown)  // 说明见档尾（TodResourceManager::TodLoadResources）
	{
		if (!TodLoadNextResource())
			break;
	}



	if (gSexyAppBase->mShutdown)

		return false;


	if (HadError())
	{
		gSexyAppBase->ShowResourceError(true);
		return false;
	}

	if (gExtractResourcesByName && !gExtractResourcesByName(this, theGroup.c_str()))
	{
		gSexyAppBase->ShowResourceError(true);
		return false;
	}

	mLoadedGroups.insert(theGroup);

	int aDuration = max((int)aTimer.GetDuration(), 0);  // [1051] 先转 int 再比较（0x512CDD、0x51320A）


	TodTraceAndLog("LOADED: '%s' %d ms on %s", theGroup.c_str(), aDuration, gGetCurrentLevelName().c_str());  // 上游包在 if (aDuration > 20) { } 里；说明见档尾（TodResourceManager::TodLoadResources 结尾的追踪）


	return true;
}

bool TodResourceManager::FindImagePath(Image* theImage, std::string* thePath)
{
	for (ResMap::iterator anItr = mImageMap.begin(); anItr != mImageMap.end(); anItr++)
	{
		ImageRes* aImageRes = (ImageRes*)anItr->second;

		if ((Image*)aImageRes->mImage == theImage)
		{
			*thePath = anItr->first;
			return true;
		}
	}

	return false;
}

void TodResourceManager::AddImageToMap(SharedImageRef* theImage, const std::string& thePath)  //0x513230
{
	TOD_ASSERT(mImageMap.find(thePath) == mImageMap.end());

	ImageRes* aImageRes = new ImageRes();
	aImageRes->mImage = *theImage;
	aImageRes->mPath = thePath;
	mImageMap.insert(ResMap::value_type(thePath, aImageRes));
}

bool TodResourceManager::TodLoadNextResource()  //0x513330
{
	GetTickCount();
	//TodHesitationTrace("preres");  // [1051] 原版没有这个调用（字串不在 exe 里）

	while (mCurResGroupListItr != mCurResGroupList->end())
	{
		BaseRes* aRes = *mCurResGroupListItr;
		if (aRes->mFromProgram)
		{
			mCurResGroupListItr++;  // [1051] 上游只有 continue（迭代器不动，会卡死）；原版会移到下一个
			continue;
		}

		switch (aRes->mType)
		{
		case ResType_Image:
		{
			ImageRes* anImageRes = (ImageRes*)aRes;
			// [1051] 上游没有这一行。【会改变行为】原版 51346C 写的是 mov byte ptr [eax+0CDh],0，
			//        而原版 ResourceManager::ParseImageResource（5B4A90）把 "nopal" 写进 [+0CDh]（5B4BED）、"nobits" 写进 [+0D1h]（5B4E54），所以是 mPalletize
			anImageRes->mPalletize = false;
			if ((DDImage*)anImageRes->mImage != NULL)
			{
				mCurResGroupListItr++;
				continue;
			}

			break;
		}

		case ResType_Sound:
		{
			SoundRes* aSoundRes = (SoundRes*)aRes;
			if (aSoundRes->mSoundId != -1)
			{
				mCurResGroupListItr++;
				continue;
			}

			break;
		}

		case ResType_Font:
		{
			FontRes* aFontRes = (FontRes*)aRes;
			if (aFontRes->mFont != NULL)
			{
				mCurResGroupListItr++;
				continue;
			}

			break;
		}
		}

		break;
	}

	// [1051] 原为循环体里直接接着载入（if (!LoadNextResource()) break; … return true;），循环之后 return false。
	//        原版需要载入时跳出循环（5133E6 jne、5133EF je 等都跳到 5134BA），在循环外再比一次 end（5134BA～5134DC，相等就 xor al,al / ret）、
	//        重新取 *mCurResGroupListItr（51350E mov edi,[eax+8]），再调用 LoadNextResource（513516）。结果相同
	if (mCurResGroupListItr == mCurResGroupList->end())
		return false;

	{
		BaseRes* aRes = *mCurResGroupListItr;
		if (!LoadNextResource())
			return false;

		if (aRes->mType == ResType::ResType_Image)
		{
			ImageRes* anImageRes = (ImageRes*)aRes;
			Image* aImage = (Image*)anImageRes->mImage;
			if (aImage != NULL)
			{
				TodMarkImageForSanding(aImage);
			}
		}

		GetTickCount();
		TodHesitationTrace("loading: '%s'", aRes->mPath.c_str());  // [1051] 原为 "Loading: '%s'"
		//TodHesitationTrace("resource '%s'", aRes->mPath.c_str());  // [1051] 原版没有这个调用（0x51354A/0x51355F 只有 "loading: '%s'" 一处）
		return true;
	}
}

TodAllocator gGobalAllocators[MAX_GLOBAL_ALLOCATORS];  //0x6A7B68
// 上游写在 Resources.cpp；测试版 map 在 TodCommon.obj（6B2678）；1051 的 6A9EF8 紧接在 TodCommon 的 gNumGobalAllocators（6A9EFC）之前，与定义的次序相同（两个都写了零初值；没写初值的不是这样：先定义的 gRenderTail 在 6A8968，后定义的 gRenderHead 在 6A8568）
bool (*gExtractResourcesByName)(Sexy::ResourceManager* theResourceManager, const char* theName) = NULL;  //[0x6A9EF8]  上游没写初值；写明 = NULL（值相同）：1051 的 6A9EF8 在写了零初值的区段，紧接在 gNumGobalAllocators（6A9EFC，= 0）之前；测试版的 6B2678、6B267C 同样相邻（TodCommon.obj）
int gNumGobalAllocators = 0;  //[0x6A9EFC]







//0x513570
TodAllocator* FindGlobalAllocator(int aSize)  // 名字照测试版 PDB：theSize→aSize
{
	for (int i = 0; i < gNumGobalAllocators; i++)
	{
		TodAllocator* aAllocator = &gGobalAllocators[i];  // [1051] 原版用指向元素的指针走访（0x51357C mov eax,offset gGobalAllocators; cmp [eax+0x10],edi）

		if (aAllocator->mItemSize == aSize)
		{
			return aAllocator;
		}
	}

	TOD_ASSERT(gNumGobalAllocators < MAX_GLOBAL_ALLOCATORS - 1);
	TodAllocator* pAllocator = &gGobalAllocators[gNumGobalAllocators];
	gNumGobalAllocators++;

	pAllocator->Initialize(16, aSize);
	return pAllocator;
}

void FreeGlobalAllocators()  //0x513600
{
	for (int i = 0; i < gNumGobalAllocators; i++)
	{

		gGobalAllocators[i].FreeAll();
	}

	gNumGobalAllocators = 0;
}

SexyString TodReplaceString(const SexyString& theText, const SexyChar* theStringToFind, const SexyString& theStringToSubstitute)  //0x513660
{
	SexyString aFinalString = TodStringTranslate(theText);
	size_t aPos = aFinalString.find(theStringToFind);
	if (aPos != SexyString::npos)
	{
		// [1051] 原为 SexyString s = TodStringTranslate(…); aFinalString.replace(aPos, strlen(theStringToFind), s);（strlen 在调用之后才算）。
		// 原版 5136C0～5136CE 先算 strlen(theStringToFind)（5136D8 mov ebx,eax），5136DA 才 call 519520，
		size_t aFindLen = strlen(theStringToFind);  // 5136E1 mov eax,edi / push eax 取的是区域变量的位址（不是回传的 eax；暂时物件写在引数里时是 push eax） ——长度先存进区域变量、字串是具名区域变量。结果相同
		SexyString aFinalStringToSubstitute = TodStringTranslate(theStringToSubstitute);
		aFinalString.replace(aPos, aFindLen, aFinalStringToSubstitute);
	}

	return aFinalString;
}

SexyString TodReplaceNumberString(const SexyString& theText, const SexyChar* theStringToFind, int theNumber)  //0x513720
{
	SexyString aFinalString = TodStringTranslate(theText);
	int aPos = aFinalString.find(theStringToFind);
	if (aPos != SexyString::npos)
	{
		// [1051] 原为 SexyString s = StrFormat(…); aFinalString.replace(aPos, strlen(theStringToFind), s);（strlen 在调用之后才算）。
		// 原版 51377E～51378E 先算 strlen(theStringToFind)（mov ebx,eax），51379E 才 call 5B0CA0（StrFormat），
		size_t aFindLen = strlen(theStringToFind);  // 5137A8 mov ecx,esi / push ecx 取的是区域变量的位址（暂时物件写在引数里时是 push eax）——长度先存进区域变量。结果相同
		SexyString aNumberString = StrFormat(_S("%d"), theNumber);
		aFinalString.replace(aPos, aFindLen, aNumberString);
	}

	return aFinalString;
}



void TodMarkImageForSanding(Image* theImage)
{
	((MemoryImage*)theImage)->mD3DFlags |= D3DImageFlag_NeedsSanding;
}

void TodSandImageIfNeeded(Image* theImage)
{
	MemoryImage* aImage = (MemoryImage*)theImage;  // 说明见档尾（TodSandImageIfNeeded）
	if (aImage->mD3DFlags & D3DImageFlag_NeedsSanding)
	{
		FixPixelsOnAlphaEdgeForBlending(theImage);
		aImage->mD3DFlags &= ~D3DImageFlag_NeedsSanding;  // 清除标记
	}
}

//0x5137F0
bool TodIsPointInPolygon(const SexyVector2* thePolygonPoint, int theNumberPolygonPoints, const SexyVector2& theCheckPoint)
{
	TOD_ASSERT(theNumberPolygonPoints >= 3);

	for (int i = 0; i < theNumberPolygonPoints; i++)
	{
		// [1051] 原为 cur／nex 是参考、nex 用 ?: 选下标、u.Dot(v)。原版 5137FA～51381E 两个点复制进局部变量（框架 2Ch），
		// 下一个点分两支各自复制（513809 jne）；513865 fld v.x / fmul u.x、51386D fld v.y / fmul u.y：v.Dot(u)
		SexyVector2 cur = thePolygonPoint[i];
		SexyVector2 nex;
		if (i == theNumberPolygonPoints - 1)
			nex = thePolygonPoint[0];
		else
			nex = thePolygonPoint[i + 1];

		SexyVector2 u = (nex - cur).Perp();
		SexyVector2 v = theCheckPoint - cur;
		if (v.Dot(u) < 0)
			return false;
	}
	return true;
}

// ======== TodDrawString 的说明 ========
// 测试版的这几段比较短：成段的说明留在函数里面时，后面的断言就落不到测试版的行号上。
// 所以整段写在这里；原处那一句的行尾有记号。
//
// ---- TodDrawString：由内联处的机器码决定的四点 ----
// 这个函数被内联进 24 个呼叫点（另 23 处 call 511CE0），下面四点都由内联处的机器码决定：
//   (1) aPosX：另用一个变数，不直接改 thePosX。直接改参数时，内联处的 X 在呼叫点就先算好（引数是运算式时，单档编译也看得到）；
//       原版 CutScene::DrawIntro（4416F1）、StoreScreen::DrawItem（48B299）都是 sub esi,eax。
//   (2) aPosY：thePosY 先存一份。NewOptionsDialog::Draw 前三份内联（45CC34 mov edi,[esp+68h] / 45CC4C add edi,8Ch）在 StringWidth
//       之前就把 Y 算好放 edi、&aFinalText 用 lea 重算；不存的话加 8Ch 排到 StringWidth 之后（单档编译、同一个函数里内联两次时也看得到）。
//   (3) aWidth：每一支两句，宽度先存变数（测试版 50C580 的行号：460 StringWidth／461 sub esi,eax，465 StringWidth／466 除以二）。
//       原版的内联处在推引数的途中才算 X − 宽度：CreditScreen::DrawFinalCredits 435A3D mov ecx,190h / sub ecx,eax（X 是常数）、
//       Board::DrawLevel 418272 sub ebx,eax（X 是变数 aPosX），两处都排在四个 push 之后；
//       宽度写在式子里时，这两处的减法排到那些 push 之前（单档编译时内联的地方也看得到）。
//   (4) 判断照测试版写 || *_VERTICAL_MIDDLE（458 行比 1 与 4、463 行比 2 与 5）。1051 的机器码里没有和 4、5 的比较，
//       但这不表示写法不同：照测试版写 ||，LTCG 也会自己把和 4、5 的比较
//       拿掉（整个程序没有呼叫点传 3、4、5 给这个函数），靠右那一支自然排在最后——511D0A cmp ebp,1 / je 511D2F、511D17 cmp ebp,2 /
//       jne 511D3F、511D3D sub esi,eax 两支共用。所以这一点不是版本差异。
 

// ======== 档尾的说明 ========
// 正文的行大多照测试版的行号表排，有些地方没有空行可放说明：那些说明写在这里，按函数分段，
// 正文原处的行尾有记号。
//
// ---- TodAppHasUsedCheatKeys ----
// 上游写在 TodAppCloseRequest 之前；这里照测试版 TodCommon.cpp 的行号表：TodGetCurrentLevelName 第 17 行、
//        TodAppCloseRequest 第 20 行、TodAppHasUsedCheatKeys 第 23 行（两个都是“return false”，测试版把它们合并成一份，要照模组符号的次序才分得出谁是谁）。
//        原版也把这两个合并成一份（511510），谁先谁后在映像里看不出来
//
// ---- 三个函数指标 ----
// 以下 3 个函数指标上游写在 main.cpp；测试版 map 在 TodCommon.obj（6A9BA0～6A9BA8）；1051 的 69E69C～69E6A4 在 TodParticle（69E200～69E69B）与 SaveGame（69E6A8）的资料之间
// [1051] 原版这三个变量有初始值：69E69C 是 5114E0（TodGetCurrentLevelName），69E6A0 与 69E6A4 都是 511510
//        （TodAppHasUsedCheatKeys；TodAppCloseRequest 的函数体相同，被连结器并到同一个地址）。上游没有初始值，在 main.cpp 的 WinMain 里赋值
//
// ---- TodVsnprintf ----
// 照测试版 0.9.9.1029 的机器码写成结构化异常处理（50ACA0：push -1／push 范围表／push __except_handler3，
//        过滤函数回传 1，断言在 __except 区块里，-1 的修正在 __try 之后）；照测试版的选项单独编这个档，53 条指令与测试版相同。
//        上游写成 C++ 的 try／catch (std::exception&)、catch 里 return 1：那个 1 其实是过滤函数的回传值。
//        1051 的证据：libcmt 的 exsup3.obj（__except_handler3，639C98）、eh3valid.obj（63B890）、calldtor.obj（63B850）的机器码在 1051 里、
//        除了互相呼叫以外却没有任何引用；exsup3.obj 夹在“产生程序码之后才载入”的那一串成员中间（log10 与 floor_pentium4 之间）：有一个用 __try 的函数
//        在连结时被产生了程序码、之后被丢掉。测试版里用 __except_handler3 的只有本函数、TodReportError、TodAssertFailed，
//        后两个的 __try 在发行版不编译（TodDebug.cpp 的说明）。1051 没有人调用本函数，所以 1051 里没有它的机器码；
//        让它被产生程序码的那个引用见 TodDebug.cpp 的 TodHesitationTrace。
//
// ---- TodPickFromWeightedArray ----
//        TodPickArrayItemFromWeightedArray 第 65～90 行、TodPickFromWeightedArray 第 94～97 行、TodPickFromWeightedGridArray 第 100～125 行
//        （测试版的行号）。原版没有 TodPickFromWeightedArray 的本体（全部内联）
//
// ---- TodPickFromArray ----
// [1051] 写成 return theArray[Sexy::Rand(theCount)]; 一句时，回传运算式里有呼叫，内联处的回传值是变数（每处都是 eax）；
//        原版 CoinInitialize 五处内联的 push 依次是 eax、ecx、edx、eax、ecx（430548、4305A5、430606、430667、4306B5）＝暂存值的轮替，
//        下标先存区域变数、回传运算式只剩读取时内联处才是暂存值（独立的函数体两种写法相同）
//
// ---- TodScaleRotateTransformMatrix ----
// [1051] 原为每个元素各自 cos(rad)／sin(rad)（先 cos 后 sin，各呼叫两次也会被合并）。原版只呼叫一次、先 sin 后 cos：
// 5125DC call __CIsin / fstp [esp] / fld [esp] / 5125E7 fchs / fstp [esp+4]（存的是取负之后的值），5125F0 call __CIcos /
// fstp [esp] / fld [esp] / fstp [esp] / fld [esp]（多载的回传 + 存进 float 变量，两次舍入），m01 由 fchs 再取负得到——
// 和框架 SexyTransform2D::RotateRad 的 sinRot = -sin(rot); cosRot = cos(rot); 同一种写法
//
// ---- TodAddImageToMap ----
//        DefinitionLoadImage：443EC7 mov edx,[6A9F38h] / 443ECD mov eax,[edx+634h]（管理器放 eax，和 TodLoadResources 一样是先存区域变数的
//        写法）；测试版 50F080 第 1094 行没有程式（宣告并进 1095 行）
//
// ---- TodLoadResources ----
// [1051] 原为 return ((TodResourceManager*)gSexyAppBase->mResourceManager)->TodLoadResources(theGroup);。原版 513120 的 theGroup 走堆栈
// （51312B mov eax,[esp+4] / jmp 513140），AwardScreen::AwardScreen、Board::LoadBackgroundImages 里较冷的 16 处保留 call 513120；
// 先存局部变量才是这个形状
//
// ---- TodSandImageIfNeeded ----
// [1051] 原为 if (TestBit(aImage->mD3DFlags, D3DIMAGEFLAG_SANDING)) { …; SetBit((unsigned int&)aImage->mD3DFlags, D3DIMAGEFLAG_SANDING, false); }
//        D3DIMAGEFLAG_SANDING（本档写作 D3DImageFlag_NeedsSanding）是遮罩 0x1000，不是位的编号：TestBit / SetBit 会算成 1 << 0x1000，编译器把整个判断折叠成“永远不成立”，
//        这个函数编出来只有 ret。原版把它内联在 36 处（CreditScreen::PreLoadCredits 34 处〔经 ReanimationPreload〕、TodTriangleGroup::DrawGroup、TodBltMatrix），直接用遮罩：
//        44622E test dword ptr [edi+44h],1000h / je / 446237 call 512C60 / 44623C and dword ptr [edi+44h],0FFFFEFFFh（TodTriangleGroup::DrawGroup 里内联的这一份）。
//        【会改变行为】照上游那样写，“先标记、第一次用到才磨”这条路从来不会执行：TodMarkImageForSanding 标记的图（TodResourceManager::TodLoadNextResource 载入资源组时、
//        DefinitionLoadImage 按名称载入贴图时）不会被磨边；原版第一次经过这里（TodBltMatrix、TodTriangleGroup::DrawGroup、ReanimationPreload）时磨一次。
//        磨边本身（FixPixelsOnAlphaEdgeForBlending）两种写法都会执行：ReanimAtlas::ReanimAtlasCreate（建立动画图集时，47089A）与 FilterEffectCreateImage（4472B2）直接调用它。
//        动画图集不是靠标记磨的（ReanimationPreload 对图集调用这个函数，但图集没有被标记，所以那一处什么都不做）。
//
// ---- TodResourceManager::TodLoadResources ----
// 循环体是 513185 call TodLoadNextResource / test al,al / je 跳出，再 513194 cmp [ecx+341h],0 / je 回到 call（循环被转成“先判断、末尾再判断”）；
// 写成条件里的 && 时每一圈都跳回开头判断（单档编译比过：两种 && 的写法都不是原版的形状，在循环体里 break 的两种才是）
//
// ======== 照测试版改的几处的说明 ========
// ---- TodResourceManager::TodLoadResources 结尾的追踪 ----
// 原为 if (aDuration > 20) { TodTraceAndLog("LOADED: '%s' %d ms on %s", …); }。测试版 50E160 没有这个比较，每次都追踪；没有 if 时和测试版逐字节相同。
// 1051 的建置里 TodTraceAndLog 是空的，有没有这个 if 机器码都一样。FixPixelsOnAlphaEdgeForBlending 结尾的 if (aDuration > 20) 测试版也有。
