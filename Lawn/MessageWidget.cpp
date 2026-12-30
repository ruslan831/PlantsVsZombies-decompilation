#include "Precompile.h"   
#include "Board.h"
#include "Challenge.h"
#include "../LawnApp.h"
#include "../Resources.h"
#include "MessageWidget.h"
#include "../SexyAppFramework/Font.h"
#include "../Sexy.TodLib/TodCommon.h"
#include "../Sexy.TodLib/Reanimator.h"
#include "../Sexy.TodLib/TodStringFile.h"
#include "../SexyAppFramework/memmgr.h"  // 测试版这个单元的来源档清单有 memmgr.h；位置是推测的（放在引入区最后）

// 空行和行尾的说明是为了让语句落在测试版行号表的行上（例外：IsBeingDisplayed 低五行；机器码不同的 SetLabel、GetFont、Draw 只对上一部分）；断言把 __LINE__ 推进 TodAssertFailed 的参数，所以行号也是测试版机器码的一部分。增删行数不影响 1051。

const int SLIDE_OFF_TIME = 100;  // 测试版的 PDB 记录了这个常量（const int，100），所以写成 const 而不是 #define
const int MIN_MESSAGE_TIME = 100;  // 测试版的 PDB 记录了这个常量（const int，100），所以写成 const 而不是 #define



//(0x4081F1)
MessageWidget::MessageWidget(LawnApp* theApp)
{
	mApp = theApp;
	mDuration = 0;
	mLabel[0] = _S('\0');
	mMessageStyle = MessageStyle::MESSAGE_STYLE_OFF;
	mLabelNext[0] = _S('\0');
	mMessageStyleNext = MessageStyle::MESSAGE_STYLE_OFF;
	mSlideOffTime = SLIDE_OFF_TIME;
	for (int i = 0; i < LENGTH(mTextReanimID); i++)  // [1051] 原版清整个阵列（128 个 dword）；而且不是调用 memset


		mTextReanimID[i] = ReanimationID::REANIMATIONID_NULL;

}

MessageWidget::~MessageWidget()  // 原为 MessageWidget.h 里的 inline
{
	ClearReanim();
}

void MessageWidget::ClearReanim()  //0x458FC0
{
	for (int i = 0; i < MAX_MESSAGE_LENGTH; i++)
	{
		Reanimation* aReanim = mApp->ReanimationTryToGet(mTextReanimID[i]);

		if (aReanim)
		{
			aReanim->ReanimationDie();
			mTextReanimID[i] = ReanimationID::REANIMATIONID_NULL;
		}
	}
}

void MessageWidget::ClearLabel()
{
	if (mReanimType != ReanimationType::REANIM_NONE)
	{
		mDuration = min(mDuration, 100 + mSlideOffTime + 1);
	}
	else
	{
		mDuration = 0;
	}
}

