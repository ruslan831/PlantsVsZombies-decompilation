#include "Precompile.h"   
#include <time.h>
#include "LawnApp.h"
#include "Lawn/Board.h"
#include "Lawn/Plant.h"
#include "Lawn/Zombie.h"
#include "Lawn/Cutscene.h"
#include "GameConstants.h"
#include "Lawn/Challenge.h"
#include "Lawn/ZenGarden.h"
#include "Lawn/SeedPacket.h"  // 上游没有这一行：BetaRecordLevelStats 读 SeedPacket 的成员（照测试版 44E3D0）
#include "Sexy.TodLib/Trail.h"
#include "Lawn/System/Music.h"
#include "Lawn/System/SaveGame.h"
#include "Sexy.TodLib/TodFoley.h"
#include "Sexy.TodLib/Attachment.h"
#include "Lawn/System/PlayerInfo.h"
#include "Lawn/System/PoolEffect.h"
#include "Lawn/System/ProfileMgr.h"
#include "Lawn/System/PopDRMComm.h"
#include "Lawn/Widget/GameButton.h"
#include "Sexy.TodLib/Reanimator.h"
#include "Lawn/Widget/UserDialog.h"
#include "Lawn/System/TypingCheck.h"
#include "Sexy.TodLib/TodParticle.h"
#include "Lawn/Widget/AwardScreen.h"
#include "Lawn/Widget/TitleScreen.h"
#include "Lawn/Widget/StoreScreen.h"
#include "Lawn/Widget/CheatDialog.h"
#include "Lawn/Widget/GameSelector.h"
#include "Lawn/Widget/CreditScreen.h"
#include "Sexy.TodLib/EffectSystem.h"
#include "Sexy.TodLib/FilterEffect.h"
#include "SexyAppFramework/Graphics.h"
#include "SexyAppFramework/SexyCache.h"
#include "Sexy.TodLib/TodStringFile.h"
#include "Lawn/Widget/AlmanacDialog.h"
#include "Lawn/Widget/NewUserDialog.h"
#include "Lawn/Widget/ContinueDialog.h"
#include "SexyAppFramework/BetaSupport.h"  // 上游没有这一行：BetaAddFile 呼叫 BetaSupport::StoreDataLog（照测试版）
#include "Lawn/System/ReanimationLawn.h"
#include "Lawn/Widget/ChallengeScreen.h"
#include "Lawn/Widget/NewOptionsDialog.h"
#include "Lawn/Widget/SeedChooserScreen.h"
#include "SexyAppFramework/WidgetManager.h"
#include "SexyAppFramework/ResourceManager.h"

#include "SexyAppFramework/Checkbox.h"
#include "SexyAppFramework/BassMusicInterface.h"
#include "SexyAppFramework/Dialog.h"
#include "SexyAppFramework/resource.h"
#include "SexyAppFramework/memmgr.h"  // 测试版这个单元的来源档清单有 memmgr.h；位置是推测的（放在引入区最后）

bool gIsPartnerBuild = false;
static bool gSlowMo = false;  //0x6A9EAA  加 static：测试版 6B0A3D 是 LawnApp.obj 的 static 资料（PDB：S_LDATA32）
bool gFastMo = false;  //0x6A9EAB
LawnApp* gLawnApp = NULL;  //0x6A9EC0
static int gSlowMoCounter = 0;  //0x6A9EC4  加 static：测试版 6B0A44 是 LawnApp.obj 的 static 资料

// 以下 5 个表上游写在 TodFoley.cpp、TodParticle.cpp、Reanimator.cpp、Trail.cpp、TodStringFile.cpp；测试版 map 都在 LawnApp.obj（6A6690、6A7BB0、6A7F00、6A85A8、6A85B0；gLawnStringFormats 的动态初始化 ??__EgLawnStringFormats 也在 LawnApp.obj）；1051 的 69FAD0、6A0FF0、6A1340、6A19F4 在 LawnCommon 的 gLawnEditWidgetColors（69FA80）与 GameButton 的颜色表（～6A1A47）之间＝LawnApp 的资料范围；次序照测试版（1051 前四个同序）
FoleyParams gLawnFoleyParamArray[(int)FoleyType::NUM_FOLEY] = {  //0x69FAD0
	{ FoleyType::FOLEY_SUN,                     10.0f,  { &Sexy::SOUND_POINTS}, 0U },
	{ FoleyType::FOLEY_SPLAT,                   10.0f,  { &Sexy::SOUND_SPLAT, &Sexy::SOUND_SPLAT2, &Sexy::SOUND_SPLAT3}, 0U },
	{ FoleyType::FOLEY_LAWNMOWER,               10.0f,  { &Sexy::SOUND_LAWNMOWER}, 0U },
	{ FoleyType::FOLEY_THROW,                   10.0f,  { &Sexy::SOUND_THROW, &Sexy::SOUND_THROW, &Sexy::SOUND_THROW, &Sexy::SOUND_THROW2 }, 0U },
	{ FoleyType::FOLEY_SPAWN_SUN,               10.0f,  { &Sexy::SOUND_THROW}, 0U },
	{ FoleyType::FOLEY_CHOMP,                   0.0f,   { &Sexy::SOUND_CHOMP, &Sexy::SOUND_CHOMP2}, 0U },
	{ FoleyType::FOLEY_CHOMP_SOFT,              4.0f,   { &Sexy::SOUND_CHOMPSOFT}, 0U },
	{ FoleyType::FOLEY_PLANT,                   0.0f,   { &Sexy::SOUND_PLANT, &Sexy::SOUND_PLANT2}, 0U },
	{ FoleyType::FOLEY_USE_SHOVEL,              0.0f,   { &Sexy::SOUND_PLANT2}, 0U },
	{ FoleyType::FOLEY_DROP,                    0.0f,   { &Sexy::SOUND_TAP2}, 0U },
	{ FoleyType::FOLEY_BLEEP,                   0.0f,   { &Sexy::SOUND_BLEEP}, 0U },
	{ FoleyType::FOLEY_GROAN,                   0.0f,   { &Sexy::SOUND_GROAN, &Sexy::SOUND_GROAN2, &Sexy::SOUND_GROAN3, &Sexy::SOUND_GROAN4, &Sexy::SOUND_GROAN5, &Sexy::SOUND_GROAN6 }, 0U },
	{ FoleyType::FOLEY_BRAINS,                  0.0f,   { &Sexy::SOUND_GROAN, &Sexy::SOUND_GROAN2, &Sexy::SOUND_GROAN3, &Sexy::SOUND_GROAN4, &Sexy::SOUND_GROAN5, &Sexy::SOUND_GROAN6, &Sexy::SOUND_SUKHBIR4, &Sexy::SOUND_SUKHBIR5, &Sexy::SOUND_SUKHBIR6 }, 0U },
	{ FoleyType::FOLEY_SUKHBIR,                 0.0f,   { &Sexy::SOUND_GROAN, &Sexy::SOUND_GROAN2, &Sexy::SOUND_GROAN3, &Sexy::SOUND_GROAN4, &Sexy::SOUND_GROAN5, &Sexy::SOUND_GROAN6, &Sexy::SOUND_SUKHBIR, &Sexy::SOUND_SUKHBIR2, &Sexy::SOUND_SUKHBIR3 }, 0U },
	{ FoleyType::FOLEY_JACKINTHEBOX,            0.0f,   { &Sexy::SOUND_JACKINTHEBOX}, 7U },
	{ FoleyType::FOLEY_ART_CHALLENGE,           0.0f,   { &Sexy::SOUND_DIAMOND}, 0U },
	{ FoleyType::FOLEY_ZAMBONI,                 5.0f,   { &Sexy::SOUND_ZAMBONI}, 0U },
	{ FoleyType::FOLEY_THUNDER,                 10.0f,  { &Sexy::SOUND_THUNDER}, 0U },
	{ FoleyType::FOLEY_FROZEN,                  0.0f,   { &Sexy::SOUND_FROZEN}, 0U },
	{ FoleyType::FOLEY_ZOMBIESPLASH,            10.0f,  { &Sexy::SOUND_PLANT_WATER, &Sexy::SOUND_ZOMBIE_ENTERING_WATER}, 0U },
	{ FoleyType::FOLEY_BOWLINGIMPACT,           -3.0f,  { &Sexy::SOUND_BOWLINGIMPACT}, 0U },
	{ FoleyType::FOLEY_SQUISH,                  0.0f,   { &Sexy::SOUND_CHOMP, &Sexy::SOUND_CHOMP2}, 0U },
	{ FoleyType::FOLEY_TIRE_POP,                0.0f,   { &Sexy::SOUND_BALLOON_POP}, 0U },
	{ FoleyType::FOLEY_EXPLOSION,               0.0f,   { &Sexy::SOUND_EXPLOSION}, 0U },
	{ FoleyType::FOLEY_SLURP,                   2.0f,   { &Sexy::SOUND_SLURP}, 0U },
	{ FoleyType::FOLEY_LIMBS_POP,               10.0f,  { &Sexy::SOUND_LIMBS_POP}, 0U },
	{ FoleyType::FOLEY_POGO_ZOMBIE,             4.0f,   { &Sexy::SOUND_POGO_ZOMBIE}, 0U },
	{ FoleyType::FOLEY_SNOW_PEA_SPARKLES,       10.0f,  { &Sexy::SOUND_SNOW_PEA_SPARKLES}, 0U },
	{ FoleyType::FOLEY_ZOMBIE_FALLING,          10.0f,  { &Sexy::SOUND_ZOMBIE_FALLING_1, &Sexy::SOUND_ZOMBIE_FALLING_2}, 0U },
	{ FoleyType::FOLEY_PUFF,                    10.0f,  { &Sexy::SOUND_PUFF}, 0U },
	{ FoleyType::FOLEY_FUME,                    10.0f,  { &Sexy::SOUND_FUME}, 0U },
	{ FoleyType::FOLEY_COIN,                    10.0f,  { &Sexy::SOUND_COIN}, 0U },
	{ FoleyType::FOLEY_KERNEL_SPLAT,            10.0f,  { &Sexy::SOUND_KERNELPULT, &Sexy::SOUND_KERNELPULT2}, 0U },
	{ FoleyType::FOLEY_DIGGER,                  0.0f,   { &Sexy::SOUND_DIGGER_ZOMBIE}, 7U },
	{ FoleyType::FOLEY_JACK_SURPRISE,           1.0f,   { &Sexy::SOUND_JACK_SURPRISE, &Sexy::SOUND_JACK_SURPRISE, &Sexy::SOUND_JACK_SURPRISE2}, 0U },
	{ FoleyType::FOLEY_VASE_BREAKING,           -5.0f,  { &Sexy::SOUND_VASE_BREAKING}, 0U },
	{ FoleyType::FOLEY_POOL_CLEANER,            2.0f,   { &Sexy::SOUND_POOL_CLEANER}, 0U },
	{ FoleyType::FOLEY_BASKETBALL,              10.0f,  { &Sexy::SOUND_BASKETBALL}, 0U },
	{ FoleyType::FOLEY_IGNITE,                  5.0f,   { &Sexy::SOUND_IGNITE, &Sexy::SOUND_IGNITE, &Sexy::SOUND_IGNITE, &Sexy::SOUND_IGNITE2}, 0U },
	{ FoleyType::FOLEY_FIREPEA,                 10.0f,  { &Sexy::SOUND_FIREPEA}, 0U },
	{ FoleyType::FOLEY_THUMP,                   2.0f,   { &Sexy::SOUND_GARGANTUAR_THUMP}, 0U },
	{ FoleyType::FOLEY_SQUASH_HMM,              2.0f,   { &Sexy::SOUND_SQUASH_HMM, &Sexy::SOUND_SQUASH_HMM, &Sexy::SOUND_SQUASH_HMM2}, 0U },
	{ FoleyType::FOLEY_MAGNETSHROOM,            2.0f,   { &Sexy::SOUND_MAGNETSHROOM}, 0U },
	{ FoleyType::FOLEY_BUTTER,                  2.0f,   { &Sexy::SOUND_BUTTER}, 0U },
	{ FoleyType::FOLEY_BUNGEE_SCREAM,           2.0f,   { &Sexy::SOUND_BUNGEE_SCREAM, &Sexy::SOUND_BUNGEE_SCREAM2, &Sexy::SOUND_BUNGEE_SCREAM3}, 0U },
	{ FoleyType::FOLEY_BOSS_EXPLOSION_SMALL,    2.0f,   { &Sexy::SOUND_EXPLOSION}, 0U },
	{ FoleyType::FOLEY_SHIELD_HIT,              10.0f,  { &Sexy::SOUND_SHIELDHIT, &Sexy::SOUND_SHIELDHIT2}, 0U },
	{ FoleyType::FOLEY_SWING,                   2.0f,   { &Sexy::SOUND_SWING}, 0U },
	{ FoleyType::FOLEY_BONK,                    2.0f,   { &Sexy::SOUND_BONK}, 0U },
	{ FoleyType::FOLEY_RAIN,                    0.0f,   { &Sexy::SOUND_RAIN}, 5U },
	{ FoleyType::FOLEY_DOLPHIN_BEFORE_JUMPING,  0.0f,   { &Sexy::SOUND_DOLPHIN_BEFORE_JUMPING}, 0U },
	{ FoleyType::FOLEY_DOLPHIN_APPEARS,         0.0f,   { &Sexy::SOUND_DOLPHIN_APPEARS}, 0U },
	{ FoleyType::FOLEY_PLANT_WATER,             0.0f,   { &Sexy::SOUND_PLANT_WATER}, 0U },
	{ FoleyType::FOLEY_ZOMBIE_ENTERING_WATER,   0.0f,   { &Sexy::SOUND_ZOMBIE_ENTERING_WATER}, 0U },
	{ FoleyType::FOLEY_GRAVEBUSTERCHOMP,        0.0f,   { &Sexy::SOUND_GRAVEBUSTERCHOMP}, 4U },
	{ FoleyType::FOLEY_CHERRYBOMB,              0.0f,   { &Sexy::SOUND_CHERRYBOMB}, 0U },
	{ FoleyType::FOLEY_JALAPENO_IGNITE,         0.0f,   { &Sexy::SOUND_JALAPENO}, 0U },
	{ FoleyType::FOLEY_REVERSE_EXPLOSION,       0.0f,   { &Sexy::SOUND_REVERSE_EXPLOSION}, 0U },
	{ FoleyType::FOLEY_PLASTIC_HIT,             5.0f,   { &Sexy::SOUND_PLASTICHIT, &Sexy::SOUND_PLASTICHIT2}, 0U },
	{ FoleyType::FOLEY_WINMUSIC,                0.0f,   { &Sexy::SOUND_WINMUSIC}, 8U },
	{ FoleyType::FOLEY_BALLOONINFLATE,          10.0f,  { &Sexy::SOUND_BALLOONINFLATE}, 0U },
	{ FoleyType::FOLEY_BIGCHOMP,                -2.0f,  { &Sexy::SOUND_BIGCHOMP}, 0U },
	{ FoleyType::FOLEY_MELONIMPACT,             -5.0f,  { &Sexy::SOUND_MELONIMPACT, &Sexy::SOUND_MELONIMPACT2}, 0U },
	{ FoleyType::FOLEY_PLANTGROW,               -2.0f,  { &Sexy::SOUND_PLANTGROW}, 0U },
	{ FoleyType::FOLEY_SHOOP,                   -5.0f,  { &Sexy::SOUND_SHOOP}, 0U },
	{ FoleyType::FOLEY_JUICY,                   2.0f,   { &Sexy::SOUND_JUICY}, 0U },
	{ FoleyType::FOLEY_NEWSPAPER_RARRGH,        -2.0f,  { &Sexy::SOUND_NEWSPAPER_RARRGH, &Sexy::SOUND_NEWSPAPER_RARRGH2, &Sexy::SOUND_NEWSPAPER_RARRGH2}, 0U },
	{ FoleyType::FOLEY_NEWSPAPER_RIP,           -2.0f,  { &Sexy::SOUND_NEWSPAPER_RIP}, 0U },
	{ FoleyType::FOLEY_FLOOP,                   0.0f,   { &Sexy::SOUND_FLOOP}, 0U },
	{ FoleyType::FOLEY_COFFEE,                  0.0f,   { &Sexy::SOUND_COFFEE}, 0U },
	{ FoleyType::FOLEY_LOWGROAN,               2.0f,   { &Sexy::SOUND_LOWGROAN, &Sexy::SOUND_LOWGROAN2}, 0U },
	{ FoleyType::FOLEY_PRIZE,                   0.0f,   { &Sexy::SOUND_PRIZE}, 0U },
	{ FoleyType::FOLEY_YUCK,                    1.0f,   { &Sexy::SOUND_YUCK, &Sexy::SOUND_YUCK, &Sexy::SOUND_YUCK2}, 0U },
	{ FoleyType::FOLEY_UMBRELLA,                2.0f,   { &Sexy::SOUND_THROW2}, 0U },
	{ FoleyType::FOLEY_GRASSSTEP,               2.0f,   { &Sexy::SOUND_GRASSSTEP}, 0U },
	{ FoleyType::FOLEY_SHOVEL,                  5.0f,   { &Sexy::SOUND_SHOVEL}, 0U },
	{ FoleyType::FOLEY_COBLAUNCH,              10.0f,  { &Sexy::SOUND_COBLAUNCH}, 0U },
	{ FoleyType::FOLEY_WATERING,                10.0f,  { &Sexy::SOUND_WATERING}, 0U },
	{ FoleyType::FOLEY_POLEVAULT,               5.0f,   { &Sexy::SOUND_POLEVAULT}, 0U },
	{ FoleyType::FOLEY_GRAVESTONE_RUMBLE,       10.0f,  { &Sexy::SOUND_GRAVESTONE_RUMBLE}, 0U },
	{ FoleyType::FOLEY_DIRT_RISE,               5.0f,   { &Sexy::SOUND_DIRT_RISE}, 0U },
	{ FoleyType::FOLEY_FERTILIZER,              0.0f,   { &Sexy::SOUND_FERTILIZER}, 0U },
	{ FoleyType::FOLEY_PORTAL,                  0.0f,   { &Sexy::SOUND_PORTAL}, 0U },
	{ FoleyType::FOLEY_WAKEUP,                  0.0f,   { &Sexy::SOUND_WAKEUP}, 0U },
	{ FoleyType::FOLEY_BUGSPRAY,                3.0f,   { &Sexy::SOUND_BUGSPRAY}, 0U },  // [1051] mPitchRange 原为 0.0f（0x6A0BE4）
	{ FoleyType::FOLEY_SCREAM,                  0.0f,   { &Sexy::SOUND_SCREAM}, 0U },
	{ FoleyType::FOLEY_PAPER,                   0.0f,   { &Sexy::SOUND_PAPER}, 0U },
	{ FoleyType::FOLEY_MONEYFALLS,              0.0f,   { &Sexy::SOUND_MONEYFALLS}, 0U },
	{ FoleyType::FOLEY_IMP,                     5.0f,   { &Sexy::SOUND_IMP, &Sexy::SOUND_IMP2}, 0U },
	{ FoleyType::FOLEY_HYDRAULIC_SHORT,         3.0f,   { &Sexy::SOUND_HYDRAULIC_SHORT}, 0U },
	{ FoleyType::FOLEY_HYDRAULIC,               0.0f,   { &Sexy::SOUND_HYDRAULIC}, 0U },
	{ FoleyType::FOLEY_GARGANTUDEATH,           3.0f,   { &Sexy::SOUND_GARGANTUDEATH}, 0U },
	{ FoleyType::FOLEY_CERAMIC,                 0.0f,   { &Sexy::SOUND_CERAMIC}, 0U },
	{ FoleyType::FOLEY_BOSSBOULDERATTACK,     0.0f,   { &Sexy::SOUND_BOSSBOULDERATTACK}, 0U },
	{ FoleyType::FOLEY_CHIME,                   0.0f,   { &Sexy::SOUND_CHIME}, 0U },
	{ FoleyType::FOLEY_CRAZYDAVESHORT,        0.0f,   { &Sexy::SOUND_CRAZYDAVESHORT1, &Sexy::SOUND_CRAZYDAVESHORT2, &Sexy::SOUND_CRAZYDAVESHORT3}, 16U },
	{ FoleyType::FOLEY_CRAZYDAVELONG,         0.0f,   { &Sexy::SOUND_CRAZYDAVELONG1, &Sexy::SOUND_CRAZYDAVELONG2, &Sexy::SOUND_CRAZYDAVELONG3}, 16U },
	{ FoleyType::FOLEY_CRAZYDAVEEXTRALONG,   0.0f,   { &Sexy::SOUND_CRAZYDAVEEXTRALONG1, &Sexy::SOUND_CRAZYDAVEEXTRALONG2, &Sexy::SOUND_CRAZYDAVEEXTRALONG3}, 16U },
	{ FoleyType::FOLEY_CRAZYDAVECRAZY,        0.0f,   { &Sexy::SOUND_CRAZYDAVECRAZY}, 0U },
	{ FoleyType::FOLEY_PHONOGRAPH,              0.0f,   { &Sexy::SOUND_PHONOGRAPH}, 0U },
	{ FoleyType::FOLEY_DANCER,                  0.0f,   { &Sexy::SOUND_DANCER}, 6U },
	{ FoleyType::FOLEY_FINALFANFARE,           0.0f,   { &Sexy::SOUND_FINALFANFARE}, 0U },
	{ FoleyType::FOLEY_CRAZYDAVESCREAM,       0.0f,   { &Sexy::SOUND_CRAZYDAVESCREAM}, 0U },
	{ FoleyType::FOLEY_CRAZYDAVESCREAM2,     0.0f,   { &Sexy::SOUND_CRAZYDAVESCREAM2}, 0U }
};

