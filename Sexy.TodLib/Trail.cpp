#include "Precompile.h"   
#include "Trail.h"
#include "Definition.h"
int gTrailDefCount = 0;  //[0x6A9F20]  上游这四个没写初值；这里写零初值（值相同）：1051 的 6A9F20～2C 在写了零初值的区段，紧接在 TodStringFile 的两个（6A9F18、1C）之后，是这个区段里游戏的最后四个；测试版 72A800～0C（Trail.obj，照定义次序，紧接在 TodStringFile 之后）
TrailDefinition* gTrailDefArray = NULL;  //[0x6A9F24]
int gTrailParamArraySize = 0;  //[0x6A9F28]
TrailParams* gTrailParamArray = NULL;  //[0x6A9F2C]
DefSymbol gTrailFlagSymbols[] = {  //0x69E150  // 以下 3 个拖尾定义表上游写在 Definition.cpp：测试版 map 在 Trail.obj（6AA1A0～6AA250）；1051 的 69E150、69E160 在 Trail 的资料范围（gTrailDefMap 在 69D98C，原因未明）
	{ 0, "Loops" },                 { -1, NULL }
};
DefField gTrailDefFields[] = {  //0x69E160
	{ "Image",              0x0,        DefFieldType::DT_IMAGE,         NULL },
	{ "MaxPoints",          0x4,        DefFieldType::DT_INT,           NULL },
	{ "MinPointDistance",   0x8,        DefFieldType::DT_FLOAT,         NULL },
	{ "TrailFlags",         0xC,        DefFieldType::DT_FLAGS,         gTrailFlagSymbols },
	{ "WidthOverLength",    0x18,       DefFieldType::DT_TRACK_FLOAT,   NULL },
	{ "WidthOverTime",      0x20,       DefFieldType::DT_TRACK_FLOAT,   NULL },
	{ "AlphaOverLength",    0x28,       DefFieldType::DT_TRACK_FLOAT,   NULL },
	{ "AlphaOverTime",      0x30,       DefFieldType::DT_TRACK_FLOAT,   NULL },
	{ "TrailDuration",      0x10,       DefFieldType::DT_TRACK_FLOAT,   NULL },
	{ "",                   0x0,        DefFieldType::DT_INVALID,       NULL }
};
DefMap gTrailDefMap = { gTrailDefFields, sizeof(TrailDefinition), TrailDefinitionConstructor };  //0x69D98C
TrailDefinition::TrailDefinition()
{
	memset(this, 0, sizeof(TrailDefinition));


	mMinPointDistance = 1.0f; mMaxPoints = 2;
	mTrailFlags = 0U;
	mImage = NULL;
}

TrailDefinition::~TrailDefinition()
{
}

TrailPoint::TrailPoint()
{
}



// 上游写在 Definition.cpp；测试版在 Trail.obj（517420）；1051 的 51B7F0 紧接在 TrailLoadADef（51B830）之前
void* TrailDefinitionConstructor(void* thePointer)
{
	if (thePointer)
	{
		memset(thePointer, 0, sizeof(TrailDefinition));
		((TrailDefinition*)thePointer)->mMinPointDistance = 1.0f;
		((TrailDefinition*)thePointer)->mMaxPoints = 2;
		((TrailDefinition*)thePointer)->mTrailFlags = 0U;
		((TrailDefinition*)thePointer)->mImage = NULL;
		return thePointer;
	}
	return NULL;  // 原为两条路共用最后的 return thePointer;（je 到 mov eax,esi）。原版 51B7F0（测试版 517420 相同）为空时另有 51B823 xor eax,eax / pop esi / ret
}




