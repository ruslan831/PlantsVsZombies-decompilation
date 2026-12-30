#ifndef __LAWNDIALOG_H__
#define __LAWNDIALOG_H__

#include "../../Sexy.TodLib/TodCommon.h"
#include "../../SexyAppFramework/Dialog.h"

// 用 const int，不用宏（理由见 GameConstants.h）
const int DIALOG_HEADER_OFFSET = 45;

class LawnApp;
class LawnDialog;
class Reanimation;
class LawnStoneButton;
class ReanimationWidget;
namespace Sexy
{
	class Checkbox;
	class DialogButton;
	class CheckboxListener;
}

using namespace std;
using namespace Sexy;

class ReanimationWidget : public Widget
{
public:
    LawnApp*				mApp;					//+0x88
    Reanimation*			mReanim;				//+0x8C
    LawnDialog*				mLawnDialog;			//+0x90
    float					mPosX;					//+0x94
    float					mPosY;					//+0x98

public:
	ReanimationWidget();
	// [1051] 原为 virtual ~ReanimationWidget();——原版 457A10 开头是 mov eax,fs:[0] / push -1，
	// this 由调用端放在堆栈上（457A28 mov edi,[esp+1Ch]，结尾 457A7A ret 4）。LTCG 只对“声明里没有写
	// virtual 关键字”的解构函数自订传参（即使它因基类而是虚函数）；写了关键字的一律维持 ecx
	// （小型 LTCG 实验）。所以原版这里没有写 virtual。
	~ReanimationWidget();

	/*inline*/ void			Dispose();
	virtual void			Draw(Graphics*);
	virtual void			Update();
	void					AddReanimation(float x, float y, ReanimationType theReanimationType);
};

class LawnDialog : public Dialog
{
public:
	LawnApp*				mApp;					//+0x150
	int						mButtonDelay;			//+0x154
	ReanimationWidget*		mReanimation;			//+0x158
	bool					mDrawStandardBack;		//+0x15C
	LawnStoneButton*		mLawnYesButton;			//+0x160
	LawnStoneButton*		mLawnNoButton;			//+0x164
	bool					mTallBottom;			//+0x168
	bool					mVerticalCenterText;	//+0x169

public:
	LawnDialog(LawnApp* theApp, Image* theButtonComponentImage, int theId, bool isModal, const SexyString& theDialogHeader, const SexyString& theDialogLines, const SexyString& theDialogFooter, int theButtonMode);
	// [1051] 原为 ~LawnDialog();——原版 456EA0 开头是 push -1 / push 6408F8h / mov eax,fs:[0]，
	// this 用 ecx 传（456EB5 push ecx / 456EB7 mov esi,ecx / 456EB9 mov [esp+4],esi，结尾 456F29 ret）；
	// 卸载小函数先把 this 放进 ecx（mov ecx,[ebp-10h] 或 [ebp+4]）再 jmp 456EA0（6409C3 等 10 处）。声明里写了 virtual 关键字的
	// 解构函数 LTCG 才维持 ecx（小型 LTCG 实验），所以原版这里写了 virtual。
	virtual ~LawnDialog();

	int						GetLeft();
	int						GetWidth();
	int						GetTop();
	virtual void			SetButtonDelay(int theDelay);
	virtual void			Update();
	virtual void			ButtonPress(int theId);
	virtual void			ButtonDepress(int theId);
	virtual void			CheckboxChecked(int theId, bool cheked);
	virtual void			KeyDown(KeyCode theKey);
	virtual void			AddedToManager(WidgetManager* theWidgetManager);
	virtual void			RemovedFromManager(WidgetManager* theWidgetManager);
	virtual void			Resize(int theX, int theY, int theWidth, int theHeight);
	virtual void			Draw(Graphics* g);
	void					CalcSize(int theExtraX, int theExtraY);
};

class GameOverDialog : public LawnDialog
{
public:
	DialogButton*			mMenuButton;

public:
	GameOverDialog(const SexyString& theMessage, bool theShowChallengeName);
	// [1051] 原为 virtual ~GameOverDialog();（原版没有自己的解构函数）

	virtual void			ButtonDepress(int theId);
	virtual void			AddedToManager(WidgetManager* theWidgetManager);
	virtual void			RemovedFromManager(WidgetManager* theWidgetManager);
	virtual void			MouseDrag(int x, int y);
};

#endif
