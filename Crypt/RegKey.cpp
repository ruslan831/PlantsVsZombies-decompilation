// [1051] 这个文件是从 1051 的机器码写出来的：原版 5DB090（HashData）、5DB1A0（HashString）、5DB1F0（KeyToInt），
//        gRegKeyTranslationTable 在 664DB0（94 组、每组 2 字节，最后一组是 0）。名字的依据见 RegKey.h。

#include "RegKey.h"
#include "md5.h"

using namespace Sexy;
char* aKeyLetters = "234679ACDEFGHJKLMNPQRTUVWXYZ"; // 测试版 map 的 ?aKeyLetters@@3PADA（CryptBuild.obj 的 .data 6AC544，紧接它的 _bad_alloc_Message）；1051 的 .data 69CC1C＝676ADC（同一个字母表），紧接 CryptBuild 的 _bad_alloc_Message 69CC18；下面 KeyToInt 读它
// [1051] 664DB0：注册名里的重音字母（高位字节）换成 ASCII 的对照表，Validate（5D1542～5D155A）逐组比对第一个字节
const char gRegKeyTranslationTable[][2] =
{
	{'\x80', 'C'}, {'\x81', 'u'}, {'\x82', 'e'}, {'\x83', 'a'}, {'\x84', 'a'}, {'\x85', 'a'}, {'\x86', 'a'}, {'\x87', 'c'},
	{'\x88', 'e'}, {'\x89', 'e'}, {'\x8A', 'e'}, {'\x8B', 'i'}, {'\x8C', 'i'}, {'\x8D', 'i'}, {'\x8E', 'A'}, {'\x8F', 'A'},
	{'\x90', 'E'}, {'\x91', 'a'}, {'\x92', 'A'}, {'\x93', 'o'}, {'\x94', 'o'}, {'\x95', 'o'}, {'\x96', 'u'}, {'\x97', 'u'},
	{'\x98', 'y'}, {'\x99', 'O'}, {'\x9A', 'U'}, {'\xA0', 'a'}, {'\xA1', 'i'}, {'\xA2', 'o'}, {'\xA3', 'u'}, {'\xA4', 'n'},
	{'\xA5', 'N'}, {'\xC0', 'A'}, {'\xC1', 'A'}, {'\xC2', 'A'}, {'\xC3', 'A'}, {'\xC4', 'A'}, {'\xC5', 'A'}, {'\xC6', 'A'},
	{'\xC7', 'C'}, {'\xC8', 'E'}, {'\xC9', 'E'}, {'\xCA', 'E'}, {'\xCB', 'E'}, {'\xCC', 'I'}, {'\xCD', 'I'}, {'\xCE', 'I'},
	{'\xCF', 'I'}, {'\xD0', 'D'}, {'\xD1', 'N'}, {'\xD2', 'O'}, {'\xD3', 'O'}, {'\xD4', 'O'}, {'\xD5', 'O'}, {'\xD6', 'O'},
	{'\xD8', 'O'}, {'\xD9', 'U'}, {'\xDA', 'U'}, {'\xDB', 'U'}, {'\xDC', 'U'}, {'\xDD', 'Y'}, {'\xDE', 'b'}, {'\xDF', 'B'},
	{'\xE0', 'a'}, {'\xE1', 'a'}, {'\xE2', 'a'}, {'\xE3', 'a'}, {'\xE4', 'a'}, {'\xE5', 'a'}, {'\xE6', 'a'}, {'\xE7', 'c'},
	{'\xE8', 'e'}, {'\xE9', 'e'}, {'\xEA', 'e'}, {'\xEB', 'e'}, {'\xEC', 'i'}, {'\xED', 'i'}, {'\xEE', 'i'}, {'\xEF', 'i'},
	{'\xF0', 'o'}, {'\xF1', 'n'}, {'\xF2', 'o'}, {'\xF3', 'o'}, {'\xF4', 'o'}, {'\xF5', 'o'}, {'\xF6', 'o'}, {'\xF8', 'o'},
	{'\xF9', 'u'}, {'\xFA', 'u'}, {'\xFB', 'u'}, {'\xFC', 'u'}, {'\xFD', 'y'}, {0, 0}
};

