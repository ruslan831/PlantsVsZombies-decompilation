#include "Precompile.h"   
#include "TodList.h"
#include "TodDebug.h"
#include "TodCommon.h"
#include "../SexyAppFramework/Debug.h"

// 上游把 TodAllocator 的成员函数（Initialize、Dispose、Grow、IsPointerFromAllocator、IsPointerOnFreeList、Alloc、Calloc、Free、FreeAll）
//        写在这个档；这里写在 TodList.h、加 inline（证据写在那里）。原版没有这个档（测试版 PDB 的模组清单没有 TodList.obj）；
//        这里留着它，只有 #include。
