#include "Common.h"
#include "MTRand.h"
#include "Debug.h"
#include <direct.h>
#include <io.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <errno.h>
#include <aclapi.h>
#include <locale> // [1051] SetNumberLocale（5B01B0）

#include "PerfTimer.h"

HINSTANCE Sexy::gHInstance;
bool Sexy::gDebug = false;
// [1051] 上游的 gMTRand（这里是 gCommonMTRand）定义在 gAppDataFolder 的前面。原版的初始化表里 gAppDataFolder 的初始化函数（650530）在前、
//        gCommonMTRand 的（650550）在后
namespace Sexy
{
	std::string gAppDataFolder = "";
	MTRand gCommonMTRand;  // 原为命名空间外的 static Sexy::MTRand gMTRand;（公开框架 1.30 的写法）。名字、对外可见、在 Sexy 命名空间里：照测试版 map 的 ?gCommonMTRand@Sexy@@3VMTRand@1@A 与 ??__EgCommonMTRand@Sexy@@YAXXZ（sexyappframework:MiscBuild.obj）；紧接在 gAppDataFolder 后面的理由见上面两行
}

//0x5AF3F0
int Sexy::Rand()
{
	return gCommonMTRand.Next();
}

//0x5AF400
int Sexy::Rand(int range)
{
	return gCommonMTRand.Next((unsigned long)range);
}

//0x5AF410
float Sexy::Rand(float range)
{
	return gCommonMTRand.Next(range);
}

//0x5AF420
void Sexy::SRand(ulong theSeed)
{
	gCommonMTRand.SRand(theSeed);
}

//0x5AF430
bool Sexy::CheckFor98Mill()
{
	static bool needOsCheck = true;
	static bool is98Mill = false;

	if (needOsCheck)
	{
		bool invalid = false;
		OSVERSIONINFOEXA osvi;
		ZeroMemory(&osvi, sizeof(OSVERSIONINFOEXA));

		osvi.dwOSVersionInfoSize = sizeof(OSVERSIONINFOEXA);
		if( GetVersionExA((LPOSVERSIONINFOA)&osvi) == 0)
		{
			osvi.dwOSVersionInfoSize = sizeof (OSVERSIONINFOA);
			if ( GetVersionExA((LPOSVERSIONINFOA)&osvi) == 0)
				return false;
		}

		needOsCheck = false;
		is98Mill = osvi.dwPlatformId == VER_PLATFORM_WIN32_WINDOWS; // let's check Win95, 98, *AND* ME.
	}

	return is98Mill;
}

//0x5AF4E0
bool Sexy::CheckForVista()
{
	static bool needOsCheck = true;
	static bool isVista = false;

	if (needOsCheck)
	{
		bool invalid = false;
		OSVERSIONINFOEXA osvi;
		ZeroMemory(&osvi, sizeof(OSVERSIONINFOEXA));

		osvi.dwOSVersionInfoSize = sizeof(OSVERSIONINFOEXA);
		if( GetVersionExA((LPOSVERSIONINFOA)&osvi) == 0)
		{
			osvi.dwOSVersionInfoSize = sizeof (OSVERSIONINFOA);
			if ( GetVersionExA((LPOSVERSIONINFOA)&osvi) == 0)
				return false;
		}

		needOsCheck = false;
		isVista = osvi.dwMajorVersion >= 6;
	}

	return isVista;
}

//0x5AF590
std::string Sexy::GetAppDataFolder()
{
	return Sexy::gAppDataFolder;
}

//0x5AF5C0
void Sexy::SetAppDataFolder(const std::string& thePath)
{
	if (CheckForVista())
	{
		std::string aPath = thePath;
		if (!aPath.empty())
		{
			if (aPath[aPath.length()-1] != '\\' && aPath[aPath.length()-1] != '/')
				aPath += '\\';
		}

		Sexy::gAppDataFolder = aPath;
	}
}


//0x5AF6C0
std::string Sexy::URLEncode(const std::string& theString)
{
	char* aHexChars = "0123456789ABCDEF";

	std::string aString;

	for (unsigned i = 0; i < theString.length(); i++)
	{
		switch (theString[i])
		{
		// [1051] 5AF93C 的跳跃表：空格和下面几个字元一样编成 %XX（公开版是换成 '+'）
		case ' ':
		case '?':
		case '&':
		case '%':
		case '+':
		case '\r':
		case '\n':
		case '\t':
			aString.insert(aString.end(), '%');
			aString.insert(aString.end(), aHexChars[(theString[i] >> 4) & 0xF]);
			aString.insert(aString.end(), aHexChars[(theString[i]     ) & 0xF]);
			break;
		default:
			aString.insert(aString.end(), theString[i]);
		}
	}

	return aString;
}

//0x5AF980
std::string Sexy::StringToUpper(const std::string& theString)
{
	std::string aString;

	for (unsigned i = 0; i < theString.length(); i++)
		aString += toupper(theString[i]);

	return aString;
}

std::wstring Sexy::StringToUpper(const std::wstring& theString)
{
	std::wstring aString;

	for (unsigned i = 0; i < theString.length(); i++)
		aString += towupper(theString[i]);

	return aString;
}

//0x5AFA30
std::string Sexy::StringToLower(const std::string& theString)
{
	std::string aString;

	for (unsigned i = 0; i < theString.length(); i++)
		aString += tolower(theString[i]);

	return aString;
}

std::wstring Sexy::StringToLower(const std::wstring& theString)
{
	std::wstring aString;

	for (unsigned i = 0; i < theString.length(); ++i)
		aString += tolower(theString[i]);

	return aString;
}

//0x5AFAE0
std::wstring Sexy::StringToWString(const std::string &theString)
{
	std::wstring aString;
	aString.reserve(theString.length());
	for(size_t i = 0; i < theString.length(); ++i)
		aString += (unsigned char)theString[i];
	return aString;
}

// [1051] 原为 1.30 的 wcstombs 写法（16384 字节的缓冲区）。原版 5AFBB0 逐字符直接截成 char：
//   5AFBF0 mov eax,[ebx+14h] / 5AFBF5 cmp eax,ecx / jle 与 5AFC2C cmp esi,eax / jl：用有号比较的 for 循环；
//   5AFC1A movzx eax,word ptr [eax+2*esi] / push eax / call 5BBAD0：5BBAD0 取 end() 再呼叫 5BBA20
//   （insert(iterator, char)），即没有被内联的 push_back(char)；没有 reserve、没有 wcstombs。
//   原版读整个 word 再 push：写成 push_back((char)theString[i]) 或隐式转换时编译器只读低字节
//   （movzx eax,byte ptr），先放进 wchar_t 变量才和原版一致（对照建置）
//0x5AFBB0
// 第二个参数依 0.9.9.1029 的修饰名（名字是推测）。测试版的函数体会写它；1051 的函数体看不到，这里没有用到它
std::string Sexy::WStringToString(const std::wstring &theString, bool* theSuccess)
{
	std::string aString;
	for (int i = 0; i < (int)theString.length(); i++)
	{
		wchar_t aChar = theString[i];
		aString.push_back((char)aChar);
	}
	return aString;
}

