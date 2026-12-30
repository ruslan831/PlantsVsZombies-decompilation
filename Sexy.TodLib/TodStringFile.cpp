#include "Precompile.h"  //  空行、行尾与档尾的说明照测试版 0.9.9.1029 的行号表排（没有对上的：gTodDefaultStringFormats、TodStringListExists、TodStringListReadValue、两个 TodWriteString…、TodDrawStringWrappedHelper）。增删行数不影响 1051。
#include "TodCommon.h"
#include "TodStringFile.h"
#include "../PakLib/PakInterface.h"
#include "../SexyAppFramework/Font.h"
#include "../SexyAppFramework/SexyAppBase.h"  // 上游经由 TodCommon.h → ResourceManager.h 引入（测试版 TodStringFile.obj 列出 sexyappbase.h）；位置是推测的

// 上游在这里定义 int gLawnStringFormatCount = 12;，这份源码写在 LawnApp.cpp、是 const int（见那里 gLawnStringFormats 之后的说明）
// [1051] 默认的格式表：原版 6A5190 起的两项，由另一个静态初始化函数 650200 初始化（第一项的名字指针在档案里就有值，650200 不写它，
//        所以它是另一个数组的开头；上游把它们写成 gLawnStringFormats 的第 13、14 项）。名字照测试版 PDB 的记录（S_LDATA32 gTodDefaultStringFormats）。
static TodStringListFormat gTodDefaultStringFormats[2] = {    //[0x6A5190]  测试版 PDB：6AA160，const TodStringListFormat[2]，S_LDATA32（const 本身就是内部连结；这里没写 const，所以用 static）  // gTodStringFormats（69DA34）的初始值是 6A5190、gTodStringFormatCount（69DE4C）的初始值是 2，上游两个都没有初始值
	{ "NORMAL",           NULL,    Color(40,   50,     90),                0,      0U },
	{ "KEYWORD",          NULL,    Color(143,  67,     27),                0,      0U }
};
const TodStringListFormat* gTodStringFormats = gTodDefaultStringFormats;    //[0x69DA34]  原为 TodStringListFormat*。测试版的公开符号是 ?gTodStringFormats@@3PBVTodStringListFormat@@B（指向 const）；
int gTodStringFormatCount = LENGTH(gTodDefaultStringFormats);         //[0x69DE4C]  上游定义在 gTodStringFormats 之前；次序的证据见档尾（gTodStringFormats 一段）

bool TodStringListReadName(const char*& thePtr, std::string& theName)  //0x518E40
{
	const char* aNameStart = strchr(thePtr, '[');

	if (aNameStart == NULL)  // 如果文本中不存在“[”
	{
		if (strspn(thePtr, " \n\r\t") != strlen(thePtr))  // 如果文本不全是空白字符
		{
			TodTrace("Failed to find string name");
			return false;
		}


		theName = "";
		return true;
	}
	else {
		const char* aName = aNameStart + 1;  // [1051] 原为 strchr(aNameStart + 1, ']') 与 aCount = aNameEnd - aNameStart - 1。原版 518ED5 lea esi,[eax+1] 之后只用 esi （518EE8 sub eax,esi / mov ebx,eax，没有 sub 1；518E6C 第一次 strchr 之后不保存 aNameStart）：先取名称的起点
		const char* aNameEnd = strchr(aName, ']');

		if (aNameEnd == NULL)  // 如果“[”后不存在“]”
		{
			TodTrace("Failed to find ']'");
			return false;
		}

		int aCount = aNameEnd - aName;
		// [1051] 原为 theName = Trim(string(aNameStart + 1, aCount))。原版 518EEE mov ecx,edi / call 404330 直接对 theName assign，
		theName.assign(aName, aCount);  // 518EF9 call 5AFCE0（Trim）之后 518F0D call 403E20 再 assign 回 theName（同 TodStringListReadValue）
		theName = Sexy::Trim(theName);  // 取得中括号之间的部分并去除字符串前后的空白字符

		if (theName.size() == 0)
		{
			TodTrace("Name too short");  // 字串照测试版 514C70（原为 "Name Too Short"）；【会改变行为，只限 _DEBUG／BETA_BUILD】
			return false;
		}

		thePtr += aCount + 2;  // 移动读取指针至“]”后
		return true;
	}
}
void TodStringRemoveReturnChars(std::string& theString)  //0x518F60
{
	for (int i = 0; i < (int)theString.size(); )  // [1051] 原版是有号比较（jl）
	{
		if (theString[i] == '\r')
			theString.replace(i, 1, "");  // [1051] 原为 replace(i, 1, "", 0)。原版 518F8C push 0：特化的 replace（51A200）在 51A20B 仍从堆叠取长度，即三个参数的重载
		else
			i++;
	}
}
bool TodStringListReadValue(const char*& thePtr, std::string& theValue)  //0x518FB0
{
	const char* aValueEnd = strchr(thePtr, '[');
	// [1051] 原为 aValueEnd ? 相减 : strlen、theValue = Trim(string(thePtr, aLen))。原版 518FE4 jne 518FFD（相减的一支在后、strlen 落下来）；
	// 519003 mov ecx,edi / call 404330 直接对 theValue assign，51900E call 5AFCE0（Trim）之后 519022 call 403E20 再 assign 回 theValue
	int aLen = aValueEnd == NULL ? strlen(thePtr) : aValueEnd - thePtr;
	theValue.assign(thePtr, aLen);
	theValue = Sexy::Trim(theValue);  // 如果存在下一个“[”，则取到“[”前为止；否则，取剩下的全部
	TodStringRemoveReturnChars(theValue);  // 移除所有的换行符
	thePtr += aLen;  // 移动读取指针至“[”处（或结尾处）
	return true;
}

