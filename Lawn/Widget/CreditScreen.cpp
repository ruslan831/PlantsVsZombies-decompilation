#include "Precompile.h"   
#include "GameButton.h"
#include "CreditScreen.h"
#include "../../LawnApp.h"
#include "../Zombie.h"  // 测试版 CreditScreen.obj 有 Zombie.h 的 CHILLED_SPEED_FACTOR 记录（S_CONSTANT）＝原版这个档看得到 Zombie.h
#include "../../Resources.h"
#include "../System/Music.h"
#include "../../GameConstants.h"
#include "../System/PoolEffect.h"
#include "../../Sexy.TodLib/TodFoley.h"
#include "../../Sexy.TodLib/Attachment.h"
#include "../../Sexy.TodLib/Reanimator.h"
#include "../../Sexy.TodLib/TodParticle.h"
#include "../../SexyAppFramework/Dialog.h"
#include "../../Sexy.TodLib/EffectSystem.h"
#include "../../Sexy.TodLib/TodStringFile.h"
#include "../../SexyAppFramework/memmgr.h"  // 测试版这个单元的来源档清单有 memmgr.h；位置是推测的（放在引入区最后）
const int CREDITS_BLINK_RATE = 700;
CreditsTiming gCreditsTiming[] = {  //0x6A1AD8  上游是 static；测试版 PDB 是公开符号 ?gCreditsTiming@@3PAVCreditsTiming@@A
    {  128.5f,      CreditWordType::WORD_AW ,         0,     CreditBrainType::BRAIN_OFF       },
    {  133.0f,      CreditWordType::WORD_OH ,         0,     CreditBrainType::BRAIN_OFF       },
    {  136.5f,      CreditWordType::WORD_EE ,         0,     CreditBrainType::BRAIN_OFF       },
    {  140.0f,      CreditWordType::WORD_OFF,         0,     CreditBrainType::BRAIN_OFF       },
    {  141.0f,      CreditWordType::WORD_AW ,       214,     CreditBrainType::BRAIN_NEXT_WORD },
    {  143.0f,      CreditWordType::WORD_AW ,       297,     CreditBrainType::BRAIN_NEXT_WORD },
    {  145.0f,      CreditWordType::WORD_AW ,       348,     CreditBrainType::BRAIN_NEXT_WORD },
    {  149.0f,      CreditWordType::WORD_EE ,       400,     CreditBrainType::BRAIN_NEXT_WORD },
    {  153.0f,      CreditWordType::WORD_AW ,       455,     CreditBrainType::BRAIN_NEXT_WORD },
    {  155.0f,      CreditWordType::WORD_OH ,       523,     CreditBrainType::BRAIN_NEXT_WORD },
    {  159.0f,      CreditWordType::WORD_AW ,       593,     CreditBrainType::BRAIN_NEXT_WORD },
    {  163.0f,      CreditWordType::WORD_AW ,       619,     CreditBrainType::BRAIN_NEXT_WORD },
    {  171.0f,      CreditWordType::WORD_OFF,         0,     CreditBrainType::BRAIN_FLY_OFF   },
    {  172.0f,      CreditWordType::WORD_OFF,         0,     CreditBrainType::BRAIN_OFF       },
    {  173.0f,      CreditWordType::WORD_AW ,       214,     CreditBrainType::BRAIN_FAST_ON   },
    {  175.0f,      CreditWordType::WORD_AW ,       297,     CreditBrainType::BRAIN_NEXT_WORD },
    {  177.0f,      CreditWordType::WORD_AW ,       348,     CreditBrainType::BRAIN_NEXT_WORD },
    {  181.0f,      CreditWordType::WORD_EE ,       400,     CreditBrainType::BRAIN_NEXT_WORD },
    {  185.0f,      CreditWordType::WORD_AW ,       455,     CreditBrainType::BRAIN_NEXT_WORD },
    {  187.0f,      CreditWordType::WORD_OH ,       523,     CreditBrainType::BRAIN_NEXT_WORD },
    {  191.0f,      CreditWordType::WORD_AW ,       593,     CreditBrainType::BRAIN_NEXT_WORD },
    {  193.0f,      CreditWordType::WORD_AW ,       619,     CreditBrainType::BRAIN_NEXT_WORD },
    {  199.0f,      CreditWordType::WORD_AA ,         0,     CreditBrainType::BRAIN_FLY_OFF   },
    {  203.0f,      CreditWordType::WORD_OFF,         0,     CreditBrainType::BRAIN_OFF       },
    {  205.0f,      CreditWordType::WORD_AW ,       214,     CreditBrainType::BRAIN_FLY_ON    },
    {  207.0f,      CreditWordType::WORD_AW ,       297,     CreditBrainType::BRAIN_NEXT_WORD },
    {  209.0f,      CreditWordType::WORD_AW ,       348,     CreditBrainType::BRAIN_NEXT_WORD },
    {  213.0f,      CreditWordType::WORD_EE ,       400,     CreditBrainType::BRAIN_NEXT_WORD },
    {  217.0f,      CreditWordType::WORD_AW ,       455,     CreditBrainType::BRAIN_NEXT_WORD },
    {  219.0f,      CreditWordType::WORD_OH ,       523,     CreditBrainType::BRAIN_NEXT_WORD },
    {  223.0f,      CreditWordType::WORD_AW ,       593,     CreditBrainType::BRAIN_NEXT_WORD },
    {  227.0f,      CreditWordType::WORD_AW ,       619,     CreditBrainType::BRAIN_NEXT_WORD },
    {  231.0f,      CreditWordType::WORD_OFF,         0,     CreditBrainType::BRAIN_FLY_OFF   },
    {  234.0f,      CreditWordType::WORD_OFF,         0,     CreditBrainType::BRAIN_OFF       },
    {  235.0f,      CreditWordType::WORD_EE ,       150,     CreditBrainType::BRAIN_FAST_ON   },
    {  237.0f,      CreditWordType::WORD_OH ,       220,     CreditBrainType::BRAIN_NEXT_WORD },
    {  239.0f,      CreditWordType::WORD_AW ,       307,     CreditBrainType::BRAIN_NEXT_WORD },
    {  241.0f,      CreditWordType::WORD_AW ,       390,     CreditBrainType::BRAIN_NEXT_WORD },
    {  245.0f,      CreditWordType::WORD_EE ,       452,     CreditBrainType::BRAIN_NEXT_WORD },
    {  249.0f,      CreditWordType::WORD_AW ,       512,     CreditBrainType::BRAIN_NEXT_WORD },
    {  251.0f,      CreditWordType::WORD_AW ,       573,     CreditBrainType::BRAIN_NEXT_WORD },
    {  255.0f,      CreditWordType::WORD_AW ,       630,     CreditBrainType::BRAIN_NEXT_WORD },
    {  257.0f,      CreditWordType::WORD_AW ,       656,     CreditBrainType::BRAIN_NEXT_WORD },
    {  261.0f,      CreditWordType::WORD_OFF,         0,     CreditBrainType::BRAIN_FLY_OFF   },
    {  262.0f,      CreditWordType::WORD_AA ,         0,     CreditBrainType::BRAIN_OFF       },
    {  266.0f,      CreditWordType::WORD_OFF,         0,     CreditBrainType::BRAIN_OFF       },
    {  266.5f,      CreditWordType::WORD_AW ,        96,     CreditBrainType::BRAIN_FAST_ON   },
    {  268.5f,      CreditWordType::WORD_OH ,       154,     CreditBrainType::BRAIN_NEXT_WORD },
    {  270.5f,      CreditWordType::WORD_OH ,       244,     CreditBrainType::BRAIN_NEXT_WORD },
    {  272.5f,      CreditWordType::WORD_AW ,       329,     CreditBrainType::BRAIN_NEXT_WORD },
    {  276.5f,      CreditWordType::WORD_AW ,       419,     CreditBrainType::BRAIN_NEXT_WORD },
    {  279.5f,      CreditWordType::WORD_AW ,       506,     CreditBrainType::BRAIN_NEXT_WORD },
    {  281.5f,      CreditWordType::WORD_AW ,       597,     CreditBrainType::BRAIN_NEXT_WORD },
    {  284.5f,      CreditWordType::WORD_AW ,       671,     CreditBrainType::BRAIN_NEXT_WORD },
    {  286.5f,      CreditWordType::WORD_OFF,         0,     CreditBrainType::BRAIN_FLY_OFF   },
    {  287.0f,      CreditWordType::WORD_OH ,        48,     CreditBrainType::BRAIN_FAST_ON   },
    {  288.0f,      CreditWordType::WORD_AW ,       125,     CreditBrainType::BRAIN_NEXT_WORD },
    {  290.0f,      CreditWordType::WORD_OH ,       193,     CreditBrainType::BRAIN_NEXT_WORD },
    {  291.0f,      CreditWordType::WORD_EE ,       254,     CreditBrainType::BRAIN_NEXT_WORD },
    {  294.5f,      CreditWordType::WORD_AW ,       318,     CreditBrainType::BRAIN_NEXT_WORD },
    {  295.0f,      CreditWordType::WORD_AW ,       375,     CreditBrainType::BRAIN_NEXT_WORD },
    {  296.0f,      CreditWordType::WORD_AW ,       438,     CreditBrainType::BRAIN_NEXT_WORD },
    {  297.0f,      CreditWordType::WORD_AW ,       480,     CreditBrainType::BRAIN_NEXT_WORD },
    {  299.0f,      CreditWordType::WORD_AW ,       556,     CreditBrainType::BRAIN_NEXT_WORD },
    {  301.0f,      CreditWordType::WORD_AW ,       619,     CreditBrainType::BRAIN_NEXT_WORD },
    {  303.0f,      CreditWordType::WORD_AW ,       675,     CreditBrainType::BRAIN_NEXT_WORD },
    {  305.0f,      CreditWordType::WORD_AW ,       744,     CreditBrainType::BRAIN_NEXT_WORD },
    {  307.0f,      CreditWordType::WORD_OFF,         0,     CreditBrainType::BRAIN_FLY_OFF   },
    {  309.5f,      CreditWordType::WORD_OFF,       207,     CreditBrainType::BRAIN_FLY_ON    },
    {  310.5f,      CreditWordType::WORD_OFF,       287,     CreditBrainType::BRAIN_NEXT_WORD },
    {  311.5f,      CreditWordType::WORD_OFF,       365,     CreditBrainType::BRAIN_NEXT_WORD },
    {  313.5f,      CreditWordType::WORD_OFF,       435,     CreditBrainType::BRAIN_NEXT_WORD },
    {  315.5f,      CreditWordType::WORD_OFF,       518,     CreditBrainType::BRAIN_NEXT_WORD },
    {  317.5f,      CreditWordType::WORD_OFF,       603,     CreditBrainType::BRAIN_NEXT_WORD },
    {  318.5f,      CreditWordType::WORD_OFF,         0,     CreditBrainType::BRAIN_FAST_OFF  },
    {  319.5f,      CreditWordType::WORD_OFF,       198,     CreditBrainType::BRAIN_FAST_ON   },
    {  320.5f,      CreditWordType::WORD_OFF,       264,     CreditBrainType::BRAIN_NEXT_WORD },
    {  322.5f,      CreditWordType::WORD_OFF,       335,     CreditBrainType::BRAIN_NEXT_WORD },
    {  323.5f,      CreditWordType::WORD_OFF,       411,     CreditBrainType::BRAIN_NEXT_WORD },
    {  324.5f,      CreditWordType::WORD_OFF,       474,     CreditBrainType::BRAIN_NEXT_WORD },
    {  326.5f,      CreditWordType::WORD_OFF,       527,     CreditBrainType::BRAIN_NEXT_WORD },
    {  328.5f,      CreditWordType::WORD_OFF,       595,     CreditBrainType::BRAIN_NEXT_WORD },
    {  332.5f,      CreditWordType::WORD_OFF,         0,     CreditBrainType::BRAIN_FLY_OFF   },
    {  337.5f,      CreditWordType::WORD_OFF,         0,     CreditBrainType::BRAIN_OFF       },
    {  339.5f,      CreditWordType::WORD_AW ,       190,     CreditBrainType::BRAIN_FLY_ON    },
    {  340.5f,      CreditWordType::WORD_AW ,       260,     CreditBrainType::BRAIN_NEXT_WORD },
    {  342.5f,      CreditWordType::WORD_AA ,       314,     CreditBrainType::BRAIN_NEXT_WORD },
    {  344.5f,      CreditWordType::WORD_AW ,       364,     CreditBrainType::BRAIN_NEXT_WORD },
    {  347.5f,      CreditWordType::WORD_AW ,       426,     CreditBrainType::BRAIN_NEXT_WORD },
    {  349.5f,      CreditWordType::WORD_OH ,       474,     CreditBrainType::BRAIN_NEXT_WORD },
    {  350.5f,      CreditWordType::WORD_AW ,       538,     CreditBrainType::BRAIN_NEXT_WORD },
    {  352.5f,      CreditWordType::WORD_EE ,       606,     CreditBrainType::BRAIN_NEXT_WORD },
    {  353.5f,      CreditWordType::WORD_OFF,         0,     CreditBrainType::BRAIN_FAST_OFF  },
    {  354.5f,      CreditWordType::WORD_EE ,       187,     CreditBrainType::BRAIN_FAST_ON   },
    {  356.5f,      CreditWordType::WORD_AW ,       242,     CreditBrainType::BRAIN_NEXT_WORD },
    {  358.5f,      CreditWordType::WORD_OH ,       280,     CreditBrainType::BRAIN_NEXT_WORD },
    {  359.5f,      CreditWordType::WORD_AW ,       340,     CreditBrainType::BRAIN_NEXT_WORD },
    {  360.5f,      CreditWordType::WORD_AW ,       394,     CreditBrainType::BRAIN_NEXT_WORD },
    {  361.5f,      CreditWordType::WORD_EE ,       439,     CreditBrainType::BRAIN_NEXT_WORD },
    {  363.5f,      CreditWordType::WORD_AW ,       500,     CreditBrainType::BRAIN_NEXT_WORD },
    {  364.5f,      CreditWordType::WORD_AW ,       550,     CreditBrainType::BRAIN_NEXT_WORD },
    {  366.5f,      CreditWordType::WORD_EE ,       606,     CreditBrainType::BRAIN_NEXT_WORD },
    {  369.5f,      CreditWordType::WORD_OFF,         0,     CreditBrainType::BRAIN_FLY_OFF   },
    {  371.5f,      CreditWordType::WORD_OFF,       200,     CreditBrainType::BRAIN_FLY_ON    },
    {  372.5f,      CreditWordType::WORD_OH ,       258,     CreditBrainType::BRAIN_NEXT_WORD },
    {  374.5f,      CreditWordType::WORD_OFF,       332,     CreditBrainType::BRAIN_NEXT_WORD },
    {  376.5f,      CreditWordType::WORD_OFF,       416,     CreditBrainType::BRAIN_NEXT_WORD },
    {  378.5f,      CreditWordType::WORD_OFF,       494,     CreditBrainType::BRAIN_NEXT_WORD },
    {  380.5f,      CreditWordType::WORD_OFF,       576,     CreditBrainType::BRAIN_NEXT_WORD },
    {  381.5f,      CreditWordType::WORD_OFF,         0,     CreditBrainType::BRAIN_FAST_OFF  },
    {  382.5f,      CreditWordType::WORD_OFF,       255,     CreditBrainType::BRAIN_FAST_ON   },
    {  384.5f,      CreditWordType::WORD_OFF,       322,     CreditBrainType::BRAIN_NEXT_WORD },
    {  386.5f,      CreditWordType::WORD_OFF,       400,     CreditBrainType::BRAIN_NEXT_WORD },
    {  388.5f,      CreditWordType::WORD_OFF,       474,     CreditBrainType::BRAIN_NEXT_WORD },
    {  390.5f,      CreditWordType::WORD_OFF,       533,     CreditBrainType::BRAIN_NEXT_WORD },
    {  394.5f,      CreditWordType::WORD_OFF,         0,     CreditBrainType::BRAIN_FLY_OFF   },
    {  522.0f,      CreditWordType::WORD_OFF,         0,     CreditBrainType::BRAIN_OFF       },
    {  523.0f,      CreditWordType::WORD_AW ,       214,     CreditBrainType::BRAIN_FAST_ON   },
    {  525.0f,      CreditWordType::WORD_AW ,       297,     CreditBrainType::BRAIN_NEXT_WORD },
    {  527.0f,      CreditWordType::WORD_AW ,       348,     CreditBrainType::BRAIN_NEXT_WORD },
    {  531.0f,      CreditWordType::WORD_EE ,       400,     CreditBrainType::BRAIN_NEXT_WORD },
    {  535.0f,      CreditWordType::WORD_AW ,       455,     CreditBrainType::BRAIN_NEXT_WORD },
    {  537.0f,      CreditWordType::WORD_OH ,       523,     CreditBrainType::BRAIN_NEXT_WORD },
    {  541.0f,      CreditWordType::WORD_AW ,       593,     CreditBrainType::BRAIN_NEXT_WORD },
    {  545.0f,      CreditWordType::WORD_AW ,       619,     CreditBrainType::BRAIN_NEXT_WORD },
    {  549.0f,      CreditWordType::WORD_OFF,         0,     CreditBrainType::BRAIN_FLY_OFF   },
    {  554.0f,      CreditWordType::WORD_OFF,         0,     CreditBrainType::BRAIN_OFF       },
    {  555.0f,      CreditWordType::WORD_AW ,       214,     CreditBrainType::BRAIN_FAST_ON   },
    {  557.0f,      CreditWordType::WORD_AW ,       297,     CreditBrainType::BRAIN_NEXT_WORD },
    {  559.0f,      CreditWordType::WORD_AW ,       348,     CreditBrainType::BRAIN_NEXT_WORD },
    {  563.0f,      CreditWordType::WORD_EE ,       400,     CreditBrainType::BRAIN_NEXT_WORD },
    {  567.0f,      CreditWordType::WORD_AW ,       455,     CreditBrainType::BRAIN_NEXT_WORD },
    {  569.0f,      CreditWordType::WORD_OH ,       523,     CreditBrainType::BRAIN_NEXT_WORD },
    {  573.0f,      CreditWordType::WORD_AW ,       593,     CreditBrainType::BRAIN_NEXT_WORD },
    {  575.0f,      CreditWordType::WORD_AW ,       619,     CreditBrainType::BRAIN_NEXT_WORD },
    {  581.0f,      CreditWordType::WORD_OFF,         0,     CreditBrainType::BRAIN_FLY_OFF   },
    {  582.0f,      CreditWordType::WORD_AA ,         0,     CreditBrainType::BRAIN_OFF       },
    {  586.0f,      CreditWordType::WORD_OFF,         0,     CreditBrainType::BRAIN_OFF       },
    {  587.0f,      CreditWordType::WORD_AW ,       214,     CreditBrainType::BRAIN_FAST_ON   },
    {  589.0f,      CreditWordType::WORD_AW ,       297,     CreditBrainType::BRAIN_NEXT_WORD },
    {  591.0f,      CreditWordType::WORD_AW ,       348,     CreditBrainType::BRAIN_NEXT_WORD },
    {  595.0f,      CreditWordType::WORD_EE ,       400,     CreditBrainType::BRAIN_NEXT_WORD },
    {  599.0f,      CreditWordType::WORD_AW ,       455,     CreditBrainType::BRAIN_NEXT_WORD },
    {  601.0f,      CreditWordType::WORD_OH ,       523,     CreditBrainType::BRAIN_NEXT_WORD },
    {  605.0f,      CreditWordType::WORD_AW ,       593,     CreditBrainType::BRAIN_NEXT_WORD },
    {  609.0f,      CreditWordType::WORD_AW ,       619,     CreditBrainType::BRAIN_NEXT_WORD },
    {  613.0f,      CreditWordType::WORD_OFF,         0,     CreditBrainType::BRAIN_FLY_OFF   },
    {  616.0f,      CreditWordType::WORD_OFF,         0,     CreditBrainType::BRAIN_OFF       },
    {  617.0f,      CreditWordType::WORD_EE ,       150,     CreditBrainType::BRAIN_FAST_ON   },
    {  619.0f,      CreditWordType::WORD_OH ,       220,     CreditBrainType::BRAIN_NEXT_WORD },
    {  621.0f,      CreditWordType::WORD_AW ,       307,     CreditBrainType::BRAIN_NEXT_WORD },
    {  623.0f,      CreditWordType::WORD_AW ,       390,     CreditBrainType::BRAIN_NEXT_WORD },
    {  627.0f,      CreditWordType::WORD_EE ,       452,     CreditBrainType::BRAIN_NEXT_WORD },
    {  631.0f,      CreditWordType::WORD_AW ,       512,     CreditBrainType::BRAIN_NEXT_WORD },
    {  633.0f,      CreditWordType::WORD_AW ,       573,     CreditBrainType::BRAIN_NEXT_WORD },
    {  637.0f,      CreditWordType::WORD_AW ,       630,     CreditBrainType::BRAIN_NEXT_WORD },
    {  639.0f,      CreditWordType::WORD_AW ,       656,     CreditBrainType::BRAIN_NEXT_WORD },
    {  643.0f,      CreditWordType::WORD_OFF,         0,     CreditBrainType::BRAIN_FLY_OFF   },
    {  644.0f,      CreditWordType::WORD_AA ,         0,     CreditBrainType::BRAIN_OFF       },
    {  648.0f,      CreditWordType::WORD_OFF,         0,     CreditBrainType::BRAIN_OFF       },
    {  649.0f,      CreditWordType::WORD_AA ,       196,     CreditBrainType::BRAIN_FAST_ON   },
    {  651.0f,      CreditWordType::WORD_EE ,       247,     CreditBrainType::BRAIN_NEXT_WORD },
    {  653.0f,      CreditWordType::WORD_AW ,       299,     CreditBrainType::BRAIN_NEXT_WORD },
    {  655.0f,      CreditWordType::WORD_AW ,       371,     CreditBrainType::BRAIN_NEXT_WORD },
    {  658.0f,      CreditWordType::WORD_OH ,       443,     CreditBrainType::BRAIN_NEXT_WORD },
    {  659.0f,      CreditWordType::WORD_EE ,       475,     CreditBrainType::BRAIN_NEXT_WORD },
    {  661.0f,      CreditWordType::WORD_AW ,       512,     CreditBrainType::BRAIN_NEXT_WORD },
    {  662.0f,      CreditWordType::WORD_AA ,       544,     CreditBrainType::BRAIN_NEXT_WORD },
    {  664.0f,      CreditWordType::WORD_OH ,       573,     CreditBrainType::BRAIN_NEXT_WORD },
    {  667.0f,      CreditWordType::WORD_AA ,       610,     CreditBrainType::BRAIN_NEXT_WORD },
    {  669.0f,      CreditWordType::WORD_OFF,         0,     CreditBrainType::BRAIN_FAST_OFF  },
    {  670.0f,      CreditWordType::WORD_OFF,        48,     CreditBrainType::BRAIN_FAST_ON   },
    {  671.0f,      CreditWordType::WORD_OFF,       110,     CreditBrainType::BRAIN_NEXT_WORD },
    {  673.0f,      CreditWordType::WORD_OFF,       185,     CreditBrainType::BRAIN_NEXT_WORD },
    {  674.0f,      CreditWordType::WORD_OFF,       262,     CreditBrainType::BRAIN_NEXT_WORD },
    {  676.0f,      CreditWordType::WORD_OFF,       317,     CreditBrainType::BRAIN_NEXT_WORD },
    {  677.0f,      CreditWordType::WORD_OFF,       357,     CreditBrainType::BRAIN_NEXT_WORD },
    {  678.0f,      CreditWordType::WORD_OFF,       417,     CreditBrainType::BRAIN_NEXT_WORD },
    {  679.0f,      CreditWordType::WORD_OFF,       491,     CreditBrainType::BRAIN_NEXT_WORD },
    {  682.0f,      CreditWordType::WORD_OFF,       558,     CreditBrainType::BRAIN_NEXT_WORD },
    {  685.0f,      CreditWordType::WORD_OFF,       628,     CreditBrainType::BRAIN_NEXT_WORD },
    {  687.0f,      CreditWordType::WORD_OFF,       720,     CreditBrainType::BRAIN_NEXT_WORD },
    {  689.0f,      CreditWordType::WORD_OFF,         0,     CreditBrainType::BRAIN_FLY_OFF   },
    {  690.0f,      CreditWordType::WORD_OFF,       172,     CreditBrainType::BRAIN_FAST_ON   },
    {  692.0f,      CreditWordType::WORD_OFF,       263,     CreditBrainType::BRAIN_NEXT_WORD },
    {  694.0f,      CreditWordType::WORD_OFF,       346,     CreditBrainType::BRAIN_NEXT_WORD },
    {  696.0f,      CreditWordType::WORD_OFF,       423,     CreditBrainType::BRAIN_NEXT_WORD },
    {  698.0f,      CreditWordType::WORD_OFF,       480,     CreditBrainType::BRAIN_NEXT_WORD },
    {  700.0f,      CreditWordType::WORD_OFF,       536,     CreditBrainType::BRAIN_NEXT_WORD },
    {  702.0f,      CreditWordType::WORD_OFF,       583,     CreditBrainType::BRAIN_NEXT_WORD },
    {  705.0f,      CreditWordType::WORD_OFF,       633,     CreditBrainType::BRAIN_NEXT_WORD },
    {  708.0f,      CreditWordType::WORD_OFF,       668,     CreditBrainType::BRAIN_NEXT_WORD },
    {  712.0f,      CreditWordType::WORD_OFF,         0,     CreditBrainType::BRAIN_FLY_OFF   },
    {  719.0f,      CreditWordType::WORD_OFF,         0,     CreditBrainType::BRAIN_OFF       },
    {  720.0f,      CreditWordType::WORD_OFF,       182,     CreditBrainType::BRAIN_FAST_ON   },
    {  722.0f,      CreditWordType::WORD_OFF,       267,     CreditBrainType::BRAIN_NEXT_WORD },
    {  724.0f,      CreditWordType::WORD_OFF,       331,     CreditBrainType::BRAIN_NEXT_WORD },
    {  726.0f,      CreditWordType::WORD_OFF,       371,     CreditBrainType::BRAIN_NEXT_WORD },
    {  729.0f,      CreditWordType::WORD_OFF,       434,     CreditBrainType::BRAIN_NEXT_WORD },
    {  731.0f,      CreditWordType::WORD_OFF,       486,     CreditBrainType::BRAIN_NEXT_WORD },
    {  732.0f,      CreditWordType::WORD_OFF,       562,     CreditBrainType::BRAIN_NEXT_WORD },
    {  734.0f,      CreditWordType::WORD_OFF,       617,     CreditBrainType::BRAIN_NEXT_WORD },
    {  735.0f,      CreditWordType::WORD_OFF,         0,     CreditBrainType::BRAIN_FAST_OFF  },
    {  736.0f,      CreditWordType::WORD_AW ,       148,     CreditBrainType::BRAIN_FAST_ON   },
    {  738.0f,      CreditWordType::WORD_AW ,       211,     CreditBrainType::BRAIN_NEXT_WORD },
    {  740.0f,      CreditWordType::WORD_EE ,       298,     CreditBrainType::BRAIN_NEXT_WORD },
    {  742.0f,      CreditWordType::WORD_OH ,       367,     CreditBrainType::BRAIN_NEXT_WORD },
    {  744.0f,      CreditWordType::WORD_AW ,       440,     CreditBrainType::BRAIN_NEXT_WORD },
    {  746.0f,      CreditWordType::WORD_OH ,       506,     CreditBrainType::BRAIN_NEXT_WORD },
    {  747.0f,      CreditWordType::WORD_AW ,       533,     CreditBrainType::BRAIN_NEXT_WORD },
    {  748.0f,      CreditWordType::WORD_AW ,       601,     CreditBrainType::BRAIN_NEXT_WORD },
    {  749.0f,      CreditWordType::WORD_AW ,       645,     CreditBrainType::BRAIN_NEXT_WORD },
    {  750.0f,      CreditWordType::WORD_OFF,         0,     CreditBrainType::BRAIN_FAST_OFF  },
    {  753.0f,      CreditWordType::WORD_OFF,       123,     CreditBrainType::BRAIN_FLY_ON    },
    {  755.0f,      CreditWordType::WORD_OFF,       195,     CreditBrainType::BRAIN_NEXT_WORD },
    {  757.0f,      CreditWordType::WORD_OFF,       255,     CreditBrainType::BRAIN_NEXT_WORD },
    {  759.0f,      CreditWordType::WORD_OFF,       312,     CreditBrainType::BRAIN_NEXT_WORD },
    {  761.0f,      CreditWordType::WORD_OFF,       378,     CreditBrainType::BRAIN_NEXT_WORD },
    {  763.0f,      CreditWordType::WORD_OFF,       443,     CreditBrainType::BRAIN_NEXT_WORD },
    {  765.0f,      CreditWordType::WORD_OFF,       516,     CreditBrainType::BRAIN_NEXT_WORD },
    {  767.0f,      CreditWordType::WORD_OFF,       563,     CreditBrainType::BRAIN_NEXT_WORD },
    {  770.0f,      CreditWordType::WORD_OFF,       588,     CreditBrainType::BRAIN_NEXT_WORD },
    {  773.0f,      CreditWordType::WORD_OFF,       657,     CreditBrainType::BRAIN_NEXT_WORD },
    {  777.0f,      CreditWordType::WORD_OFF,         0,     CreditBrainType::BRAIN_FLY_OFF   },
    {  907.0f,      CreditWordType::WORD_OFF,         0,     CreditBrainType::BRAIN_OFF       },
    {  908.0f,      CreditWordType::WORD_AW ,       214,     CreditBrainType::BRAIN_FAST_ON   },
    {  910.0f,      CreditWordType::WORD_AW ,       297,     CreditBrainType::BRAIN_NEXT_WORD },
    {  912.0f,      CreditWordType::WORD_AW ,       348,     CreditBrainType::BRAIN_NEXT_WORD },
    {  916.0f,      CreditWordType::WORD_EE ,       400,     CreditBrainType::BRAIN_NEXT_WORD },
    {  920.0f,      CreditWordType::WORD_AW ,       455,     CreditBrainType::BRAIN_NEXT_WORD },
    {  922.0f,      CreditWordType::WORD_OH ,       523,     CreditBrainType::BRAIN_NEXT_WORD },
    {  926.0f,      CreditWordType::WORD_AW ,       593,     CreditBrainType::BRAIN_NEXT_WORD },
    {  930.0f,      CreditWordType::WORD_AW ,       616,     CreditBrainType::BRAIN_NEXT_WORD },
    {  934.0f,      CreditWordType::WORD_OFF,         0,     CreditBrainType::BRAIN_FLY_OFF   },
    {  939.0f,      CreditWordType::WORD_OFF,         0,     CreditBrainType::BRAIN_OFF       },
    {  940.0f,      CreditWordType::WORD_AW ,       214,     CreditBrainType::BRAIN_FAST_ON   },
    {  942.0f,      CreditWordType::WORD_AW ,       297,     CreditBrainType::BRAIN_NEXT_WORD },
    {  944.0f,      CreditWordType::WORD_AW ,       348,     CreditBrainType::BRAIN_NEXT_WORD },
    {  948.0f,      CreditWordType::WORD_EE ,       400,     CreditBrainType::BRAIN_NEXT_WORD },
    {  952.0f,      CreditWordType::WORD_AW ,       455,     CreditBrainType::BRAIN_NEXT_WORD },
    {  954.0f,      CreditWordType::WORD_OH ,       523,     CreditBrainType::BRAIN_NEXT_WORD },
    {  958.0f,      CreditWordType::WORD_AW ,       593,     CreditBrainType::BRAIN_NEXT_WORD },
    {  960.0f,      CreditWordType::WORD_AW ,       616,     CreditBrainType::BRAIN_NEXT_WORD },
    {  966.0f,      CreditWordType::WORD_OFF,         0,     CreditBrainType::BRAIN_FLY_OFF   },
    {  967.0f,      CreditWordType::WORD_AA ,         0,     CreditBrainType::BRAIN_OFF       },
    {  971.0f,      CreditWordType::WORD_OFF,         0,     CreditBrainType::BRAIN_OFF       },
    {  972.0f,      CreditWordType::WORD_AW ,       214,     CreditBrainType::BRAIN_FAST_ON   },
    {  974.0f,      CreditWordType::WORD_AW ,       297,     CreditBrainType::BRAIN_NEXT_WORD },
    {  976.0f,      CreditWordType::WORD_AW ,       348,     CreditBrainType::BRAIN_NEXT_WORD },
    {  980.0f,      CreditWordType::WORD_EE ,       400,     CreditBrainType::BRAIN_NEXT_WORD },
    {  984.0f,      CreditWordType::WORD_AW ,       455,     CreditBrainType::BRAIN_NEXT_WORD },
    {  986.0f,      CreditWordType::WORD_OH ,       523,     CreditBrainType::BRAIN_NEXT_WORD },
    {  990.0f,      CreditWordType::WORD_AW ,       593,     CreditBrainType::BRAIN_NEXT_WORD },
    {  994.0f,      CreditWordType::WORD_AW ,       616,     CreditBrainType::BRAIN_NEXT_WORD },
    {  998.0f,      CreditWordType::WORD_OFF,         0,     CreditBrainType::BRAIN_FLY_OFF   },
    { 1001.0f,      CreditWordType::WORD_OFF,         0,     CreditBrainType::BRAIN_OFF       },
    { 1002.0f,      CreditWordType::WORD_EE ,       150,     CreditBrainType::BRAIN_FAST_ON   },
    { 1004.0f,      CreditWordType::WORD_OH ,       220,     CreditBrainType::BRAIN_NEXT_WORD },
    { 1006.0f,      CreditWordType::WORD_AW ,       307,     CreditBrainType::BRAIN_NEXT_WORD },
    { 1008.0f,      CreditWordType::WORD_AW ,       390,     CreditBrainType::BRAIN_NEXT_WORD },
    { 1012.0f,      CreditWordType::WORD_EE ,       452,     CreditBrainType::BRAIN_NEXT_WORD },
    { 1016.0f,      CreditWordType::WORD_AW ,       512,     CreditBrainType::BRAIN_NEXT_WORD },
    { 1018.0f,      CreditWordType::WORD_AW ,       573,     CreditBrainType::BRAIN_NEXT_WORD },
    { 1022.0f,      CreditWordType::WORD_AW ,       630,     CreditBrainType::BRAIN_NEXT_WORD },
    { 1024.0f,      CreditWordType::WORD_AW ,       656,     CreditBrainType::BRAIN_NEXT_WORD },
    { 1028.0f,      CreditWordType::WORD_OFF,         0,     CreditBrainType::BRAIN_FLY_OFF   },
    { 1029.0f,      CreditWordType::WORD_AA ,         0,     CreditBrainType::BRAIN_OFF       },
    { 1033.0f,      CreditWordType::WORD_OFF,         0,     CreditBrainType::BRAIN_OFF       }
};
int gCreditsTimingCount = LENGTH(gCreditsTiming);  //0x6A2B98  上游是 static；测试版 PDB 是公开符号 ?gCreditsTimingCount@@3HA

















































































































