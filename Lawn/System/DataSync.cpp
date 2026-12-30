#include "Precompile.h"  // 成段的空行让多数函数落在测试版行号表的行上；三个 SyncLong（测试版都在第 111 行）与 SyncString（测试版 152～156 行）没有对上。空行不影响 1051。
#include "DataSync.h"
#include "../../SexyAppFramework/memmgr.h"  // 测试版这个单元的来源档清单有 memmgr.h；位置是推测的（放在引入区最后）


////////////////////////////////////////////////////////////////////////////////////////////////////


































//0x441E70
DataSync::DataSync(DataReader& theReader)
{
	Reset();
	mReader = &theReader;
}


//0x441F10
DataSync::DataSync(DataWriter& theWriter)
{
	Reset();
	mWriter = &theWriter;
}


//0x441FB0
DataSync::~DataSync()
{
}











//0x442020
void DataSync::ResetPointerTable()
{
	mIntToPointerMap.clear();
	mPointerToIntMap.clear();
	mPointerSyncList.clear();
	mCurPointerIndex = 1;
	mPointerToIntMap[NULL] = 0;
	mIntToPointerMap[0] = NULL;
}

void DataSync::Reset()
{
	mReader = NULL;
	mWriter = NULL;
	ResetPointerTable();
}












void DataSync::SyncBytes(void* theData, unsigned long theDataLen)
{
	if (mReader)
		mReader->ReadBytes(theData, theDataLen);
	else
		mWriter->WriteBytes(theData, theDataLen);
}
void DataSync::SyncLong(unsigned long& theNum)
{
	if (mReader)
	{
		theNum = mReader->ReadLong();
	}
	else
	{
		mWriter->WriteLong(theNum);
	}
}
void DataSync::SyncLong(char& theNum)
{
	SyncLong((unsigned long&)theNum);
}
void DataSync::SyncLong(short& theNum)
{
	SyncLong((unsigned long&)theNum);
}
void DataSync::SyncLong(long& theNum)
{
	SyncLong((unsigned long&)theNum);
}
void DataSync::SyncLong(unsigned char& theNum)
{
	SyncLong((unsigned long&)theNum);
}
void DataSync::SyncLong(unsigned short& theNum)
{
	SyncLong((unsigned long&)theNum);
}
void DataSync::SyncLong(int& theNum)
{
	SyncLong((unsigned long&)theNum);
}
void DataSync::SyncSLong(long& theNum)
{
	if (mReader)
	{
		theNum = (long)mReader->ReadLong();
	}
	else
	{
		mWriter->WriteLong((unsigned long)theNum);
	}
}
void DataSync::SyncSLong(char& theNum)
{
	SyncSLong((long&)theNum);
}
void DataSync::SyncSLong(short& theNum)
{
	SyncSLong((long&)theNum);
}
void DataSync::SyncSLong(int& theNum)
{
	SyncSLong((long&)theNum);
}
void DataSync::SyncSLong(unsigned char& theNum)
{
	SyncSLong((long&)theNum);
}
void DataSync::SyncSLong(unsigned short& theNum)
{
	SyncSLong((long&)theNum);
}
void DataSync::SyncSLong(unsigned long& theNum)
{
	SyncSLong((long&)theNum);
}
void DataSync::SyncShort(unsigned short& theNum)
{
	if (mReader)
	{
		theNum = mReader->ReadShort();
	}
	else
	{
		mWriter->WriteShort(theNum);
	}
}
void DataSync::SyncShort(char& theNum)
{
	SyncShort((unsigned short&)theNum);
}
void DataSync::SyncShort(short& theNum)
{
	SyncShort((unsigned short&)theNum);
}
void DataSync::SyncShort(long& theNum)
{
	SyncShort((unsigned short&)theNum);
}
void DataSync::SyncShort(unsigned char& theNum)
{
	SyncShort((unsigned short&)theNum);
}
void DataSync::SyncShort(unsigned long& theNum)
{
	SyncShort((unsigned short&)theNum);
}
void DataSync::SyncShort(int& theNum)
{
	SyncShort((unsigned short&)theNum);
}
void DataSync::SyncSShort(short& theNum)
{
	if (mReader)
	{
		theNum = (short)mReader->ReadShort();
	}
	else
	{
		mWriter->WriteShort((unsigned short)theNum);
	}
}
void DataSync::SyncSShort(char& theNum)
{
	SyncSShort((short&)theNum);
}
void DataSync::SyncSShort(long& theNum)
{
	SyncSShort((short&)theNum);
}
void DataSync::SyncSShort(unsigned char& theNum)
{
	SyncSShort((short&)theNum);
}
void DataSync::SyncSShort(unsigned short& theNum)
{
	SyncSShort((short&)theNum);
}
void DataSync::SyncSShort(unsigned long& theNum)
{
	SyncSShort((short&)theNum);
}
void DataSync::SyncSShort(int& theNum)
{
	SyncSShort((short&)theNum);
}
void DataSync::SyncByte(unsigned char& theChar)
{
	if (mReader)
	{
		theChar = mReader->ReadByte();
	}
	else
	{
		mWriter->WriteByte(theChar);
	}
}
void DataSync::SyncByte(char& theChar)
{
	SyncByte((unsigned char&)theChar);
}
void DataSync::SyncByte(short& theChar)
{
	SyncByte((unsigned char&)theChar);
}
void DataSync::SyncByte(long& theChar)
{
	SyncByte((unsigned char&)theChar);
}
void DataSync::SyncByte(unsigned short& theChar)
{
	SyncByte((unsigned char&)theChar);
}
void DataSync::SyncByte(unsigned long& theChar)
{
	SyncByte((unsigned char&)theChar);
}
void DataSync::SyncByte(int& theChar)
{
	SyncByte((unsigned char&)theChar);
}
void DataSync::SyncSByte(char& theChar)
{
	if (mReader)
	{
		theChar = (char)mReader->ReadByte();
	}
	else
	{
		mWriter->WriteByte((unsigned char)theChar);
	}
}
void DataSync::SyncSByte(short& theChar)
{
	SyncByte((char&)theChar);
}
void DataSync::SyncSByte(long& theChar)
{
	SyncByte((char&)theChar);
}
void DataSync::SyncSByte(unsigned char& theChar)
{
	SyncByte((char&)theChar);
}
void DataSync::SyncSByte(unsigned short& theChar)
{
	SyncByte((char&)theChar);
}
void DataSync::SyncSByte(unsigned long& theChar)
{
	SyncByte((char&)theChar);
}
void DataSync::SyncSByte(int& theChar)
{
	SyncByte((char&)theChar);
}
void DataSync::SyncBool(bool& theBool)
{
	if (mReader)
	{
		theBool = mReader->ReadBool();
	}
	else
	{
		mWriter->WriteBool(theBool);
	}
}
void DataSync::SyncFloat(float& theFloat)
{
	if (mReader)
	{
		theFloat = mReader->ReadFloat();
	}
	else
	{
		mWriter->WriteFloat(theFloat);
	}
}
void DataSync::SyncDouble(double& theDouble)
{
	if (mReader)
	{
		theDouble = mReader->ReadDouble();
	}
	else
	{
		mWriter->WriteDouble(theDouble);
	}
}
void DataSync::SyncString(SexyString& theStr)
{
	if (mReader)
		mReader->ReadString(theStr);
	else
		mWriter->WriteString(theStr);
}

////////////////////////////////////////////////////////////////////////////////////////////////////

