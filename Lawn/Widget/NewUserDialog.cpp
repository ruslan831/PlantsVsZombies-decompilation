#include "Precompile.h"  //  成段的空行、行尾的说明和档尾的附录是为了让语句大多落在测试版 0.9.9.1029 行号表的行上。增删行数不影响 1051。
#include "NewUserDialog.h"
#include "../../LawnApp.h"
#include "../../Resources.h"
#include "../../SexyAppFramework/WidgetManager.h"
#include "../../SexyAppFramework/memmgr.h"  // 测试版这个单元的来源档清单有 memmgr.h；位置是推测的（放在引入区最后）

//0x45D610
NewUserDialog::NewUserDialog(LawnApp* theApp, bool isRename) : LawnDialog(
	theApp,
	NULL,
	isRename ? Dialogs::DIALOG_RENAMEUSER : Dialogs::DIALOG_CREATEUSER, 
	true, 
	isRename ? _S("RENAME USER") : _S("NEW USER"),  // [1051] 原为 [RENAME_USER]、[NEW_USER]
	_S("Please enter your name:"),  // [1051] 原为 [PLEASE_ENTER_NAME]
	_S(""),  // [1051] 原为 [DIALOG_BUTTON_OK]；原版这里是空字串
	Dialog::BUTTONS_OK_CANCEL)
{
	mApp = theApp;
	mVerticalCenterText = false;

	mNameEditWidget = CreateEditWidget(0, this, this);
	mNameEditWidget->mMaxChars = 12;
	mNameEditWidget->AddWidthCheckFont(FONT_BRIANNETOD16, 220);

	CalcSize(110, 40);
}

NewUserDialog::~NewUserDialog()  //0x45D7E0、0x45D800
{
	delete mNameEditWidget;
}

int NewUserDialog::GetPreferredHeight(int theWidth)
{
	return LawnDialog::GetPreferredHeight(theWidth) + 40;
}

void NewUserDialog::AddedToManager(WidgetManager* theWidgetManager)  //0x45D870  // 说明见档尾（NewUserDialog::AddedToManager）
{
	LawnDialog::AddedToManager(theWidgetManager);

	AddWidget(mNameEditWidget);
	theWidgetManager->SetFocus(mNameEditWidget);
}

void NewUserDialog::RemovedFromManager(WidgetManager* theWidgetManager)  //0x45D8E0
{
	LawnDialog::RemovedFromManager(theWidgetManager);

	RemoveWidget(mNameEditWidget);
}

void NewUserDialog::Resize(int theX, int theY, int theWidth, int theHeight)  //0x45D910
{
	LawnDialog::Resize(theX, theY, theWidth, theHeight);

	mNameEditWidget->Resize(mContentInsets.mLeft + 12, mHeight - 155, mWidth - mContentInsets.mLeft - mContentInsets.mRight - 24, 28);
}

void NewUserDialog::Draw(Graphics* g)  //0x45D970
{
	LawnDialog::Draw(g);
	DrawEditBox(g, mNameEditWidget);
}

void NewUserDialog::EditWidgetText(int theId, const SexyString& theString)  //0x45D9D0
{
	mApp->ButtonDepress(mId + 2000);
}

bool NewUserDialog::AllowChar(int theId, SexyChar theChar)  //0x45D9F0  // 名字照测试版 PDB：（无名）→theId
{
	if (sexyisalnum(theChar) || theChar == _S(' '))
		return true;
	return false;
}

SexyString NewUserDialog::GetName()  //0x45DA20
{
	SexyChar aLastChar = _S(' ');  // [1051] 上游在 aString 之后宣告。原版 45DA59 mov byte [esp+0Fh],20h 在字串建构的存入之间  // 说明见档尾（NewUserDialog::GetName）
	const SexyString& aEditString = mNameEditWidget->mString;
	SexyString aString;

	for (int i = 0; i < (int)aEditString.size(); i++)  // [1051] 原版是有号比较（jl）
	{
		SexyChar aChar = aEditString[i];
		if (aChar == _S(' '))
		{
			if (aChar != aLastChar)
				aString += _S(' ');  // 原为 aString.append(1, _S(' '))，理由见下面 aChar 那一句
		}
		else
			aString += aChar;  // 原为 aString.append(1, aChar)。从原版例外处理表在映像里的先后（看来就是 LTCG 产生函数的次序）推测 GetName 比“直接调用 append(1, ch)”晚一趟编译＝中间多一层被内联掉的调用；operator+=(char) 只调用 append(1, ch)，内联之后机器码不变。有证据的是至少一句，两句都这样写是选的

		aLastChar = aChar;
	}

	if (aString.size() && aString[aString.size() - 1] == _S(' '))
		aString.resize(aString.size() - 1);

	return aString;
}

void NewUserDialog::SetName(const SexyString& theName)
{
	mNameEditWidget->SetText(theName, true);
	mNameEditWidget->mCursorPos = theName.size();
	mNameEditWidget->mHilitePos = 0;
}

// ======== 档尾的说明 ========
// 正文的行大多照测试版的行号表排，有些地方没有空行可放说明：那些说明写在这里，按函数分段，
// 正文原处的行尾有记号。
//
// ---- NewUserDialog::AddedToManager ----
// AddedToManager、RemovedFromManager 上游写在 GetPreferredHeight 的前面；这里照测试版 NewUserDialog.cpp 的行号表：
//        解构函数第 30～32 行、GetPreferredHeight 第 35～37 行、AddedToManager 第 40～45 行、RemovedFromManager 第 48～52 行、Resize 第 55～59 行
//        （测试版把这几个函数和 CheatDialog 的同名函数合并成一份，要照模组符号的次序才分得出谁是谁）。原版没有 GetPreferredHeight 自己的本体，
//        它和这两个函数谁先谁后在映像里看不出来
//
// ---- NewUserDialog::GetName ----
// [1051]原为每次写 mNameEditWidget->mString、if (aChar != ' ') {…} else if (…) {…}。原版 45DA49 在字串建构之前读 [eax+174h]、
// 45DA5E add esi,8Ch 之后都用 [esi+14h]／[esi+18h]（字串的位址存起来）；45DA9B jne 跳到 append(1, aChar)，空白那一支落下来