void MessageWidget::SetLabel(const SexyString& theNewLabel, MessageStyle theMessageStyle)  //0x459010
{
	SexyString aLabel = TodStringTranslate(theNewLabel);
	TOD_ASSERT(aLabel.length() < MAX_MESSAGE_LENGTH - 1);

	if (mReanimType != ReanimationType::REANIM_NONE && mDuration > 0)
	{
		mMessageStyleNext = theMessageStyle;
		strcpy(mLabelNext, aLabel.c_str());
		// [1051] 原为 ClearLabel();（内联之后在 strcpy 的写入后面重新判断 mReanimType，多一个 cmp [esi+290h],-1 与 mDuration = 0 那一支）。
		// 原版 45907E mov eax,[esi+294h] / mov ecx,[esi+88h] / add eax,65h / cmp ecx,eax / jge / mov eax,ecx / 459096 mov [esi+88h],eax：
		// strcpy 之后直接取较小值，没有再判断（Board::ClearAdvice 40CAB0 里内联的 ClearLabel 两支都在）。
		// mReanimType（+290h）在 mLabelNext（+298h）之前，strcpy 往后写，改不到它：两种写法结果相同
		mDuration = min(mDuration, 100 + mSlideOffTime + 1);
		// [1051] 这一支自己 return：原版这一支有自己的一份 aLabel 解构（459093 cmp edi,10h / 45909C jb 4591C8 / 4590A2 push ebx /
		// 4590A3 jmp 4591C0——跳进另一份解构的 call 61C19A，是两份解构被合并尾巴的样子），容量与指针在 strcpy 之前读进 edi／ebx
		// （45904F mov edi,[esp+24h]、45905C mov ebx,[esp+10h]）沿用到解构。没有 return 时两支共用结尾的一份解构、函数体变小，
		// SetLabel 会被内联进更多调用点
		return;
	}
	else
	{
		ClearReanim();
		strcpy(mLabel, aLabel.c_str());
		mMessageStyle = theMessageStyle;
		mReanimType = ReanimationType::REANIM_NONE;

		// [1051] 原为 switch；原版的 MessageWidget::SetLabel（459010）里没有跳转表，是照源码顺序逐个比较的 if 链
		if (theMessageStyle == MessageStyle::MESSAGE_STYLE_HINT_LONG || theMessageStyle == MessageStyle::MESSAGE_STYLE_BIG_MIDDLE || theMessageStyle == MessageStyle::MESSAGE_STYLE_ZEN_GARDEN_LONG || theMessageStyle == MessageStyle::MESSAGE_STYLE_HINT_TALL_LONG)
		{
			mDuration = 1500;
		}
		else if (theMessageStyle == MessageStyle::MESSAGE_STYLE_HINT_TALL_UNLOCKMESSAGE)
		{
			mDuration = 500;
		}
		else if (theMessageStyle == MessageStyle::MESSAGE_STYLE_HINT_FAST || theMessageStyle == MessageStyle::MESSAGE_STYLE_HINT_TALL_FAST || theMessageStyle == MessageStyle::MESSAGE_STYLE_BIG_MIDDLE_FAST || theMessageStyle == MessageStyle::MESSAGE_STYLE_TUTORIAL_LEVEL1 || theMessageStyle == MessageStyle::MESSAGE_STYLE_TUTORIAL_LEVEL2 || theMessageStyle == MessageStyle::MESSAGE_STYLE_TUTORIAL_LATER)
		{
			mDuration = 500;
		}
		else if (theMessageStyle == MessageStyle::MESSAGE_STYLE_HINT_STAY || theMessageStyle == MessageStyle::MESSAGE_STYLE_TUTORIAL_LEVEL1_STAY || theMessageStyle == MessageStyle::MESSAGE_STYLE_TUTORIAL_LATER_STAY)
		{
			mDuration = 10000;
		}
		else if (theMessageStyle == MessageStyle::MESSAGE_STYLE_HOUSE_NAME)
		{
			mDuration = 250;
		}
		else if (theMessageStyle == MessageStyle::MESSAGE_STYLE_HUGE_WAVE)
		{
			mDuration = 750;
			mReanimType = ReanimationType::REANIM_TEXT_FADE_ON;
		}
		else if (theMessageStyle == MessageStyle::MESSAGE_STYLE_SLOT_MACHINE)
		{
			mDuration = 750;
		}
		else
		{















			TOD_ASSERT();
		}
		
		if (mReanimType != ReanimationType::REANIM_NONE)
		{
			LayoutReanimText();
		}
		mDisplayTime = mDuration;
	}
}

