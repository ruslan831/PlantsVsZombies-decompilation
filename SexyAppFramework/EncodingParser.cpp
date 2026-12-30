#include "EncodingParser.h"
#include "Debug.h"
#include "..\PakLib\PakInterface.h"

using namespace Sexy;

// [1051] 原版有、公开的 1.30 没有的类（说明见 EncodingParser.h）。各函数的原版地址写在函数上面；
//        五个解码函数以 1.30 的 XMLParser 里的写法为底，它和原版不同的地方照原版机器码写（各函数里有说明）

//0x5BB050
EncodingParser::EncodingParser()
{
	mFile = NULL;
	mGetCharFunc = &EncodingParser::GetUTF8Char;
	mForcedEncodingType = false;
	mFirstChar = false;
	mByteSwap = false;
}

//0x5BB0A0
EncodingParser::~EncodingParser()
{
	if (mFile != NULL)
		p_fclose(mFile);
}

//0x5BB110
void EncodingParser::SetEncodingType(EncodingType theEncoding)
{
	switch (theEncoding)
	{
		case ASCII:		mGetCharFunc = &EncodingParser::GetAsciiChar;	mForcedEncodingType = true; break;
		case UTF_8:		mGetCharFunc = &EncodingParser::GetUTF8Char;		mForcedEncodingType = true; break;
		case UTF_16:	mGetCharFunc = &EncodingParser::GetUTF16Char;	mForcedEncodingType = true; break;
		case UTF_16_LE:	mGetCharFunc = &EncodingParser::GetUTF16LEChar;	mForcedEncodingType = true; break;
		case UTF_16_BE:	mGetCharFunc = &EncodingParser::GetUTF16BEChar;	mForcedEncodingType = true; break;
	}
}

//0x5BB180
bool EncodingParser::GetAsciiChar(wchar_t* theChar, bool* error)
{
	// 原版 5BB190 把一个字节清零后读进来，5BB1B2 movzx 成 wchar_t（1.30 的 XMLParser 是直接读进 wchar_t）
	unsigned char aChar = 0;
	if (p_fread(&aChar, 1, 1, mFile) != 1)
		return false;

	*theChar = aChar;
	// [1051] 原版 5BB1AC cmp al,7Fh / 5BB1B9 jbe 跳过 5BB1BB 的一条 nop：存完之后对非 ASCII 字节有一个只剩 nop 的分支
	//        （框架自己的 ModVal.cpp 里 if (...) _asm nop; 编出来就是这个样子）
	if (aChar > 0x7F)
		_asm nop;

	return true;
}

//0x5BB1D0
bool EncodingParser::GetUTF8Char(wchar_t* theChar, bool* error)
{
	static const unsigned short aMaskData[] = {
		0xC0,		// 1 extra byte
		0xE0,		// 2 extra bytes
		0xF0,		// 3 extra bytes
		0xF8,		// 4 extra bytes
		0xFC		// 5 extra bytes
	};
	*error = true;

	// [1051] 原版 5BB1EF 把一个字节清零后读进来，5BB201 movzx 成 int（1.30 是把整个 int 清零再读）；
	//        后面的字节也读进同一个字节（5BB28C lea ebx,[esp+13h]，循环前后都不再清零）
	unsigned char aChar = 0;
	if (p_fread(&aChar, 1, 1, mFile) == 1)
	{
		int aTempChar = aChar;
		if ((aTempChar & 0x80) != 0)
		{
			if ((aTempChar & 0xC0) != 0xC0) return false; // sanity check: high bit should not be set without the next highest bit being set too.

			int aBytesRead[6];
			int* aBytesReadPtr = &aBytesRead[0];

			*aBytesReadPtr++ = aTempChar;

			int aLen;
			for (aLen = 0; aLen < (int)(sizeof(aMaskData)/sizeof(*aMaskData)); ++aLen)
			{
				if ( (aTempChar & aMaskData[aLen]) == ((aMaskData[aLen] << 1) & aMaskData[aLen]) ) break;
			}
			if (aLen >= (int)(sizeof(aMaskData)/sizeof(*aMaskData))) return false;

			aTempChar &= ~aMaskData[aLen];
			int aTotalLen = aLen+1;

			DBG_ASSERTE(aTotalLen >= 2 && aTotalLen <= 6);

			while (aLen > 0)
			{
				if (p_fread(&aChar, 1, 1, mFile) != 1) return false;
				int anExtraChar = aChar;
				if ((anExtraChar & 0xC0) != 0x80) return false; // sanity check: high bit set, and next highest bit NOT set.

				*aBytesReadPtr++ = anExtraChar;

				aTempChar = (aTempChar << 6) | (anExtraChar & 0x3F);
				--aLen;
			}

			// validate substrings
			bool valid = true;
			switch (aTotalLen)
			{
				case 2:
					valid = !((aBytesRead[0] & 0x3E) == 0);
					break;
				case 3:
					valid = !((aBytesRead[0] & 0x1F) == 0 && (aBytesRead[1] & 0x20) == 0);
					break;
				case 4:
					valid = !((aBytesRead[0] & 0x0F) == 0 && (aBytesRead[1] & 0x30) == 0);
					break;
				case 5:
					valid = !((aBytesRead[0] & 0x07) == 0 && (aBytesRead[1] & 0x38) == 0);
					break;
				case 6:
					valid = !((aBytesRead[0] & 0x03) == 0 && (aBytesRead[1] & 0x3C) == 0);
					break;
			}
			if (!valid) return false;
		}

		if ( (aTempChar >= 0xD800 && aTempChar <= 0xDFFF) || (aTempChar >= 0xFFFE && aTempChar <= 0xFFFF) ) return false;

		if (aTempChar == 0xFEFF && mFirstChar) // zero-width non breaking space as the first char is a byte order marker.
		{
			mFirstChar = false;
			return GetUTF8Char(theChar, error);
		}

		*theChar = (wchar_t)aTempChar;
		*error = false;
		return true;		
	}

	*error = false;
	return false;
}