// CreditsOverlay 上游定义在 CreditScreen.h；这里两个函数写在类里面。证据：测试版 PDB 把 CreditsOverlay::Draw 标成 inline，它的行号记录只有一行（creditscreen.cpp 第 416 行）。建构函数写在类里面是照 StoreScreenOverlay 推测的（测试版第 417～425 行也放得下一个写在类外的建构函数；两种写法的机器码相同）。
class CreditsOverlay : public Widget
{
public:
	CreditScreen*			mParent;

public:
	CreditsOverlay(CreditScreen* theCreditScreen)
	{
		mParent = theCreditScreen;
		mMouseVisible = false;
		mHasAlpha = true;
	}
	void Draw(Graphics* g) { mParent->DrawOverlay(g); }
};

// 成段的空行让断言和大部分语句落在测试版 0.9.9.1029 行号表的行上：TOD_ASSERT 把 __LINE__ 推进 TodAssertFailed 的参数，行号是测试版机器码的一部分。增删行数不影响 1051。




//0x433A70
CreditScreen::CreditScreen(LawnApp* theApp)
{
	mApp = theApp;
	mClip = false;
	mCreditsReanimID = ReanimationID::REANIMATIONID_NULL;
	mFogParticleID = ParticleSystemID::PARTICLESYSTEMID_NULL;
	mUpdateCount = 0;
	mDrawCount = 0;
    mLastDrawCount = 0;
	mBlinkCountdown = CREDITS_BLINK_RATE;
	mDontSync = false;
	mCreditsPaused = false;
	mPreloaded = false;

	mApp->mEffectSystem->EffectSystemFreeAll();
	mApp->mMusic->StopAllMusic();
	TodLoadResources("DelayLoad_Credits");

    mBrainPosX = 0.0f;
    mBrainPosY = 0.0f;
    mCreditsPhase = CreditsPhase::CREDITS_MAIN1;
    mCreditsPhaseCounter = 0;
    mDrawBrain = false;

	mMainMenuButton = MakeButton(CreditScreen::Credits_Button_MainMenu, this, _S("[CREDITS_MAIN_MENU_BUTTON]"));
	mMainMenuButton->Resize(298, 554, 209, 46);
	mMainMenuButton->SetVisible(false);

	mReplayButton = MakeNewButton(CreditScreen::Credits_Button_Replay, this, _S("[CREDITS_REPLAY_BUTTON]"), FONT_HOUSEOFTERROR16, IMAGE_CREDITS_PLAYBUTTON, NULL, NULL);
	mReplayButton->mTextDownOffsetX = 1;
	mReplayButton->mTextDownOffsetY = 1;
	mReplayButton->mColors[ButtonWidget::COLOR_LABEL] = Color(255, 255, 255);
	mReplayButton->mColors[ButtonWidget::COLOR_LABEL_HILITE] = Color(213, 159, 43);
	mReplayButton->Resize(10, 530, 125, 65);
    mReplayButton->SetVisible(false);
	mReplayButton->mTextOffsetX = 33;
	mReplayButton->mTextOffsetY = -5;

	mOverlayWidget = new CreditsOverlay(this);
	mOverlayWidget->Resize(0, 0, BOARD_WIDTH, BOARD_HEIGHT);
	
	mOriginalMusicVolume = mApp->mMusicVolume;
	if (mApp->mMusicVolume < 0.1)
	{
		mApp->SetMusicVolume(0.85);
	}
}