ParticleParams gLawnParticleArray[(int)ParticleEffect::NUM_PARTICLES] = {
	{ ParticleEffect::PARTICLE_MELONSPLASH, "particles\\MelonImpact.xml" },
	{ ParticleEffect::PARTICLE_WINTERMELON, "particles\\WinterMelonImpact.xml" },
	{ ParticleEffect::PARTICLE_FUMECLOUD, "particles\\FumeCloud.xml" },
	{ ParticleEffect::PARTICLE_POPCORNSPLASH, "particles\\PopcornSplash.xml" },
	{ ParticleEffect::PARTICLE_POWIE, "particles\\Powie.xml" },
	{ ParticleEffect::PARTICLE_JACKEXPLODE, "particles\\JackExplode.xml" },
	{ ParticleEffect::PARTICLE_ZOMBIE_HEAD, "particles\\ZombieHead.xml" },
	{ ParticleEffect::PARTICLE_ZOMBIE_ARM, "particles\\ZombieArm.xml" },
	{ ParticleEffect::PARTICLE_ZOMBIE_TRAFFIC_CONE, "particles\\ZombieTrafficCone.xml" },
	{ ParticleEffect::PARTICLE_ZOMBIE_PAIL, "particles\\ZombiePail.xml" },
	{ ParticleEffect::PARTICLE_ZOMBIE_HELMET, "particles\\ZombieHelmet.xml" },
	{ ParticleEffect::PARTICLE_ZOMBIE_FLAG, "particles\\ZombieFlag.xml" },
	{ ParticleEffect::PARTICLE_ZOMBIE_DOOR, "particles\\ZombieDoor.xml" },
	{ ParticleEffect::PARTICLE_ZOMBIE_NEWSPAPER, "particles\\ZombieNewspaper.xml" },
	{ ParticleEffect::PARTICLE_ZOMBIE_HEADLIGHT, "particles\\ZombieHeadLight.xml" },
	{ ParticleEffect::PARTICLE_POW, "particles\\Pow.xml" },
	{ ParticleEffect::PARTICLE_ZOMBIE_POGO, "particles\\ZombiePogo.xml" },
	{ ParticleEffect::PARTICLE_ZOMBIE_NEWSPAPER_HEAD, "particles\\ZombieNewspaperHead.xml" },
	{ ParticleEffect::PARTICLE_ZOMBIE_BALLOON_HEAD, "particles\\ZombieBalloonHead.xml" },
	{ ParticleEffect::PARTICLE_SOD_ROLL, "particles\\SodRoll.xml" },
	{ ParticleEffect::PARTICLE_GRAVE_STONE_RISE, "particles\\GraveStoneRise.xml" },
	{ ParticleEffect::PARTICLE_PLANTING, "particles\\Planting.xml" },
	{ ParticleEffect::PARTICLE_PLANTING_POOL, "particles\\PlantingPool.xml" },
	{ ParticleEffect::PARTICLE_ZOMBIE_RISE, "particles\\ZombieRise.xml" },
	{ ParticleEffect::PARTICLE_GRAVE_BUSTER, "particles\\GraveBuster.xml" },
	{ ParticleEffect::PARTICLE_GRAVE_BUSTER_DIE, "particles\\GraveBusterDie.xml" },
	{ ParticleEffect::PARTICLE_POOL_SPLASH, "particles\\PoolSplash.xml" },
	{ ParticleEffect::PARTICLE_ICE_SPARKLE, "particles\\IceSparkle.xml" },
	{ ParticleEffect::PARTICLE_SEED_PACKET, "particles\\SeedPacket.xml" },
	{ ParticleEffect::PARTICLE_TALL_NUT_BLOCK, "particles\\TallNutBlock.xml" },
	{ ParticleEffect::PARTICLE_DOOM, "particles\\Doom.xml" },
	{ ParticleEffect::PARTICLE_DIGGER_RISE, "particles\\DiggerRise.xml" },
	{ ParticleEffect::PARTICLE_DIGGER_TUNNEL, "particles\\DiggerTunnel.xml" },
	{ ParticleEffect::PARTICLE_DANCER_RISE, "particles\\DancerRise.xml" },
	{ ParticleEffect::PARTICLE_POOL_SPARKLY, "particles\\PoolSparkly.xml" },
	{ ParticleEffect::PARTICLE_WALLNUT_EAT_SMALL, "particles\\WallnutEatSmall.xml" },
	{ ParticleEffect::PARTICLE_WALLNUT_EAT_LARGE, "particles\\WallnutEatLarge.xml" },
	{ ParticleEffect::PARTICLE_PEA_SPLAT, "particles\\PeaSplat.xml" },
	{ ParticleEffect::PARTICLE_BUTTER_SPLAT, "particles\\ButterSplat.xml" },
	{ ParticleEffect::PARTICLE_CABBAGE_SPLAT, "particles\\CabbageSplat.xml" },
	{ ParticleEffect::PARTICLE_PUFF_SPLAT, "particles\\PuffSplat.xml" },
	{ ParticleEffect::PARTICLE_STAR_SPLAT, "particles\\StarSplat.xml" },
	{ ParticleEffect::PARTICLE_ICE_TRAP, "particles\\IceTrap.xml" },
	{ ParticleEffect::PARTICLE_SNOWPEA_SPLAT, "particles\\SnowPeaSplat.xml" },
	{ ParticleEffect::PARTICLE_SNOWPEA_PUFF, "particles\\SnowPeaPuff.xml" },
	{ ParticleEffect::PARTICLE_SNOWPEA_TRAIL, "particles\\SnowPeaTrail.xml" },
	{ ParticleEffect::PARTICLE_LANTERN_SHINE, "particles\\LanternShine.xml" },
	{ ParticleEffect::PARTICLE_SEED_PACKET_PICKUP, "particles\\Award.xml" },
	{ ParticleEffect::PARTICLE_POTATO_MINE, "particles\\PotatoMine.xml" },
	{ ParticleEffect::PARTICLE_POTATO_MINE_RISE, "particles\\PotatoMineRise.xml" },
	{ ParticleEffect::PARTICLE_PUFFSHROOM_TRAIL, "particles\\PuffShroomTrail.xml" },
	{ ParticleEffect::PARTICLE_PUFFSHROOM_MUZZLE, "particles\\PuffShroomMuzzle.xml" },
	{ ParticleEffect::PARTICLE_SEED_PACKET_FLASH, "particles\\SeedPacketFlash.xml" },
	{ ParticleEffect::PARTICLE_WHACK_A_ZOMBIE_RISE, "particles\\WhackAZombieRise.xml" },
	{ ParticleEffect::PARTICLE_ZOMBIE_LADDER, "particles\\ZombieLadder.xml" },
	{ ParticleEffect::PARTICLE_UMBRELLA_REFLECT, "particles\\UmbrellaReflect.xml" },
	{ ParticleEffect::PARTICLE_SEED_PACKET_PICK, "particles\\SeedPacketPick.xml" },
	{ ParticleEffect::PARTICLE_ICE_TRAP_ZOMBIE, "particles\\IceTrapZombie.xml" },
	{ ParticleEffect::PARTICLE_ICE_TRAP_RELEASE, "particles\\IceTrapRelease.xml" },
	{ ParticleEffect::PARTICLE_ZAMBONI_SMOKE, "particles\\ZamboniSmoke.xml" },
	{ ParticleEffect::PARTICLE_GLOOMCLOUD, "particles\\GloomCloud.xml" },
	{ ParticleEffect::PARTICLE_ZOMBIE_POGO_HEAD, "particles\\ZombiePogoHead.xml" },
	{ ParticleEffect::PARTICLE_ZAMBONI_TIRE, "particles\\ZamboniTire.xml" },
	{ ParticleEffect::PARTICLE_ZAMBONI_EXPLOSION, "particles\\ZamboniExplosion.xml" },
	{ ParticleEffect::PARTICLE_ZAMBONI_EXPLOSION2, "particles\\ZamboniExplosion2.xml" },
	{ ParticleEffect::PARTICLE_CATAPULT_EXPLOSION, "particles\\CatapultExplosion.xml" },
	{ ParticleEffect::PARTICLE_MOWER_CLOUD, "particles\\MowerCloud.xml" },
	{ ParticleEffect::PARTICLE_BOSS_ICE_BALL, "particles\\BossIceBallTrail.xml" },
	{ ParticleEffect::PARTICLE_BLASTMARK, "particles\\BlastMark.xml" },
	{ ParticleEffect::PARTICLE_COIN_PICKUP_ARROW, "particles\\CoinPickupArrow.xml" },
	{ ParticleEffect::PARTICLE_PRESENT_PICKUP, "particles\\PresentPickup.xml" },
	{ ParticleEffect::PARTICLE_IMITATER_MORPH, "particles\\ImitaterMorph.xml" },
	{ ParticleEffect::PARTICLE_MOWERED_ZOMBIE_HEAD, "particles\\MoweredZombieHead.xml" },
	{ ParticleEffect::PARTICLE_MOWERED_ZOMBIE_ARM, "particles\\MoweredZombieArm.xml" },
	{ ParticleEffect::PARTICLE_ZOMBIE_HEAD_POOL, "particles\\ZombieHeadPool.xml" },
	{ ParticleEffect::PARTICLE_ZOMBIE_BOSS_FIREBALL, "particles\\Zombie_boss_fireball.xml" },
	{ ParticleEffect::PARTICLE_FIREBALL_DEATH, "particles\\FireballDeath.xml" },
	{ ParticleEffect::PARTICLE_ICEBALL_DEATH, "particles\\IceballDeath.xml" },
	{ ParticleEffect::PARTICLE_ICEBALL_TRAIL, "particles\\Iceball_Trail.xml" },
	{ ParticleEffect::PARTICLE_FIREBALL_TRAIL, "particles\\Fireball_Trail.xml" },
	{ ParticleEffect::PARTICLE_BOSS_EXPLOSION, "particles\\BossExplosion.xml" },
	{ ParticleEffect::PARTICLE_SCREEN_FLASH, "particles\\ScreenFlash.xml" },
	{ ParticleEffect::PARTICLE_TROPHY_SPARKLE, "particles\\TrophySparkle.xml" },
	{ ParticleEffect::PARTICLE_PORTAL_CIRCLE, "particles\\PortalCircle.xml" },
	{ ParticleEffect::PARTICLE_PORTAL_SQUARE, "particles\\PortalSquare.xml" },
	{ ParticleEffect::PARTICLE_POTTED_PLANT_GLOW, "particles\\PottedPlantGlow.xml" },
	{ ParticleEffect::PARTICLE_POTTED_WATER_PLANT_GLOW, "particles\\PottedWaterPlantGlow.xml" },
	{ ParticleEffect::PARTICLE_POTTED_ZEN_GLOW, "particles\\PottedZenGlow.xml" },
	{ ParticleEffect::PARTICLE_MIND_CONTROL, "particles\\MindControl.xml" },
	{ ParticleEffect::PARTICLE_VASE_SHATTER, "particles\\VaseShatter.xml" },
	{ ParticleEffect::PARTICLE_VASE_SHATTER_LEAF, "particles\\VaseShatterLeaf.xml" },
	{ ParticleEffect::PARTICLE_VASE_SHATTER_ZOMBIE, "particles\\VaseShatterZombie.xml" },
	{ ParticleEffect::PARTICLE_AWARD_PICKUP_ARROW, "particles\\AwardPickupArrow.xml" },
	{ ParticleEffect::PARTICLE_ZOMBIE_SEAWEED, "particles\\Zombie_seaweed.xml" },
	{ ParticleEffect::PARTICLE_ZOMBIE_MUSTACHE, "particles\\ZombieMustache.xml" },
	{ ParticleEffect::PARTICLE_ZOMBIE_FUTURE_GLASSES, "particles\\ZombieFutureGlasses.xml" },
	{ ParticleEffect::PARTICLE_PINATA, "particles\\Pinata.xml" },
	{ ParticleEffect::PARTICLE_DUST_SQUASH, "particles\\Dust_Squash.xml" },
	{ ParticleEffect::PARTICLE_DUST_FOOT, "particles\\Dust_Foot.xml" },
	{ ParticleEffect::PARTICLE_DAISY, "particles\\Daisy.xml" },
	{ ParticleEffect::PARTICLE_CREDIT_STROBE, "particles\\Credits_Strobe.xml" },
	{ ParticleEffect::PARTICLE_CREDITS_RAYSWIPE, "particles\\Credits_RaysWipe.xml" },
	{ ParticleEffect::PARTICLE_CREDITS_ZOMBIEHEADWIPE, "particles\\Credits_ZombieHeadWipe.xml" },
	{ ParticleEffect::PARTICLE_STARBURST, "particles\\Starburst.xml" },
	{ ParticleEffect::PARTICLE_CREDITS_FOG, "particles\\Credits_fog.xml" },
	{ ParticleEffect::PARTICLE_PERSENT_PICK_UP_ARROW, "particles\\UpsellArrow.xml" },
};  // 0x6A0FF0

ReanimationParams gLawnReanimationArray[(int)ReanimationType::NUM_REANIMS] = { //0x6A1340
	{ ReanimationType::REANIM_LOADBAR_SPROUT,                       "reanim\\LoadBar_sprout.reanim",                    1 },
	{ ReanimationType::REANIM_LOADBAR_ZOMBIEHEAD,                   "reanim\\LoadBar_Zombiehead.reanim",                1 },
	{ ReanimationType::REANIM_SODROLL,                              "reanim\\SodRoll.reanim",                           0 },
	{ ReanimationType::REANIM_FINAL_WAVE,                           "reanim\\FinalWave.reanim",                         1 },
	{ ReanimationType::REANIM_PEASHOOTER,                           "reanim\\PeaShooterSingle.reanim",                  0 },
	{ ReanimationType::REANIM_WALLNUT,                              "reanim\\Wallnut.reanim",                           0 },
	{ ReanimationType::REANIM_LILYPAD,                              "reanim\\Lilypad.reanim",                           0 },
	{ ReanimationType::REANIM_SUNFLOWER,                            "reanim\\SunFlower.reanim",                         0 },
	{ ReanimationType::REANIM_LAWNMOWER,                            "reanim\\LawnMower.reanim",                         0 },
	{ ReanimationType::REANIM_READYSETPLANT,                        "reanim\\StartReadySetPlant.reanim",                1 },
	{ ReanimationType::REANIM_CHERRYBOMB,                           "reanim\\CherryBomb.reanim",                        0 },
	{ ReanimationType::REANIM_SQUASH,                               "reanim\\Squash.reanim",                            0 },
	{ ReanimationType::REANIM_DOOMSHROOM,                           "reanim\\DoomShroom.reanim",                        0 },
	{ ReanimationType::REANIM_SNOWPEA,                              "reanim\\SnowPea.reanim",                           0 },
	{ ReanimationType::REANIM_REPEATER,                             "reanim\\PeaShooter.reanim",                        0 },
	{ ReanimationType::REANIM_SUNSHROOM,                            "reanim\\SunShroom.reanim",                         0 },
	{ ReanimationType::REANIM_TALLNUT,                              "reanim\\Tallnut.reanim",                           0 },
	{ ReanimationType::REANIM_FUMESHROOM,                           "reanim\\Fumeshroom.reanim",                        0 },
	{ ReanimationType::REANIM_PUFFSHROOM,                           "reanim\\Puffshroom.reanim",                        0 },
	{ ReanimationType::REANIM_HYPNOSHROOM,                          "reanim\\Hypnoshroom.reanim",                       0 },
	{ ReanimationType::REANIM_CHOMPER,                              "reanim\\Chomper.reanim",                           0 },
	{ ReanimationType::REANIM_ZOMBIE,                               "reanim\\Zombie.reanim",                            0 },
	{ ReanimationType::REANIM_SUN,                                  "reanim\\Sun.reanim",                               0 },
	{ ReanimationType::REANIM_POTATOMINE,                           "reanim\\PotatoMine.reanim",                        0 },
	{ ReanimationType::REANIM_SPIKEWEED,                            "reanim\\Caltrop.reanim",                           0 },
	{ ReanimationType::REANIM_SPIKEROCK,                            "reanim\\SpikeRock.reanim",                         0 },
	{ ReanimationType::REANIM_THREEPEATER,                          "reanim\\ThreePeater.reanim",                       0 },
	{ ReanimationType::REANIM_MARIGOLD,                             "reanim\\Marigold.reanim",                          0 },
	{ ReanimationType::REANIM_ICESHROOM,                            "reanim\\Iceshroom.reanim",                         0 },  // [1051] 档名原为 IceShroom.reanim（0x6A1494）
	{ ReanimationType::REANIM_ZOMBIE_FOOTBALL,                      "reanim\\Zombie_football.reanim",                   0 },
	{ ReanimationType::REANIM_ZOMBIE_NEWSPAPER,                     "reanim\\Zombie_paper.reanim",                      0 },
	{ ReanimationType::REANIM_ZOMBIE_ZAMBONI,                       "reanim\\Zombie_zamboni.reanim",                    0 },
	{ ReanimationType::REANIM_SPLASH,                               "reanim\\splash.reanim",                            0 },
	{ ReanimationType::REANIM_JALAPENO,                             "reanim\\Jalapeno.reanim",                          0 },
	{ ReanimationType::REANIM_JALAPENO_FIRE,                        "reanim\\fire.reanim",                              0 },
	{ ReanimationType::REANIM_COIN_SILVER,                          "reanim\\Coin_silver.reanim",                       0 },
	{ ReanimationType::REANIM_ZOMBIE_CHARRED,                       "reanim\\Zombie_charred.reanim",                    0 },
	{ ReanimationType::REANIM_ZOMBIE_CHARRED_IMP,                   "reanim\\Zombie_charred_imp.reanim",                0 },
	{ ReanimationType::REANIM_ZOMBIE_CHARRED_DIGGER,                "reanim\\Zombie_charred_digger.reanim",             0 },
	{ ReanimationType::REANIM_ZOMBIE_CHARRED_ZAMBONI,               "reanim\\Zombie_charred_zamboni.reanim",            0 },
	{ ReanimationType::REANIM_ZOMBIE_CHARRED_CATAPULT,              "reanim\\Zombie_charred_catapult.reanim",           0 },
	{ ReanimationType::REANIM_ZOMBIE_CHARRED_GARGANTUAR,            "reanim\\Zombie_charred_gargantuar.reanim",         0 },
	{ ReanimationType::REANIM_SCRAREYSHROOM,                        "reanim\\ScaredyShroom.reanim",                     0 },
	{ ReanimationType::REANIM_PUMPKIN,                              "reanim\\Pumpkin.reanim",                           0 },
	{ ReanimationType::REANIM_PLANTERN,                             "reanim\\Plantern.reanim",                          0 },
	{ ReanimationType::REANIM_TORCHWOOD,                            "reanim\\Torchwood.reanim",                         0 },
	{ ReanimationType::REANIM_SPLITPEA,                             "reanim\\SplitPea.reanim",                          0 },
	{ ReanimationType::REANIM_SEASHROOM,                            "reanim\\SeaShroom.reanim",                         0 },
	{ ReanimationType::REANIM_BLOVER,                               "reanim\\Blover.reanim",                            0 },
	{ ReanimationType::REANIM_FLOWER_POT,                           "reanim\\Pot.reanim",                               0 },
	{ ReanimationType::REANIM_CACTUS,                               "reanim\\Cactus.reanim",                            0 },
	{ ReanimationType::REANIM_DANCER,                               "reanim\\Zombie_Jackson.reanim",                    0 },
	{ ReanimationType::REANIM_TANGLEKELP,                           "reanim\\Tanglekelp.reanim",                        0 },
	{ ReanimationType::REANIM_STARFRUIT,                            "reanim\\Starfruit.reanim",                         0 },
	{ ReanimationType::REANIM_POLEVAULTER,                          "reanim\\Zombie_polevaulter.reanim",                0 },
	{ ReanimationType::REANIM_BALLOON,                              "reanim\\Zombie_balloon.reanim",                    0 },
	{ ReanimationType::REANIM_GARGANTUAR,                           "reanim\\Zombie_gargantuar.reanim",                 0 },
	{ ReanimationType::REANIM_IMP,                                  "reanim\\Zombie_imp.reanim",                        0 },
	{ ReanimationType::REANIM_DIGGER,                               "reanim\\Zombie_digger.reanim",                     0 },
	{ ReanimationType::REANIM_DIGGER_DIRT,                          "reanim\\Digger_rising_dirt.reanim",                0 },
	{ ReanimationType::REANIM_ZOMBIE_DOLPHINRIDER,                  "reanim\\Zombie_dolphinrider.reanim",               0 },
	{ ReanimationType::REANIM_POGO,                                 "reanim\\Zombie_pogo.reanim",                       0 },
	{ ReanimationType::REANIM_BACKUP_DANCER,                        "reanim\\Zombie_dancer.reanim",                     0 },
	{ ReanimationType::REANIM_BOBSLED,                              "reanim\\Zombie_bobsled.reanim",                    0 },
	{ ReanimationType::REANIM_JACKINTHEBOX,                         "reanim\\Zombie_jackbox.reanim",                    0 },
	{ ReanimationType::REANIM_SNORKEL,                              "reanim\\Zombie_snorkle.reanim",                    0 },
	{ ReanimationType::REANIM_BUNGEE,                               "reanim\\Zombie_bungi.reanim",                      0 },
	{ ReanimationType::REANIM_CATAPULT,                             "reanim\\Zombie_catapult.reanim",                   0 },
	{ ReanimationType::REANIM_LADDER,                               "reanim\\Zombie_ladder.reanim",                     0 },
	{ ReanimationType::REANIM_PUFF,                                 "reanim\\Puff.reanim",                              0 },
	{ ReanimationType::REANIM_SLEEPING,                             "reanim\\Z.reanim",                                 0 },
	{ ReanimationType::REANIM_GRAVE_BUSTER,                         "reanim\\Gravebuster.reanim",                       0 },
	{ ReanimationType::REANIM_ZOMBIES_WON,                          "reanim\\ZombiesWon.reanim",                        1 },
	{ ReanimationType::REANIM_MAGNETSHROOM,                         "reanim\\Magnetshroom.reanim",                      0 },
	{ ReanimationType::REANIM_BOSS,                                 "reanim\\Zombie_boss.reanim",                       1 },  // [1051] 旗标原为 0（0x6A16C0）
	{ ReanimationType::REANIM_CABBAGEPULT,                          "reanim\\Cabbagepult.reanim",                       0 },
	{ ReanimationType::REANIM_KERNELPULT,                           "reanim\\Cornpult.reanim",                          0 },
	{ ReanimationType::REANIM_MELONPULT,                            "reanim\\Melonpult.reanim",                         0 },
	{ ReanimationType::REANIM_COFFEEBEAN,                           "reanim\\Coffeebean.reanim",                        1 },
	{ ReanimationType::REANIM_UMBRELLALEAF,                         "reanim\\Umbrellaleaf.reanim",                      0 },
	{ ReanimationType::REANIM_GATLINGPEA,                           "reanim\\GatlingPea.reanim",                        0 },
	{ ReanimationType::REANIM_CATTAIL,                              "reanim\\Cattail.reanim",                           0 },
	{ ReanimationType::REANIM_GLOOMSHROOM,                          "reanim\\GloomShroom.reanim",                       0 },
	{ ReanimationType::REANIM_BOSS_ICEBALL,                         "reanim\\Zombie_boss_iceball.reanim",               1 },
	{ ReanimationType::REANIM_BOSS_FIREBALL,                        "reanim\\Zombie_boss_fireball.reanim",              1 },
	{ ReanimationType::REANIM_COBCANNON,                            "reanim\\CobCannon.reanim",                         0 },
	{ ReanimationType::REANIM_GARLIC,                               "reanim\\Garlic.reanim",                            0 },
	{ ReanimationType::REANIM_GOLD_MAGNET,                          "reanim\\GoldMagnet.reanim",                        0 },
	{ ReanimationType::REANIM_WINTER_MELON,                         "reanim\\WinterMelon.reanim",                       0 },
	{ ReanimationType::REANIM_TWIN_SUNFLOWER,                       "reanim\\TwinSunFlower.reanim",                     0 },  // [1051] 档名原为 TwinSunflower.reanim（0x6A1770）
	{ ReanimationType::REANIM_POOL_CLEANER,                         "reanim\\PoolCleaner.reanim",                       0 },
	{ ReanimationType::REANIM_ROOF_CLEANER,                         "reanim\\RoofCleaner.reanim",                       0 },
	{ ReanimationType::REANIM_FIRE_PEA,                             "reanim\\FirePea.reanim",                           0 },
	{ ReanimationType::REANIM_IMITATER,                             "reanim\\Imitater.reanim",                          0 },
	{ ReanimationType::REANIM_YETI,                                 "reanim\\Zombie_yeti.reanim",                       0 },
	{ ReanimationType::REANIM_BOSS_DRIVER,                          "reanim\\Zombie_Boss_driver.reanim",                0 },
	{ ReanimationType::REANIM_LAWN_MOWERED_ZOMBIE,                  "reanim\\LawnMoweredZombie.reanim",                 0 },
	{ ReanimationType::REANIM_CRAZY_DAVE,                           "reanim\\CrazyDave.reanim",                         1 },
	{ ReanimationType::REANIM_TEXT_FADE_ON,                         "reanim\\TextFadeOn.reanim",                        0 },
	{ ReanimationType::REANIM_HAMMER,                               "reanim\\Hammer.reanim",                            0 },
	{ ReanimationType::REANIM_SLOT_MACHINE_HANDLE,                  "reanim\\SlotMachine.reanim",                       0 },
	{ ReanimationType::REANIM_CREDITS_FOOTBALL,                     "reanim\\Credits_Football.reanim",                  1 },
	{ ReanimationType::REANIM_CREDITS_JACKBOX,                      "reanim\\Credits_Jackbox.reanim",                   1 },
	{ ReanimationType::REANIM_SELECTOR_SCREEN,                      "reanim\\SelectorScreen.reanim",                    3 },
	{ ReanimationType::REANIM_PORTAL_CIRCLE,                        "reanim\\Portal_Circle.reanim",                     0 },
	{ ReanimationType::REANIM_PORTAL_SQUARE,                        "reanim\\Portal_Square.reanim",                     0 },
	{ ReanimationType::REANIM_ZENGARDEN_SPROUT,                     "reanim\\ZenGarden_sprout.reanim",                  0 },
	{ ReanimationType::REANIM_ZENGARDEN_WATERINGCAN,                "reanim\\ZenGarden_wateringcan.reanim",             1 },
	{ ReanimationType::REANIM_ZENGARDEN_FERTILIZER,                 "reanim\\ZenGarden_fertilizer.reanim",              1 },
	{ ReanimationType::REANIM_ZENGARDEN_BUGSPRAY,                   "reanim\\ZenGarden_bugspray.reanim",                1 },
	{ ReanimationType::REANIM_ZENGARDEN_PHONOGRAPH,                 "reanim\\ZenGarden_phonograph.reanim",              1 },
	{ ReanimationType::REANIM_DIAMOND,                              "reanim\\Diamond.reanim",                           0 },
	{ ReanimationType::REANIM_ZOMBIE_HAND,                          "reanim\\Zombie_hand.reanim",                       1 },
	{ ReanimationType::REANIM_STINKY,                               "reanim\\Stinky.reanim",                            0 },
	{ ReanimationType::REANIM_RAKE,                                 "reanim\\Rake.reanim",                              0 },
	{ ReanimationType::REANIM_RAIN_CIRCLE,                          "reanim\\Rain_circle.reanim",                       0 },
	{ ReanimationType::REANIM_RAIN_SPLASH,                          "reanim\\Rain_splash.reanim",                       0 },
	{ ReanimationType::REANIM_ZOMBIE_SURPRISE,                      "reanim\\Zombie_surprise.reanim",                   0 },
	{ ReanimationType::REANIM_COIN_GOLD,                            "reanim\\Coin_gold.reanim",                         0 },
	{ ReanimationType::REANIM_TREE_OF_WISDOM,                         "reanim\\TreeOfWisdom.reanim",                      1 },
	{ ReanimationType::REANIM_TREE_OF_WISDOM_CLOUDS,                  "reanim\\TreeOfWisdomClouds.reanim",                1 },
	{ ReanimationType::REANIM_TREE_FOOD,                "reanim\\TreeFood.reanim",                          1 },
	{ ReanimationType::REANIM_CREDITS_MAIN,                         "reanim\\Credits_Main.reanim",                      3 },
	{ ReanimationType::REANIM_CREDITS_MAIN2,                        "reanim\\Credits_Main2.reanim",                     3 },
	{ ReanimationType::REANIM_CREDITS_MAIN3,                        "reanim\\Credits_Main3.reanim",                     3 },
	{ ReanimationType::REANIM_ZOMBIE_CREDITS_DANCE,                 "reanim\\Zombie_credits_dance.reanim",              0 },
	{ ReanimationType::REANIM_CREDITS_STAGE,                        "reanim\\Credits_stage.reanim",                     1 },
	{ ReanimationType::REANIM_CREDITS_BIGBRAIN,                     "reanim\\Credits_BigBrain.reanim",                  1 },
	{ ReanimationType::REANIM_CREDITS_FLOWER_PETALS,                "reanim\\Credits_Flower_petals.reanim",             1 },
	{ ReanimationType::REANIM_CREDITS_INFANTRY,                     "reanim\\Credits_Infantry.reanim",                  1 },
	{ ReanimationType::REANIM_CREDITS_THROAT,                       "reanim\\Credits_Throat.reanim",                    1 },
	{ ReanimationType::REANIM_CREDITS_CRAZYDAVE,                    "reanim\\Credits_CrazyDave.reanim",                 1 },
	{ ReanimationType::REANIM_CREDITS_BOSSDANCE,                    "reanim\\Credits_Bossdance.reanim",                 1 },
	{ ReanimationType::REANIM_ZOMBIE_CREDITS_SCREEN_DOOR,           "reanim\\Zombie_Credits_Screendoor.reanim",         1 },
	{ ReanimationType::REANIM_ZOMBIE_CREDITS_CONEHEAD,              "reanim\\Zombie_Credits_Conehead.reanim",           1 },
	{ ReanimationType::REANIM_CREDITS_ZOMBIEARMY1,                  "reanim\\Credits_ZombieArmy1.reanim",               1 },
	{ ReanimationType::REANIM_CREDITS_ZOMBIEARMY2,                  "reanim\\Credits_ZombieArmy2.reanim",               1 },
	{ ReanimationType::REANIM_CREDITS_TOMBSTONES,                   "reanim\\Credits_Tombstones.reanim",                1 },
	{ ReanimationType::REANIM_CREDITS_SOLARPOWER,                   "reanim\\Credits_SolarPower.reanim",                1 },
	{ ReanimationType::REANIM_CREDITS_ANYHOUR,                      "reanim\\Credits_Anyhour.reanim",                   3 },
	{ ReanimationType::REANIM_CREDITS_WEARETHEUNDEAD,               "reanim\\Credits_WeAreTheUndead.reanim",            1 },
	{ ReanimationType::REANIM_CREDITS_DISCOLIGHTS,                  "reanim\\Credits_DiscoLights.reanim",               1 },
	{ ReanimationType::REANIM_FLAG,                                 "reanim\\Zombie_FlagPole.reanim",                   0 },
};

TrailParams gLawnTrailArray[(int)TrailType::NUM_TRAILS] = { //0x6A19F4
	{ TrailType::TRAIL_ICE, "particles\\IceTrail.trail" }
};

// [1051] 原为 14 项、前 8 项写 Color(r, g, b, 255)。原版的静态初始化函数 64FF40 只初始化 12 项（6A5010～6A518F），
//        前 8 项调用三个参数的 Color（5643D0），后 4 项调用四个参数的（5643F0）；最后两项是 TodStringFile.cpp 的 gTodDefaultStringFormats（6A5190）
// [1051] 原为每项写 TodStringListFormat("NORMAL", NULL, Color(…), 0, 0U)（类有两个构造函数）。原版 64FF40 直接在数组元素上
//        构造 Color（mov eax,6A5018 / call 5643D0），没有暂时物件——是没有构造函数的聚合用大括号初始化
TodStringListFormat gLawnStringFormats[12] = {    //0x6A5010
	{ "NORMAL",           NULL,    Color(40,   50,     90),                0,      0U },
	{ "FLAVOR",           NULL,    Color(143,  67,     27),                0,      1U },
	{ "KEYWORD",          NULL,    Color(143,  67,     27),                0,      0U },
	{ "NOCTURNAL",        NULL,    Color(136,  50,     170),               0,      0U },
	{ "AQUATIC",          NULL,    Color(11,   161,    219),               0,      0U },
	{ "STAT",             NULL,    Color(204,  36,     29),                0,      0U },
	{ "METAL",            NULL,    Color(204,  36,     29),                0,      2U },
	{ "KEYMETAL",         NULL,    Color(143,  67,     27),                0,      2U },
	{ "SHORTLINE",        NULL,    Color(0,    0,      0,      0),         -9,     0U },
	{ "EXTRASHORTLINE",   NULL,    Color(0,    0,      0,      0),         -14,    0U },
	{ "CREDITS1",         NULL,    Color(0,    0,      0,      0),         3,      0U },
	{ "CREDITS2",         NULL,    Color(0,    0,      0,      0),         2,      0U }
};
const int gLawnStringFormatCount = 12;  // 上游写在 TodStringFile.cpp（int，没有 const）：测试版 map 的 ?gLawnStringFormatCount@@3HB（const int）在 LawnApp.obj 的 .rdata（0065DDD0）；1051 用到它的地方都是立即数（WinMain 44E911 mov [69DE4C],0Ch、AlmanacDialog 40373B cmp edi,6A51A4h）
// 成段的空行让断言落在测试版的行号上：TOD_ASSERT 把 __LINE__ 传进 TodAssertFailed，行号是测试版机器码的一部分（本档 7 处都对上）。没有断言的函数多半也照测试版行号表排，但 TryLoadGame、NewGame、UpdateCrazyDave 等十几个函数整个平移，WinMain、ButtonDepress、NeedPauseGame 等三十几个函数里面也有没对上的行。增删行数不影响 1051























