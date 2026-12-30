#include "Precompile.h"   
#include "Music.h"
#include "../Board.h"
#include "../Zombie.h"  // 见 Board.h：测试版 Music.obj 有 Zombie.h 的记录
#include "PlayerInfo.h"
#include "../../LawnApp.h"
#include "../../PakLib/PakInterface.h"
#include "../../Sexy.TodLib/TodCommon.h"
#include "../../SexyAppFramework/BassLoader.h"
#include "../../SexyAppFramework/BassMusicInterface.h"

using namespace Sexy;

// 成段的空行让这个档的多数断言和语句落在测试版 0.9.9.1029 的行号上（测试版的 TOD_ASSERT 把 __LINE__ 推进 TodAssertFailed 的参数，行号是它机器码的一部分）。没有对上的：TodLoadMusic 的断言（测试版第 90 行）、PlayFromOffset 的断言（第 357 行）、PlayMusic 的前段（晚 1 行）、GameMusicPause 的第一行（第 1089 行），以及机器码不同的七个函数的一部分句子。增删行数不影响 1051。














//0x45A260
Music::Music()
{









	mApp = (LawnApp*)gSexyAppBase;
	mMusicInterface = mApp->mMusicInterface;
	mCurMusicTune = MusicTune::MUSIC_TUNE_NONE;
	mCurMusicFileMain = MusicFile::MUSIC_FILE_NONE;
	mCurMusicFileDrums = MusicFile::MUSIC_FILE_NONE;
	mCurMusicFileHihats = MusicFile::MUSIC_FILE_NONE;
	mBurstOverride = -1;
	mMusicDrumsState = MusicDrumsState::MUSIC_DRUMS_OFF;
	mQueuedDrumTrackPackedOrder = -1;
	mBaseBPM = 155;
	mBaseModSpeed = 3;
	mMusicBurstState = MusicBurstState::MUSIC_BURST_OFF;
	mPauseOffset = 0;
	mPauseOffsetDrums = 0;
	mPaused = false;
	mMusicDisabled = false;
	mFadeOutCounter = 0;
	mFadeOutDuration = 0;
}
MusicFileData gMusicFileData[MusicFile::NUM_MUSIC_FILES] = { 0 };  //0x6A9ED0  上游没写初值；这里写 = { 0 }（值相同；= { } 配置也一样）：1051 的 6A9ED0～E3 在写了零初值的区段，紧接在这个档的 gPakFileMapping、gPakInterfaceP（6A9EC8、CC）之后、Reanimator 的 4 个（6A9EE4）之前；测试版 6B0A54 也紧接在 Music.obj 的 gPakInterfaceP（6B0A50）之后
bool Music::TodLoadMusic(MusicFile theMusicFile, const std::string& theFileName)  //0x45A2C0
{
	BassMusicInterface* aBass = (BassMusicInterface*)mApp->mMusicInterface;  // [1051] 上游写在 aHMusic、aStream 之后。原版 45A2F7 先存 aBass
	HMUSIC aHMusic = NULL;
	HSTREAM aStream = NULL;
	std::string anExt;

	int aDot = theFileName.rfind('.');
	if (aDot != std::string::npos)  // 文件名中不含“.”（文件无扩展名）
		anExt = StringToLower(theFileName.substr(aDot + 1));  // 取得小写的文件扩展名

	if (anExt.compare("wav") && anExt.compare("ogg") && anExt.compare("mp3"))  // 如果不是这三种拓展名
	{
		PFILE* pFile = p_fopen(theFileName.c_str(), "rb");
		if (pFile == NULL)
			return false;

		p_fseek(pFile, 0, SEEK_END);  // 指针调整至文件末尾
		int aSize = p_ftell(pFile);  // 当前位置即为文件长度
		p_fseek(pFile, 0, SEEK_SET);  // 指针调回文件开头
		void* aData = operator new[](aSize);
		p_fread(aData, sizeof(char), aSize, pFile);  // 按字节读取数据
		p_fclose(pFile);  // 关闭文件流

		if (gBass->mVersion2)
			aHMusic = gBass->BASS_MusicLoad2(true, aData, 0, 0, aBass->mMusicLoadFlags, 0);
		else
			aHMusic = gBass->BASS_MusicLoad(true, aData, 0, 0, aBass->mMusicLoadFlags);
		delete[] aData;

		if (aHMusic == NULL)
			return false;
	}
	else
	{
		PFILE* pFile = p_fopen(theFileName.c_str(), "rb");
		if (pFile == NULL)
			return false;

		p_fseek(pFile, 0, SEEK_END);  // 指针调整至文件末尾
		int aSize = p_ftell(pFile);  // 当前位置即为文件长度
		p_fseek(pFile, 0, SEEK_SET);  // 指针调回文件开头
		void* aData = operator new[](aSize);
		p_fread(aData, sizeof(char), aSize, pFile);  // 按字节读取数据
		p_fclose(pFile);  // 关闭文件流
		
		aStream = gBass->BASS_StreamCreateFile(true, aData, 0, aSize, 0);
		if (aStream == NULL)
		{
			// [1051] 原为先记录 gMusicFileData 再检查，失败时不释放；原版失败时释放 aData 并回传 false，成功才记录
			operator delete[](aData);
			return false;
		}

		TOD_ASSERT(gMusicFileData[theMusicFile].mFileData == NULL);
		gMusicFileData[theMusicFile].mFileData = (unsigned char*)aData;
	}

	BassMusicInfo aMusicInfo;
	// [1051] 原为先写 mHStream。原版 45A641 先读 [esp+14h]（句柄）再读 [esp+0B8h]（theMusicFile）：整个建置里先写 mHMusic 时相同（45A650 存 mHStream、45A654 存 mHMusic）；单档编译照源码的次序存，和原版相反
	aMusicInfo.mHMusic = aHMusic;
	aMusicInfo.mHStream = aStream;
	aBass->mMusicMap.insert(BassMusicMap::value_type(theMusicFile, aMusicInfo));  // 将目标音乐文件编号和音乐信息的对组加入音乐数据容器
	return true;
}

