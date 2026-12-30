#include "ImageFont.h"
#include "Graphics.h"
#include "Image.h"
#include "SexyAppBase.h"
#include "MemoryImage.h"
#include "DDImage.h"
#include "..\SexyAppFramework\AutoCrit.h"
#include "SexyCache.h"

using namespace Sexy;

////

// DataElement、SingleDataElement、ListDataElement 的成员函数在 DescParser.cpp（上游与公开的 1.30 放在这里；1051 与测试版都编在 MiscBuild）

///

CharData::CharData()
{
	mWidth = 0;
	mOrder = 0;

	//for (ulong i = 0; i < 256; i++)
	//	mKerningOffsets[i] = 0;
}

FontLayer::FontLayer(FontData* theFontData)
{
	mFontData = theFontData;
	mDrawMode = -1;
	mSpacing = 0;
	mPointSize = 0;
	mAscent = 0;
	mAscentPadding = 0;
	mMinPointSize = -1;
	mMaxPointSize = -1;
	mHeight = 0;
	mDefaultHeight = 0;
	mColorMult = Color::White;
	mColorAdd = Color(0, 0, 0, 0);
	mLineSpacingOffset = 0;
	mBaseOrder = 0;
	mUseAlphaCorrection = true;  // [1051] 上游没有这一句（成员没有初始化）。原版 5890C3 mov byte ptr [esi+0D4h],1，在 mBaseOrder（5890BD）之后
}

// [1051] 原版 589100：按成员次序逐个复制——mExtendedInfo（59B6E0）、mLayerName（589154 403E20）、两个标签向量、
//        mCharDataMap（59B8E0）、两个颜色、mImage（59A890）；+84h 的 mImageFileName 只建成空字符串（5891C8～5891D8），不复制；
//        上游的初始化列缺 mExtendedInfo、mLayerName，函数体里另有逐个 insert 的循环（原版没有）
//0x589100
FontLayer::FontLayer(const FontLayer& theFontLayer) :
	mFontData(theFontLayer.mFontData),
	mExtendedInfo(theFontLayer.mExtendedInfo),
	mLayerName(theFontLayer.mLayerName),
	mRequiredTags(theFontLayer.mRequiredTags),
	mExcludedTags(theFontLayer.mExcludedTags),
	mImage(theFontLayer.mImage),
	mDrawMode(theFontLayer.mDrawMode),
	mOffset(theFontLayer.mOffset),
	mSpacing(theFontLayer.mSpacing),
	mMinPointSize(theFontLayer.mMinPointSize),
	mMaxPointSize(theFontLayer.mMaxPointSize),
	mPointSize(theFontLayer.mPointSize),
	mAscent(theFontLayer.mAscent),
	mAscentPadding(theFontLayer.mAscentPadding),
	mHeight(theFontLayer.mHeight),
	mDefaultHeight(theFontLayer.mDefaultHeight),
	mColorMult(theFontLayer.mColorMult),
	mColorAdd(theFontLayer.mColorAdd),
	mLineSpacingOffset(theFontLayer.mLineSpacingOffset),
	mBaseOrder(theFontLayer.mBaseOrder),
	mUseAlphaCorrection(theFontLayer.mUseAlphaCorrection),  // [1051] 上游没有这一项（成员没有初始化）。原版 58927A mov al,[edi+0D4h] / 589280 mov [esi+0D4h],al，在 mBaseOrder（58926E）之后
	mCharDataMap(theFontLayer.mCharDataMap)
{
	//ulong i;
	//
	//for (i = 0; i < 256; i++)
	//	mCharData[i] = theFontLayer.mCharData[i];
}

// [1051] 原版 5892A0：找到就直接返回（5892FA～589314）；找不到才在一个完整表达式里建 CharData 临时对象（58931D）、
//        建 pair（58936C 复制其中的 map）、insert（589391），返回结果迭代器指向的 second（5893B1～5893B8），
//        两个临时对象在之后解构（5893C3、5893D7）
//0x5892A0
CharData* FontLayer::GetCharData(SexyChar theChar)
{
	CharDataMap::iterator anItr = mCharDataMap.find(theChar);
	if (anItr != mCharDataMap.end())
		return &anItr->second;

	return &mCharDataMap.insert(CharDataMap::value_type(theChar, CharData())).first->second;
}

FontData::FontData()
{
	mInitialized = false;

	mApp = NULL;
	mRefCount = 0;
	mDefaultPointSize = 0;

	//for (ulong i = 0; i < 256; i++)
	//	mCharMap[i] = (uchar) i;
}

FontData::~FontData()
{
	DataElementMap::iterator anItr = mDefineMap.begin();
	while (anItr != mDefineMap.end())
	{
		std::string aDefineName = anItr->first;
		DataElement* aDataElement = anItr->second;

		delete aDataElement;
		++anItr;
	}
}

void FontData::Ref()
{
	mRefCount++;
}

void FontData::DeRef()
{
	if (--mRefCount == 0)
	{
		delete this;
	}
}

// [1051] 原版 589760：开头没有 mApp 的检查（直接 5897B3 拼 mFontErrorHeader + theError）；
//        结尾不是 mApp->Popup，而是 5898DB～5898E5 直接 MessageBoxA(NULL, 文字, "ERROR", 0)
//0x589760
bool FontData::Error(const std::string& theError)
{
	std::string anErrorString = mFontErrorHeader + theError;

	if (mCurrentLine.length() > 0)
	{
		anErrorString += " on Line " + StrFormat("%d:\r\n\r\n", mCurrentLineNum) + WStringToString(mCurrentLine);	// [1051] 原版的 mCurrentLine 是宽字符串（上游是 std::string）：5897D8 先用 WStringToString（5AFBB0）转成窄字符串
	}

	MessageBoxA(NULL, anErrorString.c_str(), "ERROR", MB_OK);

	return false;
}

bool FontData::DataToLayer(DataElement* theSource, FontLayer** theFontLayer)
{
	*theFontLayer = NULL;

	if (theSource->mIsList)
		return false;

	std::string aLayerName = StringToUpper(((SingleDataElement*)theSource)->mString);

	FontLayerMap::iterator anItr = mFontLayerMap.find(aLayerName);
	if (anItr == mFontLayerMap.end())
	{
		Error("Undefined Layer");
		return false;
	}

	*theFontLayer = anItr->second;

	return true;
}

bool FontData::GetColorFromDataElement(DataElement* theElement, Color& theColor)
{
	if (theElement->mIsList)
	{
		DoubleVector aFactorVector;
		if (!DataToDoubleVector(theElement, &aFactorVector) && (aFactorVector.size() == 4))
			return false;

		theColor = Color(
			(int)(aFactorVector[0] * 255),
			(int)(aFactorVector[1] * 255),
			(int)(aFactorVector[2] * 255),
			(int)(aFactorVector[3] * 255));

		return true;
	}

	int aColor = 0;
	if (!StringToInt(((SingleDataElement*)theElement)->mString, &aColor))
		return false;

	theColor = aColor;
	return true;
}


// 【会改变行为】这个函数照原版 589C60（11,257 字节）的机器码写。和上游不同的地方：
//        1. CreateHorzSpanRectList：数字转字符串用 std::string 与 StrFormat（58A1CD、58A263、58A2F1、58A383），
//           上游用 char aStr[256] 与 sprintf；结果相同；
//        2. 四处直接用窄字符串的字节取字符；上游先用 UTF8StringToWString 转成宽字符再取
//           （1051 没有 UTF8StringToWString 这个函数）；
//        3. CreateLayer、CreateLayerFrom 多设 mLayerName 与 mBaseOrder；
//        4. LayerSetImage：路径用 GetPathFrom(SexyStringToString(...), GetFileDir(mSourceFile))；取图前后暂时把
//           gSexyAppBase->mWriteToSexyCache 设成 false；记下 aLayer->mImageFileName；新图在 Palletize() 之后
//           调用 ((DDImage*)anImage)->WriteToCache(GetFullPath(aFileName), "GetImage")；
//        5. kerning 用 insert（已有的键不覆盖；1051 调用 59B600）；上游用 mKerningOffsets[...] = ...（已有的键会被覆盖）。
 
