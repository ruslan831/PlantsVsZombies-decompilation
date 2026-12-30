#include "Precompile.h"   
#include "Definition.h"
#include "TodParticle.h"
#include "EffectSystem.h"
#include "../GameConstants.h"
#include "../SexyAppFramework/Graphics.h"
#include "../SexyAppFramework/D3DInterface.h"
#include "../SexyAppFramework/SexyAppBase.h"  // 上游经由 TodCommon.h → ResourceManager.h 引入（测试版 TodParticle.obj 列出 sexyappbase.h）；位置是推测的

int gParticleDefCount = 0;                      // [0x6A9F08]  上游这四个没写初值；这里写零初值（值相同）：1051 的 6A9F08～14 在写了零初值的区段，紧接 TodFoley 的两个（6A9F00、04）之后、TodStringFile（6A9F18、1C）之前；测试版 72A7E8～F4（TodParticle.obj，照定义次序，紧接 TodFoley 之后）
TodParticleDefinition* gParticleDefArray = NULL;   // [0x6A9F0C]
int gParticleParamArraySize = 0;				// [0x6A9F10]
ParticleParams* gParticleParamArray = NULL;		// [0x6A9F14]

// 成段的空行让断言落在测试版的行号上：TOD_ASSERT 把 __LINE__ 推进 TodAssertFailed 的参数，行号是测试版机器码的一部分。其余的句子大多也是；没有对上的是三个 …Constructor、RenderParticle、TodParticleLoadADef、TodParticleLoadDefinitions（起始行）、UpdateParticleField（第 717 行），以及机器码不同的 SpawnParticle 等六个函数的一部分句子。增删空行不影响 1051。




























// 上游没有这个建构函数。
//        证据＝测试版 PDB：TodParticle.obj 的符号串第一个就是 TodParticleDefinition::TodParticleDefinition（510480），行号 50～53：
//        50 是 {（mov eax,ecx）、51 写 [eax]（mEmitterDefs）、52 写 [eax+4]（mEmitterDefCount）、53 是 }＝两句各占一行，是函数体里的赋值，
//        和 ReanimatorDefinition 的写法相同（产生的指令和初始化列表一样）。它是这个档的第一个函数（下一个 ParticleFieldConstructor 在 111 行）；
//        在下面这些表的前面还是后面，测试版看不出来（资料没有行号），放在四个全局变量之后是选的
TodParticleDefinition::TodParticleDefinition()
{
	mEmitterDefs = NULL;
	mEmitterDefCount = 0;
}
DefSymbol gParticleTypeSymbols[] = {  //0x69E200  // 以下 9 个粒子定义表上游写在 Definition.cpp：测试版 map 在 TodParticle.obj（6A9CB8～6AA148）；1051 在 69E200～69E69B，位于 Trail 与 TodCommon 的资料之间；次序照 1051 的位址（与测试版相同）
	{  1, "Friction" },             {  2, "Acceleration" },     {  3, "Attractor" },        {  4, "MaxVelocity" },      {  5, "Velocity" },
	{  6, "Position" },             {  7, "SystemPosition" },   {  8, "GroundConstraint" }, {  9, "Shake" },            { 10, "Circle" },
	{ 11, "Away" },                 { -1, NULL }
};
DefSymbol gEmitterTypeSymbols[] = {  //0x69E260
	{  0, "Circle" },               {  1, "Box" },              {  2, "BoxPath" },          {  3, "CirclePath" },       {  4, "CircleEvenSpacing" },
	{ -1, NULL }
};
DefSymbol gParticleFlagSymbols[] = {  //0x69E290
	{  0, "RandomLaunchSpin" },     {  1, "AlignLaunchSpin" },  {  2, "AlignToPixel" },     {  4, "ParticleLoops" },    {  3, "SystemLoops" },
	{  5, "ParticlesDontFollow" },  {  6, "RandomStartTime" },  {  7, "DieIfOverloaded" },  {  8, "Additive" },         {  9, "FullScreen" },
	{ 10, "SoftwareOnly" },         { 11, "HardwareOnly" },     { -1, NULL }
};
DefField gParticleFieldDefFields[] = {  //0x69E2F8
	{ "FieldType",          0x0,        DefFieldType::DT_ENUM,          gParticleTypeSymbols },
	{ "x",                  0x4,        DefFieldType::DT_TRACK_FLOAT,   NULL },
	{ "y",                  0xC,        DefFieldType::DT_TRACK_FLOAT,   NULL },
	{ "",                   0x0,        DefFieldType::DT_INVALID,       NULL },
};
DefMap gParticleFieldDefMap = { gParticleFieldDefFields, sizeof(ParticleField), ParticleFieldConstructor };  //0x69E338
extern DefField gEmitterDefFields[];
DefMap gEmitterDefMap = { gEmitterDefFields, sizeof(TodEmitterDefinition), TodEmitterDefinitionConstructor };  //0x69E344
DefField gEmitterDefFields[] = {  //0x69E350
	{ "Image",              0x0,        DefFieldType::DT_IMAGE,         NULL },
	{ "ImageRow",           0x8,        DefFieldType::DT_INT,           NULL },
	{ "ImageCol",           0x4,        DefFieldType::DT_INT,           NULL },
	{ "ImageFrames",        0xC,        DefFieldType::DT_INT,           NULL },
	{ "Animated",           0x10,       DefFieldType::DT_INT,           NULL },
	{ "ParticleFlags",      0x14,       DefFieldType::DT_FLAGS,         gParticleFlagSymbols },
	{ "EmitterType",        0x18,       DefFieldType::DT_ENUM,          gEmitterTypeSymbols },
	{ "Name",               0x1C,       DefFieldType::DT_STRING,        NULL },
	{ "SystemDuration",     0x24,       DefFieldType::DT_TRACK_FLOAT,   NULL },
	{ "OnDuration",         0x20,       DefFieldType::DT_STRING,        NULL },
	{ "CrossFadeDuration",  0x2C,       DefFieldType::DT_TRACK_FLOAT,   NULL },
	{ "SpawnRate",          0x34,       DefFieldType::DT_TRACK_FLOAT,   NULL },
	{ "SpawnMinActive",     0x3C,       DefFieldType::DT_TRACK_FLOAT,   NULL },
	{ "SpawnMaxActive",     0x44,       DefFieldType::DT_TRACK_FLOAT,   NULL },
	{ "SpawnMaxLaunched",   0x4C,       DefFieldType::DT_TRACK_FLOAT,   NULL },
	{ "EmitterRadius",      0x54,       DefFieldType::DT_TRACK_FLOAT,   NULL },
	{ "EmitterOffsetX",     0x5C,       DefFieldType::DT_TRACK_FLOAT,   NULL },
	{ "EmitterOffsetY",     0x64,       DefFieldType::DT_TRACK_FLOAT,   NULL },
	{ "EmitterBoxX",        0x6C,       DefFieldType::DT_TRACK_FLOAT,   NULL },
	{ "EmitterBoxY",        0x74,       DefFieldType::DT_TRACK_FLOAT,   NULL },
	{ "EmitterPath",        0x8C,       DefFieldType::DT_TRACK_FLOAT,   NULL },
	{ "EmitterSkewX",       0x7C,       DefFieldType::DT_TRACK_FLOAT,   NULL },
	{ "EmitterSkewY",       0x84,       DefFieldType::DT_TRACK_FLOAT,   NULL },
	{ "ParticleDuration",   0x94,       DefFieldType::DT_TRACK_FLOAT,   NULL },
	{ "SystemRed",          0xAC,       DefFieldType::DT_TRACK_FLOAT,   NULL },
	{ "SystemGreen",        0xB4,       DefFieldType::DT_TRACK_FLOAT,   NULL },
	{ "SystemBlue",         0xBC,       DefFieldType::DT_TRACK_FLOAT,   NULL },
	{ "SystemAlpha",        0xC4,       DefFieldType::DT_TRACK_FLOAT,   NULL },
	{ "SystemBrightness",   0xCC,       DefFieldType::DT_TRACK_FLOAT,   NULL },
	{ "LaunchSpeed",        0x9C,       DefFieldType::DT_TRACK_FLOAT,   NULL },
	{ "LaunchAngle",        0xA4,       DefFieldType::DT_TRACK_FLOAT,   NULL },
	{ "Field",              0xD4,       DefFieldType::DT_ARRAY,         &gParticleFieldDefMap },
	{ "SystemField",        0xDC,       DefFieldType::DT_ARRAY,         &gParticleFieldDefMap },
	{ "ParticleRed",        0xE4,       DefFieldType::DT_TRACK_FLOAT,   NULL },
	{ "ParticleGreen",      0xEC,       DefFieldType::DT_TRACK_FLOAT,   NULL },
	{ "ParticleBlue",       0xF4,       DefFieldType::DT_TRACK_FLOAT,   NULL },
	{ "ParticleAlpha",      0xFC,       DefFieldType::DT_TRACK_FLOAT,   NULL },
	{ "ParticleBrightness", 0x104,      DefFieldType::DT_TRACK_FLOAT,   NULL },
	{ "ParticleSpinAngle",  0x10C,      DefFieldType::DT_TRACK_FLOAT,   NULL },
	{ "ParticleSpinSpeed",  0x114,      DefFieldType::DT_TRACK_FLOAT,   NULL },
	{ "ParticleScale",      0x11C,      DefFieldType::DT_TRACK_FLOAT,   NULL },
	{ "ParticleStretch",    0x124,      DefFieldType::DT_TRACK_FLOAT,   NULL },
	{ "CollisionReflect",   0x12C,      DefFieldType::DT_TRACK_FLOAT,   NULL },
	{ "CollisionSpin",      0x134,      DefFieldType::DT_TRACK_FLOAT,   NULL },
	{ "ClipTop",            0x13C,      DefFieldType::DT_TRACK_FLOAT,   NULL },
	{ "ClipBottom",         0x144,      DefFieldType::DT_TRACK_FLOAT,   NULL },
	{ "ClipLeft",           0x14C,      DefFieldType::DT_TRACK_FLOAT,   NULL },
	{ "ClipRight",          0x154,      DefFieldType::DT_TRACK_FLOAT,   NULL },
	{ "AnimationRate",      0x15C,      DefFieldType::DT_TRACK_FLOAT,   NULL },
	{ "",                   0x0,        DefFieldType::DT_INVALID,       NULL },
};
DefField gParticleDefFields[] = {  //0x69E670
	{ "Emitter",            0x0,        DefFieldType::DT_ARRAY,         &gEmitterDefMap },
	{ "",                   0x0,        DefFieldType::DT_INVALID,       NULL }
};
DefMap gParticleDefMap = { gParticleDefFields, sizeof(TodParticleDefinition), TodParticleDefinitionConstructor };  //0x69E690
void* ParticleFieldConstructor(void* thePointer)  //0x5155A0  // 以下 3 个建构函数上游写在 Definition.cpp：测试版在 TodParticle.obj（510490～510510）；1051 的 5155A0～515620 是 TodParticle 范围的开头（前一个是 TodFoley 的 515560）
{
	if (thePointer)
	{
		memset(&((ParticleField*)thePointer)->mX, 0, sizeof(FloatParameterTrack));  // 说明见档尾（ParticleFieldConstructor）
		memset(&((ParticleField*)thePointer)->mY, 0, sizeof(FloatParameterTrack));
		((ParticleField*)thePointer)->mFieldType = ParticleFieldType::FIELD_INVALID;
		return thePointer;
	}
	return NULL;  // [1051] 空指针那一支自己 xor eax,eax（5155B9）。测试版 510490 的两支都记在第 112 行，PDB 的 ParticleField（0x1FD6）有建构函数：原文可能是一句 return new (thePointer) ParticleField();
}

















//0x5155C0
void* TodEmitterDefinitionConstructor(void* thePointer)
{
	if (thePointer)
	{
		memset(thePointer, NULL, sizeof(TodEmitterDefinition));
		((TodEmitterDefinition*)thePointer)->mImageFrames = 1;
		((TodEmitterDefinition*)thePointer)->mEmitterType = EmitterType::EMITTER_BOX;
		((TodEmitterDefinition*)thePointer)->mName = "";
		((TodEmitterDefinition*)thePointer)->mOnDuration = "";
		((TodEmitterDefinition*)thePointer)->mImageRow = 0;
		((TodEmitterDefinition*)thePointer)->mImageCol = 0;
		((TodEmitterDefinition*)thePointer)->mAnimated = 0;
		((TodEmitterDefinition*)thePointer)->mImage = NULL;
		return thePointer;
	}
	return NULL;  // [1051] 空指针那一支自己 xor eax,eax（51560E）。测试版只有第 177～179 行，PDB 的 TodEmitterDefinition（0x1FDD）有建构函数：原文可能是一句 return new (thePointer) TodEmitterDefinition();
}



//0x515620
void* TodParticleDefinitionConstructor(void* thePointer)
{
	if (thePointer)
	{
		((TodParticleDefinition*)thePointer)->mEmitterDefs = NULL;
		((TodParticleDefinition*)thePointer)->mEmitterDefCount = 0;
		return thePointer;
		}
		return NULL;
}


