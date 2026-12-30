#include "Precompile.h"  //  这个档里机器码与测试版 0.9.9.1029 相同的函数，每一句都照测试版行号表的行号排：成段的空行、并到行尾的说明都是为此。增删行数只会让测试版模式的比对多出行号的差别，不影响 1051。
#include <time.h>
#include "Board.h"
#include "../LawnApp.h"
#include "LawnCommon.h"
#include "../Resources.h"
#include "../GameConstants.h"
#include "../Sexy.TodLib/TodCommon.h"
#include "../SexyAppFramework/Font.h"
#include "../../SexyAppFramework/Dialog.h"
#include "../../SexyAppFramework/Checkbox.h"
#include "../SexyAppFramework/memmgr.h"  // 测试版这个单元的来源档清单有 memmgr.h；位置是推测的（放在引入区最后）

int gUserListWidgetColors[][3] = {  //[0x69F274]  上游是 UserDialog.cpp 里的 static；测试版 map 是 LawnCommon.obj 的公开符号 ?gUserListWidgetColors@@3PAY02HA（6A8738）
    {  23,  24,  35 },
    {   0,   0,   0 },
    { 235, 225, 180 },
    { 255, 255, 255 },
    {  20, 180,  15 }
};
int gLawnEditWidgetColors[][4] = {
    { 0,   0,   0,   0 },
    { 0,   0,   0,   0 },
    { 240, 240, 255, 255 },
    { 255, 255, 255, 255 },
    { 0,   0,   0,   255 },
};
int gDebugDayInc;  // 测试版 map 的 ?gDebugDayInc@@3HA 是 LawnCommon.obj 的公开符号（.bss 6B0A48，紧接在 LawnApp.obj 的 gLawnApp 之后，零初值的那一段）；测试版没有任何指令引用它，在档里的位置不明

// 判断在 [theNumber - theRange, theNumber + theRange] 区间内是否存在 theMod 的整数倍数
bool ModInRange(int theNumber, int theMod, int theRange)
{
	theRange = abs(theRange);
	for (int i = theNumber - theRange; i <= theNumber + theRange; i++)
		if (i % theMod == 0) return true;
	return false;
}

// 判断点 (x1, y1) 是否位于点 (x2, y2) 周围的 (theRangeX, theRangeY) 范围内
bool GridInRange(int x1, int y1, int x2, int y2, int theRangeX, int theRangeY)
{
	if (x1 >= x2 - theRangeX && x1 <= x2 + theRangeX && y1 >= y2 - theRangeY && y1 <= y2 + theRangeY)
		return true;
	return false;
}

void TileImageHorizontally(Graphics* g, Image* theImage, int theX, int theY, int theWidth)
{
	while (theWidth > 0)
	{
		int aImageWidth = min(theWidth, theImage->GetWidth());
		g->DrawImage(theImage, theX, theY, Rect(0, 0, aImageWidth, theImage->GetHeight()));
		theX += aImageWidth;
		theWidth -= aImageWidth;
	}
}

void TileImageVertically(Graphics* g, Image* theImage, int theX, int theY, int theHeight)
{
	while (theHeight > 0)
	{
		int aImageHeight = min(theHeight, theImage->GetHeight());
		g->DrawImage(theImage, theX, theY, Rect(0, 0, theImage->GetWidth(), aImageHeight));
		theY += aImageHeight;
		theHeight -= aImageHeight;
	}
}

LawnEditWidget::LawnEditWidget(int theId, EditListener* theListener, Dialog* theDialog) : EditWidget(theId, theListener)
{
    mDialog = theDialog;
    mAutoCapFirstLetter = true;
}

// 上游有空的 LawnEditWidget::~LawnEditWidget() { }（位址 456700）；这里用隐含的解构函数
//        （LawnCommon.h 也没有声明）：测试版 PDB 的字段表 0x6D3C 里 ~LawnEditWidget 是 public virtual compiler-generated，
//        1051 的 456700 与测试版的 5386C0（??_GLawnEditWidget）都是 push esi / mov esi,ecx / call EditWidget::~EditWidget，先写虚表的那一句没有；明确宣告的空解构函数会先写虚表
//        （小型 LTCG 实验如此）。比对时按编译器产生的解构函数符号配到 456700，不在这里写成位址注解，以免误配给下面的 KeyDown


























































//0x456720
void LawnEditWidget::KeyDown(KeyCode theKey)
{
    EditWidget::KeyDown(theKey);

    if (theKey == KeyCode::KEYCODE_ESCAPE)
    {
        mDialog->KeyDown(KeyCode::KEYCODE_ESCAPE);
    }
}

void LawnEditWidget::KeyChar(char theChar)  //0x456760
{
    if (mAutoCapFirstLetter && isalpha(theChar))
    {
        theChar = toupper(theChar);
        mAutoCapFirstLetter = false;
    }

    EditWidget::KeyChar(theChar);
}

EditWidget* CreateEditWidget(int theId, EditListener* theListener, Dialog* theDialog)  // 传回 EditWidget*：依 0.9.9.1029  //0x4567B0
{
    LawnEditWidget* aEditWidget = new LawnEditWidget(theId, theListener, theDialog);
    aEditWidget->SetFont(Sexy::FONT_BRIANNETOD16);
    aEditWidget->SetColors(gLawnEditWidgetColors, EditWidget::NUM_COLORS);
    aEditWidget->mBlinkDelay = 14;

    return aEditWidget;
}

void DrawEditBox(Graphics* g, EditWidget* theWidget)
{
    Rect aDest(theWidget->mX - 8, theWidget->mY - 4, theWidget->mWidth + 16, theWidget->mHeight + 8);
    g->DrawImageBox(aDest, IMAGE_EDITBOX);
}

Checkbox* MakeNewCheckbox(int theId, CheckboxListener* theListener, bool theDefault)  //0x456860
{
    Checkbox* aCheckbox = new Checkbox(Sexy::IMAGE_OPTIONS_CHECKBOX0, Sexy::IMAGE_OPTIONS_CHECKBOX1, theId, theListener);
    aCheckbox->mChecked = theDefault;
    aCheckbox->mHasAlpha = true;
    aCheckbox->mHasTransparencies = true;
    return aCheckbox;
}

















































































//0x4568D0
std::string GetSavedGameName(GameMode theGameMode, int theProfileId)
{
    return GetAppDataFolder() + StrFormat("userdata\\game%d_%d.dat", theProfileId, (int)theGameMode);
}

int GetCurrentDaysSince2000()  //0x456980
{
    __time64_t aNow = _time64(NULL);
    tm aNowTM;
    _localtime64_s(&aNowTM, &aNow);

    int dy = aNowTM.tm_year - 100;
    int dy1 = dy - 1;  // 原为在运算式里写三次 (dy - 1)。测试版 4537D0 第 277 行单独一句 lea esi,[ecx-1]（具名的变量）；这样写时测试版模式的机器码和测试版逐指令相同，编 1051 时和 456980 相同

    int aDays = dy * 365 + dy1 / 400 - dy1 / 100 + dy1 / 4;  // 测试版第 279、281 行是两句；局部变量名是选的，“+ dy1 / 4”放在哪一句行号表分不出

    return aDays + aNowTM.tm_yday + 1;
}
