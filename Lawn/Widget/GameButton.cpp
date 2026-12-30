#include "Precompile.h"  //  这个档里机器码与测试版 0.9.9.1029 相同的函数，多数语句排在测试版行号表的行上（例外：DrawStoneButton、GameButton::GameButton、GameButton::Update）；成段的空行、行尾的说明、档尾的附录都是为此。增删行数不影响 1051。
#include "GameButton.h"
#include "../../LawnApp.h"
#include "../../Resources.h"
#include "../../Sexy.TodLib/TodCommon.h"
#include "../../SexyAppFramework/Font.h"
#include "../../SexyAppFramework/SysFont.h"
#include "../../SexyAppFramework/Graphics.h"
#include "../../Sexy.TodLib/TodStringFile.h"
#include "../../SexyAppFramework/WidgetManager.h"
static int gGameButtonColors[][3] = {  // 说明见档尾（gGameButtonColors）
	{0, 0, 0},
	{0, 0, 0},
	{0, 0, 0},
	{255, 255, 255},
	{132, 132, 132},
	{212, 212, 212}};
void DrawStoneButton(Graphics* g, int x, int y, int theWidth, int theHeight, bool isDown, bool isHighLighted, const SexyString& theLabel)  //0x447B00
{
	// [1051] 原为先定义三个图像；原版 447B0D 先读 y（mov ecx,[ebp+0Ch]），之后才读图像：三个坐标先定义
	int aFontX = x;
	int aFontY = y;
	int aImageX = x;
	Image* aLeftImage = Sexy::IMAGE_BUTTON_LEFT;
	Image* aMiddleImage = Sexy::IMAGE_BUTTON_MIDDLE;
	Image* aRightImage = Sexy::IMAGE_BUTTON_RIGHT;


	if (isDown)
	{
		aLeftImage = Sexy::IMAGE_BUTTON_DOWN_LEFT;
		aMiddleImage = Sexy::IMAGE_BUTTON_DOWN_MIDDLE;
		aRightImage = Sexy::IMAGE_BUTTON_DOWN_RIGHT;
		aFontX++;
		aFontY++;
		aImageX++;
	}

	int aRepeat = (theWidth - aLeftImage->mWidth - aRightImage->mWidth) / aMiddleImage->mWidth;

	g->DrawImage(aLeftImage, aImageX, y);
	aImageX += aLeftImage->mWidth;
	// 原为 while (aRepeat > 0) { …; --aRepeat; }。测试版 444080 与 1051 447B00 都是计数回圈：先 test / jle，回圈尾 sub …,1 / jne
	for (int i = 0; i < aRepeat; i++)  //        （测试版 sub ebp,1 / jne；1051 sub dword ptr [esp+14h],1 / jne）；写成 while 时编成 sub / test / jg
	{
		g->DrawImage(aMiddleImage, aImageX, y);
		aImageX += aMiddleImage->mWidth;
	}

	g->DrawImage(aRightImage, aImageX, y);

	if (isHighLighted)  // 原为 g->SetFont(isHighLighted ? …BRIGHTGREENINSET : …GREENINSET);。测试版 444080 两支各自 push 字型（je / push eax / jmp；push ecx）再共用呼叫
	{
		g->SetFont(Sexy::FONT_DWARVENTODCRAFT18BRIGHTGREENINSET);
	}
	else
	{
		g->SetFont(Sexy::FONT_DWARVENTODCRAFT18GREENINSET);
	}

	aFontX += (theWidth - Sexy::FONT_DWARVENTODCRAFT18GREENINSET->StringWidth(theLabel)) / 2 + 1;
	aFontY += (theHeight - Sexy::FONT_DWARVENTODCRAFT18GREENINSET->GetAscent() / 6 - 1 + Sexy::FONT_DWARVENTODCRAFT18GREENINSET->GetAscent()) / 2 - 4;

	g->SetColor(Color::White);
	g->DrawString(theLabel, aFontX, aFontY);
}