//0x433E20、0x433E40
CreditScreen::~CreditScreen()
{
	mApp->SetMusicVolume(mOriginalMusicVolume);
	delete mReplayButton;
	delete mMainMenuButton;
	delete mOverlayWidget;
}

void CreditScreen::AddedToManager(WidgetManager* theWidgetManager)  //0x433EE0
{
	Widget::AddedToManager(theWidgetManager);
	AddWidget(mMainMenuButton);
	AddWidget(mReplayButton);
	AddWidget(mOverlayWidget);
}

void CreditScreen::RemovedFromManager(WidgetManager* theWidgetManager)  //0x433F30
{
	Widget::RemovedFromManager(theWidgetManager);
	RemoveWidget(mMainMenuButton);
	RemoveWidget(mReplayButton);
	RemoveWidget(mOverlayWidget);
}

// PreLoadCredits 前面原来多半还有一个小函数，名字没有留下来：下面每一行的两个调用就是它的内容，1051 里全部内联。这里不替它取名，直接写开。
//        依据见档尾（PreLoadCredits）






void CreditScreen::PreLoadCredits()  //0x433F80
{
    mPreloaded = true;
    mApp->mMusic->MusicCreditScreenInit();  // [1051] 原版在这里初始化片尾音乐（433FB7 call 45AAC0，唯一的调用处）；上游没有调用它，测试版没有这个函数
    TodLoadResources("DelayLoad_Background1");
	TodLoadResources("DelayLoad_Background2");
	TodLoadResources("DelayLoad_Background3");
	TodLoadResources("DelayLoad_Background4");
	TodLoadResources("DelayLoad_Background5");
	TodLoadResources("DelayLoad_Background6");

    ReanimatorEnsureDefinitionLoaded(ReanimationType::REANIM_CREDITS_MAIN, true); ReanimationPreload(ReanimationType::REANIM_CREDITS_MAIN);
    ReanimatorEnsureDefinitionLoaded(ReanimationType::REANIM_CREDITS_MAIN2, true); ReanimationPreload(ReanimationType::REANIM_CREDITS_MAIN2);
    ReanimatorEnsureDefinitionLoaded(ReanimationType::REANIM_CREDITS_MAIN3, true); ReanimationPreload(ReanimationType::REANIM_CREDITS_MAIN3);
    ReanimatorEnsureDefinitionLoaded(ReanimationType::REANIM_ZOMBIE_CREDITS_DANCE, true); ReanimationPreload(ReanimationType::REANIM_ZOMBIE_CREDITS_DANCE);
    ReanimatorEnsureDefinitionLoaded(ReanimationType::REANIM_CREDITS_BIGBRAIN, true); ReanimationPreload(ReanimationType::REANIM_CREDITS_BIGBRAIN);
    ReanimatorEnsureDefinitionLoaded(ReanimationType::REANIM_CREDITS_FLOWER_PETALS, true); ReanimationPreload(ReanimationType::REANIM_CREDITS_FLOWER_PETALS);
    ReanimatorEnsureDefinitionLoaded(ReanimationType::REANIM_CREDITS_INFANTRY, true); ReanimationPreload(ReanimationType::REANIM_CREDITS_INFANTRY);
    ReanimatorEnsureDefinitionLoaded(ReanimationType::REANIM_CREDITS_STAGE, true); ReanimationPreload(ReanimationType::REANIM_CREDITS_STAGE);
    ReanimatorEnsureDefinitionLoaded(ReanimationType::REANIM_CREDITS_THROAT, true); ReanimationPreload(ReanimationType::REANIM_CREDITS_THROAT);
    ReanimatorEnsureDefinitionLoaded(ReanimationType::REANIM_SUNFLOWER, true); ReanimationPreload(ReanimationType::REANIM_SUNFLOWER);
    ReanimatorEnsureDefinitionLoaded(ReanimationType::REANIM_SUN, true); ReanimationPreload(ReanimationType::REANIM_SUN);
    ReanimatorEnsureDefinitionLoaded(ReanimationType::REANIM_CREDITS_CRAZYDAVE, true); ReanimationPreload(ReanimationType::REANIM_CREDITS_CRAZYDAVE);
    ReanimatorEnsureDefinitionLoaded(ReanimationType::REANIM_ZOMBIE, true); ReanimationPreload(ReanimationType::REANIM_ZOMBIE);
    ReanimatorEnsureDefinitionLoaded(ReanimationType::REANIM_DIGGER, true); ReanimationPreload(ReanimationType::REANIM_DIGGER);
    ReanimatorEnsureDefinitionLoaded(ReanimationType::REANIM_ZOMBIE_FOOTBALL, true); ReanimationPreload(ReanimationType::REANIM_ZOMBIE_FOOTBALL);
    ReanimatorEnsureDefinitionLoaded(ReanimationType::REANIM_ZOMBIE_CREDITS_CONEHEAD, true); ReanimationPreload(ReanimationType::REANIM_ZOMBIE_CREDITS_CONEHEAD);
    ReanimatorEnsureDefinitionLoaded(ReanimationType::REANIM_ZOMBIE_CREDITS_SCREEN_DOOR, true); ReanimationPreload(ReanimationType::REANIM_ZOMBIE_CREDITS_SCREEN_DOOR);
    ReanimatorEnsureDefinitionLoaded(ReanimationType::REANIM_CREDITS_ZOMBIEARMY1, true); ReanimationPreload(ReanimationType::REANIM_CREDITS_ZOMBIEARMY1);
    ReanimatorEnsureDefinitionLoaded(ReanimationType::REANIM_CREDITS_ZOMBIEARMY2, true); ReanimationPreload(ReanimationType::REANIM_CREDITS_ZOMBIEARMY2);
    ReanimatorEnsureDefinitionLoaded(ReanimationType::REANIM_CREDITS_TOMBSTONES, true); ReanimationPreload(ReanimationType::REANIM_CREDITS_TOMBSTONES);
    ReanimatorEnsureDefinitionLoaded(ReanimationType::REANIM_CREDITS_SOLARPOWER, true); ReanimationPreload(ReanimationType::REANIM_CREDITS_SOLARPOWER);
    ReanimatorEnsureDefinitionLoaded(ReanimationType::REANIM_CREDITS_ANYHOUR, true); ReanimationPreload(ReanimationType::REANIM_CREDITS_ANYHOUR);
    ReanimatorEnsureDefinitionLoaded(ReanimationType::REANIM_CREDITS_WEARETHEUNDEAD, true); ReanimationPreload(ReanimationType::REANIM_CREDITS_WEARETHEUNDEAD);
    ReanimatorEnsureDefinitionLoaded(ReanimationType::REANIM_CREDITS_DISCOLIGHTS, true); ReanimationPreload(ReanimationType::REANIM_CREDITS_DISCOLIGHTS);
    ReanimatorEnsureDefinitionLoaded(ReanimationType::REANIM_CREDITS_BOSSDANCE, true); ReanimationPreload(ReanimationType::REANIM_CREDITS_BOSSDANCE);
    ReanimatorEnsureDefinitionLoaded(ReanimationType::REANIM_TALLNUT, true); ReanimationPreload(ReanimationType::REANIM_TALLNUT);
    ReanimatorEnsureDefinitionLoaded(ReanimationType::REANIM_SNOWPEA, true); ReanimationPreload(ReanimationType::REANIM_SNOWPEA);
    ReanimatorEnsureDefinitionLoaded(ReanimationType::REANIM_PEASHOOTER, true); ReanimationPreload(ReanimationType::REANIM_PEASHOOTER);
    ReanimatorEnsureDefinitionLoaded(ReanimationType::REANIM_REPEATER, true); ReanimationPreload(ReanimationType::REANIM_REPEATER);
    ReanimatorEnsureDefinitionLoaded(ReanimationType::REANIM_KERNELPULT, true); ReanimationPreload(ReanimationType::REANIM_KERNELPULT);
    ReanimatorEnsureDefinitionLoaded(ReanimationType::REANIM_WALLNUT, true); ReanimationPreload(ReanimationType::REANIM_WALLNUT);
    ReanimatorEnsureDefinitionLoaded(ReanimationType::REANIM_FUMESHROOM, true); ReanimationPreload(ReanimationType::REANIM_FUMESHROOM);
    ReanimatorEnsureDefinitionLoaded(ReanimationType::REANIM_PUFFSHROOM, true); ReanimationPreload(ReanimationType::REANIM_PUFFSHROOM);
    ReanimatorEnsureDefinitionLoaded(ReanimationType::REANIM_SUNSHROOM, true); ReanimationPreload(ReanimationType::REANIM_SUNSHROOM);

    ReanimatorDefinition* aMain2Def = &gReanimatorDefArray[(int)ReanimationType::REANIM_CREDITS_MAIN2];
    for (int aTrackIndex = 0; aTrackIndex < aMain2Def->mTrackCount; aTrackIndex++)
    {
        ReanimatorTrack* aTrack = &aMain2Def->mTracks[aTrackIndex];
        for (int aTransIndex = 0; aTransIndex < aTrack->mTransformCount; aTransIndex++)
        {
            ReanimatorTransform& aTrans = aTrack->mTransforms[aTransIndex];
            if (aTransIndex < 124 && (strcmp(aTrack->mName, "Words") == 0 || strcmp(aTrack->mName, "Words2") == 0))
            {
                aTrans.mFont = FONT_BRIANNETOD32BLACK;
            }
        }
    }
    ReanimatorDefinition* aMain3Def = &gReanimatorDefArray[(int)ReanimationType::REANIM_CREDITS_MAIN3];
    for (int aTrackIndex = 0; aTrackIndex < aMain3Def->mTrackCount; aTrackIndex++)
    {
        ReanimatorTrack* aTrack = &aMain3Def->mTracks[aTrackIndex];
        for (int aTransIndex = 0; aTransIndex < aTrack->mTransformCount; aTransIndex++)
        {
            ReanimatorTransform& aTrans = aTrack->mTransforms[aTransIndex];
            if (aTransIndex < 124 && (strcmp(aTrack->mName, "Words") == 0 || strcmp(aTrack->mName, "Words2") == 0))
            {
                aTrans.mFont = FONT_BRIANNETOD32BLACK;
            }
        }
    }
    ReanimatorDefinition* aUndeadDef = &gReanimatorDefArray[(int)ReanimationType::REANIM_CREDITS_WEARETHEUNDEAD];
    for (int aTrackIndex = 0; aTrackIndex < aUndeadDef->mTrackCount; aTrackIndex++)
    {
        ReanimatorTrack* aTrack = &aUndeadDef->mTracks[aTrackIndex];
        for (int aTransIndex = 0; aTransIndex < aTrack->mTransformCount; aTransIndex++)
        {
            ReanimatorTransform& aTrans = aTrack->mTransforms[aTransIndex];
            if (aTrans.mFont)
            {
                aTrans.mFont = FONT_BRIANNETOD32BLACK;
            }
        }
    }
}




















