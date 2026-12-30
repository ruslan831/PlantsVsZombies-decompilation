#include "DescParser.h"
#include "..\PakLib\PakInterface.h"

using namespace Sexy;

// 下面 DataElement、SingleDataElement、ListDataElement 的 11 个成员函数，上游写在 ImageFont.cpp（GraphicsBuild 的范围）里。
//        1051 这三个类别的 12 个函数（这 11 个加 SingleDataElement 的隐含复制构造 5B8730）在 5B8510～5B8AF0，紧接在 DescParser::DescParser（5B8B60）之前、
//        MiscBuild 的范围里；测试版的 12 个也都在 sexyappframework:MiscBuild.obj

DataElement::DataElement() :
	mIsList(false)
{
}

DataElement::~DataElement()
{
}

// [1051] SingleDataElement 的 mValue（说明见 DescParser.h）。地址的证据：5B8550、5B85A0 写虚表 6753D0 并把 +24h 清零，
//        GetValues 的 5B924A 用字符串调用 5B85A0；5B8620 由删除用的析构 5B8580（虚表 6753D0 +0）调用；Duplicate 是虚表 6753D0 +4
//0x5B8550
SingleDataElement::SingleDataElement()
{
	mIsList = false;
	mValue = NULL;
}

//0x5B85A0
// [1051] 原为 (const std::string theString)（传值）。原版 5B85A0 结尾 ret 8、函数里不析构参数，GetValues 的 5B9244 传的是字符串的地址：传参考
SingleDataElement::SingleDataElement(const std::string& theString) :
	mString(theString)
{
	mIsList = false;
	mValue = NULL;
}

//0x5B8620
SingleDataElement::~SingleDataElement()
{
	// [1051] 原版 5B8656～5B8663：mValue 不是 NULL 就经虚表删除它
	if (mValue != NULL)
		delete mValue;
}

//0x5B86B0
DataElement* SingleDataElement::Duplicate()
{
	SingleDataElement* aSingleDataElement = new SingleDataElement(*this);
	// [1051] 原版 5B8703～5B8713：mValue 不是 NULL 就复制一份（复制构造 5B8730 只是照抄指针）
	if (mValue != NULL)
		aSingleDataElement->mValue = mValue->Duplicate();
	return aSingleDataElement;
}

ListDataElement::ListDataElement()
{
	mIsList = true;
}

ListDataElement::~ListDataElement()
{
	for (ulong i = 0; i < mElementVector.size(); i++)
		delete mElementVector[i];
}

ListDataElement::ListDataElement(const ListDataElement& theListDataElement)
{
	mIsList = true;
	for (ulong i = 0; i < theListDataElement.mElementVector.size(); i++)
		mElementVector.push_back(theListDataElement.mElementVector[i]->Duplicate());
}

ListDataElement& ListDataElement::operator=(const ListDataElement& theListDataElement)
{
	ulong i;

	for (i = 0; i < mElementVector.size(); i++)
		delete mElementVector[i];
	mElementVector.clear();

	for (i = 0; i < theListDataElement.mElementVector.size(); i++)
		mElementVector.push_back(theListDataElement.mElementVector[i]->Duplicate());

	return *this;
}

DataElement* ListDataElement::Duplicate()
{
	ListDataElement* aListDataElement = new ListDataElement(*this);
	return aListDataElement;
}

// [1051] 各函数的原版地址写在函数上面。证据：构造函数 5B8B60（5B8B88 call 5BB050、5B8B93 写虚表 6753E8）；
//        析构函数 5B8C20（删除用的析构 5B8C00 调用它，最后 5B8CAA call 5BB0A0）；Error、Dereference、LoadDescriptor 在虚表 6753E8 的 +24h／+28h／+30h；
//        其余的看调用关系：GetValues、DataElementToString、ParseToList 各自递归调用自己，GetValues 调用 IsImmediate 与 Unquote，
//        DataToString 调用 Unquote，DataToInt 调用 DataToString，DataToStringVector 与 DataToList 调用 GetValues，
//        DataToIntVector 与 DataToDoubleVector 调用 DataToStringVector，ParseDescriptorLine 调用 ParseToList，LoadDescriptor 调用 ParseDescriptorLine

//0x5B8B60
DescParser::DescParser()
{
	mCmdSep = CMDSEP_SEMICOLON;
}

//0x5B8C20
DescParser::~DescParser()
{
}

//0x5B8CD0
bool DescParser::Error(const std::string& theError)
{
	// [1051] 原版 5B8CD0 cmp dword ptr [ecx+38h],0 / jne：只记下第一个错误（1.30 是每次都赋值）
	if (mError.length() == 0)
		mError = theError;
	return false;
}

