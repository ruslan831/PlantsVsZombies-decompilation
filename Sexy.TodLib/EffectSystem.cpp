#include "Precompile.h"   
#pragma warning(disable:4244 4305 4309)
#include "Trail.h"
#include "TodDebug.h"
#include "Attachment.h"
#include "Reanimator.h"
#include "TodParticle.h"
#include "EffectSystem.h"
#include "../GameConstants.h"
#include "../SexyAppFramework/DDImage.h"
#include "../SexyAppFramework/DDInterface.h"
#include "../SexyAppFramework/D3DInterface.h"
#include "../SexyAppFramework/SexyAppBase.h"  // 上游经由 TodCommon.h → ResourceManager.h 引入（测试版 EffectSystem.obj 列出 sexyappbase.h）；位置是推测的

EffectSystem* gEffectSystem = NULL;  //[0x6A9EB8]

EffectSystem::EffectSystem()  // 原为 EffectSystem.h 里的 inline（初始化列表）：测试版 530780 的行号是每个成员一行
{
	mParticleHolder = NULL;
	mTrailHolder = NULL;
	mReanimationHolder = NULL;
	mAttachmentHolder = NULL;
}

EffectSystem::~EffectSystem()
{
}

void EffectSystem::EffectSystemInitialize()  //0x445330
{
	TOD_ASSERT(!gEffectSystem);
	TOD_ASSERT(!mParticleHolder && !mTrailHolder && !mReanimationHolder && !mAttachmentHolder);


	gEffectSystem = this;
	mParticleHolder = new TodParticleHolder();
	mTrailHolder = new TrailHolder();
	mReanimationHolder = new ReanimationHolder();
	mAttachmentHolder = new AttachmentHolder();

	mParticleHolder->InitializeHolder();
	mTrailHolder->InitializeHolder();
	mReanimationHolder->InitializeHolder();
	mAttachmentHolder->InitializeHolder();
}

void EffectSystem::EffectSystemDispose()  //0x445490
{
	if (mParticleHolder)
	{
		mParticleHolder->DisposeHolder();
		delete mParticleHolder;
		mParticleHolder = NULL;
	}

	if (mTrailHolder)
	{
		mTrailHolder->DisposeHolder();
		delete mTrailHolder;
		mTrailHolder = NULL;
	}

	if (mReanimationHolder)
	{
		mReanimationHolder->DisposeHolder();
		delete mReanimationHolder;
		mReanimationHolder = NULL;
	}

	if (mAttachmentHolder)
	{
		mAttachmentHolder->DisposeHolder();
		delete mAttachmentHolder;
		mAttachmentHolder = NULL;
	}

	gEffectSystem = NULL;
}

void EffectSystem::EffectSystemFreeAll()  //0x4455E0
{
	mParticleHolder->mParticleSystems.DataArrayFreeAll();
	mParticleHolder->mEmitters.DataArrayFreeAll();
	mParticleHolder->mParticles.DataArrayFreeAll();
	mParticleHolder->mParticleListNodeAllocator.FreeAll();  // [1051] 原版 445609 先释放 [+54h]（粒子链表节点）、445631 再释放 [+68h]（发射器链表节点）
	mParticleHolder->mEmitterListNodeAllocator.FreeAll();
	mTrailHolder->mTrails.DataArrayFreeAll();
	mReanimationHolder->mReanimations.DataArrayFreeAll();
	mAttachmentHolder->mAttachments.DataArrayFreeAll();
}