//0x5BB3D0
bool EncodingParser::GetUTF16Char(wchar_t* theChar, bool* error)
{
	wchar_t aTempChar = 0;
	if (p_fread(&aTempChar, 2, 1, mFile) != 1)
		return false;

	if (mFirstChar)
	{
		mFirstChar = false;
		if (aTempChar == 0xFEFF)
		{
			mByteSwap = false;
			return GetUTF16Char(theChar, error);
		}
		else if (aTempChar == 0xFFFE)
		{
			mByteSwap = true;
			return GetUTF16Char(theChar, error);
		}
	}
	if (mByteSwap) aTempChar = (wchar_t)((aTempChar << 8) | (aTempChar >> 8));

	// [1051] 原版 5BB46C／5BB4B4 代理对的判断是 and FC00h（1.30 是 and D800h／DC00h），组合时第二个字取低 10 位（5BB4CA and eax,3FFh）；
	//        5BB47E 读第二个字之前 *error = true，5BB4E4 成功返回之前 *error = false（两条路在 5BB4D6 合流）
	if ((aTempChar & 0xFC00) == 0xD800)
	{
		*error = true;
		wchar_t aNextChar = 0;
		if (p_fread(&aNextChar, 2, 1, mFile) != 1)
			return false;

		if (mByteSwap) aNextChar = (wchar_t)((aNextChar << 8) | (aNextChar >> 8));
		if ((aNextChar & 0xFC00) == 0xDC00)
		{
			*theChar = (wchar_t)((((aTempChar & ~0xFC00) << 10) | (aNextChar & ~0xFC00)) + 0x10000);
		}
		else return false;
	}
	else *theChar = aTempChar;

	*error = false;
	return true;
}

//0x5BB4F0
bool EncodingParser::GetUTF16LEChar(wchar_t* theChar, bool* error)
{
	wchar_t aTempChar = 0;
	if (p_fread(&aTempChar, 2, 1, mFile) != 1)
		return false;

	aTempChar = WORD_LITTLEE_TO_NATIVE(aTempChar);

	// [1051] 原版 5BB527／5BB559 代理对的判断是 and FC00h，组合时第二个字取低 10 位（5BB56D and ecx,3FFh）；
	//        5BB537 读第二个字之前 *error = true，5BB582 成功返回之前 *error = false。
	//        和 1.30 一样：第二个字是由第一个字转换来的（5BB553 读的是 [esp+10h]），不是代理对时不写 *theChar
	if ((aTempChar & 0xFC00) == 0xD800)
	{
		*error = true;
		wchar_t aNextChar = 0;
		if (p_fread(&aNextChar, 2, 1, mFile) != 1)
			return false;

		aNextChar = WORD_LITTLEE_TO_NATIVE(aTempChar);
		if ((aNextChar & 0xFC00) == 0xDC00)
		{
			*theChar = (wchar_t)((((aTempChar & ~0xFC00) << 10) | (aNextChar & ~0xFC00)) + 0x10000);
		}
		else return false;
	}

	*error = false;
	return true;
}

