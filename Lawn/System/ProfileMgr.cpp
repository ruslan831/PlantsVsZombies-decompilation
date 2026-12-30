#include "Precompile.h"  //  空行、行尾与档尾的说明是为了让程序句落在测试版 0.9.9.1029 的行号上（只差 DeleteOldestProfile：测试版第 181、182 行是两句）；增删行不影响 1051。
#include "DataSync.h"
#include "ProfileMgr.h"
#include "PlayerInfo.h"
#include "../../LawnApp.h"  // 测试版 ProfileMgr.obj 有 LawnApp.h 的 SOUND_EFFECT_VOLUME_FACTOR 记录（S_CONSTANT）
#include "../../SexyAppFramework/SexyAppBase.h"
#include "../../SexyAppFramework/memmgr.h"  // 测试版这个单元的来源档清单有 memmgr.h；位置是推测的（放在引入区最后）

using namespace Sexy;
static int gProfileVersion = 14;


// 原为 ProfileMgr.h 类别里的内联定义 ProfileMgr() { Clear(); }：测试版 map 的 ??0ProfileMgr、??_GProfileMgr 与虚表在 ProfileMgr.obj（466D30）；1051 的 46A6E0 是 ProfileMgr 范围的第一个函数
//0x46A6E0
ProfileMgr::ProfileMgr()
{
    Clear();
}

ProfileMgr::~ProfileMgr()  //0x46A780  // 说明见档尾（ProfileMgr::~ProfileMgr）
{
}

PlayerInfo* ProfileMgr::GetAnyProfile()  //0x46A7C0
{
    if (mProfileMap.size() == 0)
        return NULL;

    PlayerInfo* aPlayerInfo = &mProfileMap.begin()->second;
    aPlayerInfo->LoadDetails();
    aPlayerInfo->mUseSeq = mNextProfileUseSeq++;
    return aPlayerInfo;
}

void ProfileMgr::Clear()  //0x46A7F0
{
    mProfileMap.clear();
    mNextProfileId = 1U;
    mNextProfileUseSeq = 1U;
}

void ProfileMgr::SyncState(DataSync& theSync)  //0x46A830
{
    DataReader* aReader = theSync.GetReader();
    DataWriter* aWriter = theSync.GetWriter();

    int aVersion = gProfileVersion;
    theSync.SyncLong(aVersion);
    theSync.SetVersion(aVersion);

    if (aVersion == gProfileVersion)
    {

        // [1051] 原为宣告在 if (aReader) 里面、clear() 之后。原版 46A898 xor eax,eax / cmp esi,eax /
        // mov [esp+1Ch],eax / mov [esp+24h],eax 之后才 je——两个变数在判断 aReader 之前就清零
        int aMaxUseSeq = 0;
        int aMaxProfileId = 0;
        if (aReader)
        {
            mProfileMap.clear();

            int aProfileCount = aReader->ReadShort();  // [1051] 原为 for (int aProfileCount = ReadShort(); aProfileCount > 0; aProfileCount--)。原版 46A987 sub [esp+10h],1 / jne： 往上数、没有用到的回圈变数被改成倒数；46A89C 先清 aMaxUseSeq、46A936 先比 mUseSeq
            for (int i = 0; i < aProfileCount; i++)
            {
                PlayerInfo aProfile;
                aProfile.SyncSummary(theSync);

                if (aProfile.mUseSeq > aMaxUseSeq)
                {
                    aMaxUseSeq = aProfile.mUseSeq;
                }

                if (aProfile.mId > aMaxProfileId)
                {
                    aMaxProfileId = aProfile.mId;
                }

                mProfileMap[aProfile.mName] = aProfile;
            }

            mNextProfileId = aMaxProfileId + 1;
            mNextProfileUseSeq = aMaxUseSeq + 1;
        }
        else
        {
            aWriter->WriteShort((short)mProfileMap.size());
            for (ProfileMap::iterator anItr = mProfileMap.begin(); anItr != mProfileMap.end(); ++anItr)  // 上游是 anItr++。测试版的 const_iterator::_Inc（4654E0）紧接在 _Rrotate 之后，两处都用后置 ++ 时会排到 _Dec 之后：至少一处是前置 ++，哪一处分不出来（另一处在第 175 行）

                anItr->second.SyncSummary(theSync);
        }
    }
}

void ProfileMgr::Load()  //0x46ABC0  // 名字照测试版 PDB：aFileName→aFilename
{
    Buffer aBuffer;
    std::string aFilename = GetAppDataFolder() + "userdata/users.dat";
    if (!gSexyAppBase->ReadBufferFromFile(aFilename, &aBuffer, false))  // [1051] 原为 try 包着 if (ReadBufferFromFile(…)) { … }。原版 46AC52 读不到时 jne 不成立、46AC54～46AC68 自己解构 aFilename 再 jmp 46AD5A；46AC4B 之前没有设 try 的例外状态：先 return，try 只包读档之后的部分
        return;

    try
    {
        DataReader aReader;
        aReader.OpenMemory(aBuffer.GetDataPtr(), aBuffer.GetDataLen(), false);
        DataSync aSync(aReader);
        SyncState(aSync);
    }
    catch (DataReaderException&)
    {
        Clear();
    }
}