// [1051] 资料的 MD5，16 个字节从第 0 个起逐个左移 8 位加进去，再右移到只剩 theBitsNeeded 位。两个呼叫者都传 94，LTCG 把它当常数搬进来（原版和这里都是）；
//        逐字节相同：原版回传的位址由 edi 传入（回圈变数在 ebp）、5DB168 是 add eax,-5Eh——位数要先存进区域变数 aNumBits 再减（见函数里的注释）
//0x5DB090
BigInt HashData(const char* theData, int theDataLen, int theBitsNeeded)
{
	MD5Context aContext;
	MD5Init(&aContext);
	MD5Update(&aContext, (unsigned char*)theData, theDataLen);
	unsigned char aDigest[16];
	MD5Final(aDigest, &aContext);

	BigInt aResult;
	for (int i = 0; i < 16; i++)
	{
		aResult <<= 8;
		aResult += aDigest[i];
	}
	// 第二个回圈照测试版写；两个测试版都有这个函数和这个回圈：
	//        1029 的 HashData 5DB6D0（回圈 5DB7B5～5DB81F）、1014 的 5CD940（5CDA25～5CDA8F），都在 sexyappframework:CryptBuild.obj。1051 的两个呼叫者都传 94，LTCG 算出次数 (94 + 3) / 4 - 32 = -8，
	//        把回圈整段消掉，只在例外处理表留下状态 2（上层 0、没有解构动作；FuncInfo 68B560）。用框架的编译选项、去掉 /GL 编这个档（测试版的编法）时，HashData 和 1029 逐字节相同（位址遮掉）。
	//        回圈变数名 i、次数整句写在 for 的条件里是选的（先存 (theBitsNeeded + 3) / 4、条件里再减 32 也逐字节相同；测试版的框架没有除错资讯，记不到名字）
	for (int i = 0; i < (theBitsNeeded + 3) / 4 - 32; i++)
	{
		aResult <<= 4;
		aResult += i % 16;
	}
	// 位数先存进区域变数再减：LTCG 把 theBitsNeeded 换成常数 94 之后，
	//        直接相减编成 sub eax,5Eh，先存再减才编成原版的 add eax,-5Eh（5DB168）。
	//        整个建置里 HashData（5DB090）、HashString（5DB1A0）、SexyApp::Validate（5D13A0）、CheckSignature（5D3ED0）逐字节相同
	int aNumBits = aResult.NumBits();
	aResult.ShiftRight(aNumBits - theBitsNeeded);
	return aResult;
}

//0x5DB1A0
BigInt HashString(const std::string& theString, int theBitsNeeded)
{
	return HashData(theString.c_str(), theString.length(), theBitsNeeded);
}

// [1051] 注册码转成数字：先去掉空白、1 换成 L、0／o／O 换成 Q、其余转大写；再逐字以 28 进位累加（字母表 676ADC）。
//        第二个回圈的长度用整理后的字串，取字元却是原来的 theKey（5DB358～5DB375 都是 ebx），照写；
//        从尾端数每第 6 个位置必须是 '-'，否则（或遇到字母表以外的字元）回传 0
//0x5DB1F0
BigInt KeyToInt(const std::string& theKey)
{
	std::string aCleanKey;
	for (int i = 0; i < (int)theKey.length(); i++)
	{
		if (theKey[i] == ' ')
			continue;
		if (theKey[i] == '1')
			aCleanKey += "L";
		else if ((theKey[i] == '0') || (theKey[i] == 'o') || (theKey[i] == 'O'))
			aCleanKey += 'Q';
		else
			aCleanKey += toupper(theKey[i]);
	}

	BigInt aResult;
	for (int j = 0; j < (int)aCleanKey.length(); j++)
	{
		char aChar = toupper(theKey[j]);
		if ((aCleanKey.length() - j) % 6 == 0)
		{
			if (aChar != '-')
				return BigInt(0);
		}
		else
		{
			// 读文件层级的 aKeyLetters：测试版 5DBAE4 mov edx,[6AC544]、5DBAF0 cmp byte ptr [edx+eax],cl；1051 5DB3D0 cmp byte ptr [eax+676ADC],cl（aKeyLetters 只读不写，LTCG 把它折成常数）
			int aValue = -1;
			for (int k = 0; k < 28; k++)
			{
				if (aKeyLetters[k] == aChar)
					aValue = k;
			}
			if (aValue == -1)
				return BigInt(0);
			aResult *= 28;
			aResult += aValue;
		}
	}
	return aResult;
}
