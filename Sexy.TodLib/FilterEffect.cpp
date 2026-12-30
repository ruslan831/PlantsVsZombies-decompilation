#include "Precompile.h"   
#include "TodCommon.h"
#include "FilterEffect.h"
#include "../SexyAppFramework/MemoryImage.h"

// 成段的空行让断言和大部分语句落在测试版行号表的行上：TOD_ASSERT 把 __LINE__ 推进 TodAssertFailed 的参数，行号是测试版机器码的一部分。删掉这些空行不影响 1051。










//0x446B80
void RGB_to_HSL(float r, float g, float b, float* h, float* s, float* l)  // 三个输出参数是指针：依 0.9.9.1029  // 名字照测试版 PDB：maxval→v、minval→m、delta→vm
{
	float v = max(r, g);
	v = max(v, b);
	float m = min(r, g);
	m = min(m, b);
	float vm;  // 说明见档尾（RGB_to_HSL）
	if ((*l = (m + v) / 2) <= 0.0f) return;  //luminosity
	if ((*s = vm = v - m) > 0.0f)  // [1051] 原为 if (s <= 0.0f)。原版的跳转是 test ah,41h; jne（446C38）：“不大于零”，只有 NaN 时和 <= 不同
	{
		*s /= ((*l <= 0.5f) ? (m + v) : (2.0f - v - m));  //saturation  [1051] 原为 2.0f - minval - maxval（446C51 fld st(3); fsubr; fsub st,st(3)）
	}
	else
		return;

	float r2 = (v - r) / vm;
	float g2 = (v - g) / vm;
	float b2 = (v - b) / vm;

	if (r == v)  // [1051] 原为 maxval == r（446C97 fld st(2); fld st(5); fucompp）
		*h = ((g == m) ? (5.0f + b2) : (1.0f - g2));
	else if (v == g)
		*h = ((b == m) ? (1.0f + r2) : (3.0f - b2));
	else
		*h = ((r == m) ? (3.0f + g2) : (5.0f - r2));

	*h /= 6.0f;  //hue
}

void HSL_to_RGB(float h, float sl, float l, float* r, float* g, float* b)  // 三个输出参数是指针：依 0.9.9.1029  //0x446D80  // 名字照测试版 PDB：z→mid2、y→m、x→mid1
{


	float v = (l <= 0.5f) ? (l * (1.0f + sl)) : (l + sl - l * sl);
	if (v <= 0.0f) {
		*r = *g = *b = 0.0f;  // [1051] 原为 r、g、b 各写一句。原版 446DC9 fst [esi] / fst [edi] / fstp [ebx]：先写 b、最后写 r，是连锁赋值的次序
		return;
	}




	float m = l + l - v;  // [1051] 原为 2 * l - v。原版 446DD3 fld st(1) / faddp st(2) / fld st(0) / fsubp st(2)（单档实验）
	float sv = (v - m) / v;
	h *= 6.0f;
	int sextant = ClampInt((int)h, 0, 5);
	float aFraction = h - sextant;  // [1051] 原版 446E26 fisub 之后 fstp / fld，先存成 float
	float vsf = v * sv * aFraction;
	float mid1 = m + vsf;
	float mid2 = v - vsf;
	switch (sextant) {
	case 0:	*r = v;	*g = mid1;	*b = m;	break;
	case 1:	*r = mid2;	*g = v;	*b = m;	break;
	case 2:	*r = m;	*g = v;	*b = mid1;	break;
	case 3:	*r = m;	*g = mid2;	*b = v;	break;
	case 4:	*r = mid1;	*g = m;	*b = v;	break;
	case 5:	*r = v;	*g = m;	*b = mid2;	break;
	}

}

ImageFilterMap gFilterMap[FilterEffect::NUM_FILTER_EFFECTS];

void FilterEffectInitForApp()
{
}

