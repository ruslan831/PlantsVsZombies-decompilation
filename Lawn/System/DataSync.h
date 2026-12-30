#ifndef __DATASYNC_H__
#define __DATASYNC_H__

#include "../../SexyAppFramework/Common.h"

class DataReader
{
protected:
	FILE*					mFile;			//+0x4
	char*					mData;			//+0x8
	unsigned long			mDataLen;		//+0xC
	unsigned long			mDataPos;		//+0x10
	bool					mOwnData;		//+0x14

public:
	DataReader();
	virtual ~DataReader();

	bool					OpenFile(const std::string& theFileName);
	void					OpenMemory(const void* theData, unsigned long theDataLen, bool takeOwnership);
	void					Close();
	void					ReadBytes(void* theMem, unsigned long theNumBytes);
	void					Rewind(unsigned long theNumBytes);
	unsigned long			ReadLong();
	unsigned short			ReadShort();
	unsigned char			ReadByte();
	bool					ReadBool();
	float					ReadFloat();
	double					ReadDouble();
	void					ReadString(SexyString& theStr);
};
class DataReaderException : public std::exception
{
public:
	// 原为没有建构函数的空类别。测试版 PDB 的类别记录里预设建构函数是明确宣告的（public，不是 compiler-generated；
	//        解构函数与复制建构函数才是 compiler-generated）；1051 把它的删除用解构函数 441AF0 与解构函数 441B10 放在
	//        DataReader.obj 的开头（小型 LTCG 实验：没有它时两个都排在 ReadBytes 之后）。
	//        函数体是空的：1051 与测试版的 throw 处内联进来的只有 std::exception 的预设建构与写虚表
	DataReaderException() { }
};

class DataWriter
{
protected:
	FILE*					mFile;			//+0x4
	char*					mData;			//+0x8
	unsigned long			mDataLen;		//+0xC
	unsigned long			mCapacity;		//+0x10

protected:
	void					EnsureCapacity(unsigned long theNumBytes);

public:
	DataWriter();
	virtual ~DataWriter();

	bool					OpenFile(const std::string& theFileName);
	void					OpenMemory(unsigned long theReserveAmount = 0x20);
	void					Close();
	inline bool				WriteToFile(const std::string& theFileName) { /* 未找到 */ }
	void					WriteBytes(const void* theData, unsigned long theDataLen);
	void					WriteLong(unsigned long theLong);
	void					WriteShort(unsigned short theShort);
	void					WriteByte(unsigned char theChar);
	void					WriteBool(bool theBool);
	void					WriteFloat(float theFloat);
	void					WriteDouble(double theDouble);
	void					WriteString(const SexyString& theStr);
	inline unsigned long	GetPos() { /* 未找到 */ }
	inline void				SetLong(unsigned long, unsigned long) { /* 未找到 */ }
	inline void				SetShort(unsigned short, unsigned long) { /* 未找到 */ }	// 这四个函数的型别照测试版 PDB（上游是 unsigned int 两个、void*、int）
	inline void				SetByte(unsigned char, unsigned long) { /* 未找到 */ }
	inline char*			GetDataPtr() { return mData; }
	inline unsigned long	GetDataLen() { return mDataLen; }
};

typedef std::map<void*, int> PointerToIntMap;
typedef std::map<int, void*> IntToPointerMap;

class DataSync
{
protected:
	DataReader*				mReader;
	DataWriter*				mWriter;
	int						mVersion;
	PointerToIntMap			mPointerToIntMap;
	IntToPointerMap			mIntToPointerMap;
	std::vector<void**>		mPointerSyncList;
	int						mCurPointerIndex;

protected:
	void ResetPointerTable();
	void Reset();

public:
	DataSync();  // 照测试版 PDB 写的声明，上游没有（类别记录里有 public 的 DataSync()，没有“编译器产生”的标记）：测试版与 1051 都没有本体
	DataSync(DataReader& theReader);
	DataSync(DataWriter& theWriter);
	virtual ~DataSync();

	inline void				SyncPointers() { /* 未找到 */ }
	inline void				SetReader(DataReader& theReader) { mReader = &theReader; }	// 这两个函数的参数照测试版 PDB 是参考（上游是指针）
	inline void				SetWriter(DataWriter& theWriter) { mWriter = &theWriter; }
	inline DataReader*		GetReader() { return mReader; }
	inline DataWriter*		GetWriter() { return mWriter; }
	void					SyncBytes(void* theData, unsigned long theDataLen);
	void					SyncLong(char& theNum);
	void					SyncLong(short& theNum);
	void					SyncLong(long& theNum);
	void					SyncLong(unsigned char& theNum);
	void					SyncLong(unsigned short& theNum);
	void					SyncLong(unsigned long& theNum);
	void					SyncLong(int& theNum);
	void					SyncSLong(char& theNum);
	void					SyncSLong(short& theNum);
	void					SyncSLong(long& theNum);
	void					SyncSLong(unsigned char& theNum);
	void					SyncSLong(unsigned short& theNum);
	void					SyncSLong(unsigned long& theNum);
	void					SyncSLong(int& theNum);
	void					SyncShort(char& theNum);
	void					SyncShort(short& theNum);
	void					SyncShort(long& theNum);
	void					SyncShort(unsigned char& theNum);
	void					SyncShort(unsigned short& theNum);
	void					SyncShort(unsigned long& theNum);
	void					SyncShort(int& theNum);
	void					SyncSShort(char& theNum);
	void					SyncSShort(short& theNum);
	void					SyncSShort(long& theNum);
	void					SyncSShort(unsigned char& theNum);
	void					SyncSShort(unsigned short& theNum);
	void					SyncSShort(unsigned long& theNum);
	void					SyncSShort(int& theNum);
	void					SyncByte(char& theChar);
	void					SyncByte(short& theChar);
	void					SyncByte(long& theChar);
	void					SyncByte(unsigned char& theChar);
	void					SyncByte(unsigned short& theChar);
	void					SyncByte(unsigned long& theChar);
	void					SyncByte(int& theChar);
	void					SyncSByte(char& theChar);
	void					SyncSByte(short& theChar);
	void					SyncSByte(long& theChar);
	void					SyncSByte(unsigned char& theChar);
	void					SyncSByte(unsigned short& theChar);
	void					SyncSByte(unsigned long& theChar);
	void					SyncSByte(int& theChar);
	void					SyncBool(bool& theBool);
	void					SyncFloat(float& theFloat);
	void					SyncDouble(double& theDouble);
	void					SyncString(SexyString& theStr);
	inline void				SyncPointer(void**) { /* 未找到 */ }
	inline void				RegisterPointer(void*) { /* 未找到 */ }
	inline void				SetVersion(int theVersion) { mVersion = theVersion; }
	inline int				GetVersion() { return mVersion; }	// 照测试版 PDB 没有 const
};

#endif