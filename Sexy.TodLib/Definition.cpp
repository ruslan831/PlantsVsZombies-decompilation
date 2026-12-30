#include "Precompile.h"   
#include "Definition.h"  // 上游写在后面，另外还引入 Trail.h、<assert.h>、TodDebug.h、PerfTimer.h：测试版 PDB 里 Definition.obj 的来源档清单没有 trail.h、assert.h；toddebug.h、perftimer.h 已在预编译标头里。自己的标头要排在 ResourceManager.h 之前（它带进 TodList.h）：1051 的 TodAllocator::Grow（4438C0）是 Definition.obj 的第一个函数
#include "../SexyAppFramework/ResourceManager.h"  // 上游经由别的标头引入（测试版 Definition.obj 列出 resourcemanager.h）；位置是推测的
#include "../ImageLib/zlib/zlib.h"
#include "../PakLib/PakInterface.h"
#include <tchar.h>  // 上游没有这一行：测试版 PDB 里 Definition.obj 的来源档清单有 tchar.h 与 mbstring.h（59 个游戏模块里只有它有）；位置是推测的（要排在 PakInterface.h 之后）
#include "../SexyAppFramework/XMLParser.h"
#include "../SexyAppFramework/ImageFont.h"  // 新增：TodFindFontPath 读 ImageFont::mFontData->mSourceFile（测试版 43EC20 的 [eax+14h]、+0A0h）

// 原为 static：测试版 map 的 ?gDefLoadResPaths@@3PAVDefLoadResPath@@A 是 Definition.obj 的外部符号（6A65C0）；1051 的 6A1A48 是 Definition 的资料开头、DefinitionLoadImage 引用
DefLoadResPath gDefLoadResPaths[4] = { {"IMAGE_", ""}, {"IMAGE_", "particles\\"}, {"IMAGE_REANIM_", "reanim\\"}, {"IMAGE_REANIM_", "images\\"} };  //0x6A1A48
DefSymbol gDefTrackEaseSymbols[] = { { 1, "Linear" }, { 2, "EaseIn" }, { 3, "EaseOut" }, { 4, "EaseInOut" }, { 5, "EaseInOutWeak" }, { 6, "FastInOut" }, { 7, "FastInOutWeak" }, { 9, "Bounce" }, { 10, "BounceFastMiddle" }, { 11, "BounceSlowMiddle" }, { 12, "SinWave" }, { 13, "EaseSinWave" }, { -1, NULL } };  //[0x6A1A68]  上游没有这张表：测试版 map 的 ?gDefTrackEaseSymbols@@3PAVDefSymbol@@A 是 Definition.obj 的公开符号（6A65E0，紧接在 gDefLoadResPaths 6A65C0 之后，13 项）；1051 的 6A1A68～6A1ACF 是同样的 13 项（值 1～7、9～13 与 -1，名字照 1051 .rdata 的字串 65866C…6585E0），紧接在 gDefLoadResPaths（6A1A48）之后，没有任何指令引用
// ReanimatorTransformConstructor（原版位址 471570）上游写在这个档；这里写在 Reanimator.cpp（测试版 46BAF0 在 Reanimator.obj，说明在那里）

// TodAllocator::Grow 写在 TodList.h（inline；上游在 TodList.cpp），说明与 [1051] 的证据在那里


// 这个档里的函数照测试版 0.9.9.1029 行号表的行号排（TOD_ASSERT 把 __LINE__ 推进 TodAssertFailed 的参数，行号是测试版机器码的一部分）：成段的空行、并到行尾的说明、档尾的附录都是为此；sFindEvenlySpacedTime、DefinitionCompileAndLoad、DefinitionLoadXML 等少数函数没有排到测试版的行上。增删行数只会让测试版模式的比对多出行号的差别，不影响 1051。

const unsigned COMPILED_DEF_COOKIE = 0xDEADFED4;











// 这个档的定义照测试版 Definition.obj 的行号表（模组 43）的次序排：读 XML 的那一批（这里到 DefinitionReadVector2Field，
//        以及 DefinitionReadArrayField、DefinitionReadImageField、DefinitionReadFontField～DefinitionLoadMap）、DefinitionWriteCompiledFile、
//        DefinitionCompileFile、IsFileInPakFile、FloatTrackIsSet、FloatTrackIsConstantZero 排在测试版的位置，其余照上游。这些函数在 1051 都没有函数体；
//        Sexy::XMLElement 的隐含建构／解构函数跟着第一个用它的 DefinitionReadXMLString 排到 Definition.obj 开头（1051 4439F0／443AE0，
//        p_fopen 之后、DefinitionLoadImage 之前）
bool DefSymbolValueFromString(DefSymbol* theSymbolMap, const char* theName, int* theResultValue)
{
    for (DefSymbol* aSymbol = theSymbolMap; aSymbol->mSymbolName != NULL; aSymbol++)  // 说明见档尾（DefSymbolValueFromString）
    {
        if (stricmp(theName, aSymbol->mSymbolName) == 0)
        {
            *theResultValue = aSymbol->mSymbolValue;
            return true;
        }
    }

    return false;
}














void DefinitionXmlError(XMLParser* theXmlParser, const char* theFormat, ...)
{
    va_list argList;
    va_start(argList, theFormat);
    std::string aFormattedMessage = SexyStringToString(vformat(theFormat, argList));
    va_end(argList);

    int aLine = theXmlParser->GetCurrentLineNum();
    std::string aFileName = theXmlParser->GetFileName();
    TodTraceAndLog("%s(%d): XML Definition Error: %s\n", aFileName.c_str(), aLine, aFormattedMessage.c_str());
}

bool DefinitionReadXMLString(XMLParser* theXmlParser, SexyString* theValue)  // 第二个参数原为 SexyString&（下面写 theValue = …，呼叫处传 aStringValue）。测试版 440050 是指针： ?DefinitionReadXMLString@@YA_NPAVXMLParser@Sexy@@PAV?$basic_string@…@std@@@Z
{
    XMLElement aXMLElement;
    if (!theXmlParser->NextElement(&aXMLElement))  // 读取下一个 XML 元素
    {
        DefinitionXmlError(theXmlParser, "Missing element value");
        return false;
    }

    if (aXMLElement.mType == XMLElement::TYPE_END)  // 读取到结束标签则结束处理


        return true;


    else if (aXMLElement.mType != XMLElement::TYPE_ELEMENT)  // 除结束标签外，正常情况下，此处读取到的应是定义的正片内容
    {
        DefinitionXmlError(theXmlParser, "unknown element type");
        return false;
    }

    *theValue = aXMLElement.mValue;  // ☆ 赋值出参（原为 theValue = …；这里参数是指针）

    if (!theXmlParser->NextElement(&aXMLElement))  // 继续读取下一个 XML 元素
    {
        DefinitionXmlError(theXmlParser, "Can't read element end");
        return false;
    }

    if (aXMLElement.mType != XMLElement::TYPE_END)  // 正常情况下，此处读取到的应是结束标签
    {
        DefinitionXmlError(theXmlParser, "Missing element end");
        return false;
    }

    return true;
}

bool DefinitionReadStringField(XMLParser* theXmlParser, char** theValue)
{
    SexyString aStringValue;
    if (!DefinitionReadXMLString(theXmlParser, &aStringValue))
    {
        return false;
    }

    if (aStringValue.size() == 0)
    {
        *theValue = "";
    }
    else
    {
        *theValue = (char*)DefinitionAlloc(aStringValue.size() + 1);  // 上游少了 + 1：测试版 4401F0 是 add eax,1 / push eax / call DefinitionAlloc
        strcpy(*theValue, aStringValue.c_str());
    }

    return true;
}

bool DefinitionReadIntField(XMLParser* theXmlParser, int* theValue)
{
    SexyString aStringValue;
    if (!DefinitionReadXMLString(theXmlParser, &aStringValue))
    {
        return false;
    }
    // 照测试版 4402D0 的机器码排：失败的那一支在前面（je 跳到最后的 return true）。下面的 Float／Enum／Vector2 同一个形状
    if (sexysscanf(aStringValue.c_str(), _S("%d"), theValue) != 1)
    {
        DefinitionXmlError(theXmlParser, "Can't parse int value '%s'", aStringValue.c_str());
        return false;
    }

    return true;
}

bool DefinitionReadFloatField(XMLParser* theXmlParser, float* theValue)
{
    SexyString aStringValue;
    if (!DefinitionReadXMLString(theXmlParser, &aStringValue))
    {
        return false;
    }

    if (sexysscanf(aStringValue.c_str(), _S("%f"), theValue) != 1)
    {
        DefinitionXmlError(theXmlParser, "Can't parse float value '%s'", aStringValue.c_str());
        return false;
    }

    return true;
}

bool DefinitionReadFlagField(XMLParser* theXmlParser, SexyString elementName, uint* resultValue, DefSymbol* theSymbolMap)  // theElementName 原为 const SexyString&。测试版 4404D0 是传值（?DefinitionReadFlagField@@YA_NPAVXMLParser@Sexy@@V?$basic_string@…@std@@PAIPAVDefSymbol@@@Z）  // 名字照测试版 PDB：theElementName→elementName、theResultValue→resultValue  // 名字照测试版 PDB：aValue→aFlag、aFlag→aValue
{
    int aFlag;
    if (!DefSymbolValueFromString(theSymbolMap, elementName.c_str(), &aFlag))
    {
        return false;
    }

    SexyString aStringValue;
    if (!DefinitionReadXMLString(theXmlParser, &aStringValue))
    {
        return false;
    }

    int aValue;
    if (sexysscanf(aStringValue.c_str(), _S("%d"), &aValue) != 1)  // 原为 "%f %f"：测试版 4404D0 引用的字串只有 "%d" 和下面那一句
    {
        DefinitionXmlError(theXmlParser, "Can't parse int value '%s'", aStringValue.c_str());
        return false;
    }

    if (aValue) *resultValue |= 1 << aFlag; else *resultValue &= ~(1 << aFlag);

    return true;
}