//0x445680
void EffectSystem::ProcessDeleteQueue()
{
	for (TodParticleSystem* aParticle = NULL; mParticleHolder->mParticleSystems.IterateNext(aParticle); )
	{
		if (!aParticle->mDead)
		{
			continue;
		}

		mParticleHolder->mParticleSystems.DataArrayFree(aParticle);
	}

	for (Reanimation* aReanim = NULL; mReanimationHolder->mReanimations.IterateNext(aReanim); )  // [1051] 原版的顺序是 粒子 → 动画 → 轨迹 → 附着物（原为 粒子 → 轨迹 → 动画）
	{
		if (!aReanim->mDead)
		{
			continue;
		}

		mReanimationHolder->mReanimations.DataArrayFree(aReanim);
	}

	for (Trail* aTrail = NULL; mTrailHolder->mTrails.IterateNext(aTrail); )
	{
		if (!aTrail->mDead)
		{
			continue;
		}

		mTrailHolder->mTrails.DataArrayFree(aTrail);
	}

	for (Attachment* aAttachment = NULL; mAttachmentHolder->mAttachments.IterateNext(aAttachment); )
	{
		if (!aAttachment->mDead)
		{
			continue;
		}

		mAttachmentHolder->mAttachments.DataArrayFree(aAttachment);
	}
}
// 成段的空行让断言和大部分语句落在测试版行号表的行上：TOD_ASSERT 把 __LINE__ 推进 TodAssertFailed 的参数，行号是测试版机器码的一部分。删掉这些空行不影响 1051。
void EffectSystem::Update()  //0x445890
{
	for (TodParticleSystem* aParticle = NULL; mParticleHolder->mParticleSystems.IterateNext(aParticle); )
	{
		if (!aParticle->mIsAttachment)
		{
			aParticle->Update();
		}
	}

	for (Reanimation* aReanim = NULL; mReanimationHolder->mReanimations.IterateNext(aReanim); )  // [1051] 原版的顺序是 粒子 → 动画 → 轨迹（原为 粒子 → 轨迹 → 动画）
	{
		if (!aReanim->mIsAttachment)
		{
			aReanim->Update();
		}
	}

	for (Trail* aTrail = NULL; mTrailHolder->mTrails.IterateNext(aTrail); )
	{
		if (!aTrail->mIsAttachment)

			aTrail->Update();
	}



}
static TriVertex		gTodVertexReservoir[64];   
static unsigned int		gTodVertexReservoirUsed = 0;  //[0x6A9EBC]  1051 的位址：Tod_leClip／reClip／teClip／beClip／clipShape（445D00 起）读写 [6A9EBC]，紧接在 gEffectSystem（6A9EB8）之后；测试版 6B0514（gEffectSystem 6B0510 之后）
static int FixedFloor(int x)
{
	if (x > 0)
		return x & 0xFFFF0000;
	else
		return (x & 0xFFFF0000) - 0x10000;
}
static inline void Tod_Tod_lClip(TriVertex& dst, const TriVertex& on, const TriVertex& off, const float edge)  //0x4459B0
{
	float delta = (edge - off.x) / (on.x - off.x);
	dst.x = off.x + (on.x - off.x) * delta;
	dst.y = off.y + (on.y - off.y) * delta;
	dst.u = off.u + (on.u - off.u) * delta;
	dst.v = off.v + (on.v - off.v) * delta;
	dst.color =
		((int)((off.color >> 24 & 0xff) + ((on.color >> 24 & 0xff) - (off.color >> 24 & 0xff)) * delta) << 24) |
		((int)((off.color >> 16 & 0xff) + ((on.color >> 16 & 0xff) - (off.color >> 16 & 0xff)) * delta) << 16) |
		((int)((off.color >>  8 & 0xff) + ((on.color >>  8 & 0xff) - (off.color >>  8 & 0xff)) * delta) << 8) |
		((int)((off.color       & 0xff) + ((on.color       & 0xff) - (off.color       & 0xff)) * delta));
}
static inline void rClip(TriVertex& dst, const TriVertex& on, const TriVertex& off, const float edge)
{
	float delta = (edge - off.x) / (on.x - off.x);
	dst.x = off.x + (on.x - off.x) * delta;
	dst.y = off.y + (on.y - off.y) * delta;
	dst.u = off.u + (on.u - off.u) * delta;
	dst.v = off.v + (on.v - off.v) * delta;
	dst.color =
		((int)((off.color >> 24 & 0xff) + ((on.color >> 24 & 0xff) - (off.color >> 24 & 0xff)) * delta) << 24) |
		((int)((off.color >> 16 & 0xff) + ((on.color >> 16 & 0xff) - (off.color >> 16 & 0xff)) * delta) << 16) |
		((int)((off.color >>  8 & 0xff) + ((on.color >>  8 & 0xff) - (off.color >>  8 & 0xff)) * delta) << 8) |
		((int)((off.color       & 0xff) + ((on.color       & 0xff) - (off.color       & 0xff)) * delta));
}
static inline void Tod_tClip(TriVertex& dst, const TriVertex& on, const TriVertex& off, const float edge)  //0x445B50
{
	float delta = (edge - off.y) / (on.y - off.y);
	dst.x = off.x + (on.x - off.x) * delta;
	dst.y = off.y + (on.y - off.y) * delta;
	dst.u = off.u + (on.u - off.u) * delta;
	dst.v = off.v + (on.v - off.v) * delta;
	dst.color = 
		((int)((off.color >> 24 & 0xff) + ((on.color >> 24 & 0xff) - (off.color >> 24  & 0xff)) * delta) << 24) |
		((int)((off.color >> 16 & 0xff) + ((on.color >> 16 & 0xff) - (off.color >> 16  & 0xff)) * delta) << 16) |
		((int)((off.color >>  8 & 0xff) + ((on.color >>  8 & 0xff) - (off.color >>  8  & 0xff)) * delta) <<  8) |
		((int)((off.color       & 0xff) + ((on.color       & 0xff) - (off.color        & 0xff)) * delta));
}
static inline void Tod_bClip(TriVertex& dst, const TriVertex& on, const TriVertex& off, const float edge)
{
	float delta = (edge - off.y) / (on.y - off.y);
	dst.x = off.x + (on.x - off.x) * delta;
	dst.y = off.y + (on.y - off.y) * delta;
	dst.u = off.u + (on.u - off.u) * delta;
	dst.v = off.v + (on.v - off.v) * delta;
	dst.color = 
		((int)((off.color >> 24 & 0xff) + ((on.color >> 24 & 0xff) - (off.color >> 24  & 0xff)) * delta) << 24) |
		((int)((off.color >> 16 & 0xff) + ((on.color >> 16 & 0xff) - (off.color >> 16  & 0xff)) * delta) << 16) |
		((int)((off.color >>  8 & 0xff) + ((on.color >>  8 & 0xff) - (off.color >>  8  & 0xff)) * delta) <<  8) |
		((int)((off.color       & 0xff) + ((on.color       & 0xff) - (off.color        & 0xff)) * delta));
}
static inline unsigned int Tod_leClip(TriVertex** src, TriVertex** dst, const float edge)  //0x445D00
{
	TriVertex** _dst = dst;

	for (TriVertex** v = src; *v; ++v)
	{
		TriVertex* cur = *v;
		TriVertex* nex = *(v + 1) ? *(v + 1) : *src;

		switch ((cur->x < edge ? 1 : 0) | (nex->x < edge ? 2 : 0))
		{
		case 0:
			*dst = *v;
			++dst;
			break;
		case 1:
		{
			TriVertex& tmp = gTodVertexReservoir[gTodVertexReservoirUsed++];
			Tod_Tod_lClip(tmp, *nex, *cur, edge);
			*dst = &tmp;
			++dst;
			break;
		}
		case 2:
		{
			*dst = *v;
			++dst;
			TriVertex& tmp = gTodVertexReservoir[gTodVertexReservoirUsed++];
			Tod_Tod_lClip(tmp, *cur, *nex, edge);
			*dst = &tmp;
			++dst;
			break;
		}
		}
	}
	*dst = 0;
	return static_cast<int>(dst - _dst);
}
static inline unsigned int Tod_reClip(TriVertex** src, TriVertex** dst, const float edge)  //0x445E00
{
	TriVertex** _dst = dst;

	for (TriVertex** v = src; *v; ++v)
	{
		TriVertex* cur = *v;
		TriVertex* nex = *(v + 1) ? *(v + 1) : *src;

		switch ((cur->x > edge ? 1 : 0) | (nex->x > edge ? 2 : 0))
		{
		case 0:
			*dst = *v;
			++dst;
			break;
		case 1:
		{
			TriVertex& tmp = gTodVertexReservoir[gTodVertexReservoirUsed++];
			rClip(tmp, *nex, *cur, edge);
			*dst = &tmp;
			++dst;
			break;
		}
		case 2:
		{
			*dst = *v;
			++dst;
			TriVertex& tmp = gTodVertexReservoir[gTodVertexReservoirUsed++];
			rClip(tmp, *cur, *nex, edge);
			*dst = &tmp;
			++dst;
			break;
		}
		}
	}
	*dst = 0;
	return static_cast<int>(dst - _dst);
}
static inline unsigned int Tod_teClip(TriVertex** src, TriVertex** dst, const float edge)  //0x445F00
{
	TriVertex** _dst = dst;

	for (TriVertex** v = src; *v; ++v)
	{
		TriVertex* cur = *v;
		TriVertex* nex = *(v + 1) ? *(v + 1) : *src;

		switch ((cur->y < edge ? 1 : 0) | (nex->y < edge ? 2 : 0))
		{
		case 0:
			*dst = *v;
			++dst;
			break;
		case 1:
		{
			TriVertex& tmp = gTodVertexReservoir[gTodVertexReservoirUsed++];
			Tod_tClip(tmp, *nex, *cur, edge);
			*dst = &tmp;
			++dst;
			break;
		}
		case 2:
		{
			*dst = *v;
			++dst;
			TriVertex& tmp = gTodVertexReservoir[gTodVertexReservoirUsed++];
			Tod_tClip(tmp, *cur, *nex, edge);
			*dst = &tmp;
			++dst;
			break;
		}
		}
	}
	*dst = 0;
	return static_cast<int>(dst - _dst);
}
static inline unsigned int Tod_beClip(TriVertex** src, TriVertex** dst, const float edge)  //0x446000
{
	TriVertex** _dst = dst;

	for (TriVertex** v = src; *v; ++v)
	{
		TriVertex* cur = *v;
		TriVertex* nex = *(v + 1) ? *(v + 1) : *src;

		switch ((cur->y > edge ? 1 : 0) | (nex->y > edge ? 2 : 0))
		{
		case 0:
			*dst = *v;
			++dst;
			break;
		case 1:
		{
			TriVertex& tmp = gTodVertexReservoir[gTodVertexReservoirUsed++];
			Tod_bClip(tmp, *nex, *cur, edge);
			*dst = &tmp;
			++dst;
			break;
		}
		case 2:
		{
			*dst = *v;
			++dst;
			TriVertex& tmp = gTodVertexReservoir[gTodVertexReservoirUsed++];
			Tod_bClip(tmp, *cur, *nex, edge);
			*dst = &tmp;
			++dst;
			break;
		}
		}
	}
	*dst = 0;
	return static_cast<int>(dst - _dst);
}
static inline int Tod_clipShape(TriVertex** dst, TriVertex* src, const float left, const float right, const float top, const float bottom)  //0x446100
{
	gTodVertexReservoirUsed = 0;

	TriVertex* buf[64];
	TriVertex* ptr[4];
	ptr[0] = src;
	ptr[1] = src + 1;
	ptr[2] = src + 2;
	ptr[3] = 0;

	if (Tod_leClip(ptr, buf, left) < 3)
		return 0;
	if (Tod_reClip(buf, dst, right) < 3)
		return 0;
	if (Tod_teClip(dst, buf, top) < 3)
		return 0;
	return Tod_beClip(buf, dst, bottom);
}
TodTriangleGroup::TodTriangleGroup()  //0x4461B0
{
	mImage = NULL;  // 说明见档尾（TodTriangleGroup::TodTriangleGroup）
	mTriangleCount = 0;
	mDrawMode = Graphics::DRAWMODE_NORMAL;
}

