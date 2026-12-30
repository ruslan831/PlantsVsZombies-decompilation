#include "Precompile.h"  //  这个档里机器码与测试版 0.9.9.1029 相同的函数，每一句都照测试版行号表的行号排：成段的空行、并到行尾的说明都是为此。增删行数只会让测试版模式的比对多出行号的差别，不影响 1051。
#include "UserDialog.h"
#include "GameButton.h"
#include "../../LawnApp.h"
#include "../../Resources.h"
#include "../System/ProfileMgr.h"
#include "../System/PlayerInfo.h"
#include "../../SexyAppFramework/ListWidget.h"
#include "../../SexyAppFramework/memmgr.h"  // 测试版这个单元的来源档清单有 memmgr.h；位置是推测的（放在引入区最后）

extern int gUserListWidgetColors[5][3];  //0x69F274  定义在 LawnCommon.cpp（上游是本档的 static，值相同）：测试版 map 的 ?gUserListWidgetColors@@3PAY02HA 是 LawnCommon.obj 的公开符号（6A8738，紧接在 gLawnEditWidgetColors 6A8778 之前）；1051 的 69F274 夹在 PlayerInfo 的 gUserVersion（69F270）与 gPlantDefs（69F2B0）之间＝LawnCommon 的资料回头填 Plant 之前的空隙（照连结次序倒排，LawnCommon 在 Plant 之后才处理）
//     {  23,  24,  35 },
//     {   0,   0,   0 },
//     { 235, 225, 180 },
//     { 255, 255, 255 },
//     {  20, 180,  15 }
// };












//0x51C760
UserDialog::UserDialog(LawnApp* theApp) : LawnDialog(theApp, NULL, Dialogs::DIALOG_USERDIALOG, true, _S("WHO ARE YOU?"), _S(""), _S(""), Dialog::BUTTONS_OK_CANCEL)  // [1051] 标题原为 [WHO_ARE_YOU]
{
	mVerticalCenterText = false;
	mUserList = new ListWidget(0, FONT_BRIANNETOD16, this);
    mUserList->SetColors(gUserListWidgetColors, LENGTH(gUserListWidgetColors));
    mUserList->mDrawOutline = true;
    mUserList->mJustify = ListWidget::JUSTIFY_CENTER;
    mUserList->mItemHeight = 24;
    
    mRenameButton = MakeButton(UserDialog::UserDialog_RenameUser, this, _S("Rename"));  // [1051] 原为 [RENAME_BUTTON]
    mDeleteButton = MakeButton(UserDialog::UserDialog_DeleteUser, this, _S("Delete"));  // [1051] 原为 [DELETE_BUTTON]

    mNumUsers = 0;
    PlayerInfo* aPlayerInfo = theApp->mPlayerInfo;  // 1051 51CA0D 读一次放进 ebp，循环里 51CA8A、51CAA5 不再重读（测试版 518B6B、518BE8、518C03 同）；中间的 AddLine／SetSelect 不改 mPlayerInfo
    if (aPlayerInfo)
    {
        mUserList->SetSelect(mUserList->AddLine(aPlayerInfo->mName, false));
        mNumUsers++;
    }

    const ProfileMap& aMap = theApp->mProfileMgr->GetProfileMap();
    for (ProfileMap::const_iterator anItr = aMap.begin(); anItr != aMap.end(); anItr++)
    {
        if (aPlayerInfo == NULL || anItr->second.mName != aPlayerInfo->mName)  // 原为 if (theApp->mPlayerInfo && 名字 == 名字) { continue; } 之后再 AddLine：测试版 518880 有 operator!=，行号表 61、63、64 没有 continue 那一行
        {
            mUserList->AddLine(anItr->second.mName, false);
            mNumUsers++;
        }
    }

    if (mNumUsers < 8)
    {
        mUserList->AddLine(_S("(Create a New User)"), false);  // [1051] 原为 TodStringTranslate(_S("[CREATE_NEW_USER]"))
    }

    mTallBottom = true;
    CalcSize(210, 270);
}
















//0x51CBC0、0x51CBE0
UserDialog::~UserDialog()
{
    delete mUserList;

    delete mRenameButton;
    delete mDeleteButton;

}