//0x45A6C0
void Music::SetupMusicFileForTune(MusicFile theMusicFile, MusicTune theMusicTune)  // 名字照测试版 PDB：aHMusic→aMusicHandle
{
	int aTrackCount = 0;
	int aTrackStart1 = -1, aTrackEnd1 = -1, aTrackStart2 = -1, aTrackEnd2 = -1;

	// [1051] 原为两层 switch（外层 theMusicTune、里层 theMusicFile）。原版两层都是照源码顺序逐个比较，没有跳转表也没有 sub 连环：
	//        45A6CC cmp eax,1 / jne 45A723；45A6DD cmp ecx,eax / jne；45A6F1 cmp ecx,3 / jne；45A707 cmp ecx,2 / jne 45A7F9；
	//        45A723 cmp eax,3 / jne 45A77B；45A728 cmp ecx,1；45A73D cmp ecx,3；45A75F cmp ecx,2；45A77B cmp eax,4；… 45A7BA cmp eax,5；…；
	//        其余的曲子走 45A7F9 cmp ecx,1 / … / 45A7FE cmp ecx,2 那一段。
	// [1051] 原版 45A70A、45A762、45A7A8、45A7E7 四个“文件 == DRUMS”不成立时都跳到 45A7F9（最后那个 MAIN || DRUMS 的判断），而不是汇合点：
	//        一条平的 if／else if 链（曲子 && 文件），最后一支不判断曲子；测试版第 136～222 行同。
	//        四首曲子的 MAIN、DRUMS 都在前面接住了，最后一支只会由其余的曲子进来，结果相同
	if (theMusicTune == MusicTune::MUSIC_TUNE_DAY_GRASSWALK && theMusicFile == MusicFile::MUSIC_FILE_MAIN_MUSIC)
	{
		aTrackCount = 29;
		aTrackStart1 = 0;
		aTrackEnd1 = 23;
	}
	else if (theMusicTune == MusicTune::MUSIC_TUNE_DAY_GRASSWALK && theMusicFile == MusicFile::MUSIC_FILE_HIHATS)
	{
		aTrackCount = 29;
		aTrackStart1 = 27;
		aTrackEnd1 = 27;
	}
	else if (theMusicTune == MusicTune::MUSIC_TUNE_DAY_GRASSWALK && theMusicFile == MusicFile::MUSIC_FILE_DRUMS)
	{
		aTrackCount = 29;
		aTrackStart1 = 24;
		aTrackEnd1 = 26;
	}
	else if (theMusicTune == MusicTune::MUSIC_TUNE_POOL_WATERYGRAVES && theMusicFile == MusicFile::MUSIC_FILE_MAIN_MUSIC)
	{
		aTrackCount = 29;
		aTrackStart1 = 0;
		aTrackEnd1 = 17;
	}
	else if (theMusicTune == MusicTune::MUSIC_TUNE_POOL_WATERYGRAVES && theMusicFile == MusicFile::MUSIC_FILE_HIHATS)
	{
		aTrackCount = 29;
		aTrackStart1 = 18;
		aTrackEnd1 = 24;
		aTrackStart2 = 29;
		aTrackEnd2 = 29;
	}
	else if (theMusicTune == MusicTune::MUSIC_TUNE_POOL_WATERYGRAVES && theMusicFile == MusicFile::MUSIC_FILE_DRUMS)
	{
		aTrackCount = 29;
		aTrackStart1 = 18;
		aTrackEnd1 = 28;  // [1051] 上一行的 18：原版 45A76B lea ebp,[ecx+10h]（ecx＝2）；上游和测试版（第 171 行）是 25
	}
	else if (theMusicTune == MusicTune::MUSIC_TUNE_FOG_RIGORMORMIST && theMusicFile == MusicFile::MUSIC_FILE_MAIN_MUSIC)
	{
		aTrackCount = 29;
		aTrackStart1 = 0;
		aTrackEnd1 = 15;
	}
	else if (theMusicTune == MusicTune::MUSIC_TUNE_FOG_RIGORMORMIST && theMusicFile == MusicFile::MUSIC_FILE_HIHATS)
	{
		aTrackCount = 29;
		aTrackStart1 = 23;
		aTrackEnd1 = 23;
	}
	else if (theMusicTune == MusicTune::MUSIC_TUNE_FOG_RIGORMORMIST && theMusicFile == MusicFile::MUSIC_FILE_DRUMS)
	{
		aTrackCount = 29;
		aTrackStart1 = 16;
		aTrackEnd1 = 22;
	}
	else if (theMusicTune == MusicTune::MUSIC_TUNE_ROOF_GRAZETHEROOF && theMusicFile == MusicFile::MUSIC_FILE_MAIN_MUSIC)
	{
		aTrackCount = 29;
		aTrackStart1 = 0;
		aTrackEnd1 = 17;
	}
	else if (theMusicTune == MusicTune::MUSIC_TUNE_ROOF_GRAZETHEROOF && theMusicFile == MusicFile::MUSIC_FILE_HIHATS)
	{
		aTrackCount = 29;
		aTrackStart1 = 21;
		aTrackEnd1 = 21;
	}
	else if (theMusicTune == MusicTune::MUSIC_TUNE_ROOF_GRAZETHEROOF && theMusicFile == MusicFile::MUSIC_FILE_DRUMS)
	{
		aTrackCount = 29;
		aTrackStart1 = 18;
		aTrackEnd1 = 20;
	}
	else if (theMusicFile == MusicFile::MUSIC_FILE_MAIN_MUSIC || theMusicFile == MusicFile::MUSIC_FILE_DRUMS)
	{
		aTrackCount = 29;
		aTrackStart1 = 0;
		aTrackEnd1 = 29;
	}

	HMUSIC aMusicHandle = GetBassMusicHandle(theMusicFile);
	for (int aTrack = 0; aTrack <= aTrackCount; aTrack++)  // [1051] 原为 aTrack < aTrackCount
	{
		int aVolume;
		if (aTrack >= aTrackStart1 && aTrack <= aTrackEnd1)
			aVolume = 100;
		else if (aTrack >= aTrackStart2 && aTrack <= aTrackEnd2)
			aVolume = 100;
		else
			aVolume = 0;

		gBass->BASS_MusicSetAttribute(aMusicHandle, BASS_MUSIC_ATTRIB_VOL_CHAN + aTrack, aVolume);  // 设置音乐每条轨道的音量属性（静音与否）
	}
}