//0x515640 : (ecx = *theParticleFileName, *theParticleDef)  //esp -= 4
bool TodParticleLoadADef(TodParticleDefinition* theParticleDef, const char* theParticleFileName)
{
	TodHesitationBracket aHesitation(_S("Load Particle '%s'"), theParticleFileName);  // [1051] 原为 "Load Particle %s"。[1051] 具名的局部变量而不是暂时对象：原版 0x51567C mov dword ptr [esp+554h],edi 在构造之后登记异常状态并保持到函数结束

	if (!DefinitionLoadXML(theParticleFileName, &gParticleDefMap, theParticleDef))
	{
		char aBuf[1024];  // [1051] 原为 512。原版 515655 sub esp,53Ch（写 512 时是 33Ch），缓冲区位置相同（515700 lea edx,[esp+148h]），所以大 200h 的是这个缓冲区（推测）
		sprintf(aBuf, _S("Failed to load particle '%s'"), theParticleFileName);
		TodErrorMessageBox(aBuf, _S("Error"));
		return false;
	}

	for (int i = 0; i < theParticleDef->mEmitterDefCount; i++)
	{
		TodEmitterDefinition& aDef = theParticleDef->mEmitterDefs[i];


		FloatTrackSetDefault(aDef.mSystemDuration, 0.0f);


		FloatTrackSetDefault(aDef.mSpawnRate, 0.0f);
		FloatTrackSetDefault(aDef.mSpawnMinActive, -1.0f);
		FloatTrackSetDefault(aDef.mSpawnMaxActive, -1.0f);
		FloatTrackSetDefault(aDef.mSpawnMaxLaunched, -1.0f);
		FloatTrackSetDefault(aDef.mEmitterRadius, 0.0f);
		FloatTrackSetDefault(aDef.mEmitterOffsetX, 0.0f);
		FloatTrackSetDefault(aDef.mEmitterOffsetY, 0.0f);
		FloatTrackSetDefault(aDef.mEmitterBoxX, 0.0f);
		FloatTrackSetDefault(aDef.mEmitterBoxY, 0.0f);
		FloatTrackSetDefault(aDef.mEmitterSkewX, 0.0f);
		FloatTrackSetDefault(aDef.mEmitterSkewY, 0.0f);
		FloatTrackSetDefault(aDef.mParticleDuration, 100.0f);
		FloatTrackSetDefault(aDef.mLaunchSpeed, 0.0f);
		FloatTrackSetDefault(aDef.mSystemRed, 1.0f);
		FloatTrackSetDefault(aDef.mSystemGreen, 1.0f);
		FloatTrackSetDefault(aDef.mSystemBlue, 1.0f);
		FloatTrackSetDefault(aDef.mSystemAlpha, 1.0f);
		FloatTrackSetDefault(aDef.mSystemBrightness, 1.0f);
		FloatTrackSetDefault(aDef.mLaunchAngle, 0.0f);
		FloatTrackSetDefault(aDef.mCrossFadeDuration, 0.0f);

		FloatTrackSetDefault(aDef.mParticleRed, 1.0f);
		FloatTrackSetDefault(aDef.mParticleGreen, 1.0f);
		FloatTrackSetDefault(aDef.mParticleBlue, 1.0f);
		FloatTrackSetDefault(aDef.mParticleAlpha, 1.0f);
		FloatTrackSetDefault(aDef.mParticleBrightness, 1.0f);
		FloatTrackSetDefault(aDef.mParticleSpinAngle, 0.0f);
		FloatTrackSetDefault(aDef.mParticleSpinSpeed, 0.0f);
		FloatTrackSetDefault(aDef.mParticleScale, 1.0f);
		FloatTrackSetDefault(aDef.mParticleStretch, 1.0f);
		FloatTrackSetDefault(aDef.mCollisionReflect, 0.0f);
		FloatTrackSetDefault(aDef.mCollisionSpin, 0.0f);
		FloatTrackSetDefault(aDef.mClipTop, 0.0f);
		FloatTrackSetDefault(aDef.mClipBottom, 0.0f);
		FloatTrackSetDefault(aDef.mClipLeft, 0.0f);
		FloatTrackSetDefault(aDef.mClipRight, 0.0f);
		FloatTrackSetDefault(aDef.mAnimationRate, 0.0f);
		if (aDef.mImage)
			((MemoryImage*)aDef.mImage)->mD3DFlags |= D3DImageFlags::D3DImageFlag_MinimizeNumSubdivisions;
	}
	return true;
}










void TodParticleLoadDefinitions(ParticleParams* theParticleParamArray, int theParticleParamArraySize)  //0x515CE0  // 名字照测试版 PDB：aHesitiation→aHesitation
{
	TodHesitationBracket aHesitation("TodParticleLoadDefinitions");
	TOD_ASSERT(!gParticleParamArray && !gParticleDefArray);
	gParticleParamArraySize = theParticleParamArraySize;

	gParticleParamArray = theParticleParamArray;
	gParticleDefCount = theParticleParamArraySize;

	gParticleDefArray = new TodParticleDefinition[theParticleParamArraySize];

	for (int i = 0; i < gParticleParamArraySize; i++)
	{
		ParticleParams* aParticleParams = &theParticleParamArray[i];  // [1051] 原为 gParticleParamArray[i]。原版 515D97／515DAE 直接读 [8*esi+6A0FF4h]（参数的常数被传进来），用的是参数  // 原为 ParticleParams& aParticleParams = …;（测试版 514020 的断言原文是 aParticleParams->…：指标）


		TOD_ASSERT(aParticleParams->mParticleEffect == i);  // 断言原文照测试版 514020
		// [1051] 原为直接传 &gParticleDefArray[i]。原版 515D97 先读档名（ecx）、515D9E 才算定义的位址：定义的指标先存区域变量
		TodParticleDefinition* aParticleDef = &gParticleDefArray[i];
		if (!TodParticleLoadADef(aParticleDef, aParticleParams->mParticleFileName))
		{
			char aBuf[1024];  // [1051] 原为 char aBuf[512];。原版的堆叠框架比写 512 时大 200h（515CF5 sub esp,510h），缓冲区的位址相同（[esp+118h]），推测是 1024
			sprintf(aBuf, "Failed to load particle '%s'", aParticleParams->mParticleFileName);
			TodErrorMessageBox(aBuf, "Error");
		}

		// [1051] 【会改变行为】原为 mNumLoadingThreadTasks += 6;（[+508h]）。原版 515DFB add dword ptr [eax+50Ch],6，是 mCompletedLoadingThreadTasks
		gSexyAppBase->mCompletedLoadingThreadTasks += 6;
	}
}

void TodParticleFreeDefinitions()  //0x515E30
{
	for (int i = 0; i < gParticleDefCount; i++)
	{
		DefinitionFreeMap(&gParticleDefMap, &gParticleDefArray[i]);
	}

	delete[] gParticleDefArray;

	gParticleDefArray = NULL;
	gParticleDefCount = 0;
	gParticleParamArray = NULL;
	gParticleParamArraySize = 0;
}

TodParticleSystem::TodParticleSystem()
{
	// [1051] 建构式不设 mEffectType（518BFB～518C16；测试版 512A45～512A60 相同）
	mParticleDef = NULL;
	mParticleHolder = NULL;
	mDead = false;
	mDontUpdate = false;
	mIsAttachment = false;
	mRenderOrder = 0;
}

TodParticleSystem::~TodParticleSystem()
{
	ParticleSystemDie();
}  // [1051] 原为再写一次 mEmitterList.RemoveAll();。原版内联处（EffectSystem::ProcessDeleteQueue 4456C9～4456F3、DataArrayFreeAll 44691A～446946）在 ParticleSystemDie 之后只有一段释放链表的循环（来自成员的 ~TodList）。结果相同

void TodParticleSystem::TodParticleInitializeFromDef(float theX, float theY, int theRenderOrder, TodParticleDefinition* theDefinition, ParticleEffect theEffectType)  //0x515E90 : (edx = theEffectType, *theDefinition, ecx = theRenderOrder, theY, theX, *this)
{
	TOD_ASSERT(mParticleHolder);
	// [1051] 原为 SetAllocator、mParticleDef、mEffectType、mRenderOrder 的次序。原版 515E93 先载入 theDefinition，515E9D 才存 mRenderOrder；依据见档尾
	mParticleDef = theDefinition;  // 说明见档尾（TodParticleSystem::TodParticleInitializeFromDef）
	mRenderOrder = theRenderOrder;
	mEffectType = theEffectType;
	mEmitterList.SetAllocator(&mParticleHolder->mEmitterListNodeAllocator);

	for (int i = 0; i < theDefinition->mEmitterDefCount; i++)
	{
		TodEmitterDefinition& aDef = theDefinition->mEmitterDefs[i];

		if (FloatTrackIsSet(aDef.mCrossFadeDuration))
			continue;





		if (TestBit(aDef.mParticleFlags, (int)ParticleFlags::PARTICLE_DIE_IF_OVERLOADED) && mParticleHolder->IsOverLoaded())
		{
			ParticleSystemDie();
			break;
		}

		TodParticleEmitter* aEmitter = mParticleHolder->mEmitters.DataArrayAlloc();
		aEmitter->TodEmitterInitialize(theX, theY, this, &aDef);
		ParticleEmitterID aEmitterID = (ParticleEmitterID)mParticleHolder->mEmitters.DataArrayGetID(aEmitter);
		mEmitterList.AddTail(aEmitterID);
	}
}

void TodParticleEmitter::TodEmitterInitialize(float theX, float theY, TodParticleSystem* theSystem, TodEmitterDefinition* theEmitterDef)  //0x515F70 : (*theEmitterDef, *theSystem, theY, theX, ecx = *this)
{
	// 上游的次序是 …TimeValue、LastTimeValue、mSystemAge、mDead、White、Center.x／y、mFrameOverride、mParticleSystem、mScaleOverride、…、mEmitterDef。
	//        测试版 514230：366～372 七句（368 mSystemAge 的 or eax,-1、370／371 两个 -1.0f），373～379 没有程式、380／381 Center、382 fld1（mScaleOverride）、
	//        383 SetAllocator。原版 515FCD mov eax,[ebp+14h]（theEmitterDef）在 fld1 之前
	mSpawnAccum = 0.0f;
	mParticlesSpawned = 0;
	mSystemAge = -1;
	mDead = false;
	mSystemTimeValue = -1.0f;
	mSystemLastTimeValue = -1.0f;
	mColorOverride = Sexy::Color::White;
	mFrameOverride = -1;
	mParticleSystem = theSystem;
	mExtraAdditiveDrawOverride = false;
	mImageOverride = NULL;
	mSystemDuration = 0;
	// 写在 mParticleSystem = theSystem; 之前时和 1051 不同（对照建置）：原版 515FE4 mov [esi],eax（mEmitterDef）在 mExtraAdditiveDrawOverride、mImageOverride、
	//        mSystemDuration 的存入（515FDB～515FE1）之后，所以写在这里。测试版 514230 相反
	//        （51428B 存 mEmitterDef，在 mParticleSystem 的 51428D～514294 之前）；两版不一致时照 1051
	mEmitterDef = theEmitterDef;

	mSystemCenter.x = theX;
	mSystemCenter.y = theY;
	mScaleOverride = 1.0f;
	mParticleList.SetAllocator(&theSystem->mParticleHolder->mParticleListNodeAllocator);  // [1051] 原为 mEmitterListNodeAllocator

	if (FloatTrackIsSet(mEmitterDef->mSystemDuration))
	{
		// [1051] 原为把 Sexy::Rand(1.0f) 直接当引数。原版 516003 call 5AF410 之后 51600A fstp [esp+10h] /
		// 51600E fld [esp+10h]（先存进 float 区域变数再载入），之后才 push 0.0f
		float aRand = Sexy::Rand(1.0f);
		mSystemDuration = FloatTrackEvaluate(mEmitterDef->mSystemDuration, 0.0f, aRand);
	}
	else
		mSystemDuration = FloatTrackEvaluate(mEmitterDef->mParticleDuration, 0.0f, 1.0f);
	mSystemDuration = max(1, mSystemDuration);

	for (int i = 0; i < mEmitterDef->mSystemFieldCount; i++)
	{
		mSystemFieldInterp[i][0] = Sexy::Rand(1.0f);
		mSystemFieldInterp[i][1] = Sexy::Rand(1.0f);
	}
	for (int j = 0; j < 10; j++)
		mTrackInterp[j] = Sexy::Rand(1.0f);

	Update();
}


void TodParticleSystem::ParticleSystemDie()  //0x5160C0
{
	for (void* anItr = mEmitterList.mHead; anItr != NULL; )  // 原为 for (TodListNode<…>* aNode = ….mHead; aNode != nullptr; aNode = aNode->mNext)（本档 16 处都是）。测试版的介面是 void* 迭代器，见 TodList.h 档尾
	{
		ParticleEmitterID aEmitterID = mEmitterList.GetNextIter(anItr);
		TodParticleEmitter* aEmitter = mParticleHolder->mEmitters.DataArrayGet((unsigned int)aEmitterID);
		aEmitter->DeleteAll();
		mParticleHolder->mEmitters.DataArrayFree(aEmitter);
	}
	mEmitterList.RemoveAll();

	mDead = true;
}

