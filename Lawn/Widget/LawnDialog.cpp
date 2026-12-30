#include "Precompile.h"   
#include "../Board.h"
#include "LawnDialog.h"
#include "GameButton.h"
#include "../../LawnApp.h"
#include "../LawnCommon.h"
#include "../../GameConstants.h"  // BOARD_WIDTH／BOARD_HEIGHT 上游经 Board.h → Zombie.h 带进来（见 Board.h）
#include "../../Resources.h"
#include "ChallengeScreen.h"
#include "../../Sexy.TodLib/TodDebug.h"
#include "../../Sexy.TodLib/Reanimator.h"
#include "../../Sexy.TodLib/EffectSystem.h"
#include "../../Sexy.TodLib/TodStringFile.h"
#include "../../SexyAppFramework/ImageFont.h"
#include "../../SexyAppFramework/memmgr.h"  // 测试版这个单元的来源档清单有 memmgr.h；位置是推测的（放在引入区最后）

static int gLawnDialogColors[][3] = { {255, 255, 255}, {255, 255, 0}, {255, 255, 255}, {255, 255, 255}, {255, 255, 255}, {80, 80, 80}, {255, 255, 255} };  //[0x69FA28]  测试版 PDB 的 gLawnDialogColors 是 LawnDialog.obj 模组层级的 S_LDATA32（不在任何函数里）；1051 的 69FA28 在 gPlantDefs（69F2B0～69FA23）之后、LawnCommon 的 gLawnEditWidgetColors（69FA80）之前＝照连结次序倒排时 LawnDialog 的位置（中间只有 69FA24 的 1500，没有指令引用它）















//0x456A80
// 第二个参数依 0.9.9.1029（它交给 Dialog 当按钮的图片；所有呼叫者都传 NULL）
LawnDialog::LawnDialog(LawnApp* theApp, Image* theButtonComponentImage, int theId, bool isModal, const SexyString& theDialogHeader, const SexyString& theDialogLines, const SexyString& theDialogFooter, int theButtonMode) :
	Dialog(NULL, theButtonComponentImage, theId, isModal, theDialogHeader, theDialogLines, _S(""), BUTTONS_NONE)
{
    mApp = theApp;
    mButtonDelay = -1;
    mReanimation = new ReanimationWidget();
    mReanimation->mLawnDialog = this;
    mDrawStandardBack = true;
    mTallBottom = false;
    mVerticalCenterText = true;
    mDialogHeader = TodStringTranslate(theDialogHeader);
    mDialogLines = TodStringTranslate(theDialogLines);
    // [1051] 上游没有这个调用。原版 456BED～456BF6 是 SetColors(69FA28 的 7 色表, 7)；表的内容与框架 Dialog.cpp 的 gDialogColors 相同；名字 gLawnDialogColors 有测试版 PDB 的记录（S_LDATA32，见下一行）
    // 定义与证据见本档开头的 gLawnDialogColors。
    SetColors(gLawnDialogColors, 7);
    SetHeaderFont(Sexy::FONT_DWARVENTODCRAFT24);
    SetLinesFont(Sexy::FONT_DWARVENTODCRAFT15);
    mContentInsets = Insets(36, 35, 46, 36);
    // [1051] 原为这两句写在 mContentInsets 之前；原版在之后（456C4E、456C6A）
    SetColor(0, Color(0xE0, 0xBB, 0x62));
    SetColor(1, Color(0xE0, 0xBB, 0x62));
    mSpaceAfterHeader = 3;  // [1051] 上游没有这一行（沿用 Dialog 建构式的 10）；原版 456C8E 把它设成 3

    if (theButtonMode == 1)
    {
        mLawnYesButton = MakeButton(1000, this, _S("Yes"));  // [1051] 原为 [BUTTON_YES]
        mLawnNoButton = MakeButton(1001, this, _S("No"));  // [1051] 原为 [BUTTON_NO]
    }
    else if (theButtonMode == 2)
    {
        mLawnYesButton = MakeButton(1000, this, _S("Ok"));  // [1051] 原为 [BUTTON_OK]
        mLawnNoButton = MakeButton(1001, this, _S("Cancel"));  // [1051] 原为 [BUTTON_CANCEL]
    }
    else if (theButtonMode == 3)
    {
        mLawnYesButton = MakeButton(1000, this, theDialogFooter);
        mLawnNoButton = NULL;
    }
    else
    {
        mLawnYesButton = NULL;
        mLawnNoButton = NULL;
    }

    mApp->SetCursor(CURSOR_POINTER);
    CalcSize(0, 0);
}
// 断言把 __LINE__ 推进 TodAssertFailed 的参数，所以行号是测试版机器码的一部分；成段的空行是为了排到测试版 0.9.9.1029 的行号上（两个建构函数、Resize、Draw 有几句差一两行，机器码不同的 Update、KeyDown 只对上一部分）。增删行数不影响 1051。
//0x456E80 & 0x456EA0
LawnDialog::~LawnDialog()
{
    if (mReanimation) delete mReanimation;
    if (mLawnYesButton) delete mLawnYesButton;
    if (mLawnNoButton) delete mLawnNoButton;
}