void MessageWidget::LayoutReanimText()  //0x4591E0
{



	float aMaxWidth = 0; int aCurLine = 0, aCurPos = 0;

	Font* aFont = GetFont();

	int aLabelLen = sexystrlen(mLabel);


	mSlideOffTime = aLabelLen + 100;
	float aLineWidth[MAX_REANIM_LINES];
	for (int aPos = 0; aPos <= aLabelLen; aPos++)
	{
		if (aPos == aLabelLen || mLabel[aPos] == _S('\n'))
		{
			TOD_ASSERT(aCurLine < MAX_REANIM_LINES);
			int aLen = aPos - aCurPos;
			int aOff = aCurPos;
			aCurPos = aPos + 1;

			SexyString aLine(&mLabel[aOff], aLen);
			aLineWidth[aCurLine] = aFont->StringWidth(aLine);
			aMaxWidth = max(aMaxWidth, aLineWidth[aCurLine]);
			aCurLine++;
		}
	}


	aCurLine = 0;
	float aCurPosX = -aLineWidth[0] * 0.5f;  // [1051] 上游这两句的顺序相反（原版 45933A 先存 aCurPosX，459340 才存 aCurPosY）
	float aCurPosY = 0.0f;
	for (int aPos = 0; aPos < aLabelLen; aPos++)  // 以下遍历字幕中的所有文本，分别在适当的位置创建每一个文字的动画
	{
		Reanimation* aReanimText = mApp->AddReanimation(aCurPosX, aCurPosY, 0, mReanimType);  // 创建文字的动画
		aReanimText->mIsAttachment = true;
		aReanimText->PlayReanim("anim_enter", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 0.0f, 0.0f);
		mTextReanimID[aPos] = mApp->ReanimationGetID(aReanimText);
		aCurPosX += aFont->CharWidth(mLabel[aPos]);  // 坐标调整至下一个文字的位置

		if (mLabel[aPos] == _S('\n'))  // 换行处理
		{
			aCurLine++;
			TOD_ASSERT(aCurLine < MAX_REANIM_LINES);
			aCurPosX = -aLineWidth[aCurLine] * 0.5f;
			aCurPosY += aFont->GetLineSpacing();
		}
	}
}

//0x4594B0
void MessageWidget::Update()
{
	if (!mApp->mBoard || mApp->mBoard->mPaused)
		return;


	// 更新字幕的剩余时间倒计时和下一轮字幕的切换
	if (mDuration < 10000)
	{


		if (mDuration > 0)
		{
			mDuration--;

			if (mDuration == 0)
			{
				mMessageStyle = MessageStyle::MESSAGE_STYLE_OFF;

				if (mMessageStyleNext != MessageStyle::MESSAGE_STYLE_OFF)
				{
					SetLabel(mLabelNext, mMessageStyleNext);
					mMessageStyleNext = MessageStyle::MESSAGE_STYLE_OFF;
				}
			}
		}
	}
	int aLabelLen = sexystrlen(mLabel);
	for (int aPos = 0; aPos < aLabelLen; aPos++)  // 以下遍历每个文字的动画，设置其动画速率并更新其动画
	{
		Reanimation* aTextReanim = mApp->ReanimationTryToGet(mTextReanimID[aPos]);

		if (aTextReanim == NULL)
		{
			break;  // 当不存在文本动画时，跳出循环，直接返回
		}






		// 设置动画速率
		// [1051] 原为 ?:。原版 4595C3～4595CD cmp ecx,62h / mov ebp,1 / jne / lea ebp,[ecx+2]（先设 1 再改写成 100）
		int aTextSpeed = 1;
		if (mReanimType == ReanimationType::REANIM_TEXT_FADE_ON)

			aTextSpeed = 100;


		if (mDuration > mSlideOffTime)
		{
			if (mReanimType == ReanimationType::REANIM_TEXT_FADE_ON)
			{
				aTextReanim->mAnimRate = 60.0f;
			}
			else
			{
				int aTime = mDisplayTime - mDuration;
				aTextReanim->mAnimRate = TodAnimateCurveFloat(0, 50, aTime * aTextSpeed - aPos, 0.0f, 40.0f, TodCurves::CURVE_LINEAR);
			}
		}
		else
		{
			if (mDuration == mSlideOffTime)
			{
				aTextReanim->PlayReanim("anim_leave", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 0, 0.0f);
			}

			int aTime = mSlideOffTime - mDuration;
			aTextReanim->mAnimRate = TodAnimateCurveFloat(0, 50, aTime * aTextSpeed - aPos, 0.0f, 40.0f, TodCurves::CURVE_LINEAR);
		}

		aTextReanim->Update();  //更新动画
	}
}