void Music::LoadSong(MusicFile theMusicFile, const std::string& theFileName)
{
	//TodHesitationTrace("preloadsong");  // [1051] 原版没有这个调用（字串不在 exe 里）
	if (!TodLoadMusic(theMusicFile, theFileName))
	{
		TodTrace("Music failed to load\n");  // 字串照测试版 458A50（原为 "music failed to load＼n"）；【会改变行为，只限 _DEBUG／BETA_BUILD】
		mMusicDisabled = true;
	}
	else
	{
		// [1051] 原为 gBass->BASS_MusicSetAttribute(GetBassMusicHandle(theMusicFile), …)。原版（内联在 MusicTitleScreenInit）45A906 先 call GetBassMusicHandle，
		// 之后才 45A90B mov ecx,[gBass] / mov edx,[ecx+0A8h] / push 4 / push 2 / push eax：句柄先存进区域变数
		HMUSIC aHMusic = GetBassMusicHandle(theMusicFile);
		gBass->BASS_MusicSetAttribute(aHMusic, BASS_MUSIC_ATTRIB_PSCALER, MUSIC_ROW_FACTOR);  // 设置音乐定位精确度属性
		//TodHesitationTrace("song '%s'", theFileName.c_str());  // [1051] 原版没有这个调用（字串不在 exe 里）
	}
}

//0x45A8A0
void Music::MusicTitleScreenInit()
{
	LoadSong(MusicFile::MUSIC_FILE_MAIN_MUSIC, "sounds\\mainmusic.mo3");
	MakeSureMusicIsPlaying(MusicTune::MUSIC_TUNE_TITLE_CRAZY_DAVE_MAIN_THEME);
}

int Music::GetNumLoadingTasks()
{
	return 3500 * 2;  // 原版  //return 800 * 3;  // 测试版
}

void Music::MusicInit()  //0x45A980
{
#if defined(_DEBUG) || defined(BETA_BUILD)  // 原为 #ifdef _DEBUG；测试版 Music::MusicInit（458BE0）也编了这两段：第 287 行载入 ZombiesOnYourLawn.ogg、第 292 行的追踪
	int aNumLoadingTasks = mApp->mCompletedLoadingThreadTasks + GetNumLoadingTasks();
#endif

	LoadSong(MusicFile::MUSIC_FILE_DRUMS, "sounds\\mainmusic.mo3");
	mApp->mCompletedLoadingThreadTasks += /*原版*/3500;///*测试版*/800;
	LoadSong(MusicFile::MUSIC_FILE_HIHATS, "sounds\\mainmusic_hihats.mo3");
	mApp->mCompletedLoadingThreadTasks += /*原版*/3500;///*测试版*/800;

#if defined(_DEBUG) || defined(BETA_BUILD)  // 同本函数开头的 #if
	LoadSong(MusicFile::MUSIC_FILE_CREDITS_ZOMBIES_ON_YOUR_LAWN, "sounds\\ZombiesOnYourLawn.ogg");
	mApp->mCompletedLoadingThreadTasks += /*原版*/3500;///*测试版*/800;
	if (mApp->mCompletedLoadingThreadTasks != aNumLoadingTasks)
		TodTrace("Didn't calculate loading task count correctly!!!!");
#endif
}

//0x45AAC0
void Music::MusicCreditScreenInit()
{
#ifndef _DEBUG
	BassMusicInterface* aBass = (BassMusicInterface*)mApp->mMusicInterface;
	// [1051] 上游写成 if (find(…) == end())，编译出来先读 end()。原版 45AAFB call find（结果写进 [esp+0Ch]）之后，45AB06 mov ebx,[esi+4] 才读 end()：迭代器先存局部变量
	BassMusicMap::iterator anItr = aBass->mMusicMap.find((int)MusicFile::MUSIC_FILE_CREDITS_ZOMBIES_ON_YOUR_LAWN);
	if (anItr == aBass->mMusicMap.end())  // 如果尚未加载
		LoadSong(MusicFile::MUSIC_FILE_CREDITS_ZOMBIES_ON_YOUR_LAWN, "sounds\\ZombiesOnYourLawn.ogg");  // [1051] 原为 MUSIC_FILE_MAIN_MUSIC
#endif
}



//0x45ABB0
void Music::StopAllMusic()
{
	if (mMusicInterface != NULL)
	{
		if (mCurMusicFileMain != MusicFile::MUSIC_FILE_NONE)
		{
			mMusicInterface->StopMusic(mCurMusicFileMain);
		}

		if (mCurMusicFileDrums != MusicFile::MUSIC_FILE_NONE)
		{
			mMusicInterface->StopMusic(mCurMusicFileDrums);
		}

		if (mCurMusicFileHihats != MusicFile::MUSIC_FILE_NONE)

			mMusicInterface->StopMusic(mCurMusicFileHihats);
	}


	mCurMusicTune = MusicTune::MUSIC_TUNE_NONE;
	mCurMusicFileMain = MusicFile::MUSIC_FILE_NONE;
	mCurMusicFileDrums = MusicFile::MUSIC_FILE_NONE;
	mCurMusicFileHihats = MusicFile::MUSIC_FILE_NONE;
	mMusicDrumsState = MusicDrumsState::MUSIC_DRUMS_OFF;
	mMusicBurstState = MusicBurstState::MUSIC_BURST_OFF;
	mQueuedDrumTrackPackedOrder = -1;  // 原为写在 mMusicDrumsState 之前。内联在 ChallengeScreen::ChallengeScreen 的复本 42E154～42E15A 是 [esi+2Ch]、[esi+24h] 在 [esi+30h] 之前（独立的函数体 45ABFD 是 [esi+30h] 在前）
	mPauseOffset = 0;
	mPauseOffsetDrums = 0;
	mPaused = false;
	mFadeOutCounter = 0;
}