void UserDialog::Resize(int theX, int theY, int theWidth, int theHeight)  //0x51CC80
{
    LawnDialog::Resize(theX, theY, theWidth, theHeight);

    int aListX = GetLeft() + 30;
    int aListY = GetTop() + 4;
    int aListWidth = GetWidth() - 60;






    mUserList->Resize(aListX, aListY, aListWidth, 200);


    mRenameButton->Layout(LayoutFlags::LAY_SameLeft | LayoutFlags::LAY_Above | LayoutFlags::LAY_SameHeight | LayoutFlags::LAY_SameWidth, mLawnYesButton, 0, 0, 0, 0);
    mDeleteButton->Layout(LayoutFlags::LAY_SameLeft | LayoutFlags::LAY_Above | LayoutFlags::LAY_SameHeight | LayoutFlags::LAY_SameWidth, mLawnNoButton, 0, 0, 0, 0);
}

int UserDialog::GetPreferredHeight(int theWidth)  //0x51CD20
{
    return LawnDialog::GetPreferredHeight(theWidth) + 190;
}

void UserDialog::AddedToManager(WidgetManager* theWidgetManager)  //0x51CD40
{
    LawnDialog::AddedToManager(theWidgetManager);

    AddWidget(mUserList);

    AddWidget(mDeleteButton);
    AddWidget(mRenameButton);
}

void UserDialog::RemovedFromManager(WidgetManager* theWidgetManager)  //0x51CDC0
{
    LawnDialog::RemovedFromManager(theWidgetManager);

    RemoveWidget(mUserList);

    RemoveWidget(mDeleteButton);
    RemoveWidget(mRenameButton);
}

SexyString UserDialog::GetSelName()  //0x51CE10
{
    if (mUserList->mSelectIdx < 0 || mUserList->mSelectIdx >= mNumUsers)
    {
        return _S("");
    }


    return mUserList->GetStringAt(mUserList->mSelectIdx);

}











//0x51CE70
void UserDialog::FinishDeleteUser()
{
    int aSelIdx = mUserList->mSelectIdx;
    mUserList->RemoveLine(mUserList->mSelectIdx);

    aSelIdx--;
    if (aSelIdx < 0)
    {
        aSelIdx = 0;
    }

    if (mUserList->GetLineCount() > 1)  // [1051] 原为 > 0
    {
        mUserList->SetSelect(aSelIdx);
    }

    mNumUsers--;

    if (mNumUsers == 7)
    {
        mUserList->AddLine(_S("(Create a New User)"), false);  // [1051] 原为 TodStringTranslate(_S("[CREATE_NEW_USER]"))
    }

}

void UserDialog::FinishRenameUser(const SexyString& theNewName)
{
    int aSelectIdx = mUserList->mSelectIdx;  // [1051] 原为两次都写 mUserList->mSelectIdx。原版（内联在 FinishRenameUserDialog）451410 只读一次 [ecx+0D4h]，451425 push eax 直接传
    if (aSelectIdx < mNumUsers)
    {
        mUserList->SetLine(aSelectIdx, theNewName);
    }
}

void UserDialog::Draw(Graphics* g)  //0x51CF50
{
    LawnDialog::Draw(g);
}

void UserDialog::ListClicked(int theId, int theIdx, int theClickCount)  //0x51CF60
{
    if (theIdx == mNumUsers)
    {
        mApp->DoCreateUserDialog();
    }
    else
    {
        mUserList->SetSelect(theIdx);
        if (theClickCount == 2)  // 左键双击
        {
            mApp->FinishUserDialog(true);
        }
    }
}

void UserDialog::ButtonDepress(int theId)  //0x51CFA0
{
    LawnDialog::ButtonDepress(theId);

    SexyString aSelName = GetSelName();
    if (aSelName.empty())  // [1051] 原为 if (!aSelName.empty()) { switch … }。原版 51CFEF jne 之后 51CFF1～51CFFD 是另一份解构字串再离开（提早 return 的出口）。结果相同
    {
        return;
    }

    switch (theId)
    {
    case UserDialog::UserDialog_DeleteUser: mApp->DoConfirmDeleteUserDialog(aSelName); break;
    case UserDialog::UserDialog_RenameUser: mApp->DoRenameUserDialog(aSelName); break;
    }
}

void UserDialog::EditWidgetText(int theId, const SexyString& theString)  //0x51D060
{
    mApp->ButtonDepress(mId + 2000);
}

bool UserDialog::AllowChar(int theId, SexyChar theChar)  //0x51D080
{
    return sexyisdigit(theChar);
}