//0x447C60
GameButton::GameButton(int theId)
{
	// [1051] 原为 mLabel = ""; mNormalRect = mOverRect = mDownRect = mDisabledRect = Rect(); 以及几个连锁赋值（mButtonImage = mOverImage = … = NULL 等）。
	//        原版没有 assign 的调用（所以也没有例外处理框架），四个 Rect 只有成员建构时清零的那一次（447C9E 起 [esi+0B8h]…[esi+0F4h] 依次写 0）；
	//        之后的写入顺序：[esi]（mApp）、[esi+7Ch]（mId）、[esi+0A0h]（mFont）、[esi+9Ch]（mLabelJustify）、[esi+0A4h]、[esi+0A8h]、[esi+0B4h]、[esi+0ACh]、[esi+0B0h]（五张图）、
	//        [esi+0F8h]、0F9h、0FAh、[esi+1Ah]、19h、18h、[esi+8]、0Ch、10h、14h、[esi+4]、[esi+118h]、[esi+11Ch]…128h（447D13～447D8A）；三个 double 是 fst [esi+100h] / fst [esi+108h] / fstp [esi+110h]。
	//        照框架 ButtonWidget::ButtonWidget 的写法逐个赋值（mIsOver / mIsDown / mDisabled 那一句是由后往前写，是连锁赋值）；只有三个 double 的位置不同：框架和测试版（第 98～100 行）都写在最后，这里写在 mApp 之后（在颜色循环之前，写在哪里编出来都相同：对照建置）。mLabel 建构后本来就是空字串，结果相同。
	mApp = (LawnApp*)gSexyAppBase;
	mOverAlpha = 0;
	mOverAlphaSpeed = 0;
	mOverAlphaFadeInSpeed = 0;
	mId = theId;
	mFont = NULL;
	mLabelJustify = 0;
	mButtonImage = NULL;
	mOverImage = NULL;
	mOverOverlayImage = NULL;
	mDownImage = NULL;
	mDisabledImage = NULL;
	mInverted = false;
	mBtnNoDraw = false;
	mFrameNoDraw = false;
	mIsOver = mIsDown = mDisabled = false;
	mX = 0;
	mY = 0;
	mWidth = 0;
	mHeight = 0;
	mParentWidget = NULL;
	mDrawStoneButton = false;
	mTextOffsetX = 0;
	mTextOffsetY = 0;
	mButtonOffsetX = 0;
	mButtonOffsetY = 0;
	for (int i = 0; i < 6; i++)
	{
		Color aColor(gGameButtonColors[i]);
		mColors[i] = aColor;
	}
}
GameButton::~GameButton()  //0x447DE0
{
	if (mFont) delete mFont;
}

void GameButton::SetFont(Font* theFont)
{
	if (mFont) delete mFont;
	mFont = theFont->Duplicate();
}
bool GameButton::IsButtonDown()  // 位置照测试版：PDB 的宣告次序是 SetFont、IsButtonDown、Draw，行号表在 SetFont 之后空 7 行（第 118～124 行），DrawButtonImage 与 Draw 之间只空 2 行。函数体怎样写没有证据
{ 
	if (mIsDown && mIsOver && !mDisabled && !mBtnNoDraw)
		return true;
	return false;
}
bool GameButton::HaveButtonImage(Image* theImage, const Rect& theRect)  // 原为 static、Rect&。测试版 444210 的修饰名是 ?HaveButtonImage@GameButton@@QAE_NPAVImage@Sexy@@ABV?$TRect@H@3@@Z
{
	return theImage != NULL || theRect.mWidth != 0;
}

void GameButton::DrawButtonImage(Graphics* g, Image* theImage, const Rect& theRect, int x, int y)  //0x447E60  // 名字照测试版 PDB：theX→x、theY→y
{
	if (theRect.mWidth != 0)  // [1051] 原为先算 aPosX / aPosY 两个局部变量。原版 447E6B je 之后两支各自读 [edx+128h] / [edx+124h] 再相加（447E6D～447E82、447E91～447EA4）

		g->DrawImage(mButtonImage, x + mButtonOffsetX, y + mButtonOffsetY, theRect);
	else


		g->DrawImage(theImage, x + mButtonOffsetX, y + mButtonOffsetY);

}