HMUSIC Music::GetBassMusicHandle(MusicFile theMusicFile)  //0x45AC20
{
	BassMusicInterface* aBass = (BassMusicInterface*)mApp->mMusicInterface;
	BassMusicMap::iterator anItr = aBass->mMusicMap.find((int)theMusicFile);
	TOD_ASSERT(anItr != aBass->mMusicMap.end());
	BassMusicInfo* aMusicInfo = &anItr->second;
	return aMusicInfo->mHMusic;
}
void Music::PlayFromOffset(MusicFile theMusicFile, int theOffset, double theVolume)  //0x45AC70
{
	BassMusicInterface* aBass = (BassMusicInterface*)mApp->mMusicInterface;
	BassMusicMap::iterator anItr = aBass->mMusicMap.find((int)theMusicFile);
	// [1051] 原为 TOD_ASSERT(anItr != aBass->mMusicMap.end());（发行版里什么都不做）。【照原版改，行为不同】原版找不到这个音乐文件时直接返回：
	//        45ACB3 mov esi,[esp+14h] / 45ACB7 cmp esi,[esp+1Ch]（end()）/ 45ACBB je 45AD97（函数结尾）。上游找不到时会去解引用 end()。
	TOD_ASSERT(anItr != aBass->mMusicMap.end());  // 测试版 Music::PlayFromOffset 第 357 行有这一句（1051 没有代码，下面的返回照 1051）
	if (anItr == aBass->mMusicMap.end())
		return;

	BassMusicInfo* aMusicInfo = &anItr->second;

	if (aMusicInfo->mHStream)
	{
		// [1051] 原为 bool aNoLoop = theMusicFile == MUSIC_FILE_CREDITS_ZOMBIES_ON_YOUR_LAWN;（MV 音乐不循环），再 mMusicInterface->PlayMusic(…)。
		//        原版先存 false、成立时再存 true（45ACDA cmp ebp,4 / mov byte ptr [esp+24h],0 / jne / mov byte ptr [esp+24h],1），
		//        而且是经过开头取的 aBass 调用的（45ACF1 mov eax,[edi] / mov eax,[eax+8] / … / mov ecx,edi / call eax；edi = mApp->mMusicInterface）。
		//        Music::mMusicInterface 与 mApp->mMusicInterface 平常是同一个对象；【只有两者不同时才有差别】
		bool aNoLoop = false;
		if (theMusicFile == MusicFile::MUSIC_FILE_CREDITS_ZOMBIES_ON_YOUR_LAWN)
			aNoLoop = true;
		aBass->PlayMusic(theMusicFile, theOffset, aNoLoop);
	}
	else
	{
		gBass->BASS_ChannelStop(aMusicInfo->mHMusic);  // 先停止正在播放的音乐
		SetupMusicFileForTune(theMusicFile, mCurMusicTune);  // 调整每条轨道的静音与否
		aMusicInfo->mStopOnFade = false;
		aMusicInfo->mVolume = aMusicInfo->mVolumeCap * theVolume;
		aMusicInfo->mVolumeAdd = 0.0;
		gBass->BASS_ChannelSetAttributes(aMusicInfo->mHMusic, -1, aMusicInfo->mVolume * 100.0, -101);  // 调整音乐音量
		gBass->BASS_ChannelSetFlags(aMusicInfo->mHMusic, BASS_MUSIC_POSRESET | BASS_MUSIC_RAMP | BASS_MUSIC_LOOP);
		gBass->BASS_ChannelSetPosition(aMusicInfo->mHMusic, theOffset | 0x80000000);  // 设置偏移位置
		gBass->BASS_ChannelPlay(aMusicInfo->mHMusic, false);  // 重新开始播放
	}
}
void Music::PlayMusic(MusicTune theMusicTune, int theOffset, int theDrumsOffset)  //0x45ADB0
{
	if (mMusicDisabled)
		return;




	mCurMusicTune = theMusicTune;
	mCurMusicFileMain = MusicFile::MUSIC_FILE_NONE;
	mCurMusicFileDrums = MusicFile::MUSIC_FILE_NONE;
	mCurMusicFileHihats = MusicFile::MUSIC_FILE_NONE;
	// [1051] 原为 bool aRestartingSong = theOffset != -1;。原版先存 false、成立时再存 true（45ADDA、45ADE4）
	bool aRestartingSong = false;
	if (theOffset != -1)
	{
		aRestartingSong = true;
	}

	switch (theMusicTune)
	{
	case MusicTune::MUSIC_TUNE_DAY_GRASSWALK:
		mCurMusicFileMain = MusicFile::MUSIC_FILE_MAIN_MUSIC;
		mCurMusicFileDrums = MusicFile::MUSIC_FILE_DRUMS;
		mCurMusicFileHihats = MusicFile::MUSIC_FILE_HIHATS;

		if (theOffset == -1)
		{
			theOffset = 0;
		}

		PlayFromOffset(mCurMusicFileMain, theOffset, 1.0);
		PlayFromOffset(mCurMusicFileDrums, theOffset, 0.0);
		PlayFromOffset(mCurMusicFileHihats, theOffset, 0.0);
		break;


	case MusicTune::MUSIC_TUNE_NIGHT_MOONGRAINS:
		mCurMusicFileMain = MusicFile::MUSIC_FILE_MAIN_MUSIC;
		mCurMusicFileDrums = MusicFile::MUSIC_FILE_DRUMS;
		if (theOffset == -1)
		{
			theOffset = 0x80000030;
			theDrumsOffset = 0x8000005C;
		}

		PlayFromOffset(mCurMusicFileMain, theOffset, 1.0);
		PlayFromOffset(mCurMusicFileDrums, theDrumsOffset, 1.0);  // [1051] 原为 0.0
		break;


	case MusicTune::MUSIC_TUNE_POOL_WATERYGRAVES:
		mCurMusicFileMain = MusicFile::MUSIC_FILE_MAIN_MUSIC;
		mCurMusicFileDrums = MusicFile::MUSIC_FILE_DRUMS;
		mCurMusicFileHihats = MusicFile::MUSIC_FILE_HIHATS;
		if (theOffset == -1)
		{
			theOffset = 0x8000005E;
		}

		PlayFromOffset(mCurMusicFileMain, theOffset, 1.0);
		PlayFromOffset(mCurMusicFileDrums, theOffset, 0.0);
		PlayFromOffset(mCurMusicFileHihats, theOffset, 0.0);
		break;


	case MusicTune::MUSIC_TUNE_FOG_RIGORMORMIST:
		mCurMusicFileMain = MusicFile::MUSIC_FILE_MAIN_MUSIC;
		mCurMusicFileDrums = MusicFile::MUSIC_FILE_DRUMS;
		mCurMusicFileHihats = MusicFile::MUSIC_FILE_HIHATS;
		if (theOffset == -1)
		{
			theOffset = 0x8000007D;
		}

		PlayFromOffset(mCurMusicFileMain, theOffset, 1.0);
		PlayFromOffset(mCurMusicFileDrums, theOffset, 0.0);
		PlayFromOffset(mCurMusicFileHihats, theOffset, 0.0);
		break;


	case MusicTune::MUSIC_TUNE_ROOF_GRAZETHEROOF:
		mCurMusicFileMain = MusicFile::MUSIC_FILE_MAIN_MUSIC;
		mCurMusicFileDrums = MusicFile::MUSIC_FILE_DRUMS;
		mCurMusicFileHihats = MusicFile::MUSIC_FILE_HIHATS;
		if (theOffset == -1)
		{
			theOffset = 0x800000B8;
		}

		PlayFromOffset(mCurMusicFileMain, theOffset, 1.0);
		PlayFromOffset(mCurMusicFileDrums, theOffset, 0.0);
		PlayFromOffset(mCurMusicFileHihats, theOffset, 0.0);
		break;


	case MusicTune::MUSIC_TUNE_CHOOSE_YOUR_SEEDS:
		mCurMusicFileMain = MusicFile::MUSIC_FILE_MAIN_MUSIC;
		if (theOffset == -1)
		{
			theOffset = 0x8000007A;
		}

		PlayFromOffset(mCurMusicFileMain, theOffset, 1.0);
		break;


	case MusicTune::MUSIC_TUNE_TITLE_CRAZY_DAVE_MAIN_THEME:
		mCurMusicFileMain = MusicFile::MUSIC_FILE_MAIN_MUSIC;
		if (theOffset == -1)
		{
			theOffset = 0x80000098;
		}

		PlayFromOffset(mCurMusicFileMain, theOffset, 1.0);
		break;


	case MusicTune::MUSIC_TUNE_ZEN_GARDEN:
		mCurMusicFileMain = MusicFile::MUSIC_FILE_MAIN_MUSIC;
		if (theOffset == -1)
		{
			theOffset = 0xDD;
		}

		PlayFromOffset(mCurMusicFileMain, theOffset, 1.0);
		break;


	case MusicTune::MUSIC_TUNE_PUZZLE_CEREBRAWL:
		mCurMusicFileMain = MusicFile::MUSIC_FILE_MAIN_MUSIC;
		if (theOffset == -1)
		{
			theOffset = 0xB1;
		}

		PlayFromOffset(mCurMusicFileMain, theOffset, 1.0);
		break;


	case MusicTune::MUSIC_TUNE_MINIGAME_LOONBOON:
		mCurMusicFileMain = MusicFile::MUSIC_FILE_MAIN_MUSIC;
		if (theOffset == -1)
		{
			theOffset = 0xA6;
		}

		PlayFromOffset(mCurMusicFileMain, theOffset, 1.0);
		break;


	case MusicTune::MUSIC_TUNE_CONVEYER:
		mCurMusicFileMain = MusicFile::MUSIC_FILE_MAIN_MUSIC;
		if (theOffset == -1)
		{
			theOffset = 0xD4;
		}

		PlayFromOffset(mCurMusicFileMain, theOffset, 1.0);
		break;


	case MusicTune::MUSIC_TUNE_FINAL_BOSS_BRAINIAC_MANIAC:
		mCurMusicFileMain = MusicFile::MUSIC_FILE_MAIN_MUSIC;
		if (theOffset == -1)
		{
			theOffset = 0x9E;
		}

		PlayFromOffset(mCurMusicFileMain, theOffset, 1.0);
		break;


	case MusicTune::MUSIC_TUNE_CREDITS_ZOMBIES_ON_YOUR_LAWN:
		mCurMusicFileMain = MusicFile::MUSIC_FILE_CREDITS_ZOMBIES_ON_YOUR_LAWN;
		if (theOffset == -1)
		{
			theOffset = 0;
		}
		PlayFromOffset(mCurMusicFileMain, theOffset, 1.0);
		break;

	default:
		TOD_ASSERT();  // 原为 TOD_ASSERT(false)。测试版这个断言推入的条件字串是空的
		break;
	}
	if (aRestartingSong)
	{

		if (mCurMusicFileMain != MusicFile::MUSIC_FILE_NONE)
		{
			HMUSIC aHMusic = GetBassMusicHandle(mCurMusicFileMain);
			gBass->BASS_MusicSetAttribute(aHMusic, BASS_MUSIC_ATTRIB_BPM, mBaseBPM);
			gBass->BASS_MusicSetAttribute(aHMusic, BASS_MUSIC_ATTRIB_SPEED, mBaseModSpeed);
		}
		if (mCurMusicFileDrums != -1)
		{
			HMUSIC aHMusic = GetBassMusicHandle(mCurMusicFileDrums);
			gBass->BASS_MusicSetAttribute(aHMusic, BASS_MUSIC_ATTRIB_BPM, mBaseBPM);
			gBass->BASS_MusicSetAttribute(aHMusic, BASS_MUSIC_ATTRIB_SPEED, mBaseModSpeed);
		}
		if (mCurMusicFileHihats != -1)
		{
			HMUSIC aHMusic = GetBassMusicHandle(mCurMusicFileHihats);
			gBass->BASS_MusicSetAttribute(aHMusic, BASS_MUSIC_ATTRIB_BPM, mBaseBPM);
			gBass->BASS_MusicSetAttribute(aHMusic, BASS_MUSIC_ATTRIB_SPEED, mBaseModSpeed);
		}
	}
	else
	{
		HMUSIC aHMusic = GetBassMusicHandle(mCurMusicFileMain);
		mBaseBPM = gBass->BASS_MusicGetAttribute(aHMusic, BASS_MUSIC_ATTRIB_BPM);
		mBaseModSpeed = gBass->BASS_MusicGetAttribute(aHMusic, BASS_MUSIC_ATTRIB_SPEED);
	}
}