// 内联小函数（名字与参数名是选的），用在四处：把多出来的宽度或高度补到贴图尺寸的倍数；<= 0 取 0，贴图尺寸 <= 0 或整除时不变
//        测试版在解构式（第 85～89 行）与 CalcSize（第 116 行）之间有 26 行没有程式码，放得下一个到处被内联的小函数；
//        测试版与 1051 的 Resize 第二支重读 IMAGE_BUTTON_MIDDLE->mWidth（测试版 453D84、1051 4574F5），
//        两处都拆成几句写、宽度每次直接读时编出来只读一次（对照建置）；两处都经过这个函数时，Resize、CalcSize 与测试版的机器码完全相同
static inline int RoundUpExtra(int theExtra, int theTileSize)
{
    int aRemainder;
    return theExtra <= 0
        ? 0
        : (theTileSize > 0 && (aRemainder = theExtra % theTileSize) != 0)
            ? theExtra - aRemainder + theTileSize
            : theExtra;
}










//0x456F30
void LawnDialog::CalcSize(int theExtraX, int theExtraY)
{
    // 根据边距计算一个最小宽度
    int aWidth = mBackgroundInsets.mLeft + mBackgroundInsets.mRight + mContentInsets.mLeft + mContentInsets.mRight + theExtraX;
    if (mDialogHeader.size() > 0)  // 最小宽度需要额外考虑到标题字符串的宽度
    {
        aWidth += mHeaderFont->StringWidth(mDialogHeader);
    }

    int aImageWidth = Sexy::IMAGE_DIALOG_TOPLEFT->mWidth + Sexy::IMAGE_DIALOG_TOPRIGHT->mWidth + Sexy::IMAGE_DIALOG_TOPMIDDLE->mWidth;  // 对话框贴图的最小宽度
    // 计算最终的宽度
    if (aWidth < aImageWidth)  // 说明见档尾（LawnDialog::CalcSize）
    {
        aWidth = aImageWidth;
    }
    else
    {
        aWidth = aImageWidth + RoundUpExtra(aWidth - aImageWidth, Sexy::IMAGE_DIALOG_TOPMIDDLE->mWidth);  // 说明见档尾（LawnDialog::CalcSize #2）
    }

    int aHeight = mBackgroundInsets.mTop + mBackgroundInsets.mBottom + mContentInsets.mTop + mContentInsets.mBottom + theExtraY + DIALOG_HEADER_OFFSET;  // 根据边距计算一个最小高度
    // 额外考虑到标题字符串的高度
    if (mDialogHeader.size() > 0)
    {
        aHeight += mHeaderFont->GetHeight() - mHeaderFont->GetAscentPadding();  // 说明见档尾（LawnDialog::CalcSize #3）
        aHeight += mSpaceAfterHeader;
    }
    // 对话框宽度和高度额外考虑正文文本
    if (mDialogLines.size() > 0)
    {

        aWidth += Sexy::IMAGE_DIALOG_TOPMIDDLE->mWidth;  // [1051] 原为 += aTopMidWidth。原版 45702B mov eax,[6A762Ch] / 457030 mov ecx,[eax+24h] / 457033 add [esp+8],ecx：重读贴图宽度

        Graphics g;
        g.SetFont(mLinesFont);
        aHeight += GetWordWrappedHeight(&g, aWidth - mBackgroundInsets.mLeft - mBackgroundInsets.mRight - mContentInsets.mLeft - mContentInsets.mRight - 4, mDialogLines, mLinesFont->GetLineSpacing() + mLineSpacingOffset);  // [1051] 原为先存 aBasicWidth。原版 45706C 在 GetLineSpacing 呼叫之后才由 [esp+8] 算宽度：写在引数里
        aHeight += 30;  // 测试版 4540D0 的行号表有第 151 行（+013F）：+ 30 是单独一句（上游写在上一句的末尾）；分成两句时，这里编出来 LTCG 的暂存器分配和 1051 相同
    }
    aHeight += mButtonHeight + 8;  // [1051] 上游没有 + 8（原版 4570D7 lea edi,[edi+ecx+8]）
    // 对话框贴图的最小高度
    // [1051] 原为 aBottomHeight = (mTallBottom ? BIGBOTTOMLEFT : BOTTOMLEFT)->mHeight，最终高度只取余数补齐。原版 4570CE～457101：
    // TOPLEFT 的高度先读进 eax，BOTTOMLEFT（6A77C0）的高度＋eax＋2Dh 存 [esp+0Ch]，mTallBottom 时再算 BIGBOTTOMLEFT（6A74D0）的高度＋eax＋2Dh 覆盖；
    // 45710E～45712F 和宽度那一段同形（超出量 <= 0 取 0、贴图高度 > 0 才补齐余数、最后加回 aImageHeight）
    int aImageHeight = Sexy::IMAGE_DIALOG_TOPLEFT->mHeight + Sexy::IMAGE_DIALOG_BOTTOMLEFT->mHeight + DIALOG_HEADER_OFFSET;
    if (mTallBottom)
    {
        aImageHeight = Sexy::IMAGE_DIALOG_TOPLEFT->mHeight + Sexy::IMAGE_DIALOG_BIGBOTTOMLEFT->mHeight + DIALOG_HEADER_OFFSET;
    }
    // 计算最终的高度
    if (aHeight < aImageHeight)
    {
        aHeight = aImageHeight;
    }
    else
    {
        aHeight = aImageHeight + RoundUpExtra(aHeight - aImageHeight, Sexy::IMAGE_DIALOG_CENTERLEFT->mHeight);  // 说明见档尾（LawnDialog::CalcSize #4）
    }

    Resize(mX, mY, aWidth, aHeight);
}

