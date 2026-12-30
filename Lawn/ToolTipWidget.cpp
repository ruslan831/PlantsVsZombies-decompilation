#include "Precompile.h"  //  成段的空行、行尾的说明和档尾的附录是为了让语句大多落在测试版 0.9.9.1029 行号表的行上。增删行数不影响 1051。
#include "../Resources.h"
#include "ToolTipWidget.h"
#include "../LawnApp.h"  // 测试版 ToolTipWidget.obj 有 LawnApp.h 的 SOUND_EFFECT_VOLUME_FACTOR 记录（S_CONSTANT）
#include "../GameConstants.h"
#include "../Sexy.TodLib/TodCommon.h"
#include "../SexyAppFramework/Font.h"
#include "../Sexy.TodLib/TodStringFile.h"
#include "../SexyAppFramework/memmgr.h"  // 测试版这个单元的来源档清单有 memmgr.h；位置是推测的（放在引入区最后）

using namespace Sexy;





ToolTipWidget::ToolTipWidget()
{
	mX = 0;
	mY = 0;
	mWidth = 0;
	mHeight = 0;
	mVisible = 1;
	mCenter = 0;
	mMinLeft = 0;
	mMaxBottom = BOARD_HEIGHT;
	mGetsLinesWidth = 0;
	mWarningFlashCounter = 0;
}

void ToolTipWidget::GetLines(std::vector<SexyString>& theLines)  //0x51A530
{
	unsigned int aIndexStart = 0;  // 说明见档尾（ToolTipWidget::GetLines）



	unsigned int aIndexInLine = 0;
	int aLineWidth = 0;



	while (aIndexInLine != mLabel.size())
	{
		// [1051] 原为两段写在同一层（加完宽度后回到外层的 aIndexInLine != mLabel.size()）。原版 51A641 加完宽度后 jmp 51A564 直接回到
		//        找单词的循环，只有换行那一支（51A6E6）才判断外层条件：内层再包一个循环，放不下才 break
		while (true)
		{


			while (aIndexInLine < mLabel.size() && mLabel[aIndexInLine] != ' ' && mLabel[aIndexInLine] != '\n')
			{
				aLineWidth += FONT_PICO129->CharWidth(mLabel[aIndexInLine]);
				aIndexInLine++;
			}

			// 原为 if (…放得下…) { 加宽度；aIndexInLine++; } else { break; }。测试版行号表 57 判断、63／64 两句、65 跳回找单词的循环：先 break 再两句
			if (aIndexInLine == mLabel.size() || aLineWidth >= mGetsLinesWidth || mLabel[aIndexInLine] == '\n')
			{
				break;
			}


			aLineWidth += FONT_PICO129->CharWidth(mLabel[aIndexInLine]);
			aIndexInLine++;
		}

		SexyString aLine = mLabel.substr(aIndexStart, aIndexInLine - aIndexStart);  // [1051] aLine 直接写在外层循环体里（不另包一层 { }）：原版 51A6C6～51A6E9 在 delete 之后没有字符串析构的三个重设存入 （_Myres／_Mysize／_Buf[0]），另包一层时每圈都多这三个存入
		theLines.push_back(aLine);

		if (aIndexInLine < mLabel.size() && mLabel[aIndexInLine] == '\n')
		{
			aIndexInLine++;
		}


		while (aIndexInLine < mLabel.size() && mLabel[aIndexInLine] == ' ')
		{
			aIndexInLine++;
		}

		aLineWidth = 0;  // 上游写在 substr 与 push_back 之间；测试版这两句紧接（第 67、68 行）。放在这里时 1051（51A530）的机器码相同；与下一句谁先谁后分不出来
		aIndexStart = aIndexInLine;
	}
}