//0x45B1B0
void Music::MusicResyncChannel(MusicFile theMusicFileToMatch, MusicFile theMusicFileToSync)
{
	unsigned int aPosToMatch = GetMusicOrder(theMusicFileToMatch);
	unsigned int aPosToSync = GetMusicOrder(theMusicFileToSync);



	int aOrderToSync = aPosToSync >> 16, aOrderToMatch = aPosToMatch >> 16;  // 测试版第 614 行做两个右移、第 616 行才相减：原为一句 (aPosToSync >> 16) - (aPosToMatch >> 16)；两个局部变量的名字是选的

	int aDiff = aOrderToSync - aOrderToMatch;  // 待同步的音乐与目标音乐的乐曲序号之差

	if (abs(aDiff) > 128)  // 相差超过 128 时不调整，直接返回
		return;




	HMUSIC aHMusic = GetBassMusicHandle(theMusicFileToSync);

	// 上游是 aBPM -= 2 / -= 1 / += 2 / -= 1；-= 2、-= 1 会编成 sub。测试版 4573A6、4573AF 是 add edi,-2 / add edi,-1，原版 45B201、45B20A 是 add ebx,-2 / add ebx,-1：
	int aBPM = mBaseBPM;  //        每一支各自写成 mBaseBPM ± n 才是这个形状（aBPM += -2 仍编成 sub）
	if (aDiff > 2)
	{
		aBPM = mBaseBPM - 2;
	}
	else if (aDiff > 0)
	{
		aBPM = mBaseBPM - 1;
	}
	else if (aDiff < -2)
	{
		aBPM = mBaseBPM + 2;
	}
	else if (aDiff < 0)
	{
		aBPM = mBaseBPM + 1;  // [1051] 原为 aBPM -= 1
	}

	gBass->BASS_MusicSetAttribute(aHMusic, BASS_MUSIC_ATTRIB_BPM, aBPM);  // 适当调整待同步音乐的速率以缩小差距
}