//0x5AFC50
SexyString Sexy::StringToSexyString(const std::string& theString)
{
#ifdef _USE_WIDE_STRING
	return StringToWString(theString);
#else
	return SexyString(theString);
#endif
}

//0x5AFC80
SexyString Sexy::WStringToSexyString(const std::wstring &theString)
{
#ifdef _USE_WIDE_STRING
	return SexyString(theString);
#else
	return WStringToString(theString);
#endif
}

// 和 StringToSexyString 的函数体相同，两边都被链接器合并成同一个地址（原版 5AFC50），地址注解写在那一个上
std::string Sexy::SexyStringToString(const SexyString& theString)
{
#ifdef _USE_WIDE_STRING
	return WStringToString(theString);
#else
	return std::string(theString);
#endif
}

//0x5AFCA0
std::wstring Sexy::SexyStringToWString(const SexyString& theString)
{
#ifdef _USE_WIDE_STRING
	return std::wstring(theString);
#else
	return StringToWString(theString);
#endif
}

// 上游没有这个函数。测试版 map 有 Sexy::ToString(const std::string&)，和 StringToSexyString、SexyStringToString 合并在测试版 5A31F0
//        （函数体就是复制一份字串；单独编 MiscBuild 时和 SexyStringToString 的机器码逐位元组相同）；1051 里相同的函数合并在 5AFC50（59 处呼叫），
//        分不出其中有没有呼叫它的。位置是推测的（和 ToSexyString 放在一起）
std::string Sexy::ToString(const std::string& theString)
{
	return theString;
}

// [1051] 原版 5AFCC0（26 字节，原版有、1.30 没有；名字有测试版的公开符号 ?ToSexyString@Sexy@@ 为证，声明在 Common.h）：ecx 是回传的字串、eax 是传入的字串，
//        只是转呼叫 5AFC50 再回传。5AFC50 是 StringToSexyString 与 SexyStringToString 被链接器合并后的地址，
//        机器码分不出呼叫的是哪一个；这里照型别（收 std::string、回传 SexyString）写成 StringToSexyString。
//        全程式只有 ImageFont::ReadFromCache（58F5DA）呼叫它，把读出的字串转给 FontData::mFontErrorHeader
//0x5AFCC0
SexyString Sexy::ToSexyString(const std::string& theString)
{
	return StringToSexyString(theString);
}

//0x5AFCE0
std::string Sexy::Trim(const std::string& theString)
{
	int aStartPos = 0;
	while ( aStartPos < (int) theString.length() && isspace(theString[aStartPos]) )
		aStartPos++;

	int anEndPos = theString.length() - 1;
	while ( anEndPos >= 0 && isspace(theString[anEndPos]) )
		anEndPos--;

	return theString.substr(aStartPos, anEndPos - aStartPos + 1);
}

std::wstring Sexy::Trim(const std::wstring& theString)
{
	int aStartPos = 0;
	while ( aStartPos < (int) theString.length() && iswspace(theString[aStartPos]) )
		aStartPos++;

	int anEndPos = theString.length() - 1;
	while ( anEndPos >= 0 && iswspace(theString[anEndPos]) )
		anEndPos--;

	return theString.substr(aStartPos, anEndPos - aStartPos + 1);
}

// [1051] 5AFD80（338 字节）和这个函数逐字节相同；上面宽字符串版的 Trim
// 在原版没有函数体
//0x5AFD80
bool Sexy::StringToInt(const std::string theString, int* theIntVal)
{
	*theIntVal = 0;

	if (theString.length() == 0)
		return false;

	int theRadix = 10;
	bool isNeg = false;

	unsigned i = 0;
	if (theString[i] == '-')
	{
		isNeg = true;
		i++;
	}

	for (; i < theString.length(); i++)
	{
		char aChar = theString[i];
		
		if ((theRadix == 10) && (aChar >= '0') && (aChar <= '9'))
			*theIntVal = (*theIntVal * 10) + (aChar - '0');
		else if ((theRadix == 0x10) && 
			(((aChar >= '0') && (aChar <= '9')) || 
			 ((aChar >= 'A') && (aChar <= 'F')) || 
			 ((aChar >= 'a') && (aChar <= 'f'))))
		{			
			if (aChar <= '9')
				*theIntVal = (*theIntVal * 0x10) + (aChar - '0');
			else if (aChar <= 'F')
				*theIntVal = (*theIntVal * 0x10) + (aChar - 'A') + 0x0A;
			else
				*theIntVal = (*theIntVal * 0x10) + (aChar - 'a') + 0x0A;
		}
		else if (((aChar == 'x') || (aChar == 'X')) && (i == 1) && (*theIntVal == 0))
		{
			theRadix = 0x10;
		}
		else
		{
			*theIntVal = 0;
			return false;
		}
	}

	if (isNeg)
		*theIntVal = -*theIntVal;

	return true;
}

//0x5AFEE0
bool Sexy::StringToInt(const std::wstring theString, int* theIntVal)
{
	*theIntVal = 0;

	if (theString.length() == 0)
		return false;

	int theRadix = 10;
	bool isNeg = false;

	unsigned i = 0;
	if (theString[i] == '-')
	{
		isNeg = true;
		i++;
	}

	for (; i < theString.length(); i++)
	{
		wchar_t aChar = theString[i];
		
		if ((theRadix == 10) && (aChar >= L'0') && (aChar <= L'9'))
			*theIntVal = (*theIntVal * 10) + (aChar - L'0');
		else if ((theRadix == 0x10) && 
			(((aChar >= L'0') && (aChar <= L'9')) || 
			 ((aChar >= L'A') && (aChar <= L'F')) || 
			 ((aChar >= L'a') && (aChar <= L'f'))))
		{			
			if (aChar <= L'9')
				*theIntVal = (*theIntVal * 0x10) + (aChar - L'0');
			else if (aChar <= L'F')
				*theIntVal = (*theIntVal * 0x10) + (aChar - L'A') + 0x0A;
			else
				*theIntVal = (*theIntVal * 0x10) + (aChar - L'a') + 0x0A;
		}
		else if (((aChar == L'x') || (aChar == L'X')) && (i == 1) && (*theIntVal == 0))
		{
			theRadix = 0x10;
		}
		else
		{
			*theIntVal = 0;
			return false;
		}
	}

	if (isNeg)
		*theIntVal = -*theIntVal;

	return true;
}

