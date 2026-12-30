#ifndef __REGKEY_H__
#define __REGKEY_H__

// [1051] Crypt 模块的注册码函数（原版 5DB090～5DB4C4，排在 BigInt 之后、MD5 之前）。照 1051 的机器码写出来。
//        HashData、HashString、KeyToInt、gRegKeyTranslationTable 有测试版的公开符号为证；
//        文件名 RegKey.h 见于公开框架 1.2 的 SexyApp.cpp 第 3 行。参数的名字是推测的。

#include "BigInt.h"


extern const char gRegKeyTranslationTable[][2];


BigInt HashData(const char* theData, int theDataLen, int theBitsNeeded);
BigInt HashString(const std::string& theString, int theBitsNeeded);
BigInt KeyToInt(const std::string& theKey);


#endif //__REGKEY_H__