bool DefinitionReadEnumField(XMLParser* theXmlParser, int* theValue, DefSymbol* symbolMap)  // 名字照测试版 PDB：theSymbolMap→symbolMap
{
    SexyString aStringValue;
    if (!DefinitionReadXMLString(theXmlParser, &aStringValue))
    {
        return false;
    }

    if (!DefSymbolValueFromString(symbolMap, aStringValue.c_str(), theValue))
    {
        DefinitionXmlError(theXmlParser, "Can't parse enum value '%s'", aStringValue.c_str());
        return false;
    }

    return true;
}

bool DefinitionReadVector2Field(XMLParser* theXmlParser, SexyVector2* theValue)
{
    SexyString aStringValue;
    if (!DefinitionReadXMLString(theXmlParser, &aStringValue))
    {
        return false;
    }
    // 测试版 440760：sscanf 多推一个 lea edx,[eax+4]（&theValue->y），结果和 2 比（上游只传一个指针、和 1 比）
    if (sexysscanf(aStringValue.c_str(), _S("%f %f"), &theValue->x, &theValue->y) != 2)
    {
        DefinitionXmlError(theXmlParser, "Can't parse vector2 value '%s'", aStringValue.c_str());
        return false;
    }

    return true;
}

void* DefinitionAlloc(int theSize)
{
    void* aPtr = operator new[](theSize);
    TOD_ASSERT(aPtr);
    memset(aPtr, 0, theSize);
    return aPtr;
}


























bool DefinitionReadArrayField(XMLParser* theXmlParser, DefinitionArrayDef* theArray, DefField* theField)
{
    DefMap* aDefMap = (DefMap*)theField->mExtraData;

    if (theArray->mArrayCount == 0)
    {
        theArray->mArrayCount = 1;
        theArray->mArrayData = DefinitionAlloc(aDefMap->mDefSize);
    }
    else
    {
        if (theArray->mArrayCount >= 1 && (theArray->mArrayCount == 1 || (theArray->mArrayCount & (theArray->mArrayCount - 1)) == 0))  // 当 theArray 中已存在元素，且元素的个数为 2 的整数次幂时。上游最后一个括号括错了（& 的右边变成 (n - 1) == 0）。测试版 43E3A0：lea edx,[eax-1] / test eax,edx / jne
        {
            void* anOldData = theArray->mArrayData;
            theArray->mArrayData = DefinitionAlloc(2 * theArray->mArrayCount * aDefMap->mDefSize);
            memcpy(theArray->mArrayData, anOldData, theArray->mArrayCount * aDefMap->mDefSize);
            delete[] anOldData;
        }

        theArray->mArrayCount++;
    }

    void* aDefinition = (unsigned char*)theArray->mArrayData + aDefMap->mDefSize * (theArray->mArrayCount - 1);

    if (!DefinitionLoadMap(theXmlParser, aDefMap, aDefinition))  // 失败的那一支在前（测试版 43E3A0 的 jne 跳到最后的 return true）
    {
        DefinitionXmlError(theXmlParser, "failed to read sub def");
        return false;
    }

    return true;
}












































//0x443BE0
bool DefinitionLoadImage(Image** theImage, SexyString theName)  // 名字照测试版 PDB：anImage→aImageRef、aImageRef→anImage（两个对调）
{
    if (theName.size() == 0)  // 说明见档尾（DefinitionLoadImage）
    {
        *theImage = NULL;
        return true;
    }

    SharedImageRef aImageRef = gSexyAppBase->mResourceManager->LoadImage(theName);  // 说明见档尾（DefinitionLoadImage #2）

    if ((Image*)aImageRef != NULL)
    {
        *theImage = (Image*)aImageRef;
        return true;
    }

    for (int i = 0; i < LENGTH(gDefLoadResPaths); i++)  // 从可能的贴图路径中手动加载贴图
    {
        int aNameLen = theName.size();
        int aPrefixLen = strlen(gDefLoadResPaths[i].mPrefix);


        if (aPrefixLen < aNameLen)
        {
            // [1051]原为 aLoadResPath.mDirectory + theName.substr(…)（operator+(const char*, const string&)）。原版先 substr、
            // 再 443CF5～443D21 用 mDirectory 建一个字串（strlen 回圈＋call 404330 assign），443D38 call 41E340（两个字串相加）
            // [1051]substr 的长度是 aNameLen - aPrefixLen：443CD3 sub edx,eax / 443CD5 push edx（长度）、443CD6 mov ecx,eax（起点）、
            SexyString aPathToTry = SexyString(gDefLoadResPaths[i].mDirectory) + theName.substr(aPrefixLen, aNameLen - aPrefixLen);  // 443CE6 call 42FB60。原为 substr(aPrefixLen, aNameLen)（substr 会把长度截到剩余长度，结果相同）

            SharedImageRef anImage = gSexyAppBase->GetSharedImage(aPathToTry);

            if ((Image*)anImage != NULL)
            {
                TodHesitationTrace("Load Image '%s'", theName.c_str());
                TodAddImageToMap(&anImage, theName);
                TodMarkImageForSanding((Image*)anImage);
                *theImage = (Image*)anImage;
                return true;
            }
        }
    }
    *theImage = NULL;  // [1051] 上游没有这一句。原版 443E57 mov edx,[esp+0A8h] / 443E62 mov [edx],ebx（ebx 为 0）之后才 return false
    return false;
}

bool DefinitionReadImageField(XMLParser* theXmlParser, Image** theImage)  // 名字照测试版 PDB：aMessgae→aMessage
{
    SexyString aStringValue;
    if (!DefinitionReadXMLString(theXmlParser, &aStringValue))
    {
        return false;
    }
    // 照测试版 440870 的机器码写（这个函数在 1051 没有机器码）：转换字串的调用（5A31F0）是在准备 DefinitionLoadImage 的传值参数时做的
    if (!DefinitionLoadImage(theImage, SexyStringToString(aStringValue)))  // 说明见档尾（DefinitionReadImageField）
    {
        std::string aMessage = StrFormat("Failed to find image '%s' in %s", aStringValue.c_str(), theXmlParser->GetFileName().c_str());
        TodErrorMessageBox(aMessage.c_str(), "Missing image");
    }

    return true;
}

bool DefinitionLoadFont(Font** theFont, SexyString theName)  //0x443F60
{
    *theFont = gSexyAppBase->mResourceManager->LoadFont(SexyStringToString(theName));  // 说明见档尾（DefinitionLoadFont）

    if (*theFont == NULL)
    {
        return false;
    }

    return true;
}

bool DefinitionReadFontField(XMLParser* theXmlParser, Font** theFont)  // 名字照测试版 PDB：aMessgae→aMessage
{
    SexyString aStringValue;
    if (!DefinitionReadXMLString(theXmlParser, &aStringValue))
    {
        return false;
    }
    // 照测试版 4409E0 的机器码写，和上面的 DefinitionReadImageField 同一个形状（说明在那里）
    if (!DefinitionLoadFont(theFont, SexyStringToString(aStringValue)))
    {
        std::string aMessage = StrFormat("Failed to find font '%s' in %s", aStringValue.c_str(), theXmlParser->GetFileName().c_str());
        TodErrorMessageBox(aMessage.c_str(), "Missing font");
    }

    return true;
}



// 以下四个函数上游没有：测试版 Definition.obj 的 DefParseTrackTime（43D5A0）、DefParseTrackCurve（43D630）、
//        DefParseTrackRangeNode（43D6A0）与 static 的 sFindEvenlySpacedTime（43D770），测试版行号 436～617，照测试版的机器码写。DefParseTrackCurve 的 aWordLen 在已查的测试版局部变量记录和上游中均未找到，名字是选的。
//        只有 DefinitionReadFloatTrackField 用到（release 版读 XML 的整条呼叫链没有人呼叫，1051 没有机器码）。sFindEvenlySpacedTime 的 aLastIndex、aNextIndex 和 aPrevNode 在已查的测试版局部变量记录和上游中均未找到，名字是选的。
bool DefParseTrackTime(const char*& thePtr, FloatParameterTrackNode* theNode)
{
    thePtr += strspn(thePtr, " \t");

    if (*thePtr != ',')
    {
        theNode->mTime = -1.0f;
    }
    else
    {

        thePtr++;

        thePtr += strspn(thePtr, " \t");

        float aTimeInCentiSeconds;
        if (sscanf(thePtr, "%f", &aTimeInCentiSeconds) != 1)
        {
            return false;
        }

        theNode->mTime = aTimeInCentiSeconds * 0.01f;


        thePtr += strcspn(thePtr, " \t");
    }
    return true;
}



















TodCurves DefParseTrackCurve(const char*& thePtr)
{
    int aWordLen = strcspn(thePtr, " \t");
    char aWordCopy[32];



    if (aWordLen == 0 || aWordLen >= sizeof(aWordCopy))
    {
        return TodCurves::CURVE_LINEAR;
    }

    strncpy(aWordCopy, thePtr, aWordLen);
    aWordCopy[aWordLen] = '\0';

    TodCurves aCurve;
    if (!DefSymbolValueFromString(gDefTrackEaseSymbols, aWordCopy, (int*)&aCurve))
    {
        return TodCurves::CURVE_LINEAR;
    }

    thePtr += aWordLen;

    return aCurve;
}

