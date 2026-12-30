#include "Precompile.h"  // 成段的空行让多数函数落在测试版行号表的行上；解构函数（测试版整个函数体在第 24 行）与 OpenMemory（测试版 39～47 行）没有对上。空行不影响 1051。
// 上游写在 DataSync.cpp 里。原版有 DataWriter.cpp：测试版 PDB 有 DataWriter.obj（来源档清单有 DataWriter.h，没有 DataSync.h）；1051 的 4436A0～443810 在 DataSync 与 Definition（4438C0）之间，符合档名的字母序
#include "DataSync.h"
#include "../../SexyAppFramework/memmgr.h"  // 测试版这个单元的来源档清单有 memmgr.h；位置是推测的（放在引入区最后）






DataWriter::DataWriter()
{
	mFile = NULL;

	mData = NULL;
	mDataLen = 0;
	mCapacity = 0;
}


//0x4436A0、0x4436F0
DataWriter::~DataWriter()
{
	if (mFile)
	{
		fclose(mFile);
		mFile = NULL;
	}
	delete[] mData;
	mData = NULL;
	mDataLen = 0;
	mCapacity = 0;
}
bool DataWriter::OpenFile(const std::string& theFileName)
{
	mFile = fopen(theFileName.c_str(), "wb");
	return mFile;
}
void DataWriter::Close()
{
	if (mFile)
	{
		fclose(mFile);
		mFile = NULL;
	}
}
void DataWriter::OpenMemory(unsigned long theReserveAmount)
{
	if (mFile)
	{
		fclose(mFile);
		mFile = NULL;
	}
	delete[] mData;
	mData = 0;
	mDataLen = 0;
	mCapacity = 0;

	if (theReserveAmount < 32)
		theReserveAmount = 32;

	mData = new char[theReserveAmount];
	mCapacity = theReserveAmount;
}


















//0x443730
void DataWriter::EnsureCapacity(unsigned long theNumBytes)
{
	if (mCapacity < theNumBytes)
	{
		while (mCapacity < theNumBytes)  // 说明见档尾（DataWriter::EnsureCapacity）
			mCapacity <<= 1;

		char* aData = new char[mCapacity];  // 申请新内存
		memcpy(aData, mData, mDataLen);  // 将原数据迁移至新内存区域中
		// 释放旧有内存区域
		delete mData;  // [1051] 原为 delete[] mData;（call 61C19F，operator delete[]）。原版 44375A call 61C19A（operator delete，也就是 delete mData;）。 mData 是 char 阵列，两者都只是释放记忆体，结果相同。
		mData = aData;
	}
}



void DataWriter::WriteBytes(const void* theData, unsigned long theDataLen)
{
	if (mData)
	{
		EnsureCapacity(mDataLen + theDataLen);
		memcpy(mData + mDataLen, theData, theDataLen);
		mDataLen += theDataLen;
	}
	else if (mFile)
		fwrite(theData, sizeof(unsigned char), theDataLen, mFile);
}


//0x443770
void DataWriter::WriteLong(unsigned long theLong)
{
	WriteBytes(&theLong, sizeof(unsigned long));  // 说明见档尾（DataWriter::WriteLong）
}


//0x4437C0
void DataWriter::WriteShort(unsigned short theShort)
{
	WriteBytes(&theShort, sizeof(unsigned short));  // 说明见档尾（DataWriter::WriteShort）
}

void DataWriter::WriteByte(unsigned char theChar)
{
	WriteBytes(&theChar, sizeof(unsigned char));
}

void DataWriter::WriteBool(bool theBool)
{
	WriteBytes(&theBool, sizeof(bool));
}

void DataWriter::WriteFloat(float theFloat)
{
	WriteBytes(&theFloat, sizeof(float));
}

void DataWriter::WriteDouble(double theDouble)
{
	WriteBytes(&theDouble, sizeof(double));
}










//0x443810
void DataWriter::WriteString(const SexyString& theStr)
{
	WriteShort((unsigned short)theStr.length());  // [1051] 原为先存进区域变数 aStrLen。原版 443810：443816 movzx eax,word ptr [edi+14h] 给 WriteShort， 写完之后 443862 mov eax,[edi+14h] / 443873 movzx edi,ax 重读一次长度——两处各自写 (unsigned short)theStr.length()
	WriteBytes(theStr.c_str(), (unsigned short)theStr.length());
}

// ======== 档尾的说明 ========
// 正文的行大多照测试版的行号表排，有些地方没有空行可放说明：那些说明写在这里，按函数分段，
// 正文原处的行尾有记号。
//
// ---- DataWriter::EnsureCapacity ----
// 每次将容量乘 2 直到容量达到 theNumBytes 或更多
// [1051] 原为 do { mCapacity <<= 1; } while (mCapacity < theNumBytes);（在暂存器里倍增：add eax,eax / cmp / jb，最后写回一次）。
//        原版每次直接改成员：443735 shl dword ptr [esi+10h],1 / mov eax,[esi+10h] / cmp eax,ecx / jb 443735——是 while 回圈
//        （单档实验比较过 while 与几种 do … while 的写法）。外层的 if 已经保证第一次判断成立，结果相同。
//
// ---- DataWriter::WriteLong ----
//if (mData)
//{
//	EnsureCapacity(mDataLen + sizeof(unsigned long));
//	*(unsigned long*)(mData + mDataLen) = theLong;
//	mDataLen += sizeof(unsigned long);
//}
//else if (mFile)
//{
//	fwrite(&theLong, sizeof(char), sizeof(unsigned long) / sizeof(char), mFile);
//}
//
// ---- DataWriter::WriteShort ----
//if (mData)
//{
//	EnsureCapacity(mDataLen + sizeof(short));
//	*(short*)(mData + mDataLen) = theShort;
//	mDataLen += sizeof(short);
//}
//else if (mFile)
//{
//	fwrite(&theShort, sizeof(char), sizeof(short) / sizeof(char), mFile);
//}
