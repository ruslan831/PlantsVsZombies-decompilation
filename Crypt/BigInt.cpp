// [1051] 这个文件是从 1051 的机器码写出来的（公开的框架都没有 Crypt 模块的原始码）。
//        原版的位置：函数 5D9D40～5DB08F（这个模块 45 个函数里的前 38 个，含编译器产生的 5D9D60；排在 PakInterface 之后），虚表 676B04，
//        全局数组 75B430（动态初始化 650680，是 CRT 初始化表的最后一个；atexit 651010）。
//        NumWords 没有自己的函数体：它和 ImageLib::Image::GetBits（5CC2C0，mov eax,[eax+0Ch]）函数体相同，被连结器合并了。
//        名字的依据见 BigInt.h；没有写依据的名字都是推测的。

#include "BigInt.h"

using namespace Sexy;

// [1051] 函数的次序照原版的地址；5D9D60 是编译器产生的删除式析构函数（呼叫 5D9EE0 再 operator delete）
//0x5D9D40
BigInt::BigInt()
{
	mNegative = false;
	mData = NULL;
	mLength = 0;
	mCapacity = 0;
}

// [1051] 先配置 8 格、长度 2，低 16 位放第 0 格、高 16 位（算术右移）放第 1 格，再去掉开头的 0；负数先取绝对值
//0x5D9D80
BigInt::BigInt(int theValue)
{
	mData = new unsigned short[8];
	mCapacity = 8;
	mLength = 2;
	if (theValue < 0)
	{
		mNegative = true;
		theValue = -theValue;
	}
	else
		mNegative = false;
	mData[0] = theValue & 0xFFFF;
	mData[1] = theValue >> 16;
	Trim();
}

//0x5D9DD0
BigInt::BigInt(const BigInt& theBigInt)
{
	mData = NULL;
	mLength = 0;
	mCapacity = 0;
	*this = theBigInt;
}

// [1051] 十六进位字串：每个字元先 *this <<= 4 再 |= 那一位的值。原版不设 mNegative（5D9E1C～5D9E28 只清 +8、+0Ch、+10h），
//        A～F 的判断不是 else if（0～9、a～f 两支都跳到 5D9E72 再判断一次）
//0x5D9DF0
BigInt::BigInt(const std::string& theString)
{
	mData = NULL;
	mLength = 0;
	mCapacity = 0;
	for (int i = 0; i < (int)theString.length(); i++)
	{
		char aChar = theString[i];
		int aDigit = 0;
		if (aChar >= '0' && aChar <= '9')
			aDigit = aChar - '0';
		else if (aChar >= 'a' && aChar <= 'f')
			aDigit = aChar - 'a' + 10;
		if (aChar >= 'A' && aChar <= 'F')
			aDigit = aChar - 'A' + 10;
		*this <<= 4;
		*this |= aDigit;
	}
}

//0x5D9EE0
BigInt::~BigInt()
{
	delete[] mData;
}

// [1051] 重新配置 theCapacity 格，旧的内容照 mLength 复制过去
//0x5D9F00
void BigInt::Resize(int theCapacity)
{
	mCapacity = theCapacity;
	unsigned short* aNewData = new unsigned short[mCapacity];
	if (mLength > 0)
		memcpy(aNewData, mData, mLength * 2);
	delete[] mData;
	mData = aNewData;
}

//0x5D9F50
void BigInt::DoubleSize()
{
	if (mCapacity == 0)
		Resize(8);
	else
		Resize(mCapacity * 2);
}

// [1051] 去掉最高位那一端的 0（原版的条件是 cmp 1／jl，所以写成 >= 1）
//0x5D9F70
void BigInt::Trim()
{
	while (mLength >= 1 && mData[mLength - 1] == 0)
		mLength--;
}

//0x5D9FA0
void BigInt::SetZero()
{
	mNegative = false;
	mLength = 0;
}

