#include "Precompile.h"  //  这个档里机器码与测试版 0.9.9.1029 相同的函数，每一句都照测试版行号表的行号排过：成段的空行、并到行尾的说明、档尾的附录都是为此。增删行数只会让测试版模式的比对多出行号的差别，不影响 1051。
// 上游写在 DataSync.cpp 里。原版有 DataReader.cpp：测试版 PDB 有 DataReader.obj（43B4B0～43B850；来源档清单有 DataReader.h，没有 DataSync.h）；1051 的 441AF0～441C90 在 DataSync 的函数（441E30 起）之前，符合档名的字母序
#include "DataSync.h"
#include "../../SexyAppFramework/memmgr.h"  // 测试版这个单元的来源档清单有 memmgr.h；位置是推测的（放在引入区最后）






DataReader::DataReader()
{
	mFile = NULL;
	mData = NULL;
	mDataLen = 0;
	mDataPos = 0;
	mOwnData = false;
}


//0x441B20、0x441B80
DataReader::~DataReader()
{
	Close();  // 原为把下面 Close() 的内容直接写在这里（那时 Close() 自己只关档案）。测试版 43B680：整个函数体只有第 24 行一句 （fclose、delete[]、四个成员清零都记在这一行）＝呼叫同一个档里被内联的 Close()；逻辑相同
}

bool DataReader::OpenFile(const std::string& theFileName)
{
	mFile = fopen(theFileName.c_str(), "rb");
	return mFile;
}






void DataReader::OpenMemory(const void* theData, unsigned long theDataLen, bool takeOwnership)
{
	Close();  // 说明见档尾（DataReader::OpenMemory）
	mData = (char*)theData;
	mDataLen = theDataLen;
	mOwnData = takeOwnership;
}

void DataReader::Close()
{
	// 上游只有关档案的那一段（没有别的呼叫端）。这里照上面两处内联进去的内容：关档案、释放自己拥有的资料、四个成员清零
	//        （上游把后面两件事写在解构函数里）
	if (mFile)
	{
		fclose(mFile);
		mFile = NULL;
	}

	if (mOwnData)
	{
		delete[] mData;
	}

	mData = NULL;
	mDataLen = 0;
	mDataPos = 0;
	mOwnData = false;
}













//0x441BE0
void DataReader::ReadBytes(void* theMem, unsigned long theNumBytes)
{
	if (mData)
	{
		mDataPos += theNumBytes;
		if (mDataPos > mDataLen)
			throw DataReaderException();

		memcpy(theMem, mData, theNumBytes);
		mData += theNumBytes;
	}
	else
	{
		if (!mFile)  // [1051] 原为 else if (!mFile || fread(…) != theNumBytes)。原版两个条件各有一份 throw（从 0x441C32、0x441C63 开始）
			throw DataReaderException();

		if (fread(theMem, sizeof(char), theNumBytes, mFile) != theNumBytes)
			throw DataReaderException();
	}
}



unsigned long DataReader::ReadLong()
{
	unsigned int aLong;
	ReadBytes(&aLong, sizeof(aLong));
	return aLong;

}



unsigned short DataReader::ReadShort()
{
	unsigned short aShort;
	ReadBytes(&aShort, sizeof(aShort));
	return aShort;
}

unsigned char DataReader::ReadByte()
{
	unsigned char aChar;
	ReadBytes(&aChar, sizeof(aChar));
	return aChar;
}

bool DataReader::ReadBool()
{
	bool aBool;
	ReadBytes(&aBool, sizeof(aBool));
	return aBool;
}

float DataReader::ReadFloat()
{
	float aFloat;
	ReadBytes(&aFloat, sizeof(aFloat));
	return aFloat;
}

double DataReader::ReadDouble()
{
	double aDouble;
	ReadBytes(&aDouble, sizeof(aDouble));
	return aDouble;
}









void DataReader::ReadString(SexyString& theStr)
{
	unsigned int aStrLen = ReadShort();
	theStr.resize(aStrLen);
	ReadBytes((void*)theStr.c_str(), aStrLen);
}

void DataReader::Rewind(unsigned long theNumBytes)  // 上游写在 ReadBytes 之后；测试版行号表在 ReadBytes 与 ReadLong 之间只空 4 行，放不下这 6 行。没有呼叫端（测试版、1051 都没有本体），这里放在档尾
{
	theNumBytes = min(theNumBytes, mDataPos);
	mDataPos -= theNumBytes;
	mData -= theNumBytes;
}

// ======== 档尾的说明 ========
// 正文的行大多照测试版的行号表排，有些地方没有空行可放说明：那些说明写在这里，按函数分段，
// 正文原处的行尾有记号。
//
// ---- DataReader::OpenMemory ----
// 原为在这里写 if (mFile) { fclose… } if (mOwnData) delete[] mData;（没有把 mDataPos 归零）。测试版 43B6C0：第 40 行一句做完 fclose 与 delete[]，
//        之后 43B6F8 mov dword ptr [esi+10h],0（mDataPos = 0）与第 41～43 行的三个赋值；原版内联在 PlayerInfo::LoadDetails 的那一份
//        469540 mov [ebp-1Ch],ebx 也有 mDataPos = 0（ProfileMgr::Load 同）：第 40 行是 Close()，它把四个成员都清掉，其中三个马上被后面的赋值盖过。
//        【会改变行为】（照原版改）：OpenMemory 会把读取位置归零（上游不会）；两个呼叫端都是刚建构的物件，读取位置已经是 0