bool DefParseTrackRangeNode(const char*& thePtr, FloatParameterTrackNode* theNode)
{

    thePtr++;

    if (sscanf(thePtr, "%f", &theNode->mLowValue) != 1)
    {
        return false;
    }


    thePtr += strcspn(thePtr, "] \t");

    if (*thePtr == '\0')
    {
        return false;
    }

    thePtr += strspn(thePtr, " \t");

    if (*thePtr == ']')
    {
        theNode->mHighValue = theNode->mLowValue;
    }
    else
    {
        theNode->mDistribution = DefParseTrackCurve(thePtr);

        thePtr += strspn(thePtr, " \t");

        if (sscanf(thePtr, "%f", &theNode->mHighValue) != 1)
        {
            return false;
        }


        thePtr += strcspn(thePtr, "]");

        if (*thePtr != ']')

            return false;
    }



    thePtr++;

    if (!DefParseTrackTime(thePtr, theNode))
        return false;
    return true;



}






























static float sFindEvenlySpacedTime(FloatParameterTrack* theTrack, int theCurIndex)
{
    if (theCurIndex == 0)
        return 0.0f;

    int aLastIndex = theTrack->mCountNodes - 1;
    if (theCurIndex == aLastIndex)
        return 1.0f;

    float aNextTime = 1.0f;
    int aNextIndex = aLastIndex;
    for (int i = theCurIndex + 1; i < theTrack->mCountNodes; i++)
    {
        if (theTrack->mNodes[i].mTime < 0.0f)
            continue;

        aNextTime = theTrack->mNodes[i].mTime;
        aNextIndex = i;
    }

    float aFraction = 1.0f / (aNextIndex - theCurIndex + 1);
    FloatParameterTrackNode* aPrevNode = &theTrack->mNodes[theCurIndex - 1];
    return aPrevNode->mTime + (aNextTime - aPrevNode->mTime) * aFraction;
}




// 原为空壳（一段注释与 return true）。照测试版 440B50（行号 622～709）的机器码写；release 版没有人呼叫，1051 没有机器码
bool DefinitionReadFloatTrackField(XMLParser* theXmlParser, FloatParameterTrack* theTrack)
{
    SexyString aStringValue;
    if (!DefinitionReadXMLString(theXmlParser, &aStringValue))
        return false;

    theTrack->mCountNodes = 0;

    const char* aPtr = aStringValue.c_str();

    FloatParameterTrackNode aNodeArray[10];
    memset(aNodeArray, 0, sizeof(aNodeArray));

    for (int i = 0; i < 10; i++)
    {
        aPtr += strspn(aPtr, " \t");

        if (*aPtr == '\0')
            break;

        if (*aPtr == '[')
        {
            if (!DefParseTrackRangeNode(aPtr, &aNodeArray[i]))
            {
                DefinitionXmlError(theXmlParser, "Can't parse track '%s'", aStringValue.c_str());
                return false;
            }
        }
        else
        {
            // 测试版第 657 行一行 74 字节（应是内联的呼叫）；测试版行号表 463～482 行没有机器码，推测 464～480 是一个被内联的小函数（名字不详），这里直接写在分支里
            bool aSucceed = false;
            if (sscanf(aPtr, "%f", &aNodeArray[i].mLowValue) == 1)
            {
                aNodeArray[i].mHighValue = aNodeArray[i].mLowValue;
                aNodeArray[i].mDistribution = TodCurves::CURVE_LINEAR;
                aPtr += strcspn(aPtr, ", \t");
                aSucceed = DefParseTrackTime(aPtr, &aNodeArray[i]);
            }
            if (!aSucceed)
            {
                DefinitionXmlError(theXmlParser, "Can't parse track '%s'", aStringValue.c_str());
                return false;
            }
        }

        aPtr += strspn(aPtr, " \t");
        aNodeArray[i].mCurveType = DefParseTrackCurve(aPtr);

        theTrack->mCountNodes++;
    }

    if (theTrack->mCountNodes == 0)
    {
        DefinitionXmlError(theXmlParser, "track must have node");
        return false;
    }

    int aSize = theTrack->mCountNodes * sizeof(FloatParameterTrackNode);
    theTrack->mNodes = (FloatParameterTrackNode*)DefinitionAlloc(aSize);
    memcpy(theTrack->mNodes, aNodeArray, aSize);

    float aPrevTime = 0.0f;
    for (int i = 0; i < theTrack->mCountNodes; i++)
    {
        FloatParameterTrackNode* aNode = &theTrack->mNodes[i];

        if (aNode->mTime >= 0.0f)
        {
            if (aNode->mTime < aPrevTime)
            {
                DefinitionXmlError(theXmlParser, "track time is out of order");
                return false;
            }

            if (aNode->mTime > 1.0f)
            {
                DefinitionXmlError(theXmlParser, "track time is too high");
                return false;
            }
        }
        else
        {
            aNode->mTime = sFindEvenlySpacedTime(theTrack, i);
        }

        aPrevTime = aNode->mTime;
    }

    return true;
}
bool DefinitionReadField(XMLParser* theXmlParser, DefMap* theDefMap, void* theDefinition, bool& theDone)  // theDone 原为 bool*（*theDone = true，呼叫处传 &aDone）。测试版 440EC0 是 bool&（?DefinitionReadField@@YA_NPAVXMLParser@Sexy@@PAVDefMap@@PAXAA_N@Z）
{
    if (theXmlParser->HasFailed())
    {
        return false;
    }

    XMLElement aXMLElement;
    if (!theXmlParser->NextElement(&aXMLElement))  // 读取下一个 XML 元素  // 说明见档尾（DefinitionReadField）
    {

        theDone = true;  // 没有下一个元素则表示读取完成（原为 *theDone = true）
        return true;
    }

    if (aXMLElement.mType == XMLElement::TYPE_END)
    {
        theDone = true;
        return true;
    }

    if (aXMLElement.mType != XMLElement::TYPE_START)  // 正常情况下，此处读取到的应是开始标签，而其他内容在后续的相应函数中读取
    {
        DefinitionXmlError(theXmlParser, "Missing element start");
        return false;
    }

    for (DefField* aField = theDefMap->mMapFields; *aField->mFieldName != '\0'; aField++)
    {
        void* pVar = (void*)((uint)theDefinition + aField->mFieldOffset);

        if (aField->mFieldType == DefFieldType::DT_FLAGS)
        {
            if (DefinitionReadFlagField(theXmlParser, aXMLElement.mValue, (uint*)pVar, (DefSymbol*)aField->mExtraData))
                return true;
        }



        if (stricmp(aXMLElement.mValue.c_str(), aField->mFieldName) == 0)  // 判断 aXMLElement 定义的是否为该成员变量
        {
            bool aSuccess;


            switch (aField->mFieldType)
            {
            case DefFieldType::DT_INT: aSuccess = DefinitionReadIntField(theXmlParser, (int*)pVar); break;
            case DefFieldType::DT_FLOAT: aSuccess = DefinitionReadFloatField(theXmlParser, (float*)pVar); break;
            case DefFieldType::DT_STRING: aSuccess = DefinitionReadStringField(theXmlParser, (char**)pVar); break;
            case DefFieldType::DT_ENUM: aSuccess = DefinitionReadEnumField(theXmlParser, (int*)pVar, (DefSymbol*)aField->mExtraData); break;
            case DefFieldType::DT_VECTOR2: aSuccess = DefinitionReadVector2Field(theXmlParser, (SexyVector2*)pVar); break;
            case DefFieldType::DT_ARRAY: aSuccess = DefinitionReadArrayField(theXmlParser, (DefinitionArrayDef*)pVar, aField); break;
            case DefFieldType::DT_TRACK_FLOAT: aSuccess = DefinitionReadFloatTrackField(theXmlParser, (FloatParameterTrack*)pVar); break;
            case DefFieldType::DT_IMAGE: aSuccess = DefinitionReadImageField(theXmlParser, (Image**)pVar); break;
            case DefFieldType::DT_FONT: aSuccess = DefinitionReadFontField(theXmlParser, (Font**)pVar); break;
            default: TOD_ASSERT(false); break;
            }

            if (!aSuccess)
            {
                DefinitionXmlError(theXmlParser, "Failed to read '%s' field", aField->mFieldName);
                return false;
            }
            return true;
        }
    }

    DefinitionXmlError(theXmlParser, "Ignoring unknown element '%s'", aXMLElement.mValue.c_str());  // aXMLElement 未定义任何成员变量时



    return false;
}


























void DefinitionFillWithDefaults(DefMap* theDefMap, void* theDefinition)
{
    memset(theDefinition, NULL, theDefMap->mDefSize);  // 将 theDefinition 初始化填充为 0

    for (DefField* aField = theDefMap->mMapFields; *aField->mFieldName != '\0'; aField++)  // 遍历 theDefinition 的每一个成员变量



        if (aField->mFieldType == DefFieldType::DT_STRING)


            *(char**)((uint)theDefinition + aField->mFieldOffset) = "";  // 将所有 char* 类型的成员变量赋值为空字符数组的指针



}