//0x519080
bool TodStringListReadItems(const char* theFileText)
{
	const char* aPtr = theFileText;

	for (;;)  // [1051] 原为 aName、aValue 宣告在回圈之前。原版 5190B0（回圈开头）每圈重新建构 aName（[esp+34h]）， 5190E8 名字不是空的之后才建构 aValue（[esp+18h]）——两个都宣告在回圈里
	{
		std::string aName;

		if (!TodStringListReadName(aPtr, aName))  // 读取一个标签
			return false;



		if (aName.size() == 0)  // 读取成功但没有读取到标签，表明读取完成
		{
			return true;
		}

		std::string aValue;

		if (!TodStringListReadValue(aPtr, aValue))  // 读取对应的内容
		{
			return false;
		}

		std::string aNameUpper = Sexy::StringToUpper(aName);

		gSexyAppBase->SetString(aNameUpper, Sexy::StringToWString(aValue));
	}
}

bool TodStringListReadFile(const char* theFileName)  //0x519240
{
	PFILE* pFile = p_fopen(theFileName, "r");  // 【会改变行为】原为 "rb"。原版 519245 调用的是 p_fopen 给这一处的常数版本 518DD0（档名 Properties\LawnStrings.txt 与模式都已代入）：518DE5、518DF3 两处 push 0x66E3A8，那里的字串是 "r"（文字模式）。只影响不在 pak 里的散档（文字模式把 CR LF 读成 LF）；下面“结尾的 0 放在实际读到的长度”正是配合文字模式的写法。

	if (pFile == NULL)
	{
		TodTrace("Failed to open '%s'", theFileName);
		return false;
	}

	p_fseek(pFile, 0, SEEK_END);  // 指针调整至文件末尾
	int aSize = p_ftell(pFile);  // 当前位置即为文件长度
	p_fseek(pFile, 0, SEEK_SET);  // 指针调回文件开头


	char* aFileText = new char[aSize + 1];
	bool aSuccess = true;
	// [1051] 原为不论大小都读、结尾的 0 放在 aFileText[aSize]、读到 <= 0 就算失败；
	// 原版（0x519240）是 aSize > 0 才读，结尾的 0 放在实际读到的长度，空档案回传 true
	if (aSize > 0)
	{
		int aReadSize = p_fread(aFileText, sizeof(char), aSize, pFile);  // 按字节读取数据
		// [1051] 读不到时先清掉 aSuccess，再照 aSuccess 决定要不要解析（和上游相同）；写成 if (aReadSize > 0) aSuccess = …; else { …; aSuccess = false; } 时机器码不同。
		//        原版 519318 test eax,eax / jg 51931E / xor bl,bl / 51931E test bl,bl /
		if (aReadSize <= 0)  //        mov byte ptr [eax+ebp],0 / je 519331 / push ebp / call 519080 / mov bl,al
		{
			TodTrace("Failed to read '%s'", theFileName);
			aSuccess = false;
		}
		aFileText[aReadSize] = '\0';



		if (aSuccess)
		{
			aSuccess = TodStringListReadItems(aFileText);
		}
	}

	p_fclose(pFile);  // 关闭文件流
	delete[] aFileText;

	return aSuccess;
}