//0x5B0050
bool Sexy::StringToDouble(const std::string theString, double* theDoubleVal)
{
	*theDoubleVal = 0.0;

	if (theString.length() == 0)
		return false;

	bool isNeg = false;

	unsigned i = 0;
	if (theString[i] == '-')
	{
		isNeg = true;
		i++;
	}

	for (; i < theString.length(); i++)
	{
		char aChar = theString[i];

		if ((aChar >= '0') && (aChar <= '9'))
			*theDoubleVal = (*theDoubleVal * 10) + (aChar - '0');
		else if (aChar == '.')
		{
			i++;
			break;
		}
		else
		{
			*theDoubleVal = 0.0;
			return false;
		}
	}

	double aMult = 0.1;
	for (; i < theString.length(); i++)
	{
		char aChar = theString[i];

		if ((aChar >= '0') && (aChar <= '9'))
		{
			*theDoubleVal += (aChar - '0') * aMult;	
			aMult /= 10.0;
		}
		else
		{
			*theDoubleVal = 0.0;
			return false;
		}
	}

	if (isNeg)
		*theDoubleVal = -*theDoubleVal;

	return true;
}

bool Sexy::StringToDouble(const std::wstring theString, double* theDoubleVal)
{
	*theDoubleVal = 0.0;

	if (theString.length() == 0)
		return false;

	bool isNeg = false;

	unsigned i = 0;
	if (theString[i] == '-')
	{
		isNeg = true;
		i++;
	}

	for (; i < theString.length(); i++)
	{
		wchar_t aChar = theString[i];

		if ((aChar >= L'0') && (aChar <= L'9'))
			*theDoubleVal = (*theDoubleVal * 10) + (aChar - L'0');
		else if (aChar == L'.')
		{
			i++;
			break;
		}
		else
		{
			*theDoubleVal = 0.0;
			return false;
		}
	}

	double aMult = 0.1;
	for (; i < theString.length(); i++)
	{
		wchar_t aChar = theString[i];

		if ((aChar >= L'0') && (aChar <= L'9'))
		{
			*theDoubleVal += (aChar - L'0') * aMult;	
			aMult /= 10.0;
		}
		else
		{
			*theDoubleVal = 0.0;
			return false;
		}
	}

	if (isNeg)
		*theDoubleVal = -*theDoubleVal;

	return true;
}

// [1051] 原版框架在 CommaSeperate（5B0280）前面有三个全局变量与一个设定 locale 的函数（5B01B0），
// 上游的框架（1.3 版）没有；函数名 SetNumberLocale 与 NumberLocale 的三个变量名（gLocaleString、gLocaleObject、gLocaleNumPunct）有测试版的公开符号为证。机器码依据：
//   静态初始化 650560：gLocaleString（6A5358）= "English_United States"（push 15h / push 6712E0h / call 404330）
//   静态初始化 650580：gLocaleObject（75A90C）用 "English_United States" 建构（mov edx,6712E0h / call 5A1410）
//   静态初始化 6505A0：push 75A90Ch / call 5604E0 / mov [75B30Ch],eax——use_facet 取回的 facet 指针；
//     5B0280 用它呼叫 grouping()（5B0307 call 55F420）与虚表 +8 的 do_thousands_sep（5B0338 call eax），
//     所以是 std::numpunct<char>。
//   5B01B0：5B01E8 call 403E20（gLocaleString.assign(theLocaleName, 0, npos)）；try 区块（5B01ED
//     mov [ebp-4],0）里 5B020B call 5A1410 / 5B0212 call 5A15A0 / 5B021A call 5431D0，即
//     gLocaleObject = std::locale(gLocaleString.c_str())；catch 区块 5B024A 改用 "English_United States" 再做一遍、
//     回到 5B0226；最后 5B0226 push 75A90Ch / call 5604E0 / mov [75B30Ch],eax。
// CommaSeperate 照 5B0280 用 gLocaleNumPunct（见该函数前的注释；141 条指令除位址外和原版逐条相同）。
namespace Sexy
{
namespace NumberLocale
{
std::string gLocaleString = "English_United States";
std::locale gLocaleObject("English_United States");
const std::numpunct<char>* gLocaleNumPunct = &std::use_facet<std::numpunct<char> >(gLocaleObject);
}
}

void Sexy::SetNumberLocale(const std::string& theLocaleName)
{
	NumberLocale::gLocaleString = theLocaleName;
	try
	{
		NumberLocale::gLocaleObject = std::locale(NumberLocale::gLocaleString.c_str());
	}
	catch (...)
	{
		NumberLocale::gLocaleObject = std::locale("English_United States");
	}
	NumberLocale::gLocaleNumPunct = &std::use_facet<std::numpunct<char> >(NumberLocale::gLocaleObject);
}

// [1051] 原为公开框架 1.30 的写法（固定每 3 位插一个 ','，负数回传空字串）。原版 5B0280 用 gLocaleNumPunct 分组：
//   5B02B9 cmp ebx,ebp / jne：0 直接回传 "0"（5B02D3 push 66F6ECh / call 404330）；
//   5B02E8 setl al / [esp+17h]：记下正负号，5B02F3 neg ebx；5B0300 lea esi,[esp+80h]：从 64 字节缓冲区的尾端往前写；
//   5B0307 call 55F420：gLocaleNumPunct->grouping()；5B0322～5B032B：第一组是 CHAR_MAX 或 <= 0 时不分组（5B038E 那一支）；
//   5B0338 call [虚表+8]：thousands_sep()；5B036D～5B0389：满一组插分隔符、计数归零，下一组 > 0 才前进；
//   5B03BF：负数补 '-'；5B03CC～5B03E8：用 (指针, 长度) 建构回传的字串。
//   【会改变行为】依 locale 的分组与分隔符；负数会输出 '-' 与数字（上游回传空字串）。
//0x5B0280
SexyString Sexy::CommaSeperate(int theValue)
{
	if (theValue == 0)
		return _S("0");

	bool aNegative = theValue < 0;
	if (aNegative)
		theValue = -theValue;

	char aBuffer[64];
	char* aPtr = aBuffer + sizeof(aBuffer);
	std::string aGrouping = NumberLocale::gLocaleNumPunct->grouping();
	const char* aGroup = aGrouping.c_str();
	if (*aGroup != CHAR_MAX && *aGroup > 0)
	{
		char aSep = NumberLocale::gLocaleNumPunct->thousands_sep();
		int aCount = 0;
		while (theValue != 0)
		{
			*--aPtr = '0' + theValue % 10;
			theValue /= 10;
			if (theValue != 0 && ++aCount == *aGroup)
			{
				*--aPtr = aSep;
				aCount = 0;
				if (aGroup[1] > 0)
					aGroup++;
			}
		}
	}
	else
	{
		while (theValue != 0)
		{
			*--aPtr = '0' + theValue % 10;
			theValue /= 10;
		}
	}

	if (aNegative)
		*--aPtr = '-';
	return SexyString(aPtr, aBuffer + sizeof(aBuffer) - aPtr);
}

