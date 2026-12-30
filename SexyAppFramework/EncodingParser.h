#ifndef __ENCODINGPARSER_H__
#define __ENCODINGPARSER_H__

#include "Common.h"

struct PFILE;

namespace Sexy
{

// [1051] 原版有、公开的 1.30 没有的类：把 1.30 的 XMLParser 里“按编码逐字读档”的部分抽出来的基类，原版的 DescParser 与 XMLParser 都派生自它
//        （构造函数 5BB050 的两个呼叫端：5B8B88 是 DescParser 的构造函数，5A18A1 是 XMLParser 的）。
//        证据：构造函数 5BB050（成员位移与初值）、析构函数 5BB0A0、虚表 6752B0（9 个虚函数，顺序如下）、DescParser 的虚表 6753E8 第 2～9 格与它相同（第 1 格各是自己的析构函数）。
//        名字的依据：类名有原版的 RTTI（6A5480 .?AVEncodingParser@Sexy@@）；成员名、函数名、EncodingType 与 GetCharReturnType 两个枚举都在测试版 PDB 的类型记录里（大小 32、6 个成员的位移、各枚举项的数值也相同）
//        大小 20h：虚表指针、mFile（+4）、mBufferedText（+8）、mGetCharFunc（+18h）、三个 bool（+1Ch～+1Eh）
class EncodingParser
{
protected:
	PFILE*					mFile;

private:
	std::vector<wchar_t>	mBufferedText;
	bool					(EncodingParser::*mGetCharFunc)(wchar_t* theChar, bool* error);
	bool					mForcedEncodingType;
	bool					mFirstChar;
	bool					mByteSwap;

private:
	bool					GetAsciiChar(wchar_t* theChar, bool* error);
	bool					GetUTF8Char(wchar_t* theChar, bool* error);
	bool					GetUTF16Char(wchar_t* theChar, bool* error);
	bool					GetUTF16LEChar(wchar_t* theChar, bool* error);
	bool					GetUTF16BEChar(wchar_t* theChar, bool* error);

public:
	enum EncodingType
	{
		ASCII,
		UTF_8,
		UTF_16,
		UTF_16_LE,
		UTF_16_BE
	};

	enum GetCharReturnType
	{
		SUCCESSFUL,
		INVALID_CHARACTER,
		END_OF_FILE,
		FAILURE
	};

public:
	EncodingParser();
	virtual ~EncodingParser();

	virtual void			SetEncodingType(EncodingType theEncoding);
	virtual bool			OpenFile(const std::string& theFileName);
	virtual bool			CloseFile();
	virtual bool			EndOfFile();
	virtual void			SetStringSource(const std::wstring& theString);

	virtual GetCharReturnType GetChar(wchar_t* theChar);
	virtual bool			PutChar(const wchar_t& theChar);
	virtual bool			PutString(const std::wstring& theString);
};

}

#endif //__ENCODINGPARSER_H__