bool FontData::HandleCommand(const ListDataElement& theParams)
{
	std::string aCmd = ((SingleDataElement*)theParams.mElementVector[0])->mString;

	bool invalidNumParams = false;
	bool invalidParamFormat = false;
	bool literalError = false;
	bool sizeMismatch = false;

	if (stricmp(aCmd.c_str(), "Define") == 0)
	{
		if (theParams.mElementVector.size() == 3)
		{
			if (!theParams.mElementVector[1]->mIsList)
			{
				std::string aDefineName = StringToUpper(((SingleDataElement*)theParams.mElementVector[1])->mString);

				if (!IsImmediate(aDefineName))
				{
					DataElementMap::iterator anItr = mDefineMap.find(aDefineName);
					if (anItr != mDefineMap.end())
					{
						delete anItr->second;
						mDefineMap.erase(anItr);
					}

					if (theParams.mElementVector[2]->mIsList)
					{
						ListDataElement* aValues = new ListDataElement();
						if (!GetValues(((ListDataElement*)theParams.mElementVector[2]), aValues))
						{
							delete aValues;
							return false;
						}

						mDefineMap.insert(DataElementMap::value_type(aDefineName, aValues));
					}
					else
					{
						SingleDataElement* aDefParam = (SingleDataElement*)theParams.mElementVector[2];

						DataElement* aDerefVal = Dereference(aDefParam->mString);

						if (aDerefVal)
							mDefineMap.insert(DataElementMap::value_type(aDefineName, aDerefVal->Duplicate()));
						else
							mDefineMap.insert(DataElementMap::value_type(aDefineName, aDefParam->Duplicate()));
					}
				}
				else
					invalidParamFormat = true;
			}
			else
				invalidParamFormat = true;
		}
		else
			invalidNumParams = true;
	}
	else if (stricmp(aCmd.c_str(), "CreateHorzSpanRectList") == 0)
	{
		if (theParams.mElementVector.size() == 4)
		{
			IntVector aRectIntVector;
			IntVector aWidthsVector;

			if ((!theParams.mElementVector[1]->mIsList) &&
				(DataToIntVector(theParams.mElementVector[2], &aRectIntVector)) &&
				(aRectIntVector.size() == 4) &&
				(DataToIntVector(theParams.mElementVector[3], &aWidthsVector)))
			{
				std::string aDefineName = StringToUpper(((SingleDataElement*)theParams.mElementVector[1])->mString);

				int aXPos = 0;

				ListDataElement* aRectList = new ListDataElement();

				for (ulong aWidthNum = 0; aWidthNum < aWidthsVector.size(); aWidthNum++)
				{
					ListDataElement* aRectElement = new ListDataElement();
					aRectList->mElementVector.push_back(aRectElement);

					std::string aStr;

					aStr = StrFormat("%d", aRectIntVector[0] + aXPos);
					aRectElement->mElementVector.push_back(new SingleDataElement(aStr));

					aStr = StrFormat("%d", aRectIntVector[1]);
					aRectElement->mElementVector.push_back(new SingleDataElement(aStr));

					aStr = StrFormat("%d", aWidthsVector[aWidthNum]);
					aRectElement->mElementVector.push_back(new SingleDataElement(aStr));

					aStr = StrFormat("%d", aRectIntVector[3]);
					aRectElement->mElementVector.push_back(new SingleDataElement(aStr));

					aXPos += aWidthsVector[aWidthNum];
				}

				DataElementMap::iterator anItr = mDefineMap.find(aDefineName);
				if (anItr != mDefineMap.end())
				{
					delete anItr->second;
					mDefineMap.erase(anItr);
				}

				mDefineMap.insert(DataElementMap::value_type(aDefineName, aRectList));
			}
			else
				invalidParamFormat = true;
		}
		else
			invalidNumParams = true;
	}
	else if (stricmp(aCmd.c_str(), "SetDefaultPointSize") == 0)
	{
		if (theParams.mElementVector.size() == 2)
		{
			int aPointSize;

			if ((!theParams.mElementVector[1]->mIsList) &&
				(StringToInt(((SingleDataElement*)theParams.mElementVector[1])->mString, &aPointSize)))
			{
				mDefaultPointSize = aPointSize;
			}
			else
				invalidParamFormat = true;
		}
		else
			invalidNumParams = true;
	}
	else if (stricmp(aCmd.c_str(), "SetCharMap") == 0)
	{
		if (theParams.mElementVector.size() == 3)
		{
			StringVector aFromVector;
			StringVector aToVector;

			if ((DataToStringVector(theParams.mElementVector[1], &aFromVector)) &&
				(DataToStringVector(theParams.mElementVector[2], &aToVector)))
			{
				if (aFromVector.size() == aToVector.size())
				{
					for (ulong aMapIdx = 0; aMapIdx < aFromVector.size(); aMapIdx++)
					{
						if ((aFromVector[aMapIdx].length() == 1) && (aToVector[aMapIdx].length() == 1))
						{
							//mCharMap[(uchar) aFromVector[aMapIdx][0]] = (uchar) aToVector[aMapIdx][0];
							mCharMap.insert(CharMap::value_type(aFromVector[aMapIdx][0], aToVector[aMapIdx][0]));
						}
						else
							invalidParamFormat = true;
					}
				}
				else
					sizeMismatch = true;
			}
			else
				invalidParamFormat = true;
		}
		else
			invalidNumParams = true;
	}
	else if (stricmp(aCmd.c_str(), "CreateLayer") == 0)
	{
		if (theParams.mElementVector.size() == 2)
		{
			if (!theParams.mElementVector[1]->mIsList)
			{
				std::string aLayerName = StringToUpper(((SingleDataElement*)theParams.mElementVector[1])->mString);

				mFontLayerList.push_back(FontLayer(this));
				FontLayer* aFontLayer = &mFontLayerList.back();
				aFontLayer->mLayerName = aLayerName;
				aFontLayer->mBaseOrder = mFontLayerList.size() - 1;

				if (!mFontLayerMap.insert(FontLayerMap::value_type(aLayerName, aFontLayer)).second)
				{
					Error("Layer Already Exists");
				}
			}
			else
				invalidParamFormat = true;
		}
		else
			invalidNumParams = true;
	}
	else if (stricmp(aCmd.c_str(), "CreateLayerFrom") == 0)
	{
		if (theParams.mElementVector.size() == 3)
		{
			FontLayer* aSourceLayer;

			if ((!theParams.mElementVector[1]->mIsList) && (DataToLayer(theParams.mElementVector[2], &aSourceLayer)))
			{
				std::string aLayerName = StringToUpper(((SingleDataElement*)theParams.mElementVector[1])->mString);

				mFontLayerList.push_back(FontLayer(*aSourceLayer));
				FontLayer* aFontLayer = &mFontLayerList.back();
				aFontLayer->mLayerName = aLayerName;
				aFontLayer->mBaseOrder = mFontLayerList.size() - 1;

				if (!mFontLayerMap.insert(FontLayerMap::value_type(aLayerName, aFontLayer)).second)
				{
					Error("Layer Already Exists");
				}
			}
			else
				invalidParamFormat = true;
		}
		else
			invalidNumParams = true;
	}
	else if (stricmp(aCmd.c_str(), "LayerRequireTags") == 0)
	{
		if (theParams.mElementVector.size() == 3)
		{
			FontLayer* aLayer;
			StringVector aStringVector;

			if ((DataToLayer(theParams.mElementVector[1], &aLayer)) &&
				(DataToStringVector(theParams.mElementVector[2], &aStringVector)))
			{
				for (ulong i = 0; i < aStringVector.size(); i++)
					aLayer->mRequiredTags.push_back(StringToUpper(aStringVector[i]));
			}
			else
				invalidParamFormat = true;
		}
		else
			invalidNumParams = true;
	}
	else if (stricmp(aCmd.c_str(), "LayerExcludeTags") == 0)
	{
		if (theParams.mElementVector.size() == 3)
		{
			FontLayer* aLayer;
			StringVector aStringVector;

			if ((DataToLayer(theParams.mElementVector[1], &aLayer)) &&
				(DataToStringVector(theParams.mElementVector[2], &aStringVector)))
			{
				for (ulong i = 0; i < aStringVector.size(); i++)
					aLayer->mExcludedTags.push_back(StringToUpper(aStringVector[i]));
			}
			else
				invalidParamFormat = true;
		}
		else
			invalidNumParams = true;
	}
	else if (stricmp(aCmd.c_str(), "LayerPointRange") == 0)
	{
		if (theParams.mElementVector.size() == 4)
		{
			FontLayer* aLayer;
			if ((DataToLayer(theParams.mElementVector[1], &aLayer)) &&
				(!theParams.mElementVector[2]->mIsList) &&
				(!theParams.mElementVector[3]->mIsList))
			{
				int aMinPointSize;
				int aMaxPointSize;

				if ((StringToInt(((SingleDataElement*)theParams.mElementVector[2])->mString, &aMinPointSize)) &&
					(StringToInt(((SingleDataElement*)theParams.mElementVector[3])->mString, &aMaxPointSize)))
				{
					aLayer->mMinPointSize = aMinPointSize;
					aLayer->mMaxPointSize = aMaxPointSize;
				}
				else
					invalidParamFormat = true;
			}
			else
				invalidParamFormat = true;
		}
		else
			invalidNumParams = true;
	}
	else if (stricmp(aCmd.c_str(), "LayerSetPointSize") == 0)
	{
		if (theParams.mElementVector.size() == 3)
		{
			FontLayer* aLayer;
			if ((DataToLayer(theParams.mElementVector[1], &aLayer)) &&
				(!theParams.mElementVector[2]->mIsList))
			{
				int aPointSize;
				if (StringToInt(((SingleDataElement*)theParams.mElementVector[2])->mString, &aPointSize))
				{
					aLayer->mPointSize = aPointSize;
				}
				else
					invalidParamFormat = true;
			}
			else
				invalidParamFormat = true;
		}
		else
			invalidNumParams = true;
	}
	else if (stricmp(aCmd.c_str(), "LayerSetHeight") == 0)
	{
		if (theParams.mElementVector.size() == 3)
		{
			FontLayer* aLayer;
			if ((DataToLayer(theParams.mElementVector[1], &aLayer)) &&
				(!theParams.mElementVector[2]->mIsList))
			{
				int aHeight;
				if (StringToInt(((SingleDataElement*)theParams.mElementVector[2])->mString, &aHeight))
				{
					aLayer->mHeight = aHeight;
				}
				else
					invalidParamFormat = true;
			}
			else
				invalidParamFormat = true;
		}
		else
			invalidNumParams = true;
	}
	else if (stricmp(aCmd.c_str(), "LayerSetImage") == 0)
	{
		if (theParams.mElementVector.size() == 3)
		{
			FontLayer* aLayer;
			std::string aFileNameString;

			if ((DataToLayer(theParams.mElementVector[1], &aLayer)) &&
				(DataToString(theParams.mElementVector[2], &aFileNameString)))
			{
				std::string aFileName = GetPathFrom(SexyStringToString(aFileNameString), GetFileDir(mSourceFile));

				bool isNew;
				bool aWriteToSexyCache = gSexyAppBase->mWriteToSexyCache;
				gSexyAppBase->mWriteToSexyCache = false;
				SharedImageRef anImage = mApp->GetSharedImage(aFileName, "", &isNew);
				aLayer->mImageFileName = aFileName;
				gSexyAppBase->mWriteToSexyCache = aWriteToSexyCache;

				if ((Image*)anImage != NULL)
				{
					if (isNew)
					{
						anImage->Palletize();
						((DDImage*)anImage)->WriteToCache(GetFullPath(aFileName), "GetImage");
					}
					aLayer->mImage = anImage;
				}
				else
				{
					Error("Failed to Load Image");
					return false;
				}
			}
			else
				invalidParamFormat = true;
		}
		else
			invalidNumParams = true;
	}
	else if (stricmp(aCmd.c_str(), "LayerSetDrawMode") == 0)
	{
		if (theParams.mElementVector.size() == 3)
		{
			FontLayer* aLayer;
			if ((DataToLayer(theParams.mElementVector[1], &aLayer)) && (!theParams.mElementVector[2]->mIsList))
			{
				int anDrawMode;
				if ((StringToInt(((SingleDataElement*)theParams.mElementVector[2])->mString, &anDrawMode)) &&
					(anDrawMode >= 0) && (anDrawMode <= 1))
				{
					aLayer->mDrawMode = anDrawMode;
				}
				else
					invalidParamFormat = true;
			}
			else
				invalidParamFormat = true;
		}
		else
			invalidNumParams = true;
	}
	else if (stricmp(aCmd.c_str(), "LayerSetColorMult") == 0)
	{
		if (theParams.mElementVector.size() == 3)
		{
			FontLayer* aLayer;
			if (DataToLayer(theParams.mElementVector[1], &aLayer))
			{
				if (!GetColorFromDataElement(theParams.mElementVector[2], aLayer->mColorMult))
					invalidParamFormat = true;
			}
			else
				invalidParamFormat = true;
		}
		else
			invalidNumParams = true;
	}
	else if (stricmp(aCmd.c_str(), "LayerSetColorAdd") == 0)
	{
		if (theParams.mElementVector.size() == 3)
		{
			FontLayer* aLayer;
			if (DataToLayer(theParams.mElementVector[1], &aLayer))
			{
				if (!GetColorFromDataElement(theParams.mElementVector[2], aLayer->mColorAdd))
					invalidParamFormat = true;
			}
			else
				invalidParamFormat = true;
		}
		else
			invalidNumParams = true;
	}
	else if (stricmp(aCmd.c_str(), "LayerSetAscent") == 0)
	{
		if (theParams.mElementVector.size() == 3)
		{
			FontLayer* aLayer;
			if ((DataToLayer(theParams.mElementVector[1], &aLayer)) &&
				(!theParams.mElementVector[2]->mIsList))
			{
				int anAscent;
				if (StringToInt(((SingleDataElement*)theParams.mElementVector[2])->mString, &anAscent))
				{
					aLayer->mAscent = anAscent;
				}
				else
					invalidParamFormat = true;
			}
			else
				invalidParamFormat = true;
		}
		else
			invalidNumParams = true;
	}
	else if (stricmp(aCmd.c_str(), "LayerSetAscentPadding") == 0)
	{
		if (theParams.mElementVector.size() == 3)
		{
			FontLayer* aLayer;
			if ((DataToLayer(theParams.mElementVector[1], &aLayer)) &&
				(!theParams.mElementVector[2]->mIsList))
			{
				int anAscent;
				if (StringToInt(((SingleDataElement*)theParams.mElementVector[2])->mString, &anAscent))
				{
					aLayer->mAscentPadding = anAscent;
				}
				else
					invalidParamFormat = true;
			}
			else
				invalidParamFormat = true;
		}
		else
			invalidNumParams = true;
	}
	else if (stricmp(aCmd.c_str(), "LayerSetLineSpacingOffset") == 0)
	{
		if (theParams.mElementVector.size() == 3)
		{
			FontLayer* aLayer;
			if ((DataToLayer(theParams.mElementVector[1], &aLayer)) &&
				(!theParams.mElementVector[2]->mIsList))
			{
				int anAscent;
				if (StringToInt(((SingleDataElement*)theParams.mElementVector[2])->mString, &anAscent))
				{
					aLayer->mLineSpacingOffset = anAscent;
				}
				else
					invalidParamFormat = true;
			}
			else
				invalidParamFormat = true;
		}
		else
			invalidNumParams = true;
	}
	else if (stricmp(aCmd.c_str(), "LayerSetOffset") == 0)
	{
		if (theParams.mElementVector.size() == 3)
		{
			FontLayer* aLayer;
			IntVector anOffset;

			if ((DataToLayer(theParams.mElementVector[1], &aLayer)) && (DataToIntVector(theParams.mElementVector[2], &anOffset)) && (anOffset.size() == 2))
			{
				aLayer->mOffset.mX = anOffset[0];
				aLayer->mOffset.mY = anOffset[1];
			}
			else
				invalidParamFormat = true;
		}
		else
			invalidNumParams = true;
	}
	else if (stricmp(aCmd.c_str(), "LayerSetCharWidths") == 0)
	{
		if (theParams.mElementVector.size() == 4)
		{
			FontLayer* aLayer;
			StringVector aCharsVector;
			IntVector aCharWidthsVector;

			if ((DataToLayer(theParams.mElementVector[1], &aLayer)) &&
				(DataToStringVector(theParams.mElementVector[2], &aCharsVector)) &&
				(DataToIntVector(theParams.mElementVector[3], &aCharWidthsVector)))
			{
				if (aCharsVector.size() == aCharWidthsVector.size())
				{
					for (ulong i = 0; i < aCharsVector.size(); i++)
					{
						if (aCharsVector[i].length() == 1)
						{
							//aLayer->mCharData[(uchar) aCharsVector[i][0]].mWidth = aCharWidthsVector[i];
							aLayer->GetCharData(aCharsVector[i][0])->mWidth = aCharWidthsVector[i];
						}
						else
							invalidParamFormat = true;
					}
				}
				else
					sizeMismatch = true;
			}
			else
				invalidParamFormat = true;
		}
		else
			invalidNumParams = true;
	}
	else if (stricmp(aCmd.c_str(), "LayerSetSpacing") == 0)
	{
		if (theParams.mElementVector.size() == 3)
		{
			FontLayer* aLayer;
			IntVector anOffset;

			if ((DataToLayer(theParams.mElementVector[1], &aLayer)) &&
				(!theParams.mElementVector[2]->mIsList))
			{
				int aSpacing;

				if (StringToInt(((SingleDataElement*)theParams.mElementVector[2])->mString, &aSpacing))
				{
					aLayer->mSpacing = aSpacing;
				}
				else
					invalidParamFormat = true;
			}
			else
				invalidParamFormat = true;
		}
		else
			invalidNumParams = true;
	}
	else if (stricmp(aCmd.c_str(), "LayerSetImageMap") == 0)
	{
		if (theParams.mElementVector.size() == 4)
		{
			FontLayer* aLayer;
			StringVector aCharsVector;
			ListDataElement aRectList;

			if ((DataToLayer(theParams.mElementVector[1], &aLayer)) &&
				(DataToStringVector(theParams.mElementVector[2], &aCharsVector)) &&
				(DataToList(theParams.mElementVector[3], &aRectList)))
			{
				if (aCharsVector.size() == aRectList.mElementVector.size())
				{
					if ((Image*)aLayer->mImage != NULL)
					{
						int anImageWidth = aLayer->mImage->GetWidth();
						int anImageHeight = aLayer->mImage->GetHeight();

						for (ulong i = 0; i < aCharsVector.size(); i++)
						{
							IntVector aRectElement;

							if ((aCharsVector[i].length() == 1) &&
								(DataToIntVector(aRectList.mElementVector[i], &aRectElement)) &&
								(aRectElement.size() == 4))

							{
								Rect aRect = Rect(aRectElement[0], aRectElement[1], aRectElement[2], aRectElement[3]);

								if ((aRect.mX < 0) || (aRect.mY < 0) ||
									(aRect.mX + aRect.mWidth > anImageWidth) || (aRect.mY + aRect.mHeight > anImageHeight))
								{
									Error("Image rectangle out of bounds");
									return false;
								}

								//aLayer->mCharData[(uchar) aCharsVector[i][0]].mImageRect = aRect;;									
								aLayer->GetCharData(aCharsVector[i][0])->mImageRect = aRect;
							}
							else
								invalidParamFormat = true;
						}

						aLayer->mDefaultHeight = 0;
						//for (int aCharNum = 0; aCharNum < 256; aCharNum++)
						//	if (aLayer->mCharData[aCharNum].mImageRect.mHeight + aLayer->mCharData[aCharNum].mOffset.mY > aLayer->mDefaultHeight)
						//		aLayer->mDefaultHeight = aLayer->mCharData[aCharNum].mImageRect.mHeight + aLayer->mCharData[aCharNum].mOffset.mY;
						for (CharDataMap::iterator anItr = aLayer->mCharDataMap.begin(); anItr != aLayer->mCharDataMap.end(); anItr++)
						{
							CharData& aCharData = anItr->second;
							if (aCharData.mImageRect.mHeight + aCharData.mOffset.mY > aLayer->mDefaultHeight)
							{
								aLayer->mDefaultHeight = aCharData.mImageRect.mHeight + aCharData.mOffset.mY;
							}
						}
					}
					else
					{
						Error("Layer image not set");
						return false;
					}
				}
				else
					sizeMismatch = true;
			}
			else
				invalidParamFormat = true;
		}
		else
			invalidNumParams = true;
	}
	else if (stricmp(aCmd.c_str(), "LayerSetCharOffsets") == 0)
	{
		if (theParams.mElementVector.size() == 4)
		{
			FontLayer* aLayer;
			StringVector aCharsVector;
			ListDataElement aRectList;

			if ((DataToLayer(theParams.mElementVector[1], &aLayer)) &&
				(DataToStringVector(theParams.mElementVector[2], &aCharsVector)) &&
				(DataToList(theParams.mElementVector[3], &aRectList)))
			{
				if (aCharsVector.size() == aRectList.mElementVector.size())
				{
					for (ulong i = 0; i < aCharsVector.size(); i++)
					{
						IntVector aRectElement;

						if ((aCharsVector[i].length() == 1) &&
							(DataToIntVector(aRectList.mElementVector[i], &aRectElement)) &&
							(aRectElement.size() == 2))
						{
							//aLayer->mCharData[(uchar) aCharsVector[i][0]].mOffset = Point(aRectElement[0], aRectElement[1]);
							aLayer->GetCharData(aCharsVector[i][0])->mOffset = Point(aRectElement[0], aRectElement[1]);
						}
						else
							invalidParamFormat = true;
					}
				}
				else
					sizeMismatch = true;
			}
			else
				invalidParamFormat = true;
		}
		else
			invalidNumParams = true;
	}
	else if (stricmp(aCmd.c_str(), "LayerSetKerningPairs") == 0)
	{
		if (theParams.mElementVector.size() == 4)
		{
			FontLayer* aLayer;
			StringVector aPairsVector;
			IntVector anOffsetsVector;

			if ((DataToLayer(theParams.mElementVector[1], &aLayer)) &&
				(DataToStringVector(theParams.mElementVector[2], &aPairsVector)) &&
				(DataToIntVector(theParams.mElementVector[3], &anOffsetsVector)))
			{
				if (aPairsVector.size() == anOffsetsVector.size())
				{
					for (ulong i = 0; i < aPairsVector.size(); i++)
					{
						if (aPairsVector[i].length() == 2)
						{
							//aLayer->mCharData[(uchar) aPairsVector[i][0]].mKerningOffsets[(uchar) aPairsVector[i][1]] = anOffsetsVector[i];
							CharData* aCharData = aLayer->GetCharData(aPairsVector[i][0]);
							aCharData->mKerningOffsets.insert(CharIntMap::value_type(aPairsVector[i][1], anOffsetsVector[i]));
						}
						else
							invalidParamFormat = true;
					}
				}
				else
					sizeMismatch = true;
			}
			else
				invalidParamFormat = true;
		}
		else
			invalidNumParams = true;
	}
	else if (stricmp(aCmd.c_str(), "LayerSetBaseOrder") == 0)
	{
		if (theParams.mElementVector.size() == 3)
		{
			FontLayer* aLayer;
			if ((DataToLayer(theParams.mElementVector[1], &aLayer)) &&
				(!theParams.mElementVector[2]->mIsList))
			{
				int aBaseOrder;
				if (StringToInt(((SingleDataElement*)theParams.mElementVector[2])->mString, &aBaseOrder))
				{
					aLayer->mBaseOrder = aBaseOrder;
				}
				else
					invalidParamFormat = true;
			}
			else
				invalidParamFormat = true;
		}
		else
			invalidNumParams = true;
	}
	else if (stricmp(aCmd.c_str(), "LayerSetCharOrders") == 0)
	{
		if (theParams.mElementVector.size() == 4)
		{
			FontLayer* aLayer;
			StringVector aCharsVector;
			IntVector aCharOrdersVector;

			if ((DataToLayer(theParams.mElementVector[1], &aLayer)) &&
				(DataToStringVector(theParams.mElementVector[2], &aCharsVector)) &&
				(DataToIntVector(theParams.mElementVector[3], &aCharOrdersVector)))
			{
				if (aCharsVector.size() == aCharOrdersVector.size())
				{
					for (ulong i = 0; i < aCharsVector.size(); i++)
					{
						if (aCharsVector[i].length() == 1)
						{
							//aLayer->mCharData[(uchar) aCharsVector[i][0]].mOrder = aCharOrdersVector[i];
							aLayer->GetCharData(aCharsVector[i][0])->mOrder = aCharOrdersVector[i];
						}
						else
							invalidParamFormat = true;
					}
				}
				else
					sizeMismatch = true;
			}
			else
				invalidParamFormat = true;
		}
		else
			invalidNumParams = true;
	}
	else if (stricmp(aCmd.c_str(), "LayerSetExInfo") == 0)	// [1051] 原版 58C4CC～58C6A6。上游是空的 {}（不管参数直接略过），公开的 1.30 没有这个命令
	{
		// 【会改变行为】（照 1051 的机器码还原）：
		//        字型描述档的 LayerSetExInfo <层> <键的列表> <值的列表>：1051 把成对的键值放进那一层的 mExtendedInfo（insert，同一个键已经有就不覆盖）；
		//        参数个数不对、层或列表读不出来、两个列表长度不同时报错（字型载入失败），上游不会。这份源码里除了 FontLayer 的复制构造函数
		//        没有人读 mExtendedInfo；1051 的 main.pak 里 20 个字型描述档都没有用这个命令。
		//        原版的呼叫次序：541940 个数＝4、589930 DataToLayer、5B98F0 DataToStringVector 两次、51AE30 size 两次相比、
		//        回圈里 51AE60 两次取 [i]、59BF90 pair、59B770 insert、4452E0 ~pair；回圈变量是无符号（58C630 jb）
		if (theParams.mElementVector.size() == 4)
		{
			FontLayer* aLayer;
			StringVector aKeys;
			StringVector aValues;

			if ((DataToLayer(theParams.mElementVector[1], &aLayer)) &&
				(DataToStringVector(theParams.mElementVector[2], &aKeys)) &&
				(DataToStringVector(theParams.mElementVector[3], &aValues)))
			{
				if (aKeys.size() == aValues.size())
				{
					for (ulong i = 0; i < aKeys.size(); i++)
						aLayer->mExtendedInfo.insert(StringStringMap::value_type(aKeys[i], aValues[i]));
				}
				else
					sizeMismatch = true;
			}
			else
				invalidParamFormat = true;
		}
		else
			invalidNumParams = true;
	}
	else if (stricmp(aCmd.c_str(), "LayerSetAlphaCorrection") == 0)	// [1051] 原版 58C6AB～58C743（DescParser::DataToInt 5B9800 唯一的呼叫者 58C717）。上游没有这个命令（报 "Unknown Command"）
	{
		// 【会改变行为】（照原版改）：字型描述档有 LayerSetAlphaCorrection <层> <整数> 时，
		//        原版设定那一层的 mUseAlphaCorrection（0＝关，其他＝开；58C724～58C736）；上游与公开的 1.30 报 "Unknown Command"、那个字型载入失败。
		//        1051 的 main.pak 里 20 个字型描述档都没有用这个命令。照原版的命令链放在 LayerSetExInfo 之后；
		//        58C6DC 呼叫前先存 0（anAlphaCorrection 的初值）
		 
		if (theParams.mElementVector.size() == 3)
		{
			FontLayer* aLayer;
			int anAlphaCorrection = 0;
			if ((DataToLayer(theParams.mElementVector[1], &aLayer)) &&
				(DataToInt(theParams.mElementVector[2], &anAlphaCorrection)))
			{
				aLayer->mUseAlphaCorrection = anAlphaCorrection != 0;
			}
			else
				invalidParamFormat = true;
		}
		else
			invalidNumParams = true;
	}
	else
	{
		Error("Unknown Command");
		return false;
	}

	if (invalidNumParams)
	{
		Error("Invalid Number of Parameters");
		return false;
	}

	if (invalidParamFormat)
	{
		Error("Invalid Paramater Type");
		return false;
	}

	if (literalError)
	{
		Error("Undefined Value");
		return false;
	}

	if (sizeMismatch)
	{
		Error("List Size Mismatch");
		return false;
	}

	return true;
}