bool DefinitionLoadMap(XMLParser* theXmlParser, DefMap* theDefMap, void* theDefinition)
{
    if (theDefMap->mConstructorFunc)
    {
        theDefMap->mConstructorFunc(theDefinition);  // 利用构造函数构造 theDefinition
    }
    else
    {
        DefinitionFillWithDefaults(theDefMap, theDefinition);  // 以默认值填充 theDefinition
    }

    bool aDone = false;
    while (!aDone)
    {
        if (!DefinitionReadField(theXmlParser, theDefMap, theDefinition, aDone))  // 原为 &aDone；这里参数是 bool&
        {
            return false;
        }
    }



    return true;
}

































// 以下五个函数上游没有：测试版 Definition.obj 的公开符号 DefinitionGetArraySize（43D8D0）、DefGetSizeImage（43E500）、
//        TodFindFontPath（43EC20）、DefGetSizeFont（43EF10）、DefinitionGetDeepSize（43EFC0），测试版行号 889～1007
//        （DefinitionLoadMap 之后、DefReadFromCacheArray 之前），照测试版的机器码写。只有 DefinitionWriteCompiledFile 用到，1051 没有机器码
int DefinitionGetArraySize(DefinitionArrayDef* theArray, DefMap* theDefMap)
{


    int aSize = theArray->mArrayCount * theDefMap->mDefSize + sizeof(int);

    for (int i = 0; i < theArray->mArrayCount; i++)
    {
        void* aDefinition = (void*)((int)theArray->mArrayData + theDefMap->mDefSize * i);
        aSize += DefinitionGetDeepSize(theDefMap, aDefinition);
    }

    return aSize;
}











int DefGetSizeImage(Image** theImage)
{
    std::string aPath;

    if (*theImage)
    {
        if (!TodFindImagePath(*theImage, aPath))
        {
            TOD_ASSERT();
        }
    }

    return aPath.size() + sizeof(int);
}

bool TodFindFontPath(Font* theFont, std::string& thePath)
{

    std::string aFile = ((ImageFont*)theFont)->mFontData->mSourceFile;


    TOD_ASSERT(aFile.length() > 4);

    // 下面四处写 _strnicmp，不写 strnicmp（OLDNAMES 的别名）：1051 与测试版的 CRT 次序里 strnicmp.obj 都在 Definition 那一段（ftell 之后）载入＝Definition 直接引用 _strnicmp；测试版 TodFindFontPath（43ECBA 起）呼叫它四次
    if (_strnicmp(aFile.c_str(), "fonts\\", 6) == 0 || _strnicmp(aFile.c_str(), "fonts/", 6) == 0)
    {
        thePath = "FONT_" + StringToUpper(aFile.substr(6, aFile.length() - 10));
    }

    else if (_strnicmp(aFile.c_str(), "data\\", 5) == 0 || _strnicmp(aFile.c_str(), "data/", 5) == 0)
    {
        thePath = "FONT_" + StringToUpper(aFile.substr(5, aFile.length() - 9));
    }
    else
    {
        thePath = "FONT_" + StringToUpper(aFile.substr(0, aFile.length() - 4));
    }

    return true;





}

int DefGetSizeFont(Font** theFont)
{
    std::string aPath;

    if (*theFont)
    {
        if (!TodFindFontPath(*theFont, aPath))
        {
            TOD_ASSERT();
        }
    }

    return aPath.size() + sizeof(int);
}


int DefinitionGetDeepSize(DefMap* theDefMap, void* theDefinition)
{
    int aSize = 0;
    for (DefField* aField = theDefMap->mMapFields; *aField->mFieldName != '\0'; aField++)
    {
        void* aVar = (void*)((int)theDefinition + aField->mFieldOffset);

        switch (aField->mFieldType)
        {
        case DefFieldType::DT_STRING:
            aSize += strlen(*(char**)aVar) + sizeof(int);
            break;
        case DefFieldType::DT_ARRAY:

            aSize += DefinitionGetArraySize((DefinitionArrayDef*)aVar, (DefMap*)aField->mExtraData);
            break;
        case DefFieldType::DT_IMAGE:

            aSize += DefGetSizeImage((Image**)aVar);
            break;
        case DefFieldType::DT_FONT:

            aSize += DefGetSizeFont((Font**)aVar);
            break;
        case DefFieldType::DT_TRACK_FLOAT:

            aSize += ((FloatParameterTrack*)aVar)->mCountNodes * sizeof(FloatParameterTrackNode) + sizeof(int);
            break;
        }
    }

    return aSize;
}









//0x444020
bool DefReadFromCacheArray(void** theReadPtr, DefinitionArrayDef* theArray, DefMap* theDefMap)
{
    int aDefSize;
    SMemR(theReadPtr, &aDefSize, sizeof(int));  // 先读取一个整数表示 theDefMap 描述的定义结构类的大小
    if (aDefSize != theDefMap->mDefSize)  // 比较其与当前给出的定义结构图声明的大小是否一致
    {
        TodTrace("cache has old def: array size");
        return false;
    }

    if (theArray->mArrayCount == 0)  // 如果类中没有实例，则无需读取
    {
        return true;
    }
    // [1051] 原为 int aArraySize = aDefSize * mArrayCount 存起来用两次、回圈里用 pData。原版 44404F imul eax,ecx（mArrayCount × mDefSize，
    void* pData = DefinitionAlloc(theArray->mArrayCount * theDefMap->mDefSize);  // 申请内存并初始化填充为 0  // ecx 是比较时读的 theDefMap->mDefSize）、444065 memset 之后重读 [ebx+4] / imul edi,[ebp+4] 再算一次给 SMemR、444089 回圈里 add eax,[ebx] 读 mArrayData
    theArray->mArrayData = pData;
    SMemR(theReadPtr, pData, theArray->mArrayCount * theDefMap->mDefSize);  // 仍然是粗略读取全部数据，然后再根据 theDefMap 的结构字段数组修复指针

    for (int i = 0; i < theArray->mArrayCount; i++)
    {
        void* aData = (void*)((int)theArray->mArrayData + theDefMap->mDefSize * i);  // 表示 pData[i]  // [1051] 原为直接写在引数里。原版 444083～44408B 先算完这个位址并 push，44408C 才读 theReadPtr
        if (!DefMapReadFromCache(theReadPtr, theDefMap, aData))

            return false;
    }


    return true;
}

bool DefReadFromCacheFloatTrack(void** theReadPtr, FloatParameterTrack* theTrack)  //0x4440B0
{
    SMemR(theReadPtr, &theTrack->mCountNodes, sizeof(int));
    if (theTrack->mCountNodes > 0)
    {
        theTrack->mNodes = (FloatParameterTrackNode*)DefinitionAlloc(theTrack->mCountNodes * sizeof(FloatParameterTrackNode));  // [1051] 原为先存进区域变数 aSize。原版 4440B0：4440EC mov [eax],ebx（写 mNodes）之后 4440EE mov eax,[ebp] / lea edi,[eax+4*eax] / add edi,edi ×2 重读个数、重算大小——两处各自写算式
        SMemR(theReadPtr, theTrack->mNodes, theTrack->mCountNodes * sizeof(FloatParameterTrackNode));
    }
    return true;
}

bool DefReadFromCacheString(void** theReadPtr, char** theString)  //0x444110
{
    int aLen;
    SMemR(theReadPtr, &aLen, sizeof(int));

    TOD_ASSERT(aLen >= 0 && aLen < 100000);  // 原为 <=。测试版 DefReadFromCacheString 的条件字串是 aLen >= 0 && aLen < 100000

    if (aLen == 0)

        *theString = "";
    else
    {
        // [1051] 原为先存进区域变数 aPtr。原版 44415E mov [ebp],ebx（写进 *theString）、SMemR 之后 444166 mov eax,[ebp] /
        *theString = (char*)DefinitionAlloc(aLen + 1);  // 44416A mov byte [edi+eax],0（经由 *theString 重读再补 '\0'）
        SMemR(theReadPtr, *theString, aLen);
        (*theString)[aLen] = '\0';
    }

    return true;
}

bool DefReadFromCacheImage(void** theReadPtr, Image** theImage)  //0x444180
{
    int aLen;
    SMemR(theReadPtr, &aLen, sizeof(int));  // 读取贴图标签字符数组的长度
    char* aImageName = (char*)_alloca(aLen + 1);  // 在栈上分配贴图标签字符数组的内存空间
    SMemR(theReadPtr, aImageName, aLen);  // 读取贴图标签字符数组
    aImageName[aLen] = '\0';

    *theImage = NULL;

    if (aImageName[0] != '\0')
    {
        if (!DefinitionLoadImage(theImage, aImageName))
            return false;
    }



    return true;
}

bool DefReadFromCacheFont(void** theReadPtr, Font** theFont)  //0x444220
{
    int aLen;
    SMemR(theReadPtr, &aLen, sizeof(int));  // 读取字体标签字符数组的长度
    char* aFontName = (char*)_alloca(aLen + 1);  // 在栈上分配字体标签字符数组的内存空间
    SMemR(theReadPtr, aFontName, aLen);  // 读取字体标签字符数组
    aFontName[aLen] = '\0';

    *theFont = NULL;

    if (aFontName[0] != '\0')
    {
        if (!DefinitionLoadFont(theFont, aFontName))
            return false;
    }



    return true;
}