void TodStringListLoad(const char* theFileName)  //0x519390  // 名字照测试版 PDB：aBuf
{
	if (!TodStringListReadFile(theFileName))  // [1051] 原为暂时物件 TodErrorMessageBox(Sexy::StrFormat(…).c_str(), "Error");（经由回传的 eax 读：cmp [eax+18h],10h）。 原版 5193B0 mov esi,[esp+14h] / 5193B7 cmp [esp+20h],10h（由字串所在的堆疊位置直接读），是具名的区域变数。结果相同
	{
		std::string aBuf = Sexy::StrFormat("Failed to load string list file '%s'", theFileName);
		TodErrorMessageBox(aBuf.c_str(), "Error");
	}
}

SexyString TodStringListFind(const SexyString& theName)  //0x519410
{
	std::string aNameString = SexyStringToStringFast(theName);  // 说明见档尾（TodStringListFind）
	StringWStringMap::iterator anItr = gSexyAppBase->mStringProperties.find(aNameString);

	if (anItr != gSexyAppBase->mStringProperties.end())
	{
		return Sexy::WStringToSexyString(anItr->second);
	}
	else
	{
		return Sexy::StrFormat(_S("<Missing %s>"), theName.c_str());
	}
}

SexyString TodStringTranslate(const SexyString& theString)  //0x519520
{
	int aLen = (int)theString.size();
	if (aLen >= 3 && theString[0] == '[')
	{
		SexyString aName = theString.substr(1, theString.size() - 2);  // 取“[”与“]”中间的部分
		return TodStringListFind(aName);
	}


	return theString;

}

SexyString TodStringTranslate(const SexyChar* theString)  //0x5195D0
{
	if (theString == NULL)  // 说明见档尾（TodStringTranslate）
	{
		return "";
	}

	int aLen = strlen(theString);
	if (aLen >= 3 && theString[0] == '[')
	{
		SexyString aName(theString + 1, aLen - 2);  // 取“[”与“]”中间的部分
		return TodStringListFind(aName);
	}


	return theString;

}

bool TodStringListExists(const SexyString& theString)  //0x5196C0  // 名字照测试版 PDB：aName→aNameString
{
	int aLen = (int)theString.size();
	if (aLen >= 3 && theString[0] == '[')  // [1051] 原版是有号比较（jl）
	{



		SexyString aNameString = theString.substr(1, theString.size() - 2);  // 取“[”与“]”中间的部分
		StringWStringMap::iterator anItr = gSexyAppBase->mStringProperties.find(aNameString);  // [1051] 原为 if (find(aName) != end())。原版 5196C0：519731 call 51A180（find）之后 519736 才重读 gSexyAppBase 算 end()，迭代器从堆叠读（[esp+0Ch]/[esp+10h]）——先存进区域变数，和 TodStringListFind 相同

		if (anItr != gSexyAppBase->mStringProperties.end())
		{
			return true;
		}


		return false;
	}
	return false;
}









void TodStringListSetColors(TodStringListFormat* theFormats, int theCount)
{
	gTodStringFormats = theFormats;
	gTodStringFormatCount = theCount;
}

//0x5197B0
// 上游没有 static（声明在 TodStringFile.h）。测试版 514B00 是 TodStringFile.obj 的 static 函数；TodWriteString、TodDrawStringWrappedHelper 同
static void TodWriteStringSetFormat(const char* theFormat, TodStringListFormat* theCurrentFormat)  // theCurrentFormat 原为 TodStringListFormat&；照测试版的修饰名 ?TodWriteStringSetFormat@@YAXPBDPAVTodStringListFormat@@@Z（指针）
{
	for (int i = 0; i < gTodStringFormatCount; i++)
	{
		const TodStringListFormat& aFormat = gTodStringFormats[i];
		if (strncmp(theFormat, aFormat.mFormatName, strlen(aFormat.mFormatName)) == 0)
		{
			if (aFormat.mNewFont != NULL)
				theCurrentFormat->mNewFont = aFormat.mNewFont;
			if (aFormat.mNewColor != Color(0, 0, 0, 0))
				theCurrentFormat->mNewColor = aFormat.mNewColor;
			theCurrentFormat->mLineSpacingOffset = aFormat.mLineSpacingOffset;
			theCurrentFormat->mFormatFlags = aFormat.mFormatFlags;
			return;
		}
	}
}