//0x434C70
void CreditScreen::GetTiming(CreditsTiming** theBeforeTiming, CreditsTiming** theAfterTiming, float* theFraction)
{
    Reanimation* aCreditsReanim = mApp->ReanimationGet(mCreditsReanimID);
    float aFrameCount = aCreditsReanim->mDefinition->mTracks->mTransformCount * aCreditsReanim->mAnimTime - 1.0f;
    if (mCreditsPhase == CreditsPhase::CREDITS_MAIN1)
    {
        aFrameCount += 2.0f;
    }
    else if (mCreditsPhase == CreditsPhase::CREDITS_MAIN2)
    {
        aFrameCount += 400.0f;
    }
    else if (mCreditsPhase == CreditsPhase::CREDITS_MAIN3)
    {
        aFrameCount += 785.0f;
    }
    else
    {
        *theBeforeTiming = NULL;
        *theAfterTiming = NULL;
        *theFraction = 0.0f;
        return;
    }

    if (aFrameCount < gCreditsTiming[0].mFrame)
    {
        *theBeforeTiming = NULL;
        *theAfterTiming = &gCreditsTiming[0];
        *theFraction = aFrameCount / gCreditsTiming[0].mFrame;
    }
    else
    {
        for (int i = 0; i < gCreditsTimingCount - 1; i++)
        {
            CreditsTiming* aTiming1 = &gCreditsTiming[i];
            CreditsTiming* aTiming2 = &gCreditsTiming[i + 1];
            TOD_ASSERT(aTiming1->mFrame < aTiming2->mFrame);

            if (aTiming2->mFrame > aFrameCount)
            {
                *theBeforeTiming = aTiming1;
                *theAfterTiming = aTiming2;
                *theFraction = (aFrameCount - aTiming1->mFrame) / (aTiming2->mFrame - aTiming1->mFrame);
                return;
            }
        }

        *theBeforeTiming = &gCreditsTiming[gCreditsTimingCount - 1];
        *theAfterTiming = NULL;
        *theFraction = 0.0f;
    }
}
Reanimation* CreditScreen::PlayReanim(int aIndex)  //0x434D60
{
    Reanimation* aOldReanim = mApp->ReanimationTryToGet(mCreditsReanimID);  // [1051] 原为同一个变量先存旧的动画。原版旧动画只用来 ReanimationDie（434D96，没有存起来）；aIndex 不是 1～3 时 434EF0 读的 [esp+8] 是开头 push ecx 留的那一格（没有初值的区域变量）

    if (aOldReanim)
    {
        aOldReanim->ReanimationDie();
    }


    Reanimation* aCreditsReanim;
    if (aIndex == 1)
    {
        aCreditsReanim = mApp->AddReanimation(0.0f, 0.0f, 0, ReanimationType::REANIM_CREDITS_MAIN);
        aCreditsReanim->AssignRenderGroupToPrefix("Background", 1);
        aCreditsReanim->AssignRenderGroupToPrefix("attacher__Zombie", 2);
        aCreditsReanim->AssignRenderGroupToPrefix("Words", 3);
        aCreditsReanim->AssignRenderGroupToPrefix("SpotFront", 3);
    }
    else if (aIndex == 2)
    {
        aCreditsReanim = mApp->AddReanimation(0.0f, 0.0f, 0, ReanimationType::REANIM_CREDITS_MAIN2);
        aCreditsReanim->AssignRenderGroupToPrefix("Background", 1);
        aCreditsReanim->AssignRenderGroupToPrefix("attacher__Zombie", 2);
        aCreditsReanim->AssignRenderGroupToPrefix("Words", 3);
        aCreditsReanim->AssignRenderGroupToPrefix("SpotFront", 3);
        aCreditsReanim->AssignRenderGroupToPrefix("attacher__undead", 2);
    }
    else if (aIndex == 3)
    {
        aCreditsReanim = mApp->AddReanimation(0.0f, 0.0f, 0, ReanimationType::REANIM_CREDITS_MAIN3);
        aCreditsReanim->AssignRenderGroupToPrefix("Background", 1);
        aCreditsReanim->AssignRenderGroupToPrefix("attacher__Zombie", 2);
        aCreditsReanim->AssignRenderGroupToPrefix("attacher__DiscoLights", 2);
        aCreditsReanim->AssignRenderGroupToPrefix("Words", 3);
        aCreditsReanim->AssignRenderGroupToPrefix("attacher__cattail", 3);
        aCreditsReanim->AssignRenderGroupToPrefix("SpotFront", 3);
        aCreditsReanim->AssignRenderGroupToPrefix("attacher__undead", 2);
    }
    else
    {
        TOD_ASSERT();  // [1051] 原有 return NULL;。原版 434E8D cmp esi,3 / jne 434EF0，434EF0 mov esi,[esp+8] 后落到共用的结尾 434EF4，不提前返回（会改变行为）
    }

    aCreditsReanim->mIsAttachment = true;
    aCreditsReanim->mLoopType = ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD;
    mCreditsReanimID = mApp->ReanimationGetID(aCreditsReanim);
	return aCreditsReanim;
}

void DrawDisco(Graphics* g, float aCenterX, float aCenterY, float theTime)  //0x434F20
{
    if (!gSexyAppBase->Is3DAccelerated())
        return;










    float x1 = cos(theTime) * 600.0f;
    float y1 = sin(theTime) * 200.0f;
    float x2 = cos(theTime + PI / 2) * 600.0f;
    float y2 = sin(theTime + PI / 2) * 200.0f;
    float x3 = cos(theTime + PI) * 600.0f;
    float y3 = sin(theTime + PI) * 200.0f;
    float x4 = cos(theTime + PI + PI / 2) * 600.0f;
    float y4 = sin(theTime + PI + PI / 2) * 200.0f;

    Image* aImage = IMAGE_REANIM_CREDITS_DISCOLIGHTS;  // [1051] 原为先宣告 aVerts、再算 aColor，图片直接写在 BltTrianglesTex 的引数里。原版 435037 在 Color 呼叫之前把图片读进 esi（跨呼叫保存）， 43505F 的 Color 呼叫之前没有六个 TriVertex() 的 color = 0 存入（被消掉），所以没有整数零暂存器，43508D fldz / fst 存 0.0

    int aColor = Color(255, 255, 255, 128).ToInt();
    TriVertex aVerts[2][3];


    aVerts[0][0].x = x1 + aCenterX;
    aVerts[0][0].y = y1 + aCenterY;
    aVerts[0][0].u = 0.0;
    aVerts[0][0].v = 0.0;
    aVerts[0][0].color = aColor;
    aVerts[0][1].x = x2 + aCenterX;
    aVerts[0][1].y = y2 + aCenterY;
    aVerts[0][1].u = 1.0;
    aVerts[0][1].v = 0.0;

    aVerts[0][1].color = aColor;
    aVerts[0][2].x = x4 + aCenterX;
    aVerts[0][2].y = y4 + aCenterY;
    aVerts[0][2].u = 0.0;
    aVerts[0][2].v = 1.0;

    aVerts[0][2].color = aColor;
    aVerts[1][0].x = x4 + aCenterX;
    aVerts[1][0].y = y4 + aCenterY;
    aVerts[1][0].u = 0.0;
    aVerts[1][0].v = 1.0;

    aVerts[1][0].color = aColor;
    aVerts[1][1].x = x2 + aCenterX;
    aVerts[1][1].y = y2 + aCenterY;
    aVerts[1][1].u = 1.0;
    aVerts[1][1].v = 0.0;

    aVerts[1][1].color = aColor;
    aVerts[1][2].x = x3 + aCenterX;
    aVerts[1][2].y = y3 + aCenterY;
    aVerts[1][2].u = 1.0;
    aVerts[1][2].v = 1.0;

    aVerts[1][2].color = aColor;
    g->mDestImage->BltTrianglesTex(
        aImage,
        aVerts,
        2, 
        Rect(0, 0, BOARD_WIDTH, BOARD_HEIGHT),
        Color::White,
        Graphics::DRAWMODE_ADDITIVE,  // [1051] 原为 g->mDrawMode；原版写死为叠加模式
        0.0f, 
        0.0f, 
        g->mLinearBlend
    );
}

void CreditScreen::DrawFogEffect(Graphics* g, float theTime)  //0x4351E0
{
    Reanimation* aCreditsReanim = mApp->ReanimationGet(mCreditsReanimID);
    // [1051] 原为 ?:。原版 43520C 在呼叫 Is3DAccelerated 之前就读 IMAGE_FOG 存进 [esp+34h]，435227 jne 跳过改写：先设再改写
    Image* aFogImage = IMAGE_FOG;
    if (!mApp->Is3DAccelerated())
        aFogImage = IMAGE_FOG_SOFTWARE;

    for (int x = 0; x < 14; x++)
    {
        for (int y = 0; y < 7; y++)
        {
            // 原为写在两层回圈之前。测试版 4347B0 的行号表在第 799 行（aFogImage）与第 805 行（for x）之间没有任何一行，
            //        theTime * 255 的 fld／fmul／_ftol2 记在第 809 行（for y 第 807 行之后、回圈里的第一行，被提到回圈外）；
            //        原版 435236 xor edi,edi 在 fmul 之前、43523E 的 x = 0 存入在 _ftol2 之前，这样写之后这一段的形状相同
            //        （写在两层回圈之前时，这两个清零都排到 _ftol2 之后）。
            //        theTime 在函数里不变，每一次算出来的值相同
            int aFadeAmount = theTime * 255.0f;
            // 取得格子内的雾的形状
            int aCelLook = x * 13 + (x + 17) * y;  // [1051] 原为 x + (x + 17) * y
            int aCelCol = aCelLook % 8;
            // 本格浓雾横坐标 = 列 * 80 - 15
            float aPosX = x * 80 - 15.0f;
            // 本格浓雾纵坐标 = 行 * 85 + 200
            float aPosY = y * 85 + 200.0f;
            // 开始计算周期变化的颜色，aAnimTime 为动画播放到当前时刻所需的时间（单位 1/100 秒）
            // [1051] 原为 / (mAnimRate * SECONDS_PER_UPDATE)、aAnimTime * PI * 2、6 * PI * x / 14、aTime / 900 + aPhaseY（不舍入）。
            //        原版 4352DA fdiv dword [esi+8] / 4352DD fmul qword [100.0]；4352EB fmul 折好的 2π / 4352ED fst qword（aTime 不舍入）；
            //        43528A、4352F5 fmul qword [3.0] 再乘 2π；43530F fdiv [900] / 435315 fstp dword（商先舍入）/ 435319 fadd
            float aAnimTime = aCreditsReanim->mDefinition->mTracks->mTransformCount * aCreditsReanim->mAnimTime / aCreditsReanim->mAnimRate * 100;
            double aTime = aAnimTime * (PI * 2);
            // 与行、列有关的初始相位
            float aPhaseX = x * 3.0 * (PI * 2) / 14;
            float aPhaseY = y * 3.0 * (PI * 2) / 7;
            // 根据初相和时间计算当前相位
            float aMotion = 13 + 4 * sin((float)(aTime / 900) + aPhaseY) + 8 * sin((float)(aTime / 500) + aPhaseX);

            // [1051] 原为一次算完才取整（255 - k * 1.5f - aMotion * 1.5f）；原版分两步取整
            // 两步取整写在一句里，不写成两句（先存 aColorVariant 再减）：测试版 4347B0 第 824 行一行里两个 _ftol2_sse（434921～434956）：一句、里面先转成 int
            int aColorVariant = (int)(255 - (aCelLook % 20) * 1.5f) - aMotion * 1.5f;
            int aLightnessVariant = (aCelLook / 20 * 20 - aCelLook + 255) - aMotion;  // [1051] 原为 255 - (aCelLook % 20) - aMotion；原版 4353D1 从商的 20 倍减去 aCelLook，4353D3 再加 255
            if (!mApp->Is3DAccelerated())
            {
                aPosX += 10;
                aPosY += 23;
                aLightnessVariant = 255;  // [1051] 上游先求 aCelCol，再写两个 255；原版 435413、435417 写入两个 255，435426 才求列号的余数
                aColorVariant = 255;
                aCelCol = aCelLook % Sexy::IMAGE_FOG_SOFTWARE->mNumCols;
            }

            g->SetColorizeImages(true);
            g->SetColor(Color(aColorVariant, aColorVariant, aLightnessVariant, aFadeAmount));
            g->DrawImageCel(aFogImage, aPosX, aPosY, aCelCol, 0);
            g->SetColorizeImages(false);
        }
    }
}
void CreditScreen::DrawOverlay(Graphics* g)  //0x4354E0
{
    if (mCreditsPhase != CreditsPhase::CREDITS_END)
        return;



    int aFadeAlpha = TodAnimateCurve(50, 100, mCreditsPhaseCounter, 255, 0, TodCurves::CURVE_LINEAR);

    if (aFadeAlpha > 0)
    {
        g->SetColor(Color(0, 0, 0, aFadeAlpha));
        g->FillRect(0, 0, mWidth, mHeight);
    }
}
void CreditScreen::DrawFinalCredits(Graphics* g)  //0x435550
{
    TodDrawString(g, _S("[CREDITS_GAMENAME]"), BOARD_WIDTH / 2, 60, FONT_HOUSEOFTERROR28, Color::White, DrawStringJustification::DS_ALIGN_CENTER);

    Rect aRectNames1(405, 90, 200, 200);
    TodDrawStringWrapped(g, _S("[CREDITS_NAMES1]"), aRectNames1, FONT_HOUSEOFTERROR16, Color::White, DrawStringJustification::DS_ALIGN_LEFT);
    Rect aRectRoles1(190, 90, 200, 200);
    TodDrawStringWrapped(g, _S("[CREDITS_ROLES1]"), aRectRoles1, FONT_HOUSEOFTERROR16, Color::White, DrawStringJustification::DS_ALIGN_RIGHT);
    Rect aRectNames2(340, 280, 450, 250);

    TodDrawStringWrapped(g, _S("[CREDITS_NAMES2]"), aRectNames2, FONT_HOUSEOFTERROR16, Color::White, DrawStringJustification::DS_ALIGN_LEFT);
    Rect aRectRoles2(30, 280, 300, 250);
    TodDrawStringWrapped(g, _S("[CREDITS_ROLES2]"), aRectRoles2, FONT_HOUSEOFTERROR16, Color::White, DrawStringJustification::DS_ALIGN_RIGHT);

    TodDrawString(g, _S("[CREDITS_THANKS]"), BOARD_WIDTH / 2, 530, FONT_HOUSEOFTERROR16, Color::White, DrawStringJustification::DS_ALIGN_CENTER);
}

