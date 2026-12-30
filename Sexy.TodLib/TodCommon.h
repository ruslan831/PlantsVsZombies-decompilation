#pragma once
#include <stdlib.h>
#include <math.h>
#include "../Lawn/LawnCommon.h"
#include "../SexyAppFramework/Common.h"
#include "../SexyAppFramework/SharedImage.h"  // 原为 #include "../SexyAppFramework/ResourceManager.h"。测试版 PDB 的模组档案清单：47 个列出 todcommon.h 的模组里只有 TodCommon、LawnApp、Definition 列出 resourcemanager.h（Res.obj 没有列出 todcommon.h，不计入），sharedimage.h 则每个都有（Trail.obj 也有）；推测 ResourceManager.h 里 ImageRes 等的内联建构函数会让每个单元先建出 std::map 的分配，而 1051 AlmanacDialog.obj 末尾 bad_alloc 三个成员（404220～404260）在 _Allocate<char> 之后，是没有它的样子

struct TodAllocator;
namespace Sexy
{
	class Graphics;
	class SexyMatrix;
	class SexyVector2;
	class XMLParser;  // 上游由 ResourceManager.h 的前置声明提供（Definition.h 用到）；测试版只有 Definition.obj 列出 xmlparser.h。放在这里是推测的
};
using namespace std;
using namespace Sexy;

#define D3DImageFlag_NeedsSanding 0x1000
inline float DEG_TO_RAD(float theDegrees) { return theDegrees * 0.017453292f; }  // 原为 #define DEG_TO_RAD(deg) ((deg) * 0.017453292f)。写成内联函数时传回值多舍入一次成 float，和原版相同（SpawnParticle 51632E fstp / 516332 fld、516368 fstp / 51636C fld）；宏没有这一次（单档实验）
inline float RAD_TO_DEG(float theRadians) { return theRadians * 57.2957763671875f; }  // 原为 #define RAD_TO_DEG(rad) ((rad) * 57.29578f)。和 DEG_TO_RAD 一样写成内联函数：引数先舍入成 float（原版 Plant::FindStarFruitTarget 45F60A fstp dword / 45F611 fld），常数是原版 6793A8h 的 57.2957763671875（＝(float)(180.0f / PI)；【推测】原版怎么写这个常数无从得知）

// #################################################################################################### //

class TodWeightedArray  // 依 0.9.9.1029 的修饰名是 class（下同）
{
public:
    int mItem;
    int mWeight;
};

class TodWeightedGridArray
{
public:
    int mX;
    int mY;
    int mWeight;
};

class TodSmoothArray
{
public:
	int			mItem;
	float		mWeight;
	float		mLastPicked;
	float		mSecondLastPicked;
};

// [1051] 原为 { return theNum <= theMin ? theMin : theNum >= theMax ? theMax : theNum; }。原版 10 处调用全部整个内联、没有函数体
//        （Board::UpdateLevelEndSequence 40C264～40C28A 两个比较都在调用端）。LTCG 把开头的判断拆到调用端之后，?: 的写法剩下的函数体
//        要经暂存的 float 舍入一次（fstp/fld），冷的调用点就不再整个内联（对照建置：4 处只内联第一个比较，其余用 call）；
//        if/return 的写法剩下的函数体没有那一次舍入，10 处都整个内联。整个内联之后两种写法的指令相同（小型 LTCG 实验），结果也相同（NaN 时都回传 num）。
inline float			ClampFloat(float num, float minNum, float maxNum)  // 名字照测试版 PDB：theNum→num、theMin→minNum、theMax→maxNum；位置见第 92～95 行
{
	if (num <= minNum)
	{
		return minNum;
	}
	else if (num >= maxNum)
	{
		return maxNum;
	}
	else
	{
		return num;
	}
}

inline int				FloatRoundToInt(float theFloatValue)  // [1051] 的说明在档尾（第 204～210 行）
{
	if (theFloatValue > 0)
	{
		return (int)(theFloatValue + 0.5f);
	}
	else
	{
		return (int)(theFloatValue - 0.5f);
	}
}

