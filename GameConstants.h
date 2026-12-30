#pragma once

#include <wtypes.h>
#include "ConstEnums.h"
// 用巨集：1051 只有 67A270 一份 40490FDBh（有人引用），测试版 PDB 里没有名为 PI 的常数或静态变数
#define PI 3.141592653589793f  // [1051] 原为 double。原版用到 PI 的常数全部是 float 精度（例：0x6794F0 的 2π 是 6.2831854820251465，被 TodCurveEvaluate 0x511A9B 等 18 处引用）

// ============================================================
// ■ 常数
// ============================================================
// 本档的整数常数用 const int，不用宏。测试版 PDB 的模组记录里没有 const int 的 S_CONSTANT，但这不表示原版用的是宏：
//        VS2005 的连结器把每个模组里相同的 S_CONSTANT 搬进 PDB 的全域符号流（只留一份），模组里只剩同名但内容不同的那几笔（小实验的结果）。
//        测试版的全域符号流有 167 个 const int（BOARD_WIDTH 800、LAWN_XMIN 40、SEEDBANK_MAX 10……），它们在测试版就是 const int；本档另有 18 个名字测试版没有记录。
const int			BOARD_WIDTH = 800;
const int			BOARD_HEIGHT = 600;
const int			WIDE_BOARD_WIDTH = 800;
const int			BOARD_OFFSET = 220;
const int			BOARD_EDGE = -100;
const int			BOARD_IMAGE_WIDTH_OFFSET = 1180;
const int           BOARD_ICE_START = 800;
const int           LAWN_XMIN = 40;
const int           LAWN_YMIN = 80;
const int           HIGH_GROUND_HEIGHT = 30;

const int           SEEDBANK_MAX = 10;
//const int           SEED_BANK_OFFSET_X = 0;       // 这两个写在 Lawn\CutScene.cpp，是那个档自己的 static int（只有那个档用到）；理由见那里
//const int           SEED_BANK_OFFSET_X_END = 10;
const int           SEED_CHOOSER_OFFSETSCREEN_OFFSET = 516;
const int           SEED_PACKET_WIDTH = 50;
const int           SEED_PACKET_HEIGHT = 70;
const int           IMITATER_DIALOG_WIDTH = 500;
const int           IMITATER_DIALOG_HEIGHT = 600;

// ============================================================
// ■ 关卡相关
// ============================================================
const int			ADVENTURE_AREAS = 5;
const int			LEVELS_PER_AREA = 10;
const int           NUM_LEVELS = ADVENTURE_AREAS * LEVELS_PER_AREA;
const int			FINAL_LEVEL = NUM_LEVELS;
const int           FLAG_RAISE_TIME = 100;
const int           LAST_STAND_FLAGS = 5;
const int           ZOMBIE_COUNTDOWN_FIRST_WAVE = 1800;
const int           ZOMBIE_COUNTDOWN = 2500;
const int           ZOMBIE_COUNTDOWN_RANGE = 600;
const int           ZOMBIE_COUNTDOWN_BEFORE_FLAG = 4500;
const int           ZOMBIE_COUNTDOWN_BEFORE_REPICK = 5500;  // 原为 5499（唯一的用处再 +1）；测试版 PDB 全域符号流的 const int 是 5500，1051 41403C 存的也是 157Ch＝5500
const int           ZOMBIE_COUNTDOWN_MIN = 400;
const int           FOG_BLOW_RETURN_TIME = 2000;
const int           SUN_COUNTDOWN = 425;
const int           SUN_COUNTDOWN_RANGE = 275;
const int           SUN_COUNTDOWN_MAX = 950;
const int           SURVIVAL_NORMAL_FLAGS = 5;
const int           SURVIVAL_HARD_FLAGS = 10;

// ============================================================
// ■ 商店相关
// ============================================================
const int           STORESCREEN_ITEMOFFSET_1_X = 422;
const int           STORESCREEN_ITEMOFFSET_1_Y = 206;
const int           STORESCREEN_ITEMOFFSET_2_X = 372;
const int           STORESCREEN_ITEMOFFSET_2_Y = 310;
const int           STORESCREEN_ITEMSIZE = 74;
const int           STORESCREEN_COINBANK_X = 650;
const int           STORESCREEN_COINBANK_Y = 559;
const int           STORESCREEN_PAGESTRING_X = 470;
const int           STORESCREEN_PAGESTRING_Y = 500;