void MessageWidget::DrawReanimatedText(Graphics* g, Font* theFont, const Color& theColor, float thePosY)  //0x459710
{
	int aLabelLen = sexystrlen(mLabel);
	for (int aPos = 0; aPos <= aLabelLen; aPos++)  // [1051] 原为 aPos < aLabelLen
	{
		Reanimation* aTextReanim = mApp->ReanimationTryToGet(mTextReanimID[aPos]);

		if (aTextReanim == NULL)
		{
			break;  // 当不存在文本动画时，跳出循环，直接返回
		}

		ReanimatorTransform aTransform;
		aTextReanim->GetCurrentTransform(2, &aTransform);

		int anAlpha = ClampInt(FloatRoundToInt(theColor.mAlpha * aTransform.mAlpha), 0, 255);
		if (anAlpha <= 0)
		{
			break;  // 文本动画完全透明时，直接返回
		}


		Color aFinalColor(theColor);
		aFinalColor.mAlpha = anAlpha;

		aTransform.mTransX += aTextReanim->mOverlayMatrix.m02;
		aTransform.mTransY += aTextReanim->mOverlayMatrix.m12 + thePosY - BOARD_HEIGHT / 2;

		if (mReanimType == ReanimationType::REANIM_TEXT_FADE_ON && mDisplayTime - mDuration < mSlideOffTime)
		{
			float aStretch = 1.0f - aTextReanim->mAnimTime;
			aTransform.mTransX += aStretch * aTextReanim->mOverlayMatrix.m02;
		}

		SexyMatrix3 aMatrix;
		Reanimation::MatrixFromTransform(aTransform, aMatrix);
		// [1051] 原为 SexyString aLetter;（预设建构）。原版 4598D2～4598EF push 0 / push 65540Ch（""）/ call 404330（以空字串 assign）
		SexyString aLetter = _S("");
		aLetter += mLabel[aPos];  // [1051] 原为 aLetter.append(1, mLabel[aPos]);。原版 459905～45990C 字元先存进堆叠再以 dword 传（内联的 operator+= 的参数）

		TodDrawStringMatrix(g, theFont, aMatrix, aLetter, aFinalColor);
	}
}


//0x459990
Font* MessageWidget::GetFont()
{
	switch (mMessageStyle)
	{
	case MessageStyle::MESSAGE_STYLE_TUTORIAL_LEVEL1:
	case MessageStyle::MESSAGE_STYLE_TUTORIAL_LEVEL1_STAY:
	case MessageStyle::MESSAGE_STYLE_TUTORIAL_LEVEL2:
	case MessageStyle::MESSAGE_STYLE_TUTORIAL_LATER:
	case MessageStyle::MESSAGE_STYLE_TUTORIAL_LATER_STAY:
	case MessageStyle::MESSAGE_STYLE_HINT_LONG:
	case MessageStyle::MESSAGE_STYLE_HINT_FAST:
	case MessageStyle::MESSAGE_STYLE_HINT_STAY:
	case MessageStyle::MESSAGE_STYLE_HINT_TALL_FAST:
	case MessageStyle::MESSAGE_STYLE_HINT_TALL_UNLOCKMESSAGE:
	case MessageStyle::MESSAGE_STYLE_HINT_TALL_LONG:
	case MessageStyle::MESSAGE_STYLE_BIG_MIDDLE:
	case MessageStyle::MESSAGE_STYLE_BIG_MIDDLE_FAST:
	case MessageStyle::MESSAGE_STYLE_HOUSE_NAME:
	case MessageStyle::MESSAGE_STYLE_HUGE_WAVE:
	case MessageStyle::MESSAGE_STYLE_ZEN_GARDEN_LONG:
		return Sexy::FONT_HOUSEOFTERROR28;

	case MessageStyle::MESSAGE_STYLE_SLOT_MACHINE:
		return Sexy::FONT_HOUSEOFTERROR16;
	}

	TOD_ASSERT();
}