void ProfileMgr::Save()  //0x46AD80  // 名字照测试版 PDB：aFileName→aFilename
{
    DataWriter aWriter;
    aWriter.OpenMemory(0x20);
    DataSync aSync(aWriter);
    SyncState(aSync);

    MkDir(GetAppDataFolder() + "userdata");
    std::string aFilename = GetAppDataFolder() + "userdata/users.dat";
    gSexyAppBase->WriteBytesToFile(aFilename, aWriter.GetDataPtr(), aWriter.GetDataLen());
}

void ProfileMgr::DeleteProfile(ProfileMap::iterator theProfile)
{
    theProfile->second.DeleteUserFiles();
    mProfileMap.erase(theProfile);
}

//0x46AF70
bool ProfileMgr::DeleteProfile(const SexyString& theName)
{
    ProfileMap::iterator anItr = mProfileMap.find(theName);
    if (anItr == mProfileMap.end())
        return false;

    DeleteProfile(anItr);
    return true;
}

bool ProfileMgr::RenameProfile(const SexyString& theOldName, const SexyString& theNewName)  //0x46AFF0
{
    ProfileMap::iterator anOldItr = mProfileMap.find(theOldName);
    if (anOldItr == mProfileMap.end())
        return false;

    if (_stricmp(theOldName.c_str(), theNewName.c_str()) == 0)  // 判断修改前后的用户名是否一致，一致则直接在原存档中进行修改，否则需要额外操作
    {
        anOldItr->second.mName = theNewName;
        return true;
    }

    std::pair<ProfileMap::iterator, bool> aRet;  // [1051] 上游直接用 emplace 的返回值初始化。原版 46B0DF～46B0EB 把返回值的三个 dword 复制到 aRet：先宣告再赋值  // 向 mProfileMap 中插入一个由新用户名及旧存档组成的对组
    aRet = mProfileMap.insert(ProfileMap::value_type(theNewName, anOldItr->second));
    if (!aRet.second)  // 通过返回值检测新用户名是否与原有存档重复，重复则返回 false，插入成功则继续操作
        return false;

    mProfileMap.erase(anOldItr);  // 删除 mProfileMap 中原用户名及旧存档的键值对
    // 修改新插入的键值对中存档的用户名
    PlayerInfo* aProfile = &aRet.first->second;
    aProfile->mName = theNewName;
    return true;
}

void ProfileMgr::DeleteOldestProfile()  //0x46B1C0
{
    if (mProfileMap.size() == 0)
        return;

    ProfileMap::iterator anItr = mProfileMap.begin();  //将 mUseSeq 最小的存档的所在位置记录在 anOldest 迭代器中 [1051] 上游先定义 anOldest、anItr 在 for 里定义。测试版第 172 行取 begin()、第 173 行复制一份；1051 46B1D4～46B1E9（anItr 在 esi／edi）
    ProfileMap::iterator anOldest = anItr;

    for (; anItr != mProfileMap.end(); ++anItr)  // 原为 anItr++，见第 87 行的说明
    {
        if (anItr->second.mUseSeq < anOldest->second.mUseSeq)
            anOldest = anItr;
    }
    //删除记录的 mUseSeq 最小的存档
    DeleteProfile(anOldest);

}






//0x46B290
PlayerInfo* ProfileMgr::GetProfile(const SexyString& theName)
{
    ProfileMap::iterator anItr = mProfileMap.find(theName);
    if (anItr != mProfileMap.end())
    {
        PlayerInfo* aProfile = &anItr->second;
        aProfile->LoadDetails();
        aProfile->mUseSeq = mNextProfileUseSeq++;
        return aProfile;
    }

    return NULL;
}

PlayerInfo* ProfileMgr::AddProfile(const SexyString& theName)  //0x46B310
{
    std::pair<ProfileMap::iterator, bool> aRet;  // [1051] 上游直接初始化。原版 46B38C～46B394 把 insert 回传的暂存物件三个字段读进暂存器（ecx 再存 [esp+8]、esi、ebx）：先宣告再赋值
    aRet = mProfileMap.insert(ProfileMap::value_type(theName, PlayerInfo()));
    if (!aRet.second)  // [1051] 原为 if (aRet.second) { … } return NULL;。原版 46B436 jne 跳过 return NULL（直落的是 return NULL）
        return NULL;

    PlayerInfo* aProfile = &aRet.first->second;
    aProfile->mName = theName;
    aProfile->mId = mNextProfileId++;
    aProfile->mUseSeq = mNextProfileUseSeq++;

    DeleteOldProfiles();

    return aProfile;
}

// ======== 档尾的说明 ========
// 正文的行大多照测试版的行号表排，有些地方没有空行可放说明：那些说明写在这里，按函数分段，
// 正文原处的行尾有记号。
//
// ---- ProfileMgr::~ProfileMgr ----
// 原为 ProfileMgr.h 类别里的内联定义 virtual ~ProfileMgr() { ; }。1051 的删除式解构 46A780 排在建构式 46A6E0 之后、
//        GetAnyProfile 46A7C0 之前；这里编出来，删除式解构排在解构式定义的位置（类别里内联时排在建构式前面），
//        小型 LTCG 实验的结果也是这样。测试版行号表在建构式（16～18 行）与 GetAnyProfile（25 行起）之间多空 4 行。