bool DefMapReadFromCache(void** theReadPtr, DefMap* theDefMap, void* theDefinition)  //0x4442C0
{
    for (DefField* aField = theDefMap->mMapFields; *aField->mFieldName != '\0'; aField++)  // 分别确认每一个成员变量，并修复其中的指针类型和标志类型的变量
    {
        bool aSucceed = true;
        void* aDest = (void*)((int)theDefinition + aField->mFieldOffset);  // 指向该成员变量的指针
        switch (aField->mFieldType)
        {
        case DefFieldType::DT_STRING:
            aSucceed = DefReadFromCacheString(theReadPtr, (char**)aDest);



            break;
        case DefFieldType::DT_ARRAY:

            aSucceed = DefReadFromCacheArray(theReadPtr, (DefinitionArrayDef*)aDest, (DefMap*)aField->mExtraData);



            break;
        case DefFieldType::DT_IMAGE:

            aSucceed = DefReadFromCacheImage(theReadPtr, (Image**)aDest);



            break;
        case DefFieldType::DT_FONT:

            aSucceed = DefReadFromCacheFont(theReadPtr, (Font**)aDest);



            break;
        case DefFieldType::DT_TRACK_FLOAT:

            aSucceed = DefReadFromCacheFloatTrack(theReadPtr, (FloatParameterTrack*)aDest);
            break;
        }
        if (!aSucceed)
            return false;
    }





    return true;
}




//0x444380
int DefinitionCalcHashSymbolMap(int aSchemaHash, DefSymbol* theSymbolMap)  // 这三个算校验值的函数传回 int：依 0.9.9.1029
{
    while (theSymbolMap->mSymbolName != NULL)
    {
        aSchemaHash = crc32(aSchemaHash, (const Bytef*)theSymbolMap->mSymbolName, strlen(theSymbolMap->mSymbolName));
        aSchemaHash = crc32(aSchemaHash, (const Bytef*)&theSymbolMap->mSymbolValue, sizeof(int)); theSymbolMap++;
    }

    return aSchemaHash;
}
int DefinitionCalcHashDefMap(int aSchemaHash, DefMap* theDefMap, TodList<DefMap*>& theProcessMaps)  //0x4443D0  // 名字照测试版 PDB：theProgressMaps→theProcessMaps
{
    for (TodListNode<DefMap*>* aNode = theProcessMaps.mHead; aNode != NULL; aNode = aNode->mNext)
        if (aNode->mValue == theDefMap)


            return aSchemaHash;


    theProcessMaps.AddTail(theDefMap);

    aSchemaHash = crc32(aSchemaHash, (Bytef*)&theDefMap->mDefSize, sizeof(int));

    for (DefField* aField = theDefMap->mMapFields; *aField->mFieldName != '\0'; aField++)
    {
        aSchemaHash = crc32(aSchemaHash, (Bytef*)&aField->mFieldType, sizeof(DefFieldType));
        aSchemaHash = crc32(aSchemaHash, (Bytef*)&aField->mFieldOffset, sizeof(int));

        switch (aField->mFieldType)
        {
        case DefFieldType::DT_ARRAY:
            aSchemaHash = DefinitionCalcHashDefMap(aSchemaHash, (DefMap*)aField->mExtraData, theProcessMaps);
            break;
        case DefFieldType::DT_ENUM:
        case DefFieldType::DT_FLAGS:

            aSchemaHash = DefinitionCalcHashSymbolMap(aSchemaHash, (DefSymbol*)aField->mExtraData);
            break;
        }
    }
    return aSchemaHash;

}

int DefinitionCalcHash(DefMap* theDefMap)  //0x444490  // 名字照测试版 PDB：aProgressMaps→aProcessMaps
{
    TodList<DefMap*> aProcessMaps;
    // 原为把 crc32(…) + 1 写在引数里。测试版 43E5B0 第 1227 行单独呼叫 crc32（43E5E2）、第 1228 行才推其他引数：
    // 连 + 1 一起先存区域变量时和测试版逐指令相同（只存 crc32 时 add 的位置差一条）
    int aSchemaHash = crc32(0L, (Bytef*)Z_NULL, NULL) + 1;
    int aResult = DefinitionCalcHashDefMap(aSchemaHash, theDefMap, aProcessMaps);
    return aResult;  // [1051] 上游这里还有 aProgressMaps.RemoveAll();。原版只在 4444E5 call 518B50 一次（内联的解构式）；例外处理的栈展开函数 640960 跳到 445200，那是 ~TodList 的本体（jmp 518B50）
}



































// 以下六个函数上游没有：测试版 Definition.obj 的公开符号 DefWriteToCacheArray（43DAF0）、DefWriteToCacheString（43DB50）、
//        DefWriteToCacheImage（43E630）、DefWriteToCacheFont（43F1C0）、DefMapWriteToCache（43F2A0）、DefinitionCompressCompiledBuffer（43DBA0），
//        测试版行号 1270～1432（DefinitionCalcHash 之后、DefinitionUncompressCompiledBuffer 之前），照测试版的机器码写。1051 没有机器码
void DefWriteToCacheArray(void** theWritePtr, DefinitionArrayDef* theArray, DefMap* theDefMap)
{
    SMemW(theWritePtr, &theDefMap->mDefSize, sizeof(int));

    SMemW(theWritePtr, theArray->mArrayData, theArray->mArrayCount * theDefMap->mDefSize);

    for (int i = 0; i < theArray->mArrayCount; i++)
    {
        void* aDefinition = (void*)((int)theArray->mArrayData + theDefMap->mDefSize * i);
        DefMapWriteToCache(theWritePtr, theDefMap, aDefinition);
    }
}










void DefWriteToCacheString(void** theWritePtr, const char* theString)
{
    int aLen = strlen(theString);
    SMemW(theWritePtr, &aLen, sizeof(int));
    if (aLen > 0)
    {
        SMemW(theWritePtr, theString, aLen);
    }
}

void DefWriteToCacheImage(void** theWritePtr, Image** theImage)
{
    std::string aPath;

    if (*theImage)
    {
        if (!TodFindImagePath(*theImage, aPath))
        {
            TOD_ASSERT();
        }
    }

    int aLen = aPath.size();
    SMemW(theWritePtr, &aLen, sizeof(int));
    if (aLen > 0)
    {
        SMemW(theWritePtr, aPath.c_str(), aLen);
    }
}

void DefWriteToCacheFont(void** theWritePtr, Font** theFont)
{
    std::string aPath;

    if (*theFont)
    {
        if (!TodFindFontPath(*theFont, aPath))
        {
            TOD_ASSERT();
        }
    }

    int aLen = aPath.size();
    SMemW(theWritePtr, &aLen, sizeof(int));
    if (aLen > 0)
    {
        SMemW(theWritePtr, aPath.c_str(), aLen);
    }
}

void DefMapWriteToCache(void** theWritePtr, DefMap* theDefMap, void* theDefinition)
{
    for (DefField* aField = theDefMap->mMapFields; *aField->mFieldName != '\0'; aField++)
    {
        void* aDest = (void*)((int)theDefinition + aField->mFieldOffset);

        switch (aField->mFieldType)
        {
        case DefFieldType::DT_STRING:
            DefWriteToCacheString(theWritePtr, *(char**)aDest);
            break;
        case DefFieldType::DT_ARRAY:

            DefWriteToCacheArray(theWritePtr, (DefinitionArrayDef*)aDest, (DefMap*)aField->mExtraData);
            break;
        case DefFieldType::DT_IMAGE:

            DefWriteToCacheImage(theWritePtr, (Image**)aDest);
            break;
        case DefFieldType::DT_FONT:

            DefWriteToCacheFont(theWritePtr, (Font**)aDest);
            break;
        case DefFieldType::DT_TRACK_FLOAT:
        {
            FloatParameterTrack* aTrack = (FloatParameterTrack*)aDest;  // 测试版第 1366 行一行 41 字节（内联的呼叫）；1281～1291 行没有代码，像是那里有一个八行的小函数（推测，名字不详）。这里直接写在 case 里
            SMemW(theWritePtr, &aTrack->mCountNodes, sizeof(int));
            if (aTrack->mCountNodes > 0)
            {
                SMemW(theWritePtr, aTrack->mNodes, aTrack->mCountNodes * sizeof(FloatParameterTrackNode));
            }
            break;
        }
        }
    }
}





































void* DefinitionCompressCompiledBuffer(unsigned char* theBuffer, size_t theBufferSize, size_t* theResultSize)
{
    size_t aExtraSize = theBufferSize / 100;
    size_t aCompressedBufferSize = theBufferSize + aExtraSize + 12;
    unsigned char* aCompressedBuffer = (unsigned char*)DefinitionAlloc(aCompressedBufferSize + sizeof(CompressedDefinitionHeader));
    ulong aCompressedSize = aCompressedBufferSize;


    int aResult = compress(aCompressedBuffer + sizeof(CompressedDefinitionHeader), &aCompressedSize, theBuffer, theBufferSize);
    TOD_ASSERT(aResult == Z_OK);
    TOD_ASSERT(aCompressedSize < aCompressedBufferSize);


    CompressedDefinitionHeader* aHeader = (CompressedDefinitionHeader*)aCompressedBuffer;
    aHeader->mCookie = COMPILED_DEF_COOKIE;
    aHeader->mUncompressedSize = theBufferSize;
    *theResultSize = aCompressedSize + sizeof(CompressedDefinitionHeader);
    return aCompressedBuffer;
}

