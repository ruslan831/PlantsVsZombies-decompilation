#ifndef __TODSTRINGFILE_H__
#define __TODSTRINGFILE_H__

#include "../SexyAppFramework/Graphics.h"
using namespace Sexy;

enum DrawStringJustification;
enum TodStringFormatFlag
{
    TOD_FORMAT_IGNORE_NEWLINES,
    TOD_FORMAT_HIDE_UNTIL_MAGNETSHROOM
};

class TodStringListFormat
{
public:
    const char*     mFormatName;
    Font**          mNewFont;
    Color           mNewColor;
    int             mLineSpacingOffset;
    unsigned int    mFormatFlags;

    // [1051] 原有 TodStringListFormat() 与五个参数的构造函数。原版的两张格式表是直接在元素上构造 Color 的
    //        （见 TodStringFile.cpp），唯一的局部变量（TodDrawStringWrappedHelper）也是逐个成员赋值——这个类是没有构造函数的聚合
};
extern int gTodStringFormatCount;               //[0x69DE4C]
extern const TodStringListFormat* gTodStringFormats;  //[0x69DA34]  TodStringListFormat* in the upstream; beta public symbol ?gTodStringFormats@@3PBVTodStringListFormat@@B (pointer to const)

extern const int gLawnStringFormatCount;  // 原为 extern int；定义在 LawnApp.cpp（const int，测试版 ?gLawnStringFormatCount@@3HB）
extern TodStringListFormat gLawnStringFormats[12];  //0x6A5010

void                TodStringListSetColors(TodStringListFormat* theFormats, int theCount);
// 上游在这里声明 TodWriteStringSetFormat、TodWriteString、TodDrawStringWrappedHelper；测试版 514B00、515640、515920 是
//        TodStringFile.obj 的 static 函数，所以这里写成 TodStringFile.cpp 里的 static（只有那个档用它们）
//void                TodWriteStringSetFormat(const char* theFormat, TodStringListFormat& theCurrentFormat);
bool                TodStringListReadName(const char*& thePtr, std::string& theName);
bool                TodStringListReadValue(const char*& thePtr, std::string& theValue);
bool                TodStringListReadItems(const char* theFileText);
bool                TodStringListReadFile(const char* theFileName);
void                TodStringListLoad(const char* theFileName);
SexyString          TodStringListFind(const SexyString& theName);
SexyString			TodStringTranslate(const SexyString& theString);
SexyString			TodStringTranslate(const SexyChar* theString);
bool                TodStringListExists(const SexyString& theString);
void                TodStringRemoveReturnChars(std::string& theString);
bool                CharIsSpaceInFormat(char theChar, const TodStringListFormat& theCurrentFormat);
//int                 TodWriteString(Graphics* g, const SexyString& theString, int theX, int theY, TodStringListFormat& theCurrentFormat, int theWidth, DrawStringJustification theJustification, bool drawString, int theOffset, int theLength);
/*inline*/ int      TodWriteWordWrappedHelper(Graphics* g, const SexyString& theString, int theX, int theY, TodStringListFormat& theCurrentFormat, int theWidth, DrawStringJustification theJustification, bool drawString, int theOffset, int theLength, int theMaxChars);
//int                 TodDrawStringWrappedHelper(Graphics* g, const SexyString& theText, const Rect& theRect, Font* theFont, Color theColor, DrawStringJustification theJustification, bool drawString);
/*inline*/ void		TodDrawStringWrapped(Graphics* g, const SexyString& theText, const Rect& theRect, Font* theFont, const Color& theColor, DrawStringJustification theJustification);

#endif  //__TODSTRINGFILE_H__