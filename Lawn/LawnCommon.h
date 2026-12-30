#ifndef __LAWN_COMMON_H__
#define __LAWN_COMMON_H__

#include "../ConstEnums.h"
#include "../SexyAppFramework/Graphics.h"
#include "../../SexyAppFramework/EditWidget.h"

using namespace Sexy;
using namespace std;

class Board;
class LawnStoneButton;
class NewLawnButton;
namespace Sexy
{
	class Dialog;
	class Checkbox;
	class DialogButton;
	class CheckboxListener;
}

class LawnEditWidget : public EditWidget
{
public:
	Dialog*					mDialog;
	bool					mAutoCapFirstLetter;

public:
	LawnEditWidget(int theId, EditListener* theListener, Dialog* theDialog);
	// 上游有 ~LawnEditWidget(); 的声明，这里没有：测试版 PDB 里它是 compiler-generated（隐含的解构函数），见 LawnCommon.cpp 第 75 行

	virtual void			KeyDown(KeyCode theKey);
	virtual void			KeyChar(char theChar);
};

// ====================================================================================================
// ★ 常用逻辑判断
// ====================================================================================================
/*inline*/ bool				ModInRange(int theNumber, int theMod, int theRange = 0);
/*inline*/ bool				GridInRange(int x1, int y1, int x2, int y2, int theRangeX = 1, int theRangeY = 1);

// ====================================================================================================
// ★ 动画、特效与绘制相关
// ====================================================================================================
/*inline*/ void				TileImageHorizontally(Graphics* g, Image* theImage, int theX, int theY, int theWidth);
/*inline*/ void				TileImageVertically(Graphics* g, Image* theImage, int theX, int theY, int theHeight);

// ====================================================================================================
// ★ 控件
// ====================================================================================================
Checkbox*					MakeNewCheckbox(int theId, CheckboxListener* theListener, bool theDefault);
EditWidget*					CreateEditWidget(int theId, EditListener* theListener, Dialog* theDialog);
void						DrawEditBox(Graphics* g, EditWidget* theWidget);

// ====================================================================================================
// ★ 其他
// ====================================================================================================
std::string					GetSavedGameName(GameMode theGameMode, int theProfileId);
int							GetCurrentDaysSince2000();

#endif


