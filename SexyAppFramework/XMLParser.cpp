#include "XMLParser.h"
#include "Debug.h"
#include "..\PakLib\PakInterface.h"

using namespace Sexy;

// [1051] 原版的 XMLParser 派生自 EncodingParser（见 XMLParser.h）：按编码逐字读档的五个 Get…Char、SetEncodingType、
//        关档与缓冲区都在基类里，所以这里没有 1.30 的那些函数；各函数的原版地址写在函数上面

//0x5A18A0
XMLParser::XMLParser()
{
	// [1051] 1.30 在这里还设 mGetCharFunc 与 mForcedEncodingType，原版由基类的构造函数设（5A18A1 call 5BB050），这里只写三个成员
	mFile = NULL;
	mLineNum = 0;
	mAllowComments = false;
}

//0x5A1900
XMLParser::~XMLParser()
{
	// [1051] 1.30 在这里关档；原版只析构三个字符串成员，再交给基类的析构函数（5A196D jmp 5BB0A0），关档在基类里
}

//0x5A1980
void XMLParser::Fail(const SexyString& theErrorText)
{
	mHasFailed = true;
	mErrorText = theErrorText;
}

//0x5A19A0
void XMLParser::Init()
{
	mSection = _S("");
	mLineNum = 1;
	mHasFailed = false;
	mErrorText = _S("");
	// [1051] 1.30 这里还有 mFirstChar = true、mByteSwap = false；原版没有（两个成员在基类里：mFirstChar 由 EncodingParser::OpenFile 设，5BB776；mByteSwap 由基类的构造函数清成 false，5BB071，之后只由 GetUTF16Char 照 BOM 改）
}

//0x5A19D0
bool XMLParser::AddAttribute(XMLElement* theElement, const SexyString& theAttributeKey, const SexyString& theAttributeValue)
{
	std::pair<XMLParamMap::iterator,bool> aRet;

	aRet = theElement->mAttributes.insert(XMLParamMap::value_type(theAttributeKey, theAttributeValue));
	// [1051] 1.30 是两个分开的 if：键已经存在时也把迭代器再加进 mAttributeIteratorList。原版插入失败时只改值就返回
	//        （5A1ABC 改值后 5A1AC1 jmp 5A1B06），只有插入成功（5A1A94 jne 5A1AC3）而且键不是 "/" 时才加迭代器
	if (!aRet.second)
		aRet.first->second = theAttributeValue;
	else if (theAttributeKey != _S("/"))
		theElement->mAttributeIteratorList.push_back(aRet.first);

	return aRet.second;
}

//0x5A1B20
bool XMLParser::AddAttributeEncoded(XMLElement* theElement, const SexyString& theAttributeKey, const SexyString& theAttributeValue)
{
	// [1051] 原版有、1.30 没有的函数（名字有测试版的公开符号 ?AddAttributeEncoded@XMLParser@Sexy@@ 为证）：指令和 AddAttribute 相同，只是用 +80h 的 map（5A1B63）与 +98h 的清单（5A1C2E）
	std::pair<XMLParamMap::iterator,bool> aRet;

	aRet = theElement->mAttributesEncoded.insert(XMLParamMap::value_type(theAttributeKey, theAttributeValue));
	if (!aRet.second)
		aRet.first->second = theAttributeValue;
	else if (theAttributeKey != _S("/"))
		theElement->mAttributeEncodedIteratorList.push_back(aRet.first);

	return aRet.second;
}

//0x5A1C80
bool XMLParser::OpenFile(const std::string& theFileName)
{
	// [1051] 1.30 在这里自己开档并判断编码；原版先调用 EncodingParser::OpenFile（5A1CAE call 5BB650，不经虚表），
	//        失败时和 1.30 一样设 mLineNum 并 Fail；成功时 mFileName 直接用字符串赋值（5A1D31 assign(str,0,npos)，1.30 是 .c_str()）
	if (!EncodingParser::OpenFile(theFileName))
	{
		mLineNum = 0;
		Fail(StringToSexyString("Unable to open file " + theFileName));
		return false;
	}

	mFileName = theFileName;
	Init();
	return true;
}

// [1051] SetStringSource(const std::wstring&)：上游定义在这里，1051 里它在 GetFileName 之后（见档尾的说明）

void XMLParser::SetStringSource(const std::string& theString)
{
	SetStringSource(StringToWString(theString));
}