bool FontData::Load(SexyAppBase* theSexyApp, const std::string& theFontDescFileName)
{
	if (mInitialized)
		return false;

	bool hasErrors = false;

	mApp = theSexyApp;
	mCurrentLine = L"";	// [1051] 原版的 mCurrentLine 是宽字符串（上游与公开的 1.30 是 std::string）

	mFontErrorHeader = "Font Descriptor Error in " + theFontDescFileName + "\r\n";

	mSourceFile = theFontDescFileName;

	mInitialized = LoadDescriptor(theFontDescFileName); ;

	return !hasErrors;
}

//0x58CAB0
bool FontData::LoadLegacy(Image* theFontImage, const std::string& theFontDescFileName)
{
	if (mInitialized)
		return false;

	mFontLayerList.push_back(FontLayer(this));
	FontLayer* aFontLayer = &mFontLayerList.back();

	// [1051] 原版 58CB71～58CB93：层名是 "MAIN"（push 4 / push 67232C），不是空字串
	FontLayerMap::iterator anItr = mFontLayerMap.insert(FontLayerMap::value_type("MAIN", aFontLayer)).first;
	if (anItr == mFontLayerMap.end())
		return false;

	aFontLayer->mImage = (MemoryImage*)theFontImage;
	aFontLayer->mDefaultHeight = aFontLayer->mImage->GetHeight();
	aFontLayer->mAscent = aFontLayer->mImage->GetHeight();

	int aCharPos = 0;
	FILE* aStream = fopen(theFontDescFileName.c_str(), "r");

	if (aStream == NULL)
		return false;

	mSourceFile = theFontDescFileName;

	int aSpaceWidth = 0;
	//fscanf(aStream,"%d%d",&aFontLayer->mCharData[' '].mWidth,&aFontLayer->mAscent);
	fscanf(aStream, "%d%d", &aFontLayer->GetCharData(' ')->mWidth, &aFontLayer->mAscent);

	while (!feof(aStream))
	{
		char aBuf[2] = { 0, 0 }; // needed because fscanf will null terminate the string it reads
		char aChar = 0;
		int aWidth = 0;

		fscanf(aStream, "%1s%d", aBuf, &aWidth);
		aChar = aBuf[0];


		if (aChar == 0)
			break;

		//aFontLayer->mCharData[(uchar) aChar].mImageRect = Rect(aCharPos, 0, aWidth, aFontLayer->mImage->GetHeight());
		//aFontLayer->mCharData[(uchar) aChar].mWidth = aWidth;
		aFontLayer->GetCharData(aChar)->mImageRect = Rect(aCharPos, 0, aWidth, aFontLayer->mImage->GetHeight());
		aFontLayer->GetCharData(aChar)->mWidth = aWidth;

		aCharPos += aWidth;
	}

	char c;

	// [1051] 原版 58CDB7～58CE28：两个回圈里查宽度用的是 GetCharData（5892A0），不是 mCharDataMap[]
	for (c = 'A'; c <= 'Z'; c++)
		if ((aFontLayer->GetCharData(c)->mWidth == 0) && (aFontLayer->GetCharData(c - 'A' + 'a')->mWidth != 0))
			//mCharMap[c] = c - 'A' + 'a';
			mCharMap.insert(CharMap::value_type(c, c - 'A' + 'a'));

	for (c = 'a'; c <= 'z'; c++)
		if ((aFontLayer->GetCharData(c)->mWidth == 0) && (aFontLayer->GetCharData(c - 'a' + 'A')->mWidth != 0))
			//mCharMap[c] = c - 'a' + 'A';
			mCharMap.insert(CharMap::value_type(c, c - 'a' + 'A'));

	mInitialized = true;
	fclose(aStream);

	return true;
}