void LawnDialog::AddedToManager(WidgetManager* theWidgetManager)  //0x457160
{
    Dialog::AddedToManager(theWidgetManager);

    AddWidget(mReanimation);
    if (mLawnYesButton)
    {
        AddWidget(mLawnYesButton);
    }
    if (mLawnNoButton)
    {
        AddWidget(mLawnNoButton);
    }
}

void LawnDialog::RemovedFromManager(WidgetManager* theWidgetManager)  //0x4571B0
{
    Dialog::RemovedFromManager(theWidgetManager);

    if (mLawnYesButton)
    {
        RemoveWidget(mLawnYesButton);
    }
    if (mLawnNoButton)
    {
        RemoveWidget(mLawnNoButton);
    }
    RemoveWidget(mReanimation);
    mReanimation->Dispose();  // 说明见档尾（LawnDialog::RemovedFromManager）
}

int LawnDialog::GetLeft()  // GetLeft、GetWidth、GetTop 三个上游写在解构式之后、CalcSize 之前；测试版行号表三个在第 208～220 行（RemovedFromManager 之后、SetButtonDelay 之前）
{
    return mContentInsets.mLeft + mBackgroundInsets.mLeft;
}

int LawnDialog::GetWidth()
{
    return mWidth - mContentInsets.mLeft - mContentInsets.mRight - mBackgroundInsets.mLeft - mBackgroundInsets.mRight;
}

int LawnDialog::GetTop()
{
    return mContentInsets.mTop + mBackgroundInsets.mTop + 99;
}