//0x44E8A0
bool LawnGetCloseRequest()
{
	if (gLawnApp == NULL)
	{
		return false;
	}

	return gLawnApp->mCloseRequest;
}

bool LawnHasUsedCheatKeys()  //0x44E8C0
{
	if (gLawnApp && gLawnApp->mPlayerInfo)  // [1051] 原版最后是运算式写法：xor ecx,ecx; cmp [eax+0x308],ecx; setne cl; mov al,cl（0x44E8D3）
		return gLawnApp->mPlayerInfo->mHasUsedCheatKeys != 0;
	return false;



}

// 上游写在 main.cpp：测试版 map 在 LawnApp.obj（450C50）；1051 的 44E8F0 在 LawnHasUsedCheatKeys（44E8C0）与 LawnApp::LawnApp（44EAA0）之间
//0x44E8F0
int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPSTR lpCmdLine, int nCmdShow)
{
	// 测试版在这里还有一个调用：450C56 push "WinMain" / 450C5F call 50F280（空函数，名字读不出来，推测可能是 TodTraceMemory）。1051 没有留下它，所以不写


	TodStringListSetColors(gLawnStringFormats, gLawnStringFormatCount);
	gGetCurrentLevelName = LawnGetCurrentLevelName;
	gAppCloseRequest = LawnGetCloseRequest;
	gAppHasUsedCheatKeys = LawnHasUsedCheatKeys;
	gExtractResourcesByName = Sexy::ExtractResourcesByName;
	gLawnApp = new LawnApp();
	// [1051] 原为 mChangeDirTo = (…) ? ".." : ".";，函数最后有 return 0;。原版 44E9C2 先存布尔值、解构暂存字串，
	//        44EA29 再分两支 push 2,".." / push 1,"."；44EA88 结尾没有 xor eax,eax（回传值是 eax 里剩下的值）
	if (!Sexy::FileExists("properties\\resources.xml") && Sexy::FileExists("..\\properties\\resources.xml"))
		gLawnApp->mChangeDirTo = "..";
	else
		gLawnApp->mChangeDirTo = ".";
	gLawnApp->Init();
	gLawnApp->Start();
	gLawnApp->Shutdown();
	if (gLawnApp)
		delete gLawnApp;
	// 测试版第 521 行（450DE6）在这里还调用一个没有参数的空函数（推测可能是 TodMemoryDetectLeaks）。1051 没有留下它，所以不写


};













































































































































//0x44EAA0
LawnApp::LawnApp()
{
	mBoard = NULL;
	mGameSelector = NULL;
	mChallengeScreen = NULL;
	mSeedChooserScreen = NULL;
	mAwardScreen = NULL;
	mCreditScreen = NULL;
	mTitleScreen = NULL;
	mSoundSystem = NULL;
	mKonamiCheck = NULL;
	mMustacheCheck = NULL;
	mMoustacheCheck = NULL;
	mSuperMowerCheck = NULL;
	mSuperMowerCheck2 = NULL;
	mFutureCheck = NULL;
	mPinataCheck = NULL;
	mDanceCheck = NULL;
	mDaisyCheck = NULL;
	mSukhbirCheck = NULL;
	mMustacheMode = false;
	mSuperMowerMode = false;
	mFutureMode = false;
	mPinataMode = false;
	mDanceMode = false;
	mDaisyMode = false;
	mSukhbirMode = false;
	mGameScene = GameScenes::SCENE_LOADING;
	mPoolEffect = NULL;
	mZenGarden = NULL;
	mEffectSystem = NULL;
	mReanimatorCache = NULL;
	mCloseRequest = false;
	mWidth = BOARD_WIDTH;
	mHeight = BOARD_HEIGHT;
	mFullscreenBits = 32;
	mAppCounter = 0;
	mAppRandSeed = _time64(NULL);
	mTrialType = TrialType::TRIALTYPE_NONE;
	mDebugTrialLocked = false;
	mMuteSoundsForCutscene = false;
	mMusicVolume = 0.85;
	mSfxVolume = 0.85 * SOUND_EFFECT_VOLUME_FACTOR;  // [1051] 原为 0.5525。原版的常数是 0x3FE1AE1470000000＝0.5524999797344208，正好是 (double)0.65f * 0.85
	mAutoStartLoadingThread = false;
	mDebugKeysEnabled = false;
	mRegKey = "PopCap\\PlantsVsZombies";  // [1051] 原为 mProdName = "PopCap\\PlantsVsZombies"，而且没有设定 mRegKey
	mProdName = "PlantsVsZombies";  // [1051]
	std::string aTitleName = "Plants vs. Zombies";
#if defined(_DEBUG) || defined(BETA_BUILD)  // 原为 #ifdef _DEBUG；测试版也编了这一段；说明见档尾（BETA_BUILD 的区块）
	mTitle = StringToSexyStringFast(aTitleName + " BETA " + mProductVersion);  // 原为 aTitleName += " BETA "; aTitleName += mProductVersion; 两句，之后才是下面那一句；测试版 44D940 是两次 operator+、结果直接指派给 mTitle
#else
	mTitle = StringToSexyStringFast(aTitleName);
#endif
	mCustomCursorsEnabled = false;
	mPlayerInfo = NULL;
	mLastLevelStats = new LevelStats();
	mFirstTimeGameSelector = true;
	mGameMode = GameMode::GAMEMODE_ADVENTURE;
	mEasyPlantingCheat = false;
	mAutoEnable3D = true;
	Tod_SWTri_AddAllDrawTriFuncs();
	mLoadingZombiesThreadCompleted = true;
	mGamesPlayed = 0;
	mMaxExecutions = 0;
	mMaxPlays = 0;
	mMaxTime = 0;
	mCompletedLoadingThreadTasks = 0;
	mProfileMgr = new ProfileMgr();
	mRegisterResourcesLoaded = false;
	mTodCheatKeys = false;
	mCrazyDaveReanimID = ReanimationID::REANIMATIONID_NULL;
	mCrazyDaveState = CrazyDaveState::CRAZY_DAVE_OFF;
	mCrazyDaveBlinkCounter = 0;
	mCrazyDaveBlinkReanimID = ReanimationID::REANIMATIONID_NULL;
	mCrazyDaveMessageIndex = -1;
	mBigArrowCursor = LoadCursor(GetModuleHandle(NULL), MAKEINTRESOURCE(IDC_CURSOR1));
	mDRM = NULL;
}















































































































void LawnApp::BetaSubmit(bool theAskForComments)
{
	// 上游的本体是空的；1051 里没有这个函数。本体照测试版 451D20（2223 字节，测试版 LawnApp.cpp 第 851～961 行）的机器码写成：
	//        把 userdata 里的 *.txt／*.dmp／*.jpg 交给 BetaAddFile，请 BetaSupport 上传示范缓冲区，上传成功就删掉这些档。
	//        区域变数名照测试版 PDB（oldCount、aUploadFileList、aData、aHandle、aFileName、aUploading）；aResult、i、anItr 只在暂存器里。
#if defined(_DEBUG) || defined(BETA_BUILD)  // 说明见档尾（LawnApp::BetaSubmit）
	if (gIsPartnerBuild)
		return;




	if (mBetaSupport == NULL || mPlayingDemoBuffer)
		return;




	int oldCount = mUpdateCount;
	std::list<std::string> aUploadFileList;
	WIN32_FIND_DATAA aData;



	HANDLE aHandle = FindFirstFileA((GetAppDataFolder() + "userdata/*.txt").c_str(), &aData);
	if (aHandle != INVALID_HANDLE_VALUE)
	{
		do
		{
			std::string aFileName = GetAppDataFolder() + std::string("userdata/") + aData.cFileName;
			BetaAddFile(aUploadFileList, aFileName, aData.cFileName);
		}
		while (FindNextFileA(aHandle, &aData));

		FindClose(aHandle);
	}

	aHandle = FindFirstFileA((GetAppDataFolder() + "userdata/*.dmp").c_str(), &aData);
	if (aHandle != INVALID_HANDLE_VALUE)
	{
		do
		{
			std::string aFileName = GetAppDataFolder() + std::string("userdata/") + aData.cFileName;
			BetaAddFile(aUploadFileList, aFileName, aData.cFileName);
		}
		while (FindNextFileA(aHandle, &aData));

		FindClose(aHandle);
	}

	aHandle = FindFirstFileA((GetAppDataFolder() + "userdata/*.jpg").c_str(), &aData);
	if (aHandle != INVALID_HANDLE_VALUE)
	{
		do
		{
			std::string aFileName = GetAppDataFolder() + std::string("userdata/") + aData.cFileName;
			BetaAddFile(aUploadFileList, aFileName, aData.cFileName);
		}
		while (FindNextFileA(aHandle, &aData));

		FindClose(aHandle);
	}



	mRecordingDemoBuffer = true;
	mDemoBuffer.Clear();
	mDemoMarkerList.clear();

	TodTrace("Upload Started");
	bool aUploading = mBetaSupport->RequestDemoUpload("");

	if (theAskForComments)
	{
		mBetaSupport->RequestComments();
	}

	if (aUploading)
	{
		WinInetHTTPTransfer::EResult aResult;


		for (int i = 0; i < 1000; i++)
		{
			aResult = mBetaSupport->mWinInetHTTPTransfer.GetResultCode();

			if (aResult != WinInetHTTPTransfer::RESULT_NOT_COMPLETED && aResult != WinInetHTTPTransfer::RESULT_NOT_STARTED)
				break;


			Sleep(50);
		}

		if (aResult == WinInetHTTPTransfer::RESULT_DONE)
		{
			TodTrace("Upload Complete");
			for (std::list<std::string>::iterator anItr = aUploadFileList.begin(); anItr != aUploadFileList.end(); anItr++)
			{

				_unlink(anItr->c_str());
			}
		}
		else
		{
			TodTrace("Upload Failed %d", aResult);
		}
	}


	mUpdateCount = oldCount;
#endif
}

LawnApp::~LawnApp()  //0x44EDD0、0x44EDF0
{
	if (mBoard)
	{
		WriteCurrentUserConfig();
	}

	if (mBoard)
	{
		mBoardResult = BoardResult::BOARDRESULT_QUIT_APP;
		mBoard->TryToSaveGame();
		mWidgetManager->RemoveWidget(mBoard);
		delete mBoard;
		mBoard = NULL;
	}

	if (mTitleScreen)
	{
		mWidgetManager->RemoveWidget(mTitleScreen);
		delete mTitleScreen;
	}

	delete mSoundSystem;
	delete mMusic;

	if (mKonamiCheck)
	{
		delete mKonamiCheck;
	}
	if (mMustacheCheck)
	{
		delete mMustacheCheck;
	}
	if (mMoustacheCheck)
	{
		delete mMoustacheCheck;
	}
	if (mSuperMowerCheck)
	{
		delete mSuperMowerCheck;
	}
	if (mSuperMowerCheck2)
	{
		delete mSuperMowerCheck2;
	}
	if (mFutureCheck)
	{
		delete mFutureCheck;
	}
	if (mPinataCheck)
	{
		delete mPinataCheck;
	}
	if (mDanceCheck)
	{
		delete mDanceCheck;
	}
	if (mDaisyCheck)
	{
		delete mDaisyCheck;
	}
	if (mSukhbirCheck)
	{
		delete mSukhbirCheck;
	}

	if (mGameSelector)
	{
		mWidgetManager->RemoveWidget(mGameSelector);
		delete mGameSelector;
	}
	if (mChallengeScreen)
	{
		mWidgetManager->RemoveWidget(mChallengeScreen);
		delete mChallengeScreen;
	}
	if (mSeedChooserScreen)
	{
		mWidgetManager->RemoveWidget(mSeedChooserScreen);
		delete mSeedChooserScreen;
	}
	if (mAwardScreen)
	{
		mWidgetManager->RemoveWidget(mAwardScreen);
		delete mAwardScreen;
	}
	if (mCreditScreen)
	{
		mWidgetManager->RemoveWidget(mCreditScreen);
		delete mCreditScreen;
	}

	delete mProfileMgr;
	delete mLastLevelStats;

	mResourceManager->DeleteResources("");
#if defined(_DEBUG) || defined(BETA_BUILD)  // 原为 #ifdef _DEBUG；测试版也编了这一段；说明见档尾（BETA_BUILD 的区块）
	BetaSubmit(true);
#endif
}
void LawnApp::Shutdown()  //0x44F200
{
	if (!mLoadingThreadCompleted)
	{
		mLoadingFailed = true;
		return;
	}

	if (!mShutdown)
	{
		for (int i = 0; i < Dialogs::NUM_DIALOGS; i++)
		{
			KillDialog(i);
		}

		if (mBoard)
		{
			mBoardResult = BoardResult::BOARDRESULT_QUIT_APP;
			mBoard->TryToSaveGame();
			KillBoard();
			WriteCurrentUserConfig();
		}

		ProcessSafeDeleteList();

		if (mPoolEffect)
		{
			mPoolEffect->PoolEffectDispose();
			delete mPoolEffect;
			mPoolEffect = NULL;
		}

		if (mZenGarden)
		{
			delete mZenGarden;
			mZenGarden = NULL;
		}

		if (mEffectSystem)
		{
			mEffectSystem->EffectSystemDispose();
			delete mEffectSystem;
			mEffectSystem = NULL;
		}

		if (mReanimatorCache)
		{
			mReanimatorCache->ReanimatorCacheDispose();
			delete mReanimatorCache;
			mReanimatorCache = NULL;
		}

		FilterEffectDisposeForApp();
		TodParticleFreeDefinitions();
		ReanimatorFreeDefinitions();
		TrailFreeDefinitions();
		FreeGlobalAllocators();
		UpdateRegisterInfo();
		SexyAppBase::Shutdown();

		if (mDRM)
		{
			delete mDRM;
		}
		mDRM = NULL;
	}
}




















void LawnApp::BetaRecordLevelStats()
{
	// 上游的本体是空的；1051 里没有这个函数。本体照测试版 44DCE0（4524 字节，测试版 LawnApp.cpp 第 1131～1449 行）的机器码写成：
	//        把这一关的统计写成一行（tab 分隔），附加到 gDebugDataFolder 下的 stat<玩家 ID>.txt。区域变数名照测试版 PDB
	//        （aUserStatFile、aFileHandle、aStatLine、aUsersFilename、info、aInstallationID、aTime、aTimeString、aDrawTime、aAveFPS）；
	//        aLocalTime、aDef、aZombieDef、aZombie、aSeedPacket、aFlags、aStage、i、aWriteCount、aChallengeIndex 在 PDB 的区域变数表里没有名字，是选的。
	//        测试版的 KillBoard 呼叫它（第 1459 行，44EED3），1051 的 KillBoard（44F380）没有
	// 本体只在 _DEBUG／BETA_BUILD 编译：1051 的 CRT 成员次序里 strftime.obj 排在后面（abort、xtoas 之后），本体编进发行版时
	//        LawnApp.obj 的 strftime 引用把它提到第一轮（loctim64、time64 旁边），和 1051 不同
#if defined(_DEBUG) || defined(BETA_BUILD)
	if (gIsPartnerBuild)
		return;

	if (mPlayerInfo == NULL || mBoard == NULL)
		return;

	if (mGameScene != GameScenes::SCENE_PLAYING && mGameScene != GameScenes::SCENE_ZOMBIES_WON)
		return;

	std::string aUserStatFile = StrFormat("%sstat%d.txt", gDebugDataFolder, mPlayerInfo->mId);

	FILE* aFileHandle = fopen(aUserStatFile.c_str(), "a");

	if (aFileHandle == NULL)
	{
		TodTraceAndLog("Failed to open stat file\n");
		return;
	}

	std::string aStatLine = "";

	std::string aUsersFilename = GetAppDataFolder() + "userdata/users.dat";
	WIN32_FILE_ATTRIBUTE_DATA info;
	GetFileAttributesExA(aUsersFilename.c_str(), GetFileExInfoStandard, &info);

	int aInstallationID = info.ftCreationTime.dwLowDateTime & 0xFFFF;

	aStatLine += mBetaSupport->mName;
	aStatLine += '\t';

	aStatLine += StrFormat("%u", mSessionID);
	aStatLine += '\t';

	aStatLine += StrFormat("%u", mBoard->mGameID);
	aStatLine += '\t';

	aStatLine += StrFormat("PvZ_%s", mProductVersion.c_str());
	aStatLine += '\t';

	time_t aTime;
	time(&aTime);
	tm* aLocalTime = localtime(&aTime);
	char aTimeString[80];
	strftime(aTimeString, 80, "%m/%d/%y %H:%M:%S", aLocalTime);
	aStatLine += aTimeString;
	aStatLine += '\t';

	if (IsFirstTimeAdventureMode() || (mBoard->mLevel == 50 && mPlayerInfo->mFinishedAdventure == 1))
	{
		aStatLine += "AdventureFirst";
		aStatLine += '\t';
		aStatLine += StrFormat("L%s", GetStageString(mBoard->mLevel).c_str());
		aStatLine += '\t';
	}
	else if (mGameMode == GameMode::GAMEMODE_ADVENTURE)
	{
		aStatLine += "AdventureCont";
		aStatLine += '\t';
		aStatLine += StrFormat("L%s", GetStageString(mBoard->mLevel).c_str());
		aStatLine += '\t';
	}
	else if (IsSurvivalMode())
	{
		aStatLine += "Survival";
		aStatLine += '\t';
		const ChallengeDefinition& aDef = GetCurrentChallengeDef();
		aStatLine += aDef.mChallengeName;
		aStatLine += '\t';
	}
	else if (IsScaryPotterLevel())
	{
		aStatLine += "Vasebreaker";
		aStatLine += '\t';
		const ChallengeDefinition& aDef = GetCurrentChallengeDef();
		aStatLine += aDef.mChallengeName;
		aStatLine += '\t';
	}
	else
	{
		aStatLine += "Challenge";
		aStatLine += '\t';
		const ChallengeDefinition& aDef = GetCurrentChallengeDef();
		aStatLine += aDef.mChallengeName;
		aStatLine += '\t';
	}

	if (mBoardResult == BoardResult::BOARDRESULT_WON)
	{
		aStatLine += "Won";
	}
	else if (mBoardResult == BoardResult::BOARDRESULT_RESTART)
	{
		aStatLine += "Restart";
	}
	else if (mBoardResult == BoardResult::BOARDRESULT_QUIT)
	{
		aStatLine += "Quit";
	}
	else if (mBoardResult == BoardResult::BOARDRESULT_QUIT_APP)
	{
		aStatLine += "Quit-App";
	}
	else if (mBoardResult == BoardResult::BOARDRESULT_CHEAT)
	{
		aStatLine += "Quit-Cheat";
	}
	else if (mBoardResult == BoardResult::BOARDRESULT_LOST)
	{
		aStatLine += "Lost";
	}
	else
	{
		aStatLine += "Unknown";
	}
	aStatLine += '\t';

	if (IsSurvivalMode())
	{
		int aFlags = mBoard->GetSurvivalFlagsCompleted();
		aStatLine += StrFormat("%u", aFlags);
	}
	else if (mGameMode == GameMode::GAMEMODE_SCARY_POTTER_ENDLESS || mGameMode == GameMode::GAMEMODE_PUZZLE_I_ZOMBIE_ENDLESS)
	{
		int aStage = mBoard->mChallenge->mSurvivalStage;
		aStatLine += StrFormat("%u", aStage);
	}
	aStatLine += '\t';

	Zombie* aZombie = mBoard->GetWinningZombie();

	if (mBoardResult == BoardResult::BOARDRESULT_LOST && aZombie)
	{
		const ZombieDefinition& aZombieDef = GetZombieDefinition(aZombie->mZombieType);
		aStatLine += aZombieDef.mZombieName;
		aStatLine += '\t';
		aStatLine += StrFormat("%d", aZombie->mRow + 1);
		aStatLine += '\t';
	}
	else
	{
		aStatLine += "\t\t";
	}

	aStatLine += StrFormat("%d", mBoard->mCurrentWave);
	aStatLine += '\t';

	for (int i = 0; i < SEEDBANK_MAX; i++)
	{
		SeedPacket* aSeedPacket = &mBoard->mSeedBank->mSeedPackets[i];
		if (aSeedPacket->mPacketType >= 0 && aSeedPacket->mPacketType < SeedType::NUM_SEED_TYPES)
		{
			aStatLine += Plant::GetNameString(aSeedPacket->mPacketType, aSeedPacket->mImitaterType);
		}
		else
		{
			aStatLine += '-';
		}
		aStatLine += '\t';

		aStatLine += StrFormat("%u", aSeedPacket->mTimesUsed);
		aStatLine += '\t';
	}

	aStatLine += StrFormat("%u", mBoard->mPlayTimeActiveLevel);
	aStatLine += '\t';

	aStatLine += StrFormat("%u", mBoard->mPlayTimeInactiveLevel);
	aStatLine += '\t';

	aStatLine += StrFormat("%u", mPlayTimeActiveSession);
	aStatLine += '\t';

	aStatLine += StrFormat("%u", mPlayTimeInactiveSession);
	aStatLine += '\t';

	aStatLine += StrFormat("%u", mPlayerInfo->mPlayTimeActivePlayer);
	aStatLine += '\t';

	aStatLine += StrFormat("%u", mPlayerInfo->mPlayTimeInactivePlayer);
	aStatLine += '\t';

	aStatLine += StrFormat("%d", mBoard->mMaxSunPlants);
	aStatLine += '\t';

	aStatLine += StrFormat("%d", mBoard->mPlantsEaten);
	aStatLine += '\t';

	aStatLine += StrFormat("%d", mBoard->mPlantsShoveled);
	aStatLine += '\t';

	aStatLine += StrFormat("%d", mBoard->mGravesCleared);
	aStatLine += '\t';

	aStatLine += StrFormat("%d", mBoard->mTriggeredLawnMowers);
	aStatLine += '\t';

	aStatLine += StrFormat("%d", mBoard->mSunMoney);
	aStatLine += '\t';

	aStatLine += GetMoneyString(mPlayerInfo->mCoins);
	aStatLine += '\t';

	aStatLine += GetMoneyString(mBoard->mCoinsCollected);
	aStatLine += '\t';

	int aDrawTime = GetTickCount();
	aDrawTime -= mBoard->mStartDrawTime;

	float aAveFPS = 0.0f;
	if (aDrawTime > 0)
	{
		aAveFPS = (mBoard->mDrawCount * 1000.0 + 500.0) / aDrawTime;
	}

	aStatLine += StrFormat("%.2f", aAveFPS);
	aStatLine += '\t';

	if (mBoard->mMinFPS != 1000.0)
	{
		aStatLine += StrFormat("%.2f", mBoard->mMinFPS);
	}
	aStatLine += '\t';

	if (Is3DAccelerated())
	{
		aStatLine += "Hardware";
	}
	else
	{
		aStatLine += "Software";
	}
	aStatLine += '\t';

	if (mIsWindowed)
	{
		aStatLine += "Windowed";
	}
	else
	{
		aStatLine += "Full-Screen";
	}
	aStatLine += '\t';

	aStatLine += StrFormat("%u", mBoard->mPreloadTime);
	aStatLine += '\t';

	if (mPlayerInfo->mHasUsedCheatKeys)
	{
		aStatLine += "1";
	}
	else
	{
		aStatLine += "0";
	}
	aStatLine += '\t';

	aStatLine += StrFormat("%d_%u", mPlayerInfo->mId, aInstallationID);
	aStatLine += '\t';

	aStatLine += StrFormat("%d", mBoard->mDiamondsCollected);
	aStatLine += '\t';

	aStatLine += StrFormat("%d", mBoard->mPottedPlantsCollected);
	aStatLine += '\t';

	aStatLine += StrFormat("%d", mBoard->mChocolateCollected);
	aStatLine += '\t';

	if (mGameMode == GameMode::GAMEMODE_ADVENTURE)
	{
		aStatLine += StrFormat("%d", mPlayerInfo->mFinishedAdventure);
	}
	else
	{
		int aChallengeIndex = (int)mGameMode - (int)GameMode::GAMEMODE_SURVIVAL_NORMAL_STAGE_1;
		TOD_ASSERT(aChallengeIndex >= 0 && aChallengeIndex < NUM_CHALLENGE_MODES);
		aStatLine += StrFormat("%d", mPlayerInfo->mChallengeRecords[aChallengeIndex]);
	}
	aStatLine += '\t';

	aStatLine += '\n';
	int aWriteCount = fwrite(aStatLine.c_str(), aStatLine.length(), 1, aFileHandle);

	if (aWriteCount != 1)
	{
		TodTraceAndLog("Failed to write to log file\n");
	}

	fclose(aFileHandle);
#endif
}
void LawnApp::KillBoard()  //0x44F380
{
	FinishModelessDialogs();
	KillSeedChooserScreen();
	if (mBoard)
	{
#if defined(_DEBUG) || defined(BETA_BUILD)  // 原为 #ifdef _DEBUG；测试版也编了这一段；说明见档尾（BETA_BUILD 的区块）
		BetaRecordLevelStats();
#endif
		mBoard->DisposeBoard();
		mWidgetManager->RemoveWidget(mBoard);
		SafeDeleteWidget(mBoard);
		mBoard = NULL;
	}

	SetCursor(CURSOR_POINTER);
}

// 上游在 CanPauseNow 与 LostFocus 之间（测试版那里只空 2 行）。测试版在 KillBoard 与 CanPauseNow 之间有一段 50F280 的行号（1470～1473）；
//        另外三段是 ModalClose（2388～2390）、LoadingThreadCompleted（3106～3109）与 CheckForUpdates（3156～3157）
void LawnApp::GotFocus()
{
}

bool LawnApp::CanPauseNow()  //0x44F410
{
	if (mBoard == NULL)  // 不在关卡内
	{
		return false;
	}

	if (mSeedChooserScreen && mSeedChooserScreen->mMouseVisible)  // 处于选卡界面
	{
		return false;
	}

	if (mBoard->mBoardFadeOutCounter >= 0)  // 退出关卡过程中
	{
		return false;
	}

	if (mCrazyDaveState != CrazyDaveState::CRAZY_DAVE_OFF)  // 存在戴夫
	{
		return false;
	}


	if (mGameMode == GameMode::GAMEMODE_CHALLENGE_ZEN_GARDEN || mGameMode == GameMode::GAMEMODE_TREE_OF_WISDOM)  // 处于禅境花园或智慧树
	{
		return false;
	}

	if (GetDialogCount() <= 0)  // 不存在对话
		return true;
	return false;



}

void LawnApp::LostFocus()  //0x44F460
{
	if (!mTodCheatKeys && CanPauseNow())
	{
		DoPauseDialog();
	}
}






//0x44F480
void LawnApp::WriteToRegistry()
{
	if (mPlayerInfo)
	{


		RegistryWriteString("CurUser", SexyStringToStringFast(mPlayerInfo->mName));


		mPlayerInfo->SaveDetails();
	}


	// [1051] 原为 SexyAppBase::WriteToRegistry()。原版 44F516 call 5D2940（SexyApp::WriteToRegistry）
	SexyApp::WriteToRegistry();




}

void LawnApp::ReadFromRegistry()  //0x44F530
{
	SexyApp::ReadFromRegistry();
}












































//0x44F540
bool LawnApp::WriteCurrentUserConfig()
{
	if (mPlayerInfo)
	{
		mPlayerInfo->SaveDetails();
	}

	return true;
}