void GameButton::Draw(Graphics* g)  //0x447EC0
{
	if (mBtnNoDraw)
		return;

	// [1051] 原为 bool isDown = IsButtonDown() ^ mInverted;。原版 447EFE mov byte ptr [esp+10h],1 / je / mov [esp+10h],bl 先存 bool，
	// 447F0F xor byte ptr [esp+10h],al（对内存做 ^=）
	bool isDown = IsButtonDown();
	isDown ^= mInverted;

	bool isHighLighted = IsMouseOver();

	if (mDrawStoneButton)
	{
		DrawStoneButton(g, mX, mY, mWidth, mHeight, isDown, isHighLighted, mLabel);
		return;
	}

	g->mTransX += mX;
	g->mTransY += mY;

	if (!mFont && mLabel.size() > 0)
		mFont = new SysFont(mApp, "Arial Unicode MS", 10);

	int aFontX = mTextOffsetX;
	int aFontY = mTextOffsetY;

	if (mFont)
	{
		if (mLabelJustify == GameButton::BUTTON_LABEL_CENTER)
			aFontX += (mWidth - mFont->StringWidth(mLabel)) / 2;
		else if (mLabelJustify == GameButton::BUTTON_LABEL_RIGHT)
			aFontX += mWidth - mFont->StringWidth(mLabel);
		aFontY += (mHeight - mFont->GetAscent() / 6 + mFont->GetAscent() - 1) / 2;
	}




	g->SetFont(mFont);

	if (!isDown)
	{
		if (mDisabled && HaveButtonImage(mDisabledImage, mDisabledRect))
			DrawButtonImage(g, mDisabledImage, mDisabledRect, 0, 0);
		else if (mOverAlpha > 0.0f && HaveButtonImage(mOverImage, mOverRect))
		{
			if (HaveButtonImage(mButtonImage, mNormalRect) && mOverAlpha < 1.0f)  // 未完全过渡结束
				DrawButtonImage(g, mButtonImage, mNormalRect, 0, 0);

			g->SetColorizeImages(true);
			g->SetColor(Color(255, 255, 255, mOverAlpha * 255));
			DrawButtonImage(g, mOverImage, mOverRect, 0, 0);
			g->SetColorizeImages(false);
		}
		else if (isHighLighted && HaveButtonImage(mOverImage, mOverRect))

			DrawButtonImage(g, mOverImage, mOverRect, 0, 0);

		else if (HaveButtonImage(mButtonImage, mNormalRect))
			DrawButtonImage(g, mButtonImage, mNormalRect, 0, 0);

		if (isHighLighted)  // 说明见档尾（GameButton::Draw）
			g->SetColor(mColors[GameButton::COLOR_LABEL_HILITE]);
		else
			g->SetColor(mColors[GameButton::COLOR_LABEL]);

		g->DrawString(StringToSexyStringFast(mLabel), aFontX, aFontY);

		if (isHighLighted && mOverOverlayImage)
		{
			g->SetDrawMode(Graphics::DRAWMODE_ADDITIVE);
			DrawButtonImage(g, mOverOverlayImage, mNormalRect, 0, 0);
			g->SetDrawMode(Graphics::DRAWMODE_NORMAL);
		}
	}
	else
	{
		if (HaveButtonImage(mDownImage, mDownRect))
			DrawButtonImage(g, mDownImage, mDownRect, 0, 0);
		else if (HaveButtonImage(mOverImage, mOverRect))
			DrawButtonImage(g, mOverImage, mOverRect, 1, 1);
		else
			DrawButtonImage(g, mButtonImage, mNormalRect, 1, 1);

		g->SetColor(mColors[GameButton::COLOR_LABEL_HILITE]);
		g->DrawString(StringToSexyStringFast(mLabel), aFontX + 1, aFontY + 1);

		if (isHighLighted && mOverOverlayImage)
		{
			g->SetDrawMode(Graphics::DRAWMODE_ADDITIVE);
			DrawButtonImage(g, mOverOverlayImage, mNormalRect, 0, 0);
			g->SetDrawMode(Graphics::DRAWMODE_NORMAL);
		}
	}

	g->mTransX -= mX;  // [1051] 原为 g->Translate(-mX, -mY);。原版 4482DD～4482EC 两个都是 fld [g+8]／[g+0Ch] / fisub [mX]／[mY] / fstp
	g->mTransY -= mY;
}

void GameButton::SetDisabled(bool isDisabled)  // 说明见档尾（GameButton::SetDisabled）  // 名字照测试版 PDB：theDisabled→isDisabled
{ 
	mDisabled = isDisabled;
}