////

ActiveFontLayer::ActiveFontLayer()
{
	mScaledImage = NULL;
	mOwnsImage = false;
}

// [1051] 原版 58CF10：+4、+8、+0Ch 之后在初始化阶段复制 mScaledCharImageRects（58CF59 59BDE0），然后才 CopyImage；
//        上游在函数体里另有逐个 insert 的循环，原版没有
//0x58CF10
ActiveFontLayer::ActiveFontLayer(const ActiveFontLayer& theActiveFontLayer) :
	mBaseFontLayer(theActiveFontLayer.mBaseFontLayer),
	mScaledImage(theActiveFontLayer.mScaledImage),
	mOwnsImage(theActiveFontLayer.mOwnsImage),
	mScaledCharImageRects(theActiveFontLayer.mScaledCharImageRects)
{
	if (mOwnsImage)
		mScaledImage = mBaseFontLayer->mFontData->mApp->CopyImage(mScaledImage);

	//for (int aCharNum = 0; aCharNum < 256; aCharNum++)
	//	mScaledCharImageRects[aCharNum] = theActiveFontLayer.mScaledCharImageRects[aCharNum];
}

ActiveFontLayer::~ActiveFontLayer()
{
	if (mOwnsImage)
		delete mScaledImage;
}

////

// [1051] 原版 58D010（原版有、1.30 没有；唯一的呼叫点是 ReadFromCache 58EEF0）：只建成员、mScale = 1.0、
//        new FontData 并 Ref；其余不设：mPointSize、mForceScaledImagesWhite、mActivateAllLayers 由 ReadFromCache 读进来，mActiveListValid 由它设成 false（58F6DB）
//0x58D010
ImageFont::ImageFont()
{
	mScale = 1.0;
	mFontData = new FontData();
	mFontData->Ref();
}

// [1051] 原版 58D0E0：mPointSize 之后先把新的 mActivateAllLayers（+2Ch）设成 false（58D192），再 GenerateActiveFontLayers
//0x58D0E0
ImageFont::ImageFont(SexyAppBase* theSexyApp, const std::string& theFontDescFileName)
{
	mScale = 1.0;
	mFontData = new FontData();
	mFontData->Ref();
	mFontData->Load(theSexyApp, theFontDescFileName);
	mPointSize = mFontData->mDefaultPointSize;
	mActivateAllLayers = false;
	GenerateActiveFontLayers();
	mActiveListValid = true;
	mForceScaledImagesWhite = false;
}

ImageFont::ImageFont(Image* theFontImage)
{
	mScale = 1.0;
	mFontData = new FontData();
	mFontData->Ref();
	mFontData->mInitialized = true;
	mPointSize = mFontData->mDefaultPointSize;
	mActiveListValid = false;
	mForceScaledImagesWhite = false;

	mFontData->mFontLayerList.push_back(FontLayer(mFontData));
	FontLayer* aFontLayer = &mFontData->mFontLayerList.back();

	mFontData->mFontLayerMap.insert(FontLayerMap::value_type("", aFontLayer)).first;
	aFontLayer->mImage = (MemoryImage*)theFontImage;
	aFontLayer->mDefaultHeight = aFontLayer->mImage->GetHeight();
	aFontLayer->mAscent = aFontLayer->mImage->GetHeight();
}

// [1051] 原版 58D1C0：+2Ch（mActivateAllLayers）与 +2Dh（mActiveListValid）都复制（58D21B～58D224）
//0x58D1C0
ImageFont::ImageFont(const ImageFont& theImageFont) :
	Font(theImageFont),
	mScale(theImageFont.mScale),
	mFontData(theImageFont.mFontData),
	mPointSize(theImageFont.mPointSize),
	mTagVector(theImageFont.mTagVector),
	mActivateAllLayers(theImageFont.mActivateAllLayers),
	mActiveListValid(theImageFont.mActiveListValid),
	mForceScaledImagesWhite(theImageFont.mForceScaledImagesWhite)
{
	mFontData->Ref();

	if (mActiveListValid)
		mActiveLayerList = theImageFont.mActiveLayerList;
}

// [1051] 原版 58D280：和 58D0E0 一样在 GenerateActiveFontLayers 之前把 mActivateAllLayers 设成 false（58D330）
//0x58D280
ImageFont::ImageFont(Image* theFontImage, const std::string& theFontDescFileName)
{

	mScale = 1.0;
	mFontData = new FontData();
	mFontData->Ref();
	mFontData->LoadLegacy(theFontImage, theFontDescFileName);
	mPointSize = mFontData->mDefaultPointSize;
	mActivateAllLayers = false;
	GenerateActiveFontLayers();
	mActiveListValid = true;
}

ImageFont::~ImageFont()
{
	mFontData->DeRef();
}

/*ImageFont::ImageFont(const ImageFont& theImageFont, Image* theImage) :
	Font(theImageFont),
	mImage(theImage)
{
	for (int i = 0; i < 256; i++)
	{
		mCharPos[i] = theImageFont.mCharPos[i];
		mCharWidth[i] = theImageFont.mCharWidth[i];
	}
}*/

// [1051] 原版的四舍五入（1.30 没有，宏名是推测的）：x >= 0 时加 0.501、否则减 0.501（常数在 679830）。
//        参数会被求值两次——CharWidthKern 里每一支都呼叫 GetCharData 两次（比较一次、加或减的那一支一次）
// 两边各自转成 int（七处调用都是存进 int，值相同）。写成 ((x) >= 0 ? (x) + 0.501 : (x) - 0.501)、由调用处转成 int 时，
//        单独编译的 CharWidthKern 和测试版 595750 有 13 条指令的栈位置不同；照这里的写法就逐条相同
#define FONT_ROUND(x) ((x) >= 0 ? (int)((x) + 0.501) : (int)((x) - 0.501))