//0x4461F0
void TodTriangleGroup::DrawGroup(Graphics* g)
{
	// 原为 if (mImage && mTriangleCount) { … } 包住整个函数体。测试版 441FD0 的行号：405 左大括号、406 比 mImage、411 比 mTriangleCount、
	//        416 Is3DAccelerated，最后一句 439 紧接着函数的右大括号 440——两个各自提早 return 的 if（各占 if／{／return／}／空行 五行）。逻辑相同
	if (mImage == NULL)
	{
		return;
	}

	if (mTriangleCount == 0)
	{
		return;
	}

	if (!gSexyAppBase->Is3DAccelerated() && mDrawMode == Graphics::DRAWMODE_ADDITIVE)
		gTodTriangleDrawAdditive = true;
	TodSandImageIfNeeded(mImage);

	if (DDImage::Check3D(g->mDestImage))
	{
		DDImage* anImage = (DDImage*)g->mDestImage;
		mImage->mDrawn = true;
		anImage->mDDInterface->mD3DInterface->DrawTrianglesTex(mVertArray, mTriangleCount, Color::White, mDrawMode, mImage, 0.0f, 0.0f, g->mLinearBlend);
	}
	else
	{
		g->mDestImage->BltTrianglesTex(mImage, mVertArray, mTriangleCount, Rect(0, 0, BOARD_WIDTH, BOARD_HEIGHT), Color::White, mDrawMode, 0.0f, 0.0f, g->mLinearBlend);
	}

	mTriangleCount = 0;
	gTodTriangleDrawAdditive = false;
}