bool GameButton::IsMouseOver()  //0x448310  [1051] 位址注解原写 448130（数字对调）
{
	if (mIsOver && !mDisabled && !mBtnNoDraw)
	{
		return true;
	}


	return false;

}

void GameButton::Update()  //0x448330
{
	int aMouseX = mApp->mWidgetManager->mLastMouseX, aMouseY = mApp->mWidgetManager->mLastMouseY;  // 说明见档尾（GameButton::Update）


	if (mParentWidget)
	{
		aMouseX -= mParentWidget->mX;  // [1051] 原为 mParentWidget->GetAbsPos()（往上累加所有父层）；原版直接减父层的 mX／mY
		aMouseY -= mParentWidget->mY;
	}

	// [1051] 原为 mIsOver = Rect(mX, mY, mWidth, mHeight).Contains(aMouseX, aMouseY); mIsDown = …->mDownButtons & 5;。原版没有 Rect，成员是边比边读的。
	if (aMouseX >= mX && aMouseX < mX + mWidth && aMouseY >= mY && aMouseY < mY + mHeight)  // 说明见档尾（GameButton::Update #2）
	{
		mIsOver = true;
	}
	else
	{
		mIsOver = false;
	}


	if (mApp->mWidgetManager->mDownButtons & 5)
	{
		mIsDown = true;
	}
	else
	{
		mIsDown = false;
	}



	if (!(mApp->mWidgetManager->mFocusWidget && mApp->mWidgetManager->mFocusWidget == mParentWidget) && mApp->GetDialogCount() > 0)
	{















		mIsDown = false;
		mIsOver = false;
	}

	if (!mIsDown && !mIsOver && mOverAlpha > 0)
	{
		if (mOverAlphaSpeed > 0)  // [1051] 原为 if (mOverAlphaSpeed < 0) { mOverAlpha = 0; return; } 之后递减；原版是下面的写法（速度等于 0 时也归零）
		{
			mOverAlpha -= mOverAlphaSpeed;

			if (mOverAlpha < 0)

				mOverAlpha = 0;
		}
		else
		{
			mOverAlpha = 0;
		}
	}

	else if (mIsOver && mOverAlphaFadeInSpeed > 0 && mOverAlpha < 1)
	{
		if (mOverAlphaFadeInSpeed > 0)
		{
			double& aOverAlpha = mOverAlpha;  // [1051] 原为直接对 mOverAlpha 运算。原版 448442 fld [esi+110h] / 448448 fadd [esi+100h]（先载入 mOverAlphaFadeInSpeed）；经由引用运算时编出来正是这个次序。浮点加法可交换，结果相同
			aOverAlpha += mOverAlphaFadeInSpeed;

			if (aOverAlpha > 1)

				aOverAlpha = 1;
		}
		else
			mOverAlpha = 1;
	}



}
void GameButton::Resize(int theX, int theY, int theWidth, int theHeight)
{ 
	mX = theX;
	mY = theY;
	mWidth = theWidth;
	mHeight = theHeight;
}

void GameButton::SetLabel(const SexyString& theLabel)  //0x448470
{
	mLabel = TodStringTranslate(theLabel);
}

void NewLawnButton::SetLabel(const SexyString& theLabel)  //0x4484E0
{
	mLabel = TodStringTranslate(theLabel);
}

void LawnStoneButton::SetLabel(const SexyString& theLabel)  //0x448550
{
	mLabel = TodStringTranslate(theLabel);
}

void LawnStoneButton::Draw(Graphics* g)  //0x4485C0
{
	if (mBtnNoDraw)
		return;


	// [1051] 原为一句 (mIsDown && mIsOver && !mDisabled) ^ mInverted；原版先算出 bool 再异或（4485DB mov al,1 / 4485DF xor al,al … 4485F4 xor dl,al）
	bool isDown = mIsDown && mIsOver && !mDisabled;
	isDown ^= mInverted;

	DrawStoneButton(g, 0, 0, mWidth, mHeight, isDown, mIsOver, mLabel);
}