// [1051] 原版 58D410：缩放的那一支照原版写（见下面各段的注释），和上游、公开的 1.30 都不同
//0x58D410
void ImageFont::GenerateActiveFontLayers()
{
	if (!mFontData->mInitialized)
		return;

	mActiveLayerList.clear();

	ulong i;

	mAscent = 0;
	mAscentPadding = 0;
	mHeight = 0;
	mLineSpacingOffset = 0;

	FontLayerList::iterator anItr = mFontData->mFontLayerList.begin();

	bool firstLayer = true;

	while (anItr != mFontData->mFontLayerList.end())
	{
		FontLayer* aFontLayer = &*anItr;

		if ((mPointSize >= aFontLayer->mMinPointSize) &&
			((mPointSize <= aFontLayer->mMaxPointSize) || (aFontLayer->mMaxPointSize == -1)))
		{
			bool active = true;

			// Make sure all required tags are included
			for (i = 0; i < aFontLayer->mRequiredTags.size(); i++)
				if (std::find(mTagVector.begin(), mTagVector.end(), aFontLayer->mRequiredTags[i]) == mTagVector.end())
					active = false;

			// Make sure no excluded tags are included
			for (i = 0; i < mTagVector.size(); i++)
				if (std::find(aFontLayer->mExcludedTags.begin(), aFontLayer->mExcludedTags.end(),
					mTagVector[i]) != aFontLayer->mExcludedTags.end())
					active = false;

			// [1051] 原版 58D735～58D73C：mov al,[esp+1Bh] / or al,[ebp+2Ch] / je——标签的旗标或上 mActivateAllLayers
			active |= mActivateAllLayers;
			if (active)
			{
				mActiveLayerList.push_back(ActiveFontLayer());

				ActiveFontLayer* anActiveFontLayer = &mActiveLayerList.back();

				anActiveFontLayer->mBaseFontLayer = aFontLayer;

				double aLayerPointSize = 1;
				double aPointSize = mScale;

				if ((mScale == 1.0) && ((aFontLayer->mPointSize == 0) || (mPointSize == aFontLayer->mPointSize)))
				{
					anActiveFontLayer->mScaledImage = aFontLayer->mImage;
					anActiveFontLayer->mOwnsImage = false;

					// Use the specified point size

					//for (int aCharNum = 0; aCharNum < 256; aCharNum++)
					//	anActiveFontLayer->mScaledCharImageRects[aCharNum] = aFontLayer->GetCharData(aCharNum)->mImageRect;aFontLayer->mCharData[aCharNum].mImageRect;
					for (CharDataMap::iterator anItr = aFontLayer->mCharDataMap.begin(); anItr != aFontLayer->mCharDataMap.end(); anItr++)
					{
						anActiveFontLayer->mScaledCharImageRects.insert(CharRectMap::value_type(anItr->first, anItr->second.mImageRect));
					}
				}
				else
				{
					if (aFontLayer->mPointSize != 0)
					{
						aLayerPointSize = aFontLayer->mPointSize;
						aPointSize = mPointSize * mScale;
					}

					// Resize font elements
					MemoryImage* aMemoryImage = new MemoryImage(mFontData->mApp);

					// [1051] 原版 58D8F8～58D9AC（1.30 没有）：先扫一遍字符，求最小的 mOffset.mY、最大的 mOffset.mY + 高、
					//        非空字符的宽各加 2 的总宽；有任何一个字符的上缘或下缘和当时的最小值或最大值不同，就要重排（变量名是推测的）
					// 装箱的总宽与下面缩放回圈的 aCurX 在同一个堆栈格（1051：[esp+20h]，58D908、58D997、58DB31、58DC93；测试版 594C90：[esp+54h]，595114、5951A9、595340），
					//        所以写成同一个变量；分成两个变量（例如另设 int aPackedWidth）时，单独编译的本函数和测试版有 72 条指令的栈位置不同，
					//        照这里的写法就逐条相同。缩放之前归零，值不受影响
					int aCurX = 0;
					int aMinY = 0;
					int aMaxY = 0;
					bool aIsUniform = true;
					// [1051] 原版这四个循环（58D905、58DA3D、58DB2F、58DCED）共用同一个迭代器（都在 [esp+34h]），if 那一支的另有一个（[esp+64h]）
					// 宣告时就初始化：先宣告 aCharItr、在第一个 for 里才赋值 begin()（做的事相同）时，
					//        单独编译的本函数和测试版 594C90 在 59512A～59513E 的寄存器与次序不同；照这里的写法就逐条相同
					CharDataMap::iterator aCharItr = aFontLayer->mCharDataMap.begin();
					for (; aCharItr != aFontLayer->mCharDataMap.end(); aCharItr++)
					{
						CharData* aCharData = &aCharItr->second;

						int aTop = aCharData->mOffset.mY;
						int aBottom = aCharData->mOffset.mY + aCharData->mImageRect.mHeight;
						if (aTop < aMinY)
							aMinY = aTop;
						if (aBottom > aMaxY)
							aMaxY = aBottom;
						if ((aMinY != aTop) || (aMaxY != aBottom))
							aIsUniform = false;

						if (aCharData->mImageRect.mWidth != 0)
							aCurX += aCharData->mImageRect.mWidth + 2;
					}

					// [1051] 原版 58D9AE～58DB2A（1.30 没有）：把这个层的图重排成等高的一排（58D9BB new、58DA11 Create、58DA21 SetImageMode(true, true)），
					//        每个字符画在 (aPackedX, mOffset.mY - aMinY)（58DAC1），然后改写这个字符的 mOffset 与 mImageRect（58DAC6～58DAE9），
					//        最后层的 mImage 换成新图并拥有它（58DB0C operator=、58DB18 mOwnsUnshared = true）
					if (!aIsUniform)
					{
						MemoryImage* aPackedImage = new MemoryImage(mFontData->mApp);
						// 不设变数，用到的两处直接写 aMaxY - aMinY（中间两者都不变，值相同；1051 只算一次，58D9ED～58D9F1）。在 new 之前设 int aPackedHeight、或两处都用它时，单独编译的本函数和测试版 594C90 不同；在 new 之后设、只给矩形用时相同
						aPackedImage->Create(aCurX, aMaxY - aMinY);
						aPackedImage->SetImageMode(true, true);

						Graphics aPackedG(aPackedImage);

						int aPackedX = 0;
						for (aCharItr = aFontLayer->mCharDataMap.begin(); aCharItr != aFontLayer->mCharDataMap.end(); aCharItr++)
						{
							CharData* aCharData = &aCharItr->second;

							if ((Image*)aFontLayer->mImage != NULL)
								aPackedG.DrawImage(aFontLayer->mImage, aPackedX, aCharData->mOffset.mY - aMinY, aCharData->mImageRect);

							aCharData->mOffset.mY = aMinY;
							aCharData->mOffset.mX--;
							if (aCharData->mImageRect.mWidth != 0)
							{
								// 上面两句对调时，单独编译的本函数和测试版 594C90 有一条指令的位置不同（5952D8）；矩形的四个成员逐个赋值（而不是一个 Rect 暂时物件，宽度加 2）时，
								//        mY 的 0 直接写进内存、不经寄存器（测试版 5952EB、1051 58DAD8 是 xor ecx,ecx），前面几段的寄存器也不同
								aCharData->mImageRect = Rect(aPackedX, 0, aCharData->mImageRect.mWidth + 2, aMaxY - aMinY);
							}

							aPackedX += aCharData->mImageRect.mWidth;
						}

						aFontLayer->mImage = aPackedImage;
						aFontLayer->mImage.mOwnsUnshared = true;
					}

					aCurX = 0;
					int aMaxHeight = 0;

					//for (aCharNum = 0; aCharNum < 256; aCharNum++)
					//{
					//	Rect* anOrigRect = &aFontLayer->mCharData[aCharNum].mImageRect;
					//
					//	Rect aScaledRect(aCurX, 0,
					//		(int) ((anOrigRect->mWidth * aPointSize) / aLayerPointSize),
					//		(int) ((anOrigRect->mHeight * aPointSize) / aLayerPointSize));
					//
					//	anActiveFontLayer->mScaledCharImageRects[aCharNum] = aScaledRect;
					//
					//	if (aScaledRect.mHeight > aMaxHeight)
					//		aMaxHeight = aScaledRect.mHeight;
					//
					//	aCurX += aScaledRect.mWidth;
					//}
					// [1051] 原版 58DB2F～58DCAC：缩放后的宽高由 mOffset 与 mOffset + 宽（高）分别 floor、ceil 算出（58DB9C～58DC1F，
					//        引数是 double：int * double / float），再减 1、小于 0 取 0（58DBD5～58DBEE、58DC24～58DC35）
					for (aCharItr = aFontLayer->mCharDataMap.begin(); aCharItr != aFontLayer->mCharDataMap.end(); aCharItr++)
					{
						CharData* aCharData = &aCharItr->second;

						int aLeft = (int)floor(aCharData->mOffset.mX * aPointSize / (float)aLayerPointSize);
						int aRight = (int)ceil((aCharData->mOffset.mX + aCharData->mImageRect.mWidth) * aPointSize / (float)aLayerPointSize);
						int aScaledWidth = max(0, aRight - aLeft - 1);

						int aTop = (int)floor(aCharData->mOffset.mY * aPointSize / (float)aLayerPointSize);
						int aBottom = (int)ceil((aCharData->mOffset.mY + aCharData->mImageRect.mHeight) * aPointSize / (float)aLayerPointSize);
						int aScaledHeight = max(0, aBottom - aTop - 1);

						if (aScaledHeight > aMaxHeight)
							aMaxHeight = aScaledHeight;

						anActiveFontLayer->mScaledCharImageRects.insert(CharRectMap::value_type(aCharItr->first, Rect(aCurX, 0, aScaledWidth, aScaledHeight)));

						aCurX += aScaledWidth;
					}

					anActiveFontLayer->mScaledImage = aMemoryImage;
					anActiveFontLayer->mOwnsImage = true;

					// Create the image now

					aMemoryImage->Create(aCurX, aMaxHeight);

					Graphics g(aMemoryImage);

					//for (aCharNum = 0; aCharNum < 256; aCharNum++)
					//{
					//	if ((Image*) aFontLayer->mImage != NULL)
					//		g.DrawImage(aFontLayer->mImage, anActiveFontLayer->mScaledCharImageRects[aCharNum], aFontLayer->mCharData[aCharNum].mImageRect);
					//}
					// [1051] 原版 58DD00～58DD87：键直接用 aCharItr->first（58DD4F）；上游用的是没有初始化的 aCharNum
					for (aCharItr = aFontLayer->mCharDataMap.begin(); aCharItr != aFontLayer->mCharDataMap.end(); aCharItr++)
					{
						CharData* aCharData = &aCharItr->second;

						if ((Image*)aFontLayer->mImage != NULL)
							g.DrawImage(aFontLayer->mImage, anActiveFontLayer->mScaledCharImageRects[aCharItr->first], aCharData->mImageRect);
					}


					if (mForceScaledImagesWhite)
					{
						int aCount = aMemoryImage->mWidth * aMemoryImage->mHeight;
						ulong* aBits = aMemoryImage->GetBits();

						for (int i = 0; i < aCount; i++)
							*(aBits++) = *aBits | 0x00FFFFFF;
					}

					aMemoryImage->Palletize();
				}

				// [1051] 原版 58DDE1～58DEC1：四个量都是 FONT_ROUND(x * aPointSize / (float)aLayerPointSize)（58DDE5 把层点数转成 float，
				//        58DE04～58DEB1 比较 0 后加或减 0.501），1.30 是直接截断
				int aLayerAscent = FONT_ROUND(aFontLayer->mAscent * aPointSize / (float)aLayerPointSize);
				if (aLayerAscent > mAscent)
					mAscent = aLayerAscent;

				if (aFontLayer->mHeight != 0)
				{
					int aLayerHeight = FONT_ROUND(aFontLayer->mHeight * aPointSize / (float)aLayerPointSize);
					if (aLayerHeight > mHeight)
						mHeight = aLayerHeight;
				}
				else
				{
					int aLayerHeight = FONT_ROUND(aFontLayer->mDefaultHeight * aPointSize / (float)aLayerPointSize);
					if (aLayerHeight > mHeight)
						mHeight = aLayerHeight;
				}

				int anAscentPadding = FONT_ROUND(aFontLayer->mAscentPadding * aPointSize / (float)aLayerPointSize);
				if ((firstLayer) || (anAscentPadding < mAscentPadding))
					mAscentPadding = anAscentPadding;

				int aLineSpacingOffset = FONT_ROUND(aFontLayer->mLineSpacingOffset * aPointSize / (float)aLayerPointSize);
				if ((firstLayer) || (aLineSpacingOffset > mLineSpacingOffset))
					mLineSpacingOffset = aLineSpacingOffset;

				firstLayer = false;
			}
		}

		++anItr;
	}
}

// [1051] 原版 58DF00 排在 GenerateActiveFontLayers（58D410）之后、StringWidth（58DF70）之前；上游定义在档尾
//        （WriteToCache 58F730 是 ImageFont 最后一个函数）。整体最佳化照定义的先后排函数；公开的 1.30 没有这个函数
SexyChar ImageFont::GetMappedChar(SexyChar theChar)
{
	CharMap::iterator anItr = mFontData->mCharMap.find(theChar);
	if (anItr != mFontData->mCharMap.end())
	{
		return anItr->second;
	}
	return theChar;
}