//0x5D9FB0
bool BigInt::IsOdd()
{
	if (mLength == 0)
		return false;
	return (mData[0] & 1) != 0;
}

//0x5D9FD0
bool BigInt::IsNegative() const
{
	return mNegative;
}

// [1051] 二进位的位数：最高一格的最高一个 1 的位置
//0x5D9FE0
int BigInt::NumBits() const
{
	unsigned short aTopDigit = HighWord();
	for (int i = 15; i >= 0; i--)
	{
		if (aTopDigit & (1 << i))
			return (mLength - 1) * 16 + i + 1;
	}
	return 0;
}

//0x5DA020
unsigned short BigInt::HighWord() const
{
	if (mLength == 0)
		return 0;
	return mData[mLength - 1];
}

//0x5DA040
unsigned short BigInt::GetWord(int theIndex) const
{
	if (theIndex >= mLength)
		return 0;
	return mData[theIndex];
}

// [1051] 位置超过长度时先补 0 到 theIndex，再接在最后；格数不够时 DoubleSize
//0x5DA060
void BigInt::SetWord(int theIndex, unsigned short theValue)
{
	while (theIndex >= mLength + 1)
	{
		if (mLength >= mCapacity)
			DoubleSize();
		mData[mLength] = 0;
		mLength++;
	}
	if (theIndex >= mLength)
	{
		if (mLength >= mCapacity)
			DoubleSize();
		mData[mLength] = theValue;
		mLength++;
	}
	else
		mData[theIndex] = theValue;
}

// [1051] 二进位长除法：this 是被除数、theDivisor 是除数，商放 theQuotient、余数放 theRemainder（原版 theRemainder 由 ebx 传入）。
//        余数左移一位、补进被除数的第 i 位、减去除数、去掉开头的 0 都是直接写在这里的（原版没有呼叫）；
//        借位的那个 while 原版没有把 j 加一（5DA293～5DA2B3），照写。商的正负号最后才设，余数不设
//0x5DA0D0
void BigInt::Divide(const BigInt& theDivisor, BigInt& theQuotient, BigInt& theRemainder) const
{
	theQuotient.SetZero();
	if (theDivisor > *this)
	{
		theRemainder = *this;
		return;
	}

	int aShift = NumBits() - theDivisor.NumBits() + 1;
	theRemainder = *this;
	if (theRemainder.mCapacity == 0)
		theRemainder.DoubleSize();
	theRemainder.ShiftRight(aShift);

	for (int i = aShift - 1; i >= 0; i--)
	{
		int aCarry = 0;
		int j;
		for (j = 0; j < theRemainder.mLength; j++)
		{
			int aValue = theRemainder.mData[j] * 2 + aCarry;
			aCarry = aValue >> 16;
			theRemainder.mData[j] = aValue;
		}
		if (aCarry != 0)
		{
			if (theRemainder.mLength == theRemainder.mCapacity)
				theRemainder.DoubleSize();
			theRemainder.mData[theRemainder.mLength] = aCarry;
			theRemainder.mLength++;
		}

		int aDigitIndex = i / 16;
		int aBitIndex = i % 16;
		if (mData[aDigitIndex] & (1 << aBitIndex))
		{
			if (theRemainder.mLength == 0)
			{
				theRemainder.mLength = 1;
				theRemainder.mData[0] = 1;
			}
			else
				theRemainder.mData[0] |= 1;
		}

		if (theRemainder >= theDivisor)
		{
			if (aDigitIndex >= theQuotient.mLength)
			{
				while (aDigitIndex >= theQuotient.mCapacity)
					theQuotient.DoubleSize();
				while (aDigitIndex > theQuotient.mLength)
				{
					theQuotient.mData[theQuotient.mLength] = 0;
					theQuotient.mLength++;
				}
				theQuotient.mData[theQuotient.mLength++] = 1 << aBitIndex;
			}
			else
				theQuotient.mData[aDigitIndex] |= 1 << aBitIndex;

			int aBorrow = 0;
			for (j = 0; j < theDivisor.mLength; j++)
			{
				int aValue = theRemainder.mData[j] - theDivisor.mData[j] - aBorrow;
				if (aValue < 0)
				{
					aBorrow = 1;
					aValue += 0x10000;
				}
				else
					aBorrow = 0;
				theRemainder.mData[j] = aValue;
			}
			while (aBorrow > 0)
			{
				int aValue = theRemainder.mData[j] - aBorrow;
				if (aValue < 0)
				{
					aBorrow = 1;
					aValue += 0x10000;
				}
				else
					aBorrow = 0;
				theRemainder.mData[j] = aValue;
			}
			while (theRemainder.mLength > 0 && theRemainder.mData[theRemainder.mLength - 1] == 0)
				theRemainder.mLength--;
		}
	}

	theQuotient.mNegative = IsNegative() ^ theDivisor.IsNegative();
}