void LawnDialog::SetButtonDelay(int theDelay)  //0x457230
{
    mButtonDelay = theDelay;

    if (mLawnYesButton)
    {
        mLawnYesButton->SetDisabled(true);
    }

    if (mLawnNoButton)
    {
        mLawnNoButton->SetDisabled(true);
    }
}

void LawnDialog::Update()  //0x457280
{
    Dialog::Update();
    if (mUpdateCnt == mButtonDelay)  // [1051] 原为 if (!mButtonDelay)
    {
        if (mLawnYesButton) mLawnYesButton->SetDisabled(false);
        if (mLawnNoButton) mLawnNoButton->SetDisabled(false);
    }
    MarkDirty();
}







//0x4572E0
void LawnDialog::ButtonPress(int theId)
{
    mApp->PlaySample(Sexy::SOUND_GRAVEBUTTON);
}

void LawnDialog::ButtonDepress(int theId)  //0x457300
{
    if (mUpdateCnt > mButtonDelay)
    {
        Dialog::ButtonDepress(theId);
    }
}

void LawnDialog::CheckboxChecked(int theId, bool cheked)  //0x457320  // 名字照测试版 PDB：theChecked→cheked
{
    mApp->PlaySample(Sexy::SOUND_BUTTONCLICK);
}

void LawnDialog::KeyDown(KeyCode theKey)  //0x457340
{
    if (mId == DIALOG_PAUSED && mApp->mBoard)
    {
        mApp->mBoard->DoTypingCheck(theKey);
    }

    if (mId != DIALOG_ALMANAC)
    {
        if (theKey == KEYCODE_SPACE || theKey == KEYCODE_RETURN || theKey == 'y' || theKey == 'Y')
        {
            Dialog::ButtonDepress(Dialog::ID_YES);
        }
        else if ((theKey == KEYCODE_ESCAPE || theKey == 'n' || theKey == 'N') && mLawnNoButton)
        {
            Dialog::ButtonDepress(Dialog::ID_NO);
        }
    }
}
void LawnDialog::Resize(int theX, int theY, int theWidth, int theHeight)  //0x4573D0
{
    Dialog::Resize(theX, theY, theWidth, theHeight);

    int aButtonAreaX = mContentInsets.mLeft + mBackgroundInsets.mLeft - 5;
    int aButtonHeight = IMAGE_BUTTON_LEFT->mHeight;  // [1051] 原为三处 Resize 各读 IMAGE_BUTTON_LEFT->mHeight。原版 457420 存进 [esp+20h]，4574B9、4574CF、45752B 都读这一格（虚拟呼叫之后不重读）
    int aButtonAreaY = mHeight - mContentInsets.mBottom - mBackgroundInsets.mBottom - aButtonHeight + 2;
    int aButtonAreaWidth = mWidth - mContentInsets.mRight - mBackgroundInsets.mRight - mBackgroundInsets.mLeft - mContentInsets.mLeft + 8;
    // 按钮贴图限制下，按钮的最小宽度
    int aButtonMinWidth = IMAGE_BUTTON_LEFT->mWidth + IMAGE_BUTTON_RIGHT->mWidth;
    // 按钮区域额外空余的宽度

    int aButtonWidth = aButtonMinWidth + RoundUpExtra((aButtonAreaWidth - 10) / 2 - IMAGE_BUTTON_MIDDLE->mWidth - aButtonMinWidth + 1, IMAGE_BUTTON_MIDDLE->mWidth);  // 说明见档尾（LawnDialog::Resize）

    if (mTallBottom)
    {
        aButtonAreaY += 5;
    }

    if (mLawnYesButton && mLawnNoButton)
    {
        mLawnYesButton->Resize(aButtonAreaX, aButtonAreaY, aButtonWidth, aButtonHeight);
        mLawnNoButton->Resize(aButtonAreaWidth - aButtonWidth + aButtonAreaX, aButtonAreaY, aButtonWidth, aButtonHeight);
    }
    else if (mLawnYesButton)
    {
        int aButtonWidth = aButtonMinWidth + RoundUpExtra(aButtonAreaWidth - IMAGE_BUTTON_MIDDLE->mWidth - aButtonMinWidth + 1, IMAGE_BUTTON_MIDDLE->mWidth);  // 说明见档尾（LawnDialog::Resize #2）

        mLawnYesButton->Resize(aButtonAreaX + (aButtonAreaWidth - aButtonWidth) / 2, aButtonAreaY, aButtonWidth, aButtonHeight);
    }

    if (mReanimation->mReanim)
    {
        mReanimation->Resize(mReanimation->mPosX, mReanimation->mPosY + DIALOG_HEADER_OFFSET, mReanimation->mWidth, mReanimation->mHeight);
    }
}