void LawnApp::PreNewGame(GameMode theGameMode, bool theLookForSavedGame)  //0x44F560
{
// 上游这里是五行注解（//if (NeedRegister()) …）；说明见档尾（LawnApp::PreNewGame）
	if (NeedRegister())
	{
		ShowGameSelector(); return;  // 测试版 451230 的行号表：mGameMode 那一句在第 1613 行（45123E）。第 1607 行写了说明，所以把这两句并成一行；并哪两句是选的
	}

	mGameMode = theGameMode;

	if (theLookForSavedGame)  // 原为一句 if (theLookForSavedGame && TryLoadGame()) return;：测试版的行号表里两个判断分在第 1615、1617 行，下一句在第 1624 行
	{
		if (TryLoadGame())
		{
			return;
		}
	}


	std::string aFileName = GetSavedGameName(mGameMode, mPlayerInfo->mId);
	EraseFile(aFileName);

	NewGame();
}
//0x44F5F0
void LawnApp::MakeNewBoard()
{
	KillBoard();

	mBoard = new Board(this);
	mBoard->Resize(0, 0, mWidth, mHeight);
	mWidgetManager->AddWidget(mBoard);
	mWidgetManager->BringToBack(mBoard);
	mWidgetManager->SetFocus(mBoard);
}

void LawnApp::StartPlaying()  //0x44F6B0
{
	KillSeedChooserScreen();
	mBoard->StartLevel();
	mGameScene = GameScenes::SCENE_PLAYING;
}
bool LawnApp::SaveFileExists()  //0x44F700
{
	std::string aFileName = GetSavedGameName(GameMode::GAMEMODE_ADVENTURE, mPlayerInfo->mId);
	// [1051] 原为 return this->FileExists(aFileName);。原版 44F700：44F743 test al,al / je 之后两个出口
	// 各自解构字串、各自 mov al,1（44F75B）/ xor al,al（44F784）
	if (this->FileExists(aFileName))
		return true;
	return false;
}
bool LawnApp::TryLoadGame()  //0x44F7A0
{
	std::string aSaveName = GetSavedGameName(mGameMode, mPlayerInfo->mId);

	mMusic->StopAllMusic();
	if (this->FileExists(aSaveName))
	{
		MakeNewBoard();
		if (mBoard->LoadGame(aSaveName))
		{
			mFirstTimeGameSelector = false;
			DoContinueDialog();

			return true;
		}
		KillBoard();
	}

	return false;
}

bool LawnApp::IsIceDemo()  // 说明见档尾（LawnApp::IsIceDemo）
{
	return false;
}

void LawnApp::NewGame()  //0x44F890
{
	mFirstTimeGameSelector = false;

	MakeNewBoard();
	mBoard->InitLevel();
	mBoardResult = BoardResult::BOARDRESULT_NONE;
	mGameScene = GameScenes::SCENE_LEVEL_INTRO;


	ShowSeedChooserScreen();

	mBoard->mCutScene->StartLevelIntro();
}
//0x44F8E0
void LawnApp::ShowGameSelector()
{
	KillBoard();

	//UpdateRegisterInfo();
	if (mGameSelector)
	{
		mWidgetManager->RemoveWidget(mGameSelector);
		SafeDeleteWidget(mGameSelector);
	}

	mGameScene = GameScenes::SCENE_MENU;
	mGameSelector = new GameSelector(this);
	mGameSelector->Resize(0, 0, mWidth, mHeight);
	mWidgetManager->AddWidget(mGameSelector);
	mWidgetManager->BringToBack(mGameSelector);
	mWidgetManager->SetFocus(mGameSelector);

	//if (NeedRegister())
	//{
	//	DoNeedRegisterDialog();
	//}
}

void LawnApp::KillGameSelector()  //0x44F9E0
{
	if (mGameSelector)
	{
		mWidgetManager->RemoveWidget(mGameSelector);
		SafeDeleteWidget(mGameSelector);
		mGameSelector = NULL;
	}
}

void LawnApp::ShowAwardScreen(AwardType theAwardType)  //0x44FA20
{
	mGameScene = GameScenes::SCENE_AWARD;
	mAwardScreen = new AwardScreen(this, theAwardType);
	mAwardScreen->Resize(0, 0, mWidth, mHeight);
	mWidgetManager->AddWidget(mAwardScreen);
	mWidgetManager->BringToBack(mAwardScreen);
	mWidgetManager->SetFocus(mAwardScreen);
}

void LawnApp::KillAwardScreen()  //0x44FAF0
{
	if (mAwardScreen)
	{
		mWidgetManager->RemoveWidget(mAwardScreen);
		SafeDeleteWidget(mAwardScreen);
		mAwardScreen = NULL;
	}
}

void LawnApp::ShowCreditScreen()  //0x44FB30
{
	mGameScene = GameScenes::SCENE_CREDIT;  // [1051] 上游没有这一句（原版 44FB4B mov [esi+7FCh],6）
	mCreditScreen = new CreditScreen(this);
	mCreditScreen->Resize(0, 0, mWidth, mHeight);
	mWidgetManager->AddWidget(mCreditScreen);
	mWidgetManager->BringToBack(mCreditScreen);
	mWidgetManager->SetFocus(mCreditScreen);
}

void LawnApp::KillCreditScreen()  //0x44FBF0
{
	if (mCreditScreen)
	{
		mWidgetManager->RemoveWidget(mCreditScreen);
		SafeDeleteWidget(mCreditScreen);
		mCreditScreen = NULL;
	}
}

void LawnApp::ShowChallengeScreen(ChallengePage thePage)  //0x44FC30
{
	mGameScene = GameScenes::SCENE_CHALLENGE;
	mChallengeScreen = new ChallengeScreen(this, thePage);
	mChallengeScreen->Resize(0, 0, mWidth, mHeight);
	mWidgetManager->AddWidget(mChallengeScreen);
	mWidgetManager->BringToBack(mChallengeScreen);
	mWidgetManager->SetFocus(mChallengeScreen);
}

void LawnApp::KillChallengeScreen()  //0x44FD00
{
	if (mChallengeScreen)
	{
		mWidgetManager->RemoveWidget(mChallengeScreen);
		SafeDeleteWidget(mChallengeScreen);
		mChallengeScreen = NULL;
	}
}


StoreScreen* LawnApp::ShowStoreScreen()  //0x44FD40
{
	//FinishModelessDialogs();
	TOD_ASSERT(!GetDialog(DIALOG_STORE));  // 断言原文照测试版 44B2B0

	StoreScreen* aStoreScreen = new StoreScreen(this);
	AddDialog(Dialogs::DIALOG_STORE, aStoreScreen);
	mWidgetManager->SetFocus(aStoreScreen);










	return aStoreScreen;
}

void LawnApp::KillStoreScreen()
{
	Dialog* aDialog = GetDialog(Dialogs::DIALOG_STORE);

	if (aDialog)
	{



		KillDialog(Dialogs::DIALOG_STORE);
		ClearUpdateBacklog(false);
	}








}

void LawnApp::ShowSeedChooserScreen()  //0x44FDC0
{
	TOD_ASSERT(mSeedChooserScreen == NULL);

	mSeedChooserScreen = new SeedChooserScreen();
	mSeedChooserScreen->Resize(0, 0, mWidth, mHeight);
	mWidgetManager->AddWidget(mSeedChooserScreen);
	mWidgetManager->BringToBack(mSeedChooserScreen);

}

void LawnApp::KillSeedChooserScreen()  //0x44FE70
{
	if (mSeedChooserScreen)
	{
		mWidgetManager->RemoveWidget(mSeedChooserScreen);
		SafeDeleteWidget(mSeedChooserScreen);
		mSeedChooserScreen = NULL;
	}
}

void LawnApp::DoBackToMain()  //0x44FEB0
{
	mMusic->StopAllMusic();
	mSoundSystem->CancelPausedFoley();
	WriteCurrentUserConfig();
	KillNewOptionsDialog();
	KillBoard();
	ShowGameSelector();
}

void LawnApp::DoConfirmBackToMain()  //0x44FF00
{
	LawnDialog* aDialog = (LawnDialog*)DoDialog(Dialogs::DIALOG_CONFIRM_BACK_TO_MAIN, true, _S("Leave Game?"/*"[LEAVE_GAME]"*/),
		_S("Do you want to return\nto the main menu?\n\nYour game will be saved."/*"[LEAVE_GAME_HEADER]"*/),
		"", Dialog::BUTTONS_YES_NO);

	aDialog->mLawnYesButton->mLabel = TodStringTranslate("[LEAVE_BUTTON]");
	aDialog->mLawnNoButton->mLabel = TodStringTranslate("[DIALOG_BUTTON_CANCEL]");
}  //aDialog->CalcSize(0, 0);

static void CenterDialog(Dialog* theDialog, int theWidth, int theHeight)  // 说明见档尾（CenterDialog）
{
	theDialog->Resize((BOARD_WIDTH - theWidth) / 2, (BOARD_HEIGHT - theHeight) / 2, theWidth, theHeight);
}

void LawnApp::DoNewOptions(bool theFromGameSelector)  //0x4500D0
{
	//FinishModelessDialogs();

	NewOptionsDialog* aDialog = new NewOptionsDialog(this, theFromGameSelector);
	CenterDialog(aDialog, IMAGE_OPTIONS_MENUBACK->mWidth, IMAGE_OPTIONS_MENUBACK->mHeight);
	AddDialog(Dialogs::DIALOG_NEWOPTIONS, aDialog);
	mWidgetManager->SetFocus(aDialog);
}

AlmanacDialog* LawnApp::DoAlmanacDialog(SeedType theSeedType, ZombieType theZombieType)  //0x450180
{
	PerfTimer mTimer;
	mTimer.Start();

	//FinishModelessDialogs();

	AlmanacDialog* aDialog = new AlmanacDialog(this);
	AddDialog(Dialogs::DIALOG_ALMANAC, aDialog);
	mWidgetManager->SetFocus(aDialog);

	if (theSeedType != SeedType::SEED_NONE)
	{
		aDialog->ShowPlant(theSeedType);
	}
	else if (theZombieType != ZombieType::ZOMBIE_INVALID)
	{
		aDialog->ShowZombie(theZombieType);
	}

	TodTrace("almanac load time: %d ms", (int)mTimer.GetDuration());  // [1051] 原版 0x450180 里没有 GetDuration 的调用：它写在追踪宏的参数里
	return aDialog;
}













//0x450220
void LawnApp::DoContinueDialog()
{
	ContinueDialog* aDialog = new ContinueDialog(this);
	CenterDialog(aDialog, aDialog->mWidth, aDialog->mHeight);

	AddDialog(Dialogs::DIALOG_CONTINUE, aDialog);
}









//0x4502C0
void LawnApp::DoPauseDialog()
{
	mBoard->Pause(true);
	//FinishModelessDialogs();
	LawnDialog* aDialog = (LawnDialog*)DoDialog(Dialogs::DIALOG_PAUSED, true, _S("GAME PAUSED"/*"[GAME_PAUSED]"*/),  // [1051] 上游标题与页尾按钮的文字相反
		_S("Click to resume game"), _S("Resume Game"/*"[RESUME_GAME]"*/), Dialog::BUTTONS_FOOTER);  // [1051]
	aDialog->mReanimation->AddReanimation(72.0f, 42.0f, ReanimationType::REANIM_ZOMBIE_NEWSPAPER);
	aDialog->mSpaceAfterHeader = 155;
	aDialog->CalcSize(0, 10);
	CenterDialog(aDialog, aDialog->mWidth, aDialog->mHeight);
}













//0x4504B0
int LawnApp::LawnMessageBox(int theDialogId, const SexyChar* theHeaderName, const SexyChar* theLinesName, const SexyChar* theButton1Name, const SexyChar* theButton2Name, int theButtonMode)
{
	Widget* aOldFocus = mWidgetManager->mFocusWidget;

	LawnDialog* aDialog = (LawnDialog*)DoDialog(theDialogId, true, theHeaderName, theLinesName, theButton1Name, theButtonMode);
	// [1051] 原为 aDialog->mYesButton / aDialog->mNoButton（Sexy::Dialog 的两个按钮，+94h / +98h）。原版改的是 LawnDialog 自己的石头按钮：
	if (aDialog->mLawnYesButton)  // 说明见档尾（LawnApp::LawnMessageBox）
	{
		aDialog->mLawnYesButton->mLabel = TodStringTranslate(theButton1Name);
	}

	if (aDialog->mLawnNoButton)
	{
		aDialog->mLawnNoButton->mLabel = TodStringTranslate(theButton2Name);
	}
	//aDialog->CalcSize(0, 0);
	mWidgetManager->SetFocus(aDialog);

	int aResult = aDialog->WaitForResult(true);

	mWidgetManager->SetFocus(aOldFocus);

	return aResult;
}

Dialog* LawnApp::DoDialog(int theDialogId, bool isModal, const SexyString& theDialogHeader, const SexyString& theDialogLines, const SexyString& theDialogFooter, int theButtonMode)  //0x450770
{
	SexyString aHeader = TodStringTranslate(theDialogHeader);
	SexyString aLines = TodStringTranslate(theDialogLines);
	SexyString aFooter = TodStringTranslate(theDialogFooter);

	Dialog* aDialog = SexyAppBase::DoDialog(theDialogId, isModal, aHeader, aLines, aFooter, theButtonMode);
	if (mWidgetManager->mFocusWidget == NULL)
	{
		mWidgetManager->mFocusWidget = aDialog;
	}
	return aDialog;
}

Dialog* LawnApp::DoDialogDelay(int theDialogId, bool isModal, const SexyString& theDialogHeader, const SexyString& theDialogLines, const SexyString& theDialogFooter, int theButtonMode)
{
	LawnDialog* aDialog = (LawnDialog*)SexyAppBase::DoDialog(theDialogId, isModal, theDialogHeader, theDialogLines, theDialogFooter, theButtonMode);
	aDialog->SetButtonDelay(30);
	return aDialog;
}

//0x450880
void LawnApp::DoUserDialog()
{
	KillDialog(Dialogs::DIALOG_USERDIALOG);

	UserDialog* aDialog = new UserDialog(this);
	CenterDialog(aDialog, aDialog->mWidth, aDialog->mHeight);
	AddDialog(Dialogs::DIALOG_USERDIALOG, aDialog);
	mWidgetManager->SetFocus(aDialog);
}

void LawnApp::FinishUserDialog(bool isYes)  //0x450930
{
	UserDialog* aUserDialog = (UserDialog*)GetDialog(Dialogs::DIALOG_USERDIALOG);
	if (aUserDialog == NULL)
		return;

	if (isYes)
	{
		PlayerInfo* aProfile = mProfileMgr->GetProfile(StringToSexyStringFast(aUserDialog->GetSelName()));
		if (aProfile)
		{
			mPlayerInfo = aProfile;
			mWidgetManager->MarkAllDirty();
			if (mGameSelector)
			{
				mGameSelector->SyncProfile(true);
			}
		}
	}

	KillDialog(Dialogs::DIALOG_USERDIALOG);
}

void LawnApp::DoCreateUserDialog()  //0x450A10
{
	KillDialog(Dialogs::DIALOG_CREATEUSER);

	NewUserDialog* aDialog = new NewUserDialog(this, false);
	CenterDialog(aDialog, aDialog->mWidth, aDialog->mHeight);

	AddDialog(Dialogs::DIALOG_CREATEUSER, aDialog);
}

void LawnApp::FinishCreateUserDialog(bool isYes)  //0x450AC0
{
	NewUserDialog* aNewUserDialog = (NewUserDialog*)GetDialog(Dialogs::DIALOG_CREATEUSER);
	if (aNewUserDialog == NULL)
		return;

	SexyString aName = aNewUserDialog->GetName();


	if (isYes && aName.empty())
	{
		DoDialog(Dialogs::DIALOG_CREATEUSERERROR, true, _S("Enter Your Name"), _S("Please enter your name to create a new user profile for storing high score data and game progress."), _S("OK"), Dialog::BUTTONS_FOOTER);  // [1051] 上游句尾没有句点
		return;  // [1051] 原版这一支（450BCB jmp 450C93）与下一支共用一份结尾：析构 aName 后返回（450C93～450CCE）；!isYes 那一支另有一份（450CE3～450D0C）
	}

	if (mPlayerInfo == NULL && (!isYes || aName.empty()))  // 说明见档尾（LawnApp::FinishCreateUserDialog）
	{
		DoDialog(Dialogs::DIALOG_CREATEUSERERROR, true, _S("Enter Your Name"/*"[ENTER_YOUR_NAME]"*/), _S("Please enter your name to create a new user profile for storing high score data and game progress."/*"[ENTER_NEW_USER]"*/), _S("OK"/*"[DIALOG_BUTTON_OK]"*/), Dialog::BUTTONS_FOOTER);  // [1051] 上游句尾没有句点
		return;
	}

	if (!isYes)
	{
		KillDialog(Dialogs::DIALOG_CREATEUSER);
		return;
	}

	PlayerInfo* aProfile = mProfileMgr->AddProfile(aName);
	if (aProfile == NULL)
	{
		DoDialog(Dialogs::DIALOG_CREATEUSERERROR, true, _S("Name Conflict"/*"[NAME_CONFLICT]"*/), _S("The name you entered is already being used.  Please enter a unique player name."/*"[ENTER_UNIQUE_PLAYER_NAME]"*/), _S("OK"/*"[DIALOG_BUTTON_OK]"*/), Dialog::BUTTONS_FOOTER);  // [1051] 上游句尾没有句点
		return;
	}

	mProfileMgr->Save();
	mPlayerInfo = aProfile;

	KillDialog(Dialogs::DIALOG_USERDIALOG);
	KillDialog(Dialogs::DIALOG_CREATEUSER);
	mWidgetManager->MarkAllDirty();
	if (mGameSelector)
	{
		mGameSelector->SyncProfile(true);
	}
}

void LawnApp::DoCheatDialog()
{
	KillDialog(Dialogs::DIALOG_CHEAT);

	CheatDialog* aDialog = new CheatDialog(this);
	CenterDialog(aDialog, aDialog->mWidth, aDialog->mHeight);

	AddDialog(Dialogs::DIALOG_CHEAT, aDialog);
}

void LawnApp::FinishCheatDialog(bool isYes)
{
	CheatDialog* aCheatDialog = (CheatDialog*)GetDialog(Dialogs::DIALOG_CHEAT);
	if (aCheatDialog == NULL)
		return;



	if (isYes)
	{
		if (!aCheatDialog->ApplyCheat())
			return;
	}



	KillDialog(Dialogs::DIALOG_CHEAT);

	if (isYes)
	{
		mMusic->StopAllMusic();
		mBoardResult = BoardResult::BOARDRESULT_CHEAT;
		PreNewGame(mGameMode, false);
	}
}

void LawnApp::DoConfirmDeleteUserDialog(const SexyString& theName)  //0x450E20
{
	KillDialog(Dialogs::DIALOG_CONFIRMDELETEUSER);
	DoDialog(Dialogs::DIALOG_CONFIRMDELETEUSER, true,
		_S("Are You Sure?"/*"[ARE_YOU_SURE]"*/),  // [1051] 上游没有问号（原版 6676BC 有）
		StrFormat(_S("This will permanently remove '%s' from the player roster!")/**/, theName.c_str()),  // 说明见档尾（LawnApp::DoConfirmDeleteUserDialog）
		_S(""), Dialog::BUTTONS_YES_NO);
}

void LawnApp::FinishConfirmDeleteUserDialog(bool isYes)  //0x450F40
{
	KillDialog(Dialogs::DIALOG_CONFIRMDELETEUSER);

	UserDialog* aUserDialog = (UserDialog*)GetDialog(Dialogs::DIALOG_USERDIALOG);

	if (aUserDialog == NULL)
		return;



	mWidgetManager->SetFocus(aUserDialog);

	if (!isYes)
		return;



	SexyString aCurName = mPlayerInfo ? mPlayerInfo->mName : _S("");
	SexyString aName = aUserDialog->GetSelName();

	if (aName == aCurName)
	{
		mPlayerInfo = NULL;
	}

	mProfileMgr->DeleteProfile(aName);
	aUserDialog->FinishDeleteUser();

	if (mPlayerInfo == NULL)
	{
		mPlayerInfo = mProfileMgr->GetProfile(aUserDialog->GetSelName());
		if (mPlayerInfo == NULL)
		{
			mPlayerInfo = mProfileMgr->GetAnyProfile();
		}
	}

	mProfileMgr->Save();

	if (mPlayerInfo == NULL)
	{
		DoCreateUserDialog();
	}

	mWidgetManager->MarkAllDirty();

	if (mGameSelector != NULL)
	{
		mGameSelector->SyncProfile(true);
	}
}

void LawnApp::DoRenameUserDialog(const SexyString& theName)  //0x451180
{
	KillDialog(Dialogs::DIALOG_RENAMEUSER);

	NewUserDialog* aDialog = new NewUserDialog(this, true);
	CenterDialog(aDialog, aDialog->mWidth, aDialog->mHeight);

	aDialog->SetName(theName);

	AddDialog(Dialogs::DIALOG_RENAMEUSER, aDialog);

}

void LawnApp::FinishRenameUserDialog(bool isYes)  //0x451260
{
	UserDialog* aUserDialog = (UserDialog*)GetDialog(Dialogs::DIALOG_USERDIALOG);

	if (!isYes)
	{
		KillDialog(Dialogs::DIALOG_RENAMEUSER);
		mWidgetManager->SetFocus(aUserDialog);
		return;
	}

	NewUserDialog* aNewUserDialog = (NewUserDialog*)GetDialog(Dialogs::DIALOG_RENAMEUSER);

	if (aUserDialog == NULL || aNewUserDialog == NULL)
		return;



	SexyString anOldName = aUserDialog->GetSelName();
	SexyString aNewName = aNewUserDialog->GetName();

	if (aNewName.empty())
	{
		return;
	}
	
	bool isCurrentUser = mProfileMgr->GetProfile(anOldName) == mPlayerInfo;

	if (!mProfileMgr->RenameProfile(anOldName, aNewName))
	{
		DoDialog(Dialogs::DIALOG_RENAMEUSERERROR, true, _S("Name Conflict"/*"[NAME_CONFLICT]"*/),
			_S("The name you entered is already being used.  Please enter a unique player name."/*"[ENTER_UNIQUE_PLAYER_NAME]"*/), _S("OK"/*"[DIALOG_BUTTON_OK]"*/), Dialog::BUTTONS_FOOTER);  // [1051] 上游句尾没有句点
		return;
	}

	mProfileMgr->Save();

	if (isCurrentUser)
	{
		mPlayerInfo = mProfileMgr->GetProfile(aNewName);
	}

	aUserDialog->FinishRenameUser(aNewName);
	mWidgetManager->MarkAllDirty();

	KillDialog(Dialogs::DIALOG_RENAMEUSER);
	mWidgetManager->SetFocus(aUserDialog);
}

void LawnApp::FinishNameError(int theId)  //0x451490
{
	KillDialog(theId);

	NewUserDialog* aNewUserDialog = (NewUserDialog*)GetDialog(theId == Dialogs::DIALOG_CREATEUSERERROR ? Dialogs::DIALOG_CREATEUSER : Dialogs::DIALOG_RENAMEUSER);
	if (aNewUserDialog)
		mWidgetManager->SetFocus(aNewUserDialog->mNameEditWidget);
}

void LawnApp::FinishRestartConfirmDialog()  //0x4514D0
{
	mKilledYetiAndRestarted = mBoard->mKilledYeti;
	KillDialog(Dialogs::DIALOG_CONTINUE);
	KillDialog(Dialogs::DIALOG_RESTARTCONFIRM);
	KillBoard();

	PreNewGame(mGameMode, false);
}

Dialog* LawnApp::NewDialog(int theDialogId, bool isModal, const SexyString& theDialogHeader, const SexyString& theDialogLines, const SexyString& theDialogFooter, int theButtonMode)  //0x451580  // 说明见档尾（LawnApp::NewDialog）
{
	LawnDialog* aDialog = new LawnDialog(this, NULL, theDialogId, isModal, SexyStringToStringFast(theDialogHeader), SexyStringToStringFast(theDialogLines), SexyStringToStringFast(theDialogFooter), theButtonMode);
















	CenterDialog(aDialog, aDialog->mWidth, aDialog->mHeight);
	return aDialog;

}

bool LawnApp::KillNewOptionsDialog()  //0x451630
{
	NewOptionsDialog* aNewOptionsDialog = (NewOptionsDialog*)GetDialog(Dialogs::DIALOG_NEWOPTIONS);

	if (aNewOptionsDialog == NULL)
	{
		return false;
	}

	bool wantWindowed = !aNewOptionsDialog->mFullscreenCheckbox->IsChecked();
	bool want3D = aNewOptionsDialog->mHardwareAccelerationCheckbox->IsChecked();
	SwitchScreenMode(wantWindowed, want3D, false);



	KillDialog(Dialogs::DIALOG_NEWOPTIONS);
	ClearUpdateBacklog();

	return true;
}

bool LawnApp::KillAlmanacDialog()  //0x4516C0
{
	Dialog* aDialog = GetDialog(Dialogs::DIALOG_ALMANAC);

	if (!aDialog)  // [1051] 原为 if (GetDialog(…)) { …; return true; } return false;。原版先处理“没有”的情形（4516D3 jne 4516D9 / 4516D5 xor al,al / pop esi / ret）
	{
		return false;
	}

	KillDialog(Dialogs::DIALOG_ALMANAC);
	ClearUpdateBacklog(false);

	return true;
}

bool LawnApp::NeedPauseGame()  //0x4516F0
{
	if (mDialogList.size() == 0)
	{
		return false;
	}



	if (mDialogList.size() == 1 && mDialogList.front()->mId != Dialogs::DIALOG_NEW_GAME)
	{
		int anId = mDialogList.front()->mId;




		if (anId == Dialogs::DIALOG_CHOOSER_WARNING || anId == Dialogs::DIALOG_PURCHASE_PACKET_SLOT || anId == Dialogs::DIALOG_IMITATER)
		{
			return false;
		}
	}

	// [1051] 原为 return (…) && (…); 一句。原版 451767 je 45176D（xor al,al）、直落 451769 mov al,1：条件先存进 bool 再 if（同 AwardScreen::Update）
	bool aPause = (mBoard == NULL || mGameMode != GameMode::GAMEMODE_CHALLENGE_ZEN_GARDEN) && (mBoard == NULL || mGameMode != GameMode::GAMEMODE_TREE_OF_WISDOM);
	if (aPause)








		return true;
	return false;
}
void LawnApp::ModalOpen()  //0x451780
{
	if (mBoard && NeedPauseGame())
	{
		mBoard->Pause(true);
	}
}
void LawnApp::ModalClose()
{
	// [1051] 原版是空函数（虚表 667BA0 的 +144h 指向只有 ret 的 44F400）。上游写在这里的内容：
}  // if (mBoard && !NeedPauseGame()) { mBoard->Pause(false); }
bool LawnApp::KillDialog(int theDialogId)  //0x451800
{
	if (SexyAppBase::KillDialog(theDialogId))
	{
		if (mDialogMap.size() == 0)
		{
			if (mBoard)
				mWidgetManager->SetFocus(mBoard);
			else if (mGameSelector)
				mWidgetManager->SetFocus(mGameSelector);
		}

		if (mBoard && !NeedPauseGame())
			mBoard->Pause(false);

		return true;
	}

	return false;
}

void LawnApp::ShowResourceError(bool doExit)  //0x451870
{
	SexyAppBase::ShowResourceError(doExit);
}

void BetaSubmitFunc()
{
	if (gLawnApp)
	{
		gLawnApp->BetaSubmit(false);
	}
}