//0x446300
void TodTriangleGroup::AddTriangle(Graphics* g, Image* theImage, const SexyMatrix3& theMatrix, const Rect& theClipRect, const Color& theColor, int theDrawMode, const Rect& theSrcRect)
{
	TOD_ASSERT(theImage != NULL);

	if (mTriangleCount > 0)
	{
		if (mDrawMode != theDrawMode || mImage != theImage)
		{
			DrawGroup(g);
		}
	}
	mImage = theImage;
	mDrawMode = theDrawMode;

	SexyVector2 p[4];
	float x = -theSrcRect.mWidth * 0.5f;
	float y = -theSrcRect.mHeight * 0.5f;
	p[0].x = x;
	p[0].y = y;
	p[1].x = x;
	p[1].y = y + theSrcRect.mHeight;
	p[2].x = x + theSrcRect.mWidth;
	p[2].y = y;
	p[3].x = x + theSrcRect.mWidth;
	p[3].y = y + theSrcRect.mHeight;
	SexyVector2 tp[4];

	for (int i = 0; i < 4; i++)
	{
		tp[i] = theMatrix * p[i];
		tp[i].x -= 0.5f;
		tp[i].y -= 0.5f;
	}

	TOD_ASSERT(theSrcRect.mX >= 0 && theSrcRect.mWidth >=0 && theSrcRect.mX + theSrcRect.mWidth <= mImage->mWidth);  // 断言原文照测试版 442090
	TOD_ASSERT(theSrcRect.mY >= 0 && theSrcRect.mHeight >=0 && theSrcRect.mY + theSrcRect.mHeight <= mImage->mHeight);  // 断言原文照测试版 442090

	float aOneOverWidth = 1.0f / mImage->mWidth;
	float aOneOverHeight = 1.0f / mImage->mHeight;
	float aTexX1 = aOneOverWidth * theSrcRect.mX;

	float aTexY1 = aOneOverHeight * theSrcRect.mY;
	float aTexX2 = aOneOverWidth * (theSrcRect.mX + theSrcRect.mWidth);
	float aTexY2 = aOneOverHeight * (theSrcRect.mY + theSrcRect.mHeight);









	unsigned int aTexColor = theColor.ToInt();

	bool aNoClipping = false;
	// 原为 TriVertex aVertBuffer[2][3];（预设建构函式 color = 0，6 个顶点各一个存入）。测试版 PDB 442090 的 aVertBuffer 是型别 72CDh
	TodTriVertex aVertBuffer[2][3];  //        （120 位元组，一维的 TodTriVertex[6]；写成 [2][3] 机器码相同。TodTriVertex 没有建构函式），1051 446300 起没有这 6 个存入。两个类别的成员与配置相同；6 个顶点都先写后读：结果相同
	register TriVertex (*aTriRef)[3] = (TriVertex (*)[3])aVertBuffer;
	if (mTriangleCount + 2 <= MAX_TRIANGLES_PER_DRAW)
	{
		// 原为一个 if ((A) || (B)) { aNoClipping = true; aTriRef = …; mTriangleCount += 2; }，B 里的比较写成 theClipRect.mX <= tp[i].x …。
		//        测试版 442090（行号 513／518／525／528／533／534）是 if (A) 设旗标、else if (B) 设旗标、之后 if (aNoClipping) 才取 aTriRef。
		if (theClipRect.mX == 0 && theClipRect.mY == 0 && theClipRect.mWidth == BOARD_WIDTH && theClipRect.mHeight == BOARD_HEIGHT && gSexyAppBase->Is3DAccelerated())  // 说明见档尾（TodTriangleGroup::AddTriangle）
		{
			aNoClipping = true;
		}

		else if (tp[0].x >= theClipRect.mX && tp[0].x <= theClipRect.mX + theClipRect.mWidth &&
				tp[1].x >= theClipRect.mX && tp[1].x <= theClipRect.mX + theClipRect.mWidth &&
				tp[2].x >= theClipRect.mX && tp[2].x <= theClipRect.mX + theClipRect.mWidth && 
				tp[3].x >= theClipRect.mX && tp[3].x <= theClipRect.mX + theClipRect.mWidth &&
				tp[0].y >= theClipRect.mY && tp[0].y <= theClipRect.mY + theClipRect.mHeight && 
				tp[1].y >= theClipRect.mY && tp[1].y <= theClipRect.mY + theClipRect.mHeight &&
				tp[2].y >= theClipRect.mY && tp[2].y <= theClipRect.mY + theClipRect.mHeight && 
				tp[3].y >= theClipRect.mY && tp[3].y <= theClipRect.mY + theClipRect.mHeight)
		{

			aNoClipping = true;
		}

		if (aNoClipping)
		{
			aTriRef = &mVertArray[mTriangleCount];
			mTriangleCount += 2;
		}
	}

	aTriRef[0][0].x = tp[0].x;
	aTriRef[0][0].y = tp[0].y;
	aTriRef[0][0].u = aTexX1;
	aTriRef[0][0].v = aTexY1;
	aTriRef[0][0].color = aTexColor;
	aTriRef[0][1].x = tp[1].x;
	aTriRef[0][1].y = tp[1].y;
	aTriRef[0][1].u = aTexX1;
	aTriRef[0][1].v = aTexY2;
	aTriRef[0][1].color = aTexColor;
	aTriRef[0][2].x = tp[2].x;
	aTriRef[0][2].y = tp[2].y;
	aTriRef[0][2].u = aTexX2;
	aTriRef[0][2].v = aTexY1;
	aTriRef[0][2].color = aTexColor;
	aTriRef[1][0].x = tp[2].x;
	aTriRef[1][0].y = tp[2].y;
	aTriRef[1][0].u = aTexX2;
	aTriRef[1][0].v = aTexY1;
	aTriRef[1][0].color = aTexColor;
	aTriRef[1][1].x = tp[1].x;
	aTriRef[1][1].y = tp[1].y;
	aTriRef[1][1].u = aTexX1;
	aTriRef[1][1].v = aTexY2;
	aTriRef[1][1].color = aTexColor;
	aTriRef[1][2].x = tp[3].x;
	aTriRef[1][2].y = tp[3].y;
	aTriRef[1][2].u = aTexX2;
	aTriRef[1][2].v = aTexY2;
	aTriRef[1][2].color = aTexColor;





	if (aNoClipping)
	{
		if (mTriangleCount == MAX_TRIANGLES_PER_DRAW)

			DrawGroup(g);
	}
	else
	{
		TriVertex* clipped[64];


		float clipX0 = theClipRect.mX;
		float clipY0 = theClipRect.mY;
		float clipX1 = theClipRect.mX + theClipRect.mWidth;
		float clipY1 = theClipRect.mY + theClipRect.mHeight;
		
		for (int i = 0; i < 2; i++)
		{


			int vCount = Tod_clipShape(clipped, aTriRef[i], clipX0, clipX1, clipY0, clipY1);


			for (int j = 0; j < vCount - 2; j++)
			{
				TriVertex* pVert = mVertArray[mTriangleCount];  // 说明见档尾（TodTriangleGroup::AddTriangle #2）
				pVert[0] = *clipped[0];
				pVert[1] = *clipped[j + 1];
				pVert[2] = *clipped[j + 2];

				mTriangleCount++;

				if (mTriangleCount == MAX_TRIANGLES_PER_DRAW)

					DrawGroup(g);
			}
		}
	}
}