//0x516160
TodParticle* TodParticleEmitter::SpawnParticle(int theIndex, int theSpawnCount)
{
	// 原为 DataArray<TodParticle>& aDataArray = mParticleSystem->mParticleHolder->mParticles; 再经由它比较、配置、取 ID。测试版 513180 第 430 行 [ecx+48h]／[ecx+40h] 直接比较、第 437 行 add ecx,38h、第 602 行重读 [esi+4]／[edx+8]；原版 516171～51617A 同（516187 才 mov esi,ecx / add esi,38h）
	if (mParticleSystem->mParticleHolder->mParticles.mSize == mParticleSystem->mParticleHolder->mParticles.mMaxSize)
	{
		TodTraceWithoutSpamming("Too many particles '%s'\n", mEmitterDef->mName);
		return NULL;
	}

	register TodParticle* aParticle = mParticleSystem->mParticleHolder->mParticles.DataArrayAlloc();
	TOD_ASSERT(mEmitterDef->mParticleFieldCount <= MAX_PARTICLE_FIELDS);
	for (int i = 0; i < mEmitterDef->mParticleFieldCount; i++)
	{
		aParticle->mParticleFieldInterp[i][0] = Sexy::Rand(1.0f);  // 初始化每个粒子场的横向插值
		aParticle->mParticleFieldInterp[i][1] = Sexy::Rand(1.0f);  // 初始化每个粒子场的纵向插值
	}
	for (int i = 0; i < (int)ParticleTracks::NUM_PARTICLE_TRACKS; i++)
		aParticle->mParticleInterp[i] = Sexy::Rand(1.0f);  // 初始化每条通道的插值

	float aParticleDurationInterp = Sexy::Rand(1.0f);
	float aLaunchSpeedInterp = Sexy::Rand(1.0f);
	float aEmitterOffsetXInterp = Sexy::Rand(1.0f);
	float aEmitterOffsetYInterp = Sexy::Rand(1.0f);
	aParticle->mParticleDuration = FloatTrackEvaluate(mEmitterDef->mParticleDuration, mSystemTimeValue, aParticleDurationInterp);
	aParticle->mParticleDuration = max(1, aParticle->mParticleDuration);  // 初始化粒子持续时间（至少为 1）
	aParticle->mParticleAge = 0;
	aParticle->mParticleEmitter = this;
	aParticle->mParticleTimeValue = -1.0f;
	aParticle->mParticleLastTimeValue = -1.0f;
	// 上游没有 else。测试版 513180 第 466 行 Rand、468 行 jmp、470 行再存一次 0（5132E5 mov [edi+8],ebp）；1051 516294 jmp / 516296 mov [esi+8],ecx 同：
	//        else 那一支再写一次 mParticleAge = 0（值本来就是 0，结果相同）
	if (TestBit(mEmitterDef->mParticleFlags, (int)ParticleFlags::PARTICLE_RANDOM_START_TIME))
	{
		aParticle->mParticleAge = Sexy::Rand(aParticle->mParticleDuration);  // 对于“随机初始时间”的粒子
	}
	else
	{
		aParticle->mParticleAge = 0;
	}

	float aLaunchSpeed = FloatTrackEvaluate(mEmitterDef->mLaunchSpeed, mSystemTimeValue, aLaunchSpeedInterp) * 0.01f;
	float aLaunchAngleInterp = Sexy::Rand(1.0f);

	float aLaunchAngle;
	if (mEmitterDef->mEmitterType == EmitterType::EMITTER_CIRCLE_PATH)
	{
		// 发射角度 = 根据路径定义计算的圆周上的基础角度 + 根据发射角度定义计算的额外偏移的角度
		// [1051] 原为 … * 2 * PI（fadd st,st 再乘 π）。原版 5162FD fmul qword [6794F0h]（折好的 2π）
		aLaunchAngle = FloatTrackEvaluate(mEmitterDef->mEmitterPath, mSystemTimeValue, mTrackInterp[ParticleSystemTracks::TRACK_EMITTER_PATH]) * (2 * PI);
		aLaunchAngle += DEG_TO_RAD(FloatTrackEvaluate(mEmitterDef->mLaunchAngle, mSystemTimeValue, aLaunchAngleInterp));  // 这一句和上游相同；DEG_TO_RAD 在这里是内联函数（TodCommon.h；上游是宏），乘积先舍入成 float 再相加：原版 51632E fstp [esp+30h] / fld [esp+30h] / 516336 fadd [esp+2Ch]（测试版 513378 第 480 行同）。会改变行为（只可能差 float 的最后一位）
	}
	else if (mEmitterDef->mEmitterType == EmitterType::EMITTER_CIRCLE_EVEN_SPACING)
		// 基础发射角度要使 theSpawnCount 个粒子平均布满圆周
		{ aLaunchAngle = 2 * PI * theIndex / theSpawnCount; aLaunchAngle += DEG_TO_RAD(FloatTrackEvaluate(mEmitterDef->mLaunchAngle, mSystemTimeValue, aLaunchAngleInterp)); }  // 原为一句 aLaunchAngle = 2 * PI * theIndex / theSpawnCount + DEG_TO_RAD(…);。拆成和上一支相同的两句：原版 516368 fstp / fld（乘积先舍入成 float）、51637C fstp [esp+30h] / 516380 fadd [esp+30h]（2π·i／n 也先舍入成 float 再相加）；测试版 5133B0～5133CA 都记在第 485 行、前面空出第 482～484 行。会改变行为（同上）
	else if (FloatTrackIsConstantZero(mEmitterDef->mLaunchAngle))
		// 未定义的轨道，发射角度直接取 [0, 2π] 的随机值
		aLaunchAngle = Sexy::Rand((float)(2 * PI));
	else
		// 其他情况下，根据发射角度的定义值计算
		aLaunchAngle = DEG_TO_RAD(FloatTrackEvaluate(mEmitterDef->mLaunchAngle, mSystemTimeValue, aLaunchAngleInterp));

	float aPosX, aPosY;
	// [1051] 原为 switch；原版的 TodParticleEmitter::SpawnParticle（516160）里没有跳转表，是照源码顺序逐个比较的 if 链
	if (mEmitterDef->mEmitterType == EmitterType::EMITTER_CIRCLE || mEmitterDef->mEmitterType == EmitterType::EMITTER_CIRCLE_PATH || mEmitterDef->mEmitterType == EmitterType::EMITTER_CIRCLE_EVEN_SPACING)
	{
		float aEmitterRadiusInterp = Sexy::Rand(1.0f);
		float aRadius = FloatTrackEvaluate(mEmitterDef->mEmitterRadius, mSystemTimeValue, aEmitterRadiusInterp);
		// ★ 以竖直向下的方向为 0 角度
		aPosX = sin(aLaunchAngle) * aRadius;
		aPosY = cos(aLaunchAngle) * aRadius;
	}
	else if (mEmitterDef->mEmitterType == EmitterType::EMITTER_BOX)
	{
		float aEmitterBoxXInterp = Sexy::Rand(1.0f);
		float aEmitterBoxYInterp = Sexy::Rand(1.0f);
		aPosX = FloatTrackEvaluate(mEmitterDef->mEmitterBoxX, mSystemTimeValue, aEmitterBoxXInterp);
		aPosY = FloatTrackEvaluate(mEmitterDef->mEmitterBoxY, mSystemTimeValue, aEmitterBoxYInterp);
	}
	else if (mEmitterDef->mEmitterType == EmitterType::EMITTER_BOX_PATH)
	{
		float aEmitterPathPosition = FloatTrackEvaluate(mEmitterDef->mEmitterPath, mSystemTimeValue, mTrackInterp[ParticleSystemTracks::TRACK_EMITTER_PATH]);
		float aMinX = FloatTrackEvaluate(mEmitterDef->mEmitterBoxX, mSystemTimeValue, 0.0f);
		float aMaxX = FloatTrackEvaluate(mEmitterDef->mEmitterBoxX, mSystemTimeValue, 1.0f);
		float aMinY = FloatTrackEvaluate(mEmitterDef->mEmitterBoxY, mSystemTimeValue, 0.0f);
		float aMaxY = FloatTrackEvaluate(mEmitterDef->mEmitterBoxY, mSystemTimeValue, 1.0f);
		float aDistanceX = aMaxX - aMinX;  // 路径矩形的横向宽度
		float aDistanceY = aMaxY - aMinY;  // 路径矩形的纵向高度
		// [1051] 原为一句 aEmitterPathPosition * (aDistanceY + aDistanceX + aDistanceY + aDistanceX)。原版 516534 先把周长 fstp 成 float 再 fld、相乘
		float aPathLength = aDistanceY + aDistanceX + aDistanceY + aDistanceX;  // 路径矩形的周长
		float aPathPos = aEmitterPathPosition * aPathLength;  // 发射点位于矩形边上的位置
		// ★ 注释规定：以矩形左上的顶点开始，按逆时针方向依次将矩形的四个顶点标记为 A、B、C、D，并标记发射点为 P
		// ★           如此，aPathPos 即为 P 点与 A 点在矩形路径上的距离。注意，游戏中取横向水平向右和纵向竖直向下为正方向。
		// [1051] 下面四支原为直接加减（aMinY + aPathPos、aMinX + (aPathPos - aDistanceY)……）。原版 516555～5165EA 每支各有一个 fdiv
		//        （边上的距离 / 边长），再乘 (终点 - 起点)、加起点（FloatLerp 展开的形状，比例没有先存成 float）；aMaxY - aMinY、aMaxX - aMinX
		//        和 aDistanceY／aDistanceX 共用、存成 double（5164E5、5164F5 fst qword），第三、四支是 aMinY - aMaxY、aMinX - aMaxX
		if (aPathPos < aDistanceY)  // 发射点落在矩形 AB 边（左边）上
		{
		aPosX = aMinX;  // 横坐标 = 矩形左端横坐标
		aPosY = aMinY + (aPathPos / aDistanceY) * (aMaxY - aMinY);  // 纵坐标 = 矩形底端坐标 + |PA|
		}
		else if (aPathPos < aDistanceY + aDistanceX)  // 发射点落在矩形 BC 边（顶边）上
		{
		aPosX = aMinX + ((aPathPos - aDistanceY) / aDistanceX) * (aMaxX - aMinX);  // 横坐标 = 矩形左端横坐标 + |PB|
		aPosY = aMaxY;
		}
		else if (aPathPos < aDistanceY + aDistanceX + aDistanceY)  // 发射点落在矩形 CD 边（右边）上
		{
		aPosX = aMaxX;
		aPosY = aMaxY + ((aPathPos - aDistanceY - aDistanceX) / aDistanceY) * (aMinY - aMaxY);  // 纵坐标 = 矩形顶端纵坐标 - |PC|
		}
		else  // 发射点落在矩形 AD 边（底边）上
		{
		aPosX = aMaxX + ((aPathPos - aDistanceY - aDistanceX - aDistanceY) / aDistanceX) * (aMinX - aMaxX);  // 横坐标 = 矩形右端横坐标 - |PD|
		aPosY = aMinY;
		}
	}
	else
	{







		TOD_ASSERT();  // 原为 TOD_ASSERT(false)。测试版这个断言推入的条件字串是空的
	}
	float aEmitterSkewXInterp = Sexy::Rand(1.0f);
	float aEmitterSkewYInterp = Sexy::Rand(1.0f);
	float aSkewX = FloatTrackEvaluate(mEmitterDef->mEmitterSkewX, mSystemTimeValue, aEmitterSkewXInterp);
	float aSkewY = FloatTrackEvaluate(mEmitterDef->mEmitterSkewY, mSystemTimeValue, aEmitterSkewYInterp);
	aParticle->mPosition.x = (float)(mSystemCenter.x + aPosX + (double)(aPosY * aSkewX));  // 横向（左右）倾斜的幅度受纵坐标影响。转换是为了运算的次序：1051（5166C3 fld / 5166C7 fmulp / 5166C9 fadd [edi+20h]）与测试版（513739 / 51373D / 51373F）都先算乘积、后加 mSystemCenter.y，两行都不写转换时编出来先加后乘；算出来的值不变。写法是选择（同类：TodCommon.cpp 第 386 行），不能证明原文就是这样写
	aParticle->mPosition.y = (float)(mSystemCenter.y + aPosY + (double)(aPosX * aSkewY));  // 纵向（上下）倾斜的幅度受横坐标影响。等号右边原为 mSystemCenter.y + aPosY + aPosX * aSkewY，见上一行的说明
	aParticle->mVelocity.x = sin(aLaunchAngle) * aLaunchSpeed;
	aParticle->mVelocity.y = cos(aLaunchAngle) * aLaunchSpeed;
	float aEmitterOffsetX = FloatTrackEvaluate(mEmitterDef->mEmitterOffsetX, mSystemTimeValue, aEmitterOffsetXInterp); float aEmitterOffsetY = FloatTrackEvaluate(mEmitterDef->mEmitterOffsetY, mSystemTimeValue, aEmitterOffsetYInterp);  // 原为在下一行的 += 里直接呼叫。测试版 513180 的 PDB 有 aEmitterOffsetX、aEmitterOffsetY，第 568／569 行先各自求值、第 571／572 行才加
	aParticle->mPosition.x += aEmitterOffsetX; aParticle->mPosition.y += aEmitterOffsetY;  // 横坐标加上横向偏移值，纵坐标加上纵向偏移值

	aParticle->mAnimationTimeValue = 0.0f;
	if (mEmitterDef->mAnimated || FloatTrackIsSet(mEmitterDef->mAnimationRate))
		aParticle->mImageFrame = 0;  // 如果定义了粒子动态或动画速率，则粒子的当前帧将在后续根据粒子时间值或动画循环率实时计算，此处先初始化为 0
	else
		aParticle->mImageFrame = Sexy::Rand(mEmitterDef->mImageFrames);  // 对于帧固定的粒子，在贴图的所有帧中随机取得一帧，后续一般不再变化

	if (TestBit(mEmitterDef->mParticleFlags, (int)ParticleFlags::PARTICLE_RANDOM_LAUNCH_SPIN))
		aParticle->mSpinPosition = Sexy::Rand((float)(2 * PI));  // 在 [0, 2π] 之间随机取得一个初始旋转角度
	else if (TestBit(mEmitterDef->mParticleFlags, (int)ParticleFlags::PARTICLE_ALIGN_LAUNCH_SPIN))
		aParticle->mSpinPosition = aLaunchAngle;  // 粒子旋转角度对齐发射角度
	else
		aParticle->mSpinPosition = 0.0f;  // 默认无初始旋转
	aParticle->mSpinVelocity = 0.0f;
	aParticle->mCrossFadeDuration = 0;
	aParticle->mCrossFadeParticleID = ParticleID::PARTICLEID_NULL;

	ParticleID aParticleID = (ParticleID)mParticleSystem->mParticleHolder->mParticles.DataArrayGetID(aParticle);
	mParticleList.AddHead(aParticleID);
	mParticlesSpawned++;
	UpdateParticle(aParticle);
	return aParticle;
}




