// [1051] 原版没有自己的函数体（见文件开头），呼叫处都是 call 5CC2C0；在文件里的位置是选的
int BigInt::NumWords() const
{
	return mLength;
}

// [1051] 就地左移（原版 this 由 ecx、位数由 eax 传入）
//0x5DA310
BigInt& BigInt::ShiftLeft(int theBits)
{
	int aLength = NumWords();
	int aDigitShift = theBits / 16;
	if (aDigitShift > 0)
	{
		while (mLength + aDigitShift - 1 >= mCapacity)
			DoubleSize();
		memcpy(mData + aDigitShift, mData, mLength * 2);
		for (int i = 0; i < aDigitShift; i++)
			mData[i] = 0;
		mLength += aDigitShift;
	}

	int aCarry = 0;
	for (int i = 0; i < aLength; i++)
	{
		int aValue = (GetWord(i + aDigitShift) << (theBits % 16)) + aCarry;
		aCarry = aValue >> 16;
		SetWord(i + aDigitShift, aValue);
	}
	if (aCarry != 0)
		SetWord(aLength + aDigitShift, aCarry);
	return *this;
}

// [1051] 就地右移；所有的格都移出时长度归零、mNegative 清掉。aCarry 在开头就设 0：原版用同一个 ebx 当进位和清零用的 0（5DA414～5DA424）。
//        回圈里原版先在 edx 里算新的进位（shl edx,cl）、再就地算这一格（sar eax,cl）、调用 SetWord 之前才把新进位搬进 ebx（5DA480～5DA491）；
//        照这个次序写，逐字节相同
//0x5DA400
BigInt& BigInt::ShiftRight(int theBits)
{
	int aDigitShift = theBits / 16;
	int aCarry = 0;
	if (aDigitShift > 0)
	{
		if (aDigitShift >= mLength)
		{
			mLength = 0;
			mNegative = false;
			return *this;
		}
		mLength -= aDigitShift;
		memcpy(mData, mData + aDigitShift, mLength * 2);
	}

	for (int i = NumWords() - 1; i >= 0; i--)
	{
		// 新进位先放在自己的区域变数 aNewCarry，这一格算好、写回 aDigit 之后，
		//        调用 SetWord 之前才把新进位搬回 aCarry（原版的次序见函数前的说明）。
		//        单独编译和测试版 5D9E20 逐条相同，整个建置和 1051 的 5DA400 逐字节相同
		int aDigit = GetWord(i);
		int aNewCarry = (aDigit << (16 - theBits % 16)) & 0xFFFF;
		aDigit = (aDigit >> (theBits % 16)) + aCarry;
		aCarry = aNewCarry;
		SetWord(i, aDigit);
	}
	Trim();
	return *this;
}

// [1051] 只比长度与每一格，不比正负号
//0x5DA4B0
bool BigInt::operator==(const BigInt& theBigInt) const
{
	if (mLength != theBigInt.mLength)
		return false;
	for (int i = 0; i < mLength; i++)
	{
		if (mData[i] != theBigInt.mData[i])
			return false;
	}
	return true;
}