void LawnDialog::Draw(Graphics* g)  //0x4575A0
{
    if (!mDrawStandardBack)
        return;




    Image* aBottomLeftImage = IMAGE_DIALOG_BOTTOMLEFT;
    Image* aBottomMiddleImage = IMAGE_DIALOG_BOTTOMMIDDLE;
    Image* aBottomRightImage = IMAGE_DIALOG_BOTTOMRIGHT;
    if (mTallBottom)
    {
        aBottomLeftImage = IMAGE_DIALOG_BIGBOTTOMLEFT;
        aBottomMiddleImage = IMAGE_DIALOG_BIGBOTTOMMIDDLE;
        aBottomRightImage = IMAGE_DIALOG_BIGBOTTOMRIGHT;
    }

    int aRepeatX = (mWidth - IMAGE_DIALOG_TOPLEFT->mWidth - IMAGE_DIALOG_TOPRIGHT->mWidth) / IMAGE_DIALOG_TOPMIDDLE->mWidth;  // [1051] 原为先 TOPRIGHT 后 TOPLEFT。原版先减 TOPRIGHT：4575FE mov ecx,[6A735Ch] / 457604 mov eax,[esi+38h] / 457607 sub eax,[ecx+24h] / 45760A mov ebx,[6A74CCh] / 457610 sub eax,[ebx+24h]；照这样写编出来相同。结果相同。
    int aRepeatY = (mHeight - IMAGE_DIALOG_TOPLEFT->mHeight - aBottomLeftImage->mHeight - DIALOG_HEADER_OFFSET) / IMAGE_DIALOG_CENTERLEFT->mHeight;

    int aPosX = 0;
    int aPosY = DIALOG_HEADER_OFFSET;
    g->DrawImage(IMAGE_DIALOG_TOPLEFT, aPosX, aPosY);
    aPosX += IMAGE_DIALOG_TOPLEFT->mWidth;

    for (int i = 0; i < aRepeatX; i++)
    {
        g->DrawImage(IMAGE_DIALOG_TOPMIDDLE, aPosX, aPosY);
        aPosX += IMAGE_DIALOG_TOPMIDDLE->mWidth;
    }

    g->DrawImage(IMAGE_DIALOG_TOPRIGHT, aPosX, aPosY);


    aPosY += IMAGE_DIALOG_TOPRIGHT->mHeight;

    for (int y = 0; y < aRepeatY; y++)
    {
        aPosX = 0; g->DrawImage(IMAGE_DIALOG_CENTERLEFT, aPosX, aPosY);  // 测试版 4542F0 的行号表：DrawImage 在第 368 行（+0106），取 mWidth 在第 369 行（+0111）；为对上行号把 aPosX = 0 并到这一行，并哪两句是选的
        aPosX += IMAGE_DIALOG_CENTERLEFT->mWidth;

        for (int x = 0; x < aRepeatX; x++)
        {
            g->DrawImage(IMAGE_DIALOG_CENTERMIDDLE, aPosX, aPosY);
            aPosX += IMAGE_DIALOG_CENTERMIDDLE->mWidth;
        }

        g->DrawImage(IMAGE_DIALOG_CENTERRIGHT, aPosX, aPosY);


        aPosY += IMAGE_DIALOG_CENTERLEFT->mHeight;
    }
    aPosX = 0;
    g->DrawImage(aBottomLeftImage, aPosX, aPosY);
    aPosX += aBottomLeftImage->mWidth;

    for (int i = 0; i < aRepeatX; i++)
    {
        g->DrawImage(aBottomMiddleImage, aPosX, aPosY);
        aPosX += aBottomMiddleImage->mWidth;
    }

    g->DrawImage(aBottomRightImage, aPosX, aPosY);

    g->DrawImage(IMAGE_DIALOG_HEADER, (mWidth - IMAGE_DIALOG_HEADER->mWidth) / 2 - 5, 0);


    int aFontY = mContentInsets.mTop + mBackgroundInsets.mTop + DIALOG_HEADER_OFFSET;
    if (mDialogHeader.size() > 0)
    {
        int aOffsetY = aFontY - mHeaderFont->GetAscentPadding() + mHeaderFont->GetAscent();

        g->SetFont(mHeaderFont);
        g->SetColor(mColors[Dialog::COLOR_HEADER]);
        WriteCenteredLine(g, aOffsetY, mDialogHeader);
        // [1051] 原为一句里加上 mSpaceAfterHeader（编译器在 GetHeight 之前就读它）。原版 45786C add eax,ebx / 45786E add eax,[esi+12Ch]：调用之后才读
        aFontY = aOffsetY - mHeaderFont->GetAscent() + mHeaderFont->GetHeight();

        aFontY += mSpaceAfterHeader;
    }

    g->SetFont(mLinesFont);
    g->SetColor(mColors[Dialog::COLOR_LINES]);

    int aLinesAreaWidth = mWidth - mContentInsets.mLeft - mContentInsets.mRight - mBackgroundInsets.mLeft - mBackgroundInsets.mRight - 4;
    Rect aRect(mBackgroundInsets.mLeft + mContentInsets.mLeft + 2, aFontY, aLinesAreaWidth, 0);


    if (mVerticalCenterText)
    {
        int aLinesHeight = GetWordWrappedHeight(g, aLinesAreaWidth, mDialogLines, mLinesFont->GetLineSpacing() + mLineSpacingOffset);
        int aLinesAreaHeight = mHeight - mContentInsets.mBottom - mBackgroundInsets.mBottom - mButtonHeight - aFontY - 55;

        if (mTallBottom)
        {
            aLinesAreaHeight -= 36;
        }

        aRect.mY += (aLinesAreaHeight - aLinesHeight) / 2;
    }
    WriteWordWrapped(g, aRect, mDialogLines, mLinesFont->GetLineSpacing() + mLineSpacingOffset, mTextAlign);
}

