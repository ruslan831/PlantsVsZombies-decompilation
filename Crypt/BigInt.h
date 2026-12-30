#ifndef __BIGINT_H__
#define __BIGINT_H__

// [1051] 原版有、公开的框架都没有的 Crypt 模块里的大整数类。没有现成的原始码，照 1051 的机器码写出来：
//        函数 5D9D40～5DB08F（排在 PakInterface 之后），虚表 676B04（只有一格：删除式析构函数 5D9D60），
//        53 个元素的全局数组 75B430（动态初始化 650680、atexit 651010）。
//        类名、函数和 18 个运算子的名字都有测试版的公开符号为证（?Resize@BigInt@@、??4BigInt@@ 等），
//        类名、从字符串构造、ModPow、operator== 也见于公开框架 1.2 的 SexyApp.cpp；成员与参数的名字是推测的。
//        大小 14h：虚表（+0）、mNegative（+4，bool）、mData（+8，每格 16 位的数字，低位在前）、mLength（+0Ch，用到的格数）、mCapacity（+10h，配置的格数）。

#include "../SexyAppFramework/Common.h"

// BigInt 是全局命名空间的类：1051 的 RTTI 型别名是 ".?AVBigInt@@"（6A600C），
//        测试版 0.9.9.1029 的修饰名里也没有 Sexy
class BigInt
{
public:
	bool					mNegative;
	unsigned short*			mData;
	int						mLength;
	int						mCapacity;

public:
	BigInt();
	BigInt(int theValue);
	BigInt(const BigInt& theBigInt);
	BigInt(const std::string& theString);
	virtual ~BigInt();

protected:
	void					Resize(int theCapacity);
	void					DoubleSize();
	void					Trim();
	void					SetZero();
	bool					IsOdd();
	bool					IsNegative() const;
	int						NumWords() const;
public:
	int						NumBits() const;
protected:
	unsigned short			HighWord() const;
	unsigned short			GetWord(int theIndex) const;
	void					SetWord(int theIndex, unsigned short theValue);
public:
	void					Divide(const BigInt& theDivisor, BigInt& theQuotient, BigInt& theRemainder) const;
	BigInt&					ShiftLeft(int theBits);
	BigInt&					ShiftRight(int theBits);

	bool					operator==(const BigInt& theBigInt) const;
	bool					operator<(const BigInt& theBigInt) const;
	bool					operator>(const BigInt& theBigInt) const;
	bool					operator>=(const BigInt& theBigInt) const;
	BigInt					operator-() const;
	BigInt&					operator=(const BigInt& theBigInt);
	BigInt&					operator*=(const BigInt& theBigInt);
	BigInt&					operator+=(const BigInt& theBigInt);
	BigInt&					operator<<=(int theBits);
	BigInt&					operator>>=(int theBits);
	BigInt&					operator|=(const BigInt& theBigInt);
	BigInt					operator+(const BigInt& theBigInt) const;
	BigInt					operator-(const BigInt& theBigInt) const;
	BigInt					operator*(const BigInt& theBigInt) const;
	BigInt					operator%(const BigInt& theBigInt) const;
	BigInt					operator<<(int theBits) const;
	BigInt					operator>>(int theBits) const;
	BigInt					operator|(const BigInt& theBigInt) const;

	BigInt					ModPow(const BigInt& theExponent, const BigInt& theModulus) const;
};

#endif //__BIGINT_H__