//0x51B830
bool TrailLoadADef(TrailDefinition* theTrailDef, const char* theTrailFileName)
{
	TodHesitationBracket aHesitation("Load Trail '%s'", theTrailFileName);

	if (!DefinitionLoadXML(StringToSexyStringFast(theTrailFileName), &gTrailDefMap, theTrailDef))  // [1051] 原为 StringToSexyString(theTrailFileName)（编出来是 call）。原版 51B86A～51B891 就地建构字串（assign(指针, 长度) 404330）；写成巨集是推测，直接传指针编出来相同
		return false;

	FloatTrackSetDefault(theTrailDef->mWidthOverLength, 1.0f);
	FloatTrackSetDefault(theTrailDef->mWidthOverTime, 1.0f);
	FloatTrackSetDefault(theTrailDef->mTrailDuration, 100.0f);
	FloatTrackSetDefault(theTrailDef->mAlphaOverLength, 1.0f);
	FloatTrackSetDefault(theTrailDef->mAlphaOverTime, 1.0f);
	return true;
}



void TrailLoadDefinitions(TrailParams* theTrailParamArray, int theTrailParamArraySize)  //0x51B960
{
	TodHesitationBracket aHesitation("TrailLoadDefinitions");
	TOD_ASSERT(!gTrailParamArray && !gTrailDefArray);

	gTrailParamArraySize = theTrailParamArraySize;
	gTrailParamArray = theTrailParamArray;
	gTrailDefCount = theTrailParamArraySize;

	gTrailDefArray = new TrailDefinition[theTrailParamArraySize];

	for (int i = 0; i < gTrailParamArraySize; i++)
	{
		TrailParams* aTrailParams = &theTrailParamArray[i];


		TOD_ASSERT(aTrailParams->mTrailType == i);  // 断言原文照测试版 5180C0
		// 原为直接传 &gTrailDefArray[i]。测试版 5180C0 第 98 行先读 gTrailDefArray（5181A9）、第 100 行才读档名与呼叫：
		TrailDefinition* aTrailDef = &gTrailDefArray[i];  // 定义的指标先存区域变量（同 TodParticleLoadDefinitions）

		if (!TrailLoadADef(aTrailDef, aTrailParams->mTrailFileName))
		{
			char aBuf[1024];  // [1051] 原为 char aBuf[512];（写 512 时堆叠框架比原版的 510h 小 200h：51B975 sub esp,510h）。测试版 PDB 的记录是 char[1024]
			sprintf(aBuf, "Failed to load trail '%s'", aTrailParams->mTrailFileName);
			TodErrorMessageBox(aBuf, "Error");
		}
	}
}

void TrailFreeDefinitions()  //0x51BAB0
{
	for (int i = 0; i < gTrailDefCount; i++)
	{
		DefinitionFreeMap(&gTrailDefMap, &gTrailDefArray[i]);
	}

	delete[] gTrailDefArray;

	gTrailDefArray = NULL;
	gTrailDefCount = 0;
	gTrailParamArray = NULL;
	gTrailParamArraySize = 0;
}

Trail::Trail()
{
	mNumTrailPoints = 0;
	mDead = false;
	mIsAttachment = false;
	mRenderOrder = 0;
	mTrailAge = 0;
	mDefinition = NULL;
	mTrailDuration = 0;
	mColorOverride = Color::White;
	for (int i = 0; i < 4; i++)
	{
		mTrailInterp[i] = RandRangeFloat(0.0f, 1.0f);
	}
}

// 这个档里成段的空行是为了让各个断言落在测试版的行号上：TOD_ASSERT 把 __LINE__ 推进 TodAssertFailed 的参数，所以行号是测试版机器码的一部分（0.9.9.1029 推的是 83、96、248）。删掉这些空行不影响 1051，只会让测试版模式的比对多出行号的差别。
void Trail::AddPoint(float x, float y)  //0x51BB30
{
	int aMaxPoints = ClampInt(mDefinition->mMaxPoints, 2, MAX_TRAIL_POINTS);

	if (mNumTrailPoints > 0)
	{
		TrailPoint& aPoint = mTrailPoints[mNumTrailPoints - 1];

		float aDistance = Distance2D(x, y, aPoint.aPos.x, aPoint.aPos.y);
		if (aDistance < mDefinition->mMinPointDistance)
		{
			return;  // 距离上次记录的轨迹点的距离不能小于规定的最小值
		}
	}
	
	// 当已有轨迹点数量达到上限时，舍弃最早的一个轨迹点
	if (mNumTrailPoints == aMaxPoints)
	{
		memmove(mTrailPoints, mTrailPoints + 1, (mNumTrailPoints - 1) * sizeof(TrailPoint));
		mNumTrailPoints--;
	}

	TrailPoint& aNewPoint = mTrailPoints[mNumTrailPoints];
	aNewPoint.aPos.x = x;
	aNewPoint.aPos.y = y;

	mNumTrailPoints++;
}