void DrawReanimToPreload(Graphics* g, ReanimationType theReanimType)  //0x435A90
{
    Reanimation aReanim;
    aReanim.mAnimTime = 0.3f;  // [1051] 原为 mAnimRate = 0.3f
    aReanim.ReanimationInitializeType(0.0f, 0.0f, theReanimType);
    aReanim.Draw(g);
}


void CreditScreen::Draw(Graphics* g)  //0x435B60
{
    g->SetLinearBlend(true);

    if (!mPreloaded)
    {
        g->SetColor(Color::Black);
        g->FillRect(0, 0, mWidth, mHeight);
        mDrawCount = 1;
        return;
    }

    mDrawCount++;
    if (mDrawCount == 2)
    {
        g->DrawImage(IMAGE_BACKGROUND1, 0, 0);
        g->DrawImage(IMAGE_BACKGROUND2, 0, 0);
        g->DrawImage(IMAGE_BACKGROUND3, 0, 0);
        g->DrawImage(IMAGE_BACKGROUND4, 0, 0);
        g->DrawImage(IMAGE_BACKGROUND5, 0, 0);
        DrawReanimToPreload(g, ReanimationType::REANIM_CREDITS_BOSSDANCE);
        DrawReanimToPreload(g, ReanimationType::REANIM_CREDITS_CRAZYDAVE);
        DrawReanimToPreload(g, ReanimationType::REANIM_ZOMBIE_CREDITS_DANCE);
        DrawReanimToPreload(g, ReanimationType::REANIM_CREDITS_STAGE);
        DrawReanimToPreload(g, ReanimationType::REANIM_SUNFLOWER);
    }
    g->SetColor(Color::Black);
    g->FillRect(0, 0, mWidth, mHeight);

    Reanimation* aCreditsReanim = mApp->ReanimationGet(mCreditsReanimID);
    int aFrameCount = aCreditsReanim->mDefinition->mTracks->mTransformCount - 1;
    float aFrameFactor = 1.0f / aFrameCount;
    int aBackground1Index = aCreditsReanim->FindTrackIndex("Background");
    ReanimatorTransform aTransformBackground1;
    aCreditsReanim->GetCurrentTransform(aBackground1Index, &aTransformBackground1);
    int aBackground2Index = aCreditsReanim->FindTrackIndex("Background2");
    ReanimatorTransform aTransformBackground2;
    aCreditsReanim->GetCurrentTransform(aBackground2Index, &aTransformBackground2);
    Graphics aBackground2G(*g);

    bool aDrawClippedBackgrounds1 = false;
    bool aDrawClippedBackgrounds2 = false;
    // [1051] 两处原为 aFrameFactor * 125.0f > aCreditsReanim->mAnimTime。原版 435E0F 先 fld mAnimTime（[esi+4]）再算乘积，435E1A test ah,41h / jne
    //        （比较的左右对调）。结果相同（NaN 时两种都是 false）
    if (mCreditsPhase == CreditsPhase::CREDITS_MAIN2 && aCreditsReanim->mAnimTime < aFrameFactor * 125.0f)
    {
        aDrawClippedBackgrounds1 = true;
    }
    if (mCreditsPhase == CreditsPhase::CREDITS_MAIN3 && aCreditsReanim->mAnimTime < aFrameFactor * 125.0f)
    {
        aDrawClippedBackgrounds2 = true;
    }

    if (mCreditsPhase == CreditsPhase::CREDITS_END)
    {
        DrawFinalCredits(g);
    }
    if (aDrawClippedBackgrounds1)
    {
        int aBackground3Index = aCreditsReanim->FindTrackIndex("Background3");
        ReanimatorTransform aTransformBackground3;
        aCreditsReanim->GetCurrentTransform(aBackground3Index, &aTransformBackground3);
        int aBackground4Index = aCreditsReanim->FindTrackIndex("Background4");
        ReanimatorTransform aTransformBackground4;
        aCreditsReanim->GetCurrentTransform(aBackground4Index, &aTransformBackground4);
        
        if (aTransformBackground2.mFrame != -1.0f)
        {
            aBackground2G.ClipRect(aTransformBackground2.mTransX, aTransformBackground2.mTransY, aTransformBackground2.mImage->mWidth - 1, aTransformBackground2.mImage->mHeight - 1);
            aBackground2G.DrawImageF(IMAGE_BACKGROUND1, aTransformBackground2.mTransX - BOARD_WIDTH / 2, aTransformBackground2.mTransY - BOARD_HEIGHT / 2);
            aBackground2G.ClearClipRect();
        }
        if (aTransformBackground3.mFrame != -1.0f)
        {
            Graphics aBackground3G(*g);
            aBackground3G.ClipRect(aTransformBackground3.mTransX, aTransformBackground3.mTransY, aTransformBackground3.mImage->mWidth - 1, aTransformBackground3.mImage->mHeight - 1);
            aBackground3G.DrawImageF(IMAGE_BACKGROUND1, aTransformBackground3.mTransX - 600, aTransformBackground3.mTransY - 300);  // [1051] 原为 - BOARD_WIDTH / 2（400）, - BOARD_HEIGHT / 2（300）
        }
        if (aTransformBackground4.mFrame != -1.0f)
        {
            Graphics aBackground4G(*g);
            aBackground4G.ClipRect(aTransformBackground4.mTransX, aTransformBackground4.mTransY, aTransformBackground4.mImage->mWidth - 1, aTransformBackground4.mImage->mHeight - 1);
            aBackground4G.DrawImageF(IMAGE_BACKGROUND2, aTransformBackground4.mTransX - BOARD_WIDTH / 2, aTransformBackground4.mTransY - BOARD_HEIGHT / 2);
        }
    }
    if (aDrawClippedBackgrounds2)
    {
        int aBackground1Index = aCreditsReanim->FindTrackIndex("Background");
        ReanimatorTransform aTransformBackground1;
        aCreditsReanim->GetCurrentTransform(aBackground1Index, &aTransformBackground1);
        int aBackground3Index = aCreditsReanim->FindTrackIndex("Background3");
        ReanimatorTransform aTransformBackground3;
        aCreditsReanim->GetCurrentTransform(aBackground3Index, &aTransformBackground3);
        int aBackground4Index = aCreditsReanim->FindTrackIndex("Background4");
        ReanimatorTransform aTransformBackground4;
        aCreditsReanim->GetCurrentTransform(aBackground4Index, &aTransformBackground4);

        if (aTransformBackground1.mFrame != -1.0f)
        {
            Graphics aBackground1G(*g);
            aBackground1G.ClipRect(aTransformBackground1.mTransX, aTransformBackground1.mTransY, aTransformBackground1.mImage->mWidth - 1, aTransformBackground1.mImage->mHeight - 1);
            aBackground1G.DrawImageF(IMAGE_BACKGROUND1, aTransformBackground1.mTransX - 80, aTransformBackground1.mTransY - 360);  // [1051] 原为 - BOARD_WIDTH / 2（400）, - BOARD_HEIGHT / 2（300）
        }
        if (aTransformBackground3.mFrame != -1.0f)
        {
            Graphics aBackground3G(*g);
            aBackground3G.mTransX += aTransformBackground3.mTransX - 20.0f;
            aBackground3G.mTransY += aTransformBackground3.mTransY - 260.0f;
            aBackground3G.ClipRect(20, 260, aTransformBackground3.mImage->mWidth - 1, aTransformBackground3.mImage->mHeight - 1);
            aBackground3G.DrawImageF(IMAGE_BACKGROUND3, -220.0f, 0.0f);
            aBackground3G.DrawImageF(IMAGE_POOL, 34.0f, 278.0f);
        }
        if (aTransformBackground4.mFrame != -1.0f)
        {
            Graphics aBackground4G(*g);
            aBackground4G.ClipRect(aTransformBackground4.mTransX, aTransformBackground4.mTransY, aTransformBackground4.mImage->mWidth - 1, aTransformBackground4.mImage->mHeight - 1);
            aBackground4G.DrawImageF(IMAGE_BACKGROUND2, aTransformBackground4.mTransX - BOARD_WIDTH / 2, aTransformBackground4.mTransY - BOARD_HEIGHT / 2);
        }
    }
    aCreditsReanim->DrawRenderGroup(g, 1);

    bool aDrawPool = false;
    bool aDrawNightPool = false;
    bool aDrawDoorBottom = false;
    bool aDrawChimney = false;
    bool aDrawDiscoLights = false;
    bool aDrawFog = false;
    if (mCreditsPhase == CreditsPhase::CREDITS_MAIN1)
    {
        if (aCreditsReanim->mAnimTime > aFrameFactor * 203.0f && aCreditsReanim->mAnimTime < aFrameFactor * 268.0f)
        {
            aDrawPool = true;
        }
        if (aCreditsReanim->mAnimTime > aFrameFactor * 305.0f && aCreditsReanim->mAnimTime < aFrameFactor * 339.0f)
        {
            aDrawPool = true;
            aDrawDoorBottom = true;
        }
    }
    if (mCreditsPhase == CreditsPhase::CREDITS_MAIN2)
    {
        if (aCreditsReanim->mAnimTime > aFrameFactor * 187.0f && aCreditsReanim->mAnimTime < aFrameFactor * 249.0f)
        {
            aDrawPool = true;
            aDrawNightPool = true;
            if (aTransformBackground1.mFrame != -1.0f || aTransformBackground2.mFrame != -1.0f)
            {
                aDrawDiscoLights = true;
            }
        }
        if (aCreditsReanim->mAnimTime > aFrameFactor * 123.0f && aCreditsReanim->mAnimTime < aFrameFactor * 189.0f)
        {
            if (aTransformBackground1.mFrame != -1.0f)
            {
                aDrawDiscoLights = true;
            }
        }
        if (aCreditsReanim->mAnimTime > aFrameFactor * 189.0f && aCreditsReanim->mAnimTime < aFrameFactor * 249.0f)
        {
            if (aTransformBackground2.mFrame != -1.0f)
            {
                aDrawDiscoLights = true;
                aDrawFog = true;
            }
        }
    }
    if (mCreditsPhase == CreditsPhase::CREDITS_MAIN3)
    {
        if (aCreditsReanim->mAnimTime > aFrameFactor * 123.0f && aCreditsReanim->mAnimTime < aFrameFactor * 218.0f)
        {
            aDrawChimney = true;
        }
        if (aCreditsReanim->mAnimTime > aFrameFactor * 217.0f)
        {
            if (aTransformBackground1.mFrame != -1.0f)
            {
                aDrawDiscoLights = true;
            }
        }
    }
    // [1051] 原为 if (== -1.0f) { 两句 = false } else { … }。原版 436637 jnp 4367C9：两句存入放在函数尾端、不等那一支紧接在比较之后——条件取反、两支对调
    if (aTransformBackground2.mFrame != -1.0f)
    {
        aBackground2G.mTransX += aTransformBackground2.mTransX + 220.0f;
        if (aDrawPool || aDrawNightPool)
        {
            mApp->mPoolEffect->PoolEffectDraw(&aBackground2G, aDrawNightPool);
        }
    }
    else
    {
        //aDrawPool = false;
        //aDrawNightPool = false;
        aDrawDoorBottom = false;
        aDrawChimney = false;
    }

    if (aDrawDoorBottom)
    {
        aBackground2G.DrawImage(IMAGE_BACKGROUND3_GAMEOVER_INTERIOR_OVERLAY, -171, 241);
    }
    aCreditsReanim->Draw(g);

    if (aDrawDoorBottom)
    {
        g->ClipRect(48, 0, BOARD_WIDTH, BOARD_HEIGHT);
    }
    if (aDrawDiscoLights)
    {
        // [1051] 原为先存进 aDiscoTime 再传两次。原版 4366D7、43670C 每次调用之前都重新读 [esi+0Ch]、重算一次
        DrawDisco(g, 600.0f, 450.0f, aCreditsReanim->mDefinition->mTracks->mTransformCount * aCreditsReanim->mAnimTime / aCreditsReanim->mAnimRate);
        DrawDisco(g, 200.0f, 450.0f, aCreditsReanim->mDefinition->mTracks->mTransformCount * aCreditsReanim->mAnimTime / aCreditsReanim->mAnimRate);
    }
    if (aDrawFog)
    {
        aBackground2G.DrawImage(IMAGE_REANIM_CREDITS_FOGMACHINE, 600, 200);
    }
    aCreditsReanim->DrawRenderGroup(g, 2);

    if (aDrawDoorBottom)
    {
        g->ClearClipRect();
        aBackground2G.DrawImage(IMAGE_BACKGROUND3_GAMEOVER_MASK, -172, 234);
    }
    if (aDrawChimney)
    {
        aBackground2G.DrawImage(IMAGE_BACKGROUND5_GAMEOVER_MASK, -220, 81);
    }
    aCreditsReanim->DrawRenderGroup(g, 3);

    for (TodParticleSystem* aParticle = NULL; mApp->mEffectSystem->mParticleHolder->mParticleSystems.IterateNext(aParticle); )
    {
        if (!aParticle->mIsAttachment && !aParticle->mDead)
        {
            aParticle->Draw(g);
        }
    }

    if (aDrawFog)
    {
        float aPercent = TodAnimateCurveFloatTime(aFrameFactor * 189.0f, aFrameFactor * 249.0f, aCreditsReanim->mAnimTime, 0.0f, 1.0f, TodCurves::CURVE_LINEAR);
        DrawFogEffect(&aBackground2G, aPercent);
    }
    aCreditsReanim->DrawRenderGroup(g, 3);

    if (mDrawBrain)
    {
        g->DrawImageF(IMAGE_BRAIN, mBrainPosX, mBrainPosY);
    }
    // 占位：下面这个永远不执行的区块，内容是自编的。有证据的只有例外处理表：原版 435B60 的表（FuncInfo 695FB0）有 14 个状态，
    //        没有下面这一段时编出来是 6 个、机器码相同——0＝aBackground2G，1～5＝五个区块里的 Graphics，多出来的 6～13 是四对（6→0、7→6；8→0、9→8；10→0、11→10；12→0、13→12），
    //        都没有解构动作。没有解构动作的状态是“带暂时物件、被编译器整段消掉的语句”留下的痕迹（不产生指令，字串也不留在映像里），一对＝一句里两个巢状的暂时物件。
    //        测试版 436AB0（FuncInfo 68D174）是 10 个状态，6～9 是四个单独的（N→0）；它的行号表在这个函数里有两段没有机器码：第 1133 行（g->ClipRect(48, 0, …)）
    //        到第 1181 行（if (aDrawDiscoLights)）之间 47 行、第 1232 行（大脑的 DrawImageF）到函数结尾第 1267 行之间 34 行，两段都排在五个 Graphics 之后，分不出是哪一段。
    //        原版写的是什么、在哪一段，都没有证据；这里放在函数结尾，四句、每句两个巢状的暂时物件（StrFormat 的回传值、由 c_str() 再建出来的 SexyString）。
    //        机器码不变，行为不变
    if (false)
    {
        g->DrawString(StrFormat(_S("%d"), mDrawCount).c_str(), 0, 0);
        g->DrawString(StrFormat(_S("%d"), mDrawCount).c_str(), 0, 0);
        g->DrawString(StrFormat(_S("%d"), mDrawCount).c_str(), 0, 0);
        g->DrawString(StrFormat(_S("%d"), mDrawCount).c_str(), 0, 0);
    }
}

















































































