LawnStoneButton* MakeButton(int theId, ButtonListener* theListener, const SexyString& theText)  //0x448620
{
	LawnStoneButton* aButton = new LawnStoneButton(NULL, theId, theListener);
	aButton->SetLabel(theText);













	aButton->mTranslateX = 1;
	aButton->mTranslateY = 1;
	aButton->mHasAlpha = true;
	aButton->mHasTransparencies = true;
	aButton->mHeight = 33;
	return aButton;
}


//0x4486C0
NewLawnButton::NewLawnButton(Image* theComponentImage, int theId, ButtonListener* theListener) : DialogButton(theComponentImage, theId, theListener)
{
	mHiliteFont = NULL;
	mTextDownOffsetX = 0;
	mTextDownOffsetY = 0;
	mButtonOffsetX = 0;
	mButtonOffsetY = 0;
	mUsePolygonShape = false;
	SetColor(ButtonWidget::COLOR_BKG, Color::White);
}
void NewLawnButton::Draw(Graphics* g)  //0x448790  // 说明见档尾（NewLawnButton::Draw）
{
	if (mBtnNoDraw)
		return;

	// [1051] 原为一句 (mIsDown && mIsOver && !mDisabled) ^ mInverted；原版先算出 bool 再异或（NewLawnButton::Draw 4487B6 mov bl,1 … 4487BC xor bl,[esi+100h]）
	bool isDown = mIsDown && mIsOver && !mDisabled;
	isDown ^= mInverted;
	int aFontX = mTextOffsetX + mTranslateX;
	int aFontY = mTextOffsetY + mTranslateY;
	if (mFont)
	{
		if (mLabelJustify == ButtonWidget::BUTTON_LABEL_CENTER)
			aFontX += (mWidth - mFont->StringWidth(mLabel)) / 2;
		else if (mLabelJustify == ButtonWidget::BUTTON_LABEL_RIGHT)
			aFontX += mWidth - mFont->StringWidth(mLabel);

		aFontY += (mHeight - mFont->GetAscent() / 6 + mFont->GetAscent() - 1) / 2;
	}
	
	if (!isDown)
	{
		g->SetColorizeImages(true);  // [1051] 上游只写一次，写在 if (!isDown) 之前。原版 448790 的 aFontX 在 edi（4487D0、44881B）；只写一次时 LTCG 把它留在栈上（add [esp+10h]），两个分支开头各写一次才相同。测试版的机器码分不出这两种写法，行记录分得出来：第 444 行＝这个调用连同 if 的判断、第 445 行＝SetColor；另一支的第 492 行没有代码、第 493 行＝SetColor
		g->SetColor(mColors[ButtonWidget::COLOR_BKG]);
		if (mDisabled && HaveButtonImage(mDisabledImage, mDisabledRect))
			DrawButtonImage(g, mDisabledImage, mDisabledRect, mButtonOffsetX, mButtonOffsetY);
		else if (mOverAlpha > 0.0f && HaveButtonImage(mOverImage, mOverRect))
		{
			if (HaveButtonImage(mButtonImage, mNormalRect) && mOverAlpha < 1.0f)  // 未完全过渡结束
				DrawButtonImage(g, mButtonImage, mNormalRect, mButtonOffsetX, mButtonOffsetY);

			g->mColor.mAlpha = mOverAlpha * 255;
			DrawButtonImage(g, mOverImage, mOverRect, mButtonOffsetX, mButtonOffsetY);
		}
		else if ((mIsOver || mIsDown) && HaveButtonImage(mOverImage, mOverRect))
			DrawButtonImage(g, mOverImage, mOverRect, mButtonOffsetX, mButtonOffsetY);
		else if (HaveButtonImage(mButtonImage, mNormalRect))
			DrawButtonImage(g, mButtonImage, mNormalRect, mButtonOffsetX, mButtonOffsetY);

		g->SetColorizeImages(false);
		if (mIsOver)
		{
			if (mHiliteFont) g->SetFont(mHiliteFont); else g->SetFont(mFont);  // 原为 g->SetFont(mHiliteFont ? mHiliteFont : mFont); 一句。测试版 444778～44478B：第 472 行判断 mHiliteFont、474 行只有 mov ecx,edi（g）、476 行 jne、478 行取 mFont 与合并后的 SetFont＝if／else 两支各自 SetFont
			g->SetColor(mColors[ButtonWidget::COLOR_LABEL_HILITE]);
		}
		else
		{
			g->SetFont(mFont);
			g->SetColor(mColors[ButtonWidget::COLOR_LABEL]);
		}
		g->DrawString(mLabel, aFontX, aFontY);
	}
	else
	{
		g->SetColorizeImages(true);  // 见第 441 行的说明
		g->SetColor(mColors[ButtonWidget::COLOR_BKG]);
		if (HaveButtonImage(mDownImage, mDownRect))
			DrawButtonImage(g, mDownImage, mDownRect, mButtonOffsetX + mTranslateX, mButtonOffsetY + mTranslateY);
		else if (HaveButtonImage(mOverImage, mOverRect))
			DrawButtonImage(g, mOverImage, mOverRect, mButtonOffsetX + mTranslateX, mButtonOffsetY + mTranslateY);
		else if (HaveButtonImage(mButtonImage, mNormalRect))  // [1051] 原为无条件的 else
			DrawButtonImage(g, mButtonImage, mNormalRect, mButtonOffsetX + mTranslateX, mButtonOffsetY + mTranslateY);
		g->SetColorizeImages(false);
		if (mHiliteFont) g->SetFont(mHiliteFont); else g->SetFont(mFont);  // 同上。测试版 444878～44488B：第 510 行判断、512 行 mov ecx,edi、514 行 jne、516 行取 mFont 与合并后的 SetFont
		g->SetColor(mColors[ButtonWidget::COLOR_LABEL_HILITE]);
		g->DrawString(mLabel, aFontX + mTextDownOffsetX, aFontY + mTextDownOffsetY);
	}
}