//0x5A1D60
bool XMLParser::NextElement(XMLElement* theElement)
{
	// [1051] 骨架是 1.30 的状态机；原版和 1.30 不同的地方照原版机器码写，各处有说明
	for (;;)
	{
		// [1051] 原版多清空 mValueEncoded（5A1E12）、mAttributesEncoded（5A1E4A）与两个迭代器清单（5A1E6F、5A1EA5；1.30 不清空 mAttributeIteratorList）
		theElement->mType = XMLElement::TYPE_NONE;
		theElement->mSection = mSection;
		theElement->mValue = _S("");
		theElement->mValueEncoded = _S("");
		theElement->mAttributes.clear();
		theElement->mAttributesEncoded.clear();
		theElement->mInstruction.erase();
		theElement->mAttributeIteratorList.clear();
		theElement->mAttributeEncodedIteratorList.clear();

		bool hasSpace = false;
		bool inQuote = false;
		bool gotEndQuote = false;

		bool doingAttribute = false;
		bool AttributeVal = false;
		std::wstring aAttributeKey;
		std::wstring aAttributeValue;

		std::wstring aLastAttributeKey;
		std::wstring aLastAttributeKeyEncoded;	// [1051] 原版的第四个宽字符串（5A1F42 初始化，EH 状态 3），存最后一个属性未解码的键；名字是推测的

		for (;;)
		{
			// Process character by character

			wchar_t c;
			int aVal;

			// [1051] 1.30 在这里自己读 mBufferedText 或调用 mGetCharFunc。原版经虚表调用 GetChar（+18h，5A1F70），
			//        按回传值分支（5A1F72 sub eax,0 与 5A2F78 起的 sub eax,1／sub eax,2 是 switch）：无效字符 Fail 后直接返回（5A30B0），
			//        FAILURE 是 1.30 没有的 "Internal Error"（5A2F8A），其余（END_OF_FILE）照 1.30 走到最下面的 "Unexpected End of File"
			switch (GetChar(&c))
			{
			case SUCCESSFUL:
				aVal = 1;
				break;
			case INVALID_CHARACTER:
				Fail(_S("Illegal Character"));
				return false;
			case FAILURE:
				Fail(_S("Internal Error"));
				return false;
			default:
				aVal = 0;
				break;
			}

			if (aVal == 1)
			{
				bool processChar = false;

				if (c == L'\n')
				{
					mLineNum++;
				}

				if (theElement->mType == XMLElement::TYPE_COMMENT)
				{
					// Just add text to theElement->mInstruction until we find -->

					SexyString* aStrPtr = &theElement->mInstruction;

					*aStrPtr += (SexyChar)c;

					int aLen = aStrPtr->length();

					if ((c == L'>') && (aLen >= 3) && ((*aStrPtr)[aLen - 2] == L'-') && ((*aStrPtr)[aLen - 3] == L'-'))
					{
						*aStrPtr = aStrPtr->substr(0, aLen - 3);
						break;
					}
				}
				else if (theElement->mType == XMLElement::TYPE_INSTRUCTION)
				{
					// Just add text to theElement->mInstruction until we find ?>

					SexyString* aStrPtr = &theElement->mValue;

					if ((theElement->mInstruction.length() != 0) || (::iswspace(c)))
						aStrPtr = &theElement->mInstruction;

					*aStrPtr += (SexyChar)c;

					int aLen = aStrPtr->length();

					if ((c == L'>') && (aLen >= 2) && ((*aStrPtr)[aLen - 2] == L'?'))
					{
						*aStrPtr = aStrPtr->substr(0, aLen - 2);
						break;
					}
				}
				else
				{
					if (c == L'"')
					{
						inQuote = !inQuote;
						if (theElement->mType==XMLElement::TYPE_NONE || theElement->mType==XMLElement::TYPE_ELEMENT)
							processChar = true;

						if (!inQuote)
							gotEndQuote = true;
					}
					else if (!inQuote)
					{
						if (c == L'<')
						{
							if (theElement->mType == XMLElement::TYPE_ELEMENT)
							{
								//TODO: Fix buffered text.  Not sure what I meant by that.

								//OLD: mBufferedText = c + mBufferedText;

								PutChar(c);	// [1051] 1.30 是 mBufferedText.push_back(c)；原版经虚表 PutChar（+1Ch，5A2559）
								break;
							}

							if (theElement->mType == XMLElement::TYPE_NONE)
							{
								theElement->mType = XMLElement::TYPE_START;
							}
							else
							{
								Fail(_S("Unexpected '<'"));
								return false;
							}
						}
						else if (c == L'>')
						{
							if (theElement->mType == XMLElement::TYPE_START)
							{
								bool insertEnd = false;

								if (aAttributeKey == L"/")
								{
									// We will get this if we have a space before the />, so we can ignore it
									//  and go about our business now
									insertEnd = true;
								}
								else
								{
									// Probably isn't committed yet
									if (aAttributeKey.length() > 0)
									{
//										theElement->mAttributes[aLastAttributeKey] = aAttributeValue;

										// [1051] 1.30 先把 aAttributeKey／aAttributeValue 就地解码再加属性。原版不改它们：5A25C2 aLastAttributeKey 存解码后的键、
										//        5A25F6 aLastAttributeKeyEncoded 存原文，5A2664 加解码后的属性、5A2761 用原文加 Encoded 属性，再清空两个字符串（5A27BE、5A27CB）
										aLastAttributeKey = XMLDecodeString(aAttributeKey);
										aLastAttributeKeyEncoded = aAttributeKey;
										AddAttribute(theElement, WStringToSexyString(XMLDecodeString(aAttributeKey)), WStringToSexyString(XMLDecodeString(aAttributeValue)));
										AddAttributeEncoded(theElement, WStringToSexyString(aAttributeKey), WStringToSexyString(aAttributeValue));

										aAttributeKey = L"";
										aAttributeValue = L"";
									}

									if (aLastAttributeKey.length() > 0)
									{
										SexyString aVal = theElement->mAttributes[WStringToSexyString(aLastAttributeKey)];

										int aLen = aVal.length();

										if ((aLen > 0) && (aVal[aLen-1] == '/'))
										{
											// Its an empty element, fake start and end segments
//											theElement->mAttributes[aLastAttributeKey] = aVal.substr(0, aLen - 1);

											AddAttribute(theElement, WStringToSexyString(aLastAttributeKey), XMLDecodeString(aVal.substr(0, aLen - 1)));

											insertEnd = true;
										}

										// [1051] 原版多的一段（5A2912～5A29D8）：同样检查 Encoded 那份的值是不是以 '/' 结尾，是就去掉 '/' 重新加一次（不解码）
										aVal = theElement->mAttributesEncoded[WStringToSexyString(aLastAttributeKeyEncoded)];

										aLen = aVal.length();

										if ((aLen > 0) && (aVal[aLen-1] == '/'))
										{
											AddAttributeEncoded(theElement, WStringToSexyString(aLastAttributeKeyEncoded), aVal.substr(0, aLen - 1));

											insertEnd = true;
										}
									}
									else
									{
										int aLen = theElement->mValue.length();

										if ((aLen > 0) && (theElement->mValue[aLen-1] == '/'))
										{
											// Its an empty element, fake start and end segments
											theElement->mValue = theElement->mValue.substr(0, aLen - 1);
											insertEnd = true;
										}
									}
								}

								// Do we want to fake an ending section?
								if (insertEnd)
								{
									SexyString anAddString = _S("</") + theElement->mValue + _S(">");

									// [1051] 1.30 是自己把缓冲区加长、倒着写进 anAddString；原版转成宽字符串（5A2A89 call StringToWString）再经虚表 PutString（+20h，5A2AA0）
									PutString(StringToWString(anAddString));

									// clear out aAttributeKey, since it contains "/" as its value and will insert
									// it into the element's attribute map.
									aAttributeKey = L"";

									//OLD: mBufferedText = "</" + theElement->mValue + ">" + mBufferedText;
								}

								if (mSection.length() != 0)
									mSection += _S("/");

								mSection += theElement->mValue;

								break;
							}
							else if (theElement->mType == XMLElement::TYPE_END)
							{
								int aLastSlash = mSection.rfind(_S('/'));
								if ((aLastSlash == -1) && (mSection.length() == 0))
								{
									Fail(_S("Unexpected End"));
									return false;
								}

								SexyString aLastSectionName = mSection.substr(aLastSlash + 1);

								if (aLastSectionName != theElement->mValue)
								{
									Fail(_S("End '") + theElement->mValue + _S("' Doesn't Match Start '") + aLastSectionName + _S("'"));
									return false;
								}

								if (aLastSlash == -1)
									mSection.erase(mSection.begin(), mSection.end());
								else
									mSection.erase(mSection.begin() + aLastSlash, mSection.end());

								break;
							}
							else
							{
								Fail(_S("Unexpected '>'"));
								return false;
							}
						}
						else if ((c == L'/') && (theElement->mType == XMLElement::TYPE_START) && (theElement->mValue == _S("")))
						{
							theElement->mType = XMLElement::TYPE_END;
						}
						else if ((c == L'?') && (theElement->mType == XMLElement::TYPE_START) && (theElement->mValue == _S("")))
						{
							theElement->mType = XMLElement::TYPE_INSTRUCTION;
						}
						else if (::iswspace(c))	// [1051] 1.30 是 ::isspace((uchar) c)；原版 5A2225 call iswspace（引数是整个宽字符）
						{
							if (theElement->mValue != _S(""))
								hasSpace = true;

							// It's a comment!
							if ((theElement->mType == XMLElement::TYPE_START) && (theElement->mValue == _S("!--")))
								theElement->mType = XMLElement::TYPE_COMMENT;
						}
						else if (c > 32)
						{
							processChar = true;
						}
						else
						{
							Fail(_S("Illegal Character"));
							return false;
						}
					}
					else
					{
						processChar = true;
					}

					if (processChar)
					{
						if (theElement->mType == XMLElement::TYPE_NONE)
							theElement->mType = XMLElement::TYPE_ELEMENT;

						if (theElement->mType == XMLElement::TYPE_START)
						{
							if (hasSpace)
							{
								if ((!doingAttribute) || ((!AttributeVal) && (c != _S('='))) ||
									((AttributeVal) && ((aAttributeValue.length() > 0) || gotEndQuote)))
								{
									if (doingAttribute)
									{
//										theElement->mAttributes[aAttributeKey] = aAttributeValue;

										// [1051] 1.30 先就地解码、加属性、清空两个字符串，再 aLastAttributeKey = aAttributeKey（等于清空）。
										//        原版：5A2361 加解码后的属性、5A245A 用原文加 Encoded 属性，再把四个宽字符串都设成 L""（5A24BB～5A24E2）
										AddAttribute(theElement, WStringToSexyString(XMLDecodeString(aAttributeKey)), WStringToSexyString(XMLDecodeString(aAttributeValue)));
										AddAttributeEncoded(theElement, WStringToSexyString(aAttributeKey), WStringToSexyString(aAttributeValue));

										aAttributeKey = L"";
										aAttributeValue = L"";
										aLastAttributeKey = L"";
										aLastAttributeKeyEncoded = L"";
									}
									else
									{
										doingAttribute = true;
									}

									AttributeVal = false;
								}

								hasSpace = false;
							}

							std::wstring* aStrPtr = NULL;

							if (!doingAttribute)
							{
								theElement->mValue += (SexyChar)c;
							}
							else
							{
								if (c == L'=')
								{
									AttributeVal = true;
									gotEndQuote = false;
								}
								else
								{
									if (!AttributeVal)
										aStrPtr = &aAttributeKey;
									else
										aStrPtr = &aAttributeValue;
								}
							}

							if (aStrPtr != NULL)
							{
								*aStrPtr += c;
							}
						}
						else
						{
							if (hasSpace)
							{
								theElement->mValue += _S(" ");
								hasSpace = false;
							}

							theElement->mValue += (SexyChar)c;
						}
					}
				}
			}
			else
			{
				if (theElement->mType != XMLElement::TYPE_NONE)
					Fail(_S("Unexpected End of File"));

				return false;
			}
		}

		if (aAttributeKey.length() > 0)
		{
//			theElement->mAttributes[aAttributeKey] = aAttributeValue;

			// [1051] 原版这里先加解码后的属性（5A2CD7），第二次用原文调用的也是 AddAttribute（5A2DD0 call 5A19D0），不是 AddAttributeEncoded；照原版。
			//        走到这里时 aAttributeKey 一定是空的（属性只在 TYPE_START 里累积，遇到 '>' 时已经加过并清空），所以这两次调用不会执行
			AddAttribute(theElement, WStringToSexyString(XMLDecodeString(aAttributeKey)), WStringToSexyString(XMLDecodeString(aAttributeValue)));
			AddAttribute(theElement, WStringToSexyString(aAttributeKey), WStringToSexyString(aAttributeValue));
		}

		// [1051] 原版解码前先把原文存进 mValueEncoded（5A2E37）
		theElement->mValueEncoded = theElement->mValue;
		theElement->mValue = XMLDecodeString(theElement->mValue);

		// Ignore comments
		if ((theElement->mType != XMLElement::TYPE_COMMENT) || mAllowComments)
			return true;
	}
}

//0x5A3560
bool XMLParser::HasFailed()
{
	return mHasFailed;
}

//0x5A3570
SexyString XMLParser::GetErrorText()
{
	return mErrorText;
}

//0x5A35A0
int XMLParser::GetCurrentLineNum()
{
	return mLineNum;
}

//0x5A35B0
std::string XMLParser::GetFileName()
{
	return mFileName;
}

// [1051] 上游（和公开的 1.30 相同）定义在 OpenFile 与 SetStringSource(const std::string&) 之间；1051 的 5A35E0 排在 GetFileName（5A35B0）之后、
//        下一个档 SexyMatrix 的 LoadIdentity（5A3600）之前（OpenFile 5A1C80 后面直接是 NextElement 5A1D60）。整体最佳化照定义的先后排函数。
//0x5A35E0
void XMLParser::SetStringSource(const std::wstring& theString)
{
	// [1051] 1.30 在这里自己把字符串倒着放进缓冲区；原版 Init 之后交给基类（5A35EF call 5BB7F0）
	Init();
	EncodingParser::SetStringSource(theString);
}
