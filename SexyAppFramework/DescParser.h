#ifndef __DESCPARSER_H__
#define __DESCPARSER_H__

#include "Common.h"
#include "EncodingParser.h"

namespace Sexy
{

class DataElement 
{
public:	
	bool					mIsList;

public:
	DataElement();
	virtual ~DataElement();

	virtual DataElement*	Duplicate() = NULL;
};

class SingleDataElement : public DataElement
{
public:
	std::string				mString;
	// [1051] 原版多一个成员（+24h；类的大小是 28h）：构造函数 5B8550／5B85A0 清成 NULL，析构函数 5B8620 delete 它，
	//        Duplicate（5B86B0，虚表 6753D0 +4）复制它；ParseToList 用来存“名字=值”的值（5BA0CF cmp al,3Dh）。名字是推测的
	DataElement*			mValue;

public:
	SingleDataElement();
	SingleDataElement(const std::string& theString);	// [1051] 原为传值（见 DescParser.cpp 里构造函数上面的说明）
	virtual ~SingleDataElement();

	virtual DataElement*	Duplicate();
};

typedef std::vector<DataElement*> ElementVector;

class ListDataElement : public DataElement
{
public:
	ElementVector			mElementVector;

public:
	ListDataElement();
	ListDataElement(const ListDataElement& theListDataElement);
	virtual ~ListDataElement();
	
	ListDataElement&		operator=(const ListDataElement& theListDataElement);

	virtual DataElement*	Duplicate();
};

typedef std::map<std::string, DataElement*> DataElementMap;
typedef std::vector<std::string> StringVector;
typedef std::vector<int> IntVector;
typedef std::vector<double> DoubleVector;

// [1051] 原为 class DescParser（没有基类）。原版的 DescParser 派生自 EncodingParser：构造函数 5B8B88 call 5BB050 先建基类，
//        成员从 +20h 开始（5B8BDD mCmdSep 在 +20h，mError +24h，mCurrentLine +44h，mDefineMap +60h），所以 FontData::mInitialized 在 +6Ch
//        （TodDrawStringMatrix 的 511EA5 cmp byte ptr [eax+6Ch],0）。虚表 6753E8：前 9 格是 EncodingParser 的，之后依次是
//        Error（+24h）、Dereference（+28h）、HandleCommand（+2Ch）、LoadDescriptor（+30h，FontData::Load 的 58CA88 经虚表调用）。
//        原版的 mCurrentLine 是 std::wstring（5B8BA6 容量 7、5B8BB0 写 word），LoadDescriptor 经 EncodingParser 逐字读档（5BA41B call 5BB650），
//        ParseDescriptorLine 与 ParseToList 收宽字符串（ParseToList 的 5B9FAD cmp [edx+18h],8、5B9FBB 按 2 字节取字符）
class DescParser : public EncodingParser
{
public:
	enum
	{
		CMDSEP_SEMICOLON = 1,
		CMDSEP_NO_INDENT = 2
	};

public:
	int						mCmdSep;

	std::string				mError;
	int						mCurrentLineNum;
	std::wstring			mCurrentLine;	// [1051] 原为 std::string（见类上面的说明）
	DataElementMap			mDefineMap;

public:
	virtual bool			Error(const std::string& theError);
	virtual DataElement*	Dereference(const std::string& theString);
	bool					IsImmediate(const std::string& theString);
	std::string				Unquote(const std::string& theQuotedString);
	bool					GetValues(ListDataElement* theSource, ListDataElement* theValues);
	std::string				DataElementToString(const DataElement* theDataElement, bool enclose = true);	// [1051] 原版多一个参数（5B96BB ret 0Ch，调用端都 push 1）。函数里用它选括号与分隔符（测试版 5AA627／5AA68F／5AA72B；1051 由 LTCG 折成常数）。参数名是推测的
	bool					DataToString(DataElement* theSource, std::string* theString);
	bool					DataToKeyAndValue(DataElement*, std::string*, DataElement**);  // 照测试版 PDB 的声明（DescParser 0x430F 第 15 项，public）：测试版与 1051 都没有本体
	bool					DataToInt(DataElement* theSource, int* theInt);
	bool					DataToDouble(DataElement*, double*);  // 照测试版 PDB 的声明（DescParser 0x430F 第 17 项，public）：测试版与 1051 都没有本体
	bool					DataToBoolean(DataElement*, bool*);  // 同上（第 18 项）
	bool					DataToStringVector(DataElement* theSource, StringVector* theStringVector);
	bool					DataToList(DataElement* theSource, ListDataElement* theValues);
	bool					DataToIntVector(DataElement* theSource, IntVector* theIntVector);
	bool					DataToDoubleVector(DataElement* theSource, DoubleVector* theDoubleVector);
	bool					ParseToList(const std::wstring& theString, ListDataElement* theList, bool expectListEnd, int* theStringPos);	// [1051] 原为 const std::string&
	bool					ParseDescriptorLine(const std::wstring& theDescriptorLine);	// [1051] 原为 const std::string&

	// You must implement this one
	virtual bool			HandleCommand(const ListDataElement& theParams) = 0;
	
public:
	DescParser();
	virtual ~DescParser();	

	virtual bool			LoadDescriptor(const std::string& theFileName);	// [1051] 上游不是虚函数。原版在虚表 +30h（见类上面的说明）
};

}

#endif //__DESCPARSER_H__