void Trail::Update()
{
	mTrailAge++;

	if (mTrailAge >= mTrailDuration)
	{
		if (TestBit(mDefinition->mTrailFlags, (int)TrailFlags::TRAIL_FLAG_LOOPS))
		{
			mTrailAge = 0;
		}
		else
		{
			mDead = true;
		}
	}

}

//0x51BC40
bool Trail::GetNormalAtPoint(int nIndex, SexyVector2& theNormal)
{
	SexyVector2 aDirection;
	if (nIndex == 0)
	{


		SexyVector2 aToNext = mTrailPoints[nIndex + 1].aPos - mTrailPoints[nIndex].aPos;
		aDirection = aToNext.Perp();
	}
	else if (nIndex == mNumTrailPoints - 1)
	{


		SexyVector2 aFromPrev = mTrailPoints[nIndex].aPos - mTrailPoints[nIndex - 1].aPos;
		aDirection = aFromPrev.Perp();
	}
	else
	{
		// [1051] 原为两处都直接写 mTrailPoints[nIndex].aPos。原版 51BCC7 lea edx,[ecx+8*eax+4] 先算好 y 的位址、51BCDA／51BCF3 两次 fsub [edx]——经由参考变数读
		const SexyVector2& aPos = mTrailPoints[nIndex].aPos;

		SexyVector2 aToNext = mTrailPoints[nIndex + 1].aPos - aPos;
		SexyVector2 aToPrev = mTrailPoints[nIndex - 1].aPos - aPos;
		// [1051] 原为 aDirection = aToNext.Normalize() + aToPrev.Normalize();。原版 51BCFE～51BD1D 把两次 Normalize 的结果各自抄回 [esp+8]／[esp+10]（就是两个差向量的位置）再相加
		aToNext = aToNext.Normalize();
		aToPrev = aToPrev.Normalize();

		aDirection = aToNext + aToPrev;
	}

	float aMag = aDirection.Magnitude();
	if (FloatApproxEqual(aMag, 0.0f))
	{
		return false;
	}
	// [1051] 原为逐分量写。原版 51BDB1～51BDC7 两个商各自 fstp 进暂时变量再抄进 theNormal：SexyVector2::operator/
	theNormal = aDirection / aMag;

	return true;
}