int ImageFont::StringWidth(const SexyString& theString)
{
	int aWidth = 0;
	SexyChar aPrevChar = 0;
	for (int i = 0; i < (int)theString.length(); i++)
	{
		SexyChar aChar = theString[i];
		aWidth += CharWidthKern(aChar, aPrevChar);
		aPrevChar = aChar;
	}

	return aWidth;
}

// [1051] 原版 58DFF0：字宽四舍五入、字距按原版的写法（见函数里的注释）
//0x58DFF0
int ImageFont::CharWidthKern(SexyChar theChar, SexyChar thePrevChar)
{
	Prepare();

	int aMaxXPos = 0;
	double aPointSize = mPointSize * mScale;

	//theChar = mFontData->mCharMap[(uchar)theChar];
	//if (thePrevChar != 0)
	//	thePrevChar = mFontData->mCharMap[(uchar)thePrevChar];
	theChar = GetMappedChar(theChar);
	if (thePrevChar != 0)
		thePrevChar = GetMappedChar(thePrevChar);

	ActiveFontLayerList::iterator anItr = mActiveLayerList.begin();
	while (anItr != mActiveLayerList.end())
	{
		ActiveFontLayer* anActiveFontLayer = &*anItr;

		int aLayerXPos = 0;

		int aCharWidth;
		int aSpacing;

		int aLayerPointSize = anActiveFontLayer->mBaseFontLayer->mPointSize;

		// [1051] 原版两支（58E08D～58E14C 与 58E151～58E226）：字宽用 FONT_ROUND（取 GetCharData 两次：比较一次、所选的那一支一次）；
		//        间距先取 mSpacing（58E0E2、58E1BD，没有缩放），找到字距才加上缩放后的字距（58E13B～58E221）；
		//        mPointSize 不为 0 的那一支，字宽除以 float 型的层点数（58E151 fild/fstp dword），字距除以 int 型的（58E219 fidiv）
		if (aLayerPointSize == 0)
		{
			aCharWidth = FONT_ROUND(anActiveFontLayer->mBaseFontLayer->GetCharData(theChar)/*mCharData[(uchar) theChar].*/->mWidth * mScale);

			if (thePrevChar != 0)
			{
				//aSpacing = (anActiveFontLayer->mBaseFontLayer->mSpacing +
				//	anActiveFontLayer->mBaseFontLayer->mCharData[(uchar) thePrevChar].->mKerningOffsets[(uchar) theChar]) * mScale;
				aSpacing = anActiveFontLayer->mBaseFontLayer->mSpacing;
				CharData* aPrevCharData = anActiveFontLayer->mBaseFontLayer->GetCharData(thePrevChar);
				CharIntMap::iterator aKernItr = aPrevCharData->mKerningOffsets.find(theChar);
				if (aKernItr != aPrevCharData->mKerningOffsets.end())
					aSpacing += aKernItr->second * mScale;
			}
			else
				aSpacing = 0;
		}
		else
		{
			aCharWidth = FONT_ROUND(anActiveFontLayer->mBaseFontLayer->GetCharData(theChar)/*mCharData[(uchar) theChar].*/->mWidth * aPointSize / (float)aLayerPointSize);

			if (thePrevChar != 0)
			{
				//aSpacing = (anActiveFontLayer->mBaseFontLayer->mSpacing +
				//	anActiveFontLayer->mBaseFontLayer->mCharData[(uchar) thePrevChar].mKerningOffsets[(uchar) theChar]) * aPointSize / aLayerPointSize;
				aSpacing = anActiveFontLayer->mBaseFontLayer->mSpacing;
				CharData* aPrevCharData = anActiveFontLayer->mBaseFontLayer->GetCharData(thePrevChar);
				CharIntMap::iterator aKernItr = aPrevCharData->mKerningOffsets.find(theChar);
				if (aKernItr != aPrevCharData->mKerningOffsets.end())
					aSpacing += aKernItr->second * aPointSize / aLayerPointSize;
			}
			else
				aSpacing = 0;
		}

		aLayerXPos += aCharWidth + aSpacing;

		if (aLayerXPos > aMaxXPos)
			aMaxXPos = aLayerXPos;

		++anItr;
	}

	return aMaxXPos;
}

int ImageFont::CharWidth(SexyChar theChar)
{
	return CharWidthKern(theChar, 0);
}

CritSect gRenderCritSec;
static const int POOL_SIZE = 4096;
static RenderCommand gRenderCommandPool[POOL_SIZE];
static RenderCommand* gRenderTail[256];
static RenderCommand* gRenderHead[256];

// [1051] 原版 58E290：每层只取一次 GetCharData、缩放时位置用 floor、字距用 find、RenderCommand 多存 mUseAlphaCorrection（见函数里的注释）
//0x58E290
void ImageFont::DrawStringEx(Graphics* g, int theX, int theY, const SexyString& theString, const Color& theColor, const Rect* theClipRect, RectList* theDrawnAreas, int* theWidth)
{
	AutoCrit anAutoCrit(gRenderCritSec);

	int aPoolIdx;

	for (aPoolIdx = 0; aPoolIdx < 256; aPoolIdx++)
	{
		gRenderHead[aPoolIdx] = NULL;
		gRenderTail[aPoolIdx] = NULL;
	}

	int aXPos = theX;

	if (theDrawnAreas != NULL)
		theDrawnAreas->clear();


	/*if (theDrawnArea != NULL)
		*theDrawnArea = Rect(0, 0, 0, 0);*/

	if (!mFontData->mInitialized)
	{
		if (theWidth != NULL)
			*theWidth = 0;
		return;
	}

	Prepare();

	bool colorizeImages = g->GetColorizeImages();
	g->SetColorizeImages(true);

	int aCurXPos = theX;
	int aCurPoolIdx = 0;

	for (ulong aCharNum = 0; aCharNum < theString.length(); aCharNum++)
	{
		SexyChar aChar = GetMappedChar(theString[aCharNum]);//mFontData->mCharMap[(uchar) theString[aCharNum]];

		SexyChar aNextChar = 0;
		if (aCharNum < theString.length() - 1)
			aNextChar = GetMappedChar(theString[aCharNum + 1]);//mFontData->mCharMap[(uchar) theString[aCharNum+1]];

		int aMaxXPos = aCurXPos;

		ActiveFontLayerList::iterator anItr = mActiveLayerList.begin();
		while (anItr != mActiveLayerList.end())
		{
			ActiveFontLayer* anActiveFontLayer = &*anItr;
			// [1051] 原版 58E455：每一层只取一次 GetCharData，后面都用它（58E472 存起来；58E7B3 的 mOrder 也是）
			CharData* aCharData = anActiveFontLayer->mBaseFontLayer->GetCharData(aChar);

			int aLayerXPos = aCurXPos;

			int anImageX;
			int anImageY;
			int aCharWidth;
			int aSpacing;

			int aLayerPointSize = anActiveFontLayer->mBaseFontLayer->mPointSize;

			// [1051] 原版 58E47C～58E483：fild mPointSize / fidiv aLayerPointSize——浮点除法（1.30 是整数除法）
			double aScale = mScale;
			if (aLayerPointSize != 0)
				aScale *= (double)mPointSize / aLayerPointSize;

			if (aScale == 1.0)
			{
				//anImageX = aLayerXPos + anActiveFontLayer->mBaseFontLayer->mOffset.mX + anActiveFontLayer->mBaseFontLayer->mCharData[(uchar) aChar].mOffset.mX;
				//anImageY = theY - (anActiveFontLayer->mBaseFontLayer->mAscent - anActiveFontLayer->mBaseFontLayer->mOffset.mY - anActiveFontLayer->mBaseFontLayer->mCharData[(uchar) aChar].mOffset.mY);
				//aCharWidth = anActiveFontLayer->mBaseFontLayer->mCharData[(uchar) aChar].mWidth;
				anImageX = aLayerXPos + anActiveFontLayer->mBaseFontLayer->mOffset.mX + aCharData->mOffset.mX;
				anImageY = theY - (anActiveFontLayer->mBaseFontLayer->mAscent - anActiveFontLayer->mBaseFontLayer->mOffset.mY - aCharData->mOffset.mY);
				aCharWidth = aCharData->mWidth;

				// [1051] 原版 58E4D9～58E543：先取 mSpacing，找到字距才加上（上游用 map 的 operator[]，找不到会插入；公开的 1.30 是 256 项的数组，直接相加）
				if (aNextChar != 0)
				{
					//aSpacing = anActiveFontLayer->mBaseFontLayer->mSpacing +
				//	 anActiveFontLayer->mBaseFontLayer->mCharData[(uchar) aChar].mKerningOffsets[(uchar) aNextChar];
					aSpacing = anActiveFontLayer->mBaseFontLayer->mSpacing;
					CharIntMap::iterator aKernItr = aCharData->mKerningOffsets.find(aNextChar);
					if (aKernItr != aCharData->mKerningOffsets.end())
						aSpacing += aKernItr->second;
				}
				else
					aSpacing = 0;
			}
			else
			{
				//anImageX = aLayerXPos + (int) ((anActiveFontLayer->mBaseFontLayer->mOffset.mX + anActiveFontLayer->mBaseFontLayer->mCharData[(uchar) aChar].mOffset.mX) * aScale);
				//anImageY = theY - (int) ((anActiveFontLayer->mBaseFontLayer->mAscent - anActiveFontLayer->mBaseFontLayer->mOffset.mY - anActiveFontLayer->mBaseFontLayer->mCharData[(uchar) aChar].mOffset.mY) * aScale);
				//aCharWidth = (anActiveFontLayer->mBaseFontLayer->mCharData[(uchar) aChar].mWidth * aScale);
				// [1051] 原版 58E54C～58E5B4：两个位置先 floor（58E565、58E597，引数是 int * double 的 double）再转 int；字宽直接截断
				anImageX = aLayerXPos + (int)floor((anActiveFontLayer->mBaseFontLayer->mOffset.mX + aCharData->mOffset.mX) * aScale);
				anImageY = theY - (int)floor((anActiveFontLayer->mBaseFontLayer->mAscent - anActiveFontLayer->mBaseFontLayer->mOffset.mY - aCharData->mOffset.mY) * aScale);
				aCharWidth = (int)(aCharData->mWidth * aScale);

				// [1051] 原版 58E5C4～58E633：mSpacing 不缩放，找到的字距缩放后先转 int 再加（58E62E ftol、58E633 add）
				if (aNextChar != 0)
				{
					//aSpacing = (int) ((anActiveFontLayer->mBaseFontLayer->mSpacing +
					//	 anActiveFontLayer->mBaseFontLayer->mCharData[(uchar) aChar].mKerningOffsets[(uchar) aNextChar]) * aScale);
					aSpacing = anActiveFontLayer->mBaseFontLayer->mSpacing;
					CharIntMap::iterator aKernItr = aCharData->mKerningOffsets.find(aNextChar);
					if (aKernItr != aCharData->mKerningOffsets.end())
						aSpacing += (int)(aKernItr->second * aScale);
				}
				else
					aSpacing = 0;
			}

			Color aColor;
			aColor.mRed = min((theColor.mRed * anActiveFontLayer->mBaseFontLayer->mColorMult.mRed / 255) + anActiveFontLayer->mBaseFontLayer->mColorAdd.mRed, 255);
			aColor.mGreen = min((theColor.mGreen * anActiveFontLayer->mBaseFontLayer->mColorMult.mGreen / 255) + anActiveFontLayer->mBaseFontLayer->mColorAdd.mGreen, 255);
			aColor.mBlue = min((theColor.mBlue * anActiveFontLayer->mBaseFontLayer->mColorMult.mBlue / 255) + anActiveFontLayer->mBaseFontLayer->mColorAdd.mBlue, 255);
			aColor.mAlpha = min((theColor.mAlpha * anActiveFontLayer->mBaseFontLayer->mColorMult.mAlpha / 255) + anActiveFontLayer->mBaseFontLayer->mColorAdd.mAlpha, 255);

			//int anOrder = anActiveFontLayer->mBaseFontLayer->mBaseOrder + anActiveFontLayer->mBaseFontLayer->mCharData[(uchar) aChar].mOrder;
			int anOrder = anActiveFontLayer->mBaseFontLayer->mBaseOrder + aCharData->mOrder;

			if (aCurPoolIdx >= POOL_SIZE)
				break;

			RenderCommand* aRenderCommand = &gRenderCommandPool[aCurPoolIdx++];

			aRenderCommand->mImage = anActiveFontLayer->mScaledImage;
			aRenderCommand->mColor = aColor;
			aRenderCommand->mDest[0] = anImageX;
			aRenderCommand->mDest[1] = anImageY;
			//aRenderCommand->mSrc[0] = anActiveFontLayer->mScaledCharImageRects[(uchar) aChar].mX;
			//aRenderCommand->mSrc[1] = anActiveFontLayer->mScaledCharImageRects[(uchar) aChar].mY;
			//aRenderCommand->mSrc[2] = anActiveFontLayer->mScaledCharImageRects[(uchar) aChar].mWidth;
			//aRenderCommand->mSrc[3] = anActiveFontLayer->mScaledCharImageRects[(uchar) aChar].mHeight;
			aRenderCommand->mSrc[0] = anActiveFontLayer->mScaledCharImageRects[aChar].mX;
			aRenderCommand->mSrc[1] = anActiveFontLayer->mScaledCharImageRects[aChar].mY;
			aRenderCommand->mSrc[2] = anActiveFontLayer->mScaledCharImageRects[aChar].mWidth;
			aRenderCommand->mSrc[3] = anActiveFontLayer->mScaledCharImageRects[aChar].mHeight;
			aRenderCommand->mMode = anActiveFontLayer->mBaseFontLayer->mDrawMode;
			aRenderCommand->mUseAlphaCorrection = anActiveFontLayer->mBaseFontLayer->mUseAlphaCorrection;	// [1051] 上游没有这一句。原版 58E853 mov cl,[eax+0D4h] / 58E864 mov [esi+30h],cl
			aRenderCommand->mNext = NULL;

			int anOrderIdx = min(max(anOrder + 128, 0), 255);

			if (gRenderTail[anOrderIdx] == NULL)
			{
				gRenderTail[anOrderIdx] = aRenderCommand;
				gRenderHead[anOrderIdx] = aRenderCommand;
			}
			else
			{
				gRenderTail[anOrderIdx]->mNext = aRenderCommand;
				gRenderTail[anOrderIdx] = aRenderCommand;
			}

			//aRenderCommandMap.insert(RenderCommandMap::value_type(aPriority, aRenderCommand));

			/*int anOldDrawMode = g->GetDrawMode();
			if (anActiveFontLayer->mBaseFontLayer->mDrawMode != -1)
				g->SetDrawMode(anActiveFontLayer->mBaseFontLayer->mDrawMode);
			Color anOrigColor = g->GetColor();
			g->SetColor(aColor);
			if (anActiveFontLayer->mScaledImage != NULL)
				g->DrawImage(anActiveFontLayer->mScaledImage, anImageX, anImageY, anActiveFontLayer->mScaledCharImageRects[aChar]);
			g->SetColor(anOrigColor);
			g->SetDrawMode(anOldDrawMode);*/

			if (theDrawnAreas != NULL)
			{
				//Rect aDestRect = Rect(anImageX, anImageY, anActiveFontLayer->mScaledCharImageRects[(uchar) aChar].mWidth, anActiveFontLayer->mScaledCharImageRects[(uchar) aChar].mHeight);
				Rect aDestRect(anImageX, anImageY, anActiveFontLayer->mScaledCharImageRects[aChar].mWidth, anActiveFontLayer->mScaledCharImageRects[aChar].mHeight);

				theDrawnAreas->push_back(aDestRect);

				/*if (theDrawnArea->mWidth == 0)
					*theDrawnArea = theDestRect;
				else
				{
					if (theDestRect.mX < theDrawnArea->mX)
					{
						int aDiff = theDestRect.mX - theDrawnArea->mX;
						theDrawnArea->mX += aDiff;
						theDrawnArea->mWidth += aDiff;
					}

					if (theDestRect.mX + theDestRect.mWidth > theDrawnArea->mX + theDrawnArea->mWidth)
						theDrawnArea->mWidth = theDestRect.mX + theDestRect.mWidth - theDrawnArea->mX;

					if (theDestRect.mY < theDrawnArea->mY)
					{
						int aDiff = theDestRect.mY - theDrawnArea->mY;
						theDrawnArea->mY += aDiff;
						theDrawnArea->mHeight += aDiff;
					}

					if (theDestRect.mY + theDestRect.mHeight > theDrawnArea->mY + theDrawnArea->mHeight)
						theDrawnArea->mHeight = theDestRect.mY + theDestRect.mHeight - theDrawnArea->mY;
				}*/
			}

			aLayerXPos += aCharWidth + aSpacing;

			if (aLayerXPos > aMaxXPos)
				aMaxXPos = aLayerXPos;

			++anItr;
		}

		aCurXPos = aMaxXPos;
	}

	if (theWidth != NULL)
		*theWidth = aCurXPos - theX;

	Color anOrigColor = g->GetColor();

	for (aPoolIdx = 0; aPoolIdx < 256; aPoolIdx++)
	{
		RenderCommand* aRenderCommand = gRenderHead[aPoolIdx];

		while (aRenderCommand != NULL)
		{
			int anOldDrawMode = g->GetDrawMode();
			if (aRenderCommand->mMode != -1)
				g->SetDrawMode(aRenderCommand->mMode);
			g->SetColor(Color(aRenderCommand->mColor));
			if (aRenderCommand->mImage != NULL)
				g->DrawImage(aRenderCommand->mImage, aRenderCommand->mDest[0], aRenderCommand->mDest[1], Rect(aRenderCommand->mSrc[0], aRenderCommand->mSrc[1], aRenderCommand->mSrc[2], aRenderCommand->mSrc[3]));
			g->SetDrawMode(anOldDrawMode);

			aRenderCommand = aRenderCommand->mNext;
		}
	}

	g->SetColor(anOrigColor);

	/*RenderCommandMap::iterator anItr = aRenderCommandMap.begin();
	while (anItr != aRenderCommandMap.end())
	{
		RenderCommand* aRenderCommand = &anItr->second;

		int anOldDrawMode = g->GetDrawMode();
		if (aRenderCommand->mMode != -1)
			g->SetDrawMode(aRenderCommand->mMode);
		Color anOrigColor = g->GetColor();
		g->SetColor(aRenderCommand->mColor);
		if (aRenderCommand->mImage != NULL)
			g->DrawImage(aRenderCommand->mImage, aRenderCommand->mDest.mX, aRenderCommand->mDest.mY, aRenderCommand->mSrc);
		g->SetColor(anOrigColor);
		g->SetDrawMode(anOldDrawMode);

		++anItr;
	}*/

	g->SetColorizeImages(colorizeImages);
}