//0x519870
static int TodWriteString(Graphics* g, const SexyString& theString, int theX, int theY, TodStringListFormat* theCurrentFormat, int theWidth, DrawStringJustification theJustification, bool drawString, int theOffset, int theLength)  // 加 static（测试版 515640）  // theCurrentFormat 原为 TodStringListFormat&；照测试版的修饰名 ?TodWriteString@@YAHPAVGraphics@Sexy@@ABV…@std@@HHPAVTodStringListFormat@@HW4DrawStringJustification@@_NHH@Z（指针）  // 名字照测试版 PDB：aPrevCharWasSpace→aPrevCharWasSpave
{
	Font* aFont = *theCurrentFormat->mNewFont;
	if (drawString)  // 如果需要实际绘制
	{
		// [1051] 原为不论对齐方式都先量一次宽度（int aSpareX = theWidth - TodWriteString(...)）；
		// 原版只有靠右／置中两组 case 里面才递回量宽（量宽那一趟会改掉 theCurrentFormat）
		// [1051] 原为靠右那一组 case 写在前面。原版 5198E2 置中那一支（cdq / sar）排在前面
		switch (theJustification)  // 根据对齐方式调整实际绘制的横坐标
		{
		case DrawStringJustification::DS_ALIGN_CENTER:
		case DrawStringJustification::DS_ALIGN_CENTER_VERTICAL_MIDDLE:
			theX += (theWidth - TodWriteString(g, theString, theX, theY, theCurrentFormat, theWidth, DrawStringJustification::DS_ALIGN_LEFT, false, theOffset, theLength)) / 2;
			break;
		case DrawStringJustification::DS_ALIGN_RIGHT:
		case DrawStringJustification::DS_ALIGN_RIGHT_VERTICAL_MIDDLE:
			theX += theWidth - TodWriteString(g, theString, theX, theY, theCurrentFormat, theWidth, DrawStringJustification::DS_ALIGN_LEFT, false, theOffset, theLength);
			break;
		}
	}

	// [1051] 原为和 size_t 比较（无符号，ja）。原版 519930 cmp eax,ecx / 519932 jg，有符号比较
	if (theLength < 0 || theOffset + theLength > (int)theString.size())
		theLength = theString.size();
	else
		theLength = theOffset + theLength;  // 将 theLength 更改为子串结束位置

	SexyString aString;
	int aXOffset = 0;
	bool aPrevCharWasSpave = false;
	for (int i = theOffset; i < theLength; i++)
	{
		if (theString[i] == '{')
		{
			const char* aFormatStart = theString.c_str() + i;
			const char* aFormatEnd = strchr(aFormatStart + 1, '}');
			if (aFormatEnd != NULL)  // 如果存在完整的“{FORMAT}”控制字符
			{
				i += aFormatEnd - aFormatStart;  // i 移动至 "}" 处
				if (drawString)  // 如果需要实际绘制
					aFont->DrawString(g, theX + aXOffset, theY, aString, theCurrentFormat->mNewColor, g->mClipRect);  // 将已经积攒的字符进行绘制
				
				aXOffset += aFont->StringWidth(aString);  // 横向偏移值加上绘制的字符串的宽度
				aString.assign("");  // 清空字符串
				TodWriteStringSetFormat(aFormatStart + 1, theCurrentFormat);  // 根据当前控制字符调整格式
				aFont = *theCurrentFormat->mNewFont;  // [1051] 原为在区块内重新宣告 Font* aFont（外层的 aFont 没被更新）
			}
		}
		else
		{
			if (TestBit(theCurrentFormat->mFormatFlags, TodStringFormatFlag::TOD_FORMAT_IGNORE_NEWLINES))  // 如果将换行符视作空格
			{
				if (CharIsSpaceInFormat(theString[i], *theCurrentFormat))  // 如果当前字符是空格
				{
					if (!aPrevCharWasSpave)  // 如果前一个字符不是空格
					{
						aString += ' ';  // 积攒一个空格。原为 aString.append(1, ' ')，理由见下面 theString[i] 那一句
						aPrevCharWasSpave = true;  // [1051] 上游从未把它设成 true（每个空白都会补一个空格）
					}
					continue;
				}
				else
					aPrevCharWasSpave = false;  // 确保字符串中至多只能连续出现 1 个空格字符
			}

			// 原为 aString.append(1, theString[i])；两种写法单独编译的机器码相同，和测试版 515640 也相同。
			//        测试版的函数次序说明这个函数多一层内联掉的调用，但第 316 行写成 aString = "" 时就对得上，
			//        那时这里用 += 或 append 都一样；这里写 += 是选的
			aString += theString[i];
		}
	}

	if (drawString)  // 如果需要实际绘制
		aFont->DrawString(g, theX + aXOffset, theY, aString, theCurrentFormat->mNewColor, g->mClipRect);  // 将已经积攒的字符进行绘制
	return aXOffset + aFont->StringWidth(aString);
}

