#ifndef __PRECOMPILE_H__
#define __PRECOMPILE_H__

// 预编译头。原版的游戏本体（Lawn 与 TodLib，Res.cpp 除外）全部经由这个文件编译：
//   0.9.9.1029 测试版的 PDB 记下的编译指令列里，57 个游戏文件是 -YuPrecompile.h -Fp...\PlantsVsZombies.pch，
//   .\TodLib\Precompile.cpp 是 -YcPrecompile.h，.\Res.cpp 不用；指令列里没有 -FI，所以每个 .cpp 自己写着
//   #include "Precompile.h"（写在它前面的内容会被略过）。1051 的游戏文件的资料里只有 Res.obj 与 Precompile.obj 各有一份 _bad_alloc_Message
//   （0x69E6AC、0x69F26C；另外 29 份在框架与运行库；VS2005 SP1 的 <exception> 给每个编译单元一份），和这个安排一致。
// 内容依据同一个 PDB 里 Precompile.obj 的源文件清单（98 个文件）：非系统的头文件只有下面五行带进来的
//   Common.h（含 ModVal.h）、Debug.h、SexyMatrix.h（含 SexyVector.h）、PerfTimer.h 与 TodDebug.h。
//   五行的先后是推测的（量过：顺序、以及这里面没有用到的声明，都不影响产生的机器码）。
#include "../SexyAppFramework/Common.h"
#include "../SexyAppFramework/Debug.h"
#include "../SexyAppFramework/SexyMatrix.h"
#include "../SexyAppFramework/PerfTimer.h"
#include "TodDebug.h"

#endif