void ImageFont::DrawString(Graphics* g, int theX, int theY, const SexyString& theString, const Color& theColor, const Rect& theClipRect)
{
	DrawStringEx(g, theX, theY, theString, theColor, &theClipRect, NULL, NULL);
}

Font* ImageFont::Duplicate()
{
	return new ImageFont(*this);
}

//0x58EB50
void ImageFont::SetPointSize(int thePointSize)
{
	mPointSize = thePointSize;
	mActiveListValid = false;
}

//0x58EB60
void ImageFont::SetScale(double theScale)
{
	mScale = theScale;
	mActiveListValid = false;
}

int	ImageFont::GetPointSize()
{
	return mPointSize;
}

int	ImageFont::GetDefaultPointSize()
{
	return mFontData->mDefaultPointSize;
}

//0x58EB90
bool ImageFont::AddTag(const std::string& theTagName)
{
	if (HasTag(theTagName))
		return false;

	std::string aTagName = StringToUpper(theTagName);
	mTagVector.push_back(aTagName);
	mActiveListValid = false;
	return true;
}

//0x58EC30
bool ImageFont::RemoveTag(const std::string& theTagName)
{
	std::string aTagName = StringToUpper(theTagName);

	StringVector::iterator anItr = std::find(mTagVector.begin(), mTagVector.end(), aTagName);
	if (anItr == mTagVector.end())
		return false;

	mTagVector.erase(anItr);
	mActiveListValid = false;
	return true;
}

bool ImageFont::HasTag(const std::string& theTagName)
{
	StringVector::iterator anItr = std::find(mTagVector.begin(), mTagVector.end(), theTagName);
	return anItr != mTagVector.end();
}

std::string ImageFont::GetDefine(const std::string& theName)
{
	DataElement* aDataElement = mFontData->Dereference(theName);

	if (aDataElement == NULL)
		return "";

	return mFontData->DataElementToString(aDataElement);
}

//0x58EE10
void ImageFont::Prepare()
{
	if (!mActiveListValid)
	{
		GenerateActiveFontLayers();
		mActiveListValid = true;
	}
}

