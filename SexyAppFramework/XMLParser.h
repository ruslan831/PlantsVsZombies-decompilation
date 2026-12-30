#ifndef __XMLPARSER_H__
#define __XMLPARSER_H__

#include "Common.h"
#include "EncodingParser.h"

#include "PerfTimer.h"

struct PFILE;

namespace Sexy
{

class XMLParam
{
public:
	std::string				mKey;
	std::string				mValue;
};

typedef std::map<SexyString, SexyString>	XMLParamMap;
typedef std::list<XMLParamMap::iterator>	XMLParamMapIteratorList;

// [1051] 原版的 XMLElement 比 1.30 多三个成员，大小 A4h：mValueEncoded（+3Ch）、mAttributesEncoded（+80h）、mAttributeEncodedIteratorList（+98h）。
//        证据：构造函数 4439F0、析构函数 443AE0 的成员位移；NextElement 开头 5A1DA0～5A1EDB 先设 +4（mSection），再依次清空 +20h、+3Ch、+74h、+80h、+58h、+8Ch、+98h；
//        ResourceManager 读 mAttributes 用 +74h（ParseCommonResource 5B423F lea edx,[esi+74h]）。
//        新成员存的是还没经过 XMLDecodeString 的原文（NextElement 5A2E37 的赋值，5A245A、5A2761 两处 AddAttributeEncoded 的引数）；三个名字都在测试版 PDB 的类别记录 Sexy::XMLElement 里
class XMLElement
{
public:
	enum
	{
		TYPE_NONE,
		TYPE_START,
		TYPE_END,
		TYPE_ELEMENT,
		TYPE_INSTRUCTION,
		TYPE_COMMENT
	};
public:

	int						mType;
	SexyString				mSection;
	SexyString				mValue;
	SexyString				mValueEncoded;
	SexyString				mInstruction;
	XMLParamMap				mAttributes;
	XMLParamMap				mAttributesEncoded;
	XMLParamMapIteratorList	mAttributeIteratorList; // stores attribute iterators in their original order
	XMLParamMapIteratorList	mAttributeEncodedIteratorList;
};

// [1051] 原为没有基类的 class XMLParser（1.30 自带 mFile、mBufferedText、mGetCharFunc、三个 bool、五个 Get…Char、SetEncodingType 与 EndOfFile）。
//        原版派生自 EncodingParser：构造函数 5A18A1 call 5BB050 先建基类，析构函数 5A196D jmp 5BB0A0；
//        成员从 +20h 开始：mFileName +20h、mErrorText +3Ch、mLineNum +58h、mHasFailed +5Ch、mAllowComments +5Dh、mSection +60h，大小 7Ch。
//        虚表 6752D8（10 格）：删除式析构函数（+0）、OpenFile（+8）与 SetStringSource（+14h）是自己的，NextElement（+24h）是新增的虚函数，其余 6 格是 EncodingParser 的
class XMLParser : public EncodingParser
{
protected:
	std::string				mFileName;
	SexyString				mErrorText;
	int						mLineNum;
	bool					mHasFailed;
	bool					mAllowComments;
	SexyString				mSection;

protected:
	void					Fail(const SexyString& theErrorText);
	void					Init();

	bool					AddAttribute(XMLElement* theElement, const SexyString& aAttributeKey, const SexyString& aAttributeValue);
	bool					AddAttributeEncoded(XMLElement* theElement, const SexyString& aAttributeKey, const SexyString& aAttributeValue);	// [1051] 上游与公开的 1.30 没有这个函数；原版 5A1B20，见 XMLParser.cpp

public:
	XMLParser();
	virtual ~XMLParser();

	virtual bool			OpenFile(const std::string& theFilename);
	virtual void			SetStringSource(const std::wstring& theString);
	void					SetStringSource(const std::string& theString);	// 1.30 的写法，1051 没有它的机器码，也没有人调用；测试版 PDB 的 XMLParser 只有 wstring 的 SetStringSource，string 的多载在 EncodingParser（类型记录 0x4201，不是虚函数）
	virtual bool			NextElement(XMLElement* theElement);
	SexyString				GetErrorText();
	int						GetCurrentLineNum();
	std::string				GetFileName();

	inline void				AllowComments(bool doAllow) { mAllowComments = doAllow; }

	bool					HasFailed();
};

};

#endif //__XMLPARSER_H__