ReanimationWidget::ReanimationWidget()  //0x4579A0
{
    mApp = (LawnApp*)gSexyAppBase;
    mPosX = 0.0f;
    mPosY = 0.0f;
    mReanim = NULL;
    mMouseVisible = false;
    mClip = false;
    mHasAlpha = true;
    mLawnDialog = NULL;
}


ReanimationWidget::~ReanimationWidget()  //0x4579F0、0x457A10
{
    Dispose();
}

void ReanimationWidget::Dispose()
{
    if (mReanim)
    {
        mApp->mEffectSystem->mReanimationHolder->mReanimations.DataArrayFree(mReanim);
        mReanim = NULL;
    }
}

void ReanimationWidget::AddReanimation(float x, float y, ReanimationType theReanimationType)  //0x457A80
{
    TOD_ASSERT(mReanim == NULL);

    
    mPosX = x;
    mPosY = y;
    mReanim = mApp->mEffectSystem->mReanimationHolder->AllocReanimation(x, y, 0, theReanimationType);
    mReanim->mLoopType = ReanimLoopType::REANIM_LOOP;
    mReanim->mIsAttachment = true;

    if (mReanim->TrackExists("anim_idle"))
    {
        mReanim->SetFramesForLayer("anim_idle");
    }

    Resize(x, y, 10, 10);
}

void ReanimationWidget::Draw(Graphics* g)  //0x457B80
{
    if (mReanim)




        mReanim->Draw(g);
}