void Music::MusicResync()
{
	if (mCurMusicFileMain != MusicFile::MUSIC_FILE_NONE)
	{
		if (mCurMusicFileDrums != MusicFile::MUSIC_FILE_NONE)
			MusicResyncChannel(mCurMusicFileMain, mCurMusicFileDrums);
		if (mCurMusicFileHihats != MusicFile::MUSIC_FILE_NONE)
			MusicResyncChannel(mCurMusicFileMain, mCurMusicFileHihats);
	}
}







//0x45B240
void Music::StartBurst()
{ 
	if (mMusicBurstState != MusicBurstState::MUSIC_BURST_OFF)
		return;



	mMusicBurstState = MusicBurstState::MUSIC_BURST_STARTING;
	mBurstStateCounter = BURST_FADE_IN_TIME;
}

void Music::UpdateMusicBurst()  //0x45B260
{
	if (mApp->mBoard == NULL)
		return;
	if (mApp->mGameMode == GameMode::GAMEMODE_INTRO)  // [1051] 上游和测试版都没有这个判断；原版 45B275 cmp [edx+7F8h],48h / je 45B65F
		return;

	int aBurstScheme;
	if (mCurMusicTune == MusicTune::MUSIC_TUNE_DAY_GRASSWALK || mCurMusicTune == MusicTune::MUSIC_TUNE_POOL_WATERYGRAVES ||
		mCurMusicTune == MusicTune::MUSIC_TUNE_FOG_RIGORMORMIST || mCurMusicTune == MusicTune::MUSIC_TUNE_ROOF_GRAZETHEROOF)
		aBurstScheme = 1;
	else if (mCurMusicTune == MusicTune::MUSIC_TUNE_NIGHT_MOONGRAINS)
		aBurstScheme = 2;
	else
		return;

	int aPackedOrderMain = GetMusicOrder(mCurMusicFileMain);
	if (mBurstStateCounter > 0)
		mBurstStateCounter--;
	if (mDrumsStateCounter > 0)
		mDrumsStateCounter--;

	float aFadeTrackVolume = 0.0f;
	float aDrumsVolume = 0.0f;
	float aMainTrackVolume = 1.0f;
	// [1051] 原为 switch；原版的 Music::UpdateMusicBurst（45B260）里没有跳转表也没有 sub 连环，是照源码顺序逐个比较的 if 链
	if (mMusicBurstState == MusicBurstState::MUSIC_BURST_OFF)
	{
		if (mApp->mBoard->CountZombiesOnScreen() >= 10 || mBurstOverride == 1)
			StartBurst();
	}
	else if (mMusicBurstState == MusicBurstState::MUSIC_BURST_STARTING)
	{
		if (aBurstScheme == 1)
		{
			aFadeTrackVolume = TodAnimateCurveFloat(BURST_FADE_IN_TIME, 0, mBurstStateCounter, 0.0f, 1.0f, TodCurves::CURVE_LINEAR);
			if (mBurstStateCounter == 100)
			{
				mMusicDrumsState = MusicDrumsState::MUSIC_DRUMS_ON_QUEUED;
				mQueuedDrumTrackPackedOrder = aPackedOrderMain;
			}
			// 原为 else if。原版 45B36B 存完 mQueuedDrumTrackPackedOrder 直落 45B36E test edi,edi（再判断一次 == 0），
			//        测试版 4574F4（第 738 行）同样直落 4574F7（第 741 行，中间空一行）：下一支是独立的 if。
			//        上一支不改 mBurstStateCounter（== 100 时这里不成立），结果相同
			if (mBurstStateCounter == 0)
			{
				mMusicBurstState = MusicBurstState::MUSIC_BURST_ON;
				mBurstStateCounter = BURST_MIN_TIME;
			}
		}
		else if (aBurstScheme == 2)
		{
			if (mMusicDrumsState == MusicDrumsState::MUSIC_DRUMS_OFF)
			{
				mMusicDrumsState = MusicDrumsState::MUSIC_DRUMS_ON_QUEUED;
				mQueuedDrumTrackPackedOrder = aPackedOrderMain;
				mBurstStateCounter = 400;
			}
			else if (mMusicDrumsState == MusicDrumsState::MUSIC_DRUMS_ON_QUEUED)
				mBurstStateCounter = 400;
			else
			{
				aMainTrackVolume = TodAnimateCurveFloat(400, 0, mBurstStateCounter, 1.0f, 0.0f, TodCurves::CURVE_LINEAR);
				if (mBurstStateCounter == 0)
				{
					mMusicBurstState = MusicBurstState::MUSIC_BURST_ON;
					mBurstStateCounter = BURST_MIN_TIME;
				}
			}
		}
	}
	else if (mMusicBurstState == MusicBurstState::MUSIC_BURST_ON)
	{
		aFadeTrackVolume = 1.0f;
		if (aBurstScheme == 2)
			aMainTrackVolume = 0.0f;
		if (mBurstStateCounter == 0 && ((mApp->mBoard->CountZombiesOnScreen() < 4 && mBurstOverride == -1) || mBurstOverride == 2))
		{
			if (aBurstScheme == 1)
			{
				mMusicBurstState = MusicBurstState::MUSIC_BURST_FINISHING;
				mBurstStateCounter = BURST_FADE_OUT_TIME;
				mMusicDrumsState = MusicDrumsState::MUSIC_DRUMS_OFF_QUEUED;
				mQueuedDrumTrackPackedOrder = aPackedOrderMain;
			}
			else if (aBurstScheme == 2)
			{
				mMusicBurstState = MusicBurstState::MUSIC_BURST_FINISHING;
				mBurstStateCounter = 1100;
				mMusicDrumsState = MusicDrumsState::MUSIC_DRUMS_FADING;
				mDrumsStateCounter = 800;
			}
		}
	}
	else if (mMusicBurstState == MusicBurstState::MUSIC_BURST_FINISHING)
	{
		if (aBurstScheme == 1)
			aFadeTrackVolume = TodAnimateCurveFloat(BURST_FADE_OUT_TIME, 0, mBurstStateCounter, 1.0f, 0.0f, TodCurves::CURVE_LINEAR);
		else
			aMainTrackVolume = TodAnimateCurveFloat(400, 0, mBurstStateCounter, 0.0f, 1.0f, TodCurves::CURVE_LINEAR);
		if (mBurstStateCounter == 0 && mMusicDrumsState == MusicDrumsState::MUSIC_DRUMS_OFF)
			mMusicBurstState = MusicBurstState::MUSIC_BURST_OFF;
	}

	// aDrumsJumpOrder 原为写在 aOrderMain、aOrderDrum 之前。原版 45B4C5 xor ecx,ecx / 45B4C7 xor edx,edx 之后
	//        45B4C9 才 or ebx,-1（测试版 45764D～457651 同）；初值都是常数，次序不影响结果
	int aOrderMain = 0, aOrderDrum = 0;
	int aDrumsJumpOrder = -1;
	// [1051] 原版 45B4BB movzx edi,[esi+32h] / 45B4CC shr eax,10h 在分支之前算好两个高位字，之后按有号 int 处理
	//        （45B4D4 cdq / and edx,7Fh / sar 7 有号除法、45B4FF jle 有号比较）：高位字先存 int 区域变数
	int aRowMain = HIWORD(aPackedOrderMain);
	int aRowDrum = HIWORD(mQueuedDrumTrackPackedOrder);
	if (aBurstScheme == 1)
	{
		aOrderMain = aRowMain / 128;
		aOrderDrum = aRowDrum / 128;
	}
	else if (aBurstScheme == 2)
	{
		aOrderMain = LOWORD(aPackedOrderMain);
		aOrderDrum = LOWORD(mQueuedDrumTrackPackedOrder);
		if (aRowMain > 252)
			aOrderMain++;
		if (aRowDrum > 252)
			aOrderDrum++;
	}

	// [1051] 原为 switch；原版的 Music::UpdateMusicBurst（45B260）里没有跳转表也没有 sub 连环，是照源码顺序逐个比较的 if 链
	if (mMusicDrumsState == MusicDrumsState::MUSIC_DRUMS_ON_QUEUED)
	{
		if (aOrderMain != aOrderDrum)
		{
			aDrumsVolume = 1.0f;
			mMusicDrumsState = MusicDrumsState::MUSIC_DRUMS_ON;
			if (aBurstScheme == 2)
				aDrumsJumpOrder = (aOrderMain % 2 == 0) ? 76 : 77;
		}
	}
	else if (mMusicDrumsState == MusicDrumsState::MUSIC_DRUMS_ON)
	{
		aDrumsVolume = 1.0f;
	}
	else if (mMusicDrumsState == MusicDrumsState::MUSIC_DRUMS_OFF_QUEUED)
	{
		aDrumsVolume = 1.0f;
		if (aOrderMain != aOrderDrum && aBurstScheme == 1)
		{
			mMusicDrumsState = MusicDrumsState::MUSIC_DRUMS_FADING;
			mDrumsStateCounter = DRUMS_FADE_OUT_TIME;
		}
	}
	else if (mMusicDrumsState == MusicDrumsState::MUSIC_DRUMS_FADING)
	{
		if (aBurstScheme == 2)
			aDrumsVolume = TodAnimateCurveFloat(800, 0, mDrumsStateCounter, 1.0f, 0.0f, TodCurves::CURVE_LINEAR);
		else
			aDrumsVolume = TodAnimateCurveFloat(DRUMS_FADE_OUT_TIME, 0, mDrumsStateCounter, 1.0f, 0.0f, TodCurves::CURVE_LINEAR);
		if (mDrumsStateCounter == 0)
			mMusicDrumsState = MusicDrumsState::MUSIC_DRUMS_OFF;
	}

	if (aBurstScheme == 1)
	{
		mMusicInterface->SetSongVolume(mCurMusicFileHihats, aFadeTrackVolume);
		mMusicInterface->SetSongVolume(mCurMusicFileDrums, aDrumsVolume);
	}
	else if (aBurstScheme == 2)
	{
		mMusicInterface->SetSongVolume(mCurMusicFileMain, aMainTrackVolume);
		mMusicInterface->SetSongVolume(mCurMusicFileDrums, aDrumsVolume);
		if (aDrumsJumpOrder != -1)
		{
			// 原为 gBass->BASS_ChannelSetPosition(GetBassMusicHandle(mCurMusicFileDrums), …) 一句。原版 45B642 先 call GetBassMusicHandle，
			//        之后才 45B647 mov edx,[gBass] / movzx ecx,bx / push 0 / … / push eax；测试版 4577D8 的呼叫记在第 931 行、
			//        引数与 BASS_ChannelSetPosition 记在第 932 行：句柄先存进区域变数（同上面 MusicTitleScreenInit 那一处；取值函数，次序不影响结果）
			HMUSIC aHMusic = GetBassMusicHandle(mCurMusicFileDrums);
			gBass->BASS_ChannelSetPosition(aHMusic, LOWORD(aDrumsJumpOrder) | 0x80000000);
		}
	}
}





















































