//0x5B0430
std::string Sexy::GetCurDir()
{
	char aDir[256];
	return _getcwd(aDir, sizeof(aDir));
}

//0x5B04B0
std::string Sexy::GetFullPath(const std::string& theRelPath)
{
	return GetPathFrom(theRelPath, GetCurDir());
}

// 新增的型别。测试版 0.9.9.1029 的 map 把本体列为 GetPathFrom_<std::string, CharToCharFunc>（5A6140），第二个样板参数是 CharToCharFunc。
//        用法（每个字元常值都经过一个恒等转换）与成员名 Conv 是推测的；这样写，5C3630 在整个建置里与 1051 逐字节相同
struct CharToCharFunc
{
	static char Conv(char theChar) { return theChar; }
	static const char* Conv(const char* theString) { return theString; }	// 新增（推测的），见下面 CharToWCharFunc 的说明
};

// 上游没有这一段（自编内容）。1051 的 MiscBuildBase 样板实体区有 wstring::assign(个数, 字元)（5C4770，152 字节）、_String_iterator<wchar_t>::operator+（5C46A0）与
//        _String_const_iterator<wchar_t>::operator+=（5C4880），排在 string::operator=(字元)（5C4660）之后、_Transform（5C48E0）之前；测试版 map 也有
//        （59ED40、59E530、59CE70，MiscBuild.obj）。由此推测 GetPathFrom_ 还有一个宽字串的实体（没有人调用，映像里没有它的机器码）：不用 /GL 编，有它时
//        这三个函数的前后和测试版 map 相同，没有它时目标档里没有这个 assign。型别名 CharToWCharFunc、两个型别的 Conv(const char*)、宽字串的
//        Sexy::GetPathFrom 多载都是推测的，原版的写法无从得知
struct CharToWCharFunc
{
	static wchar_t Conv(char theChar) { return (wchar_t)theChar; }
	static std::wstring Conv(const char* theString) { return Sexy::StringToWString(theString); }
};

// [1051] 原版的 GetPathFrom（5B0520）只是 23 字节的转发，本体 5C3630（2566 字节）排在样板实体区
// （5C35C0 operator==<wchar_t> 之后、5C4190 operator+<char> 之前）；GetFileName、GetFileDir 也一样。
// 所以本体写成函数样板，名字照测试版 0.9.9.1029 的 map：GetPathFrom_（5A6140）、GetFileName_（5A6BC0）、GetFileDir_（5A6C90；三个都在 MiscBuild.obj，修饰名 ??$GetPathFrom_@V?$basic_string@…@std@@UCharToCharFunc@@@@YA… 等）
//0x5C3630
template <class T, class CharFunc>
static T GetPathFrom_(const T& theRelPath, const T& theDir)  // 加 static：测试版 map 里是 static（0.9.9.1029 的 PlantsVsZombies.map 第 14209～14211 行在 Static symbols 段：这个和 GetFileName_、GetFileDir_ 的 std::string 实体，都来自 sexyappframework:MiscBuild.obj）；1051 看不出差别（本体与位置加不加都相同）。下面宽字符多载用到的实体也跟着是内部链接
{
	T aDriveString;
	T aNewPath = theDir;

	if ((theRelPath.length() >= 2) && (theRelPath[1] == CharFunc::Conv(':')))
		return theRelPath;

	typename T::value_type aSlashChar = CharFunc::Conv('/');	// 原为 char aSlashChar（宽字串的实体要宽字元）

	if ((theRelPath.find(CharFunc::Conv('\\')) != -1) || (theDir.find(CharFunc::Conv('\\')) != -1))
		aSlashChar = CharFunc::Conv('\\');	

	if ((aNewPath.length() >= 2) && (aNewPath[1] == CharFunc::Conv(':')))
	{
		aDriveString = aNewPath.substr(0, 2);
		aNewPath.erase(aNewPath.begin(), aNewPath.begin()+2);
	}

	// Append a trailing slash if necessary
	if ((aNewPath.length() > 0) && (aNewPath[aNewPath.length()-1] != CharFunc::Conv('\\')) && (aNewPath[aNewPath.length()-1] != CharFunc::Conv('/')))
		aNewPath += aSlashChar;

	T aTempRelPath = theRelPath;

	for (;;)
	{
		if (aNewPath.length() == 0)
			break;

		int aFirstSlash = aTempRelPath.find(CharFunc::Conv('\\'));
		int aFirstForwardSlash = aTempRelPath.find(CharFunc::Conv('/'));

		if ((aFirstSlash == -1) || ((aFirstForwardSlash != -1) && (aFirstForwardSlash < aFirstSlash)))
			aFirstSlash = aFirstForwardSlash;

		if (aFirstSlash == -1)
			break;

		T aChDir = aTempRelPath.substr(0, aFirstSlash);

		aTempRelPath.erase(aTempRelPath.begin(), aTempRelPath.begin() + aFirstSlash + 1);						

		if (aChDir.compare(CharFunc::Conv("..")) == 0)	// 原为 compare("..")：字串常值也经过 CharFunc，以下四处相同
		{			
			int aLastDirStart = aNewPath.length() - 1;
			while ((aLastDirStart > 0) && (aNewPath[aLastDirStart-1] != CharFunc::Conv('\\')) && (aNewPath[aLastDirStart-1] != CharFunc::Conv('/')))
				aLastDirStart--;

			T aLastDir = aNewPath.substr(aLastDirStart, aNewPath.length() - aLastDirStart - 1);
			if (aLastDir.compare(CharFunc::Conv("..")) == 0)	//
			{
				aNewPath += CharFunc::Conv("..");	//
				aNewPath += aSlashChar;
			}
			else
			{
				aNewPath.erase(aNewPath.begin() + aLastDirStart, aNewPath.end());
			}
		}		
		else if (aChDir.compare(CharFunc::Conv("")) == 0)	//
		{
			aNewPath = aSlashChar;
			break;
		}
		else if (aChDir.compare(CharFunc::Conv(".")) != 0)	//
		{
			aNewPath += aChDir + aSlashChar;
			break;
		}
	}

	aNewPath = aDriveString + aNewPath + aTempRelPath;

	if (aSlashChar == CharFunc::Conv('/'))
	{
		for (;;)
		{
			int aSlashPos = aNewPath.find(CharFunc::Conv('\\'));
			if (aSlashPos == -1)
				break;
			aNewPath[aSlashPos] = CharFunc::Conv('/');
		}
	}
	else
	{
		for (;;)
		{
			int aSlashPos = aNewPath.find(CharFunc::Conv('/'));
			if (aSlashPos == -1)
				break;
			aNewPath[aSlashPos] = CharFunc::Conv('\\');
		}
	}

	return aNewPath;
}