//0x5BB590
bool EncodingParser::GetUTF16BEChar(wchar_t* theChar, bool* error)
{
	wchar_t aTempChar = 0;
	if (p_fread(&aTempChar, 2, 1, mFile) != 1)
		return false;

	aTempChar = WORD_BIGE_TO_NATIVE(aTempChar);

	// [1051] 原版 5BB5D3／5BB60F 代理对的判断是 and FC00h，组合时第二个字取低 10 位（5BB620 and eax,3FFh）；
	//        5BB5E3 读第二个字之前 *error = true，5BB635 成功返回之前 *error = false。
	//        和 1.30 一样：第二个字是由第一个字转换来的（5BB5FF 读的是 [esp+10h]），不是代理对时不写 *theChar
	if ((aTempChar & 0xFC00) == 0xD800)
	{
		*error = true;
		wchar_t aNextChar = 0;
		if (p_fread(&aNextChar, 2, 1, mFile) != 1)
			return false;

		aNextChar = WORD_BIGE_TO_NATIVE(aTempChar);
		if ((aNextChar & 0xFC00) == 0xDC00)
		{
			*theChar = (wchar_t)((((aTempChar & ~0xFC00) << 10) | (aNextChar & ~0xFC00)) + 0x10000);
		}
		else return false;
	}

	*error = false;
	return true;
}

//0x5BB650
bool EncodingParser::OpenFile(const std::string& theFileName)
{
	mFile = p_fopen(theFileName.c_str(), "r");

	if (mFile == NULL)
		return false;

	if (!mForcedEncodingType)
	{
		p_fseek(mFile, 0, SEEK_END);
		long aFileLen = p_ftell(mFile);
		p_fseek(mFile, 0, SEEK_SET);

		mGetCharFunc = &EncodingParser::GetAsciiChar;
		if (aFileLen >= 2) // UTF-16?
		{
			int aChar1 = p_fgetc(mFile);
			int aChar2 = p_fgetc(mFile);

			if ( (aChar1 == 0xFF && aChar2 == 0xFE) || (aChar1 == 0xFE && aChar2 == 0xFF) )
				mGetCharFunc = &EncodingParser::GetUTF16Char;

			p_ungetc(aChar2, mFile);
			p_ungetc(aChar1, mFile);
		}
		// 原版 5BB705 cmp [ebx+18h],5BB180 / jne：是比较（1.30 的 XMLParser::OpenFile 这里写成了赋值）
		if (mGetCharFunc == &EncodingParser::GetAsciiChar)
		{
			if (aFileLen >= 3) // UTF-8?
			{
				int aChar1 = p_fgetc(mFile);
				int aChar2 = p_fgetc(mFile);
				int aChar3 = p_fgetc(mFile);

				if (aChar1 == 0xEF && aChar2 == 0xBB && aChar3 == 0xBF)
					mGetCharFunc = &EncodingParser::GetUTF8Char;

				p_ungetc(aChar3, mFile);
				p_ungetc(aChar2, mFile);
				p_ungetc(aChar1, mFile);
			}
		}
	}

	mFirstChar = true;
	return true;
}

//0x5BB780
bool EncodingParser::CloseFile()
{
	if (mFile != NULL)
	{
		p_fclose(mFile);
		mFile = NULL;
		return true;
	}

	return false;
}

//0x5BB7B0
bool EncodingParser::EndOfFile()
{
	if (mBufferedText.size() > 0)
		return false;

	if (mFile != NULL)
		return p_feof(mFile) != 0;

	return true;
}

//0x5BB7F0
void EncodingParser::SetStringSource(const std::wstring& theString)
{
	int aSize = theString.size();

	mBufferedText.resize(aSize);
	for (int i = 0; i < aSize; i++)
		mBufferedText[i] = theString[aSize - i - 1];
}

//0x5BB880
EncodingParser::GetCharReturnType EncodingParser::GetChar(wchar_t* theChar)
{
	if (theChar == NULL)
		return FAILURE;

	if (mBufferedText.size() > 0)
	{
		*theChar = mBufferedText.back();
		mBufferedText.pop_back();
		return SUCCESSFUL;
	}

	if (mFile != NULL && !p_feof(mFile))
	{
		bool error = false;
		if ((this->*mGetCharFunc)(theChar, &error))
			return SUCCESSFUL;

		return error ? INVALID_CHARACTER : END_OF_FILE;
	}

	return END_OF_FILE;
}

//0x5BB920
bool EncodingParser::PutChar(const wchar_t& theChar)
{
	mBufferedText.push_back(theChar);
	return true;
}

//0x5BB940
bool EncodingParser::PutString(const std::wstring& theString)
{
	// 原版 5BB96C 先把缓冲区加长（call 5BD9B0，和 SetStringSource 的 resize 是同一个函数），
	// 再用两个反向迭代器把字符串倒着拷到原来的结尾之后（5BB9B5、5BB9CE 建迭代器，5BBA02 call 5C4990）
	int anOldSize = mBufferedText.size();
	mBufferedText.resize(anOldSize + theString.size());
	std::copy(theString.rbegin(), theString.rend(), mBufferedText.begin() + anOldSize);
	return true;
}