int TodWriteWordWrappedHelper(Graphics* g, const SexyString& theString, int theX, int theY, TodStringListFormat& theCurrentFormat, int theWidth, DrawStringJustification theJustification, bool drawString, int theOffset, int theLength, int theMaxChars)
{
	if (theOffset + theLength > theMaxChars)  // 如果指定子串超出了字符串的最大长度
	{
		theLength = theMaxChars - theOffset;  // 修正子串长度
		if (theLength <= 0)
			return -1;
	}
	return TodWriteString(g, theString, theX, theY, &theCurrentFormat, theWidth, theJustification, drawString, theOffset, theLength);  // 传指针（TodWriteString 的参数照测试版是指针）
}

//0x519B50
// [1051] theColor 原为 const Color&。原版的两个调用点（TodDrawStringWrapped 51A09E、51A0E8）都是 sub esp,10h / mov eax,esp 之后把
// Color 的四个 dword 复制到堆叠上，调用后 add esp,28h（六个引数 18h＋Color 的 10h）——Color 是传值
static int TodDrawStringWrappedHelper(Graphics* g, const SexyString& theText, const Rect& theRect, Font* theFont, Color theColor, DrawStringJustification theJustification, bool drawString)  // 加 static（测试版 515920）
{
	int theMaxChars = theText.size();
	TodStringListFormat aCurrentFormat;
	aCurrentFormat.mFormatName = "";
	aCurrentFormat.mNewFont = &theFont;
	aCurrentFormat.mNewColor = theColor;
	aCurrentFormat.mLineSpacingOffset = 0;
	aCurrentFormat.mFormatFlags = 0U;
	// 照原版：整个函数只用一个“当前字体”变量 aFont，只在套用格式代码之后重读一次（和 TodWriteString 同一个写法）。
	// 原为：旧上升量固定用 theFont，新上升量、行距、CharWidthKern、最后的 GetDescent 每次都重读 *aCurrentFormat.mNewFont。
	// 原版 519B75 mov esi,[esp+0A0h]（= theFont）之后字体一直放在 esi，只有 519D0B mov esi,[eax]（TodWriteStringSetFormat 之后）更新它；
	// 测试版 515920 相同。行为的差别：(1) 字体换过之后再遇到字体代码（包括换行后回头重扫到同一个代码）时，旧上升量取当前字体而不是 theFont
	// （上游会把上升量的差重复加上去）；(2) 画完一行之后（TodWriteString 会把 aCurrentFormat 改成该行内最后一个代码的格式）字宽与回传高度仍取最后扫描到的字体
	Font* aFont = *aCurrentFormat.mNewFont;

	int aYOffset = aFont->GetAscent() - aFont->GetAscentPadding();
	int aLineSpacing = aFont->GetLineSpacing() + aCurrentFormat.mLineSpacingOffset;
	SexyString aCurString;
	int aLineFeedPos = 0;
	int aCurPos = 0;
	int aCurWidth = 0;
	SexyChar aCurChar = '\0';
	SexyChar aPrevChar = '\0';
	int aSpacePos = -1;
	int aMaxWidth = 0;
	while (aCurPos < theText.size())
	{
		aCurChar = theText[aCurPos];
		if (aCurChar == '{')  // 如果当前字符是特殊格式控制字符的起始标志（即“{”）
		{
			const char* aFmtStart = theText.c_str() + aCurPos;
			const char* aFormat = aFmtStart + 1;
			const char* aFmtEnd = strchr(aFormat, '}');
			if (aFmtEnd != NULL)  // 如果存在与“{”对应的“}”，即存在完整的控制字符
			{
				aCurPos += aFmtEnd - aFmtStart + 1;  // aCurPos 移至“}”的下一个字符处
				int aOldAscentOffset = aFont->GetAscent() - aFont->GetAscentPadding();
				Color aExistingColor = aCurrentFormat.mNewColor;  // 备份当前格式的颜色
				TodWriteStringSetFormat(aFormat, &aCurrentFormat);  // 根据当前控制字符设置新的格式  // 传指针（TodWriteStringSetFormat 的参数照测试版是指针）
				aCurrentFormat.mNewColor = aExistingColor;  // 还原为原有格式的颜色
				aFont = *aCurrentFormat.mNewFont;
				int aNewAscentOffset = aFont->GetAscent() - aFont->GetAscentPadding();
				aLineSpacing = aFont->GetLineSpacing() + aCurrentFormat.mLineSpacingOffset;
				aYOffset += aNewAscentOffset - aOldAscentOffset;
				continue;
			}
		}
		else if (CharIsSpaceInFormat(aCurChar, aCurrentFormat))
		{
			aSpacePos = aCurPos;
			aCurChar = ' ';
		}
		else if (aCurChar == '\n')
		{
			aSpacePos = aCurPos;
			aCurWidth = theRect.mWidth + 1;
			aCurPos++;
		}

		aCurWidth += aFont->CharWidthKern(aCurChar, aPrevChar);  // 当前宽度加上当前字符的宽度
		aPrevChar = aCurChar;
		if (aCurWidth > theRect.mWidth)  // 如果当前宽度超出了限制区域的宽度，则进行换行的处理
		{
			int aLineWidth;
			if (aSpacePos != -1)  // 如果本行前面的字符中存在空格字符
			{
				int aCurY = (int)g->mTransY + theRect.mY + aYOffset;
				if (aCurY >= g->mClipRect.mY && aCurY < g->mClipRect.mY + g->mClipRect.mHeight + aLineSpacing)  // 确保当前绘制位置纵坐标在裁剪范围内  [1051] 上界原为 <=
				{
					TodWriteWordWrappedHelper(
						g, 
						theText, 
						theRect.mX, 
						theRect.mY + aYOffset,
						aCurrentFormat, 
						theRect.mWidth, 
						theJustification, 
						drawString, 
						aLineFeedPos, // 上次换行的位置即为新行开始的位置
						aSpacePos - aLineFeedPos, // 绘制部分为从上次换行的位置开始至本行空格字符之前的文本
						theMaxChars
					);  // 绘制新一行的文本（若需要）
				}

				aLineWidth = aCurWidth;
				if (aLineWidth < 0)  // 如果本行字符总宽度小于 0
					break;

				aCurPos = aSpacePos + 1;  // 将 aCurPos 移至下一行的开始处
				if (aCurChar != '\n')
					while (aCurPos < theText.size() && CharIsSpaceInFormat(theText[aCurPos], aCurrentFormat))
						aCurPos++;  // aCurPos 跳过所有连续的空白字符
			}
			else
			{
				if (aCurPos < aLineFeedPos + 1)
					aCurPos++;  // 确保每行至少有 1 个字符

				aLineWidth = TodWriteWordWrappedHelper(
					g,
					theText,
					theRect.mX,
					theRect.mY + aYOffset,
					aCurrentFormat, 
					theRect.mWidth, 
					theJustification, 
					drawString, 
					aLineFeedPos, // 上次换行的位置即为新行开始的位置
					aCurPos - aLineFeedPos, // 绘制部分为从上次换行的位置开始至当前位置的文本
					theMaxChars
				);  // 绘制新一行的文本（若需要）
				if (aLineWidth < 0)  // 如果本行字符总宽度小于 0
					break;
			}

			if (aLineWidth > aMaxWidth)
				aMaxWidth = aLineWidth;  // 更新最大行宽度
			aYOffset += aLineSpacing;
			aLineFeedPos = aCurPos;  // 记录当前位置为“上次换行的位置”
			aSpacePos = -1;
			aCurWidth = 0;
			aPrevChar = '\0';
		}
		else  // 当前宽度未超过限制区域宽度时
		{
			aCurPos++;  // 继续下一个字符
		}
	}

	if (aLineFeedPos < (int)theText.size())  // [1051] 原版是有号比较（jge）
	{
		int aLastLineLength = TodWriteWordWrappedHelper(
			g,
			theText,
			theRect.mX,
			theRect.mY + aYOffset,
			aCurrentFormat,
			theRect.mWidth,
			theJustification,
			drawString,
			aLineFeedPos, // 上次换行的位置即为最后一行开始的位置
			theText.size() - aLineFeedPos, // 绘制部分为从上次换行的位置开始的所有剩余文本
			theMaxChars
		);  // 绘制最后一行的文本
		if (aLastLineLength >= 0)
			aYOffset += aLineSpacing;
	}
	else if (aCurChar == '\n')  // [1051] 原为无条件的 else
		aYOffset += aLineSpacing;

	return aFont->GetDescent() + aYOffset - aLineSpacing;
}
