//0x5B0520
std::string Sexy::GetPathFrom(const std::string& theRelPath, const std::string& theDir)
{
	return GetPathFrom_<std::string, CharToCharFunc>(theRelPath, theDir);
}

// 宽字串的多载（推测的，见上面 CharToWCharFunc 的说明）：没有人调用，只让 GetPathFrom_ 多一个宽字串的实体。声明放在这里，不动 Common.h
namespace Sexy { std::wstring GetPathFrom(const std::wstring& theRelPath, const std::wstring& theDir); }
std::wstring Sexy::GetPathFrom(const std::wstring& theRelPath, const std::wstring& theDir)
{
	return GetPathFrom_<std::wstring, CharToWCharFunc>(theRelPath, theDir);
}

bool Sexy::AllowAllAccess(const std::string& theFileName)
{
	HMODULE aLib = LoadLibraryA("advapi32.dll");
	if (aLib == NULL)
		return false;

	BOOL (WINAPI *fnSetFileSecurity)(LPCTSTR lpFileName, SECURITY_INFORMATION SecurityInformation, PSECURITY_DESCRIPTOR pSecurityDescriptor);
	BOOL (WINAPI *fnSetSecurityDescriptorDacl)(PSECURITY_DESCRIPTOR pSecurityDescriptor, BOOL bDaclPresent, PACL pDacl, BOOL bDaclDefaulted);
	BOOL (WINAPI *fnInitializeSecurityDescriptor)(PSECURITY_DESCRIPTOR pSecurityDescriptor, DWORD dwRevision);
	BOOL (WINAPI *fnAllocateAndInitializeSid)(
	  PSID_IDENTIFIER_AUTHORITY pIdentifierAuthority,
	  BYTE nSubAuthorityCount,
	  DWORD dwSubAuthority0,
	  DWORD dwSubAuthority1,
	  DWORD dwSubAuthority2,
	  DWORD dwSubAuthority3,
	  DWORD dwSubAuthority4,
	  DWORD dwSubAuthority5,
	  DWORD dwSubAuthority6,
	  DWORD dwSubAuthority7,
	  PSID* pSid
	);
	DWORD (WINAPI *fnSetEntriesInAcl)(ULONG cCountOfExplicitEntries, PEXPLICIT_ACCESS pListOfExplicitEntries, PACL OldAcl, PACL* NewAcl);
	PVOID (WINAPI *fnFreeSid)(PSID pSid);

	*(void**)&fnSetFileSecurity = (void*)GetProcAddress(aLib, "SetFileSecurityA");
	*(void**)&fnSetSecurityDescriptorDacl = (void*)GetProcAddress(aLib, "SetSecurityDescriptorDacl");
	*(void**)&fnInitializeSecurityDescriptor = (void*)GetProcAddress(aLib, "InitializeSecurityDescriptor");
	*(void**)&fnAllocateAndInitializeSid = (void*)GetProcAddress(aLib, "AllocateAndInitializeSid");
	*(void**)&fnSetEntriesInAcl = (void*)GetProcAddress(aLib, "SetEntriesInAclA");
	*(void**)&fnFreeSid = (void*) GetProcAddress(aLib, "FreeSid");

	if (!(fnSetFileSecurity && fnSetSecurityDescriptorDacl && fnInitializeSecurityDescriptor && fnAllocateAndInitializeSid && fnSetEntriesInAcl && fnFreeSid))
	{
		FreeLibrary(aLib);
		return false;
	}


	PSID pEveryoneSID = NULL;
	SID_IDENTIFIER_AUTHORITY SIDAuthWorld = SECURITY_WORLD_SID_AUTHORITY;
	bool result = false;

    // Create a well-known SID for the Everyone group.
    if (fnAllocateAndInitializeSid(&SIDAuthWorld, 1,
                     SECURITY_WORLD_RID,
                     0, 0, 0, 0, 0, 0, 0,
                     &pEveryoneSID))
    {
		EXPLICIT_ACCESS ea;

		// Initialize an EXPLICIT_ACCESS structure for an ACE.
		// The ACE will allow Everyone read access to the key.
		ZeroMemory(&ea, sizeof(EXPLICIT_ACCESS));
		ea.grfAccessPermissions = STANDARD_RIGHTS_ALL | SPECIFIC_RIGHTS_ALL;
		ea.grfAccessMode = SET_ACCESS;
		ea.grfInheritance = SUB_CONTAINERS_AND_OBJECTS_INHERIT;
		ea.Trustee.TrusteeForm = TRUSTEE_IS_SID;
		ea.Trustee.TrusteeType = TRUSTEE_IS_WELL_KNOWN_GROUP;
		ea.Trustee.ptstrName = (LPTSTR) pEveryoneSID;

		// Create a new ACL that contains the new ACEs.
		PACL pACL = NULL; 
		if (fnSetEntriesInAcl(1, &ea, NULL, &pACL) == ERROR_SUCCESS)
		{		
			// Initialize a security descriptor.  
			PSECURITY_DESCRIPTOR pSD = (PSECURITY_DESCRIPTOR) new char[SECURITY_DESCRIPTOR_MIN_LENGTH]; 
						 
			if (fnInitializeSecurityDescriptor(pSD, SECURITY_DESCRIPTOR_REVISION)) 
			{  							 
				// Add the ACL to the security descriptor. 
				if (fnSetSecurityDescriptorDacl(pSD, 
						TRUE,     // bDaclPresent flag   
						pACL, 
						FALSE))   // not a default DACL 
				{
					if (fnSetFileSecurity(theFileName.c_str(), DACL_SECURITY_INFORMATION, pSD))
						result = true;
				}
			}
		}
	}

	FreeLibrary(aLib);
	return result;
}