//0x51BDD0
void Trail::Draw(Graphics* g)
{
	if (mDead)
	{
		return;
	}

	if (mNumTrailPoints < 2)
	{
		return;
	}

	float aTimeValue = mTrailAge / (float)(mTrailDuration - 1);

	int aTriangleCount = (mNumTrailPoints - 1) * 2;
	TOD_ASSERT(aTriangleCount <= MAX_TRAIL_TRIANGLES);  // 原为 <。测试版 Trail::Draw 的条件字串是 aTriangleCount <= MAX_TRAIL_TRIANGLES
	TriVertex aVertArray[MAX_TRAIL_TRIANGLES][3];

	bool aHavePrev = false;
	SexyVector2 aNormalPrev;
	for (int i = 0; i < mNumTrailPoints - 1; i++)
	{
		if (!aHavePrev)
		{
			if (!GetNormalAtPoint(i, aNormalPrev))
			{
				continue;
			}

			aHavePrev = true;
		}

		SexyVector2 aNormalCur = aNormalPrev;

		SexyVector2 aNormalNext;
		if (!GetNormalAtPoint(i + 1, aNormalNext))
		{
			aNormalNext = aNormalPrev;
		}
		else
		{
			aNormalPrev = aNormalNext;
		}


		TrailPoint& aPointCur = mTrailPoints[i];
		TrailPoint& aPointNext = mTrailPoints[i + 1];
		float aUCur = 1.0f - i / (float)(mNumTrailPoints - 1);
		float aUNext = 1.0f - (i + 1) / (float)(mNumTrailPoints - 1);

		float aWidthOverLengthCur = FloatTrackEvaluate(mDefinition->mWidthOverLength, aUCur, mTrailInterp[(int)TrailTracks::TRACK_WIDTH_OVER_LENGTH]);
		float aWidthOverLengthNext = FloatTrackEvaluate(mDefinition->mWidthOverLength, aUNext, mTrailInterp[(int)TrailTracks::TRACK_WIDTH_OVER_LENGTH]);

		float aWidthOverTimeCur = FloatTrackEvaluate(mDefinition->mWidthOverTime, aTimeValue, mTrailInterp[(int)TrailTracks::TRACK_WIDTH_OVER_TIME]);
		float aWidthOverTimeNext = FloatTrackEvaluate(mDefinition->mWidthOverTime, aTimeValue, mTrailInterp[(int)TrailTracks::TRACK_WIDTH_OVER_TIME]);

		float aAlphaOverLengthCur = FloatTrackEvaluate(mDefinition->mAlphaOverLength, aUCur, mTrailInterp[(int)TrailTracks::TRACK_ALPHA_OVER_LENGTH]);
		float aAlphaOverLengthNext = FloatTrackEvaluate(mDefinition->mAlphaOverLength, aUNext, mTrailInterp[(int)TrailTracks::TRACK_ALPHA_OVER_LENGTH]);

		float aAlphaOverTimeCur = FloatTrackEvaluate(mDefinition->mAlphaOverTime, aTimeValue, mTrailInterp[(int)TrailTracks::TRACK_ALPHA_OVER_TIME]);
		float aAlphaOverTimeNext = FloatTrackEvaluate(mDefinition->mAlphaOverTime, aTimeValue, mTrailInterp[(int)TrailTracks::TRACK_ALPHA_OVER_TIME]);

		int anAlphaCur = ClampInt(FloatRoundToInt(aAlphaOverLengthCur * aAlphaOverTimeCur * mColorOverride.mAlpha), 0, 255);
		int anAlphaNext = ClampInt(FloatRoundToInt(aAlphaOverLengthNext * aAlphaOverTimeNext * mColorOverride.mAlpha), 0, 255);
		Sexy::Color aColorCur = mColorOverride;
		Sexy::Color aColorNext = mColorOverride;
		aColorCur.mAlpha = anAlphaCur;
		aColorNext.mAlpha = anAlphaNext;

		SexyVector2 aPosition[4];  // [1051] 原为逐分量写。原版 51C1BC～51C243 先 fchs 存进暂时向量、两次乘法与两次加法各自 fstp 进暂时变量（框架多 70h）： SexyVector2 的运算子（一元负号、operator*(float)、operator+）
		const SexyVector2& aCenter = mTrailCenter;  // [1051] 上游直接读 mTrailCenter。四句都直接读时，aPosition[1] 的和（原版 51C206 fld [ebx-8] / 51C209 fadd [ebp+0CCh]，先读 aPointCur.aPos.x）两个加数对调；aPosition[3] 经由常量引用读时四句都和原版相同（对照建置）。浮点加法可交换，结果相同
		aPosition[0] = aCenter + aPointCur.aPos + aNormalCur * aWidthOverLengthCur * aWidthOverTimeCur;
		aPosition[1] = mTrailCenter + aPointCur.aPos + -aNormalCur * aWidthOverLengthCur * aWidthOverTimeCur;
		aPosition[2] = mTrailCenter + aPointNext.aPos + aNormalNext * aWidthOverLengthNext * aWidthOverTimeNext;
		aPosition[3] = aCenter + aPointNext.aPos + -aNormalNext * aWidthOverLengthNext * aWidthOverTimeNext;  // 原为 mTrailCenter + aPointNext.aPos。见 aCenter 那一行；这一句用它时，aPosition[0] 用不用都一样；只有 aPosition[0] 用时，aPosition[2] 的和（原版 51C293 fld [ebp+0CCh] / 51C299 fadd [ebx]）对调（对照建置）

		int aVertCur = i * 2;
		// 原为 int aVertNext = aVertCur + 1; 再写 aVertArray[aVertNext]。原版 51BE60 lea edi,[esp+114h]、51C364 fstp [edi-4]：顶点指针指向 aVertArray[aVertCur][0].y（测试版 5176C0 也是 [edi-4]），下标写 aVertCur + 1 才是这个指针（上游的写法指向 [aVertNext][0].y）；下标的值不变
		aVertArray[aVertCur][0].x = aPosition[0].x;
		aVertArray[aVertCur][0].y = aPosition[0].y;
		aVertArray[aVertCur][0].u = aUCur;
		aVertArray[aVertCur][0].v = 1.0f;
		aVertArray[aVertCur][0].color = aColorCur.ToInt();

		aVertArray[aVertCur][1].x = aPosition[1].x;
		aVertArray[aVertCur][1].y = aPosition[1].y;
		aVertArray[aVertCur][1].u = aUCur;
		aVertArray[aVertCur][1].v = 0.0f;
		aVertArray[aVertCur][1].color = aColorCur.ToInt();

		aVertArray[aVertCur][2].x = aPosition[2].x;
		aVertArray[aVertCur][2].y = aPosition[2].y;
		aVertArray[aVertCur][2].u = aUNext;
		aVertArray[aVertCur][2].v = 1.0f;
		aVertArray[aVertCur][2].color = aColorNext.ToInt();

		aVertArray[aVertCur + 1][0].x = aPosition[2].x;
		aVertArray[aVertCur + 1][0].y = aPosition[2].y;
		aVertArray[aVertCur + 1][0].u = aUNext;
		aVertArray[aVertCur + 1][0].v = 1.0f;
		aVertArray[aVertCur + 1][0].color = aColorNext.ToInt();

		aVertArray[aVertCur + 1][1].x = aPosition[1].x;
		aVertArray[aVertCur + 1][1].y = aPosition[1].y;
		aVertArray[aVertCur + 1][1].u = aUCur;
		aVertArray[aVertCur + 1][1].v = 0.0f;
		aVertArray[aVertCur + 1][1].color = aColorCur.ToInt();

		aVertArray[aVertCur + 1][2].x = aPosition[3].x;
		aVertArray[aVertCur + 1][2].y = aPosition[3].y;
		aVertArray[aVertCur + 1][2].u = aUNext;
		aVertArray[aVertCur + 1][2].v = 0.0f;
		aVertArray[aVertCur + 1][2].color = aColorNext.ToInt();
	}

	g->DrawTrianglesTex(mDefinition->mImage, aVertArray, aTriangleCount);
}