//0x448B70
bool NewLawnButton::IsPointVisible(int x, int y)
{
	if (!mUsePolygonShape)
		return DialogButton::IsPointVisible(x, y);

	if (TodIsPointInPolygon(mPolygonShape, 4, SexyVector2(x, y)))
		return true;
	return false;
}
































//0x448BC0
NewLawnButton* MakeNewButton(int theId, ButtonListener* theListener, const SexyString& theText, Font* theFont, Image* theImageNormal, Image* theImageOver, Image* theImageDown)
{
	NewLawnButton* aButton = new NewLawnButton(NULL, theId, theListener);
	aButton->SetFont(theFont == NULL ? Sexy::FONT_BRIANNETOD12 : theFont);
	aButton->SetLabel(theText);
	aButton->mWidth = theImageNormal->mWidth;
	aButton->mHeight = theImageNormal->mHeight;
	aButton->mButtonImage = theImageNormal;
	aButton->mOverImage = theImageOver;
	aButton->mDownImage = theImageDown;
	aButton->mHasAlpha = true;
	aButton->mHasTransparencies = true;
	// 测试版 445180 第 544 行在两张图片存入之后有一条结果没人用的 cmp（theImageDown 对 theImageOver，次序照原始码）。
	if (theImageDown == theImageOver)  // 说明见档尾（MakeNewButton）
	{
		aButton->mTranslateX = 1;
		aButton->mTranslateY = 1;
	}
	else
	{
		aButton->mTranslateX = 1;
		aButton->mTranslateY = 1;
	}

	return aButton;
}