//0x5B0540
bool Sexy::Deltree(const std::string& thePath)
{
	bool success = true;

	std::string aSourceDir = thePath;
	
	if (aSourceDir.length() < 2)
		return false;

	if ((aSourceDir[aSourceDir.length() - 1] != '\\') ||
		(aSourceDir[aSourceDir.length() - 1] != '/'))
		aSourceDir += "\\";		
	
	WIN32_FIND_DATAA aFindData;

	HANDLE aFindHandle = FindFirstFileA((aSourceDir + "*.*").c_str(), &aFindData); 
	if (aFindHandle == INVALID_HANDLE_VALUE)
		return false;
	
	do
	{		
		if ((aFindData.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) != 0)
		{
			if ((strcmp(aFindData.cFileName, ".") != 0) &&
				(strcmp(aFindData.cFileName, "..") != 0))
			{
				// Follow the directory
				if (!Deltree(aSourceDir + aFindData.cFileName))
					success = false;
			}
		}
		else
		{	
			std::string aFullName = aSourceDir + aFindData.cFileName;
			if (!DeleteFileA(aFullName.c_str()))
				success = false;
		}
	}
	while (FindNextFileA(aFindHandle, &aFindData));
	FindClose(aFindHandle);

	if (rmdir(thePath.c_str()) == 0)
		success = false;

	return success;
}

//0x5B0820
// 第二个参数依 0.9.9.1029 的修饰名（名字是推测）。测试版的函数体用它回报是不是资料夹；1051 的函数体看不到这一段，这里没有用到它
bool Sexy::FileExists(const std::string& theFileName, bool* isFolder)
{
	WIN32_FIND_DATAA aFindData;

	HANDLE aFindHandle = FindFirstFileA(theFileName.c_str(), &aFindData);
	if (aFindHandle == INVALID_HANDLE_VALUE)
		return false;

	FindClose(aFindHandle);
	return true;
}

//0x5B0890
void Sexy::MkDir(const std::string& theDir)
{
	std::string aPath = theDir;

	int aCurPos = 0;
	for (;;)
	{
		int aSlashPos = aPath.find_first_of("\\/", aCurPos);
		if (aSlashPos == -1)
		{
			_mkdir(aPath.c_str());
			break;
		}

		aCurPos = aSlashPos+1;

		std::string aCurPath = aPath.substr(0, aSlashPos);
		_mkdir(aCurPath.c_str());
	}
}

// [1051] 本体 5C4040 在样板实体区，原版这个位置只有 19 字节的转发（5B09B0），见 GetPathFrom_ 前的注释
//0x5C4040
template <class T, class CharFunc>
static T GetFileName_(const T& thePath, bool noExtension)  // 加 static，同上（见 GetPathFrom_ 那一行）
{
	int aLastSlash = max((int) thePath.rfind(CharFunc::Conv('\\')), (int) thePath.rfind(CharFunc::Conv('/')));

	if (noExtension)
	{
		int aLastDot = (int)thePath.rfind(CharFunc::Conv('.'));
		if (aLastDot > aLastSlash)
			return thePath.substr(aLastSlash + 1, aLastDot - aLastSlash - 1);
	}

	if (aLastSlash == -1)
		return thePath;
	else
		return thePath.substr(aLastSlash + 1);
}

//0x5B09B0
std::string Sexy::GetFileName(const std::string& thePath, bool noExtension)
{
	return GetFileName_<std::string, CharToCharFunc>(thePath, noExtension);
}

// [1051] 本体 5C40F0 在样板实体区，原版这个位置只有 19 字节的转发（5B09D0）
//0x5C40F0
template <class T, class CharFunc>
static T GetFileDir_(const T& thePath, bool withSlash)  // 加 static，同上（见 GetPathFrom_ 那一行）
{
	int aLastSlash = max((int) thePath.rfind(CharFunc::Conv('\\')), (int) thePath.rfind(CharFunc::Conv('/')));

	if (aLastSlash == -1)
		return "";
	else
	{
		if (withSlash)
			return thePath.substr(0, aLastSlash+1);
		else
			return thePath.substr(0, aLastSlash);
	}
}

//0x5B09D0
std::string Sexy::GetFileDir(const std::string& thePath, bool withSlash)
{
	return GetFileDir_<std::string, CharToCharFunc>(thePath, withSlash);
}

//0x5B09F0
std::string Sexy::RemoveTrailingSlash(const std::string& theDirectory)
{
	int aLen = theDirectory.length();
	
	if ((aLen > 0) && ((theDirectory[aLen-1] == '\\') || (theDirectory[aLen-1] == '/')))
		return theDirectory.substr(0, aLen - 1);
	else
		return theDirectory;
}

//0x5B0A80
std::string	Sexy::AddTrailingSlash(const std::string& theDirectory, bool backSlash)
{
	if (!theDirectory.empty())
	{
		char aChar = theDirectory[theDirectory.length()-1];
		if (aChar!='\\' && aChar!='/')
			return theDirectory + (backSlash?'\\':'/');
		else
			return theDirectory;
	}
	else
		return "";
}


time_t Sexy::GetFileDate(const std::string& theFileName)
{
	time_t aFileDate = 0;

	WIN32_FIND_DATAA aFindData;
	HANDLE aFindHandle = ::FindFirstFileA(theFileName.c_str(), &aFindData);

	if (aFindHandle != INVALID_HANDLE_VALUE)
	{		
		FILETIME aFileTime = aFindData.ftLastWriteTime;
						
		//FileTimeToUnixTime(&aFileTime, &aFileDate, FALSE);

		LONGLONG ll = (__int64) aFileTime.dwHighDateTime << 32;
		ll = ll + aFileTime.dwLowDateTime - 116444736000000000;
		aFileDate = (time_t) (ll/10000000);

		FindClose(aFindHandle);
	}

	return aFileDate;
}