//0x45B670
void Music::MusicUpdate()
{
	if (mFadeOutCounter > 0)
	{
		mFadeOutCounter--;
		if (mFadeOutCounter == 0)
		{
			StopAllMusic();
		}
		else
		{
			float aFadeLevel = TodAnimateCurveFloat(mFadeOutDuration, 0, mFadeOutCounter, 1.0f, 0.0f, TodCurves::CURVE_LINEAR);
			mMusicInterface->SetSongVolume(mCurMusicFileMain, aFadeLevel);
		}
	}

	if (mApp->mBoard != NULL && mApp->mBoard->mPaused)
		return;



	UpdateMusicBurst();

	MusicResync();
}

void Music::MakeSureMusicIsPlaying(MusicTune theMusicTune)  //0x45B750
{
	if (mCurMusicTune == theMusicTune)
		return;



	StopAllMusic();

	PlayMusic(theMusicTune, -1, -1);
}

void Music::StartGameMusic()  //0x45B770
{
	TOD_ASSERT(mApp->mBoard);

	if (mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_ZEN_GARDEN || mApp->mGameMode == GameMode::GAMEMODE_TREE_OF_WISDOM)
		MakeSureMusicIsPlaying(MusicTune::MUSIC_TUNE_ZEN_GARDEN);
	else if (mApp->IsFinalBossLevel())
		MakeSureMusicIsPlaying(MusicTune::MUSIC_TUNE_FINAL_BOSS_BRAINIAC_MANIAC);
	else if (mApp->IsWallnutBowlingLevel() || mApp->IsWhackAZombieLevel() || mApp->IsLittleTroubleLevel() || mApp->IsBungeeBlitzLevel() ||
		mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_SPEED)
		MakeSureMusicIsPlaying(MusicTune::MUSIC_TUNE_MINIGAME_LOONBOON);
	else if ((mApp->IsAdventureMode() && (mApp->mPlayerInfo->mLevel == 10 || mApp->mPlayerInfo->mLevel == 20 || mApp->mPlayerInfo->mLevel == 30)) ||
		mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_COLUMN)
		MakeSureMusicIsPlaying(MusicTune::MUSIC_TUNE_CONVEYER);
	else if (mApp->IsStormyNightLevel())
		StopAllMusic();
	else if (mApp->IsScaryPotterLevel() || mApp->IsIZombieLevel())
		MakeSureMusicIsPlaying(MusicTune::MUSIC_TUNE_PUZZLE_CEREBRAWL);
	else if (mApp->mBoard->mBackground == BackgroundType::BACKGROUND_4_FOG)  // [1051] 原为 mApp->mBoard->StageHasFog()
		MakeSureMusicIsPlaying(MusicTune::MUSIC_TUNE_FOG_RIGORMORMIST);
	else if (mApp->mBoard->StageIsNight())
		MakeSureMusicIsPlaying(MusicTune::MUSIC_TUNE_NIGHT_MOONGRAINS);
	else if (mApp->mBoard->StageHas6Rows())
		MakeSureMusicIsPlaying(MusicTune::MUSIC_TUNE_POOL_WATERYGRAVES);
	else if (mApp->mBoard->StageHasRoof())
		MakeSureMusicIsPlaying(MusicTune::MUSIC_TUNE_ROOF_GRAZETHEROOF);
	else
		MakeSureMusicIsPlaying(MusicTune::MUSIC_TUNE_DAY_GRASSWALK);
}











































