//0x5B8CF0
DataElement* DescParser::Dereference(const std::string& theString)
{
	std::string aDefineName = StringToUpper(theString);

	DataElementMap::iterator anItr = mDefineMap.find(aDefineName);
	if (anItr != mDefineMap.end())
		return anItr->second;
	else
		return NULL;
}

//0x5B8DD0
bool DescParser::IsImmediate(const std::string& theString)
{
	return (((theString[0] >= '0') && (theString[0] <= '9')) || (theString[0] == '-') || 
		(theString[0] == '+') || (theString[0] == '\'') || (theString[0] == '"'));
}

//0x5B8E40
std::string DescParser::Unquote(const std::string& theQuotedString)
{
	if ((theQuotedString[0] == '\'') || (theQuotedString[0] == '"'))
	{
		char aQuoteChar = theQuotedString[0];
		std::string aLiteralString;
		// [1051] 原版 5B8EEB～5B8EFC：从第 2 个字符读到倒数第 2 个（i = 1，i < length() - 1），lastWasQuote 初值是 true（mov bl,1）；
		//        多一个“前一个是反斜杠”的标志（[esp+13h]）：反斜杠后面的字符原样加入（5B8F02～5B8F2F），反斜杠本身不加入（5B8F87～5B8F92）。标志的名字是推测的
		bool lastWasQuote = true;
		bool lastWasSlash = false;

		for (ulong i = 1; i < theQuotedString.length() - 1; i++)
		{
			if (lastWasSlash)
			{
				aLiteralString += theQuotedString[i];
				lastWasSlash = false;
			}
			else if (theQuotedString[i] == aQuoteChar)
			{
				if (lastWasQuote)
					aLiteralString += aQuoteChar;

				lastWasQuote = true;
			}
			else if (theQuotedString[i] == '\\')
			{
				lastWasSlash = true;
				lastWasQuote = false;
			}
			else
			{
				aLiteralString += theQuotedString[i];
				lastWasQuote = false;
			}
		}

		return aLiteralString;
	}
	else
		return theQuotedString;
}

//0x5B9030
bool DescParser::GetValues(ListDataElement* theSource, ListDataElement* theValues)
{
	theValues->mElementVector.clear();
	
	for (ulong aSourceNum = 0; aSourceNum < theSource->mElementVector.size(); aSourceNum++)
	{
		if (theSource->mElementVector[aSourceNum]->mIsList)
		{
			ListDataElement* aChildList = new ListDataElement();
			theValues->mElementVector.push_back(aChildList);

			if (!GetValues((ListDataElement*) theSource->mElementVector[aSourceNum], aChildList))
				return false;
		}
		else
		{
			std::string aString = ((SingleDataElement*) theSource->mElementVector[aSourceNum])->mString;

			if (aString.length() > 0)
			{				
				if ((aString[0] == '\'') || (aString[0] == '"'))
				{
					SingleDataElement* aChildData = new SingleDataElement(Unquote(aString));
					theValues->mElementVector.push_back(aChildData);					
				}
				else if (IsImmediate(aString))
				{
					theValues->mElementVector.push_back(new SingleDataElement(aString));
				}
				else
				{
					std::string aDefineName = StringToUpper(aString);

					DataElementMap::iterator anItr = mDefineMap.find(aDefineName);

					if (anItr == mDefineMap.end())
					{
						Error("Unable to Dereference \"" + aString + "\"");
						return false;
					}
					
					theValues->mElementVector.push_back(anItr->second->Duplicate());
				}
			}

			
		}
	}

	return true;
}

//0x5B9460
std::string DescParser::DataElementToString(const DataElement* theDataElement, bool enclose)
{
	if (theDataElement->mIsList)
	{
		const ListDataElement* aListDataElement = (const ListDataElement*) theDataElement;

		// 测试版 5AA627／5AA68F／5AA72B 先 cmp byte ptr [esp+90h]（enclose）再选字串：( 或空字串、", " 或 " "、) 或空字串（测试版 .rdata 66D37C／6567A6／66D378／6585F8／668DDC），
		//        长度用内联的 strlen 循环算；1051 的三个呼叫端（58EE00、5B955C、5B9608）都传 1，LTCG 把选择折成 675198／67519C／66F788，长度仍是 5B94B2／5B950F／5B9598 的循环
		std::string aString = enclose ? "(" : "";

		for (ulong i = 0; i < aListDataElement->mElementVector.size(); i++)
		{
			if (i != 0)
				aString += enclose ? ", " : " ";

			aString += DataElementToString(aListDataElement->mElementVector[i]);
		}

		aString += enclose ? ")" : "";

		return aString;
	}
	else
	{
		const SingleDataElement* aSingleDataElement = (const SingleDataElement*) theDataElement;
		// [1051] 原版 5B95F9 mov eax,[esi+24h] 先取 mValue，5B95FC cmp eax,edi 再比较：带值的元素写成“名字=值”（5B9608 先递归转换 mValue，5B9624／5B9635 两次 operator+）
		if (aSingleDataElement->mValue != NULL)
			return aSingleDataElement->mString + "=" + DataElementToString(aSingleDataElement->mValue);
		else
			return aSingleDataElement->mString;
	}
}