//0x436940
void CreditScreen::UpdateBlink()
{
    mBlinkCountdown--;
    if (mBlinkCountdown > 0)
    {
        return;
    }

    mBlinkCountdown = CREDITS_BLINK_RATE;
    Reanimation* aCreditsReanim = mApp->ReanimationGet(mCreditsReanimID);
    // [1051] 原为 CreditScreen::FindSubReanim(aCreditsReanim, …)（原版没有这个函数）。原版调用的是 Reanimation::FindSubReanim：
    //        436989 call 4745F0；UpdateMovie 的三处 43702D、437DF2、437E41 也是 call 4745F0。两个函数做的事相同
    Reanimation* aSunFlowerReanim = aCreditsReanim->FindSubReanim(ReanimationType::REANIM_SUNFLOWER);
    if (aSunFlowerReanim)
    {
        if (mCreditsPhase == CreditsPhase::CREDITS_MAIN3)
        {
            int aFrameCount = aCreditsReanim->mDefinition->mTracks->mTransformCount - 1;
            float aFrameFactor = 1.0f / aFrameCount;
            if (aCreditsReanim->mAnimTime > aFrameFactor * 200.0f)
            {
                return;
            }
        }

        // [1051] 原为 mApp->AddReanimation(0.0f, 0.0f, 0, ReanimationType::REANIM_SUNFLOWER)（LawnApp::AddReanimation 就是这一句，写法相同）。
        //        原版 4369D6 mov edx,[ebx+820h] / 4369DC mov eax,[edx+8] / 4369F0 call 473590 直接调用 AllocReanimation（手写的呼叫点）
        Reanimation* aBlinkReanim = mApp->mEffectSystem->mReanimationHolder->AllocReanimation(0.0f, 0.0f, 0, ReanimationType::REANIM_SUNFLOWER);
        aBlinkReanim->SetFramesForLayer("anim_blink");
        aBlinkReanim->mAnimRate = 15.0f;
        aBlinkReanim->mLoopType = ReanimLoopType::REANIM_PLAY_ONCE_FULL_LAST_FRAME;
        aBlinkReanim->AttachToAnotherReanimation(aSunFlowerReanim, "anim_idle");
    }
}
void CreditScreen::Update()  //0x436A30
{
    Widget::Update();
    if (!mCreditsPaused && !mMainMenuButton->mIsOver && !mReplayButton->mIsOver)
    {
        mApp->SetCursor(CURSOR_POINTER);
    }
    if (mDrawCount == 0 || mCreditsPaused)
    {
        return;
    }

    mUpdateCount++;
    if (mUpdateCount == 1)
    {
        PreLoadCredits();
        PlayReanim(1);
        mApp->mMusic->MakeSureMusicIsPlaying(MusicTune::MUSIC_TUNE_CREDITS_ZOMBIES_ON_YOUR_LAWN);
        mApp->ClearUpdateBacklog(false);
        mTimerSinceStart.Start();
    }
    else if (mDontSync)
    {
        // [1051] 原为 else if (mDontSync || mCreditsPhase == CREDITS_END)。原版 436AE9 jne 436AF4、436AF2 jne 436AFF：两支各写一次 UpdateMovie，合并后留最后一份、直落在最后一个判断之后
        UpdateMovie();
    }
    else if (mCreditsPhase == CreditsPhase::CREDITS_END)
    {
        UpdateMovie();
    }
    else if (mUpdateCount > 1)
    {
        Reanimation* aCreditsReanim = mApp->ReanimationGet(mCreditsReanimID);
        int aDurationSinceStart = mTimerSinceStart.GetDuration();
        int aDurationReanimation = (aCreditsReanim->mDefinition->mTracks->mTransformCount * aCreditsReanim->mAnimTime / aCreditsReanim->mAnimRate) * 1000.0f;
        if (mCreditsPhase == CreditsPhase::CREDITS_MAIN2)
        {
            aDurationReanimation += 57142;
        }
        else if (mCreditsPhase == CreditsPhase::CREDITS_MAIN3)
        {
            aDurationReanimation += 112000;
        }

        int aUnsyncedDuration = aDurationSinceStart - aDurationReanimation;
        int aUnsyncedFrames = (aUnsyncedDuration + 5) / 10;
        if (aUnsyncedFrames < 0)
        {
            TodTrace("Movie playing too fast %d frames", 1 - aUnsyncedFrames);
        }
        else if (aUnsyncedFrames > 2)
        {
            TodTrace("Movie playing too slow %d frames", aUnsyncedFrames - 1);
        }

        if (aUnsyncedDuration > 10000)
        {
            JumpToFrame((CreditsPhase)((int)mCreditsPhase + 1), 0.0f);
            aUnsyncedFrames = 0;
        }
        // [1051] 原为 while (aUnsyncedFrames > 0) { UpdateMovie(); aUnsyncedFrames--; }。原版 436BA7 另用 esi 倒数、436BB6 sub esi,1 / jne（计数循环）
        for (int i = 0; i < aUnsyncedFrames; i++)
        {
            UpdateMovie();
        }
    }

    mLastDrawCount = mDrawCount;
    MarkDirty();
}