void FilterEffectDisposeForApp()  //0x446F00
{
	for (int i = 0; i < (int)FilterEffect::NUM_FILTER_EFFECTS; i++)
	{
		ImageFilterMap& aFilterMap = gFilterMap[i];

		for (ImageFilterMap::iterator it = aFilterMap.begin(); it != aFilterMap.end(); it++)
		{
			Image* aImage = it->second;
			if (aImage != NULL)
				delete aImage;
		}

		aFilterMap.clear();
	}
}
void FilterEffectDoLumSat(MemoryImage* theImage, float aLum, float aSat)  //0x446FD0  // 名字照测试版 PDB：theLum→aLum、theSat→aSat
{
	unsigned long* ptr = theImage->mBits;

	for (int y = 0; y < theImage->mHeight; y++)
	{
		for (int x = 0; x < theImage->mWidth; x++)
		{
			unsigned long* aPixel = ptr++;  // [1051] 原为直接用 *ptr、最后 ptr++。原版 447011 mov ebp,eax（像素指针）/ 44701B add eax,4 / 447022 存回：先取出指针再前进（同 FilterEffectDoWhite）
			// [1051] 原为 int a。原版 447030 mov cl,[ebp+3] / 447033 mov byte ptr [esp+13h],cl：以一个字节存放
			unsigned char a = *aPixel >> 24 & 255;  // 上游写在 b 之后（r、g、b、a）。原版 447030 先载入 byte3（a）、447037 才载入 byte2（b），r 用 edx（447013）、a 用 cl：写在 r 之前时机器码才和原版相同（对照建置）；测试版模式四种次序的机器码都和测试版相同




			float r = (float)(*aPixel & 255) / 255;  // [1051] 原为 r 与 b 相反；原版把像素的 byte0 当 RGB_to_HSL 的 r、byte2 当 b（结果只差浮点舍入：约两千个像素里有一个，某个分量差 1）
			float g = (float)(*aPixel >> 8 & 255) / 255;
			float b = (float)(*aPixel >> 16 & 255) / 255;


			float h, s, l;
			RGB_to_HSL(r, g, b, &h, &s, &l);
			s *= aSat;
			l *= aLum;
			HSL_to_RGB(h, s, l, &r, &g, &b);

			int aRed = ClampInt(r * 255, 0, 255);  // 原为一句（*ptr = a << 24 | … ，三个 ClampInt 各自移位后用 | 连起来）。测试版 4434C0 第 124／125／126 行 各一个 ClampInt（先算最低位的那个）、第 128 行才合成；1051 447136～447146 最后算的那个（eax）是 << 16 的
			int aGreen = ClampInt(g * 255, 0, 255);
			int aBlue = ClampInt(b * 255, 0, 255);

			*aPixel = a << 24 | aBlue << 16 | aGreen << 8 | aRed;  // [1051] 配合上面互换 r、b
		}
	}
}
void FilterEffectDoWashedOut(MemoryImage* theImage)
{
	FilterEffectDoLumSat(theImage, 1.8f, 0.2f);
}
void FilterEffectDoLessWashedOut(MemoryImage* theImage)
{
	FilterEffectDoLumSat(theImage, 1.2f, 0.3f);
}
void FilterEffectDoWhite(MemoryImage* theImage)  //0x447190
{
	unsigned long* ptr = theImage->mBits;

	for (int y = 0; y < theImage->mHeight; y++)

		for (int x = 0; x < theImage->mWidth; x++)
		{
			unsigned long* aPixel = ptr++;  // [1051] 原为 *ptr++ |= 0x00FFFFFF;。原版 4471B0 mov eax,edx / or dword [eax],0FFFFFFh / … / add edx,4（先取出指针再前进）：分成两句时编出来和原版相同

			*aPixel |= 0x00FFFFFF;
		}

}




Image* FilterEffectCreateImage(Image* theImage, FilterEffect theFilterEffect)  // 传回 Image*：依 0.9.9.1029  //0x4471D0
{
	MemoryImage* aImage = new MemoryImage();
	aImage->mWidth = theImage->mWidth;
	aImage->mHeight = theImage->mHeight;
	// [1051] 原为先存 int aNumBits = theImage->mWidth * theImage->mHeight;。原版 447236、447263、44727A 三处各自重读 mHeight、mWidth 再相乘
	aImage->mBits = new unsigned long[theImage->mWidth * theImage->mHeight + 1];
	aImage->mHasTrans = true;
	aImage->mHasAlpha = true;
	memset(aImage->mBits, 0, theImage->mWidth * theImage->mHeight * 4);
	aImage->mBits[theImage->mWidth * theImage->mHeight] = Sexy::MEMORYCHECK_ID;

	Graphics aMemoryGraphics(aImage);
	aMemoryGraphics.DrawImage(theImage, 0, 0);
	FixPixelsOnAlphaEdgeForBlending(aImage);
	
	switch (theFilterEffect)
	{
	case FilterEffect::FILTER_EFFECT_WASHED_OUT:		FilterEffectDoWashedOut(aImage);		break;
	case FilterEffect::FILTER_EFFECT_LESS_WASHED_OUT:	FilterEffectDoLessWashedOut(aImage);	break;
	case FilterEffect::FILTER_EFFECT_WHITE:				FilterEffectDoWhite(aImage);			break;
	}

	aImage->mBitsChangedCount++;
	aImage->mNumCols = theImage->mNumCols;
	aImage->mNumRows = theImage->mNumRows;
	return aImage;
}


//0x447340
Image* FilterEffectGetImage(Image* theImage, FilterEffect theFilterEffect)
{
	TOD_ASSERT(theFilterEffect >= 0 && theFilterEffect < NUM_FILTER_EFFECTS);  // 断言原文照测试版 443F30

	ImageFilterMap& aFilterMap = gFilterMap[(int)theFilterEffect];
	ImageFilterMap::iterator it = aFilterMap.find(theImage);
	if (it != aFilterMap.end())
	{
		return it->second;
	}


	Image* aImage = FilterEffectCreateImage(theImage, theFilterEffect);
	aFilterMap.insert(ImageFilterMap::value_type(theImage, aImage));
	return aImage;

}

// ======== 档尾的说明 ========
// 正文的行大多照测试版的行号表排，有些地方没有空行可放说明：那些说明写在这里，按函数分段，
// 正文原处的行尾有记号。
//
// ---- RGB_to_HSL ----
// 原为 l = …; if (l <= 0.0f) return; 与 float delta = …; s = delta; if (s <= 0.0f) return; 再接除法（上游的参数是引用）。测试版 443110 的行号：
//        25 一行里存 *l 再和 0 比、26 一行里存 *s 与差值再和 0 比、28 除法（26 与 28 之间隔一行＝大括号）、33 才是 r2＝赋值写在条件里，
//        第二个是 if (… > 0) { 除 } else return;（[1051] 那一条说的“不大于零”的跳转就是这个 else）。独立的函数体两种写法相同