//0x5B96C0
bool DescParser::DataToString(DataElement* theSource, std::string* theString)
{
	*theString = "";

	if (theSource->mIsList)
		return false;

	// [1051] 原版 5B970D cmp dword ptr [esi+24h],0 / jne：带值（mValue）的元素不算字符串
	if (((SingleDataElement*) theSource)->mValue != NULL)
		return false;

	std::string aDefName = ((SingleDataElement*) theSource)->mString;

	DataElement* aDataElement = Dereference(aDefName);

	if (aDataElement != NULL)
	{
		if (aDataElement->mIsList)
			return false;

		*theString = Unquote(((SingleDataElement*) aDataElement)->mString);
	}
	else
		*theString = Unquote(aDefName);				

	return true;
}

//0x5B9800
bool DescParser::DataToInt(DataElement* theSource, int* theInt)
{
	*theInt = 0;

	std::string aTempString;
	if (!DataToString(theSource, &aTempString))
		return false;
	
	if (!StringToInt(aTempString, theInt))
		return false;

	return true;
}

//0x5B98F0
bool DescParser::DataToStringVector(DataElement* theSource, StringVector* theStringVector)
{
	theStringVector->clear();

	ListDataElement aStaticValues;
	ListDataElement* aValues;

	if (theSource->mIsList)
	{
		if (!GetValues((ListDataElement*) theSource, &aStaticValues))
			return false;

		aValues = &aStaticValues;
	}
	else
	{
		std::string aDefName = ((SingleDataElement*) theSource)->mString;

		DataElement* aDataElement = Dereference(aDefName);
		
		if (aDataElement == NULL)
		{
			Error("Unable to Dereference \"" + aDefName + "\"");
			return false;
		}

		if (!aDataElement->mIsList)
			return false;

		aValues = (ListDataElement*) aDataElement;
	}	

	for (ulong i = 0; i < aValues->mElementVector.size(); i++)
	{
		if (aValues->mElementVector[i]->mIsList)
		{
			theStringVector->clear();
			return false;
		}		

		SingleDataElement* aSingleDataElement = (SingleDataElement*) aValues->mElementVector[i];

		theStringVector->push_back(aSingleDataElement->mString);
	}

	return true;
}

//0x5B9C00
bool DescParser::DataToList(DataElement* theSource, ListDataElement* theValues)
{
	if (theSource->mIsList)
	{
		return GetValues((ListDataElement*) theSource, theValues);		
	}

	DataElement* aDataElement = Dereference(((SingleDataElement*) theSource)->mString);
		
	if ((aDataElement == NULL) || (!aDataElement->mIsList))
		return false;

	ListDataElement* aListElement = (ListDataElement*) aDataElement;

	*theValues = *aListElement;

	return true;
}

//0x5B9C40
bool DescParser::DataToIntVector(DataElement* theSource, IntVector* theIntVector)
{
	theIntVector->clear();
	
	StringVector aStringVector;
	if (!DataToStringVector(theSource, &aStringVector))
		return false;	

	for (ulong i = 0; i < aStringVector.size(); i++)
	{		
		int aIntVal;
		if (!StringToInt(aStringVector[i], &aIntVal))
			return false;

		theIntVector->push_back(aIntVal);
	}

	return true;
}

//0x5B9DB0
bool DescParser::DataToDoubleVector(DataElement* theSource, DoubleVector* theDoubleVector)
{
	theDoubleVector->clear();
	
	StringVector aStringVector;
	if (!DataToStringVector(theSource, &aStringVector))
		return false;	

	for (ulong i = 0; i < aStringVector.size(); i++)
	{		
		double aDoubleVal;
		if (!StringToDouble(aStringVector[i], &aDoubleVal))
			return false;

		theDoubleVector->push_back(aDoubleVal);
	}

	return true;
}