//0x51A040
void TodDrawStringWrapped(Graphics* g, const SexyString& theText, const Rect& theRect, Font* theFont, const Color& theColor, DrawStringJustification theJustification)
{
	SexyString aTextFinal = TodStringTranslate(theText);

	Rect aRectTodUse = theRect;
	if (theJustification == DrawStringJustification::DS_ALIGN_LEFT_VERTICAL_MIDDLE ||
		theJustification == DrawStringJustification::DS_ALIGN_RIGHT_VERTICAL_MIDDLE ||

		theJustification == DrawStringJustification::DS_ALIGN_CENTER_VERTICAL_MIDDLE)  // 如果纵向需要居中
	{
		int aTextHeight = TodDrawStringWrappedHelper(g, aTextFinal, aRectTodUse, theFont, theColor, theJustification, false);  // 说明见档尾（TodDrawStringWrapped）
		aRectTodUse.mY += (theRect.mHeight - aTextHeight) / 2;
	}

	TodDrawStringWrappedHelper(g, aTextFinal, aRectTodUse, theFont, theColor, theJustification, true);
}

bool CharIsSpaceInFormat(char theChar, const TodStringListFormat& theCurrentFormat)  // 上游写在 TodWriteStringSetFormat 与 TodWriteString 之间（测试版那里只空 3 行）；这里放在档尾：没有一处有空位又有证据（TodStringFile.h 有宣告）
{
	if (theChar == ' ' || (TestBit(theCurrentFormat.mFormatFlags, TodStringFormatFlag::TOD_FORMAT_IGNORE_NEWLINES) && theChar == '\n'))
		return true;
	return false;
}