void* DefinitionUncompressCompiledBuffer(unsigned char* theCompressedBuffer, size_t theCompressedBufferSize, size_t* theUncompressedSize, const SexyString& theCompiledFilePath)  //0x444500 : UnCompress(&theUncompressedSize, theCompressedBufferSize, esi = *theCompressedBuffer)
{
    if (theCompressedBufferSize < 8)  // theCompressedBuffer 的前两个四字节存有特殊数据，此处检测其长度是否足够 8 字节（即 2 个四字节）
    {
        TodTrace("Compile def too small '%s'", theCompiledFilePath.c_str());  // 字串照测试版的字串表（上游少了 '%s'）
        return NULL;
    }
    // 将 theCompressedBuffer 的前两个四字节视为一个 CompressedDefinitionHeader
    CompressedDefinitionHeader* aHeader = (CompressedDefinitionHeader*)theCompressedBuffer;

    if (aHeader->mCookie != COMPILED_DEF_COOKIE)
    {
        TodTrace("Compiled file cookie wrong: %s\n", theCompiledFilePath.c_str());  // 字串照测试版的字串表（上游把 file 写成 fire）
        return NULL;
    }
    
    Bytef* aUncompressedBuffer = (Bytef*)DefinitionAlloc(aHeader->mUncompressedSize);
    Bytef* aSrc = (Bytef*)((int)theCompressedBuffer + sizeof(CompressedDefinitionHeader));  // 实际解压数据从第 3 个四字节开始



    ulong aUncompressedSizeResult = aHeader->mUncompressedSize, aSrcSize = theCompressedBufferSize - sizeof(CompressedDefinitionHeader);  // 用作出参的未压缩数据实际长度  [1051] 原版先设成表头里的长度（原为未初始化）
    int aResult = uncompress(aUncompressedBuffer, &aUncompressedSizeResult, aSrc, aSrcSize);
    TOD_ASSERT(aResult == Z_OK);
    TOD_ASSERT(aUncompressedSizeResult == aHeader->mUncompressedSize);

    *theUncompressedSize = aHeader->mUncompressedSize;
    return aUncompressedBuffer;
}

bool DefinitionWriteCompiledFile(const SexyString& theCompiledFilePath, DefMap* theDefMap, void* theDefinition)  // 原为空壳（只有 return true）。照测试版 43F370（行号 1465～1510）的机器码写；release 版没有人呼叫，1051 没有机器码
{
    int aDefSize = theDefMap->mDefSize; aDefSize += DefinitionGetDeepSize(theDefMap, theDefinition); uint aBufferSize = aDefSize + sizeof(int);  // 分三句：测试版 43F394 先读 mDefSize 再呼叫（写成一个算式时先呼叫）、43F39E add esi,eax / lea ebx,[esi+4]

    void* aBuffer = DefinitionAlloc(aBufferSize);
    void* p = aBuffer;

    int aSchemaHash = DefinitionCalcHash(theDefMap);

    SMemW(&p, &aSchemaHash, sizeof(int));
    SMemW(&p, theDefinition, theDefMap->mDefSize);
    DefMapWriteToCache(&p, theDefMap, theDefinition);

    uint aWriteSize = (uint)p - (uint)aBuffer;
    TOD_ASSERT(aWriteSize == aBufferSize);



    uint aCompressedSize;
    void* aCompressedBuffer = DefinitionCompressCompiledBuffer((unsigned char*)aBuffer, aBufferSize, &aCompressedSize);

    delete[] aBuffer;

    MkDir(GetFileDir(theCompiledFilePath));

    FILE* pFile = fopen(theCompiledFilePath.c_str(), "wb");

    if (!pFile)
    {
        TodTrace(_S("Failed to open compiled file for writing: %s\n"), theCompiledFilePath.c_str());
        delete[] aCompressedBuffer;
        return false;
    }

    uint aWrittenLen = fwrite(aCompressedBuffer, 1, aCompressedSize, pFile);

    delete[] aCompressedBuffer;
    fclose(pFile);

    if (aWrittenLen != aCompressedSize)
    {
        TodTrace(_S("Failed to write compiled file: %s\n"), theCompiledFilePath.c_str());
        return false;
    }

    return true;
}

bool DefinitionCompileFile(const SexyString& theXMLFilePath, const SexyString& theCompiledFilePath, DefMap* theDefMap, void* aDefinition)  // theXMLFilePath 原为 const SexyString（传值）。测试版 441190 是 const&（?DefinitionCompileFile@@YA_NABV?$basic_string@…@std@@0PAVDefMap@@PAX@Z）  // 名字照测试版 PDB：theDefinition→aDefinition、aXMLParser→theXmlParser
{
    XMLParser theXmlParser;
    if (!theXmlParser.OpenFile(theXMLFilePath))
    {
        TodTrace(_S("XML file not found: %s\n"), theXMLFilePath.c_str());
        return false;
    }

    else if (!DefinitionLoadMap(&theXmlParser, theDefMap, aDefinition))
    {
        return false;
    }

    DefinitionWriteCompiledFile(theCompiledFilePath, theDefMap, aDefinition);

    return true;
}

bool DefinitionReadCompiledFile(const SexyString& theCompiledFilePath, DefMap* theDefMap, void* theDefinition)  //0x444560 : (eax = 档名，[esp+4] = theDefMap，[esp+8] = theDefinition) // 名字照测试版：aBufferPtr→p
{
    PerfTimer aTimer;
    aTimer.Start();
    PFILE* pFile = p_fopen(theCompiledFilePath.c_str(), _S("rb"));
    if (pFile)
    {
        p_fseek(pFile, 0, 2);  // 将读取位置的指针移动至文件末尾
        size_t aCompressedSize = p_ftell(pFile);  // 此时获取到的偏移量即为整个文件的大小
        p_fseek(pFile, 0, 0);  // 再把读取位置的指针移回文件开头
        void* aCompressedBuffer = DefinitionAlloc(aCompressedSize);
        // 读取文件，并判断实际读取的大小是否为完整的文件大小，若不等则判断为读取失败
        // [1051] 原为 bool aReadCompressedFailed = p_fread(...) != aCompressedSize;（比较在 fclose 之前，cmp / setne bl）。
        // 原版 444658 mov ebx,eax 先存读到的大小，p_fclose 之后 44468A cmp ebx,ebp（ebp = aCompressedSize）/ je
        size_t aReadSize = p_fread(aCompressedBuffer, sizeof(char), aCompressedSize, pFile);
        p_fclose(pFile);  // 关闭资源文件流并释放 pFile 占用的内存
        if (aReadSize != aCompressedSize)  // 判断是否读取成功
        {
            TodTrace(_S("Failed to read compiled file: %s\n"), theCompiledFilePath.c_str());
            delete[] aCompressedBuffer;
        }
        else
        {
            size_t aUncompressedSize;
            void* aUncompressedBuffer = DefinitionUncompressCompiledBuffer((unsigned char*)aCompressedBuffer, aCompressedSize, &aUncompressedSize, theCompiledFilePath);
            delete[] aCompressedBuffer;
            if (aUncompressedBuffer)
            {
                // 复制一份解压数据的指针用于读取时移动，原指针后续要用于计算读取区域大小及 delete[] 操作
                // 原为写在下面的 else 里（SMemR 之前）。原版 4446CC mov [esp+14h],ebp 在 4446D0 call DefinitionCalcHash 之前就存了这个指针，
                //        测试版 43F6E0 mov [esp+18h],esi 也在 43F6E4 call DefinitionCalcHash 之前（PDB 的区域变数 p）：宣告在计算校验值之前。
                 
                void* p = aUncompressedBuffer;
                uint aDefHash = DefinitionCalcHash(theDefMap);  // 计算 CRC 校验值，后将用于检测数据的完整性
                if (aUncompressedSize < theDefMap->mDefSize + sizeof(uint))  // 检测解压数据的长度是否足够“定义数据 + 一个校验值记录数据”的长度
                {
                    // [1051] 原为只印讯息、由函式末尾的 delete[] 与 return false 收尾。原版 4446E6 jae 之后直落 delete[]／xor al,al／ret，
                    //        444715 校验值不符时 jne 4446E8 跳回这一份：两处各自 delete[] 再 return false
                    TodTrace(_S("Compiled file size too small: %s\n"), theCompiledFilePath.c_str());
                    delete[] aUncompressedBuffer;
                    return false;
                }
                else
                {
                    uint aCashHash;
                    SMemR(&p, &aCashHash, sizeof(uint));  // 读取记录的 CRC 校验值
                    if (aCashHash != aDefHash)  // 判断校验值是否一致，若不一致则说明数据发生错误
                    {
                        TodTrace(_S("Compiled file schema wrong: %s\n"), theCompiledFilePath.c_str());
                        delete[] aUncompressedBuffer;
                        return false;
                    }
                    else
                    {
                        // ☆ 正式开始读取定义数据 ☆
                        // 初次粗略读取 theDefinition 原类型的定义数据，囫囵吞枣地将所有记录的数据全部读入到 theDefinition 中
                        // 此时 theDefinition 原本的非指针类型的数据将全部被正确读取，但其指针类型的变量会被读取并赋值为野指针
                        // 这些野指针的问题后续将会在 DefMapReadFromCache() 中借助相应 DefField 的 mExtraData 进行修复
                        SMemR(&p, theDefinition, theDefMap->mDefSize);
                        // 修复野指针及标志型数据，并保存是否成功的结果，后续作为返回值
                        bool aResult = DefMapReadFromCache(&p, theDefMap, theDefinition);
                        size_t aReadMemSize = (uint)p - (uint)aUncompressedBuffer;
                        delete[] aUncompressedBuffer;
                        if (aResult && aReadMemSize != aUncompressedSize)
                        {
                            TodTrace(_S("Compiled file wrong size: %s\n"), theCompiledFilePath.c_str());
                            // [1051] 上游只印讯息、仍回传 true；原版大小不符时回传 false（44474A～44475F）
                             
                        }
                        // 原版 44474A test bl,bl / je 跳到共用的 return false，
                        //        444752 cmp / setne al / sub al,1 / and eax,[esp+0Ch]（相等时回传 aResult、不等时 0）
                        if (aResult)
                            return aReadMemSize == aUncompressedSize ? aResult : false;
                        return false;
                    }
                }
            }
            // [1051] 原为这里还有 delete[] aUncompressedBuffer;（解压失败、指针为 NULL 时也呼叫）。原版 4446C5 je 444697 直接 return false
        }
    }
    return false;
}













