#include "Precompile.h"  //  这个档里机器码与测试版 0.9.9.1029 相同的函数，每一句都照测试版行号表的行号排：成段的空行、并到行尾的说明都是为此。增删行数只会让测试版模式的比对多出行号的差别，不影响 1051。
#include "GameObject.h"
#include "../LawnApp.h"



GameObject::GameObject()
{
	mX = 0;  // [1051] 原为 mApp、mBoard 写在最前面。原版 CursorPreview::CursorPreview（438D50）内联的这一段：先写 mX～mHeight 的 0、mVisible 的 1，再写 mApp、mRow、mRenderOrder，最后才读 mApp->mBoard（438D78；mApp 取自 gSexyAppBase）
	mY = 0;
	mWidth = 0;
	mHeight = 0;
	mVisible = true;
	mRow = -1;  // [1051]原为 mApp = gLawnApp; … mBoard = gLawnApp->mBoard;。原版 Zombie::Zombie 522510、Plant::Plant 401B20、SeedBank 48901E 读 [6A9F38h]（gSexyAppBase）
	mRenderOrder = RenderLayer::RENDER_LAYER_TOP;

	mApp = (LawnApp*)gSexyAppBase;
	mBoard = mApp->mBoard;
}

bool GameObject::BeginDraw(Graphics* g)
{
	if (!mVisible)
	{
		return false;
	}
	// [1051] 原为 g->Translate(mX, mY);。原版直接加到成员上（SeedBank::Draw 48979C fild [esi]; fadd [ebp+8]; fstp [ebp+8] …）
	g->mTransX += mX;
	g->mTransY += mY;

	return true;
}

void GameObject::EndDraw(Graphics* g)
{
	g->mTransX -= mX;  // [1051] 原为 g->Translate(-mX, -mY);。原版是浮点减整数（SeedBank::Draw 4897B7 fld [ebp+8]; fisub [esi]; fstp [ebp+8] …）
	g->mTransY -= mY;
}

void GameObject::MakeParentGraphicsFrame(Graphics* g)
{
	g->mTransX -= mX;  // [1051] 原为 g->Translate(-mX, -mY);。原版内联处（Coin::Draw 431980 fld [esp+34h] / fisub [ebp+8]）是浮点减整数，同 EndDraw
	g->mTransY -= mY;
}