// ======== 档尾的说明 ========
// 正文的行大多照测试版的行号表排，有些地方没有空行可放说明：那些说明写在这里，按函数分段，
// 正文原处的行尾有记号。
//
// ---- gGameButtonColors ----
// [1051] 原为 static Color gGameButtonColors[6] = { Color(0, 0, 0), … };（要在启动时执行建构式）。原版是 .data 里的整数表：6A1A00 起
//        0,0,0, 0,0,0, 0,0,0, 255,255,255, 132,132,132, 212,212,212（每项 12 字节，没有 alpha），和框架 ButtonWidget.cpp 的 gButtonWidgetColors 相同；
//        GameButton::GameButton 里 447D90 mov ebx,6A1A00 / … / 447D9B call 564410（Color::Color(const int*)：复制三个分量、alpha 设 255）/ 447DBB add ebx,0Ch。数值相同。
//
// ---- GameButton::Update ----
// [1051] 原为 WidgetManager* aManager = mApp->mWidgetManager;，之后都经过 aManager；并且是
//        if ((aManager->mFocusWidget && aManager->mFocusWidget == mParentWidget) || mApp->GetDialogCount() <= 0) { mIsOver = Rect(…).Contains(…); mIsDown = …; }
//        else { mIsOver = false; mIsDown = false; }
//        原版先无条件算出 mIsOver / mIsDown，再在“焦点不在父控件上、而且有对话框”时把两个都清掉（先清 mIsDown、后清 mIsOver）：
//        448359 cmp edx,edi / jl … 448376 mov byte ptr [esi+18h],1；448380 mov [esi+18h],bl；448383 mov eax,[ecx+320h] / test byte ptr [eax+0E8h],5 / je / mov byte ptr [esi+19h],1；
//        44839C mov edx,[ecx+320h] / mov eax,[edx+88h] / cmp eax,ebx / je 4483B0 / cmp eax,ebp / je 4483C4；4483B0 … call edx（GetDialogCount）/ test eax,eax / jle 4483C4；
//        4483BE mov [esi+19h],bl / 4483C1 mov [esi+18h],bl。mApp->mWidgetManager 每次都重新读（448332、448383、44839C），没有放进局部变量。
//        结果相同：Contains 与 mDownButtons & 5 没有副作用，GetDialogCount() 被调用的条件与次数不变（它不读这两个成员）。
//
// ---- GameButton::Update #2 ----
//        而且两个成员都是在两个分支里各写一次（448356 mov edi,[esi+8] / cmp edx,edi / jl 448380；44835D mov ebx,[esi+10h] / add ebx,edi / cmp edx,ebx / jge 44837E；
//        448366 mov edx,[esi+0Ch] / cmp eax,edx / jl；44836D mov edi,[esi+14h] / add edi,edx / cmp eax,edi / jge；448376 mov byte ptr [esi+18h],1 / … / 448380 mov [esi+18h],bl；
//        448389 test byte ptr [eax+0E8h],5 / je 448399 / 448393 mov byte ptr [esi+19h],1 / jmp / 448399 mov [esi+19h],bl）。
//        小型 LTCG 实验试过七种写法：只有这个写法和原版 448330～4483AE 逐条相同。
//
// ---- NewLawnButton::Draw ----
// 原版没有明确宣告的解构函数（是隐含的）：测试版 PDB 的成员记录 ~NewLawnButton 是 public virtual compiler-generated，测试版 map 的 ??_GNewLawnButton 与 ??_GLawnStoneButton 是同一个位址（5386E0）；1051 的删除用解构函数 448770 没有写虚表、直接 call 基底的解构函数，由 NewLawnButton 与 LawnStoneButton 两个虚表共用。上游写了空的函数体：NewLawnButton::~NewLawnButton() { //if (mHiliteFont) delete mHiliteFont; }
//
// ---- GameButton::Draw ----
// [1051] 原为 mColors[isHighLighted ? COLOR_LABEL_HILITE : COLOR_LABEL]（setne / shl / lea 算下标）。原版 4481CE lea eax,[esi+2Ch] / jne / lea eax,[esi+1Ch]：两个地址二选一
// 不写成一句 g->SetColor(isHighLighted ? mColors[…HILITE] : mColors[…LABEL]);：测试版 444B10 第 203 行 test bl,bl、204 行 mov ecx,edi（g）在 je 之前、
//        204／206 行各自 lea / push 再共用呼叫：if／else 两句；1051 4481CC 也是 mov ecx,ebp 在 lea eax,[esi+2Ch] / jne 之前
//
// ---- GameButton::SetDisabled ----
// 上游写在 DrawButtonImage 之后；这里照测试版 GameButton.cpp 的行号表：DrawButtonImage 第 130～139 行、
//        Draw 第 142～239 行、SetDisabled 第 242～244 行、IsMouseOver 第 247～256 行。
//        原版没有 SetDisabled 的本体（全部内联）
//
// ---- MakeNewButton ----
// 之后 4 句存入合并到结尾（第 556 行）＝两支内容相同的 if／else 被合并、只留下比较。写成两支相同的 if／else（行为不变）。
// 1051 448BC0 里没有这个比较（LTCG 删掉了），但两个参数各多一次使用，寄存器分配才和 1051 相同。mOverImage 在 mDownImage 之前、mHasAlpha 与 mHasTransparencies 在 if 之前（测试版第 539～542 行）