// 上游写在 Definition.cpp：测试版在 TodParticle.obj（510590）；1051 的 5167F0 在 SpawnParticle（516160）与 UpdateParticleField（516820）之间
//0x5167F0
float FloatTrackEvaluateFromLastTime(FloatParameterTrack& theTrack, float theTimeValue, float theInterp)
{
	// [1051] 原为 ?: 运算式。原版先判断再各自返回（5167F6 fcom st(1) / fnstsw / test ah,5 / jp 516802 / 5167FF fstp st(0) / ret）
	if (theTimeValue < 0.0f)
		return 0.0f;




	return FloatTrackEvaluate(theTrack, theTimeValue, theInterp);

}

void TodParticleEmitter::UpdateParticleField(TodParticle* theParticle, ParticleField* theParticleField, float theParticleTimeValue, int theFieldIndex)  //0x516820
{
	TOD_ASSERT(theFieldIndex < MAX_PARTICLE_FIELDS);
	float aInterpX = theParticle->mParticleFieldInterp[theFieldIndex][0];
	float aInterpY = theParticle->mParticleFieldInterp[theFieldIndex][1];

	float x = FloatTrackEvaluate(theParticleField->mX, theParticleTimeValue, aInterpX);
	float y = FloatTrackEvaluate(theParticleField->mY, theParticleTimeValue, aInterpY);

	switch (theParticleField->mFieldType)
	{
	case ParticleFieldType::FIELD_ACCELERATION:  // 加速度场  // [1051] 原版跳转表 516D44：FIELD_ACCELERATION 的代码（516890）排在 FIELD_FRICTION（5168B9）之前，按原版的排列顺序写
		theParticle->mVelocity.x += 0.01f * x;
		theParticle->mVelocity.y += 0.01f * y;
		break;
	case ParticleFieldType::FIELD_FRICTION:  // 摩擦力场
		theParticle->mVelocity.x *= 1 - x;
		theParticle->mVelocity.y *= 1 - y;
		break;
	case ParticleFieldType::FIELD_ATTRACTOR:  // 弹性力场
	{
		// 原为 float aDiffX = x - (theParticle->mPosition.x - mSystemCenter.x); 再在下面用 0.01f * aDiffX。测试版 510750
		float aDiffY = y - (theParticle->mPosition.y - mSystemCenter.y);  //        的 PDB 只有 aDiffY、没有 aDiffX；写成强制转型（同样先舍入成 float 一次）测试版模式仍和测试版相同，完整建置里 圆周那一支 mPosition += aMotion 的 x 分量才是 1051 的 fld [aMotion.x]／fadd [mPosition.x]（516C8F）。不改逻辑
		theParticle->mVelocity.x += 0.01f * (float)(x - (theParticle->mPosition.x - mSystemCenter.x));  // 加速度的方向始终从粒子所在位置指向“标准位置”
		theParticle->mVelocity.y += 0.01f * aDiffY;
		break;
	}
	case ParticleFieldType::FIELD_MAX_VELOCITY:  // 限速场
		theParticle->mVelocity.x = ClampFloat(theParticle->mVelocity.x, -x, x);
		theParticle->mVelocity.y = ClampFloat(theParticle->mVelocity.y, -y, y);
		break;
	case ParticleFieldType::FIELD_VELOCITY:  // 匀速场
		theParticle->mPosition.x += 0.01f * x;  // [1051] 0.01 原为 double；原版是 float 精度的常数（0x679530）
		theParticle->mPosition.y += 0.01f * y;
		break;
	case ParticleFieldType::FIELD_POSITION:  // 定位场
	{
		float aLastX = FloatTrackEvaluateFromLastTime(theParticleField->mX, theParticle->mParticleLastTimeValue, aInterpX);
		float aLastY = FloatTrackEvaluateFromLastTime(theParticleField->mY, theParticle->mParticleLastTimeValue, aInterpY);

		theParticle->mPosition.x += x - aLastX;
		theParticle->mPosition.y += y - aLastY;
		break;
	}
	case ParticleFieldType::FIELD_GROUND_CONSTRAINT:
		if (theParticle->mPosition.y > mSystemCenter.y + y)  // 判断是否触及地面
		{
			theParticle->mPosition.y = mSystemCenter.y + y;  // 将坐标重置至地面

			float aCollisionReflect = FloatTrackEvaluate(mEmitterDef->mCollisionReflect, theParticleTimeValue, theParticle->mParticleInterp[ParticleTracks::TRACK_PARTICLE_COLLISION_REFLECT]);
			float aCollisionSpin = FloatTrackEvaluate(mEmitterDef->mCollisionSpin, theParticleTimeValue, theParticle->mParticleInterp[ParticleTracks::TRACK_PARTICLE_COLLISION_SPIN]) / 1000.0f;

			theParticle->mSpinVelocity = theParticle->mVelocity.y * aCollisionSpin;

			theParticle->mVelocity.x *= aCollisionReflect;
			theParticle->mVelocity.y = -theParticle->mVelocity.y * aCollisionReflect;  // 原为 theParticle->mVelocity.y *= -aCollisionReflect;（对 aCollisionReflect 取负号再乘）。原版 516ADB～516AE0 是 fld [mVelocity.y]／fchs／fmulp：对速度取负号再乘 aCollisionReflect。取负号只动符号位，乘积逐位相同，不改逻辑
		}
		break;
	case ParticleFieldType::FIELD_SHAKE:  // 震动
	{



		float aLastX = FloatTrackEvaluateFromLastTime(theParticleField->mX, theParticle->mParticleLastTimeValue, aInterpX);
		float aLastY = FloatTrackEvaluateFromLastTime(theParticleField->mY, theParticle->mParticleLastTimeValue, aInterpY);
		// 先恢复上一次震动效果的影响
		int aLastRandSeed = theParticle->mParticleAge - 1;
		if (aLastRandSeed == -1)
		{
			aLastRandSeed = theParticle->mParticleDuration - 1;
		}




		srand(aLastRandSeed * (int)theParticle);
		theParticle->mPosition.x -= aLastX * ((float)rand() * (1.0f / RAND_MAX) * 2.0f - 1.0f);  // [1051] 原为 (float)rand() / RAND_MAX。原版 516B58 等四处 fmul qword [6796E0h]（＝先舍入成 float 的 1/32767），不是除法
		theParticle->mPosition.y -= aLastY * ((float)rand() * (1.0f / RAND_MAX) * 2.0f - 1.0f);
		// 再随机取得当前帧的震动效果
		srand(theParticle->mParticleAge * (int)theParticle);
		theParticle->mPosition.x += x * ((float)rand() * (1.0f / RAND_MAX) * 2.0f - 1.0f);
		theParticle->mPosition.y += y * ((float)rand() * (1.0f / RAND_MAX) * 2.0f - 1.0f);
		break;
	}
	case ParticleFieldType::FIELD_CIRCLE:  // 圆周
	{



		SexyVector2 aToCenter = theParticle->mPosition - mSystemCenter;
		// 原为一句 SexyVector2 aMotion = aToCenter.Perp().Normalize();。原版 516C20～516C44 把法向量直接写进 aMotion 的位置，
		SexyVector2 aMotion = aToCenter.Perp();  //        Normalize 的结果写到另一个暂存位置再整个复制回 aMotion，所以是两句。值相同，不改逻辑
		aMotion = aMotion.Normalize(); aMotion *= (float)(0.01f * x) + aToCenter.Magnitude() * (float)(y * 0.01f);  // 标准化的法向量；说明见档尾（TodParticleEmitter::UpdateParticleField）；测试版 510750 的行号表：第 716 行从 +03C9 到 Magnitude 的呼叫，第 717 行从 +0410 开始，break 在第 720 行（+0434）；这里的分行没有对上
		theParticle->mPosition += aMotion;


		break;
	}
	case ParticleFieldType::FIELD_AWAY:  // 远离
	{


		SexyVector2 aToCenter = theParticle->mPosition - mSystemCenter;

		SexyVector2 aMotion = aToCenter.Normalize(); float aRadius = aToCenter.Magnitude();  // 标准化的方向向量
		aMotion *= (float)(0.01f * x) + aRadius * (float)(y * 0.01f);  // 【会改变行为】原为 0.01 * (x + aRadius * y)：原版 516CDA～516CFE 两个乘积各自先舍入成 float 再相加；说明见档尾（TodParticleEmitter::UpdateParticleField）
		theParticle->mPosition += aMotion;
		break;
	}

	case ParticleFieldType::FIELD_INVALID:
		break;
	default:
		TOD_ASSERT(0);
		break;
	}
}
float TodParticleEmitter::SystemTrackEvaluate(FloatParameterTrack& theTrack, ParticleSystemTracks theSystemTrack) { return FloatTrackEvaluate(theTrack, mSystemTimeValue, mTrackInterp[(int)theSystemTrack]); }
void TodParticleEmitter::UpdateSystemField(ParticleField* theParticleField, float theParticleTimeValue, int theFieldIndex)  //0x516D70
{
	TOD_ASSERT(theFieldIndex < MAX_PARTICLE_FIELDS);
	float aInterpX = mSystemFieldInterp[theFieldIndex][0];
	float aInterpY = mSystemFieldInterp[theFieldIndex][1];

	float x = FloatTrackEvaluate(theParticleField->mX, theParticleTimeValue, aInterpX);
	float y = FloatTrackEvaluate(theParticleField->mY, theParticleTimeValue, aInterpY);

	switch (theParticleField->mFieldType)
	{
	case ParticleFieldType::FIELD_SYSTEM_POSITION:
	{
		float aLastX = FloatTrackEvaluateFromLastTime(theParticleField->mX, mSystemLastTimeValue, aInterpX);
		float aLastY = FloatTrackEvaluateFromLastTime(theParticleField->mY, mSystemLastTimeValue, aInterpY);

		mSystemCenter.x += x - aLastX;
		mSystemCenter.y += y - aLastY;
		break;
	}
	case ParticleFieldType::FIELD_INVALID:
		break;
	default:


		TOD_ASSERT(0);
		break;
	}
}

bool TodParticleEmitter::CrossFadeParticleToName(TodParticle* theParticle, const char* theEmitterName)  //0x516E70
{
	TodEmitterDefinition* aDef = mParticleSystem->FindEmitterDefByName(theEmitterName);

	if (aDef == NULL)
	{
		TodTrace("Can't find emitter to cross fade: %s\n", theEmitterName);
		return false;
	}

	if (mParticleSystem->mParticleHolder->mEmitters.mSize == mParticleSystem->mParticleHolder->mEmitters.mMaxSize)
	{
		TodTrace("Too many emitters to cross fade\n");
		return false;
	}

	TodParticleEmitter* aEmitter = mParticleSystem->mParticleHolder->mEmitters.DataArrayAlloc();
	aEmitter->TodEmitterInitialize(mSystemCenter.x, mSystemCenter.y, mParticleSystem, aDef);
	ParticleEmitterID aEmitterID = (ParticleEmitterID)mParticleSystem->mParticleHolder->mEmitters.DataArrayGetID(aEmitter);
	mParticleSystem->mEmitterList.AddTail(aEmitterID);

	if (CrossFadeParticle(theParticle, aEmitter))
		return true;
	return false;



}