//0x5B9F20
bool DescParser::ParseToList(const std::wstring& theString, ListDataElement* theList, bool expectListEnd, int* theStringPos)
{
	// [1051] 原版和 1.30 不同的地方（变量名 wantTerminateSingleDataElement、aKeySingleDataElement 是推测的）：
	//        字符串是宽字符串，取出的字符截成 char（5B9FBB mov al,byte ptr [eax+2*esi]）；
	//        “名字=值”：遇到 '='（5BA0CF）记下当前元素（ebp）并结束它，之后的第一个元素或子列表存进它的 mValue（5BA0AA、5BA120），不放进列表；
	//        分隔符只在当前元素非空时结束它（5BA0E3～5BA0EC），被结束的元素在下一个字符或 '(' 来时才换掉（5BA01B、5BA0F3）；
	//        反斜杠后面的字符连同反斜杠一起加入（5BA13D～5BA152 先加 "\\"），escaped 在加完之后才清掉
	bool inSingleQuotes = false;
	bool inDoubleQuotes = false;
	bool escaped = false;
	bool wantTerminateSingleDataElement = false;

	SingleDataElement* aKeySingleDataElement = NULL;
	SingleDataElement* aCurSingleDataElement = NULL;

	int aStringPos = 0;

	if (theStringPos == NULL)
		theStringPos = &aStringPos;

	while (*theStringPos < (int) theString.length())
	{
		bool addSingleChar = false;
		char aChar = (char) theString[(*theStringPos)++];

		bool isSeperator = (aChar == ' ') || (aChar == '\t') || (aChar == '\n') || (aChar == ',');

		if (escaped)
		{
			addSingleChar = true;
		}
		else
		{
			if ((aChar == '\'') && (!inDoubleQuotes))
				inSingleQuotes = !inSingleQuotes;
			else if ((aChar == '"') && (!inSingleQuotes))
				inDoubleQuotes = !inDoubleQuotes;

			if (aChar == '\\')
			{
				escaped = true;
			}
			else if ((!inSingleQuotes) && (!inDoubleQuotes))
			{
				if (aChar == ')')
				{
					if (expectListEnd)
						return true;
					else
					{
						Error("Unexpected List End");
						return false;
					}
				}
				else if (aChar == '(')
				{
					if (wantTerminateSingleDataElement)
					{
						aCurSingleDataElement = NULL;
						wantTerminateSingleDataElement = false;
					}

					if (aCurSingleDataElement != NULL)
					{
						Error("Unexpected List Start");
						return false;
					}
					else
					{
						ListDataElement* aChildList = new ListDataElement();

						if (!ParseToList(theString, aChildList, true, theStringPos))
							return false;

						if (aKeySingleDataElement != NULL)
						{
							aKeySingleDataElement->mValue = aChildList;
							aKeySingleDataElement = NULL;
						}
						else
							theList->mElementVector.push_back(aChildList);
					}
				}
				else if (aChar == '=')
				{
					aKeySingleDataElement = aCurSingleDataElement;
					wantTerminateSingleDataElement = true;
				}
				else if (isSeperator)
				{
					if ((aCurSingleDataElement != NULL) && (aCurSingleDataElement->mString.length() > 0))
						wantTerminateSingleDataElement = true;
				}
				else
				{
					if (wantTerminateSingleDataElement)
					{
						aCurSingleDataElement = NULL;
						wantTerminateSingleDataElement = false;
					}

					addSingleChar = true;
				}
			}
			else
			{
				if (wantTerminateSingleDataElement)
				{
					aCurSingleDataElement = NULL;
					wantTerminateSingleDataElement = false;
				}

				addSingleChar = true;
			}
		}

		if (addSingleChar)
		{
			if (aCurSingleDataElement == NULL)
			{
				aCurSingleDataElement = new SingleDataElement();
				if (aKeySingleDataElement != NULL)
				{
					aKeySingleDataElement->mValue = aCurSingleDataElement;
					aKeySingleDataElement = NULL;
				}
				else
					theList->mElementVector.push_back(aCurSingleDataElement);
			}

			if (escaped)
			{
				aCurSingleDataElement->mString += "\\";
				escaped = false;
			}

			aCurSingleDataElement->mString += aChar;
		}
	}

	if (inSingleQuotes)
	{
		Error("Unterminated Single Quotes");
		return false;
	}

	if (inDoubleQuotes)
	{
		Error("Unterminated Double Quotes");
		return false;
	}

	if (expectListEnd)
	{
		Error("Unterminated List");
		return false;
	}

	return true;
}