//0x45B930
void Music::GameMusicPause(bool thePause)
{
	if (thePause)
	{
		if (!mPaused && mCurMusicTune != MusicTune::MUSIC_TUNE_NONE)
		{
			BassMusicInterface* aBass = (BassMusicInterface*)mApp->mMusicInterface;  // [1051] 原为 (BassMusicInterface*)mMusicInterface。原版 45B95C mov ecx,[edi] / mov esi,[ecx+374h]：mApp->mMusicInterface（同本文件其余几处）
			BassMusicMap::iterator anItr = aBass->mMusicMap.find(mCurMusicFileMain);
			TOD_ASSERT(anItr != aBass->mMusicMap.end());
			BassMusicInfo* aMusicInfo = &anItr->second;
			
			if (aMusicInfo->mHStream)
			{
				mPauseOffset = gBass->BASS_ChannelGetPosition(aMusicInfo->mHStream);
				mMusicInterface->StopMusic(mCurMusicFileMain);
			}
			else
			{
				int aOrderMain = GetMusicOrder(mCurMusicFileMain);
				mPauseOffset = MAKELONG(LOWORD(aOrderMain), HIWORD(aOrderMain) / MUSIC_ROW_FACTOR);

				mMusicInterface->StopMusic(mCurMusicFileMain);



				if (mCurMusicTune == MusicTune::MUSIC_TUNE_DAY_GRASSWALK || mCurMusicTune == MusicTune::MUSIC_TUNE_POOL_WATERYGRAVES ||
					mCurMusicTune == MusicTune::MUSIC_TUNE_FOG_RIGORMORMIST || mCurMusicTune == MusicTune::MUSIC_TUNE_ROOF_GRAZETHEROOF)
				{
					mMusicInterface->StopMusic(mCurMusicFileDrums);
					mMusicInterface->StopMusic(mCurMusicFileHihats);
				}
				else if (mCurMusicTune == MusicTune::MUSIC_TUNE_NIGHT_MOONGRAINS)
				{
					int aOrderDrum = GetMusicOrder(mCurMusicFileDrums);
					mPauseOffsetDrums = MAKELONG(LOWORD(aOrderDrum), HIWORD(aOrderDrum) / MUSIC_ROW_FACTOR);
					mMusicInterface->StopMusic(mCurMusicFileDrums);
				}
			}

			mPaused = true;
		}
	} else if (mPaused)  // 测试版 4581E0 的行号表：else if 在第 1127 行（+173h），PlayMusic 在第 1131 行（+181h）；} 和 else if 写在同一行是选的
	{
		if (mCurMusicTune != MusicTune::MUSIC_TUNE_NONE)
		{
			PlayMusic(mCurMusicTune, mPauseOffset, mPauseOffsetDrums);
		}

		mPaused = false;
	}
}

void Music::FadeOut(int aFadeOutDuration)  // 名字照测试版 PDB：theFadeOutDuration→aFadeOutDuration
{ 
	if (mCurMusicTune != MusicTune::MUSIC_TUNE_NONE)
	{
		mFadeOutCounter = aFadeOutDuration;
		mFadeOutDuration = aFadeOutDuration;
	}
}

unsigned long Music::GetMusicOrder(MusicFile theMusicFile)
{
	TOD_ASSERT(theMusicFile != MUSIC_FILE_NONE);  // 断言原文照测试版 456F90
	BassMusicInterface* aMusicInterface = (BassMusicInterface*)mApp->mMusicInterface;  // 说明见档尾（Music::GetMusicOrder）
	return aMusicInterface->GetMusicOrder((int)theMusicFile);
}

// ======== 档尾的说明 ========
// 正文的行大多照测试版的行号表排，有些地方没有空行可放说明：那些说明写在这里，按函数分段，
// 正文原处的行尾有记号。
//
// ---- Music::GetMusicOrder ----
// [1051] 原为一句 return ((BassMusicInterface*)mApp->mMusicInterface)->GetMusicOrder((int)theMusicFile);。原版每个内联处都先算完对象指针、参数最后才 push
// （GameMusicPause 45B9C3 mov ecx,[edi+0Ch] / mov eax,[edi] / mov eax,[eax+374h] / push ecx；一句写完时参数先求值、先 push）：对象指针先存局部变量