bool TodParticleEmitter::UpdateParticle(TodParticle* theParticle)  //0x516F00
{
	if (theParticle->mParticleAge >= theParticle->mParticleDuration)  // 粒子的生命周期结束时
	{
		if (TestBit(mEmitterDef->mParticleFlags, (int)ParticleFlags::PARTICLE_PARTICLE_LOOPS))  // 判断粒子是否循环
			theParticle->mParticleAge = 0;  // 重置粒子当前帧
		else if (theParticle->mCrossFadeDuration > 0)  // 判断粒子是否处于交叉混合过程中
			theParticle->mParticleAge = theParticle->mParticleDuration - 1;  // 将粒子滞留在最后一帧
		else if (*mEmitterDef->mOnDuration == '\0' || !CrossFadeParticleToName(theParticle, mEmitterDef->mOnDuration))  // 尝试进行交叉混合
			return false;
	}
	if (theParticle->mCrossFadeParticleID != ParticleID::PARTICLEID_NULL &&
		mParticleSystem->mParticleHolder->mParticles.DataArrayTryToGet(theParticle->mCrossFadeParticleID) == NULL)
		return false;  // 当粒子不存在交叉混合时，可以删除粒子

	// [1051] 原为 mParticleAge / ((float)mParticleDuration - 1)（fild / fsub 1.0）。原版 516F63 sub ecx,1 之后 516F6A fidiv（整数相减后直接除）。整数的值在 float 里精确，结果相同
	theParticle->mParticleTimeValue = (float)theParticle->mParticleAge / (theParticle->mParticleDuration - 1);
	for (int i = 0; i < mEmitterDef->mParticleFieldCount; i++)  // 更新粒子受到每个粒子场的作用
		UpdateParticleField(theParticle, &mEmitterDef->mParticleFields[i], theParticle->mParticleTimeValue, i);
	// [1051] 原为 theParticle->mPosition += theParticle->mVelocity;。原版 x 分量 516FAA fld [esi+20h] / 516FAF fadd [esi+18h]（先载入 mPosition.x），
	//        y 分量 516FBE fld [esi+1Ch] / 516FC1 fadd [esi+24h]（先载入 mVelocity.y）；经由引用相加时编出来正是这个次序（单档实验）。浮点加法可交换，结果相同
	SexyVector2& aPosition = theParticle->mPosition;
	aPosition += theParticle->mVelocity;
	float aSpinSpeed = ParticleTrackEvaluate(mEmitterDef->mParticleSpinSpeed, theParticle, ParticleTracks::TRACK_PARTICLE_SPIN_SPEED) * 0.01f;  // [1051] 0.01 原为 double（原版 0x516FD9 引用 float 精度的 0x679530）
	float aSpinAngle = ParticleTrackEvaluate(mEmitterDef->mParticleSpinAngle, theParticle, ParticleTracks::TRACK_PARTICLE_SPIN_ANGLE);
	float aLastSpinAngle = FloatTrackEvaluateFromLastTime(
		mEmitterDef->mParticleSpinAngle, theParticle->mParticleLastTimeValue, theParticle->mParticleInterp[ParticleTracks::TRACK_PARTICLE_SPIN_ANGLE]);
	// [1051] 原为 mSpinPosition += DEG_TO_RAD(aSpinSpeed + aSpinAngle - aLastSpinAngle) + mSpinVelocity;。原版 517078 角度差先舍入成 float、
	//        517080 fmul 之后 517086 再舍入、51708E 加 mSpinPosition（[esi+2Ch]）并 517091 舍入、517099 加 mSpinVelocity（[esi+30h]）、51709C 写回。
	//        会改变行为：多三次舍入、加法的结合次序不同（只差舍入误差，但每帧累积）
	float aSpinDelta = aSpinSpeed + aSpinAngle - aLastSpinAngle;
	float aSpinRad = DEG_TO_RAD(aSpinDelta);
	theParticle->mSpinPosition += aSpinRad;  // 更新粒子旋转角度
	theParticle->mSpinPosition += theParticle->mSpinVelocity;

	if (FloatTrackIsSet(mEmitterDef->mAnimationRate))  // 如果定义了动画速率
	{
		float aAnimTime = ParticleTrackEvaluate(mEmitterDef->mAnimationRate, theParticle, ParticleTracks::TRACK_PARTICLE_ANIMATION_RATE) * 0.01f;  // [1051] 0.01 原为 double（原版 0x5170D5）
		theParticle->mAnimationTimeValue += aAnimTime;  // 更新动画时间值（动画循环率）
		while (theParticle->mAnimationTimeValue >= 1.0f)
			theParticle->mAnimationTimeValue -= 1.0f;
		// [1051] 原为 += 1.0f。原版 0x517123–0x517147 加的是 0.0（fldz 之后 fadd），值不会变，所以一旦为负就永远出不来；
		// 只有动画速率为负时才会走到，原版的粒子定义没有负的动画速率。这里照原版，改动粒子定义时要注意
		while (theParticle->mAnimationTimeValue < 0.0f)
			theParticle->mAnimationTimeValue += 0.0f;
	}

	theParticle->mParticleAge++;
	theParticle->mParticleLastTimeValue = theParticle->mParticleTimeValue;
	return true;
}





















//0x517160
void TodParticleEmitter::UpdateSpawning()
{
	// [1051] 原为 aSpawningEmitter = !aCrossFadeEmitter ? this : aCrossFadeEmitter;（在查找之后宣告）。原版 517179 mov edi,ebx 在第一个判断之前先设 this，
	TodParticleEmitter* aSpawningEmitter = this;  // 各项数据的计算均以此“主发射器”为准  //        三处查找失败各自 mov [esp+14h],esi / jmp，成功时 5171A7 mov [esp+14h],eax / mov edi,eax 改写
	TodParticleEmitter* aCrossFadeEmitter = mParticleSystem->mParticleHolder->mEmitters.DataArrayTryToGet((unsigned int)mCrossFadeEmitterID);
	if (aCrossFadeEmitter)



		aSpawningEmitter = aCrossFadeEmitter;


	mSpawnAccum += FloatTrackEvaluate(aSpawningEmitter->mEmitterDef->mSpawnRate, aSpawningEmitter->mSystemTimeValue, aSpawningEmitter->mTrackInterp[(int)ParticleSystemTracks::TRACK_SPAWN_RATE]) * 0.01f;  // [1051] 0.01 原为 double（原版 0x5171C7）

	int aSpawnCount = (int)mSpawnAccum;
	mSpawnAccum -= aSpawnCount;

	int aSpawnMinActive = (int)FloatTrackEvaluate(aSpawningEmitter->mEmitterDef->mSpawnMinActive, aSpawningEmitter->mSystemTimeValue, aSpawningEmitter->mTrackInterp[(int)ParticleSystemTracks::TRACK_SPAWN_MIN_ACTIVE]);

	if (aSpawnMinActive >= 0)
	{
		int aSpawnsNeeded = aSpawnMinActive - mParticleList.mSize;
		if (aSpawnCount < aSpawnsNeeded)
		{
			aSpawnCount = aSpawnsNeeded;  // 至少确保将粒子数量增加至 aSpawnMinActive 个
		}
	}

	int aSpawnMaxActive = (int)FloatTrackEvaluate(aSpawningEmitter->mEmitterDef->mSpawnMaxActive, aSpawningEmitter->mSystemTimeValue, aSpawningEmitter->mTrackInterp[(int)ParticleSystemTracks::TRACK_SPAWN_MAX_ACTIVE]);

	if (aSpawnMaxActive >= 0)
	{
		int aSpawnsAllowed = aSpawnMaxActive - mParticleList.mSize;
		if (aSpawnCount > aSpawnsAllowed)
		{
			aSpawnCount = aSpawnsAllowed;  // 至多保证粒子数量不会超过 aSpawnMaxActive 个
		}
	}

	if (FloatTrackIsSet(aSpawningEmitter->mEmitterDef->mSpawnMaxLaunched))
	{
		int aSpawnMaxLaunched = FloatTrackEvaluate(aSpawningEmitter->mEmitterDef->mSpawnMaxLaunched, aSpawningEmitter->mSystemTimeValue, aSpawningEmitter->mTrackInterp[(int)ParticleSystemTracks::TRACK_SPAWN_MAX_LAUNCHED]);

		int aSpawnsLeft = aSpawnMaxLaunched - mParticlesSpawned;
		if (aSpawnCount > aSpawnsLeft)
		{
			aSpawnCount = aSpawnsLeft;  // 确保发射数量不超过发射器总共能发射的最大数量
		}
	}

	for (int i = 0; i < aSpawnCount; i++)
	{
		TodParticle* aParticle = SpawnParticle(i, aSpawnCount);

		if (aCrossFadeEmitter != NULL)

			CrossFadeParticle(aParticle, aCrossFadeEmitter);
	}

}

void TodParticleEmitter::DeleteNonCrossFading()  //0x5172C0
{
	for (void* anItr = mParticleList.mHead; anItr != NULL; )   
	{
		ParticleID aParticleID = mParticleList.GetNextIter(anItr);
		TodParticle* aParticle = mParticleSystem->mParticleHolder->mParticles.DataArrayGet((unsigned int)aParticleID);

		if (aParticle->mCrossFadeDuration <= 0)  // 当粒子不处于交叉混合状态，则删除该粒子




			DeleteParticle(aParticle);
	}
}

void TodParticleEmitter::DeleteAll()  //0x517300
{
	while (mParticleList.mSize != 0)
	{
		ParticleID anId = mParticleList.RemoveHead();
		TodParticle* aParticle = mParticleSystem->mParticleHolder->mParticles.DataArrayGet((unsigned int)anId);  // 说明见档尾（TodParticleEmitter::DeleteAll）
		mParticleSystem->mParticleHolder->mParticles.DataArrayFree(aParticle);
	}
}

void TodParticleSystem::Update()  //0x517370
{
	if (!mDontUpdate)
	{
		bool aEmitterAlive = false;



		for (void* anItr = mEmitterList.mHead; anItr != NULL; )   
		{

			TodParticleEmitter* aEmitter = mParticleHolder->mEmitters.DataArrayGet((unsigned int)mEmitterList.GetNextIter(anItr));

			aEmitter->Update();
			// [1051] 原为 if ((FloatTrackIsSet(...) && aEmitter->mParticleList.mSize > 0) || !aEmitter->mDead)。原版两个 FloatTrackIsSet 的判断
			if (FloatTrackIsSet(aEmitter->mEmitterDef->mCrossFadeDuration))  // （5173AC cmp [eax+4],0 / je、5173B4 cmp [ecx+0Ch],0 / je）不成立才去看 mDead（5173C2）；成立时只看 mSize： 5173BA cmp [esi+10h],0 / jle 跳过（不再看 mDead）/ jmp 5173C8 mov bl,1
			{
				if (aEmitter->mParticleList.mSize > 0)
					aEmitterAlive = true;



			}
			else if (!aEmitter->mDead)

				aEmitterAlive = true;
		}


		if (!aEmitterAlive)

			mDead = true;
	}
}

bool TodParticleEmitter::CrossFadeParticle(TodParticle* theParticle, TodParticleEmitter* theToEmitter)  //0x5173E0
{
	if (theParticle->mCrossFadeDuration > 0)  // 粒子已处于交叉混合的过程中
	{
		TodTrace("We don't support cross fading more than one at a time\n");
		return false;
	}

	if (!FloatTrackIsSet(theToEmitter->mEmitterDef->mCrossFadeDuration))  // 目标发射器未设定交叉混合时长轨道
	{
		TodTrace("Can't cross fade to emitter that doesn't have CrossFadeDuration");
		return false;
	}


	TOD_ASSERT(theToEmitter != this);  // 不能交叉混合至自身

	TodParticle* aToParticle = theToEmitter->SpawnParticle(0, 1);

	if (aToParticle == NULL)
	{
		return false;
	}

	if (mEmitterCrossFadeCountDown > 0)  // 如果源发射器正处于交叉混合过程中
		theParticle->mCrossFadeDuration = mEmitterCrossFadeCountDown;  // 源粒子的交叉混合的时长即为源发射器交叉混合的剩余时长


	else
	{
		float aCrossFadeDurationInterp = Sexy::Rand(1.0f);  // [1051] 原为 Sexy::Rand(1)（整数版，恒为 0）
		theParticle->mCrossFadeDuration = FloatTrackEvaluate(theToEmitter->mEmitterDef->mCrossFadeDuration, mSystemTimeValue, aCrossFadeDurationInterp);  // [1051] 原为先存 int aCrossFadeDuration。原版 51744E 先把 ftol 的结果写进 [edi+38h]，51744B 比较之后 517458 再写一次
		theParticle->mCrossFadeDuration = max(1, theParticle->mCrossFadeDuration);  // 随机取得交叉混合的时长（至少 1 帧）
	}

	if (!FloatTrackIsSet(theToEmitter->mEmitterDef->mParticleDuration))  // 如果目标发射器未定义粒子持续时间


		aToParticle->mParticleDuration = theParticle->mCrossFadeDuration;  // 目标粒子的持续时间等于交叉混合的时间


	aToParticle->mCrossFadeParticleID = (ParticleID)mParticleSystem->mParticleHolder->mParticles.DataArrayGetID(theParticle);  // 赋值交叉混合来源的粒子编号

	return true;
}

void TodParticleEmitter::DeleteParticle(TodParticle* theParticle)  //0x517490
{
	TodParticle* aCrossFadeParticle = mParticleSystem->mParticleHolder->mParticles.DataArrayTryToGet((unsigned int)theParticle->mCrossFadeParticleID);
	if (aCrossFadeParticle != NULL)
	{

		aCrossFadeParticle->mParticleEmitter->DeleteParticle(aCrossFadeParticle);  // 同时删除交叉混合的源粒子
		theParticle->mCrossFadeParticleID = ParticleID::PARTICLEID_NULL;
	}
	
	ParticleID aParticleID = (ParticleID)mParticleSystem->mParticleHolder->mParticles.DataArrayGetID(theParticle);
	void* anItr = mParticleList.Find(aParticleID);  // 原为一句 mParticleList.RemoveAt(mParticleList.Find(aParticleID));；这里的 Find、RemoveAt 照测试版用 void*
	mParticleList.RemoveAt(anItr);

	mParticleSystem->mParticleHolder->mParticles.DataArrayFree(theParticle);
}

void TodParticleEmitter::Update()  //0x517550
{
	if (mDead)
		return;



	mSystemAge++;
	bool aDie = false;


	if (mSystemAge >= mSystemDuration)  // 发射器的生命周期结束时
	{
		if (TestBit(mEmitterDef->mParticleFlags, (unsigned int)ParticleFlags::PARTICLE_SYSTEM_LOOPS))  // 判断发射器是否循环
		{
			mSystemAge = 0;  // 重置发射器当前帧
		}
		else
		{

			mSystemAge = mSystemDuration - 1;  // 将发射器滞留在最后一帧

			aDie = true;
		}
	}

	if (mEmitterCrossFadeCountDown > 0)
	{
		mEmitterCrossFadeCountDown--;  // 更新发射器的交叉混合
		if (mEmitterCrossFadeCountDown == 0)

			aDie = true;
	}


	if (mCrossFadeEmitterID != ParticleEmitterID::PARTICLEEMITTERID_NULL)
	{
		TodParticleEmitter* aCrossFadeEmitter = mParticleSystem->mParticleHolder->mEmitters.DataArrayTryToGet(mCrossFadeEmitterID);
		if (aCrossFadeEmitter == NULL || aCrossFadeEmitter->mDead)

			aDie = true;
	}


	mSystemTimeValue = mSystemAge / (float)(mSystemDuration - 1);

	for (int i = 0; i < mEmitterDef->mSystemFieldCount; i++)
	{
		ParticleField* aParticleField = &mEmitterDef->mSystemFields[i];
		UpdateSystemField(aParticleField, mSystemTimeValue, i);  // 更新发射器受到每个系统场的作用
	}

	for (void* anItr = mParticleList.mHead; anItr != NULL; )   
	{

		TodParticle* aParticle = mParticleSystem->mParticleHolder->mParticles.DataArrayGet((unsigned int)mParticleList.GetNextIter(anItr));

		bool aParticleAlive = UpdateParticle(aParticle);  // 更新发射器中的每个粒子

		if (!aParticleAlive)

			DeleteParticle(aParticle);
	}


	UpdateSpawning();  // 更新粒子发射

	if (aDie)
	{
		DeleteNonCrossFading();

		if (mParticleList.mSize == 0)
		{
			mDead = true;
			return;
		}
	}



	mSystemLastTimeValue = mSystemTimeValue;
}