bool IsFileInPakFile(const SexyString& theFilePath)
{
    // 照测试版 43E1E0 的机器码排：打不开就直接 return false（test esi,esi / jne … / xor al,al / ret），之后才 sete bl、p_fclose
    PFILE* pFile = p_fopen(theFilePath.c_str(), _S("rb"));

    if (pFile == NULL)
    {
        return false;
    }

    bool aIsInPak = pFile->mFP == NULL;  // 通过 mPakRecordMap.find 找到并打开的文件，其 mFP 为空指针（因为不是从实际文件中打开的）

    p_fclose(pFile);

    return aIsInPak;
}

SexyString DefinitionGetCompiledFilePathFromXMLFilePath(const SexyString& theXMLFilePath)  //0x444770
{
    return _S("compiled\\") + theXMLFilePath + _S(".compiled");
}

bool DefinitionIsCompiled(const SexyString& theXMLFilePath)
{
#if !defined(_DEBUG) && !defined(BETA_BUILD)  // 说明见档尾（DefinitionIsCompiled）
    return true;
#endif
    SexyString aCompiledFilePath = DefinitionGetCompiledFilePathFromXMLFilePath(theXMLFilePath);

    if (IsFileInPakFile(aCompiledFilePath))


        return true;

    // 以下照测试版 43F850 的机器码写（1051 没有这个函数的机器码）：
    _WIN32_FILE_ATTRIBUTE_DATA lpFileData;  // 说明见档尾（DefinitionIsCompiled #2）
    unsigned __int64 aCompiledFileTime;
    bool aGotCompiledFileTime;
    if (!GetFileAttributesEx(aCompiledFilePath.c_str(), _GET_FILEEX_INFO_LEVELS::GetFileExInfoStandard, &lpFileData))
    {
        aGotCompiledFileTime = false;
    }
    else
    {
        aCompiledFileTime = *(unsigned __int64*)&lpFileData.ftLastWriteTime;
        aGotCompiledFileTime = true;
    }
    int aSucceed = aGotCompiledFileTime;
    if (!GetFileAttributesEx(theXMLFilePath.c_str(), _GET_FILEEX_INFO_LEVELS::GetFileExInfoStandard, &lpFileData))
    {


        TodTrace(_S("Can't file source file to compile '%s'"), theXMLFilePath.c_str());
        return false;
    }

    if (aSucceed && aCompiledFileTime > *(unsigned __int64*)&lpFileData.ftLastWriteTime)


        return true;


    return false;
}

bool DefinitionCompileAndLoad(const SexyString& theXMLFilePath, DefMap* theDefMap, void* aDefinition)  //0x4447F0 : ([esp+4]、[esp+8]、[esp+0Ch] 照宣告的次序)  // 名字照测试版 PDB：theDefinition→aDefinition
{
#if defined(_DEBUG) || defined(BETA_BUILD)  // 测试版执行的内容。原为 #ifdef _DEBUG；测试版 4412B0 走的是这一支
    TodHesitationTrace(_S("predef"));

    SexyString aCompiledFilePath = DefinitionGetCompiledFilePathFromXMLFilePath(theXMLFilePath);

    if (DefinitionIsCompiled(theXMLFilePath))
    {
        if (DefinitionReadCompiledFile(aCompiledFilePath, theDefMap, aDefinition))
        {
            TodHesitationTrace(_S("loaded '%s'"), aCompiledFilePath.c_str());  // 字串照测试版 4412B0（原为 "loaded %s"）
            return true;
        }
    }

    PerfTimer aTimer;
    aTimer.Start();

    bool aResult = DefinitionCompileFile(theXMLFilePath, aCompiledFilePath, theDefMap, aDefinition);

    TodTrace(_S("compile %d ms: '%s'"), (int)aTimer.GetDuration(), aCompiledFilePath.c_str());  // 字串照测试版的字串表（冒号后面有一个空格）
    TodHesitationTrace(_S("compiled '%s'"), aCompiledFilePath.c_str());  // 字串照测试版 4412B0（原为 "compiled %s"）

    return aResult;
#else  // 原版执行的内容
    SexyString aCompiledFilePath = DefinitionGetCompiledFilePathFromXMLFilePath(theXMLFilePath);
    if (DefinitionIsCompiled(theXMLFilePath) && DefinitionReadCompiledFile(aCompiledFilePath, theDefMap, aDefinition))  // 说明见档尾（DefinitionCompileAndLoad）
        return true;
    TodErrorMessageBox(StrFormat(_S("missing resource '%s'"), aCompiledFilePath.c_str()).c_str(), _S("Error"));  // [1051] 原为 "missing resource %s"
    exit(0);
#endif
}
bool DefinitionLoadXML(const SexyString& theFilename, DefMap* theDefMap, void* aDefinition)  // 说明见档尾（DefinitionLoadXML）  // 名字照测试版 PDB：theFileName→theFilename、theDefinition→aDefinition
{
    return DefinitionCompileAndLoad(theFilename, theDefMap, aDefinition);
}






// 原为 const FloatParameterTrack&。测试版 43DC60 的修饰名是 ?FloatTrackIsSet@@YA_NAAVFloatParameterTrack@@@Z（参数不是 const）
bool FloatTrackIsSet(FloatParameterTrack& theTrack)
{
    // [1051] 两个判断各自 return：内联到取值处是 jne／xor cl,cl／jmp／setne（GetRenderParams 5176C8），内联到条件处仍是直接分支（CrossFadeParticle 5173E0 等）
    if (theTrack.mCountNodes == 0)
    {
        return false;
    }

    if (theTrack.mNodes[0].mCurveType != TodCurves::CURVE_CONSTANT)
        return true;
    return false;



}

bool FloatTrackIsConstantZero(FloatParameterTrack& theTrack)
{
    if (theTrack.mCountNodes == 0)  // 当轨道无节点，或仅存在一个节点且该节点的最大、最小值均为 0 时，认为该轨道上的值恒为零。原为一句 return A || (B && C && D);。测试版 43DC80 第 1755、1760 行各只有一个条件跳转（各自的 return 被并到 1767、1770）：分成几个 if … return
    {
        return true;
    }

    if (theTrack.mCountNodes != 1)
    {
        return false;
    }



    if (theTrack.mNodes[0].mLowValue == 0.0f && theTrack.mNodes[0].mHighValue == 0.0f)
    {
        return true;
    }

    return false;
}

float FloatTrackEvaluate(FloatParameterTrack& theTrack, float theTimeValue, float theInterp)  //0x4448E0
{
    if (theTrack.mCountNodes == 0)
        return 0.0f;

    if (theTimeValue < theTrack.mNodes[0].mTime)  // 如果当前时间小于第一个节点的开始时间
        return TodCurveEvaluate(theInterp, theTrack.mNodes[0].mLowValue, theTrack.mNodes[0].mHighValue, theTrack.mNodes[0].mDistribution);

    for (int i = 1; i < theTrack.mCountNodes; i++)
    {
        FloatParameterTrackNode* aNodeNxt = &theTrack.mNodes[i];
        // [1051] 原为 if (theTimeValue <= aNodeNxt->mTime) { … }。原版的比较是 test ah,5; jp（0x444927），是“大于就继续”的写法
        if (theTimeValue > aNodeNxt->mTime)  // 寻找首个开始时间不小于当前时间的节点
            continue;

        FloatParameterTrackNode* aNodeCur = &theTrack.mNodes[i - 1];
        // 计算当前时间在〔当前节点至下一节点〕的过程中的进度
        float aTimeFraction = (theTimeValue - aNodeCur->mTime) / (aNodeNxt->mTime - aNodeCur->mTime);
        // [1051] 原为先存进 aLeftValue、aRightValue 两个变量。原版先算右值（0x44498B）再算左值（0x4449AF），结果直接写进外层调用的参数位置
        return TodCurveEvaluate(
            aTimeFraction,
            TodCurveEvaluate(theInterp, aNodeCur->mLowValue, aNodeCur->mHighValue, aNodeCur->mDistribution),
            TodCurveEvaluate(theInterp, aNodeNxt->mLowValue, aNodeNxt->mHighValue, aNodeNxt->mDistribution),
            aNodeCur->mCurveType);
    }

    FloatParameterTrackNode* aLastNode = &theTrack.mNodes[theTrack.mCountNodes - 1];  // 如果当前时间大于最后一个节点的开始时间
    return TodCurveEvaluate(theInterp, aLastNode->mLowValue, aLastNode->mHighValue, aLastNode->mDistribution);
}






