#ifndef __IMAGEFONT_H__
#define __IMAGEFONT_H__

#include "Font.h"
#include "DescParser.h"
#include "SharedImage.h"

namespace Sexy
{

class SexyAppBase;
class Image;

typedef std::map<SexyChar, int> CharIntMap;

class CharData
{
public:
	Rect					mImageRect;
	Point					mOffset;
	CharIntMap				mKerningOffsets;
	int						mWidth;
	int						mOrder;

public:
	CharData();
};

class FontData;
typedef std::map<SexyChar, CharData> CharDataMap;

class FontLayer
{
public:	
	FontData*				mFontData;
	StringStringMap			mExtendedInfo;
	std::string				mLayerName;
	StringVector			mRequiredTags;
	StringVector			mExcludedTags;	
	//CharData				mCharData[256];	
	CharDataMap				mCharDataMap;
	Color					mColorMult;
	Color					mColorAdd;
	SharedImageRef			mImage;
	// [1051] 原版在 mImage（+78h）与 mDrawMode（+A0h）之间多一个 std::string（+84h～+A0h）：FontLayer 的构造函数 589014～589024 把它初始化成空字符串，
	//        FontData::HandleCommand 的 LayerSetImage 在 58B147 lea ecx,[esi+84h] / call 403E20 把图档名赋给它。成员名在测试版 PDB 的类别记录 Sexy::FontLayer 里
	std::string				mImageFileName;
	int						mDrawMode;
	Point					mOffset;
	int						mSpacing;
	int						mMinPointSize;
	int						mMaxPointSize;
	int						mPointSize;
	int						mAscent;
	int						mAscentPadding; // How much space is above the avg uppercase char
	int						mHeight;		// 	
	int						mDefaultHeight; // Max height of font character image rects	
	int						mLineSpacingOffset; // This plus height should get added between lines
	int						mBaseOrder;
	bool					mUseAlphaCorrection;

public:
	FontLayer(FontData* theFontData);
	FontLayer(const FontLayer& theFontLayer);

	CharData*				GetCharData(SexyChar theChar);
};

typedef std::map<SexyChar, SexyChar> CharMap;
typedef std::list<FontLayer> FontLayerList;
typedef std::map<std::string, FontLayer*> FontLayerMap;
typedef std::list<Rect> RectList;

class FontData : public DescParser
{
public:
	bool					mInitialized;
	int						mRefCount;
	SexyAppBase*			mApp;		

	int						mDefaultPointSize;
	CharMap					mCharMap;
	FontLayerList			mFontLayerList;
	FontLayerMap			mFontLayerMap;

	std::string				mSourceFile;
	std::string				mFontErrorHeader;	

public:
	virtual bool			Error(const std::string& theError);

	bool					GetColorFromDataElement(DataElement *theElement, Color &theColor);
	bool					DataToLayer(DataElement* theSource, FontLayer** theFontLayer);
	virtual bool			HandleCommand(const ListDataElement& theParams);

public:
	FontData();
	virtual ~FontData();

	void					Ref();
	void					DeRef();

	bool					Load(SexyAppBase* theSexyApp, const std::string& theFontDescFileName);
	bool					LoadLegacy(Image* theFontImage, const std::string& theFontDescFileName);
};

typedef std::map<SexyChar, Rect> CharRectMap;

class ActiveFontLayer
{
public:
	FontLayer*				mBaseFontLayer;

	Image*					mScaledImage;
	bool					mOwnsImage;
	CharRectMap				mScaledCharImageRects;

public:
	ActiveFontLayer();
	ActiveFontLayer(const ActiveFontLayer& theActiveFontLayer);
	virtual ~ActiveFontLayer();
};

typedef std::list<ActiveFontLayer> ActiveFontLayerList;

class RenderCommand
{
public:
	Image*					mImage;
	int						mDest[2];
	int						mSrc[4];
	int						mMode;
	Color					mColor;
	bool					mUseAlphaCorrection;
	RenderCommand*			mNext;
};

typedef std::multimap<int, RenderCommand> RenderCommandMap;

class ImageFont : public Font
{
public:	
	FontData*				mFontData;
	int						mPointSize;
	StringVector			mTagVector;

	// [1051] 原版在 mActiveListValid 之前多一个 bool（+2Ch），mActiveListValid 移到 +2Dh，其余位移与大小（50h）不变：
	//        两个建构函数 58D0E0、58D280 先把 +2Ch 设成 0 再把 +2Dh 设成 1，复制建构函数 58D1C0 两格都复制；
	//        只有 GenerateActiveFontLayers 的 58D735～58D73C 用它做判断（比对标签算出的旗标或上它才建立 ActiveFontLayer），
	//        缓存的读写（58EE30、58F730）也读写它。成员名在测试版 PDB 的类别记录 Sexy::ImageFont 里
	bool					mActivateAllLayers;
	bool					mActiveListValid;
	ActiveFontLayerList		mActiveLayerList;
	double					mScale;
	bool					mForceScaledImagesWhite;

public:
	virtual void			GenerateActiveFontLayers();
	virtual void			DrawStringEx(Graphics* g, int theX, int theY, const SexyString& theString, const Color& theColor, const Rect* theClipRect, RectList* theDrawnAreas, int* theWidth);

private:
	ImageFont();	// [1051] 原版 58D010（原版有、1.30 没有）：只给 ReadFromCache 用（依 0.9.9.1029 的修饰名是 private）

public:
	ImageFont(SexyAppBase* theSexyApp, const std::string& theFontDescFileName);
	ImageFont(Image *theFontImage); // for constructing your own image font without a file descriptor
	ImageFont(const ImageFont& theImageFont);
	virtual ~ImageFont();

	// Deprecated
	ImageFont(Image* theFontImage, const std::string& theFontDescFileName);
	//ImageFont(const ImageFont& theImageFont, Image* theImage);
	
	virtual int				CharWidth(SexyChar theChar);
	virtual int				CharWidthKern(SexyChar theChar, SexyChar thePrevChar);
	virtual int				StringWidth(const SexyString& theString);
	virtual void			DrawString(Graphics* g, int theX, int theY, const SexyString& theString, const Color& theColor, const Rect& theClipRect);

	virtual Font*			Duplicate();

	virtual void			SetPointSize(int thePointSize);
	virtual int				GetPointSize();
	virtual void			SetScale(double theScale);
	virtual int				GetDefaultPointSize();
	virtual bool			AddTag(const std::string& theTagName);	
	virtual bool			RemoveTag(const std::string& theTagName);
	virtual bool			HasTag(const std::string& theTagName);
	virtual std::string		GetDefine(const std::string& theName);

	virtual void			Prepare();
	// [1051] 原版虚表 672614 的最后一格（672670，+5Ch）：写进 SexyCache 的 58F730（DoLoadFont 5B794D 经 [edx+5Ch] 呼叫）
	virtual void			WriteToCache(const std::string& theFileName, const std::string& theType);
	// [1051] 原版有、1.30 没有的 SexyCache 读写（名字有测试版的公开符号 ?ReadFromCache@ImageFont@Sexy@@、?WriteToCache@ImageFont@Sexy@@ 为证，参数名是推测的）：读 58EE30 是静态的，写 58F730 是上面那个虚函数
	static ImageFont*		ReadFromCache(const std::string& theFileName, const std::string& theType);
	SexyChar				GetMappedChar(SexyChar theChar);
};

}

#endif //__IMAGEFONT_H__