float CrossFadeLerp(float theFrom, float theTo, bool theFromIsSet, bool theToIsSet, float theFraction)
{
	if (!theFromIsSet)
		return theTo;
	if (!theToIsSet)
		return theFrom;
	return theFrom + (theTo - theFrom) * theFraction;
}

float TodParticleEmitter::ParticleTrackEvaluate(FloatParameterTrack& theTrack, TodParticle* theParticle, ParticleTracks theParticleTrack)  // 上游在 SpawnParticle 之后（测试版那里只空 2 行）；这里放在呼叫它的 GetRenderParams 前面（测试版空 49 行，RenderParticle 也呼叫它）
{
	return FloatTrackEvaluate(theTrack, theParticle->mParticleTimeValue, theParticle->mParticleInterp[(int)theParticleTrack]);
}

































//0x5176A0
bool TodParticleEmitter::GetRenderParams(TodParticle* theParticle, ParticleRenderParams* theParams)
{
	register TodParticleEmitter* aEmitter = theParticle->mParticleEmitter;
	register TodEmitterDefinition* aDef = aEmitter->mEmitterDef;

	// 颜色。对于每一色彩通道，当系统对应轨道、粒子对应轨道和对应覆写中任一有定义时，认为该通道已设定。
	theParams->mRedIsSet = false;
	theParams->mRedIsSet |= FloatTrackIsSet(aDef->mSystemRed);
	theParams->mRedIsSet |= FloatTrackIsSet(aDef->mParticleRed);
	theParams->mRedIsSet |= aEmitter->mColorOverride.mRed != 1.0f;
	theParams->mGreenIsSet = false;
	theParams->mGreenIsSet |= FloatTrackIsSet(aDef->mSystemGreen);
	theParams->mGreenIsSet |= FloatTrackIsSet(aDef->mParticleGreen);
	theParams->mGreenIsSet |= aEmitter->mColorOverride.mGreen != 1.0f;
	theParams->mBlueIsSet = false;
	theParams->mBlueIsSet |= FloatTrackIsSet(aDef->mSystemBlue);
	theParams->mBlueIsSet |= FloatTrackIsSet(aDef->mParticleBlue);
	theParams->mBlueIsSet |= aEmitter->mColorOverride.mBlue != 1.0f;
	theParams->mAlphaIsSet = false;
	theParams->mAlphaIsSet |= FloatTrackIsSet(aDef->mSystemAlpha);
	theParams->mAlphaIsSet |= FloatTrackIsSet(aDef->mParticleAlpha);
	theParams->mAlphaIsSet |= aEmitter->mColorOverride.mAlpha != 1.0f;
	// 缩放
	theParams->mParticleScaleIsSet = false;
	theParams->mParticleScaleIsSet |= FloatTrackIsSet(aDef->mParticleScale);
	theParams->mParticleScaleIsSet |= (aEmitter->mScaleOverride != 1.0f);
	// 拉伸
	theParams->mParticleStretchIsSet = FloatTrackIsSet(aDef->mParticleStretch);
	// 旋转角度。当粒子使用随机初始旋转角度或对齐发射方向角度时，也可认为旋转角度已设定。
	theParams->mSpinPositionIsSet = false;
	theParams->mSpinPositionIsSet |= FloatTrackIsSet(aDef->mParticleSpinSpeed);
	theParams->mSpinPositionIsSet |= FloatTrackIsSet(aDef->mParticleSpinAngle);
	theParams->mSpinPositionIsSet |= TestBit(aDef->mParticleFlags, (int)ParticleFlags::PARTICLE_RANDOM_LAUNCH_SPIN);
	theParams->mSpinPositionIsSet |= TestBit(aDef->mParticleFlags, (int)ParticleFlags::PARTICLE_ALIGN_LAUNCH_SPIN);
	// 位置
	theParams->mPositionIsSet = false;
	theParams->mPositionIsSet |= (aDef->mParticleFieldCount > 0.0f);
	theParams->mPositionIsSet |= FloatTrackIsSet(aDef->mEmitterRadius);
	theParams->mPositionIsSet |= FloatTrackIsSet(aDef->mEmitterOffsetX);
	theParams->mPositionIsSet |= FloatTrackIsSet(aDef->mEmitterOffsetY);
	theParams->mPositionIsSet |= FloatTrackIsSet(aDef->mEmitterBoxX);
	theParams->mPositionIsSet |= FloatTrackIsSet(aDef->mEmitterBoxY);

	float aSystemRed = aEmitter->SystemTrackEvaluate(aDef->mSystemRed, ParticleSystemTracks::TRACK_SYSTEM_RED);
	float aSystemGreen = aEmitter->SystemTrackEvaluate(aDef->mSystemGreen, ParticleSystemTracks::TRACK_SYSTEM_GREEN);
	float aSystemBlue = aEmitter->SystemTrackEvaluate(aDef->mSystemBlue, ParticleSystemTracks::TRACK_SYSTEM_BLUE);
	float aSystemAlpha = aEmitter->SystemTrackEvaluate(aDef->mSystemAlpha, ParticleSystemTracks::TRACK_SYSTEM_ALPHA);
	float aSystemBrightness = aEmitter->SystemTrackEvaluate(aDef->mSystemBrightness, ParticleSystemTracks::TRACK_SYSTEM_BRIGHTNESS);
	float aParticleRed = aEmitter->ParticleTrackEvaluate(aDef->mParticleRed, theParticle, ParticleTracks::TRACK_PARTICLE_RED);
	float aParticleGreen = aEmitter->ParticleTrackEvaluate(aDef->mParticleGreen, theParticle, ParticleTracks::TRACK_PARTICLE_GREEN);
	float aParticleBlue = aEmitter->ParticleTrackEvaluate(aDef->mParticleBlue, theParticle, ParticleTracks::TRACK_PARTICLE_BLUE);
	float aParticleAlpha = aEmitter->ParticleTrackEvaluate(aDef->mParticleAlpha, theParticle, ParticleTracks::TRACK_PARTICLE_ALPHA);
	float aParticleBrightness = aEmitter->ParticleTrackEvaluate(aDef->mParticleBrightness, theParticle, ParticleTracks::TRACK_PARTICLE_BRIGHTNESS);
	float aBrightness = aParticleBrightness * aSystemBrightness;
	// 实际颜色 = 粒子颜色 * 系统颜色 * 覆写颜色 * 亮度
	theParams->mRed = aParticleRed * aSystemRed * aEmitter->mColorOverride.mRed * aBrightness;
	theParams->mGreen = aParticleGreen * aSystemGreen * aEmitter->mColorOverride.mGreen * aBrightness;
	theParams->mBlue = aParticleBlue * aSystemBlue * aEmitter->mColorOverride.mBlue * aBrightness;
	// [1051] 原版透明度不乘亮度：蓝色那一句（517AF5 fmulp）用完亮度，透明度（517AFA～517B06）只乘三项
	theParams->mAlpha = aParticleAlpha * aSystemAlpha * aEmitter->mColorOverride.mAlpha;
	theParams->mPosX = theParticle->mPosition.x;
	theParams->mPosY = theParticle->mPosition.y;
	// [1051] 原版缩放先存进 theParams（517B2B），取完拉伸之后再乘覆写缩放（517B46～517B5A）
	theParams->mParticleScale = aEmitter->ParticleTrackEvaluate(aDef->mParticleScale, theParticle, ParticleTracks::TRACK_PARTICLE_SCALE);
	theParams->mParticleStretch = aEmitter->ParticleTrackEvaluate(aDef->mParticleStretch, theParticle, ParticleTracks::TRACK_PARTICLE_STRETCH);
	theParams->mParticleScale *= aEmitter->mScaleOverride;
	theParams->mSpinPosition = theParticle->mSpinPosition;

	TodParticle* aCrossFadeParticle = aEmitter->mParticleSystem->mParticleHolder->mParticles.DataArrayTryToGet((unsigned int)theParticle->mCrossFadeParticleID);
	if (aCrossFadeParticle != NULL)  // 当存在交叉混合的粒子时，将二者的渲染参数进行混合（从 aCrossFadeParticle 至 theParticle 的交叉混合）
	{
		ParticleRenderParams aCrossFadeParams;
		if (TodParticleEmitter::GetRenderParams(aCrossFadeParticle, &aCrossFadeParams))
		{
			float aFraction = theParticle->mParticleAge / (float)(aCrossFadeParticle->mCrossFadeDuration - 1);
			// 各项数值按照 aFraction 比例混合
			theParams->mRed = CrossFadeLerp(aCrossFadeParams.mRed, theParams->mRed, aCrossFadeParams.mRedIsSet, theParams->mRedIsSet, aFraction);
			theParams->mGreen = CrossFadeLerp(aCrossFadeParams.mGreen, theParams->mGreen, aCrossFadeParams.mGreenIsSet, theParams->mGreenIsSet, aFraction);
			theParams->mBlue = CrossFadeLerp(aCrossFadeParams.mBlue, theParams->mBlue, aCrossFadeParams.mBlueIsSet, theParams->mBlueIsSet, aFraction);
			theParams->mAlpha = CrossFadeLerp(aCrossFadeParams.mAlpha, theParams->mAlpha, aCrossFadeParams.mAlphaIsSet, theParams->mAlphaIsSet, aFraction);
			theParams->mParticleScale = CrossFadeLerp(
				aCrossFadeParams.mParticleScale, theParams->mParticleScale, aCrossFadeParams.mParticleScaleIsSet, theParams->mParticleScaleIsSet, aFraction);
			theParams->mParticleStretch = CrossFadeLerp(
				aCrossFadeParams.mParticleStretch, theParams->mParticleStretch, aCrossFadeParams.mParticleStretchIsSet, theParams->mParticleStretchIsSet, aFraction);
			theParams->mSpinPosition = CrossFadeLerp(
				aCrossFadeParams.mSpinPosition, theParams->mSpinPosition, aCrossFadeParams.mSpinPositionIsSet, theParams->mSpinPositionIsSet, aFraction);
			theParams->mPosX = CrossFadeLerp(aCrossFadeParams.mPosX, theParams->mPosX, aCrossFadeParams.mPositionIsSet, theParams->mPositionIsSet, aFraction);
			theParams->mPosY = CrossFadeLerp(aCrossFadeParams.mPosY, theParams->mPosY, aCrossFadeParams.mPositionIsSet, theParams->mPositionIsSet, aFraction);
			// 当交叉混合来源的某项已设定时，可以认为该粒子的对应项也已设定
			theParams->mRedIsSet |= aCrossFadeParams.mRedIsSet;
			theParams->mGreenIsSet |= aCrossFadeParams.mGreenIsSet;
			theParams->mBlueIsSet |= aCrossFadeParams.mBlueIsSet;
			theParams->mAlphaIsSet |= aCrossFadeParams.mAlphaIsSet;
			theParams->mParticleScaleIsSet |= aCrossFadeParams.mParticleScaleIsSet;
			theParams->mParticleStretchIsSet |= aCrossFadeParams.mParticleStretchIsSet;
			theParams->mSpinPositionIsSet |= aCrossFadeParams.mSpinPositionIsSet;
			theParams->mPositionIsSet |= aCrossFadeParams.mPositionIsSet;
		}
	}
	return true;
}