void LawnApp::Init()  //0x451880
{
	DoParseCmdLine();
	if (!mTodCheatKeys)
	{
		mOnlyAllowOneCopyToRun = true;
	}

	// [1051] 原版 4518C9～45194A 的 SexyCache 处理（上游把这一段注解掉）。这一段用的是 gLawnApp（[6A9EC0]），不是 this。
	// 重新建立连线是在全局物件 75B2D4 原地再呼叫一次构造函数 5BA850（451922；呼叫期间的例外状态 0 与存进堆叠的 75B2D4
	// 是 placement new 的写法：构造失败时呼叫 placement delete），没有暂存物件、没有指定、也没有解构。
	if (!gSexyCache.Connected() &&
		gLawnApp->mTodCheatKeys &&
		MessageBoxA(gLawnApp->mHWnd, "Start SexyCache now?", "SexyCache", MB_YESNO) == IDYES &&
		WinExec("SexyCache.exe", SW_MINIMIZE) >= 32)
	{
		new (&gSexyCache) SexyCache();
	}
	if (gSexyCache.Connected() && !gLawnApp->mTodCheatKeys)
	{
		gSexyCache.Disconnect();
	}

	mSessionID = _time32(NULL);
	mPlayTimeActiveSession = 0;
	mPlayTimeInactiveSession = 0;
	mBoardResult = BoardResult::BOARDRESULT_NONE;
	mKilledYetiAndRestarted = false;

	SexyApp::Init();
#if defined(_DEBUG) || defined(BETA_BUILD)  // 原为 #ifdef _DEBUG；测试版也编了这一段；说明见档尾（BETA_BUILD 的区块）
	TodAssertInitForApp();
	gBetaSubmitFunc = BetaSubmitFunc;
	TodLog("session id: %u", mSessionID);
#endif

	if (!mResourceManager->ParseResourcesFile("properties\\resources.xml"))
	{
		ShowResourceError(true);
		return;
	}

	if (!TodLoadResources("Init"))
	{
		return;
	}

	PerfTimer mTimer;
	mTimer.Start();

	mProfileMgr->Load();

	std::string aCurUser;
	if (mPlayerInfo == NULL && RegistryReadString("CurUser", &aCurUser))
	{
		mPlayerInfo = mProfileMgr->GetProfile(StringToSexyStringFast(aCurUser));
	}
	if (mPlayerInfo == NULL)
	{
		mPlayerInfo = mProfileMgr->GetAnyProfile();
	}

	mMaxExecutions = GetInteger("MaxExecutions", 0);
	mMaxPlays = GetInteger("MaxPlays", 0);
	mMaxTime = GetInteger("MaxTime", 60);

	mTitleScreen = new TitleScreen(this);
	mTitleScreen->Resize(0, 0, mWidth, mHeight);
	mWidgetManager->AddWidget(mTitleScreen);
	mWidgetManager->SetFocus(mTitleScreen);

#if defined(_DEBUG) || defined(BETA_BUILD)  // 原为 #ifdef _DEBUG；测试版也编了这一段；说明见档尾（BETA_BUILD 的区块）
	int aDuration = mTimer.GetDuration();
	TodTrace("loading: 'profiles' %d ms", aDuration);
#endif
	mTimer.Start();

	mMusic = new Music();
	mSoundSystem = new TodFoley();
	mEffectSystem = new EffectSystem();
	mEffectSystem->EffectSystemInitialize();

	mKonamiCheck = new TypingCheck();
	mKonamiCheck->AddKeyCode(KeyCode::KEYCODE_UP);
	mKonamiCheck->AddKeyCode(KeyCode::KEYCODE_UP);
	mKonamiCheck->AddKeyCode(KeyCode::KEYCODE_DOWN);
	mKonamiCheck->AddKeyCode(KeyCode::KEYCODE_DOWN);
	mKonamiCheck->AddKeyCode(KeyCode::KEYCODE_LEFT);
	mKonamiCheck->AddKeyCode(KeyCode::KEYCODE_RIGHT);
	mKonamiCheck->AddKeyCode(KeyCode::KEYCODE_LEFT);
	mKonamiCheck->AddKeyCode(KeyCode::KEYCODE_RIGHT);
	mKonamiCheck->AddChar('b');
	mKonamiCheck->AddChar('a');
	mMustacheCheck = new TypingCheck("mustache");
	mMoustacheCheck = new TypingCheck("moustache");
	mSuperMowerCheck = new TypingCheck("trickedout");
	mSuperMowerCheck2 = new TypingCheck("tricked out");
	mFutureCheck = new TypingCheck("future");
	mPinataCheck = new TypingCheck("pinata");
	mDanceCheck = new TypingCheck("dance");
	mDaisyCheck = new TypingCheck("daisies");
	mSukhbirCheck = new TypingCheck("sukhbir");

#if defined(_DEBUG) || defined(BETA_BUILD)  // 原为 #ifdef _DEBUG；测试版也编了这一段；说明见档尾（BETA_BUILD 的区块）
	aDuration = mTimer.GetDuration();
	TodTrace("loading: 'system' %d ms", aDuration);
#endif
	mTimer.Start();

	ReanimatorLoadDefinitions(gLawnReanimationArray, ReanimationType::NUM_REANIMS);
	ReanimatorEnsureDefinitionLoaded(ReanimationType::REANIM_LOADBAR_SPROUT, true);
	ReanimatorEnsureDefinitionLoaded(ReanimationType::REANIM_LOADBAR_ZOMBIEHEAD, true);

#if defined(_DEBUG) || defined(BETA_BUILD)  // 原为 #ifdef _DEBUG；测试版也编了这一段；说明见档尾（BETA_BUILD 的区块）
	aDuration = mTimer.GetDuration();
	TodTrace("loading: 'loaderbar' %d ms", aDuration);
#endif
	mTimer.Start();
}

















//0x4522A0
bool LawnApp::ChangeDirHook(const char* theIntendedPath)
{
	return false;









}

void LawnApp::Start()  //0x4522B0
{
	if (mLoadingFailed)
		return;




	SexyAppBase::Start();

}





void LawnApp::ToggleSlowMo()
{
	gSlowMoCounter = 0;
	gSlowMo = !gSlowMo;
	gFastMo = false;
}

void LawnApp::ToggleFastMo()
{
	gFastMo = !gFastMo;
	gSlowMo = false;
}

bool LawnApp::DebugKeyDown(int theKey)  //0x4522C0
{
	if (SexyAppBase::DebugKeyDown(theKey))  // [1051] 原版是 call; test al,al; setne al（0x4522C5），不是直接 return 被调函数的结果
		return true;
	return false;

}

void LawnApp::HandleCmdLineParam(const std::string& theParamName, const std::string& theParamValue)  //0x4522E0
{
	if (theParamName == "-tod")
	{
	#if defined(_DEBUG) || defined(BETA_BUILD)  // 原为 #ifdef _DEBUG；测试版也编了这一段；说明见档尾（BETA_BUILD 的区块）
		mTodCheatKeys = true;
		mDebugKeysEnabled = true;
		return;
	#endif
	}
	SexyApp::HandleCmdLineParam(theParamName, theParamValue);  // [1051] 原为放在 else 里（-tod 时不转给基底类别）；原版 0x452304 不论参数是不是 -tod 都调用
}

bool LawnApp::UpdatePlayerProfileForFinishingLevel()  //0x452310
{
	bool aUnlockedNewChallenge = false;

	if (IsAdventureMode())
	{
		// [1051] 原为三处各读 mBoard->mLevel。原版只在开头读一次放 ecx，452363 lea eax,[ecx+1]、45237D cmp ecx,22h 都沿用（中间写过 mPlayerInfo 的成员也没有重读）
		int aLevel = mBoard->mLevel;
		if (aLevel == FINAL_LEVEL)
		{
			mPlayerInfo->SetLevel(1);  // 存档回到第 1-1 关
			mPlayerInfo->mFinishedAdventure++;  // 完成冒险模式周目数增加 1 次
			if (mPlayerInfo->mFinishedAdventure == 1)
			{
				mPlayerInfo->mNeedsMessageOnGameSelector = 1;
			}
		}
		else
		{
			mPlayerInfo->SetLevel(aLevel + 1);  // 存档进入下一关
		}

		if (!HasFinishedAdventure() && aLevel == 34)
		{
			mPlayerInfo->mNeedsMagicTacoReward = 1;
		}
	}
	else if (IsSurvivalMode())
	{
		if (mBoard->IsFinalSurvivalStage())
		{
			aUnlockedNewChallenge = !HasBeatenChallenge(mGameMode);
			mBoard->SurvivalSaveScore();

			if (aUnlockedNewChallenge && HasFinishedAdventure())
			{
				int aNumTrophies = GetNumTrophies(ChallengePage::CHALLENGE_PAGE_SURVIVAL);
				if (aNumTrophies != 8 && aNumTrophies != 9)
				{
					mPlayerInfo->mHasNewSurvival = true;
				}
			}
		}
	}
	else if (IsPuzzleMode())
	{
		aUnlockedNewChallenge = !HasBeatenChallenge(mGameMode);
		mPlayerInfo->mChallengeRecords[GetCurrentChallengeIndex()]++;

		if (!HasFinishedAdventure() && (mGameMode == GameMode::GAMEMODE_SCARY_POTTER_3 || mGameMode == GameMode::GAMEMODE_PUZZLE_I_ZOMBIE_3))
		{
			aUnlockedNewChallenge = false;
		}

		if (aUnlockedNewChallenge)
		{
			if (IsScaryPotterLevel())
			{
				mPlayerInfo->mHasNewVasebreaker = 1;
			}
			else
			{
				mPlayerInfo->mHasNewIZombie = 1;
			}
		}
	}
	else
	{
		aUnlockedNewChallenge = !HasBeatenChallenge(mGameMode);
		mPlayerInfo->mChallengeRecords[GetCurrentChallengeIndex()]++;

		if (aUnlockedNewChallenge && HasFinishedAdventure())
		{
			int aNumTrophies = GetNumTrophies(ChallengePage::CHALLENGE_PAGE_CHALLENGE);
			if (aNumTrophies <= 17)
			{
				mPlayerInfo->mHasNewMiniGame = 1;
			}
		}
	}

	WriteCurrentUserConfig();

	return aUnlockedNewChallenge;
}
void LawnApp::CheckForGameEnd()  //0x4524F0
{
	if (mBoard == NULL || !mBoard->mLevelComplete)
		return;

	bool aUnlockedNewChallenge = UpdatePlayerProfileForFinishingLevel();

	if (IsAdventureMode())
	{
		int aLevel = mBoard->mLevel;
		KillBoard();

		if (IsFirstTimeAdventureMode() && aLevel < 50)
		{
			ShowAwardScreen(AwardType::AWARD_FOR_LEVEL);
		}
		else if (aLevel == FINAL_LEVEL)
		{
			if (mPlayerInfo->mFinishedAdventure == 1)
			{
				ShowAwardScreen(AwardType::AWARD_FOR_LEVEL);
			}
			else
			{
				ShowAwardScreen(AwardType::AWARD_CREDITS_ZOMBIE_NOTE);
			}
		}
		else if (aLevel == 9 || aLevel == 19 || aLevel == 29 || aLevel == 39 || aLevel == 49)
		{
			ShowAwardScreen(AwardType::AWARD_FOR_LEVEL);
		}
		else
		{
			PreNewGame(mGameMode, false);
		}
	}
	else if (IsSurvivalMode())
	{
		if (mBoard->IsFinalSurvivalStage())
		{
			KillBoard();

			if (aUnlockedNewChallenge && HasFinishedAdventure())
			{
				ShowAwardScreen(AwardType::AWARD_FOR_LEVEL);
			}
			else
			{
				ShowChallengeScreen(ChallengePage::CHALLENGE_PAGE_SURVIVAL);
			}
		}
		else
		{
			mBoard->mChallenge->mSurvivalStage++;
			KillSeedChooserScreen();  // [1051] 原为 KillGameSelector()
			mBoard->InitSurvivalStage();
		}
	}
	else if (IsPuzzleMode())
	{
		KillBoard();

		if (aUnlockedNewChallenge)
		{
			ShowAwardScreen(AwardType::AWARD_FOR_LEVEL);
		}
		else
		{
			ShowChallengeScreen(ChallengePage::CHALLENGE_PAGE_PUZZLE);
		}
	}
	else
	{
		KillBoard();

		if (aUnlockedNewChallenge && HasFinishedAdventure())
		{
			ShowAwardScreen(AwardType::AWARD_FOR_LEVEL);
		}
		else
		{
			ShowChallengeScreen(ChallengePage::CHALLENGE_PAGE_CHALLENGE);
		}
	}
}

void LawnApp::UpdatePlayTimeStats()
{
	static int aLastTime = -1;

	int aTickCount = GetTickCount();
	int aSession = (aTickCount - aLastTime) / 1000;

	if (mPlayerInfo && !mPlayerInfo->mHasUsedCheatKeys && !mDebugKeysEnabled && mTodCheatKeys)
	{
		mPlayerInfo->mHasUsedCheatKeys = 1;
	}

	if (aLastTime == -1)
	{
		aLastTime = aTickCount;
		return;
	}

	if (aSession > 0)
	{
		aLastTime = aTickCount;

		if ((mBoard == NULL || !mBoard->mPaused) && mHasFocus && mLastTimerTime - mLastUserInputTick <= 10000)
		{
			mPlayTimeActiveSession += aSession;

			if (mBoard)
			{
				mBoard->mPlayTimeActiveLevel += aSession;
			}

			if (mPlayerInfo)
			{
				mPlayerInfo->mPlayTimeActivePlayer += aSession;
			}
		}
		else
		{
			mPlayTimeInactiveSession += aSession;

			if (mBoard)
			{
				mBoard->mPlayTimeInactiveLevel += aSession;
			}

			if (mPlayerInfo)
			{
				mPlayerInfo->mPlayTimeInactivePlayer += aSession;
			}
		}
	}
}












//0x452650
void LawnApp::UpdateFrames()
{
	if (!mActive || mMinimized)  // 原为一句 if ((!mActive || mMinimized) && mBoard)：测试版的行号表里两个判断分在第 2868、2870 行，呼叫在第 2873 行
	{
		if (mBoard)
		{

			mBoard->ResetFPSStats();
		}
	}
#if defined(_DEBUG) || defined(BETA_BUILD)  // 原为 #ifdef _DEBUG；测试版也编了这一段；说明见档尾（BETA_BUILD 的区块）
	UpdatePlayTimeStats();
#endif
	int aUpdateCount = 1;

	if (gSlowMo)
	{
		++gSlowMoCounter;
		if (gSlowMoCounter >= 4)  // [1051] 上游两支相反（if (gSlowMoCounter < 4) aUpdateCount = 0; else gSlowMoCounter = 0;）。原版归零的那一支在前（4526B7 jl; 4526B9 mov [gSlowMoCounter],0）
		{
			gSlowMoCounter = 0;
		}
		else
		{
			aUpdateCount = 0;
		}
	}
	else if (gFastMo)
	{
		aUpdateCount = 20;
	}

	for (int i = 0; i < aUpdateCount; i++)
	{
		mAppCounter++;
		
		if (mBoard)
		{
			mBoard->ProcessDeleteQueue();
		}

		SexyApp::UpdateFrames();

		mMusic->MusicUpdate();

		if (mLoadingThreadCompleted && mEffectSystem)
		{
			mEffectSystem->ProcessDeleteQueue();
		}

		CheckForGameEnd();
	}
}


















// 测试版 PDB 在 LawnApp.obj 有这 5 个 S_CONSTANT：名字、数值照它，型别记的就是 const int；放在 UpdateFrames 与 LoadGroup 之间是选的
const int LAWN_SOUND_AVE_MS_TO_LOAD = 54;
const int LAWN_FONT_AVE_MS_TO_LOAD = 54;
const int LAWN_PARTICLE_AVE_MS_TO_LOAD = 6;
const int LAWN_REANIM_AVE_MS_TO_LOAD = 68;
const int CRAVE_DAVE_BLINK_RATE = 400;







//0x452740
void LawnApp::LoadGroup(const char* theGroupName, const int theGroupAveMsToLoad)
{
	PerfTimer aTimer;
	aTimer.Start();

	mResourceManager->StartLoadResources(theGroupName);

	while (!mShutdown && !mCloseRequest && !mLoadingFailed && TodLoadNextResource())
	{





		mCompletedLoadingThreadTasks += theGroupAveMsToLoad;
	}

	if (mShutdown || mCloseRequest)
		return;

	// [1051] 原为 if (HadError() || !ExtractResourcesByName(…)) { … }。原版 452846 HadError 成立就落到紧接着的失败那一支，
	//        45287D ExtractResourcesByName 失败时 je 452848 跳回同一支（两个 if 内容相同、被合并）
	if (mResourceManager->HadError())
	{
		ShowResourceError();
		mLoadingFailed = true;
		return;
	}


	if (!ExtractResourcesByName(mResourceManager, theGroupName))
	{
		ShowResourceError();
		mLoadingFailed = true;
		return;  // [1051] 原版 452855 写 mLoadingFailed 之后 45285C～45286E 就离开函数（还原 fs:[0] / ret 8），不再算 GetNumResources（45289B 只在成功时走到）
	}

	int aTotalGroupWeight = mResourceManager->GetNumResources(theGroupName) * theGroupAveMsToLoad;
	int aGroupTime = max((int)aTimer.GetDuration(), 0);  // [1051] 先转 int 再比较（0x4528AB）
	TraceLoadGroup(theGroupName, aGroupTime, aTotalGroupWeight, theGroupAveMsToLoad);

}

void LawnApp::LoadingThreadProc()  //0x4528E0
{
	if (!TodLoadResources("LoaderBar"))
		return;

	TodStringListLoad("Properties\\LawnStrings.txt");

	if (mTitleScreen)
	{
		mTitleScreen->mLoaderScreenIsLoaded = true;
	}

	const char* groups[] = { "LoadingFonts", "LoadingImages", "LoadingSounds" };
	int group_ave_ms_to_load[] = { 54, 9, 54 };
	for (int i = 0; i < 3; i++)
	{
		mNumLoadingThreadTasks += mResourceManager->GetNumResources(groups[i]) * group_ave_ms_to_load[i];
	}
	mNumLoadingThreadTasks += 636;
	mNumLoadingThreadTasks += GetNumPreloadingTasks();
	mNumLoadingThreadTasks += mMusic->GetNumLoadingTasks();

	PerfTimer aTimer;
	aTimer.Start();

	TodHesitationTrace("started loading");  // [1051] 原为 "start loading"
	TodHesitationBracket aHesitationResources("Resources");
	//TodHesitationTrace("loading thread start");  // [1051] 原版没有这个调用（字串不在 exe 里）

	LoadGroup("LoadingImages", 9);
	LoadGroup("LoadingFonts", LAWN_FONT_AVE_MS_TO_LOAD);
	if (mLoadingFailed || mShutdown || mCloseRequest)
		return;

	aHesitationResources.EndBracket();
	TodTrace("loading: '%s' %d ms", "resources", (int)aTimer.GetDuration());  // 字串照测试版 450260（原为 "loading '%s' %d ms"）；【会改变行为，只限 _DEBUG／BETA_BUILD】

	mMusic->MusicInit();
	int aDuration = max((int)aTimer.GetDuration(), 0);  // [1051] 先转 int 再比较（0x452ADB）
	aTimer.Start();
	// [1051] 上游只有一次 Start。原版 452AF8、452B01 连续两次 call 5A9290（PerfTimer::Start），中间没有别的程式码（推测中间有空巨集 TodTrace）
	aTimer.Start();

	// [1051] 原为 new PoolEffect();（值初始化，四个成员先清零：xor ecx,ecx / mov [eax],ecx …）。原版 452B06～452B12 new 之后直接存，
	//        没有清零（PoolEffect 没有建构函数）；四个成员 PoolEffectInitialize 都会写，结果相同
	mPoolEffect = new PoolEffect;
	mPoolEffect->PoolEffectInitialize();
	mZenGarden = new ZenGarden();
	mReanimatorCache = new ReanimatorCache();
	mReanimatorCache->ReanimatorCacheInitialize();
	TodFoleyInitialize(gLawnFoleyParamArray, LENGTH(gLawnFoleyParamArray));

	TodTrace("loading: '%s' %d ms", "stuff", (int)aTimer.GetDuration());  // 字串照测试版 450260（原为 "loading '%s' %d ms"）；【会改变行为，只限 _DEBUG／BETA_BUILD】
	aTimer.Start();

	TrailLoadDefinitions(gLawnTrailArray, LENGTH(gLawnTrailArray));
	TodTrace("loading: '%s' %d ms", "trail", (int)aTimer.GetDuration());  // 字串照测试版 450260（原为 "loading '%s' %d ms"）；【会改变行为，只限 _DEBUG／BETA_BUILD】
	aTimer.Start();
	//TodHesitationTrace("trail");  // [1051] 原版没有这个调用（0x4528E0 LoadingThreadProc 里只有 "started loading"、"finished loading" 两处）
	
	TodParticleLoadDefinitions(gLawnParticleArray, LENGTH(gLawnParticleArray));
	aDuration = max((int)aTimer.GetDuration(), 0);  // [1051] 先转 int 再比较（452BB3）
	aTimer.Start();

	PreloadForUser();
	if (mLoadingFailed || mShutdown || mCloseRequest)
		return;

	aDuration = max((int)aTimer.GetDuration(), 0);  // [1051] 先转 int 再比较（452BFB）
	aTimer.Start();

	GetNumPreloadingTasks();
	LoadGroup("LoadingSounds", LAWN_SOUND_AVE_MS_TO_LOAD);
	TodHesitationTrace("finished loading");
}











//0x452C60
void LawnApp::FastLoad(GameMode theGameMode)
{
	if (mShutdown)
		return;



	mWidgetManager->RemoveWidget(mTitleScreen);
	SafeDeleteWidget(mTitleScreen);
	mTitleScreen = NULL;

	PreNewGame(theGameMode, false);
}

void LawnApp::LoadingCompleted()  //0x452CB0
{
	mWidgetManager->RemoveWidget(mTitleScreen);
	SafeDeleteWidget(mTitleScreen);
	mTitleScreen = NULL;
	mResourceManager->DeleteImage("IMAGE_TITLESCREEN");

	ShowGameSelector();
}


// 上游在 FastLoad 与 LoadingCompleted 之间。测试版 lawnapp.cpp 在空函数折叠的 50F280 有四段行号，其中 3106～3109 在 LoadingCompleted 与 URLOpenFailed 之间＝类别的宣告次序（LoadingCompleted、LoadingThreadCompleted、URLOpenFailed）
void LawnApp::LoadingThreadCompleted()
{
}

void LawnApp::URLOpenFailed(const std::string& theURL)  //0x452D80
{
	SexyAppBase::URLOpenFailed(theURL);

	KillDialog(Dialogs::DIALOG_OPENURL_WAIT);

	CopyToClipboard(theURL);
	std::string aString = "Please open the following URL in your browser\n\n" + theURL +
		"\n\nFor your convenience, this URL has already been copied to your clipboard.";
	DoDialog(Dialogs::DIALOG_OPENURL_WAIT, true, _S("Open Browser"), StringToSexyStringFast(aString), _S("OK"), Dialog::BUTTONS_FOOTER);  // [1051] 上游第 4、5 个参数相反
}

void LawnApp::URLOpenSucceeded(const std::string& theURL)  //0x452EE0
{
	SexyApp::URLOpenSucceeded(theURL);  // [1051] 原为 SexyAppBase::URLOpenSucceeded()。原版 452EE8 call 5D3E00（SexyApp::URLOpenSucceeded）
	KillDialog(Dialogs::DIALOG_OPENURL_WAIT);
}

bool LawnApp::OpenURL(const std::string& theURL, bool shutdownOnOpen)  //0x452F00
{
	DoDialog(Dialogs::DIALOG_OPENURL_WAIT, true, _S("Opening Browser"), _S("Opening Browser"), _S(""), Dialog::BUTTONS_NONE);
	DrawDirtyStuff();

	return SexyAppBase::OpenURL(theURL, shutdownOnOpen);
}

void LawnApp::ConfirmQuit()  //0x453040
{
	SexyString aBody = TodStringTranslate(_S("[QUIT_MESSAGE]"));
	SexyString aHeader = TodStringTranslate(_S("[QUIT_HEADER]"));

	LawnDialog* aDialog = (LawnDialog*)DoDialog(Dialogs::DIALOG_QUIT, true, aHeader, aBody, _S(""), Dialog::BUTTONS_OK_CANCEL);
	aDialog->mLawnYesButton->mLabel = TodStringTranslate(_S("[QUIT_BUTTON]"));




	CenterDialog(aDialog, aDialog->mWidth, aDialog->mHeight);
}

void LawnApp::ConfirmCheckForUpdates()  // 说明见档尾（LawnApp::ConfirmCheckForUpdates）
{
}

void LawnApp::CheckForUpdates()
{
}

void LawnApp::PreDisplayHook()  //0x4531D0
{
	SexyApp::PreDisplayHook();
}

void LawnApp::EndLevel()
{
	KillBoard();

	if (IsAdventureMode())
	{
		NewGame();
	}








	// [1051] 原为把 NewGame() 的内容展开写在这里（MakeNewBoard、InitLevel、…、StartLevelIntro），而且开头是 mFirstTimeGameSelector = true；
	// 原版（内联于 0x43C927–0x43C941）是冒险模式调用 NewGame() 两次、其他模式一次
	NewGame();
}

// 次序照测试版 LawnApp.cpp 的行号表：PreDisplayHook 第 3160～3161 行、EndLevel 第 3165～3182 行、
void LawnApp::ButtonPress(int theId)  //        ButtonPress 第 3187～3188 行、ButtonDepress 第 3191～3316 行（ButtonPress 是空函数，测试版把它和别的空函数合并，要照模组符号的次序才认得出来）。原版没有 EndLevel、ButtonPress 自己的本体，谁先谁后在映像里看不出来
{
}

void LawnApp::ButtonDepress(int theId)  //0x4531E0
{

	if (theId % 10000 >= 2000 && theId % 10000 < 3000)  // 按钮编号 theId ∈ [2000, 3000) 时，表示按下 theId - 2000 编号的对话中的“是”按钮
	{
		switch (theId - 2000)
		{
		case Dialogs::DIALOG_NEW_GAME:
			KillDialog(Dialogs::DIALOG_NEW_GAME);
			ShowGameSelector();
			return;

		case Dialogs::DIALOG_QUIT:  // 说明见档尾（LawnApp::ButtonDepress）
			KillDialog(Dialogs::DIALOG_QUIT);
			SendMessage(mHWnd, WM_CLOSE, NULL, NULL);
			return;

		case Dialogs::DIALOG_NEWOPTIONS:
			KillNewOptionsDialog();
			return;

		case Dialogs::DIALOG_PREGAME_NAG:
			DoRegister();
			return;

		case Dialogs::DIALOG_LOAD_GAME:
			return;

		case Dialogs::DIALOG_NAG:
			KillDialog(Dialogs::DIALOG_NAG);
			DoRegister();
			return;

		case Dialogs::DIALOG_CONFIRM_UPDATE_CHECK:
			KillDialog(Dialogs::DIALOG_CONFIRM_UPDATE_CHECK);
			CheckForUpdates();
			return;













		case Dialogs::DIALOG_NO_MORE_MONEY:
			KillDialog(Dialogs::DIALOG_NO_MORE_MONEY);
			mBoard->AddSunMoney(100);
			return;

		case Dialogs::DIALOG_BONUS:
			KillDialog(Dialogs::DIALOG_BONUS);
			return;

		case Dialogs::DIALOG_PAUSED:
			KillDialog(Dialogs::DIALOG_PAUSED);
			return;

		case Dialogs::DIALOG_INFO:
			KillDialog(Dialogs::DIALOG_INFO);
			return;









		case Dialogs::DIALOG_CONFIRM_BACK_TO_MAIN:
			KillDialog(Dialogs::DIALOG_CONFIRM_BACK_TO_MAIN);
			mBoardResult = BoardResult::BOARDRESULT_QUIT;
			mBoard->TryToSaveGame();
			DoBackToMain();
			return;

		case Dialogs::DIALOG_USERDIALOG: FinishUserDialog(true); return;
		case Dialogs::DIALOG_CREATEUSER: FinishCreateUserDialog(true); return;
		case Dialogs::DIALOG_CHEAT: FinishCheatDialog(true); return;  // [1051] 以下原为 CONFIRMDELETEUSER、RENAMEUSER、CREATEUSERERROR、CHEAT 的次序。原版 4533B2／4533CC／4533DB／4533EC 是 CHEAT、RENAMEUSER、CONFIRMDELETEUSER、CREATEUSERERROR
		case Dialogs::DIALOG_RENAMEUSER: FinishRenameUserDialog(true); return;
		case Dialogs::DIALOG_CONFIRMDELETEUSER: FinishConfirmDeleteUserDialog(true); return;
		case Dialogs::DIALOG_CREATEUSERERROR: case Dialogs::DIALOG_RENAMEUSERERROR: FinishNameError(theId - 2000); return;

		case Dialogs::DIALOG_RESTARTCONFIRM: FinishRestartConfirmDialog(); return;
		case Dialogs::DIALOG_TIMESUP: FinishTimesUpDialog(); return;
		case 20008: KillDialog(20008); KillDialog(Dialogs::DIALOG_CHECKING_UPDATES); return;
		default: KillDialog(theId - 2000); return;
		}
	}

	if (theId % 10000 >= 3000 && theId % 10000 < 4000)  // theId % 10000 ∈ [3000, 4000) 时，表示按下 theId - 3000 编号的对话中的“否”按钮  [1051] 第二个条件原为 theId < 4000
	{
		switch (theId - 3000)
		{










		case Dialogs::DIALOG_PREGAME_NAG:
			KillDialog(Dialogs::DIALOG_PREGAME_NAG);
			Shutdown();
			return;
		case Dialogs::DIALOG_LOAD_GAME: KillDialog(Dialogs::DIALOG_LOAD_GAME); return;
		case Dialogs::DIALOG_USERDIALOG: FinishUserDialog(false); return;
		case Dialogs::DIALOG_CREATEUSER: FinishCreateUserDialog(false); return;
		case Dialogs::DIALOG_CHEAT: FinishCheatDialog(false); return;  // [1051] 以下原为 CONFIRMDELETEUSER、RENAMEUSER、CHEAT 的次序。原版 453506／453526／453533 是 CHEAT、RENAMEUSER、CONFIRMDELETEUSER
		case Dialogs::DIALOG_RENAMEUSER: FinishRenameUserDialog(false); return;
		case Dialogs::DIALOG_CONFIRMDELETEUSER: FinishConfirmDeleteUserDialog(false); return;
		case Dialogs::DIALOG_TIMESUP: FinishTimesUpDialog(); return;
		case 10008: KillDialog(10008); KillDialog(Dialogs::DIALOG_CHECKING_UPDATES); return;

		default: KillDialog(theId - 3000); return;
		}
	}
}