inline int				FloatApproxEqual(float theFloatValue1, float theFloatValue2)  // [1051] 回传型别的说明在第 96～97 行；函数体照测试版的行号写成 if／else（上游是一句 return）  // 名字照测试版 PDB：theFloatVal1→theFloatValue1、theFloatVal2→theFloatValue2
{
	if (fabs(theFloatValue1 - theFloatValue2) < 1e-6f)  // [1051] 原为 FLT_EPSILON；原版的容差是 1e-6（常数在 0x6794B0）
	{
		return true;
	}
	else
	{
		return false;
	}
}
// ClampFloat、FloatRoundToInt、FloatApproxEqual、Distance2D 的位置与换行照测试版 todcommon.h 的行号纪录：
//        ClampFloat 53～67（纪录 54 55 59 61 67）、FloatRoundToInt 69～79（70 71 73 77）、FloatApproxEqual 81～91
//        （82 83 85 89 91）、Distance2D 102～105（103 104 105）（测试版 Board.obj 408190、4081C0、40A700，Projectile.obj 467C10）。测试版在判断与单一句之间
//        有大括号的行，这里照着写；FloatApproxEqual 测试版是 if／else 两个 return（第 85 行 mov eax,1、第 89 行 xor eax,eax、第 91 行 ret），这里同样写；四个函数的纪录都落在测试版的行上。
// [1051] 回传型别原为 bool。原版没有内联的五处调用都拿整个 eax 判断（4721DC call 46C6F0 / add esp,8 / 4721E4 test eax,eax；Projectile::Draw 46E75B 也是），
//        bool 的话调用端是 test al,al、函数体是 mov al,1 / xor al,al；原版是 46C71E mov eax,1 / 46C727 xor eax,eax。
// 1051 的 Board.obj 开头也是 FloatRoundToInt（407AE0）在 Distance2D（407B10）之前。
 
 

inline float			Distance2D(float x1, float y1, float x2, float y2)   
{
	return sqrt((x2 - x1) * (x2 - x1) + (y2 - y1) * (y2 - y1));
}

/*inline*/ int			TodPickFromArray(const int* theArray, int theCount);
int						TodPickFromWeightedArray(TodWeightedArray* theArray, int theCount);
TodWeightedArray*		TodPickArrayItemFromWeightedArray(TodWeightedArray* theArray, int theCount);
TodWeightedGridArray*	TodPickFromWeightedGridArray(TodWeightedGridArray* theArray, int theCount);
float					TodCalcSmoothWeight(float aWeight, float aLastPicked, float aSecondLastPicked);
void					TodUpdateSmoothArrayPick(TodSmoothArray* theArray, int theCount, int thePickIndex);
int						TodPickFromSmoothArray(TodSmoothArray* theArray, int theCount);

// #################################################################################################### //

// 上游在这里定义 class TodResourceManager；这里放在 TodCommon.cpp（它要 ResourceManager.h 的完整定义；只有 TodCommon.cpp 用到）

/*inline*/ bool			TodLoadResources(const std::string& theGroup);
/*inline*/ bool			TodLoadNextResource();
void					TodAddImageToMap(SharedImageRef* theImage, const std::string& thePath);
bool					TodFindImagePath(Image* theImage, std::string& thePath);  // 原为 std::string*；测试版 50D920 是 std::string&

// #################################################################################################### //

/*inline*/ float		TodCurveQuad(float theTime);
/*inline*/ float		TodCurveInvQuad(float theTime);
/*inline*/ float		TodCurveS(float theTime);
/*inline*/ float		TodCurveInvQuadS(float theTime);
/*inline*/ float		TodCurveBounce(float theTime);
float					TodCurveQuadS(float theTime);
float					TodCurveCubic(float theTime);
float					TodCurveInvCubic(float theTime);
float					TodCurveCubicS(float theTime);
float					TodCurvePoly(float theTime, float thePoly);
float					TodCurveInvPoly(float theTime, float thePoly);
float					TodCurvePolyS(float theTime, float thePoly);
float					TodCurveCircle(float theTime);
float					TodCurveInvCircle(float theTime);
float					TodCurveEvaluate(float theTime, float thePositionStart, float thePositionEnd, TodCurves theCurve);
float					TodCurveEvaluateClamped(float theTime, float thePositionStart, float thePositionEnd, TodCurves theCurve);
float					TodAnimateCurveFloatTime(float theTimeStart, float theTimeEnd, float theTimeAge, float thePositionStart, float thePositionEnd, TodCurves theCurve);
float					TodAnimateCurveFloat(int theTimeStart, int theTimeEnd, int theTimeAge, float thePositionStart, float thePositionEnd, TodCurves theCurve);
int						TodAnimateCurve(int theTimeStart, int theTimeEnd, int theTimeAge, int thePositionStart, int thePositionEnd, TodCurves theCurve);