//0x51A710
void ToolTipWidget::CalculateSize()
{
	std::vector<SexyString> aLines;

	int aTitleWidth = FONT_TINYBOLD->StringWidth(mTitle);
	int aMaxWidth = aTitleWidth;  // [1051] 原版 51A765 在第二次 StringWidth 之前就把标题宽度存进 aMaxWidth 那一格，max 之后 aMaxWidth 留在 ebx （51A773 mov ebx,eax、51A775 lea eax,[ebx-1Eh]）：aMaxWidth 先等于标题宽度，再和警告宽度取 max
	int aWarningWidth = FONT_PICO129->StringWidth(mWarningText);
	aMaxWidth = max(aWarningWidth, aMaxWidth);  // [1051] 原为 max(aTitleWidth, aWarningWidth)、max(aMaxWidth - 30, 100)。原版 51A76B cmp eax,ebx / jle（警告宽度在左边）、 51A778 cmp eax,64h / jge（100 在左边）

	mGetsLinesWidth = max(100, aMaxWidth - 30);
	GetLines(aLines);

	for (int i = 0; i < aLines.size(); i++)
	{
		int aLineWidth = FONT_PICO129->StringWidth(aLines[i]);
		aMaxWidth = max(aMaxWidth, aLineWidth);
	}

	int aHeight = 6;
	if (!mTitle.empty())
	{
		aHeight = FONT_TINYBOLD->GetAscent() + 8;
	}

	if (!mWarningText.empty())
	{
		aHeight += FONT_TINYBOLD->GetAscent() + 2;
	}
	// [1051] 原版 51A831～51A848 与 51A864～51A881 各算一次 size()；
	aHeight += aLines.size() * FONT_PICO129->GetAscent();  //        只算一次（先存进局部变量）时机器码不同
	aHeight += aLines.size() * 2 - 2;  // [1051] 原为 mWidth = aMaxWidth + 10; mHeight = aHeight + aLines.size() * 2 - 2;。原版 51A864～51A881 先算完第二次 size()， 51A885～51A896 才算 mWidth、两个成员一起存入（mWidth 在前）：高度先在 aHeight 里算完

	mWidth = aMaxWidth + 10;
	mHeight = aHeight;


}

void ToolTipWidget::SetLabel(const SexyString& theLabel)  //0x51A8D0
{
	mLabel = TodStringTranslate(theLabel);
	CalculateSize();
}

void ToolTipWidget::SetTitle(const SexyString& theTitle)  //0x51A950
{
	mTitle = TodStringTranslate(theTitle);
	CalculateSize();
}

void ToolTipWidget::SetWarningText(const SexyString& theWarningText)  //0x51A9D0
{
	mWarningText = TodStringTranslate(theWarningText);
	CalculateSize();
}

void ToolTipWidget::Update()  // 原为 ToolTipWidget.h 里的 inline
{
	if (mWarningFlashCounter > 0)
	{
		mWarningFlashCounter--;
	}
}