//0x5B0B10
std::string Sexy::vformat(const char* fmt, va_list argPtr) 
{
    // We draw the line at a 1MB string.
    const int maxSize = 1000000;

    // If the string is less than 161 characters,
    // allocate it on the stack because this saves
    // the malloc/free time.
    const int bufSize = 161;
	char stackBuffer[bufSize];

    int attemptedSize = bufSize - 1;

	int numChars = 0;
#ifdef _WIN32
	numChars = _vsnprintf(stackBuffer, attemptedSize, fmt, argPtr);
#else
	numChars = vsnprintf(stackBuffer, attemptedSize, fmt, argPtr);
#endif

	//cout << "NumChars: " << numChars << endl;

    if ((numChars >= 0) && (numChars <= attemptedSize)) 
	{
		// Needed for case of 160-character printf thing
		stackBuffer[numChars] = '\0';

        // Got it on the first try.
		return std::string(stackBuffer);
    }

    // Now use the heap.
    char* heapBuffer = NULL;

    while (((numChars == -1) || (numChars > attemptedSize)) && 
		(attemptedSize < maxSize)) 
	{
        // Try a bigger size
        attemptedSize *= 2;
		heapBuffer = (char*)realloc(heapBuffer, (attemptedSize + 1));
#ifdef _WIN32
		numChars = _vsnprintf(heapBuffer, attemptedSize, fmt, argPtr);
#else
		numChars = vsnprintf(heapBuffer, attemptedSize, fmt, argPtr);
#endif
	}

	// [1051] 1.30 没有这一段。原版 5B0BC9 cmp eax,-1 / jne 5B0BF9：仍是 -1（缓冲区放大到上限也没放下）时
	// 5B0BCF call free 释放缓冲区，5B0BD7～5B0BF2 把回传的字串建成 ""（push 0 / push 65540Ch / call 404330）
	if (numChars == -1)
	{
		free(heapBuffer);
		return "";
	}

	heapBuffer[numChars] = 0;

	std::string result = std::string(heapBuffer);

    free(heapBuffer);
    return result;
}

//overloaded StrFormat: should only be used by the xml strings
//0x5B0CA0
std::string Sexy::StrFormat(const char* fmt ...)
{
    va_list argList;
    va_start(argList, fmt);
	std::string result = vformat(fmt, argList);
    va_end(argList);

    return result;
}

std::wstring Sexy::vformat(const wchar_t* fmt, va_list argPtr) 
{
    // We draw the line at a 1MB string.
    const int maxSize = 1000000;

    // If the string is less than 161 characters,
    // allocate it on the stack because this saves
    // the malloc/free time.
    const int bufSize = 161;
	wchar_t stackBuffer[bufSize];

    int attemptedSize = bufSize - 1;

	int numChars = 0;
#ifdef _WIN32
	numChars = _vsnwprintf(stackBuffer, attemptedSize, fmt, argPtr);
#else
	numChars = vsnwprintf(stackBuffer, attemptedSize, fmt, argPtr);
#endif

	//cout << "NumChars: " << numChars << endl;

    if ((numChars >= 0) && (numChars <= attemptedSize)) 
	{
		// Needed for case of 160-character printf thing
		stackBuffer[numChars] = '\0';

        // Got it on the first try.
		return std::wstring(stackBuffer);
    }

    // Now use the heap.
	wchar_t* heapBuffer = NULL;

    while (((numChars == -1) || (numChars > attemptedSize)) && 
		(attemptedSize < maxSize)) 
	{
        // Try a bigger size
        attemptedSize *= 2;
		heapBuffer = (wchar_t*)realloc(heapBuffer, (attemptedSize + 1));
#ifdef _WIN32
		numChars = _vsnwprintf(heapBuffer, attemptedSize, fmt, argPtr);
#else
		numChars = vsnwprintf(heapBuffer, attemptedSize, fmt, argPtr);
#endif
    }

	heapBuffer[numChars] = 0;

	std::wstring result = std::wstring(heapBuffer);

    free(heapBuffer);

    return result;
}

//overloaded StrFormat: should only be used by the xml strings
std::wstring Sexy::StrFormat(const wchar_t* fmt ...)
{
    va_list argList;
    va_start(argList, fmt);
	std::wstring result = vformat(fmt, argList);
    va_end(argList);

    return result;
}

//0x5B0CC0
std::string Sexy::Evaluate(const std::string& theString, const DefinesMap& theDefinesMap)
{
	std::string anEvaluatedString = theString;

	for (;;)
	{
		int aPercentPos = anEvaluatedString.find('%');

		if (aPercentPos == std::string::npos)
			break;
		
		int aSecondPercentPos = anEvaluatedString.find('%', aPercentPos + 1);
		if (aSecondPercentPos == std::string::npos)
			break;

		std::string aName = anEvaluatedString.substr(aPercentPos + 1, aSecondPercentPos - aPercentPos - 1);

		std::string aValue;
		DefinesMap::const_iterator anItr = theDefinesMap.find(aName);		
		if (anItr != theDefinesMap.end())
			aValue = anItr->second;
		else
			aValue = "";		

		anEvaluatedString.erase(anEvaluatedString.begin() + aPercentPos, anEvaluatedString.begin() + aSecondPercentPos + 1);
		anEvaluatedString.insert(anEvaluatedString.begin() + aPercentPos, aValue.begin(), aValue.begin() + aValue.length());
	}

	return anEvaluatedString;
}

// [1051] 1.30 只认七个具名实体。原版 5B11A0 在 "cr" 之后多一支数字实体（&#65; 与 &#x41;）：
//   5B1358 call 45DB30 / 5B135D cmp byte ptr [eax],23h 与 5B1366 cmp [esp+60h],1 / jbe：anEntName[0] == '#' 而且长度 > 1；
//   5B1377 mov [esp+20h],26h：int 变量先设成 '&'；5B1384 cmp byte ptr [eax],78h：anEntName[1] == 'x' 时
//   5B139C substr(2)、5B13B8 call 445160（"0x" + …）、5B13C2 call 5AFD80（StringToInt），否则 5B13ED substr(1)、5B13F4 call 5AFD80；
//   5B13FC mov al,[esp+1Ch] / mov [esp+14h],al：c 取那个 int 的低字节
//0x5B11A0
std::string Sexy::XMLDecodeString(const std::string& theString)
{
	std::string aNewString;

	int aUTF8Len = 0;
	int aUTF8CurVal = 0;

	for (ulong i = 0; i < theString.length(); i++)
	{
		char c = theString[i];

		if (c == '&')
		{
			int aSemiPos = theString.find(';', i);

			if (aSemiPos != -1)
			{
				std::string anEntName = theString.substr(i+1, aSemiPos-i-1);
				i = aSemiPos;

				if (anEntName == "lt")
					c = '<';
				else if (anEntName == "amp")
					c = '&';
				else if (anEntName == "gt")
					c = '>';
				else if (anEntName == "quot")
					c = '"';
				else if (anEntName == "apos")
					c = '\'';
				else if (anEntName == "nbsp")
					c = ' ';
				else if (anEntName == "cr")
					c = '\n';
				else if ((anEntName[0] == '#') && (anEntName.length() > 1))
				{
					int aCharCode = '&';
					if (anEntName[1] == 'x')
						StringToInt("0x" + anEntName.substr(2), &aCharCode);
					else
						StringToInt(anEntName.substr(1), &aCharCode);
					c = (char)aCharCode;
				}
			}
		}				
		
		aNewString += c;
	}

	return aNewString;
}