//0x436BE0
void CreditScreen::UpdateMovie()
{
    UpdateBlink();

    Reanimation* aCreditsReanim = mApp->ReanimationGet(mCreditsReanimID);
    float aFrameFactor = 1.0f / (aCreditsReanim->mDefinition->mTracks->mTransformCount - 1);

    aCreditsReanim->Update();
    mApp->mEffectSystem->Update();
    mApp->mPoolEffect->PoolEffectUpdate();
    TurnOffTongues(aCreditsReanim, 0);

    if (mCreditsPhase == CreditsPhase::CREDITS_MAIN1 && aCreditsReanim->mLoopCount > 0)
    {
        aCreditsReanim = PlayReanim(2);
        mCreditsPhase = CreditsPhase::CREDITS_MAIN2;
    }
    else if (mCreditsPhase == CreditsPhase::CREDITS_MAIN2 && aCreditsReanim->mLoopCount > 0)
    {
        aCreditsReanim = PlayReanim(3);
        mCreditsPhase = CreditsPhase::CREDITS_MAIN3;
    }
    else if (mCreditsPhase == CreditsPhase::CREDITS_MAIN3 && aCreditsReanim->mLoopCount > 0)
    {
        mCreditsPhase = CreditsPhase::CREDITS_END;
    }
    else if (mCreditsPhase == CreditsPhase::CREDITS_END)
    {
        mCreditsPhaseCounter++;
        if (mCreditsPhaseCounter == 50)
        {
            mMainMenuButton->SetVisible(true);
            mReplayButton->SetVisible(true);
        }
    }

    if (mCreditsPhase == CreditsPhase::CREDITS_MAIN1)
    {
        if (aCreditsReanim->ShouldTriggerTimedEvent(aFrameFactor * 128.0f) ||
            aCreditsReanim->ShouldTriggerTimedEvent(aFrameFactor * 130.0f) ||
            aCreditsReanim->ShouldTriggerTimedEvent(aFrameFactor * 132.0f) ||
            aCreditsReanim->ShouldTriggerTimedEvent(aFrameFactor * 134.0f) ||
            aCreditsReanim->ShouldTriggerTimedEvent(aFrameFactor * 136.0f) ||
            aCreditsReanim->ShouldTriggerTimedEvent(aFrameFactor * 138.0f) ||
            aCreditsReanim->ShouldTriggerTimedEvent(aFrameFactor * 140.0f) ||
            aCreditsReanim->ShouldTriggerTimedEvent(aFrameFactor * 142.0f))
        {
            mApp->AddTodParticle(BOARD_WIDTH / 2, BOARD_HEIGHT / 2, (int)RenderLayer::RENDER_LAYER_TOP, ParticleEffect::PARTICLE_CREDIT_STROBE);
        }
        if (aCreditsReanim->ShouldTriggerTimedEvent(aFrameFactor * 136.5f))
        {
            mApp->AddTodParticle(BOARD_WIDTH / 2, BOARD_HEIGHT / 2, (int)RenderLayer::RENDER_LAYER_TOP, ParticleEffect::PARTICLE_CREDITS_RAYSWIPE);
        }
        if (aCreditsReanim->ShouldTriggerTimedEvent(aFrameFactor * 330.0f))
        {
            mApp->PlayFoley(FoleyType::FOLEY_SCREAM);
        }
        if (aCreditsReanim->ShouldTriggerTimedEvent(aFrameFactor * 336.0f))
        {
            mApp->mSoundSystem->StopFoley(FoleyType::FOLEY_SCREAM);
        }
    }
    if (mCreditsPhase == CreditsPhase::CREDITS_MAIN2 || mCreditsPhase == CreditsPhase::CREDITS_MAIN3)
    {
        ReanimatorTrackInstance* aTrackWords1 = aCreditsReanim->GetTrackInstanceByName("Words");
        ReanimatorTrackInstance* aTrackWords2 = aCreditsReanim->GetTrackInstanceByName("Words2");
        if (aCreditsReanim->mAnimTime < aFrameFactor * 124.0f)
        {
            aTrackWords1->mTrackColor = Color::Black;
            aTrackWords2->mTrackColor = Color::Black;
        }
        else
        {
            aTrackWords1->mTrackColor = Color::White;
            aTrackWords2->mTrackColor = Color::White;
        }

        Reanimation* aUndeadReanim = aCreditsReanim->FindSubReanim(ReanimationType::REANIM_CREDITS_WEARETHEUNDEAD);  // [1051] 原为 CreditScreen::FindSubReanim；原版 43702D call 4745F0
        if (aUndeadReanim)
        {
            ReanimatorTrackInstance* aTrackWordsUndead1 = aUndeadReanim->GetTrackInstanceByName("bubbletext1");
            ReanimatorTrackInstance* aTrackWordsUndead2 = aUndeadReanim->GetTrackInstanceByName("bubbletext2");
            ReanimatorTrackInstance* aTrackWordsUndead3 = aUndeadReanim->GetTrackInstanceByName("bubbletext3");
            aTrackWordsUndead1->mTrackColor = Color::Black;
            aTrackWordsUndead2->mTrackColor = Color::Black;
            aTrackWordsUndead3->mTrackColor = Color::Black;

            ReanimatorTrackInstance* aTrackWordsShake = aUndeadReanim->GetTrackInstanceByName("ShakyText");
            if (aCreditsReanim->mAnimTime > aFrameFactor * 112.0f)
            {
                aTrackWordsShake->mShakeOverride = 2.0f;
            }
            else
            {
                aTrackWordsShake->mShakeOverride = 0.0f;
            }
        }

        if (aCreditsReanim->ShouldTriggerTimedEvent(aFrameFactor * 120.0f))
        {
            mApp->AddTodParticle(BOARD_WIDTH / 2, BOARD_HEIGHT / 2, (int)RenderLayer::RENDER_LAYER_TOP, ParticleEffect::PARTICLE_CREDITS_ZOMBIEHEADWIPE);
        }
    }
    if (mCreditsPhase == CreditsPhase::CREDITS_MAIN2)
    {
        if (aCreditsReanim->ShouldTriggerTimedEvent(aFrameFactor * 111.5f) ||
            aCreditsReanim->ShouldTriggerTimedEvent(aFrameFactor * 115.5f) ||
            aCreditsReanim->ShouldTriggerTimedEvent(aFrameFactor * 119.5f) ||
            aCreditsReanim->ShouldTriggerTimedEvent(aFrameFactor * 121.5f) ||
            aCreditsReanim->ShouldTriggerTimedEvent(aFrameFactor * 123.5f) ||
            aCreditsReanim->ShouldTriggerTimedEvent(aFrameFactor * 125.5f) ||
            aCreditsReanim->ShouldTriggerTimedEvent(aFrameFactor * 127.5f) ||
            aCreditsReanim->ShouldTriggerTimedEvent(aFrameFactor * 131.5f) ||
            aCreditsReanim->ShouldTriggerTimedEvent(aFrameFactor * 135.5f) ||
            aCreditsReanim->ShouldTriggerTimedEvent(aFrameFactor * 139.5f) ||
            aCreditsReanim->ShouldTriggerTimedEvent(aFrameFactor * 143.5f) ||
            aCreditsReanim->ShouldTriggerTimedEvent(aFrameFactor * 147.5f) ||
            aCreditsReanim->ShouldTriggerTimedEvent(aFrameFactor * 151.5f) ||
            aCreditsReanim->ShouldTriggerTimedEvent(aFrameFactor * 155.5f) ||
            aCreditsReanim->ShouldTriggerTimedEvent(aFrameFactor * 159.5f) ||
            aCreditsReanim->ShouldTriggerTimedEvent(aFrameFactor * 163.5f) ||
            aCreditsReanim->ShouldTriggerTimedEvent(aFrameFactor * 167.5f) ||
            aCreditsReanim->ShouldTriggerTimedEvent(aFrameFactor * 171.5f) ||
            aCreditsReanim->ShouldTriggerTimedEvent(aFrameFactor * 175.5f) ||
            aCreditsReanim->ShouldTriggerTimedEvent(aFrameFactor * 179.5f) ||
            aCreditsReanim->ShouldTriggerTimedEvent(aFrameFactor * 183.5f) ||
            aCreditsReanim->ShouldTriggerTimedEvent(aFrameFactor * 187.5f) ||
            aCreditsReanim->ShouldTriggerTimedEvent(aFrameFactor * 191.5f) ||
            aCreditsReanim->ShouldTriggerTimedEvent(aFrameFactor * 195.5f) ||
            aCreditsReanim->ShouldTriggerTimedEvent(aFrameFactor * 199.5f) ||
            aCreditsReanim->ShouldTriggerTimedEvent(aFrameFactor * 203.5f) ||
            aCreditsReanim->ShouldTriggerTimedEvent(aFrameFactor * 207.5f) ||
            aCreditsReanim->ShouldTriggerTimedEvent(aFrameFactor * 211.5f) ||
            aCreditsReanim->ShouldTriggerTimedEvent(aFrameFactor * 215.5f) ||
            aCreditsReanim->ShouldTriggerTimedEvent(aFrameFactor * 219.5f) ||
            aCreditsReanim->ShouldTriggerTimedEvent(aFrameFactor * 223.5f) ||
            aCreditsReanim->ShouldTriggerTimedEvent(aFrameFactor * 227.5f) ||
            aCreditsReanim->ShouldTriggerTimedEvent(aFrameFactor * 231.5f) ||
            aCreditsReanim->ShouldTriggerTimedEvent(aFrameFactor * 235.5f) ||
            aCreditsReanim->ShouldTriggerTimedEvent(aFrameFactor * 239.5f) ||
            aCreditsReanim->ShouldTriggerTimedEvent(aFrameFactor * 243.5f))
        {
            mApp->AddTodParticle(BOARD_WIDTH / 2, BOARD_HEIGHT / 2, (int)RenderLayer::RENDER_LAYER_TOP, ParticleEffect::PARTICLE_CREDIT_STROBE);
        }
        if (aCreditsReanim->ShouldTriggerTimedEvent(aFrameFactor * 332.75f))
        {
            mApp->AddTodParticle(678.0f, 352.0f, (int)RenderLayer::RENDER_LAYER_TOP, ParticleEffect::PARTICLE_MELONSPLASH);
        }
        if (aCreditsReanim->ShouldTriggerTimedEvent(aFrameFactor * 336.0f))
        {
            for (TodParticleSystem* aParticle = NULL; mApp->mEffectSystem->mParticleHolder->mParticleSystems.IterateNext(aParticle); )
            {
                if (aParticle->mEffectType == ParticleEffect::PARTICLE_MELONSPLASH)
                {
                    aParticle->ParticleSystemDie();
                }
            }
        }
        if (aCreditsReanim->ShouldTriggerTimedEvent(aFrameFactor * 342.0f))
        {
            mApp->AddTodParticle(BOARD_WIDTH / 2, BOARD_HEIGHT / 2, (int)RenderLayer::RENDER_LAYER_TOP, ParticleEffect::PARTICLE_CREDIT_STROBE);
        }

        int aBackground2Index = aCreditsReanim->FindTrackIndex("Background2");
        ReanimatorTransform aTransformBackground2;
        aCreditsReanim->GetCurrentTransform(aBackground2Index, &aTransformBackground2);

        float aFogPosX = aTransformBackground2.mTransX + 856.0f;
        if (aCreditsReanim->ShouldTriggerTimedEvent(aFrameFactor * 188.0f))
        {
            TodParticleSystem* aFogParticle = mApp->AddTodParticle(aFogPosX, 230.0f, (int)RenderLayer::RENDER_LAYER_TOP, ParticleEffect::PARTICLE_CREDITS_FOG);
            mFogParticleID = mApp->ParticleGetID(aFogParticle);
        }
        TodParticleSystem* aFogParticle = mApp->ParticleTryToGet(mFogParticleID);
        if (aFogParticle)
        {
            if (aCreditsReanim->ShouldTriggerTimedEvent(aFrameFactor * 248.0f))
            {
                aFogParticle->ParticleSystemDie();
                mFogParticleID = ParticleSystemID::PARTICLESYSTEMID_NULL;
            }
            else
            {
                aFogParticle->SystemMove(aFogPosX, 230.0f);
            }
        }
    }
    if (mCreditsPhase == CreditsPhase::CREDITS_MAIN3)
    {
        if (aCreditsReanim->ShouldTriggerTimedEvent(aFrameFactor * 65.0f))
        {
            mApp->PlayFoley(FoleyType::FOLEY_DOLPHIN_APPEARS);
        }
        if (aCreditsReanim->ShouldTriggerTimedEvent(aFrameFactor * 111.0f) ||
            aCreditsReanim->ShouldTriggerTimedEvent(aFrameFactor * 115.0f) ||
            aCreditsReanim->ShouldTriggerTimedEvent(aFrameFactor * 119.0f) ||
            aCreditsReanim->ShouldTriggerTimedEvent(aFrameFactor * 121.0f) ||
            aCreditsReanim->ShouldTriggerTimedEvent(aFrameFactor * 123.0f) ||
            aCreditsReanim->ShouldTriggerTimedEvent(aFrameFactor * 219.0f) ||
            aCreditsReanim->ShouldTriggerTimedEvent(aFrameFactor * 223.0f) ||
            aCreditsReanim->ShouldTriggerTimedEvent(aFrameFactor * 227.0f) ||
            aCreditsReanim->ShouldTriggerTimedEvent(aFrameFactor * 231.0f) ||
            aCreditsReanim->ShouldTriggerTimedEvent(aFrameFactor * 235.0f) ||
            aCreditsReanim->ShouldTriggerTimedEvent(aFrameFactor * 239.0f) ||
            aCreditsReanim->ShouldTriggerTimedEvent(aFrameFactor * 243.0f) ||
            aCreditsReanim->ShouldTriggerTimedEvent(aFrameFactor * 247.0f))
        {
            mApp->AddTodParticle(BOARD_WIDTH / 2, BOARD_HEIGHT / 2, (int)RenderLayer::RENDER_LAYER_TOP, ParticleEffect::PARTICLE_CREDIT_STROBE);
        }
    }

    float aFraction;
    CreditsTiming* aBeforeTiming;
    CreditsTiming* aAfterTiming;
    GetTiming(&aBeforeTiming, &aAfterTiming, &aFraction);

    int aSunflowerFrame = 0;
    mDrawBrain = false;
    if (aBeforeTiming && aAfterTiming)
    {
        if (aAfterTiming->mBrainType == CreditBrainType::BRAIN_FLY_ON)
        {
            mBrainPosX = TodAnimateCurveFloatTime(0.0f, 1.0f, aFraction, -50.0f, aAfterTiming->mWordX - 15.0f, TodCurves::CURVE_EASE_IN_OUT);
            mBrainPosY = TodAnimateCurveFloatTime(0.0f, 1.0f, aFraction, 505.0f, 485.0f, TodCurves::CURVE_BOUNCE_FAST_MIDDLE);
            mDrawBrain = true;
        }
        else if (aAfterTiming->mBrainType == CreditBrainType::BRAIN_FAST_ON)
        {
            mBrainPosX = TodAnimateCurveFloatTime(0.0f, 1.0f, aFraction, aAfterTiming->mWordX - 50.0f, aAfterTiming->mWordX - 15.0f, TodCurves::CURVE_EASE_IN_OUT);
            mBrainPosY = TodAnimateCurveFloatTime(0.0f, 1.0f, aFraction, 485.0f, 505.0f, TodCurves::CURVE_EASE_IN_OUT);
            mDrawBrain = true;
        }
        else if (aAfterTiming->mBrainType == CreditBrainType::BRAIN_FLY_OFF)
        {
            mBrainPosX = TodAnimateCurveFloatTime(0.0f, 1.0f, aFraction, aBeforeTiming->mWordX - 15.0f, 850.0f, TodCurves::CURVE_EASE_IN_OUT);
            mBrainPosY = TodAnimateCurveFloatTime(0.0f, 1.0f, aFraction, 505.0f, 485.0f, TodCurves::CURVE_BOUNCE_FAST_MIDDLE);
            mDrawBrain = true;
        }
        else if (aAfterTiming->mBrainType == CreditBrainType::BRAIN_FAST_OFF)
        {
            mBrainPosX = TodAnimateCurveFloatTime(0.0f, 1.0f, aFraction, aBeforeTiming->mWordX - 15.0f, aBeforeTiming->mWordX + 25.0f, TodCurves::CURVE_EASE_IN_OUT);
            mBrainPosY = TodAnimateCurveFloatTime(0.0f, 1.0f, aFraction, 505.0f, 485.0f, TodCurves::CURVE_EASE_IN_OUT);
            mDrawBrain = true;
        }
        else if (aBeforeTiming->mBrainType == CreditBrainType::BRAIN_FLY_ON || aBeforeTiming->mBrainType == CreditBrainType::BRAIN_FAST_ON || aBeforeTiming->mBrainType == CreditBrainType::BRAIN_NEXT_WORD)
        {
            mBrainPosX = TodAnimateCurveFloatTime(0.0f, 1.0f, aFraction, aBeforeTiming->mWordX - 15.0f, aAfterTiming->mWordX - 15.0f, TodCurves::CURVE_EASE_IN_OUT);
            mBrainPosY = TodAnimateCurveFloatTime(0.0f, 1.0f, aFraction, 505.0f, 485.0f, TodCurves::CURVE_BOUNCE_FAST_MIDDLE);
            mDrawBrain = true;
        }

        float aFramesForWord = aAfterTiming->mFrame - aBeforeTiming->mFrame;
        float aFramesTillEnd = (1.0f - aFraction) * aFramesForWord;
        float aFramesSinceStart = aFramesForWord * aFraction;  // [1051] 原版 437D6E fstp [esp+20h] / fld 之后才 fcomp 0.2，先存成 float
        if (aBeforeTiming->mWordType != CreditWordType::WORD_OFF && aFramesSinceStart < 0.2f)
        {
            aSunflowerFrame = 1;
        }
        else if (aBeforeTiming->mWordType != CreditWordType::WORD_OFF && aFramesTillEnd < 0.4f)
        {
            aSunflowerFrame = 1;
        }
        else if (aBeforeTiming->mWordType == CreditWordType::WORD_AA)
        {
            aSunflowerFrame = 2;
        }
        else if (aBeforeTiming->mWordType == CreditWordType::WORD_EE)
        {
            aSunflowerFrame = 3;
        }
        else if (aBeforeTiming->mWordType == CreditWordType::WORD_AW)
        {
            aSunflowerFrame = 4;
        }
        else if (aBeforeTiming->mWordType == CreditWordType::WORD_OH)
        {
            aSunflowerFrame = 5;
        }
    }

    // [1051] 本处与下面一处原为 CreditScreen::FindSubReanim；原版 437DF2、437E41 call 4745F0（Reanimation::FindSubReanim）
    Reanimation* aSunFlowerReanim = aCreditsReanim->FindSubReanim(ReanimationType::REANIM_SUNFLOWER);
    if (aSunFlowerReanim)
    {
        if (mCreditsPhase == CreditsPhase::CREDITS_MAIN3 && aCreditsReanim->mAnimTime > aFrameFactor * 255.0f)
        {
            aSunFlowerReanim->SetImageOverride("anim_idle", IMAGE_REANIM_SUNFLOWER_HEAD_WINK);
            Reanimation* aStageReanim = aCreditsReanim->FindSubReanim(ReanimationType::REANIM_CREDITS_STAGE);
            aSunFlowerReanim->mAnimTime -= aSunFlowerReanim->mAnimRate * SECONDS_PER_UPDATE / aSunFlowerReanim->mFrameCount;
            aStageReanim->mAnimTime -= aStageReanim->mAnimRate * SECONDS_PER_UPDATE / aStageReanim->mFrameCount;
        }
        else
        {
            // [1051] 原为 switch；原版的 CreditScreen::UpdateMovie（436BE0）里没有跳转表，是照源码顺序逐个比较的 if 链
            if (aSunflowerFrame == 1)
            {
                aSunFlowerReanim->SetImageOverride("anim_idle", IMAGE_REANIM_SUNFLOWER_HEAD_SING1);
            }
            else if (aSunflowerFrame == 2)
            {
                aSunFlowerReanim->SetImageOverride("anim_idle", IMAGE_REANIM_SUNFLOWER_HEAD_SING2);
            }
            else if (aSunflowerFrame == 3)
            {
                aSunFlowerReanim->SetImageOverride("anim_idle", IMAGE_REANIM_SUNFLOWER_HEAD_SING3);
            }
            else if (aSunflowerFrame == 4)
            {
                aSunFlowerReanim->SetImageOverride("anim_idle", IMAGE_REANIM_SUNFLOWER_HEAD_SING4);
            }
            else if (aSunflowerFrame == 5)
            {
                aSunFlowerReanim->SetImageOverride("anim_idle", IMAGE_REANIM_SUNFLOWER_HEAD_SING5);
            }
            else
            {
                aSunFlowerReanim->SetImageOverride("anim_idle", NULL);
            }
        }
    }
}



















































//0x437F20
void CreditScreen::TurnOffTongues(Reanimation* theReanim, int aParentTrack)
{
    for (int aTrackIndex = 0; aTrackIndex < theReanim->mDefinition->mTrackCount; aTrackIndex++)
    {
        ReanimatorTrackInstance* aTrackInstance = &theReanim->mTrackInstances[aTrackIndex];
        // 原为 stricmp（OLDNAMES 的别名）。1051 的 CRT 次序里 stricmp.obj（61CBC4）在 CheatDialog 引用的 sscanf 与 CutScene 引用的 atoi 之间＝这一段的目的档直接引用 _stricmp；测试版这一段只有本函数（433C5F）呼叫它
        if (theReanim->mReanimationType == ReanimationType::REANIM_ZOMBIE_CREDITS_DANCE &&

            aParentTrack % 4 != 1 && _stricmp(theReanim->mDefinition->mTracks[aTrackIndex].mName, "anim_tongue") == 0)
        {
            aTrackInstance->mRenderGroup = RENDER_GROUP_HIDDEN;
        }

        Reanimation* aAttachedReanim = FindReanimAttachment(aTrackInstance->mAttachmentID);

        if (!aAttachedReanim)
            continue;



        TurnOffTongues(aAttachedReanim, aTrackIndex);
    }
}