//0x4449F0
void FloatTrackSetDefault(FloatParameterTrack& theTrack, float theValue)
{
    if (theTrack.mNodes == NULL && theValue != 0.0f)  // 确保该参数轨道无节点（未被赋值过）且给定的默认值不为 0
    {
        theTrack.mCountNodes = 1;  // 默认参数轨道有且仅有 1 个节点
        theTrack.mNodes = (FloatParameterTrackNode*)DefinitionAlloc(sizeof(FloatParameterTrackNode));  // [1051] 原为先存进局部变量 aNode 再写各成员。原版 444A23 mov [esi],eax 之后每写一个成员都重读 mNodes（444A27、444A30、444A35、444A3E mov reg,[esi]）， 而且 DefinitionAlloc 的清零留着（444A15～444A20），所以是经由 theTrack.mNodes 写。结果相同
        theTrack.mNodes[0].mTime = 0.0f;
        theTrack.mNodes[0].mLowValue = theValue;
        theTrack.mNodes[0].mHighValue = theValue;
        theTrack.mNodes[0].mCurveType = TodCurves::CURVE_CONSTANT;
        theTrack.mNodes[0].mDistribution = TodCurves::CURVE_LINEAR;
    }
}




















//0x444A50
void DefinitionFreeArrayField(DefinitionArrayDef* theArray, DefMap* theDefMap)
{
    for (int i = 0; i < theArray->mArrayCount; i++)
    {
        void* aDefinition = (void*)((int)theArray->mArrayData + theDefMap->mDefSize * i);
        DefinitionFreeMap(theDefMap, aDefinition);  // 最后一个参数表示 pData[i]
    }

    delete[] theArray->mArrayData;
    theArray->mArrayData = NULL;
}

void DefinitionFreeMap(DefMap* theDefMap, void* theDefinition)  //0x444A90
{
    for (DefField* aField = theDefMap->mMapFields; *aField->mFieldName != '\0'; aField++)  // 根据 theDefMap 遍历 theDefinition 的每个成员变量
    {
        void* aVar = (void*)((int)theDefinition + aField->mFieldOffset);  // 指向该成员变量的指针

        switch (aField->mFieldType)
        {
        case DefFieldType::DT_STRING:
            if (**(char**)aVar != '\0') delete[] *(char**)aVar; *(char**)aVar = NULL;  // 释放字符数组
            break;
        case DefFieldType::DT_ARRAY:

            DefinitionFreeArrayField((DefinitionArrayDef*)aVar, (DefMap*)aField->mExtraData);
            break;
        case DefFieldType::DT_TRACK_FLOAT:

            if (((FloatParameterTrack*)aVar)->mCountNodes != 0) delete[]((FloatParameterTrack*)aVar)->mNodes; ((FloatParameterTrack*)aVar)->mNodes = NULL;  // 释放浮点参数轨道的节点
            break;
        }
    }



}

// ======== 档尾的说明 ========
// 正文的行大多照测试版的行号表排，有些地方没有空行可放说明：那些说明写在这里，按函数分段，
// 正文原处的行尾有记号。
//
// ---- DefSymbolValueFromString ----
// 原为 while 回圈直接移动 theSymbolMap。测试版 43D4F0 每一圈先 cmp [esi+4],0 再 lea eax,[esi+4]、呼叫前 mov eax,[eax]
//        （没有把读出来的名字留在暂存器里）：用另一个指针走的回圈才编得出这个样子（for 和 while 编出来相同，写成 for 是选的）。
//        区域变数的名字是选的。
//
// ---- DefinitionLoadImage ----
// [1051] theName 原为 const SexyString&。原版 443C01 一进来 mov [esp+0A0h],ebx 设例外状态 0（参数物件由被呼叫端解构）、443C08 cmp [esp+0C0h] 直接读参数里的字串；
// 呼叫端 DefReadFromCacheImage 4441BE sub esp,1Ch / mov esi,esp 在堆叠上建字串、4441FA add esp,20h——传值
// 名字是空字串时不载入：*theImage 设为 NULL，回传 true
//
// ---- DefinitionLoadImage #2 ----
// 尝试借助资源管理器，从 XML 中加载贴图
// [1051]原为 Image* anImage = (Image*)…->LoadImage(theName);（暂时物件）。原版 443C58 lea ecx,[esp+1Ch] 用自己的位址、
// 443C5C 设例外状态 1，到函数结尾 443E6B 才 call 59A8C0 解构——具名区域变数，活到函数结束
// 上游接着用这个变数：if (anImage) { *theImage = anImage; … }。测试版 43E860 第 349 行与第 351 行各呼叫一次
//        SharedImageRef::operator Image*（43E8F3、43E900），没有 Image* 的区域变数（PDB 的 anImage 是 SharedImageRef）：两处各自转换
//
// ---- DefinitionReadImageField ----
//        测试版 4408EE call 5A31F0、4408FE call 43E860；讯息里用的是 aStringValue.c_str() 与 GetFileName().c_str()（上游把 std::string 直接传进
//        可变参数），两条路最后都是 mov al,1（上游失败那条路没有 return）。5A31F0 是 ToString／SexyStringToString／StringToSexyString
//        三个名字合并后的位址，用哪一个名字机器码看不出来：这里用本档已经在用的 SexyStringToString（选的）。
//
// ---- DefinitionLoadFont ----
// [1051] 原为 const SexyString& theName 与区域变数 aFont。原版 443F60：参数是传值的字串（443FCA/443FEF
// cmp [esp+4Ch],esi / call 61C19A 在两个出口各解构一次参数；呼叫端 44425E sub esp,1Ch 就地建构），
// 443FB4 mov [edi],eax 之后释放暂存字串，443FC5 cmp dword ptr [edi],0 重读 *theFont；
// 443FC8 jne 之后紧接着是 return false 那一支（xor al,al），return true 在最后
//
// ---- DefinitionReadField ----
// 这个函数照测试版 440EC0 的机器码写（1051 没有它的机器码）：
//        1. 上游把“没有下一个元素”和“读到结束标签”写在同一个 if 里。测试版是两个判断，theDone 各存一次（440F22、440F63）；
//        2. DefinitionReadFlagField 的第三个参数是这个栏位的位址（440FA4 push esi），上游传 NULL；
//        3. “Failed to read '%s' field” 印的是栏位的名字（4410CC mov ecx,[edi] / push ecx），上游印 XML 元素的名字；
//        4. 读栏位失败的那一支在前（4410C6 jne 跳回 return true）。
//
// ---- DefinitionIsCompiled ----
// [1051] release 版恒为真。原版没有这个函数的函数体，证据在还呼叫它的地方 ReanimatorLoadDefinitions（473800 起的回圈只剩档名字串的
//        建立与释放、解构前把例外状态存回 0〔47382D〕，没有 call，也没有 ReanimatorEnsureDefinitionLoaded——函数内联之后恒为真，判断整个消失）；
//        DefinitionCompileAndLoad（4447F0）里也看不到 call：它仍然调用，只是内联之后同样整个消失，只在例外处理表里留下一个状态（见该函数里的注释）。检查档案时间的内容只有测试版（43F850）与 _DEBUG 才执行。
//        return 后面的内容在 release 版照样交给编译器（它自己丢掉）：整段用 #else 拿掉时，这里编出来 Sexy::ExtractLoadingFontsResources 4779E0 里
//        并列的两个常数换了一个放进 esi（10h 变成 0Fh，和 1051 不同）；留着时和 1051 相同（对照建置）。别处不相干的改动也会让它换，所以不能当作证据
//
// ---- DefinitionIsCompiled #2 ----
//        1. 上游用 CompareFileTime 比两个时间。测试版没有这个调用（测试版与 1051 的映像都没有汇入 CompareFileTime），
//           是把两个 FILETIME 当成 64 位无符号数直接比（43F93A 起：高半 jb／ja、低半 jbe）；
//        2. 旗标在两支里各设一次，而且是先用 bool 算出来（43F8E1 xor al,al / jmp；43F8F5 mov al,1）再放大成 int
//           （43F8FA movzx ebx,al；之后 43F936 test ebx,ebx）；时间是当成一个 64 位数存的（先搬高半：mov eax,[esp+4Ch] / mov edx,[esp+48h]）；
//        3. TodTrace 的参数是 theXMLFilePath.c_str()（上游把整个 std::string 传进可变参数）。
//        写法是试出来的（十几种里只有“bool 转成 int”才出现 movzx ebx,al），和测试版逐字节相同。原始码多半是一个
//        回传 bool 的内联小函数、结果存进 int；那个函数没有留下符号，这里不另外造函数，用两个区域变数表达同一件事
//        （aGotCompiledFileTime 与转型的写法是选的）。
//
// ---- DefinitionLoadXML ----
// 上游写在 DefinitionLoadFont 之后；这里照测试版 Definition.obj 的行号表（模组 43），它在第 1706～1708 行，
//        紧接在 DefinitionCompileAndLoad（1680～1703 行）之后。1051 没有它的独立函式体（全部内联），位址次序看不出位置；
//        它排在 DefinitionCompileAndLoad 之后时，编出来的浮点常值池次序更接近 1051（推测 LTCG 晚一轮才编它）。
//
// ---- DefinitionCompileAndLoad ----
// 原为 if (DefinitionReadCompiledFile(…))。原版 4447F0 的例外处理表（FuncInfo 69496C）有两个状态：0＝aCompiledFilePath，1（上层是 0、没有解构动作）＝内联进来的 DefinitionIsCompiled 留下的——它在 release 版恒为真，判断与调用都消失，只在表里留下一个状态（ReanimatorLoadDefinitions 的状态 2 是同一回事）。测试版 4412B0 这里也是先调用 DefinitionIsCompiled（43F850）。机器码不变，逻辑不变