void LawnApp::PlayFoley(FoleyType theFoleyType)  //0x453630
{
	if (!mMuteSoundsForCutscene)
	{
		mSoundSystem->PlayFoley(theFoleyType);
	}
}
void LawnApp::PlayFoleyPitch(FoleyType theFoleyType, float thePitch)  //0x453650
{
	if (!mMuteSoundsForCutscene)
	{
		mSoundSystem->PlayFoleyPitch(theFoleyType, thePitch);
	}
}
SexyString LawnApp::GetStageString(int theLevel)  //0x453670
{
	int aArea = ClampInt((theLevel - 1) / LEVELS_PER_AREA + 1, 1, ADVENTURE_AREAS + 1);
	int aSub = theLevel - (aArea - 1) * LEVELS_PER_AREA;
	return StrFormat("%d-%d", aArea, aSub);
}

int LawnApp::GetCurrentChallengeIndex()
{
	return (int)mGameMode - (int)GameMode::GAMEMODE_SURVIVAL_NORMAL_STAGE_1;
}

const ChallengeDefinition& LawnApp::GetCurrentChallengeDef()  // 原为传回 ChallengeDefinition&。测试版 44A8B0 的修饰名是 ?GetCurrentChallengeDef@LawnApp@@QAEABVChallengeDefinition@@XZ（const&）
{
	return GetChallengeDefinition(GetCurrentChallengeIndex());
}
bool LawnApp::IsAdventureMode()
{
	if (mGameMode == GameMode::GAMEMODE_ADVENTURE)  // 说明见档尾（LawnApp::IsAdventureMode）
	{
		return true;
	}
	else
	{
		return false;
	}
}
bool LawnApp::IsSurvivalMode()  //0x4536D0
{
	if (mGameMode >= GameMode::GAMEMODE_SURVIVAL_NORMAL_STAGE_1 && mGameMode <= GameMode::GAMEMODE_SURVIVAL_ENDLESS_STAGE_5)
	{
		return true;
	}


	return false;

}
bool LawnApp::IsPuzzleMode()  //0x4536F0
{
	if (mGameMode >= GameMode::GAMEMODE_SCARY_POTTER_1 && mGameMode <= GameMode::GAMEMODE_SCARY_POTTER_ENDLESS)  // [1051] 原为两个范围用 || 连在一句 return 里。原版各自返回（4536FE jg / 453700 mov al,1 / ret；453703 cmp eax,3Dh / jl / cmp eax,46h / jle 453700）
	{
		return true;
	}
	if (mGameMode >= GameMode::GAMEMODE_PUZZLE_I_ZOMBIE_1 && mGameMode <= GameMode::GAMEMODE_PUZZLE_I_ZOMBIE_ENDLESS)
	{
		return true;
	}


	return false;

}
//0x453710
bool LawnApp::IsChallengeMode()
{
	if (!IsAdventureMode() && !IsPuzzleMode() && !IsSurvivalMode())
	{
		return true;
	}


	return false;

}
bool LawnApp::IsContinuousChallenge()  //0x453740
{
	if (
		IsArtChallenge() || 
		IsSlotMachineLevel() || 
		IsFinalBossLevel() || 
		mGameMode == GameMode::GAMEMODE_CHALLENGE_BEGHOULED || 
		mGameMode == GameMode::GAMEMODE_UPSELL || 
		mGameMode == GameMode::GAMEMODE_INTRO || 
		mGameMode == GameMode::GAMEMODE_CHALLENGE_BEGHOULED_TWIST)
		return true;
	return false;
}
bool LawnApp::IsArtChallenge()
{
	if (mBoard == NULL)

		return false;
	if (
		mGameMode == GameMode::GAMEMODE_CHALLENGE_ART_CHALLENGE_1 || 
		mGameMode == GameMode::GAMEMODE_CHALLENGE_ART_CHALLENGE_2 || 
		mGameMode == GameMode::GAMEMODE_CHALLENGE_SEEING_STARS)

		return true;



	return false;

}

bool LawnApp::IsSquirrelLevel()  //0x4537B0
{
	if (mBoard == NULL)  // 说明见档尾（LawnApp::IsSquirrelLevel）
	{
		return false;
	}
	if (mGameMode == GameMode::GAMEMODE_CHALLENGE_SQUIRREL)
		return true;
	return false;





}

bool LawnApp::IsIZombieLevel()  //0x4537D0
{
	if (mBoard == NULL)

		return false;
	if (
		mGameMode == GameMode::GAMEMODE_PUZZLE_I_ZOMBIE_1 ||
		mGameMode == GameMode::GAMEMODE_PUZZLE_I_ZOMBIE_2 ||
		mGameMode == GameMode::GAMEMODE_PUZZLE_I_ZOMBIE_3 ||
		mGameMode == GameMode::GAMEMODE_PUZZLE_I_ZOMBIE_4 ||
		mGameMode == GameMode::GAMEMODE_PUZZLE_I_ZOMBIE_5 ||
		mGameMode == GameMode::GAMEMODE_PUZZLE_I_ZOMBIE_6 ||
		mGameMode == GameMode::GAMEMODE_PUZZLE_I_ZOMBIE_7 ||
		mGameMode == GameMode::GAMEMODE_PUZZLE_I_ZOMBIE_8 ||
		mGameMode == GameMode::GAMEMODE_PUZZLE_I_ZOMBIE_9 ||
		mGameMode == GameMode::GAMEMODE_PUZZLE_I_ZOMBIE_ENDLESS)

		return true;



	return false;

}

bool LawnApp::IsShovelLevel()  //0x453820
{
	if (mBoard == NULL)  // [1051] 同 IsSquirrelLevel（453827 jne / xor al,al / ret；45382C cmp [eax+7F8h],2Eh / sete al / ret）
	{
		return false;
	}
	if (mGameMode == GameMode::GAMEMODE_CHALLENGE_SHOVEL)
		return true;
	return false;





}

bool LawnApp::IsWallnutBowlingLevel()  //0x453840
{
	if (mBoard == NULL)
	{
		return false;
	}

	if (mGameMode == GameMode::GAMEMODE_CHALLENGE_WALLNUT_BOWLING || mGameMode == GameMode::GAMEMODE_CHALLENGE_WALLNUT_BOWLING_2)
	{
		return true;
	}
	if (IsAdventureMode() && mPlayerInfo->mLevel == 5)
		return true;




	return false;

}

bool LawnApp::IsSlotMachineLevel()  //0x453870
{
	if (mBoard == NULL)  // [1051] 同 IsSquirrelLevel（453877 jne / xor al,al / ret；45387C cmp / sete al / ret）
	{
		return false;
	}
	if (mGameMode == GameMode::GAMEMODE_CHALLENGE_SLOT_MACHINE)
		return true;
	return false;





}

bool LawnApp::IsWhackAZombieLevel()  //0x453890
{
	if (mBoard == NULL)
	{
		return false;
	}
	if (mGameMode == GameMode::GAMEMODE_CHALLENGE_WHACK_A_ZOMBIE)
	{
		return true;
	}
	if (IsAdventureMode() && mPlayerInfo->mLevel == 15)
	{
		return true;
	}


	return false;

}

bool LawnApp::IsLittleTroubleLevel()  //0x4538C0
{
	if (mBoard == NULL)  // [1051] 原为一句 return，全部条件连在一起。原版和 IsWhackAZombieLevel 同一种写法——每个条件各自返回，第一个 return true 的区块紧接在第一个比较后面（4538D2 jne 4538D7 / 4538D4 mov al,1 / ret），后面的条件往回跳进它（4538E5 je 4538D4）
	{
		return false;
	}
	if (mGameMode == GameMode::GAMEMODE_CHALLENGE_LITTLE_TROUBLE)
	{
		return true;
	}
	if (IsAdventureMode() && mPlayerInfo->mLevel == 25)
	{
		return true;
	}


	return false;

}

bool LawnApp::IsScaryPotterLevel()  //0x4538F0
{
	if (mGameMode >= GameMode::GAMEMODE_SCARY_POTTER_1 && mGameMode <= GameMode::GAMEMODE_SCARY_POTTER_ENDLESS)
	{
		return true;
	}
	if (IsAdventureMode() && mPlayerInfo->mLevel == 35)
	{
		return true;
	}


	return false;

}

bool LawnApp::IsStormyNightLevel()  //0x453920
{
	if (mBoard == NULL)
	{
		return false;
	}
	if (mGameMode == GameMode::GAMEMODE_CHALLENGE_STORMY_NIGHT)
	{
		return true;
	}
	if (IsAdventureMode() && mPlayerInfo->mLevel == 40)
	{
		return true;
	}


	return false;

}

bool LawnApp::IsBungeeBlitzLevel()  //0x453950
{
	if (mBoard == NULL)
	{
		return false;
	}
	if (mGameMode == GameMode::GAMEMODE_CHALLENGE_BUNGEE_BLITZ)
	{
		return true;
	}
	if (IsAdventureMode() && mPlayerInfo->mLevel == 45)
	{
		return true;
	}


	return false;

}

bool LawnApp::IsMiniBossLevel()  //0x453980
{
	if (mBoard == NULL)
	{
		return false;
	}
	if (IsAdventureMode() && mPlayerInfo->mLevel == 10)  // [1051] 原为三个条件用 || 连在一句 return 里。原版每个条件各自返回：第一个 return true 的区块紧接第一个条件（45399D jne 4539A2 / 45399F mov al,1 / ret），后两个条件往回跳进它（4539B0 je 45399F、4539BC je 45399F）
	{
		return true;
	}
	if (IsAdventureMode() && mPlayerInfo->mLevel == 20)
	{
		return true;
	}
	if (IsAdventureMode() && mPlayerInfo->mLevel == 30)
	{
		return true;
	}








	return false;

}

bool LawnApp::IsFinalBossLevel()  //0x4539D0
{
	if (mBoard == NULL)
	{
		return false;
	}
	if (mGameMode == GameMode::GAMEMODE_CHALLENGE_FINAL_BOSS)
	{
		return true;
	}
	if (IsAdventureMode() && mPlayerInfo->mLevel == 50)
	{
		return true;
	}


	return false;

}


bool LawnApp::IsChallengeWithoutSeedBank()  //0x453A00
{
	if (
		mGameMode == GameMode::GAMEMODE_CHALLENGE_RAINING_SEEDS || 
		mGameMode == GameMode::GAMEMODE_UPSELL || 
		mGameMode == GameMode::GAMEMODE_INTRO || 
		IsWhackAZombieLevel() || 
		IsSquirrelLevel() || 
		IsScaryPotterLevel() || 
		mGameMode == GameMode::GAMEMODE_CHALLENGE_ZEN_GARDEN || 
		mGameMode == GameMode::GAMEMODE_TREE_OF_WISDOM)
		return true;
	return false;
}

//0x453A50
bool LawnApp::UpdateApp()
{
	if (mCloseRequest)
	{

		Shutdown();
		return false;
	}
	// 测试版在 SexyAppBase::UpdateApp() 的前后各有一段，1051 没有留下，所以不写；说明见档尾（LawnApp::UpdateApp）





	bool updated = SexyAppBase::UpdateApp();






	return updated;
}
//0x453A70
void LawnApp::CloseRequestAsync()
{


	mDeferredMessages.clear();
	mExitToTop = true;

	mCloseRequest = true;
}

SeedType LawnApp::GetAwardSeedForLevel(int theLevel)  //0x453A90
{
	int aArea = (theLevel - 1) / LEVELS_PER_AREA + 1;
	int aSub = (theLevel - 1) % LEVELS_PER_AREA + 1;
	int aSeedsHasGot = (aArea - 1) * 8 + aSub;  // 一般来说，每大关可以获得 8 种植物，每小关可以获得 1 种植物


	if (aSub >= 10)
	{
		aSeedsHasGot -= 2;  // 到达第 10 小关时，本大关中有 2 小关的奖励不是新植物
	}
	else if (aSub >= 5)
	{
		aSeedsHasGot -= 1;  // 到达第 5 小关时，本大关中有 1 小关的奖励不是新植物
	}

	if (aSeedsHasGot > 40)
	{
		aSeedsHasGot = 40;
	}
	
	return (SeedType)aSeedsHasGot;
}

int LawnApp::GetSeedsAvailable()  //0x453AC0
{
	int aLevel = mPlayerInfo->GetLevel();

	if (HasFinishedAdventure() || aLevel > 50)
	{
		return 49;
	}

	SeedType aSeedTypeMax = GetAwardSeedForLevel(aLevel);

	return min(49, aSeedTypeMax);
}






bool LawnApp::HasSeedType(SeedType theSeedType)  //0x453B20
{
	if (IsTrialStageLocked() && theSeedType >= SeedType::SEED_JALAPENO)
		return false;

	/*  优化
	if (theSeedType >= SeedType::SEED_TWINSUNFLOWER && theSeedType <= SeedType::SEED_IMITATER)
		return mPlayerInfo->mPurchases[theSeedType - SeedType::SEED_GATLINGPEA];
	*/

	if (theSeedType == SeedType::SEED_TWINSUNFLOWER)
		return mPlayerInfo->mPurchases[(int)StoreItem::STORE_ITEM_PLANT_TWINSUNFLOWER] > 0;
	if (theSeedType == SeedType::SEED_GLOOMSHROOM)
		return mPlayerInfo->mPurchases[(int)StoreItem::STORE_ITEM_PLANT_GLOOMSHROOM] > 0;
	if (theSeedType == SeedType::SEED_CATTAIL)
		return mPlayerInfo->mPurchases[(int)StoreItem::STORE_ITEM_PLANT_CATTAIL] > 0;
	if (theSeedType == SeedType::SEED_WINTERMELON)
		return mPlayerInfo->mPurchases[(int)StoreItem::STORE_ITEM_PLANT_WINTERMELON] > 0;
	if (theSeedType == SeedType::SEED_GOLD_MAGNET)
		return mPlayerInfo->mPurchases[(int)StoreItem::STORE_ITEM_PLANT_GOLD_MAGNET] > 0;
	if (theSeedType == SeedType::SEED_SPIKEROCK)
		return mPlayerInfo->mPurchases[(int)StoreItem::STORE_ITEM_PLANT_SPIKEROCK] > 0;
	if (theSeedType == SeedType::SEED_COBCANNON)
		return mPlayerInfo->mPurchases[(int)StoreItem::STORE_ITEM_PLANT_COBCANNON] > 0;
	if (theSeedType == SeedType::SEED_IMITATER)
		return mPlayerInfo->mPurchases[(int)StoreItem::STORE_ITEM_PLANT_IMITATER] > 0;

	if (theSeedType < GetSeedsAvailable())
		return true;
	return false;
}

bool LawnApp::SeedTypeAvailable(SeedType theSeedType)
{
	// [1051] 原为 ?: 运算式。原版没有这个函数的独立函数体；内联之后两支各自得到 al（CutScene::PreloadResources 4396E4 cmp [eax+1C0h],0 / setg al / jmp；
	//        4396F0 call HasSeedType / 4396F5 test al,al），和 HasSeedType 里的写法一样是 if (…) return 比较式;
	if (theSeedType == SeedType::SEED_GATLINGPEA)
		return mPlayerInfo->mPurchases[StoreItem::STORE_ITEM_PLANT_GATLINGPEA] > 0;
	return HasSeedType(theSeedType);
}

//0x453C30
Reanimation* LawnApp::AddReanimation(float theX, float theY, int aRenderOrder, ReanimationType theReanimationType)  // 名字照测试版 PDB：theRenderOrder→aRenderOrder
{
	return mEffectSystem->mReanimationHolder->AllocReanimation(theX, theY, aRenderOrder, theReanimationType);
}

TodParticleSystem* LawnApp::AddTodParticle(float theX, float theY, int aRenderOrder, ParticleEffect theEffect)  //0x453C80  // 名字照测试版 PDB：theRenderOrder→aRenderOrder
{
	return mEffectSystem->mParticleHolder->AllocParticleSystem(theX, theY, aRenderOrder, theEffect);
}

ReanimationID LawnApp::ReanimationGetID(Reanimation* theReanimation)
{
	return (ReanimationID)mEffectSystem->mReanimationHolder->mReanimations.DataArrayGetID(theReanimation);
}

Reanimation* LawnApp::ReanimationGet(ReanimationID theReanimID)  // 名字照测试版 PDB：theReanimationID→theReanimID
{
	return mEffectSystem->mReanimationHolder->mReanimations.DataArrayGet((unsigned int)theReanimID);
}

Reanimation* LawnApp::ReanimationTryToGet(ReanimationID theReanimID)  //0x453CB0  // 名字照测试版 PDB：theReanimationID→theReanimID
{
	return mEffectSystem->mReanimationHolder->mReanimations.DataArrayTryToGet((unsigned int)theReanimID);
}

ParticleSystemID LawnApp::ParticleGetID(TodParticleSystem* theParticle)
{
	return (ParticleSystemID)mEffectSystem->mParticleHolder->mParticleSystems.DataArrayGetID(theParticle);
}

TodParticleSystem* LawnApp::ParticleGet(ParticleSystemID theParticleID)  // 上游在 ReanimationGetID 与 ReanimationGet 之间（测试版那里只空 3 行）。测试版行号表在 ParticleGetID 与 ParticleTryToGet 之间空 7 行（3833～3839）＝空白、这个函数的 4 行、空白、下一个函数的首行；类别的宣告次序也是 ParticleGetID、ParticleGet、ParticleTryToGet
{
	return mEffectSystem->mParticleHolder->mParticleSystems.DataArrayGet((unsigned int)theParticleID);
}

TodParticleSystem* LawnApp::ParticleTryToGet(ParticleSystemID theParticleID)
{
	return mEffectSystem->mParticleHolder->mParticleSystems.DataArrayTryToGet((unsigned int)theParticleID);
}

void LawnApp::RemoveReanimation(ReanimationID theReanimationID)  //0x453CF0
{
	Reanimation* aReanim = ReanimationTryToGet(theReanimationID);
	if (aReanim)
	{

		aReanim->ReanimationDie();
	}
}

void LawnApp::RemoveParticle(ParticleSystemID theParticleID)
{
	TodParticleSystem* aParticle = ParticleTryToGet(theParticleID);
	if (aParticle)
	{

		aParticle->ParticleSystemDie();
	}
}

bool LawnApp::AdvanceCrazyDaveText()  //0x453D20
{
	int aNextMessage = mCrazyDaveMessageIndex + 1;  // [1051] 原为两处各写 mCrazyDaveMessageIndex + 1。原版 453D3A mov edi,[ebx+850h] / add edi,1 只算一次，453D8F push edi 再用：先存进局部变量

	SexyString aMessageName = StrFormat(_S("[CRAZY_DAVE_%d]"), aNextMessage);
	if (!TodStringListExists(aMessageName))
	{

		return false;
	}

	CrazyDaveTalkIndex(aNextMessage);

	return true;
}

SexyString LawnApp::GetCrazyDaveText(int theMessageIndex)  //0x453DC0
{
	SexyString aMessage = StrFormat(_S("[CRAZY_DAVE_%d]"), theMessageIndex);
	aMessage = TodReplaceString(aMessage, _S("{PLAYER_NAME}"), mPlayerInfo->mName);
	// [1051] 原为直接传 GetMoneyString(…)。原版 453E68～453EA1 由回传的字串取 c_str()、内联的 strlen 之后 call 404330 另建一个字串（453F88～453FC1 同）：
	aMessage = TodReplaceString(aMessage, _S("{MONEY}"), GetMoneyString(mPlayerInfo->mCoins).c_str());  //        传 c_str()，由 const char* 隐式建构参数
	int aCost = StoreScreen::GetItemCost(StoreItem::STORE_ITEM_PACKET_UPGRADE);
	aMessage = TodReplaceString(aMessage, _S("{UPGRADE_COST}"), GetMoneyString(aCost).c_str());

	return aMessage;
}

//0x454070
bool LawnApp::CanShowAlmanac()
{
	if (IsIceDemo())
		return false;

	if (mPlayerInfo == NULL)
	{
		return false;
	}
	if (HasFinishedAdventure())  // [1051] 原为 return A || B; 一句。原版两个条件是分开的 if：jle; mov al,1; ret; cmp [eax+0x24],0xF; setge al; ret（0x454081）
	{
		return true;
	}
	if (mPlayerInfo->mLevel >= 15)
		return true;
	return false;





}

bool LawnApp::CanShowStore()  //0x454090
{
	if (IsIceDemo())
		return false;

	if (mPlayerInfo == NULL)
		return false;

	// [1051] 原为三个条件用 || 连在一句 return 里。原版各自返回（4540A1 jle / 4540A3 mov al,1 / ret；4540AD jne 4540A3；4540AF cmp [eax+24h],19h / setge al / ret）
	if (HasFinishedAdventure())
		return true;

	if (mPlayerInfo->mHasSeenUpsell)
		return true;

	if (mPlayerInfo->mLevel >= 25)
		return true;
	return false;
}




//0x4540C0
bool LawnApp::CanShowZenGarden()
{
	if (mPlayerInfo == NULL)
		return false;

	if (IsTrialStageLocked())
		return false;

	// [1051] 原为两个条件用 || 连在一句 return 里。原版各自返回（454109 jle 454110 / 45410C mov al,1 / ret；454110 cmp [edi+24h],2Dh / setge al / ret）
	if (HasFinishedAdventure())
		return true;

	if (mPlayerInfo->mLevel >= 45)
		return true;
	return false;
}

bool LawnApp::IsNight()
{
	// 原为一个 if（IsIceDemo() || mPlayerInfo == NULL）与一个 return（三个关卡范围用 || 连起来）。测试版 44AD20 是一句一句的 if（行号 3966 mPlayerInfo、
	//        3970／3974／3978 三个范围，最后一个 cmp eax,32h / sete al 前面没有 xor：if／else），照这个写法。结果相同
	 
	if (IsIceDemo())
	{
		return false;
	}
	if (mPlayerInfo == NULL)
	{
		return false;
	}
	if (mPlayerInfo->mLevel >= 11 && mPlayerInfo->mLevel <= 20)
	{
		return true;
	}
	if (mPlayerInfo->mLevel >= 31 && mPlayerInfo->mLevel <= 40)
	{
		return true;
	}
	if (mPlayerInfo->mLevel == 50)
	{
		return true;
	}
	else
	{
		return false;
	}
}

bool LawnApp::IsSurvivalNormal(GameMode theGameMode)
{
	if (theGameMode >= GameMode::GAMEMODE_SURVIVAL_NORMAL_STAGE_1 && theGameMode <= GameMode::GAMEMODE_SURVIVAL_NORMAL_STAGE_5)  // [1051] 原为 aLevel = theGameMode - …STAGE_1，再比较。原版内联后是 add ecx,-1 / cmp ecx,4 / ja（例：Challenge::SpawnZombieWave 42696C），是直接比较两次的写法
		return true;
	return false;





}

bool LawnApp::IsSurvivalHard(GameMode theGameMode)
{
	if (theGameMode >= GameMode::GAMEMODE_SURVIVAL_HARD_STAGE_1 && theGameMode <= GameMode::GAMEMODE_SURVIVAL_HARD_STAGE_5)  // [1051] 同上（add eax,-6）
		return true;
	return false;





}

bool LawnApp::IsSurvivalEndless(GameMode theGameMode)
{
	if (theGameMode >= GameMode::GAMEMODE_SURVIVAL_ENDLESS_STAGE_1 && theGameMode <= GameMode::GAMEMODE_SURVIVAL_ENDLESS_STAGE_5)  // [1051] 同上（add eax,-0Bh；例：Challenge::InitZombieWavesSurvival 42578E）
		return true;
	return false;





}

bool LawnApp::IsEndlessScaryPotter(GameMode theGameMode)
{
	if (theGameMode == GameMode::GAMEMODE_SCARY_POTTER_ENDLESS)
		return true;
	return false;





}

bool LawnApp::IsEndlessIZombie(GameMode theGameMode)
{
	if (theGameMode == GameMode::GAMEMODE_PUZZLE_I_ZOMBIE_ENDLESS)
		return true;
	return false;





}


//0x454120
bool LawnApp::HasBeatenChallenge(GameMode theGameMode)
{
	if (mPlayerInfo == NULL)
		return false;

	int aChallengeIndex = theGameMode - GameMode::GAMEMODE_SURVIVAL_NORMAL_STAGE_1;
	TOD_ASSERT(aChallengeIndex >= 0 && aChallengeIndex < NUM_CHALLENGE_MODES);
	if (IsSurvivalNormal(theGameMode))
	{
		if (mPlayerInfo->mChallengeRecords[aChallengeIndex] >= SURVIVAL_NORMAL_FLAGS)
			return true;
		return false;
	}
	if (IsSurvivalHard(theGameMode))
	{
		if (mPlayerInfo->mChallengeRecords[aChallengeIndex] >= SURVIVAL_HARD_FLAGS)
			return true;
		return false;
	}
	// [1051] 原为三个条件用 || 连在一个 if 里。原版各自返回，都往回跳进开头那个 return false（454155 jbe 45412A、45415A je 45412A、45415F je 45412A）
	if (IsSurvivalEndless(theGameMode))
	{
		return false;
	}
	if (IsEndlessScaryPotter(theGameMode))
	{
		return false;
	}
	if (IsEndlessIZombie(theGameMode))
	{
		return false;
	}
	if (mPlayerInfo->mChallengeRecords[aChallengeIndex] > 0)
		return true;
	return false;
}






























PottedPlant* LawnApp::GetPottedPlantByIndex(int thePottedPlantIndex)
{
	TOD_ASSERT(thePottedPlantIndex >= 0 && thePottedPlantIndex < mPlayerInfo->mNumPottedPlants);
	return &mPlayerInfo->mPottedPlant[thePottedPlantIndex];
}