/*inline*/ void			TodScaleTransformMatrix(SexyMatrix3& m, float x, float y, float theScaleX, float theScaleY);
void					TodScaleRotateTransformMatrix(SexyMatrix3& m, float x, float y, float rad, float theScaleX, float theScaleY);
void					SexyMatrix3ExtractScale(const SexyMatrix3& m, float& theScaleX, float& theScaleY);
/*inline*/ void			SexyMatrix3Translation(SexyMatrix3& m, float x, float y);
void					SexyMatrix3Transpose(const SexyMatrix3& m, SexyMatrix3& r);  // r = m ^ T
void					SexyMatrix3Inverse(const SexyMatrix3& m, SexyMatrix3& r);  // r = m ^ -1
void					SexyMatrix3Multiply(SexyMatrix3& m, const SexyMatrix3& l, const SexyMatrix3& r);  // m = l × r
bool					TodIsPointInPolygon(const SexyVector2* thePolygonPoint, int theNumberPolygonPoints, const SexyVector2& theCheckPoint);

void					TodDrawString(Graphics* g, const SexyString& theText, int thePosX, int thePosY, Font* theFont, Color theColor, DrawStringJustification theJustification);
void					TodDrawStringMatrix(Graphics* g, Font* theFont, const SexyMatrix3& theMatrix, const SexyString& theString, const Color& theColor);
void					TodDrawImageScaledF(Graphics* g, Image* theImage, float thePosX, float thePosY, float theScaleX, float theScaleY);
void					TodDrawImageCenterScaledF(Graphics* g, Image* theImage, float thePosX, float thePosY, float theScaleX, float theScaleY);
void					TodDrawImageCelF(Graphics* g, Image* theImageStrip, float thePosX, float thePosY, int theCelCol, int theCelRow);
void					TodDrawImageCelScaled(Graphics* g, Image* theImageStrip, int thePosX, int thePosY, int theCelCol, int theCelRow, float theScaleX, float theScaleY);
void					TodDrawImageCelScaledF(Graphics* g, Image* theImageStrip, float thePosX, float thePosY, int theCelCol, int theCelRow, float theScaleX, float theScaleY);
void					TodDrawImageCelCenterScaledF(Graphics* g, Image* theImageStrip, float thePosX, float thePosY, int theCelCol, float theScaleX, float theScaleY);
void					TodBltMatrix(Graphics* g, Image* theImage, const SexyMatrix3& theTransform, const Rect& theClipRect, const Color& theColor, int theDrawMode, const Rect& theSrcRect);
void					TodMarkImageForSanding(Image* theImage);
void					TodSandImageIfNeeded(Image* theImage);
void					FixPixelsOnAlphaEdgeForBlending(Image* theImage);
// 这里是 TodCommon.cpp 的 static 函数（测试版 50B2D0）
void					Tod_SWTri_AddAllDrawTriFuncs();

SexyString				TodReplaceString(const SexyString& theText, const SexyChar* theStringToFind, const SexyString& theStringToSubstitute);
SexyString				TodReplaceNumberString(const SexyString& theText, const SexyChar* theStringToFind, int theNumber);
int						TodSnprintf(char* theBuffer, int size, const char* theFormat, ...);
int						TodVsnprintf(char* theBuffer, int theSize, const char* theFormat, va_list theArgList);

TodAllocator*			FindGlobalAllocator(int aSize);
void                    FreeGlobalAllocators();