// [1051] 原版 58EE30（原版有、1.30 没有；静态成员函数，唯一的呼叫点是 DoLoadFont 的 5B786E；名字有测试版的公开符号 ?ReadFromCache@ImageFont@Sexy@@ 为证，参数名是推测的）：
//        向 SexyCache 要 "ImageFontAscii:" + theType 的数据，有的话 new ImageFont()（58D010），依序读回：
//        Font 的四个整数、FontData 的 mInitialized／mDefaultPointSize（mApp 设成 gSexyAppBase，58EF3E）、mCharMap、
//        每一层（push_back 一个 FontLayer、登记进 mFontLayerMap）的名字／必要标签／排除标签／每个字元（矩形、偏移、字距表、宽、次序）／
//        两个颜色／图档名（用 GetSharedImage 重新载入，虚表 +10Ch）／mDrawMode、mOffset 与另外 10 个整数，然后 mSourceFile、mFontErrorHeader（经 ToSexyString 5AFCC0）、
//        mPointSize、mTagVector、mScale、mForceScaledImagesWhite、mActivateAllLayers；最后 mActiveListValid = false、FreeGetData。
//        层的 mExtendedInfo 与 mUseAlphaCorrection 原版不读不写。字段的次序、个数、长度和 WriteToCache 写的一致
//0x58EE30
ImageFont* ImageFont::ReadFromCache(const std::string& theFileName, const std::string& theType)
{
	void* aData;
	int aDataSize;
	if (gSexyCache.GetData(theFileName, "ImageFontAscii:" + theType, &aData, &aDataSize))
	{
		ImageFont* aFont = new ImageFont();
		void* aSrc = aData;
		SMemR(&aSrc, &aFont->mAscent, 4);
		SMemR(&aSrc, &aFont->mAscentPadding, 4);
		SMemR(&aSrc, &aFont->mHeight, 4);
		SMemR(&aSrc, &aFont->mLineSpacingOffset, 4);
		aFont->mFontData->mApp = gSexyAppBase;
		SMemR(&aSrc, &aFont->mFontData->mInitialized, 1);
		SMemR(&aSrc, &aFont->mFontData->mDefaultPointSize, 4);

		int aCharMapCount;
		SMemR(&aSrc, &aCharMapCount, 4);
		for (int aCharMapNum = 0; aCharMapNum < aCharMapCount; aCharMapNum++)
		{
			SexyChar aChar;
			SexyChar aMappedChar;
			SMemR(&aSrc, &aChar, 1);
			SMemR(&aSrc, &aMappedChar, 1);
			aFont->mFontData->mCharMap.insert(CharMap::value_type(aChar, aMappedChar));
		}

		int aLayerCount;
		SMemR(&aSrc, &aLayerCount, 4);
		for (int aLayerNum = 0; aLayerNum < aLayerCount; aLayerNum++)
		{
			aFont->mFontData->mFontLayerList.push_back(FontLayer(aFont->mFontData));
			FontLayer* aFontLayer = &aFont->mFontData->mFontLayerList.back();
			SMemRStr(&aSrc, &aFontLayer->mLayerName);
			aFont->mFontData->mFontLayerMap.insert(FontLayerMap::value_type(aFontLayer->mLayerName, aFontLayer));

			int aTagCount;
			SMemR(&aSrc, &aTagCount, 4);
			for (int aTagNum = 0; aTagNum < aTagCount; aTagNum++)
			{
				std::string aTag;
				SMemRStr(&aSrc, &aTag);
				aFontLayer->mRequiredTags.push_back(aTag);
			}
			SMemR(&aSrc, &aTagCount, 4);
			for (int aTagNum = 0; aTagNum < aTagCount; aTagNum++)
			{
				std::string aTag;
				SMemRStr(&aSrc, &aTag);
				aFontLayer->mExcludedTags.push_back(aTag);
			}

			int aCharCount;
			SMemR(&aSrc, &aCharCount, 4);
			for (int aCharNum = 0; aCharNum < aCharCount; aCharNum++)
			{
				SexyChar aChar;
				SMemR(&aSrc, &aChar, 1);
				CharData aCharData;
				SMemR(&aSrc, &aCharData.mImageRect, 16);
				SMemR(&aSrc, &aCharData.mOffset, 8);
				int aKernCount = 0;	// [1051] 原版 58F2C5 读之前先存 0
				SMemR(&aSrc, &aKernCount, 4);
				for (int aKernNum = 0; aKernNum < aKernCount; aKernNum++)
				{
					SexyChar aKernChar;
					int aKernOffset;
					SMemR(&aSrc, &aKernChar, 1);
					SMemR(&aSrc, &aKernOffset, 4);
					aCharData.mKerningOffsets.insert(CharIntMap::value_type(aKernChar, aKernOffset));
				}
				SMemR(&aSrc, &aCharData.mWidth, 4);
				SMemR(&aSrc, &aCharData.mOrder, 4);
				aFontLayer->mCharDataMap.insert(CharDataMap::value_type(aChar, aCharData));
			}

			SMemR(&aSrc, &aFontLayer->mColorMult, 16);
			SMemR(&aSrc, &aFontLayer->mColorAdd, 16);
			SMemRStr(&aSrc, &aFontLayer->mImageFileName);
			aFontLayer->mImage = gSexyAppBase->GetSharedImage(aFontLayer->mImageFileName);
			SMemR(&aSrc, &aFontLayer->mDrawMode, 4);
			SMemR(&aSrc, &aFontLayer->mOffset, 8);
			SMemR(&aSrc, &aFontLayer->mSpacing, 4);
			SMemR(&aSrc, &aFontLayer->mMinPointSize, 4);
			SMemR(&aSrc, &aFontLayer->mMaxPointSize, 4);
			SMemR(&aSrc, &aFontLayer->mPointSize, 4);
			SMemR(&aSrc, &aFontLayer->mAscent, 4);
			SMemR(&aSrc, &aFontLayer->mAscentPadding, 4);
			SMemR(&aSrc, &aFontLayer->mHeight, 4);
			SMemR(&aSrc, &aFontLayer->mDefaultHeight, 4);
			SMemR(&aSrc, &aFontLayer->mLineSpacingOffset, 4);
			SMemR(&aSrc, &aFontLayer->mBaseOrder, 4);
		}

		SMemRStr(&aSrc, &aFont->mFontData->mSourceFile);
		std::string aFontErrorHeader;
		SMemRStr(&aSrc, &aFontErrorHeader);
		aFont->mFontData->mFontErrorHeader = ToSexyString(aFontErrorHeader);
		SMemR(&aSrc, &aFont->mPointSize, 4);
		int aTagCount;
		SMemR(&aSrc, &aTagCount, 4);
		for (int aTagNum = 0; aTagNum < aTagCount; aTagNum++)
		{
			std::string aTag;
			SMemRStr(&aSrc, &aTag);
			aFont->mTagVector.push_back(aTag);
		}
		SMemR(&aSrc, &aFont->mScale, 8);
		SMemR(&aSrc, &aFont->mForceScaledImagesWhite, 1);
		SMemR(&aSrc, &aFont->mActivateAllLayers, 1);
		aFont->mActiveListValid = false;
		gSexyCache.FreeGetData(aData);
		return aFont;
	}

	return NULL;
}

// [1051] 原版 58F730（原版有、1.30 没有；虚函数，虚表 672614 的最后一格 +5Ch；名字有测试版的公开符号 ?WriteToCache@ImageFont@Sexy@@ 为证，参数名是推测的）：
//        没连上 SexyCache 就不做。先走一遍所有层与字元算出数据的长度（58F775～58F9E6，没有 SMemW），
//        再 AllocSetData(theFileName, "ImageFontAscii:" + theType, 长度)，照 ReadFromCache 读的次序写出（SMemW 40 次、SMemWStr 7 次；
//        mFontErrorHeader 先经 SexyStringToString 5AFC50），最后 SetData、FreeSetData、
//        SetFileDeps(theFileName, "ImageFont2:" + theType, theFileName)：
//        类型的前缀和数据的不同（590090 是 "ImageFont2:"），以机器码为准；
//        参数的次序（路径、类型、依赖）照测试版 5AEC70
//0x58F730
void ImageFont::WriteToCache(const std::string& theFileName, const std::string& theType)
{
	if (!gSexyCache.Connected())
		return;

	int aDataSize = 4 + 4 + 4 + 4 + 1 + 4 + 4 + mFontData->mCharMap.size()*(1 + 1) + 4;
	FontLayerList::iterator anItr = mFontData->mFontLayerList.begin();
	for (; anItr != mFontData->mFontLayerList.end(); ++anItr)
	{
		FontLayer* aFontLayer = &*anItr;
		aDataSize += 4 + aFontLayer->mLayerName.size();
		aDataSize += 4;
		int aCount = aFontLayer->mRequiredTags.size();
		for (int i = 0; i < aCount; i++)
			aDataSize += 4 + aFontLayer->mRequiredTags[i].size();
		aDataSize += 4;
		aCount = aFontLayer->mExcludedTags.size();
		for (int i = 0; i < aCount; i++)
			aDataSize += 4 + aFontLayer->mExcludedTags[i].size();
		aDataSize += 4;
		for (CharDataMap::iterator aCharItr = aFontLayer->mCharDataMap.begin(); aCharItr != aFontLayer->mCharDataMap.end(); ++aCharItr)
			aDataSize += 1 + 16 + 8 + 4 + aCharItr->second.mKerningOffsets.size()*(1 + 4) + 4 + 4;
		aDataSize += 16 + 16 + 4 + aFontLayer->mImageFileName.size() + 4 + 8 + 4*10;
	}
	aDataSize += 4 + mFontData->mSourceFile.size() + 4 + mFontData->mFontErrorHeader.size() + 4 + 4;
	for (int i = 0; i < (int)mTagVector.size(); i++)
		aDataSize += 4 + mTagVector[i].size();
	aDataSize += 8 + 1 + 1;

	void* aSetData = gSexyCache.AllocSetData(theFileName, "ImageFontAscii:" + theType, aDataSize);
	if (aSetData == NULL)
		return;

	void* aDest = aSetData;
	SMemW(&aDest, &mAscent, 4);
	SMemW(&aDest, &mAscentPadding, 4);
	SMemW(&aDest, &mHeight, 4);
	SMemW(&aDest, &mLineSpacingOffset, 4);
	SMemW(&aDest, &mFontData->mInitialized, 1);
	SMemW(&aDest, &mFontData->mDefaultPointSize, 4);

	int aCharMapCount = mFontData->mCharMap.size();
	SMemW(&aDest, &aCharMapCount, 4);
	for (CharMap::iterator aCharMapItr = mFontData->mCharMap.begin(); aCharMapItr != mFontData->mCharMap.end(); ++aCharMapItr)
	{
		SMemW(&aDest, &aCharMapItr->first, 1);
		SMemW(&aDest, &aCharMapItr->second, 1);
	}

	int aLayerCount = mFontData->mFontLayerList.size();
	SMemW(&aDest, &aLayerCount, 4);
	for (anItr = mFontData->mFontLayerList.begin(); anItr != mFontData->mFontLayerList.end(); ++anItr)
	{
		FontLayer* aFontLayer = &*anItr;
		SMemWStr(&aDest, aFontLayer->mLayerName);

		int aTagCount = aFontLayer->mRequiredTags.size();
		SMemW(&aDest, &aTagCount, 4);
		for (int i = 0; i < aTagCount; i++)
			SMemWStr(&aDest, aFontLayer->mRequiredTags[i]);
		aTagCount = aFontLayer->mExcludedTags.size();
		SMemW(&aDest, &aTagCount, 4);
		for (int i = 0; i < aTagCount; i++)
			SMemWStr(&aDest, aFontLayer->mExcludedTags[i]);

		int aCharCount = aFontLayer->mCharDataMap.size();
		SMemW(&aDest, &aCharCount, 4);
		for (CharDataMap::iterator aCharItr = aFontLayer->mCharDataMap.begin(); aCharItr != aFontLayer->mCharDataMap.end(); ++aCharItr)
		{
			CharData* aCharData = &aCharItr->second;
			SMemW(&aDest, &aCharItr->first, 1);
			SMemW(&aDest, &aCharData->mImageRect, 16);
			SMemW(&aDest, &aCharData->mOffset, 8);
			int aKernCount = aCharData->mKerningOffsets.size();
			SMemW(&aDest, &aKernCount, 4);
			for (CharIntMap::iterator aKernItr = aCharData->mKerningOffsets.begin(); aKernItr != aCharData->mKerningOffsets.end(); ++aKernItr)
			{
				SMemW(&aDest, &aKernItr->first, 1);
				SMemW(&aDest, &aKernItr->second, 4);
			}
			SMemW(&aDest, &aCharData->mWidth, 4);
			SMemW(&aDest, &aCharData->mOrder, 4);
		}

		SMemW(&aDest, &aFontLayer->mColorMult, 16);
		SMemW(&aDest, &aFontLayer->mColorAdd, 16);
		SMemWStr(&aDest, aFontLayer->mImageFileName);
		SMemW(&aDest, &aFontLayer->mDrawMode, 4);
		SMemW(&aDest, &aFontLayer->mOffset, 8);
		SMemW(&aDest, &aFontLayer->mSpacing, 4);
		SMemW(&aDest, &aFontLayer->mMinPointSize, 4);
		SMemW(&aDest, &aFontLayer->mMaxPointSize, 4);
		SMemW(&aDest, &aFontLayer->mPointSize, 4);
		SMemW(&aDest, &aFontLayer->mAscent, 4);
		SMemW(&aDest, &aFontLayer->mAscentPadding, 4);
		SMemW(&aDest, &aFontLayer->mHeight, 4);
		SMemW(&aDest, &aFontLayer->mDefaultHeight, 4);
		SMemW(&aDest, &aFontLayer->mLineSpacingOffset, 4);
		SMemW(&aDest, &aFontLayer->mBaseOrder, 4);
	}

	SMemWStr(&aDest, mFontData->mSourceFile);
	SMemWStr(&aDest, SexyStringToString(mFontData->mFontErrorHeader));
	SMemW(&aDest, &mPointSize, 4);
	int aTagCount = mTagVector.size();
	SMemW(&aDest, &aTagCount, 4);
	for (int i = 0; i < aTagCount; i++)
		SMemWStr(&aDest, mTagVector[i]);
	SMemW(&aDest, &mScale, 8);
	SMemW(&aDest, &mForceScaledImagesWhite, 1);
	SMemW(&aDest, &mActivateAllLayers, 1);
	gSexyCache.SetData(aSetData);
	gSexyCache.FreeSetData(aSetData);

	gSexyCache.SetFileDeps(theFileName, "ImageFont2:" + theType, theFileName);   
}