bool LawnApp::HasFinishedAdventure()  //0x454170
{
	if (mPlayerInfo && mPlayerInfo->mFinishedAdventure > 0)
	{
		return true;
	}


	return false;

}

bool LawnApp::IsFirstTimeAdventureMode()  //0x454190
{
	if (IsAdventureMode() && !HasFinishedAdventure())
	{
		return true;
	}


	return false;

}

bool LawnApp::CanSpawnYetis()
{
	const ZombieDefinition& aZombieDef = GetZombieDefinition(ZombieType::ZOMBIE_YETI);
	// [1051] 原为 return HasFinishedAdventure() && (… >= 2 || … >= …); 一句。原版内联在 return 处（40D675～40D69F）
	// 是三个出口、最后 setge al / ret；内联在 if 里的地方仍是直接分支
	if (!HasFinishedAdventure())
	{
		return false;
	}
	if (mPlayerInfo->mFinishedAdventure >= 2)
	{
		return true;
	}
	if (mPlayerInfo->mLevel >= aZombieDef.mStartingLevel)
		return true;
	return false;





}


//0x4541B0
void LawnApp::CrazyDaveEnter()
{
	TOD_ASSERT(mCrazyDaveState == CRAZY_DAVE_OFF);
	TOD_ASSERT(!ReanimationTryToGet(mCrazyDaveReanimID));

	Reanimation* aCrazyDaveReanim = AddReanimation(0.0f, 0.0f, 0, ReanimationType::REANIM_CRAZY_DAVE);
	aCrazyDaveReanim->mIsAttachment = true;
	aCrazyDaveReanim->SetBasePoseFromAnim("anim_idle_handing");
	mCrazyDaveReanimID = ReanimationGetID(aCrazyDaveReanim);
	aCrazyDaveReanim->PlayReanim("anim_enter", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 0, 24.0f);
	mCrazyDaveState = CrazyDaveState::CRAZY_DAVE_ENTERING;
	mCrazyDaveMessageIndex = -1;
	mCrazyDaveMessageText.clear();
	mCrazyDaveBlinkCounter = RandRangeInt(400, 800);

	if (mGameScene == GameScenes::SCENE_LEVEL_INTRO && IsStormyNightLevel())
	{
		aCrazyDaveReanim->mColorOverride = Color(64, 64, 64);
	}
}

void LawnApp::CrazyDaveDie()  //0x4542F0
{
	Reanimation* aCrazyDaveReanim = ReanimationTryToGet(mCrazyDaveReanimID);
	if (aCrazyDaveReanim == NULL)
		return;




	aCrazyDaveReanim->ReanimationDie();
	mCrazyDaveState = CrazyDaveState::CRAZY_DAVE_OFF;
	mCrazyDaveReanimID = ReanimationID::REANIMATIONID_NULL;
	mCrazyDaveMessageIndex = -1;
	mCrazyDaveMessageText.clear();
	CrazyDaveStopSound();
}

void LawnApp::CrazyDaveLeave()  //0x454350
{
	Reanimation* aCrazyDaveReanim = ReanimationTryToGet(mCrazyDaveReanimID);
	if (aCrazyDaveReanim == NULL)
		return;





	if (mCrazyDaveState == CrazyDaveState::CRAZY_DAVE_HANDING_TALKING || mCrazyDaveState == CrazyDaveState::CRAZY_DAVE_HANDING_IDLING)
	{
		CrazyDaveDoneHanding();
	}

	aCrazyDaveReanim->PlayReanim("anim_leave", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 20, 24.0f);
	aCrazyDaveReanim->SetImageOverride("Dave_mouths", NULL);
	mCrazyDaveState = CrazyDaveState::CRAZY_DAVE_LEAVING;
	mCrazyDaveMessageIndex = -1;
	mCrazyDaveMessageText.clear();
	CrazyDaveStopSound();
}

void LawnApp::CrazyDaveTalkIndex(int theMessageIndex)  //0x454430
{
	mCrazyDaveMessageIndex = theMessageIndex;
	SexyString aMessageText = GetCrazyDaveText(theMessageIndex);
	CrazyDaveTalkMessage(aMessageText);
}

void LawnApp::CrazyDaveDoneHanding()  //0x4544A0
{
	Reanimation* aCrazyDaveReanim = ReanimationGet(mCrazyDaveReanimID);
	ReanimatorTrackInstance* aHandTrackInstance = aCrazyDaveReanim->GetTrackInstanceByName("Dave_handinghand");
	AttachmentDie(aHandTrackInstance->mAttachmentID);

	TodTrace("DoneHanding");
}
void LawnApp::CrazyDaveStopSound()  //0x454520
{
	mSoundSystem->StopFoley(FoleyType::FOLEY_CRAZYDAVESHORT);
	mSoundSystem->StopFoley(FoleyType::FOLEY_CRAZYDAVELONG);
	mSoundSystem->StopFoley(FoleyType::FOLEY_CRAZYDAVEEXTRALONG);
	mSoundSystem->StopFoley(FoleyType::FOLEY_CRAZYDAVECRAZY);
}

void LawnApp::CrazyDaveTalkMessage(const SexyString& theMessage)  //0x454570
{
	Reanimation* aCrazyDaveReanim = ReanimationGet(mCrazyDaveReanimID);

	bool doHanding = false;
	if (theMessage.find(_S("{HANDING}")) != SexyString::npos)
	{
		doHanding = true;
	}
	if ((mCrazyDaveState == CrazyDaveState::CRAZY_DAVE_HANDING_TALKING || mCrazyDaveState == CrazyDaveState::CRAZY_DAVE_HANDING_IDLING) && !doHanding)
	{
		CrazyDaveDoneHanding();
	}

	bool doSound = true;
	if (theMessage.find(_S("{NO_SOUND}")) != SexyString::npos)
	{
		doSound = false;
	}
	else
	{
		CrazyDaveStopSound();
	}

	int aWordsCount = 0;
	bool isControlWord = false;
	for (int i = 0; i < (int)theMessage.size(); i++)  // [1051] 原版是有号比较（jl / jge）
	{
		if (theMessage[i] == _S('{'))
		{
			isControlWord = true;
		}
		else if (theMessage[i] == _S('}'))
		{
			isControlWord = false;
		}
		else if (!isControlWord)
		{
			aWordsCount++;
		}
	}

	aCrazyDaveReanim->SetImageOverride(_S("Dave_mouths"), NULL);

	if (mCrazyDaveState != CrazyDaveState::CRAZY_DAVE_TALKING || doSound)
	{
		if (doHanding)
		{
			aCrazyDaveReanim->PlayReanim("anim_talk_handing", ReanimLoopType::REANIM_LOOP, 50, 12.0f);

			if (doSound)
			{
				if (theMessage.find(_S("{SHORT_SOUND}")) != SexyString::npos)
				{
					PlayFoley(FoleyType::FOLEY_CRAZYDAVESHORT);
				}
				else if (theMessage.find(_S("{SCREAM}")) != SexyString::npos)
				{
					PlayFoley(FoleyType::FOLEY_CRAZYDAVESCREAM);
				}
				else
				{
					PlayFoley(FoleyType::FOLEY_CRAZYDAVELONG);
				}
			}
			
			mCrazyDaveState = CrazyDaveState::CRAZY_DAVE_HANDING_TALKING;
		}
		else if (theMessage.find(_S("{SHAKE}")) != SexyString::npos)
		{
			aCrazyDaveReanim->PlayReanim("anim_crazy", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 50, 12.0f);

			if (doSound)
			{
				PlayFoley(FoleyType::FOLEY_CRAZYDAVECRAZY);
			}

			mCrazyDaveState = CrazyDaveState::CRAZY_DAVE_TALKING;
		}
		else if (theMessage.find(_S("{SCREAM}")) != SexyString::npos)
		{
			aCrazyDaveReanim->PlayReanim("anim_smalltalk", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 50, 12.0f);

			if (doSound)
			{
				PlayFoley(FoleyType::FOLEY_CRAZYDAVESCREAM);
			}

			mCrazyDaveState = CrazyDaveState::CRAZY_DAVE_TALKING;
		}
		else if (theMessage.find(_S("{SCREAM2}")) != SexyString::npos)
		{
			aCrazyDaveReanim->PlayReanim("anim_mediumtalk", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 50, 12.0f);

			if (doSound)
			{
				PlayFoley(FoleyType::FOLEY_CRAZYDAVESCREAM2);
			}

			mCrazyDaveState = CrazyDaveState::CRAZY_DAVE_TALKING;
		}
		else if (theMessage.find(_S("{SHOW_WALLNUT}")) != SexyString::npos)
		{
			aCrazyDaveReanim->PlayReanim("anim_talk_handing", ReanimLoopType::REANIM_LOOP, 50, 12.0f);

			Reanimation* aWallnutReanim = AddReanimation(0.0f, 0.0f, 0, ReanimationType::REANIM_WALLNUT);
			aWallnutReanim->PlayReanim("anim_idle", ReanimLoopType::REANIM_LOOP, 0, 12.0f);
			TodTrace("Handed");

			ReanimatorTrackInstance* aHandTrackInstance = aCrazyDaveReanim->GetTrackInstanceByName("Dave_handinghand");
			AttachEffect* aAttachEffect = AttachReanim(aHandTrackInstance->mAttachmentID, aWallnutReanim, 100.0f, 393.0f);
			aAttachEffect->mOffset.m00 = 1.2f;
			aAttachEffect->mOffset.m11 = 1.2f;

			aCrazyDaveReanim->Update();

			if (doSound)
			{
				PlayFoley(FoleyType::FOLEY_CRAZYDAVESCREAM2);
			}

			mCrazyDaveState = CrazyDaveState::CRAZY_DAVE_HANDING_TALKING;
		}
		else if (theMessage.find(_S("{SHOW_HAMMER}")) != SexyString::npos)
		{
			aCrazyDaveReanim->PlayReanim("anim_talk_handing", ReanimLoopType::REANIM_LOOP, 50, 12.0f);

			Reanimation* aHammerReanim = AddReanimation(0.0f, 0.0f, 0, ReanimationType::REANIM_HAMMER);
			aHammerReanim->PlayReanim("anim_whack_zombie", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 0, 24.0f);
			aHammerReanim->mAnimTime = 1.0f;

			ReanimatorTrackInstance* aHandTrackInstance = aCrazyDaveReanim->GetTrackInstanceByName("Dave_handinghand");
			AttachEffect* aAttachEffect = AttachReanim(aHandTrackInstance->mAttachmentID, aHammerReanim, 62.0f, 445.0f);
			aAttachEffect->mOffset.m00 = 1.5f;
			aAttachEffect->mOffset.m11 = 1.5f;

			aCrazyDaveReanim->Update();

			if (doSound)
			{
				PlayFoley(FoleyType::FOLEY_CRAZYDAVELONG);
			}

			mCrazyDaveState = CrazyDaveState::CRAZY_DAVE_HANDING_TALKING;
		}
		else if (theMessage.find(_S("{SHOW_FERTILIZER}")) != SexyString::npos)
		{
			aCrazyDaveReanim->PlayReanim("anim_talk_handing", ReanimLoopType::REANIM_LOOP, 50, 12.0f);

			Reanimation* aFertilizerReanim = AddReanimation(0.0f, 0.0f, 0, ReanimationType::REANIM_ZENGARDEN_FERTILIZER);
			aFertilizerReanim->PlayReanim("bag", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 0, 24.0f);
			aFertilizerReanim->mAnimRate = 0.0f;

			ReanimatorTrackInstance* aHandTrackInstance = aCrazyDaveReanim->GetTrackInstanceByName("Dave_handinghand");
			AttachReanim(aHandTrackInstance->mAttachmentID, aFertilizerReanim, 102.0f, 412.0f);
			aCrazyDaveReanim->Update();

			if (doSound)
			{
				PlayFoley(FoleyType::FOLEY_CRAZYDAVELONG);
			}

			mCrazyDaveState = CrazyDaveState::CRAZY_DAVE_HANDING_TALKING;
		}
		else if (theMessage.find(_S("{SHOW_TREE_FOOD}")) != SexyString::npos)
		{
			aCrazyDaveReanim->PlayReanim("anim_talk_handing", ReanimLoopType::REANIM_LOOP, 50, 12.0f);

			Reanimation* aTreeFoodReanim = AddReanimation(0.0f, 0.0f, 0, ReanimationType::REANIM_TREE_FOOD);
			aTreeFoodReanim->PlayReanim("bag", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 0, 24.0f);
			aTreeFoodReanim->mAnimRate = 0.0f;

			ReanimatorTrackInstance* aHandTrackInstance = aCrazyDaveReanim->GetTrackInstanceByName("Dave_handinghand");
			AttachReanim(aHandTrackInstance->mAttachmentID, aTreeFoodReanim, 102.0f, 412.0f);
			aCrazyDaveReanim->Update();

			if (doSound)
			{
				PlayFoley(FoleyType::FOLEY_CRAZYDAVELONG);
			}

			mCrazyDaveState = CrazyDaveState::CRAZY_DAVE_HANDING_TALKING;
		}
		else if (theMessage.find(_S("{SHOW_MONEYBAG}")) != SexyString::npos)
		{
			aCrazyDaveReanim->PlayReanim("anim_talk_handing", ReanimLoopType::REANIM_LOOP, 50, 12.0f);

			Reanimation* aMoneyBagReanim = AddReanimation(0.0f, 0.0f, 0, ReanimationType::REANIM_ZENGARDEN_FERTILIZER);
			aMoneyBagReanim->PlayReanim("bag", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 0, 24.0f);
			aMoneyBagReanim->mAnimRate = 0.0f;
			aMoneyBagReanim->SetImageOverride("bag", IMAGE_MONEYBAG);

			ReanimatorTrackInstance* aHandTrackInstance = aCrazyDaveReanim->GetTrackInstanceByName("Dave_handinghand");
			AttachReanim(aHandTrackInstance->mAttachmentID, aMoneyBagReanim, 90.0f, 405.0f);
			aCrazyDaveReanim->Update();
			/*
			v16 = Reanimation::GetTrackInstanceByName(v3, "Dave_handinghand");
			theAnimRate = 405.0;
			v17 = 90.0;
			*/
			if (doSound)
			{
				PlayFoley(FoleyType::FOLEY_CRAZYDAVELONG);
			}

			mCrazyDaveState = CrazyDaveState::CRAZY_DAVE_HANDING_TALKING;
		}
		else
		{
			if (aWordsCount < 23)
			{
				aCrazyDaveReanim->PlayReanim("anim_smalltalk", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 50, 12.0f);

				if (doSound)
				{
					PlayFoley(FoleyType::FOLEY_CRAZYDAVESHORT);
				}

				mCrazyDaveState = CrazyDaveState::CRAZY_DAVE_TALKING;
			}
			else if (aWordsCount < 52)
			{
				aCrazyDaveReanim->PlayReanim("anim_mediumtalk", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 50, 12.0f);

				if (doSound)
				{
					PlayFoley(FoleyType::FOLEY_CRAZYDAVELONG);
				}

				mCrazyDaveState = CrazyDaveState::CRAZY_DAVE_TALKING;
			}
			else
			{
				aCrazyDaveReanim->PlayReanim("anim_blahblah", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 50, 12.0f);

				if (doSound)
				{
					PlayFoley(FoleyType::FOLEY_CRAZYDAVEEXTRALONG);
				}

				mCrazyDaveState = CrazyDaveState::CRAZY_DAVE_TALKING;
			}
		}
	}

	mCrazyDaveMessageText = theMessage;
}
void LawnApp::CrazyDaveStopTalking()  //0x454ED0
{
	bool aDoneHanding = true;
	if (mGameMode == GameMode::GAMEMODE_UPSELL)
	{
		aDoneHanding = false;
	}
	if (aDoneHanding && mCrazyDaveState == CrazyDaveState::CRAZY_DAVE_HANDING_TALKING)
	{
		CrazyDaveDoneHanding();
	}

	Reanimation* aCrazyDaveReanim = ReanimationGet(mCrazyDaveReanimID);
	aCrazyDaveReanim->SetImageOverride("Dave_mouths", NULL);
	if (mCrazyDaveState == CrazyDaveState::CRAZY_DAVE_HANDING_TALKING && !aDoneHanding)
	{
		aCrazyDaveReanim->PlayReanim("anim_idle_handing", ReanimLoopType::REANIM_LOOP, 20, 12.0f);
		mCrazyDaveState = CrazyDaveState::CRAZY_DAVE_HANDING_IDLING;
	}
	else if (mCrazyDaveState == CrazyDaveState::CRAZY_DAVE_TALKING || mCrazyDaveState == CrazyDaveState::CRAZY_DAVE_HANDING_TALKING)
	{
		aCrazyDaveReanim->PlayReanim("anim_idle", ReanimLoopType::REANIM_LOOP, 20, 12.0f);
		mCrazyDaveState = CrazyDaveState::CRAZY_DAVE_IDLING;
	}

	mCrazyDaveMessageIndex = -1;
	mCrazyDaveMessageText.clear();
	CrazyDaveStopSound();
}
void LawnApp::UpdateCrazyDave()  //0x455040
{
	Reanimation* aCrazyDaveReanim = ReanimationTryToGet(mCrazyDaveReanimID);
	if (aCrazyDaveReanim == NULL)
		return;





	if (mCrazyDaveState == CrazyDaveState::CRAZY_DAVE_ENTERING || mCrazyDaveState == CrazyDaveState::CRAZY_DAVE_TALKING)
	{
		if (aCrazyDaveReanim->mLoopCount > 0)
		{
			aCrazyDaveReanim->PlayReanim("anim_idle", ReanimLoopType::REANIM_LOOP, 20, 12.0f);
			mCrazyDaveState = CrazyDaveState::CRAZY_DAVE_IDLING;
		}
	}
	else if (mCrazyDaveState == CrazyDaveState::CRAZY_DAVE_HANDING_TALKING)
	{
		if (aCrazyDaveReanim->mLoopCount > 0)
		{
			aCrazyDaveReanim->PlayReanim("anim_idle_handing", ReanimLoopType::REANIM_LOOP, 20, 12.0f);
			mCrazyDaveState = CrazyDaveState::CRAZY_DAVE_HANDING_IDLING;
		}
	}
	else if (mCrazyDaveState == CrazyDaveState::CRAZY_DAVE_LEAVING)
	{
		if (aCrazyDaveReanim->mLoopCount > 0)
		{
			CrazyDaveDie();
		}
	}


	if (mCrazyDaveState == CrazyDaveState::CRAZY_DAVE_IDLING || mCrazyDaveState == CrazyDaveState::CRAZY_DAVE_HANDING_IDLING)
	{
		if (mCrazyDaveMessageText.find("{MOUTH_BIG_SMILE}") != std::string::npos)
		{
			aCrazyDaveReanim->SetImageOverride("Dave_mouths", IMAGE_REANIM_CRAZYDAVE_MOUTH1);
		}
		else if (mCrazyDaveMessageText.find("{MOUTH_SMALL_SMILE}") != std::string::npos)
		{
			aCrazyDaveReanim->SetImageOverride("Dave_mouths", IMAGE_REANIM_CRAZYDAVE_MOUTH5);
		}
		else if (mCrazyDaveMessageText.find("{MOUTH_BIG_OH}") != std::string::npos)
		{
			aCrazyDaveReanim->SetImageOverride("Dave_mouths", IMAGE_REANIM_CRAZYDAVE_MOUTH4);
		}
		else if (mCrazyDaveMessageText.find("{MOUTH_SMALL_OH}") != std::string::npos)
		{
			aCrazyDaveReanim->SetImageOverride("Dave_mouths", IMAGE_REANIM_CRAZYDAVE_MOUTH6);
		}
	}



	if (mCrazyDaveState == CrazyDaveState::CRAZY_DAVE_IDLING || mCrazyDaveState == CrazyDaveState::CRAZY_DAVE_TALKING || 
		mCrazyDaveState == CrazyDaveState::CRAZY_DAVE_HANDING_TALKING || mCrazyDaveState == CrazyDaveState::CRAZY_DAVE_HANDING_IDLING)
	{
		mCrazyDaveBlinkCounter--;
		if (mCrazyDaveBlinkCounter <= 0)
		{
			mCrazyDaveBlinkCounter = RandRangeInt(400, 800);
			Reanimation* aBlinkReanim = AddReanimation(0.0f, 0.0f, 0, ReanimationType::REANIM_CRAZY_DAVE);
			aBlinkReanim->SetFramesForLayer("anim_blink");
			aBlinkReanim->mLoopType = ReanimLoopType::REANIM_PLAY_ONCE_FULL_LAST_FRAME_AND_HOLD;
			aBlinkReanim->mAnimRate = 15.0f;
			aBlinkReanim->AttachToAnotherReanimation(aCrazyDaveReanim, "Dave_head");
			aBlinkReanim->mColorOverride = aCrazyDaveReanim->mColorOverride;

			aCrazyDaveReanim->AssignRenderGroupToTrack("Dave_eye", RENDER_GROUP_HIDDEN);
			mCrazyDaveBlinkReanimID = ReanimationGetID(aBlinkReanim);
		}
	}

	Reanimation* aBlinkReanim = ReanimationTryToGet(mCrazyDaveBlinkReanimID);



	if (aBlinkReanim && aBlinkReanim->mLoopCount > 0)
	{
		aCrazyDaveReanim->AssignRenderGroupToTrack("Dave_eye", RENDER_GROUP_NORMAL);
		RemoveReanimation(mCrazyDaveBlinkReanimID);
		mCrazyDaveBlinkReanimID = ReanimationID::REANIMATIONID_NULL;
	}


	aCrazyDaveReanim->Update();
}
void LawnApp::DrawCrazyDave(Graphics* g)  //0x4552F0
{
	Reanimation* aCrazyDaveReanim = ReanimationTryToGet(mCrazyDaveReanimID);
	if (aCrazyDaveReanim == NULL)
		return;

	if (mCrazyDaveMessageText.size())
	{
		Image* aBubbleImage = IMAGE_STORE_SPEECHBUBBLE2;
		int aPosX = 285;
		int aPosY = 20;
		if (GetDialog(Dialogs::DIALOG_STORE))
		{
			aBubbleImage = IMAGE_STORE_SPEECHBUBBLE;
			aPosX -= 180;
			aPosY -= 78;
		}
		else if (mGameMode == GameMode::GAMEMODE_UPSELL)
		{
			aPosX += 130;
			aPosY += 70;
		}
		g->DrawImage(aBubbleImage, aPosX, aPosY);

		SexyString aBubbleText = mCrazyDaveMessageText;
		Rect aRect(aPosX + 25, aPosY + 6, 233, 144);
		if (aBubbleText.find(_S("{SHAKE}")) != SexyString::npos)
		{
			aBubbleText = TodReplaceString(aBubbleText, _S("{SHAKE}"), _S(""));
			aRect.mX += rand() % 2;
			aRect.mY += rand() % 2;
		}

		bool clickToContinue = true;
		if (mGameMode == GameMode::GAMEMODE_UPSELL)
		{
			clickToContinue = false;
		}
		else if (aBubbleText.find(_S("{NO_CLICK}")) != SexyString::npos)
		{
			aBubbleText = TodReplaceString(aBubbleText, _S("{NO_CLICK}"), _S(""));
			clickToContinue = false;
		}

		TodDrawStringWrapped(g, aBubbleText, aRect, FONT_BRIANNETOD16, Color::Black, DrawStringJustification::DS_ALIGN_CENTER_VERTICAL_MIDDLE);
		if (clickToContinue)
		{
			TodDrawString(g, _S("click to continue"), aPosX + 139, aPosY + 140, FONT_PICO129, Color::Black, DrawStringJustification::DS_ALIGN_CENTER);
		}
	}

	aCrazyDaveReanim->Draw(g);
}
int LawnApp::GetNumPreloadingTasks()  //0x455670
{
	int aTaskCount = 10;
	if (mPlayerInfo)
	{
		for (SeedType i = SeedType::SEED_PEASHOOTER; i < SeedType::NUM_SEED_TYPES; i = (SeedType)((int)i + 1))
		{
			if (SeedTypeAvailable(i) || HasFinishedAdventure())
			{
				aTaskCount++;
			}
		}

		for (ZombieType i = ZombieType::ZOMBIE_NORMAL; i < ZombieType::NUM_ZOMBIE_TYPES;i = (ZombieType)((int)i + 1))
		{
			if (HasFinishedAdventure() || mPlayerInfo->mLevel >= GetZombieDefinition(i).mStartingLevel)
			{
				if (i != ZombieType::ZOMBIE_BOSS &&
					i != ZombieType::ZOMBIE_CATAPULT &&
					i != ZombieType::ZOMBIE_GARGANTUAR &&
					i != ZombieType::ZOMBIE_DIGGER &&
					i != ZombieType::ZOMBIE_ZAMBONI)
				{
					aTaskCount++;
				}
			}
		}
	}
	return aTaskCount * LAWN_REANIM_AVE_MS_TO_LOAD;
}
//0x455720
void LawnApp::PreloadForUser()
{
	int aNumTasks = mCompletedLoadingThreadTasks + GetNumPreloadingTasks();  // [1051] 原为 mNumLoadingThreadTasks
	if (mTitleScreen && mTitleScreen->mQuickLoadKey != KeyCode::KEYCODE_UNKNOWN)
	{
		TodTrace("preload canceled\n");
		mCompletedLoadingThreadTasks = aNumTasks;  // [1051] 原为 mNumLoadingThreadTasks
		return;
	}

	ReanimatorEnsureDefinitionLoaded(ReanimationType::REANIM_PUFF, true);
	ReanimatorEnsureDefinitionLoaded(ReanimationType::REANIM_LAWN_MOWERED_ZOMBIE, true);
	ReanimatorEnsureDefinitionLoaded(ReanimationType::REANIM_READYSETPLANT, true);
	mCompletedLoadingThreadTasks += LAWN_REANIM_AVE_MS_TO_LOAD;
	ReanimatorEnsureDefinitionLoaded(ReanimationType::REANIM_FINAL_WAVE, true);
	ReanimatorEnsureDefinitionLoaded(ReanimationType::REANIM_SUN, true);
	ReanimatorEnsureDefinitionLoaded(ReanimationType::REANIM_TEXT_FADE_ON, true);
	mCompletedLoadingThreadTasks += LAWN_REANIM_AVE_MS_TO_LOAD;
	ReanimatorEnsureDefinitionLoaded(ReanimationType::REANIM_ZOMBIE, true);
	mCompletedLoadingThreadTasks += LAWN_REANIM_AVE_MS_TO_LOAD;
	ReanimatorEnsureDefinitionLoaded(ReanimationType::REANIM_ZOMBIE_NEWSPAPER, true);
	mCompletedLoadingThreadTasks += LAWN_REANIM_AVE_MS_TO_LOAD;
	ReanimatorEnsureDefinitionLoaded(ReanimationType::REANIM_SELECTOR_SCREEN, true);
	mCompletedLoadingThreadTasks += 340;
	ReanimatorEnsureDefinitionLoaded(ReanimationType::REANIM_ZOMBIE_HAND, true);
	mCompletedLoadingThreadTasks += LAWN_REANIM_AVE_MS_TO_LOAD;

	if (mPlayerInfo)
	{
		for (SeedType i = SeedType::SEED_PEASHOOTER; i < SeedType::NUM_SEED_TYPES; i = (SeedType)((int)i + 1))
		{
			if (SeedTypeAvailable(i) || HasFinishedAdventure())
			{
				Plant::PreloadPlantResources(i);
				if (mCompletedLoadingThreadTasks < aNumTasks)
				{
					mCompletedLoadingThreadTasks += LAWN_REANIM_AVE_MS_TO_LOAD;
				}

				if (mTitleScreen && mTitleScreen->mQuickLoadKey != KeyCode::KEYCODE_UNKNOWN)
				{
					TodTrace("preload canceled\n");
					mCompletedLoadingThreadTasks = aNumTasks;  // [1051] 原为 mNumLoadingThreadTasks
					return;
				}

				if (mShutdown || mCloseRequest)
				{
					return;
				}
			}
		}

		for (ZombieType i = ZombieType::ZOMBIE_NORMAL; i < ZombieType::NUM_ZOMBIE_TYPES;i = (ZombieType)((int)i + 1))
		{
			if (!HasFinishedAdventure() && mPlayerInfo->mLevel < GetZombieDefinition(i).mStartingLevel)  // [1051] 原为 HasFinishedAdventure() || mLevel >= mStartingLevel（条件相反，把该预载的僵尸都跳过了）
			{
				continue;
			}
			if (i == ZombieType::ZOMBIE_BOSS || i == ZombieType::ZOMBIE_CATAPULT || i == ZombieType::ZOMBIE_GARGANTUAR ||
				i == ZombieType::ZOMBIE_DIGGER || i == ZombieType::ZOMBIE_ZAMBONI)
			{
				continue;
			}

			Zombie::PreloadZombieResources(i);
			if (mCompletedLoadingThreadTasks < aNumTasks)
			{
				mCompletedLoadingThreadTasks += LAWN_REANIM_AVE_MS_TO_LOAD;
			}

			if (mTitleScreen && mTitleScreen->mQuickLoadKey != KeyCode::KEYCODE_UNKNOWN)
			{
				TodTrace("preload canceled\n");
				mCompletedLoadingThreadTasks = aNumTasks;  // [1051] 原为 mNumLoadingThreadTasks
				return;
			}

			if (mShutdown || mCloseRequest)
			{
				return;
			}
		}
	}

	if (mCompletedLoadingThreadTasks != aNumTasks)
	{
		TodTrace("num preload tasks wasn't calculated correctly\n");  // 字串照测试版 44B8F0（原为 "num preload tasks wasn't calculated correctly"）；【会改变行为，只限 _DEBUG／BETA_BUILD】
		mCompletedLoadingThreadTasks = aNumTasks;
	}
}
//0x455930
void LawnApp::EnforceCursor()
{
	if (mSEHOccured || !mMouseIn)
	{
		::SetCursor(LoadCursor(NULL, IDC_ARROW));
		return;
	}

	if (mOverrideCursor)
		::SetCursor(mOverrideCursor);
	else if (mCursorNum == CURSOR_POINTER)  // [1051] 原为 switch；原版的 LawnApp::EnforceCursor（455930）里没有跳转表，是照源码顺序逐个比较的 if 链
		::SetCursor(LoadCursor(GetModuleHandle(NULL), MAKEINTRESOURCE(IDC_CURSOR1)));
	else if (mCursorNum == CURSOR_HAND)
		::SetCursor(mHandCursor);
	else if (mCursorNum == CURSOR_TEXT)
		::SetCursor(LoadCursor(NULL, IDC_IBEAM));
	else if (mCursorNum == CURSOR_DRAGGING)
		::SetCursor(mDraggingCursor);
	else if (mCursorNum == CURSOR_CIRCLE_SLASH)
		::SetCursor(LoadCursor(NULL, IDC_NO));
	else if (mCursorNum == CURSOR_SIZEALL)
		::SetCursor(LoadCursor(NULL, IDC_SIZEALL));
	else if (mCursorNum == CURSOR_SIZENESW)
		::SetCursor(LoadCursor(NULL, IDC_SIZENESW));
	else if (mCursorNum == CURSOR_SIZENS)
		::SetCursor(LoadCursor(NULL, IDC_SIZENS));
	else if (mCursorNum == CURSOR_SIZENWSE)
		::SetCursor(LoadCursor(NULL, IDC_SIZENWSE));
	else if (mCursorNum == CURSOR_SIZEWE)
		::SetCursor(LoadCursor(NULL, IDC_SIZEWE));
	else if (mCursorNum == CURSOR_WAIT)
		::SetCursor(LoadCursor(NULL, IDC_WAIT));
	else if (mCursorNum == CURSOR_CUSTOM)
		::SetCursor(NULL);
	else if (mCursorNum == CURSOR_NONE)
		::SetCursor(NULL);
	else
		::SetCursor(LoadCursor(NULL, IDC_ARROW));

}
SexyString LawnApp::Pluralize(int theCount, const SexyChar* theSingular, const SexyChar* thePlural)  //0x455AA0
{
	if (theCount == 1)
	{
		return TodReplaceNumberString(theSingular, _S("{COUNT}"), theCount);
	}


	return TodReplaceNumberString(thePlural, _S("{COUNT}"), theCount);

}
int LawnApp::GetNumTrophies(ChallengePage thePage)  //0x455BA0
{
	int aNumTrophies = 0;

	for (int i = 0; i < NUM_CHALLENGE_MODES; i++)
	{
		const ChallengeDefinition& aDef = GetChallengeDefinition(i);
		if (thePage == aDef.mPage && HasBeatenChallenge(aDef.mChallengeMode))  // [1051] 原为 aDef.mPage == thePage；原版左边是参数（455BB0 mov ecx,[esp+10h] / 455BB4 cmp ecx,[edi+8]）
		{
			aNumTrophies++;
		}
	}

	return aNumTrophies;
}
//0x455C20
int LawnApp::TrophiesNeedForGoldSunflower()
{
	// 上游是 return 48 - GetNumTrophies(…) - GetNumTrophies(…) - GetNumTrophies(…);。照测试版 44B100 写成三句（第 4862～4864 行）：10 减存活页、加 20 减小游戏页、加 18 减解谜页（mov esi,0Ah / mov ecx,14h / add esi,ecx / add eax,12h）。
	//        1051 只看得到合并后的 48（内联在 Board::FadeOutLevel 40C525～40C53E：mov ebp,30h / 三次 sub ebp,eax）：三个数写成三句或一句都这样；上游那一句只有一个 48，累减值改放堆栈，编出来不同（对照建置）
	int aTrophiesNeeded = NUM_TROPHIES_SURVIVAL - GetNumTrophies(CHALLENGE_PAGE_SURVIVAL);
	aTrophiesNeeded += NUM_TROPHIES_CHALLENGE - GetNumTrophies(CHALLENGE_PAGE_CHALLENGE);
	aTrophiesNeeded += NUM_TROPHIES_PUZZLE - GetNumTrophies(CHALLENGE_PAGE_PUZZLE);

	return aTrophiesNeeded;
}
bool LawnApp::EarnedGoldTrophy()  //0x455C50
{
	if (!HasFinishedAdventure())  // 说明见档尾（LawnApp::EarnedGoldTrophy）

		return false;

	if (TrophiesNeedForGoldSunflower() <= 0)
		return true;
	return false;





}
bool LawnApp::IsRegistered()  // 说明见档尾（LawnApp::IsRegistered）
{
	if (mDRM)
		return mDRM->QueryData();
	return false;
}
bool LawnApp::IsExpired()  // 上游是 LawnApp.h 里的 inline { return false; }。测试版的类别成员次序是 IsRegistered、IsExpired、IsDRMConnected。没有人呼叫后两个，测试版与 1051 都没有它们的机器码；【本体不详】照上游写 return false。行号的空隙见档尾（LawnApp::IsRegistered）
{
	return false;
}
bool LawnApp::IsDRMConnected()
{
	return false;
}
bool LawnApp::IsTrialStageLocked()  //0x455C90
{
	if (mDebugTrialLocked)
		return true;
	// [1051] 原为 if (mDRM && mDRM->QueryData()) return false;。这个函数独立的那一份两种写法编出来相同（455CAC test al,al），
	//        差别在内联它的地方：原版拿存着 0 的暂存器来比（GameSelector::SyncProfile 44A581 / 44A5C8 cmp al,bl；AwardScreen::DrawAwardSeed、
	//        GameSelector::ClickedAdventure、NewOptionsDialog 与 AwardScreen 的建构式也是），&& 的写法是 test al,al。
	//        “先设成 false、有 mDRM 才改写、之后再判断”（被判断的值由两个定义汇合而来）时，这里编出来才留着和常数 0 的比较（小型 LTCG 实验里只有这一种留着）；
	//        内联测试版类别成员表里的 IsRegistered 就是这种值（见档尾 LawnApp::IsRegistered 的说明）。结果相同。
	 
	 
	if (IsRegistered())
		return false;
	if (mTrialType == TrialType::TRIALTYPE_STAGELOCKED)
		return true;
	return false;
}
void LawnApp::BuyGame()  // 说明见档尾（LawnApp::BuyGame）
{
	if (mDRM)
	{
		mDRM->BuyGame("_ingame");
	}
}
void LawnApp::InitHook()  //0x455CC0
{
#if defined(_DEBUG) || defined(BETA_BUILD)  // 原为 #ifdef _DEBUG；测试版也编了这一段；说明见档尾（BETA_BUILD 的区块）
	mDRM = NULL;
#else
	mDRM = new PopDRMComm();
	mDRM->DoIPC();
	// [1051]原为 GetString(…).c_str() 直接写在引数里（暂时物件）。原版 455D9A～455DA4 由 [esp+48h] 取 c_str()，
	// 这个字串到函数结尾 455DE3 才解构——具名区域变数
	SexyString aMarketingMode = GetString("MarketingMode", _S(""));
	if (sexystricmp(aMarketingMode.c_str(), _S("StageLocked")) == 0)
	{
		mTrialType = TrialType::TRIALTYPE_STAGELOCKED;
		mDRM->EnableLocking();
	}
	else
	{
		mTrialType = TrialType::TRIALTYPE_NONE;
	}
#endif
}