SexyString				TodGetCurrentLevelName();
bool					TodAppHasUsedCheatKeys();
bool					TodAppCloseRequest();
// 下面三个宣告上游写在 LawnApp.h；定义在 TodCommon.cpp，用的是 Reanimator.cpp 与 LawnApp.cpp。测试版 Reanimator.obj 看不到 LawnApp.h（没有它的常量记录），所以宣告在 TodLib 这一边
extern bool (*gAppCloseRequest)();				//[0x69E6A0]
extern bool (*gAppHasUsedCheatKeys)();			//[0x69E6A4]
extern SexyString (*gGetCurrentLevelName)();	//[0x69E69C]  // 同上，上游写在 LawnApp.h：Reanimator.cpp 的 TodTraceAndLog 引数用到它（发行版里 TodTraceAndLog 是空的宏，只有 _DEBUG／BETA_BUILD 的建置会编到）

//====================================================================================================//
/*inline*/ int			RandRangeInt(int theMin, int theMax);
/*inline*/ float		RandRangeFloat(float theMin, float theMax);
inline char				ClampByte(char theNum, char theMin, char theMax)			{ return theNum <= theMin ? theMin : theNum >= theMax ? theMax : theNum; }
inline int				ClampInt(int theNum, int theMin, int theMax)				{ return theNum <= theMin ? theMin : theNum >= theMax ? theMax : theNum; }
 
#define FloatLerp(theStart, theEnd, theFactor) ((theStart) + (theFactor) * ((theEnd) - (theStart)))  // 原为内联函数 inline float FloatLerp(float theStart, float theEnd, float theFactor) { return theStart + theFactor * (theEnd - theStart); }（参数传值）；这里是同名同式的宏：从 1051 的浮点字面常值池推测 BlendTransform、GetTransformAtTime 在 LTCG 第一轮就编译，而标头里的内联函数会让它们延到第二轮  // [1051] 原版没有把参数另存一份（BlendTransform、GetTransformAtTime 里直接用记忆体运算元 fld/fsub/fmul/fadd）；宏的写法编出来相同

Color					GetFlashingColor(int theCounter, int theFlashTime);
/*inline*/ int			ColorComponentMultiply(int theColor1, int theColor2);
Color					ColorsMultiply(const Color& theColor1, const Color& theColor2);
Color					ColorAdd(const Color& theColor1, const Color& theColor2);

inline void				SetBit(uint& theNum, int theIdx, bool theValue = true)		{ if (theValue) theNum |= 1 << theIdx; else theNum &= ~(1 << theIdx); }
inline bool				TestBit(uint theNum, int theIdx)							{ if (theNum & (1 << theIdx)) return true; return false; }  // [1051] 原为 return theNum & (1 << theIdx);。原版的条件判断直接测遮罩（TodFoley::PlayFoleyPitch 里的 test dl,2、and esi,10h），存进 bool 时是 and cl,1：if 形式才两种都对
//#define SetBit(num, idx, val) { if (val) (num) |= 1 << (idx); else (num) &= ~(1 << (idx)); }
//#define TestBit(num, idx) ((num) & (1 - (idx)))

// ======== FloatRoundToInt（第 69～79 行）写成 if／else 的理由
// [1051] 原为 { return theFloatValue > 0 ? theFloatValue + 0.5f : theFloatValue - 0.5f; }（先用 ?: 算出一个浮点数、再转型一次）。
//        原版是两个分支各自转成 int 再汇合：内联之后“结果和 0 比较”用的是存着 0 的暂存器而不是 test——
//        Reanimation::StartBlend 47338F call __ftol2_sse / 473394 cmp eax,esi / jl（esi 存着 0）；?: 的写法是 test eax,eax。
//        观察到的（小型 LTCG 实验）：被判断的值若是“两个定义汇合出来的”（两个 return、或先设常数再有条件改写），
//        和常数 0 的比较会留着常数那个运算元，函数里有零暂存器时就编成 cmp reg,零暂存器；?: 只转型一次，编成 test eax,eax（Reanimator.cpp 单档编译也一样）。
//        两个 return 和 if/else 各自 return 编出来相同，取 if/else；先存进局部变量再 return 时 Reanimation::DrawTrack（472280）和原版不同（对照建置）。结果相同。