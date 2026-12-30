#ifndef __MESSAGEWIDGET_H__
#define __MESSAGEWIDGET_H__

#include "../ConstEnums.h"
#include "../SexyAppFramework/Common.h"

const int MAX_MESSAGE_LENGTH = 128;  // a macro in the upstream; 'const int' of the same name and value in the beta's PDB (globals stream)
#define MAX_REANIM_LINES 5

class LawnApp;
namespace Sexy
{
	class Font;
	class Graphics;
}

class MessageWidget
{
public:
	LawnApp*			mApp;									//+0x0
	SexyChar			mLabel[MAX_MESSAGE_LENGTH];				//+0x4
	int					mDisplayTime;							//+0x84
	int					mDuration;								//+0x88
	MessageStyle		mMessageStyle;							//+0x8C
	ReanimationID		mTextReanimID[MAX_MESSAGE_LENGTH];		//+0x90
	ReanimationType		mReanimType;							//+0x290
	int					mSlideOffTime;							//+0x294
	SexyChar			mLabelNext[MAX_MESSAGE_LENGTH];			//+0x298
	MessageStyle		mMessageStyleNext;						//+0x318

public:
	MessageWidget(LawnApp* theApp);
	~MessageWidget();  // inline here in the upstream; the beta defines it in MessageWidget.cpp lines 38-39 (455C30)

	/*inline*/ void		SetLabel(const SexyString& theNewLabel, MessageStyle theMessageStyle);
	void				Update();
	void				Draw(Sexy::Graphics* g);
	void				ClearReanim();
	/*inline*/ void		ClearLabel();
	/*inline*/ bool	IsBeingDisplayed();  // inline here in the upstream ({ return mDuration != 0; }); beta 455C20 is a MessageWidget.obj function (see MessageWidget.cpp)
	/*inline*/ Font*	GetFont();
	void				DrawReanimatedText(Sexy::Graphics* g, Sexy::Font* theFont, const Sexy::Color& theColor, float thePosY);
	void				LayoutReanimText();
};

#endif