//0x517E20
// 上游没有 static（声明在 TodParticle.h）。测试版 511340 是 TodParticle.obj 的 static 函数（PDB：S_LPROC32）
static void RenderParticle(Graphics* g, TodParticle* theParticle, const Color& theColor, ParticleRenderParams* theParams, TodTriangleGroup* theTriangleGroup)  // 名字照测试版 PDB：anOldColor→aOldColor
{
	TodParticleEmitter* aEmitter = theParticle->mParticleEmitter;
	register TodEmitterDefinition* aEmitterDef = aEmitter->mEmitterDef;
	// 原为 Image* aImage = aEmitter->mImageOverride != NULL ? aEmitter->mImageOverride : aEmitterDef->mImage; 之后 if (aImage == NULL) return;。
	//        原版 517E3C～517E4A 与测试版 511352～511366：覆写贴图不是 NULL 时直接跳过第二次判断，两路汇合之后才存一次 aImage
	//        （测试版行号 1302／1304／1306 正好是 if、第一支、else if）。
	//        逻辑不变
	Image* aImage;  // 优先使用覆写贴图，无覆写贴图则使用定义的贴图
	if (aEmitter->mImageOverride != NULL)
	{
		aImage = aEmitter->mImageOverride;
	}
	else if (aEmitterDef->mImage != NULL)
	{
		aImage = aEmitterDef->mImage;
	}
	else
	{
		return;  // 不存在贴图时，取消绘制
	}

	int aCelWidth = aImage->GetCelWidth();
	int aCelHeight = aImage->GetCelHeight();
	int aFrame = aEmitter->mFrameOverride;
	if (aFrame == -1)  // 如果未定义覆写帧
	{
		// [1051] 原版先转成整数、之后才算 mImageFrames - 1（517E8F call __ftol2_sse 之后 517E98 才 add ecx,-1）
		if (FloatTrackIsSet(aEmitterDef->mAnimationRate))  // 如果定义了动画速率
		{
			aFrame = theParticle->mAnimationTimeValue * aEmitterDef->mImageFrames;  // 动画时间值（循环率） * 总帧数得到当前帧
			aFrame = ClampInt(aFrame, 0, aEmitterDef->mImageFrames - 1);
		}
		else if (aEmitterDef->mAnimated)
		{
			aFrame = theParticle->mParticleTimeValue * aEmitterDef->mImageFrames;  // 粒子时间值 * 总帧数得到当前帧
			aFrame = ClampInt(aFrame, 0, aEmitterDef->mImageFrames - 1);
		}
		else
			aFrame = theParticle->mImageFrame;  // 帧固定的粒子，直接取其贴图帧
	}
	aFrame += aEmitterDef->mImageCol;  // 当前帧加上定义中的图像起始列，得到当前帧在贴图中的列数
	if (aFrame >= aImage->mNumCols)
		aFrame = aImage->mNumCols - 1;

	// [1051] 原版 517EE7～517EF1 cmp 行,行数 / jl / lea ecx,[edx-1]：行不小于行数时取行数 - 1（结果同 min）
	Rect aSrcRect(aFrame * aCelWidth, (aEmitterDef->mImageRow < aImage->mNumRows ? aEmitterDef->mImageRow : aImage->mNumRows - 1) * aCelHeight, aCelWidth, aCelHeight);
	float aClipTop = aEmitter->ParticleTrackEvaluate(aEmitterDef->mClipTop, theParticle, ParticleTracks::TRACK_PARTICLE_CLIP_TOP);


	TOD_ASSERT(aClipTop == FloatTrackEvaluate(aEmitterDef->mClipTop, theParticle->mParticleTimeValue, theParticle->mParticleInterp[TRACK_PARTICLE_CLIP_TOP]));

	float aClipBottom = aEmitter->ParticleTrackEvaluate(aEmitterDef->mClipBottom, theParticle, ParticleTracks::TRACK_PARTICLE_CLIP_BOTTOM);
	float aClipLeft = aEmitter->ParticleTrackEvaluate(aEmitterDef->mClipLeft, theParticle, ParticleTracks::TRACK_PARTICLE_CLIP_LEFT);
	float aClipRight = aEmitter->ParticleTrackEvaluate(aEmitterDef->mClipRight, theParticle, ParticleTracks::TRACK_PARTICLE_CLIP_RIGHT);


	TOD_ASSERT(aClipTop == FloatTrackEvaluate(aEmitterDef->mClipTop, theParticle->mParticleTimeValue, theParticle->mParticleInterp[TRACK_PARTICLE_CLIP_TOP]));

	TOD_ASSERT(aClipTop >= 0.0f && aClipTop <= 1.0f);
	TOD_ASSERT(aClipBottom >= 0.0f && aClipBottom <= 1.0f);
	TOD_ASSERT(aClipLeft >= 0.0f && aClipLeft <= 1.0f);
	TOD_ASSERT(aClipRight >= 0.0f && aClipRight <= 1.0f);
	theParams->mPosX += aClipLeft * aCelWidth;
	theParams->mPosY += aClipTop * aCelHeight;
	aSrcRect.mX += FloatRoundToInt(aClipLeft * aCelWidth);
	aSrcRect.mY += FloatRoundToInt(aClipTop * aCelHeight);
	aSrcRect.mWidth -= FloatRoundToInt(aCelWidth * (aClipLeft + aClipRight));
	aSrcRect.mHeight -= FloatRoundToInt(aCelHeight * (aClipBottom + aClipTop));  // 以上根据裁剪各方向的比例调整源矩形



	TOD_ASSERT(aSrcRect.mX == aCelWidth * aFrame + FloatRoundToInt(aClipLeft * aCelWidth));
	TOD_ASSERT(aSrcRect.mY == aCelHeight * aEmitterDef->mImageRow + FloatRoundToInt(aClipTop * aCelHeight));


	TOD_ASSERT(aSrcRect.mX >= 0 && aSrcRect.mX < 10000);
	TOD_ASSERT(aSrcRect.mY >= 0 && aSrcRect.mY < 10000);

	if (TestBit(aEmitterDef->mParticleFlags, (int)ParticleFlags::PARTICLE_ALIGN_TO_PIXELS))  // 坐标对齐至整数像素点
	{
		theParams->mPosX = FloatRoundToInt(theParams->mPosX);
		theParams->mPosY = FloatRoundToInt(theParams->mPosY);
	}
	int aDrawMode = g->mDrawMode;
	if (TestBit(aEmitterDef->mParticleFlags, (int)ParticleFlags::PARTICLE_ADDITIVE))  // 使用叠加模式
		aDrawMode = Graphics::DRAWMODE_ADDITIVE;
	if (TestBit(aEmitterDef->mParticleFlags, (int)ParticleFlags::PARTICLE_FULLSCREEN))  // 全屏模式
	{
		theTriangleGroup->DrawGroup(g);
		Color aOldColor = g->GetColor();
		// [1051] 原为 g->GetDrawMode()／g->SetDrawMode()（框架 /Ob1，编成 call）。原版 51810F mov esi,[ebp+44h]、518142 mov [ebp+44h],ebx、518168 mov [ebp+44h],esi 直接读写成员
		int anOldDrawMode = g->mDrawMode;
		g->SetColor(theColor);
		g->mDrawMode = aDrawMode;  // [1051] 上游少了这一行（518142：画之前把绘制模式设成 aDrawMode）
		g->FillRect(-g->mTransX, -g->mTransY, BOARD_WIDTH, BOARD_HEIGHT);
		g->SetColor(aOldColor);
		g->mDrawMode = anOldDrawMode;
	}
	else
	{
		SexyMatrix3 aTransform;
		TodScaleRotateTransformMatrix(
			aTransform, 
			theParams->mPosX, 
			theParams->mPosY, 
			theParams->mSpinPosition, 
			theParams->mParticleScale, 
			theParams->mParticleStretch * theParams->mParticleScale
		);
		theTriangleGroup->AddTriangle(g, aImage, aTransform, g->mClipRect, theColor, aDrawMode, aSrcRect);
		if (aEmitter->mExtraAdditiveDrawOverride)
			theTriangleGroup->AddTriangle(g, aImage, aTransform, g->mClipRect, theColor, Graphics::DRAWMODE_ADDITIVE, aSrcRect);
	}
}










//0x518210
void TodParticleEmitter::DrawParticle(Graphics* g, TodParticle* theParticle, TodTriangleGroup* theTriangleGroup)
{
	if (theParticle->mCrossFadeDuration > 0)  // 交叉混合的源粒子，不绘制
		return;

	// 原为 if (GetRenderParams(…)) { … if (aColor.mAlpha > 0) { … if (aParticle != NULL) RenderParticle(…); } }。测试版 5119E0 的行号：
	//        RenderParticle 在第 1479 行、函数的右大括号在 1480（中间没有别的右大括号）；1467 TryToGet、1469 比 NULL（je 到函数出口）只在没有贴图那一支，
	//        有贴图那一支（1463 mov ecx,ebp）直接到 1479——提早 return 的写法。逻辑相同
	ParticleRenderParams aParams;
	if (!GetRenderParams(theParticle, &aParams))
		return;

	// [1051] 原为 Color aColor(ClampInt(…), …) 四个参数的建构式。原版 518238 call 564370（Color() 预设建构）之后
	// 518268～ 逐个写 [esp+4]／[esp+8]／[esp+0Ch]／[esp+10h]
	Color aColor;
	aColor.mRed = ClampInt(FloatRoundToInt(aParams.mRed), 0, 255);
	aColor.mGreen = ClampInt(FloatRoundToInt(aParams.mGreen), 0, 255);
	aColor.mBlue = ClampInt(FloatRoundToInt(aParams.mBlue), 0, 255);
	aColor.mAlpha = ClampInt(FloatRoundToInt(aParams.mAlpha), 0, 255);
	if (aColor.mAlpha <= 0)  // 不透明度为 0 时，不绘制
		return;

	aParams.mPosX += g->mTransX;
	aParams.mPosY += g->mTransY;




	TodParticle* aParticle;
	if (mImageOverride || mEmitterDef->mImage)  // 粒子有贴图时，渲染该粒子
	{
		aParticle = theParticle;
	}
	else  // 粒子没有贴图时，尝试渲染交叉混合来源的粒子
	{
		TodParticle* aCrossFadeParticle = mParticleSystem->mParticleHolder->mParticles.DataArrayTryToGet((unsigned int)theParticle->mCrossFadeParticleID);  // 测试版 1467 TryToGet、1469 test eax,eax／je 出口、1471 mov ecx,eax、1473 jmp：先判断回传值、再交给 aParticle—— 交叉混合的粒子有自己的变数（1051 518344 也是 test eax,eax／je 518365 共用的出口）

		if (aCrossFadeParticle)
		{
			aParticle = aCrossFadeParticle;
		}
		else
		{
			return;
		}
	}

	RenderParticle(g, aParticle, aColor, &aParams, theTriangleGroup);
}

void TodParticleSystem::Draw(Graphics* g)  //0x518370
{
	for (void* anItr = mEmitterList.mHead; anItr != NULL; )   
	{
		ParticleEmitterID aEmitterID = mEmitterList.GetNextIter(anItr);
		TodParticleEmitter* aEmitter = mParticleHolder->mEmitters.DataArrayGet((unsigned int)aEmitterID);
		aEmitter->Draw(g);
	}
}

void TodParticleEmitter::Draw(Graphics* g)  //0x5183A0
{
	if (TestBit(mEmitterDef->mParticleFlags, (int)ParticleFlags::PARTICLE_SOFTWARE_ONLY) && gSexyAppBase->Is3DAccelerated())  // 说明见档尾（TodParticleEmitter::Draw）
		return;



	if (TestBit(mEmitterDef->mParticleFlags, (int)ParticleFlags::PARTICLE_HARDWARE_ONLY) && !gSexyAppBase->Is3DAccelerated())
		return;



	TodTriangleGroup aTriangleGroup;

	for (void* anItr = mParticleList.mHead; anItr != NULL; )   
	{

		TodParticle* aParticle = mParticleSystem->mParticleHolder->mParticles.DataArrayGet((unsigned int)mParticleList.GetNextIter(anItr));
		DrawParticle(g, aParticle, &aTriangleGroup);
	}

	aTriangleGroup.DrawGroup(g);
}

void TodParticleSystem::SystemMove(float theX, float theY)  //0x518440
{
	for (void* anItr = mEmitterList.mHead; anItr != NULL; )   
	{
		ParticleEmitterID aEmitterID = mEmitterList.GetNextIter(anItr);
		TodParticleEmitter* aEmitter = mParticleHolder->mEmitters.DataArrayGet((unsigned int)aEmitterID);
		aEmitter->SystemMove(theX, theY);
	}
}

void TodParticleEmitter::SystemMove(float theX, float theY)  //0x518480
{
	float aDeltaX = theX - mSystemCenter.x;
	float aDeltaY = theY - mSystemCenter.y;

	if (FloatApproxEqual(aDeltaX, 0.0f) && FloatApproxEqual(aDeltaY, 0.0f))  // 移动前后的坐标几乎相等时，无需操作
		return;



	
	mSystemCenter.x = theX;
	mSystemCenter.y = theY;
	if (!TestBit(mEmitterDef->mParticleFlags, (int)ParticleFlags::PARTICLE_PARTICLES_DONT_FOLLOW))
	{
		for (void* anItr = mParticleList.mHead; anItr != NULL; )   
		{

			TodParticle* aParticle = mParticleSystem->mParticleHolder->mParticles.DataArrayGet((unsigned int)mParticleList.GetNextIter(anItr));
			aParticle->mPosition.x += aDeltaX;
			aParticle->mPosition.y += aDeltaY;
		}
	}
}

void TodParticleSystem::OverrideColor(const char* theEmitterName, const Color& theColor)  //0x518560
{
	for (void* anItr = mEmitterList.mHead; anItr != NULL; )   
	{

		TodParticleEmitter* aEmitter = mParticleHolder->mEmitters.DataArrayGet((unsigned int)mEmitterList.GetNextIter(anItr));

		if (theEmitterName == NULL || stricmp(theEmitterName, aEmitter->mEmitterDef->mName) == 0)

			aEmitter->mColorOverride = theColor;
	}

}

void TodParticleSystem::OverrideExtraAdditiveDraw(const char* theEmitterName, bool theEnableExtraAdditiveDraw)  //0x5185D0
{
	for (void* anItr = mEmitterList.mHead; anItr != NULL; )   
	{

		TodParticleEmitter* aEmitter = mParticleHolder->mEmitters.DataArrayGet((unsigned int)mEmitterList.GetNextIter(anItr));

		if (theEmitterName == NULL || stricmp(theEmitterName, aEmitter->mEmitterDef->mName) == 0)

			aEmitter->mExtraAdditiveDrawOverride = theEnableExtraAdditiveDraw;
	}

}

void TodParticleSystem::OverrideImage(const char* theEmitterName, Image* theImage)  //0x518600
{
	for (void* anItr = mEmitterList.mHead; anItr != NULL; )   
	{

		TodParticleEmitter* aEmitter = mParticleHolder->mEmitters.DataArrayGet((unsigned int)mEmitterList.GetNextIter(anItr));

		if (theEmitterName == NULL || stricmp(theEmitterName, aEmitter->mEmitterDef->mName) == 0)

			aEmitter->mImageOverride = theImage;
	}

}