void ReanimationWidget::Update()  //0x457BA0
{
    if (!mReanim)
        return;



    mReanim->Update();
    mParent->MarkDirty();  // [1051] 原为 MarkDirty()（标记自己）
}
GameOverDialog::GameOverDialog(const SexyString& theMessage, bool theShowChallengeName) : LawnDialog(  //0x457BC0
    gLawnApp,
    NULL,
    Dialogs::DIALOG_GAME_OVER, 
    true, 
    _S("[GAME_OVER]"), 
    theMessage,
    _S(""), 
    Dialog::BUTTONS_FOOTER)
{
    mMenuButton = NULL;
    mLawnYesButton->SetLabel(_S("[TRY_AGAIN]"));
    if (theShowChallengeName)
    {
        const ChallengeDefinition& aDef = mApp->GetCurrentChallengeDef();
        mDialogHeader = TodStringTranslate(aDef.mChallengeName);
    }

    if (theMessage.size() == 0)
    {
        mContentInsets.mTop += 15;
    }
    CalcSize(0, 0);
    // [1051] 原为 mApp->CenterDialog(this, mWidth, mHeight)（内联之后是经虚表的 call）。原版 457D84 直接 call 4573D0（LawnDialog::Resize），
    Resize((BOARD_WIDTH - mWidth) / 2, (BOARD_HEIGHT - mHeight) / 2, mWidth, mHeight);  //        引数一样是 (800 - mWidth) / 2、(600 - mHeight) / 2、mWidth、mHeight；GameOverDialog 没有覆写 Resize
    mClip = false;

    mMenuButton = MakeButton(1, this, _S("[MAIN_MENU_BUTTON]"));
    mMenuButton->Resize(635 - mX, -10 - mY, 163, 46);

    gLawnApp->mBoard->mShowShovel = false;
    gLawnApp->mBoard->mMenuButton->mBtnNoDraw = true;
}


// [1051] 上游在这里有 GameOverDialog::~GameOverDialog() { delete mMenuButton; }。原版 GameOverDialog 没有自己的解构函数（虚表 668140 第 0 格就是 LawnDialog 的 456E80），mMenuButton 不会被释放
void GameOverDialog::ButtonDepress(int theId)  //0x457E50
{
    if (theId == 1)
    {
        mApp->KillDialog(Dialogs::DIALOG_GAME_OVER);
        mApp->KillBoard();

        if (mApp->IsSurvivalMode())
        {
            mApp->ShowChallengeScreen(ChallengePage::CHALLENGE_PAGE_SURVIVAL);
        }
        else if (mApp->IsPuzzleMode())
        {
            mApp->ShowChallengeScreen(ChallengePage::CHALLENGE_PAGE_PUZZLE);
        }
        else if (mApp->IsAdventureMode())
        {
            mApp->ShowGameSelector();
        }
        else
        {
            mApp->ShowChallengeScreen(ChallengePage::CHALLENGE_PAGE_CHALLENGE);
        }
    }
    else if (theId == Dialog::ID_FOOTER)
    {
        mApp->KillDialog(Dialogs::DIALOG_GAME_OVER);
        mApp->EndLevel();
    }
}

void GameOverDialog::AddedToManager(WidgetManager* theWidgetManager)  //0x457F20
{
    LawnDialog::AddedToManager(theWidgetManager);

    if (mMenuButton)
    {
        AddWidget(mMenuButton);
    }
}

void GameOverDialog::RemovedFromManager(WidgetManager* theWidgetManager)  //0x457F80
{
    LawnDialog::RemovedFromManager(theWidgetManager);

    if (mMenuButton)
    {
        RemoveWidget(mMenuButton);
    }
}

void GameOverDialog::MouseDrag(int x, int y)  //0x457FB0
{
    LawnDialog::MouseDrag(x, y);

    if (mMenuButton)
    {

        mMenuButton->Resize(635 - mX, -10 - mY, 163, 46);
    }
}