// [1051] 同上。原版 5B1460：5B1613 call 5BBCE0 / 5B1618 cmp word ptr [eax],23h、5B1633 mov [esp+18h],26h、
//   5B1640 cmp word ptr [eax],78h；5B1670 call 5C4230（L"0x" + …）、5B167A 与 5B16A4 call 5AFEE0（StringToInt 宽字符串版）；
//   5B16AC movsx dx,byte ptr [esp+14h] / movzx ebp,dx：先截成 char 再带号扩展成 wchar_t
//0x5B1460
std::wstring Sexy::XMLDecodeString(const std::wstring& theString)
{
	std::wstring aNewString;

	int aUTF8Len = 0;
	int aUTF8CurVal = 0;

	for (ulong i = 0; i < theString.length(); i++)
	{
		wchar_t c = theString[i];

		if (c == L'&')
		{
			int aSemiPos = theString.find(L';', i);

			if (aSemiPos != -1)
			{
				std::wstring anEntName = theString.substr(i+1, aSemiPos-i-1);
				i = aSemiPos;

				if (anEntName == L"lt")
					c = L'<';
				else if (anEntName == L"amp")
					c = L'&';
				else if (anEntName == L"gt")
					c = L'>';
				else if (anEntName == L"quot")
					c = L'"';
				else if (anEntName == L"apos")
					c = L'\'';
				else if (anEntName == L"nbsp")
					c = L' ';
				else if (anEntName == L"cr")
					c = L'\n';
				else if ((anEntName[0] == L'#') && (anEntName.length() > 1))
				{
					int aCharCode = L'&';
					if (anEntName[1] == L'x')
						StringToInt(L"0x" + anEntName.substr(2), &aCharCode);
					else
						StringToInt(anEntName.substr(1), &aCharCode);
					c = (char)aCharCode;
				}
			}
		}				
		
		aNewString += c;
	}

	return aNewString;
}


std::string Sexy::XMLEncodeString(const std::string& theString)
{
	std::string aNewString;

	bool hasSpace = false;

	for (ulong i = 0; i < theString.length(); i++)
	{
		char c = theString[i];

		if (c == ' ')
		{
			if (hasSpace)
			{
				aNewString += "&nbsp;";
				continue;
			}
			
			hasSpace = true;
		}
		else
			hasSpace = false;

		/*if ((uchar) c >= 0x80)
		{
			// Convert to UTF
			aNewString += (char) (0xC0 | ((c >> 6) & 0xFF));
			aNewString += (char) (0x80 | (c & 0x3F));
		}
		else*/
		{		
			switch (c)
			{
			case '<':
				aNewString += "&lt;";
				break;
			case '&':		
				aNewString += "&amp;";
				break;
			case '>':
				aNewString += "&gt;";
				break;
			case '"':
				aNewString += "&quot;";
				break;
			case '\'':
				aNewString += "&apos;";
				break;
			case '\n':
				aNewString += "&cr;";
				break;
			default:
				aNewString += c;
				break;
			}
		}
	}

	return aNewString;
}

std::wstring Sexy::XMLEncodeString(const std::wstring& theString)
{
	std::wstring aNewString;

	bool hasSpace = false;

	for (ulong i = 0; i < theString.length(); i++)
	{
		wchar_t c = theString[i];

		if (c == ' ')
		{
			if (hasSpace)
			{
				aNewString += L"&nbsp;";
				continue;
			}
			
			hasSpace = true;
		}
		else
			hasSpace = false;

		/*if ((uchar) c >= 0x80)
		{
			// Convert to UTF
			aNewString += (char) (0xC0 | ((c >> 6) & 0xFF));
			aNewString += (char) (0x80 | (c & 0x3F));
		}
		else*/
		{		
			switch (c)
			{
			case L'<':
				aNewString += L"&lt;";
				break;
			case L'&':		
				aNewString += L"&amp;";
				break;
			case L'>':
				aNewString += L"&gt;";
				break;
			case L'"':
				aNewString += L"&quot;";
				break;
			case L'\'':
				aNewString += L"&apos;";
				break;
			case L'\n':
				aNewString += L"&cr;";
				break;
			default:
				aNewString += c;
				break;
			}
		}
	}

	return aNewString;
}

//0x5B1710
std::string Sexy::Upper(const std::string& _data)
{
	std::string s = _data;
	std::transform(s.begin(), s.end(), s.begin(), toupper);
	return s;
}

std::wstring Sexy::Upper(const std::wstring& _data)
{
	std::wstring s = _data;
	std::transform(s.begin(), s.end(), s.begin(), towupper);
	return s;
}

std::string Sexy::Lower(const std::string& _data)
{
	std::string s = _data;
	std::transform(s.begin(), s.end(), s.begin(), tolower);
	return s;
}

std::wstring Sexy::Lower(const std::wstring& _data)
{
	std::wstring s = _data;
	std::transform(s.begin(), s.end(), s.begin(), towlower);
	return s;
}

///////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////
//0x5B1800
int Sexy::StrFindNoCase(const char *theStr, const char *theFind)
{
	int p1,p2;
	int cp = 0;
	const int len1 = (int)strlen(theStr);
	const int len2 = (int)strlen(theFind);
	while(cp < len1)
	{
		p1 = cp;
		p2 = 0;
		while(p1<len1 && p2<len2)
		{
			if(tolower(theStr[p1])!=tolower(theFind[p2]))
				break;

			p1++; p2++;
		}
		if(p2==len2)
			return p1-len2;

		cp++;
	}

	return -1;
}

///////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////
bool Sexy::StrPrefixNoCase(const char *theStr, const char *thePrefix, int maxLength)
{
	int i;
	char c1 = 0, c2 = 0;
	for (i=0; i<maxLength; i++)
	{
		c1 = tolower(*theStr++);
		c2 = tolower(*thePrefix++);

		if (c1==0 || c2==0)
			break;

		if (c1!=c2)
			return false;
	}

	return c2==0 || i==maxLength;
}

std::wstring Sexy::UTF8StringToWString(const std::string theString)
{
	int size = MultiByteToWideChar(CP_UTF8, 0, theString.c_str(), theString.length() + 1, NULL, 0);
	wchar_t* buffer = new wchar_t[size];
	MultiByteToWideChar(CP_UTF8, 0, theString.c_str(), theString.length() + 1, buffer, size);
	std::wstring result = buffer;
	delete[] buffer;
	return result;
}

// [1051] 上游把 SMemR／SMemRStr／SMemW／SMemWStr 写在这里；这份源码写在 SexyCache.cpp 的最后（原版 5BAF90～5BB045 排在缓存模块之后、EncodingParser 之前）