//0x5BA2A0
bool DescParser::ParseDescriptorLine(const std::wstring& theDescriptorLine)
{
	ListDataElement aParams;
	if (!ParseToList(theDescriptorLine, &aParams, false, NULL))
		return false;
	
	if (aParams.mElementVector.size() > 0)
	{
		if (aParams.mElementVector[0]->mIsList)
		{
			Error("Missing Command");
			return false;
		}

		if (!HandleCommand(aParams))
			return false;
	}

	return true;
}

//0x5BA3C0
bool DescParser::LoadDescriptor(const std::string& theFileName)
{
	mCurrentLineNum = 0;
	int aLineCount = 0;
	bool hasErrors = false;

	//Apparently VC6 doesn't have a clear() function for basic_strings
	//mError.clear();
	mError.erase();
	// [1051] 原版和 1.30 不同的地方：5BA410 清空 mCurrentLine（1.30 这里是 mError.erase(mError.begin())）；
	//        5BA41B 直接调用 EncodingParser::OpenFile（不经虚表），失败时返回 Error("Unable to open file: " + 文件名)（5BA425～5BA446）；
	//        之后经虚表逐字读：EndOfFile（+10h，5BA47C）、GetChar（+18h，5BA4B0／5BA644），读到无效字符或其他错误时返回 Error（5BA697／5BA6FB）；
	//        要另起一行时把字符用 PutChar（+1Ch，5BA65D）放回去（1.30 是存在 aBuffChar 里）；最后经虚表 CloseFile（+0Ch，5BA77D）
	mCurrentLine = L"";

	if (!EncodingParser::OpenFile(theFileName))
		return Error("Unable to open file: " + theFileName);

	while (!EndOfFile())
	{
		wchar_t aChar;

		bool skipLine = false;
		bool atLineStart = true;
		bool inSingleQuotes = false;
		bool inDoubleQuotes = false;
		bool escaped = false;
		bool isIndented = false;

		for (;;)
		{
			EncodingParser::GetCharReturnType aResult = GetChar(&aChar);
			if (aResult == END_OF_FILE)
				break;

			if (aResult == INVALID_CHARACTER)
				return Error("Invalid Character");
			if (aResult != SUCCESSFUL)
				return Error("Internal Error");

			if (aChar != '\r')
			{
				if (aChar == '\n')
					aLineCount++;

				if (((aChar == ' ') || (aChar == '\t')) && (atLineStart))
					isIndented = true;

				if ((!atLineStart) || ((aChar != ' ') && (aChar != '\t') && (aChar != '\n')))
				{
					if (atLineStart)
					{
						if ((mCmdSep & CMDSEP_NO_INDENT) && (!isIndented) && (mCurrentLine.size() > 0))
						{
							// Start a new non-indented line
							PutChar(aChar);
							break;
						}

						if (aChar == '#')
							skipLine = true;

						atLineStart = false;
					}					

					if (aChar == '\n')		
					{
						isIndented = false;
						atLineStart = true;				
					}

					if ((aChar == '\n') && (skipLine))
					{
						skipLine = false;						
					}
					else if (!skipLine)
					{
						if (aChar == '\\' && (inSingleQuotes || inDoubleQuotes) && !escaped)
							escaped = true;
						else
						{
							if ((aChar == '\'') && (!inDoubleQuotes) && (!escaped))
								inSingleQuotes = !inSingleQuotes;

							if ((aChar == '"') && (!inSingleQuotes) && (!escaped))
								inDoubleQuotes = !inDoubleQuotes;
							
							if ((aChar == ';') && (mCmdSep & CMDSEP_SEMICOLON) && (!inSingleQuotes) && (!inDoubleQuotes))
								break;
							
							if(escaped) // stay escaped for when this is actually parsed
							{
								mCurrentLine += '\\';
								escaped = false;
							}

							if (mCurrentLine.size() == 0)
								mCurrentLineNum = aLineCount + 1;

							mCurrentLine += aChar;
						}
					}
				}
			}
		}

		if (mCurrentLine.length() > 0)
		{
			if (!ParseDescriptorLine(mCurrentLine))
			{
				hasErrors = true;
				break;
			}

			//Apparently VC6 doesn't have a clear() function for basic_strings
			//mCurrentLine.clear();
			mCurrentLine.erase();
		}
	}

	//Apparently VC6 doesn't have a clear() function for basic_strings
	//mCurrentLine.clear();
	mCurrentLine.erase();
	mCurrentLineNum = 0;

	CloseFile();
	return !hasErrors;
}