// ======== 档尾的说明 ========
// 正文的行大多照测试版的行号表排，有些地方没有空行可放说明：那些说明写在这里，按函数分段，
// 正文原处的行尾有记号。
//
// ---- TodTriangleGroup::TodTriangleGroup ----
// [1051] 上游这里还有 for (i < 256) for (j < 3) mVertArray[i][j].color = 0UL;。原版只有编译器替 TriVertex mVertArray[256][3] 产生的建构循环
//        （TriVertex() { color = 0; }：4461B0 mov edx,2FFh / lea ecx,[eax+14h] / 4461C0 mov dword ptr [ecx],0 / add ecx,14h / sub edx,1 / jns），
//        接着就是下面三个赋值（4461CE mov dword ptr [eax],0 / mov [eax+3C04h],0 / mov [eax+3C08h],0）——那两层循环是多出来的第二遍清零。
//
// ---- TodTriangleGroup::AddTriangle ----
//        每个比较都先载入 tp、后载入裁切矩形的值（fld tp / fld clip / fcom st(1) / test ah,41h）。原版 4464B1～446691 的比较序列与遮罩相同。
//        逻辑不变（a <= b 与 b >= a 在无序时都是假；比较的先后与短路次序不变）
//
//
// ---- TodTriangleGroup::AddTriangle #2 ----
// 原为逐个成员复制（15 句 fld／fstp）、if (++mTriangleCount == MAX_TRIANGLES)。原版 446825～446882 每个顶点 5 组 mov 载入／存入
//        （结构体整个复制）；测试版 442090：598 pVert、599／600／601 各一个顶点、603 mTriangleCount 加一、605 判断、607 DrawGroup
//
 
 