SexyString LawnApp::GetMoneyString(int theAmount)  //0x455E10
{

	int aValue = theAmount * 10;

	if (aValue > 999999)
	{

		return StrFormat(_S("$%d,%03d,%03d"), aValue / 1000000, (aValue - aValue / 1000000 * 1000000) / 1000, aValue - aValue / 1000 * 1000);
	}


	else if (aValue > 9999)
	{


		return StrFormat(_S("$%d,%03d"), aValue / 1000, aValue - aValue / 1000 * 1000);
	}
	else
	{
		return StrFormat(_S("$%d"), aValue);
	}
}

SexyString LawnGetCurrentLevelName()  //0x455EE0
{
	if (gLawnApp == NULL)
	{
		return _S("Before App");
	}

	if (gLawnApp->mGameScene == GameScenes::SCENE_LOADING)
	{
		return _S("Game Loading");
	}
	if (gLawnApp->mGameScene == GameScenes::SCENE_MENU)
	{
		return _S("Game Selector");
	}
	if (gLawnApp->mGameScene == GameScenes::SCENE_AWARD)
	{
		return _S("Award Screen");
	}




	if (gLawnApp->mGameScene == GameScenes::SCENE_CHALLENGE)
	{
		return _S("Challenge Screen");
	}
	if (gLawnApp->mGameScene == GameScenes::SCENE_CREDIT)
	{
		return _S("Credits");
	}

	if (gLawnApp->mBoard == NULL)
	{
		return _S("Not Playing");
	}

	if (gLawnApp->IsFirstTimeAdventureMode())
	{
		return gLawnApp->GetStageString(gLawnApp->mBoard->mLevel);
	}
	if (gLawnApp->IsAdventureMode())
	{
		return StrFormat(_S("F%s"), gLawnApp->GetStageString(gLawnApp->mBoard->mLevel).c_str());  // [1051] 原为 "F%d"（传进去的是字串）
	}


	const ChallengeDefinition& aDef = gLawnApp->GetCurrentChallengeDef();
	return aDef.mChallengeName;

}

//0x456060
bool LawnApp::CanDoPinataMode()
{
	if (mPlayerInfo == NULL)
		return false;

	if (mPlayerInfo->mChallengeRecords[(int)GameMode::GAMEMODE_TREE_OF_WISDOM - (int)GameMode::GAMEMODE_SURVIVAL_NORMAL_STAGE_1] >= 1000)
		return true;
	return false;
}

//0x456080
bool LawnApp::CanDoDanceMode()
{
	if (mPlayerInfo == NULL)
		return false;

	if (mPlayerInfo->mChallengeRecords[(int)GameMode::GAMEMODE_TREE_OF_WISDOM - (int)GameMode::GAMEMODE_SURVIVAL_NORMAL_STAGE_1] >= 500)
		return true;
	return false;
}

//0x4560A0
bool LawnApp::CanDoDaisyMode()
{
	if (mPlayerInfo == NULL)
		return false;

	if (mPlayerInfo->mChallengeRecords[(int)GameMode::GAMEMODE_TREE_OF_WISDOM - (int)GameMode::GAMEMODE_SURVIVAL_NORMAL_STAGE_1] >= 100)
		return true;
	return false;
}

//0x4560C0
void LawnApp::PlaySample(int theSoundNum)
{
	if (!mMuteSoundsForCutscene)
	{
		SexyAppBase::PlaySample(theSoundNum);
	}
}

//0x4560E0
void LawnApp::SwitchScreenMode(bool wantWindowed, bool is3d, bool force)
{
	SexyAppBase::SwitchScreenMode(wantWindowed, is3d, force);

	NewOptionsDialog* aNewOptionsDialog = (NewOptionsDialog*)GetDialog(Dialogs::DIALOG_NEWOPTIONS);
	if (aNewOptionsDialog)
	{
		aNewOptionsDialog->mFullscreenCheckbox->SetChecked(!mIsWindowed);
	}
}

/* #################################################################################################### */

void LawnApp::BetaAddFile(std::list<std::string>& theUploadFileList, std::string theFileName, std::string theShortName)
{
	// 上游的本体是空的。本体照测试版 451BF0：把档读进 Buffer（gSexyApp->ReadBufferFromFile），读不到就 TodTraceAndLog 后返回；
	//        读到就 push_back（第 803 行）、BetaSupport::StoreDataLog（第 806 行）。
	// 1051 没有人呼叫这个函数，没有它的机器码。但 1051 的 list<string>::push_back（4561A0）、_Buynode（4562E0）、_Incsize（456370）
	//        排在 LawnApp 的区段，表示 LawnApp.cpp 用到它们。
	 
	Buffer aBuffer;
	if (!gSexyApp->ReadBufferFromFile(theFileName, &aBuffer))
	{
		TodTraceAndLog("Failed to read stat file %s", theFileName.c_str());
		return;
	}

	theUploadFileList.push_back(theFileName);

	mBetaSupport->StoreDataLog(theShortName, aBuffer);
}

void LawnApp::TraceLoadGroup(const char* theGroupName, int theGroupTime, int theTotalGroupWeigth, int theTaskWeight)
{

}

/* #################################################################################################### */

void LawnApp::DoHighScoreDialog()
{

}

void LawnApp::DoRegister()
{

}

void LawnApp::DoRegisterError()
{

}

bool LawnApp::CanDoRegisterDialog()
{
	return false;
}

void LawnApp::DoNeedRegisterDialog()
{

}

void LawnApp::FinishModelessDialogs()
{

}

bool LawnApp::NeedRegister()
{
	return false;
}

void LawnApp::UpdateRegisterInfo()
{

}

void LawnApp::FinishTimesUpDialog()  // 上游在 FinishRestartConfirmDialog 与 NewDialog 之间；测试版行号表在那里只空 2 行，放不下这 4 行。唯一的呼叫端是 ButtonDepress，别处也没有看得出来的空位，所以放在档尾
{
	KillDialog(Dialogs::DIALOG_TIMESUP);
}

// ======== 档尾的说明 ========
// 正文的行大多照测试版的行号表排，有些地方没有空行可放说明：那些说明写在这里，按函数分段，
// 正文原处的行尾有记号。
//
// ---- LawnApp::BetaSubmit ----
//        aResult、i、anItr 在 PDB 里没有名字，是选的。1051 没有人呼叫 BetaSubmit（BetaSubmitFunc 只在 _DEBUG／BETA_BUILD 登记），所以没有它的机器码
// 本体只在 _DEBUG／BETA_BUILD 编译：1051 的导入表第一轮（游戏目的档）没有 Sleep、FindFirstFileA、FindNextFileA、FindClose
//        （1051 的 .idata$6 第 46、59、45、52 项，属第二轮＝框架）；本体编进发行版时它们会进第一轮（死函数的引用照样载入汇入成员）
//
// ---- LawnApp::IsIceDemo ----
// 上游写在 LawnApp.h：inline bool IsIceDemo() { return false; }。写在这里的证据是测试版 PDB：
//        LawnApp.obj 的符号串里有 LawnApp::IsIceDemo，行号 1670～1672（{、return false;、} 各一行），前一个是 TryLoadGame（1649～1667）、
//        后一个是 NewGame（1675～1686）；测试版的 GameSelector.obj 是真的调用它。原版里它被全部内联，没有本体
//
// ---- CenterDialog ----
// 上游是 LawnApp 的静态成员（定义在 ButtonDepress 之后），这里是档内函式。测试版的 LawnApp 类别没有这个成员；测试版行号表在 DoConfirmBackToMain（1867～1874 行）
//        与 DoNewOptions（1882 行起）之间空 7 行＝空白、一个 4 行的函式、空白、下一个函数的首行，ButtonDepress 之后只空 2 行。九个使用处在测试版都是内联的。
//
// ---- LawnApp::LawnMessageBox ----
//        450644 cmp [edi+160h],ebx / je … 45066C mov ecx,[edi+160h] / add ecx,8Ch（mLawnYesButton->mLabel）；4506A3 cmp [edi+164h],ebx … 4506C8 mov ecx,[edi+164h]（mLawnNoButton）。
//        【会改变行为，画面上看得出来】讯息框两个按钮上的字写到实际显示的那两个按钮上（上游写到 mYesButton、mNoButton）。
//
// ---- LawnApp::FinishCreateUserDialog ----
// 原为 else if 连成一串、最后 else { AddProfile…; if (NULL) {…} else {…} } 两层。测试版 44F7F0：2072/2078/2084 各自 return、
//        2075、2081 的判断前面各空一行（没有 else 的位置）；2087 AddProfile 在函数层级，2091 return，2102 SyncProfile 之后只有一个 }（2103）就是函数的 }（2104）
//
// ---- LawnApp::DoConfirmDeleteUserDialog ----
//
// [1051]原为 , theName（把 std::string 物件整个传进可变参数，rep movsd 复制 1Ch 个位元组，未定义行为）。
// 原版 450E97～450EA4 cmp [esi+18h],10h / jb / mov esi,[esi+4] / push esi：传 c_str()
//
// ---- LawnApp::ConfirmCheckForUpdates ----
// 原为 LawnApp.h 里的 inline { ; }。测试版 lawnapp.cpp 的行号表：ConfirmQuit 3138～3149 之后空 6 行（＝空白、这个函数的三行、空白、下一个函数的首行），
//        接着 3156～3157 是 CheckForUpdates（位址 50F280＝所有空函数折叠的那一个，测试版的函数表里有 ?CheckForUpdates@LawnApp）；类别的宣告次序也是 ConfirmQuit、ConfirmCheckForUpdates、CheckForUpdates
//
// ---- LawnApp::ButtonDepress ----
// [1051] 各 case 原为 NEWOPTIONS、PREGAME_NAG、LOAD_GAME、CONFIRM_UPDATE_CHECK、QUIT、NAG、INFO、PAUSED、NO_MORE_MONEY、BONUS 的次序。
// 原版 453249～453448 各 case 区块的排列次序是 NEW_GAME、QUIT、NEWOPTIONS、NAG、CONFIRM_UPDATE_CHECK、NO_MORE_MONEY、BONUS、PAUSED、INFO……
//
// ---- LawnApp::IsAdventureMode ----
// 原为 return mGameMode == GAMEMODE_ADVENTURE;（编出来前面多一条 xor eax,eax）。测试版 44A8D0 的独立函数体是 cmp dword ptr [ecx+7F8h],0 / sete al / ret，
//        第 3342 行是 if、第 3350 行是函数的 }：中间正好放得下各带大括号的 if／else。1051 没有独立的函数体。
// 1051 的 Zombie::ZombieInitialize（523612 mov edx,[ecx+7F8h] / neg edx / sbb edx,edx / and edx,4E20h / add edx,9C40h）要看呼叫端：
//        这个函数是 if／else 时，那里也写成 if／else 两句才编成这样，写成 ?: 时编成 cmp / sete al / neg al / sbb / and -20000 / add 60000（见 Zombie.cpp）。结果相同。
//
//
//
//
//
// ---- LawnApp::IsSquirrelLevel ----
// [1051] 原为 return mBoard && mGameMode == …;。原版两个条件各自返回：
//        4537B7 jne 4537BC / 4537B9 xor al,al / ret；4537BC cmp [eax+7F8h],31h / sete al / ret（IsShovelLevel、IsSlotMachineLevel 相同）
//
// ---- LawnApp::IsRegistered ----
// 原为 LawnApp.h 里的 inline bool IsRegistered() { return false; }（没有人呼叫）。
//        【依据是测试版】测试版 PDB 的类别成员表是 … EarnedGoldTrophy、IsRegistered、IsExpired、IsDRMConnected …，测试版的行号表在 EarnedGoldTrophy（第 4870～4883 行）
//        与 InitHook（第 4925 行起）之间空了 41 行（前后相邻的函数只空 2 行），推测那里定义了没有连结进去的函数；1051 的 IsTrialStageLocked（455C90）也正好在这两个函数之间。
//        本体：1051 内联 IsTrialStageLocked 的地方要“先设成 false、有 mDRM 才改写”的值才会编成 cmp al,bl——内联这个函数就是那种值。
//        1051 本身只能显示形状相容（这个函数处处被内联，没有独立的机器码）。
//
// ---- LawnApp::BuyGame ----
// 上游的 PopDRMComm::BuyGame() 没有参数、也没有 "_ingame"，三个呼叫处各写 if (mApp->mDRM) mApp->mDRM->BuyGame();。
//        1051 的字串 "_ingame"（667AE4）排在本档的 Pluralize（"{COUNT}"）与 InitHook（"MarketingMode"）之间：.rdata 的字串照“连结顺序里第一个含有它的
//        目的档、档内照原始码顺序”排，所以这个字面量写在本档这两个函数之间的某个函数里，再当参数传给
//        PopDRMComm::BuyGame（5D5CE0 把字串位址当立即数用：参数被整体最佳化代进去）。三个呼叫处（Board::MouseUp 41277F、SeedChooserScreen::MouseDown 486C08、
//        StoreScreen::MouseDown 48D2BE）都把它内联，所以 1051 没有它独立的机器码。
//        【函数名是选的】原名查不到（测试版的 LawnApp 没有这个成员）。【位置】只知道在 Pluralize 与 InitHook 之间，放在 InitHook 前面是推测。
//
// ---- LawnApp::NewDialog ----
// 上游这里有 LawnApp::DoConfirmSellDialog(const SexyString&)、LawnApp::DoConfirmPurchaseDialog(const SexyString&) 两个函数，没有任何地方呼叫（各开一个 DIALOG_ZEN_SELL／DIALOG_STORE_PURCHASE 的 是／否 对话框，标题是 [ZEN_SELL_HEADER]／Buy this item?）。测试版 1029、1014 的类别宣告了它们，两版都没有它们的机器码。字串常值在 .rdata 里照“第一个含有它的目的档 → 原始码的先后”排列，没人呼叫的函数里的字串也会留下来；1051 的这两个字串排在 ZenGarden（66E668）与 StoreScreen（66DA20）的位置，不在 LawnApp 的位置，所以本档没有写它们（别的写法有没有，查不到）。实际开对话框的代码在 ZenGarden.cpp 与 StoreScreen.cpp。
//
// ---- LawnApp::EarnedGoldTrophy ----
// [1051] 原为 return HasFinishedAdventure() && TrophiesNeedForGoldSunflower() <= 0;（编出来最后一支是 jg / mov eax,1，共用的 xor eax,eax 在最后）。
//        原版回传 false 的那一块紧接在内联的 HasFinishedAdventure 后面（455C5B je 455C63 / 455C61 jg 455C67 / 455C63 xor al,al / pop ebx / ret），
//        最后一个比较是 455C88 test esi,esi / 455C8B setle al：写成 if (A) return false; if (C) return true; return false; 时编出来是这样。结果相同。
//
// ======== 照测试版改的几处的说明 ========
// ---- BETA_BUILD 的区块 ----
// 本档有十处上游是 #ifdef _DEBUG，这里是 #if defined(_DEBUG) || defined(BETA_BUILD)。1051 的建置两个都没有定义，预处理的结果相同（1051 不受影响）。
// 证据＝0.9.9.1029 测试版（-DBETA_BUILD、没有 _DEBUG）的机器码里有这些区块的内容：
//        LawnApp::LawnApp 44D940      标题接上 " BETA " 与 mProductVersion（第 729 行，两次 operator+）
//        LawnApp::~LawnApp 4525D0     call LawnApp::BetaSubmit
//        LawnApp::KillBoard 44EE90    第 1459 行 call LawnApp::BetaRecordLevelStats
//        LawnApp::Init 452BA0         TodAssertInitForApp、gBetaSubmitFunc、TodLog("session id: %u")、三句 TodTrace("loading: …")
//        LawnApp::HandleCmdLineParam 44BD30   第 2621／2622 行 mTodCheatKeys = true、mDebugKeysEnabled = true 之后 ret
//        LawnApp::UpdateFrames 4516E0 第 2877 行 call LawnApp::UpdatePlayTimeStats
//        LawnApp::InitHook 44B190     整个函数只有 mov [ecx+878h],0 / ret（mDRM = NULL），没有 DRM 的程式
//
// ---- LawnApp::PreNewGame ----
// 上游这里是注解：//if (NeedRegister()) { ShowGameSelector(); return; }（五行）。测试版 451230 的行号表里，左大括号（1606）与 mGameMode 赋值（1613，45123E）
//        之间有六行没有对应的指令：正好放得下这五行和一行空行。NeedRegister() 恒回传 false，这一段走不到，行为不变。
// 有这一段，照测试版的选项编时 NewGame 才不会内联，PreNewGame 与内联了它的 FinishRestartConfirmDialog（451340）才和测试版相同。
// 1051 的源码是否也这样写，查不到。
//
//
//
//
//
//
//
//
//
//
//
//
// ======== 测试版有、1051 没有留下的内容 ========
// ---- LawnApp::UpdateApp ----
// 下面八行注解是上游 UpdateApp 里的（SexyAppBase::UpdateApp() 的前后各四行）。测试版在同样的两处各有一个条件和一次空函数的呼叫，1051 没有见到，所以没有写进函数。注解里的名字来自上游，测试版这两处呼叫的名字读不出来：
	//if (mLoadingThreadCompleted)
	//{
	//	LoadingThreadCompleted();
	//}
	//if (mLoadingThreadCompleted && !mExitToTop)
	//{
	//	CheckForUpdates();
	//}
// 证据＝测试版 44AC30 的行号表与机器码：第 3694 行 cmp [esi+4FAh]（mLoadingThreadCompleted），第 3696 行 call 50F280（所有空函数折叠的那一个），
// 第 3699 行 SexyAppBase::UpdateApp，第 3701 行 cmp [esi+4FAh] / cmp [esi+342h]（mExitToTop），第 3703 行 call 50F280（前面没有 mov ecx，像不是成员函数），第 3706 行 return。
// 呼叫的名字读不出来。注解里的两个名字照目前的宣告重编都不符：LoadingThreadCompleted 是虚函数（照写是 call [eax+40h]），CheckForUpdates 定义在本档前面、是空的（照写被内联掉；
// 测试版 ButtonDepress 里的 CheckForUpdates() 也没有留下 call）。折叠在 50F280、没有参数、不是成员函数的候选，已辨识的有 TodHesitationStartBuffer、TodHesitationEndBuffer、
// TodMemoryDetectLeaks、FilterEffectInitForApp（DoesntReturnStub 是 noreturn）；按每帧一前一后的位置，推测可能是 TodHesitationStartBuffer／TodHesitationEndBuffer，折叠的地址无法区分具体名称。