void TodParticleSystem::OverrideFrame(const char* theEmitterName, int theFrame)
{
	for (void* anItr = mEmitterList.mHead; anItr != NULL; )   
	{

		TodParticleEmitter* aEmitter = mParticleHolder->mEmitters.DataArrayGet((unsigned int)mEmitterList.GetNextIter(anItr));

		if (theEmitterName == NULL || stricmp(theEmitterName, aEmitter->mEmitterDef->mName) == 0)

			aEmitter->mFrameOverride = theFrame;
	}

}

void TodParticleSystem::OverrideScale(const char* theEmitterName, float theScale)  //0x518630
{
	for (void* anItr = mEmitterList.mHead; anItr != NULL; )   
	{

		TodParticleEmitter* aEmitter = mParticleHolder->mEmitters.DataArrayGet((unsigned int)mEmitterList.GetNextIter(anItr));

		if (theEmitterName == NULL || stricmp(theEmitterName, aEmitter->mEmitterDef->mName) == 0)

			aEmitter->mScaleOverride = theScale;
	}

}

TodParticleEmitter* TodParticleSystem::FindEmitterByName(const char* theEmitterName)
{
	void* anItr = mEmitterList.mHead;   
	while (anItr != NULL)
	{
		TodParticleEmitter* aEmitter = mParticleHolder->mEmitters.DataArrayGet((unsigned int)mEmitterList.GetNextIter(anItr));
		if (stricmp(theEmitterName, aEmitter->mEmitterDef->mName) == 0)
			return aEmitter;
	}
	return NULL;
}




//0x518670
TodEmitterDefinition* TodParticleSystem::FindEmitterDefByName(const char* theEmitterName)
{
	for (int i = 0; i < mParticleDef->mEmitterDefCount; i++)
	{
		TodEmitterDefinition* aEmitterDef = &mParticleDef->mEmitterDefs[i];
		// [1051] 原为 stricmp(theEmitterName, aEmitterDef->mName)。原版 518686 mov eax,[esp+18h]（theEmitterName 先取、进 eax）/ 51868A mov ecx,[esi+ebx+1Ch]
		if (stricmp(aEmitterDef->mName, theEmitterName) == 0)  //        （mName 后取、进 ecx）：引数由右往左求值、暂存器依 eax→ecx 的次序拿，所以 theEmitterName 是第二个引数。只判断是否等于 0，结果相同

			return aEmitterDef;
	}


	return NULL;
}





//0x5186D0
void TodParticleEmitter::CrossFadeEmitter(TodParticleEmitter* theToEmitter)
{
	if (mEmitterCrossFadeCountDown > 0)
	{
		TodTrace("We don't support cross fading emitters more than one at a time\n");
		return;
	}
	if (!FloatTrackIsSet(theToEmitter->mEmitterDef->mCrossFadeDuration))
	{
		TodTrace("Can't cross fade to emitter that doesn't have CrossFadeDuration");
		return;
	}
	TOD_ASSERT(theToEmitter != this);

	float aCrossFadeDurationInterp = Sexy::Rand(1.0f);
	mEmitterCrossFadeCountDown = FloatTrackEvaluate(theToEmitter->mEmitterDef->mCrossFadeDuration, mSystemTimeValue, aCrossFadeDurationInterp);
	mEmitterCrossFadeCountDown = max(1, mEmitterCrossFadeCountDown);
	mCrossFadeEmitterID = (ParticleEmitterID)mParticleSystem->mParticleHolder->mEmitters.DataArrayGetID(theToEmitter);
	if (!FloatTrackIsSet(theToEmitter->mEmitterDef->mSystemDuration))
		theToEmitter->mSystemDuration = mEmitterCrossFadeCountDown;

	// [1051] 原为 for (…; aNode = aNode->mNext)。原版 51876D mov eax,[eax] / 51876F mov ebp,[ebp+4] 在 call 5173E0 之前：先取值、先前进
	void* anItr = mParticleList.mHead;   
	while (anItr != NULL)
		CrossFadeParticle(mParticleSystem->mParticleHolder->mParticles.DataArrayGet((unsigned int)mParticleList.GetNextIter(anItr)), theToEmitter);
}






//0x518790
void TodParticleSystem::CrossFade(const char* theCrossFadeEmitter)  // 名字照测试版 PDB：theEmitterName→theCrossFadeEmitter
{
	TodEmitterDefinition* aEmitterDef = FindEmitterDefByName(theCrossFadeEmitter);
	if (aEmitterDef == NULL)
	{
		TodTrace("Can't find cross fade emitter: %s\n", theCrossFadeEmitter);
		return;
	}
	if (!FloatTrackIsSet(aEmitterDef->mCrossFadeDuration))
	{
		TodTrace("Can't cross fade without duration set: %s\n", theCrossFadeEmitter);
		return;
	}
	if (mParticleHolder->mEmitters.mSize + mEmitterList.mSize > mParticleHolder->mEmitters.mMaxSize)
	{
		TodTraceWithoutSpamming("Too many emitters to cross fade\n");
		ParticleSystemDie();
		return;
	}

	void* anItr = mEmitterList.mHead;   
	while (anItr != NULL)
	{
		TodParticleEmitter* aEmitter = mParticleHolder->mEmitters.DataArrayGet((unsigned int)mEmitterList.GetNextIter(anItr));
		if (aEmitter->mEmitterDef != aEmitterDef)  // 不能交叉混合至同种类的发射器
		{
			TodParticleEmitter* aCrossFadeEmitter = mParticleHolder->mEmitters.DataArrayAlloc();
			aCrossFadeEmitter->TodEmitterInitialize(aEmitter->mSystemCenter.x, aEmitter->mSystemCenter.y, this, aEmitterDef);
			ParticleEmitterID aCrossFadeEmitterID = (ParticleEmitterID)mParticleHolder->mEmitters.DataArrayGetID(aCrossFadeEmitter);
			mEmitterList.AddTail(aCrossFadeEmitterID);
			aEmitter->CrossFadeEmitter(aCrossFadeEmitter);
		}
	}
}










// 测试版 TodParticle.cpp 第 1736～1737 行
TodParticleHolder::TodParticleHolder()
{
}

TodParticleHolder::~TodParticleHolder()  //0x518870
{
	DisposeHolder();
}

void TodParticleHolder::InitializeHolder()  //0x518900
{
	mParticleSystems.DataArrayInitialize(1024U, "particle systems");
	mEmitters.DataArrayInitialize(1024U, "emitters");
	mParticles.DataArrayInitialize(1024U, "particles");
	mParticleListNodeAllocator.Initialize(1024, sizeof(TodListNode<ParticleID>));
	mEmitterListNodeAllocator.Initialize(1024, sizeof(TodListNode<ParticleEmitterID>));
}

void TodParticleHolder::DisposeHolder()  //0x5189A0
{
	if (mParticleSystems.mBlock != NULL)
	{
		mParticleSystems.DataArrayDispose();
	}
	if (mEmitters.mBlock != NULL)
	{
		mEmitters.DataArrayDispose();
	}
	if (mParticles.mBlock != NULL)
	{
		mParticles.DataArrayDispose();
	}
	mParticleListNodeAllocator.FreeAll();
	mEmitterListNodeAllocator.FreeAll();
}

TodParticleSystem* TodParticleHolder::AllocParticleSystemFromDef(float theX, float theY, int theRenderOrder, TodParticleDefinition* theDefinition, ParticleEffect theParticleEffect)
{
	if (mParticleSystems.mSize == mParticleSystems.mMaxSize)
	{

		TodTraceWithoutSpamming("Too many particle systems\n");  // 原为 TodTrace。测试版 514720 呼叫的是 TodTraceWithoutSpamming（50F1D0），字串相同
		return NULL;
	}

	if (theDefinition->mEmitterDefCount + mEmitters.mSize > mEmitters.mMaxSize)
	{

		TodTraceWithoutSpamming("Too many particle emitters\n");  // 同上（测试版 514743）
		return NULL;
	}

	TodParticleSystem* aTodParticle = mParticleSystems.DataArrayAlloc();
	aTodParticle->mParticleHolder = this;

	aTodParticle->TodParticleInitializeFromDef(theX, theY, theRenderOrder, theDefinition, theParticleEffect);

	return aTodParticle;
}

TodParticleSystem* TodParticleHolder::AllocParticleSystem(float theX, float theY, int theRenderOrder, ParticleEffect theParticleEffect)  //0x518A70
{
	TOD_ASSERT(theParticleEffect >=0 && theParticleEffect < gParticleDefCount);  // 断言原文照测试版 514790
	TodParticleDefinition* aDefinition = &gParticleDefArray[(int)theParticleEffect];  // 原为 &gParticleDefArray[…] 直接写在引数里。测试版 514790 的行号：1798 读 gParticleDefArray、1799 其余与 call＝定义的指针先存区域变数
	return AllocParticleSystemFromDef(theX, theY, theRenderOrder, aDefinition, theParticleEffect);
}

bool TodParticleHolder::IsOverLoaded()  // 上游在 DisposeHolder 与 AllocParticleSystemFromDef 之间（测试版那里只空 3 行）；这里放在最后：测试版 PDB 的 TodParticleHolder 宣告次序 InitializeHolder、DisposeHolder、AllocParticleSystemFromDef、AllocParticleSystem、IsOverLoaded，与 .cpp 的次序相同，IsOverLoaded 在最后
{
	if (mParticleSystems.mSize > MAX_PARTICLES_SIZE || mEmitters.mSize > MAX_PARTICLES_SIZE || mParticles.mSize > MAX_PARTICLES_SIZE)
		return true;
	return false;
}

// ======== 档尾的说明 ========
// 正文的行大多照测试版的行号表排，有些地方没有空行可放说明：那些说明写在这里，按函数分段，
// 正文原处的行尾有记号。
//
// ---- ParticleFieldConstructor ----
// [1051] 原为逐个成员赋 NULL/0。原版 5155A4 test eax,eax / je 之后才 5155A8 xor ecx,ecx（零在判断之后才做出来）；
// 逐个赋常数 0 时编译器把 xor 提到判断之前、改成 cmp eax,ecx。memset 两条轨道（或一次清 16 字节）才是原版的样子，
// 写入次序 [eax+4]、[eax+8]、[eax+0Ch]、[eax+10h]、[eax] 相同（单档实验；
// 整个结构一次 memset 的次序是 [eax] 在前，不是）
//
// ---- TodParticleSystem::TodParticleInitializeFromDef ----
//        原版入口 515E93 mov eax,[esp+18h]（第二条指令就载入 theDefinition）/ 515E9D mov [ebp+20h],ecx（theRenderOrder）/ 515EA0～515EA6 SetAllocator /
//        515EAC mov [ebp+4],eax / 515EAF mov [ebp],edx（theEffectType）：存入的指令会被排到后面，次序要另外证明。
//        四句的 24 种次序逐一单独编译，只有这一种和测试版 1029 的机器码相同（行号 336／337／338＝mRenderOrder／mEffectType／SetAllocator）。
//        四句互不相干，结果相同
//
// ---- TodParticleEmitter::UpdateParticleField ----
// 【会改变行为】（照 1051 的机器码还原）：
//        原为 float aRadius = aToCenter.Magnitude(); aMotion *= 0.01 * (x + aRadius * y);（先相加再乘 0.01）。
//        原版 516C4D～516C71（远离那一支 516CDA～516CFE 相同）：y * 0.01 先舍入成 float（fstp／fld dword），乘半径；
//        0.01 * x 也先舍入成 float，再相加。测试版 0.9.9.1029 的 510B60、510BB1 是同一个算式。数学上相同，float 的最后一位可能不同。
//        两个乘积在原版共用同一个暂存位置（不是具名变量），这里写成强制转型；写成 x *= 0.01f; y *= 0.01f; 再用 x + 半径 * y 时，
//        测试版模式下同样和测试版完全相同，分不出来。这一支不设 aRadius 变量、远离那一支设：
//        这样在测试版模式下和测试版的函数完全相同（两支都设或都不设时不同）；为什么不对称，不知道。
//        下一句 x 分量的运算元次序：1051 在 516C8F 先载入 aMotion.x、再 fadd mPosition.x；FIELD_ATTRACTOR 那一支的 aDiffX
//        写成强制转型时才编成这个次序（见那一支的注释）
//
// ---- TodParticleEmitter::DeleteAll ----
// [1051] 原为 DataArray<TodParticle>& aDataArray = mParticleSystem->mParticleHolder->mParticles; aDataArray.DataArrayFree(aDataArray.DataArrayGet(anId));
//        （编出来先把 &mParticles 算进 eax：add eax,38h，再用 [eax] / [eax+0Ch] / [eax+10h]）。原版保留 mParticleHolder 的指标、用栏位的位移：
//        51734B add ecx,[eax+38h] / 517355 mov [eax+44h],ebp / 51735E add [eax+48h],edi。每次都写完整的路径。结果相同。
//
// ---- TodParticleEmitter::Draw ----
// [1051] 原为 bool aHardWare = gSexyAppBase->Is3DAccelerated(); 再用 aHardWare 判断两次。原版没有这个局部变量，每个条件里各调用一次：
//        5183B2 test edx,400h / je 5183D5 / 5183CA mov eax,esi / call 554F90 / test al,al / jne 51842C；
//        5183D5 test edx,800h / je 5183E8 / 5183DD mov eax,esi / call 554F90 / test al,al / je 51842C。
//        Is3DAccelerated() 只读不写，结果相同；被调用的次数由“恰好一次”变成 0～2 次。