// ======== 档尾的说明 ========
// 正文的行大多照测试版的行号表排，有些地方没有空行可放说明：那些说明写在这里，按函数分段，
// 正文原处的行尾有记号。
//
// ---- gTodStringFormats ----
// 指向 const 只看得出符号名（?gTodStringFormats@@3PBVTodStringListFormat@@B），机器码和不写 const 时相同。定义次序照测试版：gTodStringFormats 6AA158 在 gTodStringFormatCount 6AA15C 之前（1051 是 69DA34、69DE4C）；上游先定义 gTodStringFormatCount。
//
// ---- TodStringListFind ----
// [1051] 原为 Sexy::SexyStringToString(theName)（框架里没有标 inline 的函数，/Ob1 的模块不会被内联，
// 编出来是一个 call）。原版这里是就地的拷贝建构：519433 push -1 / 51943B push ebx(0) / 51943C push esi
// / 519441 mov [esp+38h],0Fh / 519449 mov [esp+34h],ebx / 51944D mov byte ptr [esp+24h],bl /
// 519451 call 403E20（assign(theName, 0, npos)），没有呼叫 SexyStringToString——用的是巨集。
//
// ---- TodStringTranslate ----
// [1051] 原为 if (theString != NULL) { … } else return "";，以及 aName(theString, 1, aLen - 2)。
// 原版 5195D0：5195EB cmp ecx,ebx / jne 之后紧接着 return ""（不成立的那一支在前）；
// 519626 add eax,-2 / 519629 add ecx,1 / call 404330（assign(指针, 长度)），没有先建一个暂存字串
//
// ---- TodDrawStringWrapped ----
// [1051] 原为 aRectTodUse.mY += (aRectTodUse.mHeight - TodDrawStringWrappedHelper(…)) / 2;。原版 51A0CB call 519B50 之后
// 51A0D0 mov ecx,eax（回传值先存起来）/ 51A0D2 mov eax,[ebx+0Ch] / sub eax,ecx：高度在调用之后由参数 theRect（ebx）重读，
// 不是区域变量的那一份。两者相等，结果相同