//0x5DA4F0
bool BigInt::operator<(const BigInt& theBigInt) const
{
	if (IsNegative())
	{
		if (!theBigInt.IsNegative())
			return true;
		if (mLength > theBigInt.mLength)
			return true;
		if (mLength < theBigInt.mLength)
			return false;
		for (int i = mLength - 1; i >= 0; i--)
		{
			if (mData[i] < theBigInt.mData[i])
				return false;
			if (mData[i] > theBigInt.mData[i])
				return true;
		}
		return false;
	}
	else
	{
		if (theBigInt.IsNegative())
			return false;
		if (mLength > theBigInt.mLength)
			return false;
		if (mLength < theBigInt.mLength)
			return true;
		for (int i = mLength - 1; i >= 0; i--)
		{
			if (mData[i] < theBigInt.mData[i])
				return true;
			if (mData[i] > theBigInt.mData[i])
				return false;
		}
		return false;
	}
}

//0x5DA5A0
bool BigInt::operator>(const BigInt& theBigInt) const
{
	return !(*this == theBigInt) && !(*this < theBigInt);
}

//0x5DA5D0
bool BigInt::operator>=(const BigInt& theBigInt) const
{
	return !(*this < theBigInt);
}

//0x5DA5E0
BigInt BigInt::operator-() const
{
	BigInt aResult(*this);
	aResult.mNegative = !aResult.mNegative;
	return aResult;
}

// [1051] 没有自我指派的检查：先抄长度与容量、释放旧的、照容量重新配置再复制
//0x5DA600
BigInt& BigInt::operator=(const BigInt& theBigInt)
{
	mLength = theBigInt.mLength;
	mCapacity = theBigInt.mCapacity;
	delete[] mData;
	mData = new unsigned short[mCapacity];
	if (mLength > 0)
		memcpy(mData, theBigInt.mData, mLength * 2);
	mNegative = theBigInt.mNegative;
	return *this;
}

//0x5DA660
BigInt& BigInt::operator*=(const BigInt& theBigInt)
{
	*this = *this * theBigInt;
	return *this;
}

//0x5DA6D0
BigInt& BigInt::operator+=(const BigInt& theBigInt)
{
	*this = *this + theBigInt;
	return *this;
}

//0x5DA740
BigInt& BigInt::operator<<=(int theBits)
{
	*this = *this << theBits;
	return *this;
}

// [1051] 唯一的呼叫者是 ModPow 的 >>= 1，原版里位数这个参数被 LTCG 当常数搬进去了（5DA7B0、5DADB0 都没有这个参数）
//0x5DA7B0
BigInt& BigInt::operator>>=(int theBits)
{
	*this = *this >> theBits;
	return *this;
}

//0x5DA810
BigInt& BigInt::operator|=(const BigInt& theBigInt)
{
	*this = *this | theBigInt;
	return *this;
}

// [1051] 有负数时转成减法；两边都不是负数才逐格相加。长度用 max 巨集（原版 NumWords 呼叫三次）
//0x5DA880
BigInt BigInt::operator+(const BigInt& theBigInt) const
{
	if (theBigInt.IsNegative())
		return *this - (-theBigInt);
	if (IsNegative())
		return theBigInt - (-*this);

	BigInt aResult;
	int aLength = max(NumWords(), theBigInt.NumWords());
	int aCarry = 0;
	for (int i = 0; i < aLength; i++)
	{
		int aSum = GetWord(i) + theBigInt.GetWord(i) + aCarry;
		aResult.SetWord(i, aSum);
		aCarry = aSum >> 16;
	}
	if (aCarry > 0)
		aResult.SetWord(aLength, aCarry);
	return aResult;
}