Reanimation* CreditScreen::FindSubReanim(Reanimation* theReanim, ReanimationType theReanimType)
{
    if (theReanim->mReanimationType == theReanimType)
    {
        return theReanim;
    }

    for (int i = 0; i < theReanim->mDefinition->mTrackCount; i++)
    {
        ReanimatorTrackInstance* aTrackInstance = &theReanim->mTrackInstances[i];  // 说明见档尾（CreditScreen::FindSubReanim）

        Reanimation* aReanimation = FindReanimAttachment(aTrackInstance->mAttachmentID);

        if (aReanimation != NULL)
        {



            Reanimation* aSubReanim = FindSubReanim(aReanimation, theReanimType);

            if (aSubReanim != NULL)
            {
                return aSubReanim;
            }
        }
    }
    return NULL;
}

// TodsHackyUnprotectedPerfTimer 上游定义在 CreditScreen.h；这里函数写在类里面。证据：测试版 PDB 把 SetStartTime 标成 inline，函数体在 creditscreen.cpp 第 1814～1819 行，下一个函数 JumpToFrame 的 { 在第 1823 行（中间正好是 };、一个空行、函数头）。aFreq 的宣告提到第一行：测试版第 1815 行没有机器码，QueryPerformanceCounter 在第 1816 行。
class TodsHackyUnprotectedPerfTimer : public PerfTimer
{
public:
    void SetStartTime(int theTimeMillisecondsAgo)  //0x437FC0
    {
        LARGE_INTEGER aFreq;
        QueryPerformanceCounter(&mStart);
        QueryPerformanceFrequency(&aFreq);
        mStart.QuadPart += theTimeMillisecondsAgo * aFreq.QuadPart / -1000i64;
    }
};

void CreditScreen::JumpToFrame(CreditsPhase thePhase, float theFrame)  //0x438010
{
    mMainMenuButton->SetVisible(false);
    mReplayButton->SetVisible(false);
    mCreditsPhaseCounter = 0;
    mApp->mEffectSystem->EffectSystemFreeAll();

    // 两支各调用一次 PlayReanim；原版里合并成一个调用（438057 cmp ebx,3 / mov eax,3 / je / lea eax,[ebx+1]，438064 call 434D60）
    Reanimation* aReanim;  // 说明见档尾（CreditScreen::JumpToFrame）
    if (thePhase == CreditsPhase::CREDITS_END)
    {
        aReanim = PlayReanim(3);
    }
    else
    {
        aReanim = PlayReanim((int)thePhase + 1);
    }

    int aFrameCount = aReanim->mDefinition->mTracks->mTransformCount - 1;
    float aFrameFactor = 1.0f / aFrameCount;





    int aMusicOffset = theFrame * 12142.0f;

    int aJumpMilliseconds = theFrame * 1000.0f / 7.0f;

    if (thePhase == CreditsPhase::CREDITS_MAIN1)
    {
        if (theFrame >= 368.0f)
        {
            aMusicOffset = 12142.0f * (theFrame - 368.0f) + 4634474.0f;
        }
        else if (theFrame >= 340.0f)
        {
            aMusicOffset = 12142.0f * (theFrame - 340.0f) + 4280738.0f;
        }
        else if (theFrame >= 304.0f)
        {
            aMusicOffset = 12142.0f * (theFrame - 304.0f) + 3825710.0f;
        }
        else if (theFrame >= 272.0f)
        {
            aMusicOffset = 12142.0f * (theFrame - 272.0f) + 3421764.0f;
        }
        else if (theFrame >= 144.0f)
        {
            aMusicOffset = 12142.0f * (theFrame - 144.0f) + 1805688.0f;
        }
        else if (theFrame >= 128.0)
        {
            aMusicOffset = 12142.0f * (theFrame - 128.0f) + 1603662.0f;
        }
    }
    else if (thePhase == CreditsPhase::CREDITS_MAIN2)
    {
        if (theFrame >= 320.0f)  // 说明见档尾（CreditScreen::JumpToFrame #2）
        {
            aMusicOffset = 12142.0f * (theFrame - 320.0f) + 9069118.0f;
        }
        else if (theFrame >= 248.0f)
        {
            aMusicOffset = 12142.0f * (theFrame - 248.0f) + 8159850.0f;
        }
        else if (theFrame >= 188.0f)
        {
            aMusicOffset = 12142.0f * (theFrame - 188.0f) + 7401454.0f;
        }
        else if (theFrame >= 124.0f)
        {
            aMusicOffset = 12142.0f * (theFrame - 124.0f) + 6593548.0f;
        }
        else
        {
            aMusicOffset = 12142.0f * theFrame + 5026370.0f;
        }

        aJumpMilliseconds += 57142;
    }
    else if (thePhase == CreditsPhase::CREDITS_MAIN3)
    {
        if (theFrame >= 240.0f)
        {
            aMusicOffset = 12142.0f * (theFrame - 240.0f) + 12897822.0f;
        }
        else if (theFrame >= 216.0f)
        {
            aMusicOffset = 12142.0f * (theFrame - 216.0f) + 12594510.0f;
        }
        else if (theFrame >= 124.0f)
        {
            aMusicOffset = 12142.0f * (theFrame - 124.0f) + 11434414.0f;
        }
        else
        {
            aMusicOffset = 12142.0f * theFrame + 9864866.0;
        }

        aJumpMilliseconds += 112000;
    }
    else if (thePhase == CreditsPhase::CREDITS_END)
    {
        aMusicOffset = 14047138;
        aJumpMilliseconds += 159142;
    }




    mApp->mMusic->PlayFromOffset(MusicFile::MUSIC_FILE_CREDITS_ZOMBIES_ON_YOUR_LAWN, aMusicOffset - 900, 1.0f);

    if (thePhase == CreditsPhase::CREDITS_END)
    {
        aReanim->mAnimTime = 1.0;
    }
    else
    {
        aReanim->mAnimTime = aFrameFactor * theFrame;
    }

    mCreditsPhase = thePhase;

    ((TodsHackyUnprotectedPerfTimer*)&mTimerSinceStart)->SetStartTime(aJumpMilliseconds);
}

void CreditScreen::PauseCredits()  //0x438430
{
    if (mCreditsPaused)
        return;

    mApp->mSoundSystem->StopFoley(FoleyType::FOLEY_SCREAM);
    mApp->PlaySample(SOUND_PAUSE);
    mCreditsPaused = true;
    int aDurationOnPause = mTimerSinceStart.GetDuration();
    mApp->mMusic->GameMusicPause(true);

    if (mApp->LawnMessageBox(
        Dialogs::DIALOG_MESSAGE, 
        _S("[CREDITS_PAUSE_HEADER]"), 
        _S("[CREDITS_PAUSE_BODY]"), 
        _S("[CREDITS_RESUME_BUTTON]"), 
        _S("[MAIN_MENU_BUTTON]"), 
        Dialog::BUTTONS_YES_NO) == Dialog::ID_NO)
    {
        mApp->KillCreditScreen();
        mApp->DoBackToMain();
    }

    mCreditsPaused = false;
    mApp->mMusic->GameMusicPause(false);
    ((TodsHackyUnprotectedPerfTimer*)&mTimerSinceStart)->SetStartTime(aDurationOnPause);
}
void CreditScreen::KeyDown(KeyCode theKey)  //0x438530
{
    if (mCreditsPaused)
        return;



    if (theKey == KeyCode::KEYCODE_SPACE || theKey == KeyCode::KEYCODE_RETURN || theKey == KeyCode::KEYCODE_ESCAPE)
    {
        PauseCredits();
    }

}
void CreditScreen::KeyChar(SexyChar theChar)
{
#if defined(_DEBUG) || defined(BETA_BUILD)  // [1051] 原版是空函数（虚表 0x658168 的 658224 这一格指向共用的空函数 0x42FB50），测试版 434260 有这些除错键：所以只在除错建置与测试版建置里保留
    if (mCreditsPaused)  // 原为一句 if (mCreditsPaused || !mApp->mDebugKeysEnabled) return;：测试版的行号表里两个判断分在第 1990、1995 行，第一个按键的判断在第 2000 行
        return;

    if (!mApp->mDebugKeysEnabled)
        return;



    if (theChar == _S('1'))
    {
        CreditScreen::JumpToFrame(CreditsPhase::CREDITS_MAIN1, 0.0f);
    }
    else if (theChar == _S('2'))
    {
        CreditScreen::JumpToFrame(CreditsPhase::CREDITS_MAIN1, 128.0f);
    }
    else if (theChar == _S('3'))
    {
        CreditScreen::JumpToFrame(CreditsPhase::CREDITS_MAIN1, 144.0f);
    }
    else if (theChar == _S('4'))
    {
        CreditScreen::JumpToFrame(CreditsPhase::CREDITS_MAIN1, 272.0f);
    }
    else if (theChar == _S('5'))
    {
        CreditScreen::JumpToFrame(CreditsPhase::CREDITS_MAIN1, 304.0f);
    }
    else if (theChar == _S('6'))
    {
        CreditScreen::JumpToFrame(CreditsPhase::CREDITS_MAIN1, 340.0f);
    }
    else if (theChar == _S('7'))
    {
        CreditScreen::JumpToFrame(CreditsPhase::CREDITS_MAIN1, 368.0f);
    }
    else if (theChar == _S('q'))
    {
        CreditScreen::JumpToFrame(CreditsPhase::CREDITS_MAIN2, 0.0f);
    }
    else if (theChar == _S('w'))
    {
        CreditScreen::JumpToFrame(CreditsPhase::CREDITS_MAIN2, 124.0f);
    }
    else if (theChar == _S('e'))
    {
        CreditScreen::JumpToFrame(CreditsPhase::CREDITS_MAIN2, 188.0f);
    }
    else if (theChar == _S('r'))
    {
        CreditScreen::JumpToFrame(CreditsPhase::CREDITS_MAIN2, 248.0f);
    }
    else if (theChar == _S('t'))
    {
        CreditScreen::JumpToFrame(CreditsPhase::CREDITS_MAIN2, 320.0f);
    }
    else if (theChar == _S('a'))
    {
        CreditScreen::JumpToFrame(CreditsPhase::CREDITS_MAIN3, 0.0f);
    }
    else if (theChar == _S('s'))
    {
        CreditScreen::JumpToFrame(CreditsPhase::CREDITS_MAIN3, 124.0f);
    }
    else if (theChar == _S('d'))
    {
        CreditScreen::JumpToFrame(CreditsPhase::CREDITS_MAIN3, 216.0f);
    }
    else if (theChar == _S('f'))
    {
        CreditScreen::JumpToFrame(CreditsPhase::CREDITS_MAIN3, 240.0f);
    }
    else if (theChar == _S('g'))
    {
        CreditScreen::JumpToFrame(CreditsPhase::CREDITS_MAIN3, 324.0f);
    }
    else if (theChar == _S('n'))
    {
        mDontSync = !mDontSync;
    }
#endif  // [1051]
}












void CreditScreen::MouseUp(int x, int y, int theClickCount)
{
}

void CreditScreen::ButtonPress(int theId)  //0x438560  // 说明见档尾（CreditScreen::ButtonPress）
{
    if (theId == CreditScreen::Credits_Button_MainMenu)
    {
        mApp->PlaySample(SOUND_GRAVEBUTTON);
    }

    else if (theId == CreditScreen::Credits_Button_Replay)
    {
        mApp->PlaySample(SOUND_TAP);
    }
}

void CreditScreen::ButtonDepress(int theId)  //0x4385A0
{
    if (theId == CreditScreen::Credits_Button_MainMenu)
    {
        mApp->KillCreditScreen();
        mApp->DoBackToMain();
    }
    // [1051] 原为 else if。原版 438603～438624 第二处 KillCreditScreen 也内联（写成独立的 if 时才会内联，推测是呼叫点的热度）；theId 为 MainMenu 时必不为 Replay，结果相同
    if (theId == CreditScreen::Credits_Button_Replay)
    {
        mApp->KillCreditScreen();
        mApp->ShowCreditScreen();
    }
}

// ======== 档尾的说明 ========
// 正文的行大多照测试版的行号表排，有些地方没有空行可放说明：那些说明写在这里，按函数分段，
// 正文原处的行尾有记号。
//
// ---- PreLoadCredits ----
// 前面多半还有一个小函数的依据：(1) 测试版的行号表里，每一组“ReanimatorEnsureDefinitionLoaded(X, true)＋ReanimationPreload(X)”只占一行源码（第 517 行起一行一组），而且 PreLoadCredits（第 508 行）
//        前面有 10 行空档（第 498～507 行；别的函数之间多半只有 2 行）；(2) 从原版例外处理表在映像里的先后（看来就是 LTCG 产生函数的次序）推测 PreLoadCredits 比
//        “直接调用这两个函数”晚一趟编译＝中间多一层被内联掉、定义在它前面的函数；(3) 测试版 CreditScreen 的类记录里没有这样的成员。
//        把它写成函数或直接写开，PreLoadCredits 的机器码相同；差别在例外处理表：写成函数的几次试验，它的表排在和 1051 相同的位置，写开的几次都往前移
//
// ---- CreditScreen::FindSubReanim ----
// 原为 FindReanimAttachment(theReanim->mTrackInstances[i].mAttachmentID) 一句（lea eax,[edx+edi+40h]）。测试版 433CB0：
//        1789 mov eax,[esi+58h] / add eax,edi（元素指针）、1791 add eax,40h / call FindReanimAttachment：先存具名的轨道指针
//
// ---- CreditScreen::JumpToFrame ----
// 两支各调用一次 PlayReanim、回传值存进同一个变数（和上游相同）；
//        先算出编号、再写一个 PlayReanim(编号) 时，测试版的机器码不同。
// 证据：
//        测试版 433D70：第 1831 行 cmp ebx,3、第 1833 行 push ebx、第 1837 行 lea ecx,[ebx+1] / push ecx / call PlayReanim（两支的呼叫合并），
//        第 1840 行才 mov edx,eax / mov [esp+18h],eax：两支各呼叫一次、回传值存进同一个变数。1051 438069～43807A 呼叫之后同样先 mov edx,eax。
//
//
// ---- CreditScreen::JumpToFrame #2 ----
// [1051] 原为每一支各写一次 aJumpMilliseconds += 57142（下面 MAIN3 的 112000 也一样）。原版 4381FE 等五处
//        add [esp+30h] 仍在每一支里，但 aJumpMilliseconds 在栈上、thePhase 在 ebx（4381CF cmp ebx,1）：
//        在 if 链之后只写一次时，后端把这个小的汇合块复制进每一支，寄存器分配只算一次使用
//
// ---- CreditScreen::ButtonPress ----
// ButtonPress、ButtonDepress 上游写在 MouseUp 的前面；这里照测试版 CreditScreen.cpp 的行号表：KeyChar 第 1989～2072 行、
//        MouseUp 第 2075～2088 行、ButtonPress 第 2091～2101 行、ButtonDepress 第 2104～2116 行（MouseUp 在测试版和别的空函数合并，要照模组符号的次序
//        才认得出来）。原版没有 MouseUp 自己的本体，它和这两个函数谁先谁后在映像里看不出来