void ToolTipWidget::Draw(Graphics* g)  //0x51AA50
{
	if (!mVisible)
		return;




	int aPosX = mX;
	if (mCenter)
	{
		aPosX -= mWidth / 2;
	}
	// [1051] 原为 mMinLeft - g->mTransX > aPosX。原版 51AA99 先 fild aPosX、再算另一边，fcompp / test ah,41h / jne（aPosX 在左边）
	if (aPosX < mMinLeft - g->mTransX)
	{
		aPosX = mMinLeft - (int)g->mTransX;
	}
	else if (aPosX + mWidth + g->mTransX > BOARD_WIDTH)
	{
		aPosX = BOARD_WIDTH - (int)g->mTransX - mWidth;  // [1051] 原为 BOARD_WIDTH - g->mTransX - mWidth（浮点相减再截断）。原版 51AADF fld mTransX / call ftol / mov eax,320h / sub eax,ecx / sub eax,esi：先把 mTransX 截断成整数再减（结果为正、mTransX 为正且有小数时大 1）
	}

	int aPosY = mY;
	// [1051] 原为 -g->mTransY > aPosY。原版 51AB06 fild aPosY / fld -mTransY / fcom / test ah,41h / jne（aPosY 在左边）
	if (aPosY < -g->mTransY)
	{
		aPosY = (int)-g->mTransY;
	}
	else if (aPosY + mHeight + g->mTransY > mMaxBottom)  // [1051] 原为 mMaxBottom < mY + mHeight + g->mTransY。原版 51AB22～51AB46 mov eax,[mHeight] / add eax,esi（esi＝aPosY，此时等于 mY）/ fild / fadd mTransY / fild mMaxBottom / fcompp / test ah,5 / jp（mMaxBottom 在右边）
	{
		aPosY = mMaxBottom - (int)g->mTransY - mHeight;
	}

	g->SetColor(Color(255, 255, 200, 255));
	g->FillRect(aPosX, aPosY, mWidth, mHeight);
	g->SetColor(Color::Black);
	g->DrawRect(aPosX, aPosY, mWidth - 1, mHeight - 1);
	aPosY++;

	// [1051] 原为 !mTitle.empty()。原版 51ABB5 cmp [ebp+14h],edi / jbe（比较 size，不是 je）
	if (mTitle.size() > 0)
	{
		g->SetFont(FONT_TINYBOLD);
		int aTitleWidth = FONT_TINYBOLD->StringWidth(mTitle);  // 说明见档尾（ToolTipWidget::Draw）
		int x = aPosX + (mWidth - aTitleWidth) / 2;
		int y = aPosY + FONT_TINYBOLD->GetAscent();
		g->DrawString(mTitle, x, y);

		aPosY += FONT_TINYBOLD->GetAscent() + 2;
	}

	if (mWarningText.size() > 0)  // [1051] 原为 !mWarningText.empty()。原版 51AC13 cmp [ebp+4Ch],edi / jbe（比较 size，不是 je）
	{
		g->SetFont(FONT_PICO129);
		int aWarningWidth = FONT_PICO129->StringWidth(mWarningText);  // [1051] 原为 (mWidth - FONT_PICO129->StringWidth(mWarningText)) / 2。原版 51AC3A mov ecx,eax / mov eax,[ebp+5Ch] / sub eax,ecx：结果先存局部变量
		int x = aPosX + (mWidth - aWarningWidth) / 2;
		int y = aPosY + FONT_PICO129->GetAscent();

		Color aWarningColor(255, 0, 0);
		if (mWarningFlashCounter > 0)
		{
			if (mWarningFlashCounter % 20 < 10)
			{
				aWarningColor = Color(0, 0, 0);
			}
		}

		g->SetColor(aWarningColor);
		g->DrawString(mWarningText, x, y);
		g->SetColor(Color::Black);

		aPosY += FONT_PICO129->GetAscent() + 2;
	}

	std::vector<SexyString> aLines;
	GetLines(aLines);

	g->SetFont(FONT_PICO129);
	for (int i = 0; i < aLines.size(); i++)
	{
		SexyString aLine = aLines[i];
		int aLineWidth = FONT_PICO129->StringWidth(aLine);  // 说明见档尾（ToolTipWidget::Draw #2）
		int x = aPosX + (mWidth - aLineWidth) / 2;
		int y = aPosY + FONT_PICO129->GetAscent();
		g->DrawString(aLine, x, y);

		aPosY += FONT_PICO129->GetAscent() + 2;
	}
}

void ToolTipWidget::FlashWarning()  // 原为 ToolTipWidget.h 里的 inline
{
	mWarningFlashCounter = 70;
}

// ======== 档尾的说明 ========
// 正文的行大多照测试版的行号表排，有些地方没有空行可放说明：那些说明写在这里，按函数分段，
// 正文原处的行尾有记号。
//
// ---- ToolTipWidget::GetLines ----
// 原为 aLineWidth 宣告在最前面。原版 51A54F xor ebp,ebp（aLineWidth）之后 51A554 cmp [ebx+30h],ebp、51A557 mov [esp+10h],ebp
//        用的是 aLineWidth 的 0；测试版 516A2A～516A34 同（第 33 行 xor ebp,ebp、第 37 行 xor esi,esi）。初值都是 0 的变数里
//        最后宣告的那一个和常数 0 合并（单档实验如此）：aLineWidth 写在最后。结果相同
//
// ---- ToolTipWidget::Draw ----
// [1051] 原为 x、y 直接写在 DrawString 的引数里。原版 51ABD3 先调用 StringWidth 算完 x，才调用 GetAscent 算 y（引数由右往左求值时会先 GetAscent）
// [1051] 原为 (mWidth - FONT_TINYBOLD->StringWidth(mTitle)) / 2。原版 51ABD5 mov ecx,eax / mov eax,[ebp+5Ch] / sub eax,ecx：
//        StringWidth 的结果先存局部变量（三处相同，见 51AC3A、51AD92）
//
// ---- ToolTipWidget::Draw #2 ----
// [1051] 原为 x、y 直接写在 DrawString 的引数里。原版 51AD90 先调用 StringWidth 算完 x，才调用 GetAscent 算 y
// [1051] 原为 (mWidth - FONT_PICO129->StringWidth(aLine)) / 2。原版 51AD92 mov ecx,eax / mov eax,[ebp+5Ch] / sub eax,ecx：结果先存局部变量