// ======== 档尾的说明 ========
// 正文的行大多照测试版的行号表排，有些地方没有空行可放说明：那些说明写在这里，按函数分段，
// 正文原处的行尾有记号。
//
// ---- LawnDialog::CalcSize ----
// [1051] 原为 if (aWidth <= aImageWidth) … else if (aTopMidWidth > 0) { aWidth += …; }。原版 456FA7 cmp edi,ecx / jge（< 才取贴图宽度）；
// 456FB1 sub edi,ecx 先算超出量、456FB3 test edi,edi / jg / xor edi,edi、456FCC add edi,ecx 最后加回贴图宽度
//
// ---- LawnDialog::CalcSize #2 ----
// 原为 if／else if 多句补齐（aWidth += aTopMidWidth - anExtraWidth）。原版 456FC8 sub edi,edx / 456FCA add edi,ebx：
//        先减余数、再加贴图宽度；测试版 4540D0 第 132 行整段补齐（sub、idiv、sub／add、lea）都记在同一行：一个运算式。
//        拆成几句写时，编出来先算 aTopMidWidth 减余数（sub ebx,edx / add edi,ebx）；
//        写成一个 ?: 运算式（RoundUpExtra 里的那个）时保留原版的次序。
//        值和上游的写法相同：超出量 <= 0 取 0，贴图宽度 <= 0 或整除时不变，否则补到下一个倍数
//
//
// ---- LawnDialog::CalcSize #3 ----
// [1051] 原为 aHeight += -GetAscentPadding() + GetHeight() + mSpaceAfterHeader;。原版 45700D sub edi,eax、457016 add edi,eax、457018 add edi,[esi+12Ch]
// 写成两句，不写成三句（aHeight -= GetAscentPadding(); aHeight += GetHeight(); aHeight += mSpaceAfterHeader;）：
//        测试版 4540D0 第 139 行（30 字节）含两次虚呼叫与 sub／add，第 140 行（6 字节）只有 add edi,[esi+12Ch]：两句；
//        写法照框架 Dialog::GetPreferredHeight（Dialog.cpp 第 172、179 行）。值与呼叫次序不变
//
// ---- LawnDialog::CalcSize #4 ----
// 原为 if／else 多句补齐（aHeight += aCenterHeight - anExtraHeight）。原版 457127 sub ecx,edx / 457129 add ecx,ebx：
//        先减余数、再加贴图高度（和宽度那一段相同，见上面）；测试版 4540D0 第 170 行整段补齐记在同一行。
//        拆成几句写时编出来是 sub edi,edx / add ecx,edi（先算 aCenterHeight 减余数）。
//
//
//
//
// ---- LawnDialog::RemovedFromManager ----
// [1051] 原为 mApp->…DataArrayFree(mReanimation->mReanim); mReanimation->mReanim = NULL;。原版 4571F6 mov edi,[esi+158h] 只读一次，
// 457206 mov eax,[edi+88h]（ReanimationWidget::mApp，不是 LawnDialog 的 mApp [esi+150h]），45721B mov [edi+8Ch],0 不重读。两个 mApp 是同一个物件。
// 就是内联的 ReanimationWidget::Dispose()：测试版 PDB 有这个函数，4546D5～4546FA 整段记在第 204 行（一个呼叫）
//
// ---- LawnDialog::Resize ----
// 计算按钮可以拓展的额外宽度（不足中部贴图宽度的部分补充至中部贴图宽度），最终宽度
// 原为 if／else if 多句补齐（aButtonExtraWidth += aBtnMidWidth - anExtraWidth），再 aButtonWidth = aButtonMinWidth + aButtonExtraWidth。
//        原版 457487 sub ecx,edx / 457489 add ecx,ebp：先减余数、再加贴图宽度；45748B 才重读 aButtonMinWidth、457496 lea eax,[ecx+ebp]。
//        拆成几句写时编出来是 sub ebp,edx / add ecx,ebp（先算 aBtnMidWidth - anExtraWidth），和 CalcSize 同一件事，见那边的说明。
//        两处都经过 RoundUpExtra 时，编出来的次序与测试版、原版相同。
//
//
//
//
//
// ---- LawnDialog::Resize #2 ----
// [1051] 原为 aBtnMidWidth。原版 4574F5 mov eax,[6A78F4h] / mov eax,[eax+24h]：这一支重读中部贴图的宽度
// 原为 if／else if 多句补齐（if (<= 0) = 0; else if (宽度 > 0) { int anExtraWidth = …; if (anExtraWidth) += 宽度 - anExtraWidth; }）、
//        再 aButtonWidth = aButtonMinWidth + aButtonExtraWidth。测试版第 318 行把这一支的补齐记在同一行＝一个运算式；
//        原版 4574F5～45752F 和第一段 457451～45748B 同形：两处都经过 RoundUpExtra
 
 
 