//0x5DA9D0
BigInt BigInt::operator-(const BigInt& theBigInt) const
{
	if (theBigInt.IsNegative())
		return *this + (-theBigInt);
	if (IsNegative())
		return -(-*this + theBigInt);
	if (theBigInt > *this)
		return -(theBigInt - *this);

	BigInt aResult;
	int aLength = max(NumWords(), theBigInt.NumWords());
	int aBorrow = 0;
	for (int i = 0; i < aLength; i++)
	{
		int aDiff = GetWord(i) - aBorrow - theBigInt.GetWord(i);
		if (aDiff < 0)
		{
			aBorrow = 1;
			aDiff += 0x10000;
		}
		else
			aBorrow = 0;
		aResult.SetWord(i, aDiff);
	}
	aResult.Trim();
	return aResult;
}

// [1051] 逐格乘再加进结果；进位用无号数（5DAC29 shr）
//0x5DAB70
BigInt BigInt::operator*(const BigInt& theBigInt) const
{
	BigInt aResult;
	for (int i = 0; i < theBigInt.NumWords(); i++)
	{
		int aDigit = theBigInt.GetWord(i);
		BigInt aRow;
		unsigned int aCarry = 0;
		for (int j = 0; j < NumWords(); j++)
		{
			unsigned int aValue = GetWord(j) * aDigit + aCarry;
			aRow.SetWord(j + i, aValue);
			aCarry = aValue >> 16;
		}
		if (aCarry != 0)
			aRow.SetWord(NumWords() + i, aCarry);
		aResult += aRow;
	}
	aResult.mNegative = IsNegative() ^ theBigInt.IsNegative();
	return aResult;
}

//0x5DACC0
BigInt BigInt::operator%(const BigInt& theBigInt) const
{
	BigInt aQuotient;
	BigInt aRemainder;
	Divide(theBigInt, aQuotient, aRemainder);
	return aRemainder;
}

//0x5DAD40
BigInt BigInt::operator<<(int theBits) const
{
	BigInt aResult(*this);
	aResult.ShiftLeft(theBits);
	return aResult;
}

//0x5DADB0
BigInt BigInt::operator>>(int theBits) const
{
	BigInt aResult(*this);
	aResult.ShiftRight(theBits);
	return aResult;
}

//0x5DAE20
BigInt BigInt::operator|(const BigInt& theBigInt) const
{
	BigInt aResult;
	int aLength = max(NumWords(), theBigInt.NumWords());
	for (int i = 0; i < aLength; i++)
		aResult.SetWord(i, GetWord(i) | theBigInt.GetWord(i));
	return aResult;
}

// [1051] 平方乘法：结果从 1 开始，指数是奇数就乘进去再取模，指数右移一位、底数平方再取模
//0x5DAEE0
BigInt BigInt::ModPow(const BigInt& theExponent, const BigInt& theModulus) const
{
	BigInt aResult(1);
	BigInt aBase(*this);
	BigInt anExponent(theExponent);
	while (anExponent > 0)
	{
		if (anExponent.IsOdd())
			aResult = (aResult * aBase) % theModulus;
		anExponent >>= 1;
		aBase = (aBase * aBase) % theModulus;
	}
	return aResult;
}

// [1051] 75B430：53 个 BigInt 的全局数组，内容是 3 到 251 的质数（动态初始化 650680 依序以 BigInt(int) 构造，
//        atexit 的 651010 用 eh vector destructor iterator 以 ~BigInt（5D9EE0）析构 35h 个、每个 14h）。
//        原版除了这两个函数没有程序码引用它（用到它的函数大概没有人呼叫、被连结器丢掉了）。名字有测试版的公开符号 ?gSmallPrimes@@3PAVBigInt@@A 为证
BigInt gSmallPrimes[53] =
{
	3, 5, 7, 11, 13, 17, 19, 23, 29, 31, 37, 41, 43, 47, 53, 59, 61, 67, 71, 73, 79, 83, 89, 97,
	101, 103, 107, 109, 113, 127, 131, 137, 139, 149, 151, 157, 163, 167, 173, 179, 181, 191, 193, 197, 199,
	211, 223, 227, 229, 233, 239, 241, 251
};