TrailHolder::TrailHolder()  // 原为 Trail.h 里的 inline：测试版 Trail.cpp 第 352～358 行，在 InitializeHolder 之前
{
}

TrailHolder::~TrailHolder()
{
	DisposeHolder();
}

void TrailHolder::InitializeHolder()
{
	mTrails.DataArrayInitialize(1024U, "trails");
}

void TrailHolder::DisposeHolder()  //0x4455A0  [1051] 这个位址实际是 TrailHolder 的删除用解构函数（DisposeHolder 的内容加上 operator delete(this)），DisposeHolder 本身没有独立的函数
{
	mTrails.DataArrayDispose();



}

Trail* TrailHolder::AllocTrail(int theRenderOrder, TrailType theTrailType)
{
	TOD_ASSERT(theTrailType >= 0 && theTrailType < gTrailDefCount);
	return AllocTrailFromDef(theRenderOrder, &gTrailDefArray[(int)theTrailType]);
}

Trail* TrailHolder::AllocTrailFromDef(int theRenderOrder, TrailDefinition* theDefinition)
{
	if (mTrails.mSize == mTrails.mMaxSize)
		return NULL;

	Trail* aTrail = mTrails.DataArrayAlloc();
	aTrail->mTrailHolder = this;
	aTrail->mDefinition = theDefinition;

	float aDurationInterp = RandRangeFloat(0.0f, 1.0f);
	aTrail->mTrailDuration = (int)FloatTrackEvaluate(aTrail->mDefinition->mTrailDuration, 0.0f, aDurationInterp);
	return aTrail;
}