//0x4599E0
void MessageWidget::Draw(Graphics* g)  // 名字照测试版 PDB：aNumWavesPerFlag
{
	if (mDuration <= 0)
		return;

	Font* aFont = GetFont();
	Font* aOutlineFont = NULL;
	int aPosX = BOARD_WIDTH / 2;
	int aPosY = 596;
	// aRectHeight、aTextOffsetY 上游写在 aPosY 与 aMinAlpha 之间，这里照测试版 456570 的行号写在 aFadeOut 之后：
	//        测试版第 366 行 GetFont、第 370 行 aMinAlpha（mov edi,0FFh）、第 371／372 行两个 Color、第 377 行 if (aFont == …)，
	//        两个 Color 与 if 之间空出 373～376 四行，放得下 aFadeOut、aRectHeight、aTextOffsetY（推测）。原版 459A62 xor ebx,ebx（aRectHeight）在
	//        第二个 Color 之后、459A50 aOutlineColor 的 0 用 edi（push edi）、459A6A aFadeOut 用立即数——这样写之后这一段与原版相同
	//        （初值都是常数，次序不影响结果）
	 
	int aMinAlpha = 255;
	Color aColor(250, 250, 0, 255);
	Color aOutlineColor(0, 0, 0, 255);
	bool aFadeOut = false;
	int aRectHeight = 0;  // 原为写在 aTextOffsetY 之后。原版 459A0C xor edi,edi：最早的 0 放在 aTextOffsetY 的暂存器 edi；这里编出来，aRectHeight 写在 aTextOffsetY 前面时才是这样
	int aTextOffsetY = 0;
	if (aFont == Sexy::FONT_CONTINUUMBOLD14)
	{
		aOutlineFont = Sexy::FONT_CONTINUUMBOLD14OUTLINE;
	}

	switch (mMessageStyle)
	{
	case MessageStyle::MESSAGE_STYLE_TUTORIAL_LEVEL1:
	case MessageStyle::MESSAGE_STYLE_TUTORIAL_LEVEL1_STAY:
		aPosY = 400;
		aRectHeight = 110;
		aTextOffsetY = -4;
		aColor = Color(253, 245, 173);
		aMinAlpha = 192;
		break;

	case MessageStyle::MESSAGE_STYLE_TUTORIAL_LEVEL2:
	case MessageStyle::MESSAGE_STYLE_TUTORIAL_LATER:
	case MessageStyle::MESSAGE_STYLE_TUTORIAL_LATER_STAY:
		aPosY = 476;
		aRectHeight = 100;
		aTextOffsetY = -4;
		aColor = Color(253, 245, 173);
		aMinAlpha = 192;
		break;

	// 原为与上面 TUTORIAL_LEVEL2 那一组写成同一支。测试版 456570 的跳转表（456C88／456CAC）：HINT_TALL_* 四个值（含仅测试版的
	//        HINT_TALL_8SECONDS）是单独的一支（4566BB，行号 410～412），内容与 TUTORIAL_LEVEL2 那一支（456667，行号 399～401）完全相同，
	//        位置在它与 HINT_LONG 那一支之间。推测两支相同的代码在排好堆叠格之后才被合并，所以多一份会让 aPosY 与矩形那一组各多一次引用，
	//        格子的次序才和原版一样。各个值的结果都不变，逻辑不变
	case MessageStyle::MESSAGE_STYLE_HINT_TALL_FAST:
	case MessageStyle::MESSAGE_STYLE_HINT_TALL_UNLOCKMESSAGE:
	case MessageStyle::MESSAGE_STYLE_HINT_TALL_LONG:
		aPosY = 476;
		aRectHeight = 100;
		aTextOffsetY = -4;
		aColor = Color(253, 245, 173);
		aMinAlpha = 192;
		break;

	case MessageStyle::MESSAGE_STYLE_HINT_LONG:
	case MessageStyle::MESSAGE_STYLE_HINT_FAST:
	case MessageStyle::MESSAGE_STYLE_HINT_STAY:
		aPosY = 527;
		aRectHeight = 55;
		aTextOffsetY = -4;
		aColor = Color(253, 245, 173);
		aMinAlpha = 192;
		break;

	case MessageStyle::MESSAGE_STYLE_BIG_MIDDLE:
	case MessageStyle::MESSAGE_STYLE_BIG_MIDDLE_FAST:
		aPosY = 300;
		aRectHeight = 110;
		aColor = Color(253, 245, 173);
		aMinAlpha = 192;
		break;

	case MessageStyle::MESSAGE_STYLE_HOUSE_NAME:
		aPosY = 550;
		aColor = Color(255, 255, 255, 255);
		aFadeOut = true;
		break;

	case MessageStyle::MESSAGE_STYLE_HUGE_WAVE:
		aPosY = 330;
		aColor = Color(255, 0, 0);
		break;

	case MessageStyle::MESSAGE_STYLE_ZEN_GARDEN_LONG:
		// [1051] 原版本体的次序：ZEN_GARDEN_LONG（459B8B）在 SLOT_MACHINE（459B9A）之前，SLOT_MACHINE 是最后一支、直落进 switch 之后的代码
		aPosY = 514;
		aRectHeight = 55;
		aTextOffsetY = -4;
		aColor = Color(253, 245, 173);
		aMinAlpha = 192;
		break;

	case MessageStyle::MESSAGE_STYLE_SLOT_MACHINE:
		// 原为 aPosY 写在 aPosX 之前。测试版 45688A～456897 与原版 459B9A～459BA7：mov ebp,5Dh / mov [aPosX],154h 之后才存 aPosY 的格子。
		 
		aPosX = 340;
		aPosY = 93;
		aMinAlpha = 64;
		break;

	default:
		TOD_ASSERT();
		break;
	}

	if (mReanimType != ReanimationType::REANIM_NONE)
	{
		if (aFont == Sexy::FONT_CONTINUUMBOLD14)
		{
			DrawReanimatedText(g, Sexy::FONT_CONTINUUMBOLD14OUTLINE, Color::Black, aPosY);
		}
		DrawReanimatedText(g, aFont, aColor, aPosY);
	}
	else
	{
		if (aMinAlpha != 255)
		{
			aColor.mAlpha = TodAnimateCurve(75, 0, mApp->mBoard->mMainCounter % 75, aMinAlpha, 255, TodCurves::CURVE_BOUNCE_SLOW_MIDDLE);
			aOutlineColor.mAlpha = aColor.mAlpha;
		}
		if (aFadeOut)
		{
			aColor.mAlpha = ClampInt(mDuration * 15, 0, 255);
			aOutlineColor.mAlpha = aColor.mAlpha;
		}

		if (aRectHeight > 0)
		{
			// 原为先写 aOutlineColor = Color(0, 0, 0, 128);（暂存物件再逐成员复制进 aOutlineColor）、再宣告 aRect、SetColor(aOutlineColor)。
			// 原版 459CAB lea eax,[esp+5Ch]：Color(0, 0, 0, 128) 建构在暂存物件上直接传给 SetColor，没有复制进 aOutlineColor；测试版也是（456974 起，第 497 行；
			//        aRect 的写入排在同一行的码里，第 496 行没有记录）。这一支之后不再读 aOutlineColor，结果相同
			Rect aRect(0, aPosY, BOARD_WIDTH, aRectHeight);
			g->SetColor(Color(0, 0, 0, 128));
			g->FillRect(aRect);

			aRect.mY += aTextOffsetY;
			TodDrawStringWrapped(g, mLabel, aRect, aFont, aColor, DrawStringJustification::DS_ALIGN_CENTER_VERTICAL_MIDDLE);
		}
		else
		{
			Rect aRect(aPosX - mApp->mBoard->mX - BOARD_WIDTH / 2, aPosY - aFont->mAscent, BOARD_WIDTH, BOARD_HEIGHT);
			if (aOutlineFont)
			{
				TodDrawStringWrapped(g, mLabel, aRect, aOutlineFont, aOutlineColor, DrawStringJustification::DS_ALIGN_CENTER);
			}
			TodDrawStringWrapped(g, mLabel, aRect, aFont, aColor, DrawStringJustification::DS_ALIGN_CENTER);
		}

		if (mMessageStyle == MessageStyle::MESSAGE_STYLE_HOUSE_NAME)
		{
			SexyString aSubStr;
			if (mApp->IsSurvivalMode() && mApp->mBoard->mChallenge->mSurvivalStage > 0)
			{
				// 原为 GetNumWavesPerFlag() 写在式子的最后。测试版 456570 第 522 行先 call GetNumWavesPerFlag（456B13，结果存 [esp+30h]）、
				//        第 523 行才 GetNumWavesPerSurvivalStage 与 idiv [esp+30h]：先存区域变数（两个都是只读的取值函数，次序不影响结果）
				int aNumWavesPerFlag = mApp->mBoard->GetNumWavesPerFlag();
				// 原为 GetNumWavesPerSurvivalStage() * mSurvivalStage。照 Board::GetSurvivalFlagsCompleted（1051 413260）的写法把 mSurvivalStage
				//        写在前面：原版 459ED3 mov edx,[eax]、459EED mov eax,[edx+768h]、459F03 mov ecx,eax / call 409050 / 459F0A mov esi,ecx，
				//        这样写之后寄存器与原版相同。乘法可交换、两个运算元都没有副作用，值不变
				int aFlags = mApp->mBoard->mChallenge->mSurvivalStage * mApp->mBoard->GetNumWavesPerSurvivalStage() / aNumWavesPerFlag;
				SexyString aFlagStr = mApp->Pluralize(aFlags, _S("[ONE_FLAG]"), _S("[COUNT_FLAGS]"));
				aSubStr = TodReplaceString(_S("[FLAGS_COMPLETED]"), _S("{FLAGS}"), aFlagStr);  // [1051] 原为重新宣告一个区域变数 SexyString aSubStr（外层的 aSubStr 没被改到）
			}

			if (aSubStr.size() > 0)
			{
				TodDrawString(
					g, 
					aSubStr, 
					BOARD_WIDTH / 2 - mApp->mBoard->mX, 
					aPosY + 26, 
					Sexy::FONT_HOUSEOFTERROR16, 
					Color(224, 187, 98, aColor.mAlpha),  // [1051] 原为 Color(224, 187, 62, aColor.mAlpha)
					DrawStringJustification::DS_ALIGN_CENTER
				);
			}
		}
	}
}
bool MessageWidget::IsBeingDisplayed()  // 说明见档尾（MessageWidget::IsBeingDisplayed）
{
	if (mDuration != 0)
	{
		return true;
	}
	else
	{
		return false;
	}
}

// ======== 档尾的说明 ========
// 正文的行大多照测试版的行号表排，有些地方没有空行可放说明：那些说明写在这里，按函数分段，
// 正文原处的行尾有记号。
//
// ---- MessageWidget::IsBeingDisplayed ----
// 原为 MessageWidget.h 里的 inline bool IsBeingDisplayed() { return mDuration != 0; }。测试版 455C20 是 MessageWidget.obj 的独立函数
//        （行号 542～551），cmp dword ptr [ecx+88h],0 / setne al / ret（前面没有 xor eax,eax：if／else 的写法，同 LawnApp::IsAdventureMode）。
//        单档编译和测试版逐指令相同；编 1051 时 7 个呼叫端的机器码都和原版相同（对照建置）
